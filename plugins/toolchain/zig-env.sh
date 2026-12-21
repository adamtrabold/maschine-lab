# Shared settings for the zig wrappers. Sourced, not executed.
ZIG="${ZIG:-$(python3 -c 'import ziglang,os;print(os.path.join(os.path.dirname(ziglang.__file__),"zig"))')}"
# zig must be exactly 0.17.1 (pip install ziglang==0.17.1), as in web/build.sh: another version
# builds different binaries, so the bit-identity checks and dist/ would not reproduce.
ZIG_WANT=0.17.1
[ "$("$ZIG" version 2>/dev/null)" = "$ZIG_WANT" ] || {
    echo "zig-env.sh: zig $ZIG_WANT needed, found '$("$ZIG" version 2>/dev/null)' at $ZIG (pip install ziglang==$ZIG_WANT)" >&2
    exit 1
}
# Maschine+ OS 2.4: x86-64 Linux, glibc 2.35, Intel Atom E3940 (Goldmont): SSE4.2, no AVX.
# x86_64_v2 = SSE3/SSSE3/SSE4.1/SSE4.2/POPCNT/CX16. No AVX, no FMA.
ZIG_TARGET="${ZIG_TARGET:-x86_64-linux-gnu.2.35}"
ZIG_CPU="${ZIG_CPU:-x86_64_v2}"
