// SPDX-License-Identifier: MIT
//
// Force-included into every mi_beads source. The TEST define, which selects portable C++ instead of
// ARM assembly in stmlib, also turns on a console print each time a wavetable grain is stolen
// (beads/dsp/wavetable_granular_player.h:56). That is file output on the audio thread, so it is
// compiled out here. No sound code is affected.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>

#define printf(...) ((void) 0)
