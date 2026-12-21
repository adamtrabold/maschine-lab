// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH
// Modified 2026-12-18: stepped/list rows, and parameters outside the table (e.g. a hidden pitch
// bend) handed to the subclass instead of being dropped.
// Modified 2026-12-21: rows from params/ParamTable.h (ASCII texts, converted to UTF-16 here); a
// display order that doesn't list every ID once fails initialize() instead of falling back.

#include "ParamEffect.h"

#include "State.h"

#include "params/PluginInfo.h"

#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <cassert>
#include <cmath>

namespace lab::vst {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace lab::params;

namespace {

// A row's ASCII text as the UTF-16 string that VST3 wants. ParameterContainer copies it.
struct Utf16
{
    explicit Utf16(const char *ascii) { UString(text, 128).fromAscii(ascii ? ascii : ""); }
    String128 text{};
};

} // namespace

ParamEffect::ParamEffect(std::span<const ParamSpec> params, uint32_t stateMagic, uint32_t stateVersion)
    : params_(params), stateMagic_(stateMagic), stateVersion_(stateVersion)
{
    assert(params_.size() <= params::kMaxParams);
    for (size_t id = 0; id < params_.size(); ++id)
        values_[id].store(toNormalized(params_[id], params_[id].defaultPlain), std::memory_order_relaxed);
}

tresult PLUGIN_API ParamEffect::initialize(FUnknown *context)
{
    // A wrong knob order is a bug in the plug-in's table: refuse to load (the validator then fails
    // the build) rather than show the knobs in an order nobody chose.
    if (!isValidDisplayOrder(displayOrder_, params_.size()))
        return kResultFalse;
    const tresult result = SingleComponentEffect::initialize(context);
    if (result != kResultOk)
        return result;
    for (size_t index = 0; index < params_.size(); ++index) {
        const size_t id = displayOrder_.empty() ? index : displayOrder_[index];
        const ParamSpec &spec = params_[id];
        int32 flags = ParameterInfo::kCanAutomate;
        if (spec.display == Display::List)
            flags |= ParameterInfo::kIsList;
        parameters.addParameter(Utf16(spec.title).text, Utf16(spec.units).text, spec.stepCount,
                                toNormalized(spec, spec.defaultPlain), flags, static_cast<ParamID>(id), kRootUnitId,
                                Utf16(spec.shortTitle).text);
    }
    return kResultOk;
}

tresult PLUGIN_API ParamEffect::getParamStringByValue(ParamID id, ParamValue value, String128 string)
{
    if (id >= params_.size())
        return SingleComponentEffect::getParamStringByValue(id, value, string);
    char text[32];
    if (!formatDynamic(id, value, text, sizeof(text)))
        formatValue(params_[id], value, text, sizeof(text));
    UString(string, 128).fromAscii(text);
    return kResultOk;
}

tresult PLUGIN_API ParamEffect::getParamValueByString(ParamID id, TChar *string, ParamValue &value)
{
    if (id >= params_.size())
        return SingleComponentEffect::getParamValueByString(id, string, value);
    if (!string)
        return kResultFalse;
    char text[32];
    UString(string, 128).toAscii(text, sizeof(text));
    return parseValue(params_[id], text, value) ? kResultOk : kResultFalse;
}

tresult PLUGIN_API ParamEffect::setState(IBStream *state)
{
    // Read into a copy: a state that turns out to be unusable must leave the plug-in as it was.
    std::array<double, params::kMaxParams> values{};
    const std::span<double> loaded(values.data(), params_.size());
    // -1 marks "not in the stream" (readState limits every value it reads to 0..1).
    for (size_t id = 0; id < params_.size(); ++id)
        loaded[id] = -1.0;

    uint32_t version = 0;
    if (!readState(state, stateMagic_, version, loaded))
        return kResultFalse;
    // A newer version of the plug-in wrote this state, and what its values mean is unknown here.
    if (version == 0 || version > stateVersion_)
        return kResultFalse;
    for (size_t id = 0; id < params_.size(); ++id) {
        const ParamSpec &spec = params_[id];
        if (loaded[id] < 0.0) {
            loaded[id] = toNormalized(spec, spec.defaultPlain);
        } else if (spec.display == Display::List) {
            // List rows are stored by stable ID (ParamTable.h, valueIds).
            const int32_t position = listPosition(spec, static_cast<int32_t>(std::lround(loaded[id] * kMaxStableId)));
            loaded[id] = position < 0 ? toNormalized(spec, spec.defaultPlain)   // an ID this version doesn't have
                                       : toNormalized(spec, spec.min + position);
        }
    }
    if (version < stateVersion_ && !migrateState(version, loaded))
        return kResultFalse;

    for (size_t id = 0; id < params_.size(); ++id) {
        values_[id].store(loaded[id], std::memory_order_relaxed);
        setParamNormalized(static_cast<ParamID>(id), loaded[id]);
    }
    return kResultOk;
}

tresult PLUGIN_API ParamEffect::getState(IBStream *state)
{
    std::array<double, params::kMaxParams> values{};
    for (size_t id = 0; id < params_.size(); ++id) {
        values[id] = normalized(static_cast<ParamID>(id));
        const ParamSpec &spec = params_[id];
        if (spec.display == Display::List) {
            const int32_t position = static_cast<int32_t>(std::lround(toPlain(spec, values[id]) - spec.min));
            values[id] = static_cast<double>(listStableId(spec, position)) / kMaxStableId;
        }
    }
    return writeState(state, stateMagic_, stateVersion_, {values.data(), params_.size()}) ? kResultOk : kResultFalse;
}

void ParamEffect::applyParameterChanges(IParameterChanges *changes)
{
    if (!changes)
        return;
    const int32 count = changes->getParameterCount();
    for (int32 i = 0; i < count; ++i) {
        IParamValueQueue *queue = changes->getParameterData(i);
        if (!queue || queue->getPointCount() <= 0)
            continue;
        int32 offset = 0;
        ParamValue value = 0.0;
        if (queue->getPoint(queue->getPointCount() - 1, offset, value) != kResultOk)
            continue;
        if (queue->getParameterId() < params_.size())
            values_[queue->getParameterId()].store(value, std::memory_order_relaxed);
        else
            extraParameterChanged(queue->getParameterId(), value);
    }
}

void ParamEffect::extraParameterChanged(ParamID, ParamValue) {}

bool ParamEffect::formatDynamic(ParamID, ParamValue, char *, size_t)
{
    return false;
}

bool ParamEffect::migrateState(uint32_t, std::span<double>)
{
    return true;
}

} // namespace lab::vst
