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
    fonts/Fonts/Display/LcdSolid-VPzB.ttf \
    "fonts/Fonts/Display/5computers-in-love/5computers-in-love.ttf" \
    "fonts/Fonts/Display/OCR A Extended Regular.ttf" \
    "fonts/Fonts/Display/OCR A Std.ttf" \
    --out include/font_atlas.h
