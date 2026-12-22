// SPDX-License-Identifier: MIT
//
// The pieces the Beads spike's programs share: an instance of the unmodified DSP, access to a few of
// its private members (plugins/beads/BeadsUpstream.h), the synth reassembled from its parts, and a WAV writer.

#pragma once

#include "BeadsUpstream.h"
#include "DelayGuard.h"

#include "stmlib/utils/random.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace spike {

using beads::FloatFrame;
using namespace beads_upstream;
using Media = beads::Processor::Media;
constexpr size_t kBank = 262144;
constexpr size_t kSaved = 3 * kBank - 256 * sizeof(FloatFrame);   // everything but the freeze tail

struct Setup
{
    float time = 0, size = 0.7f, shape = 0, pitch = 0, density = 0.5f, feedback = 0, dryWet = 1, reverb = 0;
    float amount = 0;      // of randomness, on Time
    float densityCv = 0;   // -1..1 = -5..5 V
    bool freeze = false, gateOut = false;
    beads::SeedButtonState button = beads::SEED_BUTTON_STATE_OFF;

    beads::Parameters parameters() const
    {
        beads::Parameters p;
        p.time = { time, amount, 0, false };
        p.size = { size, 0, 0, false };
        p.shape = { shape, 0, 0, false };
        p.pitch = { pitch, 0, 0, false };
        p.monophonic_mode = false;
        return p;
    }
    beads::Processor::MixParameters mix() const { return { feedback, dryWet, reverb, gateOut }; }
};

struct Beads
{
    std::vector<uint8_t> memory = std::vector<uint8_t>(3 * kBank);
    std::vector<uint16_t> reverb = std::vector<uint16_t>(32768);
    std::unique_ptr<beads::Processor> dsp { new beads::Processor() };
    stmlib::GateFlags flags = stmlib::GATE_FLAG_LOW;
    beads_plugin::DelayGuard guard;
    bool guarded = false;

    /// `recording`: 3 * kBank bytes to use instead of the instance's own.
    explicit Beads(int quality = 3, bool mono = false, uint8_t *recording = nullptr)
    {
        uint8_t *const m = recording ? recording : memory.data();
        stmlib::Random::Seed(33);
        uint8_t *banks[3] = { m, m + kBank, m + 2 * kBank };
        dsp->Init(banks, reverb.data());
        dsp->Configure(static_cast<Media>(quality), mono);
    }
    /// One call of n <= 12 samples; `hit`: a SEED pulse on its first sample.
    void run(const Setup &s, const FloatFrame *in, FloatFrame *out, size_t n, bool hit, bool patched = true)
    {
        bool freeze[12];
        stmlib::GateFlags seed[12];
        for (size_t i = 0; i < n; ++i) {
            freeze[i] = s.freeze;
            flags = seed[i] = stmlib::ExtractGateFlags(flags, hit && i == 0);
        }
        beads::ModulatedParameter density { s.density, s.densityCv };
        if (guarded)
            guard.apply(*dsp, density, patched ? seed : nullptr, s.button == beads::SEED_BUTTON_STATE_LOCKED, n);
        dsp->Process(s.button, patched ? seed : nullptr, freeze, density, s.parameters(), s.mix(), in, out, n);
    }
};

/// Puts finished grains first in upstream's list of grains to reuse. Digital quality only.
inline void sortGrains(Beads &b)
{
    auto &order = (b.dsp.get()->*reach(DigitalOf())).*reach(DigitalPlayerOf()).*reach(CloudOrderOf());
    std::stable_sort(order, order + 32, [](const auto *x, const auto *y) { return x->remaining_samples() < y->remaining_samples(); });
}

/// The synth assembled in our own code from upstream's parts, with a level for the steady oscillator
/// ahead of the limiter and the reverb.
struct SplitSynth
{
    beads::TriggerGenerator triggers;
    beads::WavetableVoice voice;
    beads::WavetableGranularPlayer grains;
    beads::Reverb reverb;
    beads::Limiter before, after;
    stmlib::HysteresisQuantizer2 bank;
    float dry = 0, wet = 0;
    std::vector<float> chord;   // semitones from C3; each new grain takes the next. Empty: Setup::pitch
    size_t nextNote = 0;

    explicit SplitSynth(uint16_t *memory)
    {
        constexpr float kRate = 48000;
        reverb.Init(memory, kRate);
        triggers.Init(kRate);
        before.Init(1 / (kRate * 4), 0.9f);
        after.Init(1 / (kRate * 6), 0.9f);
        grains.Init(kRate);
        voice.Init(kRate);
        bank.Init(beads::kNumBanks, 0.048f, false);
    }
    void render(const Setup &s, float oscillatorLevel, FloatFrame *out, size_t n)
    {
        beads::Parameters p = s.parameters();
        bool freeze[12];
        std::fill(freeze, freeze + 12, s.freeze);
        beads::TriggerGenerator::Output starts[12];
        triggers.Render(s.button, nullptr, s.density, 0, 0, starts, n);
        const int wave = bank.Process(s.feedback);
        for (size_t i = 0; i < n; ++i)
            out[i] = 0.f;
        voice.Render(wave, 16, freeze, p, out, n);
        const float d = s.dryWet;
        stmlib::ParameterInterpolator dryLevel(&dry, (1.f - d) * (1.f + d) * 0.5f * oscillatorLevel, n);
        stmlib::ParameterInterpolator wetLevel(&wet, d * (2.f - d) * 1.f, n);
        for (size_t i = 0; i < n; ++i) {
            FloatFrame g;
            g = 0.f;
            if (starts[i].trigger && !chord.empty())
                p.pitch.base = chord[nextNote++ % chord.size()];
            grains.Render(wave, 16, starts[i], s.freeze, p, &g);
            out[i] = dryLevel.Next() * out[i] + g * wetLevel.Next();
        }
        before.Process(out, n);
        reverb.set_mix(s.reverb * s.reverb * 0.8f);
        reverb.set_time(0.3f + 0.6f * (s.reverb * s.reverb * s.reverb));
        reverb.set_lp(0.6f);
        reverb.Process(out, n);
        after.Process(out, n);
    }
};

inline bool writeWav(const std::string &path, const std::vector<float> &interleaved, uint32_t rate)
{
    FILE *f = fopen(path.c_str(), "wb");
    if (!f)
        return false;
    const uint32_t bytes = static_cast<uint32_t>(interleaved.size() * 4);
    auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
    fwrite("RIFF", 1, 4, f); u32(36 + bytes); fwrite("WAVEfmt ", 1, 8, f); u32(16);
    u16(3); u16(2); u32(rate); u32(rate * 8); u16(8); u16(32);
    fwrite("data", 1, 4, f); u32(bytes);
    fwrite(interleaved.data(), 4, interleaved.size(), f);
    return fclose(f) == 0;
}

} // namespace spike
