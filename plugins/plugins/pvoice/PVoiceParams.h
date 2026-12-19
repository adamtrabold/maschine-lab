// SPDX-License-Identifier: MIT
//
// The parameter table of Plaits: design/params-spec.md v1.1, section 1, rows 1-22 in order
// (18-22: the Wander block).
// Row index = VST3 parameter ID = what saved projects refer to: append rows, never reorder.
// Each row's `role` names the engine input it drives (PVoiceEngine.h).
// Engine is a List row saved by stable ID (= plaits engine index, voice.cc order), so the list
// can be reordered later without breaking projects (spec, "State").

#pragma once

#include "PVoiceEngine.h"

#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

#include <array>

namespace pvoice {

using lab::vst::Display;
using lab::vst::Scale;

// Spec v1, "Engine names", module order (= plaits::Voice engine index 0..23).
inline constexpr const char *kEngineNames[24] = {
    "VA VCF", "PhaseDist", "6-Op FM 1", "6-Op FM 2", "6-Op FM 3", "WaveTerrn", "StringMach", "Chiptune",
    "VA",     "Waveshape", "2-Op FM",   "Formant",   "Additive",  "Wavetable", "Chords",     "Speech",
    "Swarm",  "Noise",     "Particle",  "String",    "Modal",     "Kick",      "Snare",      "Hi-Hat",
};
inline constexpr const char *kModeNames[3] = {"Ping", "Gate", "Drone"};
inline constexpr const char *kVoicesNames[6] = {"Mono", "Legato", "2", "4", "6", "8"};

enum ParamId : int32_t {
    kParamEngine, kParamHarmonics, kParamTimbre, kParamMorph, kParamMode, kParamDecay, kParamTimbreEnv,
    kParamMorphEnv,                                                                   // page 1
    kParamColour, kParamPitchEnv, kParamVoices, kParamVelocity, kParamPressure, kParamOutAux, kParamTune,
    kParamBend, kParamGlide,                                                          // page 2
    kParamWander, kParamWanderClock, kParamWanderDiv, kParamWanderRate, kParamWanderSteps,   // page 2, Wander
    kNumParams
};

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    // Page 1: the sound (left), how it moves (right)
    {STR16("Engine"), STR16("Engine"), STR16(""), Scale::Linear, Display::List, 0, 23, 8, 23, kEngineNames, kRoleEngine},
    {STR16("Harmonics"), STR16("Harmonics"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleHarmonics},
    {STR16("Timbre"), STR16("Timbre"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleTimbre},
    {STR16("Morph"), STR16("Morph"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleMorph},
    {STR16("Mode"), STR16("Mode"), STR16(""), Scale::Linear, Display::List, 0, 2, 0, 2, kModeNames, kRoleMode},
    {STR16("Decay"), STR16("Decay"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleDecay},
    {STR16("Timbre Env"), STR16("Timbre Env"), STR16("%"), Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, kRoleTimbreEnv},
    {STR16("Morph Env"), STR16("Morph Env"), STR16("%"), Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, kRoleMorphEnv},
    // Page 2
    {STR16("LPG Colour"), STR16("LPG Colour"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleColour},
    {STR16("Pitch Env"), STR16("Pitch Env"), STR16("%"), Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, kRolePitchEnv},
    {STR16("Voices"), STR16("Voices"), STR16(""), Scale::Linear, Display::List, 0, 5, 3, 5, kVoicesNames, kRoleVoices},
    {STR16("Velocity"), STR16("Velocity"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 1, 0, nullptr, kRoleVelocity},
    {STR16("Pressure"), STR16("Pressure"), STR16("%"), Scale::Linear, Display::Percent, -1, 1, 0.5, 0, nullptr, kRolePressure},
    {STR16("Out > Aux"), STR16("Out > Aux"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, kRoleOutAux},
    {STR16("Tune"), STR16("Tune"), STR16("st"), Scale::Linear, Display::Semitones, -12, 12, 0, 0, nullptr, kRoleTune},
    {STR16("Bend"), STR16("Bend"), STR16("st"), Scale::Linear, Display::Integer, 0, 24, 2, 24, nullptr, kRoleBendRange},
    {STR16("Glide"), STR16("Glide"), STR16(""), Scale::Linear, Display::Time, 0, 1, 0, 0, nullptr, kRoleGlide},
    // Wander block (spec v1.1); labels "Random Mod" / "Rnd ..." (owner, 2026-12-19). IDs unchanged.
    {STR16("Random Mod"), STR16("Random Mod"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, kRoleWander},
    {STR16("Rnd Clock"), STR16("Rnd Clock"), STR16(""), Scale::Linear, Display::List, 0, 2, 0, 2, lab::mi::kWanderClockNames, kRoleWanderClock},
    {STR16("Rnd Div"), STR16("Rnd Div"), STR16(""), Scale::Linear, Display::List, 0, 16, 3, 16, lab::mi::kWanderDivisionNames, kRoleWanderDiv},
    {STR16("Rnd Rate"), STR16("Rnd Rate"), STR16("Hz"), Scale::Exponential, Display::HertzFine, 0.02, 20, 0.5, 0, nullptr, kRoleWanderRate},
    {STR16("Rnd Steps"), STR16("Rnd Steps"), STR16(""), Scale::Linear, Display::Percent, 0, 1, 0.2, 0, nullptr, kRoleWanderSteps},
}};

} // namespace pvoice
