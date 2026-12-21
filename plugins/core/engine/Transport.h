// SPDX-License-Identifier: MIT
//
// The host's transport (tempo, play state, song position, time signature) for one host block, as
// the engines' clocks read it. Moved out of Wander.h (2026-12-21) so that the VST3 side can fill it
// in without pulling in the rest of the engine kit. Plain C++.

#pragma once

namespace lab::mi {

/// What the host told us about its transport, for one host block.
struct Transport
{
    bool tempoValid = false;
    double tempo = 120.0;          // BPM
    bool playing = false;
    bool positionValid = false;
    double ppq = 0.0;              // song position in quarter notes at the block's first sample
    double barQuarters = 4.0;      // from the time signature, 4 if unknown
};

/// Reads a VST3 ProcessContext into a Transport. A template so that this header doesn't need the
/// VST3 SDK: any struct with the ProcessContext fields and flags works.
template <typename Context>
Transport transportFrom(const Context *context)
{
    Transport t;
    if (!context)
        return t;
    t.tempoValid = (context->state & Context::kTempoValid) != 0 && context->tempo > 0.0;
    if (t.tempoValid)
        t.tempo = context->tempo;
    t.playing = (context->state & Context::kPlaying) != 0;
    t.positionValid = (context->state & Context::kProjectTimeMusicValid) != 0;
    t.ppq = context->projectTimeMusic;
    if ((context->state & Context::kTimeSigValid) != 0 && context->timeSigNumerator > 0 && context->timeSigDenominator > 0)
        t.barQuarters = 4.0 * context->timeSigNumerator / context->timeSigDenominator;
    return t;
}

} // namespace lab::mi
