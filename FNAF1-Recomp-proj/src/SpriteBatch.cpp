/**
 * Five Nights at Freddy's 1 — Recompilation
 * SpriteBatch.cpp: Xbox 360 D3D9 sprite batch, self-contained.
 *
 * Why this file exists the way it does
 * ------------------------------------
 * The Xenos GPU has no fixed-function T&L path, unlike desktop D3D9.
 * SetVertexShader(NULL) does not fall back to FFP the way it does on PC.
 * Every draw call on this platform needs an actual vertex + pixel shader,
 * even for the simplest 2D quad.
 *
 * v2.2b: the shader pair is compiled AT RUNTIME from the HLSL strings below
 * with D3DXCompileShader (present in every XDK: d3dx9shader.h; on the 360
 * the only shader profiles are vs_3_0 and ps_3_0 -- any other vs_ or ps_
 * profile name is promoted there). NOTE TO EDITORS: never write "star-slash"
 * sequences (asterisk + slash) inside this comment, e.g. a glob like
 * "vs_* / ps_*" -- it silently closes the block comment and turns the rest
 * of the header into C++ tokens (that is exactly the v2.3.1 compile break).
 *
 * The previous scheme -- offline .vsh/.psh bytecode produced by the PC fxc.exe
 * and loaded from game:\Shaders\ -- could never work: Xenos does not execute
 * PC D3D9 shader tokens (see hedge-dev/XenosRecomp: 360 shader binaries are
 * a completely separate microcode), and if the files were not deployed the
 * init failed silently -> black screen. Now there is nothing external to
 * deploy, and if compilation ever fails, GetInitError() returns a readable
 * reason that main.cpp shows as a full-screen message instead of black.
 *
 * Vertex pipeline: POSITION float4 (screen space) -> vertex shader maps to
 * clip space with two scalar constant registers (c0 = scales, c1 = offsets).
 * Deliberately NOT a float4x4: HLSL matrices have a column_major/row_major
 * packing default that silently transposes your constants if you get the
 * convention wrong (on the 360 compiler the default packing is not obvious),
 * and a transposed ortho puts the translation into .w -- every pixel clips
 * away and you get an all-black frame. Scalar registers are convention-free.
 * POSITIONT was NOT used: it is a fixed-function concept and is unreliable
 * with custom shaders on Xenos.
 */

#include "SpriteBatch.h"
#include <cstdio>
#include <cstddef>
#include <cstring>
#include <stdio.h>      // _snprintf on the XDK CRT

#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
#include <xtl.h>
#include <d3d9.h>
#include <d3dx9.h>
#else
#error "Only Xbox 360 target supported"
#endif

namespace fnaf {

// ------------------------------------------------------------------
//  Embedded shaders (compiled at runtime, see file header)
// ------------------------------------------------------------------

static const char* kSpriteVS_HLSL =
    // c0 = (1/2W, -1/2H, 1, 0) scale, c1 = (-1, +1, 0, 0) offset.
    // Explicit scalar math: immune to matrix packing (column/row-major).
    "float4 kScale  : register(c0);\n"
    "float4 kOffset : register(c1);\n"
    "struct VS_IN  { float4 pos : POSITION; float4 color : COLOR0; float2 uv : TEXCOORD0; };\n"
    "struct VS_OUT { float4 pos : POSITION; float4 color : COLOR0; float2 uv : TEXCOORD0; };\n"
    "VS_OUT main(VS_IN i)\n"
    "{\n"
    "    VS_OUT o;\n"
    "    o.pos   = float4(i.pos.x * kScale.x + kOffset.x,\n"
    "                     i.pos.y * kScale.y + kOffset.y,\n"
    "                     i.pos.z * kScale.z + kOffset.z,\n"
    "                     1.0);\n"
    "    o.color = i.color;\n"
    "    o.uv    = i.uv;\n"
    "    return o;\n"
    "}\n";

static const char* kSpritePS_HLSL =
    "sampler2D tex0 : register(s0);\n"
    "struct PS_IN { float4 color : COLOR0; float2 uv : TEXCOORD0; };\n"
    "float4 main(PS_IN i) : COLOR0\n"
    "{\n"
    "    return tex2D(tex0, i.uv) * i.color;\n"
    "}\n";

// Scott Vision (Experimental): Deuteranomaly simulation on the COMPLETE
// composed frame. The strength is a scalar register rather than a matrix
// constant, so HLSL row/column packing cannot change the transform.
static const char* kDeuteranomalyPS_HLSL =
    "sampler2D tex0 : register(s0);\n"
    "struct PS_IN { float4 color : COLOR0; float2 uv : TEXCOORD0; };\n"
    "float4 gVision : register(c0);\n"   // x = 0..1 strength
    "float4 main(PS_IN i) : COLOR0\n"
    "{\n"
    "    float4 src = tex2D(tex0, i.uv) * i.color;\n"
    "    float3 filtered = float3(\n"
    "        dot(src.rgb, float3(0.367322, 0.860646, -0.227968)),\n"
    "        dot(src.rgb, float3(0.280085, 0.672501, 0.047413)),\n"
    "        dot(src.rgb, float3(-0.011820, 0.042940, 0.968881)));\n"
    "    return float4(lerp(src.rgb, filtered, gVision.x), src.a);\n"
    "}\n";

// v2.8 clean-room Panorama pixel shader. Re-implements the HWA version of
// Andos' Perspective extension (RPanorama.fx) from its documented math:
// for the HORIZONTAL direction, each output column reads a vertically
// squeezed band of the source, following a parabola. The serialized object
// is 1324x754 at (-22,-22) over a 1280x720 window; the vertex UVs are the
// object-normalized coords, and this shader maps them back into the
// 1280x720 window/capture space before sampling.
//
//   fB   = 1.0 - zoom / 754              (edge vertical scale; 1/754 = pixel height)
//   fC   = max(0.02, 1.0 + (fB-1)*curve*(u-0.5)^2)
//   dst  -> src:  src.xy = (u, (v - pivot) * fC + pivot)
//   object -> window:  win = (src*obj + origin) / windowSize
//
// Defaults (the serialized EDATA): zoom=300, pivot=0.5 (centerY=355),
// curve=4.0 -> fC(edge)=0.621. 'curve' replaces the literal 4.0 so the
// perspective tuner can flatten (0) or sharpen (>4) the bend live.
static const char* kPanoramaPS_HLSL =
    "sampler2D tex0 : register(s0);\n"
    "struct PS_IN { float4 color : COLOR0; float2 uv : TEXCOORD0; };\n"
    "float4 gParams : register(c0);\n"   // x = zoom, y = pivot (obj-normalized), z = curve
    "float4 gGeom  : register(c1);\n"    // x = objW, y = objH, z = orgX, w = orgY
    "float4 gWin   : register(c2);\n"    // x = winW, y = winH
    "float4 main(PS_IN i) : COLOR0\n"
    "{\n"
    "    float zoom = gParams.x;\n"
    "    float vc   = gParams.y;\n"
    "    float kc   = gParams.z;\n"
    "    float fB = 1.0 - zoom / gGeom.y;\n"
    "    float a  = i.uv.x - 0.5;\n"
    "    float fC = max(0.02, 1.0 + (fB - 1.0) * kc * a * a);\n"
    "    float2 src = float2(i.uv.x, (i.uv.y - vc) * fC + vc);\n"
    // v2.72: win = (obj + origin) / window — the v2.66 parameterization had
    // MINUS origin here, flipping the offset for negative origins (FNAF1's
    // -22 became +22: the whole warp shifted 44px and the clamped right/bottom
    // edge smeared the office at the right-door pan; v2.48 was correct).
    "    float2 win = float2((src.x * gGeom.x + gGeom.z) / gWin.x,\n"
    "                        (src.y *  gGeom.y + gGeom.w) /  gWin.y);\n"
    "    return tex2D(tex0, win) * i.color;\n"
    "}\n";

// Screen-space -> clip space for a 1280x720 back buffer, y down:
//   clip.x = x/640 - 1,  clip.y = 1 - y/360,  clip.z = z,  clip.w = 1
// Uploaded as two scalar float4 registers -- no matrix packing ambiguity.
static const float kVSScaleConst[4]  = { 1.0f/640.0f, -1.0f/360.0f, 1.0f, 0.0f };
static const float kVSOffsetConst[4] = { -1.0f, 1.0f, 0.0f, 0.0f };

static const D3DVERTEXELEMENT9 kSpriteVertexDecl[] = {
    { 0, offsetof(SpriteVertex, x),     D3DDECLTYPE_FLOAT4,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION,  0 },
    { 0, offsetof(SpriteVertex, color), D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR,     0 },
    { 0, offsetof(SpriteVertex, u),     D3DDECLTYPE_FLOAT2,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD,  0 },
    D3DDECL_END()
};

// ------------------------------------------------------------------
//  Runtime shader compilation helper
// ------------------------------------------------------------------

static bool CompileShaderFromMemory(D3DDeviceX* dev,
                                    const char* src,
                                    const char* profile,
                                    bool vertexStage,
                                    void** outShader,
                                    char* errOut, size_t errOutSize)
{
    *outShader = 0;
    if (errOutSize) errOut[0] = '\0';

    LPD3DXBUFFER codeBuf = 0;
    LPD3DXBUFFER errBuf  = 0;
    HRESULT hr = D3DXCompileShader(
        src, (UINT)strlen(src),
        NULL,           // defines
        NULL,           // include
        "main",
        profile,
        0,              // flags
        &codeBuf,
        &errBuf,
        NULL);          // constant table (registers are explicit in the HLSL)

    if (FAILED(hr) || !codeBuf) {
        const char* msg = errBuf ? (const char*)errBuf->GetBufferPointer() : "";
        _snprintf(errOut, errOutSize - 1,
                  "D3DXCompileShader(%s) failed hr=0x%08X: %.80s",
                  profile, (unsigned)hr, msg);
        errOut[errOutSize - 1] = '\0';
        if (errBuf) errBuf->Release();
        return false;
    }
    if (errBuf) errBuf->Release();

    HRESULT chr;
    if (vertexStage) {
        IDirect3DVertexShader9* vs = 0;
        chr = dev->CreateVertexShader((const DWORD*)codeBuf->GetBufferPointer(), &vs);
        if (SUCCEEDED(chr)) *outShader = vs;
    } else {
        IDirect3DPixelShader9* ps = 0;
        chr = dev->CreatePixelShader((const DWORD*)codeBuf->GetBufferPointer(), &ps);
        if (SUCCEEDED(chr)) *outShader = ps;
    }
    codeBuf->Release();

    if (FAILED(chr)) {
        _snprintf(errOut, errOutSize - 1,
                  "Create%sShader failed hr=0x%08X",
                  vertexStage ? "Vertex" : "Pixel", (unsigned)chr);
        errOut[errOutSize - 1] = '\0';
        return false;
    }
    return true;
}

// ------------------------------------------------------------------

SpriteBatch::SpriteBatch()
    : m_device(0)
    , m_vertices(0)
    , m_vertexCount(0)
    , m_currentTexture(0)
    , m_vertexShader(0)
    , m_pixelShader(0)
    , m_vertexDecl(0)
    , m_panRT(0)
    , m_panTex(0)
    , m_panPS(0)
    , m_deuteranomalyPS(0)
    , m_backRT(0)
    , m_panReady(false)
    , m_perspGeom()      // v2.66: defaults set in Init (FNAF1's office)
    , m_43Output(false)  // v2.189: 16:9 output until main.cpp says otherwise
    , m_ready(false)
{
    m_initError[0] = '\0';
    // FNAF1's serialized office object: 1324x754 at (-22,-22) over 1280x720
    m_perspGeom.objW = 1324.0f; m_perspGeom.objH = 754.0f;
    m_perspGeom.orgX = -22.0f;  m_perspGeom.orgY = -22.0f;
    m_perspGeom.winW = 1280.0f; m_perspGeom.winH = 720.0f;
}

SpriteBatch::~SpriteBatch()
{
    Shutdown();
}

bool SpriteBatch::Init(void* device)
{
    m_ready = false;
    m_initError[0] = '\0';
    if (!device) return false;
    m_device = device;
    D3DDeviceX* dev = (D3DDeviceX*)device;

    if (!m_vertices) {
        m_vertices = new SpriteVertex[MAX_SPRITES_PER_BATCH * 4];
    }
    m_vertexCount = 0;
    m_currentTexture = 0;

    // --- Vertex + pixel shaders (runtime compile, see file header) ---
    char err[160];
    if (!CompileShaderFromMemory(dev, kSpriteVS_HLSL, "vs_3_0", true,
                                 &m_vertexShader, err, sizeof(err))) {
        _snprintf(m_initError, sizeof(m_initError) - 1, "VS: %s", err);
        m_initError[sizeof(m_initError) - 1] = '\0';
        return false;
    }
    if (!CompileShaderFromMemory(dev, kSpritePS_HLSL, "ps_3_0", false,
                                 &m_pixelShader, err, sizeof(err))) {
        _snprintf(m_initError, sizeof(m_initError) - 1, "PS: %s", err);
        m_initError[sizeof(m_initError) - 1] = '\0';
        return false;
    }

    // --- Vertex declaration ---
    IDirect3DVertexDeclaration9* decl = NULL;
    HRESULT hr = dev->CreateVertexDeclaration(kSpriteVertexDecl, &decl);
    if (FAILED(hr)) {
        _snprintf(m_initError, sizeof(m_initError) - 1,
                  "CreateVertexDeclaration failed hr=0x%08X", (unsigned)hr);
        m_initError[sizeof(m_initError) - 1] = '\0';
        return false;
    }
    m_vertexDecl = decl;

    // --- v2.8 Panorama pixel shader (parabola, RPanorama.fx math) ---
    if (!CompileShaderFromMemory(dev, kPanoramaPS_HLSL, "ps_3_0", false,
                                 &m_panPS, err, sizeof(err))) {
        _snprintf(m_initError, sizeof(m_initError) - 1, "Panorama PS: %s", err);
        m_initError[sizeof(m_initError) - 1] = '\0';
        return false;
    }

    // --- Scott Vision (Experimental) fullscreen colour filter ---
    if (!CompileShaderFromMemory(dev, kDeuteranomalyPS_HLSL, "ps_3_0", false,
                                 &m_deuteranomalyPS, err, sizeof(err))) {
        _snprintf(m_initError, sizeof(m_initError) - 1, "Deuteranomaly PS: %s", err);
        m_initError[sizeof(m_initError) - 1] = '\0';
        return false;
    }

    // --- v2.8 capture render target + resolve texture ---
    // The capture lives in EDRAM (render targets are EDRAM-only on 360);
    // Resolve() copies it into m_panTex so it can be sampled as a texture.
    // The device's auto depth-stencil is disabled in main.cpp: back buffer
    // (3.7MB) + capture target (3.7MB) already nearly fill the 10MB EDRAM.
    {
        IDirect3DSurface9* rt  = 0;
        IDirect3DTexture9* tex = 0;
        HRESULT hrt = dev->CreateRenderTarget(1280, 720, D3DFMT_A8R8G8B8,
                                              D3DMULTISAMPLE_NONE, 0, FALSE,
                                              &rt, NULL);
        HRESULT htx = dev->CreateTexture(1280, 720, 1, 0, D3DFMT_A8R8G8B8,
                                         (D3DPOOL)0, &tex, NULL);
        if (FAILED(hrt) || !rt || FAILED(htx) || !tex) {
            _snprintf(m_initError, sizeof(m_initError) - 1,
                      "Perspective capture RT failed (rt=0x%08X tex=0x%08X)",
                      (unsigned)hrt, (unsigned)htx);
            m_initError[sizeof(m_initError) - 1] = '\0';
            if (rt)  rt->Release();
            if (tex) tex->Release();
            return false;
        }
        m_panRT  = rt;
        m_panTex = tex;
    }

    // --- v2.76: the 1x1 opaque WHITE texture for DrawSolid() ---
    // The frame fades (CFT's STDT/FADE) are black overlays; they must not
    // depend on a pak asset (F1's fade used to borrow img_23, which only
    // exists in the F1 pak — in module mode that is somebody else's image).
    // The sprite PS is tex2D(tex0,uv) * colour, so a 1x1 white texel makes
    // the result exactly the requested colour.
    {
        IDirect3DTexture9* tex = 0;
        HRESULT ht = dev->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8,
                                       (D3DPOOL)0, &tex, NULL);
        if (FAILED(ht) || !tex) {
            _snprintf(m_initError, sizeof(m_initError) - 1,
                      "Solid-rect texture failed (hr=0x%08X)", (unsigned)ht);
            m_initError[sizeof(m_initError) - 1] = '\0';
            return false;
        }
        D3DLOCKED_RECT lr;
        if (SUCCEEDED(tex->LockRect(0, &lr, NULL, 0))) {
            DWORD* px = (DWORD*)lr.pBits;
            px[0] = 0xFFFFFFFF;               // opaque white
            tex->UnlockRect(0);
        }
        m_whiteTex = tex;
    }

    m_panReady = true;
    m_ready = true;
    return true;
}

void SpriteBatch::Shutdown()
{
    if (m_vertexShader) { ((IDirect3DVertexShader9*)m_vertexShader)->Release(); m_vertexShader = 0; }
    if (m_pixelShader)  { ((IDirect3DPixelShader9*)m_pixelShader)->Release();   m_pixelShader = 0; }
    if (m_panPS)        { ((IDirect3DPixelShader9*)m_panPS)->Release();         m_panPS = 0; }
    if (m_deuteranomalyPS) { ((IDirect3DPixelShader9*)m_deuteranomalyPS)->Release(); m_deuteranomalyPS = 0; }
    if (m_vertexDecl)   { ((IDirect3DVertexDeclaration9*)m_vertexDecl)->Release(); m_vertexDecl = 0; }
    if (m_panRT)        { ((IDirect3DSurface9*)m_panRT)->Release();  m_panRT = 0; }
    if (m_panTex)       { ((IDirect3DTexture9*)m_panTex)->Release(); m_panTex = 0; }
    if (m_whiteTex)     { ((IDirect3DTexture9*)m_whiteTex)->Release(); m_whiteTex = 0; }
    if (m_backRT)       { ((IDirect3DSurface9*)m_backRT)->Release(); m_backRT = 0; }
    if (m_vertices)     { delete[] (SpriteVertex*)m_vertices; m_vertices = 0; }
    m_device = 0;
    m_vertexCount = 0;
    m_currentTexture = 0;
    m_panReady = false;
    m_ready = false;
}

void SpriteBatch::Begin()
{
    m_vertexCount = 0;
    m_currentTexture = 0;
}

void SpriteBatch::Draw(void* tex, float x, float y, float w, float h,
                       float u0, float v0, float u1, float v1, u32 color)
{
    if (!m_ready) return;
    if (m_vertexCount + 4 > MAX_SPRITES_PER_BATCH * 4) {
        Flush();
    }
    if (tex != m_currentTexture && m_vertexCount > 0) {
        Flush();
    }
    m_currentTexture = tex;

    SpriteVertex* v = (SpriteVertex*)m_vertices + m_vertexCount;
    v[0].x = x;     v[0].y = y;     v[0].z = 0.0f; v[0].w = 1.0f; v[0].u = u0; v[0].v = v0; v[0].color = color;
    v[1].x = x+w;   v[1].y = y;     v[1].z = 0.0f; v[1].w = 1.0f; v[1].u = u1; v[1].v = v0; v[1].color = color;
    v[2].x = x;     v[2].y = y+h;   v[2].z = 0.0f; v[2].w = 1.0f; v[2].u = u0; v[2].v = v1; v[2].color = color;
    v[3].x = x+w;   v[3].y = y+h;   v[3].z = 0.0f; v[3].w = 1.0f; v[3].u = u1; v[3].v = v1; v[3].color = color;
    m_vertexCount += 4;
}

void SpriteBatch::Draw(void* tex, float x, float y, float w, float h, u32 color)
{
    Draw(tex, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

// v2.76: a solid rectangle that needs no pak asset. The sprite PS is
// tex2D(tex0,uv) * colour, so with the 1x1 opaque white texture the
// result is exactly the requested colour (0xAARRGGBB, alpha in the top
// byte, SRCALPHA/INVSRCALPHA — not premultiplied).
void SpriteBatch::DrawSolid(float x, float y, float w, float h, u32 argb)
{
    if (!m_ready || !m_whiteTex) return;
    Draw(m_whiteTex, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, argb);
}

// General-purpose full-mesh primitive: one DrawPrimitiveUP for an explicit
// triangle list in screen space. Same shaders / declaration / blend state as
// the quad path (SetupRenderState). No longer used by the Perspective path
// (v2.8 replaced the per-sprite bent mesh with a render-target capture +
// parabola shader), but kept as a batch primitive.
void SpriteBatch::DrawTriangles(void* tex, const SpriteVertex* verts, int vertexCount)
{
    if (!m_ready || !verts || vertexCount < 3) return;
    if (m_vertexCount > 0) {
        Flush();
    }
    m_currentTexture = tex;
    SetupRenderState();

    D3DDeviceX* dev = (D3DDeviceX*)m_device;
    dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, vertexCount / 3,
                         (const void*)verts, sizeof(SpriteVertex));
}

// v2.8 -- Perspective post-process capture. Called from GameRender::Render*
// right before drawing the flat layer-0 scene: saves the back-buffer render
// target, switches to the 1280x720 EDRAM capture, clears it, and lets the
// following Draw*() calls land in the capture instead of the screen.
void SpriteBatch::BeginSceneCapture(u32 clearColor)
{
    if (!m_ready || !m_panReady) return;
    if (m_vertexCount > 0) Flush();
    D3DDeviceX* dev = (D3DDeviceX*)m_device;
    dev->GetRenderTarget(0, (D3DSurface**)&m_backRT);
    dev->SetRenderTarget(0, (D3DSurface*)m_panRT);
    dev->Clear(0, NULL, D3DCLEAR_TARGET, clearColor, 1.0f, 0);
}

// Flushes the queued layer-0 scene into the capture target, resolves the
// EDRAM capture into the sampleable m_panTex, then restores the back buffer.
void SpriteBatch::EndSceneCapture()
{
    if (!m_ready || !m_panReady) return;
    if (m_vertexCount > 0) Flush();
    D3DDeviceX* dev = (D3DDeviceX*)m_device;
    dev->Resolve(D3DRESOLVE_RENDERTARGET0, NULL, (D3DBaseTexture*)m_panTex,
                 NULL, 0, 0, NULL, 0.0f, 0, NULL);
    dev->SetRenderTarget(0, (D3DSurface*)m_backRT);
    if (m_backRT) {
        ((D3DSurface*)m_backRT)->Release();
        m_backRT = 0;
    }
}

// Draws the capture through the panorama parabola shader, full screen.
// zoom/centerY/curve mirror the serialized EDATA (300 / 355 / 4.0) and are
// the live Perspective-tuner knobs from GameRender.cpp.
void SpriteBatch::DrawPerspective(float zoom, float centerY, float curve)
{
    if (!m_ready || !m_panReady || !m_panTex || !m_panPS) return;
    if (m_vertexCount > 0) Flush();
    D3DDeviceX* dev = (D3DDeviceX*)m_device;

    // Same state as SetupRenderState, except the panorama PS + capture.
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    dev->SetTexture(0, (D3DTextureX*)m_panTex);
    dev->SetVertexDeclaration((IDirect3DVertexDeclaration9*)m_vertexDecl);
    dev->SetVertexShader((IDirect3DVertexShader9*)m_vertexShader);
    dev->SetPixelShader((IDirect3DPixelShader9*)m_panPS);
    dev->SetVertexShaderConstantF(0, kVSScaleConst, 1);
    dev->SetVertexShaderConstantF(1, kVSOffsetConst, 1);

    float p[4];
    p[0] = zoom;
    p[1] = (centerY - m_perspGeom.orgY) / m_perspGeom.objH;  // object-normalized pivot
    p[2] = curve;
    p[3] = 0.0f;
    dev->SetPixelShaderConstantF(0, p, 1);

    // v2.66: the per-game geometry (FNAF1's defaults = 1324x754 @(-22,-22)
    // over 1280x720; every game sets its own before the warp).
    float geo[4];
    geo[0] = m_perspGeom.objW; geo[1] = m_perspGeom.objH;
    geo[2] = m_perspGeom.orgX; geo[3] = m_perspGeom.orgY;
    dev->SetPixelShaderConstantF(1, geo, 1);
    float wn[4];
    wn[0] = m_perspGeom.winW; wn[1] = m_perspGeom.winH;
    wn[2] = 0.0f; wn[3] = 0.0f;
    dev->SetPixelShaderConstantF(2, wn, 1);

    // Full-screen quad whose UVs are the object-normalized coords of the
    // serialized object: the visible window sits in the interior, so the
    // parabola is sampled only over its real sub-range.
    SpriteVertex q[4];
    const float u0 = -m_perspGeom.orgX          / m_perspGeom.objW;
    const float v0 = -m_perspGeom.orgY          / m_perspGeom.objH;
    const float u1 = (m_perspGeom.winW - m_perspGeom.orgX) / m_perspGeom.objW;
    const float v1 = (m_perspGeom.winH - m_perspGeom.orgY) / m_perspGeom.objH;
    const u32 white = 0xFFFFFFFFu;

    q[0].x = 0.0f;    q[0].y = 0.0f;    q[0].z = 0.0f; q[0].w = 1.0f; q[0].u = u0; q[0].v = v0; q[0].color = white;
    q[1].x = 1280.0f; q[1].y = 0.0f;    q[1].z = 0.0f; q[1].w = 1.0f; q[1].u = u1; q[1].v = v0; q[1].color = white;
    q[2].x = 0.0f;    q[2].y = 720.0f;  q[2].z = 0.0f; q[2].w = 1.0f; q[2].u = u0; q[2].v = v1; q[2].color = white;
    q[3].x = 1280.0f; q[3].y = 720.0f;  q[3].z = 0.0f; q[3].w = 1.0f; q[3].u = u1; q[3].v = v1; q[3].color = white;

    dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(SpriteVertex));
}

void SpriteBatch::ApplyDeuteranomaly(int percent)
{
    if (percent <= 0 || !m_ready || !m_panReady || !m_panTex || !m_deuteranomalyPS)
        return;
    if (percent > 100) percent = 100;
    if (m_vertexCount > 0) Flush();

    D3DDeviceX* dev = (D3DDeviceX*)m_device;
    // Resolve the FINISHED back buffer into the same scratch texture used by
    // Perspective. EndSceneCapture() has already restored RT0 by this point,
    // so there is no nested capture and no second 1280x720 render target.
    dev->SetTexture(0, NULL);
    const HRESULT hr = dev->Resolve(D3DRESOLVE_RENDERTARGET0, NULL,
                                    (D3DBaseTexture*)m_panTex,
                                    NULL, 0, 0, NULL, 0.0f, 0, NULL);
    if (FAILED(hr)) return;   // keep the original, unfiltered frame

    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    dev->SetTexture(0, (D3DTextureX*)m_panTex);
    dev->SetVertexDeclaration((IDirect3DVertexDeclaration9*)m_vertexDecl);
    dev->SetVertexShader((IDirect3DVertexShader9*)m_vertexShader);
    dev->SetPixelShader((IDirect3DPixelShader9*)m_deuteranomalyPS);
    dev->SetVertexShaderConstantF(0, kVSScaleConst, 1);
    dev->SetVertexShaderConstantF(1, kVSOffsetConst, 1);

    const float strength[4] = { (float)percent * 0.01f, 0.0f, 0.0f, 0.0f };
    dev->SetPixelShaderConstantF(0, strength, 1);

    SpriteVertex q[4];
    const u32 white = 0xFFFFFFFFu;
    q[0].x = 0.0f;    q[0].y = 0.0f;    q[0].z = 0.0f; q[0].w = 1.0f; q[0].u = 0.0f; q[0].v = 0.0f; q[0].color = white;
    q[1].x = 1280.0f; q[1].y = 0.0f;    q[1].z = 0.0f; q[1].w = 1.0f; q[1].u = 1.0f; q[1].v = 0.0f; q[1].color = white;
    q[2].x = 0.0f;    q[2].y = 720.0f;  q[2].z = 0.0f; q[2].w = 1.0f; q[2].u = 0.0f; q[2].v = 1.0f; q[2].color = white;
    q[3].x = 1280.0f; q[3].y = 720.0f;  q[3].z = 0.0f; q[3].w = 1.0f; q[3].u = 1.0f; q[3].v = 1.0f; q[3].color = white;
    dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(SpriteVertex));

    // Do not leave the resolve destination bound as a sampler for the next
    // capture/filter pass. Ordinary Draw calls restore their own state.
    dev->SetTexture(0, NULL);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
}

void SpriteBatch::SetPerspectiveGeometry(const PerspGeom& g) {
    m_perspGeom = g;
}

// v2.189: 4:3 output — squeeze the finished 1280x720 frame into the central
// 960x720 (x = 160..1120) of the back buffer. Only the OUTPUT is squeezed;
// every game still renders its untouched 1280x720 logical space, so no
// asset mapping or game logic changes. The console's 4:3 output path
// (dwDisplayWidth 1024, fIsWideScreen FALSE) stretches the 1280-wide
// buffer back to the panel, restoring 4:3 proportions instead of the
// 16:9-stretched look. Side bands keep the FrameBegin clear colour.
// Same resolve/re-draw shape as ApplyDeuteranomaly; the plain sprite PS
// does the copy (tex2D * white), no new shader.
void SpriteBatch::SetOutput43(bool on) { m_43Output = on; }

void SpriteBatch::Apply43Squeeze()
{
    if (!m_43Output || !m_ready || !m_panReady || !m_panTex) return;
    if (m_vertexCount > 0) Flush();

    D3DDeviceX* dev = (D3DDeviceX*)m_device;
    dev->SetTexture(0, NULL);
    const HRESULT hr = dev->Resolve(D3DRESOLVE_RENDERTARGET0, NULL,
                                    (D3DBaseTexture*)m_panTex,
                                    NULL, 0, 0, NULL, 0.0f, 0, NULL);
    if (FAILED(hr)) return;   // keep the original, unsqueezed frame

    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    dev->SetTexture(0, (D3DTextureX*)m_panTex);
    dev->SetVertexDeclaration((IDirect3DVertexDeclaration9*)m_vertexDecl);
    dev->SetVertexShader((IDirect3DVertexShader9*)m_vertexShader);
    dev->SetPixelShader((IDirect3DPixelShader9*)m_pixelShader);
    dev->SetVertexShaderConstantF(0, kVSScaleConst, 1);
    dev->SetVertexShaderConstantF(1, kVSOffsetConst, 1);

    // 960x720 at x = 160: 4:3 content inside the 16:9 back buffer.
    SpriteVertex q[4];
    const u32 white = 0xFFFFFFFFu;
    q[0].x = 160.0f;  q[0].y = 0.0f;    q[0].z = 0.0f; q[0].w = 1.0f; q[0].u = 0.0f; q[0].v = 0.0f; q[0].color = white;
    q[1].x = 1120.0f; q[1].y = 0.0f;    q[1].z = 0.0f; q[1].w = 1.0f; q[1].u = 1.0f; q[1].v = 0.0f; q[1].color = white;
    q[2].x = 160.0f;  q[2].y = 720.0f;  q[2].z = 0.0f; q[2].w = 1.0f; q[2].u = 0.0f; q[2].v = 1.0f; q[2].color = white;
    q[3].x = 1120.0f; q[3].y = 720.0f;  q[3].z = 0.0f; q[3].w = 1.0f; q[3].u = 1.0f; q[3].v = 1.0f; q[3].color = white;
    dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(SpriteVertex));

    dev->SetTexture(0, NULL);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
}

void SpriteBatch::End()
{
    Flush();
}

// v2.57: point-sampled single quad. Paint order stays exact: queued LINEAR
// quads flush first, the sampler switches to POINT for this one quad, then
// back to LINEAR. (The static overlay is one quad per frame, so the state
// churn is negligible.)
void SpriteBatch::DrawPoint(void* tex, float x, float y, float w, float h,
                            float u0, float v0, float u1, float v1,
                            u32 color) {
    if (!m_ready) return;
    Flush();
    D3DDeviceX* dev = (D3DDeviceX*)m_device;
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    Draw(tex, x, y, w, h, u0, v0, u1, v1, color);
    Flush();
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
}

void SpriteBatch::SetupRenderState()
{
    D3DDeviceX* dev = (D3DDeviceX*)m_device;
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

    dev->SetTexture(0, (D3DTextureX*)m_currentTexture);

    // Programmable pipeline only: explicit shaders + declaration + scalars.
    dev->SetVertexDeclaration((IDirect3DVertexDeclaration9*)m_vertexDecl);
    dev->SetVertexShader((IDirect3DVertexShader9*)m_vertexShader);
    dev->SetPixelShader((IDirect3DPixelShader9*)m_pixelShader);
    dev->SetVertexShaderConstantF(0, kVSScaleConst, 1);
    dev->SetVertexShaderConstantF(1, kVSOffsetConst, 1);
}

void SpriteBatch::Flush()
{
    if (!m_ready || m_vertexCount == 0) return;

    SetupRenderState();

    D3DDeviceX* dev = (D3DDeviceX*)m_device;

    const int spriteCount = m_vertexCount / 4;
    int base = 0;
    for (int i = 0; i < spriteCount; ++i) {
        dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2,
                             (SpriteVertex*)m_vertices + base,
                             sizeof(SpriteVertex));
        base += 4;
    }

    m_vertexCount = 0;
}

} // namespace fnaf
