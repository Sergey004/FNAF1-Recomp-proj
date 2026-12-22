/**
 * FNaF4Module.cpp: v2.167 — the FNaF4 AppModule wrapper.
 *
 * Moved out of src/AppModules.cpp so every game's adapter lives with its
 * own game (the FNaFWorld / FuryRage / FIS2 modules already did).
 */

#include "AudioSystem.h"
#include "PakLoader.h"
#include "SpriteBatch.h"
#include "InputSystem.h"
#include "XdkCompat.h"
#include <cstdio>
#include "FNaF4Module.h"

namespace fnaf {

// ============================================================
//  FNaF4Module — v2.61: the FNAF4 bedroom night loop (FNaF4Game).
//  Pad map (NO cursor): D-pad walks the five positions, A (hold)
//  = flashlight peek, X (hold) = shut the door, listening = stand
//  at a door with nothing held, B = out of the bed.
// ============================================================

static AudioSystem* s_fn4Audio = 0;
static PakLoader*   s_fn4Pak   = 0;
static void FNaF4SfxPlay(const char* name, bool loop, i32 channel, i32 volume) {
    if (!s_fn4Audio || !s_fn4Pak || !name) return;
    s_fn4Audio->SetChannelVolume(channel, CFVolumeToDb(volume));
    s_fn4Audio->PlayOnChannel(s_fn4Pak, name, loop, channel);
}
static void FNaF4SfxStop(const char* name) {
    if (s_fn4Audio && name) s_fn4Audio->Stop(name);
}
static void FNaF4ChVol(i32 channel, i32 volume) {
    if (s_fn4Audio) s_fn4Audio->SetChannelVolume(channel, CFVolumeToDb(volume));
}

bool FNaF4Module::Load(AppServices& services) {
    m_services = services;
    m_wantsExit = false;
    m_time = 0.0f;
    m_pan = 138.0f;
    m_prevAudioScreen = -2;
    m_render.Init(services.pak, services.batch, services.text);
    s_fn4Audio = services.audio;
    s_fn4Pak   = services.pak;
    m_game.audio.play           = FNaF4SfxPlay;
    m_game.audio.stop           = FNaF4SfxStop;
    m_game.audio.channelVolume  = FNaF4ChVol;
    m_game.ResetToTitle();
    // v2.64: the fn4 save ("fn4") through the universal backend
    // v2.80: the legacy-container migration first (per-module containers)
    Progress::MigrateLegacySave("fn4");
    {
        Progress::GameProgressF4 p4;
        if (Progress::LoadF4(p4)) m_game.ApplyProgressF4(p4);
    }
    return true;
}

void FNaF4Module::Tick(f32 dt) {
    m_time += dt;

    // ---- translate the pad ----
    FNaF4Inputs in;
    // v2.175: the FNAF4 console layout — A moves to the doors/closet, B
    // moves back, X is the flashlight, RT holds the door, Y honks the
    // nose, the left stick looks (and moves in the minigames).
    in.aPressed     = m_services.input ? m_services.input->cameraToggle : false;
    in.aHeld        = m_services.input ? m_services.input->aHeld        : false;
    in.xHeld        = m_services.input ? m_services.input->xHeld        : false;  // the flashlight
    in.rtHeld       = m_services.input
                    ? ((m_services.input->rightDoorAxis > 0.5f) ||
                       m_services.input->rightDoorToggle) : false;               // hold the door
    in.yPressed     = m_services.input ? m_services.input->yToggle      : false;  // honk
    in.bPressed     = m_services.input ? m_services.input->back         : false;  // move back
    in.lookDir      = m_services.input ? m_services.input->lookDir      : 0.0f;   // the left stick
    in.lookDirY     = m_services.input ? m_services.input->lookDirY     : 0.0f;
    in.upPressed    = m_services.input ? m_services.input->cameraUp     : false;
    in.downPressed  = m_services.input ? m_services.input->cameraDown   : false;
    in.leftPressed  = m_services.input ? m_services.input->cameraLeft   : false;
    in.rightPressed = m_services.input ? m_services.input->cameraRight  : false;

    m_game.Tick(dt, in);

    // v2.64: the fn4 save bridge (the night-win / game-over beats flip it)
    if (m_game.ConsumeSaveDirty()) {
        Progress::GameProgressF4 p4;
        m_game.FillProgressF4(p4);
        if (Progress::SaveF4(p4))
            printf("FNAF4 SAVE: night=%d\n", p4.night);
    }

    // ---- the bedroom pan eases toward the current position ----
    f32 target = 138.0f;
    switch (m_game.GetPosition()) {
        case FNaF4Game::P_LEFT:   target =   0.0f; break;
        case FNaF4Game::P_RIGHT:  target = 276.0f; break;
        case FNaF4Game::P_CLOSET: target = 276.0f; break;
        default:                  target = 138.0f; break;
    }
    const f32 k = dt * 8.0f > 1.0f ? 1.0f : dt * 8.0f;
    m_pan += (target - m_pan) * k;

    // ---- screen ambience (the game-managed loops pre-start here) ----
    const int scr = (int)m_game.GetScreen();
    if (scr != m_prevAudioScreen && m_services.audio && m_services.pak) {
        if (scr == (int)FNaF4Game::SCR_TITLE) {
            m_services.audio->Play(m_services.pak, "snd_title", true, 0.3f);
        } else {
            m_services.audio->Stop("snd_title");
        }
        if (scr == (int)FNaF4Game::SCR_BEDROOM) {
            // the loops the game's volume hooks move (breathing/kitchen/
            // minimonsters/fredbear) + the night crickets
            // v2.121: the dump's frame 3 group 1 (the office loop set):
            // crickets on ch2 (the volume 0, then ch2 = 50), breathing1 on
            // ch20, minimonsters on ch21, kitchen on ch25, fredbear on ch27
            // (frame 3 group 360). The old build put the kitchen on ch19
            // and the crickets on ch0 at 25.
            s_fn4Audio->PlayOnChannel(m_services.pak, "snd_breathing1",  true, 20); s_fn4Audio->SetChannelVolume(20, CFVolumeToDb(0));
            s_fn4Audio->PlayOnChannel(m_services.pak, "snd_kitchen",     true, 25); s_fn4Audio->SetChannelVolume(25, CFVolumeToDb(0));
            s_fn4Audio->PlayOnChannel(m_services.pak, "snd_minimonsters",true, 21); s_fn4Audio->SetChannelVolume(21, CFVolumeToDb(0));
            s_fn4Audio->PlayOnChannel(m_services.pak, "snd_fredbear",    true, 27); s_fn4Audio->SetChannelVolume(27, CFVolumeToDb(0));
            s_fn4Audio->PlayOnChannel(m_services.pak, "snd_crickets",    true, 2);  s_fn4Audio->SetChannelVolume(2,  CFVolumeToDb(50));
        } else if (m_prevAudioScreen == (int)FNaF4Game::SCR_BEDROOM) {
            s_fn4Audio->Stop("snd_breathing1"); s_fn4Audio->Stop("snd_kitchen");
            s_fn4Audio->Stop("snd_minimonsters"); s_fn4Audio->Stop("snd_fredbear");
            s_fn4Audio->Stop("snd_crickets");
        }
        m_prevAudioScreen = scr;
    }
}

void FNaF4Module::Render() {
    switch (m_game.GetScreen()) {
        case FNaF4Game::SCR_DISCLAIMER:
            // frame 0: the dump's own red banner (img 962 — the old red
            // debug-font paragraphs were invented)
            m_render.RenderDisclaimer();
            break;
        case FNaF4Game::SCR_TITLE:
            m_render.RenderTitle(m_game, m_time);
            break;
        case FNaF4Game::SCR_DEMO:
            m_render.RenderDemo();
            break;
        case FNaF4Game::SCR_NIGHTSTART: m_render.RenderNightStart(m_game.GetNight()); break;
        case FNaF4Game::SCR_BEDROOM:
            m_render.RenderBedroom(m_game, m_time, m_pan);
            if (m_game.GetAttackT() > 0.0f || m_game.GetBiteT() > 0.0f)
                m_render.DrawAttack(m_game);
            break;
        case FNaF4Game::SCR_NIGHTWIN:
            m_render.RenderNightWin();
            m_render.RenderNightWinDigits(m_game);
            break;
        // v2.64: the new flow screens
        case FNaF4Game::SCR_GAMEOVER:   m_render.RenderGameOver(); break;
        case FNaF4Game::SCR_GAMEOVER2:  m_render.RenderGameOver2(); break;
        case FNaF4Game::SCR_INTRO:      m_render.RenderIntro(m_game); break;
        case FNaF4Game::SCR_PLUSH:
        case FNaF4Game::SCR_BB:         m_render.RenderMinigame(m_game); break;
        case FNaF4Game::SCR_LOCKBOX:
        case FNaF4Game::SCR_LOADX:      m_render.RenderLockbox(m_game); break;
        case FNaF4Game::SCR_EXTRAS:     m_render.RenderExtras(m_game); break;
        case FNaF4Game::SCR_CUTSCENE:   m_render.RenderCutscene(m_game); break;
        case FNaF4Game::SCR_ENDING:     m_render.RenderEnding(m_game); break;
        case FNaF4Game::SCR_TEST:       m_render.RenderTest(); break;
        case FNaF4Game::SCR_NJSCARE:    m_render.RenderNJScare(); break;
    }
    // v2.76: the frame transition (the dump's black STDT/FADE) — LAST, so
    // it covers the whole frame.
    m_render.DrawFade(m_game.GetFadeAlpha());
}

} // namespace fnaf
