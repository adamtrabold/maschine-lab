// SPDX-License-Identifier: MIT
//
// The parameter table of Plaits: design/params-spec.md v1.5, section 1.
// IDs 0-21 are the v1.3 knobs, unchanged; 22-52 are new in v1.4 (49-52: the Level jack; 53: the page-1 fallback's Patch,
// in LAB_PAGE1_PATCH builds only). The knob pages follow kDisplayOrder (spec page order), not the IDs.
// Row index = VST3 parameter ID = what saved projects refer to: append rows, never reorder.
// Each row's `role` names the engine input it drives (PVoiceEngine.h).
// Engine is a List row saved by stable ID (= plaits engine index, voice.cc order), so the list
// can be reordered later without breaking projects (spec, "State").

#pragma once

#include "PVoiceEngine.h"

#include "params/ParamTable.h"
#include "params/PluginInfo.h"


#include <array>

#ifndef LAB_PAGE1_PATCH
#define LAB_PAGE1_PATCH 0
#endif

namespace pvoice {

using lab::params::Display;
using lab::params::Scale;

// Spec v1, "Engine names", module order (= plaits::Voice engine index 0..23).
inline constexpr const char *kEngineNames[24] = {
    "VA VCF", "PhaseDist", "6-Op FM 1", "6-Op FM 2", "6-Op FM 3", "WaveTerrn", "StringMach", "Chiptune",
    "VA",     "Waveshape", "2-Op FM",   "Formant",   "Additive",  "Wavetable", "Chords",     "Speech",
    "Swarm",  "Noise",     "Particle",  "String",    "Modal",     "Kick",      "Snare",      "Hi-Hat",
};
inline constexpr const char *kModeNames[4] = {"Ping", "Gate", "Drone", "ADSR"};   // ADSR last: saved index unchanged for the others
inline constexpr const char *kVoicesNames[6] = {"Mono", "Legato", "2", "4", "6", "8"};

enum ParamId : int32_t {
    kParamEngine, kParamHarmonics, kParamTimbre, kParamMorph, kParamMode, kParamDecay, kParamTimbreEnv,
    kParamMorphEnv,                                                                   // page 1
    kParamColour, kParamPitchEnv, kParamVoices, kParamVelocity, kParamPressure, kParamOutAux, kParamTune,
    kParamBend, kParamGlide,                                                          // page 2
    kParamWander, kParamWanderClock, kParamWanderDiv, kParamWanderRate, kParamWanderSteps,   // page 2, Wander
    // v1.4
    kParamEnvAttack, kParamEnvDecay, kParamEnvSustain, kParamEnvRelease, kParamPitch, kParamNoteBase, kParamLfoPhase,
    kParamJackFirst,                                   // 5 jacks x (Src, Amt, Shape, Rate), Jack order
    kParamPatch = kParamJackFirst + 24,               // after the Level jack (49-52)                // LAB_PAGE1_PATCH builds only
#if LAB_PAGE1_PATCH
    kNumParams
#else
    kNumParams = kParamPatch
#endif
};
constexpr int jackParam(int jack, int field) { return kParamJackFirst + jack * 4 + field; }

inline const char *const *patchNames()
{
    static const char *names[kNumPatchPresets];
    for (int i = 0; i < kNumPatchPresets; ++i)
        names[i] = kPatchPresets[i].name;
    return names;
}

#define PV_JACK(T, A, S, R, names, jack)                                                                                 \
    {T, T, "", Scale::Linear, Display::List, 0, 7, 0, 7, names, jackRole(jack, kJackSrc)},          \
    {A, A, "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, jackRole(jack, kJackAmt)},    \
    {S, S, "", Scale::Linear, Display::List, 0, 6, 0, 6, lab::mi::kShapeNames, jackRole(jack, kJackShape)}, \
    {R, R, "", Scale::Linear, Display::Number, 0, 1, 3.5 / 34.0, 0, nullptr, jackRole(jack, kJackRate), nullptr, \
     lab::mi::formatRate}

inline const std::array<lab::params::ParamSpec, kNumParams> kParams = {{
    // Page 1: the sound (left), how it moves (right)
    {"Engine", "Engine", "", Scale::Linear, Display::List, 0, 23, 8, 23, kEngineNames, kRoleEngine},
    {"Harmonics", "Harmonics", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleHarmonics},
    {"Timbre", "Timbre", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleTimbre},
    {"Morph", "Morph", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleMorph},
    {"Mode", "Mode", "", Scale::Linear, Display::List, 0, 3, 0, 3, kModeNames, kRoleMode},
    {"Decay", "Decay", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleDecay},
    {"Timbre Env", "Timbre Env", "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, kRoleTimbreEnv},
    {"Morph Env", "Morph Env", "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, kRoleMorphEnv},
    // Page 2
    {"LPG Colour", "LPG Colour", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleColour},
    {"Pitch Env", "Pitch Env", "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, kRolePitchEnv},
    {"Voices", "Voices", "", Scale::Linear, Display::List, 0, 5, 3, 5, kVoicesNames, kRoleVoices},
    {"Velocity", "Velocity", "%", Scale::Linear, Display::Percent, 0, 1, 1, 0, nullptr, kRoleVelocity},
    {"Pressure", "Pressure", "%", Scale::Linear, Display::Percent, -1, 1, 0.5, 0, nullptr, kRolePressure},
    {"Out > Aux", "Out > Aux", "%", Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, kRoleOutAux},
    {"Tune", "Tune", "st", Scale::Linear, Display::Semitones, -12, 12, 0, 0, nullptr, kRoleTune},
    {"Bend", "Bend", "st", Scale::Linear, Display::Integer, 0, 24, 2, 24, nullptr, kRoleBendRange},
    {"Glide", "Glide", "", Scale::Linear, Display::Time, 0, 1, 0, 0, nullptr, kRoleGlide},
    // Wander block (spec v1.1); labels "Random Mod" / "Rnd ..." (owner, 2026-12-19). IDs unchanged.
    {"Random Mod", "Random Mod", "%", Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, kRoleWander},
    {"Rnd Clock", "Rnd Clock", "", Scale::Linear, Display::List, 0, 2, 0, 2, lab::mi::kWanderClockNames, kRoleWanderClock},
    {"Rnd Div", "Rnd Div", "", Scale::Linear, Display::List, 0, 16, 3, 16, lab::mi::kWanderDivisionNames, kRoleWanderDiv},
    {"Rnd Rate", "Rnd Rate", "Hz", Scale::Exponential, Display::HertzFine, 0.02, 20, 0.5, 0, nullptr, kRoleWanderRate},
    {"Rnd Steps", "Rnd Steps", "", Scale::Linear, Display::Percent, 0, 1, 0.2, 0, nullptr, kRoleWanderSteps},
    // v1.4, page 3: envelope and keys
    {"Env Attack", "Env Attack", "", Scale::Exponential, Display::Time, 0.0005, 10, 0.002, 0, nullptr, kRoleEnvAttack},
    {"Env Decay", "Env Decay", "", Scale::Exponential, Display::Time, 0.005, 10, 0.2, 0, nullptr, kRoleEnvDecay},
    {"Env Sus", "Env Sus", "%", Scale::Linear, Display::Percent, 0, 1, 0.7, 0, nullptr, kRoleEnvSustain},
    {"Env Rel", "Env Rel", "", Scale::Exponential, Display::Time, 0.005, 10, 0.3, 0, nullptr, kRoleEnvRelease},
    {"Pitch", "Pitch", "", Scale::Linear, Display::Integer, 0, 73, 0, 73, nullptr, kRolePitch, nullptr, lab::mi::formatPitch},
    {"Note Base", "Note Base", "", Scale::Linear, Display::Integer, 0, 127, 48, 127, nullptr, kRoleNoteBase, nullptr,
     lab::mi::formatNotePlain},
    {"LFO Phase", "LFO Phase", "", Scale::Linear, Display::List, 0, 1, 0, 1, lab::mi::kLfoPhaseNames, kRoleLfoPhase},
    // v1.4, pages 4-6: jacks
    PV_JACK("Timb Src", "Timb Amt", "Timb Shape", "Timb Rate", lab::mi::kSrcNamesEnv, kJackTimbre),
    PV_JACK("Morph Src", "Morph Amt", "Morph Shp", "Morph Rate", lab::mi::kSrcNamesEnv, kJackMorph),
    PV_JACK("Harm Src", "Harm Amt", "Harm Shape", "Harm Rate", lab::mi::kSrcNamesOff, kJackHarmonics),
    PV_JACK("FM Src", "FM Amt", "FM Shape", "FM Rate", lab::mi::kSrcNamesEnv, kJackFm),
    PV_JACK("Model Src", "Model Amt", "Model Shp", "Model Rate", lab::mi::kSrcNamesOff, kJackModel),
    // Owner, 2026-12-19: LEVEL as a jack (tremolo). IDs 49-52.
    PV_JACK("Level Src", "Level Amt", "Level Shp", "Level Rate", lab::mi::kSrcNamesOff, kJackLevel),
#if LAB_PAGE1_PATCH
    {"Patch", "Patch", "", Scale::Linear, Display::List, 0, kNumPatchPresets - 1, 0, kNumPatchPresets - 1,
     patchNames(), kRolePatch},
#endif
}};

// Knob pages (spec v1.4): what Maschine+ shows, 8 per page.
inline constexpr uint32_t kDisplayOrder[] = {
#if LAB_PAGE1_PATCH
    0, 1, 2, 3, 4, 5, 6, kParamPatch,                      // page 1: Patch replaces Morph Env (slot 8)...
    7, 8, 9, 10, 11, 12, 13, 14, 15,                       // ...which moves to the front of page 2
#else
    0, 1, 2, 3, 4, 5, 6, 7,                                // page 1: the sound | how it moves
    8, 9, 10, 11, 12, 13, 14, 15,                          // page 2
#endif
    22, 23, 24, 25, 26, 27, 28, 16,                        // page 3: envelope and keys (+ Glide, moved)
    29, 30, 31, 32, 33, 34, 35, 36,                        // page 4: Timbre | Morph jacks
    37, 38, 39, 40, 41, 42, 43, 44,                        // page 5: Harmonics | FM jacks
    45, 46, 47, 48, 49, 50, 51, 52,                        // page 6: Model jack | Level jack
    17, 18, 19, 20, 21,                                    // page 7: Random Mod
};
static_assert(sizeof(kDisplayOrder) / sizeof(kDisplayOrder[0]) == kNumParams);
static_assert(kNumParams <= lab::params::kMaxParams);

// What the plug-in is (params/PluginInfo.h). Class ID: random, NOT frozen yet (owner decision
// pending); freeze before the first shared release.
// State version: 1 = spec v1.1-v1.3 (11 chords); 2 = spec v1.4 (17 chords, jacks, ADSR).
inline const lab::params::PluginInfo kInfo = {
    "plaits", kName, kVendor, "Instrument|Synth", /*effect*/ false,
    {0x3E9A5C21, 0x7B4D4F18, 0x9C02A6E3, 0x51D7B941},
    lab::params::fourCharCode('P', 'V', 'O', 'I'), /*stateVersion*/ 2,
    kParams, kDisplayOrder,
};

} // namespace pvoice
