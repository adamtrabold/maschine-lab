// SPDX-License-Identifier: MIT
//
// The clock behind Seed Rate and Frz Rate: a gate that is high for the first half of each cycle, on the
// exact sample. The rate knob, the divisions and the rules (locked to the song's position while it
// plays, running on at the tempo when it stops, 120 BPM if no tempo arrives) are the jacks' LFO clock's
// (engine/Modulation.h, engine/Wander.h). That one answers once per DSP block, which is up to 0.25 ms
// off: fine for an LFO, not for a trigger.

#pragma once

#include "engine/Modulation.h"

#include <cmath>
#include <cstdint>

namespace beads_plugin {

class GateClock
{
public:
    struct Sample
    {
        bool gate;   // the first half of a cycle
        bool tick;   // a cycle starts here
    };

    void reset() { *this = GateClock(); }

    /// The host's transport and the rate knob, as they are `late` samples before the next one
    /// (0 <= late < 1 in the normal case).
    void set(const lab::mi::Transport &transport, double rateKnob, double sampleRate, double late)
    {
        const lab::mi::Rate rate = lab::mi::decodeRate(rateKnob);
        const lab::mi::WanderDivision &d = lab::mi::kWanderDivisions[rate.division];
        const double quarters = d.bars ? d.length * transport.barQuarters : d.length;
        const double tempo = transport.tempoValid ? transport.tempo : lab::mi::WanderClock::kFallbackTempo;
        step_ = (rate.synced ? tempo / 60.0 / quarters : rate.hz) / sampleRate;
        const bool wasLocked = locked_;
        locked_ = rate.synced && transport.tempoValid && transport.playing && transport.positionValid;
        if (!locked_)
            return;
        const double song = transport.ppq / quarters + late * step_;
        const bool jumped = !wasLocked || std::fabs(song - cycles_) > 0.02 * sampleRate * step_;   // 20 ms
        cycles_ = song;
        if (!jumped)
            return;
        // Started, or moved elsewhere: a tick only if a cycle starts here (within 1 ms). Otherwise the
        // gate waits for the next one, instead of opening in the middle of a beat.
        const double cycle = std::floor(cycles_ + kRounding);
        const bool starts = cycles_ - cycle < 0.001 * sampleRate * step_;
        cycle_ = static_cast<int64_t>(cycle) - (starts ? 1 : 0);
        open_ = false;
    }

    Sample next()
    {
        const auto cycle = static_cast<int64_t>(std::floor(cycles_ + kRounding));
        const bool tick = cycle > cycle_;   // a small step back while following the host isn't a new cycle
        if (tick) {
            cycle_ = cycle;
            open_ = true;
        }
        const bool gate = open_ && cycles_ - static_cast<double>(cycle_) < 0.5;
        cycles_ += step_;
        return {gate, tick};
    }

    /// The song's own number of the current cycle, 0 or more; -1 while not locked to the song.
    int number() const { return locked_ && cycle_ >= 0 ? static_cast<int>(cycle_ % (48 * 1024)) : -1; }

private:
    static constexpr double kRounding = 1e-6;   // of a cycle: the host's position isn't exact

    double cycles_ = 0.0;   // at the next sample
    double step_ = 0.0;     // cycles per sample
    int64_t cycle_ = -1;
    bool open_ = false;
    bool locked_ = false;
};

} // namespace beads_plugin
