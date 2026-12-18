# SPDX-License-Identifier: MIT
# One source, two plug-ins: R-Res (instrument) and R-Res FX (effect) (ResonatorPlugin.cpp, RESONATOR_EFFECT).
lab_add_plugin(RRes VERSION 0.2.0 SOURCES
    ResonatorEngine.cpp
    ResonatorPlugin.cpp
    LIBS mi_rings)
target_compile_definitions(RRes PRIVATE RESONATOR_EFFECT=0)

lab_add_plugin(RResFX VERSION 0.2.0 SOURCES
    ResonatorEngine.cpp
    ResonatorPlugin.cpp
    LIBS mi_rings)
target_compile_definitions(RResFX PRIVATE RESONATOR_EFFECT=1)

# Owner decision pending (NOTES.md, B2): extra gap between the strums of a chord, in 48 kHz samples.
set(RESONATOR_CHORD_SPACING "" CACHE STRING "R-Res chord strum spacing in samples (empty: ResonatorConfig.h default, 0)")
if(NOT RESONATOR_CHORD_SPACING STREQUAL "")
    target_compile_definitions(RRes PRIVATE RESONATOR_CHORD_SPACING=${RESONATOR_CHORD_SPACING})
    target_compile_definitions(RResFX PRIVATE RESONATOR_CHORD_SPACING=${RESONATOR_CHORD_SPACING})
endif()
