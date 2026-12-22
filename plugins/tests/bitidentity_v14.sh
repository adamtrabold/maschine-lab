#!/bin/sh
# Spec v1.4 hard requirement: with every new control at its default, the output is bit-identical
# to the v1.3 build. Renders the same settings with the v1.3 bundles (out/baseline-v13) and the
# current ones and compares the WAV files byte for byte.
#   tests/bitidentity_v14.sh [build dir] [baseline dir]
# Expected differences (by design, spec v1.4) are rendered too but reported separately:
#   - Plates chord engines at the same Harmonics value (the 17-chord JON table); compared instead
#     through a v1.3 save loaded into v1.4 (the chord remap), which must be identical.
#   - The strip (CC1) on Plates chord engines and on the Frings chord models (it steps chords).
set -u
export LAB_TEST_WANDER_SEED=${LAB_TEST_WANDER_SEED:-12345}
here=$(cd "$(dirname "$0")/.." && pwd)
B=${1:-$here/out/maschine-plus}
OLD=${2:-$here/out/baseline-v13}
R=$B/bin/Release/vst3render
V=$B/VST3/Release
T=$(mktemp -d)
n() { python3 -I -c "print($1)"; }
same=0; diff=0; bydesign=0; clipped=0; status=0

# both name "old params" "new params" args...   (params: v1.3 normalized values, v1.4 ones)
both() {
    name=$1; po=$2; pn=$3; shift 3
    oldname=$(echo "$name" | sed -e s/Plates/Plaits/ -e s/Frings/Rings/)   # the v1.3 bundles have the names before the rename
    rm -f "$T/a.wav" "$T/b.wav"
    "$OLD/vst3render" --plugin "$OLD/$oldname.vst3" "$@" --params "$po" --out "$T/a.wav" >/dev/null 2>"$T/err" || { cat "$T/err"; status=1; }
    "$R" --plugin "$V/$name.vst3" "$@" --params "$pn" --out "$T/b.wav" >/dev/null 2>"$T/err" || { cat "$T/err"; status=1; }
    [ -s "$T/a.wav" ] && [ -s "$T/b.wav" ] || { echo "RENDER FAILED: $name $*"; status=1; diff=$((diff + 1)); return; }
    if cmp -s "$T/a.wav" "$T/b.wav"; then same=$((same + 1))
    elif [ "${EXPECT:-0}" = 1 ]; then bydesign=$((bydesign + 1))
    elif [ "${EXPECT:-0}" = clip ]; then clipped=$((clipped + 1))
    else diff=$((diff + 1)); echo "differs: $name [$pn] $*"; status=1; fi
}
# Plates Mode, normalized: v1.3 Ping 0 / Gate .5 / Drone 1; v1.4 Ping 0 / Gate 1/3 / Drone 2/3.
pmode() { case $1 in ping) echo "0 0";; gate) echo "0.5 $(n 1/3)";; drone) echo "1 $(n 2/3)";; esac; }
chord() { [ "$1" = 6 ] || [ "$1" = 7 ] || [ "$1" = 14 ]; }

IN44=$T/exc44.wav; IN48=$T/exc48.wav
python3 -I - "$IN44" "$IN48" <<'EOF'
import struct, sys, random
for path, rate in zip(sys.argv[1:], (44100, 48000)):
    random.seed(7); n = int(rate * 2.0); s = [0.0] * n
    for k in range(8):   # 8 noise bursts with decays
        at = int(rate * 0.25 * k)
        for i in range(int(rate * 0.03)):
            if at + i < n: s[at + i] += random.uniform(-0.5, 0.5) * (1 - i / (rate * 0.03))
    data = b''.join(struct.pack('<ff', v, v) for v in s)
    hdr = b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 3, 2, rate, rate * 8, 8, 32) + b'data' + struct.pack('<I', len(data))
    open(path, 'wb').write(hdr + data)
EOF

echo "== Plates: 24 engines x Ping/Gate/Drone x 44.1/48 kHz, chords, velocity, voices"
for e in $(seq 0 23); do
    chord $e && continue
    for m in ping gate drone; do
        set -- $(pmode $m)
        for rate in 44100 48000; do
            both Plates "0=$(n $e/23),4=$1,1=0.3,2=0.6,3=0.4" "0=$(n $e/23),4=$2,1=0.3,2=0.6,3=0.4" \
                --rate $rate --block 128 --seconds 1.2 --notes "48:0:0.6:1,55:0.2:0.6:0.6,60:0.4:0.5:0.3"
        done
    done
done
for e in 0 8 13 15 21; do
    set -- $(pmode gate)
    both Plates "0=$(n $e/23),4=$1,10=1,11=0.4,13=0.5,9=0.7,6=-0.4,7=0.5" "0=$(n $e/23),4=$2,10=1,11=0.4,13=0.5,9=0.7,6=-0.4,7=0.5" \
        --rate 44100 --block 64 --seconds 1.5 --notes "36:0:1:1,43:0.1:1:1,48:0.2:1:1,52:0.3:1:1,55:0.4:1:1,60:0.5:1:1"
    both Plates "0=$(n $e/23),10=0,16=0.3,14=0.7,15=0.5,65536=0.8@0.3,12=0.9" "0=$(n $e/23),10=0,16=0.3,14=0.7,15=0.5,65536=0.8@0.3,12=0.9" \
        --rate 48000 --block 32 --seconds 1.5 --notes "48:0:1:1,55:0.3:1:1" --pressure "55:0.4:0.8"
    both Plates "0=$(n $e/23),10=0.2,65537=0.7@0.2,65538=0.6@0.4" "0=$(n $e/23),10=0.2,65537=0.7@0.2,65538=0.6@0.4" \
        --rate 44100 --block 512 --seconds 1.2 --notes "48:0:1:1,50:0.5:0.6:1"
done
set -- $(pmode drone)
both Plates "0=$(n 8/23),4=$1,17=1,19=$(n 11/16),21=1" "0=$(n 8/23),4=$2,17=1,19=$(n 11/16),21=1" \
    --rate 44100 --block 128 --seconds 2 --tempo 120 --play-from 0.75 --notes "48:0:2:1"
both Plates "0=$(n 2/23),17=0.7,18=1,21=0.4,10=0.6" "0=$(n 2/23),17=0.7,18=1,21=0.4,10=0.6" \
    --rate 48000 --block 128 --seconds 2 --notes "48:0:1:1,52:0.4:1:1,55:0.8:1:1"
echo "Plates: $same identical, $diff different"

echo "== Plates chord engines: v1.3 saves (old chord table) loaded into v1.4 (JON table, remapped)"
cs=0; cd_=0
for e in 6 7 14; do
    for k in $(seq 0 10); do
        h=$(n "($k+0.5)/11")
        rm -f "$T/a.wav" "$T/b.wav"
        "$OLD/vst3render" --plugin "$OLD/Plates.vst3" --rate 44100 --block 128 --seconds 1.2 --params "0=$(n $e/23),1=$h" \
            --notes "48:0:0.8:1" --state-out "$T/old.state" --out "$T/a.wav" >/dev/null 2>&1
        "$R" --plugin "$V/Plates.vst3" --rate 44100 --block 128 --seconds 1.2 --preset "$T/old.state" \
            --notes "48:0:0.8:1" --out "$T/b.wav" >/dev/null 2>&1
        if [ -s "$T/a.wav" ] && cmp -s "$T/a.wav" "$T/b.wav"; then cs=$((cs + 1)); else cd_=$((cd_ + 1)); echo "DIFFERS: chord engine $e old chord $k"; status=1; fi
    done
done
echo "chord engines x 11 old chords: $cs identical through the v1.3 save, $cd_ different"
same=$((same + cs)); diff=$((diff + cd_))

echo "== Frings: 12 models x polyphony 1/2/4 x Vel Target, Tune, Bend, Pressure, Random Mod"
s0=$same; d0=$diff
for m in $(seq 0 11); do
    for poly in 1 2 4; do
        both Frings "0=$(n $m/11),5=$(n "($poly-1)/3")" "0=$(n $m/11),5=$(n "($poly-1)/3")" \
            --rate 44100 --block 128 --seconds 1.5 --notes "48:0:0.2:1,55:0:0.2:0.7,60:0:0.2:0.5,48:0.6:0.2:1"
    done
    both Frings "0=$(n $m/11),8=0.5,9=0.7,1=0.8,2=0.3,3=0.9,4=0.6" "0=$(n $m/11),8=0.5,9=0.7,1=0.8,2=0.3,3=0.9,4=0.6" \
        --rate 48000 --block 64 --seconds 1.5 --notes "48:0:0.2:1,53:0.3:0.2:0.5"
    both Frings "0=$(n $m/11),10=0.5,65536=0.9@0.3,7=0.2,65538=0.8@0.2" "0=$(n $m/11),10=0.5,65536=0.9@0.3,7=0.2,65538=0.8@0.2" \
        --rate 44100 --block 256 --seconds 1.5 --notes "48:0:0.2:1"
    both Frings "0=$(n $m/11),11=1,12=0.5,15=0.6" "0=$(n $m/11),11=1,12=0.5,15=0.6" \
        --rate 44100 --block 128 --seconds 1.5 --tempo 100 --play-from 0 --notes "48:0:0.2:1,55:0.5:0.2:1"
    # The strip: Position on the non-chord models (unchanged); chord models step chords (by design).
    if [ $m != 4 ] && [ $m -lt 6 ]; then
        both Frings "0=$(n $m/11),65537=0.8@0.2" "0=$(n $m/11),65537=0.8@0.2" --rate 44100 --block 128 --seconds 1.2 --notes "48:0:0.2:1,48:0.4:0.2:1"
    fi
done
echo "Frings: $((same - s0)) identical, $((diff - d0)) different"

echo "== Frings FX: 6 models x input, with and without MIDI, Mix, Note, Fine, Random Mod, 44.1/48 kHz"
s0=$same; d0=$diff
for m in $(seq 0 5); do
    for rate in 44100 48000; do
        in=$IN44; [ $rate = 48000 ] && in=$IN48
        both FringsFX "0=$(n $m/5)" "0=$(n $m/5)" --rate $rate --block 128 --seconds 2 --in "$in"
        # Input +4.8 dB on these noise bursts: at 48 kHz the samples stay <= 0.86 (identical); at 44.1
        # kHz the host -> 48 kHz input resampling reconstructs inter-sample peaks up to ~1.34, which the
        # REVIEW4 codec clip (input clamped to +-1 after the Input gain) now cuts: changed on purpose.
        x=0; [ $rate = 44100 ] && x=clip
        EXPECT=$x both FringsFX "0=$(n $m/5),5=0.6,6=0.6,7=0.5,9=0.3,8=1" "0=$(n $m/5),5=0.6,6=0.6,7=0.5,9=0.3,8=1" --rate $rate --block 96 --seconds 2 --in "$in"
        # MIDI into the effect: changed by design in spec v1.5 (onsets keep strumming, MIDI pitch
        # only while a key is held), so counted apart; it must differ from v1.3.
        EXPECT=1 both FringsFX "0=$(n $m/5),8=0.6" "0=$(n $m/5),8=0.6" --rate $rate --block 128 --seconds 2 --in "$in" --notes "48:0.1:0.2:1,55:0.5:0.2:1,60:0.5:0.2:1"
        both FringsFX "0=$(n $m/5),11=1,13=0.7,15=1" "0=$(n $m/5),11=1,13=0.7,15=1" --rate $rate --block 128 --seconds 2 --in "$in" --tempo 128 --play-from 2
    done
done
echo "Frings FX: $((same - s0)) identical, $((diff - d0)) different; with MIDI notes (v1.5 change): $bydesign of 12 differ by design"
echo "Frings FX: input above full scale after the Input gain (REVIEW4 codec clip): $clipped of 6 differ (44.1 kHz, Input +4.8 dB)"
[ $clipped = 6 ] || { echo "FAIL: expected the 6 hot-input renders to change"; status=1; }
[ $bydesign = 12 ] || { echo "FAIL: the v1.5 MIDI change does not show in all 12 FX+MIDI renders"; status=1; }

echo "== Negative controls (differ by design in v1.4; also proves the comparison can see a difference)"
s0=$same; d0=$diff; st=$status
both Plates "0=$(n 6/23),1=0.5" "0=$(n 6/23),1=0.5" --rate 44100 --seconds 1 --notes "48:0:0.8:1"
both Frings "0=$(n 4/11),65537=0.5@0.1" "0=$(n 4/11),65537=0.5@0.1" --rate 44100 --seconds 1 --notes "48:0:0.2:1,48:0.4:0.2:1"
nd=$((diff - d0)); same=$s0; diff=$d0; status=$st
[ $nd = 2 ] && echo "both differ, as expected (JON chord table at the same Harmonics; strip steps Sym Chord's chords)" \
    || { echo "FAIL: negative controls: $nd of 2 differ"; status=1; }

echo "TOTAL: $same identical, $diff different (+ $bydesign FX+MIDI renders changed by spec v1.5, + $clipped hot-input FX renders changed by the REVIEW4 codec clip)"
rm -rf "$T"
exit $status
