// SPDX-License-Identifier: MIT
//
// Keeps settings that crash upstream's delay mode away from it (archive/design/beads/tech.md, "Faults to
// guard"). Works on what is sent into the engine; upstream is not edited. Checked through the whole
// engine by tools/beads_render/beads_guards.cpp and tests/beads_tests.cpp.
//
// A frozen delay divides the recording's length by a loop length that it works out as
//     clock interval x a ratio down to 1/16 x a factor from the density CV, down to 1/32 or up to 32,
// without a limit either way: below 1 sample it divides by zero, and above the recording's length it
// reads outside the recording (dsp/delay_controller.cc:275-291).

#pragma once

#include "BeadsUpstream.h"

#include "stmlib/utils/gate_flags.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace beads_plugin {

class DelayGuard
{
public:
    /// The fewest samples between two ticks, and between the start of delay mode and a tick.
    static constexpr int kSpacing = 32;

    /// Edits what one Processor::Process call of `n` samples is about to get. `seed` is the
    /// SEED input (nullptr: unpatched), `latched` the SEED button.
    /// Call it for every call, in every mode.
    void apply(beads::Processor &processor, beads::ModulatedParameter &density, stmlib::GateFlags *seed,
               bool latched, size_t n)
    {
        using namespace beads_upstream;
        const bool delay = processor.*reach(TransitionOf()) > 0.f;
        if (!delay) {
            sinceTick_ = 0;
            freeRunning_ = false;
            return;
        }
        if (latched && !seed) {
            if (density.cv < 0.f)
                fold(density);
            freeRunning_ = true;
            return;
        }
        // From here on the clock sets the length. A factor left over from the density CV would still
        // apply for a few samples.
        if (freeRunning_)
            (processor.*reach(DelayOf())).*reach(DelayFmOf()) = 1.f;
        freeRunning_ = false;
        for (size_t i = 0; seed && i < n; ++i, ++sinceTick_)
            if (seed[i] & stmlib::GATE_FLAG_RISING) {
                if (sinceTick_ < kSpacing)
                    seed[i] = static_cast<stmlib::GateFlags>(seed[i] & ~stmlib::GATE_FLAG_RISING);
                else
                    sinceTick_ = 0;
            }
    }

private:
    /// A negative density CV lengthens the loop. This works out the length upstream would, stops at
    /// the whole recording, and asks for it with the knob alone, which can't ask for more.
    static void fold(beads::ModulatedParameter &density)
    {
        const float asPitch = std::clamp(20.f * (std::fabs(density.base - 0.5f) - 0.225f), 0.f, 1.f);
        const float knob = std::clamp(density.base + density.cv * (1.f - asPitch), 0.f, 1.f);
        const float octaves = std::min(-5.f * density.cv * asPitch - 18.f * std::fabs(knob - 0.5f), 0.f);
        density.base = std::clamp(0.5f + (knob < 0.5f ? octaves : -octaves) / 18.f, 0.f, 1.f);
        density.cv = 0.f;
    }

    int sinceTick_ = 0;
    bool freeRunning_ = false;
};

} // namespace beads_plugin
