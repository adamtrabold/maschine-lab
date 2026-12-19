// SPDX-License-Identifier: MIT
//
// Plaits (Plaits instrument) as a VST3 plug-in: buses, note and pressure events, pitch bend /
// mod wheel / channel pressure, sample-rate and block adaptation, the display texts that depend
// on other parameters, and the factory. The sound is in PVoiceEngine (around the unmodified
// plaits::Voice); the parameters and the state come from PVoiceParams.h via lab::vst::ParamEffect.
// Modelled on NI's Zacken (maschine-plus-sdk-examples, plugins/zacken/ZackenPlugin.cpp).

#include "PVoiceEngine.h"
#include "PVoiceParams.h"

#include "NoteEffect.h"
#include "RateAdapter.h"
#include "dsp/Denormals.h"
#include "vst/State.h"

#include "plaits/resources.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace pvoice {

// Class ID: random, NOT frozen yet (owner decision pending). Freeze before the first shared release.
const FUID kClassId(0x3E9A5C21, 0x7B4D4F18, 0x9C02A6E3, 0x51D7B941);

constexpr uint32_t kStateMagic = lab::vst::stateMagic('P', 'V', 'O', 'I');
// State format version. 1 = spec v1.1-v1.3 (11 chords); 2 = spec v1.4 (17 chords, jacks, ADSR).
constexpr uint32_t kStateVersion = 2;

// Plaits' default chord table (plaits/dsp/chords/chord_bank.cc, JON_CHORDS not defined).
// Plaits' chord tables (plaits/dsp/chords/chord_bank.cc). Built with JON_CHORDS (17 chords, spec
// v1.4); the 11 default chords are kept for converting older saves.
constexpr const char *kChordNames[kNumChords] = {"Octave",  "Fifth",   "Minor",    "Minor 7",   "Minor 9", "Minor 11",
                                                 "Major",   "Major 7", "Major 9",  "Sus4",      "6/9",     "Major 6",
                                                 "Spread M7", "Dom 7", "Dom 7 b9", "Half Dim", "Dim 7"};
// v1.3 chord index (OCT 5 sus4 m m7 m9 m11 69 M9 M7 M) -> the same-named v1.4 chord.
constexpr int kOldChordToNew[11] = {0, 1, 9, 2, 3, 4, 5, 10, 8, 7, 6};

class Plugin : public lab::mi::NoteEffect
{
public:
    Plugin() : NoteEffect(kParams, kStateMagic, kStateVersion) { setDisplayOrder(kDisplayOrder); }

    static FUnknown *createInstance(void *) { return static_cast<IAudioProcessor *>(new Plugin); }

    tresult PLUGIN_API initialize(FUnknown *context) override
    {
        const tresult result = NoteEffect::initialize(context);
        if (result != kResultOk)
            return result;
        addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
        addEventInput(STR16("Event In"), 1);
        return kResultOk;
    }

    tresult PLUGIN_API setBusArrangements(SpeakerArrangement *, int32 numIns, SpeakerArrangement *outputs,
                                          int32 numOuts) override
    {
        if (numIns == 0 && numOuts == 1 && outputs[0] == SpeakerArr::kStereo)
            return NoteEffect::setBusArrangements(nullptr, 0, outputs, 1);
        return kResultFalse;
    }

    tresult PLUGIN_API canProcessSampleSize(int32 size) override
    {
        return size == kSample32 ? kResultTrue : kResultFalse;
    }

    tresult PLUGIN_API setupProcessing(ProcessSetup &setup) override
    {
        adapter_.prepare(setup.sampleRate);
        return NoteEffect::setupProcessing(setup);
    }

    tresult PLUGIN_API setActive(TBool state) override
    {
        pushRoles();
        engine_.reset();
        adapter_.reset();
        return NoteEffect::setActive(state);
    }

    // A host starts and stops processing around transport/engine changes: start from silence.
    tresult PLUGIN_API setProcessing(TBool state) override
    {
        if (state) {
            pushRoles();
            engine_.reset();
            adapter_.reset();
        }
        return NoteEffect::setProcessing(state);
    }

    tresult PLUGIN_API process(ProcessData &data) override
    {
        const lab::dsp::ScopedFlushDenormals flushDenormals;

        applyParameterChanges(data.inputParameterChanges);
        pushRoles();
        if (data.numSamples <= 0 || data.numOutputs < 1 || data.outputs[0].numChannels < 2) {
            // No audio (e.g. a flush call): still take the notes, so no note-off is lost.
            IEventList *events = data.inputEvents;
            const int32 numEvents = events ? events->getEventCount() : 0;
            for (int32 i = 0; i < numEvents; ++i) {
                Event event{};
                if (events->getEvent(i, event) == kResultOk)
                    handleEvent(event);
            }
            return kResultOk;
        }
        engine_.setPitchBend(pitchBend());
        engine_.setModWheel(modWheel());
        engine_.setChannelPressure(channelPressure());
        engine_.setTransport(lab::mi::transportFrom(data.processContext));

        float *left = data.outputs[0].channelBuffers32[0];
        float *right = data.outputs[0].channelBuffers32[1];
        auto render = [this](float *l, float *r) { engine_.render(l, r); };

        // Render up to each event, then apply it (the host delivers events in offset order).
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
                adapter_.pull(left + position, right + position, until - position, render);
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
        const int engine = static_cast<int>(std::lround(plain(kParamEngine)));
        const int mode = static_cast<int>(std::lround(plain(kParamMode)));
        if (id == kParamHarmonics) {
            const float h = static_cast<float>(lab::vst::toPlain(kParams[kParamHarmonics], value));
            if (engine >= 2 && engine <= 4) {
                // six_op_engine.cc: patch_index_quantizer_ (32 steps, not symmetric) of harmonics * 1.02;
                // the name is bytes 118..127 of the packed DX7 voice (plaits/dsp/fm/patch.h).
                const int index = std::clamp(static_cast<int>(h * 1.02f * 32.f), 0, 31);
                const uint8_t *data = plaits::fm_patches_table[engine - 2] + index * 128 + 118;
                char name[11] = {};
                for (int i = 0; i < 10; ++i)
                    name[i] = static_cast<char>(data[i] & 0x7f);
                for (int i = 9; i >= 0 && name[i] == ' '; --i)
                    name[i] = 0;
                snprintf(text, size, "%s", name);
                return true;
            }
            if (isChordEngine(engine)) {
                // chord_bank.h set_chord: kNumChords steps, not symmetric, of harmonics * 1.02.
                snprintf(text, size, "%s", kChordNames[std::clamp(static_cast<int>(h * 1.02f * kNumChords), 0, kNumChords - 1)]);
                return true;
            }
        }
        if (id == kParamWanderSteps) {
            lab::mi::formatWanderSteps(lab::vst::toPlain(kParams[kParamWanderSteps], value), text, size);
            return true;
        }
        // A patched jack takes over from the internal envelope (voice.cc): its Env knob does nothing.
        const auto patched = [this](int jack) { return std::lround(plain(static_cast<ParamID>(jackParam(jack, kJackSrc)))) != 0; };
        if ((id == kParamTimbreEnv && patched(kJackTimbre)) || (id == kParamMorphEnv && patched(kJackMorph))
            || (id == kParamPitchEnv && patched(kJackFm))) {
            snprintf(text, size, "patched");
            return true;
        }
        if ((id == kParamTimbreEnv || id == kParamMorphEnv) && mode == kModeDrone) {
            snprintf(text, size, "off");
            return true;
        }
        return false;
    }

    // Saves from before v1.4 (state version 1) on a chord engine: Harmonics moves to the middle of
    // the same-named chord in the 17-chord list (spec v1.4, "Chords", old saves).
    bool migrateState(uint32_t fromVersion, std::span<double> values) override
    {
        if (fromVersion < 2) {
            const int engine = static_cast<int>(std::lround(lab::vst::toPlain(kParams[kParamEngine], values[kParamEngine])));
            if (isChordEngine(engine)) {
                const double h = lab::vst::toPlain(kParams[kParamHarmonics], values[kParamHarmonics]);
                const int oldChord = std::clamp(static_cast<int>(static_cast<float>(h) * 1.02f * 11.f), 0, 10);
                const double newH = (kOldChordToNew[oldChord] + 0.5) / (1.02 * kNumChords);
                values[kParamHarmonics] = lab::vst::toNormalized(kParams[kParamHarmonics], newH);
            }
        }
        return true;
    }

private:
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
                engine_.noteOn(event.noteOn.pitch, event.noteOn.noteId, event.noteOn.velocity);
            else
                engine_.noteOff(event.noteOn.pitch, event.noteOn.noteId);
            break;
        case Event::kNoteOffEvent: engine_.noteOff(event.noteOff.pitch, event.noteOff.noteId); break;
        case Event::kPolyPressureEvent:
            engine_.polyPressure(event.polyPressure.pitch, event.polyPressure.noteId, event.polyPressure.pressure);
            break;
        default: break;
        }
    }

    Engine engine_;
    lab::mi::GeneratorAdapter<Engine::kBlock> adapter_;
};

} // namespace pvoice

BEGIN_FACTORY_DEF(pvoice::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(pvoice::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass, pvoice::kName, 0,
           "Instrument|Synth", LAB_PLUGIN_VERSION, kVstVersionString, pvoice::Plugin::createInstance)

END_FACTORY
