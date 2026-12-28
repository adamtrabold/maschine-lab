# Clouds: can we build it, and what limits the design?

2026-12-21, from the engineering spike. This replaces the interim version. Facts and options only, no design decisions.
**Measured** means run on our build machine. **Estimate** means worked out: nobody has run any of this on a Maschine+. Nobody has listened to it either.

## Plain language

**Yes, it can be built.** Mutable's Clouds code compiles untouched, in one program with Plaits and Rings, and in the web page's build too. All 16 combinations of mode and quality gave bit-identical sound in the native and web builds. Parasites' Resonestor also fits beside it.

**Stretch is broken in the published code we use, and we can fix it from outside.** It has been silent since March 2023, when two people each removed one of two duplicate lines and the merge lost both. A small file of ours puts the line back. The result is bit-identical to Mutable's code from before the bug.

**Spectral is the only heavy mode.** Its average is low, but once every 32 blocks it does a big calculation all at once.

## What this means for the design

1. **Memory is 1.0 s at best quality, and could safely be about 4 s.** The lo-fi qualities could go from 4 or 7 s to about 8 s. Past that, Granular crashes at high pitch and large grains.
2. **Changing quality always wipes the memory and drops Freeze.** So does moving into or out of Spectral. Switching among Granular, Stretch and Looping keeps both.
3. **Every mode or quality change clicks** unless we add a fade. After a wipe, sound can take from 0.02 to 1.6 s to return.
4. **Spectral is late by 160 ms, or 320 ms in lo-fi.** That is how the mode works. The other modes have no delay like this.
5. **Everything through the module loses the top end above about 14 kHz** and arrives 3.8 ms late, because Clouds runs at 32 kHz. Mixing the dry sound outside the engine avoids the loss.
6. **CPU: Granular, Stretch, Looping and Resonestor are all light.** Spectral's peak is the risk, mostly when several run at once.
7. **A drone needs a push to start.** From exact silence it never starts. A louder burst starts it in 1 to 5 s at full feedback; faint hiss takes longer or never works.
8. **Drones get loud:** up to -3 dBFS average, with peaks at full scale in Granular.
9. **Pitching a drone up 7 semitones stops it in Stretch and Looping,** and slows it in Granular. Spectral copes.
10. **Resonestor's Position goes silent at exactly 0 and exactly 1** when nothing is plugged in.
11. **Left and right are one sound in stereo,** apart from one Spectral case below.
12. **Spread only does something in Granular.**
13. **A frozen sound can be saved in a project:** 119 to 131 KB today, about 260 to 525 KB with the larger memory.

## CPU

One core, microseconds per 1 ms of audio, so 10 = 1 %. Heavy settings. Each block's time is the fastest of nine identical runs, which removes interference from other work on the machine.

| | Average | Worst block |
|---|---|---|
| Granular | 5 to 8 | 9 |
| Stretch | 4 to 7 | 47 |
| Looping | 3 to 4 | 4 |
| Spectral, stereo | 6 to 10 | **286** |
| Spectral, mono | 4 to 6 | **159** |
| *Rings FX, heaviest* | 12 | 12 |
| *Rings, heaviest* | 14 | 15 |
| *Plaits, heaviest, 4 voices* | 24 | 24 |
| *Plaits, heaviest, 8 voices* | 48 | 51 |

The workspace moved between machines during the job. An earlier run gave higher absolute numbers (Spectral 403, Plaits 8 voices 60). The relation held: **Spectral's worst block costs 6 to 7 times the heaviest 8-voice Plaits.**

### On the Maschine+ (estimate)

`plugins/NOTES.md` implies about 3.5 times slower than a 2.3 GHz build machine. I assume 4 to 6 times, to be careful. A 128-sample buffer at 44.1 kHz lasts 2.9 ms.

| | Average | Share of one 128-sample buffer at the worst moment |
|---|---|---|
| Granular, Looping | 1 to 5 % | about the same as the average |
| Stretch | 2 to 4 % | up to 10 % |
| Spectral, stereo | 3 to 9 % | **40 to 85 %** |

### Smoothing Spectral's peak

The calculation can finish up to 32 blocks (32 ms) late with bit-identical output, or 64 blocks in lo-fi (measured). Options, none built:
- Run it on a second thread. It would read knob values while they change, so they'd need copying first.
- Offset several instances so their peaks don't coincide. Measured with four: worst block 1,684 together, 333 when started 8 ms apart.
- Leave it as it is.

Stretch also has background work. At small sizes its sound changes with how often that work runs, and we don't know how often the hardware runs it.

## Playing it: Resonestor, drone and both

### Cost (measured, microseconds per 1 ms)

| Instances | 1 | 2 | 4 | Worst block at 4 |
|---|---|---|---|---|
| Resonestor | 5 | 10 | 24 | 28 |
| Granular drone | 5 | 10 | 21 | 29 |
| Stretch drone | 4 | 8 | 18 | 68 |
| Looping drone | 3 | 7 | 15 | 16 |
| Spectral drone | 10 | 22 | 59 | 1,684 (333 if offset) |

### A drone with Resonestor over it

| | One engine, with a switch | Both at once | Worst block, both |
|---|---|---|---|
| Granular drone | 5 | 11 | 12 |
| Spectral drone | 11 | 17 | 319 |

- **Running both adds about 5.5 on average, and almost nothing to Spectral's peak.** Maschine+ estimate for both: 4 to 7 % average with Granular, 7 to 10 % with Spectral.
- **Memory:** Clouds 193 KB plus Resonestor 66 KB, so 259 KB for both. With a switch, Resonestor could borrow Clouds' memory, as Parasites does, but switching would wipe the recording.

### The two-outputs pattern here

- **Yes: for this case the shared code would need to take two stereo pairs.** `core/engine/OutputPair.h` (on `main` since `0506f7a`, read there) takes one mono A and one mono B and makes left and right from them (`OutputPair::process`). Here the drone and Resonestor are each already stereo.
- As it stands, each engine would have to be mixed to mono first, which loses its own stereo. The alternatives are extending the shared code to stereo inputs, or running it per side. Neither has been tried.
- Its rate can be set (`setRate`), so it could run at 32 kHz or at the host's rate. It would hook in where the two engines meet.
- The effect on its own doesn't need it: its left and right are one stereo sound.

### Resonestor

- Makes sound from triggers alone. No bad numbers in 1,024 knob corners; memory-error checks were clean.
- Position 0 and 1 are silent without input. From 0.05 to 0.95 the level stays between -24 and -19 dBFS.
- **Density above about 0.95 never dies away:** five seconds after the last trigger it's still at -16 dBFS.
- Peaks reach just over full scale in normal use, and up to 8 times full scale at extreme settings with loud input. It needs a limiter or clip.
- With spread at the bottom, one voice goes left and the other right (read in the code by the mods research, not measured here).

### Growing a drone (best quality, reverb off, 60 s runs)

Seconds until within 6 dB of the final level, at feedback 1. The first number is Density 0.2, the second 0.85.

| | Faint hiss | -40 dBFS burst | -20 dBFS burst | Final level (RMS) | Peak |
|---|---|---|---|---|---|
| Granular | 5.0 / 4.6 | 2.5 / 2.5 | 1.4 / 1.4 | -4 / -3 | -1 / 0 |
| Stretch | 12 / 12 | 7.5 / 7.0 | 4.3 / 4.7 | -11 / -10 | -3 |
| Looping | never | 4.0 / 4.5 | 2.7 / 2.5 | -10 / -11 | -7 |
| Spectral | 46 / 3.3 | 2.5 / 1.3 | 1.6 / 0.8 | -4 (hiss at 0.2: unsteady) | -3 |

- At feedback 0.7, Stretch and Looping never sustain. Granular settles at -7 to -6 dBFS, and Spectral at -8 to -6 when started by a burst.
- At feedback 0.85, Stretch and Looping sustain from a burst only, after 11 to 22 s.
- **The Stretch column in `notes/self-oscillation.md` is wrong,** because it was measured with the bug.

### Putting Parasites beside Clouds

Both use the same internal names. Options:

| Option | Evidence |
|---|---|
| Compile only Resonestor, with its namespace renamed by a compiler setting | **Works** in the native and web builds. No source edited |
| Rename the whole fork the same way | Not tried. Two ports do this (see `mods.md`) |

The web file grows from 343 KB to 442 KB with Clouds and Resonestor in it (measured, linked together with Plaits and Rings).

## Fixing Stretch without editing Mutable's code

| Option | If upstream changes |
|---|---|
| **A wrapper header of ours, found first** (built and tested). It includes the original and restores the one line | Harmless if they fix the bug. A renamed member stops our build, which is loud. If the file moved, our wrapper would be skipped and Stretch would go silent again, so a "Stretch makes sound" test is needed |
| A full corrected copy of the header, found first | Later upstream changes to that file are silently ignored |
| A copy patched during the build | Fails loudly if the line can't be found. Adds a build step to both builds |
| Pin Clouds to a commit before the bug | A second checkout to maintain. Clouds' sound matches today's code in the 16 cases tested |

- **Proof:** the wrapper's output matches commits `1cf95b2` and `2a46873` bit for bit in all 16 mode and quality cases, 12 s each. Without it, only the four Stretch cases differ.
- **Parasites and Beat-Repeat don't have the bug.** Both still have the line, twice.

## Memory length

| Quality | Today | Largest size tested clean |
|---|---|---|
| Stereo | 1.02 s | 4.10 s |
| Mono | 1.86 s | 4.08 s |
| Stereo lo-fi | 4.09 s | 8.19 s |
| Mono lo-fi | 7.42 s | 8.14 s |

- **Limits:** Granular overflows above 131,071 samples and Looping above 262,143. Both crashed in tests past those points. Stretch and Spectral ran at every size tried, up to 2 MB per channel, except mono lo-fi at 2 MB, which wasn't completed.
- Each quality needs its own buffer size, so a quality change would have to set the engine up again. It wipes the memory anyway.
- In Spectral, more memory gives more stored snapshots, up to a fixed six. It doesn't give longer recording.

## Mode and quality changes

Worst of eight moments, steady tone in. "Back" is the time to get within 6 dB of the settled level.

| Change | Back after | Memory and Freeze |
|---|---|---|
| Among Granular, Stretch, Looping | 0 to 10 ms | kept |
| Into Spectral | 140 ms | wiped |
| Out of Spectral | 0 to 260 ms | wiped |
| Quality, in Granular | 270 ms to 1.6 s | wiped |
| Quality, in Stretch or Looping | 0 to 425 ms | wiped |
| Quality, in Spectral | 130 to 300 ms | wiped |

- **Clicks:** the jump at the change was 7 to 23 times the largest normal step.
- `Prepare()` must run after any change and before the next block, or the output is silent until it does. It allocates no memory. Called once per block on the audio thread, it works in every mode.

## Sample rate and delay

`RateAdapter.h` can't be used as it is: 48 kHz is fixed in one constant. With only that constant changed to 32,000, it worked at every buffer size tried, with no dropouts.

| Host rate | Added delay |
|---|---|
| 44.1 kHz | 167 samples, 3.8 ms |
| 48 kHz | 180 samples, 3.75 ms |
| 96 kHz | 360 samples, 3.75 ms |

Frequency loss: 0.2 dB at 14 kHz, 17 dB at 15 kHz, silent from 16 kHz.

## Dry/wet and level

- **The dry sound comes out 9 dB quieter.** Cause: 3 dB from the crossfade table (`clouds/resources.cc:1543`, used at `granular_processor.cc:279-281`) and 6 dB from the output stage, which halves the signal (`stmlib/dsp/dsp.h:159-160`). It also adds 0.9 % distortion at full level.
- **Middle of the range, relative to the dry end:**

| Wet compared with dry | Halfway | Below both ends? |
|---|---|---|
| Unrelated (long delay, noise) | +0.4 dB | no |
| The same, in step | +3.8 dB | no |
| The same, inverted | -16.5 dB | yes, by up to 18 dB |

- Across all 16 modes and qualities with noise, the middle was never more than 0.01 dB below the quieter end.
- **Granular's slow offsets** come from pitch: at -48 semitones it plays 16 times slower (`grain.h:151`), so bass moves below hearing. Over half the energy is then under about 20 Hz. It averages to nearly zero over 40 s, so it isn't a fixed offset. Stretch and Looping pass through a high-pass filter (`granular_processor.cc:232-256`); Granular and Spectral don't.

## Left and right

**L and R are a stereo image of one sound,** in every mode and quality, with one exception.

| | Left input only | Same input on both |
|---|---|---|
| Stereo qualities, reverb 0 | Left output only, except Granular with Spread up, which leaks to the right | Identical outputs, or the same tone with different timing or phase |
| Mono qualities | Both outputs equal | As above |
| Reverb up | Spreads to both sides in every mode | Same tone, less alike |

- Feedback doesn't cross sides by itself.
- Same tone was checked in third-octave bands: L and R were within 1 dB in every case, including high Density in Stretch, Looping and Spectral, where the waveforms stop matching.
- **Exception:** stereo Spectral with the gate held. Each side picks one of four glitches at random (`frame_transformation.cc:101`). In 12 tries, 8 gave tone differences of 9 to 20 dB. The mono qualities don't do this.

## Saving a frozen sound

- 130,852 bytes in stereo, 118,812 in mono. It loads and saves back identically on 64-bit, in all 16 cases.
- Only "Spectral or not" is saved with it, so the exact mode has to be stored separately.
- A save made with one buffer size is refused by another, so the size has to be settled before anyone has saved projects.

## Stability

| Check | Result |
|---|---|
| 10 minutes of random knobs, per mode and quality | no bad numbers |
| Knob corners, 205 per mode and quality with the memory full | no bad numbers |
| Valgrind | clean |
| Address and undefined-behaviour sanitizers | three upstream findings, below |
| Resonestor, same sanitizers | clean |
| Two instances on two threads | one shared random number, unprotected |

- **Reads one value past the end of a table** when some knobs are at exactly 1 (`stmlib/dsp/dsp.h:47`). The value is multiplied by zero. Keeping knobs just under 1 avoids it.
- **An undefined shift** in Stretch's matching (`correlator.cc:60`). It didn't change the result in 2,000 searches.
- **An out-of-range conversion** in Spectral (`frame_transformation.cc:127`). Native and web agreed.
- **The engine must start from zeroed memory.** Its setup leaves some values unset. The Rings pattern (`new State()`) covers this if the engine sits inside a plain struct.
- **Random numbers are shared by all instances** (`stmlib/utils/random.cc:34`). With two running, Granular and Spectral renders aren't repeatable.
- Some silent corners are expected, such as Spectral or lo-fi settings that filter everything out.

## What `core/` has and lacks

| Piece | State |
|---|---|
| Parameters, modulation, jacks, transport, denormals, factory | use as is |
| `NotePlugin` audio input | **already there** for effects (`NotePlugin.cpp:25, 39`) |
| `DryWetMix.h` | use as is, if the dry is mixed outside. Its curve is linear; the module's is equal-power |
| `RateAdapter.h` | rate must become a setting (line 36) |
| `State.h` | stores parameter values only. Saving audio needs an extension, and a safe handover from the host's thread to the audio thread |
| `OutputPair.h` | two mono inputs only; see the two-outputs section |
| Fades around mode and quality changes | missing |
| Slow-offset removal | Rings has its own; nothing shared |
| Spreading out Spectral's work | missing |
| Grain positions for a display | private inside upstream; no access without a workaround |
| Resonestor's source | not in `third_party` yet |

## Not known

- Real CPU on the Maschine+, and whether it tolerates one uneven block in 32.
- How any of it sounds.
- How often the hardware runs Stretch's background work.
- How level matching would behave on two stereo sounds that don't cancel each other.
- Whether a 500 KB saved state is fine for the host.

## For the backlog

1. Stretch is silent at our pinned upstream commit. Worth reporting to Mutable (the owner's call).
2. `notes/self-oscillation.md`, Stretch column: measured with the bug.
3. If Clouds ships, `plugins/LICENSES.md` needs entries for Clouds and Parasites (both MIT).

## Reproduce

Branch `clouds/spike`, folder `spikes/clouds/` (its README has the steps). Built by the normal native build. The starting tree was green: validator 47/0 six times, ctest 4/4 in both builds, `plugin_checks.sh` passed. Upstream's own `clouds/test/clouds_test.cc` has an MIT header, unlike the GPL drivers of Plaits and Rings. It wasn't copied.

| Command | Answers |
|---|---|
| `clouds_probe length`, `change`, `every`, `state`, `latency` | memory, changes, late work, saving, Spectral delay |
| `clouds_probe stereo`, `drywet`, `dry`, `offset` | left/right, levels |
| `clouds_probe hash`, `clouds_probe_asis hash` | Stretch fix, native against web |
| `bigbuf.sh <clouds_probe>` | larger memory |
| `clouds_bench` | CPU next to Plaits and Rings |
| `clouds_play check`, `drone`, `voices`, `both` | Resonestor and drone |
| `clouds_rate32`, `clouds_rate48` | sample rate |
| `clouds_stress 300 600000 5` | stability |

`debug_pin.h` needed no shim: the `TEST` setting we already use for Plaits and Rings leaves its hardware code out.
