# SPDX-License-Identifier: MIT
# One source, two plug-ins: Beads (instrument) and Beads FX (effect) (BeadsPlugin.cpp, BEADS_EFFECT).
# The engine is a library of its own so that the tests and tools can use it without the VST3 SDK.
add_library(beads_engine STATIC BeadsCore.cpp BeadsEngine.cpp)
target_include_directories(beads_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(beads_engine PUBLIC mi_beads lab::engine)
target_compile_features(beads_engine PUBLIC cxx_std_20)
target_compile_options(beads_engine PRIVATE -fno-math-errno)
set_target_properties(beads_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
lab_target_warnings(beads_engine)

lab_add_plugin(Beads VERSION 0.1.0 SOURCES BeadsPlugin.cpp LIBS beads_engine)
target_compile_definitions(Beads PRIVATE BEADS_EFFECT=0)

lab_add_plugin(BeadsFX VERSION 0.1.0 SOURCES BeadsPlugin.cpp LIBS beads_engine)
target_compile_definitions(BeadsFX PRIVATE BEADS_EFFECT=1)

lab_add_param_export(Beads SOURCES ExportParams.cpp SLUGS beads beads-fx)
