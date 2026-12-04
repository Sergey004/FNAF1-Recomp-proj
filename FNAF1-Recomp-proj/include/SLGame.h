/**
 * SLGame.h: v2.65 — Sister Location game state, wave 1.
 *
 * Implements the pinned movement/game-flow model (docs/SL_MECHANICS.md; dump:
 * Dumps/Sister Location, 36 frames): rooms ARE frames (the window is
 * 1280x720, rooms are wider and pan — "you are the camera" with the
 * Perspective-eased tween), room-to-room travel is the global `go to`
 * counter armed by gameplay + the frame-4 "load" router (200 ms), in-room
 * movement = W-hold progress (the 15-tick crawl latch, Shift = the fast/
 * loud variant), and the Script Event spine drives the voice script.
 *
 * Wave 1 plays the core chain: Warning -> title -> Elevator (the ride) ->
 * the Main Hub (vent picks) -> the walk rooms (Ballora with the dance,
 * Funtime with the flash) -> Baby's Room -> win night -> tv show -> Girl
 * Voice -> the next night. The scripted content (HandUnit beats per night,
 * the P&S face buttons, the breaker task, Under Desk, the scooping chain,
 * the custom night, the 8-bit game) is labeled skeleton for the next waves.
 *
 * The class stays engine-free (the FNaF2Game contract).
 */

#ifndef SL_GAME_H
#define SL_GAME_H

#include "Types.h"
#include "Progress.h"    // GameProgressSL (the "sl" save struct)

namespace fnaf {

struct SLInputs {            // translated from GameInput by the module
    // v2.157: the official console scheme (docs/SL_MECHANICS.md §8).
    // The left stick walks, the right stick drives the virtual cursor,
    // A is the single "interact" button (the dump's Fusion Player control
    // 16 + the cursor proxy over the target), B steps back, LB/RB are the
    // shoulder actions (LB + the stick up = the scurry, the dump's Shift).
    bool aPressed;           // interact / confirm (edge)
    bool bPressed;           // back (edge)
    bool xPressed;           // shock/action (edge)
    bool yPressed;           // extras-heavy action (edge)
    bool lbPressed, rbPressed;
    bool upPressed, downPressed, leftPressed, rightPressed;
    bool aHeld;              // A held (the task fill / the flash hold)
    bool bHeld;              // B held (the "step back" hold)
    bool lbHeld, rbHeld;     // the shoulder levels
    bool wHeld;              // the walk hold (the LS up)
    bool backHeld;           // the LS down (the dump's S)
    bool shiftHeld;          // LB + the LS up (the dump's Shift = the scurry)
    bool flasherPressed;     // A edge (the Funtime's Flash Beacon)
    f32  moveX, moveY;       // the LEFT stick (-1..1)
    f32  aimX, aimY;         // the RIGHT stick (-1..1) = the virtual cursor
    SLInputs() : aPressed(false), bPressed(false), xPressed(false),
                 yPressed(false), lbPressed(false), rbPressed(false),
                 upPressed(false), downPressed(false), leftPressed(false),
                 rightPressed(false), aHeld(false), bHeld(false),
                 lbHeld(false), rbHeld(false), wHeld(false), backHeld(false),
                 shiftHeld(false), flasherPressed(false),
                 moveX(0.0f), moveY(0.0f), aimX(0.0f), aimY(0.0f) {}
};

struct SLAudioHooks {
    void (*play)(const char* sample, bool loop, i32 channel, i32 volume);
    void (*stop)(const char* sample);
    void (*channelVolume)(i32 channel, i32 volume);
    // v2.158: "is the voice still playing?" - the prologue's stage machine
    // advances when the dump's "the sound finished" (System -6) fires
    bool (*playing)(const char* sample);
    // the music fades by channel volume; pan is the Ballora side cue
    void (*pan)(i32 channel, i32 panValue);                      // -100..100
    SLAudioHooks() : play(0), stop(0), channelVolume(0), playing(0), pan(0) {}
};

class SLGame {
public:
    // the storyboard slots ARE room frames (the dump's order == slots here)
    enum Screen {
        SCR_WARNING   = 0,    // frame 0 (the legal splash; INI load there)
        SCR_TITLE     = 1,    // frame 1
        SCR_ELEVATOR  = 2,    // frame 2 (1900x1000, the ride)
        SCR_VENT      = 3,    // frame 3 (1700x1000)
        SCR_LOAD      = 4,    // frame 4 (the travel router, 200 ms)
        SCR_HUB       = 5,    // frame 5 (the Circus Control, 1900x1000)
        SCR_BABY      = 6,    // frame 6 (Baby's gallery, 1700x900)
        SCR_TOVENT    = 7,    // frame 7 (100 ms hop -> Elevator)
        SCR_BALLORA   = 8,    // frame 8 (2200x1100, the dance)
        SCR_BREAKER   = 9,    // frame 9
        SCR_FUNTIME   = 10,   // frame 10 (Foxy flash)
        SCR_PS        = 11,   // frame 11 (Parts and Service)
        SCR_WINNIGHT  = 12,   // frame 12 (Jingle_4b + INI current += 1)
        SCR_UNDERDESK = 13,   // frame 13 (Bidybab eye-match)
        SCR_DEATH     = 14,   // frame 14 (the 8-bit death router)
        SCR_GAMEOVER  = 15,   // frame 15 (the per-night respawn router)
        SCR_CUTN4     = 16,   // frame 16 (the first-launch Baby monologue)
        SCR_INTRO4    = 17,   // frame 17 (the night-4 start card)
        SCR_EXTRAS    = 18,   // frame 18
        SCR_PS2       = 19,   // frame 19 (night 5, Ennard)
        SCR_SCOOPING  = 20,   // frame 20 (night 4 end scene)
        SCR_REDFADE   = 21,   // frame 21
        SCR_BATHROOM  = 22,   // frame 22 (night-5 mirror scene)
        SCR_CREDITS   = 23,   // frame 23
        SCR_TVSHOW    = 24,   // frame 24
        SCR_GIRLVOICE = 25,   // frame 25 (the line_1..6 interludes)
        SCR_GAME8BIT  = 26,   // frame 26 (the 12800x720 platformer)
        SCR_FINAL     = 27,   // frame 27 (night 5 encounter)
        SCR_KEYPAD    = 28,   // frame 28 (the keycard keypad)
        SCR_CUSTMENU  = 29,   // frame 29
        SCR_CUSTWAIT  = 30,   // frame 30 (2 s loader)
        SCR_CUSTLEVEL = 31,   // frame 31 (the custom-night office)
        SCR_CUSTDEATH = 32,   // frame 32
        SCR_CUSTWIN   = 33,   // frame 33
        SCR_CUST8BIT  = 34,   // frame 34
        SCR_FINALCS   = 35    // frame 35
    };

    SLGame();

    void ResetToTitle();
    void Tick(f32 dt, const SLInputs& in);
    void GoTo(i32 code);              // arm the global "go to" counter
    void ArmRouter();                 // fade + 200 ms -> SCR_LOAD consume

    SLAudioHooks audio;

    // v2.78: streaming preload hook — the module routes it to
    // PakLoader::PreloadIndices with the room-sorted pak's per-frame index
    // list (sisterlocation::frameImages). The game fires it inside the
    // dump's own transitions (the elevator ride, the load-router trip, the
    // vent crawl), so the next room streams in BEHIND dump-faithful
    // visuals — no invented loading screens. Null = no-op (offline probe).
    void (*preloadFrame)(i32 frame);   // frame == the Screen enum value

    // ---- state for the module renderer ----
    Screen GetScreen()    const { return m_screen; }
    f32    GetTime()     const { return m_time; }
    i32    GetNight()     const { return m_night; }
    i32    GetOptionSelected() const { return m_optionSelected; }
    f32    GetPan()       const { return m_pan; }
    f32    GetPanTarget() const { return m_panTarget; }
    f32    GetCardT()     const { return m_cardT; }
    // v2.161: the time since the current FRAME started (the CTF runtime
    // restarts every object's animation with the frame) — the wave-2
    // screens' animation clock.
    f32    GetFrameT()    const { return m_frameT; }
    i32    GetGoTo()      const { return m_goTo; }
    i32    GetScriptEvent() const { return m_scriptEvent; }
    i32    GetPick()      const { return m_psPick; }        // the P&S button pick
    f32    GetDeskHold()  const { return m_deskHold; }      // the eye-match fill

    // ---- v2.161: the wave-2 screens' camera + the overlays' alpha ----
    // The dump's frames 17/26/35 are bigger than the 1280x720 window and
    // the CTF runtime scrolls them: the "set scroll position" action
    // (Game act #7) puts the viewport's top-left at the marker object's
    // position MINUS half the viewport - the same convention the FNAF3
    // and FNAF4 minigames use (their "watch screen" marker sits at the
    // viewport's centre).  The black overlays ("black", "black 2",
    // "fade") are drawn with the alpha the dump's alterables drive
    // ("set ink coefficient" = the object's alpha).
    f32    GetCamX()      const { return m_camX; }
    f32    GetCamY()      const { return m_camY; }
    // the alpha the dump's events give an overlay object on the current
    // screen; -1 = the object's own alpha (the dump's `blend` byte).
    i32    WaveOverlayAlpha(const char* name) const;
    // the final cutscene's parallax (the dump's frame 35 groups 1/7)
    f32    GetParallaxA() const { return m_parallaxA; }
    f32    GetParallaxB() const { return m_parallaxB; }

    // the walk model
    i32    GetProgress()  const { return m_progress; }
    i32    GetDistance()  const { return m_distance; }     // Ballora hearing
    i32    GetLeftPan()   const { return m_leftPan; }      // her side cue
    f32    GetFlashCharge() const { return m_flashCharge; }// Funtime
    i32    GetFoxyDist()  const { return m_foxyDist; }
    i32    GetNotch()     const { return m_notch; }        // the vent 100-tick notches
    i32    GetVentGoing() const { return m_ventGoing; }
    // the breaker task (the dump's frame 9): the panels done and the
    // current panel's fill - the renderer shows the raised lever while
    // a panel is being filled
    i32    GetBrkPanel()  const { return m_brkPanel; }
    f32    GetBrkFill()   const { return m_brkFill; }
    bool   IsJumpscared() const { return m_scareT > 0.0f; }

    // ---- v2.157: the virtual cursor ----
    // The PC build moves an invisible 2x2 px proxy with the mouse and the
    // game hit-tests it against the clickable objects (the Active collision
    // condition); the console build moves the same proxy with the RIGHT
    // stick. The port keeps the cursor in the 1280x720 screen space (a
    // console pointer) and converts it into the room's own space for the
    // hit test, so the panning rooms stay correct.
    f32    GetCurX()      const { return m_curX; }
    f32    GetCurY()      const { return m_curY; }
    bool   GetCurVisible() const { return m_curVisible; }
    void   SetCurSpeed(f32 s) { m_curSpeed = s; }
    f32    GetCurSpeed()  const { return m_curSpeed; }
    void   SetCurWrap(bool w) { m_curWrap = w; }
    bool   GetCurWrap()   const { return m_curWrap; }
    // is the cursor over one of the dump's clickable objects?
    bool   CursorOver(i32 hotId) const;
    // the id of the object under the cursor (SLHOT_NONE when none)
    i32    CursorHit() const;
    // v2.157: the audit/test hook — put the virtual cursor over one of the
    // dump's clickable objects (the offline harness and the beat test drive
    // the contextual interactions with it)
    bool   DebugCursorTo(i32 hotId);
    // v2.158: the audit/test hook — kill the player (the jumpscare clock),
    // so the harness can exercise the death -> resume route
    void   DebugScare(i32 img = 0) { m_scareT = 0.001f; m_scareImg = img; }

    // the fnaf_sl save bridge
    // v2.155: the audit hook — jump straight to a screen (the headless
    // harness captures the wave-2 frames; the game itself never calls it).
    void DebugJump(i32 screen) { m_screen = (Screen)screen; m_cardT = 0.0f; }
    void ApplyProgressSL(const Progress::GameProgressSL& p);
    void FillProgressSL(Progress::GameProgressSL& p) const;
    bool ConsumeSaveDirty() { const bool d = m_saveDirty; m_saveDirty = false; return d; }
    void WipeSave();
    bool IsBeat1() const { return m_beat1; }   // extras unlocked
    bool IsBeat3() const { return m_beat3; }   // custom unlocked

    // v2.91 finale-wave state for the overlays
    i32  GetCustRow()   const { return m_custRow; }
    i32  GetCustDiff(i32 i) const { return (i >= 0 && i < 10) ? m_custDiff[i] : 0; }
    bool GetCustDoor(i32 i) const { return (i >= 0 && i < 3) ? m_custDoor[i] : false; }
    bool GetCustLane(i32 i) const { return (i >= 0 && i < 3) ? m_custLane[i] : false; }
    i32  GetCustHour()  const { return m_custHour; }
    i32  GetFinalHour() const { return m_finalHour; }
    bool GetFinalCue()  const { return m_finalCue; }
    i32  GetGirlLine()  const { return m_girlLine; }

    // v2.158: the prologue's stage (the dump's frame 16 "stage" counter)
    i32  GetCutStage() const { return m_cutStage; }

private:
    void Sfx(const char* s, bool loop, i32 ch, i32 vol);
    void SfxStop(const char* s);
    void SfxPan(i32 ch, i32 pan);
    // v2.157: the right stick moves the virtual cursor (the console scheme)
    void TickCursor(f32 dt, const SLInputs& in);
    // the screen point -> the room's own space (the rooms are scaled to the
    // window and pan sideways)
    void ScreenToRoom(i32 screen, f32 sx, f32 sy, f32& wx, f32& wy) const;
    // the hotspot table of the current screen
    const void* HotTable(i32 screen, int& count) const;
    void TickWarning(f32 dt, const SLInputs& in);
    void TickTitle(const SLInputs& in);
    void TickElevator(f32 dt, const SLInputs& in);
    void TickVent(f32 dt, const SLInputs& in);
    void TickHub(f32 dt, const SLInputs& in);
    void TickBallora(f32 dt, const SLInputs& in);
    void TickFuntime(f32 dt, const SLInputs& in);
    void TickBreaker(f32 dt, const SLInputs& in);
    void TickBreakerHold(f32 dt);            // the wave-1 task hold
    void TickPS(f32 dt, const SLInputs& in); // the face-button task
    void TickDesk(f32 dt, const SLInputs& in); // Under Desk (eye-match)
    void TickExtras(f32 dt, const SLInputs& in);
    void TickChain(f32 dt, const SLInputs& in); // scooping/redfade/bathroom
    void TickBaby(f32 dt, const SLInputs& in);
    void TickToVent(f32 dt);
    void TickWinNight(f32 dt);
    void TickTvShow(f32 dt);
    void TickGirlVoice(f32 dt);
    void TickDeath(f32 dt, const SLInputs& in);
    void TickGameOver(f32 dt, const SLInputs& in);
    // v2.158: the resume routes (the dump's frame 15 groups 19-23) - the
    // game over hands over to this, not to a separate death screen
    void ResumeFromDeath();
    void TickLoad(f32 dt);
    // v2.91 finale wave (frames 17/27/29-35)
    void TickIntro4(f32 dt, const SLInputs& in);   // the night-4 card -> P&S
    void TickCutN4(f32 dt, const SLInputs& in);    // the prologue (frame 16)
    void TickFinal(f32 dt, const SLInputs& in);    // the Final Encounter
    void TickCustMenu(f32 dt, const SLInputs& in); // the ten AI levels
    void TickCustWait(f32 dt);                     // the 2 s loader
    void TickCustLevel(f32 dt, const SLInputs& in);// the custom office
    void TickCustDeath(f32 dt);                    // 2 s -> menu
    void TickCustWin(f32 dt);                      // 8bit first / menu
    void TickCust8bit(f32 dt, const SLInputs& in); // the first-win cutscene
    void TickFinalCS(f32 dt, const SLInputs& in);  // the custom final cutscene
    void TickGame8Bit(f32 dt, const SLInputs& in); // v2.161: the 8-bit Baby Game
    void TickWalkRoom(f32 dt, const SLInputs& in);   // the shared walk skeleton
    void NightStart();                                // the presets per night

    Screen m_screen;
    i32    m_night;          // the dump's "night 2" counter (1..6)
    i32    m_optionSelected;
    bool   m_started;        // a night is in progress
    i32    m_dieRoute;       // the game-over resume "go to" code

    // the router
    i32    m_goTo;           // the global counter armed by gameplay
    i32    m_scriptEvent;    // the voice-script index
    i32    m_print;          // text printing (blocks travel)
    f32    m_loadT;          // the 200 ms consume tick (5 hits = 1 s)

    // the pan tween ("you are the camera")
    f32    m_pan;
    f32    m_panTarget;

    // the walk model (docs §3): the crawl latch + progress
    i32    m_crawl;          // the 15-tick W-latch
    bool   m_wHeldOnce;      // the 2 s arm
    bool   m_wPrev;          // the walk's previous state (the press edge)
    bool   m_walkEdge;       // the walk was pressed this frame
    f32    m_wArmT;
    i32    m_quick;          // the "quick count" accumulator (>= 5 -> +1)
    i32    m_progress;
    i32    m_notch;          // vent alt1 (100 ticks per notch, 10 to pass)
    i32    m_ventGoing;      // the vent exit id 1..3
    f32    m_stepSndT;

    // Ballora (docs §4): `distance` = how much she heard you
    i32    m_distance;
    bool   m_moving;         // she is advancing (after 5 s continuous walk)
    f32    m_contWalkT;
    i32    m_leftPan;        // -100..100 (her side)
    bool   m_dancer;         // created at progress >= 400
    f32    m_panT;
    f32    m_moveT;          // the 30 ms hearing-decay tick
    f32    m_sideT;          // v2.74: her 3 s side-change roll (own timer)
    f32    m_walkTickT;      // v2.74: the 100 ms walk tick (+1 distance)
    i32    m_dirSide;

    // Funtime (docs §4): the Space flash attracts Foxy
    f32    m_flashCharge;    // 0..50 (2 s refill)
    i32    m_foxyDist;
    bool   m_foxyApproach;
    f32    m_foxyRollT;
    i32    m_foxyPos;        // 0..2 (position 1/2/3)
    f32    m_foxyPosT;
    bool   m_backwards;      // the backwards trip flag
    bool   m_haveKeycard;

    // Elevator: the ride state machine (stop elevator 0..4)
    i32    m_elevatorState;
    f32    m_elevatorT;      // the movement anim clock
    f32    m_elevButtonT;

    // ---- v2.66: the task rooms (the dump's group digests) ----
    // Breaker Room (frame 9): the reboot = hold A on the panel to fill
    // 100 per panel, 3 panels; the Funtime-Freddy counter rises with the
    // noise you make (steps, the door on entry, ...); his win at >= 7.
    i32    m_brkPanel;       // 0..3 panels done
    f32    m_brkFill;        // the current panel fill 0..100
    i32    m_brkFreddy;      // his approach counter (the Freddy counter)
    f32    m_brkRollT;       // the 3.5 s noise roll
    f32    m_brkAnimT;       // his pose anim

    // Parts and Service (frame 11): the Script Event button chain
    // (begin at 150; the clicks advance it; the 120 s timer threat + the
    // Bonnie puppets spawn at the spawn triggers when it expires)
    // + P&S 2 (frame 19) night 5: Ennard.
    f32    m_psTimer;        // the 120 s countdown (kill at 0)
    i32    m_psPuppets;      // spawn counter
    i32    m_psPick;         // the D-pad button pick 0..8
    bool   m_psPuppet1, m_psPuppet2;   // live
    f32    m_psPup1T, m_psPup2T;       // hide-off ticks
    i32    m_psKill;

    // Under Desk (frame 13): the eye-match (keep the cursor over the face
    // spot while "hello_in_there" plays); fail = jumpscare -> death
    f32    m_deskHold;       // hold time on the spot
    f32    m_deskTotal;      // the sequence
    bool   m_deskPeek;

    // the shared scare/death pieces
    f32    m_scareT;         // active jumpscare clock (0 = none)
    i32    m_scareImg;       // which scare art
    f32    m_previewT;       // v2.74: the EXTRAS jumpscare preview (never
                             // routes to the game over)
    f32    m_cardT;          // per-screen timer
    f32    m_frameT;         // v2.161: the time since the frame started
    Screen m_lastScreen;     // v2.161: to reset m_frameT on a frame change
    f32    m_time;

    // the win / girl-voice lines
    f32    m_winT;
    f32    m_tvT;
    f32    m_girlT;
    i32    m_girlLine;       // v2.91: frame 25 — the line index 1..6

    // v2.158: the prologue (the dump's frame 16 "Night 4") — the stage
    // counter, the stage clock and the voice of the current stage.  The
    // stages and their rules come from the dump (include/SLCut.h).
    i32    m_cutStage;
    f32    m_cutT;           // the current stage's clock (s)
    char   m_cutVoice[48];   // the voice of the current stage
    bool   m_intro4Continue; // the dump's "4 continue" (resume at stage 11)

    // v2.91 finale wave: the Final Encounter (frame 27) — Ennard's night;
    // the hour counter (60 s/hour, the dump's hour model) + the approach
    // rolls (hide on the cue or die); hour 6 = B_final_16 + beat3 unlock
    f32    m_finalT;
    i32    m_finalHour;
    f32    m_finalRollT;
    bool   m_finalCue;       // Ennard is at the vent — hide now
    f32    m_finalHideT;

    // v2.91 custom night (frames 29-35): ten AI levels, three defended
    // lanes (Ballora left door, Funtime Foxy right door, Lolbit vent)
    i32    m_custRow;
    i32    m_custDiff[10];
    f32    m_custHourT;
    i32    m_custHour;
    f32    m_custRollT[3];
    bool   m_custLane[3];
    bool   m_custDoor[3];    // the door/vent toggles (LB/RB/Y press)
    i32    m_custWins;
    bool   m_cust8bit;       // the first-win 8-bit cutscene was played

    // v2.157: the virtual cursor (the console scheme: the right stick)
    f32    m_curX, m_curY;   // the 1280x720 screen space
    f32    m_curSpeed;       // px/s (the "cursor speed" setting)
    bool   m_curWrap;        // the wraparound at the screen edges
    bool   m_curVisible;     // the screens that show the cursor sprite

    // v2.161: the wave-2 screens' camera (the viewport's top-left in the
    // frame's world) + the black overlays' alpha (the dump's alterable
    // ramps) + the final cutscene's parallax offsets
    f32    m_camX, m_camY;
    i32    m_inkBlack;       // frame 17's "black"  (the slow fade-in)
    i32    m_inkBlack2;      // frame 17's "black 2" (the 3 s cover)
    i32    m_inkIntro;       // frame 17's "Active" (the 1252 art layer)
    i32    m_inkFinal;       // frame 35's "Active" (the black over the pan)
    bool   m_fadeAlive;      // frame 26's "fade" overlay (destroyed at 51)
    bool   m_panOn;          // frame 35: the pan runs (focus.alterable[0])
    f32    m_parallaxA;      // frame 35: the "Active 3" layer's offset
    f32    m_parallaxB;      // frame 35: the "Active 4"/"Active 8" offset

    // the fnaf_sl save state (keys: current/intro/beat1/beat3/keycard/104)
    bool   m_saveDirty;
    i32    m_current;        // INI current (the night 1..5 the save holds)
    bool   m_intro;          // INI intro (night-4 intro seen)
    bool   m_beat1, m_beat3; // extras / custom unlocked
    // v2.158: the dump's "night 2 checkpoint" (frame 8 group 80 sets it
    // when the Ballora Gallery is entered) - the game over routes a
    // night-2 death BEFORE the checkpoint to the win night instead of
    // resuming the night
    bool   m_night2Checkpoint;
    bool   m_keycard;        // star 2
    i32    m_endsceneno;
    bool   m_star104;
};

} // namespace fnaf

#endif // SL_GAME_H
