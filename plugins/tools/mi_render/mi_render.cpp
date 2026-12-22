// SPDX-License-Identifier: MIT
//
// mi_render: renders the unmodified Plaits / Rings DSP directly (no VST3, no resampling) at
// 48 kHz into a stereo 32-bit float WAV. The reference for comparing the plug-ins against
// upstream. Written for this project; it does not use upstream's GPL test drivers.
//
// It feeds the DSP the way the firmware does (plaits/plaits.cc + ui.cc, rings/rings.cc +
// cv_scaler.cc) with every pot fixed, which is also what the plug-ins do when no parameter moves,
// so a plug-in render at 48 kHz of the same settings should match sample for sample.
//
//   mi_render plaits --out f.wav [--seconds 3] [--engine 8] [--note 60] [--harmonics 0.5]
//                    [--timbre 0.5] [--morph 0.5] [--timbre-mod 0] [--fm-mod 0] [--morph-mod 0]
//                    [--decay 0.5] [--colour 0] [--trig "0,1.5"] [--gate 0.5] [--unpatched]
//                    [--no-correction] [--gain 0.125] [--level 0.7] [--level-pulse 8]
//       TRIG patched by default: a gate of --gate seconds at each --trig time. --unpatched leaves
//       TRIG unpatched (free-running). --no-correction skips the 47872 Hz pitch correction.
//       --timbre-cv v / --morph-cv v / --fm-cv st / --harmonics-cv v / --engine-cv v: that CV jack
//       patched with a constant (timbre/morph/fm also set the *_patched flag, as ui.cc does when
//       it detects a cable); the attenuverters are --timbre-mod / --morph-mod / --fm-mod.
//       --level v patches LEVEL with v while the gate is high (Plaits Gate mode), or, with
//       --level-pulse n, for n blocks from each trigger (Plaits Ping with Velocity > 0).
//       Output: -short/32768 * gain, OUT on both channels (Plaits: mono, gain 1/8).
//
//   mi_render rings --out f.wav [--seconds 3] [--model 0] [--poly 1] [--note 60]
//                   [--structure 0.5] [--brightness 0.5] [--damping 0.5] [--position 0.5]
//                   [--strum "0,1"] [--easter] [--in exciter.wav] [--tonic 60] [--fm 0]
//                   [--strike 0.5] [--dc-block]
//       Without --in: internal exciter, a strum at each --strum time (STRUM patched). Without
//       --tonic: tonic = note, note = 0 (V/OCT unpatched). With --tonic T: V/OCT patched,
//       tonic = T, note = --note - T (Rings). --strike a: a one-sample click of height a in the
//       input on each strum (Frings Vel Target Strike). With --in: external exciter from the left
//       channel of a 48 kHz WAV through rings.cc's noise gate, onset-detector strums.
//       --clip: hard clip at +-1.0 (rings.cc's Clip16), before --dc-block, as Frings's Clip On.
//       --dc-block: the plug-ins' 10 Hz first-order DC blocker on the outputs.
//       Output: OUT left, AUX right.

#include "plaits/dsp/dsp.h"
#include "plaits/dsp/voice.h"
#include "rings/dsp/dsp.h"
#include "rings/dsp/part.h"
#include "rings/dsp/string_synth_part.h"
#include "rings/dsp/strummer.h"
#include "stmlib/utils/buffer_allocator.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

std::map<std::string, std::string> parseArgs(int argc, char **argv, int first)
{
    std::map<std::string, std::string> args;
    for (int i = first; i < argc; ++i) {
        std::string key = argv[i];
        if (key.rfind("--", 0) != 0) {
            fprintf(stderr, "unexpected argument %s\n", argv[i]);
            exit(1);
        }
        key = key.substr(2);
        if (key == "unpatched" || key == "no-correction" || key == "easter" || key == "dc-block" || key == "clip")
            args[key] = "1";
        else if (i + 1 < argc)
            args[key] = argv[++i];
    }
    return args;
}

double num(const std::map<std::string, std::string> &a, const char *key, double fallback)
{
    auto it = a.find(key);
    return it == a.end() ? fallback : atof(it->second.c_str());
}

std::vector<double> times(const std::map<std::string, std::string> &a, const char *key, const char *fallback)
{
    std::vector<double> t;
    auto it = a.find(key);
    std::string s = it == a.end() ? fallback : it->second;
    size_t pos = 0;
    while (pos < s.size()) {
        size_t comma = s.find(',', pos);
        t.push_back(atof(s.substr(pos, comma - pos).c_str()));
        if (comma == std::string::npos)
            break;
        pos = comma + 1;
    }
    return t;
}

bool writeWav(const std::string &path, const std::vector<float> &interleaved)
{
    FILE *f = fopen(path.c_str(), "wb");
    if (!f)
        return false;
    const uint32_t rate = 48000, bytes = static_cast<uint32_t>(interleaved.size() * 4);
    auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
    fwrite("RIFF", 1, 4, f); u32(36 + bytes); fwrite("WAVEfmt ", 1, 8, f); u32(16);
    u16(3); u16(2); u32(rate); u32(rate * 8); u16(8); u16(32);
    fwrite("data", 1, 4, f); u32(bytes);
    fwrite(interleaved.data(), 4, interleaved.size(), f);
    fclose(f);
    return true;
}

std::vector<float> readWavLeft48k(const std::string &path)
{
    std::vector<float> left;
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return left;
    std::vector<uint8_t> d;
    uint8_t buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        d.insert(d.end(), buf, buf + n);
    fclose(f);
    size_t i = 12;
    uint16_t channels = 0, format = 0, bits = 0;
    uint32_t rate = 0;
    while (i + 8 <= d.size()) {
        uint32_t size;
        memcpy(&size, &d[i + 4], 4);
        if (!memcmp(&d[i], "fmt ", 4)) {
            memcpy(&format, &d[i + 8], 2);
            memcpy(&channels, &d[i + 10], 2);
            memcpy(&rate, &d[i + 12], 4);
            memcpy(&bits, &d[i + 22], 2);
        } else if (!memcmp(&d[i], "data", 4)) {
            if (format != 3 || bits != 32 || rate != 48000) {
                fprintf(stderr, "%s: need 48 kHz 32-bit float\n", path.c_str());
                exit(1);
            }
            const size_t frames = size / (4 * channels);
            left.resize(frames);
            for (size_t k = 0; k < frames; ++k)
                memcpy(&left[k], &d[i + 8 + k * 4 * channels], 4);
            return left;
        }
        i += 8 + size + (size & 1);
    }
    return left;
}

int renderPlaits(const std::map<std::string, std::string> &a)
{
    const size_t kBlock = plaits::kBlockSize;
    const double seconds = num(a, "seconds", 3);
    const size_t frames = static_cast<size_t>(seconds * 48000) / kBlock * kBlock;

    // Static, as in plaits.cc: zero bytes before Init(), which Init() relies on.
    static plaits::Voice voiceObject;
    plaits::Voice *voice = &voiceObject;
    alignas(16) static char ram[16384];
    stmlib::BufferAllocator allocator(ram, sizeof(ram));
    voice->Init(&allocator);

    plaits::Patch patch{};
    patch.engine = static_cast<int>(num(a, "engine", 8));
    patch.note = 0.f;
    patch.harmonics = num(a, "harmonics", 0.5);
    patch.timbre = num(a, "timbre", 0.5);
    patch.morph = num(a, "morph", 0.5);
    patch.timbre_modulation_amount = num(a, "timbre-mod", 0);
    patch.frequency_modulation_amount = num(a, "fm-mod", 0);
    patch.morph_modulation_amount = num(a, "morph-mod", 0);
    patch.decay = num(a, "decay", 0.5);
    patch.lpg_colour = num(a, "colour", 0);

    const bool unpatched = a.count("unpatched") > 0;
    const float correction = a.count("no-correction")
                                 ? 0.f
                                 : -12.f * std::log2(plaits::kSampleRate / plaits::kCorrectedSampleRate);
    const float note = static_cast<float>(num(a, "note", 60)) + correction;
    const std::vector<double> trig = times(a, "trig", "0");
    const double gate = num(a, "gate", 0.5);
    const float gain = static_cast<float>(num(a, "gain", 0.125));
    const bool levelPatched = a.count("level") > 0;
    const float level = static_cast<float>(num(a, "level", 0));
    const int pulse = static_cast<int>(num(a, "level-pulse", 0));

    std::vector<float> out(frames * 2);
    plaits::Voice::Frame block[plaits::kMaxBlockSize];
    float pitchLp = note;
    for (size_t pos = 0; pos < frames; pos += kBlock) {
        const double t = static_cast<double>(pos) / 48000.0;
        bool high = false, inPulse = false;
        for (double t0 : trig) {
            high = high || (t >= t0 && t < t0 + gate);
            inPulse = inPulse || (t >= t0 && t < t0 + pulse * kBlock / 48000.0 - 1e-9);
        }
        plaits::Modulations m{};
        pitchLp += 0.7f * (note - pitchLp);
        m.note = pitchLp;
        m.trigger_patched = !unpatched;
        m.trigger = high ? 1.f : 0.f;
        m.level_patched = levelPatched;
        m.level = !levelPatched ? 0.f : (pulse > 0 ? (inPulse ? level : 0.f) : (high ? level : 0.f));
        // --cv-div d: each of these three CVs is divided by d in float (the plug-ins' attenuverter
        // compensation, to compare bit for bit); --fm-cv-gain g multiplies the FM CV first.
        const float cvDiv = static_cast<float>(num(a, "cv-div", 1));
        const float fmGain = static_cast<float>(num(a, "fm-cv-gain", 1));
        if (a.count("timbre-cv")) { m.timbre_patched = true; m.timbre = static_cast<float>(num(a, "timbre-cv", 0)) / cvDiv; }
        if (a.count("morph-cv")) { m.morph_patched = true; m.morph = static_cast<float>(num(a, "morph-cv", 0)) / cvDiv; }
        if (a.count("fm-cv")) { m.frequency_patched = true; m.frequency = fmGain * static_cast<float>(num(a, "fm-cv", 0)) / cvDiv; }
        m.harmonics = static_cast<float>(num(a, "harmonics-cv", 0));
        m.engine = static_cast<float>(num(a, "engine-cv", 0));
        voice->Render(patch, m, block, kBlock);
        for (size_t s = 0; s < kBlock; ++s) {
            const float v = -static_cast<float>(block[s].out) / 32768.f * gain;
            out[2 * (pos + s)] = out[2 * (pos + s) + 1] = v;
        }
    }
    return writeWav(a.at("out"), out) ? 0 : 1;
}

int renderRings(const std::map<std::string, std::string> &a)
{
    const size_t kBlock = rings::kMaxBlockSize;
    const double seconds = num(a, "seconds", 3);
    const size_t frames = static_cast<size_t>(seconds * 48000) / kBlock * kBlock;

    static uint16_t reverb[32768];
    // Static, as in rings.cc: zero bytes before Init(), which Init() relies on.
    static rings::Part partObject;
    static rings::StringSynthPart synthObject;
    static rings::Strummer strummerObject;
    rings::Part *part = &partObject;
    rings::StringSynthPart *synth = &synthObject;
    rings::Strummer *strummer = &strummerObject;
    strummer->Init(0.01f, rings::kSampleRate / rings::kMaxBlockSize);
    part->Init(reverb);
    synth->Init(reverb);
    const int poly = static_cast<int>(num(a, "poly", 1));
    const int model = static_cast<int>(num(a, "model", 0));
    part->set_polyphony(poly);
    synth->set_polyphony(poly);
    part->set_model(static_cast<rings::ResonatorModel>(model));
    synth->set_fx(static_cast<rings::FxType>(model));
    const bool easter = a.count("easter") > 0;

    rings::Patch patch;
    const float structure = static_cast<float>(num(a, "structure", 0.5));
    patch.structure = std::min(structure, 0.9995f);
    patch.brightness = num(a, "brightness", 0.5);
    patch.damping = num(a, "damping", 0.5);
    patch.position = num(a, "position", 0.5);

    std::vector<float> exciter;
    const bool external = a.count("in") > 0;
    if (external)
        exciter = readWavLeft48k(a.at("in"));
    const std::vector<double> strums = times(a, "strum", "0");
    const float noteIn = static_cast<float>(num(a, "note", 60));
    const bool patched = a.count("tonic") > 0;
    const float tonic = patched ? static_cast<float>(num(a, "tonic", 60)) : noteIn;
    const float fm = static_cast<float>(num(a, "fm", 0));
    const float strike = static_cast<float>(num(a, "strike", 0));
    const bool dcBlock = a.count("dc-block") > 0;
    const bool clip = a.count("clip") > 0;
    float dcX[2] = {}, dcY[2] = {};

    std::vector<float> outBuf(frames * 2);
    float in[rings::kMaxBlockSize], out[rings::kMaxBlockSize], aux[rings::kMaxBlockSize];
    float inLevel = 0.f;
    int32_t chordState = 0;
    for (size_t pos = 0; pos < frames; pos += kBlock) {
        const double t0 = static_cast<double>(pos) / 48000.0, t1 = static_cast<double>(pos + kBlock) / 48000.0;
        for (size_t s = 0; s < kBlock; ++s) {
            // The codec clips the input at full scale (as the plug-in, REVIEW4 B1).
            float sample = external && pos + s < exciter.size() ? std::clamp(exciter[pos + s], -1.f, 1.f) : 0.f;
            if (external) {   // rings.cc noise gate
                const float error = sample * sample - inLevel;
                inLevel += error * (error > 0.0f ? 0.1f : 0.0001f);
                const float g = inLevel <= 0.00003f ? (1.0f / 0.00003f) * inLevel : 1.0f;
                sample *= g;
            }
            in[s] = sample;
        }
        rings::PerformanceState ps;
        ps.fm = fm;
        ps.tonic = tonic;
        ps.note = patched ? noteIn - tonic : 0.f;
        ps.internal_note = !patched;
        ps.internal_exciter = !external;
        ps.internal_strum = external;
        ps.strum = false;
        if (!external)
            for (double t : strums)
                ps.strum = ps.strum || (t >= t0 && t < t1);
        if (ps.strum && strike > 0.f)
            in[0] = strike;
        float chord = structure * static_cast<float>(rings::kNumChords - 1);
        const float h = chord - static_cast<float>(chordState) > 0.0f ? -0.1f : +0.1f;
        chordState = std::clamp(static_cast<int32_t>(chord + h + 0.5f), 0, rings::kNumChords - 1);
        ps.chord = chordState;
        if (easter) {
            strummer->Process(nullptr, kBlock, &ps);
            synth->Process(ps, patch, in, out, aux, kBlock);
        } else {
            strummer->Process(in, kBlock, &ps);
            part->Process(ps, patch, in, out, aux, kBlock);
        }
        const float r = 1.f - 2.f * 3.14159265f * 10.f / 48000.f;
        for (size_t s = 0; s < kBlock; ++s) {
            float l = out[s], rr = aux[s];
            if (clip) {
                l = std::clamp(l, -1.f, 1.f);
                rr = std::clamp(rr, -1.f, 1.f);
            }
            if (dcBlock) {
                dcY[0] = l - dcX[0] + r * dcY[0];
                dcX[0] = l;
                dcY[1] = rr - dcX[1] + r * dcY[1];
                dcX[1] = rr;
                l = dcY[0];
                rr = dcY[1];
            }
            outBuf[2 * (pos + s)] = l;
            outBuf[2 * (pos + s) + 1] = rr;
        }
    }
    return writeWav(a.at("out"), outBuf) ? 0 : 1;
}

} // namespace

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: mi_render plaits|rings --out file.wav [options]   (see the source)\n");
        return 1;
    }
    const auto args = parseArgs(argc, argv, 2);
    if (!args.count("out")) {
        fprintf(stderr, "--out is required\n");
        return 1;
    }
    // As the plug-ins: flush denormals (x86; the STM32 firmware does not have this mode on).
#if defined(__SSE__)
    __builtin_ia32_ldmxcsr(__builtin_ia32_stmxcsr() | 0x8040);
#endif
    const std::string which = argv[1];
    if (which == "plaits")
        return renderPlaits(args);
    if (which == "rings")
        return renderRings(args);
    fprintf(stderr, "unknown DSP %s\n", which.c_str());
    return 1;
}
