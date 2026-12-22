# SPDX-License-Identifier: MIT
#
# Plates and Frings: Mutable Instruments' Plaits and Rings (unmodified upstream DSP) as VST3 plug-ins for Maschine+.
# Built on NI's Maschine+ SDK example project (cmake/, core/dsp, core/vst, tools/vst3render: MIT, inMusic NI
# GmbH), with the Mutable code compiled from third_party/eurorack. See NOTES.md and LICENSES.md.

cmake_minimum_required(VERSION 3.25)
project(MutableForMaschinePlus VERSION 0.1.0 LANGUAGES C CXX)

option(LAB_BUILD_TOOLS "Build the offline render host and the upstream render harness" ON)
option(LAB_BUILD_TESTS "Build the tests" ON)
# Spec v1.4 "Page-1 fallback": every plug-in gets a Patch knob in slot 8 (cmake -DLAB_PAGE1_PATCH=ON),
# for a device that shows only the first knob page. Applied by lab_add_plugin.
option(LAB_PAGE1_PATCH "Page-1 fallback: a Patch knob in slot 8 (spec v1.4)" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(LAB_CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/core)
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(TargetLauncher)
include(LabWarnings)
include(Vst3Sdk)
include(AddPlugin)

# Before the plug-in folders: lab_add_param_export adds a test to each.
if(LAB_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(upstream)
add_subdirectory(core)
add_subdirectory(plugins/pvoice)
add_subdirectory(plugins/resonator)
add_subdirectory(plugins/beads)
add_subdirectory(plugins/clowns)

if(LAB_BUILD_TOOLS)
    add_subdirectory(tools/vst3render)
    add_subdirectory(tools/mi_render)
    add_subdirectory(tools/beads_render)
endif()
if(LAB_BUILD_TESTS)
    add_subdirectory(tests)
endif()
