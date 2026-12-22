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
