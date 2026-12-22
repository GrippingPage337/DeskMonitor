import unittest
from types import SimpleNamespace
from unittest.mock import AsyncMock, Mock
from pathlib import Path
import bridge


class Protocol(unittest.TestCase):
    def test_filter(self):
        for data in (b"OFF", b"REFRESH", b"DM\tPRINT", b"DM\tVOL\t-21", b"DM\tPOWER\t2\t1",
                     b"DM\tVOL\t0", b"DM\tNEXT\n", b"DM\tPOWER\t0\t2", b"DM\tDIM\t0\t51"):
            self.assertIsNone(bridge.parse(data, 2))

    def test_transport(self):
        self.assertEqual(bridge.parse(b"DM\tPLAY", 0), ("music", "PLAY", 0))
        self.assertEqual(bridge.parse(b"DM\tNEXT", 0), ("music", "NEXT", 0))
        self.assertEqual(bridge.parse(b"DM\tVOL\t-4", 0), ("music", "VOL", -4))

    def test_lights(self):
        self.assertEqual(bridge.parse(b"DM\tPOWER\t1\t0", 2), (1, "POWER", 0))
        self.assertEqual(bridge.parse(b"DM\tDIM\t3\t-5", 4), (3, "DIM", -5))

    def test_safe_text(self):
        title = bridge.clean("Björk\t \nNEW\rSong", 10)
        self.assertEqual(title, "Bjork NEW ")
        self.assertEqual(bridge.frame("M", 2, 25, title, ""), b"DM\tM\t2\t25\tBjork NEW \t\n")

    def test_config(self):
        port, media, lights = bridge.settings(Path(__file__).with_name("bridge.example.json"))
        self.assertEqual((port, media, len(lights)), ("COM7", True, 0))


class Devices(unittest.IsolatedAsyncioTestCase):
    async def test_dim(self):
        feature = SimpleNamespace(value=95, set_value=AsyncMock())
        lamp = SimpleNamespace(features={"brightness": feature}, is_on=False,
                               turn_on=AsyncMock(), update=AsyncMock())
        await bridge.lamp_action(lamp, "DIM", 20)
        feature.set_value.assert_awaited_once_with(100)
        lamp.turn_on.assert_awaited_once()
        self.assertEqual(lamp.update.await_count, 2)

    async def test_switch(self):
        lamp = SimpleNamespace(features={}, is_on=True, turn_off=AsyncMock(), update=AsyncMock())
        await bridge.lamp_action(lamp, "POWER", 0)
        lamp.turn_off.assert_awaited_once()
        self.assertEqual(await bridge.lamp_action(lamp, "DIM", 5), (1, -1))

    async def test_media(self):
        player = bridge.Windows.__new__(bridge.Windows)
        player.playing = 4
        session = Mock()
        session.try_toggle_play_pause_async = AsyncMock()
        session.try_skip_next_async = AsyncMock()
        session.try_get_media_properties_async = AsyncMock(return_value=SimpleNamespace(title="A", artist="B"))
        session.get_playback_info.return_value.playback_status = 4
        player.manager = Mock()
        player.manager.get_current_session.return_value = session
        self.assertEqual(await player.status("NEXT"), (2, "A", "B"))
        session.try_skip_next_async.assert_awaited_once()
        session.try_toggle_play_pause_async.assert_not_awaited()
        await player.status("PLAY")
        session.try_toggle_play_pause_async.assert_awaited_once()
        player.manager.get_current_session.return_value = None
        self.assertEqual(await player.status("PLAY"), (0, "", ""))

    def test_volume(self):
        player = bridge.Windows.__new__(bridge.Windows)
        player.audio = Mock()
        output = player.audio.GetSpeakers.return_value.EndpointVolume
        output.GetMasterVolumeLevelScalar.return_value = .98
        self.assertEqual(player.volume(6), 100)
        output.SetMasterVolumeLevelScalar.assert_called_once_with(1.0, None)


if __name__ == "__main__":
    unittest.main()
