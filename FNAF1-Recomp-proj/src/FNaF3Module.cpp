/**
 * FNaF3Module.cpp: v2.167 — the FNaF3 AppModule wrapper.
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
#include "FNaF3Module.h"

namespace fnaf {

// ============================================================
//  FNaF3Module — v2.61: the FNAF3 night loop (FNaF3Game) + renderer.
//  Pad map (NO cursor): LS/LT/RT pan the office; LB flips the
//  monitor; on the map D-pad moves the highlight, A = cam,
//  X = lure (room map) / seal (vent map), RB = room<->vent map,
//  Y = maintenance panel (up/down + A), B drops the monitor.
// ============================================================

static AudioSystem* s_fn3Audio = 0;
static PakLoader*   s_fn3Pak   = 0;
static void FNaF3SfxPlay(const char* name, bool loop, i32 channel, i32 volume) {
    if (!s_fn3Audio || !s_fn3Pak || !name) return;
    s_fn3Audio->SetChannelVolume(channel, CFVolumeToDb(volume));
    s_fn3Audio->PlayOnChannel(s_fn3Pak, name, loop, channel);
}
static void FNaF3SfxStop(const char* name) {
    if (s_fn3Audio && name) s_fn3Audio->Stop(name);
}
static void FNaF3ChVol(i32 channel, i32 volume) {
    if (s_fn3Audio) s_fn3Audio->SetChannelVolume(channel, CFVolumeToDb(volume));
}

bool FNaF3Module::Load(AppServices& services) {
    m_services = services;
    m_wantsExit = false;
    m_time = 0.0f;
    m_prevAudioScreen = -2;
    m_prevX = false;
    m_render.Init(services.pak, services.batch, services.text);
    s_fn3Audio = services.audio;
    s_fn3Pak   = services.pak;
    m_game.audio.play           = FNaF3SfxPlay;
    m_game.audio.stop           = FNaF3SfxStop;
    m_game.audio.channelVolume  = FNaF3ChVol;
    m_game.ResetToTitle();
    // v2.62: load the dump's own save ("freddy3")
    // v2.74: the apply runs even WITHOUT a save — the date-based "term"
    // flag must be written into the INI on the very first launch too.
    // v2.80: the legacy-container migration first (per-module containers)
    Progress::MigrateLegacySave("freddy3");
    Progress::GameProgressF3 p3;
    if (!Progress::LoadF3(p3)) Progress::ResetF3(p3);
    m_game.ApplyProgressF3(p3);
    return true;
}

void FNaF3Module::Tick(f32 dt) {
    m_time += dt;

    // ---- translate the pad ----
    FNaF3Inputs in;
    const bool xNow = m_services.input ? m_services.input->xHeld : false;
    in.aPressed     = m_services.input ? m_services.input->cameraToggle : false;
    in.bPressed     = m_services.input ? m_services.input->back         : false;
    in.xPressed     = xNow && !m_prevX;
    in.yPressed     = m_services.input ? m_services.input->yToggle      : false;
    in.lbPressed    = m_services.input ? m_services.input->leftLightToggle  : false;
    in.rbPressed    = m_services.input ? m_services.input->rightLightToggle : false;
    in.upPressed    = m_services.input ? m_services.input->cameraUp     : false;
    in.downPressed  = m_services.input ? m_services.input->cameraDown   : false;
    in.leftPressed  = m_services.input ? m_services.input->cameraLeft   : false;
    in.rightPressed = m_services.input ? m_services.input->cameraRight  : false;
    if (m_services.input) {
        in.lookDir = m_services.input->lookDir;
        // the triggers pan too (FNAF2 terms)
        if (m_services.input->leftDoorAxis  > 0.5f) in.lookDir -= 1.0f;
        if (m_services.input->rightDoorAxis > 0.5f) in.lookDir += 1.0f;
    }
    m_prevX = xNow;

    m_game.Tick(dt, in);

    // v2.74: the dump's "End application" (the date-based "term" secret)
    if (m_game.ExitRequested()) m_wantsExit = true;

    // v2.62: the freddy3 save bridge (the next-day screen flips the bit)
    if (m_game.ConsumeSaveDirty()) {
        Progress::GameProgressF3 p3;
        m_game.FillProgressF3(p3);
        if (Progress::SaveF3(p3))
            printf("FNAF3 SAVE: level=%d\n", p3.level);
    }

    // ---- screen ambience (the office loop set + the night voice) ----
    const int scr = (int)m_game.GetScreen();
    if (scr != m_prevAudioScreen && m_services.audio && m_services.pak) {
        if (scr == (int)FNaF3Game::SCR_TITLE) {
            // dump title group 3 plays ONLY "titlemusic" (sample #13, channel 2,
            // ch volumes 100) — the F3 title dump has no static sample. The old
            // snd_static_sound loop here was the invented 8 kHz white-noise bed
            // the user reported as "noise at full volume".
            m_services.audio->Play(m_services.pak, "snd_titlemusic", true, 0.45f);
        } else {
            m_services.audio->Stop("snd_titlemusic");
        }
        if ((scr == (int)FNaF3Game::SCR_OFFICE) &&
            (m_prevAudioScreen == (int)FNaF3Game::SCR_NIGHTSTART ||
             m_prevAudioScreen == (int)FNaF3Game::SCR_WAIT)) {
            // office entry: the fan + the day-start + the night voice
            s_fn3Audio->PlayOnChannel(m_services.pak, "snd_tablefan", true, 1);
            s_fn3Audio->SetChannelVolume(1, CFVolumeToDb(50));
            s_fn3Audio->PlayOnChannel(m_services.pak, "snd_startday", false, 2);
            s_fn3Audio->SetChannelVolume(2, CFVolumeToDb(100));
            static const char* const kVoice[7] = {
                0, "snd_night1final", "snd_night2final2", "snd_night3final",
                "snd_night4final", "snd_night5final", "snd_night6final"
            };
            const i32 n = m_game.GetNight();
            if (n >= 1 && n <= 6 && kVoice[n])
                s_fn3Audio->PlayOnChannel(m_services.pak, kVoice[n], false, 18);
            s_fn3Audio->SetChannelVolume(18, CFVolumeToDb(100));
        } else if (m_prevAudioScreen == (int)FNaF3Game::SCR_OFFICE &&
                   scr != (int)FNaF3Game::SCR_OFFICE) {
            s_fn3Audio->Stop("snd_tablefan");
        }
        m_prevAudioScreen = scr;
    }
}

void FNaF3Module::Render() {
    switch (m_game.GetScreen()) {
        case FNaF3Game::SCR_DISCLAIMER:
            // frame 0: the dump's own centered banner (the old debug-font
            // paragraphs were invented — the child String never shows)
            m_render.RenderDisclaimer();
            break;
        case FNaF3Game::SCR_TITLE:      m_render.RenderTitle(m_game, m_time); break;
        case FNaF3Game::SCR_NIGHTSTART: m_render.RenderNightStart(m_game.GetNight(), m_game.GetCardTimer()); break;
        case FNaF3Game::SCR_OFFICE:
            // v2.182: the monitor and the maintenance panel are flip-down
            // world objects in the office (layer 0, warping with the
            // panorama), so the office renders unconditionally and raises
            // them when their state says so — no separate full-screen
            // render of the monitor any more.
            m_render.RenderOffice(m_game, m_time);
            if (m_game.GetScareTimer() > 0.0f) m_render.DrawAttack(m_game);
            break;
        case FNaF3Game::SCR_STATIC6:    m_render.RenderStaticDeath(m_time); break;
        case FNaF3Game::SCR_NEXTDAY:    m_render.RenderNextDay(m_game.GetNight()); break;
        // v2.62: the dump's end screens
        case FNaF3Game::SCR_AD:         m_render.RenderAd(); break;
        case FNaF3Game::SCR_RARE2:      m_render.RenderRare2(); break;
        case FNaF3Game::SCR_ENDCHOOSER: m_render.RenderEndScreen(0); break;
        case FNaF3Game::SCR_ENDBAD:     m_render.RenderEndScreen(1); break;
        case FNaF3Game::SCR_ENDGOOD:    m_render.RenderEndScreen(2); break;
        case FNaF3Game::SCR_END2:       m_render.RenderEndScreen(3); break;
        // v2.63: the new flow screens + the minigames/cutscenes/extras
        case FNaF3Game::SCR_WAIT:       m_render.RenderWait(); break;
        case FNaF3Game::SCR_GAMEOVER:   m_render.RenderGameOver(); break;
        case FNaF3Game::SCR_DEMOEND:    m_render.RenderDemoEnd(); break;  // v2.91
        case FNaF3Game::SCR_RARE1:      m_render.RenderRare(1); break;
        case FNaF3Game::SCR_RARE3:      m_render.RenderRare(3); break;
        case FNaF3Game::SCR_LOAD:       m_render.RenderLoad(m_time); break;
        case FNaF3Game::SCR_CUTSCENE:   m_render.RenderCutscene(m_game, m_time); break;
        case FNaF3Game::SCR_MG:         m_render.RenderMinigame(m_game, m_time); break;
        case FNaF3Game::SCR_EXTRAS:     m_render.RenderExtras(m_game, m_time); break;
    }
    // v2.76: the frame transition (the dump's black STDT/FADE) — LAST, so
    // it covers the whole frame (and outside the perspective capture).
    m_render.DrawFade(m_game.GetFadeAlpha());
}

} // namespace fnaf
