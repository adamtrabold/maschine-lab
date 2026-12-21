// SPDX-License-Identifier: MIT
//
// Rings (Rings instrument) and Rings FX (Rings effect) as VST3 plug-ins. One source, built twice:
//   RESONATOR_EFFECT=0: Rings. MIDI in, stereo out; notes strum.
//   RESONATOR_EFFECT=1: Rings FX. Stereo (or mono) audio in as the external exciter, stereo out,
//                       dry/wet Mix with the dry delayed by the reported latency; an event input
//                       too, so MIDI (if the host sends any to an effect) can strum and set pitch.
// The sound is in ResonatorEngine (around the unmodified rings::Part); the parameters and the
// state come from ResonatorParams.h via lab::vst::ParamEffect.
// Modelled on NI's Zacken and Spur (maschine-plus-sdk-examples, plugins/).

#include "ResonatorEngine.h"
#include "ResonatorParams.h"

#include "vst/NoteEffect.h"
#include "engine/RateAdapter.h"
#include "dsp/Denormals.h"
#include "vst/State.h"

#include "rings/resources.h"
#include "stmlib/dsp/dsp.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/main/pluginfactory.h"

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

// Class IDs: random, NOT frozen yet (owner decision pending).
#if RESONATOR_EFFECT
const FUID kClassId(0xA4C81F37, 0x2E6B4D95, 0x8F13B7C0, 0x6D29E5A2);
constexpr const char *kName = kEffectName;
constexpr const char *kCategory = "Fx|Modulation";
constexpr uint32_t kStateMagic = lab::vst::stateMagic('R', 'R', 'F', 'X');
#define RESONATOR_PARAMS kEffectParams
#define RESONATOR_DISPLAY_ORDER kEffectDisplayOrder
constexpr ParamID kStructureId = kFxStructure, kModelId = kFxModel, kPolyphonyId = kFxPolyphony, kStepsId = kFxWanderSteps;
#else
const FUID kClassId(0x5B07D2E9, 0xC3414A6E, 0xB58F0D72, 0x19AE64C4);
constexpr const char *kName = kInstrumentName;
constexpr const char *kCategory = "Instrument|Synth";
constexpr uint32_t kStateMagic = lab::vst::stateMagic('R', 'R', 'E', 'S');
#define RESONATOR_PARAMS kInstrumentParams
#define RESONATOR_DISPLAY_ORDER kInstrumentDisplayOrder
constexpr ParamID kStructureId = kInStructure, kModelId = kInModel, kPolyphonyId = kInPolyphony, kStepsId = kInWanderSteps;
#endif
// Format 2 = spec v1.4 (new parameters appended; a version-1 state loads with them at their
// defaults, which are the v1.3 sound; Rings' chord list is unchanged, so nothing to remap).
constexpr uint32_t kStateVersion = 2;
constexpr bool kEffect = RESONATOR_EFFECT != 0;

// The chord names of the spec (Rings' BRYAN_CHORDS tables, part.cc / string_synth_part.cc).
constexpr const char *kChordNames[11] = {"OCT", "5", "sus4", "m", "m7", "m9", "m11", "69", "M9", "M7", "M"};
constexpr const char *kNoteNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

class Plugin : public lab::vst::NoteEffect
{
public:
    Plugin() : NoteEffect(RESONATOR_PARAMS, kStateMagic, kStateVersion), engine_(kEffect)
    {
        setDisplayOrder(std::span<const ParamID>(RESONATOR_DISPLAY_ORDER.data(), RESONATOR_PARAMS.size()));
    }

    static FUnknown *createInstance(void *) { return static_cast<IAudioProcessor *>(new Plugin); }

    tresult PLUGIN_API initialize(FUnknown *context) override
    {
        const tresult result = NoteEffect::initialize(context);
        if (result != kResultOk)
            return result;
        if (kEffect)
            addAudioInput(STR16("Stereo In"), SpeakerArr::kStereo);
        addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
        addEventInput(STR16("Event In"), 1);
        return kResultOk;
    }

    tresult PLUGIN_API setBusArrangements(SpeakerArrangement *inputs, int32 numIns, SpeakerArrangement *outputs,
                                          int32 numOuts) override
    {
        if (numOuts != 1 || outputs[0] != SpeakerArr::kStereo)
            return kResultFalse;
        if (!kEffect && numIns == 0)
            return NoteEffect::setBusArrangements(nullptr, 0, outputs, 1);
        if (kEffect && numIns == 1 && (inputs[0] == SpeakerArr::kStereo || inputs[0] == SpeakerArr::kMono))
            return NoteEffect::setBusArrangements(inputs, 1, outputs, 1);
        return kResultFalse;
    }

    tresult PLUGIN_API canProcessSampleSize(int32 size) override
    {
        return size == kSample32 ? kResultTrue : kResultFalse;
    }

    tresult PLUGIN_API setupProcessing(ProcessSetup &setup) override
    {
        if (kEffect) {
            effectAdapter_.prepare(setup.sampleRate);
            const size_t block = static_cast<size_t>(std::max<int32>(setup.maxSamplesPerBlock, 1));
            for (auto *v : {&scratchL_, &scratchR_})
                v->assign(std::min<size_t>(block, kMaxScratch), 0.f);
            const size_t delay = static_cast<size_t>(effectAdapter_.latencySamples());
            dryL_.assign(delay + 1, 0.f);
            dryR_.assign(delay + 1, 0.f);
            dryPos_ = 0;
            mixCoefficient_ = 1.f - std::exp(-1.f / (kMixSmoothingSeconds * static_cast<float>(setup.sampleRate)));
        } else {
            instrumentAdapter_.prepare(setup.sampleRate);
        }
        return NoteEffect::setupProcessing(setup);
    }

    tresult PLUGIN_API setActive(TBool state) override
    {
        resetDsp();
        return NoteEffect::setActive(state);
    }

    // A host starts and stops processing around transport/engine changes: start from silence,
    // with no old strings or reverb coming back.
    tresult PLUGIN_API setProcessing(TBool state) override
    {
        if (state)
            resetDsp();
        return NoteEffect::setProcessing(state);
    }

    uint32 PLUGIN_API getLatencySamples() override
    {
        return kEffect ? static_cast<uint32>(effectAdapter_.latencySamples()) : 0;
    }

    uint32 PLUGIN_API getTailSamples() override { return kEffect ? kInfiniteTail : kNoTail; }

    tresult PLUGIN_API process(ProcessData &data) override
    {
        const lab::dsp::ScopedFlushDenormals flushDenormals;

        applyParameterChanges(data.inputParameterChanges);
        pushRoles();
        if (data.numSamples <= 0 || data.numOutputs < 1 || data.outputs[0].numChannels < 2) {
            // No audio (e.g. a flush call): still take the notes, so no note-off is lost.
            handleAllEvents(data.inputEvents);
            return kResultOk;
        }
        engine_.setPitchBend(pitchBend());
        engine_.setModWheel(modWheel());
        engine_.setChannelPressure(channelPressure());
        engine_.setTransport(lab::mi::transportFrom(data.processContext));

        float *outL = data.outputs[0].channelBuffers32[0];
        float *outR = data.outputs[0].channelBuffers32[1];
        const float *inL = nullptr, *inR = nullptr;
        if (kEffect && data.numInputs >= 1 && data.inputs[0].numChannels >= 1) {
            inL = data.inputs[0].channelBuffers32[0];
            inR = data.inputs[0].numChannels >= 2 ? data.inputs[0].channelBuffers32[1] : inL;
        }

        IEventList *events = data.inputEvents;
        const int32 numEvents = events ? events->getEventCount() : 0;
        int32 position = 0;
        for (int32 i = 0; i <= numEvents; ++i) {
            Event event{};
            int32 until = data.numSamples;
            if (i < numEvents) {
                if (events->getEvent(i, event) != kResultOk)
                    continue;
                until = std::clamp(event.sampleOffset, position, data.numSamples);
            }
            if (until > position)
                render(inL, inR, outL, outR, position, until - position);
            position = until;
            if (i < numEvents)
                handleEvent(event);
        }
        data.outputs[0].silenceFlags = 0;
        return kResultOk;
    }

protected:
    bool formatDynamic(ParamID id, ParamValue value, char *text, size_t size) override
    {
        if (id == kStepsId) {
            lab::mi::formatWanderSteps(lab::params::toPlain(RESONATOR_PARAMS[kStepsId], value), text, size);
            return true;
        }
        if (id == kStructureId) {
            const int model = static_cast<int>(std::lround(plain(kModelId)));
            const int polyphony = static_cast<int>(std::lround(plain(kPolyphonyId)));
            const float s = static_cast<float>(lab::params::toPlain(RESONATOR_PARAMS[kStructureId], value));
            const int chord = std::clamp(static_cast<int>(s * 10.f + 0.5f), 0, 10);   // cv_scaler.cc, no hysteresis
            // Sym Chord: part.cc's tables for polyphony 1 and 2 are these chords; for 3 and 4 they
            // are two-note intervals with no names in the source, so those show % (NOTES.md).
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
            snprintf(text, size, "%s%d", kNoteNames[note % 12], note / 12 - 1);
            return true;
        }
        return false;
    }

private:
    void render(const float *inL, const float *inR, float *outL, float *outR, int32 offset, int32 frames)
    {
        if (!kEffect) {
            instrumentAdapter_.pull(outL + offset, outR + offset, frames,
                                    [this](float *l, float *r) { engine_.process(nullptr, nullptr, l, r); });
            return;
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
                // A non-finite host sample becomes 0 (REVIEW4): it would otherwise latch in the
                // input resampler and come out of the dry path whatever Mix is.
                for (int32 k = 0; k < n; ++k) {
                    scratchL_[k] = std::isfinite(inL[at + k]) ? inL[at + k] : 0.f;
                    scratchR_[k] = std::isfinite(inR[at + k]) ? inR[at + k] : 0.f;
                }
            } else {
                std::fill(scratchL_.begin(), scratchL_.begin() + n, 0.f);
                std::fill(scratchR_.begin(), scratchR_.begin() + n, 0.f);
            }
            effectAdapter_.process(scratchL_.data(), scratchR_.data(), outL + at, outR + at, n,
                                   [this](const float *l, const float *r, float *ol, float *orr) {
                                       engine_.process(l, r, ol, orr);
                                   });
            mixDry(outL + at, outR + at, n);
            done += n;
        }
    }

    // Mix: wet (the adapter's output) with the dry input (in scratch) delayed by the same latency.
    void mixDry(float *outL, float *outR, int32 n)
    {
        const float target = std::clamp(engine_.role(kRoleMix), 0.f, 1.f);
        if (mixSnap_)
            mix_ = target;
        mixSnap_ = false;
        const size_t length = dryL_.size();
        for (int32 s = 0; s < n; ++s) {
            dryL_[dryPos_] = scratchL_[s];
            dryR_[dryPos_] = scratchR_[s];
            const size_t read = (dryPos_ + 1) % length;   // the oldest sample: `latency` samples ago
            dryPos_ = read;
            mix_ += mixCoefficient_ * (target - mix_);
            outL[s] = mix_ * outL[s] + (1.f - mix_) * dryL_[read];
            outR[s] = mix_ * outR[s] + (1.f - mix_) * dryR_[read];
        }
    }

    void resetDsp()
    {
        pushRoles();
        engine_.reset();
        if (kEffect) {
            effectAdapter_.reset();
            std::fill(dryL_.begin(), dryL_.end(), 0.f);
            std::fill(dryR_.begin(), dryR_.end(), 0.f);
            dryPos_ = 0;
            mixSnap_ = true;   // the first block takes the Mix value as it is (state just loaded)
        } else {
            instrumentAdapter_.reset();
        }
    }

    void handleAllEvents(IEventList *events)
    {
        const int32 numEvents = events ? events->getEventCount() : 0;
        for (int32 i = 0; i < numEvents; ++i) {
            Event event{};
            if (events->getEvent(i, event) == kResultOk)
                handleEvent(event);
        }
    }

    void pushRoles()
    {
        for (size_t id = 0; id < paramCount(); ++id) {
            const int32_t role = spec(static_cast<ParamID>(id)).role;
            if (role >= 0 && role < kNumRoles)
                engine_.setRole(static_cast<Role>(role), static_cast<float>(plain(static_cast<ParamID>(id))));
        }
    }

    void handleEvent(const Event &event)
    {
        switch (event.type) {
        case Event::kNoteOnEvent:
            if (event.noteOn.velocity > 0.f)
                engine_.noteOn(event.noteOn.pitch, event.noteOn.velocity);
            else
                engine_.noteOff(event.noteOn.pitch);
            break;
        case Event::kNoteOffEvent: engine_.noteOff(event.noteOff.pitch); break;
        case Event::kPolyPressureEvent: engine_.polyPressure(event.polyPressure.pitch, event.polyPressure.pressure); break;
        default: break;
        }
    }

    Engine engine_;
    lab::mi::GeneratorAdapter<Engine::kBlock> instrumentAdapter_;
    lab::mi::ProcessorAdapter<Engine::kBlock> effectAdapter_;
    static constexpr size_t kMaxScratch = 4096;   // FX: largest piece processed at once
    std::vector<float> scratchL_, scratchR_, dryL_, dryR_;
    size_t dryPos_ = 0;
    float mix_ = 1.f, mixCoefficient_ = 1.f;
    bool mixSnap_ = true;
};

} // namespace resonator

BEGIN_FACTORY_DEF(resonator::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(resonator::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass,
           resonator::kName, 0, resonator::kCategory, LAB_PLUGIN_VERSION, kVstVersionString,
           resonator::Plugin::createInstance)

END_FACTORY
