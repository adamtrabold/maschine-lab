# SPDX-License-Identifier: MIT
#
# lab_target_warnings(<target>...)
#
# The compiler warnings every target of this repository builds with (-Wall -Wextra), in one place.
# lab_add_plugin, lab_add_param_export, the core libraries and the tests call it; a new target of
# our own should too. Not for upstream code (upstream/, third_party/) or NI's tools, which are
# compiled as they come.
function(lab_target_warnings)
    foreach(target IN LISTS ARGN)
        get_target_property(type ${target} TYPE)
        if(type STREQUAL "INTERFACE_LIBRARY")
            message(FATAL_ERROR "lab_target_warnings(${target}): an INTERFACE library has no sources of its own")
        endif()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endforeach()
endfunction()
