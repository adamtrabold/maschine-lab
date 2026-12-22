# Beads: technical facts from the DSP spike

2026-12-21, branch `beads/dsp-spike`. **Verdict: it works.** Beads' unmodified sound code builds with this
repo's toolchain and runs on 64-bit. No product decisions here; choices are marked *design call*.

Labels: **[M]** measured in the spike, **[C]** read from the code, **[E]** estimate. Paths are relative to
`plugins/third_party/eurorack/beads/` unless they start with `plugins/`. Tools are at the end.

## What this means

1. **CPU: about twice Rings' heaviest setting.** Busiest cloud 3.8 % of a core here, synth 4.5 %, Rings 2.1 %,
   one Plaits voice 0.7 %. On the Maschine+, roughly 15–30 % of one of its four cores at worst **[E]**. A device test must confirm.
2. **Three faults in the original need guarding in our code.** Two crash the host, one of them with an ordinary
   120 BPM clock. All can be avoided by limiting what we send in ("Faults to guard").
3. **Quality is four recorders with different lengths** (4, 8, 10.7, 16 s). Changing it **wipes the recording**. The
   quarter-second mute belongs to the hardware, not the sound code, so we don't have to copy it.
4. **Two qualities run at other sample rates** (24 and 32 kHz). Our converter only does 48 kHz today, so that's new shared code.
5. **The steady tone can have its own ADSR** without editing Mutable's code, and the reverb tail survives.
6. **Pads can pick a moment precisely:** within one sample in the digital qualities, running or frozen. Notes hit together
   each get a grain. One catch: a repeated chord can lose a note, and we can fix that.
7. **When frozen, a long grain starts earlier than asked,** because it can't play past the end of the recording.
   Short hits land exactly; long ones from "just now" don't.
8. **The web page can draw the real grains**: position, pitch, time left, pan.
9. **The caught sound can be saved in the project:** 784,384 bytes, restored exactly in all four qualities. Whether
   Maschine is happy with a state that big is untested.
10. **The clock divider can start on the downbeat,** with a small reach into the engine or our own counting.
11. **Dry/Wet at 0 % is 2.5 dB quieter than the input,** in every quality. Matching it is a gain of 1.33. *Design call.*
12. **Left and right are a stereo pair, not two sounds.** The A > B / Spread pattern doesn't apply.
13. **"One grain per pad" needs Seed unlatched.** Latched with a clock, Density's middle is silent.

## Faults to guard

All three are upstream's own; our engine shim can avoid them without editing it. **[M]**

| Fault | When | Guard, and what was checked |
|---|---|---|
| **Crash: division by zero** (`dsp/delay_controller.cc:275-277`) | Delay mode, frozen, Density near either end, and a very short clock interval. The clock counts from the moment delay mode *starts* (`dsp/delay_clock.cc:59-69`), so a first tick a few samples later reads as a tiny interval at **any tempo**. Reproduced at 120 BPM with the first tick within about 0.3 ms. Very fast ticks do it too. ARM chips return 0 here; a PC stops the program. | Drop ticks in the first 32 samples of delay mode, and any less than 32 samples after the last. Restart that count when the recording is wiped, and clear the density CV's leftover when a clock takes over. Whole engine: 63 of 300 varied runs crashed unguarded, 0 guarded. |
| **Crash: reading outside the recording** (`dsp/delay_controller.cc:277-291`, `dsp/delay_controller.h:107`) | Delay mode, frozen, Seed latched, no clock, Density about 0.775 (likely its mirror near 0.225), density CV at −5 V. The loop comes out longer than the recording. Depends on where the write position is. | **Corrected:** limiting the CV to −4.8 V isn't enough (22 of 150 varied runs still crashed, as many as unguarded): the fault covers most negative CVs at Density 72–78 %. Instead the plug-in works out the loop length itself, stops at the whole recording, and asks for it with the knob alone. 44 of 300 unguarded, 0 guarded. |
| **Reading past the wave table** (`dsp/wavetable_grain.h:157-160`; same pattern in `dsp/wavetable_voice.h:118-119`) | Synth, last bank, Time at exactly 1.0 (a CV or full randomness gets there; the knob doesn't). The value is multiplied by 0, so it's silent. | Keep Time and its amount at or below 0.9999, and cap the sum when a jack could reach 1. |

Otherwise the address and undefined-behaviour checks were clean over 37 cases. Filling the objects with
junk before start-up changed nothing, so no uninitialised values reach the sound in those cases.

**64-bit:** nothing else broke. The build uses variable-length arrays, which both compilers accept. The `TEST` switch we need also
turns on a **console print whenever the synth reuses a sounding grain** (`dsp/wavetable_granular_player.h:56-60`), bad on
an audio thread. `plugins/upstream/beads_shim/quiet_test_build.h` removes it.

## Checks on the renders [M]

37 cases (every quality, granular, delay, synth, freeze, all seed modes, clock, taps, CVs, random settings):
two runs are byte-identical, no NaN or infinity, never above full scale. Two are silent, as they should
be: no input, and Seed off with nothing patched. A full-scale peak is common in wet clouds: the final limiter
is soft and the firmware's last step is a clip.

## Quality [C]

Firmware order; the module starts on 3 (`settings.cc`). Lengths: `dsp/processor.h:50-51, 167-189`.

| | 0 dirty tape | 1 clean tape | 2 vintage digital | 3 digital |
|---|---|---|---|---|
| Runs at | 24 kHz | 48 kHz, wet part at 24 | 32 kHz | 48 kHz |
| Stored as | 8-bit µ-law | 12-bit | 12-bit | 16-bit |
| Recording, stereo / one cable | 16 / 32 s | 10.7 / 21.3 s | 8 / 16 s | 4 / 8 s |
| Samples per control block | 6 | 12 | 8 | 12 |
| Extras | wobble on wet **and** dry, soft clipping | soft clipping with manual gain | dry cut to about 12 bits | clean |

- **On a change** the firmware stops the audio chip, clears the recording and mutes for 0.25 s (`beads.cc:292, 384-391`). It ignores
  changes while frozen (`ui.h:87-94`). The clear is in the sound code (`dsp/processor.cc:69-100`): about 30 µs here **[M]**. The mute is not.
  The reverb's memory isn't cleared, so a tail carries on at a new speed.
- **A smooth change** would need a second engine for a moment: twice the memory and CPU. *Design call.*
- After a clear, Time points into silence until enough has been recorded.

**`RateAdapter` today** assumes 48 kHz and a fixed block (`plugins/core/engine/RateAdapter.h`, `kDspRate`, `kBlock`). Beads
needs a rate and block per quality, all converters built in `prepare()` (never on the audio thread), a switch between them, and
one steady latency reported to the host (pad to the longest) or a latency change on each switch.

Converter delay and cost with the current SpeexDSP setting **[M]**, not counting 0.25 ms or so of block buffering:

| Host | 24 kHz quality | 32 kHz quality | 48 kHz qualities |
|---|---|---|---|
| 48 kHz | 3.3 ms, 0.4 % | 2.5 ms, 0.4 % | none |
| 44.1 kHz (Maschine+) | 3.4 ms, 1.9 % | 2.5 ms, 1.9 % | 1.8 ms, 2.1 % |

## CPU [M], and the Atom [E]

Xeon 2.8 GHz sandbox, one core, repo build (no AVX), best of 3 runs of 20 s. Percent = share of real time. "Per sample" is at the quality's own rate.

| Worst case found | 0 dirty tape | 1 clean tape | 2 vintage | 3 digital |
|---|---|---|---|---|
| Cloud, up to 32 grains | 832 ns, 2.0 % | 661 ns, 3.2 % | 1061 ns, 3.4 % | 798 ns, 3.8 % |
| Delay with pitch | 548 ns, 1.3 % | 495 ns, 2.4 % | 722 ns, 2.3 % | 491 ns, 2.4 % |
| Delay, frozen | 496 ns, 1.2 % | 499 ns, 2.4 % | 685 ns, 2.2 % | 465 ns, 2.2 % |
| Synth (always 48 kHz) | 936 ns, 4.5 % | 890 ns, 4.3 % | 903 ns, 4.3 % | 912 ns, 4.4 % |
| *A moderate cloud* | *0.7 %* | *1.2 %* | *0.7 %* | *1.0 %* |

Same machine, `mi_render`, difference between long and short runs: **Plaits** 33–142 ns (0.2–0.7 %) per voice, untriggered, default knobs;
**Rings** 89–438 ns (0.4–2.1 %).

**Atom E3940: not measured.** The repo's notes imply about 3.5× slower than a similar Xeon (`plugins/NOTES.md`). I used 3.5–5× because
Beads reads all over a 768 KB recording, which a small processor's cache handles worse. That gives 13–19 % of one core for the
worst cloud and 16–22 % for the synth; the 44.1 kHz converters add up to 7–10 points for the effect. Block peaks in this shared
sandbox are too noisy to use.

## Memory, latency, instances

- **Memory per instance [M]:** 786,432 bytes of recording, 65,536 of reverb, 25,824 for the processor, 4,416 for the synth. About
  **0.86 MB** with both.
- **Latency:** dry is immediate in the digital qualities. Clean tape's wet sound is 0.96 ms late **[M]**; dirty tape was about 3 ms late and
  drifting, from its wobble **[M]**. A grain can't start closer than 257 samples to "now" (5 ms at 48 kHz, 11 ms at 24 kHz;
  `dsp/delay_granular_player.h:57-62`). The firmware reads SEED 2.5 ms late so CVs can settle (`beads.cc:145-146`); we don't need that.
- **Several instances [C]:** they share one random generator (`plugins/third_party/eurorack/stmlib/utils/random.h:58`). It won't crash, but copies disturb each
  other's dice and renders stop repeating, and on two threads it is formally a data race. Fix from our side: give each instance its own
  seed and swap it in around each call, or build with a stand-in for that header with one generator per thread. Everything else is per instance.

## Input gain [M]

`gain_control.cc:44-191`. Auto listens for 1 s, learns for 5 s, then **keeps adjusting**: down in about 0.2 s, back up in
about 2 s, and very slowly (100 s) above the learned level. Range 0 to +32 dB, aiming at a 0.9 peak. Output against input at Dry/Wet 0 %, sine:

| Input peak | first 0.5 s | 5–6 s | 15–20 s | Manual gain at minimum |
|---|---|---|---|---|
| 0 dBFS | −2.2 dB | −4.1 | −2.5 | −2.5 throughout |
| −6 | +2.6 | +2.6 | +2.6 | −2.5 |
| −12 | +2.6 | +8.6 | +8.6 | −2.5 |
| −20 | +2.6 | +16.6 | +16.6 | −2.5 |
| −40 | +2.6 | +29.5 | +29.5 | −2.5 |

So Auto changes a quiet loop's level a lot. Manual gain soft-clips on the tape qualities, hard-clips on the digital ones.

## Controls [C]

- **Freeze** stops recording; it doesn't stop playback. New grains keep reading the held sound, dry still passes, and Feedback does
  nothing because nothing is being written (`dsp/delay_line.h:296-323`, `dsp/granular_processor.h:295-335`). Leaving Freeze crossfades over
  256 samples. In delay it loops slices: Time picks the slice, Density its length (`dsp/delay_controller.cc:242-297`). In the synth, no new
  grains start and the sounding ones are held (`dsp/wavetable_granular_player.h:52`, `dsp/wavetable_grain.h:182`).
- **Seed button and jack** (`dsp/trigger_generator.cc:232-312`). The module powers up *latched* (`ui.cc:78`).

| | Nothing patched | Clock or gate patched |
|---|---|---|
| **Latched** | runs freely; Density left = steady, middle = silent, right = random | Density left = divide by 1, 2, 3, 4, 6, 8, 12, 16 (from the far left); middle = silent; right = chance of a grain |
| **Not latched** | grains only while the button is held | middle = one grain per hit; off the middle, a held gate makes a roll |

- **Density CV** pushes the knob near the middle, and beyond about 0.275 either side becomes pitch-like, ±5 octaves of grain rate at
  1 V per octave (`dsp/processor.cc:121-122`, `dsp/trigger_generator.cc:249-268`). With a clock it always just moves the knob.
- **Time, Size, Shape, Pitch amounts** (`dsp/randomized_parameter.h:96-142`). The small knobs have a dead zone at noon and a squared
  response (`cv_reader.h`). In a cloud the dice are rolled once per grain; in delay, Time, Shape and Pitch wander slowly instead (faster to the right).

| | Nothing patched | CV patched |
|---|---|---|
| **Right of noon** | even randomness, up to the full range | amount of the CV |
| **Left of noon** | mostly small changes, some large | the CV sets how *much* randomness |

- **Pitch** is ±24 semitones with flat spots at 0, 1, 3, 4, 7, 12, 24. The jack is 1 V per octave, ±5 V.
- **Size** is the grain length: 4 s backwards at the left, about 8 ms a third of the way up, 4 s forwards at the right
  (`dsp/granular_player.h:97-104`). In delay, Size's small knob is a low-pass / high-pass filter (`dsp/granular_processor.h:277-279`, `dsp/multitap_delay.h:90-114`).
- **Entering delay** takes 1.5 s with Size's *knob* (not CV) above 0.99, with a wet fade out and in (`dsp/processor.cc:112-119, 207`).
  **A project saved in delay mode also starts with 1.5 s of cloud.**
- **Delay clocked:** the delay is the time between ticks. Density picks 1/16 to 1/1 of it on the left, 1/1 to 1/16 on the right; Time multiplies by 1 to 16.
  Changes crossfade over 20–250 ms, and differences under 1 ms count as jitter at first (`dsp/delay_clock.cc`, `dsp/delay_controller.cc:80-106, 314-320`).
  The delay is correct only from the *second* tick.
- **Host tempo** needs a one-sample-accurate pulse per step, less than 4 s apart, sent while stopped too if the delay should keep its time.
- **Synth:** 12 banks of 16 waves; Feedback picks the bank, Time the wave (`dsp/synth.cc:82`). In order: sines, stacked triangles, organ drawbars,
  triangle–saw, bursts, vocal formants, digital and metallic, one more set from Mutable's Braids, then four FM sets (`resources/wavetables.py:235-289`).
  Pitch at noon is C3, 130.8 Hz, 1 V per octave (`dsp/wavetable_voice.h:43`). A patched pitch CV always tracks fully, so the Pitch amount only adds randomness (`dsp/synth.cc:65-67`).
  It drones until we stop it. Quality sets bit depth: 4-bit; clean oscillator with 6-bit grains; 7-bit; 16-bit.
- **Hidden settings:** manual gain, assignable CV target and amounts, gate output, autosave of a frozen recording after 10 s (`ui.cc`, `background_buffer_backup.cc:39`).
  **Switched off in the release:** one-grain-at-a-time mode and Trim, which limits Time to what was recorded since. Both work through the public interface.

## The jam's questions

**1. ADSR on the steady tone alone: yes [M].** Upstream mixes tone and grains, then limiter, reverb, limiter (`dsp/synth.cc:86-134`). The parts are
separate public classes, so our folder can assemble the same chain with a level on the tone before the mix. With that level at 1,
0 of 144,000 frames differed from upstream's own `Synth`, with and without grains. Closing it removed only the tone; the reverb rang on.

**2. Time per grain [M].** A click was recorded, then four grains two samples apart each asked for a different moment.

| | Running | Frozen |
|---|---|---|
| Digital, vintage | 1 sample early | same |
| Clean tape | 0.96 ms late | same |
| Dirty tape | about 3 ms late, drifting | same |

- **How:** settings are read once per engine call, so each note gets its own 2-sample call. Four notes spread over about 0.2 ms at 48 kHz.
- **Lost notes:** every chord size from 2 to 16 lost one grain by the fourth chord, 0.5 s apart; first chords were complete.
  Upstream's shortcut for fast grains fades one that has just started (`dsp/granular_player.h:154-172`). Sorting its reuse
  list before each hit kept every note, digital quality, up to 16.
- **Frozen, long grains start earlier:** the start is at least length × speed ago (`dsp/delay_grain.h:81-98`). Running, the same applies when pitched up.
- **Steps ago works:** it's a time sum in our code. 16 sixteenths fit the 4 s recording at 60 BPM and above. Frozen, steps count from the freeze moment.

**3. Live grains for the page: yes [M].** The grain list is private, but standard C++ allows reading it from our own file without editing
upstream. The spike read position, pitch, time left and the four pan gains of live cloud grains. Length and Shape can be noted when a grain starts **[C]**.
The synth's grains and the delay's taps have the same kind of state but weren't read. It depends on upstream's private names, which are pinned.

**4. Saving the recording: yes in the engine [M], unproven in Maschine.**
- 784,384 bytes in every quality, plus write position, quality and mono/stereo. Copying takes 45–100 µs here.
- Restored grains matched the original exactly in all four qualities. The firmware's own 768,000 bytes miss a sliver at the end in the
  three lower qualities (differences up to 0.048), so save the larger block.
- Risks: a large state for every instance and every undo or autosave; Maschine's limit is unknown (**device test**). Copy only while frozen,
  or on the audio thread, or the host may save it half-written. The repo's state format holds only knob values (`plugins/core/vst/State.h:18-34`), so it needs a
  new, permanent section. Reverb, wobble and sounding grains aren't saved. Random data won't compress well; silence would.

**5. Divider on the downbeat: yes [M].** As is, it resumes its old count after a stop shorter than 4 s: a restart put the first grain
on step 3. Setting the private counter to 0 at the restart put it on step 1. Or our code counts and sends only the wanted ticks, with Density at the far right **[C]**.

**6. Level at Dry/Wet 0 %: −2.5 dB [M]**, all four qualities, at −20, −6 and 0 dBFS (range −2.48 to −2.53), manual gain at minimum. It's a fixed 0.75
(`dsp/processor.cc:211-214`). Reverb lowers the dry further as it rises (`dsp/fx/reverb.h:98-101`). In the synth the steady tone is at 0.5 (`dsp/synth.cc:98`).

**Can one knob's text refresh when another changes?** Not a DSP question; still device test 4.

## Left and right: a stereo pair [M]

"Similarity": 1 = the same signal both sides, 0 = unrelated. The input was different noise left and right.

| Case | Right vs left | Similarity | Why |
|---|---|---|---|
| Stereo in, regular grains | 0.0 dB | 0.00 | input's own sides pass straight through |
| Stereo in, random grains | +0.2 dB | 0.34 | each grain is panned (`dsp/granular_player.h:85-127`, `dsp/delay_grain.h:103-125`) |
| One cable, no randomness | 0.0 dB | 1.00 | copied to both sides (`gain_control.cc:149-150`) |
| One cable, random | +1.4 dB | 0.78 | same material, panned |
| Synth, no randomness | 0.0 dB | 1.00 | tone identical both sides (`dsp/wavetable_voice.h:137-138`) |
| Synth, random | −0.3 dB | 0.87 | grains panned around it |
| Gate output on | +10.2 dB | 0.00 | right is a trigger voltage (`dsp/processor.cc:248-253`, `dsp/synth.cc:136-141`) |

Delay was only read **[C]**: each tap plays both channels with one gain, so it's stereo too (`dsp/multitap_delay.h:75-88`).
Only gate output gives two different things, and one isn't sound. **`OutputPair` has nothing to do in Beads.** If a later decision
did want it, it belongs in `BeadsEngine`'s block function, right after `Processor::Process` or `Synth::Render` and the final clip, and before `RateAdapter`
converts to the host rate. `feat/outputs` wasn't in the local repo, so I haven't seen its interface.

## Licences [C]

All 57 Mutable files the build reads for this spike carry the MIT notice: `dsp/*.cc`, `gain_control.cc`, `resources.cc`, stmlib's `units.cc` and
`random.cc`, and their headers. Upstream's desktop test (`test/beads_test.cc`) carries it too, but isn't used. A row is in `plugins/LICENSES.md`. Mutable asks that derivatives not use its name.

## The tools

In `plugins/tools/beads_render/`:
- `beads_render`: WAV in, WAV out, fed as the firmware does (pot curves, CV scales, 4,000 control blocks a second, SEED delay, input gain, output clip). Every setting is an option;
  `--bench` times it. Knob-turning tricks (locking and catching up) and jack detection aren't simulated: you say what's patched.
- `beads_probe`: prints the checks behind the numbers above.

- `beads_guards`: the delay-mode crashes through the whole engine, without and with the guard.

**Since the build (`plugins/plugins/beads/`) [M]:** every object must start from zeroed memory (upstream's empty constructors leave it as it is; without that, renders differed between instances). The synth's held
grains can be saved and restored: the chord came back within 1.5e-6. A state with a recording is 785,064 bytes; zip would make it 191–715 KB, best on Dirty Tape, worst on Digital.
At Dry/Wet 0 %, **Dirty Tape** is −3.4 dB for a −6 dBFS sine, not −2.5: its input stage soft-clips, which question 6 left out.

**Not verified:** anything on the Maschine+; sound against a real module; a listening check (nobody has listened to the renders); the web build.
