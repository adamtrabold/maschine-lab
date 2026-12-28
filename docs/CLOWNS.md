# Clowns and Clowns FX

What the two plug-ins do. This file is the source of truth: the code should match it.

Both are the Mutable Instruments **Clouds** module, rebuilt for Maschine, with two extra modes from Matthias Puech's Parasites firmware.

- **Clowns** is an instrument. It is only the **Resonestor** mode: two voices of four tuned strings, plucked by your pads.
- **Clowns FX** is an effect. It has all six modes, opens in Granular, and works on the sound you feed it.

Clowns has one mode because the other five only process incoming sound. Adam: "Any mode should not give me settings that don’t do anything". Where this file is silent, the module's firmware decides.

**Contents:** [Warnings](#warnings) · [Knob pages](#knob-pages) · [What each knob does](#what-each-knob-does) · [Pads, velocity, pressure, bend and strip](#pads-velocity-pressure-bend-and-strip) · [Patching](#patching) · [Envelope](#envelope) · [Freeze](#freeze) · [What saves](#what-saves-with-the-project) · [Modes](#modes) · [Quality](#quality) · [Outputs](#outputs) · [Additions to Clowns FX](#additions-to-clowns-fx) · [Drones](#drones) · [Differences from the module](#differences-from-the-module) · [Open choices](#open-choices) · [Details for whoever changes the code](#details-for-whoever-changes-the-code)

## Warnings

- **Drones are loud. Turn the Sound down first.** Clowns FX with Feedback near 100% starts playing by itself after 5 to 20 quiet seconds, much louder than what goes in. It can clip: one Granular drone peaked 5 dB over full scale. The plug-ins leave the level as the module has it. Only the web page turns it down.
- **Clowns with Density from about 86% up never stops.** Several notes build up.
- **On Clowns FX, changing Quality wipes the recording and lets go of Freeze,** and so does moving into or out of Spectral, Oliverb or Resonestor. The Freeze knob still says On. Turn it Off and On to hold again. Clowns has no recording to lose, so there Freeze stays as the knob says.

## Knob pages

Clowns has 52 knobs and Clowns FX has 56, on 7 pages each.

**Clowns**
1. Feedback · Position · Size · Pitch · Density · Texture · Freeze · Dry/Wet
2. Spread · Reverb · Blend To · Quality · V/Oct · Note Base · Bend · LFO Phase
3. Env Attack · Env Decay · Env Sus · Env Rel · Blend Src · Blend Amt · Blend Shp · Blend Rate
4. Pos Src · Pos Amt · Pos Shape · Pos Rate · Size Src · Size Amt · Size Shape · Size Rate
5. Dens Src · Dens Amt · Dens Shape · Dens Rate · Text Src · Text Amt · Text Shape · Text Rate
6. V/Oct Src · V/Oct Amt · V/Oct Shp · V/Oct Rate · Frz Src · Frz Amt · Frz Shape · Frz Rate
7. Trig Src · Trig Amt · Trig Shape · Trig Rate

**Clowns FX**
1. **Mode** · Position · Size · Pitch · Density · Texture · Freeze · Dry/Wet
2. Spread · Feedback · Reverb · Blend To · **In Gain** · Quality · V/Oct · Note Base
3. to 6. The same as Clowns
7. Trig Src · Trig Amt · Trig Shape · Trig Rate · LFO Phase · Bend · **AutoFreeze** · **Strip Frz**

## What each knob does

Most knobs change meaning with the mode, so [Modes](#modes) says what they do. Here are the ranges and defaults.

| Knob | Range | Default |
|---|---|---|
| Mode (FX) | Granular, Stretch, Loop, Spectral, Oliverb, Resonestor | Granular |
| Position, Size, Texture | 0–100% | 50% |
| Pitch | −24 to +24 st | 0 st |
| Density | 0–100% | 70% |
| Freeze | Off / On | Off |
| Dry/Wet | 0–100% | 100% |
| Spread | 0–100% | 50% |
| Feedback, Reverb | 0–100% | 0% |
| Blend To | Dry/Wet, Spread, Feedback, Reverb | Clowns: Feedback. FX: Dry/Wet |
| In Gain (FX) | −18 to +6 dB | 0 dB |
| Quality | Clowns: 4 choices. FX: 7. See [Quality](#quality) | Stereo / 1s Stereo |
| V/Oct | Key, or a fixed C0–C6 | Key |
| Note Base | C-1–G9 | C3 |
| Bend | 0–24 st | 2 st |
| LFO Phase | Free, Note | Free |
| Env Attack | 0.5 ms–10 s | 2 ms |
| Env Decay | 5 ms–10 s | 200 ms |
| Env Sus | 0–100% | 70% |
| Env Rel | 5 ms–10 s | 300 ms |
| every Src | Off, then the source list | Off |
| every Amt | ±100% | 0% |
| every Shape or Shp | Sine, Triangle, Saw Up, Saw Down, Square, Random, S&H | Sine |
| every Rate | 8 bars to 1/32 on the left half, 0.02–20 Hz on the right | 1 bar |
| AutoFreeze (FX) | Off, 4 bars, 2 bars, 1 bar, 1/2, Gaps | Off |
| Strip Frz (FX) | Off / On | Off |

- **Pitch** lingers near common intervals (0, 1, 3, 4, 7, 12, 24), as the module's knob does. The middle, from 46.6 to 53.3%, is exactly 0.
- **Position in Clowns** stops at 13 and 97%, knob and jack together, because Resonestor is silent at the ends with nothing coming in. In Clowns FX it reaches both ends.
- **Density and Texture move slowly,** so a fast LFO barely shows. That's the module.

Some knobs add a word to say what they do in this mode:

| Knob | Mode | Reads |
|---|---|---|
| Density | Granular | `30% even`, `Trig only` around the middle, `70% random` |
| Size | Resonestor | The chord's name |
| Dry/Wet | Resonestor | `40% dist`, or `100% clean` at both ends |
| Spread | Oliverb | `40% diff` |
| Feedback | Oliverb, Resonestor | `40% rate`, `40% harm` |
| Reverb | Oliverb, Resonestor | `40% depth`, `40% scat` |

## Pads, velocity, pressure, bend and strip

**A pad is a trigger plus a pitch,** as if a sequencer were patched into the module. Both plug-ins work the same way, if notes reach the effect.

- **C4 is the module's own pitch.** At C4 a recording plays at its original pitch. Resonestor plays the key you press. Pitch and bend add to it. In the FX, nothing shifts until the first note.
- **One pitch at a time, the newest.** Letting go returns to a pad still held, with no new hit. After the last pad, the pitch stays.
- **Every pad is a new hit,** even while others are held.
- **Pads hit together go out 2 ms apart,** the least the firmware can tell apart. In Resonestor, a two-note chord then rings on both voices.
- **Sound starts 5 ms after the pad,** as the firmware waits for the pitch to arrive with the trigger.
- **Letting go doesn't stop the sound.** The module has no volume envelope. In Clowns, Density sets how long it rings. In Clowns FX, to make the sound follow the pads: Dry/Wet 0%, Blend To on Dry/Wet, Blend Src on ADSR, Blend Amt 100%.
- **V/Oct on a fixed note:** every pad plays that note. Pads still trigger and still feed the Note source.
- **Velocity and pressure** do nothing until you pick them as a source, because the module has no such inputs.
- **Bend** moves the pitch by the Bend knob, until a jack uses Bend.
- **The touch strip** does nothing until you pick it as a source, or turn on [Strip Frz](#strip-frz) in Clowns FX.

## Patching

Each of the module's eight inputs is a jack with a source (Src), an amount (Amt), an LFO shape and a rate. The shape and rate matter only when Src is LFO.

**Sources:** ADSR, LFO, Note, Strip, Bend, Velocity, Pressure. Clowns FX adds Follower, the level of the incoming sound before In Gain.

| Jack | Amt 100% reaches | With Note as the source |
|---|---|---|
| Blend | The full range | Pads 1–16 from Note Base, 0 to full |
| Position, Density, Texture | The full range | The same |
| Size | The full range | The same. In Resonestor, 1 chord per note |
| V/Oct | ±24 semitones, added to the played note | 1 semitone per note |
| Freeze | A switch: going high turns Freeze on, going low turns it off | |
| Trig | A switch: going high is a hit | |

- **Blend is one jack for four knobs,** as on the module. Blend To picks which: Dry/Wet, Spread, Feedback or Reverb. When you change it, the old one fades out over about half a second.
- **To trigger from the clock,** set Trig Src to LFO, Trig Shape to Square, a synced Trig Rate, and turn Trig Amt up. There's no separate clock knob.
- **LFO Phase** on Note restarts the LFOs at each pad, not at a hit from the Trig jack.
- Synced rates follow the song position. They keep running at the tempo when the song stops, and use 120 BPM if no tempo arrives.
- V/Oct Amt is gentle near the middle for fine control. A small turn does very little.

## Envelope

The envelope is only a source. Pads open and close it. With no pad down, a hit from the Trig jack runs Attack, Decay and Release once, skipping Sustain. It starts from wherever it is.

## Freeze

The knob and the Freeze jack share one switch, and the last move wins.

- **Granular, Stretch, Loop, Spectral:** recording stops and the held sound keeps playing.
- **Oliverb:** the input is muted and the tail holds.
- **Resonestor, so all of Clowns:** the strings swap voice once. After that, new notes keep restriking that one voice while the other rings on.

In Clowns FX, a held recording survives stopping and starting the song.

## What saves with the project

| | Saved | Not saved |
|---|---|---|
| Clowns | Every knob | Ringing strings, the last pitch |
| Clowns FX | Every knob, and a recording held by the Freeze knob or jack in Granular, Stretch, Loop or Spectral | A held Oliverb or Resonestor sound, a sound held by AutoFreeze or the strip, an unfrozen recording |

- A held recording adds 119 to 131 KB in the module's qualities, and about 0.5 MB in 4s Stereo, and about 0.26 MB in 4s Mono and 8s Lofi St.
- If the recording is missing or damaged, the knobs still load and the sound opens unfrozen. The Freeze knob can still say On.

## Modes

One mode runs at a time. Changing mode or Quality fades out over 5 ms and back in over 5 ms. After a wipe, the sound can take up to 1.6 seconds to return.

Moving among Granular, Stretch and Loop keeps the recording and Freeze.

### Granular, Stretch, Loop and Spectral (Mutable's four)

| | Granular | Stretch | Loop | Spectral |
|---|---|---|---|---|
| What it is | A cloud of grains | Slows or holds time without changing pitch | A delay that becomes a loop | Freezes and bends the sound's spectrum |
| Position | How far back grains start | How far back it plays | Delay time. Frozen: loop start | Which of up to 6 stored spectra it writes and plays |
| Size | Grain length, 32–512 ms, double in lo-fi | Window length | Pitch shifter's window. Frozen: loop length | Bends the spectrum. 50% is straight |
| Pitch | Grain pitch | Pitch, same speed | Pitch. Frozen: speed and pitch | Shifts the spectrum |
| Density | Left even, right random, none in the middle | Smearing | Smearing | How fast spectra refresh. More random toward both ends |
| Texture | Grain shape. Above 75%, smearing too | Left cuts highs, right cuts lows | As Stretch | Left: coarser. Right: weakens the strong partials |
| Spread | Random panning per grain | Nothing | Nothing | Nothing |
| A hit | One grain now | Jumps to the oldest sound, then travels to Position in the time between the last two hits | Sets the delay to the time between hits. Frozen: restarts the loop | A glitch while held |

- **Dry/Wet** mixes your sound with the mode's, **Feedback** sends the output back in, and **Reverb** is the module's own.
- While frozen, Feedback stops feeding back and adds reverb instead.
- Loop forgets its clock when no hit comes within the length of the recording.
- Spectral arrives 160 ms late, or 320 ms in lo-fi. That's how it works.

### Oliverb (Parasites): a reverb

| Knob | Does |
|---|---|
| Position | Gap before the reverb, up to a quarter of the recording length. With a clock at Trig: 16 steps from 1/16 to 12 times the clock |
| Size | Room size |
| Pitch | Shifts the tail on every pass. Off near 0, fully on past ±0.7 st |
| Density | Tail length. Above about 77% it feeds itself |
| Texture | Left cuts highs, right cuts lows |
| Dry/Wet | Dry to wet |
| Spread | Diffusion |
| Feedback | Speed of the movement |
| Reverb | Depth of the movement |

### Resonestor (Parasites): two voices of four tuned strings

This is all of Clowns. In Clowns FX, incoming sound also excites the strings.

| Knob | Does |
|---|---|
| Position | The pluck. Left is longer and darker, right is shorter and brighter |
| Size | The chord, below |
| Pitch | The root. At 0 with C4 it is 261.6 Hz |
| Density | Ring time. From about 86% the strings never die away |
| Texture | Left cuts highs, 50% is open, right is a narrowing band |
| Dry/Wet | Distortion: the strings' length wobbles at random. Clean at 0 and 100%. **It isn't a mix** |
| Spread | 50% is centre. Up spreads each voice's strings left and right. Down puts one voice left and the other right |
| Feedback | Harmonics |
| Reverb | Scatter: a random delay before three of the four strings, new at each hit |

Each hit swaps to the other voice and fires a burst of noise into it. The old voice rings on.

**Size picks one of 17 chords.** The first half of each step glides and the second half holds.

| # | Name | Semitones | # | Name | Semitones |
|---|---|---|---|---|---|
| 0 | Unison | 0 | 9 | Minor 7 | 0 3 7 10 |
| 1 | Fat | detuned | 10 | Minor | 0 3 7 12 |
| 2 | Superfat | detuned more | 11 | Sus2 | 0 2 7 12 |
| 3 | Fat Power | 0 0 7 7 | 12 | Major | 0 4 7 12 |
| 4 | Fat Oct | 0 0 12 12 | 13 | Minor 9 | 0 3 7 14 |
| 5 | Octaves | 0 12 24 36 | 14 | Major 9 | 0 4 7 14 |
| 6 | Power | 0 7 12 19 | 15 | Min + 10 | 0 3 7 16 |
| 7 | Major | 0 4 7 12 | 16 | Maj + 10 | 0 4 7 16 |
| 8 | Major 7 | 0 4 7 11 | | | |

Chords 12, 15 and 16 are named for their notes. The Parasites manual calls them Sus4, Minor 11 and Major 11, which don't match the code.

## Quality

| Clowns | Clowns FX | Memory | Sound |
|---|---|---|---|
| Stereo | 1s Stereo | 1.0 s | Best |
| Mono | 2s Mono | 1.9 s | Best, one channel |
| Lofi St | 4s Lofi St | 4.1 s | Half rate, 8-bit |
| Lofi Mo | 8s Lofi Mo | 7.4 s | Half rate, 8-bit, one channel |
| | 4s Stereo | 4.1 s | As 1s Stereo. Ours, not the module's |
| | 4s Mono | 4.1 s | As 2s Mono. Ours |
| | 8s Lofi St | 8.2 s | As 4s Lofi St. Ours |

Clowns records nothing, so its names have no seconds. **In both lo-fi qualities, Resonestor plays an octave low** and Oliverb's times double, as on the module.

## Outputs

One stereo pair. Left and right are one sound in stereo, so there's no A > B knob. Spread here is the module's own knob, not the one on Plates and Frings.

At Dry/Wet 0%, Clowns FX passes your sound 9 dB quieter and without anything above about 14 kHz, because it goes through the module's mixer at 32 kHz. It also comes out about 3.8 ms late, which the plug-in reports to Maschine.

## Additions to Clowns FX

These aren't on the module. All are off by default, so an untouched Clowns FX is the module. Adam: "I actually like those additions — we just need to figure out how to make them work well".

What makes them work: when AutoFreeze or the strip holds, they pick a spot only among the loud parts, those within 9 dB of the loudest. On a drum loop, the module's Position lands in silence about half the time.

### AutoFreeze

- **4 bars, 2 bars, 1 bar, 1/2:** plays the newest sound for one beat, then holds that beat until the time is up. At 1/2 it listens for half a beat. It never listens for less than 0.25 s or more than the memory holds. It follows the song's bar lines, and runs on at the tempo when the song stops.
- **Gaps:** what comes in goes straight out, though it loses the very top, because it passes through the plug-in's 32 kHz. When it has been quiet for a beat, the last beat is held until sound returns. Quiet means 30 dB under the recent peak, or under −60 dBFS. Silence is never recorded.
- While it holds, Position picks the spot within the caught beat in Granular, Stretch and Loop. In Spectral and Oliverb, Position does its usual job.

### Strip Frz

Turns the touch strip into a Freeze control.

- The first fifth of the strip is live. Past it the sound holds. In Granular, Stretch and Loop, the rest of the strip picks the spot, newest to oldest.
- It stays where your finger left it.
- It needs 0.25 s of recorded sound and a fresh touch. If the recording is wiped, it lets go until you touch it again.
- Picking Strip as any jack's source turns this off.

### Longer memories

The last three qualities, 4s Stereo, 4s Mono and 8s Lofi St. Position reaches over all of it. This is the most Granular can address.

### How they get along

- The strip wins over the Freeze knob and jack, which win over AutoFreeze. AutoFreeze waits, then starts again at its next beat.
- In Resonestor, AutoFreeze and Strip Frz do nothing, because there's nothing to hold.
- What they hold isn't saved with the project.
- Loop can click each time they catch, less than the module's own Freeze does there.
- After a time signature change in mid-song, AutoFreeze's bars may start in the wrong place.
- On a saved 4-second sound, the very end of the strip can be almost silent.

## Drones

**Clowns:** turn Density to about 86% or more and play a pad. The strings never stop, in tune with the pad.

**Clowns FX, with nothing coming in:** turn Feedback up. A faint built-in hiss at −84 dBFS starts it, because the module never starts from perfect silence. These figures were measured on our build machine, not on a Maschine+.

| Feedback 100%, Density 20% | Seconds to build | Level |
|---|---|---|
| Granular | 6 | −3 dBFS |
| Spectral | 6 | −4 dBFS |
| Stretch | 16 | −12 dBFS |
| Loop | 18 | −10 dBFS |

- Granular needs Density around 20%. At the default 70% it doesn't drone.
- Granular also starts at Feedback 70% and Spectral at 85%. Stretch and Loop don't start at 85%.
- **Granular, Stretch and Loop only drone near C4.** Any other pitch shifts the feedback again on every pass, so it dies out. Spectral drones at every pitch tried, C3 to G4.
- Oliverb never starts from the hiss. Its Feedback is the speed of the movement.

## Differences from the module

| What | Why |
|---|---|
| Clowns is only Resonestor | Adam's call: a mode that only processes sound "shouldn’t be there at all" in an instrument |
| Clowns' Position stops at 13 and 97% | The ends are silent, and an instrument's knob shouldn't switch it off |
| Blend is four knobs | The module's one knob needs a button and lights. The cable is still shared |
| Freeze is a knob | A plug-in has only knobs here. It can't turn itself back to Off after a wipe |
| V/Oct and Trig jacks add to the pads | The module takes one cable each |
| An LFO and source on every jack, an envelope, Note as a source | The rule for all the plug-ins |
| The Size jack reaches the full range | The firmware counts it at half the strength of the Texture jack. The circuit wasn't checked |
| Mode and quality changes fade | The module clicks |
| Oliverb and Resonestor use Mutable's Pitch curve | One knob can't change its curve with the mode |
| No Random Mod | Grains are already random, and every LFO has Random and S&H |
| No save slots, calibration, bypass or meters | The project saves. The rest is module upkeep |
| Parasites' changes to Mutable's four modes are left out | Those four behave as Mutable's firmware does |

## Open choices

Adam hasn't confirmed or decided these.

1. **Drone level:** leave it as loud as the module, or turn it down in the plug-ins as the web page does?
2. **The octave drop in lo-fi:** keep it in Clowns? A pad that plays the wrong octave is odd in an instrument.
3. **Freeze still says On after a wipe.** Beans turns its knob Off when a project opens with nothing held. Clowns FX leaves it On.
4. **Names:** V/Oct is Key/Fixed on the other plug-ins, and In Gain is Input Gain. Spread and Position mean something else on Frings. Patching also starts on page 3 here, not page 4.
5. **Our own numbers, set by measuring and not by ear:** the hiss at −84 dBFS, the switch threshold on the Freeze and Trig jacks, Clowns' defaults, and all the AutoFreeze and strip numbers.

**Not checked on the Maschine+:** whether pads and the strip reach an effect, whether a frozen sound survives save, close and reopen, whether knob texts update when Mode changes, whether longer texts such as "70% random" fit the screen, and whether several copies in Spectral crackle. Adam reports that both plug-ins work on it.

## Details for whoever changes the code

The code is in `plugins/plugins/clowns/`: numbers in `ClownsConfig.h`, knobs in `ClownsParams.h`, the additions in `ClownsHolds.h`, the saved recording in `ClownsRecording.h`. The module's code is in `plugins/third_party/eurorack/clouds/` and `plugins/third_party/parasites/`, and is never edited. The exported knob tables are `plugins/tests/param_tables/clowns.json` and `clowns-fx.json`.

**Knob IDs** follow page order, 0–51 in Clowns and 0–55 in Clowns FX. Saved projects refer to them, so never reorder rows. Add at the end, off by default. Modes save as 0–5 and qualities as 0–6, in list order.

**Timing.** The engine runs at 32 kHz in blocks of 32 samples, 1 ms, and reads its controls once per block.
- The trigger, the gate and the note's pitch all wait 5 blocks (`kTrigDelayBlocks`), so they land together. If pitch led, the ringing voice would jump to the new note. The Freeze jack isn't delayed.
- Notes that arrive together are 2 blocks apart (`kTrigSpacingBlocks`).
- The gate stays high until the last pad is up.

**Curves.**
- Pitch stores knob travel from 0 to 1, not semitones, and goes through the firmware's `lut_quantized_pitch`.
- Dry/Wet is x × 1.05 − 0.025, kept between 0 and 1, so both ends are really reached.
- V/Oct Amt is raised to the fourth power, keeping its sign.
- Knob, note, bend and jack together stay within ±48 semitones.
- Every 0–1 value reaches the module at 0.9999 at most. At exactly 1, some of its tables are read one past the end.
- The Note source is 0 before the first note.
- The Freeze and Trig jacks go high above 0.1 and low again below 0.05.

**Smoothing,** per block. Each value moves this share of the way to its target:

| Input | Share |
|---|---|
| Position, knob and jack added first | 0.05 |
| Density, knob and jack added first | 0.01 |
| Size knob / jack | 0.01 / 0.1 |
| Texture knob / jack | 0.01 / 0.01 |
| Pitch knob, before its curve; In Gain | 0.01 |
| Dry/Wet, Spread, Feedback, Reverb | 0.05 |
| Blend jack | 0.2, then 0.1 on the chosen knob. One you leave fades at 0.002 |
| Pitch from notes, bend and the V/Oct jack | Jumps past 0.5 st, else 0.2 |
| Jack amounts (ours) | 0.005 |
| Strip, pressure (ours) | 0.01 |

**The hiss** is white noise, separate left and right, always on in both plug-ins. It is added after In Gain and before the 16-bit conversion.

**Resonestor** skips the dry/wet mix and the module's reverb but keeps the final soft clip.

**Random numbers.** The module's dice start from the same seed on every load. The hiss and the LFOs' random shapes don't. Each copy keeps its own, because the module's code shares one set.

**Faults in the module's code that we work around.**
- *Stretch is silent* in the published copy we use, because a merge lost one line. A wrapper header in `plugins/upstream/shim/` puts it back. Keep the test that Stretch makes sound: if the original file moves, the wrapper is skipped without an error.
- *Granular crashes* above 131,071 samples per channel, so the long memories hold 131,064.
- The engine must start from zeroed memory.
- *Spectral does a big calculation all at once.* We spread it over the following blocks, with identical output.
- Mutable's and Parasites' code use the same internal names, so `ClownsFirmware.cpp` is compiled once for each.

**Changes.** If Mode or Quality moves together with Freeze, the mode and quality go first. `kChangeFadeBlocks = 0` gives the module's click.

**The saved recording** is a section after the knobs, tag `REC1`, version 1. Its format is permanent.
- It holds the mode, the quality, that quality's two buffer sizes, then what the module's own save button writes.
- It exists only when the sound is frozen, so finding one means "open frozen". Other buffer sizes are refused.
- The module's save only knows "Spectral or not", so the Mode knob decides among the other three.
- Load order: mode and quality, then the recording, then Freeze. Loading isn't a turn of the Freeze knob.
- Clowns' state tag is `CLNS`. The first Clowns had a Mode knob and the tag `CLWN`. Its saves are refused.
