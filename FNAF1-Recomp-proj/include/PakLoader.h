/**
 * PakLoader.h: Xbox 360 .pak loader (Big-Endian)
 * VS2010 compatible
 */

#ifndef FNAF_PAK_LOADER_H
#define FNAF_PAK_LOADER_H

#include "Types.h"

#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
#include <xtl.h>
#include <d3d9.h>
typedef D3DDevice D3DDeviceX;
typedef D3DTexture D3DTextureX;
#else
struct IDirect3DDevice9; typedef IDirect3DDevice9 D3DDeviceX;
struct IDirect3DTexture9; typedef IDirect3DTexture9 D3DTextureX;
#endif

namespace fnaf {

struct PakLoadedTexture {
    char name[64];
    void* texture;
    u32 origWidth;
    u32 origHeight;
    u32 alignedWidth;
    u32 alignedHeight;
    u32 format;
    // v2.29 streaming mode: where the blob lives in the pak file and whether
    // the D3D texture has been created yet (lazy GPU upload).
    u32 fileOff;
    u32 dataSize;
    bool gpuReady;
    u32  overlay;   // v2.188: 1 = the blob lives in the mod overlay pak
};               // (fileOff is relative to the overlay FILE, not the base)

struct PakLoadedSound {
    char name[64];
    u8*  data;       // v2.6: start of PLAYABLE PCM (data-chunk payload when the
                     //       blob is a complete RIFF/WAVE file, blob otherwise)
    u32  dataSize;
    u32  format;     // 0 = PCM16 ready to play, 1 = unsupported codec (skipped)
    u32  sampleRate;
    u32  channels;
    u32  bits;       // v2.6: source bit depth (8/16); 8-bit payloads are
                     //       expanded to 16-bit at load, so Play() always
                     //       receives 16-bit little-endian data
    // v2.29 streaming mode: blob location in the pak file; resident=false
    // until the first FindSound/Play reads it into an owned buffer.
    u32  fileOff;
    bool resident;
    u32  pakFmt;     // raw pak table format (0 WAV/PCM, 2 runtime-decoded MP3/WAV)
    u32  overlay;    // v2.188: 1 = the blob lives in the mod overlay pak
};                   // (fileOff is relative to the overlay FILE, not the base)

class PakLoader {
public:
    PakLoader();
    ~PakLoader();

    bool Load(const char* pakPath, void* device);

    // v2.29: STREAMING load — built for Sister Location (its pak is
    // ~1.5 GB, impossible to slurp into the 512 MB UMA pool). Instead of
    // reading the whole file we keep it open and read each asset's blob
    // at its table offset on first use ("sliding" over the file).
    // Header + tables + name pool stay resident (a few dozen KB); the
    // tex/snd DATA is never read up front:
    //   * textures — created/uploaded on the first FindTexture, source
    //     blob freed right after (UMA: once it is in the D3D texture it
    //     lives in the same 512 MB pool the GPU reads);
    //   * sounds — read + normalized (RIFF peel / byte order / 8-bit
    //     expand) on the first FindSound; fmt=2 keeps the complete blob so
    //     AudioSystem can decode it with dr_mp3/dr_wav on playback;
    //   * PreloadAsync() pushes a set of texture names to a background
    //     thread (XDK) so a room-to-room transition pulls the next
    //     room's assets while the frame renders. PC builds fall back to
    //     synchronous loads.
    // FNAF1/2/3/4 stay on the eager Load() — their paks fit comfortably.
    // The SL module (stage 7 in docs/ARCHITECTURE.md) activates this.
    bool LoadStreaming(const char* pakPath, void* device);

    // v2.29: queue names for background ensure-loaded (streaming mode only;
    // no-op in eager mode). Names not found are silently skipped.
    void PreloadAsync(const char* const* texNames, int count);
    // v2.78: bulk preload by table position — the room-sorted SL pak ships
    // per-frame index lists in its asset mapping header
    // (sisterlocation::frameImages), so a room preload needs no name lookups
    // at all. No-op in eager mode / out of range.
    void PreloadIndices(const int* texIdx, int count);
    // v2.81: the same for SOUNDS (sisterlocation::frameSounds) — the worker
    // reads a room's sound blobs in the background so the first Play of a
    // room never stalls the render thread. No-op in eager mode.
    void PreloadSoundIndices(const int* sndIdx, int count);
    bool IsStreaming() const { return m_streaming; }

    void Unload();

    int GetTextureCount() const;
    PakLoadedTexture* GetTexture(int idx);
    PakLoadedTexture* FindTexture(const char* name);

    int GetSoundCount() const;
    PakLoadedSound* GetSound(int idx);
    PakLoadedSound* FindSound(const char* name);

    // ---- v2.188: MOD LOADER — the overlay chain (docs/MODS.md) ----
    // Set BEFORE Load()/LoadStreaming(). When set, the mod pak is
    // parsed after the base pak and merged over it: textures/sounds
    // are appended to the base tables (duplicates of a base asset
    // name REPLACE it in place, so GetTexture(i)/GetSound(i) and the
    // name lookup all see the mod version), and any new names are
    // added. The overlay is read with the same loader math (eager =
    // read whole; streaming = tables resident, blobs lazy from the
    // mod FILE via its own FILE*), so a mod works on every game.
    // SetOverlay(0) clears it. The mod pak is opened at load time;
    // a bad mod is logged and skipped, the base pak still loads.
    void SetOverlay(const char* overlayPath);
    bool HasOverlay() const { return m_overlayPath[0] != 0; }
    // Number of base entries the overlay replaced (diagnostics).
    int GetOverlayReplacedCount() const { return m_overlayReplaced; }
    int GetOverlayAddedCount() const { return m_overlayAdded; }

    // v2.6: sound-normalization statistics (for the debug overlay / log):
    // how many blobs carried a RIFF header, how many 16-bit payloads were
    // byte-swapped (pak written with big-endian PCM), how many 8-bit
    // payloads were expanded.
    int GetSndRiffCount() const   { return m_sndRiff; }
    int GetSndSwappedCount() const { return m_sndSwapped; }
    int GetSnd8bitCount() const   { return m_snd8bit; }

private:
    void* m_device;
    PakLoadedTexture* m_textures;
    int m_numTextures;
    // v2.102: name -> texture index hash. FindTexture used to be a linear
    // strcmp scan over the whole pak table (7660 textures in FNaF World),
    // and the World renderer asks for a texture per visible scenery sprite
    // every frame — that scan alone was the frame-time hog. The hash is
    // built once after the texture table is parsed.
    struct TexHashSlot { u32 hash; int index; };
    TexHashSlot* m_texHash;
    int m_texHashMask;      // capacity - 1 (the capacity is a power of two)
    void BuildTextureHash();
    static u32 HashTextureName(const char* name);
    PakLoadedSound* m_sounds;
    int m_numSounds;
    u8* m_pakData; // keep file in memory for audio
    u32 m_pakSize;
    u32 m_pakVersion;  // v2: pak format version (1 or 2)

    // ---- v2.188: mod overlay state ----
    char m_overlayPath[128];
    // streaming overlay: its FILE* and in-RAM resident region (the
    // tables + name pool, same layout rule as m_pakData). Blobs are
    // read lazily through ReadOverlayAt(), not ReadAt() — the two
    // files must never share one FILE* position.
    void* m_overlayFile;
    u8*   m_overlayData;      // tables + name pool (streaming only)
    u32   m_overlayDataSize;  // resident bytes of m_overlayData
    int   m_overlayBaseTex;   // first texture index owned by the overlay
    int   m_overlayBaseSnd;   // first sound index owned by the overlay
    int   m_overlayReplaced;  // base entries replaced by the overlay
    int   m_overlayAdded;     // new entries the overlay added
    bool  m_overlayStreaming; // overlay parsed with LoadStreaming rules
    u32   m_overlayVersion;   // overlay pak version (v1/v2 sound layout)
    bool  ApplyOverlayEager(const char* overlayPath);
    bool  ApplyOverlayStreaming(const char* overlayPath);
    bool  ReadOverlayAt(u32 off, u32 size, u8* dst);

    // v2.6: owned 16-bit expansion buffers for 8-bit sounds (freed in Unload)
    struct OwnedBuf { u8* data; struct OwnedBuf* next; };
    OwnedBuf* m_owned;

    // v2.6: normalization stats
    int m_sndRiff;
    int m_sndSwapped;
    int m_snd8bit;

    u32 LoadBE32(const u8* p);
    void NormalizeSounds();
    void FreeOwned();

    // ---- v2.29 streaming mode internals ----
    void* m_file;            // FILE* of the open pak (streaming mode)
    bool  m_streaming;
    bool  m_swapAll;         // pak-wide PCM byte-order verdict (mini-vote at load)
    // background preload (XDK): ring queues of texture AND sound indices +
    // worker. v2.81: sounds ride the same async lane (a room's blobs used to
    // be read synchronously on the first Play — a mid-room hitch).
    void  EnsureTextureLoaded(int idx);
    void  EnsureSoundLoaded(int idx);
    bool  ReadAt(u32 off, u32 size, u8* dst);   // CS-guarded seek+read
    void  UploadTexture(int idx, const u8* blob);
    void  NormalizeOne(int idx);                // per-sound, after its blob lands
    void  PickVoteCandidates();                 // choose sounds for the mini-vote
    int   m_voteIdx[8];                         // candidate sounds for the vote
    int   m_voteCount;
    void* m_thread;                             // HANDLE (XDK)
    void* m_wakeEvent;                          // HANDLE (XDK)
    void* m_cs;                                 // CRITICAL_SECTION* (XDK): the queues
    void* m_loadCs;                             // v2.81: serializes the ensure
                                                // bodies — the render thread and
                                                // the worker used to be able to
                                                // load the SAME blob concurrently
                                                // (double read + a D3D race)
    volatile long m_queue[512];                 // texture indices (v2.78: was
                                                // 64 — a whole SL room is up to
                                                // ~200 textures and overflowed)
    static const int kPreloadQueueCap = 512;
    volatile int  m_qHead, m_qTail;
    volatile long m_sndQueue[512];              // v2.81: sound indices
    volatile int  m_sQHead, m_sQTail;
    volatile bool m_quit;
    static unsigned long PreloadThreadStatic(void* param); // XDK worker
    void PreloadThreadRun();
};

} // namespace fnaf

#endif // FNAF_PAK_LOADER_H
