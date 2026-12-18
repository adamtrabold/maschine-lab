#!/bin/sh
# Copies the three built bundles into dist/ and makes one archive to share or copy to the SD card.
#   tools/package.sh [build dir]
# On the card, the .vst3 folders go into "Native Instruments/VST/" (see NOTES.md, "Install").
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
B=${1:-$here/out/maschine-plus}
rm -rf "$here/dist"
mkdir -p "$here/dist/VST"
for b in Plaits Rings RingsFX; do
    cp -r "$B/VST3/Release/$b.vst3" "$here/dist/VST/"
done
tp="$here/third_party"
{
    echo "== Mutable Instruments eurorack (Plaits, Rings) and stmlib: MIT, (c) Emilie Gillet"; echo
    cat "$tp/eurorack/stmlib/LICENSE"; echo
    sed -n '1,24p' "$tp/eurorack/plaits/dsp/voice.cc"; echo
    echo "== Steinberg VST3 SDK"; echo; cat "$tp/vst3sdk/LICENSE.txt"; echo
    echo "== NI Maschine+ SDK examples"; echo; cat "$tp/maschine-plus-sdk-examples/LICENSE.txt"; echo
    echo "== SpeexDSP"; echo; cat "$tp/speexdsp/COPYING"; echo
} > "$here/dist/THIRD-PARTY-LICENSES.txt"
# The notices travel inside each bundle, so that "Native Instruments/VST/" holds only bundles.
for b in "$here"/dist/VST/*.vst3; do
    cp "$here/LICENSES.md" "$here/dist/THIRD-PARTY-LICENSES.txt" "$b/Contents/Resources/"
done
rm "$here/dist/THIRD-PARTY-LICENSES.txt"
(cd "$here/dist" && tar -czf plaits-rings-wip.tar.gz VST)
ls -la "$here/dist" "$here/dist/VST"
