# Beans and Beans FX

What the two plug-ins do. This file is the source of truth: the code should match it.

Both are the Mutable Instruments **Beads** module, rebuilt for Maschine. Beads chops sound into short overlapping pieces, called grains.

- **Beans FX** is an effect. It makes grains, or a delay, from the sound you feed it.
- **Beans** is an instrument. It is the synth inside Beads: a steady tone, plus grains made from built-in waves.

The module turns into the synth when nothing is plugged into its audio inputs. Here the plug-in you load decides, so a silent input never switches it. Adam asked for a straight port: "I want to just build the module for maschine". Where this file is silent, the module's firmware decides.

**Contents:** [Knob pages](#knob-pages) · [What each knob does](#what-each-knob-does) · [What starts a grain](#what-starts-a-grain-seed) · [Pads, velocity, pressure, bend and strip](#pads-velocity-pressure-bend-and-strip) · [Patching](#patching) · [Envelope](#envelope) · [Freeze](#freeze) · [What saves](#what-saves-with-the-project) · [Delay](#delay-beans-fx) · [Quality](#quality) · [Outputs](#outputs) · [Differences from the module](#differences-from-the-module) · [Open choices](#open-choices) · [Warnings](#warnings) · [Details for whoever changes the code](#details-for-whoever-changes-the-code)

## Knob pages

Each plug-in has 47 knobs on 6 pages, in this order on the Maschine+ and on the web page. Where a slot differs, Beans is first and Beans FX second.

1. **Bank / Feedback** · **Wave / Time** · Size · Pitch · Density · Shape · Freeze · Dry/Wet
2. Quality · **Wave Amt / Time Amt** · Size Amt · Pitch Amt · Seed Latch · Shape Amt · **Velocity / Input Gain** · Reverb
3. Env Attack · Env Decay · Env Sus · Env Rel · Seed Src · Seed Rate · Frz Src · Frz Rate
4. **Wave Src / Time Src** · **Wave LFO / Time LFO** · **Wave Rate / Time Rate** · Note Base · Size Src · Size LFO · Size Rate · LFO Phase
5. Dens Src · Dens Amt · Dens LFO · Dens Rate · Assign Src · Assign Amt · Assign LFO · Assign Rt
6. Assign To · Shape Src · Shape LFO · Shape Rate · **Key/Fixed / Pitch Src** · **Bend / Pitch LFO** · **Drone / Pitch Rate** · (empty)

Each Amt on page 2 sits under its own knob on page 1.

## What each knob does

### Page 1

| Knob | Range | Default | What it does |
|---|---|---|---|
| Bank (Beans) | 12 banks | Sine | Picks a set of 16 waves: Sine, Tri Stack, Drawbars, Tri-Saw, Burst, Formant, Digi Metal, Braids, FM 1, FM 2, FM 3, FM 4 |
| Feedback (FX) | 0–100% | 0% | Sends the output back into the recording |
| Wave (Beans) | 0–100% | 25% | Position among the bank's 16 waves |
| Time (FX) | 0–100% | 10% | Where grains start: 0% is just now, 100% the oldest sound |
| Size | 0–100% | 75% | Grain length and direction, see below |
| Pitch | −24 to +24 st | 0 st | FX: grain pitch. Beans: transposes the played note |
| Density | 0–100% | 80% (`Random 60%`) | How often grains start, see below |
| Shape | 0–100% | 50% | How each grain fades in and out |
| Freeze | Off / On | Off | Holds the sound, see [Freeze](#freeze) |
| Dry/Wet | 0–100% | 50% | FX: your sound to grains. Beans: steady tone to grains |

- **Size** runs backwards on the left and forwards on the right. 0% reads `Rev 4.0 s`, a third of the way up is about 8 ms, 50% is `33 ms`, 75% is `364 ms`, 100% is 4 s. Backwards is below 33.3%. On the FX, above 99% it reads `Delay` and becomes a [delay](#delay-beans-fx). Beans has no delay.
- **Density** reads `Even` on the left (steady grains), `Middle` from 48 to 52%, and `Random` on the right. The number is the distance from the middle. With Seed Latch On, the middle is silent, as on the module.
- **Pitch** lingers at 0, 1, 3, 4, 7, 12 and 24 semitones, as the module's knob does.

### Page 2

| Knob | Range | Default | What it does |
|---|---|---|---|
| Quality | Dirty Tape, Clean Tape, Vintage, Digital | Digital | The recorder's character, see [Quality](#quality) |
| Wave / Time Amt, Size Amt, Shape Amt, Pitch Amt | ±100% | 0% | Randomness, or how much a patched source moves the knob, see [Patching](#patching) |
| Seed Latch | Off / On | Beans Off, FX On | The module's SEED button |
| Velocity (Beans) | 0–100% | 60% | How much velocity changes the steady tone's level |
| Input Gain (FX) | Auto, 0 to +32 dB in 1 dB steps | 0 dB | Level going in. `Auto` is one step below 0 dB |
| Reverb | 0–100% | 0% | The module's reverb |

### Pages 3 to 6

| Knob | Range | Default |
|---|---|---|
| Env Attack | 0.5 ms–10 s | 2 ms |
| Env Decay | 5 ms–10 s | 200 ms |
| Env Sus | 0–100% | 70% |
| Env Rel | 5 ms–10 s | 300 ms |
| Seed Src | Off, Notes, Clock | Beans Notes, FX Off |
| Seed Rate | rate list | 1/16 |
| Frz Src | Off, Notes, Clock | Off |
| Frz Rate | rate list | 1 bar |
| Wave / Time, Size, Shape, Pitch Src | Random, then the source list | Random |
| Dens Src, Assign Src | Off, then the source list | Off |
| Dens Amt, Assign Amt | ±100% | 0% |
| every LFO | Sine, Triangle, Saw Up, Saw Down, Square, Random, S&H | Sine |
| every jack's Rate | rate list | 1 bar |
| Note Base | C-1–G9 | C3 |
| LFO Phase | Free, Note | Free |
| Assign To | Beans: Bank, Dry/Wet, Reverb. FX: Feedback, Dry/Wet, Reverb | Bank / Feedback |
| Key/Fixed (Beans) | Key, or a fixed C0–C6 | Key |
| Bend (Beans) | 0–24 st | 2 st |
| Drone (Beans) | Off / On | Off |

The **rate list**: the left half of the knob has 17 clock divisions from 8 bars to 1/32, with dotted and triplet steps. The right half runs from 0.02 to 20 Hz.

## What starts a grain (Seed)

On the module, SEED has a jack and a button. `Seed Src` is what's in the jack and `Seed Latch` is the button.

| Seed Src | Latch On | Latch Off |
|---|---|---|
| Off | Grains run freely: `Even` steady, `Middle` silent, `Random` random. **The FX starts here** | No grains |
| Notes | `Even`: a grain every 1, 2, 3, 4, 6, 8, 12 or 16 notes, counted from the far left. `Middle`: silent. `Random`: the chance of a grain per note | `Middle`: one grain per note. Either side: a held note makes a roll. **Beans starts here** |
| Clock | As Notes, counting ticks | `Middle`: one grain per tick. Either side: a roll during the first half of each tick |

Every new note counts as a new hit, even while another is held.

## Pads, velocity, pressure, bend and strip

| | Beans | Beans FX |
|---|---|---|
| Pads | Set the pitch, open the envelope and start grains | Do nothing until Seed Src, Frz Src or a jack uses them. They never change pitch by themselves |
| Several pads | One note at a time, the newest. Letting go returns to a pad still held, with no new hit | The newest counts |
| Velocity | Level of the steady tone only | Source only |
| Pressure | Source only | Source only |
| Bend | Pitch, by the Bend knob | Source only |
| Touch strip | Adds to Wave. The full strip is the full range, stopping at the end | Source only |

"Source only" means it does nothing until you pick it as a jack's Src. On Beans, the strip and bend lose their usual job when any jack uses them. Velocity keeps its job.

- **Beans' pitch** is the note, plus Pitch, plus bend. With Key/Fixed on a note, every pad plays that note, and pads still trigger and still feed the Note source.
- Each grain keeps the pitch it started with.
- **Velocity** sets the tone to (1 − Velocity) + Velocity × how hard you hit. Grains keep the module's own level.

## Patching

Each input, or jack, has a source (Src), an amount (Amt), and its own LFO shape and rate. The LFO knobs matter only when Src is LFO.

- **Sources:** ADSR, LFO, Note, Strip, Bend, Velocity, Pressure. Beans FX adds Follower, the level of the incoming sound before Input Gain.
- **Jacks:** Wave or Time, Size, Shape, Density and Assign, plus Pitch on the FX. Beans has no Pitch jack because the pads are plugged in there.
- **Assign** is one jack that moves whatever Assign To names.
- **LFO Phase:** `Free` keeps LFOs running. `Note` restarts them at each note. On the FX, `Note` also restarts them at each hit it hears while no note is held.

### Amt on Wave/Time, Size, Shape and Pitch

This is the module's own knob, and it isn't the same as on Plates and Frings.

| | Src on Random (nothing plugged in) | Any other source |
|---|---|---|
| Turn right | Even randomness | How much of the source |
| Turn left | Mostly small changes, some large | The source sets how much *randomness*. Only its positive half counts |

In a cloud of grains, the randomness is rolled once per grain. In Delay, and on Beans' steady tone, it wanders slowly. The first 6% either side of the middle does nothing. Beans' Pitch Amt only adds randomness.

### How far Amt 100% reaches

| Jack | Most sources | Note |
|---|---|---|
| Wave / Time, Size, Shape, Assign | The full range, up or down | Pads 1–16 from Note Base spread evenly from 0 to full |
| Pitch (FX) | ±24 semitones | 1 semitone per note, not limited to 16 pads |
| Density | The full range near the middle. Further out it becomes the grains' own *pitch*, up to ±5 octaves | One octave per octave. At `Even 100%`, C3 gives 131 grains a second, a playable pitch |
| Assign to Bank (Beans) | All 12 banks | 1 bank per note |

With Seed Latch On and Seed Src on Notes or Clock, the Density jack always just moves the knob. The module's limits apply after everything is added. The Size jack can't reach Delay: only the knob can.

### Clocks

Synced rates follow the song position. They keep running at the tempo when the song stops, and use 120 BPM if no tempo arrives. Seed and Freeze clocks are high for the first half of each cycle. Divisions land on the beat, even after a start or a jump. The module would carry on its old count.

## Envelope

- **Beans:** the envelope opens at each note, from wherever it is, and releases when the last note is let go. It shapes only the steady tone, so grains and reverb ring on. With Drone On, the tone is always fully open.
- **Beans FX:** the envelope is only a source. Notes open and close it. While no note is held, each hit it hears in the incoming sound runs Attack, Decay and Release once, skipping Sustain.

## Freeze

The sound is held when the Freeze knob is On **or** Frz Src is high. Frz Src on Notes holds while any note is down. On Clock it holds for the first half of each cycle.

- **Beans FX:** recording stops. Your dry sound still passes. New grains keep reading the held sound. Feedback does nothing.
- **Beans:** the sounding grains hold and no new ones start. The steady tone keeps following your pads, so you can play over a held chord.

## What saves with the project

Adam: "The frozen recording has to save. If I save the project, close it, and open it up, it needs to be there with all the same settings and stuff".

| | Saved | Starts fresh |
|---|---|---|
| Beans FX, frozen | Every knob and the whole recording, about 785 KB | Reverb tail, grains in the air, the random order of grains |
| Beans, frozen | Every knob and up to 32 held grains, about 3.8 KB | Reverb tail |
| Either, not frozen | Every knob | Everything else. The FX records from empty |

- It reopens frozen and sounding at once, with no fade, refill or knob glide. It doesn't matter whether the knob or Frz Src was holding it.
- If Frz Src was holding it, it stays held until that input next goes high.
- A project saved in Delay opens in Delay at full level, with the right clocked time.
- If the held sound is missing or damaged, the knobs still load and Freeze goes to Off.
- Undo and presets follow the same rules. Loading one that wasn't frozen empties Beans FX's recording. On Beans, it cuts a held note.
- Stopping or starting the song doesn't touch the recording.

## Delay (Beans FX)

- Hold Size above 99% for 1.5 seconds to enter Delay. Go below 98% to leave. The wet sound dips as it switches.
- With Seed Src Off, Density sets the delay time. Notes or a clock on Seed set it instead: the delay is the time between ticks, right from the second tick on. Ticks 4 seconds or more apart don't change it.
- With a clock, Density picks 1/16 to 1/1 of that time on the left and 1/1 to 1/16 on the right. Time multiplies it by 1 to 16.
- Size Amt becomes a filter: left takes off the top, right takes off the bottom, the centre is off. A source can move it.
- **Frozen**, it loops slices. Time picks the slice and Density its length.

## Quality

| | Dirty Tape | Clean Tape | Vintage | Digital |
|---|---|---|---|---|
| FX recording, stereo in | 16 s | 10.7 s | 8 s | 4 s |
| FX recording, mono in | 32 s | 21.3 s | 16 s | 8 s |
| FX character | Wobble and soft clipping | Soft clipping | Slightly crushed, about 12 bits | Clean |
| Beans, steady tone | 4 bits | 16 bits | 7 bits | 16 bits |
| Beans, grains | 4 bits | 6 bits | 7 bits | 16 bits |

- **On the FX, changing Quality wipes the recording.** The output fades out and back in over about 10 ms. Time finds silence until the recording refills. A change between mono and stereo input wipes it too.
- While the FX is frozen, a new Quality waits. The knob shows the new choice, and letting go of Freeze makes the change and wipes.
- On Beans it only changes bit depth, at once, frozen or not.

## Outputs

One stereo pair. Left and right are one sound, not two, so there's no A > B or Spread knob.

At Dry/Wet 0%, Beans FX passes your sound 2.5 dB quieter, as the module does. On Dirty Tape the drop depends on the level: 3.4 dB for a loud (−6 dBFS) sine, because that quality soft-clips its input. Beans' steady tone is at half level there, also as the module.

The delay the FX reports to Maschine is the same for every Quality: 175 samples at 44.1 kHz, 188 at 48 kHz, 376 at 96 kHz.

## Differences from the module

| What | Why |
|---|---|
| Two plug-ins | You choose the synth by loading it |
| An LFO and source on every jack, a built-in envelope, Note as a source | The rule for all the plug-ins: nothing can be patched in from outside |
| No Random Mod | The module has its own randomness. Adam: "Yes remove custom randomness if it already comes with it" |
| Frozen sound saves in the project | Adam's requirement |
| Clock divisions land on the beat | They follow the song |
| No quarter-second mute on a Quality change | It belongs to the hardware |
| Left out: trigger output, one-grain mode, Trim, one jack to several targets | Not in this version |

Feedback is the first knob on the FX because the module has no "kind of sound" knob there. It's the same knob as Bank on the module. That order is Adam's call.

## Open choices

All are built as described. Adam hasn't confirmed them one by one.

1. **Input Gain starts at 0 dB, not Auto.** The module starts on Auto, which keeps adjusting: a quiet loop came out about 16 dB louder, and a reopened project has to listen again.
2. **Beans' tone has an envelope and Drone starts Off.** The module drones until you stop it. Drone On is the module.
3. **Velocity changes only the steady tone.** The module has no velocity. You can still patch it to any jack.
4. **A held chord on Beans saves too.** It isn't a recording, but his words cover it.
5. **The strip moves Wave on Beans,** until a jack uses the strip.
6. **Two names:** Key/Fixed, because the module has its own Pitch knob, and LFO for a jack's LFO shape, because it has its own Shape knob. Other plug-ins call the second one Shape.

**Not checked on the Maschine+:** whether a frozen sound survives save, close and reopen, how several frozen copies behave, whether pads and the strip reach an effect, and how much processor it uses. Adam reports that both plug-ins work on it. Also open: whether every mode and knob does something you can hear, as [STANDARDS.md](STANDARDS.md) asks. It hasn't been measured for Beans.

## Warnings

- **Drone On never stops.** Turn it Off, or turn Dry/Wet to 100% to hear only grains.
- **Changing Quality on Beans FX loses the recording.**
- **Auto on Input Gain can make quiet sound much louder:** up to +32 dB.
- Try frozen saves in a new project first. Each frozen Beans FX adds about 785 KB.

## Details for whoever changes the code

The code is in `plugins/plugins/beads/`. The module's own code is in `plugins/third_party/eurorack/beads/` and is never edited. The exported knob tables are `plugins/tests/param_tables/beans.json` and `beans-fx.json`.

**Knob IDs.** Saved projects refer to a knob by its row in the table in `BeadsParams.h`, 0 to 46. Never reorder rows. Add at the end. The page order is separate (`kDisplayOrder`) and safe to change. Quality saves as 0–3 and Bank as 0–11, in list order.

**Knob curves.**
- Pitch stores knob travel from −1 to +1, not semitones. The module's curve turns it into semitones.
- The four Amt knobs on page 2 store travel. With v = Amt ÷ 2, the engine gets (2 ÷ 0.47) × v × max(|v| − 0.03, 0). Dens Amt and Assign Amt are straight lines.
- Input Gain stores −1 to 32. −1 is Auto, which is setting 0 in the module's code, so 0 dB is sent as setting 1. Other steps use the nearest setting.
- Bank goes to the module's feedback input at the middle of that bank's share: (bank + 0.5) ÷ 12.
- The Note source gives (note − Note Base) ÷ 15, kept between 0 and 1. For Density it is (note − Note Base) ÷ 60, for Pitch one semitone per note, neither limited to 16 pads. On the FX it is 0 until the first note.
- C3, MIDI note 48, is 130.8 Hz and counts as 0 for Beans' pitch.

**Smoothing.** Knobs and the Wave/Time, Size, Shape and Assign jacks are smoothed as in the firmware's `cv_reader.cc`, 4,000 times a second. Note and Velocity sources skip it, so their value is in place before that note's grain starts. The firmware's 2.5 ms delay on SEED is left out because nothing needs it. Loading a project sets everything at once.

**Gates.** Each new note drops the Seed gate for one sample, so it always counts as a hit. Clock ticks land on the exact sample, except that on Beans the first tick after PLAY can be up to 11 samples late (from the code, not measured). After a start or a jump, the module's divider count is set to the tick number modulo 48.

**Beans' sound chain** (`SynthCore::process`) repeats the module's `Synth::Render` with a level on the steady tone before the mix. With Drone On it must match the module exactly.

**Faults in the module's code that we guard against.** All three are avoided by limiting what we send in.
1. *Division by zero in a frozen delay,* caused by a clock tick too soon after Delay starts, at any tempo. `DelayGuard.h` drops ticks in the first 32 samples of Delay and any less than 32 samples after the last. The count restarts when the recording is wiped. What's left of the Density jack is cleared when a clock takes over.
2. *Reading outside the recording,* in a frozen delay that is latched, with no clock and a negative Density jack. The guard works out the loop length and stops it at the whole recording. Limiting the jack's voltage was tried and doesn't help.
3. *Reading past the last wave.* Wave and its Amt stay at or below 0.9999. In the last bank, the sum with a jack does too.

**Also needed:**
- Every engine object must start from zeroed memory, or two copies sound different.
- Each copy keeps its own random numbers, because the module's code shares one set.
- `plugins/upstream/beads_shim/` removes a console print from the synth.
- Bad input values (NaN or infinity) become silence.

**Sample rates.** Dirty Tape runs at 24 kHz, Vintage at 32, the other two at 48. Rate converters for all of them are built in advance, never on the audio thread. The reported delay is padded to the longest.

**The saved section** comes after the knob values, with its own tag, version, size and checksum. The format is permanent.
- Beans FX (`BREC`, version 1): Quality, mono or stereo, the write position, whether Delay was on, the clock interval and slice positions, levels, then 784,384 bytes of recording. The firmware saves only 768,000, which misses the end in three qualities.
- Beans (`BRHD`, version 1): limiter levels, the grain reuse order, and 24 values for each of the 32 grains.
- If a Quality change was waiting, both the knob and the recording's own Quality are kept.
- Only a wrong size, checksum, version, or a missing Quality or channel count refuses it. Any other odd value is pulled into range, so a good recording is never lost.
- While a save is copying, the engine keeps the sound held, so a save is never half-written. The audio thread never waits or allocates.
- Loading builds a whole new engine off the audio thread and swaps it in. A saved delay is set directly to Delay, because the module would play 1.5 seconds of cloud first.
- After loading, grains match the original on three qualities. Dirty Tape matches in level only, because its wobble is random and isn't saved.
