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

# Spec v1.4 "Page-1 fallback" (option LAB_PAGE1_PATCH, defined in plugins/pvoice/CMakeLists.txt).
if(LAB_PAGE1_PATCH)
    target_compile_definitions(Rings PRIVATE LAB_PAGE1_PATCH=1)
    target_compile_definitions(RingsFX PRIVATE LAB_PAGE1_PATCH=1)
endif()
