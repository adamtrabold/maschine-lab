# Clouds: can we build it, and what limits the design?

**INTERIM, 2026-12-21.** Written mid-way so concept work can start. Numbers marked *measured* were run on our build machine and won't move much. Anything about the Maschine+ itself is an *estimate*: we can't measure it here. Still to come: Stretch's numbers, larger buffers, sample-rate delay, sanitizers, web build, Resonestor, drone, voices.

## Plain language

**It builds and runs.** Mutable's Clouds code compiles untouched with our tools, in one program with Plaits and Rings.

**One of the four modes is broken in the copy we use.** Stretch is completely silent. This is a real bug in Mutable's published code since March 2023: two people each removed one of two duplicate lines, and combining their changes removed both. A small fix outside their code looks possible; it isn't tested yet. **Any earlier finding that "Stretch never sustains" or "Stretch does nothing" came from this bug, so please ignore it.**

**Three modes are light. Spectral is light on average but lumpy.** It does nothing for 31 blocks, then a big calculation in one.

## What this means for the design

1. **Memory is short, and it's tied to quality** (measured): 1.0 s stereo, 1.9 s mono, 4.1 s stereo lo-fi, 7.4 s mono lo-fi. Longer memory is being tested.
2. **Changing quality always wipes the memory and drops Freeze.** So does moving into or out of Spectral. Switching between Granular, Stretch and Looping keeps both.
3. **Those wiping changes aren't smooth.** Spectral takes about 72 ms before any sound returns. After a quality change the recording has to fill again, so Granular took 0.3 to 1.6 s to come back. Some changes click.
4. **CPU isn't a limit for Granular and Looping:** both cost less than a normal Rings voice setup. Spectral's peak is the risk (table below).
5. **A frozen sound can be saved in a project:** 119 to 131 KB each, before any compression. It reloads correctly. The save doesn't remember which of Granular, Stretch or Looping was active, so we'd store that ourselves.
6. **Left and right are a stereo image of one sound,** so the "two different outputs" pattern doesn't fit, with one exception: in Spectral at the stereo qualities, holding the gate gives each side its own random glitch.
7. **Spread only works in Granular.** Measured: it does nothing in Looping and Spectral.
8. **The dry/wet middle never got quieter than both ends** with ordinary material. It can cancel when the wet is a very short delayed, inverted copy of the dry.
9. **The dry sound passes through the module too:** 9 dB quieter, and 16-bit. An external mix would avoid that.
10. **Two instances share one random-number source.** Harmless to the sound, but repeat renders with two instances won't be identical.

## CPU (measured on the build machine)

Percent of one core, over 1 ms blocks. "Worst" is the most expensive block. Settings were heavy: full density, size, spread and reverb.

| | Average | Worst block |
|---|---|---|
| Granular | 1.0 % | 1.2 % |
| Looping | 0.5 to 0.7 % | 0.7 % |
| Spectral, stereo | 1.0 to 1.5 % | **40 %** |
| Spectral, mono | 0.7 to 0.9 % | **20 %** |
| Stretch | not valid yet (the bug) | |
| *Rings, heaviest* | 1.8 % | 1.9 % |
| *Plaits, heaviest, 4 voices* | 3.0 % | 3.1 % |
| *Plaits, heaviest, 8 voices* | 5.9 % | 6.0 % |

**On the Maschine+ (estimate, not measured).** `plugins/NOTES.md` implies the device is about 3.5 times slower than a 2.3 GHz build machine; this one is 2.8 GHz, so I assume 4 to 6 times. Clouds would then average 2 to 9 %. Spectral's worst 1 ms block would need 1.6 to 2.4 ms in stereo. In a 128-sample buffer at 44.1 kHz (2.9 ms), that is **55 to 85 % of the whole buffer for one instance**. Several at once could drop out.

**There is slack to use.** The Spectral calculation can finish up to 32 blocks late (32 ms) with bit-identical output, or 64 blocks at the lo-fi qualities (measured). So it could be spread out or moved off the audio thread. Neither has been built.

## Delay

- Spectral's own delay: nothing came out for about 72 ms after switching in. A proper measurement is coming.
- Clouds runs at 32 kHz and the Maschine+ at 44.1 kHz, so converters are needed. They add delay and remove everything above about 16 kHz from whatever goes through the module. Exact figures are coming.

## Self-oscillation

The existing measurements in `notes/self-oscillation.md` stand for Granular, Looping and Spectral. **The Stretch column doesn't**, because of the bug.

## Stability

No bad numbers (NaN) in 10 minutes of random knob jumps per mode and quality, nor at 1,024 knob corners each. Stretch's runs don't count. Granular at the lowest pitch can put out very slow offsets, up to 0.56 of full scale over 0.4 s, and nothing upstream removes them.

## Evidence

- Stretch bug: `clouds/dsp/window.h`, `Start()` never clears `done_`. Upstream commits `fbb53ba` and `0e3756f`, merged in `d1d8839`. Every Stretch case in the stress, left/right and dry/wet runs was silent.
- Memory sizes: `clouds/clouds.cc` (`block_mem`, `block_ccm`), confirmed by timing the longest delay in Looping.
- Wipes: `clouds/dsp/granular_processor.cc`, `Prepare()`.
- Starting tree: both builds pass, validator 47/0 six times, ctest 4/4 twice, `plugin_checks.sh` passed.
- Code: branch `clouds/spike`, `spikes/clouds/`. Tools: `clouds_probe`, `clouds_stress`, `clouds_bench`.
