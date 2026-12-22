// SPDX-License-Identifier: MIT
//
// The parameter table of Plates: design/params-spec.md v1.5, section 1.
// IDs 0-21 are the v1.3 knobs, unchanged; 22-52 are new in v1.4 (49-52: the Level jack); then Spread (v1.7): 53.
// In LAB_PAGE1_PATCH builds the page-1 fallback's Patch keeps 53 and Spread is 54: no ID moves in either build
// (spec v1.7, "Outputs"; the page-1 build never shipped, so the two builds' 53 differing hurts no saved project). The knob pages follow kDisplayOrder (spec page order), not the IDs.
// Row index = VST3 parameter ID = what saved projects refer to: append rows, never reorder.
// Each row's `role` names the engine input it drives (PVoiceEngine.h).
// Engine is a List row saved by stable ID (= plaits engine index, voice.cc order), so the list
// can be reordered later without breaking projects (spec, "State").

#pragma once

#include "PVoiceEngine.h"

#include "params/ParamTable.h"
#include "params/PluginInfo.h"
#include "engine/SharedRows.h"

#include <array>
#include <type_traits>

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
    kParamMorphEnv,
    kParamColour, kParamPitchEnv, kParamVoices, kParamVelocity, kParamPressure, kParamOutAux, kParamTune,
    kParamBend, kParamGlide,
    kParamWander, kParamWanderClock, kParamWanderDiv, kParamWanderRate, kParamWanderSteps,   // Wander (Random Mod)
    // v1.4
    kParamEnvAttack, kParamEnvDecay, kParamEnvSustain, kParamEnvRelease, kParamPitch, kParamNoteBase, kParamLfoPhase,
    kParamJackFirst,                                   // 5 jacks x (Src, Amt, Shape, Rate), Jack order
    kParamAfterJacks = kParamJackFirst + 24,          // 53, after the Level jack (49-52)
#if LAB_PAGE1_PATCH
    kParamPatch = kParamAfterJacks,                   // 53: the page-1 fallback's Patch (since v1.4)
    kParamSpread,                                     // 54: v1.7, page 7
#else
    kParamSpread = kParamAfterJacks,                  // 53: v1.7, page 7
#endif
    kNumParams
};
constexpr int jackParam(int jack, int field) { return kParamJackFirst + jack * 4 + field; }

inline const char *const *patchNames()
{
    static const char *names[kNumPatchPresets];
    for (int i = 0; i < kNumPatchPresets; ++i)
        names[i] = kPatchPresets[i].name;
    return names;
}

using P = lab::params::ParamSpec;
namespace rows = lab::mi::rows;

// The table: the plug-in's own rows, then the engine kit's shared rows (engine/SharedRows.h), in
// ID order. Count rows when editing: the comment on each group says which IDs it holds.
inline const auto kParams = lab::params::concat(
    std::array{
        // 0-7: the sound (left), how it moves (right)
        P{"Engine", "Engine", "", Scale::Linear, Display::List, 0, 23, 8, 23, kEngineNames, kRoleEngine},
        P{"Harmonics", "Harmonics", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleHarmonics},
        P{"Timbre", "Timbre", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleTimbre},
        P{"Morph", "Morph", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleMorph},
        P{"Play Mode", "Play Mode", "", Scale::Linear, Display::List, 0, 3, 0, 3, kModeNames, kRoleMode},
        P{"Decay", "Decay", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleDecay},
        P{"Timbre Env", "Timbre Env", "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, kRoleTimbreEnv},
        P{"Morph Env", "Morph Env", "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, kRoleMorphEnv},
        // 8-14
        P{"LPG Colour", "LPG Colour", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleColour},
        P{"Pitch Env", "Pitch Env", "%", Scale::Linear, Display::Percent, -1, 1, 0, 0, nullptr, kRolePitchEnv},
        P{"Voices", "Voices", "", Scale::Linear, Display::List, 0, 5, 3, 5, kVoicesNames, kRoleVoices},
        P{"Velocity", "Velocity", "%", Scale::Linear, Display::Percent, 0, 1, 1, 0, nullptr, kRoleVelocity},
        P{"Pressure", "Pressure", "%", Scale::Linear, Display::Percent, -1, 1, 0.5, 0, nullptr, kRolePressure},
        P{"Out > Aux", "Out > Aux", "%", Scale::Linear, Display::Percent, 0, 1, 0, 0, nullptr, kRoleOutAux},
        P{"Tune", "Tune", "st", Scale::Linear, Display::Semitones, -12, 12, 0, 0, nullptr, kRoleTune},
    },
    rows::bendRange(kRoleBendRange),   // 15
    std::array{P{"Glide", "Glide", "", Scale::Linear, Display::Time, 0, 1, 0, 0, nullptr, kRoleGlide}},   // 16
    // 17-21: Random Mod (spec v1.1 "Wander"; IDs unchanged by the owner's 2026-12-19 rename)
    rows::randomMod({kRoleWander, kRoleWanderClock, kRoleWanderDiv, kRoleWanderRate, kRoleWanderSteps}),
    // 22-28, v1.4: envelope and keys
    rows::envelope({kRoleEnvAttack, kRoleEnvDecay, kRoleEnvSustain, kRoleEnvRelease}),
    rows::pitchAndNoteBase(kRolePitch, kRoleNoteBase),
    rows::lfoPhase(kRoleLfoPhase),
    // 29-52, v1.4: jacks (Level, 49-52: owner, 2026-12-19)
    rows::jack({"Timb Src", "Timb Amt", "Timb Shape", "Timb Rate"}, lab::mi::kSrcNamesEnv, jackRole(kJackTimbre, kJackSrc)),
    rows::jack({"Morph Src", "Morph Amt", "Morph Shp", "Morph Rate"}, lab::mi::kSrcNamesEnv, jackRole(kJackMorph, kJackSrc)),
    rows::jack({"Harm Src", "Harm Amt", "Harm Shape", "Harm Rate"}, lab::mi::kSrcNamesOff, jackRole(kJackHarmonics, kJackSrc)),
    rows::jack({"FM Src", "FM Amt", "FM Shape", "FM Rate"}, lab::mi::kSrcNamesEnv, jackRole(kJackFm, kJackSrc)),
    rows::jack({"Model Src", "Model Amt", "Model Shp", "Model Rate"}, lab::mi::kSrcNamesOff, jackRole(kJackModel, kJackSrc)),
    rows::jack({"Level Src", "Level Amt", "Level Shp", "Level Rate"}, lab::mi::kSrcNamesOff, jackRole(kJackLevel, kJackSrc)),
#if LAB_PAGE1_PATCH
    // 53: the page-1 fallback's Patch
    std::array{P{"Patch", "Patch", "", Scale::Linear, Display::List, 0, kNumPatchPresets - 1, 0, kNumPatchPresets - 1,
                 patchNames(), kRolePatch}},
#endif
    // v1.7, page 7: Spread (owner, 2026-12-21). 0 % = the blend in both channels, as before.
    rows::spread(0, kRoleSpread)
);
static_assert(std::tuple_size_v<std::remove_cvref_t<decltype(kParams)>> == kNumParams);

// Knob pages: what Maschine+ shows, 8 per page, by the knob-order rules (docs/STANDARDS.md §4; spec v1.9).
// Row = ID never changes; only this order does. The jacks follow page 1's order (Model drives Engine), then
// the inputs without a knob there. Out > Aux sits by Spread at the end of the last page.
inline constexpr uint32_t kDisplayOrder[] = {
#if LAB_PAGE1_PATCH
    0, 1, 2, 3, 4, 5, 6, kParamPatch,                      // page 1: Patch replaces Morph Env (slot 8)...
    7, 8, 9, 10, 11, 12, 14, 15, 16,                       // ...which moves to the front of page 2
#else
    0, 1, 2, 3, 4, 5, 6, 7,                                // page 1: the sound | how it moves
    8, 9, 10, 11, 12, 14, 15, 16,                          // page 2: the rest of the sound (+ Glide)
#endif
    22, 23, 24, 25, 26, 27, 28, 17,                        // page 3: envelope, keys, Random Mod's amount
    45, 46, 47, 48, 37, 38, 39, 40,                        // page 4: Model | Harmonics jacks
    29, 30, 31, 32, 33, 34, 35, 36,                        // page 5: Timbre | Morph jacks
    41, 42, 43, 44, 49, 50, 51, 52,                        // page 6: FM | Level jacks
    18, 19, 20, 21, 13, kParamSpread,                      // page 7: Random Mod's clock | Out > Aux, Spread
};
static_assert(sizeof(kDisplayOrder) / sizeof(kDisplayOrder[0]) == kNumParams);
static_assert(lab::params::isValidDisplayOrder(kDisplayOrder, kNumParams));
static_assert(kNumParams <= lab::params::kMaxParams);

// What the plug-in is (params/PluginInfo.h). Class ID: random, new with the name Plates (owner,
// 2026-12-21: "Everything, IDs too"); NOT frozen yet: freeze before the first shared release.
// State tag PLTS, new with the name too (owner: "Change it too"); saves of the earlier builds
// (tag PVOI) don't load. State version: 1 = spec v1.1-v1.3 (11 chords); 2 = spec v1.4 (17 chords, jacks, ADSR).
inline const lab::params::PluginInfo kInfo = {
    "plates", kName, lab::params::kVendor, "Instrument|Synth", /*effect*/ false,
    {0x3764A824, 0xE8032515, 0x942DABFE, 0x84FAF0F9},
    lab::params::fourCharCode('P', 'L', 'T', 'S'), /*stateVersion*/ 2,
    kParams, kDisplayOrder,
};

} // namespace pvoice
