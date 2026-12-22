// SPDX-License-Identifier: MIT
//
// For an effect whose DSP changes its own sample rate and block size while it plays (Beads: each
// recording quality runs at 24, 32 or 48 kHz). One ProcessorAdapter per rate, all built in
// prepare(), and a delay that brings every one of them to the same latency, so the host is told a
// single number that never changes.
//
// Which adapter runs is set with select(), between process() calls. The change starts from
// silence: what the old adapter still held is dropped.

#pragma once

#include "engine/RateAdapter.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <utility>
#include <vector>

namespace lab::mi {

template <typename... Adapters>
class MultiRateAdapter
{
    static constexpr size_t kCount = sizeof...(Adapters);

public:
    /// Not on the audio thread (allocates).
    void prepare(double hostRate)
    {
        latency_ = 0;
        hostRate_ = hostRate;
        each([&](auto &adapter, size_t i) {
            adapter.prepare(hostRate);
            own_[i] = adapter.latencySamples();
            latency_ = std::max(latency_, own_[i]);
        });
        for (auto *v : {&delayL_, &delayR_})
            v->assign(static_cast<size_t>(latency_) + 1, 0.f);
        reset();
    }

    /// Back to silence, the same adapter still selected.
    void reset()
    {
        each([&](auto &adapter, size_t i) {
            if (i == selected_)
                adapter.reset();
        });
        std::fill(delayL_.begin(), delayL_.end(), 0.f);
        std::fill(delayR_.begin(), delayR_.end(), 0.f);
        position_ = 0;
        hostSamples_ = dspSamples_ = 0;
    }

    /// Nothing happens if `index` (the order of the template arguments) already runs.
    void select(size_t index)
    {
        if (index == selected_ || index >= kCount)
            return;
        selected_ = index;
        reset();
    }

    /// Where the next host sample will be in the DSP's time: samples at the selected DSP's rate from the
    /// start of its next block. For putting a note or a clock tick on the sound it belongs to.
    double ahead() const
    {
        double position = 0;
        const_cast<MultiRateAdapter *>(this)->each([&](const auto &adapter, size_t i) {
            if (i == selected_)
                position = static_cast<double>(hostSamples_) * adapter.kDspRateHz / hostRate_ + adapter.inputLatency();
        });
        return position - static_cast<double>(dspSamples_);
    }

    /// In host samples, the same whichever adapter runs.
    int latencySamples() const { return latency_; }

    int underruns() const
    {
        return std::apply([](const auto &...a) { return (a.underruns() + ...); }, adapters_);
    }

    /// `dsp` as for ProcessorAdapter, with the selected adapter's block size.
    template <typename Process>
    void process(const float *inL, const float *inR, float *outL, float *outR, int frames, Process &&dsp)
    {
        each([&](auto &adapter, size_t i) {
            if (i == selected_)
                adapter.process(inL, inR, outL, outR, frames, [&](const float *il, const float *ir, float *ol, float *orr) {
                    dsp(il, ir, ol, orr);
                    dspSamples_ += adapter.kDspBlock;
                });
        });
        hostSamples_ += frames;
        const size_t length = delayL_.size();
        if (length == 0)
            return;   // before prepare()
        const size_t back = static_cast<size_t>(latency_ - own_[selected_]);
        for (int s = 0; s < frames; ++s) {
            delayL_[position_] = outL[s];
            delayR_[position_] = outR[s];
            const size_t read = position_ >= back ? position_ - back : position_ + length - back;
            outL[s] = delayL_[read];
            outR[s] = delayR_[read];
            position_ = position_ + 1 == length ? 0 : position_ + 1;
        }
    }

private:
    template <typename Visit>
    void each(Visit &&visit)
    {
        size_t i = 0;
        std::apply([&](auto &...a) { (visit(a, i++), ...); }, adapters_);
    }

    std::tuple<Adapters...> adapters_;
    std::array<int, kCount> own_{};
    double hostRate_ = kDspRate;
    int64_t hostSamples_ = 0, dspSamples_ = 0;   // since the last reset
    int latency_ = 0;
    size_t selected_ = 0;
    std::vector<float> delayL_, delayR_;
    size_t position_ = 0;
};

} // namespace lab::mi
