# FNAF3 — the frame and layer map

The dump's structure for *Five Nights at Freddy's 3* (`ctfak-cppnew/ctfak-cpp/
build/Dumps/Five Nights at Freddys 3/`). The CTF runtime is the authority:
`JSON/application.json` (the frames, the objects, the animations),
`FrameLayout/*.txt` (the instance tables), `Events/frame_3_Frame 1_events.txt`
(the gameplay logic) and `Images/*.png` (the art).

## The frames

| # | name | size | instances | layers |
|---|---|---|---|---|
| 0 | Frame 17 | 1024x768 | 8 | L0 |
| 1 | title | 1024x768 | 56 | L0 1, L1 53, L2 2 |
| 2 | what day | 1024x768 | 10 | L0 |
| 3 | **Frame 1** (the office) | **2000x768** | 223 | L0 30, L1 39, L2 25, L3 10, L4 119 |
| 4 | static | 1024x768 | 5 | L0 |
| 5 | next day | 1024x768 | 28 | L0 |
| 6 | gameover | 1024x768 | 7 | L0 |
| 7 | wait | 1024x768 | 3 | L0 |
| 8 | ad | 1024x768 | 1 | L0 |
| 9 | bad end | 1024x768 | 2 | L0 |
| 10 | good end | 1024x768 | 2 | L0 |
| 11 | the end 2 | 1024x768 | 2 | L0 |
| 12 | rare1 | 1024x768 | 1 | L0 |
| 13 | rare2 | 1024x768 | 1 | L0 |
| 14 | rare3 | 1024x768 | 1 | L0 |
| 15 | demo end | 1024x768 | 2 | L0 |
| 16 | cutscenes | 1024x768 | 148 | L0 49, L1 91, L2 5, L3 3 |
| 17 | end | 1024x768 | 5 | L0 4, L1 1 |
| 18 | load | 1024x768 | 24 | L0 23, L1 1 |
| 19 | BB | 3072x2304 | 87 | L0 6, L1 79, L2 2 |
| 20 | Mangle | 3072x2304 | 109 | L0 31, L1 75, L2 3 |
| 21 | Toy Chica | 3072x2304 | 108 | L0 11, L1 95, L2 2 |
| 22 | GFreddy | 3072x2304 | 154 | L1 152, L2 2 |
| 23 | RWQFSFASXC | 3072x2304 | 111 | L0 1, L1 108, L2 2 |
| 24 | Marion | 3072x2304 | 103 | L0 6, L1 95, L2 2 |
| 25 | extra | 1024x768 | 54 | L0 7, L1 16, L2 31 |

The six Atari minigames (19-24) are 3072x2304 — four times the office's
width — because the CTF "world" is a big scrolling board; the camera pans
over it.

## The office (frame 3, 2000x768)

The frame is wider than the screen: the **scroll** object (layer 1) moves
the world by +-8 px per frame (480 px/s) and the **Perspective** object
(layer 2) warps it.

* **L0 (30)** — the room and the characters: `Backdrop`, `run past`,
  `hide`, `sdfg` (the Springtrap sprite), `lure`, `golden freddy`,
  `mangle`, `puppet`, `chica`, `inwindow`, `fwalk`, `fscare`,
  `mangle 2`, `jumpscare`, `jumpscare 2`, `phantom head`, `chica 2`,
  `BB scare`, ...
* **L1 (39)** — the screen furniture: `foreground`, `head`, `lights`,
  `scroll`, `scroll 2`, `asd` (the WASD hint), `flip out` / `flip in`
  (the monitor flip), `screen2 flip up` / `screen 2 flip down` (the little
  cam), `small blip`, `trail`, `got you`, `time limit`, `viewing little
  cam`, `viewing a screen`, `00 anchor`, ...
* **L2 (25)** — the counters and the perspective: `Date & Time`,
  `Perspective`, `scroll left` / `scroll right` (+ their `2` variants),
  `screen 2 reset`, `play voice 1..6`, `scare cooldown`, `forced BB`,
  `forced chica`, `forced Marionette`, ...
* **L3 (10)** — the state counters: `viewing`, `hallucinating`,
  `drop it`, `test`, `test 2`, `seal vent button`, `puppet double`,
  `00 anchor 4`, `clock`, `frozen`.
* **L4 (119)** — the camera map: the ten room buttons `01`..`10`, the five
  vents `vent 11`..`vent 15`, the seven `arrow 1..7` markers (the arrows
  that show where the Springtrap went) and the `map` object.

The room's camera objects (`01`..`10`, `cam 11`..`cam 15`) carry the
feed state in their alterables:

| alterable | meaning |
|---|---|
| 0 | the player is on this camera |
| 7 | the "Springtrap in this feed" dice: 0 = never, 1 = the Springtrap picture (rolled per frame) |

## The camera feeds (v2.150)

The feed is the **animation sequence** of the `camera screen` object
(objInfo 105) — the port used the sequence numbers as image handles until
v2.106 and had only two columns until v2.150. The sequence -> cell table
(`ScreenCell`, 62 entries) is exact; the sequence -> camera table is the
event groups **g90-g138** (the rooms) and **g402-g411** (the vents).

The groups all require the camera's alterable[0] == 1 (the player is on
that camera); the LAST matching group wins:

| cam | the empty picture | the Springtrap picture | the "pic random" picture | the specials |
|---|---|---|---|---|
| 01 | 17 | 30 | — | — |
| 02 | 14 | 43 | 35 | the shadow Freddy: 61 |
| 03 | 15 | 36 | 28 | — |
| 04 | 16 | 37 | 29 | the cupcake small: 58 / 59, mangle: 55 |
| 05 | 21 | 44 | 27 | — |
| 06 | 12 | 41 | 26 | — |
| 07 | 13 | 42 | 31 | chica: 57 |
| 08 | 23 | 38 | 32 | the puppet: 56 |
| 09 | 24 | 39 | 33 | — |
| 10 | 25 | 40 | 34 | the shadow Freddy: 60 |
| 11-15 (the vents) | 45/46/47/48/49 | 50/51/52/53/54 | — | — |

The three columns are three variants of the SAME room picture (every cell is
825x650): the "Springtrap" one differs from the empty one by the figure
standing in the room (for cam 01 the difference is the blob in the upper
middle right of the image), the "pic random" one is a third variant (a
different lighting / a glitch of the same room). The nearest neighbour of
every feed image is one of its own camera's variants.

The conditions:* **"you in" == "mon in"** — the player is looking at the camera the
  Springtrap is in ("you in" = the selected camera, counter 187;
  "mon in" = the camera the `dhfgh` sprite overlaps, counter 188). Then
  the feed shows the "pic random" picture when the `pic random` counter is
  0 and the Springtrap picture when it is 1. The counter is re-rolled
  every **10 s** (g341) but only while the player is NOT looking at the
  Springtrap's camera, and once at the level start (g342).
* **alterable[7] == 1** — the Springtrap picture. The dice are rolled on
  every frame: 0 for all the cameras while not hallucinating (g350),
  `Random(3)` for all of them while hallucinating (g351) — so during the
  vent-error hallucination the Springtrap flickers on a third of the
  cameras.
* **the shadow Freddy** (cams 02/10) — `shadow freddy`.alterable[1] is
  rolled to `Random(10000)+1` every frame (g621); the feed shows the
  shadow when the roll is 1. (Its alterable[0] is the office version, the
  same 1-in-10000 roll, g620.)
* **the cupcake small** (cam 04) — `cupcake small`.alterable[1] =
  `Random(100)+1` -> the picture 58, alterable[2] = `Random(10000)+1` ->
  the picture 59 (g621). Its alterable[0] is the little-cam version.
* **mangle / chica / the puppet** — the counter reaching 2 puts their
  picture on cam 04 / 07 / 08 (g118 / g106 / g129).

## The counter states the port maps

| dump | port |
|---|---|
| `you in` (187) | `m_youIn` |
| `mon in` (188) | the Springtrap's room -> `RoomToCam(m_stRoom)` |
| `pic random` (153) | `m_picRandom` |
| `hallucinating` | `m_hallucinating` |
| the camera alterable[7] | `m_camAlt7[10]` |
| `cupcake small`.alterable[1]/[2] | `m_cupcakeAlt1` / `m_cupcakeAlt2` |
| `shadow freddy`.alterable[1] | `m_shadowFeed` |
| `viewing` (0 = the office, 1 = the monitor, 2 = the flip) | `m_viewing` (0 = the office, 2 = the monitor) |
| `viewing a screen` (0 = no screen up) | `m_viewing <= 1` |

Note the two "viewing" counters: the dump's `viewing` counter counts the
**monitor** (1) and the flip transition (2), while `viewing a screen`
counts the **screens** (the monitor and the minigames). The port's
`m_viewing` is the monitor state, so the dump's `viewing <= 1` (the
office OR the monitor) is `m_viewing == 0 || m_viewing == 2` — that is
what the new feed rolls use. The older port conditions still use
`m_viewing <= 1` (the office only) where the dump says `viewing <= 1`;
the difference only shows while the monitor is up (the BB can be armed a
little earlier than the port allows), and the dump's `viewing >= 2` is
the flip transition, which the port models as its monitor state.

## The six Atari minigames (frames 19-24)

Every minigame frame is 3072x2304 with three layers:

* **L0** — the board's floor pieces (the `Backdrop` objects) and the
  sprites that are not part of the tile grid (`Active 4` = the pickups in
  Mangle, the `extras game?` marker, ...).
* **L1** — the tile grid and the moving pieces: the `Backdrop 2..15`
  tiles, `Active 2` (nine instances — the 1024x768 tile of the
  3072x2304 board, repeated in a 3x3 grid at x 0/1024/2048 and
  y 0/768/1536), `collect`, `balloons`, `exit`, `get this`, `zip up`, ...
* **L2** — the frame's own HUD: `Active 3` (the score plate) and
  `Active 5` (the overlay), plus the `blip flash` in Mangle.

The board's static art is the dump's own instance list, generated into
`include/FNaF3Arcade.h` (38-84 instances per frame, in the dump's draw
order). Two of the three furniture objects are **not** visible:

| object | image | visible? |
|---|---|---|
| `Active 2` (the 3x3 page tiles) | 721 | `VisibleAtStart = false` and nothing ever shows it — the board's black is the frame's background |
| `Active 3` (the dither veil) | 724 | visible — it is the CRT grain over the board |
| `Active 5` (the win plate) | 775 | `VisibleAtStart = false`; group 23 shows it when the `win` counter is 1 |

(The ctfak frame replay draws the hidden ones anyway, so the replay shows
the win plate over the top-left tile — that is a replay artifact, not the
game.)

The port renders them with its own grid (`FNaF3Game::m_mg`), the same
approach as the FNAF2 8-bit games; the dump's `Backdrop` objects are the
tile art and the port's tables follow their positions.

## The animation rates

CTF's animation speed is `speed x 0.6` frames per second at 60 Hz. The
frames that use a different rate than the port had:

| object | frames | speed | fps |
|---|---|---|---|
| the title/night-card "blip flash" | 869,863,871,865,866,867,868 | 75 | 45 |
| the cutscene's "man" | 453,454 | 20 | 12 |
| the cutscene's "man run" | 458,460 | 20 | 12 |
| the cutscene's "man 1" | 382,383 | 10 | 6 |
| the cutscene's "take apart" | 386,400 | 10 | 6 |
| the cutscene's walk pairs | 402/403, 412/413, 421/422, 444/445 | 5 | 3 |
| the static cycle | 37,620,33,34,35,36 | 99 | ~59 |

## Frame 4 "static" (the death screen)

The jumpscare -> frame 4 (5 s, the `stare` sound) -> frame 6 "gameover".
The frame holds the static cycle and the white flash (272). The flash's
ink is set to its own X position (0 = transparent) by the level-start
group, so in the game it is invisible; the ctfak replay does not run that
event and shows a white screen. The port keeps a soft 31% flicker as a
labeled deviation.

## The cutscenes (frame 16)

148 instances in four layers: the 5x5 room pieces (the `blip spot`,
`party table`, `stage`, `hallway`, the checker, the gift, the blood) on
L0, the rain and the characters on L1, the frame's own `Backdrop` /
`vertical` / `horizontal` / `new frame` on L2, and the `cutscene` counter
on L3. The port's `RenderCutscene` draws the room set the counter points
at.

## The extras (frame 25)

The extras menu: the seven `number 1..7` rows and `custom night` /
`animatronics` / `minigames` on L2, the option objects on L1, the static
and the `Active 9` rows on L0.
