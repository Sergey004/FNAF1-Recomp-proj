#!/bin/sh
# bake the mega font atlas (the port's UI face + the faces the CTF games
# ask for). Run from FNAF1-Recomp-proj/:
#
#   sh tools/bake_font_atlas.sh
#
# v2.160: every face now resolves through `pick` — the WINDOWS ORIGINAL
# from fonts/Windows/ (the user's system: copied out of C:\Windows\Fonts,
# not committed, see the repository NOTICE) when it is there, and the FREE
# substitute from fonts/Fonts/ otherwise (fonts/FONT-MAPPING.csv names the
# substitute for every CTF face).  So the atlas bakes on any machine and
# uses the real Windows faces wherever the system has them.
#
# The face order is the block order in the atlas, and the names end up in
# g_fontFaceNames[].
#
# vga866.fon is a WINDOWS RASTER font (the CTF "Terminal" face): the real
# VGA 8x12 cells, baked 1:1. It needs freetype-py (pip install freetype-py).
#
# The advances are AUTO: a monospace face (Consolas) keeps the fixed 10 px
# cell advance the port's own UI is laid out for, a proportional face gets
# its own per-glyph advances.
set -e

# pick <free fallback> [windows candidates...] — the Windows original when
# the user's system has it, else the free substitute.
pick() {
    fallback="$1"
    shift
    for f in "$@"; do
        if [ -f "$f" ]; then echo "$f"; return; fi
    done
    echo "$fallback"
}

python3 tools/gen_font_atlas.py \
    "$(pick fonts/Fonts/General/DejaVuSansMono.ttf fonts/Windows/consola.ttf)" \
    "$(pick fonts/Fonts/General/NotoSans-Regular.ttf fonts/Windows/tahoma.ttf)" \
    "$(pick fonts/Fonts/Metric/LiberationSerif-Regular.ttf fonts/Windows/times.ttf)" \
    "$(pick fonts/Fonts/Metric/LiberationSans-Regular.ttf fonts/Windows/arial.ttf)" \
    "$(pick fonts/Fonts/General/DejaVuSans.ttf fonts/Windows/verdana.ttf)" \
    "$(pick fonts/Fonts/Extras/Lato-Regular.ttf fonts/Windows/trebuc.ttf)" \
    "$(pick fonts/Fonts/Metric/LiberationSansNarrow-Regular.ttf fonts/Windows/ARIALN.TTF):14:Arial Narrow" \
    "$(pick fonts/Fonts/Display/EBGaramond12-Regular.ttf fonts/Windows/BKANT.TTF)" \
    "$(pick fonts/Fonts/Script/LobsterTwo-Italic.otf fonts/Windows/ITCEDSCR.TTF)" \
    "$(pick fonts/Fonts/General/NotoSans-Regular.ttf fonts/Windows/l_10646.ttf)" \
    "$(pick fonts/Fonts/Extras/PTN57F.ttf fonts/Windows/TCM_____.TTF):14:Tw Cen MT Condensed" \
    "$(pick fonts/Fonts/General/NotoSerif-Regular.ttf fonts/Windows/SitkaVF.ttf):14:Sitka Text" \
    "$(pick fonts/Windows/vga866.fon fonts/Windows/app866.fon):Terminal" \
    fonts/Fonts/Display/LcdSolid-VPzB.ttf \
    "fonts/Fonts/Display/5computers-in-love/5computers-in-love.ttf" \
    "fonts/Fonts/Display/OCR A Extended Regular.ttf" \
    "fonts/Fonts/Display/OCR A Std.ttf" \
    "$(pick fonts/Fonts/General/NotoSans-Regular.ttf fonts/Windows/WASCOSANS.TTF fonts/Windows/WascoSans.ttf):14:Wasco Sans" \
    --out include/font_atlas.h
