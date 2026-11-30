# FNAF 2 — the frame layers, everything's place (v2.145)

Read straight out of the dump (`application.json`: every frame carries a
`layers` array and every instance carries its `layer` index — 0-based
here, so "layer 1" below = the JSON's layer 0). The office frame is the
only deep one; everything else is a flat card.

## The summary (all 27 frames)

| frame | size | layers (coeff) | instances/layer |
|---|---|---|---|
| Frame 17 (warning) | 1024x768 | 1 | 8 on L1 |
| title | 1024x768 | 1 | 37 on L1 |
| what day (night card) | 1024x768 | 1 | 7 on L1 |
| **Frame 1 (the office)** | **1600x768** | **6: L1-L4 norm, L5-L6 parallax coeff 0** | 42/12/3/96/28/3 |
| static | 1024x768 | 1 | 4 |
| next day | 1024x768 | 1 | 29 |
| gameover | 1024x768 | 1 | 7 |
| wait | 1024x768 | 1 | 2 |
| ad (HELP WANTED) | 1024x768 | 1 | 1 |
| the end 1/2/3 | 1024x768 | 1 | 2 each |
| customize | 1024x768 | 1 | 70 |
| dream | **2500x768** | 3 (all norm) | 13/2/3 |
| error, error 2 | 1024x768 | 1 | 4 each |
| rare1 x3 | 1024x768 | 1 | 1 each |
| 8bit (SAVETHEM) | 1024x768 | 4 | 33/46/5/0 |
| end (6 AM chain) | 1024x768 | 2 | 16/1 |
| load x2 | 1024x768 | 2 | 18/1, 17/2 |
| minigame 1/2 | 1024x768 | 2 | 39/7, 47/8 |
| minigame 3 | **2048x768** | 3 | 69/8/1 |
| demo end | 1024x768 | 1 | 2 |

A layer with the X/Y **coefficient 0** ("parallax") does not scroll with
the room — a screen-fixed layer. Only the office frame has them.

## The office frame ("Frame 1", 1600x768) — the full map

### Layer 1 — the office base (42 instances, scrolls)

* **Active 16 (0,0) — the mega scene object**: anim 0 = img 92, the OFFICE
  PANORAMA; the event-driven anims 12+ = the camera room feeds (118 the
  stage with the toys, 38/39/32/33/41/50/77/81 the other rooms). The
  same one-object pattern as FNAF 1's Active 3.
* The office sprites: **Active 21** (430,466) = Balloon Boy in the office
  (img 221); **Active 19** (0,0) = Toy Bonnie's office scare (img 187);
  **Active 20** (0,0) = Mangle's cam-feed cells (218/217/78/219) — cam
  ONLY, group 372 hides it while viewing == 0; **paperpal** (972,192),
  **puppet in office** (1178,0) (img 185, the Puppet hanging),
  **yellowbear** (0,0) (img 520, the Golden poster bear),
  **JJ** (1106,714), **RWQFSFASXC** (0,0), **freddy under table**
  (1074,769).
* The light/flash objects: **left light** (147,429), **right light**
  (1444,427), **lights**, **blip 2**, **flip animation**, **flip down**,
  **mask come down**, **mask up**, **chicalookatyou**, **honk** (153,167),
  **ribbons1** (189,166), **midrange** (792,792).
* The extensions/counters (mostly parked off-screen): **Date & Time**
  (754,-294), **Ini** (-70,104), **day** (968,-238), **month** (968,-220),
  **night number** (-50,36), **camera follow** (392,775) /
  **camera follow 2** (500,785), and the AI counters at y≈900-980,
  x≈-270..-80: freddy/bonie/chica/foxy/BB/toy x3/mangle/golden AI.

### Layer 2 — the office desk props (12 instances, scrolls)

**frame** (0,0) — the `tksp` extension marker (no art); the desk toys:
**bonnie** (812,558), **chica** (740,584), **foxy** (876,592),
**toy bonnie** (1096,562), **freddy plush** (712,554), **golden fred**
(1282,600), **BB** (1052,590), **cupcake** (1164,582), **mic** (988,656),
**pumpkin** (810,605), **table fan** (568,766). These draw OVER the
layer-1 sprites (the plushies sit on the desk in front of the rooms).

### Layer 3 — the office effects (3 instances, scrolls)

**static** (0,0) — the noise/hallucination object: anim 0 = the 6-frame
noise cycle (332,334,328,329,330,331 @ speed 99), anims 12-15 = the
PUPPET FLASH frames (65 standing / 73 / 210 / 216 the face close-up) —
wired v2.143 (groups 609 + 365-371). Plus **lit?** (-152,281) and
**puppet kill** (-164,319) — the counters that drive the effect.

### Layer 4 — the monitor world (96 instances, scrolls)

Everything the monitor shows, at its dump position inside the 1600-wide
room (the port pans the window across it):

* **Active 3** (578,544) — anim 0 = img 19 (the feed frame the events
  re-target); the cam spot objects **cam 01..cam 12** (602..950, 390..660)
  — the animatronic position anchors;
* **Active 4..Active 14** — the map (727,499 = img 2), the cam label
  plates (Active 14 = the "CAM 0x" captions at 552,307; the imgs 19-30
  row), the name plate (552,307), the bezel (**Active 15** (0,0) = img 44);
* **Active 2** (710,545) — the small noise patch over the feed;
* the HUD: **AM** (955,78), **night** (996,58), **night text** (862,34),
  **time of the night** (942,102), **DEMO?** (-192,392),
  **signal out** (340,80), **press CTRL** (38,672);
* the music box set: **music button** (435,598), **music box counter**
  (292,590), **wind up text** (364,577), **click and hold text**
  (356,635), **close by** (669,606), **danger 2** (900,463);
* the kill/position machinery: **got you box** (670,681), **in office**
  (668,612), **hall stage 1/2** (668,481/550), **hall movement**
  (669,503), **hear footsteps** (670,533), **decide path** (-99,556),
  **office occupied** (-99,520), **drop everything** (-97,462),
  **close it all** (212,-132), **being attacked by** (212,-150),
  **who got you** (464,831), **viewing hall light** (464,849);
* the counters (parked off-screen): viewing, last viewed, lit? reads are
  layer 3; old/new/balloon/sock/golden/paper AI at x≈-100..-16;
* the 8-bit hooks: **String/String 2** (323,899 / 385,-341),
  **play voice 1..6** (-165..-167, 93..229), **new freddy/bonnie/chica/
  foxy + old x4 + balloon boy + old foxy + sockpuppet + golden + mike +
  paper pals** (576..842, 790..850) — the office-desk positions the
  characters occupy when they attack.

### Layer 5 — the monitor UI, SCREEN-FIXED (28 instances, coeff 0)

**battery life** (39,37), **rec** (71,117), **mute call** (232,57),
**Active 22** (51,23) (img 690, the "flashlight" hint), the scroll arrows
**scroll left/left 2/left 3** (166/133/100, 334) and **right/right 2/
right 3** (825/867/911, 334), the flip/mask buttons: **white button**
(748,725), **drop button** (456,729), **flip mask button** (251,725),
**flip panel button** (737,724), **red button** (198,727),
**button reset** (478,532), the toxic set **toxic** (-19,820) /
**toxic bar** (41,823), **red** (41,832), **maxed mask** (148,866), and
the timers **attack animation** (0,0), **check and move** (1,1018),
**got you stage** (1,990), **time allowed** (1,914), **time left**
(1,952), **test 1/3/4** (-80,193 / -112,790 / 178,1025).

### Layer 6 — the screen-fixed overlays (3 instances, coeff 0)

**mask** (163,801) (img 125 — the physical mask on the desk; the WORN
state is the last "mask come down" cell, img 88, full-screen),
**danger 1** (946,656) (the warning plates 494/495/496/497),
**make effect** (0,0).

## The other layered frames

* **dream** (2500x768): L1 = the walk scene (Active/Active 2, the Puppet,
  the yellow bear, the pan markers, blip flash 3), L2 = Active 3 + mask,
  L3 = blackout + cine + night number.
* **8bit** (SAVETHEM): L1 = the effects (the scanlines x3, the blood,
  blip spot, the phantoms, "you cant"), L2 = the world (the rooms, the
  characters, the barriers, the controls, freddy maker, gf), L3 = the
  frame counters (horizontal/vertical, new frame).
* **minigame 3** (2048x768): L1 = the world (69 objects: the heads, the
  car, the bear, the fireworks, the controls), L2 = the HUD (the timer,
  ready to move), L3 = attack animation.
* **end/load/minigame 1-2**: L1 = the content, L2 = the Backdrop.

## The port's draw order (the office) vs the dump

`FNaF2Render::RenderOffice` draws: the panorama (Active 16 anim 0 /
lit variants) -> the layer-1 sprites (BB 221, the yellow bear 520, the
paper pals 326, the Toy Bonnie scare 187) -> the danger darkening
(blackout 225 — the dump parks it at (1052,827) and the events move it
over the view) -> the mask overlay. The layer-2 desk props are drawn as
their own sprites too (v2.113: the fan 293, the plushies 601/603/604/
606/608, the cupcake 555, the pumpkin 503 — the dump's VisibleAtStart =
FALSE gates each behind its save flag, the fan is the only always-on
one), matching the dump's L1 < L2 order. The monitor (`RenderMonitor`)
draws layer 4's feed/map/labels, then layer 5's screen-fixed UI, and
the mask/flash overlays last — matching the dump's L4 < L5 < L6 order.


## The camera feeds — every cam, every cell (Active 16, v2.145)

The feeds are **baked into Active 16's animation cells**: one anim per
room per presence state (the animatronics are IN the room renders — no
separate sprites, except Mangle). The dispatch groups read `viewing`,
`lit?` (1 = normal, 0 = the blackout/battery-dead look) and the
character-at-spot conditions, and set the cell (the office groups
G44-G139). The cam NAMES come from the dump's own name plates (Active
14, imgs 46..61 — photo-verified; the numbering differs from the wiki):

| viewing | plate | who lives there (the group conditions) |
|---|---|---|
| 1 | Party Room 1 | Toy Chica |
| 2 | Party Room 2 | Withered Bonnie |
| 3 | Party Room 3 | the pass-through room |
| 4 | Party Room 4 | the pass-through room |
| 5 | Left Air Vent | BB (the crawl), Toy Chica |
| 6 | Right Air Vent | Toy Bonnie, Withered Chica, Mangle |
| 7 | Main Hall | Toy Chica, Withered Bonnie/Freddy |
| 8 | Parts/Service | the withered four |
| 9 | Show Stage | the toys |
| 10 | Game Area | Toy Freddy, BB |
| 11 | Prize Corner | the music box / the Puppet stages |
| 12 | Kid's Cove | Mangle (her start) |

**CAM 1 — Party Room 1** (the dark cell first, then the lit states):

- dark G100 anim 27 = img 174 — (nobody / base)
- lit  G101 anim 28 = img 189 — new chica NOT cam 01
- lit  G102 anim 51 = img 443 — new chica AT cam 01; old bonnie NOT cam 01
- lit  G103 anim 59 = img 197 — old bonnie AT cam 01

**CAM 2 — Party Room 2** (the dark cell first, then the lit states):

- dark G118 anim 33 = img 80 — old chica NOT cam 2
- dark G119 anim 65 = img 203 — old chica AT cam 2
- lit  G120 anim 34 = img 84 — new bonnie NOT cam 2; old chica NOT cam 2
- lit  G121 anim 44 = img 181 — new bonnie AT cam 2; old chica NOT cam 2
- lit  G122 anim 66 = img 204 — old chica AT cam 2

**CAM 3 — Party Room 3** (the dark cell first, then the lit states):

- dark G105 anim 29 = img 82 — old freddy NOT cam 3
- dark G106 anim 71 = img 209 — old freddy AT cam 3
- lit  G107 anim 30 = img 83 — new bonnie NOT cam 3; old freddy NOT cam 3
- lit  G108 anim 43 = img 85 — new bonnie AT cam 3; old freddy NOT cam 3
- lit  G109 anim 72 = img 213 — old freddy AT cam 3

**CAM 4 — Party Room 4** (the dark cell first, then the lit states):

- dark G110 anim 31 = img 43 — (nobody / base)
- lit  G111 anim 32 = img 45 — old chica NOT cam 4; paper pals AT cam 4
- lit  G112 anim 88 = img 333 — old chica NOT cam 4; paper pals NOT cam 4; new bonnie NOT cam 4
- lit  G113 anim 67 = img 205 — old chica AT cam 4
- lit  G114 anim 92 = img 148 — new chica AT cam 4; new bonnie NOT cam 4
- lit  G115 anim 91 = img 130 — new bonnie AT cam 4
- dark G116 anim 90 = img 129 — new bonnie AT cam 4

**CAM 5 — Left Air Vent** (the dark cell first, then the lit states):

- dark G56 anim 13 = img 38 — (nobody / base)
- lit  G57 anim 14 = img 39 — new chica NOT cam 5; old bonnie NOT cam 5; random image!=3
- lit  G58 anim 96 = img 523 — new chica NOT cam 5; old bonnie NOT cam 5; random image==3
- lit  G59 anim 52 = img 444 — new chica AT cam 5; old bonnie NOT cam 5
- lit  G60 anim 60 = img 198 — old bonnie AT cam 5
- lit  G61 anim 100 = img 381 — balloon boy AT cam 5

**CAM 6 — Right Air Vent** (the dark cell first, then the lit states):

- dark G64 anim 15 = img 32 — (nobody / base)
- lit  G65 anim 16 = img 33 — new bonnie NOT cam 6
- lit  G66 anim 45 = img 182 — new bonnie AT cam 6; old chica NOT cam 6
- lit  G67 anim 68 = img 206 — old chica AT cam 6
- lit  G68 anim 81 = img 222 — new foxy AT cam 6

**CAM 7 — Main Hall** (the dark cell first, then the lit states):

- dark G80 anim 21 = img 51 — new chica NOT cam 7
- dark G81 anim 48 = img 440 — new chica AT cam 7; old bonnie NOT cam 7
- dark G82 anim 21 = img 51 — new chica AT cam 7; old bonnie AT cam 7
- lit  G83 anim 22 = img 58 — new chica NOT cam 7
- lit  G84 anim 49 = img 442 — new chica AT cam 7; old bonnie NOT cam 7
- lit  G85 anim 57 = img 194 — old bonnie AT cam 7
- lit  G86 anim 70 = img 212 — old freddy AT cam 7; new chica NOT cam 7

**CAM 8 — Parts/Service** (the dark cell first, then the lit states):

- dark G87 anim 23 = img 37 — (nobody / base)
- lit  G88 anim 24 = img 18 — old bonnie AT cam 8
- lit  G89 anim 62 = img 200 — old bonnie NOT cam 8; old chica AT cam 8
- lit  G90 anim 63 = img 201 — old bonnie NOT cam 8; old chica NOT cam 8; old freddy AT cam 8
- lit  G91 anim 75 = img 208 — old freddy NOT cam 8; old foxy AT cam 8
- lit  G92 anim 64 = img 202 — old freddy NOT cam 8; old foxy NOT cam 8; random image>100
- lit  G93 anim 94 = img 269 — old freddy NOT cam 8; old foxy NOT cam 8; random image<=100

**CAM 9 — Show Stage** (the dark cell first, then the lit states):

- dark G44 anim 46 = img 117 — new bonnie AT cam 9; new chica AT cam 9
- dark G45 anim 39 = img 176 — new bonnie NOT cam 9; new chica AT cam 9
- dark G46 anim 41 = img 178 — new bonnie NOT cam 9; new chica NOT cam 9; new freddy AT cam 9
- dark G47 anim 89 = img 498 — new bonnie NOT cam 9; new chica NOT cam 9; new freddy NOT cam 9
- lit  G48 anim 12 = img 118 — new bonnie AT cam 9; new chica AT cam 9
- lit  G49 anim 40 = img 177 — new bonnie NOT cam 9; new chica AT cam 9
- lit  G50 anim 42 = img 179 — new bonnie NOT cam 9; new chica NOT cam 9; new freddy AT cam 9
- lit  G51 anim 89 = img 498 — new bonnie NOT cam 9; new chica NOT cam 9; new freddy NOT cam 9

**CAM 10 — Game Area** (the dark cell first, then the lit states):

- dark G71 anim 17 = img 41 — balloon boy AT cam 10
- dark G72 anim 85 = img 322 — balloon boy NOT cam 10
- lit  G73 anim 18 = img 50 — new freddy NOT cam 10; balloon boy AT cam 10
- lit  G74 anim 87 = img 325 — new freddy NOT cam 10; balloon boy NOT cam 10
- lit  G75 anim 54 = img 510 — new freddy AT cam 10; balloon boy AT cam 10
- lit  G76 anim 86 = img 513 — new freddy AT cam 10; balloon boy NOT cam 10

**CAM 11 — Prize Corner** (the dark cell first, then the lit states):

- dark G94 anim 25 = img 76 — (nobody / base)
- lit  G95 anim 26 = img 40 — (nobody / base)
- lit  G96 anim 77 = img 69 — (nobody / base)
- lit  G97 anim 78 = img 71 — (nobody / base)
- lit  G98 anim 79 = img 72 — random image>100
- lit  G99 anim 95 = img 378 — random image<=100

**CAM 12 — Kid's Cove** (the dark cell first, then the lit states):

- dark G77 anim 19 = img 77 — (nobody / base)
- lit  G78 anim 20 = img 81 — new foxy AT cam 12
- lit  G79 anim 80 = img 75 — new foxy NOT cam 12

**The feed overlays** (drawn over the Active 16 cell):

- **Active 20** — Mangle's own sprite cells: cam 11 -> img 218,
  cam 10 -> 217, cam 01/07 -> 78, cam 2 -> 219 (groups 373-377;
  group 372 hides it while viewing == 0).
- **Active 2** (710,545) — the small noise patch, shown while
  viewing > 0.
- **Active 14** — the "CAM 0x" name plates (imgs 46..61), picked by
  the viewing counter (groups 17..28).
- **Active 15** — the bezel (img 44).
- **static anims 12-15** — the Puppet flash (v2.143).

**The feed overlays** (drawn over the Active 16 cell):

- **Active 20** — Mangle's own sprite cells: cam 11 -> img 218, cam 10 ->
  217, cam 01/07 -> 78, cam 2 -> 219 (groups 373-377; group 372 hides it
  while viewing == 0).
- **Active 2** (710,545) — the small noise patch, shown while viewing > 0.
- **Active 14** — the "CAM 0x" name plates (imgs 46..61), picked by the
  viewing counter (the groups 17..28).
- **Active 15** — the bezel (img 44).
- **static anims 12-15** — the Puppet flash (v2.143).

## The minigames — the layers and what the port skips

The 8-bit frames carry their own layer stacks, and they include art the
port does not draw yet (labeled — the CRT/overlay pass):

* **8bit** (SAVETHEM, 1024x768):
  - L1 (33): the CRT set — **scanline** (478,-46, img 645) /
    **scanline 2** (500,-48, img 647) / **scanline 3** (-49,-26,
    img 649), 19 **blip spot** rows (-38, y=39..795, img 648), the
    **blood** decals (380), plus the one-shot props (checker 662/663,
    gift 664, man 671, "you cant" 673, the phantoms 675).
  - L2 (46): the WORLD — the Backdrop 2/3 tiles (the room walls), the
    party tables (652), the stage (660), the dead bonnie/chica
    (657/656), the hit box (638), **the movement barriers**: down (308,
    684) / up (308,-8) / left (4,213) / right (927,213) imgs 641/642 and
    the **leave top/bottom/left/right** screen-exit triggers (643/644),
    the move markers (653/654), gf (669/670), "he was here" (665/666),
    controls (646), freddy maker, spawn; the parked **letters / pupp /
    puppet kill** (-110..-136) — the Puppet's 8-bit cameo, off-screen.
  - L3 (5): **Active 2** (0,0) — the 2-frame counter roll (650/651),
    Backdrop, horizontal/vertical/new frame — the CRT frame markers.
* **minigame 1** (GIVE GIFTS, GIVE LIFE): L1 (39) = the world (the kids
  with their 3-state anims, the bear 409/406, the man, the car 715, the
  Backdrop tiles, the **feel top/bottom/left/right** wall feelers
  (383/399 at 430..594, 336..472), 9 **blip line** rows (img 648), the
  scanlines x5, the controls); L2 (7) = Active 2 + Backdrop + String +
  **add to timer / ready to move / timer / attack animation** — the
  engine counters.
* **minigame 2** (TAKE CAKE): the same split — L1 (47) the world (the
  heads: freddy/bonnie/chica, child 5, help), L2 (8) the engine.
* **minigame 3** (2048x768, GIVE LIFE wide): L1 (69) the world, L2 (8)
  the engine, **L3 (1) attack animation** — the kill anim lives here.

The port's 8-bit games are grid recreations (FNaF2MgState). The **CRT
overlay is drawn** (v2.146/v2.149): the scanline strips at their dump
positions with the frame's own ink rolls and jump timers — **in the dump's
raw milliseconds** (the ctfak `(~Xs)` annotation divides them by 50 and is
20x off):

| frame | object | ink | timer | group |
|---|---|---|---|---|
| 19 (8bit) | scanline (645) | 200+R(100) | 250 ms | 37 |
| 19 | scanline 2 / 3 (647/649) | 225+R(25) | 250 ms | 37 |
| 19 | Active 2 (650, the dither veil) | 225+R(50) | 100 ms | 38 |
| 19 | scanline 3 jumps to a blip spot | — | 500 ms | 36 |
| 23-25 | scanline / scanline 2 (649/691) | 200+R(70) | 500 ms | 22/12 |
| 23-25 | Active 2 (650, the dither veil) | 225+R(70) | 500 ms | 22/12 |
| 23-25 | scanline jumps to a blip line | — | 300 ms | 24/14 |
| 23-25 | scanline 2 jumps to a blip line | — | 500 ms | 23/13 |
| 23-25 | the catch fade: scanline 3/4/5 (721) | — | 500/260, 400, 240/600 ms | 26-28/16-18 |

The catch fade runs while the "start fading" counter is 1 (the player is
caught): every 1000 ms the two bands' alterable[0] ticks (group 25/15),
"scanline 4" starts moving at alterable[0] > 5, "scanline 5" at > 7, and
the bands freeze at > 10 (group 29/19).

The strips' positions are the dump's TOP-LEFT corners (an Active's stored
position is its hotspot): the 8-bit's scanline 645 -> (-39,-61), 647 ->
(-17,-84), the jumping 649 -> (-38, 23+42*k) (the blip spots are at
(-38, 39+42*k), k = 0..18); the minigames' 649 -> (-32, 26+82*k), 691 ->
(-32, 3+82*k), the fading 721 -> (-32, -80+82*k) (the blip lines are at
(-32, 42+82*k), k = 0..8).

**The rooms are the dump's backdrops now** (v2.149). TAKE CAKE (frame 23)
is the room image 636 (a "Backdrop" object, opaque) plus six wall pieces
(405 x2, 407, 410, 413, 400); GIVE GIFTS (frame 24) and FOXY'S PARTY
(frame 25) have their own wall sets (724/727/730 and 724/781/382/778) and
the room image as **"Active 5"** — a regular Active on layer 1 at 39%
alpha (ink 100/255), so it dims the actors instead of hiding them. The
props sit at the dump's top-left corners (the stored position - the
hotspot) and at their natural sizes (the kids 118x118, the heads
128x118 / 148x136, the car 408x108, the man 82x166, the player 124x124 /
118x189 / 170x189). The old build stretched a wall strip over the whole
screen and drew the sprites at half their size.

The **collision is now the dump's model** (v2.147): the frames put
collision PROBES around the player and test them against the room's
obstacles — the minigames' four "feel" objects (left (-85,1), right
(79,-1), top (-1,-59), bottom (-1,77) rel the player; the images 383 =
32x68 and 399 = 90x32) and SAVETHEM's "move up/down/left/right" arrows
(the offsets (1,-61) / (-1,63) / (79,-3) / (-83,3)). The CTF collision
MASKS are not in the dump, so the visible wall art (the Backdrop objects
and the barrier objects 641/642) stands in for them — with the doorway
zones ("leave" 643/644) cut out of the walls, so the player has to line
up with the gap exactly like the original.

Verified in the harness: in TAKE CAKE the player stops at px=308 / px=758
(left/right) and py=279 (up) — the probe edges exactly at the dump's wall
rects (405/400) instead of the old plain rectangle clamp; in SAVETHEM the
left wall blocks at px=183 until the player walks down to the doorway
(py=616), and then the room changes (h 0 -> 1).

**v2.148 — the room dressing is the dump's, table driven.** The frame-19
groups (18-30 the barriers + the blood, 41-48 the furniture, 56-66 the
checker / the trash / "he was here", 85-89 "you cant", 96-102 the
phantoms + the gift, 46 the fan) say which of the 5x5 rooms shows what:

| vertical | h=1 | h=2 | h=3 | h=4 | h=5 |
|---|---|---|---|---|---|
| 1 | | | | up+left+right, blood 3, the stage | |
| 2 | down+up+left, the dead bots | up, the checker | up+down, the trash, the checker | right, the tables, the checker | |
| 3 | up+down+left, the tables | the checker | right+down+up, blood 4, the tables | left, blood 1+4, the checker | down+up+right, blood 4, the gift, the checker |
| 4 | up+down+left, the tables | blood 1, the checker, the trash | up+down+right, the tables | left+down+right, "he was here" | |
| 5 | | the fan | | | |

The port NEVER drew the barriers (641/642) — the rooms had no inner walls
— and its hard-coded prop lists were wrong for two rooms (the checker and
the trash) and for the gift's room. The table above (HubDressOf) now
drives both the drawing and the collision.
