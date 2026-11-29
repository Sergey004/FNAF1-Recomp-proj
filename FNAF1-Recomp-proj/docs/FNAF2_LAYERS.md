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
