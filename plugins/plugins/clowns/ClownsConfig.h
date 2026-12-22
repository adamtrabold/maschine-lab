// SPDX-License-Identifier: MIT
//
// Build-time choices of Clowns (instrument) and Clowns FX (effect), each in one place. What the
// plug-ins do is design/clowns/spec.md; the knobs are in ClownsParams.h. The size of the recording
// memory is Firmware::kChannelMemory (ClownsFirmware.h).

#pragma once

#include "engine/Controls.h"

namespace clowns {

constexpr const char *kInstrumentName = "Clowns";
constexpr const char *kEffectName = "Clowns FX";

/// The Mode list: position = saved ID. 0-3 are Mutable's (clouds::PlaybackMode), 4-5 Parasites'.
enum Mode { kGranular, kStretch, kLoop, kSpectral, kOliverb, kResonestor, kNumModes };

// OWNER DECISION (2026-12-22): a mode that processes sound "shouldn’t be there at all" in an instrument. So Clowns is
// Resonestor, which notes play with nothing coming in, and has no Mode knob. Clowns FX has all six, and opens in the
// module's own factory mode.
constexpr int kInstrumentMode = kResonestor;
constexpr int kEffectStartMode = kGranular;

// Clowns keeps Position (knob and jack together) inside this. Outside it a note's burst is too short, too dark or gone:
// silent at 0 and 100 %, and below about 13 % too dark to pass a high Texture (measured, spec section 2), and an instrument's knob shouldn't switch it off.
constexpr float kInstrumentPositionLow = 0.13f, kInstrumentPositionHigh = 0.97f;

// The firmware hands Trig and gate on 5 readings (5 ms) after they arrive (cv_scaler.h, kAdcLatency);
// the note's V/Oct is held back with them, so both land in the same block. 0 = no delay.
constexpr int kTrigDelayBlocks = 5;
// Notes that arrive together are sent this many blocks apart, the least that is still two Trigs.
constexpr int kTrigSpacingBlocks = 2;

// A gate jack (Freeze, Trig) goes high when source x amount passes kGateHigh, low below kGateLow.
// Ours: on the module the threshold is in the circuit.
constexpr float kGateHigh = 0.1f;
constexpr float kGateLow = 0.05f;

// The input noise that lets the feedback start from nothing: white, -84 dBFS RMS per channel (spec
// section 3; our choice, nobody has measured a module's). The peak of a uniform noise is sqrt(3) x RMS.
constexpr float kInputNoisePeak = 6.309573e-5f * 1.7320508f;

// A mode or quality change, or a loaded recording, fades out over this many blocks (5 ms) first and
// in again after, so it doesn't click. The module does click there: 0 = as the module.
// (The brief asks for no clicks, the spec for no fade: design/clowns/gaps.md.)
constexpr int kChangeFadeBlocks = 5;

/// The highest value a 0..1 control hands the DSP: at exactly 1 some tables are read one past the end.
constexpr float kAlmostOne = 0.9999f;

/// Resonestor's 17 chords (parasites/clouds/dsp/resonestor.h), one per 1/16 of Size's travel. The
/// first half of each step glides to the next chord, the second half holds it.
inline constexpr const char *kChordNames[17] = {
    "Unison", "Fat", "Superfat", "Fat Power", "Fat Oct", "Octaves", "Power", "Major", "Major 7",
    "Minor 7", "Minor", "Sus2", "Major", "Minor 9", "Major 9", "Min + 10", "Maj + 10",
};
/// The chord Size holds there, or the nearest while it glides.
constexpr int chordAt(float size)
{
    const float index = size * 16.f;
    const int whole = static_cast<int>(index);
    return whole + (index - static_cast<float>(whole) >= 0.25f && whole < 16 ? 1 : 0);
}

// Page-1 "Patch" fallback (LAB_PAGE1_PATCH builds only): each setup fills one jack (spec section 6).
struct PatchPreset
{
    const char *name;
    lab::mi::PatchCable cable;   // jack: ClownsEngine.h Jack; src: ModSource; shape: LfoShape
};
constexpr double kQuarter = 8.5 / 34, kBar = 3.5 / 34;
inline constexpr PatchPreset kPatchPresets[] = {
    {"Unpatched", {}},
    {"LFO>Pos", {0, 2, 0.4f, 0, kQuarter}},
    {"S&H>Pos", {0, 2, 0.4f, 6, kQuarter}},
    {"Note>Pos", {0, 3, 1.f, 0, kBar}},
    {"Note>Size", {1, 3, 1.f, 0, kBar}},
    {"LFO>Dens", {2, 2, 0.4f, 0, kBar}},
    {"LFO>Text", {3, 2, 0.4f, 0, kBar}},
    {"ADSR>Blend", {5, 1, 1.f, 0, kBar}},
    {"Strip>Frz", {6, 4, 1.f, 0, kBar}},
    {"Clk>Trig", {7, 2, 1.f, 4, kQuarter}},
    {"Follow>Trg", {7, 8, 1.f, 0, kBar}},   // the effect only
};
inline constexpr int kNumFxPatchPresets = static_cast<int>(sizeof(kPatchPresets) / sizeof(kPatchPresets[0]));
inline constexpr int kNumPatchPresets = kNumFxPatchPresets - 1;

} // namespace clowns
