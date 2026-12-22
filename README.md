# FNAF Recomp — the classic FNAF series for Xbox 360

> [!WARNING]
> **Use a separate/offline Xbox 360 profile for this project.**
> **This is an unofficial homebrew/clean-room reconstruction and recompilation project. Do not use Xbox Live with it.**
>
> **"Crash" during Golden Freddy's kill is a FEATURE.** After his
> full-screen face appears, the game intentionally closes the title the same
> abrupt way the ORIGINAL PC release does — it looks like a crash but is a
> safe easter egg: only the game quits in to BSOD, the console is never harmed, and it is avoidable by raising
> the Monitor in time. All other exits (incl. missing pak and the save
> import restart) go to the dashboard through `XLaunchNewImage`.

What started as a from-scratch reimplementation of FNAF1 on raw Xbox 360 XDK
(D3D9 + XAudio2, VS2010/PPC, C++03 — no lambdas, no nullptr) is now a
**MULTI-GAME shell**: one codebase hosts the whole classic series as
plug-in modules, each with its own assets bundle, renderer and game logic —
all dump-driven and tested on real hardware:

| Game | Ready | Implemented |
|---|---|---|
| **FNAF 1** [![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/603-five-nights-at-freddys/) | **100 %** — the most well-tested one of all, can be completed: the night flow, the custom night, the saves and the official achievements are all in | everything: nights 1–7 + Custom Night, full dump-mirrored AI (three-pass audit), cameras/doors/lights, jumpscares with the dump's exact timings, power-out (the real music box jingle + the dark-Freddy kill), Golden Freddy, hallucinations, phone call, pad rumble, all rare easter eggs (cove "IT'S ME", 1/10000 creepy, door jam). The death pipeline is dump-exact: scare → the "died" screen (fullscreen static + the one-pass white blip flash + the static loop on ch1, 10 s) → the backroom "gameover" (10 s, the 1/10000 creepy roll re-fires every second) → title. Controls match the official console port: LS pan, LB/RB lights, LT/RT doors, A raises the monitor and confirms the highlighted cam, D-pad moves the cam pre-selection, B exits camera mode / mutes the call, Y honks the nose. Saves (XContent + loose import) and achievements (official XLAST spa) are **HW-verified on a signed-in profile**. Left: nothing — only the documented deliberate deviations (Golden Freddy's shortened creepy screen + force-close, the power-out "steps" window; the EERIE/robotvoice room test is documented as exactly equivalent to the dump's vol-zone overlap) |
| **FNAF 2** [![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/605-five-nights-at-freddys-2/)  | **90 %** — the whole flow is finishable; open: the one-time .xlast add-on-achievement job and the Mangle office-crawl visual (a stub — the dump has no art for it) | the complete frame flow: dump-exact title, New Game → the HELP WANTED newspaper → the night card (the REAL per-night art cells, rare 1/1000) → the office, 6 AM (the REAL 18-cell 5→6 roll + the save) → the panning dream → "it's me"/"err" → the next night; the endings (paycheck/pink slip/robots-scrapped) writing beatgame; the custom night setup with the ten verbatim challenge presets (the sliders BECOME the office AI); death → the Game Over face → the 8-bit chain: the card's GLOBAL visit counter (>130, dump g10-g12) sends it to the face screen, and the face screen has its own 1/1000 roll (g4/g6/g7) into the SAVETHEM overworld (5x5 wrap grid), TAKE CAKE, GIVE GIFTS GIVE LIFE, Foxy's party, the turn rotation loader. The **freddy2 save** (level/cine/turn/beatgame/beat6/beat7/c1..c10, XContent + fallback, X-hold wipe) and the **add-on achievements** (slots 0-9 → spa ids 11..20, fnaf2_ach.ini, profile-write ready). The minigames' movement engine (grid-step + gate + sensors) is the reusable 8-bit model for FNAF3/4/SL. Left: NOTHING in code — the one-time .xlast task (enter the 10 add-on entries per docs/FNAF2_DLC_ACHIEVEMENTS.md §3b) and the Mangle office-crawl visual (a stub: the dump's Mangle — the object named "new foxy", whose AI counter is literally "mangle AI", g622 — has no office art at all, g372 hides "Active 20" while viewing == 0) v2.91: the "You Failed" achievement (slot 9) fires on every death |
| **FNAF 3** [![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/606-five-nights-at-freddys-3/) | **90 %** — the whole frame flow is in; open: the pixel-perfect backdrop collision became the rect kit, the arcade minigame picks are approximations | disclaimer (2 s, the 1/1000 rare boot), title (Springtrap scene + static bursts + titlemusic), the full night loop (FNaF3Game): hour clock (40 s night 1 / 60 s), the Springtrap room graph (10 rooms + 5 vents + monitor-gated attack stages), vent sealing (with the progress bar), the audio lure with the adjacency table, the five phantoms + Golden/Shadow Freddy, the maintenance panel (meters, reboots, the vent-error blackout + hallucinations + the 204 office foreground state), 15 cams with the dump feed table, jumpscares 778/792, the GOT YOU 2 window scare. **v2.63 — the whole dump flow, slot-resolved**: the jump values turned out to be STORYBOARD-SLOT indexed (the dumped names were file-indexed and wrong; resolved through the chunk-8747 handle list) — death now → the static frame (stare + flash, 5 s) → the Game Over screen (5 s / A → title, 1/1000 → rare2), the 6 AM win → next-day → the **load glitch screen** (cutscene+1, 5 s) → the **retro cutscenes frame** (the 5x5 pizzeria room grid: 250 ms / 30 px steps, the per-room barrier table, Shadow Freddy figures leading the way, rain/rat/scanline ambience, and the Purple Guy who hunts you down and takes the scene's animatronic apart — scene N after night N; scene 5 opens the back room where he hides in the Springtrap suit and dies) → the **end chooser** (cutscene != 5 → the next night card; == 5 → bad end / **good end by the Marion trigger**). The **six Atari minigames** (frames 19-24) on one platformer engine (100 ms walk/fall ticks, 60 ms rise, jump counters 7/9/10, feel-sensors vs the rect kit, balloon bounce floors, the 1024x768 viewport over the 3072x2304 world): **BB's Air Adventure** (the CAM 08 toy; the balloon pickup unlocks balloons everywhere), **Mangle's Quest** (the arcade cabinet, night 2; the cake pickup + four follower kids), **Chica's Party** (collect → feed four guests), **Stage01** (the keypad; zip pads), the **Glitch Minigame** (the night-5 dark room; the S-view teleports + the 1-in-2 glitch re-roll), **Happiest Day** (the CAM 03 puppet toy; all four kids fed → the goodend trigger → the float finale); the **extras menu** (animatronics viewer, minigame replays gated by goodend, the jumpscare player gated by beat6, the four cheats fast/ventproof/hyper/nocams that the office obeys). The **freddy3 save** carries the full dump key set (level/cine/beat6/4thstar/goodend/bb/cake/k1..k4/cheats). Console: X on the right cam starts a secret. Labeled deviations: pixel-perfect backdrop collision → the rect kit (coarse per piece), the arcade/cupcake/keypad cam picks are approximations (the BB/puppet cams are dump-pinned), a few minigame item positions (marked ~) come from the room kit v2.91: 26/26 dump frames — the cam-08 BB DOUBLE-click opens the exe's "demo end" screen (Group 702; img 46, Desolate_Underworld2, 10 s -> title), and the BB minigame moved to its only dump entry — the gameover rare roll (frame 6 groups 6/7) |
| **FNAF 4** [![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/607-five-nights-at-freddys-4/)  | **90 %** — the flow, the extras and the house cutscenes are in; open: the dialogue letters did not survive the dump (the talk box renders without text), the cutscene scripts are a timed walk | disclaimer, title (red sky + heading + menu with the tint selector), and the full night loop (FNaF4Game): five positions with the walk darks, the four threat lanes (Bonnie/Chica doors + breathing listen + shut-door visits + linger bedroom attacks; Foxy's closet with the forced flashlight and the bite; Freddy's bed counter with minis), Fredbear from night 5, the paranoia black-flash pipeline, 60 s hours with the per-night AI tables. **v2.64 — the whole dump flow, slot-resolved** (the same storyboard-slot discovery as FNAF3): the real **what night** card (INI night, the shadow pick forces nights 7/8, ambience + the 2.1 s clock beat), the real **night win** (the "6 AM" digits settle 2/2.5/3/3.5 s with the flicker, the fn4 writes, the 10 s route: night ≤ 5 → Cutscenes, 6 → the ending, 7 → the **lockbox**, ≥ 7 challenge/8 → title), death → **game over** (7 s → title), **Fun with Plushtrap** (the 9-position hall graph: in chair → stage 1 → far left/right → stage 2 → close left/right → stage 3 → got you; the A-hold flash; the darkness accumulator drives the 2 s move rolls; flash at stage 1 = he jumps back to the chair; flash at stage 3 = the win; the per-night clocks 90/60/45/30 s; the view anims are the dump's own tables incl. the 21-cell jumpscare), **Fun with Balloon Boy** (the same engine: 45 s clock, the bb1b-3b voice roll, the 500 ms stage-3 extra move, exits to the extras), the **lockbox** (after night 7; A = the unlock), the **extras** (10 rows: animatronics/making-of/jumpscares viewers, the Plushtrap and BB replays ("minigame play"), the **shadow nights 7/8**, the cheat toggles (house map/fast nights/radar/blind mode/insta foxy/mad freddy/all nightmare — the fast-nights cheat shortens the hours), exit), the **house cutscenes** (the walkable 5120x3840 world with the boy follower and the screen-follow pages; scene = the night, 0 → the card, 1-4 → the Plushtrap intro, > 4 → title), the **ending** typewriter hold, the test/demo skip screens. The **fn4 save** carries the dump key set (night/scene/beat5..beat8/s1..s6/test + the cheats). Labeled stop-gaps: the cutscene/ending dialogue letters are sprite images whose strings did not survive the dump (the talk box renders without invented text), the minigame timer/lockbox/captions ride debug font, the cutscene scene scripts run as a timed walk (the dump's 202 per-scene trigger groups simplified) v2.91: the shadow-night catch (extras row 5 after beat 6) routes to the exe's nightmare jumpscare (frame 15: the distortion loop, 5 s -> load extras) |
| **Sister Location** [![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/608-five-nights-at-freddys-sister-location/) | **90 %** — finishable (nights 1-6 -> the credits ending + the custom night); open: the keypad code, the 8-bit Baby platformer, the Baby's Room task, the custom-office art | the streaming loader (the 1.5 GB pak room-to-room), the dump flow on slot semantics (Warning -> title -> the Elevator -> the Circus Control hub -> vent hops/walk rooms) with the W-hold movement model, the Ballora Gallery dance (walk = noise, the side pan, kill over 600), the Funtime flash beacon, the vent crawl, Baby's Room night end, the per-night Script Event presets and the death-resume presets. **v2.91 — finishable**: the save no longer clobbers at module load (Continue kept night 1), the Ballora pan is real (the XAudio2 output matrix), the extras unlock on the night-5 win, and the finale chain runs per the dump: Girl Voice's six line_N voices route night 4 -> intro -> P&S and night 5+ -> P&S 2 (Ennard) -> the **Final Encounter** (the hour hand 60 s/hour, Ennard's approach rolls — hide on the cue or die; 6 AM = B_final_16 + the custom-night unlock) -> Baby's Room -> tv show -> red fade -> bathroom -> **credits**; the **custom night** (frames 29-35) plays with ten AI levels 0-20 and three defended lanes (Ballora LB / F.Foxy RB / Lolbit Y toggles), death -> its own screen, the first win plays the 8-bit cutscene, the third routes the Final Cutscene with the star. Left (labeled): the keypad 5718 (the code is mined from the digit voices; the keycard reward rides the 8-bit game), the 8-bit Baby platformer, the Baby's Room task, the Hub shock buttons, the custom-office frame art (text panels for now) |
| **FNAF World** | **70 %** — playable: title -> file setup -> the overworld -> the dialogue; the battles are still labeled placeholders | the exe's splash/title (the slide-ins, the sparkles, the Demo plate gated off — this is the full v1.24 Update 2), the **file setup** (frame 3: three slot plates with "Name/Level" summaries -> new game / continue -> the YES/NO confirm; the port's single save reads as slot 1, labeled), the **overworld** (frame 5: all 2207 instances painter-sorted, the name-classified collision grid, the camera window, zone grounds swapped per area from the exe's camera-backdrop family — grass/pond/snow/water/stone, the 28 coin chests at the exe's positions paying faz-tokens — the first seven also grant chips, interim/labeled — wild-area encounters), the **battle** (Battle_Rework semantics: 5 s cooldowns + the enemy stagger, HP bars, graves, floating damage; victory pays tokens, defeat runs the exe's game over plate -> title), the party walk tables from the exe's `character` animations (Freddy/Bonnie/Chica/Foxy), and the **world menus** (frames 4/7/12): PARTY swaps the four members, CHIPS equips per member, BYTES lists — the inventory rides save blob v2 (v1 files read fine). Left (labeled): the menus' frame art (text panels now), the battle enemy sprites, the full exe chip/byte data, dialogue, the mode/difficulty picks at new game, the shops, the underground, fishing, bosses |
| **Fury's Rage** | **70 %** — playable: title -> character select -> the beat-'em-up level (step 1 of 2) -> the endings; the level's enemies and boss fights are still the first step | the dump-driven title, the character select (the game's own roster — Freddy, Monty, Roxanne and Chica; there is no Bonnie and no Foxy), the camera caption and the bezel around the feed, the level with the dump's own backdrop bands, floor, crates and fighter sprites, the wave director over the dump's enemy table, the endings; the level's gameplay is "step 1" (the world and the fighters are the dump's, the enemy behaviour is simplified) |
| **Freddy in Space 2** | **70 %** — playable: title -> stage select -> the shooter level (step 1 of 2) -> the endings; the level's rooms and pickups are still the first step | the dump-driven title, the stage select, the level with the dump's own room art, the shooter movement and the pickups, the endings; the level's gameplay is "step 1" |

One boot shows a **parts menu** when more than one bundle is present: the
games that are installed are listed (a missing one is simply not listed),
the chosen row has its own accent colour, and the panel on the right tells
what is really there — the bundle and its size, whether its header checks
out (READY / AVAILABLE) and the readiness bar. The bar is the share of the
game's own parts the port has in full, the same numbers as the table
above: every module reports its own count of the steps it has finished
and the steps it planned, so the shell never invents a percentage.
The shell ships ONE `.spa` — the Xbox identity and every game's achievements in
a single file (the official XLAST set of FNAF 1 plus the FNAF2 add-on ids) —
and each game has its own `*.pak` (textures + sounds, built by our tool from
that game's own dump).

Русская версия: [README.ru.md](README.ru.md).

> [!NOTE]
> **Project rule:** the only source of truth is the **game dump**, taken with
> our own clean-room tool **[CTFAK-CPP](https://github.com/Sergey004/ctfak-cpp)**.
> Wikis, third-party ports and "I remember it being this way" are not
> sources — they are checklists of what to look up in the dump. Every
> deliberate deviation from the dump is labelled as such in the code and in
> the changelog.

## Status (v2.180)

**Latest changes (v2.180, brief):**

- **FNAF3 vent sealing works**: the dump's camera ids 11–15 are now mapped
  correctly to the port's internal vent rooms, so a sealed vent bounces
  Springtrap back instead of letting him through.
- **The between-night retro scenes run 1→2→3→4→5**. The dump's
  `cutscene = night number - 1` assignment is restored, and frame timers no
  longer leak across fade transitions; scene 5 reaches the suit finale and
  the bad ending.
- The full offline playthrough regression passes: F2, F3, F4, SL, SL Resume
  and FNaF World — **0 failures**.
- Details: `CHANGELOG.en.md` v2.180 and `docs/FNAF3_DUMP_REVIEW.md`.


---

## Status (v2.176)

**Latest changes (v2.175–v2.176, brief):**

- **FNAF4 now uses the console control layout** (the user's Xbox table):
  left stick = look, **A** = to the doors/closet, **B** = back, **X** =
  flashlight, **D-pad down** = look at the bed, **RT** = hold the door,
  **Y** = honk Freddy's nose, left stick = move in the minigames.
  Freddy's nose is a real action now (the dump's group 457).
- **Looking at the bed shows the bed** — the dump creates a separate
  full-screen "bed view" object (the dark frame 497, and Freddy's art
  with the flashlight), it does not light up the room.
- **The FNAF4 night chain advanced by one night too few** — after night 1
  the port replayed the title intro and the night 1 card; now the route is
  night -> cutscene -> plushtrap -> next card, night 6 -> the ending,
  night 7 -> the lockbox.
- **The control hints are an optional overlay** ("mod") with the console
  button names; the **D-pad up** toggles them.
- The FNAF4 dump is indexed in `docs/FNAF4_DUMP_REVIEW.md`.
- Details: CHANGELOG v2.175-v2.176.


---

## Status (v2.162)

**Latest changes (v2.162, brief):**

- **The FNAF2 camera feeds are the dump's own rows now** (91 event
  groups, generated from the dump) — the hand-written table had drifted
  and picked the wrong feed in 26% of all states.
- **The flashlight works on the cameras now** (the dump's groups 35-43),
  and the golden Freddy's attack needs the light in the office.
- **The vent (hall) lights follow the dump** (monitor down, mask open, BB
  not at the desk) and the office shows the battery gauge + the REC dot.
- Details: CHANGELOG v2.162.


---

## Status (v2.161)

**Latest changes (v2.161, brief):**

- **Three Sister Location wave-2 screens were black and now show their
  art** — the dump's frames 17/26/35 are bigger than the window and the
  CTF runtime scrolls them. The port now uses the dump's "set scroll
  position" convention (the viewport's top-left = the marker minus half
  the viewport).
- **The black overlays use the dump's own alpha** — the CTF `blend` byte
  is the object's alpha and the "set ink coefficient" events drive the
  fades; the covers no longer hide whole screens.
- **The wave-2 animations run from the frame's start** (the CTF runtime
  restarts them with the frame) — the custom night menu and the custom
  8-bit cutscene got their art back too.
- Details: CHANGELOG v2.161.


---

## Status (v2.160)

**Latest changes (v2.160, brief):**

- **FNAF4's extras animatronic names are drawn now** (the last visible
  text the port left out) — the dump's own names, with the animatronic
  sprite per pick and the name right-aligned at (586,34).
- **The atlas carries a "Wasco Sans" face** (18 faces): the mapped free
  substitute, since the face is not a standard Windows font.
- **The font bake prefers your Windows originals** — every face resolves
  through a `pick` helper (the Windows original when the system has it,
  the free substitute otherwise).
- **FNAF4's live text is placed with the art** (it sat ~160 px too far
  left). Details: CHANGELOG v2.160.


---

## Status (v2.159)

**Latest changes (v2.159, brief):**

- **FNAF World's three file slots are three real saves** (the dump opens
  a per-slot INI section when a slot is clicked); the old single save
  migrates into slot 0, and the file setup shows each slot's summary.
- **FNAF3 keeps the dump's own `beatgame` key** (the 6th-night unlock)
  instead of deriving it from the saved level.
- **The Sister Location prologue is a staged sequence** (the dump's frame
  16: the stage counter, every stage's voice and the rule that advances
  it — the table is generated from the dump) and the "4 continue" flag
  is implemented. Details: CHANGELOG v2.159.


---

## Status (v2.158)

**Latest changes (v2.158, brief):**

- **Every resume path was audited against the dumps** and written up in
  `docs/RESUME.md` (the INI keys per game, what the continue restores,
  what a death resumes).
- **Sister Location now resumes exactly where the save says:** the title
  reads the INI `sl`, clamps the night to 1..5 and rewrites the file; a
  new game keeps the unlocks (only the Delete cheat wipes them, as in
  the original); a night-2 death before the Ballora ends the night (the
  win screen — the dump's "night 2 checkpoint"), the other nights
  resume with their Script Event (81 / 111 / 57 / 512) and the night-4
  death resumes at the intro card.
- The rest already matched the original (FNAF1/2 continue with the
  saved night, FNAF4 with the saved cutscene scene, FNAF World with the
  file slot). Details: CHANGELOG v2.158.


---

## Status (v2.157)

**Latest changes (v2.157, brief):**

- **Sister Location has the official console controls.** The left stick
  walks (LB + stick up = the scurry), the **right stick drives a virtual
  cursor**, **A** is the single "interact" button ("aim at the button,
  then A"), B goes back, the D-pad serves the menus — the retail scheme.
  The cursor is the dump's own click model (the PC build moved an
  invisible 2x2 px proxy with the mouse and hit-tested it against the
  clickable objects; the rectangles are generated from the dump into
  `include/SLHot.h`), and the hub's vents, the elevator, the Parts and
  Service's face buttons, the custom menu and the custom night's doors
  are now contextual.
- **Two SL bugs fixed on the way:** the Funtime Auditorium was
  unwinnable (the walk was charged to Foxy's distance every frame
  instead of on the key press, per the dump) and the third night looped
  forever between the vent and the hub.
- **Sister Location is finishable**: the headless beat test now plays
  from the warning screen through nights 1-4 to the credits. Details:
  CHANGELOG v2.157.


---

## Status (v2.91)

**Latest changes (v2.91, brief):**

- **Full-gameplay wave.** SL is finishable end-to-end: the save no longer
  clobbers at module load, the Ballora pan is real (`SetChannelPan`), extras
  unlock, and the finale chain is in per the dump — Girl Voice's six lines
  route night 4 -> intro -> P&S and night 5+ -> P&S 2 -> the Final Encounter
  (hour hand + hide-on-cue) -> Baby's Room -> tv show -> red fade -> bathroom
  -> **credits**; the custom night (10 AI levels, three defended lanes) runs
  through its death/win screens, the first-win 8-bit cutscene and the Final
  Cutscene with the star.
- **FNAF World plays**: the exe's overworld (all 2207 instances, collisions,
  camera, zone grounds per area, coin chests, wild encounters) and the
  Battle_Rework battle (5 s cooldowns, HP bars, graves, tokens).
- **Dump fixes**: F3's cam-08 BB double-click -> the missing "demo end"
  screen (26/26 frames now covered) and the BB minigame moved to its real
  gameover-rare-roll entry; F4's shadow-night catch now runs the nightmare
  jumpscare -> extras; F2's "You Failed" achievement fires on death.
- **The World got its file flow.** The exe's file setup (frame 3: the slot plates -> new game/continue -> YES/NO) stands between the title and the overworld; defeat runs the exe's game over (frame 6: the "death" sample, the img 3405 plate, 5 s -> title); Y/START opens the world menus (frames 4/7/12 — PARTY swaps members, CHIPS equips per member, BYTES lists), and the party/chips/bytes inventory rides save blob v2 (v1 files read fine).
- Harness-verified through the port's own renderers (all six games; new FNAF
  World driver + the F2 monitor shots fixed). Details: CHANGELOG v2.91.


---

## Status (v2.81)

**Latest changes (v2.76–2.81, brief):**

- **Async room sounds + Russian achievements (v2.81).** SL room sounds are
  no longer read mid-frame — they ride the same background worker as the
  textures (ctfak collects each frame's sounds from the events and re-groups
  the blobs; `PreloadSoundIndices` + the load race is closed). All 100
  achievements are translated to Russian inside the spa (the `ru-RU`
  locale) — the dashboard shows the console's language.
- **A separate save per game (v2.80).** Every module writes into its own
  XContent container with its own dashboard tile ("…2 Save", "…3 Save",
  "…4 Save", "Sister Location Save") — the Minecraft world scheme. Progress
  migrates automatically from the old single tile on each module's first
  launch; the old tile (which is F1's tile) stays as a full backup.
- **50 achievements in one spa (v2.79).** The `.xlast` now carries the
  official Xbox One achievement sets (F2/F3/F4/SL — 10 achievements and
  1000G each, ids 11..50; F1 = 1..10 as shipped), with the PS4 trophy art
  as the icons; built with the XDK `spac.exe` CLI, 0 errors. The spa's
  string table is filled with real texts (it held `<String text>`
  placeholders — that is what the dashboard showed). The F2 slots are
  remapped to the set; F3/F4/SL are declared — the unlock code is the next
  step (`docs/ACHIEVEMENTS_SETS.md`).
- **SL's seamless loads (v2.78).** The Sister Location pak is re-sorted
  "by rooms" (shared images in the head, each room's set as one contiguous
  run; every other game untouched), and the port streams the next room in
  the background **inside the dump's own transitions** — the elevator ride
  (35 s), the "load" router and the vent crawl. No invented loading
  screens: the mid-room hitches are gone, and the "loading" is exactly
  what the original shows.
- **Dump-driven fades (v2.76).** Every frame transition in every game is now
  the dump's black CFT fade with the dump's own durations (0.56–2.03 s)
  instead of hard cuts. The switch is deferred: the old screen stays alive
  while it darkens, the new one enters with its own fade-in. One shared
  mechanism (`SpriteBatch::DrawSolid` + `include/ScreenFade.h`); SL has no
  frame-level fades in its dump — noted, left unchanged.
- **F2–SL controls fixed (v2.77).** The game selector shows only at boot (no
  more abrupt exits into it); B belongs to the game again (the core used to
  hijack it as "back to selector"); `WantsExit()` is finally called — the F2
  "rare exit" screen no longer traps the player; the F2 dream and the SL
  cutscenes skip on A; the F2 intro dream plays only on a fresh install
  (an existing save boots straight into the menu).
- **Leaving a game = the Guide button** (the big X, `0x0800`) or the game's
  own "End application" (the dump's Escape).

Earlier:

- **FNAF1 — 100 %, playable 1:1** (see the table above): XContent saves and
  achievements are verified on hardware with a signed-in profile; only the
  documented deliberate deviations remain.
- **FNAF2/3/4 — 90 %**: the entire frame flow slot-resolved
  from the dumps (v2.63/2.64), minigames, saves, endings, the customize
  screen; all text and counters ride the dump's own sprites (v2.67–2.69).
  The last tenth is the labeled gaps each game still carries (the add-on
  task, the rect collision kit and the arcade picks, the talk box without
  text).
- **Sister Location — 90 % (finishable)**: the streaming loader handles the 1.5 GB pak,
  wave 1 is live (elevator → hub → vents/walk rooms, Ballora/Funtime,
  the fnaf_sl save); open: the keypad code, the 8-bit Baby platformer and
  the Baby's Room task.
- **FNAF World — 70 %, Fury's Rage / Freddy in Space 2 — 70 %**: the
  titles, the menus and the endings are in; the world / beat-'em-up /
  shooter levels are "step 1" (the dump's own art and layouts, simplified
  gameplay).
- **Visual parity (v2.66–2.71)**: the offline harness `tools/offline` renders
  every screen from the dumps on PC; the `--pak` mode pushes textures through
  the console-identical DXT chain (a pak render is 1:1 with the reference).
  From console HDMI-capture reports the invented layers were removed: the F2
  office carries no hand tint or permanent static; the F3 title is completed
  to the dump (fade rules / footer / progress stars gated per the title
  events, the nightmare/extras rows hidden until beat5); the F3 office
  dropped the invented static bursts; the F3 HUD is pinned screen-fixed;
  the F4 night card got its fullscreen bed backdrop.
- **The XDK Release build is green**: the vc100 traps are closed — no
  braced-init-lists as call arguments, and cross-TU helpers are declared at
  namespace scope (MSVC 2010 binds a block-scope `extern` to the global
  namespace → LNK2019; proven with the real XDK cl.exe from WSL2 via
  dumpbin).
- The dumps sit next to the tool: FNAF1/2/3/4 + SL
  (17/27/26/19/36 event frames, paks 0.1…1.5 GB).

Full session history: [CHANGELOG.en.md](CHANGELOG.en.md) /
[CHANGELOG.ru.md](CHANGELOG.ru.md).

Full history: [CHANGELOG.en.md](CHANGELOG.en.md) /
[CHANGELOG.ru.md](CHANGELOG.ru.md).

## Architecture

```
CORE (app shell — main.cpp + shared systems)
  D3D9 60 Hz loop · SpriteBatch/render targets · TextRenderer
  PakLoader (eager + streaming) · AudioSystem (XAudio2 dB mixer)
  InputSystem (XInput) · fades · XContent saves · achievements · debug console
────────────────────────────────────────────────────────────
AppModule (contract: Name/PakName/Load/Tick/Render/WantsExit)
────────────────────────────────────────────────────────────
FNaF1Module (active)   FNaF2Module   FNaF3Module   … (FNAF4/SL/UCN)
```

- The core never includes game headers; a module never owns the device — it
  receives `AppServices{audio, pak, batch, text}`.
- Registry: `include/AppRegistry.h`. The full stage-by-stage migration plan:
  [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Building and running

1. **Toolchain**: XDK build — VS2010 + Xbox 360 XDK (`FNAF1-Recomp-proj.vcxproj`).
   Cross-platform is not a goal; the PC paths in the code are stubs.
2. **New files** must be added to the `.vcxproj` manually (the project tree is
   synced between machines; the file list is simply `src/` + `include/`).
3. **Assets**: `fnaf1.pak` must sit next to the XEX (see "Asset pipeline").
   Without it you get the system "Missing fnaf1.pak" message box.
4. **Running**: Xenia for fast iteration, or a console (RGH/JTAG — the game
   runs from HDD). When several `*.pak` bundles are present, boot shows a
   **game selector** (D-pad select, A launch, B = FNAF1). Command-line
   arguments: `1..7` picks the starting night, `fnaf2`/`fnaf3`/`fnaf4`/`sl`
   force a module (dev).
5. **Two builds**: default — system (saves/achievements in XContent);
   `FNAF_LIVE_SAFE` — the live-safe variant (save at `game:\save\freddy`,
   local achievements).

## Controls (console scheme)

| Action | Button |
|---|---|
| Look around the office | Left stick ←→ |
| Door lights | LB / RB |
| Doors | LT / RT (analog) |
| Camera tablet | A |
| Camera navigation | D-Pad |
| Pause | Start |
| Back | B |
| Freddy's nose (office) | Y |
| DEV menu | Start+B |
| Sprite browser | LB+RB (in menus) |
| Perspective tuner | L3+R3 (Y — reset knob) |

### Video settings (v2.163)

The **camera-switch white flash** is a separate setting — the original
draws it at full brightness (the dump's flash object is opaque), which
harsh on a TV. It is softer by default:

* the DEV menu (Start+B) → "Camera switch flash [ NN% ]" — ← / → change it
  in steps of 10 (0 = off, 100 = the original's full brightness);
* `dev.ini` next to the XEX: `camflash=40` (0..100 percent) — the value
  is read at boot, so it survives a restart.

The setting only scales the flash; the flash's frames and timing stay
the dump's (the 9-frame burst at speed 70).

## Asset pipeline (CTFAK-CPP)

Tool: **[ctfak-cpp](https://github.com/Sergey004/ctfak-cpp)** — a clean-room
C++ reimplementation of a Clickteam Fusion runtime dumper/repacker. The full
cycle for any game in the series:

```bash
# 1) dump assets and make GPU-ready .pak (All happends in RAM, so need 2+ GB of RAM):
./build/ctfak-cpp(.exe)  <game>.exe 
Type "1" for Recomp Pack 
```

Results land in `build/Dumps/<Game>/`:

- `Events/*.txt` + `ALL_EVENTS.txt` — the event program (conditions/actions/
  parameters);
- `JSON/application.json` — objects/frames/animations;
- `Images/`, `Sounds/`, `Packed Data/` — raw assets;
- `RecompPack/<game>.pak` + `pak_manifest.json` + `asset_mapping_<game>.hpp`.

**Asset tables** (`include/assets/asset_mapping_*.hpp`): each lives in its own
namespace (`fnaf1::assets`, `fnaf2::assets`, …, `sisterlocation::assets`)
with `ASSET_COUNT`; a game module includes only its own table — no symbol
collisions. They are the ground-truth {index, filename, w, h, alpha} used for
verification and for the per-game asset tables of stage 4.

**Streaming**: `PakLoader::LoadStreaming()` ("sliding over the file" — only
tables stay resident, blobs are read at their `dataOff` on first use, and
`PreloadAsync` pulls the next room in the background) will be activated by
the SL module; SL's pak is ~1.5 GB, which cannot fit the 512 MB UMA pool
eagerly. FNAF1/2/3/4 stay on the eager `Load()`. The games run **from HDD**,
so the XDK's DVD stack (XFileCache, ReadFileScatter, physical sort keys)
does not apply.

## Saves

- The save file is the original extension-less **`freddy`** (INI:
  `[freddy]` with `level`/`beatgame`/`beat6`/`beat7`). The system build uses
  an XContent content named `freddy`; Live Safe uses `game:\save\freddy`.
- At boot the system build detects a loose `freddy` next to the XEX and
  offers to import it into XContent ("Do you want to import the save found
  in the game folder?" → "Import complete. Please restart the game." + exit).
- Achievements are separate (`fnaf_ach.ini`); by default they go through
  `XUserWriteAchievements`.

## Documentation (`docs/`)

| File | Contents |
|---|---|
| `ARCHITECTURE.md` | core+modules, dumps of every game, migration stages |
| `AI_MECHANICS.md` | the animatronic AI, 1:1 with the dump's event groups |
| `CAMERA_FINDINGS.md` | the canonical camera-feed table |
| `AUDIO.md` | sound bank, channels, action numbers |
| `OVERLAY_MAP.md` | overlays/statics of every screen |
| `PERSPECTIVE.md`, `PERSPECTIVE_TUNER.md` | the office parabola and its tuner |
| `TABLET_FLIP.md` | the tablet raise/lower animation |
| `RESTORE.md`, `XDK_NOTES.md`, `pak_format.md` | restoration, XDK notes, pak format |

## Versioning

`v2.XX` is bumped in the banners of `src/main.cpp` and in both changelogs at
the same time. Rule for behavior disputes: read the event groups in
`Events/*.txt`, not the wiki; a deviation from the dump gets its own
"deliberate deviation" entry.

## Third-party audio decoder attribution

The game runtime uses the unmodified single-header
[`dr_wav.h` and `dr_mp3.h`](https://github.com/mackron/dr_libs) by
**David Reid (mackron)**. `dr_mp3` is based on
[**minimp3 by Lieff**](https://github.com/lieff/minimp3). Both dr_libs headers
offer public-domain / MIT-0 licensing; their original copyright and license
notices are retained verbatim. Source URLs, upstream attribution and file
hashes are recorded in
[`FNAF1-Recomp-proj/include/third_party/README.md`](FNAF1-Recomp-proj/include/third_party/README.md).

## Disclaimer

An unofficial fan-made mod for personal use on a console. A legally purchased
copy of the original game is required—all resources were extracted from it. It is prohibited to
distribute the assets or pre-built images containing them. (In other words, build it yourself.)

## For those who are against AI-generated code

Feel free to create a port like that yourself; I don't mind.
