#!/bin/sh
# Builds site/mi.wasm (the page's audio engines) from this repo's own sources.
#
#   web/build.sh           -> site/mi.wasm           (stripped; the file the page loads)
#                             and site/param-tables.js (the knob tables, from plugins/tests/param_tables/)
#   web/build.sh --prof    -> web/out/mi-prof.wasm   (same build, symbols kept, for profiling)
#
# Needs: zig 0.17.1 as a Python package (pip install ziglang==0.17.1), and the upstream code in
# plugins/third_party/ (plugins/fetch_third_party.sh). Works from any folder.
# What gets compiled is listed in web/sources.sh. Objects go to web/out/ (not committed).
set -eu
export LC_ALL=C                  # file lists and globs in the same order everywhere

WEB=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$WEB/.." && pwd)
cd "$ROOT"                       # paths in sources.sh are relative to the repo root
. "$WEB/sources.sh"

PROF=0
case "${1:-}" in
    "") ;;
    --prof) PROF=1 ;;
    *) echo "usage: web/build.sh [--prof]" >&2; exit 2 ;;
esac

ZIG="python3 -m ziglang"
want=0.17.1
have=$($ZIG version 2>/dev/null) || { echo "build.sh: zig not found (pip install ziglang==$want)" >&2; exit 1; }
[ "$have" = "$want" ] || { echo "build.sh: zig $have found, $want needed (other versions give a different mi.wasm)" >&2; exit 1; }
[ -d "$MI/plaits" ] && [ -d "$SPX/libspeexdsp" ] && [ -d "$PARASITES/clouds" ] || {
    echo "build.sh: upstream code missing in plugins/third_party/ (run plugins/fetch_third_party.sh)" >&2; exit 1; }

# site/param-tables.js: the plug-ins' parameter tables for the page and its worklet, from the
# committed exported tables (plugins/tests/param_tables/, checked against the plug-ins by ctest).
python3 -I "$WEB/tools/make_param_tables.py"

# A clean build every time: a full build takes well under a minute, and a stale object can't slip in.
O=$WEB/out/obj
rm -rf "$O" && mkdir -p "$O"

# web/gen/ResonatorEngine.{h,cpp}: the plug-in's engine plus the web's read-only accessors and
# denormal guard (exact difference written to web/gen/ResonatorEngine.diff).
python3 -I "$WEB/tools/make_gen.py" "$RESONATOR_ENGINE_DIR" "$WEB/gen"

T="-target wasm32-wasi"
# Same flags as the plug-ins' upstream build (-DTEST -O2, no fast-math). wasm has no FMA and no
# x87, so float arithmetic follows the source as on x86-64-v2.
# JON_CHORDS: the 17-chord table (spec v1.4), as the plug-ins' mi_plaits (PUBLIC definition).
CF="-O2 -fno-fast-math -DTEST -DJON_CHORDS -w -ffunction-sections -fdata-sections"
# The include flags are the positional parameters ("$@"), so a repo path with spaces stays whole.
set -- "-I$WEB/gen"
for d in $ENGINE_INCLUDE_DIRS; do set -- "$@" "-I$ROOT/$d"; done
set -- "$@" "-I$ROOT/$MI" "-I$ROOT/$SPX/include/speex"

# Upstream: one object per file, compiled in parallel. Object name = path with / -> _ .
files=""
for s in $MI_SOURCES; do
    case "$s" in
        */) files="$files $(cd "$MI" && find "$s" -name '*.cc' | LC_ALL=C sort)" ;;
        *)  files="$files $s" ;;
    esac
done
for f in $files; do
    obj="$O/u-$(echo "${f%.cc}" | sed 's|/|_|g').o"
    ( $ZIG c++ -std=c++17 -fno-exceptions -fno-rtti $T $CF "$@" -c "$ROOT/$MI/$f" -o "$obj" \
        || { echo "build.sh: failed: $MI/$f" >&2; touch "$O/FAILED"; } ) &
done
wait
[ ! -f "$O/FAILED" ] || { echo "build.sh: upstream compile failed" >&2; exit 1; }

$ZIG cc $T -O2 -w -DOUTSIDE_SPEEX -DRANDOM_PREFIX=lab -DFLOATING_POINT -DEXPORT= -I"$ROOT/$SPX/include/speex" \
    -c "$ROOT/$SPX/libspeexdsp/resample.c" -o "$O/resample.o"

# The web's own code and the plug-ins' engines.
P="c++ -DJON_CHORDS -DOUTSIDE_SPEEX -DRANDOM_PREFIX=lab -DFLOATING_POINT -std=c++17 -fno-exceptions -fno-rtti -O2 -fno-fast-math -DTEST -Wall -Wno-unused"
$ZIG $P $T "$@" -c "$WEB/src/web_pvoice.cpp" -o "$O/PVoiceEngine.o"   # = PVoiceEngine.cpp + webFlushDenormals
$ZIG $P $T "$@" -c "$WEB/gen/ResonatorEngine.cpp" -o "$O/ResonatorEngine.o"
$ZIG $P $T "$@" -c "$WEB/src/web_glue.cpp" -o "$O/web_glue.o"

# Beans and Beans FX. The plug-in's C++20 flags. -DRandom: in the plug-ins the shim's random generator and
# stmlib's are in different files; here they'd share a name in one .wasm, so Beads' gets its own.
for f in $BEADS_MI_SOURCES; do
    obj="$O/b-$(echo "${f%.cc}" | sed 's|/|_|g').o"
    ( $ZIG c++ -std=c++17 -fno-exceptions -fno-rtti $T $CF -DRandom=BeansRandom "-I$ROOT/$BEADS_SHIM" "$@" \
        -include "$ROOT/$BEADS_SHIM/quiet_test_build.h" -c "$ROOT/$MI/$f" -o "$obj" \
        || { echo "build.sh: failed: $MI/$f" >&2; touch "$O/FAILED"; } ) &
done
wait
for f in $BEADS_ENGINE_SOURCES web/src/web_beads.cpp; do
    obj="$O/b-$(basename "${f%.cpp}").o"
    $ZIG $P -std=c++20 -fno-math-errno -Wno-vla-cxx-extension $T -DRandom=BeansRandom "-I$ROOT/$BEADS_SHIM" "$@" -c "$ROOT/$f" -o "$obj"
done
[ ! -f "$O/FAILED" ] || { echo "build.sh: Beans compile failed" >&2; exit 1; }

# Clowns: upstream's Clouds and Parasites, each with the plug-in's ClownsFirmware.cpp, then the engine.
CL="-std=c++17 -fno-exceptions -fno-rtti $T $CF"
for fw in clouds parasites; do
    case $fw in
        clouds) root=$MI; first=$CLOUDS_SHIM; def="-DCLOWNS_PARASITES=0" ;;
        *) root=$PARASITES; first=$PARASITES; def="-DCLOWNS_PARASITES=1 -Dclouds=clouds_parasites -Wno-narrowing" ;;
    esac
    for f in $CLOUDS_SOURCES; do
        $ZIG c++ $CL $def "-I$ROOT/$first" "-I$ROOT/$MI" -c "$ROOT/$root/$f" -o "$O/c-$fw-$(echo "${f%.cc}" | sed 's|/|_|g').o" || touch "$O/FAILED" &
    done
    $ZIG c++ $CL $def "-I$ROOT/$first" "-I$ROOT/$MI" "-I$ROOT/$CLOWNS_ENGINE_DIR" -c "$ROOT/$CLOWNS_ENGINE_DIR/ClownsFirmware.cpp" \
        -o "$O/c-$fw-firmware.o" || touch "$O/FAILED" &
done
wait
[ ! -f "$O/FAILED" ] || { echo "build.sh: Clowns compile failed" >&2; exit 1; }
$ZIG $P $T "$@" "-I$ROOT/$CLOWNS_ENGINE_DIR" -c "$ROOT/$CLOWNS_ENGINE_DIR/ClownsEngine.cpp" -o "$O/c-engine.o"
$ZIG $P $T "$@" "-I$ROOT/$CLOWNS_ENGINE_DIR" -c "$WEB/src/web_clowns.cpp" -o "$O/c-glue.o"

if [ "$PROF" = 1 ]; then strip=""; out=$WEB/out/mi-prof.wasm
else strip="-s"; out=$ROOT/site/mi.wasm; fi
$ZIG c++ $T -O2 -mexec-model=reactor -Wl,--gc-sections $strip -fno-exceptions \
    "$O"/u-*.o "$O"/b-*.o "$O/resample.o" "$O/PVoiceEngine.o" "$O/ResonatorEngine.o" "$O/web_glue.o" "$O"/c-*.o -o "$out"
echo "built ${out#$ROOT/} ($(wc -c < "$out") bytes)"
