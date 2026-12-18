# SPDX-License-Identifier: MIT
# Copyright (c) 2026 inMusic NI GmbH

add_executable(common_tests
    common_tests.cpp
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/common/memorystream.cpp)
target_link_libraries(common_tests PRIVATE lab_dsp lab_vst)
add_test(NAME common_tests COMMAND common_tests)

# Added 2026-12-18: tests of common/mi and of the ParamTable extensions.
add_executable(mi_tests mi_tests.cpp)
target_link_libraries(mi_tests PRIVATE lab_mi lab_vst)
add_test(NAME mi_tests COMMAND mi_tests)
