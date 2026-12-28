# SPDX-License-Identifier: MIT
# One source, two plug-ins: Frings (instrument) and Frings FX (effect) (ResonatorPlugin.cpp, RESONATOR_EFFECT).
lab_add_plugin(Frings VERSION 0.2.0 SOURCES
    ResonatorEngine.cpp
    ResonatorPlugin.cpp
    LIBS mi_rings)
target_compile_definitions(Frings PRIVATE RESONATOR_EFFECT=0)

lab_add_plugin(FringsFX VERSION 0.2.0 SOURCES
    ResonatorEngine.cpp
    ResonatorPlugin.cpp
    LIBS mi_rings)
target_compile_definitions(FringsFX PRIVATE RESONATOR_EFFECT=1)

# Adam's call: no gap, as the module (archive/plugins/NOTES.md, B2). This sets an extra gap between the strums of a chord, in 48 kHz samples.
set(RESONATOR_CHORD_SPACING "" CACHE STRING "Frings chord strum spacing in samples (empty: ResonatorConfig.h default, 0)")
if(NOT RESONATOR_CHORD_SPACING STREQUAL "")
    target_compile_definitions(Frings PRIVATE RESONATOR_CHORD_SPACING=${RESONATOR_CHORD_SPACING})
    target_compile_definitions(FringsFX PRIVATE RESONATOR_CHORD_SPACING=${RESONATOR_CHORD_SPACING})
endif()

lab_add_param_export(Frings SOURCES ExportParams.cpp SLUGS frings frings-fx)
