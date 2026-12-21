# SPDX-License-Identifier: MIT
# One source, two plug-ins: Rings (instrument) and Rings FX (effect) (ResonatorPlugin.cpp, RESONATOR_EFFECT).
lab_add_plugin(Rings VERSION 0.2.0 SOURCES
    ResonatorEngine.cpp
    ResonatorPlugin.cpp
    LIBS mi_rings)
target_compile_definitions(Rings PRIVATE RESONATOR_EFFECT=0)

lab_add_plugin(RingsFX VERSION 0.2.0 SOURCES
    ResonatorEngine.cpp
    ResonatorPlugin.cpp
    LIBS mi_rings)
target_compile_definitions(RingsFX PRIVATE RESONATOR_EFFECT=1)

# Owner decision pending (NOTES.md, B2): extra gap between the strums of a chord, in 48 kHz samples.
set(RESONATOR_CHORD_SPACING "" CACHE STRING "Rings chord strum spacing in samples (empty: ResonatorConfig.h default, 0)")
if(NOT RESONATOR_CHORD_SPACING STREQUAL "")
    target_compile_definitions(Rings PRIVATE RESONATOR_CHORD_SPACING=${RESONATOR_CHORD_SPACING})
    target_compile_definitions(RingsFX PRIVATE RESONATOR_CHORD_SPACING=${RESONATOR_CHORD_SPACING})
endif()


lab_add_param_export(Rings SOURCES ExportParams.cpp SLUGS rings rings-fx)
