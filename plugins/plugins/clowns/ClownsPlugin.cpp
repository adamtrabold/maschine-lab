// SPDX-License-Identifier: MIT
//
// Clowns (instrument) and Clowns FX (effect) as VST3 plug-ins. One source, built twice:
//   CLOWNS_EFFECT=0: Clowns. MIDI in, stereo out.
//   CLOWNS_EFFECT=1: Clowns FX. Stereo (or mono) audio in, stereo out; MIDI too, if the host sends it.
// What is here is Clowns' own on the VST3 side: the 32 kHz adapters, latency and tail, the display
// texts that follow the Mode, and the frozen recording after the knobs in the saved state
// (ClownsRecording.h). The rest is lab::vst::NotePlugin and ClownsParams.h; the sound is
// ClownsEngine. The dry sound goes through the module, as on the module, so there is no DryWetMix.

#include "ClownsEngine.h"
#include "ClownsParams.h"

#include "engine/DryWetMix.h"
#include "engine/RateAdapter.h"
#include "vst/Factory.h"
#include "vst/NotePlugin.h"

#include "base/source/fstreamer.h"

#include <algorithm>
#include <memory>
#include <vector>

#ifndef CLOWNS_EFFECT
#error "CLOWNS_EFFECT must be 0 or 1"
#endif

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace clowns {

constexpr bool kEffect = CLOWNS_EFFECT != 0;
inline const lab::params::PluginInfo &kInfo = kEffect ? kEffectInfo : kInstrumentInfo;
constexpr uint32_t kRecordingTag = lab::params::fourCharCode('R', 'E', 'C', '1');
static_assert(int(kInMode) == int(kFxMode));

class Plugin : public lab::vst::NotePlugin
{
public:
    Plugin() : NotePlugin(kInfo, kNumRoles), engine_(kEffect) {}

    static FUnknown *createInstance(void *) { return static_cast<IAudioProcessor *>(new Plugin); }

    tresult PLUGIN_API setupProcessing(ProcessSetup &setup) override
    {
        if (kEffect) {
            effectAdapter_.prepare(setup.sampleRate);
            const size_t block = static_cast<size_t>(std::max<int32>(setup.maxSamplesPerBlock, 1));
            for (auto *v : {&scratchL_, &scratchR_})
                v->assign(std::min<size_t>(block, kMaxScratch), 0.f);
        } else {
            instrumentAdapter_.prepare(setup.sampleRate);
        }
        return NotePlugin::setupProcessing(setup);
    }

    uint32 PLUGIN_API getLatencySamples() override
    {
        return kEffect ? static_cast<uint32>(effectAdapter_.latencySamples()) : 0;
    }
    uint32 PLUGIN_API getTailSamples() override { return kInfiniteTail; }   // Freeze, feedback, ringing strings

    // ---- State: the family's, then the frozen recording if there is one ----

    tresult PLUGIN_API getState(IBStream *state) override
    {
        const tresult result = NotePlugin::getState(state);
        if (result != kResultOk)
            return result;
        auto r = std::make_unique<Recording>();
        if (!engine_.saveRecording(*r))
            return kResultOk;
        IBStreamer stream(state, kLittleEndian);
        for (uint32 word : {kRecordingTag, r->mode, r->quality, uint32(Firmware::kLargeBuffer), uint32(Firmware::kSmallBuffer),
                            r->bytes, recordingChecksum(*r)})
            if (!stream.writeInt32u(word))
                return kResultFalse;
        return stream.writeRaw(r->data, static_cast<TSize>(r->bytes)) == static_cast<TSize>(r->bytes) ? kResultOk : kResultFalse;
    }

    tresult PLUGIN_API setState(IBStream *state) override
    {
        const tresult result = NotePlugin::setState(state);
        if (result != kResultOk)
            return result;
        // A recording that is missing, damaged or made with other buffer sizes isn't an error: the
        // knobs load, and the sound opens unfrozen.
        auto r = std::make_unique<Recording>();
        IBStreamer stream(state, kLittleEndian);
        uint32 tag = 0, large = 0, small = 0, bytes = 0, checksum = 0;
        const bool ok = stream.readInt32u(tag) && tag == kRecordingTag && stream.readInt32u(r->mode) && stream.readInt32u(r->quality)
                        && stream.readInt32u(large) && stream.readInt32u(small) && stream.readInt32u(bytes)
                        && stream.readInt32u(checksum) && large == Firmware::kLargeBuffer && small == Firmware::kSmallBuffer
                        && r->mode <= kSpectral && r->quality <= 3 && bytes > 0 && bytes % 4 == 0 && bytes <= sizeof(r->data)
                        && stream.readRaw(r->data, static_cast<TSize>(bytes)) == static_cast<TSize>(bytes);
        r->bytes = bytes;
        engine_.loadRecording(ok && recordingChecksum(*r) == checksum ? r.get() : nullptr);
        return kResultOk;
    }

protected:
    bool formatDynamic(ParamID id, ParamValue value, char *text, size_t size) override
    {
        const lab::params::ParamSpec &row = kInfo.params[id];
        return formatForMode(row.role, static_cast<int>(std::lround(plain(kInMode))),
                             static_cast<float>(lab::params::toPlain(row, value)), text, size);
    }

private:
    // ---- The engine, connected to NotePlugin ----
    void setRole(int32_t role, float value) override { engine_.setRole(static_cast<Role>(role), value); }
    void resetDsp() override
    {
        engine_.reset();
        if (kEffect)
            effectAdapter_.reset();
        else
            instrumentAdapter_.reset();
    }
    void startBlock(float bend, float modWheel, float channelPressure, const lab::mi::Transport &transport) override
    {
        engine_.setPitchBend(bend);
        engine_.setModWheel(modWheel);
        engine_.setChannelPressure(channelPressure);
        engine_.setTransport(transport);
    }
    // One V/OCT: a note is its pitch.
    void noteOn(int16_t pitch, int32_t, float velocity) override { engine_.noteOn(pitch, velocity); }
    void noteOff(int16_t pitch, int32_t) override { engine_.noteOff(pitch); }
    void polyPressure(int16_t pitch, int32_t, float pressure) override { engine_.polyPressure(pitch, pressure); }

    void render(ProcessData &data, int32 offset, int32 frames) override
    {
        float *outL = data.outputs[0].channelBuffers32[0] + offset;
        float *outR = data.outputs[0].channelBuffers32[1] + offset;
        if (!kEffect) {
            instrumentAdapter_.pull(outL, outR, frames, [this](float *l, float *r) { engine_.process(nullptr, nullptr, l, r); });
            return;
        }
        const float *inL = nullptr, *inR = nullptr;
        if (data.numInputs >= 1 && data.inputs[0].numChannels >= 1) {
            inL = data.inputs[0].channelBuffers32[0];
            inR = data.inputs[0].numChannels >= 2 ? data.inputs[0].channelBuffers32[1] : inL;
        }
        // In pieces that fit the scratch buffers, copied first (the output may be the same memory),
        // with a non-finite sample as 0 before it reaches the converter.
        const int32 chunk = static_cast<int32>(scratchL_.size());
        if (chunk == 0) {   // process() before setupProcessing(): not allowed, but stay safe
            std::fill(outL, outL + frames, 0.f);
            std::fill(outR, outR + frames, 0.f);
            return;
        }
        for (int32 done = 0; done < frames;) {
            const int32 n = std::min(chunk, frames - done);
            if (inL) {
                lab::mi::copyFiniteOrZero(inL + offset + done, scratchL_.data(), n);
                lab::mi::copyFiniteOrZero(inR + offset + done, scratchR_.data(), n);
            } else {
                std::fill(scratchL_.begin(), scratchL_.begin() + n, 0.f);
                std::fill(scratchR_.begin(), scratchR_.begin() + n, 0.f);
            }
            effectAdapter_.process(scratchL_.data(), scratchR_.data(), outL + done, outR + done, n,
                                   [this](const float *l, const float *r, float *ol, float *orr) { engine_.process(l, r, ol, orr); });
            done += n;
        }
    }

    Engine engine_;
    lab::mi::GeneratorAdapter<Engine::kBlock, Engine::kRate> instrumentAdapter_;
    lab::mi::ProcessorAdapter<Engine::kBlock, Engine::kRate> effectAdapter_;
    static constexpr size_t kMaxScratch = 4096;   // FX: largest piece processed at once
    std::vector<float> scratchL_, scratchR_;
};

} // namespace clowns

LAB_VST3_FACTORY(clowns::kInfo, clowns::Plugin)
