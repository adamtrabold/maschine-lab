// SPDX-License-Identifier: MIT
//
// A name for a custom display function (ParamSpec::format), for the exported tables
// (ParamExport.h). On its own so that a list of names (e.g. engine/FormatNames.h) doesn't need
// the export code.

#pragma once

#include <cstddef>

namespace lab::params {

/// Names for the custom display functions (ParamSpec::format) that the JSON should name, e.g.
/// {lab::mi::formatRate, "rate"}. A row whose function is not listed is exported as "custom".
struct FormatName
{
    void (*format)(double plain, char *text, size_t size);
    const char *name;
};

} // namespace lab::params
