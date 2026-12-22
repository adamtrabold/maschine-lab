// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH
// Modified 2026-12-18 for the Plaits/Rings ports: stepped and list parameters (stepCount,
// valueNames), more display kinds, and the `role` field that ties a row to an engine input.
// Rows written for the original struct still compile unchanged (the new fields default).
// Modified 2026-12-21: moved from common/vst to core/params, namespace lab::params, and the texts are
// plain ASCII `const char *` instead of VST3's UTF-16 TChar, so the table no longer depends on the
// VST3 SDK and the web build and the tools can read the same rows (STRUCTURE.md).

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace lab::params {

/// How a normalized value (0..1) maps to the plain value in the parameter's unit.
enum class Scale {
    Linear,       // min + v * (max - min)
    Exponential,  // min * (max / min)^v: equal knob travel per octave, for frequencies and times
    Squared,      // v^2: for a gain shown in decibels, so the knob is not crowded near silence
};

/// How the plain value reads on a display.
enum class Display {
    Percent,       // plain 0..1 as "35 %" (and -1..1 as "-35 %")
    Frequency,     // plain in Hz as "250 Hz" or "1.2 kHz"
    Time,          // plain in seconds as "12 ms" or "1.20 s"
    Milliseconds,  // plain in milliseconds as "320 ms", in that unit at any size
    Decibels,      // plain as a gain: "-6.0 dB", and "-inf dB" for 0
    // Added for the Mutable ports:
    List,          // stepped: valueNames[index], index = round(plain - min)
    Integer,       // plain as a whole number, then the units string if any: "4", "12 st"
    Semitones,     // plain in semitones as "+7.0 st" / "-12.0 st"
    Cents,         // plain in cents as "+15 ct"
    Number,        // plain as "0.50"
    DecibelValue,  // plain already in dB, as "+3.0 dB"
    HertzFine,     // plain in Hz as "0.50 Hz"
};

/// One row of a plug-in's parameter table. The index of the row in the table is its VST3
/// parameter ID, and the ID is what a saved state and a host's automation refer to: append rows, never
/// reorder or remove them once a version has shipped.
struct ParamSpec
{
    // ASCII. The VST3 side converts them to the host's UTF-16 (ParamEffect::initialize).
    const char *title;
    const char *shortTitle;
    const char *units;    // for ParameterInfo::units. Empty if the unit changes with the value
    Scale scale;
    Display display;
    double min;           // plain
    double max;           // plain
    double defaultPlain;

    /// 0: continuous. N > 0: N + 1 discrete values min, min + (max-min)/N, ..., max. Reported to the
    /// host as ParameterInfo::stepCount. A List or Integer row needs stepCount = max - min.
    int32_t stepCount = 0;
    /// Display::List only: stepCount + 1 ASCII names, one per step.
    const char *const *valueNames = nullptr;
    /// What the row drives in the plug-in's engine, as the engine's own role enum. -1: nothing.
    int32_t role = -1;
    /// Display::List only, optional: a stable ID per list position (stepCount + 1 entries, each
    /// 0..kMaxStableId). The state saves a List row by this ID, not by its position, so a later
    /// version may reorder or extend the list without breaking saved projects. nullptr: the ID is
    /// the position.
    const int32_t *valueIds = nullptr;
    /// Optional: writes the display text of a plain value itself (e.g. "Key" / "G1", "1/4 dot" /
    /// "0.50 Hz"). Takes precedence over `display`, which still decides how text is parsed back.
    void (*format)(double plain, char *text, size_t size) = nullptr;
};

/// The most rows a table may have. The VST3 side keeps the values in fixed arrays of this size, so
/// that neither the audio thread nor a state load allocates. Plates uses 53 (54 with the page-1
/// Patch row): 10 rows of headroom. Raising it costs 8 bytes per row per instance and nothing else;
/// each table checks itself against it (static_assert next to the table).
constexpr size_t kMaxParams = 64;

/// Joins groups of rows into one table, in the order given (like [...a, ...b] in JavaScript), so
/// that rows shared by several plug-ins can be written once (engine/SharedRows.h):
///     inline const auto kParams = concat(std::array{P{...}, P{...}}, rows::envelope({...}));
template <size_t... N>
constexpr std::array<ParamSpec, (N + ...)> concat(const std::array<ParamSpec, N> &...groups)
{
    std::array<ParamSpec, (N + ...)> table{};
    size_t i = 0;
    ((void)[&] {
         for (const ParamSpec &row : groups)
             table[i++] = row;
     }(),
     ...);
    return table;
}

/// List rows are stored in the state as stableId / kMaxStableId (see ParamEffect::getState).
constexpr int32_t kMaxStableId = 1023;

/// The stable ID of a List row's position, and back (-1 if no position has that ID).
int32_t listStableId(const ParamSpec &spec, int32_t position);
int32_t listPosition(const ParamSpec &spec, int32_t stableId);

double toPlain(const ParamSpec &spec, double normalized);
double toNormalized(const ParamSpec &spec, double plain);

/// Writes the display text of a normalized value, unit included, as ASCII.
void formatValue(const ParamSpec &spec, double normalized, char *text, size_t size);

/// Reads a text such as "1.2 kHz", "350", "12ms" or "-inf dB" back into a normalized value.
/// A number without a unit counts in the unit that formatValue() uses for small values
/// (%, Hz, ms, dB). A List row also accepts one of its names (case-insensitive).
/// Returns false if the text does not start with a number (or name a List entry).
bool parseValue(const ParamSpec &spec, const char *text, double &normalized);

} // namespace lab::params
