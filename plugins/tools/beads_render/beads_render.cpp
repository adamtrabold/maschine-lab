// SPDX-License-Identifier: MIT
//
// beads_render: renders the unmodified Beads DSP directly (no VST3) into a stereo 32-bit float WAV.
// The reference for comparing a future plug-in against upstream, and the CPU bench of the spike.
//
// It feeds the DSP the way the firmware does (beads/beads.cc, cv_reader.cc/.h, ui.cc, settings.cc),
// one control block every 1/4000 s: 12 samples at 48 kHz, 8 at 32 kHz, 6 at 24 kHz. The input gain
// stage is upstream's own gain_control.cc.
//
//   beads_render granular|synth --out f.wav [options]
//
//   Sound      --quality 3      0 dirty tape (24 kHz), 1 clean tape (48), 2 vintage digital (32),
//                               3 digital (48); the synth always runs at 48 kHz
//              --seconds 4      --random 33 (seed of upstream's random generator)
//   Input      --in f.wav       float32 WAV at the quality's own rate; without it, a test signal
//              --test-input stereo|same|silence     stereo (default): different notes left / right
//              --right-unpatched                    mono: the firmware's one-cable case
//              --gain 0         0 = auto-gain, 1..255 = the hidden manual gain
//   Pots, 0..1 as on the panel, 0.5 = noon:
//              --time --size --shape --pitch --density --feedback --dry-wet --reverb
//              --time-amount --size-amount --shape-amount --pitch-amount   (attenuverters)
//   CVs, volts; giving one patches the jack:
//              --time-cv --size-cv --shape-cv --pitch-cv --density-cv --assign-cv
//              --assign-dest 0  0 feedback, 1 dry/wet, 2 reverb, 3 all, by --assign-amounts a,b,c (0..255)
//   SEED       --seed-button locked|off   --seed-press "1:1.1,2:2.1" (held between the times)
//              --seed-hz f [--seed-width 0.5]  or  --seed-at "0.5,1"  (5 ms pulses): SEED patched
//   FREEZE     --freeze "1:2,3:4"          on between the times
//   Other      --gate-out  --mono-grains (advanced)  --quality-at t:q[:gap] (gap: seconds of silence;
//              the firmware mutes for 0.25)  --trim-at t (advanced)
//              --bench (time the DSP, no file needed)   --poison n (fill the DSP objects with byte n)
//
// The output file has the quality's own sample rate. Output: clipped to full scale as the firmware does.

#include "beads/dsp/processor.h"
#include <cstdio>   // upstream's synth header prints under TEST; see upstream/beads_shim
#include "beads/dsp/synth.h"
#include "beads/gain_control.h"
#include "stmlib/dsp/hysteresis_filter.h"
#include "stmlib/utils/random.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <new>
#include <string>
#include <utility>
#include <vector>

namespace {

using Args = std::map<std::string, std::string>;
using Spans = std::vector<std::pair<double, double>>;

constexpr int kBlockRate = 4000;        // beads.cc:49
constexpr size_t kMaxBlock = 12;
constexpr size_t kBankBytes = 256 * 1024;
constexpr int kSeedDelayBlocks = 10;    // beads.cc: SEED is read 2.5 ms late, so the CVs have settled

[[noreturn]] void fail(const std::string &message)
{
    fprintf(stderr, "beads_render: %s\n", message.c_str());
    exit(1);
}

Args parseArgs(int argc, char **argv, int first)
{
    Args args;
    for (int i = first; i < argc; ++i) {
        std::string key = argv[i];
        if (key.rfind("--", 0) != 0)
            fail("unexpected argument " + key);
        key = key.substr(2);
        if (key == "right-unpatched" || key == "gate-out" || key == "mono-grains" || key == "bench")
            args[key] = "1";
        else if (i + 1 < argc)
            args[key] = argv[++i];
        else
            fail("no value for --" + key);
    }
    return args;
}

float num(const Args &a, const std::string &key, double fallback)
{
    auto it = a.find(key);
    return static_cast<float>(it == a.end() ? fallback : atof(it->second.c_str()));
}

std::string text(const Args &a, const char *key, const char *fallback)
{
    auto it = a.find(key);
    return it == a.end() ? fallback : it->second;
}

/// Numbers separated by `separator`.
std::vector<double> numbers(const std::string &s, char separator)
{
    std::vector<double> out;
    for (size_t pos = 0; pos < s.size();) {
        const size_t end = std::min(s.find(separator, pos), s.size());
        out.push_back(atof(s.substr(pos, end - pos).c_str()));
        pos = end + 1;
    }
    return out;
}

/// "a:b,c:d" as time spans.
Spans spans(const Args &a, const char *key)
{
    Spans out;
    const std::string s = text(a, key, "");
    for (size_t pos = 0; pos < s.size();) {
        const size_t end = std::min(s.find(',', pos), s.size());
        const auto pair = numbers(s.substr(pos, end - pos), ':');
        if (pair.size() != 2)
            fail(std::string("--") + key + " wants from:to[,from:to]");
        out.emplace_back(pair[0], pair[1]);
        pos = end + 1;
    }
    return out;
}

bool inside(const Spans &s, double t)
{
    return std::any_of(s.begin(), s.end(), [t](const auto &p) { return t >= p.first && t < p.second; });
}

bool writeWav(const std::string &path, const std::vector<float> &interleaved, uint32_t rate)
{
    FILE *f = fopen(path.c_str(), "wb");
    if (!f)
        return false;
    const uint32_t bytes = static_cast<uint32_t>(interleaved.size() * 4);
    auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
    fwrite("RIFF", 1, 4, f); u32(36 + bytes); fwrite("WAVEfmt ", 1, 8, f); u32(16);
    u16(3); u16(2); u32(rate); u32(rate * 8); u16(8); u16(32);
    fwrite("data", 1, 4, f); u32(bytes);
    fwrite(interleaved.data(), 4, interleaved.size(), f);
    return fclose(f) == 0;
}

/// Reads a float32 WAV (mono is copied to both sides) as interleaved stereo.
std::vector<float> readWav(const std::string &path, uint32_t wantedRate)
{
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        fail("cannot open " + path);
    std::vector<uint8_t> d;
    uint8_t buffer[65536];
    for (size_t n; (n = fread(buffer, 1, sizeof(buffer), f)) > 0;)
        d.insert(d.end(), buffer, buffer + n);
    fclose(f);
    uint16_t format = 0, channels = 0, bits = 0;
    uint32_t rate = 0;
    for (size_t i = 12; i + 8 <= d.size();) {
        uint32_t size;
        memcpy(&size, &d[i + 4], 4);
        const size_t body = i + 8;
        size = static_cast<uint32_t>(std::min<size_t>(size, d.size() - body));
        if (!memcmp(&d[i], "fmt ", 4) && size >= 16) {
            memcpy(&format, &d[body], 2);
            memcpy(&channels, &d[body + 2], 2);
            memcpy(&rate, &d[body + 4], 4);
            memcpy(&bits, &d[body + 14], 2);
        } else if (!memcmp(&d[i], "data", 4)) {
            if (format != 3 || bits != 32 || rate != wantedRate || channels < 1)
                fail(path + ": need 32-bit float at " + std::to_string(wantedRate) + " Hz");
            std::vector<float> out(size / (4 * channels) * 2);
            for (size_t k = 0; k < out.size() / 2; ++k) {
                memcpy(&out[2 * k], &d[body + 4 * channels * k], 4);
                memcpy(&out[2 * k + 1], &d[body + 4 * (channels * k + (channels > 1 ? 1 : 0))], 4);
            }
            return out;
        }
        i = body + size + (size & 1);
    }
    fail(path + ": no audio data");
}

/// A decaying five-harmonic pluck every `every` seconds, walking up a list of notes.
float pluck(double t, double every, const std::vector<double> &hz)
{
    const auto n = static_cast<size_t>(t / every);
    const double local = t - static_cast<double>(n) * every;
    double v = 0;
    for (int h = 1; h <= 5; ++h)
        v += std::sin(2 * M_PI * hz[n % hz.size()] * h * local) / h;
    return static_cast<float>(0.25 * v * std::exp(-5.0 * local) * std::min(1.0, local * 500));
}

// ---------------------------------------------------------------- pots and CVs as the firmware reads them

float onePole(float &state, float target, float coefficient)
{
    state += coefficient * (target - state);
    return state;
}

/// Attenuverter pots: square law with a dead zone of 3 % of the travel either side of noon
/// (cv_reader.h, LAW_ATTENUVERTER).
float attenuverterLaw(float pot)
{
    const float x = pot - 0.5f;
    return 2.f / 0.47f * x * std::max(std::fabs(x) - 0.03f, 0.f);
}

/// The PITCH pot: +-24 semitones with flat spots at musical intervals (cv_reader.h, LAW_DETUNE).
float pitchLaw(float pot)
{
    static constexpr float kStops[] = { 0, 1, 3, 4, 7, 12, 24, 24 };
    const float travel = std::fabs(2.f * pot - 1.f) * 6.f;
    const int i = static_cast<int>(travel);
    const float f = std::max((travel - static_cast<float>(i) - 1.f / 3.f) * 1.5f, 0.f);
    const float st = kStops[i] + (kStops[i + 1] - kStops[i]) * f * f * (3.f - 2.f * f);
    return pot < 0.5f ? -st : st;
}

struct Pot
{
    float target = 0, lp = 0;
    stmlib::HysteresisFilter hysteresis;
    void init(float value, float threshold)
    {
        target = value;
        hysteresis.Init(threshold);
        for (int i = 0; i < 1000; ++i)   // the pots have settled long before anyone listens
            read();
    }
    float read() { return hysteresis.Process(onePole(lp, target, 0.05f)); }
};

struct Cv
{
    bool patched = false;
    float target = 0, lp = 0, coefficient = 1;
    void init(const Args &a, const char *key, float perVolt, float limit, float smoothing)
    {
        patched = a.count(key) > 0;
        target = lp = std::clamp(num(a, key, 0) * perVolt, -limit, limit);
        coefficient = smoothing;
    }
    float read() { return onePole(lp, target, coefficient); }
};

struct ModulatedPot
{
    Pot base, amount;
    Cv cv;
    beads::RandomizedParameter read()
    {
        beads::RandomizedParameter p;
        p.base = base.read();
        p.attenuverter = amount.read();
        p.cv = cv.read();
        p.has_cv = cv.patched;
        return p;
    }
};

struct Controls
{
    ModulatedPot time, size, shape, pitch;
    Pot density, mix[3];
    Cv densityCv, assignCv;
    int assignDestination;
    std::vector<double> assignAmounts;

    explicit Controls(const Args &a)
    {
        // A 16-bit reading: the top of a pot is just under 1.
        auto pot = [&](const char *key, double fallback) {
            return std::clamp(num(a, key, fallback), 0.f, 65535.f / 65536.f);
        };
        time.base.init(pot("time", 0.5), 0.001f);
        size.base.init(pot("size", 0.7), 0.f);
        shape.base.init(pot("shape", 0.5), 0.f);
        pitch.base.init(pitchLaw(pot("pitch", 0.5)), 0.f);
        time.amount.init(attenuverterLaw(pot("time-amount", 0.5)), 0.f);
        size.amount.init(attenuverterLaw(pot("size-amount", 0.5)), 0.f);
        shape.amount.init(attenuverterLaw(pot("shape-amount", 0.5)), 0.f);
        pitch.amount.init(attenuverterLaw(pot("pitch-amount", 0.5)), 0.f);
        density.init(pot("density", 0.75), 0.f);
        mix[0].init(pot("feedback", 0), 0.f);
        mix[1].init(pot("dry-wet", 0.5), 0.f);
        mix[2].init(pot("reverb", 0), 0.f);
        // Ranges and smoothing: cv_reader.cc; scales: settings.cc. 1 V = 0.2, or 12 semitones.
        time.cv.init(a, "time-cv", 0.2f, 1.6f, 0.5f);
        size.cv.init(a, "size-cv", 0.2f, 1.6f, 0.5f);
        shape.cv.init(a, "shape-cv", 0.2f, 1.6f, 0.5f);
        pitch.cv.init(a, "pitch-cv", 12.f, 60.f, 1.f);
        densityCv.init(a, "density-cv", 0.2f, 1.f, 1.f);
        assignCv.init(a, "assign-cv", 0.2f, 1.f, 0.1f);
        assignDestination = static_cast<int>(num(a, "assign-dest", 0));
        assignAmounts = numbers(text(a, "assign-amounts", "255,0,128"), ',');
        assignAmounts.resize(3);
    }

    beads::Parameters parameters(bool monoGrains)
    {
        beads::Parameters p;
        p.time = time.read();
        p.size = size.read();
        p.shape = shape.read();
        p.pitch = pitch.read();
        p.monophonic_mode = monoGrains;
        return p;
    }

    beads::ModulatedParameter densityParameter()
    {
        beads::ModulatedParameter d;
        d.base = density.read();
        d.cv = densityCv.patched ? densityCv.read() : 0.f;
        return d;
    }

    beads::Processor::MixParameters mixParameters(bool gateOut)
    {
        const float cv = assignCv.read() - 0.002f;
        float v[3];
        for (int i = 0; i < 3; ++i) {
            const float amount = assignDestination == 3 ? static_cast<float>(assignAmounts[i]) / 256.f
                                                        : (assignDestination == i ? 1.f : 0.f);
            v[i] = std::clamp(mix[i].read() * 1.005f + cv * amount, 0.f, 1.f);
        }
        return { v[0], v[1], v[2], gateOut };
    }
};

// ---------------------------------------------------------------- the DSP objects

/// Upstream's objects expect the zeroed memory of static variables; --poison shows where that matters.
template <typename T>
struct Raw
{
    explicit Raw(int fill) : memory(::operator new(sizeof(T), std::align_val_t(alignof(T))))
    {
        memset(memory, fill, sizeof(T));
        object = new (memory) T;
    }
    ~Raw()
    {
        object->~T();
        ::operator delete(memory, std::align_val_t(alignof(T)));
    }
    Raw(const Raw &) = delete;
    Raw &operator=(const Raw &) = delete;
    void *memory;
    T *object;
};

beads::GainControl::SoftClippingMode clipping(beads::Processor::Media media)
{
    if (media == beads::Processor::MEDIA_DIRTY_TAPE)
        return beads::GainControl::SOFT_CLIPPING_MODE_ON;
    if (media == beads::Processor::MEDIA_CLEAN_TAPE)
        return beads::GainControl::SOFT_CLIPPING_MODE_DYNAMIC;
    return beads::GainControl::SOFT_CLIPPING_MODE_OFF;
}

int render(bool synthMode, const Args &a)
{
    const int fill = static_cast<int>(num(a, "poison", 0));
    std::unique_ptr<uint8_t[]> banks[3];
    uint8_t *bankPointers[3];
    for (int i = 0; i < 3; ++i) {
        banks[i] = std::make_unique<uint8_t[]>(kBankBytes);
        bankPointers[i] = banks[i].get();
    }
    std::vector<uint16_t> reverb(32768);

    Raw<beads::Processor> processorRaw(fill);
    Raw<beads::Synth> synthRaw(fill);
    Raw<beads::GainControl> gainRaw(fill);
    beads::Processor &processor = *processorRaw.object;
    beads::Synth &synth = *synthRaw.object;
    beads::GainControl &gainControl = *gainRaw.object;

    stmlib::Random::Seed(static_cast<uint32_t>(num(a, "random", 0x21)));
    int quality = std::clamp(static_cast<int>(num(a, "quality", 3)), 0, 3);
    const bool mono = a.count("right-unpatched") > 0;
    processor.Init(bankPointers, reverb.data());
    synth.Init(reverb.data());
    processor.Configure(static_cast<beads::Processor::Media>(quality), mono);
    int rate = synthMode ? 48000 : static_cast<int>(processor.sample_rate());
    gainControl.Init(static_cast<float>(rate), clipping(processor.media()), true);

    const double seconds = num(a, "seconds", 4);
    std::vector<double> qualityAt = numbers(text(a, "quality-at", ""), ':');
    if (!qualityAt.empty()) {
        beads::Processor *p = &processor;
        const auto next = static_cast<int>(qualityAt.size() > 1 ? qualityAt[1] : -1);
        if (next < 0 || next > 3)
            fail("--quality-at wants time:quality[:gap]");
        const int nextRate = next == 0 ? 24000 : (next == 2 ? 32000 : 48000);
        if (!synthMode && nextRate != static_cast<int>(p->sample_rate()))
            fail("--quality-at: both qualities need the same rate (1 and 3), the file has one rate");
        qualityAt.resize(3);
    }
    const double trimAt = num(a, "trim-at", -1);

    // Input
    const auto frames = static_cast<size_t>(seconds * rate) / (rate / kBlockRate) * (rate / kBlockRate);
    std::vector<beads::Codec::Frame> input(frames);
    {
        std::vector<float> in(frames * 2);
        const std::string kind = text(a, "test-input", "stereo");
        if (a.count("in")) {
            in = readWav(a.at("in"), static_cast<uint32_t>(rate));
            in.resize(frames * 2);
        } else if (kind != "silence") {
            for (size_t i = 0; i < frames; ++i) {
                const double t = static_cast<double>(i) / rate;
                in[2 * i] = pluck(t, 0.25, { 220.0, 261.63, 329.63, 440.0 });
                in[2 * i + 1] = kind == "same" ? in[2 * i] : pluck(t, 0.375, { 164.81, 196.0, 246.94 });
            }
        }
        auto toInt = [](float v) {
            return static_cast<int32_t>(std::clamp(static_cast<double>(v), -1.0, 0.9999999) * 2147483648.0);
        };
        for (size_t i = 0; i < frames; ++i)
            input[i] = { toInt(in[2 * i]), toInt(in[2 * i + 1]) };
    }

    // SEED and FREEZE
    const std::string button = text(a, "seed-button", "locked");
    const Spans seedPress = spans(a, "seed-press"), freezeSpans = spans(a, "freeze");
    const double seedHz = num(a, "seed-hz", 0), seedWidth = num(a, "seed-width", 0.5);
    Spans seedPulses;
    for (double t : numbers(text(a, "seed-at", ""), ','))
        seedPulses.emplace_back(t, t + 0.005);
    const bool seedPatched = seedHz > 0 || !seedPulses.empty();
    auto seedLevel = [&](double t) {
        if (t < 0)
            return false;
        if (seedHz <= 0)
            return inside(seedPulses, t);
        // The nudge keeps rounding from adding a stray one-sample pulse when a period is whole samples.
        const double cycles = t * seedHz + 1e-6;
        return cycles - std::floor(cycles) < seedWidth;
    };

    Controls controls(a);
    const auto gainSetting = static_cast<uint8_t>(std::clamp(num(a, "gain", 0), 0.f, 255.f));
    const bool monoGrains = a.count("mono-grains") > 0, gateOut = a.count("gate-out") > 0;
    const size_t block = static_cast<size_t>(rate / kBlockRate);
    std::vector<float> out(frames * 2);
    stmlib::GateFlags previousSeed = stmlib::GATE_FLAG_LOW;
    double mutedUntil = -1;
    bool trimmed = false;
    double total = 0, worst = 0;

    for (size_t pos = 0; pos + block <= frames; pos += block) {
        const double t = static_cast<double>(pos) / rate;
        if (!qualityAt.empty() && t >= qualityAt[0] && quality != static_cast<int>(qualityAt[1])) {
            quality = static_cast<int>(qualityAt[1]);
            processor.Configure(static_cast<beads::Processor::Media>(quality), mono);
            gainControl.Init(static_cast<float>(rate), clipping(processor.media()), false);
            mutedUntil = t + qualityAt[2];
        }
        bool freeze[kMaxBlock];
        stmlib::GateFlags seed[kMaxBlock];
        for (size_t i = 0; i < block; ++i) {
            const double now = static_cast<double>(pos + i) / rate;
            freeze[i] = inside(freezeSpans, now);
            const double late = now - static_cast<double>(block * kSeedDelayBlocks) / rate;
            previousSeed = seed[i] = stmlib::ExtractGateFlags(previousSeed, seedPatched && seedLevel(late));
        }
        const beads::SeedButtonState buttonState = inside(seedPress, t) ? beads::SEED_BUTTON_STATE_ON
            : (button == "locked" && seedPress.empty() ? beads::SEED_BUTTON_STATE_LOCKED
                                                       : beads::SEED_BUTTON_STATE_OFF);
        const beads::Parameters p = controls.parameters(monoGrains);
        const beads::ModulatedParameter d = controls.densityParameter();
        const beads::Processor::MixParameters m = controls.mixParameters(gateOut);
        const stmlib::GateFlags *seedInput = seedPatched ? seed : nullptr;
        if (trimAt >= 0 && t >= trimAt && !trimmed) {
            processor.Trim();
            trimmed = true;
        }

        beads::FloatFrame in[kMaxBlock], result[kMaxBlock];
        const bool muted = t < mutedUntil;
        const auto start = std::chrono::steady_clock::now();
        gainControl.Process(!muted, gainSetting, synthMode, synthMode || mono, &input[pos], in, block);
        if (muted)
            continue;
        if (synthMode)
            synth.Render(buttonState, seedInput, freeze, static_cast<beads::Synth::Resolution>(quality), d, p, m,
                         result, block);
        else
            processor.Process(buttonState, seedInput, freeze, d, p, m, in, result, block);
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        total += took;
        worst = std::max(worst, took);
        for (size_t i = 0; i < block; ++i) {
            // Written so that a NaN stays visible in the file.
            out[2 * (pos + i)] = std::min(std::max(result[i].l, -1.f), 0.999999f);
            out[2 * (pos + i) + 1] = std::min(std::max(result[i].r, -1.f), 0.999999f);
        }
    }

    if (a.count("bench")) {
        const double audio = static_cast<double>(frames) / rate;
        printf("%.1f ns/sample at %d Hz  %.3f %% of a core  slowest block %.1f of 250 us\n",
               total * 1e9 / static_cast<double>(frames), rate, 100 * total / audio, worst * 1e6);
    }
    if (a.count("out") && !writeWav(a.at("out"), out, static_cast<uint32_t>(rate)))
        fail("cannot write " + a.at("out"));
    return 0;
}

} // namespace

int main(int argc, char **argv)
{
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "sizes") {
        printf("Processor %zu, Synth %zu, GainControl %zu bytes; delay memory %zu, reverb %zu\n",
               sizeof(beads::Processor), sizeof(beads::Synth), sizeof(beads::GainControl), 3 * kBankBytes,
               32768 * sizeof(uint16_t));
        return 0;
    }
    const Args args = parseArgs(argc, argv, 2);
    if ((which != "granular" && which != "synth") || (!args.count("out") && !args.count("bench")))
        fail("usage: beads_render granular|synth --out file.wav [options] | sizes   (see the source)");
    // As the plug-ins: flush denormals.
#if defined(__SSE__)
    __builtin_ia32_ldmxcsr(__builtin_ia32_stmxcsr() | 0x8040);
#endif
    return render(which == "synth", args);
}
