// SPDX-License-Identifier: MIT

#include "params/ParamExport.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

namespace lab::params {

namespace {

std::string quoted(const char *text)
{
    std::string out = "\"";
    for (const char *c = text ? text : ""; *c; ++c) {
        const unsigned char u = static_cast<unsigned char>(*c);
        if (*c == '"' || *c == '\\') {
            out += '\\';
            out += *c;
        } else if (u < 0x20) {
            char escaped[8];
            snprintf(escaped, sizeof(escaped), "\\u%04x", u);
            out += escaped;
        } else {
            out += *c;
        }
    }
    return out + "\"";
}

// Shortest text that reads back as the same double (JSON has no NaN/inf; the tables have none).
std::string number(double value)
{
    char text[32];
    for (int digits = 1; digits <= 17; ++digits) {
        snprintf(text, sizeof(text), "%.*g", digits, value);
        if (std::strtod(text, nullptr) == value)
            break;
    }
    return text;
}

const char *scaleName(Scale scale)
{
    switch (scale) {
    case Scale::Linear: return "linear";
    case Scale::Exponential: return "exponential";
    case Scale::Squared: return "squared";
    }
    return "?";
}

const char *displayName(Display display)
{
    switch (display) {
    case Display::Percent: return "percent";
    case Display::Frequency: return "frequency";
    case Display::Time: return "time";
    case Display::Milliseconds: return "milliseconds";
    case Display::Decibels: return "decibels";
    case Display::List: return "list";
    case Display::Integer: return "integer";
    case Display::Semitones: return "semitones";
    case Display::Cents: return "cents";
    case Display::Number: return "number";
    case Display::DecibelValue: return "decibelValue";
    case Display::HertzFine: return "hertzFine";
    }
    return "?";
}

std::string text(const ParamSpec &spec, double normalized)
{
    char buffer[64];
    formatValue(spec, normalized, buffer, sizeof(buffer));
    return buffer;
}

} // namespace

std::string exportJson(const PluginInfo &info, std::span<const FormatName> formats)
{
    std::ostringstream o;
    char classId[40];
    snprintf(classId, sizeof(classId), "%08X%08X%08X%08X", info.classId[0], info.classId[1], info.classId[2],
             info.classId[3]);
    const char magic[5] = {static_cast<char>(info.stateMagic & 0xff), static_cast<char>(info.stateMagic >> 8 & 0xff),
                           static_cast<char>(info.stateMagic >> 16 & 0xff), static_cast<char>(info.stateMagic >> 24), 0};
    o << "{\n";
    o << "  \"format\": \"lab-param-table/1\",\n";
    o << "  \"slug\": " << quoted(info.slug) << ",\n";
    o << "  \"name\": " << quoted(info.name) << ",\n";
    o << "  \"vendor\": " << quoted(info.vendor) << ",\n";
    o << "  \"category\": " << quoted(info.category) << ",\n";
    o << "  \"kind\": " << quoted(info.effect ? "effect" : "instrument") << ",\n";
    o << "  \"classId\": " << quoted(classId) << ",\n";
    o << "  \"stateMagic\": " << quoted(magic) << ",\n";
    o << "  \"stateVersion\": " << info.stateVersion << ",\n";

    // Knob position of every ID: page and slot, 8 slots per page, both from 1.
    const size_t count = info.params.size();
    std::string order = "[";
    for (size_t i = 0; i < count; ++i) {
        const uint32_t id = info.displayOrder.empty() ? static_cast<uint32_t>(i) : info.displayOrder[i];
        order += (i ? ", " : "") + std::to_string(id);
    }
    o << "  \"displayOrder\": " << order << "],\n";
    o << "  \"params\": [";
    for (size_t id = 0; id < count; ++id) {
        const ParamSpec &spec = info.params[id];
        size_t position = id;
        for (size_t i = 0; i < info.displayOrder.size(); ++i)
            if (info.displayOrder[i] == id)
                position = i;
        const char *format = nullptr;
        if (spec.format) {
            format = "custom";
            for (const FormatName &f : formats)
                if (f.format == spec.format)
                    format = f.name;
        }
        o << (id ? "," : "") << "\n    {";
        o << "\"id\": " << id;
        o << ", \"page\": " << position / 8 + 1 << ", \"slot\": " << position % 8 + 1;
        o << ", \"title\": " << quoted(spec.title);
        o << ", \"shortTitle\": " << quoted(spec.shortTitle);
        o << ", \"units\": " << quoted(spec.units);
        o << ",\n     \"scale\": " << quoted(scaleName(spec.scale));
        o << ", \"display\": " << quoted(displayName(spec.display));
        if (format)
            o << ", \"formatter\": " << quoted(format);
        o << ", \"min\": " << number(spec.min) << ", \"max\": " << number(spec.max);
        o << ", \"default\": " << number(spec.defaultPlain);
        o << ", \"defaultNormalized\": " << number(toNormalized(spec, spec.defaultPlain));
        o << ", \"stepCount\": " << spec.stepCount << ", \"role\": " << spec.role;
        if (spec.stepCount > 0 && spec.stepCount <= 255) {
            // The display text of every step, as the host shows it.
            o << ",\n     \"texts\": [";
            for (int32_t step = 0; step <= spec.stepCount; ++step)
                o << (step ? ", " : "") << quoted(text(spec, static_cast<double>(step) / spec.stepCount).c_str());
            o << "]";
        }
        if (spec.display == Display::List) {
            o << ",\n     \"stableIds\": [";
            for (int32_t step = 0; step <= spec.stepCount; ++step)
                o << (step ? ", " : "") << listStableId(spec, step);
            o << "]";
        }
        o << "}";
    }
    o << "\n  ]\n}\n";
    return o.str();
}

int exportMain(int argc, char **argv, std::initializer_list<const PluginInfo *> plugins,
               std::span<const FormatName> formats)
{
    const bool check = argc == 3 && std::strcmp(argv[1], "--check") == 0;
    if (!(argc == 2 || check)) {
        fprintf(stderr, "usage: %s <dir> | --check <dir>\n", argv[0]);
        return 2;
    }
    const std::string dir = argv[check ? 2 : 1];
    int status = 0;
    for (const PluginInfo *info : plugins) {
        if (!isValidDisplayOrder(info->displayOrder, info->params.size())) {
            fprintf(stderr, "%s: displayOrder must be empty or list every parameter ID once (%zu IDs)\n", info->slug,
                    info->params.size());
            status = 1;
            continue;
        }
        const std::string path = dir + "/" + info->slug + ".json";
        const std::string json = exportJson(*info, formats);
        if (!check) {
            std::ofstream file(path, std::ios::binary);
            file << json;
            if (!file) {
                fprintf(stderr, "%s: cannot write\n", path.c_str());
                status = 1;
            }
            continue;
        }
        std::ifstream file(path, std::ios::binary);
        std::stringstream stored;
        stored << file.rdbuf();
        if (!file) {
            printf("%s: missing\n", path.c_str());
            status = 1;
        } else if (stored.str() != json) {
            std::istringstream a(stored.str()), b(json);
            std::string la, lb;
            int line = 1;
            while (std::getline(a, la) && std::getline(b, lb) && la == lb)
                ++line;
            printf("%s differs from the table at line %d:\n  committed: %s\n  table:     %s\n", path.c_str(), line,
                   la.c_str(), lb.c_str());
            status = 1;
        } else {
            printf("%s: identical\n", path.c_str());
        }
    }
    return status;
}

} // namespace lab::params
