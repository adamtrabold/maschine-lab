// SPDX-License-Identifier: MIT
//
// Two different outputs of one module (not a stereo pair) onto the plug-in's left and right:
// Plaits' OUT and AUX, Rings' ODD and EVEN. The owner's pattern for every such module (2026-12-21,
// docs/DECISIONS.md): an "A > B" knob, 0-100 %, Spread, -100 % to +100 %, and automatic level
// matching wherever a blend comes out quieter, with no peak cap. Spec: docs/PLATES-AND-FRINGS.md,
// "Outputs"; pattern: docs/STANDARDS.md, "Two different outputs". Plain C++, no VST3; shared
// by the plug-ins and the web build.
//
// 1. The gains (pairGains). a = A > B (0 = A only, 1 = B only), s = Spread (-1..1), q = min(a, 1 - a):
//      mid  = (1 - a) A + a B                 the blend (Plates' Out > Aux before v1.7)
//      side = s q (A - B)
//      left = mid + side,  right = mid - side
//    s = 0: the blend in both channels; a = 0 or 1: one output in both (q = 0, nothing to spread);
//    a = 0.5, s = +1: A left and B right exactly; s < 0 mirrors. In each channel the two gains are
//    >= 0 and add up to 1.
//
// 2. Level matching (OutputPair::process). A channel with gains gA, gB > 0 blends two different
//    signals. Heard separately they carry  ref = gA PA + gB PB  (PA, PB: their powers), which is what
//    the blend carries when they don't interfere; because gA + gB = 1, the blend's own power is
//    ref - gA gB E[(A - B)^2] <= ref, so a blend can only lose level, by how much A and B cancel.
//    The channel is boosted by sqrt(ref / blend), measured as it plays:
//      - powers: one-pole averages of A^2, B^2 and the channel^2, time constant kPowerSeconds (100 ms)
//      - the boost follows sqrt(ref / blend) with one-poles: rising over kRiseSeconds (100 ms),
//        falling over kFallSeconds (20 ms, so a boost doesn't linger into a part that no longer
//        cancels), and for the first kWarmSeconds (100 ms) of sound after a reset over
//        kWarmBoostSeconds (10 ms) both ways, so the first note isn't left short. Never below 1
//        (only lost level is made up), never above kMaxBoost (+12 dB), held while the input is silent
//      - no peak cap (owner, 2026-12-21: "Wait maybe clipping is fine and the user should just turn
//        it fown"; "Yes, remove the cap"): a matched blend can peak above the louder output; overs
//        are left to the user's level and Frings' Clip switch
//    A channel with gA gB = 0 (one output, or each on its own side) gets exactly 1: no follower in
//    its path. The engines keep their pre-v1.7 code at their defaults, so those stay bit-identical.

#pragma once

#include <algorithm>
#include <cmath>

namespace lab::mi {

struct PairGains
{
    float aLeft, bLeft, aRight, bRight;
};

inline PairGains pairGains(float balance, float spread)
{
    const float a = std::clamp(balance, 0.f, 1.f);
    const float s = std::clamp(spread, -1.f, 1.f);
    const float side = s * std::min(a, 1.f - a);
    return {(1.f - a) + side, a - side, (1.f - a) - side, a + side};
}

class OutputPair
{
public:
    static constexpr float kPowerSeconds = 0.100f;
    static constexpr float kRiseSeconds = 0.100f;
    static constexpr float kFallSeconds = 0.020f;
    static constexpr float kWarmSeconds = 0.100f;
    static constexpr float kWarmBoostSeconds = 0.010f;
    static constexpr float kMaxBoost = 4.f;          // +12 dB
    static constexpr float kSilentPower = 1e-12f;    // -120 dB re full scale: hold the boost

    explicit OutputPair(float rate = 48000.f) { setRate(rate); }

    void setRate(float rate)
    {
        power_ = 1.f - std::exp(-1.f / (kPowerSeconds * rate));
        rise_ = 1.f - std::exp(-1.f / (kRiseSeconds * rate));
        fall_ = 1.f - std::exp(-1.f / (kFallSeconds * rate));
        warmRate_ = 1.f - std::exp(-1.f / (kWarmBoostSeconds * rate));
        warmSamples_ = static_cast<int>(kWarmSeconds * rate);
    }

    /// No boost, followers empty: after a reset, a state load, or while the engine runs its
    /// pre-v1.7 path.
    void reset() { *this = OutputPair(*this, 0); }

    /// n samples: A and B in, left and right out (out may alias neither input).
    void process(const float *a, const float *b, float *left, float *right, int n, float balance, float spread)
    {
        const PairGains g = pairGains(balance, spread);
        const bool matchL = g.aLeft > 0.f && g.bLeft > 0.f, matchR = g.aRight > 0.f && g.bRight > 0.f;
        for (int k = 0; k < n; ++k) {
            const float x = a[k], y = b[k];
            const float l = g.aLeft * x + g.bLeft * y;
            const float r = g.aRight * x + g.bRight * y;
            pA_ += power_ * (x * x - pA_);
            pB_ += power_ * (y * y - pB_);
            left[k] = matchL ? l * ch_[0].next(l, g.aLeft * pA_ + g.bLeft * pB_, *this) : l;
            right[k] = matchR ? r * ch_[1].next(r, g.aRight * pA_ + g.bRight * pB_, *this) : r;
            if (!matchL)
                ch_[0] = Channel{};
            if (!matchR)
                ch_[1] = Channel{};
        }
    }

    /// Tests and diagnostics: the boost last applied to a channel (1 when it carries one output).
    float boost(int channel) const { return ch_[channel].boost; }

private:
    OutputPair(const OutputPair &r, int) : power_(r.power_), rise_(r.rise_), fall_(r.fall_), warmRate_(r.warmRate_),
                                           warmSamples_(r.warmSamples_) {}

    struct Channel
    {
        float power = 0.f, boost = 1.f;
        int sounded = 0;   // samples of sound since the reset (warm start)

        float next(float v, float ref, const OutputPair &p)
        {
            power += p.power_ * (v * v - power);
            if (ref > kSilentPower && power > 0.f) {
                const float target = std::clamp(std::sqrt(ref / power), 1.f, kMaxBoost);
                const float rate = sounded < p.warmSamples_ ? p.warmRate_ : target < boost ? p.fall_ : p.rise_;
                boost += rate * (target - boost);
                sounded += sounded < p.warmSamples_;
            }
            return boost;
        }
    };

    float power_ = 0.f, rise_ = 0.f, fall_ = 0.f, warmRate_ = 0.f;
    int warmSamples_ = 0;
    float pA_ = 0.f, pB_ = 0.f;
    Channel ch_[2];
};

} // namespace lab::mi
