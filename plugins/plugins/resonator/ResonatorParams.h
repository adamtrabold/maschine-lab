// SPDX-License-Identifier: MIT
//
// The parameter tables of Rings and Rings FX: design/params-spec.md v1.2, sections 2 and 3, rows in
// the spec's order (page 1, then page 2).
// Row index = VST3 parameter ID = what saved projects refer to: append rows, never reorder.
// Each row's `role` names the engine input it drives (ResonatorEngine.h). Model is a List row
// saved by stable ID (0..5 resonator models, 6..11 Peace models), so the list can change later
// without breaking projects (spec, "State").

#pragma once

#include "ResonatorEngine.h"

#include "params/ParamTable.h"
#include "params/PluginInfo.h"


#include <array>

namespace resonator {

using lab::params::Display;
using lab::params::Scale;

// Spec v1 model names: the six resonator models (rings::ResonatorModel order), then the six
// Peace models (easter egg, rings::FxType order).
inline constexpr const char *kModelNames[12] = {
    "Modal",      "Sympathet",  "String",     "FM Voice",  "Sym Chord", "Str+Verb",
    "Peace Frmt", "Peace Chor", "Peace Verb", "Peace Frm2", "Peace Ens", "Peace Vrb2",
};
inline constexpr const char *kVelTargetNames[3] = {"Strike", "Bright", "Off"};
inline constexpr const char *kClipNames[2] = {"Off", "On"};


#ifndef LAB_PAGE1_PATCH
#define LAB_PAGE1_PATCH 0   // spec v1.4 page-1 fallback: build with -DLAB_PAGE1_PATCH=ON
#endif

inline constexpr const char *kStrumNames[3] = {"Onset", "Clock", "Off"};
inline constexpr const char *kOffOnNames[2] = {"Off", "On"};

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

#define RR_JACK(T, A, S, R, names, maxSrc, jack)                                                                         \
    {T, T, "", Scale::Linear, Display::List, 0, maxSrc, 0, maxSrc, names, jackRole(jack, kJackSrc)}, \
    {A, A, "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, jackRole(jack, kJackAmt)},    \
    {S, S, "", Scale::Linear, Display::List, 0, 6, 0, 6, lab::mi::kShapeNames, jackRole(jack, kJackShape)}, \
    {R, R, "", Scale::Linear, Display::Number, 0, 1, 3.5 / 34.0, 0, nullptr, jackRole(jack, kJackRate), nullptr, \
     lab::mi::formatRate}

#define RR_JACKS(names, maxSrc)                                                                       \
    RR_JACK("Struct Src", "Struct Amt", "Struct Shp", "Struct Rt", names, maxSrc, kJackStructure),     \
    RR_JACK("Brt Src", "Brt Amt", "Brt Shape", "Brt Rate", names, maxSrc, kJackBrightness),            \
    RR_JACK("Damp Src", "Damp Amt", "Damp Shape", "Damp Rate", names, maxSrc, kJackDamping),           \
    RR_JACK("Pos Src", "Pos Amt", "Pos Shape", "Pos Rate", names, maxSrc, kJackPosition),              \
    RR_JACK("FM Src", "FM Amt", "FM Shape", "FM Rate", names, maxSrc, kJackFm)

#define RR_ENV                                                                                                           \
    {"Env Attack", "Env Attack", "", Scale::Exponential, Display::Time, 0.0005, 10, 0.002, 0, nullptr, kRoleEnvAttack}, \
    {"Env Decay", "Env Decay", "", Scale::Exponential, Display::Time, 0.005, 10, 0.2, 0, nullptr, kRoleEnvDecay},      \
    {"Env Sus", "Env Sus", "%", Scale::Linear, Display::Percent, 0, 1, 0.7, 0, nullptr, kRoleEnvSustain},             \
    {"Env Rel", "Env Rel", "", Scale::Exponential, Display::Time, 0.005, 10, 0.3, 0, nullptr, kRoleEnvRelease}

#define RR_LFO_PHASE \
    {"LFO Phase", "LFO Phase", "", Scale::Linear, Display::List, 0, 1, 0, 1, lab::mi::kLfoPhaseNames, kRoleLfoPhase}

constexpr int kInstrumentModelSteps = kPeaceInInstrument ? 11 : 5;   // owner decision pending

enum InstrumentParamId : int32_t {
    kInModel, kInStructure, kInBrightness, kInDamping, kInPosition, kInPolyphony, kInVelocity, kInPressure,  // page 1
    kInVelTarget, kInTune, kInBend,                                                                           // page 2
    kInWander, kInWanderClock, kInWanderDiv, kInWanderRate, kInWanderSteps,                                   // page 2, Wander
    kInClip,                                                                                                  // page 3, v1.2
    kInEnvAttack, kInEnvDecay, kInEnvSustain, kInEnvRelease, kInPitch, kInNoteBase, kInLfoPhase,               // page 3, v1.4
    kInJackFirst,                                                                                             // pages 4-6
    kInPatch = kInJackFirst + 20,                                                                             // LAB_PAGE1_PATCH only
#if LAB_PAGE1_PATCH
    kNumInstrumentParams
#else
    kNumInstrumentParams = kInPatch
#endif
};

inline const std::array<lab::params::ParamSpec, kNumInstrumentParams> kInstrumentParams = {{
    {"Model", "Model", "", Scale::Linear, Display::List, 0, kInstrumentModelSteps, 0,
     kInstrumentModelSteps, kModelNames, kRoleModel},
    {"Structure", "Structure", "%", Scale::Linear, Display::Percent, 0, 0.9995, 0.4, 0, nullptr, kRoleStructure},
    {"Brightness", "Brightness", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleBrightness},
    {"Damping", "Damping", "%", Scale::Linear, Display::Percent, 0, 1, 0.6, 0, nullptr, kRoleDamping},
    {"Position", "Position", "%", Scale::Linear, Display::Percent, 0, 1, 0.3, 0, nullptr, kRolePosition},
    {"Polyphony", "Polyphony", "", Scale::Linear, Display::Integer, 1, 4, 2, 3, nullptr, kRolePolyphony},
    {"Velocity", "Velocity", "%", Scale::Linear, Display::Percent, 0, 1, 0.6, 0, nullptr, kRoleVelocity},
    {"Pressure", "Pressure", "%", Scale::Linear, Display::Percent, -1, 1, 0.4, 0, nullptr, kRolePressure},
    {"Vel Target", "Vel Target", "", Scale::Linear, Display::List, 0, 2, 0, 2, kVelTargetNames, kRoleVelTarget},
    {"Tune", "Tune", "st", Scale::Linear, Display::Semitones, -24, 24, 0, 48, nullptr, kRoleTune},
    {"Bend", "Bend", "st", Scale::Linear, Display::Integer, 0, 24, 2, 24, nullptr, kRoleBendRange},
    // Wander block (spec v1.1); labels "Random Mod" / "Rnd ..." (owner, 2026-12-19). IDs unchanged.
    {"Random Mod", "Random Mod", "%", Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, kRoleWander},
    {"Rnd Clock", "Rnd Clock", "", Scale::Linear, Display::List, 0, 2, 0, 2, lab::mi::kWanderClockNames, kRoleWanderClock},
    {"Rnd Div", "Rnd Div", "", Scale::Linear, Display::List, 0, 16, 3, 16, lab::mi::kWanderDivisionNames, kRoleWanderDiv},
    {"Rnd Rate", "Rnd Rate", "Hz", Scale::Exponential, Display::HertzFine, 0.02, 20, 0.5, 0, nullptr, kRoleWanderRate},
    {"Rnd Steps", "Rnd Steps", "", Scale::Linear, Display::Percent, 0, 1, 0.2, 0, nullptr, kRoleWanderSteps},
    // spec v1.2
    {"Clip", "Clip", "", Scale::Linear, Display::List, 0, 1, 1, 1, kClipNames, kRoleClip},
    // v1.4, page 3: envelope and keys
    RR_ENV,
    {"Pitch", "Pitch", "", Scale::Linear, Display::Integer, 0, 73, 0, 73, nullptr, kRolePitch, nullptr, lab::mi::formatPitch},
    {"Note Base", "Note Base", "", Scale::Linear, Display::Integer, 0, 127, 48, 127, nullptr, kRoleNoteBase, nullptr,
     lab::mi::formatNotePlain},
    RR_LFO_PHASE,
    // v1.4, pages 4-6: jacks
    RR_JACKS(lab::mi::kSrcNamesOff, 7),
#if LAB_PAGE1_PATCH
    {"Patch", "Patch", "", Scale::Linear, Display::List, 0, kNumPatchPresets - 1, 0, kNumPatchPresets - 1,
     patchNames(false), kRolePatch},
#endif
}};

enum EffectParamId : int32_t {
    kFxModel, kFxStructure, kFxBrightness, kFxDamping, kFxPosition, kFxNote, kFxInput, kFxMix,  // page 1
    kFxPolyphony, kFxFine, kFxBend,                                                             // page 2
    kFxWander, kFxWanderClock, kFxWanderDiv, kFxWanderRate, kFxWanderSteps,                     // page 2, Wander
    kFxClip,                                                                                    // page 3, v1.2
    kFxStrum, kFxStrumRate, kFxEnvAttack, kFxEnvDecay, kFxEnvSustain, kFxEnvRelease, kFxLfoPhase,  // page 3, v1.4
    kFxJackFirst,                                                                               // pages 4-6
    kFxPitchHold = kFxJackFirst + 20,                                                           // page 6 (owner, after Review 3)
    kFxPatch,                                                                                   // LAB_PAGE1_PATCH only
#if LAB_PAGE1_PATCH
    kNumEffectParams
#else
    kNumEffectParams = kFxPatch
#endif
};

inline const std::array<lab::params::ParamSpec, kNumEffectParams> kEffectParams = {{
    {"Model", "Model", "", Scale::Linear, Display::List, 0, 5, 0, 5, kModelNames, kRoleModel},
    {"Structure", "Structure", "%", Scale::Linear, Display::Percent, 0, 0.9995, 0.4, 0, nullptr, kRoleStructure},
    {"Brightness", "Brightness", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleBrightness},
    {"Damping", "Damping", "%", Scale::Linear, Display::Percent, 0, 1, 0.6, 0, nullptr, kRoleDamping},
    {"Position", "Position", "%", Scale::Linear, Display::Percent, 0, 1, 0.3, 0, nullptr, kRolePosition},
    // C0..C5 in semitones (MIDI 12..72: the module's FREQUENCY range, tonic = 12 + 60 x knob).
    {"Note", "Note", "", Scale::Linear, Display::Integer, 12, 72, 36, 60, nullptr, kRoleNote},
    {"Input", "Input", "dB", Scale::Linear, Display::DecibelValue, -24, 24, 0, 0, nullptr, kRoleInputGain},
    {"Mix", "Mix", "%", Scale::Linear, Display::Percent, 0, 1, 1, 0, nullptr, kRoleMix},
    {"Polyphony", "Polyphony", "", Scale::Linear, Display::Integer, 1, 4, 1, 3, nullptr, kRolePolyphony},
    {"Fine", "Fine", "ct", Scale::Linear, Display::Cents, -100, 100, 0, 0, nullptr, kRoleFine},
    {"Bend", "Bend", "st", Scale::Linear, Display::Integer, 0, 24, 2, 24, nullptr, kRoleBendRange},
    // Wander block (spec v1.1); labels "Random Mod" / "Rnd ..." (owner, 2026-12-19). IDs unchanged.
    {"Random Mod", "Random Mod", "%", Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, kRoleWander},
    {"Rnd Clock", "Rnd Clock", "", Scale::Linear, Display::List, 0, 2, 0, 2, lab::mi::kWanderClockNames, kRoleWanderClock},
    {"Rnd Div", "Rnd Div", "", Scale::Linear, Display::List, 0, 16, 3, 16, lab::mi::kWanderDivisionNames, kRoleWanderDiv},
    {"Rnd Rate", "Rnd Rate", "Hz", Scale::Exponential, Display::HertzFine, 0.02, 20, 0.5, 0, nullptr, kRoleWanderRate},
    {"Rnd Steps", "Rnd Steps", "", Scale::Linear, Display::Percent, 0, 1, 0.2, 0, nullptr, kRoleWanderSteps},
    // spec v1.2
    {"Clip", "Clip", "", Scale::Linear, Display::List, 0, 1, 1, 1, kClipNames, kRoleClip},
    // v1.4, page 3: strum and envelope
    {"Strum", "Strum", "", Scale::Linear, Display::List, 0, 2, 0, 2, kStrumNames, kRoleStrum},
    {"Strum Rate", "Strum Rate", "", Scale::Linear, Display::Number, 0, 1, 8.5 / 34.0, 0, nullptr, kRoleStrumRate,
     nullptr, lab::mi::formatRate},
    RR_ENV,
    RR_LFO_PHASE,
    // v1.4, pages 4-6: jacks (Src adds Follower)
    RR_JACKS(lab::mi::kSrcNamesFx, 8),
    // Owner, after Review 3 finding 2: whether a MIDI pitch stays after the key is released.
    {"Pitch Hold", "Pitch Hold", "", Scale::Linear, Display::List, 0, 1, 1, 1, kOffOnNames, kRolePitchHold},
#if LAB_PAGE1_PATCH
    {"Patch", "Patch", "", Scale::Linear, Display::List, 0, kNumFxPatchPresets - 1, 0, kNumFxPatchPresets - 1,
     patchNames(true), kRolePatch},
#endif
}};

// Knob pages (spec v1.4): ID order, 8 per page. With the page-1 fallback, Patch takes slot 8 and
// what was there (Pressure / Input) moves to the front of page 2.
constexpr auto makeDisplayOrder(int count, int displaced, int patch)
{
    std::array<uint32_t, lab::params::kMaxParams> order{};
    int n = 0;
    for (int i = 0; i < 7; ++i)
        if (i != displaced || patch < 0)
            order[n++] = static_cast<uint32_t>(i);
    if (patch < 0) {
        order[n++] = 7;
    } else {
        if (displaced != 7)
            order[n++] = 7;
        order[n++] = static_cast<uint32_t>(patch);
        order[n++] = static_cast<uint32_t>(displaced);
    }
    for (int i = 8; i < count; ++i)
        if (i != patch)
            order[n++] = static_cast<uint32_t>(i);
    return order;
}
inline constexpr auto kInstrumentDisplayOrder = makeDisplayOrder(kNumInstrumentParams, kInPressure, LAB_PAGE1_PATCH ? kInPatch : -1);
inline constexpr auto kEffectDisplayOrder = makeDisplayOrder(kNumEffectParams, kFxInput, LAB_PAGE1_PATCH ? kFxPatch : -1);
static_assert(kNumInstrumentParams <= lab::params::kMaxParams && kNumEffectParams <= lab::params::kMaxParams);

// What the plug-ins are (params/PluginInfo.h). Class IDs: random, NOT frozen yet (owner decision
// pending). State version 2 = spec v1.4 (new parameters appended; a version-1 state loads with
// them at their defaults, which are the v1.3 sound; Rings' chord list is unchanged, so nothing to
// remap).
inline const lab::params::PluginInfo kInstrumentInfo = {
    "rings", kInstrumentName, kVendor, "Instrument|Synth", /*effect*/ false,
    {0x5B07D2E9, 0xC3414A6E, 0xB58F0D72, 0x19AE64C4},
    lab::params::fourCharCode('R', 'R', 'E', 'S'), /*stateVersion*/ 2,
    kInstrumentParams, std::span<const uint32_t>(kInstrumentDisplayOrder.data(), kNumInstrumentParams),
};
inline const lab::params::PluginInfo kEffectInfo = {
    "rings-fx", kEffectName, kVendor, "Fx|Modulation", /*effect*/ true,
    {0xA4C81F37, 0x2E6B4D95, 0x8F13B7C0, 0x6D29E5A2},
    lab::params::fourCharCode('R', 'R', 'F', 'X'), /*stateVersion*/ 2,
    kEffectParams, std::span<const uint32_t>(kEffectDisplayOrder.data(), kNumEffectParams),
};

} // namespace resonator
