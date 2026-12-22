# SPDX-License-Identifier: MIT
add_executable(mi_render mi_render.cpp)
target_link_libraries(mi_render PRIVATE mi_plaits mi_rings)
target_compile_features(mi_render PRIVATE cxx_std_17)
lab_target_warnings(mi_render)

# Clouds and Parasites, one source each way round: they use the same names inside (upstream/).
foreach(firmware clouds parasites)
    add_executable(${firmware}_render clouds_render.cpp)
    target_link_libraries(${firmware}_render PRIVATE mi_${firmware})
    target_compile_features(${firmware}_render PRIVATE cxx_std_17)
    lab_target_warnings(${firmware}_render)
endforeach()
