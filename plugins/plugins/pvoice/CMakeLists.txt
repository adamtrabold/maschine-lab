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


lab_add_param_export(Plaits SOURCES ExportParams.cpp SLUGS plaits)
