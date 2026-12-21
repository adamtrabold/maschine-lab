# SPDX-License-Identifier: MIT
# Copyright (c) 2026 inMusic NI GmbH
# Modified 2026-12-18 for the Plaits/Rings ports:
#  - every plug-in gets core/vst/DsoFinalize.cpp and exports only the three VST3 entry points
#    (core/vst/exports.map), so its statically linked C++ runtime stays private to it;
#  - extra libraries per plug-in (LIBS).
# Modified 2026-12-21: the shared core moved to core/ (lab::dsp, lab::params, lab::engine, lab::vst);
#  LAB_PAGE1_PATCH applies to every plug-in here; lab_add_param_export (STRUCTURE.md).
# Modified 2026-12-21: warnings from lab_target_warnings (LabWarnings.cmake), also on the export
#  programs.

# lab_add_plugin(<target> VERSION <x.y.z> SOURCES <source>... [LIBS <lib>...])
#
# Adds a VST3 plug-in that uses the common libraries. The result is the bundle
# <build dir>/VST3/<config>/<target>.vst3.
#
# Unless LAB_RUN_TARGET_TOOLS is OFF, two programs of the SDK run on the bundle after each build.
# moduleinfotool writes Contents/Resources/moduleinfo.json, from which a host can list the
# plug-in's classes without loading it. The validator then runs its tests, and a failed test
# fails the build.
#
# The source code gets the version as the string macro LAB_PLUGIN_VERSION.
function(lab_add_plugin target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "VERSION" "SOURCES;LIBS")
    if(NOT arg_VERSION)
        message(FATAL_ERROR "lab_add_plugin(${target}): VERSION is missing")
    endif()

    smtg_add_vst3plugin(${target} ${arg_SOURCES} ${arg_UNPARSED_ARGUMENTS} ${LAB_CORE_DIR}/vst/DsoFinalize.cpp)
    target_link_libraries(${target} PRIVATE lab::dsp lab::vst lab::engine ${arg_LIBS})
    target_compile_definitions(${target} PRIVATE LAB_PLUGIN_VERSION="${arg_VERSION}")
    if(LAB_PAGE1_PATCH)
        target_compile_definitions(${target} PRIVATE LAB_PAGE1_PATCH=1)
    endif()
    lab_target_warnings(${target})
    target_compile_options(${target} PRIVATE
        # Lets the compiler inline sqrt, exp and the like: nothing here reads errno after them.
        -fno-math-errno)
    target_link_options(${target} PRIVATE
        "-Wl,--version-script=${LAB_CORE_DIR}/vst/exports.map"
        # Every reference inside the plug-in binds to its own definition, never to a symbol of
        # the host process with the same name (the host has its own libstdc++).
        "-Wl,-Bsymbolic"
        "-Wl,--no-undefined"
        # Drop the upstream lookup tables a plug-in never references.
        "-Wl,--gc-sections")
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${LAB_CORE_DIR}/vst/exports.map)

    if(LAB_RUN_TARGET_TOOLS)
        get_target_property(bundle ${target} SMTG_PLUGIN_PACKAGE_PATH)
        add_dependencies(${target} moduleinfotool validator)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND moduleinfotool -create -version ${arg_VERSION} -path "${bundle}"
                    -output "${bundle}/Contents/Resources/moduleinfo.json"
            COMMAND validator "${bundle}"
            VERBATIM)
    endif()
endfunction()

# lab_add_param_export(<name> SOURCES <source>... SLUGS <slug>...)
#
# Builds <name>_params, a program that writes the parameter tables of a plug-in folder as JSON
# (core/params/ParamExport.h), one file per PluginInfo slug. Unless LAB_RUN_TARGET_TOOLS is OFF,
# the build runs it into <build dir>/params/<slug>.json (what the web page can consume), and the
# test <name>_param_tables compares each file with the committed copy in
# tests/param_tables/ (tests/param_tables/page1/ in a LAB_PAGE1_PATCH build). If a table changes
# on purpose, copy the new file over the committed one in the same commit.
#
# The program is built without the VST3 SDK: a table that needs it does not compile here.
function(lab_add_param_export name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;SLUGS")
    add_executable(${name}_params ${arg_SOURCES})
    target_link_libraries(${name}_params PRIVATE lab::params lab::engine)
    lab_target_warnings(${name}_params)
    if(LAB_PAGE1_PATCH)
        target_compile_definitions(${name}_params PRIVATE LAB_PAGE1_PATCH=1)
        set(golden ${PROJECT_SOURCE_DIR}/tests/param_tables/page1)
    else()
        set(golden ${PROJECT_SOURCE_DIR}/tests/param_tables)
    endif()
    if(LAB_RUN_TARGET_TOOLS)
        set(outputs "")
        foreach(slug IN LISTS arg_SLUGS)
            list(APPEND outputs ${CMAKE_BINARY_DIR}/params/${slug}.json)
        endforeach()
        add_custom_command(OUTPUT ${outputs}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/params
            COMMAND ${name}_params ${CMAKE_BINARY_DIR}/params
            DEPENDS ${name}_params
            VERBATIM)
        add_custom_target(${name}_param_tables ALL DEPENDS ${outputs})
        if(LAB_BUILD_TESTS)
            add_test(NAME ${name}_param_tables COMMAND ${name}_params --check ${golden})
        endif()
    endif()
endfunction()
