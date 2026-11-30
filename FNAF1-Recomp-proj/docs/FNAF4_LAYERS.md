# FNAF4 — the frame and layer map

The dump's structure for *Five Nights at Freddy's 4* (`ctfak-cppnew/ctfak-cpp/
build/Dumps/Five Nights at Freddys 4/`). The CTF runtime is the authority:
`JSON/application.json` (the frames, the objects, the animations),
`FrameLayout/*.txt` (the instance tables), `Events/frame_3_level_events.txt`
(the gameplay logic) and `Images/*.png` (the art).

Note: the ctfak's **frame replay and frame runtime renders of FNAF4 are
black** (the engine's renderer does not produce the room art for this
game), so FNAF4 is audited against the dump's structure instead of the
engine images.

## The frames

| # | name | size | instances | layers |
|---|---|---|---|---|
| 0 | Frame 17 | 1024x768 | 10 | L0 |
| 1 | titlescreen | 1024x768 | 72 | L0 |
| 2 | what night | 1024x768 | 8 | L0 |
| 3 | **level** (the bedroom) | **1300x768** | 107 | L0 29, L1 6, L2 1, L3 41, L4 8, L5 22 |
| 4 | game over | 1024x768 | 3 | L0 |
| 5 | night win | 1024x768 | 17 | L0 |
| 6 | intro to plushtrap | 1024x768 | 3 | L0 |
| 7 | plushtrap game | 1024x768 | 26 | L0 |
| 8 | game over 2 | 1024x768 | 4 | L0 2, L1 2 |
| 9 | lockbox | 1024x768 | 8 | L0 |
| 10 | extras | 1024x768 | 57 | L0 4, L1 1, L2 52 |
| 11 | load extras | 1024x768 | 1 | L0 |
| 12 | **Cutscenes** | **5120x3840** | 228 | L0 24, L1 173, L2 18, L3 10, L4 3 |
| 13 | ending | 1024x768 | 15 | L0 14, L1 1 |
| 14 | test | 1024x768 | 7 | L0 |
| 15 | nightmare jumpscare | 1024x768 | 1 | L0 |
| 16 | demo | 1024x768 | 1 | L0 |
| 17 | intro to plushtrap | 1024x768 | 1 | L0 |
| 18 | BB game | 1024x768 | 27 | L0 |

Two frames are wider/taller than the screen: the bedroom is a 1300-wide
panorama (the scroll range 0..276) and the cutscene world is 5120x3840.

## The bedroom (frame 3, 1300x768)

* **L0 (29)** — the room and the walk: the full-room `Active` (img 16,
  1300x768 at (1,1) — the base art; img 4 is an **orphan** that no object
  references), the four zone overlays (`left zone slow/fast`,
  `right zone slow/fast`), the carpet, the three peeks (`peek left`,
  `peek right`, `closet peek`), the jumpscare and the counters.
* **L1 (6)** — the walk animations: `follow` (img 7), `run to left/right/
  center` (img 29), `run back` (img 164), `reset` (img 529).
* **L2 (1)** — `anchor create 1` (the walk's anchor).
* **L3 (41)** — the light zones and the characters: the room's lit pieces
  (`living room left/center/right`, `kitchen`, `left hall far/near`,
  `right hall far/near`, `in closet`, `on bed` — all img 58/284, hidden at
  the frame start), the four characters (`foxy` 94, `Bonnie` 92,
  `Chica` 90, `Fredbear` 268), the AI counters (`Foxy AI`, `Chica AI`,
  `Bonnie AI`, `Freddy AI`, `Fredbear AI`), the state counters
  (`viewing left hall`, `left door shut`, `viewing bed`, `viewing closet`,
  `got you`, `foxy got you`, `gameover`, `hour`), the `AM` plate
  (`Active 2` = img 652) and the paranoia `shadow`.
* **L4 (8)** — the danger counters (`bonnie danger`, `chica danger`,
  `foxy danger`, `freddy danger`, `fredbear danger`, `total danger`) and
  the two black flashes (img 99).
* **L5 (22)** — the screen furniture: the `door warning` (1175), the
  `mouse downward` (1177), the three click zones (1181), the
  `go back warning 2` (1182), the tutorial plate (`Active 3` = img 1183),
  the `honk` (303), the extras flags (432) and the `danger` indicator
  (418, only in the "listening mode" of the extras).

The frame's timers (raw ms): 50 (the Freddy counter down), 200 (the
danger counters, the Freddy counter up), 1000 (the character state
machines), 2000/3000/4000/5000/10000 (the movement windows), 60000 (the
hour).

**Open item:** the zone tiles (`living room left/center/right`, `kitchen`,
`left/right hall far/near` = img 58, `in closet` / `on bed` = img 284) are
Active objects that are `VisibleAtStart = false`; the events only drive
their alterables (the kitchen's alt[2]/[3]/[4] switch its light with the
`follow` state and which hall you are looking at) and the only show event
is the extras' "house map" flag (g464). Whether the runtime shows them
through the alterables (a CTF "alterable as animation frame" setup) or
keeps them as invisible markers could not be settled from the dump, and
the engine's renders are black — so the port does not draw them yet.

## The cutscenes (frame 12, 5120x3840)

* **L0 (24)** — the far background: the six `Backdrop 18` pieces, the
  `Backdrop 14/15/17` and the eight `Quick Backdrop` rectangles (each with
  its own fill image, stretched to its rect).
* **L1 (173)** — the house interior: the walls (`wall`, `wall 2`,
  `wall 16`, `wall 3`, `wall 4`, `wall 7`, ...), the grass, the room
  pieces (`Active 2` with its own images), the talk box (`Active 13` =
  img 1083), the `tear` and the `SF 2` sprites.
* **L2 (18)** — the cutscene's state: `scene`, `music`, `started`,
  `view who`, `end`, `exit 2`, the `String` (the "w asd" hint) and the
  `wall 15` / `Quick Backdrop 11` pieces.
* **L3 (10)** — the dialogue: the `talk box` (the Text object, font 10 =
  LCD Solid), the `black line`s, the `arrow` and `Active 11`.
* **L4 (3)** — the test objects.

The world's static art is the dump's own instance list, generated into
`include/FNaF4Cutscenes.h` (119 entries: the Backdrop tiles + the Quick
Backdrop rects, in the dump's draw order). The port drew only the
player, the boy, the talk box and the WASD hint before v2.153, so the
house was missing entirely.

## The extras (frame 10) and the title (frame 1)

The title is one layer with 72 instances (the red line, the leaves, the
stars, the backdrop). The extras are three layers: the static and the
beat flags on L0, the jumpscare on L1 and the 52 menu rows (the `String`
objects, the plates) on L2. The extras' animatronic name uses **Consolas**
(font 5); the talk box uses **LCD Solid** (font 10).

## The text objects

| frame | object | font | text |
|---|---|---|---|
| 0 | String | 6 | the flashing-lights warning |
| 1 | String / String 2 | 4 / 9 | "DEMO", "v1.1" |
| 2 | String | 3 | "Night" |
| 3 | String | 12 | the tutorial (its image plate 1183 is the visible one — the Text object sits off-screen at (-240,-340)) |
| 6 | String / String 2 | 0 / 1 | the Plushtrap intro |
| 10 | String / 2 / 3 | 4 / 5 / 7 | the extras rows |
| 12 | String / talk box | 2 / 10 | "w asd", the dialogue |
| 13 | talk box | 10 | the ending's dialogue |
| 14 | String | 6 | "PRESS ENTER" |
