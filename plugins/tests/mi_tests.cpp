// SPDX-License-Identifier: MIT
//
// Tests of common/mi (rate/block adapters, voice allocator) and of the table extensions in
// common/vst/ParamTable. Plain asserts, no framework (as NI's common_tests.cpp).

#include "RateAdapter.h"
#include "VoiceAllocator.h"
#include "Wander.h"
#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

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

std::string format(const lab::vst::ParamSpec &spec, double plain)
{
    char text[64];
    lab::vst::formatValue(spec, lab::vst::toNormalized(spec, plain), text, sizeof(text));
    return text;
}

void testParamTable()
{
    using lab::vst::Display;
    using lab::vst::Scale;
    static const char *const names[] = {"A", "Bee", "C"};
    const lab::vst::ParamSpec list{STR16("L"), STR16("L"), STR16(""), Scale::Linear, Display::List, 0, 2, 1, 2, names, 0};
    CHECK(format(list, 0) == "A" && format(list, 1) == "Bee" && format(list, 2) == "C");
    CHECK(lab::vst::toPlain(list, 0.74) == 1.0 && lab::vst::toPlain(list, 0.76) == 2.0);
    double n = 0;
    CHECK(lab::vst::parseValue(list, "bee", n) && lab::vst::toPlain(list, n) == 1.0);
    const lab::vst::ParamSpec voices{STR16("V"), STR16("V"), STR16(""), Scale::Linear, Display::Integer, 1, 8, 1, 7};
    CHECK(format(voices, 4) == "4");
    CHECK(lab::vst::toNormalized(voices, 8) == 1.0);
    const lab::vst::ParamSpec st{STR16("S"), STR16("S"), STR16("st"), Scale::Linear, Display::Semitones, -24, 24, 0};
    CHECK(format(st, 7) == "+7.0 st" && format(st, -12) == "-12.0 st");
    const lab::vst::ParamSpec bip{STR16("B"), STR16("B"), STR16("%"), Scale::Linear, Display::Percent, -1, 1, 0};
    CHECK(format(bip, -0.35) == "-35 %");
    const lab::vst::ParamSpec one{STR16("O"), STR16("O"), STR16(""), Scale::Linear, Display::Integer, 1, 1, 1, 0};
    CHECK(lab::vst::toNormalized(one, 1) == 0.0 && format(one, 1) == "1");
    // Stable IDs of list rows.
    static const int32_t ids[] = {7, 3, 12};
    const lab::vst::ParamSpec stable{STR16("L"), STR16("L"), STR16(""), Scale::Linear, Display::List, 0, 2, 0, 2, names, 0, ids};
    CHECK(lab::vst::listStableId(stable, 2) == 12 && lab::vst::listPosition(stable, 3) == 1);
    CHECK(lab::vst::listPosition(stable, 5) == -1 && lab::vst::listStableId(list, 2) == 2);
    const lab::vst::ParamSpec db{STR16("D"), STR16("D"), STR16("dB"), Scale::Linear, Display::DecibelValue, -24, 24, 0};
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

} // namespace

int main()
{
    testGeneratorBypass();
    testGeneratorResampled(44100.0);
    testGeneratorResampled(96000.0);
    for (double rate : {48000.0, 44100.0, 88200.0, 96000.0, 32000.0})
        testProcessorLatency(rate);
    testAllocatorPoly();
    testAllocatorMono();
    testParamTable();
    testWanderClock();
    std::printf(failures ? "%d FAILURES\n" : "all mi tests passed\n", failures);
    return failures ? 1 : 0;
}
