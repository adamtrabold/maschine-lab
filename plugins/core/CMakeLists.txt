# SPDX-License-Identifier: MIT
# Copyright (c) 2026 inMusic NI GmbH
# Modified 2026-12-21: split into four libraries by what they depend on (see STRUCTURE.md):
# dsp and params and engine know nothing about VST3; only vst does.

# The shared core of every plug-in in this repository. Include paths start at this folder, so
# code includes "dsp/...", "params/...", "engine/..." or "vst/...". Plug-ins link the aliases
# (lab::dsp, ...), never the plain target names.

# lab::dsp: signal-processing building blocks (NI's SDK examples). Header-only, so that the
# compiler can inline them into a plug-in's per-sample loops.
add_library(lab_dsp INTERFACE)
add_library(lab::dsp ALIAS lab_dsp)
target_include_directories(lab_dsp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(lab_dsp INTERFACE cxx_std_20)

# lab::params: the parameter table format (one row per parameter) and what follows from a row
# alone: normalized <-> plain, display text, parsing text back, and the JSON export. Plain C++, so
# the web build and the tools can use the same rows as the plug-ins.
add_library(lab_params STATIC
    params/ParamTable.cpp
    params/ParamExport.cpp)
add_library(lab::params ALIAS lab_params)
target_include_directories(lab_params PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(lab_params PUBLIC cxx_std_20)
# The library goes into the plug-ins, which are shared objects.
set_target_properties(lab_params PROPERTIES POSITION_INDEPENDENT_CODE ON)

# lab::engine: what the Mutable Instruments engines share, at the DSP's 48 kHz: the rate/block
# adapters, the voice allocator, the modulation sources (ADSR, LFO, Random Mod), the dry/wet mix.
# Header-only (inlined into the engines); the resampler and Marbles' lag processor are static
# libraries. No VST3.
add_library(lab_engine INTERFACE)
add_library(lab::engine ALIAS lab_engine)
target_include_directories(lab_engine INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(lab_engine INTERFACE cxx_std_20)
target_link_libraries(lab_engine INTERFACE lab_speex_resampler mi_marbles)

# lab::vst: the VST3 side of a plug-in that is defined by a parameter table: parameters, state,
# MIDI controllers, the process loop of a note-playing plug-in, the factory.
add_library(lab_vst STATIC
    vst/ParamEffect.cpp
    vst/State.cpp
    vst/NotePlugin.cpp
    # The SDK's own library leaves out the class that ParamEffect derives from.
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp)
add_library(lab::vst ALIAS lab_vst)
target_include_directories(lab_vst PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(lab_vst PUBLIC cxx_std_20)
target_link_libraries(lab_vst PUBLIC lab_params lab_dsp sdk)
set_target_properties(lab_vst PROPERTIES POSITION_INDEPENDENT_CODE ON)
