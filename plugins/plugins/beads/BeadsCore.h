// SPDX-License-Identifier: MIT
//
// The two halves of the module, each around Mutable's unmodified DSP, and each able to hand over
// what Freeze holds so that a project can save it:
//   FxCore     beads::GainControl + beads::Processor (cloud and delay), at the quality's own rate
//   SynthCore  beads::Synth's parts, assembled here in the same order so that the steady tone can have
//              a level of its own ahead of the mix (byte-identical to beads::Synth with it at 1)
// They take one control block (1/4000 s) at a time, as the firmware does (beads.cc). BeadsEngine
// works out what goes in.

#pragma once

#include "DelayGuard.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace beads_plugin {

constexpr int kMaxBlock = 12;
constexpr int kControlRate = 4000;   // beads.cc kBlockRate

/// Everything one control block needs besides audio.
struct ControlBlock
{
    beads::Parameters parameters;
    beads::ModulatedParameter density;
    beads::Processor::MixParameters mix;
    bool latched = false;                      // the SEED button: LOCKED or OFF
    bool seedPatched = false;
    stmlib::GateFlags seed[kMaxBlock] = {};
    bool freeze[kMaxBlock] = {};
    int tickNumber = -1;                       // the song's number of this block's tick, or -1
    int quality = 3;
};

class FxCore
{
public:
    FxCore();

    /// Starts a fresh recording. Not while it is being saved.
    void configure(int quality, bool mono);
    int quality() const { return static_cast<int>(processor_->media()); }
    bool mono() const { return processor_->mono(); }
    int sampleRate() const { return static_cast<int>(processor_->sample_rate()); }
    int block() const { return sampleRate() / kControlRate; }

    /// `gain`: the module's hidden setting, 0 = auto, 1..255 = manual.
    void process(ControlBlock &c, uint8_t gain, const float *inL, const float *inR, float *outL, float *outR);

    /// Everything as at power-up, the recording empty, at the same quality.
    void restart();
    /// Stops the sounding grains and the reverb. The recording stays.
    void quiet();
    /// After the silent run that follows load(): quiet(), with the limiters as they were saved.
    void settled();
    /// Delay mode on or off at once, without its 1.5 s of waiting.
    void setDelay(bool on);
    /// The input gain at its setting at once, without the smoothing.
    void settleGain(uint8_t gain);

    // What a project saves while frozen: the recording and what it takes to read it alike.
    static constexpr uint32_t kSectionTag = 0x43455242;   // "BREC"
    static constexpr uint32_t kSectionVersion = 1;
    static size_t sectionSize();
    /// Notes the small values that go with the recording, for save(). On the audio thread, after a
    /// block. `timeKnob`: the TIME pot as last read.
    void note(float timeKnob);
    /// On any thread, while nothing records or configures (BeadsEngine sees to that).
    void save(std::vector<uint8_t> &out) const;
    /// False only if the size is wrong, or the quality or the channels aren't there to read it by. Anything
    /// else that is odd is brought into range. Call on a fresh object, not on the audio thread.
    bool load(std::span<const uint8_t> in, float &timeKnob);

private:
    void init();
    // As the section lists them: delay mode on, its clock's two intervals and their average, the Time
    // pot, the delay's two filters, the two limiters' levels (two values each), and which slice each of
    // the four play heads is on, out of how many.
    static constexpr size_t kNoted = 19;
    using Levels = std::array<float, 4>;
    void setLevels(const Levels &levels);
    beads::Processor::Media media() const { return processor_->media(); }

    std::vector<uint8_t> recording_;
    std::vector<uint16_t> reverb_;
    // Upstream's objects expect the zeroed memory of static variables. Their own constructors are empty
    // and leave memory as it is, so `new beads::Processor()` won't do; a struct around them, made with
    // `new Parts()`, is zeroed first. SynthCore does the same.
    struct Parts
    {
        beads::Processor processor;
        beads::GainControl gain;
    };
    std::unique_ptr<Parts> parts_;
    beads::Processor *processor_;
    beads::GainControl *gain_;
    DelayGuard guard_;
    std::array<std::atomic<uint32_t>, kNoted> noted_{};
    std::atomic<uint32_t> notedCount_{0};   // odd while note() writes
    bool loaded_ = false;
    Levels loadedLevels_{};
};

class SynthCore
{
public:
    SynthCore();

    /// `toneLevel` 0..1: the steady tone's own level.
    void process(ControlBlock &c, float toneLevel, float *outL, float *outR);
    void reset(bool keepGrains);

    static constexpr uint32_t kSectionTag = 0x44485242;   // "BRHD"
    static constexpr uint32_t kSectionVersion = 1;
    static size_t sectionSize();
    void save(std::vector<uint8_t> &out) const;   // `out` must already have sectionSize() reserved
    bool load(std::span<const uint8_t> in);

private:
    void initChain(bool keepLimiters);

    std::vector<uint16_t> reverbMemory_;
    struct Parts
    {
        beads::TriggerGenerator triggers;
        beads::Reverb reverb;
        beads::Limiter beforeReverb, output;
        beads::WavetableGranularPlayer grains;
        beads::WavetableVoice voice;
        stmlib::HysteresisQuantizer2 bank;
        float dry, wet;
    };
    std::unique_ptr<Parts> p_;
};

} // namespace beads_plugin
