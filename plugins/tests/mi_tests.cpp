// SPDX-License-Identifier: MIT
//
// Tests of core/engine (rate/block adapters, voice allocator) and of the table extensions in
// core/params/ParamTable.h. Plain asserts, no framework (as NI's common_tests.cpp).

#include "engine/RateAdapter.h"
#include "engine/MultiRateAdapter.h"
#include "engine/VoiceAllocator.h"
#include "engine/Modulation.h"
#include "engine/Wander.h"
#include "engine/DryWetMix.h"
#include "engine/OutputPair.h"
#include "params/ParamTable.h"
#include "params/PluginInfo.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

namespace {

int failures = 0;

#define CHECK(cond)                                                                              \
    do {                                                                                         \
        if (!(cond)) {                                                                           \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                          \
            ++failures;                                                                          \
        }                                                                                        \
    } while (0)

// --- GeneratorAdapter ------------------------------------------------------------------------

// A 48 kHz "DSP" that writes a counter (48k bypass test) or a sine (resampling test).
template <int kBlock>
struct CounterDsp
{
    int n = 0;
    void operator()(float *l, float *r)
    {
        for (int i = 0; i < kBlock; ++i, ++n) {
            l[i] = static_cast<float>(n);
            r[i] = -static_cast<float>(n);
        }
    }
};

void testGeneratorBypass()
{
    lab::mi::GeneratorAdapter<12> g;
    g.prepare(48000.0);
    CHECK(g.bypassed());
    CounterDsp<12> dsp;
    std::mt19937 rng(1);
    std::vector<float> l(1000), r(1000);
    int expected = 0;
    for (int round = 0; round < 200; ++round) {
        const int frames = 1 + static_cast<int>(rng() % 700);
        g.pull(l.data(), r.data(), frames, dsp);
        for (int i = 0; i < frames; ++i, ++expected) {
            CHECK(l[i] == static_cast<float>(expected));
            CHECK(r[i] == -static_cast<float>(expected));
            if (l[i] != static_cast<float>(expected))
                return;
        }
    }
}

// Frequency of a sine by zero crossings with linear interpolation.
double zeroCrossingFrequency(const std::vector<float> &x, double rate, size_t skip)
{
    double first = -1, last = -1;
    int count = 0;
    for (size_t i = skip + 1; i < x.size(); ++i) {
        if (x[i - 1] < 0.f && x[i] >= 0.f) {
            const double t = (i - 1) + x[i - 1] / (x[i - 1] - x[i]);
            if (first < 0)
                first = t;
            last = t;
            ++count;
        }
    }
    return (count - 1) / ((last - first) / rate);
}

void testGeneratorResampled(double hostRate)
{
    lab::mi::GeneratorAdapter<24> g;
    g.prepare(hostRate);
    CHECK(!g.bypassed());
    double phase = 0.0;
    const double f = 1000.0;
    auto dsp = [&](float *l, float *r) {
        for (int i = 0; i < 24; ++i) {
            l[i] = r[i] = static_cast<float>(0.5 * std::sin(2 * M_PI * phase));
            phase += f / 48000.0;
        }
    };
    std::mt19937 rng(2);
    std::vector<float> out;
    std::vector<float> l(600), r(600);
    while (out.size() < static_cast<size_t>(hostRate * 2)) {
        const int frames = 1 + static_cast<int>(rng() % 600);
        g.pull(l.data(), r.data(), frames, dsp);
        out.insert(out.end(), l.begin(), l.begin() + frames);
    }
    const double measured = zeroCrossingFrequency(out, hostRate, static_cast<size_t>(hostRate * 0.1));
    const double cents = 1200.0 * std::log2(measured / f);
    std::printf("generator %.0f Hz: 1 kHz sine at 48 kHz -> %.4f Hz (%.4f cents)\n", hostRate, measured, cents);
    CHECK(std::fabs(cents) < 0.01);
    // Amplitude preserved (pass band)
    float peak = 0.f;
    for (size_t i = out.size() / 2; i < out.size(); ++i)
        peak = std::max(peak, std::fabs(out[i]));
    CHECK(std::fabs(peak - 0.5f) < 0.005f);
}

// --- ProcessorAdapter ------------------------------------------------------------------------

// Identity DSP: the measured input-to-output delay must equal latencySamples().
void testProcessorLatency(double hostRate)
{
    lab::mi::ProcessorAdapter<24> p;
    p.prepare(hostRate);
    const int latency = p.latencySamples();
    auto identity = [](const float *il, const float *ir, float *ol, float *orr) {
        for (int i = 0; i < 24; ++i) {
            ol[i] = il[i];
            orr[i] = ir[i];
        }
    };
    const int total = static_cast<int>(hostRate);   // 1 s
    const int impulseAt = 1000;
    std::vector<float> in(total, 0.f), outL(total, 0.f), outR(total, 0.f);
    in[impulseAt] = 1.f;
    std::mt19937 rng(3);
    int pos = 0;
    while (pos < total) {
        const int frames = std::min(total - pos, 1 + static_cast<int>(rng() % 1100));
        p.process(in.data() + pos, in.data() + pos, outL.data() + pos, outR.data() + pos, frames, identity);
        pos += frames;
    }
    int argmax = 0;
    for (int i = 0; i < total; ++i)
        if (std::fabs(outL[i]) > std::fabs(outL[argmax]))
            argmax = i;
    const int measured = argmax - impulseAt;
    std::printf("processor %.0f Hz: reported latency %d, measured %d, peak %.3f, underruns %d\n", hostRate, latency,
                measured, outL[argmax], p.underruns());
    CHECK(std::abs(measured - latency) <= 1);
    CHECK(p.underruns() == 0);
    if (hostRate == 48000.0)
        CHECK(measured == latency && outL[argmax] == 1.f);

    // Continuous signal: no dropouts. A 440 Hz sine in must come out as a sine with no
    // discontinuities (each sample close to the prediction from the two before).
    p.reset();
    std::vector<float> sine(total), out(total), out2(total);
    for (int i = 0; i < total; ++i)
        sine[i] = static_cast<float>(0.5 * std::sin(2 * M_PI * 440.0 * i / hostRate));
    pos = 0;
    while (pos < total) {
        const int frames = std::min(total - pos, 1 + static_cast<int>(rng() % 1100));
        p.process(sine.data() + pos, sine.data() + pos, out.data() + pos, out2.data() + pos, frames, identity);
        pos += frames;
    }
    const double c = 2 * std::cos(2 * M_PI * 440.0 / hostRate);
    double worst = 0;
    for (int i = latency + 200; i < total; ++i)
        worst = std::max(worst, std::fabs(out[i] - (c * out[i - 1] - out[i - 2])));
    std::printf("processor %.0f Hz: sine continuity error %.2g, underruns %d\n", hostRate, worst, p.underruns());
    CHECK(worst < 2e-3);
    CHECK(p.underruns() == 0);
}

// --- VoiceAllocator --------------------------------------------------------------------------

// --- MultiRateAdapter ------------------------------------------------------------------------

// Whichever rate runs, and after every change of rate, the delay is the one number reported.
void testMultiRateLatency(double hostRate)
{
    lab::mi::MultiRateAdapter<lab::mi::ProcessorAdapter<6, 24000>, lab::mi::ProcessorAdapter<8, 32000>, lab::mi::ProcessorAdapter<12, 48000>> p;
    constexpr int blocks[3] = {6, 8, 12};
    p.prepare(hostRate);
    std::mt19937 rng(5);
    for (const size_t mode : {2u, 0u, 1u, 0u, 2u, 1u}) {
        p.select(mode);
        const int total = static_cast<int>(hostRate / 4), impulseAt = 3000;
        std::vector<float> in(total, 0.f), outL(total, 0.f), outR(total, 0.f);
        in[impulseAt] = 1.f;
        for (int pos = 0; pos < total;) {
            const int frames = std::min(total - pos, 1 + static_cast<int>(rng() % 1100));
            p.process(in.data() + pos, in.data() + pos, outL.data() + pos, outR.data() + pos, frames,
                      [&](const float *il, const float *ir, float *ol, float *orr) {
                          std::copy(il, il + blocks[mode], ol);
                          std::copy(ir, ir + blocks[mode], orr);
                      });
            pos += frames;
        }
        const auto loudest = std::max_element(outL.begin(), outL.end(), [](float a, float b) { return std::fabs(a) < std::fabs(b); });
        const int measured = static_cast<int>(loudest - outL.begin()) - impulseAt;
        std::printf("multi-rate %.0f Hz, rate %zu: reported latency %d, measured %d\n", hostRate, mode, p.latencySamples(), measured);
        CHECK(std::abs(measured - p.latencySamples()) <= 1);
        CHECK(outL == outR);
    }
    CHECK(p.underruns() == 0);
}

void testAllocatorPoly()
{
    lab::mi::VoiceAllocator<4> a;
    a.reset();
    a.setActiveVoices(3);
    auto v1 = a.noteOn(60, -1, 1.f), v2 = a.noteOn(64, -1, 1.f), v3 = a.noteOn(67, -1, 1.f);
    CHECK(v1.voice != v2.voice && v2.voice != v3.voice && v1.voice != v3.voice);
    CHECK(v1.voice < 3 && v2.voice < 3 && v3.voice < 3);
    // Full: steals the oldest (60).
    auto v4 = a.noteOn(72, -1, 1.f);
    CHECK(v4.voice == v1.voice);
    // Release 64; next note takes the released voice, not a held one.
    auto off = a.noteOff(64, -1);
    CHECK(off.type == lab::mi::VoiceAction::Release && off.voice == v2.voice);
    auto v5 = a.noteOn(74, -1, 1.f);
    CHECK(v5.voice == v2.voice);
    // Same pitch again retriggers its own voice.
    auto v6 = a.noteOn(67, -1, 1.f);
    CHECK(v6.voice == v3.voice);
    // Note IDs win over pitches.
    lab::mi::VoiceAllocator<4> b;
    b.reset();
    b.setActiveVoices(4);
    auto x = b.noteOn(60, 7, 1.f);
    auto y = b.noteOn(62, 8, 1.f);
    CHECK(b.noteOff(60, 7).voice == x.voice);
    CHECK(b.noteOff(62, 8).voice == y.voice);
    // The same pitch again (new ID) retriggers its voice, which then answers to the new ID.
    auto z = b.noteOn(64, 9, 1.f);
    CHECK(b.noteOn(64, 10, 1.f).voice == z.voice);
    CHECK(b.noteOff(64, 9).type == lab::mi::VoiceAction::None);
    CHECK(b.noteOff(64, 10).voice == z.voice);
}

void testAllocatorMono()
{
    lab::mi::VoiceAllocator<4> a;
    a.reset();
    a.setActiveVoices(1);
    CHECK(a.noteOn(60, -1, 1.f).voice == 0);
    CHECK(a.noteOn(64, -1, 1.f).type == lab::mi::VoiceAction::Start);
    auto back = a.noteOff(64, -1);
    CHECK(back.type == lab::mi::VoiceAction::Repitch && back.pitch == 60);
    auto none = a.noteOff(72, -1);
    CHECK(none.type == lab::mi::VoiceAction::None);
    auto rel = a.noteOff(60, -1);
    CHECK(rel.type == lab::mi::VoiceAction::Release && rel.voice == 0);

    // Legato: an overlapping note is a pitch change, a detached one retriggers.
    lab::mi::VoiceAllocator<4> l;
    l.reset();
    l.setActiveVoices(1);
    l.setLegato(true);
    CHECK(l.noteOn(60, -1, 1.f).type == lab::mi::VoiceAction::Start);
    auto legato = l.noteOn(64, -1, 0.5f);
    CHECK(legato.type == lab::mi::VoiceAction::Repitch && legato.pitch == 64 && legato.velocity == 0.5f);
    l.noteOff(64, -1);
    l.noteOff(60, -1);
    CHECK(l.noteOn(67, -1, 1.f).type == lab::mi::VoiceAction::Start);
    CHECK(l.findVoice(67, -1) == 0 && l.findVoice(60, -1) == -1);
}

// --- ParamTable extensions -------------------------------------------------------------------

std::string format(const lab::params::ParamSpec &spec, double plain)
{
    char text[64];
    lab::params::formatValue(spec, lab::params::toNormalized(spec, plain), text, sizeof(text));
    return text;
}

void testParamTable()
{
    using lab::params::Display;
    using lab::params::Scale;
    static const char *const names[] = {"A", "Bee", "C"};
    const lab::params::ParamSpec list{"L", "L", "", Scale::Linear, Display::List, 0, 2, 1, 2, names, 0};
    CHECK(format(list, 0) == "A" && format(list, 1) == "Bee" && format(list, 2) == "C");
    CHECK(lab::params::toPlain(list, 0.74) == 1.0 && lab::params::toPlain(list, 0.76) == 2.0);
    double n = 0;
    CHECK(lab::params::parseValue(list, "bee", n) && lab::params::toPlain(list, n) == 1.0);
    const lab::params::ParamSpec voices{"V", "V", "", Scale::Linear, Display::Integer, 1, 8, 1, 7};
    CHECK(format(voices, 4) == "4");
    CHECK(lab::params::toNormalized(voices, 8) == 1.0);
    const lab::params::ParamSpec st{"S", "S", "st", Scale::Linear, Display::Semitones, -24, 24, 0};
    CHECK(format(st, 7) == "+7.0 st" && format(st, -12) == "-12.0 st");
    const lab::params::ParamSpec bip{"B", "B", "%", Scale::Linear, Display::Percent, -1, 1, 0};
    CHECK(format(bip, -0.35) == "-35 %");
    const lab::params::ParamSpec one{"O", "O", "", Scale::Linear, Display::Integer, 1, 1, 1, 0};
    CHECK(lab::params::toNormalized(one, 1) == 0.0 && format(one, 1) == "1");
    // Stable IDs of list rows.
    static const int32_t ids[] = {7, 3, 12};
    const lab::params::ParamSpec stable{"L", "L", "", Scale::Linear, Display::List, 0, 2, 0, 2, names, 0, ids};
    CHECK(lab::params::listStableId(stable, 2) == 12 && lab::params::listPosition(stable, 3) == 1);
    CHECK(lab::params::listPosition(stable, 5) == -1 && lab::params::listStableId(list, 2) == 2);
    const lab::params::ParamSpec db{"D", "D", "dB", Scale::Linear, Display::DecibelValue, -24, 24, 0};
    CHECK(format(db, 3) == "+3.0 dB");
}

// --- Wander clock ----------------------------------------------------------------------------

// Simulates a host: host blocks of `hostBlock` frames at `hostRate` with a ProcessContext-like
// transport, and the plug-in's DSP blocks of `dspBlock` samples at 48 kHz pulled through them.
// Returns the DSP times (s) of the ticks.
struct HostSim
{
    double hostRate = 44100;
    int hostBlock = 128;
    int dspBlock = 12;
    double tempo = 120;
    bool tempoValid = true, playing = true, positionValid = true;
    double ppqStart = 0;
    double barQuarters = 4;
    double jumpAt = -1, jumpTo = 0;
    int mode = lab::mi::kWanderTempo, division = 8;
    double rateHz = 1;
};

std::vector<double> runClock(const HostSim &h, double seconds)
{
    lab::mi::WanderClock clock;
    clock.reset();
    std::vector<double> ticks;
    double ppq = h.ppqStart, dspTime = 0;
    const double dt = h.dspBlock / 48000.0;
    bool jumped = false;
    for (double hostTime = 0; hostTime < seconds; hostTime += h.hostBlock / h.hostRate) {
        if (h.jumpAt >= 0 && !jumped && hostTime >= h.jumpAt) {
            ppq = h.jumpTo;
            jumped = true;
        }
        lab::mi::Transport t;
        t.tempoValid = h.tempoValid;
        t.tempo = h.tempo;
        t.playing = h.playing;
        t.positionValid = h.positionValid;
        t.ppq = ppq;
        t.barQuarters = h.barQuarters;
        clock.beginHostBlock(t, h.mode, h.division);
        const double hostEnd = hostTime + h.hostBlock / h.hostRate;
        while (dspTime < hostEnd) {
            if (clock.advance(dt, h.rateHz))
                ticks.push_back(dspTime);
            dspTime += dt;
        }
        if (h.playing)
            ppq += (h.hostBlock / h.hostRate) * h.tempo / 60.0;
    }
    return ticks;
}

// Every tick lies on the grid first + k * period (within `tolerance`), one tick per grid point
// between the first and the last tick, no doubles, none missing, and the last tick is within one
// period of the end.
bool onGrid(const std::vector<double> &ticks, double first, double period, double seconds, double tolerance)
{
    bool ok = !ticks.empty() && seconds - ticks.back() <= period + tolerance;
    long previous = -1000000;
    for (size_t i = 0; i < ticks.size() && ok; ++i) {
        const double k = (ticks[i] - first) / period;
        const long nearest = std::lround(k);
        ok = std::fabs(ticks[i] - (first + nearest * period)) <= tolerance && (i == 0 || nearest == previous + 1);
        previous = nearest;
    }
    if (!ok) {
        std::printf("  ticks:");
        for (double t : ticks)
            std::printf(" %.4f", t);
        std::printf("\n");
    }
    return ok;
}

void testWanderClock()
{
    const double dsp = 12 / 48000.0;
    HostSim h;   // 120 BPM, 1/4 (division 8) = 0.5 s, playing from 0
    std::vector<double> t = runClock(h, 4.0);
    std::printf("wander tempo lock 120 BPM 1/4 from ppq 0: %zu ticks, first %.4f, last %.4f\n", t.size(), t.front(), t.back());
    CHECK(onGrid(t, 0.0, 0.5, 4.0, 2 * dsp));

    h.ppqStart = 0.75;   // starts 3/16 into a quarter: the grid is at 0.125 s + k * 0.5 s
    t = runClock(h, 4.0);
    CHECK(!t.empty() && t[0] < dsp);                       // a new value as the transport starts
    CHECK(t.size() > 1 && onGrid(std::vector<double>(t.begin() + 1, t.end()), 0.125, 0.5, 4.0, 2 * dsp));

    h.ppqStart = 0;
    h.division = 11;     // 1/8 = 0.25 s, host blocks of 517 frames at 48 kHz
    h.hostRate = 48000;
    h.hostBlock = 517;
    t = runClock(h, 3.0);
    CHECK(onGrid(t, 0.0, 0.25, 3.0, 2 * dsp));

    h = HostSim();
    h.jumpAt = 1.3;      // locate back to ppq 0.25 at 1.3 s (cycle 2 -> cycle 0): a tick there,
    h.jumpTo = 0.25;     // then the grid continues from the new position: 1.3 + 0.375 + k * 0.5
    t = runClock(h, 3.0);
    bool sawJump = false, afterJumpOnGrid = true;
    for (double x : t) {
        if (std::fabs(x - 1.3) < 0.01)
            sawJump = true;
        if (x > 1.31)
            afterJumpOnGrid = afterJumpOnGrid && std::fabs(std::fmod(x - (1.3 + 0.375) + 10 * 0.5, 0.5)) < 0.01;
    }
    std::printf("wander locate at 1.3 s: tick there %s, later ticks on the new grid %s\n", sawJump ? "yes" : "no",
                afterJumpOnGrid ? "yes" : "no");
    CHECK(sawJump && afterJumpOnGrid);

    h = HostSim();
    h.playing = false;   // stopped, tempo 90: runs on its own at 60/90 s per quarter
    h.tempo = 90;
    t = runClock(h, 4.0);
    CHECK(onGrid(t, 0.0, 60.0 / 90.0, 4.0, 2 * dsp));

    h = HostSim();
    h.positionValid = false;   // tempo 150, no song position: 0.4 s per quarter, own phase
    h.tempo = 150;
    t = runClock(h, 4.0);
    CHECK(onGrid(t, 0.0, 0.4, 4.0, 2 * dsp));

    h = HostSim();
    h.tempoValid = false;      // no tempo at all: 120 BPM
    h.playing = false;
    h.positionValid = false;
    h.division = 3;            // 1 bar = 2 s
    t = runClock(h, 7.0);
    CHECK(onGrid(t, 0.0, 2.0, 7.0, 2 * dsp));

    h = HostSim();
    h.barQuarters = 3;         // 3/4: 1 bar = 3 quarters = 1.5 s
    h.division = 3;
    t = runClock(h, 7.0);
    CHECK(onGrid(t, 0.0, 1.5, 7.0, 2 * dsp));

    h = HostSim();
    h.mode = lab::mi::kWanderFree;   // Free, 3 Hz, whatever the song does
    h.rateHz = 3.0;
    h.jumpAt = 1.0;
    t = runClock(h, 3.0);
    CHECK(onGrid(t, 0.0, 1.0 / 3.0, 3.0, 2 * dsp));

    // Note phase: a tick at the note, then at W Rate.
    lab::mi::WanderNotePhase note;
    note.restart();
    std::vector<double> nt;
    for (int i = 0; i < 48000 / 12; ++i)
        if (note.advance(dsp, 4.0))
            nt.push_back(i * dsp);
    CHECK(onGrid(nt, 0.0, 0.25, 1.0, 2 * dsp));

    // Streams: Steps 100 % = sample and hold (the new value at once); 0 % = raised-cosine glide
    // from the old value to the new one over the cycle. Values stay in -1..1.
    lab::mi::WanderRandom random(42);
    lab::mi::WanderStream held, smooth;
    float lastHeld = 0, worst = 0;
    bool heldOk = true, inRange = true;
    for (int cycle = 0; cycle < 50; ++cycle) {
        for (int b = 0; b < 100; ++b) {
            const float phase = b / 100.f;
            const float x = held.process(b == 0, random, 1.f, phase);
            const float y = smooth.process(b == 0, random, 0.f, phase);
            // Marbles' lag at STEPS = S&H: the new value within a block (float rounding aside).
            if (b > 1)
                heldOk = heldOk && std::fabs(x - lastHeld) < 1e-5f;
            lastHeld = x;
            inRange = inRange && std::fabs(x) <= 1.f && std::fabs(y) <= 1.f;
            worst = std::max(worst, std::fabs(y));
        }
    }
    CHECK(heldOk && inRange);
    std::printf("wander streams: S&H holds between ticks: %s; all values within -1..1: %s\n", heldOk ? "yes" : "no",
                inRange ? "yes" : "no");
}

// --- Spec v1.4 modulation: rate knob, LFO shapes and clock, ADSR, Note source, Follower ---------

void testModulation()
{
    using namespace lab::mi;
    // Rate knob: left half = the 17 divisions (default 1 bar), right half = 0.02..20 Hz.
    CHECK(decodeRate(0.0).synced && decodeRate(0.0).division == 0);
    CHECK(decodeRate(rateKnobForDivision(3)).division == 3 && decodeRate(3.5 / 34).division == 3);
    CHECK(decodeRate(0.4999).synced && decodeRate(0.4999).division == 16);
    CHECK(!decodeRate(0.5).synced && std::fabs(decodeRate(0.5).hz - 0.02) < 1e-9);
    CHECK(std::fabs(decodeRate(1.0).hz - 20.0) < 1e-9);
    char text[32];
    formatRate(rateKnobForDivision(8), text, sizeof(text));
    CHECK(std::string(text) == "1/4");
    formatRate(0.75, text, sizeof(text));
    CHECK(std::string(text) == "0.63 Hz");
    formatPitch(0, text, sizeof(text));
    CHECK(std::string(text) == "Key");
    formatPitch(25, text, sizeof(text));
    CHECK(std::string(text) == "C2");

    // LFO shapes at known phases (Phase Free: the shared phase is used as given).
    WanderRandom random(7);
    const struct { int shape; float phase, want; } shapes[] = {
        {kShapeSine, 0.25f, 1.f}, {kShapeSine, 0.75f, -1.f}, {kShapeTriangle, 0.f, -1.f}, {kShapeTriangle, 0.5f, 1.f},
        {kShapeSawUp, 0.f, -1.f}, {kShapeSawUp, 0.75f, 0.5f}, {kShapeSawDown, 0.25f, 0.5f}, {kShapeSquare, 0.2f, 1.f},
        {kShapeSquare, 0.7f, -1.f},
    };
    bool shapesOk = true;
    for (const auto &c : shapes) {
        LfoVoice lfo;
        shapesOk = shapesOk && std::fabs(lfo.process(c.shape, false, false, c.phase, 1.0, 0.00025, random) - c.want) < 1e-4f;
    }
    CHECK(shapesOk);
    // S&H holds between ticks, Random glides; both stay in -1..1, and two voices differ.
    LfoVoice a, b;
    bool holdOk = true, rangeOk = true, differ = false;
    float last = 0;
    for (int i = 0; i < 4000; ++i) {
        const bool tick = i % 100 == 0;
        const float phase = (i % 100) / 100.f;
        const float x = a.process(kShapeSampleHold, false, tick, phase, 1.0, 0.00025, random);
        const float y = b.process(kShapeSampleHold, false, tick, phase, 1.0, 0.00025, random);
        if (i % 100 > 1)
            holdOk = holdOk && x == last;
        last = x;
        rangeOk = rangeOk && std::fabs(x) <= 1.f && std::fabs(y) <= 1.f;
        differ = differ || x != y;
    }
    CHECK(holdOk && rangeOk && differ);
    // LFO Phase Note: restarted, the voice's own phase starts from 0 (sine 0, rising).
    LfoVoice n;
    n.process(kShapeSine, true, false, 0.f, 2.0, 0.1, random);
    n.restart();
    const float atStart = n.process(kShapeSine, true, false, 0.9f, 2.0, 12 / 48000.0, random);
    CHECK(atStart >= 0.f && atStart < 0.01f);

    // LfoClock synced: 1/8 at 120 BPM from ppq 0.75 ticks on the song grid 0.125 + k x 0.25 s.
    LfoClock clock;
    std::vector<double> ticks;
    double ppq = 0.75, time = 0;
    const double dsp = 12 / 48000.0;
    for (int block = 0; block < 300; ++block) {   // host blocks of 512 at 48 kHz
        Transport t;
        t.tempoValid = t.playing = t.positionValid = true;
        t.tempo = 120;
        t.ppq = ppq;
        clock.beginHostBlock(t, rateKnobForDivision(11));
        for (int k = 0; k < 512 / 12 + (block % 3 == 0 ? 1 : 0); ++k, time += dsp)
            if (clock.advance(dsp))
                ticks.push_back(time);
        ppq = 0.75 + (block + 1) * 512 / 48000.0 * 2.0;
        time = (block + 1) * 512 / 48000.0;
    }
    CHECK(ticks.size() > 2 && onGrid(std::vector<double>(ticks.begin() + 1, ticks.end()), 0.125, 0.25, 3.2, 3 * dsp));
    CHECK(std::fabs(clock.hz() - 4.0) < 1e-9);
    // Free 5 Hz: hz() and ticks every 0.2 s.
    LfoClock free;
    free.beginHostBlock(Transport(), 0.5 + 0.5 * std::log(250.0) / std::log(1000.0));
    std::vector<double> ft;
    for (int i = 0; i < 4000 * 2; ++i)
        if (free.advance(dsp))
            ft.push_back(i * dsp);
    CHECK(std::fabs(free.hz() - 5.0) < 1e-6 && onGrid(ft, 0.0, 0.2, 2.0, 2 * dsp));

    // ADSR: linear attack, decay to sustain (99 % in Decay), release to 0 (99 % in Release).
    Adsr env;
    const float dt = 0.001f;
    env.gateOn();
    float peakAt = -1, v = 0;
    for (int i = 1; i <= 2000; ++i) {
        v = env.process(dt, 0.1f, 0.2f, 0.5f, 0.3f);
        if (peakAt < 0 && v >= 1.f)
            peakAt = i * dt;
    }
    CHECK(std::fabs(peakAt - 0.1f) < 0.0015f && std::fabs(v - 0.5f) < 1e-3f);
    env.gateOff();
    for (int i = 0; i < 300; ++i)
        v = env.process(dt, 0.1f, 0.2f, 0.5f, 0.3f);
    CHECK(v < 0.5f * 0.011f && v > 0.f);
    // Retrigger starts from the current level; a one-shot skips Sustain and ends at 0.
    env.gateOn();
    CHECK(env.process(dt, 0.1f, 0.2f, 0.5f, 0.3f) > v);
    Adsr shot;
    shot.trigger();
    for (int i = 0; i < 3000; ++i)
        v = shot.process(dt, 0.01f, 0.1f, 0.8f, 0.2f);
    CHECK(v == 0.f && !shot.active());

    // Note source: pads 1..16 (base, base + 15) over 0..1; steps 1 per note at 100 %, 1 per 2
    // notes at 50 %, down with a negative amount.
    CHECK(noteContinuous(48, 48) == 0.f && noteContinuous(63, 48) == 1.f && noteContinuous(40, 48) == 0.f);
    CHECK(noteSteps(51, 48, 1.f) == 3.f && noteSteps(51, 48, 0.5f) == 1.f && noteSteps(52, 48, 0.5f) == 2.f);
    CHECK(noteSteps(50, 48, -1.f) == -2.f);
    // Review 3 finding 3: symmetric, rounded towards 0: -50 % first moves on the same pad as +50 %.
    CHECK(noteSteps(49, 48, -0.5f) == 0.f && noteSteps(50, 48, -0.5f) == -1.f && noteSteps(49, 48, 0.5f) == 0.f);
    CHECK(noteSteps(47, 48, 0.5f) == 0.f && noteSteps(46, 48, 0.5f) == -1.f);

    // Follower: 0 dBFS square -> about 1 after 30 ms; then falls with 150 ms.
    Follower f;
    std::vector<float> x(24);
    for (int i = 0; i < 60; ++i) {
        for (int s = 0; s < 24; ++s)
            x[s] = (s & 1) ? 1.f : -1.f;
        f.process(x.data(), 24);
    }
    const float up = f.level();
    std::fill(x.begin(), x.end(), 0.f);
    for (int i = 0; i < 300; ++i)
        f.process(x.data(), 24);
    const float down = f.level();
    std::printf("modulation: S&H holds %s; follower 0 dBFS after 30 ms %.3f, 150 ms later %.3f\n", holdOk ? "yes" : "no", up, down);
    CHECK(up > 0.99f && std::fabs(down - std::exp(-1.f)) < 0.01f);
}

// --- Knob order and the dry/wet mix guard (2026-12-21) ----------------------------------------

void testDisplayOrderAndMix()
{
    using lab::params::isValidDisplayOrder;
    const uint32_t good[] = {2, 0, 1}, shortOrder[] = {0, 1}, repeated[] = {0, 1, 1}, outside[] = {0, 1, 3};
    CHECK(isValidDisplayOrder({}, 3));            // empty: ID order
    CHECK(isValidDisplayOrder(good, 3));
    CHECK(!isValidDisplayOrder(shortOrder, 3));   // was a silent fallback to ID order
    CHECK(!isValidDisplayOrder(repeated, 3));
    CHECK(!isValidDisplayOrder(outside, 3));

    // process() before prepare(): no division by zero, the wet signal is left as it is.
    lab::mi::DryWetMix mix;
    float dry[4] = {1, 1, 1, 1}, l[4] = {0.5f, 0.5f, 0.5f, 0.5f}, r[4] = {0.25f, 0.25f, 0.25f, 0.25f};
    mix.process(dry, dry, l, r, 4, 0.f);
    CHECK(l[3] == 0.5f && r[3] == 0.25f);
}

} // namespace

// Spec v1.7 "Outputs": the gain law and the level matching (engine/OutputPair.h).
void testOutputPair()
{
    using lab::mi::OutputPair;
    // Gains: corners exact.
    auto g = lab::mi::pairGains(0.5f, 1.f);
    CHECK(g.aLeft == 1.f && g.bLeft == 0.f && g.aRight == 0.f && g.bRight == 1.f);
    g = lab::mi::pairGains(0.5f, -1.f);
    CHECK(g.aLeft == 0.f && g.bLeft == 1.f && g.aRight == 1.f && g.bRight == 0.f);
    g = lab::mi::pairGains(0.f, 1.f);
    CHECK(g.aLeft == 1.f && g.bLeft == 0.f && g.aRight == 1.f && g.bRight == 0.f);
    g = lab::mi::pairGains(0.3f, 0.7f);
    CHECK(std::fabs(g.aLeft + g.bLeft - 1.f) < 1e-6f && std::fabs(g.aRight + g.bRight - 1.f) < 1e-6f);

    // Signals: A noise, B partly its inverse (correlation -0.8): their blend at 50 % loses level.
    const int rate = 48000, n = rate * 4;
    std::mt19937 rng(5);
    std::normal_distribution<float> nd(0.f, 0.1f);
    std::vector<float> a(n), b(n), hitA(n), hitB(n), l(n), r(n);
    for (int i = 0; i < n; ++i) {
        const float x = nd(rng), y = nd(rng);
        a[i] = x;
        b[i] = -0.8f * x + 0.6f * y;
        const float env = std::exp(-static_cast<float>(i % (rate / 4)) / (0.02f * rate));   // a hit every 250 ms
        hitA[i] = a[i] * env;
        hitB[i] = b[i] * env;
    }
    auto db = [](double p) { return 10.0 * std::log10(p); };

    // One output only, or each on its own side: exactly the input, no boost.
    {
        OutputPair p;
        p.process(a.data(), b.data(), l.data(), r.data(), n, 0.f, 0.6f);
        bool same = true;
        for (int i = 0; i < n; ++i)
            same = same && l[i] == a[i] && r[i] == a[i];
        CHECK(same);
        p.reset();
        p.process(a.data(), b.data(), l.data(), r.data(), n, 0.5f, 1.f);
        same = true;
        for (int i = 0; i < n; ++i)
            same = same && l[i] == a[i] && r[i] == b[i];
        CHECK(same && p.boost(0) == 1.f && p.boost(1) == 1.f);
    }
    // Steady blend: within 1 dB of the outputs heard separately, after it settles (0.5 s).
    for (float spread : {0.f, 0.5f}) {
        OutputPair p;
        p.process(a.data(), b.data(), l.data(), r.data(), n, 0.5f, spread);
        const auto gg = lab::mi::pairGains(0.5f, spread);
        double pa = 0, pb = 0, pl = 0, plain = 0;
        for (int i = rate / 2; i < n; ++i) {
            pa += a[i] * a[i];
            pb += b[i] * b[i];
            pl += l[i] * l[i];
            const float v = gg.aLeft * a[i] + gg.bLeft * b[i];
            plain += v * v;
        }
        const double ref = gg.aLeft * pa + gg.bLeft * pb;
        CHECK(db(plain / ref) < -3.0);                    // the blend alone loses level...
        CHECK(db(pl / ref) > -1.0 && db(pl / ref) < 0.5);   // ...and comes back to within 1 dB, never 0.5 above
    }
    // Percussive hits: the boost moves at most 0.5 dB per 10 ms and holds in the gaps; over the
    // hits the level lands within 1 dB of the outputs heard separately and never 0.5 dB above it.
    {
        OutputPair p;
        float last = 1.f, worstStep = 0.f;
        double pa = 0, pb = 0, pl = 0;
        for (int i = 0; i < n; i += 480) {
            p.process(hitA.data() + i, hitB.data() + i, l.data() + i, r.data() + i, 480, 0.5f, 0.f);
            if (i >= rate / 2) {
                worstStep = std::max(worstStep, std::fabs(20.f * std::log10(p.boost(0) / last)));
                for (int k = i; k < i + 480; ++k) {
                    pa += hitA[k] * hitA[k];
                    pb += hitB[k] * hitB[k];
                    pl += l[k] * l[k];
                }
            }
            last = p.boost(0);
        }
        CHECK(worstStep <= 0.5f);
        const double lv = db(pl / (0.5 * pa + 0.5 * pb));
        CHECK(lv > -1.0 && lv < 0.5);
    }
    // Two outputs that add up (B = A): nothing lost, so no boost.
    {
        OutputPair p;
        p.process(a.data(), a.data(), l.data(), r.data(), n, 0.5f, 0.f);
        CHECK(p.boost(0) == 1.f);
    }
}

int main()
{
    testGeneratorBypass();
    testGeneratorResampled(44100.0);
    testGeneratorResampled(96000.0);
    for (double rate : {48000.0, 44100.0, 88200.0, 96000.0, 32000.0})
        testProcessorLatency(rate);
    for (double rate : {48000.0, 44100.0, 88200.0, 96000.0, 32000.0})
        testMultiRateLatency(rate);
    testAllocatorPoly();
    testAllocatorMono();
    testParamTable();
    testWanderClock();
    testModulation();
    testDisplayOrderAndMix();
    testOutputPair();
    std::printf(failures ? "%d FAILURES\n" : "all mi tests passed\n", failures);
    return failures ? 1 : 0;
}
