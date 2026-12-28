// SPDX-License-Identifier: MIT
//
// Stand-in for stmlib/utils/random.h, for mi_beads only (ahead of third_party/ on its include
// path). Same generator and numbers (but see GetFloat), with one state per thread instead of one for the whole
// process. The engine shim (plugins/beads) loads its own instance's state before each DSP call and
// takes it back after, so instances don't disturb each other's dice, on one thread or on several.
//
// initial-exec: the plug-in is loaded with dlopen, and the default model may allocate the variable on
// a thread's first use, which could be the audio thread. This one is set up when the library loads.

#ifndef STMLIB_UTILS_RANDOM_H_
#define STMLIB_UTILS_RANDOM_H_

#include "stmlib/stmlib.h"

namespace stmlib {

class Random
{
public:
    static uint32_t state() { return rng_state_; }
    static void Seed(uint32_t seed) { rng_state_ = seed; }
    static uint32_t GetWord()
    {
        rng_state_ = static_cast<uint32_t>(rng_state_ * 1664525UL + 1013904223UL);
        return rng_state_;
    }
    static int16_t GetSample() { return static_cast<int16_t>(GetWord() >> 16); }
    /// Below 1. Upstream's rounds 128 of the 4294967296 words up to exactly 1, which on one setting reads
    /// past a table (archive/design/beads/tech.md, "Faults to guard").
    static float GetFloat()
    {
        const float x = static_cast<float>(GetWord()) / 4294967296.0f;
        return x < 1.0f ? x : 0x1.fffffep-1f;
    }

private:
#if defined(__linux__)
    __attribute__((tls_model("initial-exec")))
#endif
    static inline thread_local uint32_t rng_state_ = 0x21;
};

} // namespace stmlib

#endif // STMLIB_UTILS_RANDOM_H_
