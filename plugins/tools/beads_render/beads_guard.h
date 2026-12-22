// SPDX-License-Identifier: MIT
//
// Keeps settings that crash upstream's delay mode away from it (design/beads/tech.md, "Faults to
// guard"). Works only on what is sent into the engine; upstream is not edited.

#pragma once

#include "beads/dsp/processor.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace spike {

enum class Guard {
    None,
    First,   // the first proposal: ticks 32 samples apart, density CV no lower than -4.8 V
    Full     // ticks 512 samples apart, and a negative density CV folded into the knob
};

/// What one engine call is about to send that matters here. The tick is on the call's first sample.
struct DelayInputs
{
    float size, density, densityCv;
    beads::SeedButtonState button;
    bool tick, patched;
};

class DelayGuard
{
public:
    explicit DelayGuard(Guard kind) : kind_(kind) {}

    /// Edits `x` for a call of n samples at `rate`. Call it for every engine call, in every mode.
    void apply(DelayInputs &x, size_t n, float rate)
    {
        // The same sum as Processor::Process, which switches on the value before the update.
        const bool delay = transition_ > 0.f;
        transition_ += (x.size > (delay ? 0.98f : 0.99f) ? 1.f : -1.f) * static_cast<float>(n) / rate;
        transition_ = std::clamp(transition_, -1.5f, 1.5f);
        if (kind_ == Guard::None)
            return;
        if (!delay) {
            since_ = 0;
            waiting_ = false;
            return;
        }
        if (x.button == beads::SEED_BUTTON_STATE_LOCKED && !x.patched) {
            x.densityCv = kind_ == Guard::First ? std::max(x.densityCv, -0.96f) : x.densityCv;
            if (kind_ == Guard::Full && x.densityCv < 0.f)
                fold(x.density, x.densityCv);
            button_ = x.button;
            return;   // the clock that ticks are measured with stands still here
        }
        holdTicks(x);
        since_ += static_cast<int>(n);
    }

private:
    /// A tick or a tap too soon after the last one, or after delay mode began, waits its turn.
    void holdTicks(DelayInputs &x)
    {
        const bool ready = since_ >= (kind_ == Guard::Full ? 512 : 32);
        waiting_ = waiting_ || (x.tick && x.patched);
        x.tick = waiting_ && ready;
        // First proposal: only the clock was considered, not the button.
        const bool tap = x.button == beads::SEED_BUTTON_STATE_ON && button_ == beads::SEED_BUTTON_STATE_OFF;
        if (tap && !ready && kind_ == Guard::Full)
            x.button = beads::SEED_BUTTON_STATE_OFF;   // still off for upstream, so it sees the tap later
        button_ = x.button;
        if (x.tick || (tap && ready)) {
            waiting_ = false;
            since_ = 0;
        }
    }

    /// Upstream multiplies the loop length by up to 32 for a negative CV, with no upper limit
    /// (delay_controller.cc). This works out the same length, limits it to the whole recording, and
    /// asks for it with the knob alone, which can't ask for more.
    static void fold(float &density, float &cv)
    {
        const float asPitch = std::clamp(20.f * (std::fabs(density - 0.5f) - 0.225f), 0.f, 1.f);
        const float knob = std::clamp(density + cv * (1.f - asPitch), 0.f, 1.f);
        const float octaves = std::min(-5.f * cv * asPitch - 18.f * std::fabs(knob - 0.5f), 0.f);
        density = std::clamp(0.5f + (knob < 0.5f ? octaves : -octaves) / 18.f, 0.f, 1.f);
        cv = 0.f;
    }

    Guard kind_;
    float transition_ = -1.5f;
    int since_ = 0;
    bool waiting_ = false;
    beads::SeedButtonState button_ = beads::SEED_BUTTON_STATE_OFF;
};

} // namespace spike
