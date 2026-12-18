// SPDX-License-Identifier: MIT
//
// Wander (design/params-spec.md v1.1): random movement like a Marbles output, a new random value
// every clock tick, stepped or glided, added to a few knobs. At amount 0 the plug-ins add nothing
// (they skip it), so the sound is bit-identical to no Wander.
//
//  - WanderClock: the shared clock. Tempo (locked to the host's song position), Free (W Rate),
//    or the phase for Note mode. Advanced once per DSP block (12 or 24 samples at 48 kHz).
//  - WanderStream: one random value stream, shaped by Marbles' own LagProcessor
//    (third_party/eurorack/marbles/random/lag_processor.cc, unmodified) with
//    smoothness = 1 - W Steps: the left half of Marbles' STEPS knob, as the spec asks.
//    Values: the average of two uniform draws, centred, scaled to -1..1 (triangular).
//
// Tempo sync: at the start of every host block the clock takes the host's song position
// (ProcessContext::projectTimeMusic, quarter notes) / division length as its position in cycles,
// so ticks land on the bar grid and follow locates and loops. Between host blocks it advances at
// the tempo. Transport stopped with tempo: runs on at the tempo on its own phase. Tempo without
// song position: the same, never locked. No tempo: 120 BPM. A tick is a change of the whole-cycle
// count, so a jump also gives a new value; the transport starting gives one too.

#pragma once

#include "marbles/random/lag_processor.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace lab::mi {

enum WanderClockMode { kWanderTempo = 0, kWanderFree = 1, kWanderNote = 2 };

/// W Div, slowest first, in bars (b) or quarter notes (q). Spec v1.1 list of 17.
struct WanderDivision
{
    double length;
    bool bars;
};
inline constexpr WanderDivision kWanderDivisions[17] = {
    {8, true}, {4, true}, {2, true}, {1, true},            // 8 bars .. 1 bar
    {3, false}, {2, false}, {4.0 / 3.0, false},             // 1/2 dot, 1/2, 1/2 trip
    {1.5, false}, {1, false}, {2.0 / 3.0, false},           // 1/4 dot, 1/4, 1/4 trip
    {0.75, false}, {0.5, false}, {1.0 / 3.0, false},        // 1/8 dot, 1/8, 1/8 trip
    {0.375, false}, {0.25, false}, {1.0 / 6.0, false},      // 1/16 dot, 1/16, 1/16 trip
    {0.125, false},                                         // 1/32
};
inline constexpr const char *kWanderDivisionNames[17] = {
    "8 bars", "4 bars", "2 bars", "1 bar", "1/2 dot", "1/2", "1/2 trip", "1/4 dot", "1/4",
    "1/4 trip", "1/8 dot", "1/8", "1/8 trip", "1/16 dot", "1/16", "1/16 trip", "1/32",
};
inline constexpr const char *kWanderClockNames[3] = {"Tempo", "Free", "Note"};

/// What the host told us about its transport, for one host block.
struct Transport
{
    bool tempoValid = false;
    double tempo = 120.0;          // BPM
    bool playing = false;
    bool positionValid = false;
    double ppq = 0.0;              // song position in quarter notes at the block's first sample
    double barQuarters = 4.0;      // from the time signature, 4 if unknown
};

class WanderClock
{
public:
    static constexpr double kFallbackTempo = 120.0;

    void reset()
    {
        cycles_ = 0.0;
        index_ = 0;
        heldBack_ = false;
        pendingTick_ = true;   // a first value right away
        wasPlaying_ = false;
    }

    /// At the start of each host block, before its DSP blocks.
    void beginHostBlock(const Transport &transport, int mode, int division)
    {
        transport_ = transport;
        mode_ = mode;
        division_ = division < 0 ? 0 : (division > 16 ? 16 : division);
        const bool locked = mode == kWanderTempo && transport.tempoValid && transport.playing && transport.positionValid;
        if (mode == kWanderTempo && transport.playing && !wasPlaying_)
            pendingTick_ = true;   // the transport started
        wasPlaying_ = transport.playing;
        if (locked) {
            const double target = transport.ppq / divisionQuarters();
            const double tempo = transport.tempo;
            // Small drift between our block clock and the host's position: follow it, but never
            // step back across a cycle boundary already passed (that would tick twice).
            const double tolerance = 0.02 * tempo / 60.0 / divisionQuarters();   // 20 ms
            if (std::fabs(target - cycles_) < tolerance && std::floor(target) < static_cast<double>(index_))
            {
                cycles_ = target;   // index_ kept: no tick now, none when it crosses again
                heldBack_ = true;
            }
            else
                setCycles(target);  // in step, or a locate/loop: a new value if the cycle changed
        }
    }

    /// Length of the current division in quarter notes.
    double divisionQuarters() const
    {
        const WanderDivision &d = kWanderDivisions[division_];
        return d.bars ? d.length * transport_.barQuarters : d.length;
    }

    /// Advances by one DSP block. Returns true on a tick (a new random value is due). `rateHz` is
    /// W Rate, used in Free mode.
    bool advance(double blockSeconds, double rateHz)
    {
        if (mode_ == kWanderTempo) {
            const double tempo = transport_.tempoValid && transport_.tempo > 0.0 ? transport_.tempo : kFallbackTempo;
            setCycles(cycles_ + blockSeconds * tempo / 60.0 / divisionQuarters());
        } else {
            setCycles(cycles_ + blockSeconds * rateHz);
        }
        const bool tick = pendingTick_;
        pendingTick_ = false;
        return tick;
    }

    /// Phase within the current cycle, 0..1.
    float phase() const { return static_cast<float>(cycles_ - std::floor(cycles_)); }
    double cycles() const { return cycles_; }

private:
    void setCycles(double cycles)
    {
        cycles_ = cycles;
        const int64_t index = static_cast<int64_t>(std::floor(cycles));
        if (index != index_ && !(index == index_ - 1 && heldBack_)) {
            pendingTick_ = true;
            index_ = index;
        }
        heldBack_ = index < index_;
    }

    Transport transport_;
    int mode_ = kWanderTempo;
    int division_ = 3;
    double cycles_ = 0.0;
    int64_t index_ = 0;
    bool heldBack_ = false;   // cycles_ sits just before index_ after a small resync
    bool pendingTick_ = true;
    bool wasPlaying_ = false;
};

/// A phase of its own for Note mode: restarts at 0 on each note, then runs at W Rate.
class WanderNotePhase
{
public:
    void restart()
    {
        phase_ = 0.0;
        pendingTick_ = true;
    }
    bool advance(double blockSeconds, double rateHz)
    {
        phase_ += blockSeconds * rateHz;
        if (phase_ >= 1.0) {
            phase_ -= std::floor(phase_);
            pendingTick_ = true;
        }
        const bool tick = pendingTick_;
        pendingTick_ = false;
        return tick;
    }
    float phase() const { return static_cast<float>(phase_); }

private:
    double phase_ = 0.0;
    bool pendingTick_ = false;
};

/// Small fast random generator, one per plug-in instance (not stmlib's shared static one).
class WanderRandom
{
public:
    explicit WanderRandom(uint32_t seed) : state_(seed ? seed : 0x9E3779B9u) {}
    float uniform()   // 0..1
    {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        state_ ^= state_ << 5;
        return static_cast<float>(state_ >> 8) * (1.0f / 16777216.0f);
    }
    /// The average of two draws, centred and scaled to -1..1.
    float centred() { return uniform() + uniform() - 1.0f; }

private:
    uint32_t state_;
};

/// One stream of values in -1..1.
class WanderStream
{
public:
    WanderStream() { lag_.Init(); }
    void reset()
    {
        lag_.Init();
        value_ = output_ = 0.f;
    }
    /// Once per DSP block. `tick`: draw a new value first. `steps`: W Steps 0..1.
    float process(bool tick, WanderRandom &random, float steps, float phase)
    {
        if (tick) {
            lag_.ResetRamp();
            value_ = random.centred();
        }
        output_ = lag_.Process(value_, 1.0f - steps, phase);
        return output_;
    }
    float output() const { return output_; }

private:
    marbles::LagProcessor lag_;
    float value_ = 0.f, output_ = 0.f;
};

/// A per-instance seed: different at every load (the spec: a new sequence at every load).
/// TEST ONLY: if the environment variable LAB_TEST_WANDER_SEED is set (tests/plugin_checks.sh
/// sets it), every instance uses that seed, so renders are repeatable. Read once per instance,
/// in the constructor (not on the audio thread). Maschine+ never sets it.
inline uint32_t wanderSeed(const void *instance)
{
    if (const char *fixed = std::getenv("LAB_TEST_WANDER_SEED"))
        return static_cast<uint32_t>(std::strtoul(fixed, nullptr, 10));
    static uint32_t counter = 0x12345u;
    counter = counter * 1664525u + 1013904223u;
    const auto address = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(instance) >> 4);
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    return counter ^ address ^ static_cast<uint32_t>(now.tv_nsec) ^ static_cast<uint32_t>(now.tv_sec << 20);
}

/// W Steps display: "Smooth" at 0 %, "Steps" at 100 %, the percentage between.
inline void formatWanderSteps(double plain, char *text, size_t size)
{
    if (plain <= 0.0005)
        snprintf(text, size, "Smooth");
    else if (plain >= 0.9995)
        snprintf(text, size, "Steps");
    else
        snprintf(text, size, "%.0f %%", plain * 100.0);
}

/// Reads a VST3 ProcessContext into a Transport.
template <typename Context>
Transport transportFrom(const Context *context)
{
    Transport t;
    if (!context)
        return t;
    t.tempoValid = (context->state & Context::kTempoValid) != 0 && context->tempo > 0.0;
    if (t.tempoValid)
        t.tempo = context->tempo;
    t.playing = (context->state & Context::kPlaying) != 0;
    t.positionValid = (context->state & Context::kProjectTimeMusicValid) != 0;
    t.ppq = context->projectTimeMusic;
    if ((context->state & Context::kTimeSigValid) != 0 && context->timeSigNumerator > 0 && context->timeSigDenominator > 0)
        t.barQuarters = 4.0 * context->timeSigNumerator / context->timeSigDenominator;
    return t;
}

} // namespace lab::mi
