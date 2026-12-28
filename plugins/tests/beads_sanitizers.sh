#!/bin/sh
# SPDX-License-Identifier: MIT
# Beans and Beans FX under the address, undefined-behaviour and thread checkers (archive/design/beads/spec.md, checks
# 14, 15, 17). Builds them with the machine's own g++ into out/asan and out/tsan, then runs beads_tests.
#   tests/beads_sanitizers.sh [quick]
# One known report is let through: Marbles' LagProcessor, which every plug-in uses for the Random LFO,
# reads one value past its curve when a phase rounds to 1.0, and multiplies it by 0 (docs/BACKLOG.md 87).
set -eu
cd "$(dirname "$0")/.."
quick=${1:-}
log=$(mktemp)
build() {   # name, flags
    cmake -S . -B "out/$1" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
        -DCMAKE_C_FLAGS="$2" -DCMAKE_CXX_FLAGS="$2" -DLAB_RUN_TARGET_TOOLS=OFF >/dev/null
    cmake --build "out/$1" --target beads_tests >"out/$1/build.log" 2>&1 || { tail -30 "out/$1/build.log"; exit 1; }
}
run() {   # name, further arguments
    name=$1; shift
    v=out/$name/VST3/RelWithDebInfo
    "out/$name/bin/RelWithDebInfo/beads_tests" "$v/Beans.vst3" "$v/BeansFX.vst3" "$@" >"$log" 2>&1 || echo "beads_tests: exit status $?"
    grep -E "^(FAIL|[0-9]+ of)" "$log" || { tail -40 "$log"; exit 1; }
    # The place of each report: the first two lines of its stack (the innermost function is often inlined).
    awk '/^ +#0 /{top=$0; getline; print top " " $0} /runtime error|WARNING: ThreadSanitizer/' "$log" | grep -v "marbles::LagProcessor" | sort | uniq -c >"$log.places" || true
    if [ -s "$log.places" ]; then cat "$log.places"; echo "$name: REPORTS (see $log)"; exit 1; fi
    echo "$name: no report ($(grep -c "marbles::LagProcessor" "$log" || true) lines about the known one)"
}
build asan "-fsanitize=address,undefined -fsanitize-recover=address,undefined"
ASAN_OPTIONS=halt_on_error=0:detect_leaks=1 run asan $quick
build tsan "-fsanitize=thread"
run tsan quick 14
run tsan quick 21
rm -f "$log" "$log.places"
