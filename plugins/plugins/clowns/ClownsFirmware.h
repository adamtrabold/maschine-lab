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
    // clouds.cc block_mem and block_ccm: the module's own memory sizes, so its own recording times.
    static constexpr size_t kLargeBuffer = 118784;
    static constexpr size_t kSmallBuffer = 65536 - 128;
    /// The most saveRecording() writes: a tag and a size per block, the 12-byte state, the memory.
    static constexpr size_t kMaxRecording = 3 * 8 + 12 + 2 * kSmallBuffer;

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

    /// The module's "save" button: what its flash memory would hold, at most kMaxRecording bytes, a
    /// multiple of 4. Not for the modes without a recording (Oliverb, Resonestor).
    virtual size_t recordingSize() const = 0;
    virtual size_t saveRecording(uint32_t *data) = 0;
    /// The module's "load" button. The engine must already be in the recording's mode and quality.
    /// Anything that isn't a whole, plausible recording for them is refused, and nothing changes.
    virtual bool loadRecording(const uint32_t *data, size_t bytes) = 0;

    /// false: Spectral does its whole calculation in one block, as upstream's Prepare() does.
    /// true (default): one step of it per block, for the same output bit for bit (tests compare).
    virtual void setSpreadSpectral(bool spread) = 0;
};

std::unique_ptr<Firmware> makeClouds();
std::unique_ptr<Firmware> makeParasites();

} // namespace clowns
