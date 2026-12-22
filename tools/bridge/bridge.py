"""DeskMonitor USB companion. Each device uses an independent asynchronous worker."""
import argparse
import asyncio
from contextlib import suppress
from ipaddress import IPv4Address
import json
import os
from pathlib import Path
import re
import sys
import unicodedata


def clean(text, width):
    value = unicodedata.normalize("NFKD", text or "").encode("ascii", "ignore").decode()
    return " ".join(re.sub(r"[^ -~]", " ", value).split())[:width]


def frame(*fields):
    return ("\t".join(["DM", *map(str, fields)]) + "\n").encode("ascii")


def parse(line, count):
    # Serial also contains board logs. Only these exact commands are actionable.
    if line in (b"DM\tPLAY", b"DM\tNEXT"):
        return ("music", line[3:].decode(), 0)
    m = re.fullmatch(rb"DM\tVOL\t(-?[0-9]{1,2})", line)
    if m and 0 < abs(int(m[1])) <= 20:
        return ("music", "VOL", int(m[1]))
    m = re.fullmatch(rb"DM\t(POWER|DIM)\t([0-3])\t(-?[0-9]{1,2})", line)
    if m and int(m[2]) < count:
        op, i, value = m[1].decode(), int(m[2]), int(m[3])
        if (op == "POWER" and value in (0, 1)) or (op == "DIM" and 0 < abs(value) <= 50):
            return (i, op, value)
    return None


def settings(path):
    config = json.loads(Path(path).read_text(encoding="utf-8-sig"))
    lamps = config.get("lights", [])
    if len(lamps) > 4:
        raise ValueError("Set up at most four lights")
    for item in lamps:
        ip = IPv4Address(item["host"])
        if not ip.is_private or ip.is_loopback or ip.is_unspecified or ip.is_reserved:
            raise ValueError("Enter each light's private IPv4 address")
        if not clean(item["name"], 16):
            raise ValueError("Choose a short name for each light")
    return config["port"], bool(config.get("media", True)), lamps


async def receive(queue, delay):
    try:
        return await asyncio.wait_for(queue.get(), delay)
    except asyncio.TimeoutError:
        return "", 0


class Windows:
    def __init__(self):
        # COM multithreaded apartment for the asyncio thread, before importing comtypes.
        sys.coinit_flags = 0
        from pycaw.pycaw import AudioUtilities
        from winrt.windows.media.control import (
            GlobalSystemMediaTransportControlsSessionManager as Manager,
            GlobalSystemMediaTransportControlsSessionPlaybackStatus as Status,
        )
        self.audio = AudioUtilities
        self.Manager = Manager
        self.playing = Status.PLAYING
        self.manager = None

    def volume(self, delta):
        output = self.audio.GetSpeakers().EndpointVolume
        current = round(output.GetMasterVolumeLevelScalar() * 100)
        if delta:
            current = min(100, max(0, current + delta))
            output.SetMasterVolumeLevelScalar(current / 100.0, None)
        return current

    async def status(self, op):
        if self.manager is None:
            self.manager = await self.Manager.request_async()
        session = self.manager.get_current_session()
        if session is None:
            return 0, "", ""
        if op == "PLAY":
            await session.try_toggle_play_pause_async()
        elif op == "NEXT":
            await session.try_skip_next_async()
        info = await session.try_get_media_properties_async()
        playing = session.get_playback_info().playback_status == self.playing
        return 2 if playing else 1, clean(info.title, 48) or "Untitled", clean(info.artist, 40)


async def music(queue, send):
    backend = Windows()
    op, value = "", 0
    status, title, artist = 0, "", ""
    while True:
        try:
            volume = backend.volume(value if op == "VOL" else 0)
        except Exception:
            volume = -1
        if op != "VOL":
            try:
                status, title, artist = await asyncio.wait_for(backend.status(op), 3)
            except Exception as exc:
                print("Media session unavailable:", type(exc).__name__)
                backend.manager = None
                status, title, artist = 0, "", ""
        send(frame("M", status, volume, title, artist))
        op, value = await receive(queue, 1)


async def lamp_action(device, op, value):
    await device.update()
    feature = device.features.get("brightness")
    if op == "POWER":
        await (device.turn_on() if value else device.turn_off())
    elif op == "DIM" and feature is not None:
        target = max(1, min(100, int(feature.value or 0) + value))
        if not device.is_on:
            await device.turn_on()
        await feature.set_value(target)
    if op:
        await device.update()
    return int(device.is_on), int(feature.value or 0) if feature is not None else -1


async def close_device(device):
    if device is not None:
        with suppress(Exception):
            await asyncio.wait_for(device.disconnect(), 2)


async def light(index, count, item, queue, send):
    from kasa import Discover
    name = clean(item["name"], 16)
    device = None
    op, value = "", 0
    try:
        while True:
            try:
                if device is None:
                    auth = {}
                    if os.getenv("KASA_USERNAME") and os.getenv("KASA_PASSWORD"):
                        auth = dict(username=os.environ["KASA_USERNAME"], password=os.environ["KASA_PASSWORD"])
                    device = await asyncio.wait_for(Discover.discover_single(item["host"], **auth), 6)
                power, level = await asyncio.wait_for(lamp_action(device, op, value), 5)
            except Exception as exc:
                print("Lamp", index + 1, "unavailable:", type(exc).__name__)
                power, level = -1, -1
                await close_device(device)
                device = None
                while not queue.empty():
                    queue.get_nowait()
            send(frame("L", count, index, power, level, name))
            op, value = await receive(queue, 4)
            if op == "DIM":
                # Coalesce a burst of detents before contacting the bulb.
                await asyncio.sleep(.09)
                while not queue.empty():
                    following, delta = queue.get_nowait()
                    if following == "POWER":
                        op, value = following, delta
                        break
                    value += delta
    finally:
        await close_device(device)


async def connected(port, enable_media, lamps):
    queues = {i: asyncio.Queue(20) for i in range(len(lamps))}
    tasks = []
    if enable_media:
        queues["music"] = asyncio.Queue(20)
        tasks.append(asyncio.create_task(music(queues["music"], port.write)))
    for i, item in enumerate(lamps):
        tasks.append(asyncio.create_task(light(i, len(lamps), item, queues[i], port.write)))
    buffer = bytearray()
    discard = False
    try:
        if not lamps:
            port.write(frame("L", 0, 0, -1, -1, ""))
        while True:
            for task in tasks:
                if task.done():
                    task.result()
            for b in port.read(1024):
                if b == 10:
                    cmd = None if discard else parse(bytes(buffer).rstrip(b"\r"), len(lamps))
                    if cmd and cmd[0] in queues and not queues[cmd[0]].full():
                        queues[cmd[0]].put_nowait(cmd[1:])
                    buffer.clear()
                    discard = False
                elif len(buffer) < 80:
                    buffer.append(b)
                else:
                    discard = True
            await asyncio.sleep(.015)
    finally:
        for task in tasks:
            task.cancel()
        await asyncio.gather(*tasks, return_exceptions=True)


async def run(config):
    import serial
    name, media, lamps = settings(config)
    if media and sys.platform != "win32":
        raise SystemExit("For a lights-only bridge, set media to false")
    while True:
        try:
            with serial.Serial(name, 115200, timeout=0, write_timeout=.5) as port:
                print("DeskMonitor on", name, "• Ctrl+C to disconnect")
                await connected(port, media, lamps)
        except serial.SerialException:
            print("USB unavailable. Retrying in 3 seconds.")
            await asyncio.sleep(3)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", default=Path(__file__).with_name("bridge.json"))
    with suppress(KeyboardInterrupt):
        asyncio.run(run(parser.parse_args().config))
