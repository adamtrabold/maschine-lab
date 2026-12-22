# SPDX-License-Identifier: MIT
#
# The Beads spike's programs. They share beads_spike.h and beads_guard.h.
foreach(tool
        beads_render    # reference renderer: WAV in, WAV out, as the firmware runs it
        beads_probe     # checks of single facts for design/beads/tech.md
        beads_guards)   # the delay-mode crashes, with and without the guards
    add_executable(${tool} ${tool}.cpp)
    target_link_libraries(${tool} PRIVATE mi_beads)
    target_compile_features(${tool} PRIVATE cxx_std_17)
    lab_target_warnings(${tool})
endforeach()
target_link_libraries(beads_probe PRIVATE lab::engine)
