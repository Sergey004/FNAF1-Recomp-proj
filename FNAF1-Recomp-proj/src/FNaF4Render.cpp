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
#include "SpriteBatch.h"
#include "TextRenderer.h"
#include "XdkCompat.h"
#include <cstdio>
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

void FNaF4Render::RenderTitle(f32 time, i32 optionSelected, bool beat5) {
    if (!m_batch || !m_pak) return;
    (void)time;

    // bg (Backdrop img_626 — the red sky)
    Draw(626, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);

    // the big heading (obj "title", img_658, hotspot-corrected (589,-2))
    Draw(658, 589.0f, -2.0f, 408.0f, 765.0f, 0xFFFFFFFF);

    // menu (hotspot-corrected left/top). No selector object was dumped for
    // this frame — the selected row is a red-tint highlight (labeled).
    static const struct { i32 img; f32 x, y, w, h; } kRows[4] = {
        { 730, 442.0f, 379.0f, 158.0f, 17.0f },   // "New Game"
        { 737, 442.0f, 425.0f, 151.0f, 17.0f },   // "Continue"
        { 738, 441.0f, 470.0f, 161.0f, 17.0f },   // "6th Night"
        { 731, 472.0f, 517.0f,  98.0f, 17.0f }    // "Extra"
    };
    for (i32 i = 0; i < 4; ++i) {
        u32 tint = 0xFFFFFFFF;
        if (i == (optionSelected & 3)) tint = 0xFF5050E0;         // selected
        if (i == 2 && !beat5)          tint = 0xFF606060;         // locked
        if (i == 3)                    tint = 0xFF909090;         // deferred
        Draw(kRows[i].img, kRows[i].x, kRows[i].y, kRows[i].w, kRows[i].h, tint);
    }

    // footer rows — v2.67: the dump's own art cells at their instance
    // spots: img 257 (398,733) "Press and hold DELETE…", img 964 (773,733)
    // the copyright banner, img 317 (979,712) the version badge. The debug
    // font rows (and their overlap struggle) are gone.
    DrawNat(257, 398.0f, 733.0f, 0xFFFFFFFF);
    DrawNat(964, 773.0f, 733.0f, 0xFFFFFFFF);
    DrawNat(317, 979.0f, 712.0f, 0xFFFFFFFF);

    DrawBars();          // v2.104: the 4:3 pillarbox bars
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

void FNaF4Render::RenderIntro() {
    // frames 6/17 "intro to plushtrap": the frame holds ONE object — the
    // dump's own title card (img 1267, 630x346 native, hotspot-corrected
    // (203,188)). The debug-font caption is gone.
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
    DrawNat(925, 0.0f, 28.0f, 0xFFFFFFFF);
    static const i32 kImg[10] = { 911, 904, 912, 914, 913, 1133, 315, 361, 1253, 915 };
    static const f32 kX[10]  = { 79, 80, 80, 79, 80, 82, 84, 85, 85, 80 };
    static const f32 kY[10]  = { 47, 87, 127, 167, 207, 247, 288, 328, 369, 707 };
    for (int i = 0; i < 10; ++i)
        DrawNat(kImg[i], kX[i], kY[i], (ex.row == i) ? 0xFFFF8080 : 0xFFFFFFFF);
    (void)kX; (void)kY;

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
        if (known && m_text) {
            // v2.160: the atlas carries the Wasco Sans face (the mapped
            // substitute - the face is not a Windows font).
            FaceScope fs(m_text, FontFace::WascoSans);
            // the paragraph's own colour: (139,0,0) - a dark red
            const i32 w = m_text->MeasureText(kNames[ex.pick]);
            F4DrawText(m_text, 586.0f - (f32)w, 34.0f, kNames[ex.pick], 0xFF8B0000u);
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
        const char* line = Fnaf4CsLineText(cs.curLine);
        if (line)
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
    Draw(977, 0.0f, 0.0f, 1024.0f, 768.0f, 0xFFFFFFFF);
    DrawNat(1172, 280.0f, 580.0f, 0xFFFFFFFF);
    DrawNat(1170, 420.0f, 580.0f, 0xFFFFFFFF);
    DrawNat(1169, 780.0f, 540.0f, 0xFFFFFFFF);
    Draw(1083, 140.0f, 100.0f, 812.0f, 158.0f, 0xFFFFFFFF);
    if (m_text) {
        // v2.154: the ending's "talk box" is the same object as the
        // cutscene's (the dump's frame 13, font 10 = "LCD Solid"), and the
        // game shows the same serif — Book Antiqua Regular (labeled
        // deviation, see the cutscene's note).
        FaceScope fs(m_text, FontFace::BookAntiqua);
        const i32 row = game.GetEndLine();
        const char* line = Fnaf4EndLineText(row);
        if (line) {
            const i32 n = game.GetEndLetters();
            char buf[96];
            i32 i = 0;
            for (const char* c = line; *c && i < n && i < 90; ++c, ++i)
                buf[i] = *c;
            buf[i] = '\0';
            F4DrawText(m_text, 160.0f, 120.0f, buf, Fnaf4EndLineColor(row));
            // the arrow shows only when the line finished typing
            const int len = (int)strlen(line);
            if (n >= len) DrawNat(1084, 900.0f, 200.0f, 0xFFFFFFFF);
        }
    }

    DrawBars();          // v2.104: the 4:3 pillarbox bars
}

} // namespace fnaf
