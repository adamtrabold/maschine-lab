# SPDX-License-Identifier: MIT
add_executable(mi_render mi_render.cpp)
target_link_libraries(mi_render PRIVATE mi_plaits mi_rings)
target_compile_features(mi_render PRIVATE cxx_std_17)
lab_target_warnings(mi_render)
