// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH
// Modified 2026-12-21: stateMagic() is params::fourCharCode() (params/PluginInfo.h), which the
// plug-ins' PluginInfo uses without the VST3 SDK.

#pragma once

#include "params/PluginInfo.h"

#include "pluginterfaces/base/ibstream.h"

#include <cstdint>
#include <span>

namespace lab::vst {

/// The state format that every plug-in of this repository writes with getState(). A host stores
/// these bytes in its projects, and a preset file holds them too, so the layout is permanent.
/// All fields are little-endian:
///
///     offset  size  field
///     0       4     magic: four ASCII characters that name the plug-in, e.g. "SPUR"
///     4       4     version, uint32: the plug-in's state version, from 1
///     8       4     count, uint32: the number of entries
///     12      12    entry 0: parameter ID (uint32), then its normalized value (float64)
///     24      12    entry 1
///     ...
///
/// The entries carry their parameter IDs so that a plug-in can add parameters without a new
/// version: a reader skips an ID it does not know, and a parameter with no entry keeps its
/// default. The version changes only when the meaning of a stored value changes, for example
/// a new range for an existing parameter.
///
/// A plug-in that saves more than its knobs writes sections after the entries (StateSection.h).

/// The magic for a four-character name, as it reads in a hex dump of the state. Kept for
/// tests/common_tests.cpp (NI's test of this format); plug-ins use params::fourCharCode() in their
/// PluginInfo.
constexpr uint32_t stateMagic(char a, char b, char c, char d) { return params::fourCharCode(a, b, c, d); }

/// Writes values[i] as the entry for parameter ID i. Returns false if the stream fails.
bool writeState(Steinberg::IBStream *stream, uint32_t magic, uint32_t version, std::span<const double> values);

/// Reads a state into `values`, where values[i] belongs to parameter ID i. The caller fills
/// `values` with the defaults first: only the entries present in the stream are overwritten,
/// each limited to 0..1. Returns false, with `values` in an unspecified state, if the magic is
/// not `magic` or the stream ends early. Does not judge `version`: the caller decides which
/// versions it accepts.
bool readState(Steinberg::IBStream *stream, uint32_t magic, uint32_t &version, std::span<double> values);

} // namespace lab::vst
