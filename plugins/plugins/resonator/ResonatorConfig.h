// SPDX-License-Identifier: MIT
//
// Build-time choices for Rings (Rings instrument) and Rings FX (Rings effect). The parameter
// lists are in ResonatorParams.h (design/params-spec.md v1). What is here is either an owner
// decision still pending (kept switchable here, in one place) or a builder choice the spec left
// open; each is listed in NOTES.md.

#pragma once

namespace resonator {

// Test-build names, owner decision 2026-12-18: the module names, to be changed before publishing
// (NOTES.md, "Names").
constexpr const char *kVendor = "WIP Lab";
constexpr const char *kInstrumentName = "Rings";
constexpr const char *kEffectName = "Rings FX";

// OWNER DECISION PENDING (spec "Your calls" 2): the six Disastrous Peace (easter egg) models in
// Rings's Model list. true = included (the spec's recommendation, built this way for now).
// Rings FX never has them (they ignore the audio input).
constexpr bool kPeaceInInstrument = true;

// Rings plays MIDI as if V/OCT were patched (spec): tonic = kTonicBase + Tune (whole semitones,
// with cv_scaler.cc's +-0.3 hysteresis), note = MIDI note - tonic, so the played pitch is always
// the MIDI note and Tune only moves the reference pitch of the sympathetic strings.
// kTonicBase is a BUILDER CHOICE (the spec doesn't say where the reference sits at Tune 0): C4.
constexpr int kTonicBase = 60;

// Velocity target Strike: a single-sample click of height Velocity amount x velocity x
// kStrikeGain goes into the resonator input in the block of the strum. The firmware sends the
// input only to the voice being struck (part.cc). BUILDER CHOICE: click shape (one sample) and
// kStrikeGain (see NOTES.md for the measured effect).
constexpr float kStrikeGain = 20.f;

// OWNER DECISION (B2, "just not block multiple strikes at once ... i dont want a programmed
// distance"): notes that arrive together each strike their own resonator. One Rings can only start
// one strum per DSP call, and its note filter needs 8 control steps between strums (see
// ResonatorEngine.cpp), so the strums of a chord start 9 samples (0.19 ms) apart: the minimum the
// unmodified DSP allows. Measured cost (NOTES.md): the earlier notes of a chord get a shorter
// excitation (the excitation filter closes when the next voice becomes active), so their level
// differs from the same notes strummed 20 ms apart by up to ~5-7 dB (Modal, Sympathetic).
// Setting this to 144 (3 ms at 48 kHz) brings every note within 1 dB of the 20 ms case, at the
// price of a deliberate 3 ms gap per note: the "programmed distance" the owner didn't want.
#ifndef RESONATOR_CHORD_SPACING
#define RESONATOR_CHORD_SPACING 0   // build with -DRESONATOR_CHORD_SPACING=144 for the 3 ms variant
#endif
constexpr int kChordStrumSpacingSamples = RESONATOR_CHORD_SPACING;

// DC removal after the output (spec, Rings "Out"; applied to Rings FX's wet signal too):
// first-order high-pass at this corner, the same as Rings' own input DC blocker (part.cc, 10 Hz).
constexpr float kDcBlockHz = 10.f;

// Rings FX Mix: the dry signal is delayed by the effect's latency so dry and wet line up; the mix
// value is smoothed with this time constant (builder choice).
constexpr float kMixSmoothingSeconds = 0.01f;

// OWNER QUESTION 1 (spec v1.4, open; built as the spec has it): on Sym Chord and the Peace models
// the strip's default job steps through Structure's 11 chords (one chord per 1/11 of the strip)
// instead of adding to Position. false = the strip adds to Position on every model.
constexpr bool kStripStepsChords = true;

// Page-1 "Patch" fallback (spec v1.4; LAB_PAGE1_PATCH builds only): named setups that override one
// jack (and, in Rings FX, the Strum mode). BUILDER CHOICE: the list and the amounts.
struct PatchCable
{
    int jack = -1;      // resonator::Jack
    int src = 0;        // lab::mi::ModSource
    float amt = 0.f;
    int shape = 0;      // lab::mi::LfoShape
    double rate = 3.5 / 34.0;
};
struct PatchPreset
{
    const char *name;
    int strum;          // -1: keep the Strum knob (Rings FX only)
    PatchCable cable;
};
// Jacks: 0 Structure, 1 Brightness, 2 Damping, 3 Position, 4 FM. Sources: 1 ADSR, 2 LFO, 3 Note,
// 6 Velocity, 8 Follower. Shapes: 0 Sine, 6 S&H. Rates: (division + 0.5) / 34.
inline constexpr PatchPreset kPatchPresets[] = {
    {"Unpatched", -1, {}},
    {"ADSR>Brt", -1, {1, 1, 0.5f, 0, 3.5 / 34}},
    {"LFO>Pos", -1, {3, 2, 0.4f, 0, 8.5 / 34}},
    {"S&H>Struc", -1, {0, 2, 0.4f, 6, 8.5 / 34}},
    {"Note>Struc", -1, {0, 3, 1.f, 0, 3.5 / 34}},
    {"Vel>Brt", -1, {1, 6, 0.6f, 0, 3.5 / 34}},
};
inline constexpr PatchPreset kFxPatchPresets[] = {
    {"Unpatched", -1, {}},
    {"ADSR>Brt", -1, {1, 1, 0.5f, 0, 3.5 / 34}},
    {"LFO>Pos", -1, {3, 2, 0.4f, 0, 8.5 / 34}},
    {"S&H>Struc", -1, {0, 2, 0.4f, 6, 8.5 / 34}},
    {"Note>Struc", -1, {0, 3, 1.f, 0, 3.5 / 34}},
    {"Vel>Brt", -1, {1, 6, 0.6f, 0, 3.5 / 34}},
    {"Follow>Brt", -1, {1, 8, 0.6f, 0, 3.5 / 34}},
    {"Clk Strum", 1, {}},
};
inline constexpr int kNumPatchPresets = static_cast<int>(sizeof(kPatchPresets) / sizeof(kPatchPresets[0]));
inline constexpr int kNumFxPatchPresets = static_cast<int>(sizeof(kFxPatchPresets) / sizeof(kFxPatchPresets[0]));

} // namespace resonator
