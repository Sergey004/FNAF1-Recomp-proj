/**
 * FNaF4Render.h: v2.61 — the FNAF4 renderer (title + the night loop).
 * Dump data: frame 1 "titlescreen" (1024x768), frame 3 "level" (1300x768),
 * and the animation frame tables of the view overlays (peek left/right,
 * closet, bed) from JSON/application.json.
 */

#ifndef FNAF4_RENDER_H
#define FNAF4_RENDER_H

#include "Types.h"

namespace fnaf {

class PakLoader;
class SpriteBatch;
class TextRenderer;
class FNaF4Game;

class FNaF4Render {
public:
    void Init(PakLoader* pak, SpriteBatch* batch, TextRenderer* text);

    void DrawBars();                              // the 4:3 pillarbox bars
    void RenderTitle(const FNaF4Game& game, f32 time);
    void RenderDisclaimer();                     // frame 0: the red banner (img 962)
    void RenderTest();                          // v2.74: frame 14 (the test room)
    void RenderNJScare();                       // v2.74: frame 15 (the nightmare scare)
    void RenderNightStart(i32 night);
    void RenderNightWin();
    void RenderDemo();                          // frame 16: img 313 fullscreen
    void RenderBedroom(const FNaF4Game& game, f32 time, f32 pan);
    void DrawAttack(const FNaF4Game& game);      // jumpscares + the bite

    // v2.64: the new flow screens
    void RenderGameOver();                       // frame 4
    void RenderGameOver2();                      // frame 8
    void RenderIntro(const FNaF4Game& game);     // frames 6/17
    void RenderNightWinDigits(const FNaF4Game& game);       // the 6 AM digits
    void RenderMinigame(const FNaF4Game& game);  // Plushtrap + BB
    void RenderLockbox(const FNaF4Game& game);   // frame 9
    void RenderExtras(const FNaF4Game& game);    // frame 10
    void RenderCutscene(const FNaF4Game& game);  // frame 12
    void RenderEnding(const FNaF4Game& game);    // frame 13

    // v2.76: the frame transition overlay (the dump's black STDT/FADE) —
    // drawn by the module LAST, outside any perspective capture.
    void DrawFade(f32 alpha);

private:
    void Draw(int handle, float fx, float fy, float fw, float fh, u32 color);
    // v2.67: native-size draw from the pak cell + CNTR-strip counter digits
    void DrawNat(int handle, float fx, float fy, u32 color);
    void DrawCounterNat(int value, const int* strip, float fx, float fy, u32 color);
    void DrawWorld(int handle, float wx, float wy, float fw, float fh,
                   float pan, u32 color);

    PakLoader*    m_pak;
    SpriteBatch*  m_batch;
    TextRenderer* m_text;
};

} // namespace fnaf

#endif // FNAF4_RENDER_H
