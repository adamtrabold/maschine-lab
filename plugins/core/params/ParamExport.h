// SPDX-License-Identifier: MIT
//
// Writes a plug-in's PluginInfo (identity, parameter table, knob pages) as JSON, for everything
// outside the plug-in that needs the same rows: the web page and its worklet, the tests, the docs.
// The file format is described in docs/STRUCTURE.md ("The exported tables").
//
// Each plug-in folder has a small program that calls exportMain() with its PluginInfo(s); CMake
// runs it at build time (lab_add_param_export) and ctest compares its output with the committed
// copy in tests/param_tables/, so a change to an ID, a range, a default or a name can't go
// unnoticed.

#pragma once

#include "params/FormatName.h"
#include "params/PluginInfo.h"

#include <initializer_list>
#include <span>
#include <string>

namespace lab::params {

/// The JSON text of one plug-in. Precondition: `info.displayOrder` is valid
/// (isValidDisplayOrder); exportJson() writes it as given. exportMain() checks it before calling
/// this, and each plug-in's *Params.h static_asserts it.
std::string exportJson(const PluginInfo &info, std::span<const FormatName> formats);

/// The main() of an export program:
///   <program> <dir>           writes <dir>/<slug>.json for each plug-in
///   <program> --check <dir>   compares with <dir>/<slug>.json; exit status 1 and the first
///                             differing line if any differs
int exportMain(int argc, char **argv, std::initializer_list<const PluginInfo *> plugins,
               std::span<const FormatName> formats);

} // namespace lab::params
