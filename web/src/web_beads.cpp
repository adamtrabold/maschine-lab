// SPDX-License-Identifier: MIT
//
// Beans and Beans FX for the web: the C ABI the page's AudioWorklet calls, as web_glue.cpp is for the
// other plug-ins. The engine (plugins/plugins/beads/) is compiled unchanged. This file does what
// BeadsPlugin.cpp does around it, minus VST3 and saved states:
//   - the effect's three rate adapters, one per recording rate, and the short fade around a change of
//     Quality (which wipes the recording): the same steps as renderPiece() there,
//   - the instrument's adapter, and where in the engine's time each note falls (ahead()),
//   - non-finite input becomes 0, and the output is clipped at full scale.
//
// bd_picture() is only for the page's diagram. It reads what the engine holds after a block (the
// recording, the sounding grains, the delay's taps, the synth's waves) and changes nothing.
//
// flushDenormals(): wasm has no flush-to-zero mode, which the plug-ins set (web_pvoice.cpp has the story).
// After the input goes silent, the effect's filters ring down into denormals and a PC's processor then takes
// up to ten times as long. After each engine block those states are set to zero, as FTZ would have.
//
// Compiled with -DRandom=BeansRandom (web/build.sh): Beads' random generator is the shim's
// (plugins/upstream/beads_shim), and Plaits and Rings, in this same .wasm, keep stmlib's own.

#include "BeadsEngine.h"

#include "beads/resources.h"
#include "engine/DryWetMix.h"
#include "engine/MultiRateAdapter.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <memory>

const lab::mi::Transport &webTransport();   // web_glue.cpp: set by web_transport()

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

// Private members read for the picture, the way BeadsUpstream.h does it: no edit to any class.
namespace beads_upstream {
struct EngineFxOf { friend auto reach(EngineFxOf); };
struct EngineSynthOf { friend auto reach(EngineSynthOf); };
struct EngineControlOf { friend auto reach(EngineControlOf); };
struct EngineToneOf { friend auto reach(EngineToneOf); };
struct FxProcessorOf { friend auto reach(FxProcessorOf); };
struct SynthPartsOf { friend auto reach(SynthPartsOf); };
template struct ReachAny<EngineFxOf, &beads_plugin::Engine::fx_>;
template struct ReachAny<EngineSynthOf, &beads_plugin::Engine::synth_>;
template struct ReachAny<EngineControlOf, &beads_plugin::Engine::control_>;
template struct ReachAny<EngineToneOf, &beads_plugin::Engine::toneLevel_>;
template struct ReachAny<FxProcessorOf, &beads_plugin::FxCore::processor_>;
template struct ReachAny<SynthPartsOf, &beads_plugin::SynthCore::p_>;

/// One recorder's members: its two recordings (only one is in use), its grains and its playing speed.
template <typename Recorder> struct StereoLineOf { friend auto reach(StereoLineOf); };
template <typename Recorder> struct MonoLineOf { friend auto reach(MonoLineOf); };
template <typename Recorder> struct PlayerOf { friend auto reach(PlayerOf); };
template <typename Recorder> struct SpeedOf { friend auto reach(SpeedOf); };
template <typename Recorder> struct BlockersOf { friend auto reach(BlockersOf); };
template <typename Recorder> struct PreviousOf { friend auto reach(PreviousOf); };
template <typename Recorder> struct InputLimiterOf { friend auto reach(InputLimiterOf); };
template <typename Recorder> struct MultitapOf { friend auto reach(MultitapOf); };
#define BEANS_RECORDER(R)                                                                                              \
    template struct ReachAny<StereoLineOf<R>, &R::stereo_delay_line_>;                                                 \
    template struct ReachAny<MonoLineOf<R>, &R::mono_delay_line_>;                                                     \
    template struct ReachAny<PlayerOf<R>, &R::granular_player_>;                                                       \
    template struct ReachAny<SpeedOf<R>, &R::speed_>;                                                                  \
    template struct ReachAny<BlockersOf<R>, &R::dc_blocker_>;                                                          \
    template struct ReachAny<PreviousOf<R>, &R::previous_sample_>;                                                     \
    template struct ReachAny<InputLimiterOf<R>, &R::input_limiter_>;                                                   \
    template struct ReachAny<MultitapOf<R>, &R::multitap_delay_>;
BEANS_RECORDER(Digital)
BEANS_RECORDER(Vintage)
BEANS_RECORDER(CleanTape)
BEANS_RECORDER(DirtyTape)

using Heads = beads::PlayHead[beads::DelayController::NUM_HEADS];
using TapEnvelopes = beads::TapEnvelope[beads::DelayController::NUM_TAPS];
BEADS_REACH(HeadsOf, beads::DelayController, Heads, play_head_)
BEADS_REACH(SecondHeadsOf, beads::DelayController, Heads, slave_play_head_)
BEADS_REACH(TapEnvelopesOf, beads::DelayController, TapEnvelopes, tap_envelope_)
BEADS_REACH(MultiplierOf, beads::DelayController, float, multiplier_lp_)
BEADS_REACH(DelayShapeOf, beads::DelayController, float, shape_)
BEADS_REACH(DelayDensityOf, beads::DelayController, float, density_)
BEADS_REACH(HeadStartOf, beads::PlayHead, int, start_)
BEADS_REACH(HeadLeftOf, beads::PlayHead, int, remaining_)
BEADS_REACH(HeadPhaseOf, beads::PlayHead, float, phase_)
BEADS_REACH(HeadStepOf, beads::PlayHead, float, phase_increment_)
BEADS_REACH(HeadGainOf, beads::PlayHead, float, gain_)
BEADS_REACH(TapStepOf, beads::TapEnvelope, float, phase_increment_)
using Filters = stmlib::Svf[2];
BEADS_REACH(TapFiltersOf, beads::MultitapDelay, Filters, filter_)
BEADS_REACH(FilterState1Of, stmlib::Svf, float, state_1_)
BEADS_REACH(FilterState2Of, stmlib::Svf, float, state_2_)
BEADS_REACH(ReverbLp1Of, beads::Reverb, float, lp_1_)
BEADS_REACH(ReverbLp2Of, beads::Reverb, float, lp_2_)
BEADS_REACH(FlutterOf, beads::Processor, beads::WowAndFlutter, wow_and_flutter_)
BEADS_REACH(FlutterLpOf, beads::WowAndFlutter, float, lp_)
BEADS_REACH(ToneWaveOf, beads::WavetableVoice, float, wave_lp_)
BEADS_REACH(ToneBankOf, beads::WavetableVoice, int, bank_)
} // namespace beads_upstream

namespace {

using namespace beads_upstream;
using beads_plugin::Engine;
using beads_plugin::kMaxBlock;

constexpr int kMaxFrames = 1024;   // one render call; the worklet calls with <= 128
constexpr int kGrains = 32;
constexpr int kColumns = 256;      // the recording, newest first
constexpr int kHeader = 8, kGrainFields = 6;
constexpr int kPicture = kHeader + kGrains * kGrainFields + kColumns;

/// What a grain has played so far: upstream only keeps how much is left.
struct Played
{
    int left = 0;     // at the last look
    int samples = 0;
};

struct Beans
{
    explicit Beans(bool fx) : engine(fx), effect(fx) {}

    Engine engine;
    bool effect;
    double hostRate = 48000.0;
    float inL[kMaxFrames] = {}, inR[kMaxFrames] = {}, outL[kMaxFrames] = {}, outR[kMaxFrames] = {};

    lab::mi::GeneratorAdapter<kMaxBlock> instrumentAdapter;
    int64_t pulled = 0, made = 0;   // the instrument: host samples out, engine samples made
    static constexpr size_t kAdapterOfQuality[4] = {0, 2, 1, 2};   // as in BeadsPlugin.cpp
    lab::mi::MultiRateAdapter<lab::mi::ProcessorAdapter<6, 24000>, lab::mi::ProcessorAdapter<8, 32000>,
                              lab::mi::ProcessorAdapter<12, 48000>> effectAdapter;
    float fade = 1.f, fadeStep = 1.f;

    // For the picture
    Played played[kGrains];
    float columns[kColumns] = {};   // the loudest sample of each stretch, with its sign; a ring
    int column = 0, inColumn = 0, lastWrite = -1;
    float picture[kPicture] = {};
};

void startAdapters(Beans &h)
{
    if (h.effect) {
        h.effectAdapter.select(Beans::kAdapterOfQuality[h.engine.quality()]);
        h.effectAdapter.reset();
        h.fade = 1.f;
    } else {
        h.instrumentAdapter.reset();
        h.pulled = h.made = 0;
    }
}

/// Samples at the engine's rate from its next block to this moment of the page's.
double ahead(const Beans &h)
{
    return h.effect ? h.effectAdapter.ahead()
                    : static_cast<double>(h.pulled) * 48000.0 / h.hostRate - static_cast<double>(h.made);
}

// ---------------------------------------------------------------- the picture

const beads::Processor &processor(const Beans &h) { return *((*(h.engine.*reach(EngineFxOf()))).*reach(FxProcessorOf())); }

/// Calls visit(recorder, line) with the recorder and the recording in use.
template <typename Visit>
void withRecording(const beads::Processor &p, Visit &&visit)
{
    const auto pick = [&](const auto &recorder) {
        using Recorder = std::remove_cvref_t<decltype(recorder)>;
        if (p.mono())
            visit(recorder, recorder.*reach(MonoLineOf<Recorder>()));
        else
            visit(recorder, recorder.*reach(StereoLineOf<Recorder>()));
    };
    switch (p.media()) {
        case beads::Processor::MEDIA_DIRTY_TAPE: pick(p.*reach(DirtyTapeOf())); break;
        case beads::Processor::MEDIA_CLEAN_TAPE: pick(p.*reach(CleanTapeOf())); break;
        case beads::Processor::MEDIA_VINTAGE_DIGITAL: pick(p.*reach(VintageOf())); break;
        default: pick(p.*reach(DigitalOf())); break;
    }
}

/// Values below the smallest normal number become 0: see the top of the file.
void flushDenormals(Beans &h)
{
    const auto flush = [](float &x) {
        if (std::fabs(x) < FLT_MIN)
            x = 0.f;
    };
    const auto flushLimiter = [&](beads::Limiter &l) {
        flush(l.*reach(PeakOf()));
        flush(l.*reach(SmoothPeakOf()));
    };
    const auto flushReverb = [&](beads::Reverb &r) {
        flush(r.*reach(ReverbLp1Of()));
        flush(r.*reach(ReverbLp2Of()));
    };
    if (!h.effect) {
        auto &parts = *((*(h.engine.*reach(EngineSynthOf()))).*reach(SynthPartsOf()));
        flushReverb(parts.reverb);
        flushLimiter(parts.beforeReverb);
        flushLimiter(parts.output);
        return;
    }
    beads::Processor &p = const_cast<beads::Processor &>(processor(h));
    flushReverb(p.*reach(ReverbOf()));
    flushLimiter(p.*reach(BeforeReverbOf()));
    flushLimiter(p.*reach(OutputLimiterOf()));
    flush((p.*reach(FlutterOf())).*reach(FlutterLpOf()));
    withRecording(p, [&](const auto &recorder, const auto &) {
        using Recorder = std::remove_cvref_t<decltype(recorder)>;
        auto &r = const_cast<Recorder &>(recorder);
        const auto flushPair = [&](stmlib::Svf *filters) {
            for (int c = 0; c < 2; ++c) {
                flush(filters[c].*reach(FilterState1Of()));
                flush(filters[c].*reach(FilterState2Of()));
            }
        };
        flushPair(r.*reach(BlockersOf<Recorder>()));
        flushPair((r.*reach(MultitapOf<Recorder>())).*reach(TapFiltersOf()));
        flushLimiter(r.*reach(InputLimiterOf<Recorder>()));
        flush((r.*reach(PreviousOf<Recorder>())).l);
        flush((r.*reach(PreviousOf<Recorder>())).r);
    });
}

/// Reads back what the last block recorded, into the columns.
void followRecording(Beans &h)
{
    beads::Processor &p = const_cast<beads::Processor &>(processor(h));
    const int write = *p.mutable_delay_write_ptr();
    withRecording(p, [&](const auto &, const auto &line) {
        using Line = std::remove_cvref_t<decltype(line)>;
        constexpr int kLength = Line::MAX_DELAY, kPerColumn = kLength / kColumns;
        int fresh = h.lastWrite < 0 ? 0 : (h.lastWrite - write + kLength) % kLength;   // it runs downwards
        if (h.lastWrite < 0 || fresh > kMaxBlock) {   // a new, empty recording
            std::fill(h.columns, h.columns + kColumns, 0.f);
            h.column = h.inColumn = 0;
            fresh = 0;
        }
        for (; fresh > 0; --fresh) {
            const beads::FloatFrame f = line.template Read<beads::INTERPOLATION_ZOH>(fresh, 0.f);
            const float x = 0.5f * (f.l + f.r);
            float &c = h.columns[h.column];
            if (std::fabs(x) > std::fabs(c))
                c = x;
            if (++h.inColumn >= kPerColumn) {
                h.inColumn = 0;
                h.column = (h.column + 1) % kColumns;
                h.columns[h.column] = 0.f;
            }
        }
    });
    h.lastWrite = write;
}

template <typename Grain>
void followGrain(Played &played, const Grain &grain, int samples)
{
    const int left = grain.done() ? 0 : std::max(grain.remaining_samples(), 1);
    if (left == 0)
        played.samples = 0;
    else if (left > played.left)   // a new one
        played.samples = 0;
    else
        played.samples += samples;
    played.left = left;
}

/// After each engine block.
void follow(Beans &h, int samples)
{
    if (h.effect) {
        followRecording(h);
        withRecording(processor(h), [&](const auto &recorder, const auto &) {
            using Recorder = std::remove_cvref_t<decltype(recorder)>;
            const auto &grains = (recorder.*reach(PlayerOf<Recorder>())).*reach(CloudGrainsOf());
            const int own = samples / (processor(h).media() == beads::Processor::MEDIA_CLEAN_TAPE ? 2 : 1);
            for (int i = 0; i < kGrains; ++i)
                followGrain(h.played[i], grains[i], own);
        });
    } else if (!(h.engine.*reach(EngineControlOf())).freeze[0]) {   // held grains stand still
        const auto &grains = (*((*(h.engine.*reach(EngineSynthOf()))).*reach(SynthPartsOf()))).grains.*reach(WaveGrainsOf());
        for (int i = 0; i < kGrains; ++i)
            followGrain(h.played[i], grains[i], samples);
    }
}

/// How open a grain's fade is now, by upstream's own code on a copy.
float level(const beads::Grain &grain)
{
    const beads::GrainEnvelope &from = grain.*reach(FadeOf());
    beads::GrainEnvelope copy;
    copy.Init(48000.f);
    copy.*reach(FadeStageOf()) = from.*reach(FadeStageOf());
    copy.*reach(FadePhaseOf()) = from.*reach(FadePhaseOf());
    copy.*reach(FadeSmoothOf()) = from.*reach(FadeSmoothOf());
    return copy.Render() * std::clamp((grain.*reach(StealOf())).*reach(StealValueOf()), 0.f, 1.f);
}

float semitones(float ratio) { return ratio > 0.f ? 12.f * std::log2(ratio) : 0.f; }

struct Beads   // fills the picture's list
{
    float *at;
    int count = 0;
    void add(float place, float from, float to, float pitch, float open, bool backwards)
    {
        if (count == kGrains)
            return;
        const float fields[kGrainFields] = {place, from, to, pitch, open, backwards ? 1.f : 0.f};
        std::copy(fields, fields + kGrainFields, at + kGrainFields * count++);
    }
};

/// The delay's repeats as upstream places them (delay_controller.cc). Frozen: the play heads, each with the
/// slice it loops. Running: the taps' distances, and how loud each is from the same knobs.
void addTaps(const beads::Processor &p, float pitch, Beads &beads)
{
    const beads::DelayController &c = p.*reach(DelayOf());
    const auto longest = static_cast<float>(c.*reach(MaxDelayOf()));
    const float shape = c.*reach(DelayShapeOf());
    constexpr int kHeads = beads::DelayController::NUM_HEADS;
    if ((c.*reach(HeadsOf()))[0].done() && (c.*reach(HeadsOf()))[2].done()) {
        const beads::DelayClock &clock = c.*reach(ClockOf());
        const float times = std::clamp((c.*reach(MultiplierOf())) * 15.f + 1.f, 1.f, 16.f);
        const auto whole = static_cast<int>(times);
        const float next = std::clamp(0.5f + 8.f * (times - static_cast<float>(whole) - 0.5f), 0.f, 1.f);
        for (int t = 0; t < beads::DelayController::NUM_TAPS; ++t) {
            const beads::TapEnvelope &tap = (c.*reach(TapEnvelopesOf()))[t];
            const float step = tap.*reach(TapStepOf());
            const bool further = ((t & 1) != 0) == ((whole & 1) != 0);
            const float gain = (further ? next : 1.f - next) * clock.gain(t / kHeads);
            if (step <= 0.f || gain < 0.05f || ((t / 2) % 2 == 1 && c.*reach(DelayDensityOf()) <= 0.5f))
                continue;
            beads::TapEnvelope copy;   // Render() moves on by one step, then gives the level there
            copy.Init();
            copy.set_phase_increment(tap.phase());
            copy.Render(shape);
            const float place = 1.f / step / longest;
            beads.add(place, place, place, pitch, gain * std::clamp(copy.Render(shape), 0.f, 1.f), false);
        }
        return;
    }
    for (const bool second : {false, true}) {
        const auto &heads = second ? c.*reach(SecondHeadsOf()) : c.*reach(HeadsOf());
        for (int i = 0; i < kHeads; ++i) {
            const beads::PlayHead &head = heads[i];
            if (head.done())
                continue;
            beads::PlayHead copy;
            copy.Init();
            copy.*reach(HeadStartOf()) = head.*reach(HeadStartOf());
            copy.*reach(HeadLeftOf()) = head.*reach(HeadLeftOf());
            copy.*reach(HeadPhaseOf()) = head.*reach(HeadPhaseOf());
            copy.*reach(HeadGainOf()) = head.*reach(HeadGainOf());
            beads::DelayTap tap;
            copy.Render(&tap, shape, second);
            if (tap.gain < 0.01f)
                continue;
            const auto start = static_cast<float>(head.*reach(HeadStartOf()));
            beads.add(static_cast<float>(tap.delay >> 10) / longest, start / longest,
                      (start + 1.f / (head.*reach(HeadStepOf()))) / longest, pitch, tap.gain, false);
        }
    }
}

void drawFx(Beans &h)
{
    const beads::Processor &p = processor(h);
    float *out = h.picture;
    const bool delay = p.*reach(TransitionOf()) > 0.f;
    out[0] = delay ? 1.f : 0.f;
    Beads beads{out + kHeader};
    withRecording(p, [&](const auto &recorder, const auto &line) {
        using Recorder = std::remove_cvref_t<decltype(recorder)>;
        using Line = std::remove_cvref_t<decltype(line)>;
        constexpr float kLength = Line::MAX_DELAY;
        const float ratio = p.media() == beads::Processor::MEDIA_CLEAN_TAPE ? 2.f : 1.f;
        out[2] = kLength * ratio / p.sample_rate();
        out[3] = static_cast<float>(h.column) + static_cast<float>(h.inColumn) / (kLength / kColumns);
        if (delay) {
            addTaps(p, semitones(recorder.*reach(SpeedOf<Recorder>())), beads);
            return;
        }
        const auto &grains = (recorder.*reach(PlayerOf<Recorder>())).*reach(CloudGrainsOf());
        for (int i = 0; i < kGrains; ++i) {
            const beads::DelayGrain &g = grains[i];
            if (g.done())
                continue;
            const float speed = static_cast<float>(g.*reach(CloudSpeedOf())) / 1024.f;   // below 0: backwards
            const float place = static_cast<float>(g.*reach(CloudDelayOf())) / 1024.f / kLength;
            const float ahead = speed * static_cast<float>(g.remaining_samples()) / kLength;
            const float behind = speed * static_cast<float>(h.played[i].samples) / kLength;
            beads.add(place, place - ahead, place + behind, semitones(std::fabs(speed)), level(g), speed < 0.f);
        }
    });
    out[4] = static_cast<float>(beads.count);
    for (int i = 0; i < kColumns; ++i)
        out[kHeader + kGrains * kGrainFields + i] = h.columns[(h.column - i + kColumns) % kColumns];
}

void drawSynth(Beans &h)
{
    const auto &parts = *((*(h.engine.*reach(EngineSynthOf()))).*reach(SynthPartsOf()));
    float *out = h.picture;
    out[0] = 2.f;
    out[2] = 4.f;   // seconds: the longest grain, which spans the picture
    out[3] = 0.f;
    Beads beads{out + kHeader};
    const auto &grains = parts.grains.*reach(WaveGrainsOf());
    for (int i = 0; i < kGrains; ++i) {
        const beads::WavetableGrain &g = grains[i];
        if (g.done())
            continue;
        const float place = (static_cast<float>(g.*reach(WaveIndexOf())) + g.*reach(WaveBetweenOf())) / 15.f;
        const float all = 4.f * 48000.f;
        const float length = static_cast<float>(g.remaining_samples() + h.played[i].samples) / all;
        beads.add(place, place - 0.5f * length, place + 0.5f * length,
                  semitones(g.*reach(WaveFrequencyOf()) * 48000.f / beads::kWavetableRootNote), g.*reach(WaveLevelOf()), false);
    }
    out[4] = static_cast<float>(beads.count);
    out[5] = parts.voice.*reach(ToneWaveOf());
    out[6] = h.engine.*reach(EngineToneOf());
    out[7] = static_cast<float>(parts.voice.*reach(ToneBankOf()));
}

// ---------------------------------------------------------------- rendering

/// BeadsPlugin.cpp renderPiece(): the effect, with the output faded out and in around a change of quality.
void renderFx(Beans &h, const float *inL, const float *inR, float *outL, float *outR, int frames)
{
    while (frames > 0) {
        const bool changing = h.engine.wantsChange();
        if (changing && (h.fade <= 0.f || !h.engine.started()) && h.engine.change()) {   // nothing to fade yet
            h.effectAdapter.select(Beans::kAdapterOfQuality[h.engine.quality()]);
            h.lastWrite = -1;
        }
        const float target = h.engine.wantsChange() ? 0.f : 1.f;
        const int left = static_cast<int>(std::ceil(std::fabs(target - h.fade) / h.fadeStep));
        const int n = left > 0 ? std::min(frames, left) : frames;
        h.effectAdapter.process(inL, inR, outL, outR, n, [&h](const float *il, const float *ir, float *ol, float *orr) {
            const int samples = h.engine.block();
            float l[kMaxBlock], r[kMaxBlock];
            for (int s = 0; s < samples; ++s) {   // -400 dB, for the hit detector's filters: the same guard as Frings FX's
                const float tiny = (s & 1) ? -1e-20f : 1e-20f;
                l[s] = il[s] + tiny;
                r[s] = ir[s] + tiny;
            }
            h.engine.process(l, r, ol, orr);
            flushDenormals(h);
            follow(h, samples);
        });
        if (h.fade < 1.f || target < 1.f)
            for (int i = 0; i < n; ++i) {
                h.fade = target > h.fade ? std::min(h.fade + h.fadeStep, 1.f) : std::max(h.fade - h.fadeStep, target);
                outL[i] *= h.fade;
                outR[i] *= h.fade;
            }
        inL += n;
        inR += n;
        outL += n;
        outR += n;
        frames -= n;
    }
}

} // namespace

EXPORT(bd_new) Beans *bd_new(double rate, int effect)
{
    auto *h = new Beans(effect != 0);
    h->hostRate = rate;
    if (h->effect) {
        h->effectAdapter.prepare(rate);
        h->fadeStep = static_cast<float>(1.0 / (beads_plugin::kChangeFadeSeconds * rate));
    } else {
        h->instrumentAdapter.prepare(rate);
    }
    startAdapters(*h);
    return h;
}
/// As the plug-in's resetDsp(); the page sets the roles first.
EXPORT(bd_reset) void bd_reset(Beans *h)
{
    h->engine.reset();
    if (h->effect && h->engine.wantsChange()) {
        h->engine.change();
        h->lastWrite = -1;
    }
    startAdapters(*h);
    std::fill(std::begin(h->played), std::end(h->played), Played());
}
EXPORT(bd_set) void bd_set(Beans *h, int role, float value)
{
    if (role >= 0 && role < beads_plugin::kNumRoles)
        h->engine.setRole(role, value);
}
/// Once per render call, before its notes: the strips, pressure and the transport of web_transport().
EXPORT(bd_begin) void bd_begin(Beans *h, float bend, float modWheel, float channelPressure)
{
    h->engine.setPitchBend(bend);
    h->engine.setModWheel(modWheel);
    h->engine.setChannelPressure(channelPressure);
    h->engine.setTransport(webTransport(), ahead(*h));
}
EXPORT(bd_note_on) void bd_note_on(Beans *h, int pitch, int id, float velocity)
{
    h->engine.noteOn(pitch, id, velocity, ahead(*h));
}
EXPORT(bd_note_off) void bd_note_off(Beans *h, int pitch, int id) { h->engine.noteOff(pitch, id, ahead(*h)); }
EXPORT(bd_poly_pressure) void bd_poly_pressure(Beans *h, int pitch, float p) { h->engine.polyPressure(pitch, p); }
EXPORT(bd_in_l) float *bd_in_l(Beans *h) { return h->inL; }
EXPORT(bd_in_r) float *bd_in_r(Beans *h) { return h->inR; }
EXPORT(bd_out_l) float *bd_out_l(Beans *h) { return h->outL; }
EXPORT(bd_out_r) float *bd_out_r(Beans *h) { return h->outR; }
/// Renders `frames` at `offset` within the in/out buffers, like rr_render().
EXPORT(bd_render) void bd_render(Beans *h, int offset, int frames)
{
    offset = std::clamp(offset, 0, kMaxFrames);
    frames = std::clamp(frames, 0, kMaxFrames - offset);
    float *outL = h->outL + offset, *outR = h->outR + offset;
    if (h->effect) {
        float *inL = h->inL + offset, *inR = h->inR + offset;
        lab::mi::copyFiniteOrZero(inL, inL, frames);
        lab::mi::copyFiniteOrZero(inR, inR, frames);
        renderFx(*h, inL, inR, outL, outR, frames);
    } else {
        h->instrumentAdapter.pull(outL, outR, frames, [h](float *l, float *r) {
            h->engine.process(nullptr, nullptr, l, r);
            flushDenormals(*h);
            follow(*h, kMaxBlock);
            h->made += kMaxBlock;
        });
        h->pulled += frames;
    }
    for (int i = 0; i < frames; ++i) {
        outL[i] = std::clamp(outL[i], -1.f, 1.f);
        outR[i] = std::clamp(outR[i], -1.f, 1.f);
    }
}
EXPORT(bd_latency) int bd_latency(Beans *h) { return h->effect ? h->effectAdapter.latencySamples() : 0; }

/// What sounds now, for the page's diagram: bd_picture_size() numbers.
///   0 kind: 0 cloud, 1 delay, 2 synth · 1 frozen · 2 seconds the picture spans · 3 the newest column's
///   own number (0-255, so that the page can group columns alike as they move) plus how far it is filled · 4 grains in the list · synth only: 5 the steady tone's wave 0-1, 6 its level, 7 its bank
///   then 32 grains x (place, from, to: 0 = now, 1 = the oldest sound, or the first and last wave; semitones;
///   fade 0-1; 1 = backwards), then 256 columns of the recording, newest first.
EXPORT(bd_picture) const float *bd_picture(Beans *h)
{
    h->picture[1] = (h->engine.*reach(EngineControlOf())).freeze[0] ? 1.f : 0.f;
    if (h->effect)
        drawFx(*h);
    else
        drawSynth(*h);
    return h->picture;
}
EXPORT(bd_picture_size) int bd_picture_size() { return kPicture; }

/// One wave of the synth's banks as `points` (up to 256) heights, about -1 to 1. The tables hold the running
/// sum of each wave, so a height is the difference between neighbours.
EXPORT(bd_wave) const float *bd_wave(int bank, int wave, int points)
{
    static float out[256];
    points = std::clamp(points, 2, 256);
    const int16_t *table = beads::wav_integrated_waves
        + (std::clamp(bank, 0, 11) * 16 + std::clamp(wave, 0, 15)) * 260;
    const int stride = 256 / points;
    for (int i = 0; i < points; ++i)
        out[i] = static_cast<float>(table[(i + 1) * stride] - table[i * stride]) / static_cast<float>(stride) / 512.f;
    return out;
}
