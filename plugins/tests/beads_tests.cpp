// SPDX-License-Identifier: MIT
//
// Beans and Beans FX as a host sees them: loads the built plug-ins and checks archive/design/beads/spec.md's
// acceptance list. The numbers are that list's. (Against upstream's own sound: tests/beads_reference.py.)
//
//   beads_tests <Beans.vst3> <BeansFX.vst3> [quick|sweep] [only this number]
//
// Also built with the address, undefined-behaviour and thread checkers: tests/beads_sanitizers.sh.

#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/common/memorystream.h"
#include "public.sdk/source/vst/hosting/eventlist.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/module.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace {

// Parameter IDs (spec.md), the same in both unless named.
enum : ParamID { Density, Time, Size, Shape, Pitch, Freeze, Feedback, DryWet, SeedLatch, TimeAmt, SizeAmt, ShapeAmt, PitchAmt,
                 Quality, InputGain, Reverb, SeedSrc, SeedRate, FrzSrc, FrzRate, EnvA, EnvD, EnvS, EnvR, Drone = 46 };
constexpr ParamID Bank = Feedback;
constexpr double kNotes = 0.5, kClock = 1.0;   // Seed Src, Frz Src
constexpr double kMiddle = 0.48;   // Density: one grain per hit, and no random pan at this end
double quality(int q) { return q / 3.0; }
double division(int d) { return (d + 0.5) / 34.0; }   // 3: 1 bar, 8: 1/4, 11: 1/8, 14: 1/16

int failures = 0;
int checks = 0;
void check(int number, bool good, const std::string &what)
{
    ++checks;
    failures += !good;
    printf("%s %2d  %s\n", good ? "pass" : "FAIL", number, what.c_str());
    fflush(stdout);
}
template <typename... T>
std::string text(const char *format, T... values)
{
    char buffer[300];
    snprintf(buffer, sizeof(buffer), format, values...);
    return buffer;
}

struct Audio
{
    std::vector<float> l, r;
    size_t size() const { return l.size(); }
    bool operator==(const Audio &) const = default;
};
struct Note { int16 pitch; double from, to; float velocity = 1.f; };

VST3::Hosting::Module::Ptr modules[2];   // 0 Beans, 1 Beans FX
int blockSize = 256;

class Instance
{
public:
    Instance(bool effect, double rate = 48000, bool mono = false, const std::vector<char> *state = nullptr)
        : effect_(effect), rate_(rate), channels_(mono ? 1 : 2)
    {
        auto factory = modules[effect]->getFactory();
        for (auto &info : factory.classInfos())
            if (info.category() == kVstAudioEffectClass)
                component_ = factory.createInstance<IComponent>(info.ID());
        component_->initialize(&host_);
        processor_ = FUnknownPtr<IAudioProcessor>(component_);
        controller_ = FUnknownPtr<IEditController>(component_);
        SpeakerArrangement in = mono ? SpeakerArr::kMono : SpeakerArr::kStereo, out = SpeakerArr::kStereo;
        processor_->setBusArrangements(&in, effect ? 1 : 0, &out, 1);
        if (state)
            loaded = load(*state);
        ProcessSetup setup{kRealtime, kSample32, 1024, rate};
        processor_->setupProcessing(setup);
        component_->setActive(true);
        processor_->setProcessing(true);
    }
    ~Instance()
    {
        processor_->setProcessing(false);
        component_->setActive(false);
        component_->terminate();
    }

    bool load(const std::vector<char> &state)
    {
        MemoryStream stream(const_cast<char *>(state.data()), static_cast<TSize>(state.size()));
        return component_->setState(&stream) == kResultOk;
    }
    std::vector<char> save()
    {
        MemoryStream stream;
        if (component_->getState(&stream) != kResultOk)
            return {};
        return {stream.getData(), stream.getData() + stream.getSize()};
    }
    void set(ParamID id, double value) { pending_[id] = value; }
    double get(ParamID id) const { return controller_->getParamNormalized(id); }
    uint32 latency() const { return processor_->getLatencySamples(); }
    double seconds() const { return static_cast<double>(position_) / rate_; }

    using Source = std::function<float(int64_t frame, int channel)>;
    /// Plays on for `seconds`. Note times count from now.
    Audio play(double seconds, const Source &input = {}, const std::vector<Note> &notes = {})
    {
        Audio all;
        const auto total = static_cast<int64_t>(std::llround(seconds * rate_));
        const int64_t start = position_;
        for (int64_t done = 0; done < total;) {
            const auto n = static_cast<int32>(std::min<int64_t>(blockSize, total - done));
            std::vector<float> in[2], out[2];
            for (int c = 0; c < 2; ++c) {
                in[c].assign(n, 0.f);
                out[c].assign(n, 0.f);
                for (int32 i = 0; input && i < n; ++i)
                    in[c][i] = input(position_ + i, c);
            }
            float *ins[2] = {in[0].data(), in[1].data()}, *outs[2] = {out[0].data(), out[1].data()};
            AudioBusBuffers inBus, outBus;
            inBus.numChannels = channels_, inBus.channelBuffers32 = ins;
            outBus.numChannels = 2, outBus.channelBuffers32 = outs;
            ParameterChanges changes;
            for (const auto &[id, value] : pending_) {
                int32 index;
                changes.addParameterData(id, index)->addPoint(0, value, index);
                controller_->setParamNormalized(id, value);
            }
            pending_.clear();
            EventList events(64);
            for (int32 i = 0; i < n && !notes.empty(); ++i)
                for (const bool on : {false, true})
                    for (const Note &note : notes) {
                        if (start + static_cast<int64_t>(std::llround((on ? note.from : note.to) * rate_)) != position_ + i)
                            continue;
                        Event e{};
                        e.sampleOffset = i;
                        e.type = on ? Event::kNoteOnEvent : Event::kNoteOffEvent;
                        if (on)
                            e.noteOn = {0, note.pitch, 0.f, note.velocity, 0, -1};
                        else
                            e.noteOff = {0, note.pitch, 0.f, -1, 0.f};
                        events.addEvent(e);
                    }
            ProcessContext context{};
            context.tempo = tempo;
            context.timeSigNumerator = context.timeSigDenominator = 4;
            context.projectTimeMusic = ppq;
            context.state = ProcessContext::kTempoValid | ProcessContext::kTimeSigValid | ProcessContext::kProjectTimeMusicValid
                | (playing ? static_cast<uint32>(ProcessContext::kPlaying) : 0u);
            ProcessData data;
            data.processMode = kRealtime;
            data.symbolicSampleSize = kSample32;
            data.numSamples = n;
            data.numInputs = effect_ ? 1 : 0;
            data.inputs = effect_ ? &inBus : nullptr;
            data.numOutputs = 1;
            data.outputs = &outBus;
            data.inputParameterChanges = &changes;
            data.inputEvents = &events;
            data.processContext = &context;
            processor_->process(data);
            all.l.insert(all.l.end(), out[0].begin(), out[0].end());
            all.r.insert(all.r.end(), out[1].begin(), out[1].end());
            position_ += n;
            done += n;
            if (playing)
                ppq += n / rate_ * tempo / 60;
        }
        return all;
    }

    double tempo = 120, ppq = 0;
    bool playing = false;
    bool loaded = false;

private:
    HostApplication host_;
    IPtr<IComponent> component_;
    IPtr<IAudioProcessor> processor_;
    IPtr<IEditController> controller_;
    std::map<ParamID, double> pending_;
    bool effect_;
    double rate_;
    int channels_;
    int64_t position_ = 0;
};

// ---------------------------------------------------------------- signals and measurements

/// Plucks over a little noise, different left and right.
float music(int64_t frame, int channel)
{
    const double t = static_cast<double>(frame) / 48000;
    const double every = channel ? 0.375 : 0.25;
    const auto k = static_cast<int64_t>(t / every);
    const double local = t - static_cast<double>(k) * every;
    static constexpr double hz[5] = {220, 261.63, 329.63, 196, 440};
    const uint32_t noise = static_cast<uint32_t>(frame * 2 + channel) * 2654435761u;
    return static_cast<float>(0.3 * std::sin(2 * M_PI * hz[(k + channel) % 5] * local) * std::exp(-6 * local) * std::min(1.0, local * 500)
                              + 0.01 * (static_cast<double>(noise) / 4294967296.0 - 0.5));
}
double rms(const std::vector<float> &x, size_t from, size_t to)
{
    double sum = 0;
    to = std::min(to, x.size());
    for (size_t i = from; i < to; ++i)
        sum += static_cast<double>(x[i]) * x[i];
    return to > from ? std::sqrt(sum / static_cast<double>(to - from)) : 0;
}
double db(double x) { return 20 * std::log10(std::max(x, 1e-9)); }
double worstDifference(const Audio &a, const Audio &b, size_t from = 0)
{
    double worst = 0;
    for (size_t i = from; i < std::min(a.size(), b.size()); ++i)
        worst = std::max({worst, static_cast<double>(std::fabs(a.l[i] - b.l[i])), static_cast<double>(std::fabs(a.r[i] - b.r[i]))});
    return worst;
}
bool clean(const Audio &a)
{
    const auto fine = [](float x) { return std::isfinite(x) && std::fabs(x) <= 1.f; };
    return std::all_of(a.l.begin(), a.l.end(), fine) && std::all_of(a.r.begin(), a.r.end(), fine);
}
/// Where sound starts after silence of at least `quiet` samples.
std::vector<int64_t> onsets(const std::vector<float> &x, int quiet, float level = 1e-5f)
{
    std::vector<int64_t> found;
    int64_t last = -1000000;
    for (size_t i = 0; i < x.size(); ++i)
        if (std::fabs(x[i]) > level) {
            if (static_cast<int64_t>(i) - last > quiet)
                found.push_back(static_cast<int64_t>(i));
            last = static_cast<int64_t>(i);
        }
    return found;
}
/// The strongest frequency near `hz`, by a windowed transform refined around its peak.
double pitchNear(const std::vector<float> &x, double rate, double hz)
{
    const auto power = [&](double f) {
        double re = 0, im = 0;
        for (size_t i = 0; i < x.size(); ++i) {
            const double w = 0.5 - 0.5 * std::cos(2 * M_PI * static_cast<double>(i) / static_cast<double>(x.size()));
            re += w * x[i] * std::cos(2 * M_PI * f * static_cast<double>(i) / rate);
            im += w * x[i] * std::sin(2 * M_PI * f * static_cast<double>(i) / rate);
        }
        return re * re + im * im;
    };
    double best = hz;
    for (double step = hz * 0.01; step > hz * 1e-5; step /= 4) {
        double at = best, high = 0;
        for (int k = -6; k <= 6; ++k)
            if (const double p = power(best + k * step); p > high) {
                high = p;
                at = best + k * step;
            }
        best = at;
    }
    return best;
}

size_t knobBytes(const std::vector<char> &state)
{
    uint32_t count = 0;
    if (state.size() >= 12)
        std::memcpy(&count, state.data() + 8, 4);
    return 12 + 12 * static_cast<size_t>(count);
}
constexpr size_t kRecording = 784384;
bool sameRecording(const std::vector<char> &a, const std::vector<char> &b)
{
    return a.size() > kRecording && a.size() == b.size() && std::equal(a.end() - kRecording, a.end(), b.end() - kRecording);
}

/// A Beans FX that has recorded for a while and is frozen, playing one grain per note.
constexpr double kLength[4] = {16, 10.67, 8, 4};   // seconds of recording, by quality (twice that in mono)
std::unique_ptr<Instance> frozen(int q, bool mono, bool delay = false, double rate = 48000)
{
    const double ago = 1 / kLength[q] / (mono ? 2 : 1);   // Time: 1 s
    auto fx = std::make_unique<Instance>(true, rate, mono);
    fx->set(Quality, quality(q));
    fx->set(DryWet, 1);
    fx->set(SeedLatch, 0);
    fx->set(SeedSrc, kNotes);
    fx->set(Density, kMiddle);
    fx->set(Size, 0.75);
    if (delay) {
        fx->set(Size, 1);
        fx->set(Density, 0.3);
        fx->set(SeedLatch, 1);
        fx->set(SeedSrc, 0);
    }
    fx->play(2.5, music);
    fx->set(Time, 1.2 * ago);
    fx->play(0.3, music);
    fx->set(Time, ago);   // from above: the pot's dead zone sits on the other side
    fx->play(0.3, music);
    fx->set(Freeze, 1);
    fx->play(0.2, music);
    return fx;
}

// ---------------------------------------------------------------- the checks

void sounds(bool)
{
    for (int q = 0; q < 4; ++q) {
        Instance fx(true);
        fx.set(Quality, quality(q));
        fx.set(DryWet, 0);
        const Audio out = fx.play(2, [](int64_t i, int) { return static_cast<float>(0.5 * std::sin(2 * M_PI * 440 * static_cast<double>(i) / 48000)); });
        const double level = db(rms(out.l, 48000, 96000) / (0.5 / std::sqrt(2)));
        // Dirty Tape soft-clips its input, so at this level upstream alone is lower too (beads_reference.py, 3).
        const double expected = q == 0 ? -3.42 : -2.5;
        check(3, std::fabs(level - expected) < 0.1, text("quality %d, Dry/Wet 0 %%: %.2f dB (the module: %.2f)", q, level, expected));
    }
    {
        Instance fx(true);
        fx.set(DryWet, 1);
        const Audio out = fx.play(2, music);
        const auto first = onsets(out.l, 1, 1e-3f);
        check(4, !first.empty() && first[0] < 48000, text("Beans FX defaults, wet alone: first sound after %.2f s", first.empty() ? 99 : first[0] / 48000.0));
        Instance synth(false);
        const Audio tone = synth.play(3, {}, {{60, 0.1, 0.6}});
        const double playing = rms(tone.l, 9600, 24000), after = rms(tone.l, 3 * 48000 - 24000, 3 * 48000);
        check(4, playing > 0.01 && after < 1e-4, text("Beans defaults: %.1f dB on the note, %.1f dB two seconds after", db(playing), db(after)));
    }
    {
        // Every bank must sound the same whichever way it was reached, and unlike the others.
        std::vector<Audio> banks;
        bool same = true, differ = true;
        for (const int from : {0, 11}) {
            for (int b = 0; b < 12; ++b) {
                Instance synth(false);
                synth.set(Drone, 1);
                synth.set(DryWet, 0);
                synth.set(Bank, from / 11.0);
                synth.play(0.2);
                for (int step = from; step != b; step += b > step ? 1 : -1) {
                    synth.set(Bank, step / 11.0);
                    synth.play(0.05);
                }
                synth.set(Bank, b / 11.0);
                synth.play(0.5);
                Audio out = synth.play(0.5);
                // Compare the spectrum's shape: the phase depends on the way there.
                Audio shape;
                for (int h = 1; h <= 24; ++h) {
                    double re = 0, im = 0;
                    for (size_t i = 0; i < out.size(); ++i) {
                        re += out.l[i] * std::cos(2 * M_PI * 130.81 * h * static_cast<double>(i) / 48000);
                        im += out.l[i] * std::sin(2 * M_PI * 130.81 * h * static_cast<double>(i) / 48000);
                    }
                    shape.l.push_back(static_cast<float>(std::hypot(re, im) / static_cast<double>(out.size())));
                }
                shape.r = shape.l;
                if (from == 0)
                    banks.push_back(shape);
                else
                    same = same && worstDifference(shape, banks[b]) < 0.003;
            }
        }
        for (int a = 0; a < 12; ++a)
            for (int b = 0; b < a; ++b)
                differ = differ && worstDifference(banks[a], banks[b]) > 0.003;
        check(5, same && differ, text("12 banks: %s from below and from above, %s", same ? "the same" : "NOT the same", differ ? "all different" : "NOT all different"));
    }
}

/// Grains counted by their onsets: a steady input, short square grains, nothing else.
struct Count { int grains; std::vector<int64_t> at; uint32 latency; };
Count countGrains(double latch, double source, double density, const std::vector<Note> &notes, double seconds, double tempo = 120)
{
    Instance fx(true);
    fx.tempo = tempo;
    fx.set(DryWet, 1);
    fx.set(Shape, 0);
    fx.set(Size, 0.34);   // 9 ms
    fx.set(Density, density);
    const auto steady = [](int64_t, int) { return 0.4f; };
    fx.set(SeedLatch, 0);
    fx.play(1, steady);
    fx.set(SeedLatch, latch);
    fx.set(SeedSrc, source);
    fx.playing = true;
    const Audio out = fx.play(seconds, steady, notes);
    const auto at = onsets(out.l, 48);
    return {static_cast<int>(at.size()), at, fx.latency()};
}

void seeds(bool)
{
    std::vector<Note> sixteen, held{{60, 0.1, 1.1}};
    for (int i = 0; i < 16; ++i)
        sixteen.push_back({60, 0.1 + 0.1 * i, 0.15 + 0.1 * i});
    const auto row = [](const char *name, double latch, double source, double density, const std::vector<Note> &notes, int low, int high) {
        const int n = countGrains(latch, source, density, notes, 2).grains;
        check(6, n >= low && n <= high, text("%s: %d grains (expected %d to %d)", name, n, low, high));
    };
    row("Off, latched, Even", 1, 0, 0.27, {}, 12, 14);        // 130.8 Hz x 2^(-16 x 0.27) = 6.5 a second
    row("Off, latched, Middle", 1, 0, 0.5, {}, 0, 0);
    row("Off, latched, Random", 1, 0, 0.78, {}, 4, 24);
    row("Off, unlatched", 0, 0, 0.27, {}, 0, 0);
    row("16 notes, latched, Even to the left", 1, kNotes, 0, sixteen, 16, 16);
    row("16 notes, latched, Even at 4", 1, kNotes, 0.21, sixteen, 4, 4);
    row("16 notes, latched, Middle", 1, kNotes, 0.5, sixteen, 0, 0);
    row("16 notes, latched, Random at 100 %", 1, kNotes, 1, sixteen, 16, 16);
    row("16 notes, latched, Random half-way", 1, kNotes, 0.8, sixteen, 1, 12);
    row("16 notes, unlatched, Middle", 0, kNotes, 0.5, sixteen, 16, 16);
    row("1 s note, unlatched, Even", 0, kNotes, 0.27, held, 6, 8);
    row("Clock 1/16, latched, Even to the left", 1, kClock, 0, {}, 16, 16);
    row("Clock 1/16, unlatched, Middle", 0, kClock, 0.5, {}, 16, 16);
    row("Clock 1/16, unlatched, Even", 0, kClock, 0.1, {}, 32, 60);   // 43 a second, half of the time

    Instance synth(false);
    synth.set(DryWet, 0);
    const Audio two = synth.play(2, {}, {{60, 0.1, 1.9}, {67, 0.5, 1.0}});
    const auto hz = [&](double from, double near) {
        return pitchNear({two.l.begin() + static_cast<int>(from * 48000), two.l.begin() + static_cast<int>((from + 0.3) * 48000)}, 48000, near);
    };
    const double first = hz(0.15, 261.6), second = hz(0.6, 392), back = hz(1.3, 261.6);
    Instance grains(false);
    grains.set(DryWet, 1);
    grains.set(Size, 0.5);   // 33 ms
    grains.set(Density, kMiddle);
    const auto hits = onsets(grains.play(2, {}, {{60, 0.1, 1.9}, {67, 0.5, 1.0}}).l, 2400);
    check(7, std::fabs(first - 261.6) < 1 && std::fabs(second - 392) < 1 && std::fabs(back - 261.6) < 1 && hits.size() == 2,
          text("notes C4, then G4 over it, then G4 let go: %.1f, %.1f, %.1f Hz; %d grains", first, second, back, static_cast<int>(hits.size())));
}

void saving(bool quick)
{
    for (int q = 0; q < 4; ++q)
        for (const bool mono : {false, true})
            for (const bool delay : {false, true}) {
                const auto fx = frozen(q, mono, delay);
                const auto first = fx->save();
                Instance again(true, q % 2 ? 44100 : 48000, mono, &first);
                const auto second = again.save();
                again.play(0.5, music);
                const auto third = again.save();
                bool knobs = true;
                for (ParamID id = 0; id < 47; ++id)
                    knobs = knobs && again.get(id) == fx->get(id);
                const size_t wants = knobBytes(first) + 16 + 88 + kRecording;
                check(8, again.loaded && first.size() == wants && first == second && knobs && sameRecording(first, third),
                      text("quality %d %s %s: %zu bytes; saved again: %s; every knob: %s; the recording after playing: %s", q,
                           mono ? "mono" : "stereo", delay ? "delay" : "cloud", first.size(), first == second ? "identical" : "DIFFERENT",
                           knobs ? "same" : "DIFFERENT", sameRecording(first, third) ? "same" : "DIFFERENT"));
                if (quick && q > 0)
                    continue;
                // Two copies side by side.
                Instance a(true, 48000, mono, &first), b(true, 48000, mono, &first);
                const std::vector<Note> notes{{60, 0.01, 0.1}, {60, 0.5, 0.6}, {62, 3, 4}};
                const double length = quick ? 3 : 10;
                const Audio one = a.play(length, music, notes), two = b.play(length, music, notes);
                check(9, one == two && rms(one.l, 0, one.size()) > 0.001, text("quality %d %s %s: two copies %s for %.0f s", q,
                                                                               mono ? "mono" : "stereo", delay ? "delay" : "cloud", one == two ? "identical" : "DIFFER", length));
            }

    for (int q = 0; q < 4; ++q) {
        const auto fx = frozen(q, false);
        fx->play(8);   // the last grain and the limiters have long finished
        const auto state = fx->save();
        Instance again(true, 48000, false, &state);
        again.play(0.2);
        const std::vector<Note> notes{{60, 0.0, 0.05}, {60, 0.5, 0.55}, {60, 1.2, 1.25}};
        // The tape's wobble (quality 0) is a slow random of its own; everything else must be the same.
        const Audio original = fx->play(2, {}, notes), reopened = again.play(2, {}, notes);
        const double level = rms(original.l, 0, original.size()), worst = worstDifference(original, reopened);
        const double levels = db(rms(reopened.l, 0, reopened.size()) / level);
        check(10, level > 0.003 && (q == 0 ? std::fabs(levels) < 0.5 : worst < 1e-6),
              text("quality %d, original against reopened, 3 notes: largest difference %.2g, level %+.2f dB%s", q, worst, levels,
                   q == 0 ? " (tape wobble: compared by level)" : ""));
    }

    for (int q = 0; q < 4; ++q) {
        const auto fx = frozen(q, false, true);
        const auto state = fx->save();
        Instance again(true, 48000, false, &state);
        const Audio out = again.play(4), original = fx->play(4);
        const size_t edge = again.latency(), loop = static_cast<size_t>(48000 * kLength[q] * std::exp2(-18 * 0.2));
        const double start = db(rms(out.l, edge, edge + loop) / rms(out.l, edge + loop, edge + 2 * loop));
        const double whole = db(rms(out.l, edge, out.size()) / rms(original.l, 0, original.size()));
        check(11, std::fabs(start) < 0.5 && std::fabs(whole) < 1, text("quality %d, frozen delay reopened: first loop %+.1f dB against the second, all %+.1f dB against the original", q, start, whole));
    }
    {
        // Clocked delay: the loop's length is the clock's from the start. 1/8 at 100 BPM = 14400 samples.
        Instance fx(true);
        fx.tempo = 100;
        fx.playing = true;
        fx.set(Size, 1);
        fx.set(DryWet, 1);
        fx.set(Density, 0.475);
        fx.set(SeedSrc, kClock);
        fx.set(SeedRate, division(11));
        fx.play(6, music);
        fx.set(Freeze, 1);
        fx.play(1, music);
        const auto state = fx.save();
        Instance again(true, 48000, false, &state);
        again.tempo = 100;
        const Audio out = again.play(1.5);
        // The module lets a clock be up to 1 ms off before it follows (delay_clock.cc), so look there.
        double best = 1e9, total = 0;
        int loop = 0;
        for (int lag = 14400 - 48; lag <= 14400 + 48; ++lag) {
            double differs = 0;
            for (size_t i = 1000; i < 14000; ++i)
                differs += std::fabs(out.l[i] - out.l[i + lag]);
            if (differs < best) {
                best = differs;
                loop = lag;
            }
        }
        for (size_t i = 1000; i < 14000; ++i)
            total += std::fabs(out.l[i]);
        check(11, total > 1 && best < 0.25 * total, text("clocked frozen delay reopened: it repeats after %d samples from the first loop on (the clock's: 14400), %.1f %% different (it fades to the clock's length meanwhile)", loop, 100 * best / total));
    }
    {
        Instance fx(true);
        fx.set(Size, 1);
        fx.set(DryWet, 1);
        fx.set(Density, 0.3);   // 4 s x 2^(-18 x 0.2) = 0.33 s
        fx.set(Time, 0);        // once that
        fx.play(3, music);
        const auto state = fx.save();
        Instance again(true, 48000, false, &state);
        const Audio out = again.play(1.4, [](int64_t i, int) { return i == 4800 ? 0.8f : 0.f; });
        const auto echo = onsets(out.l, 4000, 0.05f);
        const double expected = 4800 + again.latency() + 192000 * std::exp2(-3.6);
        check(11, state.size() == knobBytes(state) && !echo.empty() && std::fabs(static_cast<double>(echo[0]) - expected) < 600,
              text("delay saved while not frozen: a click comes back after %.0f ms (expected %.0f), %.0f ms after opening", echo.empty() ? 0. : (echo[0] - 4800) / 48.0,
                   (expected - 4800) / 48, echo.empty() ? 0. : echo[0] / 48.0));
    }
    {
        const auto fx = frozen(3, false);
        fx->set(Quality, quality(1));
        fx->play(0.2, music);
        const auto state = fx->save();
        Instance again(true, 48000, false, &state);
        again.play(0.3, music);
        const auto still = again.save();
        again.set(Freeze, 0);
        again.play(0.1, music);
        again.set(Freeze, 1);
        again.play(0.1, music);
        const auto wiped = again.save();
        uint32_t before = 9, after = 9;
        std::memcpy(&before, state.data() + knobBytes(state) + 16, 4);
        if (wiped.size() > kRecording)
            std::memcpy(&after, wiped.data() + knobBytes(wiped) + 16, 4);
        const auto silent = std::count(wiped.end() - std::min(wiped.size(), kRecording), wiped.end(), 0);
        check(12, before == 3 && sameRecording(state, still) && after == 1 && silent > static_cast<long>(kRecording * 9 / 10),
              text("a waiting quality: saved recording has %u, after letting go %u and %.0f %% silence", before, after, 100. * silent / kRecording));
    }
    {
        Instance fx(true);
        fx.play(2, music);
        const auto state = fx.save();
        Instance again(true, 48000, false, &state);
        again.set(DryWet, 1);
        const Audio out = again.play(3, music);
        check(13, state.size() == knobBytes(state) && again.loaded && rms(out.l, 48000, 144000) > 0.003,
              text("not frozen: %zu bytes, knobs only; reopened, wet level %.1f dB", state.size(), db(rms(out.l, 48000, 144000))));
    }
    {
        // Held by a note, not by the knob: still held when it opens, and the note's next release lets go.
        Instance fx(true);
        fx.set(FrzSrc, kNotes);
        fx.play(2, music);
        fx.play(0.3, music, {{60, 0.1, 9}});
        const auto state = fx.save();
        Instance again(true, 48000, false, &state);
        again.play(1, music);
        const auto still = again.save();
        again.play(1, music, {{60, 0.1, 0.5}});
        check(8, state.size() > kRecording && sameRecording(state, still) && again.save().size() == knobBytes(state),
              "frozen by a held note: reopens frozen, until a note is played and let go");
    }
    {
        // Loading into a plug-in that is playing: an undo.
        const auto one = frozen(3, false), other = frozen(0, true);
        const auto state = one->save();
        const auto wants = Instance(true, 48000, false, &state).save();
        Instance running(true);
        running.play(1, music);
        running.load(state);
        const auto pending = running.save();
        running.play(0.5, music);
        const auto after = running.save();
        running.load(other->save());
        running.play(0.5, music);
        running.load(state);
        running.play(0.5, music);
        check(8, pending == wants && sameRecording(state, after) && sameRecording(state, running.save()), "loaded while playing, three times: each recording is there");
    }
}

void flipping(bool quick)
{
    // Every live stretch records a level kStep higher than the last, starting over after kLevels. In a whole
    // copy, the places written next (below the write position) hold the oldest sound, about 750 stretches back.
    // In a torn one they hold levels from the newest up. Several places are looked at, because the module fades
    // from the old level to the new over the first 256 samples, and once per round from the top level to 0.
    constexpr int kStep = 4, kLevels = 20000;
    Instance fx(true);
    fx.set(DryWet, 1);
    std::atomic<bool> stop{false};
    std::atomic<int> gaps{0};
    std::thread audio([&] {
        for (int64_t i = 0; !stop; ++i) {
            fx.set(Freeze, static_cast<double>(i % 2));
            const float level = static_cast<float>(1 + i / 2 * kStep % kLevels) / 32768.f;
            const Audio out = fx.play(256.0 / 48000, [&](int64_t, int) { return level; });
            gaps += !clean(out);
        }
    });
    int held = 0, torn = 0, saves = 0;
    std::string first;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    for (const int wanted = quick ? 60 : 400; held < wanted && std::chrono::steady_clock::now() < end; ++saves) {
        const auto state = fx.save();
        if (state.size() < kRecording)
            continue;
        ++held;
        const char *section = state.data() + knobBytes(state) + 16;
        uint32_t at;
        std::memcpy(&at, section + 8, 4);
        std::vector<int16_t> samples(2 * 192000);
        std::memcpy(samples.data(), section + 88, samples.size() * 2);
        const int newest = samples[2 * ((at + 1) % 192000)];
        if (newest == 0) {   // nothing recorded yet: an empty memory can't show a tear
            --held;
            continue;
        }
        int overwritten = 0;
        for (uint32_t back = 0; back < 256; back += 16)
            overwritten += (samples[2 * ((at + 192000 - back) % 192000)] - newest + kLevels) % kLevels < 50 * kStep;
        if (overwritten >= 4 && torn++ == 0)
            first = text("; first: save %d, newest level %d, the next places %d %d %d", held, newest, samples[2 * at], samples[2 * ((at + 192000 - 128) % 192000)],
                         samples[2 * ((at + 192000 - 240) % 192000)]);
    }
    stop = true;
    audio.join();
    check(14, held >= 60 && torn == 0 && gaps == 0, text("%d saves while Freeze flips every block: %d with a recording, %d torn, %d bad blocks", saves, held, torn, gaps.load()) + first);
}

uint32_t crc32(const char *data, size_t size)
{
    uint32_t crc = ~0u;
    for (size_t i = 0; i < size; ++i) {
        crc ^= static_cast<uint8_t>(data[i]);
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc & 1) ? 0xEDB88320u ^ (crc >> 1) : crc >> 1;
    }
    return ~crc;
}

std::unique_ptr<Instance> chord()
{
    auto synth = std::make_unique<Instance>(false);
    synth->set(DryWet, 1);
    synth->set(Size, 1);   // 4 s
    synth->set(Density, kMiddle);
    synth->set(Time, 0.4);
    synth->play(1.2, {}, {{48, 0.1, 0.9}, {52, 0.3, 0.9}, {55, 0.5, 0.9}});
    return synth;
}

void damage(bool quick)
{
    const auto fx = frozen(3, false);
    const auto good = fx->save();
    const auto synth = chord();
    synth->set(Freeze, 1);
    synth->play(0.1);
    const auto held = synth->save();
    for (const bool effect : {true, false}) {
        const auto &state = effect ? good : held;
        const size_t knobs = knobBytes(state);
        bool cut = true;
        for (int i = 0; i < 20; ++i) {
            const std::vector<char> some(state.begin(), state.begin() + static_cast<long>(knobs + (state.size() - knobs - 1) * i / 19));
            Instance again(effect, 48000, false, &some);
            const Audio out = again.play(0.1, music);
            cut = cut && again.loaded && again.get(Freeze) == 0 && again.get(DryWet) == 1 && clean(out);
        }
        std::vector<char> flipped = state;
        flipped[knobs + 5000 % (state.size() - knobs)] ^= 1;
        Instance wrong(effect, 48000, false, &flipped);
        const std::vector<char> tiny(state.begin(), state.begin() + static_cast<long>(knobs / 2));
        Instance half(effect, 48000, false, &tiny);
        check(15, cut && wrong.loaded && wrong.get(Freeze) == 0 && !half.loaded,
              text("%s: cut short at 20 places: knobs there, Freeze Off; one bit wrong: the same; cut inside the knobs: refused", effect ? "Beans FX" : "Beans"));
        // Wrong values under a right checksum: either refused, or harmless.
        uint32_t dice = 5;
        const auto next = [&] { return dice = dice * 1664525u + 1013904223u, dice >> 8; };
        bool fine = true;
        const int runs = quick ? 40 : 300;
        for (int i = 0; i < runs; ++i) {
            std::vector<char> bad = state;
            char *content = bad.data() + knobs + 16;
            const size_t size = bad.size() - knobs - 16, fields = effect ? 22 : size / 4;
            for (uint32_t k = 0; k < 1 + next() % 3; ++k) {
                const uint32_t values[6] = {0, 0xFFFFFFFFu, 0x7F800000u, 0x7FC00000u, next(), 1u << (next() % 32)};
                std::memcpy(content + 4 * (next() % fields), &values[next() % 6], 4);
            }
            const uint32_t crc = crc32(content, size);
            std::memcpy(content - 4, &crc, 4);
            Instance again(effect, 48000, false, &bad);
            fine = fine && again.loaded && clean(again.play(0.05, music, {{60, 0.01, 0.03}}));
        }
        check(15, fine, text("%s: %d states with wrong values under a right checksum: no crash, clean output", effect ? "Beans FX" : "Beans", runs));
    }
}

// ---------------------------------------------------------------- every frozen setting

/// Even noise, so that any part of the recording is as loud as any other.
float noise(int64_t frame, int channel)
{
    uint32_t x = static_cast<uint32_t>(frame * 2 + channel) * 2654435761u;
    x = (x ^ (x >> 15)) * 2246822519u;
    return static_cast<float>(0.4 * (static_cast<double>(x ^ (x >> 13)) / 4294967296.0 - 0.5));
}

/// The owner's rule: what Freeze holds comes back, at every setting. Record, freeze, save, a new instance, load.
/// quick: Density in steps of 5 %, the knob only. "sweep": steps of 1 % everywhere.
bool sweep = false;
void everyFrozenSetting(bool quick)
{
    const char *const froze[3] = {"knob", "notes", "clock"}, *const seeds[3] = {"off", "notes", "clock"};
    int cases = 0, lost = 0, wrong = 0;
    double worst = 0;
    std::string first;
    for (int q = 0; q < 4; ++q)
        for (const bool mono : {false, true})
            for (const bool delay : {true, false})
                for (int held = 0; held < (quick ? 1 : 3); ++held) {
                    const double rate = (q + held) % 2 ? 44100 : 48000;
                    Instance fx(true, rate, mono);
                    fx.set(Quality, quality(q));
                    fx.set(DryWet, 1);
                    fx.set(Shape, 0);   // loops without a fade: as loud from their first sample
                    fx.set(Size, delay ? 1 : 0.6);
                    fx.set(FrzRate, division(3));
                    fx.playing = true;
                    fx.play(kLength[q] * (mono ? 2.2 : 1.1), noise);   // the whole recording: a long loop may start anywhere in it
                    fx.set(FrzSrc, held * 0.5);
                    for (int seed = 0; seed < 3; ++seed)
                        for (const bool latched : {true, false}) {
                            const bool dense = delay && seed == 0 && latched;   // Density alone sets the loop's length here
                            if (quick && !dense)
                                continue;
                            const int step = sweep ? 1 : quick ? 5 : dense ? (held ? 5 : 2) : 25;
                            for (int d = 0; d <= 100; d += step) {
                                fx.set(SeedSrc, seed * 0.5);
                                fx.set(SeedLatch, latched);
                                fx.set(Density, d / 100.);
                                fx.set(Freeze, 0);
                                fx.ppq = 7.7;   // the clock that freezes is low until 8
                                fx.play(0.15, noise, {{60, 0, 0.1}});
                                if (held == 0)
                                    fx.set(Freeze, 1);
                                fx.play(0.1, noise, held == 1 ? std::vector<Note>{{60, 0, 9}} : std::vector<Note>{});
                                const auto state = fx.save();
                                Instance again(true, rate, mono, &state);
                                again.playing = true;
                                again.ppq = fx.ppq;
                                const auto second = again.save();
                                ++cases;
                                std::string fault;
                                if (state.size() <= kRecording)
                                    fault = "not saved";
                                else if (second != state)
                                    fault = second.size() <= kRecording ? "LOST" : "changed";
                                else {
                                    const Audio b = again.play(0.3, noise), a = fx.play(0.3, noise);
                                    const auto after = again.save();
                                    if (!clean(a) || !clean(b) || !sameRecording(state, after)) {
                                        fault = "not held";
                                    }
                                    else if (delay) {
                                        const double limit = dense ? 2 : 3.5;
                                        double apart = db(rms(b.l, 4800, b.size())) - db(rms(a.l, 4800, a.size()));
                                        // The original may still be fading to a new clock, which the copy opens
                                        // at. Then what counts is where both arrive. Play heads start fresh: two
                                        // on loops of one length may be in or out of step (3 dB).
                                        if (std::fabs(apart) > limit) {
                                            const Audio later = fx.play(1, noise), reopened = again.play(1, noise);
                                            apart = db(rms(reopened.l, 24000, 44100)) - db(rms(later.l, 24000, 44100));
                                        }
                                        worst = std::max(worst, std::fabs(apart));
                                        if (std::fabs(apart) > limit)
                                            fault = text("%+.1f dB", apart);
                                    }
                                }
                                if (!fault.empty()) {
                                    ++(fault == "LOST" ? lost : wrong);
                                    if (first.empty())
                                        first = "; first: ";
                                    if (first.size() < 1200)
                                        first += text("[quality %d %s %s, seed %s %s, frozen by %s, Density %d %%: %s] ", q, mono ? "mono" : "stereo", delay ? "delay" : "cloud",
                                                      seeds[seed], latched ? "latched" : "unlatched", froze[held], d, fault.c_str());
                                }
                            }
                        }
                }
    check(26, lost == 0 && wrong == 0, text("%d frozen settings saved and reopened: %d recordings lost, %d otherwise wrong; levels within %.1f dB", cases, lost, wrong, worst) + first);
}

/// Clocks close to the slowest that the delay follows, longer than some recordings allow for.
void slowClocks(bool)
{
    int lost = 0, cases = 0;
    for (int q = 0; q < 4; ++q)
        for (const bool mono : {false, true}) {
            Instance fx(true, 48000, mono);
            fx.set(Quality, quality(q));
            fx.set(DryWet, 1);
            fx.set(Size, 1);
            fx.set(SeedSrc, kClock);
            fx.set(SeedRate, division(3));
            fx.set(Density, kMiddle);
            fx.playing = true;
            fx.tempo = 60.2;   // a bar: 3.99 s
            fx.play(13, noise);
            fx.set(Freeze, 1);
            fx.play(0.5, noise);
            const auto state = fx.save();
            Instance again(true, 48000, mono, &state);
            ++cases;
            lost += state.size() <= kRecording || again.save() != state || rms(again.play(1).l, 9600, 48000) < 0.003;
        }
    check(26, lost == 0, text("a tick every 3.99 s, %d cases: %d lost or silent", cases, lost));
}

/// Held by the clock when saved: still held after opening, until that clock next goes high and low again. The
/// host's song position reaches the engine a few ms after its first sample when a converter is in between.
void clockHolds(bool)
{
    for (const double rate : {44100., 48000.}) {
        int let = 0;
        for (int q = 0; q < 4; ++q) {
            Instance fx(true, rate);
            fx.set(Quality, quality(q));
            fx.set(FrzSrc, kClock);
            fx.set(FrzRate, division(3));   // 1 bar: high for two beats
            fx.playing = true;
            fx.ppq = 3;
            fx.play(0.7, noise);   // past the bar at 4
            const auto state = fx.save();
            Instance again(true, rate, false, &state);
            again.playing = true;
            again.ppq = fx.ppq;
            again.play(0.5, noise);
            let += !sameRecording(state, again.save());
        }
        check(26, let == 0, text("frozen by a clock, %.0f Hz: %d of 4 qualities let go right after opening", rate, let));
    }
}

/// Saved while the delay still fades from one clock length to the next: it opens at the new one.
void changingClock(bool)
{
    Instance fx(true);
    fx.set(Quality, 1);
    fx.set(Size, 1);
    fx.set(SeedSrc, kNotes);
    fx.set(SeedLatch, 1);
    fx.play(3, noise, {{60, 0.5, 0.6}, {60, 1.2, 1.3}, {60, 1.9, 2.0}, {60, 2.6, 2.7}});   // every 0.7 s
    fx.play(0.85, noise, {{60, 0.3, 0.4}, {60, 0.45, 0.5}});                             // 0.7 s, then 0.15 s
    fx.set(Freeze, 1);
    fx.play(0.01, noise);
    fx.set(Freeze, 0);
    fx.play(1.05, noise, {{60, 0.25, 0.3}, {60, 0.95, 1.0}});   // 0.7 s again
    fx.play(0.15, noise, {{60, 0.05, 0.1}});                     // and 0.15 s, too soon for the fade to be over
    fx.set(Freeze, 1);
    fx.play(0.02, noise);
    const auto state = fx.save();
    float length = 0;
    std::memcpy(&length, state.data() + knobBytes(state) + 16 + 20, 4);
    check(26, std::fabs(length - 7200) < 100, text("saved in the middle of a change of clock: opens with loops of %.0f samples (the new clock's: 7200)", length));
}

/// A right checksum and size, but odd values beside the recording: it still opens, frozen, with every sample.
/// The same for the synth's chord.
void oddHelpers(bool)
{
    const auto put = [](std::vector<char> state, size_t field, uint32_t value) {
        char *content = state.data() + knobBytes(state) + 16;
        std::memcpy(content + 4 * field, &value, 4);
        const uint32_t crc = crc32(content, state.size() - knobBytes(state) - 16);
        std::memcpy(content - 4, &crc, 4);
        return state;
    };
    const uint32_t odd[8] = {0, 1, 0xFFFFFFFFu, 0x7F800000u, 0xFF800000u, 0x7FC00000u, 0x7F7FFFFFu, 0x80000000u};
    for (const bool effect : {true, false}) {
        std::vector<char> state;
        if (effect)
            state = frozen(1, false, true)->save();
        else {
            const auto synth = chord();
            synth->set(Freeze, 1);
            synth->play(0.1);
            state = synth->save();
        }
        // Not the first two fields of the effect's: without quality and channels the bytes can't be read.
        const size_t from = effect ? 2 : 0, to = effect ? 22 : (state.size() - knobBytes(state) - 16) / 4;
        int cases = 0, lost = 0, dirty = 0;
        std::string first;
        for (size_t field = from; field < to; field += field < 80 ? 1 : 7)
            for (const uint32_t value : odd) {
                const auto bad = put(state, field, value);
                Instance again(effect, 48000, false, &bad);
                const bool kept = again.get(Freeze) == 1 && (effect ? sameRecording(state, again.save()) : again.save().size() == state.size());
                const bool fine = clean(again.play(0.03, music)) && (!effect || sameRecording(state, again.save()));
                ++cases;
                if (!kept && lost++ == 0)
                    first = text("; first: field %zu = %08x", field, value);
                dirty += !fine;
            }
        check(26, lost == 0 && dirty == 0, text("%s: %d odd values under a right checksum: %d lost what was held, %d misbehaved", effect ? "Beans FX" : "Beans", cases, lost, dirty) + first);
    }
}

void frozenComesBack(bool quick)
{
    oddHelpers(quick);
    clockHolds(quick);
    changingClock(quick);
    if (!quick)
        slowClocks(quick);
    everyFrozenSetting(quick);
}

void heldChord(bool)
{
    const auto synth = chord();
    synth->set(Freeze, 1);
    const Audio original = synth->play(4);
    const auto state = synth->save();
    Instance again(false, 48000, false, &state);
    const Audio reopened = again.play(4);
    // The copy is the moment just after the first frozen block, so the two are a few samples apart.
    int lag = 0;
    double best = 1e9;
    for (int k = 0; k <= 48; ++k) {
        double sum = 0;
        for (size_t i = 24000; i < 34000; ++i)
            sum += std::fabs(original.l[i + k] - reopened.l[i]);
        if (sum < best) {
            best = sum;
            lag = k;
        }
    }
    double worst = 0;
    for (size_t i = 2000; i + lag < original.size(); ++i)
        worst = std::max({worst, std::fabs(static_cast<double>(original.l[i + lag]) - reopened.l[i]), std::fabs(static_cast<double>(original.r[i + lag]) - reopened.r[i])});
    const double level = rms(reopened.l, 24000, reopened.size());
    std::string notes;
    for (const double hz : {130.81, 164.81, 196.0})
        notes += text(" %.2f", pitchNear({reopened.l.begin() + 48000, reopened.l.begin() + 96000}, 48000, hz));
    check(16, level > 0.01 && worst < 1e-4 * 0.5, text("held chord reopened: largest difference %.2g at a level of %.3f, %d samples apart; notes at%s Hz; state %zu bytes", worst, level, lag, notes.c_str(), state.size()));
    const auto twice = Instance(false, 48000, false, &state).save();
    check(16, twice == state && state.size() > knobBytes(state), "saved again: identical");
    {
        // Very short grains, caught at every stage of theirs.
        bool all = true;
        for (int i = 0; i < 30; ++i) {
            Instance fast(false);
            fast.set(SeedLatch, 1);
            fast.set(SeedSrc, 0);
            fast.set(Density, i % 2 ? 0.0 : 1.0);
            fast.set(Size, 0.3 + 0.01 * (i % 10));
            fast.set(Bank, (i % 12) / 11.0);
            fast.set(Time, i % 3 / 2.0);
            fast.play(0.5 + 0.0013 * i);
            fast.set(Freeze, 1);
            fast.play(0.01);
            const auto one = fast.save();
            const auto two = Instance(false, 48000, false, &one).save();
            all = all && one.size() > knobBytes(one) && one == two;
        }
        check(16, all, "30 dense clouds of short grains, held: each comes back");
    }
    again.set(Freeze, 0);
    const Audio after = again.play(6);
    check(16, rms(after.l, 0, 4800) > 0.01 && rms(after.l, 5 * 48000, 6 * 48000) < 1e-4, "let go after reopening: the chord goes on, and fades as its grains finish");
}

void safety(bool quick)
{
    uint32_t dice = 11;
    const auto next = [&] { return dice = dice * 1664525u + 1013904223u, static_cast<double>(dice >> 8) / 16777216.0; };
    for (const bool effect : {true, false}) {
        bool fine = true;
        int runs = 0;
        // Each run: a new instance, mostly in delay mode, with everything jumping about.
        for (double left = quick ? 60 : 600; left > 0; ++runs) {
            Instance p(effect, runs % 3 == 0 ? 44100 : (runs % 3 == 1 ? 48000 : 96000), next() < 0.3);
            blockSize = 1 + static_cast<int>(next() * 700);
            for (int step = 0; step < 40; ++step) {
                for (int k = 0; k < 4; ++k) {
                    const auto id = static_cast<ParamID>(next() * 47);
                    const double v = next();
                    p.set(id, v < 0.25 ? 0 : (v < 0.5 ? 1 : next()));
                }
                if (effect && next() < 0.5)
                    p.set(Size, 1);
                if (next() < 0.3)
                    p.set(Freeze, next() < 0.6);
                p.tempo = 20 + next() * 280;
                p.playing = next() < 0.7;
                if (next() < 0.2)
                    p.ppq = next() * 100;
                const double length = next() * (quick ? 0.4 : 0.6);
                const double at = next() * length;
                fine = clean(p.play(length, [&](int64_t i, int c) { return 3.f * music(i, c); }, {{static_cast<int16>(next() * 127), at, at + next() * 0.2, 0.7f}})) && fine;
                left -= length;
                if (next() < 0.03) {
                    const auto state = p.save();
                    fine = p.load(state) && fine;
                }
            }
        }
        blockSize = 256;
        {
            Instance p(effect);
            const Audio out = p.play(2, [](int64_t i, int c) { return i == 24000 ? NAN : (i == 30000 ? INFINITY : music(i, c)); }, {{60, 0.1, 1.9}});
            fine = fine && clean(out) && rms(out.l, 72000, 96000) > 0.001;
        }
        for (const char *at : {"3000", "0"}) {
            setenv("LAB_TEST_NAN_AT_BLOCK", at, 1);
            Instance p(effect);
            unsetenv("LAB_TEST_NAN_AT_BLOCK");
            p.set(DryWet, 0.6);
            const Audio out = p.play(4, music, {{60, 0.1, 3.9}});
            fine = fine && clean(out) && rms(out.l, 3 * 48000, 4 * 48000) > 0.001;
        }
        check(18, fine, text("%s: random settings, tempo, freezing and reloading, %d runs, %.0f s: nothing but numbers within +-1; NaN in the input, and one forced into the DSP, pass", effect ? "Beans FX" : "Beans", runs, quick ? 60. : 600.));
    }
    {
        // Every tick distance after a restored delay, on the first samples.
        bool fine = true;
        Instance fx(true);
        fx.set(Size, 1);
        fx.set(DryWet, 1);
        fx.set(SeedSrc, kNotes);
        fx.set(Density, 0);
        fx.play(2.5, music, {{60, 1.6, 1.7}, {60, 1.9, 2}});
        fx.set(Freeze, 1);
        fx.play(0.1, music);
        const auto state = fx.save();
        for (int i = 0; i < 40; ++i) {
            Instance again(true, 48000, false, &state);
            const double gap = i / 48000.0;
            fine = clean(again.play(0.3, music, {{60, 0, 0.0001}, {62, gap, gap + 0.0001}, {64, gap * 2, gap * 2 + 0.01}})) && fine;
        }
        check(17, fine, "a restored frozen delay with ticks from its first sample on, 0 to 39 samples apart");
        // The three ways into upstream's faults, with the jacks: Dens Src ADSR/LFO at -100 %, last bank at the top.
        for (int i = 0; i < (quick ? 10 : 60); ++i) {
            Instance d(true);
            d.set(Quality, quality(i % 4));
            d.set(Size, 1);
            d.set(Density, 0.72 + 0.001 * (i % 60));
            d.set(32, 2 / 8.0);   // Dens Src: LFO
            d.set(33, i % 2);     // Dens Amt
            d.set(34, 4 / 6.0);   // Square
            d.set(35, division(8 + i % 9));
            d.play(1.6 + 0.01 * i, music);
            d.set(Freeze, 1);
            fine = clean(d.play(1, music)) && fine;
        }
        Instance synth(false);
        synth.set(Bank, 1);
        synth.set(Time, 1);
        synth.set(TimeAmt, 1);
        synth.set(24, 3 / 7.0);   // Wave Src: Note
        fine = clean(synth.play(1, {}, {{100, 0.1, 0.9}})) && fine;
        synth.set(24, 0);   // Random
        synth.set(SeedLatch, 1);
        synth.set(SeedSrc, 0);
        synth.set(Density, 0.1);
        fine = clean(synth.play(2)) && fine;
        check(17, fine, "density CV with a frozen free delay; the last wave of the last bank");
    }
}

void rates(bool)
{
    for (const double rate : {44100.0, 48000.0, 96000.0}) {
        uint32 latency = 0;
        bool steady = true;
        std::string found;
        double worst = 0;
        Instance fx(true, rate);
        fx.set(DryWet, 1);
        fx.set(Shape, 0);   // an even level, so that the tone has one frequency
        fx.set(Size, 1);
        fx.set(Density, 0.3);
        for (const int q : {3, 2, 1, 0}) {
            fx.set(Quality, quality(q));
            const Audio out = fx.play(5, [&](int64_t i, int) { return static_cast<float>(0.3 * std::sin(2 * M_PI * 440 * static_cast<double>(i) / rate)); });
            latency = latency ? latency : fx.latency();
            steady = steady && fx.latency() == latency;
            const double hz = pitchNear({out.l.end() - static_cast<long>(rate), out.l.end()}, rate, 440);
            const double cents = 1200 * std::log2(hz / 440);
            if (q >= 2)
                worst = std::max(worst, std::fabs(cents));
            found += text(" %d: %+.2f ct %.1f dB", q, cents, db(rms(out.l, out.size() - static_cast<size_t>(rate), out.size())));
        }
        Instance synth(false, rate);
        synth.set(DryWet, 0);
        const Audio tone = synth.play(1.5, {}, {{69, 0, 1.4}});
        const double cents = 1200 * std::log2(pitchNear({tone.l.begin() + static_cast<long>(0.4 * rate), tone.l.begin() + static_cast<long>(1.2 * rate)}, rate, 440) / 440);
        check(19, steady && worst < 1 && std::fabs(cents) < 1, text("%.0f Hz: latency %u for every quality; quality%s; the synth's A4 %+.2f ct", rate, latency, found.c_str(), cents));
    }
}

void clocks(bool)
{
    for (const double tempo : {60.0, 120.0, 174.0}) {
        const Count c = countGrains(1, kClock, 0, {}, 4, tempo);
        // Every onset against the sample its tick belongs to. The envelope's first audible sample is a fixed
        // distance after the tick: the first onset sets it, and it must be small.
        const double period = 48000 * 60 / tempo / 4;
        double worst = 0;
        const int64_t offset = c.at.empty() ? 0 : c.at[0] - c.latency;
        for (size_t i = 0; i < c.at.size(); ++i)
            worst = std::max(worst, std::fabs(static_cast<double>(c.at[i] - c.latency - offset) - std::ceil(static_cast<double>(i) * period - 1e-3)));
        check(20, c.at.size() > 10 && worst == 0 && offset >= 0 && offset <= 3,
              text("%.0f BPM, 1/16: %d ticks, each on its sample (off by %.0f at most), sound %d samples after the tick", tempo, c.grains, worst, static_cast<int>(offset)));
    }
    // Even at 4, through a stop and a jump: grains only on the beat.
    Instance fx(true);
    fx.set(DryWet, 1);
    fx.set(Shape, 0);
    fx.set(Size, 0.34);
    fx.set(Density, 0.21);
    const auto steady = [](int64_t, int) { return 0.4f; };
    fx.play(1, steady);
    fx.set(SeedSrc, kClock);
    bool onBeat = true, stops = false;
    int grains = 0;
    for (const double from : {0.0, 2.25, 7.0, 0.75, 33.5}) {
        fx.playing = true;
        fx.ppq = from;
        const Audio out = fx.play(3, steady);
        for (const int64_t at : onsets(out.l, 240)) {
            const double beat = from + (static_cast<double>(at) - fx.latency()) / 24000;
            if (at < fx.latency())
                continue;   // still from before
            onBeat = onBeat && std::fabs(beat - std::round(beat)) < 0.001;
            ++grains;
        }
        if (stops = !stops; stops) {   // every other time: a jump while playing
            fx.playing = false;
            fx.play(0.37, steady);
        }
    }
    check(20, onBeat && grains >= 28, text("Even at 4, started at five places, after stops and jumps: %d grains, %s", grains, onBeat ? "all on the beat" : "NOT all on the beat"));
}

void together(bool)
{
    const auto settings = [](Instance &p, bool effect) {
        p.set(Density, 0.85);
        p.set(TimeAmt, 0.9);
        p.set(PitchAmt, 0.8);
        if (!effect) {
            p.set(SeedLatch, 1);
            p.set(SeedSrc, 0);
        }
    };
    for (const bool effect : {true, false}) {
        Instance alone(effect);
        settings(alone, effect);
        const Audio reference = alone.play(3, music);
        Audio both[2];
        {
            Instance a(effect), b(effect);
            settings(a, effect);
            settings(b, effect);
            for (int i = 0; i < 300; ++i)
                for (int k = 0; k < 2; ++k) {
                    const Audio part = (k ? b : a).play(0.01, music);
                    both[k].l.insert(both[k].l.end(), part.l.begin(), part.l.end());
                    both[k].r.insert(both[k].r.end(), part.r.begin(), part.r.end());
                }
        }
        Audio threads[2];
        {
            Instance a(effect), b(effect);
            settings(a, effect);
            settings(b, effect);
            std::thread one([&] { threads[0] = a.play(3, music); }), two([&] { threads[1] = b.play(3, music); });
            one.join();
            two.join();
        }
        const bool same = worstDifference(both[0], reference) == 0 && worstDifference(both[1], reference) == 0;
        const bool parallel = threads[0] == reference && threads[1] == reference;
        check(21, same && parallel && rms(reference.l, 0, reference.size()) > 0.001,
              text("%s: beside another one: %s; on two threads at once: %s", effect ? "Beans FX" : "Beans", same ? "identical" : "DIFFERENT", parallel ? "identical" : "DIFFERENT"));
    }
}

} // namespace

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: beads_tests Beans.vst3 BeansFX.vst3 [quick|sweep] [number]\n");
        return 2;
    }
    setenv("LAB_TEST_WANDER_SEED", "33", 1);   // the same dice in every instance
    for (int i = 0; i < 2; ++i) {
        std::string error;
        modules[i] = VST3::Hosting::Module::create(argv[1 + i], error);
        if (!modules[i]) {
            fprintf(stderr, "beads_tests: %s: %s\n", argv[1 + i], error.c_str());
            return 2;
        }
    }
    bool quick = false;
    int only = 0;
    for (int i = 3; i < argc; ++i) {
        quick = quick || strcmp(argv[i], "quick") == 0;
        sweep = sweep || strcmp(argv[i], "sweep") == 0;
        only = atoi(argv[i]) ? atoi(argv[i]) : only;
    }
    const struct { int first, last; void (*run)(bool); } groups[] = {
        {3, 5, sounds}, {6, 7, seeds}, {8, 13, saving}, {14, 14, flipping}, {15, 15, damage}, {16, 16, heldChord}, {17, 18, safety},
        {19, 19, rates}, {20, 20, clocks}, {21, 21, together}, {26, 26, frozenComesBack}};
    for (const auto &g : groups)
        if (!only || (only >= g.first && only <= g.last))
            g.run(quick);
    printf("%d of %d checks failed\n", failures, checks);
    return failures ? 1 : 0;
}
