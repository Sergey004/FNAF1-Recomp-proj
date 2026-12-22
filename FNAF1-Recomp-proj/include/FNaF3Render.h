/**
 * FNaF3Render.h: v2.61 — the FNAF3 renderer (title + the night loop).
 * Same pattern as FNaF2Render: stateless, fed the game state by the module.
 * Dump data: frame 1 "title" (1024x768), frame 3 "Frame 1" (2000x768).
 */

#ifndef FNAF3_RENDER_H
#define FNAF3_RENDER_H

#include "Types.h"

namespace fnaf {

class PakLoader;
class SpriteBatch;
class TextRenderer;
class FNaF3Game;

class FNaF3Render {
public:
    void Init(PakLoader* pak, SpriteBatch* batch, TextRenderer* text);

    void DrawBars();                              // the 4:3 pillarbox bars
    void RenderTitle(const FNaF3Game& game, f32 time);
    void RenderDisclaimer();                     // frame 0: the banner (img 329)
    void RenderNightStart(i32 night, f32 t);
    void RenderStatic6();
    void RenderNextDay(i32 night);
    void RenderOffice(const FNaF3Game& game, f32 time);
    void RenderMonitor(const FNaF3Game& game, f32 time);
    void DrawAttack(const FNaF3Game& game);      // the office jumpscares

    // v2.76: the frame transition overlay (the dump's black STDT/FADE) —
    // drawn by the module LAST, outside the perspective capture.
    void DrawFade(f32 alpha);
    void RenderPanel(const FNaF3Game& game);     // maintenance panel (also used
                                                 //  directly by the offline audit)

    // v2.62: the dump's end screens
    void RenderAd();                             // frame 8: COMING SOON newspaper
    void RenderRare2();                          // frame 13: the glitch screen
    void RenderEndScreen(i32 which);             // 0 chooser / 1 bad / 2 good / 3 end2

    // v2.63: the new flow screens + the minigames/cutscenes/extras
    void RenderWait();                           // frame 7: the 100 ms black
    void RenderStaticDeath(f32 time = 0.0f);          // frame 4: the death static
    void RenderGameOver();                       // frame 6
    void RenderDemoEnd();                        // v2.91: frame 15 (img 46)
    void RenderRare(i32 id);                     // frames 12/13/14 (225/228/252)
    void RenderLoad(f32 t);                      // frame 18: the glitch loader
    void RenderCutscene(const FNaF3Game& game, f32 time);   // frame 16
    void RenderMinigame(const FNaF3Game& game, f32 time);   // frames 19-24
    void RenderExtras(const FNaF3Game& game, f32 time);     // frame 25

private:
    void Draw(int handle, float fx, float fy, float fw, float fh, u32 color);
    // v2.67: native-size draw from the pak cell + CNTR-strip counter digits
    void DrawNat(int handle, float fx, float fy, u32 color);
    void DrawCounterNat(int value, const int* strip, float fx, float fy, u32 color);
    void DrawWorld(int handle, float wx, float wy, float fw, float fh,
                   float pan, u32 color);
    // v2.182: the flip-down screens as world objects inside RenderOffice
    void DrawMonitorWorld(const FNaF3Game& game, float pan, f32 time);
    void DrawMapLayer4(const FNaF3Game& game, float pan);
    void DrawPanelLayer4(const FNaF3Game& game, float pan);
    // v2.182: the cam map shared by the screen-space audit path
    // (RenderMonitor) and the layer-4 world path (DrawMapLayer4)
    typedef void (FNaF3Render::*MapDrawFn)(int, float, float, float, float, u32);
    void DrawMapAt(const FNaF3Game& game, float ox, float oy, bool text,
                   MapDrawFn draw);
    // Sized draw wrappers for DrawMapAt: the screen-space path and the
    // layer-4 world path (fw==0 = native-size plate)
    void DrawMapScreen(int handle, float fx, float fy, float fw, float fh,
                       u32 color);
    void DrawMapWorld(int handle, float wx, float wy, float fw, float fh,
                      u32 color);
    int  StaticFrame(f32 time) const;
    void RenderMap(const FNaF3Game& game);       // map overlay (screen space)
    // v2.69: the layer-4 night/hour HUD cluster (screen-fixed, per dump)
    void DrawHud(const FNaF3Game& game);

    PakLoader*    m_pak;
    SpriteBatch*  m_batch;
    TextRenderer* m_text;
    f32           m_mapPan;          // v2.182: pan for DrawMapWorld
};

} // namespace fnaf

#endif // FNAF3_RENDER_H
