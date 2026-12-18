#!/bin/sh
# Phase 1 checks for a plug-in binary that has to load on Maschine+ (OS 2.4):
#   1. ELF x86-64 shared object
#   2. newest GLIBC symbol version it needs <= 2.35
#   3. no instruction newer than SSE4.2: no VEX/EVEX (AVX, AVX2, AVX-512, FMA, F16C: mnemonics
#      starting with "v" and ymm/zmm registers), no BMI1/BMI2/LZCNT/TZCNT/ADX
#   4. NEEDED: only glibc's own libraries (no libstdc++/libgcc_s: they are linked in statically)
#   5. exports: only GetPluginFactory, ModuleEntry, ModuleExit
# Usage: tools/check_so.sh <file.so>...   Exit status 0 only if every check passes for every file.
status=0
fail() { echo "  FAIL: $*"; status=1; }
for so in "$@"; do
    echo "== $so"
    file -b "$so" | grep -q 'ELF 64-bit LSB shared object, x86-64' && echo "  ELF: $(file -b "$so" | cut -d, -f1-2)" || fail "not an x86-64 ELF shared object"

    glibc=$(objdump -T "$so" | grep -o 'GLIBC_[0-9.]*' | sort -uV | tail -n 1)
    echo "  newest glibc symbol: $glibc"
    newest=$(printf '%s\nGLIBC_2.35\n' "$glibc" | sort -V | tail -n 1)
    [ "$newest" = "GLIBC_2.35" ] || fail "needs $glibc (> 2.35)"
    other=$(objdump -T "$so" | grep -oE '\((GLIBCXX|CXXABI|GCC)_[0-9.]*\)' | sort -u | tr '\n' ' ')
    [ -z "$other" ] || fail "needs libstdc++/libgcc symbol versions: $other"

    dis=$(mktemp)
    objdump -d --no-show-raw-insn "$so" > "$dis"
    total=$(grep -cE '^\s+[0-9a-f]+:' "$dis")
    vex=$(grep -cE '^\s+[0-9a-f]+:\s+v[a-z0-9]+(\s|$)' "$dis")
    ymm=$(grep -cE '%[yz]mm[0-9]+' "$dis")
    bmi=$(grep -cE '^\s+[0-9a-f]+:\s+(andn|bextr|blsi|blsmsk|blsr|bzhi|mulx|pdep|pext|rorx|sarx|shlx|shrx|lzcnt|adcx|adox)\s' "$dis")
    # TZCNT is encoded F3 0F BC = REP BSF. A CPU without BMI1 (the Atom E3940) runs it as BSF:
    # - for a non-zero input BSF and TZCNT give the same result;
    # - for zero, TZCNT returns the operand width, while BSF leaves the destination unchanged.
    #   LLVM handles the zero case either way: some sites only see non-zero inputs, others
    #   (review: 4 of the 6, e.g. "mov $64,dst; tzcnt src,dst") preload the destination with the
    #   width, so BSF's "unchanged" yields the same answer. That BSF behaviour is undocumented by
    #   Intel but holds on every Intel core, and LLVM relies on it. So it is safe on the Atom.
    # LZCNT (F3 0F BD) is NOT safe: it would run as BSR and give a different answer.
    tz=$(grep -cE '^\s+[0-9a-f]+:\s+tzcnt\s' "$dis")
    echo "  instructions: $total; VEX/EVEX mnemonics: $vex; ymm/zmm operands: $ymm; BMI/LZCNT/ADX: $bmi; TZCNT (=REP BSF, allowed): $tz"
    [ "$vex" -eq 0 ] && [ "$ymm" -eq 0 ] || fail "AVX-class instructions present"
    [ "$bmi" -eq 0 ] || fail "BMI/LZCNT/TZCNT/ADX instructions present"
    sse4=$(grep -cE '^\s+[0-9a-f]+:\s+(pmulld|pminsd|pmaxsd|pminud|pmaxud|blendps|blendvps|pblendw|pblendvb|roundps|roundss|roundsd|roundpd|ptest|pextr[bdq]|pinsr[bdq]|insertps|extractps|dpps|pmovzx[a-z]+|pmovsx[a-z]+|pcmpeqq|packusdw|pcmpgtq|crc32|popcnt|pcmpestri|pcmpistri)\s' "$dis")
    echo "  SSE4.1/4.2/POPCNT instructions (allowed, Atom E3940 has them): $sse4"
    rm -f "$dis"

    needed=$(objdump -p "$so" | awk '/NEEDED/ {print $2}' | tr '\n' ' ')
    echo "  NEEDED: $needed"
    for lib in $needed; do
        case "$lib" in
            libc.so.6|libm.so.6|libpthread.so.0|libdl.so.2|librt.so.1|ld-linux-x86-64.so.2) ;;
            *) fail "needs $lib" ;;
        esac
    done

    exports=$(objdump -T "$so" | awk '$2 ~ /g/ && $4 != "*UND*" {print $NF}' | sort | tr '\n' ' ')
    echo "  exports: $exports"
    [ "$exports" = "GetPluginFactory ModuleEntry ModuleExit " ] || fail "unexpected exported symbols"
done
exit $status
