// SPDX-License-Identifier: MIT
//
// The parameter tables of Clowns and Clowns FX: design/clowns/spec.md section 1, rows in its order.
// Row index = VST3 parameter ID = what saved projects refer to: append rows, never reorder.
// Later additions go after the last row, off by default.

#pragma once

#include "ClownsEngine.h"

#include "engine/SharedRows.h"
#include "params/ParamTable.h"
#include "params/PluginInfo.h"

#include <array>
#include <cstdio>
#include <type_traits>

namespace clowns {

using lab::params::Display;
using lab::params::Scale;

#ifndef LAB_PAGE1_PATCH
#define LAB_PAGE1_PATCH 0   // page-1 fallback: build with -DLAB_PAGE1_PATCH=ON
#endif

inline constexpr const char *kModeNames[kNumModes] = {"Granular", "Stretch", "Loop", "Spectral", "Oliverb", "Resonestor"};
inline constexpr const char *kQualityNames[Firmware::kNumQualities] = {"1s Stereo", "2s Mono", "4s Lofi St", "8s Lofi Mo",   // the module's
                                                                     "4s Stereo", "4s Mono", "8s Lofi St"};
inline constexpr const char *kAutoFreezeNames[kNumAutoFreeze] = {"Off", "4 bars", "2 bars", "1 bar", "1/2", "Gaps"};
inline constexpr const char *kStringQualityNames[4] = {"Stereo", "Mono", "Lofi St", "Lofi Mo"};   // Clowns records nothing
inline constexpr const char *kBlendToNames[4] = {"Dry/Wet", "Spread", "Feedback", "Reverb"};
inline constexpr const char *kOffOnNames[2] = {"Off", "On"};

/// The Pitch knob's text: its travel through the pot's curve, "+7.0 st".
inline void formatPitchKnob(double travel, char *text, size_t size)
{
    const double st = std::round(pitchFromKnob(static_cast<float>(travel)) * 10.0) / 10.0;
    snprintf(text, size, st == 0.0 ? "0.0 st" : "%+.1f st", st);
}

inline const char *const *patchNames()
{
    static const char *names[kNumFxPatchPresets];
    for (int i = 0; i < kNumFxPatchPresets; ++i)
        names[i] = kPatchPresets[i].name;
    return names;
}

using P = lab::params::ParamSpec;
namespace rows = lab::mi::rows;

constexpr P percentRow(const char *title, double defaultValue, Role role)
{
    return {title, title, "%", Scale::Linear, Display::Percent, 0, 1, defaultValue, 0, nullptr, role};
}
constexpr P listRow(const char *title, int last, const char *const *names, int defaultValue, Role role)
{
    return {title, title, "", Scale::Linear, Display::List, 0, double(last), double(defaultValue), last, names, role};
}
inline constexpr P kDryWetRow = percentRow("Dry/Wet", 1, kRoleDryWet);
inline constexpr P kFeedbackRow = percentRow("Feedback", 0, kRoleFeedback);
inline constexpr P kSpreadRow = percentRow("Spread", 0.5, kRoleSpread);
inline constexpr P kReverbRow = percentRow("Reverb", 0, kRoleReverb);
inline constexpr P kBlendToRow = listRow("Blend To", 3, kBlendToNames, 0, kRoleBlendTo);
// Clowns' Blend jack starts on Feedback (harmonics, at 0): Dry/Wet starts full, where a cable could only turn it down.
inline constexpr P kStringBlendToRow = listRow("Blend To", 3, kBlendToNames, 2, kRoleBlendTo);
inline constexpr P kQualityRow = listRow("Quality", Firmware::kNumQualities - 1, kQualityNames, 0, kRoleQuality);

inline constexpr P kModeRow = listRow("Mode", kNumModes - 1, kModeNames, kEffectStartMode, kRoleMode);
inline constexpr P kStringQualityRow = listRow("Quality", 3, kStringQualityNames, 0, kRoleQuality);

constexpr std::array<P, 6> panelRows()   // 1-6 in both
{
    return {{
        percentRow("Position", 0.5, kRolePosition),
        percentRow("Size", 0.5, kRoleSize),
        // Saved as the pot's travel, not as semitones.
        {"Pitch", "Pitch", "", Scale::Linear, Display::Number, 0, 1, 0.5, 0, nullptr, kRolePitch, nullptr, formatPitchKnob},
        percentRow("Density", 0.7, kRoleDensity),
        percentRow("Texture", 0.5, kRoleTexture),
        listRow("Freeze", 1, kOffOnNames, 0, kRoleFreeze),
    }};
}
constexpr auto kVOctRows = rows::pitchAndNoteBase(kRoleVOct, kRoleNoteBase, "V/Oct");

template <size_t SourceCount>
constexpr auto jackRowsAfterBlend(const char *const (&sources)[SourceCount])   // ids 24-51
{
    return lab::params::concat(
        rows::jack({"Pos Src", "Pos Amt", "Pos Shape", "Pos Rate"}, sources, jackRole(kJackPosition, kJackSrc)),
        rows::jack({"Size Src", "Size Amt", "Size Shape", "Size Rate"}, sources, jackRole(kJackSize, kJackSrc)),
        rows::jack({"Dens Src", "Dens Amt", "Dens Shape", "Dens Rate"}, sources, jackRole(kJackDensity, kJackSrc)),
        rows::jack({"Text Src", "Text Amt", "Text Shape", "Text Rate"}, sources, jackRole(kJackTexture, kJackSrc)),
        rows::jack({"V/Oct Src", "V/Oct Amt", "V/Oct Shp", "V/Oct Rate"}, sources, jackRole(kJackVOct, kJackSrc)),
        rows::jack({"Frz Src", "Frz Amt", "Frz Shape", "Frz Rate"}, sources, jackRole(kJackFreeze, kJackSrc)),
        rows::jack({"Trig Src", "Trig Amt", "Trig Shape", "Trig Rate"}, sources, jackRole(kJackTrig, kJackSrc)));
}
template <size_t SourceCount>
constexpr auto blendJackRows(const char *const (&sources)[SourceCount])   // ids 20-23
{
    return rows::jack({"Blend Src", "Blend Amt", "Blend Shp", "Blend Rate"}, sources, jackRole(kJackBlend, kJackSrc));
}
inline constexpr rows::EnvelopeRoles kEnvelopeRoles = {kRoleEnvAttack, kRoleEnvDecay, kRoleEnvSustain, kRoleEnvRelease};

enum InstrumentParamId : int32_t {
    // No Mode: Clowns is Resonestor, the one mode that notes play with nothing coming in (ClownsConfig.h).
    // Feedback has its place, so page 1 is Clowns FX's knob for knob (docs/STANDARDS.md, "Knob order").
    kInFeedback, kInPosition, kInSize, kInPitch, kInDensity, kInTexture, kInFreeze, kInDryWet,        // page 1
    kInSpread, kInReverb, kInBlendTo, kInQuality, kInVOct, kInNoteBase, kInBend, kInLfoPhase,         // page 2
    kInEnvAttack, kInBlendJack = kInEnvAttack + 4,                                                    // page 3
    kInJacks = kInBlendJack + 4,                                                                      // pages 4-7
    kInJacksEnd = kInJacks + 7 * 4 - 1,                                                               // 51
#if LAB_PAGE1_PATCH
    kInPatch,                                                                                         // 52, page-1 build only
#endif
    kNumInstrumentParams
};
inline const auto kInstrumentParams = lab::params::concat(
    std::array{kFeedbackRow}, panelRows(),                                                    // 0-6
    std::array{kDryWetRow, kSpreadRow, kReverbRow, kStringBlendToRow, kStringQualityRow},     // 7-11
    kVOctRows,                                                                                // 12-13
    rows::bendRange(kRoleBendRange),                                                          // 14
    rows::lfoPhase(kRoleLfoPhase),                                                            // 15
    rows::envelope(kEnvelopeRoles),                                                           // 16-19
    blendJackRows(lab::mi::kSrcNamesOff),                                                     // 20-23
    jackRowsAfterBlend(lab::mi::kSrcNamesOff)                                                 // 24-51
#if LAB_PAGE1_PATCH
    , std::array{listRow("Patch", kNumPatchPresets - 1, patchNames(), 0, kRolePatch)}
#endif
);
static_assert(std::tuple_size_v<std::remove_cvref_t<decltype(kInstrumentParams)>> == kNumInstrumentParams);

enum EffectParamId : int32_t {
    kFxMode, kFxPosition, kFxSize, kFxPitch, kFxDensity, kFxTexture, kFxFreeze, kFxDryWet,            // page 1
    kFxSpread, kFxFeedback, kFxReverb, kFxBlendTo, kFxInGain, kFxQuality, kFxVOct, kFxNoteBase,       // page 2
    kFxEnvAttack, kFxBlendJack = kFxEnvAttack + 4,                                                    // page 3
    kFxJacks = kFxBlendJack + 4,                                                                      // pages 4-7
    kFxLfoPhase = kFxJacks + 7 * 4,                                                                   // 52
    kFxBend,                                                                                          // 53
    kFxAutoFreeze, kFxStripFreeze,                                                                    // 54-55
#if LAB_PAGE1_PATCH
    kFxPatch,                                                                                         // 56, page-1 build only
#endif
    kNumEffectParams
};
inline const auto kEffectParams = lab::params::concat(
    std::array{kModeRow}, panelRows(),                                                        // 0-6
    std::array{kDryWetRow, kSpreadRow, kFeedbackRow, kReverbRow, kBlendToRow,                 // 7-11
               P{"In Gain", "In Gain", "dB", Scale::Linear, Display::DecibelValue, -18, 6, 0, 0, nullptr, kRoleInGain},
               kQualityRow},                                                                  // 12-13
    kVOctRows,                                                                                // 14-15
    rows::envelope(kEnvelopeRoles),                                                           // 16-19
    blendJackRows(lab::mi::kSrcNamesFx),                                                      // 20-23
    jackRowsAfterBlend(lab::mi::kSrcNamesFx),                                                 // 24-51
    rows::lfoPhase(kRoleLfoPhase),                                                            // 52
    rows::bendRange(kRoleBendRange),                                                          // 53
    std::array{listRow("AutoFreeze", kNumAutoFreeze - 1, kAutoFreezeNames, kAutoOff, kRoleAutoFreeze),   // 54
               listRow("Strip Frz", 1, kOffOnNames, 0, kRoleStripFreeze)}                      // 55
#if LAB_PAGE1_PATCH
    , std::array{listRow("Patch", kNumFxPatchPresets - 1, patchNames(), 0, kRolePatch)}
#endif
);
static_assert(std::tuple_size_v<std::remove_cvref_t<decltype(kEffectParams)>> == kNumEffectParams);

/// ID order, 8 per page. With the page-1 fallback, Patch takes slot 8 and Texture moves to the
/// front of page 2 (spec section 6). `patch` -1: a normal build.
constexpr auto makeDisplayOrder(int count, int patch, int texture)
{
    std::array<uint32_t, lab::params::kMaxParams> order{};
    int n = 0;
    for (int i = 0; i < count; ++i) {
        if (i == patch || (patch >= 0 && i == texture))
            continue;
        order[n++] = static_cast<uint32_t>(i);
        if (patch >= 0 && i == 7) {
            order[n++] = static_cast<uint32_t>(patch);
            order[n++] = static_cast<uint32_t>(texture);
        }
    }
    return order;
}
inline constexpr auto kInstrumentDisplayOrder = makeDisplayOrder(kNumInstrumentParams, LAB_PAGE1_PATCH ? kInJacksEnd + 1 : -1, kInTexture);
inline constexpr auto kEffectDisplayOrder = makeDisplayOrder(kNumEffectParams, LAB_PAGE1_PATCH ? kFxStripFreeze + 1 : -1, kFxTexture);
static_assert(kNumInstrumentParams <= lab::params::kMaxParams && kNumEffectParams <= lab::params::kMaxParams);
static_assert(lab::params::isValidDisplayOrder(std::span<const uint32_t>(kInstrumentDisplayOrder.data(), kNumInstrumentParams),
                                               kNumInstrumentParams));
static_assert(lab::params::isValidDisplayOrder(std::span<const uint32_t>(kEffectDisplayOrder.data(), kNumEffectParams),
                                               kNumEffectParams));

/// Texts that follow the Mode (spec section 1): true if this knob has one there. `value`: plain.
inline bool formatForMode(int32_t role, int mode, float value, char *text, size_t size)
{
    const int percent = static_cast<int>(std::lround(value * 100.f));
    auto with = [&](const char *word) {
        snprintf(text, size, "%d%% %s", percent, word);
        return true;
    };
    switch (role) {
    case kRoleDensity:
        if (mode != kGranular)
            return false;
        if (value > 0.47f && value < 0.53f) {   // granular_processor.cc ProcessGranular()
            snprintf(text, size, "Trig only");
            return true;
        }
        return with(value < 0.5f ? "even" : "random");
    case kRoleSize:
        if (mode != kResonestor)
            return false;
        snprintf(text, size, "%s", kChordNames[chordAt(value)]);
        return true;
    case kRoleDryWet:   // clean at both ends (the knob's 1.05x curve reaches them at 2.4 and 97.6 %)
        return mode == kResonestor && with(value < 0.024f || value > 0.976f ? "clean" : "dist");
    case kRoleSpread: return mode == kOliverb && with("diff");
    case kRoleFeedback: return mode == kOliverb ? with("rate") : mode == kResonestor && with("harm");
    case kRoleReverb: return mode == kOliverb ? with("depth") : mode == kResonestor && with("scat");
    default: return false;
    }
}

// Class IDs: random. Clowns got a new one on 2026-12-22, when Mode went and every ID moved.
inline const lab::params::PluginInfo kInstrumentInfo = {
    "clowns", kInstrumentName, lab::params::kVendor, "Instrument|Synth", /*effect*/ false,
    {0x1783E7C8, 0x0472DF4B, 0xD79ADFAA, 0x8F2543AF},
    lab::params::fourCharCode('C', 'L', 'N', 'S'), /*stateVersion*/ 1,
    kInstrumentParams, std::span<const uint32_t>(kInstrumentDisplayOrder.data(), kNumInstrumentParams),
};
inline const lab::params::PluginInfo kEffectInfo = {
    "clowns-fx", kEffectName, lab::params::kVendor, "Fx|Modulation", /*effect*/ true,
    {0xE4B54E6C, 0xB65207D9, 0x9B60F083, 0xE7EEDC37},
    lab::params::fourCharCode('C', 'L', 'F', 'X'), /*stateVersion*/ 1,
    kEffectParams, std::span<const uint32_t>(kEffectDisplayOrder.data(), kNumEffectParams),
};

} // namespace clowns
