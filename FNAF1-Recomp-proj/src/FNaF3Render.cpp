/**
 * FNaF3Render.cpp: v2.61 — the FNAF3 renderer (title + the night loop).
 * Dump data: frame 1 "title" + frame 3 "Frame 1" placement tables and the
 * office-frame object set. Feed/monitor composition note: the dump's cam
 * feed values are prop overlays (the room feeds were not dumped as whole
 * frames), so the feed draws the base "camera screen" (img 104) with
 * img 206 standing in for "Springtrap is here" — labeled DEVIATION until
 * the per-cam pose art lands.
 */

#include "FNaF3Render.h"
#include "FNaF3Scares.h"
#include "FNaF3Office.h"
#include "FNaF3Game.h"
#include "FNaF3Arcade.h"   // v2.151: the generated arcade board instances
#include "PakLoader.h"
#include "SpriteBatch.h"
#include "TextRenderer.h"
#include "XdkCompat.h"
#include <cstdio>

namespace fnaf {

// v2.104: the original window is 1024x768 (4:3) — the Xbox 360 pillarboxes
// it in 1280x720 (160 px bars). The port used to full-stretch it (X 1.25 /
// Y 0.9375), which made every sprite 33% too wide (the camera menu looked
// "crooked"). Uniform scale + bars restores the original proportions.
static const f32 kScale = 720.0f / 768.0f;                        // 0.9375
static const f32 kOffsetX = (1280.0f - 1024.0f * kScale) * 0.5f;   // 160
// the perspective pass warps the CAPTURE in screen space, so the room has
// to fill the whole capture while it is drawn; the bars are painted after.
static const f32 kStretchX = 1280.0f / 1024.0f;                    // 1.25
static bool s_rawCapture = false;

// v2.104: the 4:3 pillarbox bars — the original window is 1024x768, so
// the Xbox 360 shows black bars on the sides.
void FNaF3Render::DrawBars() {
    if (!m_batch) return;
    m_batch->DrawSolid(0.0f, 0.0f, kOffsetX, 720.0f, 0xFF000000u);
    m_batch->DrawSolid(1280.0f - kOffsetX, 0.0f, kOffsetX, 720.0f, 0xFF000000u);
}

void FNaF3Render::Init(PakLoader* pak, SpriteBatch* batch, TextRenderer* text) {
    m_pak = pak; m_batch = batch; m_text = text;
}

void FNaF3Render::Draw(int handle, float fx, float fy, float fw, float fh, u32 color) {
    char name[32];
    Snprintf(name, sizeof(name), "img_%d", handle);
    PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
    if (!t || !t->texture || !m_batch) return;
    // v2.72: clamp UVs to the ORIGINAL size — pak textures are GPU-padded to
    // 32px-aligned dims and the padding rows decode to junk; plain 0..1
    // sampling pulled that junk into the quad (F2 title "Continue" syndrome).
    const f32 u1 = t->alignedWidth  ? (f32)t->origWidth  / (f32)t->alignedWidth  : 1.0f;
    const f32 v1 = t->alignedHeight ? (f32)t->origHeight / (f32)t->alignedHeight : 1.0f;
    if (s_rawCapture)
        m_batch->Draw(t->texture, fx * kStretchX, fy * kScale,
                      fw * kStretchX, fh * kScale, 0.0f, 0.0f, u1, v1, color);
    else
        m_batch->Draw(t->texture, (fx * kScale + kOffsetX), (fy * kScale),
                      (fw * kScale), (fh * kScale), 0.0f, 0.0f, u1, v1, color);
}

// v2.67: native-size draw (the pak cells carry their own dimensions)
void FNaF3Render::DrawNat(int handle, float fx, float fy, u32 color) {
    char name[32];
    Snprintf(name, sizeof(name), "img_%d", handle);
    PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
    if (!t || !t->texture || !m_batch) return;
    const f32 u1 = t->alignedWidth  ? (f32)t->origWidth  / (f32)t->alignedWidth  : 1.0f;
    const f32 v1 = t->alignedHeight ? (f32)t->origHeight / (f32)t->alignedHeight : 1.0f;
    if (s_rawCapture)
        m_batch->Draw(t->texture, fx * kStretchX, fy * kScale,
                      (f32)t->origWidth * kStretchX, (f32)t->origHeight * kScale,
                      0.0f, 0.0f, u1, v1, color);
    else
        m_batch->Draw(t->texture, (fx * kScale + kOffsetX), (fy * kScale),
                      (f32)t->origWidth * kScale, (f32)t->origHeight * kScale,
                      0.0f, 0.0f, u1, v1, color);
}

// v2.67: Clickteam counter from its CNTR glyph list (alphabet 0-9-+.e);
// v2.69 anchor fix: the instance point is the string's BOTTOM-RIGHT corner,
// digit rows butt-join +1px leftwards — proven on frame_3's HUD cluster
// (the "AM text" plate @(980,49) pairs with the hour counter @(968,65),
// the "Night" plate @(914,14) with the night counter @(1002,32)).
void FNaF3Render::DrawCounterNat(int value, const int* strip, float fx, float fy,
                                 u32 color) {
    char digits[12];
    Snprintf(digits, sizeof(digits), "%d", value < 0 ? 0 : value);
    f32 total = -1.0f;
    for (const char* c = digits; *c; ++c) {
        char name[32];
        Snprintf(name, sizeof(name), "img_%d", strip[*c - '0']);
        PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
        if (!t || !t->texture || !m_batch) return;
        total += (f32)t->origWidth + 1.0f;
    }
    f32 x = fx - total;
    for (const char* c = digits; *c; ++c) {
        const int h = strip[*c - '0'];
        char name[32];
        Snprintf(name, sizeof(name), "img_%d", h);
        PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
        const f32 u1 = t->alignedWidth  ? (f32)t->origWidth  / (f32)t->alignedWidth  : 1.0f;
        const f32 v1 = t->alignedHeight ? (f32)t->origHeight / (f32)t->alignedHeight : 1.0f;
        m_batch->Draw(t->texture, (x * kScale + kOffsetX), ((fy - (f32)t->origHeight) * kScale),
                      (f32)t->origWidth * kScale, (f32)t->origHeight * kScale,
                      0.0f, 0.0f, u1, v1, color);
        x += (f32)t->origWidth + 1.0f;
    }
}

void FNaF3Render::DrawWorld(int handle, float wx, float wy, float fw, float fh,
                            float pan, u32 color) {
    // v2.183: the X scale follows the projection, not the fixed kScale —
    // in the capture (layer 0) and on the layer-4 overlay drawn on the
    // same world projection, a world unit is kStretchX px wide.
    const f32 kScaleW = s_rawCapture ? kStretchX : kScale;
    const f32 sx = s_rawCapture ? ((wx - pan) * kStretchX)
                                : ((wx - pan) * kScale + kOffsetX);
    if (sx >= 1280.0f || sx + (fw * kScaleW) <= 0.0f) return;
    char name[32];
    Snprintf(name, sizeof(name), "img_%d", handle);
    PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
    if (!t || !t->texture || !m_batch) return;
    const f32 u1 = t->alignedWidth  ? (f32)t->origWidth  / (f32)t->alignedWidth  : 1.0f;
    const f32 v1 = t->alignedHeight ? (f32)t->origHeight / (f32)t->alignedHeight : 1.0f;
    m_batch->Draw(t->texture, sx, (wy * kScale), (fw * kScaleW), (fh * kScale),
                  0.0f, 0.0f, u1, v1, color);
}

int FNaF3Render::StaticFrame(f32 time) const {
    static const int kFrames[6] = { 37, 620, 33, 34, 35, 36 };
    const f32 period = 100.0f / 99.0f / 60.0f;
    return kFrames[(int)(time / period) % 6];
}

// ---- title (frame 1 "title", 1024x768) --------------------------------

void FNaF3Render::RenderDisclaimer() {
    // frame 0: the dump's legal splash = ONE centered banner (Backdrop
    // img 329, 477x90 at (292,308)); its String child sits off-screen in
    // the export and is never moved (the old paragraphs were invented).
    Draw(329, 292.0f, 308.0f, 477.0f, 90.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF3Render::RenderTitle(const FNaF3Game& game, f32 time) {
    if (!m_batch || !m_pak) return;
    const i32 optionSelected = game.GetOptionSelected();

    // The scene is ALWAYS visible (bg img_862 + menu); the static appears
    // only as short glitch bursts (the dump has a burst timer on the
    // static object, groups 72/73 — roll every 40 s, ticks down; here a
    // ~0.1 s burst per 1.6 s slot approximates the flicker).
    Draw(862, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    Draw(592,  97.0f, 428.0f, 215.0f,  49.0f, 0xFFFFFFFF);  // "new game"
    Draw(301,  97.0f, 500.0f, 243.0f,  49.0f, 0xFFFFFFFF);  // "load game"
    // dump names objInfo 20 "6th night" (625) and objInfo 27 "custom night"
    // (826): BOTH hide while ini beatgame==0 (groups 44/45) — the nightmare
    // row and the extras row unlock together after night 5, like the
    // shipped game. (v2.71: was drawn unconditionally.)
    if (game.IsBeat5()) {
        Draw(625,  97.0f, 572.0f, 257.0f,  49.0f, 0xFFFFFFFF);  // nightmare
        Draw(826,  96.0f, 641.0f, 145.0f,  49.0f, 0xFFFFFFFF);  // extras
    }
    // the selector (img 833) rides the selected row (row pitch 72)
    {
        static const f32 kRowY[4] = { 429.0f, 501.0f, 573.0f, 642.0f };
        Draw(833,  38.0f, kRowY[optionSelected & 3],  34.0f,  49.0f, 0xFFFFFFFF);
    }

    // v2.71 sweep: the title art the dump shows but the port never drew —
    // the fade-line rules (img 1043/1061, 1024x30 at the dump's own y
    // rows), the footer rows (1021@(376,734), 849@(833,731), version art
    // 160@(916,706)) and the four progress stars (objInfo 21/22/36/51 =
    // img 840, 56x53; title init grp 27 reads the ini: beatgame/beat6/
    // goodend/4thstar). The demo ribbon (630) and the parked off-frame
    // pieces stay out — demo-only art is out of scope per the project.
    {
        static const f32 kRuleY[9] = { 64, 112, 158, 202, 246, 436, 508, 577, 646 };
        for (int i = 0; i < 9; ++i) DrawNat(1043, 0.0f, kRuleY[i], 0xFFFFFFFF);
    }
    DrawNat(1061, -1.0f, 690.0f, 0xFFFFFFFF);
    DrawNat(1061, -1.0f, 725.0f, 0xFFFFFFFF);
    DrawNat(1021, 376.0f, 734.0f, 0xFFFFFFFF);
    DrawNat(849, 833.0f, 731.0f, 0xFFFFFFFF);
    DrawNat(160, 916.0f, 706.0f, 0xFFFFFFFF);
    if (game.IsBeat5())      DrawNat(840, 155.0f,  58.0f, 0xFFFFFFFF);
    if (game.IsBeat6())      DrawNat(840, 232.0f,  58.0f, 0xFFFFFFFF);
    if (game.IsGoodEnd())    DrawNat(840, 193.0f, 108.0f, 0xFFFFFFFF);
    if (game.IsFourthStar()) DrawNat(840, 270.0f, 108.0f, 0xFFFFFFFF);

    // The scene is ALWAYS visible (bg img_862 + menu). The "static" obj is
    // dump-exact (v2.72 ms verdict, docs/TIMERS_CFT.md): group 72 re-fires
    // every 2000 ms setting alterable[1] := 25 + Random(3); group 73 decrements
    // it by 2 EVERY FRAME while > 0 and the object shows while > 0 — a
    // ~0.22 s burst every 2 s. Group 1 re-rolls the alpha coefficient :=
    // 200 + Random(100) every 40 ms (a faint 25 Hz shimmer during the burst;
    // coeff > 255 clamps to invisible). (The old ~8%-of-1.6 s OPAQUE flash
    // was a /50-annotation-era approximation.)
    {
        const int slot = (int)(time / 2.0f);
        u32 h = (u32)slot * 2654435761u + 3u;
        h ^= h >> 13;  h *= 3266489917u;  h ^= h >> 16;
        const int burstFrames = (25 + (int)(h % 3u) + 1) / 2;   // 25+R(3), step 2/frame
        const f32 elapsed = time - (f32)slot * 2.0f;
        if (elapsed < (f32)burstFrames / 60.0f) {
            u32 ha = (u32)(int)(time / 0.040f) * 2654435761u + 5u;
            ha ^= ha >> 13;  ha *= 3266489917u;  ha ^= ha >> 16;
            const int coeff = 200 + (int)(ha % 100u);           // 200..299
            const u32 a = (coeff < 255) ? (u32)(255 - coeff) : 0u;
            Draw(StaticFrame(time), 0.0f, 0.0f, 1024.0f, 768.0f, (a << 24) | 0x00FFFFFFu);
        }
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- the between-night cards ------------------------------------------

void FNaF3Render::RenderNightStart(i32 night, f32 t) {
    // frame 2 "what day" — the FULL composition per the layout (v2.71, the
    // port used to draw only the plate and the card read "not centered"):
    // the fullscreen "blip flash" bands (objInfo 53, frames [869,863,871,
    // 865,866,867,868] at speed 75 -> 45 fps at 60 Hz), then the two "fade
    // line" bars (img 1126,
    // 1024x30 at (0,319) and (0,391)), then the per-night plate ON TOP
    // (Active 55: dirs 0,12..17 -> imgs 1098,837,838,842,843,844,430 = night
    // 1..7 like the act #17 block, 201x104 hotspot-centered at (512,374) ->
    // (412,322)). The plate draws LAST: its alpha rows sit at local 0-29 and
    // 74-103 (= frame 322-351 and 396-425) — exactly where the two 30-px
    // bars land, so in the shipped game the text rides OVER the bars (the
    // layout table is objInfo-sorted, not the runtime z-order — the dump's
    // own replay draws it slivered; we follow the shipped visual and say so).
    static const i32 kBlip[7] = { 869, 863, 871, 865, 866, 867, 868 };
    static const i32 kPlate[7] = { 1098, 837, 838, 842, 843, 844, 430 };
    Draw(kBlip[((int)(t * 45.0f)) % 7], 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    DrawNat(1126, 0.0f, 319.0f, 0xFFFFFFFF);
    DrawNat(1126, 0.0f, 391.0f, 0xFFFFFFFF);
    const i32 img = kPlate[night < 1 ? 0 : (night > 7 ? 6 : night - 1)];
    Draw(img, 412.0f, 322.0f, 201.0f, 104.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF3Render::RenderStatic6() {
    // v2.151: the dump's frame 4 "static" is the DEATH screen (the jumpscare
    // -> frame 4 -> frame 6 "gameover" after 5 s), and its content is just
    // the static cycle + the white flash — the old build drew a "6 AM"
    // caption out of images (306/246) that NO FNAF3 object uses (they are
    // leftovers in the image bank). The real renderer is RenderStaticDeath;
    // this stays as the same screen for the harness.
    RenderStaticDeath();
}

void FNaF3Render::RenderNextDay(i32 night) {
    // frame 5 "next day": the dump's own set — the green scan band
    // (img 1136, 1024x30 at top), the "5:59" clock plate (obj "5", img
    // 1129, 341x72 at (359,341)) and the confetti rows (img 501) that rain
    // while the crowd cheers; no text of ours (the old caption invented).
    (void)night;
    DrawNat(1136, 0.0f, 0.0f, 0xFFFFFFFF);
    DrawNat(1129, 359.0f, 341.0f, 0xFFFFFFFF);
    {
        static const f32 kConfY[6] = { 317.0f, 335.0f, 355.0f, 378.0f, 392.0f, 411.0f };
        for (int i = 0; i < 6; ++i)
            DrawNat(501, (f32)((i % 3) * 341), kConfY[i], 0xFFFFFFFF);
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- office (frame 3 "Frame 1", 200x768, pan window) ------------------

void FNaF3Render::RenderOffice(const FNaF3Game& game, f32 time) {
    if (!m_batch || !m_pak) return;
    const f32 pan = game.GetPan();

    // v2.66: the dump's OWN perspective (frame 3, "Perspective" obj 60 at
    // (-8,-8): object 1048x790, EDATA zoom=150 curve=4) wraps the office
    // layer — the mild bend FNAF3's office really has.
    s_rawCapture = true;                    // the warp samples the capture
    m_batch->BeginSceneCapture(0xFF000000); // in screen space

    // the office "foreground" states (dump objInfo 123: anim 0 = 203 normal,
    // anim 12 = 204 — the VENT-ERROR variant; groups 337/338/344 switch it
    // while the vent meter is <= -10, flickering under the hallucinations).
    // v2.66: the frame's BACKDROP (img 205, 2000x768 @0,0) draws FIRST —
    // 203/204 carry the transparent holes (the window, the wall gaps) and
    // the original shows the back layer through them (the "transparent"
    // blackness in the sweep frames was this missing backdrop).
    DrawWorld(205, 0.0f, 0.0f, 2000.0f, 768.0f, pan, 0xFFFFFFFF);
    const bool ventError = game.GetVentMeter() <= -10;
    if (ventError) {
        // the error state: the 204 foreground at the dump's alpha coefficient
        // 50 (group 346 sets it during the hallucination window)
        DrawWorld(203, 0.0f, 0.0f, 2000.0f, 768.0f, pan, 0xFFFFFFFF);
        u32 a = 200u;
        if (game.IsHallucinating())
            a = 120u + ((u32)((int)(time * 9.0f)) % 80u);
        DrawWorld(204, 0.0f, 0.0f, 2000.0f, 768.0f, pan, (a << 24) | 0xFFFFFFFFu);
    } else {
        DrawWorld(203, 0.0f, 0.0f, 2000.0f, 768.0f, pan, 0xFFFFFFFF);
    }

    // v2.74: the Halloween dressing (the dump's frame 3 group 771: the
    // "lights" obj 259 = img 55 @ (0,0) 2000x216, layer 1, and the desk
    // jack-o-lantern obj 258 = imgs 54/157/45/47/48/50/51 @ (1632,461)
    // 147x155, layer 1, anim speed 25 -> 15 fps at 60 Hz).
    if (game.IsHalloween()) {
        DrawWorld(55, 0.0f, 0.0f, 2000.0f, 216.0f, pan, 0xFFFFFFFF);
        static const int kJack[7] = { 54, 157, 45, 47, 48, 50, 51 };
        DrawWorld(kJack[(int)(time * 15.0f) % 7], 1632.0f, 461.0f, 147.0f, 155.0f,
                   pan, 0xFFFFFFFF);
    }

    // v2.102: Shadow Freddy in the office (the dump's 'shadow freddy'
    // obj 217 = img 290 @ left -1, top 226, layer 1 — the silhouette that
    // stands in the office's left darkness when its roll hits 1)
    if (game.IsShadowFreddy())
        DrawWorld(290, -1.0f, 226.0f, 273.0f, 545.0f, pan, 0xFFFFFFFF);

    // Springtrap at the office window (img 206) — the stage-4 scare pose.
    // v2.119: the dump's "inwindow" (objInfo 125): the instance (1476,414)
    // minus the hotspot (149,357) -> the draw origin (1327,57). It sits on
    // the RIGHT of the 2000-px panorama, so it comes into view when the
    // camera pans right (the dump's scroll range is 512..1488 = the view's
    // left edge 0..976 in the port's convention).
    if (game.GetSpringtrapRoom() == FNaF3Game::R3_ST4)
        DrawWorld(206, 1327.0f, 57.0f, 299.0f, 715.0f, pan, 0xFFFFFFFF);

    // the hall dash (img 207) — sweeps right-to-left while the timer runs
    // v2.123: the dash is the dump's 16-cell animation (speed 50 -> 30 fps)
    // at the anchor's point - the Foxy's positions are baked into the cells.
    if (game.GetRunPastT() > 0.0f) {
        const f32 elapsed = 0.6f - game.GetRunPastT();
        int fi = (int)(elapsed * RunPastA0Fps);
        if (fi < 0) fi = 0;
        if (fi >= RunPastA0Count) fi = RunPastA0Count - 1;
        const FNaF3OfficeCell& c = RunPastA0[fi];
        DrawWorld(c.img, (f32)c.left, (f32)c.top, (f32)c.w, (f32)c.h, pan, 0xFFFFFFFF);
    }

    // he is INSIDE (the GOT YOU markers): the head over the doorway.
    // v2.119: the dump's "head" (objInfo 132): the instance (128,292) minus
    // the hotspot (-3,110) -> (131,182) — the LEFT side of the panorama
    // (it comes into view when the camera pans left).
    if (game.GetSpringtrapRoom() == FNaF3Game::R3_GY ||
        game.GetSpringtrapRoom() == FNaF3Game::R3_GY2)
        DrawWorld(529, 131.0f, 182.0f, 164.0f, 220.0f, pan, 0xFFFFFFFF);

    // Phantom Foxy in the office (img 302; DEVIATION: fixed spot)
    // v2.123: the office sprites come from the generated table now. Per the
    // dump their MOTION lives in the animation cells, not in a position
    // action, and their origins are the parent anchor's point minus the
    // cell's hotspot: "foxy" is a child of the anchor (objInfo 65) at
    // (1284,450) -> (1128,-258); "chica 2" -> (1486,564); "run past" and
    // "fwalk" are children of "inwindow" (1476,414) -> (1351,-353) and
    // (1476,414). The old build placed them by eye.
    if (game.GetPhFoxy() != 0) {
        const FNaF3OfficeCell& c = FoxyA0[0];
        DrawWorld(c.img, (f32)c.left, (f32)c.top, (f32)c.w, (f32)c.h, pan, 0xFFFFFFFF);
    }
    // v2.123: the phantom scare animations (the dump's animation 12 on the
    // same objects): the foxy 13 cells @ 24 fps, chica 15 @ 36 fps, the
    // Golden Freddy walk 11 @ 24 fps.
    if (game.GetPhFoxyScareT() > 0.0f) {
        const f32 elapsed = 0.6f - game.GetPhFoxyScareT();
        int fi = (int)(elapsed * FoxyA12Fps);
        if (fi < 0) fi = 0;
        if (fi >= FoxyA12Count) fi = FoxyA12Count - 1;
        const FNaF3OfficeCell& c = FoxyA12[fi];
        DrawWorld(c.img, (f32)c.left, (f32)c.top, (f32)c.w, (f32)c.h, pan, 0xFFFFFFFF);
    }
    if (game.GetPhChicaScareT() > 0.0f) {
        const f32 elapsed = 15.0f / 36.0f - game.GetPhChicaScareT();
        int fi = (int)(elapsed * Chica2A12Fps);
        if (fi < 0) fi = 0;
        if (fi >= Chica2A12Count) fi = Chica2A12Count - 1;
        const FNaF3OfficeCell& c = Chica2A12[fi];
        DrawWorld(c.img, (f32)c.left, (f32)c.top, (f32)c.w, (f32)c.h, pan, 0xFFFFFFFF);
    }
    if (game.GetPhGFScareT() > 0.0f) {
        const f32 elapsed = 11.0f / 24.0f - game.GetPhGFScareT();
        int fi = (int)(elapsed * FWalkA12Fps);
        if (fi < 0) fi = 0;
        if (fi >= FWalkA12Count) fi = FWalkA12Count - 1;
        const FNaF3OfficeCell& c = FWalkA12[fi];
        DrawWorld(c.img, (f32)c.left, (f32)c.top, (f32)c.w, (f32)c.h, pan, 0xFFFFFFFF);
    }

    // Phantom Chica (stage 3)
    if (game.GetPhChica() == 3) {
        const FNaF3OfficeCell& c = Chica2A0[0];
        DrawWorld(c.img, (f32)c.left, (f32)c.top, (f32)c.w, (f32)c.h, pan, 0xFFFFFFFF);
    }

    // Golden Freddy's walk-across: the dump's 14 cells (speed 30 -> 18 fps),
    // looping at the anchor's point.
    if (game.GetPhGF() == 2) {
        int fi = (int)(game.GetPhGFWalkT() * FWalkA0Fps) % FWalkA0Count;
        if (fi < 0) fi = 0;
        const FNaF3OfficeCell& c = FWalkA0[fi];
        DrawWorld(c.img, (f32)c.left, (f32)c.top, (f32)c.w, (f32)c.h, pan, 0xFFFFFFFF);
    }

    // ---- the flip-down screens (layer 0, world objects) ----
    // Frame 3 g742 creates "monitor" / "camera screen" / "screen2" as
    // children of 00 anchor 4 at (0,0); the create offsets are relative
    // to the anchor's hotspot point. Hotspots from FrameLayout:
    //   monitor      img 75  873x679 hot (872,306) -> world (1128, 76)
    //   camera screen img 104 825x650 hot (412,324) -> world (1143, 87)
    //   screen2      img 734 756x611 hot (499,610) -> world (53, 170)
    // They scroll and warp with the office (ScrollingIndependant=false,
    // layer 0) and are created after the office art, so they draw on top
    // of it. The office stays visible around them — the monitor only
    // fills the view at pan 976 (g21's scroll >= 1488 raise gate), the
    // panel only at pan 0 (g41's scroll <= 512 gate).
    if (game.GetViewing() >= 2) DrawMonitorWorld(game, pan, time);
    if (game.IsPanelOpen())
        DrawWorld(734, 53.0f, 170.0f, 756.0f, 611.0f, pan, 0xFFFFFFFF);

    // v2.71: NO invented office static. The office frame's events carry no
    // fullscreen noise object at all — the only "static" is "smallstatic",
    // the MONITOR's feed noise, gated by its own alterable chain. The old
    // 10%/30% duty-cycle glitch bursts over the office were made up.
    (void)time;

    // the vent-error blackout (img 676) fades over everything
    if (game.GetBlackoutAlpha() > 0.5f) {
        const u32 a = (u32)game.GetBlackoutAlpha();
        // v2.119: the dump's "blackout" (objInfo 155): the instance (-7,-5)
        Draw(676, -7.0f, -5.0f, 1046.0f, 775.0f, (a << 24) | 0xFFFFFFFFu);
    }

    // the phantom-scare white flash (the dump's thin "fscare" bar stretched)
    if (game.GetWhiteFlash() > 0.0f) {
        const u32 a = (u32)(255.0f * (game.GetWhiteFlash() > 1.0f ? 1.0f : game.GetWhiteFlash()));
        Draw(362, 0.0f, 0.0f, 1024.0f, 768.0f, (a << 24) | 0xFFFFFFFFu);
    }

    // the layer-0 warp: end the capture and run the dump's own bend
    // (zoom 150 / curve 4 over the 1048x790 object at (-8,-8)).
    m_batch->EndSceneCapture();
    s_rawCapture = false;
    {   // vc100 (XDK) has no braced-init args: explicit local
        SpriteBatch::PerspGeom g;
        g.objW = 1048.0f; g.objH = 790.0f; g.orgX = -8.0f; g.orgY = -8.0f;
        g.winW = 1280.0f; g.winH = 720.0f;
        m_batch->SetPerspectiveGeometry(g);
    }
    // v2.105: the warp pivot = the dump's 'Perspective' object origin plus
    // half its object height (-8 + 790/2 = 387). The port used 355 - that
    // is FNAF1's pivot (-22 + 754/2) copied over, and it put the bend 32 px
    // above the middle, so the office looked over-twisted.
    m_batch->DrawPerspective(150.0f, 387.0f, 4.0f);

    // Layer 4 (unwarped, world-scrolled): the cam map rides on the feed
    // (map instance world (1770,560) -> top-left (1559,360)) and the
    // panel's rows sit over screen2 at their FrameLayout world points.
    // The meter messages (g293-298) show on the feed while viewing >= 2
    // and the matching meter is <= -10.
    // v2.183: draw layer 4 on the SAME world projection as the capture
    // (s_rawCapture) — the map must stay registered with the warped feed
    // and the rows with screen2, and the pan is frozen while a screen is
    // up (FNaF3Game), so nothing can drift. The warp itself still touches
    // only the layer-0 capture, as in the dump.
    s_rawCapture = true;
    if (game.GetViewing() >= 2) {
        DrawMapLayer4(game, pan);
        if (game.GetAudioMeter()  <= -10) DrawWorld(604, 1190.0f, 127.0f, 165.0f, 33.0f, pan, 0xFFFFFFFF);
        if (game.GetCameraMeter() <= -10) DrawWorld(608, 1190.0f, 160.0f, 165.0f, 33.0f, pan, 0xFFFFFFFF);
        if (game.GetVentMeter()   <= -10) DrawWorld(610, 1190.0f, 193.0f, 254.0f, 33.0f, pan, 0xFFFFFFFF);
    }
    if (game.IsPanelOpen()) DrawPanelLayer4(game, pan);
    s_rawCapture = false;

    // GOT YOU 2 (the blackout scare) is a fullscreen layer-4 overlay over
    // the whole office + raised screens.
    if (game.IsBigScare() && game.GetSpringtrapRoom() == FNaF3Game::R3_GY2)
        Draw(143, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawHud(game);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// v2.69: the layer-4 HUD cluster is REAL frame art (the v2.66 "no HUD in
// the original" reading was wrong — the FrameReplay tool just never emits
// Counter objects): the "Night" word plate img 245 @(914,14) pairs with the
// night-number counter @(1002,32), the "AM text" plate img 246 @(980,49)
// with the hour counter "time of night" @(968,65) — the counters' dump
// points are their BOTTOM-RIGHT corner, and the plates land flush against
// the digit rows. v2.71 correction: layer 4 is SCREEN-FIXED — it never
// scrolls with the frame (the dump points 914..1002 sit inside the 1024
// window, not the 2000 world; riding the pan parked the cluster mid-screen
// — caught on the user's capture). The Perspective warp touches only the
// office layer, so the HUD draws after it, unwarped.
// Glyph strip [318,195,247..316] = 15x22 (alphabet 0-9-+.e).
// v2.76: the frame transition overlay — a black fullscreen quad (the dump's
// STDT/FADE). The module calls it LAST, after the screen's own render and
// outside the perspective capture, so it covers the whole frame flat.
void FNaF3Render::DrawFade(f32 alpha) {
    if (!m_batch || alpha <= 0.0f) return;
    u32 a = (u32)(alpha * 255.0f);
    if (a > 255u) a = 255u;
    m_batch->DrawSolid(0.0f, 0.0f, 1280.0f, 720.0f, (a << 24));
}

void FNaF3Render::DrawHud(const FNaF3Game& game) {
    if (!m_batch || !m_pak) return;
    static const int kHud[14] = { 318, 195, 247, 248, 249, 250, 306,
                                  310, 311, 312, 313, 314, 315, 316 };
    const i32 hour = game.GetTimeOfNight();                // 0 = 12 AM
    DrawNat(245, 914.0f, 14.0f, 0xFFFFFFFF);
    DrawCounterNat(game.GetNight(), kHud, 1002.0f, 32.0f, 0xFFFFFFFF);
    DrawNat(246, 980.0f, 49.0f, 0xFFFFFFFF);
    DrawCounterNat(hour == 0 ? 12 : hour, kHud, 968.0f, 65.0f, 0xFFFFFFFF);
}

// ---- monitor (feed + map + maintenance panel) ---------------------------
// Feed/frame positions come from g742's runtime create anchors; the map's
// fixed position is confirmed against the original 1024x768 CAM09 capture.

struct MapBtn { f32 x, y; };
static const MapBtn kRoomBtn[10] = {           // dump world coords - (1570,396)
    {  74.0f, 280.0f }, { 289.0f, 252.0f }, { 370.0f, 210.0f }, { 370.0f, 145.0f },
    { 206.0f, 161.0f }, {  67.0f, 169.0f }, {  67.0f, 103.0f }, { 172.0f,  81.0f },
    { 238.0f,  38.0f }, { 346.0f,  74.0f }
};
static const MapBtn kVentBtn[5] = {
    {  71.0f,  10.0f }, { 133.0f, 128.0f }, { 218.0f, 188.0f },
    { 303.0f, 108.0f }, { 328.0f, 248.0f }
};
static const MapBtn kVentMark[5] = {
    {  37.0f,  92.0f }, {  66.0f, 164.0f }, { 158.0f, 224.0f },
    { 346.0f, 195.0f }, { 268.0f, 295.0f }
};
// v2.99: the vent cam plates (the dump's own "CAM 11".."CAM 15" images —
// the room page's 83..92 counterparts) and the vent-entrance pointers
// (the dump's arrow 1..7 instances, positions map-relative from
// FrameLayout/frame_3_Frame 1.txt, layer 4)
static const MapBtn kVentLabel[5] = {
    {  15.0f,   8.0f }, {  15.0f,   8.0f }, {  15.0f,   8.0f },
    {  15.0f,   8.0f }, {  15.0f,   8.0f }
};
static const i32 kVentLabelImg[5] = { 613, 614, 617, 619, 621 };
static const struct { i32 img; f32 x, y, w, h; } kVentArrows[] = {
    { 93, 100, 307, 40, 21 }, { 93,  90, 131, 40, 21 }, { 93,  89, 195, 40, 21 },
    { 93, 327, 134, 40, 21 },
    { 94, 330, 238, 40, 21 }, { 94,  93, 153, 40, 21 }, { 94, 293, 276, 40, 21 },
    { 94, 332, 171, 40, 21 }, { 94, 307, 104, 40, 21 }, { 94, 181, 217, 40, 21 },
    { 94, 119, 153, 40, 21 }, { 94, 319, 286, 40, 21 }, { 94, 358, 181, 40, 21 },
    { 95, 277, 250, 21, 40 },
    { 96, 167, 119, 21, 40 }, { 96,  74,  47, 21, 40 }, { 96, 233,  76, 21, 40 },
};
// Opaque-pixel match against the original CAM09 screenshot: map (590,298).
static const f32 kMapX = 590.0f, kMapY = 298.0f;

void FNaF3Render::RenderMonitor(const FNaF3Game& game, f32 time) {
    if (!m_batch || !m_pak) return;

    // The maintenance screen is a separate state, not another overlay on
    // the camera. In particular, do not leave the feed/map visible below it.
    if (game.IsPanelOpen()) {
        RenderPanel(game);
        DrawHud(game);
        return;
    }

    // Dump frame 3 g741 creates camera screen at (1555,411) relative to
    // 00 anchor 4 (0,0): its centre is (1539,395). Centring the 1024x768
    // view there puts the 825x650 feed at (100,60). The 873x679 monitor,
    // created at (2000,382) from the same anchor, lands at (85,49).
    // v2.182: this is the OFFLINE audit's screen-space rendering of the
    // raised monitor — the live module always goes through RenderOffice,
    // which draws the same composition as world objects (DrawMonitorWorld).
    const i32 cam = game.GetYouIn();

    // The monitor frame (img 75) is an almost fully opaque black screen
    // (99.5% opaque) — it is the screen BEHIND the feed, not a border
    // over it. Draw it first so the feed, map and HUD composite on top.
    Draw(75, 85.0f, 49.0f, 873.0f, 679.0f, 0xFFFFFFFF);

    // the feed: shadow-Freddy overrides cams 02/10 (imgs 61/60); the room
    // cams draw the dump's own anim cell (FNaF3Game::FeedImg) fit inside the
    // 825x650 feed — the cells are the props the original composites over
    // the base, drawn here at native aspect from the pak's texture dims
    // v2.102: the shadow Freddy is NOT a camera feed — in the dump it is
    // the office object 'shadow freddy' (img 290, 273x545 @ left -1, top
    // 226, layer 1), shown while its alterable rolls 1 (g613 hides it when
    // alt0 != 1, g617 shows it when alt0 == 1). The old code painted the
    // monitor-FLIP cells (59..63, the 'flip in'/'flip out' animations) over
    // cams 2/10 instead.
    // v2.106: the feed IS the 'camera screen' object's animation cell for
    // the selected camera (the dump's groups g90-g102 set the sequence;
    // seq 0 = img 104 the empty screen). The port used the SEQUENCE
    // numbers as image handles and drew unrelated art over the empty
    // screen - hence "two monitors". Now the sequence is resolved to its
    // cell: the camera views are 825x650 and fill the screen area, the two
    // tiny overlays (seq 20/22) sit centred on it.
    {
        // v2.150: the feed is the dump's 'camera screen' sequence for the
        // viewed camera — the groups g90-g138 + g402-g411 pick it (the
        // Springtrap column, the "pic random" column when the player looks
        // at the Springtrap's own camera, the shadow Freddy, the cupcake
        // small, mangle / chica / the puppet). The old build had only two
        // columns and picked the Springtrap one by the room the monster
        // was in.
        const i32 seq = game.FeedSeq(cam);
        const i32 cell = FNaF3Game::ScreenCell(seq);
        if (cell > 0) {
            char pname[32];
            Snprintf(pname, sizeof(pname), "img_%d", cell);
            PakLoadedTexture* pt = m_pak ? m_pak->FindTexture(pname) : 0;
            if (pt && pt->texture) {
                const f32 pw = (f32)pt->origWidth, ph = (f32)pt->origHeight;
                if (pw >= 800.0f && ph >= 600.0f) {
                    // the full camera view (825x650) - the screen area
                    Draw(cell, 100.0f, 60.0f, pw, ph, 0xFFFFFFFF);
                } else {
                    // a small overlay - centred on the screen area
                    Draw(cell, 100.0f + (825.0f - pw) * 0.5f,
                         60.0f + (650.0f - ph) * 0.5f, pw, ph, 0xFFFFFFFF);
                }
            }
        }
    }

    // the phantom feed overlays (positions relative to the feed origin)
    if (game.GetPhBB() == 2 &&
        (cam == 1 || cam == 7 || cam == 9 || cam == 10))
        Draw(70, 100.0f, 60.0f, 825.0f, 650.0f, 0xFFFFFFFF);
    if (game.GetPhMangle() == 2 && cam == 4)
        Draw(202, 432.0f, 282.0f, 167.0f, 206.0f, 0xFFFFFFFF);
    if (game.GetPhChica() == 2 && cam == 7)
        Draw(399, 192.0f, 62.0f, 646.0f, 654.0f, 0xFFFFFFFF);
    if (game.GetPhPuppetRushT() > 0.0f)
        Draw(320, 240.0f, 0.0f, 800.0f, 768.0f, 0xFFFFFFFF);

    // the feed static: the switch burst + the glitch flicker
    {
        u32 h = (u32)(int)(time * 9.0f) * 2654435761u + 9u;
        h ^= h >> 13;  h *= 3266489917u;  h ^= h >> 16;
        u32 alpha = 60u + (h % 50u);
        if (game.GetMoveStatic() > 0.0f)
            alpha = (u32)(120.0f + 135.0f * game.GetMoveStatic());
        Draw(39, 100.0f, 60.0f, 825.0f, 650.0f, (alpha << 24) | 0xFFFFFFFFu);
    }

    DrawMapAt(game, kMapX, kMapY, true,
              (MapDrawFn)&FNaF3Render::DrawMapScreen);

    // GOT YOU 2 is its own fullscreen monitor state: it covers the feed,
    // frame and map instead of leaving pieces of them visible through it.
    if (game.IsBigScare() && game.GetSpringtrapRoom() == FNaF3Game::R3_GY2)
        Draw(143, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    // the vent-error blackout also darkens the monitor
    if (game.GetBlackoutAlpha() > 0.5f) {
        const u32 a = (u32)game.GetBlackoutAlpha();
        Draw(676, -11.0f, -3.0f, 1046.0f, 775.0f, (a << 24) | 0xFFFFFFFFu);
    }

    // v2.66: the FNAF3 monitor shows no text in the original (the errors
    // surface as the maintenance-panel icons and the 204 office state) —
    // but the layer-4 night/hour HUD cluster stays above the feed (the
    // original never hides it); draw it here too.
    DrawHud(game);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// v2.182: the raised camera monitor as world objects inside the office
// capture (layer 0, ScrollingIndependant=false, parented to 00 anchor 4
// at (0,0) in g741): monitor img 75 (2000,382) hot (872,306) -> top-left
// (1128,76), 873x679; camera screen img 104 (1555,411) hot (412,324) ->
// (1143,87), 825x650 — the feed cell. Both scroll and warp with the
// office; the map and the meter messages ride layer 4 (see
// DrawMapLayer4 / RenderOffice). The feed content mirrors RenderMonitor's
// screen-space audit path, translated to world coordinates.
void FNaF3Render::DrawMonitorWorld(const FNaF3Game& game, float pan, f32 time) {
    DrawWorld(75, 1128.0f, 76.0f, 873.0f, 679.0f, pan, 0xFFFFFFFF);

    const i32 cam = game.GetYouIn();
    {
        const i32 seq = game.FeedSeq(cam);
        const i32 cell = FNaF3Game::ScreenCell(seq);
        if (cell > 0) {
            char pname[32];
            Snprintf(pname, sizeof(pname), "img_%d", cell);
            PakLoadedTexture* pt = m_pak ? m_pak->FindTexture(pname) : 0;
            if (pt && pt->texture) {
                const f32 pw = (f32)pt->origWidth, ph = (f32)pt->origHeight;
                if (pw >= 800.0f && ph >= 600.0f) {
                    // the full camera view (825x650) — the screen area
                    DrawWorld(cell, 1143.0f, 87.0f, pw, ph, pan, 0xFFFFFFFF);
                } else {
                    // a small overlay — centred on the screen area
                    DrawWorld(cell, 1143.0f + (825.0f - pw) * 0.5f,
                              87.0f + (650.0f - ph) * 0.5f, pw, ph,
                              pan, 0xFFFFFFFF);
                }
            }
        }
    }

    // the phantom feed overlays (positions relative to the feed origin)
    if (game.GetPhBB() == 2 &&
        (cam == 1 || cam == 7 || cam == 9 || cam == 10))
        DrawWorld(70, 1143.0f, 87.0f, 825.0f, 650.0f, pan, 0xFFFFFFFF);
    if (game.GetPhMangle() == 2 && cam == 4)
        DrawWorld(202, 1143.0f + 332.0f, 87.0f + 222.0f, 167.0f, 206.0f,
                  pan, 0xFFFFFFFF);
    if (game.GetPhChica() == 2 && cam == 7)
        DrawWorld(399, 1143.0f + 92.0f, 87.0f + 2.0f, 646.0f, 654.0f,
                  pan, 0xFFFFFFFF);
    if (game.GetPhPuppetRushT() > 0.0f)
        DrawWorld(320, 1143.0f + 140.0f, 87.0f, 800.0f, 768.0f, pan,
                  0xFFFFFFFF);

    // the feed static: the switch burst + the glitch flicker
    {
        u32 h = (u32)(int)(time * 9.0f) * 2654435761u + 9u;
        h ^= h >> 13;  h *= 3266489917u;  h ^= h >> 16;
        u32 alpha = 60u + (h % 50u);
        if (game.GetMoveStatic() > 0.0f)
            alpha = (u32)(120.0f + 135.0f * game.GetMoveStatic());
        DrawWorld(39, 1143.0f, 87.0f, 825.0f, 650.0f, pan,
                  (alpha << 24) | 0xFFFFFFFFu);
    }
}

// v2.182: the maintenance panel's layer-4 rows, at their FrameLayout
// world points (text rows 544/545/555/594/600, cursor 596, error badges
// 601 — all layer 4, ScrollingIndependant=false). The screen2 frame
// itself (img 734) is drawn as a layer-0 world object in RenderOffice;
// this is the unwarped overlay over it. The reboot bar keeps the
// screen-space audit layout (img 611 under the reboot-all row).
void FNaF3Render::DrawPanelLayer4(const FNaF3Game& game, float pan) {
    static const struct { i32 img; f32 y; } kRows[5] = {
        { 544, 357.0f },   // audio devices   (img 544)
        { 545, 417.0f },   // camera devices
        { 555, 471.0f },   // ventilation
        { 594, 578.0f },   // reboot all
        { 600, 627.0f }    // exit
    };
    for (i32 i = 0; i < 5; ++i) {
        u32 tint = 0xFFFFFFFF;
        if (i < 3) {
            const i32 m = (i == 0) ? game.GetAudioMeter()
                        : (i == 1) ? game.GetCameraMeter() : game.GetVentMeter();
            if (m <= -10) tint = 0xFF5050FF;               // the error rows
        }
        char pname[32];
        Snprintf(pname, sizeof(pname), "img_%d", kRows[i].img);
        PakLoadedTexture* pt = m_pak ? m_pak->FindTexture(pname) : 0;
        if (!pt || !pt->texture) continue;
        DrawWorld(kRows[i].img, 206.0f, kRows[i].y,
                  (f32)pt->origWidth, (f32)pt->origHeight, pan, tint);
    }
    // the cursor (img 596) beside the selected row — the dump's instance
    // is hotspot-anchored (x 157, hotX 36 -> left 121; y 380, hotY 15 ->
    // top 365 for the audio row), so it ends 12 px before the text at 206
    // instead of covering the first letter.
    {
        char pname[32];
        Snprintf(pname, sizeof(pname), "img_596");
        PakLoadedTexture* pt = m_pak ? m_pak->FindTexture(pname) : 0;
        if (pt && pt->texture)
            DrawWorld(596, 121.0f, kRows[game.GetPanelCursor() - 1].y + 8.0f,
                      (f32)pt->origWidth, (f32)pt->origHeight, pan, 0xFFFFFFFF);
    }
    // the error icons (img 601) in the dump's own slots
    {
        char pname[32];
        Snprintf(pname, sizeof(pname), "img_601");
        PakLoadedTexture* pt = m_pak ? m_pak->FindTexture(pname) : 0;
        if (pt && pt->texture) {
            if (game.GetAudioMeter()  <= -10) DrawWorld(601, 506.0f, 362.0f, (f32)pt->origWidth, (f32)pt->origHeight, pan, 0xFFFFFFFF);
            if (game.GetCameraMeter() <= -10) DrawWorld(601, 506.0f, 418.0f, (f32)pt->origWidth, (f32)pt->origHeight, pan, 0xFFFFFFFF);
            if (game.GetVentMeter()   <= -10) DrawWorld(601, 506.0f, 475.0f, (f32)pt->origWidth, (f32)pt->origHeight, pan, 0xFFFFFFFF);
        }
    }
    // the reboot progress bar (img 611) rides under the reboot-all row
    // while it runs (panel-relative placement — the dump parks its marker
    // object, so the bar spot is our layout, the ART is the dump's cell).
    if (game.GetRebooting() != 0) {
        const f32 w = 165.0f * (game.GetRebootProgress() / 10.0f);
        DrawWorld(611, 206.0f, 520.0f, w, 24.0f, pan, 0xFFFFFFFF);
    }
}

void FNaF3Render::DrawMapScreen(int handle, float fx, float fy, float fw,
                                float fh, u32 color) {
    if (fw == 0.0f) DrawNat(handle, fx, fy, color);
    else           Draw(handle, fx, fy, fw, fh, color);
}

void FNaF3Render::DrawMapWorld(int handle, float wx, float wy, float fw,
                               float fh, u32 color) {
    // Native-size plates (fw==0) draw at their own world top-left through
    // DrawWorld with the pak's native dims (DrawNat has no world variant).
    if (fw == 0.0f) {
        char name[32];
        Snprintf(name, sizeof(name), "img_%d", handle);
        PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
        if (!t || !t->texture || !m_batch) return;
        DrawWorld(handle, wx, wy, (f32)t->origWidth, (f32)t->origHeight,
                  m_mapPan, color);
        return;
    }
    DrawWorld(handle, wx, wy, fw, fh, m_mapPan, color);
}

// v2.182: the cam map (room page 532 / vent page 626) with every plate,
// button and pointer drawn through `draw` at an (x, y) origin — the
// screen-space audit path (RenderMonitor) and the layer-4 world path
// (DrawMapLayer4) share this builder, so the map cannot drift between
// the two renderings. The map base is 430x400; the vent hint's world
// anchor is unverified, so the world path suppresses it with text==false.
void FNaF3Render::DrawMapAt(const FNaF3Game& game, float ox, float oy,
                            bool text, MapDrawFn draw) {
    const i32 sel = game.GetSelIdx();
    // MapDrawFn is a member pointer; bind it once through this.
    const MapDrawFn d = draw;
    if (!game.IsVentMap()) {
        // the room map: 10 cam buttons + labels, the toggle at the bottom
        (this->*d)(532, ox, oy, 430.0f, 400.0f, 0xFFFFFFFF);
        for (i32 i = 0; i < 10; ++i) {
            const u32 tint = (sel == i) ? 0xFF50A0FF : 0xFFFFFFFF;
            (this->*d)(81, ox + kRoomBtn[i].x, oy + kRoomBtn[i].y, 60.0f, 40.0f, tint);
            (this->*d)(83 + i, ox + kRoomBtn[i].x + 14.0f, oy + kRoomBtn[i].y + 8.0f,
                       29.0f, 25.0f, 0xFFFFFFFF);
        }
        (this->*d)(426, ox + 190.0f, oy + 355.0f, 50.0f, 30.0f,
                   (sel == 15) ? 0xFF50A0FF : 0xFFFFFFFF);     // the toggle button
    } else {
        // the vent map: the dump's map object seq 12 frame 0 = img 626 (the
        // blue vent maze, YOU baked in); the 5 vent bars (img 609, GRAY art)
        // tint green = open / red = sealed (the dump's vent objects: seq 0 =
        // [609] the sealed bar, seq 12 = [531] the green open bar); the
        // cam plates 613/614/617/619/621 = "CAM 11".."CAM 15"; the white
        // triangles = the vent-entrance pointers (arrow 1..7 instances)
        (this->*d)(626, ox, oy, 430.0f, 400.0f, 0xFFFFFFFF);
        for (i32 i = 0; i < 5; ++i) {
            const i32 ventCam = 11 + i;
            const u32 tint = (sel == i) ? 0xFF50A0FF : 0xFFFFFFFF;
            (this->*d)(kVentLabelImg[i], ox + kVentBtn[i].x + kVentLabel[i].x,
                       oy + kVentBtn[i].y + kVentLabel[i].y, 30.0f, 25.0f, tint);
            // the vent bar: sealed = RED tint, open = GREEN tint (img 609
            // is gray — the dump's vent objects flip seq 0 [609] / seq 12
            // [531] per the seal state; one gray art + tints)
            const u32 mt = (game.GetSealedVent() == ventCam) ? 0xFFFF5959 : 0xFF59FF66;
            (this->*d)(609, ox + kVentMark[i].x, oy + kVentMark[i].y, 40.0f, 27.0f, mt);
        }
        for (size_t a = 0; a < sizeof(kVentArrows) / sizeof(kVentArrows[0]); ++a)
            (this->*d)(kVentArrows[a].img, ox + kVentArrows[a].x,
                       oy + kVentArrows[a].y, kVentArrows[a].w, kVentArrows[a].h,
                       0xFFFFFFFF);
        (this->*d)(426, ox + 190.0f, oy + 355.0f, 50.0f, 30.0f,
                   (sel == 15) ? 0xFF50A0FF : 0xFFFFFFFF);
        // the sealing progress bar (img 611) while a seal is armed
        if (game.GetSealTarget() != 0 && game.GetSealDuration() > 0.0f) {
            const f32 w = 165.0f * (game.GetSealProgress() / game.GetSealDuration());
            (this->*d)(611, ox + 130.0f, oy + 300.0f, w, 30.0f, 0xFFFFFFFF);
        }
        // v2.99: the dump's own vent-map hint (the frame's String object —
        // "To seal a vent, double-click the vent cam button."), shown while
        // the vent map is up; the port font stands in for the TTF
        // v2.138: FNAF3's own UI face is 5Computers In Love (10 of the 15
        // font-bank entries) - the hint uses it.
        if (text && m_text) {
            FaceScope fs(m_text, FontFace::ComputersInLove);
            m_text->DrawText((int)((350.0f * kScale + kOffsetX)), (int)(398.0f * kScale),
                             "To seal a vent, double-click", 0xFFFFFFFF);
            m_text->DrawText((int)((350.0f * kScale + kOffsetX)), (int)(424.0f * kScale),
                             "the vent cam button.", 0xFFFFFFFF);
        }
    }
    // v2.67: the dump's own overlay plates replace the debug caption —
    // "play text" img 366 / "toggle text" img 431 (room map) and "seal vent
    // text" img 80 (vent map), parked next to our toggle button (the dump
    // sits them beside its own, at (1461..1508, 625..640) world space).
    // fw==0 marks these native-size plates for the world draw; the
    // screen-space path draws them at native size too.
    if (game.IsVentMap()) (this->*d)(80, ox + 10.0f, oy + 362.0f, 0.0f, 0.0f, 0xFFFFFFFF);
    else {
        (this->*d)(366, ox + 10.0f, oy + 338.0f, 0.0f, 0.0f, 0xFFFFFFFF);
        (this->*d)(431, ox + 250.0f, oy + 362.0f, 0.0f, 0.0f, 0xFFFFFFFF);
    }
}

void FNaF3Render::DrawMapLayer4(const FNaF3Game& game, float pan) {
    // The map is a layer-4 world object: instance (1770,560) hot (211,200)
    // -> top-left (1559,360), ScrollingIndependant=false. Draw it through
    // the world-sized draw; the native-size plates (fw==0) use DrawNat.
    // v2.183: RenderOffice sets s_rawCapture before calling this, so the
    // map lands on the same world projection as the warped feed.
    m_mapPan = pan;
    DrawMapAt(game, 1559.0f, 360.0f, false,
              (MapDrawFn)&FNaF3Render::DrawMapWorld);
    m_mapPan = 0.0f;
}

void FNaF3Render::RenderPanel(const FNaF3Game& game) {
    // g742 creates screen2 at (552,780) relative to 00 anchor 4 (-16,-16).
    // Its (499,610) hotspot puts the native 756x611 panel at (37,154).
    // Keep that size: the old 720x430 stretch both distorted the panel and
    // misaligned it with the dump's text rows below.
    DrawNat(734, 37.0f, 154.0f, 0xFFFFFFFF);
    // text rows at their instance points (frame 3, layer 4): audio 544
    // (206,357), camera 545 (206,417), ventilation 555 (206,471), reboot all
    // 594 (206,578), exit 600 (206,627); error badges 601 at 506,362/418/475.
    static const struct { i32 img; f32 y; i32 meter; } kRows[5] = {
        { 544, 357.0f, 0 },   // audio devices   (img 544)
        { 545, 417.0f, 0 },   // camera devices
        { 555, 471.0f, 0 },   // ventilation
        { 594, 578.0f, 0 },   // reboot all
        { 600, 627.0f, 0 }    // exit
    };
    for (i32 i = 0; i < 5; ++i) {
        u32 tint = 0xFFFFFFFF;
        if (i < 3) {
            const i32 m = (i == 0) ? game.GetAudioMeter()
                        : (i == 1) ? game.GetCameraMeter() : game.GetVentMeter();
            if (m <= -10) tint = 0xFF5050FF;               // the error rows
        }
        DrawNat(kRows[i].img, 206.0f, kRows[i].y, tint);
    }
    // the cursor (img 596) beside the selected row — the dump's instance
    // is hotspot-anchored (x 157, hotX 36 -> left 121; y 380, hotY 15 ->
    // top 365 for the audio row), so it ends 12 px before the text at 206
    // instead of covering the first letter.
    DrawNat(596, 121.0f, kRows[game.GetPanelCursor() - 1].y + 8.0f, 0xFFFFFFFF);
    // the error icons (img 601) in the dump's own slots
    if (game.GetAudioMeter()  <= -10) DrawNat(601, 506.0f, 362.0f, 0xFFFFFFFF);
    if (game.GetCameraMeter() <= -10) DrawNat(601, 506.0f, 418.0f, 0xFFFFFFFF);
    if (game.GetVentMeter()   <= -10) DrawNat(601, 506.0f, 475.0f, 0xFFFFFFFF);
    // the reboot progress bar (img 611) rides under the reboot-all row while
    // it runs (panel-relative placement — the dump parks its marker object,
    // so the bar spot is our layout, the ART is the dump's cell).
    if (game.GetRebooting() != 0) {
        const f32 w = 165.0f * (game.GetRebootProgress() / 10.0f);
        Draw(611, 206.0f, 520.0f, w, 24.0f, 0xFFFFFFFF);
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- the office jumpscare ----------------------------------------------

void FNaF3Render::DrawAttack(const FNaF3Game& game) {
    // v2.118: the dump's jumpscares are ANIMATIONS, not one still: the
    // objects "jumpscare" (objInfo 128) and "jumpscare 2" (objInfo 223)
    // carry 41 cells each at speed 60 -> 36 fps. Every cell has its own
    // size and hotspot, so the generated table stores the draw origin per
    // cell (the create position minus the cell's hotspot).
    const i32 img = game.GetScareImg();
    const FNaF3ScareCell* cells = 0;
    int count = 0;
    if (img == 778)      { cells = FNaF3Scare1; count = FNaF3Scare1Count; }
    else if (img == 792) { cells = FNaF3Scare2; count = FNaF3Scare2Count; }
    if (!cells || count <= 0) return;
    int fi = (int)(game.GetScareTimer() * 36.0f);   // 36 fps (speed 60 * 0.6)
    if (fi < 0) fi = 0;
    if (fi >= count) fi = count - 1;
    const FNaF3ScareCell& c = cells[fi];
    Draw(c.img, (f32)c.left, (f32)c.top, (f32)c.w, (f32)c.h, 0xFFFFFFFF);
}

// ---- the dump's end screens (v2.62) ------------------------------------

void FNaF3Render::RenderAd() {
    // frame 8: the "COMING SOON! Fazbear's Fright" newspaper (img 0)
    Draw(0, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF3Render::RenderRare2() {
    // frame 13: the post-night glitch screen (img 228)
    Draw(228, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF3Render::RenderEndScreen(i32 which) {
    // frame 9 "bad end" = img 346 / frame 10 "good end" = img 172 /
    // frame 11 "the end 2" = img 123 (the backdrops from the layouts);
    // the chooser (frame 17) draws its OWN plate (img 505, 1044x124 at
    // (478,364) — the "the end" title art) over the backdrop img 29
    if (which == 1)      Draw(346, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    else if (which == 2) Draw(172, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    else if (which == 3) Draw(123, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    else {
        Draw(29, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        // v2.102: the dump's 'Active' img_505 sits at the instance
        // (478,364) with the hot spot (489,57) -> the draw origin is
        // (-11,307), not the instance point.
        Draw(505, -11.0f, 307.0f, 1044.0f, 124.0f, 0xFFFFFFFF);
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ============================================================
// v2.63 — the new flow screens, the cutscenes frame, the six Atari
// minigames and the extras menu.
// ============================================================

void FNaF3Render::RenderWait() {
    // frame 7 "wait": plain black for 100 ms (the batch clears black)

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF3Render::RenderStaticDeath(f32 time) {
    // frame 4 "static": the static cycle (the dump's "Active" object,
    // imgs [37,620,33,34,35,36] at speed 99 -> ~59 fps) + the white flash
    // (img 272).
    // v2.151: the flash's ink in the dump is set to its own X position (0)
    // at the level start, which makes it transparent — the ctfak replay
    // shows it white because the replay does not run the level-start
    // event. The port keeps a soft 31% flicker as a DEVIATION (labeled).
    if (m_batch) {
        Draw(StaticFrame(time), 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        const int f = (int)(time * 12.0f) % 10;
        if (f < 4) Draw(272, 0.0f, 0.0f, 1024.0f, 768.0f, 0x50FFFFFF);
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF3Render::RenderGameOver() {
    // frame 6 "gameover": the dump's own composition — the dark backdrop
    // (img 339) + the static wash (img 37) + the green line band
    // ("green line", img 709, 1024x30 at (0,376)). NO words — the original
    // shows none (the debug-font caption was invented).
    Draw(339, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    Draw( 37, 0.0f, 0.0f, 1024.0f, 768.0f, 0xB0FFFFFF);
    DrawNat(709, 0.0f, 361.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF3Render::RenderDemoEnd() {
    // v2.91: frame 15 "demo end" — the "THANKS FOR PLAYING THE DEMO!"
    // banner (img 46) at its layout point (left 199, top 298 in the
    // 1024x768 frame) over black. The hold/sound live in the game tick.
    if (m_batch) m_batch->DrawSolid(0.0f, 0.0f, 1280.0f, 720.0f, 0xFF000000);
    // 1024x768 -> 1280x720: x * 1.25, y * 0.9375
    DrawNat(46, 199.0f * 1.25f, 298.0f * 0.9375f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF3Render::RenderRare(i32 id) {
    // frame 12 = img 225 / frame 13 = img 228 / frame 14 = img 252
    const int img = (id == 1) ? 225 : (id == 2) ? 228 : 252;
    Draw(img, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF3Render::RenderLoad(f32 t) {
    // frame 18: the glitch loader — the "loading" band (img 698) + the
    // crawling line-jump dots (img 696) on three scan rows
    Draw(698, 470.0f, 330.0f, 1044.0f, 50.0f, 0xFFFFFFFF);
    static const f32 kRowY[3] = { 420.0f, 457.0f, 494.0f };
    for (int i = 0; i < 3; ++i) {
        const f32 phase = t * (0.8f + 0.35f * i);
        const int step = (int)(phase * 6.0f) % 4;
        for (int k = 0; k <= step && k < 4; ++k)
            Draw(696, 470.0f + k * 33.0f, kRowY[i], 32.0f, 32.0f, 0xFFFFFFFF);
    }
    // v2.67: the frame draws NO text in the original (the bars/dots park
    // off-screen and the events move them in) — the "LOADING" debug line
    // is gone.

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- the cutscenes frame (16) ------------------------------------------

void FNaF3Render::RenderCutscene(const FNaF3Game& game, f32 time) {
    const FNaF3Game::CutsceneState& cs = game.Cs();
    if (!m_batch) return;

    // the room: wall band (img 31) + floor (img 42) + the checkered floor
    // in the dump's checker cells + the CRT vignette (1001)
    for (int i = 0; i < 4; ++i) Draw(31, (f32)(i * 310), -8.0f, 310.0f, 88.0f, 0xFFFFFFFF);
    for (int i = 0; i < 4; ++i) Draw(31, (f32)(i * 310), 680.0f, 310.0f, 88.0f, 0xFFFFFFFF);
    for (int x = 0; x < 10; ++x)
        for (int y = 0; y < 5; ++y)
            Draw(42, (f32)(x * 102), (f32)(80 + y * 120), 102.0f, 134.0f, 0xFFFFFFFF);
    {
        // checker cells: (2,2)(2,3)(2,4)(3,2)(3,4)(3,5)(1,5)(4,2)(4,4)(5,3)
        static const u8 kChecker[10][2] = {
            {2,2},{2,3},{2,4},{3,2},{3,4},{3,5},{1,5},{4,2},{4,4},{5,3}
        };
        for (int i = 0; i < 10; ++i)
            if (kChecker[i][0] == cs.v && kChecker[i][1] == cs.h)
                Draw(335, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    }

    // the stage room (2,3): stage + curtain + the fixed chica/bonnie
    if (cs.v == 2 && cs.h == 3) {
        Draw(333, 185.0f, 183.0f, 626.0f, 258.0f, 0xFFFFFFFF);
        Draw(327, -71.0f, 151.0f, 200.0f, 442.0f, 0xFFFFFFFF);
        Draw(330, 593.0f, 121.0f, 131.0f, 167.0f, 0xFFFFFFFF);
        Draw(331, 282.0f, 104.0f, 121.0f, 196.0f, 0xFFFFFFFF);
    }
    if (cs.v == 5 && cs.h == 3) Draw(326, 300.0f, 200.0f, 351.0f, 303.0f, 0xFFFFFFFF);
    if (cs.v == 2 && cs.h == 1) Draw(340, 100.0f, 200.0f, 447.0f, 379.0f, 0xFFFFFFFF);
    if (cs.v == 1 && cs.h == 5) {
        // the finale room: the arcades + the Springtrap suit
        Draw(457, 143.0f, 110.0f, 140.0f, 206.0f, 0xFFFFFFFF);
        Draw(457, 313.0f, 106.0f, 140.0f, 206.0f, 0xFFFFFFFF);
        Draw(457, 489.0f, 104.0f, 140.0f, 206.0f, 0xFFFFFFFF);
        Draw(364, 117.0f, 229.0f, 409.0f, 157.0f, 0xFFFFFFFF);
        Draw(364, 512.0f, 389.0f, 409.0f, 157.0f, 0xFFFFFFFF);
        // the suit + its crush stages (img 471 family)
        static const int kSuit[7] = { 471, 471, 472, 473, 486, 490, 495 };
        const int simg = kSuit[cs.suitStage < 6 ? cs.suitStage : 6];
        Draw(simg, 700.0f, 300.0f, 222.0f, 220.0f, 0xFFFFFFFF);
        if (cs.suitStage >= 1 && cs.suitStage < 6) {
            // the Purple Guy bolting for the suit (the dump's "man run"
            // = imgs 458/460 at speed 20 -> 12 fps at 60 Hz)
            const int run = ((int)(time * 12.0f) % 2) ? 458 : 460;
            f32 rx = cs.patrolX;
            if (cs.suitStage >= 1) rx = 100.0f + 800.0f * (cs.suitT / 100.0f);
            Draw(run, rx, 480.0f, 200.0f, 230.0f, 0xFFFFFFFF);
        } else if (!cs.finaleOn || cs.suitStage == 0) {
            // the patrol (the dump's "man" = imgs 453/454 at speed 20
            // -> 12 fps at 60 Hz)
            const int p = ((int)(time * 12.0f) % 2) ? 453 : 454;
            Draw(p, cs.patrolX, 480.0f, 200.0f, 230.0f, 0xFFFFFFFF);
        }
    } else if (cs.scene < 5) {
        // the decommission rooms: the shadow figure of this cell
        for (int i = 0; i < 3; ++i) {
            if (!cs.shadowOn[i]) continue;
            static const int kSh[3][2] = { {375, 376}, {379, 380}, {377, 378} };
            const int s = ((int)(time * 3.0f) % 2);
            f32 sx = 500.0f, sy = 400.0f;
            if (i == 0) { sx = 700.0f + cs.shadowX[i]; }
            if (i == 1) { sy = 120.0f + cs.shadowX[i]; }
            if (i == 2) { sy = 640.0f - cs.shadowX[i]; }
            Draw(kSh[i][s], sx, sy, 200.0f, 200.0f, 0x90FFFFFF);
        }
        // the Purple Guy hunting (the dump's "man 1" = imgs 382/383 at
        // speed 10 -> 6 fps at 60 Hz)
        if (cs.manStage >= 1) {
            const int m = ((int)(time * 6.0f) % 2) ? 382 : 383;
            Draw(m, cs.manX, cs.manY, 200.0f, 230.0f, 0xFFFFFFFF);
        }
        // the take-apart + the parts of this scene ("take apart" =
        // imgs 386/400 at speed 10 -> 6 fps)
        if (cs.manStage == 2) {
            static const int kParts[5] = { 0, 401, 410, 420, 452 };
            const int kTake[2] = { 386, 400 };
            Draw(kTake[(int)(time * 6.0f) % 2], cs.px - 91.0f, cs.py - 101.0f,
                 200.0f, 230.0f, 0xFFFFFFFF);
            Draw(kParts[cs.scene], cs.px - 145.0f, cs.py - 60.0f, 348.0f, 107.0f,
                 0xFFFFFFFF);
        }
    }

    // the player (scene sprite: 1 = Freddy img 21, 2-4 = the walk pairs,
    // 5 = the ghost child), 20x230 like the dump hot boxes
    if (cs.manStage < 2 && !(cs.finaleOn)) {
        int img = 21;
        // the walk pairs (the dump's "chica walk"/"bonnie walk"/"child"/
        // "foxy walk" = speed 5 -> 3 fps at 60 Hz)
        const int leg = ((int)(time * 3.0f) % 2);
        if (cs.scene == 2) img = leg ? 402 : 403;
        if (cs.scene == 3) img = leg ? 412 : 413;
        if (cs.scene == 4) img = leg ? 444 : 445;
        if (cs.scene == 5) img = leg ? 421 : 422;
        Draw(img, cs.px - 106.0f, cs.py - 99.0f, 200.0f, 200.0f, 0xFFFFFFFF);
    }

    // the ERR popup + the hint + the ambience
    if (cs.errT > 0.0f) Draw(371, 222.0f, 618.0f, 198.0f, 95.0f, 0xFFFFFFFF);
    if (cs.hintT > 0.0f) Draw(348, 414.0f, 590.0f, 573.0f, 72.0f, 0xFFFFFFFF);
    for (int i = 0; i < cs.rainN; ++i)
        Draw(368, cs.dropX[i], cs.dropY[i], 18.0f, 32.0f, 0xFF606060);
    if (cs.ratX > 0.0f && cs.ratX < 1024.0f)
        Draw(373, cs.ratX, 600.0f, 66.0f, 34.0f, 0xFFFFFFFF);
    // the scanline overlays + the CRT vignette
    Draw(268, -40.0f, (f32)((int)(time * 30.0f) % 800) - 16.0f, 1104.0f, 32.0f, 0x30FFFFFF);
    Draw(1001, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    Draw(291, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- the six minigames (frames 19-24) -----------------------------------

void FNaF3Render::RenderMinigame(const FNaF3Game& game, f32 time) {
    const FNaF3Game::Mg3State& mg = game.Mg();
    if (!m_batch) return;
    const f32 ox = -mg.camX, oy = -mg.camY;   // world -> screen offset

    // v2.151: the board is the DUMP's own instance list (the generated
    // FNaF3Arcade.h): the nine 1024x768 page tiles (721), the board tiles
    // and the two layer-2 plates. The old build drew a hand-made subset of
    // the tiles (with a few wrong sizes and the wrong page image), so the
    // boards came out nearly black while the engine's frame replay shows
    // the whole board.
    {
        const F3ArcadeInst* inst = 0;
        int count = 0;
        switch (mg.game) {
            case FNaF3Game::MG_BB:       inst = kF3ArcadeBB;       count = kF3ArcadeBBCount; break;
            case FNaF3Game::MG_MANGLE:   inst = kF3ArcadeMANGLE;   count = kF3ArcadeMANGLECount; break;
            case FNaF3Game::MG_TOYCHICA: inst = kF3ArcadeTOYCHICA; count = kF3ArcadeTOYCHICACount; break;
            case FNaF3Game::MG_GFREDDY:  inst = kF3ArcadeGFREDDY;  count = kF3ArcadeGFREDDYCount; break;
            case FNaF3Game::MG_RWQ:      inst = kF3ArcadeRWQ;      count = kF3ArcadeRWQCount; break;
            case FNaF3Game::MG_MARION:   inst = kF3ArcadeMARION;   count = kF3ArcadeMARIONCount; break;
            default: break;
        }
        for (int i = 0; i < count; ++i) {
            const F3ArcadeInst& in = inst[i];
            if (in.img == 724 || in.img == 775) continue;   // the layer-2 plates
            // the page tiles (721) are "VisibleAtStart = false" in the dump
            // and nothing ever shows them — the board's black comes from
            // the frame's background
            if (in.img == 721) continue;
            DrawNat(in.img, ox + (f32)in.x, oy + (f32)in.y, 0xFFFFFFFF);
        }
        // "Active 3" (724) is the layer-2 dither veil over the whole screen
        DrawNat(724, 0.0f, 0.0f, 0xFFFFFFFF);
    }

    // v2.151: the platform kit is gone — the board tiles now come from the
    // generated dump instance list above (the old hand-made tables covered
    // only a part of each board and a few sizes were wrong).

    // the balloons (after the BB minigame's balloon is taken)
    if (game.HasBB() || mg.game == FNaF3Game::MG_BB) {
        static const f32 kBal[8][2] = {
            {0,1073},{275,1183},{591,1271},{795,1213},
            {985,1165},{1177,1111},{1399,1109},{1633,1109}
        };
        for (int i = 0; i < 8; ++i)
            Draw(854, ox + kBal[i][0], oy + kBal[i][1], 130.0f, 114.0f, 0xFFFFFFFF);
    }

    // the pickups/exits (v2.74: the GAME's item table — the drawn sprite IS
    // the collectible; the two files used to carry separate coordinate lists,
    // so the player walked onto visible items and collected nothing, and the
    // renderer's own counts could even overrun mg.taken[]).
    {
        int n = 0;
        const Mg3Item* items = MgItemTable(mg.game, n);
        for (int i = 0; i < n; ++i) {
            if (mg.taken[i] && items[i].kind != 1) continue;
            int img = 730;
            if (items[i].kind == 1) img = 856;
            else if (items[i].kind == 2) img = 892;
            else if (items[i].kind == 3) img = (((int)(time * 5.0f) % 4) == 0) ? 776 :
                                             (((int)(time * 5.0f) % 4) == 1) ? 777 : 730;
            else if (items[i].kind == 4) img = 872;
            else if (items[i].kind == 5) img = 916;
            else if (items[i].kind == 0 && mg.game == FNaF3Game::MG_TOYCHICA) img = 923;
            Draw(img, ox + items[i].x, oy + items[i].y, items[i].w, items[i].h, 0xFFFFFFFF);
        }
    }

    // the Mangle kids that joined the walk trail behind the player
    if (mg.game == FNaF3Game::MG_MANGLE) {
        static const int kKid[4][2] = { {882, 883}, {884, 885}, {886, 887}, {888, 890} };
        static const f32 kOff[4][2] = { {-61,41}, {-21,17}, {25,29}, {47,27} };
        const int kF = mg.facing & 1;              // (in-bounds for the table)
        for (int i = 0; i < 4; ++i) {
            if (!mg.kidFollow[i]) continue;
            const f32 kx = mg.px + (mg.facing == 0 ? -kOff[i][0] : kOff[i][0]);
            Draw(kKid[i][kF], ox + kx - 56.0f, oy + mg.py + kOff[i][1] - 60.0f,
                 112.0f, 119.0f, 0xFFFFFFFF);
        }
    }

    // the player sprite per game (dump cells; right/left pairs)
    const int kF2 = mg.facing & 1;
    static const int kPlayer[7][2] = {
        { 713, 713 }, { 716, 717 }, { 875, 876 }, { 907, 908 },
        { 931, 932 }, { 944, 945 }, { 969, 970 }
    };
    const int pimg = kPlayer[mg.game][kF2];
    const f32 pw = (mg.game == FNaF3Game::MG_TOYCHICA || mg.game == FNaF3Game::MG_GFREDDY ||
                    mg.game == FNaF3Game::MG_RWQ || mg.game == FNaF3Game::MG_MARION) ? 112.0f : 112.0f;
    Draw(pimg, ox + mg.px - pw * 0.5f, oy + mg.py - 60.0f, pw, 119.0f, 0xFFFFFFFF);
    // the feeding scene: the kid eats (img 870) over the cake
    if (mg.feeding || mg.party > 0) {
        if (mg.game == FNaF3Game::MG_MARION) {
            // the float finale: the child (870/974/975) + the ghost kids
            static const int kCh[4] = { 0, 870, 974, 975 };
            const int st = mg.partyT > 300.0f ? 3 : (mg.partyT > 200.0f ? 2 :
                          (mg.partyT > 100.0f ? 1 : 0));
            Draw(kCh[st], ox + 2500.0f, oy + 340.0f, 122.0f, 127.0f, 0xFFFFFFFF);
            static const int kGh[4] = { 982, 989, 991, 993 };
            const f32 rise = mg.partyT * 0.15f;
            for (int i = 0; i < 4; ++i)
                Draw(kGh[i], ox + (2350.0f + i * 120.0f), oy + (420.0f - rise),
                     122.0f, 127.0f, 0xFFFFFFFF);
            if (mg.partyT > 300.0f) {
                // the balloons drift up (img 978-981)
                for (int i = 0; i < 4; ++i) {
                    const f32 cyc = mg.partyT * 0.2f + (f32)(i * 90);
                    const f32 by = 700.0f - (cyc - ((int)(cyc / 700.0f)) * 700.0f);
                    Draw(978 + (i & 3), ox + (600.0f + i * 240.0f), oy + by,
                         68.0f, 114.0f, 0xFFFFFFFF);
                }
            }
        } else {
            Draw(870, ox + mg.px - 47.0f, oy + mg.py - 49.0f, 94.0f, 98.0f, 0xFFFFFFFF);
            Draw(872, ox + mg.px - 80.0f, oy + mg.py - 84.0f, 159.0f, 168.0f, 0xFFFFFFFF);
        }
    }

    // the win overlay (img 775) + the CRT frame
    if (mg.won) Draw(775, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    // v2.67: no hint text in the original minigames (the BB/frame layouts
    // carry none) — the "A/UP: jump X: leave" debug line is gone.

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- the extras menu (frame 25) -----------------------------------------

void FNaF3Render::RenderExtras(const FNaF3Game& game, f32 time) {
    const FNaF3Game::ExtrasState& ex = game.Ex();
    if (!m_batch) return;

    // v2.67: frame 25 "extra" from the dump — the row plates are the dump's
    // OWN images (animatronics 357 / minigames 359 / jumpscares 360 /
    // cheats 1010 / exit 361) at their instance spots; the cursor is the
    // dump's ">>>" (img 833, like the title); the green row bands (img
    // 1043) and the static wash stay. The invented debug-font menu is gone.
    Draw(1017, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);     // the backdrop
    Draw(StaticFrame(time), 0.0f, 0.0f, 1024.0f, 768.0f, 0x18FFFFFF);

    static const i32 kRowImg[5] = { 357, 359, 360, 1010, 361 };
    static const f32 kRowY[5]  = { 138.0f, 200.0f, 262.0f, 324.0f, 433.0f };
    // the dump's row-band strips (img 1043) at their frame spots
    static const f32 kBandY[5] = { 143.0f, 206.0f, 269.0f, 438.0f, 46.0f };
    static const f32 kBandX[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 460.0f };
    for (int i = 0; i < 5; ++i)
        DrawNat(1043, kBandX[i], kBandY[i], 0xFFFFFFFF);
    for (int i = 0; i < 5; ++i) {
        const bool locked = (i == 1 && !game.IsGoodEnd()) ||
                            (i == 2 && !game.IsBeat6()) ||
                            (i == 3 && !(game.IsGoodEnd() && game.IsBeat6()));
        u32 tint = 0xFFFFFFFF;
        if (locked) tint = 0xFF505050;
        DrawNat(kRowImg[i], 72.0f, kRowY[i], tint);
    }
    // cursor 833 (the dump's "cursor" object) at (34, rowY-4)
    DrawNat(833, 34.0f, kRowY[ex.row] - 4.0f, 0xFFFFFFFF);

    if (ex.row == 0) {
        // the animatronics viewer (anims 0,12-17 = imgs 393/395/438/1015/1014/828/1008);
        // the name rides the frame's own Text object spot ("name", (416,694))
        // — its strings are the dump's set-text actions (act #88).
        static const int kViewer[7] = { 393, 395, 438, 1015, 1014, 828, 1008 };
        static const char* kNames[7] = {
            "Springtrap", "Springtrap", "Phantom Foxy", "Phantom BB",
            "Phantom Chica", "Phantom Freddy", "Phantom Puppet"
        };
        Draw(kViewer[ex.viewer], 412.0f, 120.0f, 200.0f, 220.0f, 0xFFFFFFFF);
        if (m_text) {
            // v2.138: the extras "name" Text object asks for Consolas (font 5)
            FaceScope fs(m_text, FontFace::Consolas);
            m_text->DrawText((int)((416.0f * kScale + kOffsetX)), (int)(694.0f * kScale),
                             kNames[ex.viewer], 0xFFFFFFFF);
        }
    } else if (ex.row == 1 && game.IsGoodEnd()) {
        // "play game" plate (img 436) at its dump spot; the pick name sits
        // on the same "name" object spot (no dump strings exist for these —
        // our names from the frame events, labeled).
        Draw(436, 541.0f, 468.0f, 218.0f, 43.0f, 0xFFFFFFFF);
        static const char* kMg[5] = {
            "BB's Air Adventure", "Mangle's Quest", "Chica's Party",
            "Stage01", "Glitch Minigame"
        };
        // v2.138: each minigame title keeps the face of its own dump frame:
        // BB / Mangle / Chica -> 5Computers In Love, Stage01 -> LCD Solid.
        static const char* const kMgFace[5] = {
            FontFace::ComputersInLove, FontFace::ComputersInLove,
            FontFace::ComputersInLove, FontFace::LcdSolid,
            FontFace::LcdSolid
        };
        if (m_text) {
            FaceScope fs(m_text, kMgFace[ex.mgPick]);
            m_text->DrawText((int)((416.0f * kScale + kOffsetX)), (int)(694.0f * kScale),
                             kMg[ex.mgPick], 0xFFFFFFFF);
        }
    } else if (ex.row == 2 && game.IsBeat6()) {
        // the jumpscare viewer (the six anims; play the pick as a hold)
        if (ex.jsT > 0.0f) {
            static const int kScare[6] = { 778, 792, 428, 184, 362, 226 };
            Draw(kScare[ex.jsPick], 112.0f, -40.0f, 800.0f, 840.0f, 0xFFFFFFFF);
        }
    } else if (ex.row == 3 && game.IsGoodEnd() && game.IsBeat6()) {
        // v2.67: the cheat names are the dump's OWN plates ("cheats 2..5" =
        // imgs 469/1022/1020/1026 at (469,190/257/324/391)); the ON badge is
        // the dump indicator cell (img 352) beside the enabled row.
        static const i32 kCheatImg[4] = { 469, 1022, 1020, 1026 };
        static const f32 kCheatY[4]  = { 190.0f, 257.0f, 324.0f, 391.0f };
        bool vals[4] = { game.CheatFast(), game.CheatVentProof(),
                         game.CheatHyper(), game.CheatNoCams() };
        for (int i = 0; i < 4; ++i) {
            DrawNat(kCheatImg[i], 469.0f, kCheatY[i],
                    (i == (ex.viewer % 4)) ? 0xFFFFFFFF : 0xFF909090);
            if (vals[i])
                DrawNat(352, 850.0f, kCheatY[i] + 4.0f, 0xFFFFFFFF);
        }
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}


} // namespace fnaf
