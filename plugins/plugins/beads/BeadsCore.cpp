// SPDX-License-Identifier: MIT

#include "BeadsCore.h"

#include "beads/resources.h"

#include <cmath>
#include <cstring>
#include <new>
#include <type_traits>

namespace beads_plugin {

using namespace beads_upstream;
using beads::FloatFrame;

namespace {

constexpr size_t kBank = 262144;   // beads.cc: three banks of 256 KB
// The last 256 frames of the memory hold what comes in just after freezing, for the crossfade when it
// ends (dsp/delay_line.h). Everything before them is the recording.
constexpr size_t kRecordingBytes = 3 * kBank - 256 * sizeof(FloatFrame);
constexpr size_t kReverbSize = 32768;

/// Little-endian fields, whatever machine this runs on.
struct Writer
{
    std::vector<uint8_t> &out;
    void u32(uint32_t v)
    {
        for (int i = 0; i < 4; ++i)
            out.push_back(static_cast<uint8_t>(v >> (8 * i)));
    }
    void f32(float v)
    {
        uint32_t bits;
        std::memcpy(&bits, &v, 4);
        u32(bits);
    }
};
/// Reads values beside a recording or a chord. One that is out of range is brought into it, never a reason
/// to refuse the rest: the content's size and checksum are right by now, and what Freeze held must come back.
struct Reader
{
    std::span<const uint8_t> in;
    size_t at = 0;
    uint32_t u32()
    {
        uint32_t v = 0;
        for (int i = 0; i < 4; ++i)
            v |= static_cast<uint32_t>(in[at++]) << (8 * i);
        return v;
    }
    int integer(int low, int high) { return std::clamp(static_cast<int32_t>(u32()), low, high); }
    float number(float low, float high)
    {
        const uint32_t bits = u32();
        float v;
        std::memcpy(&v, &bits, 4);
        return std::isnan(v) ? std::clamp(0.f, low, high) : std::clamp(v, low, high);
    }
};

beads::GainControl::SoftClippingMode clipping(int quality)   // beads.cc ConfigureAndStartCodec
{
    return quality == beads::Processor::MEDIA_DIRTY_TAPE ? beads::GainControl::SOFT_CLIPPING_MODE_ON
        : quality == beads::Processor::MEDIA_CLEAN_TAPE ? beads::GainControl::SOFT_CLIPPING_MODE_DYNAMIC
                                                         : beads::GainControl::SOFT_CLIPPING_MODE_OFF;
}

beads::SeedButtonState button(bool latched)
{
    return latched ? beads::SEED_BUTTON_STATE_LOCKED : beads::SEED_BUTTON_STATE_OFF;
}

/// The song decides which ticks the divider lets through, not a count carried over from before.
void setTickNumber(beads::TriggerGenerator &triggers, int tick)
{
    if (tick < 0)
        return;
    triggers.*reach(PulseCountOf()) = tick % 48;               // upstream counts to 48
    triggers.*reach(ResetIntervalOf()) = 0x7fffffff;           // don't start again at 0 after a long gap
}

/// The firmware converts to integers and clips here.
void clipOut(const FloatFrame *in, float *outL, float *outR, int n)
{
    for (int i = 0; i < n; ++i) {   // written so that a NaN stays visible to the caller
        outL[i] = std::min(std::max(in[i].l, -1.f), 0.999999f);
        outR[i] = std::min(std::max(in[i].r, -1.f), 0.999999f);
    }
}

} // namespace

// ---------------------------------------------------------------- FxCore

FxCore::FxCore()
    : recording_(3 * kBank), reverb_(kReverbSize), parts_(new Parts()), processor_(&parts_->processor),
      gain_(&parts_->gain)
{
    init();
}

void FxCore::init()
{
    uint8_t *banks[3] = {recording_.data(), recording_.data() + kBank, recording_.data() + 2 * kBank};
    processor_->Init(banks, reverb_.data());
    gain_->Init(48000.f, beads::GainControl::SOFT_CLIPPING_MODE_OFF, true);
}

void FxCore::configure(int quality, bool mono)
{
    const bool reset = mono != processor_->mono();
    processor_->Configure(static_cast<beads::Processor::Media>(quality), mono);
    gain_->Init(processor_->sample_rate(), clipping(quality), reset);
    guard_ = DelayGuard();   // upstream's clock counts from here
}

void FxCore::process(ControlBlock &c, uint8_t gain, const float *inL, const float *inR, float *outL, float *outR)
{
    const int n = block();
    beads::Codec::Frame in[kMaxBlock];
    const auto toCodec = [](float v) {   // the codec clips at full scale
        return static_cast<int32_t>(std::clamp(static_cast<double>(v), -1.0, 0.9999999) * 2147483648.0);
    };
    for (int i = 0; i < n; ++i)
        in[i] = {toCodec(inL[i]), toCodec(inR[i])};
    FloatFrame wet[kMaxBlock], dry[kMaxBlock];
    gain_->Process(true, gain, false, mono(), in, dry, static_cast<size_t>(n));

    beads::ModulatedParameter density = c.density;
    stmlib::GateFlags *seed = c.seedPatched ? c.seed : nullptr;
    guard_.apply(*processor_, density, seed, c.latched, static_cast<size_t>(n));
    setTickNumber((*processor_).*reach(TriggersOf()), c.tickNumber);
    processor_->Process(button(c.latched), seed, c.freeze, density, c.parameters, c.mix, dry, wet, static_cast<size_t>(n));
    clipOut(wet, outL, outR, n);
}

void FxCore::restart()
{
    const int was = quality();
    const bool wasMono = mono();
    // No allocation: a new object in the same, zeroed place.
    Parts *parts = parts_.get();
    parts->~Parts();
    new (parts) Parts();
    init();
    configure(was, wasMono);
}

void FxCore::quiet()
{
    beads::Processor &p = *processor_;
    ((p.*reach(DigitalOf())).*reach(DigitalPlayerOf())).Reset();
    ((p.*reach(VintageOf())).*reach(VintagePlayerOf())).Reset();
    ((p.*reach(CleanTapeOf())).*reach(CleanTapePlayerOf())).Reset();
    ((p.*reach(DirtyTapeOf())).*reach(DirtyTapePlayerOf())).Reset();
    (p.*reach(ReverbOf())).Init(reverb_.data(), p.sample_rate());
}

void FxCore::settled()
{
    quiet();
    if (loaded_)
        setLevels(loadedLevels_);
}

void FxCore::setLevels(const Levels &levels)
{
    size_t i = 0;
    for (beads::Limiter *limiter : {&((*processor_).*reach(BeforeReverbOf())), &((*processor_).*reach(OutputLimiterOf()))}) {
        (*limiter).*reach(PeakOf()) = levels[i++];
        (*limiter).*reach(SmoothPeakOf()) = levels[i++];
    }
}

void FxCore::setDelay(bool on) { (*processor_).*reach(TransitionOf()) = on ? 1.5f : -1.5f; }

void FxCore::settleGain(uint8_t gain)
{
    const float x = static_cast<float>(gain) / 255.f;   // gain_control.cc
    (*gain_).*reach(ManualGainOf()) = 1.f + 39.f * x * x * x * x;
}

namespace {
constexpr size_t kFxHeader = (3 + 19) * 4;
uint32_t bitsOf(float v)
{
    uint32_t bits;
    std::memcpy(&bits, &v, 4);
    return bits;
}
}

size_t FxCore::sectionSize() { return kFxHeader + kRecordingBytes; }

void FxCore::note(float timeKnob)
{
    const beads::DelayController &controller = (*processor_).*reach(DelayOf());
    const beads::DelayClock &clock = controller.*reach(ClockOf());
    const auto &slicers = controller.*reach(SlicersOf());
    size_t i = 0;
    // One set at a time: odd while it is being written, and save() reads again if it saw that or a change.
    const uint32_t before = notedCount_.load(std::memory_order_relaxed);
    notedCount_.store(before + 1, std::memory_order_relaxed);
    const auto put = [&](uint32_t v) { noted_[i++].store(v, std::memory_order_release); };
    put((*processor_).*reach(TransitionOf()) > 0.f ? 1 : 0);
    // The clock keeps a new length waiting while it still fades to the one before. What a project comes back to
    // is the length it was on its way to.
    const auto &lengths = clock.*reach(IntervalsOf());
    const bool due = clock.*reach(ChangeDueOf()) && clock.fade() < 1.f;
    put(bitsOf(due ? lengths[1] : lengths[0]));
    put(bitsOf(due ? clock.*reach(AverageOf()) : lengths[1]));
    put(bitsOf(clock.*reach(AverageOf())));
    put(bitsOf(timeKnob));
    put(bitsOf((controller.*reach(DensityFilterOf())).value()));
    put(bitsOf((controller.*reach(SliceFilterOf())).value()));
    for (const beads::Limiter *limiter : {&((*processor_).*reach(BeforeReverbOf())), &((*processor_).*reach(OutputLimiterOf()))}) {
        put(bitsOf((*limiter).*reach(PeakOf())));
        put(bitsOf((*limiter).*reach(SmoothPeakOf())));
    }
    // Heads 0 and 1 follow one interval, 2 and 3 the other; which one, the clock swaps with every change
    // of tempo. Saved as after an even number of swaps, which is how a loaded clock starts.
    const int swapped = (clock.*reach(RotationOf()) & 1) * 2;
    for (int h = 0; h < beads::DelayController::NUM_HEADS; ++h) {
        const auto &s = slicers[h ^ swapped];
        put(static_cast<uint32_t>(s.num_steps()));
        put(static_cast<uint32_t>(s.quantized_value()));
    }
    notedCount_.store(before + 2, std::memory_order_release);
}

// Section "BREC", version 1, little-endian 32-bit fields: quality, mono, write position, then the
// values of note() in its order (the delay clock in samples at the quality's rate); then the recording.
void FxCore::save(std::vector<uint8_t> &out) const
{
    out.clear();
    out.reserve(sectionSize());
    Writer w{out};
    w.u32(static_cast<uint32_t>(quality()));
    w.u32(mono() ? 1 : 0);
    w.u32(static_cast<uint32_t>(*processor_->mutable_delay_write_ptr()));
    std::array<uint32_t, kNoted> noted;
    for (int tries = 0; tries < 1000; ++tries) {   // written in well under a microsecond, once per block
        const uint32_t count = notedCount_.load(std::memory_order_acquire);
        for (size_t i = 0; i < kNoted; ++i)
            noted[i] = noted_[i].load(std::memory_order_acquire);
        if (count % 2 == 0 && notedCount_.load(std::memory_order_relaxed) == count)
            break;
    }
    for (const uint32_t v : noted)
        w.u32(v);
    out.insert(out.end(), recording_.begin(), recording_.begin() + kRecordingBytes);
}

bool FxCore::load(std::span<const uint8_t> in, float &timeKnob)
{
    if (in.size() != sectionSize())
        return false;
    Reader r{in};
    const uint32_t quality = r.u32(), mono = r.u32();
    if (quality > 3 || mono > 1)
        return false;   // without these two nobody can tell what the bytes mean
    configure(static_cast<int>(quality), mono != 0);
    beads::DelayController &controller = (*processor_).*reach(DelayOf());
    const int longest = controller.*reach(MaxDelayOf());
    const int writeAt = r.integer(0, longest / processor_->ratio() - 1);
    const bool delay = r.integer(0, 1) != 0;
    // Without a clock, Density sets the loop: up to the whole recording. Longer would be no slices at all,
    // and shorter than the guard's spacing could end in a loop of 0 samples (DelayGuard.h).
    float clock[3], filters[2];
    for (float &v : clock)
        v = r.number(DelayGuard::kSpacing, static_cast<float>(longest));
    const float time = r.number(0.f, 1.f);
    for (float &v : filters)
        v = r.number(-1.f, 2.f);
    Levels levels;
    for (float &v : levels)
        v = r.number(0.f, 40.f);   // limiter.h's own limit
    int slices[beads::DelayController::NUM_HEADS][2];
    for (auto &s : slices) {
        s[0] = r.integer(1, 1 << 20);
        s[1] = r.integer(0, s[0] - 1);
    }
    std::memcpy(recording_.data(), in.data() + kFxHeader, kRecordingBytes);
    *processor_->mutable_delay_write_ptr() = writeAt;
    beads::DelayClock &c = controller.*reach(ClockOf());
    (c.*reach(IntervalsOf()))[0] = clock[0];
    (c.*reach(IntervalsOf()))[1] = clock[1];
    c.*reach(AverageOf()) = clock[2];
    // The next tick is the first of its kind: nothing to measure yet, so the saved length stays.
    c.*reach(SinceTickOf()) = c.*reach(LongestTickOf());
    (controller.*reach(DensityFilterOf())).*reach(FilterValueOf()) = filters[0];
    (controller.*reach(SliceFilterOf())).*reach(FilterValueOf()) = filters[1];
    for (int h = 0; h < beads::DelayController::NUM_HEADS; ++h) {
        auto &slicer = (controller.*reach(SlicersOf()))[h];
        slicer.Init(slices[h][0], 0.05f / 5.0f * static_cast<float>(slices[h][0]), false);   // delay_controller.cc:279
        slicer.*reach(StepOf()) = slices[h][1];
    }
    setDelay(delay);
    setLevels(levels);
    loadedLevels_ = levels;
    loaded_ = true;
    timeKnob = time;
    note(time);
    return true;
}

// ---------------------------------------------------------------- SynthCore

SynthCore::SynthCore() : reverbMemory_(kReverbSize), p_(new Parts())
{
    p_->grains.Init(48000.f);
    initChain(false);
}

void SynthCore::initChain(bool keepLimiters)   // Synth::Init, without the grains
{
    constexpr float rate = 48000.f;
    Parts &p = *p_;
    p.reverb.Init(reverbMemory_.data(), rate);
    p.dry = p.wet = 0.f;
    p.triggers.Init(rate);
    if (!keepLimiters) {
        p.beforeReverb.Init(1.0f / (rate * 4.0f), 0.9f);
        p.output.Init(1.0f / (rate * 6.0f), 0.9f);
    }
    p.voice.Init(rate);
    p.bank.Init(beads::kNumBanks, 0.048f, false);
}

void SynthCore::reset(bool keepGrains)
{
    if (!keepGrains)
        p_->grains.Init(48000.f);
    initChain(keepGrains);   // the limiters still hold the level of what sounds
}

// Synth::Render (dsp/synth.cc:55-142), with three additions: `toneLevel`, the song's tick number, and a
// guard at the last wave of the last bank.
void SynthCore::process(ControlBlock &c, float toneLevel, float *outL, float *outR)
{
    using namespace stmlib;
    constexpr size_t n = kMaxBlock;
    Parts &s = *p_;
    beads::Parameters p = c.parameters;
    p.pitch.base = p.pitch.base + (p.pitch.has_cv ? p.pitch.cv : 0.0f);
    p.pitch.has_cv = false;

    const float asPitch = std::clamp(20.0f * (std::fabs(c.density.base - 0.5f) - 0.225f), 0.0f, 1.0f);
    beads::TriggerGenerator::Output triggers[n];
    setTickNumber(s.triggers, c.tickNumber);
    s.triggers.Render(button(c.latched), c.seedPatched ? c.seed : nullptr, c.density.base,
                      (1.0f - asPitch) * c.density.cv, asPitch * c.density.cv, triggers, n);

    const int bank = s.bank.Process(c.mix.feedback);
    constexpr int toneBits[4] = {4, 16, 7, 16}, grainBits[4] = {4, 6, 7, 16};
    FloatFrame out[n];
    for (FloatFrame &f : out)
        f = 0.0f;
    s.voice.Render(bank, toneBits[c.quality], c.freeze, p, out, n);

    const float dryWet = c.mix.dry_wet;
    const float dry = (1.0f - dryWet) * (1.0f + dryWet) * 0.5f;
    const float wet = dryWet * (2.0f - dryWet) * 1.0f;
    ParameterInterpolator dryLevel(&s.dry, dry * toneLevel, n);
    ParameterInterpolator wetLevel(&s.wet, wet, n);
    for (size_t i = 0; i < n; ++i) {
        FloatFrame w;
        w = 0.0f;
        beads::Parameters grain = p;
        const beads::RandomizedParameter &t = p.time;
        const float reach = t.base + (t.attenuverter < 0.0f ? -t.attenuverter * std::max(t.cv, 0.0f) : t.attenuverter * t.cv);
        if (triggers[i].trigger && bank == beads::kNumBanks - 1 && t.has_cv && reach > 0.9999f) {
            // At exactly 1.0, Time reads past the end of the last wave table (wavetable_grain.h:157), and a
            // jack can push it there. (The knobs can't: BeadsEngine keeps them below, and the dice stay
            // below 1.) So roll it here, stop just short, and pass it on as a fixed value that still counts
            // as this much randomness, which also sets the pan.
            grain.time.base = std::min(p.time.value(), 0.9999f);
            grain.time.attenuverter = -p.time.randomness_amount();
            grain.time.cv = 0.0f;
            grain.time.has_cv = true;
        }
        s.grains.Render(bank, grainBits[c.quality], triggers[i], c.freeze[i], grain, &w);
        out[i] = dryLevel.Next() * out[i] + w * wetLevel.Next();
    }

    s.beforeReverb.Process(out, n);
    const float reverb = c.mix.reverb_amount;
    s.reverb.set_mix(reverb * reverb * 0.8f);
    s.reverb.set_time(0.3f + 0.6f * (reverb * reverb * reverb));
    s.reverb.set_lp(0.6f);
    s.reverb.Process(out, n);
    s.output.Process(out, n);
    clipOut(out, outL, outR, kMaxBlock);
}

namespace {
constexpr int kGrains = 32;
constexpr int kGrainFields = 24;
constexpr int kWaveSize = 256 + 4;   // wavetable_grain.h: kTableSize, plus 4 to interpolate past the end
}

size_t SynthCore::sectionSize() { return (5 + kGrains * (1 + kGrainFields)) * 4; }

// Section "BRHD", version 1: the two limiters' levels (two values each); samples since the last grain started; upstream's list of which grain to
// reuse next (32 numbers); then 24 fields for each of the 32 grains, in the order below.
void SynthCore::save(std::vector<uint8_t> &out) const
{
    out.clear();
    Writer w{out};
    const beads::WavetableGranularPlayer &player = p_->grains;
    const auto &grains = player.*reach(WaveGrainsOf());
    for (const beads::Limiter *limiter : {&p_->beforeReverb, &p_->output}) {
        w.f32((*limiter).*reach(PeakOf()));
        w.f32((*limiter).*reach(SmoothPeakOf()));
    }
    w.u32(static_cast<uint32_t>(std::clamp(player.*reach(SinceGrainOf()), 0, 1 << 24)));
    for (const beads::WavetableGrain *g : player.*reach(WaveOrderOf()))
        w.u32(static_cast<uint32_t>(g - grains));
    for (const beads::WavetableGrain &g : grains) {
        const beads::GrainEnvelope &fade = g.*reach(FadeOf());
        const beads::VoiceStealingEnvelope &steal = g.*reach(StealOf());
        const beads::Differentiator &slope = g.*reach(WaveSlopeOf());
        const int16_t *table = g.*reach(WaveTableOf());
        const int wave = table ? static_cast<int>((table - beads::wav_integrated_waves) / kWaveSize) : 0;
        w.u32(static_cast<uint32_t>(g.remaining_samples()));
        w.u32(static_cast<uint32_t>(fade.*reach(FadeStageOf())));
        w.f32(fade.*reach(FadePhaseOf()));
        for (const float step : fade.*reach(FadeStepsOf()))
            w.f32(step);
        w.f32(fade.*reach(FadeSmoothOf()));
        w.f32(steal.*reach(StealValueOf()));
        w.f32(steal.*reach(StealStepOf()));
        w.u32(static_cast<uint32_t>(wave));   // counted over all 12 banks
        w.f32(g.*reach(WaveBetweenOf()));
        w.f32(g.*reach(WavePhaseOf()));
        w.f32(g.*reach(WaveFrequencyOf()));
        w.f32(g.*reach(WaveLevelOf()));
        w.f32(g.*reach(WaveScaleUpOf()));
        w.f32(g.*reach(WaveScaleDownOf()));
        w.f32(g.*reach(WaveLeftOf()));
        w.f32(g.*reach(WaveRightOf()));
        w.f32(slope.*reach(SlopePreviousOf()));
        w.f32(slope.*reach(SlopeLp1Of()));
        w.f32(slope.*reach(SlopeLp2Of()));
        w.f32(slope.*reach(SlopeCutoffOf()));
        w.f32(slope.*reach(SlopeScaleOf()));
    }
}

bool SynthCore::load(std::span<const uint8_t> in)
{
    if (in.size() != sectionSize())
        return false;
    Reader r{in};
    beads::WavetableGranularPlayer &player = p_->grains;
    auto &grains = player.*reach(WaveGrainsOf());
    auto &order = player.*reach(WaveOrderOf());
    for (beads::Limiter *limiter : {&p_->beforeReverb, &p_->output})
        for (float *level : {&((*limiter).*reach(PeakOf())), &((*limiter).*reach(SmoothPeakOf()))})
            *level = r.number(0.f, 40.f);   // limiter.h's own limit
    player.*reach(SinceGrainOf()) = r.integer(0, 1 << 24);
    // Which grain is reused next. Every grain must be in the list once; if not, any order will do.
    uint32_t seen = 0;
    int indices[kGrains];
    for (int &index : indices)
        seen |= 1u << (index = r.integer(0, kGrains - 1));
    for (int i = 0; i < kGrains; ++i)
        order[i] = &grains[seen == 0xFFFFFFFFu ? indices[i] : i];
    const auto set = [](auto &member, auto value) { member = static_cast<std::remove_reference_t<decltype(member)>>(value); };
    for (beads::WavetableGrain &g : grains) {
        beads::GrainEnvelope &fade = g.*reach(FadeOf());
        beads::VoiceStealingEnvelope &steal = g.*reach(StealOf());
        beads::Differentiator &slope = g.*reach(WaveSlopeOf());
        set(g.*reach(TimeLeftOf()), r.integer(-(1 << 24), 1 << 24));   // below 0 while a short grain fades
        set(fade.*reach(FadeStageOf()), r.integer(0, 3));
        set(fade.*reach(FadePhaseOf()), r.number(0.f, 1e6f));
        for (float &step : fade.*reach(FadeStepsOf()))
            set(step, r.number(0.f, 1.f));
        set(fade.*reach(FadeSmoothOf()), r.number(-2.f, 2.f));
        set(steal.*reach(StealValueOf()), r.number(-1.f, 1.f));
        set(steal.*reach(StealStepOf()), r.number(0.f, 1.f));
        // A grain also reads the wave after its own, so the very last one can't be its own.
        const int wave = r.integer(0, beads::kNumBanks * 16 - 2);
        set(g.*reach(WaveTableOf()), beads::wav_integrated_waves + wave * kWaveSize);
        set(g.*reach(WaveIndexOf()), wave % 16);
        set(g.*reach(WaveBetweenOf()), r.number(0.f, 1.f));
        set(g.*reach(WavePhaseOf()), r.number(0.f, 0x1.fffffep-1f));   // below 1: it picks a place in the wave
        set(g.*reach(WaveFrequencyOf()), r.number(0.f, 0.25f));
        set(g.*reach(WaveLevelOf()), r.number(-1.f, 1.f));
        set(g.*reach(WaveScaleUpOf()), r.number(1.f, 65536.f));
        set(g.*reach(WaveScaleDownOf()), r.number(0.f, 1.f));
        set(g.*reach(WaveLeftOf()), r.number(-1.f, 1.f));
        set(g.*reach(WaveRightOf()), r.number(-1.f, 1.f));
        set(slope.*reach(SlopePreviousOf()), r.number(-1e6f, 1e6f));
        set(slope.*reach(SlopeLp1Of()), r.number(-1e6f, 1e6f));
        set(slope.*reach(SlopeLp2Of()), r.number(-1e6f, 1e6f));
        set(slope.*reach(SlopeCutoffOf()), r.number(0.f, 1.f));
        set(slope.*reach(SlopeScaleOf()), r.number(0.f, 1e6f));
    }
    return true;
}

} // namespace beads_plugin
