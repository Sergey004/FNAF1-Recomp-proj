/**
 * FNaF4Game.cpp: v2.61 — FNAF4 night loop (see FNaF4Game.h).
 * Dump authority: Dumps/Five Nights at Freddys 4/Events/frame_3_level_events.txt
 * (480 groups). Timers are RAW MILLISECONDS (60 s hours, 5 s lane rolls,
 * 3 s shut-door visits, 10 s retreats, 4 s bed ticks). Labeled deviations:
 * the walk-through-the-hall free movement is collapsed to five positions
 * (console pad, no cursor); night 5's Bonnie/Chica/Freddy/Foxy AI carry
 * night 4's table (the dump only pins Fredbear 12).
 */

#include "FNaF4Game.h"
#include "FNaF4Cutscenes.h"   // the generated cutscene world/actors/dialogue
#include <stdlib.h>
#include <string.h>   // strlen — the ending typewriter wraps the dump lines

namespace fnaf {

// ---- v2.76: the frame transitions of the F4 dump ----
// Every fade is a black STDT/FADE overlay; the duration sits in the frame's
// Transition chunk (raw ms). The F4 frames that carry one: f0 "Frame 17"
// (1010/1010), f1 "titlescreen" (1130/1010), f2 "what night" (1130/—),
// f5 "night win" (900/2000), f6 "intro to plushtrap" (1010/1010),
// f7 "plushtrap game" (1010/—), f9 "lockbox" (2000/2000),
// f12 "Cutscenes" (—/2030), f13 "ending" (2000/2000), f14 "test" (1010/1010),
// f16 "demo" (2000/2000), f17 "intro to plushtrap" (1010/1010) and
// f18 "BB game" (1010/—). The rest are hard cuts.
// NOTE: in f6/f7/f17/f18 the dump's fade-IN chunk carries the fade-out flag
// bit (flags=1) — the chunk id still says "fade in", and the flag's meaning
// is unknown in the dump, so the duration is applied as a fade-in.
// The full table for all five games: docs/FRAME_FADES.md.
static int FadeOutMs(i32 screen) {
    switch (screen) {
        case FNaF4Game::SCR_DISCLAIMER: return 1010;   // frame 0  "Frame 17"
        case FNaF4Game::SCR_TITLE:      return 1010;   // frame 1  "titlescreen"
        case FNaF4Game::SCR_NIGHTWIN:   return 2000;   // frame 5  "night win"
        case FNaF4Game::SCR_INTRO:      return 1010;   // frame 6  "intro to plushtrap"
        case FNaF4Game::SCR_LOCKBOX:    return 2000;   // frame 9  "lockbox"
        case FNaF4Game::SCR_CUTSCENE:   return 2030;   // frame 12 "Cutscenes"
        case FNaF4Game::SCR_ENDING:     return 2000;   // frame 13 "ending"
        case FNaF4Game::SCR_TEST:       return 1010;   // frame 14 "test"
        case FNaF4Game::SCR_DEMO:       return 2000;   // frame 16 "demo"
        default: return 0;
    }
}
static int FadeInMs(i32 screen) {
    switch (screen) {
        case FNaF4Game::SCR_DISCLAIMER: return 1010;   // frame 0  "Frame 17"
        case FNaF4Game::SCR_TITLE:      return 1130;   // frame 1  "titlescreen"
        case FNaF4Game::SCR_NIGHTSTART: return 1130;   // frame 2  "what night"
        case FNaF4Game::SCR_NIGHTWIN:   return 900;    // frame 5  "night win"
        case FNaF4Game::SCR_INTRO:      return 1010;   // frame 6  "intro to plushtrap"
        case FNaF4Game::SCR_PLUSH:      return 1010;   // frame 7  "plushtrap game"
        case FNaF4Game::SCR_LOCKBOX:    return 2000;   // frame 9  "lockbox"
        case FNaF4Game::SCR_ENDING:     return 2000;   // frame 13 "ending"
        case FNaF4Game::SCR_TEST:       return 1010;   // frame 14 "test"
        case FNaF4Game::SCR_BB:         return 1010;   // frame 18 "BB game"
        case FNaF4Game::SCR_DEMO:       return 2000;   // frame 16 "demo"
        default: return 0;
    }
}

// v2.76: a screen change fades the current screen out, then switches and
// fades the new screen in (CFT's "Jump to frame" semantics). The switch is
// deferred while the fade-out runs; `pendingNight` starts that night when
// the switch lands.
void FNaF4Game::RequestScreen(i32 target, i32 pendingNight) {
    // v2.76: only a PENDING screen change blocks a new request — a running
    // fade-IN must NOT swallow the input (the frame is already live).
    if (m_fade.Switching()) return;
    const int out = FadeOutMs((i32)m_screen);
    if (out > 0) {
        m_fade.StartOut(target, (float)out / 1000.0f);
        m_pendingNight = pendingNight;
        return;                          // the switch happens at the end
    }
    m_screen = (Screen)target;           // hard cut
    if (pendingNight > 0) {
        m_night = pendingNight;
        InitNightState();
        m_cardT = 0.0f;
    }
    const int in = FadeInMs(target);
    if (in > 0) m_fade.StartIn((float)in / 1000.0f);
}

FNaF4Game::FNaF4Game() {
    ResetToTitle();
}

void FNaF4Game::ResetToTitle() {
    m_screen = SCR_DISCLAIMER;
    // v2.76: a fresh boot starts with no running transition
    m_fade.Init();
    m_pendingNight = -1;
    m_night = 1;
    m_hour = 0;
    m_hourClock = 0.0f;
    m_cardT = 0.0f;
    m_time = 0.0f;
    m_idleT = 0.0f;
    m_demo = false;
    m_optionSelected = 0;
    m_lastNight = 1;
    m_beat5 = false;
    m_pos = P_CENTER;
    m_walkT = 0.0f;
    m_walkDir = 0;
    m_walkSide = 0;
    m_closetCreakT = 0.0f;
    m_peeking = false;
    m_leftShut = m_rightShut = false;
    m_listening = 0;
    // v2.176: the control-tips overlay and the bed view's state
    m_tips = true;
    m_bedRandom = 4;
    m_bedAnimT = 0.0f;
    m_gameover = false;
    m_attackImg = 0;
    m_attackT = 0.0f;
    m_biteT = 0.0f;
    // v2.64: the fn4 state
    m_scene = 0;
    m_beat6 = m_beat7 = m_beat8 = false;
    m_s1 = m_s2 = m_s3 = m_s4 = m_s5 = m_s6 = false;
    m_testFlag = false;
    m_shadow = 0;
    m_minigamePlay = false;
    m_cheatHouseMap = m_fastNights = m_cheatRadar = false;
    m_blindMode = m_instaFoxy = m_madFreddy = m_allNightmare = false;
    m_pt.Clear();
    m_cut.Clear();
    m_ex.Clear();
    for (i32 i = 0; i < 4; ++i) { m_winDigit[i] = 0; m_winVal[i] = 0; }
    m_digitT = 0.0f; m_winT = 0.0f; m_lockT = 0.0f;
    m_introT = 0.0f; m_goT = 0.0f; m_endT = 0.0f; m_endLine = 0; m_endLetterT = 0.0f;
    // v2.121: these two were NEVER initialised: the Freddy counter (the
    // hallucination timer) and the ending's letter tick. On the console the
    // module is a zeroed static, but on any other host the stack garbage
    // made Freddy's counter start >= 80 -> an instant hallucination attack
    // (the harness caught it: nights 2/3/4/7 died 0.9 s in).
    m_freddyCounter = 0;
    m_endTick = 0;
    m_saveDirty = false;
    m_ptFlashPrev = false;
    m_lockLid = 0.0f;
}

void FNaF4Game::StartNight(i32 night) {
    // v2.76: the switch to the night card is deferred while the current
    // screen fades out — the night's state and the card's dwell start WITH
    // the card, not during the fade.
    RequestScreen(SCR_NIGHTSTART, night);
}

void FNaF4Game::InitNightState() {
    m_hour = 0;
    m_hourClock = 0.0f;
    m_pos = P_CENTER;
    m_walkT = 0.0f;
    m_walkDir = 0;
    m_walkSide = 0;
    m_closetCreakT = 0.0f;
    m_peeking = false;
    m_leftShut = m_rightShut = false;
    m_prevLeftShut = m_prevRightShut = false;
    m_listening = 0;

    m_bonniePos = m_chicaPos = 0;
    // v2.121: the dump starts every night with the counters at 0
    m_freddyCounter = 0;
    m_laneRollT = 0.0f;
    m_bonnieIgnoreT = m_chicaIgnoreT = 0.0f;
    m_bonnieNearT = m_chicaNearT = 0.0f;
    m_bonnieBed = m_chicaBed = false;
    m_bonnieVisitT = m_chicaVisitT = 0.0f;

    m_foxyIn = false;
    m_foxyLoc = FX_ROOM_CENTER;
    m_foxyMove = false;
    m_foxyDice = 1;
    m_foxySecondT = 0.0f;
    m_closetCounter = 0;
    m_tips = true;               // v2.176: the control-tips overlay
    m_bedRandom = 4;             // v2.176: the dump's g411 start value
    m_bedAnimT = 0.0f;
    m_foxyGotYou = 0;
    m_foxyRollT = 0.0f;
    m_instaFoxyT = 0.0f;
    m_closetTickT = 0.0f;
    m_fredbearSndT = 0.0f;
    m_prevFredbearAI = 0;
    m_fredbearAlt18 = 0;
    m_fredbearMoveT = 0.0f;
    m_fredbearNearT = 0.0f;
    m_fredbearBedT = 0.0f;
    m_fredbearBedWatchT = 0.0f;
    // the cheat toggles pre-arm the night where the dump would (Extras):
    // blind = start with the flashlight dark, mad_freddy = Freddy already
    // warm, insta_foxy = Foxy in the closet from 12 AM, all_nightmare =
    // Fredbear replaces everyone from hour 0. house map/radar handled by the
    // renderer's overlay (labeled approximation of the excluded objects)
    if (m_instaFoxy) { m_closetCounter = 3; }
    if (m_madFreddy)   m_freddyCounter = 20;
    m_miniArt = rand() % 4;
    m_freddyT = 0.0f;
    m_bedTickT = 0.0f;
    m_biteT = 0.0f;

    m_totalDanger = 0;
    m_dangerT = 0.0f;
    m_bfTimer = 5.0f;
    m_blackFlashA = 0.0f;
    m_bfHold = 0.0f;

    m_attackImg = 0;
    m_attackT = 0.0f;
    m_gameover = false;

    ApplyNightAI();
}

// ------------------------------------------------------------
// helpers
// ------------------------------------------------------------

void FNaF4Game::Sfx(const char* s, bool loop, i32 ch, i32 vol) {
    if (audio.play) audio.play(s, loop, ch, vol);
}
void FNaF4Game::SfxStop(const char* s) {
    if (audio.stop) audio.stop(s);
}
void FNaF4Game::ChVol(i32 ch, i32 vol) {
    if (audio.channelVolume) audio.channelVolume(ch, vol);
}

// the per-night/hour AI tables (dump groups 387-409 + 111/444/405)
void FNaF4Game::ApplyNightAI() {
    switch (m_night) {
        case 1:
            m_bonnieAI = m_chicaAI = m_freddyAI = 0; m_foxyAI = 0;
            if (m_hour >= 2) { m_bonnieAI = 1; m_chicaAI = 1; m_freddyAI = 1; }
            if (m_hour >= 3) { m_bonnieAI = 3; m_chicaAI = 2; m_freddyAI = 2; }
            break;
        case 2:
            m_bonnieAI = 5; m_chicaAI = 5; m_freddyAI = 2; m_foxyAI = 1;
            if (m_hour >= 3) { m_bonnieAI = 7; m_chicaAI = 7; m_freddyAI = 3; m_foxyAI = 4; }
            break;
        case 3:
            m_bonnieAI = 7; m_chicaAI = 7; m_freddyAI = 3; m_foxyAI = 10;
            if (m_hour >= 3) { m_bonnieAI = 10; m_chicaAI = 10; }
            break;
        case 4:
            m_bonnieAI = 10; m_chicaAI = 10; m_freddyAI = 4; m_foxyAI = 5;
            if (m_hour >= 3) { m_bonnieAI = 12; m_chicaAI = 12; m_foxyAI = 10; }
            break;
        case 5:
            // DEVIATION: the dump pins only Fredbear 12 for night 5; the
            // rest carries night 4's table
            m_bonnieAI = 10; m_chicaAI = 10; m_freddyAI = 4; m_foxyAI = 5;
            m_fredbearAI = 12;
            if (m_hour >= 3) { m_bonnieAI = 12; m_chicaAI = 12; m_foxyAI = 10; }
            break;
        default:   // night 6+
            m_bonnieAI = 12; m_chicaAI = 12; m_freddyAI = 5; m_foxyAI = 10;
            m_fredbearAI = 0;
            if (m_hour >= 4) {   // g405: Fredbear takes the whole house
                m_bonnieAI = 0; m_chicaAI = 0; m_freddyAI = 0; m_foxyAI = 0;
                m_fredbearAI = 15;
            }
            break;
    }
    // v2.121: the shadow nights (the dump's g406-g409): the shadow == 1 sets
    // the AIs to 15/15/15 with Freddy 6, the shadow == 2 to 20/20/20 with
    // Freddy 6; at hour 4 Fredbear takes the house (20) and they all go to 0.
    if (m_shadow != 0) {
        const i32 lvl = (m_shadow == 1) ? 15 : 20;
        m_bonnieAI = lvl; m_chicaAI = lvl; m_foxyAI = lvl; m_freddyAI = 6;
        if (m_hour >= 4) {
            m_bonnieAI = m_chicaAI = m_foxyAI = m_freddyAI = 0;
            m_fredbearAI = 20;
        }
    }
    // v2.121: the dump's group 471 ("all nightmare on" -> alterable[0] == 1):
    // Fredbear AI = 20, Bonnie/Chica/Foxy/Freddy = 0, the Freddy counter = 0
    // and the shadow = 2. It runs AFTER the shadow groups (g408), so it
    // wins over them — hence it goes last here.
    if (m_allNightmare) {
        m_fredbearAI = 20;
        m_bonnieAI = m_chicaAI = m_foxyAI = m_freddyAI = 0;
        m_freddyCounter = 0;
        m_shadow = 2;
    }
    if (m_night < 5 && !m_allNightmare) m_fredbearAI = 0;
    if (m_fredbearAI > 0) {
        m_freddyCounter = 0;                       // g433
        // v2.178: Fredbear is a DIFFERENT object from Foxy.  When he takes
        // over, the shared lane starts in the living-room centre instead of
        // inheriting Foxy's closet/stage.  Night 5 gets four moves (g444),
        // night 6+ gets two (g445/g446).
        if (m_prevFredbearAI == 0) {
            m_foxyIn = false;
            m_foxyLoc = FX_ROOM_CENTER;
            m_foxyMove = false;
            m_foxyGotYou = 0;
            m_closetCounter = 0;
            m_foxyRollT = 0.0f;
            m_fredbearAlt18 = (m_night == 5) ? 4 : 2;
            m_fredbearMoveT = 0.0f;
            m_fredbearNearT = 0.0f;
            m_fredbearBedT = 0.0f;
            m_fredbearBedWatchT = 0.0f;
        }
    } else if (m_prevFredbearAI > 0) {
        // back to Foxy's own lane (night 6 before 4 AM)
        m_foxyIn = false;
        m_foxyLoc = FX_ROOM_CENTER;
        m_foxyMove = false;
        m_foxyGotYou = 0;
        m_closetCounter = 0;
        m_foxyRollT = 0.0f;
    }
    m_prevFredbearAI = m_fredbearAI;
}

void FNaF4Game::TriggerJumpscare(i32 overlayImg) {
    if (m_gameover) return;
    // v2.91: the dump's shadow-night route (frame 3 "level" Group 432):
    // fredbear scare > 0 AND shadow > 0 -> frame 15 "nightmare jumpscare"
    // (distortion loop, 5 s -> "load extras") instead of the game over.
    if (m_shadow != 0) {
        m_attackImg = overlayImg;
        m_attackT = 0.001f;
        m_gameover = true;
        Sfx("distortion", true, 16, 100);
        RequestScreen(SCR_NJSCARE);
        m_goT = 0.0f;
        return;
    }
    m_attackImg = overlayImg;
    m_attackT = 0.001f;
    m_gameover = true;
    Sfx("snd_scream2", false, 16, 100);
}

// ------------------------------------------------------------
// tick
// ------------------------------------------------------------

void FNaF4Game::Tick(f32 dt, const FNaF4Inputs& in) {
    m_time += dt;

    // v2.76: the frame transition — the pending screen change lands when
    // the current screen has finished fading out; the new screen then
    // plays its own fade-in.
    if (m_fade.Active()) {
        const int done = m_fade.Tick(dt);
        if (done >= 0) {
            const i32 night = m_pendingNight;
            m_pendingNight = -1;
            m_screen = (Screen)done;
            if (night > 0) {
                m_night = night;
                InitNightState();
                m_cardT = 0.0f;
            }
            const int in = FadeInMs((i32)m_screen);
            if (in > 0) m_fade.StartIn((float)in / 1000.0f);
            else         m_fade.Clear();
        }
    }

    switch (m_screen) {
        case SCR_DISCLAIMER:
            m_cardT += dt;
            // v2.74: the dump's frame 0 holds 2000 ms and branches on the
            // saved "test" flag: test == 1 -> the test room (frame 14),
            // otherwise the title. The old build held 3.5 s and always
            // went to the title.
            if (m_cardT >= 2.0f || in.aHeld || in.bPressed) {
                m_cardT = 0.0f;
                m_screen = m_testFlag ? SCR_TEST : SCR_TITLE;
            }
            break;

        case SCR_TITLE:
            // 4 dump rows (new game / continue / 6th night / extras).
            // g34/g43: New Game enters the CUTSCENES frame (the intro
            // scene 0); Continue (g44/g35) and 6th Night (g45/g36) use
            // "Next frame" = the what-night card; g47/g55: extras -> V9.
            // v2.186: the DEMO counter is only ever READ in the dump
            // (g58/g59 clear the beats and show the demo badge; the night
            // win jumps to frame 16 when DEMO==1), so the attract trigger
            // itself is not printed — the honest constant is a 30 s title
            // idle, reset by any navigation input. Entering the demo sets
            // the badge (g58) and, like the dump, leaves the beats cleared.
            if (in.upPressed || in.downPressed || in.aPressed ||
                in.bPressed || in.leftPressed || in.rightPressed ||
                in.lookDir != 0.0f || in.lookDirY != 0.0f)
                m_idleT = 0.0f;
            else {
                m_idleT += dt;
                if (m_idleT >= 30.0f) {
                    m_idleT = 0.0f;
                    m_demo = true;
                    m_beat5 = m_beat6 = m_beat7 = m_beat8 = false;
                    RequestScreen(SCR_DEMO);
                    break;
                }
            }
            if (in.upPressed)    m_optionSelected = (m_optionSelected + 3) % 4;
            if (in.downPressed)  m_optionSelected = (m_optionSelected + 1) % 4;
            if (in.aPressed) {
                switch (m_optionSelected) {
                    case 0:                                 // new game
                        m_night = 1;
                        m_cut.Clear();
                        m_cut.scene = 0;
                        RequestScreen(SCR_CUTSCENE);
                        m_cardT = 0.0f;
                        Sfx("snd_Deep_Ambience_With_Sc", true, 1, 15);
                        break;
                    case 1:                                 // continue
                        // v2.178: the dump's g44/g35 is "Next frame" =
                        // the what-night card, NOT the Cutscenes frame.
                        // Only New Game (g34/g43) enters the cutscenes.
                        // The old port replayed the saved scene here, so
                        // after the night-5 finale Continue looped forever.
                        GoWhatNight(m_night < 1 ? 1 : (m_night > 8 ? 8 : m_night));
                        break;
                    case 2:                                 // night 6 (beat5)
                        if (m_beat5) { m_shadow = 0; GoWhatNight(6); }
                        break;
                    case 3:
                        m_ex.Clear();
                        RequestScreen(SCR_EXTRAS);
                        m_cardT = 0.0f;
                        Sfx("snd_Deep_Ambience_With_Sc", true, 1, 15);
                        break;
                }
            }
            break;

        case SCR_NIGHTSTART:
            TickWhatNight(dt, in);
            break;

        case SCR_BEDROOM:
            TickBedroom(dt, in);
            break;

        case SCR_NIGHTWIN:
            TickNightWin(dt, in);
            break;

        case SCR_GAMEOVER:
            TickGameOver(dt, in);
            break;

        case SCR_GAMEOVER2:
            TickGameOver2(dt);
            break;

        case SCR_INTRO:
            TickIntro(dt, in);
            break;

        case SCR_PLUSH:
        case SCR_BB:
            TickMinigame(dt, in);
            break;

        case SCR_LOCKBOX:
        case SCR_LOADX:
            TickLockbox(dt, in);
            break;

        case SCR_EXTRAS:
            TickExtras(dt, in);
            break;

        case SCR_CUTSCENE:
            TickCutscene(dt, in);
            break;

        case SCR_ENDING:
            TickEnding(dt, in);
            break;

        case SCR_TEST:
            m_cardT += dt;
            if (m_cardT >= 1.0f || in.aPressed || in.bPressed) {
                RequestScreen(SCR_TITLE);
                m_cardT = 0.0f;
            }
            break;

        case SCR_DEMO:
            // frame 16 "demo": one Backdrop (img 313), no input handling in
            // the dump — g1 exits only on Escape (app end, which the port
            // has no equivalent for) and g2 holds 100 s (timer 5000) then
            // jumps to frame 4 "game over". Any pad input is treated as
            // the wake-up: back to the title.
            if (in.aPressed || in.bPressed || in.upPressed || in.downPressed ||
                in.leftPressed || in.rightPressed || in.lookDir != 0.0f ||
                in.lookDirY != 0.0f) {
                RequestScreen(SCR_TITLE);
                m_cardT = 0.0f;
                break;
            }
            m_cardT += dt;
            if (m_cardT >= 100.0f) {
                m_cardT = 0.0f;
                RequestScreen(SCR_GAMEOVER);
            }
            break;

        case SCR_NJSCARE:
            m_goT += dt;
            // v2.91: the dump (frame 15 Group 2) — 5 s distortion, then jump
            // to frame 11 "load extras" (was: the title), and the shadow
            // flag clears once used (the game-over g2 reset, bypassed here)
            if (m_goT >= 5.0f) {
                SfxStop("distortion");
                m_shadow = 0;
                m_saveDirty = true;
                // v2.121: the dump jumps to frame 11 "load extras" (which
                // goes straight to frame 9 "lockbox" -> the game over) —
                // the old build went to the extras menu instead.
                RequestScreen(SCR_LOADX);
                m_goT = 0.0f;
            }
            break;
    }

    // the jumpscare anim runs over any screen; it ends on the death flow.
    // v2.107: the dump's LEVEL frame jumps to the TITLE screen when the
    // jumpscare animation finishes (g204-207 for 'jumpscare' seq 0/12/13/
    // 14, g289/301/302 for the bedroom attacks) - there is NO jump to the
    // blood 'game over' frame (4) from the level: that frame is reached
    // from the extras/cutscenes/night-win/test/demo frames, i.e. it is the
    // custom-night failure screen. The anims are 26 cells at speed 50 =
    // 30 fps -> 0.867 s (the port used 1.5 s).
    if (m_attackT > 0.0f) {
        m_attackT += dt;
        if (m_attackT >= 26.0f / 30.0f) {                // g204-207
            m_attackT = 0.0f;
            m_attackImg = 0;
            m_gameover = false;
            m_shadow = 0;
            m_saveDirty = true;
            RequestScreen(SCR_TITLE);
            m_cardT = 0.0f;
        }
    }
    // the cosmetic bite overlay (g255) just fades
    if (m_biteT > 0.0f) m_biteT -= dt;
}

// ============================================================
// v2.64 — the dump's outer flow + Fun with Plushtrap/BB + the lockbox +
// the extras + the house cutscenes. Jump values = storyboard slots:
// 0 level, 1 game over, 2 what night, 3 night win, 4 title, 5 intro
// plushtrap, 6 plushtrap game, 7 lockbox, 8 game over 2, 9 extras,
// 10 load extras, 11 disclaimer, 12 Cutscenes, 13 ending, 14 test,
// 15 nightmare jumpscare, 16 demo, 19 BB game.
// ============================================================

// the real night card (frame 2 "what night"): Night := INI night; the
// shadow pick forces nights 7/8; 2 s -> the clock shows, 2.1 s -> the level
void FNaF4Game::GoWhatNight(i32 night) {
    m_night = night < 1 ? 1 : (night > 8 ? 8 : night);
    m_lastNight = m_night > 6 ? 6 : m_night;
            RequestScreen(SCR_NIGHTSTART);
    m_cardT = 0.0f;
    Sfx("snd_ambience", true, 1, 10);
}

void FNaF4Game::TickWhatNight(f32 dt, const FNaF4Inputs& in) {
    (void)in;
    m_cardT += dt;
    if (m_cardT >= 2.1f) {
        m_cardT = 0.0f;
        StartNight(m_night < 1 ? 1 : m_night);
        RequestScreen(SCR_BEDROOM);
    }
}

// the real night win (frame 5): the "6 AM" digits settle 2/2.5/3/3.5 s,
// the INI writes, then the 10 s route: night <= 5 -> Cutscenes, 6 ->
// ending, 7 -> lockbox, >= 7 challenge / >= 8 -> title (V4)
void FNaF4Game::WriteNightResult() {
    // g11: the INI night = the beaten night + 1
    m_night += 1;
    if (m_night > 8) m_night = 8;
    m_lastNight = m_night > 6 ? 6 : m_night;
    if (m_night - 1 == 5) m_beat5 = true;             // g16: beat5
    if (m_night - 1 == 6) m_beat6 = true;             // g17: beat6
    if (m_night - 1 == 7) {                           // g18: beat7 + test arm
        m_beat7 = true;
        m_testFlag = true;
    }
    if (m_night - 1 == 8 && !(m_blindMode || m_madFreddy || m_instaFoxy ||
                              m_allNightmare)) {      // g19: beat8 clean
        m_beat8 = true;
        m_testFlag = true;
    }
    // g25-30: the challenge-combo stars (blind/mad/insta/allnightmare pairs)
    if (m_night >= 7 && !(m_blindMode || m_madFreddy || m_instaFoxy || m_allNightmare)) {
        if (m_blindMode) m_s1 = true;
        if (m_madFreddy) m_s2 = true;
        if (m_instaFoxy) m_s3 = true;
        if (m_allNightmare) m_s4 = true;
        if (m_allNightmare && m_blindMode) m_s5 = true;
        if (m_blindMode && m_madFreddy && m_instaFoxy) m_s6 = true;
    }
    m_scene = m_night <= 5 ? m_night : m_scene;       // the next cutscene id
    // the shadow flag clears once used (game over g2 does the same)
    m_shadow = 0;
    m_minigamePlay = false;
    m_saveDirty = true;
}

void FNaF4Game::TickNightWin(f32 dt, const FNaF4Inputs& in) {
    (void)in;
    m_winT += dt;
    // the digit settle (g2-10): each digit flickers Random(10)/250 ms until
    // its beat (2 / 2.5 / 3 / 3.5 s), then the 4 s full-hold
    m_digitT += dt;
    if (m_digitT >= 0.25f) {
        m_digitT -= 0.25f;
        for (i32 i = 0; i < 4; ++i) {
            if (m_winDigit[i] == 0) m_winVal[i] = rand() % 10;
        }
    }
    static const f32 kBeat[4] = { 2.0f, 2.5f, 3.0f, 3.5f };
    static const i32 kSet[4] = { 0, 6, 0, 0 };        // g6-9 (num2 = 6 = AM)
    for (i32 i = 0; i < 4; ++i) {
        if (m_winDigit[i] == 0 && m_winT >= kBeat[i]) {
            m_winDigit[i] = 1;
            m_winVal[i] = kSet[i];
        }
    }
    if (m_winT >= 10.0f) {
        m_winT = 0.0f;
        // v2.176: the dump's frame 5 routes on the "Night" counter — the
        // night JUST PLAYED (its g11 writes the INI "night" = Night+1):
        //   Night <= 5  -> the Cutscenes (g12); the cutscene's scene is the
        //                  "Night" counter itself (frame 12 g196), so after
        //                  night 1 the scene is 1 (the hide-and-seek), NOT 0
        //                  (scene 0 is the title intro);
        //   Night == 6  -> the ending (g20);
        //   Night == 7  -> the LOCKBOX (g21; the jump value 7 is the
        //                  lockbox STORYBOARD SLOT — the dumper prints the
        //                  file of the same index and mislabels it);
        //   Night >= 8  -> the title (g23).
        // The old code used m_night - 1 (the night BEFORE the one played),
        // so after night 1 the port replayed the title intro and the night
        // card of night 1 again and the night chain never advanced.
        const i32 played = m_night;             // the night just finished
        WriteNightResult();                     // m_night += 1 (the INI write)
        if (played <= 5) {
            // g12: -> the Cutscenes (the scene = the beaten night)
            m_cut.Clear();
            m_cut.scene = played;
            RequestScreen(SCR_CUTSCENE);
            Sfx("snd_Deep_Ambience_With_Sc", true, 1, 15);
        } else if (played == 6) {
            RequestScreen(SCR_ENDING);                    // g20: the ending
            m_endT = 0.0f; m_endLine = 0; m_endLetterT = 0.0f; m_endTick = 0;
        } else if (played == 7) {
            // g21: the lockbox (the challenge-mode variant, g22, goes to
            // the title — the port has no separate challenge flag).
            RequestScreen(SCR_LOCKBOX);
            m_lockT = 0.0f;
        } else {
            RequestScreen(SCR_TITLE);                     // g23: -> the title
            m_cardT = 0.0f;
        }
    }
}

void FNaF4Game::TickGameOver(f32 dt, const FNaF4Inputs& in) {
    // frame 4: hide, stop all, shadow := 0, 7 s -> title (V4)
    if (m_cardT == 0.0f) {
        m_shadow = 0;
        m_saveDirty = true;
    }
    m_cardT += dt;
    if (m_cardT >= 7.0f || in.aPressed) {
        m_cardT = 0.0f;
        RequestScreen(SCR_TITLE);
    }
}

void FNaF4Game::TickGameOver2(f32 dt) {
    // frame 8: 4 s -> what night (normal) / load extras -> lockbox (replay)
    m_cardT += dt;
    if (m_cardT >= 4.0f) {
        m_cardT = 0.0f;
        if (!m_minigamePlay) {
            GoWhatNight(m_night);                     // V2: retry the night
        } else {
            // v2.74: the dump's fr8 group 4 jumps to value 10 = "extras"
            // (the lockbox is reached from fr7, not from here).
            RequestScreen(SCR_EXTRAS);
            m_cardT = 0.0f;
        }
    }
}

void FNaF4Game::TickIntro(f32 dt, const FNaF4Inputs& in) {
    // frames 6/17: Deep_Ambience -> Next (the minigame). v2.121: the two
    // intros differ in the dump — frame 6 "intro to plushtrap" waits 6000 ms,
    // frame 17 (the BB intro) waits 10000 ms.
    const f32 hold = (m_pt.game == 1) ? 10.0f : 6.0f;
    if (m_cardT == 0.0f) {
        SfxStop("snd_Deep_Ambience_With_Sc");
        Sfx("snd_Deep_Ambience_With_Sc", true, 1, 15);
    }
    m_cardT += dt;
    if (m_cardT >= hold || in.aPressed || in.bPressed) {
        m_cardT = 0.0f;
        StartMinigame(m_pt.game, m_minigamePlay);
    }
}

// ---- Fun with Plushtrap (frame 7) / Fun with BB (frame 18) ----
// One engine: the hall graph in chair -> stage 1 -> (fork) far left/right
// -> stage 2 -> (fork) close left/right -> stage 3 -> got you. A hold =
// the flash. Flashing at stage 3 (after the dark beat) = the win; he
// reaches "got you" and you flash = the jumpscare; the clock runs out =
// caught. The view anims and the darkness accumulate exactly per dump.

void FNaF4Game::StartMinigame(i32 game, bool fromExtras) {
    m_pt.Clear();
    m_ptFlashPrev = false;         // v2.100: the flash edge must re-arm on a
                                   // fresh run — a restart while the light is
                                   // held would swallow the first press
    m_pt.game = game;
    m_pt.fromExtras = fromExtras;
    m_pt.clock = game == 1 ? 45 :                     // g53 (BB): 45 s
        (m_night <= 1 ? 90 : m_night == 2 ? 60 : m_night == 3 ? 45 : 30);
    m_screen = game == 1 ? SCR_BB : SCR_PLUSH;
    m_cardT = 0.0f;
    SfxStop("snd_Deep_Ambience_With_Sc");
    // v2.121: the dump's frames 7/18 group 43 sets the CHANNEL VOLUMES
    // (ch2 = 10, ch3 = 30, ch5 = 100) and plays ONE crickets loop on ch2
    // (with the volume 0 — it inherits ch2 = 10). The old build played
    // three crickets loops instead.
    ChVol(2, 10); ChVol(3, 30); ChVol(5, 100);
    Sfx("snd_crickets", true, 2, 0);
}

void FNaF4Game::TickMinigame(f32 dt, const FNaF4Inputs& in) {
    PtState& pt = m_pt;
    const bool flash = in.xHeld;                       // the console's X
    static const i32 kForkPos[2] = { 2, 3 };           // far left / far right

    if (in.bPressed) {
        // the dump's Escape quits; the console abandons to the card/lockbox
        SfxStop("snd_crickets");
        if (pt.fromExtras) { RequestScreen(SCR_LOCKBOX); m_lockT = 0.0f; }
        else                 GoWhatNight(m_night);
        return;
    }

    // the flash edge sounds (g44/48)
    if (flash != m_ptFlashPrev) {
        Sfx("snd_FLASHLIG_7_GEN-HDF11244", false, 3, 100);
        m_ptFlashPrev = flash;
        if (flash) pt.viewState = 1;                   // g42: the look state
        else if (pt.viewState == 1) pt.viewState = 0;  // g1: back to idle
    }
    if (flash) pt.darkT = 0.0f;                        // g41

    // the win/jumpscare latches
    if (pt.viewState == 99) {
        pt.viewAnim = 23;                              // g46: the jumpscare
        pt.scare = true;
        Sfx("snd_scream3", false, 4, 100);
    }
    if (pt.scare) {
        m_cardT += dt;
        if (m_cardT >= 1.5f) {
            SfxStop("snd_crickets");
            RequestScreen(SCR_GAMEOVER2);                  // g49: -> game over 2
            m_cardT = 0.0f;
        }
        return;
    }

    // the darkness accumulates only in the dark (g9), drives the move roll
    if (!flash) pt.darkT += dt;
    pt.moveGateT += dt;
    if (pt.moveGateT >= 2.0f && !flash && pt.darkT * 60.0f >= 400.0f) {
        pt.moveGateT = 0.0f;
        pt.darkT = 200.0f / 60.0f;
        pt.hallPos += 1;                               // one hall step
        pt.fork = 1 + rand() % 2;
        static const char* const kStep[8] = {
            "snd_quickwalk1", 0, 0, 0, "snd_quickwalk2", 0, 0, "snd_quickwalk3"
        };
        // v2.74: the counter must be CAPPED — the old "if (hallPos == 8)"
        // only caught the exact value, so hallPos kept growing and
        // kStep[hallPos - 1] read past the array (the catch at 8 also
        // became unreachable).
        if (pt.hallPos > 8) pt.hallPos = 8;            // got you — waits
        if (kStep[pt.hallPos - 1]) Sfx(kStep[pt.hallPos - 1], false, 3, 100);
        else Sfx((pt.fork == 1) ? "snd_right to left fastb"
                                : "snd_left to right fastb", false, 3, 100);
        if (pt.hallPos == 7) {                         // g61/55: stage 3
            if (pt.game == 1) {                        // g62: the BB taunt
                pt.bbVoiceT = 0.001f;
            }
        }
    }
    // BB: the 500 ms extra move roll at stage 3 (g45) + the voice lines
    if (pt.game == 1) {
        pt.stepT += dt;
        if (pt.stepT >= 0.5f) {
            pt.stepT = 0.0f;
            if (pt.hallPos == 7 && !flash) pt.hallPos = 8;
        }
        pt.bbVoiceT += dt;
        if (pt.bbVoiceT >= 2.0f) {
            pt.bbVoiceT = 0.0f;
            if ((rand() % 3) == 0) {
                static const char* const kBb[3] = { "snd_bb1b", "snd_bb2b", "snd_bb3b" };
                Sfx(kBb[rand() % 3], false, 8, 10);
            }
        }
    }

    // the flash resolution (g21 + g28-39): stage 1 -> he jumps back; the
    // far/close rooms -> the visible poses; stage 3 held -> the WIN
    if (flash && pt.viewState == 1) {
        if (pt.hallPos == 1) {
            pt.hallPos = 0;                            // g21: back to the chair
            pt.viewState = 2;                          // the jumped-back pose
            pt.viewAnim = 14;
            Sfx("snd_quickwalk3", false, 3, 100);
        } else if (pt.hallPos == 4 || pt.hallPos == 7) {
            Sfx("snd_drop", false, 5, 100);
            if (pt.hallPos == 7) {
                pt.viewState = 98;                     // g39: the win!
                pt.viewAnim = 22;
                pt.won = true;
                pt.winT = 0.0f;
                if (pt.game == 1) m_s3 = true;         // BB reward (s3 star)
            }
        } else if (pt.hallPos >= 2 && pt.hallPos <= 6) {
            pt.viewState = 3;                          // the visible poses
            pt.viewAnim = 15 + (pt.hallPos - 2);
        }
    }
    // the pose timers fall back to the look state (g34-38)
    if (pt.viewState == 3 && !flash) pt.viewState = 1;

    // the got-you flash (g46): flashing while he is AT the chair = caught
    if (flash && pt.hallPos == 8) {
        pt.viewState = 99;
    }

    // the clock (g54-60): 1 s decrement, <= 0 -> caught
    pt.clockT += dt;
    if (pt.clockT >= 1.0f && !pt.won) {
        pt.clockT -= 1.0f;
        pt.clock -= 1;
        if (pt.clock <= 0) {
            pt.scare = true;
            pt.viewState = 99;
            pt.viewAnim = 23;
            Sfx("snd_scream3", false, 4, 100);
        }
    }

    // the win hold (g50-52: 150 frames of the anim-22 view) then the exit
    if (pt.won) {
        pt.winT += dt * 60.0f;
        if (pt.winT >= 150.0f) {
            SfxStop("snd_crickets");
            if (pt.game == 0) {
                if (pt.fromExtras) { RequestScreen(SCR_LOCKBOX); m_lockT = 0.0f; }
                else                 GoWhatNight(m_night);   // g51: V2
            } else {
                RequestScreen(SCR_LOCKBOX);                // g51 BB: -> extras slot
                m_lockT = 0.0f;
            }
        }
    }
}

// ---- the lockbox (frame 9): after night 7; A unlocks, the lid floats ----

void FNaF4Game::TickLockbox(f32 dt, const FNaF4Inputs& in) {
    if (m_screen == SCR_LOADX) {                       // frame 11: instant
        RequestScreen(SCR_LOCKBOX);
        m_lockT = 0.0f;
        Sfx("snd_Deep_Ambience_With_Sc", true, 2, 15);
        return;
    }
    if (m_lockT == 0.0f) {
        SfxStop("snd_Deep_Ambience_With_Sc");
        Sfx("snd_Deep_Ambience_With_Sc", true, 2, 15);
    }
    m_lockT += dt;
    if (in.bPressed) {                                 // Escape -> end
        SfxStop("snd_Deep_Ambience_With_Sc");
        // v2.74: the dump's lockbox ends at the GAME OVER frame (group 12),
        // not the title.
        RequestScreen(SCR_GAMEOVER);
        m_cardT = 0.0f;
        return;
    }
    if (in.aPressed && m_lockLid < 1.0f) {
        m_lockLid = 0.001f;                            // g3/g4: the unlock anim
        Sfx("snd_unlock2", false, 1, 100);
    }
    if (m_lockLid > 0.0f) {
        m_lockLid += dt;
        if (m_lockLid >= 2.0f) m_lockLid = 2.0f;       // the lid is off
    }
    // v2.74: the dump's group 7 fades to black at 15000 ms and group 10
    // (20000 ms) ends the scene -> the game-over frame.
    if (m_lockT >= 20.0f) {                            // g10: the auto-end
        SfxStop("snd_Deep_Ambience_With_Sc");
        RequestScreen(SCR_GAMEOVER);
        m_cardT = 0.0f;
    }
}

// ---- the extras (frame 10) ----

// v2.186: the extras menu (frame 10) per the dump's event groups.
// Navigation: W/S = selection +/-1, clamped 0..9 (g1/g2, reset left/right);
// A/D = left/right +/-1 clamped 0..max (g15-17), with max per row — 6 on
// rows 0-3 (g14/28/31/41), 1 on rows 5 and 8 (g64/66/67 imply the shadow
// and BB picks are 0/1), and no pick at all on rows 4, 6, 7, 9 (g75-77).
// Beat gating: rows 2-5 (making fredbear / jumpscares / plushtrap / shadow
// freddy) need beat6, rows 6-8 (cheats / challenges / BB) need beat7/beat8
// (g29/32/51/58/59/65-67/130/144); locked rows are dimmed (g82-83/149-152).
// Row 6/7 cheat+challenge toggles are click-driven in the dump (g114-120)
// — the pad version keeps the row's pick 0..2 / 0..3 and toggles with A,
// preserving the dump's mutual exclusivity (mad freddy / insta-foxy /
// all nightmare, g118-120). Enter on row 4/8 launches the minigame via
// "minigame play" (g53-56/58-59 — the dump goes through the night win
// card for plushtrap; the port's intro is the same entry, flagged
// m_minigamePlay). Exit (row 9 / B) jumps to frame 4 "game over" in the
// dump (g68/86) — the port goes to the title, as before.
void FNaF4Game::TickExtras(f32 dt, const FNaF4Inputs& in) {
    (void)dt;
    // the per-row pick ceiling (g14/28/31/41 = 6, g64/66/67 = 1, else 0)
    i32 maxPick = 0;
    if (m_ex.row <= 3) maxPick = 6;
    else if (m_ex.row == 5 || m_ex.row == 8) maxPick = 1;
    else if (m_ex.row == 6) maxPick = 2;   // house map / fast nights / indicator
    else if (m_ex.row == 7) maxPick = 3;   // blind / mad freddy / insta-foxy / all nightmare

    if (in.upPressed && m_ex.row > 0) {
        --m_ex.row; m_ex.pick = 0;
        Sfx("snd_select3", false, 3, 80);
    }
    if (in.downPressed && m_ex.row < 9) {
        ++m_ex.row; m_ex.pick = 0;
        Sfx("snd_select3", false, 3, 80);
    }
    if (in.rightPressed && m_ex.pick < maxPick) {
        ++m_ex.pick; Sfx("snd_select3", false, 3, 80);
    }
    if (in.leftPressed && m_ex.pick > 0) {
        --m_ex.pick; Sfx("snd_select3", false, 3, 80);
    }
    if (in.bPressed) {
        SfxStop("snd_Deep_Ambience_With_Sc");
        SfxStop("snd_scream2");
        RequestScreen(SCR_TITLE);
        return;
    }
    if (in.aPressed) {
        switch (m_ex.row) {
            case 4:                                    // fun with plushtrap
                if (!m_beat6) break;
                m_minigamePlay = true;
                m_pt.game = 0;
                RequestScreen(SCR_INTRO);
                m_cardT = 0.0f;
                break;
            case 5:                                    // the shadow nights
                if (!m_beat6) break;
                m_shadow = m_ex.pick + 1;             // 0 -> night 7, 1 -> night 8
                m_ex.shadowStage = m_shadow - 1;
                SfxStop("snd_Deep_Ambience_With_Sc");
                GoWhatNight(m_shadow == 1 ? 7 : 8);    // g89-92 -> V2, Night 7/8
                break;
            case 8:                                    // fun with BB
                if (!m_beat8) break;
                m_minigamePlay = true;
                m_pt.game = 1;
                RequestScreen(SCR_INTRO);
                m_cardT = 0.0f;
                break;
            case 9:                                    // exit
                SfxStop("snd_Deep_Ambience_With_Sc");
                RequestScreen(SCR_TITLE);
                break;
            case 3:                                    // the jumpscare player
                if (!m_beat6) break;
                Sfx((m_ex.pick >= 5) ? "snd_scream3" : "snd_scream2",
                    false, 3, 100);
                break;
            case 6:                                    // the cheat toggles
                if (!m_beat7) break;
                if (m_ex.pick == 0) m_cheatHouseMap = !m_cheatHouseMap;
                else if (m_ex.pick == 1) m_fastNights = !m_fastNights;
                else m_cheatRadar = !m_cheatRadar;
                m_saveDirty = true;
                Sfx("snd_select3", false, 3, 80);
                break;
            case 7:                                    // the challenge toggles
                if (!m_beat8) break;
                if (m_ex.pick == 0) m_blindMode = !m_blindMode;
                else if (m_ex.pick == 1) {
                    m_madFreddy = !m_madFreddy;
                    if (m_madFreddy) m_allNightmare = false;   // g118
                } else if (m_ex.pick == 2) {
                    m_instaFoxy = !m_instaFoxy;
                    if (m_instaFoxy) m_allNightmare = false;   // g119
                } else {
                    m_allNightmare = !m_allNightmare;
                    if (m_allNightmare) {                      // g120
                        m_madFreddy = false; m_instaFoxy = false;
                    }
                }
                m_saveDirty = true;
                Sfx("snd_select3", false, 3, 80);
                break;
            default:
                Sfx("snd_select3", false, 3, 80);
                break;
        }
    }
}

// ---- the house cutscenes (frame 12): the walkable 5120x3840 world.
// v2.66g: THE DIALOGUE IS RECOVERED — the strings live in the frame-12
// events (act #88 "set paragraph text" per group), with the speaker color
// per line (act #83). The script below is verbatim; the scenes: 0 = the
// first-launch bedroom (g49-53), 1 = the hide-and-seek (g81-93), 2 = the
// plush/party day (g95-115), 3 = the closet (g117-133), 5 = the birthday
// finale (g143-154). Scene routing: 0 -> what night, 1-4 -> intro to
// plushtrap, > 4 -> title. ----

namespace {

// v2.177: the dialogue and the scene's actors are GENERATED from the dump
// (tools/gen_f4cut.py): the lines are the frame-12 events' act #88 (with
// the speaker colors of act #83) and the actors are the frame's Active
// objects with their positions and the visibility rules of the event
// groups.  The old hand-written script was a reconstruction with a few
// truncated lines; the generated one is the dump's text verbatim and also
// carries the dump's "text" counter per line (the actor rules use it).
typedef F4CsLine CsLine;
static const F4CsLine* const kCsScript = kF4CsScript;
static const i32 kCsScriptCount = kF4CsScriptCount;

} // file-local

// the renderer's read-only access to the recovered script
const char* Fnaf4CsLineText(i32 row) {
    const i32 n = kCsScriptCount;
    return (row >= 0 && row < n) ? kCsScript[row].text : "";
}
u32 Fnaf4CsLineColor(i32 row) {
    const i32 n = kCsScriptCount;
    return (row >= 0 && row < n) ? kCsScript[row].color : 0xFFFFFFFF;
}

void FNaF4Game::TickCutscene(f32 dt, const FNaF4Inputs& in) {
    CutsceneState& cs = m_cut;
    // the walk (g11/12: 100 ms, 25 px) in the house pages; the beds and
    // walls bound (dump frame 12 layout: houseHal b/walls at the edges)
    cs.stepT += dt;
    if (!cs.done && cs.stepT >= 0.1f) {
        cs.stepT -= 0.1f;
        f32 nx = cs.px, ny = cs.py;
        // v2.175: the console moves in the minigames with the LEFT STICK
        if (in.lookDir  != 0.0f) nx += in.lookDir  * 25.0f;
        if (in.lookDirY != 0.0f) ny -= in.lookDirY * 25.0f;
        if (nx < 180.0f) nx = 180.0f;
        if (nx > 1900.0f) nx = 1900.0f;
        if (ny < 200.0f) ny = 200.0f;
        if (ny > 560.0f) ny = 560.0f;
        cs.px = nx; cs.py = ny;
    }
    // the screen follow (g14-19: the 384/512 mid-lines, 768/1024 pages)
    if (cs.px > cs.camX + 512.0f + 512.0f) cs.camX += 1024.0f;
    if (cs.px < cs.camX + 512.0f - 512.0f) cs.camX -= 1024.0f;
    if (cs.py > cs.camY + 384.0f + 384.0f) cs.camY += 768.0f;
    if (cs.py < cs.camY + 384.0f - 384.0f) cs.camY -= 768.0f;
    if (cs.camX < 0.0f) cs.camX = 0.0f;
    if (cs.camY < 0.0f) cs.camY = 0.0f;
    if (cs.camX > 4096.0f) cs.camX = 4096.0f;
    if (cs.camY > 3072.0f) cs.camY = 3072.0f;

    // the scene timer + the REAL dialogue playback (the dump's act #88
    // lines, one per beat; Space/A advances like the original's click)
    cs.textT += dt;
    {
        // the lines of this scene
        i32 first = -1, count = 0;
        for (i32 i = 0; i < kCsScriptCount; ++i) {
            if (kCsScript[i].scene != cs.scene) continue;
            if (first < 0) first = i;
            count += 1;
        }
        if (first >= 0) {
            // v2.74: the dump's line beat is a 5000 ms periodic (frame 12
            // group 48) — the old build advanced the line every 3 s.
            const f32 kLineBeat = 5.0f;
            cs.lineT += dt;
            if (cs.lineT >= kLineBeat || in.aPressed) {
                cs.lineT = 0.0f;
                if (cs.line < count - 1) cs.line += 1;
            }
            cs.curLine = first + cs.line;
            cs.lineCount = count;
            // v2.177: the dump's "text" counter of the line (the actor
            // visibility rules use it: the cry 3 at 54, the bullies carry
            // at 61, the kid stuck at 67)
            cs.lineIdx = kCsScript[cs.curLine].idx;
        }
    }

    // v2.177: the scene's scare (the dump's g100/g101): the player walks
    // onto the "fox trigger" (the scene 1, the rect 1155,366 - 1391,493)
    // or the "fox trigger 2" (the scene 3, 2520,900 - 2632,932) -> the
    // scare sprite + the cry, and the scene ends (g74: the "cry" counter
    // >= 5 hides the boy and sets the "end" counter).
    if (cs.scare == 0) {
        const f32 hx = cs.px - 31.0f, hy = cs.py - 31.0f;      // the hitbox
        if (cs.scene == 1 &&
            hx < 1391.0f && hx + 62.0f > 1155.0f &&
            hy < 493.0f  && hy + 62.0f > 366.0f) {
            cs.scare = 1;
            cs.cry = true;
            cs.done = true;
            Sfx("snd_screamshort", false, 6, 100);
        } else if (cs.scene == 3 &&
                   hx < 2632.0f && hx + 62.0f > 2520.0f &&
                   hy < 932.0f  && hy + 62.0f > 900.0f) {
            cs.scare = 2;
            cs.cry = true;
            cs.done = true;
            Sfx("snd_screamshort", false, 6, 100);
        }
    }
    if (in.bPressed || cs.textT >= 90.0f) cs.done = true;
    if (cs.done) {
        cs.doneT += dt;
        if (cs.doneT >= 1.0f) {
            cs.doneT = 0.0f;
            SfxStop("snd_Deep_Ambience_With_Sc");
            if (cs.scene <= 0) {
                GoWhatNight(1);                        // g189: scene 0 -> card
            } else if (cs.scene <= 4) {
                m_minigamePlay = false;                // g190-193: V5
                m_pt.game = 0;
                RequestScreen(SCR_INTRO);                  // -> intro to plushtrap
                m_cardT = 0.0f;
            } else {
                RequestScreen(SCR_TITLE);                  // g194: -> title
            }
        }
    }
}

// ---- the ending (frame 13): the typewriter talk box. v2.67: the REAL
// script recovered from the frame's events (act #88 set-string + act #83
// color on the "talk box" Text object — child rows grey (120,120,120), the
// plush yellow (255,255,160)); the typewriter cadence and A/B advance come
// from the frame's own groups. ----

static const struct { const char* text; u32 color; } kEndScript[8] = {
    { "Can you hear me?",                   0xFF787878 },   // rgb(120,120,120)
    { "I don't know if you can hear me.",   0xFF787878 },
    { "....I'm sorry.",                     0xFF787878 },
    { "You're broken.",                     0xFFFFFFA0 },   // rgb(255,255,160)
    { "We are still your friends.",         0xFFFFFFA0 },
    { "Do you still believe that?",         0xFFFFFFA0 },
    { "I'm still here.",                    0xFFFFFFA0 },
    { "I will put you back together.",      0xFFFFFFA0 },
};

const char* Fnaf4EndLineText(i32 row) {
    return (row >= 0 && row < 8) ? kEndScript[row].text : (const char*)0;
}
u32 Fnaf4EndLineColor(i32 row) {
    return (row >= 0 && row < 8) ? kEndScript[row].color : 0xFFFFFFFF;
}

void FNaF4Game::TickEnding(f32 dt, const FNaF4Inputs& in) {
    m_endT += dt;
    m_endLetterT += dt;
    // v2.187: the dump does NOT type the talk box letter by letter. The
    // "text counter" advances every 1000 ms (g8) and, at 3/6/9/12/15/18/21
    // (g12-17), bumps the "text" counter; groups 21-35 then set the talk
    // box to the WHOLE next string instantly (and hide a plush on the
    // even values, g28/g30/g32/g34). The port's old "1 letter every
    // third tick" left the box empty or near-empty on screen. m_endTick
    // counts the 1 s steps since the last line swap; the line advances
    // at the group thresholds, first line at ~3 s, last at ~21 s.
    if (m_endLetterT >= 1.0f) {
        m_endLetterT -= 1.0f;
        ++m_endTick;
        static const i32 kAdvanceAt[7] = { 3, 6, 9, 12, 15, 18, 21 };
        if (m_endLine < 7 && m_endTick >= kAdvanceAt[m_endLine]) {
            ++m_endLine;
            m_endTick = 0;
        }
    }
    // Space/Ctrl/Enter (dump g9-11, require text > 0): skip to the next
    // string instantly. A = advance (the pad's Space); B keeps the old
    // port shortcut to the game-over frame.
    if (in.aPressed && m_endLine < 7) {
        ++m_endLine;
        m_endTick = 0;
        m_endLetterT = 0.0f;
    }
    // v2.74: the dump's ending ends at "text counter == 30" -> the GAME OVER
    // frame (group 20), not the title. The last line rests on screen from
    // ~21 s until the 30 s cap, as the dump's does.
    if (m_endT >= 30.0f || in.bPressed) {
        SfxStop("snd_Deep_Ambience_With_Sc");
        RequestScreen(SCR_GAMEOVER);
        m_cardT = 0.0f;
    }
}

// ------------------------------------------------------------
// bedroom
// ------------------------------------------------------------

void FNaF4Game::TickBedroom(f32 dt, const FNaF4Inputs& in) {
    if (m_gameover) return;

    // ---- walking (collapsed to the 5-position graph) ----
    if (m_walkT > 0.0f) {
        m_walkT -= dt;
        if (m_walkT <= 0.0f) {
            m_walkT = 0.0f;
            m_pos = m_walkTo;
            // v2.178: g370/g372 — returning to the centre after Fredbear
            // has spent 10+ seconds on the bed/in the closet triggers his
            // scare.  Below ten the "fredcheck" flag simply clears.  The
            // repels in TickFredbear keep this avoidable, unlike the old
            // invented stage-3 flash kill.
            if (m_pos == P_CENTER && m_fredbearAI > 0 && m_fredbearNearT >= 10.0f)
                TriggerJumpscare(358);
            // v2.185: g54 — the closetcreak animation plays when a
            // closet-walk ends at the centre (follow 37/38).
            // v2.185: g41/g43 + g54 — the closetcreak animation (11
            // cells, speed 50) plays when a closet walk-back ends at
            // the centre.  Only the walk INTO the closet from the centre
            // (m_walkDir == 1, side 1) qualifies: the CLOSET -> RIGHT
            // leg is a "dark right" walk, not a closetcreak.
            if (m_pos == P_CENTER && m_walkDir == 1 && m_walkSide == 1)
                m_closetCreakT = 11.0f / 30.0f;  // 11 cells @ 30 fps
        }
    } else {
        bool walk = false;
        Pos to = m_pos;
        i32 dir = 0;
        i32 side = 0;
        if (m_foxyGotYou) {
            // the forced flashlight: walking away or sleeping is fatal
            // (g44-46/257)
            if (in.aPressed || in.bPressed || in.downPressed)
                TriggerJumpscare(642);
        // v2.175: the console layout — A walks to the doors/closet (the
        // chain LEFT <-> CENTER <-> CLOSET <-> RIGHT), B walks back, and
        // the D-pad DOWN looks at the bed.  The direction ids are the
        // dump's dark-overlay animations (v2.185): 0 = "dark left",
        // 1 = "dark right", 2 = "dark center"; side 0 = walk out (the
        // anim fades in), side 1 = walk back (the reversed anim).
        } else if (in.aPressed) {
            if (m_pos == P_CENTER)      { to = P_CLOSET; dir = 1; side = 0; walk = true; }
            else if (m_pos == P_CLOSET) { to = P_RIGHT;  dir = 1; side = 0; walk = true; }
            else if (m_pos == P_LEFT)   { to = P_CENTER; dir = 0; side = 1; walk = true; }
        } else if (in.bPressed) {
            if (m_pos == P_CENTER)      { to = P_LEFT;   dir = 0; side = 0; walk = true; }
            else if (m_pos == P_CLOSET) { to = P_CENTER; dir = 1; side = 1; walk = true; }
            else if (m_pos == P_RIGHT)  { to = P_CLOSET; dir = 1; side = 1; walk = true; }
            else if (m_pos == P_BED)    { to = P_CENTER; dir = 2; side = 1; walk = true; }
        } else if (in.downPressed && m_pos == P_CENTER) {
            to = P_BED; dir = 2; side = 0; walk = true;   // the D-pad down: the bed
        }
        // v2.176: the D-pad UP toggles the control-tips overlay (the PC
        // build hides its tips with a key; here it is the free UP key)
        if (in.upPressed) m_tips = !m_tips;
        if (walk) {
            m_walkTo = to;
            m_walkDir = dir;
            m_walkSide = side;
            // v2.185: the walk is the dark animation at speed 50
            // (30 fps): 6 cells for dark left/right, 7 for dark center.
            // The old flat 0.45 s was a guess; the dump's "carpet run"
            // follows right behind the dark, so the dark alone is the
            // walk the port shows (see FNaF4Render).
            m_walkT = (dir == 2) ? (7.0f / 30.0f) : (6.0f / 30.0f);
            m_peeking = false;
            Sfx("snd_carpetrun1b", false, 5, 100);
        }
    }
    if (m_closetCreakT > 0.0f) {
        m_closetCreakT -= dt;
        if (m_closetCreakT < 0.0f) m_closetCreakT = 0.0f;
    }

    // ---- doors (the RT hold at the doors; creaks per g79-86/193-196) ----
    m_prevLeftShut = m_leftShut;  m_prevRightShut = m_rightShut;
    m_leftShut  = (m_pos == P_LEFT  && in.rtHeld && m_walkT <= 0.0f);
    m_rightShut = (m_pos == P_RIGHT && in.rtHeld && m_walkT <= 0.0f);
    if (m_leftShut && !m_prevLeftShut)
        Sfx((m_miniArt % 2) ? "snd_doorcreak1" : "snd_doorcreak3", false, 7, 100);
    if (!m_leftShut && m_prevLeftShut)
        Sfx((m_miniArt % 2) ? "snd_door2a" : "snd_door2b", false, 7, 100);
    if (m_rightShut && !m_prevRightShut)
        Sfx((m_miniArt % 2) ? "snd_doorcreak2" : "snd_doorcreak4", false, 7, 100);
    if (!m_rightShut && m_prevRightShut)
        Sfx("snd_door2c", false, 7, 100);

    // ---- the flashlight peek (the X hold; the click per g129-132) ----
    const bool wasPeeking = m_peeking;
    m_peeking = (in.xHeld && m_walkT <= 0.0f &&
                 (m_pos == P_LEFT || m_pos == P_RIGHT || m_pos == P_CLOSET || m_pos == P_BED));
    if (m_peeking && !wasPeeking)
        Sfx("snd_FLASHLIG_7_GEN-HDF11244", false, 10, 100);

    // ---- v2.176: the bed view (the dump's g410/g411/g232-235) ----
    // While the player stands in the centre the dump re-rolls the
    // "random" counter (1..100) every frame; the value it holds when the
    // player walks to the bed picks the Freddy art there (492, or
    // 805/806/807 at 1 % each).  The bed animation itself runs at the
    // dump's speed 90 (90 ticks per frame) while the flashlight is on.
    if (m_walkT <= 0.0f && m_pos == P_CENTER)
        m_bedRandom = 1 + (rand() % 100);
    if (m_pos == P_BED && m_peeking) m_bedAnimT += dt;
    else                               m_bedAnimT = 0.0f;

    // ---- listening (standing at a door holding nothing; g185-192) ----
    m_listening = 0;
    if (m_walkT <= 0.0f && !m_peeking && !in.rtHeld) {
        if (m_pos == P_LEFT)  m_listening = 1;
        if (m_pos == P_RIGHT) m_listening = 2;
    }
    ChVol(20, (m_listening == 1 && m_bonniePos == 1) ||
              (m_listening == 2 && m_chicaPos  == 1) ? 100 : 0);
    // Chica's kitchen (g306-308): audible through the right-door listen
    ChVol(19, m_listening == 2 ? (m_chicaPos == 0 ? 100 : 40) : 0);

    // ---- Freddy's nose (v2.175): the dump's g457 — clicking the "honk"
    // object while "viewing bed" == 1 plays the party-favor sample on
    // channel 30.  On the console that is the Y button.
    if (in.yPressed && m_walkT <= 0.0f && m_pos == P_BED)
        Sfx("snd_PartyFavorraspyPart_AC01__3", false, 30, 100);

    // ---- the lanes ----
    TickLanes(dt);
    TickFoxy(dt, m_peeking && m_pos == P_CLOSET);
    TickFreddy(dt, m_peeking && m_pos == P_BED);
    TickParanoia(dt);

    // Fredbear's closet breathing while watched (g97/98)
    if (m_fredbearAI > 0 && m_foxyIn)
        ChVol(27, (m_peeking && m_pos == P_CLOSET) ? 100 : 0);
    else
        ChVol(27, 0);

    // ---- the door-flash attacks (g201/202; DEVIATION: a shut door
    // blocks the flash-scare — the peek shows the closed door) ----
    if (m_peeking && m_pos == P_LEFT  && m_bonniePos == 1 && !m_leftShut)
        TriggerJumpscare(487);
    if (m_peeking && m_pos == P_RIGHT && m_chicaPos  == 1 && !m_rightShut)
        TriggerJumpscare(450);

    // ---- the bedroom attacks (g216/217: lie down while they linger) ----
    if (m_pos == P_BED && m_walkT <= 0.0f) {
        if (m_bonnieBed) { m_bonnieBed = false; TriggerJumpscare(592); }
        else if (m_chicaBed) { m_chicaBed = false; TriggerJumpscare(358); }
    }

    TickClock(dt);
}

// ------------------------------------------------------------
// clock (g380-385): raw ms -> 60 s per hour
// ------------------------------------------------------------

void FNaF4Game::TickClock(f32 dt) {
    m_hourClock += dt;
    // the "fast nights" cheat (extras): shorter hours — the factor is a
    // labeled approximation (the office's exact use isn't traced)
    const f32 kHour = m_fastNights ? 30.0f : 60.0f;
    if (m_hourClock >= kHour) {
        m_hourClock -= kHour;
        m_hour += 1;
        Sfx("snd_clockchime7", false, 3, 60);
        ApplyNightAI();
        if (m_hour >= 6) {                      // g385 -> the 5->6 AM screen
            RequestScreen(SCR_NIGHTWIN);
            m_cardT = 0.0f;
            Sfx("snd_alarmclock4", false, 2, 100);
        }
    }
}

// ------------------------------------------------------------
// Bonnie/Chica lanes (g150-167, 193-217, 298-308, 396/397)
// ------------------------------------------------------------

void FNaF4Game::TickLanes(f32 dt) {
    // the shared 5 s opportunity roll (g150/151)
    m_laneRollT += dt;
    if (m_laneRollT >= 5.0f) {
        m_laneRollT = 0.0f;
        if (m_listening != 1 && !m_leftShut && (rand() % 20) + 1 <= m_bonnieAI && m_bonniePos == 0) {
            m_bonniePos = 1;
            Sfx((m_miniArt % 2) ? "snd_walk1b" : "snd_walk2b", false, 5, 100);
        }
        if (m_listening != 2 && !m_rightShut && (rand() % 20) + 1 <= m_chicaAI && m_chicaPos == 0) {
            m_chicaPos = 1;
            Sfx((m_miniArt % 2) ? "snd_walk3b" : "snd_walk4b", false, 5, 100);
        }
    }

    // ignored at the door: he retreats after 10 s (g161/167)
    if (m_bonniePos == 1) {
        m_bonnieIgnoreT += dt;
        if (m_bonnieIgnoreT >= 10.0f && m_listening != 1 && !m_leftShut) {
            m_bonniePos = 0;
            m_bonnieIgnoreT = 0.0f;
            m_bonnieNearT = 0.0f;
            Sfx("snd_walk2b", false, 5, 100);
        }
    } else m_bonnieIgnoreT = 0.0f;
    if (m_chicaPos == 1) {
        m_chicaIgnoreT += dt;
        if (m_chicaIgnoreT >= 10.0f && m_listening != 2 && !m_rightShut) {
            m_chicaPos = 0;
            m_chicaIgnoreT = 0.0f;
            m_chicaNearT = 0.0f;
            Sfx("snd_walk4b", false, 5, 100);
        }
    } else m_chicaIgnoreT = 0.0f;

    // the shut-door visit: he comes, then leaves after 3 s (g197-200)
    if (m_leftShut && m_bonniePos == 1) {
        m_bonnieVisitT += dt;
        if (m_bonnieVisitT >= 3.0f) {
            m_bonnieVisitT = 0.0f;
            m_bonniePos = 0;
            Sfx("snd_walk1b", false, 5, 100);
        }
    } else m_bonnieVisitT = 0.0f;
    if (m_rightShut && m_chicaPos == 1) {
        m_chicaVisitT += dt;
        if (m_chicaVisitT >= 3.0f) {
            m_chicaVisitT = 0.0f;
            m_chicaPos = 0;
            Sfx("snd_walk3b", false, 5, 100);
        }
    } else m_chicaVisitT = 0.0f;

    // the linger timers: +1 per second at near, spent by lying down
    // (g298/303, alterable[6] > 20 + Night*4)
    const i32 kLinger = 20 + m_night * 4;
    if (m_bonniePos == 1) {
        m_bonnieNearT += dt;
        if (m_peeking && m_pos == P_LEFT) m_bonnieNearT = 0.0f;   // g303
        if (m_bonnieNearT > (f32)kLinger) m_bonnieBed = true;
    }
    if (m_chicaPos == 1) {
        m_chicaNearT += dt;
        if (m_peeking && m_pos == P_RIGHT) m_chicaNearT = 0.0f;   // g298-300
        if (m_chicaNearT > (f32)kLinger) m_chicaBed = true;
    }
}

// ------------------------------------------------------------
// the closet lane (g92-148, 255-258; Fredbear per g97/111/433/444)
// ------------------------------------------------------------

void FNaF4Game::FoxyEnterCloset(i32 stage) {
    // g133/g134/g146: entering the closet starts a fresh stage (3..7),
    // plays the run-and-enter sound and leaves the 5 s move flag clear.
    m_foxyIn = true;
    m_foxyLoc = FX_CLOSET;
    m_closetCounter = stage;
    m_foxyMove = false;
    Sfx("snd_runandenter", false, 5, 100);
}

void FNaF4Game::TickFoxy(f32 dt, bool viewingCloset) {
    if (m_gameover) return;

    // v2.178: Fredbear has his own counters and does NOT use Foxy's
    // stage-3 flash-bite.  The old shared branch killed on a stage-3 flash
    // and made nights 5/6 impossible.
    if (m_fredbearAI > 0) {
        TickFredbear(dt, viewingCloset);
        return;
    }

    const i32 ai = m_foxyAI;

    // g470: the "insta foxy" cheat puts him in the closet after 10 s.
    if (m_instaFoxy && !m_foxyIn) {
        m_instaFoxyT += dt;
        if (m_instaFoxyT >= 10.0f) {
            m_instaFoxyT = 0.0f;
            FoxyEnterCloset(3);
        }
    }

    // g112: a fresh 1..10 die every second.  g119: every 5 s a successful
    // Random(10) <= AI roll arms the movement flag (Fredbear takes the
    // same lane when his AI is up).  The old port skipped the lane and
    // incremented the closet stage every second, i.e. five times faster
    // than the dump even at AI 10.
    m_foxySecondT += dt;
    if (m_foxySecondT >= 1.0f) {
        m_foxySecondT -= 1.0f;
        m_foxyDice = 1 + (rand() % 10);
    }
    if (ai > 0) {
        m_foxyRollT += dt;
        if (m_foxyRollT >= 5.0f) {
            m_foxyRollT -= 5.0f;
            if (1 + (rand() % 10) <= ai) m_foxyMove = true;
        }
    }

    // g33/g65: the flashlight in Foxy's own hall sends him back to the
    // living-room centre (Bonnie/Chica must not be there; the port's
    // lanes already gate their hall presence separately).
    if (!m_foxyIn && m_peeking) {
        if (m_foxyLoc == FX_HALL_LEFT && m_pos == P_LEFT) {
            m_foxyLoc = FX_ROOM_CENTER;
            m_foxyMove = false;
        } else if (m_foxyLoc == FX_HALL_RIGHT && m_pos == P_RIGHT) {
            m_foxyLoc = FX_ROOM_CENTER;
            m_foxyMove = false;
        }
    }

    // g113-118: while the move flag is armed, the current 1 s die chooses
    // the next room.  A hall is entered only when that hall is NOT being
    // watched.  The center<->side moves reset the flag each time.
    if (!m_foxyIn && m_foxyMove) {
        switch (m_foxyLoc) {
            case FX_ROOM_CENTER:
                if (m_foxyDice <= 5) {
                    m_foxyLoc = FX_ROOM_LEFT;
                    Sfx((rand() % 2) ? "snd_right to left 1" : "snd_right to left 2",
                        false, 8, 100);
                } else {
                    m_foxyLoc = FX_ROOM_RIGHT;
                    Sfx((rand() % 2) ? "snd_left to right 1" : "snd_left to right 2",
                        false, 8, 100);
                }
                m_foxyMove = false;
                break;
            case FX_ROOM_LEFT:
                if (m_foxyDice <= 9) {
                    m_foxyLoc = FX_ROOM_CENTER;
                    m_foxyMove = false;
                } else if (!(m_pos == P_LEFT && m_peeking)) {
                    m_foxyLoc = FX_HALL_LEFT;
                    m_foxyMove = false;
                    Sfx("snd_foxyrun1", false, 9, 100);
                }
                break;
            case FX_ROOM_RIGHT:
                if (m_foxyDice <= 9) {
                    m_foxyLoc = FX_ROOM_CENTER;
                    m_foxyMove = false;
                } else if (!(m_pos == P_RIGHT && m_peeking)) {
                    m_foxyLoc = FX_HALL_RIGHT;
                    m_foxyMove = false;
                    Sfx("snd_foxyrun3", false, 10, 100);
                }
                break;
            default:
                // the halls have no further die transition; entering the
                // closet is driven by the player's side below.
                m_foxyMove = false;
                break;
        }
    }

    // g133/g134: Foxy leaves a hall for the closet only when the player is
    // at the OPPOSITE door ("what side" 5 for the left hall, 1 for the
    // right).  At the centre/closet/bed he waits in the hall.
    if (!m_foxyIn) {
        if (m_foxyLoc == FX_HALL_LEFT && m_pos == P_RIGHT)
            FoxyEnterCloset(3 + (rand() % 5));
        else if (m_foxyLoc == FX_HALL_RIGHT && m_pos == P_LEFT)
            FoxyEnterCloset(3 + (rand() % 5));
    }

    if (m_foxyIn) {
        if (viewingCloset) {
            // g138: looking into the closet drains one stage per second.
            m_closetTickT += dt;
            if (m_closetTickT >= 1.0f) {
                m_closetTickT -= 1.0f;
                if (m_closetCounter > 0) m_closetCounter -= 1;
            }
        } else if (m_foxyMove) {
            // g136: an armed 5 s roll adds one stage while unwatched.
            // A roll armed while watched stays pending, exactly as in the
            // dump (its alterable[1] is only cleared on this branch).
            if (m_closetCounter < 10) m_closetCounter += 1;
            m_foxyMove = false;
        }
        m_foxyGotYou = (m_closetCounter >= 10) ? 1 : 0;   // g147/g148
    } else {
        m_foxyGotYou = 0;
    }

    // the bite: flashing while he is at stage 3 (g255) — non-fatal, but it
    // does not stop the drain; Fredbear's version kills (g371)
    if (m_foxyIn && viewingCloset && m_closetCounter >= 6 && m_fredbearSndT <= 0.0f) {
        m_fredbearSndT = 3.0f;
        if (m_fredbearAI > 0) {
            TriggerJumpscare(358);                     // the fredbear scare
        } else {
            Sfx("snd_screamshort", false, 16, 100);
            m_biteT = 1.2f;                            // the bite overlay
        }
    }
    if (m_fredbearSndT > 0.0f) m_fredbearSndT -= dt;
}

// ------------------------------------------------------------
// Fredbear (the dump's g346-401): a separate object from Foxy
// ------------------------------------------------------------

void FNaF4Game::TickFredbear(f32 dt, bool viewingCloset) {
    if (m_gameover) return;

    // g346/g347: watching the closet for 3 s sends Fredbear back to a
    // living-room side.  This is what lets the player leave safely; the
    // old port kept him there forever and killed on a stage-3 flash.
    if (m_foxyIn && viewingCloset) {
        m_closetTickT += dt;
        if (m_closetTickT >= 3.0f) {
            m_closetTickT = 0.0f;
            m_foxyIn = false;
            m_foxyLoc = (rand() % 2) ? FX_ROOM_LEFT : FX_ROOM_RIGHT;
            m_foxyMove = false;
            m_closetCounter = 0;
            m_foxyGotYou = 0;
            m_fredbearNearT = 0.0f;
            m_fredbearMoveT = 0.0f;
        }
    } else {
        m_closetTickT = 0.0f;
    }

    // g447-450: every 30 s (20 s on the shadow nights) Fredbear spends one
    // of his remaining moves, going to the closet or the bed.  Nights 5/6
    // start with 4/2 moves respectively (g444-446).
    if (!m_foxyIn && m_foxyLoc != FX_BED) {
        m_fredbearMoveT += dt;
        const f32 period = (m_shadow != 0) ? 20.0f : 30.0f;
        if (m_fredbearMoveT >= period) {
            m_fredbearMoveT = 0.0f;
            if (m_fredbearAlt18 > 0) {
                --m_fredbearAlt18;
                if ((rand() % 2) == 0) {
                    FoxyEnterCloset(3 + (rand() % 5));
                } else {
                    m_foxyLoc = FX_BED;
                    m_foxyIn = false;
                    m_foxyMove = false;
                }
            }
        }
    }

    if (m_foxyLoc == FX_BED) {
        if (m_pos == P_BED && m_peeking) {
            // g349-351: two seconds watched makes him leave the bed for a
            // living-room side.  g400/g401: 15 s watched forces the closet
            // and "got you" — the order here matches the dump's repel path.
            m_fredbearBedWatchT += dt;
            m_fredbearBedT += dt;
            if (m_fredbearBedWatchT >= 2.0f) {
                m_foxyLoc = (rand() % 2) ? FX_ROOM_LEFT : FX_ROOM_RIGHT;
                m_fredbearBedWatchT = 0.0f;
                m_fredbearBedT = 0.0f;
                m_fredbearNearT = 0.0f;
                m_fredbearMoveT = 0.0f;
            } else if (m_fredbearBedT >= 15.0f) {
                m_fredbearBedT = 0.0f;
                m_pos = P_CLOSET;
                m_walkT = 0.0f;
                FoxyEnterCloset(10);
                m_foxyGotYou = 1;
            }
        } else {
            m_fredbearBedWatchT = 0.0f;
            m_fredbearBedT = 0.0f;
        }
    } else {
        m_fredbearBedWatchT = 0.0f;
        m_fredbearBedT = 0.0f;
    }

    // g368/g369: alterable[6] counts the time spent on the bed/in closet;
    // g366/g367 clears it anywhere else.  The centre-return attack is in
    // TickBedroom (g370/g372), not a stage-3 flash kill.
    if (m_foxyIn || m_foxyLoc == FX_BED) m_fredbearNearT += dt;
    else                                  m_fredbearNearT = 0.0f;

    m_foxyGotYou = (m_closetCounter >= 10) ? 1 : 0;
}

// ------------------------------------------------------------
// the bed lane (g227-254, 399, 433)
// ------------------------------------------------------------

void FNaF4Game::TickFreddy(f32 dt, bool viewingBed) {
    if (m_gameover || m_fredbearAI > 0) return;

    m_freddyT += dt;
    if (m_freddyT >= 4.0f) {          // g227: timer 4000, not viewing bed
        m_freddyT = 0.0f;
        if (!viewingBed) m_freddyCounter += m_freddyAI;
    }
    if (viewingBed) {                 // g231: drains 1 per 50 ms while you look
        m_bedTickT += dt;
        if (m_bedTickT >= 0.05f) {    // v2.74: the dump's tick is 50 ms
            m_bedTickT -= 0.05f;
            if (m_freddyCounter > 0) m_freddyCounter -= 1;
        }
    }

    // the minimonsters loop (g247/248/251/252)
    if (viewingBed && m_freddyCounter >= 10)      ChVol(21, 50);
    else if (!viewingBed && m_freddyCounter >= 30) ChVol(21, 2);
    else if (!viewingBed && m_freddyCounter >= 20) ChVol(21, 1);
    else                                          ChVol(21, 0);

    // the bed attack (g253/254): counter >= 60 while in bed
    if (m_freddyCounter >= 60 && m_pos == P_BED && m_walkT <= 0.0f)
        TriggerJumpscare(620);

    // the hallucination wall (g283-288): counter >= 80 — DEVIATION: the
    // dump's delayed forced flash collapsed to an immediate attack
    if (m_freddyCounter >= 80)
        TriggerJumpscare(m_fredbearAI > 0 ? 358 : 368);
}

// ------------------------------------------------------------
// paranoia (g259-288)
// ------------------------------------------------------------

void FNaF4Game::TickParanoia(f32 dt) {
    m_dangerT += dt;
    if (m_dangerT >= 0.2f) {          // g275: every 200 ms (was 4 s)
        m_dangerT = 0.0f;
        i32 total = 0;
        total += (m_bonniePos == 1) ? 2 : (m_bonniePos == 0 ? 1 : 0);
        total += (m_chicaPos  == 1) ? 2 : (m_chicaPos  == 0 ? 1 : 0);
        if (m_foxyIn) total += 2;
        if (m_freddyCounter < 20)      total += 0;
        else if (m_freddyCounter < 30) total += 1;
        else if (m_freddyCounter < 50) total += 3;
        else                           total += 5;
        m_totalDanger = total;
        // the flash schedule (g276-279): 5/4/3/2 s by danger
        if (total >= 5)      m_bfTimer = 2.0f;
        else if (total == 4) m_bfTimer = 3.0f;
        else if (total == 3) m_bfTimer = 4.0f;
        else if (total == 2) m_bfTimer = 5.0f;
    }

    if (m_totalDanger >= 2) {
        m_bfTimer -= dt;
        if (m_bfTimer <= 0.0f && m_bfHold <= 0.0f) {
            // the show length (g276-279): (5+R5)/(10+R10)/(10+R10)/(10+R30)
            i32 frames;
            if      (m_totalDanger >= 5) frames = 10 + rand() % 30;
            else if (m_totalDanger == 4) frames = 10 + rand() % 10;
            else if (m_totalDanger == 3) frames = 10 + rand() % 10;
            else                         frames = 5  + rand() % 5;
            m_bfHold = (f32)frames / 60.0f;
        }
    }
    if (m_bfHold > 0.0f) {
        m_bfHold -= dt;
        m_blackFlashA = (m_bfHold > 0.1f) ? 255.0f
                       : (m_bfHold / 0.1f) * 255.0f;   // fast fade
    } else {
        m_blackFlashA = 0.0f;
    }
}

// ---- v2.64: the fn4 save bridge ----

void FNaF4Game::ApplyProgressF4(const Progress::GameProgressF4& p) {
    m_lastNight = p.night < 1 ? 1 : (p.night > 6 ? 6 : p.night);
    m_night = p.night < 1 ? 1 : (p.night > 8 ? 8 : p.night);
    m_scene = p.scene;
    m_beat5 = p.beat5;
    m_beat6 = p.beat6;
    m_beat7 = p.beat7;
    m_beat8 = p.beat8;
    m_s1 = p.s1; m_s2 = p.s2; m_s3 = p.s3;
    m_s4 = p.s4; m_s5 = p.s5; m_s6 = p.s6;
    m_testFlag = p.test;
    m_cheatHouseMap = p.cheatHouseMap;
    m_fastNights = p.fastNights;
    m_cheatRadar = p.cheatRadar;
    m_blindMode = p.blindMode;
    m_instaFoxy = p.instaFoxy;
    m_madFreddy = p.madFreddy;
    m_allNightmare = p.allNightmare;
}

void FNaF4Game::FillProgressF4(Progress::GameProgressF4& p) const {
    p.night = m_night;
    p.scene = m_scene;
    p.beat5 = m_beat5;
    p.beat6 = m_beat6;
    p.beat7 = m_beat7;
    p.beat8 = m_beat8;
    p.s1 = m_s1; p.s2 = m_s2; p.s3 = m_s3;
    p.s4 = m_s4; p.s5 = m_s5; p.s6 = m_s6;
    p.test = m_testFlag;
    p.cheatHouseMap = m_cheatHouseMap;
    p.fastNights = m_fastNights;
    p.cheatRadar = m_cheatRadar;
    p.blindMode = m_blindMode;
    p.instaFoxy = m_instaFoxy;
    p.madFreddy = m_madFreddy;
    p.allNightmare = m_allNightmare;
}

} // namespace fnaf
