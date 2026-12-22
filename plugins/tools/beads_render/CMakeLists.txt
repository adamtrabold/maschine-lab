# SPDX-License-Identifier: MIT
add_executable(beads_render beads_render.cpp)
target_link_libraries(beads_render PRIVATE mi_beads)
target_compile_features(beads_render PRIVATE cxx_std_17)
lab_target_warnings(beads_render)

# Checks of single facts for design/beads/tech.md (each prints what it measured).
add_executable(beads_probe beads_probe.cpp)
target_link_libraries(beads_probe PRIVATE mi_beads lab::engine)
target_compile_features(beads_probe PRIVATE cxx_std_17)
lab_target_warnings(beads_probe)
