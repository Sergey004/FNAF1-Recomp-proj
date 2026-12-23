/**
 * PakLoader.cpp: Xbox 360 .pak loader
 */

#include "PakLoader.h"
#include <cstdio>
#include <cstring>
#include <new>          // std::nothrow — the loader NEVER throws: the project
                        // builds without /EHsc, so a throwing new here would
                        // take the whole process down (the v2.92 console
                        // crash was exactly that). Every allocation below is
                        // nothrow and checked.
#include "XdkCompat.h"   // Snprintf (XDK CRT predates C99 snprintf)

#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
#include <xtl.h>
#include <d3d9.h>
#include <xgraphics.h>   // XGGetGpuFormat, XGTileTextureLevel
#endif

namespace fnaf {

#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
// ------------------------------------------------------------------
//  v2.3: DXT byte-order conversion (pak layout -> Xenos GPU layout)
//
//  Official XDK references:
//   * "Big-Endian vs. Little-Endian" (XDK docs): resources authored on
//     PC are little-endian and need a swap to be consumed by the 360;
//     DXT textures use GPUENDIAN_8IN16, i.e. an 8-in-16 swap -- ADJACENT
//     BYTE PAIRS, not whole words ("abcdefgh" -> "badcfehg").
//   * "Xbox 360 Texture and Render Target Layouts" (ATG white paper):
//     a DXT5A block stored on the 360 is "80 82 ..." with Anchor0=0x82
//     and Anchor1=0x80 -- i.e. the SECOND anchor byte comes first in
//     memory, exactly what an 8-in-16 swap of the PC layout produces.
//   * XDK d3d9types.h: D3DFMT_DXT1/DXT4/5 are defined with
//     GPUENDIAN_8IN16; D3DFMT_A8R8G8B8 with GPUENDIAN_8IN32.
//
//  The pak was built with "whole-word big-endian" DXT fields, which is
//  a DIFFERENT permutation from the 8-in-16 swap the GPU expects:
//
//                      PC/LE bytes       pak (BE words)    GPU (8-in-16)
//    DXT5 anchors      a0 a1             a0 a1             a1 a0
//    DXT5 alpha idx    i0..i5            i5..i0 (reverse)  i1 i0 i3 i2 i5 i4
//    DXT* color u16s   lo hi             hi lo             hi lo        (same)
//    DXT* color idx    i0 i1 i2 i3       i3 i2 i1 i0       i1 i0 i3 i2
//
//  ConvertBlock converts each pak block into the GPU layout in place.
// ------------------------------------------------------------------

static void ConvertDxt1Block(u8* b)
{
    // bytes 0..3: color endpoints (u16 BE == 8-in-16 form) -- unchanged.
    // bytes 4..7: pak [i3 i2 i1 i0] -> GPU [i1 i0 i3 i2].
    u8 t;
    t = b[4]; b[4] = b[6]; b[6] = t;   // swap 16-bit halves
    t = b[5]; b[5] = b[7]; b[7] = t;
}

static void ConvertDxt5Block(u8* b)
{
    // bytes 0..1: alpha anchors, pak [a0 a1] -> GPU [a1 a0].
    u8 t = b[0]; b[0] = b[1]; b[1] = t;
    // bytes 2..7: alpha indices, pak [i5 i4 i3 i2 i1 i0] ->
    //             GPU [i1 i0 i3 i2 i5 i4].
    u8 tmp[6];
    for (int k = 0; k < 6; ++k) tmp[k] = b[2 + k];       // i5 i4 i3 i2 i1 i0
    b[2] = tmp[4]; b[3] = tmp[5];                        // i1 i0
    b[4] = tmp[2]; b[5] = tmp[3];                        // i3 i2
    b[6] = tmp[0]; b[7] = tmp[1];                        // i5 i4
    // bytes 8..11: color endpoints -- unchanged.
    // bytes 12..15: color indices, same permutation as DXT1.
    t = b[12]; b[12] = b[14]; b[14] = t;
    t = b[13]; b[13] = b[15]; b[15] = t;
}

// Convert a whole pak DXT image (rows of blocks, tightly packed) from the
// pak's big-endian-word encoding to the GPU's 8-in-16 layout.
static void ConvertDxtPakToGpu(u8* data, u32 sizeBytes, bool dxt5)
{
    const u32 block = dxt5 ? 16u : 8u;
    for (u32 off = 0; off + block <= sizeBytes; off += block) {
        if (dxt5) ConvertDxt5Block(data + off);
        else      ConvertDxt1Block(data + off);
    }
}
#endif

PakLoader::PakLoader()
    : m_device(0)
    , m_textures(0)
    , m_numTextures(0)
    , m_texHash(0)          // v2.102: name -> index hash
    , m_texHashMask(-1)
    , m_sounds(0)
    , m_numSounds(0)
    , m_texts(0)        // v2.191
    , m_numTexts(0)
    , m_pakData(0)
    , m_pakSize(0)
    , m_pakVersion(1)  // default to v1 for backward compat
    , m_owned(0)
    , m_file(0)            // v2.29 streaming state
    , m_streaming(false)
    , m_overlayFile(0)        // v2.188: mod overlay state
    , m_overlayData(0)
    , m_overlayDataSize(0)
    , m_overlayBaseTex(0)
    , m_overlayBaseSnd(0)
    , m_overlayReplaced(0)
    , m_overlayAdded(0)
    , m_overlayStreaming(false)
    , m_overlayVersion(1)
    , m_thread(0)
    , m_wakeEvent(0)
    , m_cs(0)
    , m_loadCs(0)   // v2.81
    , m_qHead(0)
    , m_qTail(0)
    , m_sQHead(0)
    , m_sQTail(0)
    , m_quit(false)
{
    m_overlayPath[0] = 0;   // v2.188: no overlay until SetOverlay()
}

// v2.190: the v2.6 sound-normalization helpers (RIFF walk, byte-order
// vote, 8-bit expansion, in-place swaps) are retired: AudioDecoders
// produces platform-native PCM16 from RIFF/WAVE, MP3 and headerless PCM,
// and PakLoader hands every sound to it raw.

void PakLoader::FreeOwned() {
    OwnedBuf* b = m_owned;
    while (b) {
        OwnedBuf* nx = b->next;
        delete[] b->data;
        delete b;
        b = nx;
    }
    m_owned = 0;
}

PakLoader::~PakLoader()
{
    Unload();
}

u32 PakLoader::LoadBE32(const u8* p)
{
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

void PakLoader::Unload()
{
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    // v2.29: stop the streaming preload worker first
    if (m_thread || m_wakeEvent) {
        m_quit = true;
        if (m_wakeEvent) SetEvent((HANDLE)m_wakeEvent);
        if (m_thread) { WaitForSingleObject((HANDLE)m_thread, 2000); CloseHandle((HANDLE)m_thread); }
        if (m_wakeEvent) CloseHandle((HANDLE)m_wakeEvent);
        m_thread = 0; m_wakeEvent = 0;
    }
    if (m_cs) { DeleteCriticalSection((CRITICAL_SECTION*)m_cs); delete (CRITICAL_SECTION*)m_cs; m_cs = 0; }
    if (m_loadCs) { DeleteCriticalSection((CRITICAL_SECTION*)m_loadCs); delete (CRITICAL_SECTION*)m_loadCs; m_loadCs = 0; }
#endif   // off-Xbox the worker/CS members are always null (see LoadStreaming)
    if (m_textures) {
        for (int i = 0; i < m_numTextures; ++i) {
            if (m_textures[i].texture) {
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
                ((IDirect3DTexture9*)m_textures[i].texture)->Release();
#endif
                m_textures[i].texture = 0;
            }
        }
        delete[] m_textures;
        m_textures = 0;
    }
    delete[] m_texHash;     // v2.102
    m_texHash = 0;
    m_texHashMask = -1;
    if (m_sounds) {
        // data is inside m_pakData, not owned separately
        delete[] m_sounds;
        m_sounds = 0;
    }
    // v2.191: text blobs are inside m_pakData (base) or OwnedBuf copies
    // (overlay) — never owned by the table itself.
    delete[] m_texts;
    m_texts = 0;
    if (m_pakData) {
        // Use XPhysicalAlloc? For now free with delete
        delete[] m_pakData;
        m_pakData = 0;
    }
    FreeOwned();
    m_numTextures = 0;
    m_numSounds = 0;
    m_numTexts = 0;     // v2.191
    m_device = 0;
    m_pakSize = 0;
    // v2.29 streaming state
    if (m_file) { fclose((FILE*)m_file); m_file = 0; }
    m_streaming = false;
    m_qHead = m_qTail = 0;
    m_quit = false;
    // v2.188: mod overlay state — the overlay FILE* and its resident
    // region are owned here; the overlay path itself is remembered so
    // the next Load() can re-apply the same mod (see SetOverlay).
    if (m_overlayFile) { fclose((FILE*)m_overlayFile); m_overlayFile = 0; }
    delete[] m_overlayData;
    m_overlayData = 0;
    m_overlayDataSize = 0;
    m_overlayBaseTex = 0;
    m_overlayBaseSnd = 0;
    m_overlayReplaced = 0;
    m_overlayAdded = 0;
    m_overlayStreaming = false;
    m_overlayVersion = 1;
}

// ---- v2.29: GPU upload for one texture entry, shared by the eager and
// streaming paths. `blob` is the raw pak payload (in-RAM pointer in eager
// mode, staging buffer in streaming mode). ----
void PakLoader::UploadTexture(int idx, const u8* blob)
{
    PakLoadedTexture& t = m_textures[idx];
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    const u32 fmt = t.format;
    const u32 alignW = t.alignedWidth;
    const u32 alignH = t.alignedHeight;
    const u32 dataSize = t.dataSize;

    D3DFORMAT d3dFmt = D3DFMT_A8R8G8B8;
    if (fmt == 0) d3dFmt = D3DFMT_DXT1;
    else if (fmt == 2) d3dFmt = D3DFMT_DXT5;
    else if (fmt == 3) d3dFmt = D3DFMT_A8R8G8B8;

    // v2.3: Xenos textures created with D3DFMT_DXT1/DXT5/A8R8G8B8 are
    // TILED. LockRect hands out the raw tiled bits -- a raw memcpy of
    // linear pak data produced garbled pixels. The XDK utility
    // XGTileTextureLevel swizzles a linear source image into the locked
    // (tiled) level, handling packed miptails and block formats.
    // v2.3 also converts each DXT block from the pak's big-endian-word
    // encoding into the GPU's 8-in-16 layout (see the block comment at
    // the top of this file and docs/XDK_NOTES.md section 8); without it
    // DXT alpha anchors and texel indices decode wrong (garbled art).
    IDirect3DTexture9* tex = 0;
    // v2.3: the pool parameter is documented as "Unused; use 0" on Xbox 360.
    // (D3DPOOL)0 -- MSVC has no implicit int->enum conversion.
    HRESULT hr = ((D3DDevice*)m_device)->CreateTexture(alignW, alignH, 1, 0, d3dFmt, (D3DPOOL)0, &tex, NULL);
    t.texture = (void*)tex;
    if (SUCCEEDED(hr) && tex) {
        D3DLOCKED_RECT lr;
        if (SUCCEEDED(tex->LockRect(0, &lr, NULL, 0))) {
            const u8* src = blob;
            // Source stride: one BLOCK row for the compressed formats
            // (tiled addressing runs in texel/block units, see
            // XGAddress2DTiledOffset), one pixel row for ARGB.
            UINT srcRowPitch;
            switch (d3dFmt) {
                case D3DFMT_DXT1: srcRowPitch = (alignW / 4) * 8;  break; // 4 bpp
                case D3DFMT_DXT5: srcRowPitch = (alignW / 4) * 16; break; // 8 bpp
                default:          srcRowPitch = alignW * 4;        break; // 32 bpp
            }

            // v2.3: convert pak DXT blocks from big-endian-word layout
            // to the GPU's 8-in-16 layout first (see the block comment
            // above ConvertDxt1Block). XGTileTextureLevel copies bytes
            // verbatim -- it does not do any endian fix-up.
            const bool isDxt5 = (d3dFmt == D3DFMT_DXT5);
            bool isDxt  = (d3dFmt == D3DFMT_DXT1 || isDxt5);
            u8* conv = 0;
            if (isDxt && dataSize > 0 && dataSize <= 64u * 1024u * 1024u) {
                conv = new (std::nothrow) u8[dataSize];
                if (conv) {
                    memcpy(conv, src, dataSize);
                    ConvertDxtPakToGpu(conv, dataSize, isDxt5);
                    src = conv;
                } else {
                    // OOM: fall back to the unconverted blob (the texture
                    // renders garbled instead of taking the process down).
                    isDxt = false;
                }
            }

            XGTileTextureLevel(alignW, alignH, 0, XGGetGpuFormat(d3dFmt), 0,
                               lr.pBits, NULL, src, srcRowPitch, NULL);
            delete[] conv;
            tex->UnlockRect(0);
        }
    }
#endif
    t.gpuReady = true;
}

bool PakLoader::Load(const char* pakPath, void* device)
{
    if (!pakPath || !device) return false;
    Unload();
    m_device = device;

    // v2.188: remember the overlay for this load; it is applied after
    // the base pak parses (see ApplyOverlayEager). Unload() above
    // cleared m_overlayFile/m_overlayData but kept m_overlayPath.
    char overlayPath[128];
    Snprintf(overlayPath, sizeof(overlayPath), "%s", m_overlayPath);

    // Load file into memory (Xbox: use fopen, for large pak use XPhysicalAlloc)
    FILE* f = fopen(pakPath, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); return false; }
    m_pakSize = (u32)sz;
    m_pakData = new (std::nothrow) u8[m_pakSize];
    if (!m_pakData) { fclose(f); return false; }
    if ((long)fread(m_pakData, 1, m_pakSize, f) != sz) { fclose(f); Unload(); return false; }
    fclose(f);

    const u8* p = m_pakData;
    u32 magic = LoadBE32(p); p += 4;
    if (magic != 0x464E4146) { Unload(); return false; } // 'FNAF'
    u32 version = LoadBE32(p); p += 4;
    u32 numTex = LoadBE32(p); p += 4;
    u32 numSnd = LoadBE32(p); p += 4;
    // v2.191: the old numMus word (header offset 16) is repurposed as
    // numTxt — a 16-byte text entry table (nameOffset, dataOffset,
    // dataSize, encoding) sits between the sound table and the name
    // pool. All existing paks ship 0 here and the text table is
    // empty, so stringsOffset/dataOffset are unchanged.
    u32 numTxt = LoadBE32(p); p += 4;
    u32 numFnt = LoadBE32(p); p += 4;
    u32 stringsOffset = LoadBE32(p); p += 4;
    u32 dataOffset = LoadBE32(p); p += 4;
    (void)numFnt;
    // v2: the pak version decides the sound-table layout (v2 adds the
    // bit-depth word per sound). Without this the v2 table would be read
    // with a 4-byte-per-entry shift and every sound would be garbage.
    m_pakVersion = version;

    m_numTextures = (int)numTex;
    m_numSounds = (int)numSnd;
    m_numTexts = (int)numTxt;
    if (m_numTextures > 0) {
        m_textures = new (std::nothrow) PakLoadedTexture[m_numTextures];
        if (!m_textures) { Unload(); return false; }
        memset(m_textures, 0, sizeof(PakLoadedTexture)*m_numTextures);
    }
    if (m_numSounds > 0) {
        m_sounds = new (std::nothrow) PakLoadedSound[m_numSounds];
        if (!m_sounds) { Unload(); return false; }
        memset(m_sounds, 0, sizeof(PakLoadedSound)*m_numSounds);
    }
    if (m_numTexts > 0) {
        m_texts = new (std::nothrow) PakLoadedText[m_numTexts];
        if (!m_texts) { Unload(); return false; }
        memset(m_texts, 0, sizeof(PakLoadedText)*m_numTexts);
    }

    // Texture entries: 9 *4 =36 bytes each
    for (int i = 0; i < m_numTextures; ++i) {
        u32 nameOff = LoadBE32(p); p+=4;
        u32 dataOff = LoadBE32(p); p+=4;
        u32 dataSize = LoadBE32(p); p+=4;
        u32 fmt = LoadBE32(p); p+=4;
        u32 origW = LoadBE32(p); p+=4;
        u32 origH = LoadBE32(p); p+=4;
        u32 alignW = LoadBE32(p); p+=4;
        u32 alignH = LoadBE32(p); p+=4;
        u32 mip = LoadBE32(p); p+=4;

        const char* nameStr = (const char*)(m_pakData + nameOff);
        strncpy(m_textures[i].name, nameStr, 63);
        m_textures[i].name[63] = '\0';
        m_textures[i].origWidth = origW;
        m_textures[i].origHeight = origH;
        m_textures[i].alignedWidth = alignW;
        m_textures[i].alignedHeight = alignH;
        m_textures[i].format = fmt;
        m_textures[i].fileOff = dataOff;      // v2.29 (used by streaming mode)
        m_textures[i].dataSize = dataSize;
        m_textures[i].gpuReady = false;

        UploadTexture(i, m_pakData + dataOff);
        (void)mip;
    }

    BuildTextureHash();     // v2.102: name -> index table (built once)

    // Sound entries: 8*4=32 bytes each
    for (int i = 0; i < m_numSounds; ++i) {
        u32 nameOff = LoadBE32(p); p+=4;
        u32 dataOff = LoadBE32(p); p+=4;
        u32 dataSize = LoadBE32(p); p+=4;
        u32 fmt = LoadBE32(p); p+=4;
        u32 sr = LoadBE32(p); p+=4;
        u32 ch = LoadBE32(p); p+=4;
        u32 bits = 16;
        if (m_pakVersion >= 2) {
            bits = LoadBE32(p); p+=4;  // v2: bit depth
        }
        u32 loopS = LoadBE32(p); p+=4;
        u32 loopE = LoadBE32(p); p+=4;
        (void)loopS; (void)loopE;
        const char* nameStr = (const char*)(m_pakData + nameOff);
        strncpy(m_sounds[i].name, nameStr, 63);
        m_sounds[i].name[63] = '\0';
        m_sounds[i].data = (u8*)(m_pakData + dataOff);
        m_sounds[i].dataSize = dataSize;
        m_sounds[i].format = (dataSize > 0) ? 0 : 1;  // 0 = raw blob, decode at Play
        m_sounds[i].sampleRate = sr;
        m_sounds[i].channels = ch;
        m_sounds[i].bits = bits;  // v2: bit depth from pak
        m_sounds[i].fileOff = dataOff;   // v2.29
        m_sounds[i].resident = true;     // eager mode: blob is inside m_pakData
        m_sounds[i].pakFmt = fmt;
    }

    // Text entries (v2.191): 12 bytes each — nameOffset, dataOffset,
    // dataSize, encoding (0 = UTF-8, 1 = UTF-16LE). The blob is inside
    // m_pakData (eager), so a pointer suffices; streaming paks read it
    // lazily in EnsureTextLoaded. Base paks ship 0 entries.
    for (int i = 0; i < m_numTexts; ++i) {
        const u32 nameOff = LoadBE32(p); p += 4;
        const u32 dOff = LoadBE32(p); p += 4;
        const u32 dSize = LoadBE32(p); p += 4;
        const u32 enc = LoadBE32(p); p += 4;
        const char* nameStr = (const char*)(m_pakData + nameOff);
        strncpy(m_texts[i].name, nameStr, 63);
        m_texts[i].name[63] = '\0';
        m_texts[i].data = (u8*)(m_pakData + dOff);
        m_texts[i].dataSize = dSize;
        m_texts[i].fileOff = dOff;
        m_texts[i].encoding = enc;
        m_texts[i].overlay = 0;
    }

    // v2.190: decoder-first — sounds stay raw (RIFF/MP3/headerless PCM)
    // and AudioSystem decodes them on first playback. No normalization.
    printf("PakLoader: sounds left raw for decoder-first playback (%d entries)\n",
           m_numSounds);

    // v2.188: merge the mod overlay over the base tables. Overlay
    // sounds are copied raw like the base bank (see ApplyOverlayEager),
    // and overlay textures are uploaded there too. A bad mod is logged
    // and skipped.
    if (overlayPath[0]) {
        if (!ApplyOverlayEager(overlayPath))
            printf("PakLoader: mod overlay '%s' skipped (base pak still loaded)\n",
                   overlayPath);
        else
            printf("PakLoader: mod overlay '%s' applied: %d replaced, %d added\n",
                   overlayPath, m_overlayReplaced, m_overlayAdded);
    }

    (void)stringsOffset; (void)dataOffset;
    return true;
}

// =====================================================================
//  v2.29 STREAMING MODE ("sliding over the file") — built for SL
//  -------------------------------------------------------------------
//  The games run from HDD (RGH/JTAG) and the 360's CPU and GPU share
//  one 512 MB UMA pool. FNAF1/2/3/4 paks fit and stay on the eager
//  Load(); Sister Location's pak is ~1.5 GB — eager is impossible, so
//  its module will boot through LoadStreaming(): keep only the pak
//  header + tables + name pool resident (a few dozen KB) and read each
//  asset's blob at its table offset on first use:
//    * textures: staged read -> CreateTexture/LockRect upload (the same
//      UploadTexture as eager mode) -> staging freed. gpuReady marks the
//      entry; FindTexture ensures synchronously so a render can never
//      see a half-loaded texture;
//    * sounds: read into an owned buffer on the first FindSound and
//      handed to AudioSystem raw; the decoder (AudioDecoders) decodes
//      RIFF/WAVE, MP3 and headerless PCM on playback, judging byte
//      order from each payload itself (v2.190 — no load-time vote);
//    * PreloadAsync(): room/camera switches push a name list to a
//      background worker (XDK) that runs the same ensure steps ahead of
//      the render — HDD seeks happen while the current frame draws.
//  Per the XDK docs: ReadFileScatter/XFileCache/physical sort keys are
//  DVD-only (GDFX) and do NOT apply to HDD/STFS; a plain seek+read over
//  an open file is the correct and sufficient primitive here.
// =====================================================================

bool PakLoader::ReadAt(u32 off, u32 size, u8* dst)
{
    if (!m_file || !dst) return false;
    if (size == 0) return true;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    if (m_cs) EnterCriticalSection((CRITICAL_SECTION*)m_cs);   // recursive: safe under Ensure*
#endif
    const bool ok = (fseek((FILE*)m_file, (long)off, SEEK_SET) == 0) &&
                    (fread(dst, 1, size, (FILE*)m_file) == size);
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    if (m_cs) LeaveCriticalSection((CRITICAL_SECTION*)m_cs);
#endif
    return ok;
}

// =====================================================================
//  v2.188 MOD OVERLAY (docs/MODS.md) — a mod pak merged over the base
//  pak by asset name. Eager overlays are read whole into a private
//  buffer (their blobs are copied raw like the base pak's); streaming
//  overlays keep tables+name-pool resident and
//  read blobs lazily through their own FILE*. Overlay entries are
//  flagged `overlay` so the ensure paths route to the right file.
//  A duplicate name REPLACES the base entry in place (the base
//  texture is released first); new names are appended.
// =====================================================================

void PakLoader::SetOverlay(const char* overlayPath)
{
    if (!overlayPath) m_overlayPath[0] = 0;
    else Snprintf(m_overlayPath, sizeof(m_overlayPath), "%s", overlayPath);
    // The path is remembered across Unload() so a reload re-applies
    // the same mod; the next Load()/LoadStreaming() does the work.
}

static int OverlayFindTexture(const PakLoadedTexture* tex, int n, const char* name) {
    for (int i = 0; i < n; ++i)
        if (strcmp(tex[i].name, name) == 0) return i;
    return -1;
}
static int OverlayFindSound(const PakLoadedSound* snd, int n, const char* name) {
    for (int i = 0; i < n; ++i)
        if (strcmp(snd[i].name, name) == 0) return i;
    return -1;
}
static int OverlayFindText(const PakLoadedText* t, int n, const char* name) {
    for (int i = 0; i < n; ++i)
        if (strcmp(t[i].name, name) == 0) return i;
    return -1;
}

bool PakLoader::ReadOverlayAt(u32 off, u32 size, u8* dst)
{
    if (!m_overlayFile || !dst) return false;
    if (size == 0) return true;
    // NOTE: no lock here — callers already hold m_loadCs (Ensure*).
    const bool ok = (fseek((FILE*)m_overlayFile, (long)off, SEEK_SET) == 0) &&
                    (fread(dst, 1, size, (FILE*)m_overlayFile) == size);
    return ok;
}

// Eager overlay: read the whole mod pak into a private buffer, parse
// its tables like Load() does, replace/append, upload textures and
// normalize sounds. The buffer is freed after the merge — blobs that
// survive (sound data) are pointed into OwnedBuf copies, so the
// overlay buffer itself is never retained. (Textures are already in
// the D3D pool by then.)
bool PakLoader::ApplyOverlayEager(const char* overlayPath)
{
    FILE* f = fopen(overlayPath, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 32) { fclose(f); return false; }
    u8* buf = new (std::nothrow) u8[sz];
    if (!buf) { fclose(f); return false; }
    if ((long)fread(buf, 1, sz, f) != sz) { fclose(f); delete[] buf; return false; }
    fclose(f);

    const u8* p = buf;
    if (LoadBE32(p) != 0x464E4146) { delete[] buf; return false; }
    p += 4;
    m_overlayVersion = LoadBE32(p); p += 4;
    const u32 numTex = LoadBE32(p); p += 4;
    const u32 numSnd = LoadBE32(p); p += 4;
    // v2.191: the old numMus word is numTxt (text table follows the
    // sound table). numFnt, stringsOffset, dataOffset — 12 bytes:
    // the texture table starts at offset 32.
    const u32 numTxt = LoadBE32(p); p += 4;
    p += 12;
    if (numTex > 100000 || numSnd > 100000 || numTxt > 100000) { delete[] buf; return false; }

    // ---- textures: replace in place or append ----
    // Size the table first (a name that duplicates an earlier OVERLAY
    // entry counts once — the overlay's own later entry wins), then
    // switch to the new array and upload into it directly. The old
    // array is kept until the switch so `baseIdx` searches see the
    // untouched base names; newTex is zeroed so appended slots that
    // are skipped are never read.
    int appended = 0;
    for (u32 i = 0; i < numTex; ++i) {
        const u8* q = p + i * 36;
        const char* nm = (const char*)(buf + LoadBE32(q));
        if (OverlayFindTexture(m_textures, m_numTextures, nm) < 0) {
            bool dupInOverlay = false;
            for (u32 j = 0; j < i; ++j)
                if (strcmp((const char*)(buf + LoadBE32(p + j * 36)), nm) == 0) { dupInOverlay = true; break; }
            if (!dupInOverlay) ++appended;
        }
    }
    const int newTexCount = m_numTextures + appended;
    PakLoadedTexture* newTex = 0;
    if (appended > 0) {
        newTex = new (std::nothrow) PakLoadedTexture[newTexCount];
        if (!newTex) { delete[] buf; return false; }
        memset(newTex, 0, sizeof(PakLoadedTexture) * newTexCount);
        memcpy(newTex, m_textures, sizeof(PakLoadedTexture) * m_numTextures);
        // The switch: UploadTexture and every later lookup use the
        // new array; the old one is freed only after the whole
        // texture loop (baseIdx searches need its names).
        PakLoadedTexture* oldTex = m_textures;
        m_textures = newTex; m_numTextures = newTexCount;
        int outIdx = newTexCount - appended;   // first free append slot
        int replaced = 0;
        for (u32 i = 0; i < numTex; ++i) {
            const u8* q = p + i * 36;
            PakLoadedTexture t;
            memset(&t, 0, sizeof(t));
            strncpy(t.name, (const char*)(buf + LoadBE32(q)), 63); t.name[63] = 0;
            t.fileOff = LoadBE32(q + 4);
            t.dataSize = LoadBE32(q + 8);
            t.format = LoadBE32(q + 12);
            t.origWidth = LoadBE32(q + 16);
            t.origHeight = LoadBE32(q + 20);
            t.alignedWidth = LoadBE32(q + 24);
            t.alignedHeight = LoadBE32(q + 28);
            t.overlay = 1;
            t.gpuReady = false;

            const int baseIdx = OverlayFindTexture(oldTex, newTexCount - appended, t.name);
            int dst;
            if (baseIdx >= 0) {
                dst = baseIdx; ++replaced;
                if (newTex[dst].texture) {
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
                    ((IDirect3DTexture9*)newTex[dst].texture)->Release();
#endif
                    newTex[dst].texture = 0;
                }
                newTex[dst] = t;
            } else {
                dst = outIdx++;
                newTex[dst] = t;
            }
            UploadTexture(dst, buf + t.fileOff);   // eager: blob in buf
        }
        delete[] oldTex;
        m_overlayBaseTex = newTexCount - appended;
        // `replaced` is reported via m_overlayReplaced at the end;
        // stash it in a file-local so the sound pass does not lose it.
        (void)replaced;
        m_overlayReplaced = replaced;
        newTex = 0;
    } else {
        // No new names: replace in place in the base array.
        int replaced = 0;
        for (u32 i = 0; i < numTex; ++i) {
            const u8* q = p + i * 36;
            PakLoadedTexture t;
            memset(&t, 0, sizeof(t));
            strncpy(t.name, (const char*)(buf + LoadBE32(q)), 63); t.name[63] = 0;
            t.fileOff = LoadBE32(q + 4);
            t.dataSize = LoadBE32(q + 8);
            t.format = LoadBE32(q + 12);
            t.origWidth = LoadBE32(q + 16);
            t.origHeight = LoadBE32(q + 20);
            t.alignedWidth = LoadBE32(q + 24);
            t.alignedHeight = LoadBE32(q + 28);
            t.overlay = 1;
            t.gpuReady = false;

            const int baseIdx = OverlayFindTexture(m_textures, m_numTextures, t.name);
            if (baseIdx < 0) continue;   // unreachable: appended==0 means all duplicate
            if (m_textures[baseIdx].texture) {
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
                ((IDirect3DTexture9*)m_textures[baseIdx].texture)->Release();
#endif
                m_textures[baseIdx].texture = 0;
            }
            m_textures[baseIdx] = t;
            UploadTexture(baseIdx, buf + t.fileOff);
            ++replaced;
        }
        m_overlayBaseTex = m_numTextures;
        m_overlayReplaced = replaced;
    }

    // ---- sounds: replace in place or append ----
    const u8* sp = p + numTex * 36;
    // v1 sound entry = 32 bytes, v2 = 36 (bits word after channels),
    // same layout as Load()/LoadStreaming() — docs/pak_format.md.
    const u32 entrySize = (m_overlayVersion >= 2) ? 36 : 32;
    PakLoadedSound* newSnd = 0;
    int newSndCount = m_numSounds;
    int sndAppended = 0;
    for (u32 i = 0; i < numSnd; ++i) {
        const u8* q = sp + i * entrySize;
        const char* nm = (const char*)(buf + LoadBE32(q));
        if (OverlayFindSound(m_sounds, m_numSounds, nm) < 0) ++sndAppended;
    }
    if (sndAppended > 0) {
        newSnd = new (std::nothrow) PakLoadedSound[m_numSounds + sndAppended];
        if (!newSnd) { delete[] buf; return false; }
        memcpy(newSnd, m_sounds, sizeof(PakLoadedSound) * m_numSounds);
        newSndCount = m_numSounds + sndAppended;
    }
    int sndOut = m_numSounds;
    int replaced = 0;   // sounds replaced (texture replaces counted above)
    for (u32 i = 0; i < numSnd; ++i) {
        const u8* q = sp + i * entrySize;
        PakLoadedSound s;
        memset(&s, 0, sizeof(s));
        strncpy(s.name, (const char*)(buf + LoadBE32(q)), 63); s.name[63] = 0;
        s.fileOff = LoadBE32(q + 4);
        s.dataSize = LoadBE32(q + 8);
        s.format = LoadBE32(q + 12);
        s.sampleRate = LoadBE32(q + 16);
        s.channels = LoadBE32(q + 20);
        u32 bits = 16;
        if (m_overlayVersion >= 2) { bits = LoadBE32(q + 24); }
        s.bits = bits;
        s.pakFmt = s.format;
        s.overlay = 1;
        s.resident = false;   // blob copied below, not pointed at `buf`

        // Search the BASE table only (appended entries live in the
        // same array when newSnd is set, but their names are unique
        // by construction — a duplicate overlay name reuses the
        // first slot, which `sndOut` already passed).
        const int baseIdx = OverlayFindSound(newSnd ? newSnd : m_sounds,
                                             m_numSounds, s.name);
        int dst;
        PakLoadedSound* tbl = newSnd ? newSnd : m_sounds;
        if (baseIdx >= 0) {
            dst = baseIdx; ++replaced;
            tbl[dst] = s;
        } else {
            dst = sndOut++; tbl[dst] = s;
        }
        // Copy the blob into an OwnedBuf. The copy is needed because the
        // overlay file buffer `buf` is freed on return — the base bank
        // can point into m_pakData, overlay entries cannot.
        u8* copy = new (std::nothrow) u8[s.dataSize ? s.dataSize : 1];
        if (!copy) { if (newSnd) delete[] newSnd; delete[] buf; return false; }
        if (s.dataSize) memcpy(copy, buf + s.fileOff, s.dataSize);
        OwnedBuf* b = new (std::nothrow) OwnedBuf;
        if (!b) { delete[] copy; if (newSnd) delete[] newSnd; delete[] buf; return false; }
        b->data = copy; b->next = m_owned; m_owned = b;
        tbl[dst].data = copy;
        tbl[dst].resident = true;
        // v2.190: decoder-first — the overlay blob stays raw (complete
        // RIFF/MP3 or headerless PCM); AudioSystem decodes it on Play,
        // same as a base-pak entry. No per-entry normalization.
        tbl[dst].format = (s.dataSize > 0) ? 0 : 1;
    }
    if (newSnd) { m_sounds = newSnd; m_numSounds = newSndCount; }
    m_overlayBaseSnd = m_numSounds - sndAppended;
    m_overlayReplaced += replaced;   // textures counted above
    m_overlayAdded = appended + sndAppended;

    // ---- texts: replace in place or append (v2.191) ----
    // Text table follows the sound table; entry = nameOffset, dataOffset,
    // dataSize, encoding. The overlay buffer is freed on return, so a
    // surviving blob is copied into an OwnedBuf, like overlay sounds.
    if (numTxt > 0) {
        const u8* tp = sp + numSnd * entrySize;
        int txtAppended = 0;
        int txtReplaced = 0;   // separate from the sound pass's `replaced`
        for (u32 i = 0; i < numTxt; ++i) {
            const char* nm = (const char*)(buf + LoadBE32(tp + i * 16));
            if (OverlayFindText(m_texts, m_numTexts, nm) < 0) {
                bool dupInOverlay = false;
                for (u32 j = 0; j < i; ++j)
                    if (strcmp((const char*)(buf + LoadBE32(tp + j * 16)), nm) == 0) { dupInOverlay = true; break; }
                if (!dupInOverlay) ++txtAppended;
            }
        }
        PakLoadedText* newTxt = 0;
        if (txtAppended > 0) {
            newTxt = new (std::nothrow) PakLoadedText[m_numTexts + txtAppended];
            if (!newTxt) { delete[] buf; return false; }
            memset(newTxt, 0, sizeof(PakLoadedText) * (m_numTexts + txtAppended));
            memcpy(newTxt, m_texts, sizeof(PakLoadedText) * m_numTexts);
            PakLoadedText* oldTxt = m_texts;
            m_texts = newTxt; m_numTexts += txtAppended;
            int txtOut = m_numTexts - txtAppended;
            const int txtBaseCount = txtOut;   // entries that existed before this pass
            for (u32 i = 0; i < numTxt; ++i) {
                const u8* q = tp + i * 16;
                PakLoadedText t; memset(&t, 0, sizeof(t));
                strncpy(t.name, (const char*)(buf + LoadBE32(q)), 63); t.name[63] = 0;
                t.fileOff = LoadBE32(q + 4);
                t.dataSize = LoadBE32(q + 8);
                t.encoding = LoadBE32(q + 12);
                t.overlay = 1;
                const int baseIdx = OverlayFindText(m_texts, m_numTexts, t.name);
                const int dst = (baseIdx >= 0) ? baseIdx : txtOut++;
                if (baseIdx >= 0 && baseIdx < txtBaseCount) ++txtReplaced;   // a base entry
                m_texts[dst] = t;
            u8* copy = new (std::nothrow) u8[t.dataSize ? t.dataSize : 1];
            if (!copy) { delete[] oldTxt; delete[] buf; return false; }
            if (t.dataSize) memcpy(copy, buf + t.fileOff, t.dataSize);
            OwnedBuf* b = new (std::nothrow) OwnedBuf;
            if (!b) { delete[] copy; delete[] oldTxt; delete[] buf; return false; }
            b->data = copy; b->next = m_owned; m_owned = b;
            m_texts[dst].data = copy;
            }
        delete[] oldTxt;
    } else {
        for (u32 i = 0; i < numTxt; ++i) {
            const u8* q = tp + i * 16;
            PakLoadedText t; memset(&t, 0, sizeof(t));
            strncpy(t.name, (const char*)(buf + LoadBE32(q)), 63); t.name[63] = 0;
            t.fileOff = LoadBE32(q + 4);
            t.dataSize = LoadBE32(q + 8);
            t.encoding = LoadBE32(q + 12);
            t.overlay = 1;
            const int dst = OverlayFindText(m_texts, m_numTexts, t.name);
            if (dst < 0) continue;
            u8* copy = new (std::nothrow) u8[t.dataSize ? t.dataSize : 1];
            if (!copy) { delete[] buf; return false; }
            if (t.dataSize) memcpy(copy, buf + t.fileOff, t.dataSize);
            OwnedBuf* b = new (std::nothrow) OwnedBuf;
            if (!b) { delete[] copy; delete[] buf; return false; }
            b->data = copy; b->next = m_owned; m_owned = b;
            m_texts[dst] = t;
            m_texts[dst].data = copy;
            ++txtReplaced;
        }
    }
        m_overlayAdded += txtAppended;
        m_overlayReplaced += txtReplaced;   // text replaces counted above
    }
    m_overlayStreaming = false;
    BuildTextureHash();   // v2.102: the overlay changed the name map
    delete[] buf;
    return true;
}

// Streaming overlay: keep the mod's tables + name pool resident
// (m_overlayData, read through its own FILE*), parse them with the
// same rules as LoadStreaming, and merge replace/append. Blobs stay
// lazy: entries are flagged `overlay` and their ensure paths read
// from the overlay FILE* via ReadOverlayAt(). The preload worker is
// not started yet (ApplyOverlayStreaming runs before it), so no
// ensure can race the table growth.
bool PakLoader::ApplyOverlayStreaming(const char* overlayPath)
{
    FILE* f = fopen(overlayPath, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 32) { fclose(f); return false; }

    u8 hdr[32];
    if (fread(hdr, 1, 32, f) != 32 || LoadBE32(hdr) != 0x464E4146) {
        fclose(f); return false;
    }
    const u32 numTex = LoadBE32(hdr + 8);
    const u32 numSnd = LoadBE32(hdr + 12);
    const u32 numTxt = LoadBE32(hdr + 16);   // v2.191: was numMus
    const u32 stringsOffset = LoadBE32(hdr + 24);
    const u32 dataOffset = LoadBE32(hdr + 28);
    m_overlayVersion = LoadBE32(hdr + 4);
    if (numTex > 100000 || numSnd > 100000 || numTxt > 100000 ||
        stringsOffset >= dataOffset || dataOffset > (u32)sz) {
        fclose(f); return false;
    }

    // Resident region: header + tex table + snd table + name pool.
    // The probe read above consumed the header, so rewind first —
    // otherwise this read starts at offset 32 and every name offset
    // (absolute, from file byte 0) points past the buffer.
    m_overlayData = new (std::nothrow) u8[dataOffset];
    if (!m_overlayData) { fclose(f); return false; }
    fseek(f, 0, SEEK_SET);
    if (fread(m_overlayData, 1, dataOffset, f) != dataOffset) {
        fclose(f); delete[] m_overlayData; m_overlayData = 0; return false;
    }
    m_overlayFile = f;                       // keep the FILE* for blobs
    m_overlayDataSize = dataOffset;
    m_overlayStreaming = true;

    // ---- textures: replace in place or append ----
    int appended = 0;
    const u8* p = m_overlayData + 32;
    for (u32 i = 0; i < numTex; ++i) {
        const u8* q = p + i * 36;
        const char* nm = (const char*)(m_overlayData + LoadBE32(q));
        if (OverlayFindTexture(m_textures, m_numTextures, nm) < 0) {
            bool dupInOverlay = false;
            for (u32 j = 0; j < i; ++j)
                if (strcmp((const char*)(m_overlayData + LoadBE32(p + j * 36)), nm) == 0) { dupInOverlay = true; break; }
            if (!dupInOverlay) ++appended;
        }
    }
    const int newTexCount = m_numTextures + appended;
    PakLoadedTexture* newTex = 0;
    PakLoadedTexture* oldTex = 0;
    if (appended > 0) {
        newTex = new (std::nothrow) PakLoadedTexture[newTexCount];
        if (!newTex) { fclose((FILE*)m_overlayFile); m_overlayFile = 0;
                       delete[] m_overlayData; m_overlayData = 0; return false; }
        memset(newTex, 0, sizeof(PakLoadedTexture) * newTexCount);
        memcpy(newTex, m_textures, sizeof(PakLoadedTexture) * m_numTextures);
        oldTex = m_textures;
        m_textures = newTex; m_numTextures = newTexCount;
    }
    int outIdx = newTexCount - appended;     // first free append slot
    int replaced = 0;
    for (u32 i = 0; i < numTex; ++i) {
        const u8* q = p + i * 36;
        PakLoadedTexture t;
        memset(&t, 0, sizeof(t));
        strncpy(t.name, (const char*)(m_overlayData + LoadBE32(q)), 63); t.name[63] = 0;
        t.fileOff = LoadBE32(q + 4);
        t.dataSize = LoadBE32(q + 8);
        t.format = LoadBE32(q + 12);
        t.origWidth = LoadBE32(q + 16);
        t.origHeight = LoadBE32(q + 20);
        t.alignedWidth = LoadBE32(q + 24);
        t.alignedHeight = LoadBE32(q + 28);
        t.overlay = 1;
        t.gpuReady = false;

        const int baseCount = newTexCount - appended;
        const int baseIdx = OverlayFindTexture(m_textures, baseCount, t.name);
        int dst;
        if (baseIdx >= 0) {
            dst = baseIdx; ++replaced;
            if (m_textures[dst].texture) {
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
                ((IDirect3DTexture9*)m_textures[dst].texture)->Release();
#endif
                m_textures[dst].texture = 0;
            }
            m_textures[dst] = t;
        } else {
            dst = outIdx++;
            m_textures[dst] = t;
        }
    }
    delete[] oldTex;   // the base array was copied into newTex above
    m_overlayBaseTex = newTexCount - appended;

    // ---- sounds: replace in place or append ----
    const u8* sp = p + numTex * 36;
    // v1 sound entry = 32 bytes, v2 = 36 (bits word after channels),
    // same layout as Load()/LoadStreaming() — docs/pak_format.md.
    const u32 entrySize = (m_overlayVersion >= 2) ? 36 : 32;
    int sndAppended = 0;
    for (u32 i = 0; i < numSnd; ++i) {
        const u8* q = sp + i * entrySize;
        const char* nm = (const char*)(m_overlayData + LoadBE32(q));
        if (OverlayFindSound(m_sounds, m_numSounds, nm) < 0) ++sndAppended;
    }
    const int newSndCount = m_numSounds + sndAppended;
    PakLoadedSound* oldSnd = 0;
    if (sndAppended > 0) {
        PakLoadedSound* newSnd = new (std::nothrow) PakLoadedSound[newSndCount];
        if (!newSnd) return false;
        memset(newSnd, 0, sizeof(PakLoadedSound) * newSndCount);
        memcpy(newSnd, m_sounds, sizeof(PakLoadedSound) * m_numSounds);
        oldSnd = m_sounds;
        m_sounds = newSnd; m_numSounds = newSndCount;
    }
    delete[] oldSnd;   // the base array was copied into the new one
    int sndOut = newSndCount - sndAppended;
    for (u32 i = 0; i < numSnd; ++i) {
        const u8* q = sp + i * entrySize;
        PakLoadedSound s;
        memset(&s, 0, sizeof(s));
        strncpy(s.name, (const char*)(m_overlayData + LoadBE32(q)), 63); s.name[63] = 0;
        s.fileOff = LoadBE32(q + 4);
        s.dataSize = LoadBE32(q + 8);
        s.format = LoadBE32(q + 12);
        s.sampleRate = LoadBE32(q + 16);
        s.channels = LoadBE32(q + 20);
        u32 bits = 16;
        if (m_overlayVersion >= 2) { bits = LoadBE32(q + 24); }
        s.bits = bits;
        s.pakFmt = s.format;
        s.overlay = 1;
        s.data = 0;                    // lazy: ReadOverlayAt on first use
        s.resident = false;
        s.format = 1;                  // until loaded (0 = raw blob)

        const int baseCount = newSndCount - sndAppended;
        const int baseIdx = OverlayFindSound(m_sounds, baseCount, s.name);
        if (baseIdx >= 0) {
            m_sounds[baseIdx] = s; ++replaced;
        } else {
            m_sounds[sndOut++] = s;
        }
    }
    m_overlayBaseSnd = newSndCount - sndAppended;
    m_overlayReplaced = replaced;
    m_overlayAdded = appended + sndAppended;

    // ---- texts: replace in place or append (v2.191) ----
    // Text table follows the sound table (16-byte entries). The
    // resident region (m_overlayData) covers header+tables+name pool,
    // so a name offset is valid there; blobs stay lazy and are read
    // through ReadOverlayAt on first FindText.
    if (numTxt > 0) {
        const u8* tp = sp + numSnd * entrySize;
        int txtAppended = 0;
        int txtReplaced = 0;   // separate from the texture/sound `replaced`
        for (u32 i = 0; i < numTxt; ++i) {
            const char* nm = (const char*)(m_overlayData + LoadBE32(tp + i * 16));
            if (OverlayFindText(m_texts, m_numTexts, nm) < 0) {
                bool dupInOverlay = false;
                for (u32 j = 0; j < i; ++j)
                    if (strcmp((const char*)(m_overlayData + LoadBE32(tp + j * 16)), nm) == 0) { dupInOverlay = true; break; }
                if (!dupInOverlay) ++txtAppended;
            }
        }
        const int baseCount = m_numTexts;   // m_numTexts is still the base count here
        PakLoadedText* oldTxt = 0;
        if (txtAppended > 0) {
            PakLoadedText* newTxt = new (std::nothrow) PakLoadedText[baseCount + txtAppended];
            if (!newTxt) return false;
            memset(newTxt, 0, sizeof(PakLoadedText) * (baseCount + txtAppended));
            memcpy(newTxt, m_texts, sizeof(PakLoadedText) * baseCount);
            oldTxt = m_texts;
            m_texts = newTxt;   // m_numTexts updated only after the loop
        }
        int appendIdx = baseCount;
        for (u32 i = 0; i < numTxt; ++i) {
            const u8* q = tp + i * 16;
            PakLoadedText t; memset(&t, 0, sizeof(t));
            strncpy(t.name, (const char*)(m_overlayData + LoadBE32(q)), 63); t.name[63] = 0;
            t.fileOff = LoadBE32(q + 4);
            t.dataSize = LoadBE32(q + 8);
            t.encoding = LoadBE32(q + 12);
            t.overlay = 1;
            t.data = 0;   // lazy: ReadOverlayAt on first FindText
            const int dst = OverlayFindText(m_texts, baseCount, t.name);
            if (dst >= 0) {
                m_texts[dst] = t; ++txtReplaced;
            } else if (txtAppended > 0) {
                m_texts[appendIdx++] = t;
            }
        }
        if (txtAppended > 0) {
            delete[] oldTxt;
            m_numTexts += txtAppended;
        }
        m_overlayReplaced += txtReplaced;   // text replaces counted above
        m_overlayAdded += txtAppended;
    }
    BuildTextureHash();   // v2.102: the overlay changed the name map
    return true;
}

// v2.190: decoder-first — mark a freshly read streaming blob as a raw
// blob for AudioSystem (0 = decode at Play, 1 = nothing to play).
static void MarkRawOrEmpty(PakLoadedSound& s)
{
    s.format = (!s.data || s.dataSize == 0) ? 1 : 0;
}

void PakLoader::EnsureTextureLoaded(int idx)
{
    if (idx < 0 || idx >= m_numTextures) return;
    PakLoadedTexture& t = m_textures[idx];
    if (t.gpuReady) return;
    if (!t.dataSize || t.dataSize > 64u * 1024u * 1024u) { t.gpuReady = true; return; }
    // v2.81: one blob at a time across BOTH threads — the render thread
    // (FindTexture) and the worker used to be able to load the SAME texture
    // concurrently (double read + an unsynchronized D3D create). The winner
    // loads, the loser re-checks and returns on the retry. (Off-Xbox
    // m_loadCs stays null, so this whole block is a no-op there.)
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    if (m_loadCs) EnterCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
    if (t.gpuReady) {
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    u8* staging = new (std::nothrow) u8[t.dataSize];
    if (!staging) {
        t.gpuReady = true;                    // OOM: texture stays 0, draw skips
        printf("PakLoader: tex[%d] '%s' OOM (%u bytes)\n", idx, t.name, t.dataSize);
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    // v2.188: overlay textures read from the mod FILE*, not the base.
    if (t.overlay ? !ReadOverlayAt(t.fileOff, t.dataSize, staging)
                  : !ReadAt(t.fileOff, t.dataSize, staging)) {
        delete[] staging;
        t.gpuReady = true;                    // failed: mark done, texture stays 0
        printf("PakLoader: tex[%d] '%s' READ FAILED (off=%u size=%u)\n",
               idx, t.name, t.fileOff, t.dataSize);
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    // v2.92: boot timeline — log the first lazy uploads (the streaming hang
    // suspect). Cap the spam: after 12 textures the loader goes quiet.
    {
        static int s_texLogged = 0;
        if (s_texLogged < 12) {
            printf("PakLoader: tex[%d] '%s' %u bytes uploaded\n",
                   idx, t.name, t.dataSize);
            ++s_texLogged;
        }
    }
    UploadTexture(idx, staging);
    delete[] staging;                         // UMA: it is inside the D3D texture now
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
}

void PakLoader::EnsureSoundLoaded(int idx)
{
    if (idx < 0 || idx >= m_numSounds) return;
    PakLoadedSound& s = m_sounds[idx];
    if (s.resident) return;
    if (!s.dataSize) { s.resident = true; s.format = 1; return; }
    // v2.81: the same one-blob-at-a-time serialization as the textures.
    // (Off-Xbox m_loadCs stays null, so this whole block is a no-op there.)
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    if (m_loadCs) EnterCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
    if (s.resident) {
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    u8* buf = new (std::nothrow) u8[s.dataSize];
    if (!buf) {
        s.resident = true; s.format = 1;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    // v2.188: overlay sounds read from the mod FILE*, not the base.
    if (s.overlay ? !ReadOverlayAt(s.fileOff, s.dataSize, buf)
                  : !ReadAt(s.fileOff, s.dataSize, buf)) {
        delete[] buf;
        s.resident = true; s.format = 1;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    OwnedBuf* b = new (std::nothrow) OwnedBuf;
    if (!b) {
        delete[] buf;
        s.resident = true;
        s.format = 1;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    b->data = buf; b->next = m_owned; m_owned = b;
    s.data = buf;
    MarkRawOrEmpty(s);
    s.resident = true;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
}

bool PakLoader::LoadStreaming(const char* pakPath, void* device)
{
    if (!pakPath || !device) return false;
    Unload();
    m_device = device;
    m_streaming = true;

    // v2.188: remember the overlay for this load (see Load()).
    char overlayPath[128];
    Snprintf(overlayPath, sizeof(overlayPath), "%s", m_overlayPath);

    FILE* f = fopen(pakPath, "rb");
    if (!f) { m_streaming = false; return false; }
    m_file = f;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { Unload(); return false; }
    m_pakSize = (u32)sz;

    // ---- header ----
    u8 hdr[32];
    if (!ReadAt(0, 32, hdr) || LoadBE32(hdr) != 0x464E4146) { Unload(); return false; }
    const u32 numTex = LoadBE32(hdr + 8);
    const u32 numSnd = LoadBE32(hdr + 12);
    const u32 numTxt = LoadBE32(hdr + 16);   // v2.191: was numMus
    const u32 stringsOffset = LoadBE32(hdr + 24);
    const u32 dataOffset    = LoadBE32(hdr + 28);
    // v2: the pak version decides the sound-table layout (v2 adds the
    // bit-depth word per sound) — same rule as the eager loader.
    m_pakVersion = LoadBE32(hdr + 4);
    if (numTex > 100000 || numSnd > 100000 || numTxt > 100000 ||
        stringsOffset >= dataOffset || dataOffset > m_pakSize) { Unload(); return false; }

    // ---- resident region: header + tex table + snd table + name pool ----
    m_pakData = new (std::nothrow) u8[dataOffset];
    if (!m_pakData) { Unload(); return false; }
    if (!ReadAt(0, dataOffset, m_pakData)) { Unload(); return false; }

    m_numTextures = (int)numTex;
    m_numSounds = (int)numSnd;
    m_numTexts = (int)numTxt;
    if (m_numTextures > 0) {
        m_textures = new (std::nothrow) PakLoadedTexture[m_numTextures];
        if (!m_textures) { Unload(); return false; }
        memset(m_textures, 0, sizeof(PakLoadedTexture) * m_numTextures);
    }
    if (m_numSounds   > 0) {
        m_sounds   = new (std::nothrow) PakLoadedSound[m_numSounds];
        if (!m_sounds) { Unload(); return false; }
        memset(m_sounds,   0, sizeof(PakLoadedSound)   * m_numSounds);
    }
    if (m_numTexts > 0) {
        m_texts = new (std::nothrow) PakLoadedText[m_numTexts];
        if (!m_texts) { Unload(); return false; }
        memset(m_texts, 0, sizeof(PakLoadedText) * m_numTexts);
    }

    const u8* p = m_pakData + 32;
    for (int i = 0; i < m_numTextures; ++i) {
        const u32 nameOff  = LoadBE32(p); p += 4;
        const u32 dataOff  = LoadBE32(p); p += 4;
        const u32 dataSize = LoadBE32(p); p += 4;
        const u32 fmt      = LoadBE32(p); p += 4;
        const u32 origW    = LoadBE32(p); p += 4;
        const u32 origH    = LoadBE32(p); p += 4;
        const u32 alignW   = LoadBE32(p); p += 4;
        const u32 alignH   = LoadBE32(p); p += 4;
        p += 4; // mip unused
        const char* nameStr = (const char*)(m_pakData + nameOff);
        strncpy(m_textures[i].name, nameStr, 63);
        m_textures[i].name[63] = '\0';
        m_textures[i].origWidth = origW;
        m_textures[i].origHeight = origH;
        m_textures[i].alignedWidth = alignW;
        m_textures[i].alignedHeight = alignH;
        m_textures[i].format = fmt;
        m_textures[i].fileOff = dataOff;
        m_textures[i].dataSize = dataSize;
        m_textures[i].gpuReady = false;      // lazy: uploaded on first use
    }
    BuildTextureHash();     // v2.102: name -> index table (built once)
    for (int i = 0; i < m_numSounds; ++i) {
        const u32 nameOff = LoadBE32(p); p += 4;
        const u32 dataOff = LoadBE32(p); p += 4;
        const u32 dataSize = LoadBE32(p); p += 4;
        const u32 fmt  = LoadBE32(p); p += 4;
        const u32 sr   = LoadBE32(p); p += 4;
        const u32 ch   = LoadBE32(p); p += 4;
        u32 bits = 16;
        if (m_pakVersion >= 2) {
            bits = LoadBE32(p); p += 4;  // v2: bit depth
        }
        p += 4 * 2; // loop points unused
        const char* nameStr = (const char*)(m_pakData + nameOff);
        strncpy(m_sounds[i].name, nameStr, 63);
        m_sounds[i].name[63] = '\0';
        m_sounds[i].data = 0;                // lazy: read on first FindSound/Play
        m_sounds[i].dataSize = dataSize;
        m_sounds[i].format = 1;              // until loaded (0 = raw blob)
        m_sounds[i].sampleRate = sr;
        m_sounds[i].channels = ch;
        m_sounds[i].bits = bits;  // v2: bit depth from pak
        m_sounds[i].fileOff = dataOff;
        m_sounds[i].resident = false;
        m_sounds[i].pakFmt = fmt;
    }

    // Text entries (v2.191): 12 bytes each — nameOffset, dataOffset,
    // dataSize, encoding. The resident region ends at dataOffset, so
    // names resolve in m_pakData but the blob itself is read lazily
    // on first FindText (EnsureTextLoaded).
    for (int i = 0; i < m_numTexts; ++i) {
        const u32 nameOff = LoadBE32(p); p += 4;
        const u32 dOff = LoadBE32(p); p += 4;
        const u32 dSize = LoadBE32(p); p += 4;
        const u32 enc = LoadBE32(p); p += 4;
        const char* nameStr = (const char*)(m_pakData + nameOff);
        strncpy(m_texts[i].name, nameStr, 63);
        m_texts[i].name[63] = '\0';
        m_texts[i].data = 0;              // lazy: ReadAt on first FindText
        m_texts[i].dataSize = dSize;
        m_texts[i].fileOff = dOff;
        m_texts[i].encoding = enc;
        m_texts[i].overlay = 0;
    }

    // v2.190: decoder-first — no load-time byte-order vote: decoders
    // produce platform-native PCM16. Sounds stay lazy (raw blobs on
    // first Play).
    // v2.188: merge the mod overlay over the base tables BEFORE the
    // preload worker starts, so no ensure can race the table growth.
    // Overlay entries stay lazy (their own FILE*); a bad mod is
    // logged and skipped — the base pak still loads.
    if (overlayPath[0]) {
        if (!ApplyOverlayStreaming(overlayPath))
            printf("PakLoader: mod overlay '%s' skipped (base pak still loaded)\n",
                   overlayPath);
        else
            printf("PakLoader: mod overlay '%s' applied: %d replaced, %d added\n",
                   overlayPath, m_overlayReplaced, m_overlayAdded);
    }

    printf("PakLoader: STREAMING '%s' (%.1f MB on disk, %d KB resident; %d tex lazy, %d snd lazy, decoder-first)\n",
           pakPath, (double)m_pakSize / (1024.0 * 1024.0),
           (int)(dataOffset / 1024), m_numTextures, m_numSounds);

    // ---- background preload worker (XDK only) ----
    // Off-Xbox there is no worker, no critical sections and no event:
    // the ensure paths above stay single-threaded (m_loadCs/m_cs null)
    // and every blob loads synchronously on first use, exactly as the
    // eager loader does.
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    m_cs = new (std::nothrow) CRITICAL_SECTION;
    InitializeCriticalSection((CRITICAL_SECTION*)m_cs);
    // v2.81: the ensure serialization CS — the render thread (FindTexture/
    // FindSound) and the worker must never load the SAME blob concurrently.
    m_loadCs = new (std::nothrow) CRITICAL_SECTION;
    InitializeCriticalSection((CRITICAL_SECTION*)m_loadCs);
    m_wakeEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
    m_qHead = m_qTail = 0;
    m_sQHead = m_sQTail = 0;
    m_quit = false;
    m_thread = CreateThread(NULL, 0,
                            (LPTHREAD_START_ROUTINE)&PakLoader::PreloadThreadStatic,
                            this, 0, NULL);
#endif
    return true;
}

// XDK worker: waits on the wake event (or 50 ms), drains the texture ring
// then the sound ring (v2.81) and runs the same ensure path the render
// thread would (serialized by m_loadCs).
unsigned long PakLoader::PreloadThreadStatic(void* param)
{
    ((PakLoader*)param)->PreloadThreadRun();
    return 0;
}

void PakLoader::PreloadThreadRun()
{
    while (!m_quit) {
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        WaitForSingleObject((HANDLE)m_wakeEvent, 50);
#endif
        for (;;) {
            int idx = -1;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
            if (m_cs) EnterCriticalSection((CRITICAL_SECTION*)m_cs);
#endif
            if (m_qHead != m_qTail) {
                idx = (int)m_queue[m_qHead % kPreloadQueueCap];
                m_qHead++;
            }
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
            if (m_cs) LeaveCriticalSection((CRITICAL_SECTION*)m_cs);
#endif
            if (idx < 0) break;
            EnsureTextureLoaded(idx);
        }
        // v2.81: the sound ring — same drain, one blob per pass
        for (;;) {
            int idx = -1;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
            if (m_cs) EnterCriticalSection((CRITICAL_SECTION*)m_cs);
#endif
            if (m_sQHead != m_sQTail) {
                idx = (int)m_sndQueue[m_sQHead % kPreloadQueueCap];
                m_sQHead++;
            }
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
            if (m_cs) LeaveCriticalSection((CRITICAL_SECTION*)m_cs);
#endif
            if (idx < 0) break;
            EnsureSoundLoaded(idx);
        }
    }
}

void PakLoader::PreloadAsync(const char* const* texNames, int count)
{
    if (!m_streaming || !texNames || count <= 0) return;
    for (int n = 0; n < count; ++n) {
        if (!texNames[n]) continue;
        for (int i = 0; i < m_numTextures; ++i) {
            if (strcmp(m_textures[i].name, texNames[n]) == 0) {
                if (m_textures[i].gpuReady) break;         // already there
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
                if (m_cs) EnterCriticalSection((CRITICAL_SECTION*)m_cs);
                const int tail = m_qTail;
                if (tail - m_qHead < kPreloadQueueCap) {
                    m_queue[tail % kPreloadQueueCap] = i; m_qTail = tail + 1;
                }
                if (m_cs) LeaveCriticalSection((CRITICAL_SECTION*)m_cs);
                if (m_wakeEvent) SetEvent((HANDLE)m_wakeEvent);
#endif
                break;
            }
        }
    }
    for (int n = 0; n < count; ++n) {
        if (!texNames[n]) continue;
        for (int i = 0; i < m_numTextures; ++i) {
            if (strcmp(m_textures[i].name, texNames[n]) == 0) { EnsureTextureLoaded(i); break; }
        }
    }
}

// v2.78: bulk preload by table position — the room-sorted SL pak's asset
// mapping ships per-frame index lists (sisterlocation::frameImages), so the
// game module pushes a whole room without any name scans. Same enqueue
// rules as PreloadAsync (dedup happens through gpuReady at drain time).
void PakLoader::PreloadIndices(const int* texIdx, int count)
{
    if (!m_streaming || !texIdx || count <= 0) return;
    for (int n = 0; n < count; ++n) {
        const int i = texIdx[n];
        if (i < 0 || i >= m_numTextures) continue;
        if (m_textures[i].gpuReady) continue;          // already there
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_cs) EnterCriticalSection((CRITICAL_SECTION*)m_cs);
        const int tail = m_qTail;
        if (tail - m_qHead < kPreloadQueueCap) {
            m_queue[tail % kPreloadQueueCap] = i; m_qTail = tail + 1;
        }
        if (m_cs) LeaveCriticalSection((CRITICAL_SECTION*)m_cs);
        if (m_wakeEvent) SetEvent((HANDLE)m_wakeEvent);
#endif
    }
    for (int n = 0; n < count; ++n) {
        const int i = texIdx[n];
        if (i < 0 || i >= m_numTextures) continue;
        EnsureTextureLoaded(i);
    }
}

// v2.81: bulk preload of SOUND blobs by table position — the room-sorted SL
// pak's asset mapping ships per-frame sound index lists
// (sisterlocation::frameSounds), so a room transition pushes its sounds to
// the worker exactly like its textures. The first Play of a room then finds
// the blob resident instead of reading it mid-frame.
void PakLoader::PreloadSoundIndices(const int* sndIdx, int count)
{
    if (!m_streaming || !sndIdx || count <= 0) return;
    for (int n = 0; n < count; ++n) {
        const int i = sndIdx[n];
        if (i < 0 || i >= m_numSounds) continue;
        if (m_sounds[i].resident) continue;            // already there
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_cs) EnterCriticalSection((CRITICAL_SECTION*)m_cs);
        const int tail = m_sQTail;
        if (tail - m_sQHead < kPreloadQueueCap) {
            m_sndQueue[tail % kPreloadQueueCap] = i; m_sQTail = tail + 1;
        }
        if (m_cs) LeaveCriticalSection((CRITICAL_SECTION*)m_cs);
        if (m_wakeEvent) SetEvent((HANDLE)m_wakeEvent);
#endif
    }
    for (int n = 0; n < count; ++n) {
        const int i = sndIdx[n];
        if (i < 0 || i >= m_numSounds) continue;
        EnsureSoundLoaded(i);
    }
}

int PakLoader::GetTextureCount() const { return m_numTextures; }
PakLoadedTexture* PakLoader::GetTexture(int idx) { if(idx<0||idx>=m_numTextures) return 0; return &m_textures[idx]; }
PakLoadedTexture* PakLoader::FindTexture(const char* name) {
    if(!name) return 0;
    if (m_texHash && m_texHashMask >= 0) {
        // v2.102: O(1) name lookup (the linear scan cost thousands of
        // strcmp calls per visible sprite in FNaF World)
        const u32 h = HashTextureName(name);
        int slot = (int)(h & (u32)m_texHashMask);
        for (int probe = 0; probe <= m_texHashMask; ++probe) {
            const TexHashSlot& s = m_texHash[slot];
            if (s.index < 0) return 0;                  // empty slot: not found
            if (s.hash == h && strcmp(m_textures[s.index].name, name) == 0) {
                if (m_streaming && !m_textures[s.index].gpuReady)
                    EnsureTextureLoaded(s.index);        // v2.29
                return &m_textures[s.index];
            }
            slot = (slot + 1) & m_texHashMask;
        }
        return 0;
    }
    for(int i=0;i<m_numTextures;++i) {
        if(strcmp(m_textures[i].name, name)==0) {
            if (m_streaming && !m_textures[i].gpuReady) EnsureTextureLoaded(i);  // v2.29
            return &m_textures[i];
        }
    }
    return 0;
}

// v2.102: FNV-1a over the texture name
u32 PakLoader::HashTextureName(const char* name) {
    u32 h = 2166136261u;
    for (const char* p = name; p && *p; ++p) {
        h ^= (u32)(unsigned char)*p;
        h *= 16777619u;
    }
    return h ? h : 1u;
}

// v2.102: build the name -> index table (open addressing, power-of-two size)
void PakLoader::BuildTextureHash() {
    delete[] m_texHash;
    m_texHash = 0;
    m_texHashMask = -1;
    if (m_numTextures <= 0 || !m_textures) return;
    int cap = 16;
    while (cap < m_numTextures * 2) cap <<= 1;
    m_texHash = new (std::nothrow) TexHashSlot[cap];
    if (!m_texHash) return;                     // the linear scan stays as fallback
    m_texHashMask = cap - 1;
    for (int i = 0; i < cap; ++i) {
        m_texHash[i].hash = 0;
        m_texHash[i].index = -1;
    }
    for (int i = 0; i < m_numTextures; ++i) {
        const u32 h = HashTextureName(m_textures[i].name);
        int slot = (int)(h & (u32)m_texHashMask);
        while (m_texHash[slot].index >= 0) slot = (slot + 1) & m_texHashMask;
        m_texHash[slot].hash = h;
        m_texHash[slot].index = i;
    }
}
int PakLoader::GetSoundCount() const { return m_numSounds; }
PakLoadedSound* PakLoader::GetSound(int idx) { if(idx<0||idx>=m_numSounds) return 0; return &m_sounds[idx]; }
PakLoadedSound* PakLoader::FindSound(const char* name) {
    if(!name) return 0;
    for(int i=0;i<m_numSounds;++i) {
        if(strcmp(m_sounds[i].name, name)==0) {
            if (m_streaming && !m_sounds[i].resident) EnsureSoundLoaded(i);      // v2.29
            return &m_sounds[i];
        }
    }
    return 0;
}

// v2.191: text blobs are tiny (a few KB at most). In streaming mode
// the entry's data stays 0 until first use, then is read into an
// owned buffer via ReadAt/ReadOverlayAt, like streaming sounds. In
// eager mode data already points into m_pakData (or an overlay
// OwnedBuf), so EnsureTextLoaded is a no-op.
void PakLoader::EnsureTextLoaded(int idx)
{
    if (idx < 0 || idx >= m_numTexts) return;
    PakLoadedText& t = m_texts[idx];
    if (t.data) return;
    if (!t.dataSize) return;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    if (m_loadCs) EnterCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
    if (t.data) {
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    u8* buf = new (std::nothrow) u8[t.dataSize];
    if (!buf) {
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    if (t.overlay ? !ReadOverlayAt(t.fileOff, t.dataSize, buf)
                  : !ReadAt(t.fileOff, t.dataSize, buf)) {
        delete[] buf;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    OwnedBuf* b = new (std::nothrow) OwnedBuf;
    if (!b) {
        delete[] buf;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
        if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
        return;
    }
    b->data = buf; b->next = m_owned; m_owned = b;
    t.data = buf;
#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    if (m_loadCs) LeaveCriticalSection((CRITICAL_SECTION*)m_loadCs);
#endif
}

int PakLoader::GetTextCount() const { return m_numTexts; }
PakLoadedText* PakLoader::GetText(int idx) {
    if (idx < 0 || idx >= m_numTexts) return 0;
    return &m_texts[idx];
}
PakLoadedText* PakLoader::FindText(const char* name) {
    if (!name) return 0;
    for (int i = 0; i < m_numTexts; ++i) {
        if (strcmp(m_texts[i].name, name) == 0) {
            EnsureTextLoaded(i);
            return &m_texts[i];
        }
    }
    return 0;
}

} // namespace fnaf
