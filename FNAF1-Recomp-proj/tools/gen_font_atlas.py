#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Regenerate include/font_atlas.h — the bitmap font atlas used by TextRenderer.

v2.137: the atlas is a MEGA atlas: every face gets its own block of glyph
cells (a 10x10 grid of 16x16 cells, ASCII 32..126), the blocks are laid
out in a grid inside ONE png - the same idea the Clickteam games use
(a QuickFont is one sheet of cells). One texture, one decode, many faces.

The face names and the per-face, per-glyph advances live in the header;
the renderer picks the face with TextRenderer::SetFace().

Usage:
    python3 gen_font_atlas.py <font.ttf[:size[:Name]]> [<font.ttf[:size[:Name]]> ...]
                              [--out font_atlas.h] [--proportional|--fixed]

    --proportional   bake every face's own advances (the default is AUTO:
                     a monospace face keeps the fixed 10 px cell advance the
                     port's UI is laid out for, a proportional face gets its
                     own per-glyph advances).
    --fixed          bake every face with the fixed 10 px advance (the old
                     behaviour).
    --out FILE       the header to write (default include/font_atlas.h)

A ".fon" argument is a WINDOWS RASTER font (vga866.fon -> "Terminal"): its
glyphs are read with freetype-py (pip install freetype-py) and baked 1:1
into the 16 px cells - the real VGA 8x12 terminal cell, like the CTF games
asked the OS for.

The faces themselves come from fonts/ (the free substitutes) or
fonts/Windows/ (the matching Windows originals) - see
fonts/FONT-MAPPING.csv.
"""
import math
import sys
import io
from PIL import Image, ImageDraw, ImageFont

CELL = 16
COLS = 10
ROWS = 10
FIRST = 32
COUNT = 95
BLOCK = COLS * CELL          # 160 px per face block
FACE_COLS = 6                # the face blocks per atlas row
DEFAULT_SIZE = 14
DEFAULT_ADVANCE = 10         # the fallback advance (unknown chars)


def build_face(ttf_path, font_size, proportional):
    """One face block (160x160) + its per-glyph advances."""
    # The 16 px cell must hold the WHOLE INK of the face - a face that does
    # not fit loses its descenders (the underscore, the tail of g/p/y)
    # BELOW the cell: they come out as empty cells. So step the size down
    # until the INK (not the em box - the em box of Lucida Sans Unicode is
    # huge) fits in the cell.
    size = font_size
    font = ImageFont.truetype(ttf_path, size)
    boxes = []
    while True:
        ascent, descent = font.getmetrics()
        boxes = [font.getbbox(chr(FIRST + i)) for i in range(COUNT)]
        ink_top = min(b[1] for b in boxes)
        ink_bot = max(b[3] for b in boxes)
        ink_left = min(b[0] for b in boxes)
        ink_right = max(b[2] for b in boxes)
        if ((ink_bot - ink_top) <= CELL - 1 and
                (ink_right - ink_left) <= CELL) or size <= 8:
            break
        size -= 1
        font = ImageFont.truetype(ttf_path, size)
    # Consistent BASELINE inside every 16px cell (bbox-centering made
    # glyphs "dance" vertically): the tallest ink sits on row 0 and the
    # descenders stay inside the cell.
    baseline = ascent - ink_top
    if baseline + (ink_bot - ascent) > CELL - 1:
        baseline = CELL - 1 - (ink_bot - ascent)

    # AUTO: a monospace face keeps the fixed 10 px advance (the port's own
    # UI is laid out for it), a proportional face gets its own advances.
    if proportional == "auto":
        mono = abs(font.getlength("i") - font.getlength("W")) < 0.5
        proportional = not mono

    block = Image.new("RGBA", (BLOCK, BLOCK), (0, 0, 0, 0))
    d = ImageDraw.Draw(block)
    advances = []
    for i in range(COUNT):
        ch = chr(FIRST + i)
        col, row = i % COLS, i // COLS
        x0 = col * CELL
        if proportional:
            adv = int(round(font.getlength(ch)))
            adv = max(1, min(CELL, adv))
        else:
            adv = DEFAULT_ADVANCE
        advances.append(adv)
        if ch == ' ':
            continue
        if proportional:
            # the glyph sits at its own left bearing: the pen advances by
            # the face's advance, so the cell must keep the bearing's offset
            bbox = font.getbbox(ch)
            x = x0 + (bbox[0] if bbox else 0)
        else:
            # the monospace look the port is tuned for: the glyph is centred
            # in its cell and every cell advances by the same amount
            x = x0 + (CELL - font.getlength(ch)) / 2.0
        y = row * CELL + baseline
        # "ls" = left-baseline -> every glyph's baseline sits on the same line.
        d.text((x, y), ch, font=font, fill=(255, 255, 255, 255), anchor="ls")
    return block, advances


# the raster fonts (vga866.fon) sit on their own baseline: the VGA cell is
# 8x12 with the baseline on row 10 and 2 descender rows below it.
RASTER_BASELINE = 10


def build_raster_face(fon_path):
    """One face block from a Windows RASTER font (the CTF "Terminal").

    The glyphs are the real VGA 8x12 cells, baked 1:1 - the atlas cell is
    16x16, so the 8 px wide glyph sits on the left of its cell and the
    advance is the font's own (8 px).
    """
    try:
        import freetype
    except ImportError:
        sys.exit("the raster face %s needs freetype-py (pip install freetype-py)"
                 % fon_path)
    face = freetype.Face(fon_path)
    block = Image.new("RGBA", (BLOCK, BLOCK), (0, 0, 0, 0))
    d = ImageDraw.Draw(block)
    advances = []
    for i in range(COUNT):
        ch = chr(FIRST + i)
        col, row = i % COLS, i // COLS
        face.load_char(ord(ch), freetype.FT_LOAD_RENDER)
        glyph = face.glyph
        bm = glyph.bitmap
        adv = int(round(glyph.advance.x / 64.0))
        advances.append(max(1, min(CELL, adv)))
        if bm.width <= 0 or bm.rows <= 0:
            continue
        for y in range(bm.rows):
            line = bm.buffer[y * bm.pitch:(y + 1) * bm.pitch]
            if not line:
                continue
            bits = line[0] if bm.pixel_mode == 1 else 0xFF   # MONO = 1 bit/px
            for x in range(bm.width):
                if bm.pixel_mode == 1:
                    if not (bits & (0x80 >> x)):
                        continue
                px = col * CELL + glyph.bitmap_left + x
                py = row * CELL + RASTER_BASELINE - glyph.bitmap_top + y
                if 0 <= px < BLOCK and 0 <= py < BLOCK:
                    d.point((px, py), fill=(255, 255, 255, 255))
    return block, advances


def build_atlas(faces, proportional):
    """faces: [(path, size, name)] -> (atlas image, [advances per face])."""
    rows = int(math.ceil(len(faces) / float(FACE_COLS)))
    atlas = Image.new("RGBA", (BLOCK * FACE_COLS, BLOCK * rows), (0, 0, 0, 0))
    all_advances = []
    for i, (path, size, _name) in enumerate(faces):
        if path.lower().endswith(".fon"):
            block, advances = build_raster_face(path)
        else:
            block, advances = build_face(path, size, proportional)
        atlas.paste(block, ((i % FACE_COLS) * BLOCK, (i // FACE_COLS) * BLOCK))
        all_advances.append(advances)
    return atlas, all_advances


def emit_header(png_bytes, faces, all_advances, out_path):
    lines = []
    lines.append("/**")
    lines.append(" * font_atlas.h -- generated by tools/gen_font_atlas.py, do not edit.")
    lines.append(" *")
    lines.append(" * One RGBA png, white glyphs on transparent: a MEGA atlas.")
    lines.append(" * Every face owns a %dx%d block of %dx%d cells" %
                 (COLS * CELL, ROWS * CELL, CELL, CELL))
    lines.append(" * (ASCII %d..%d); the blocks sit %d per row." %
                 (FIRST, FIRST + COUNT - 1, FACE_COLS))
    lines.append(" *")
    lines.append(" *   - the per-face, per-glyph advance is in g_fontAdvances[][]")
    lines.append(" *   - the face names are in g_fontFaceNames[]")
    lines.append(" *   - decoded at runtime via D3DXCreateTextureFromFileInMemoryEx")
    lines.append(" *     (verified present in the Xbox 360 XDK d3dx9tex.h)")
    lines.append(" */")
    lines.append("#pragma once")
    lines.append("")
    lines.append("#include <basetsd.h>")
    lines.append("")
    lines.append("#define FONT_ATLAS_CELL      %d" % CELL)
    lines.append("#define FONT_ATLAS_ADVANCE   %d" % DEFAULT_ADVANCE)
    lines.append("#define FONT_ATLAS_COLS      %d" % COLS)
    lines.append("#define FONT_ATLAS_ROWS      %d" % ROWS)
    lines.append("#define FONT_ATLAS_FIRST     %d" % FIRST)
    lines.append("#define FONT_ATLAS_COUNT     %d" % COUNT)
    lines.append("#define FONT_ATLAS_FACES     %d" % len(faces))
    lines.append("#define FONT_ATLAS_FACE_COLS %d" % FACE_COLS)
    lines.append("#define FONT_ATLAS_PNG_SIZE  %d" % len(png_bytes))
    lines.append("")
    lines.append("static const unsigned char g_fontAtlasPng[FONT_ATLAS_PNG_SIZE] = {")
    for pos in range(0, len(png_bytes), 16):
        chunk = png_bytes[pos:pos + 16]
        hexs = ", ".join("0x%02X" % b for b in chunk)
        lines.append("    %s," % hexs)
    lines.append("};")
    lines.append("")
    lines.append("// the face names (the order matches the blocks in the png)")
    lines.append("static const char* const g_fontFaceNames[FONT_ATLAS_FACES] = {")
    for _path, _size, name in faces:
        lines.append("    \"%s\"," % name)
    lines.append("};")
    lines.append("")
    lines.append("// the per-face, per-glyph advance (in atlas pixels)")
    lines.append("static const unsigned char g_fontAdvances[FONT_ATLAS_FACES][FONT_ATLAS_COUNT] = {")
    for advances in all_advances:
        lines.append("    {")
        for pos in range(0, len(advances), 16):
            chunk = advances[pos:pos + 16]
            lines.append("        %s," % ", ".join("%d" % a for a in chunk))
        lines.append("    },")
    lines.append("};")
    lines.append("")
    open(out_path, "w").write("\n".join(lines))
    print("wrote %s (%d bytes, %d faces, %d glyphs each)"
          % (out_path, len(png_bytes), len(faces), COUNT))


def parse_face(arg):
    """face.ttf[:size] -> (path, size, name); the name is the family name"""
    path = arg
    size = DEFAULT_SIZE
    want = ""
    head, sep, tail = arg.rpartition(":")
    if sep and tail.isdigit():          # path:size
        size = int(tail)
        path = head
    elif sep:                          # path:size:Name
        path, sep2, size_text = head.rpartition(":")
        if not sep2:
            path, size_text = head, ""
        size = int(size_text) if size_text.isdigit() else size
        want = tail
    name = path.replace("\\", "/").split("/")[-1]
    for suffix in (".ttf", ".otf", ".TTF", ".OTF"):
        if name.endswith(suffix):
            name = name[:-len(suffix)]
            break
    if want:
        name = want
    else:
        try:
            # the font's own family name (what the game would ask for)
            fam = ImageFont.truetype(path, size).getname()[0]
            if fam:
                name = fam
        except Exception:
            pass
    return path, size, name


def main():
    args = sys.argv[1:]
    out = "include/font_atlas.h"
    proportional = "auto"
    faces = []
    i = 0
    while i < len(args):
        a = args[i]
        if a == "--out":
            i += 1
            out = args[i]
        elif a == "--proportional":
            proportional = True
        elif a == "--fixed":
            proportional = False
        else:
            faces.append(parse_face(a))
        i += 1
    if not faces:
        sys.exit("usage: gen_font_atlas.py <font.ttf[:size]> [...] "
                 "[--out header] [--proportional|--fixed]")
    atlas, all_advances = build_atlas(faces, proportional)
    buf = io.BytesIO()
    atlas.save(buf, format="PNG", optimize=True)
    emit_header(buf.getvalue(), faces, all_advances, out)


if __name__ == "__main__":
    main()
