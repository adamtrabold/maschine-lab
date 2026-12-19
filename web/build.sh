#!/bin/sh
# Builds site/mi.wasm from the snapshot of the plug-in engines + unmodified upstream DSP.
#   ./build.sh            (needs python3 -m ziglang, 0.17.1 used)
set -eu
W=$(cd "$(dirname "$0")" && pwd)
B=/home/claude/mplus/build/third_party          # upstream, read-only
MI=$B/eurorack; SPX=$B/speexdsp
S=$W/snapshot
O=$W/out; mkdir -p "$O" "$W/site"
python3 -I "$W/tools/make_gen.py" "$W"
ZIG="python3 -m ziglang"
T="-target wasm32-wasi"
# Same flags as the plug-ins' upstream build (-DTEST -O2, no fast-math). wasm has no FMA and no
# x87, so float arithmetic follows the source as on x86-64-v2.
# JON_CHORDS: the 17-chord table (spec v1.4), as the plug-ins' mi_plaits (PUBLIC definition).
CF="-O2 -fno-fast-math -DTEST -DJON_CHORDS -w -ffunction-sections -fdata-sections"
INC="-I$W/gen -I$S/plugins/resonator -I$S/plugins/pvoice -I$S/mi -I$MI -I$SPX/include/speex"
objs=""
cc() {   # lang src obj extra
    o="$O/$3.o"
    if [ ! -f "$o" ] || [ "$2" -nt "$o" ]; then $ZIG $1 $T $CF $INC $4 -c "$2" -o "$o"; fi
    objs="$objs $o"
}
i=0
for f in $MI/stmlib/dsp/units.cc $MI/stmlib/utils/random.cc $(find $MI/plaits/dsp -name "*.cc" | sort) $MI/plaits/resources.cc \
         $MI/rings/dsp/fm_voice.cc $MI/rings/dsp/part.cc $MI/rings/dsp/resonator.cc $MI/rings/dsp/string.cc \
         $MI/rings/dsp/string_synth_part.cc $MI/rings/resources.cc $MI/marbles/random/lag_processor.cc $MI/marbles/resources.cc; do
    i=$((i+1)); (cc "c++ -std=c++17 -fno-exceptions -fno-rtti" "$f" "u-$(echo "$f" | sed "s|$MI/||; s|/|_|g; s|\.cc$||")" "" || touch "$O/FAILED") &
done
wait
[ ! -f "$O/FAILED" ] || { rm -f "$O/FAILED"; echo "upstream compile failed"; exit 1; }
# re-collect (subshell lost objs)
objs=$(ls "$O"/u*.o | tr '\n' ' ')
$ZIG cc $T -O2 -w -DOUTSIDE_SPEEX -DRANDOM_PREFIX=lab -DFLOATING_POINT -DEXPORT= -I$SPX/include/speex -c $SPX/libspeexdsp/resample.c -o "$O/resample.o"
P="c++ -DJON_CHORDS -DOUTSIDE_SPEEX -DRANDOM_PREFIX=lab -DFLOATING_POINT -std=c++17 -fno-exceptions -fno-rtti -O2 -fno-fast-math -DTEST -Wall -Wno-unused"
$ZIG $P $T $INC -c "$W/src/web_pvoice.cpp" -o "$O/PVoiceEngine.o"   # = PVoiceEngine.cpp + webFlushDenormals
$ZIG $P $T $INC -c "$W/gen/ResonatorEngine.cpp" -o "$O/ResonatorEngine.o"
$ZIG $P $T $INC -c "$W/src/web_glue.cpp" -o "$O/web_glue.o"
$ZIG c++ $T -O2 -mexec-model=reactor -Wl,--gc-sections -s -fno-exceptions \
     $objs "$O/resample.o" "$O/PVoiceEngine.o" "$O/ResonatorEngine.o" "$O/web_glue.o" -o "$W/site/mi.wasm"
ls -l "$W/site/mi.wasm"
