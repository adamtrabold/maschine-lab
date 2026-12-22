// SPDX-License-Identifier: MIT
//
// Two different outputs of one module (not a stereo pair) onto the plug-in's left and right:
// Plaits' OUT and AUX, Rings' ODD and EVEN. The owner's pattern for every such module (2026-12-21,
// design/owner.md): an "A > B" knob, 0-100 %, and Spread, -100 % to +100 %. Spec:
// design/params-spec.md, "Outputs"; pattern: plugins/STRUCTURE.md, "Two different outputs".
//
//   a = A > B (0 = A only, 1 = B only), s = Spread (-1..1), q = min(a, 1 - a)
//   mid  = (1 - a) A + a B                 today's blend (Plaits' Out > Aux)
//   side = s q (A - B)
//   left = mid + side,  right = mid - side
//
// So: s = 0 gives the blend in both channels; a = 0 or 1 gives one output in both channels (q = 0:
// nothing to spread); a = 0.5, s = +1 gives A left and B right exactly; s < 0 mirrors. In each
// channel the two gains are >= 0 and add up to 1, so no setting can peak above the louder output.
//
// `polarityB` multiplies B (Rings: -1 below full Spread, because EVEN is the inverse of what sums
// cleanly with ODD; see EvenPolarity below). Plain C++, no VST3; shared by the plug-ins and the web build.

#pragma once

#include <algorithm>

namespace lab::mi {

struct PairGains
{
    float aLeft, bLeft, aRight, bRight;
};

inline PairGains pairGains(float balance, float spread, float polarityB = 1.f)
{
    const float a = std::clamp(balance, 0.f, 1.f);
    const float s = std::clamp(spread, -1.f, 1.f);
    const float side = s * std::min(a, 1.f - a);
    return {(1.f - a) + side, (a - side) * polarityB, (1.f - a) - side, (a + side) * polarityB};
}

/// Rings' EVEN polarity. The module's DSP flips EVEN so that ODD + EVEN don't cancel when one
/// cable takes both (string_synth_part.cc, part.cc Str+Verb), but its other models don't, and
/// measured here ODD + EVEN loses up to 7 dB against ODD - EVEN's 1 dB (String, Sym Chord). So
/// wherever the two are blended EVEN is inverted (-1). At full Spread (+-100 %) each output is on
/// its own side and keeps its own polarity (+1): that is today's ODD left, EVEN right, exactly.
/// The change between the two is a 10 ms crossfade, per sample, so crossing +-100 % doesn't click.
class EvenPolarity
{
public:
    static constexpr float kFadeSeconds = 0.010f;

    /// Once per block: the target from the Spread knob as set (not smoothed).
    void setSpread(float spreadTarget) { target_ = spreadTarget >= 1.f || spreadTarget <= -1.f ? 1.f : -1.f; }
    /// No fade: after a reset or a state load.
    void snap() { value_ = target_; }
    bool settled() const { return value_ == target_; }
    float value() const { return value_; }
    /// One sample at `rate` Hz.
    float next(float rate)
    {
        const float step = 2.f / (kFadeSeconds * rate);
        value_ = target_ > value_ ? std::min(target_, value_ + step) : std::max(target_, value_ - step);
        return value_;
    }

private:
    float target_ = 1.f, value_ = 1.f;
};

} // namespace lab::mi
