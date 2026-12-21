// SPDX-License-Identifier: MIT
//
// The VST3 class of a note-playing plug-in, instrument or effect, built from its PluginInfo:
// everything that does not depend on what the plug-in sounds like. A plug-in derives from it and
// connects its engine through the hooks below; it does not write process() itself.
//
// What this class does, per host block (process()):
//   1. flush denormals (FTZ/DAZ) for the block;
//   2. take the last value of every parameter change, then hand every table row with a role to
//      the engine (setRole), so the engine always sees the knobs as they are now;
//   3. a call with no audio (a host flushing events): only the note events, so no note-off is lost;
//   4. otherwise: pitch bend, mod wheel, channel pressure and the transport (startBlock), then
//      render up to each event and apply it (render / noteOn / noteOff / polyPressure), so an
//      event lands on its sample offset.
// setActive() and setProcessing(true) reset the engine (resetDsp) after handing it the roles, so a
// host's reset starts from silence with the current settings.
//
// Buses: stereo out and one event input; an effect (PluginInfo::effect) also has a stereo or mono
// audio input. 32-bit float only.

#pragma once

#include "vst/NoteEffect.h"

#include "engine/Transport.h"
#include "params/PluginInfo.h"

#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstevents.h"

namespace lab::vst {

class NotePlugin : public NoteEffect
{
public:
    /// `info` must have static storage. `numRoles`: roles 0..numRoles-1 are handed to setRole();
    /// a row with a role outside that range is ignored.
    NotePlugin(const params::PluginInfo &info, int32_t numRoles);

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown *context) override;
    Steinberg::tresult PLUGIN_API setBusArrangements(Steinberg::Vst::SpeakerArrangement *inputs, Steinberg::int32 numIns,
                                                     Steinberg::Vst::SpeakerArrangement *outputs,
                                                     Steinberg::int32 numOuts) override;
    Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 size) override;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) override;
    Steinberg::tresult PLUGIN_API setProcessing(Steinberg::TBool state) override;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData &data) override;

protected:
    // ---- What a plug-in connects (all called on the audio thread) ----

    /// A table row's current plain value, for the engine input `role`.
    virtual void setRole(int32_t role, float value) = 0;
    /// Back to silence: engine, rate adapters, delay lines. The roles were just set.
    virtual void resetDsp() = 0;
    /// Once per block with audio, after the roles and before the first event.
    virtual void startBlock(float pitchBend, float modWheel, float channelPressure, const lab::mi::Transport &transport) = 0;
    /// Renders samples [offset, offset + frames) of the block into data.outputs[0] (reading
    /// data.inputs[0] in an effect). Called between events; frames > 0.
    virtual void render(Steinberg::Vst::ProcessData &data, Steinberg::int32 offset, Steinberg::int32 frames) = 0;
    /// Note events. A note-on with velocity 0 arrives as noteOff.
    virtual void noteOn(int16_t pitch, int32_t noteId, float velocity) = 0;
    virtual void noteOff(int16_t pitch, int32_t noteId) = 0;
    virtual void polyPressure(int16_t pitch, int32_t noteId, float pressure) = 0;

    /// Hands every row with a role to setRole().
    void pushRoles();

    const params::PluginInfo &info() const { return info_; }

private:
    void handleEvent(const Steinberg::Vst::Event &event);

    const params::PluginInfo &info_;
    int32_t numRoles_;
};

} // namespace lab::vst
