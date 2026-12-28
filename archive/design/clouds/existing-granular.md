# Granular that already exists for the Maschine+ (2026-12-21)

The owner asked before choosing an effect: "Before I decide research how other maschine instruments handle granular synthesis — I think it has one?" Read from manuals, forum posts and source code. Nothing was run or heard, and nothing was tried on a device.

## Built in
Source: NI's MASCHINE MK3 manual, effect reference (read through a summariser). NI's compatibility list includes "Maschine Effects" for standalone use.
- **Grain Delay** (effect). Main page: Pitch, Size, Jitter, Reverse | Space, Density, Mod, Mix. Output page: Stereo. No freeze or tempo sync documented.
- **Grain Stretch** (effect). On, Stretch, Loop (1/16 steps), Pitch, Link, Size, Mix. Turning On buffers the next 32 sixteenths.
- **No granular instrument found** in the 2.0 to 2.4 changelogs or the compatibility list. Prism is a modal synth. NI's granular Kontakt instruments (Straylight, Pharlight, Ashlight) aren't on the standalone list.

## Made by others
- **Freezier** (Octobird, 2021): Reaktor Grain Cloud effect for the Maschine+, mapped. Licence not stated.
- **Unracked** (github.com/stevelittlefish/unracked-vst, 66ba703, GPL-3.0): VST3/CLAP of Clouds, Beads, Plaits, Rings, Braids, Elements. Linux build x86-64, glibc floor 2.35, no special CPU flags found. "Granular 1" = Clouds: an effect; four modes, four qualities, the Blend settings split, Freeze, save/load of the buffer; notes can set pitch and trigger, both off by default. Host order: Position, Size, Pitch, Density, Texture, Dry/Wet, Spread, Feedback | Reverb, Freeze, Mode, Quality, In Gain... CV jacks are plain parameters: no LFOs or ADSR.
- **ResonatorIntoTexture** (github.com/eloyplatas/ResonatorIntoTexture, fade4df, AGPL-3.0): one patchable plug-in with Marbles, Plaits, Rings and Clouds + Parasites (Resonestor, Oliverb included).
- An Elektronauts post lists Unracked as usable on the Maschine+. No report found of anyone actually running either one there. Both have their own graphic panels, so they may need display libraries the device lacks: unknown.

## What it means
- Plain Clouds exists already, free. Concept 1 on its own overlaps it most.
- Not found anywhere: an LFO and source per input, freezing in time or in gaps, a pad-played drone with Resonestor over it, knob pages laid out for the device.
- Trying Granular 1 on the owner's unit would also answer our open device questions (pages past 1, MIDI into effects, CPU).
- GPL and AGPL code can't be copied into our MIT code. Its `docs/upstream.md` lists more upstream Clouds faults worth checking for ourselves from the original code: a 32-bit shift and runaway search in the correlator, a grain-envelope over-read, NaN recovery.
