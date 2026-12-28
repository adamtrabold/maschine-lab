// SPDX-License-Identifier: MIT
//
// ParamEffect plus what a note-playing plug-in needs from VST3 besides note events: pitch bend,
// mod wheel (CC1) and channel pressure.
//
// VST3 has no events for these. A host turns them into changes of parameters that the plug-in
// names through IMidiMapping. Those parameters are not rows of the table: not saved in the state,
// hidden (kIsHidden), IDs far above the table's. Poly pressure does have an event
// (kPolyPressureEvent); the plug-ins handle it themselves.
//
// UNVERIFIED on Maschine+: whether its host uses IMidiMapping for these, and whether it keeps
// hidden parameters off its knobs. See archive/plugins/NOTES.md.

#pragma once

#include "vst/ParamEffect.h"

#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"

#include <atomic>

namespace lab::vst {

class NoteEffect : public ParamEffect, public Steinberg::Vst::IMidiMapping
{
public:
    static constexpr Steinberg::Vst::ParamID kPitchBendId = 0x10000;
    static constexpr Steinberg::Vst::ParamID kModWheelId = 0x10001;
    static constexpr Steinberg::Vst::ParamID kChannelPressureId = 0x10002;

    using ParamEffect::ParamEffect;

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown *context) override
    {
        using namespace Steinberg::Vst;
        const Steinberg::tresult result = ParamEffect::initialize(context);
        if (result != Steinberg::kResultOk)
            return result;
        // Wander's Tempo clock: tempo, song position, transport state, time signature.
        processContextRequirements.needTempo().needProjectTimeMusic().needTransportState().needTimeSignature();
        parameters.addParameter(STR16("Pitch Bend"), STR16(""), 0, 0.5, ParameterInfo::kIsHidden | ParameterInfo::kCanAutomate,
                                kPitchBendId, kRootUnitId, STR16("Bend"));
        parameters.addParameter(STR16("Mod Wheel"), STR16(""), 0, 0.0, ParameterInfo::kIsHidden | ParameterInfo::kCanAutomate,
                                kModWheelId, kRootUnitId, STR16("ModW"));
        parameters.addParameter(STR16("Channel Pressure"), STR16(""), 0, 0.0,
                                ParameterInfo::kIsHidden | ParameterInfo::kCanAutomate, kChannelPressureId, kRootUnitId,
                                STR16("ChPrs"));
        return Steinberg::kResultOk;
    }

    Steinberg::tresult PLUGIN_API getMidiControllerAssignment(Steinberg::int32 busIndex, Steinberg::int16 /*channel*/,
                                                              Steinberg::Vst::CtrlNumber controller,
                                                              Steinberg::Vst::ParamID &id) override
    {
        if (busIndex != 0)
            return Steinberg::kResultFalse;
        switch (controller) {
        case Steinberg::Vst::kPitchBend: id = kPitchBendId; return Steinberg::kResultTrue;
        case Steinberg::Vst::kCtrlModWheel: id = kModWheelId; return Steinberg::kResultTrue;
        case Steinberg::Vst::kAfterTouch: id = kChannelPressureId; return Steinberg::kResultTrue;
        default: return Steinberg::kResultFalse;
        }
    }

    /// Pitch bend as -1..+1 (0 = centre).
    float pitchBend() const { return bend_.load(std::memory_order_relaxed); }
    /// Mod wheel (CC1) and channel pressure, 0..1.
    float modWheel() const { return modWheel_.load(std::memory_order_relaxed); }
    float channelPressure() const { return channelPressure_.load(std::memory_order_relaxed); }

    OBJ_METHODS(NoteEffect, ParamEffect)
    DEFINE_INTERFACES
        DEF_INTERFACE(Steinberg::Vst::IMidiMapping)
    END_DEFINE_INTERFACES(ParamEffect)
    REFCOUNT_METHODS(ParamEffect)

protected:
    void extraParameterChanged(Steinberg::Vst::ParamID id, Steinberg::Vst::ParamValue value) override
    {
        if (id == kPitchBendId)
            bend_.store(static_cast<float>(value * 2.0 - 1.0), std::memory_order_relaxed);
        else if (id == kModWheelId)
            modWheel_.store(static_cast<float>(value), std::memory_order_relaxed);
        else if (id == kChannelPressureId)
            channelPressure_.store(static_cast<float>(value), std::memory_order_relaxed);
    }

private:
    std::atomic<float> bend_{0.f};
    std::atomic<float> modWheel_{0.f};
    std::atomic<float> channelPressure_{0.f};
};

} // namespace lab::vst
