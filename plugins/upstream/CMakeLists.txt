# SPDX-License-Identifier: MIT
#
# Mutable Instruments DSP, compiled from the unmodified upstream checkout in third_party/eurorack
# (commit pinned in LICENSES.md). Nothing here edits or copies upstream files.
#
# Upstream builds its desktop test drivers with -DTEST -O2 (plaits/test/makefile,
# rings/test/makefile). TEST selects the portable C++ in stmlib instead of ARM assembly, and makes
# plaits/user_data.h report "no user data" instead of reading the STM32's flash. Same here.
#
# The firmware is built without -ffast-math, so are these. x86-64-v2 has no FMA, so the
# compiler cannot fuse multiply-adds either: the float arithmetic follows the source.

set(MI_ROOT ${CMAKE_SOURCE_DIR}/third_party/eurorack)

function(mi_dsp_library name)
    add_library(${name} STATIC ${ARGN})
    target_include_directories(${name} SYSTEM PUBLIC ${MI_ROOT})
    target_compile_definitions(${name} PUBLIC TEST)
    # Sections per function/table, so the plug-ins' --gc-sections drops the tables they never use.
    target_compile_options(${name} PRIVATE -O2 -fno-fast-math -w -ffunction-sections -fdata-sections)
    set_target_properties(${name} PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_STANDARD 17)
endfunction()

# stmlib's lookup tables and random generator, shared by both (one copy per binary).
mi_dsp_library(mi_stmlib
    ${MI_ROOT}/stmlib/dsp/units.cc
    ${MI_ROOT}/stmlib/utils/random.cc)

file(GLOB_RECURSE PLAITS_DSP_SOURCES CONFIGURE_DEPENDS ${MI_ROOT}/plaits/dsp/*.cc)
mi_dsp_library(mi_plaits
    ${PLAITS_DSP_SOURCES}
    ${MI_ROOT}/plaits/resources.cc)
target_link_libraries(mi_plaits PUBLIC mi_stmlib)
# Spec v1.4: the 17-chord set (Jon Butler's chords) is always on. plaits/dsp/chords/chord_bank.h
# chooses its table with `#ifdef JON_CHORDS`; the macro is defined here for the whole Plaits build
# (every TU that includes chord_bank.h, directly or through voice.h, must agree: the table size is
# part of ChordBank). The upstream file itself is not edited.
target_compile_definitions(mi_plaits PUBLIC JON_CHORDS)

mi_dsp_library(mi_rings
    ${MI_ROOT}/rings/dsp/fm_voice.cc
    ${MI_ROOT}/rings/dsp/part.cc
    ${MI_ROOT}/rings/dsp/resonator.cc
    ${MI_ROOT}/rings/dsp/string.cc
    ${MI_ROOT}/rings/dsp/string_synth_part.cc
    ${MI_ROOT}/rings/resources.cc)
target_link_libraries(mi_rings PUBLIC mi_stmlib)

# Clouds (Clowns). TEST also makes clouds/drivers/debug_pin.h leave out its STM32 code, so the files
# compile as they are. shim/clouds/dsp/window.h (ours) is found before upstream's header of the same
# name and wraps it: Stretch is silent at the pinned commit without it (the file says why).
set(CLOUDS_DSP_SOURCES
    clouds/dsp/correlator.cc
    clouds/dsp/granular_processor.cc
    clouds/dsp/mu_law.cc
    clouds/dsp/pvoc/frame_transformation.cc
    clouds/dsp/pvoc/phase_vocoder.cc
    clouds/dsp/pvoc/stft.cc
    clouds/resources.cc)
target_sources(mi_stmlib PRIVATE ${MI_ROOT}/stmlib/dsp/atan.cc)   # the phase tables of Spectral
list(TRANSFORM CLOUDS_DSP_SOURCES PREPEND ${MI_ROOT}/ OUTPUT_VARIABLE clouds_files)
mi_dsp_library(mi_clouds ${clouds_files})
target_include_directories(mi_clouds SYSTEM BEFORE PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/shim)
target_link_libraries(mi_clouds PUBLIC mi_stmlib)

# Parasites, Matthias Puech's Clouds firmware: the same files, edited by him, with the same names.
# `clouds=clouds_parasites` renames its namespace (nothing else: include paths are strings), so both
# fit in one binary. Its folder has no stmlib of its own; it takes eurorack's. A target that links
# mi_parasites sees Parasites' headers as "clouds/..." and must not also link mi_clouds.
set(PARASITES_ROOT ${CMAKE_SOURCE_DIR}/third_party/parasites)
list(TRANSFORM CLOUDS_DSP_SOURCES PREPEND ${PARASITES_ROOT}/ OUTPUT_VARIABLE parasites_files)
mi_dsp_library(mi_parasites ${parasites_files})
target_include_directories(mi_parasites SYSTEM BEFORE PUBLIC ${PARASITES_ROOT})
target_compile_definitions(mi_parasites PUBLIC clouds=clouds_parasites)
target_compile_options(mi_parasites PRIVATE -Wno-narrowing)   # `0.0f` for a bool, fine for the firmware's compiler
target_link_libraries(mi_parasites PUBLIC mi_stmlib)

# Marbles' lag processor (the shape of Wander, spec v1.1): marbles/random/lag_processor.cc and the
# table it reads (lut_raised_cosine in marbles/resources.cc).
mi_dsp_library(mi_marbles
    ${MI_ROOT}/marbles/random/lag_processor.cc
    ${MI_ROOT}/marbles/resources.cc)
target_link_libraries(mi_marbles PUBLIC mi_stmlib)

# Beads (spike, 2026-12-21): the granular processor and its wavetable synth, plus the firmware's input
# gain stage (gain_control.cc, not in dsp/ but part of the sound). beads_shim/ stands in for the one
# driver header that file includes, silences a debug print and gives each thread its own random state; see
# the comments there.
mi_dsp_library(mi_beads
    ${MI_ROOT}/beads/dsp/delay_clock.cc
    ${MI_ROOT}/beads/dsp/delay_controller.cc
    ${MI_ROOT}/beads/dsp/mu_law.cc
    ${MI_ROOT}/beads/dsp/processor.cc
    ${MI_ROOT}/beads/dsp/synth.cc
    ${MI_ROOT}/beads/dsp/trigger_generator.cc
    ${MI_ROOT}/beads/gain_control.cc
    ${MI_ROOT}/beads/resources.cc)
target_include_directories(mi_beads BEFORE PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/beads_shim)
target_compile_options(mi_beads PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/beads_shim/quiet_test_build.h)
target_link_libraries(mi_beads PUBLIC mi_stmlib)

# The sample-rate converter between the DSP's fixed 48 kHz and the host's rate:
# the resampler of SpeexDSP (BSD-3-Clause), single-precision float, SSE inner loops (no AVX).
set(SPEEX_ROOT ${CMAKE_SOURCE_DIR}/third_party/speexdsp)
add_library(lab_speex_resampler STATIC ${SPEEX_ROOT}/libspeexdsp/resample.c)
target_include_directories(lab_speex_resampler PUBLIC ${SPEEX_ROOT}/include/speex)
target_compile_definitions(lab_speex_resampler PUBLIC OUTSIDE_SPEEX RANDOM_PREFIX=lab FLOATING_POINT
    PRIVATE USE_SSE EXPORT=)
target_compile_options(lab_speex_resampler PRIVATE -O2 -w)
set_target_properties(lab_speex_resampler PROPERTIES POSITION_INDEPENDENT_CODE ON)
