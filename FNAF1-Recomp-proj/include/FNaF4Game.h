/**
 * FNaF4Game.h: v2.61 — FNAF4 game state, wave 1 (playable night loop).
 *
 * Implements the bedroom-frame digest (Events/frame_3_level_events.txt,
 * 480 groups): the follow-state machine (center / left door / right door /
 * closet / bed), the four threat lanes (Nightmare Bonnie/Chica doors with
 * the listen-for-breathing defense, Nightmare Foxy's closet with the
 * forced flashlight, Nightmare Freddy's bed counter), Nightmare Fredbear
 * (night 5+), the paranoia black-flash pipeline, the hour clock (raw-ms
 * timers — 60 s per hour) and the jumpscare flow. Timer convention: the
 * dumped "timer N" values are RAW MILLISECONDS (the project-wide reading;
 * the dump's "~Ns" labels divide by 50 and read 20x long).
 *
 * The class stays engine-free: input arrives as plain fields, audio runs
 * through callbacks owned by the module (the FNaF2Game contract).
 */

#ifndef FNAF4_GAME_H
#define FNAF4_GAME_H

#include "Types.h"
#include "Progress.h"    // v2.64: GameProgressF4 (the "fn4" save struct)
#include "ScreenFade.h" // v2.76: the CFT frame-transition model

namespace fnaf {

// v2.175: the FNAF4 controls follow the CONSOLE layout (the user's
// table): look left/right = the left stick, move to the doors/closet = A,
// move back = B, the flashlight = X, look at the bed = D-pad down, hold
// the door = RT, honk Freddy's nose = Y, move in the minigames = the left
// stick.  The dump itself is the PC build (the keyboard/mouse), so the
// console mapping is an adaptation — documented as such.
struct FNaF4Inputs {         // translated from GameInput by the module
    bool aPressed;           // confirm (edge, title) / "move to the doors"
    bool aHeld;              // the title's hold
    bool xHeld;              // v2.175: the FLASHLIGHT (the peek hold)
    bool rtHeld;             // v2.175: hold the door shut
    bool yPressed;           // v2.175: honk Freddy's nose
    bool bPressed;           // "move back" (edge) / get up
    bool upPressed, downPressed, leftPressed, rightPressed;
    f32  lookDir;            // the left stick X: look left/right
    f32  lookDirY;           // the left stick Y: up/down

    FNaF4Inputs() : aPressed(false), aHeld(false), xHeld(false), rtHeld(false),
                    yPressed(false), bPressed(false),
                    upPressed(false), downPressed(false),
                    leftPressed(false), rightPressed(false),
                    lookDir(0.0f), lookDirY(0.0f) {}
};

// Audio hooks the module fills (all optional). Volumes are 0..100
// Clickteam-style; the module converts and routes to its channels.
struct FNaF4AudioHooks {
    void (*play)(const char* sample, bool loop, i32 channel, i32 volume);
    void (*stop)(const char* sample);
    void (*channelVolume)(i32 channel, i32 volume);
    FNaF4AudioHooks() : play(0), stop(0), channelVolume(0) {}
};

class FNaF4Game {
public:
    enum Screen {
        SCR_DISCLAIMER = -1,
        SCR_TITLE      = 0,   // frame 1 "titlescreen"
        SCR_NIGHTSTART = 1,   // frame 2 "what night" card
        SCR_BEDROOM    = 2,   // frame 3 "level"
        SCR_NIGHTWIN   = 3,   // frame 5 "night win" (the 6 AM clock digits)
        // v2.64: the dump's full flow (jumps = storyboard slots: 0 level,
        // 1 game over, 2 what night, 3 night win, 4 title, 5 intro plush,
        // 6 plush game, 7 lockbox, 8 game over 2, 9 extras, 10 load extras,
        // 11 disclaimer, 12 Cutscenes, 13 ending, 14 test, 15 nightmare
        // jumpscare, 16 demo, 18 BB game)
        SCR_GAMEOVER   = 4,   // frame 4: death -> 7 s -> title
        SCR_GAMEOVER2  = 5,   // frame 8: the minigame catch -> what night/extras
        SCR_INTRO      = 6,   // frames 6/17: the minigame intros (6 s / A)
        SCR_PLUSH      = 7,   // frame 7: Fun with Plushtrap
        SCR_LOCKBOX    = 8,   // frame 9: the unlock box (after night 7)
        SCR_LOADX      = 9,   // frame 11: instant -> lockbox
        SCR_EXTRAS     = 10,  // frame 10
        SCR_CUTSCENE   = 11,  // frame 12: the walkable house scenes
        SCR_ENDING     = 12,  // frame 13: the typewriter dialogue
        SCR_TEST       = 13,  // frame 14: the test-room skip
        SCR_NJSCARE    = 14,  // frame 15: the nightmare jumpscare hold
        SCR_BB         = 15,  // frame 18: Fun with Balloon Boy
        SCR_DEMO       = 16   // frame 16: the demo attract hold (100 s -> game over)
    };

    // the follow states (dump follow.alterable[0] values kept as comments)
    enum Pos {
        P_CENTER = 0,    // 0
        P_LEFT   = 1,    // 10
        P_RIGHT  = 2,    // 17
        P_CLOSET = 3,    // 33
        P_BED    = 4     // 43
    };

    // v2.178: Foxy's lane through the house (the dump's g112-146).
    enum FoxyLocation {
        FX_ROOM_CENTER = 0,   // living room center
        FX_ROOM_LEFT   = 1,   // living room left
        FX_ROOM_RIGHT  = 2,   // living room right
        FX_HALL_LEFT   = 3,   // left hall far
        FX_HALL_RIGHT  = 4,   // right hall far
        FX_CLOSET      = 5,   // in closet
        FX_BED         = 6    // on bed (Fredbear only)
    };

    FNaF4Game();

    void ResetToTitle();
    void StartNight(i32 night);
    void Tick(f32 dt, const FNaF4Inputs& in);

    // v2.76: the CFT screen change — the current screen fades out (the
    // dump's per-frame STDT/FADE), then the new screen appears and fades
    // in. The switch is DEFERRED while the fade-out runs.
    void RequestScreen(i32 target, i32 pendingNight = -1);
    f32  GetFadeAlpha()       const { return m_fade.Alpha(); }

    // audio hooks (module wires them once)
    FNaF4AudioHooks audio;

    // ---- state for the module renderer ----
    Screen GetScreen()         const { return m_screen; }
    i32    GetNight()          const { return m_night; }
    i32    GetHour()           const { return m_hour; }          // 0=12AM..5
    f32    GetCardTimer()      const { return m_cardT; }
    f32    GetClock()          const { return m_time; }
    Pos    GetPosition()       const { return m_pos; }
    bool   IsWalking()         const { return m_walkT > 0.0f; }
    f32    GetWalkT()          const { return m_walkT; }         // dark cells left (6/30 or 7/30)
    i32    GetWalkDir()        const { return m_walkDir; }       // dark anim: 0 left / 1 right / 2 bed
    i32    GetWalkSide()       const { return m_walkSide; }      // 0 walk out / 1 walk back
    bool   IsClosetCreaking()  const { return m_closetCreakT > 0.0f; }
    f32    GetClosetCreakT()   const { return m_closetCreakT; }
    bool   Peeking()           const { return m_peeking; }
    bool   IsDoorShut(i32 side)const { return side == 0 ? m_leftShut : m_rightShut; }
    i32    GetListening()      const { return m_listening; }     // 0/1 left/2 right

    // lanes (far = 0, near = 1; foxy counter 0..10; freddy counter 0..60+)
    i32    GetBonniePos()      const { return m_bonniePos; }
    i32    GetChicaPos()       const { return m_chicaPos; }
    // v2.186: the "bonnie hide" / "Chica hide" arm (g34/g36 create them
    // when the hall peek reaches follow 40/41; g182/g184 play the anim
    // when the peek is held). The renderer plays the 16/20-cell sequence
    // while Peeking() at the matching door.
    bool   IsBonnieHideArmed() const { return m_bonnieBed; }
    bool   IsChicaHideArmed()  const { return m_chicaBed; }
    bool   IsFoxyInCloset()    const { return m_foxyIn; }
    i32    GetFoxyLocation()   const { return m_foxyLoc; }   // FoxyLocation
    i32    GetClosetCounter()  const { return m_closetCounter; } // 0..10
    bool   ShowTips()          const { return m_tips; }
    // v2.176: the bed view (the dump's g410/g411/g232-235): the "random"
    // counter is re-rolled every frame while the player stands in the
    // centre and picks the Freddy art at the bed (492, or 805/806/807 at
    // 1 % each); the bed animation's phase (the dump's speed 90 = 90 ticks
    // per frame).
    i32    GetBedRandom()      const { return m_bedRandom; }
    f32    GetBedAnimT()       const { return m_bedAnimT; }
    i32    GetFoxyGotYou()     const { return m_foxyGotYou; }
    bool   IsFredbearCloset()  const { return m_fredbearAI > 0; }
    i32    GetFreddyCounter()  const { return m_freddyCounter; }
    i32    GetTotalDanger()    const { return m_totalDanger; }
    f32    GetBlackFlashA()    const { return m_blackFlashA; }   // 0..255

    // attacks (0 none; else the fullscreen overlay image)
    i32    GetAttackImg()      const { return m_attackImg; }
    f32    GetAttackT()        const { return m_attackT; }
    f32    GetBiteT()          const { return m_biteT; }        // cosmetic bite
    bool   IsGameOver()        const { return m_gameover; }

    // title menu (rows: new game / continue / 6th night / extra)
    i32    GetOptionSelected() const { return m_optionSelected; }
    i32    GetLastNight()      const { return m_lastNight; }
    bool   IsBeat5()           const { return m_beat5; }
    bool   IsBeat6()           const { return m_beat6; }
    bool   IsBeat8()           const { return m_beat8; }
    // v2.160: the extras' seventh animatronic ("Nightmare") is gated by
    // beat7 (the dump's frame 10 groups 93/94)
    bool   IsBeat7()           const { return m_beat7; }
    // v2.186: the title's six challenge dots (INI s1..s6, frame 1 g57/g60-72)
    i32    StarCount()         const {
        return (m_s1?1:0)+(m_s2?1:0)+(m_s3?1:0)+(m_s4?1:0)+(m_s5?1:0)+(m_s6?1:0);
    }
    bool   IsStar(i32 i)       const {
        switch (i & 7) {
            case 1: return m_s1; case 2: return m_s2; case 3: return m_s3;
            case 4: return m_s4; case 5: return m_s5; case 6: return m_s6;
            default: return false;
        }
    }
    bool   IsDemo()            const { return m_demo; }   // the frame-16 badge

    // ---- v2.64: the minigame / flow state (see FNaF4Game.cpp for the
    // dump digests). Plushtrap/BB share one engine: the 9-position hall
    // graph (in chair / stage 1 / far left+right / stage 2 / close
    // left+right / stage 3 / got you), the Ctrl flash (A hold on the pad),
    // the darkness timer ("becoming active"), the per-position view anims
    // and the stage-3 flash = the win. ----
    struct PtState {
        i32  game;          // 0 plushtrap, 1 BB
        bool fromExtras;    // "minigame play" >= 1
        i32  hallPos;       // 0 in chair, 1 stage1, 2 far left, 3 far right,
                            // 4 stage2, 5 close left, 6 close right,
                            // 7 stage3, 8 got you
        i32  viewState;     // the dump's Active.alt0 (0/1/2/3/98/99)
        i32  viewAnim;      // the dump's Active anim (12..23, 0)
        f32  darkT;         // "becoming active" accumulator (0..500)
        f32  moveGateT;     // the 2 s move gate
        f32  stepT;         // the 500 ms stage-3 extra move (BB)
        i32  fork;          // "random" = Random(2)+1
        f32  clockT;        // the countdown clock
        i32  clock;         // seconds left ("Counter")
        bool won;           // reward / BB reward
        f32  winT;          // alt2 150 frames
        bool scare;         // alt0 = 99: the jumpscare (anim 23)
        f32  bbVoiceT;      // the BB laugh roll
        void Clear() {
            game = 0; fromExtras = false; hallPos = 0; viewState = 0; viewAnim = 0;
            darkT = 0.0f; moveGateT = 0.0f; stepT = 0.0f; fork = 0;
            clockT = 0.0f; clock = 90; won = false; winT = 0.0f; scare = false;
            bbVoiceT = 0.0f;
        }
        PtState() { Clear(); }
    };

    struct CutsceneState {
        i32  scene;         // the INI "scene" + 1 (0 = the title intro)
        f32  px, py;        // the hit box in the 5120x3840 house
        f32  camX, camY;
        f32  stepT;         // the 100 ms walk gate
        f32  textT;         // the scene clock
        bool done;          // "end" == 1
        f32  doneT;         // the 1 s exit beat
        i32  line;          // the line index within the scene
        i32  curLine;       // the kCsScript row (the renderer reads it)
        i32  lineIdx;       // the dump's "text" counter of the current line
        i32  lineCount;     // the scene's line count
        f32  lineT;         // the per-line beat
        // v2.177: the scene's scare (the dump's g100/g101): the player
        // reaches the "fox trigger" (the scene 1) or the "fox trigger 2"
        // (the scene 3) -> the scare sprite + the cry, and the scene ends
        // (g74 sets the "end" counter).
        i32  scare;         // 0 none, 1 the fox, 2 the bully
        bool cry;           // the "cry" sprite (after the scare)
        void Clear() {
            scene = 0; px = 2560.0f; py = 1920.0f; camX = 2048.0f; camY = 1536.0f;
            stepT = 0.0f; textT = 0.0f; done = false; doneT = 0.0f;
            line = 0; curLine = 0; lineIdx = 0; lineCount = 0; lineT = 0.0f;
            scare = 0; cry = false;
        }
        CutsceneState() { Clear(); }
    };

    struct ExtrasState {
        i32  row;           // the dump's "selection" 0..9
        i32  pick;          // the dump's "left/right" viewer pick
        i32  shadowStage;   // the shadow freddy plate (0/1, g95-96)
        void Clear() { row = 0; pick = 0; shadowStage = 0; }
        ExtrasState() { Clear(); }
    };

    // getters for the module renderer
    const PtState&       Pt() const { return m_pt; }
    const CutsceneState& Cut() const { return m_cut; }
    const ExtrasState&   Ex() const { return m_ex; }
    i32  GetNightWinDigit(i32 i) const { return m_winDigit[i]; }   // 0 flicker,1 set
    i32  GetNightWinVal(i32 i)   const { return m_winVal[i]; }
    bool IsMinigamePlay()        const { return m_minigamePlay; }
    bool CheatHouseMap()         const { return m_cheatHouseMap; }
    bool CheatFast()             const { return m_fastNights; }
    bool CheatRadar()            const { return m_cheatRadar; }
    bool CheatBlind()            const { return m_blindMode; }
    bool CheatMadFreddy()        const { return m_madFreddy; }
    bool CheatInstaFoxy()        const { return m_instaFoxy; }
    bool CheatAllNightmare()     const { return m_allNightmare; }
    // v2.67: the ending typewriter (frame 13 "talk box" Text object)
    i32  GetEndLine()            const { return m_endLine; }    // script row
    i32  GetEndLetters()         const { return m_endLetters; } // typed so far

    // the minigame entry points (the office/extras call these)
    void StartMinigame(i32 game, bool fromExtras);
    // v2.186: capture helper — stage the intro for game 0/1 without the
    // hold timer (the offline audit renders RenderIntro both ways).
    void StageIntro(i32 game) { m_pt.game = game; }
    // v2.186: capture helpers — stage an extras row/pick and the beat
    // flags without playing through the nights (the offline audit renders
    // every extras row, locked and unlocked).
    void StageExtras(i32 row, i32 pick) { m_ex.row = row; m_ex.pick = pick; }
    void StageBeats(bool b6, bool b7, bool b8) {
        m_beat6 = b6; m_beat7 = b7; m_beat8 = b8;
    }
    void GoWhatNight(i32 night);

    // the fn4 save bridge (the module loads at boot, writes on the beats)
    void ApplyProgressF4(const Progress::GameProgressF4& p);
    void FillProgressF4(Progress::GameProgressF4& p) const;
    bool ConsumeSaveDirty() { const bool d = m_saveDirty; m_saveDirty = false; return d; }

    // v2.67: the ending typewriter tick — public so the offline audit can
    // step the script deterministically (Tick routes here when SCR_ENDING)
    void TickEnding(f32 dt, const FNaF4Inputs& in);

private:
    void InitNightState();
    void TickBedroom(f32 dt, const FNaF4Inputs& in);
    void TickClock(f32 dt);
    void ApplyNightAI();                    // the per-night/hour AI tables
    void TickLanes(f32 dt);
    void TickFoxy(f32 dt, bool viewingCloset);
    void TickFredbear(f32 dt, bool viewingCloset);
    void FoxyEnterCloset(i32 stage);
    void TickFreddy(f32 dt, bool viewingBed);
    void TickParanoia(f32 dt);
    void TriggerJumpscare(i32 overlayImg);  // scream2 + gameover flow
    void Sfx(const char* s, bool loop, i32 ch, i32 vol);
    void SfxStop(const char* s);
    void ChVol(i32 ch, i32 vol);

    // v2.64: the new flow screens
    void TickWhatNight(f32 dt, const FNaF4Inputs& in);  // the real card
    void TickNightWin(f32 dt, const FNaF4Inputs& in);   // the real 6 AM
    void TickGameOver(f32 dt, const FNaF4Inputs& in);
    void TickGameOver2(f32 dt);
    void TickIntro(f32 dt, const FNaF4Inputs& in);
    void TickMinigame(f32 dt, const FNaF4Inputs& in);   // Plushtrap + BB
    void TickLockbox(f32 dt, const FNaF4Inputs& in);
    void TickExtras(f32 dt, const FNaF4Inputs& in);
    void TickCutscene(f32 dt, const FNaF4Inputs& in);
    void WriteNightResult();                            // the night-win INI keys

    Screen m_screen;
    ScreenFade m_fade;       // v2.76: the frame transition (docs/FRAME_FADES.md)
    i32    m_pendingNight;   // v2.76: the night to start when the deferred
                             // screen change lands (-1 = none)
    i32    m_night;
    i32    m_hour;             // 0 = 12 AM .. 5, 6 = 6 AM
    f32    m_hourClock;
    f32    m_cardT;
    f32    m_time;
    f32    m_idleT;    // v2.186: title inactivity (30 s -> frame 16 demo)
    bool   m_demo;     // v2.186: frame 1 g58 "DEMO" badge (set by the demo)

    // player
    Pos    m_pos;
    f32    m_walkT;            // dark anim cells left (6/30 or 7/30)
    i32    m_walkDir;          // dark-overlay anim: 0 left / 1 right / 2 bed
    i32    m_walkSide;         // 0 walk out (dark fades in) / 1 walk back
    Pos    m_walkTo;
    f32    m_closetCreakT;     // closetcreak cells left (11/30, g54)
    bool   m_peeking;
    bool   m_leftShut, m_rightShut;
    bool   m_prevLeftShut, m_prevRightShut;
    i32    m_listening;        // 0 none, 1 left door, 2 right door

    // lanes
    i32    m_bonnieAI, m_chicaAI, m_freddyAI, m_foxyAI, m_fredbearAI;
    i32    m_bonniePos, m_chicaPos;          // 0 far, 1 near
    f32    m_laneRollT;                      // 5 s shared roll
    f32    m_bonnieIgnoreT, m_chicaIgnoreT;  // 10 s retreat
    f32    m_bonnieNearT, m_chicaNearT;      // 1 s ticks at near (alterable[6])
    bool   m_bonnieBed, m_chicaBed;          // alterable[7]: bedroom attack armed
    f32    m_bonnieVisitT, m_chicaVisitT;    // shut-door visit (3 s)

    // closet lane (Foxy or Fredbear)
    bool   m_foxyIn;
    i32    m_foxyLoc;                        // FoxyLocation
    bool   m_foxyMove;                       // the successful 5 s AI roll
    i32    m_foxyDice;                       // the per-second 1..10 roll
    f32    m_foxySecondT;                    // the per-second roll timer
    i32    m_closetCounter;                  // 0..10
    // v2.176: the CONTROL TIPS overlay.  The PC build of FNAF4 ships them
    // as a text object (objInfo 149: "Close doors- Hold SHIFT / Use
    // Flashlight- Hold CTRL / Press X to hide tips.").  The port keeps
    // them as an optional overlay (the user's "mod") with the CONSOLE
    // button names; the D-pad UP toggles them.
    bool   m_tips;
    // v2.176: the bed view's "random" pick (the dump's g410: 1..100 while
    // the player stands in the centre) and the animation phase.
    i32    m_bedRandom;
    f32    m_bedAnimT;
    i32    m_foxyGotYou;                     // forced flashlight flag
    f32    m_foxyRollT;                      // 5 s entry roll
    f32    m_instaFoxyT;                     // the 10 s insta-foxy timer
    f32    m_closetTickT;                    // 1 s counter tick
    f32    m_fredbearSndT;                   // bite/scare cooldown
    // v2.178: Fredbear's own counters (the dump's g346-401)
    i32    m_prevFredbearAI;                 // activation edge for ApplyNightAI
    i32    m_fredbearAlt18;                  // night 5: 4, night 6+: 2 moves
    f32    m_fredbearMoveT;                  // 30 s (20 s on the shadow nights)
    f32    m_fredbearNearT;                  // alterable[6]: time on bed/in closet
    f32    m_fredbearBedT;                   // alterable[14]: forced-turn timer
    f32    m_fredbearBedWatchT;              // alterable[7]: watched-bed timer

    // bed lane
    i32    m_freddyCounter;
    i32    m_miniArt;                        // the <=10 art pick (hash)
    f32    m_freddyT;                        // 4 s accumulate tick
    f32    m_bedTickT;                       // 1 s drain tick
    f32    m_biteT;                          // the non-fatal bite overlay

    // paranoia
    i32    m_totalDanger;
    f32    m_dangerT;                        // 4 s recompute
    f32    m_bfTimer;                        // black-flash scheduler
    f32    m_blackFlashA;                    // 0..255
    f32    m_bfHold;                         // frames left shown

    // attack / death
    i32    m_attackImg;
    f32    m_attackT;
    bool   m_gameover;

    // title menu / session
    i32    m_optionSelected;
    i32    m_lastNight;
    bool   m_beat5;

    // v2.64: the persisted fn4 state
    i32    m_scene;          // the INI "scene" (the last played cutscene)
    bool   m_beat6, m_beat7, m_beat8;
    bool   m_s1, m_s2, m_s3, m_s4, m_s5, m_s6;   // the challenge stars
    bool   m_testFlag;
    i32    m_shadow;         // the shadow-night pick (1 = night 7, 2 = 8)
    bool   m_minigamePlay;   // the extras replay flag
    bool   m_cheatHouseMap, m_fastNights, m_cheatRadar;
    bool   m_blindMode, m_instaFoxy, m_madFreddy, m_allNightmare;
    PtState        m_pt;
    CutsceneState  m_cut;
    ExtrasState    m_ex;
    i32    m_winDigit[4];    // the 6 AM digits: 0 flickering, 1 settled
    i32    m_winVal[4];
    f32    m_digitT;
    f32    m_winT;
    f32    m_lockT;
    f32    m_introT;
    f32    m_goT;
    f32    m_endT;
    i32    m_endLine;
    f32    m_endLetterT;
    i32    m_endLetters;    // letters typed so far on the current line (v2.67)
    i32    m_endTick;       // v2.74: the ending's 1 s text counter (every 3rd = a line)
    bool   m_saveDirty;      // the module writes fn4 when this flips
    bool   m_ptFlashPrev;    // the minigame flash edge
    f32    m_lockLid;        // the lockbox lid animation 0..2
};

} // namespace fnaf

#endif // FNAF4_GAME_H
