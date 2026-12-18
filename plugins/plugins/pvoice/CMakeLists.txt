# SPDX-License-Identifier: MIT
lab_add_plugin(PVoice VERSION 0.2.0 SOURCES
    PVoiceEngine.cpp
    PVoicePlugin.cpp
    LIBS mi_plaits)
# Polyphony ceiling, see PVoiceConfig.h. Example: cmake -DPVOICE_MAX_VOICES=1 for a mono build.
set(PVOICE_MAX_VOICES "" CACHE STRING "Override P-Voice's maximum voice count (empty: PVoiceConfig.h default)")
if(PVOICE_MAX_VOICES)
    target_compile_definitions(PVoice PRIVATE PVOICE_MAX_VOICES=${PVOICE_MAX_VOICES})
endif()
