# Beans and Beans FX: parameter spec (v1.2, 2026-12-21)

**v1.1, as built (2026-12-21):** two facts the build proved wrong are corrected, each marked *As built*: the level at Dry/Wet 0% on Dirty Tape, and the guard for fault 2. No knob, range or default changed.

**v1.2 (2026-12-21), names:** the owner: "Great let’s change the name from beads to beans". The plug-ins are **Beans** and **Beans FX**; "Beads" below is Mutable's module.

A straight port of the module as two plug-ins.
- **Beans FX** (effect): grains and delay.
- **Beans** (instrument): the module's synth mode. The module enters it when nothing is plugged into its audio inputs; here, the plug-in you load decides, so a silent input never switches it.

**Where this spec is silent, the module's firmware decides.** After that, `design/params-spec.md` ("the main spec") decides. Measured facts, faults and file references are in `design/beads/tech.md`. Kit, Hold and Grid are dropped.

**His words this rests on**
- "I want to just build the module for maschine"
- "just do it like the actual module does whatever that is" (about Rings)
- "Yes remove custom randomness if it already comes with it"
- "The frozen recording has to save. If I save the project, close it, and open it up, it needs to be there with all the same settings and stuff"

**Not in this version:** Random Mod; A > B and Spread (the outputs are a stereo pair); the module's trigger output, one-grain mode and Trim; assigning one jack to several targets at once. The web page is separate work.

## Choices to confirm
Each has a default, so nothing blocks the build.

| # | Choice | Default | Why |
|---|---|---|---|
| 1 | **Input Gain starts at 0 dB, not Auto.** The module starts on Auto. | 0 dB; `Auto` is one step below | Auto keeps adjusting by ear: a quiet loop came out 16 dB louder, and a reopened project would have to listen again. |
| 2 | **An ADSR on the synth's steady tone.** The module drones until you stop it. | ADSR on, `Drone` Off | He asked for an ADSR on Plaits, and pads need note-offs. `Drone` On is the module. |
| 3 | **Velocity changes only the steady tone.** Grains keep the module's own level. | Velocity 60% | The module has no velocity, and grain level is set inside its code. Velocity can still be patched to any jack. |
| 4 | **A held synth chord comes back too.** It isn't a recording: it's up to 32 sounding grains. | Save and restore them (see Saving) | His words cover it. *Not proven yet.* If the builder can't, Freeze reopens Off on the synth and he must be told. |
| 5 | **The strip moves Wave** on the synth. | On until Strip is picked on a jack | Plates and Frings give the strip a job. |
| 6 | **Names:** `Key/Fixed` for the repo's Pitch row (Beads has its own Pitch knob), and `LFO` for a jack's LFO shape (Beads has its own Shape knob). | as written | Two knobs can't share a name. |

## Knob order on the pages (v1.3, 2026-12-22)
The owner: "Make sure knob order follows patterns from other plugins and is logical. I’ve noticed between you and clowns … the model/engine/bank are all in different places." The tables below stay in ID order, and their page headings are the old layout; **this is the order on the device and the web page.** IDs, saves and sound don't change.

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | Bank · *FX:* Feedback | Wave · *FX:* Time | Size | Pitch | Density | Shape | Freeze | Dry/Wet |
| 2 | Quality | Wave Amt · *FX:* Time Amt | Size Amt | Pitch Amt | Seed Latch | Shape Amt | Velocity · *FX:* Input Gain | Reverb |
| 3 | Env Attack | Env Decay | Env Sus | Env Rel | Seed Src | Seed Rate | Frz Src | Frz Rate |
| 4 | Wave Src · *FX:* Time Src | Wave LFO · *FX:* Time LFO | Wave Rate · *FX:* Time Rate | Note Base | Size Src | Size LFO | Size Rate | LFO Phase |
| 5 | Dens Src | Dens Amt | Dens LFO | Dens Rate | Assign Src | Assign Amt | Assign LFO | Assign Rt |
| 6 | Assign To | Shape Src | Shape LFO | Shape Rate | Key/Fixed · *FX:* Pitch Src | Bend · *FX:* Pitch LFO | Drone · *FX:* Pitch Rate | |

- **Knob 1 is what kind of sound it is,** as Engine, Model and Mode are. Beads has nothing like that with sound coming in; the owner chose Feedback there, the same knob on the module, so knobs 2–8 match Beans and Clowns FX.
- **Page 2:** each Amt sits under its own knob on page 1.
- **Page-1 fallback:** Patch in slot 8 and Shape first on page 2, as before.

## Beans FX: parameters
ID = row. Never reorder; add at the end. The order on the pages is above.

| ID | Name | Range | Default | Display | Drives |
|---|---|---|---|---|---|
| | **Page 1** | | | | |
| 0 | Density | 0–100% | 80% | `Even 40%` / `Middle` / `Random 58%` | `density.base` = knob |
| 1 | Time | 0–100% | 10% | % | `time.base`: 0% = just now, 100% = the oldest sound |
| 2 | Size | 0–100% | 75% | `Rev 400 ms`, `364 ms`, `Delay` | `size.base`: grain length and direction; Delay above 99% |
| 3 | Shape | 0–100% | 50% | % | `shape.base`: the grain's fade |
| 4 | Pitch | −24…+24 st | 0 st | `+7.0 st` | `pitch.base`, through the module's knob curve |
| 5 | Freeze | Off / On | Off | list | the FREEZE button; combined with Frz Src by OR |
| 6 | Feedback | 0–100% | 0% | % | `mix.feedback` |
| 7 | Dry/Wet | 0–100% | 50% | % | `mix.dry_wet` |
| | **Page 2** | | | | |
| 8 | Seed Latch | Off / On | On | list | the SEED button: On = LOCKED, Off = OFF |
| 9 | Time Amt | ±100% | 0% | % | `time.attenuverter`, knob curve |
| 10 | Size Amt | ±100% | 0% | % | `size.attenuverter`, knob curve; the filter in Delay |
| 11 | Shape Amt | ±100% | 0% | % | `shape.attenuverter`, knob curve |
| 12 | Pitch Amt | ±100% | 0% | % | `pitch.attenuverter`, knob curve |
| 13 | Quality | Dirty Tape / Clean Tape / Vintage / Digital | Digital | list, saved as 0–3 in this order | `media` |
| 14 | Input Gain | Auto, 0…+32 dB in 1 dB steps | 0 dB | `Auto`, `+6 dB` | `GainControl` |
| 15 | Reverb | 0–100% | 0% | % | `mix.reverb_amount` |
| | **Page 3** | | | | |
| 16 | Seed Src | Off / Notes / Clock | Off | list | what's plugged into SEED |
| 17 | Seed Rate | jack rate list | 1/16 | rate | the clock for Seed Src = Clock |
| 18 | Frz Src | Off / Notes / Clock | Off | list | what's plugged into FREEZE |
| 19 | Frz Rate | jack rate list | 1 bar | rate | the clock for Frz Src = Clock |
| 20 | Env Attack | 0.5 ms–10 s | 2 ms | time | ADSR source |
| 21 | Env Decay | 5 ms–10 s | 200 ms | time | ADSR source |
| 22 | Env Sus | 0–100% | 70% | % | ADSR source |
| 23 | Env Rel | 5 ms–10 s | 300 ms | time | ADSR source |
| | **Page 4** | | | | |
| 24 | Time Src | source list A | Random | list | Time jack |
| 25 | Time LFO | 7 LFO shapes | Sine | list | Time jack |
| 26 | Time Rate | jack rate list | 1 bar | rate | Time jack |
| 27 | Note Base | C-1–G8 | C3 | note name | the Note source's zero |
| 28 | Size Src | source list A | Random | list | Size jack |
| 29 | Size LFO | 7 LFO shapes | Sine | list | Size jack |
| 30 | Size Rate | jack rate list | 1 bar | rate | Size jack |
| 31 | LFO Phase | Free / Note | Free | list | as Plates and Frings |
| | **Page 5** | | | | |
| 32 | Dens Src | source list B | Off | list | Density jack |
| 33 | Dens Amt | ±100% | 0% | % | Density jack, linear |
| 34 | Dens LFO | 7 LFO shapes | Sine | list | Density jack |
| 35 | Dens Rate | jack rate list | 1 bar | rate | Density jack |
| 36 | Assign Src | source list B | Off | list | assignable jack |
| 37 | Assign Amt | ±100% | 0% | % | assignable jack, linear |
| 38 | Assign LFO | 7 LFO shapes | Sine | list | assignable jack |
| 39 | Assign Rt | jack rate list | 1 bar | rate | assignable jack |
| | **Page 6** | | | | |
| 40 | Shape Src | source list A | Random | list | Shape jack |
| 41 | Shape LFO | 7 LFO shapes | Sine | list | Shape jack |
| 42 | Shape Rate | jack rate list | 1 bar | rate | Shape jack |
| 43 | Assign To | Feedback / Dry/Wet / Reverb | Feedback | list | where the assignable jack goes |
| 44 | Pitch Src | source list A | Random | list | Pitch jack |
| 45 | Pitch LFO | 7 LFO shapes | Sine | list | Pitch jack |
| 46 | Pitch Rate | jack rate list | 1 bar | rate | Pitch jack |

Page 6 ends with one free slot.

## Beans (synth): parameters
The same positions as the FX wherever the control is the same.

| ID | Name | Range | Default | Display | Drives |
|---|---|---|---|---|---|
| | **Page 1** | | | | |
| 0 | Density | 0–100% | 80% | `Even 40%` / `Middle` / `Random 58%` | `density.base` = knob |
| 1 | Wave | 0–100% | 25% | % | `time.base`, kept at or below 0.9999: position in the bank's 16 waves |
| 2 | Size | 0–100% | 75% | `Rev 400 ms`, `364 ms` | `size.base`: grain length and direction; no Delay here |
| 3 | Shape | 0–100% | 50% | % | `shape.base`: the grain's fade |
| 4 | Pitch | −24…+24 st | 0 st | `+7.0 st` | transposes the played note, through the module's knob curve |
| 5 | Freeze | Off / On | Off | list | the FREEZE button; combined with Frz Src by OR |
| 6 | Bank | Sine / Tri Stack / Drawbars / Tri-Saw / Burst / Formant / Digi Metal / Braids / FM 1 / FM 2 / FM 3 / FM 4 | Sine | list, saved as 0–11 | `mix.feedback`, at a value that selects exactly that bank |
| 7 | Dry/Wet | 0–100% | 50% | % | `mix.dry_wet`: 0% = steady tone, 100% = grains |
| | **Page 2** | | | | |
| 8 | Seed Latch | Off / On | Off | list | the SEED button: On = LOCKED, Off = OFF |
| 9 | Wave Amt | ±100% | 0% | % | `time.attenuverter`, knob curve |
| 10 | Size Amt | ±100% | 0% | % | `size.attenuverter`, knob curve |
| 11 | Shape Amt | ±100% | 0% | % | `shape.attenuverter`, knob curve |
| 12 | Pitch Amt | ±100% | 0% | % | `pitch.attenuverter`, knob curve: randomness only |
| 13 | Quality | Dirty Tape / Clean Tape / Vintage / Digital | Digital | list, saved as 0–3 in this order | `Synth::Resolution`: bit depth only |
| 14 | Velocity | 0–100% | 60% | % | steady tone level = (1 − Velocity) + Velocity × note velocity |
| 15 | Reverb | 0–100% | 0% | % | `mix.reverb_amount` |
| | **Page 3** | | | | |
| 16 | Seed Src | Off / Notes / Clock | Notes | list | what's plugged into SEED |
| 17 | Seed Rate | jack rate list | 1/16 | rate | the clock for Seed Src = Clock |
| 18 | Frz Src | Off / Notes / Clock | Off | list | what's plugged into FREEZE |
| 19 | Frz Rate | jack rate list | 1 bar | rate | the clock for Frz Src = Clock |
| 20 | Env Attack | 0.5 ms–10 s | 2 ms | time | steady tone, and ADSR source |
| 21 | Env Decay | 5 ms–10 s | 200 ms | time | steady tone, and ADSR source |
| 22 | Env Sus | 0–100% | 70% | % | steady tone, and ADSR source |
| 23 | Env Rel | 5 ms–10 s | 300 ms | time | steady tone, and ADSR source |
| | **Page 4** | | | | |
| 24 | Wave Src | source list A | Random | list | Wave jack |
| 25 | Wave LFO | 7 LFO shapes | Sine | list | Wave jack |
| 26 | Wave Rate | jack rate list | 1 bar | rate | Wave jack |
| 27 | Note Base | C-1–G8 | C3 | note name | the Note source's zero |
| 28 | Size Src | source list A | Random | list | Size jack |
| 29 | Size LFO | 7 LFO shapes | Sine | list | Size jack |
| 30 | Size Rate | jack rate list | 1 bar | rate | Size jack |
| 31 | LFO Phase | Free / Note | Free | list | as Plates and Frings |
| | **Page 5** | | | | |
| 32 | Dens Src | source list B | Off | list | Density jack |
| 33 | Dens Amt | ±100% | 0% | % | Density jack, linear |
| 34 | Dens LFO | 7 LFO shapes | Sine | list | Density jack |
| 35 | Dens Rate | jack rate list | 1 bar | rate | Density jack |
| 36 | Assign Src | source list B | Off | list | assignable jack |
| 37 | Assign Amt | ±100% | 0% | % | assignable jack, linear |
| 38 | Assign LFO | 7 LFO shapes | Sine | list | assignable jack |
| 39 | Assign Rt | jack rate list | 1 bar | rate | assignable jack |
| | **Page 6** | | | | |
| 40 | Shape Src | source list A | Random | list | Shape jack |
| 41 | Shape LFO | 7 LFO shapes | Sine | list | Shape jack |
| 42 | Shape Rate | jack rate list | 1 bar | rate | Shape jack |
| 43 | Assign To | Bank / Dry/Wet / Reverb | Bank | list | where the assignable jack goes |
| 44 | Key/Fixed | Key, C0–C6 | Key | `Key`, `G1` | the repo's Pitch row, renamed; see Notes |
| 45 | Bend | 0–24 st | 2 st | `2 st` | pitch bend range |
| 46 | Drone | Off / On | Off | list | On = the steady tone never stops, as on the module |

Page 6 ends with one free slot. The synth has no Pitch jack: the notes are what's plugged into PITCH, the same rule as V/OCT on Plates and Frings.

## Knob curves and texts
- **Pitch:** the row stores knob travel, −1 to +1; the module's curve turns it into semitones, with its flat spots at 0, 1, 3, 4, 7, 12 and 24. The text shows the resulting semitones.
- **Time, Size, Shape and Pitch Amt:** the module's curve. With v = Amt ÷ 2, the engine gets (2 ÷ 0.47) × v × max(|v| − 0.03, 0). So the first 6% either side of the centre does nothing, and ±100% gives ±1. The text shows the knob's travel.
- **Density:** `Middle` from 48 to 52%. Elsewhere the number is the distance from the middle: `Even` on the left, `Random` on the right. It's worked out from this knob alone, so it's true whatever Seed is doing.
- **Size:** the grain length from the module's own formula, with `Rev` below 33.3%. Examples: 0% `Rev 4.0 s`, 33.4% `8 ms`, 50% `33 ms`, 75% `364 ms`. The FX reads `Delay` above 99%.
- **Input Gain:** one stepped row, −1 to 32. −1 = `Auto`, which is setting 0 in the module's code. 0 dB is sent as setting 1, because 0 means Auto. Other steps use the setting nearest that gain; the top step is the module's maximum.
- **Smoothing:** pots, and the Time, Size, Shape and Assign inputs, are smoothed as in the firmware's `cv_reader.cc`, 4,000 times a second. A `Note` or `Velocity` source skips it, so its value is in place before that note's grain starts. Loading a state sets everything at once, with no glide.

## Seed: what starts a grain
`Seed Src` is the cable; `Seed Latch` is the button. The engine gets exactly what the module would.

| Seed Src | Latch On | Latch Off |
|---|---|---|
| **Off** | Runs freely: `Even` = steady, `Middle` = silent, `Random` = random (**FX default**) | No grains, as when nobody presses the button |
| **Notes** | `Even` = every 1, 2, 3, 4, 6, 8, 12 or 16 notes, counted from the far left; `Middle` = silent; `Random` = the chance of a grain per note | `Middle` = one grain per note; either side, a held note makes a roll (**synth default**) |
| **Clock** | The same as Notes, counting ticks | `Middle` = one grain per tick; either side, a roll during the first half of each tick |

- **Notes gate:** high while any note is held. Every note-on goes low for one sample and then high, so it always counts as a new hit.
- The 2.5 ms delay the firmware puts on SEED isn't needed.

## Freeze
Held when the `Freeze` knob is On **or** `Frz Src` is high.
- **Notes:** held while any note is down. **Clock:** held for the first half of each cycle.
- **On the FX:** recording stops; dry still passes; new grains keep reading the held sound; Feedback does nothing.
- **On the synth:** no new grains; the sounding ones hold; the steady tone keeps following notes and the ADSR.

## Notes, velocity, pressure, strip and bend

| | Beans FX | Beans |
|---|---|---|
| **Notes** | Nothing until a jack, Seed Src or Frz Src uses them. They never change pitch by themselves. | Set the pitch and open the ADSR. Seed Src Notes starts grains. |
| **Several notes** | The last one counts. | Last note only. Letting go returns to the note still held, with no new hit. Two notes at the same instant: the later one received wins. |
| **Velocity** | Source only | Steady tone level, by the Velocity knob; also a source |
| **Pressure** | Source only | Source only |
| **Strip (CC1)** | Source only | Adds to Wave, full strip = full range, stopping at the end; also a source |
| **Bend** | Source only | Pitch, by the Bend knob; also a source |

A default job stops as soon as that control is picked as a source on any jack, as in the main spec.

**Synth pitch** = note + Pitch knob + bend, where C3 (MIDI 48, 130.8 Hz) is 0. On `Key/Fixed`, a fixed note replaces the played one; notes still trigger and still feed the Note source. Each grain keeps the pitch it started with.

**ADSR**
- **Beans:** opens on each note-on from its current level, and releases when the last note is let go. It shapes only the steady tone, before the mix with the grains, so grains and reverb ring on. With `Drone` On the tone is always fully open.
- **Beans FX:** a source only. It follows notes; without MIDI, each detected hit runs Attack → Decay → Release, as on Frings FX.

## Jacks

**Source lists**
- **A** (Time/Wave, Size, Shape, Pitch): `Random` · ADSR · LFO · Note · Strip · Bend · Velocity · Pressure. `Random` means nothing is plugged in, so the module's own randomness runs.
- **B** (Density, Assign): the same, with `Off` first.
- The FX adds `Follower` at the end of both. It reads the input before Input Gain.

Source ranges, LFO shapes, the rate list and LFO Phase are as in the main spec.

**What Amt does on Time/Wave, Size, Shape and Pitch.** This is the module's own knob, and it isn't the same as on Plates and Frings:

| | `Random` | Any other source |
|---|---|---|
| **Right** | even randomness | how much of the source |
| **Left** | mostly small changes, some large | the source sets how much *randomness*; only its positive half counts |

In a cloud the dice roll once per grain. In Delay, and on the synth's steady tone, they wander slowly.

**What Amt 100% does**

| Jack | Amt 100% | Note source at 100% |
|---|---|---|
| Time / Wave | ± the full range | pads 1–16 spread evenly from 0 to full: (note − Note Base) ÷ 15 |
| Size | ± the full range. In Delay, Size Amt is the filter: left low-pass, right high-pass, centre off, and a source moves it | as Time |
| Shape | ± the full range | as Time |
| Pitch (FX) | ±24 semitones; on `Random`, up to ±24 | 1 semitone per note, not limited to 16 pads |
| Density | ± the full range near the middle. Further out it becomes grain *pitch*, up to ±5 octaves; with Seed Latch On and notes or a clock patched, it always moves the knob | 1 V per octave: (note − Note Base) ÷ 60. At `Even 100%`, C3 gives 131 grains a second, a playable pitch |
| Assign → Feedback, Dry/Wet, Reverb | ± the full range | as Time |
| Assign → Bank (synth) | ± all 12 banks | 1 bank per note |

The module's limits apply after the sum. Amt has no effect on Seed and Freeze, which are gates.

**Size's jack can't reach Delay:** only the Size knob itself can.

## Clock and transport
- `Seed Rate` and `Frz Rate` use the jacks' rate list and rules: locked to song position, running on at the tempo when stopped, 120 BPM if no tempo arrives.
- **Ticks are sample-accurate:** high for the first half of each cycle.
- **Divisions land on the beat.** When playback starts or jumps, the divider's count is set from the song position (tick number, modulo 48). The module would carry on its old count.
- **Clocked Delay:** the delay is the time between ticks, right from the second tick on. Ticks 4 s or more apart don't change the delay, as on the module.

## States

| State | What must happen |
|---|---|
| **Entering or leaving Delay** (FX) | Size above 99% for 1.5 s enters; below 98% leaves. The wet sound dips as it switches. A note or clock in Seed sets the delay time; with Seed Src Off, Density sets it. |
| **Delay, frozen** | Loops slices: Time picks the slice, Density its length. |
| **Quality change, FX** | Wipes the recording. Fade the output out and in over about 10 ms; the module's quarter-second mute isn't copied. Time finds silence until it refills. |
| **Quality change while frozen, FX** | Nothing happens until Freeze lets go; then it changes and wipes. The knob already shows the new choice. |
| **Quality change, synth** | Takes effect at once, frozen or not. |
| **Silent middle** | Density 48–52% makes no grains when latched. That's the module. |
| **Dry/Wet 0%, FX** | The input at −2.5 dB, plus Reverb. Not corrected. *As built (2026-12-21):* on Dirty Tape it depends on the input's level, −3.4 dB for a −6 dBFS sine, because that quality soft-clips its input. Upstream does the same. |
| **Host input is one channel** | The module's mono mode: twice the recording length. A change between mono and stereo wipes the recording. |
| **Host stops or starts playing** | The recording stays. |

**Latency:** one steady figure for all qualities, padded to the longest. Changing Quality never changes it.

## Saving: required

### Frozen when saved (FX)
Whether the knob or `Frz Src` is holding it, a reopened project is **still frozen and sounds the same from the first block**. The state holds:
- every knob;
- the full recording, all 784,384 bytes (not the firmware's shorter 768,000), and the write position;
- the recording's own Quality and its mono/stereo setting. If the Quality knob is waiting on a change, both are kept;
- whether Delay was active, and the clock interval, so a clocked delay is right at once.

On loading:
1. Everything is in place before the first block. No fade-in, no refill, no knob glide.
2. **A project saved in Delay starts in Delay at full level.** Left alone, the engine would play 1.5 s of cloud. Set its mode directly, or run it silently ahead of time, never on the audio thread. This applies unfrozen too.
3. The first grain starts in the first block where the Seed settings allow one.

**What can differ:** the dice, so a random cloud is the same sound but not the same grains. The reverb tail and grains already in the air start fresh.

### Not frozen when saved (FX)
Nothing is being held, so only the settings are saved. It reopens recording from empty, and grains appear as it fills.

### Frozen when saved (synth)
There's no recording, but a held chord is still what he'd expect back. Save the sounding grains (their pitch, wave, position, level, pan and time left) and restore them held. Reading grain state from our own files is proven for the cloud, not for the synth, and writing it back isn't proven at all: hence choice 4.

### Rules for the state
- It's a new, permanent section after the existing knob entries, with its own version number and length. Knob entries keep today's format.
- It's never half-written: if Freeze lets go during a save, the engine keeps the recording still until the copy is finished. The audio thread never waits or allocates.
- If the section is missing, too short or damaged, the knobs still load and Freeze opens Off.
- Loading a state into a running plug-in (undo, a preset) follows the same rules.

## Faults to guard
All three are from `tech.md`; none needs upstream edits.
1. **Clock crash:** drop ticks for the first 32 samples of delay mode, and keep ticks at least 32 samples apart. Count samples at the engine's own rate. A restored delay counts as a fresh start.
2. **Reading outside the recording:** in Delay, frozen, latched, with no clock, never let the loop get longer than the recording. *As built (2026-12-21):* the plug-in works out the loop length and stops it at the whole recording (`DelayGuard.h`). v1 said to limit the Density jack to −4.8 V; that doesn't help: 22 of 150 test runs still crashed, as many as with no guard. With the length limit, 0 of 300.
3. **Reading past the wave table:** keep Wave and its Amt at or below 0.9999 after the knob curve, and limit the summed jack so that the result can't reach 1.0.

Also: give each instance its own random seed, build with the quiet header so the synth never prints, and replace NaN or infinity at the input with silence.

## Page-1 fallback
If only page 1 shows, a `Patch` knob is added as **ID 47** on both plug-ins, in slot 8. Shape moves to the front of page 2. Everything after Shape on page 1 shifts one slot left, so Dry/Wet stays on page 1. While a preset is chosen it overrides only the knobs listed, and doesn't move them. If Macros reach later pages, this isn't needed.

**Beans FX**

| Patch | Sets |
|---|---|
| `Unpatched` | nothing |
| `Rand Time` | Time Src Random, Time Amt +70% |
| `Rand Pitch` | Pitch Src Random, Pitch Amt −60% |
| `LFO>Time` | Time Src LFO, Triangle, 1 bar, Amt +60% |
| `S&H>Time` | Time Src LFO, S&H, 1/8, Amt +80% |
| `Note>Pitch` | Pitch Src Note, Amt +100% |
| `Follow>Siz` | Size Src Follower, Amt +60% |
| `Clk Seed` | Seed Src Clock, 1/16, Latch On |
| `Note Seed` | Seed Src Notes, Latch Off |
| `Clk Freeze` | Frz Src Clock, 1 bar |
| `Reverb` | Reverb 60% |
| `Dirty Tape` | Quality Dirty Tape |

**Beans**

| Patch | Sets |
|---|---|
| `Unpatched` | nothing |
| `Rand Wave` | Wave Src Random, Wave Amt +60% |
| `Rand Pitch` | Pitch Amt −60% |
| `LFO>Wave` | Wave Src LFO, Triangle, 1 bar, Amt +60% |
| `Note>Wave` | Wave Src Note, Amt +100%, Key/Fixed C3 |
| `Vel>Size` | Size Src Velocity, Amt +50% |
| `Clk Seed` | Seed Src Clock, 1/16, Latch On |
| `Drone` | Drone On, Seed Src Off, Latch On |
| `Reverb` | Reverb 60% |
| `Dirty Tape` | Quality Dirty Tape |

## Device tests to add
1. **Save, close, reopen** with one frozen Beans FX: is it still frozen, with the same sound and knobs? Repeat in Delay, and on each Quality.
2. **The same with four frozen instances.** Do all four return, each with its own recording? How long do save and load take, and how big is the project? Then try eight.
3. **Undo and autosave** with a frozen instance: any click, dropout or delay?
4. **A held synth chord:** save, close, reopen.
5. **CPU:** worst cloud, and the synth, one instance and then several, at the smallest audio buffer.
6. **Notes into the FX:** with `Note Seed`, do pads start grains? Do they also play the Sound's own instrument?
7. **Tempo and start:** `Clk Seed` on a drum loop. Does it sit on the beat from bar 1?

## Acceptance checks
Render at 48 kHz unless it says otherwise. "Matches" means byte-identical where both sides use the same random seed, and otherwise within 1e-6.

**Sounds like the module**
1. FX, Digital, 48 kHz: ten settings covering cloud, delay, freeze and each Seed row match `beads_render` with the equivalent options.
2. Beans with `Drone` On matches upstream's own `Synth`, with and without grains.
3. Dry/Wet 0%, Reverb 0%, a −6 dBFS sine: output is −2.5 dB ±0.1 from the input on Digital, Vintage and Clean Tape. *As built (2026-12-21):* −3.4 dB ±0.1 on Dirty Tape, as upstream.
4. Defaults on a drum loop: wet sound within 1 s. Beans defaults: a sound on the first note, and the tone falls silent after the last note-off plus the release.
5. All 12 banks: each list position selects its own bank, going up and coming down.
6. Each table row under Seed: count the grains and compare.
7. Mono: with two notes held, the last one sounds; letting it go returns to the first with no new grain.

**Saving**

8. FX frozen in each Quality, stereo and mono: save, make a **new instance**, load, save again. The two states are byte-identical, and the recordings match.
9. Load that state into two new instances with the same random seed: their audio is identical for 10 s.
10. Original against reopened: Reverb 0%, all Amts 0%, Density `Middle`, Latch Off, Seed Src Notes. Let the original's grains finish, then play the same notes to both. The grains match.
11. Save frozen in Delay, load in a new instance: full-level delay from the first block, no 1.5 s of cloud, no fade. Again with Seed Src Clock: the delay time is right on the first repeat.
12. Freeze with a Quality change waiting, save, load: still the old recording; letting go changes Quality and wipes.
13. Save unfrozen: the state holds knobs only. Load: it records from empty and nothing is stuck silent.
14. Save repeatedly while Freeze flips every block: no torn recording, no audio dropout, clean under the thread checker.
15. Cut the state short at 20 places: knobs load, Freeze is Off, no crash.
16. Beans, held chord: save, new instance, load. The held grains match the original's. If this can't pass, choice 4 goes back to him.

**Safety**

17. The three faults, provoked as `tech.md` describes, with the address and undefined-behaviour checkers on: no report and no crash. Include a restored delay with a tick on the first sample.
18. Every parameter to both ends and random automation for 10 minutes: no NaN, no infinity, nothing beyond ±1.
19. Host rates of 44.1, 48 and 96 kHz in all four qualities: pitch right within 1 cent on the digital ones; the reported latency never changes.
20. `Clk Seed` at 60, 120 and 174 BPM: ticks on the exact sample; `Even` at ÷4 lands on the beat after start, stop and jump.
21. Two instances: each renders the same alone as beside the other.

**House checks**

22. Names are 10 characters or fewer and unique; the exported table equals this spec.
23. Validator 47/0, ctest and `plugin_checks.sh`, default and page-1 builds.
24. Plaits, Rings and Frings FX render byte-identical to before.
25. No file under `plugins/third_party/` is edited.
