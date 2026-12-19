# SPDX-License-Identifier: MIT
lab_add_plugin(Plaits VERSION 0.2.0 SOURCES
    PVoiceEngine.cpp
    PVoicePlugin.cpp
    LIBS mi_plaits)
# Polyphony ceiling, see PVoiceConfig.h. Example: cmake -DPVOICE_MAX_VOICES=1 for a mono build.
set(PVOICE_MAX_VOICES "" CACHE STRING "Override Plaits's maximum voice count (empty: PVoiceConfig.h default)")
if(PVOICE_MAX_VOICES)
    target_compile_definitions(Plaits PRIVATE PVOICE_MAX_VOICES=${PVOICE_MAX_VOICES})
endif()

# Spec v1.4 "Page-1 fallback": build with -DLAB_PAGE1_PATCH=1 if the device shows only page 1.
option(LAB_PAGE1_PATCH "Page-1 fallback: a Patch knob in slot 8 (spec v1.4)" OFF)
if(LAB_PAGE1_PATCH)
    target_compile_definitions(Plaits PRIVATE LAB_PAGE1_PATCH=1)
endif()
