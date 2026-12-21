#!/usr/bin/env python3
"""Packs the frames from tools/host/simframes into files for the web simulator.

Usage: pack.py <frames dir> <out dir>

Writes:
  sheet.png       every still frame, 320x240 tiles, 10 per row (layout in manifest.json)
  overlays.png    toasts and the honk bubble, cut out with transparency
  drive-<id>.mp4  the Drive animation for each scenario, 2x nearest-neighbour so
                  4:2:0 colour subsampling lands on whole pixels
  strips.png      the printed strips, copied from docs/previews
  manifest.json   where everything is
Needs Pillow and ffmpeg.
"""
import json
import os
import shutil
import subprocess
import sys

from PIL import Image, ImageChops

W, H = 320, 240
SCENARIOS = ["wed-before", "wed-shift", "sat-off"]
STILLS = (["today_0", "today_1", "week", "weather", "print_idle_0", "print_idle_1", "print_connecting"]
          + ["print_%d" % p for p in range(0, 101, 10)] + ["print_done", "drive_000"])
PER_SCENARIO = 20  # slots per scenario, so each scenario starts a fresh pair of rows
COLS = 10
TOASTS = ["refresh", "nextweek", "printing", "already"]
MAGENTA = (255, 0, 255)


def main(src, out):
    os.makedirs(out, exist_ok=True)
    load = lambda name: Image.open(os.path.join(src, name + ".png")).convert("RGB")
    manifest = {"tile": [W, H], "cols": COLS, "stills": {}, "overlays": {}, "videos": {}, "fps": 25}

    # Stills.
    rows = (len(SCENARIOS) * PER_SCENARIO + COLS - 1) // COLS
    sheet = Image.new("RGB", (COLS * W, rows * H))
    for s, sid in enumerate(SCENARIOS):
        manifest["stills"][sid] = {}
        for i, name in enumerate(STILLS):
            g = s * PER_SCENARIO + i
            sheet.paste(load(sid + "_" + name), ((g % COLS) * W, (g // COLS) * H))
            manifest["stills"][sid][name] = g
    save_indexed(sheet, os.path.join(out, "sheet.png"))

    # Overlays: each is a cut-out with the spot it goes on the 320x240 screen.
    cuts = []
    for t in TOASTS:
        im = load("toast_" + t).convert("RGBA")
        px = im.load()
        for y in range(H):
            for x in range(W):
                if px[x, y][:3] == MAGENTA:
                    px[x, y] = (0, 0, 0, 0)
        cuts.append(("toast_" + t, im.crop(im.getbbox()), im.getbbox()))
    # Honk: pixels that differ from the plain frame in any scenario, plus the solid box.
    mask = None
    for sid in SCENARIOS:
        diff = ImageChops.difference(load(sid + "_drive_honk"), load(sid + "_drive_000")).convert("L")
        diff = diff.point(lambda v: 255 if v else 0)
        mask = diff if mask is None else ImageChops.lighter(mask, diff)
    box = mask.getbbox()
    bx, by = box[0], box[1]
    mask.paste(255, (bx, by, bx + 52, by + 16))  # the bubble's rectangle (see w_drive.cpp)
    honk = load(SCENARIOS[0] + "_drive_honk").convert("RGBA")
    honk.putalpha(mask)
    cuts.append(("honk", honk.crop(box), box))

    ow = max(c[1].width for c in cuts)
    oh = sum(c[1].height for c in cuts)
    over = Image.new("RGBA", (ow, oh), (0, 0, 0, 0))
    y = 0
    for name, im, bb in cuts:
        over.paste(im, (0, y))
        manifest["overlays"][name] = {"sx": 0, "sy": y, "w": im.width, "h": im.height, "x": bb[0], "y": bb[1]}
        y += im.height
    over.save(os.path.join(out, "overlays.png"), optimize=True)

    # Drive clips.
    for sid in SCENARIOS:
        name = "drive-%s.mp4" % sid
        subprocess.run([
            "ffmpeg", "-loglevel", "error", "-y", "-framerate", "25",
            "-i", os.path.join(src, sid + "_drive_%03d.png"),
            "-vf", "scale=640:480:flags=neighbor,format=yuv420p",
            "-c:v", "libx264", "-preset", "slow", "-crf", "16", "-tune", "animation",
            "-movflags", "+faststart", "-an", os.path.join(out, name)], check=True)
        manifest["videos"][sid] = name

    here = os.path.dirname(os.path.abspath(__file__))
    shutil.copy(os.path.join(here, "../../docs/previews/strips-2026-12-14.png"), os.path.join(out, "strips.png"))
    with open(os.path.join(out, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=1)
    for f in sorted(os.listdir(out)):
        print("%-24s %8d" % (f, os.path.getsize(os.path.join(out, f))))


def save_indexed(im, path):
    colors = im.getcolors(256)
    if colors is not None:
        # Few enough colours for an exact palette image.
        p = Image.new("P", im.size)
        palette = [c for _, c in colors]
        flat = [v for c in palette for v in c]
        p.putpalette(flat + [0] * (768 - len(flat)))
        lut = {c: i for i, c in enumerate(palette)}
        pixels = im.get_flattened_data() if hasattr(im, "get_flattened_data") else im.getdata()
        p.putdata([lut[c] for c in pixels])
        p.save(path, optimize=True)
    else:
        im.save(path, optimize=True)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
