/**
 * SLGame.cpp: v2.65 — Sister Location wave 1 (see SLGame.h).
 * Dump authority: Dumps/Sister Location/Events/*.txt + docs/SL_MECHANICS.md
 * (the pinned digest). Timers are RAW MILLISECONDS. The room frames are
 * storyboard slots directly (SL prints its jump names correctly, unlike
 * FNAF1/3/4 — verified); the global `go to` counter arms travel and the
 * frame-4 "load" router consumes it every 200 ms.
 * Deviations are labeled inline.
 */

#include "SLGame.h"
#include "SLHot.h"       // v2.157: the generated clickable-object table
#include "SLCut.h"       // v2.158: the prologue's stages (the dump's frame 16)
#include "SLRooms.h"     // v2.157: the room sizes (the cursor's transform)
#include "SLWave.h"      // v2.157: the wave-2 room sizes
#include "XdkCompat.h"   // Snprintf
#include <stdlib.h>
#include <string.h>     // v2.161: strcmp (the overlay names)

namespace fnaf {

// v2.157: the virtual cursor's speed (px/s at full tilt) — the console
// build has a "cursor speed" setting in the pause menu; the port uses the
// default and exposes it through SLGame::SetCurSpeed.
static const f32 kSLCursorSpeed = 700.0f;

// the day plan's destination room per night (the TickHub switch), used to
// stream the BIG room behind the hub dwell + vent crawl
static i32 HubRoomFrame(i32 night) {
    switch (night) {
        case 1: return SLGame::SCR_BABY;      // night 1: Baby's Room
        case 2: return SLGame::SCR_BALLORA;   // night 2: via the left vent
        case 3: return SLGame::SCR_BREAKER;   // night 3: via the right vent
        case 4: return SLGame::SCR_BREAKER;   // night 4: the P&S chain start
        default: return SLGame::SCR_FUNTIME;  // nights 5+: Funtime Auditorium
    }
}

// ------------------------------------------------------------
// construction / helpers
// ------------------------------------------------------------

SLGame::SLGame() {
    preloadFrame = 0;   // v2.78: the module wires it (offline probe = no-op)
    ResetToTitle();
}

// v2.78: fire the streaming preload for one dump frame (Screen == frame
// index here). Null-guarded: the offline probe runs without a pak hook.
static void PreloadDumpFrame(SLGame& g, i32 frame) {
    if (g.preloadFrame) g.preloadFrame(frame);
}

// the go-to code -> destination frame, the same translation the frame-4
// "load" router performs in TickLoad (used to preload DURING the trip)
static i32 GoToTargetFrame(i32 code) {
    switch (code) {
        case 1:  return SLGame::SCR_ELEVATOR;   // the ride
        case 3:  return SLGame::SCR_HUB;        // Circus Control
        case 5:
        case 8:  return SLGame::SCR_TOVENT;     // the vent hop
        case 6:
        case 11: return SLGame::SCR_BREAKER;
        case 7:  return SLGame::SCR_BALLORA;
        case 10: return SLGame::SCR_FUNTIME;
        case 12: return SLGame::SCR_BABY;
        case 13: return SLGame::SCR_SCOOPING;
        case 30: return SLGame::SCR_BATHROOM;
        default: return -1;                     // 2/4/9 hold (self)
    }
}

void SLGame::ResetToTitle() {
    m_screen = SCR_WARNING;
    m_night = 1;
    m_optionSelected = 0;
    m_started = false;
    m_dieRoute = 1;
    m_goTo = 0;
    m_scriptEvent = 0;
    m_print = 0;
    m_loadT = 0.0f;
    m_pan = 0.0f;
    m_panTarget = 0.0f;
    m_crawl = 0;
    m_wHeldOnce = false;
    m_wPrev = false;         // v2.157: the walk's press edge
    m_walkEdge = false;
    m_wArmT = 0.0f;
    m_quick = 0;
    m_progress = 0;
    m_notch = 0;
    m_ventGoing = 0;
    m_stepSndT = 0.0f;
    // v2.122: these three were never initialised: Ballora's side-change
    // roll, the 100 ms walk tick and the EXTRAS jumpscare preview (a
    // garbage m_previewT > 0 would fire a preview right after the boot).
    m_sideT = 0.0f;
    m_walkTickT = 0.0f;
    m_previewT = 0.0f;
    m_distance = 0;
    m_moving = false;
    m_contWalkT = 0.0f;
    m_leftPan = 0;
    m_dancer = false;
    m_panT = 0.0f;
    m_moveT = 0.0f;
    m_dirSide = 0;
    m_flashCharge = 50.0f;
    m_foxyDist = 0;
    m_foxyApproach = false;
    m_foxyRollT = 0.0f;
    m_foxyPos = 0;
    m_foxyPosT = 0.0f;
    m_backwards = false;
    m_haveKeycard = false;
    m_elevatorState = 0;
    m_elevatorT = 0.0f;
    m_elevButtonT = 0.0f;
    m_brkPanel = 0; m_brkFill = 0.0f; m_brkFreddy = 0;
    m_brkRollT = 0.0f; m_brkAnimT = 0.0f;
    m_psTimer = 0.0f; m_psPuppets = 0; m_psPick = 0;
    m_psPuppet1 = m_psPuppet2 = false;
    m_psPup1T = m_psPup2T = 0.0f; m_psKill = 0;
    m_deskHold = 0.0f; m_deskTotal = 0.0f; m_deskPeek = false;
    m_scareT = 0.0f;
    m_scareImg = 0;
    m_cardT = 0.0f;
    m_frameT = 0.0f;
    m_lastScreen = m_screen;
    m_time = 0.0f;
    m_winT = 0.0f;
    m_tvT = 0.0f;
    m_girlT = 0.0f;
    m_girlLine = 0;
    // v2.91 finale-wave state
    m_finalT = 0.0f; m_finalHour = 12; m_finalRollT = 20.0f;
    m_finalCue = false; m_finalHideT = 0.0f;
    m_custRow = 0;
    for (int i = 0; i < 10; ++i) m_custDiff[i] = 0;
    m_custHourT = 0.0f; m_custHour = 12;
    for (int i = 0; i < 3; ++i) { m_custRollT[i] = 0.0f; m_custLane[i] = false; m_custDoor[i] = false; }
    m_custWins = 0;
    m_cust8bit = false;
    m_saveDirty = false;
    m_current = 1;
    m_intro = false;
    m_night2Checkpoint = false;
    m_cutStage = 0;
    m_cutT = 0.0f;
    m_cutVoice[0] = 0;
    m_intro4Continue = false;
    m_beat1 = false;
    m_beat3 = false;
    m_keycard = false;
    m_endsceneno = 0;
    m_star104 = false;
    // v2.157: the virtual cursor starts in the middle of the screen
    m_curX = 640.0f;
    m_curY = 360.0f;
    m_curSpeed = kSLCursorSpeed;
    m_curWrap = true;         // the console's "cursor wraparound" default
    m_curVisible = false;
    // v2.161: the wave-2 camera + the overlays' alpha
    m_camX = 0.0f; m_camY = 0.0f;
    m_inkBlack = 0; m_inkBlack2 = 0; m_inkIntro = 255; m_inkFinal = 0;
    m_fadeAlive = true;
    m_panOn = false;
    m_parallaxA = 0.0f; m_parallaxB = 0.0f;
}

void SLGame::Sfx(const char* s, bool loop, i32 ch, i32 vol) {
    if (audio.play) audio.play(s, loop, ch, vol);
}
void SLGame::SfxStop(const char* s) {
    if (audio.stop) audio.stop(s);
}
void SLGame::SfxPan(i32 ch, i32 pan) {
    if (audio.pan) audio.pan(ch, pan);
}

// ------------------------------------------------------------
// v2.157: the virtual cursor (the official console scheme)
// ------------------------------------------------------------
// The PC build moves an invisible 2x2 px Active ("Active 2" / "target" /
// "clickpoint") with the mouse, and the game hit-tests it against the
// clickable objects (the Active collision condition).  The console build
// moves the same proxy with the RIGHT stick — the reference scheme is
// "aim at the screen buttons -> A".
//
// The port keeps the pointer in the 1280x720 screen space (a console
// pointer) and converts it into the room's own space for the hit test,
// because the rooms are drawn scaled to the window (and the Ballora
// pans).  The clickable objects and their rectangles come from the dump
// (include/SLHot.h, generated by tools/offline/gen_slhot.py) — the very
// rectangles the mouse proxy was tested against.

void SLGame::TickCursor(f32 dt, const SLInputs& in) {
    if (in.aimX == 0.0f && in.aimY == 0.0f) return;
    m_curX += in.aimX * m_curSpeed * dt;
    m_curY -= in.aimY * m_curSpeed * dt;   // the stick's Y is up-positive
    if (m_curWrap) {
        while (m_curX < 0.0f)     m_curX += 1280.0f;
        while (m_curX >= 1280.0f)  m_curX -= 1280.0f;
        while (m_curY < 0.0f)     m_curY += 720.0f;
        while (m_curY >= 720.0f)   m_curY -= 720.0f;
    } else {
        if (m_curX < 0.0f) m_curX = 0.0f;
        else if (m_curX > 1279.0f) m_curX = 1279.0f;
        if (m_curY < 0.0f) m_curY = 0.0f;
        else if (m_curY > 719.0f) m_curY = 719.0f;
    }
}

// the room's own size (the dump's frame size) per screen
static void SLRoomSize(i32 screen, int& w, int& h) {
    switch (screen) {
        case SLGame::SCR_ELEVATOR:  w = SLElevRoomW; h = SLElevRoomH; break;
        case SLGame::SCR_VENT:      w = SLVentRoomW; h = SLVentRoomH; break;
        case SLGame::SCR_HUB:       w = SLHubRoomW;  h = SLHubRoomH;  break;
        case SLGame::SCR_BABY:      w = SLBabyRoomW; h = SLBabyRoomH; break;
        case SLGame::SCR_BALLORA:   w = SLBalloraRoomW; h = SLBalloraRoomH; break;
        case SLGame::SCR_BREAKER:   w = SLBreakerRoomW; h = SLBreakerRoomH; break;
        case SLGame::SCR_FUNTIME:   w = SLFuntimeRoomW; h = SLFuntimeRoomH; break;
        case SLGame::SCR_CUSTMENU:  w = SLCustMenuW; h = SLCustMenuH; break;
        case SLGame::SCR_CUSTLEVEL: w = SLCustLevelW; h = SLCustLevelH; break;
        case SLGame::SCR_FINAL:     w = SLFinalW; h = SLFinalH; break;
        default: w = 1280; h = 720; break;
    }
}

// the screen point -> the room's own space (the same transform the
// renderer uses: the walk rooms are scaled to the window's height and
// pan sideways, the P&S and the wave-2 screens are drawn 1:1)
void SLGame::ScreenToRoom(i32 screen, f32 sx, f32 sy, f32& wx, f32& wy) const {
    switch (screen) {
        case SCR_PS:
        case SCR_PS2:
        case SCR_CUSTMENU:
        case SCR_CUSTLEVEL:
        case SCR_FINAL:
            wx = sx + m_pan;      // the dump's own instance lists, 1:1
            wy = sy;
            return;
        default: break;
    }
    int rw = 1280, rh = 720;
    SLRoomSize(screen, rw, rh);
    const f32 scale = 720.0f / (f32)(rh > 0 ? rh : 1);
    const f32 offX = (1280.0f - (f32)rw * scale) * 0.5f - m_pan;
    wx = (sx - offX) / scale;
    wy = sy / scale;
}

// the hotspot table of one screen (the dump's clickable objects)
const void* SLGame::HotTable(i32 screen, int& count) const {
    count = 0;
    switch (screen) {
        case SCR_TITLE:    count = SLHot1Count; return SLHot1;
        case SCR_ELEVATOR: count = SLHot2Count; return SLHot2;
        case SCR_HUB:      count = SLHot5Count; return SLHot5;
        case SCR_BABY:     count = SLHot6Count; return SLHot6;
        case SCR_BALLORA:  count = SLHot8Count; return SLHot8;
        case SCR_BREAKER:  count = SLHot9Count; return SLHot9;
        case SCR_FUNTIME:  count = SLHot10Count; return SLHot10;
        case SCR_PS:       count = SLHot11Count; return SLHot11;
        case SCR_PS2:      count = SLHot19Count; return SLHot19;
        case SCR_UNDERDESK:count = SLHot13Count; return SLHot13;
        case SCR_EXTRAS:   count = SLHot18Count; return SLHot18;
        case SCR_CUSTMENU: count = SLHot29Count; return SLHot29;
        case SCR_CUSTLEVEL:count = SLHot31Count; return SLHot31;
        case SCR_FINAL:    count = SLHot27Count; return SLHot27;
        default: break;
    }
    return 0;
}

// is the cursor over one of the dump's clickable objects?
bool SLGame::CursorOver(i32 hotId) const {
    if (hotId == SLHOT_NONE) return false;
    int count = 0;
    const SLHotSpot* t = (const SLHotSpot*)HotTable((i32)m_screen, count);
    if (!t || count <= 0) return false;
    f32 wx = 0.0f, wy = 0.0f;
    ScreenToRoom((i32)m_screen, m_curX, m_curY, wx, wy);
    for (int i = 0; i < count; ++i) {
        if (t[i].id != hotId) continue;
        if (wx >= (f32)t[i].x && wx <= (f32)t[i].x + (f32)t[i].w &&
            wy >= (f32)t[i].y && wy <= (f32)t[i].y + (f32)t[i].h)
            return true;
    }
    return false;
}

// the first object under the cursor (SLHOT_NONE when none)
i32 SLGame::CursorHit() const {
    int count = 0;
    const SLHotSpot* t = (const SLHotSpot*)HotTable((i32)m_screen, count);
    if (!t || count <= 0) return SLHOT_NONE;
    f32 wx = 0.0f, wy = 0.0f;
    ScreenToRoom((i32)m_screen, m_curX, m_curY, wx, wy);
    for (int i = 0; i < count; ++i) {
        if (wx >= (f32)t[i].x && wx <= (f32)t[i].x + (f32)t[i].w &&
            wy >= (f32)t[i].y && wy <= (f32)t[i].y + (f32)t[i].h)
            return t[i].id;
    }
    return SLHOT_NONE;
}

// v2.157: the audit/test hook — put the cursor over one of the dump's
// clickable objects (the room space -> the screen space, the inverse of
// ScreenToRoom)
bool SLGame::DebugCursorTo(i32 hotId) {
    int count = 0;
    const SLHotSpot* t = (const SLHotSpot*)HotTable((i32)m_screen, count);
    if (!t || count <= 0) return false;
    for (int i = 0; i < count; ++i) {
        if (t[i].id != hotId) continue;
        const f32 wx = (f32)t[i].x + (f32)t[i].w * 0.5f;
        const f32 wy = (f32)t[i].y + (f32)t[i].h * 0.5f;
        switch (m_screen) {
            case SCR_PS:
            case SCR_PS2:
            case SCR_CUSTMENU:
            case SCR_CUSTLEVEL:
            case SCR_FINAL:
                m_curX = wx - m_pan;
                m_curY = wy;
                break;
            default: {
                int rw = 1280, rh = 720;
                SLRoomSize((i32)m_screen, rw, rh);
                const f32 scale = 720.0f / (f32)(rh > 0 ? rh : 1);
                const f32 offX = (1280.0f - (f32)rw * scale) * 0.5f - m_pan;
                m_curX = wx * scale + offX;
                m_curY = wy * scale;
                break;
            }
        }
        return true;
    }
    return false;
}

// ------------------------------------------------------------
// the go-to router (frame 4 "load"): arm a code -> fade -> SCR_LOAD eats
// it every 200 ms (five hits = the ~1 s trip)
// ------------------------------------------------------------

void SLGame::GoTo(i32 code) {
    m_goTo = code;
    ArmRouter();
    // v2.78: the destination is decidable NOW — stream its room behind the
    // SCR_LOAD trip (~1 s) + the two fades (the dump's own transitions).
    const i32 target = GoToTargetFrame(code);
    if (target >= 0) PreloadDumpFrame(*this, target);
}

void SLGame::ArmRouter() {
    m_loadT = 0.0f;
    m_screen = SCR_LOAD;    // the fade begins now
}

void SLGame::TickLoad(f32 dt) {
    m_loadT += dt;
    if (m_loadT >= 0.2f) {
        // the 200 ms consume (the print counter blocks travel — we always
        // have it released when the router opens)
        m_loadT = 0.0f;
        switch (m_goTo) {
            case 1:
                // v2.74: the router must RE-ARM the ride — the old code kept
                // the state 4 (doors open) from the previous visit, and with
                // no state-4 arm in TickElevator the screen froze forever
                // (softlock on nights 2+).
                m_elevatorState = 0;
                m_elevatorT = 0.0f;
                m_elevButtonT = 0.0f;
                m_screen = SCR_ELEVATOR;
                // v2.78: the ride (25 s + 10 s of doors) is the dump's own
                // loading window — pull the hub behind it.
                PreloadDumpFrame(*this, SCR_HUB);
                break;                                    // the ride
            case 3:
                m_screen = SCR_HUB;
                // v2.78: the night's room is already decidable from the day
                // plan — stream it behind the hub dwell (6 s) + the trip +
                // the vent crawl (~17 s).
                PreloadDumpFrame(*this, HubRoomFrame(m_night));
                break;                                    // Circus Control
            case 5:
            case 8:  m_screen = SCR_TOVENT;    break;   // the vent hop
            case 6:
            case 11: m_screen = SCR_BREAKER;   break;
            case 7:  m_screen = SCR_BALLORA;   break;
            case 10: m_screen = SCR_FUNTIME;   break;
            case 12: m_screen = SCR_BABY;      break;
            case 13: m_screen = SCR_SCOOPING;  break;
            case 30: m_screen = SCR_BATHROOM;  break;
            default: m_screen = SCR_LOAD; break;        // 2/4/9 hold (self)
        }
        m_goTo = 0;                                     // consumed
        if (m_screen != SCR_LOAD) m_cardT = 0.0f;
    }
}

// ------------------------------------------------------------
// tick
// ------------------------------------------------------------

void SLGame::Tick(f32 dt, const SLInputs& in) {
    m_time += dt;
    // v2.161: the frame clock — the CTF runtime restarts every object's
    // animation with the frame, so the wave-2 screens' animations run
    // from the frame's start.
    if (m_screen != m_lastScreen) {
        m_lastScreen = m_screen;
        m_frameT = 0.0f;
    }
    m_frameT += dt;

    // v2.157: the right stick moves the virtual cursor (the console
    // scheme) — it runs on every screen, the rooms only show it.
    TickCursor(dt, in);
    // the walk's PRESS edge (the dump's "key W pressed" - the Funtime's
    // distance grows on the press, not on every frame of the hold)
    m_walkEdge = in.wHeld && !m_wPrev;
    m_wPrev = in.wHeld;
    m_curVisible = (m_screen == SCR_ELEVATOR || m_screen == SCR_VENT ||
                    m_screen == SCR_HUB      || m_screen == SCR_BABY ||
                    m_screen == SCR_BALLORA  || m_screen == SCR_FUNTIME ||
                    m_screen == SCR_BREAKER  || m_screen == SCR_PS ||
                    m_screen == SCR_PS2      || m_screen == SCR_UNDERDESK ||
                    m_screen == SCR_CUSTMENU || m_screen == SCR_CUSTLEVEL ||
                    m_screen == SCR_FINAL);

    // the jumpscare override runs the scream then the game over
    if (m_scareT > 0.0f) {
        m_scareT += dt;
        if (m_scareT >= 1.4f) {
            m_scareT = 0.0f;
            // v2.74: the room loops must die with the room (they used to
            // bleed into the game-over screen and the next night).
            SfxStop("snd_control room power down vrs3");
            SfxStop("snd_drips");
            SfxStop("snd_Dark amb v4");
            SfxStop("snd_elevator ride loop");
            SfxStop("snd_Ballora_gallery");
            // v2.91: the custom-night office dies into its own death screen
            // (TRANSITIONS: 31 -> 32), everything else -> the game over
            m_screen = (m_screen == SCR_CUSTLEVEL) ? SCR_CUSTDEATH : SCR_GAMEOVER;
            m_cardT = 0.0f;
        }
        return;
    }
    // v2.74: the extras jumpscare PREVIEW (a scare for a beat, no routing)
    if (m_previewT > 0.0f) {
        m_previewT += dt;
        if (m_previewT >= 1.4f) m_previewT = 0.0f;
    }

    switch (m_screen) {
        case SCR_WARNING:   TickWarning(dt, in);   break;
        case SCR_TITLE:     TickTitle(in);        break;
        case SCR_ELEVATOR:  TickElevator(dt, in); break;
        case SCR_VENT:      TickVent(dt, in);     break;
        case SCR_LOAD:      TickLoad(dt);         break;
        case SCR_HUB:       TickHub(dt, in);      break;
        case SCR_BABY:      TickBaby(dt, in);     break;
        case SCR_TOVENT:    TickToVent(dt);       break;
        case SCR_BALLORA:   TickBallora(dt, in);  break;
        case SCR_BREAKER:   TickBreaker(dt, in);  break;
        case SCR_FUNTIME:   TickFuntime(dt, in);  break;
        case SCR_PS:
        case SCR_PS2:
            TickPS(dt, in);
            break;
        case SCR_WINNIGHT:  TickWinNight(dt);     break;
        case SCR_UNDERDESK: TickDesk(dt, in);     break;
        case SCR_EXTRAS:    TickExtras(dt, in);   break;
        case SCR_SCOOPING:
        case SCR_REDFADE:
        case SCR_BATHROOM:
        case SCR_CREDITS:
            TickChain(dt, in);                    // the night-4/5 end chain
            break;
        case SCR_DEATH:     TickDeath(dt, in);    break;
        case SCR_GAMEOVER:  TickGameOver(dt, in); break;
        case SCR_TVSHOW:    TickTvShow(dt);       break;
        case SCR_GIRLVOICE: TickGirlVoice(dt);    break;
        // v2.91 finale wave (the dump's frames 17/27/29-35)
        case SCR_CUTN4:     TickCutN4(dt, in);     break;
        case SCR_INTRO4:    TickIntro4(dt, in);    break;
        case SCR_FINAL:     TickFinal(dt, in);     break;
        case SCR_CUSTMENU:  TickCustMenu(dt, in);  break;
        case SCR_CUSTWAIT:  TickCustWait(dt);      break;
        case SCR_CUSTLEVEL: TickCustLevel(dt, in); break;
        case SCR_CUSTDEATH: TickCustDeath(dt);     break;
        case SCR_CUSTWIN:   TickCustWin(dt);       break;
        case SCR_CUST8BIT:  TickCust8bit(dt, in);  break;
        case SCR_FINALCS:   TickFinalCS(dt, in);   break;
        case SCR_GAME8BIT:  TickGame8Bit(dt, in);  break;
        default:
            // the wave-2 screens (scooping chain, extras, custom night, the
            // 8-bit game, the keypad) hold with A -> title (labeled)
            // v2.77: the skip is A (as the comment always said) — B was the
            // dump's Escape and the core took it for the boot selector, so
            // the cutscene could not be skipped at all.
            m_cardT += dt;
            if (in.aPressed || m_cardT >= 12.0f) {
                m_cardT = 0.0f;
                // v2.74: the first-launch "Night 4" cutscene (frame 16) ends
                // in Baby's Room (the dump's frame 6 "fade out" jump), not
                // in the title.
                if (m_screen == SCR_CUTN4) {
                    m_screen = SCR_BABY;
                    m_cardT = 0.0f;
                } else {
                    m_screen = SCR_TITLE;
                }
            }
            break;
    }
}

// ------------------------------------------------------------
// Warning (frame 0): the legal splash; INI load; Delete = the dump wipe
// ------------------------------------------------------------

void SLGame::TickWarning(f32 dt, const SLInputs& in) {
    m_cardT += dt;
    // v2.73: the dump's frame_0 advance timer is a one-shot 3000 ms = 3 s
    // (was 2 s; the old "60 s" note in SL_MECHANICS was the /50 annotation).
    //
    // v2.74: the dump's frame 0 routing (groups 7/8): the warning fades and
    // then jumps to frame 16 "Night 4" (the first-launch Baby monologue) when
    // "played intro yet" == 0, otherwise to the next frame (the title). The
    // port always went to the title, so the SL intro never played.
    if (m_cardT >= 3.0f || in.aPressed || in.bPressed) {
        m_cardT = 0.0f;
        m_screen = m_intro ? SCR_TITLE : SCR_CUTN4;
        // the dump's title theme (frame 1: "Gradual Liquidation" ch1)
        Sfx("snd_Gradual Liquidation", true, 1, 15);
    }
}

// ------------------------------------------------------------
// Title (frame 1): new game / continue / extras / custom (+custom wall)
// ------------------------------------------------------------

void SLGame::TickTitle(const SLInputs& in) {
    if (in.upPressed)
        m_optionSelected = (m_optionSelected + 3) % 4;
    if (in.downPressed)
        m_optionSelected = (m_optionSelected + 1) % 4;
    if (in.aPressed) {
        switch (m_optionSelected) {
            case 0:                                       // new game
                // v2.158: the dump's frame 1 groups 46/50 — a new game
                // writes "current" := 1 and sets the night counter; the
                // unlock flags (beat1/beat3/keycard/104/intro) SURVIVE
                // it, only the Warning-frame Delete wipes them.  The old
                // build cleared the keycard and the intro here.
                m_current = 1;
                m_night = 1;
                m_started = true;
                m_saveDirty = true;
                SfxStop("snd_Gradual Liquidation");
                NightStart();
                break;
            case 1:                                       // continue
                // the dump's frame 1 groups 61/62: the loaded night is
                // clamped to 1..5 (and the INI rewritten with it — the
                // clamp happens in ApplyProgressSL, at the title's boot)
                m_night = m_current < 1 ? 1 : (m_current > 5 ? 5 : m_current);
                m_started = true;
                SfxStop("snd_Gradual Liquidation");
                NightStart();
                break;
            case 2:
                m_screen = SCR_EXTRAS;                    // extras (wave 2 hold)
                m_cardT = 0.0f;
                break;
            case 3:
                if (m_beat3) {
                    m_screen = SCR_CUSTMENU;              // the custom night
                    m_cardT = 0.0f;
                }
                break;
        }
    }
}

// ------------------------------------------------------------
// the night presets (docs §6): the Script Event block per night + the
// start rooms
// ------------------------------------------------------------

void SLGame::NightStart() {
    // per-night Script Event presets (docs §5): night 1 starts the chain at
    // 0, night 2 at 50, night 3 at 100, night 4 resumes at 57, night 5 at 500
    static const i32 kPreset[6] = { 0, 0, 50, 100, 57, 500 };
    m_scriptEvent = kPreset[m_night < 0 ? 0 : (m_night > 5 ? 5 : m_night)];
    m_print = 0;
    m_progress = 0;
    m_crawl = 0;
    m_distance = 0;
    m_leftPan = 0;
    m_dancer = false;
    m_flashCharge = 50.0f;
    m_foxyDist = 0;
    m_notch = 0;
    m_ventGoing = 0;
    m_night2Checkpoint = false;   // v2.158: the per-night checkpoint
    m_elevatorState = 0;
    m_elevatorT = 0.0f;
    m_elevButtonT = 0.0f;
    m_pan = 0.0f;
    m_panTarget = 0.0f;
    m_cardT = 0.0f;
    // every night ride starts in the elevator (the dump's per-night presets)
    m_screen = SCR_ELEVATOR;
    // v2.78: the ride (25 s + 10 s of doors) is the dump's own loading
    // window — pull the hub behind it.
    PreloadDumpFrame(*this, SCR_HUB);
    // v2.124: the dump's frame 2 loop set: "elevator ride loop" ch1,
    // "fanv4" ch3, "elevator idle v2" ch1, "bongos loop3" ch19.
    Sfx("snd_elevator ride loop", true, 1, 15);
    Sfx("snd_fanv4", true, 3, 15);
    Sfx("snd_elevator idle v2", true, 1, 15);
    Sfx("snd_bongos loop3", true, 19, 15);
}

// ------------------------------------------------------------
// Elevator (frame 2): the ride state machine. 40 s or A -> arrive;
// the doors open (state 4) -> the hub route (the day's room chain kicks
// off in wave 2; wave 1: the night-1 chain and a generic hub day)
// ------------------------------------------------------------

void SLGame::TickElevator(f32 dt, const SLInputs& in) {
    m_elevatorT += dt;
    // arrival after the ride: the dump counts Active 3.alterable[18] up to
    // 1500 FRAMES (frame 2 group 25) and plays "Jingle 1 v2d" past it —
    // 1500 frames at 60 Hz = 25 s (was 10 s). The doors open on a one-shot
    // 10000 ms (group 31, was 2 s). Skipping with A stays (pad affordance).
    //
    // v2.157: the console scheme — the dump clicks "elev button" (the ride
    // ends) and "go forward" (the doors open and the hub is entered); the
    // cursor + A does that, the timers stay as the fallback.
    const bool overButton  = CursorOver(SLHOT_F2_ELEV_BUTTON);
    const bool overForward = CursorOver(SLHOT_F2_GO_FORWARD);
    if (m_elevatorState == 0 && (m_elevatorT >= 25.0f || in.aPressed || overButton)) {
        m_elevatorState = 1;
        // v2.124: the dump's frame 2: "buzzer" ch4, "clankv2" ch6
        Sfx("snd_buzzer", false, 4, 100);
    }
    if (m_elevatorState == 1) {
        m_elevButtonT += dt;
        if (m_elevButtonT >= 10.0f || in.aPressed || overForward) {
            m_elevButtonT = 0.0f;
            m_elevatorState = 4;
            SfxStop("snd_elevator ride loop");
            // doors open -> the day plan: night 1 = Baby's Room (the
            // monologue), night 2 = Hub -> Ballora, night 3 = Hub ->
            // Breaker (wave 1 labeled; the spine is per Script Event)
            SfxStop("snd_buzzer");
            SfxStop("snd_elevator ride loop");
            SfxStop("snd_fanv4");
            SfxStop("snd_elevator idle v2");
            SfxStop("snd_bongos loop3");
            // v2.124: the hub's own loops (frame 5): "Dark amb v4" ch1, "elbuzz" ch5
            Sfx("snd_Dark amb v4", true, 1, 15);
            Sfx("snd_elbuzz", true, 5, 15);
            GoTo(3);
        }
    }
}

// ------------------------------------------------------------
// Main Hub (frame 5): the Circus Control — vents with availability flags
// + the shock buttons
// ------------------------------------------------------------

void SLGame::TickHub(f32 dt, const SLInputs& in) {
    // the day plan (wave 1, labeled): per night the hub forwards to that
    // night's room chain. Night 1 -> Baby's Room, night 2 -> Ballora via
    // the left vent, night 3 -> Breaker via the right vent, nights 4-5 ->
    // the P&S / scooping holds.
    //
    // v2.157: the console scheme — the cursor picks the vent (the dump
    // clicks "into vent" / "into left vent" / "into right vent"), the
    // hall lights and the shock buttons are the cursor + A too.  The
    // dump's availability counters ("Baby vent available" and the two
    // others) gate the vents; the port's day plan decides which vent the
    // night needs, the other two answer "denied" like the dump.
    if (in.aPressed) {
        // 1 = the Baby vent, 2 = the left vent, 3 = the right vent
        i32 wanted = 0;
        if (CursorOver(SLHOT_F5_INTO_VENT)) wanted = 1;
        else if (CursorOver(SLHOT_F5_INTO_LEFT_VENT)) wanted = 2;
        else if (CursorOver(SLHOT_F5_INTO_RIGHT_VENT)) wanted = 3;

        // the hall lights (the dump: "left light" / "light right" - a
        // hold-click that toggles the fixture's cell)
        if (CursorOver(SLHOT_F5_LEFT_LIGHT) || CursorOver(SLHOT_F5_LIGHT_RIGHT)) {
            m_dirSide = (m_dirSide + 1) & 1;            // the lit side flips
            Sfx("snd_blip", false, 3, 60);
            m_cardT += dt;
            return;
        }
        // the shock buttons (the dump: a spark burst + the voice script)
        if (CursorOver(SLHOT_F5_LEFT_SHOCK_BUTTON) || CursorOver(SLHOT_F5_SHOCK_RIGHT)) {
            Sfx("snd_Snapmouse_1_clk_2", false, 25, 80);
            m_cardT += dt;
            return;
        }
        if (wanted > 0) {
            // the night picks its vent: 1 -> the Baby vent, 2 -> the left,
            // 3 -> the right (the day plan below)
            i32 live = 0;
            switch (m_night) {
                case 1: live = 1; break;
                case 2: live = 2; break;
                case 3: live = 3; break;
                case 4: live = 2; break;
                default: live = 3; break;
            }
            if (wanted == live) {
                switch (live) {
                    case 1: GoTo(12); break;              // Baby's Room
                    case 2: m_ventGoing = 2; GoTo(5); break;
                    default: m_ventGoing = 3; GoTo(8); break;
                }
                return;
            }
            Sfx("snd_denied", false, 6, 60);            // the denied blip
        }
    }
    // the port's fallback: the hub's own timer takes the night's vent
    // (the dump waits for the click; the port's chain must not stall)
    if (m_cardT > 20.0f) {
        switch (m_night) {
            case 1: GoTo(12); break;                    // Baby's Room
            case 2:
                m_ventGoing = 2;                        // the left vent flags
                GoTo(5);                                // -> the vent hop
                break;
            case 3:
                m_ventGoing = 3;
                GoTo(8);
                break;
            case 4:
                m_ventGoing = 2;
                GoTo(11);                               // -> Breaker (P&S chain)
                break;
            default:
                m_ventGoing = 3;
                GoTo(10);                               // -> Funtime
                break;
        }
    } else if (in.rightPressed) {
        Sfx("snd_denied", false, 6, 60);                // the denied blip
    }
    m_cardT += dt;
}

// ------------------------------------------------------------
// the vent hop (frame 7 "to vent"): 100 ms black -> Elevator
// (or wherever the armed code route lands — the dump's is always elevator)
// ------------------------------------------------------------

void SLGame::TickToVent(f32 dt) {
    m_cardT += dt;
    if (m_cardT >= 0.1f) {
        m_cardT = 0.0f;
        // the vent hop opens the duct for every night that leaves through
        // one (the hub's day plan: night 2 left, night 3 right, night 4
        // left); night 1 never uses a vent
        // v2.157 (audit): night 3 was missing here - the hop sent it back
        // to the Elevator, so the third night could not be played at all.
        if (m_night == 2)      m_screen = SCR_VENT;
        else if (m_night == 3) m_screen = SCR_VENT;
        else if (m_night == 4) m_screen = SCR_VENT;
        else if (m_night >= 5) m_screen = SCR_VENT;
        else                   m_screen = SCR_ELEVATOR;
    }
}

// ------------------------------------------------------------
// Vent crawl (frame 3): hold W (latch 15, Shift = loud), 100 held ticks =
// one notch, 10 notches = the vent traversed -> the vent-going route
// ------------------------------------------------------------

void SLGame::TickVent(f32 dt, const SLInputs& in) {
    // v2.124: the dump's frame 3 loops: "metal_duct_fast" ch2,
    // "metal_duct_slow" ch3, "scary amb 3" ch1.
    if (m_cardT == 0.0f) {
        Sfx("snd_metal_duct_fast", true, 2, 60);
        Sfx("snd_metal_duct_slow", true, 3, 60);
        Sfx("snd_scary amb 3", true, 1, 60);
    }
    if (in.wHeld) {
        m_crawl = 15;                                   // the latch
    } else if (m_crawl > 0) {
        m_crawl -= 1;
    }
    const bool loud = (m_crawl > 0 && in.shiftHeld);
    const bool moving = (m_crawl > 0);
    if (moving) {
        // the duct sounds (the dump: fast ch2 / slow ch3 by loud)
        m_stepSndT += dt;
        if (m_stepSndT >= 0.5f) {
            m_stepSndT = 0.0f;
            Sfx(loud ? "snd_metal_duct_fast" : "snd_metal_duct_slow",
                false, loud ? 2 : 3, loud ? 100 : 50);
        }
        // v2.74: the dump counts the crawl per FRAME (frame 3 groups 2/3)
        // and 100 ticks = one notch (group 10) — at 60 Hz a notch is 1.67 s
        // and the full duct ~17 s. The old 100 ms tick made it 6x slower.
        m_notch += 1;                                   // per-frame crawl ticks
    }
    if (m_notch >= 1000) {                             // 10 notches x 100 ticks
        m_notch = 0;
        if (m_ventGoing > 0) {
            // the armed route (2/3/4 hold/hub/hold)
            m_ventGoing = 0;
            if (m_night == 2)      GoTo(7);             // -> Ballora
            else if (m_night == 3) GoTo(11);            // -> Breaker (the day plan)
            else if (m_night == 4) GoTo(11);            // -> Breaker
            else if (m_night >= 5) GoTo(13);            // -> scooping chain
            else                   GoTo(3);             // -> hub
        } else {
            // v2.74: no armed route — the dump falls back (groups 15/25);
            // the old code left the player trapped in the vent forever.
            GoTo(3);                                   // -> hub
        }
    }
}

// ------------------------------------------------------------
// Ballora Gallery (frame 8) — "the dance" (docs §4): W fills progress,
// distance = how much she heard you (decay when standing), music pans by
// side, death at > 600
// ------------------------------------------------------------

void SLGame::TickBallora(f32 dt, const SLInputs& in) {
    // v2.158: the dump's frame 8 group 80 sets "night 2 checkpoint" := 1
    // on the room's first tick - a night-2 death AFTER the Ballora
    // resumes the night (the Script Event 81), a death BEFORE it ends the
    // night (the game over -> the win night).
    m_night2Checkpoint = true;
    // the arm latch (G2): W held once after 2 s arms the crawl
    if (!m_wHeldOnce) {
        m_wArmT += dt;
        if (m_wArmT >= 2.0f && in.wHeld) { m_wHeldOnce = true; m_crawl = 15; }
    } else if (in.wHeld) {
        m_crawl = 15;
    } else if (m_crawl > 0) {
        m_crawl -= 1;
    }

    // the walk fills progress ~1/tick (Shift 2/tick) (G41)
    if (m_crawl > 0 && in.wHeld) {
        m_quick += in.shiftHeld ? 2 : 1;
        if (m_quick >= 5) { m_quick = 0; m_progress += 1; }
        // the patter sounds by speed (G84/85)
        m_stepSndT += dt;
        if (m_stepSndT >= 0.4f) {
            m_stepSndT = 0.0f;
            Sfx(in.shiftHeld ? "snd_crawl_patter3" : "snd_crawl_patter2",
                false, in.shiftHeld ? 2 : 3, in.shiftHeld ? 100 : 50);
        }
    } else {
        m_contWalkT = 0.0f;
        // standing still: the hearing decays (−1 per 30 ms)
        m_moveT += dt;
        if (m_moveT >= 0.03f) {
            m_moveT = 0.0f;
            if (m_distance > 0) m_distance -= 1;
        }
    }

    // she is created at progress 400 ("the dance" starts)
    if (!m_dancer && m_progress >= 400) {
        m_dancer = true;
        // v2.124: the dump's frame 8 loops: "Idlev3" ch1, "crawl_patter3"
        // ch2, "crawl_patter2" ch3, "BallastHum4" ch4 (the old
        // "Ballora_gallery" sample is not in the dump at all).
        Sfx("snd_Idlev3", true, 1, 100);
        Sfx("snd_crawl_patter3", true, 2, 60);
        Sfx("snd_crawl_patter2", true, 3, 60);
        Sfx("snd_BallastHum4", true, 4, 60);
    }
    if (m_dancer) {
        // the music pans by side (-100..100 ramp, 1 per 20 ms)
        m_panT += dt;
        if (m_panT >= 0.02f) {
            m_panT -= 0.02f;
            if (m_dirSide == 0) { if (m_leftPan > -100) m_leftPan -= 1; }
            else               { if (m_leftPan <  100) m_leftPan += 1; }
            SfxPan(1, m_leftPan);
        }
        // her approach rolls: walking builds it, standing decays it; 5 s of
        // continuous walking puts her into the active approach (moving).
        // v2.74: the dump adds +1 distance per 100 ms of walking (frame 8),
        // the old code added it EVERY FRAME (6x too fast — a death in ~10 s).
        if (in.wHeld) {
            m_contWalkT += dt;
            m_walkTickT += dt;
            if (m_walkTickT >= 0.1f) {
                m_walkTickT -= 0.1f;
                m_distance += 1;
            }
            if (m_contWalkT >= 5.0f) {
                m_moving = true;                        // moving toward 2
                m_distance += 1;
            }
        } else {
            m_contWalkT = 0.0f;
            m_walkTickT = 0.0f;
        }
        // the side changes on her move rolls (own timer — v2.74: it shared
        // m_moveT with the 30 ms decay, so the roll could never fire while
        // standing)
        m_sideT += dt;
        if (m_sideT >= 3.0f) {
            m_sideT = 0.0f;
            m_dirSide = rand() % 2;
        }
        if (m_distance > 600) {                         // the kill
            m_scareT = 0.001f;
            m_scareImg = 1;                             // Ballora scare
            SfxStop("snd_Ballora_gallery");
            Sfx("snd_scream op5-2", false, 4, 100);
        }
    } else if (m_progress >= 300 && m_distance < 200) {
        // the "quickly!" hint — the renderer shows it
    }

    // the exits (G41 the dump edges): 850 fwd -> the gallery reached;
    // 650 back -> Baby's Room
    if (m_progress >= 850) {
        SfxStop("snd_Ballora_gallery");
        GoTo(11);                                       // -> the Breaker end
    }
}

// ------------------------------------------------------------
// Funtime Auditorium (frame 10): Space = flash (ATTRACTS Foxy: +50
// distance, 2 s refill), distance > 500 flashing / > 600 walking = caught;
// the backwards trip ends the night (night 3 -> 4 transition per dump)
// ------------------------------------------------------------

void SLGame::TickFuntime(f32 dt, const SLInputs& in) {
    // v2.124: the dump's frame 10 loops: "scary amb 3" ch1, "Scurry2" ch2,
    // "crawl_patter2" ch3, "crawl_patter3" ch20.
    if (m_cardT == 0.0f) {
        Sfx("snd_scary amb 3", true, 1, 60);
        Sfx("snd_Scurry2", true, 2, 60);
        Sfx("snd_crawl_patter2", true, 3, 60);
        Sfx("snd_crawl_patter3", true, 20, 60);
    }
    // the flash recharge (2 s full, +1 per 40 ms)
    if (m_flashCharge < 50.0f) {
        m_flashCharge += dt / 0.04f;
        if (m_flashCharge > 50.0f) m_flashCharge = 50.0f;
    }
    // the walk (W fills progress, Shift 2/tick)
    //
    // v2.157 (audit): the dump's frame 10 puts the walk's distance cost on
    // the KEY PRESS (groups 58/59: "key W pressed" -> distance += 1, with
    // Shift += 2) and decays the distance by 1 per FRAME when Foxy is not
    // approaching (group 55).  The port added the walk's cost every frame
    // and decayed it only every 30 ms, so the distance ran away and night
    // 3 could not be finished at all.
    if (in.wHeld) {
        m_progress += in.shiftHeld ? 2 : 1;
        if (m_walkEdge) m_foxyDist += in.shiftHeld ? 2 : 1;
    } else if (m_foxyDist > 0) {
        m_foxyDist -= 1;                              // standing decays him
    }
    // Space = the flash beacon
    if (in.flasherPressed && m_flashCharge >= 50.0f) {
        m_flashCharge = 0.0f;
        m_foxyDist += 50;                               // it ATTRACTS him
        Sfx("snd_flash", false, 4, 100);
    }
    // Foxy's approach rolls (Random(2) every 3 s); approaching => built
    m_foxyRollT += dt;
    if (m_foxyRollT >= 3.0f) {
        m_foxyRollT = 0.0f;
        m_foxyApproach = (rand() % 2) == 0;
    }
    if (m_foxyApproach) m_foxyDist += 1;
    if (m_foxyDist > 600) m_foxyDist = 600;
    // the silhouettes reposition every 2 s
    m_foxyPosT += dt;
    if (m_foxyPosT >= 2.0f) {
        m_foxyPosT = 0.0f;
        m_foxyPos = rand() % 3;
    }
    // the got-you (dump): distance > 500 while flashing / > 600 walking
    if ((m_flashCharge < 50.0f && m_foxyDist > 500) || m_foxyDist > 600) {
        m_scareT = 0.001f;
        m_scareImg = 2;                                 // the Foxy scare
        Sfx("snd_scream op5-2", false, 5, 100);
    }
    // the exits: 2000 fwd reaches the end; the backwards run (B) ends the
    // night run — night 4: the backward trip IS the night-4 transition and
    // its scooping chain; nights 1-3 park at the gallery
    if (m_progress >= 2000) {
        SfxStop("snd_Gradual Liquidation");
        if (m_night >= 4) {
            m_screen = SCR_SCOOPING;                   // the dump: night 5 -> 13
            m_cardT = 0.0f;
        } else {
            GoTo(12);                                  // -> Baby's Room
        }
    }
    if (in.bPressed) {
        m_backwards = true;
        if (m_night >= 4) {
            // the always-fatal backward trip -> the scooping chain
            SfxStop("snd_Gradual Liquidation");
            m_screen = SCR_SCOOPING;
            m_cardT = 0.0f;
        }
    }
}

// ------------------------------------------------------------
// Breaker Room (frame 9) — wave 1 skeleton: the task hold; walk beats to
// the win chain (labeled); night 4 after this room -> P&S (marked)
// ------------------------------------------------------------

void SLGame::TickBreaker(f32 dt, const SLInputs& in) {
    // v2.66: the breaker task — hold A to fill each of three panels (the
    // dump's 4-s fill gates); Freddie Funtime gets louder the longer it
    // runs (his counter +1 per noise roll) and kills at 7+. S exits at
    // Script Event 85. (Dump: frame 9 "Breaker Room"; kills -> game over.)
    if (m_cardT == 0.0f) {
        // v2.124: the dump's frame 9 loops: "control room power down vrs3"
        // ch1, "movement (2)" ch4, "VIDEOSTATIC" ch10, "tape play" ch26
        Sfx("snd_control room power down vrs3", true, 1, 60);
        Sfx("snd_movement (2)", true, 4, 60);
        Sfx("snd_VIDEOSTATIC", true, 10, 60);
        Sfx("snd_tape play", true, 26, 60);
        Sfx("snd_Bin-Met_28G_HD2-28022", false, 12, 60);
        m_brkPanel = 0; m_brkFill = 0.0f; m_brkFreddy = 0;
        m_brkRollT = 0.0f; m_brkAnimT = 0.0f;
    }
    m_cardT += dt;
    if (m_scareT > 0.0f) return;   // the scare override (the switch ticks it)

    // fill the current panel while A is held (the dump's 4-s fill gates —
    // v2.74: the old rate filled in 8 s, contradicting its own comment)
    if (in.aHeld && m_brkPanel < 3) {
        m_brkFill += dt / 0.04f;
        if (m_brkFill >= 100.0f) {
            m_brkFill = 0.0f;
            m_brkPanel += 1;
            Sfx("snd_Snapmouse_1_clk_2", false, 25, 80);
        }
    } else if (m_brkFill > 0.0f) {
        m_brkFill -= dt * 8.0f;
        if (m_brkFill < 0.0f) m_brkFill = 0.0f;
    }
    // the noise roll: he advances while the task runs
    m_brkRollT += dt;
    if (m_brkRollT >= (m_brkPanel > 0 ? 3.5f : 4.0f)) {
        m_brkRollT = 0.0f;
        if ((rand() % 2) == 0 && m_brkPanel < 3) m_brkFreddy += 1;
    }
    m_brkAnimT += dt;
    if (m_brkFreddy >= 7) {
        m_scareT = 0.001f;
        m_scareImg = 2;
        Sfx("snd_scream op5-8", false, 24, 100);
    }
    // the task done: the day-plan beat and the exit route
    if (m_brkPanel >= 3) {
        SfxStop("snd_control room power down vrs3");
        // the port's day plan (the dump routes the room by go to 8/12; the
        // per-night room order rides the Script Event spine, labeled):
        // night 2 -> Under Desk (frame 13; the dump enters it off-router),
        // nights 3+ -> Baby's Room
        if (m_night == 2) { m_screen = SCR_UNDERDESK; m_cardT = 0.0f; }
        else              GoTo(12);
    }
    if (in.bPressed && m_scriptEvent >= 85) {
        SfxStop("snd_control room power down vrs3");
        GoTo(12);
    }
}

void SLGame::TickBreakerHold(f32 dt) {
    (void)dt;
}

// ------------------------------------------------------------
// Parts and Service (frame 11): the face-button task. The Script Event
// chain (verbatim from the dump): begin at 150 after a 3 s HandUnit line
// (HandUnit_3_10 -> 151); the right cheek -> 152 (HandUnit_3_11 -> 153);
// left cheek -> 154 (HandUnit_3_12 -> 155); right eye -> 156
// (HandUnit_3_13 -> 157); the face opens (anim 12/13) -> 159
// (HandUnit_3_14 -> 160); the chin -> 161 (the module shows, faceopen ->
// 162, HandUnit_3_15 -> 163); the module click -> 164 (HandUnit_3_16
// plays, the 120 s timer arms, the Bonnie puppets spawn at the triggers);
// clicking both puppets' power units -> 166 (HandUnit_3_17 -> 168);
// S exits at 168 -> go to 11 (the dump route). A WRONG button plays
// "Clarification" and does not advance. The timer expiring = the Bonnie
// scare -> game over.
// ------------------------------------------------------------

void SLGame::TickPS(f32 dt, const SLInputs& in) {
    if (m_cardT == 0.0f) {
        // v2.124: the dump's frame 19 loops: "scary amb 4" ch1, "drips" ch2,
        // "guts" ch12, "strange_voice" ch13.
        Sfx("snd_scary amb 4", true, 1, 60);
        Sfx("snd_control room power down vrs3", true, 1, 60);
        Sfx("snd_drips", true, 2, 50);
        Sfx("snd_guts", true, 12, 50);
        Sfx("snd_strange_voice", true, 13, 50);
        m_psTimer = 0.0f;
        m_psPuppets = 0;
        m_psPuppet1 = m_psPuppet2 = false;
        m_psPup1T = m_psPup2T = 0.0f;
        m_psKill = 0;
        // night 3 starts its own chain (dump g12/g14: night 2 := 3)
        if (m_night < 3) m_night = 3;
        if (m_scriptEvent < 150) m_scriptEvent = 150;
    }
    m_cardT += dt;
    if (m_scareT > 0.0f) return;

    // the scripted HandUnit cadence: each beat holds ~1-3 s then advances
    // (the sample names map to the dump's beats; the mp3 voices are silent
    // on the 360 pak — the beats still gate the task, labeled)
    m_stepSndT += dt;
    switch (m_scriptEvent) {
        case 150: if (m_stepSndT >= 3.0f) { m_stepSndT = 0.0f;
                      Sfx("snd_HandUnit_3_10", false, 24, 100); m_scriptEvent = 151; } break;
        case 152: if (m_stepSndT >= 1.0f) { m_stepSndT = 0.0f;
                      Sfx("snd_HandUnit_3_11", false, 24, 100); m_scriptEvent = 153; } break;
        case 154: if (m_stepSndT >= 1.0f) { m_stepSndT = 0.0f;
                      Sfx("snd_HandUnit_3_12", false, 24, 100); m_scriptEvent = 155; } break;
        case 156: if (m_stepSndT >= 1.0f) { m_stepSndT = 0.0f;
                      Sfx("snd_HandUnit_3_13", false, 24, 100); m_scriptEvent = 157; } break;
        case 159: if (m_stepSndT >= 2.0f) { m_stepSndT = 0.0f;
                      Sfx("snd_HandUnit_3_14", false, 24, 100); m_scriptEvent = 160; } break;
        case 162: if (m_stepSndT >= 1.0f) { m_stepSndT = 0.0f;
                      Sfx("snd_HandUnit_3_15", false, 24, 100); m_scriptEvent = 163; } break;
        default: break;
    }

    // the button sequence: the D-pad picks the button, A clicks it. The
    // dump gates each expected button by the Script Event value.
    //
    // v2.157: the console scheme — the cursor picks the button (the dump
    // clicks the face buttons with the mouse), the D-pad stays as the
    // fallback.  The port's pick 0..4 = the five face buttons, 5 = the
    // module, 7/8 = the two puppet units; the rectangles come from the
    // dump's own layout (the frame-11 table for P&S, the frame-19 one for
    // P&S 2).
    {
        i32 hover = -1;
        if (m_screen == SCR_PS2) {
            if (CursorOver(SLHOT_F19_RIGHT_CHEEK_BUTTON)) hover = 0;
            else if (CursorOver(SLHOT_F19_CHIN_BUTTON))        hover = 4;
            else if (CursorOver(SLHOT_F19_MODULE))             hover = 5;
            else if (CursorOver(SLHOT_F19_HIDE_TARGET))        hover = 7;
            else if (CursorOver(SLHOT_F19_HIDE_TARGET_2))      hover = 8;
        } else {
            if (CursorOver(SLHOT_F11_RIGHT_CHEEK_BUTTON)) hover = 0;
            else if (CursorOver(SLHOT_F11_LEFT_CHEEK_BUTTON))  hover = 1;
            else if (CursorOver(SLHOT_F11_RIGHT_EYE_BUTTON))   hover = 2;
            else if (CursorOver(SLHOT_F11_NOSE_BUTTON))        hover = 3;
            else if (CursorOver(SLHOT_F11_CHIN_BUTTON))        hover = 4;
            else if (CursorOver(SLHOT_F11_MODULE))             hover = 5;
        }
        if (hover >= 0) m_psPick = hover;
    }
    if (in.aPressed) {
        // the picked button cycles 0..4 with the D-pad (cheek R/L, eye R,
        // nose, chin) — wrong picks play "Clarification" (dump g17)
        //
        // v2.157 (audit): the dump's frame 19 (P&S 2) has only THREE of
        // the face targets in its layout (the right cheek, the chin and the
        // module) — the groups that would gate the other two clicks are
        // not in the dump.  There the click advances the chain whatever it
        // hits (labeled); the frame-11 room keeps the exact targets.
        i32 expected = -1;
        bool anyButton = false;
        if (m_scriptEvent == 151) expected = 0;   // right cheek
        if (m_scriptEvent == 153) { expected = 1; if (m_screen == SCR_PS2) anyButton = true; }
        if (m_scriptEvent == 155) { expected = 2; if (m_screen == SCR_PS2) anyButton = true; }
        if (m_scriptEvent == 157) { expected = 3; if (m_screen == SCR_PS2) anyButton = true; }
        if (m_scriptEvent == 160) expected = 4;   // the chin
        if (expected >= 0) {
            if (anyButton || m_psPick == expected) {
                Sfx("snd_Snapmouse_1_clk_2", false, 25, 100);
                if (m_scriptEvent == 151) m_scriptEvent = 152;
                else if (m_scriptEvent == 153) m_scriptEvent = 154;
                else if (m_scriptEvent == 155) m_scriptEvent = 156;
                else if (m_scriptEvent == 157) {
                    Sfx("snd_faceopen2", false, 25, 100);
                    m_scriptEvent = 159;              // the face-open beat
                } else if (m_scriptEvent == 160) {
                    Sfx("snd_faceopen", false, 21, 100);
                    m_scriptEvent = 161;
                    // g28: the face opens -> 162 (the HandUnit_3_15 beat)
                    m_scriptEvent = 162;
                }
            } else {
                Sfx("snd_Clarification", false, 24, 100);
            }
        } else if (m_scriptEvent == 163 && m_psPick == 5) {
            // the module (the 6th pick): the chain's pivot (g30/g33)
            Sfx("snd_SwitchPlastic_S08FO_2518", false, 23, 100);
            m_scriptEvent = 164;
            m_psTimer = 120.0f;                        // g63: the 120 s threat
            m_psPuppets = 1;                           // ready to spawn
            Sfx("snd_HandUnit_3_16", false, 24, 100);
        } else if (m_scriptEvent == 164) {
            // clicking a puppet's power unit ends it (g66/g67): the two
            // puppets track the peeks; the pick 7/8 = unit 1/2
            if (m_psPick == 7 && m_psPuppet1) {
                m_psPuppet1 = false;
                Sfx("snd_SwitchPlastic_S08FO_2518", false, 26, 100);
            } else if (m_psPick == 8 && m_psPuppet2) {
                m_psPuppet2 = false;
                Sfx("snd_SwitchPlastic_S08FO_2518", false, 26, 100);
            } else {
                Sfx("snd_Clarification", false, 24, 100);
            }
            if (!m_psPuppet1 && !m_psPuppet2 && m_scriptEvent == 164) {
                m_scriptEvent = 166;
                Sfx("snd_HandUnit_3_17", false, 24, 100);
            }
        }
    }
    // the pick cycles with the D-pad (0..8: the five face buttons, the
    // module, then the two puppet units and a spare)
    if (in.rightPressed) m_psPick = (m_psPick + 1) % 9;
    if (in.leftPressed)  m_psPick = (m_psPick + 8) % 9;

    // the puppet threat: while the 120 s timer runs, they appear at the
    // spawn triggers; the picker must click their units before the timer
    // expires (the dump: 4 ticks per spawn window, hide 100 ticks)
    if (m_scriptEvent >= 164 && m_scriptEvent < 166) {
        m_psTimer -= dt;
        if (m_psTimer <= 0.0f) {
            m_psKill = 1;                              // g58: got you
            m_scareT = 0.001f;
            m_scareImg = 3;                            // the Bonnie scare
            Sfx("snd_scream op5-8", false, 24, 100);
        } else {
            // the puppets come alive in the last stretch
            if (m_psTimer < 60.0f && !m_psPuppet1) { m_psPuppet1 = true; m_psPup1T = 100.0f; }
            if (m_psTimer < 30.0f && !m_psPuppet2) { m_psPuppet2 = true; m_psPup2T = 100.0f; }
        }
    }
    if (m_scriptEvent == 166 && m_stepSndT >= 1.0f) {
        m_scriptEvent = 167;                           // HandUnit_3_17 -> 167
        Sfx("snd_HandUnit_3_17", false, 24, 100);
    }
    if (m_scriptEvent == 167 && m_stepSndT >= 1.0f) {
        m_scriptEvent = 168;                           // the exit unlock
    }
    // S exits (dump g7: key S + Script Event == 168 -> go to 11)
    if (in.bPressed && m_scriptEvent >= 168) {
        SfxStop("snd_control room power down vrs3");
        SfxStop("snd_drips");
        if (m_screen == SCR_PS2) {
            // v2.91: night 5 (frame 19) — the task feeds the death router's
            // Final Encounter route (TRANSITIONS: frame 14 "death" -> frame
            // 27; the router's hop lands here, labeled)
            m_screen = SCR_FINAL;
            m_cardT = 0.0f;
        } else if (m_night >= 4) {
            // the port's night-4/5 plan: the P&S task feeds the Funtime
            // walk (label; the dump rides the Script Event spine)
            m_progress = 0; m_foxyDist = 0;
            m_screen = SCR_FUNTIME;
            m_cardT = 0.0f;
        } else {
            GoTo(12);                                  // -> Baby's Room
        }
    }
}

// ------------------------------------------------------------
// Under Desk (frame 13): the Bidybab eye-match. Peek 1 plays
// "hello_in_there"; the player keeps the pointer on her face spot while
// the sequence runs; losing her (the eye-match breaks) or timing out =
// the jumpscare -> game over. Exits: the dump's fade -> Elevator.
// ------------------------------------------------------------

void SLGame::TickDesk(f32 dt, const SLInputs& in) {
    if (m_cardT == 0.0f) {
        Sfx("snd_hello_in_there", false, 3, 100);
        m_deskHold = 0.0f;
        m_deskTotal = 0.0f;
        m_deskPeek = false;
    }
    m_cardT += dt;
    if (m_scareT > 0.0f) return;

    // the eye-match: the pointer (the D-pad nudges it) tracks her; the
    // hold fills while she is matched (A held = the steady hand)
    m_deskTotal += dt;
    if (in.aHeld) {
        m_deskHold += dt;
        if (!m_deskPeek) {
            m_deskPeek = true;
            Sfx("snd_Bidy01", false, 4, 100);
        }
    } else {
        m_deskHold -= dt * 0.5f;
        // v2.74: the hold stays SIGNED — the old clamp at 0 made the
        // "lost her eyes" scare below unreachable (dead branch).
        m_deskPeek = false;
    }
    // she darts: every 2 s a 1-in-3 slip; falling too far behind = the scare
    m_moveT += dt;
    if (m_moveT >= 2.0f) {
        m_moveT = 0.0f;
        if ((rand() % 3) == 0 && m_deskHold > 1.0f) m_deskHold -= 2.0f;
    }
    if (m_deskHold < -1.5f || (m_deskTotal > 45.0f && m_deskHold < 4.0f)) {
        m_scareT = 0.001f;
        m_scareImg = 4;                                // the Bidybab scare
        Sfx("snd_scream op5-8", false, 24, 100);
    }
    // the sequence ends: 25 s of holding -> the dump's fade -> the night-2
    // chain closes in Baby's Room (the only writer of the night advance);
    // the other nights ride the elevator back to the hub.
    if (m_deskHold >= 25.0f || m_deskTotal >= 60.0f) {
        SfxStop("snd_drips");
        if (m_night == 2) GoTo(12);                       // -> Baby's Room (night end)
        else            GoTo(1);                        // -> Elevator
    }
}

// ------------------------------------------------------------
// Extras (frame 18): the dump's viewer rows (the jumpscare player + the
// unlocked entries). Wave 2 keeps the shell: the rows, the pick, and the
// jumpscare playback; the per-row media is wave 3.
// ------------------------------------------------------------

void SLGame::TickExtras(f32 dt, const SLInputs& in) {
    (void)dt;
    // v2.74: the dump's extras menu has FIVE rows (ANIMATRONICS / MAKING
    // BABY / MAKING FREDDY / MAKING FOXY / BLUEPRINT) and NO exit row — B
    // leaves. The old build had four invented text rows.
    if (in.upPressed)   { m_optionSelected = (m_optionSelected + 4) % 5; Sfx("snd_blip", false, 3, 80); }
    if (in.downPressed) { m_optionSelected = (m_optionSelected + 1) % 5; Sfx("snd_blip", false, 3, 80); }
    if (in.leftPressed || in.rightPressed) {
        m_dirSide = (m_dirSide + 1) & 1;
        Sfx("snd_blip", false, 3, 80);
    }
    if (in.aPressed) {
        // the jumpscare viewer row plays a scare for a beat
        if (m_optionSelected == 1) {
            // v2.74: a PREVIEW — the old code armed the global scare clock,
            // so browsing the extras threw the player into the night.
            m_previewT = 0.001f;
            Sfx("snd_scream op5-8", false, 3, 100);
            return;
        }
    }
    if (in.bPressed) {
        m_screen = SCR_TITLE;
    }
}

// ------------------------------------------------------------
// the night-4/5 end chain: Scooping Room (fade to red) -> red fade out
// (end words := 1) -> bathroom (the mirror) -> credits; the night-5
// Final Encounter routes here too. The dump's frame-21 red fade feeds the
// P&S 2 chain; the port walks the screens with their hold beats.
// ------------------------------------------------------------

void SLGame::TickChain(f32 dt, const SLInputs& in) {
    if (m_cardT == 0.0f) {
        if (m_screen == SCR_SCOOPING) {
            Sfx("snd_ScoopingRoom-02", true, 1, 60);
        }
    }
    m_cardT += dt;
    // v2.74: per-screen holds from the dump — frame 20 (scooping) 3 s,
    // frame 21 (red fade) ~10 s (the 20 ms fade steps), frame 22 (bathroom)
    // 10 s + 1 s, frame 23 (credits) 3 s. The old flat 8 s applied to all.
    f32 hold = 8.0f;
    if (m_screen == SCR_SCOOPING)  hold = 3.0f;
    else if (m_screen == SCR_REDFADE)  hold = 10.0f;
    else if (m_screen == SCR_BATHROOM) hold = 11.0f;
    else if (m_screen == SCR_CREDITS)  hold = 3.0f;
    if (in.bPressed || m_cardT >= hold) {
        m_cardT = 0.0f;
        SfxStop("snd_ScoopingRoom-02");
        switch (m_screen) {
            case SCR_SCOOPING: m_screen = SCR_REDFADE; break;   // frame 21
            case SCR_REDFADE:  m_endsceneno = 1;                // "end words = 1"
                               m_saveDirty = true;
                               m_screen = SCR_BATHROOM; break;  // frame 22
            case SCR_BATHROOM: m_screen = SCR_CREDITS; break;   // frame 23
            default:
                // the credits end: the night-5 loop parks at the title
                m_screen = SCR_TITLE;
                m_started = false;
                break;
        }
    }
}

// ------------------------------------------------------------
// Baby's Room (frame 6): the night ends here — the dump exits the night on
// the fade-out -> win night (fade > 255). Playing the room = the night.
// ------------------------------------------------------------

void SLGame::TickBaby(f32 dt, const SLInputs& in) {
    // the night-1 speech (the first-launch monologue cutscene rides
    // separately); wave 1: stand a beat then the fade -> win night
    //
    // v2.157: the console scheme — the dump clicks "go back" / "go under
    // desk" and the room's light + shock buttons; the cursor + A does
    // that.  The timer stays as the fallback.
    if (m_cardT == 0.0f) {
        // v2.124: the dump's frame 6 (Baby's Room): the always group 42
        // loops "elbuzz" on channel 5, and group 3 (the "dark" counter is
        // 1 at the start) loops the room's own "control module - normal"
        // on channel 1.
        Sfx("snd_elbuzz", true, 5, 15);
        Sfx("snd_control module - normal", true, 1, 15);
    }
    // the room's own buttons (the light + the shock) answer a cursor click
    if (in.aPressed) {
        if (CursorOver(SLHOT_F6_LIGHT_BUTTON)) {
            m_dirSide = (m_dirSide + 1) & 1;
            Sfx("snd_blip", false, 3, 60);
        } else if (CursorOver(SLHOT_F6_SHOCK_BUTTON)) {
            Sfx("snd_Snapmouse_1_clk_2", false, 25, 80);
        }
    }
    m_cardT += dt;
    if (m_cardT >= 8.0f || in.bPressed ||
        (in.aPressed && (CursorOver(SLHOT_F6_GO_BACK) ||
                         CursorOver(SLHOT_F6_GO_UNDER_DESK)))) {
        m_cardT = 0.0f;
        SfxStop("snd_Dark amb v4");
        SfxStop("snd_elbuzz");
        SfxStop("snd_control module - normal");
        m_screen = SCR_WINNIGHT;
        m_winT = 0.0f;
        Sfx("snd_Jingle_4b", false, 7, 100);            // the win jingle (ch7)
        Sfx("snd_pop3", false, 2, 100);                  // the dump's frame 12
        Sfx("snd_pop4", false, 6, 100);
    }
}

// ------------------------------------------------------------
// win night (frame 12): Jingle_4b + the INI write (current = night+1) ->
// tv show -> Girl Voice
// ------------------------------------------------------------

void SLGame::TickWinNight(f32 dt) {
    m_winT += dt;
    // v2.73: the dump holds the win screen 10 s — frame_12 group 20 sets the
    // stage flag on a one-shot 10000 ms, group 22 jumps once it and the
    // checkmark countdown are met (was 4 s).
    if (m_winT >= 10.0f) {
        m_winT = 0.0f;
        m_current = m_night + 1;
        // v2.74: the dump's night counter reaches 6 (the "final" night: red
        // fade -> P&S 2 -> credits). The old clamp to 5 made the whole
        // night-5 ending unreachable.
        if (m_current > 6) m_current = 6;
        m_night = m_current;
        m_saveDirty = true;
        // v2.91: the extras unlock — night 5 beaten (the title's extras row
        // is gated on IsBeat1(); nothing ever set the flag before).
        if (m_night >= 5) m_beat1 = true;
        SfxStop("snd_Jingle_4b");
        // the checkmark beat, then the tv show
        m_screen = SCR_TVSHOW;
        m_tvT = 0.0f;
        Sfx("snd_Dramatic soap operaB", true, 2, 15);
    }
}

void SLGame::TickTvShow(f32 dt) {
    m_tvT += dt;
    // v2.74: the `|| true` made the interlude skip on its first frame —
    // the TV show never played. The dump's frame 24 runs the episode beats
    // (3000/5000/1000 ms); 8 s is our hold (labeled).
    if (m_tvT >= 8.0f) {
        m_tvT = 0.0f;
        SfxStop("snd_Dramatic soap operaB");
        m_screen = SCR_GIRLVOICE;
        m_girlT = 0.0f;
        // the girl says a line per night (line_1..6); the sample name
        switch (m_night) {
            case 1: Sfx("snd_line_3", false, 4, 100); break;
            default: Sfx("snd_line_4", false, 4, 100); break;
        }
    }
}

void SLGame::TickGirlVoice(f32 dt) {
    m_girlT += dt;
    // v2.91: the dump's frame 25 — six "line_N" voices 900 ms apart, then
    // the route (TRANSITIONS: line_4 -> frame 17 "intro" [night 4],
    // line_6 -> frame 19 "Parts and Service 2" [night 5+]; other
    // interludes end at the title/boot).
    if (m_girlT >= 0.9f) {
        m_girlT = 0.0f;
        ++m_girlLine;
        static const char* kLines[6] = { "line_1", "line_2", "line_3",
                                         "line_4", "line_5", "line_6" };
        if (m_girlLine >= 1 && m_girlLine <= 6)
            Sfx(kLines[m_girlLine - 1], false, 3, 100);
        if (m_girlLine >= 6) {
            m_girlLine = 0;
            if (m_night >= 5) {
                m_screen = SCR_PS2;                     // frame 25 -> 19
                m_cardT = 0.0f;
            } else if (m_night == 4) {
                m_screen = SCR_INTRO4;                  // frame 25 -> 17
                m_cardT = 0.0f;
            } else {
                m_screen = SCR_TITLE;
            }
        }
    }
}

// ------------------------------------------------------------
// death (frame 14) — the game's "planned death" respawn router
// ------------------------------------------------------------

void SLGame::TickDeath(f32 dt, const SLInputs& in) {
    // v2.158: the dump's frame 14 ("death") is the 8-bit Baby Game's death
    // (frame 26 -> frame 14, and its router: the "planned death" -> the
    // Girl Voice, the "random" == 1 -> the Final Encounter).  A room
    // death goes STRAIGHT to the game over (frame 15) and resumes from
    // there - the port used this screen for the room deaths (it showed
    // the 8-bit glitch art between the game over and the resume).
    (void)in;
    m_cardT += dt;
}

void SLGame::ResumeFromDeath() {
    // v2.158: the resume table is the dump's frame 15 ("game over")
    // groups 19-23, read literally:
    //   night 2 + no checkpoint -> frame 12 (the WIN NIGHT - the night
    //     ends even though you died)
    //   night 2 + the checkpoint -> the Script Event 81 -> the load
    //   night 3 -> 111, night 4 -> 57 + the intro card, night 5 -> 512
    // The checkpoint ("night 2 checkpoint") is set when the Ballora
    // Gallery is entered (frame 8 group 80).
    if (m_night == 2 && !m_night2Checkpoint) {
        // the dump's frame 15 group 19: a night-2 death before the
        // Ballora Gallery jumps to the win night (the night's end)
        m_screen = SCR_WINNIGHT;
        m_winT = 0.0f;
        Sfx("snd_Jingle_4b", false, 7, 100);            // the win jingle (ch7)
        Sfx("snd_pop3", false, 2, 100);                  // the dump's frame 12
        Sfx("snd_pop4", false, 6, 100);
        return;
    }
    // the dump's frame 15: the runtime night picks the preset
    // (2 -> 81, 3 -> 111, 4 -> 57, 5 -> 512)
    static const i32 kResume[6] = { 0, 0, 81, 111, 57, 512 };
    const i32 resume = kResume[(m_night < 1) ? 1 : (m_night > 5 ? 5 : m_night)];
    NightStart();
    // v2.74: the resume preset must be applied AFTER NightStart() —
    // NightStart overwrites m_scriptEvent with the night's normal start.
    m_scriptEvent = resume;
    if (m_night == 4) {
        // the dump's frame 15 group 22: the night-4 death resumes at
        // the intro card (frame 17) - not at the elevator; the "4
        // continue" counter makes the Night-4 frame resume at stage 11
        m_intro4Continue = true;
        m_screen = SCR_INTRO4;
        m_cardT = 0.0f;
        SfxStop("snd_elevator ride loop");
        SfxStop("snd_fanv4");
        SfxStop("snd_elevator idle v2");
    }
}

void SLGame::TickGameOver(f32 dt, const SLInputs& in) {
    // frame 15 "game over": the black screen; the click / Enter / Escape
    // (the dump's groups 14/15/17) or the 20 s timer (group 16) starts the
    // fade, and the resume routes fire when the fade is done (the groups
    // 19-23).  v2.158: the port used to show the 8-bit death art (the
    // dump's frame 14) between here and the resume - the original goes
    // straight from the game over to the resume.
    m_cardT += dt;
    if (in.aPressed || in.bPressed || m_cardT >= 20.0f) {
        m_cardT = 0.0f;
        ResumeFromDeath();
    }
}

// ------------------------------------------------------------
// the fnaf_sl save bridge ("sl" INI keys: current/intro/beat1/beat3/
// keycard/endsceneno/104 — the Warning-frame Delete wipes via WipeSave)
// ------------------------------------------------------------

void SLGame::ApplyProgressSL(const Progress::GameProgressSL& p) {
    // v2.158: the dump's frame 1 groups 61/62 clamp the loaded night to
    // 1..5 and REWRITE the INI with the clamped value (the runtime
    // counter may still reach 6 during the finale — the clamp is on the
    // saved night only).  The old build kept 6 in the save.
    const i32 clamped = p.current < 1 ? 1 : (p.current > 5 ? 5 : p.current);
    if (clamped != p.current) m_saveDirty = true;
    m_current = clamped;
    m_intro = p.intro;
    m_beat1 = p.beat1;
    m_beat3 = p.beat3;
    m_keycard = p.keycard;
    m_endsceneno = p.endsceneno;
    m_star104 = p.star104;
}

void SLGame::FillProgressSL(Progress::GameProgressSL& p) const {
    p.current = m_current;
    p.intro = m_intro;
    p.beat1 = m_beat1;
    p.beat3 = m_beat3;
    p.keycard = m_keycard;
    p.endsceneno = m_endsceneno;
    p.star104 = m_star104;
}

void SLGame::WipeSave() {
    m_current = 1;
    m_intro = false;
    m_beat1 = false;
    m_beat3 = false;
    m_keycard = false;
    m_endsceneno = 0;
    m_star104 = false;
    m_saveDirty = true;
}

// ============================================================
// v2.91 finale wave — the dump's frames 17/27/29-35.
// ============================================================

// ------------------------------------------------------------
// INTRO4 (frame 17 "intro"): the night-4 card -> P&S (17 -> 11).
// ------------------------------------------------------------
// ------------------------------------------------------------
// the prologue (the dump's frame 16 "Night 4"): the stage counter,
// the voice of every stage and the rule that advances it.  The table
// comes from the dump (include/SLCut.h, tools/offline/gen_slcut.py).
// ------------------------------------------------------------

// the stage's entry (the dump's groups): the voice + the advance rule
static const SLCutStage* CutStageOf(i32 stage) {
    for (int i = 0; i < SLCutStageCount; ++i) {
        if (SLCutStages[i].stage == stage) return &SLCutStages[i];
    }
    return 0;
}

// the dump spends its last three stages in the winding minigame (the
// climbers, 10 s + 30 s + 150 s of timers); the port has no winding, so
// those stages wait for an input instead (labeled).
static bool CutStageIsMinigame(i32 stage) {
    return stage >= 13 && stage <= 15;
}

void SLGame::TickCutN4(f32 dt, const SLInputs& in) {
    if (m_cardT == 0.0f) {
        // the dump's frame 16 group 97: the "4 continue" counter (set by
        // the game over on the night 4) resumes the sequence at stage 11
        m_cutStage = m_intro4Continue ? SLCutResumeStage : 0;
        m_intro4Continue = false;
        m_cutT = 0.0f;
        m_cutVoice[0] = 0;
        const SLCutStage* st = CutStageOf(m_cutStage);
        if (st && st->voice[0]) {
            Snprintf(m_cutVoice, sizeof(m_cutVoice), "%s", st->voice);
            Sfx(m_cutVoice, false, 3, 100);
        }
    }
    m_cardT += dt;
    m_cutT += dt;

    const SLCutStage* st = CutStageOf(m_cutStage);
    bool advance = false;
    if (st) {
        if (CutStageIsMinigame(m_cutStage)) {
            // the winding minigame: an input instead of the dump's timers
            advance = in.aPressed || in.bPressed;
        } else if (st->kind == SLCUT_TIMER) {
            advance = (m_cutT * 1000.0f) >= (f32)st->timerMs;
        } else if (st->kind == SLCUT_VOICE) {
            // the dump's System -6 ("the sound finished")
            if (m_cutT >= 0.2f &&
                (!audio.playing || !m_cutVoice[0] || !audio.playing(m_cutVoice)))
                advance = true;
        } else if (st->kind == SLCUT_INPUT) {
            advance = in.aPressed || in.bPressed;
        }
    } else {
        // no rule (the scoop stage): the dump waits for the scoop
        // animation to end; the port's art has no animation clock, so an
        // input continues (labeled)
        advance = in.aPressed || in.bPressed;
    }
    if (advance) {
        ++m_cutStage;
        m_cutT = 0.0f;
        m_cutVoice[0] = 0;
        const SLCutStage* ns = CutStageOf(m_cutStage);
        if (ns && ns->voice[0]) {
            Snprintf(m_cutVoice, sizeof(m_cutVoice), "%s", ns->voice);
            Sfx(m_cutVoice, false, 3, 100);
        }
    }
    // the end (the dump's stage 16): the fade out -> Baby's Room
    if (m_cutStage >= 16) {
        m_cardT = 0.0f;
        m_screen = SCR_BABY;
    }
}

void SLGame::TickIntro4(f32 dt, const SLInputs& in) {
    // v2.158: the dump's frame 17 writes the INI "intro" := 1 (the
    // first-launch monologue was seen) - the port wrote it only on a
    // night-4 death, so a normal night-4 run replayed the monologue on
    // the next boot.
    //
    // v2.161: the frame's own look (the dump's frame 17 "intro"):
    //  * group 1 (frame start): the "intro" sample on channel 4, the
    //    elevator's idle loop on channel 2, "black 2".alterable := 255
    //    (the black cover over the card) and "Active".alterable := 255
    //    (the 1252 art layer);
    //  * group 2: after 3000 ms (and while the "intro" sample plays)
    //    the cover clears ("black 2".alterable := 0) and the theme
    //    ("Gradual Liquidation") starts;
    //  * group 5: "black".alterable ramps +1 every 200 ms (the slow
    //    fade-in over the card);
    //  * group 3 (every frame): the scroll position follows the "follow"
    //    marker and the three overlays take their alpha from their
    //    alterables;
    //  * group 7: 4000 ms after the frame started (and the cover clear)
    //    -> frame 11 (Parts and Service).
    if (m_cardT == 0.0f) {
        m_intro = true;
        m_saveDirty = true;
        Sfx("snd_intro", false, 4, 100);
        Sfx("snd_elevator idle loopv4", true, 2, 15);
        m_inkBlack = 0;       // "black".alterable (group 1: still 0)
        m_inkBlack2 = 255;    // "black 2".alterable := 255 (the cover)
        m_inkIntro = 255;     // "Active".alterable := 255 (the art layer)
    }
    m_cardT += dt;
    // the camera: the dump's group 3 sets the scroll position to the
    // "follow" marker (591,2511) - the viewport's top-left is the
    // marker minus half the viewport.  The frame is exactly the
    // viewport's wide, so the x is clamped to 0.
    m_camX = 0.0f;
    m_camY = 2151.0f;
    // group 5: the black overlay ramps +1 every 200 ms
    i32 ramp = (i32)(m_cardT * 5.0f);
    if (ramp > 255) ramp = 255;
    m_inkBlack = ramp;
    // group 2: at 3 s the cover clears and the theme starts
    if (m_cardT >= 3.0f && m_inkBlack2 != 0) {
        m_inkBlack2 = 0;
        SfxStop("snd_intro");
        Sfx("snd_Gradual Liquidation", true, 1, 100);
    }
    // group 7: 4 s -> frame 11 (Parts and Service)
    if (m_cardT >= 4.0f || in.aPressed) {
        m_screen = SCR_PS;                     // TRANSITIONS: 17 -> 11
        m_cardT = 0.0f;
    }
}

// ------------------------------------------------------------
// Final Encounter (frame 27): Ennard's night. The dump runs the hour
// counter (60 s/hour, win at 6 with "B_final_16" + the beat3 INI write)
// and routes to the game over on the catch. The approach: Ennard rolls
// toward the vent every 20-40 s, a static cue warns, holding B hides
// (3 s) — missing the window is the death. Hour 6 -> Baby's Room
// (TRANSITIONS: 27 -> 6) with the custom-night unlock.
// ------------------------------------------------------------
void SLGame::TickFinal(f32 dt, const SLInputs& in) {
    if (m_cardT == 0.0f) {
        m_finalT = 0.0f;
        m_finalHour = 12;
        m_finalRollT = 20.0f;
        m_finalCue = false;
        m_finalHideT = 0.0f;
        Sfx("snd_control room power down vrs3", true, 1, 60);
    }
    m_cardT += dt;
    if (m_scareT > 0.0f) return;

    m_finalT += dt;
    // the hour hand (frame 27/31 model: 60 s per hour, 12 -> 1..6)
    if (m_finalT >= 60.0f) {
        m_finalT -= 60.0f;
        m_finalHour = (m_finalHour == 12) ? 1 : m_finalHour + 1;
        if (m_finalHour >= 6) {
            // the dump: hour 6 -> B_final_16 + Ini beat3 = 1 -> Baby's Room
            SfxStop("snd_control room power down vrs3");
            Sfx("B_final_16", false, 3, 100);
            m_beat3 = true;
            m_saveDirty = true;
            GoTo(6);                            // -> Baby's Room (win night)
            return;
        }
    }

    // the approach rolls
    if (!m_finalCue) {
        m_finalRollT -= dt;
        if (m_finalRollT <= 0.0f) {
            m_finalCue = true;
            m_finalHideT = 0.0f;
            Sfx("snd_statichum4", false, 3, 100);       // the warning cue
            m_finalRollT = 20.0f + (f32)(rand() % 21);
        }
    } else {
        m_finalHideT += dt;
        if (in.aHeld) {
            // hiding (A hold — the port's steady-hand convention): the cue
            // must be answered within 5 s, hold 3 s total
            if (m_finalHideT >= 3.0f) {
                m_finalCue = false;
                SfxStop("snd_statichum4");
            }
        } else if (m_finalHideT > 5.0f) {
            // caught in the open — the frame-27 game-over route
            m_scareT = 0.001f;
            m_scareImg = 5;
            Sfx("snd_scream op5-8", false, 24, 100);
        }
    }
}

// ------------------------------------------------------------
// Custom menu (frame 29): ten AI levels 0..20 (Ballora, F Freddy, F Foxy,
// Bidybab, Minireena, Minireena 2, Yenndo, Lolbit, Electrobab, Bonnet —
// the dump's Diff counters), A starts, B leaves.
// ------------------------------------------------------------
void SLGame::TickCustMenu(f32 dt, const SLInputs& in) {
    (void)dt;
    static const char* kRows[10] = {
        "Ballora", "Funtime Freddy", "Funtime Foxy", "Bidybab", "Minireena",
        "Minireena 2", "Yenndo", "Lolbit", "Electrobab", "Bonnet"
    };
    (void)kRows;   // the renderer draws the rows from the same order
    // v2.157: the console scheme — the cursor picks the character (the
    // dump's "icon 01".."icon 10") and the Diff arrows change the level;
    // the D-pad stays as the fallback.
    static const i32 kIcons[10] = {
        SLHOT_F29_ICON_01, SLHOT_F29_ICON_2,  SLHOT_F29_ICON_3,
        SLHOT_F29_ICON_4,  SLHOT_F29_ICON_5,  SLHOT_F29_ICON_6,
        SLHOT_F29_ICON_7,  SLHOT_F29_ICON_8,  SLHOT_F29_ICON_9,
        SLHOT_F29_ICON_10
    };
    for (int i = 0; i < 10; ++i) {
        if (CursorOver(kIcons[i])) { m_custRow = i; break; }
    }
    if (in.upPressed)   { m_custRow = (m_custRow + 9) % 10; Sfx("snd_blip", false, 3, 80); }
    if (in.downPressed) { m_custRow = (m_custRow + 1) % 10; Sfx("snd_blip", false, 3, 80); }
    if (in.leftPressed)  { if (m_custDiff[m_custRow] > 0)  --m_custDiff[m_custRow]; Sfx("snd_blip", false, 3, 80); }
    if (in.rightPressed) { if (m_custDiff[m_custRow] < 20) ++m_custDiff[m_custRow]; Sfx("snd_blip", false, 3, 80); }
    if (in.bPressed) { m_screen = SCR_TITLE; return; }
    if (in.aPressed) {
        // the Diff arrows change the level (the dump's "Diff Left" /
        // "Diff Right"), the Mode arrows the 20/10/5 mode (the port has
        // one mode - labeled); anything else starts the night.
        if (CursorOver(SLHOT_F29_DIFF_LEFT)) {
            if (m_custDiff[m_custRow] > 0) --m_custDiff[m_custRow];
            Sfx("snd_blip", false, 3, 80);
            return;
        }
        if (CursorOver(SLHOT_F29_DIFF_RIGHT)) {
            if (m_custDiff[m_custRow] < 20) ++m_custDiff[m_custRow];
            Sfx("snd_blip", false, 3, 80);
            return;
        }
        if (CursorOver(SLHOT_F29_MODE_LEFT) || CursorOver(SLHOT_F29_MODE_RIGHT)) {
            Sfx("snd_blip", false, 3, 80);       // the mode switch (one mode)
            return;
        }
        m_screen = SCR_CUSTWAIT;               // TRANSITIONS: 29 -> 30 -> 31
        m_cardT = 0.0f;
    }
}

void SLGame::TickCustWait(f32 dt) {
    m_cardT += dt;
    // frame 30 "custom please wait": the 2 s loader (t2: R 2000)
    if (m_cardT >= 2.0f) {
        m_cardT = 0.0f;
        m_screen = SCR_CUSTLEVEL;
        m_custHour = 12;
        m_custHourT = 0.0f;
        for (int i = 0; i < 3; ++i) { m_custRollT[i] = 0.0f; m_custLane[i] = false; }
    }
}

// ------------------------------------------------------------
// Custom level (frame 31): the office. Hour hand 60 s, win at 6. The
// three defended lanes (the dump's ten reduced to the port's three-lane
// input model — labeled): Ballora = left door (LB), Funtime Foxy =
// right door (RB), Lolbit = the vent (Y). Each lane rolls toward the
// kill on its Diff-scaled interval; a closed door repels.
// ------------------------------------------------------------
void SLGame::TickCustLevel(f32 dt, const SLInputs& in) {
    if (m_scareT > 0.0f) return;

    m_custHourT += dt;
    if (m_custHourT >= 60.0f) {
        m_custHourT -= 60.0f;
        m_custHour = (m_custHour == 12) ? 1 : m_custHour + 1;
        if (m_custHour >= 6) {
            m_screen = SCR_CUSTWIN;            // TRANSITIONS: 31 -> 33
            m_cardT = 0.0f;
            return;
        }
    }

    // lanes: 0 Ballora (left door), 1 Funtime Foxy (right door), 2 Lolbit
    // (the vent). The doors are toggles (the FNAF1 door convention): LB/RB/Y
    // press flips the lane's barrier.
    //
    // v2.157: the official console scheme for the custom night — the LEFT
    // stick left + A closes the left door, the stick right + A the right
    // door and the D-pad up the center vent; the port's LB/RB/Y keep
    // working as the aliases.
    const bool lsLeft  = (in.moveX < -0.5f);
    const bool lsRight = (in.moveX >  0.5f);
    if (in.aPressed && lsLeft)        { m_custDoor[0] = !m_custDoor[0]; Sfx("snd_blip", false, 3, 80); }
    else if (in.aPressed && lsRight)  { m_custDoor[1] = !m_custDoor[1]; Sfx("snd_blip", false, 3, 80); }
    else if (in.upPressed)            { m_custDoor[2] = !m_custDoor[2]; Sfx("snd_blip", false, 3, 80); }
    else if (in.lbPressed) { m_custDoor[0] = !m_custDoor[0]; Sfx("snd_blip", false, 3, 80); }
    else if (in.rbPressed) { m_custDoor[1] = !m_custDoor[1]; Sfx("snd_blip", false, 3, 80); }
    else if (in.yPressed)  { m_custDoor[2] = !m_custDoor[2]; Sfx("snd_blip", false, 3, 80); }
    for (int i = 0; i < 3; ++i) {
        const i32 diff = m_custDiff[i == 0 ? 0 : (i == 1 ? 2 : 7)];
        if (diff <= 0) continue;
        if (m_custLane[i]) {
            // at the door: it strikes within 1.5 s unless the door closes
            m_custRollT[i] -= dt;
            if (m_custDoor[i]) {
                m_custLane[i] = false;
                Sfx("snd_blip", false, 3, 60);      // the repel beat
                m_custRollT[i] = 0.0f;
            } else if (m_custRollT[i] <= 0.0f) {
                m_scareT = 0.001f;
                m_scareImg = 3 + i;
                Sfx("snd_scream op5-8", false, 24, 100);
            }
        } else {
            m_custRollT[i] -= dt;
            if (m_custRollT[i] <= 0.0f) {
                m_custLane[i] = true;
                m_custRollT[i] = 1.5f;
                Sfx(i == 0 ? "snd_Ballora_gallery" : "snd_blip", false, 3, 100);
            }
        }
        // re-arm the roll while idle (Diff 1..20 -> 9..0.9 s)
        if (!m_custLane[i] && m_custRollT[i] <= 0.0f) {
            const f32 interval = 9.0f - (f32)diff * 0.4f;
            m_custRollT[i] = (interval < 0.9f) ? 0.9f : interval;
        }
    }
    // the death routes through the shared scare flow -> SCR_CUSTDEATH
    // (the scare router checks the screen); 31 -> 32 per TRANSITIONS
}

void SLGame::TickCustDeath(f32 dt) {
    m_cardT += dt;
    // frame 32 "custom death": the hold -> back to the menu (32 -> 29)
    if (m_cardT >= 2.0f) { m_screen = SCR_CUSTMENU; m_cardT = 0.0f; }
}

void SLGame::TickCustWin(f32 dt) {
    m_cardT += dt;
    // frame 33: the first win plays the 8-bit cutscene (33 -> 34), the
    // rest return to the menu (33 -> 29); the third win routes the final
    // cutscene (33 -> 35, the star-2/104 path, simplified)
    if (m_cardT >= 2.0f) {
        m_cardT = 0.0f;
        ++m_custWins;
        m_saveDirty = true;
        if (!m_cust8bit) {
            m_cust8bit = true;
            m_screen = SCR_CUST8BIT;
        } else if (m_custWins >= 3) {
            m_star104 = true;
            m_screen = SCR_FINALCS;
        } else {
            m_screen = SCR_CUSTMENU;
        }
    }
}

void SLGame::TickCust8bit(f32 dt, const SLInputs& in) {
    m_cardT += dt;
    // frame 34 "custom 8-bit cutscene" -> the menu (34 -> 29)
    if (m_cardT >= 6.0f || in.aPressed) { m_screen = SCR_CUSTMENU; m_cardT = 0.0f; }
}

void SLGame::TickFinalCS(f32 dt, const SLInputs& in) {
    // v2.161: the dump's frame 35 "Final Cutscene" — the long pan:
    //  * group 2 (every frame): the scroll position follows the "focus"
    //    marker (694,634) -> the viewport's top-left = the marker minus
    //    half the viewport;
    //  * group 12: after 15 s the "Demolition inevitable_5" line plays
    //    and "focus".alterable := 1 — the pan starts;
    //  * group 1: the focus creeps +1 x every 40 ms, "Active 3" with it;
    //    group 3: the focus creeps -1 y every 130 ms;
    //  * group 7: "Active 4" and "Active 8" creep +1 x every 30 ms (the
    //    parallax);
    //  * group 4: the black "Active" ramps +1 every 100 ms once the pan
    //    runs (the fade to black);
    //  * group 8/9: when the focus passes 1770 the "Active 6" art
    //    switches and the "fade out" shows; group 10: 4 s later ->
    //    frame 29 (Custom menu).
    if (m_cardT == 0.0f) {
        // group 11/14: the music + "Michael_Afton_3"
        Sfx("snd_Michael_Afton_3", false, 2, 100);
        m_inkFinal = 0;
        m_panOn = false;
        m_parallaxA = 0.0f;
        m_parallaxB = 0.0f;
    }
    m_cardT += dt;
    f32 fx = 694.0f, fy = 634.0f;
    if (m_cardT >= 15.0f) {
        if (!m_panOn) {
            m_panOn = true;
            Sfx("snd_Demolition inevitable_5", false, 2, 100);
        }
        const f32 pan = m_cardT - 15.0f;
        fx += pan * 25.0f;               // +1 x per 40 ms
        fy -= pan * (1000.0f / 130.0f);  // -1 y per 130 ms
        m_parallaxA = pan * 25.0f;             // "Active 3"
        m_parallaxB = pan * (1000.0f / 30.0f); // "Active 4" / "Active 8"
    }
    m_camX = fx - 640.0f;
    m_camY = fy - 360.0f;
    // the frame is 2280x1220 - the scroll stays inside it
    if (m_camX < 0.0f) m_camX = 0.0f;
    if (m_camY < 0.0f) m_camY = 0.0f;
    if (m_camX > 1000.0f) m_camX = 1000.0f;
    if (m_camY > 500.0f) m_camY = 500.0f;
    // group 4: the black overlay ramps +1 every 100 ms (the fade out)
    if (m_panOn) {
        i32 ink = (i32)((m_cardT - 15.0f) * 10.0f);
        if (ink > 255) ink = 255;
        m_inkFinal = ink;
    }
    // group 8/9/10: the focus passes 1770 (at 694 + 25 px/s that is
    // 58 s after the pan started) -> 4 s later the custom menu
    if ((fx > 1770.0f && m_cardT >= 62.0f) || in.aPressed) {
        m_screen = SCR_CUSTMENU;         // TRANSITIONS: 35 -> 29
        m_cardT = 0.0f;
    }
}

// ------------------------------------------------------------
// v2.161: the 8-bit Baby Game (frame 26) — the minigame the Ballora
// Gallery offers (TRANSITIONS: 8 -> 26).
//
// The dump's own look:
//  * group 2 (every frame): the scroll position follows the "screen
//    follow" marker (640,360) — it sits at the viewport's centre, so
//    the viewport's top-left is (0,0) and the board's left end shows;
//  * group 74/75: the "fade" overlay's alterable counts up every frame
//    and the overlay is destroyed at 51 — the CTF runtime runs 50
//    frames a second, so the flash lasts 1.02 s;
//  * the "Active 2" CRT border is drawn with the object's own alpha
//    (105/255 — the generated table carries it).
// The minigame's own play (the hit box, the projectiles, the goals) is
// NOT implemented yet — the screen holds (labeled).
// ------------------------------------------------------------
void SLGame::TickGame8Bit(f32 dt, const SLInputs& in) {
    if (m_cardT == 0.0f) {
        m_fadeAlive = true;
    }
    m_cardT += dt;
    m_camX = 0.0f;      // the "screen follow" marker (640,360)
    m_camY = 0.0f;
    if (m_fadeAlive && m_cardT >= 0.85f) m_fadeAlive = false;
    // the screen holds (the minigame's play is not implemented yet)
    if (m_cardT >= 12.0f || in.aPressed) {
        m_screen = SCR_TITLE;
        m_cardT = 0.0f;
    }
}

// ------------------------------------------------------------
// v2.161: the alpha the dump's events give an overlay object on the
// current wave-2 screen.  The CTF "set ink coefficient" action (65)
// sets the object's alpha, and the dump drives it from the object's
// alterables ("black", "black 2", "Active").  -1 = the object's own
// alpha (the dump's `blend` byte, carried by the generated table).
// ------------------------------------------------------------
i32 SLGame::WaveOverlayAlpha(const char* name) const {
    if (!name) return -1;
    switch (m_screen) {
        case SCR_INTRO4:
            if (strcmp(name, "black") == 0)   return m_inkBlack;
            if (strcmp(name, "black 2") == 0) return m_inkBlack2;
            if (strcmp(name, "Active") == 0)  return m_inkIntro;
            break;
        case SCR_FINALCS:
            if (strcmp(name, "Active") == 0)  return m_inkFinal;
            break;
        case SCR_GAME8BIT:
            if (strcmp(name, "fade") == 0)    return m_fadeAlive ? 255 : 0;
            break;
        default:
            break;
    }
    return -1;
}

} // namespace fnaf
