# SL — the frame and layer map

The dump's structure for *Sister Location* (`ctfak-cppnew/ctfak-cpp/build/
Dumps/Sister Location/`). The CTF runtime is the authority:
`JSON/application.json` (the frames, the objects, the animations),
`FrameLayout/*.txt` (the instance tables), `Events/frame_*_events.txt` (the
logic) and `Images/*.png` (the art).

Note: the ctfak's frame replays of SL render the frame-start state (the
rooms are dark there), so they are only a rough reference — the audit uses
the dump's structure.

## The frames

| # | name | size | instances | layers |
|---|---|---|---|---|
| 0 | Warning | 1280x720 | 11 | L0 7, L1 4 |
| 1 | title screen | 1280x720 | 41 | L0 18, L1 21, L2 2 |
| 2 | Elevator | 1900x1000 | 39 | L0 5, L1 16, L2 8, L3 4, L4 6 |
| 3 | Vent crawl | 1700x1000 | 18 | L0 3, L2 2, L3 13 |
| 4 | load | 1280x720 | 4 | L0 |
| 5 | Main Hub | 1900x1000 | 70 | L0 19, L1 41, L2 1, L3 3, L4 6 |
| 6 | Baby's Room | 1700x900 | 46 | L0 10, L1 19, L2 1, L3 3, L4 13 |
| 7 | to vent | 1280x720 | 0 | — |
| 8 | Ballora Gallery | 2200x1100 | 33 | L0 10, L1 1, L2 5, L3 17 |
| 9 | Breaker Room | 1900x1000 | 109 | L0 14, L1 1, L2 6, L3 3, L4 76, L5 5, L6 4 |
| 10 | Funtime Auditorium | 1900x1100 | 50 | L0 24, L1 2, L2 2, L3 12, L4 10 |
| 11 | Parts and Service | 1700x1500 | 52 | L0 34, L1 1, L2 1, L3 4, L4 12 |
| 12 | win night | 1280x720 | 54 | L0 52, L1 1, L2 1 |
| 13 | Under Desk | 1900x1000 | 40 | L0 17, L1 2, L2 3, L3 12, L4 6 |
| 14 | death | 1280x720 | 4 | L0 |
| 15 | game over | 1280x720 | 17 | L0 12, L1 5 |
| 16 | Night 4 | 2000x1000 | 69 | L0 15, L1 37, L2 10, L3 7 |
| 17 | intro | 1280x3000 | 8 | L0 5, L1 1, L2 2 |
| 18 | Extras | 1280x720 | 42 | L0 10, L1 29, L2 3 |
| 19 | Parts and Service 2 | 1700x1500 | 67 | L0 49, L1 1, L2 1, L3 4, L4 12 |
| 20 | Scooping Room | 1900x800 | 12 | L0 3, L1 2, L2 3, L3 4 |
| 21 | red fade out | 1280x720 | 3 | L0 |
| 22 | bathroom | 2000x720 | 13 | L0 3, L1 2, L2 5, L3 2, L4 1 |
| 23 | credits | 1280x720 | 9 | L0 3, L1 5, L2 1 |
| 24 | tv show | 1900x900 | 27 | L0 16, L1 8, L2 3 |
| 25 | Girl Voice | 1280x720 | 3 | L0 |
| 26 | 8-bit Baby Game | **12800x720** | 141 | L0 32, L1 100, L2 7, L3 2 |
| 27 | Final Encounter | 1900x800 | 77 | L0 24, L1 11, L2 35, L3 7 |
| 28 | Frame | 1280x720 | **807** | L0 |
| 29 | Custom menu | 1280x720 | 254 | L0 180, L1 3, L2 68, L3 3 |
| 30 | custom please wait | 1280x720 | 2 | L0 |
| 31 | custom level | 1900x800 | 137 | L0 49, L1 10, L2 12, L3 55, L4 11 |
| 32 | custom death | 1280x720 | 4 | L0 |
| 33 | custom night win | 1280x720 | 60 | L0 58, L1 1, L2 1 |
| 34 | custom 8-bit cutscene | 3000x720 | 42 | L0 9, L1 6, L2 22, L3 3, L4 2 |
| 35 | Final Cutscene | 2280x1220 | 11 | L0 7, L1 2, L2 2 |

The rooms are big worlds (1900x1000, 2200x1100) with the camera panning;
the 8-bit Baby Game is 12800 px wide (a side-scrolling board).

## The layer pattern (the rooms)

Every room frame follows the same shape:

* **L0** — the room's own art and the particles (`make sparks 1..4`,
  `spark`, the characters: `Bidy`, `puppet 1/2`, `condemned`).
* **L1** — the room's objects and the **Perspective** object (the room's
  distortion).
* **L2** — **Perspective 2** plus the dialogue objects (the `String`, the
  `Hand Unit`, the `keypad`).
* **L3** — the screen furniture: the `Backdrop` (the dark overlay), the
  `drops`, the `flash`, the `Script Event`.
* **L4** — the HUD: the `map`, the `location`, the `fade out`, the
  `exit menu`, the `Script Event`.

The Breaker Room adds L5/L6 (the danger levels and the black overlay) and
has 76 objects on L4 (the 20 `compute` cells + the 8 `restart 1` cells —
the minigame's own board).

The port draws the rooms from the dump's instance list, generated into
`include/SLRooms.h` (`SLHubSprites` / `SLHubAnims` and the other rooms),
and only the objects the dump leaves visible.

Checked the tables against the dump instance by instance — two deliberate
differences:

* the hub's rain overlay is drawn with **300** (the dithered, mostly
  transparent variant) instead of the dump's 301, because the dump sets
  that object's ink per frame (the rain's alpha follows the camera); 300
  is the same art already faded;
* the two hall-light fixtures use their **lit** cells (380 / 382) instead
  of the frame-start cells (343 / 127) — the dump switches them between
  anim 0 / 12 / 13 / 14 with the lights and the shock buttons.

## The timers (raw ms)

The dump's timers run from 20 ms to 150 s. The ones that shape the game:

| frame | timer | what |
|---|---|---|
| 6 (Baby's Room) | 1250 / 1400 | the shock-frame beats |
| 6 | 19000 / 25000 | the night-2 beats |
| 9 (Breaker Room) | 3500 | the board tick |
| 10 (Funtime) | 40 / 50 / 100 | the spark and the breathing |
| 13 (Under Desk) | 10000 / 15000 / 20000 | the `steps` counter's cues |
| 13 | 30000 / 34000 / 45000 / 60000 | the "some_is_inside" audio cues and the 60 s limit |
| 27 (Final Encounter) | 1500 / 9000 / 3000 | the finale's beats |
| 31 (custom level) | 1850..1950, 2500, 600 | the oxygen/health ticks |

The Under Desk is a scripted sequence: the `steps` counter 1 -> 2 after
60 s, the audio cues at 30/34/45 s, and the steps 3 -> 4 -> 5 -> 6 -> 7
every 10/20/20/15 s.

## The fonts

The SL font bank (13 entries, `CTFAK_DUMP_FONTS=1` on
`SisterLocation.exe`):

| item | face | height | weight |
|---|---|---|---|
| 0 | Tahoma | 13 | regular |
| 1 | Terminal | 33 | bold |
| 2 | Tahoma | 27 | bold |
| 3 | Trebuchet MS | 18 | regular |
| 4 | Terminal | 25 | regular |
| 5 | Terminal | 25 | bold |
| 6 | Tw Cen MT Condensed | 120 | regular |
| 7 | OCR A Std | 18 | regular |
| 8 | Terminal | 33 | regular |
| 9 | Times New Roman | 27 | bold |
| 10 | Terminal | 12 | regular |
| 11 | Times New Roman | 19 | bold |
| 12 | Fixedsys | 24 | regular |

The visible texts: the warning and the title/extras/credits = **Tahoma**
(font 0/2), "Custom Night" = **Tw Cen MT Condensed** (font 6), the custom
rows and the Final Encounter's "CAM07" = **Terminal** (font 8/4/10),
"FAKE ENDING" = **OCR A Std** (font 7), "OXYGEN" = **Fixedsys** (font 12 —
the atlas substitutes the Terminal raster face), the Breaker Room's
"Obsv.2" = **Times New Roman** (font 9), the 8-bit game's key guide =
**Terminal** (font 5).

## The wave-2 screens (frames 16/17/26/27/29/30/31/33/34/35)

Their static art is the dump's own instance list, generated into
`include/SLWave.h` (`tools/offline/gen_slwave.py`):

| frame | screen | sprites | animated objects |
|---|---|---|---|
| 16 | Night 4 | 12 | 27 |
| 17 | intro | 4 | 0 |
| 26 | 8-bit Baby Game | 48 | 52 |
| 27 | Final Encounter | 30 | 4 |
| 29 | Custom menu | 220 (the 18x10 square grid + the rows) | 4 |
| 30 | custom please wait | 1 | 0 |
| 31 | custom level | 45 | 8 |
| 33 | custom night win | 2 | 3 |
| 34 | custom 8-bit cutscene | 2 | 11 |
| 35 | Final Cutscene | 7 | 0 |

### The camera (v2.161)

Three of the frames are bigger than the 1280x720 window and the CTF
runtime scrolls them: the **"set scroll position"** action (Game act #7,
`pos (x,y) rel "<marker>"`) puts the viewport's top-left at the marker
object's position **minus half the viewport**. The same convention is
visible in the other games' dumps — FNAF3's "watch screen" marker, FNAF4's
"follow" marker and SL's own "screen follow" marker all sit at the
viewport's centre (512,384 in a 1024x768 view; 640,360 in a 1280x720 one).

| frame | the scroll reference | the viewport's top-left |
|---|---|---|
| 17 "intro" | the "follow" marker (591,2511) in the 1280x3000 frame | (0, 2151) |
| 26 "8-bit Baby Game" | the "screen follow" marker (640,360) | (0, 0) — the board's left end |
| 35 "Final Cutscene" | the "focus" marker (694,634) in the 2280x1220 frame | (54, 274) |

The frame 35's marker **creeps** (the dump's groups 1/3/12): after 15 s
the pan starts, the focus moves +1 x every 40 ms and -1 y every 130 ms,
and the "Active 3"/"Active 4"/"Active 8" layers drift with it (the
parallax). The frame 17's marker has a CTF **"Ball" movement** (speed 6,
randomizer 20, angles 2) whose exact path the runtime computes — the port
keeps the marker at its frame-start position (labeled deviation).

### The alpha (v2.161)

The CTF object header's `blend` byte is the object's **alpha**
(0 = transparent, 255 = opaque), and the **"set ink coefficient"** action
(act #65) replaces it — the dump drives the fades from the object's own
alterable. The black covers (image 296 — "black", "black 2", "fade in",
"fade out", "Active 6", …) are exactly those objects, so the generator
takes their alpha from the dump's ink events (their alterable's initial
value, 0) instead of the `blend` byte, and the game drives the ramps
where the dump does:

| frame | the overlay | the dump's rule |
|---|---|---|
| 17 | "black 2" | opaque for the first 3 s (group 1), then clear (group 2) — the cover over the card |
| 17 | "black" | +1 every 200 ms (group 5) — the slow fade over the card |
| 26 | "fade" | the black flash; the alterable counts up and the overlay is destroyed at 51 frames (groups 74/75) |
| 35 | "Active" | +1 every 100 ms once the pan runs (group 4) — the fade to black at the end |

The overlays are **"scrolling independent"** objects (the dump's flag) —
they stay on the screen, the camera does not move them.

The animations run from the **frame's** start (the CTF runtime restarts
every object's animation with the frame), so the wave screens use their
own frame clock (`SLGame::GetFrameT()`), not the game's global time.

## The death frame (14)

Two objects: the `Active` (361) = the death art cells
1491/1482/1493/1484 at speed 50 (**30 fps**), and the `white` (362) =
1494, a full-screen white. The frame's group 1 sets the white's ink to
its own alterable A (0 = transparent), so at runtime it is invisible and
the death art shows; the ctfak replay paints it white only because it
skips that level-start event.
