// SPDX-License-Identifier: MIT
//
// The last stage of an effect: its wet output mixed with its dry input, the dry delayed by the
// effect's latency so the two line up, with the Mix value smoothed (one-pole, per sample). Plus the
// clean-up of a host's input before it reaches the effect. Plain C++, shared by the VST3 plug-ins
// and the web build. Moved here from the Frings FX plug-in class (2026-12-21), unchanged, plus one
// guard: process() before prepare() leaves the wet signal as it is (no delay to read yet).

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace lab::mi {

/// A non-finite host sample becomes 0 (REVIEW4): it would otherwise latch in the input resampler
/// and come out of the dry path whatever Mix is.
inline void copyFiniteOrZero(const float *in, float *out, int n)
{
    for (int k = 0; k < n; ++k)
        out[k] = std::isfinite(in[k]) ? in[k] : 0.f;
}

class DryWetMix
{
public:
    /// Not on the audio thread (allocates). `latency` in host samples.
    void prepare(double hostRate, int latency, float smoothingSeconds)
    {
        dryL_.assign(static_cast<size_t>(latency) + 1, 0.f);
        dryR_.assign(static_cast<size_t>(latency) + 1, 0.f);
        pos_ = 0;
        coefficient_ = 1.f - std::exp(-1.f / (smoothingSeconds * static_cast<float>(hostRate)));
    }

    /// Silence in the delay; the next block takes the Mix value as it is (e.g. a state just loaded).
    void reset()
    {
        std::fill(dryL_.begin(), dryL_.end(), 0.f);
        std::fill(dryR_.begin(), dryR_.end(), 0.f);
        pos_ = 0;
        snap_ = true;
    }

    /// out = mix * out (the wet signal, in place) + (1 - mix) * dry delayed by the latency.
    /// `mix` 0..1 is this block's target. Before prepare() there is no delay to read: the wet
    /// signal is left as it is (a call that early is a bug of the caller, not a sound).
    void process(const float *dryL, const float *dryR, float *outL, float *outR, int n, float mix)
    {
        if (dryL_.empty())
            return;
        const float target = std::clamp(mix, 0.f, 1.f);
        if (snap_)
            mix_ = target;
        snap_ = false;
        const size_t length = dryL_.size();
        for (int s = 0; s < n; ++s) {
            dryL_[pos_] = dryL[s];
            dryR_[pos_] = dryR[s];
            const size_t read = (pos_ + 1) % length;   // the oldest sample: `latency` samples ago
            pos_ = read;
            mix_ += coefficient_ * (target - mix_);
            outL[s] = mix_ * outL[s] + (1.f - mix_) * dryL_[read];
            outR[s] = mix_ * outR[s] + (1.f - mix_) * dryR_[read];
        }
    }

private:
    std::vector<float> dryL_, dryR_;
    size_t pos_ = 0;
    float mix_ = 1.f, coefficient_ = 1.f;
    bool snap_ = true;
};

} // namespace lab::mi
