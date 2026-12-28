// SPDX-License-Identifier: MIT
//
// The module's sound engine behind a plain interface: an unmodified clouds::GranularProcessor with
// its memory, run as the firmware runs it (32 kHz, 32 frames, 16 bits in and out, Prepare() after
// every block). There are two, Mutable's Clouds and Matthias Puech's Parasites. Both are called
// "clouds" inside, so no other file includes their headers: ClownsFirmware.cpp is compiled once for
// each (CMakeLists.txt), and the rest of Clowns sees only this.
//
// After the constructor nothing here allocates, locks or waits: every function may run on the audio
// thread.

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

namespace clowns {

/// clouds::Parameters as cv_scaler.cc fills it, once per block.
struct FirmwareInputs
{
    float position = 0.f, size = 0.f, pitch = 0.f, density = 0.f, texture = 0.f;   // pitch: semitones
    float dryWet = 0.f, spread = 0.f, feedback = 0.f, reverb = 0.f;
    bool freeze = false, trigger = false, gate = false;
    bool reverse = false;   // Parasites only (its long press on Freeze)
};

class Firmware
{
public:
    static constexpr int kBlock = 32;     // clouds.cc: codec.Start(32, ...)
    static constexpr int kRate = 32000;   // clouds.cc: codec.Init(..., 32000)
    /// The memory of one stereo channel, in bytes: the module's own size (clouds.cc block_ccm): 1 s in
    /// stereo, 8 s in mono lo-fi. A recording saved with another size than its quality has is refused.
    static constexpr size_t kChannelMemory = 65536 - 128;
    /// The module's two buffers: one channel, and the other channel plus the workspace of the
    /// diffuser, reverb and pitch shifter (clouds.cc block_mem, 118784 bytes in all). In mono the
    /// larger one holds the recording.
    static constexpr size_t kSmallBuffer = kChannelMemory;
    static constexpr size_t kLargeBuffer = kChannelMemory + 53376;

    /// Qualities 0-3 are the module's. 4-6 are 0-2 again with a longer memory: 4 s stereo, 4 s mono, 8 s lo-fi stereo,
    /// the most Granular can address (131,071 samples; archive/design/clouds/feasibility.md, "Memory length").
    static constexpr int kNumQualities = 7, kModuleQualities = 4;
    static constexpr int moduleQuality(int quality) { return quality < kModuleQualities ? quality : quality - kModuleQualities; }
    static constexpr size_t kLongSamples = 131064;
    struct Buffers
    {
        size_t large, small;   // bytes, as the module's two
    };
    static constexpr Buffers buffers(int quality)
    {
        switch (quality) {
        case 4: return {2 * kLongSamples + kLargeBuffer - kSmallBuffer, 2 * kLongSamples};   // 16 bits, two channels
        case 5: return {2 * kLongSamples, kSmallBuffer};                                     // 16 bits, mono
        case 6: return {kLongSamples + kLargeBuffer - kSmallBuffer, kLongSamples};           // 8 bits, two channels
        default: return {kLargeBuffer, kSmallBuffer};
        }
    }
    static constexpr Buffers kMostMemory{2 * kLongSamples + kLargeBuffer - kSmallBuffer, 2 * kLongSamples};   // of any quality
    /// The most saveRecording() writes: a tag and a size per block, the 12-byte state, the memory.
    static constexpr size_t kMaxRecording = 3 * 8 + 12 + 2 * kMostMemory.small;
    static_assert(2 * kSmallBuffer >= kLargeBuffer);

    virtual ~Firmware() = default;

    /// As at power-up, in this mode and quality: the memory is empty.
    virtual void start(int mode, int quality) = 0;
    /// The MODE and quality buttons. Takes effect here (Prepare), not in the middle of a block. Any
    /// change of quality, and going to or from Spectral, Oliverb or Resonestor, empties the memory.
    virtual void select(int mode, int quality) = 0;
    virtual int mode() const = 0;
    virtual int quality() const = 0;

    /// One block, interleaved left/right. Returns false if the engine's own output has become
    /// NaN or infinite: the caller must start() it again.
    virtual bool process(const FirmwareInputs &inputs, const int16_t *in, int16_t *out) = 0;

    /// How much the recording holds, in blocks (Granular, Stretch, Loop).
    virtual int recordingBlocks() const = 0;
    /// The Position that plays what was recorded `blocks` before the newest sound, with these controls.
    virtual float positionOf(float blocks, const FirmwareInputs &inputs) const = 0;

    /// How loud the recording is (mean square), `blocks` at a time, newest first. Returns how many of `bins` it filled.
    virtual int loudness(float *bins, int count, int blocks) const = 0;

    /// The module's "save" button: what its flash memory would hold, at most kMaxRecording bytes, a
    /// multiple of 4. Not for the modes without a recording (Oliverb, Resonestor).
    /// true: nothing is being calculated, so a frozen recording has stopped changing.
    virtual bool settled() const = 0;
    virtual size_t recordingSize() const = 0;
    virtual size_t saveRecording(uint32_t *data) = 0;
    /// The module's "load" button. The engine must already be in the recording's mode and quality.
    /// Anything that isn't a whole, plausible recording for them is refused, and nothing changes.
    virtual bool loadRecording(const uint32_t *data, size_t bytes) = 0;

    /// false: Spectral does its whole calculation in one block, as upstream's Prepare() does.
    /// true (default): one step of it per block, for the same output bit for bit (tests compare).
    virtual void setSpreadSpectral(bool spread) = 0;
};

/// The PITCH pot: travel 0..1 to semitones, -24..24, slower near the common intervals
/// (cv_scaler.cc: lut_quantized_pitch).
float pitchFromKnob(float travel);

std::unique_ptr<Firmware> makeClouds();
std::unique_ptr<Firmware> makeParasites();

} // namespace clowns
