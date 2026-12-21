// SPDX-License-Identifier: MIT
//
// The custom display functions of the engine kit (engine/Modulation.h), by the name the exported
// tables use. A plug-in folder's export program passes them to lab::params::exportMain().

#pragma once

#include "engine/Modulation.h"

#include "params/FormatName.h"

namespace lab::mi {

inline constexpr lab::params::FormatName kFormatNames[] = {
    {formatRate, "rate"},
    {formatPitch, "pitch"},
    {formatNotePlain, "note"},
};

} // namespace lab::mi
