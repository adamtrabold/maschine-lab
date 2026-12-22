// SPDX-License-Identifier: MIT
//
// The parameter tables of Beans FX and Beans: design/beads/spec.md v1, rows in the spec's order, which is
// also the order of the knob pages. The two share their positions wherever the control is the same.
// Row index = VST3 parameter ID = what saved projects refer to: append rows, never reorder.

#pragma once

#include "BeadsConfig.h"

#include "engine/SharedRows.h"
#include "params/FormatName.h"
#include "params/ParamTable.h"
#include "params/PluginInfo.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <type_traits>

namespace beads_plugin {

using lab::params::Display;
using lab::params::Scale;
using P = lab::params::ParamSpec;
namespace rows = lab::mi::rows;

#ifndef LAB_PAGE1_PATCH
#define LAB_PAGE1_PATCH 0   // the page-1 fallback: build with -DLAB_PAGE1_PATCH=ON
#endif

inline constexpr const char *kOffOnNames[2] = {"Off", "On"};
inline constexpr const char *kQualityNames[4] = {"Dirty Tape", "Clean Tape", "Vintage", "Digital"};
inline constexpr const char *kBankNames[12] = {"Sine",    "Tri Stack",  "Drawbars", "Tri-Saw", "Burst", "Formant",
                                               "Digi Metal", "Braids", "FM 1",     "FM 2",    "FM 3",  "FM 4"};
inline constexpr const char *kGateNames[3] = {"Off", "Notes", "Clock"};
inline constexpr const char *kFxAssignNames[3] = {"Feedback", "Dry/Wet", "Reverb"};
inline constexpr const char *kAssignNames[3] = {"Bank", "Dry/Wet", "Reverb"};
// Source list A: with nothing patched, the module's own randomness runs. List B is the shared one.
inline constexpr const char *kSrcNamesRandom[9] = {"Random", "ADSR", "LFO", "Note", "Strip", "Bend", "Velocity", "Pressure", "Follower"};

// ---- Texts worked out from the knob ----

/// The four sections of the DENSITY knob, as distance from its silent middle.
inline void formatDensity(double plain, char *text, size_t size)
{
    if (plain >= 0.48 && plain <= 0.52)
        snprintf(text, size, "Middle");
    else
        snprintf(text, size, "%s %.0f%%", plain < 0.5 ? "Even" : "Random", std::fabs(plain - 0.5) * 200.0);
}

/// The grain's length and direction (dsp/granular_player.h ComputeGrainDuration).
inline void formatGrain(double plain, char *text, size_t size)
{
    const bool reverse = plain < 1.0 / 3.0;
    const double x = 3.0 * plain;
    const double shortness = std::fmin(1.0, 1.025 * (reverse ? x * (2.0 - x) : 1.0 - 1.5 * (plain - 1.0 / 3.0)));
    const double seconds = 4.0 * std::exp2(-9.0 * shortness);
    if (seconds < 0.9995)
        snprintf(text, size, "%s%.0f ms", reverse ? "Rev " : "", seconds * 1000.0);
    else
        snprintf(text, size, "%s%.1f s", reverse ? "Rev " : "", seconds);
}
inline void formatGrainOrDelay(double plain, char *text, size_t size)
{
    if (plain > 0.99)
        snprintf(text, size, "Delay");
    else
        formatGrain(plain, text, size);
}

/// The row holds the knob's travel; the module's curve makes semitones of it.
inline void formatPitchTravel(double plain, char *text, size_t size)
{
    const float semitones = pitchLaw(static_cast<float>(plain));
    snprintf(text, size, "%+.1f st", semitones == 0.f ? 0.0 : static_cast<double>(semitones));
}

inline void formatInputGain(double plain, char *text, size_t size)
{
    const int db = static_cast<int>(std::lround(plain));
    if (db < 0)
        snprintf(text, size, "Auto");
    else
        snprintf(text, size, db > 0 ? "+%d dB" : "%d dB", db);
}

/// For the exported tables: the names of the functions above, and of the shared ones used here.
inline constexpr lab::params::FormatName kFormatNames[] = {
    {lab::mi::formatRate, "rate"},   {lab::mi::formatPitch, "pitch"},      {lab::mi::formatNotePlain, "note"},
    {formatDensity, "density"},      {formatGrain, "grain"},               {formatGrainOrDelay, "grain-delay"},
    {formatPitchTravel, "pitch-travel"}, {formatInputGain, "input-gain"},
};

// ---- Rows ----

constexpr P percent(const char *title, double value, int32_t role)
{
    return {title, title, "%", Scale::Linear, Display::Percent, 0, 1, value, 0, nullptr, role};
}
constexpr P amount(const char *title, int32_t role)
{
    return {title, title, "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, role};
}
template <size_t N>
constexpr P list(const char *title, const char *const (&names)[N], int32_t value, int32_t role)
{
    constexpr int32_t last = static_cast<int32_t>(N) - 1;
    return {title, title, "", Scale::Linear, Display::List, 0, last, static_cast<double>(value), last, names, role};
}
constexpr P source(const char *title, const char *const *names, bool effect, int32_t role)
{
    const int32_t last = effect ? 8 : 7;   // Follower is the effect's
    return {title, title, "", Scale::Linear, Display::List, 0, static_cast<double>(last), 0, last, names, role};
}
constexpr P rate(const char *title, int division, int32_t role)
{
    return {title, title, "", Scale::Linear, Display::Number, 0, 1, lab::mi::rateKnobForDivision(division), 0, nullptr, role,
            nullptr, lab::mi::formatRate};
}
constexpr P noteBase()
{
    return {"Note Base", "Note Base", "", Scale::Linear, Display::Integer, 0, 127, 48, 127, nullptr, kRoleNoteBase, nullptr,
            lab::mi::formatNotePlain};
}

inline const char *const *patchNames(bool effect)
{
    static const char *names[kNumPatchPresets];
    static const char *fxNames[kNumFxPatchPresets];
    for (int i = 0; i < kNumPatchPresets; ++i)
        names[i] = kPatchPresets[i].name;
    for (int i = 0; i < kNumFxPatchPresets; ++i)
        fxNames[i] = kFxPatchPresets[i].name;
    return effect ? fxNames : names;
}

// The IDs that code outside the tables refers to. The same in both plug-ins.
constexpr uint32_t kParamShape = 3, kParamFreeze = 5, kParamPatch = 47;
constexpr int kNumParams = LAB_PAGE1_PATCH ? 48 : 47;

/// Pages 1 to 3, from where the two tables are alike.
constexpr auto gatesAndEnvelope(int seedSource)
{
    return lab::params::concat(
        std::array{
            list("Seed Src", kGateNames, seedSource, kRoleSeedSrc),   // 16
            rate("Seed Rate", 14, kRoleSeedRate),                     // 1/16
            list("Frz Src", kGateNames, kGateOff, kRoleFrzSrc),
            rate("Frz Rate", 3, kRoleFrzRate),                        // 1 bar
        },
        rows::envelope({kRoleEnvAttack, kRoleEnvDecay, kRoleEnvSustain, kRoleEnvRelease}));   // 20-23
}

/// Pages 4 and 5, and the first three of page 6.
constexpr auto jackRows(const char *const (&time)[3], bool effect)
{
    const auto src = [](int jack) { return jackRole(jack, kJackSrc); };
    const auto lfo = [](int jack) { return jackRole(jack, kJackLfo); };
    const auto rt = [](int jack) { return jackRole(jack, kJackRate); };
    return lab::params::concat(
        std::array{
            source(time[0], kSrcNamesRandom, effect, src(kJackTime)),   // 24
            list(time[1], lab::mi::kShapeNames, 0, lfo(kJackTime)),
            rate(time[2], 3, rt(kJackTime)),
            noteBase(),
            source("Size Src", kSrcNamesRandom, effect, src(kJackSize)),
            list("Size LFO", lab::mi::kShapeNames, 0, lfo(kJackSize)),
            rate("Size Rate", 3, rt(kJackSize)),
        },
        rows::lfoPhase(kRoleLfoPhase),   // 31
        std::array{
            source("Dens Src", lab::mi::kSrcNamesFx, effect, src(kJackDensity)),
            amount("Dens Amt", kRoleDensityAmt),
            list("Dens LFO", lab::mi::kShapeNames, 0, lfo(kJackDensity)),
            rate("Dens Rate", 3, rt(kJackDensity)),
            source("Assign Src", lab::mi::kSrcNamesFx, effect, src(kJackAssign)),
            amount("Assign Amt", kRoleAssignAmt),
            list("Assign LFO", lab::mi::kShapeNames, 0, lfo(kJackAssign)),
            rate("Assign Rt", 3, rt(kJackAssign)),
            source("Shape Src", kSrcNamesRandom, effect, src(kJackShape)),   // 40
            list("Shape LFO", lab::mi::kShapeNames, 0, lfo(kJackShape)),
            rate("Shape Rate", 3, rt(kJackShape)),
        });
}

constexpr P kDensityRow = {"Density", "Density", "", Scale::Linear, Display::Percent, 0, 1, 0.8, 0, nullptr, kRoleDensity,
                           nullptr, formatDensity};
constexpr P kPitchRow = {"Pitch", "Pitch", "st", Scale::Linear, Display::Number, -1, 1, 0, 0, nullptr, kRolePitch, nullptr,
                         formatPitchTravel};
constexpr P sizeRow(bool effect)
{
    return {"Size", "Size", "", Scale::Linear, Display::Percent, 0, 1, 0.75, 0, nullptr, kRoleSize, nullptr,
            effect ? formatGrainOrDelay : formatGrain};
}

inline const auto kEffectParams = lab::params::concat(
    std::array{
        // 0-7, page 1
        kDensityRow,
        percent("Time", 0.1, kRoleTime),
        sizeRow(true),
        percent("Shape", 0.5, kRoleShape),
        kPitchRow,
        list("Freeze", kOffOnNames, 0, kRoleFreeze),
        percent("Feedback", 0, kRoleFeedback),
        percent("Dry/Wet", 0.5, kRoleDryWet),
        // 8-15, page 2
        list("Seed Latch", kOffOnNames, 1, kRoleSeedLatch),
        amount("Time Amt", kRoleTimeAmt),
        amount("Size Amt", kRoleSizeAmt),
        amount("Shape Amt", kRoleShapeAmt),
        amount("Pitch Amt", kRolePitchAmt),
        list("Quality", kQualityNames, 3, kRoleQuality),
        P{"Input Gain", "Input Gain", "dB", Scale::Linear, Display::Integer, -1, 32, 0, 33, nullptr, kRoleInputGain, nullptr,
          formatInputGain},
        percent("Reverb", 0, kRoleReverb),
    },
    gatesAndEnvelope(kGateOff),                              // 16-23, page 3
    jackRows({"Time Src", "Time LFO", "Time Rate"}, true),   // 24-42, pages 4-6
    std::array{
        list("Assign To", kFxAssignNames, 0, kRoleAssignTo),   // 43
        source("Pitch Src", kSrcNamesRandom, true, jackRole(kJackPitch, kJackSrc)),
        list("Pitch LFO", lab::mi::kShapeNames, 0, jackRole(kJackPitch, kJackLfo)),
        rate("Pitch Rate", 3, jackRole(kJackPitch, kJackRate)),   // 46
    }
#if LAB_PAGE1_PATCH
    , std::array{P{"Patch", "Patch", "", Scale::Linear, Display::List, 0, kNumFxPatchPresets - 1, 0, kNumFxPatchPresets - 1,
                   patchNames(true), kRolePatch}}
#endif
);

inline const auto kInstrumentParams = lab::params::concat(
    std::array{
        // 0-7, page 1
        kDensityRow,
        percent("Wave", 0.25, kRoleTime),
        sizeRow(false),
        percent("Shape", 0.5, kRoleShape),
        kPitchRow,
        list("Freeze", kOffOnNames, 0, kRoleFreeze),
        list("Bank", kBankNames, 0, kRoleBank),
        percent("Dry/Wet", 0.5, kRoleDryWet),
        // 8-15, page 2
        list("Seed Latch", kOffOnNames, 0, kRoleSeedLatch),
        amount("Wave Amt", kRoleTimeAmt),
        amount("Size Amt", kRoleSizeAmt),
        amount("Shape Amt", kRoleShapeAmt),
        amount("Pitch Amt", kRolePitchAmt),
        list("Quality", kQualityNames, 3, kRoleQuality),
        percent("Velocity", 0.6, kRoleVelocity),
        percent("Reverb", 0, kRoleReverb),
    },
    gatesAndEnvelope(kGateNotes),                             // 16-23, page 3
    jackRows({"Wave Src", "Wave LFO", "Wave Rate"}, false),   // 24-42, pages 4-6
    std::array{
        list("Assign To", kAssignNames, 0, kRoleAssignTo),   // 43
        P{"Key/Fixed", "Key/Fixed", "", Scale::Linear, Display::Integer, 0, 73, 0, 73, nullptr, kRoleKeyFixed, nullptr,
          lab::mi::formatPitch},
    },
    rows::bendRange(kRoleBend),   // 45
    std::array{list("Drone", kOffOnNames, 0, kRoleDrone)}   // 46
#if LAB_PAGE1_PATCH
    , std::array{P{"Patch", "Patch", "", Scale::Linear, Display::List, 0, kNumPatchPresets - 1, 0, kNumPatchPresets - 1,
                   patchNames(false), kRolePatch}}
#endif
);
static_assert(std::tuple_size_v<std::remove_cvref_t<decltype(kEffectParams)>> == kNumParams);
static_assert(std::tuple_size_v<std::remove_cvref_t<decltype(kInstrumentParams)>> == kNumParams);

// Knob pages: ID order, 8 per page. With the page-1 fallback, Patch takes slot 8 and Shape moves to the
// front of page 2.
constexpr auto makeDisplayOrder()
{
    std::array<uint32_t, kNumParams> order{};
    int n = 0;
    for (uint32_t id = 0; id < 8; ++id)
        if (!LAB_PAGE1_PATCH || id != kParamShape)
            order[n++] = id;
    if (LAB_PAGE1_PATCH) {
        order[n++] = kParamPatch;
        order[n++] = kParamShape;
    }
    for (uint32_t id = 8; id < 47; ++id)
        order[n++] = id;
    return order;
}
inline constexpr auto kDisplayOrder = makeDisplayOrder();
static_assert(kNumParams <= lab::params::kMaxParams);
static_assert(lab::params::isValidDisplayOrder(kDisplayOrder, kNumParams));

// What the plug-ins are (params/PluginInfo.h). Class IDs: random, not frozen yet (docs/STANDARDS.md 3).
inline const lab::params::PluginInfo kEffectInfo = {
    "beans-fx", kEffectName, lab::params::kVendor, "Fx|Delay", /*effect*/ true,
    {0x1BCB813E, 0x90CD033C, 0x7755A561, 0xA3821892},
    lab::params::fourCharCode('B', 'D', 'F', 'X'), /*stateVersion*/ 1,
    kEffectParams, kDisplayOrder,
};
inline const lab::params::PluginInfo kInstrumentInfo = {
    "beans", kInstrumentName, lab::params::kVendor, "Instrument|Synth", /*effect*/ false,
    {0x426B2F54, 0x944F9595, 0x8D22B411, 0xBAE32B0B},
    lab::params::fourCharCode('B', 'E', 'A', 'D'), /*stateVersion*/ 1,
    kInstrumentParams, kDisplayOrder,
};

} // namespace beads_plugin
