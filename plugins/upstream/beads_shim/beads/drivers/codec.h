// SPDX-License-Identifier: MIT
//
// Stand-in for Beads' audio-chip driver header, for building off the hardware. The firmware's
// gain_control.cc only needs the type of an input frame (two 32-bit integers) from it; the real
// header pulls in the STM32 vendor library. On the include path ahead of third_party/ for mi_beads.

#pragma once

#include <cstddef>
#include <cstdint>

namespace beads {

class Codec
{
public:
    struct Frame { int32_t l, r; };
};

} // namespace beads
