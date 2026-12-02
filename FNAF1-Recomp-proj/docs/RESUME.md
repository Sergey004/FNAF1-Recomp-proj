# The saves and the resumes — every "continue" in the port

v2.158. The dump is the authority: the retail games are Clickteam Fusion
2.5 apps, so a "continue" is just the app reading its INI back and the
death router picking a route. This file is the inventory of every resume
path the port has, what the original does, and where the port differs.

The CTF save file is the `Ini` extension object; the act codes are:

| act | meaning |
|---|---|
| 86 | open the file (the name + the section/path) |
| 80 | read a key into an expression |
| 87 | write a key |
| 93 | delete a key |

---

## 1) Sister Location — the INI `sl`

The keys the dump writes (and where):

| key | written by | meaning |
|---|---|---|
| `current` | the win night (frame 12): the night counter + 1 | the night to play next |
| `intro` | the night-4 card (frame 17) | the first-launch monologue was seen |
| `beat1` | the bathroom (frame 22) | the Extras unlocked |
| `beat3` | the Final Encounter / the custom level (frames 27/31) | the Custom Night unlocked |
| `keycard` | the 8-bit Baby Game (frame 26) | star 2 |
| `endsceneno` | the 8-bit cutscene (frame 34) | the ending variant |
| `104` | the custom night (frame 29) | star 4 |

### The title (frame 1)

* **group 27** (always): the file is opened and read — `current` → the
  night counter, `beat1`, `keycard`, `beat3`, `104` → their counters.
* **groups 61/62** (always): the loaded night is **clamped to 1..5** and
  the file is **rewritten** with the clamped value.
* **group 46/50** (new game): `started` := 1, `current` := 1, the night
  counter := 1. **Nothing else is touched** — the unlock flags survive a
  new game; only the Warning frame's Delete cheat (frame 0 group 11)
  wipes them.
* **group 47/51** (continue): `started` := 1 and nothing else — the night
  stays as it was read from the file.

### The death (frame 14) → the game over (frame 15) → the resume

**The two frames are different things.** Frame 14 ("death") is the
**8-bit Baby Game's** death (frame 26 routes there) with its own router
(the `planned death` counter → the Girl Voice, the `random` == 1 → the
Final Encounter). Every *room* death goes to **frame 15 "game over"**
(the Ballora, the Breaker, the Funtime, the P&S, the Under Desk, the
night-4 cutscene, the P&S 2, the Final Encounter) — the black screen
with the `option` / `continue` counters, the fade, and the click /
Enter / Escape / 20 s timer that starts the resume.

The port used to show the frame-14 art (the 8-bit glitch) between the
game over and the resume — v2.158 removes it: the room death goes
straight from the game over to the resume table.

Frame 15's groups 19-23 are the whole resume table:

| the night | the extra condition | the Script Event | the route |
|---|---|---|---|
| 2 | `night 2 checkpoint` == 0 | — | **frame 12 "win night"** (the night ends even though you died) |
| 2 | `night 2 checkpoint` == 1 | 81 | frame 4 "load" |
| 3 | — | 111 | frame 4 "load" |
| 4 | — | 57 + `4 continue` := 1 | **frame 17 "intro"** |
| 5 | — | 512 | frame 4 "load" |

The `night 2 checkpoint` counter is set to 1 when the Ballora Gallery is
entered (frame 8 group 80) — so a night-2 death *before* the Ballora ends
the night, and a death after it resumes the night.

Frame 14 also has the `planned death` router: a *planned* (scripted)
death jumps to frame 25 "Girl Voice" instead of the game over.

### What the port does (v2.158)

* the title's continue starts the night the file says, clamped to 1..5,
  and the file is rewritten with the clamped value (`ApplyProgressSL`);
* a new game writes only `current` := 1 — the unlocks survive;
* the death → resume follows the frame-15 table: the night-2 checkpoint
  (set in the Ballora Gallery) sends the death to the win night, the
  other nights resume with their Script Event (81 / 111 / 57 / 512), and
  the night-4 death resumes at the intro card (frame 17);
* the room death goes **straight from the game over to the resume** — the
  8-bit death art (the dump's frame 14) is the 8-bit Baby Game's own
  screen and no longer appears between them;
* `SLGame::DebugScare()` (an audit hook) lets the headless test exercise
  the route.

Not modelled: the `4 continue` flag makes the original's night-4
cutscene (frame 16) resume at **stage 11** instead of playing from the
start — the port's cutscene screen has no stages.

**v2.159: the prologue has stages now** (the dump's frame 16 is a
16-stage script: the stage counter, the voice of every stage and the
rule that advances it — the voice finished, a timer or an input). The
table comes from the dump (`include/SLCut.h`,
`tools/offline/gen_slcut.py`) and the port plays it, the "4 continue"
included.

**But the flag is unreachable in the retail build.** Frame 16 is only
entered from the Warning frame (frame 0) when the INI `intro` is 0 — the
first launch. The night-4 death routes to the intro card (frame 17),
not to frame 16, so the counter the game over sets is never read. The
port implements the dump's rule anyway (the game over sets the flag, the
prologue resumes at stage 11), but the normal flow never reaches it.

---

## 2) FNAF1 — the INI `freddy`

* **the title** (frame 1): the continue sets the night number to the
  file's `level` and the "tiny lives" to the file's `lives` (group 30);
  a new game writes `level` := 1 (group 24/33).
* **the lives**: the title sets `lives left` := 5 (group 59) and the
  continue falls back to night 1 when it is <= 0 (groups 42/57) — but
  nothing in the dump ever *decreases* that counter, so the rule is
  inert in the retail build. The port does not implement it (the save
  has no lives field).
* the Delete hold (group 49) wipes the beat flags and `level` := 1.

The port: the continue starts `nextNight` (the file's `level`), a new
game writes `level` := 1 and keeps the stars — the same.

## 3) FNAF2 — the INI `fn2`

The title's continue starts the file's `level`, capped at 5 (group 58);
with no progress it starts night 1. The port does the same
(`m_lastNight`, the cap 5).

## 4) FNAF3 — the INI `fn3`

The title's continue sets the night number to the file's `level` and the
"tiny lives" to the file's `lives` (group 30); the continue night is
capped at 5 (group 58) while the 6th night and the custom night are
separate rows (groups 25/26). The port restores the level and has no
continue row that starts a night (the player picks the night on the
"what day" card), so the cap is inert.

## 5) FNAF4 — the INI `fn4`

The title reads `night`, `beat5`, `beat6`, `beat7` (group 31); the
continue night is capped at 5 and the file rewritten (group 50); the
continue jumps to the cutscene with the file's `scene` (group 44). The
port restores the scene and the flags — the same.

## 6) FNAF World — the INI `fnafw` (+ `info`)

The file setup (frame 3) opens a **per-slot** INI section when a slot is
clicked (groups 6/7/8) and the "new game" path writes `newgame` := 1
(group 18) before the character select. **v2.159: the port's three slots
are three real saves now** (the blob grew from one save to three; the old
one is slot 0 and migrates), the file setup shows each slot's own
summary and loads/wipes the picked slot.

---

## The check

`tools/offline/beat_test.cpp` (`beat slresume`) drives the SL's resume
routes headlessly: the continue from a saved night 3, the night-2 death
before the Ballora (→ the win night), the night-2 death after it (→ the
Script Event 81) and the night-4 death (→ the intro card, 57).
