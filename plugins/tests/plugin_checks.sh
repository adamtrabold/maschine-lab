#!/bin/sh
# End-to-end checks of the built plug-ins (spec v1 parameter tables), run on the build machine.
#   tests/plugin_checks.sh [build dir] [page-1 build dir]
#     build dir         default out/maschine-plus
#     page-1 build dir  the LAB_PAGE1_PATCH=ON build, for check 17d; also LAB_PAGE1_BUILD=<dir>.
#                       Given (either way) and not built: that check fails. Not given: out/page1
#                       is checked if it is built, else 17d is skipped with a note.
# Needs python3 with numpy. Exit status 0 = all passed.
#
# Normalized parameter values used below (index = parameter ID, see the *Params.h tables):
#   Plates: 0 Engine (e/23), 1 Harmonics, 2 Timbre, 3 Morph, 4 Mode (Ping 0, Gate 1/3, Drone 2/3, ADSR 1),
#            5 Decay, 6 Timbre Env, 7 Morph Env, 8 LPG Colour, 9 Pitch Env, 10 Voices (Mono 0,
#            Legato .2, 2 .4, 4 .6, 6 .8, 8 1), 11 Velocity, 12 Pressure ((x+1)/2), 13 Out>Aux,
#            14 Tune ((st+12)/24), 15 Bend (st/24), 16 Glide (s)
#   Frings:   0 Model (m/11), 1 Structure (x/0.9995), 2 Brightness, 3 Damping, 4 Position,
#            5 Polyphony ((n-1)/3), 6 Velocity, 7 Pressure, 8 Vel Target (Strike 0, Bright .5,
#            Off 1), 9 Tune ((st+24)/48), 10 Bend
#   Frings FX: 0 Model (m/5), 1-4 as Frings, 5 Note ((n-12)/60), 6 Input ((dB+24)/48), 7 Mix,
#            8 Polyphony, 9 Fine, 10 Bend
#   Frings / Frings FX 16: Clip (Off 0, On 1)
#            Plates 17-21 / Frings 11-15 / Frings FX 11-15: Wander, W Clock (Tempo 0, Free .5,
#            Note 1), W Div (index/16; 1 bar = 3/16, 1/8 = 11/16), W Rate (log 0.02..20 Hz), W Steps
#   Spec v1.7: Plates 53 Spread ((s+1)/2; 13 is Out>Aux); Frings 44 Odd>Even, 45 Spread; Frings FX 45 Odd>Even,
#            46 Spread (page-1 build: Plates 54, Frings 45-46, Frings FX 46-47; tests/outputs_check.py)
#   Clowns, Clowns FX: named in tests/clowns_checks.py (FX: 0 Mode m/5; Quality q/6 at 13, Clowns q/3 at 11)
#   hidden:  65536 pitch bend, 65537 mod wheel (CC1), 65538 channel pressure
set -u
# Wander's random sequence is fixed in tests (Wander.h, wanderSeed), so every run is the same.
export LAB_TEST_WANDER_SEED=${LAB_TEST_WANDER_SEED:-12345}
here=$(cd "$(dirname "$0")/.." && pwd)
B=${1:-$here/out/maschine-plus}
P1B=${2:-${LAB_PAGE1_BUILD:-}}
R=$B/bin/Release/vst3render
M=$B/bin/Release/mi_render
V=$B/VST3/Release
TOOLS=$here/tools
T=$(mktemp -d)
status=0
fail() { echo "FAIL: $*"; status=1; }
py() { python3 -I "$@"; }
cmp_() { py "$TOOLS/compare.py" "$@"; }
n() { py -c "print($1)"; }
PV=$V/Plates.vst3; RR=$V/Frings.vst3; FX=$V/FringsFX.vst3; CL=$V/Clowns.vst3; CF=$V/ClownsFX.vst3
# Spec defaults that the harness has to be told (it starts from the module's own pot values).
PVDEF="--colour 0.5 --decay 0.5"
RRDEF="--structure 0.4 --brightness 0.5 --damping 0.6 --position 0.3 --clip --dc-block"
stat() {   # stat file start end -> "peak_dB rms_dB" of L+R
    py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import read_wav
r,x=read_wav('$1'); a=x[int($2*r):int($3*r)]; s=a[:,0]+a[:,1]
print('%.2f %.2f' % (20*np.log10(np.abs(a).max()+1e-12), 10*np.log10((s**2).mean()+1e-24)))"
}
gt() { py -c "import sys; sys.exit(0 if $1 > $2 else 1)"; }

py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import write_wav
for rate in (48000,44100):
    n=int(1.5*rate); x=np.zeros((n,2)); rng=np.random.default_rng(1)
    for t in (0.1,0.8):
        i=int(t*rate); L=int(0.005*rate); x[i:i+L,0]=rng.uniform(-0.5,0.5,L); x[i:i+L,1]=x[i:i+L,0]
    write_wav('$T/exc_%d.wav'%rate, rate, x)
"

echo "## 0. DSP state starts as zero bytes (review B1): perturbed heap and valgrind"
# A heap that hands out recycled, non-zero memory (as after a RESCAN on the device). Every render
# must finish (timeout = a hang) and equal the same render on a clean heap, bit for bit.
pert() {   # name, render args...
    name=$1; shift
    "$R" "$@" --out "$T/clean.wav" >/dev/null || { fail "$name (clean)"; return; }
    MALLOC_MMAP_THRESHOLD_=200000000 MALLOC_PERTURB_=165 timeout 120 "$R" "$@" --out "$T/pert.wav" >/dev/null
    rc=$?
    [ $rc -eq 0 ] || { fail "$name: perturbed heap exit $rc (124 = hang, 139 = crash)"; return; }
    cmp_ "$T/clean.wav" "$T/pert.wav" >/dev/null || fail "$name: perturbed heap changes the output"
}
for e in 0 2 7 8 14 15 16 21; do for mode in 0 0.3333333333 0.6666666667 1; do
    pert "Plates engine $e mode $mode" --rate 44100 --seconds 0.6 --plugin "$PV" --params "0=$(n $e/23),4=$mode,10=0.6" --notes "48:0:0.4:1,55:0.1:0.4:0.7"
done; done
for m in $(seq 0 11); do
    pert "Frings model $m" --rate 44100 --seconds 0.6 --plugin "$RR" --params "0=$(n $m/11),5=1" --notes "48:0:0.4:1,55:0:0.4:0.7,64:0.1:0.4:1"
done
for m in 0 1 2 3 4 5; do
    pert "Frings FX model $m" --rate 44100 --seconds 0.6 --in "$T/exc_44100.wav" --plugin "$FX" --params "0=$(n $m/5)"
done
for m in 0 1 2 3 4 5; do for q in 0 1 2 3; do
    [ "$m" != 5 ] || pert "Clowns quality $q" --rate 44100 --seconds 0.6 --plugin "$CL" --params "11=$(n $q/3),0=0.8,9=0.5" --notes "48:0:0.4:1,55:0.1:0.4:0.7"
    pert "Clowns FX mode $m quality $q" --rate 44100 --seconds 0.6 --in "$T/exc_44100.wav" --plugin "$CF" --params "0=$(n $m/5),13=$(n $q/6),9=0.8,6=1@0.3" --notes "60:0.1:0.2:1"
done; done
echo "perturbed heap: Plates 8 engines x 4 modes, Frings 12 models, Frings FX 6 models, Clowns 4 qualities, Clowns FX 6 modes x 4 qualities"
if command -v valgrind >/dev/null; then
    for p in "Plates:0=$(n 7/23),4=$(n 2/3)" "Plates:0=$(n 8/23),4=$(n 1/3)" "Frings:0=$(n 6/11),5=1" "Frings:0=$(n 3/11)" "FringsFX:0=1.0" "Clowns:4=1" "Clowns:11=1" "ClownsFX:0=0,6=1@0.1" "ClownsFX:0=$(n 1/5)" "ClownsFX:0=$(n 4/5),0=$(n 2/5)@0.08"; do
        name=${p%%:*}; params=${p#*:}
        in=""; case "$name" in *FX) in="--in $T/exc_44100.wav" ;; esac
        valgrind -q --error-exitcode=99 --track-origins=no "$R" --rate 44100 --seconds 0.15 $in --plugin "$V/$name.vst3" \
            --params "$params" --notes "48:0:0.1:1,55:0:0.1:1" --out "$T/vg.wav" >/dev/null 2>"$T/vg.log"
        rc=$?
        [ $rc -eq 0 ] && echo "valgrind $name ($params): clean" || { fail "valgrind $name ($params): exit $rc"; head -20 "$T/vg.log"; }
    done
else
    fail "valgrind not installed"
fi

echo "## 1. Binary checks (glibc <= 2.35, no AVX, NEEDED, exports)"
"$TOOLS/check_so.sh" "$V"/*.vst3/Contents/x86_64-linux/*.so || fail "binary checks"

echo "## 2. Steinberg validator"
for b in "$V"/*.vst3; do
    line=$("$B/bin/Release/validator" "$b" 2>&1 | grep 'Result:')
    echo "$(basename "$b"): $line"
    echo "$line" | grep -q ' 0 tests failed' || fail "validator $(basename "$b")"
done

echo "## 3. Fidelity: plug-in at 48 kHz == unmodified DSP fed the same way (mi_render), sample for sample"
pv() {   # name, harness args, plug-in params, notes, end, start
    "$M" plaits --out "$T/ref.wav" --seconds 1.5 --note 48 $PVDEF --harmonics 0.3 --timbre 0.6 --morph 0.4 $2
    "$R" --rate 48000 --block 128 --out "$T/plg.wav" --seconds 1.5 --plugin "$PV" --params "1=0.3,2=0.6,3=0.4,$3" --notes "$4" >/dev/null
    cmp_ "$T/ref.wav" "$T/plg.wav" "$5" "$6" >/dev/null || { fail "Plates $1"; cmp_ "$T/ref.wav" "$T/plg.wav" "$5" "$6"; }
}
# 0.9 s: before a released voice is parked (then the plug-in outputs 0, the DSP its 1-LSB DC).
for e in $(seq 0 23); do pv "Ping vel 0% engine $e" "--engine $e --gate 0.7" "0=$(n $e/23),11=0" "48:0:0.7:1" 0.9 0; done
echo "Plates Ping, Velocity 0% (= the module's unpatched-LEVEL ping): 24 engines compared"
for e in 0 2 8 14 15 19 21 23; do
    pv "Ping vel 100% engine $e" "--engine $e --gate 0.7 --level 0.7 --level-pulse 8" "0=$(n $e/23)" "48:0:0.7:0.7" 0.9 0
    pv "Gate engine $e" "--engine $e --gate 0.7 --level 0.7" "0=$(n $e/23),4=$(n 1/3)" "48:0:0.7:0.7" 0.9 0
    pv "Drone engine $e" "--engine $e --unpatched" "0=$(n $e/23),4=$(n 2/3)" "48:0:1.2:1" 1.0 0.01
done
echo "Plates Ping+velocity (LEVEL pulse), Gate (LEVEL held), Drone (TRIG unpatched, after the 5 ms fade): 8 engines each"
for m in $(seq 0 11); do
    mm=$m; ee=""; [ $m -ge 6 ] && { mm=$((m - 6)); ee="--easter"; }
    for poly in 1 2 4; do
        "$M" rings --out "$T/ref.wav" --seconds 1.5 --model $mm $ee --poly $poly --note 48 --tonic 60 --strum 0,0.5 $RRDEF
        "$R" --rate 48000 --block 128 --out "$T/plg.wav" --seconds 1.5 --plugin "$RR" \
            --params "0=$(n $m/11),5=$(n "($poly-1)/3"),8=1.0" --notes "48:0:0.2:1,48:0.5:0.2:1" >/dev/null
        cmp_ "$T/ref.wav" "$T/plg.wav" >/dev/null || { fail "Frings model $m poly $poly"; cmp_ "$T/ref.wav" "$T/plg.wav"; }
    done
done
echo "Frings (V/OCT-patched feed, Vel Target Off): 12 models x polyphony 1/2/4 compared"
for m in 0 2; do   # Strike: click = 0.6 (Velocity) x 1.0 (velocity) x 20 (kStrikeGain)
    "$M" rings --out "$T/ref.wav" --seconds 1.5 --model $m --poly 2 --note 48 --tonic 60 --strum 0 --strike 12 $RRDEF
    "$R" --rate 48000 --block 128 --out "$T/plg.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11)" --notes "48:0:0.2:1" >/dev/null
    cmp_ "$T/ref.wav" "$T/plg.wav" >/dev/null || { fail "Frings Strike model $m"; cmp_ "$T/ref.wav" "$T/plg.wav"; }
done
echo "Frings Vel Target Strike: models 0, 2 compared"
for m in 0 1 2 3 4 5; do
    "$M" rings --out "$T/ref.wav" --seconds 1.5 --model $m --note 36 --in "$T/exc_48000.wav" $RRDEF
    "$R" --rate 48000 --block 128 --in "$T/exc_48000.wav" --out "$T/plg.wav" --seconds 1.5 --plugin "$FX" --params "0=$(n $m/5)" >/dev/null
    cmp_ "$T/ref.wav" "$T/plg.wav" 0 0 24 >/dev/null || { fail "Frings FX model $m"; cmp_ "$T/ref.wav" "$T/plg.wav" 0 0 24; }
done
echo "Frings FX (Mix 100%), 6 models: identical after the reported 24-sample latency"
for r in 48000:24 44100:110; do
    rate=${r%:*}; lag=${r#*:}
    "$R" --rate $rate --block 128 --in "$T/exc_$rate.wav" --out "$T/plg.wav" --seconds 1.5 --plugin "$FX" --params "7=0" >/dev/null
    cmp_ "$T/exc_$rate.wav" "$T/plg.wav" 0 0 $lag || fail "Frings FX Mix 0% at $rate is not the input delayed by $lag"
done

echo "## 4. Pitch at 44.1 and 48 kHz"
f0() { py "$TOOLS/pitch.py" "$@" | sed 's/.*f0 \([0-9.]*\) Hz.*/\1/'; }
cents() { py -c "import math; print('%+.3f' % (1200*math.log2(($1)/($2))))"; }
okc() { py -c "import sys; sys.exit(0 if abs($1) < 0.5 else 1)"; }
for rate in 44100 48000; do
    # Plates: Additive (12), Harmonics 0 -> energy on harmonic 12 of the note. A4 -> 5280 Hz.
    for tune in 0 12; do
        "$R" --rate $rate --out "$T/p.wav" --seconds 3 --plugin "$PV" --params "0=$(n 12/23),1=0,5=1,4=$(n 1/3),14=$(n "($tune+12)/24")" --notes "69:0:3:1" >/dev/null
        f=$(f0 "$T/p.wav" 0.5 2.5 1000); want=$(n "5280*2**($tune/12)"); c=$(cents $f $want)
        echo "Plates $rate Hz, A4, Tune $tune: $f Hz ($c cents from $want)"; okc $c || fail "Plates pitch $rate tune $tune"
    done
    "$R" --rate $rate --out "$T/p.wav" --seconds 3 --plugin "$PV" --params "0=$(n 12/23),1=0,5=1,4=$(n 1/3),65536=1.0" --notes "69:0:3:1" >/dev/null
    f=$(f0 "$T/p.wav" 0.5 2.5 1000); c=$(cents $f "5280*2**(2/12)"); echo "Plates $rate Hz, A4 + bend up (range 2): $f Hz ($c cents)"; okc $c || fail "Plates bend"
    # Frings modal: the played pitch is the MIDI note whatever Tune is (Tune moves the tonic only).
    for tune in 0 7; do
        "$R" --rate $rate --out "$T/r.wav" --seconds 3 --plugin "$RR" --params "3=0.9,8=1,9=$(n "($tune+24)/48")" --notes "69:0.1:2:1" >/dev/null
        f=$(f0 "$T/r.wav" 0.3 2.5 100); c=$(cents $f 440); echo "Frings $rate Hz, A4, Tune $tune: $f Hz ($c cents)"; okc $c || fail "Frings pitch $rate tune $tune"
    done
    # Frings FX modal, Note A4 (69), struck by the input bursts.
    "$R" --rate $rate --in "$T/exc_$rate.wav" --out "$T/f.wav" --seconds 1.5 --plugin "$FX" --params "3=0.9,5=$(n 57/60)" >/dev/null
    f=$(f0 "$T/f.wav" 0.15 0.75 100); c=$(cents $f 440); echo "Frings FX $rate Hz, Note A4: $f Hz ($c cents)"; okc $c || fail "Frings FX pitch $rate"
done

echo "## 5. Host block size does not change the output"
for rate in 48000 44100; do
    for blk in 17 128 1000; do
        "$R" --rate $rate --block $blk --out "$T/b$blk.wav" --seconds 1.5 --plugin "$PV" --params "0=0.3" --notes "60:0:1:1,64:0.31:1:0.5" >/dev/null
        "$R" --rate $rate --block $blk --in "$T/exc_$rate.wav" --out "$T/f$blk.wav" --seconds 1.5 --plugin "$FX" --params "7=0.7" >/dev/null
    done
    for blk in 17 1000; do
        cmp_ "$T/b128.wav" "$T/b$blk.wav" >/dev/null || fail "Plates block $blk vs 128 at $rate"
        cmp_ "$T/f128.wav" "$T/f$blk.wav" >/dev/null || fail "Frings FX block $blk vs 128 at $rate"
    done
done
echo "Plates and Frings FX: blocks of 17, 128, 1000 frames identical at 48 and 44.1 kHz"

echo "## 6. State: save, reload, same sound; lists saved by stable ID"
for p in "Plates:0=$(n 14/23),2=0.8,4=$(n 1/3),10=1.0,13=0.4,16=0.2" "Frings:0=$(n 7/11),1=0.7,5=1.0,8=0.5,9=0.6" "FringsFX:0=1.0,5=0.4,6=0.7,7=0.5,9=0.8"; do
    name=${p%%:*}; params=${p#*:}
    in=""; [ "$name" = FringsFX ] && in="--in $T/exc_44100.wav"
    "$R" --rate 44100 $in --out "$T/s1.wav" --seconds 1.5 --plugin "$V/$name.vst3" --params "$params" --state-out "$T/$name.state" --notes "60:0:1:1,64:0:1:1,67:0.2:1:1" >/dev/null
    "$R" --rate 44100 $in --out "$T/s2.wav" --seconds 1.5 --plugin "$V/$name.vst3" --preset "$T/$name.state" --notes "60:0:1:1,64:0:1:1,67:0.2:1:1" >/dev/null
    cmp_ "$T/s1.wav" "$T/s2.wav" || fail "$name state round trip"
done
py -c "
import struct, sys
d=open('$T/Plates.state','rb').read(); magic, ver, n = d[:4], *struct.unpack('<II', d[4:12])
vals={i: v for i, v in (struct.unpack('<Id', d[12+12*k:24+12*k]) for k in range(n))}
ok = round(vals[0]*1023)==14 and round(vals[4]*1023)==1 and round(vals[10]*1023)==5
print('Plates state %s v%d: Engine stored as ID %d, Mode %d, Voices %d (stable IDs)' % (magic.decode(), ver, round(vals[0]*1023), round(vals[4]*1023), round(vals[10]*1023)))
sys.exit(0 if ok else 1)" || fail "stable IDs in the state"

echo "## 7. Headroom: Plates, 8 voices, full velocity (spec: must not clip)"
worst=-200
for e in 0 2 8 10 14 16 21; do
    for oa in 0 1; do
        for mode in 0 0.3333333333 0.6666666667 1; do   # Ping, Gate, Drone, ADSR
            "$R" --rate 44100 --out "$T/h.wav" --seconds 1.5 --plugin "$PV" --params "0=$(n $e/23),4=$mode,10=1.0,13=$oa,1=0.9,2=0.9,3=0.9" \
                --notes "36:0:1:1,43:0:1:1,48:0:1:1,52:0:1:1,55:0:1:1,60:0:1:1,64:0:1:1,67:0:1:1" >/dev/null || fail "Plates NaN"
            pk=$(stat "$T/h.wav" 0 1.5 | cut -d' ' -f1)
            worst=$(py -c "print(max($worst, $pk))")
        done
    done
done
echo "loudest of 56 renders (7 engines x Out/Aux x 4 modes, 8 notes, velocity 1): $worst dBFS"
gt 0 "$worst" || fail "Plates clipped"

echo "## 8. Modes and velocity"
for mode in "Ping:0" "Gate:0.3333333333" "Drone:0.6666666667" "ADSR:1"; do
    name=${mode%%:*}; v=${mode#*:}
    "$R" --rate 44100 --out "$T/v1.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$v" --notes "48:0:0.5:1" >/dev/null
    "$R" --rate 44100 --out "$T/v2.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$v" --notes "48:0:0.5:0.25" >/dev/null
    a=$(stat "$T/v1.wav" 0 0.5 | cut -d' ' -f2); b=$(stat "$T/v2.wav" 0 0.5 | cut -d' ' -f2)
    tail=$(stat "$T/v1.wav" 0.7 1.0 | cut -d' ' -f2)
    echo "Plates $name: velocity 1 vs 0.25: $a vs $b dB RMS; 0.2-0.5 s after note-off: $tail dB"
    gt "$a" "$b + 3" || fail "Plates $name velocity has no effect"
done
"$R" --rate 44100 --out "$T/v1.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),11=0" --notes "48:0:0.5:1" >/dev/null
"$R" --rate 44100 --out "$T/v2.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),11=0" --notes "48:0:0.5:0.25" >/dev/null
cmp_ "$T/v1.wav" "$T/v2.wav" >/dev/null && echo "Plates Velocity 0%: velocity has no effect (module ping)" || fail "Plates Velocity 0% not velocity-independent"
for vt in "Strike:0" "Bright:0.5" "Off:1"; do
    name=${vt%%:*}; v=${vt#*:}
    "$R" --rate 44100 --out "$T/v1.wav" --seconds 1 --plugin "$RR" --params "0=$(n 2/11),6=1,8=$v" --notes "48:0:0.2:1" >/dev/null
    "$R" --rate 44100 --out "$T/v2.wav" --seconds 1 --plugin "$RR" --params "0=$(n 2/11),6=1,8=$v" --notes "48:0:0.2:0.2" >/dev/null
    a=$(stat "$T/v1.wav" 0 0.5 | cut -d' ' -f2); b=$(stat "$T/v2.wav" 0 0.5 | cut -d' ' -f2)
    echo "Frings Vel Target $name (Velocity 100%, String): velocity 1 vs 0.2: $a vs $b dB RMS"
    if [ "$name" = Off ]; then cmp_ "$T/v1.wav" "$T/v2.wav" >/dev/null || fail "Frings Vel Target Off reacts to velocity"
    else gt "$a" "$b + 2" || fail "Frings Vel Target $name has no effect"; fi
done

echo "## 9. Pressure, channel pressure, mod wheel"
"$R" --rate 44100 --out "$T/p0.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$(n 1/3),2=0.2" --notes "48:0:1:1" >/dev/null
"$R" --rate 44100 --out "$T/p1.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$(n 1/3),2=0.2" --notes "48:0:1:1" --pressure "48:0.2:1.0" >/dev/null
"$R" --rate 44100 --out "$T/p2.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$(n 1/3),2=0.2,65538=1.0@0.2" --notes "48:0:1:1" >/dev/null
"$R" --rate 44100 --out "$T/p3.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$(n 1/3),2=0.2,12=0.5" --notes "48:0:1:1" --pressure "48:0.2:1.0" >/dev/null
"$R" --rate 44100 --out "$T/p4.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$(n 1/3),3=0.2,65537=1.0@0.2" --notes "48:0:1:1" >/dev/null
"$R" --rate 44100 --out "$T/p5.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$(n 1/3),3=0.2" --notes "48:0:1:1" >/dev/null
cmp_ "$T/p0.wav" "$T/p1.wav" 0.19 >/dev/null || fail "pressure changed the sound before it arrived"
cmp_ "$T/p0.wav" "$T/p1.wav" >/dev/null && fail "Plates poly pressure has no effect" || echo "Plates poly pressure changes the sound (from when it arrives)"
# (vst3render applies a timed parameter at the start of its host block, a poly-pressure event at
#  its sample, so the two renders are not compared with each other.)
cmp_ "$T/p0.wav" "$T/p2.wav" >/dev/null && fail "Plates channel pressure has no effect" || echo "Plates channel pressure changes the sound"
cmp_ "$T/p0.wav" "$T/p3.wav" >/dev/null && echo "Plates Pressure 0%: pressure ignored" || fail "Plates Pressure 0% still reacts"
cmp_ "$T/p5.wav" "$T/p4.wav" >/dev/null && fail "Plates mod wheel has no effect" || echo "Plates mod wheel (CC1) changes the sound"
"$R" --rate 44100 --out "$T/d0.wav" --seconds 2.5 --plugin "$RR" --params "3=0.3" --notes "48:0:2:1" >/dev/null
"$R" --rate 44100 --out "$T/d1.wav" --seconds 2.5 --plugin "$RR" --params "3=0.3" --notes "48:0:2:1" --pressure "48:0.05:1.0" >/dev/null
a=$(stat "$T/d0.wav" 1.5 2.5 | cut -d' ' -f2); b=$(stat "$T/d1.wav" 1.5 2.5 | cut -d' ' -f2)
echo "Frings: 1.5-2.5 s after the strike, no pressure vs full pressure (+40% to Damping): $a vs $b dB RMS"
gt "$b" "$a + 3" || fail "Frings pressure does not lengthen the ring"

echo "## 10. Voices, Legato, Glide, Peace models, Drone sustain"
"$R" --rate 44100 --out "$T/g.wav" --seconds 2 --plugin "$PV" --params "0=$(n 12/23),1=0,4=$(n 1/3),5=1,10=0.2,16=0.5" --notes "57:0:2:1,69:0.3:1.7:1" >/dev/null
f=$(f0 "$T/g.wav" 1.0 1.9 1000); c=$(cents $f 5280); echo "Plates Legato + Glide 0.5 s, A3 -> A4: settles at $f Hz ($c cents)"; okc $c || fail "glide target"
f=$(f0 "$T/g.wav" 0.45 0.6 1000); echo "   mid-glide (0.45-0.6 s): $f Hz (between 2640 and 5280)"
py -c "import sys; sys.exit(0 if 2700 < $f < 5200 else 1)" || fail "no glide"
for m in 6 7 8 9 10 11; do
    "$R" --rate 44100 --out "$T/pc.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11)" --notes "48:0:1:1" >/dev/null || fail "Peace NaN"
    echo "Frings Peace model $m: $(stat "$T/pc.wav" 0 1.5) (peak dBFS, rms dB)"
done
"$R" --rate 44100 --out "$T/dr.wav" --seconds 3 --plugin "$PV" --params "0=$(n 21/23),4=$(n 2/3)" --notes "36:0:2.5:1" >/dev/null
echo "Plates Drone Kick: 2.0-2.4 s while held: $(stat "$T/dr.wav" 2.0 2.4); after release (2.6-3 s): $(stat "$T/dr.wav" 2.6 3.0)"
gt "$(stat "$T/dr.wav" 2.0 2.4 | cut -d' ' -f2)" -60 || fail "Drone kick does not sustain"

echo "## 11. Display texts that depend on other knobs (--show-params after a preset)"
show() { "$R" --rate 44100 --out "$T/x.wav" --seconds 0.1 --plugin "$1" --params "$2" --state-out "$T/x.state" >/dev/null
         "$R" --rate 44100 --out "$T/x.wav" --seconds 0.1 --plugin "$1" --preset "$T/x.state" --show-params | grep -E "$3"; }
show "$PV" "0=$(n 2/23),1=0.0" " 1 Harmonics"
show "$PV" "0=$(n 14/23),1=0.5" " 1 Harmonics"
show "$PV" "4=$(n 2/3)" " (6 Timbre Env|7 Morph Env)"
show "$RR" "0=$(n 4/11),1=0.3" " 1 Structure"
show "$RR" "0=$(n 3/11),1=0.6" " 1 Structure"
show "$FX" "5=0.4" " 5 Note"

echo "## 12. Wander (spec v1.1)"
# Amount 0 % = bit-identical to no Wander, whatever the other four Wander controls and the transport.
for p in "Plates:17:48:0:1:1" "Frings:11:48:0:1:1" "FringsFX:11:"; do
    name=$(echo $p | cut -d: -f1); w=$(echo $p | cut -d: -f2)
    in=""; notes="--notes 48:0:1:1"; [ "$name" = FringsFX ] && { in="--in $T/exc_44100.wav"; notes=""; }
    "$R" --rate 44100 $in --out "$T/w0.wav" --seconds 1.5 --plugin "$V/$name.vst3" $notes >/dev/null
    "$R" --rate 44100 $in --tempo 97 --play-from 1.3 --out "$T/w1.wav" --seconds 1.5 --plugin "$V/$name.vst3" \
        --params "$((w+1))=0.5,$((w+2))=1.0,$((w+3))=1.0,$((w+4))=1.0" $notes >/dev/null
    cmp_ "$T/w0.wav" "$T/w1.wav" >/dev/null && echo "$name: Wander 0 % with W Clock/Div/Rate/Steps changed and a running transport: identical" \
        || fail "$name Wander 0 % is not bit-identical"
    "$R" --rate 44100 $in --tempo 120 --play-from 0 --out "$T/w2.wav" --seconds 1.5 --plugin "$V/$name.vst3" \
        --params "$w=1.0,$((w+2))=$(n 11/16),$((w+4))=1.0" $notes >/dev/null
    cmp_ "$T/w0.wav" "$T/w2.wav" >/dev/null && fail "$name Wander 100 % has no effect" || echo "$name: Wander 100 % moves the sound"
done
# Tempo lock, heard in the audio: Plates Drone, VA, Wander 100 %, W Steps 100 % (sample and hold
# on Timbre), W Div 1/8. Every brightness step must sit on the 1/8 grid of the song position.
wl() { "$R" --rate 44100 --block 128 "$@" --out "$T/wl.wav" --seconds 3 --plugin "$PV" \
        --params "0=$(n 8/23),4=$(n 2/3),17=1,19=$(n 11/16),21=1" --notes "48:0:3:1" >/dev/null; }
wl --tempo 120 --play-from 0.75
echo "transport from ppq 0.75 at 120 BPM: grid 0.125 s + k x 0.25 s"
py "$TOOLS/steps.py" "$T/wl.wav" 0.125 0.25 || fail "Wander not locked to the song position"
py "$TOOLS/steps.py" "$T/wl.wav" 0.0 0.25 >/dev/null && fail "Wander step check cannot tell the grids apart" \
    || echo "   (negative control: the same steps are NOT on the grid of ppq 0)"
wl --tempo 120 --play-from 0.75 --jump 1.4:0.25
echo "locate to ppq 0.25 at ~1.4 s: after it, grid 1.40 + 0.125 + k x 0.25 s"
py -c "
import subprocess, sys
out = subprocess.run([sys.executable, '-I', '$TOOLS/steps.py', '$T/wl.wav', '0.125', '0.25'], capture_output=True, text=True).stdout
steps = [float(t) for t in out.split('\n')[0].split()[2:]]
jump = 1.4 + (128 - (1.4 * 44100) % 128) / 44100 if (1.4 * 44100) % 128 else 1.4   # the host block where it lands
after = [t for t in steps if t > jump + 0.05]
ok = all(min(abs(t - (jump + 0.125 + k * 0.25)) for k in range(8)) < 0.015 for t in after) and len(after) >= 2
print('   steps after the locate:', ' '.join('%.3f' % t for t in after), '-> on the new grid' if ok else '-> OFF the new grid')
sys.exit(0 if ok else 1)" || fail "Wander does not follow a locate"
wl --tempo 150
echo "tempo 150, transport stopped: own phase from 0, 1/8 = 0.2 s"
py "$TOOLS/steps.py" "$T/wl.wav" 0.0 0.2 || fail "Wander stopped-transport tempo"
wl --tempo 150 --play-from 3.1 --no-position
echo "tempo 150, playing, no song position: own phase from 0, 0.2 s"
py "$TOOLS/steps.py" "$T/wl.wav" 0.0 0.2 || fail "Wander tempo without position"
wl
echo "no ProcessContext at all: 120 BPM fallback, own phase from 0, 0.25 s"
py "$TOOLS/steps.py" "$T/wl.wav" 0.0 0.25 || fail "Wander no-tempo fallback"
"$R" --rate 44100 --block 128 --out "$T/wl.wav" --seconds 3 --plugin "$PV" \
    --params "0=$(n 8/23),4=$(n 2/3),17=1,18=0.5,20=$(py -c 'import math; print(math.log(5/0.02)/math.log(1000))'),21=1" --notes "48:0:3:1" >/dev/null
echo "W Clock Free, W Rate 5 Hz: 0.2 s"
py "$TOOLS/steps.py" "$T/wl.wav" 0.0 0.2 || fail "Wander Free rate"
"$R" --rate 44100 --block 128 --out "$T/wl.wav" --seconds 5 --plugin "$PV" \
    --params "0=$(n 8/23),4=$(n 2/3),10=0,17=1,18=1,20=$(py -c 'import math; print(math.log(2/0.02)/math.log(1000))'),21=1" --notes "48:0:5:1,50:0.37:4.6:1" >/dev/null
echo "W Clock Note, W Rate 2 Hz, Mono: a step at the second note (0.37 s), then every 0.5 s from it"
py "$TOOLS/steps.py" "$T/wl.wav" 0.37 0.5 0.02 || fail "Wander Note mode"

echo "## 13. Host edge cases"
# Notes delivered in process() calls with 0 samples (a flush): the note-off must not be lost.
# The tail after the note-off must match the normal render's (a lost note-off would hold the
# Gate open at full level).
"$R" --rate 44100 --flush-events --out "$T/fl.wav" --seconds 2 --plugin "$PV" --params "0=$(n 8/23),4=$(n 1/3)" --notes "48:0:0.5:1" >/dev/null
"$R" --rate 44100 --out "$T/nf.wav" --seconds 2 --plugin "$PV" --params "0=$(n 8/23),4=$(n 1/3)" --notes "48:0:0.5:1" >/dev/null
"$R" --rate 44100 --out "$T/held.wav" --seconds 2 --plugin "$PV" --params "0=$(n 8/23),4=$(n 1/3)" --notes "48:0:2:1" >/dev/null
a=$(stat "$T/fl.wav" 1.0 1.5 | cut -d' ' -f2); b=$(stat "$T/nf.wav" 1.0 1.5 | cut -d' ' -f2); c=$(stat "$T/held.wav" 1.0 1.5 | cut -d' ' -f2)
echo "Plates Gate, 0.5-1 s after the note-off: note-off in a 0-sample call $a dB RMS, normal $b dB, note still held $c dB"
py -c "import sys; sys.exit(0 if abs($a - ($b)) < 1 else 1)" || fail "stuck note after a 0-sample note-off"
"$R" --rate 44100 --flush-events --out "$T/fl.wav" --seconds 1 --plugin "$RR" --params "8=1" --notes "48:0:0.5:1" >/dev/null
gt "$(stat "$T/fl.wav" 0 0.5 | cut -d' ' -f2)" -60 && echo "Frings: a note sent in a 0-sample call plays" || fail "Frings ignores a 0-sample note"
# A host that sends more samples than it announced (maxSamplesPerBlock 128, blocks of 1000).
"$R" --rate 44100 --block 128 --in "$T/exc_44100.wav" --out "$T/a128.wav" --seconds 1.5 --plugin "$FX" --params "7=0.6" >/dev/null
"$R" --rate 44100 --block 1000 --announce 128 --in "$T/exc_44100.wav" --out "$T/a1000.wav" --seconds 1.5 --plugin "$FX" --params "7=0.6" >/dev/null
cmp_ "$T/a128.wav" "$T/a1000.wav" >/dev/null && echo "Frings FX: blocks of 1000 after announcing 128: same output (processed in pieces, no allocation)" \
    || fail "Frings FX with oversize blocks"
# A reset (setProcessing/setActive off and on) leaves no old tail behind.
for p in "Plates:0=$(n 20/23),4=$(n 2/3),5=1" "Frings:3=0.9" "FringsFX:3=0.9"; do
    name=${p%%:*}; params=${p#*:}
    in=""; [ "$name" = FringsFX ] && in="--in $T/exc_44100.wav"
    "$R" --rate 44100 $in --reactivate 0.5 --out "$T/re.wav" --seconds 1 --plugin "$V/$name.vst3" --params "$params" --notes "48:0:0.4:1" >/dev/null
    before=$(stat "$T/re.wav" 0.3 0.49 | cut -d' ' -f2); after=$(stat "$T/re.wav" 0.52 0.79 | cut -d' ' -f2)
    echo "$name: before the reset $before dB RMS, after it $after dB"
    gt -100 "$after" || fail "$name keeps its tail across a reset"
done

echo "## 14. Frings: notes played together (owner decision on B2)"
# Each note of a chord strikes its own resonator; Frings starts them 9 samples (0.19 ms) apart.
for m in 0 1 3; do
    for poly in 4; do
        "$R" --rate 44100 --out "$T/ct.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11),5=1,8=1" --notes "48:0.1:1:1,55:0.1:1:1,64:0.1:1:1" >/dev/null
        "$R" --rate 44100 --out "$T/cs.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11),5=1,8=1" --notes "48:0.1:1:1,55:0.12:1:1,64:0.14:1:1" >/dev/null
        py "$TOOLS/notelevels.py" "$T/ct.wav" 0.2 1.2 48 55 64 > "$T/ct.txt"
        py "$TOOLS/notelevels.py" "$T/cs.wav" 0.2 1.2 48 55 64 > "$T/cs.txt"
        py - "$T/ct.txt" "$T/cs.txt" "$m" <<'PY' || fail "Frings model $m: a note of the chord is missing"
import sys
together = [l.split() for l in open(sys.argv[1])]
apart = [l.split() for l in open(sys.argv[2])]
ok = True
for (n, lt, ft), (_, la, fa) in zip(together, apart):
    f = 440 * 2 ** ((int(n) - 69) / 12)
    present = float(lt) > -60 and abs(float(ft) / f - 1) < 0.01
    ok = ok and present
    print("  model %s note %s: together %6.2f dB at %.1f Hz, 20 ms apart %6.2f dB: %+.2f dB %s"
          % (sys.argv[3], n, float(lt), float(ft), float(la), float(lt) - float(la), "" if present else "MISSING"))
sys.exit(0 if ok else 1)
PY
    done
done
echo "  (all present at their pitches; the level difference is the measured cost of striking within"
echo "   0.19 ms instead of 20 ms, NOT checked against 1 dB here: see NOTES.md, B2, and"
echo "   tests/chord_spacing_variant.sh for the 3 ms build that meets it)"
"$R" --rate 44100 --out "$T/ct.wav" --seconds 1.5 --plugin "$RR" --params "0=0,5=$(n 1/3),8=1" --notes "48:0.1:1:1,55:0.1:1:1,64:0.1:1:1" >/dev/null
echo "  Polyphony 2, three notes together (more notes than voices): $(py "$TOOLS/notelevels.py" "$T/ct.wav" 0.2 1.2 48 55 64 | awk '{printf "%s: %s dB  ", $1, $2}')"

echo "## 15. Clip (spec v1.2)"
# Modal, Polyphony 1, Structure 0.1, full Strike: Rings' own output reaches +0.5 dBFS (mi_render).
CL="0=0,1=$(n 0.1/0.9995),2=1,3=0.95,4=0.1,5=0,6=1,8=0"
"$R" --rate 48000 --out "$T/c1.wav" --seconds 1 --plugin "$RR" --params "$CL" --notes "48:0:0.1:1,48:0.2:0.1:1,48:0.4:0.1:1" >/dev/null
"$R" --rate 48000 --out "$T/c0.wav" --seconds 1 --plugin "$RR" --params "$CL,16=0" --notes "48:0:0.1:1,48:0.2:0.1:1,48:0.4:0.1:1" >/dev/null
"$M" rings --out "$T/ref.wav" --seconds 1 --model 0 --poly 1 --note 48 --tonic 60 --strum 0,0.2,0.4 --structure 0.1 --brightness 1 --damping 0.95 --position 0.1 --strike 20 --clip --dc-block
on=$(stat "$T/c1.wav" 0 1 | cut -d' ' -f1); off=$(stat "$T/c0.wav" 0 1 | cut -d' ' -f1)
echo "Frings hot Strike: peak with Clip On $on dBFS, Off $off dBFS (after DC removal)"
cmp_ "$T/c0.wav" "$T/c1.wav" >/dev/null && fail "Frings Clip makes no difference where Frings exceeds full scale"
cmp_ "$T/ref.wav" "$T/c1.wav" >/dev/null && echo "Frings Clip On == the DSP clipped at +-1.0 before DC removal (mi_render --clip), sample for sample" \
    || fail "Frings Clip On differs from the reference"
for m in 6 9; do
    "$R" --rate 44100 --out "$T/c1.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11)" --notes "48:0:1:1" >/dev/null
    "$R" --rate 44100 --out "$T/c0.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11),16=0" --notes "48:0:1:1" >/dev/null
    pk=$(stat "$T/c0.wav" 0 1.5 | cut -d' ' -f1)
    echo "Frings Peace model $m (default Strike velocity): peak Clip On $(stat "$T/c1.wav" 0 1.5 | cut -d' ' -f1) dBFS, Off $pk dBFS"
    gt 0 "$pk" || fail "Frings Peace model $m goes over full scale (Strike click leaking through?)"
done
# Frings FX driven past full scale (REVIEW2): single-sample clicks of height 16 (+24 dB) into Modal,
# Structure 0.1, Brightness 1, Damping 0.95, Position 0.1. Clip On must equal the DSP clipped at
# +-1.0 then DC-blocked (mi_render --clip --dc-block) after the 24-sample latency; Off must not.
py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import write_wav
r=48000; x=np.zeros((int(1.5*r),2))
for t in (0.1,0.5,0.9): x[int(t*r),:]=16.0
write_wav('$T/hot.wav', r, x)"
HOT="0=0,1=$(n 0.1/0.9995),2=1,3=0.95,4=0.1"
"$M" rings --out "$T/ref.wav" --seconds 1.5 --model 0 --note 36 --in "$T/hot.wav" --structure 0.1 --brightness 1 --damping 0.95 --position 0.1 --clip --dc-block
"$M" rings --out "$T/raw.wav" --seconds 1.5 --model 0 --note 36 --in "$T/hot.wav" --structure 0.1 --brightness 1 --damping 0.95 --position 0.1
"$R" --rate 48000 --in "$T/hot.wav" --out "$T/c1.wav" --seconds 1.5 --plugin "$FX" --params "$HOT" >/dev/null
"$R" --rate 48000 --in "$T/hot.wav" --out "$T/c0.wav" --seconds 1.5 --plugin "$FX" --params "$HOT,16=0" >/dev/null
echo "Frings FX hot input: the DSP itself peaks at $(stat "$T/raw.wav" 0 1.5 | cut -d' ' -f1) dBFS; plug-in peak Clip On $(stat "$T/c1.wav" 0 1.5 | cut -d' ' -f1) dBFS, Off $(stat "$T/c0.wav" 0 1.5 | cut -d' ' -f1) dBFS (after DC removal)"
# REVIEW4: the input is now clipped at full scale like the module's codec (mi_render does the same),
# so the clicks of 16 reach the DSP as 1.0, and Frings FX's output stays below full scale: Clip has
# nothing to cut in the effect (it still guards). Before REVIEW4 this drove the DSP to +7 dBFS.
gt 0 "$(stat "$T/raw.wav" 0 1.5 | cut -d' ' -f1)" || fail "Frings FX goes over full scale with a codec-clipped input"
cmp_ "$T/ref.wav" "$T/c1.wav" 0 0 24 >/dev/null && echo "Frings FX Clip On == the DSP fed the codec-clipped input (+ --clip --dc-block), sample for sample" || fail "Frings FX Clip On differs from the reference"
cmp_ "$T/c1.wav" "$T/c0.wav" >/dev/null && echo "Frings FX Clip On == Off here: nothing over full scale to cut" || fail "Frings FX Clip On != Off below full scale"
"$R" --rate 48000 --in "$T/hot.wav" --out "$T/c2.wav" --seconds 1.5 --plugin "$FX" --params "$HOT,7=0.5" >/dev/null
echo "Frings FX hot input, Mix 50 %, Clip On: peak $(stat "$T/c2.wav" 0 1.5 | cut -d' ' -f1) dBFS (the dry clicks are not clipped: wet only)"

echo "## 16. Spec v1.4: jacks, LFO, ADSR, Note source, Pitch, chords, Strum, Follower, old saves"
# IDs: Plates 22-25 Env A/D/S/R, 26 Pitch (step/73, 25 = C2), 27 Note Base (n/127), 28 LFO Phase,
#      29.. jacks x (Src, Amt, Shape, Rate): Timbre 29, Morph 33, Harmonics 37, FM 41, Model 45.
#      Frings 17-20 Env, 21 Pitch, 22 Note Base, 23 LFO Phase; Frings FX 17 Strum (i/2), 18 Strum
#      Rate, 19-22 Env, 23 LFO Phase; both: jacks Structure 24, Brightness 28, Damping 32,
#      Position 36, FM 40. Src i/7 (FX i/8): 1 ADSR, 2 LFO, 3 Note, 4 Strip, 5 Bend, 6 Velocity,
#      7 Pressure, 8 Follower. Amt (a+1)/2. Shape i/6. Rate = the knob (division (d+0.5)/34).
ex() { py -c "import math; print(math.log($1/$2)/math.log($3/$2))"; }   # exponential knob: value min max
echo "-- 16a. Patched TIMBRE / MORPH / FM / HARMONICS / MODEL == the unmodified DSP with that CV (voice.cc)"
KATT=$(py -c "import struct; f=lambda x: struct.unpack('f',struct.pack('f',x))[0]; print(repr(f(f(1-f(0.05))*f(1.05))))")   # (1 - 0.05) x 1.05 in float
for e in 0 8 13 17; do
    for j in "timbre:29" "morph:33" "fm:41" "harmonics:37" "engine:45"; do
        name=${j%%:*}; id=${j#*:}
        # Env amounts 0.8 / -0.6 / 0.9 on all three; the patched input's becomes the jack's Amt 0.5.
        tm=0.8; mm=-0.6; fm=0.9; cv=""
        case $name in
            timbre) tm=0.5; cv="--timbre-cv 0.8 --cv-div $KATT";;
            morph) mm=0.5; cv="--morph-cv 0.8 --cv-div $KATT";;
            fm) fm=0.5; cv="--fm-cv 0.8 --fm-cv-gain 24 --cv-div $KATT";;
            harmonics) cv="--harmonics-cv $(n 0.5*0.8)";;
            engine) cv="--engine-cv $(n 0.5*0.8*12/23)";;
        esac
        "$M" plaits --out "$T/ref.wav" --seconds 1.5 --note 48 $PVDEF --harmonics 0.3 --timbre 0.6 --morph 0.4 --engine $e --gate 0.7 \
            --timbre-mod $tm --morph-mod $mm --fm-mod $fm $cv
        "$R" --rate 48000 --block 128 --out "$T/plg.wav" --seconds 1.5 --plugin "$PV" \
            --params "1=0.3,2=0.6,3=0.4,0=$(n $e/23),11=0,$id=$(n 6/7),$((id+1))=0.75,6=0.9,7=0.2,9=0.95" --notes "48:0:0.7:0.8" >/dev/null
        cmp_ "$T/ref.wav" "$T/plg.wav" 0.9 0 >/dev/null || { fail "Plates engine $e $name jack != DSP"; cmp_ "$T/ref.wav" "$T/plg.wav" 0.9 0; }
    done
done
echo "Plates Src Velocity (0.8) at Amt 50 % into Timbre/Morph/FM/Harmonics/Model, 4 engines x 5 jacks: identical"
echo "   to the DSP fed that CV (cable flag set: that input's Env knob is ignored, the other two still work)"

echo "-- 16b. Every source into every jack moves the sound (Amt 60 % vs 0 %), deterministically"
jk() {   # plugin srcCount "base params" jackIds sources "notes" extra-args
    plug=$1; ns=$2; base=$3; jacks=$4; srcs=$5; notes=$6; shift 6
    moved=0; total=0
    for jid in $jacks; do
        for s in $srcs; do
            # Model is read at each trigger, and a note's pressure starts at 0: nothing to read.
            [ "$plug" = "$PV" ] && [ $jid = 45 ] && [ $s = 7 ] && continue
            p="$base,$jid=$(n $s/$ns),$((jid+3))=$(n 11.5/34)"
            "$R" --rate 44100 "$@" --out "$T/j0.wav" --seconds 1.2 --plugin "$plug" --params "$p,$((jid+1))=0.5" --notes "$notes" >/dev/null || fail "$plug NaN/err"
            "$R" --rate 44100 "$@" --out "$T/j1.wav" --seconds 1.2 --plugin "$plug" --params "$p,$((jid+1))=0.8" --notes "$notes" >/dev/null
            "$R" --rate 44100 "$@" --out "$T/j2.wav" --seconds 1.2 --plugin "$plug" --params "$p,$((jid+1))=0.8" --notes "$notes" >/dev/null
            total=$((total + 1))
            cmp_ "$T/j1.wav" "$T/j2.wav" >/dev/null || fail "$(basename $plug) jack $jid src $s not deterministic"
            if cmp_ "$T/j0.wav" "$T/j1.wav" >/dev/null; then fail "$(basename $plug) jack $jid src $s has no effect"; else moved=$((moved + 1)); fi
        done
    done
    echo "$(basename "$plug" .vst3): $moved of $total source x jack pairs move the sound; repeat renders identical"
}
# Mono, two overlapping notes (the second one retriggers: Model reads the source at the trigger);
# strip, bend, channel pressure moved at 0.2 s; Note Base 48, notes 55/60.
HANDS="65537=0.7@0.2,65536=0.9@0.2,65538=0.8@0.2"
jk "$PV" 7 "0=$(n 8/23),10=0,4=$(n 1/3),$HANDS" "29 33 37 41 45 49" "1 2 3 4 5 6 7" "55:0:1:0.8,60:0.3:0.6:0.8"
jk "$RR" 7 "0=$(n 2/11),$HANDS" "24 28 32 36 40" "1 2 3 4 5 6 7" "55:0:0.2:0.8,60:0.3:0.2:0.8"
jk "$FX" 8 "0=0,$HANDS" "24 28 32 36 40" "1 2 3 4 5 6 7 8" "55:0.05:0.2:0.8,60:0.3:0.2:0.8" --in "$T/exc_44100.wav"

echo "-- 16c. LFO: shapes, synced and free rates, Phase Note (steps.py on S&H into Timbre)"
lf() { "$R" --plugin "$PV" --rate 44100 --block 128 "$@" --out "$T/lf.wav" --seconds 3 >/dev/null; }
# Drone, VA, Timbre Src LFO Amt 100 %, Shape S&H.
LFO="0=$(n 8/23),4=$(n 2/3),29=$(n 2/7),30=1,31=1"
lf --tempo 120 --play-from 0.75 --params "$LFO,32=$(n 11.5/34)" --notes "48:0:3:1"
echo "LFO 1/8 synced, transport from ppq 0.75 at 120 BPM: grid 0.125 s + k x 0.25 s"
py "$TOOLS/steps.py" "$T/lf.wav" 0.125 0.25 0.02 || fail "LFO not locked to the song position"
lf --params "$LFO,32=$(n 11.5/34)" --notes "48:0:3:1"
echo "LFO 1/8, no tempo from the host: 120 BPM, own phase from 0, 0.25 s"
py "$TOOLS/steps.py" "$T/lf.wav" 0.0 0.25 0.02 || fail "LFO no-tempo fallback"
lf --params "$LFO,32=$(py -c 'import math; print(0.5+0.5*math.log(5/0.02)/math.log(1000))')" --notes "48:0:3:1"
echo "LFO free 5 Hz: 0.2 s"
py "$TOOLS/steps.py" "$T/lf.wav" 0.0 0.2 0.02 || fail "LFO free rate"
lf --params "$LFO,10=0,28=1,32=$(py -c 'import math; print(0.5+0.5*math.log(2/0.02)/math.log(1000))')" --notes "48:0:3:1,50:0.37:2.6:1"
echo "LFO 2 Hz, LFO Phase Note, Mono: restarts at the second note (0.37 s), then every 0.5 s"
py "$TOOLS/steps.py" "$T/lf.wav" 0.37 0.5 0.02 || fail "LFO Phase Note"
for sh in 0 1 2 3 4 5; do
    "$R" --rate 44100 --out "$T/sh$sh.wav" --seconds 1.5 --plugin "$PV" --params "0=$(n 8/23),4=$(n 2/3),29=$(n 2/7),30=1,31=$(n $sh/6),32=0.8" --notes "48:0:1.5:1" >/dev/null
done
d=0; for a in 0 1 2 3 4 5; do for b in 0 1 2 3 4 5; do [ $a -lt $b ] && { cmp_ "$T/sh$a.wav" "$T/sh$b.wav" >/dev/null || d=$((d + 1)); }; done; done
echo "LFO shapes Sine/Triangle/Saw Up/Saw Down/Square/Random at 2 Hz: $d of 15 pairs differ"
[ $d = 15 ] || fail "LFO shapes not all different"

echo "-- 16d. ADSR: Mode ADSR gates the LPG; Env Rel vs LPG Decay"
ad() { "$R" --rate 44100 --out "$T/$1.wav" --seconds 2 --plugin "$PV" --params "0=$(n 8/23),4=1,5=$2,24=$3,25=$(ex $4 0.005 10)" --notes "48:0:1:1" >/dev/null; }
ad a1 0.1 0.7 0.02; ad a2 0.1 0.7 1.0; ad a3 0.9 0.7 0.02; ad a4 0.1 0.2 0.02
hold=$(stat "$T/a1.wav" 0.5 0.95 | cut -d' ' -f2); hold4=$(stat "$T/a4.wav" 0.5 0.95 | cut -d' ' -f2)
t1=$(stat "$T/a1.wav" 1.15 1.4 | cut -d' ' -f2); t2=$(stat "$T/a2.wav" 1.15 1.4 | cut -d' ' -f2); t3=$(stat "$T/a3.wav" 1.15 1.4 | cut -d' ' -f2)
echo "held (0.5-0.95 s): Sus 70 % $hold dB, Sus 20 % $hold4 dB; 0.15-0.4 s after note-off: Rel 20 ms + Decay 10 % $t1 dB,"
echo "   Rel 1 s $t2 dB, Rel 20 ms + Decay 90 % $t3 dB"
gt "$hold" "$hold4 + 3" || fail "ADSR sustain does not set the held level"
gt "$t2" "$t1 + 10" || fail "ADSR release does not follow Env Rel"
gt "$t3" "$t1 + 6" || fail "LPG Decay does not lengthen the tail in Mode ADSR"
gt "$hold" "$t1 + 20" || fail "ADSR does not close the LPG after note-off"

echo "-- 16e. Note source drum kit: Kick, Model Src Note 100 %, Pitch fixed C2; pads 1/2/3 = Kick/Snare/Hi-Hat"
# The kit == the DSP with ENGINE CV = steps / 23 read at the trigger (Kick + 0/1/2 engines). The
# trigger is delayed 1 ms in voice.cc, so a voice renders the base engine for that 1 ms first, as
# on the module; after it, each pad is spectrally the drum it names.
for k in "48:21:Kick" "49:22:Snare" "50:23:Hi-Hat"; do
    note=$(echo $k | cut -d: -f1); eng=$(echo $k | cut -d: -f2); nm=$(echo $k | cut -d: -f3)
    "$M" plaits --out "$T/ref.wav" --seconds 1 --note 36 $PVDEF --engine 21 --gate 0.5 --engine-cv $(n "($note-48)/23")
    "$R" --rate 48000 --block 128 --out "$T/kit.wav" --seconds 1 --plugin "$PV" --params "0=$(n 21/23),11=0,45=$(n 3/7),46=1,26=$(n 25/73)" --notes "$note:0:0.5:1" >/dev/null
    cmp_ "$T/ref.wav" "$T/kit.wav" 0.6 >/dev/null || fail "drum kit note $note != DSP with ENGINE CV"
    for d in 21 22 23; do
        "$M" plaits --out "$T/d$d.wav" --seconds 1 --note 36 $PVDEF --engine $d --gate 0.5
    done
    best=$(py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import read_wav
def sp(p): _,x=read_wav(p); m=np.abs(np.fft.rfft(x[2400:24000,0])); return m/(np.linalg.norm(m)+1e-12)
k=sp('$T/kit.wav'); print(max((21,22,23), key=lambda d: float(np.dot(k, sp('$T/d%d.wav'%d)))))")
    [ "$best" = "$eng" ] && echo "note $note: == the DSP with ENGINE CV $((note-48))/23; spectrally $nm (closest of Kick/Snare/Hi-Hat)" || fail "drum kit note $note sounds like engine $best, not $nm"
done
"$R" --rate 44100 --out "$T/kit.wav" --seconds 1.5 --plugin "$PV" --params "0=$(n 21/23),45=$(n 3/7),46=1,26=$(n 25/73)" --notes "48:0:0.3:1,49:0.25:0.3:1,50:0.5:0.3:1" >/dev/null
"$R" --rate 44100 --out "$T/one.wav" --seconds 1.5 --plugin "$PV" --params "0=$(n 21/23),26=$(n 25/73)" --notes "48:0:0.3:1" >/dev/null
cmp_ "$T/one.wav" "$T/kit.wav" 0.25 >/dev/null && echo "kick keeps ringing as itself while the snare and hat start (Model read per note)" || fail "kit: first voice changed"
"$R" --rate 44100 --out "$T/k2.wav" --seconds 1 --plugin "$PV" --params "0=$(n 21/23),26=$(n 25/73)" --notes "60:0:0.5:1" >/dev/null
cmp_ "$T/one.wav" "$T/k2.wav" 0.25 >/dev/null && echo "Pitch fixed: note 60 plays the same kick as note 48" || fail "Pitch fixed follows the key"

echo "-- 16f. Chords: strip steps the 17 JON chords, taken at note-on; Frings strip steps Sym Chord"
CH=$(n 1/17/1.02)
for e in 6 14; do
    "$R" --rate 44100 --out "$T/s.wav" --seconds 1 --plugin "$PV" --params "0=$(n $e/23),1=$(n 2.5*$CH),65537=$(n 3.5/17)" --notes "48:0:0.8:1" >/dev/null
    "$R" --rate 44100 --out "$T/k.wav" --seconds 1 --plugin "$PV" --params "0=$(n $e/23),1=$(n 5.5*$CH)" --notes "48:0:0.8:1" >/dev/null
    cmp_ "$T/k.wav" "$T/s.wav" >/dev/null && echo "engine $e: Harmonics on Minor + strip 3 steps == Harmonics on Minor 9" || fail "engine $e strip chord stepping"
    "$R" --rate 44100 --out "$T/l.wav" --seconds 1.5 --plugin "$PV" --params "0=$(n $e/23),1=$(n 2.5*$CH),65537=$(n 3.5/17)@0.3" --notes "48:0:0.6:1,48:0.8:0.6:1" >/dev/null
    "$R" --rate 44100 --out "$T/m.wav" --seconds 1.5 --plugin "$PV" --params "0=$(n $e/23),1=$(n 2.5*$CH)" --notes "48:0:0.6:1" >/dev/null
    cmp_ "$T/m.wav" "$T/l.wav" 0.75 >/dev/null && echo "   Ping: strip moved during the first note: that note keeps Minor" || fail "engine $e chord changed mid-note"
    cmp_ "$T/m.wav" "$T/l.wav" 1.5 0.85 >/dev/null && fail "engine $e second note did not take the new chord" || echo "   the next note takes the new chord"
done
"$R" --rate 44100 --out "$T/s.wav" --seconds 1 --plugin "$RR" --params "0=$(n 4/11),1=0,65537=$(n 3.5/11)" --notes "48:0:0.2:1" >/dev/null
"$R" --rate 44100 --out "$T/k.wav" --seconds 1 --plugin "$RR" --params "0=$(n 4/11),1=$(n 0.3/0.9995)" --notes "48:0:0.2:1" >/dev/null
cmp_ "$T/k.wav" "$T/s.wav" >/dev/null && echo "Frings Sym Chord: Structure 0 + strip 3 chords == Structure on chord 3" || fail "Frings strip does not step Sym Chord's chords"
"$R" --rate 44100 --out "$T/s.wav" --seconds 1 --plugin "$RR" --params "0=$(n 2/11),4=0.3,65537=0.4" --notes "48:0:0.2:1" >/dev/null
"$R" --rate 44100 --out "$T/k.wav" --seconds 1 --plugin "$RR" --params "0=$(n 2/11),4=0.3" --notes "48:0:0.2:1" >/dev/null
cmp_ "$T/k.wav" "$T/s.wav" >/dev/null && fail "Frings strip no longer moves Position" || echo "Frings String: the strip still moves Position (unchanged from v1.3: tests/bitidentity_v14.sh)"

echo "-- 16g. Old saves: a format-1 (v1.3) state on a chord engine loads as the same-named chord"
"$R" --rate 44100 --out "$T/x.wav" --seconds 0.1 --plugin "$PV" --state-out "$T/new.state" >/dev/null
okn=0
for k in $(seq 0 10); do
    py -c "
import struct
d=open('$T/new.state','rb').read()
vals={0: 6/1023, 1: ($k+0.5)/(1.02*11)}   # Engine: stable ID 6 (Chords); Harmonics: old chord $k
open('$T/old.state','wb').write(d[:4]+struct.pack('<II',1,len(vals))+b''.join(struct.pack('<Id',i,v) for i,v in vals.items()))"
    old=$(echo "OCT 5 sus4 m m7 m9 m11 69 M9 M7 M" | cut -d' ' -f$((k+1)))
    want=$(echo "Octave:Fifth:Sus4:Minor:Minor 7:Minor 9:Minor 11:6/9:Major 9:Major 7:Major" | cut -d: -f$((k+1)))
    got=$("$R" --rate 44100 --out "$T/x.wav" --seconds 0.1 --plugin "$PV" --preset "$T/old.state" --show-params | grep " 1 Harmonics" | sed 's/.*= *//; s/ (.*//')
    newk=$(echo "0 1 9 2 3 4 5 10 8 7 6" | cut -d' ' -f$((k+1)))
    "$R" --rate 44100 --out "$T/o.wav" --seconds 1 --plugin "$PV" --preset "$T/old.state" --notes "48:0:0.6:1" >/dev/null
    "$R" --rate 44100 --out "$T/n.wav" --seconds 1 --plugin "$PV" --params "0=$(n 6/23),1=$(n "($newk+0.5)/(1.02*17)")" --notes "48:0:0.6:1" >/dev/null
    if echo "$got" | grep -qx "$want" && cmp_ "$T/n.wav" "$T/o.wav" >/dev/null; then okn=$((okn + 1)); else fail "old chord $old loads as '$got' (want $want)"; fi
done
echo "11 of 11 old chords -> $okn load as the same-named chord, sounding as that chord set directly"

echo "-- 16h. Frings FX Strum Onset / Clock / Off, and the Follower source"
# Polyphony 4: a strum moves the input to the next voice (part.cc), so strums are audible.
"$R" --rate 44100 --in "$T/exc_44100.wav" --out "$T/on.wav" --seconds 1.5 --plugin "$FX" --params "8=1,17=0" >/dev/null
"$R" --rate 44100 --in "$T/exc_44100.wav" --out "$T/off.wav" --seconds 1.5 --plugin "$FX" --params "8=1,17=1" >/dev/null
"$R" --rate 44100 --in "$T/exc_44100.wav" --out "$T/clk.wav" --seconds 1.5 --plugin "$FX" --params "8=1,17=0.5,18=$(n 14.5/34)" --tempo 120 --play-from 0 >/dev/null
"$R" --rate 44100 --in "$T/exc_44100.wav" --out "$T/clk2.wav" --seconds 1.5 --plugin "$FX" --params "8=1,17=0.5,18=$(n 14.5/34)" --tempo 120 --play-from 0 >/dev/null
cmp_ "$T/on.wav" "$T/off.wav" >/dev/null && fail "FX Strum Off == Onset" || echo "Polyphony 4: Strum Off differs from Onset (input hits no longer strum)"
cmp_ "$T/on.wav" "$T/clk.wav" >/dev/null && fail "FX Strum Clock == Onset" || echo "Strum Clock differs from Onset"
cmp_ "$T/clk.wav" "$T/clk2.wav" >/dev/null && echo "Strum Clock repeat renders identical" || fail "FX Strum Clock not deterministic"
# Clock grid, heard: without MIDI each strum fires the ADSR one-shot; ADSR into Brightness (Amt
# 100 %, Brightness 0, Damping low) brightens each strum. Steady quiet noise in (no onsets).
py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import write_wav
r=44100; rng=np.random.default_rng(3); x=np.repeat((rng.uniform(-1,1,int(3*r))*0.05)[:,None],2,axis=1); write_wav('$T/steady.wav', r, x)"
"$R" --rate 44100 --block 128 --in "$T/steady.wav" --out "$T/st.wav" --seconds 3 --plugin "$FX" --tempo 120 --play-from 0.75 \
    --params "0=0,2=0,3=0.3,17=0.5,18=$(n 11.5/34),20=$(ex 0.05 0.005 10),22=$(ex 0.05 0.005 10),28=$(n 1/8),29=1" >/dev/null
echo "Strum Clock 1/8 from ppq 0.75 at 120 BPM (ADSR one-shot into Brightness): grid 0.125 s + k x 0.25 s"
py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import read_wav
r,x=read_wav('$T/st.wav'); d=np.diff(x[:,0]); h=int(r*0.002)
e=np.array([np.sqrt((d[i:i+h]**2).mean()) for i in range(0,len(d)-h,h)])
on=[i*h/r for i in range(1,len(e)) if e[i]>1.5*e[i-1] and e[i]>0.3*e.max()]
st=[]
for t in on:   # one strike = the first rise of a burst (60 ms)
    if not st or t-st[-1]>0.06: st.append(t)
st=[t for t in st if t>0.05]
off=[t for t in st if min(abs(t-(0.125+0.25*k)) for k in range(12))>0.015]
hit=sum(1 for k in range(12) if any(abs(t-(0.125+0.25*k))<0.015 for t in st))
print('   strikes (high-band rises) at', ' '.join('%.3f'%t for t in st), '-> %d of 12 grid points, %d off the grid' % (hit, len(off)))
sys.exit(0 if hit>=10 and not off else 1)" || fail "FX Strum Clock not on the song grid"
# Follower: silent input -> no effect; hits -> moves Brightness.
"$R" --rate 44100 --out "$T/f0.wav" --seconds 1.5 --plugin "$FX" --params "2=0.2" --notes "48:0:0.2:1" >/dev/null
"$R" --rate 44100 --out "$T/f1.wav" --seconds 1.5 --plugin "$FX" --params "2=0.2,28=1,29=1" --notes "48:0:0.2:1" >/dev/null
cmp_ "$T/f0.wav" "$T/f1.wav" >/dev/null && echo "Follower into Brightness, silent input (MIDI strum): identical to unpatched" || fail "Follower moves with no input"
"$R" --rate 44100 --in "$T/exc_44100.wav" --out "$T/f0.wav" --seconds 1.5 --plugin "$FX" --params "2=0.2" >/dev/null
"$R" --rate 44100 --in "$T/exc_44100.wav" --out "$T/f1.wav" --seconds 1.5 --plugin "$FX" --params "2=0.2,28=1,29=1" >/dev/null
cmp_ "$T/f0.wav" "$T/f1.wav" >/dev/null && fail "Follower has no effect" || echo "Follower into Brightness with input hits: brighter ($(stat "$T/f0.wav" 0 1.5 | cut -d' ' -f2) -> $(stat "$T/f1.wav" 0 1.5 | cut -d' ' -f2) dB RMS)"

echo "-- 16k. Level jack (owner, 2026-12-19): tremolo only while a note sounds; velocity still works"
# Gate, LPG Decay 5 % (the LPG can't close faster than its Decay), LFO Square 1/8 at Amt 100 %.
LV="0=$(n 8/23),4=$(n 1/3),5=0.05,49=$(n 2/7),50=1,51=$(n 4/6),52=$(n 11.5/34)"
lv() { "$R" --plugin "$PV" --rate 44100 --tempo 120 --play-from 0 --out "$T/$1.wav" --seconds 2 --params "$2" --notes "$3" >/dev/null; }
lv tr "$LV" "48:0:1:1"; lv tr2 "$LV" "48:0:1:0.25"; lv tr0 "0=$(n 8/23),4=$(n 1/3),5=0.05" "48:0:1:1"
hi=$(stat "$T/tr.wav" 0.27 0.36 | cut -d' ' -f2); lo=$(stat "$T/tr.wav" 0.4 0.49 | cut -d' ' -f2)
hi2=$(stat "$T/tr2.wav" 0.27 0.36 | cut -d' ' -f2); ref=$(stat "$T/tr0.wav" 0.27 0.36 | cut -d' ' -f2)
after=$(stat "$T/tr.wav" 1.2 2.0 | cut -d' ' -f2); after0=$(stat "$T/tr0.wav" 1.2 2.0 | cut -d' ' -f2)
echo "Gate, Square 1/8, Decay 5 %: up half $hi dB (no jack: $ref dB), down half $lo dB; velocity 0.25: up half $hi2 dB;"
echo "   0.2-1 s after note-off: $after dB (no jack: $after0 dB)"
gt "$hi" "$lo + 12" || fail "Level LFO does not chop the volume"
gt "$hi" "$hi2 + 3" || fail "velocity lost with the Level jack"
gt "$after0 + 0.5" "$after" || fail "Level jack keeps sounding after note-off"
lv tp "0=$(n 8/23),5=0.05,49=$(n 2/7),50=0.5" "48:0:0.3:1"; lv tp0 "0=$(n 8/23),5=0.05" "48:0:0.3:1"
a=$(stat "$T/tp.wav" 1.0 2.0 | cut -d' ' -f2); b=$(stat "$T/tp0.wav" 1.0 2.0 | cut -d' ' -f2)
echo "Ping, Level patched (LFO, Amt 0 %): 0.7-1.7 s after the hit $a dB (no jack: $b dB)"
gt "$b + 0.5" "$a" || fail "Ping + Level jack does not end"

echo "-- 16i. Display: patched Env knobs, Rate, Pitch"
show "$PV" "29=$(n 2/7)" " 6 Timbre Env"
show "$PV" "32=$(n 8.5/34),26=$(n 25/73)" " (32 Timb Rate|26 Pitch)"
show "$FX" "18=0.75" " 18 Strum Rate"

echo "-- 16j. Perturbed heap with the v1.4 modulators running"
pert "Plates ADSR + LFO S&H + Note" --rate 44100 --seconds 0.8 --plugin "$PV" --params "0=$(n 8/23),4=1,29=$(n 2/7),30=1,31=1,33=$(n 3/7),34=0.9,45=$(n 3/7),46=1,28=1" --notes "48:0:0.4:1,55:0.1:0.4:0.7"
pert "Frings jacks" --rate 44100 --seconds 0.8 --plugin "$RR" --params "0=$(n 4/11),24=$(n 3/7),25=1,28=$(n 2/7),29=0.8,31=1,36=$(n 1/7),37=0.9" --notes "48:0:0.2:1,51:0.2:0.2:1"
pert "Frings FX Clock + Follower" --rate 44100 --seconds 0.8 --plugin "$FX" --params "17=0.5,28=1,29=1,36=$(n 2/8),37=0.8" --in "$T/exc_44100.wav"

echo "## 17. Spec v1.5: Frings FX MIDI without hidden state, Frings FM quartic Amt, Tremolo preset"
echo "-- 17a. A MIDI note no longer switches onset strums off (Strum Onset; ADSR one-shot into Brightness)"
py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import write_wav
r=44100; rng=np.random.default_rng(9); x=np.zeros((int(3*r),2))
for k in range(12): i=int((0.125+0.25*k)*r); x[i:i+int(0.004*r),:]=rng.uniform(-.5,.5,(int(0.004*r),1))
write_wav('$T/hits.wav', r, x)"
# Brightness 0: a hit is only heard when it strums (the one-shot ADSR opens Brightness).
# With this input the onset detector strums every other hit (0.375, 0.875, ... without MIDI); the
# MIDI strike at 0.55 s sits between two hits and shifts that alternation by one hit (1.125,
# 1.625, ...). The check counts hits that strum after the note, at the hits' own times (+2..30 ms).
for nt in "" "60:0.55:0.1:1"; do
    "$R" --plugin "$FX" --rate 44100 --block 128 --in "$T/hits.wav" --out "$T/oh${nt:+m}.wav" --seconds 3 ${nt:+--notes $nt} \
        --params "0=0,2=0,3=0.3,8=1,20=$(ex 0.05 0.005 10),22=$(ex 0.05 0.005 10),28=$(n 1/8),29=1" >/dev/null
done
py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import read_wav
def strums(p):
    r,x=read_wav(p); s=x[:,0]
    return [round(0.125+0.25*k,3) for k in range(12) if np.abs(np.diff(s[int((0.127+0.25*k)*r):int((0.155+0.25*k)*r)])).max()>0.003]
a=strums('$T/oh.wav'); b=strums('$T/ohm.wav')
la=[t for t in a if t>0.8]; lb=[t for t in b if t>0.8]
print('   hits that strum after 0.8 s: no MIDI', la, '| MIDI note at 0.55 s', lb)
sys.exit(0 if len(lb)>=3 and len(lb)>=len(la)-1 else 1)" || fail "Frings FX: onsets stop after a MIDI note (hidden state)"
echo "-- 17b. Pitch Hold Off: MIDI takes over the pitch only while the key is held (String, Strum Off, steady noise in, Note C2)"
"$R" --plugin "$FX" --rate 44100 --in "$T/steady.wav" --out "$T/mp.wav" --seconds 2.5 --params "0=$(n 2/5),5=$(n 24/60),17=1,3=0.8,44=0" --notes "60:0.3:1.0:1" >/dev/null
"$R" --plugin "$FX" --rate 44100 --in "$T/steady.wav" --out "$T/mp0.wav" --seconds 2.5 --params "0=$(n 2/5),5=$(n 24/60),17=1,3=0.8" >/dev/null
a=$(f0 "$T/mp.wav" 0.6 1.2 40); b=$(f0 "$T/mp.wav" 1.7 2.4 40); c0=$(f0 "$T/mp0.wav" 1.7 2.4 40)
echo "held C4: $a Hz; after release: $b Hz; no MIDI at all: $c0 Hz"
py -c "import sys,math; sys.exit(0 if abs(1200*math.log2($a/$b)-2400)<60 and abs(1200*math.log2($b/$c0))<30 else 1)" \
    && echo "   two octaves up while held, back on the Note knob after" || fail "Frings FX MIDI pitch does not return to Note"
echo "-- 17c. Frings FM jack Amt follows cv_scaler.cc's quartic law (Src Bend at +1, String, C3)"
"$R" --plugin "$RR" --rate 44100 --out "$T/fr.wav" --seconds 1 --params "0=$(n 2/11)" --notes "48:0:0.2:1" >/dev/null
fr=$(f0 "$T/fr.wav" 0.2 0.8 50)
for a in 0.1 0.3 0.5 1.0; do
    "$R" --plugin "$RR" --rate 44100 --out "$T/fa.wav" --seconds 1 --params "0=$(n 2/11),65536=1.0,40=$(n 5/7),41=$(n "($a+1)/2")" --notes "48:0:0.2:1" >/dev/null
    got=$(py -c "import math; print('%.1f' % (1200*math.log2($(f0 "$T/fa.wav" 0.2 0.8 50)/$fr)))"); want=$(py -c "print('%.1f' % (2400*$a**4))")
    echo "Amt $a: +$got cents (Amt^4 x 24 st = +$want)"
    py -c "import sys; sys.exit(0 if abs($got-$want) < max(3, 0.01*$want) else 1)" || fail "Frings FM Amt $a not quartic"
done
echo "-- 17d. Tremolo fallback preset (page-1 Patch build: ${P1B:-out/page1})"
P1=${P1B:-$here/out/page1}/VST3/Release/Plates.vst3
if [ -n "$P1B" ] && [ ! -d "$P1" ]; then
    fail "17d: page-1 build asked for, but $P1 not found"
elif [ -d "$P1" ]; then
    "$R" --plugin "$P1" --rate 44100 --out "$T/t1.wav" --seconds 2 --params "53=1" --notes "48:0:1.5:1" >/dev/null
    "$R" --plugin "$PV" --rate 44100 --out "$T/t2.wav" --seconds 2 --params "4=$(n 1/3),49=$(n 2/7),50=0.75,51=0,52=$(n 11.5/34)" --notes "48:0:1.5:1" >/dev/null
    show "$P1" "53=1" " 53 Patch"
    cmp_ "$T/t2.wav" "$T/t1.wav" >/dev/null && echo "Patch Tremolo == Mode Gate + Level Src LFO, Sine, 1/8, Amt 50 % set by hand" || fail "Tremolo preset"
else
    echo "SKIPPED: out/page1 not built and no page-1 build dir given (cmake --preset maschine-plus-zig -B out/page1 -DLAB_PAGE1_PATCH=ON)"
fi

echo "## 18. Review 3 fixes"
echo "-- 18a. (B1) Frings: the same pad sounds the same whatever was played before it"
# Modal, Damping 0 (the first note is gone before the second), Vel Target Off, Polyphony 1,
# Pitch fixed C4, Note Base C4. Compared from the second note on (1.0-1.6 s).
RB="0=0,3=0,8=1,5=0,21=$(n 49/73),22=$(n 60/127)"
# Frings FX: steady quiet noise in (its exciter), Strum Off: only the MIDI notes strum. Pitch Hold
# Off: with On, the noise keeps exciting the first note's pitch until the second note (by design).
for c in "Vel>Brt 100 %|$RB,28=$(n 6/7),29=1|60:0:0.2:1,60:1.0:0.2:0.1|60:0:0.2:0.1,60:1.0:0.2:0.1" \
         "Note>Brt 100 %|$RB,28=$(n 3/7),29=1|72:0:0.2:1,60:1.0:0.2:1|60:0:0.2:1,60:1.0:0.2:1" \
         "Note>Struct 100 %|$RB,1=0,24=$(n 3/7),25=1|72:0:0.2:1,60:1.0:0.2:1|60:0:0.2:1,60:1.0:0.2:1"; do
    name=$(echo "$c" | cut -d'|' -f1); p=$(echo "$c" | cut -d'|' -f2); n1=$(echo "$c" | cut -d'|' -f3); n2=$(echo "$c" | cut -d'|' -f4)
    for pl in "$RR" "$FX"; do
        in=""; pp=$p
        [ "$pl" = "$FX" ] && { in="--in $T/steady.wav"; pp="$(echo "$p" | sed 's/,21=[^,]*,22=[^,]*//; s/,5=0//'),5=$(n 48/60),17=1,44=0"; }
        "$R" --plugin "$pl" --rate 44100 $in --out "$T/a.wav" --seconds 1.6 --params "$pp" --notes "$n1" >/dev/null
        "$R" --plugin "$pl" --rate 44100 $in --out "$T/b.wav" --seconds 1.6 --params "$pp" --notes "$n2" >/dev/null
        gt "$(stat "$T/b.wav" 1.0 1.6 | cut -d' ' -f1)" -60 || fail "18a $name: silent test"
        cmp_ "$T/b.wav" "$T/a.wav" 1.6 1.0 >/dev/null && echo "$(basename "$pl" .vst3) $name: the second note is identical after either first note" \
            || { fail "$(basename "$pl" .vst3) $name: second note depends on the first (B1)"; cmp_ "$T/b.wav" "$T/a.wav" 1.6 1.0; }
    done
done
# Sym Chord: the first chord's sympathetic strings still ring at 1 s (Damping doesn't stop them),
# so the renders can't be identical; the difference after the second strike must be no bigger than
# that tail just before it (with B1 it was -4.4 dB re peak).
"$R" --plugin "$RR" --rate 48000 --out "$T/a.wav" --seconds 1.6 --params "$RB,0=$(n 4/11),1=0,24=$(n 3/7),25=1" --notes "72:0:0.2:1,60:1.0:0.2:1" >/dev/null
"$R" --plugin "$RR" --rate 48000 --out "$T/b.wav" --seconds 1.6 --params "$RB,0=$(n 4/11),1=0,24=$(n 3/7),25=1" --notes "60:0:0.2:1,60:1.0:0.2:1" >/dev/null
py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import read_wav
r,a=read_wav('$T/a.wav'); _,b=read_wav('$T/b.wav'); d=np.abs(a-b)[:,0]
pre=d[int(0.9*r):int(1.0*r)].max(); post=d[int(1.0*r):int(1.6*r)].max(); pk=np.abs(b[int(r):,0]).max()
print('Frings Note>Struct, Sym Chord: difference before the 2nd strike (tail) %.4f, after %.4f (%.1f dB re peak)' % (pre, post, 20*np.log10(post/pk)))
sys.exit(0 if post <= 1.05*pre else 1)" || fail "Frings Sym Chord: second note depends on the first (B1)"
echo "-- 18b. (finding 1) Plates: a note played with a strip jump takes the new chord"
for e in 6 14; do
    "$R" --plugin "$PV" --rate 44100 --out "$T/s.wav" --seconds 1 --params "0=$(n $e/23),1=$(n 2.5*$CH),65537=$(n 8.5/17)@0.5" --notes "48:0.5:0.4:1" >/dev/null
    "$R" --plugin "$PV" --rate 44100 --out "$T/k.wav" --seconds 1 --params "0=$(n $e/23),1=$(n 10.5*$CH)" --notes "48:0.5:0.4:1" >/dev/null
    cmp_ "$T/k.wav" "$T/s.wav" >/dev/null && echo "engine $e: strip to step 8 with the note == Harmonics on that chord (Major 9 -> Spread M7 ... chord 10)" \
        || { fail "engine $e: chord at note-on lags the strip"; cmp_ "$T/k.wav" "$T/s.wav"; }
done
echo "-- 18c. (finding 3) Stepped Note with negative Amt steps at the same pads as positive"
"$R" --plugin "$PV" --rate 44100 --out "$T/a.wav" --seconds 1 --params "0=$(n 22/23),45=$(n 3/7),46=0.25,26=$(n 25/73)" --notes "49:0:0.5:1" >/dev/null
"$R" --plugin "$PV" --rate 44100 --out "$T/b.wav" --seconds 1 --params "0=$(n 22/23),26=$(n 25/73)" --notes "49:0:0.5:1" >/dev/null
cmp_ "$T/b.wav" "$T/a.wav" >/dev/null && echo "Model Src Note, Amt -50 %, pad 2: still Snare (no step yet, as at +50 %)" || fail "negative Amt steps early"
"$M" plaits --out "$T/ref.wav" --seconds 1 --note 36 $PVDEF --engine 22 --gate 0.5 --engine-cv $(n -1/23)
"$R" --plugin "$PV" --rate 48000 --block 128 --out "$T/c.wav" --seconds 1 --params "0=$(n 22/23),11=0,45=$(n 3/7),46=0.25,26=$(n 25/73)" --notes "50:0:0.5:1" >/dev/null
cmp_ "$T/ref.wav" "$T/c.wav" 0.6 >/dev/null && echo "pad 3: one engine down (== the DSP with ENGINE CV -1/23)" || fail "negative Amt pad 3"

echo "-- 18d. Frings FX Pitch Hold (owner): On (default) keeps the last MIDI pitch after release"
"$R" --plugin "$FX" --rate 44100 --in "$T/steady.wav" --out "$T/h1.wav" --seconds 2.5 --params "0=$(n 2/5),5=$(n 24/60),17=1,3=0.8" --notes "60:0.3:0.05:1" >/dev/null
"$R" --plugin "$FX" --rate 44100 --in "$T/steady.wav" --out "$T/h0.wav" --seconds 2.5 --params "0=$(n 2/5),5=$(n 24/60),17=1,3=0.8,44=0" --notes "60:0.3:0.05:1" >/dev/null
a=$(f0 "$T/h1.wav" 1.0 2.4 40); b=$(f0 "$T/h0.wav" 1.0 2.4 40)
echo "50 ms tap on C4, 0.7-2.1 s after release: Pitch Hold On $a Hz, Off $b Hz (Note knob C2)"
py -c "import sys,math; sys.exit(0 if abs(1200*math.log2($a/$b)-2400)<60 else 1)" || fail "Pitch Hold On does not keep the MIDI pitch"
"$R" --plugin "$FX" --rate 44100 --in "$T/hits.wav" --out "$T/n1.wav" --seconds 2 --params "8=1" >/dev/null
"$R" --plugin "$FX" --rate 44100 --in "$T/hits.wav" --out "$T/n0.wav" --seconds 2 --params "8=1,44=0" >/dev/null
cmp_ "$T/n1.wav" "$T/n0.wav" >/dev/null && echo "no MIDI: Pitch Hold On == Off (the Note knob), sample for sample" || fail "Pitch Hold changes the sound without MIDI"
"$R" --plugin "$FX" --rate 44100 --out "$T/x.wav" --seconds 0.1 --params "44=0" --state-out "$T/ph.state" >/dev/null
"$R" --plugin "$FX" --rate 44100 --out "$T/x.wav" --seconds 0.1 --preset "$T/ph.state" --show-params | grep " 44 Pitch Hold" || fail "Pitch Hold not in the state"

echo "## 19. REVIEW4 B1: hot input can't make Frings FX output NaN; the recovery guard"
fin() {   # file -> "finite peak_dB" ; exit 1 if any sample is non-finite
    py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import read_wav
r,x=read_wav('$1'); ok=bool(np.isfinite(x).all()); pk=np.abs(np.nan_to_num(x)).max()
print('finite' if ok else 'NON-FINITE', '%.1f' % (20*np.log10(pk) if pk>0 else -999)); sys.exit(0 if ok else 1)"; }
py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import write_wav
r=44100; n=np.arange(int(2*r)); s=np.sin(2*np.pi*220*n/r); rng=np.random.default_rng(4)
write_wav('$T/sine0.wav', r, np.repeat(s[:,None],2,axis=1))
write_wav('$T/noise0.wav', r, np.repeat(rng.uniform(-1,1,len(n))[:,None],2,axis=1))"
echo "-- 19a. Reviewer's repro: FM Voice, 0 dBFS 220 Hz sine, Input +9 / +12 / +24 dB, 64-frame blocks"
for db in 9 12 24; do
    "$R" --plugin "$FX" --rate 44100 --block 64 --in "$T/sine0.wav" --out "$T/r.wav" --seconds 2 --params "0=$(n 3/5),6=$(n "($db+24)/48")" >/dev/null
    echo "   Input +$db dB: $(fin "$T/r.wav") dBFS peak" ; fin "$T/r.wav" >/dev/null || fail "FX FM Voice Input +$db dB: non-finite output"
done
"$R" --plugin "$FX" --rate 44100 --block 64 --in "$T/sine0.wav" --out "$T/r.wav" --seconds 2 --params "0=$(n 3/5),6=1,6=0.5@1.0,0=0@1.5" >/dev/null
fin "$T/r.wav" >/dev/null && gt "$(stat "$T/r.wav" 1.6 2.0 | cut -d' ' -f2)" -60 && echo "   +24 dB, then Input 0 dB at 1 s and Modal at 1.5 s: finite, and sounding after" || fail "FX does not come back after hot input"
echo "-- 19b. Input level sweep, all 6 models, -24..+24 dB, sine and full-scale noise: all finite"
bad=0; total=0
for m in 0 1 2 3 4 5; do for src in sine0 noise0; do for db in -24 -12 0 6 12 18 24; do
    "$R" --plugin "$FX" --rate 44100 --block 128 --in "$T/$src.wav" --out "$T/r.wav" --seconds 1 --params "0=$(n $m/5),6=$(n "($db+24)/48"),3=0" >/dev/null
    total=$((total + 1)); fin "$T/r.wav" >/dev/null || { bad=$((bad + 1)); fail "FX model $m $src Input $db dB: non-finite"; }
done; done; done
echo "$((total - bad)) of $total renders finite (Damping 0, the worst case for FM Voice)"
echo "-- 19c. Recovery guard: a NaN forced into the DSP input (test hook) is reset, not latched"
LAB_TEST_NAN_AT_BLOCK=1000 "$R" --plugin "$FX" --rate 48000 --in "$T/steady.wav" --out "$T/g.wav" --seconds 2 --params "0=0,3=0.8" >/dev/null
"$R" --plugin "$FX" --rate 48000 --in "$T/steady.wav" --out "$T/g0.wav" --seconds 2 --params "0=0,3=0.8" >/dev/null
a=$(stat "$T/g.wav" 1.2 2.0 | cut -d' ' -f2); b=$(stat "$T/g0.wav" 1.2 2.0 | cut -d' ' -f2)
echo "   NaN at DSP block 1000 (0.5 s): output $(fin "$T/g.wav"); 1.2-2 s RMS $a dB (no NaN: $b dB)"
fin "$T/g.wav" >/dev/null && gt "$a" "$b - 3" || fail "the recovery guard does not recover"
cmp_ "$T/g0.wav" "$T/g.wav" 0.49 >/dev/null && echo "   identical to the clean render before the NaN" || fail "guard changes the output before the NaN"
cmp_ "$T/g0.wav" "$T/g.wav" 0.6 0.49 >/dev/null && fail "the NaN hook did nothing (test not exercising the guard)" || echo "   differs from it after the NaN (the guard reset the engine)"
py -c "
import sys; sys.path.insert(0,'$TOOLS'); import numpy as np; from wavstats import read_wav, write_wav
r,x=read_wav('$T/steady.wav'); x=x.copy(); x[int(0.5*r),:]=np.nan; x[int(0.7*r),:]=np.inf; write_wav('$T/nanin.wav', r, x)"
for rate in 44100 48000; do   # the host's rate (44.1: through the input resampler)
    "$R" --plugin "$FX" --rate $rate --in "$T/nanin.wav" --out "$T/n.wav" --seconds 2 --params "0=0,3=0.8,7=0.5" >/dev/null
    fin "$T/n.wav" >/dev/null && gt "$(stat "$T/n.wav" 1.2 2.0 | cut -d' ' -f2)" -60 && echo "   $rate Hz host, NaN and inf samples in the input (Mix 50 %): output finite, still sounding" || fail "host NaN input latches at $rate"
done

echo "## 20. Spec v1.7 Outputs: Out > Aux / Odd > Even and Spread away from their defaults"
mkdir -p "$T/outputs"
py "$here/tests/outputs_check.py" "$B" "$T/outputs" > "$T/outputs.log" 2>&1 || fail "outputs checks (tests/outputs_check.py)"
grep -v '^   ok ' "$T/outputs.log"; echo "$(grep -c '^   ok ' "$T/outputs.log") checks ok (the full list: tests/outputs_check.py)"

echo "## 21. Beans and Beans FX (design/beads/spec.md, acceptance checks)"
BI=$V/Beans.vst3; BX=$V/BeansFX.vst3
echo "-- 21a. Against upstream's own sound, sample by sample"
py "$here/tests/beads_reference.py" "$B" || fail "Beans differs from upstream"
echo "-- 21b. As a host sees them: seeds, saving, clocks, damaged states, random settings"
"$B/bin/Release/beads_tests" "$BI" "$BX" > "$T/beads.txt"; beads=$?
grep -v "^pass" "$T/beads.txt"
[ $beads -eq 0 ] || fail "beads_tests (see above)"
echo "-- 21c. A heap with old bytes in it (as section 0)"
MALLOC_MMAP_THRESHOLD_=200000000 MALLOC_PERTURB_=165 "$B/bin/Release/beads_tests" "$BI" "$BX" quick > "$T/beads.txt" || fail "beads_tests on a perturbed heap: $(grep FAIL "$T/beads.txt")"
echo "-- 21d. The texts worked out from the knobs"
texts() {   # plugin, params -> "Density, Size, Pitch"
    "$R" --plugin "$1" --out "$T/x.wav" --seconds 0.02 --params "$2" --state-out "$T/x.state" >/dev/null
    "$R" --plugin "$1" --out "$T/x.wav" --seconds 0.02 --preset "$T/x.state" --show-params | sort -n | sed -n 's/^  [024] [A-Z][a-z]* = \(.*\) ([0-9.]*)$/\1/p' | paste -sd, -
}
want() { [ "$1" = "$2" ] && echo "   $1" || fail "texts: $1, expected $2"; }
want "$(texts "$BX" "0=0.3,2=0,4=0")" "Even 40%,Rev 4.0 s,-24.0 st"
want "$(texts "$BX" "0=0.5,2=0.334,4=0.5")" "Middle,8 ms,+0.0 st"
want "$(texts "$BX" "0=0.79,2=0.5,4=1")" "Random 58%,33 ms,+24.0 st"
want "$(texts "$BX" "2=1")" "Random 60%,Delay,+0.0 st"
want "$(texts "$BI" "2=0.75")" "Random 60%,364 ms,+0.0 st"
if [ -d "$P1B/VST3/Release/Beans.vst3" ] || { [ -z "$P1B" ] && [ -d "$here/out/page1/VST3/Release/Beans.vst3" ]; }; then
    echo "-- 21e. Page-1 build: Patch"
    P1=${P1B:-$here/out/page1}
    "$P1/bin/Release/beads_tests" "$P1/VST3/Release/Beans.vst3" "$P1/VST3/Release/BeansFX.vst3" quick > "$T/beads.txt" || fail "beads_tests, page-1 build: $(grep FAIL "$T/beads.txt")"
    # Each setup must equal the same knobs set by hand.
    same() {   # plugin, Patch value, the knobs, more arguments
        name=$1 patch=$2 knobs=$3; shift 3
        "$R" --plugin "$P1/VST3/Release/$name.vst3" --tempo 120 --play-from 0 --out "$T/p.wav" --seconds 3 "$@" --params "47=$patch" >/dev/null
        "$R" --plugin "$P1/VST3/Release/$name.vst3" --tempo 120 --play-from 0 --out "$T/k.wav" --seconds 3 "$@" --params "$knobs" >/dev/null
        cmp_ "$T/p.wav" "$T/k.wav" >/dev/null || fail "$name Patch $patch is not $knobs"
    }
    in="--rate 44100 --in $T/steady.wav"
    b=$(n 3.5/34); e=$(n 11.5/34); s=$(n 14.5/34)
    # shellcheck disable=SC2086
    {
        same BeansFX $(n 1/11) "9=0.85" $in
        same BeansFX $(n 2/11) "12=0.2" $in
        same BeansFX $(n 3/11) "24=$(n 2/8),25=$(n 1/6),26=$b,9=0.8" $in
        same BeansFX $(n 4/11) "24=$(n 2/8),25=1,26=$e,9=0.9" $in
        same BeansFX $(n 5/11) "44=$(n 3/8),12=1" $in --notes "60:0.5:2:1"
        same BeansFX $(n 6/11) "28=1,10=0.8" $in
        same BeansFX $(n 7/11) "16=1,17=$s,8=1" $in
        same BeansFX $(n 8/11) "16=0.5,8=0" $in --notes "60:0.5:2:1"
        same BeansFX $(n 9/11) "18=1,19=$b" $in
        same BeansFX $(n 10/11) "15=0.6" $in
        same BeansFX 1 "13=0" $in
        same Beans $(n 1/9) "9=0.8" --notes "60:0.1:2:1"
        same Beans $(n 2/9) "12=0.2" --notes "60:0.1:2:1"
        same Beans $(n 3/9) "24=$(n 2/7),25=$(n 1/6),26=$b,9=0.8" --notes "60:0.1:2:1"
        same Beans $(n 4/9) "24=$(n 3/7),9=1,44=$(n 37/73)" --notes "60:0.1:2:1"
        same Beans $(n 5/9) "28=$(n 6/7),10=0.75" --notes "60:0.1:2:0.5"
        same Beans $(n 6/9) "16=1,17=$s,8=1" --notes "60:0.1:2:1"
        same Beans $(n 7/9) "46=1,16=0,8=1" --notes "60:0.1:2:1"
        same Beans $(n 8/9) "15=0.6" --notes "60:0.1:2:1"
        same Beans 1 "13=0" --notes "60:0.1:2:1"
    }
    echo "   20 setups, each compared with its knobs"
fi
echo "## 22. Clowns and Clowns FX: against the firmwares, then behaviour, state, extremes"
LAB_TEST_WANDER_SEED=12345 py "$here/tests/clowns_fidelity.py" "$B" || fail "Clowns differs from the firmwares (tests/clowns_fidelity.py)"
cp1=${P1B:-$here/out/page1}; [ -d "$cp1/VST3/Release/Clowns.vst3" ] || cp1=""
LAB_TEST_WANDER_SEED=12345 py "$here/tests/clowns_checks.py" "$B" $cp1 || fail "Clowns checks (tests/clowns_checks.py)"

rm -rf "$T"
[ $status -eq 0 ] && echo "ALL PLUG-IN CHECKS PASSED" || echo "SOME PLUG-IN CHECKS FAILED"
exit $status
