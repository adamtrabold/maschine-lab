// SPDX-License-Identifier: MIT
//
// Build-time choices for Plates (a port of Mutable Instruments Plaits). The parameter list is in
// PVoiceParams.h (from docs/PLATES-AND-FRINGS.md). What is here is either fixed by the spec or a
// builder choice the spec left open; each one is listed in archive/plugins/NOTES.md.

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

// The owner's name for it (2026-12-21, docs/DECISIONS.md), not the module's: Mutable
// Instruments asks derivatives not to use its name or module names. The vendor name is
// lab::params::kVendor (params/PluginInfo.h).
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

} // namespace pvoice
