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

constexpr int kInstrumentModelSteps = kPeaceInInstrument ? 11 : 5;   // owner decision pending

enum InstrumentParamId : int32_t {
    kInModel, kInStructure, kInBrightness, kInDamping, kInPosition, kInPolyphony, kInVelocity, kInPressure,  // page 1
    kInVelTarget, kInTune, kInBend,                                                                           // page 2
    kInWander, kInWanderClock, kInWanderDiv, kInWanderRate, kInWanderSteps,                                   // page 2, Wander
    kInClip,                                                                                                  // page 2, v1.2
    kNumInstrumentParams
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
}};

enum EffectParamId : int32_t {
    kFxModel, kFxStructure, kFxBrightness, kFxDamping, kFxPosition, kFxNote, kFxInput, kFxMix,  // page 1
    kFxPolyphony, kFxFine, kFxBend,                                                             // page 2
    kFxWander, kFxWanderClock, kFxWanderDiv, kFxWanderRate, kFxWanderSteps,                     // page 2, Wander
    kFxClip,                                                                                    // page 2, v1.2
    kNumEffectParams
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
}};

} // namespace resonator
