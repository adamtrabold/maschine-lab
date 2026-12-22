// SPDX-License-Identifier: MIT
//
// Everything that says what a plug-in is, in one place, as plain data: its names, its VST3 class
// ID, its state format, its parameter table and its knob order. The plug-in class (core/vst) and
// the parameter export (ParamExport.h) both read it, so the host, a saved project, the tests and
// the web page all see the same values.
//
// Fixed once a version is shared (see STRUCTURE.md, "What never changes"): classId, stateMagic,
// the row order of `params` (a row's index is its parameter ID) and the meaning of a stored value
// (change that only with a new stateVersion and a migration).

#pragma once

#include "params/ParamTable.h"

#include <cstddef>
#include <cstdint>
#include <span>

namespace lab::params {

/// The vendor name of every plug-in in this repository, as the host lists it. A test-build name
/// (owner decision 2026-12-18, NOTES.md "Names"): to change before publishing, here, once.
inline constexpr const char *kVendor = "WIP Lab";

/// Four ASCII characters as a 32-bit value, the first in the lowest byte, so that it reads as
/// text in a hex dump of a state (e.g. "PLTS").
constexpr uint32_t fourCharCode(char a, char b, char c, char d)
{
    return static_cast<uint32_t>(static_cast<uint8_t>(a)) | static_cast<uint32_t>(static_cast<uint8_t>(b)) << 8
           | static_cast<uint32_t>(static_cast<uint8_t>(c)) << 16 | static_cast<uint32_t>(static_cast<uint8_t>(d)) << 24;
}

struct PluginInfo
{
    const char *slug;          // a file-name-safe key, e.g. "frings-fx": names the exported table
    const char *name;          // what the host lists
    const char *vendor;
    const char *category;      // VST3 sub-categories, e.g. "Instrument|Synth" or "Fx|Modulation"
    bool effect;               // true: a stereo (or mono) audio input; false: an instrument
    uint32_t classId[4];       // the VST3 class ID as four 32-bit words (FUID order)
    uint32_t stateMagic;       // fourCharCode(...): the first four bytes of every saved state
    uint32_t stateVersion;     // raised only when a stored value changes its meaning
    std::span<const ParamSpec> params;        // the table; index = parameter ID
    std::span<const uint32_t> displayOrder;   // knob order (8 per page), as IDs; empty = ID order
};

/// True if `order` is empty (the knobs in ID order) or lists every ID 0..count-1 exactly once.
/// Anything else is an error, not a fallback: the plug-in class refuses to initialize
/// (ParamEffect) and the parameter export refuses to write the table, so the build fails. A
/// plug-in can also check its own order at compile time:
///     static_assert(lab::params::isValidDisplayOrder(kDisplayOrder, kNumParams));
constexpr bool isValidDisplayOrder(std::span<const uint32_t> order, size_t count)
{
    if (order.empty())
        return true;
    if (order.size() != count)
        return false;
    for (size_t i = 0; i < order.size(); ++i) {
        if (order[i] >= count)
            return false;
        for (size_t j = 0; j < i; ++j)
            if (order[j] == order[i])
                return false;
    }
    return true;
}

} // namespace lab::params
