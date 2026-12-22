/**
 * tools/offline/main_offline.cpp — the mini frame renderer for the sweep
 * ("game, not showpieces" audit): runs the port's FNAF2/3/4 game+render
 * code offline against the real dump pixels and dumps one PNG per visited
 * screen, so the sweep can hold the port against the dump images directly.
 *
 * Build (from the project root) — the whole harness:
 *   g++ -std=gnu++11 -Itools/offline/stubs -Iinclude \
 *       tools/offline/main_offline.cpp \
 *       $(ls src/*.cpp | grep -v -E "src/(main|Achievements|DebugConsole|AudioSystem|AudioDecoders|AppModules|AppRegistry|InputSystem|PakLoader|Progress|RoL|SpriteBatch|TextRenderer|.*Module)\.cpp") \
 *       tools/offline/AchStub.cpp tools/offline/stubs/ProgressStub.cpp \
 *       -o tools/offline/offline
 *   (the stubs replace the XDK-only modules: the pak, the sprite batch,
 *   the text renderer, the progress, the achievements; the stub
 *   basetsd.h supplies the Xbox typedefs for font_atlas.h.)
 *
 * Run: ./offline fnaf3 <dump_images_dir> <out_dir>
 *   (the "nights" variants — fnaf2nights / fnaf3nights / fnaf4nights —
 *   play every night; sl / fw / fury / fis2 cover the other modules)
 */

#include "Types.h"
#include "XdkCompat.h"
#include "SpriteBatch.h"
#include "TextRenderer.h"
#include "PakLoader.h"
#include "FNaF2Game.h"
#include "FNaF3Game.h"
#include "FNaF4Game.h"
#include "FNaF2Render.h"
#include "FNaF3Render.h"
#include "FNaF4Render.h"
#include "SLGame.h"
#include "SLRender.h"
#include "FNaFWorldGame.h"
#include "FuryRageGame.h"
#include "FuryRageRender.h"
#include "FIS2Game.h"
#include "FIS2Render.h"
#include "FNaFWorldRender.h"
#include "Game.h"
#include "MenuSystem.h"
#include "GameRender.h"

#include <cstdio>
#include <cstring>
#include <string>

using namespace fnaf;

// ------------------------------------------------------------
// the scripted sim: per screen, press the dump's "advance" keys at 1 Hz;
// capture a frame right before moving on
// ------------------------------------------------------------

struct Driver {
    SpriteBatch*  batch;
    TextRenderer* text;
    PakLoader*    pak;
    std::string   out;
    int           t;   // the script clock (ticks)
};

static void FrameSetup(Driver& d) { d.batch->Clear(0, 0, 0); }

template <typename In>
static In MkInputs() { In in; return in; }

// universal key intent per tick (simple hold/edge emulation by the script)
struct Keys {
    bool a, b, up, down, left, right, x, lb, w;
    Keys() : a(false), b(false), up(false), down(false), left(false),
             right(false), x(false), lb(false), w(false) {}
};

// ---------------- FNAF3 driver ----------------

// v2.120: the FNAF3 six-night smoke run — each night is simulated to its
// end (6 AM, a death or a stall) and the outcome is printed.
static void RunFNaF3Nights(Driver& d) {
    FNaF3Game g;
    g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
    FNaF3Inputs in;
    for (int night = 1; night <= 6; ++night) {
        g.StartNight(night);
        int outcome = 0;           // 0 = 6 AM, 1 = death, 2 = stalled
        int ticks = 0;
        bool seenOffice = false;
        for (; ticks < 60 * 60 * 12; ++ticks) {     // 12 in-game hours
            g.Tick(1.0f / 60.0f, in);
            const int scr = (int)g.GetScreen();
            if (scr == (int)FNaF3Game::SCR_OFFICE) seenOffice = true;
            if (!seenOffice) continue;               // the fade-in to the card
            if (scr == (int)FNaF3Game::SCR_GAMEOVER) { outcome = 1; break; }
            if (scr == (int)FNaF3Game::SCR_NEXTDAY) { outcome = 0; break; }
        }
        printf("[f3n] night %d: outcome=%d (%s) ticks=%d\n", night, outcome,
               outcome == 0 ? "6AM" : (outcome == 1 ? "death" : "stalled"), ticks);
    }
    printf("[f3n] done\n");
}

static void RunFNaF3(Driver& d) {
    FNaF3Game g;
    g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
    FNaF3Render r;
    r.Init(d.pak, d.batch, d.text);

    struct Shot { const char* name; int scr; f32 hold; int keyA, keyB; };
    // screens to visit (the audit list): title -> ad -> card -> office ->
    // monitor -> office scare -> nextday -> load -> cutscene -> chooser ->
    // bad/good/end2 -> extras -> the six minigames
    static const Shot kShots[] = {
        { "00_title", 0, 2.0f, 0, 0 },
    };
    (void)kShots;

    int t = 0;
    g.ResetToTitle();
    // the disclaimer frame first (the dump's own banner)
    {
        FNaF3Inputs ind;
        for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, ind);
        FrameSetup(d); r.RenderDisclaimer();
        d.batch->WritePPM((d.out + "/f3_0_disc.ppm").c_str());
    }
    // skip the disclaimer beat
    FNaF3Inputs in; in.aPressed = true; g.Tick(1.0f, in); in.aPressed = false;

    // the title
    for (int i = 0; i < 120; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d); r.RenderTitle(g, 0.5f); d.batch->WritePPM((d.out + "/f3_00_title.ppm").c_str());
    printf("[f3] title -> off?\n");

    // new game -> ad
    in.aPressed = true; g.Tick(1.0f, in); in.aPressed = false;
    for (int i = 0; i < 120; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderAd(); d.batch->WritePPM((d.out + "/f3_01_ad.ppm").c_str());

    // ad -> the card
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 60; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d); r.RenderNightStart(g.GetNight(), g.GetCardTimer()); d.batch->WritePPM((d.out + "/f3_02_nightcard.ppm").c_str());

    // hold at the card, then the office
    for (int i = 0; i < 300; ++i) { g.Tick(1.0f/60.0f, in); }   // card 2.7s + wait
    FrameSetup(d);
    r.RenderOffice(g, 0.5f);
    d.batch->WritePPM((d.out + "/f3_03_office.ppm").c_str());

    // pan fully right: the right-stop edge flip raises the camera
    // monitor on its own (v2.184 hybrid, the dump's scroll 1488 gate;
    // RB is the direct trigger and would drop it again here)
    {
        FNaF3Inputs inp; inp.lookDir = 1.0f;
        for (int i = 0; i < 140; ++i) g.Tick(1.0f/60.0f, inp);
        inp.lookDir = 0.0f;
    }
    for (int i = 0; i < 120; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d);
    r.RenderOffice(g, 1.0f);
    d.batch->WritePPM((d.out + "/f3_04_monitor.ppm").c_str());
    // the offline audit's screen-space monitor (same composition, no
    // office warp) for a direct compare against the world render
    FrameSetup(d);
    r.RenderMonitor(g, 1.0f);
    d.batch->WritePPM((d.out + "/f3_04_monitor_screen.ppm").c_str());

    // Y toggles the room map <-> vent map; then drop the monitor, pan
    // fully left and raise the maintenance panel (LB).
    {
        FNaF3Inputs inr; inr.yPressed = true; g.Tick(1.0f/60.0f, inr); inr.yPressed = false;
        for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, in);
        FrameSetup(d);
        r.RenderOffice(g, 1.0f);
        d.batch->WritePPM((d.out + "/f3_04b_ventmap.ppm").c_str());

        FNaF3Inputs ind; ind.rbPressed = true; g.Tick(1.0f/60.0f, ind); ind.rbPressed = false;
        {
            FNaF3Inputs inl; inl.lookDir = -1.0f;
            for (int i = 0; i < 140; ++i) g.Tick(1.0f/60.0f, inl);
            inl.lookDir = 0.0f;
        }
        // the left-stop edge flip raises the panel on its own (LB would
        // drop it again — the hybrid's direct trigger)
        for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, in);
        FrameSetup(d);
        r.RenderOffice(g, 1.0f);
        d.batch->WritePPM((d.out + "/f3_p_panel.ppm").c_str());
        // the screen-space panel audit (RenderPanel via RenderMonitor)
        FrameSetup(d);
        r.RenderMonitor(g, 1.0f);
        d.batch->WritePPM((d.out + "/f3_p_panel_screen.ppm").c_str());
    }

    // the scare: run the office idle until he arrives (AI 0 at night 1 —
    // force a night 6 run via the debug start)? For the audit: jump night 6
    // (hard) is noise; instead OFFICE STILL at AI 0 with the phantoms
    // ticking; then the GOT YOU on the window — drive by resetting AI via
    // the module? none. Capture the visual state frames only.
    FrameSetup(d);
    r.RenderOffice(g, 60.0f);
    d.batch->WritePPM((d.out + "/f3_05_office_late.ppm").c_str());

    // v2.118: the death animation (the dump: 41 cells at 36 fps) — three
    // frames of the first jumpscare.
    {
        g.DebugStartScare(1);
        for (int k = 0; k < 3; ++k) {
            for (int i = 0; i < 12; ++i) g.Tick(1.0f/60.0f, in);
            FrameSetup(d);
            r.RenderOffice(g, 0.5f);
            r.DrawAttack(g);
            char nm[64];
            snprintf(nm, sizeof(nm), "/f3_06_scare%d.ppm", k);
            d.batch->WritePPM((d.out + nm).c_str());
        }
    }

    // the minigames (public entry points)
    static const struct { const char* name; int game; } kMg[] = {
        { "f3_mg_bb", FNaF3Game::MG_BB }, { "f3_mg_mangle", FNaF3Game::MG_MANGLE },
        { "f3_mg_toychica", FNaF3Game::MG_TOYCHICA }, { "f3_mg_gfreddy", FNaF3Game::MG_GFREDDY },
        { "f3_mg_rwq", FNaF3Game::MG_RWQ }, { "f3_mg_marion", FNaF3Game::MG_MARION }
    };
    for (size_t i = 0; i < sizeof(kMg)/sizeof(kMg[0]); ++i) {
        g.StartMinigame(kMg[i].game, false);
        FNaF3Inputs inm;
        for (int s = 0; s < 900; ++s) {              // 15 s of play
            if (s == 120) inm.rightPressed = true; else inm.rightPressed = false;
            if (s == 180) { inm.rightPressed = false; }
            if (s % 60 == 30) inm.upPressed = true; else inm.upPressed = false;
            g.Tick(1.0f/60.0f, inm);
        }
        FrameSetup(d);
        r.RenderMinigame(g, 3.0f);
        d.batch->WritePPM((d.out + "/" + kMg[i].name + ".ppm").c_str());
        printf("[f3] mg %s: cam=(%.0f,%.0f) player=(%.0f,%.0f)\n", kMg[i].name,
               g.Mg().camX, g.Mg().camY, g.Mg().px, g.Mg().py);
    }

    // the extras shell
    g.ResetToTitle();
    {
        FNaF3Inputs ine; ine.aPressed = false;
        for (int i = 0; i < 120; ++i) { g.Tick(1.0f/60.0f, ine); }
        // title row 3 = extras (called through the sim)
        ine.downPressed = true; g.Tick(1.0f/60.0f, ine); ine.downPressed = false;  // 1
        ine.downPressed = true; g.Tick(1.0f/60.0f, ine); ine.downPressed = false;  // 2
        ine.downPressed = true; g.Tick(1.0f/60.0f, ine); ine.downPressed = false;  // 3
        ine.aPressed = true;    g.Tick(1.0f/60.0f, ine); ine.aPressed = false;
        for (int i = 0; i < 120; ++i) { g.Tick(1.0f/60.0f, ine); }
        FrameSetup(d); r.RenderExtras(g, 0.5f);
        d.batch->WritePPM((d.out + "/f3_x_extras.ppm").c_str());
    }

    // v2.151 audit: the frames the sweep did not visit yet — the cutscene
    // (frame 16), the load (18), the three ends (9/10/11), the rare
    // screens (12/13/14), the wait (7) and the demo end (15)
    {
        g.RequestScreen(FNaF3Game::SCR_CUTSCENE);
        for (int i = 0; i < 60; ++i) g.Tick(1.0f/60.0f, in);
        FrameSetup(d); r.RenderCutscene(g, 0.5f);
        d.batch->WritePPM((d.out + "/f3_c_cutscene.ppm").c_str());

        FrameSetup(d); r.RenderLoad(0.5f);
        d.batch->WritePPM((d.out + "/f3_l_load.ppm").c_str());

        FrameSetup(d); r.RenderEndScreen(1);
        d.batch->WritePPM((d.out + "/f3_e_badend.ppm").c_str());
        FrameSetup(d); r.RenderEndScreen(2);
        d.batch->WritePPM((d.out + "/f3_e_goodend.ppm").c_str());
        FrameSetup(d); r.RenderEndScreen(3);
        d.batch->WritePPM((d.out + "/f3_e_end2.ppm").c_str());

        FrameSetup(d); r.RenderRare(1);
        d.batch->WritePPM((d.out + "/f3_r_rare1.ppm").c_str());
        FrameSetup(d); r.RenderRare2();
        d.batch->WritePPM((d.out + "/f3_r_rare2.ppm").c_str());
        FrameSetup(d); r.RenderRare(3);
        d.batch->WritePPM((d.out + "/f3_r_rare3.ppm").c_str());

        FrameSetup(d); r.RenderWait();
        d.batch->WritePPM((d.out + "/f3_w_wait.ppm").c_str());
        FrameSetup(d); r.RenderDemoEnd();
        d.batch->WritePPM((d.out + "/f3_d_demoend.ppm").c_str());
    }

    // v2.67 audit: the green-line gameover, the "5:59" next-day and the
    // strip-typed 6 AM (the real maintenance-panel state was captured above)
    FrameSetup(d); r.RenderGameOver();
    d.batch->WritePPM((d.out + "/f3_g_gameover.ppm").c_str());
    FrameSetup(d); r.RenderNextDay(1);
    d.batch->WritePPM((d.out + "/f3_n_nextday.ppm").c_str());
    FrameSetup(d); r.RenderStatic6();
    d.batch->WritePPM((d.out + "/f3_s_static6.ppm").c_str());

    // v2.71: all seven "what day" cards in the full frame_2 composition
    // (the blip bands + the plate + the two fade lines) — the single-card
    // shot earlier in this driver renders night 1 the same way.
    for (int n = 1; n <= 7; ++n) {
        char path[256];
        snprintf(path, sizeof path, "%s/f3_02_nightcard_%d.ppm", d.out.c_str(), n);
        g.StartNight(n);
        FrameSetup(d); r.RenderNightStart(n, 1.0f);   // blip frame mid-anim
        d.batch->WritePPM(path);
    }

    printf("[f3] frames written to %s\n", d.out.c_str());
}

// ---------------- FNAF4 driver ----------------

// v2.121: the FNAF4 seven-night smoke run — each night is simulated to
// its end (6 AM, a death or a stall) and the outcome is printed.
static void RunFNaF4Nights(Driver& d) {
    FNaF4Inputs in;
    for (int night = 1; night <= 7; ++night) {
        // a fresh session per night (the player starts it from the title)
        FNaF4Game g;
        g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
        g.StartNight(night);
        int outcome = 0;           // 0 = 6 AM, 1 = death, 2 = stalled
        int ticks = 0;
        bool seenBedroom = false;
        int lastScr = -1;
        for (; ticks < 60 * 60 * 12; ++ticks) {     // 12 in-game hours
            g.Tick(1.0f / 60.0f, in);
            const int scr = (int)g.GetScreen();
            if (scr != lastScr) {
                printf("[f4n]   t=%d screen=%d night=%d\n", ticks, scr, (int)g.GetNight());
                lastScr = scr;
            }
            if (scr == (int)FNaF4Game::SCR_BEDROOM) seenBedroom = true;
            if (!seenBedroom) continue;              // the fade-in to the card
            // FNAF4's death goes straight to the title (the dump's frame 3
            // jumps to "titlescreen"), so the title IS the death verdict.
            if (scr == (int)FNaF4Game::SCR_TITLE) { outcome = 1; break; }
            if (scr == (int)FNaF4Game::SCR_NIGHTWIN) { outcome = 0; break; }
        }
        printf("[f4n] night %d: outcome=%d (%s) ticks=%d\n", night, outcome,
               outcome == 0 ? "6AM" : (outcome == 1 ? "death" : "stalled"), ticks);
    }
    printf("[f4n] done\n");
}

static void RunFNaF4(Driver& d) {
    FNaF4Game g;
    g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
    FNaF4Render r;
    r.Init(d.pak, d.batch, d.text);

    g.ResetToTitle();
    FNaF4Inputs in; in.aPressed = true; g.Tick(1.0f, in); in.aPressed = false;
    for (int i = 0; i < 180; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderTitle(g, 0.5f);
    d.batch->WritePPM((d.out + "/f4_00_title.ppm").c_str());

    // new game -> the house cutscene (walk with WASD)
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 240; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderCutscene(g);
    d.batch->WritePPM((d.out + "/f4_01_cutscene0.ppm").c_str());

    // leave the house cutscene (B) so the bedroom's own logic runs, then
    // play the bedroom for a stretch (idle at the center, listen, run)
    in.bPressed = true; g.Tick(1.0f/60.0f, in); in.bPressed = false;
    for (int i = 0; i < 400; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderBedroom(g, 2.0f, 138.0f);
    d.batch->WritePPM((d.out + "/f4_02_bedroom.ppm").c_str());
    // v2.185: the walk darks are real animations (speed 50, 30 fps) —
    // capture mid-walk both ways plus the closetcreak that follows a
    // closet walk-back.  A: centre -> closet (dark right, cell ~3 of 6);
    // B: closet -> centre (dark right reversed, then closetcreak).
    {
        FNaF4Inputs w;
        w.aPressed = true;
        g.Tick(1.0f/60.0f, w);
        printf("[walk] after A: pos=%d walking=%d walkT=%.4f dir=%d side=%d\n",
               (int)g.GetPosition(), (int)g.IsWalking(), g.GetWalkT(),
               g.GetWalkDir(), g.GetWalkSide());
        for (int k = 0; k < 3; ++k) g.Tick(1.0f/60.0f, FNaF4Inputs());
        FrameSetup(d);
        r.RenderBedroom(g, 2.0f, 138.0f);
        d.batch->WritePPM((d.out + "/f4_02d_walk_right.ppm").c_str());
        for (int k = 0; k < 30; ++k) g.Tick(1.0f/60.0f, FNaF4Inputs());
        w = FNaF4Inputs(); w.bPressed = true;
        g.Tick(1.0f/60.0f, w);
        printf("[walk] after B: pos=%d walking=%d walkT=%.4f dir=%d side=%d\n",
               (int)g.GetPosition(), (int)g.IsWalking(), g.GetWalkT(),
               g.GetWalkDir(), g.GetWalkSide());
        for (int k = 0; k < 3; ++k) g.Tick(1.0f/60.0f, FNaF4Inputs());
        FrameSetup(d);
        r.RenderBedroom(g, 2.0f, 138.0f);
        d.batch->WritePPM((d.out + "/f4_02e_walk_back.ppm").c_str());
        for (int k = 0; k < 12; ++k) g.Tick(1.0f/60.0f, FNaF4Inputs());
        FrameSetup(d);
        r.RenderBedroom(g, 2.0f, 138.0f);
        d.batch->WritePPM((d.out + "/f4_02f_closetcreak.ppm").c_str());
        for (int k = 0; k < 40; ++k) g.Tick(1.0f/60.0f, FNaF4Inputs());
    }
    // v2.176: the bed view (the D-pad down from the centre).  The dump's
    // g212/g213 create the "bed view" object when the walk ends and put
    // the dark bed (img 497) on the screen; the flashlight (X) then
    // reveals Freddy (g220-239).
    {
        FNaF4Inputs bin;
        bin.downPressed = true;
        g.Tick(1.0f/60.0f, bin);
        for (int k = 0; k < 60; ++k) { g.Tick(1.0f/60.0f, bin); bin = FNaF4Inputs(); }
        FrameSetup(d);
        r.RenderBedroom(g, 2.0f, 138.0f);
        d.batch->WritePPM((d.out + "/f4_02b_bed.ppm").c_str());
        // the flashlight on the bed (the Freddy art)
        FNaF4Inputs xin;
        xin.xHeld = true;
        for (int k = 0; k < 120; ++k) g.Tick(1.0f/60.0f, xin);
        FrameSetup(d);
        r.RenderBedroom(g, 2.0f, 138.0f);
        d.batch->WritePPM((d.out + "/f4_02c_bed_light.ppm").c_str());
        // and back out of the bed (B) — the room returns
        FNaF4Inputs bo;
        bo.bPressed = true;
        g.Tick(1.0f/60.0f, bo);
        for (int k = 0; k < 60; ++k) g.Tick(1.0f/60.0f, bo);
    }

    // v2.100 audit: the pan extremes — the world is 1300 wide and the
    // viewport shows 1024 of it, so 'follow' sweeps 0..276. The left edge
    // is the left hall/door, the right edge the bed/hall.
    FrameSetup(d);
    r.RenderBedroom(g, 2.0f, 0.0f);
    d.batch->WritePPM((d.out + "/f4_02_bedroom_left.ppm").c_str());
    FrameSetup(d);
    r.RenderBedroom(g, 2.0f, 276.0f);
    d.batch->WritePPM((d.out + "/f4_02_bedroom_right.ppm").c_str());

    // the plushtrap minigame via the direct entry
    g.StartMinigame(0, true);
    for (int i = 0; i < 400; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderMinigame(g);
    d.batch->WritePPM((d.out + "/f4_mg_plush.ppm").c_str());

    // v2.100 audit: the lit look — holding the flashlight resolves the
    // pose (g42: viewState 1). The dark stretch above moved Plushtrap
    // into the mid-hall, so this is a lit mid-hall pose (15..20).
    in.aHeld = true;
    for (int i = 0; i < 6; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderMinigame(g);
    d.batch->WritePPM((d.out + "/f4_mg_plush_light.ppm").c_str());
    in.aHeld = false;

    // fresh run held at the chair: the g23 lit idle (anim 12, img 879)
    g.StartMinigame(0, true);
    in.aHeld = true;
    for (int i = 0; i < 6; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderMinigame(g);
    d.batch->WritePPM((d.out + "/f4_mg_plush_chair.ppm").c_str());
    in.aHeld = false;

    g.StartMinigame(1, true);
    for (int i = 0; i < 400; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderMinigame(g);
    d.batch->WritePPM((d.out + "/f4_mg_bb.ppm").c_str());

    // v2.100 audit: the BB lit look — same flashlight hold (g42 of frame 18)
    in.aHeld = true;
    for (int i = 0; i < 6; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderMinigame(g);
    d.batch->WritePPM((d.out + "/f4_mg_bb_light.ppm").c_str());
    in.aHeld = false;

    // v2.67 audit: the re-texted surfaces — the what-night card, the
    // plushtrap intro card, game over (78+260), night 6 win digits, the
    // lockbox, the extras plates and the ending typewriter (the dump's own
    // script rows ticked forward). The night card walks all 8 nights
    // (frame_2: ini "night", clamped 1..6; "shadow" counter 1/2 = 7/8).
    for (int n = 1; n <= 8; ++n) {
        char path[256];
        snprintf(path, sizeof path, "%s/f4_03_nightstart_%d.ppm", d.out.c_str(), n);
        FrameSetup(d); r.RenderNightStart(n);
        d.batch->WritePPM(path);
    }
    // v2.186: both intro frames — frame 6 (fullscreen 864) and frame 17
    // (the 1267 card).
    g.StageIntro(0);
    FrameSetup(d); r.RenderIntro(g);
    d.batch->WritePPM((d.out + "/f4_04_intro6.ppm").c_str());
    g.StageIntro(1);
    FrameSetup(d); r.RenderIntro(g);
    d.batch->WritePPM((d.out + "/f4_04_intro.ppm").c_str());
    FrameSetup(d); r.RenderGameOver();
    d.batch->WritePPM((d.out + "/f4_05_gameover.ppm").c_str());
    FrameSetup(d); r.RenderNightWin(); r.RenderNightWinDigits(g);
    d.batch->WritePPM((d.out + "/f4_06_nightwin.ppm").c_str());
    FrameSetup(d); r.RenderLockbox(g);
    d.batch->WritePPM((d.out + "/f4_07_lockbox.ppm").c_str());
    FrameSetup(d); r.RenderExtras(g);
    d.batch->WritePPM((d.out + "/f4_08_extras.ppm").c_str());
    // v2.186: the extras rows — locked (no beats), then beat6/7/8 open:
    // foxy strip, fredbear strip, jumpscare anim, plushtrap viewer,
    // shadow freddy, cheat panel, challenge panel, BB viewer.
    {
        static const struct { i32 row, pick; bool b6, b7, b8; const char* name; } kEx[] = {
            { 0, 3, false, false, false, "f4_08_extras_row0_locked" },
            { 0, 3, true,  true,  true,  "f4_08_extras_row0" },
            { 1, 3, false, false, false, "f4_08_extras_foxy" },
            { 2, 2, true,  false, false, "f4_08_extras_fredbear" },
            { 3, 1, true,  false, false, "f4_08_extras_jumpscare" },
            { 4, 0, true,  false, false, "f4_08_extras_plushtrap" },
            { 5, 0, true,  false, false, "f4_08_extras_shadow" },
            { 6, 1, true,  true,  false, "f4_08_extras_cheats" },
            { 7, 2, true,  true,  true,  "f4_08_extras_challenges" },
            { 8, 0, true,  true,  true,  "f4_08_extras_bb" },
        };
        for (size_t k = 0; k < sizeof(kEx) / sizeof(kEx[0]); ++k) {
            g.StageBeats(kEx[k].b6, kEx[k].b7, kEx[k].b8);
            g.StageExtras(kEx[k].row, kEx[k].pick);
            char path[256];
            snprintf(path, sizeof path, "%s/%s.ppm", d.out.c_str(), kEx[k].name);
            FrameSetup(d); r.RenderExtras(g);
            d.batch->WritePPM(path);
        }
        // the demo hold (frame 16)
        FrameSetup(d); r.RenderDemo();
        d.batch->WritePPM((d.out + "/f4_08_demo.ppm").c_str());
    }
    {
        // walk the typewriter to mid-line of line 3 (yellow plush voice),
        // so the shot shows the colored script on the box plate
        FNaF4Inputs ine;
        for (int i = 0; i < 60; ++i) g.TickEnding(1.0f/60.0f, ine);
        ine.aPressed = true; g.TickEnding(1.0f/60.0f, ine); ine.aPressed = false;  // finish line 1
        ine.aPressed = true; g.TickEnding(1.0f/60.0f, ine); ine.aPressed = false;  // -> line 2
        ine.aPressed = true; g.TickEnding(1.0f/60.0f, ine); ine.aPressed = false;  // finish 2
        ine.aPressed = true; g.TickEnding(1.0f/60.0f, ine); ine.aPressed = false;  // -> line 3
        for (int i = 0; i < 80; ++i) g.TickEnding(1.0f/60.0f, ine);
        FrameSetup(d); r.RenderEnding(g);
        d.batch->WritePPM((d.out + "/f4_09_ending.ppm").c_str());
    }

    printf("[f4] frames written to %s\n", d.out.c_str());
}

// ---------------- FNAF1 driver (the perspective audit) ----------------
// FNAF1's office renders through the HWA perspective (layer capture +
// DrawPerspective); the stub mirrors the shader math, so this frame shows
// what the parabola actually looks like.

// ---------------- Fury's Rage driver (v2.108) ----------------
static void RunFuryRage(Driver& d) {
    FuryRageGame g;
    g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
    FuryRageRender r;
    r.Init(d.pak, d.batch, d.text);

    g.ResetToStart();
    FuryRageInputs in;
    for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, in);

    FrameSetup(d); r.RenderTitle(g);
    d.batch->WritePPM((d.out + "/fury_00_title.ppm").c_str());

    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 90; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderCharacterSelect(g);
    d.batch->WritePPM((d.out + "/fury_01_character.ppm").c_str());

    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 90; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderLevels(g);
    d.batch->WritePPM((d.out + "/fury_02_levels.ppm").c_str());

    // walk right for a second, then attack
    in.rightPressed = true;
    for (int i = 0; i < 60; ++i) g.Tick(1.0f/60.0f, in);
    in.rightPressed = false;
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderLevels(g);
    d.batch->WritePPM((d.out + "/fury_03_levels_walk.ppm").c_str());

    // walk left for a second
    in.leftPressed = true;
    for (int i = 0; i < 60; ++i) g.Tick(1.0f/60.0f, in);
    in.leftPressed = false;
    for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderLevels(g);
    d.batch->WritePPM((d.out + "/fury_04_levels_back.ppm").c_str());

    // v2.135: walk right into the first section trigger and check the
    // dump's flow: the trigger fires, the enemies walk in, the gate holds
    {
        FuryRageInputs walk;
        walk.rightPressed = true;
        for (int i = 0; i < 60 * 90; ++i) {         // 90 s of walking right
            g.Tick(1.0f/60.0f, walk);
            // keep hitting: the enemies have to die for the gate to open
            if (i % 12 == 0) {
                FuryRageInputs hit; hit.aPressed = true;
                g.Tick(1.0f/60.0f, hit);
            }
            if (i == 60 * 10) {
                FrameSetup(d); r.RenderLevels(g);
                d.batch->WritePPM((d.out + "/fury_05_section.ppm").c_str());
            }
        }
        printf("[dbg] fury after 90 s: screen=%d playerX=%.1f tiles "
               "enemies=%d\n", (int)g.GetScreen(), g.GetPlayer().x,
               (int)g.GetEnemyCount());
        FrameSetup(d); r.RenderLevels(g);
        d.batch->WritePPM((d.out + "/fury_06_gate.ppm").c_str());
    }

    printf("[fury] frames written to %s\n", d.out.c_str());
}

// ---------------- Freddy in Space 2 driver (v2.108) ----------------
static void RunFIS2(Driver& d) {
    FIS2Game g;
    g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
    FIS2Render r;
    r.Init(d.pak, d.batch, d.text);

    g.ResetToBoot();
    FIS2Inputs in;
    for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, in);

    FrameSetup(d); r.RenderTitle(g);
    d.batch->WritePPM((d.out + "/fis2_00_title.ppm").c_str());

    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 60; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderStageSelect(g);
    d.batch->WritePPM((d.out + "/fis2_01_stage.ppm").c_str());

    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 60; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderLevel(g);
    d.batch->WritePPM((d.out + "/fis2_02_level.ppm").c_str());

    printf("[fis2] frames written to %s\n", d.out.c_str());
}

static void RunFNaF1(Driver& d) {
    Game g;
    g.Init(1);
    GameRender r;
    r.Init(d.batch, d.text, d.pak);

    // v2.140: the title menu — the original's art (NEW GAME / CONTINUE)
    // plus the port's own row (DEV MENU), so the look of the custom row
    // next to the original words can be checked
    {
        MenuSystem menu;
        menu.Init(1, 0);
        menu.SetHasSave(true);
        FrameSetup(d);
        r.RenderTitle(menu, true, 0);
        d.batch->WritePPM((d.out + "/f1_03_title.ppm").c_str());
    }

    // v2.98: the "HELP WANTED" newspaper (frame 10 "ad") — the New Game
    // screen the night-1 flow shows before the office (no state needed:
    // one full-screen frame image)
    FrameSetup(d);
    r.RenderIntroAd();
    d.batch->WritePPM((d.out + "/f1_02_ad.ppm").c_str());

    for (int i = 0; i < 300; ++i) g.Tick();          // settle into the night
    FrameSetup(d);
    r.RenderOffice(g, false);
    d.batch->WritePPM((d.out + "/f1_00_office.ppm").c_str());

    g.ToggleCamera();                                 // the monitor view
    for (int i = 0; i < 30; ++i) g.Tick();
    FrameSetup(d);
    r.RenderOffice(g, false);
    d.batch->WritePPM((d.out + "/f1_01_monitor.ppm").c_str());

    // v2.140: the 4B feed in all three presence states — the regression for
    // the "Freddy in an empty 4B" bug (the old empty handle WAS Freddy's
    // frame). The AI is driven straight to the corner room; the renderer's
    // clock is ticked so the raise + the switch flash expire before the shot.
    {
        AnimatronicAI& ai = const_cast<AnimatronicAI&>(g.GetAI());
        Animatronic& freddy = ai.GetAnimatronic(ANIM_FREDDY);
        Animatronic& foxy   = ai.GetAnimatronic(ANIM_FOXY);
        Animatronic& chica  = ai.GetAnimatronic(ANIM_CHICA);
        const RoomId keepF = freddy.currentRoom, keepC = chica.currentRoom;

        g.SwitchCamera(CAM_4B);
        freddy.currentRoom = ROOM_SHOW_STAGE;
        chica.currentRoom  = ROOM_DINING_AREA;
        for (int i = 0; i < 40; ++i) { r.Tick(1.0f / 60.0f); r.RenderCamera(g, false); }
        FrameSetup(d);
        r.RenderCamera(g, false);
        d.batch->WritePPM((d.out + "/f1_04_cam4b_empty.ppm").c_str());

        chica.currentRoom = ROOM_EAST_HALL_CORNER;
        for (int i = 0; i < 12; ++i) { r.Tick(1.0f / 60.0f); r.RenderCamera(g, false); }
        FrameSetup(d);
        r.RenderCamera(g, false);
        d.batch->WritePPM((d.out + "/f1_05_cam4b_chica.ppm").c_str());

        chica.currentRoom  = ROOM_DINING_AREA;
        freddy.currentRoom = ROOM_EAST_HALL_CORNER;
        for (int i = 0; i < 12; ++i) { r.Tick(1.0f / 60.0f); r.RenderCamera(g, false); }
        FrameSetup(d);
        r.RenderCamera(g, false);
        d.batch->WritePPM((d.out + "/f1_06_cam4b_freddy.ppm").c_str());

        // v2.142: the newspaper variants (groups 52-55: the "random for
        // pic" roll 97..100 replaces the RULES FOR SAFETY poster) and the
        // 4A "IT'S ME" wall (group 76: random 100)
        freddy.currentRoom = ROOM_SHOW_STAGE;
        for (int p = 0; p < 4; ++p) {
            r.SetGoldenRoll(97 + p);
            for (int i = 0; i < 12; ++i) { r.Tick(1.0f / 60.0f); r.RenderCamera(g, false); }
            FrameSetup(d);
            r.RenderCamera(g, false);
            char nm[96];
            Snprintf(nm, sizeof(nm), "%s/f1_07_cam4b_paper%d.ppm", d.out.c_str(), p + 1);
            d.batch->WritePPM(nm);
        }
        r.SetGoldenRoll(100);
        g.SwitchCamera(CAM_4A);
        for (int i = 0; i < 12; ++i) { r.Tick(1.0f / 60.0f); r.RenderCamera(g, false); }
        FrameSetup(d);
        r.RenderCamera(g, false);
        d.batch->WritePPM((d.out + "/f1_08_cam4a_itsme.ppm").c_str());

        // v2.142: Foxy's sprint down the West Hall (group 40 -> anim 51,
        // 33 frames) — the run caught mid-sprint on the CAM 2A feed
        foxy.foxyRunning = true;
        foxy.foxyRunTimer = 30;
        g.SwitchCamera(CAM_2A);
        for (int i = 0; i < 12; ++i) { r.Tick(1.0f / 60.0f); r.RenderCamera(g, false); }
        FrameSetup(d);
        r.RenderCamera(g, false);
        d.batch->WritePPM((d.out + "/f1_09_cam2a_foxyrun.ppm").c_str());
        foxy.foxyRunning = false;

        // v2.143: the kill plays ONCE and holds its last frame (the old
        // build looped it ~3x inside the dump's 0.650 s exit window).
        // Frames at 0.05 / 0.30 / 0.60 s: mid-lunge, the last frame, the
        // SAME last frame held.
        g.DebugTriggerJumpscare(ANIM_BONNIE);
        static const f32 kScareT[3] = { 0.05f, 0.30f, 0.60f };
        for (int k = 0; k < 3; ++k) {
            FrameSetup(d);
            r.RenderJumpscare(ANIM_BONNIE, kScareT[k]);
            char nm[96];
            Snprintf(nm, sizeof(nm), "%s/f1_10_bonniekill_%d.ppm", d.out.c_str(), k);
            d.batch->WritePPM(nm);
        }

        freddy.currentRoom = keepF;
        chica.currentRoom  = keepC;
    }
    printf("[f1] frames written\n");
}

// ---------------- FNAF2 driver ----------------

// v2.117: the six-night smoke run — each night is simulated to its end
// (6 AM, a death or the 6 AM chain) and the outcome is printed. It is the
// end-to-end check that no night stalls or crashes.
static void RunFNaF2Nights(Driver& d) {
    FNaF2Game g;
    g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
    g.audio.unlockAch = 0;
    FNaF2Inputs in;
    for (int night = 1; night <= 6; ++night) {
        g.StartNight(night);
        int outcome = 0;           // 0 = 6 AM, 1 = death, 2 = stalled
        int ticks = 0;
        for (; ticks < 60 * 60 * 12; ++ticks) {     // 12 in-game hours
            g.Tick(1.0f / 60.0f, in);
            const int scr = (int)g.GetScreen();
            if (scr == (int)FNaF2Game::SCR_GAMEOVER) { outcome = 1; break; }
            if (scr == (int)FNaF2Game::SCR_STATIC || scr == (int)FNaF2Game::SCR_NEXTDAY) {
                outcome = 0; break;
            }
        }
        printf("[f2n] night %d: outcome=%d (%s) ticks=%d hour=%d\n", night, outcome,
               outcome == 0 ? "6AM" : (outcome == 1 ? "death" : "stalled"),
               ticks, (int)g.GetHour());
    }
    printf("[f2n] done\n");
}

static void RunFNaF2(Driver& d) {
    FNaF2Game g;
    g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
    g.audio.unlockAch = 0;
    FNaF2Render r;
    r.Init(d.pak, d.batch, d.text);

    g.ResetToTitle();
    FNaF2Inputs in; in.aPressed = true; g.Tick(1.0f, in); in.aPressed = false;
    for (int i = 0; i < 240; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderTitle(g, 0.5f);
    d.batch->WritePPM((d.out + "/f2_00_title.ppm").c_str());

    // v2.75: the FRESH-INSTALL boot flow — splash -> dream -> error. A fresh
    // game has cine == 0, so the splash advances into the DREAM (frame 13)
    // and the dream ends in the "error" text strip (frame 14). These are the
    // screens the user saw broken on the console.
    {
        FNaF2Game bg;
        bg.audio.play = 0; bg.audio.stop = 0; bg.audio.channelVolume = 0;
        bg.audio.unlockAch = 0;
        FNaF2Inputs bi;                       // no input: the splash waits
        FrameSetup(d);
        r.RenderDisclaimer(bg);
        d.batch->WritePPM((d.out + "/f2_0a_splash.ppm").c_str());
        for (int i = 0; i < 200; ++i) bg.Tick(1.0f/60.0f, bi);   // 3.3 s -> dream
        FrameSetup(d);
        r.RenderDream(bg, 1.0f);
        d.batch->WritePPM((d.out + "/f2_0b_dream.ppm").c_str());
        for (int i = 0; i < 60 * 34; ++i) bg.Tick(1.0f/60.0f, bi); // 33 s -> error
        FrameSetup(d);
        r.RenderError(false);
        d.batch->WritePPM((d.out + "/f2_0c_error.ppm").c_str());
    }

    // v2.76: the frame transition filmstrip — the same screen with the
    // black STDT/FADE overlay at 0 / 25 / 50 / 75 / 100 %. The F2 splash
    // fades OUT over 1010 ms (the dump's frame 0), so this is exactly what
    // the player sees between the splash and the title.
    {
        static const float kAlphas[5] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };
        for (int i = 0; i < 5; ++i) {
            FrameSetup(d);
            r.RenderDisclaimer(g);
            r.DrawFade(kAlphas[i]);
            char path[256];
            Snprintf(path, sizeof(path), "%s/f2_fade_%d.ppm", d.out.c_str(), i);
            d.batch->WritePPM(path);
        }
    }

    // new game -> the ad -> the card -> the office
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 120; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    r.RenderAd();
    d.batch->WritePPM((d.out + "/f2_01_ad.ppm").c_str());

    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 200; ++i) { g.Tick(1.0f/60.0f, in); }
    FrameSetup(d);
    printf("[dbg] f2 after-card hour=%d screen=%d\n", g.GetHour(), (int)g.GetScreen());
    r.RenderCard(g);
    d.batch->WritePPM((d.out + "/f2_02_card.ppm").c_str());

    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 600; ++i) { g.Tick(1.0f/60.0f, in); }   // the office run
    // v2.99: the monitor-DOWN office — the ctfak frame-runtime audit proved
    // img_218 ("Active 20", Mangle's cam-feed sprite) must NOT draw here
    // (dump group 372 hides it while viewing==0)
    FrameSetup(d);
    r.RenderOffice(g, 1.0f, 300.0f, 0);
    d.batch->WritePPM((d.out + "/f2_03_office_down.ppm").c_str());
    // v2.102: the pan extremes — the flip buttons are layer-4 (screen
    // fixed) objects, so they must stay put while the room scrolls.
    FrameSetup(d);
    r.RenderOffice(g, 1.0f, 0.0f, 0);
    d.batch->WritePPM((d.out + "/f2_03b_office_pan0.ppm").c_str());
    {
        // v2.102: the flashlight (LB) — the lit office scene is the same
        // panorama cell, so it has to scroll with the room too.
        FNaF2Inputs lit;
        lit.lightHeld = true;
        for (int i = 0; i < 20; ++i) g.Tick(1.0f/60.0f, lit);
        const int lsv = g.ComputeSceneValue();
        printf("[dbg] f2 lit scene=%d\n", lsv);
        FrameSetup(d);
        r.RenderOffice(g, 1.0f, 300.0f, lsv);
        d.batch->WritePPM((d.out + "/f2_03c_office_lit.ppm").c_str());
        // v2.163: the vent (hall) light — the dump's left-light scene row
        {
            FNaF2Inputs vl;
            vl.ventLightLHeld = true;
            for (int i = 0; i < 20; ++i) g.Tick(1.0f/60.0f, vl);
            const int vsv = g.ComputeSceneValue();
            printf("[dbg] f2 vent-light scene=%d\n", vsv);
            FrameSetup(d);
            r.RenderOffice(g, 1.0f, 300.0f, vsv);
            d.batch->WritePPM((d.out + "/f2_03g_office_vent.ppm").c_str());
        }
        for (int i = 0; i < 20; ++i) g.Tick(1.0f/60.0f, in);
    }
    // v2.112: the WORN mask — the dump's "mask come down" animation ends on
    // the full-screen img 88 (the old port drew the desk prop img 125).
    {
        FNaF2Inputs masked;
        masked.maskHeld = true;
        for (int i = 0; i < 120; ++i) g.Tick(1.0f/60.0f, masked);
        printf("[dbg] f2 mask state=%d\n", (int)g.GetMaskState());
        FrameSetup(d);
        r.RenderOffice(g, 1.0f, 300.0f, g.GetViewing() != 0 ? g.ComputeSceneValue() : 0);
        d.batch->WritePPM((d.out + "/f2_03d_mask.ppm").c_str());
        for (int i = 0; i < 60; ++i) g.Tick(1.0f/60.0f, in);
    }
    // v2.91: raise the monitor explicitly — the AD's auto-advance already
    // consumed the office A (screen=2 viewing=0 in the old log), so the
    // monitor shots below never fired. A toggles the monitor (TickOffice).
    if (g.GetViewing() == 0) {
        FNaF2Inputs up; up.aPressed = true;
        g.Tick(1.0f/60.0f, up);
        // v2.133: the monitor flip plays over the office before the feed
        FrameSetup(d);
        r.RenderOffice(g, 1.0f, 300.0f, 0);
        d.batch->WritePPM((d.out + "/f2_03e_flipup.ppm").c_str());
        for (int i = 0; i < 4; ++i) g.Tick(1.0f/60.0f, in);    // mid-flip
        FrameSetup(d);
        r.RenderOffice(g, 1.0f, 300.0f, 0);
        d.batch->WritePPM((d.out + "/f2_03f_flipup2.ppm").c_str());
        for (int i = 0; i < 90; ++i) g.Tick(1.0f/60.0f, in);    // past the flip
    }
    FrameSetup(d);
    const int sv = g.GetViewing() != 0 ? g.ComputeSceneValue() : 0;
    printf("[dbg] f2 office hour=%d night=%d screen=%d\n", g.GetHour(), g.GetNight(), (int)g.GetScreen());
    r.RenderOffice(g, 1.0f, 300.0f, sv);
    d.batch->WritePPM((d.out + "/f2_03_office.ppm").c_str());

    // v2.67 audit: the office run above already raised the monitor on its
    // A tap (the AD auto-advances on the 3.5 s timer, so the first office
    // A = raise). Walk RIGHT to cam 11 and shoot both — the CAM label
    // plates (imgs 19..30) + the cam-11 music-box set live here.
    if (g.GetViewing() != 0) {
        // recompute the scene AT the raise — sv above was taken with the
        // monitor still down (value 0 would pin the empty-feed fallback)
        FrameSetup(d);
        const int sv9 = g.ComputeSceneValue();
        // sinceSwitch >= 0.12 — past the switch-interference burst, so the
        // audit sees the settled feed, not the all-static frame
        r.RenderMonitor(g, 1.0f, 0.5f, 300.0f, sv9, sv9);
        d.batch->WritePPM((d.out + "/f2_04_monitor.ppm").c_str());
        {
            const int from = g.GetViewing();
            FNaF2Inputs ins;
            while (g.GetViewing() != 11) {                  // 9 -> 10 -> 11
                ins.rightPressed = true; g.Tick(1.0f/60.0f, ins);
                ins.rightPressed = false;
                for (int k = 0; k < 20; ++k) g.Tick(1.0f/60.0f, ins);
                if (g.GetViewing() == from) break;          // safety
            }
        }
        FrameSetup(d);
        const int sv11 = g.ComputeSceneValue();
        r.RenderMonitor(g, 1.2f, 0.5f, 300.0f, sv11, sv11);
        d.batch->WritePPM((d.out + "/f2_05_cam11.ppm").c_str());
    } else if (g.GetScreen() == 1) {
        printf("[f2] audit: screen=%d viewing=%d (the office audit path)\n",
               (int)g.GetScreen(), g.GetViewing());
    } else {
        // debugging the flow: record where we actually are
        printf("[f2] audit: screen=%d viewing=%d\n", (int)g.GetScreen(), g.GetViewing());
    }
    // v2.143: the Puppet cam flash (groups 609 + 365-371) — park Mangle on
    // cam 2, view it, and tick until the one-frame roll fires; the shot
    // must catch her feed under the Puppet's face blink
    {
        g.DebugPlaceChar(FNaF2Game::C_NEW_FOXY, FNaF2Game::R_CAM2);
        FNaF2Inputs view; view.rightPressed = false;
        // walk the monitor to cam 2 (from wherever it is)
        int guard = 0;
        while (g.GetViewing() != 2 && guard++ < 64) {
            FNaF2Inputs mv; mv.leftPressed = (g.GetViewing() > 2);
            mv.rightPressed = (g.GetViewing() < 2);
            g.Tick(1.0f/60.0f, mv);
            for (int k = 0; k < 12; ++k) g.Tick(1.0f/60.0f, view);
        }
        int fired = -1;
        for (int i = 0; i < 900 && fired < 0; ++i) {
            g.Tick(1.0f/60.0f, view);
            if (g.GetGlitchImg() > 0) fired = i;
        }
        printf("[f2] puppet flash fired at tick %d img=%d alpha=%.2f\n",
               fired, g.GetGlitchImg(), g.GetGlitchAlpha());
        FrameSetup(d);
        const int svF = g.ComputeSceneValue();
        r.RenderMonitor(g, 1.0f, 0.5f, 300.0f, svF, svF);
        d.batch->WritePPM((d.out + "/f2_06_puppetflash.ppm").c_str());
    }
    // v2.146: the 8-bit games with the dump's CRT overlay — the scanline
    // strips jump between the blip lines and re-roll their ink on the
    // frame's own timers
    {
        // SAVETHEM (the 8-bit hub, frame 19)
        g.DebugStartMinigame(1);
        FNaF2Inputs mgIn;
        for (int i = 0; i < 900; ++i) g.Tick(1.0f/60.0f, mgIn);
        FrameSetup(d);
        r.RenderEightBit(g);
        d.batch->WritePPM((d.out + "/f2_07_8bit_crt.ppm").c_str());
        // TAKE CAKE (frame 23)
        g.DebugStartMinigame(2);
        for (int i = 0; i < 900; ++i) g.Tick(1.0f/60.0f, mgIn);
        FrameSetup(d);
        r.RenderMinigame(g);
        d.batch->WritePPM((d.out + "/f2_08_mg_crt.ppm").c_str());
        // v2.147: the collision check - hold UP in TAKE CAKE and print
        // where the player stops: the dump's wall (img 400 at 458,171), not
        // the old plain rectangle clamp (py >= 150)
        g.DebugStartMinigame(2);
        FNaF2Inputs up; up.mgUp = true;
        for (int i = 0; i < 900; ++i) g.Tick(1.0f/60.0f, up);
        printf("[f2] mg2 hold-up stop: px=%d py=%d\n", (int)g.Mg().px, (int)g.Mg().py);
        g.DebugStartMinigame(2);
        FNaF2Inputs lf; lf.mgLeft = true;
        for (int i = 0; i < 900; ++i) g.Tick(1.0f/60.0f, lf);
        printf("[f2] mg2 hold-left stop: px=%d py=%d\n", (int)g.Mg().px, (int)g.Mg().py);
        g.DebugStartMinigame(2);
        FNaF2Inputs rt; rt.mgRight = true;
        for (int i = 0; i < 900; ++i) g.Tick(1.0f/60.0f, rt);
        printf("[f2] mg2 hold-right stop: px=%d py=%d\n", (int)g.Mg().px, (int)g.Mg().py);
        // SAVETHEM: the room exits must still be reachable with the probe
        // collision (the "leave" objects sit in the middle of the edges)
        g.DebugStartMinigame(1);
        FNaF2Inputs lf2; lf2.mgLeft = true;
        for (int i = 0; i < 900; ++i) g.Tick(1.0f/60.0f, lf2);
        printf("[f2] 8bit hold-left: px=%d h=%d v=%d\n", (int)g.Mg().px, (int)g.Mg().h, (int)g.Mg().v);
        // the doorway in the left wall is at the BOTTOM (the leave object
        // spans y 369..699, the wall 213..555) — so the player must line up
        // with it first, exactly like the original
        g.DebugStartMinigame(1);
        FNaF2Inputs dn; dn.mgDown = true;
        for (int i = 0; i < 600; ++i) g.Tick(1.0f/60.0f, dn);
        const i32 downY = g.Mg().py;
        for (int i = 0; i < 600; ++i) g.Tick(1.0f/60.0f, lf2);
        printf("[f2] 8bit down-then-left: py=%d px=%d h=%d\n", downY, (int)g.Mg().px, (int)g.Mg().h);
    }
    // the customize grid (the AI counters + arrows/mode row) — cleared
    // state draws or the night-6 path unlocks it; either way this is the
    // layout QA shot
    FrameSetup(d);
    r.RenderCustomize(g);
    d.batch->WritePPM((d.out + "/f2_06_customize.ppm").c_str());

    // all seven what-night cards (objInfo 45: night 1..7 -> cells
    // 429/430/431/436/437/426/425, each the baked "12:00 AM / Nst Night"
    // plate). Runs last — StartNight re-arms the office state.
    for (int n = 1; n <= 7; ++n) {
        char path[256];
        snprintf(path, sizeof path, "%s/f2_02_card_%d.ppm", d.out.c_str(), n);
        g.StartNight(n);
        FrameSetup(d);
        r.RenderCard(g);
        d.batch->WritePPM(path);
    }

    printf("[f2] frames written to %s\n", d.out.c_str());
}

// ------------------------------------------------------------
// the interactive "play" mode: drive the game from stdin
//   t N          advance N frames (60 = 1 s)
//   a b x y      tap (one-frame edge)
//   up down left right
//   hold KEY N   hold a key N frames (KEY = w|a|x|shift|up|down|left|right)
//   shot NAME    write out/NAME.png (PPM; convert after)
//   q            quit
// The same game objects the console build runs — this is the port's own
// frame loop, not an asset viewer.
// ------------------------------------------------------------

struct ISim3 {
    virtual ~ISim3() {}
    virtual void Tick1(const Keys& k) = 0;
    virtual void Render(f32 time) = 0;
};

struct SimF3 : ISim3 {
    FNaF3Game g; FNaF3Render r; f32 t;
    SimF3(Driver& d) : t(0.0f) {
        g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
        r.Init(d.pak, d.batch, d.text);
        g.ResetToTitle();
    }
    void Tick1(const Keys& k) {
        FNaF3Inputs in;
        in.aPressed = k.a; in.bPressed = k.b; in.xPressed = k.x; in.yPressed = k.x;
        in.upPressed = k.up; in.downPressed = k.down;
        in.leftPressed = k.left; in.rightPressed = k.right;
        in.lbPressed = k.lb;
        g.Tick(1.0f/60.0f, in);
        t += 1.0f/60.0f;
    }
    void Render(f32 time) { r.RenderTitle(g, time); }
};

struct SimF2 : ISim3 {
    FNaF2Game g; FNaF2Render r; f32 t; i32 sv;
    SimF2(Driver& d) : t(0.0f), sv(0) {
        g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
        g.audio.unlockAch = 0;
        r.Init(d.pak, d.batch, d.text);
        g.ResetToTitle();
    }
    void Tick1(const Keys& k) {
        FNaF2Inputs in;
        in.aPressed = k.a; in.bPressed = k.b;
        in.upPressed = k.up; in.downPressed = k.down;
        in.leftPressed = k.left; in.rightPressed = k.right;
        in.lightHeld = k.lb;          // Ctrl/LB = the flashlight
        in.maskHeld = k.b;            // RB = the mask (tap-b emulation)
        in.windHeld = k.x;            // X = wind the box
        in.ventLightLHeld = k.left;
        in.ventLightRHeld = k.right;
        in.lookDir = k.right ? 1.0f : (k.left ? -1.0f : 0.0f);
        g.Tick(1.0f/60.0f, in);
        t += 1.0f/60.0f;
        sv = g.ComputeSceneValue();
    }
    void Render(f32 time) {
        if ((int)g.GetScreen() == (int)FNaF2Game::SCR_OFFICE) {
            if (g.GetViewing() != 0) r.RenderMonitor(g, time, 0.0f, 300.0f, sv, sv);
            else                     r.RenderOffice(g, time, 300.0f, sv);
        } else if ((int)g.GetScreen() == (int)FNaF2Game::SCR_DISCLAIMER) {
            r.RenderDisclaimer(g);
        } else {
            r.RenderTitle(g, time);
        }
    }
};

struct SimF4 : ISim3 {
    FNaF4Game g; FNaF4Render r; f32 t;
    SimF4(Driver& d) : t(0.0f) {
        g.audio.play = 0; g.audio.stop = 0; g.audio.channelVolume = 0;
        r.Init(d.pak, d.batch, d.text);
        g.ResetToTitle();
    }
    void Tick1(const Keys& k) {
        FNaF4Inputs in;
        in.aPressed = k.a; in.bPressed = k.b;
        in.aHeld = k.w; in.xHeld = k.x;
        in.upPressed = k.up; in.downPressed = k.down;
        in.leftPressed = k.left; in.rightPressed = k.right;
        g.Tick(1.0f/60.0f, in);
        t += 1.0f/60.0f;
    }
    void Render(f32 time) {
        if ((int)g.GetScreen() == (int)FNaF4Game::SCR_BEDROOM) r.RenderBedroom(g, time, 138.0f);
        else if ((int)g.GetScreen() == (int)FNaF4Game::SCR_DISCLAIMER) r.RenderDisclaimer();
        else r.RenderTitle(g, time);
    }
};

static void RunInteractive(Driver& d, const char* game) {
    ISim3* sim = 0;
    if (strcmp(game, "fnaf3") == 0)      sim = new SimF3(d);
    else if (strcmp(game, "fnaf2") == 0) sim = new SimF2(d);
    else                                 sim = new SimF4(d);

    Keys held;
    printf("interactive: t N | a b x y | up down left right | hold KEY N | shot NAME | q\n");
    char line[256];
    while (fgets(line, sizeof(line), stdin)) {
        char cmd[64] = {0}, arg[64] = {0};
        int n = 0;
        sscanf(line, "%63s %63s %d", cmd, arg, &n);
        if (strcmp(cmd, "q") == 0) break;
        if (strcmp(cmd, "t") == 0 && n > 0) {
            Keys k;
            for (int i = 0; i < n; ++i) sim->Tick1(k);
            printf("[%s] +%d frames\n", game, n);
        } else if (strcmp(cmd, "shot") == 0 && arg[0]) {
            FrameSetup(d);
            sim->Render(1.0f);
            d.batch->WritePPM((d.out + "/" + arg + ".ppm").c_str());
            printf("shot %s\n", arg);
        } else if (strcmp(cmd, "hold") == 0 && n > 0) {
            Keys k;
            if (strcmp(arg, "w") == 0) k.w = true;
            if (strcmp(arg, "a") == 0) k.a = true;
            if (strcmp(arg, "x") == 0) k.x = true;
            if (strcmp(arg, "up") == 0) k.up = true;
            if (strcmp(arg, "down") == 0) k.down = true;
            if (strcmp(arg, "left") == 0) k.left = true;
            if (strcmp(arg, "right") == 0) k.right = true;
            for (int i = 0; i < n; ++i) sim->Tick1(k);
            printf("[%s] hold %s %d\n", game, arg, n);
        } else {
            Keys k;
            if (strcmp(cmd, "a") == 0) k.a = true;
            if (strcmp(cmd, "b") == 0) k.b = true;
            if (strcmp(cmd, "x") == 0) k.x = true;
            if (strcmp(cmd, "y") == 0) k.x = true;
            if (strcmp(cmd, "up") == 0) k.up = true;
            if (strcmp(cmd, "down") == 0) k.down = true;
            if (strcmp(cmd, "left") == 0) k.left = true;
            if (strcmp(cmd, "right") == 0) k.right = true;
            sim->Tick1(k);
        }
        (void)held;
    }
    delete sim;
}

// ---------------- SL driver ----------------
// The SL game runs its own room flow; the sweep hops rooms through the
// public GoTo router (the same counter the gameplay arms) and captures.

static void RunSL(Driver& d) {
    SLGame g;
    SLRender r;
    r.Init(d.pak, d.batch, d.text);
    SLInputs in;

    g.ResetToTitle();
    for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderWarning(g);
    d.batch->WritePPM((d.out + "/sl_00_warning.ppm").c_str());

    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 90; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderTitle(g, 0.5f);
    d.batch->WritePPM((d.out + "/sl_01_title.ppm").c_str());

    // new game -> the elevator ride
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 60; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderElevator(g, 1.0f);
    d.batch->WritePPM((d.out + "/sl_02_elevator.ppm").c_str());

    // arrive -> hub (the A beats the arrival/doors)
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 180; ++i) g.Tick(1.0f/60.0f, in);
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 180; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderHub(g);
    d.batch->WritePPM((d.out + "/sl_03_hub.ppm").c_str());

    // hop the rooms via the router (GoTo public — the gameplay's own arm)
    static const struct { const char* name; int code; } kRooms[] = {
        { "sl_04_ballora", 7 }, { "sl_05_funtime", 10 }, { "sl_06_breaker", 11 },
        { "sl_07_scooping", 13 }, { "sl_08_baby", 12 }
    };
    for (size_t i = 0; i < sizeof(kRooms)/sizeof(kRooms[0]); ++i) {
        g.GoTo(kRooms[i].code);
        for (int s = 0; s < 30; ++s) g.Tick(1.0f/60.0f, in);   // the 200 ms eat + fade
        for (int s = 0; s < 60; ++s) g.Tick(1.0f/60.0f, in);
        FrameSetup(d);
        switch (g.GetScreen()) {
            case SLGame::SCR_BALLORA:  r.RenderBallora(g, 2.0f); break;
            case SLGame::SCR_FUNTIME:  r.RenderFuntime(g, 2.0f); break;
            case SLGame::SCR_BREAKER:  r.RenderBreaker(g); break;
            case SLGame::SCR_SCOOPING: r.RenderChain(g); break;
            case SLGame::SCR_BABY:     r.RenderBaby(g); break;
            default:                   r.RenderHold("?"); break;
        }
        d.batch->WritePPM((d.out + "/" + kRooms[i].name + ".ppm").c_str());
    }
    // v2.73: the rebind captures (composition checks; the renderers read the
    // game only for values these screens ignore)
    FrameSetup(d); r.RenderWinNight(g);
    d.batch->WritePPM((d.out + "/sl_09_winnight.ppm").c_str());
    FrameSetup(d); r.RenderDeath(g, 1.0f);
    d.batch->WritePPM((d.out + "/sl_10_death.ppm").c_str());
    FrameSetup(d); r.RenderPS(g);
    d.batch->WritePPM((d.out + "/sl_11_ps.ppm").c_str());

    // v2.155 audit: the wave-2 frames (the Night-4 cutscene, the 8-bit
    // Baby Game, the Final Encounter, the custom night and its levels) —
    // captured straight off the screen list so they can be compared with
    // the ctfak frame replays.
    //
    // v2.161: the settle time is per screen — the dump's fades decide
    // when a screen shows its art (the intro card's black cover clears
    // at 3 s, the 8-bit game's flash dies after 51 frames).
    {
        static const struct { const char* name; int scr; int settle; } kWave[] = {
            { "sl_w1_cutn4",   SLGame::SCR_CUTN4,      30 },
            { "sl_w2_intro4",  SLGame::SCR_INTRO4,    210 },  // the cover clears at 3 s
            { "sl_w3_baby8",   SLGame::SCR_GAME8BIT,  120 },  // the flash dies at 51 frames
            { "sl_w4_final",   SLGame::SCR_FINAL,      30 },
            { "sl_w5_custmenu",SLGame::SCR_CUSTMENU,   30 },
            { "sl_w6_custwait",SLGame::SCR_CUSTWAIT,   30 },
            { "sl_w7_custlevel",SLGame::SCR_CUSTLEVEL, 30 },
            { "sl_w8_custwin", SLGame::SCR_CUSTWIN,    30 },
            { "sl_w9_cust8",   SLGame::SCR_CUST8BIT,   30 },
            { "sl_w10_finalcs",SLGame::SCR_FINALCS,    30 },
        };
        for (size_t i = 0; i < sizeof(kWave)/sizeof(kWave[0]); ++i) {
            g.DebugJump(kWave[i].scr);
            for (int s = 0; s < kWave[i].settle; ++s) g.Tick(1.0f/60.0f, in);
            FrameSetup(d);
            r.RenderWave2(g);
            d.batch->WritePPM((d.out + "/" + kWave[i].name + ".ppm").c_str());
        }
    }
    printf("[sl] frames written to %s\n", d.out.c_str());
}

// ---------------- FNAF World driver (v2.91) ----------------
// The v2.91 game+render pair: splash -> title (the BLEND slide-ins) ->
// the overworld (the generated 2207-instance map + Freddy walk) -> the
// battle placeholder. The same classes the module runs.

static void RunFNaFWorld(Driver& d) {
    FNaFWorldGame g;
    FNaFWorldRender r;
    r.Init(d.pak, d.batch, d.text);

    FNaFWorldInputs in;
    g.ResetToTitle();

    // the splash (3 s) — settled
    for (int i = 0; i < 90; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderSplash();
    d.batch->WritePPM((d.out + "/fw_00_splash.ppm").c_str());

    // A -> the title; run the slide-ins to their landing (3/3/2 s BLEND)
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 260; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderTitle(g, 5.0f);
    d.batch->WritePPM((d.out + "/fw_01_title.ppm").c_str());

    // A on START -> the exe's file setup (frame 3): stage 0 slots, stage 1
    // new/continue, stage 2 the YES/NO confirm
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 90; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderFileSetup(g);
    d.batch->WritePPM((d.out + "/fw_01b_filesetup0.ppm").c_str());
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 10; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderFileSetup(g);
    d.batch->WritePPM((d.out + "/fw_01c_filesetup1.ppm").c_str());
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 10; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderFileSetup(g);
    d.batch->WritePPM((d.out + "/fw_01d_filesetup2.ppm").c_str());

    // YES -> the overworld; settle, then walk right and up a stretch
    // so the second shot shows the camera moved off spawn
    in.aPressed = true; g.Tick(1.0f/60.0f, in); in.aPressed = false;
    for (int i = 0; i < 120; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderWorld(g);
    d.batch->WritePPM((d.out + "/fw_02_world_spawn.ppm").c_str());

    {
        FNaFWorldInputs mv;
        mv.lookDir = 1.0f; mv.lookDirY = 0.6f;      // right + up walk
        for (int i = 0; i < 240; ++i) g.Tick(1.0f/60.0f, mv);   // 4 s of walk
        FrameSetup(d); r.RenderWorld(g);
        d.batch->WritePPM((d.out + "/fw_03_world_walk.ppm").c_str());
        printf("[fw] after walk: freddy (%.2f, %.2f) area %d\n",
               g.GetFreddyX(), g.GetFreddyY(), g.GetAreaId());
    }

    // Y = the battle-test key -> the battle screen (the placeholder card)
    {
        FNaFWorldInputs bt;
        bt.yPressed = true;
        g.Tick(1.0f/60.0f, bt);
        for (int i = 0; i < 60; ++i) g.Tick(1.0f/60.0f, in);   // past the fade
        FrameSetup(d); r.RenderBattle(g);
        d.batch->WritePPM((d.out + "/fw_04_battle.ppm").c_str());
    }

    // v2.109: the Freddy in Space 1 minigame inside FNaF World
    g.StartInSpaceTitle();
    for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderInSpaceTitle(g, 0.0f);
    d.batch->WritePPM((d.out + "/fw_10_inspace_title.ppm").c_str());
    g.StartInSpace();
    for (int i = 0; i < 30; ++i) g.Tick(1.0f/60.0f, in);
    FrameSetup(d); r.RenderInSpace(g, 0.0f);
    d.batch->WritePPM((d.out + "/fw_11_inspace.ppm").c_str());

    printf("[fw] frames written to %s\n", d.out.c_str());
}

// ------------------------------------------------------------

int main(int argc, char** argv) {
    if (argc < 4) {
        printf("usage: %s fnaf2|fnaf3|fnaf4 <bmp_cache_dir> <out_dir> [--pak file.pak]\n", argv[0]);
        printf("       --pak: load textures from the real pak (console-identical) "
               "instead of the dump PNGs\n");
        return 1;
    }
    PakLoader pak;
    // argv[2] = the dump's Images/ (PNG source); the BMP cache lands under
    // <out>/cache/<game>/ (v2.66: PER GAME — the handle numbers collide
    // across games, img_5 of one game must not serve another) and converts
    // lazily on first use (the SL pak is 5260 imgs)
    {
        std::string mk = "mkdir -p '" + std::string(argv[3]) + "/cache/" + argv[1] + "'";
        if (system(mk.c_str()) != 0) { /* best effort */ }
    }
    pak.SetImagesDir(std::string(argv[3]) + "/cache/" + argv[1]);
    pak.SetPngSourceDir(argv[2]);
    // --pak <file>: textures come from the real pak instead of the dump
    // PNGs — the same bytes and decode math the console runs (v2.71)
    for (int i = 4; i + 1 < argc; ++i)
        if (strcmp(argv[i], "--pak") == 0) pak.SetPakFile(argv[i + 1]);
    SpriteBatch batch;
    TextRenderer text;
    static u8 whiteBlob[4 * 4] = { 255, 255, 255, 255 };  // the solid white tex
    OffTex white; white.px = whiteBlob; white.w = 1; white.h = 1;
    text.BindBatch(&batch, &white);

    Driver d;
    d.batch = &batch; d.text = &text; d.pak = &pak;
    d.out = argv[3]; d.t = 0;

    if (argc >= 5 && strcmp(argv[4], "play") == 0) {
        RunInteractive(d, argv[1]);
        return 0;
    }
    if (strcmp(argv[1], "fnaf3") == 0)      RunFNaF3(d);
    else if (strcmp(argv[1], "fnaf3nights") == 0) RunFNaF3Nights(d);
    else if (strcmp(argv[1], "fnaf4") == 0) RunFNaF4(d);
    else if (strcmp(argv[1], "fnaf4nights") == 0) RunFNaF4Nights(d);
    else if (strcmp(argv[1], "fnaf2") == 0) RunFNaF2(d);
    else if (strcmp(argv[1], "fnaf2nights") == 0) RunFNaF2Nights(d);
    else if (strcmp(argv[1], "fnaf1") == 0) RunFNaF1(d);
    else if (strcmp(argv[1], "sl") == 0)    RunSL(d);
    else if (strcmp(argv[1], "fw") == 0)    RunFNaFWorld(d);
    else if (strcmp(argv[1], "fury") == 0)  RunFuryRage(d);
    else if (strcmp(argv[1], "fis2") == 0)  RunFIS2(d);
    else { printf("unknown game\n"); return 1; }
    return 0;
}
