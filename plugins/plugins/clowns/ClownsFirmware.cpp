// SPDX-License-Identifier: MIT
// SpectralSteps below follows STFT::Buffer() and FrameTransformation::Process() of clouds/dsp/pvoc, Copyright 2014 Emilie Gillet, MIT.
//
// Compiled twice: CLOWNS_PARASITES=0 with Mutable's headers, 1 with Parasites'. See ClownsFirmware.h.

#include "ClownsFirmware.h"

#include "clouds/dsp/granular_processor.h"
#include "clouds/dsp/pvoc/phase_vocoder.h"
#include "stmlib/utils/random.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#ifndef CLOWNS_PARASITES
#error "CLOWNS_PARASITES must be 0 or 1"
#endif

namespace clowns {

namespace {

using clouds::FloatFrame;
using clouds::FrameTransformation;
using clouds::GranularProcessor;
using clouds::PhaseVocoder;
using clouds::STFT;

// Private members of upstream classes, reached without editing them: an explicit instantiation may
// name a private member, and hands it to a friend function. LAB_MEMBER(tag, type, Class, member_)
// makes get(tag()) the pointer to Class::member_.
template <typename Tag, typename Tag::type Member>
struct Expose
{
    friend constexpr typename Tag::type get(Tag) { return Member; }
};
#define LAB_MEMBER(tag, Class, memberType, member)      \
    struct tag                                          \
    {                                                   \
        using type = memberType Class::*;               \
        friend constexpr type get(tag);                 \
    };                                                  \
    template struct Expose<tag, &Class::member>;
#define LAB_METHOD(tag, Class, member, ...)             \
    struct tag                                          \
    {                                                   \
        using type = void (Class::*)(__VA_ARGS__);      \
        friend constexpr type get(tag);                 \
    };                                                  \
    template struct Expose<tag, &Class::member>;

using Frames = FloatFrame[clouds::kMaxBlockSize];
using Stfts = STFT[2];
LAB_MEMBER(ProcessorOut, GranularProcessor, Frames, out_)
using Buffers8 = clouds::AudioBuffer<clouds::RESOLUTION_8_BIT_MU_LAW>[2];
using Buffers16 = clouds::AudioBuffer<clouds::RESOLUTION_16_BIT>[2];
LAB_MEMBER(ProcessorBuffer8, GranularProcessor, Buffers8, buffer_8_)
LAB_MEMBER(ProcessorBuffer16, GranularProcessor, Buffers16, buffer_16_)
LAB_MEMBER(ProcessorVocoder, GranularProcessor, PhaseVocoder, phase_vocoder_)
LAB_MEMBER(VocoderStft, PhaseVocoder, Stfts, stft_)
LAB_MEMBER(StftFft, STFT, clouds::FFT *, fft_)
LAB_MEMBER(StftSize, STFT, size_t, fft_size_)
LAB_MEMBER(StftHop, STFT, size_t, hop_size_)
LAB_MEMBER(StftBufferSize, STFT, size_t, buffer_size_)
LAB_MEMBER(StftFftIn, STFT, float *, fft_in_)
LAB_MEMBER(StftFftOut, STFT, float *, fft_out_)
LAB_MEMBER(StftIfftOut, STFT, float *, ifft_out_)
LAB_MEMBER(StftIfftIn, STFT, float *, ifft_in_)
LAB_MEMBER(StftWindow, STFT, const float *, window_)
LAB_MEMBER(StftWindowStride, STFT, size_t, window_stride_)
LAB_MEMBER(StftAnalysis, STFT, short *, analysis_)
LAB_MEMBER(StftSynthesis, STFT, short *, synthesis_)
LAB_MEMBER(StftProcessPtr, STFT, size_t, process_ptr_)
LAB_MEMBER(StftReady, STFT, size_t, ready_)
LAB_MEMBER(StftDone, STFT, size_t, done_)
LAB_MEMBER(StftModifier, STFT, clouds::Modifier *, modifier_)
LAB_MEMBER(FrameSize, FrameTransformation, int32_t, fft_size_)
LAB_MEMBER(FrameGlitch, FrameTransformation, int8_t, glitch_algorithm_)
LAB_METHOD(FrameToPolar, FrameTransformation, RectangularToPolar, float *)
LAB_METHOD(FrameToRectangular, FrameTransformation, PolarToRectangular, float *)
LAB_METHOD(FrameAddGlitch, FrameTransformation, AddGlitch, float *)
LAB_METHOD(FrameShift, FrameTransformation, ShiftMagnitudes, float *, float *, float)
LAB_METHOD(FrameWarp, FrameTransformation, WarpMagnitudes, float *, float *, float)
LAB_METHOD(FrameQuantize, FrameTransformation, QuantizeMagnitudes, float *, float)
LAB_METHOD(FrameStore, FrameTransformation, StoreMagnitudes, float *, float, float)
LAB_METHOD(FrameSetPhases, FrameTransformation, SetPhases, float *, float, float)
LAB_METHOD(FrameReplay, FrameTransformation, ReplayMagnitudes, float *, float)

/// Spectral works on 4096 samples at a time, every 1024 (32 blocks), in one go: a burst of ten times
/// the usual work. The module does it between interrupts, a little at a time. SpectralSteps cuts it
/// into kSteps steps per channel, one every kSpacing blocks (so that a host buffer of 128 samples
/// has one at most). The result isn't read before the next 1024 samples are in, so the output is
/// the same bit for bit. The knobs are the ones of the block that completed the 1024 samples, as
/// when it is done at once.
class SpectralSteps
{
public:
    static constexpr int kSteps = 5, kSpacing = 3;
    static_assert(2 * kSteps * kSpacing <= 1024 / Firmware::kBlock);

    void reset() { step_ = wait_ = 0; }
    bool busy() const { return step_ != 0; }

    /// Instead of PhaseVocoder::Buffer(), after a block. `all`: finish now.
    void run(PhaseVocoder &vocoder, const clouds::Parameters &parameters, int channels, bool all)
    {
        Stfts &stft = vocoder.*get(VocoderStft());
        if (step_ == 0) {
            if (stft[0].*get(StftReady()) == stft[0].*get(StftDone()))
                return;
            parameters_ = parameters;
            step_ = 1;
        }
        do {
            if (!all && wait_ > 0) {
                --wait_;
                return;
            }
            STFT &s = stft[(step_ - 1) / kSteps];
            switch ((step_ - 1) % kSteps) {
            case 0: window(s); break;
            case 1: analyse(s); break;
            case 2: replay(s); break;
            case 3: (s.*get(StftFft()))->Inverse(s.*get(StftIfftIn()), s.*get(StftIfftOut())); break;
            default: overlap(s); break;
            }
            step_ = step_ == channels * kSteps ? 0 : step_ + 1;
            wait_ = step_ == 0 ? 0 : kSpacing - 1;
        } while (all && step_ != 0);
    }

private:
    // FrameTransformation::Process(), in two parts. `polar` is the FFT's output, `out` the inverse
    // FFT's input.
    void analyse(STFT &s)
    {
        FrameTransformation &f = *(s.*get(StftModifier()));
        float *polar = s.*get(StftFftOut());
        polar[0] = 0.0f;
        polar[f.*get(FrameSize()) >> 1] = 0.0f;
        if (!parameters_.freeze) {
            (f.*get(FrameToPolar()))(polar);
            (f.*get(FrameStore()))(polar, parameters_.position, parameters_.spectral.refresh_rate);
        }
    }
    void replay(STFT &s)
    {
        FrameTransformation &f = *(s.*get(StftModifier()));
        float *temp = s.*get(StftFftOut()), *out = s.*get(StftIfftIn());
        const float ratio = stmlib::SemitonesToRatio(parameters_.pitch);
        (f.*get(FrameReplay()))(out, parameters_.position);
        (f.*get(FrameWarp()))(out, temp, parameters_.spectral.warp);
        (f.*get(FrameShift()))(temp, out, ratio);
        if (parameters_.gate)
            (f.*get(FrameAddGlitch()))(out);
        (f.*get(FrameQuantize()))(out, parameters_.spectral.quantization);
        (f.*get(FrameSetPhases()))(out, parameters_.spectral.phase_randomization, ratio);
        (f.*get(FrameToRectangular()))(out);
        if (!parameters_.gate)
            f.*get(FrameGlitch()) = stmlib::Random::GetSample() & 3;
        out[0] = 0.0f;
        out[f.*get(FrameSize()) >> 1] = 0.0f;
    }
    static void window(STFT &s)   // STFT::Buffer(), first part
    {
        const size_t size = s.*get(StftSize()), bufferSize = s.*get(StftBufferSize());
        const size_t stride = s.*get(StftWindowStride());
        const float *w = s.*get(StftWindow());
        const short *analysis = s.*get(StftAnalysis());
        float *in = s.*get(StftFftIn());
        size_t source = s.*get(StftProcessPtr());
        for (size_t i = 0; i < size; ++i) {
            in[i] = w[0] * analysis[source];
            if (++source >= bufferSize)
                source -= bufferSize;
            w += stride;
        }
        (s.*get(StftFft()))->Direct(in, s.*get(StftFftOut()));   // Clouds always uses the largest size
    }

    static void overlap(STFT &s)   // STFT::Buffer(), last part
    {
        const size_t size = s.*get(StftSize()), hop = s.*get(StftHop()), bufferSize = s.*get(StftBufferSize());
        const size_t stride = s.*get(StftWindowStride());
        const float *out = s.*get(StftIfftOut());
        const float *w = s.*get(StftWindow());
        short *synthesis = s.*get(StftSynthesis());
        size_t destination = s.*get(StftProcessPtr());
        const float scale = 1.0f / float(size * size / hop >> 1);
        for (size_t i = 0; i < size; ++i) {
            const float y = out[i] * w[0] * scale;
            int32_t x = static_cast<int32_t>(y);
            if (i < size - hop)
                x += synthesis[destination];
            synthesis[destination] = stmlib::Clip16(x);
            if (++destination >= bufferSize)
                destination -= bufferSize;
            w += stride;
        }
        ++(s.*get(StftDone()));
        size_t &process = s.*get(StftProcessPtr());
        process += hop;
        if (process >= bufferSize)
            process -= bufferSize;
    }

    int step_ = 0;   // 0: nothing to do; 1..kSteps left (or mono), then right
    int wait_ = 0;   // blocks until the next step
    clouds::Parameters parameters_{};
};

class FirmwareImpl final : public Firmware
{
public:
    FirmwareImpl() : state_(new State()) { start(0, 0); }

    void start(int mode, int quality) override
    {
        // The firmware's processor is a global: it starts as zero bytes, and Init() relies on that.
        // State has no constructor of its own, so State() zeroes it first.
        State *s = state_.get();
        s->~State();
        s = new (s) State();
        size_ = buffers(quality);
        s->processor.Init(s->large, size_.large, s->small, size_.small);
        steps_.reset();
        random_ = kFirstRandom;
        mode_ = -1;
        quality_ = quality;
        select(mode, quality);
    }

    void select(int mode, int quality) override
    {
        GranularProcessor &p = state_->processor;
        if (mode == mode_ && quality == quality_)
            return;
        if (buffers(quality).large != size_.large) {   // another memory: from the start
            start(mode, quality);
            return;
        }
        steps_.reset();
        p.set_playback_mode(static_cast<clouds::PlaybackMode>(mode));
        p.set_quality(moduleQuality(quality));
        mode_ = mode;
        quality_ = quality;
        withRandom([&] { p.Prepare(); });
    }
    int mode() const override { return mode_; }
    int quality() const override { return quality_; }

    int recordingBlocks() const override { return static_cast<int>(samples() / (kBlock >> (lofi() ? 1 : 0))); }

    int loudness(float *bins, int count, int blocks) const override
    {
        if (mode_ == clouds::PLAYBACK_MODE_SPECTRAL)
            return 0;
        const GranularProcessor &p = state_->processor;
        return lofi() ? loudnessOf(p.*get(ProcessorBuffer8()), bins, count, blocks) : loudnessOf(p.*get(ProcessorBuffer16()), bins, count, blocks);
    }

    float positionOf(float blocks, const FirmwareInputs &k) const override
    {
        const float back = blocks * static_cast<float>(kBlock >> (lofi() ? 1 : 0)), size = static_cast<float>(samples());
        const float ratio = stmlib::SemitonesToRatio(k.pitch);
        float start = 0.f, range = 1.f;   // Position p plays what is start + p x range samples back
        if (mode_ == clouds::PLAYBACK_MODE_GRANULAR) {   // granular_sample_player.h ScheduleGrain()
            float grain = stmlib::Interpolate(clouds::lut_grain_size, k.size, 256.0f);
            if (ratio > 1.f)
                grain = std::min(grain, size * 0.25f / ratio);
            start = grain * ratio;
            range = size - grain * ratio - grain;
        } else if (mode_ == clouds::PLAYBACK_MODE_STRETCH) {   // wsola_sample_player.h ScheduleAlignedWindow()
            const float window = stmlib::SemitonesToRatio((k.size - 1.f) * 60.f) * static_cast<float>(clouds::kMaxWSOLASize);
            start = window;
            range = size - 2.f * window / ratio - 2.f * window;
        } else {   // looping_sample_player.h Play(), frozen: the loop ends there, so it starts with this spot
            const float longest = size - clouds::kCrossfadeDuration;
            start = clouds::kCrossfadeDuration + (0.01f + 0.99f * k.size * k.size * k.size) * longest;
            range = longest * 15.f / 16.f;
        }
        return range > 1.f ? std::clamp((back - start) / range, 0.f, 0.9999f) : 0.f;
    }

    bool process(const FirmwareInputs &k, const int16_t *in, int16_t *out) override
    {
        GranularProcessor &p = state_->processor;
        clouds::Parameters *d = p.mutable_parameters();
        d->position = k.position;
        d->size = k.size;
        d->pitch = k.pitch;
        d->density = k.density;
        d->texture = k.texture;
        d->dry_wet = k.dryWet;
        d->stereo_spread = k.spread;
        d->feedback = k.feedback;
        d->reverb = k.reverb;
        d->freeze = k.freeze;
        d->trigger = k.trigger;
        d->gate = k.gate;
#if CLOWNS_PARASITES
        d->granular.reverse = k.reverse;
#endif
        clouds::ShortFrame input[kBlock], output[kBlock];
        std::memcpy(input, in, sizeof(input));
        withRandom([&] {
            p.Process(input, output, kBlock);
            if (mode_ == clouds::PLAYBACK_MODE_SPECTRAL)
                steps_.run(p.*get(ProcessorVocoder()), *d, mono() ? 1 : 2, !spread_);
            else
                p.Prepare();
        });
        std::memcpy(out, output, sizeof(output));
        const Frames &wet = p.*get(ProcessorOut());
        bool finite = true;
        for (int i = 0; i < kBlock; ++i)
            finite = finite && std::isfinite(wet[i].l) && std::isfinite(wet[i].r);
        return finite;
    }

    bool settled() const override { return !steps_.busy(); }

    size_t recordingSize() const override
    {
        return mono() ? 2 * 8 + sizeof(clouds::PersistentState) + size_.large
                      : 3 * 8 + sizeof(clouds::PersistentState) + 2 * size_.small;
    }

    size_t saveRecording(uint32_t *data) override
    {
        GranularProcessor &p = state_->processor;
        if (steps_.busy())
            withRandom([&] { steps_.run(p.*get(ProcessorVocoder()), p.parameters(), mono() ? 1 : 2, true); });
        clouds::PersistentBlock blocks[4];
        size_t count = 0;
        p.PreparePersistentData();
        p.GetPersistentData(blocks, &count);
        uint32_t *d = data;
        for (size_t i = 0; i < count; ++i) {   // settings.cc SaveSampleMemory: tag, size, bytes
            *d++ = blocks[i].tag;
            *d++ = blocks[i].size;
            std::memcpy(d, blocks[i].data, blocks[i].size);
            d += blocks[i].size / sizeof(uint32_t);
        }
        return static_cast<size_t>(d - data) * sizeof(uint32_t);
    }

    bool loadRecording(const uint32_t *data, size_t bytes) override
    {
        if (bytes != recordingSize())
            return false;
        clouds::PersistentState saved;
        std::memcpy(&saved, data + 2, sizeof(saved));
        const bool spectral = mode_ == clouds::PLAYBACK_MODE_SPECTRAL;
        const int32_t heads = static_cast<int32_t>(samples());
        if (saved.quality != moduleQuality(quality_) || (saved.spectral != 0) != spectral)
            return false;
        for (int i = 0; i < (mono() ? 1 : 2) && !spectral; ++i)
            if (saved.write_head[i] < 0 || saved.write_head[i] >= heads)
                return false;
        // The tags and sizes (LoadPersistentData checks them too, but half way through).
        const uint32_t *d = data;
        clouds::PersistentBlock blocks[4];
        size_t count = 0;
        state_->processor.GetPersistentData(blocks, &count);
        for (size_t i = 0; i < count; ++i) {
            if (d[0] != blocks[i].tag || d[1] != blocks[i].size)
                return false;
            d += 2 + blocks[i].size / sizeof(uint32_t);
        }
        steps_.reset();
        bool ok = false;
        withRandom([&] { ok = state_->processor.LoadPersistentData(data); });
        return ok;
    }

    void setSpreadSpectral(bool spread) override { spread_ = spread; }

private:
    struct State
    {
        GranularProcessor processor;
        static_assert(kChannelMemory % 8 == 0);
        alignas(8) uint8_t large[kMostMemory.large];
        alignas(8) uint8_t small[kMostMemory.small];
    };
    static_assert(buffers(5).large <= kMostMemory.large && buffers(5).small <= kMostMemory.small);
    static_assert(buffers(6).large <= kMostMemory.large && buffers(6).small <= kMostMemory.small);
    bool mono() const { return moduleQuality(quality_) & 1; }
    bool lofi() const { return moduleQuality(quality_) & 2; }
    /// Samples per channel (audio_buffer.h Init()).
    size_t samples() const
    {
        const size_t bytes = mono() ? size_.large : size_.small;
        return (lofi() ? bytes : bytes / 2) - kInterpolationTail;
    }
    template <typename Buffer>
    int loudnessOf(const Buffer (&buffer)[2], float *bins, int count, int blocks) const
    {
        constexpr int kEvery = 4;   // samples: enough for a level, and quick
        const int size = static_cast<int>(samples()), length = blocks * (kBlock >> (lofi() ? 1 : 0));
        count = std::min(count, size / length);
        for (int b = 0; b < count; ++b) {
            float sum = 0.f;
            for (int i = 0; i < length; i += kEvery) {
                const int at = (buffer[0].head() - 1 - b * length - i + 2 * size) % size;
                for (int c = 0; c < (mono() ? 1 : 2); ++c) {
                    const float x = buffer[c].ReadZOH(at, 0);
                    sum += x * x;
                }
            }
            bins[b] = sum * static_cast<float>(kEvery) / static_cast<float>(length * (mono() ? 1 : 2));
        }
        return count;
    }
    static constexpr uint32_t kFirstRandom = 0x21;   // stmlib/utils/random.cc

    // stmlib's random generator is one number for the whole process. Each engine keeps its own copy
    // and puts it there while it runs, so a second plug-in doesn't change what the first one plays.
    template <typename Run>
    void withRandom(Run &&run)
    {
        stmlib::Random::Seed(random_);
        run();
        random_ = stmlib::Random::state();
    }

    std::unique_ptr<State> state_;
    SpectralSteps steps_;
    uint32_t random_ = kFirstRandom;
    int mode_ = -1;   // -1: not started
    int quality_ = 0;
    Buffers size_ = buffers(0);
    bool spread_ = true;
};

} // namespace

#if CLOWNS_PARASITES
std::unique_ptr<Firmware> makeParasites() { return std::make_unique<FirmwareImpl>(); }
#else
float pitchFromKnob(float travel)
{
    // Just under 1: the table is read one past its end at exactly 1.
    return stmlib::Interpolate(clouds::lut_quantized_pitch, std::clamp(travel, 0.f, 0.99999f), 1024.0f);
}
std::unique_ptr<Firmware> makeClouds() { return std::make_unique<FirmwareImpl>(); }
#endif

} // namespace clowns
