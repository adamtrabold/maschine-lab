// SPDX-License-Identifier: MIT
//
// Frings and Frings FX (ports of Mutable Instruments Rings) as VST3 plug-ins. One source, built twice:
//   RESONATOR_EFFECT=0: Frings. MIDI in, stereo out; notes strum.
//   RESONATOR_EFFECT=1: Frings FX. Stereo (or mono) audio in as the external exciter, stereo out,
//                       dry/wet Mix with the dry delayed by the reported latency; an event input
//                       too, so MIDI (if the host sends any to an effect) can strum and set pitch.
// What is here is Frings' own on the VST3 side: how its engine connects (rate adapters, the FX
// input path and Mix), latency and tail, and the display texts that depend on other parameters.
// Buses, the process loop, parameters, state and MIDI controllers come from lab::vst::NotePlugin
// (core/vst) and the PluginInfo of ResonatorParams.h; the sound is in ResonatorEngine (around the
// unmodified rings::Part).
// Modelled on NI's Zacken and Spur (maschine-plus-sdk-examples, plugins/).

#include "ResonatorEngine.h"
#include "ResonatorParams.h"

#include "vst/NotePlugin.h"
#include "engine/RateAdapter.h"
#include "engine/DryWetMix.h"
#include "vst/Factory.h"

#include "rings/resources.h"
#include "stmlib/dsp/dsp.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <span>
#include <vector>

#ifndef RESONATOR_EFFECT
#error "RESONATOR_EFFECT must be 0 or 1"
#endif

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace resonator {

// The same source builds both: RESONATOR_EFFECT picks the PluginInfo (ResonatorParams.h).
#if RESONATOR_EFFECT
inline const lab::params::PluginInfo &kInfo = kEffectInfo;
constexpr ParamID kStructureId = kFxStructure, kModelId = kFxModel, kPolyphonyId = kFxPolyphony, kStepsId = kFxWanderSteps;
#else
inline const lab::params::PluginInfo &kInfo = kInstrumentInfo;
constexpr ParamID kStructureId = kInStructure, kModelId = kInModel, kPolyphonyId = kInPolyphony, kStepsId = kInWanderSteps;
#endif
constexpr bool kEffect = RESONATOR_EFFECT != 0;

// The chord names of the spec (Rings' BRYAN_CHORDS tables, part.cc / string_synth_part.cc).
constexpr const char *kChordNames[11] = {"OCT", "5", "sus4", "m", "m7", "m9", "m11", "69", "M9", "M7", "M"};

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
            mix_.prepare(setup.sampleRate, effectAdapter_.latencySamples(), kMixSmoothingSeconds);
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

protected:
    bool formatDynamic(ParamID id, ParamValue value, char *text, size_t size) override
    {
        if (id == kStepsId) {
            lab::mi::formatWanderSteps(lab::params::toPlain(kInfo.params[kStepsId], value), text, size);
            return true;
        }
        if (id == kStructureId) {
            const int model = static_cast<int>(std::lround(plain(kModelId)));
            const int polyphony = static_cast<int>(std::lround(plain(kPolyphonyId)));
            const float s = static_cast<float>(lab::params::toPlain(kInfo.params[kStructureId], value));
            const int chord = std::clamp(static_cast<int>(s * 10.f + 0.5f), 0, 10);   // cv_scaler.cc, no hysteresis
            // Sym Chord: part.cc's tables for polyphony 1 and 2 are these chords; for 3 and 4 they
            // are two-note intervals with no names in the source, so those show % (archive/plugins/NOTES.md).
            if ((model == 4 && polyphony <= 2) || model >= 6) {
                snprintf(text, size, "%s", kChordNames[chord]);
                return true;
            }
            if (model == 3) {   // fm_voice.cc: modulator = carrier x 2^(lut_fm_frequency_quantizer(structure) / 12)
                const float semitones = stmlib::Interpolate(rings::lut_fm_frequency_quantizer, s, 128.0f);
                snprintf(text, size, "x%.2f", std::pow(2.f, semitones / 12.f));
                return true;
            }
        }
        if (kEffect && id == kFxNote) {
            const int note = static_cast<int>(std::lround(lab::params::toPlain(kEffectParams[kFxNote], value)));
            lab::mi::formatNoteName(note, text, size);   // "C2"
            return true;
        }
        return false;
    }

private:
    // ---- The engine, connected to NotePlugin ----
    void setRole(int32_t role, float value) override { engine_.setRole(static_cast<Role>(role), value); }
    void resetDsp() override
    {
        engine_.reset();
        if (kEffect) {
            effectAdapter_.reset();
            mix_.reset();
        } else {
            instrumentAdapter_.reset();
        }
    }
    void startBlock(float bend, float modWheel, float channelPressure, const lab::mi::Transport &transport) override
    {
        engine_.setPitchBend(bend);
        engine_.setModWheel(modWheel);
        engine_.setChannelPressure(channelPressure);
        engine_.setTransport(transport);
    }
    // Rings has no note IDs: a note is its pitch.
    void noteOn(int16_t pitch, int32_t, float velocity) override { engine_.noteOn(pitch, velocity); }
    void noteOff(int16_t pitch, int32_t) override { engine_.noteOff(pitch); }
    void polyPressure(int16_t pitch, int32_t, float pressure) override { engine_.polyPressure(pitch, pressure); }

    void render(ProcessData &data, int32 offset, int32 frames) override
    {
        float *outL = data.outputs[0].channelBuffers32[0];
        float *outR = data.outputs[0].channelBuffers32[1];
        if (!kEffect) {
            instrumentAdapter_.pull(outL + offset, outR + offset, frames,
                                    [this](float *l, float *r) { engine_.process(nullptr, nullptr, l, r); });
            return;
        }
        const float *inL = nullptr, *inR = nullptr;
        if (data.numInputs >= 1 && data.inputs[0].numChannels >= 1) {
            inL = data.inputs[0].channelBuffers32[0];
            inR = data.inputs[0].numChannels >= 2 ? data.inputs[0].channelBuffers32[1] : inL;
        }
        // In pieces that fit the scratch buffers sized in setupProcessing: no allocation here even
        // if the host sends more than it announced. The dry input is copied first because the
        // output may be the same memory (in-place processing); later pieces of the input are not
        // written yet when they are read.
        const int32 chunk = static_cast<int32>(scratchL_.size());
        if (chunk == 0) {   // process() before setupProcessing(): not allowed, but stay safe
            std::fill(outL + offset, outL + offset + frames, 0.f);
            std::fill(outR + offset, outR + offset + frames, 0.f);
            return;
        }
        for (int32 done = 0; done < frames;) {
            const int32 n = std::min(chunk, frames - done);
            const int32 at = offset + done;
            if (inL) {
                lab::mi::copyFiniteOrZero(inL + at, scratchL_.data(), n);
                lab::mi::copyFiniteOrZero(inR + at, scratchR_.data(), n);
            } else {
                std::fill(scratchL_.begin(), scratchL_.begin() + n, 0.f);
                std::fill(scratchR_.begin(), scratchR_.begin() + n, 0.f);
            }
            effectAdapter_.process(scratchL_.data(), scratchR_.data(), outL + at, outR + at, n,
                                   [this](const float *l, const float *r, float *ol, float *orr) {
                                       engine_.process(l, r, ol, orr);
                                   });
            mix_.process(scratchL_.data(), scratchR_.data(), outL + at, outR + at, n, engine_.role(kRoleMix));
            done += n;
        }
    }

    Engine engine_;
    lab::mi::GeneratorAdapter<Engine::kBlock> instrumentAdapter_;
    lab::mi::ProcessorAdapter<Engine::kBlock> effectAdapter_;
    lab::mi::DryWetMix mix_;
    static constexpr size_t kMaxScratch = 4096;   // FX: largest piece processed at once
    std::vector<float> scratchL_, scratchR_;
};

} // namespace resonator

LAB_VST3_FACTORY(resonator::kInfo, resonator::Plugin)
