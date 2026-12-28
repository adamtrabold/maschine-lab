#!/bin/sh
# Copies every plug-in bundle the build made (<build dir>/VST3/Release/*.vst3) into the repo's
# dist/ and makes one archive to share or copy to the SD card. A new plug-in needs no change here.
#   plugins/tools/package.sh [build dir]     (any folder; default plugins/out/maschine-plus)
# On the card, the .vst3 folders go into "Native Instruments/VST/" (see archive/plugins/NOTES.md, "Install").
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)      # plugins/
dist=$(cd "$here/.." && pwd)/dist           # the repo's top-level dist/
B=${1:-$here/out/maschine-plus}
export LC_ALL=C                             # the same bundle order everywhere
set -- "$B"/VST3/Release/*.vst3
[ -d "$1" ] || { echo "package.sh: no bundles in $B/VST3/Release (build first)" >&2; exit 1; }
rm -rf "$dist"
mkdir -p "$dist/VST"
for b in "$@"; do
    cp -r "$b" "$dist/VST/"
done
tp="$here/third_party"
{
    echo "== Mutable Instruments eurorack (Plaits, Rings, Beads, Clouds) and stmlib: MIT, (c) Emilie Gillet"; echo
    cat "$tp/eurorack/stmlib/LICENSE"; echo
    sed -n '1,24p' "$tp/eurorack/plaits/dsp/voice.cc"; echo
    echo "== Parasites (Clouds firmware by Matthias Puech, in Clowns): MIT"; echo
    sed -n '/^License$/,$p' "$tp/parasites/README.md"; echo
    sed -n '1,24p' "$tp/parasites/clouds/dsp/random_oscillator.h"; echo
    echo "== Steinberg VST3 SDK"; echo; cat "$tp/vst3sdk/LICENSE.txt"; echo
    echo "== NI Maschine+ SDK examples"; echo; cat "$tp/maschine-plus-sdk-examples/LICENSE.txt"; echo
    echo "== SpeexDSP"; echo; cat "$tp/speexdsp/COPYING"; echo
} > "$dist/THIRD-PARTY-LICENSES.txt"
# The notices travel inside each bundle, so that "Native Instruments/VST/" holds only bundles.
for b in "$dist"/VST/*.vst3; do
    cp "$here/LICENSES.md" "$dist/THIRD-PARTY-LICENSES.txt" "$b/Contents/Resources/"
done
rm "$dist/THIRD-PARTY-LICENSES.txt"
(cd "$dist" && tar -czf plates-frings-wip.tar.gz VST)
ls -la "$dist" "$dist/VST"
