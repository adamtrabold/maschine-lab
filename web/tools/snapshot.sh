#!/bin/sh
# Copies the plug-in engine sources and native binaries used by the web build / fidelity test.
set -eu
W=/home/claude/mplus/web; B=/home/claude/mplus/build
rm -rf "$W/snapshot" && mkdir -p "$W/snapshot" "$W/native"
cp -r "$B/plugins" "$B/common/mi" "$W/snapshot/"
(cd "$W/snapshot" && find . -type f ! -name SHA256SUMS ! -name TAKEN_AT | sort | xargs sha256sum > SHA256SUMS.tmp && mv SHA256SUMS.tmp SHA256SUMS && date -u > TAKEN_AT)
cp "$B/out/maschine-plus/bin/Release/vst3render" "$W/native/"
rm -rf "$W/native/"*.vst3 && cp -r "$B/out/maschine-plus/VST3/Release/"*.vst3 "$W/native/"
echo "snapshot: $(cat "$W/snapshot/TAKEN_AT")"
