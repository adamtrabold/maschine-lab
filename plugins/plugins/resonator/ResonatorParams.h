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

#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

#include <array>

namespace resonator {

using lab::vst::Display;
using lab::vst::Scale;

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
    {STR16(T), STR16(T), STR16(""), Scale::Linear, Display::List, 0, maxSrc, 0, maxSrc, names, jackRole(jack, kJackSrc)}, \
    {STR16(A), STR16(A), STR16("%"), Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, jackRole(jack, kJackAmt)},    \
    {STR16(S), STR16(S), STR16(""), Scale::Linear, Display::List, 0, 6, 0, 6, lab::mi::kShapeNames, jackRole(jack, kJackShape)}, \
    {STR16(R), STR16(R), STR16(""), Scale::Linear, Display::Number, 0, 1, 3.5 / 34.0, 0, nullptr, jackRole(jack, kJackRate), nullptr, \
     lab::mi::formatRate}

#define RR_JACKS(names, maxSrc)                                                                       \
    RR_JACK("Struct Src", "Struct Amt", "Struct Shp", "Struct Rt", names, maxSrc, kJackStructure),     \
    RR_JACK("Brt Src", "Brt Amt", "Brt Shape", "Brt Rate", names, maxSrc, kJackBrightness),            \
    RR_JACK("Damp Src", "Damp Amt", "Damp Shape", "Damp Rate", names, maxSrc, kJackDamping),           \
    RR_JACK("Pos Src", "Pos Amt", "Pos Shape", "Pos Rate", names, maxSrc, kJackPosition),              \
    RR_JACK("FM Src", "FM Amt", "FM Shape", "FM Rate", names, maxSrc, kJackFm)

#define RR_ENV                                                                                                           \
    {STR16("Env Attack"), STR16("Env Attack"), STR16(""), Scale::Exponential, Display::Time, 0.0005, 10, 0.002, 0, nullptr, kRoleEnvAttack}, \
    {STR16("Env Decay"), STR16("Env Decay"), STR16(""), Scale::Exponential, Display::Time, 0.005, 10, 0.2, 0, nullptr, kRoleEnvDecay},      \
    {STR16("Env Sus"), STR16("Env Sus"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.7, 0, nullptr, kRoleEnvSustain},             \
    {STR16("Env Rel"), STR16("Env Rel"), STR16(""), Scale::Exponential, Display::Time, 0.005, 10, 0.3, 0, nullptr, kRoleEnvRelease}

#define RR_LFO_PHASE \
    {STR16("LFO Phase"), STR16("LFO Phase"), STR16(""), Scale::Linear, Display::List, 0, 1, 0, 1, lab::mi::kLfoPhaseNames, kRoleLfoPhase}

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

inline const std::array<lab::vst::ParamSpec, kNumInstrumentParams> kInstrumentParams = {{
    {STR16("Model"), STR16("Model"), STR16(""), Scale::Linear, Display::List, 0, kInstrumentModelSteps, 0,
     kInstrumentModelSteps, kModelNames, kRoleModel},
    {STR16("Structure"), STR16("Structure"), STR16("%"), Scale::Linear, Display::Percent, 0, 0.9995, 0.4, 0, nullptr, kRoleStructure},
    {STR16("Brightness"), STR16("Brightness"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleBrightness},
    {STR16("Damping"), STR16("Damping"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.6, 0, nullptr, kRoleDamping},
    {STR16("Position"), STR16("Position"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.3, 0, nullptr, kRolePosition},
    {STR16("Polyphony"), STR16("Polyphony"), STR16(""), Scale::Linear, Display::Integer, 1, 4, 2, 3, nullptr, kRolePolyphony},
    {STR16("Velocity"), STR16("Velocity"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.6, 0, nullptr, kRoleVelocity},
    {STR16("Pressure"), STR16("Pressure"), STR16("%"), Scale::Linear, Display::Percent, -1, 1, 0.4, 0, nullptr, kRolePressure},
    {STR16("Vel Target"), STR16("Vel Target"), STR16(""), Scale::Linear, Display::List, 0, 2, 0, 2, kVelTargetNames, kRoleVelTarget},
    {STR16("Tune"), STR16("Tune"), STR16("st"), Scale::Linear, Display::Semitones, -24, 24, 0, 48, nullptr, kRoleTune},
    {STR16("Bend"), STR16("Bend"), STR16("st"), Scale::Linear, Display::Integer, 0, 24, 2, 24, nullptr, kRoleBendRange},
    // Wander block (spec v1.1); labels "Random Mod" / "Rnd ..." (owner, 2026-12-19). IDs unchanged.
    {STR16("Random Mod"), STR16("Random Mod"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, kRoleWander},
    {STR16("Rnd Clock"), STR16("Rnd Clock"), STR16(""), Scale::Linear, Display::List, 0, 2, 0, 2, lab::mi::kWanderClockNames, kRoleWanderClock},
    {STR16("Rnd Div"), STR16("Rnd Div"), STR16(""), Scale::Linear, Display::List, 0, 16, 3, 16, lab::mi::kWanderDivisionNames, kRoleWanderDiv},
    {STR16("Rnd Rate"), STR16("Rnd Rate"), STR16("Hz"), Scale::Exponential, Display::HertzFine, 0.02, 20, 0.5, 0, nullptr, kRoleWanderRate},
    {STR16("Rnd Steps"), STR16("Rnd Steps"), STR16(""), Scale::Linear, Display::Percent, 0, 1, 0.2, 0, nullptr, kRoleWanderSteps},
    // spec v1.2
    {STR16("Clip"), STR16("Clip"), STR16(""), Scale::Linear, Display::List, 0, 1, 1, 1, kClipNames, kRoleClip},
    // v1.4, page 3: envelope and keys
    RR_ENV,
    {STR16("Pitch"), STR16("Pitch"), STR16(""), Scale::Linear, Display::Integer, 0, 73, 0, 73, nullptr, kRolePitch, nullptr, lab::mi::formatPitch},
    {STR16("Note Base"), STR16("Note Base"), STR16(""), Scale::Linear, Display::Integer, 0, 127, 48, 127, nullptr, kRoleNoteBase, nullptr,
     lab::mi::formatNotePlain},
    RR_LFO_PHASE,
    // v1.4, pages 4-6: jacks
    RR_JACKS(lab::mi::kSrcNamesOff, 7),
#if LAB_PAGE1_PATCH
    {STR16("Patch"), STR16("Patch"), STR16(""), Scale::Linear, Display::List, 0, kNumPatchPresets - 1, 0, kNumPatchPresets - 1,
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

inline const std::array<lab::vst::ParamSpec, kNumEffectParams> kEffectParams = {{
    {STR16("Model"), STR16("Model"), STR16(""), Scale::Linear, Display::List, 0, 5, 0, 5, kModelNames, kRoleModel},
    {STR16("Structure"), STR16("Structure"), STR16("%"), Scale::Linear, Display::Percent, 0, 0.9995, 0.4, 0, nullptr, kRoleStructure},
    {STR16("Brightness"), STR16("Brightness"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleBrightness},
    {STR16("Damping"), STR16("Damping"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.6, 0, nullptr, kRoleDamping},
    {STR16("Position"), STR16("Position"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.3, 0, nullptr, kRolePosition},
    // C0..C5 in semitones (MIDI 12..72: the module's FREQUENCY range, tonic = 12 + 60 x knob).
    {STR16("Note"), STR16("Note"), STR16(""), Scale::Linear, Display::Integer, 12, 72, 36, 60, nullptr, kRoleNote},
    {STR16("Input"), STR16("Input"), STR16("dB"), Scale::Linear, Display::DecibelValue, -24, 24, 0, 0, nullptr, kRoleInputGain},
    {STR16("Mix"), STR16("Mix"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 1, 0, nullptr, kRoleMix},
    {STR16("Polyphony"), STR16("Polyphony"), STR16(""), Scale::Linear, Display::Integer, 1, 4, 1, 3, nullptr, kRolePolyphony},
    {STR16("Fine"), STR16("Fine"), STR16("ct"), Scale::Linear, Display::Cents, -100, 100, 0, 0, nullptr, kRoleFine},
    {STR16("Bend"), STR16("Bend"), STR16("st"), Scale::Linear, Display::Integer, 0, 24, 2, 24, nullptr, kRoleBendRange},
    // Wander block (spec v1.1); labels "Random Mod" / "Rnd ..." (owner, 2026-12-19). IDs unchanged.
    {STR16("Random Mod"), STR16("Random Mod"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, kRoleWander},
    {STR16("Rnd Clock"), STR16("Rnd Clock"), STR16(""), Scale::Linear, Display::List, 0, 2, 0, 2, lab::mi::kWanderClockNames, kRoleWanderClock},
    {STR16("Rnd Div"), STR16("Rnd Div"), STR16(""), Scale::Linear, Display::List, 0, 16, 3, 16, lab::mi::kWanderDivisionNames, kRoleWanderDiv},
    {STR16("Rnd Rate"), STR16("Rnd Rate"), STR16("Hz"), Scale::Exponential, Display::HertzFine, 0.02, 20, 0.5, 0, nullptr, kRoleWanderRate},
    {STR16("Rnd Steps"), STR16("Rnd Steps"), STR16(""), Scale::Linear, Display::Percent, 0, 1, 0.2, 0, nullptr, kRoleWanderSteps},
    // spec v1.2
    {STR16("Clip"), STR16("Clip"), STR16(""), Scale::Linear, Display::List, 0, 1, 1, 1, kClipNames, kRoleClip},
    // v1.4, page 3: strum and envelope
    {STR16("Strum"), STR16("Strum"), STR16(""), Scale::Linear, Display::List, 0, 2, 0, 2, kStrumNames, kRoleStrum},
    {STR16("Strum Rate"), STR16("Strum Rate"), STR16(""), Scale::Linear, Display::Number, 0, 1, 8.5 / 34.0, 0, nullptr, kRoleStrumRate,
     nullptr, lab::mi::formatRate},
    RR_ENV,
    RR_LFO_PHASE,
    // v1.4, pages 4-6: jacks (Src adds Follower)
    RR_JACKS(lab::mi::kSrcNamesFx, 8),
    // Owner, after Review 3 finding 2: whether a MIDI pitch stays after the key is released.
    {STR16("Pitch Hold"), STR16("Pitch Hold"), STR16(""), Scale::Linear, Display::List, 0, 1, 1, 1, kOffOnNames, kRolePitchHold},
#if LAB_PAGE1_PATCH
    {STR16("Patch"), STR16("Patch"), STR16(""), Scale::Linear, Display::List, 0, kNumFxPatchPresets - 1, 0, kNumFxPatchPresets - 1,
     patchNames(true), kRolePatch},
#endif
}};

// Knob pages (spec v1.4): ID order, 8 per page. With the page-1 fallback, Patch takes slot 8 and
// what was there (Pressure / Input) moves to the front of page 2.
constexpr auto makeDisplayOrder(int count, int displaced, int patch)
{
    std::array<Steinberg::Vst::ParamID, 64> order{};
    int n = 0;
    for (int i = 0; i < 7; ++i)
        if (i != displaced || patch < 0)
            order[n++] = static_cast<Steinberg::Vst::ParamID>(i);
    if (patch < 0) {
        order[n++] = 7;
    } else {
        if (displaced != 7)
            order[n++] = 7;
        order[n++] = static_cast<Steinberg::Vst::ParamID>(patch);
        order[n++] = static_cast<Steinberg::Vst::ParamID>(displaced);
    }
    for (int i = 8; i < count; ++i)
        if (i != patch)
            order[n++] = static_cast<Steinberg::Vst::ParamID>(i);
    return order;
}
inline constexpr auto kInstrumentDisplayOrder = makeDisplayOrder(kNumInstrumentParams, kInPressure, LAB_PAGE1_PATCH ? kInPatch : -1);
inline constexpr auto kEffectDisplayOrder = makeDisplayOrder(kNumEffectParams, kFxInput, LAB_PAGE1_PATCH ? kFxPatch : -1);

} // namespace resonator
