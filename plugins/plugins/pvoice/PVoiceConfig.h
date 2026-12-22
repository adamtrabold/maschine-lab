// SPDX-License-Identifier: MIT
//
// Build-time choices for Plates (the Plaits instrument). The parameter list itself is in
// PVoiceParams.h (from design/params-spec.md v1). What is here is either fixed by the spec or a
// builder choice the spec left open; each one is listed in NOTES.md.

#pragma once

#include "engine/Controls.h"

#ifndef PVOICE_MAX_VOICES
// Upper bound of polyphony, fixed at build time (~27 KB per voice). The spec's Voices list tops
// out at 8. Rebuild with -DPVOICE_MAX_VOICES=1 for a strictly monophonic plug-in (the Voices
// list then still shows its entries, but everything plays one voice).
#define PVOICE_MAX_VOICES 8
#endif

namespace pvoice {

constexpr int kMaxVoices = PVOICE_MAX_VOICES;

// Test-build name, owner decision 2026-12-18: the module name, to be changed before publishing
// (NOTES.md, "Names"). Mutable Instruments asks derivatives not to
// use its name or module names. The vendor name is lab::params::kVendor (params/PluginInfo.h).
constexpr const char *kName = "Plates";

// Output level, builder's choice (coordinator: "8 voices at full velocity can't clip").
// Each voice's DSP output is 16-bit, |x| <= 32767/32768. Out > Aux is a crossfade (|x| stays
// below 1), the Drone VCA is <= 1, so a voice is < 1.0 before this gain and 8 voices sum to
// < 8 * kVoiceGain = 1.0: the plain sum can't clip. Since spec v1.7 the level matching of an Out >
// Aux blend (engine/OutputPair.h, up to +12 dB, no peak cap by the owner's choice) can take it
// over full scale with several loud voices (BACKLOG 68). The same gain applies whatever
// the Voices setting, so the level does not jump when Voices changes. Cost: one voice peaks at
// most at -18 dBFS (typically -24..-30 dBFS).
constexpr float kVoiceGain = 1.f / 8.f;

// Ping with Velocity > 0: velocity goes to the LEVEL input as a pulse of this many 12-sample
// blocks (2 ms). The firmware delays TRIG by 5 blocks and reads the accent on the delayed edge
// (voice.cc), so the pulse must outlast 6 blocks; one more block is added after a retrigger,
// which holds TRIG low for a block first.
constexpr int kPingPulseBlocks = 8;

// Drone: the VCA that replaces the LPG fades in and out in this time (spec: 5 ms).
constexpr float kDroneFadeSeconds = 0.005f;

// ---- Page-1 fallback (spec v1.4, "Page-1 fallback"): only in builds with -DLAB_PAGE1_PATCH=1 ----
// The Patch knob picks a named setup. A setup overrides the jacks it uses (and Mode / Pitch where it
// says), and leaves the rest alone. The amounts, shapes and rates are BUILDER CHOICES (the spec
// names the setups only); NOTES.md lists them.
using PatchCable = lab::mi::PatchCable;   // engine/Controls.h; `jack` is this plug-in's Jack
struct PatchPreset
{
    const char *name;
    int mode;           // -1: keep the Mode knob
    int pitch;          // -1: keep the Pitch knob; else a Pitch step (1 = C0)
    PatchCable cables[2];
};
// Jacks: 0 Timbre, 1 Morph, 2 Harmonics, 3 FM, 4 Model, 5 Level. Sources: 1 ADSR, 2 LFO, 3 Note, 4 Strip,
// 6 Velocity. Shapes: 0 Sine, 1 Triangle, 5 Random, 6 S&H. Rates: (division + 0.5) / 34.
inline constexpr PatchPreset kPatchPresets[] = {
    {"Unpatched", -1, -1, {}},
    {"ADSR Amp", 3, -1, {}},
    {"ADSR>Timb", -1, -1, {{0, 1, 0.6f, 0, 3.5 / 34}}},
    {"LFO>Timb", -1, -1, {{0, 2, 0.5f, 0, 8.5 / 34}}},
    {"LFO>Morph", -1, -1, {{1, 2, 0.5f, 1, 3.5 / 34}}},
    {"S&H>Harm", -1, -1, {{2, 2, 0.5f, 6, 11.5 / 34}}},
    {"Rnd>Morph", -1, -1, {{1, 2, 0.5f, 5, 3.5 / 34}}},
    {"Note>Model", -1, -1, {{4, 3, 1.f, 0, 3.5 / 34}}},
    {"Note>Morph", -1, -1, {{1, 3, 1.f, 0, 3.5 / 34}}},
    {"Note>Harm", -1, -1, {{2, 3, 1.f, 0, 3.5 / 34}}},
    {"Strip>FM", -1, -1, {{3, 4, 0.5f, 0, 3.5 / 34}}},
    {"Vel>Timb", -1, -1, {{0, 6, 0.8f, 0, 3.5 / 34}}},
    {"Drum Kit", -1, 25, {{4, 3, 1.f, 0, 3.5 / 34}}},   // Note>Model, Pitch fixed at C2 (step 25)
    {"Tremolo", 1, -1, {{5, 2, 0.5f, 0, 11.5 / 34}}},   // spec v1.5: Level <- LFO Sine 1/8, 50 %, Mode Gate
};
constexpr int kNumPatchPresets = sizeof(kPatchPresets) / sizeof(kPatchPresets[0]);

} // namespace pvoice
