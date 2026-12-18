#!/bin/sh
# End-to-end checks of the built plug-ins (spec v1 parameter tables), run on the build machine.
#   tests/plugin_checks.sh [build dir]      (default out/maschine-plus)
# Needs python3 with numpy. Exit status 0 = all passed.
#
# Normalized parameter values used below (index = parameter ID, see the *Params.h tables):
#   Plaits: 0 Engine (e/23), 1 Harmonics, 2 Timbre, 3 Morph, 4 Mode (Ping 0, Gate .5, Drone 1),
#            5 Decay, 6 Timbre Env, 7 Morph Env, 8 LPG Colour, 9 Pitch Env, 10 Voices (Mono 0,
#            Legato .2, 2 .4, 4 .6, 6 .8, 8 1), 11 Velocity, 12 Pressure ((x+1)/2), 13 Out>Aux,
#            14 Tune ((st+12)/24), 15 Bend (st/24), 16 Glide (s)
#   Rings:   0 Model (m/11), 1 Structure (x/0.9995), 2 Brightness, 3 Damping, 4 Position,
#            5 Polyphony ((n-1)/3), 6 Velocity, 7 Pressure, 8 Vel Target (Strike 0, Bright .5,
#            Off 1), 9 Tune ((st+24)/48), 10 Bend
#   Rings FX: 0 Model (m/5), 1-4 as Rings, 5 Note ((n-12)/60), 6 Input ((dB+24)/48), 7 Mix,
#            8 Polyphony, 9 Fine, 10 Bend
#   Rings / Rings FX 16: Clip (Off 0, On 1)
#            Plaits 17-21 / Rings 11-15 / Rings FX 11-15: Wander, W Clock (Tempo 0, Free .5,
#            Note 1), W Div (index/16; 1 bar = 3/16, 1/8 = 11/16), W Rate (log 0.02..20 Hz), W Steps
#   hidden:  65536 pitch bend, 65537 mod wheel (CC1), 65538 channel pressure
set -u
# Wander's random sequence is fixed in tests (Wander.h, wanderSeed), so every run is the same.
export LAB_TEST_WANDER_SEED=${LAB_TEST_WANDER_SEED:-12345}
here=$(cd "$(dirname "$0")/.." && pwd)
B=${1:-$here/out/maschine-plus}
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
PV=$V/Plaits.vst3; RR=$V/Rings.vst3; FX=$V/RingsFX.vst3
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
for e in 0 2 7 8 14 15 16 21; do for mode in 0 0.5 1; do
    pert "Plaits engine $e mode $mode" --rate 44100 --seconds 0.6 --plugin "$PV" --params "0=$(n $e/23),4=$mode,10=0.6" --notes "48:0:0.4:1,55:0.1:0.4:0.7"
done; done
for m in $(seq 0 11); do
    pert "Rings model $m" --rate 44100 --seconds 0.6 --plugin "$RR" --params "0=$(n $m/11),5=1" --notes "48:0:0.4:1,55:0:0.4:0.7,64:0.1:0.4:1"
done
for m in 0 1 2 3 4 5; do
    pert "Rings FX model $m" --rate 44100 --seconds 0.6 --in "$T/exc_44100.wav" --plugin "$FX" --params "0=$(n $m/5)"
done
echo "perturbed heap: Plaits 8 engines x 3 modes, Rings 12 models, Rings FX 6 models"
if command -v valgrind >/dev/null; then
    for p in "Plaits:0=$(n 7/23),4=1" "Plaits:0=$(n 8/23),4=0.5" "Rings:0=$(n 6/11),5=1" "Rings:0=$(n 3/11)" "RingsFX:0=1.0"; do
        name=${p%%:*}; params=${p#*:}
        in=""; [ "$name" = RingsFX ] && in="--in $T/exc_44100.wav"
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
    cmp_ "$T/ref.wav" "$T/plg.wav" "$5" "$6" >/dev/null || { fail "Plaits $1"; cmp_ "$T/ref.wav" "$T/plg.wav" "$5" "$6"; }
}
# 0.9 s: before a released voice is parked (then the plug-in outputs 0, the DSP its 1-LSB DC).
for e in $(seq 0 23); do pv "Ping vel 0% engine $e" "--engine $e --gate 0.7" "0=$(n $e/23),11=0" "48:0:0.7:1" 0.9 0; done
echo "Plaits Ping, Velocity 0% (= the module's unpatched-LEVEL ping): 24 engines compared"
for e in 0 2 8 14 15 19 21 23; do
    pv "Ping vel 100% engine $e" "--engine $e --gate 0.7 --level 0.7 --level-pulse 8" "0=$(n $e/23)" "48:0:0.7:0.7" 0.9 0
    pv "Gate engine $e" "--engine $e --gate 0.7 --level 0.7" "0=$(n $e/23),4=0.5" "48:0:0.7:0.7" 0.9 0
    pv "Drone engine $e" "--engine $e --unpatched" "0=$(n $e/23),4=1" "48:0:1.2:1" 1.0 0.01
done
echo "Plaits Ping+velocity (LEVEL pulse), Gate (LEVEL held), Drone (TRIG unpatched, after the 5 ms fade): 8 engines each"
for m in $(seq 0 11); do
    mm=$m; ee=""; [ $m -ge 6 ] && { mm=$((m - 6)); ee="--easter"; }
    for poly in 1 2 4; do
        "$M" rings --out "$T/ref.wav" --seconds 1.5 --model $mm $ee --poly $poly --note 48 --tonic 60 --strum 0,0.5 $RRDEF
        "$R" --rate 48000 --block 128 --out "$T/plg.wav" --seconds 1.5 --plugin "$RR" \
            --params "0=$(n $m/11),5=$(n "($poly-1)/3"),8=1.0" --notes "48:0:0.2:1,48:0.5:0.2:1" >/dev/null
        cmp_ "$T/ref.wav" "$T/plg.wav" >/dev/null || { fail "Rings model $m poly $poly"; cmp_ "$T/ref.wav" "$T/plg.wav"; }
    done
done
echo "Rings (V/OCT-patched feed, Vel Target Off): 12 models x polyphony 1/2/4 compared"
for m in 0 2; do   # Strike: click = 0.6 (Velocity) x 1.0 (velocity) x 20 (kStrikeGain)
    "$M" rings --out "$T/ref.wav" --seconds 1.5 --model $m --poly 2 --note 48 --tonic 60 --strum 0 --strike 12 $RRDEF
    "$R" --rate 48000 --block 128 --out "$T/plg.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11)" --notes "48:0:0.2:1" >/dev/null
    cmp_ "$T/ref.wav" "$T/plg.wav" >/dev/null || { fail "Rings Strike model $m"; cmp_ "$T/ref.wav" "$T/plg.wav"; }
done
echo "Rings Vel Target Strike: models 0, 2 compared"
for m in 0 1 2 3 4 5; do
    "$M" rings --out "$T/ref.wav" --seconds 1.5 --model $m --note 36 --in "$T/exc_48000.wav" $RRDEF
    "$R" --rate 48000 --block 128 --in "$T/exc_48000.wav" --out "$T/plg.wav" --seconds 1.5 --plugin "$FX" --params "0=$(n $m/5)" >/dev/null
    cmp_ "$T/ref.wav" "$T/plg.wav" 0 0 24 >/dev/null || { fail "Rings FX model $m"; cmp_ "$T/ref.wav" "$T/plg.wav" 0 0 24; }
done
echo "Rings FX (Mix 100%), 6 models: identical after the reported 24-sample latency"
for r in 48000:24 44100:110; do
    rate=${r%:*}; lag=${r#*:}
    "$R" --rate $rate --block 128 --in "$T/exc_$rate.wav" --out "$T/plg.wav" --seconds 1.5 --plugin "$FX" --params "7=0" >/dev/null
    cmp_ "$T/exc_$rate.wav" "$T/plg.wav" 0 0 $lag || fail "Rings FX Mix 0% at $rate is not the input delayed by $lag"
done

echo "## 4. Pitch at 44.1 and 48 kHz"
f0() { py "$TOOLS/pitch.py" "$@" | sed 's/.*f0 \([0-9.]*\) Hz.*/\1/'; }
cents() { py -c "import math; print('%+.3f' % (1200*math.log2(($1)/($2))))"; }
okc() { py -c "import sys; sys.exit(0 if abs($1) < 0.5 else 1)"; }
for rate in 44100 48000; do
    # Plaits: Additive (12), Harmonics 0 -> energy on harmonic 12 of the note. A4 -> 5280 Hz.
    for tune in 0 12; do
        "$R" --rate $rate --out "$T/p.wav" --seconds 3 --plugin "$PV" --params "0=$(n 12/23),1=0,5=1,4=0.5,14=$(n "($tune+12)/24")" --notes "69:0:3:1" >/dev/null
        f=$(f0 "$T/p.wav" 0.5 2.5 1000); want=$(n "5280*2**($tune/12)"); c=$(cents $f $want)
        echo "Plaits $rate Hz, A4, Tune $tune: $f Hz ($c cents from $want)"; okc $c || fail "Plaits pitch $rate tune $tune"
    done
    "$R" --rate $rate --out "$T/p.wav" --seconds 3 --plugin "$PV" --params "0=$(n 12/23),1=0,5=1,4=0.5,65536=1.0" --notes "69:0:3:1" >/dev/null
    f=$(f0 "$T/p.wav" 0.5 2.5 1000); c=$(cents $f "5280*2**(2/12)"); echo "Plaits $rate Hz, A4 + bend up (range 2): $f Hz ($c cents)"; okc $c || fail "Plaits bend"
    # Rings modal: the played pitch is the MIDI note whatever Tune is (Tune moves the tonic only).
    for tune in 0 7; do
        "$R" --rate $rate --out "$T/r.wav" --seconds 3 --plugin "$RR" --params "3=0.9,8=1,9=$(n "($tune+24)/48")" --notes "69:0.1:2:1" >/dev/null
        f=$(f0 "$T/r.wav" 0.3 2.5 100); c=$(cents $f 440); echo "Rings $rate Hz, A4, Tune $tune: $f Hz ($c cents)"; okc $c || fail "Rings pitch $rate tune $tune"
    done
    # Rings FX modal, Note A4 (69), struck by the input bursts.
    "$R" --rate $rate --in "$T/exc_$rate.wav" --out "$T/f.wav" --seconds 1.5 --plugin "$FX" --params "3=0.9,5=$(n 57/60)" >/dev/null
    f=$(f0 "$T/f.wav" 0.15 0.75 100); c=$(cents $f 440); echo "Rings FX $rate Hz, Note A4: $f Hz ($c cents)"; okc $c || fail "Rings FX pitch $rate"
done

echo "## 5. Host block size does not change the output"
for rate in 48000 44100; do
    for blk in 17 128 1000; do
        "$R" --rate $rate --block $blk --out "$T/b$blk.wav" --seconds 1.5 --plugin "$PV" --params "0=0.3" --notes "60:0:1:1,64:0.31:1:0.5" >/dev/null
        "$R" --rate $rate --block $blk --in "$T/exc_$rate.wav" --out "$T/f$blk.wav" --seconds 1.5 --plugin "$FX" --params "7=0.7" >/dev/null
    done
    for blk in 17 1000; do
        cmp_ "$T/b128.wav" "$T/b$blk.wav" >/dev/null || fail "Plaits block $blk vs 128 at $rate"
        cmp_ "$T/f128.wav" "$T/f$blk.wav" >/dev/null || fail "Rings FX block $blk vs 128 at $rate"
    done
done
echo "Plaits and Rings FX: blocks of 17, 128, 1000 frames identical at 48 and 44.1 kHz"

echo "## 6. State: save, reload, same sound; lists saved by stable ID"
for p in "Plaits:0=$(n 14/23),2=0.8,4=0.5,10=1.0,13=0.4,16=0.2" "Rings:0=$(n 7/11),1=0.7,5=1.0,8=0.5,9=0.6" "RingsFX:0=1.0,5=0.4,6=0.7,7=0.5,9=0.8"; do
    name=${p%%:*}; params=${p#*:}
    in=""; [ "$name" = RingsFX ] && in="--in $T/exc_44100.wav"
    "$R" --rate 44100 $in --out "$T/s1.wav" --seconds 1.5 --plugin "$V/$name.vst3" --params "$params" --state-out "$T/$name.state" --notes "60:0:1:1,64:0:1:1,67:0.2:1:1" >/dev/null
    "$R" --rate 44100 $in --out "$T/s2.wav" --seconds 1.5 --plugin "$V/$name.vst3" --preset "$T/$name.state" --notes "60:0:1:1,64:0:1:1,67:0.2:1:1" >/dev/null
    cmp_ "$T/s1.wav" "$T/s2.wav" || fail "$name state round trip"
done
py -c "
import struct, sys
d=open('$T/Plaits.state','rb').read(); magic, ver, n = d[:4], *struct.unpack('<II', d[4:12])
vals={i: v for i, v in (struct.unpack('<Id', d[12+12*k:24+12*k]) for k in range(n))}
ok = round(vals[0]*1023)==14 and round(vals[4]*1023)==1 and round(vals[10]*1023)==5
print('Plaits state %s v%d: Engine stored as ID %d, Mode %d, Voices %d (stable IDs)' % (magic.decode(), ver, round(vals[0]*1023), round(vals[4]*1023), round(vals[10]*1023)))
sys.exit(0 if ok else 1)" || fail "stable IDs in the state"

echo "## 7. Headroom: Plaits, 8 voices, full velocity (spec: must not clip)"
worst=-200
for e in 0 2 8 10 14 16 21; do
    for oa in 0 1; do
        for mode in 0 0.5 1; do
            "$R" --rate 44100 --out "$T/h.wav" --seconds 1.5 --plugin "$PV" --params "0=$(n $e/23),4=$mode,10=1.0,13=$oa,1=0.9,2=0.9,3=0.9" \
                --notes "36:0:1:1,43:0:1:1,48:0:1:1,52:0:1:1,55:0:1:1,60:0:1:1,64:0:1:1,67:0:1:1" >/dev/null || fail "Plaits NaN"
            pk=$(stat "$T/h.wav" 0 1.5 | cut -d' ' -f1)
            worst=$(py -c "print(max($worst, $pk))")
        done
    done
done
echo "loudest of 42 renders (7 engines x Out/Aux x 3 modes, 8 notes, velocity 1): $worst dBFS"
gt 0 "$worst" || fail "Plaits clipped"

echo "## 8. Modes and velocity"
for mode in "Ping:0" "Gate:0.5" "Drone:1"; do
    name=${mode%%:*}; v=${mode#*:}
    "$R" --rate 44100 --out "$T/v1.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$v" --notes "48:0:0.5:1" >/dev/null
    "$R" --rate 44100 --out "$T/v2.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=$v" --notes "48:0:0.5:0.25" >/dev/null
    a=$(stat "$T/v1.wav" 0 0.5 | cut -d' ' -f2); b=$(stat "$T/v2.wav" 0 0.5 | cut -d' ' -f2)
    tail=$(stat "$T/v1.wav" 0.7 1.0 | cut -d' ' -f2)
    echo "Plaits $name: velocity 1 vs 0.25: $a vs $b dB RMS; 0.2-0.5 s after note-off: $tail dB"
    gt "$a" "$b + 3" || fail "Plaits $name velocity has no effect"
done
"$R" --rate 44100 --out "$T/v1.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),11=0" --notes "48:0:0.5:1" >/dev/null
"$R" --rate 44100 --out "$T/v2.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),11=0" --notes "48:0:0.5:0.25" >/dev/null
cmp_ "$T/v1.wav" "$T/v2.wav" >/dev/null && echo "Plaits Velocity 0%: velocity has no effect (module ping)" || fail "Plaits Velocity 0% not velocity-independent"
for vt in "Strike:0" "Bright:0.5" "Off:1"; do
    name=${vt%%:*}; v=${vt#*:}
    "$R" --rate 44100 --out "$T/v1.wav" --seconds 1 --plugin "$RR" --params "0=$(n 2/11),6=1,8=$v" --notes "48:0:0.2:1" >/dev/null
    "$R" --rate 44100 --out "$T/v2.wav" --seconds 1 --plugin "$RR" --params "0=$(n 2/11),6=1,8=$v" --notes "48:0:0.2:0.2" >/dev/null
    a=$(stat "$T/v1.wav" 0 0.5 | cut -d' ' -f2); b=$(stat "$T/v2.wav" 0 0.5 | cut -d' ' -f2)
    echo "Rings Vel Target $name (Velocity 100%, String): velocity 1 vs 0.2: $a vs $b dB RMS"
    if [ "$name" = Off ]; then cmp_ "$T/v1.wav" "$T/v2.wav" >/dev/null || fail "Rings Vel Target Off reacts to velocity"
    else gt "$a" "$b + 2" || fail "Rings Vel Target $name has no effect"; fi
done

echo "## 9. Pressure, channel pressure, mod wheel"
"$R" --rate 44100 --out "$T/p0.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=0.5,2=0.2" --notes "48:0:1:1" >/dev/null
"$R" --rate 44100 --out "$T/p1.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=0.5,2=0.2" --notes "48:0:1:1" --pressure "48:0.2:1.0" >/dev/null
"$R" --rate 44100 --out "$T/p2.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=0.5,2=0.2,65538=1.0@0.2" --notes "48:0:1:1" >/dev/null
"$R" --rate 44100 --out "$T/p3.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=0.5,2=0.2,12=0.5" --notes "48:0:1:1" --pressure "48:0.2:1.0" >/dev/null
"$R" --rate 44100 --out "$T/p4.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=0.5,3=0.2,65537=1.0@0.2" --notes "48:0:1:1" >/dev/null
"$R" --rate 44100 --out "$T/p5.wav" --seconds 1 --plugin "$PV" --params "0=$(n 8/23),4=0.5,3=0.2" --notes "48:0:1:1" >/dev/null
cmp_ "$T/p0.wav" "$T/p1.wav" 0.19 >/dev/null || fail "pressure changed the sound before it arrived"
cmp_ "$T/p0.wav" "$T/p1.wav" >/dev/null && fail "Plaits poly pressure has no effect" || echo "Plaits poly pressure changes the sound (from when it arrives)"
# (vst3render applies a timed parameter at the start of its host block, a poly-pressure event at
#  its sample, so the two renders are not compared with each other.)
cmp_ "$T/p0.wav" "$T/p2.wav" >/dev/null && fail "Plaits channel pressure has no effect" || echo "Plaits channel pressure changes the sound"
cmp_ "$T/p0.wav" "$T/p3.wav" >/dev/null && echo "Plaits Pressure 0%: pressure ignored" || fail "Plaits Pressure 0% still reacts"
cmp_ "$T/p5.wav" "$T/p4.wav" >/dev/null && fail "Plaits mod wheel has no effect" || echo "Plaits mod wheel (CC1) changes the sound"
"$R" --rate 44100 --out "$T/d0.wav" --seconds 2.5 --plugin "$RR" --params "3=0.3" --notes "48:0:2:1" >/dev/null
"$R" --rate 44100 --out "$T/d1.wav" --seconds 2.5 --plugin "$RR" --params "3=0.3" --notes "48:0:2:1" --pressure "48:0.05:1.0" >/dev/null
a=$(stat "$T/d0.wav" 1.5 2.5 | cut -d' ' -f2); b=$(stat "$T/d1.wav" 1.5 2.5 | cut -d' ' -f2)
echo "Rings: 1.5-2.5 s after the strike, no pressure vs full pressure (+40% to Damping): $a vs $b dB RMS"
gt "$b" "$a + 3" || fail "Rings pressure does not lengthen the ring"

echo "## 10. Voices, Legato, Glide, Peace models, Drone sustain"
"$R" --rate 44100 --out "$T/g.wav" --seconds 2 --plugin "$PV" --params "0=$(n 12/23),1=0,4=0.5,5=1,10=0.2,16=0.5" --notes "57:0:2:1,69:0.3:1.7:1" >/dev/null
f=$(f0 "$T/g.wav" 1.0 1.9 1000); c=$(cents $f 5280); echo "Plaits Legato + Glide 0.5 s, A3 -> A4: settles at $f Hz ($c cents)"; okc $c || fail "glide target"
f=$(f0 "$T/g.wav" 0.45 0.6 1000); echo "   mid-glide (0.45-0.6 s): $f Hz (between 2640 and 5280)"
py -c "import sys; sys.exit(0 if 2700 < $f < 5200 else 1)" || fail "no glide"
for m in 6 7 8 9 10 11; do
    "$R" --rate 44100 --out "$T/pc.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11)" --notes "48:0:1:1" >/dev/null || fail "Peace NaN"
    echo "Rings Peace model $m: $(stat "$T/pc.wav" 0 1.5) (peak dBFS, rms dB)"
done
"$R" --rate 44100 --out "$T/dr.wav" --seconds 3 --plugin "$PV" --params "0=$(n 21/23),4=1" --notes "36:0:2.5:1" >/dev/null
echo "Plaits Drone Kick: 2.0-2.4 s while held: $(stat "$T/dr.wav" 2.0 2.4); after release (2.6-3 s): $(stat "$T/dr.wav" 2.6 3.0)"
gt "$(stat "$T/dr.wav" 2.0 2.4 | cut -d' ' -f2)" -60 || fail "Drone kick does not sustain"

echo "## 11. Display texts that depend on other knobs (--show-params after a preset)"
show() { "$R" --rate 44100 --out "$T/x.wav" --seconds 0.1 --plugin "$1" --params "$2" --state-out "$T/x.state" >/dev/null
         "$R" --rate 44100 --out "$T/x.wav" --seconds 0.1 --plugin "$1" --preset "$T/x.state" --show-params | grep -E "$3"; }
show "$PV" "0=$(n 2/23),1=0.0" " 1 Harmonics"
show "$PV" "0=$(n 14/23),1=0.5" " 1 Harmonics"
show "$PV" "4=1" " (6 Timbre Env|7 Morph Env)"
show "$RR" "0=$(n 4/11),1=0.3" " 1 Structure"
show "$RR" "0=$(n 3/11),1=0.6" " 1 Structure"
show "$FX" "5=0.4" " 5 Note"

echo "## 12. Wander (spec v1.1)"
# Amount 0 % = bit-identical to no Wander, whatever the other four Wander controls and the transport.
for p in "Plaits:17:48:0:1:1" "Rings:11:48:0:1:1" "RingsFX:11:"; do
    name=$(echo $p | cut -d: -f1); w=$(echo $p | cut -d: -f2)
    in=""; notes="--notes 48:0:1:1"; [ "$name" = RingsFX ] && { in="--in $T/exc_44100.wav"; notes=""; }
    "$R" --rate 44100 $in --out "$T/w0.wav" --seconds 1.5 --plugin "$V/$name.vst3" $notes >/dev/null
    "$R" --rate 44100 $in --tempo 97 --play-from 1.3 --out "$T/w1.wav" --seconds 1.5 --plugin "$V/$name.vst3" \
        --params "$((w+1))=0.5,$((w+2))=1.0,$((w+3))=1.0,$((w+4))=1.0" $notes >/dev/null
    cmp_ "$T/w0.wav" "$T/w1.wav" >/dev/null && echo "$name: Wander 0 % with W Clock/Div/Rate/Steps changed and a running transport: identical" \
        || fail "$name Wander 0 % is not bit-identical"
    "$R" --rate 44100 $in --tempo 120 --play-from 0 --out "$T/w2.wav" --seconds 1.5 --plugin "$V/$name.vst3" \
        --params "$w=1.0,$((w+2))=$(n 11/16),$((w+4))=1.0" $notes >/dev/null
    cmp_ "$T/w0.wav" "$T/w2.wav" >/dev/null && fail "$name Wander 100 % has no effect" || echo "$name: Wander 100 % moves the sound"
done
# Tempo lock, heard in the audio: Plaits Drone, VA, Wander 100 %, W Steps 100 % (sample and hold
# on Timbre), W Div 1/8. Every brightness step must sit on the 1/8 grid of the song position.
wl() { "$R" --rate 44100 --block 128 "$@" --out "$T/wl.wav" --seconds 3 --plugin "$PV" \
        --params "0=$(n 8/23),4=1,17=1,19=$(n 11/16),21=1" --notes "48:0:3:1" >/dev/null; }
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
    --params "0=$(n 8/23),4=1,17=1,18=0.5,20=$(py -c 'import math; print(math.log(5/0.02)/math.log(1000))'),21=1" --notes "48:0:3:1" >/dev/null
echo "W Clock Free, W Rate 5 Hz: 0.2 s"
py "$TOOLS/steps.py" "$T/wl.wav" 0.0 0.2 || fail "Wander Free rate"
"$R" --rate 44100 --block 128 --out "$T/wl.wav" --seconds 5 --plugin "$PV" \
    --params "0=$(n 8/23),4=1,10=0,17=1,18=1,20=$(py -c 'import math; print(math.log(2/0.02)/math.log(1000))'),21=1" --notes "48:0:5:1,50:0.37:4.6:1" >/dev/null
echo "W Clock Note, W Rate 2 Hz, Mono: a step at the second note (0.37 s), then every 0.5 s from it"
py "$TOOLS/steps.py" "$T/wl.wav" 0.37 0.5 0.02 || fail "Wander Note mode"

echo "## 13. Host edge cases"
# Notes delivered in process() calls with 0 samples (a flush): the note-off must not be lost.
# The tail after the note-off must match the normal render's (a lost note-off would hold the
# Gate open at full level).
"$R" --rate 44100 --flush-events --out "$T/fl.wav" --seconds 2 --plugin "$PV" --params "0=$(n 8/23),4=0.5" --notes "48:0:0.5:1" >/dev/null
"$R" --rate 44100 --out "$T/nf.wav" --seconds 2 --plugin "$PV" --params "0=$(n 8/23),4=0.5" --notes "48:0:0.5:1" >/dev/null
"$R" --rate 44100 --out "$T/held.wav" --seconds 2 --plugin "$PV" --params "0=$(n 8/23),4=0.5" --notes "48:0:2:1" >/dev/null
a=$(stat "$T/fl.wav" 1.0 1.5 | cut -d' ' -f2); b=$(stat "$T/nf.wav" 1.0 1.5 | cut -d' ' -f2); c=$(stat "$T/held.wav" 1.0 1.5 | cut -d' ' -f2)
echo "Plaits Gate, 0.5-1 s after the note-off: note-off in a 0-sample call $a dB RMS, normal $b dB, note still held $c dB"
py -c "import sys; sys.exit(0 if abs($a - ($b)) < 1 else 1)" || fail "stuck note after a 0-sample note-off"
"$R" --rate 44100 --flush-events --out "$T/fl.wav" --seconds 1 --plugin "$RR" --params "8=1" --notes "48:0:0.5:1" >/dev/null
gt "$(stat "$T/fl.wav" 0 0.5 | cut -d' ' -f2)" -60 && echo "Rings: a note sent in a 0-sample call plays" || fail "Rings ignores a 0-sample note"
# A host that sends more samples than it announced (maxSamplesPerBlock 128, blocks of 1000).
"$R" --rate 44100 --block 128 --in "$T/exc_44100.wav" --out "$T/a128.wav" --seconds 1.5 --plugin "$FX" --params "7=0.6" >/dev/null
"$R" --rate 44100 --block 1000 --announce 128 --in "$T/exc_44100.wav" --out "$T/a1000.wav" --seconds 1.5 --plugin "$FX" --params "7=0.6" >/dev/null
cmp_ "$T/a128.wav" "$T/a1000.wav" >/dev/null && echo "Rings FX: blocks of 1000 after announcing 128: same output (processed in pieces, no allocation)" \
    || fail "Rings FX with oversize blocks"
# A reset (setProcessing/setActive off and on) leaves no old tail behind.
for p in "Plaits:0=$(n 20/23),4=1,5=1" "Rings:3=0.9" "RingsFX:3=0.9"; do
    name=${p%%:*}; params=${p#*:}
    in=""; [ "$name" = RingsFX ] && in="--in $T/exc_44100.wav"
    "$R" --rate 44100 $in --reactivate 0.5 --out "$T/re.wav" --seconds 1 --plugin "$V/$name.vst3" --params "$params" --notes "48:0:0.4:1" >/dev/null
    before=$(stat "$T/re.wav" 0.3 0.49 | cut -d' ' -f2); after=$(stat "$T/re.wav" 0.52 0.79 | cut -d' ' -f2)
    echo "$name: before the reset $before dB RMS, after it $after dB"
    gt -100 "$after" || fail "$name keeps its tail across a reset"
done

echo "## 14. Rings: notes played together (owner decision on B2)"
# Each note of a chord strikes its own resonator; Rings starts them 9 samples (0.19 ms) apart.
for m in 0 1 3; do
    for poly in 4; do
        "$R" --rate 44100 --out "$T/ct.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11),5=1,8=1" --notes "48:0.1:1:1,55:0.1:1:1,64:0.1:1:1" >/dev/null
        "$R" --rate 44100 --out "$T/cs.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11),5=1,8=1" --notes "48:0.1:1:1,55:0.12:1:1,64:0.14:1:1" >/dev/null
        py "$TOOLS/notelevels.py" "$T/ct.wav" 0.2 1.2 48 55 64 > "$T/ct.txt"
        py "$TOOLS/notelevels.py" "$T/cs.wav" 0.2 1.2 48 55 64 > "$T/cs.txt"
        py - "$T/ct.txt" "$T/cs.txt" "$m" <<'PY' || fail "Rings model $m: a note of the chord is missing"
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
echo "Rings hot Strike: peak with Clip On $on dBFS, Off $off dBFS (after DC removal)"
cmp_ "$T/c0.wav" "$T/c1.wav" >/dev/null && fail "Rings Clip makes no difference where Rings exceeds full scale"
cmp_ "$T/ref.wav" "$T/c1.wav" >/dev/null && echo "Rings Clip On == the DSP clipped at +-1.0 before DC removal (mi_render --clip), sample for sample" \
    || fail "Rings Clip On differs from the reference"
for m in 6 9; do
    "$R" --rate 44100 --out "$T/c1.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11)" --notes "48:0:1:1" >/dev/null
    "$R" --rate 44100 --out "$T/c0.wav" --seconds 1.5 --plugin "$RR" --params "0=$(n $m/11),16=0" --notes "48:0:1:1" >/dev/null
    pk=$(stat "$T/c0.wav" 0 1.5 | cut -d' ' -f1)
    echo "Rings Peace model $m (default Strike velocity): peak Clip On $(stat "$T/c1.wav" 0 1.5 | cut -d' ' -f1) dBFS, Off $pk dBFS"
    gt 0 "$pk" || fail "Rings Peace model $m goes over full scale (Strike click leaking through?)"
done
# Rings FX driven past full scale (REVIEW2): single-sample clicks of height 16 (+24 dB) into Modal,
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
echo "Rings FX hot input: the DSP itself peaks at $(stat "$T/raw.wav" 0 1.5 | cut -d' ' -f1) dBFS; plug-in peak Clip On $(stat "$T/c1.wav" 0 1.5 | cut -d' ' -f1) dBFS, Off $(stat "$T/c0.wav" 0 1.5 | cut -d' ' -f1) dBFS (after DC removal)"
gt "$(stat "$T/raw.wav" 0 1.5 | cut -d' ' -f1)" 0 || fail "Rings FX clip test does not reach full scale"
cmp_ "$T/ref.wav" "$T/c1.wav" 0 0 24 >/dev/null && echo "Rings FX Clip On == the DSP clipped at +-1.0 before DC removal, sample for sample" || fail "Rings FX Clip On differs from the reference"
cmp_ "$T/ref.wav" "$T/c0.wav" 0 0 24 >/dev/null && fail "Rings FX Clip Off is clipped" || echo "Rings FX Clip Off: not clipped"
"$R" --rate 48000 --in "$T/hot.wav" --out "$T/c2.wav" --seconds 1.5 --plugin "$FX" --params "$HOT,7=0.5" >/dev/null
echo "Rings FX hot input, Mix 50 %, Clip On: peak $(stat "$T/c2.wav" 0 1.5 | cut -d' ' -f1) dBFS (the dry clicks are not clipped: wet only)"

rm -rf "$T"
[ $status -eq 0 ] && echo "ALL PLUG-IN CHECKS PASSED" || echo "SOME PLUG-IN CHECKS FAILED"
exit $status
