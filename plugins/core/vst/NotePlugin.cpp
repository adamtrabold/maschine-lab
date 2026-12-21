// SPDX-License-Identifier: MIT

#include "vst/NotePlugin.h"

#include "dsp/Denormals.h"


#include <algorithm>

namespace lab::vst {

using namespace Steinberg;
using namespace Steinberg::Vst;

NotePlugin::NotePlugin(const params::PluginInfo &info, int32_t numRoles)
    : NoteEffect(info.params, info.stateMagic, info.stateVersion), info_(info), numRoles_(numRoles)
{
    setDisplayOrder(info.displayOrder);
}

tresult PLUGIN_API NotePlugin::initialize(FUnknown *context)
{
    const tresult result = NoteEffect::initialize(context);
    if (result != kResultOk)
        return result;
    if (info_.effect)
        addAudioInput(STR16("Stereo In"), SpeakerArr::kStereo);
    addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
    addEventInput(STR16("Event In"), 1);
    return kResultOk;
}

tresult PLUGIN_API NotePlugin::setBusArrangements(SpeakerArrangement *inputs, int32 numIns, SpeakerArrangement *outputs,
                                                  int32 numOuts)
{
    if (numOuts != 1 || outputs[0] != SpeakerArr::kStereo)
        return kResultFalse;
    if (!info_.effect && numIns == 0)
        return NoteEffect::setBusArrangements(nullptr, 0, outputs, 1);
    if (info_.effect && numIns == 1 && (inputs[0] == SpeakerArr::kStereo || inputs[0] == SpeakerArr::kMono))
        return NoteEffect::setBusArrangements(inputs, 1, outputs, 1);
    return kResultFalse;
}

tresult PLUGIN_API NotePlugin::canProcessSampleSize(int32 size)
{
    return size == kSample32 ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API NotePlugin::setActive(TBool state)
{
    pushRoles();
    resetDsp();
    return NoteEffect::setActive(state);
}

// A host starts and stops processing around transport/engine changes: start from silence, with no
// old tails coming back.
tresult PLUGIN_API NotePlugin::setProcessing(TBool state)
{
    if (state) {
        pushRoles();
        resetDsp();
    }
    return NoteEffect::setProcessing(state);
}

tresult PLUGIN_API NotePlugin::process(ProcessData &data)
{
    const lab::dsp::ScopedFlushDenormals flushDenormals;

    applyParameterChanges(data.inputParameterChanges);
    pushRoles();
    IEventList *events = data.inputEvents;
    const int32 numEvents = events ? events->getEventCount() : 0;
    if (data.numSamples <= 0 || data.numOutputs < 1 || data.outputs[0].numChannels < 2) {
        // No audio (e.g. a flush call): still take the notes, so no note-off is lost.
        for (int32 i = 0; i < numEvents; ++i) {
            Event event{};
            if (events->getEvent(i, event) == kResultOk)
                handleEvent(event);
        }
        return kResultOk;
    }
    startBlock(pitchBend(), modWheel(), channelPressure(), lab::mi::transportFrom(data.processContext));

    // Render up to each event, then apply it (the host delivers events in offset order).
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
            render(data, position, until - position);
        position = until;
        if (i < numEvents)
            handleEvent(event);
    }
    data.outputs[0].silenceFlags = 0;
    return kResultOk;
}

void NotePlugin::pushRoles()
{
    for (size_t id = 0; id < paramCount(); ++id) {
        const int32_t role = spec(static_cast<ParamID>(id)).role;
        if (role >= 0 && role < numRoles_)
            setRole(role, static_cast<float>(plain(static_cast<ParamID>(id))));
    }
}

void NotePlugin::handleEvent(const Event &event)
{
    switch (event.type) {
    case Event::kNoteOnEvent:
        if (event.noteOn.velocity > 0.f)
            noteOn(event.noteOn.pitch, event.noteOn.noteId, event.noteOn.velocity);
        else
            noteOff(event.noteOn.pitch, event.noteOn.noteId);
        break;
    case Event::kNoteOffEvent: noteOff(event.noteOff.pitch, event.noteOff.noteId); break;
    case Event::kPolyPressureEvent:
        polyPressure(event.polyPressure.pitch, event.polyPressure.noteId, event.polyPressure.pressure);
        break;
    default: break;
    }
}

} // namespace lab::vst
