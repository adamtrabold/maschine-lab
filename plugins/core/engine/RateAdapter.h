// SPDX-License-Identifier: MIT
//
// Runs a DSP that only works at 48 kHz in fixed blocks (Plaits: 12 samples, Rings: 24) inside a
// host that calls with any sample rate and any block size.
//
// Sample rate. The Mutable DSP has its sample rate compiled in: filter coefficients, envelope
// times, delay lengths and pitch tables all assume 48 kHz. Running it at 44.1 kHz would make every
// pitch 1.47 semitones flat and every time 8.8 % longer. So the DSP always runs at 48 kHz and a
// sample-rate converter (SpeexDSP's resampler, quality kResamplerQuality) converts between 48 kHz
// and the host rate. At a host rate of exactly 48 kHz the converter is bypassed and the output is
// the DSP's own samples. Maschine+ runs its audio at 44.1 kHz (NI's Maschine+ Lab page).
//
// A DSP with another fixed rate gives it as the second template argument (Clouds: 32000); "48 kHz"
// below then reads as that rate.
//
// Block size. The DSP renders kBlock samples at a time. The adapters keep FIFOs between the DSP
// blocks and the host's blocks.
//
//  - Generator (instruments): renders on demand. No added latency beyond the converter's, and that
//    one is cancelled at reset with skip_zeros(). A note starts at the next DSP block after the
//    host's event offset: up to kBlock / 48 kHz later (0.25 ms Plates, 0.5 ms Frings), and the
//    hardware quantizes its trigger inputs to the same blocks.
//  - Processor (effects): input has to collect into whole DSP blocks first, so the output is
//    delayed by a fixed number of samples, latencySamples(), which the plug-in reports to the host.
//
// All memory is allocated in prepare(), never in the audio thread.

#pragma once

#include "speex_resampler.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace lab::mi {

constexpr double kDspRate = 48000.0;

// 0..10. 5 = SpeexDSP's "desktop" setting: 80-tap Kaiser-windowed sinc, ~100 dB stop band,
// pass band to ~20.7 kHz at 44.1 kHz.
constexpr int kResamplerQuality = 5;
// The adapters work through a host block in pieces of at most this many host samples.
constexpr int kMaxChunk = 256;

/// Two channels of one SpeexDSP resampler.
class StereoResampler
{
public:
    StereoResampler() = default;
    ~StereoResampler() { destroy(); }
    StereoResampler(const StereoResampler &) = delete;
    StereoResampler &operator=(const StereoResampler &) = delete;

    bool init(double inRate, double outRate)
    {
        destroy();
        int error = 0;
        state_ = speex_resampler_init(2, static_cast<spx_uint32_t>(std::lround(inRate)),
                                      static_cast<spx_uint32_t>(std::lround(outRate)), kResamplerQuality, &error);
        return state_ != nullptr && error == 0;
    }
    void reset()
    {
        if (state_)
            speex_resampler_reset_mem(state_);
    }
    void skipZeros()
    {
        if (state_)
            speex_resampler_skip_zeros(state_);
    }
    /// Latency in output samples.
    int outputLatency() const { return state_ ? speex_resampler_get_output_latency(state_) : 0; }

    /// Converts up to inLen input samples into up to outLen output samples per channel. On
    /// return inLen and outLen hold what was consumed and produced. Both channels advance alike.
    void process(const float *inL, const float *inR, int &inLen, float *outL, float *outR, int &outLen)
    {
        spx_uint32_t in = static_cast<spx_uint32_t>(inLen), out = static_cast<spx_uint32_t>(outLen);
        speex_resampler_process_float(state_, 0, inL, &in, outL, &out);
        spx_uint32_t in2 = static_cast<spx_uint32_t>(inLen), out2 = static_cast<spx_uint32_t>(outLen);
        speex_resampler_process_float(state_, 1, inR, &in2, outR, &out2);
        inLen = static_cast<int>(in);
        outLen = static_cast<int>(out);
    }

private:
    void destroy()
    {
        if (state_)
            speex_resampler_destroy(state_);
        state_ = nullptr;
    }
    SpeexResamplerState *state_ = nullptr;
};

/// For instruments. `Render` is callable as render(float *left, float *right) and writes exactly
/// kBlock samples at 48 kHz.
template <int kBlock, int kRate = 48000>
class GeneratorAdapter
{
public:
    static constexpr double kDspRate = kRate;

    void prepare(double hostRate)
    {
        bypass_ = std::fabs(hostRate - kDspRate) < 0.5;
        if (!bypass_)
            resampler_.init(kDspRate, hostRate);
        // Leftover input of the converter plus one new block.
        bufferL_.assign(kBlock * 4, 0.f);
        bufferR_.assign(kBlock * 4, 0.f);
        reset();
    }

    void reset()
    {
        start_ = count_ = 0;
        if (!bypass_) {
            resampler_.reset();
            resampler_.skipZeros();
        }
    }

    bool bypassed() const { return bypass_; }

    template <typename Render>
    void pull(float *left, float *right, int frames, Render &&render)
    {
        while (frames > 0) {
            if (count_ == 0) {
                start_ = 0;
                render(bufferL_.data(), bufferR_.data());
                count_ = kBlock;
            }
            if (bypass_) {
                const int n = std::min(frames, count_);
                std::memcpy(left, bufferL_.data() + start_, sizeof(float) * n);
                std::memcpy(right, bufferR_.data() + start_, sizeof(float) * n);
                start_ += n;
                count_ -= n;
                left += n;
                right += n;
                frames -= n;
                continue;
            }
            int in = count_, out = frames;
            resampler_.process(bufferL_.data() + start_, bufferR_.data() + start_, in, left, right, out);
            start_ += in;
            count_ -= in;
            left += out;
            right += out;
            frames -= out;
            if (in == 0 && out == 0) {
                // The converter wants more input than is buffered: append another block.
                // (Not expected: SpeexDSP takes any input it is given. Guard the buffer anyway.)
                if (count_ + kBlock > static_cast<int>(bufferL_.size())) {
                    std::fill(left, left + frames, 0.f);
                    std::fill(right, right + frames, 0.f);
                    return;
                }
                std::memmove(bufferL_.data(), bufferL_.data() + start_, sizeof(float) * count_);
                std::memmove(bufferR_.data(), bufferR_.data() + start_, sizeof(float) * count_);
                start_ = 0;
                render(bufferL_.data() + count_, bufferR_.data() + count_);
                count_ += kBlock;
            }
        }
    }

private:
    bool bypass_ = true;
    StereoResampler resampler_;
    std::vector<float> bufferL_, bufferR_;
    int start_ = 0, count_ = 0;
};

/// For effects. `Process` is callable as process(const float *inL, const float *inR, float *outL,
/// float *outR) on exactly kBlock samples at the DSP's rate: 48 kHz, unless the second argument says
/// otherwise (Beads' lower qualities; MultiRateAdapter.h). Names like in48 are from the usual case.
template <int kBlock, int kRateHz = 48000>
class ProcessorAdapter
{
    static constexpr double kRate = kRateHz;

public:
    static constexpr int kDspBlock = kBlock;
    static constexpr int kDspRateHz = kRateHz;
    /// How far the input converter puts a sound back, in samples at the DSP's rate.
    int inputLatency() const { return bypass_ ? 0 : up_.outputLatency(); }

    void prepare(double hostRate)
    {
        hostRate_ = hostRate;
        bypass_ = std::fabs(hostRate - kRate) < 0.5;
        if (!bypass_) {
            up_.init(hostRate, kRate);
            down_.init(kRate, hostRate);
        }
        const size_t chunk48 = static_cast<size_t>(std::ceil(kMaxChunk * kRate / std::min(hostRate, kRate))) + 16;
        const size_t capacity = chunk48 + 4 * kBlock + kPrefillMargin;
        for (auto *v : {&inL_, &inR_, &outL_, &outR_})
            v->assign(capacity, 0.f);
        reset();
    }

    void reset()
    {
        inCount_ = 0;
        // Silence ahead of the first processed block, so that the output never runs dry.
        outStart_ = 0;
        outCount_ = std::min(prefill(), static_cast<int>(outL_.size()));   // 0 before prepare()
        std::fill(outL_.begin(), outL_.begin() + outCount_, 0.f);
        std::fill(outR_.begin(), outR_.begin() + outCount_, 0.f);
        if (!bypass_) {
            up_.reset();
            down_.reset();
        }
    }

    /// The delay from input to output in host samples, as the plug-in reports it to the host.
    /// Exact at 48 kHz (kBlock). With the converter: its two filter delays plus the prefill,
    /// rounded; checked by tests/mi_tests.cpp (the latency test).
    int latencySamples() const
    {
        if (bypass_)
            return kBlock;
        const double in48 = up_.outputLatency() + prefill();
        return static_cast<int>(std::lround(in48 * hostRate_ / kRate)) + down_.outputLatency();
    }

    template <typename Process>
    void process(const float *inL, const float *inR, float *outL, float *outR, int frames, Process &&dsp)
    {
        while (frames > 0) {
            const int n = std::min(frames, kMaxChunk);
            run(inL, inR, outL, outR, n, dsp);
            inL += n;
            inR += n;
            outL += n;
            outR += n;
            frames -= n;
        }
    }

private:
    static constexpr int kPrefillMargin = 8;
    int prefill() const { return bypass_ ? kBlock : kBlock + kPrefillMargin; }

    template <typename Process>
    void run(const float *inL, const float *inR, float *outL, float *outR, int n, Process &dsp)
    {
        // 1. Host input -> 48 kHz input FIFO.
        if (bypass_) {
            std::memcpy(inL_.data() + inCount_, inL, sizeof(float) * n);
            std::memcpy(inR_.data() + inCount_, inR, sizeof(float) * n);
            inCount_ += n;
        } else {
            int consumed = n, produced = static_cast<int>(inL_.size()) - inCount_;
            up_.process(inL, inR, consumed, inL_.data() + inCount_, inR_.data() + inCount_, produced);
            inCount_ += produced;
        }
        // 2. Whole blocks through the DSP into the 48 kHz output FIFO.
        compactOutput();
        int done = 0;
        while (inCount_ - done >= kBlock && outCount_ + kBlock <= static_cast<int>(outL_.size())) {
            dsp(inL_.data() + done, inR_.data() + done, outL_.data() + outCount_, outR_.data() + outCount_);
            outCount_ += kBlock;
            done += kBlock;
        }
        inCount_ -= done;
        std::memmove(inL_.data(), inL_.data() + done, sizeof(float) * inCount_);
        std::memmove(inR_.data(), inR_.data() + done, sizeof(float) * inCount_);
        // 3. 48 kHz output FIFO -> host output.
        int written = 0;
        if (bypass_) {
            written = std::min(n, outCount_);
            std::memcpy(outL, outL_.data() + outStart_, sizeof(float) * written);
            std::memcpy(outR, outR_.data() + outStart_, sizeof(float) * written);
            outStart_ += written;
            outCount_ -= written;
        } else {
            int consumed = outCount_, produced = n;
            down_.process(outL_.data() + outStart_, outR_.data() + outStart_, consumed, outL, outR, produced);
            outStart_ += consumed;
            outCount_ -= consumed;
            written = produced;
        }
        // Not expected (the prefill covers the jitter of the converters); silence rather than garbage.
        underruns_ += written < n ? 1 : 0;
        for (int i = written; i < n; ++i)
            outL[i] = outR[i] = 0.f;
    }

    void compactOutput()
    {
        if (outStart_ == 0)
            return;
        std::memmove(outL_.data(), outL_.data() + outStart_, sizeof(float) * outCount_);
        std::memmove(outR_.data(), outR_.data() + outStart_, sizeof(float) * outCount_);
        outStart_ = 0;
    }

public:
    /// Times the output ran dry since prepare(). Tests expect 0.
    int underruns() const { return underruns_; }

private:
    double hostRate_ = kRate;
    bool bypass_ = true;
    StereoResampler up_, down_;
    std::vector<float> inL_, inR_, outL_, outR_;
    int inCount_ = 0, outStart_ = 0, outCount_ = 0;
    int underruns_ = 0;
};

} // namespace lab::mi
