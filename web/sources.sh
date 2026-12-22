# What the web build compiles, in one place. Sourced by build.sh (POSIX sh).
# Every path is relative to the repo root. If plugins/ is reorganised, change this file only.

# Upstream Mutable Instruments code and SpeexDSP, unmodified (fetched by plugins/fetch_third_party.sh).
MI=plugins/third_party/eurorack
SPX=plugins/third_party/speexdsp

# The plug-ins' engine code (not the VST3 classes). Searched for headers in this order,
# after web/gen/ (which holds the web copy of ResonatorEngine.{h,cpp}).
# Headers of plugins/core are included by their path from plugins/core ("engine/RateAdapter.h").
ENGINE_INCLUDE_DIRS="plugins/plugins/resonator plugins/plugins/pvoice plugins/plugins/beads plugins/core"

# The folder web/tools/make_gen.py reads ResonatorEngine.{h,cpp} from.
RESONATOR_ENGINE_DIR=plugins/plugins/resonator

# web/src/web_pvoice.cpp #includes PVoiceEngine.cpp from the include dirs above, so it is not listed.

# Upstream .cc files, relative to $MI. "plaits/dsp/" means every .cc under it.
MI_SOURCES="
stmlib/dsp/units.cc
stmlib/dsp/atan.cc
stmlib/utils/random.cc
plaits/dsp/
plaits/resources.cc
rings/dsp/fm_voice.cc
rings/dsp/part.cc
rings/dsp/resonator.cc
rings/dsp/string.cc
rings/dsp/string_synth_part.cc
rings/resources.cc
marbles/random/lag_processor.cc
marbles/resources.cc
"

# Beans and Beans FX: their engine, and upstream Beads. Compiled apart from the rest, as in
# plugins/upstream/CMakeLists.txt (mi_beads): BEADS_SHIM comes first on the include path and has Beads' own
# random generator. web/src/web_beads.cpp calls them.
BEADS_ENGINE_SOURCES="plugins/plugins/beads/BeadsCore.cpp plugins/plugins/beads/BeadsEngine.cpp"
BEADS_SHIM=plugins/upstream/beads_shim
BEADS_MI_SOURCES="
beads/dsp/delay_clock.cc
beads/dsp/delay_controller.cc
beads/dsp/mu_law.cc
beads/dsp/processor.cc
beads/dsp/synth.cc
beads/dsp/trigger_generator.cc
beads/gain_control.cc
beads/resources.cc
"

# Clowns: its engine folder, Mutable's Clouds (relative to $MI) and Parasites, whose files have the same
# names and are compiled with their namespace renamed, as plugins/upstream/CMakeLists.txt does.
CLOWNS_ENGINE_DIR=plugins/plugins/clowns
CLOUDS_SHIM=plugins/upstream/shim          # the Stretch fix: found before $MI
PARASITES=plugins/third_party/parasites
CLOUDS_SOURCES="
clouds/dsp/correlator.cc
clouds/dsp/granular_processor.cc
clouds/dsp/mu_law.cc
clouds/dsp/pvoc/frame_transformation.cc
clouds/dsp/pvoc/phase_vocoder.cc
clouds/dsp/pvoc/stft.cc
clouds/resources.cc
"
