// SPDX-License-Identifier: MIT
//
// Beads (instrument) and Beads FX (effect) as VST3 plug-ins. One source, built twice:
//   BEADS_EFFECT=0: Beads, the module's synth mode. MIDI in, stereo out.
//   BEADS_EFFECT=1: Beads FX, its cloud and delay. Stereo (or mono) audio in, stereo out; notes too.
// What is here is their own on the VST3 side: how the engine connects (rate adapters, the moment of
// each event), the fade around a change of quality, latency, and the state with what Freeze holds.
// Buses, the process loop, parameters and MIDI controllers come from lab::vst::NotePlugin (core/vst)
// and the PluginInfo of BeadsParams.h; the sound is in BeadsEngine.
//
// Loading a state builds a whole new engine on the caller's thread, brings it to rest there, and hands
// it to the audio thread, which swaps one pointer at the start of its next block. So the audio thread
// never allocates, copies a recording or waits, and a project opens the same way as an undo.

#include "BeadsEngine.h"
#include "BeadsParams.h"

#include "engine/DryWetMix.h"
#include "engine/MultiRateAdapter.h"
#include "vst/Factory.h"
#include "vst/NotePlugin.h"
#include "vst/StateSection.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#ifndef BEADS_EFFECT
#error "BEADS_EFFECT must be 0 or 1"
#endif

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace beads_plugin {

constexpr bool kEffect = BEADS_EFFECT != 0;
inline const lab::params::PluginInfo &kInfo = kEffect ? kEffectInfo : kInstrumentInfo;

class Plugin : public lab::vst::NotePlugin
{
public:
    Plugin() : NotePlugin(kInfo, kNumRoles), active_(new Slot()), latest_(active_) {}
    ~Plugin() override
    {
        delete next_.load();
        freeRetired();
        delete active_;
    }

    static FUnknown *createInstance(void *) { return static_cast<IAudioProcessor *>(new Plugin); }

    tresult PLUGIN_API setupProcessing(ProcessSetup &setup) override
    {
        hostRate_ = setup.sampleRate;
        if (kEffect) {
            effectAdapter_.prepare(setup.sampleRate);
            const size_t block = static_cast<size_t>(std::max<int32>(setup.maxSamplesPerBlock, 1));
            for (auto *v : {&scratchL_, &scratchR_})
                v->assign(std::min<size_t>(block, kMaxScratch), 0.f);
            fadeStep_ = static_cast<float>(1.0 / (kChangeFadeSeconds * setup.sampleRate));
        } else {
            instrumentAdapter_.prepare(setup.sampleRate);
        }
        return NotePlugin::setupProcessing(setup);
    }

    uint32 PLUGIN_API getLatencySamples() override
    {
        return kEffect ? static_cast<uint32>(effectAdapter_.latencySamples()) : 0;
    }
    uint32 PLUGIN_API getTailSamples() override { return kEffect ? kInfiniteTail : kNoTail; }

    tresult PLUGIN_API setActive(TBool state) override
    {
        takeLoaded();
        return NotePlugin::setActive(state);
    }
    tresult PLUGIN_API setProcessing(TBool state) override
    {
        takeLoaded();
        return NotePlugin::setProcessing(state);
    }
    tresult PLUGIN_API process(ProcessData &data) override
    {
        takeLoaded();   // before the knobs are read: a loaded engine comes after its knob values
        return NotePlugin::process(data);
    }

    // ---- State: the knobs, then what Freeze holds (a section, vst/StateSection.h; its content, BeadsCore.h)

    tresult PLUGIN_API getState(IBStream *state) override
    {
        const std::lock_guard<std::mutex> lock(stateMutex_);
        freeRetired();
        const tresult result = NotePlugin::getState(state);
        if (result != kResultOk)
            return result;
        std::vector<uint8_t> held;
        bool found = latest_->engine.saveHeld(held);
        // The knob may have turned to On in the very block that is being played: give it a moment.
        for (int wait = 0; !found && normalized(kParamFreeze) >= 0.5 && wait < 20; ++wait) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            found = latest_->engine.saveHeld(held);
        }
        if (!found)
            return kResultOk;
        const Engine &engine = latest_->engine;
        return lab::vst::writeSection(state, engine.sectionTag(), engine.sectionVersion(), held) ? kResultOk : kResultFalse;
    }

    tresult PLUGIN_API setState(IBStream *state) override
    {
        const std::lock_guard<std::mutex> lock(stateMutex_);
        freeRetired();
        const tresult result = NotePlugin::setState(state);
        if (result != kResultOk)
            return result;
        auto slot = std::make_unique<Slot>();
        uint32_t version = 0;
        std::vector<uint8_t> held;
        const bool good = lab::vst::readSection(state, slot->engine.sectionTag(), slot->engine.sectionSize(), version, held)
                == lab::vst::SectionResult::Found
            && slot->engine.loadHeld(version, held);
        if (!good) {
            slot = std::make_unique<Slot>();
            if (normalized(kParamFreeze) >= 0.5)   // nothing to hold: On would only keep silence
                setNormalized(kParamFreeze, 0.0);
        }
        if (kEffect && !good)
            slot->engine.setMono(monoBus());
        for (size_t id = 0; id < paramCount(); ++id)
            slot->engine.setRole(spec(static_cast<ParamID>(id)).role, static_cast<float>(plain(static_cast<ParamID>(id))));
        slot->engine.settle();
        latest_ = slot.get();
        delete next_.exchange(slot.release(), std::memory_order_acq_rel);   // one that was never played
        return kResultOk;
    }

private:
    struct Slot
    {
        Engine engine{kEffect};
        Slot *nextRetired = nullptr;
    };

    /// Audio thread, or while there is none: the engine of a state loaded since the last block.
    void takeLoaded()
    {
        Slot *loaded = next_.exchange(nullptr, std::memory_order_acq_rel);
        if (!loaded)
            return;
        Slot *old = active_;
        active_ = loaded;
        old->nextRetired = retired_.load(std::memory_order_relaxed);
        while (!retired_.compare_exchange_weak(old->nextRetired, old, std::memory_order_acq_rel))
            ;   // only repeats if the other thread emptied the list just now
        startAdapters();
    }

    void freeRetired()
    {
        for (Slot *slot = retired_.exchange(nullptr, std::memory_order_acq_rel); slot;)
            delete std::exchange(slot, slot->nextRetired);
    }

    bool monoBus()
    {
        SpeakerArrangement arrangement = SpeakerArr::kStereo;
        getBusArrangement(kInput, 0, arrangement);
        return arrangement == SpeakerArr::kMono;
    }

    void startAdapters()
    {
        if (kEffect) {
            effectAdapter_.select(kAdapterOfQuality[engine().quality()]);
            effectAdapter_.reset();
            fade_ = 1.f;
        } else {
            instrumentAdapter_.reset();
            pulled_ = made_ = 0;
        }
    }

    // ---- The engine, connected to NotePlugin ----
    Engine &engine() { return active_->engine; }

    void setRole(int32_t role, float value) override { engine().setRole(role, value); }
    void resetDsp() override
    {
        if (kEffect) {
            engine().setMono(monoBus());
            engine().reset();   // reads the knobs that wantsChange() looks at
            if (engine().wantsChange())
                engine().change();
        } else {
            engine().reset();
        }
        startAdapters();
    }

    /// Samples at the engine's rate from its next block to this moment of the host's.
    double ahead() const
    {
        if (kEffect)
            return effectAdapter_.ahead();
        return static_cast<double>(pulled_) * 48000.0 / hostRate_ - static_cast<double>(made_);
    }

    void startBlock(float bend, float modWheel, float channelPressure, const lab::mi::Transport &transport) override
    {
        engine().setPitchBend(bend);
        engine().setModWheel(modWheel);
        engine().setChannelPressure(channelPressure);
        engine().setTransport(transport, ahead());
    }
    void noteOn(int16_t pitch, int32_t id, float velocity) override { engine().noteOn(pitch, id, velocity, ahead()); }
    void noteOff(int16_t pitch, int32_t id) override { engine().noteOff(pitch, id, ahead()); }
    void polyPressure(int16_t pitch, int32_t, float pressure) override { engine().polyPressure(pitch, pressure); }

    void render(ProcessData &data, int32 offset, int32 frames) override
    {
        float *outL = data.outputs[0].channelBuffers32[0] + offset;
        float *outR = data.outputs[0].channelBuffers32[1] + offset;
        if (!kEffect) {
            instrumentAdapter_.pull(outL, outR, frames, [this](float *l, float *r) {
                engine().process(nullptr, nullptr, l, r);
                made_ += kMaxBlock;
            });
            pulled_ += frames;
            clipTo(outL, outR, frames);
            return;
        }
        const float *inL = nullptr, *inR = nullptr;
        if (data.numInputs >= 1 && data.inputs[0].numChannels >= 1) {
            const bool mono = data.inputs[0].numChannels < 2;
            inL = data.inputs[0].channelBuffers32[0] + offset;
            inR = mono ? inL : data.inputs[0].channelBuffers32[1] + offset;
            engine().setMono(mono);
        }
        const int32 chunk = static_cast<int32>(scratchL_.size());
        if (chunk == 0) {   // process() before setupProcessing(): not allowed, but stay safe
            std::fill(outL, outL + frames, 0.f);
            std::fill(outR, outR + frames, 0.f);
            return;
        }
        // In pieces that fit the scratch buffers: no allocation here even if the host sends more than it
        // announced. The input is copied first because the output may be the same memory.
        for (int32 done = 0; done < frames;) {
            const int32 n = std::min(chunk, frames - done);
            if (inL) {
                lab::mi::copyFiniteOrZero(inL + done, scratchL_.data(), n);
                lab::mi::copyFiniteOrZero(inR + done, scratchR_.data(), n);
            } else {
                std::fill(scratchL_.begin(), scratchL_.begin() + n, 0.f);
                std::fill(scratchR_.begin(), scratchR_.begin() + n, 0.f);
            }
            renderPiece(scratchL_.data(), scratchR_.data(), outL + done, outR + done, n);
            done += n;
        }
    }

    /// The engine's output is clipped at full scale, as the module's is; the rate converters can add a
    /// little to that.
    static void clipTo(float *outL, float *outR, int32 frames)
    {
        for (int32 i = 0; i < frames; ++i) {
            outL[i] = std::clamp(outL[i], -1.f, 1.f);
            outR[i] = std::clamp(outR[i], -1.f, 1.f);
        }
    }

    /// The effect, with the output faded out and in around a change of quality or input channels.
    void renderPiece(const float *inL, const float *inR, float *outL, float *outR, int32 frames)
    {
        while (frames > 0) {
            const bool changing = engine().wantsChange();
            if (changing && (fade_ <= 0.f || !engine().started()) && engine().change())   // nothing to fade yet
                effectAdapter_.select(kAdapterOfQuality[engine().quality()]);
            const float target = engine().wantsChange() ? 0.f : 1.f;
            const int32 left = static_cast<int32>(std::ceil(std::fabs(target - fade_) / fadeStep_));
            const int32 n = left > 0 ? std::min(frames, left) : frames;
            effectAdapter_.process(inL, inR, outL, outR, n, [this](const float *il, const float *ir, float *ol, float *orr) {
                engine().process(il, ir, ol, orr);
            });
            if (fade_ < 1.f || target < 1.f)
                for (int32 i = 0; i < n; ++i) {
                    fade_ = target > fade_ ? std::min(fade_ + fadeStep_, 1.f) : std::max(fade_ - fadeStep_, target);
                    outL[i] *= fade_;
                    outR[i] *= fade_;
                }
            clipTo(outL, outR, n);
            inL += n;
            inR += n;
            outL += n;
            outR += n;
            frames -= n;
        }
    }

    // Engines. active_ belongs to the audio thread; the others are handed over as described at the top.
    Slot *active_;
    std::atomic<Slot *> next_{nullptr};
    std::atomic<Slot *> retired_{nullptr};
    Slot *latest_;   // under stateMutex_: the one that plays, or will from the next block
    std::mutex stateMutex_;   // between the host's own threads; the audio thread never takes it

    double hostRate_ = 48000.0;
    lab::mi::GeneratorAdapter<kMaxBlock> instrumentAdapter_;
    int64 pulled_ = 0, made_ = 0;   // the instrument: host samples out, engine samples made
    // The effect's three rates; Clean Tape and Digital both run at 48 kHz.
    static constexpr size_t kAdapterOfQuality[4] = {0, 2, 1, 2};
    lab::mi::MultiRateAdapter<lab::mi::ProcessorAdapter<6, 24000>, lab::mi::ProcessorAdapter<8, 32000>,
                              lab::mi::ProcessorAdapter<12, 48000>> effectAdapter_;
    float fade_ = 1.f, fadeStep_ = 1.f;
    static constexpr size_t kMaxScratch = 4096;
    std::vector<float> scratchL_, scratchR_;
};

} // namespace beads_plugin

LAB_VST3_FACTORY(beads_plugin::kInfo, beads_plugin::Plugin)
