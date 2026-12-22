// SPDX-License-Identifier: MIT
//
// beads_probe: small experiments on the unmodified Beads DSP, each answering one question of the
// spike (design/beads/tech.md). Run without arguments for all of them. Upstream is not edited; where
// a check needs a private member it uses `Reach`, below.

#include "beads/dsp/processor.h"
#include <cstdio>
#include "beads/dsp/synth.h"
#include "engine/RateAdapter.h"
#include "stmlib/utils/random.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

// ---------------------------------------------------------------- reading private members
// C++ lets an explicit template instantiation name a private member. `Reach` uses that to hand out a
// pointer to the member: standard C++, no change to upstream's files or to the class layout.
template <typename Tag, typename Tag::Type member>
struct Reach
{
    friend typename Tag::Type reach(Tag) { return member; }
};
#define REACH(name, owner, type, member)                                                                            \
    struct name { using Type = type owner::*; friend Type reach(name); };                                           \
    template struct Reach<name, &owner::member>;

using Digital = beads::GranularProcessor<beads::RESOLUTION_16_BIT, 192000, 1>;
using GrainBase = beads::GranularPlayer<beads::DelayGrain, 32>;
using GrainArray = beads::DelayGrain[32];
using GrainOrder = beads::DelayGrain *[32];
using Gains = float[2][2];
REACH(DigitalOf, beads::Processor, Digital, processor_digital_)
REACH(TriggersOf, beads::Processor, beads::TriggerGenerator, trigger_generator_)
REACH(PulseCountOf, beads::TriggerGenerator, int, pulse_count_)
REACH(PlayerOf, Digital, beads::DelayGranularPlayer, granular_player_)
REACH(GrainsOf, GrainBase, GrainArray, grain_)
REACH(OrderOf, GrainBase, GrainOrder, grain_priority_list_)
REACH(DelayOf, beads::DelayGrain, int32_t, delay_)
REACH(SpeedOf, beads::DelayGrain, int32_t, speed_)
REACH(GainsOf, beads::DelayGrain, Gains, gain_)

namespace {

using beads::FloatFrame;
using Media = beads::Processor::Media;
constexpr size_t kBank = 262144;
constexpr size_t kSaved = 3 * kBank - 256 * sizeof(FloatFrame);   // everything but the freeze tail

struct Setup
{
    float time = 0, size = 0.7f, shape = 0, pitch = 0, density = 0.5f, feedback = 0, dryWet = 1, reverb = 0;
    float amount = 0;
    bool freeze = false, gateOut = false;
    beads::SeedButtonState button = beads::SEED_BUTTON_STATE_OFF;

    beads::Parameters parameters() const
    {
        beads::Parameters p;
        p.time = { time, amount, 0, false };
        p.size = { size, 0, 0, false };
        p.shape = { shape, 0, 0, false };
        p.pitch = { pitch, 0, 0, false };
        p.monophonic_mode = false;
        return p;
    }
    beads::Processor::MixParameters mix() const { return { feedback, dryWet, reverb, gateOut }; }
};

struct Beads
{
    std::vector<uint8_t> memory = std::vector<uint8_t>(3 * kBank);
    std::vector<uint16_t> reverb = std::vector<uint16_t>(32768);
    std::unique_ptr<beads::Processor> dsp { new beads::Processor() };
    stmlib::GateFlags flags = stmlib::GATE_FLAG_LOW;

    explicit Beads(int quality = 3, bool mono = false)
    {
        stmlib::Random::Seed(33);
        uint8_t *banks[3] = { &memory[0], &memory[kBank], &memory[2 * kBank] };
        dsp->Init(banks, reverb.data());
        dsp->Configure(static_cast<Media>(quality), mono);
    }
    /// One call of n <= 12 samples; `hit`: a SEED pulse on its first sample.
    void run(const Setup &s, const FloatFrame *in, FloatFrame *out, size_t n, bool hit, bool patched = true)
    {
        bool freeze[12];
        stmlib::GateFlags seed[12];
        for (size_t i = 0; i < n; ++i) {
            freeze[i] = s.freeze;
            flags = seed[i] = stmlib::ExtractGateFlags(flags, hit && i == 0);
        }
        dsp->Process(s.button, patched ? seed : nullptr, freeze, { s.density, 0 }, s.parameters(), s.mix(), in, out, n);
    }
};

double db(double ratio) { return 20 * std::log10(std::max(ratio, 1e-9)); }

size_t loudest(const std::vector<float> &x, size_t around, size_t reach)
{
    size_t best = around > reach ? around - reach : 0;
    for (size_t i = best; i < std::min(x.size(), around + reach); ++i)
        if (std::fabs(x[i]) > std::fabs(x[best]))
            best = i;
    return best;
}

// ---------------------------------------------------------------- (2) where a grain lands

/// Puts finished grains first in upstream's list of grains to reuse. Digital quality only.
void sortGrains(Beads &b)
{
    auto &order = (b.dsp.get()->*reach(DigitalOf())).*reach(PlayerOf()).*reach(OrderOf());
    std::stable_sort(order, order + 32, [](const auto *x, const auto *y) { return x->remaining_samples() < y->remaining_samples(); });
}

/// Hits a chord of `notes` grains, 2 samples apart, `chords` times 0.5 s apart; counts how many of the
/// last chord's grains (0.3 s long) still sound 0.15 s later.
int survivors(int notes, int chords, bool sorted)
{
    Beads b;
    Setup s;
    s.size = 0.7266f;   // 0.3 s
    s.time = 0.2f;
    FloatFrame in[2] = {}, out[2];
    const int gap = 12000, last = (chords - 1) * gap;
    for (int i = 0; i < last + 3600; ++i) {
        const bool hit = i % gap < notes;
        if (hit && sorted)
            sortGrains(b);
        b.run(s, in, out, 2, hit);
    }
    const auto &grains = (b.dsp.get()->*reach(DigitalOf())).*reach(PlayerOf()).*reach(GrainsOf());
    return static_cast<int>(std::count_if(std::begin(grains), std::end(grains), [](const auto &g) { return !g.done(); }));
}

std::vector<float> oneGrain(int quality, bool frozen, size_t only, const size_t *before, size_t &hit)
{
    Beads b(quality);
    const double rate = b.dsp->sample_rate();
    const int ratio = b.dsp->ratio();
    const double span = (quality == 3 ? 192000 : (quality == 0 ? 384000 : 256000)) - 2 * 257;
    // One click in the input; the grain asks for the moment `before` samples ahead of it.
    const size_t frames = static_cast<size_t>(rate * 3), click = static_cast<size_t>(rate * 0.75);
    hit = static_cast<size_t>(rate) / 4 * 4;
    const size_t freezeAt = hit - 400;
    std::vector<float> left(frames);
    Setup s;
    s.size = 0.7f;   // 0.24 s
    for (size_t pos = 0; pos + 2 <= frames; pos += 2) {
        FloatFrame in[2], out[2];
        for (size_t i = 0; i < 2; ++i)
            in[i].l = in[i].r = pos + i >= click && pos + i < click + static_cast<size_t>(2 * ratio) ? 0.4f : 0.f;
        s.freeze = frozen && pos >= freezeAt;
        const bool note = pos >= hit && pos < hit + 8 && (pos - hit) / 2 == only;
        if (note) {
            const size_t k = (pos - hit) / 2;
            const double ago = static_cast<double>((frozen ? freezeAt : pos) - click + before[k]) / ratio;
            s.time = static_cast<float>((ago - 257) / span);
        }
        b.run(s, in, out, 2, note);
        left[pos] = out[0].l;
        left[pos + 1] = out[1].l;
    }
    return left;
}

void timePerGrain(int quality, bool frozen)
{
    const size_t before[4] = { 700, 1700, 2900, 4300 };   // samples at this rate
    const double rate = quality == 0 ? 24000 : (quality == 2 ? 32000 : 48000);
    printf("  quality %d, %s: click expected / found, samples after the hit:", quality, frozen ? "frozen" : "running");
    for (size_t k = 0; k < 4; ++k) {
        size_t hit = 0;
        const std::vector<float> left = oneGrain(quality, frozen, k, before, hit);
        const size_t want = hit + 2 * k + before[k];
        const size_t got = loudest(left, want, 400);
        if (std::fabs(left[got]) < 0.01f) {
            printf("  %zu/nothing", before[k]);
            continue;
        }
        printf("  %zu/%zu (%+.2f ms)", want - hit, got - hit, 1e3 * (static_cast<double>(got) - static_cast<double>(want)) / rate);
    }
    printf("\n");
}

// ---------------------------------------------------------------- (3) live grains

void liveGrains()
{
    Beads b;
    Setup s;
    s.time = 0.1f;
    s.amount = 0.3f;
    FloatFrame in[12] = {}, out[12];
    for (int i = 0; i < 4000; ++i) {
        s.pitch = i > 3950 ? 7.f : 0.f;
        b.run(s, in, out, 12, i > 3600 && i % 100 == 0);
    }
    const auto &grains = (b.dsp.get()->*reach(DigitalOf())).*reach(PlayerOf()).*reach(GrainsOf());
    int alive = 0;
    for (const auto &g : grains) {
        if (g.done())
            continue;
        const auto &gain = g.*reach(GainsOf());
        printf("  grain: %.3f s ago, pitch x%.3f, %.2f s left, gains L<-L %.2f L<-R %.2f R<-L %.2f R<-R %.2f\n",
               (g.*reach(DelayOf())) / 1024.0 / 48000, (g.*reach(SpeedOf())) / 1024.0, g.remaining_samples() / 48000.0,
               gain[0][0], gain[0][1], gain[1][0], gain[1][1]);
        ++alive;
    }
    printf("  %d live grains read from outside\n", alive);
}

// ---------------------------------------------------------------- (4) saving the recording

void saveAndRestore(int quality)
{
    const auto now = [] { return std::chrono::steady_clock::now(); };
    const auto us = [](auto a, auto b) { return std::chrono::duration<double, std::micro>(b - a).count(); };
    Beads a(quality);
    Setup s;
    FloatFrame in[12], out[12];
    const size_t n = static_cast<size_t>(a.dsp->sample_rate()) / 4000;
    uint32_t noise = 1;
    for (int i = 0; i < 4000 * 20; ++i) {   // longer than any quality's memory
        for (size_t k = 0; k < n; ++k) {
            noise = noise * 1664525u + 1013904223u;
            in[k].l = static_cast<float>(static_cast<int32_t>(noise)) / 2147483648.f * 0.2f;
            in[k].r = -0.5f * in[k].l;
        }
        a.run(s, in, out, n, false);
    }
    s.freeze = true;
    a.run(s, in, out, n, false);
    std::vector<uint8_t> saved(kSaved);
    const auto t0 = now();
    memcpy(saved.data(), a.memory.data(), kSaved);
    const int head = *a.dsp->mutable_delay_write_ptr();
    const auto t1 = now();
    Beads b(quality);
    const auto t2 = now();
    b.dsp->Configure(static_cast<Media>(quality), false);
    const auto t3 = now();
    // Bring the tape wobble of both fresh instances to the same point as the original's.
    FloatFrame quiet[12] = {}, outB[12], outC[12];
    Setup idle;
    Beads c(quality);
    for (Beads *fresh : { &b, &c }) {
        stmlib::Random::Seed(33);
        for (int i = 0; i <= 4000 * 20; ++i)
            fresh->run(idle, quiet, outB, n, false);
    }
    memcpy(b.memory.data(), saved.data(), kSaved);
    *b.dsp->mutable_delay_write_ptr() = head;
    // The same grain, played by the original and by a fresh instance with the restored recording.
    memcpy(c.memory.data(), saved.data(), 768000);   // what the firmware stores
    *c.dsp->mutable_delay_write_ptr() = head;
    double differ = 0, differFirmware = 0, level = 0;
    Beads *all[3] = { &a, &b, &c };
    FloatFrame *results[3] = { out, outB, outC };
    for (int i = 0; i < 4000 * 20; ++i) {
        s.time = static_cast<float>(i) / (4000 * 20);
        s.size = 0.75f;
        const uint32_t dice = stmlib::Random::state();
        for (int k = 0; k < 3; ++k) {
            stmlib::Random::Seed(dice);
            all[k]->run(s, quiet, results[k], n, i % 50 == 0);
        }
        for (size_t k = 0; k < n && i > 4000; ++k) {
            level = std::max<double>(level, std::fabs(out[k].l));
            differ = std::max<double>(differ, std::fabs(out[k].l - outB[k].l));
            differFirmware = std::max<double>(differFirmware, std::fabs(out[k].l - outC[k].l));
        }
    }
    printf("  quality %d: %zu bytes, copy %.0f us, clearing (Configure) %.0f us; peak %.3f, largest difference after "
           "restore %.6f (with the firmware's 768000 bytes %.6f)\n",
           quality, kSaved, us(t0, t1), us(t2, t3), level, differ, differFirmware);
}

// ---------------------------------------------------------------- (5) the clock divider

void divider(bool resetOnRestart)
{
    Beads b;
    Setup s;
    s.button = beads::SEED_BUTTON_STATE_LOCKED;
    s.density = 0.21f;   // divide by 4 (fourth of eight steps)
    s.gateOut = true;
    FloatFrame in[12] = {}, out[12];
    printf("  %-38s", resetOnRestart ? "count set to 0 at the restart:" : "as is:");
    // Pulses every 1/8 s; the song stops after 6 of them for 1 s and starts again from its top.
    for (int i = 0; i < 4000 * 3; ++i) {
        const int restart = 4000 * 7 / 4;
        const bool first = i < 500 * 6, second = i >= restart;
        if (i == restart && resetOnRestart)
            b.dsp.get()->*reach(TriggersOf()).*reach(PulseCountOf()) = 0;
        const int step = first ? i / 500 : (i - restart) / 500;
        const bool hit = (first || second) && (first ? i : i - restart) % 500 == 0;
        b.run(s, in, out, 12, hit);
        if (hit) {
            if (i == restart)
                printf(" | restart |");
            printf(" %d%s", step + 1, out[0].r < -0.4f ? "*" : "");
        }
    }
    printf("\n");
}

// ---------------------------------------------------------------- (6) level at Dry/Wet 0 %

void dryLevel(int quality)
{
    printf("  quality %d:", quality);
    for (float level : { 0.1f, 0.5f, 1.0f }) {
        Beads b(quality);
        Setup s;
        s.dryWet = 0;
        const double rate = b.dsp->sample_rate();
        const size_t n = static_cast<size_t>(rate) / 4000;
        double sumIn = 0, sumOut = 0;
        for (size_t i = 0; i < 4000 * 4; ++i) {
            FloatFrame in[12], out[12];
            for (size_t k = 0; k < n; ++k)
                in[k].l = in[k].r = level * static_cast<float>(std::sin(2 * M_PI * 440 * static_cast<double>(i * n + k) / rate));
            b.run(s, in, out, n, false);
            for (size_t k = 0; k < n && i >= 8000; ++k) {
                sumIn += in[k].l * in[k].l;
                sumOut += out[k].l * out[k].l;
            }
        }
        printf("  input peak %.1f dBFS -> %.2f dB", db(level), db(std::sqrt(sumOut / sumIn)));
    }
    printf("\n");
}

// ---------------------------------------------------------------- left against right

void sides(const char *name, bool synth, bool monoIn, float density, float amount, bool gate)
{
    Beads b(3, monoIn);
    std::vector<uint16_t> reverb(32768);
    std::unique_ptr<beads::Synth> voice(new beads::Synth());
    voice->Init(reverb.data());
    Setup s;
    s.button = beads::SEED_BUTTON_STATE_LOCKED;
    s.density = density;
    s.amount = amount;
    s.time = 0.05f;
    s.dryWet = synth ? 0.5f : 1.f;
    s.gateOut = gate;
    double ll = 0, rr = 0, lr = 0;
    uint32_t noise = 7;
    for (int i = 0; i < 4000 * 6; ++i) {
        FloatFrame in[12], out[12];
        bool freeze[12] = {};
        for (auto &f : in) {
            const auto next = [&] { noise = noise * 1664525u + 1013904223u; return static_cast<float>(static_cast<int32_t>(noise)) / 2147483648.f * 0.2f; };
            f.l = next();
            f.r = monoIn ? f.l : next();
        }
        if (synth)
            voice->Render(s.button, nullptr, freeze, beads::Synth::RESOLUTION_16_BIT, { density, 0 }, s.parameters(), s.mix(), out, 12);
        else
            b.run(s, in, out, 12, false, false);
        for (int k = 0; k < 12 && i > 4000; ++k) {
            ll += out[k].l * out[k].l;
            rr += out[k].r * out[k].r;
            lr += out[k].l * out[k].r;
        }
    }
    printf("  %-44s right vs left level %+.1f dB, similarity %.3f\n", name, db(std::sqrt(rr / ll)), lr / std::sqrt(ll * rr));
}

// ---------------------------------------------------------------- (1) the oscillator apart from the grains

/// The synth assembled in our own code from upstream's parts, with a level for the steady oscillator
/// ahead of the limiter and the reverb.
struct SplitSynth
{
    beads::TriggerGenerator triggers;
    beads::WavetableVoice voice;
    beads::WavetableGranularPlayer grains;
    beads::Reverb reverb;
    beads::Limiter before, after;
    stmlib::HysteresisQuantizer2 bank;
    float dry = 0, wet = 0;

    explicit SplitSynth(uint16_t *memory)
    {
        constexpr float kRate = 48000;
        reverb.Init(memory, kRate);
        triggers.Init(kRate);
        before.Init(1 / (kRate * 4), 0.9f);
        after.Init(1 / (kRate * 6), 0.9f);
        grains.Init(kRate);
        voice.Init(kRate);
        bank.Init(beads::kNumBanks, 0.048f, false);
    }
    void render(const Setup &s, float oscillatorLevel, FloatFrame *out, size_t n)
    {
        const beads::Parameters p = s.parameters();
        bool freeze[12] = {};
        beads::TriggerGenerator::Output starts[12];
        triggers.Render(s.button, nullptr, s.density, 0, 0, starts, n);
        const int wave = bank.Process(s.feedback);
        for (size_t i = 0; i < n; ++i)
            out[i] = 0.f;
        voice.Render(wave, 16, freeze, p, out, n);
        const float d = s.dryWet;
        stmlib::ParameterInterpolator dryLevel(&dry, (1.f - d) * (1.f + d) * 0.5f * oscillatorLevel, n);
        stmlib::ParameterInterpolator wetLevel(&wet, d * (2.f - d) * 1.f, n);
        for (size_t i = 0; i < n; ++i) {
            FloatFrame g;
            g = 0.f;
            grains.Render(wave, 16, starts[i], false, p, &g);
            out[i] = dryLevel.Next() * out[i] + g * wetLevel.Next();
        }
        before.Process(out, n);
        reverb.set_mix(s.reverb * s.reverb * 0.8f);
        reverb.set_time(0.3f + 0.6f * (s.reverb * s.reverb * s.reverb));
        reverb.set_lp(0.6f);
        reverb.Process(out, n);
        after.Process(out, n);
    }
};

void split()
{
    std::vector<uint16_t> m1(32768), m2(32768);
    for (float density : { 0.8f, 0.5f }) {
        std::unique_ptr<beads::Synth> whole(new beads::Synth());
        whole->Init(m1.data());
        SplitSynth parts(m2.data());
        Setup s;
        s.button = beads::SEED_BUTTON_STATE_LOCKED;
        s.density = density;
        s.time = 0.4f;
        s.amount = 0.3f;
        s.feedback = 0.3f;
        s.dryWet = 0.5f;
        s.reverb = 0.6f;
        size_t different = 0;
        uint32_t diceA = 33, diceB = 33;
        double open = 0, justAfter = 0, later = 0;
        for (int i = 0; i < 4000 * 6; ++i) {
            FloatFrame a[12], b[12];
            bool freeze[12] = {};
            stmlib::Random::Seed(diceA);
            whole->Render(s.button, nullptr, freeze, beads::Synth::RESOLUTION_16_BIT, { s.density, 0 }, s.parameters(), s.mix(), a, 12);
            diceA = stmlib::Random::state();
            stmlib::Random::Seed(diceB);
            parts.render(s, i < 12000 ? 1.f : 0.f, b, 12);   // the envelope closes at 3 s
            diceB = stmlib::Random::state();
            for (int k = 0; k < 12; ++k) {
                different += i < 12000 && memcmp(&a[k], &b[k], sizeof(FloatFrame)) != 0;
                const double e = b[k].l * b[k].l;
                (i < 8000 ? justAfter : (i < 12000 ? open : (i < 12400 ? justAfter : later))) += i < 8000 ? 0 : e;
            }
        }
        printf("  %s: %zu of 144000 frames differ from upstream's Synth with the level at 1; oscillator closed: "
               "%.1f dB in the first 0.1 s, %.1f dB over the next 2.9 s (open = 0)\n",
               density == 0.5f ? "no grains" : "with grains", different, db(std::sqrt(justAfter / 400 / (open / 4000))),
               db(std::sqrt(later / 11600 / (open / 4000))));
    }
}

// ---------------------------------------------------------------- converter latency per quality

void converterLatency()
{
    for (double host : { 48000.0, 44100.0 })
        for (double native : { 24000.0, 32000.0, 48000.0 }) {
            if (host == native) {
                printf("  host %.0f, quality at %.0f: no converter\n", host, native);
                continue;
            }
            lab::mi::StereoResampler in, out;
            in.init(host, native);
            out.init(native, host);
            // Cost: 20 s through both, in quarter-millisecond pieces of the slower side.
            std::vector<float> x(64, 0.1f), y(64), z(64);
            const int piece = static_cast<int>(native) / 4000;
            const auto start = std::chrono::steady_clock::now();
            for (int i = 0; i < 4000 * 20; ++i) {
                int hostFrames = static_cast<int>(host) / 4000, made = 64;
                in.process(x.data(), x.data(), hostFrames, y.data(), y.data(), made);
                int used = piece, back = 64;
                out.process(y.data(), y.data(), used, z.data(), z.data(), back);
            }
            const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            printf("  host %.0f, quality at %.0f: converters %.2f ms there and back, %.2f %% of a core\n", host, native,
                   1e3 * (in.outputLatency() / native + out.outputLatency() / host), 100 * took / 20);
        }
}

} // namespace

int main()
{
#if defined(__SSE__)
    __builtin_ia32_ldmxcsr(__builtin_ia32_stmxcsr() | 0x8040);
#endif
    printf("(1) the steady oscillator with its own level\n");
    split();
    printf("(2) where four grains hit two samples apart land\n");
    for (int q : { 3, 2, 1, 0 })
        for (bool frozen : { false, true })
            timePerGrain(q, frozen);
    printf("(2b) chords: grains of the last chord still sounding half-way (as is / after sorting the list)\n");
    for (int notes : { 1, 2, 3, 4, 5, 6, 8, 16 })
        printf("  %2d notes: 1st chord %d / %d, 4th chord %d / %d\n", notes, survivors(notes, 1, false),
               survivors(notes, 1, true), survivors(notes, 4, false), survivors(notes, 4, true));
    printf("(3) reading live grains\n");
    liveGrains();
    printf("(4) saving and restoring the recording\n");
    for (int q : { 3, 2, 1, 0 })
        saveAndRestore(q);
    printf("(5) divide by 4; * = a grain\n");
    divider(false);
    divider(true);
    printf("(6) level at Dry/Wet 0 %%, manual gain 1\n");
    for (int q : { 3, 2, 1, 0 })
        dryLevel(q);
    printf("(7) left against right (similarity 1 = same signal, 0 = unrelated)\n");
    sides("stereo in, regular grains", false, false, 0.2f, 0, false);
    sides("stereo in, random grains", false, false, 0.9f, 1, false);
    sides("mono in, regular grains, no randomness", false, true, 0.2f, 0, false);
    sides("mono in, random grains", false, true, 0.9f, 1, false);
    sides("synth, regular grains, no randomness", true, false, 0.2f, 0, false);
    sides("synth, random grains", true, false, 0.9f, 1, false);
    sides("gate output on (right = trigger voltage)", false, false, 0.2f, 0, true);
    printf("(8) sample-rate converter delay (SpeexDSP quality %d)\n", lab::mi::kResamplerQuality);
    converterLatency();
    return 0;
}
