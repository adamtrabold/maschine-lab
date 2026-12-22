# SPDX-License-Identifier: MIT
# The module's engine, twice from one file: Mutable's Clouds and Puech's Parasites. The headers and
# the renaming stay private to these two (ClownsFirmware.h).
foreach(firmware clouds parasites)
    add_library(clowns_${firmware} STATIC ClownsFirmware.cpp)
    target_link_libraries(clowns_${firmware} PRIVATE mi_${firmware})
    target_compile_features(clowns_${firmware} PRIVATE cxx_std_20)
    set_target_properties(clowns_${firmware} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_compile_options(clowns_${firmware} PRIVATE -fno-fast-math -ffunction-sections -fdata-sections)
    lab_target_warnings(clowns_${firmware})
endforeach()
target_compile_definitions(clowns_clouds PRIVATE CLOWNS_PARASITES=0)
target_compile_definitions(clowns_parasites PRIVATE CLOWNS_PARASITES=1)

# One source, two plug-ins: Clowns (instrument) and Clowns FX (effect) (ClownsPlugin.cpp, CLOWNS_EFFECT).
lab_add_plugin(Clowns VERSION 0.1.0 SOURCES ClownsEngine.cpp ClownsPlugin.cpp LIBS clowns_clouds clowns_parasites)
target_compile_definitions(Clowns PRIVATE CLOWNS_EFFECT=0)

lab_add_plugin(ClownsFX VERSION 0.1.0 SOURCES ClownsEngine.cpp ClownsPlugin.cpp LIBS clowns_clouds clowns_parasites)
target_compile_definitions(ClownsFX PRIVATE CLOWNS_EFFECT=1)

lab_add_param_export(Clowns SOURCES ExportParams.cpp SLUGS clowns clowns-fx)
target_link_libraries(Clowns_params PRIVATE clowns_clouds)   # the Pitch knob's curve
