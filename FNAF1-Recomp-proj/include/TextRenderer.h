/**
 * Five Nights at Freddy's 1 -- Recompilation
 * TextRenderer.h: bitmap-font text rendering for Xbox 360 XDK
 *
 * The XDK has no ID3DXFont and no GDI -- the previous stub version of this
 * class drew NOTHING, which contributed to the "black screen". v2.2 renders
 * real text: an embedded 160x160 RGBA atlas (ASCII 32..126, Liberation Mono)
 * is decoded with D3DXCreateTextureFromFileInMemoryEx (present in the XDK
 * d3dx9tex.h) and each character is batched as a white-glyph quad through
 * fnaf::SpriteBatch, tinted by the requested color.
 */

#ifndef FNAF_TEXTRENDERER_H
#define FNAF_TEXTRENDERER_H

#include "Types.h"
#include "font_atlas.h"   // the mega atlas: the face blocks + the advances

#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
#include <xtl.h>
#include <d3d9.h>
#include <d3dx9.h>
typedef D3DDevice D3DDeviceX;
#else
#error "Only Xbox 360 target supported"
#endif

namespace fnaf {

class SpriteBatch;

class TextRenderer {
public:
    TextRenderer();
    ~TextRenderer();

    // Initialize with the embedded font atlas. `batch` must be an
    // initialized fnaf::SpriteBatch (quads are queued through it).
    // heightPx: desired text height in pixels; glyphs are scaled
    // from their native 16 px cell accordingly.
    bool Init(void* device, SpriteBatch* batch, i32 heightPx = 16);

    void Shutdown();

    // Draw text at (x, y). color: D3DCOLOR (0xAARRGGBB).
    // Call only between BeginScene and EndScene.
    void DrawText(i32 x, i32 y, const char* text, u32 color);
    void DrawTextf(i32 x, i32 y, u32 color, const char* fmt, ...);
    void DrawTextCentered(i32 y, const char* text, u32 color, i32 screenWidth = 1280);
    void DrawTextCenteredXY(i32 cx, i32 cy, const char* text, u32 color);

    // v2.137: the atlas is a MEGA atlas - one block of cells per face (the
    // idea the Clickteam games use). Pick the face for the next draws;
    // face 0 is the port's UI face. The names are in g_fontFaceNames[].
    void SetFace(i32 face);
    // pick a face by the name the CTF font bank uses ("Tahoma", "LCD
    // Solid", ...) - the atlas can be re-baked in any order. Returns false
    // when the atlas has no such face (the current face is kept).
    bool SetFaceByName(const char* name);
    i32  GetFace() const { return m_face; }
    static i32 FaceCount() { return FONT_ATLAS_FACES; }
    static const char* FaceName(i32 face) {
        return (face >= 0 && face < FONT_ATLAS_FACES) ? g_fontFaceNames[face] : "?";
    }

    // Approximate width in pixels (the face's advance * chars)
    i32 MeasureText(const char* text) const;

    bool IsInitialized() const { return m_initialized; }

private:
    void*      m_device;
    void*      m_fontTexture;   // IDirect3DTexture9* from the atlas PNG
    SpriteBatch* m_batch;
    float      m_scale;         // requested height / native cell height
    i32        m_face;           // the current face block
    bool       m_initialized;
    char       m_fmtBuf[512];
};

// Pre-defined colors (D3DCOLOR = 0xAARRGGBB)
namespace TextColor {
    static const u32 WHITE       = 0xFFFFFFFF;
    static const u32 GRAY        = 0xFF888888;
    static const u32 DARK_GRAY   = 0xFF444444;
    static const u32 RED         = 0xFFFF0000;
    static const u32 GREEN       = 0xFF00FF00;
    static const u32 YELLOW      = 0xFFFFFF00;
    static const u32 ORANGE      = 0xFFFF8800;
    static const u32 DIM_WHITE   = 0xFFAAAAAA;
    static const u32 POWER_GREEN = 0xFF44FF44;
    static const u32 POWER_RED   = 0xFFFF4444;
    static const u32 CAMERA_NAME = 0xFFFFCC00;
}

// v2.138: the CTF faces (the names the Clickteam font banks use - they must
// match g_fontFaceNames[] in font_atlas.h). Every text the games show is
// drawn with the face the dump asks for; see docs/CTF_FONTS.md.
namespace FontFace {
    static const char* const Consolas           = "Consolas";
    static const char* const Tahoma             = "Tahoma";
    static const char* const TimesNewRoman      = "Times New Roman";
    static const char* const Arial              = "Arial";
    static const char* const Verdana            = "Verdana";
    static const char* const TrebuchetMS        = "Trebuchet MS";
    static const char* const ArialNarrow        = "Arial Narrow";
    static const char* const BookAntiqua        = "Book Antiqua";
    static const char* const EdwardianScriptITC = "Edwardian Script ITC";
    static const char* const LucidaSansUnicode  = "Lucida Sans Unicode";
    static const char* const TwCenMT            = "Tw Cen MT Condensed";
    static const char* const SitkaText          = "Sitka Text";
    static const char* const Terminal           = "Terminal";
    static const char* const LcdSolid           = "LCD Solid";
    static const char* const ComputersInLove    = "5Computers In Love";
    static const char* const OcrAExtended       = "OCR A Extended";
    static const char* const OcrAStd            = "OCR A Std";
    // v2.160: FNAF4's extras animatronic names ask for Wasco Sans.  It is
    // not a Windows font, so the atlas carries the mapped substitute (the
    // free Noto Sans; fonts/FONT-MAPPING.csv) under the CTF face name.
    static const char* const WascoSans          = "Wasco Sans";
}

// v2.138: switch the face for a block of draws and put the old one back
// (one TextRenderer is shared by every game). Use it like:
//     FaceScope fs(m_text, FontFace::LcdSolid);
//     m_text->DrawText(...);
class FaceScope {
public:
    FaceScope(TextRenderer* t, const char* face)
        : m_text(t)
        , m_prev(t ? t->GetFace() : 0)
    {
        if (m_text) m_text->SetFaceByName(face);
    }
    ~FaceScope() {
        if (m_text) m_text->SetFace(m_prev);
    }
private:
    FaceScope(const FaceScope&);
    FaceScope& operator=(const FaceScope&);
    TextRenderer* m_text;
    i32           m_prev;
};

} // namespace fnaf

#endif // FNAF_TEXTRENDERER_H
