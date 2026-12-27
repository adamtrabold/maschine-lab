// SPDX-License-Identifier: MIT
//
// The control layer that every engine shim repeats: knob smoothing per DSP block, reading a jack's
// four knobs, and which performance sources the jacks have
// taken. Plain C++, inlined into the engines (the arithmetic is exactly what the engines did
// before it moved here, 2026-12-21).
//
// An engine keeps its roles as two arrays indexed by its own Role enum: `targets` (what the table
// rows set, once per host block) and `smoothed` (what the DSP reads).

#pragma once

#include "engine/Modulation.h"

#include <cmath>

namespace lab::mi {

/// One block of the module's pot smoothing: smoothed += coefficient(role) * (target - smoothed),
/// or smoothed = target on the first block after a reset or a state load (`snap`, no glide).
/// `coefficient(role)` returns the module's per-block one-pole coefficient, 1 for "not smoothed".
template <typename Coefficient>
inline void smoothRoles(const float *targets, float *smoothed, int count, bool snap, Coefficient coefficient)
{
    for (int r = 0; r < count; ++r) {
        if (snap)
            smoothed[r] = targets[r];   // exact: no glide after loading a state or a reset
        else
            smoothed[r] += coefficient(r) * (targets[r] - smoothed[r]);
    }
}

/// A jack's knobs from the roles srcRole .. srcRole + 3 (Src, Amt, Shape, Rate). Amt is the
/// smoothed value (an attenuverter); the others are taken as set.
inline JackSettings readJack(const float *targets, const float *smoothed, int srcRole)
{
    JackSettings j;
    j.src = static_cast<int>(std::lround(targets[srcRole]));
    j.amt = smoothed[srcRole + 1];
    j.shape = static_cast<int>(std::lround(targets[srcRole + 2]));
    j.rate = targets[srcRole + 3];
    return j;
}

/// Which performance sources the jacks use: a source picked on any jack stops doing its default job.
struct JackUse
{
    bool strip = false, bend = false, pressure = false;
};
inline JackUse jackUse(const JackSettings *jacks, int count)
{
    JackUse use;
    for (int j = 0; j < count; ++j) {
        use.strip = use.strip || jacks[j].src == kSrcStrip;
        use.bend = use.bend || jacks[j].src == kSrcBend;
        use.pressure = use.pressure || jacks[j].src == kSrcPressure;
    }
    return use;
}

} // namespace lab::mi
