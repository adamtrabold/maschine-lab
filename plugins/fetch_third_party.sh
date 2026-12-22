#!/usr/bin/env bash
# Fetch the pinned third-party sources into plugins/third_party (not committed).
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p third_party; cd third_party
get() { [ -d "$1" ] || git clone -q "$2" "$1"; git -C "$1" checkout -q "$3"; }
get eurorack https://github.com/pichenettes/eurorack.git f4cfa7697095a28d292bff758beb51deb49b5a86
git -C eurorack submodule update -q --init stmlib   # pinned e3bd7c9
get parasites https://github.com/mqtthiqs/parasites.git 32fa66f5acce1bff2f0a7bdd041e29bad3222557
get vst3sdk https://github.com/steinbergmedia/vst3sdk.git 3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96
git -C vst3sdk submodule update -q --init base cmake pluginterfaces public.sdk
get speexdsp https://github.com/xiph/speexdsp.git 7a158783df74efe7c2d1c6ee8363c1e695c71226
get maschine-plus-sdk-examples https://github.com/NativeInstruments/maschine-plus-sdk-examples 37877fba11a9b642ad07c415364d42f88e3e7d39
echo "third_party ready (zig toolchain: pip install ziglang; see toolchain/)"
