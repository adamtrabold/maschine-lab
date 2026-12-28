// SPDX-License-Identifier: MIT
//
// Patching (docs/PLATES-AND-FRINGS.md, "Jacks", "ADSR", "Note source"; archive/design/modulation.md A):
// a jack per real CV input of the module, with its own source, amount, LFO shape and LFO rate;
// a built-in ADSR; Note as a source; the FX's input follower.
//
// Everything here runs at control rate (once per DSP block, 12 or 24 samples at 48 kHz), per voice
// where the plug-in has voices. No allocation anywhere.

#pragma once

#include "engine/Wander.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace lab::mi {

// ---- Sources ---------------------------------------------------------------------------------

/// A jack's Src. Slot 0 is "nothing patched": shown as "Env" on Plates Timbre/Morph/FM (the
/// internal envelope does the moving, as on the module with the jack unpatched) and "Off" elsewhere.
enum ModSource : int32_t {
    kSrcUnpatched = 0,
    kSrcAdsr,
    kSrcLfo,
    kSrcNote,
    kSrcStrip,
    kSrcBend,
    kSrcVelocity,
    kSrcPressure,
    kSrcFollower,   // Frings FX only
    kNumSources
};
inline constexpr const char *kSrcNamesEnv[8] = {"Env", "ADSR", "LFO", "Note", "Strip", "Bend", "Velocity", "Pressure"};
inline constexpr const char *kSrcNamesOff[8] = {"Off", "ADSR", "LFO", "Note", "Strip", "Bend", "Velocity", "Pressure"};
inline constexpr const char *kSrcNamesFx[9] = {"Off", "ADSR", "LFO", "Note", "Strip", "Bend", "Velocity", "Pressure", "Follower"};

enum LfoShape : int32_t { kShapeSine, kShapeTriangle, kShapeSawUp, kShapeSawDown, kShapeSquare, kShapeRandom, kShapeSampleHold };
inline constexpr const char *kShapeNames[7] = {"Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Random", "S&H"};
inline constexpr const char *kLfoPhaseNames[2] = {"Free", "Note"};

/// The four knobs of a jack, as plain values.
struct JackSettings
{
    int src = kSrcUnpatched;
    float amt = 0.f;     // -1..1
    int shape = kShapeSine;
    float rate = 0.f;    // the Rate knob, 0..1
};

// ---- Rate knob: left half = 17 synced divisions, right half = 0.02..20 Hz -----------------------

struct Rate
{
    bool synced;
    int division;   // kWanderDivisions index, when synced
    double hz;      // when free
};
inline Rate decodeRate(double knob)
{
    knob = std::clamp(knob, 0.0, 1.0);
    if (knob < 0.5)
        return {true, std::min(16, static_cast<int>(knob * 34.0)), 0.0};
    return {false, 0, 0.02 * std::pow(1000.0, (knob - 0.5) * 2.0)};
}
/// The knob value at the middle of a division's step (defaults: 1 bar = 3, 1/4 = 8).
constexpr double rateKnobForDivision(int division) { return (division + 0.5) / 34.0; }
inline void formatRate(double knob, char *text, size_t size)
{
    const Rate r = decodeRate(knob);
    if (r.synced)
        snprintf(text, size, "%s", kWanderDivisionNames[r.division]);
    else
        snprintf(text, size, "%.2f Hz", r.hz);
}

inline void formatNoteName(int note, char *text, size_t size)
{
    static constexpr const char *names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    note = std::clamp(note, 0, 127);
    snprintf(text, size, "%s%d", names[note % 12], note / 12 - 1);
}
/// Pitch knob: 0 = Key, 1..73 = a fixed note C0..C6 (MIDI 12..84).
constexpr int kPitchFixedLowest = 12;
inline void formatPitch(double plain, char *text, size_t size)
{
    const int step = static_cast<int>(std::lround(plain));
    if (step <= 0)
        snprintf(text, size, "Key");
    else
        formatNoteName(kPitchFixedLowest - 1 + step, text, size);
}
inline void formatNotePlain(double plain, char *text, size_t size) { formatNoteName(static_cast<int>(std::lround(plain)), text, size); }

// ---- ADSR ------------------------------------------------------------------------------------

/// Attack: a straight rise from the current level to 1 in Attack seconds. Decay and Release:
/// exponential, reaching 99 % of the way (to Sustain, to 0) in Decay / Release seconds. A new
/// gate starts the attack again from the current level. One-shot (Frings FX hits without MIDI):
/// Attack, then Decay for its time, then Release; Sustain is skipped.
class Adsr
{
public:
    void reset() { *this = Adsr(); }
    void gateOn() { stage_ = kAttack; oneShot_ = false; }
    void gateOff()
    {
        if (stage_ != kIdle)
            stage_ = kRelease;
    }
    void trigger()   // one-shot
    {
        stage_ = kAttack;
        oneShot_ = true;
        timer_ = 0.f;
    }
    float process(float dt, float attack, float decay, float sustain, float release)
    {
        switch (stage_) {
        case kIdle: level_ = 0.f; break;
        case kAttack:
            level_ += attack > 0.f ? dt / attack : 1.f;
            if (level_ >= 1.f) {
                level_ = 1.f;
                stage_ = kDecay;
                timer_ = 0.f;
            }
            break;
        case kDecay:
            level_ += (sustain - level_) * coefficient(dt, decay);
            timer_ += dt;
            if (oneShot_ && timer_ >= decay)
                stage_ = kRelease;
            break;
        case kRelease:
            level_ -= level_ * coefficient(dt, release);
            if (level_ < 1e-5f) {
                level_ = 0.f;
                stage_ = kIdle;
            }
            break;
        }
        return level_;
    }
    float level() const { return level_; }
    bool active() const { return stage_ != kIdle; }

private:
    static float coefficient(float dt, float seconds) { return seconds > 0.f ? 1.f - std::exp(-4.6f * dt / seconds) : 1.f; }
    enum Stage { kIdle, kAttack, kDecay, kRelease };
    Stage stage_ = kIdle;
    bool oneShot_ = false;
    float level_ = 0.f;
    float timer_ = 0.f;
};

// ---- LFO ---------------------------------------------------------------------------------------

/// A jack's shared clock (LFO Phase Free): one per jack, shared by all voices. Synced rates use the
/// same clock rules as Random Mod (lock to song position; tempo when stopped; 120 BPM fallback).
class LfoClock
{
public:
    void reset() { clock_.reset(); }
    void beginHostBlock(const Transport &transport, double rateKnob)
    {
        transport_ = transport;
        rate_ = decodeRate(rateKnob);
        clock_.beginHostBlock(transport, rate_.synced ? kWanderTempo : kWanderFree, rate_.division);
    }
    /// Advances one DSP block; true on a new cycle.
    bool advance(double blockSeconds) { return clock_.advance(blockSeconds, rate_.hz); }
    float phase() const { return clock_.phase(); }
    /// Cycles per second (for per-voice phases in LFO Phase Note).
    double hz() const
    {
        if (!rate_.synced)
            return rate_.hz;
        const double tempo = transport_.tempoValid && transport_.tempo > 0.0 ? transport_.tempo : WanderClock::kFallbackTempo;
        return tempo / 60.0 / clock_.divisionQuarters();
    }

private:
    WanderClock clock_;
    Transport transport_;
    Rate rate_{true, 3, 0.0};
};

/// The LFO as seen by one voice (or by the whole plug-in on Frings): its own phase for LFO Phase
/// Note, and its own random values for the Random and S&H shapes.
class LfoVoice
{
public:
    void reset()
    {
        note_ = WanderNotePhase();
        random_.reset();
        value_ = 0.f;
    }
    void restart() { note_.restart(); }   // LFO Phase Note: on every note-on / strum

    /// Once per DSP block. `sharedTick`/`sharedPhase`: the jack's LfoClock (Phase Free).
    float process(int shape, bool phaseNote, bool sharedTick, float sharedPhase, double hz, double blockSeconds,
                  WanderRandom &random)
    {
        bool tick = sharedTick;
        float phase = sharedPhase;
        const bool noteTick = note_.advance(blockSeconds, hz);
        if (phaseNote) {
            tick = noteTick;
            phase = note_.phase();
        }
        switch (shape) {
        case kShapeSine: value_ = std::sin(6.2831853f * phase); break;
        case kShapeTriangle: value_ = phase < 0.5f ? 4.f * phase - 1.f : 3.f - 4.f * phase; break;
        case kShapeSawUp: value_ = 2.f * phase - 1.f; break;
        case kShapeSawDown: value_ = 1.f - 2.f * phase; break;
        case kShapeSquare: value_ = phase < 0.5f ? 1.f : -1.f; break;
        case kShapeRandom: value_ = random_.process(tick, random, 0.2f, phase); break;   // like Random Mod at Steps 20 %
        case kShapeSampleHold: value_ = random_.process(tick, random, 1.0f, phase); break;
        default: value_ = 0.f; break;
        }
        return value_;
    }
    float value() const { return value_; }

private:
    WanderNotePhase note_;
    WanderStream random_;
    float value_ = 0.f;
};

// ---- Follower (Frings FX) ----------------------------------------------------------------------

/// The input's level: 5 ms rise, 150 ms fall, on the absolute value; 0 dBFS = 1. kRate: of `in`.
template <int kRate>
class FollowerAt
{
public:
    void reset() { level_ = 0.f; }
    void process(const float *in, int size)
    {
        static const float rise = 1.f - std::exp(-1.f / (0.005f * kRate));
        static const float fall = 1.f - std::exp(-1.f / (0.150f * kRate));
        for (int i = 0; i < size; ++i) {
            const float x = std::fabs(in[i]);
            level_ += (x - level_) * (x > level_ ? rise : fall);
        }
    }
    float level() const { return std::min(level_, 1.f); }

private:
    float level_ = 0.f;
};
using Follower = FollowerAt<48000>;

// ---- Note source ---------------------------------------------------------------------------------

/// Continuous inputs: pads 1..16 spread from 0 to 1. value = (note - base) / 15, kept in 0..1.
inline float noteContinuous(float note, float base) { return std::clamp((note - base) / 15.f, 0.f, 1.f); }
/// Stepped inputs: whole steps, 1 per note at Amt 100 %, 1 per 2 notes at 50 %; negative = down.
/// Rounded towards 0 (Review 3, finding 3), so +Amt and -Amt step at the same pads.
inline float noteSteps(float note, float base, float amt)
{
    const float x = (note - base) * amt;
    return x < 0.f ? -std::floor(-x + 1e-4f) : std::floor(x + 1e-4f);
}

/// The value a jack's source gives, before the jack's amount and the input's scale. Sources that
/// depend on the input (Note) are handled by the caller; this returns 0 for them.
struct SourceValues
{
    float adsr = 0.f, lfo = 0.f, strip = 0.f, bend = 0.f, velocity = 0.f, pressure = 0.f, follower = 0.f;
    float of(int src) const
    {
        switch (src) {
        case kSrcAdsr: return adsr;
        case kSrcLfo: return lfo;
        case kSrcStrip: return strip;
        case kSrcBend: return bend;
        case kSrcVelocity: return velocity;
        case kSrcPressure: return pressure;
        case kSrcFollower: return follower;
        default: return 0.f;
        }
    }
};

} // namespace lab::mi
