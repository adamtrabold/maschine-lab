// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH
// Modified 2026-12-18: stepped rows, List/Integer/Semitones/Cents/Number displays (see ParamTable.h).
// Modified 2026-12-21: namespace lab::params, ASCII texts (see ParamTable.h).

#include "params/ParamTable.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

namespace lab::params {

double toPlain(const ParamSpec &spec, double normalized)
{
    double v = std::clamp(normalized, 0.0, 1.0);
    if (spec.stepCount > 0)
        v = std::round(v * spec.stepCount) / spec.stepCount;
    switch (spec.scale) {
    case Scale::Exponential: return spec.min * std::pow(spec.max / spec.min, v);
    case Scale::Squared: return spec.min + v * v * (spec.max - spec.min);
    case Scale::Linear: break;
    }
    return spec.min + v * (spec.max - spec.min);
}

double toNormalized(const ParamSpec &spec, double plain)
{
    if (!(spec.max > spec.min))
        return 0.0;   // a row with a single value (e.g. Voices in a mono build)
    const double p = std::clamp(plain, spec.min, spec.max);
    if (spec.stepCount > 0 && spec.scale == Scale::Linear) {
        const double step = std::round((p - spec.min) / (spec.max - spec.min) * spec.stepCount);
        return step / spec.stepCount;
    }
    switch (spec.scale) {
    case Scale::Exponential: return std::log(p / spec.min) / std::log(spec.max / spec.min);
    case Scale::Squared: return std::sqrt((p - spec.min) / (spec.max - spec.min));
    case Scale::Linear: break;
    }
    return (p - spec.min) / (spec.max - spec.min);
}

void formatValue(const ParamSpec &spec, double normalized, char *text, size_t size)
{
    const double plain = toPlain(spec, normalized);
    if (spec.format) {
        spec.format(plain, text, size);
        return;
    }
    switch (spec.display) {
    case Display::Percent:
        // A bipolar row (min < 0) shows its sign: "+35 %", "-35 %", "0 %".
        if (spec.min < 0.0 && std::lround(plain * 100.0) != 0)
            snprintf(text, size, "%+.0f %%", plain * 100.0);
        else
            snprintf(text, size, "%.0f %%", std::fabs(plain) < 0.005 ? 0.0 : plain * 100.0);
        break;
    case Display::Frequency:
        // Round first, so that 999.6 Hz reads "1.0 kHz" and not "1000 Hz".
        if (std::round(plain) < 1000.0)
            snprintf(text, size, "%.0f Hz", plain);
        else
            snprintf(text, size, "%.1f kHz", plain / 1000.0);
        break;
    case Display::Time: {
        const double ms = plain * 1000.0;
        if (ms == 0.0)
            snprintf(text, size, "0 ms");
        else if (ms < 9.95)
            snprintf(text, size, "%.1f ms", ms);
        else if (std::round(ms) < 1000.0)
            snprintf(text, size, "%.0f ms", ms);
        else
            snprintf(text, size, "%.2f s", plain);
        break;
    }
    case Display::Milliseconds: snprintf(text, size, "%.0f ms", plain); break;
    case Display::Decibels:
        if (plain < 1e-5)
            snprintf(text, size, "-inf dB");
        else
            snprintf(text, size, "%.1f dB", 20.0 * std::log10(plain));
        break;
    case Display::List: {
        const long index = std::lround(plain - spec.min);
        if (spec.valueNames && index >= 0 && index <= spec.stepCount)
            snprintf(text, size, "%s", spec.valueNames[index]);
        else
            snprintf(text, size, "%ld", index);
        break;
    }
    case Display::Integer: {
        char units[16] = {};
        for (size_t i = 0; spec.units && spec.units[i] && i + 1 < sizeof(units); ++i)
            units[i] = static_cast<char>(spec.units[i]);
        snprintf(text, size, units[0] ? "%ld %s" : "%ld", std::lround(plain), units);
        break;
    }
    case Display::Semitones:
        // Stepped in whole semitones: "+7 st"; continuous: "+7.0 st".
        if (spec.stepCount > 0 && std::fabs((spec.max - spec.min) / spec.stepCount - 1.0) < 1e-9)
            snprintf(text, size, "%+.0f st", plain);
        else
            snprintf(text, size, "%+.1f st", plain);
        break;
    case Display::Cents: snprintf(text, size, "%+.0f ct", plain); break;
    case Display::Number: snprintf(text, size, "%.2f", plain); break;
    case Display::DecibelValue: snprintf(text, size, "%+.1f dB", plain); break;
    case Display::HertzFine: snprintf(text, size, "%.2f Hz", plain); break;
    }
}

bool parseValue(const ParamSpec &spec, const char *text, double &normalized)
{
    while (*text == ' ')
        ++text;
    if (spec.display == Display::List && spec.valueNames) {
        for (int32_t i = 0; i <= spec.stepCount; ++i) {
            if (strcasecmp(text, spec.valueNames[i]) == 0) {
                normalized = toNormalized(spec, spec.min + i);
                return true;
            }
        }
    }
    double plain = 0.0;
    const char *unit = text;
    if (spec.display == Display::Decibels && strncmp(text, "-inf", 4) == 0) {
        normalized = toNormalized(spec, 0.0);
        return true;
    }
    char *end = nullptr;
    const double number = strtod(text, &end);
    if (end == text || !std::isfinite(number))
        return false;
    unit = end;
    while (*unit == ' ')
        ++unit;

    switch (spec.display) {
    case Display::Percent: plain = number / 100.0; break;
    case Display::Frequency: plain = (*unit == 'k' || *unit == 'K') ? number * 1000.0 : number; break;
    case Display::Time: plain = (*unit == 's' || *unit == 'S') ? number : number / 1000.0; break;
    case Display::Milliseconds: plain = (*unit == 's' || *unit == 'S') ? number * 1000.0 : number; break;
    case Display::Decibels: plain = std::pow(10.0, number / 20.0); break;
    case Display::List:  // a list position given as a number counts from 0
        plain = spec.min + number;
        break;
    case Display::Integer:
    case Display::Semitones:
    case Display::Cents:
    case Display::Number:
    case Display::DecibelValue:
    case Display::HertzFine: plain = number; break;
    }
    normalized = toNormalized(spec, plain);
    return true;
}

int32_t listStableId(const ParamSpec &spec, int32_t position)
{
    return spec.valueIds ? spec.valueIds[position] : position;
}

int32_t listPosition(const ParamSpec &spec, int32_t stableId)
{
    for (int32_t i = 0; i <= spec.stepCount; ++i)
        if (listStableId(spec, i) == stableId)
            return i;
    return -1;
}

} // namespace lab::params
