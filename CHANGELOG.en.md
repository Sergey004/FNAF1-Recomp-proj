# Changelog — FNAF1 Recomp (Xbox 360)

Notes on what is done and what is left. Versions match the code
comment tags (`v2.8`, `v2.14`, …, `v2.32`) and the historical notes.

## v2.191 — Text entries in the pak (localization via mods)

- New additive pak section: a 16-byte text table (nameOffset,
  dataOffset, dataSize, encoding; 0 = UTF-8, 1 = UTF-16LE) between
  the sound table and the name pool, counted in the header word
  that was the dead `numMus` field. Old readers jump to
  `stringsOffset`, so existing paks load unchanged; base paks ship
  zero text entries. `PakLoader::FindText()` returns a
  `PakLoadedText*` or NULL; overlays replace by name or append,
  like textures and sounds, in both eager and streaming modes.
- `PakText_Get()` decodes an entry into a display string for the
  ASCII-only font atlas (Cyrillic is transliterated, other
  non-ASCII becomes `?`) and falls back to a hardcoded English
  string when no entry exists. FNaF4's cutscene and ending talk
  boxes (`fnaf4_cs_NN`, `fnaf4_end_NN`) now resolve through it.
- CTFAK `modpack` gains kind `"text"`: a UTF-8 file becomes a
  text entry (`format: "utf16le"` converts it). This makes a
  localizer a plain mod — translated WAV/MP3 sounds via the
  existing sound kind, translated strings via text entries.
  `docs/LOCALIZATION.md` documents the names and workflow.
- Verified: host proof for `PakLoader` (eager + streaming,
  replace/append, counters) and `PakText` (fallback,
  transliteration); CTFAK test suite (90 tests) including the
  new text-entry test. Xbox build not checked here.

## v2.190 — Audio: decoder-first — every sound through AudioDecoders

- `PakLoader` no longer normalizes the sound bank. `Load()`,
  `LoadStreaming()` and both mod-overlay paths hand `AudioSystem`
  the raw pak blob, and `PlayInternal()` decodes it once per Play:
  RIFF/RIFX/RF64 via dr_wav, headerless PCM via the new
  `DecodeHeaderlessPcm` (8-bit expansion; 16-bit byte order judged
  from the payload by the old amplitude probe, swapping only when
  the stored order differs from native), everything else via
  dr_mp3 then dr_wav. Ogg is rejected explicitly. The decoded buffer
  lives in the voice slot until the voice is destroyed.
- Retired: the four-pass `NormalizeSounds()` (RIFF peel, pak-wide
  byte-order vote, 8-bit expand, final 360 swap), streaming
  `NormalizeOne()`/mini-vote, the `SndIsKnown8bit` name+size special
  case, and the riff/swapped/8bit load statistics. Base-pak and
  mod-overlay sounds take the identical pipeline.
- Verified: host unit probe for `AudioDecoders` (LE/BE/8-bit/stereo
  headerless, RIFF, rejection cases) passes; `tools/audio_decode_probe`
  decodes a real MP3 and a RIFF WAV. Xbox build not checked here.

## v2.189 — 4:3 output: detect via XGetVideoMode, squeeze frame on output only

- `InitD3D` queries `XGetVideoMode` before device creation and, when
  the console reports a hi-def non-widescreen (4:3) output, sets
  `SpriteBatch::SetOutput43`. `FrameEnd` then resolves the finished
  frame and redraws it squeezed into the central 960×720 of the
  1280×720 back buffer — no back-buffer resizing, no mode switching,
  no asset or game-logic changes. 16:9 outputs are untouched.

## v2.186 — FNAF4: the §3 art sweep — extras in full, demo, title, ending

- **Extras (frame 10), per the dump's event groups.** Navigation is now
  clamp 0..9 with a per-row pick ceiling (6 on rows 0–3, 1 on rows 5/8,
  2/3 on the cheat/challenge rows), beat gating (rows 2–5 beat6, row 6
  beat7, rows 7–8 beat8) with alpha-200 dimming on locked rows, and the
  cheat/challenge toggles with the dump's mutual exclusivity (mad freddy /
  insta-foxy / all nightmare). The viewer window renders the foxy and
  fredbear strips (928–934 / 945–951) by pick, the 26-cell jumpscare
  animation, the plushtrap and BB plates, the shadow-freddy plate, the
  redline sliding to the selected row, and the left/right arrows with
  their dump visibility rules.
- **Office (frame 3):** "bonnie hide" (16 cells) and "Chica hide"
  (20 cells) play while the flashlight is held once the hall peek has
  armed them.
- **Title (frame 1):** the redline selector, the beat stars (937) and
  the six challenge dots (s1–s6), the demo badge, falling leaves and
  vertical bars. 30 s of title idle enters the demo (the dump only reads
  the DEMO counter; the threshold is the honest constant, reset by any
  input).
- **Demo (frame 16):** new `SCR_DEMO` — fullscreen img 313, any input
  wakes to the title, 100 s (timer 5000) goes to the game-over screen.
- **Intro (frame 6):** fullscreen img 864 at (3,3), instead of the
  frame-17 card on both.
- **Ending (frame 13):** "Backdrop 2" (1179, alpha ~0.7) under the
  scanline backdrop and the three small figures 1166/1167/1168, hidden
  one by one as the lines advance.
- **Cutscenes (frame 12):** layer 2 joins the generated world table, so
  "wall 15" (145) is drawn; **minigames (7/18):** the star (843)
  twinkles at the top of the hall.
- Verified: `offline fnaf4` renders 41 frames (extras rows locked and
  unlocked, demo, intro 6/17, ending, title); `beat f4` passes
  (nights 1–6 + ending).

## v2.185 — FNAF4: the walk darks are real animations, plus closetcreak

- **The walk darks are cell sequences, not a crossfaded still.** "dark
  left" [45,46,48,49,50,51], "dark right" [160,161,178,181,183,226] and
  "dark center" [57,56,55,54,53,52,121] play at speed 50 (30 fps) — 6/6/7
  cells. The luminance check (strips 61→0, 63→0, centre 162→0) confirms
  the darks only ever go darker, so a walk BACK plays the same cells in
  reverse. The walk timer is now the cell count (6/30 or 7/30 s), not a
  flat 0.45 s guess.
- **closetcreak** [121,147,149,150,151,153,155,156,202,203,204] (11 cells,
  centre 0→162) plays when a closet walk-back ends at the centre
  (dump g41/g43 → g54).
- **"carpet run" deliberately stays out**: it plays right behind the dark
  in the dump, but its cells are near-black at both ends with only a faint
  mid-walk lift — the dark alone carries the readable motion.
- Verified: `offline fnaf4` renders distinct mid-walk / walk-back /
  closetcreak frames (`[walk] after A/B` diagnostics confirm the dark
  sequences); `beat f4` passes (nights 1–6 + ending).

## v2.184 — FNAF3: hybrid screen control — buttons from any pan, plus the PC edge flips

- **LB / RB raise their screens from ANY pan.** In the dump the flip is a
  mouse click on the lever (`flip it out`, layer 4 at world (1874,93)),
  gated to scroll ≥ 1488 (g21) / scroll ≤ 512 (g41) — a click at the
  stop. On a pad the direct button is now the primary trigger, so a vent
  seal or a lure no longer costs a 2 s pan first. Drops stay ungated, as
  in the dump.
- **The PC edge trigger survives as a secondary one.** Driving the pan
  onto a stop while the matching screen is down raises it automatically,
  exactly as the lever click did. A latch (`m_edgeRight` / `m_edgeLeft`)
  makes the edge fire once per stop and re-arms only after the pan leaves
  a 64 px deadband; a manual raise or drop clears it. The pan still
  freezes while a screen is up, so an edge-raised screen cannot slide.
- **Edge latches start armed for the right stop only** — the pan begins
  at the left stop with the panel down, and an armed left latch would pop
  the panel open in the first office frame.
- Verified offline: `offline fnaf3` renders the monitor at pan 976 and
  the panel at pan 0 byte-identical to the pre-hybrid build (the edge
  flips now raise them); `beat all` passes with 0 failures.

## v2.183 — FNAF3: the pan freezes with the screens up, and layer 4 is aligned

- **The pan freezes while either screen is up** (dump g17–g19 require
  `viewing == 0`; the panel freezes it too), and the raise gates stay as
  in the dump — monitor at pan fully right (scroll ≥ 1488, g21), panel at
  pan fully left (scroll ≤ 512, g41). The monitor, the cam map and the
  panel rows therefore never drift against each other in play.
- **Layer 4 now draws on the same world projection as layer 0** (`kStretchX`,
  as inside the capture) instead of `kScale + kOffsetX`. The cam map and
  the panel rows used to sit ~17% off in X from the monitor frame and
  `screen2` they ride on; the warp itself still touches only the layer-0
  capture, as in the dump. `DrawWorld`'s culling now uses the matching X
  scale.
- Verified offline: `offline fnaf3` renders the monitor at pan 976 and
  the panel at pan 0 with the map and rows registered to their frames;
  `beat all` passes with 0 failures.

## v2.182 — FNAF3: the monitor and maintenance panel are flip-down world objects

- **Both screens now render inside the office's 2000×768 world, not as
  full-screen states.** Frame 3 g741 creates `monitor`, `camera screen` and
  `screen2` as children of `00 anchor 4` (hotspot (0,0)), all layer 0,
  `ScrollingIndependant=false`: create (2000,382) / hotspot (872,306) →
  world top-left (1128,76) for the 873×679 monitor frame; (1555,411) /
  (412,324) → (1143,87) for the 825×650 feed; (552,780) / (499,610) →
  (53,170) for the 756×611 panel. They scroll and warp with the office,
  drawn after the office art. `FNaF3Module` always renders `RenderOffice`;
  `RenderMonitor`/`RenderPanel` remain as the offline audit's screen-space
  composition.
- **Layer 4 rides the world, not the screen.** The cam map (instance
  (1770,560), hotspot (211,200) → top-left (1559,360)) and the panel's
  rows/badges/cursor draw unwarped through `DrawWorld`; the meter messages
  (g293–298) show on the feed while viewing ≥ 2 and the matching meter is
  ≤ -10. The map builder is shared by both paths.
- **The raise gates follow the dump.** The monitor flips up only at pan
  fully right (dump scroll ≥ 1488, g21) and the panel only at pan fully
  left (scroll ≤ 512, g41); both drops are ungated, and the pan freezes
  while either screen is up.
- The beat-test FNAF3 strategy pans fully right before pressing RB.
- Verified offline: `offline fnaf3` renders the office with the monitor
  raised at pan 976 (map on layer 4, office visible at the edges) and the
  panel at pan 0 (rows on layer 4 over screen2), plus the screen-space
  audit frames; `beat all` passes with 0 failures.

## v2.181 — FNAF3: office, monitor and maintenance panel no longer overlap

- **The office starts at pan 0, not 488.** The dump's scroll starts at world
  (512,382) with a 1024 px viewport, so the left edge is 0; the port
  hard-coded 488 and hid the left door. Both `ResetToTitle` and
  `InitNightState` now start at 0 (clamp 0..976 unchanged).
- **The monitor and panel are separate full-screen states, not overlays.**
  `RenderMonitor` now goes through `RenderPanel` alone when the panel is open
  (no feed/map underneath), and the GOT YOU 2 flash covers feed, frame and
  map. Positions come from g742's runtime anchors: feed at (100,60), monitor
  frame at (85,49), map at (590,298) — the last confirmed by opaque-pixel
  template match against the original 1024×768 CAM09 capture. The frame
  (img 75) is 99.5% opaque black, so it is drawn *behind* the feed.
- **The maintenance cursor uses its dump hotspot** (36,15 → left 121), so it
  no longer covers the first letter of the selected row; the panel keeps its
  native 756×611 size at (37,154).
- **`SCR_WAIT` goes straight to the office.** It called `StartNight` (back
  through the night card) and then `RequestScreen(SCR_OFFICE)`, which faded
  the card out for 1010 ms instead of showing it. The night state is now
  armed in `SCR_WAIT` itself and the office is entered at once; the card has
  already shown via `TickWhatDay`.
- Verified offline: `offline fnaf3` renders office/monitor/vent-map/panel
  against the real dump pixels; `beat all` passes with 0 failures.

## v2.180 — FNAF3: working vent seals and the complete scene chain

- **Sealing a vent now really stops Springtrap.** The dump stores camera ids
  11–15 in "what vent is closed", while the port's movement graph uses
  separate room ids `R3_V11..R3_V15` (31–35). `EnterVent` compared values
  from different id spaces, so no seal ever matched. It now translates the
  movement room back to its camera id; sealed vents bounce Springtrap back
  exactly as in dump g469-478. The camera selector and seal counters remain
  11–15, as in the original.
- **The between-night scenes no longer repeat or skip.** `next day` g1 sets
  `cutscene := night number - 1` before incrementing the night, and `load`
  g2 adds one. The port omitted the assignment; worse, a fade-out left about
  0.9 s on `m_cardT` when the next frame started, so the one-time `load`
  increment never ran. The resulting sequence was 1, 1, 2, 3, 4, 4… instead
  of 1–5. Every screen switch now starts a fresh card clock, the dump's scene
  assignment is restored, and scene 5 reaches the suit finale and `ENDBAD`.
- **The offline strategy seals the vent reachable from Springtrap's current
  room before his next action**, using the dump's room/camera pairs
  9/7/5/10/2 -> CAM 11/12/13/14/15. `beat f3` completes nights 1–5, all five
  retro scenes and the bad ending. The full `beat all` regression also
  passes: F2, F3, F4, SL, SL Resume and FNaF World — 0 failures.

## v2.179 — FNaF World: New Game actually spawns, and the beat test passes

- **New Game left Freddy at (0,0) on the map edge.** The file setup marked
  `m_worldInit = true` before the one-time spawn had run, so the Fazbear
  Hills spawn never happened. It is now initialized correctly: the player
  starts in the hills and can reach encounters.
- **The FNaF World beat test is fixed too**: file setup is driven to
  completion despite the title slide/fade timing, the walk follows a BFS
  path through the dump's own collision grid, movement is reapplied every
  tick, and the PARTY screen is opened on the root's first row instead of
  CHIPS. World -> battle -> tokens -> party swap round-trip now passes.
- FNAF4 remains fully finishable after v2.178 (all six nights + the
  ending). FNAF3's beat strategy is the remaining known failure.

## v2.178 — FNAF4: the real Foxy/Fredbear lanes, and Continue fixed

- **Foxy now walks through the house instead of spawning in the closet.**
  The dump's g112-148: a 5 s AI roll arms the move, a per-second die picks
  center/left/right, halls are entered only unwatched, and the closet only
  from the opposite door. Flashing his own hall sends him back to the
  living-room center. His stage grows only on a successful 5 s roll while
  unwatched (the old port added it every second) and drains once a second
  while watched. The hall art uses the dump's nine-frame anim 18.
- **Fredbear no longer uses Foxy's invented stage-3 flash kill.** The
  dump's own counters are implemented: 3 s watched in the closet makes him
  leave, 2 s watched on the bed makes him leave, the 30 s/20 s move timer
  (4 moves on night 5, 2 on night 6+), the alterable[6] timer whose >=10 s
  bed/closet stay makes a center return fatal, and the 15 s forced turn.
  Bed art 267 and closet art 266 are used where the dump uses them.
- **Continue was routed to the wrong frame.** The dump's title uses Next
  frame = what night for Continue and 6th Night; only New Game enters the
  cutscenes. The old port replayed the saved scene and looped after night
  5. Continue now goes straight to the current night card. All six nights
  and the ending pass the offline beat test.
- **Loose save import now covers every night module** (`freddy`,
  `freddy2`, `freddy3`, `fn4`, `sl`), from the game root and `save\`.
  Previously only FNAF1 imported, so a completed save next to the game
  could not unlock Custom Night elsewhere. Files are validated by section
  and night number and removed after a successful import.
- **The bed animation speed was corrected**: dump speed 90 is 54 fps, not
  90 ticks per frame.
- FNAF1's DXT check: the offline harness rendered every test frame and
  compared all 605 pak textures against the dump PNGs; `verify_pak.py`
  passes.

## v2.177 — FNAF4: the cutscene's actors and the exact dialogue

- **The cutscenes were missing their actors.** The house was already drawn
  from the dump (the generated tile list), but the scene's cast — the kids,
  the doors, the tears, the bullies, Foxy's scare — was not: the port drew
  only the player, a gray placeholder and the talk box. The generated list
  now carries the frame's Active objects with their dump positions and the
  visibility rules of the event groups (the boy and the scare in the
  scenes 1/3, the cry, the bullies carrying the boy at the line 61, the
  kid stuck at the line 67).
- **The dialogue is the dump's text verbatim** — it is generated from the
  frame-12 events (`act #88` = the line, `act #83` = the speaker color)
  together with the dump's "text" counter per line (the actor rules use
  it). The old hand-written script was a reconstruction with a few
  truncated lines; now the generator (`tools/gen_f4cut.py`) emits it.
- **The scene scares work**: walking onto the "fox trigger" (the scene 1)
  or the "fox trigger 2" (the scene 3) plays the short scream, shows the
  scare sprite and the cry, hides the boy and ends the scene — the dump's
  g100/g101/g74.

## v2.176 — FNAF4: the bed view is its own screen (the dump's g212-239)

- **Looking at the bed now shows the bed, not the room.** The dump creates
  a separate full-screen "bed view" object when the walk to the bed ends
  (g212/g213) and it covers the room; the port used to keep the room on
  screen and only drew a bed picture while the flashlight was held. Per
  the dump:
  - without the flashlight the bed is the dark frame **497** (g213/g220);
  - with the flashlight (X) the Freddy art follows the counter
    (g231-239): `<= 10` → the "random" pick (**492**, or 805/806/807 at
    1 % each — the "random" counter is re-rolled every frame while the
    player stands in the centre, g410), `<= 20` → the animation
    **423/398/451/402/419**, `<= 30` → **386/383/388/384/385**, `> 30` →
    **391/393/382/389/390**; the animations run at the dump's speed 90
    (90 ticks per frame).
  - Verified against the dump pixels: the offline render of the bed
    matches image 497 (dark) and 492 (flashlight) pixel-for-pixel.
- **The control hints are now an optional overlay** ("mod"): the PC build
  ships them as a text object (objInfo 149 — "Close doors- Hold SHIFT /
  Use Flashlight- Hold CTRL / Press X to hide tips."), the port draws them
  with the **console** button names and the **D-pad UP** toggles them.
  The dump parks that text object off-screen in every frame, so the
  on-screen position is the port's choice (top-left for now).
- Fixed a broken `else if` chain in the bedroom renderer that made the
  forced-flashlight closet view disappear while the tips were on.
- **The night chain was off by one night** — the dump's night-win frame
  routes on the "Night" counter, i.e. the night **just played** (its g11
  writes the INI "night" = Night+1), and the cutscene's scene is that same
  counter (frame 12 g196). The port used `m_night - 1`, so after night 1 it
  replayed the title-intro cutscene and the **night 1 card** again, and the
  night never advanced. Now: night 1 -> cutscene scene 1 -> the plushtrap
  intro -> the minigame -> the night 2 card; night 5 -> the finale
  cutscene -> the title; **night 6 -> the ending**; night 7 -> the
  **lockbox** (the jump value 7 is the lockbox *storyboard slot* — the
  dumper prints the frame file of the same index and mislabels it);
  night 8+ -> the title.

## v2.175 — FNAF4: the console control layout and the dump index

- **The FNAF4 controls now follow the console layout** (the user's table):
  look left/right = the **left stick**, move to the doors/closet = **A**,
  move back = **B**, the **flashlight = X**, look at the bed = **D-pad
  down**, **hold the door = RT**, **honk Freddy's nose = Y**, and the
  left stick moves in the minigames. Before this the port used A for the
  flashlight, X for the door hold and the D-pad for walking, and the
  stick was unused.
- **Freddy's nose is now a real action**: the dump's group 457 — clicking
  the "honk" object while "viewing bed" is 1 plays
  `PartyFavorraspyPart_AC01__3` on channel 30. On the console that is the
  Y button at the bed.
- **The FNAF4 dump is indexed** in the new `docs/FNAF4_DUMP_REVIEW.md`:
  the 19 frames and their groups (the office "level" 1300x768 with 480
  groups, the 5120x3840 house cutscenes, the extras, the six minigame
  screens), the control mapping with the adaptation note (the dump is the
  PC build with a mouse), a per-frame art sweep and the list of
  deviations.
- The FNAF4 art sweep leaves: the extras' sub-elements (the house map,
  "mad freddy", "insta-foxy"), the office's walk/peek/dark animations and
  the cutscenes' pieces — the visible gaps to close next.

## v2.174 — the dump's operator codes decoded: three FNAF2 rules were misread

- **Operator 4 in the dumps is "-" and operator 6 is "*"** (and the
  suffix after `Random(n)` is **"-1"**, not "+/-1"). Proof from two
  independent places:
  - FNAF3's `AI := night_number - 1` (g503) gives the AI schedule
    0,1,2,3,4 for nights 1-5 — exactly the original's;
  - FNAF2's Freddy timer (g407) is `20 - Random(night)` = **16-20
    seconds**, not the two seconds the port used on night 1.
- **Three FNAF2 rules were therefore wrong and are fixed:**
  - **the Freddy timer**: `20 - Random(night)` instead of
    `20*Random(night)+2` (the old build gave Freddy a **two-second**
    timer on night 1);
  - **the "decide path" coin**: the dump's value is `Random(2)-1+1` = 0 or
    1, so the branch "== 1" (the old Freddy -> the hall, the new Foxy ->
    cam 6) fires half the time and the branch "== 2" (back to cam 7 / cam
    01) is **dead** — on a zero the character now stays put instead of
    going back;
  - **the Puppet's roll** (g359) and **the golden Freddy's decoy** (g201)
    use `Random(20)-1`, so both compare -1..18 against the AI.
- **FNAF3's power thresholds were checked and left alone**: with the
  corrected operators g345/g355 read `1000 - Random(AI*100)` and
  `2000 - Random(AI*200)`; the Random is re-rolled every frame, so the
  blackout lands as soon as the counter passes the lowest draw — which is
  exactly the port's fixed threshold. The earlier "the threshold is
  inverted" note in the FNAF3 review was wrong and is corrected there.
- **FNAF3's night-1 meters were fixed** (g624): the dump runs that group
  only on night 1 and, with the "-1" suffix, sets the audio/camera meters
  to -2..-5 and the ventilation to -1..-4; on the later nights the meters
  start at 0 and only the per-AI timers (g330-g334) pull them down. The
  port applied the night-1 roll to every night.
- The FNAF3 **art sweep** (every frame's layout against the renderer)
  is now in the review: the extras sub-menus, the office's WASD hints and
  the small-screen button are the largest remaining visual gaps. (The
  minigame rooms' walls were a false positive of the first sweep — they
  are drawn from the dump instance list in `include/FNaF3Arcade.h`.)

## v2.173 — FNAF2: the missing art found by a per-frame sweep

- **A mechanical sweep** of every frame's layout against the renderer
  (which images the port never draws) found the remaining visible art:
  - **the party's fireworks in FOXY'S PARTY** (frame 25): the nine
    "create firework" markers (img 648, 32x32) at their world corners and
    the 192x192 "pop" animation (objInfo 446: frames 797, 789, 798, 796,
    786, 788, 795, 793 at speed 10 = 6 fps) that every marker spawns each
    500 ms while the party phase runs (g50/g51) — the port had the pop
    sound but none of the art;
  - **the top bar of frame 25** (objInfo 437, img 783 568x88) at the
    dump's corner (236,10);
  - **the six confetti makers** (objInfo 231, img 501 32x32) along the top
    of the "next day" screen;
  - **the hub's way-out arrows** (objInfo 343-346: "move up"/"move down"
    653 94x62, "move right"/"move left" 654 58x102) — the dump hides an
    arrow when that direction is blocked (g49-g52), so they show the free
    exits of the room.
- Everything else the sweep listed turned out to be **off-screen
  placeholders** (the office character sprites at y = 776-844 in the
  768-px frame, the title's "tiny man", the customize's Backdrop 22, the
  minigames' "Active 4/6" and the car's parked copies) — nothing to draw.

## v2.172 — FNAF2: the 8-bit hub had its rooms swapped (the sign never appeared)

- **Every room check in the 8-bit hub had "horizontal" and "vertical"
  exchanged**, so the dressing was applied to the wrong cells of the
  5x5 grid. Fixed against the dump's own groups:
  - **the "he was here" sign** is shown in the room vertical 4 /
    horizontal 4 (g66) — the port put it in (h4,v2), where the dump shows
    **blood 1** (g28), so the sign never appeared at all;
  - **the Puppet chasers**: "phantom right" in (v2,h2) / (v2,h3) /
    (v3,h4) (g96-g98), "phantom down" in (v2,h4) (g99) and "phantomup" in
    (v3,h2) with `pupp >= 1` / (v4,h2) with `pupp >= 2` (g101/g102) — the
    port had all of them swapped and ignored the counter;
  - **"you cant"**: (v4,h1), (v1,h4), (v4,h4) and the mirrored pair
    (v3,h5) / (v2,h3) (g85-g89) — also swapped;
  - **the blood**: the dump's g24 (v3,h3) and g26 (v3,h5) show **blood
    4**, the port showed blood 3.
- The dump's **global counter "pupp"** (handle 363) is now modelled: the
  spawn groups g82-g84 set it to 1 (you play the Puppet, in the room
  h1/v3) or 2 (the ordinary spawns), and it gates the "phantomup" room.

## v2.171 — FNAF3: the buttons follow the screens' sides

- **The FNAF3 controls were remapped by screen side** (the user's call):
  **LB = the maintenance panel (the LEFT screen), RB = the camera
  monitor (the RIGHT screen)** — the port draws the panel at x=160 and
  the feed/map at x=586, and the dump agrees that the office has TWO
  displays: `monitor` / `camera screen` (objInfo 67 / 105) and the second
  `screen2` (objInfo 75, img 734) with its own `screen2 flip up` /
  `screen 2 flip down` animations and the `screen two flipper` button
  (alterable[0]: 0 closed, 1/2 opening, 3 open, 4 closing).
- The map's **room/vent page toggle moved to Y** (it was RB), so no button
  does two things. **LT/RT stay free** in FNAF3.
- **FNAF2 is unchanged and needs no change here**: LB = the flashlight,
  RB = the mask, LT/RT = the vent lights. The dump's own images settle
  the "which cameras pan" question: **CAM 1-6 are 1024x768 (fixed in X),
  CAM 7-12 are 1600x768 (wide)**, and the office's pan range is 576 px —
  exactly 1600 − 1024 — so a wide feed rides the office panorama (the
  monitor is part of it) while the narrow ones do not move. The port
  already draws only the >1024 px feeds through `DrawWorld`.
- The office panorama stays **on the analog stick** in every game (the
  user's call); the FNAF3 office scroll is not made automatic.

## v2.170 — FNAF3: the dump is being unwound frame by frame

- **The FNAF3 dump is now under the same review as FNAF2.** The index
  lives in `docs/FNAF3_DUMP_REVIEW.md`: the 26 frames, the transition map,
  the encoding of the actions and expressions, the office's sound channels
  and the list of deviations. The frame/layer map itself was already in
  `docs/FNAF3_LAYERS.md`.
- **Two FNAF3 sounds that the dump plays and the port did not** are in:
  - **the footstep over the camera feed** (g151 + g763-769): on every
    camera switch after night 1 the dump rolls the "walk sound" counter
    := `Random(7)+1` and plays **walk1..walk7** on channel 20 — the
    famous step you hear while you are on the monitors;
  - **the camera static** (g29/g30/g31/g32): the feed carries a
    `static_sound` loop on channel 3 and the `stop` sample when the
    monitor goes back down.
- **The office sound map is now documented channel by channel** — the room
  tone (ch1), the table fan (ch2), the camera static (ch3), the phantom
  proximity (ch10, `danger2b`), the breathing that follows the office pan
  (ch15), the night-end voice (ch18) and the footsteps (ch20). 19 of the
  pack's 70 samples were never played by the port; the list is in the
  review, with the groups each one belongs to.
- **A secret from the dump is now in the port: an arcade game played from
  the extras leads into the Marion mini-game.** The dump's global counter
  "extras game?" is set to 1 when the extras frame starts (frame 25 g46)
  and cleared at the title (g78); every arcade frame jumps to frame 24
  "Marion" when the win counter (`Active.alterable[2] >= 200`) fires while
  that counter is 1 (g25/g26 in BB, g26/g27 in Mangle and Toy Chica,
  g24/g25 in GFreddy, g20/g21 in RWQFSFASXC). The port used to go back to
  the extras menu.

- **A documented deviation:** in the dump the FNAF3 room tone and the table
  fan start at volume 0 and nothing raises them, while the port keeps an
  audible fan — flagged in the review instead of silently changing the
  feel of the office.

## v2.169 — FNAF2: the whole dump reviewed, the missing counters and the hub's real furniture

- **The FNAF2 dump has been read end to end** (27 frames, 1301 groups, 804
  textures, 66 sounds, 452 objects). The verdict for every item is now in
  `docs/FNAF2_DUMP_REVIEW.md` — what the port does by the dump, what it
  approximates and why.
- **The dump's expression encoding is decoded** (`act #31` = assign,
  `#32` = add, `#33` = **subtract**; `System(type=-1,num=1),N` = `Random(N)`;
  the operators 2/6 = `+`, 4/8 = `*`). Several port rules were inverted
  because of it:
  - **the old Foxy's charge** at cam 8 with the hall light on is now
    **-1 every 500 ms** (g686) instead of an instant reset to zero;
  - **"decide path"** is now a coin rolled **once a second** (g589) and the
    old Freddy (g241/g242) and the new Foxy (g261/g262) branch on it — the
    port used to roll a fresh coin on every movement step;
  - **the music box's wind lock** (g492/g502) blocks the drain while you
    wind it, and on the **first night** the box is **refilled to 2000** in
    the hours 12 and 1 (g606/g607) instead of only freezing;
  - **the old Foxy's charge is zeroed every second** on the first night
    (and on the second night at 12/1 AM) — g694-696 — so he can never
    reach the box there.
- **The missing counters are in:**
  - **"last viewed"** (g155) — the monitor comes back up on the camera you
    were watching (g149/g150/g151: cam 9, cam 7 on night 7);
  - **"office occupied"** clears itself after 490 ms (g557) — it is not a
    sticky flag, and the old build blocked the office for good;
  - **"maxed mask"** (g710/g712) latches when the toxic meter reaches 20.
- **"Drop everything" (g148/g163/g439/g480/g562-565):** every 10 s a
  character standing in the office while you watch the cameras makes the
  game **force the monitor down and the mask up**, and the dump's third
  on-screen button ("drop button", g477/g478) does the same on demand — in
  the port it is the **B button** (the port has no cursor).
- **The monitor button's guards (g147):** it no longer opens while you are
  in danger or being attacked.
- **Shadow Bonnie (g627-631) finally happens:** every time the monitor goes
  down there is a 1-in-1 000 000 chance that he appears in the office; he
  lives 4 s, the flashlight drives him away, otherwise the application
  ends. The port had the state and the art but never rolled it.
- **The missing sounds (g470-473, g539-555, g576-583, g720-735):**
  footsteps (`walk1-5`), the metal steps of the new Foxy
  (`metalwalk1-3`), the balloon boy's echoes (`echo1/3b/4b`), the radio
  static that follows the new Foxy (`elec garble`, channel 16) and the
  `With_S2` breathing that starts when somebody is close by.
- **The dump's character names are generic, and the mapping is proven by
  the dump itself** (g622, the custom-night setup): "new freddy/bonnie/
  chica" are the TOYS (their AI counters are literally "toy freddy AI" …
  ) and **"new foxy" is MANGLE** — g622 copies the counter "mangle AI"
  (object 189) into "new Foxy AI". Funtime Foxy is not in this build at
  all ("funtime" occurs nowhere in the dump, and FNAF2's custom night has
  no slider for him either). The port has always called that character
  the Mangle; the new `docs/FNAF2_DUMP_REVIEW.md` now spells the mapping
  out.
- **The 8-bit hub is redrawn at the dump's own size and place** (frame 19):
  the party tables 355×220, the stage 626×386, the trash 800×560, the
  checker 1024×768, the blood 395×160, the dead 161×145 / 160×185 /
  185×190, the gift 426×253, "he was here" 273×155, the player 200×200 —
  all planted by their **top-left corner** (the dump's stored position is
  the hot spot). The old build drew the same art 3-16 times too small and
  on the hot spot.
- **The minigame frames:** frame 24's room image is an **opaque backdrop
  behind** the actors (it is frame 25's "Active 5" that dims them at 39 %),
  and the car is drawn by its top-left corner.
- The 8-bit step is the dump's **20 px per 200 ms** and "he was here"
  swings ±10 px around its dump position.

## v2.168 — FNAF2: the box rules were missing (the office could not kill you)

- **A real hole in the FNAF2 death rules.** The dump's box groups
  (g421-434, g423-426, g592-595) were never fully modelled, and a stray
  early return in `TickDanger` meant the box race **never ran at all**:
  an animatronic that reached the box could not kill you — the classic
  FNAF2 office death was simply missing from the port.
- **The dump's own box rules now work:**
  - **g421-434** — a character at the box + the monitor LOWERING ("flip
    down") or the mask RISING ("mask up") -> "being attacked by": you
    die. Lowering the monitor with somebody waiting at the box is now
    lethal, exactly as in the original.
  - **g423-426** — at the box + the mask fully on + a one-second timer +
    `Random(2) == 1` -> a **50% kill per second**.
  - **g592-595** — the same + `Random(10) == 1` -> a **10% escape** home
    (old Freddy/Bonnie to cam 7, old Chica to cam 4, new Freddy to cam 9).
  - Both rolls need the mask ON: without it nobody dies at the box —
    the danger is the flip/mask animation instead. The port used to roll
    a 50% kill per second even without the mask (invented) and never
    rolled anything at all (the early return).
- The port also shared one counter for two different dump counters
  ("being attacked by" and the danger's identity), so the box groups'
  "being attacked by == 0" test could never pass; the two are separate
  again now.
- **The old Foxy now waits at the box like the dump says** (g255 puts
  him there, g436-438 fire the jumpscare on the next 10 s timer tick):
  he stands in the office for ten seconds before the scare instead of
  jumping straight to it.
- The FNAF2 beat test still finishes all six nights with the rules in
  place (it no longer lowers the monitor while somebody waits at the
  box).
- Files: `src/FNaF2Game.cpp`, `docs/FNAF2_MECHANICS.md`, `src/main.cpp`
  (banners v2.168).

## v2.167 — every game gets its own module file

- **`src/AppModules.cpp` is no longer the home of every game.** The
  per-game AppModule adapters moved into their own files, the same shape
  FNaFWorldModule / FuryRageModule / FIS2Module already had:
  - `src/FNaF2Module.cpp` + `include/FNaF2Module.h`
  - `src/FNaF3Module.cpp` + `include/FNaF3Module.h`
  - `src/FNaF4Module.cpp` + `include/FNaF4Module.h`
  - `src/SLModule.cpp` + `include/SLModule.h`

  `include/AppModules.h` now declares only the FNAF1 stage-1 adapter
  and pulls in the four new headers; `src/AppModules.cpp` keeps the
  FNAF1 adapter (the game itself still runs from main.cpp at stage 1).
- **The game logic that lived in the module moved into the game:**
  FNAF2's office pan (the dump's scroll position over the 1600-px
  panorama) and the night phone call ("call 1b".."call 6b", the dump's
  groups 596-601) are now in `FNaF2Game` — the call goes through the
  game's channel hook, so it plays on the dump's channel 21.
- **Files to add to the .vcxproj by hand** (the project file is
  user-managed): `src\FNaF2Module.cpp`, `src\FNaF3Module.cpp`,
  `src\FNaF4Module.cpp`, `src\SLModule.cpp` as ClCompile, and (for the
  IDE only) `include\FNaF2Module.h`, `include\FNaF3Module.h`,
  `include\FNaF4Module.h`, `include\SLModule.h` as ClInclude. Without
  the four .cpp files the Xbox build fails to link the modules.
- Files: `src/AppModules.cpp`, `src/FNaF2Module.cpp`, `src/FNaF3Module.cpp`,
  `src/FNaF4Module.cpp`, `src/SLModule.cpp`, `include/AppModules.h`,
  `include/FNaF2Module.h`, `include/FNaF3Module.h`, `include/FNaF4Module.h`,
  `include/SLModule.h`, `src/FNaF2Game.cpp`, `include/FNaF2Game.h`,
  `docs/ARCHITECTURE.md`, `src/main.cpp` (banners v2.167).
- (The local offline beat test also learned to step FRAME BY FRAME for
  FNAF3/FNAF4 — their logic is frame-based, so the old 70 s ticks
  advanced one frame and the tests hung on night 1. They now play the
  retro-scenes walk (FNAF3) and leave the house scenes (FNAF4) and
  report where they stop instead of hanging. They still FAIL: an idle
  player does not survive FNAF3/FNAF4's nights — surviving those needs
  a real player AI (the phantoms, the doors, the minigames). The test
  lives in the git-ignored `tools/offline` folder.)

## v2.166 — FNAF2: the death restarts the night, the mask hides the HUD

- **The death now restarts the night IN PLACE, like the dump.** The
  office's groups 451-458 all end with
  `DO Game act #2 (Jump to frame) -> frame 3 "Frame 1"` — the scare is
  followed by the OFFICE FRAME RELOADING (12 AM again, the same night,
  the positions and the battery re-initialised). The port used to leave
  the office for the "gameover" face screen and the title; in the dump
  frame 6 is only reachable from the night card's fallback edge (frame
  2's group 11), and that is the door to the 8-bit chain. The card's
  rare1 round-trip (frame 18 -> frame 2) now falls into the face screen
  exactly like the dump, so the 8-bit hub stays reachable.
- **The HUD disappears while the Freddy mask is up.** Group 196 hides
  the night counter, the "night text", the "time of the night" counter
  and the "AM" art while `mask.alterable[0] != 0`; group 185 hides the
  battery counter and the battery gauge; groups 167/184 hide the two
  flip buttons. The mask art only covers the lower two thirds of the
  screen, so the clock and the battery stayed readable through the mask.
- **The low battery is what the dump says it is.** Group 171 sets a
  200 ms timer on the "battery life" counter while the charge is in
  1..500 — and NO group listens to that timer anywhere in the dump's
  events (the ctfak runtime does not implement counter timers either),
  so in the original it has no visible effect. The real low-charge
  rules are the HUD ones, and those are now implemented.
- **The FNAF2 beat test plays the game instead of idling in it** — it
  holds the mask when somebody enters the office and winds the music
  box on cam 11 (frame by frame; the old test stepped 70 s at a time
  and skipped the whole danger window, so it died every time). It now
  finishes all six nights and reaches the paycheck and the pink slip:
  `beat f2` reports "F2 FINISHABLE".
- Frame 26 "demo end" is dead in the retail build (its only route is
  gated on the "DEMO?" counter, which no group ever writes), so the
  port does not carry it.
- Files: `src/FNaF2Game.cpp`, `src/FNaF2Render.cpp`, `include/FNaF2Game.h`,
  `docs/FNAF2_MECHANICS.md`, `src/main.cpp` (banners v2.166) — all
  existing, nothing for the .vcxproj. (The local offline beat test got
  the night-playing loop — it lives in the git-ignored `tools/offline`
  folder.)

## v2.165 — the FNAF2 layer audit, part two: every other frame

- **The same layer pass over the remaining 26 frames of FNAF2.** The
  rule that settles a position is the dump's `FrameLayout` **left/top**
  column (the stored position MINUS the object's hotspot) — and the
  dump's own `FrameReplay` PNGs confirm it: a template match of every
  instance against its replay lands on the left/top, not on the stored
  hotspot. Seven screens were drawn wrong:
  - **the "next day" screen was up to 89 px off** — the 6 AM roll cell
    belongs at (387,320) and the AM plate at (506,321); the port used
    the stored hotspots (415,363)/(595,363).
  - **the legal splash banner** (574) is drawn at (285,285); the port
    drew it 17 px left / 7 px up at the hotspot.
  - the "IT'S ME" strip (628) at (24,17) and the small error strip (630)
    at (33,19) — the port used the hotspots.
  - the title's "press and hold delete" line (631) at (335,736).
  - the **customize screen's top name plates** at their left/top (the
    bottom row's hotspot values are junk in the dump — hotX ~ -519 — so
    there the stored position is the right one).
  - the **loading bars** of frames 20/21/22 at the dump's own size and
    spot: "bar" (678/661, 1076x72) at (-17,52) and "bar 2" (680/672,
    1076x176) at (-17,124) — the port drew them 40 px tall, 300/420 px
    down. Frame 22 (the rare post-night app-end) has its OWN bars plus
    the little "Active" (679) at (20,722); the port reused frame 20's.
  - the **dream cutscene's guests** are drawn at full size: the yellow
    bear (624, 724x768) at (1156,0) and the Puppet (626, 510x718) at
    (1915,50); the port drew them as 220x300 / 260x420 thumbnails, and
    squeezed the slumped pair (full 1024x768 canvases) into 400x460
    boxes.
- **The 8-bit hub's border is eight pieces, not four stretched strips**:
  "Backdrop 2" (639, 310x88) twice per horizontal edge and "Backdrop 3"
  (640, 102x134) twice per vertical edge.
- **Frame 7 "wait" now exists** — it is the app's FIRST frame (a 40x40
  icon at (958,703)) and it jumps to the disclaimer after 100 ms; the
  port opened straight on the disclaimer.
- The findings are written up in `docs/FNAF2_LAYERS.md` (the layer
  audit, part two).
- Still open (labeled in the code): the 8-bit hub's furniture is still
  drawn at about a third of the dump's size — the per-room prop
  positions are the dump's per-room "create" events and are not
  modelled yet.
- Files: `src/FNaF2Render.cpp`, `src/FNaF2Game.cpp`, `include/FNaF2Game.h`,
  `include/FNaF2Render.h`, `src/AppModules.cpp`,
  `docs/FNAF2_LAYERS.md`, `src/main.cpp` (banners v2.165) — all existing,
  nothing for the .vcxproj. (The local offline beat test got one more
  boot step — it lives in the git-ignored `tools/offline` folder.)

## v2.164 — the FNAF2 layer audit: the danger faces, the Shadow Bonnie

- **A pass over every layer of the FNAF2 office frame** (six layers, 184
  instances) against the port's draw calls — what is on screen is decided
  by the object's **VisibleAtStart** flag plus the events, and the audit
  settled three things:
  - the **purple blocks are not on screen**: the scroll arrows, the
    white/red/drop buttons, the "button reset", the "honk", the "JJ"
    and the "mute call" all carry VisibleAtStart = FALSE (they are the
    author's click zones — the ctfak's own replay draws them anyway,
    which is why its replay is a purple screen). The port correctly
    leaves them out.
  - the office's **danger faces were in the wrong corner and four times
    too big**: the dump's "danger 1" sits at (918,632) with 57x49 art
    (the angry pair at a gauge <= 200); the port drew it at (40,120)
    stretched to 220x220. The monitor's twin "danger 2" at (884,449) is
    now drawn on any camera while the Puppet is loose in cam 11 (the
    dump's groups 511/512), with the dump's animation.
  - the **Shadow Bonnie** (the dump's "RWQFSFASXC", img 518) — the
    1-in-a-million crash sprite — was in the port's state but never
    drawn; it is now.
- The dump's "press CTRL" hint stays undrawn on purpose (the console
  build has no Ctrl — the flashlight is LB); it is labeled as a
  deviation now.
- The findings are written up in `docs/FNAF2_LAYERS.md` (the layer
  audit section).
- Files: `src/FNaF2Render.cpp`, `docs/FNAF2_LAYERS.md`, `src/main.cpp`
  (banners v2.164) — all existing, nothing for the .vcxproj.

## v2.163 — the F2 desk stays, the F1 camera flash gets a setting

- **The FNAF2 desk no longer disappears.** The office view is LAYERED in
  the dump: the room picture is one object ("Active 16" — its animation 0
  is the dark office, the event-driven cells are the lit states), while
  the plushies, the fan and the wall sconces are SEPARATE objects on
  layers 1/0. The port drew them only in the dark office, so the whole
  desk vanished the moment a light came on. They are drawn in every
  office state now.
- **A fresh FNAF2 save has its desk dressed.** The dump only writes the
  INI keys c1..c10 as 0 when the save is erased with Delete (frame 1,
  group 49); a new INI keeps them on — the user checked the original:
  the desk does not lose its plushies. The port's fresh-install default
  is now "on" (`Progress::FreshF2`), while the wipe still clears them.
- **The FNAF2 hall lights work now** — the dump's left/right light rows
  (the scene values 37/38 and the rest) are part of the generated scene
  table, so the hall light shows its own picture instead of nothing.
- **The FNAF2 scene cells are drawn at their natural size.** In the CTF
  runtime an Active takes the size of its current animation frame, and
  the dump's cells are not all the panorama: 50 of them are 1600x768 and
  29 are 1024x768 (the viewport). The port stretched every cell to
  1600 px, so the hall light smeared its picture across the office.
- **The FNAF1 camera-switch flash is a separate setting.** The original
  draws the 9-frame white burst at full brightness (the dump's flash
  object is opaque) — harsh on a TV. It is softer by default (50%) and
  can be changed in two places: the DEV menu (Start+B) → "Camera switch
  flash [ NN% ]" (← / →, steps of 10) and `dev.ini` next to the XEX:
  `camflash=40` (0..100 percent, read at boot). 100 restores the
  original's look; the flash's frames and timing stay the dump's.
- Files: `src/FNaF2Render.cpp`, `src/FNaF2Game.cpp`, `src/Progress.cpp` +
  `include/Progress.h`, `src/AppModules.cpp`, `src/GameRender.cpp` +
  `include/GameRender.h`, `include/DevIni.h`, `src/main.cpp` (banners
  v2.163), `README.md` + `README.ru.md` — all existing, nothing for the
  .vcxproj.

## v2.162 — the FNAF2 audit: the camera feeds, the flashlight, the hall lights

- **The camera feeds are the dump's own rows now.** The feed picture (and
  the office's hall views) is chosen by 91 event groups in the dump's
  frame 3 — the groups that set the "Active 16" object's animation. The
  port carried a hand-written transcription of them and it had drifted:
  the "the character is NOT in the zone" branches were missing in cams
  1/2/3/4/8, a few values were swapped (cam 1: 28 and 51), and the rows
  for a character standing in the office (61/69/74) and for the two vent
  lights (37/38/47/53/61/69/74/82/83) were missing entirely. A
  random-state comparison put the two tables apart in **26% of all
  states** — a quarter of the camera feeds were the wrong picture. The
  rows are now generated from the dump (`tools/offline/gen_f2scene.py` →
  `include/FNaF2Scene.h`, 91 rows) and evaluated in order — the LAST
  matching row wins, the CTF event system's rule. The generated table
  was checked against the dump over 50,000 random states: no differences.
- **The flashlight works on the cameras now.** The dump's groups 35-43
  light it in the office (g35) AND on the camera feeds (g36 for viewing
  > 0 except 10, g37 for viewing == 10) — the lit feeds are a different
  picture, so the light is usable with the monitor up. The port blocked
  it, so the "lit?" camera variants could never appear. The mask only
  blocks the light in the office (g35 checks mask.alterable[0] == 0).
- **The golden Freddy needs the OFFICE light.** The dump's g354 sets
  the "viewing hall light" counter only while viewing == 0 (g353 clears
  it every second) and g613 reads it — so the attack fires when the
  flashlight is on in the office, not on the cameras.
- **The "denied" click is the dump's:** the flashlight key is *pressed*
  while BB is at the desk (g38) — not "held while anything blocks it".
- **The vent (hall) lights follow the dump:** they work only with the
  monitor DOWN (viewing == 0), the mask open and BB not at the desk
  (g187/g190), and their lit hall views are now part of the scene table
  (the left/right light groups g173-g183).
- **The office light is the dump's "viewing hall light".** That counter
  (g354) is set only while the light is on AND the monitor is down — it
  is what freezes the hall entries and what the old Foxy reacts to
  (g590/g668); the port used the raw "lit?" flag, so with the
  flashlight now working on the cameras the hall would have frozen
  while you watched a feed. The old Foxy also retreats exactly like the
  dump (the light must be off), and the "hall movement" counter
  (g697-g700, 300 frames of blurred hall view after a character crosses
  the hall) is modelled.
- **The office shows the flashlight's battery** — the dump's layer-4
  gauge (img 690 at (51,23)) and the "battery life" counter (@(39,37)),
  both destroyed by the dump when the battery runs out (g172) — and the
  camera view shows the dump's **REC** indicator (img 676 at (49,96),
  shown while the monitor is up, g719).
- **The dream's purple pan columns are drawn** (the dump's layer-0
  objects 589/607/620/621 — the foreground gradient at both ends of the
  2500 px strip) and the dream starts at the dump's scroll position:
  the "follow screen" marker (1100,390) puts the viewport's top-left at
  (588,6) — the old 738 was a guess.
- **Known gaps (labeled in the code):** the low-battery behaviour
  (g171's counter timer) is not modelled; the F2 beat test still fails
  (it idles in the office, and FNAF2 kills an idle player — that has
  been true since v2.149); the camera selection stays the console's
  D-pad (the dump's mouse clicks on the map buttons).
- Files: `tools/offline/gen_f2scene.py` + **new generated
  `include/FNaF2Scene.h`** (add it to the .vcxproj by hand — ClInclude),
  `src/FNaF2Game.cpp` + `include/FNaF2Game.h`, `src/FNaF2Render.cpp`,
  `docs/FNAF2_MECHANICS.md`, `src/main.cpp` (banners v2.162) — the .vcxproj
  is the user's.

## v2.161 — the SL wave-2 screens: the camera, the fades and the alpha

- **Three Sister Location screens were black and now show their art.**
  The dump's frames 17 ("intro"), 26 ("8-bit Baby Game") and 35 ("Final
  Cutscene") are bigger than the 1280x720 window, and the CTF runtime
  scrolls them — the port drew them 1:1 with no camera, so their art sat
  outside the window. The dump's **"set scroll position"** action (Game
  act #7) puts the viewport's top-left at the marker object's position
  **minus half the viewport** — the same convention FNAF3's "watch
  screen", FNAF4's "follow" and SL's own "screen follow" markers use
  (they all sit at the viewport's centre). The port now has that camera:
  the intro card looks at (0,2151) of its 1280x3000 strip, the 8-bit
  game at the board's left end (0,0) and the final cutscene at (54,274)
  — where the focus marker creeps right and up after 15 s (the dump's
  groups 1/3/12, with the "Active 3"/"Active 4"/"Active 8" parallax).
- **The black overlays are drawn with the dump's own alpha.** The CTF
  object's `blend` byte is its alpha (0 = transparent, 255 = opaque) and
  the "set ink coefficient" action replaces it — the dump drives the
  fades from the object's alterable. The port drew every instance
  opaque, so the covers ("black 2", "fade in", "fade out", the 8-bit
  game's flash) hid whole screens. The generator now takes the black
  covers' alpha from the dump's ink events, and the game drives the
  ramps: the intro card's cover clears at 3 s (the "intro" voice), the
  8-bit game's flash dies after 51 frames, the final cutscene fades to
  black while the pan runs. The covers are "scrolling independent"
  objects — they stay on the screen, the camera does not move them.
- **The wave-2 animations run from the frame's start** (the CTF runtime
  restarts every object's animation with the frame) — the screens use
  their own frame clock now, not the game's global time. That also
  un-blackened the custom night menu (0.99% → 32.4% lit pixels) and the
  custom 8-bit cutscene (7.5% → 74.0%).
- **The beat test presses A during the prologue.** The dump's frame 16
  stage machine waits for an input on its minigame stages, and the test
  never pressed anything there, so the SL playthrough stopped in the
  prologue (the test was stale since v2.158). The SL playthrough and the
  resume test pass again.
- **Known gaps (labeled in the code):** the intro card's marker has a
  CTF "Ball" movement (speed 6 / randomizer 20 / angles 2) whose exact
  path the runtime computes — the port keeps the marker at its
  frame-start position; the "fade in"/"fade out" ramps of the frames
  16/27/31/34 are not modelled (their covers stay clear); the custom
  night win screen (the fireworks and the "FAKE ENDING" text) and the
  8-bit Baby Game's own play are still not implemented.
- Files: `tools/offline/gen_slwave.py` + `include/SLWave.h`
  (regenerated), `src/SLGame.cpp` + `include/SLGame.h`, `src/SLRender.cpp`,
  `tools/offline/main_offline.cpp`, `tools/offline/beat_test.cpp`,
  `docs/SL_LAYERS.md`, `src/main.cpp` (banners v2.161) — all existing,
  nothing for the .vcxproj.

## v2.160 — the FNAF4 extras' names, the Wasco Sans face, the F4 text placement

- **FNAF4's extras animatronic names are drawn now** — they were the
  last visible text the port left out. The dump's frame 10 puts the
  "animatronic" Active at (443,28) with an animation per left/right pick
  and the "String 2" Text object (font 5 = **Wasco Sans**) right-aligned
  at x=586, y=34; the names are the dump's own strings ("Nightmare
  Freddy", "Nightmare Bonnie", "Nightmare Chica", "Nightmare Foxy",
  "Nightmare Fredbear", "Plushtrap", and the seventh one — "Nightmare" —
  only after the night 7 is beaten).
- **The atlas carries a "Wasco Sans" face now** (18 faces) — the real
  one: the family `wscsn*.TTF` is in `fonts/Windows/` and the bank's
  entry asks for the **bold** face (`wscsnbd.TTF`, weight=700), which
  is what the bake takes.
- **The font bank's index and its LOGFONT handle were mixed up in the
  docs** (`docs/FNAF234_TEXT.md`): a `Text` object asks for the bank by
  INDEX, while the font dump prints both (`[i] handle=N "face"`). The
  per-object face list was therefore off by the handle mapping — the
  extras' names (index 5) really do ask for **Wasco Sans**, and the
  yellow "talk box" (index 10) really does ask for **LCD Solid**. The
  bank's own table was right; the exe's dump was re-run to settle it.
- **The font bake prefers your Windows originals everywhere.** Every face
  in `tools/bake_font_atlas.sh` now resolves through a `pick` helper:
  the Windows original from `fonts/Windows/` when it is there, the free
  substitute from `fonts/Fonts/` otherwise — so the atlas bakes on any
  machine and uses the real Windows faces wherever the system has them.
- **FNAF4's live text is placed with the art.** The F4's native frame is
  1024x768 and the port draws it uniformly scaled with the 4:3 pillarbox;
  the text sat at the dump's native coordinates, i.e. ~160 px too far
  left (the cutscene's talk box, the ending's typewriter and the new
  extras' names).
- **The extras' names use the dump's own colour** — (139,0,0), a dark
  red (the CTF paragraph colour), not white.
- **The Xbox build: the empty arrays in `SLWave.h` are gone.** Three
  frames have no animated objects, so the generator wrote
  `static const SLWaveAnim ...[] = { };` — MSVC rejects a zero-sized
  array (C2466) where GCC accepts it, and the build stopped there. The
  tables now carry one dummy row each (the count stays 0, so nothing is
  ever drawn from them).

## v2.159 — the missing save slots, the save keys and the prologue

- **FNAF World's three file slots are three real saves now.** The dump's
  frame 3 opens a **per-slot INI section** when a slot is clicked, so each
  slot carries its own world; the port had a single backing save (slots
  2/3 read as empty). The save blob grew to three slots (the old one is
  slot 0 and migrates), the file setup shows each slot's own summary
  ("Freddy : Level N") and loads/wipes the picked slot.
- **FNAF3 keeps the dump's own `beatgame` key.** The port derived the
  6th-night unlock from the saved level; the dump stores it separately
  (it is what unlocks the title row), so it is a real key now (the old
  saves without it keep the derived value).
- **The Sister Location prologue is a staged sequence now.** The dump's
  frame 16 "Night 4" is a 16-stage script: the stage counter, the voice
  of every stage and the rule that advances it (the voice finished, a
  timer, an input). The stages and their rules are generated from the
  dump into `include/SLCut.h` (`tools/offline/gen_slcut.py`) and the
  port plays them (the voices are in the pak). The dump's winding
  minigame (its last three stages) waits for an input in the port —
  the minigame itself is not implemented.
- **The "4 continue" flag is implemented** (the game over sets it on the
  night 4, the prologue resumes at stage 11 — the dump's frame 16 group
  97). Note: in the retail build the flag is **unreachable** — frame 16
  is only entered from the Warning frame on the first launch, and the
  night-4 death routes to the intro card (frame 17), so the counter is
  set but never read. The port implements the dump's rule anyway.

## v2.158 — the saves and the resumes: what the original does

- **Every resume path in the port was audited against the dumps** and
  written up in `docs/RESUME.md` (the INI keys per game, what the
  continue restores, what the death resumes).
- **Sister Location now resumes exactly where the save says.**
  The title reads the INI `sl` (`current`, `beat1`, `keycard`, `beat3`,
  `104`), **clamps the night to 1..5** and rewrites the file with the
  clamped value (the dump's frame 1 groups 61/62) — the port kept a 6
  in the save.
- **A new game no longer wipes the unlocks.** The dump's frame 1 groups
  46/50 write only `current` := 1; the port also cleared the keycard,
  the night-4 intro and the star. Only the Warning frame's Delete cheat
  wipes them (as in the original).
- **The death → resume now follows the dump's frame-15 table:** a
  night-2 death **before** the Ballora Gallery ends the night (the win
  screen — the "night 2 checkpoint" counter, set in frame 8), a death
  after it resumes the night with the Script Event 81, the other nights
  with 111 / 512, and the **night-4 death resumes at the intro card**
  (the Script Event 57) instead of the elevator.
- **The 8-bit death glitch is no longer shown on every death.** The
  dump's frame 14 is the **8-bit Baby Game's** death screen (frame 26
  routes there); the rooms die into frame 15 "game over" and resume from
  there. The port used to play the frame-14 art between the game over
  and the resume.
- The resume is covered by a new headless check (`beat slresume`): the
  continue from a saved night 3, the night-2 checkpoint, the night-2
  resume and the night-4 route.

## v2.157 — the SL controls: the console scheme, the virtual cursor

- **The SL now has the official console controls.** The left stick walks
  (up = forward, down = back, left/right = sway), **LB + the stick up**
  is the scurry (the dump's Shift), the **right stick drives a virtual
  cursor**, **A** is the single "interact" button (the dump's Fusion
  `Player` control 16 — the "aim at the button, then A" scheme), **B**
  goes back and the D-pad serves the menus. Before this the A button
  meant three different things at once (the menu confirm, the walk hold
  and the task fill) and the pan rode the left stick while the walk used
  the D-pad's edges — neither matches the retail build.
- **The virtual cursor is the dump's own click model.** The PC build
  moves an invisible 2x2 px Active with the mouse and hit-tests it
  against the clickable objects (the Active collision condition); the
  console build moves the same proxy with the right stick. The port
  keeps the pointer in the screen space, converts it into the room's own
  space and tests the very rectangles the mouse was tested against —
  generated from the dump into `include/SLHot.h`
  (`tools/offline/gen_slhot.py`, the hotspot boxes, because Fusion's
  default Active collision is the SPOT).
- The cursor is now **contextual**: the hub's vents / lights / shock
  buttons, the elevator's buttons, the Baby's Room's exits, the Parts
  and Service's face buttons, the custom menu's icons and Diff arrows
  and the custom night's doors all answer the cursor + A. The cursor art
  is the dump's `img 80` (the 25x27 "follow" hand).
- **The Funtime Auditorium was unwinnable** — the port charged the walk
  to Foxy's `distance` every frame and decayed it only every 30 ms; the
  dump charges it on the **key press** (frame 10 groups 58/59) and
  decays by 1 per **frame** (group 55). Night 3 can now be walked.
- **The third night could not be played at all**: the vent hop sent it
  back to the Elevator and the vent's exit back to the Hub, so the night
  looped forever. Both follow the port's own day plan now (night 3 = the
  right vent = the Breaker Room).
- **Sister Location is finishable.** The headless beat test (which
  drives the real controls) now plays from the warning screen through
  nights 1-4 to the credits; before this it could never get past night
  2. The test itself ticks at the real frame rate (the SL's walk model
  is per-frame), takes "continue" at the title and holds the stick where
  the game walks.
- The **Parts and Service 2's chain** follows the dump's frame 19: the
  right cheek (151), the chin (160), the module (163) and the two power
  units (164) are the clicks; where the dump has no target object for a
  click, any click advances the chain (labeled).
- The Under Desk keeps its A-hold model — the dump's `eye match` spot
  lies outside the rendered room, so there is nothing to aim at until
  the Perspective transform is ported.

## v2.156 — the SL wave-2 screens are the dump's screens

- **The wave-2 screens drew a hand-picked handful of sprites each** (the
  custom night's backdrop alone is an 18x10 grid of 180 squares, the 8-bit
  Baby Game 48 tiles, the Final Encounter 30 objects). They are now the
  dump's own instance lists, generated into `include/SLWave.h`
  (`tools/offline/gen_slwave.py`): the sprites at their top-left corners
  with the images' natural sizes, and the animated objects with every
  cell at the object's place (`speed x 0.6` fps at 60 Hz).
- The screens that still need their camera: the intro (frame 17, the
  1280x3000 scrolling card), the 8-bit Baby Game (frame 26, 12800 px
  wide) and the final cutscene (frame 35) — their art is off-screen at
  the frame start, so they need the frames' scroll objects.
- The headless harness can now jump to the wave-2 frames
  (`SLGame::DebugJump`) so they can be captured and compared.

## v2.155 — the SL audit starts: the death glitch and the layer map

- **The death animation ran at 6 fps instead of 30.** The dump's frame 14
  animates the death cells (1491/1482/1493/1484) at speed 50 — 30 fps at
  60 Hz — so the old build made the death glitch crawl.
- **The white overlay stays undrawn on purpose.** The frame's group 1
  sets the `white` object's ink (1494) to its own alterable A, which is 0
  = transparent, so at runtime it is invisible; the ctfak replay paints
  it white only because it skips that level-start event.
- **The death caption is labeled as a deviation** — the dump's frame 14
  has no text object at all.
- **The FNAF4 zone tiles are resolved: they are invisible markers.** The
  zone objects (the living room / the halls / the kitchen, img 58/284) and
  the character sprites (Bonnie 92, Chica 90, Foxy 94, Fredbear 268) are
  shown ONLY by the extras' "house map" flag (g464/g480); in the normal
  game they are never visible, so the port is right not to draw them.
- **The SL rooms' art was checked instance by instance** against the
  dump's FrameLayout tables; two differences turned out to be deliberate
  (the hub's rain uses the already-faded 300 instead of the dump's 301,
  whose runtime ink follows the camera, and the two hall lights use their
  lit cells 380/382 instead of the frame-start 343/127) — both are
  recorded in `docs/SL_LAYERS.md`.
- **The SL font bank** (13 entries): Tahoma, Terminal x5, Trebuchet MS,
  Tw Cen MT Condensed, OCR A Std, Times New Roman x2, Fixedsys. The port
  already picks the right faces for the texts it draws (Terminal for the
  custom rows and "CAM07", Tw Cen MT Condensed for "CUSTOM NIGHT",
  Tahoma for the title/extras/credits, Terminal for the Fixedsys
  "OXYGEN").

- **New `docs/SL_LAYERS.md`** — the 36 SL frames, the room layer pattern,
  the raw-ms timers, the SL font bank and the death frame.

## v2.154 — the FNAF4 cutscene text is Book Antiqua Regular

- **The cutscene dialogue now uses Book Antiqua** (and the ending's
  typewriter with it). The dump's "talk box" Text object asks for the
  font bank's item 10 = **LCD Solid** (h=-32, bold) — but LCD Solid is a
  free PC pixel font the author had on his machine, and the game shows a
  serif: **Book Antiqua Regular** (the bank's regular Book Antiqua
  entries are items 2/3, h=-27/-48; the user checked the running game).
  Labeled as a deviation from the dump's font index in the renderer.
- The FNAF4 font bank (dumped with `CTFAK_DUMP_FONTS=1`):
  0 Edwardian Script ITC, 1 Castellar, 2/3 Book Antiqua, 4 Tahoma,
  5 Wasco Sans, 6 Castellar, 7 Tahoma, 8 Times New Roman, 9 Book Antiqua
  (bold), 10 LCD Solid.
- **The font index re-checked.** The dump's `talk box` really asks for
  the bank's item 10 = "LCD Solid" (the index IS the bank's item index:
  FNAF3's `extra / name` = font 5 -> Consolas and FNAF2's
  `Frame 1 / String 2` = font 11 -> Consolas, both checked in the running
  games). But LCD Solid is a free PC pixel font the author had installed
  on his Windows box — it is not one of the Xbox 360's system faces, so
  on the console the runtime substitutes a system face, and the game shows
  a serif: **Book Antiqua Regular**. The atlas carries exactly that face
  (`fonts/Windows/BKANT.TTF` = the regular weight, the same face the 360
  has), so the port uses it.
- Found while checking the fonts: the FNAF4 **extras** menu never drew
  the animatronic names — the dump's "String 2" object shows them
  ("Nightmare Freddy", "Nightmare Bonnie", ...) in **Wasco Sans**
  (font 5) at (586,34), and the port draws only the backdrop there.
  Wasco Sans is not in the font atlas yet (it needs the Windows
  original on the build machine), so that one is still open.

## v2.153 — the FNAF4 cutscene world is the dump's world

- **The house was missing from the cutscenes.** The "Cutscenes" frame
  (5120x3840) is built from ~120 Backdrop tiles (the walls, the grass, the
  room pieces) and the Quick Backdrop rectangles (each with its own fill
  image stretched to its rect); the port drew only the player, the boy,
  the talk box and the WASD hint, so the cutscene rendered black. The
  tiles are now the dump's own instance list, generated into
  include/FNaF4Cutscenes.h in the dump's draw order.
- **The FNAF4 layer map** (the 19 frames, the bedroom's six layers, the
  cutscene world's layers, the timers, the text faces) is in
  docs/FNAF4_LAYERS.md.
- Note for the next audit: the ctfak's frame-replay AND frame-runtime
  renders of FNAF4 come out black (the engine's renderer does not produce
  this game's room art), so FNAF4 is audited against the dump's structure
  instead of the engine images.

## v2.152 — the FNAF3 frame audit

- **The animation rates were off in several places.** CTF's speed is
  `speed x 0.6` fps at 60 Hz: the night card's blip flash runs at 45 fps
  (not 30), the cutscene's "man"/"man run" at 12 (not 10), the "man 1" and
  "take apart" at 6 (not 10), the walk pairs at 3 (not 4), and the patrol's
  second cell is 454 (the port drew 455, which is not in the dump).
- **The death screen's static was frozen** — `RenderStaticDeath` passed a
  hard-coded 0 to the static cycle, so the 6-frame cycle never moved. The
  module now passes the frame time.
- **The "6 AM" caption was invented** — the old `RenderStatic6` drew the
  digit 306 and the "AM" art 246, which NO FNAF3 object uses (they are
  leftovers in the image bank). The dump's frame 4 is the death screen
  (the static + the white flash); the renderer now draws that.
- **The page tiles are hidden in the dump** — the `Active 2` tiles (721)
  are `VisibleAtStart = false` and nothing ever shows them, so the port
  skips them; the `Active 3` veil (724) is drawn over the board and the
  `Active 5` win plate (775) only when the win counter is 1.
- **The frame audit against the ctfak replays** (every frame compared by
  brightness and structure, with the pillarbox cropped): the ad, the next
  day, all three ends, the three rare screens, the wait and the demo end
  match the engine within 1/255; the cutscene, the title, the office and
  the extras are close; the rest are explained by the replay drawing the
  objects the dump marks hidden (the win plate) and by the animation
  frame the capture happened to land on.

## v2.151 — the FNAF3 arcade boards are the dump's boards

- **The Atari minigames drew a made-up board.** The port had hand-written
  platform tables with 12-21 entries per game and a few wrong sizes, so
  most of the tiles were missing and the boards came out nearly black
  (the harness frame's mean brightness was 0.2-11 against the ctfak
  engine replay's 32-42). The board is now the dump's own instance list:
  the nine 1024x768 page tiles (721), every "Backdrop" tile and the two
  layer-2 plates, generated into include/FNaF3Arcade.h (38-84 instances
  per frame) from the dump's FrameLayout tables.
- **The page image was wrong too** — the dump's "Active 2" tiles are 721
  in all six frames (the port drew 724 for five of them; 724 is the
  layer-2 dither veil, which is now drawn over the board).
- The old tables and their wrong sizes (a 32x546 tile drawn as 762x30)
  are gone.

## v2.150 — the FNAF3 camera feeds are the dump's table

- **The feeds had only two columns.** The port drew the empty picture or
  the Springtrap one, picking it by the room the monster was in. The dump
  picks the `camera screen` object's animation sequence group by group
  (g90-g138 + g402-g411), and there are five more cases:
  - **the "pic random" column** — when the player looks at the camera the
    Springtrap is in ("you in" == "mon in"), the feed shows a random
    picture (cams 02-10: the sequences 35/28/29/27/26/31/32/33/34) or
    the Springtrap one, depending on the `pic random` counter (which is
    re-rolled every 10 s, but only while the player is NOT looking at
    the Springtrap's camera);
  - **the per-camera dice** — the camera objects' alterable[7] is rolled
    every frame: 0 for all the cameras while not hallucinating (g350),
    `Random(3)` while hallucinating (g351) — so during the vent-error
    hallucination the Springtrap flickers on a third of the cameras;
  - **the shadow Freddy** on cams 02/10 (the sequences 61/60, the 1-in-
    10000 roll of g621);
  - **the cupcake small** on cam 04 (the sequences 58/59 — the 1-in-100
    and 1-in-10000 rolls of g621) and **mangle** there (55);
  - **chica** on cam 07 (57) and **the puppet** on cam 08 (56).
- The group's order matters and is kept: the pic-random groups come
  after the Springtrap ones, and the cupcake/chica/puppet specials after
  those.
- The new layer/frame map for FNAF3 is in docs/FNAF3_LAYERS.md.

## v2.149 — the 8-bit games' rooms and CRT are the dump's

- **The CRT overlay ran 20x too slow.** The CTF timers are milliseconds
  and the ctfak `(~Xs)` annotation divides them by 50 — the old build
  believed it (5 s / 10 s / 6 s). The dump's raw values are now used:
  the 8-bit frame re-rolls the strip ink every **250 ms** (group 37) and
  the veil every **100 ms** (group 38), the strip jumps every **500 ms**
  (group 36); the minigames re-roll every **500 ms** (groups 22/12),
  the strip jumps every **300 ms** and **500 ms** (groups 24/23, 14/13).
  The ink ranges are the dump's too (200+R(100), 225+R(25), 225+R(50),
  200+R(70), 225+R(70)).
- **The catch fade is in** — the three dark bands (721) that jump while
  the player is caught (the "start fading" counter): groups 25-28 with
  their own 1 s / 500 ms / 400 ms / 240 ms timers and the alterable
  counter that freezes them after 10 s.
- **The dither veil is drawn** — the "Active 2" object (650) is the
  full-screen CRT noise the minigames and SAVETHEM run under; the old
  build never drew it.
- **The rooms are the dump's backdrops now.** TAKE CAKE drew a wall
  strip (400) stretched over the whole screen instead of the room (636)
  and the six wall pieces; GIVE GIFTS and FOXY'S PARTY drew no walls at
  all and stretched the wall strips over the screen. Every prop now sits
  at the dump's top-left corner (the stored position - the hotspot) and
  at its natural size: the kids, the heads, the help markers, the car,
  the man, the arrow, the tables — the sprites were drawn at half their
  real size and 60 px off. In GIVE GIFTS and FOXY'S PARTY the room
  image is "Active 5" (an Active on layer 1 at 39% alpha), so it dims
  the actors instead of hiding them.
- **Verified in the harness:** the minigame frame's mean brightness went
  from 80 to 41 (the ctfak engine replay of frame 23 is 21; the 8-bit
  frame is 40 against the replay's 33).

## v2.148 — the SAVETHEM rooms are dressed like the dump's

- **The room's inner walls (the barriers 641/642) are drawn now** — the
  port never drew them, so the rooms had no walls at all. Which barriers
  each room shows is read out of the frame-19 event groups (18-30).
- **The blood spots are per room too** (four spots, the groups 18/24/25/
  26/28) instead of two drawn everywhere.
- **The prop lists were wrong** for two rooms (the checker is in seven
  rooms, not four; the trash in three) and for the gift's room — the
  dump's groups 41-48/56-66/85-102 now drive everything from one table
  (HubDressOf), and the collision uses the same table.
- The full room table is in docs/FNAF2_LAYERS.md.

## v2.147 — the 8-bit games collide like the original

- **The collision is the dump's model now.** The frames put collision
  probes around the player and test them against the room's obstacles:
  the minigames' four "feel" objects (left (-85,1), right (79,-1), top
  (-1,-59), bottom (-1,77) rel the player; the images 383 = 32x68 and
  399 = 90x32) and SAVETHEM's "move up/down/left/right" arrows (the
  offsets (1,-61) / (-1,63) / (79,-3) / (-83,3)). The CTF collision masks
  are not in the dump, so the visible wall art (the Backdrop objects and
  the barrier objects 641/642) stands in for them — with the doorway
  zones ("leave" 643/644) cut out of the walls, so the player has to line
  up with the gap like the original. The old build clamped the player to
  a plain rectangle and ignored the walls.
- **Verified in the harness:** in TAKE CAKE the player stops at px=308 /
  px=758 (left/right) and py=279 (up) — the probe edges exactly at the
  dump's wall rects; in SAVETHEM the left wall blocks at px=183 until
  the player walks down to the doorway (py=616), and then the room
  changes (h 0 -> 1).

## v2.146 — the 8-bit games get their CRT overlay

- **The scanline strips are drawn as the dump has them.** The old build
  stretched one strip over the whole screen (a guess). The real objects:
  in SAVETHEM "scanline" (645) and "scanline 2" (647) sit at the
  top-right and "scanline 3" (649) jumps between the 19 blip spots; in
  the minigames "scanline" (649) jumps between the 9 blip lines every
  6 s and "scanline 2" (691) every 10 s. The ink coefficients re-roll on
  the frames' own timers (8bit: every 5 s — 200+Random(100) and
  225+Random(25); the minigames: every 10 s — 200+Random(70)), so the
  bands breathe the way the original's do.
- Verified in the harness: the 8-bit and TAKE CAKE shots show the bands
  in place (the 8-bit's at the top-right, the minigame's across the
  screen at a blip line).
- Still open (labeled): the barrier/exit trigger objects (imgs
  641-644) — the movement bounds stay the walkable-rect clamp; the
  dump-exact positions are in docs/FNAF2_LAYERS.md.

## v2.144 — FNAF 2 polish: the cam-glitch wave and the exact kill windows

- **The Puppet cam flash is wired** (the office groups 609 + 365-371,
  the port's last labeled cam deviation). While the monitor shows
  Mangle's room (the dump's "new foxy"; cam 11 excluded), the "static"
  object arms (alt[5] = 1) and each frame rolls the blink: groups
  365/366/367 fire on Random(50) == 1 each and set their Puppet frame
  (65 / 73 / 210), group 368 joins the FACE close-up (216) after the
  20 s night timer. Group 370 subtracts alt[4] the very next tick —
  the flash is a ONE-FRAME blink at a randomized ink — and group 369
  restores the noise. Verified in the harness: the flash fires within
  ~0.4 s and renders the Puppet face over the Party Room 2 feed.
- **The kill windows are bank-exact** (the attack-animation bank +
  the exit groups 450-458). The repeat-0 sequences (ids 1 old Freddy,
  3 old Chica, 7 toy Freddy) play ONE pass and HOLD while the counter
  reaches 40 ticks -> 0.667 s; the repeat-1 sequences (ids 2, 4, 5, 6,
  8 Mangle, 9 Puppet, 12 Golden) loop back to their bank `backTo` cell
  for a second pass and exit on the animation-finished condition.
  The old build clamped everything to one pass (0.39-0.54 s).
- **"You Soothed" (the Xbox One set id 17, slot 6) is wired**: the wind
  level stays strictly above 50% for ALL of Night 4, the flag resets
  the moment it touches <= 50%, checked continuously (fired with the
  other night achievements at the 6 AM chain).
- The stale labels are cleared: "You Failed" (slot 9) HAS been wired at
  the DispatchAttack choke point since v2.91; the dump has NO office
  sprite for Mangle (Active 20 is cam-only per group 372), so the old
  "office crawl stub" was a non-item — the readiness note now points at
  the real leftovers (the add-on .xlast job + the You Tried save seed).
- The 8-game regression + the FNAF2 six-night sim still pass; the
  harness gained the Puppet-flash and Foxy-run shots.

## v2.143 — the kills play once, not three times

- **The bug:** Bonnie's and Chica's jumpscare animations replayed ~3x
  before the died hand-off. The kill anims' bank repeat is 0 = ONE pass
  (Bonnie 11 frames @ 45 FPS = 0.244 s, Chica 16 @ ~60 FPS = 0.267 s),
  but the renderer looped the sequence inside the dump-exact 0.650 s
  exit window (groups 262/263) — Bonnie's lunge restarted ~2.7 times.
- **The fix:** all four office kills (Bonnie 35 / Chica 44 / Freddy 65 /
  Foxy 52) play ONCE and hold their last frame until the state hands
  off, exactly like the CFT animation object with repeat 0. Freddy and
  Foxy never showed the loop (their exit fires at the anim's own end,
  1.033 / 0.833 s) — clamped too for exactness. The power-out dark-face
  flicker keeps its dump backTo-5 loop (that one loops in the original).
- Verified in the harness: the Bonnie kill at 0.30 s and 0.60 s renders
  the IDENTICAL held frame (pixel hash), the lunge passes once.

## v2.142 — the east wing follows the dump's events exactly

- **The feeds are event-exact now.** The whole east-wing table was dug
  out of the office frame's event groups (51-60 for 4B, 74-80 for 4A)
  and wired as-is: the presence frames appear only when the animatronic
  is AT the door corner, the empty room and its rare poster variants are
  driven by the dump's own rolls.
- **The two rolls, per the dump.** "random for pic" = Random(100)+1,
  re-rolled every frame the monitor is DOWN and frozen while it is up
  (group 348; the port rolled it on the drop — now the range is 1..100
  exactly). Active 3's alterable[5] = Random(30)+1, re-rolled every
  1.00 s (group 388) — it picks the door-stare frame from night 4 on.
- **CAM 4B: the poster turns into a newspaper.** With nobody in the
  corner the feed shows the empty corner (49, the RULES FOR SAFETY
  poster) — and 1% per monitor raise the poster is replaced by one of
  the four NEWSPAPER clippings (random 97..100): "Kids vanish at local
  pizzeria - bodies not found" (549), "Local pizzeria threatened with
  shutdown over sanitation" (550), "Five children now reported missing.
  Suspect convicted." (551), "Local pizzeria said to close by years end"
  (552). The "IT'S ME" the user remembered is 4A's wall and the cove's
  sign — both wired.
- **CAM 4A: the "IT'S ME" wall.** With the hall empty, random 99 shows
  the near-duplicate hall (546) and random 100 the hall with "IT'S ME"
  scrawled on the wall (554). Freddy's own hall frame (487, the eyes
  under the lamp) stays gated on his presence.
- **Chica's corner stare flickers from night 4.** While she holds 4B the
  1 s roll picks the calm stare (220, <25), its variant (476, 25..28) or
  the BEAK-OPEN stare (451, >=29) — exactly the dump's groups 58-60.
- **docs/CAMERA_FINDINGS.md** got the full evidence chain (the v2.7.10
  table's "486 empty" guess is corrected; the pixel diff puts img 49 in
  the 4B family, not 2B).
- The harness renders 4B in five states (empty / Chica / Freddy / two
  newspapers) plus 4A's "IT'S ME"; the full 8-game run still passes.

## v2.141 — the unused title stubs are gone

- The title menu's stub screens — the night select (the NIGHT 1..7 grid)
  and the two "[ZAGLUSHKA]" placeholders (Extras / Options) — are
  removed. They were never used: the cursor used to walk onto invisible
  rows and A on the hidden "Exit" row quit the game without warning.
- The menu is the original's art only: NEW GAME / CONTINUE (the 6th
  night and Custom night rows stay as the art shows them). Night 7 — the
  custom night setup — is still reached through CONTINUE after night 6,
  like the original's flow intends. The hidden dev entry stays
  (Start+B opens it too); the menu's own stub Render() is deleted and
  main.cpp no longer calls it.
- The ">>" cursor mapping uses the named options now (the dead
  6th-night / Custom-night branches are gone).

## v2.140 — camera 4B: Freddy stood in an empty corner

- **The bug:** an EMPTY CAM 4B (E. Hall Corner) showed Freddy. The feed
  table's "empty" handle (486) is actually FREDDY's own frame — his face
  fills the frame with the "Don't touch Freddy" rules poster behind him.
- **The fix:** the real empty corner is **img 49** — the checkered floor,
  the star garland, the RULES FOR SAFETY poster and the crumpled paper
  balls, nobody in frame. img 486 keeps its rightful place as Freddy's
  4B presence frame (`CAMFEED_4B_FREDDY`), gated on Freddy actually
  being there; Chica's gate is unchanged (220).
- **The east wing is complete now.** The dump also has its own
  4A-Freddy frame — img 487 (Freddy's silhouette with the glowing eyes
  far down the hall under the lamp) — which the old gate ignored, so
  Freddy's pass through the East Hall rendered the empty hall. It is
  wired now; Chica's 4A frame (221) is unchanged.
- **Verified in the harness:** the FNAF1 driver renders CAM 4B in all
  three presence states (empty / Chica / Freddy) and all three show the
  right art; the full regression (all 8 games) still passes.

## v2.139 — the parts selector speaks LCD

- The pre-launch selector ("which part of the game") now speaks the
  **LCD Solid** face - the same digital face the games' night cards use:
  the header, the game names in the list, the title/bundle/size/status/
  percentage of the right panel and the button line at the bottom
  ("D-PAD move / A launch / B default"). The small captions ("bundle",
  "size", "readiness") stay in the neutral UI face, so the panel reads
  like a display with labels under it.
- The advance of LCD Solid is the same fixed 10 px cell the port's UI was
  laid out for, so nothing moved.

## v2.138 — the right font in the right place

- **The faces are finally USED.** The atlas carried 15 faces but every
  text in the port was drawn with face 0 (Consolas): `SetFace()` had no
  call sites. Now every game picks the face the dump's own `Text`
  objects ask for — `TextRenderer::SetFaceByName()` +
  `fnaf::FaceScope` (switch the face for a block of draws, put the old
  one back; one renderer is shared by all the games).
- **The mapping comes from the dumps**, not from taste: FNAF1's title in
  Lucida Sans Unicode and its night rows in LCD Solid, FNAF2's custom
  modes in OCR A Extended, FNAF3's vent hint in 5Computers In Love and
  its extras names in Consolas, FNAF4's talk box and ending in LCD
  Solid, Sister Location's custom menu in Tw Cen MT Condensed /
  Terminal / Tahoma, FNaF World's file setup in Verdana, its chips and
  bytes in OCR A Std, its dialogue and zone header in Tahoma, its
  version and enemy names in Times New Roman, FIS2's and Fury's Rage's
  HUD in Tahoma. The full table is in `docs/CTF_FONTS.md`.
- **The Terminal face is the real thing.** `vga866.fon` is a PE with
  the font in its resources; FreeType reads it directly, so the atlas
  carries the actual VGA 8x12 raster cells (1:1, an 8 px advance) — the
  face the CTF runtime asked Windows for. `app866.fon` (the 4x6
  "application" variant) is in the pack too, but the games ask for
  "Terminal", which is `vga866.fon`.
- **The atlas grew to 17 faces** (Terminal and Sitka Text added) and the
  advances are proportional per face now (a monospace face keeps the
  fixed 10 px cell advance the port's own UI is laid out for).
- **Two baking bugs fixed.** The raster face drew every glyph into the
  first cell (94 empty cells), and the TTF faces lost their descenders
  (the underscore, the tail of g/p/y fell out of the 16 px cell and came
  out EMPTY - a white square). The generator now fits the size to the
  cell by the INK box, not by the em box.
- **`docs/fonts-preview.png`** shows every face with a sample line,
  rendered the way `TextRenderer` renders it
  (`tools/preview_font_atlas.py`).

## v2.137 — the font pipeline: one mega atlas with every face

- **One atlas, many faces.** The idea the Clickteam games use (a QuickFont
  is one sheet of cells): `include/font_atlas.h` is now a MEGA atlas -
  every face owns a 10x10 block of 16x16 cells and the blocks sit in a
  grid inside ONE png (11 faces, 960x320). `TextRenderer::SetFace()` picks
  the block and the header carries the per-face, per-glyph advance
  (`g_fontAdvances[][]`) plus the face names.
- **The faces the games ask for are baked.** 15 faces in one atlas:
  Consolas (face 0, the port's UI), Tahoma, Times New Roman, Arial,
  Verdana, Trebuchet MS, Arial Narrow, Book Antiqua, Edwardian Script
  ITC, Lucida Sans Unicode, Tw Cen MT Condensed, LCD Solid,
  5Computers In Love, OCR A Extended and OCR A Std - the CTF font bank
  of the dumped games asks for these (the last four have no Windows
  original, so the free files of the pack stand in).
- **The fonts live in the project.** `fonts/` holds the free substitutes
  (OFL/Apache, the licence texts in `fonts/Licenses/`) and
  `fonts/Windows/` the matching Windows originals copied from
  `C:\Windows\Fonts` for the build machine (Microsoft/Monotype files, so
  they are not committed - only the mapping and the instructions are).
  `fonts/FONT-MAPPING.csv` maps every face the games request to its
  substitute, `fonts/Windows/FONT-MAPPING-WINDOWS.csv` to the original.
- **`gen_font_atlas.py` takes several faces** (`font.ttf[:size] ...`,
  `--proportional` for a face's own advances) and the VS project shows
  the fonts folder.

## v2.135 — Fury's Rage: the level follows the dump's sections

- **The level is no longer a made-up wave loop.** The dump's frame 4 has
  four "create trigger" objects (x = 1465 / 2121 / 2697 / 3273 px) that
  set the enemy counters when the player's box reaches them (the dump's
  groups 178..193). The port now does the same: the trigger fires, the
  section's enemies walk in one by one with the dump's own spawn timers
  (PoisonFoxy 500 ms, Thug Chica 1 s, Chipper 1.5 s, Marionette 200 ms,
  the rest 1-2 s), and the camera gate ("screen follow") holds the player
  at the trigger until the section is clear.
- **The enemy table is the dump's.** 14 types with their picture, hp,
  speed and spawn interval (the dump's spawn groups 161.. and the
  type -> animation table); the first stage's section composition comes
  from the dump's trigger table (PoisonFoxy x3, + Chipper x2, Thug
  Chica x2 + Chipper x4, Punk Mangle x6).
- **The level ends like the dump.** The boss triggers sit at x = 3890 px;
  past them the port goes to the ending screen.

## v2.134 — the boot selector: a parts menu with a live status panel

- **The pre-launch menu is now a parts picker.** The header is
  "FNAF1 RECOMP" with a short subtitle, the list holds the full titles
  of the games whose bundle is present (a missing one is simply not
  listed), the chosen row is in its own accent colour with the ">"
  marker and the rest stay neutral, and the controller hints are one
  line at the bottom.
- **The right panel is dynamic.** It shows the game's full title, the
  bundle (the pak name and its real size on disk) and the status:
  READY when the pak's header parses (the 'FNAF' magic and a non-empty
  texture table), AVAILABLE when the file is only there. The readiness
  bar is computed from the module's own count of the steps it has
  finished and the steps it planned — the core never invents a
  percentage. FNaF World reports "the battles are placeholders", Fury's
  Rage and FIS2 "the level is step 1 of 2"; the finished games report
  100 %.
  percentage. The numbers are the real state of each game: FNAF 1 is
  100 % (the night flow, the custom night, the saves and the official
  achievements — all in), FNAF 2/3/4 and Sister Location are 90 % with
  their labeled gaps named (the Mangle crawl visual and the add-on
  task, the rect collision kit and the arcade picks, the talk box
  without text, the keypad code / 8-bit platformer / Baby's Room
  task), FNAF World and the two new modules are 70 % (the battles are
  placeholders / the level is step 1 of 2).

## v2.133 — FNAF2: the monitor flips up like it should

- **The monitor raise/lower animation.** The dump's frame 3 carries
  "flip animation" (objInfo 97, 11 fullscreen cells 114/97/116/99/103/
  104/105/106/110/112/113 at speed 90) and "flip down" (objInfo 98, the
  same cells in reverse at speed 50). The dump CREATES the flip object
  when the monitor button is pressed (g147), and only sets "viewing" to
  9 when the animation is over (g149); lowering creates "flip down" and
  clears "viewing" at once (g148). The port switched the feed
  instantly — the monitor just appeared. Now the office plays the flip
  and the feed arrives when the panel is up.
- **The monitor sounds were swapped.** The dump plays
  STEREO_CASSETTE__90097704 when raising and ...701 when lowering; the
  port had them the other way round.

## v2.132 — FNAF2: the camera view gets its caption and its bezel

- **The monitor shows the camera's name.** The dump's frame 3 carries
  "Active 14" (objInfo 75) above the map: its animation follows the
  "viewing" counter (the dump's groups 17..28 — cam 1 -> anim 0, cam 2
  -> anim 12 ... cam 12 -> anim 24), so it is the "CAM 01".."CAM 12"
  caption (images 46/47/48/49/52/53/54/55/56/57/60/61) at the dump's
  point (553, 307). The port never drew it, so the monitor had no
  caption at all.
- **The feed gets the dump's bezel.** "Active 15" (objInfo 76, image 44,
  1024x768) is the frame around the feed, shown together with the map
  while the monitor is up (the dump's groups 2/3 hide it with the map).
- **The layers are in the dump's order.** The static bursts (the
  feed-switch and the movement static) sit on layer 2 — UNDER the map
  layer — and the small noise patch "Active 2" (image 20) comes before
  the caption and the bezel in the layer order.

## v2.131 — a boot selector that fits, and the Ring of Light starts with FNAF1

- **The boot selector is a proper list now.** The rows are laid out by
  the *visible* games (not by the registry slot), so the extra modules
  (FNaF World, Fury's Rage, FIS2) no longer run into the button hints:
  the title, a separator, the list with the pak names on the right, a
  highlight bar on the chosen row and the hints on their own line at
  the bottom.
- **The SMC Ring of Light is initialised when FNAF1 starts.** The
  self-test (GREEN -> ORANGE -> RED -> dark) used to run at boot, before
  the pak scan and the selector; it now runs after FNAF1 is launched, so
  the selector is untouched by the LED test and the other modules never
  drive the ring.
- **The version banner is the project version again** (v2.131 for every
  title, not an FNAF1-only counter).
- **Fury's Rage: the level HUD keeps its screen position.** The lives,
  the score and the boss names of the dump's level sit on the layers
  above the perspective, so they no longer scroll away with the camera.

## v2.130 — Fury's Rage: the level plays with the dump's own fighters

- **The level shows the dump's world.** The map generator now pairs the
  dump's layout rows with the frame's instances the way the frame really
  is (the rows were mismatched before, so the art carried the wrong
  names), keeps the objects the dump marks visible and leaves out the
  fade overlay (736) that used to paint the whole level black. Each
  instance is drawn with the object's own blend as its alpha (the floor
  is 105/255 in the dump).
- **The fighter is the dump's fighter.** The player walks with the
  animation 0 of the player object "Active" (10..17 to the right,
  59.. to the left), the chosen fighter's picture rides on the child
  object "Active 6" (206 Freddy / 365 Monty / 364 Roxanne / 625
  Chica), the hitbox is the dump's "move box" (82x62 px), the level
  starts at the dump's position (540, 829) and the player moves with
  the dump's per-character step (groups 98..103: 4 px Monty, 5 px
  Freddy and Roxanne, 6 px Chica).
- **The enemies come from the dump's table.** The 14 enemy types with
  their own picture, hp and speed (the spawn groups of the level) and
  a wave of 2..4 of them; the melee reach is the dump's "punch box"
  (83 px) and the player really takes damage now.

## v2.129 — Fury's Rage: the character select from the dump

- **The roster is Freddy / Monty / Roxanne / Chica.** This game has no
  Bonnie and no Foxy — they were replaced by Monty and Roxanne. The
  character ids, the card row and the stat panel now follow the dump's
  frame 3 ("character select"): Freddy's card is image 752, Monty's 758,
  Roxanne's 754 and Chica's 756, laid out left to right at x = 110 /
  512 / 903 / 1303.
- **The select screen is drawn like the dump.** The background (750), the
  three *unselected* cards with the dump's own alpha (action 65 = 100, so
  the row reads dimmed), the selected fighter's stat panel ("Active 6":
  761 Freddy, 762 Monty, 763 Roxanne, 760 Chica) at (370, 605) and the
  control hints (829) at (1548, 787). The old build drew the four cards
  twice and painted Chica's panel on top of the background.

## v2.128 — Fury's Rage: beat-'em-up levels (step 1)

- **Fury's Rage gameplay levels:** the arena now draws the dump's own
  background tiles (painter's order per layer) plus the fighter and
  enemies relative to the camera. Movement is axis-separated against the
  tile grid, melee attacks (A) damage enemies on hitbox overlap, and
  enemies patrol and damage the player on touch. A wave director spawns
  enemies and gates the camera until the wave is cleared. HUD shows
  health, score, wave.
- **Save bridge:** coins, hard mode, character selection and title
  selection persist via `Progress::GameProgressFuryRage`.

## v2.127 — Freddy in Space 2: shooter levels (step 1)

- **FNaF World-style side-scrolling shooter levels:** the Foxy, Chica,
  Bonnie, Puppet, Final Boss and Secret Boss levels now draw the dump's
  map (backgrounds, ground tiles, props) plus Freddy, enemies, projectiles
  and pickups relative to the camera. Movement is axis-separated against
  the tile grid, shooting (A) fires projectiles that damage enemies, and
  enemies patrol and damage the player on touch. HUD shows health, ammo,
  coins, XP.
- **Save bridge:** stage selection persists via `Progress::GameProgressFIS2`.

## v2.126 — FNaF World: RPG dialogue system (Dialogue.c step 4)

- **Dialogue screen (SCR_DIALOGUE):** pressing A near an NPC (Freddy's Dad,
  chip vendor, stranger) opens a dialogue box at the bottom of the screen.
  Lines advance on A or auto-advance after 2 s; B backs out early. NPCs are
  placed at their dump coordinates (dad 45,27 / chip 30,15 / stranger 5,40)
  with an interaction radius of 1.5 tiles; dialogue takes priority over chest
  looting.
- **Quest flags:** `m_questFlagsSeen` (saved in `questFlags`/`dialogueSeen` of
  the `fnfw_save` blob, now version 3) is set the first time each dialogue is
  seen, so repeat visits can gate content later. The save round-trips exactly
  through ApplyProgress/FillProgress.
- Dialogue data lives in `kAllDialogues[]` (id, NPC pos/radius, lines,
  questFlag bit) — a tree-less system ready for the event-mine to replace the
  placeholder lines with the dump's real Speaker text.

## v2.125 — FNaF World: overworld looks like the game, not a moving sprite

- **FNaF World overworld now draws the dump's own art** instead of a flat green
  field with a single sprite walking over it. `tools/gen_fwmap2.py` v2 now
  resolves every quick backdrop's real image id and size from the JSON export
  (714 ground/path/water tiles), so the 6000x4000 map renders with trees,
  stumps, rocks, flowers and mine walls at the dump's coordinates instead of
  the fallback colour. The collision grid (RLE) and the 28 chests survived the
  regeneration, and the leader walk cycle still rides the 11-frame anim table.
- Title screen, file setup, splash and In Space minigame were already
  dump-correct and are untouched. Battle stays a labeled placeholder (coloured
  slots) until the exe's battle events are mined — the same convention as the
  rest of the port.

## v2.124 — Sister Location: the rooms from the dump + the Baby's-room audio

- **The room art now comes from the dump's own frame-start state** (the ctfak
  Frame Runtime Renderer dumps the visible sprites per frame after the
  Start-of-Frame/always groups ran). SLRooms.h is generated from those lists
  plus the cell sizes/hotspots: the elevator's cabin plays its own 10-cell
  sequence at 54 fps with the shaft plate above and below it, the vent's
  tunnel plays its 16-cell sequence at 30 fps, the hub draws its art, both
  vent mouths and the spark plates, Baby's Room draws img 829 with its
  gallery overlays, the Ballora Gallery plays its floor (11 cells at 15 fps)
  and door (11 cells at 30 fps) sequences plus her 32-cell dancer on the
  floor, and the Breaker/Funtime auditoriums draw their art at the dump's
  coordinates instead of hand-placed stretched sprites.
- **The Baby's-room audio loops (the dump's frame 6):** "elbuzz" loops on
  channel 5 and "control module - normal" loops on channel 1 at the start,
  both stopped on exit (v2.124).

## v2.123 — FNAF3: the office sprites at the dump's coordinates

- **The FNAF3 office sprites are now drawn at the dump's coordinates** from the
  generated `include/FNaF3Office.h` (from `tools/gen_f3_office.py`): the
  run-past dash (16 cells at 30 fps), the Golden Freddy idle walk (14 cells)
  and scare (11 cells), and the two phantom faces (each 1 idle + 15/13 scare
  cells). Every cell carries its own size and hotspot, so the draw origin is
  the parent's instance point minus the cell's hotspot — exactly as CTF draws
  it.

## v2.122 — Sister Location: the graph audit + three uninitialised fields

- **The screen graph was checked against `TRANSITIONS.txt`** - all 36 frames
  are covered by the port's enum and the timings match (load 200 ms, to vent
  100, game over 20000, win night 10000, custom death 3000, Girl Voice
  900/1000/3000). The frames lie here (the fake jumpscares and the loop of
  frame 14 "death"), so the death chain was checked separately: the scare ->
  game over (20 s) -> death -> the respawn with the event preset
  81/111/57/512 ✓ per docs §6.
- **Three fields were never initialised:** `m_sideT` (Ballora's side-change
  roll), `m_walkTickT` (the 100 ms walk tick) and `m_previewT` (the Extras
  jumpscare preview). The same bug class as FNAF4: on the console the
  module is a zeroed static, but garbage in `m_previewT` (> 0) would fire a
  fake jumpscare right after the boot.
- FNAF2 and FNAF3 were checked the same way - every field is initialised
  there.
- Verified: XDK cl.exe - all 40 files clean; the full xex link succeeds;
  the SL harness runs without crashes.

## v2.121 — FNAF4: the audit (graph, room, AI, audio) + two uninitialised counters

- **The screen graph was checked against `TRANSITIONS.txt`** - all 19 frames
  are covered (except frame 16 "demo", which we deliberately do not do), and
  the timings match (disclaimer 2000 ms, what night 2100, game over 7000,
  game over 2 4000, lockbox 20000, ending 1000, nightmare jumpscare 5000,
  night win 10000, intro to plushtrap 6000).
- **After the night jumpscare the port went to the extras, but the dump
  goes to frame 11 "load extras" -> frame 9 "lockbox" -> game over.**
  Fixed.
- **The intro before the BB minigame lasts 10 s, the one before the
  plushtrap 6 s** (the dump's frames 17 and 6) - the port used 6 s for
  both.
- **The darkness art's offset in the bedroom.** The darkness art (img
  45/57/160) is drawn at (-649,-383) (the instance (0,0) minus the hotspot
  (649,383)), but the port drew it at (0,0) - 649 px too far right, so the
  lit band ended up on the wrong side. The room base is at (1,1) per the
  dump.
- **The shadow nights' AI (the dump's g406-g409):** shadow == 1 -> 15/15/15
  with Freddy 6, shadow == 2 -> 20/20/20 with Freddy 6; at hour 4 Fredbear
  takes the house (20) and they all go to 0. The port knew nothing about
  this. The "all nightmare" mode (g471): Fredbear 20, the rest 0, the
  Freddy counter 0, shadow = 2 (it used Fredbear 12).
- **The office audio per the dump** (frame 3, group 1): the crickets on ch2
  (volume 50), breathing1 on ch20, minimonsters on ch21, kitchen on **ch25**
  (it was ch19), fredbear on ch27. In the minigames (the dump's frames
  7/18, group 43) the dump sets the CHANNEL VOLUMES (ch2 = 10, ch3 = 30,
  ch5 = 100) and plays ONE crickets loop on ch2 - the port played three
  loops.
- **Two counters were never initialised:** `m_freddyCounter` (Freddy's
  hallucination timer) and `m_endTick` (the ending's letter tick). On the
  console the module is a zeroed static, so it never showed; in the
  harness the object lives on the stack -> the garbage was >= 80 -> an
  **instant Freddy hallucination** (the harness caught it: nights 2/3/4/7
  died 0.9 s in). The counters are now initialised and reset per night (in
  the dump the counters start at 0).
- **A run through the seven nights** (the new harness mode `fnaf4nights`):
  with no player input the nights end in a death after 5.2 / 2.7 / 1.9 /
  1.4 min, night 5 reaches 6 AM (there the dump's normal AIs are 0), nights
  6-7 after 68 s. The difficulty curve is monotonic, no stalls.
- XDK cl.exe - all 40 files clean; the full xex link succeeds.

## v2.120 — FNAF3: the full audit (graph, AI, phantoms, saves, nights)

- **The screen graph was checked against `TRANSITIONS.txt`** - all 26 frames
  are covered and every timing matches (disclaimer 2000 ms, ad 9000, static
  5000, gameover 1000/5000, bad end 15000, good end 59000, the end 2 15000,
  rare1/2/3 5000, demo end 10000, cutscenes 100...500). No discrepancies.
- **The AI schedule matches the dump** (the groups 503-508): the AI = the
  night number for nights 2-5 and 7 for night 6+; night 1 = 0 (in the dump
  that is the expression "night number op(4) 1", and 0 matches the real
  game - you cannot die on night 1).
- **The night phantoms match the dump** (the groups 548-550): night >= 2 ->
  BB and Mangle, >= 3 -> plus Golden Freddy and Chica, >= 4 -> plus the
  Puppet. The port's thresholds match one for one.
- **The saves were checked against the dump's INI keys**: level, cine,
  beat6, goodend, 4thstar, bb, cake, k1-k4, fast, vents, hyper, nocams,
  term - the same set (k5 and beat7 are only zeroed in the dump and never
  read). The "beatgame" key (the 6th night in the menu) is restored by the
  port as level > 5 - equivalent, since the same "next day" writes the
  level.
- **A run through all six nights** (the new harness mode `fnaf3nights`):
  nights 1, 3, 5 and 6 reach 6 AM, nights 2 and 4 end in a death (the
  harness does not play: it watches no cameras and seals no vents). No
  stalls, no crashes.
- XDK cl.exe - all 40 files clean; the full xex link succeeds.

## v2.119 — FNAF3: the office sprites at the dump's coordinates

- **The FNAF3 office positions were placed by eye.** Checked against frame
  3's FrameLayout (2000x768, 223 instances):
  - **"inwindow"** (Springtrap at the window, img_206): was `(1180,25)` ->
    now `(1327,57)` - the dump's instance (1476,414) minus the hotspot
    (149,357);
  - **"head"** (the head in the doorway, img_529): was `(1000,400)` -> now
    `(131,182)` - the instance (128,292) minus the hotspot (-3,110);
  - **"blackout"** (img_676): was `(-11,-3)` -> now `(-7,-5)` per the
    instance.
- The window is on the right and the head on the left: they come into view
  when the camera pans that way (the dump's scroll range 512..1488 = 0..976
  in the port's convention; the speed 8 px/tick = 480 px/s matches).
- **Left as a deviation:** "chica 2", "foxy", "run past" and "fwalk" are
  CHILD objects (the parents "asd" and "inwindow") and the dump stores their
  position relative to the parent; which point of the parent the offset is
  measured from (its instance point or its draw origin) cannot be derived
  unambiguously from the dump, so the port keeps its own (visible) spots.
  The port also has no states for "paperpal1/2" (the drawings on the wall).

## v2.118 — FNAF3: the jumpscare is an animation, not one still

- **The FNAF3 jumpscare showed ONE picture.** Per the dump the objects
  "jumpscare" (objInfo 128) and "jumpscare 2" (objInfo 223) are animations
  of **41 cells** at speed 60 (36 fps), and every cell has its own size AND
  its own hotspot. The port drew img_778/img_792 stretched to 900x870 /
  900x645.
- **The new table `include/FNaF3Scares.h`** (generated by
  `tools/gen_scares.py`): per cell the image, the draw origin and the
  natural size. The origin = the create position minus that cell's hotspot
  (the creates: "jumpscare" at (0,0) and "jumpscare 2" at (1024,0) relative
  to "00 anchor 2", which sits at the world origin).
- **The scare length now follows the dump:** 41 cells / 36 fps = **1.139 s**
  (it was 1.6 s).
- **ctfak: the image hotspots are dumped now** — `Images/hotspots.txt`
  (`<handle> <w> <h> <hotX> <hotY>`). Before, a hotspot was only visible in
  the FrameLayout, and only for the images some instance uses.
- Verified with the harness: the three captured scare frames differ (139k
  and 207k pixels) - the animation runs. XDK cl.exe - all 40 files clean.

## v2.117 — FNAF2: the new Foxy's route + a run through all six nights

- **The new Foxy went the wrong way.** Per the dump (the groups 256-267):
  cam 12 -> 11 -> 10 -> 7 -> the hall -> cam 2 -> (the "decide path"
  counter) cam 6 or cam 01; from cam 6 he comes **into the office** (g263),
  from cam 01 he goes back to cam 2 (g264, with the hall light off). In the
  office it is the **mask** that saves you (g265/266: with the mask on he
  leaves for cam 7); without it he attacks (g267: "who got you" = 5, the
  attack id 8). The port sent him from cam 6/01 straight to the box,
  skipping the office and the mask.
- **An end-to-end run through the nights.** The harness gained a
  `fnaf2nights` mode: every one of the six nights is simulated to its end
  (6 AM / death / stall) and reported. Currently: nights 1-2 reach 6 AM,
  nights 3-6 end in a death (the harness does not play: it holds no mask
  and never checks the hall light); no stalls, no crashes.
- Verified: XDK cl.exe - all 40 files clean.
- **The demo mode (frame 26 "demo end") and frame 7 "wait" (the loading
  spinner) are deliberately not done** — we do not need the attract reel
  or the spinner. FNAF2 is closed with this.

## v2.116 — FNAF2: the office volumes follow the dump (computer/fan)

- **The computer hum and the fan did not change when the monitor went
  up.** Per the dump (the groups 54/55): in the office the computer is
  **silent** (ch3 = 0) and the fan is louder (ch6 = 40); with the monitor
  up it is the other way round - the computer hums (ch3 = 70) and the fan
  drops (ch6 = 25). The port kept 0/40 at all times.
- The office loops themselves (In_The_Depths_C ch1, buzzlight ch2,
  CMPTR_Low_Tech_Stat ch3, fansound ch6, deepbreaths ch8, stare ch9,
  Music_Box_Melody_Playful ch13, elec garble ch16, jackinthebox ch18,
  popstatic ch30, With_S2 ch31) are started by the module per the group
  31 - checked against the dump, the names and the channels match (all 11
  samples exist in the pak's `Sounds/`).
- Verified: XDK cl.exe - all 40 files clean; the harness - no regressions.

## v2.115 — FNAF2: Golden Freddy and the Paper Pals (the dump's office objects)

- **Golden Freddy did not work in the port.** Per the dump he is not a
  "hallucination" but a **yellow bear in the office**: the object
  "yellowbear" (objInfo 179, img_520 505x505) is created by an event at
  (562,494) relative to the room -> it is drawn from (310,242), it is shown
  in the office while nothing is dangerous (g610), and **the flashlight
  gives it away** (g613: the "viewing hall light" counter == 1, i.e. the
  light is on in the office) -> Golden Freddy attacks. The condition for it
  to appear is the golden's AI > 20 (g201) with the monitor up; the port's
  golden Freddy was dead code (his slot never moved).
- **The Paper Pals** ("paper pals", objInfo 121) wait in cam 4 and come to
  the office when you watch that camera (g277); their drawing "paperpal"
  (objInfo 164, img_326 187x313) is then shown in the office at (1024,130)
  - the instance (972,192) minus the hotspot (-52,62). The port had no such
  object at all.
- Verified: XDK cl.exe - all 40 files clean; the harness - no regressions.

## v2.114 — FNAF2: every jumpscare showed the wrong art + "Mangle" was the new Foxy

- **The jumpscare showed the wrong character.** The port used the
  CHARACTER INDEX as the attack id, but per the dump "being attacked by"
  has its own numbers (the groups 421-439) and the animation sequence =
  11 + id (the groups 440-449):
  | id | character | seq |
  |---|---|---|
  | 1 | old freddy | 12 |
  | 2 | old bonnie | 13 |
  | 3 | old chica | 14 |
  | 4 | old foxy | 15 |
  | 5 | toy bonnie | 16 |
  | 6 | toy chica | 17 |
  | 7 | toy freddy | 18 |
  | 8 | **new foxy** | 19 |
  | 9 | sock puppet | 20 |
  | 12 | golden freddy | 21 |
  The old code was `m_scareAnim = 11 + index`, so old Freddy (index 0) got
  **no animation at all**, Bonnie got Freddy's art, BB got the new Foxy's
  art, the puppet got Golden Freddy's art. DispatchAttack now maps the
  character to the dump's id through that table.
- **The port's "Mangle" was the dump's "new foxy".** Its AI schedule
  matched the groups 520-528 exactly (the port's `C_MANGLE` received
  precisely the new Foxy's values: 3 on night 2, 5 on night 4, 1/10 on
  night 5, 3/10 on night 6). The slot is renamed `C_NEW_FOXY` and the
  comments are fixed.
- **The new Foxy's sprite in the camera feeds** (the dump's "Active 20",
  objInfo 149): the instance point sits at the world origin with the
  hotspot (-637,0), so the art starts at x=637 and pans with the feed; the
  cell follows the camera: cam 11 -> img 218 (899x389), cam 10 -> img 217
  (606x398), cam 01/07 -> img 78 (750x313), cam 2 -> img 219 (332x591).
  The port used to draw those cells in the office as "Mangle on the
  ceiling" (and the state that drove the draw was never set anyway).
- **BB can no longer kill you.** The groups that set "being attacked by"
  (421-439) never mention the balloon boy: he only blocks the lights and
  scares you (g177/178/180: the mask sends him back to cam 01). He is out
  of the box race now.
- **The AI schedule was checked against the dump** (the groups 517-528) —
  for every modelled character the port matches it; only the new Foxy was
  missing (added by renaming the slot).
- Verified: XDK cl.exe - all 40 files clean; the harness shots changed
  exactly where expected (the desk and the mask), no regressions.

## v2.113 — FNAF2: the desk plushies don't appear at the start

- **The desk was "full" from the first second** — the port drew the whole
  plushie row unconditionally. Per the dump **every** desk plushie has
  `VisibleAtStart = false` (the table fan is the only desk object that is
  up from the start).
- **How they appear:** group 654 (always) fills the "cupcake" object's
  alterables from the INI keys `c1`..`c10`, and groups 655-663 show a
  plushie when `viewing == 0` (the office) and its alterable == 1:
  | alterable | INI key | plushie |
  |---|---|---|
  | 1 | c2 | toy bonnie |
  | 2 | c3 | bonnie |
  | 3 | c4 | BB |
  | 4 | c5 | foxy |
  | 5 | c6 | chica |
  | 6 | c7 | freddy plush |
  | 7 | c8 | cupcake |
  | 8 | c9 | mic |
  | 9 | c10 | golden fred |
- **The flags were already in the port** — the "freddy2" save stores
  `c1`..`c10` (`GameProgressF2::c[10]`, the key c(i+1) ↔ c[i]); the
  renderer just ignored them. Now it honours them: on a fresh save all the
  flags are 0, so **the desk is bare**, and a plushie shows up after its
  challenge (Custom Night) is beaten.
- Verified with the harness: the office shots changed by exactly the plushie
  row (f2_03_office_down - 49031 px, f2_03b_office_pan0 - 29384 px); the
  other shots are untouched. XDK cl.exe - all 40 files clean.

## v2.112 — FNAF2's office: the encounter sprites from the dump (not by eye)

- **The office was checked against frame 3 "Frame 1"'s FrameLayout** (184
  instances). The static art matched the dump exactly - both the positions
  and the natural sizes (the desk row, the lights, the flashlight buttons,
  the lamps, the pumpkin). The **encounter sprites, however, were placed by
  hand and squashed**:
  - **Freddy under the table** (objInfo 144): was `(620,320) 480x300` -> now
    `(814,2) 521x768` - the dump's instance (1074,769) minus the hotspot
    (260,767); the events only show/hide it (groups 355-357), they never
    move it;
  - **BB in the office** (objInfo 161): was `(700,300) 380x320` -> now
    `(259,256) 379x442` (the instance (430,466) minus the hotspot
    (171,210));
  - **Toy Bonnie** (objInfo 139 "Active 19", a CHILD of the table fan -
    parentHandle 95): was `(620,260) 520x340` -> now `(302,253) 645x895`.
- **The worn mask drew the wrong art**: the port put the PHYSICAL mask
  from the desk (objInfo 104, img_125 1224x918, its instance (163,801) -
  below the screen) over the whole view. Per the dump the worn state is
  the **last cell of the "mask come down" animation = img_88** (the
  full-screen 1024x768 frame). Fixed.
- **The danger darkening** ("blackout" img_225) was stretched over the
  whole 1600px panorama; the dump moves it to (0,0) relative to the
  QuickBackdrop and its natural size is 1048x787. Fixed.
- **The "Mangle on the ceiling" office draw was removed**: "Active 20" is
  **Foxy in the CAMERA FEEDS** (group 372 hides it in the office, groups
  373-377 show it only in the cams: cam 11 -> img 218, cam 10 -> 217,
  cam 01/07 -> 78, cam 2 -> 219), and the state that drove the draw was
  never set anyway (dead code). Foxy's sprite in the feed gets wired in
  the next part.
- **ctfak: the events listing now prints the create position**
  (`create x94 "Active 19" at (1308,-334) rel "table fan"`) - without it
  there was no way to see where the dump creates an object.
- **Verified**: the 25 harness shots (title, ad, card, the office in three
  pans, the monitor, cam 11, customize, dream, the fades) are **pixel for
  pixel the same**, except for the new "mask worn" shot (f2_03d_mask),
  where the art changed as intended. XDK cl.exe - all 40 files clean.
- **Still open for the office:** "yellowbear" (img_520, created by an
  event at (562,494) relative to the room) and "paperpal" (img_326) - the
  port has no states for them yet; Foxy's sprite in the cams (part 3).

## v2.111 — dev.ini: a parser that falls back to the default (the feature is back on master)

- **The dev.ini parser was lost with its branch.** The v2.82 implementation
  lived only in `old-fw-attempt` (the branch off 7bb8190) and never made
  it into master - the current code had no `dev.ini` at all. It is back on
  master now.
- **The old parser never fell back to the default, it just turned
  everything off.** It could only switch flags ON (`if (!on) continue;`
  and no notion of a default), so any unread or misunderstood key silently
  left the feature off. Now every flag has its **code default**, and the
  config only ever CHANGES what it names: a missing key, a key without a
  value or one with an unknown value keeps the default.
- **Explicit `0`/`off`/`false`/`no` values now work** (before, `console=0`
  was simply ignored). The accepted values are `1/0`, `true/false`,
  `yes/no`, `on/off`, `enable/disable`, case-insensitively.
- **The debug console is OFF by default** (`g_showConsole` is now `false`):
  it used to take half the screen for every player. It is enabled with
  `console=1` in dev.ini or with the toggle in the DEV menu (entry 8). The
  other dev flags stay off by default, as before.
- **The spaces around `=` are fixed** (`console = 1`): the old parser
  trimmed the end of the line but NOT the tail of the key, so such lines
  never matched.
- **It is looked for next to the game only:** `game:\dev.ini` (the XEX's
  own directory). Nowhere else - a dev.ini on a dashboard volume or in the
  current directory must not silently configure the game. A missing file
  is not an error: every flag keeps its default.
- **The flags:** `console` (the debug console), `devmenu` (the DEV menu),
  `god` (god mode), `analog` (analog doors), `holdlights` (lights as a
  hold), `browser` (the sprite browser), `tuner` (the perspective tuner).
- **The parser moved into `include/DevIni.h`** (header-only) so it can be
  checked on the PC: `tools/test_devini.cpp`, 41 checks, 0
  failures (empty file, explicit 0, the word forms, the key case, the
  spaces, the comments, the malformed lines, CRLF, a repeated key, the
  flags' independence).
- The version banner in `main.cpp` moved to v2.111; the log prints which
  file was read and which values were applied (`-1` = the default was
  kept).
- Verified: XDK cl.exe - all 40 files clean, the xex link succeeds.

## v2.110 — the new games' scenes: layer order, visibility, FIS2's black screens

- **FIS2's screens were black** (the harness: the title 0.7% non-black
  pixels, the stage select 0.04%, the level 1.6%). The cause: the scene
  generator only read the FrameLayout dump and painted the instances in the
  dump's order instead of the layer order, and it ignored the objects'
  start visibility.
- **The `tools/gen_scenes.py` generator was rewritten**: it now also reads
  the ctfak JSON export (`JSON/application.json`) and applies the rules
  Fusion applies at frame start:
  - **the draw order is the layer order** (the dump lists the instances in
    object order, which put the top layer under the bottom one);
  - an object with `VisibleAtStart = false` is not drawn;
  - **Counter objects are not drawn** — the dump hands them a single digit
    (the number is text, not art);
  - blank images (the "no image" placeholder) are skipped;
  - **a full-frame opaque BLACK image is the frame's fade-to-black overlay**
    (in FIS2 that is img 660: 720x480, entirely black) - it carries no art
    and it blacked the screen out, so it is skipped.
- **FIS2's title logo** — in the dump it lives in frame 1 "intro" (the seven
  overlapping images 3668/3670/3675/3590/3589/3676/720), while frame 2
  "title screen" starts empty (its art scrolls in through the events:
  "Active 7" from x=-1810, "Active 8" up, "Active 9" down - that animation
  comes with the gameplay). The title screen now draws the "intro" frame
  plus the "title screen" frame.
- **A JSON export was added for FIS2 and Fury's Rage** (ctfak's "Export
  Structure as JSON") - without it the generator knew nothing about the
  objects' visibility.
- **Regenerated**: `FIS2Scenes.h` (15 frames, 3684 instances),
  `FuryRageScenes.h` (6 frames, 61 instances) and `FWorldSpaceScenes.h`
  (4 frames, 222 instances).
- **Verified with the harness** (the share of non-black pixels): the FIS2
  title 0.7% -> **22.3%** (the logo), the stage select 0.04% -> **60.3%**,
  the level 1.6% -> **84.4%**; Fury's Rage 78/84/99%, FIS1 In Space inside
  World 89%/68% - no regressions. All 40 port files compile clean with the
  real XDK cl.exe, and the full xex link (XDK link.exe + the xbox libs)
  succeeds.
- **The new files were added to `FNAF1-Recomp-proj.vcxproj`** (FIS2Game/
  Module/Render, FuryRageGame/Module/Render + the three scene headers) -
  without that the modules never reached the VS build and the port did not
  link.

## v2.109 — FIS1 inside FNaF World (the "In Space" minigame)

- **Freddy in Space 1 lives inside FNaF World** — the world.exe dump holds
  the frames 37 "57 title", 38 "In Space" (8000x4800, 686 instances), 39
  "Game Over" and 43 "earned new character". So no extra pak is needed:
  the whole content is already in `fnafworld.pak`.
- The World module gained the screens SCR_INSPACE / SCR_INSPACE_TITLE and
  the level renderer: the art comes from the generated scene table
  (`FWorldSpaceScenes.h`, 4 frames / 287 instances), the world scale is the
  World's (800x480 -> 1280x720, x1.6/y1.5). Harness shots: fw_10_inspace_title,
  fw_11_inspace.
- The gameplay model is taken from the dump's events: the ship is "Active 2"
  with the sequence picked by the "gun power" counter (0/12..19), X fires
  ("shoot Active 2 speed 100", the shot1..shot9 sounds per gun level), and
  the camera is the "follow" object (it tracks "current level", with the
  vertical offsets 0/30/45). Implementing the gameplay is the next stage.

## v2.108 — two new games: Freddy in Space 2 and Fury's Rage (the port starts)

- **The ctfak no longer crashes on builds 292/293.** The cause:
  `chunkName()` returned nullptr for an unknown chunk id while the caller
  logged `std::string(...) + chunkName(id)` → strlen(nullptr) → SIGSEGV.
  Builds 292/293 (Freddy in Space 2, Fury's Rage) add a frame chunk the
  ctfak did not know. Unknown chunks are now named "Unknown chunk"; both
  games parse completely (FIS2: 15 frames, 5558 event groups, 4617
  sprites; Fury's Rage: 7 frames, 607 groups).
- **Pak names:** the RecompPack now maps "Freddy in Space 2" → `fis2.pak`
  (the digit heuristic used to produce `fnaf2.pak`) and "Fury's Rage" →
  `furysrage.pak`. Both packs are built: fis2 (4089 textures, 132 sounds,
  390 MB), furysrage (1016 textures, 70 sounds, 543 MB).
- **New scene-data generator** `tools/gen_scenes.py`: it turns a FrameLayout
  dump into a header with the art of every screen (image, draw origin = the
  instance point minus the hotspot, natural size, layer). Generated
  `FuryRageScenes.h` (7 frames, 183 instances) and `FIS2Scenes.h`
  (15 frames, 4617 instances).
- **Fury's Rage module** (a beat-'em-up): `FuryRageGame` (the dump's screen
  graph: start → title screen → character select → levels),
  `FuryRageRender` (the dump's art, the 1920x1080 window → 1280x720 at a 2/3
  scale), `FuryRageModule`, and the "fury_save" save (the c1/c2/c3 coins,
  "hard mode?", the character, the level) in Progress.
- **Freddy in Space 2 module** (a platformer): `FIS2Game` (disclaimer →
  level complete → title screen → stage select → the six levels),
  `FIS2Render` (the 720x480 window → a 1080x720 pillarbox, 100 px bars),
  `FIS2Module`, and the "fis2_save" save.
- Both modules are registered in AppRegistry (8 modules) and checked with the
  offline harness: fury_00_title/fury_01_character/fury_02_levels and
  fis2_00_title/fis2_01_stage/fis2_02_level.
- **Next milestone (not done):** the gameplay. Fury's Rage needs the
  beat-'em-up arena (the "levels" frame, 5920x5400, 153 instances, the
  camera, the fighters and the hits); FIS2 needs its six platformer levels
  (7200x4800, ~900 instances each, the physics, the jumps and the enemies).
  The static art is already ported; the event-positioned sprites and the
  game logic come next.

## v2.107 — re-checked the jumpscare -> Game Over transitions (all six games)

Checked against the dumps (TRANSITIONS.txt + the events + the object
animations):

| game | dump | port | was |
|---|---|---|---|
| FNAF1 | office -> frame 4 "died"; the scare lengths come from the animations (1.03/0.83/0.65 s) | same | OK |
| FNAF2 | "attack animation": 12-16 cells @ 40/50/60 fps = **0.39-0.54 s**, then the gameover frame (the dynamic jump) | 0.75 s | **fixed** |
| FNAF3 | "jumpscare": 41 cells @ 36 fps = 1.14 s; a gameover frame exists | 5 s (scare + stare + flash) | left as is (the alt[6] chain has no reader in the frame) |
| FNAF4 | the scare: 26 cells @ 30 fps = **0.87 s** -> the jump goes to the **title screen** (g204-207, g289/301/302). The level frame has NO jump to "game over": the blood frame 4 is reached from the extras/cutscenes/night-win/test/demo frames, i.e. it is the custom-night failure screen | 1.5 s -> the blood "game over" -> 7 s -> title | **fixed** |
| Sister Location | the gameplay frames -> frame 15 "game over" -> frame 14 "death" (the death router) | same | OK |
| FNaF World | overworld -> frame 6 "game over" (5 s, the "death" sample) | same | OK |

- **FNAF4**: after the scare the port now goes straight to the title screen
  (the dump: all ten level-frame jumps are static, eight of them to
  "titlescreen"), clearing shadow/save; the scare lasts 0.87 s (26 cells at
  30 fps).
- **FNAF2**: the scare duration now comes from the dump's per-attacker
  table ("being attacked by" ids 1..9, 12 -> sequences 12..21).

## v2.106 — FNAF3: the monitor feed is now the real animation cell

- **The port drew "two monitors" instead of one.** The renderer painted the
  bezel (img 75, the "monitor" object), the empty screen (img 104) and a
  small piece on top. But FNaF3Game::FeedImg returns the **animation
  SEQUENCE numbers** of the "camera screen" object (objInfo 105), while the
  renderer looked them up as **image handles** ("img_17" instead of "the
  cell of sequence 17") — so unrelated art showed up on the feed.
- The sequence is now resolved to its cell (the new
  FNaF3Game::ScreenCell table: seq 0 = img 104 the empty screen, seq
  12..61 = the camera views, all 825x650 apart from two tiny overlays
  seq 20/22). The cell fills the monitor's screen area (825x650 at
  228,58); the tiny overlays sit centred on it.
- Per the dump, the FNAF3 monitor is TWO objects in ONE frame (level,
  layer 0): "monitor" (objInfo 67, img 75, 873x679 — the bezel) and
  "camera screen" (objInfo 105, origin (-412,-324) — the screen whose
  sequence the g90-102 events switch per camera). Both are centred on the
  world origin; the HUD (buttons/plates) sits on layers 3-4.

## v2.105 — FNAF3: the office perspective pivot from the dump (it was over-twisted)

- **The FNAF3 office bend is authentic** — the level frame carries a
  "Perspective" extension object (objInfo 60 at (-8,-8), layer 2,
  PANORAMA/HORIZONTAL, zoom 150, object 1048x790) and the ctfak applies it
  in its own dump render ("Perspective applied after layer 2"). It is not
  "on triggers": it is a constant layer effect, and the reaction to LT/RT
  (the pan) comes from the layer scrolling while the bend stays anchored
  to the screen — the original does the same.
- **But the port bent it off-centre.** The pivot is orgY + objH/2 =
  -8 + 790/2 = **387**, while the port used **355** — FNAF1's value
  (-22 + 754/2) copied over by mistake. The vertical compression was
  therefore asymmetric (the top pulled harder than the bottom), which made
  the office look over-twisted, especially while panning with the
  triggers. Fixed to 387 (FNAF1's 355 and FNAF2's 384 were already right,
  verified against the dumps).
- The bend formula itself matches the ctfak sign for sign
  (fB = 1 - zoom/objH; fC = 1 + (fB-1)*curve*(u-0.5)^2) - only the pivot
  differed. The monitor view stays on the UI layer: it is drawn OUTSIDE the
  office's perspective capture, so the feed is flat and only the room
  bends.
- **Where the original renders the monitors (dump facts):** in the SAME
  frame as the office (frame 3 "Frame 1"), on **layer 0** - the object
  "camera screen" (objInfo 105, origin (-412,-324)) switches its animation
  sequence to the selected camera's cells (events g90-102 set the sequence;
  seq 0 = img 104 the empty screen, seq 12..61 = the camera views), and
  the bezel is the "monitor" object (objInfo 67, img 75, 873x679). The HUD
  (cam buttons, plates) sits on layers 3-4, and the "Perspective" object
  on layer 2. So per the dump the feed is under the perspective and bends
  with the room; the port keeps it flat (UI layer) by request.

## v2.104 — FNAF2/3/4: 4:3 restored (pillarbox) — the "crooked" camera menu

- **Why the FNAF2 camera menu looked crooked — the 4:3 stretch.** The
  original (and the dump) window is 1024x768, and the port stretched it to
  1280x720 (X 1.25 / Y 0.9375): every sprite was 33% too wide, the cam
  buttons (60x40 in the dump) came out wider than tall and the map panel was
  squashed. The Xbox 360 pillarboxes 4:3 games with 160 px bars — now the
  port does the same: a uniform 0.9375 scale plus the bars. FNAF2, FNAF3 and
  FNAF4 are affected (all three have a 1024x768 window).
- The perspective pass (FNAF2 "dream", FNAF3 office) warps the CAPTURE in
  screen space, so the room is drawn with the old stretch while the capture
  is live and the bars are painted after the warp — otherwise the bend
  would sample the wrong region.
- The bars are drawn at the end of every screen (DrawBars) — 18 FNAF2, 21
  FNAF3 and 16 FNAF4 screens; verified with the harness: 75 frames, clean
  bars, and the FNAF3 vent map still sits exactly where it was (offset 0).

## v2.103 — a position audit of the port against the dumps (FNAF2 → FNAF4)

- **New check method**: every port draw is compared against the FrameLayout
  dump (image + position, where `left/top` = the instance point minus the
  image hotspot). It found a whole series of mismatches of one kind — the
  port drew at the INSTANCE point instead of the image origin, so the art
  was shifted by the hotspot.
- **FNAF2**: the map panel (img_2) and the 12 cam buttons (img_16/17) moved
  to their real spots — the map was (182,152) px off, the buttons (30,20) px;
  the "Game Over" plate (img_228) was 244 px off; the Halloween pumpkin
  (img_503) by (80,74) px; the title footer plate (img_294) by 5 px.
- **FNAF3**: Shadow Freddy no longer replaces a camera feed — in the dump it
  is the office object "shadow freddy" (img_290, 273x545 @ left -1, top 226,
  layer 1), visible when its alterable rolls 1 (group 613 hides it when
  alt0 != 1, group 617 shows it when alt0 == 1). The port painted the
  monitor-FLIP cells (59..63, the "flip in"/"flip out" animations) over cams
  2/10 instead. Plus the end-screen plate (img_505) is now dump-correct.
- **FNAF4**: the "DOOR WARNING" plate (img_1175) was (200,94) px off, the
  tutorial plate (img_1183) 5 px off, and the Plushtrap sprite in the
  minigame (img_849) by (15,15) px.
- Known deviations (recorded): Sister Location's rooms are drawn without the
  perspective pass (dump: zoom 300, 1280x720 layer, curve 4) and without the
  room animation (16 cells, 50 fps) — deferred, it needs the layer wrapped
  in a scene capture; FNAF3 still has no monitor-flip animation (10 frames
  at 1/50 s).

## v2.102 — FNaF World: performance + graphics; FNAF2: buttons and flashlight

- **Performance: the pak texture lookup is now O(1).** FindTexture was a
  linear strcmp scan over the whole pak table (7660 textures in FNaF World),
  and the World renderer calls it for EVERY visible sprite every frame (the
  trees/rocks/walls come in long runs) — that was the frame-time hog. The
  pak now builds a name hash table (FNV-1a, open addressing) at load time.
  FNaFWorldRender additionally caches "image id -> texture", so the pak
  call and the "img_%d" formatting left the frame entirely.
- **World graphics: the ground is back.** The "overworld" frame holds 701
  quick backdrops (the ground, paths, water, flowers); the first map
  generator could not resolve their images and wrote the 65535 "no image"
  marker, so the port drew a flat fill. The image and size now come from
  the JSON export, and Fusion tiles the seamless tile over the backdrop
  rect (verified: the edge differences are as small as the interior ones) —
  the tiles are drawn as a grid with POINT sampling.
- **World graphics: the 632 backdrops are drawn at their own rect size**
  (img_2409 "tree" is 46x50, not the texture's size), and the order inside
  a layer is Fusion's: backdrop -> quick backdrop -> sprite. The frame's
  instance order mixed all three kinds.
- **World graphics: the 242 invisible objects are gone** (VisibleAtStart =
  false — the magenta editor placeholders "+2", "+ 5" and friends). The CTF
  editor draws them in magenta; the game never shows them.
- **World graphics: layers 0-2 are drawn** (ground, scenery, decor). Layers
  3-10 are the party/boss UI, which this port does not implement — they
  would only put stray buttons all over the map.
- The map generator now lives in the repo: tools/gen_fwmap2.py.
- **FNAF2: the monitor buttons no longer slide with the office.** In the
  dump they are layer-4 (screen-fixed) objects: "flip mask button" img_119
  (left 3, top 706) and "flip panel button" img_95 (left 489, top 705). The
  port drew them through DrawWorld(..., pan), i.e. shifted with the room
  panorama; they are now drawn at fixed screen coordinates (verified: the
  same pixels at pan 0 and pan 300).
- **FNAF2: the flashlight no longer "draws another office on top".** The
  lit scene (Active 16, animation cell 36 -> img_123) is the SAME 1600x768
  panorama with the hall lit, so it has to scroll with the room. The port
  drew it un-panned, so the panorama's left edge showed up — "another
  office". The scene now goes through DrawWorld with the same pan
  (verified: it matches img_123 cropped at the pan — diff 3.1 against 15.7
  for the un-panned variant).

## v2.101 — CTFAK: Y compare + alterable operand; the rest of the games audited

- **(2,-16) is the Y-position compare** (the mirror of the already supported
  (2,-17)=X). Evidence from the dumps: FNAF3's "hitbox" compares its Y with
  the player's Y +/- 384 (a vertical tolerance around the player), "top jaw"
  tests Y 0/-710, the blueprint-mode "scroll" tests the Y band 540..1620 and
  the FNaF World "man" 200..600.
- The expression operand **`Object(info=N, list=I, num=80)`** (the object's
  alterable value I) is now evaluated: 3867 references in the dumps, among
  them FNAF4's AI formula `Object(info=56, list=0, num=80)` (the AI level).
  The other object slots (81/82/1/11/...) are unproven and fail closed.
- The dumps of all eight games (FNAF1/2/3/4, SL, World, UCN, FFPS) were
  regenerated: every "unsupported expression operand" note is gone and both
  (2,-16) and (2,-4) resolve everywhere. Tests: +2 (Y compare, alterable
  operand) — 76/76, ctest ✓.
- **Objective art audit of the remaining games.** For every port screen the
  check is whether its images belong to the matching dump frame (the per-frame
  image sets were rebuilt from the JSON export, animation cells included):
  FNAF1, FNAF2, FNAF3 and Sister Location are clean; FNaF World's map is
  generated from the "overworld" frame (2207 instances) with no stray assets;
  FNAF4 was the only game with a wrong base (img 4, fixed in v2.100) — and
  img_4 belongs to no animation of any FNAF4 object (checked across the 405
  objects of the JSON export).
- Still unsupported (fail closed, evidence needed): (2,-32), (2,-23), (2,-7),
  (2,-22), (2,-8), (2,-3), (2,-1) and the Counter condition (7,-4).

## v2.100 — FNAF4: dump-correct bedroom base + honest collision in CTFAK

- **Port: the bedroom base image is img 16, not img 4.** The audit of all
  19 FNAF4 FrameLayout dumps showed img_4 is referenced by NO object in any
  frame (an orphaned asset, the brighter closet-spotlight variant). The only
  static room object is objInfo 60 "Active" — img_16 1300x768 at (1,1),
  layer 0 — the dim bedroom of the real game. The lit states are separate
  runtime layers: "on4" (img 547, the closet light, group 215) and "off4"
  (img 539, the turn-to-bed blackout, groups 209-212). RenderBedroom now
  draws img 16 (harness: f4_02_bedroom shows the dim room with the fan,
  dressers and toys).
- **Port: the flashlight edge re-arms in StartMinigame.** m_ptFlashPrev was
  not reset when a minigame started — restarting while the light was held
  swallowed the first press: viewState never became 1 and the lit pose
  (img 879/1225) never showed. The harness frames f4_mg_plush_chair /
  f4_mg_plush_light / f4_mg_bb_light now show PlushTrap on the chair under
  the spotlight and BB in the hallway — matching the original.
- **Harness: bedroom pans and lit snapshots.** f4_02_bedroom_left/right
  (pan 0/276 — the edges of the 1300-wide world at a 1024 viewport) and
  three lit minigame frames were added to RunFNaF4 for regression.
- **CTFAK: (2,-4) = "collision with object", now evaluated honestly.** The
  condition used to fall through as unsupported (56 FNAF4 level groups
  skipped because of it; 67 skipped total). Evidence: the parameter is a
  zone object — FNAF4 builds its whole position system on it ("plushtrap"
  collides with "in chair"/"hall stage N"; FNAF2 "your view" collides with
  "paper pals" as the camera-visibility test). The serialized first tick
  HAS positions, so the evaluator now computes a real AABB overlap from the
  instance x/y plus the start image's size/hotspot (the same anchor the
  renderer draws at). Overlap selects; no overlap is false (negated —
  true). FNAF4 level: executed 44→54, skipped 67→11, every (2,-4)
  resolved; the FNAF2 office and FNAF3 dumps were regenerated — no (2,-4)
  left anywhere.
- Tests: 3 new collision tests (overlap / no overlap / negated) — 74/74.

## v2.99 — port: Mangle no longer hangs in the FNAF2 office

- **Removed the unconditional DrawWorld(218) from RenderOffice** ("Active
  20" was mislabeled a "wall piece"). The frame-runtime audit proved img_218
  is Mangle's CAM-FEED sprite: dump group 372 hides it while viewing==0 and
  groups 373-377 show it only with the monitor up and Mangle at the viewed
  cam. RenderOffice runs ONLY with viewing==0, so the sprite must never
  draw there. The night-start office now matches the real game: the desk
  with the toys, the fan, the buttons — no Mangle overhead (verified with
  the offline harness, frame f2_03_office_down).
- The office Mangle remains on the v2.66 mechanism (GetMangleOfficeView,
  the 217/219/78 hanging frames) — she appears only when Mangle actually
  enters the office.
- Harness: added the f2_03_office_down frame (the monitor-down office) for
  regression checks. The monitor feed is untouched — its characters come
  through the scene selector's images.
- **FNAF3: the monitor's vent map brought to the original.** The vent page's
  background = img 626 (the blue vent maze — the second frame of the "map"
  object's seq 12 pair; the port drew the room map 532 on both pages). The
  CAM 11-15 plates = the dump's imgs 613/614/617/619/621. The seal
  indicators: img 609 is a GRAY bar the game tints — the port now tints it
  green (open) / red (sealed) instead of white/blue. The vent-entrance
  pointers = the arrow imgs 93-96 (17 instances, the positions from
  FrameLayout/frame_3_Frame 1.txt). The "Seal Vent" plate (img 80) moved to
  the left edge (it clipped at the screen border), and the dump's own hint
  text "To seal a vent, double-click the vent cam button." added (the port
  font stands in for the TTF). The page toggle: RB or select "Map Toggle" +
  A (existed before — now visible).

## v2.98 — CTFAK: first-tick input/timer/speaker conditions

- **(2,-2) = "animation N has finished playing", NOT "animation == N".** The
  old reading evaluated TRUE whenever the start animation matched the compared
  value, wrongly firing mid-game UI chains at tick 0. Proof from FNAF2: office
  group 149 ("flip animation" finished frame 0 -> act #24 + restore the last
  camera) fired at tick 0 under the old reading (the flip object's start frame
  is 0) and set viewing=9, so group 372 (viewing==0 -> hide) never hid
  **Mangle** in the office. FNAF1 confirms: the door chains "finished closing
  (12) -> animation 13 (closed)". After the fix Mangle is no longer in the
  FNAF2 office at runtime ✓.
- **Side effect — the honest serialized frame of the UI chains.** The bogus
  act #24 calls used to push the flip/mask/blip objects' animations out of
  range ("no frame-start image" -> object skipped), which painted the FNAF2
  office bright. Now the chains do not fire and the objects draw their
  serialized frame: "flip animation" = img 114 (a near-black office frame
  with the desk strip), the mask/monitor buttons are visible — the true
  first-tick state before the flip animation plays. 23 frames changed versus
  the morning run (FNaF World 10, FNAF3 10, Pizzeria 3) — Mangle's Quest now
  shows the level's green slabs.
- **Graphics audit of the other games + the "idle placeholder" rule.** The
  key-screen sweep found an error class: animation-chain objects serialized
  with a SOLID placeholder frame (FNAF4's black attack states, flash covers)
  blanked whole screens. The rule: a (2,-2) chain subject whose resolved
  frame is solid is not drawn and lands in the report ("animation-chain
  object ... idle at first tick"). FNAF4's bedroom lost 5 such overlays
  (bonnie bedroom attack, cupcake attack, freddy bedroom attack, fredbear
  scare, closetcreak), FNAF3's "end" 1.
- **Diagnosed, next rounds:** the dark first ticks of the FNAF2 office (the
  flip frame before it plays) and the FNAF4 bedroom (the dark overlays at
  their pan-state positions) — these are the PRE-FADE states; a settle-pass
  model is needed. The UCN roster is covered by the Active 5/6 pair (img
  143, alpha 255 and 0) — contradictory polarity, needs the transition
  model. The FNAF3 office panel/menu belong to the same family.

- **Unsupported-event audit across all dumps.** Aggregating the Frame
  Runtime Renderer reports for all 8 games showed the top unsupported
  conditions: Mouse&Keyboard (-6,-1/-2/-4/-5/-7/-8), Timer (-4,-7/-8),
  Player (-7,-2/-4), Speaker (-2,-1) and the Active ones
  (2,-4)/(2,-32)/...
- **Input/timer/audio-state conditions are now deterministic at the first
  tick.** No key is pressed, the mouse is not over anything, no timer
  interval has elapsed, and a visual renderer tracks no audio state — the
  faithful answer is FALSE, TRUE when negated (NOT). Pairs identified from
  real dump parameters: "key pressed/released", "click on object/background",
  "mouse over object", "after/every N" (the "timer N + value 0" parameters),
  "player control", "sample playing". Fail-closed is preserved: the pairs
  come from a table, nothing is guessed.
- **Result over the same 7 games (233 frames):** skipped unsupported
  5912 -> 3241 (−45%), groups false 10059 -> 12684 (+2625 — correctly
  evaluated false), groups executed 1864 -> 1910 (+46 — groups with
  negated input conditions, which are true at the first tick). Of the 233
  PNGs exactly one changed — the FNaF World overworld: the map's init
  groups ("NOT key released", "NOT moving") now execute and remove the
  stray sprite from the map center.
- The remainder stays deliberately unsupported (fail-closed): Active
  (2,-4) — object collision/overlap (1413 groups — a static bbox test
  could wrongly flip group execution), (2,-32)/(2,-23)/(2,-7)/(2,-22)/
  (2,-34)/(2,-16), Counter (7,-4). The reports name their exact IDs.
- Tests: 68/68 (+5 new — input false/negated-true, timers, speaker/player).
  The FNAF1 dump is from the previous run (its source exe is absent from
  the workspace).

## v2.97 — SMC Ring of Light: battery divisions and the jumpscare red ring

- **The ring divisions ARE the battery, plus a color gradient.** The four
  Ring of Light quadrants mirror "Power left: NN%" and drain left-to-right,
  and since the SMC mixes red+green = yellow/orange, the ring also SHIFTS
  COLOR as the night drains: 4 green >75%, 3 green >50%, 2 orange >25%,
  1 orange 21..25%, 1 red 1..20%, dark at 0% together with the office.
- **The WHOLE ring goes RED on a jumpscare** — for the full scream;
  OnGameOver (right after the scare ends) and OnNightComplete (6 AM)
  restore the dashboard default.
- **The ring now MIRRORS THE GAME STATE (fix for "one-shot sends never
  show").** The tick loop re-asserts the ring EVERY FRAME from the state:
  JUMPSCARE = solid red from the scare's first frame (onJumpscare kicks it
  in the same logic tick), POWER_OUT = dark, 6 AM / Game Over / menus =
  dashboard default. The dedup byte inside RoL makes unchanged re-asserts
  free for the SMBus, and a swallowed one-shot send can no longer leave the
  ring stale.
- **The ring is handed back to the system on close.** `XLaunchNewImage`
  kills the process without the CRT shutdown, so `ExitToDashboard()` clears
  the ring BEFORE the image switch; CRT-managed exits (return from main,
  the deliberate exit(0)) restore through an `atexit` handler.
- **Guide = exit with the ring handed back.** The GUIDE button is a plain
  XInput edge on this build (v2.77): its handler calls `ExitToDashboard()`,
  which returns the ring BEFORE `XLaunchNewImage`. Kernel notifications
  (XN_SYS_UI / `XNotifyGetLast`) were not needed — that export lives in
  xam.xex and is absent from xboxkrnl.lib (LNK2019); the in-app handler
  covers the same exit path.
- **Lightshow's SMC code taken WHOLESALE.** `SMC.h` is vendored
  byte-for-byte from the Lightshow project (Derf, ConsoleMods.org;
  CC0 license, credits free60.org/SMC, tmbinc and landaire), and the four
  functions (`PrepareBuffers/SetPowerLED/SetSolidRing/SetLEDs`) are copied
  verbatim from Lightshow-boot.cpp — sends go through `HalSendSMCMessage`
  (xboxkrnl.lib) and the same `New_SMC_State[4]` globals. RoL adds only
  the dedup byte, the 100 ms throttle window and the game-facing API.
- **Boot ring self-test** — the decisive diagnostic: right after InitD3D
  the ring cycles GREEN -> ORANGE -> RED -> dark with the same Sleep()
  pattern Lightshow uses. If the ring shows this, the SMC path works in
  this XEX and any missing in-game effect is game-logic timing; if not,
  the path is dead in the XEX itself and no game hook can fix it. Every
  real write is printed to the on-screen debug console ("RoL send
  0x99 <byte>").
- **Known hardware limitation: Phat consoles only.** Ring of Light quadrant
  control through SMC message 0x99 works on Phat models (Falcon/Jasper);
  on Slim (Trinity/Corona) the SMC is a different generation and this
  command does not drive the quadrants — the ring simply stays in its
  system state (verified on hardware). If the boot self-test on a Slim
  does not show the green/orange/red cycle, that is expected model
  behavior, not a bug.
- **SMC etiquette:** every call is a synchronous SMBus transaction, so the
  module caches the packed byte, sends only on a CHANGE, and at most ~10 Hz
  (a change inside the 100 ms guard window parks until `rol::Tick` in the
  main loop). OnPowerUpdate ticks 60x/s — the bus never floods. The center
  power LED is not touched by the hooks.
- Hooks live only in the FNAF1 callbacks (onPowerUpdate/onPowerOut/
  onJumpscare/onGameOver/onNightComplete); other modules leave the ring
  alone.

## v2.96 — CTFAK frame-start event evaluator

- `Frame Runtime Renderer` now evaluates **Start of Frame / always event
  groups** once before drawing, so it renders the first-tick CTF state rather
  than the serialized editor layout. Supported state: counters (including the
  newly preserved serialized initial/min/max), per-instance alterables,
  show/hide, relative/absolute position, animation selection and event-set
  alpha coefficients.
- Added a small expression evaluator for real dump tokens: constants, global
  values, object alterables, parentheses, addition (`op 2`) and multiplication
  (`op 8`). Unknown operators/operands fail closed.
- Event conditions are evaluated per instance. Supported: Start of Frame,
  always-family, counter compare, alterable compare, animation compare, X
  compare, visible check, compare-two-expressions, and NOT selection. Unsupported
  timer/input/collision/action groups do not partially modify state; the report
  names the exact condition/action IDs.
- Audio, INI storage and frame-navigation actions are intentionally no-ops for
  a visual renderer and are listed separately. Timer ticks, movement, scroll,
  input and custom HWA shaders remain out of scope.
- Reports now show groups executed, groups false at the first tick, groups
  skipped unsupported and counters initialized. JSON export includes counter
  initial/min/max.
- Verified: 63/63 CTFAK tests pass. FNAF1 office/title now apply event
  visibility (52 office sprites instead of 80; the title hides 6th-night/star
  state for a fresh save), FNAF2/FNAF3/SL render with event state, and all
  PNGs remain runtime-sized viewports.
- **Restored the v2.71 FNAF1 mixing behavior.** Commit `7bb8190`
  (v2.90/v2.91) added channel pan and began calling `SetOutputMatrix` on
  every FNAF1 voice; later commits corrected the signature/dimensions but
  still sent a unity matrix. v2.71 did not call it at all. Play now skips the
  matrix when the channel pan is zero, restoring XAudio2's proven default
  mapping for FNAF1 PCM. Explicit pan remains for SL and other modules;
  decoded stereo uses its real channel count only when a pan is actually set.
- Build cleanup: fixed the v2.96 `matrixChannels` scope error, guarded the
  remaining nothrow sound-buffer allocation, and disabled PREfast analysis in
  the regular Debug/Release Xbox 360 builds. The dedicated CodeAnalysis
  configuration still runs it; ordinary Release builds no longer drown in
  analyzer diagnostics for vendored dr_libs and pre-existing code.
- **Removed the background office rumble.** There was no literal "fan rumble"
  in the code — what read as fan/ambience vibration was the v2.37 faint
  LF pulses on Freddy's move/laugh (`RumbleKick(13000, 0, 0.2f)`) layered over
  the continuous office hum. Both calls are removed: Freddy's steps and laugh
  are audio-only now. Intentional rumble is preserved: jumpscare, power-out,
  door close, Foxy door bang and the nose honk.

## v2.95 — audio-name compatibility, SL fixes and the in-process CTFAK tools

- **Sister Location sound calls were wrong.** A manifest/dump audit found 11
  names that did not exist in the pak: `snd_elevator clank`, `snd_patter`,
  `snd_ballora box`, `snd_Bidy`, `snd_Ballora static`, `snd_hub hum`,
  `snd_tv show`, `snd_select3`, `snd_scream op1-1` and `snd_girl line3/4`.
  They now use the original dump sample names (`snd_clankv2`,
  `snd_crawl_patter2/3`, `snd_Ballora_gallery`, `snd_Bidy01`,
  `snd_statichum4`, `snd_Dark amb v4`, `snd_Dramatic soap operaB`,
  `snd_blip`, `snd_scream op5-2`, `snd_line_3/4`). The full SL line-level
  audit is 0 missing; FNAF2/3/4/World audits were already 0. No pak rebuild
  is needed.
- **Raw sound names work everywhere.** `AudioSystem` now tries `name` and then
  the canonical `snd_<name>` alias for Play, Stop and IsPlaying. This fixes
  FNaF World's raw event names (`Title screen theme...`, `Cartoon_Pop_01/02`,
  `CARTOON_POP_DOUB_40013706`, `travel1B`) and FNAF4's `distortion` without
  rewriting every module call.
- **The proven FNAF1 PCM path is restored exactly.** Normalized PCM again
  uses the legacy one-source-channel-to-stereo output matrix, including on
  later pan changes. The real source-channel matrix is used only by the new
  dr_mp3/dr_wav decoded path. The FNAF1 bank's byte-order vote is still
  correct (0 BE / 48 LE), and `ColdPresc B`, `BallastHumMedium2` and
  `Buzz_Fan_Florescent2` match their source WAVs.
- **CTFAK no longer launches external audio tools.** `popen/pclose`,
  temporary decoder files, ffmpeg and sox are gone (this also fixes the
  MSVC `C3861: popen` build). `AudioDecoder` keeps in-process RIFF/WAVE
  parsing and MP3 sniffing; MP3 blobs are intentionally retained for the
  game runtime, and unsupported formats fail closed.
- **New separate `Frame Runtime Renderer` tool.** It renders the runtime
  viewport (`windowWidth/windowHeight`), honors layer/object visibility and
  initial movement direction, applies CTF's inverse transparency coefficient
  (`0 = opaque`, `255 = invisible`), and reports text/TTF and non-panorama
  HWA cases instead of drawing editor grid/debug labels. Perspective reads
  its 28-byte EDATA; only PANORAMA/HORIZONTAL (`effect=0`, `direction=0`)
  is applied with the original width/height/zoom. All 290 frames across the
  eight games render with matching PNG dimensions; 25 supported Perspective
  passes and 18 unsupported modes are explicitly reported.
- The runtime version banner is now v2.95. CTFAK unit tests pass 51/51.
  Console listening tests remain the final device-side validation.

## v2.94 — Scott Vision (Experimental) in the FNAF1 DEV menu

- Added **Scott Vision (Experimental): Deuteranomaly** as the 12th DEV-menu
  entry. D-pad Left/Right adjusts the strength in 5% steps from 0 to 100%;
  the default is 0 and the value is session-only (no save-format change).
- The filter is a full-screen post-process, not a per-sprite tint:
  `SpriteBatch::ApplyDeuteranomaly()` resolves the completed back buffer into
  the existing perspective scratch texture and draws it through the standard
  Deuteranomaly RGB matrix. It therefore runs after perspective, alpha-blended
  overlays, HUD, fades, console and the DEV menu itself. No extra render
  target is allocated; 0% bypasses the pass completely.
- The setting is gated to FNAF1 and has no effect on the other modules.
  Numeric matrix checks and static project checks are done; the XDK build and
  visual console/Xenia check remain device-side validation.

## v2.93 — single-header dr_mp3/dr_wav decoding inside the game

- The requested upstream `dr_mp3.h` and `dr_wav.h` are vendored under
  `include/third_party/`; `src/AudioDecoders.cpp` is their only
  implementation TU and disables stdio/wchar file APIs. No decoder was
  added to ctfak-cpp.
- `AudioSystem::PlayInternal()` now decodes a `fmt=2` memory blob to PCM16
  and submits that PCM to XAudio2. The voice slot owns the allocation until
  Stop/Flush/DestroyVoice; create/submit/start failures free it too. The
  output matrix now uses the real mono/stereo source channel count.
- Recomp Pack keeps MP3 sources byte-for-byte instead of inflating them via
  ffmpeg. Current paks are v1 again: complete WAVs carry their own
  rate/channels/bit depth, so the v2 `bits` experiment is unnecessary.
  Ogg still converts at pack time. FNaF 1 and its eager PCM path were not
  changed or rebuilt.
- Rebuilt FNaF World (83 runtime MP3, 416.4 MiB), Sister Location (214,
  1450.6 MiB), FFPS (186, 844.9 MiB) and UCN (250, 468.1 MiB). All four
  pass `verify_pak.py`: 1257/1257 sounds and every texture table/blob size
  checked. The exact in-game adapter decoded all 733 retained MP3 blobs and
  all 863 MP3 source files in those dump folders without failures; dr_wav
  matched ffmpeg exactly on FNaF 2's 8-bit 8000 Hz `call 1b`. XDK/console
  playback still needs the on-device build and listening test.

## v2.92 — every bank sound actually plays: pak v2 (bit depth) + MP3/OGG decoded at pack time

- **FNaF 2's phone calls decode correctly now.** The "wrong audio on
  calls" was the pak losing the bit depth: every shipped pak was v1 (no
  `bits` word), so the loader played the 8-bit 8000 Hz call WAVs
  (`call 1b..6b`, `buzzlight`, `elec garble`, `metalwalk1-3`,
  `ventwalk1`, `walk1-5`, `windup2`) as 16-bit — pure noise. Two bugs
  stacked: the packer wrote v2 headers but computed the name-pool offset
  with the v1 entry size (the pool shifted, every name garbage), and the
  loader never stored the version it read (`(void)version`), so even a
  correct v2 pak parsed with a shifted table. Both fixed; paks rebuilt
  as real v2 and `tools/verify_pak.py` parses the table the way the
  loader does (it caught both). fnaf1.pak stays v1 on purpose — its one
  8-bit sound is caught by the name+size fallback.
- **Every MP3 in the other games' banks is decoded at pack time.** The
  360's XAudio2 2.x has no MP3 decoder, so 214 SL + 83 FNaF World + 186
  FFPS + 250 UCN sounds used to ship as `fmt=2` passthrough and stay
  silent — and 184 of SL's "wav" files were headerless MP3s the
  extension sniffer misnamed. New `ctfak-cpp/src/util/AudioDecoder.*`:
  the sniffer detects MP3 by ID3 OR a raw MPEG frame sync; WAV is parsed
  in-process (8-bit expanded to 16-bit); MP3/OGG are decoded through the
  platform's own media tool (ffmpeg, then sox) invoked as a separate
  process — **no third-party decoder code in the repository**, and the
  PCM is the reference decoder's own output. **Nothing is resampled**:
  the 8000 Hz calls keep their original rate (resampling would only add
  artefacts). Whatever cannot be decoded stays a passthrough and is
  skipped in silence.
- **The runtime refuses non-PCM instead of mixing it.** Both
  `NormalizeSounds()` (eager) and `NormalizeOne()` (streaming) now mark
  every `pakFmt != 0` blob `format = 1` — in a v1 pak a passthrough blob
  used to fall through to XAudio2 as raw PCM (a loud burst of noise, not
  silence). The broken XMA playback branch is deleted (no encoder exists
  for it and its WAVEFORMATEX was never a valid `XMA2WAVEFORMAT`).
- All seven rebuilt paks pass `tools/verify_pak.py` (every sound PCM16,
  1-2 ch, 3-96 kHz; per-sound payload compared against the source WAV
  data chunk or a fresh ffmpeg decode of the source MP3 — bit-identical).
  Passthrough left: **0** everywhere. Pak sizes grew where MP3s lived
  (SL 1773 MB, FFPS 1090, UCN 834, FNaF World 716) — the price of the
  console having no MP3 decoder. Details: `docs/AUDIO.md` §v2.91,
  `docs/pak_format.md` (v2 layout + fmt values).
- **FNAF2/FNAF3 stream now (the real-HW OOM the first console test
  hit).** Eager FNAF2 held a 245.8 MB resident pak blob plus 804 D3D
  textures (208 MB) in the same 512 MB UMA pool — ~454 MB, and the old
  241.8 MB pak had already fit at ~450; the +4.8 MB of expanded 8-bit
  sounds tipped it into `std::bad_alloc` at module load (the console
  log's Illegal Instruction storm was the uncaught throw afterwards).
  FNAF2 and FNAF3 now set `PrefersStreaming()` like FNAF4/SL: only the
  tables stay resident (~38 KB), blobs are read on first
  FindTexture/FindSound. FNAF1 keeps its eager v1 pak (untouched). An
  OOM inside the loader is also caught now — it shows the pak error
  screen instead of taking the process down.

## v2.91 — full-gameplay wave: SL finale + FNAF World overworld/battle + F3/F4 dump fixes

- **SL is finishable.** The save no longer self-destructs at module load
  (`SLModule::Load` applied the save BEFORE `ResetToTitle`, which clobbered
  current/beat1/beat3/keycard — Continue always started night 1; the F2/3/4
  order fix applies). The Ballora pan is real now (`AudioSystem::SetChannelPan`
  through the XAudio2 output matrix, Clickteam -100..100 -> -1..1; the hook was
  a no-op). Extras unlock (beat1) fires on the night-5 win. The finale chain is
  in, per the dump's TRANSITIONS.txt: Girl Voice plays all six `line_N` voices
  (900 ms apart) and routes night 4 -> frame 17 intro -> P&S, night 5+ -> frame
  19 "Parts and Service 2"; the PS2 task's exit jumps the death-router hop to
  the **Final Encounter** (frame 27): the hour hand (60 s/hour), Ennard's
  approach rolls (hide on the cue, A-hold, or die), hour 6 = `B_final_16` +
  the beat3 INI write -> Baby's Room -> win night -> tv show -> red fade ->
  bathroom -> **credits** (the real ending). The custom night (frames 29-35)
  is playable: ten AI levels 0..20 (the dump's Diff counters), the office with
  three defended lanes (Ballora LB / F.Foxy RB / Lolbit Y toggles), death ->
  its own screen (31 -> 32), the first win plays the 8-bit cutscene (33 -> 34),
  the third routes the Final Cutscene (33 -> 35) with the star flag. Text
  overlays carry the new screens until their frame art is wired.
- **FNAF World plays.** The overworld is the exe's frame 5: a generated
  `FNaFWorldMap.h` (all 2207 instances painter-sorted, a 120x80 collision grid
  RLE'd from name-classified solids, the 28 coin chests at the exe's
  "spawn chest" positions), axis-separated 4-corner movement (the C-Edition
  semantics), the camera window clamped to 6000x4000, zone grounds swapped
  per area (Hills grass 2383 / Woods pond 4312 / Dusting snow 3454 / Lilygear
  water 2693 / Mine stone 2713 — the exe's camera-attached "background N"
  family, NOT map scenery), coin chests pay faz-tokens, wild-area encounters
   The exe's file setup (frame 3) is wired between the title and the
   world: stage 0 — the three slot plates with "Name: X : Level: N"
   summaries (the port's single backing save reads as slot 1; labeled),
   stage 1 — new game / continue, stage 2 — the YES/NO confirm; YES
   commits (new game wipes, continue re-places at the save) into the
   overworld. Defeat now runs the exe's game over (frame 6): the "death"
   sample, the img 3405 plate, 5 s -> title.
  trigger the battle, Y = the battle test. The battle (Battle_Rework
  semantics): 5 s cooldowns + the enemy stagger, A strikes the ready member,
  random-target AI, HP bars, graves, floating damage, victory pays tokens,
  defeat returns to the title. Freddy/Bonnie/Chica/Foxy walk tables come from
  the exe's `character` object (one front-facing 11-frame anim per character).
- **F3 gaps closed against the dump.** The cam-08 BB toy DOUBLE-click goes to
  frame 15 "demo end" (Group 702; the screen was missing entirely — 26/26 dump
  frames now covered): the "THANKS FOR PLAYING THE DEMO!" banner (img 46),
  `Desolate_Underworld2` loop, 10 s / click -> title. The BB minigame's entry
  moved to its only dump route — the gameover rare roll (frame 6 groups 6/7;
  the port sent that roll to the rare-2 poster, whose real route is the
  next-day roll).
- **F4's dead screen lives.** The shadow nights (extras row 5, beat 6) now
  route a catch to frame 15 "nightmare jumpscare" (level Group 432): the
  `distortion` loop, 5 s, then frame 11 "load extras" (was: the title), and
  the shadow flag clears.
- **F2's "You Failed" fires** — achievement slot 9 unlocks on every
  `DispatchAttack` (the single jumpscare choke point).
- **The offline harness grew a FNAF World driver** (splash/title/world walk/
  battle shots) and the F2 driver raises the monitor explicitly (the AD's
  auto-advance consumed the office A; the monitor/cam-11 shots never fired).
  A `ProgressStub.cpp` keeps the drivers XDK-free. Sweep verified through the
  port's own renderers: F1 office (door buttons), F2 office/CAM 11 music box,
  F3 office/monitor/minigames, F4 bedroom, SL hub/rooms, FW title/world/battle.
- Files: `src/SLGame.cpp` + `include/SLGame.h`, `src/SLRender.cpp` +
  `include/SLRender.h`, `src/AppModules.cpp`, `src/FNaFWorldGame.cpp` +
  `include/FNaFWorldGame.h`, `src/FNaFWorldRender.cpp` +
  `include/FNaFWorldRender.h`, **new generated `include/FNaFWorldMap.h`**
  (add it to the .vcxproj by hand — ClInclude), `src/FNaF2Game.cpp`,
  `src/FNaF3Game.cpp` + `include/FNaF3Game.h`, `src/FNaF3Render.cpp` +
  `include/FNaF3Render.h`, `src/FNaF4Game.cpp`, `src/AudioSystem.cpp` +
  `include/AudioSystem.h`, `src/main.cpp` (banners v2.91),
  `tools/offline/main_offline.cpp`, `tools/offline/stubs/ProgressStub.cpp`.

---

## v2.81 — async room sounds for SL + the Russian achievement translation

- **Room sounds no longer stall the render.** After v2.78 the room TEXTURES
  streamed in the background, but sounds were read synchronously on the
  first `FindSound` (a room loop = a multi-MB mp3 blob read mid-frame).
  Now: ctfak collects per-frame sound sets from the parsed event program
  (`Parameter::Kind::Sample`, conditions and actions alike; 122 common
  sounds, all 36 SL frames carry a set) and **re-groups the sound blobs
  themselves** with the same COMMON→frame-runs scheme;
  `asset_mapping_sisterlocation.hpp` gained `frameSounds[]` (pak indices),
  the manifest gained `"frameSounds"` (handles). Port: `PakLoader` got a
  second ring in the worker and `PreloadSoundIndices(idx,count)`;
  `SLPreloadFrame` pushes the room's sounds alongside its textures at the
  same points (elevator/hub/`GoTo`).
- **The load race is closed along the way.** The render thread
  (`FindTexture`/`FindSound`) and the worker could load the SAME blob
  concurrently (a double read + an unsynchronized D3D create). The
  `EnsureTextureLoaded`/`EnsureSoundLoaded` bodies are now serialized by a
  dedicated `m_loadCs` — at most one blob is in flight, the other thread
  waits and re-checks.
- **The achievements speak Russian.** The `.xlast` gained a second locale
  `ru-RU`: all 100 achievement strings (F1 — the original names/
  descriptions, F2–SL — the Xbox One sets) are translated («Одна ночь у
  Фредди», «Ты вмешался», «Ты убаюкал», «Экзотическое масло», «Ужас
  Фазбера»…). The dashboard/Guide shows the console's language, falling
  back to en-US. The dashboard SYSTEM strings (X_STRINGID_*) are
  deliberately NOT translated (the user's call) — their 28 `was not found`
  warnings at build time are the normal fallback. The spa was rebuilt:
  **192.8 KB, 0 errors**, spaday-verified (`3.ru-RU.json` = 128 strings).
- Verified: the harness + SL from the pak (`--pak`) — ok; the XDK cl.exe on
  `PakLoader.cpp`/`AppModules.cpp` — clean. Files: ctfak
  `src/plugins/RecompPack.cpp`; the port `src/PakLoader.cpp`,
  `include/PakLoader.h`, `src/AppModules.cpp`,
  `include/assets/asset_mapping_sisterlocation.hpp` (regenerated),
  `FNAF1-Recomp-proj.xlast`, `FNAF1-Recomp-proj.spa` (192.8 KB),
  `include/FNAF1-Recomp-proj.spa.h`, `src/main.cpp` (the banner). Assets:
  **`sisterlocation.pak` + `pak_manifest.json` rebuilt** (the sounds are
  re-grouped). Nothing to add to the `.vcxproj`.

---

## v2.80 — one XContent container per game ("saves like Minecraft worlds")

- **Five dashboard tiles instead of one.** Pre-v2.80 all five games wrote
  into ONE container (`freddy` under `fnaf_save`, display "Five Nights at
  Freddy's 1 Save") — 7 files in a single package. Now every module has
  its OWN STFS package: its own mount root, its own container name and its
  own storage tile — F1 "Five Nights at Freddy's 1 Save", F2 "…2 Save",
  F3 "…3 Save", F4 "…4 Save", SL "Sister Location Save" (this is the
  Minecraft LCE world scheme: one world = one `XCONTENT_DATA` with its own
  `szDisplayName`; per the leaked sources' `C4JStorage` — one
  `XContentCreate`+`XContentClose` pair per save operation).
- **The game code is untouched.** Every save file name is module-unique,
  so `StorageOpen` derives the container from the file name (the
  `kSaveContainers` table in `src/Progress.cpp`); the
  mount/unmount-per-operation pattern stays, `StorageClose` unmounts
  exactly the last mounted root (`s_mountedRoot`); the
  `XContentSetThumbnail` call is per container (the same game_icon.png).
  Limits respected: display ≤ 31 WCHARs, root ≤ 12 chars.
- **Lossless progress migration.** The legacy container IS FNAF1's
  container (same `szFileName`), so F1 migrates by identity and its tile
  stays live and doubles as a full backup. For F2/F3/F4/SL a
  `Progress::MigrateLegacySave(file)` helper was added (called once per
  module `Load` in `src/AppModules.cpp`, before the progress read): if the
  module container lacks the file but the legacy one has it, the bytes are
  copied over (the legacy copy is NOT deleted; the module never reads it
  again).
- The local fallback (`game:\save_fallback\`) and the Live Safe build
  (`game:\save\`) are unchanged — their files are already module-unique
  and neither is dashboard-visible. The loose `freddy` import (F1) works
  as before. The recipe for future per-game save SLOTS ("worlds") —
  `XContentCreateEnumerator` listing, rename = copy + delete — is
  documented in `docs/SAVES_XCONTENT.md`.
- Verified: the XDK cl.exe on `Progress.cpp`/`AppModules.cpp` — clean; the
  harness is untouched (those TUs are not part of it). Files:
  `src/Progress.cpp`, `include/Progress.h`, `src/AppModules.cpp`,
  `src/main.cpp` (the banner), `docs/SAVES_XCONTENT.md`. Nothing to add to
  the `.vcxproj`.

---

## v2.79 — 50 achievements in one spa: the official Xbox One sets for F2/F3/F4/SL

- **The spa now carries all 50 achievements.** The `.xlast` grew from 10 to
  **50 achievements** (projectVersion 1.00.0040.0 → **1.00.0050.0**):
  F1 = ids 1..10 (unchanged, 400G), F2 = 11..20, F3 = 21..30, F4 = 31..40,
  SL = 41..50 — the **official Xbox One lists** (1000G each; names/GS/
  secret flags from the console listings, user-provided; the full registry
  with the port conditions is `docs/ACHIEVEMENTS_SETS.md`). The icons are
  the PS4 trophy art (`achievements_pics\FNAF 1..FNAF SL\`, mapped per
  `Pic mapping.txt`; renamed to `f2_trop000.png`…`sl_trop009.png` because
  spac requires unique file names across the whole project). Compiled with
  `spac.exe` (the XDK CLI, from WSL): 0 errors; the header carries 50
  `ACHIEVEMENT_*` constants; the spa was verified with spaday (50 XACH
  records, 4400G total, 51 images).
- **The strings are real now.** The spa's string table held `<String text>`
  placeholders (the dashboard showed exactly that!) — filled in: F1 with
  the original XBLA spa's texts (the apostrophed names + the real
  descriptions, recovered from the `SPA-TEST/fnaf1.spa_src` extraction),
  F2–SL with the Xbox One descriptions.
- **The F2 slots are remapped to the Xbox One set** (`src/FNaF2Game.cpp`):
  nights 1..5 = slots 0..4, **You Tampered** (custom all-20) = slot 5 (was
  6), **You Stayed** (night 6) = slot 7 (was 5); the old c1-preset /
  all-ten-challenges / SAVETHEM firings are gone (not in the set). Slots
  **You Soothed** (6, the music box >50% for all of night 4), **You Tried**
  (8, all minigames) and **You Failed** (9, the post-jumpscare event) wait
  for their trackers (the registry's open items). The `fnaf2_ach.ini` mask
  is version-gated (`v=2`): the pre-remap mask is discarded on load — its
  bits mean different achievements now; nothing was ever written to the
  profile, so nothing is lost.
- **The pinning is extended**: 40 static_asserts pin the new ids (the
  "a regenerated spa.h with shifted ids fails THIS build loudly" pattern
  now covers the whole 1..50 range). The comments state the new fact — the
  spa carries ids 11..20, so the F2 `XUserWriteAchievements` writes land
  (with a signed-in profile).
- **F3/F4/SL achievements are declared; the unlock code is the next step**
  (the per-module funnels per the registry; some conditions wait for SL
  wave 2 and the dump verifications — the open items in
  `docs/ACHIEVEMENTS_SETS.md`).
- Verified: spac.exe — 0 errors; the spaday verification of the spa; the
  harness (FNaF2Game changed); the XDK cl.exe: Achievements/FNaF2Game/
  Progress — clean. Files: `FNAF1-Recomp-proj.xlast`, `FNAF1-Recomp-proj.spa`
  (rebuilt, 185.8 KB), `include/FNAF1-Recomp-proj.spa.h` (regenerated),
  `src/Achievements.cpp`, `include/Achievements.h`, `src/FNaF2Game.cpp`,
  `src/Progress.cpp`, `src/main.cpp` (the banner), the
  `achievements_pics/` icons (renamed). Nothing to add to the `.vcxproj`.

---

## v2.78 — SL's seamless loads: the room-grouped pak + preloading inside the dump's own transitions

- **ctfak RecompPack: the room-sorted blob order — SISTER LOCATION ONLY** (the user's call, automatic by the game title, no prompt): COMMON images (used by ≥ 2 frames, 387 of them) first, then each frame's exclusive set as **one contiguous run** in frame order, then the frame-less images. Every other game (including FNAF1 with its HW-verified pak) keeps the classic order byte-identical. The repack also regenerates `pak_manifest.json` (+ `"roomSort"` and the frame → handles table) and `asset_mapping_sisterlocation.hpp` (+ `frameImages[]` — per frame, the **pak indices** ascending by position).
- **Why (the dump's own numbers):** the room sets are small (hub 60 MB, Ballora 83 MB, Breaker 59 MB, Funtime 60 MB, P&S 85 MB), but in the old order a room's blobs were scattered across 486–1146 MB of the 1.45 GB pak (10–61 read fragments per room, 12–20× read amplification). After the sort a room = **1–3 sequential runs ≈ its own size** (the shared images sit in the pak head and load once).
- **Port: `PakLoader::PreloadIndices(idx, count)`** — bulk preload by table position (no strcmp name scans), and the preload ring grew 64 → 512 (a whole SL room is up to ~200 textures and overflowed the old one).
- **The preload hides inside the dump's own transitions** (no invented loading screens): `SLGame` got a `preloadFrame(frame)` hook, wired by SLModule to `sisterlocation::frameImages`. The firing points: the **elevator ride start** (25 s ride + 10 s of doors — the hub's window), **the hub entry** (the night's room is already decidable from the day plan — the window is the 6 s dwell + the trip + the ~17 s vent crawl), and **every `GoTo()`** (the target is known immediately — the ~1 s "load" trip + the two fades). Unloaded stragglers still stream lazily, as before.
- **Verified:** `verify_pak.py` on the new SL pak — PASSED (table/offsets/DXT round trip/PCM bytes; the passthrough mp3s are skipped — the script learned, SL's bank carries 214 of them); the offline harness renders every SL screen **from the new pak** (`--pak`, the console DXT chain) — 0–2.7 % pixels differ from the PNG reference, visually identical (DXT quantization, confirmed by the user); all five games ran; PakLoader/SLGame/AppModules compiled by the real XDK cl.exe with no errors. Files: `src/PakLoader.cpp`, `include/PakLoader.h`, `src/SLGame.cpp`, `include/SLGame.h`, `src/AppModules.cpp`, `include/assets/asset_mapping_sisterlocation.hpp` (regenerated), `tools/verify_pak.py`; in ctfak — `src/plugins/RecompPack.cpp`. Nothing to add to the `.vcxproj`.

---

## v2.77 — the control in F2–SL: three reasons there was none + the Guide exit

- **The game selector is a start-screen thing only.** You could jump into the selector from a running game (B, later START), which looked like being thrown out of the game. The selector now shows once when the core boots — "pick one and that's it". The ways out of a game: the **Guide button** (the console's "leave this title", `XINPUT_GAMEPAD_BIGBUTTON` = 0x0800 on the 360) and the game's own **"End application"** (the dump's Escape → `WantsExit()` → out to the dashboard, exactly like the original).
- **B is no longer hijacked by the core.** Since v2.32 the module mode routed B (the dump's Escape) to "back to the game selector" — while the game also received it. In F2–SL the back button both acted inside the game AND threw the player out of it. B now belongs to the game.
- **`WantsExit()` is now called at all** — it was declared but NEVER called. A game's "End application" request went nowhere: the F2 post-night "rare exit" screen (frame 22) set the flag after 1 s and the player was trapped there FOREVER (there was no way out). It is now an exit to the dashboard, exactly like "End application" in the original.
- **The F2 "dream" (frame 13) is skippable with "A".** The dump has no skip at all on that frame (only Escape quits the app) — 33 seconds of cutscene with not one usable button, and it also plays between nights 3-5, where it is pure dead time. The port lets "A" skip it, landing exactly where the dump's 33 s exit lands (the "it's me" / "err" screen). **Labelled as a deviation from the dump.**
- **The SL cutscene skip is "A", not B** (as the code comment always said): B is the dump's Escape and it went to the selector, so the cutscene could not be skipped at all.
- **F2: the intro "dream" only on a fresh install.** The dump sends the dream when `cine == 0`. In the ORIGINAL the INI is only written AFTER that intro (the "it's me" screen, frame 14, stores `cine = 1`) — so a save that EXISTS means the intro was already seen and the splash leads to the MENU. Now: no save -> the intro; a save -> the menu. That is the same observable behaviour as the original; the port's pre-v2.74 saves never wrote `cine` at all, so without this the 33-second input-less intro repeated on every launch.

---

## v2.76 — the frame transitions (fades) from the dumps: F1/F2/F3/F4

- **Every transition in the dumps surveyed.** All five games use exactly one kind: `STDT/FADE` from `cctrans.dll`, black, with the duration in raw milliseconds in `frames[].fadeIn/fadeOut` (560 / 900 / 1010 / 1130 / 2000 / 2030). The direction comes from the chunk (13113/13115 = fade-in, 13114/13116 = fade-out); the Transition's `flags` field is a separate unnamed bitfield (0 on every fade-in and 1 on every fade-out, except F4's frames 6/7/17/18 whose fade-in also carries 1 — the meaning is unknown in the dump, so the direction is taken from the chunk). The full export per frame and per game plus the "our screen -> the dump's frame" table is in `docs/FRAME_FADES.md`.
- **Renderer: `SpriteBatch::DrawSolid(x,y,w,h,argb)`** — a pak-independent solid quad (a 1x1 white texture plus the sprite PS: `tex2D(white)*colour = colour`). Colour is `0xAARRGGBB`, alpha in the top byte, SRCALPHA/INVSRCALPHA blending. It was needed because F1's fade borrowed the white frame `img_23` **from the F1 pak** — in module mode (F2/F3/F4/SL) a completely different image sits there, so a shared fade was impossible. Mirrored in the offline stub.
- **One shared controller `include/ScreenFade.h`** (header-only): phases 0/1/2, alpha, timer, deferred target. F1 (`src/main.cpp`) now uses it, and its table gained the frames the dump has but the port lacked: `customize` — a 560 ms fade-in (it was a hard cut), plus the disclaimer fade-in when returning to the F1 module.
- **The frame change is now DEFERRED (1:1 with CFT).** In CFT a "Jump to frame" plays the OLD frame's fade-out first, then loads the new frame and plays ITS fade-in. In F2/F3/F4 the port now does the same: `RequestScreen(target, pendingNight)` — the current screen keeps running and drawing while it fades to black, and the switch happens when the fade ends. `pendingNight` starts the night at the moment of the switch so the night card's own dwell starts with the card instead of during the fade. All ~100 `m_screen = SCR_*` assignments became `RequestScreen` calls.
- **The fade overlay is drawn LAST** in the frame and **outside** `BeginSceneCapture/EndSceneCapture` — inside the capture the perspective parabola would bend it. For F2/F3/F4 that is the end of `Module::Render()` (`src/AppModules.cpp`).
- **Duration tables taken from the dumps:** F2 — splash 1010, newspaper 2000/2000, night card 1010, 6 AM 900/1010, endings 2000/2000; F3 — the same plus bad/good end 2000/2000; F4 — titlescreen 1010/1130, what night 1130, night win 900/2000, intro to plushtrap 1010/1010, lockbox 2000/2000, Cutscenes 2030, ending 2000/2000, test 1010/1010, BB game 1010.
- **SL has NO frame-level transitions at all in the dump** (SL darkens screens with a "fade out" object whose duration the dump does not export, and with the separate "red fade out" frame, which the port already draws as an image) — so nothing was changed in SL; it is recorded in the doc.
- **A regression that showed up immediately: the fade-in swallowed the input.** `RequestScreen` dropped every request while ANY transition phase was running, so during a fade-in (the newspaper 2 s, the 6 AM 1 s) button presses were lost: "A" would not skip the newspaper and the button did not fire on the first press. Now only a PENDING switch blocks a request (the fade-out phase, where the target is already assigned), and a fade-out started during a fade-in continues its ramp **from the current alpha** (no flash back to clear). In CFT the new frame is already live during its fade-in, so the input must work there.
- **F2: the intro "dream" (frame 13) only on a fresh install.** The dump sends the dream when `cine == 0`. In the ORIGINAL the INI is only written AFTER that intro (the "it's me" screen, frame 14, stores `cine = 1`) — so a save that EXISTS means the intro was already seen and the splash leads to the MENU. Now: no save -> the intro; a save -> the menu. That is the same observable behaviour as the original; the port's pre-v2.74 saves never wrote `cine` at all, so without this the 33-second input-less intro (the dump gives it no input) repeated on every launch.
- **Verified:** the harness rebuilt, the filmstrip `f2_fade_0..4.ppm` (the splash at alphas 0/25/50/75/100 %) shows the smooth fade to black, all five games run without crashes, and 14 translation units compile clean with the real XDK cl.exe.

---

## v2.75 — F2: the first screen (static + "IT'S ME") and the uninitialised hour

- **F2 dream (frame 13): the static was inverted.** The port used the object's COEFFICIENT as the alpha (250/225/100 -> nearly opaque), so the whole cutscene was a wall of noise and the room was invisible. In CFT the coefficient is INVERTED: alpha = (255 - c)/255 — the same rule the F1 title, the F3 title and SL already use, and F1 is user-verified. The dump: "Active 3" (imgs 361/357/363 @ 30 fps), coefficient 250 when alterable <= 6, 225+Random(50) at 7/8/9, 100+Random(100) at 10; alterable[0] is re-rolled every 100 ms. A comma in an expression is a SUM (as in F1: "50, Random(100)" = 50+R(100)).
- **F2 dream: the FREDDY MASK was missing.** Frame 13 has a "mask" object (layer 1, instance (-74,-50), 1200x900, img 619) — the huge dark Freddy silhouette with the two glowing eyes that IS the dream's signature image; the port never drew it. The figures now animate per the dump: anim 0 = [609,615,592] and [614,613,617] @ 30 fps (one static cell before). The "pan" objects (589/607/620/621) are solid-pink placeholders (invisible in the original) and are not drawn.
- **F2 "error" (frames 14/15): "IT'S ME" was stretched ~5x.** In the dump it is a small white text strip: img 628 = 105x19 @ (20,16), img 630 = 43x13 @ (30,12). The port drew them at 512x384. Checked against the dump's own composite (FrameReplay frame_14_error.png) — it now matches.
- **F2: img 20 is no longer stretched over the whole screen.** It is a 31x25 noise tile (the dump's "Active 2" @ (710,545) in the camera view); the port drew it over the whole 1024x768 frame (x33 — a grey haze across the feed). The tile now sits where the dump puts it, and the "a character moved in the watched room" burst is drawn with the dump's own static object (332/334/328-331).
- **F2: the hour was uninitialised.** `m_timeOfNight` was only set in `InitNightState`, so any frame that renders the office outside a night showed stack garbage in the HUD (the harness log read "1876135664 AM"). `ResetToTitle` now sets 12 AM and a zeroed hour counter (the dump: group 486 sets the hour to 12 at frame start).
- **The date: the 360 epoch is no longer applied blindly.** The 360 clock counts from 2005-11-22, but if the raw `time()` value already reads as a plausible date, this CRT counts from the Unix epoch and the offset (~35 years) would push the date forward and break every date event. The offset is now added only when the raw value does NOT look like a date; the log prints `[sysdate] YYYY-MM-DD (raw clock N)`.


---

## v2.74 — F2/F3/F4/SL re-audited against the dumps: softlocks, 1:1 timings, art, audio

- **The CFT timer unit is proven: `timer N` values are MILLISECONDS.** ctfak's `(~Xs)` annotation divided by 50 and was 20x off — that is where the "10x/20x" holds in the code came from. Proof: the F1 AI intervals 4970/4980/3020/5010 = the datamined 4.97/4.98/3.02/5.01 s (Bonnie/Chica/Freddy/Foxy), the F4 hour 60000 = 60 s, the 10000 holds = 10 s. The "dump is the only authority" rule stands; the F1-etalon for the other games is retired (every game is checked against ITS OWN dump).
- **F2 (hard bugs):** the elevator router no longer leaves `m_elevatorState = 4` — the elevator screen froze permanently (softlock from night 2 on); night 2 now reaches Baby's Room (the only writer of the night advance) — the game was unbeatable past night 1; "Continue" now remembers the current night; the INI `level` stores 6 (the dump writes the new number BEFORE parking the counter at 5) so the 6th night survives a reboot; the 8-bit hub wraps (the 5x5 grid, the "you can't" NPC, the Purple Guy) are reachable — their thresholds sat beyond the sensor's reach; the customize cursor got its own row (it shared the title's selection and killed the title's A button).
- **F2 (timings 1:1):** disclaimer 3.5 -> **2 s**, "it's me"/error 30 -> **3 s**, the endings 150 -> **15 s**, rare 100 -> **10 s**, rare-exit 10 -> **1 s**, the night card 2.6 -> **2.17 s** (130 frames at 60 Hz), the next-day route 6 -> **5 s**, the letter voice 2 -> **1.67 s** (a frame counter at 60 Hz, not 50).
- **F3:** `m_cake` is no longer left at zero — the whole k1..k4 -> goodend chain was dead; the cake gate is per game (BB = the balloon, Mangle/GF = the cake, Toy Chica = the four guests, Marion = the four kids); fast nights: 20 s on night 1 and **30 s** from night 2 on (dump frame 3 groups 497/499 — it was 20 s for all); the save's `level` = 6 (the counter park was corrupting the progress); **the Purple Guy in scene 16 now appears after two minutes** (frame 16 groups 139/140 = one-shot 120000, 1:1 per the dump); the minigame item tables are now shared by logic and renderer — the renderer used to draw one thing and the game collect another (and could read past `taken[]`).
- **F4:** the out-of-bounds `kStep[hallPos-1]` read is closed (the counter was unbounded); the win routing counts the BEATEN night (it fired one night early) and sends night 7 to Plushtrap, not the lockbox; game-over-2 -> extras (dump frame 8 group 4), lockbox -> game over (group 12), the ending -> game over (group 20) at 30 s; the Freddy drain 1/s -> **every 50 ms**, the danger recompute 4 s -> **200 ms**, the cutscene line beat 3 -> **5 s**, the ending letter cadence 0.05 -> **1 s (every third tick = a line)**; **the disclaimer moved 4 px** (the dump: 252,288); the "test" (frame 14) and "nightmare jumpscare" (frame 15) screens are no longer black — they carry their own art.
- **SL (softlocks):** the elevator is re-armed by the router; night 6 is reachable (the counter was clamped to 5 — the whole night-5 finale was dead); the TV show is no longer skipped on frame one (`|| true`); the extras scare is a PREVIEW (browsing the extras used to throw the player into the night); the resume preset is applied AFTER NightStart (it was overwritten); the shared `m_moveT` timer was split (it broke Ballora's side change); the under-desk hold is signed (the "lost her eyes" branch was dead); the vent is no longer a trap (the dump's fallback exit exists).
- **SL (timings 1:1):** the ride 10 -> **25 s** (1500 frames), the doors 2 -> **10 s**, the vent 10 s/notch -> **1.67 s per notch** (100 frames/frame), Ballora's distance +1/frame -> **+1 per 100 ms**, game over 5 -> **20 s**, the girl's voice 6 -> **0.9 s**, the chain 20-23 at 3/10/11/3 s, the Breaker panel 8 -> **4 s**.
- **SL (art):** Ballora is the real DANCER (cells 518/486/520/489, 250x700 — the FLOOR was drawn as her); the Foxy silhouettes are their own objects (1306/2024/2026/2036, 1827/1455/2010/1457, 1454/356/1456/363) instead of floor cells; the death (1491/1482/1493/1484), the chain (scooping/red fade/bathroom/credits), the TV show (2037/2034/2039/2035), the Extras menu (ANIMATRONICS / MAKING BABY / MAKING FREDDY / MAKING FOXY / BLUEPRINT instead of invented text rows) and every wave-2 screen (frames 16/17/26-35) now carry the dump's own art.
- **SL (audio):** the room loops (power down, drips, hub hum, ride loop) are stopped with the death — they no longer bleed into the next screen.
- **F2: the boot routing per the dump (frame 0 "Frame 17", 14 groups).** A FRESH save (cine == 0) goes to the **DREAM** (frame 13 — the 33 s first-launch intro pan), not to the menu: splash -> dream -> "error" (frame 14) -> the night card. A continuing save goes to the menu, or to the 1-in-1000 boot roll ("rare random" := Random(1000), group 7) -> the rare screen (frame 16). Escape at the splash ends the application (group 8). All of this was missing — the entry was always "splash -> menu". The "term" secret (groups 12-14 — if the previous run's month != 11 or day != 8 the game writes INI "term" and terminates on the NEXT launch) is implemented below, in the system-date bullet.
- **The other games' boot chains (the same class as F2):** **F3** (frame 0, 12 groups) — the 1-in-1000 boot roll leads to **frame 16 "cutscenes"** (the port aimed at frame 12 "rare1"); Escape ends the app; the same date-based "term" secret. **F4** (frame 0) — branches on the saved "test" flag: 1 -> **frame 14 "test"**, else the title; the hold 3.5 -> **2 s**. **SL** (frame 0 "Warning", 20 groups) — on a first launch ("played intro yet" == 0) the warning is followed by **frame 16 "Night 4"** (the Baby monologue) and only then the title; the cutscene ends in **frame 6 "Baby's Room"** per the dump; plus the warning's alpha shimmer (100+R(150) every 100 ms — the port drew it opaque); Delete on the screen wipes the save (already there). All of it was missing from the port — the entry was always "splash -> menu".
- **System date and date-driven events (new `include/SystemDate.h`, header-only).** The system time is read through the CRT (`time(0)` -> `gmtime`) with the **Xbox 360 epoch correction: 2005-11-22 00:00:00 UTC** (offset 1132617600 s; the original Xbox epoch is 2001-11-15 — a platform fact, not a dump fact). The offset applies only under `_XBOX`; if the year after the offset falls outside 2000..2100 the raw time is used instead (a guard against a broken CRT clock), and a failed read leaves the date unavailable, so no date event fires.
  - **F1 — the Halloween office dressing** (dump frame 3, groups 431-433: `month == 10` AND `day == 31` AND `viewing == 0` -> show, otherwise hide): the string lights (obj 147 = img 608 @ (0,-78) 1600x253) and the animated desk pumpkin (obj 148, 7 frames 628/630-635 @ (734,485) 143x150, anim speed 25 -> **15 fps** — the port had 6 fps). Ported in v2.74.
  - **F2 — the same dressing** (dump frame 3, groups 749-751, the same gate plus `viewing == 0`): the lights (obj 220 = img 507 @ (0,0) 1600x255) and the desk pumpkin (obj 219 = img 503 @ (810,605) **161x149**). Ported in v2.74.
  - **F3 — the dressing was missing, added in v2.74** (dump frame 3, groups 771-773: `month == 10` AND `day == 31` -> show; there is NO `viewing` gate here): the lights (obj 259 = img 55 @ (0,0) 2000x216) and the glowing jack-o-lantern (obj 258, 7 frames 54/157/45/47/48/50/51 @ (1632,461) 147x155, speed 25 -> 15 fps). Verified with a render forced to October 31: the F1 pumpkin sits on the desk, the F2 lights and pumpkin are in place, the F3 jack-o-lantern is where the dump puts it.
  - **F2/F3 — the "term" secret is DEAD CODE in the dump, and the port deliberately does NOT reproduce it.** In frame 0 ("Frame 17"), groups 12/13 (F2) and 9/10 (F3) compare the month/day against 11/8 and write the INI flag "term", while groups 14/11 end the application when the flag is set. But: the "month" counter is **not instanced in frame 0 at all** (F2) / **never assigned** (F3) — it is only filled in frame 3 (the office) from the "Date & Time" object; "day" is 0 in frame 0 as well; and the only frame that returns to frame 0 ("wait", frame 7) is **unreachable** — nothing jumps to it. So the flag is never written, the "End application" group never fires, and **the original never terminates by date**. Porting it literally would end the game on every date except November 8th. Only the live half is implemented: reading the "term" key from the INI and terminating if it is there (the original's INI never has that key — so the port does not write it either).
- Verified: the harness rebuilt (g++), all nine changed files compile clean with the real XDK cl.exe, per-screen captures re-taken (sl_00..sl_11, f2/f3/f4). Version -> v2.74. Files: src/FNaF2Game.cpp, src/FNaF2Render.cpp, include/FNaF2Game.h, src/FNaF3Game.cpp, src/FNaF3Render.cpp, include/FNaF3Game.h, src/FNaF4Game.cpp, src/FNaF4Render.cpp, include/FNaF4Game.h, include/FNaF4Render.h, src/SLGame.cpp, src/SLRender.cpp, include/SLGame.h, include/SLRender.h, src/AppModules.cpp, tools/offline/main_offline.cpp — all existing, nothing for the .vcxproj.
- Verified (date addendum): the harness rebuilt and ran clean over all five games (sl/f2/f3/f4/f1, no crashes); the eight changed translation units compile clean with the real XDK cl.exe: AppModules.obj, FNaF2Game.obj, FNaF2Render.obj, FNaF3Game.obj, FNaF3Render.obj, Game.obj, GameRender.obj, Progress.obj. The Halloween dressing was verified with a render forced to October 31 (a temporary copy with `SystemDate` stubbed): F1 — the pumpkin on the desk, F2 — the lights and the pumpkin, F3 — the jack-o-lantern. The new `include/SystemDate.h` is a header — nothing for the .vcxproj.

## v2.73 — the SL rebind wave: native art on four screens + dump timers

- **win night (frame 12) composed from the layout**: the 45-cell firework grid (img 873, 32x32, layer 0) + the 1223 plate (400x120 @ (441,228)) + the "Enjoy some time at home!" strip 1189 (@ (501,328)) — replacing the "NIGHT N complete" text line. The dump gates this art by events (the rest replay is black); the port draws the composed screen when the night ends (labeled). The fireworks render one static animation cell so far (the color cycle comes later).
- **Breaker Room (frame 9)**: the dark hall img 594 (1900x1000, the rooms' height-squash convention) + the rest-state task strip: 579 "jack in" (magenta) with 1889 "flip it up" (chevrons) stacked — exactly what the frame replay proves visible; the 360/580 prompts are task-beat beats (event-gated, not drawn; labeled).
- **Baby's Room (frame 6)**: the gallery art img 829 (1700x1000) — colored lamps, posters and the monkey console — instead of a black screen; the 182 "go back" plate is parked off-screen in the layout (labeled).
- **Death/GameOver (frames 14/15)**: the rest state per the replay is a BLACK screen — the invented "G A M E   O V E R" / ". . ." captions are gone; only a small retry hint stays (labeled pad-only UI). The Extras rest state is black with the system "EXIT GAME? Y/N" box (the menu rows are parked behind a layer) — the port's text menu remains a labeled stand-in.
- **Timers from the t2 table**: the warning auto-advance 2 s -> **3 s** (frame_0 one-shot 3000 ms); the win-night hold 4 s -> **10 s** (frame_12 group 20 R/10000 + group 22 gate). The "60 s" note in SL_MECHANICS was the same /50 annotation — corrected.
- **Parts and Service (frame 11)**: the hall img 455 (1700x1500, Bonnie + the endoskeleton) drawn 1:1 + the five face-button dots per the layout (447 x4: cheeks/eye/nose, 463 60x60 chin) with the current pick highlighted; picks 5-8 (module/units — the module plate sits below the frame window at y=896) stay text. Labeled: the lit-state tint is ours (the dump's button anims are single-cell).
- **The win-night firework "color cycle"**: closed by the data itself — objInfo 334 has one cell [873], no animations, so the static cells ARE the original.
- **Harness**: the SL driver captures sl_08_baby / sl_09_winnight / sl_10_death / sl_11_ps; every screen verified frame by frame. Version -> v2.73. Files: src/SLRender.cpp, src/SLGame.cpp, tools/offline/main_offline.cpp, docs/SL_MECHANICS.md — all existing, nothing for the .vcxproj.

## v2.72 — the console "garbling": UV padding + the office panorama sign (a v2.66 regression)

- **The root cause of the F2 title garbling (white blocks under the "Continue" letters, garbled footers, squished glyphs) found**: pak textures are GPU-created at 32px-ALIGNED dims with junk padding rows (img_303 "Continue" 222x34 -> 224x64, the padding is 53% of the height and decodes to white stripes), while the F2/3/4/SL draw wrappers sampled the quad with UV 0..1 — stretching the padding into the picture. The per-texture corruption prevalence matched the padding fraction 1:1 ("New Game" 3% and the logo were clean). F1 was immune: the `u1=origW/alignedW` clamp has lived in GameRender::DrawTex/DrawInstance/DrawStaticOverlay since v2.7. Ported to EVERY wrapper: FNaF2Render (Draw/DrawNat/DrawCounterNat/DrawWorld), FNaF3Render, FNaF4Render (the same set), SLRender (the D/DN helpers). Final audit: no `Draw` without explicit UVs is left in the tree.
- **The F1 office "stretched texture and buttons at the right-door pan" — a v2.66 regression (commit cf90464), found by bisection against the v2.48 reference (commit f68ea04, "Save" Sep 21-22; the adjacent 52381de/601adec are the same good era)**: when the panorama shader was parameterized the origin sign got flipped — it was `win=(obj−22)/win` (the v2.8 formula `win=(obj+origin)/window`, origin=−22), it became `(obj−gGeom.z)=obj+22` → the warp shifted 44px on both axes and the clamped right ~50px / bottom edge smeared the capture — at the right-door pan that band lands exactly on the door, the wall and the button panel. The quad UVs (u0=22/1324..u1=1302/1324) and the pivot were untouched by v2.66 — only the mapping line broke. The `+` sign is restored (`win=(obj+origin)/window`): F1 is back to the exact v2.48 math, F3 is fixed along the way (its org −8 drifted 16px), F2 is unaffected (org 0,0).
- **Hardening**: the perspective geometry lives in the SHARED SpriteBatch — after a visit to F3 (1048x790 @ −8,−8) the F1 office warped with F3's geometry (F1 never asserted its own). GameRender now re-asserts its `kOfficePersp` 1324x754 @ −22,−22 before each of the 4 DrawPerspective calls (office, cam feed, power-out, jumpscare frame).
- **The CFT runtime timers extracted and their unit proven (docs/TIMERS_CFT.md + docs/t2_*.tsv, 1213 entries across 5 games):** the `timer N` parameter value is **milliseconds** (proof from the games themselves: the F1 office AI intervals 4970/4980/3020/5010 = the datamined 4.97/4.98/3.02/5.01 s Bonnie/Chica/Freddy/Foxy; the F4 hour 60000 = 60 s; the 10000 holds = 10 s). The ctfak `(~Xs)` annotation divided by 50 and was 20x off — fixed in EventsListing.cpp (÷1000, proof comment inside), ctfak-tests 39/39. Semantics: cond #-7 = one-shot "Timer reaches" (screen holds), #-8 = periodic "Every" (re-rolls/intervals). Per this verdict the titles and ads moved to the dump values 1:1: **F1/F2 title** — static alpha 50+R(100) every 90 ms (was 1.8 s), lamp variants strictly 97/98/99 of R(100) every 80 ms (was 1.6 s with the widened 85/93/98 "breathing" gates — that user call retired), bg alpha R(250) every 300 ms (was 6 s), the blip band window 1-in-3 every 300 ms (was 6 s), band alpha 100+R(100)/80 ms on F1 and 200+R(50)/100 ms on F2 (was 1.6/2 s); **F3 title** — the static is dump-exact: a burst every 2000 ms (alterable[1]:=25+R(3), minus 2 per frame ≈ 0.22 s visible), alpha 200+R(100) every 40 ms (was: 8% flashes of 1.6 s slots, opaque); **F1 ad** — auto-advance 5000 ms = 5 s (was ~8 s); **F2 ad** — 9000 ms = 9 s (was 90 s — the same annotation); the F3 ad already stood at 9 s ✓. The "1.8/6 s exceptions" from the old notes are void: it was the same poisoned annotation; the user validation covered the alpha RANGE, not the re-roll rate.
- **F3 title: the endless white-noise layer removed** (the "some noise at full volume" report): the module looped `snd_static_sound` (an 8 kHz noise loop) at 0.35 alongside titlemusic — the F3 title dump (group 3) plays ONLY "titlemusic" (sample #13, channel 2, channel volumes 100); no static sample exists there. The layer had crept in from the early v2.32 era and survived its own "removal". titlemusic stays at 0.45 (labeled: the dump sets the channel to 100 = full volume — raise to 1.0 on a word).
- Version -> v2.72. Files: src/SpriteBatch.cpp, src/GameRender.cpp, src/FNaF2Render.cpp, src/FNaF3Render.cpp, src/FNaF4Render.cpp, src/SLRender.cpp, src/FNaF2Game.cpp, src/AppModules.cpp, src/main.cpp (banner) — all existing, nothing for the .vcxproj.

## v2.71 — the full FNAF3 night card + the harness loads real .paks

- **F2 office: two invented layers of murk removed** (after "on console it looks like garbage; that's not the office but a camera picture"): (a) the hand-rolled 28% room tint is gone (the room's darkness is a property of the img_92 art itself — the frame replay draws clearly readable walls; lit states arrive as lit scene images in the dump, and the blackout ramps through its own event chain via mask 225); (b) the always-on static overlay "by the title recipe" is removed — the frame_3 events prove the office static's ink coefficient is (alt0+alt1)·alt2·alt3 with alt3=0 in the plain office view (groups 363/364) → the idle office has NO overlay; the glitch bursts (alt4/alt5, groups 365–369) depend on game states not wired yet — labeled deviation. Before/after: tools/offline/out/f2_office_3way.png (replay | before | after).

- **The F3 "what day" card assembled completely per frame_2**: the blip bands objInfo 53 (imgs 869/863/871/865/866/867/868, ~30 fps — Clickteam speed 50 × 0.6) as the fullscreen background; two fade-line bars 1126 @ (0,319)/(0,391); the per-night plate (objInfo 55 dirs 0/12..17 -> imgs 1098/837/838/842/843/844/430, 201x104 @ (412,322) — hotspot center (512,374)) ON TOP of the bars. Labeled deviation: the dump layout puts the plate UNDER the bars (the text gets slivered — visible in the dump's own replay); we draw it over them for readability. Signature `RenderNightStart(night, t)`, AppModules passes the card timer. The audit harness renders all 7 nights (f3_02_nightcard_1..7).
- **F3 swept with the same "no inventions" pass** (the "go over the three" pass; the dump is the demo build — demo-only art stays out of scope): (a) office — the invented fullscreen static bursts are gone (was: a 1.4 s period firing opaque static over the whole scene 10%/30% of slots) — the frame_3 events carry static only on the monitor ("smallstatic"); the office frame has no glitch object in the dump; (b) the title completed to the dump's composition: nine fade rules img 1043 (1024x30) at the layout's y rows + two 1061 @y=690/725, the footer rows 1021@(376,734) / 849@(833,731) / version art 160@(916,706), and the four progress stars (img 840, 56x53) gated per the title init group 27 (beat5→(155,58), beat6→(232,58), goodend→(193,108), 4thstar→(270,108)); the "nightmare" 625 and "extras" 826 rows now hide until night 5 is beaten (groups 44/45, ini "beatgame" — they used to draw unconditionally). The demo ribbon 630 stays undrawn. New signature `RenderTitle(const FNaF3Game&, f32)` — the renderer reads the game flags itself. Control: out/f3_title_3way.png (replay | before | after) and out/f3_office_after.png. (c) **The HUD pin** (the user's capture catch — "they're in the MIDDLE"): the layer-4 "night N / 12 AM" cluster is SCREEN-FIXED — its dump points @(914,14)..@(1002,65) already live in the 1024x768 window's coordinates, not in the 2000-wide world; v2.69 had it ride the office pan, parking the cluster mid-screen. `DrawHud(const FNaF3Game&)` takes no pan anymore; the cluster is pinned to the top-right corner over both the office and the monitor. Control: out/f3_hud_fixed_check.png.
- **vc100 (XDK Release) build fixed**: MSVC 2010 rejects a braced-init-list as a function argument — `SetPerspectiveGeometry({...})` replaced by an explicit `SpriteBatch::PerspGeom` local in src/FNaF2Render.cpp and src/FNaF3Render.cpp. The second trap — LNK2019 for Fnaf4CsLineText/Color and Fnaf4EndLineText/Color with byte-identical files: a block-scope `extern` inside a function body with NO visible namespace-scope declaration is bound to the GLOBAL namespace by MSVC 2010 (non-conforming), while g++ binds it to the enclosing `fnaf`; the definitions in src/FNaF4Game.cpp live in `fnaf::` → mangled-name mismatch. The declarations moved to `namespace fnaf` scope in src/FNaF4Render.cpp. Proven on the real XDK cl.exe (16.00.11886.00 for PowerPC) from WSL2 via dumpbin: before the fix UNDEF global `?Fnaf4CsLineText@@YAPBDH@Z` (the exact mangle from the user's log), after `?Fnaf4CsLineText@fnaf@@YAPBDH@Z` — byte-identical to FNaF4Game.obj's export. The toolchain itself runs straight from bash: `/mnt/c/Program Files (x86)/Microsoft Xbox 360 SDK/bin/win32/{cl,link,dumpbin}.exe`.
- **The harness now loads real .pak files** (`--pak <file>` flag): DXT is decoded through the same chain the console runs (verified by verify_pak.py: pak -> GPU layout -> 8in16 un-swap -> standard decode) — what the harness shows in this mode is byte-for-byte what the 360 shows. Control: the F2 title and office rendered from the pak are indistinguishable from the PNG mode. New tool tools/pak_ab_diff.py — numeric A/B of two paks against the dumped PNGs.
- **ctfak-cpp packer: the DXT encoder moved to iterative cluster-fit** (per-channel minmax-diagonal endpoint init, 4 rounds of "nearest palette -> weighted LSQ endpoint re-solve", flat-block mean fallback; opaque pixels never take the cutout slot). The A/B result (tools/pak_ab_diff.py, old vs new F2 pak): average RGB error on the dark gradient photos ~1.8–4.2/255 with BOTH encoders — the upgrade is neutral, nothing is lost, no mass repack for quality is needed. Conclusion on the "console looks bad" report: the pak data is correct, and the capture path is an HDMI grabber (pixel-exact, no TV moiré) — so the textures are not the suspect; the cause of the visible garbling stays open (stale deploy or a console upload/tiling nuance are suspected; the pak render is proven 1:1 with the PNG mode). CLI note: `-tool` without `-closeonfinish` re-runs the tool forever (the flag exits after the first pass). ctfak-tests 39/39.
- Version -> v2.71. Files: include/FNaF3Render.h, src/FNaF3Render.cpp, src/FNaF2Render.cpp, src/FNaF4Render.cpp, src/AppModules.cpp, tools/offline/stubs/PakLoader.h, tools/offline/main_offline.cpp, tools/pak_ab_diff.py — all existing/tooling, nothing for the .vcxproj.

---

## v2.70 — FNAF4: the night-start card got its fullscreen bed backdrop

- **The F4 "start of night" card drew a black screen instead of its own backdrop**: frame_2 "what night" has a Backdrop instance img 654 (1024x768 @(0,0), layer 0) — the bedroom with plush Fredbear on the bed — which the port never drew (only the wipe band 676, the "Night" word 670, the counter and the corner clock 656 over black). Now 654 draws as the first command of RenderNightStart with the rest on top — matching the dump's layer stack (654 → 676 → 670/counter → 656).
- The picture is the same for every night (the frame_2 events never switch the backdrop per night number); version -> v2.70. File: src/FNaF4Render.cpp — existing, nothing to add to the .vcxproj.
- Verification: the audit harness now renders ALL 8 night cards (the counter comes from ini "night", clamped ≤0→1, "shadow" counter 1/2 = nights 7/8) — out/f4/f4_03_nightstart_1..8.ppm + the f4cal_nightstart.png montage; every digit sits on one line with the word via the CNTR strip, the bottom-right anchor holding on all of them.
- The same pass verified all 7 FNAF2 cards ("12:00 AM / Nst Night" — F2 bakes a SEPARATE plate per night, objInfo 45 -> imgs 429/430/431/436/437/426/425) — out/f2/f2_02_card_1..7.ppm + the f2cal_cards.png montage, all 7 reading 1:1.

---

## v2.69 — the FNAF3 HUD from the dump + the unified counter anchor in every game

- **The CNTR counter anchor (the string's BOTTOM-RIGHT corner) extended to FNAF3/4** — the v2.68 F2 fix, now proven on each game's own layout: F3 frame_3 (the "night" plate img 245 @(914,14) + the night counter @(1002,32); the "AM" plate img 246 @(980,49) + the hour counter @(968,65)); F4 frame_2 (the "Night" word art 121x65 @(41,31) + the counter @(212,93)) and frame_3 (the clock counter @(947,68) + the AM plate @(958,32)).
- **The FNAF3 office got its HUD**: the layer-4 cluster — "night 1" + the night number and "12 AM" + the hour — draws at the dump's world coords (it rides the pan like the original's layer stack, after the perspective warp — layer 4 never bends) and stays over the monitor (no event ever hides it). The v2.66 reading "the F3 office has no HUD" was wrong: the FrameReplay tool simply never emits Counter objects — the cluster is in the dump.
- **The FNAF4 bedroom clock moved to the dump's coords** ((947,68) + the AM plate @(958,32) — replacing the v2.66f hand fit that was off by −20/+44 px); the F4 night card "Night N" assembles word and digit on one line.
- Checked and off the queue: the F3 minigames show NO title text in the original — their Text objects are parked off-frame and no event ever moves them in (the dump is the only authority); the F3 monitor carries no text.
- Remaining debug-font pixels across all games (flagged — runtime text in the original, no sprites in the dumps, non-dump asset baking rejected): the F2 customize preset caption (Times NR 48b); the F3 extras viewer names (Tahoma 37b, act #88 strings); the F4 talk box dialogue and the ending typewriter (Times NR 35b — the strings are verbatim from the events, v2.66h/2.67).
- Version -> v2.69. Files: include/FNaF3Render.h, src/FNaF3Render.cpp, src/FNaF4Render.cpp — all existing, nothing to add to the .vcxproj.

---

## v2.68 — FNAF2 customize 1:1: the name plates, two stars, and the real counter anchor

- **The ten NAME plates** (Backdrop strips 575/348/349/350/351 top row, 353/354/355/356/573 bottom) draw at the dump's plain x,y — the bottom row's left/top is junked by a stale hotX≈-519 (the dump's own FrameReplay parks them off-frame, 595..1335) and Backdrop objects don't need the hotspot. The selection tint doesn't reach them: Backdrops take no ink effects in the original.
- **The beaten-challenge star is drawn TWICE**: the dump's groups 78/79 toggle "did challenge" and "did challenge 2" together, so a beaten preset wears a star on BOTH sides of the mode row (@(90,697) and @(741,697)).
- **CNTR counters anchor at the string's BOTTOM-RIGHT corner now** (they were top-left — the AI zeros overlapped the second row's heads and the difficulty legend). The proof is the dump itself: the hour counter @(942,102) puts "12" 14 px left of the "AM" plate @(956,78) on a shared baseline, and the night counter @(996,58) continues the "Night" plate @(863,34). One fix cured both the customize grid and the office clock.
- The frame's parked objects identified: imgs 579/591 are the unreleased "SET MAX" buttons, not presets. The only sprite-less text on the frame stays the "mode" caption (a runtime Times NR bold 48 set by act #88 in the original) — flagged, still debug-font; non-dump asset baking was rejected.
- Version -> v2.68. Nothing to add to the .vcxproj (src/FNaF2Render.cpp only).

---

## v2.67 — FNAF2/3/4: dump text sprites and counters instead of the debug font

The console has no system fonts — and the originals never used any: almost all visible text is baked into images, and numbers are drawn from CNTR glyph strips. The binding wave (all in the existing files):

- Every renderer gained `DrawNat` (native size from the pak cell) and `DrawCounterNat` (a Clickteam counter from its CNTR strip with the 0-9-+.e alphabet, 1 px butt-join, per-glyph widths).
- **FNAF2**: the title is all dump art (footer rows 294/631/253); the office HUD lives on layer 3 ("Night" plate 120, "AM" 327, the clock/night digits from the [101..173] strip); the per-cam labels are the dump's own plates 19..30 at the layout points (the monitor itself carries no text); the customize frame rebuilt 1:1 (header 524, legend 558, icon grid, arrows, the ten AI counters; "1987"/"all are 20" are parked counters — never drawn).
- **FNAF3**: the extras rows and cheats on the dump's own plates ("cheats 2..5"), the maintenance panel and Game Over re-bound, the minigames without hint captions (the original draws none).
- **FNAF4**: the title footer cells, the tutorial plate (1183, 300x79), the minigame counter (46x78, strip 829..838), the forced-closet art, and the typewriter ending on the real frame-13 event strings (no invented text).
- Flagged in this wave, lifted in v2.68: the counters temporarily anchored top-left.
- Version -> v2.67. Nothing to add to the .vcxproj.

---

## v2.66 — the OFFLINE harness tools/offline + dump-exact perspective/static

- **tools/offline** renders the port's frames on PC straight from the dump (`offline <game> <Images> <out>`; an interactive "play" mode): the bmp cache is lazy and PER-GAME (image handle numbers collide across games), audit shots for F1/F2/F3/F4/SL land in out/*.ppm, built with a single g++ line from src.
- **The disclaimers are the dump's native banners**; the F2 monitor static is fixed opaque (alpha per the dump); the debug console shows on every game (XDK).
- **FNAF2/FNAF3 run on the dump's own perspective** (geometry from the frames; per-game geo in SpriteBatch — FNAF1 keeps the 1324x754 default); the F2 office got the flip-arrow strips (119/122/127/128) and ceiling-crawling Mangle (the dump's 218 anims).
- **SL**: the breaker task — holding A on three panels, per the dump.
- **v2.66g (same release)**: FNAF4's cutscene dialogue RECOVERED — the strings live in the frame-12 events (act #88 sets the paragraph text, act #83 the speaker color) and are written verbatim: the first-launch bedroom (g49-53), hide-and-seek (g81-93), the party (g95-115), the closet (g117-133), the finale (g143-154).
- Version -> v2.66. Nothing to add to the .vcxproj (the harness lives in tools/offline).

---

## v2.65 — Sister Location wave 1: the flow plays on the streaming pak

The "monster" (the 1.5 GB game) is playable through its core loop (files
this wave: **include/SLGame.h, src/SLGame.cpp, include/SLRender.h,
src/SLRender.cpp — ADD THE FOUR TO THE .vcxproj BY HAND**):

- **The go-to router + the load frame** (docs/SL_MECHANICS.md §2): gameplay
  arms the global `go to` counter; the dump's frame-4 "load" consumes the
  code every 200 ms through the route table (1 Elevator / 3 Hub / 5,8 vent
  hop / 6,11 Breaker / 7 Ballora / 10 Funtime / 12 Baby / 13 Scooping /
  30 bathroom), and the same router IS the death-resume path (the
  game-over resumes the night with the Script Event presets 81/111/57/512).
- **The walk rooms** (docs §3-4): no avatar — "you are the camera" with
  the pan tween; W-hold arms the 15-tick crawl latch (Shift = the fast/
  loud variant), the quick-count ticks into progress; **Ballora's dance**
  (she joins at progress 400, the walk builds `distance`, standing decays
  it, 5 s of continuous cranking makes her approach, her music pans the
  side cue, death over 600) and **Funtime's flash beacon** (Space = flash:
  the 2 s refill, flashing ADDS +50 to him, the three distance-band
  silhouettes, death over 500 flashing / 600 walking, the backwards-exit).
- **The ride + the hub** (frames 2/3/5/7): the elevator ride state machine
  (the movement anim, the doors-open beat), the Circus Control desks with
  the availability-gated vent picks, the vent crawl (100 held ticks per
  notch, 10 notches to pass, the duct-fast/slow sounds).
- **The win chain** (frames 6/12/24/25): Baby's Room ends the night on the
  fade → win night (the Jingle_4b + the INI `current += 1`) → the tv show
  hold → the Girl Voice interlude (the line per night) → the next night.
- **The fnaf_sl save** ("sl" section: current/intro/beat1/beat3/keycard/
  endsceneno/104) through the same storage backend; the Warning-frame
  Delete wipe.
- **Wave-2 leftovers, all labeled**: the HandUnit scripted beats per room,
  the P&S face-button task + the breaker task, Under Desk (Bidybab
  eye-match), the Scooping/final chain, the extras + the custom night
  (frame 31, 501 groups — the FNAF1-style office), the 8-bit platformer
  (frame 26, 12800 px), the Perspective-ease port for the room tween,
  the real room art pins (wave 1 draws the dump's own Backdrop cells +
  debug-font captions where the frame art rows were not captured), and
  SLSfxPan is a no-op (AudioSystem has no per-channel pan yet — the Ballora
  side cue rides volume; labeled).
- Version → v2.65. Files: include/SLGame.h + src/SLGame.cpp +
  include/SLRender.h + src/SLRender.cpp are NEW — add all four to the
  .vcxproj.

---

## v2.64 — FNAF4 completed: the slot-resolved flow, Fun with Plushtrap/BB, the lockbox, the extras, the house scenes

Everything the dump has is now wired (all in the existing files — nothing to add to the .vcxproj):

- **The storyboard-slot resolution applied to FNAF4** (the v2.63 lesson): the real slot order is 0 level, 1 game over, 2 what night, 3 night win, 4 title, 5 intro plushtrap, 6 plushtrap game, 7 lockbox, 8 game over 2, 9 extras, 10 load extras, 11 disclaimer, 12 Cutscenes, 13 ending, 14 test, 15 nightmare jumpscare, 16 demo, 19 BB game. The big corrections: the night win's "night 7 → plushtrap" edge actually goes to the **LOCKBOX** (V7), and the cutscene exits printed as "night win" actually go to the **intro to plushtrap** (V5) — the real per-night chain is 6 AM → Cutscenes → the Plushtrap intro → the Plushtrap game → the night card → the office.
- **The flow screens**: the real **what night** card (Night := INI night; the shadow counter forces nights 7/8 — the shadow nights are entered from the extras; ambience + the 2 s clock beat → 2.1 s → the office); the real **night win** (the four "6 AM" digit slots flicker Random(10)/250 ms and settle on the 2/2.5/3/3.5 s beats, the alarmclock4 loop, the fn4 INI writes night+1 + beat5/6/7/8 (beat8 only with no cheats) + the s1..s6 challenge stars, the 10 s route); **game over** (7 s → title, shadow cleared); **game over 2** (4 s → the night card, or the lockbox on the extras replays); the intro holds (Deep_Ambience, 6 s / A); the nightmare jumpscare hold (distortion, 5 s → the disclaimer slot); the test/demo skip screens.
- **Fun with Plushtrap** (frame 7) — the full 63-group engine: the 9-position hall graph (in chair → hall stage 1 → the far left/right fork → hall stage 2 → the close left/right fork → hall stage 3 → got you) advanced by the darkness accumulator ("becoming active": +1 per dark tick, the move roll at ≥ 400+Random(100) every 2 s, the darkness resets on the flash), the A-hold flash (the flashlight sfx on the edge, the view states 0/1/2/3 per the dump's Active.alt0), the per-position view anims (the dump's own tables: the chair 879, the hall 748, the jump-back 14, the four room poses 15-18, stage 2/3 with the "drop" sfx), the fork rolls (Random(2)+1 per second), the per-night clocks (90/60/45/30 s), the win = flashing him at hall stage 3 ("great!" + reward), the caught = flashing at "got you" (the 21-cell jumpscare anim 23) or the clock running out, and the 150-frame win view → the night card.
- **Fun with Balloon Boy** (frame 18) — the same engine with its config: the 45 s clock, the aggressive Random(5) roll, the 500 ms extra move at stage 3, the bb1b/bb2b/bb3b voice roll (1/3 per 2 s, always at stage 3 — the taunt), the BB reward flag (the s3 challenge star) and the exit to the lockbox/extras (BB is extras-only).
- **The lockbox** (frame 9, slot 7): reached after beating night 7; A plays the unlock (unlock2 sfx), the lid float (10 frames) and the 20 s auto-end → title.
- **The extras** (frame 10, the title's 4th row): the 10 dump rows — the animatronics/making-of/plushtrap-making viewers (6 picks: Nightmare Freddy/Bonnie/Chica/Foxy/Fredbear/Plushtrap), the jumpscare player (scream2/3), **fun with plushtrap** and **fun with BB** (the "minigame play" replays), the **shadow nights** (night 7 / the 20-20-20-20 night 8 — the card forces Night := 7/8), the **cheats row** (house map / fast nights / radar / blind mode / insta foxy / mad freddy / all nightmare — fast nights shortens the hours to 30 s, labeled factor), the challenges row and the exit.
- **The house cutscenes** (frame 12, 5120×3840): the walkable world (100 ms / 25 px steps, the 5×5 page screen-follow at the 384/512 mid-lines), the boy follower, the scene number = the INI scene (0 = the title intro, = the night for the between-night plays), the exit routing (scene 0 → the card; 1-4 → the Plushtrap intro; > 4 → title) and the black-line wipe. **Labeled stop-gap**: the dump's dialogue is drawn per-letter as sprite images and no string table survives the dump — the talk box renders and advances without invented text, and the per-scene trigger scripts (202 groups) run as a timed walk.
- **The ending** (frame 13): the typewriter talk box + the advance, same labeled stop-gap on the text content.
- **The fn4 save**: night, scene, beat5..beat8, s1..s6, test and the cheat toggles — loaded at module boot, written on the night-win/game-over beats and the cheat flips, through the same storage backend.
- Version → v2.64. **FNAF4 = 100 % code-side** (README ×2 updated). Next per the roadmap: **Sister Location** (the SL_MECHANICS.md digest is the plan; the streaming loader + the Perspective easing port are staged).

---

## v2.63 — FNAF3 completed: the slot-resolved flow, the retro cutscenes, the six Atari minigames, the extras

Everything the dump has is now wired (all in the existing files — nothing to add to the .vcxproj):

- **The transition decoder bug found and fixed**: the dump's jump VALUES are STORYBOARD-SLOT indexes, not frame-file indexes — ctfak resolves them naively, so every printed transition name was wrong (that's also how the old "in-place night restart per g606" reading crept in). A temporary handle-list print was added to ctfak (chunk 8747), the real storyboard order extracted, and the whole flow re-derived: office win → V4 next day → V13 load → V12 cutscenes → (Next = file order!) → the frame-17 chooser → V2 what day → V6 wait → V0 office; office death → V3 static → V5 gameover → V1 title / V19 rare2; boot 1/1000 → V16 rare1; card 1/1000 → V18 rare3; minigames return to V2. The extras menu is slot 24 (the title's 4th row), the six minigames are slots 15/17/20/21/22/23.
- **The flow screens landed**: the death static (frame 4: stare loop + the flash flicker, 5 s) → the **Game Over screen** (5 s / A → title, 1/1000 → rare2) replacing the in-place restart; the 100 ms wait screen between the night card and the office; the rare1/2/3 screens (imgs 225/228/252 + the "crazy garble" loop); the **load glitch screen** (frame 18: "long glitched2", the crawling line-jump dots, 5 s) which increments the cutscene counter on entry; the end chooser (frame 17) now routes by the counter (≠ 5 → the next night card; == 5 → bad end / good end by the saved goodend flag) and the ending holds got their dump durations (15/15/59 s — the old 150/590 were the ~Ns trap).
- **The retro cutscenes frame** (frame 16, 190 groups): you play the scene's animatronic walking the retro pizzeria as a 5x5 room grid (one 1024x768 room at a time, 250 ms / 30 px steps, the per-room open-direction table from the barrier groups, the wrap-around leave zones), with the Shadow Freddy figure of each room drifting onward (g96-105), the rain drops, the scurrying rat, the scanlines, the checkered floor and the stage/curtain room, and the 5 s controls hint. The **Purple Guy** arms after the (2,5) blocked-up ERR, homes onto you at 30 px/100 ms with the "crazy garble" loop, and the collision plays the take-apart (anim [386,400] @10) + the scene's parts sprite (Freddy 401 / Bonnie 410 / Chica 420 / Foxy 452) and the death fade (100 frames) → the chooser. **Scene 5** (after night 5) opens the back room (1,5): the Purple Guy patrols, four passes and he bolts for the Springtrap suit ("run" → "scare" ×4 → "insuit" → the staged crush with "laugh"/"crush"/"insuit") → the chooser → the endings.
- **The six Atari minigames** (frames 19-24) on one shared platformer engine (the FNAF3 counterpart of the FNAF2 grid engine): 100 ms walk/fall ticks (15/20 px, fall 10 px), the 60 ms rise tick (20 px) with the per-game jump counters (7/7/9/7/2 and 10 from the balloons), the W-release cut, sensors vs a per-game rect kit (the dump's platform images at their layout positions — pixel-perfect backdrop collision is not recoverable without pixel data, labeled), the 1024x768 viewport scrolling in pages over the 3072x2304 world at the 384/512 mid-lines, the 200-frame win counter, and the per-game music (mb4b/mb5/mb8/mb9/mb1/mb2) + the jump/land/collect/get/feed sfx. **BB** (office CAM 08 toy / slot 15): 7 balloons + the balloon pickup ("get this") writing `bb` (balloons in every game) + the big cake feeding the kid (`k1`); **Mangle** (the arcade cabinet, night 2 / slot 17): the cake pickup writing `cake`, four follower kids, the crying-kid gather; **Toy Chica** (slot 20): collect food → feed the four guests → the exit at four feeds + `k2` (with the freeze cutscene); **GFreddy Stage01** (slot 21): the zip pads + `k3`; **RWQ** (the night-5 dark room / slot 22): the S-view teleports (5 fixed spots) + the dump's 1-in-2 glitch re-roll per 100 ms + `k4`; **Marion / Happiest Day** (the CAM 03 puppet toy / slot 23): the party cakes, the exit — and the **goodend trigger**: with all four kids fed (k1..k4) the big cake fires the `goodend` INI write and the float finale (the child's anims 12→14, the ghost kids + the balloons rising, win at 1300 frames) — that is the good/bad ending split.
- **The extras menu** (frame 25, the title's 4th row): five rows — the **animatronics viewer** (7 entries, the dump's viewer anim imgs 393/395/438/1015/1014/828/1008 + names), the **minigame replays** (gated by goodend; "extras game?" sends the wins back to the menu), the **jumpscare player** (gated by beat6; the six anims, scream3), and the **cheats** (gated by both; fast nights / ventproof / hyper / nocams — the office obeys them: 20 s hours, the seal blocked, +2 AI, the monitor locked) with the cooldown, and the select sfx everywhere.
- **The freddy3 save now carries the full dump key set**: `level`, `cine`, `beat6`, `4thstar` (night 6 with no cheats), `goodend`, `bb`, `cake`, `k1..k4`, `fast`, `vents`, `hyper`, `nocams` — loaded at boot, written on the dump's beats (the next day, the endings, the minigame pickups, the cheat toggles).
- **Labeled deviations**: the pixel-perfect backdrop collision → the per-game rect kit (coarse per piece); the arcade/cupcake/keypad secret cam picks are approximations (the BB CAM 08 / puppet CAM 03 cams are dump-pinned; the console triggers the secrets with X on the cam, the dump double-clicks); a few minigame item positions marked ~ sit on the room kit where the layout rows were not captured; the gameover caption is debug font (the frame's art rows were not captured); the cutscene props (party tables/gift) do not block movement (cosmetic only); the minigames' Escape (B) abandons to the entry point instead of the dump's End application.
- Version → v2.63. **FNAF3 = 100 % code-side** (README ×2 updated). Next per the roadmap: FNAF4 (~30 %) to playable + minigames, then SL.

---

## v2.62 — FNAF2 completed: the dump's frame flow, the freddy2 save, and the 8-bit minigames

Everything the dump has beyond the office/title now runs (all in the existing files — nothing to add to the .vcxproj):

- **The save**: file **"freddy2"** (the dump's own Ini file) through the same storage backend (XContent container + the local fallback). Keys verbatim: `level` (the 6 AM screen saves the NEXT night), `cine`, `turn`, `beatgame`, `beat6`, `beat7`, `c1..c10`. Loaded at boot (the 6th-night row rides beatgame, custom rides beat6), written on the dump's beats (6 AM, endings, the dream `cine`, the minigame rotation `turn`), and the title's X-hold wipe clears it.
- **The flow screens** (frames 8/2/4/5/13/14/15/9/10/11/12/16/17/18/6/20/22): the HELP WANTED newspaper after New Game; the real night card (429.png + the rare 1/1000 branch); the post-night static (stare loop, 1-in-10 → the rare app-end loader → the boot selector, the dump's End application); the 6 AM screen (seven-segment art + the crowd cheer + the save) routing to the DREAM after nights 2/3/4 or the endings after 5/6/7; the panning 2500px dream (the static flicker, the blackout fade, Robot at 30 s, and the cine==0 ? "it's me" : "err" exit — the first-run dream counter); the three ending screens (paycheck / pink slip / robots-scrapped, each writing beatgame — that's what unlocks the 6th night); the three rare screens.
- **Death rerouted per the real game**: the scare now leads to the frame-6 "Game Over" face (10 s / any key → title) instead of the in-place restart — the dump's only route INTO frame 6 is its gameover edge, and the 1/1000 roll from there opens the 8-bit chain. (The old in-place restart remains for the danger pipeline's own restart semantics.)
- **The custom night setup** (frame 12): ten AI sliders 0-20 (D-pad row, left/right ±1, coin), the ten challenge presets verbatim (20/20/20/20, New and Shiny, Double Trouble, Night of Misfits, Foxy Foxy, Ladies Night, Freddy's Circus, Cupcake, Fazbear Fever, Golden Freddy) with the `doing custom` arm + the `c<N>` beaten flags, the all-20 flag (beat7), the 1987 combo (1/9/8/7), READY → night 7 and the sliders BECOME the office AI (g622).
- **The 8-bit minigames** (the shared engine — the movement model FNAF3/4/SL minigames reuse): grid-step motion gated by `10 + add_to_timer` frames with facing, sensors vs obstacle rects, the SAVETHEM hub (20 px/200 ms steps, the 5x5 wrap-around room grid with per-room dressing, Puppet chasers, the Golden Freddy cameo, the 1/101 Purple Guy on a right-wrap, "you cant" → the loader, the SAVETHEM letter voice); **TAKE CAKE TO THE CHILDREN** (feeding resets the kids' sadness; at 20 s the purple car → Purple Guy → the step-gate rot +10/s → +25/pass → the scripted attack); **GIVE GIFTS, GIVE LIFE** (the Puppet: 4 gifts → center → 4 lives with the volume ladder → the attack); **Foxy's party** (2048px, the camera snaps at x=1024, the phase/cycle machine, the second visit brings the Purple Guy and the fatal trigger); the rotation loader (`turn` +1 per second, reset ≥5: 0/1→bars, 2→cake, 3→gifts, 4→bars, 5→party) and the bars screen.
- **Labeled stops**: the per-night card anim cells, the 5→6 digit roll and the minigame walk/attack cells are anim banks the dumper did not split — those ride debug-font/approximation art (the attack = the white flash into static, img 23/361); the minigame background-collision is a walkable-rect clamp (the dump needs pixel data); the challenge-name text for the mode row is debug font.
- **v2.62 add-on pass (same release)**:
  - The night-card cells and the 5→6 roll WERE in application.json after all — the card now draws the real per-night art (objInfo 45: night 1..7 → 429/430/431/436/437/426/425) and the 6 AM screen plays the real 18-cell roll (objInfo 224 @ 6 fps, ending on the "6"), with the crowd cheer moved to the roll's end (the dump's anim-finished beat).
  - **The FNAF2 add-on achievements are wired in-game**: the mask lives in **fnaf2_ach.ini** (bits 0..9 = spa ids 11..20), `Achievements::UnlockFnaf2(slot)` persists + attempts the profile write through the same pipe (a harmless failure until the .xlast carries the ids). Slot map (name the XLAST entries to match): 0-4 nights 1-5, 5 night 6, 6 custom all-20, 7 the 20/20/20/20 challenge, 8 all ten challenges, 9 the 8-bit chain discovered. `AppServices` grew `ach` so modules reach the core's owner.
  - **FNAF3 got its freddy3 save** (level/cine per its next-day dump) through the same bridge, and two real bugs were fixed: the vent seal NEVER completed (the progress was never ticked — now it closes the vent at 50+Random(50) frames with glitch2), and the phantom stare counters did not reset on re-arm (an instant re-scare after 20 s — now fresh stares); the vent map also draws the sealing progress bar.
- **v2.62 second pass ("правь всё что надо")**:
  - **The minigames' walk cycles and attacks are REAL now** (application.json): the TAKE CAKE Freddy waddles [412,417], the party Foxy [722,726] (3 fps), the Puppet 760; the scripted attacks draw the "attack animation" object's actual fullscreen lists — 15 (Foxy, 14 cells @36 fps), 20 (the car/man, 15 @30), 21 (the Puppet, 13 @24) — replacing the flash stopgap; MgAttack stores the anim value.
  - **FNAF3's GOT YOU 2 finally kills**: the window scare (groups 510/512) — monitor up + a 1 s beat + Random(2), or instantly under the blackout — never fired before (nothing set gotYou = 2); the 1 s timer resets on entering GOT YOU 2.
  - **FNAF3's cameras draw the dump's own feed pieces**: the empty/Springtrap cells (17/30, 14/43 … 45-49/50-54) from the FeedImg table now composite over the img 104 base, fit-boxed at native aspect from the pak texture dims (shadow-Freddy's 61/60 keep their full-frame overrides).
  - **FNAF3's office foreground state**: objInfo 123 switches 203↔204 by the vent error (groups 337/338/344) — the office now draws the 204 vent-error foreground with the hallucination flicker (the dump's coefficient-50 alpha, group 346).
  - **FNAF3's end screens landed** (the third pass): the "COMING SOON! Fazbear's Fright" newspaper after New Game (frame 8, img 0 — the real art); the post-night route now goes next-day → **rare2** (img 228 + the "crazy garble" loop, 5 s) → title per the dump's transitions; night 5's 6AM plays the **ending chooser** (frame 17 — the anim cells are not dumped, a captioned hold) writing beatgame; the **bad end** (img 346 + mb2), the **good end** (img 172 + the "ending" song, the dump's 590 s hold — B skips) and **the end 2** (img 123 + mb2) are wired with their beatgame writes; the nightmare (6th-counter) run routes to the good end per the dump. The full good/bad split arrives with the minigames wave.
- **FNAF2 code-side 100 %** (the fourth pass): the minigame kids got their REAL sadness cells (objInfo 393: content [692,685] @3 fps / crying [519,482] @6 fps / past-20 [693,696] @18 fps) and the crying kid 2 plays the real 8-cell murder reaction (objInfo 394 anim 14 @ speed 1) when the car stops; the CRT scanline flicker is dump-driven (every 500 ms the alpha coefficient := 200+Random(100)); the Active 16 scene table was VERIFIED cell-for-cell against application.json (89 values, zero mismatches — the v2.59 transcription was exact). The only thing outside the code: entering the 10 add-on achievements into the .xlast per the concrete table now in docs/FNAF2_DLC_ACHIEVEMENTS.md §3b (ids/names/GS/unlock beats, the game side is live and will start passing writes after the spa rebuild). The Mangle office-crawl visual states (Active 20) remain a labeled stub — its kill path works through the danger pipeline.
- Version → v2.62. **FNAF2 = 100 % code-side** (the .xlast entry table is the user's one-time XLAST task). FNAF3 ≈ 50 %.

---

## v2.61 — FNAF2 title dump-exact + FNAF3/FNAF4 night loops

- **FNAF2 title reworked to the dump** (frame_1_title.txt + 71 groups):
  - The invented "Freddy glitch" (imgs 65/73/210 every ~7 s) is REMOVED — those images are THE PUPPET (full body / head), the title dump never fires the static object's anims 12-15 (they are office cam events). That was the "Puppet appearing out of nowhere" on the title.
  - The debug-font stacked words are gone — img 469 IS the real stacked "Five Nights at Freddy's 2" art (verified the PNG), already drawn at (96,39).
  - The static draws with the dump's alpha coefficient 50+Random(100) per 1.8 s (the old draw was OPAQUE — the eye-view background drowned); point-sampled like FNAF1's overlay, no X jitter (the dump sets only the alpha).
  - The background got FNAF2's "lamp": alpha coefficient Random(250) re-rolled every 6 s (group 5 — the mirror of FNAF1's v2.57 title lamp).
  - "blip flash 2" (img 68, the fullscreen band flash) added: visible only in the 1-in-3 six-second windows, alpha 200+Random(50).
  - Menu rows fixed to the dump layout: Continue is img **303** at (86,507) — the old draw used img 449, FNAF1's own continue art; 6th Night (90,582), Custom (89,650), the selector rides {442,512,587,655}. Stars (img 593) for beatgame/beat6. The "Night N" row (img 270 + digits at 185,567) shows while Continue is selected (groups 51/52).
  - The footer is the real art now: img 294 "v 1.033" (26,738) + img 631 "Press and hold delete to reset all data." (335,736); "(c)2014 Scott Cawthon" stays debug-font text. No Demo tag (full game, DEMO? = 0).
  - Continue is ALWAYS visible per the dump rows (boot optionCount = 2); after 6 AM the count is 2 + unlocks and the selector opens on Continue when a night was played (dump groups 43/44).
- **FNAF1 title static is more transparent** (user call): coefficient 130+Random(60) → alpha ≈ 0.25..0.50 (was 80+Random(70) → 0.42..0.69).
- **FNAF3 night loop** (new FNaF3Game, office frame 773 groups): the hour clock (raw-ms timers — 40 s/hour night 1, 60 s nights 2+), AI 0/2-5/7 per night; the Springtrap room graph (10 rooms + 5 vents + the four attack stages that only advance while a screen is open), vent sealing with the bounce table, the audio lure (charge 7, 1/7 fizzle, the adjacency table, Random(100) completion), the five phantoms + Golden Freddy's walk + Shadow Freddy's cam overrides, the maintenance panel (audio/camera/vent meters, the per-AI decay, reboots, the vent-error blackout with hallucinations), 15 cams with the dump feed table, jumpscares 778/792 and the IN-PLACE night restart (group 606 reloads frame 3 — no game-over screen in this build). Console map (no cursor): LB = monitor, D-pad = map highlight, A = cam, X = lure (room map) / seal (vent map), RB = room↔vent map, Y = the maintenance panel, LS/LT/RT = office pan.
- **FNAF4 night loop** (new FNaF4Game, bedroom frame 480 groups): the follow-state machine over five positions (center/left door/right door/closet/bed), the four threat lanes — Bonnie/Chica at the doors with the listen-for-breathing defense, the shut-door visits (3 s), the linger bedroom attacks; Foxy's closet counter (3+R5, watched-drain) with the forced flashlight and the non-fatal bite; Freddy's bed counter (+= AI/4 s, −1/s watched, minis at 10/20/30, the attack at 60); Fredbear from night 5 (replaces the closet, kills through the scare), the paranoia black-flash pipeline (5/4/3/2 s by total danger), 60 s hours with the per-night/hour AI tables, the night-win clock → title. View art comes from the dump's anim tables: halls 89/88 and 255/375 (open/shut), the closet 422 + Foxy stages 304/286/288/290 (Fredbear 266), the bed 511 + states 492/423/386/391, the walk darks 45/160/57, the flash 99. Console map: D-pad walks (up = to bed, down/B = out), A (hold) = peek, X (hold) = door, standing still at a door = listening.
- **FNAF1 closed to 100 %**:
  - **The "died" screen is implemented** (frame 4): after the scare the fullscreen static now plays with its MISSING pieces — the one-pass blip flash ([23,23,23,4,25,6,8,9,10,21,22] @ 45 fps: three pure-white frames flashing into noise, then the object destroys itself) and the **static loop on ch1 at vol 100** (was: silent 1.6 s burst). The phase holds **10 s** (group 4's timer 10000 ms), then the backroom "gameover" holds **10 s** with StopAll on entry (group 1) and the 1/10000 creepy roll re-firing EVERY second (group 5 — the port rolled once at the end). The jump value 7 from "died" resolves to the gameover slot (the printed "wait" name is the FNAF1 name-printing bug) — the chain scare → died → gameover → title is now the dump's own.
  - **Controls match the official console port** (the memory's target scheme): LS pan, LB/RB lights, LT/RT doors, Y honk were already right; the camera model changed — A raises the monitor, in camera mode the D-pad moves a PRE-SELECTION over the cam strip (green plate at low alpha; the console's highlight art was never dumped) and A confirms the switch, B exits camera mode. A no longer lowers the monitor; B no longer raises it.
  - **The vol-zone "heuristic" caveat is closed by proof**: the dump tests bonnie/chica sprites overlapping the invisible "vol zone" (objInfo 136) × foxy progress, volumes 0/30/50/75 — the port's additive presence units reproduce that table row-for-row, and a sprite sits in the doorway zone exactly when its AI room is the corner/door room. Documented in the ladder's comment; no behavioral gap.
- **Build note**: FNaF3Game.cpp/.h and FNaF4Game.cpp/.h are NEW files — add them to the .vcxproj (like FNaF2Game back in v2.31).
- Version → v2.61.

---

## v2.60 — FNAF2 title navigation (FNAF1-style) + Puppet office warning

- **The title menu navigates like FNAF1**: up/down moves the selector (img 229) through the four dump rows — New Game (301), Continue (449), 6th Night (298), Custom Night (438) — wrapping inside the visible list; A confirms. Visibility rides the session unlocks until the FNAF2 save system lands: Continue appears after any night (caps at 5 per the dump), 6th Night after beating night 5, Custom after night 6. A mid-wave cursor experiment (mouse-parity) was tried and REMOVED at the user's call — console games use buttons, no pointers.
- **Puppet presentation**: the office now shows the "danger 1" face (img_494/495, angry 496/497 at gauge ≤200) while the box gauge is low and the Puppet is out — the monitor already had "danger 2". The Puppet still emerges by the dump's stage rolls at gauge 0 and never re-boxes.
- **Image bugs from the first HW run**: the on-screen debug console no longer draws over the FNAF2+ titles (it stays on FNAF1's flow, where it is the log sink, and returns everywhere via the DEV menu's Console item — Start+B); the title's stacked words are spaced 64 world-px apart so the debug font stops overlapping (real fonts remain a later wave).
- Plumbing: `GameInput::lookDirY` (stick Y, deadzoned) and `aHeld` (A level) added for future use.
- Version → v2.60.

---

## v2.59 — FNAF2 real feed views (scene selector) + DLC-achievements research

- **The cameras now show WHO is there.** The dump's cam-view groups (g44-136) were transcribed into a scene selector: `FNaF2Game::ComputeSceneValue()` mirrors the "Active 16" value per (viewing, lit?, presence) with the dump's group order (last match wins); the renderer maps the value to the feed image through Active 16's own anim table. Value 0 = "no matching view" and the feed KEEPS its previous image — the dump's own stick-behavior (cam 1 lit-empty, cam 3/4/2 unlit-empty cases). The office follows the same selector: dark office (35) keeps the panned world; lit hall views (36/55/56/58/73/76/84/93/97/99) replace the room image full-frame, with Freddy-under-table, toy-Bonnie and BB sprites, the danger darkening and the mask overlay on top.
- **DLC achievements research** (docs/FNAF2_DLC_ACHIEVEMENTS.md): new achievements may ship in a game add-on — a "Game Add-on" classified config compiles to spa.bin inside a content package (XLAST Content Package Wizard); the add-on config must be a SUPERSET of the base and carry a HIGHER version (the console loads the highest-version SPA). Fallback for offline: extend the base .xlast with FNAF2's ids (11..20) and rebuild the base spa — ids stay the same either way.
- Version → v2.59.

---

## v2.58 — FNAF2 wave 1: the playable office core

FNAF2's office (751 event groups) was fully decoded into docs/FNAF2_MECHANICS.md, and the port implements it:

- **AI for 11 characters** (old/toy Freddy/Bonnie/Chica, old Foxy, Mangle, BB, Puppet, Golden): the 5 s opportunity rolls (old Foxy weighted by dark-charge, strict `<` for Mangle/BB/Golden), the per-night/hour AI schedule with caps (15/17/10), arming gates (stage pairs, watched-stage freeze, Mangle unwatched-only), and the movement graphs one node per arming — office entry only with the monitor up and the office unoccupied.
- **Danger pipeline**: time allowed 100/80/60/55/50/50/45 frames per night, got-you stages (mask during the window = saved), the darkening overlay with the flicker ramp, the box race 50%/s kill vs 10% mask escape, monitor-up-too-long rule, forced-drop semantics via the encounter stages.
- **Mask**: on/off machine with the FENCING sounds and breathing loop; closes the monitor/flashlight; per-character defenses (Puppet immune); the toxic bar is cosmetic, exactly like the dump.
- **Music box**: gauge 0..2000, wind on CAM 11 (+5/frame, windup2 ticks), per-night drain (2..6 per 50 ms), night-1 freeze during 12-1 AM, the Puppet's emerge stages -> walk -> office -> kill, danger faces at 400/200.
- **Flashlight/Foxy**: battery per night (7000..3000, -1/frame), hall-light freeze on entries, Foxy's dark-charge (doubles while masked in a clear office) and the light-push retreat at 100+night frames.
- **Jumpscares**: attack animation values 12..21 per attacker (frame lists verbatim from application.json) + Xscream3, then the night restarts in place (the dump's own death flow — no game-over screen in the chain).
- **Audio**: the dump channel set (buzzlight/CMPTR/fansound/deepbreaths/stare/melody/garble/jackinthebox/popstatic/With_S2) driven through the game's volume hooks; cam-switch blip, flip, FENCING, windup2, error, ventwalk, metalrun wired by name.
- **Input**: RB = mask, X = wind (CAM 11), LT/RT = vent lights (with the BB error), LB = flashlight, A = monitor, D-pad = cams.
- Version → v2.58.

---

## v2.57 — the title's Freddy "lamp" + point-sampled static

- The missing effect from the title: the background brightness breathes. Dump group 5 re-rolls the Active 2 alpha coefficient to `Random(250)` every ~6 s, mapped via the project's coefficient rule (on-screen alpha = (255 − coeff)/255 — the same one the title static uses) — the Freddy backdrop breathes dim↔bright with deep dips like the original. No clamps invented this time (my earlier version narrowed the range against the dump's full swing).
- **Static is point-sampled now** (`SpriteBatch::DrawPoint`): the dump's coarse 1024px noise frames keep their grain when stretched to 1280 — the original's Clickteam default is nearest-neighbour, and our linear sampler was softening the noise. Applies to every `DrawStaticOverlay` user (title, office static-out, camera-switch interference).
- **Window-hash fix (real-HW bug)**: the title rolls used the LOW bits of a Knuth multiplicative hash, whose sequence CLUMPS — on the console the Freddy variant flashed exactly once and then nothing for a minute ("акк раз и нету"). All four title rolls (bg variant, lamp, static alpha, band) now run through a murmur3-style finalizer (`TitleWinHash`) that spreads every window independently; simulated spread matches the designed odds (~15% lit, lamp dips ~1/min, band ~1/18 s).
- Version → v2.57.

---

## v2.56 — FNAF2 rendering: one mapping, feeds pan like the office

- FNAF2's world is 1024x768 with wide 1600x768 office/feed art; the target look is the PC's fullscreen stretch. All drawing now goes through ONE transform (kScaleX = 1280/1024, kScaleY = 720/768) — including the title's debug text, which used to sit at leftover pillarbox coordinates while the sprites stretched.
- Camera feeds are no longer squashed flat into the window: a 1600-wide feed pans with the office's pan (same window), a 1024-wide one stays pinned; the "needs a scissor" TODO for feeds is gone.
- Monitor map/buttons/HUD untouched (already frame-coords-aware via the same path).
- Version → v2.56.

---

## v2.55 — loose save self-deletes after a successful import (scope-tight)

- After `ImportSave()` copies the loose `freddy` into the save storage, the LOOSE source at `game:\freddy` (next to the .xex) is removed — otherwise every boot re-offered the same import. `game:\save\freddy` is NEVER touched: it is the Live Safe build's own save home. A failed delete logs a non-fatal warning.
- Real-HW (user's console): **[achievements verified]** — the profile write works and the Guide shows all ten from the embedded SPA; and the full save chain (import → profile container → reload) round-trips.
- Version → v2.55.

---

## v2.54 — save wipe by holding X on the title (confirmed)

- The X button was untouched on the title — **hold it 5 s** there for a system confirmation box (the standard SysPrompt flow, "No" focused): "Delete the whole save? All nights and stars will be reset." → "Yes" wipes the progress save (nights + stars). This version **replaces** the older hidden cheats (USB-keyboard Delete, LT+RT pad hold) — they are removed, the X hold + box is now the single wipe path. The achievements bitmask survives as always. Log on the debug console: `SAVE WIPED (X hold)`.
- Plumbing: new `GameInput::xHeld` level (XInput button 0x4000, guard-defined for old XDK headers), `PollTitleXWipe` next to the two older wipe paths.
- Version → v2.54.

---

## v2.53 — the dump-alignment wave (audit-driven)

A full audit of the port against `docs/DUMP_ATLAS.md` surfaced mostly-cadence and input-routing drift. All fixed:

- **Saves truly fixed as a data bug**: New Game no longer wipes the beat stars (the original only wipes them on the hold-Delete cheat; New Game writes just `level=1`).
- **Golden Freddy is rare again**: arm = the dump's silent global **1/100000 per second** roll (was fused into the 1/100 monitor-drop poster roll — thousands of times too common); while armed CAM 2B always shows the Golden poster (dump rule).
- **Freddy 4A→4B now needs the right door light OFF** (his corner step; the port used to advance regardless).
- **The x20 timer artifact cleaned**: kitchen clatter re-roll 4 s, ITSME arm 1/1000 *per second*, pirate 4 s (Foxy stage 0), circus 5 s, breaths 5 s (intruder inside + cams up), rare pounding 10 s 1/50 at 10..50.
- **Doors/lights per the dump's input law**: buttons only work with the monitor down; 10-tick click cooldown; lights mutually exclusive; a door mid-slide ignores the toggle; the error stinger answers only a close-attempt onto an occupied doorway (and only Bonnie@left / Chica@right); power-out force-opens go through the animated slide+motor; the doorway pose lights up only at the door zone and the `windowscare` stinger fires on its first reveal.
- **Audio ladders per the dump**: door-light hum = silent-off / loud-on with the 1/10 strobe; dread EERIE = 0/30/50/75 (+Foxy≥2) and 100 when Freddy is in; `robotvoice` obeys night≥4 + the corner zones + the 1+5r / 1+20r office-vs-cam stairs at 100 ms rolls; hop steps mute while you watch the mover's room and get the missing 20-tier; kitchen audio follows cam-6 watching (0/10/20/75 + tune 0/5/50) with the 300 s camp replay; the flip-up now pairs the whir with blip3+tape-eject (our invented monitor static loop removed); the phone mute button only exists at +20..+40 s.
- **Foxy**: sprint sound = one-shot `run` on the 3→4 trigger, and the sprint frames show on the CAM 2A feed (the office no longer shows Foxy sprinting through it).
- **Numbers**: usage can reach 6 (no clamp), a door bills only when the slide lands, and the night is 90+89·5 = 535 s (the dump's minute counter resets to 1).
- Scare timings (v2.49) untouched; Continue still reaches nights 6/7 (deliberate console-UX deviation, noted in the atlas).
- Version → v2.53.

---

## v2.52 — full dump atlas (documentation only)

- The whole FNAF1 dump is now read end-to-end (all 435 office event groups, every frame's events + layouts, `application.json`/banks.json global tables). Captured forever in a new **`docs/DUMP_ATLAS.md`**: the dump-reading rules (raw-ms timers; the misprinted jump-target names + the corrected storyboard slot map), the corrected frame graph, per-frame digests, the office alterable/channel registries, and the object/animation/sample tables.
- The same corrected routing was folded into `docs/FRAME_TRANSITIONS.md` (its mermaid graph + edge list were built on the printed names, which turned out misaligned — e.g. New Game really lands on the `ad` newspaper frame, 6 AM exits route by the advanced night number, Golden and 1987 both end at `creepy end`).
- No code changes.
- Version → v2.52.

---

## v2.51 — the title matches the dump's lamp/static behavior

- **The lamp flicker on the Freddy backdrop** (groups 4, 8-11): every 1.6 s the bg variant re-rolls — the dump maps Random(100) → 97/98/99 = imgs 440/441/442 (≈ a blink every couple of minutes), which read as *almost never*; per user intent the port makes the pips visible: ~15% of 1.6 s windows lit (440 often, 442 the brightest pop rarely) — labeled DELIBERATE deviation from the dump's odds.
- **Title static breathes gently** (group 1 's re-roll, damped): the original re-rolled coeff 50+Random(100) every 1.8 s; we keep the cadence but accent around the old fixed 0.61 (coeff 80+Random(70) → alpha ≈ 0.49..0.69) so the noise shimmers without stealing the show from the Freddy flap (user note: "it's Freddy who should blink, not the static").
- Version → v2.51.

---

## v2.50 — storage device picked once, up front (HDD auto-answer)

- **The storage device is now chosen ONCE at boot, before any message box** (`Progress::PrimeStorage`, called right after the first presented frame). Per the XDK docs, `XShowDeviceSelectorUI` silently returns the only suitable device when there is exactly one (an Xbox 360 Slim-era box with just the internal HDD — no MU slots): no UI, no mid-flow picker. Everything downstream (import, saves, achievements) then reuses the cached device id — the selector never runs right after a message box again, which was the whole ACCESS_DENIED-storm failure mode. The mount log now also prints the device id (`device=0x…`).
- Technical detail: the selector block moved from `XContentMount` into its own `PickStorageDevice()`; the build accidentally shipped broken mid-refactor once — the mount function header is restored and `Progress.cpp` reads clean.
- Real-HW verified (v2.50 run): prime picks the HDD silently (`device=0x00000001`), import + save/load round-trip through the profile container (`create=0x0 disp=0x2`, `flush=0x0 close=0x0`). A soft log line now covers the "freshly created container has no fnaf_ach.ini yet" read (ERROR_FILE_NOT_FOUND is expected there, not a failure).
- Version → v2.50.

---

## v2.49 — exact jumpscare timings from the event dump

- **Full kill-path audit of the office frame + the "freddy" kill frame** (all timings now documented in `docs/AI_MECHANICS.md` §9a). While at it, a dump-tool caveat was confirmed and recorded: jump actions there print the WRONG frame names (misaligned lookup) — the raw storyboard VALUE is the truth (office 0 / died 1 / freddy 2 / next day 3 / what day 4 / title 5 / wait 6 / gameover 7 / creepy end 14).
- **Scare durations now match the original exactly** (they were 2-2.5x too long): Bonnie 1.1→0.65 s, Chica 1.1→0.65 s (alt3 exit counters), Foxy 2.3→0.85 s (anim 52 to the end), Freddy 2.7→1.05 s (anim 65 to the end), the power-out dark face →0.85 s. Right after, the existing static burst + game-over flow continues.
- **XSCREAM onset matches the dump**: Freddy's office kill screams at scare-anim frame 7 (group 409 ≈ 0.233 s); Bonnie/Chica when the alt2 kill counter hits 1 — 9 ticks = 0.150 s (groups 228/229, was 10 ticks); Foxy, Golden and the power-out dark kill scream instantly, as before.
- **Golden Freddy aligns with the dump's "creepy end"**: XSCREAM2 and the forced close after 1.0 s (was 2.5 s). The close itself is still our deliberate deviation (the dump really does "End application" there).
- **Power-out now warns you**: after the music box cuts, Freddy's footsteps (`deep steps`) play for a short 1.5 s dark window before the dark-face kill — the "footsteps prepare the player" cue (documented FNAF behavior; the local dump has a plain black gap there, this addition is an explicit user choice).
- Version → v2.49.

---

## v2.48 — save-mount leak fixed; power-out gets the real kill screen and the music box; dev unlock-all writes the profile

- **The power-out kill is now the real one** (from the "freddy" kill frame, obj 152): pitch black with Freddy's dark face flickering — 21 full-screen frames (326, 307, 348, 308…325) at 36 FPS, first pass once, then looping from frame 5 (backTo 5). The old code wrongly reused the in-office lunge (anim 65). New sentinel `ANIM_FREDDY_DARK` rides the normal jumpscare state, so the hold-until-render rule, XSCREAM and the Game Over handoff behave as for the other kills.
- **The music box actually plays now**: at the face phase the real "music box" jingle sounds (dump groups 272/273) — the old callback looped *circus* there by mistake (`OnMusicBoxStart` played `Snd::CIRCUS`). No buzz / pitch-black interlude: when the jingle stage ends, the dark Freddy kill fires IMMEDIATELY and cuts the jingle mid-note (name-keyed stop, no fade anywhere — the original only ever hard-stops sounds or sets channel volumes instantly).
- **Scream timing per the dump (fixing "XSCREAM at scare start everywhere")**: Freddy screams when his lunge anim reaches frame 7 (~0.23 s in, group 409), Bonnie/Chica when their kill-pan lands (~0.17 s, groups 228/229/231); Foxy, Golden and the power-out dark face scream instantly (groups 323 / kill-path). The delay is driven off the render clock.
- **Save picture on the console**: the container now gets the title icon as its thumbnail — `XContentSetThumbnail` with `achievements_pics\game_icon.png` (64x64, 10 KB < the 15,616-byte PNG limit) right after the first successful mount per boot, so the storage device picker / content list shows the game icon instead of a blank tile. (The picker header's game icon itself comes from the embedded .spa.)
- **Save fix — the mounted-container leak**: when the in-container `fopen` failed after a successful mount, the root stayed mounted (the flush/close was skipped) and every later `XContentCreateEx` in the same boot answered 0x20 SHARING_VIOLATION / 0xB7 ALREADY_EXISTS (seen in the v2.47 HW log). Now StorageOpen unmounts immediately on that path, and the mount retries once after `XContentClose` when it sees those codes. The failing fopen also logs `GetLastError()` now.
- **Achievements: dev "Unlock all" now writes the profile too** (one batched `XUserWriteAchievements(10, …)`) — the Guide list then shows all ten with the embedded-SPA names/scores/icons, which is the one-glance verification that the config is picked up. Boot also logs the slot-0 sign-in state (`ACH p0 signin=N`: 0 = nobody, 1 = local, 2 = LIVE) so a silent no-profile run is visible.
- Version → v2.48.

---

## v2.47 — achievements wired to the official game config (spa.h / embedded .spa)

- **The achievement ids are now read from the generated `include/FNAF1-Recomp-proj.spa.h`** instead of hardcoded literals: the `kAchievements` table, `OnNightComplete`/`OnJumpscare` and the profile write all use `ACHIEVEMENT_ONE_NIGHT_AT_FREDDYS` … `ACHIEVEMENT_NO_HIDING`. The config (`FNAF1-Recomp-proj.xlast`) is compiled by XLAST and the resulting `.spa` is linked into the XEX as a resource section named by the title id (`464E4131`) — the console reads it at launch, so the Guide-side name/gamerscore/icon all come from it; there is no runtime "register the config" call to make.
- **"Four Nights at Freddy's" corrected to 50 G** per the config (the hand-rolled table had 30) — the in-game total is now 400 G. The old `achievements.xml` mirror is deleted: the .xlast is the single authority. The docs table updated to match.
- **Save-mask pinning**: ten `static_assert`s hold the ids at the contiguous 1..10 range — a regenerated spa.h with shifted ids fails the build loudly instead of silently re-reading an existing `fnaf_ach.ini` bitmask. The console has no achievement-visibility flag, so the in-game `secret` marks stay hand-picked (6/7/10); the `SPASTRING_*` ids in the header stay unused (the config's strings are placeholders) — filling them in the .xlast is the documented path to localizing the in-game list later.
- Version → v2.47.

---

## v2.46 — the animatronic brains audited against the events: tick-rate fix, Foxy/Freddy/door corrections, panning, Customize screen

- **Full AI audit (3 dump passes: frame 3 events + customize + title)**. Verified ALREADY matching the original (no work): opportunity timers 4.97/4.98/3.02/5.01 s (groups 188-191), the Random(20)+1 <= AI dice, the per-night AI tables 1-6 (305-310, incl. Night 4 Freddy 1+Random(2)), the 2/3/4 AM boosts (335-337), the full Bonnie/Chica room graphs (199-211/232-242 — room-for-room), the door retreat rooms (Bonnie→1B dining, Chica→4A), Freddy's 4B/4A rules (394/395), his wait for BOTH others to leave the stage (389), his 1000−100×AI delay (398), Foxy's tablet cooldown 50+Random(1000) (329/313), the 1500-tick lurk fallback and 100-tick run (315-320), the bang drain 10+50×N (324), and the per-night extra power drain 6/5/4/3 s (342-345 — already implemented).
- **THE root-cause fix — the game ran at HALF speed**: `tickDelta` was 1/30 while the frame accumulator gains 1/60 and every system inside is denominated in 60 Hz ticks → hours took 180 s instead of 90, power drained half-rate, all AI intervals twice as long. Now 1/60 (the application frameRate is 60).
- **Foxy sprint trigger corrected (group 40)**: the run starts when the player watches **CAM 2A** (the hall he sprints down) at progress 3 — the old code used the Cove; at stage 3 the Cove just renders the empty garage (groups 64/65).
- **Freddy inside the office (group 406)**: the 1 s kill roll now gates on `fox progress < 5` (Foxy's kill owns the night); entering his zone kills BOTH door lights (406/408-412, new AI_EVENT_FREDDY_IN_OFFICE) and starts the "whispering2" loop (group 405; stopped on the kill and at power-out). Watching Freddy's current cam now RESETS his delay counter (group 401) instead of the old monitor-down gate.
- **Doors mid-transition (groups 214/215/243/244)**: an animatronic at a door now waits while the door is mid-slide — enter only when fully open, retreat only when fully closed; the old code decided instantly on the analog amount.
- **Panning per the events**: the office view now STARTS at the pan clamp edge (looking toward the LEFT door — the follower spawns at X=640 of 640..960; 800=center exists only in the kill close-ups; the port started centered); stick speed is 120/300 px/s by deflection (2/5 px per frame, groups 83-88; was a flat 480); the camera-feed drift is the linear ping-pong with ~1.7 s end dwells ('screen follow 1', groups 2-12; was a smooth 18 s cosine).
- **Monitor static-out (groups 194-198, 219-222)**: when Bonnie/Chica move while their room is on screen, the monitor glitches — 300-tick static storm (feed hidden per group 197) with a Computer-Digital/garble sample.
- **The title's rolling band (the "blip flash 2" object)**: the subtle band rolling down the menu is now the real anim [430,435,436,434,438,439,437,22] at speed 10, visible in 1-in-3 six-second windows (groups 5-7) with the alpha flickering 0.22-0.61 every 1.6 s (group 4). Also the title static alpha tier re-rolls every 1 s (Timer 1000 = ms, group 14).
- **Customize screen (Night 7) implemented** (frame 12, groups 5-17): four panels/captions/arrows/numbers (the NIGHT 35x75 strip — the AI counters' own font) per the frame layout; console mapping: up/down = row, left/right = -1/+1 clamped 0..20, A = START, B = back; Night 7 in the menu now opens it, and START copies the four levels into the night (group 311). The 1987 combo (1/9/8/7) plays the creepy screen and returns to the title (the Golden Freddy kill keeps its force-close). Levels persist across a death retry within one run (the original's global counters).
- **Gamma/sRGB audit** (dark-tones hypothesis): no SRGB/gamma render states exist anywhere in the port — it is a naive 8-bit passthrough, exactly like Clickteam; the earlier "feeds look darker" measurement showed the original screenshot sits ON the art's own brightness (median 11-14 vs art 15), so no color conversion is needed; console-side output range (dashboard reference levels) is the remaining variable.
- **Camera static: fixed, slightly transparent** (user decision after on-HW testing): the group-13 flicker decode (0.10..0.41) reads as almost no noise on the dark room art, the full 0.61 was too dense — the camera now uses a dedicated fixed CAM_STATIC_ALPHA = 0.48 (the title keeps its 0.61). The event truth stays documented in docs/OVERLAY_MAP.md (v2.45 addendum) as an explicit labelled deviation.
- **Unlock chain verified & one gap closed**: beat night 5 → the $120 paycheck writes `beatgame` → the 6th Night row + star 1 appear (title reads the INI); beat night 6 → `beat6` is written right on the 6 AM screen (frame 6, night counter 6→7) → Custom Night row + star 2; beat Custom Night with 20/20/20/20 → `beat7` → star 3. New Game WIPES all three flags (a new save starts clean) — the port previously kept the stars; now it matches.
- Version → v2.46.

---

## v2.45 — camera static: the alpha is event-driven, not the serialized coeff 100

- **Real-HW finding (v2.44 console screenshot)**: the camera static drowned the feed — dense gray noise everywhere, while the original's monitor shows the room through a light breathing grain.
- **Root cause — event group 13**: it runs EVERY FRAME and act #65 (set alpha coefficient) feeds the static object (obj 42) its own alterable[0], which act #31 re-rolls as `150 + Random(50) + tier*15` (tier = Random(3), re-rolled on game start and every ~20 s by groups 15/14). The live coefficient is ~150..229 → alpha = 1 − coeff/255 ≈ 0.10..0.41 (avg ~0.25). The serialized ink coeff 100 (0.61) only applies before the first event tick — the old fixed 0.61 was 2-3× too dense. Cross-check: the title's "blip flash 2" is 95% transparent in-game despite opaque object data — only an event-set alpha coefficient explains it (same act #65).
- The dense white-out on every cam switch is separate (group 16 blip flash, opaque frames) and stays as is.
- The port now re-rolls the camera static's alpha every frame with the same formula (title static untouched — approved look, different ink effect).
- **CAM map buttons got their plates back**: in the frame data every map button is TWO stacked instances — a 60x40 plate (img_167 gray; img_166 green for the selected cam, hotspot 29,19 — the `PakMapButtonOf` table IS the plate instance table) UNDER the 31x25 white "CAM xA" text (img 165-177). The map outlines (img_164/145) carry no plates, so the port drew bare texts with no backing, and put the blinking plate OVER the selected cam's text (the name vanished under it). Now: all gray plates → the selected cam's green blink → all texts on top, like the original.
- Version → v2.45.

---

## v2.44 — HUD counter fonts decoded from the exe: clock / night / power / usage per the counter objects

- **The digit sets were WRONG**: CTFAK's application.json leaves every counter's picture list empty (`counter.frames: []`), so the port's strip-to-counter assignments were guesses. The real lists are decoded from the original exe's OBJ_INFO counter objects ("CNTR" system blocks; glyph order in every set: `0 1 2 3 4 5 6 7 8 9 - + . e`):
  - clock 'time of day' (objInfo 123 @ (1185,59)): **249, 252-264 (24x30)** — the old 457-470 strip actually belongs to the hidden 'lives left' counter;
  - 'night number' (objInfo 11 @ (1237,89), GLOBAL — the same object on the title menu): **187+191-203 (14x17)** — the old VAR14 372-385 belongs to the hidden 'not using tablet' counter;
  - 'power left 2' (objInfo 105 @ (221,646)): **52, 81-87, 123, 128, 146, 147, 148, 150, 186 (18x22, non-contiguous handles)** — the bold font of the original "Power left: 99%";
  - 'usage meter' (objInfo 108 @ (120,657)): displayType 4 — value 1..5 draws ONE whole-meter picture **[212, 213, 214, 456, 455] (103x32)**; the old tinted-rect cells are removed (the green/yellow/red colors are baked into the art).
- **The "12 ... AM" clock gap fixed**: `GetHourString()` returns "12 AM" and the old code measured the whole string — the " AM" tail (space, A and M are not strip glyphs) added ~57px of phantom width, pushing the hour digits far left of the AM image. Only the digit prefix is strip-drawn now.
- **Counters are right-aligned** per the frame data: clock cells end at x=1185 (beside "AM" at 1200, baseline y=59), power digits end at x=221 (baseline y=646), the night digit ends at x=1237 (baseline y=89 — one row with the "Night" word, which closes the v2.32/v2.35 position dispute: the inline look AND the dump anchor at once). img_208 "%" is a FIXED image at (224,632), not positioned relative to the digits.
- **Title menu**: the "Night N" digit is the same global counter → XSMALL right-aligned at (263,535) baseline, replacing the VAR25 guess (the 'loaded level' font). Power-out "0%" uses the same right-aligned power layout.
- Version → v2.44.

---

## v2.43 — import without a restart: the same boot reads the imported save (before the disclaimer)

- **Real-HW finding (v2.42 run)**: after a message box closes, XAM keeps refusing ANY new system UI for a long while — the device selector stayed `ACCESS_DENIED` through all 40 retries (10 s) and the "Import complete" box was denied too. Back-to-back system screens are a dead end on this console.
- **Import flow reworked**: question box (the only system UI in the flow) → Yes → import → **no second box, no dashboard exit** — the import lands BEFORE the disclaimer and `RefreshMenuFromProgress` reads the fresh progress in the SAME boot. The "Import complete. Please restart" box is removed entirely (it was never needed: the read happens after the import by boot order).
- **Selector cooldown**: once the device selector exhausts its retries, subsequent `StorageOpen`s in the same boot skip the UI (60 s cooldown) instead of stalling 10 s each — the import boot stays fast; the selector is retried again a minute later.
- Verified on real HW: with the loose save already imported and deleted, boot is clean — no prompt, and the progress + achievements are read from the fallback storage (`SAVE: storage = local fallback` ×2, `Achievements: unlocked=0x3FF`).
- Version → v2.43.

---

## v2.42 — import chain: device-selector retry after the box, honest storage logs

- **Frame pump verified on real HW (v2.41 run)**: the import question box now appears and completes (`XuiSceneCreate` hooked → `res=0x0 btn=1`) — the "sound only, no window" bug is gone.
- **New finding — back-to-back system UIs reject each other**: the device selector, called right after the question box was dismissed, failed with `ERROR_ACCESS_DENIED` (XAM was still tearing the previous screen down — the unhook lines land mid-import). The import silently went to the local fallback while the log claimed `-> fnaf_save:\freddy`, and the "Import complete" box stayed busy for the whole 5 s retry window.
- Fixes: the device selector now retries up to 40 × 250 ms (10 s) on `ACCESS_DENIED` (same pattern as the message box); the message-box retry budget is raised 20 → 40; `StorageOpen` logs which backend actually served the file (`SAVE: storage = XContent|local fallback`); the import log no longer hardcodes the destination.
- Version → v2.42.

---

## v2.41 — the import prompt works; the "hang" was the storage-device picker; v2.40's cap removed

- **ROOT CAUSE of "sound only, no window" — the frame stream must keep flowing while the box is pending**: the system box is asynchronous and XAM composites it over the title's frame chain; a stalled stream (the v2.35+ bare `Sleep` wait) leaves the box nothing to composite over. `SysPrompt` now pumps a black Clear+Present frame on every iteration of the wait. This is also why the box worked in the v2.34 era: the software fallback unintentionally kept frames flowing; removing it in v2.35 stalled the stream. No timeout cap (the v2.40 cap is gone), `ret`/`res` logging and the `IMPORT:` step logs stay.
- **UI-busy retry**: `XShowMessageBoxUI` returning `ERROR_ACCESS_DENIED` (another system screen owns the display, e.g. right after boot) is retried up to 20 × 250 ms instead of failing the prompt instantly.
- **Heartbeat while waiting (v2.41)**: `XMB: waiting N s for the box...` every 5 s — the Sep-18 boots (profile signed in) showed the box AFTER 20 s, which read as "sound only, no window"; the heartbeat proves the wait is alive and measures the actual cold-start time per boot.
- **What actually read as a hang**: after "Yes" the import path calls `XShowDeviceSelectorUI` — a FULL-SCREEN system picker waiting for the player to choose a storage device. Unlogged, it looks like a freeze. Now loud: `XContent: device selector open (pick a storage device)` before the pump, `XContent: device selector res=0x…` after.
- **Import UX (documented)**: boot → "Import save?" box → Yes → storage-device picker (choose the HDD) → import runs → "Import complete" box → OK → exit to dashboard for a fresh restart.
- Version → v2.41.

---

## v2.40 — import hang guard: a message box that never completes can't freeze boot anymore

- **Real-HW repro (with a signed-in profile this time)**: the boot import flow printed two `XMB: ret=0x3E5` (ERROR_IO_PENDING) and froze — a system box that is never presented/completed leaves the old `while(!XHasOverlappedIoCompleted) Sleep(16)` spinning forever. The docs only guarantee completion on a button press; nothing guarantees the box appears at all.
- **`SysPrompt` hang guard (v2.40)**: a 20 s cap on the pending wait (~2× the documented XUI cold-start of ~10 s, so a slow first box is NOT falsely tripped). On expiry: `XMB: TIMEOUT 20s (box never completed)` + the call is treated as CANCELLED → the caller's safe default applies (import question → "No", so boot proceeds without importing; pak-error → dashboard).
- **Import flow now logs every step** (`IMPORT: loose freddy found / YES -> importing / done -> restart / FAILED / NO`): the next real-HW log pinpoints the exact branch instead of a silent stop.
- XContent canon itself is verified on real HW (v2.39 log): `user=0 create=0x0 disp=0x2 (OPENED_EXISTING), flush=0x0, close=0x0` with a signed-in profile, `ACH UI -> 0x0` — the storage round-trip per docs works.
- Version → v2.40.

---

## v2.39 — saves/achievements per the XDK canon

- **Canon XContent flow (docs section in `docs/SAVES_XCONTENT.md`)**: `XShowDeviceSelectorUI` (overlapped) → `XContentCreateEx(signed-in gamer index, "fnaf_save", XCONTENT_DATA{DeviceID, SAVEDGAME, displayName, szFileName}, CREATEALWAYS)` → plain `fopen` inside the mounted root → `XContentFlush` → `XContentClose` (close must succeed for the write to count).
- **User index is bound to the FIRST player** (`PickSignedInUserIndex`): the original ties its save/achievements to player 1's profile (gamer index 0 — the boot import round-trips through that profile), so we use slot 0 only, no scanning. With nobody signed in at slot 0, XContent would fail with the documented `ERROR_ACCESS_DENIED`, so we skip it entirely and use the v2.38 local fallback; the achievements write is gated the same way (local `fnaf_ach.ini` still counts).
- **Loud diagnostics**: `XContent: user=N create=0x… disp=0x…` and `XContent: flush=0x… close=0x…` in the debugger log (0 = OK).
- Version → v2.39.

---

## v2.38 — storage fallback: XContent down ⇒ plain HDD files (fixes the "fresh game after game over" + "ACH save FAILED")

- **Root cause (real-HW logs)**: the system build's XContent storage is unusable on this RGH (no signed-in profile) — `ACH save FAILED` and, worse, the 6 AM save never persisted, so any death/game-over (incl. from the DEV jumpscare) went through `RefreshMenuFromProgress` → `Progress::Load` → read failed → the title showed a fresh game. Exactly the reported bug.
- **`StorageOpen` in the system build now FALLS BACK to a plain HDD file** when XContent can't mount or the container file open fails: writes/reads `game:\save_fallback\<file>` (`freddy` + `fnaf_ach.ini`). `StorageClose` only unmounts when XContent was actually used. The fallback dir deliberately differs from `game:\save\` (Live Safe + import candidate) so boot never offers to import our own save. Live Safe is untouched.
- Effects: the save re-read after game over works everywhere; `ACH save FAILED` is replaced by a real write on RGH; achievements persist locally on such setups (the profile-side XUserWriteAchievements write is separate and still needs the SPA for the Guide list).
- Version → v2.38.

---

## v2.37 — pad rumble (two motors) + Foxy scare safety/diagnostics

- **Rumble service** (`RumbleKick(left, right, seconds)` + `TickRumble`, linear decay, safety cap 5 s, zeros when idle): uses `XInputSetState(0, …)` — both motors, mapped per the recommended card:
  - Jumpscares (all, incl. Golden Freddy): **both motors at max** for the whole scream (~1.4 s);
  - Foxy door bang: strong **left-motor thump** at the power-penalty moment;
  - Air-lock door close (only on close): dull left-motor push;
  - Freddy's nose honk (Y in the office): micro **right-motor** click in sync with the honk;
  - Freddy's steps/laugh: faint low-freq pulse per move/laugh;
  - Power at 0%: dry fading **right-motor** crackle at the cut, then dead silence.
- **Foxy jumpscare safety**: the `JUMPSCARE → GAME_OVER` handover is now held until the RENDER clock (`scareElapsed`) also passed the scare duration — the logic-timer-only exit could cut the scare short on frame drift (the reported "plays ~1 in 3"). Golden Freddy is excluded (its own exit(0) path).
- **Diagnostics** in the debug console: `SCARE <name> begin`, `SCARE end: rend=X/Y` (shows if a scare was ever truncated), `FOXY bang #N door=open|closed` (tells the "1 in 3" apart from the correct no-scare-while-door-closed behaviour).
- Version → v2.37.

---

## v2.36 — FNAF1 at ~99.5%: the last three easter eggs

- **Rare Pirate Cove "IT'S ME" sign** (dump groups 64/65 + 348): at Foxy stage 3 the feed now splits on the shared `random for pic` roll (1..100, re-rolled on every monitor drop) — `> 10` → the gone pose (240), `<= 10` → the rare sign (img 553, `CAMFEED_1C_ITSME`, was defined but never drawn).
- **Post-Game-Over creepy screen 1/10000** (dump frame 8 groups 2/3/5): when the backroom ends the game rolls `rand()%10000 == 0` and, on a hit, shows the f14 "creepy start" face (~2.5 s, SILENT — no force-close, per the dump it just ends on the title) instead of going straight to the menu.
- **Door/light button jam** (dump groups 97/101/107/109): while an animatronic stands in the doorway (Bonnie on the left zone, Chica on the right — `IsAnyAnimatronicAtDoor` now finally has callers), door/light clicks play only the "error" stinger and do nothing. Freddy's right-door arrival is separate in the dump and is not jammed.
- Version → v2.36. FNAF1 is **~99.5%** — the remaining half-percent: **achievements and XContent saves not yet verified on the console** (the ACH writes log via the debug console v2.35, but the RGH profile-side result and the XContent save round-trip are unconfirmed).

---

## v2.35 — message boxes: software fallback removed (the box was fine)

- Real-HW log proved the v2.34 watchdog was wrong: `XMB: ret=0x3E5` (= ERROR_IO_PENDING — the box opens), then a ~10 s delay until `Hooked: 'HUD: XuiSceneCreate'` — that is XAM **cold-starting its XUI on the FIRST call**; the window itself appears fine afterwards.
- Reverted to the plain blocking wait (no watchdog, no `SoftPrompt`): `SysPrompt` keeps the return-code logging (`ret`/`res`/button) and every box routes through it (import question/done, missing pak, fatal). The one black frame presented before the first boot box stays (harmless).

The Xenia caveat is accepted: Xenia does not render the XMB; if emulator testing needs prompts later, a fallback can return behind a build flag.

- **Start+B DEV combo made pad-robust**: the pad reports the two edges a frame or two apart, so a lone Start fell into the pause handler and booted the game back to the title. A ~330 ms window after a B edge now accepts the Start edge (same-frame still works).
- **Clean exits to the dashboard**: `exit(0)` tears the XDK process down abruptly (kernel threads dying with code 0). `ExitToDashboard()` = `XLaunchNewImage(NULL, NULL)` now ends the missing-pak screen and the import self-close; **Golden Freddy intentionally keeps exit(0)** (it mirrors the original's abrupt close).
- **Golden Freddy flow restored (DEV item 4 now runs the REAL pipeline)**: the old DEV test drew the CAM 2B pose over the camera view ("just a camera frame"). It now spawns the actual sequence — giggle, he appears IN THE OFFICE (img 573), **IT'S ME flashes accompany the visit** (~0.2 s every ~1.1 s, the wiki's hallucination phase), the full-screen face (f14) and the intentional close. READMEs document the "crash" as a safe feature.
- **FNAF1 HUD: the in-game night number in the top-right reads as ONE row** — right after the "Night" word (x1217, y74). It was drawn at the raw counter anchor (1237,89), hanging below-right of the word — the "crooked" look. The "12 AM" clock keeps its row (AM at (1198,31), digits right-aligned to it); the menu's "Continue → Night N" position was already inline (unchanged).
---

## v2.34 — message boxes: watchdog + software fallback (the "sound, no window" fix)

- **Root cause (real-HW import test)**: `XShowMessageBoxUI` played the system sound but never drew the box — it is called at boot before the first presented frame, and the docs only guarantee it fails loudly with `ERROR_ACCESS_DENIED` when another system UI already owns the screen; a silently-non-rendering/pending box leaves the old `while(!XHasOverlappedIoCompleted) Sleep(16)` hanging forever.
- **`SysPrompt` wrapper**: one place calls `XShowMessageBoxUI` (non-NULL `XOVERLAPPED`, per the docs), logs `ret`/`res`/button to printf + the debug console, waits with a **10 s watchdog** instead of forever.
- **`SoftPrompt` fallback**: a software-drawn prompt (title/text/hint, A = Yes, B = No, 30 s timeout) using our text+input stack — works on Xenia (no XMB) and on real HW when the system box failed to show.
- **Every message box routes through it**: import question (No/Yes), import-done (OK), the missing-`fnaf1.pak` error, and `ShowFatalError` (which falls back only when the D3D stack is up). Boot presents **one black frame before the first box** so XAM has a frame to overlay.
- Behavior is 1:1 when the system box works (real HW); the fallback only engages on actual failure. Version → v2.34.

---

## v2.33 — FNAF2: the Phone Guy call

- **The night phone call is live**: ~2 s into the office the game plays the dump's record once — `snd_call 1b`…`6b` by night (night 6 = the garbled call). Implemented via the module's audio (the game class stays engine-free); no mute (FNAF2 has none); re-arms on the next office entry. Version bumped to v2.33.

---

## v2.32 — FNAF3 + FNAF4 test renders (title + office)

Both games now render their screens in module mode (arg "fnaf3"/"fnaf4"), same pattern as FNAF2: per-game renderer + thin module:

- **FNaF3Render**: title (bg img_862; the FULL-STATIC title per the dump — the composite is covered by the static cycle [37,620,33,34,35,36]@99, the menu flashes through ~every 2.5 s as a labelled approximation until the flicker groups are pinned; menu items 592/301/625/826 + selector 833 at placement-table coords); office (2000×768 room img_203, pan 0..976, office static on top). Minigame rooms (BB, Mangle, Toy Chica, GFreddy, RWQFSFASXC, Marion) — later stages.
- **FNaF4Render**: title (red-sky Backdrop img_626, the heading image img_658 @ (589,-2), menu images 730/737/738/731 at placement coords, footer texts); the bedroom (1300×768 img_4, pan 0..276). Stars/DEMO hidden; the FNAF4 logic (left door / right closet / bed) — later stages.
- Roadmap fixed: FNAF2 → FNAF3 → FNAF4 to playable level; Sister Location last (the 1.5 GB streaming monster).
- **Full-stretch 16:9 like the stretched PC windows**: all three module renderers map the 1024-wide frames with a separate X scale (1.25) and Y scale (0.9375) — no pillarbox bars; camera feeds stretch to fill; FNAF1 keeps its own panorama.
- **FNAF2 title "video FROM Freddy's eyes" pinned to the dump** (groups 3,4,8-11): the game OPENS on the eye view (img_362); every 2 s a Random(50) re-roll maps 0/1/2 to the eye views (362/470/215) and the rest to the normal bg (321); the static layer jitters its X every ~1.8 s. Title audio corrected per dump: static2 (vol 50) + The_Sand_Temple_Loop_G drone (vol 100) — "In The Depths" was wrong.
- **FNAF3 reworked after the console test**: the scene is ALWAYS visible (Springtrap bg + menu), the static appears only as short glitch bursts (the dump has a burst timer on the static object); the invented static_sound audio layer removed (the dump plays only titlemusic) and the music volume halved — "очень громкий звук" fixed.
- **Per-game disclaimers**: every game now opens with ITS warning screen (frame 0 "Frame 17" per dump — same text, FNAF4's in red), ~3.5 s or any key; the title music starts at the TITLE, not during the warning.
- **Boot selector is back (v2.32)**: with more than one bundle present, boot shows a text list (D-pad select, A launch, B = default FNAF1); one pak boots straight. The argv override still wins for Xenia/debug runs.
- **Module ambience is live**: FNAF2 title plays static2 + "In The Depths" (the menu song), FNAF3 title plays titlemusic + static_sound, FNAF4 plays its base ambience over title AND bedroom; stops/starts follow the screens. Office/room loops come with each game's audio stage.

---

## v2.31 — FNAF2 game skeleton: night loop, flashlight, cameras

The FNAF2 state now lives in `FNaF2Game` (`include/FNaF2Game.h`) with counters named exactly as the dump's ("viewing", "lit?", "night", "battery life", "time of the night", "in danger", "mask", BB-steal flag), and `FNaF2Module` renders from it:

- **Night loop**: title (selector New Game/Custom via D-pad, A starts) → night card → office → 6 AM → title. Custom Night shows the selector but is locked (no progression yet).
- **Clock (dump-pinned)**: the "AM" counter hits 70 → hour change (group 484/485): 12→1, then +1; 70 s per hour, night 12AM→6AM ≈ 7 min; hour 6 = win screen.
- **Flashlight (group 35/36)**: HOLD (LB on pad / Ctrl on PC), blocked by battery ≤ 0, mask, monitor up, "in danger", and by Balloon Boy having stolen it. Battery 7000 at night start, −1 per lit frame (group 170). The office renders dark (world tinted to ~28%) with the flashlight bringing full brightness; the ceiling strips (507) and LIGHT buttons stay lit.
- **Camera monitor**: A raises/lowers (viewing 0↔1), D-pad cycles cams 1..12. The feed table is pinned from the office map-button groups (100–123): CAM01 [174], 02 [80], 03 [83], 04 [43], 05 [38], 06 [32], 07 [51], 08 [37], 09 [117], 10 [41], 11 [76] (Prize Corner), 12 [50] — the EMPTY variants; animatronic-presence frames come with the AI stage. A 0.12 s static burst plays on each switch; a text cam strip stands in for the real map buttons.
- Fixed the FNAF1 night-number HUD to the dump position — the counter sits at (1237,89), the digits were drawn at (1217,74) (and at the screen edge in the v2.7.13 build seen in the user's recording).
- Known approximations: night-card/6AM durations (2.5/5 s, pin from the frames), the timed title-glitch, 1600-wide feeds squeezed into the window (needs sub-rect crop in the batch).
- **Renderers are now per-game**: all FNAF2 drawing moved out of the module into `FNaF2Render` (`include/FNaF2Render.h` + `src/FNaF2Render.cpp`) — a stateless-per-frame renderer fed `const FNaF2Game&` + clocks. GameRender stays FNAF1-only; both sit on the same core trio (SpriteBatch/PakLoader/TextRenderer via AppServices). New files: FNaF2Game.h/.cpp, FNaF2Render.h/.cpp.

---

## v2.30 — FNAF2 title screen renders (module mode)

- **FNaF2Module draws the real FNAF2 title** from the dump (frame 1 "title", 1024×768): background img_321, the six-frame static cycle [332,334,328,329,330,331] at speed 99 = 59.4 FPS, the "Freddy glitch" frames (anims 12/13/14 = imgs 65/73/210), logo img_469, menu (new game 301 / continue 303 / selector 229 on New Game / night word 270 + counter digit / custom night 438 — VisibleAtStart=true per the dump). Deliberately hidden per the dump: demo, stars, 6th night (no FNAF2 save system yet). Frame coordinates map to the 720p screen as a pillarbox (scale 0.9375, 160 px bars), z-order follows the frame's instance order (static UNDER the logo/menu).
- **DEVIATION (labelled)**: the glitch trigger group was not located in the title events yet — a timed approximation (~every 7 s, one glitch frame for ~0.25 s) runs until the event is pinned.
- **Module mode in the core loop**: when the active module is not FNAF1, the loop owns the frame to the module (Tick + Render, no FNAF1 state machine/fades); B exits. A command-line arg naming a module ("fnaf2", …) overrides the pak-scan choice (Xenia/debugger args; per-game XEX builds will pick their module by construction).
- **Verified against the tool's Frame Layout composite** (frame_1_title.png + placement table): all menu/logo positions now use the hotspot-corrected left/top (logo (96,39), new game (86,437), continue (86,507), selector (33,512) — frame start has it on CONTINUE, night word (97,549), custom night (89,650)); the four TEXT objects (heading "Five Nights at Freddy's 2" word-per-line top-left, "v 1.033", "Press and hold delete to reset all data.", "©2014 Scott Cawthon") are drawn with the debug font at their composite positions (raw instance coords are junk; consolas-based glyphs later). The "Demo" watermark in the composite is a frame-renderer artifact — the events keep it hidden (DEMO? pinned 0).
- **FNAF2 office renders with panning** (frame 3 "Frame 1", 1600×768): A on the title switches to the office; the left stick pans the 1024-wide window across the 1600-wide room (0..576 world px, ~480 px/s). Drawn from the placement table: bg img_92, the "lights" strips (507), the wall piece (218), both wall LIGHT buttons (90/98), the desk row — table fan (293), plushies (601/604/603/606), mic (612), BB (610), toy bonnie (608), cupcake (555), golden fred (611) — with the viewport-space static over everything. Not drawn: all event-spawned objects (puppet, under-table Freddy, JJ, the "in office" poses, yellowbear, RWQFSFASXC), the mask/flip/camera overlays and the Halloween pumpkin.
- **AppServices gains `input`** (per-frame pad snapshot refreshed by the core) and the core now actually hands services to the active module (`module->Load`) on entering module mode — until then the stubs ran with empty services.
- Architecture decision recorded: separate XEX per game + shared static core.lib, each XEX shipping its own .spa (SPAFILE/XDBF with its own XACH achievements, via spaassembler); the in-binary selector is dropped (launcher.xex via XLaunchNewImage is optional later).

---

## v2.29 — streaming pak loader (built for Sister Location)

- **`PakLoader::LoadStreaming()`** — "sliding over the file": only the pak header + tables + name pool stay resident (a few dozen KB); each asset's blob is read at its table offset on first use. Textures upload to D3D on the first `FindTexture` and the staging buffer is freed (UMA: it then lives in the shared 512 MB pool); sounds are read + normalized per-sound on the first `FindSound` (RIFF peel / 8-bit expand / byte order — with a 4 KB **mini-vote at load time** replacing the whole-bank byte-order vote, and passthrough blobs like SL's mp3s correctly marked unplayable instead of submitted as garbage PCM).
- **`PreloadAsync(names, count)`** — a background worker thread (XDK: `CreateThread` + event + critical section; PC falls back to synchronous) runs the same ensure-ahead path, so room-to-room transitions can pull the next room's textures while the current frame renders. A `FindTexture` miss still loads synchronously, so the render can never see a half-loaded texture.
- **Scope (per decision): SL only.** FNAF1/2/3/4 stay on the eager `Load()` — their paks fit the 512 MB UMA pool comfortably; the eager path was refactored (`UploadTexture` extracted) but behaves identically. The SL module (stage 7) will boot through `LoadStreaming` and drive `PreloadAsync` from its room-to-room frame transitions. Dormant until then — FNAF1 boots exactly as before.
- **Soft pak scan at boot (`AppRegistry_ScanPaks`)**: probes every module's bundle (`game:\<PakName>`, fopen probe — reads only), prints a per-pak OK/not-found line to the log and the on-screen console, and parks the active module on one whose pak exists — FNAF1 has priority, then the first found. Missing paks never fail the boot: with only `fnaf1.pak` present the game starts FNAF1 exactly as before, and with nothing at all the existing missing-pak message box reports as usual. The pak is then loaded from the active module's `PakName()` instead of the hardcoded name.
- Rationale per the XDK docs (see docs/ARCHITECTURE.md): the games run from **HDD**, so `XFileCache` / `ReadFileScatter` / physical sort keys (all DVD-only) don't apply; a plain seek+read over an open file is the correct primitive.

---

## v2.28 — app foundation for FNAF 2 / FNAF 3 (core + modules)

- **The app is split into CORE + MODULES** (docs/ARCHITECTURE.md): the Xbox shell (D3D9 loop, SpriteBatch, XAudio2 mixer, XInput, fades, XContent wrappers) stays in main.cpp and the shared systems; each game becomes an `AppModule` (Name/PakName/Load/Unload/Tick/Render/WantsExit) talking to the core through `AppServices` (audio/pak/batch/text). The core never includes game headers; a module never owns the device.
- **Module registry** (`AppRegistry`): FNaF1Module (active — the game still runs directly from main.cpp at stage 1; `RequestExit()` prepared to replace the raw `exit(0)`), plus FNaF2Module / FNaF3Module placeholders that report their bundles (`fnaf2.pak` / `fnaf3.pak`) and render stub screens. Boot banner prints the active module.
- **FNAF2 and FNAF3 dumps taken with our CTFAK-CPP** — both exes read clean, the tool passed its first third-party-runtime test:
  - FNAF2: 27 frames (office 1600×768 with **751 groups**, "dream" 2500×768, "8bit" minigame hub, error/error 2, rare1 ×3, customize 80), 804 images, 66 wav, 452 objects.
  - FNAF3: 26 frames (office **2000×768** with 773 groups, cutscenes 190 groups, six 3072×2304 Atari minigame frames: BB/Mangle/Toy Chica/GFreddy/RWQFSFASXC/Marion, bad/good end), 1066 images, 70 wav, 577 objects.
  - Dumps live in `ctfak-cpp/build/Dumps/…`; per the dump-only-authority rule, stage 6/7 of the migration plan starts from these, not from any wiki.

---

## v2.27 — dump-verified Freddy 4B rule & Golden Freddy creepy screen

- **Freddy can't slip in from CAM 4B while you watch him** (groups 394/395 read from the dump): the 4B decision now requires the monitor up **and** `viewing != 42` (CAM 4B). The door-closed retreat to 4A additionally requires `viewing != 4` (CAM 4A) — so with the door closed, watching either east-hall camera parks him at the corner. (The wiki mentions only CAM 4B; the dump splits the rule across the two groups.)
- **Golden Freddy's kill screen rebuilt from the dump**: f14 "creepy start" is a full-screen dark face (img_545) with two img_547 twinkles at (510,192)/(804,196) — NOT the CAM 2B pose (img_571) we drew before. **His kill plays XSCREAM2 — a deliberate deviation from the dump** (the dump itself only uses XSCREAM2 on f15 "creepy end", the unreachable demo ending; its f14 is silent).
- **No screen shake for Bonnie/Chica**: the wiki claims the background shakes during their scares; the original has none — the jitter is the scare animation's own frames (user-verified against the original; the v2.18 verdict stands).
- **Office hallucination rebuilt to dump spec (groups 413-419)**: every ~20 s `Random(1000)==1` opens a 100-tick (~1.7 s) window; during it the IT'S ME overlay shows only on **~1-in-10 frames** (`Random(10)==1` per frame — the dump's rapid on/off chatter, not a continuous overlay), and **robotvoice (ch21) goes full volume** for the window (was: a whisper one-shot + continuous 1.5 s overlay). The overlay is drawn translucent (alpha 155/255, the static's coefficient-100 style — the dump does not export sprite-level ink). Per the dump this system is NOT tied to Golden Freddy — his sitting phase is silent (groups 420-425 play nothing), so the earlier golden-specific flicker/garble was removed.
- The v2.26 force-close stays for now, with a caveat: the v1.132 dump contains no force-close. f14 sits silently (~200 s failsafe), then lands on f5 "freddy" (XSCREAM + static + the Freddy flicker scare) and returns to the title. Say the word and we'll switch to that exact flow.

---

## v2.26 — scare looping, Golden Freddy force-close, Halloween sprite fix

- **Jumpscares loop like the original**: the scare frame cycles (Freddy 31, Foxy 25, Bonnie 11, Chica 16) now repeat for the whole scare instead of freezing on the last frame.
- **Golden Freddy force-closes the game**: per the original — instead of the normal Game Over screen, the game closes after his full-screen scare (~2.5 s), matching the wiki ("instead of being taken to the normal Game Over screen, the game will forcibly close"). Only avoidable by raising the Monitor in time.
- **Removed the mistaken office "lights" draw**: the img_608 string-lights image is the Halloween event decoration, not a door-light glow — it no longer appears when a door light is turned on.

---

## v2.24 — animation speeds pinned to the PC dump

- Confirmed the animation formula `fps = speed × 0.6` (÷60) against the original PC `application.json` (`frameRate: 60`), cross-checked with FNaF64 (which uses the same `speed_fps`). Pinned the speeds that were guessing instead of reading the dump:
  - **Static (noise)**: 24 FPS → speed 99 = 59.4 FPS.
  - **Desk fan** ("Active 6" anim 0, 3 frames): ~8 FPS → speed 99 = 59.4 FPS.
  - **REC light** ("Active 2" anim 0, `[7,5]`) and **cam-map blink** ("Active 9" anim 0, `[164,145]`): ~1.25 Hz → `speed 2` = 1.2 FPS via `CfAnimFrame`.
  - **Foxy sprint** ("Active 3" anim 51, 33 frames): linear stretch → speed 65 = 39 FPS (play once, hold last frame).
- Re-verified (already correct, no change): jumpscares (Freddy 65@50×31, Foxy 52@50×25, Bonnie 35@75×11, Chica 44@99×16), doors (50→30 FPS, 16 frames), IT'S ME (75→45 FPS, 4 frames).

---

## v2.23 — original lives/save system fix

- Removed the non-1:1 "lives" system (the original FNAF1 has none). A jumpscare no longer decrements lives or resets progress; death just returns to the title and Continue retries the same (unlocked) night.
- Fixed a progression bug: the night-5/6/7 stars (`beat5/beat6/beat7`) were also awarded on GAME OVER — dying on night 5/6/7 incorrectly unlocked the star. Now they are gated on `GAME_STATE_NIGHT_COMPLETE`.
- Save storage:
  - The save file is the original extension-less **`freddy`** (INI content) in both builds. The Live Safe build now reads/writes it at **`game:\save\freddy`** (absolute, next to the .xex) instead of the relative `save\` folder; the system build keeps the XContent content `freddy`.
  - `lives` removed from the `[freddy]` INI and from `GameProgress`.
- **Save import**: at boot the system build checks `game:\freddy` / `game:\save\freddy` for a valid loose `[freddy]` INI; when found it asks via an Xbox message box ("Do you want to import the save found in the game folder?"); on confirm it imports into the XContent save (`fnaf_save:\freddy`), shows "Import complete. Please restart the game.", then closes the game. No-op in Live Safe.

---

## v2.22 — Golden Freddy, camera audio, doors & remaining audio

**Doors + animation timer**
- Restored the open/close slide in normal (non-analog) mode. `DoorSystem::ToggleDoor`/`SetDoor` flip the logical `m_doorClosed` instantly (the AI reads it), while the visual position `m_doorAmount` is driven by a new `DoorSystem::Tick(dt)`, ticked from the main loop via `Game::TickDoors(1/60)`. Slide = 16 frames @ 30 FPS (~0.53 s), as in the original.
- Extracted the Clickteam animation timer into `include/CfAnimTimer.h` (`CfFramePeriod` / `CfAnimFrame` / `struct CfAnimTimer`), formula `fps = speed × 0.6` (`period = (100/speed)/60`). Static, wipe, flash, raise and the jumpscares now use it — `GameRender.cpp` no longer duplicates the pattern.

**Camera audio (1:1)**
- `onCameraChange(cam, reason)` now receives a `CAM_REASON_*` reason:
  - monitor up (`UP`) → `CAMERA_VIDEO_LOA` whir (`Snd::CAMERA_SWITCH`) + start `static`;
  - camera switch (`SWITCH`) → `blip3` (`Snd::BLIP`), static is not restarted
    (previously the whir played on EVERY switch — the "extra sound");
  - monitor down (`DOWN`) → `put down` (`Snd::PUT_DOWN`) + stop `static`.
- Removed the forced `onCameraChange(CAM_OFF)` from power-out (it would play "put down" on every blackout; `OnPowerOut()` already stops the static).

**Golden Freddy ("yellow bear")**
- Full sequence in `main.cpp` (`TickGoldenFreddy`): 1/100 poster roll on monitor drop → giggle #38 (`Laugh_Giggle_Girl_1` = `Snd::FREDDY_LAUGH_LONG`) on CAM 2B → appears in the office (img 573 @660,478) on monitor drop → ~5 s to raise the monitor, or he kills you.
- The kill reuses the jumpscare state with `ANIM_COUNT` as sentinel (`Game::DebugTriggerGoldenFreddy`): `RenderJumpscare` draws img 571 full-screen, `GetJumpscareDurationSec` gives ~2.5 s, `OnJumpscare` guards the name array.

**Remaining audio triggers**
- Kitchen oven `OVEN_DRAW` (ch10) — Chica in the kitchen, every ~80 s (groups 245-250).
- Camcorder `TAPE_EJECT` (ch6) on monitor-up (group 144).
- Power-out: `AMBIENCE2` (drone, group 271/286) + "Active 2" `COMPUTER_DIG` and `garble1/2/3`, cycling with Freddy's face flashes (`Game::GetPowerOutFaceState`).
- Freddy's nose honk `PARTY_FAVOR` — Y in the office (group 349).

**Remaining approximations**
- `robotvoice` (ch21) / `EerieAmbience` (ch18) still use a room-based heuristic in `TickAudioMixer`, not the exact `vol zone` (objInfo 136) overlap from the dump.
- The "creepy start/end" frames are shortened to ~2.5 s (the original "creepy start" lingers ~200 s before crashing).

---

## v2.21 — analog doors (DEV test feature)

- `DoorSystem::SetDoorAmount/GetDoorAmount` — continuous door position 0..1, logical "closed" (AI) = `amount >= 0.5`. DEV toggle `g_devAnalogDoor`; the original toggle logic is untouched. Also the DEV "lights as hold-button" mode.

---

## v2.20 — saves & achievements: two builds (system / local)

- **Inverted `FNAF_LIVE_SAFE` semantics** (it controls both `Progress.cpp` and `Achievements.cpp`):
  - **default (no macro) = "regular"** — touches the Xbox system: save via XContent (`XShowDeviceSelectorUI` + `XContentCreateEx`), achievements via `XUserWriteAchievements`, Y opens the **system** list (`XShowAchievementsUI`).
  - **`FNAF_LIVE_SAFE` = "Live Safe"** — does NOT touch the system: saves/achievements to a local `save\fnaf_save.ini` / `save\fnaf_ach.ini` next to the .xex, no XUserWriteAchievements/XShowAchievementsUI/XContent.
- **Storage in `Progress.cpp`** moved behind `StorageOpen`/`StorageClose` helpers (the XContent branch and the local `save\` branch with `_mkdir("save")`); `Load`/`Save`/`LoadAchieve`/`SaveAchieve` are shared by both.
- **Achievements**: added `Achievements::ShowSystemUI()` (system build → `XShowAchievementsUI(0)`; Live Safe → false). In `main.cpp`, Y on the title: `if (gi.yToggle && !g_ach.ShowSystemUI()) g_achScreen = true;`
- The in-game toast and achievement screen remain as a fallback in both builds.

---

## v2.19 — dB mixer + jumpscare fixes

**Audio: dB layer (Clickteam/DirectSound → XAudio2)**
- `AudioSystem` now stores channel volume in **dB**, not linear 0..1 amplitude (`m_channelVolumeDb[32]`, `SetChannelVolume(dB)`). `PlayOnChannel` plays at the channel's current level; `Play(...)` stays a linear-amplitude one-shot.
- Helpers in `AudioSystem.h`: `DbToAmplitude(dB)` (10^(dB/20)), `CFVolumeToDb(0..100)` (20·log10(v/100)), `AmplitudeToDb(...)`. Uses C89 `pow/log10`, no C99 `powf/log10f` (VS2010).
- All `SetChannelVolume` calls moved to dB via `CFVolumeToDb(orig 0..100)` — values can be changed 1:1 against the original events.

**Random / dynamic events**
- **Freddy's "got in" laugh** now **random** from #56/#57/#58 (random(1,3)) + `running fast3`, volume by distance (bathrooms 20/35, kitchen 30/40, E-hall 40/60, corner 60/75, right door 80/100) — groups 390-405.
- **Pirate song2** (ch13): every 80 s 1/30 while Foxy is in the cove; 15 while watching CAM 1C, 5 otherwise (groups 269/274/275).
- **Breaths** (ch14, #22-25): every 100 s 1/3 when Bonnie/Chica are at the door and the camera is up (groups 276-283).
- **Circus** (ch15, #29): every 100 s 1/30 (group 270).
- **Music box** (ch22, #30): when Freddy enters the kitchen (groups 399/400).
- **Phone call without the 2.5 s delay** — immediately on entering the office (groups 361-365), nights 6/7 silent.

**Jumpscare fixes**
- Removed the fake screen shake from `RenderJumpscare`/`RenderScareFlash` (the original scares are static; motion comes from the animation itself).
- Removed the IT'S ME overlay from the kill animations (it was baked into `RenderJumpscare` for everyone); IT'S ME now only through its own rare hallucination (`RenderItsmeFlash` / the DEV "IT'S ME" item).
- **Starts on frame 0**: `scareElapsed` increments AFTER the first frame, so Chica (60 FPS) no longer skips frame 0.

---

## v2.18 — random events (IT'S ME + Golden Freddy)

- **Footsteps by distance** (`OnAnimatronicMove`, group 198-244): Bonnie/Chica — `DEEP_STEPS` at 0.15 (far) / 0.30 (halls) / 0.40 (corners and doors), matching the original 10/30/40.
- **Freddy's laugh fixed**: movement now plays the `_1d/_2d/_8d` (#56/57/58) family in rotation, not `Laugh_Giggle_Girl_1` (#38 = Golden Freddy).
- **IT'S ME hallucination** — a rare flash: every ~20 s a 1/1000 roll (group 419); on success `WHISPERING` + a full-screen 4-frame cycle (`RenderItsmeFlash`, 12 Hz, Active 21 anim 0). Previously DEV-only.
- **Golden Freddy poster** (group 41/42/348): on monitor drop `random for pic` = random(1,100); when CAM 2B is empty and the roll < 2 — the "LET'S PARTY!" poster shows Golden Freddy's face (anim 75, handle 571). `GameRender::m_goldenRoll` (constructor -1, rolled in `RenderOffice`, read in `RenderCamera`). Bonnie/Chica in the frame take priority.

---

## v2.17 — DEV/debug menu

- **`Start + B`** opens the DEV menu from any state (B/Y closes):
  - **God mode** (A) — no power drain, no attacks (`Game::SetDebugGodMode`).
  - **Jump to night N** — instant start of any night 1..7.
  - **Force 6 AM** (`Game::DebugForceNightComplete`).
  - **Force power out** (`Game::DebugTriggerPowerOut`).
  - **Trigger jumpscare** — Freddy/Bonnie/Chica/Foxy + **Golden Freddy** (the distinct `Laugh_Giggle_Girl_1` giggle + the full-screen 571 flash).
  - **Sound test** — 22 sounds (`DEV_SOUNDS` in main.cpp).
  - **Unlock / Reset achievements** (`Achievements::UnlockAll/ClearAll`) + **Console ON/OFF** (the on-screen log; messages are always duplicated to the VS output via `printf`).
  - List of all 17 frames (storyboard).
- The DEV menu is also a **hidden title-menu entry** (press Up on the title → hidden position, A opens; `MENU_OPT_DEV` with no text/arrow).
- **Freddy "endo-head" flicker** (img_442) added to the title (`IMG_MENU_FLICK3`).
- New methods: `Game::SetDebugGodMode/DebugForceNightComplete/DebugTriggerPowerOut/DebugTriggerJumpscare`, `Achievements::UnlockAll/ClearAll`, `GameRender::RenderDevMenu`.

---

## v2.16 — audio mixer (1:1)

- **Channel volume** in `AudioSystem`: `PlayOnChannel` / `SetChannelVolume` (re-applied to a live voice), 32 channels — matching the original `Speaker` channels.
- **Office on channels** (`frame_3` group 15): `BuzzFan` (ch1), `ColdPresc B` (ch2), `BallastHum` (ch3), plus the proximity loops `robotvoice` (ch21, muted) and `EerieAmbience` (ch18, muted).
- **`TickAudioMixer`** every frame in the office: fan 25/10 by camera, hum muted by camera/light, phone 100/50/0 (viewing/mute), proximity ambience (robotvoice/EerieAmbience rise as animatronics approach the doors/office).

---

## v2.15 — transitions/fades + sound

**Transitions and effects**
- **Frame fades** — a `ScreenFade` transition machine in `main.cpp`: black overlay with alpha, 1:1 durations from `docs/FRAME_TRANSITIONS.md` (disclaimer 1010/1010, "what day" 1010 out, "next day" 1010 in/900 out, gameover 1010 in, newspaper 2000/2000; menu/office/jumpscare — hard cut). `GameRender::DrawFade(alpha)`, logic freezes during fade-out.
- **Disclaimer like the original** — auto-advance after ~40 s, skip with any button (A/Start/B) after a short lock, no "PRESS START", 1010 ms fade-in/out.

**Save**
- **Device selector** (`XShowDeviceSelectorUI`) moved to the correct async pattern (XOVERLAPPED + `XHasOverlappedIoCompleted` + `XGetOverlappedResult`); fixed the `NULL`-overlapped bug that made the dialog not appear. Shows once at load (after the `.pak` check).

**Sound (1:1)**
- **Newspaper no longer hangs** — a separate `adCounter` (the menu used to zero the shared `menuFrameCounter` every frame).
- **Ambience starts AFTER the fade**, not during the blackout (edge detectors `g_officeAmb` / `g_menuAmb` / `g_nightBlip`).
- **`blip3` on the night-number card** ("what day", group 2) — 1:1.
- **Phone only in the office** — `TickPhoneCall` gates on `GAME_STATE_PLAYING` (the call used to leak onto the newspaper).
- **`robotvoice`** — removed the wrong loud loop; per the dump it starts muted (vol 0) and only rises via proximity triggers (not ported).
- **Full sound map** in `docs/AUDIO.md` (106 events, 53 samples, `Speaker` act #1/#11/#12/#17 semantics, channel/volume map).

---

## v2.14 — achievements

- **In-game achievements** (`Achievements.h/.cpp`): 10 achievements from `achievements.xml`, unlock via triggers, progress in `fnaf_save:\fnaf_ach.ini`, title screen (Y) + toast.
- **Two builds** via `#define FNAF_LIVE_SAFE` in `Achievements.cpp` (inverted in v2.20): default — system (`XUserWriteAchievements`, works on RGH/JTAG), with the macro — purely local (`save\` next to the .xex).
- **Menu sound restored** (the lost `g_audio.Play` on the disclaimer→menu transition).

---

## v2.8 — Perspective (clean-room shader)

- **Ported the HWA shader** `RPanorama.fx` (parabola) instead of the wrong sine: render target + `SpriteBatch::BeginSceneCapture/EndSceneCapture/DrawPerspective`; ps_3_0 in `SpriteBatch.cpp`.
- **`Resolve()`** moved to the real 10-argument XDK signature.
- **Disabled auto depth-stencil** (not needed, frees EDRAM for the capture RT).
- The perspective tuner reworked for the shader (ZOOM/CENTER_Y/CURVE).

---

## Earlier (base)

- Xbox-only XContent save (`[freddy]` INI, `fnaf_save.ini`), Delete-key wipe, DEMO = dead code.
- Full port of the frames/sprites/HUD: office, cameras, power-out, jumpscares, perspective, tablet, night flow — from the CTFAK dumps (`docs/*.md`).

---

## Remaining for full 1:1 (fine-grained audio tuning)

The mixer is done (dB layer + channels); only the rarest/niche items remain:

1. ~~Footstep distance (`deep steps` 10..40 by room, mute when overlapping).~~
2. ~~Freddy's kitchen music (ch22 music box) and pirate song (ch13).~~
   ~~Oven (ch10)~~ — now ported (plays when Chica is in the kitchen, v2.22).
3. ~~Golden Freddy giggle #38 + jumpscare~~ — full auto-activation done in v2.22 (poster → giggle on CAM 2B → office appearance → creepy kill).
4. ~~Phone call without delay~~ — removed (v2.19).
5. ~~Camcorder/tape-eject (ch6) on monitor-up (group 144)~~ — wired in v2.22.
6. **Ch16/ch24 proximity grading** — done by room on entry (v2.19); the "walk into the office" (`yellow bear`/Freddy inside) remains an approximation, as does the exact `vol zone` overlap for ch18/ch21.

We do not generate the SPA or sign the title (external tool/signing).
