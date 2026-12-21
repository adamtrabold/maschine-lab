// SPDX-License-Identifier: MIT
//
// The VST3 factory of a plug-in, from its PluginInfo (params/PluginInfo.h): one class, any number
// of instances. Write it once, at the end of the plug-in's .cpp, outside any namespace:
//
//     LAB_VST3_FACTORY(myplugin::kInfo, myplugin::Plugin)
//
// PluginClass needs `static Steinberg::FUnknown *createInstance(void *)`. The version is the
// LAB_PLUGIN_VERSION that lab_add_plugin defines.

#pragma once

#include "params/PluginInfo.h"

#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "public.sdk/source/main/pluginfactory.h"

#define LAB_VST3_FACTORY(info, PluginClass)                                                                             \
    BEGIN_FACTORY_DEF((info).vendor, "", "")                                                                            \
    DEF_CLASS2(INLINE_UID((info).classId[0], (info).classId[1], (info).classId[2], (info).classId[3]),                \
               Steinberg::PClassInfo::kManyInstances, kVstAudioEffectClass, (info).name, 0, (info).category,            \
               LAB_PLUGIN_VERSION, kVstVersionString, PluginClass::createInstance)                                      \
    END_FACTORY
