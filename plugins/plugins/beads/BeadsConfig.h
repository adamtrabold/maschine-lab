// SPDX-License-Identifier: MIT
//
// Build-time choices for Beans (the synth) and Beans FX. The parameter lists are in BeadsParams.h
// (docs/BEANS.md).

#pragma once

#include "engine/Modulation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace beads_plugin {

// Test-build names: the module's name, to be changed before publishing, as for Plaits and Rings
// (docs/STANDARDS.md, "Names and identity"). Mutable Instruments asks derivatives not to use its names.
constexpr const char *kInstrumentName = "Beans";
constexpr const char *kEffectName = "Beans FX";

// Changing Quality wipes the recording: the output fades out and in over this time each way.
constexpr float kChangeFadeSeconds = 0.005f;

/// Semitones for the Pitch knob's travel, -1..1: the module's curve, with its flat spots at 0, 1, 3, 4,
/// 7, 12 and 24 (cv_reader.h LAW_DETUNE).
inline float pitchLaw(float travel)
{
    constexpr float stops[] = {0.f, 1.f, 3.f, 4.f, 7.f, 12.f, 24.f, 24.f};
    const float x = std::min(std::fabs(travel), 1.f) * 6.f;
    const int i = static_cast<int>(x);
    const float f = std::max((x - static_cast<float>(i) - 1.f / 3.f) * 1.5f, 0.f);
    const float semitones = stops[i] + (stops[i + 1] - stops[i]) * f * f * (3.f - 2.f * f);
    return travel < 0.f ? -semitones : semitones;
}

enum Role : int32_t {
    kRoleDensity,     // 0..1
    kRoleTime,        // 0..1 (the synth's Wave)
    kRoleSize,        // 0..1
    kRoleShape,       // 0..1
    kRolePitch,       // knob travel, -1..1
    kRoleFreeze,      // 0, 1
    kRoleFeedback,    // 0..1 (effect)
    kRoleBank,        // 0..11 (synth)
    kRoleDryWet,      // 0..1
    kRoleSeedLatch,   // 0, 1
    kRoleTimeAmt,     // knob travel, -1..1: the module's four attenuverters
    kRoleSizeAmt,
    kRoleShapeAmt,
    kRolePitchAmt,
    kRoleQuality,     // 0..3
    kRoleInputGain,   // -1 = auto, 0..32 dB (effect)
    kRoleVelocity,    // 0..1 (synth)
    kRoleReverb,      // 0..1
    kRoleSeedSrc,     // GateSource
    kRoleSeedRate,
    kRoleFrzSrc,      // GateSource
    kRoleFrzRate,
    kRoleEnvAttack,   // seconds
    kRoleEnvDecay,    // seconds
    kRoleEnvSustain,  // 0..1
    kRoleEnvRelease,  // seconds
    kRoleNoteBase,    // MIDI note
    kRoleLfoPhase,    // 0 Free, 1 Note
    kRoleJackFirst,   // 6 jacks x (source, LFO shape, rate)
    kRoleDensityAmt = kRoleJackFirst + 6 * 3,   // -1..1, linear
    kRoleAssignAmt,   // -1..1, linear
    kRoleAssignTo,    // 0 Feedback (synth: Bank), 1 Dry/Wet, 2 Reverb
    kRoleKeyFixed,    // 0 = Key, 1..73 = C0..C6 (synth)
    kRoleBend,        // semitones (synth)
    kRoleDrone,       // 0, 1 (synth)
    kNumRoles
};

/// The module's CV inputs. (The synth has no Pitch jack: the notes are plugged in there.)
enum Jack { kJackTime, kJackSize, kJackShape, kJackPitch, kJackDensity, kJackAssign, kNumJacks };
enum JackField { kJackSrc, kJackLfo, kJackRate };
constexpr Role jackRole(int jack, int field) { return static_cast<Role>(kRoleJackFirst + jack * 3 + field); }

/// What is plugged into SEED or FREEZE.
enum GateSource { kGateOff, kGateNotes, kGateClock };

} // namespace beads_plugin
