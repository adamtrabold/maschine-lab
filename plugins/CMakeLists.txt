# SPDX-License-Identifier: MIT
#
# Plaits and Rings (Mutable Instruments, unmodified upstream DSP) as VST3 plug-ins for Maschine+.
# Built on NI's Maschine+ SDK example project (cmake/, common/, tools/vst3render: MIT, inMusic NI
# GmbH), with the Mutable code compiled from third_party/eurorack. See NOTES.md and LICENSES.md.

cmake_minimum_required(VERSION 3.25)
project(MutableForMaschinePlus VERSION 0.1.0 LANGUAGES C CXX)

option(LAB_BUILD_TOOLS "Build the offline render host and the upstream render harness" ON)
option(LAB_BUILD_TESTS "Build the tests" ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(LAB_COMMON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/common)
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(TargetLauncher)
include(Vst3Sdk)
include(AddPlugin)

add_subdirectory(upstream)
add_subdirectory(common)
add_subdirectory(plugins/pvoice)
add_subdirectory(plugins/resonator)

if(LAB_BUILD_TOOLS)
    add_subdirectory(tools/vst3render)
    add_subdirectory(tools/mi_render)
endif()
if(LAB_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
