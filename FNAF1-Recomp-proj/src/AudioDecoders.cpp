#include "AudioDecoders.h"

#include <cstring>
#include <new>          // std::nothrow (the XDK CRT has no /EHsc; see PakLoader.cpp)

// The game already has the compressed bytes in memory; do not pull stdio,
// wchar file APIs, or host SIMD assumptions into the Xbox 360 build.
#define DR_WAV_NO_STDIO
#define DR_WAV_NO_WCHAR
#define DR_WAV_IMPLEMENTATION
#include "third_party/dr_wav.h"

#define DR_MP3_NO_STDIO
#define DR_MP3_NO_SIMD
#define DR_MP3_IMPLEMENTATION
#include "third_party/dr_mp3.h"

namespace fnaf {

void ResetDecodedAudio(DecodedAudio& audio) {
    audio.data = 0;
    audio.dataSize = 0;
    audio.sampleRate = 0;
    audio.channels = 0;
    audio.allocation = 0;
    audio.owner = DECODED_AUDIO_NONE;
}

void FreeDecodedAudio(DecodedAudio& audio) {
    if (audio.allocation) {
        if (audio.owner == DECODED_AUDIO_DR_WAV) {
            drwav_free(audio.allocation, NULL);
        } else if (audio.owner == DECODED_AUDIO_DR_MP3) {
            drmp3_free(audio.allocation, NULL);
        } else if (audio.owner == DECODED_AUDIO_OWNED) {
            delete[] reinterpret_cast<u8*>(audio.allocation);
        }
    }
    ResetDecodedAudio(audio);
}

static bool FinishDecodedAudio(DecodedAudio& out, void* samples,
                               drmp3_uint64 frames, u32 channels,
                               u32 sampleRate, int owner) {
    const drmp3_uint64 bytes = frames * channels * sizeof(drmp3_int16);
    if (!samples || frames == 0 || channels == 0 || channels > 2 ||
        sampleRate == 0 || bytes > 0xFFFFFFFFu) {
        if (samples) {
            if (owner == DECODED_AUDIO_DR_WAV) drwav_free(samples, NULL);
            else drmp3_free(samples, NULL);
        }
        return false;
    }
    out.data = reinterpret_cast<u8*>(samples);
    out.dataSize = (u32)bytes;
    out.sampleRate = sampleRate;
    out.channels = channels;
    out.allocation = samples;
    out.owner = owner;
    return true;
}

static bool DecodeWavMemory(const u8* data, u32 size, DecodedAudio& out) {
    unsigned int channels = 0;
    unsigned int sampleRate = 0;
    drwav_uint64 frames = 0;
    drwav_int16* samples = drwav_open_memory_and_read_pcm_frames_s16(
        data, (size_t)size, &channels, &sampleRate, &frames, NULL);
    return FinishDecodedAudio(out, samples, frames, channels, sampleRate,
                              DECODED_AUDIO_DR_WAV);
}

static bool DecodeMp3Memory(const u8* data, u32 size, DecodedAudio& out) {
    drmp3_config config;
    memset(&config, 0, sizeof(config));
    drmp3_uint64 frames = 0;
    drmp3_int16* samples = drmp3_open_memory_and_read_pcm_frames_s16(
        data, (size_t)size, &config, &frames, NULL);
    return FinishDecodedAudio(out, samples, frames, config.channels,
                              config.sampleRate, DECODED_AUDIO_DR_MP3);
}

bool DecodeAudioMemory(const u8* data, u32 size, DecodedAudio& out) {
    ResetDecodedAudio(out);
    if (!data || size < 4) return false;

    if (size >= 12 &&
        ((memcmp(data, "RIFF", 4) == 0) ||
         (memcmp(data, "RIFX", 4) == 0) ||
         (memcmp(data, "RF64", 4) == 0))) {
        return DecodeWavMemory(data, size, out);
    }
    if (memcmp(data, "OggS", 4) == 0) return false;
    return DecodeMp3Memory(data, size, out);
}

// v2.190: headerless PCM — the Clickteam 2.5 headerless export (bits 8/16,
// any channel count). No RIFF header to peel: the pak table carries the
// rate/channels/bits, but NOT the byte order, so the decoder decides it
// from the payload itself (see Pcm16StoredBigEndian).
// 8-bit samples are expanded to 16-bit (unsigned centre 128).
//
// Output byte order: this host's native order, which is what XAudio2
// wants — big-endian on the Xbox 360 PPC, little-endian on PC.
static bool IsNativeBigEndian() {
    const u16 probe = 0x0102;
    return reinterpret_cast<const u8*>(&probe)[0] == 0x01;
}

// Which byte order does a headerless 16-bit payload use? The old
// PakLoader::NormalizeSounds guessed per pak with a majority vote over
// SndPcmByteOrderVote — the amplitude test below, per sound. A real
// waveform puts the coarse value in the high byte and fine detail in the
// low byte; reading the stream in the wrong order moves the (near-uniform,
// large) low bytes into the high position, which always inflates the
// mean |amplitude| several-fold (measured 3.1x..88x on the real FNAF1
// bank; the only near-tie, a near-full-scale scream, abstains).
//   returns true  = stored big-endian
//   returns false = stored little-endian, or too short / silent / ambiguous
//                   (default: the current writer stores little-endian —
//                   every WavWriter output is LE PCM16).
static bool Pcm16StoredBigEndian(const u8* p, u32 bytes) {
    const u32 n = bytes / 2;
    if (n < 512) return false;                       // too short to judge
    u32 scan = n < 2000000u ? n : 2000000u;          // cap at ~4 MB of work
    u64 sumLE = 0, sumBE = 0;
    for (u32 i = 0; i < scan; ++i) {
        const u32 lo = p[i * 2 + 0];
        const u32 hi = p[i * 2 + 1];
        const u32 vLE = lo | (hi << 8);              // |s16| if stored LE
        sumLE += (vLE & 0x8000) ? (65536u - vLE) : vLE;
        const u32 vBE = hi | (lo << 8);              // |s16| if stored BE
        sumBE += (vBE & 0x8000) ? (65536u - vBE) : vBE;
    }
    const f64 le = (f64)sumLE / scan;
    const f64 be = (f64)sumBE / scan;
    if (le < 4.0 && be < 4.0) return false;          // digital silence
    if (be < le * 0.8) return true;                  // BE reading quieter -> stored BE
    return false;                                    // LE quieter, or near-tie
}

bool DecodeHeaderlessPcm(const u8* data, u32 size, u32 sampleRate,
                         u32 channels, u32 bits, DecodedAudio& out) {
    ResetDecodedAudio(out);
    if (!data || size == 0 || sampleRate == 0 ||
        channels == 0 || channels > 2 ||
        (bits != 8 && bits != 16)) return false;
    const u32 bytesPerSample = bits / 8;
    if (size % (channels * bytesPerSample) != 0) return false;

    u8* copy = new (std::nothrow) u8[size * (bits == 8 ? 2u : 1u)];
    if (!copy) return false;
    if (bits == 8) {
        // 8-bit: expand to 16-bit in native byte order.
        for (u32 k = 0; k < size; ++k) {
            const int v = ((int)data[k] - 128) << 8;
            if (IsNativeBigEndian()) {
                copy[k * 2 + 0] = (u8)((v >> 8) & 0xFF);
                copy[k * 2 + 1] = (u8)(v & 0xFF);
            } else {
                copy[k * 2 + 0] = (u8)(v & 0xFF);
                copy[k * 2 + 1] = (u8)((v >> 8) & 0xFF);
            }
        }
        out.data = copy;
        out.dataSize = size * 2;
        out.sampleRate = sampleRate;
        out.channels = channels;
        out.allocation = copy;
        out.owner = DECODED_AUDIO_OWNED;
        return true;
    }
    // 16-bit: copy, swapping only when the stored order differs from
    // the native order. This replaces the old NormalizeSounds pass 2
    // (pak-wide vote) and pass 4 (final 360 swap) in one place.
    const bool swap = Pcm16StoredBigEndian(data, size) != IsNativeBigEndian();
    if (swap) {
        for (u32 i = 0; i + 1 < size; i += 2) {
            copy[i + 0] = data[i + 1];
            copy[i + 1] = data[i + 0];
        }
    } else {
        memcpy(copy, data, size);
    }
    out.data = copy;
    out.dataSize = size;
    out.sampleRate = sampleRate;
    out.channels = channels;
    out.allocation = copy;
    out.owner = DECODED_AUDIO_OWNED;
    return true;
}

} // namespace fnaf
