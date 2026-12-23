/**
 * FNaF4Render.cpp: v2.61 — the FNAF4 renderer (title + the night loop).
 * Dump data: frame 1 "titlescreen" placement table + the bedroom frame 3
 * "level" (1300x768). The view overlays are the full-frame art of the
 * dump's animation tables: hall peeks 89/255 (shut doors 88/375), the
 * closet 422 with the Foxy stages 304/286/288/290 (Fredbear 266), the bed
 * 511 with the Freddy-counter states 492/805/806/807 (<=10), 423 (11-20),
 * 386 (21-30), 391 (>30), the walk darks (the animations 45/46/48/49/50/51,
 * 160/161/178/181/183/226, 57/56/55/54/53/52/121) + the closetcreak
 * (121/147/149/150/151/153/155/156/202/203/204) and the paranoia flash
 * 99. Jumpscares: 450/487/620 (img 180's anims), the bedroom attacks
 * 592/358/368, the bite 642.
 */

#include "FNaF4Render.h"
#include "FNaF4Game.h"
#include "FNaF4Cutscenes.h"   // v2.153: the generated cutscene world tiles
#include "PakLoader.h"
#include "PakText.h"   // v2.191: mod text entries with hardcoded fallback
#include "SpriteBatch.h"
#include "TextRenderer.h"
#include "XdkCompat.h"
#include <cstdio>
#include <cmath>     // fmod — the title leaves / minigame star twinkle
#include <cstring>   // strlen — the ending types the dump's talk-box lines

namespace fnaf {

// v2.71: declared at NAMESPACE scope, not inside the function bodies — a
// block-scope extern inside a member function is bound to the GLOBAL
// namespace by MSVC 2010 (g++ follows the standard and binds it to the
// enclosing namespace), so the block form linked under g++ but produced
// LNK2019 under vc100 (it wanted ::Fnaf4CsLineText(int) while
// src/FNaF4Game.cpp defines fnaf::Fnaf4CsLineText). Definitions live in
// src/FNaF4Game.cpp.
const char* Fnaf4CsLineText(i32 row);
u32         Fnaf4CsLineColor(i32 row);
const char* Fnaf4EndLineText(i32 row);
u32         Fnaf4EndLineColor(i32 row);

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
void FNaF4Render::DrawBars() {
    if (!m_batch) return;
    m_batch->DrawSolid(0.0f, 0.0f, kOffsetX, 720.0f, 0xFF000000u);
    m_batch->DrawSolid(1280.0f - kOffsetX, 0.0f, kOffsetX, 720.0f, 0xFF000000u);
}

// v2.160: the F4's native frame is 1024x768 and the port draws it
// uniformly scaled (kScale) with the 4:3 pillarbox (kOffsetX) — the LIVE
// text has to follow the same transform.  The old draws sat at the dump's
// native coordinates, i.e. ~160 px too far left on the screen.
static void F4DrawText(TextRenderer* t, f32 x, f32 y, const char* s, u32 c) {
    if (!t || !s) return;
    t->DrawText((i32)(x * kScale + kOffsetX), (i32)(y * kScale), s, c);
}

void FNaF4Render::Init(PakLoader* pak, SpriteBatch* batch, TextRenderer* text) {
    m_pak = pak; m_batch = batch; m_text = text;
}

void FNaF4Render::Draw(int handle, float fx, float fy, float fw, float fh, u32 color) {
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

// v2.67: native-size draw from the pak cell (plates / glyph strips)
void FNaF4Render::DrawNat(int handle, float fx, float fy, u32 color) {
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

// v2.67: Clickteam counter from its CNTR strip (alphabet 0-9-+.e cells);
// v2.69 anchor fix: the instance point is the string's BOTTOM-RIGHT corner —
// proven on frame_2 (the "Night" word art 121x65 @(41,31) ends flush left of
// the counter @(212,93)) and the frame_3 clock (the AM plate @(958,32) pairs
// with the hour counter @(947,68)).
void FNaF4Render::DrawCounterNat(int value, const int* strip, float fx, float fy,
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

void FNaF4Render::DrawWorld(int handle, float wx, float wy, float fw, float fh,
                            float pan, u32 color) {
    const f32 sx = s_rawCapture ? ((wx - pan) * kStretchX)
                                : ((wx - pan) * kScale + kOffsetX);
    if (sx >= 1280.0f || sx + (fw * kScale) <= 0.0f) return;
    char name[32];
    Snprintf(name, sizeof(name), "img_%d", handle);
    PakLoadedTexture* t = m_pak ? m_pak->FindTexture(name) : 0;
    if (!t || !t->texture || !m_batch) return;
    const f32 u1 = t->alignedWidth  ? (f32)t->origWidth  / (f32)t->alignedWidth  : 1.0f;
    const f32 v1 = t->alignedHeight ? (f32)t->origHeight / (f32)t->alignedHeight : 1.0f;
    m_batch->Draw(t->texture, sx, (wy * kScale), (fw * kScale), (fh * kScale),
                  0.0f, 0.0f, u1, v1, color);
}

// ---- title (frame 1 "titlescreen") -------------------------------------

void FNaF4Render::RenderDisclaimer() {
    // frame 0: the dump's legal splash = ONE centered banner (Active
    // img 962, 551x92); its String child sits off-screen in the export and
    // is never moved (the old red paragraphs were invented).
    // v2.74: the layout's hotspot-corrected left/top is (252,288) — the old
    // draw used the raw instance origin (248,284), 4 px off.
    Draw(962, 252.0f, 288.0f, 551.0f, 92.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// v2.74: frame 14 "test" (the test-room skip) and frame 15 (the nightmare
// jumpscare) were BLACK on screen — the dump has art for both.
void FNaF4Render::RenderTest() {
    if (!m_batch || !m_pak) return;
    Draw(1174, 162.0f, 173.0f,  99.0f,  90.0f, 0xFFFFFFFF);
    Draw(1174, 162.0f, 349.0f,  99.0f,  90.0f, 0xFFFFFFFF);
    Draw(1178, 302.0f, 193.0f, 549.0f,  65.0f, 0xFFFFFFFF);
    Draw(1180, 302.0f, 373.0f, 582.0f,  40.0f, 0xFFFFFFFF);
    Draw(1184, 460.0f, 653.0f, 144.0f,  15.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderNJScare() {
    if (!m_batch || !m_pak) return;
    Draw(1186, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderTitle(const FNaF4Game& game, f32 time) {
    if (!m_batch || !m_pak) return;
    const i32 optionSelected = game.GetOptionSelected();
    const bool beat5 = game.IsBeat5();

    // bg (Backdrop img_626 — the red sky)
    Draw(626, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    // the big heading (obj "title", img_658, hotspot-corrected (589,-2))
    Draw(658, 589.0f, -2.0f, 408.0f, 765.0f, 0xFFFFFFFF);

    // v2.186: the redline selector (img 746, 1024x50, frame 1 g21-24):
    // one full-width band, drawn 4 px below the selected row's hotspot top
    // (the redline's own instances sit off-screen; g21-24 set x to the row
    // object, i.e. the band slides to the selected row).
    static const f32 kRowTop[4] = { 379.0f, 425.0f, 470.0f, 517.0f };
    Draw(746, 0.0f, kRowTop[optionSelected & 3] - 25.0f, 1024.0f, 50.0f, 0xFF808080);

    // menu (hotspot-corrected left/top).
    static const struct { i32 img; f32 x, y, w, h; } kRows[4] = {
        { 730, 442.0f, 379.0f, 158.0f, 17.0f },   // "New Game"
        { 737, 442.0f, 425.0f, 151.0f, 17.0f },   // "Continue"
        { 738, 441.0f, 470.0f, 161.0f, 17.0f },   // "6th Night"
        { 731, 472.0f, 517.0f,  98.0f, 17.0f }    // "Extra"
    };
    for (i32 i = 0; i < 4; ++i) {
        u32 tint = 0xFFFFFFFF;
        if (i == 2 && !beat5) tint = 0xFF606060;         // locked (g46)
        if (i == 3 && !beat5) tint = 0xFF606060;         // locked too (g46)
        Draw(kRows[i].img, kRows[i].x, kRows[i].y, kRows[i].w, kRows[i].h, tint);
    }

    // v2.186: the beat stars (img 937, 75x75, frame 1 g51-54) — star N
    // shows when beat(4+N) == 1, at the layout left/top (14/94/174/254, 675).
    // The dump's g26 makes the redline pulse alpha 200..50; the stars
    // themselves are shown/hidden only, so a gentle twinkle on `time` is
    // the honest approximation of the title's idle animation.
    static const f32 kStarX[4] = { 14.0f, 94.0f, 174.0f, 254.0f };
    if (game.IsBeat5()) DrawNat(937, kStarX[0], 675.0f, 0xFFFFFFFF);
    if (game.IsBeat6()) DrawNat(937, kStarX[1], 675.0f, 0xFFFFFFFF);
    if (game.IsBeat7()) DrawNat(937, kStarX[2], 675.0f, 0xFFFFFFFF);
    if (game.IsBeat8()) DrawNat(937, kStarX[3], 675.0f, 0xFFFFFFFF);

    // v2.186: the six challenge dots (img 404/1204, 40x40, frame 1 g57-72):
    // visible when the INI s1..s6 flag is set (g60-66), hidden otherwise.
    static const struct { i32 img; f32 x; } kStars[6] = {
        { 404, 17.0f }, { 404, 69.0f }, { 404, 121.0f },
        { 404, 173.0f }, { 1204, 225.0f }, { 1204, 277.0f }
    };
    for (i32 i = 0; i < 6; ++i)
        if (game.IsStar(i + 1)) DrawNat(kStars[i].img, kStars[i].x, 636.0f, 0xFFFFFFFF);

    // v2.186: the demo badge (img 282, frame 1 g58) — shown while the
    // DEMO counter is set (the attract run).
    if (game.IsDemo()) DrawNat(282, 31.0f, 728.0f, 0xFFFFFFFF);

    // v2.186: the falling leaves (img 727, 50x50, frame 1 g16-18): the
    // dump creates a leaf at a "make leaf" trigger and walks it down
    // (alterable[0] grows, hide at alterable == 0, act #24). Conservative
    // approximation: the six layout leaves drift downward with `time` and
    // wrap at the bottom — no generator, just the visible fall.
    static const f32 kLeafX[6] = { 167.0f, 147.0f, 127.0f, 793.0f, 855.0f, 353.0f };
    for (i32 i = 0; i < 6; ++i) {
        const f32 y = 353.0f + fmod(time * (22.0f + (f32)i * 3.0f) + (f32)i * 110.0f, 600.0f);
        DrawNat(727, kLeafX[i], y, 0xFFD0D0D0);
    }

    // v2.186: the vertical bars (img 680, 2x832, frame 1 g14) — the nine
    // instances off the right edge fall at 400 px/frame-tick with alpha
    // 250->100; keep the two innermost visible as a slow curtain on the
    // right edge (the layout places them at x 1102..1118, just off-screen).
    for (i32 i = 0; i < 2; ++i) {
        const f32 y = -72.0f + fmod(time * 40.0f + (f32)i * 416.0f, 832.0f);
        DrawNat(680, 1000.0f + (f32)i * 12.0f, y, 0xFF909090);
    }

    // footer rows — v2.67: the dump's own art cells at their instance
    // spots: img 257 (398,733) "Press and hold DELETE…", img 964 (773,733)
    // the copyright banner, img 317 (979,712) the version badge.
    DrawNat(257, 398.0f, 733.0f, 0xFFFFFFFF);
    DrawNat(964, 773.0f, 733.0f, 0xFFFFFFFF);
    DrawNat(317, 979.0f, 712.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderDemo() {
    if (!m_batch || !m_pak) return;
    // frame 16 "demo": the single fullscreen Backdrop (img 313, 1024x768).
    Draw(313, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    DrawBars();
}

// ---- the between-night cards -------------------------------------------

void FNaF4Render::RenderNightStart(i32 night) {
    // frame 2 "what night": the fullscreen bedroom backdrop (img 654,
    // 1024x768 at (0,0), layer 0 — the bed with plush Fredbear) under the
    // dump's own row — the "Night" word art (img 670, 121x65 at (41,31)) +
    // the Night COUNTER (strip 685..698, alphabet 0-9-+.e, the white serif
    // 30x72 digits) at its instance (212,93) — bottom-right anchored, so the
    // digit row ends flush right of the word; the wipe band (img 676) it
    // plays behind and the corner clock icon (img 656, 38x39 at (960,706)).
    // No debug font left.
    DrawNat(654,   0.0f,   0.0f, 0xFFFFFFFF);
    DrawNat(676,   0.0f,  26.0f, 0xFFFFFFFF);
    DrawNat(670,  41.0f,  31.0f, 0xFFFFFFFF);
    static const int kNightStrip[14] = { 685, 686, 687, 688, 689, 690, 691,
                                         692, 693, 694, 695, 696, 697, 698 };
    DrawCounterNat(night, kNightStrip, 212.0f, 93.0f, 0xFFFFFFFF);
    DrawNat(656, 960.0f, 706.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderNightWin() {
    // frame 5 "night win": the frame draws ONLY the four num cells + the
    // colon (see RenderNightWinDigits) over black — nothing else (the old
    // "6 AM / night complete" debug caption is gone).

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- bedroom (frame 3 "level", 1300x768) --------------------------------

void FNaF4Render::RenderBedroom(const FNaF4Game& game, f32 time, f32 pan) {
    if (!m_batch || !m_pak) return;

    // v2.100: the bedroom base is img 16 — objInfo 60 "Active", the only
    // static full-room object of frame 3 "level" (1300x768 at (1,1), hot
    // (649,383), layer 0). The old img 4 is an ORPHAN: no object in any
    // FNAF4 frame references 4.png (checked across all 19 FrameLayout
    // dumps), and it is the brighter closet-spotlight variant — the real
    // idle bedroom is the dim img 16. The lit variants are separate
    // runtime layers: 'on4' img 547 (the closet light, g215) and 'off4'
    // img 539 (the turn-to-bed blackout, g209-212).
    // v2.121: the base's draw origin is (1,1) (the instance (650,384) minus
    // the hotspot (649,383)) — the port used (0,0).
    DrawWorld(16, 1.0f, 1.0f, 1300.0f, 768.0f, pan, 0xFFFFFFFF);

    // the walk darks — the dump's real animations, NOT a single
    // crossfaded still.  Each dark is a full-frame 1300x768 cell sequence
    // at speed 50 (30 fps): "dark left" [45,46,48,49,50,51] fades the
    // left band out (g17/g19), "dark right" [160,161,178,181,183,226]
    // the right band (g18/g20), "dark center" [57,56,55,54,53,52,121]
    // the centre (g87/g88).  The luminance check (left strip 61->0,
    // right strip 63->0, centre 162->0) confirms the fade-in/fade-out
    // reading: the darks only ever go DARKER.  A walk BACK (the player
    // returns from the door/closet/bed) plays the same cells in REVERSE
    // (the light comes back).  The dump's "carpet run" (1024x768, 30
    // cells) plays after the dark on the same walk, but its cells are
    // near-black at both ends with only a faint mid-walk lift — the
    // dark alone carries the readable motion, so the port keeps the
    // walk to the dark animation (the walkT is the dark's cell count).
    // v2.121: the dump puts them at (-649,-383) (the instance (0,0) minus
    // the hotspot (649,383)) — NOT at (0,0).
    if (game.IsWalking()) {
        static const i32 kDarkLeft[6]   = { 45, 46, 48, 49, 50, 51 };
        static const i32 kDarkRight[6]  = { 160, 161, 178, 181, 183, 226 };
        static const i32 kDarkCenter[7] = { 57, 56, 55, 54, 53, 52, 121 };
        const i32* seq; i32 n;
        switch (game.GetWalkDir()) {
            case 0:  seq = kDarkLeft;   n = 6; break;
            case 1:  seq = kDarkRight;  n = 6; break;
            default: seq = kDarkCenter; n = 7; break;
        }
        // elapsed cells: walkT counts DOWN from n/30, so the first cell
        // shows at elapsed 0 and the last just before walkT hits 0.
        const f32 elapsed = (f32)n / 30.0f - game.GetWalkT();
        i32 idx = (i32)(elapsed * 30.0f);
        if (idx < 0) idx = 0;
        if (idx >= n) idx = n - 1;
        if (game.GetWalkSide() == 1) idx = n - 1 - idx;  // walk back: reverse
        DrawWorld(seq[idx], -649.0f, -383.0f, 1300.0f, 768.0f, pan,
                  0xFFFFFFFFu);
    }

    // v2.185: the closetcreak (the dump's g41/g43 -> g54): after a
    // closet walk-back the room brightens through the closetcreak cells
    // [121,147,149,150,151,153,155,156,202,203,204] (11 cells @ 30 fps),
    // each a full-frame 1300x768 image.  The centre luminance rises
    // 0 -> 162 across them — the closet door opening back onto the lit
    // centre view.
    if (game.IsClosetCreaking()) {
        static const i32 kCreak[11] = {
            121, 147, 149, 150, 151, 153, 155, 156, 202, 203, 204
        };
        const f32 elapsed = (11.0f / 30.0f) - game.GetClosetCreakT();
        i32 idx = (i32)(elapsed * 30.0f);
        if (idx < 0) idx = 0;
        if (idx >= 11) idx = 10;
        DrawWorld(kCreak[idx], -649.0f, -383.0f, 1300.0f, 768.0f, pan,
                  0xFFFFFFFFu);
    }

    // the flashlight peeks (full-frame art)
    if (game.Peeking()) {
        switch (game.GetPosition()) {
            case FNaF4Game::P_LEFT: {
                if (game.IsDoorShut(0)) {
                    Draw(88, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
                } else if (game.GetFoxyLocation() == FNaF4Game::FX_HALL_LEFT) {
                    // v2.178: Foxy in the left hall — the dump's "peek
                    // left" anim 18 (nine cells at speed 50 = 30 fps).
                    static const i32 kFoxyL[9] = {
                        283, 272, 285, 274, 275, 276, 278, 279, 280
                    };
                    Draw(kFoxyL[(i32)(time * 30.0f) % 9], 0.0f, 0.0f,
                         1024.0f, 768.0f, 0xFFFFFFFF);
                } else if (game.IsBonnieHideArmed()) {
                    // v2.186: "bonnie hide" (g182, anim 0, speed 50):
                    // created when the peek reaches follow 40 and played
                    // while the light is held — Bonnie closing in on the
                    // bed view. 16 cells at 30 fps, looping.
                    static const i32 kBonnieHide[16] = {
                        189, 95, 191, 96, 97, 98, 100, 101,
                        102, 103, 105, 154, 157, 158, 159, 182
                    };
                    Draw(kBonnieHide[(i32)(time * 30.0f) % 16], 0.0f, 0.0f,
                         1024.0f, 768.0f, 0xFFFFFFFF);
                } else {
                    Draw(89, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
                }
                break;
            }
            case FNaF4Game::P_RIGHT: {
                if (game.IsDoorShut(1)) {
                    Draw(375, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
                } else if (game.GetFoxyLocation() == FNaF4Game::FX_HALL_RIGHT) {
                    // v2.178: the right hall's anim 18 (speed 50 = 30 fps)
                    static const i32 kFoxyR[9] = {
                        146, 104, 148, 115, 117, 118, 119, 120, 141
                    };
                    Draw(kFoxyR[(i32)(time * 30.0f) % 9], 0.0f, 0.0f,
                         1024.0f, 768.0f, 0xFFFFFFFF);
                } else if (game.IsChicaHideArmed()) {
                    // v2.186: "Chica hide" (g184, anim 0, speed 50):
                    // created when the peek reaches follow 41 and played
                    // while the light is held. 20 cells at 30 fps, looping.
                    static const i32 kChicaHide[20] = {
                        259, 190, 261, 192, 193, 194, 195, 196, 197, 198,
                        199, 200, 201, 205, 206, 207, 208, 209, 210, 212
                    };
                    Draw(kChicaHide[(i32)(time * 30.0f) % 20], 0.0f, 0.0f,
                         1024.0f, 768.0f, 0xFFFFFFFF);
                } else {
                    Draw(255, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
                }
                break;
            }
            case FNaF4Game::P_CLOSET: {
                // the closet base pan (422) + the occupant art by stage
                Draw(422, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
                if (game.IsFoxyInCloset()) {
                    if (game.IsFredbearCloset()) {
                        Draw(266, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
                    } else {
                        // stage 0 -> 304, 1 -> 286, 2 -> 288, 3 -> 290
                        const i32 c = game.GetClosetCounter();
                        const i32 art = (c >= 6) ? 290 : (c >= 4) ? 288
                                      : (c >= 2) ? 286 : 304;
                        Draw(art, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
                    }
                }
                break;
            }
            default:
                break;          // the bed has its own view (below)
        }
    }

    // the forced-flashlight closet view (you cannot look away)
    if (game.GetFoxyGotYou() && game.GetPosition() == FNaF4Game::P_CLOSET) {
        Draw(422, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        if (game.IsFredbearCloset()) Draw(266, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        else {
            const i32 c = game.GetClosetCounter();
            const i32 art = (c >= 6) ? 290 : (c >= 4) ? 288 : (c >= 2) ? 286 : 304;
            Draw(art, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        }
    }

    // v2.176: the BED VIEW (the dump's g212-239).  Looking at the bed (the
    // D-pad down) REPLACES the room with the "bed view" object: it is
    // created when the walk ends (g212) and its animation is set right
    // after (g213: value 19 = img 497 - the dark bed).  The flashlight
    // (X) then reveals Freddy: g220 puts the bed back to 497 when the key
    // is released, g221 sets "viewing bed" := 1 when it is held, and
    // g231-239 pick the art by the Freddy counter:
    //     <= 10  -> the "random" pick (492, or 805/806/807 at 1 % each)
    //     <= 20  -> anim 16 (423,398,451,402,419)
    //     <= 30  -> anim 14 (386,383,388,384,385)
    //     >  30  -> anim 12 (391,393,382,389,390)
    // The multi-frame animations run at the dump's speed 90 = 54 fps
    // (100/90/60 s per cell), NOT 90 ticks per cell (v2.178 correction).
    if (game.GetPosition() == FNaF4Game::P_BED) {
        Draw(497, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        if (game.Peeking()) {
            static const i32 kAnim16[5] = { 423, 398, 451, 402, 419 };
            static const i32 kAnim14[5] = { 386, 383, 388, 384, 385 };
            static const i32 kAnim12[5] = { 391, 393, 382, 389, 390 };
            const i32 c = game.GetFreddyCounter();
            const i32 frame = (i32)(game.GetBedAnimT() * 54.0f) % 5;
            i32 art;
            if (game.IsFredbearCloset() &&
                game.GetFoxyLocation() == FNaF4Game::FX_BED) {
                // v2.178: g239 — Fredbear on the bed replaces the bed art
                // with anim 21 = img 267 (he must not use Freddy's random
                // mini-monster frames).
                art = 267;
            } else if (c > 30)      art = kAnim12[frame];
            else if (c > 20) art = kAnim14[frame];
            else if (c > 10) art = kAnim16[frame];
            else {
                const i32 r = game.GetBedRandom();
                art = (r == 1) ? 805 : (r == 2) ? 806 : (r == 3) ? 807 : 492;
            }
            Draw(art, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
        }
    }

    // v2.176: the control tips (the PC build's text object 149, drawn
    // with the CONSOLE button names; the D-pad UP hides them)
    if (game.ShowTips() && m_text) {
        FaceScope fs(m_text, FontFace::Tahoma);
        F4DrawText(m_text, 12.0f, 10.0f,  "Close doors- Hold RT", 0xFFFFFFFF);
        F4DrawText(m_text, 12.0f, 30.0f,  "Use Flashlight- Hold X", 0xFFFFFFFF);
        F4DrawText(m_text, 12.0f, 50.0f,  "Press D-PAD UP to hide tips.", 0xFFFFFFFF);
    }

    // the paranoia black flash (img 99)
    if (game.GetBlackFlashA() > 0.5f) {
        const u32 a = (u32)game.GetBlackFlashA();
        Draw(99, 0.0f, 0.0f, 1024.0f, 768.0f, (a << 24) | 0x00FFFFFFu);
    }

    // the bedroom clock = the "hour" Counter. Its glyph list [629..649] =
    // the seven-seg digits '0'..'9' (21x50); 650/651 = '--'/'+' service
    // glyphs; 668 = the clock icon, 671 = the lamp blob (NOT letters — the
    // earlier blob came from drawing them). The "AM" plate = img 652
    // (49x26, seven-seg). Hour 12 → '1','2'; hours 1..5 one digit; then AM.
    // v2.69: dump-exact placement — the counter instance point (947,68) is
    // the string's BOTTOM-RIGHT ("12" stacks leftwards), and the AM plate
    // sits at its layout left/top (958,32); the cluster rides the world pan.
    {
        static const i32 kHr[10] = { 629, 630, 631, 633, 643, 645, 646, 647, 648, 649 };
        const i32 h = game.GetHour();
        const f32 hx = -pan;
        if (h == 0 || h == 12) {
            Draw(kHr[1], 904.0f + hx, 18.0f, 21.0f, 50.0f, 0xFFFFFFFF);
            Draw(kHr[2], 926.0f + hx, 18.0f, 21.0f, 50.0f, 0xFFFFFFFF);
        } else if (h >= 1 && h <= 5) {
            Draw(kHr[h], 926.0f + hx, 18.0f, 21.0f, 50.0f, 0xFFFFFFFF);
        }
        DrawNat(652, 958.0f + hx, 32.0f, 0xFFFFFFFF);
    }
    // v2.66: the tutorial plate is the dump's OWN image (1183, 300x79 at
    // (20,15) — "Close doors- Hold SHIFT / Use Flashlight- Hold CTRL /
    // Press X to hide tips. / Perhaps some things are best left forgotten,
    // for now."), shown at the night start; plus the big WARNING box 1175
    // at its dump spot (512,294). The first 8 s, then they fade.
    if (game.GetHour() == 0 && game.GetClock() < 8.0f) {
        const f32 k = 1.0f - game.GetClock() / 8.0f;
        const u32 a = (u32)(255.0f * (k > 1.0f ? 1.0f : k));
        // v2.102: the draw origin is the instance point minus the hot
        // spot: 'Active 3' img_1183 @ (20,15) hot (0,-5) -> (20,20);
        // 'door warning' img_1175 @ (512,294) hot (200,94) -> (312,200).
        Draw(1183,  20.0f,  20.0f, 300.0f, 79.0f, (a << 24) | 0xFFFFFFFFu);
        Draw(1175, 312.0f, 200.0f, 401.0f, 188.0f, (a << 24) | 0xFFFFFFFFu);
    }
    // v2.67: the forced-closet state is shown by its own art (the
    // no-look-away closet views above); the "FLASH THE CLOSET" caption was
    // ours, not the game's — gone.

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// ---- the jumpscare / bite overlays ---------------------------------------

void FNaF4Render::DrawAttack(const FNaF4Game& game) {
    if (game.GetAttackImg() != 0)
        Draw(game.GetAttackImg(), 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    else if (game.GetBiteT() > 0.0f)
        Draw(642, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
}

// ============================================================
// v2.64 — the new flow screens. The minigame view anims are the dump's
// own "Active" tables (plushtrap: 735 idle, 879 chair, 748 hall, anim 14
// = [884..879] the jump-back, 15-18 the rooms, 19 stage 2, 20 stage 3,
// 22 the win, 23 the 21-cell jumpscare; BB mirrors them at 1225..1290).
// ============================================================

void FNaF4Render::RenderGameOver() {
    // frame 4 "game over": the dump's own two cells — the blood-splat hold
    // (img 78) under the white flash (img 260). No words in the original.
    Draw( 78, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    Draw(260, 0.0f, 0.0f, 1024.0f, 768.0f, 0x30FFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderGameOver2() {
    // frame 8: the minigame catch hold (4 s) — the dump's own plate
    // "TOO BAD." (img 867, 308x47 @ (512,376))
    Draw(867, 512.0f, 376.0f, 308.0f, 47.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderIntro(const FNaF4Game& game) {
    // frames 6/17 "intro to plushtrap": the frame holds ONE object, but it
    // differs per frame — frame 6 (m_pt.game == 0) is the fullscreen art
    // img 864 at (3,3) 1024x768, frame 17 (game == 1, the BB intro) is
    // the title card img 1267, 630x346 native, hotspot-corrected
    // (203,188).  The debug-font caption is gone.
    if (game.Pt().game == 0)
        Draw(864, 3.0f, 3.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    else
        DrawNat(1267, 203.0f, 188.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderNightWinDigits(const FNaF4Game& game) {
    // the 6 AM clock: the dump's OWN digit strip — the "num 1..4" actives
    // run a 10-frame sequence [663,664,665,666,667,669,672,673,674,675]
    // (index = digit; act #40 writes Random(10) until the settles at the
    // 2/2.5/3/3.5 s beats → "06:00") plus the colon (img 678). Layout:
    // num1..4 at (315,266)(413,266)(544,266)(642,266), cells 100x200,
    // colon 23x88 at (519,325)  — verbatim from frame_5 Night win.
    static const i32 kNum[10] = { 663, 664, 665, 666, 667, 669, 672, 673, 674, 675 };
    static const f32 kX[4] = { 315.0f, 413.0f, 544.0f, 642.0f };
    for (int i = 0; i < 4; ++i) {
        const int v = game.GetNightWinVal(i);
        Draw(kNum[v < 0 ? 0 : (v > 9 ? 9 : v)], kX[i], 266.0f, 100.0f, 200.0f,
             0xFFFFFFFF);
    }
    Draw(678, 519.0f, 325.0f, 23.0f, 88.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderMinigame(const FNaF4Game& game) {
    const FNaF4Game::PtState& pt = game.Pt();
    if (!m_batch) return;

    // the view animation: the dump's Active.anim tables
    static const int kPT[24] = {
        735, 735, 735, 735, 735, 735, 735, 735, 735, 735, 735, 735,
        879, 748, 884, 756, 776, 782, 788, 734, 872, 871, 878, 808
    };
    static const int kBB[24] = {
        735, 735, 735, 735, 735, 735, 735, 735, 735, 735, 735, 735,
        1225, 748, 1230, 1231, 1237, 1279, 1285, 1255, 1261, 1260, 1266, 1161
    };
    int anim = pt.viewAnim;
    if (pt.viewState == 0) anim = 0;
    if (pt.viewState == 1) {
        // the light-on look: the pose per position (g23-26)
        anim = (pt.hallPos == 0) ? 12 : (pt.hallPos == 4) ? 21 :
               (pt.hallPos == 7) ? 22 : 13;
    }
    const int* tab = (pt.game == 1) ? kBB : kPT;
    Draw(tab[anim < 24 ? anim : 0], 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    // v2.186: the star dust (img 843, 3x2 — the four instances at the top
    // of both frame 7 and frame 18, g5/g6): twinkling 20 s cycles, alpha
    // 100..50 as their alterable steps 0->1->0. The four instances twinkle
    // out of phase so the sky shimmers instead of blinking in unison.
    {
        static const f32 kStarX[4] = { 503.0f, 545.0f, 535.0f, 470.0f };
        static const f32 kStarY[4] = { 85.0f, 28.0f, 41.0f, 38.0f };
        const f32 ph = fmod(game.GetClock(), 20.0f);
        for (i32 i = 0; i < 4; ++i) {
            const f32 p = fmod(ph + (f32)i * 5.0f, 20.0f);
            const u32 a = p < 10.0f ? (u32)(100.0f - p * 5.0f) : (u32)(50.0f + (p - 10.0f) * 5.0f);
            DrawNat(843, kStarX[i], kStarY[i], (a << 24) | 0x00FFFFFFu);
        }
    }

    // the plushtrap/BB sprite in the mid-hall positions
    if (!pt.won && !pt.scare && pt.hallPos >= 2 && pt.hallPos <= 7)
        // v2.102: 'plushtrap' img_849 @ (892,478) hot (15,15) -> (877,463)
        Draw(849, 877.0f, 463.0f, 67.0f, 24.0f, 0xFFFFFFFF);

    // the win stamp ("great!", img 868) at its dump spot (395,285 native)
    if (pt.won) DrawNat(868, 395.0f, 285.0f, 0xFFFFFFFF);
    if (pt.scare) {
        // the jumpscare anim 23 (21 / 30 cells)
        static const int kScPT[21] = {
            808, 809, 810, 811, 812, 813, 814, 815, 816, 817, 818,
            819, 820, 821, 822, 823, 824, 825, 826, 827, 828
        };
        static const int kScBB[30] = {
            1161, 1162, 1176, 1185, 1187, 1188, 1189, 1190, 1191, 1192,
            1193, 1194, 1195, 1196, 1197, 1198, 1199, 1200, 1201, 1202,
            1203, 1243, 1244, 1245, 1246, 1247, 1248, 1249, 1250, 1252
        };
        const int n = (pt.game == 1) ? 30 : 21;
        const int f = (int)(game.GetClock() * (pt.game == 1 ? 45.0f : 30.0f)) % n;
        Draw(pt.game == 1 ? kScBB[f] : kScPT[f], 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    }
    // v2.67: the minigame counter = the dump's OWN 46x78 strip [829..838]
    // (alphabet 0-9-+.e behind it: [829..842]) at its instance (1009,88),
    // right-anchored for two digits. The "A(HOLD): flash" hint was ours —
    // the original wallpaper teaches the controls (intro card) — gone.
    {
        static const i32 kHr[10] = { 829, 830, 831, 832, 833, 834, 835, 836, 837, 838 };
        const int t = pt.clock < 0 ? 0 : pt.clock;
        if (t >= 10) {
            Draw(kHr[(t / 10) % 10], 919.0f, 88.0f, 46.0f, 78.0f, 0xFFFFFFFF);
            Draw(kHr[t % 10], 963.0f, 88.0f, 46.0f, 78.0f, 0xFFFFFFFF);
        } else {
            Draw(kHr[t], 963.0f, 88.0f, 46.0f, 78.0f, 0xFFFFFFFF);
        }
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderLockbox(const FNaF4Game& game) {
    // frame 9 "lockbox": the dump's own set — the box art (img 736,
    // 1024x768 cover) + the two lock dials (img 750, 23x58 at (455,485) and
    // (544,485)) + the hint plate (img 733 "Perhaps some things are best
    // left forgotten, for now." — hotspot-corrected (323,154)). The debug
    // "Press A to unlock" caption is gone.
    (void)game;
    Draw(736, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    DrawNat(750, 455.0f, 485.0f, 0xFFFFFFFF);
    DrawNat(750, 544.0f, 485.0f, 0xFFFFFFFF);
    DrawNat(733, 323.0f, 154.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderExtras(const FNaF4Game& game) {
    // frame 10 "extras": the menu rows are the dump's OWN plates —
    // animatronics 911 (79,47) / making foxy 904 (80,87) / making fredbear
    // 912 (80,127) / jumpscares 914 (79,167) / fun with plushtrap 913
    // (80,207) / shadow freddy 1133 (82,247) / cheats 315 (84,288) /
    // challenges 361 (85,328) / BB 1253 (85,369) / exit 915 (80,707) —
    // over the static (img 936) + the red line (img 925). The invented
    // debug-font rows are gone; the selection keeps a red highlight.
    const FNaF4Game::ExtrasState& ex = game.Ex();
    Draw(936, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    // v2.186: the menu rows at their layout left/top; the locked rows are
    // dimmed to alpha 200 (g82-83 beat6, g149-151 beat7, g151-152 beat8).
    static const i32 kImg[10] = { 911, 904, 912, 914, 913, 1133, 315, 361, 1253, 915 };
    static const f32 kX[10]  = { 79, 80, 80, 79, 80, 82, 84, 85, 85, 80 };
    static const f32 kY[10]  = { 47, 87, 127, 167, 207, 247, 288, 328, 369, 707 };
    for (int i = 0; i < 10; ++i) {
        u32 tint = 0xFFFFFFFF;
        if ((i >= 2 && i <= 5 && !game.IsBeat6()) ||
            (i == 6 && !game.IsBeat7()) ||
            ((i == 7 || i == 8) && !game.IsBeat8()))
            tint = 0xC8FFFFFF;   // alpha 200 (the dump's g82-83/149-152)
        if (i == ex.row) tint = 0xFFFF8080;   // the selection highlight
        DrawNat(kImg[i], kX[i], kY[i], tint);
    }

    // v2.186: the redline (img 925, 418x50) slides to the selected row
    // (g3-12: set x to the row object's hotspot top, i.e. y = row top - 29
    // + the object's own hotspot offset; the layout baseline is 28 for
    // row 0, and each row's band sits 4 px above its plate top).
    DrawNat(925, 0.0f, kY[ex.row] - 19.0f, 0xFFFFFFFF);

    // the viewer window (451,176, 500x500) — the pick steps through the
    // dump's animation frames (making foxy 2/3, jumpscare 2, plushtrap,
    // plushtrap 2). The foxy/fredbear strips are speed-0 cell lists
    // (act #40 sets the anim to the pick), so the viewer shows cell
    // [pick] directly; jumpscare 2 plays its 26-cell anim at speed 50.
    if (ex.row == 1 || ex.row == 2) {
        static const int kFoxy[7] = { 928, 929, 930, 931, 932, 933, 934 };
        static const int kFred[7] = { 945, 946, 947, 948, 949, 950, 951 };
        const int* tab = (ex.row == 1) ? kFoxy : kFred;
        const int p = ex.pick >= 0 && ex.pick < 7 ? ex.pick : 0;
        DrawNat(tab[p], 451.0f, 176.0f, 0xFFFFFFFF);
    }
    if (ex.row == 3 && game.IsBeat6()) {
        static const int kSc[7][26] = {
            { 180, 270, 345, 271, 287, 305, 307, 308, 309, 312, 326, 327, 329, 330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342 },
            { 450, 425, 463, 426, 427, 428, 429, 430, 431, 433, 443, 445, 446, 447, 448, 449, 452, 453, 454, 455, 456, 457, 458, 459, 460, 461 },
            { 487, 462, 489, 464, 465, 466, 467, 468, 469, 470, 471, 472, 473, 474, 475, 476, 477, 478, 479, 480, 481, 482, 483, 484, 485, 486 },
            { 620, 596, 622, 597, 598, 599, 600, 601, 602, 603, 604, 605, 606, 607, 608, 609, 610, 611, 612, 613, 614, 615, 616, 617, 618, 619 },
            { 358, 93, 628, 269, 273, 343, 344, 346, 347, 348, 349, 350, 351, 352, 353, 354, 355, 356, 357, 377, 593, 595, 621, 623, 624, 625 },
            { 358, 359, 569, 534, 535, 537, 538, 548, 549, 550, 551, 552, 553, 554, 555, 556, 557, 558, 559, 560, 561, 562, 563, 564, 565, 566 },
            { 957, 959, 907, 908, 909, 910, 916, 917, 922, 938, 939, 940, 941, 942, 943, 944, 952, 953, 954, 955, 956, 180, 180, 180, 180, 180 }
        };
        const int p = ex.pick >= 0 && ex.pick < 7 ? ex.pick : 0;
        const int f = (int)(game.GetClock() * 30.0f) % 26;
        Draw(kSc[p][f], 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    }
    if (ex.row == 4 && game.IsBeat6()) {
        DrawNat(958, 451.0f, 176.0f, 0xFFFFFFFF);
        DrawNat(961, 567.0f, 604.0f, 0xFFFFFFFF);   // the "Active" plate
    }
    if (ex.row == 8 && game.IsBeat8()) {
        DrawNat(1291, 451.0f, 176.0f, 0xFFFFFFFF);
        DrawNat(961, 567.0f, 604.0f, 0xFFFFFFFF);
    }

    // v2.160: the animatronic itself + its name (the dump's frame 10).
    // The "animatronic" Active sits at (443,28) (the origin 631,727 minus
    // the hotspot 188,699) and its animation follows the left/right pick;
    // the "String 2" Text object (font 5 = Wasco Sans) is right-aligned at
    // x=586, y=34 and only shows on the animatronics row (the groups
    // 18/19 show/hide it).  The names are the dump's own strings (the
    // groups 20-25, and 93/94 for the seventh, the beat7 one).
    if (ex.row == 0 && ex.pick >= 0 && ex.pick < 7) {
        static const char* const kNames[7] = {
            "Nightmare Freddy", "Nightmare Bonnie", "Nightmare Chica",
            "Nightmare Foxy", "Nightmare Fredbear", "Plushtrap", "Nightmare"
        };
        static const i32 kAnimImg[7] = { 923, 905, 918, 920, 921, 919, 166 };
        // the seventh one is hidden until the night 7 is beaten (the dump
        // shows "???" and hides the text)
        const bool known = (ex.pick != 6) || game.IsBeat7();
        DrawNat(known ? kAnimImg[ex.pick] : 142, 443.0f, 28.0f, 0xFFFFFFFF);
        if (m_text) {
            FaceScope fs(m_text, FontFace::WascoSans);
            const char* nm = known ? kNames[ex.pick] : "???";
            const i32 w = m_text->MeasureText(nm);
            F4DrawText(m_text, 586.0f - (f32)w, 34.0f, nm, 0xFF8B0000u);
        }
    }

    // v2.186: the shadow freddy row — the plate (1133) or its stage-12
    // variant (293) once the shadow is picked (g95-96), plus the "start"
    // plate (1293) shown on row 5 when beat6 (g87-88/145-146).
    if (ex.row == 5 && game.IsBeat6()) {
        DrawNat(ex.shadowStage ? 293 : 1133, 82.0f, 247.0f, 0xFFFFFFFF);
        DrawNat(1293, 493.0f, 247.0f, 0xFFFFFFFF);
    }

    // v2.186: the cheat panel (row 6, beat7) — the three plates and the
    // img 432 "on" check at the layout positions; the challenge panel
    // (row 7, beat8) — the four plates + checks, plus the challenge help
    // plate (1268). Checks follow the game's cheat/challenge state.
    if (ex.row == 6 && game.IsBeat7()) {
        static const i32 kChkImg[3] = { 186, 400, 406 };
        static const f32 kChkX[3] = { 495.0f, 495.0f, 495.0f };
        static const f32 kChkY[3] = { 288.0f, 329.0f, 370.0f };
        static const f32 kOnX[3]  = { 455.0f, 456.0f, 456.0f };
        static const f32 kOnY[3]  = { 272.0f, 314.0f, 355.0f };
        const bool on[3] = { game.CheatHouseMap(), game.CheatFast(), game.CheatRadar() };
        for (int i = 0; i < 3; ++i) {
            DrawNat(kChkImg[i], kChkX[i], kChkY[i], 0xFFFFFFFF);
            if (on[i]) DrawNat(432, kOnX[i], kOnY[i], 0xFFFFFFFF);
        }
    }
    if (ex.row == 7 && game.IsBeat8()) {
        static const i32 kChkImg[4] = { 416, 374, 436, 438 };
        static const f32 kChkX[4] = { 497.0f, 497.0f, 497.0f, 497.0f };
        static const f32 kChkY[4] = { 289.0f, 329.0f, 370.0f, 412.0f };
        static const f32 kOnX[4]  = { 457.0f, 457.0f, 457.0f, 457.0f };
        static const f32 kOnY[4]  = { 271.0f, 312.0f, 354.0f, 394.0f };
        const bool on[4] = { game.CheatBlind(), game.CheatMadFreddy(),
                            game.CheatInstaFoxy(), game.CheatAllNightmare() };
        for (int i = 0; i < 4; ++i) {
            DrawNat(kChkImg[i], kChkX[i], kChkY[i], 0xFFFFFFFF);
            if (on[i]) DrawNat(432, kOnX[i], kOnY[i], 0xFFFFFFFF);
        }
        DrawNat(1268, 401.0f, 680.0f, 0xFFFFFFFF);   // challenge help
    }

    // v2.186: the left/right arrows (img 892/924, 44x190) follow the
    // anchor instances per row (g3-6): row 0 -> pos 2/right pos 2,
    // rows 1-2 -> pos 3/right pos 1, row 3 -> pos1/right pos 1. Hidden at
    // pick 0 (left, g69) / pick == max (right, g72), on rows 4, 5 and >=6
    // (g75-77), and on rows 2-3 without beat6 (g84-85).
    {
        const bool showArrows = (ex.row <= 3) && (ex.row != 2 || game.IsBeat6()) &&
                                (ex.row != 3 || game.IsBeat6());
        if (showArrows) {
            const f32 lx = (ex.row == 0) ? 324.0f : (ex.row == 3) ? 31.0f : 379.0f;
            const f32 rx = (ex.row == 0) ? 853.0f : 967.0f;
            if (ex.pick > 0) DrawNat(892, lx, 320.0f, 0xFFFFFFFF);
            const i32 maxPick = (ex.row <= 3) ? 6 : 0;
            if (ex.pick < maxPick) DrawNat(924, rx, 320.0f, 0xFFFFFFFF);
        }
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

void FNaF4Render::RenderCutscene(const FNaF4Game& game) {
    const FNaF4Game::CutsceneState& cs = game.Cut();
    if (!m_batch) return;
    // the house world: the walk layer + the dump's own pieces (hitbox 980,
    // the boy 983, the screen-follow 979). v2.66g: the REAL dialogue —
    // the strings recovered from the frame-12 events (act #88), the
    // speaker colors verbatim; the talk box (img 1083 plate family).
    const f32 ox = 512.0f - cs.camX, oy = 384.0f - cs.camY;
    // v2.153: the house world — the dump's own tile list (the generated
    // FNaF4Cutscenes.h: ~120 Backdrop tiles + the Quick Backdrop rects in
    // the dump's draw order). The old build drew only the player, the boy
    // and the talk box, so the whole house was missing (the cutscene
    // rendered black).
    for (int i = 0; i < kF4CutWorldCount; ++i) {
        const F4CutInst& in = kF4CutWorld[i];
        Draw(in.img, ox + (f32)in.x, oy + (f32)in.y, (f32)in.w, (f32)in.h, 0xFFFFFFFF);
    }
    // v2.177: the scene's ACTORS (the generated list: the kids, the doors,
    // the tears, the bullies, Foxy's scare).  Their visibility comes from
    // the dump: the scene mask (the bit of the current scene) and the
    // event id (the scare, the cry, the line-based appearances).
    {
        static const unsigned char kSceneBit[6] = { 0x01, 0x02, 0x04, 0x08, 0x10, 0x10 };
        const int sc = (cs.scene >= 0 && cs.scene <= 5) ? cs.scene : 0;
        const unsigned char bit = kSceneBit[sc];
        for (int i = 0; i < kF4CutActorCount; ++i) {
            const F4CutActor& a = kF4CutActors[i];
            if (a.sc != 0xFF && !(a.sc & bit)) continue;
            bool show = true;
            switch (a.ev) {
                case 1: show = (cs.scare == 0); break;            // the boy (until the scare)
                case 2: show = (cs.scare == 1); break;            // the fox scare
                case 3: show = (cs.scare == 2); break;            // the bully
                case 4: show = cs.cry; break;                     // the cry
                case 5: show = (cs.lineIdx >= 54); break;         // the cry 3
                case 6: show = (cs.lineIdx >= 61); break;         // the bullies carry
                case 7: show = (cs.lineIdx >= 67); break;         // the kid stuck
                default: break;
            }
            if (!show) continue;
            Draw(a.img, ox + (f32)a.x, oy + (f32)a.y, (f32)a.w, (f32)a.h, 0xFFFFFFFF);
        }
    }
    Draw(980, ox + cs.px - 31.0f, oy + cs.py - 31.0f, 62.0f, 62.0f, 0xFFFFFFFF);
    // the player's sprite (the dump's "boy" object, 84x155): the dump moves
    // it onto the "screen follow" (the camera's centre) — the layout puts
    // it at (2420,1120) against the screen follow's (2560,1152), so the
    // offset from the camera is (-140,-32).  It appears with the "view
    // who" counter (g60: the scenes 1 and 3) and hides at the scare (g74).
    if ((cs.scene == 1 || cs.scene == 3) && cs.scare == 0)
        Draw(983, ox + cs.px - 140.0f, oy + cs.py - 32.0f, 84.0f, 155.0f, 0xFFFFFFFF);
    // the WASD hint (img 311) rides above the player per the dump instance
    Draw(311, ox + cs.px - 55.0f, oy + cs.py - 120.0f, 110.0f, 46.0f, 0xFFFFFFFF);
    // v2.67: the debug "N am" corner clock is gone — the cutscene frame
    // carries no clock object.
    // the talk box: the dump's OWN plate (img 1083, 812x158 — the dark
    // navy panel with the gray border, Active 13) at the screenshot spot,
    // the line left-aligned on it with the speaker color (the real font
    // on the console is the game's serif; the stub shows its own).
    Draw(1083, 106.0f, 66.0f, 812.0f, 158.0f, 0xFFFFFFFF);
    if (m_text && cs.lineCount > 0) {
        // v2.154: the cutscene dialogue is Book Antiqua Regular.
        //
        // Re-verified: the dump's "talk box" Text object asks for the font
        // bank's item 10 = "LCD Solid" (h=-32, bold) — the index really
        // IS the bank's item index (FNAF3's "extra / name" = font 5 ->
        // Consolas and FNAF2's "Frame 1 / String 2" = font 11 -> Consolas,
        // both checked in the running games). But "LCD Solid" is a free PC
        // pixel font the author had installed on his Windows box; it is
        // NOT one of the Xbox 360's system faces, so on the console the
        // runtime substitutes a system face — and the game shows a serif:
        // Book Antiqua Regular (the user checked the running game). The
        // atlas carries exactly that face (fonts/Windows/BKANT.TTF = the
        // regular weight, the same face the 360 has), so the port uses it.
        // Labeled deviation from the dump's font index.
        FaceScope fs(m_text, FontFace::BookAntiqua);
        // v2.191: mod text entry wins when present; otherwise the dump
        // string in Fnaf4CsLineText is the fallback (docs/LOCALIZATION.md).
        char key[32];
        Snprintf(key, sizeof(key), "fnaf4_cs_%02d", cs.curLine);
        const char* line = PakText_Get(m_pak, key, Fnaf4CsLineText(cs.curLine));
        if (line && line[0])
            F4DrawText(m_text, 150.0f, 110.0f, line, Fnaf4CsLineColor(cs.curLine));
    }
    if (cs.done) Draw(976, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

// v2.76: the frame transition overlay — a black fullscreen quad (the dump's
// STDT/FADE). The module calls it LAST, after the screen's own render, so
// the fade covers everything.
void FNaF4Render::DrawFade(f32 alpha) {
    if (!m_batch || alpha <= 0.0f) return;
    u32 a = (u32)(alpha * 255.0f);
    if (a > 255u) a = 255u;
    m_batch->DrawSolid(0.0f, 0.0f, 1280.0f, 720.0f, (a << 24));
}

void FNaF4Render::RenderEnding(const FNaF4Game& game) {
    // frame 13 "ending": the dump's set — the scanline backdrop (img 977),
    // the children sprites (1172 at (280,580), 1169 (780,540), 1170
    // (420,580)) + the talk box plate (img 1083, 812x158, hotspot-corrected
    // (140,100)) with the "talk box" Text object's REAL script typed out at
    // (160,120) in the dump's own colors, and the advance arrow (img 1084)
    // at (900,200) once the line is done typing (the game cadence lives in
    // FNaF4Game::TickEnding — v2.67; no invented text).
    // v2.186: "Backdrop 2" (1179) at (140,620) 504x126, layer 0 under the
    // layer-1 scanline backdrop 977, inkEffect 75 (semi-transparent).
    Draw(1179, 140.0f, 620.0f, 504.0f, 126.0f, (u32)(0xB8 << 24) | 0x00FFFFFFu);
    Draw(977, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    DrawNat(1172, 280.0f, 580.0f, 0xFFFFFFFF);
    DrawNat(1170, 420.0f, 580.0f, 0xFFFFFFFF);
    DrawNat(1169, 780.0f, 540.0f, 0xFFFFFFFF);
    // v2.186: the three small plush figures (Active 5/4/2) in front of the
    // children, hidden one by one as the "text" counter advances in the
    // dump (g28 text==6 hides 1168, g30 text==8 hides 1167, g32 text==10
    // hides 1166).  The port's end-line index runs 0..7 over 8 script
    // lines, so line 1 hides 1168, line 2 hides 1167, line 3 hides 1166
    // (one hide per line after the first, matching the dump's cadence).
    const i32 row = game.GetEndLine();
    if (row < 1) DrawNat(1168, 640.0f, 580.0f, 0xFFFFFFFF);
    if (row < 2) DrawNat(1167, 680.0f, 540.0f, 0xFFFFFFFF);
    if (row < 3) DrawNat(1166, 760.0f, 600.0f, 0xFFFFFFFF);
    Draw(1083, 140.0f, 100.0f, 812.0f, 158.0f, 0xFFFFFFFF);
    if (m_text) {
        // v2.154: the ending's "talk box" is the same object as the
        // cutscene's (the dump's frame 13, font 10 = "LCD Solid"), and the
        // game shows the same serif — Book Antiqua Regular (labeled
        // deviation, see the cutscene's note).
        FaceScope fs(m_text, FontFace::BookAntiqua);
        const i32 row = game.GetEndLine();
        // v2.191: mod text entry wins when present; otherwise the dump
        // string in Fnaf4EndLineText is the fallback.
        char key[32];
        Snprintf(key, sizeof(key), "fnaf4_end_%02d", row);
        const char* line = PakText_Get(m_pak, key, Fnaf4EndLineText(row));
        if (line)
            // v2.187: whole string, instantly — the dump's groups 21-35
            // set the talk box to the full line when the counter bumps.
            F4DrawText(m_text, 160.0f, 120.0f, line, Fnaf4EndLineColor(row));
        // the arrow shows while the counter runs (the dump's g6/g7 show it
        // when "Active 3" is hidden, hide it when it is visible)
        DrawNat(1084, 900.0f, 200.0f, 0xFFFFFFFF);
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

} // namespace fnaf
