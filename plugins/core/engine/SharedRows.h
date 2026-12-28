// SPDX-License-Identifier: MIT
//
// The parameter rows of the features that the engine kit gives every plug-in (Random Mod, the
// ADSR, the LFO phase, Key/Fixed / Note Base, pitch-bend range, the jacks, the output pair), written once. A plug-in's
// table lists them like its own rows, with its own engine roles:
//
//     lab::params::concat(std::array{P{...}, P{...}},          // the plug-in's own rows
//                         lab::mi::rows::randomMod({kRoleWander, ...}),
//                         lab::mi::rows::envelope({kRoleEnvAttack, ...}), ...)
//
// Changing a row here changes it in every plug-in: the parameter export check (tests/param_tables)
// shows each table it touches.

#pragma once

#include "engine/Modulation.h"
#include "engine/Wander.h"

#include "params/ParamTable.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace lab::mi {

namespace rows {

using lab::params::Display;
using lab::params::ParamSpec;
using lab::params::Scale;

/// Random Mod (spec v1.1 "Wander"; labels owner, 2026-12-19): amount, clock, division, rate, steps.
struct RandomModRoles
{
    int32_t amount, clock, division, rate, steps;
};
constexpr std::array<ParamSpec, 5> randomMod(RandomModRoles r)
{
    return {{
        {"Random Mod", "Random Mod", "%", Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, r.amount},
        {"Rnd Clock", "Rnd Clock", "", Scale::Linear, Display::List, 0, 2, 0, 2, kWanderClockNames, r.clock},
        {"Rnd Div", "Rnd Div", "", Scale::Linear, Display::List, 0, 16, 3, 16, kWanderDivisionNames, r.division},
        {"Rnd Rate", "Rnd Rate", "Hz", Scale::Exponential, Display::HertzFine, 0.02, 20, 0.5, 0, nullptr, r.rate},
        {"Rnd Steps", "Rnd Steps", "", Scale::Linear, Display::Percent, 0, 1, 0.2, 0, nullptr, r.steps},
    }};
}

/// The ADSR (spec v1.4): 2 ms, 200 ms, 70 %, 300 ms by default.
struct EnvelopeRoles
{
    int32_t attack, decay, sustain, release;
};
constexpr std::array<ParamSpec, 4> envelope(EnvelopeRoles r)
{
    return {{
        {"Env Attack", "Env Attack", "", Scale::Exponential, Display::Time, 0.0005, 10, 0.002, 0, nullptr, r.attack},
        {"Env Decay", "Env Decay", "", Scale::Exponential, Display::Time, 0.005, 10, 0.2, 0, nullptr, r.decay},
        {"Env Sus", "Env Sus", "%", Scale::Linear, Display::Percent, 0, 1, 0.7, 0, nullptr, r.sustain},
        {"Env Rel", "Env Rel", "", Scale::Exponential, Display::Time, 0.005, 10, 0.3, 0, nullptr, r.release},
    }};
}

/// One jack (spec v1.4): Src, Amt, Shape, Rate. `titles` in that order (each at most 10
/// characters, the device's label width); the roles are srcRole .. srcRole + 3 in the same order
/// (the engines' JackField order). `sources` has sourceCount names (8, or 9 with Follower).
template <size_t SourceCount>
constexpr std::array<ParamSpec, 4> jack(const char *const (&titles)[4], const char *const (&sources)[SourceCount],
                                        int32_t srcRole)
{
    constexpr int32_t maxSrc = static_cast<int32_t>(SourceCount) - 1;
    return {{
        {titles[0], titles[0], "", Scale::Linear, Display::List, 0, maxSrc, 0, maxSrc, sources, srcRole},
        {titles[1], titles[1], "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, srcRole + 1},
        {titles[2], titles[2], "", Scale::Linear, Display::List, 0, 6, 0, 6, kShapeNames, srcRole + 2},
        {titles[3], titles[3], "", Scale::Linear, Display::Number, 0, 1, rateKnobForDivision(3), 0, nullptr, srcRole + 3,
         nullptr, formatRate},
    }};
}

/// LFO Phase (spec v1.4): Free, or restart on every note.
constexpr std::array<ParamSpec, 1> lfoPhase(int32_t role)
{
    return {{{"LFO Phase", "LFO Phase", "", Scale::Linear, Display::List, 0, 1, 0, 1, kLfoPhaseNames, role}}};
}

/// Key/Fixed (0 = Key, 1..73 = a fixed C0..C6) and Note Base (the MIDI note of pad 1), spec v1.4.
/// `pitchTitle`: Clowns calls it "V/Oct". Never "Pitch": that is the transpose knob of Beans and Clowns (docs/STANDARDS.md).
constexpr std::array<ParamSpec, 2> pitchAndNoteBase(int32_t pitchRole, int32_t noteBaseRole, const char *pitchTitle = "Key/Fixed")
{
    return {{
        {pitchTitle, pitchTitle, "", Scale::Linear, Display::Integer, 0, 73, 0, 73, nullptr, pitchRole, nullptr, formatPitch},
        {"Note Base", "Note Base", "", Scale::Linear, Display::Integer, 0, 127, 48, 127, nullptr, noteBaseRole, nullptr,
         formatNotePlain},
    }};
}

/// Pitch-bend range in semitones, 0..24, default 2.
constexpr std::array<ParamSpec, 1> bendRange(int32_t role)
{
    return {{{"Bend", "Bend", "st", Scale::Linear, Display::Integer, 0, 24, 2, 24, nullptr, role}}};
}

/// Two different outputs (engine/OutputPair.h; owner, 2026-12-21): the "A > B" knob, 0-100 %, named
/// for the module's own outputs ("Out > Aux", "Odd > Even"), and Spread, -100 % to +100 %. The
/// defaults are the plug-in's: whatever reproduces its sound before these knobs existed.
constexpr ParamSpec outputBalance(const char *title, double defaultValue, int32_t role)
{
    return {title, title, "%", Scale::Linear, Display::Percent, 0, 1, defaultValue, 0, nullptr, role};
}
constexpr std::array<ParamSpec, 1> spread(double defaultValue, int32_t role)
{
    return {{{"Spread", "Spread", "%", Scale::Linear, Display::Percent, -1, 1, defaultValue, 0, nullptr, role}}};
}

} // namespace rows

} // namespace lab::mi
