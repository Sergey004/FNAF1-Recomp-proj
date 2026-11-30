/**
 * FNaF2Render.cpp: v2.31 — the FNAF2 renderer (see FNaF2Render.h).
 * All coordinates/handles are dump data: frame layouts, placement
 * tables (FrameLayout/frame_N_*.txt) and asset_mapping_fnaf2.hpp.
 */

#include "FNaF2Render.h"
#include "FNaF2Game.h"
#include "PakLoader.h"
#include "SpriteBatch.h"
#include "TextRenderer.h"
#include "XdkCompat.h"   // Snprintf — XDK CRT predates C99 snprintf
#include <cstdio>

namespace fnaf {

// v2.104: the ORIGINAL FNAF2 window is 1024x768 (4:3) — the Xbox 360
// pillarboxes it in 1280x720 (160 px bars on the sides). The port used to
// full-stretch it (X 1.25 / Y 0.9375), which made every sprite 33% too
// wide: the camera-menu buttons came out wider than tall and the map was
// squashed — the "crooked menu". Uniform scale + bars restores the
// original's proportions.
static const f32 kScale = 720.0f / 768.0f;                        // 0.9375
static const f32 kOffsetX = (1280.0f - 1024.0f * kScale) * 0.5f;   // 160
// the perspective pass warps the CAPTURE in screen space, so the room has
// to fill the whole capture while it is drawn; the bars are painted after
// the warp. This flag switches the helpers back to the old full stretch.
static const f32 kStretchX = 1280.0f / 1024.0f;                    // 1.25
static bool s_rawCapture = false;

// v2.104: the 4:3 pillarbox bars. The original FNAF2 window is 1024x768,
// so the Xbox 360 shows black bars on the sides; the port now keeps the
// original's proportions and paints the bars over everything the frame drew
// outside the 960-wide content area.
void FNaF2Render::DrawBars() {
    if (!m_batch) return;
    m_batch->DrawSolid(0.0f, 0.0f, kOffsetX, 720.0f, 0xFF000000u);
    m_batch->DrawSolid(1280.0f - kOffsetX, 0.0f, kOffsetX, 720.0f, 0xFF000000u);
}

void FNaF2Render::Init(PakLoader* pak, SpriteBatch* batch, TextRenderer* text) {
    m_pak = pak; m_batch = batch; m_text = text;
}

// ---- private helpers --------------------------------------------------

void FNaF2Render::Draw(int handle, float fx, float fy, float fw, float fh, u32 color) {
    char name[32];
    Snprintf(name, sizeof(name), "img_%d", handle);
    PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
    if (!t || !t->texture || !m_batch) {
        // v2.92: boot timeline — a draw that finds no texture means the
        // lazy load failed or the name missed; print the first few.
        static int s_drawMiss = 0;
        if (s_drawMiss < 8) {
            printf("F2 draw miss: img_%d (t=%p tex=%p)\n", handle, (void*)t, t ? (void*)t->texture : 0);
            ++s_drawMiss;
        }
        return;
    }
    // v2.72: clamp UVs to the ORIGINAL size — textures are GPU-padded out to
    // 32px-aligned dims and the padding rows hold junk (white stripes on the
    // title glyphs); plain 0..1 sampling stretched that junk into the quad.
    const f32 u1 = t->alignedWidth  ? (f32)t->origWidth  / (f32)t->alignedWidth  : 1.0f;
    const f32 v1 = t->alignedHeight ? (f32)t->origHeight / (f32)t->alignedHeight : 1.0f;
    if (s_rawCapture)
        m_batch->Draw(t->texture, fx * kStretchX, fy * kScale,
                      fw * kStretchX, fh * kScale, 0.0f, 0.0f, u1, v1, color);
    else
        m_batch->Draw(t->texture, (fx * kScale + kOffsetX), (fy * kScale),
                      (fw * kScale), (fh * kScale), 0.0f, 0.0f, u1, v1, color);
}

// native-size draw (counters/glyphs and plates whose dims live in the pak)
void FNaF2Render::DrawNat(int handle, float fx, float fy, u32 color) {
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

// v2.67: a Clickteam counter rendered from its CNTR glyph list — the dump's
// dt=0 strips are the alphabet [0-9 - + . e] (14 cells, per-glyph native
// widths); only the digits matter for these games. The instance point is the
// string's BOTTOM-RIGHT corner — verified against frame_3 (the "12" right edge
// sits 14 px left of the AM plate @(956,78) and shares its baseline, "Night 1"
// pairs with its plate @(863,34)..34+22) and frame_12 (a one-digit AI level
// lands between the < > arrows, snug to the right one).
void FNaF2Render::DrawCounterNat(int value, const int* strip, float fx, float fy,
                                 u32 color) {
    if (value < 0) value = -value;                 // the '-' cell rides strip[10]
    char digits[12];
    Snprintf(digits, sizeof(digits), "%d", value);
    f32 total = -1.0f;                             // CTF digits butt-join + 1px
    for (const char* c = digits; *c; ++c) {
        char name[32];
        Snprintf(name, sizeof(name), "img_%d", strip[*c - '0']);
        PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
        if (!t || !t->texture || !m_batch) return;
        total += (f32)t->origWidth + 1.0f;
    }
    f32 x = fx - total;
    for (const char* c = digits; *c; ++c) {
        char name[32];
        Snprintf(name, sizeof(name), "img_%d", strip[*c - '0']);
        PakLoadedTexture* t = m_pak->FindTexture(name);
        const f32 u1 = t->alignedWidth  ? (f32)t->origWidth  / (f32)t->alignedWidth  : 1.0f;
        const f32 v1 = t->alignedHeight ? (f32)t->origHeight / (f32)t->alignedHeight : 1.0f;
        m_batch->Draw(t->texture, (x * kScale + kOffsetX), ((fy - (f32)t->origHeight) * kScale),
                      (f32)t->origWidth * kScale, (f32)t->origHeight * kScale,
                      0.0f, 0.0f, u1, v1, color);
        x += (f32)t->origWidth + 1.0f;
    }
}

void FNaF2Render::DrawWorld(int handle, float wx, float wy, float fw, float fh,
                            float pan, u32 color) {
    const f32 sx = s_rawCapture ? ((wx - pan) * kStretchX)
                                : ((wx - pan) * kScale + kOffsetX);
    if (sx >= 1280.0f || sx + (fw * kScale) <= 0.0f) return;   // off-window
    char name[32];
    Snprintf(name, sizeof(name), "img_%d", handle);
    PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
    if (!t || !t->texture || !m_batch) return;
    const f32 u1 = t->alignedWidth  ? (f32)t->origWidth  / (f32)t->alignedWidth  : 1.0f;
    const f32 v1 = t->alignedHeight ? (f32)t->origHeight / (f32)t->alignedHeight : 1.0f;
    if (s_rawCapture)
        m_batch->Draw(t->texture, sx, (wy * kScale), (fw * kStretchX), (fh * kScale),
                      0.0f, 0.0f, u1, v1, color);
    else
        m_batch->Draw(t->texture, sx, (wy * kScale), (fw * kScale), (fh * kScale),
                      0.0f, 0.0f, u1, v1, color);
}

int FNaF2Render::StaticFrame(f32 time) const {
    // obj "static" anim 0 = [332,334,328,329,330,331] @ speed 99 = 59.4 FPS
    static const int kFrames[6] = { 332, 334, 328, 329, 330, 331 };
    const f32 period = 100.0f / 99.0f / 60.0f;   // speed->fps = ×0.6
    return kFrames[(int)(time / period) % 6];
}

// ---- disclaimer (frame 0 "Frame 17"): black + white mono warning ----
void FNaF2Render::RenderDisclaimer(const FNaF2Game& game) {
    // frame 0 "Frame 17": the dump draws ONE centered banner (Backdrop
    // img 574, 535x121 at (268,278), hot (-17,-7)); its String child sits
    // off-screen in the export and is never moved — the legal splash IS
    // the banner (the old debug-font paragraphs were invented).
    (void)game;
    Draw(574, 268.0f, 278.0f, 535.0f, 121.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- title (frame 1 "title", 1024x768) --------------------------------

void FNaF2Render::RenderTitle(const FNaF2Game& game, f32 time) {
    if (!m_batch || !m_pak) return;

    // ---- the background "video FROM Freddy's eyes" (dump groups 4+8-11):
    // at boot alterable[0] == 0 -> anim 12 = img_362 (the eye view IS the
    // first scene); every 100 ms (v2.72 ms verdict — was 2 s, the /50
    // annotation bug) a Random(50) re-roll maps 0/1/2 to the eye views
    // 362/470/215 and anything else to the normal bg 321.
    int bgImg = 321;
    {
        const f32 kRollPeriod = 0.1f;
        const int slot = (int)(time / kRollPeriod);
        if (slot == 0) {
            bgImg = 362;                                // boot state: eye view
        } else {
            u32 h = (u32)slot * 2654435761u + 1u;
            h ^= h >> 13;  h *= 3266489917u;  h ^= h >> 16;
            const int roll = (int)(h % 51u);
            bgImg = (roll == 0) ? 362 : (roll == 1) ? 470 : (roll == 2) ? 215 : 321;
        }
    }
    // group 5: the bg's alpha coefficient := Random(250) every 300 ms — the
    // FNAF2 "lamp" (the backdrop breathes dim-to-bright; coeff -> alpha =
    // (255-c)/255, the same convention as FNAF1's title lamp). Was 6 s —
    // the /50 annotation bug (docs/TIMERS_CFT.md).
    {
        u32 h = (u32)(int)(time / 0.3f) * 2654435761u + 5u;
        h ^= h >> 13;  h *= 3266489917u;  h ^= h >> 16;
        const u32 lampAlpha = 255u - (u32)(h % 250u);
        Draw(bgImg, 0.0f, 0.0f, 1024.0f, 768.0f, (lampAlpha << 24) | 0x00FFFFFFu);
    }

    // ---- the "static" obj (dump group 1): alpha coefficient := 50+Random(100)
    // every 90 ms — an ~11 Hz shimmer (was 1.8 s, the /50 annotation bug);
    // position (0,0), fullscreen 1024x768, no X jitter (the dump sets only
    // the alpha). Point-sampled so the grain survives the 1024->1280 stretch
    // (FNAF1's v2.57 overlay). REMOVED DEVIATION: the invented "glitch"
    // (imgs 65/73/210 every ~7 s) — those images are the PUPPET (full body /
    // head) and the title dump never fires the static object's anims 12-15
    // (they are office cam events); that was the "Puppet appearing out of
    // nowhere" on the title.
    {
        u32 h = (u32)(int)(time / 0.09f) * 2654435761u + 7u;
        h ^= h >> 13;  h *= 3266489917u;  h ^= h >> 16;
        const u32 sAlpha = 255u - (50u + h % 100u);
        char name[32];
        Snprintf(name, sizeof(name), "img_%d", StaticFrame(time));
        PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
        if (t && t->texture && m_batch) {
            const f32 u1 = t->alignedWidth  ? (f32)t->origWidth  / (f32)t->alignedWidth  : 1.0f;
            const f32 v1 = t->alignedHeight ? (f32)t->origHeight / (f32)t->alignedHeight : 1.0f;
            m_batch->DrawPoint(t->texture, 0.0f, 0.0f, 1280.0f, 720.0f,
                               0.0f, 0.0f, u1, v1, (sAlpha << 24) | 0x00FFFFFFu);
        }
    }

    // ---- "blip flash 2" (img_68, fullscreen band flash): group 5 rolls
    // alterable[0] := Random(3) every 300 ms and groups 6/7 show it only on
    // 1; group 4 re-rolls its alpha := 200+Random(50) every 100 ms (very
    // faint, 0.02..0.22). Was 6 s / 2 s — the /50 annotation bug.
    {
        u32 hw = (u32)(int)(time / 0.3f) * 2654435761u + 11u;
        hw ^= hw >> 13;  hw *= 3266489917u;  hw ^= hw >> 16;
        if (hw % 3u == 1u) {
            u32 h = (u32)(int)(time / 0.1f) * 2654435761u + 13u;
            h ^= h >> 13;  h *= 3266489917u;  h ^= h >> 16;
            const u32 bAlpha = 255u - (200u + h % 50u);
            Draw(68, 0.0f, 0.0f, 1024.0f, 768.0f, (bAlpha << 24) | 0x00FFFFFFu);
        }
    }

    // logo (obj "Active", img_469, hotspot-corrected (96,39))
    Draw(469, 96.0f, 39.0f, 300.0f, 280.0f, 0xFFFFFFFF);

    // menu rows — dump layout positions (hotspot-corrected left/top):
    // new game 301 (86,437) 222x31 / continue 303 (86,507) 222x34 /
    // 6th night 298 (90,582) 252x42 / custom 438 (89,650) 339x42.
    // Continue is ALWAYS visible (dump groups 45-48 gate only the 6th
    // night+star1 by beatgame and custom+star2 by beat6). Star 3 (246,341)
    // needs the all-20 flag — not tracked yet, skipped.
    Draw(301,  86.0f, 437.0f, 222.0f,  31.0f, 0xFFFFFFFF);   // "new game"
    Draw(303,  86.0f, 507.0f, 222.0f,  34.0f, 0xFFFFFFFF);   // "continue"
    if (game.IsBeat5()) Draw(298,  90.0f, 582.0f, 252.0f,  42.0f, 0xFFFFFFFF);   // "6th night"
    if (game.IsBeat6()) Draw(438,  89.0f, 650.0f, 339.0f,  42.0f, 0xFFFFFFFF);   // "custom night"
    if (game.IsBeat5()) Draw(593,  94.0f, 341.0f,  57.0f,  55.0f, 0xFFFFFFFF);   // star 1
    if (game.IsBeat6()) Draw(593, 171.0f, 341.0f,  57.0f,  55.0f, 0xFFFFFFFF);   // star 2
    // the selector (dump "Active 4", img 229 at (33,512) with continue at
    // 507) rides the selected row (+5 px onto each row's y)
    {
        static const f32 kRowY[4] = { 442.0f, 512.0f, 587.0f, 655.0f };
        const i32 sel = game.GetOptionSelected();
        Draw(229,  33.0f, kRowY[sel],  43.0f,  26.0f, 0xFFFFFFFF);
    }

    // "Night N" under the Continue row (dump groups 51/52: night word 270 +
    // the night number counter at (185,567) show only while Continue is
    // selected; the counter value is the Ini level capped at 5, g58).
    // v2.66 (CNTR-proven): the counter's glyph list = [230..243] (the
    // alphabet 0-9-+.e, 14x17) — the digit 'N' = 230 + N.
    if (game.GetOptionSelected() == 1) {
        Draw(270,  97.0f, 549.0f,  63.0f,  22.0f, 0xFFFFFFFF);   // "Night" art
        const i32 lv = game.GetLastNight();
        Draw(230 + (lv < 1 ? 1 : (lv > 9 ? 9 : lv)),
             185.0f, 560.0f, 14.0f, 17.0f, 0xFFFFFFFF);
    }

    // footer — v2.67: ALL THREE rows are the dump's own art. img_294
    // "v 1.033" (25,733), img_631 "Press and hold delete to reset all
    // data." (334,732), img_253 "©2014 Scott Cawthon v 1.033" (790,730 —
    // the frame_1 "Active 6" instance; the old debug-font (c) line is gone).
    // The "Demo" tag (img_487) stays hidden in the full game (DEMO? == 0).
    DrawNat(294,  26.0f, 738.0f, 0xFFFFFFFF);   // v2.102: dump left/top
    DrawNat(631, 334.0f, 732.0f, 0xFFFFFFFF);
    DrawNat(253, 790.0f, 735.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- office (frame 3 "Frame 1", 1600x768, panning window) -------------

void FNaF2Render::RenderOffice(const FNaF2Game& game, f32 time, f32 pan, i32 sceneValue) {
    if (!m_batch || !m_pak) return;

    // v2.59: the scene selector drives the office view — dark office (35)
    // keeps the panned world; any hall/lit view (36/73/93/97/84/76/50/55/56/
    // 58/99) REPLACES the room image with its own full-frame art (the mask,
    // static, sprites and HUD still draw on top).
    bool hallView = false;
    if (sceneValue != 35 && sceneValue != 0) {
        const i32 img = FNaF2Game::SceneValueImg(sceneValue);
        if (img > 0) {
            char name[32];
            Snprintf(name, sizeof(name), "img_%d", img);
                PakLoadedTexture* t = m_pak->FindTexture(name);
            if (t && t->texture) {
                // v2.102: the scene cells are the SAME 1600x768 panorama as
                // the dark office (the dump's 'Active 16' animation cells),
                // so they have to scroll with the room — drawn un-panned
                // they showed the panorama's left edge, i.e. "another
                // office" pasted over the one the player is looking at.
                DrawWorld(img, 0.0f, 0.0f, 1600.0f, 768.0f, pan, 0xFFFFFFFF);
            }
            hallView = true;
        }
    }

    // v2.71: NO hand tint on the room. The dark-office look lives in the
    // dump's own art (the replay draws the frame with its stored
    // coefficients and the walls read clearly); lit states arrive as lit
    // scene images through the hall-view branch above, and darkness ramps
    // via the blackout mask below. The old 28% multiply double-darkened
    // the already-dark art into mud (the "not the office" complaint).
    const u32 worldCol = 0xFFFFFFFF;
    if (!hallView) {

    // layer 0 — the room
    DrawWorld( 92,   0.0f,   0.0f, 1600.0f, 768.0f, pan, worldCol);  // bg
    // v2.74: the dump's frame 3 groups 749-751 — the "lights" (img 507) and
    // the desk pumpkin (img 503, layer 1) show ONLY on Oct 31 with the
    // camera down; every other date hides them. The port drew the lights
    // unconditionally and never the pumpkin.
    const bool halloween = game.IsHalloween() && (game.GetViewing() == 0);
    if (halloween)
        DrawWorld(507,   0.0f,   0.0f, 1600.0f, 255.0f, pan, 0xFFFFFFFF);// "lights" strips
    // v2.114: img_218 ("Active 20") is NOT a wall piece — it is the NEW
    // FOXY's CAM-FEED sprite: dump group 372 hides it while viewing == 0
    // and groups 373-377 show it only when the monitor is up with him in
    // the viewed cam. RenderOffice runs ONLY with viewing == 0, so it
    // must never draw here; the monitor renderer owns this sprite.
    DrawWorld( 90, 105.0f, 361.0f,   92.0f, 141.0f, pan, 0xFFFFFFFF);// LEFT light button
    DrawWorld( 98, 1395.0f, 359.0f,  92.0f, 141.0f, pan, 0xFFFFFFFF);// RIGHT light button

    // layer 1 — the desk (the plushie row, the fan, the mic).
    // v2.113: the dump has VisibleAtStart = FALSE for every plushie (the
    // fan is the only desk object that is up from the start). Each one is
    // shown by a group that reads the "cupcake" object's alterable, which
    // group 654 fills from the INI keys c1..c10:
    //   toy bonnie <- alterable[1] = c2      bonnie  <- alterable[2] = c3
    //   BB          <- alterable[3] = c4      foxy    <- alterable[4] = c5
    //   chica       <- alterable[5] = c6      freddy  <- alterable[6] = c7
    //   cupcake     <- alterable[7] = c8      mic     <- alterable[8] = c9
    //   golden fred <- alterable[9] = c10
    // So on a fresh save (all the flags 0) the desk is BARE — the old
    // build drew the whole row unconditionally.
    DrawWorld(293, 568.0f, 332.0f, 851.0f, 435.0f, pan, worldCol);   // table fan
    if (game.GetChallengeBeat(1))   // c2
        DrawWorld(608, 1038.0f, 476.0f, 117.0f, 172.0f, pan, worldCol);  // toy bonnie
    if (game.GetChallengeBeat(2))   // c3
        DrawWorld(603, 754.0f, 472.0f, 116.0f, 173.0f, pan, worldCol);   // bonnie
    if (game.GetChallengeBeat(3))   // c4
        DrawWorld(610, 991.0f, 517.0f, 122.0f, 147.0f, pan, worldCol);   // BB
    if (game.GetChallengeBeat(4))   // c5
        DrawWorld(606, 810.0f, 515.0f, 133.0f, 154.0f, pan, worldCol);   // foxy
    if (game.GetChallengeBeat(5))   // c6
        DrawWorld(604, 675.0f, 512.0f, 131.0f, 144.0f, pan, worldCol);   // chica
    if (game.GetChallengeBeat(6))   // c7
        DrawWorld(601, 656.0f, 480.0f, 113.0f, 149.0f, pan, worldCol);   // freddy plush
    if (game.GetChallengeBeat(7))   // c8
        DrawWorld(555, 1122.0f, 509.0f,  84.0f, 147.0f, pan, worldCol);  // cupcake
    if (game.GetChallengeBeat(8))   // c9
        DrawWorld(612, 870.0f, 613.0f, 236.0f,  86.0f, pan, worldCol);   // mic
    if (game.GetChallengeBeat(9))   // c10
        DrawWorld(611, 1218.0f, 522.0f, 129.0f, 156.0f, pan, worldCol);  // golden fred
    // v2.102: the desk pumpkin — the dump's obj 219 (img 503) sits at
    // left/top (730,531), not at the instance point the old comment used
    if (halloween)
        DrawWorld(503, 730.0f, 531.0f, 161.0f, 149.0f, pan, 0xFFFFFFFF);
    // v2.102: the monitor-flip arrow strips are LAYER 4 objects in the
    // dump ("flip mask button" img 119 @ left 3, top 706; "flip panel
    // button" img 95 @ left 489, top 705) — layer 4 is the screen-fixed UI
    // layer, so they must NOT scroll with the room panorama. The old
    // DrawWorld(..., pan) made them slide away with the office.
    DrawNat(119,   3.0f, 706.0f, worldCol);   // the mask button
    DrawNat( 95, 489.0f, 705.0f, worldCol);   // the panel button
    }   // end of the panned room (skipped during hall views)

    // layer 2 — v2.112: office sprites from the encounter pipeline. Every
    // position and size below is the dump's own (FrameLayout of frame 3
    // "Frame 1" + the Images folder); the old values were hand-placed
    // approximations that also SQUASHED the art (Freddy was 480x300
    // instead of his 521x768 sprite).
    //
    // "freddy under table" (objInfo 144): the instance sits at (1074,769)
    // with the hotspot (260,767) -> the draw origin is (814,2); the events
    // only show/hide it (groups 355-357), they never move it.
    if (game.GetFreddyOfficeView())
        DrawWorld(512, 814.0f, 2.0f, 521.0f, 768.0f, pan, 0xFFFFFFFF);
    // "Active 19" (objInfo 139) is a CHILD of the table fan (parentHandle
    // 95): its relative origin (-266,-513) against the fan's instance
    // (568,766) lands at (302,253) — the toy Bonnie in the middle of the
    // office. The port drew him squashed (520x340) at (620,260).
    if (game.IsToyBonnieScare())
        DrawWorld(187, 302.0f, 253.0f, 645.0f, 895.0f, pan, 0xFFFFFFFF);
    // "Active 21" (objInfo 161) is BB in the office (the dump shows it in
    // group 465 when "balloon boy" is in office): the instance (430,466)
    // minus the hotspot (171,210) -> (259,256).
    if (game.HasBBInOffice())
        DrawWorld(221, 259.0f, 256.0f, 379.0f, 442.0f, pan, 0xFFFFFFFF);
    // v2.112/v2.114: the office does NOT show "Active 20" — the dump hides
    // it while viewing == 0 (group 372) and shows it only in the CAMERA
    // FEEDS with the new Foxy in them (groups 373-377: cam 11 -> cell 0 =
    // img 218, cam 10 -> cell 12 = img 217, cam 01/07 -> cell 14 = img 78,
    // cam 2 -> cell 13 = img 219). The old code drew those cells in the
    // office as "Mangle on the ceiling" (and the state that drove it was
    // never set anyway) — wrong character, wrong place. The sprite is
    // drawn by the monitor renderer now.
    // v2.115: the YELLOW BEAR — the dump's "yellowbear" (objInfo 179,
    // img_520): created by the event at (562,494) relative to the room
    // (so its draw origin is (310,242)) and shown in the office while
    // nothing is dangerous (g610). Lighting it with the flashlight gives
    // the golden freddy away (g613) -> the attack.
    if (game.HasYellowBear() && game.GetViewing() == 0 && !game.IsInDanger())
        DrawWorld(520, 310.0f, 242.0f, 505.0f, 505.0f, pan, 0xFFFFFFFF);
    // v2.115: the paper pals' drawing — the dump's "paperpal" (objInfo
    // 164, img_326) at its instance (972,192) minus the hotspot (-52,62)
    // -> (1024,130); it is shown in the office once they arrive (g481).
    if (game.HasPaperPals() && game.GetViewing() == 0 && !game.IsInDanger())
        DrawWorld(326, 1024.0f, 130.0f, 187.0f, 313.0f, pan, 0xFFFFFFFF);
    // danger darkening ("blackout" img_225): alpha ramps over the 300-frame
    // window. v2.112: the dump moves it to (0,0) relative to the
    // QuickBackdrop (group 380), and its natural size is 1048x787 — the
    // old draw stretched it over the whole 1600-wide panorama.
    {
        const f32 df = game.GetDangerDark();
        if (df > 0.0f) {
            f32 a = df / 300.0f; if (a > 0.85f) a = 0.85f;
            const u32 A = (u32)(a * 255.0f);
            DrawWorld(225, 0.0f, 0.0f, 1048.0f, 787.0f, pan, (A << 24) | 0x00FFFFFFu);
        }
    }

    // layer 3 — v2.71: NO idle static over the office. The office "static"
    // object's ink coefficient is event-driven in the dump (grp 29/30 re-roll
    // alt[0]=125+Random(50)/alt[1], act #65 sets coeff=(alt0+alt1)*alt2*alt3,
    // and alt[3] stays 0 in the plain office view (grp 363/364) -> the idle
    // office has NO noise overlay. The old title-recipe alpha (90..150
    // always on) drowned the room. The cam-glitch wave (the Puppet flash,
    // alt[4]/alt[5], grp 365-371) IS wired now (v2.143) — it renders on
    // the monitor (RenderMonitor), not over the office.
    (void)time;

    // v2.59: the mask overlay (dump "mask come down"/"mask"/"mask up")
    // v2.112: the WORN state is the last cell of the "mask come down"
    // animation — img 88, a full-screen 1024x768 frame. The old code drew
    // img 125 there, but that is the PHYSICAL mask lying on the desk
    // (objInfo 104, 1224x918, its instance sits at (163,801) — below the
    // screen; the dump only moves it over the view when the attack
    // starts, to (-100,-66) relative to the attack animation).
    {
        const i32 ms = game.GetMaskState();
        static const int kMaskDown[9] = { 140, 139, 138, 137, 136, 135, 134, 143, 88 };
        static const int kMaskUp[11]  = { 88, 143, 134, 135, 136, 137, 138, 139, 140, 133, 133 };
        if (ms == 1) {
            int fi = (int)(game.GetMaskT() * 45.0f); if (fi > 8) fi = 8;
            Draw(kMaskDown[fi], 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        } else if (ms == 2) {
            Draw(88, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        } else if (ms == 3) {
            int fi = (int)(game.GetMaskT() * 45.0f); if (fi > 10) fi = 10;
            Draw(kMaskUp[fi], 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        }
    }

    // v2.133: the MONITOR FLIP — the dump's "flip animation" (objInfo 97,
    // raised) and "flip down" (objInfo 98) objects, both fullscreen
    // 1024x768. The dump CREATES the flip object when the monitor button is
    // pressed (g147/g148), so the animation plays over the office while
    // the feed is not up yet. It sits on layer 0, AFTER the office art but
    // BEFORE the HUD layer (3).
    {
        const i32 fs = game.GetFlipState();
        if (fs != 0) {
            static const int kFlipUp[11] = {
                114, 97, 116, 99, 103, 104, 105, 106, 110, 112, 113
            };
            static const int kFlipDown[11] = {
                113, 112, 110, 106, 105, 104, 103, 99, 116, 97, 114
            };
            // the dump's cell speeds: "flip animation" 90, "flip down" 50
            const f32 period = (fs == 1) ? (100.0f / 90.0f / 60.0f)
                                         : (100.0f / 50.0f / 60.0f);
            int fi = (int)(game.GetFlipT() / period);
            if (fi < 0) fi = 0;
            if (fi > 10) fi = 10;
            Draw((fs == 1) ? kFlipUp[fi] : kFlipDown[fi],
                 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        }
    }

    // v2.67 (layout-proven): the FNAF2 office DOES carry a HUD on layer 3 —
    // the dump's own pieces (un-panned): "Night" word img_120 @(863,34),
    // the night counter @(996,58), the hour counter ("time of the night")
    // @(942,102), the "AM" art img_327 @(956,78). The counters' CNTR strips
    // = [101,124,126,131,146,147,149,150,167,169,170,171,172,173]
    // (alphabet 0-9-+.e). The monitor sits on the same layer above them, so
    // these read only in the office view.
    {
        static const int kHudStrip[14] = { 101, 124, 126, 131, 146, 147, 149,
                                           150, 167, 169, 170, 171, 172, 173 };
        DrawNat(120, 863.0f, 34.0f, 0xFFFFFFFF);                    // "Night"
        DrawCounterNat(game.GetNight(), kHudStrip, 996.0f, 58.0f, 0xFFFFFFFF);
        DrawNat(327, 956.0f, 78.0f, 0xFFFFFFFF);                    // "AM"
        DrawCounterNat(game.GetHour() == 0 ? 12 : game.GetHour(),
                       kHudStrip, 942.0f, 102.0f, 0xFFFFFFFF);
    }

    // v2.60: the office-side danger face ("danger 1", img_494/495, angry 496/497)
    if (game.IsMusicBoxDanger()) {
        const bool angry = game.GetMusicGauge() <= 200.0f;
        Draw(angry ? 497 : 495, 40.0f, 120.0f, 220.0f, 220.0f, 0xFFFFFFFF);
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- camera monitor (viewing 1..12) ------------------------------------
// v2.59: the feed image comes from the game's scene selector (the dump's
// "Active 16" value = viewing + lit? + presence); value 0 ("no matching
// view") KEEPS the previous feed image, exactly like the dump's unmatched
// states. Fallback = the pinned empty feed. Wide (1600px) feeds pan with
// the office pan, 1024-wide ones pin.

void FNaF2Render::RenderMonitor(const FNaF2Game& game, f32 time, f32 sinceSwitch, f32 pan,
                                i32 sceneValue, i32 lastSceneValue) {
    if (!m_batch || !m_pak) return;
    static const int kFeedImg[13] = {
        0, 174, 80, 83, 43, 38, 32, 51, 37, 117, 41, 76, 50
    };
    const i32 v = game.GetViewing();
    if (v < 1 || v > 12) return;

    i32 value = (sceneValue != 0) ? sceneValue : lastSceneValue;
    i32 img = (value > 0) ? FNaF2Game::SceneValueImg(value) : 0;
    if (img <= 0) img = kFeedImg[v];   // fallback: the pinned empty feed
    if (img > 0) {
        char name[32];
        Snprintf(name, sizeof(name), "img_%d", img);
        PakLoadedTexture* t = m_pak->FindTexture(name);
        if (t && t->texture) {
            if (t->origWidth > 1024)
                DrawWorld(img, 0.0f, 0.0f, (f32)t->origWidth, 768.0f, pan, 0xFFFFFFFF);
            else
                Draw(img, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        }
    }

    // v2.114: the NEW FOXY in the camera feeds. The dump's "Active 20"
    // (objInfo 149) is his sprite: its instance point sits at the world
    // origin with the hotspot (-637,0), so the art starts at x=637 in the
    // panorama (and pans with the feed). The groups pick the cell by the
    // camera he is in:
    //   cam 11 -> cell 0  = img 218 (899x389)
    //   cam 10 -> cell 12 = img 217 (606x398)
    //   cam 01 -> cell 14 = img 78  (750x313)
    //   cam 07 -> cell 14 = img 78
    //   cam 02 -> cell 13 = img 219 (332x591)
    // and the sprite is hidden while the movement-static burst is up
    // ("your view".alterable[1] != 0) — the burst is drawn over it
    // (the static object is on a higher layer).
    // NOTE: the port's C_NEW_FOXY slot IS the dump's "new foxy" (its AI
    // schedule matches g520-g528 exactly) — he is the Foxy that walks the
    // cams and comes down the west hall, not Mangle.
    {
        const i32 foxyRoom = game.GetCharRoom(FNaF2Game::C_NEW_FOXY);
        i32 cell = 0;
        switch (foxyRoom) {
            case FNaF2Game::R_CAM11: cell = 0;  break;   // img 218
            case FNaF2Game::R_CAM10: cell = 12; break;   // img 217
            case FNaF2Game::R_CAM1:  cell = 14; break;   // img 78
            case FNaF2Game::R_CAM7:  cell = 14; break;   // img 78
            case FNaF2Game::R_CAM2:  cell = 13; break;   // img 219
            default: cell = -1; break;
        }
        if (cell >= 0 && v == foxyRoom && game.GetMoveStatic() <= 0.0f) {
            static const int kCellImg[3]  = { 218, 219, 217 };
            static const int kCellW[3]    = { 899, 332, 606 };
            static const int kCellH[3]    = { 389, 591, 398 };
            const int idx = (cell == 0) ? 0 : (cell == 13 ? 1 : 2);
            DrawWorld(kCellImg[idx], 637.0f, 0.0f, (f32)kCellW[idx],
                      (f32)kCellH[idx], pan, 0xFFFFFFFF);
        }
    }

    // ---- layer 2: the static bursts. The dump's "static" object (objInfo
    // 8) is on layer 2 — UNDER the map layer (3), so the map, the plate and
    // the bezel are drawn OVER it. The feed-switch burst and the movement
    // burst (a character moved in the watched room -> "your view".
    // alterable[1] := 20+Random(100) -> the static's coefficient) both
    // use the dump's fullscreen static cells (332/334/328-331 @ 59.4 fps).
    if (sinceSwitch < 0.12f)
        Draw(StaticFrame(time), 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    if (game.GetMoveStatic() > 0.0f)
        Draw(StaticFrame(time), 0.0f, 0.0f, 1024.0f, 768.0f,
             (u32)((int)(game.GetMoveStatic() * 255.0f) << 24) | 0x00FFFFFFu);

    // ---- the MAP (layer 3, screen-fixed): panel img_2 (416x312) at its
    // instance (727,499) + 12 buttons img_16/img_17 (60x40) at their
    // instance positions; the selected cam shows the pressed look.
    // v2.67: the per-cam name plates are the dump's OWN images 19..30
    // ("Active 3".."Active 14" objects on the same layer, each riding its
    // button) — the debug-font numbers are gone.
    // v2.102: the draw origin is the instance point MINUS the image
    // hotspot: the map panel img_2 @ (727,499) hot (182,152) -> (545,347),
    // the cam buttons img_16/17 hot (30,20) -> the point minus (30,20).
    // The port used the instance points, so the whole map sat 182/152 px
    // (and the buttons 30/20 px) off.
    Draw(2, 545.0f, 347.0f, 416.0f, 312.0f, 0xFFFFFFFF);
    {
        static const struct { int cam; float x, y; } kButtons[12] = {
            { 1,  572.0f, 537.0f }, { 2,  704.0f, 538.0f },
            { 3,  572.0f, 471.0f }, { 4,  707.0f, 471.0f },
            { 5,  578.0f, 631.0f }, { 6,  693.0f, 631.0f },
            { 7,  728.0f, 411.0f }, { 8,  573.0f, 400.0f },
            { 9,  885.0f, 370.0f }, { 10, 817.0f, 489.0f },
            { 11, 920.0f, 445.0f }, { 12, 903.0f, 538.0f },
        };
        for (int i = 0; i < 12; ++i) {
            Draw(kButtons[i].cam == v ? 17 : 16,
                 kButtons[i].x, kButtons[i].y, 60.0f, 40.0f, 0xFFFFFFFF);
        }
        // the label plates at their dump instance points (camera-matched):
        static const struct { int img; float x, y; } kLabel[12] = {
            { 19, 579.0f, 544.0f }, { 20, 711.0f, 545.0f },
            { 21, 579.0f, 478.0f }, { 22, 714.0f, 478.0f },
            { 23, 585.0f, 638.0f }, { 24, 700.0f, 638.0f },
            { 25, 735.0f, 416.0f }, { 26, 580.0f, 407.0f },
            { 27, 892.0f, 376.0f }, { 28, 824.0f, 495.0f },
            { 29, 927.0f, 452.0f }, { 30, 910.0f, 546.0f },
        };
        for (int i = 0; i < 12; ++i)
            DrawNat(kLabel[i].img, kLabel[i].x, kLabel[i].y, 0xFFFFFFFF);
    }

    // the dump's "Active 2" (img 20) is a SMALL noise patch at (711,545) in
    // the camera view (frame 3, layer 3: shown while "viewing" > 0) — not a
    // wash. It sits BEFORE the name plate and the bezel in the layer order.
    Draw(20, 711.0f, 545.0f, 31.0f, 25.0f, 0xFFFFFFFF);

    // v2.143: the Puppet cam flash — the "static" object's anims 12-15
    // (img 65 / 73 / 210 / 216). While the cams show Mangle's room the
    // flash window is armed (group 609); a 2%/frame roll per group
    // (365-368) blinks one of the Puppet frames over the feed for ONE
    // frame at a randomized ink (group 370), then the noise returns
    // (group 369). Drawn before the name plate and the bezel, like the
    // noise patch.
    if (game.GetGlitchImg() > 0) {
        const u32 A = (u32)(game.GetGlitchAlpha() * 255.0f);
        Draw(game.GetGlitchImg(), 0.0f, 0.0f, 1024.0f, 768.0f,
             (A << 24) | 0x00FFFFFFu);
    }

    // v2.132: the dump's camera name plate — "Active 14" (objInfo 75) sits
    // above the map and its animation follows the "viewing" counter (the
    // dump's groups 17..28: cam 1 -> anim 0, cam 2 -> anim 12 ... cam 12 ->
    // anim 24). The port never drew it, so the monitor had no "CAM 07"
    // caption over the map.
    {
        static const int kPlate[12] = {
            46, 47, 48, 49, 52, 53, 54, 55, 56, 57, 60, 61
        };
        DrawNat(kPlate[v - 1], 553.0f, 307.0f, 0xFFFFFFFF);
    }

    // v2.132: "Active 15" (objInfo 76) — the frame around the feed, shown
    // while the monitor is up (the dump's groups 2/3 hide it with the map
    // when the monitor is down). It is the dump's own bezel art (img 44,
    // 1024x768, mostly transparent).
    DrawNat(44, 0.0f, 0.0f, 0xFFFFFFFF);

    // CAM 11 (Prize Corner): the MUSIC BOX at its dump spots — the button
    // img_251 (357,566), the "Wind Up Music Box" plate img_472 (364,577)
    // and the "click & hold" plate img_486 (357,635) — all SHOWN only while
    // viewing cam 11 (dump groups 488/489 hide them otherwise). The gauge
    // is the dump's icon counter ("music box counter", 22 cells at
    // (292,590): the strip runs from the full-moon to the empty shell —
    // value scale 0..2000 -> cell 0..20). The danger faces ("danger 1"/
    // angry pair) at their dump point (884,449) once the Puppet is loose.
    if (v == 11) {
        Draw(251, 357.0f, 566.0f, 156.0f, 65.0f, 0xFFFFFFFF);
        DrawNat(472, 364.0f, 577.0f, 0xFFFFFFFF);
        DrawNat(486, 357.0f, 635.0f, 0xFFFFFFFF);
        static const int kGauge[22] = {
            502, 525, 526, 527, 528, 529, 530, 531, 532, 533, 534,
            535, 536, 537, 538, 539, 540, 541, 542, 543, 544, 545
        };
        int cell = (int)(game.GetMusicGauge() / 2000.0f * 21.0f);
        if (cell < 0) cell = 0; if (cell > 21) cell = 21;
        DrawNat(kGauge[cell], 292.0f, 590.0f, 0xFFFFFFFF);
        if (game.IsMusicBoxDanger()) {
            const bool angry = game.GetMusicGauge() <= 200.0f;
            DrawNat(angry ? 490 : 308, 884.0f, 449.0f, 0xFFFFFFFF);
        }
    }

    // v2.66: the FNAF2 monitor shows no text in the original — no cam
    // label, no clock, no battery (the map's own buttons carry the state;
    // the per-cam labels are dumped images to wire in the label pass).

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}
// v2.59: the jumpscare — "attack animation" values 12..21 (anim per attacker,
// dump g440-449) drawn full-screen over whatever is underneath. Frame lists
// verbatim from the FNAF2 application.json (h=156).
void FNaF2Render::DrawAttack(const FNaF2Game& game) {
    if (!m_batch) return;
    static const int kFrames[10][16] = {
        { 377,365,379,367,368,369,370,371,372,373,374,375,376,0,0,0 },
        { 744,729,746,731,732,733,734,735,736,737,738,739,740,741,742,743 },
        { 458,447,460,449,450,451,452,453,454,455,456,457,0,0,0,0 },
        { 401,385,386,388,389,390,391,392,393,394,395,396,397,398,0,0 },
        { 712,700,714,702,703,704,705,706,707,708,709,710,711,0,0,0 },
        { 757,745,759,747,748,749,750,751,752,753,754,755,756,0,0,0 },
        { 446,414,448,415,416,419,420,421,422,423,424,445,0,0,0,0 },
        { 812,387,814,404,785,792,802,803,804,805,806,807,808,809,810,811 },
        { 515,195,517,313,315,316,317,318,324,340,342,343,345,347,514,0 },
        { 320,246,516,247,248,249,250,306,310,311,312,314,319,0,0,0 },
    };
    static const i32 kCount[10] = { 13, 16, 12, 14, 13, 13, 12, 16, 15, 13 };
    static const i32 kSpd[10]   = { 50, 50, 40, 60, 50, 40, 40, 50, 50, 50 };
    // v2.143: the bank's repeat/backTo per sequence — repeat 0 plays one
    // pass and holds (ids 1/3/7); repeat 1 loops back to the `backTo` cell
    // for a second pass before the jump (the dump's g450-458 exits)
    static const i32 kBack[10]  = { 7, 7, 7, 0, 7, 7, 7, 6, 13, 0 };
    const i32 anim = game.GetScareAnim();
    if (anim < 12 || anim > 21) return;
    const i32 idx = anim - 12;
    const f32 fps = (f32)kSpd[idx] * 0.6f;
    int fi = (int)(game.GetScareTimer() * fps);
    if (fi < 0) fi = 0;
    if (fi >= kCount[idx]) {
        const i32 tail = kCount[idx] - kBack[idx];   // the repeat-pass length
        fi = kBack[idx] + (fi - kCount[idx]) % tail; // the second pass, then loop
    }
    Draw(kFrames[idx][fi], 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
}

// ===========================================================================
// v2.62 — the rest of the dump's frame flow + the 8-bit minigames.
// Coordinates from the frame layouts; the anim-cell art that the dumper
// could not split into separate images (night names, the 5->6 roll, walk
// cycles) stands in as labeled debug-font/approximation stops.
// ===========================================================================

void FNaF2Render::RenderAd() {
    // frame 8: the HELP WANTED newspaper, fullscreen
    Draw(272, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderCard(const FNaF2Game& game) {
    // frame 2: the "12:00 AM / Nst Night" card (429 @ 512,374) — the
    // per-night cells ARE in application.json (objInfo 45 anims 0/12-17):
    // night 1->429, 2->430, 3->431, 4->436, 5->437, 6->426, 7->425.
    // v2.66: the dump position verbatim (hot 117,58 → topleft 395,316,
    // native 235x116) and the stray debug line is gone.
    static const i32 kNightCell[7] = { 429, 430, 431, 436, 437, 426, 425 };
    const i32 n = game.GetNight();
    const i32 cell = kNightCell[(n < 1) ? 0 : (n > 7 ? 6 : n - 1)];
    Draw(cell, 395.0f, 316.0f, 235.0f, 116.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderStatic() {
    // frame 4: the post-night static (img 361 fullscreen)
    Draw(361, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderNextDay(const FNaF2Game& game) {
    // frame 5: the "5 -> 6" roll IS in application.json (objInfo 224 anim 0,
    // 18 cells @ speed 10 = 6 fps = 3 s), ending on the "6"; the AM plate
    // (295 @ 595,363) sits beside it. The crowd cheer rides the anim end.
    static const i32 kRoll[18] = { 297, 297, 297, 290, 300, 302, 304, 309, 309,
                                   309, 309, 309, 433, 336, 335, 427, 364, 432 };
    Draw(295, 595.0f, 363.0f, 179.0f, 84.0f, 0xFFFFFFFF);
    int fi = (int)(game.GetCardTimer() * 6.0f);          // speed 10 -> 6 fps
    if (fi < 0) fi = 0;
    if (fi > 17) fi = 17;                                // hold the last cell
    Draw(kRoll[fi], 415.0f, 363.0f, 57.0f, 86.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// v2.76: the frame transition overlay — a black fullscreen quad (the dump's
// STDT/FADE). Drawn by the module AFTER the screen, outside the perspective
// capture, so it covers the whole frame flat.
void FNaF2Render::DrawFade(f32 alpha) {
    if (!m_batch || alpha <= 0.0f) return;
    u32 a = (u32)(alpha * 255.0f);
    if (a > 255u) a = 255u;
    m_batch->DrawSolid(0.0f, 0.0f, 1280.0f, 720.0f, (a << 24));
}

void FNaF2Render::RenderDream(const FNaF2Game& game, f32 time) {
    // frame 13: the 2500x768 panning room (616), the slumped pair
    // (609 Bonnie @243 / 614 Chica @2348), the night props, the static
    // flicker and the slow blackout. v2.66: the dump's OWN perspective
    // wraps this layer (frame 13 "Perspective" obj 300 @ (0,0): object
    // 1024x768, EDATA zoom=200 curve=4) — the dream's mild bend.
    s_rawCapture = true;                    // the warp samples the capture
    m_batch->BeginSceneCapture(0xFF000000); // in screen space
    const f32 pan = game.GetDreamPan();
    DrawWorld(616, 0.0f, 0.0f, 2500.0f, 768.0f, pan, 0xFFFFFFFF);
    // v2.75: the "mask" object (dump frame 13, layer 1, instance (-74,-50),
    // 1200x900, single frame 619) — the huge dark Freddy mask with the two
    // glowing eyes that IS the dream's signature image. The port never drew
    // it (the user's "in the dream it's a Freddy mask, not static").
    DrawWorld(619, -74.0f, -50.0f, 1200.0f, 900.0f, pan, 0xFFFFFFFF);
    // the slumped pair — dump anims 0 = [609,615,592] / [614,613,617] @
    // speed 50 (30 fps); the port drew one static cell of each.
    {
        static const int kBonnie[3] = { 609, 615, 592 };
        static const int kChica[3]  = { 614, 613, 617 };
        const f32 period = 100.0f / 50.0f / 60.0f;      // speed 50 -> 30 fps
        const int fi = (int)(time / period) % 3;
        DrawWorld(kBonnie[fi], 243.0f, 300.0f, 400.0f, 460.0f, pan, 0xFFFFFFFF);
        DrawWorld(kChica[fi], 2348.0f, 300.0f, 400.0f, 460.0f, pan, 0xFFFFFFFF);
    }
    if (game.GetNight() == 4)
        DrawWorld(624, 1514.0f, 340.0f, 220.0f, 300.0f, pan, 0xFFFFFFFF);  // golden Freddy
    if (game.GetNight() == 5) {
        // the Puppet slides toward the anchor (dump groups 26/27)
        const f32 px = 2170.0f - pan;
        if (px > -300.0f && px < 1330.0f)
            DrawWorld(626, 2170.0f, 330.0f, 260.0f, 420.0f, pan, 0xFFFFFFFF);
    }
    m_batch->EndSceneCapture();
    s_rawCapture = false;
    {   // vc100 (XDK) has no braced-init args: explicit local
        SpriteBatch::PerspGeom g;
        g.objW = 1024.0f; g.objH = 768.0f; g.orgX = 0.0f; g.orgY = 0.0f;
        g.winW = 1280.0f; g.winH = 720.0f;
        m_batch->SetPerspectiveGeometry(g);
    }
    m_batch->DrawPerspective(200.0f, 384.0f, 4.0f);
    // the static flicker — the dump's "Active 3" (obj 306, anim 0 = [361,
    // 357, 363] @ speed 50 = 30 fps, position (0,0), fullscreen 1024x768).
    //
    // v2.75 BUG FIX: the port used the dump's COEFFICIENT as the alpha
    // (250/225/100 -> nearly opaque), so the dream was a wall of noise and
    // the room was invisible. CFT's coefficient is INVERTED: alpha =
    // (255 - c) / 255 — the same mapping F1's title/band static use (and
    // the user verified in F1). The dump's groups 8-13 set it:
    //   alterable[0] <= 6 -> 250; == 7/8/9 -> 225+Random(50);
    //   == 10 -> 100+Random(100)
    // with alterable[0] re-rolled to Random(10)+1 every 100 ms (the game's
    // m_rareRoll). A comma expression is a SUM (F1's verified reading).
    {
        static const int kStaticFrames[3] = { 361, 357, 363 };
        const f32 animPeriod = 100.0f / 50.0f / 60.0f;   // speed 50 -> 30 fps
        const int fi = (int)(time / animPeriod) % 3;
        const i32 roll = game.GetRareRoll();
        const u32 win = (u32)(int)(time / 0.1f);
        u32 h = win * 2654435761u + 11u;
        h ^= h >> 13;  h *= 3266489917u;  h ^= h >> 16;
        u32 coeff;
        if (roll <= 6)      coeff = 250u;                    // group 8
        else if (roll <= 9) coeff = 225u + (h % 50u);        // groups 9-11
        else                coeff = 100u + (h % 100u);       // group 12
        const u32 a = (coeff >= 255u) ? 0u : (255u - coeff);
        Draw(kStaticFrames[fi], 0.0f, 0.0f, 1024.0f, 768.0f,
             (a << 24) | 0x00FFFFFFu);
    }
    // the blackout fade
    if (game.GetBlackout() > 0.5f) {
        const u32 a = (u32)game.GetBlackout();
        Draw(225, 0.0f, 0.0f, 1024.0f, 768.0f, (a << 24) | 0x00FFFFFFu);
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderError(bool second) {
    // dump frame 14 "error" / frame 15 "error 2": the Active object carries a
    // SMALL white-on-black TEXT strip (img 628 = 105x19, "IT'S ME"; img 630 =
    // 43x13) at the frame's instance point (20,16) / (30,12).
    // v2.75 BUG FIX: the port drew them at 512x384 — a ~5x / ~12x stretch
    // (the user's "IT'S ME was stretched" report).
    if (second) Draw(630, 30.0f, 12.0f, 43.0f, 13.0f, 0xFFFFFFFF);
    else        Draw(628, 20.0f, 16.0f, 105.0f, 19.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderEnd(i32 which) {
    const i32 img = (which == 5) ? 587 : (which == 6) ? 590 : 622;
    Draw(img, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderCustomize(const FNaF2Game& game) {
    // v2.67: frame 12 "customize" rebuilt 1:1 from the dump layout — the
    // 2x5 icon grid, per-column arrows, the TEN AI counters (CNTR strip
    // [547,548,549,550,552,553,554,580..586], alphabet 0-9-+.e native cells)
    // at their instance points, the mode row ("mode" is the frame's Text
    // object — the preset names come from the dump's own set-text actions),
    // READY and the beaten-challenge star (img 593; "did challenge" gets
    // alt[0] := Ini["c"+mode] in group 46 — shown here when the flag is 1).
    // The debug-font number/mode/ALL-20/1987 texts are gone ("1987" and
    // "all are 20" are parked counters in the dump — never drawn).
    static const i32 kIcons[10]  = { 551, 339, 338, 341, 344, 352, 346, 576, 577, 578 };
    static const f32 kIconX[10]  = { 68, 252, 436, 622, 814,  64, 250, 432, 616, 806 };
    static const f32 kIconY[10]  = { 78,  78,  78,  80,  80, 342, 340, 342, 340, 340 };
    static const f32 kNumX[10]   = { 153, 337, 520, 714, 904, 154, 337, 522, 708, 900 };
    static const f32 kNumY[10]   = { 315, 315, 316, 315, 316, 603, 602, 603, 600, 601 };
    static const f32 kArrowL[10][2] = {
        { 57, 262 }, { 242, 262 }, { 427, 263 }, { 620, 262 }, { 812, 263 },
        { 62, 552 }, { 246, 552 }, { 428, 552 }, { 614, 552 }, { 806, 552 }
    };
    static const f32 kArrowR[10][2] = {
        { 164, 262 }, { 347, 262 }, { 531, 263 }, { 723, 262 }, { 915, 263 },
        { 165, 552 }, { 349, 552 }, { 531, 552 }, { 717, 552 }, { 909, 552 }
    };
    static const int kAIStrip[14] = { 547, 548, 549, 550, 552, 553, 554,
                                      580, 581, 582, 583, 584, 585, 586 };
    Draw(524, 68.0f, 18.0f, 384.0f, 44.0f, 0xFFFFFFFF);    // "Customize Night"
    Draw(558, 97.0f, 631.0f, 822.0f, 29.0f, 0xFFFFFFFF);   // difficulty legend
    const i32 sel = game.GetCustomRow();   // v2.74: the customize cursor is its own
    for (i32 i = 0; i < 10; ++i) {
        const u32 tint = (sel == i) ? 0xFF50A0FF : 0xFFFFFFFF;
        DrawNat(kIcons[i], kIconX[i], kIconY[i], tint);
        DrawNat(557, kArrowL[i][0], kArrowL[i][1], 0xFFFFFFFF);
        DrawNat(556, kArrowR[i][0], kArrowR[i][1], 0xFFFFFFFF);
        DrawCounterNat(game.GetCustomAI(i), kAIStrip, kNumX[i], kNumY[i], tint);
    }
    // v2.68: the ten NAME plates (backdrop strips 575/348/349/350/351 +
    // 353/354/355/356/573). They are Backdrop-type objects — the dump's
    // left/top for the bottom row is junk (hotX ~ -519 parks them past the
    // frame edge; the frame replay visibly misplaces them); Backdrop cells
    // sit at plain x,y and those match the icon columns. Backdrops take no
    // ink effects in the runtime — always full white, no selection tint.
    static const struct { int img; f32 x, y; } kNames[10] = {
        { 575,  76, 225 }, { 348, 262, 227 }, { 349, 450, 227 },
        { 350, 648, 228 }, { 351, 864, 231 },
        { 353,  76, 479 }, { 354, 260, 485 }, { 355, 452, 487 },
        { 356, 630, 489 }, { 573, 818, 483 },
    };
    for (i32 i = 0; i < 10; ++i)
        DrawNat(kNames[i].img, kNames[i].x, kNames[i].y, 0xFFFFFFFF);
    // the challenge mode row: arrows (dump 595/602) + the Text object
    // "mode" at (69,676) — the preset strings are the dump's act-#88 text.
    DrawNat(602, 159.0f, 700.0f, 0xFFFFFFFF);
    DrawNat(595, 696.0f, 700.0f, 0xFFFFFFFF);
    {
        static const char* const kModes[10] = {
            "20/20/20/20", "New and Shiny", "Double Trouble", "Night of Misfits",
            "Foxy Foxy", "Ladies Night", "Freddy's Circus", "Cupcake Challenge",
            "Fazbear Fever", "Golden Freddy"
        };
        const i32 mode = game.GetCustomMode();
        if (mode >= 1 && mode <= 10 && m_text) {
            // v2.138: the dump's "mode" Text object (font 13) asks for OCR A
            // Extended - the preset names are drawn in that face.
            FaceScope fs(m_text, FontFace::OcrAExtended);
            m_text->DrawText((int)((69.0f * kScale + kOffsetX)), (int)(676.0f * kScale),
                             kModes[mode - 1], 0xFFB0B0B0);
        }
        if (mode >= 1 && mode <= 10 && game.GetChallengeBeat(mode - 1)) {
            // dump: "did challenge" + "did challenge 2" toggle TOGETHER —
            // a beaten preset wears a star on BOTH sides of the mode row
            DrawNat(593, 90.0f, 697.0f, 0xFFFFFFFF);
            DrawNat(593, 741.0f, 697.0f, 0xFFFFFFFF);
        }
    }
    Draw(546, 823.0f, 696.0f, 186.0f, 58.0f, 0xFFFFFFFF);  // READY

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderRare(i32 which) {
    const i32 img = (which == 1) ? 625 : (which == 2) ? 623 : 627;
    Draw(img, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderGameOver() {
    // frame 6: the withered Freddy face + the "Game Over" plate
    Draw(226, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    // v2.102: the dump's 'Active' img_228 sits at the instance (180,700)
    // with the hot spot (-244,-10) -> the draw origin is (424,710), and
    // the plate's own size is 206x27.
    DrawNat(228, 424.0f, 710.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- the 8-bit minigames ------------------------------------------------

void FNaF2Render::RenderEightBit(const FNaF2Game& game) {
    // frame 19 SAVETHEM: the fixed-screen room re-dressed per grid cell
    const FNaF2MgState& mg = game.Mg();
    Draw(636, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    // the border walls (dump: 639/640 strips on all four edges)
    Draw(639,  -2.0f,  -8.0f, 1024.0f, 84.0f, 0xFFFFFFFF);
    Draw(639,  -2.0f, 680.0f, 1024.0f, 84.0f, 0xFFFFFFFF);
    Draw(640,  -2.0f,  80.0f, 30.0f, 570.0f, 0xFFFFFFFF);
    Draw(640, 926.0f,  79.0f, 30.0f, 570.0f, 0xFFFFFFFF);
    // the per-room dressing (v2.148: the dump's frame-19 groups, table
    // driven — the old hard-coded room lists were wrong for two rooms)
    const i32 h = mg.h, v = mg.v;
    const HubRoomDress& dr = HubDressOf(v, h);
    if (dr.props & 1) {          // the party tables (two per room)
        Draw(652, 294.0f, 190.0f, 90.0f, 60.0f, 0xFFFFFFFF);
        Draw(652, 737.0f, 190.0f, 90.0f, 60.0f, 0xFFFFFFFF);
        Draw(652, 737.0f, 410.0f, 90.0f, 60.0f, 0xFFFFFFFF);
        Draw(652, 294.0f, 410.0f, 90.0f, 60.0f, 0xFFFFFFFF);
    }
    if (dr.props & 2) Draw(655, 720.0f, 420.0f, 60.0f, 70.0f, 0xFFFFFFFF);  // the fan
    if (dr.props & 4) Draw(660, 523.0f, 296.0f, 190.0f, 100.0f, 0xFFFFFFFF); // the stage
    if (dr.props & 32) {
        Draw(656, 184.0f, 524.0f, 70.0f, 70.0f, 0xFFFFFFFF);   // dead chica
        Draw(657, 280.0f, 288.0f, 70.0f, 70.0f, 0xFFFFFFFF);   // dead bonnie
        Draw(658, 832.0f, 190.0f, 70.0f, 70.0f, 0xFFFFFFFF);
    }
    if (dr.props & 16) Draw(659, 500.0f, 600.0f, 50.0f, 50.0f, 0xFFFFFFFF);  // trash
    if (dr.props & 8)  Draw(662, 700.0f, 250.0f, 60.0f, 60.0f, 0xFFFFFFFF);  // checker
    if (dr.props & 64) Draw(665, (f32)mg.heX, (f32)mg.heY, 60.0f, 80.0f, 0xFFFFFFFF);
    if (dr.props & 128) Draw(664, 704.0f, 400.0f, 44.0f, 50.0f, 0xFFFFFFFF);  // the gift
    // the room's barriers (641 up/down, 642 left/right) — the port never
    // drew them; the dump shows a different set per room
    if (dr.barriers & 1) Draw(641, 308.0f,  -8.0f, 408.0f, 88.0f, 0xFFFFFFFF);  // up
    if (dr.barriers & 2) Draw(641, 308.0f, 684.0f, 408.0f, 88.0f, 0xFFFFFFFF);  // down
    if (dr.barriers & 4) Draw(642,   4.0f, 213.0f,  96.0f, 342.0f, 0xFFFFFFFF); // left
    if (dr.barriers & 8) Draw(642, 927.0f, 213.0f,  96.0f, 342.0f, 0xFFFFFFFF); // right
    // the blood spots (380) — four of them, per the dump's room sets
    if (dr.blood & 1) Draw(380, 316.0f, 308.0f, 30.0f, 30.0f, 0xFFFFFFFF);
    if (dr.blood & 2) Draw(380, 711.0f, 308.0f, 30.0f, 30.0f, 0xFFFFFFFF);
    if (dr.blood & 4) Draw(380, 316.0f, 468.0f, 30.0f, 30.0f, 0xFFFFFFFF);
    if (dr.blood & 8) Draw(380, 711.0f, 468.0f, 30.0f, 30.0f, 0xFFFFFFFF);
    // the NPCs
    if (mg.youCantOn) Draw(673, (f32)mg.youCantX, (f32)mg.youCantY, 40.0f, 56.0f, 0xFFFFFFFF);
    if (mg.manOn)     Draw(671, (f32)mg.manX, (f32)mg.manY, 46.0f, 70.0f, 0xFFFFFFFF);
    if (mg.gfOn)      Draw(669, (f32)mg.gfX, (f32)mg.gfY, 70.0f, 90.0f, 0xFFFFFFFF);
    if (mg.chaserOn)  Draw(675, (f32)mg.chX, (f32)mg.chY, 56.0f, 80.0f, 0xFFFFFFFF);
    // the player (8-bit Freddy 245 glued to the hit box)
    Draw(245, (f32)mg.px - 50.0f, (f32)mg.py - 55.0f, 99.0f, 100.0f, 0xFFFFFFFF);
    // the WASD hint rides above the player for the first 5 s (group 104)
    if (mg.t < 5.0f) Draw(646, (f32)mg.px - 40.0f, (f32)mg.py - 130.0f, 84.0f, 30.0f, 0xFFFFFFFF);

    // v2.146/v2.149: the dump's CRT overlay — the frame's top layer.
    // The positions are the dump's TOP-LEFT corners (the Active's stored
    // position is its HOTSPOT, so the corner = position - hotspot):
    //   "scanline"   (645, hot 517,15) @ (478,-46)  -> (-39,-61)
    //   "scanline 2" (647, hot 517,36) @ (500,-48)  -> (-17,-84)
    //   "scanline 3" (649, hot   0,16) jumps to a "blip spot"
    //                (hot 16,16 @ (-38, 39+42*k))     -> (-38, 23+42*k)
    //   "Active 2"   (650) is the full-screen dither veil on layer 2.
    // v2.149: the inks and the jump times are the dump's raw ms.
    {
        const u32 ia = mg.crtInkA > 255 ? 255 : mg.crtInkA;
        const u32 ib = mg.crtInkB > 255 ? 255 : mg.crtInkB;
        const u32 id = mg.crtInkD > 255 ? 255 : mg.crtInkD;
        const u32 ic = mg.crtInkC > 255 ? 255 : mg.crtInkC;
        Draw(645, -39.0f, -61.0f, 1104.0f, 32.0f, (ia << 24) | 0x00FFFFFFu);
        Draw(647, -17.0f, -84.0f, 1104.0f, 78.0f, (ib << 24) | 0x00FFFFFFu);
        Draw(649, -38.0f, 23.0f + 42.0f * (f32)mg.crtLineA, 1104.0f, 32.0f,
             (id << 24) | 0x00FFFFFFu);
        // the dither veil (the "Active 2" object, layer 2)
        Draw(650, 0.0f, 0.0f, 1024.0f, 768.0f, (ic << 24) | 0x00FFFFFFu);
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderMgLoad() {
    // frame 21: black + the two loading bars
    Draw(636, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    Draw(678, 0.0f, 300.0f, 1076.0f, 40.0f, 0xFFFFFFFF);
    Draw(680, 0.0f, 420.0f, 1076.0f, 40.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// v2.149: the minigames' CRT overlay.
//
// The dump's objects (frame 23 "minigame 1"; frames 24/25 share them):
//   "scanline"   (649, hot   0,16) jumps to a "blip line" (hot 16,16 @
//                 (-32, 42+82*k)) every 300 ms  -> top-left (-32, 26+82*k)
//   "scanline 2" (691, hot   0,39) jumps every 500 ms -> (-32, 3+82*k)
//   "scanline 3" (721, hot   0,122) jumps every 500/260 ms during the
//   "scanline 4" (721, hot   0,122) catch fade      -> (-32, -80+82*k)
//   "scanline 5" (721, hot   0,122)
//   "Active 2"   (650) is the full-screen dither veil on layer 1.
// The strips are on the frame's BASE layer (under the actors); the veil is
// on layer 1 (over them).
void FNaF2Render::DrawMgCrtStrips(const FNaF2MgState& mg) {
    const u32 ia = mg.crtInkA > 255 ? 255 : mg.crtInkA;
    const u32 ib = mg.crtInkB > 255 ? 255 : mg.crtInkB;
    Draw(649, -32.0f, 26.0f + 82.0f * (f32)mg.crtLineA, 1104.0f, 32.0f,
         (ia << 24) | 0x00FFFFFFu);
    Draw(691, -32.0f, 3.0f + 82.0f * (f32)mg.crtLineB, 1104.0f, 78.0f,
         (ib << 24) | 0x00FFFFFFu);
    if (!mg.crtFadeOn) return;
    // the three dark bands of the catch fade
    Draw(721, -32.0f, -80.0f + 82.0f * (f32)mg.crtLineC, 1104.0f, 244.0f, 0xFFFFFFFF);
    Draw(721, -32.0f, -80.0f + 82.0f * (f32)mg.crtLineD, 1104.0f, 244.0f, 0xFFFFFFFF);
    Draw(721, -32.0f, -80.0f + 82.0f * (f32)mg.crtLineE, 1104.0f, 244.0f, 0xFFFFFFFF);
}

void FNaF2Render::DrawMgCrtVeil(const FNaF2MgState& mg) {
    const u32 ic = mg.crtInkC > 255 ? 255 : mg.crtInkC;
    Draw(650, 0.0f, 0.0f, 1024.0f, 768.0f, (ic << 24) | 0x00FFFFFFu);
}

void FNaF2Render::RenderMinigame(const FNaF2Game& game) {
    const FNaF2MgState& mg = game.Mg();
    const bool attack = (mg.attackT >= 0.0f);
    // the walk cycles (application.json, the player objects' anim 0):
    // mg1 [412,417]@speed5, mg2 [760], mg3 [722,726] — 3 fps waddles
    int walkFrame = 0;
    if (mg.game == 2)      walkFrame = ((int)(mg.t * 3.0f)) % 2;   // 412/417
    else if (mg.game == 4) walkFrame = ((int)(mg.t * 3.0f)) % 2;   // 722/726
    if (mg.game == 2) {
        // ---- frame 23 "minigame 1" (TAKE CAKE) ----
        // v2.149: the room is the dump's backdrop 636 (the CTF runtime
        // draws the backdrops BEHIND the frame's sprites — the ctfak
        // replay sorts them by layer instead, which buries the actors
        // under the opaque room image), then the wall pieces (the
        // frame's Backdrop objects), the actors, the CRT strips and the
        // dither veil.
        Draw(636, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);   // the room
        DrawNat(405, 162.0f, 202.0f, 0xFFFFFFFF);             // the left wall
        DrawNat(407, 162.0f, 616.0f, 0xFFFFFFFF);             // the floor
        DrawNat(405, 868.0f, 212.0f, 0xFFFFFFFF);             // the right wall
        DrawNat(410, 162.0f, 170.0f, 0xFFFFFFFF);             // the top-left
        DrawNat(413, 346.0f, 180.0f, 0xFFFFFFFF);             // the top-middle
        DrawNat(400, 458.0f, 171.0f, 0xFFFFFFFF);             // the top-right
        // the kids (application.json objInfo 393): 0=[692,685]@3fps content,
        // 12=[519,482]@6fps crying, 13=[693,696]@18fps past-20 — the real
        // sadness cells, picked per the kid's counter. The positions are
        // the dump's top-left corners (the stored position - the hotspot).
        static const f32 kKidX[6] = { 231.0f,231.0f,231.0f,717.0f,711.0f,707.0f };
        static const f32 kKidY[6] = { 221.0f,357.0f,489.0f,219.0f,351.0f,479.0f };
        for (i32 i = 0; i < 6; ++i) {
            i32 img = 692;
            if (mg.kidSad[i] >= 20)      { img = ((int)(mg.t * 18.0f) % 2) ? 696 : 693; }
            else if (mg.kidSad[i] >= 10) { img = ((int)(mg.t * 6.0f)  % 2) ? 482 : 519; }
            else                         { img = ((int)(mg.t * 3.0f)  % 2) ? 685 : 692; }
            DrawNat(img, kKidX[i], kKidY[i], 0xFFFFFFFF);
        }
        // the crying kid 2 (objInfo 394): idle [683,697]@1.5fps; the murder
        // reaction anim 14 = [683,713,716,717,718,701,720,719] @ speed 1
        if (mg.carStage >= 2) {
            static const i32 kReact[8] = { 683, 713, 716, 717, 718, 701, 720, 719 };
            int fi = (int)(mg.manStageT * 0.6f);
            if (fi < 0) fi = 0;
            if (fi > 7) fi = 7;
            DrawNat(kReact[fi], 345.0f, 59.0f, 0xFFFFFFFF);
        } else {
            DrawNat(((int)(mg.t * 1.5f) % 2) ? 697 : 683, 345.0f, 59.0f, 0xFFFFFFFF);
        }
        // the car (objInfo 395): the dump's car sprite (408x108) driving in
        // from the right (the frame-start position is (1029,17))
        if (mg.murder && mg.carStage >= 1)
            DrawNat(715, (f32)mg.carX, 17.0f, 0xFFFFFFFF);
        // the man (objInfo 396): the frame-start position (429,7)
        if (mg.carStage == 2) DrawNat(699, 429.0f, 7.0f, 0xFFFFFFFF);
        // the player — the "bear" object (objInfo 380), anim 16 [412,417];
        // its hotspot (61,62) rides on (px,py)
        DrawNat(walkFrame ? 417 : 412, (f32)mg.px - 61.0f, (f32)mg.py - 62.0f, 0xFFFFFFFF);
        // the bottom bar (objInfo 379) and the WASD hint (objInfo 364)
        DrawNat(698, 80.0f, 659.0f, 0xFFFFFFFF);
        if (mg.t < 5.0f) DrawNat(646, 396.0f, 212.0f, 0xFFFFFFFF);
        DrawMgCrtStrips(mg);               // v2.149: the base-layer strips
    } else if (mg.game == 3) {
        // ---- frame 24 "minigame 2" (GIVE GIFTS, GIVE LIFE) ----
        // The walls are the frame's Backdrop objects; the room image is
        // "Active 5" here — a regular Active on layer 1 at 39% alpha, so
        // it dims the actors (it is drawn after them).
        DrawNat(724,  66.0f,  97.0f, 0xFFFFFFFF);   // the left wall
        DrawNat(730,  64.0f, 712.0f, 0xFFFFFFFF);   // the floor
        DrawNat(724, 936.0f,  98.0f, 0xFFFFFFFF);   // the right wall
        DrawNat(727,  66.0f,  96.0f, 0xFFFFFFFF);   // the ceiling
        // the top bar (objInfo 425) and the score plates (the counters)
        DrawNat(723, 396.0f, 8.0f, 0xFFFFFFFF);
        // the four heads (objInfo 416-419)
        static const f32 kHeadX[4] = { 175.0f, 131.0f, 745.0f, 749.0f };
        static const f32 kHeadY[4] = { 149.0f, 531.0f, 127.0f, 517.0f };
        static const i32 kHeadImg[4] = { 728, 763, 762, 765 };
        for (i32 i = 0; i < 4; ++i) {
            if (!mg.phaseB || !mg.headGifted[i] || mg.kidSad[i] == 0)
                DrawNat(kHeadImg[i], kHeadX[i], kHeadY[i], 0xFFFFFFFF);
        }
        // the four "help" markers (objInfo 412) and the child (objInfo 420)
        static const f32 kHelpX[4] = { 169.0f, 145.0f, 771.0f, 771.0f };
        static const f32 kHelpY[4] = { 180.0f, 576.0f, 180.0f, 564.0f };
        for (i32 i = 0; i < 4; ++i)
            DrawNat(761, kHelpX[i], kHelpY[i], 0xFFFFFFFF);
        DrawNat(761, 477.0f, 366.0f, 0xFFFFFFFF);   // "child 5"
        // the man (objInfo 396) at the frame-start position
        DrawNat(699, 1149.0f, 189.0f, 0xFFFFFFFF);
        // the centre plate (objInfo 427)
        if (!mg.phaseB) DrawNat(779, 447.0f, 331.0f, 0xFFFFFFFF);
        // the player — the "bear" object (objInfo 408), anim 16 [760];
        // its hotspot (58,94) rides on (px,py)
        DrawNat(760, (f32)mg.px - 58.0f, (f32)mg.py - 94.0f, 0xFFFFFFFF);
        // the WASD hint (objInfo 364)
        if (mg.t < 5.0f) DrawNat(646, 396.0f, 158.0f, 0xFFFFFFFF);
        DrawMgCrtStrips(mg);               // v2.149: the base-layer strips
        // the room image over the actors (ink 100/255 = 39%)
        Draw(636, 0.0f, 0.0f, 1024.0f, 768.0f, 0x64FFFFFFu);
    } else {
        // ---- frame 25 "minigame 3" (FOXY'S PARTY) ----
        const f32 cam = (mg.px >= 1024) ? -1024.0f : 0.0f;
        // The 2048-wide world, the camera snaps at the x=1024 line (dump
        // groups 44/45). v2.149: the walls are the frame's Backdrop
        // objects at their dump positions; the room image is "Active 5"
        // (layer 1, 39% alpha) over the actors.
        DrawNat(724, cam + 66.0f,    97.0f, 0xFFFFFFFF);   // the left wall
        DrawNat(781, cam + 64.0f,   712.0f, 0xFFFFFFFF);   // the floor
        DrawNat(382, cam + 938.0f,  102.0f, 0xFFFFFFFF);   // the party wall
        DrawNat(778, cam + 68.0f,    96.0f, 0xFFFFFFFF);   // the ceiling
        // the two "Active 3" tables (objInfo 440)
        DrawNat(784, cam + 167.0f, 121.0f, 0xFFFFFFFF);
        DrawNat(784, cam + 678.0f, 121.0f, 0xFFFFFFFF);
        // the party guests (objInfo 444) — the dump's top-left corners
        static const f32 kKidsX[5] = { 1541.0f,1711.0f,1483.0f,1699.0f,1535.0f };
        static const f32 kKidsY[5] = { 155.0f,260.0f,342.0f,446.0f,532.0f };
        for (i32 i = 0; i < 5; ++i) {
            // the kids go silent on the second visit (group 57)
            const u32 tint = (mg.cycles >= 2) ? 0xFF808080 : 0xFFFFFFFF;
            DrawNat(794, cam + kKidsX[i], kKidsY[i], tint);
        }
        // the man (objInfo 433)
        if (mg.cycles >= 2) DrawNat(799, cam + 116.0f, 447.0f, 0xFFFFFFFF);
        // the arrow (objInfo 442) that starts the party
        if (mg.phase == 1 && mg.cycles < 2)
            DrawNat(787, cam + 741.0f, 510.0f, 0xFFFFFFFF);
        // the centre plate (objInfo 427)
        if (!mg.phaseB) DrawNat(779, cam + 447.0f, 331.0f, 0xFFFFFFFF);
        // the player — the "bear" object (objInfo 430), anim 16 [722,726];
        // its hotspot (83,94) rides on (px,py)
        DrawNat(walkFrame ? 726 : 722, (f32)mg.px + cam - 83.0f, (f32)mg.py - 94.0f,
                0xFFFFFFFF);
        // the WASD hint (objInfo 435)
        if (mg.t < 5.0f) DrawNat(646, cam + 402.0f, 508.0f, 0xFFFFFFFF);
        DrawMgCrtStrips(mg);               // v2.149: the base-layer strips
        // the room image over the actors (ink 100/255 = 39%)
        Draw(636, cam + 0.0f, 0.0f, 1024.0f, 768.0f, 0x64FFFFFFu);
    }
    // v2.149: the dither veil (the "Active 2" object) sits on layer 1, over
    // the actors — but UNDER the attack animation (the "attack animation"
    // object is created after it on the same layer).
    DrawMgCrtVeil(mg);
    // the scripted attack — the REAL frame lists from the "attack animation"
    // object (application.json): 20 = the car/man scare, 21 = the Puppet,
    // 15 = Foxy; fullscreen cells at speed*0.6 fps, then the load jump
    if (attack) {
        static const i32 kFrames[3][16] = {
            { 401, 385, 386, 388, 389, 390, 391, 392, 393, 394, 395, 396, 397, 398, 0, 0 },  // 15
            { 515, 195, 517, 313, 315, 316, 317, 318, 324, 340, 342, 343, 345, 347, 514, 0 },// 20
            { 320, 246, 516, 247, 248, 249, 250, 306, 310, 311, 312, 314, 319, 0, 0, 0 }     // 21
        };
        static const i32 kCount[3] = { 14, 15, 13 };
        static const i32 kSpd[3]   = { 60, 50, 40 };
        int idx = -1;
        if      (mg.attackAnim == 15) idx = 0;
        else if (mg.attackAnim == 20) idx = 1;
        else if (mg.attackAnim == 21) idx = 2;
        if (idx >= 0) {
            const f32 fps = (f32)kSpd[idx] * 0.6f;
            int fi = (int)(mg.attackT * fps);
            if (fi < 0) fi = 0;
            if (fi >= kCount[idx]) fi = kCount[idx] - 1;
            Draw(kFrames[idx][fi], 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        } else {
            Draw(361, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        }
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF2Render::RenderEndBars() {
    // frames 20/22: black + the two CRT bars
    Draw(636, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    Draw(678, 0.0f, 300.0f, 1076.0f, 40.0f, 0xFFFFFFFF);
    Draw(680, 0.0f, 420.0f, 1076.0f, 40.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

} // namespace fnaf
