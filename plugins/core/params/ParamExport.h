// SPDX-License-Identifier: MIT
//
// Writes a plug-in's PluginInfo (identity, parameter table, knob pages) as JSON, for everything
// outside the plug-in that needs the same rows: the web page and its worklet, the tests, the docs.
// The file format is described in STRUCTURE.md ("The exported tables").
//
// Each plug-in folder has a small program that calls exportMain() with its PluginInfo(s); CMake
// runs it at build time (lab_add_param_export) and ctest compares its output with the committed
// copy in tests/param_tables/, so a change to an ID, a range, a default or a name can't go
// unnoticed.

#pragma once

#include "params/PluginInfo.h"

#include <initializer_list>
#include <span>
#include <string>

namespace lab::params {

/// Names for the custom display functions (ParamSpec::format) that the JSON should name, e.g.
/// {lab::mi::formatRate, "rate"}. A row whose function is not listed is exported as "custom".
struct FormatName
{
    void (*format)(double plain, char *text, size_t size);
    const char *name;
};

/// The JSON text of one plug-in.
std::string exportJson(const PluginInfo &info, std::span<const FormatName> formats);

/// The main() of an export program:
///   <program> <dir>           writes <dir>/<slug>.json for each plug-in
///   <program> --check <dir>   compares with <dir>/<slug>.json; exit status 1 and the first
///                             differing line if any differs
int exportMain(int argc, char **argv, std::initializer_list<const PluginInfo *> plugins,
               std::span<const FormatName> formats);

} // namespace lab::params
