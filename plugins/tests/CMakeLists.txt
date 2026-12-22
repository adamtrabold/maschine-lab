# SPDX-License-Identifier: MIT
# Copyright (c) 2026 inMusic NI GmbH
# Modified 2026-12-18: mi_tests added. Modified 2026-12-21: lab:: targets from core/ (common_tests
# links lab::vst for the state format); warnings on (lab_target_warnings).

add_executable(common_tests
    common_tests.cpp
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/common/memorystream.cpp)
target_link_libraries(common_tests PRIVATE lab::dsp lab::vst)
set_source_files_properties(${vst3sdk_SOURCE_DIR}/public.sdk/source/common/memorystream.cpp PROPERTIES COMPILE_OPTIONS -w)
lab_target_warnings(common_tests)
add_test(NAME common_tests COMMAND common_tests)

# Added 2026-12-18: tests of core/engine and of the ParamTable extensions. No VST3 (2026-12-21).
add_executable(mi_tests mi_tests.cpp)
target_link_libraries(mi_tests PRIVATE lab::engine lab::params)
lab_target_warnings(mi_tests)
add_test(NAME mi_tests COMMAND mi_tests)

# Clowns: the engine (plugins/clowns) without VST3.
add_executable(clowns_tests clowns_tests.cpp ${PROJECT_SOURCE_DIR}/plugins/clowns/ClownsEngine.cpp)
target_include_directories(clowns_tests PRIVATE ${PROJECT_SOURCE_DIR}/plugins/clowns)
target_link_libraries(clowns_tests PRIVATE clowns_clouds clowns_parasites lab::engine lab::params)
lab_target_warnings(clowns_tests)
add_test(NAME clowns_tests COMMAND clowns_tests)
