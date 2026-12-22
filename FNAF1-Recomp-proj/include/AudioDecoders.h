/**
 * AudioDecoders.h: in-game compressed-audio decoding for XAudio2.
 *
 * The pak keeps ordinary PCM on the existing PakLoader path. Passthrough
 * RIFF/WAVE and MPEG Layer III blobs are decoded here, on first playback.
 * The returned allocation belongs to the caller and remains valid until
 * FreeDecodedAudio() is called (after the XAudio2 voice is destroyed).
 */

#ifndef FNAF_AUDIO_DECODERS_H
#define FNAF_AUDIO_DECODERS_H

#include "Types.h"

namespace fnaf {

enum DecodedAudioOwner {
    DECODED_AUDIO_NONE = 0,
    DECODED_AUDIO_DR_WAV = 1,
    DECODED_AUDIO_DR_MP3 = 2,
    DECODED_AUDIO_OWNED = 3   // v2.190: headerless-PCM buffer, delete[] owned
};

struct DecodedAudio {
    u8* data;                 // interleaved signed PCM16, native byte order
    u32 dataSize;
    u32 sampleRate;
    u32 channels;
    void* allocation;         // dr_libs-owned allocation
    int owner;                // DecodedAudioOwner
};

void ResetDecodedAudio(DecodedAudio& audio);
void FreeDecodedAudio(DecodedAudio& audio);

// RIFF/RIFX/RF64 is routed to dr_wav; other input is offered to dr_mp3.
// Ogg/Vorbis is rejected explicitly rather than being mistaken for MP3.
// All decoders produce interleaved signed PCM16 in native (platform) byte
// order — on the Xbox 360 that is big-endian, exactly what XAudio2 wants.
// v2.190: the canonical single entry point for the decoder-first pipeline
// (PakLoader hands every sound to AudioSystem untouched; see PlayInternal).
bool DecodeAudioMemory(const u8* data, u32 size, DecodedAudio& out);

// v2.190: the decoder-first entry point for bare, headerless PCM (the
// Clickteam 2.5 headerless export). bits 8/16, 1-2 channels. The pak
// table carries rate/channels/bits but not byte order, so the decoder
// judges it from the payload (mean-|amplitude| probe; default
// little-endian — the current writer's convention) and swaps only when
// the stored order differs from the native order. Output is always
// interleaved signed PCM16 in NATIVE byte order (big-endian on the
// Xbox 360, what XAudio2 wants). 8-bit samples are expanded to 16-bit.
// Fills out.data/out.dataSize/out.sampleRate/out.channels and returns
// false on invalid input. The allocation is delete[]-owned (see
// DECODED_AUDIO_OWNED); FreeDecodedAudio() releases it.
// dr_libs' WAV reader is deliberately NOT used for headerless PCM: it
// needs a RIFF header, so headerless blobs took the manual normalize
// path before v2.190.
bool DecodeHeaderlessPcm(const u8* data, u32 size, u32 sampleRate,
                         u32 channels, u32 bits, DecodedAudio& out);

} // namespace fnaf

#endif // FNAF_AUDIO_DECODERS_H
