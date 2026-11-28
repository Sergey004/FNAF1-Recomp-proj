#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Render a preview sheet of the baked mega atlas (docs/fonts-preview.png):
one line of sample text per face, drawn exactly the way TextRenderer draws
it (the atlas cells + the per-face advances).

    python3 tools/preview_font_atlas.py [--out docs/fonts-preview.png]
"""
import io
import os
import re
import sys

from PIL import Image, ImageDraw

HEADER = "include/font_atlas.h"
CELL, COLS, ROWS, FIRST, COUNT = 16, 10, 10, 32, 95
FACE_COLS = 6
SAMPLE = "Hello, World! 123"


def load(path):
    src = open(path, encoding="utf-8").read()
    m = re.search(r"static const unsigned char g_fontAtlasPng\[FONT_ATLAS_PNG_SIZE\] = \{(.*?)\};",
                  src, re.S)
    png = bytes(int(x, 16) for x in re.findall(r"0x([0-9A-F]{2})", m.group(1)))
    names = [s.strip().strip(",").strip('"') for s in
             re.search(r"g_fontFaceNames\[FONT_ATLAS_FACES\] = \{(.*?)\};", src, re.S)
             .group(1).strip().split("\n")]
    adv = re.search(r"g_fontAdvances\[FONT_ATLAS_FACES\]\[FONT_ATLAS_COUNT\] = \{(.*?)\n\};",
                    src, re.S).group(1)
    rows = [[int(x) for x in re.findall(r"\d+", br)]
            for br in re.findall(r"\{([^{}]*)\}", adv)]
    return Image.open(io.BytesIO(png)).convert("RGBA"), names, rows


def main():
    out = "docs/fonts-preview.png"
    args = sys.argv[1:]
    if "--out" in args:
        out = args[args.index("--out") + 1]
    atlas, names, adv = load(HEADER)
    line_h = 26
    img = Image.new("RGBA", (1100, len(names) * line_h + 20), (28, 28, 34, 255))
    d = ImageDraw.Draw(img)
    for fi, name in enumerate(names):
        fx = (fi % FACE_COLS) * COLS * CELL
        fy = (fi // FACE_COLS) * ROWS * CELL
        y = 10 + fi * line_h
        d.text((10, y - 1), name + ":", fill=(130, 200, 255, 255))
        x = 190
        for ch in SAMPLE:
            i = ord(ch) - FIRST
            c, r = i % COLS, i // COLS
            cell = atlas.crop((fx + c * CELL, fy + r * CELL,
                               fx + c * CELL + CELL, fy + r * CELL + CELL))
            img.alpha_composite(cell, (x, y))
            x += adv[fi][i]
    d.text((10, len(names) * line_h + 4),
           "the mega atlas - one 160x160 block per face (the port's UI face is Consolas)",
           fill=(150, 150, 160, 255))
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    img.save(out)
    print("wrote %s (%d faces)" % (out, len(names)))


if __name__ == "__main__":
    main()
