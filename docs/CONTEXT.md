# Maschine+ Plaits/Rings plug-ins — shared context (2026-12-18)

## Owner's words
- "the ones im most interested in ... getting mutable instruments stuff in there (closer to source is fine)"
- "i'd say plaits and rings are top (i use them a ton on my eurorack)"
- "i dont want to do any of this myself, and i want everything to live in the file so i can share it"
- "i havent updated yet but yes im fine with the unlock go ahead and spin up a team(s) to tackle this and i can test once i get it rolling"

## Platform facts (Maschine+ OS 2.4, NI docs: https://docs.native-instruments.com/online-guides/maschine-plus-manual/en/maschine-plus-lab)
- Loads third-party Linux x86-64 VST3 and VST2 plug-ins from SD card `Native Instruments/VST`, after a one-time unlock, Custom VSTs on, RESCAN. LIST shows failures.
- Must target glibc 2.35 or older. CPU: Intel Atom E3940 (Apollo Lake, 4 cores, 1.6/1.8 GHz), NO AVX — SSE up to SSE4.2 only.
- No plug-in GUI is ever shown: "it shows the parameters on its knobs and displays." Knobs show parameters "in their order"; names, units, display texts come from the plug-in's parameter table. NI's examples have exactly 8 params = one page of 8 knobs. Whether a non-NKS plug-in gets more than one page is UNKNOWN. NKS (named, grouped pages, presets) is via partner programs.
- Instruments appear with instruments, effects with effects (VST3 category). NI example "Zacken" = 8-voice synth using pressure per note; "Spur" = stereo delay.
- NI SDK = cross toolchain for "NativeOS"; example = one CMake project building two VST3 plug-ins with Steinberg VST3 SDK (MIT).
- MCP server on device (port 3019) can load plug-ins and set parameters; SSH root available.

## Source
- DSP: github.com/pichenettes/eurorack (plaits/, rings/) + github.com/pichenettes/stmlib. MIT. Do NOT modify upstream; shims separate. Upstream test drivers plaits_test.cc / rings_test.cc are GPL-3: don't copy.
- Mutable's README asks derivatives not to use the "Mutable Instruments" name and recommends not keeping module names. Final names = owner decision; use neutral working names until then.

## Lessons from the earlier reference harness (independently reviewed twice)
- Native rate 48 kHz; Plaits block 12, Rings block 24. Plaits DSP is tuned to kCorrectedSampleRate 47872.34 Hz → ~4.6 cents sharp at 48 kHz; a plug-in must correct for the host sample rate.
- Rings must be fed like firmware cv_scaler.cc with V/OCT unpatched: performance_state.tonic = note, performance_state.note = 0 (tonic alone sets sympathetic string pitch).
- Rings chord (model 4 / sympathetic quantized) derives from STRUCTURE: c = structure*10, hysteresis ±0.1 toward previous, round, clamp 0..10.
- Plaits trigger unpatched = free-running, LPG bypassed; 9 engines bypass LPG entirely (voice.cc).
- Rings fm_voice output has large asymmetry/DC; string_and_reverb some DC.
- x86 benchmark (relative): Plaits 16–121 ns/sample (fm heaviest); Rings 46–364 ns/sample (modal heaviest, poly 1 slowest).
