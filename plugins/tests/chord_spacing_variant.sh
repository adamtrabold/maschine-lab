#!/bin/sh
# Builds Frings with the optional 3 ms gap between the strums of a chord
# (-DRESONATOR_CHORD_SPACING=144, see ResonatorConfig.h) and checks the coordinator's B2 test on
# it: a 3-note chord at Polyphony 4 has every note at its pitch, within 1 dB of the same notes
# played 20 ms apart. The default build (no gap) does not meet the 1 dB part; archive/plugins/NOTES.md, B2.
#   tests/chord_spacing_variant.sh      (needs the default build in out/maschine-plus for vst3render)
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
B=$here/out/chord-spacing-3ms
cmake --preset maschine-plus-zig -B "$B" -DRESONATOR_CHORD_SPACING=144 -DLAB_BUILD_TESTS=OFF >/dev/null
cmake --build "$B" --target Frings >/dev/null
R=$here/out/maschine-plus/bin/Release/vst3render
T=$(mktemp -d)
status=0
for m in 0 1 3; do
    nm=$(python3 -c "print($m/11)")
    "$R" --rate 44100 --out "$T/ct.wav" --seconds 1.5 --plugin "$B/VST3/Release/Frings.vst3" --params "0=$nm,5=1,8=1" --notes "48:0.1:1:1,55:0.1:1:1,64:0.1:1:1" >/dev/null
    "$R" --rate 44100 --out "$T/cs.wav" --seconds 1.5 --plugin "$B/VST3/Release/Frings.vst3" --params "0=$nm,5=1,8=1" --notes "48:0.1:1:1,55:0.12:1:1,64:0.14:1:1" >/dev/null
    python3 -I "$here/tools/notelevels.py" "$T/ct.wav" 0.2 1.2 48 55 64 > "$T/ct.txt"
    python3 -I "$here/tools/notelevels.py" "$T/cs.wav" 0.2 1.2 48 55 64 > "$T/cs.txt"
    python3 -I - "$T/ct.txt" "$T/cs.txt" "$m" <<'PY' || status=1
import sys
ok = True
for a, b in zip(open(sys.argv[1]), open(sys.argv[2])):
    n, lt, ft = a.split(); _, la, _ = b.split()
    f = 440 * 2 ** ((int(n) - 69) / 12)
    good = float(lt) > -60 and abs(float(ft) / f - 1) < 0.01 and abs(float(lt) - float(la)) <= 1.0
    ok = ok and good
    print("3 ms variant, model %s note %s: together %6.2f dB, 20 ms apart %6.2f dB, %+.2f dB %s" % (sys.argv[3], n, float(lt), float(la), float(lt) - float(la), "ok" if good else "FAIL"))
sys.exit(0 if ok else 1)
PY
done
rm -rf "$T"
exit $status
