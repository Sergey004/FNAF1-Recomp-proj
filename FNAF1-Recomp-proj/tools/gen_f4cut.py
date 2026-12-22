#!/usr/bin/env python3
"""
gen_f4cut.py — generate include/FNaF4Cutscenes.h from the FNAF4 dump.

The "Cutscenes" frame (12) is a 5120x3840 world: the house interior is
built from ~200 "Backdrop" tiles (the walls, the grass, the room pieces)
and "Quick Backdrop" rectangles (each with its own fill image, stretched to
its rect).  The port drew only the player, the boy, the talk box and the
WASD hint, so the whole house was missing (the cutscene rendered black).

The entries keep the dump's draw order (layer, then instance order); the
Backdrops use their image's natural size, the Quick Backdrops the size
from the object's quickBackdrop block.

Usage:  python3 gen_f4cut.py <dump_dir> <out_header>
"""
import json
import os
import re
import struct
import sys

ROW = re.compile(r'^\s*(\d+)\s+(.+?)\s+(\S+)\s+(-?\d+)\s+(\S+)\s+'
                  r'(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(\d+)\s*$')

# the world art lives on the three lower layers; layer 2 carries two more
# world pieces (the "wall 15" Backdrop at (2300,1860) and the Quick
# Backdrop 11 rect at (3040,1740)) plus the cutscene's own counters, the
# talk box and the test objects — those are filtered out by type below
# (v2.186: layer 2 was previously dropped wholesale, so "wall 15" never
# reached the port).
WORLD_LAYERS = (0, 1, 2)

# The scene bits of the cutscene's "scene" counter (the dump uses 0,1,2,3
# and 5; the port follows the same numbering).
SCENE_BIT = {0: 0x01, 1: 0x02, 2: 0x04, 3: 0x08, 5: 0x10}
ALL_SCENES = 0xFF

# The actors that the dump's events show/hide.  The visibility rules come
# from the frame-12 event groups (the group numbers are cited):
#   "boy"          g60  (the "view who" counter == 2 -> the scenes 1 and 3)
#   "foxscare"     g100 (the scene 1 + the player on the "fox trigger")
#   "bully2"       g101 (the scene 3 + the player on the "fox trigger 2")
#   "cry"          g74  (the counter of the "cry" object >= 5, set by the
#                        scare groups to 6)
#   "cry 3"        g133 (the text counter == 54 -> the scene 3)
#   "bullies carry"/"Active 22"  g148 (the text counter == 61 -> the scene 5)
#   "kid stuck"/"Active 23"      g156 (the text counter == 67 -> the scene 5)
# The rest of the visible actors have VisibleAtStart = true in
# application.json and are drawn in every scene.
EVENT_ACTORS = {
    'boy':           (1, SCENE_BIT[1] | SCENE_BIT[3]),
    'foxscare':      (2, SCENE_BIT[1]),
    'bully2':        (3, SCENE_BIT[3]),
    'cry':           (4, SCENE_BIT[1] | SCENE_BIT[3]),
    'cry 3':         (5, SCENE_BIT[3]),
    'bullies carry': (6, SCENE_BIT[5]),
    'Active 22':     (6, SCENE_BIT[5]),
    'kid stuck':     (7, SCENE_BIT[5]),
    'Active 23':     (7, SCENE_BIT[5]),
}

# The invisible helpers (the collision zones and the camera marker) are
# never drawn by the dump either: they have VisibleAtStart = false and no
# group shows them.
SKIP_ACTORS = {
    # the "boy" is the player's sprite: the dump moves it with the camera
    # (g60 puts it on the "screen follow"), so the renderer draws it
    'boy',
    'hitbox', 'feel top', 'feel bottom', 'feel right', 'feel left',
    'screen follow', 'fox trigger', 'fox trigger 2', 'honk',
    'area 1', 'area 2', 'enter', 'exit', 'block', 'block 2', 'block 3',
    'block 4', 'SF 3', 'SF 4', 'kid stuck ' if False else 'never',
}

# The dialogue: the frame-12 events carry the literal lines (act #88 "set
# paragraph text") with the "text" counter they belong to and the speaker
# color (act #83).  The port's script rows are the same lines in the same
# order, so the row index == the dump's line order and the dump's counter
# value is kept next to it (the actor visibility rules use it).
SCRIPT_SCENES = ((0, 4), (1, 8), (2, 11), (3, 9), (5, 10))


def png_size(path):
    with open(path, 'rb') as fh:
        head = fh.read(33)
    return struct.unpack('>II', head[16:24])


def read_script(dump):
    """the dialogue lines of the cutscene frame (the events' act #88)"""
    path = None
    for fn in os.listdir(os.path.join(dump, 'Events')):
        if fn.startswith('frame_12_') and fn.endswith('_events.txt'):
            path = os.path.join(dump, 'Events', fn)
            break
    if not path:
        return []
    txt = open(path, encoding='utf-8', errors='ignore').read()
    rows = []
    for part in re.split(r'\n\[Group (\d+)\]\n', txt)[1::2]:
        pass
    groups = re.split(r'\n\[Group (\d+)\]\n', txt)
    for i in range(1, len(groups), 2):
        body = groups[i + 1]
        if 'act #88' not in body:
            continue
        idx = None
        text = None
        color = 0xFFFFFFFF
        lines = body.split('\n')
        for n, l in enumerate(lines):
            l = l.strip()
            if l.startswith('- expr ==:') and idx is None:
                try:
                    idx = int(l.split(':', 1)[1].strip())
                except ValueError:
                    pass
            if 'act #88' in l:
                for k in range(n + 1, min(n + 4, len(lines))):
                    m = re.match(r'-\s*expr ==:\s*"(.*)"\s*$', lines[k].strip())
                    if m:
                        text = m.group(1)
                        break
            if 'act #83' in l:
                for k in range(n + 1, min(n + 4, len(lines))):
                    m = re.match(r'-\s*color RGB\((\d+),(\d+),(\d+)\)', lines[k].strip())
                    if m:
                        r, g, b = (int(x) for x in m.groups())
                        color = 0xFF000000 | (b << 16) | (g << 8) | r
                        break
        if text is not None:
            rows.append((idx, text, color))
    # the dump's counter jumps by two per line; the port's rows are the
    # lines in order, so the counter value is kept as the anchor
    rows.sort(key=lambda r: (r[0] if r[0] is not None else 0))
    out = []
    row = 0
    for scene, count in SCRIPT_SCENES:
        for _ in range(count):
            if row >= len(rows):
                break
            idx, text, color = rows[row]
            out.append((scene, idx, text, color))
            row += 1
    return out


def main():
    dump = sys.argv[1]
    out = sys.argv[2]
    d = json.load(open(os.path.join(dump, 'JSON', 'application.json')))
    objs = {o['handle']: o for o in d['objects']}

    path = None
    for fn in os.listdir(os.path.join(dump, 'FrameLayout')):
        if fn.startswith('frame_12_') and fn.endswith('.txt'):
            path = os.path.join(dump, 'FrameLayout', fn)
            break
    if not path:
        print('no Cutscenes layout')
        return

    sizes = {}

    def size_of(img):
        if img not in sizes:
            p = os.path.join(dump, 'Images', '%d.png' % img)
            sizes[img] = png_size(p) if os.path.exists(p) else (0, 0)
        return sizes[img]

    items = []
    actors = []
    for line in open(path, encoding='utf-8', errors='ignore'):
        m = ROW.match(line)
        if not m:
            continue
        obj, nm, typ, img, dumpfile, x, y, hx, hy, left, top, layer = m.groups()
        obj = int(obj)
        layer = int(layer)
        nm = nm.strip()
        oi = objs.get(obj, {})
        if typ == 'Active' and layer <= 2:
            # the scene's actors (the kids, the doors, the tears, the
            # bullies, Foxy's scare) — the dump's positions are the drawn
            # top-left corners
            if int(img) < 0 or nm in SKIP_ACTORS:
                continue
            w, h = size_of(int(img))
            vis = oi.get('common', {}).get('newFlags', {}).get('VisibleAtStart')
            ev, sc = EVENT_ACTORS.get(nm, (0, ALL_SCENES if vis else 0))
            if not vis and not ev:
                continue          # hidden and never shown -> not drawn
            actors.append((layer, int(img), int(left), int(top), w, h, sc, ev))
            continue
        if layer not in WORLD_LAYERS:
            continue
        if typ == 'QuickBackdrop':
            qb = oi.get('quickBackdrop') or {}
            qimg = qb.get('image')
            if not qimg:
                continue
            w = int(qb.get('width') or 0)
            h = int(qb.get('height') or 0)
            items.append((layer, int(qimg), int(left), int(top), w, h))
        elif typ == 'Backdrop':
            if int(img) < 0:
                continue
            w, h = size_of(int(img))
            items.append((layer, int(img), int(left), int(top), w, h))

    lines = []
    lines.append('/**')
    lines.append(' * FNaF4Cutscenes.h - GENERATED from the FNAF4 dump, do not edit.')
    lines.append(' *')
    lines.append(' * The "Cutscenes" frame (12) is a 5120x3840 world: the house')
    lines.append(' * interior is ~200 "Backdrop" tiles (the walls, the grass, the room')
    lines.append(' * pieces) plus the "Quick Backdrop" rectangles (each with its own')
    lines.append(' * fill image stretched to its rect).  The entries keep the dump\'s')
    lines.append(' * draw order (layer, then the instance order); the Backdrops use')
    lines.append(' * their image\'s natural size, the Quick Backdrops the size from the')
    lines.append(' * object\'s quickBackdrop block.')
    lines.append(' *')
    lines.append(' * Source: ctfak dump of "Five Nights at Freddys 4" -')
    lines.append(' * FrameLayout/frame_12_Cutscenes.txt + JSON/application.json.')
    lines.append(' * VS2010/C++03.')
    lines.append(' */')
    lines.append('#ifndef FNAF4_CUTSCENES_H')
    lines.append('#define FNAF4_CUTSCENES_H')
    lines.append('')
    lines.append('namespace fnaf {')
    lines.append('')
    lines.append('struct F4CutInst {')
    lines.append('    unsigned short img;')
    lines.append('    short x, y;')
    lines.append('    short w, h;')
    lines.append('};')
    lines.append('')
    lines.append('static const F4CutInst kF4CutWorld[] = {')
    for layer, img, x, y, w, h in items:
        lines.append('    { %d, %d, %d, %d, %d },' % (img, x, y, w, h))
    lines.append('};')
    lines.append('static const int kF4CutWorldCount = %d;' % len(items))
    lines.append('')
    lines.append('// the scene\'s ACTORS (the Active objects of the frame): the kids,')
    lines.append('// the doors, the tears, the bullies, Foxy\'s scare.  "sc" is the')
    lines.append('// scene bitmask (bit0=scene 0, bit1=1, bit2=2, bit3=3, bit4=5;')
    lines.append('// 0xFF = every scene) and "ev" the event id the renderer resolves:')
    lines.append('// 0 = always, 1 = the boy, 2 = the fox scare, 3 = the bully,')
    lines.append('// 4 = the cry, 5 = the cry 3, 6 = the bullies carry, 7 = the kid stuck.')
    lines.append('struct F4CutActor {')
    lines.append('    unsigned short img;')
    lines.append('    short x, y;')
    lines.append('    unsigned short w, h;')
    lines.append('    unsigned char  sc;')
    lines.append('    unsigned char  ev;')
    lines.append('};')
    lines.append('')
    lines.append('static const F4CutActor kF4CutActors[] = {')
    for layer, img, x, y, w, h, sc, ev in actors:
        lines.append('    { %d, %d, %d, %d, %d, 0x%02X, %d },' % (img, x, y, w, h, sc, ev))
    lines.append('};')
    lines.append('static const int kF4CutActorCount = %d;' % len(actors))
    lines.append('')
    script = read_script(dump)
    lines.append('// the dialogue: the frame-12 events carry the literal lines')
    lines.append('// (act #88) with the speaker color (act #83).  "idx" is the dump\'s')
    lines.append('// "text" counter value of the line (the actor rules use it).')
    lines.append('struct F4CsLine {')
    lines.append('    int          scene;')
    lines.append('    int          idx;')
    lines.append('    const char*  text;')
    lines.append('    unsigned int  color;')
    lines.append('};')
    lines.append('')
    lines.append('static const F4CsLine kF4CsScript[] = {')
    for scene, idx, text, color in script:
        esc = text.replace('\\', '\\\\').replace('"', '\\"')
        lines.append('    { %d, %d, "%s", 0x%08Xu },' % (scene, idx, esc, color))
    lines.append('};')
    lines.append('static const int kF4CsScriptCount = %d;' % len(script))
    lines.append('')
    lines.append('} // namespace fnaf')
    lines.append('')
    lines.append('#endif // FNAF4_CUTSCENES_H')
    lines.append('')

    with open(out, 'w') as fh:
        fh.write('\n'.join(lines))
    print('wrote %s (%d instances, %d actors, %d lines)' %
          (out, len(items), len(actors), len(script)))


if __name__ == '__main__':
    main()
