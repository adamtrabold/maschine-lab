// SPDX-License-Identifier: MIT
//
// Build-time choices for Frings and Frings FX (ports of Mutable Instruments Rings). The parameter
// lists are in ResonatorParams.h (docs/PLATES-AND-FRINGS.md). What is here is either an owner
// decision still pending (kept switchable here, in one place) or a builder choice the spec left
// open; each is listed in archive/plugins/NOTES.md.

#pragma once

#include "engine/Controls.h"

namespace resonator {

// The owner's names (2026-12-21, docs/DECISIONS.md), not the module's (PVoiceConfig.h).
// The vendor name is lab::params::kVendor (params/PluginInfo.h).
constexpr const char *kInstrumentName = "Frings";
constexpr const char *kEffectName = "Frings FX";

// OWNER DECISION PENDING (spec "Your calls" 2): the six Disastrous Peace (easter egg) models in
// Frings's Model list. true = included (the spec's recommendation, built this way for now).
// Frings FX never has them (they ignore the audio input).
constexpr bool kPeaceInInstrument = true;

// Frings plays MIDI as if V/OCT were patched (spec): tonic = kTonicBase + Tune (whole semitones,
// with cv_scaler.cc's +-0.3 hysteresis), note = MIDI note - tonic, so the played pitch is always
// the MIDI note and Tune only moves the reference pitch of the sympathetic strings.
// kTonicBase is a BUILDER CHOICE (the spec doesn't say where the reference sits at Tune 0): C4.
constexpr int kTonicBase = 60;

// Velocity target Strike: a single-sample click of height Velocity amount x velocity x
// kStrikeGain goes into the resonator input in the block of the strum. The firmware sends the
// input only to the voice being struck (part.cc). BUILDER CHOICE: click shape (one sample) and
// kStrikeGain (see archive/plugins/NOTES.md for the measured effect).
constexpr float kStrikeGain = 20.f;

// OWNER DECISION (B2, "just not block multiple strikes at once ... i dont want a programmed
// distance"): notes that arrive together each strike their own resonator. One Rings can only start
// one strum per DSP call, and its note filter needs 8 control steps between strums (see
// ResonatorEngine.cpp), so the strums of a chord start 9 samples (0.19 ms) apart: the minimum the
// unmodified DSP allows. Measured cost (archive/plugins/NOTES.md): the earlier notes of a chord get a shorter
// excitation (the excitation filter closes when the next voice becomes active), so their level
// differs from the same notes strummed 20 ms apart by up to ~5-7 dB (Modal, Sympathetic).
// Setting this to 144 (3 ms at 48 kHz) brings every note within 1 dB of the 20 ms case, at the
// price of a deliberate 3 ms gap per note: the "programmed distance" the owner didn't want.
#ifndef RESONATOR_CHORD_SPACING
#define RESONATOR_CHORD_SPACING 0   // build with -DRESONATOR_CHORD_SPACING=144 for the 3 ms variant
#endif
constexpr int kChordStrumSpacingSamples = RESONATOR_CHORD_SPACING;

// DC removal after the output (spec, Frings "Out"; applied to Frings FX's wet signal too):
// first-order high-pass at this corner, the same as Rings' own input DC blocker (part.cc, 10 Hz).
constexpr float kDcBlockHz = 10.f;

// Frings FX Mix: the dry signal is delayed by the effect's latency so dry and wet line up; the mix
// value is smoothed with this time constant (builder choice).
constexpr float kMixSmoothingSeconds = 0.01f;

// Adam's call (2026-12-19, "yes"): on Sym Chord and the Peace models
// the strip's default job steps through Structure's 11 chords (one chord per 1/11 of the strip)
// instead of adding to Position. false = the strip adds to Position on every model.
constexpr bool kStripStepsChords = true;

} // namespace resonator
