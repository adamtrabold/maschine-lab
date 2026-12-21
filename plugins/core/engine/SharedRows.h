// SPDX-License-Identifier: MIT
//
// The parameter rows of the features that the engine kit gives every plug-in (Random Mod, the
// ADSR, the LFO phase, Pitch / Note Base, pitch-bend range, the jacks), written once. A plug-in's
// table lists them like its own rows, with its own engine roles:
//
//     lab::params::concat(std::array{P{...}, P{...}},          // the plug-in's own rows
//                         lab::mi::rows::randomMod({kRoleWander, ...}),
//                         lab::mi::rows::envelope({kRoleEnvAttack, ...}), ...)
//
// Changing a row here changes it in every plug-in: the parameter export check (tests/param_tables)
// shows each table it touches.

#pragma once

#include "Modulation.h"
#include "Wander.h"

#include "params/ParamExport.h"
#include "params/ParamTable.h"

namespace lab::mi {

/// The custom display functions of the engine kit, by the name the exported tables use.
inline constexpr lab::params::FormatName kFormatNames[] = {
    {formatRate, "rate"},
    {formatPitch, "pitch"},
    {formatNotePlain, "note"},
};

} // namespace lab::mi
