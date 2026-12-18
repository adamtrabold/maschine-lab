# SPDX-License-Identifier: MIT
# Copyright (c) 2026 inMusic NI GmbH
# Modified 2026-12-18: lab_mi added at the end.

# The code that the plug-ins share, as two libraries.

# lab_dsp: signal-processing building blocks. Header-only, so that the compiler can inline them
# into a plug-in's per-sample loops. No dependency on the VST3 SDK.
add_library(lab_dsp INTERFACE)
target_include_directories(lab_dsp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(lab_dsp INTERFACE cxx_std_20)

# lab_vst: the VST3 side of a plug-in that is defined by a parameter table.
add_library(lab_vst STATIC
    vst/ParamEffect.cpp
    vst/ParamTable.cpp
    vst/State.cpp
    # The SDK's own library leaves out the class that ParamEffect derives from.
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp)
target_include_directories(lab_vst PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(lab_vst PUBLIC cxx_std_20)
target_link_libraries(lab_vst PUBLIC sdk)
# The library goes into the plug-ins, which are shared objects.
set_target_properties(lab_vst PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Added 2026-12-18 for the Plaits/Rings ports.
# lab_mi: what the Mutable Instruments plug-ins share: the 48 kHz rate/block adapters, the voice
# allocator, the pitch-bend mapping. Header-only; the resampler is a static library.
add_library(lab_mi INTERFACE)
target_include_directories(lab_mi INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/mi ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(lab_mi INTERFACE cxx_std_20)
target_link_libraries(lab_mi INTERFACE lab_speex_resampler lab_vst mi_marbles)
