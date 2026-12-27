// SPDX-License-Identifier: MIT
//
// The parameter tables of Frings and Frings FX: design/params-spec.md v1.2, sections 2 and 3.
// Row index = VST3 parameter ID = what saved projects refer to: append rows, never reorder.
// Each row's `role` names the engine input it drives (ResonatorEngine.h). Model is a List row
// saved by stable ID (0..5 resonator models, 6..11 Peace models), so the list can change later
// without breaking projects (spec, "State").

#pragma once

#include "ResonatorEngine.h"

#include "params/ParamTable.h"
#include "params/PluginInfo.h"
#include "engine/SharedRows.h"

#include <array>
#include <type_traits>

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

inline constexpr const char *kStrumNames[3] = {"Onset", "Clock", "Off"};
inline constexpr const char *kOffOnNames[2] = {"Off", "On"};

using P = lab::params::ParamSpec;
namespace rows = lab::mi::rows;

// The five jacks (spec v1.4), the same titles on both plug-ins; Frings FX's Src adds Follower.
template <size_t SourceCount>
constexpr auto jackRows(const char *const (&sources)[SourceCount])
{
    return lab::params::concat(
        rows::jack({"Struct Src", "Struct Amt", "Struct Shp", "Struct Rt"}, sources, jackRole(kJackStructure, kJackSrc)),
        rows::jack({"Brt Src", "Brt Amt", "Brt Shape", "Brt Rate"}, sources, jackRole(kJackBrightness, kJackSrc)),
        rows::jack({"Damp Src", "Damp Amt", "Damp Shape", "Damp Rate"}, sources, jackRole(kJackDamping, kJackSrc)),
        rows::jack({"Pos Src", "Pos Amt", "Pos Shape", "Pos Rate"}, sources, jackRole(kJackPosition, kJackSrc)),
        rows::jack({"FM Src", "FM Amt", "FM Shape", "FM Rate"}, sources, jackRole(kJackFm, kJackSrc)));
}
inline constexpr rows::RandomModRoles kRandomModRoles = {kRoleWander, kRoleWanderClock, kRoleWanderDiv, kRoleWanderRate,
                                                        kRoleWanderSteps};
inline constexpr rows::EnvelopeRoles kEnvelopeRoles = {kRoleEnvAttack, kRoleEnvDecay, kRoleEnvSustain, kRoleEnvRelease};
inline constexpr P kClipRow = {"Clip", "Clip", "", Scale::Linear, Display::List, 0, 1, 1, 1, kClipNames, kRoleClip};

constexpr int kInstrumentModelSteps = kPeaceInInstrument ? 11 : 5;   // owner decision pending

enum InstrumentParamId : int32_t {
    kInModel, kInStructure, kInBrightness, kInDamping, kInPosition, kInPolyphony, kInVelocity, kInPressure,
    kInVelTarget, kInTune, kInBend,
    kInWander, kInWanderClock, kInWanderDiv, kInWanderRate, kInWanderSteps,                                   // Wander (Random Mod)
    kInClip,                                                                                                  // v1.2
    kInEnvAttack, kInEnvDecay, kInEnvSustain, kInEnvRelease, kInPitch, kInNoteBase, kInLfoPhase,               // v1.4
    kInJackFirst,                                                                                             // pages 4-6
    kInOddEven = kInJackFirst + 20,                                                                               // 44-45, page 6, v1.7
    kInSpread,
    kNumInstrumentParams
};

inline const auto kInstrumentParams = lab::params::concat(
    std::array{
        // 0-7
        P{"Model", "Model", "", Scale::Linear, Display::List, 0, kInstrumentModelSteps, 0, kInstrumentModelSteps, kModelNames,
          kRoleModel},
        P{"Structure", "Structure", "%", Scale::Linear, Display::Percent, 0, 0.9995, 0.4, 0, nullptr, kRoleStructure},
        P{"Brightness", "Brightness", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleBrightness},
        P{"Damping", "Damping", "%", Scale::Linear, Display::Percent, 0, 1, 0.6, 0, nullptr, kRoleDamping},
        P{"Position", "Position", "%", Scale::Linear, Display::Percent, 0, 1, 0.3, 0, nullptr, kRolePosition},
        P{"Polyphony", "Polyphony", "", Scale::Linear, Display::Integer, 1, 4, 2, 3, nullptr, kRolePolyphony},
        P{"Velocity", "Velocity", "%", Scale::Linear, Display::Percent, 0, 1, 0.6, 0, nullptr, kRoleVelocity},
        P{"Pressure", "Pressure", "%", Scale::Linear, Display::Percent, -1, 1, 0.4, 0, nullptr, kRolePressure},
        // 8-9
        P{"Vel Target", "Vel Target", "", Scale::Linear, Display::List, 0, 2, 0, 2, kVelTargetNames, kRoleVelTarget},
        P{"Tune", "Tune", "st", Scale::Linear, Display::Semitones, -24, 24, 0, 48, nullptr, kRoleTune},
    },
    rows::bendRange(kRoleBendRange),   // 10
    rows::randomMod(kRandomModRoles),  // 11-15 (spec v1.1 "Wander"; IDs unchanged by the 2026-12-19 rename)
    std::array{kClipRow},              // 16 (spec v1.2)
    // 17-23, v1.4: envelope and keys
    rows::envelope(kEnvelopeRoles),
    rows::pitchAndNoteBase(kRolePitch, kRoleNoteBase),
    rows::lfoPhase(kRoleLfoPhase),
    jackRows(lab::mi::kSrcNamesOff),   // 24-43, v1.4, pages 4-6
    // v1.7, page 6 (owner, 2026-12-21): 44-45. Defaults: ODD left, EVEN right, as before.
    std::array{rows::outputBalance("Odd > Even", 0.5, kRoleOddEven)},
    rows::spread(1, kRoleSpread)
);
static_assert(std::tuple_size_v<std::remove_cvref_t<decltype(kInstrumentParams)>> == kNumInstrumentParams);

enum EffectParamId : int32_t {
    kFxModel, kFxStructure, kFxBrightness, kFxDamping, kFxPosition, kFxNote, kFxInput, kFxMix,
    kFxPolyphony, kFxFine, kFxBend,
    kFxWander, kFxWanderClock, kFxWanderDiv, kFxWanderRate, kFxWanderSteps,                     // Wander (Random Mod)
    kFxClip,                                                                                    // v1.2
    kFxStrum, kFxStrumRate, kFxEnvAttack, kFxEnvDecay, kFxEnvSustain, kFxEnvRelease, kFxLfoPhase,  // v1.4
    kFxJackFirst,                                                                               // pages 4-6
    kFxPitchHold = kFxJackFirst + 20,                                                           // page 6 (owner, after Review 3)
    kFxOddEven, kFxSpread,                                                                      // 45-46, page 6, v1.7
    kNumEffectParams
};

inline const auto kEffectParams = lab::params::concat(
    std::array{
        // 0-7
        P{"Model", "Model", "", Scale::Linear, Display::List, 0, 5, 0, 5, kModelNames, kRoleModel},
        P{"Structure", "Structure", "%", Scale::Linear, Display::Percent, 0, 0.9995, 0.4, 0, nullptr, kRoleStructure},
        P{"Brightness", "Brightness", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleBrightness},
        P{"Damping", "Damping", "%", Scale::Linear, Display::Percent, 0, 1, 0.6, 0, nullptr, kRoleDamping},
        P{"Position", "Position", "%", Scale::Linear, Display::Percent, 0, 1, 0.3, 0, nullptr, kRolePosition},
        // C0..C5 in semitones (MIDI 12..72: the module's FREQUENCY range, tonic = 12 + 60 x knob).
        P{"Note", "Note", "", Scale::Linear, Display::Integer, 12, 72, 36, 60, nullptr, kRoleNote},
        P{"Input Gain", "Input Gain", "dB", Scale::Linear, Display::DecibelValue, -24, 24, 0, 0, nullptr, kRoleInputGain},
        P{"Dry/Wet", "Dry/Wet", "%", Scale::Linear, Display::Percent, 0, 1, 1, 0, nullptr, kRoleMix},
        // 8-9
        P{"Polyphony", "Polyphony", "", Scale::Linear, Display::Integer, 1, 4, 1, 3, nullptr, kRolePolyphony},
        P{"Fine", "Fine", "ct", Scale::Linear, Display::Cents, -100, 100, 0, 0, nullptr, kRoleFine},
    },
    rows::bendRange(kRoleBendRange),   // 10
    rows::randomMod(kRandomModRoles),  // 11-15
    std::array{kClipRow},              // 16 (spec v1.2)
    // 17-23, v1.4: strum and envelope
    std::array{
        P{"Strum", "Strum", "", Scale::Linear, Display::List, 0, 2, 0, 2, kStrumNames, kRoleStrum},
        P{"Strum Rate", "Strum Rate", "", Scale::Linear, Display::Number, 0, 1, 8.5 / 34.0, 0, nullptr, kRoleStrumRate, nullptr,
          lab::mi::formatRate},
    },
    rows::envelope(kEnvelopeRoles),
    rows::lfoPhase(kRoleLfoPhase),
    jackRows(lab::mi::kSrcNamesFx),    // 24-43, v1.4, pages 4-6 (Src adds Follower)
    // 44: owner, after Review 3 finding 2: whether a MIDI pitch stays after the key is released.
    std::array{P{"Pitch Hold", "Pitch Hold", "", Scale::Linear, Display::List, 0, 1, 1, 1, kOffOnNames, kRolePitchHold}},
    // v1.7, page 6: as on Frings; they act on the Frings sound only, before Dry/Wet
    std::array{rows::outputBalance("Odd > Even", 0.5, kRoleOddEven)},
    rows::spread(1, kRoleSpread)
);
static_assert(std::tuple_size_v<std::remove_cvref_t<decltype(kEffectParams)>> == kNumEffectParams);

// Knob pages, 8 per page, by the knob-order rules (docs/STANDARDS.md §4; spec v1.9). Row = ID never changes;
// only this order does. `first` lists pages 1 to 3; the rest (the jacks, then the outputs) follows in ID order.
constexpr auto makeDisplayOrder(const uint32_t (&first)[24], int count)
{
    std::array<uint32_t, lab::params::kMaxParams> order{};
    for (int i = 0; i < count; ++i)
        order[i] = i < 24 ? first[i] : static_cast<uint32_t>(i);
    return order;
}
inline constexpr uint32_t kInstrumentPages[24] = {
    kInModel, kInStructure, kInBrightness, kInDamping, kInPosition, kInPolyphony, kInVelocity, kInPressure,
    kInVelTarget, kInTune, kInBend, kInWander, kInWanderClock, kInWanderDiv, kInWanderRate, kInWanderSteps,
    kInEnvAttack, kInEnvDecay, kInEnvSustain, kInEnvRelease, kInClip, kInPitch, kInNoteBase, kInLfoPhase,
};
inline constexpr uint32_t kEffectPages[24] = {
    kFxModel, kFxStructure, kFxBrightness, kFxDamping, kFxPosition, kFxNote, kFxPolyphony, kFxMix,
    kFxInput, kFxFine, kFxBend, kFxWander, kFxWanderClock, kFxWanderDiv, kFxWanderRate, kFxWanderSteps,
    kFxEnvAttack, kFxEnvDecay, kFxEnvSustain, kFxEnvRelease, kFxClip, kFxStrum, kFxStrumRate, kFxLfoPhase,
};
inline constexpr auto kInstrumentDisplayOrder = makeDisplayOrder(kInstrumentPages, kNumInstrumentParams);
inline constexpr auto kEffectDisplayOrder = makeDisplayOrder(kEffectPages, kNumEffectParams);
static_assert(kNumInstrumentParams <= lab::params::kMaxParams && kNumEffectParams <= lab::params::kMaxParams);
static_assert(lab::params::isValidDisplayOrder(std::span<const uint32_t>(kInstrumentDisplayOrder.data(), kNumInstrumentParams),
                                               kNumInstrumentParams));
static_assert(lab::params::isValidDisplayOrder(std::span<const uint32_t>(kEffectDisplayOrder.data(), kNumEffectParams),
                                               kNumEffectParams));

// What the plug-ins are (params/PluginInfo.h). Class IDs: random, new with the names Frings and
// Frings FX (owner, 2026-12-21: "Everything, IDs too"); NOT frozen yet. State tags FRNG and FRFX,
// new with the names too (owner: "Change it too"); saves of the earlier builds (RRES, RRFX) don't
// load. State version 2 = spec v1.4 (new parameters appended; a version-1 state loads with
// them at their defaults, which are the v1.3 sound; Frings' chord list is unchanged, so nothing to
// remap).
inline const lab::params::PluginInfo kInstrumentInfo = {
    "frings", kInstrumentName, lab::params::kVendor, "Instrument|Synth", /*effect*/ false,
    {0x4125B49B, 0x7D722311, 0x3908C08D, 0x69BA4291},
    lab::params::fourCharCode('F', 'R', 'N', 'G'), /*stateVersion*/ 2,
    kInstrumentParams, std::span<const uint32_t>(kInstrumentDisplayOrder.data(), kNumInstrumentParams),
};
inline const lab::params::PluginInfo kEffectInfo = {
    "frings-fx", kEffectName, lab::params::kVendor, "Fx|Modulation", /*effect*/ true,
    {0xE7E29D7A, 0x73AFB38F, 0x32908553, 0x326625A4},
    lab::params::fourCharCode('F', 'R', 'F', 'X'), /*stateVersion*/ 2,
    kEffectParams, std::span<const uint32_t>(kEffectDisplayOrder.data(), kNumEffectParams),
};

} // namespace resonator
