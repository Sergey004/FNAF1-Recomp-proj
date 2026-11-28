#!/bin/sh
# bake the mega font atlas (the port's UI face + the faces the CTF games
# ask for). Run from FNAF1-Recomp-proj/:
#
#   sh tools/bake_font_atlas.sh
#
# The Windows originals come from fonts/Windows/ (copied from C:\Windows\Fonts
# - they are not committed, see the repository NOTICE); the free faces come
# from fonts/Fonts/. The face order is the block order in the atlas, and the
# names end up in g_fontFaceNames[].
#
# vga866.fon is a WINDOWS RASTER font (the CTF "Terminal" face): the real
# VGA 8x12 cells, baked 1:1. It needs freetype-py (pip install freetype-py).
#
# The advances are AUTO: a monospace face (Consolas) keeps the fixed 10 px
# cell advance the port's own UI is laid out for, a proportional face gets
# its own per-glyph advances.
set -e
python3 tools/gen_font_atlas.py \
    fonts/Windows/consola.ttf \
    fonts/Windows/tahoma.ttf \
    fonts/Windows/times.ttf \
    fonts/Windows/arial.ttf \
    fonts/Windows/verdana.ttf \
    fonts/Windows/trebuc.ttf \
    "fonts/Windows/ARIALN.TTF:14:Arial Narrow" \
    fonts/Windows/BKANT.TTF \
    fonts/Windows/ITCEDSCR.TTF \
    fonts/Windows/l_10646.ttf \
    "fonts/Windows/TCM_____.TTF:14:Tw Cen MT Condensed" \
    "fonts/Windows/SitkaVF.ttf:14:Sitka Text" \
    "fonts/Windows/vga866.fon:Terminal" \
    fonts/Fonts/Display/LcdSolid-VPzB.ttf \
    "fonts/Fonts/Display/5computers-in-love/5computers-in-love.ttf" \
    "fonts/Fonts/Display/OCR A Extended Regular.ttf" \
    "fonts/Fonts/Display/OCR A Std.ttf" \
    --out include/font_atlas.h
