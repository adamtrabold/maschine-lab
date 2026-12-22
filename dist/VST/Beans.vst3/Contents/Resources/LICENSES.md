# Licenses and pinned sources

Everything the plug-ins are built from, with the exact upstream commits. All checkouts are in
`third_party/` (cloned 2026-12-18, unmodified).

| Component | What we use | Source, commit | License |
|---|---|---|---|
| Mutable Instruments eurorack | `plaits/dsp/**`, `plaits/resources.cc`, `rings/dsp/*.cc`, `rings/resources.cc`, `marbles/random/lag_processor.cc`, `marbles/resources.cc` (Wander's shape) (compiled unmodified, `-DTEST`) | github.com/pichenettes/eurorack @ `f4cfa7697095a28d292bff758beb51deb49b5a86` (2026-10-12) | MIT (STM32 projects), © Emilie Gillet |
| Mutable Instruments eurorack, Beads | `beads/dsp/*.cc`, `beads/gain_control.cc`, `beads/resources.cc` and the headers they include (compiled unmodified, `-DTEST`; `upstream/beads_shim/` stands in for one driver header and for stmlib's `utils/random.h`); Beans FX also uses `rings/dsp/onset_detector.h` | same commit | MIT, © Emilie Gillet |
| Clouds (same repository) | `clouds/dsp/*.cc`, `clouds/dsp/pvoc/*.cc`, `clouds/resources.cc`, headers (compiled unmodified, `-DTEST`) for Clowns; `upstream/shim/clouds/dsp/window.h` (ours) wraps one header | eurorack commit above | MIT, © Emilie Gillet |
| Parasites | `clouds/dsp/*.cc`, `clouds/dsp/pvoc/*.cc`, `clouds/resources.cc`, headers (compiled unmodified, `-DTEST -Dclouds=clouds_parasites`) for Clowns' Parasites modes | github.com/mqtthiqs/parasites @ `32fa66f5acce1bff2f0a7bdd041e29bad3222557` (2021-02-18) | MIT (STM32 projects), © Emilie Gillet; firmware by Matthias Puech |
| stmlib | `stmlib/dsp/units.cc`, `stmlib/dsp/atan.cc`, `stmlib/utils/random.cc`, headers | github.com/pichenettes/stmlib @ `e3bd7c9cc00e4364166f9905c0509b6ffd0535ec` (the submodule commit eurorack pins) | MIT, © Emilie Gillet |
| Steinberg VST3 SDK | `base`, `pluginterfaces`, `public.sdk`, `cmake` (plus validator, moduleinfotool for checks) | github.com/steinbergmedia/vst3sdk tag `v3.8.1_build_84` @ `3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96` | MIT, © Steinberg Media Technologies GmbH |
| NI Maschine+ SDK examples | `cmake/`, `common/dsp`, `common/vst`, `tools/vst3render` (we added transport options), `tools/wavstats.py`, `tests/common_tests.cpp` (copied into this tree; files we changed say "Modified 2026-12-18") | github.com/NativeInstruments/maschine-plus-sdk-examples @ `37877fba11a9b642ad07c415364d42f88e3e7d39` (2026-12-16) | MIT, © inMusic NI GmbH |
| SpeexDSP resampler | `libspeexdsp/resample.c` (float, SSE) — sample-rate conversion 48 kHz ↔ host rate | github.com/xiph/speexdsp @ `7a158783df74efe7c2d1c6ee8363c1e695c71226` | BSD-3-Clause, © Xiph.Org Foundation, Jean-Marc Valin, Analog Devices, CSIRO |
| LLVM libc++ / libc++abi / libunwind | statically linked into each plug-in by `zig c++` | zig 0.17.1 (pip `ziglang`), clang 22.1.8 | Apache-2.0 WITH LLVM-exception (no attribution needed in binaries) |
| glibc | dynamically linked (the device's own) | — | LGPL-2.1+ (not distributed) |

Code written for this project (`common/mi/`, `plugins/`, `upstream/`, `tools/mi_render`,
`tools/check_so.sh`, `tools/pitch.py`, `tools/compare.py`, `tools/steps.py`, `tools/package.sh`, `tests/mi_tests.cpp`,
`tests/plugin_checks.sh`, `toolchain/`): MIT.

Not used: upstream's desktop test drivers `plaits/test/plaits_test.cc` and `rings/test/rings_test.cc`
(GPL-3), and `clouds/test/clouds_test.cc` of Clouds and Parasites (MIT, not needed). `tools/mi_render` was written from scratch from the firmware files (`plaits.cc`, `ui.cc`,
`rings.cc`, `cv_scaler.cc`), which are MIT.

## Mutable Instruments' guidelines for derivative works (eurorack/README.md)

> **Mutable Instruments is a registered trademark.**
> The name "Mutable Instruments" should not be used on any of the derivative works you create from these files.
> We do not recommend you to keep the original name of the Mutable Instruments module for your derivative works.

Owner decision (2026-12-18, verbatim): "lets name these rings and plaits direclty instead of these
new names. mutable is open source and ill change before i actually put it on the maschine or
publish it". So the first private test builds were called "Plaits", "Rings" and "Rings FX" (vendor
"WIP Lab"), against the recommendation above. Owner decision (2026-12-21, verbatim): "Change names
of. plaits to plates, and rings to frings", and "Frings FX": since then they are **Plates** (a port
of Mutable Instruments Plaits), **Frings** and **Frings FX** (ports of Mutable Instruments Rings).
**Beans** and **Beans FX** (ports of Mutable Instruments Beads): "Great let’s change the name from beads to
beans". "Mutable Instruments" is not used in their names.

## Notices that ship with the binaries

The MIT and BSD licenses above require their copyright notice and permission text to accompany
copies. `tools/package.sh` puts this file and `THIRD-PARTY-LICENSES.txt` (the full texts, taken from
the checkouts in `third_party/`) into each bundle's `Contents/Resources/`.
