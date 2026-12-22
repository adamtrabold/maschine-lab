# Clowns and Clowns FX: port spec (v1, 2026-12-21)

The Mutable Instruments Clouds module rebuilt as a plug-in: **Clowns** (instrument) and **Clowns
FX** (effect), one source built twice, like Frings and Frings FX. Direction: `design/clouds/DIRECTION.md`.
Anything not said here works as in `design/params-spec.md` v1.7.

**Paths.** `cv_scaler`, `ui`, `settings` and `gp` (= `dsp/granular_processor.cc`) are in
`plugins/third_party/eurorack/clouds/`. **P:** = the same folder in Parasites
(github.com/mqtthiqs/parasites at `32fa66f`). A **block** is 32 frames at 32 kHz = 1 ms, the rate at
which the firmware reads its controls (`clouds.cc:118`).

**Evidence.** *Read* = in the code. *Measured* = run on our build machine. Nothing here has been
heard, or run on a Maschine+. Unmarked statements are read.

## Owner's answers

- 2026-12-21: Clowns opens in Resonestor, so the pads play straight away ("Resonestor (Recommended)").
- **2026-12-22: Clowns is only Resonestor.** Told that pads made sound in one mode of six: "Any mode should not give me settings
  that don’t do anything. … cases like this where it doesn’t work in a way core to the way it’s used (eg this is an instrument
  and the mode is for sound processing not playing) it shouldn’t be there at all". So the instrument has no Mode knob, and the modes that
  need a sound coming in are in **Clowns FX**, which has all six and opens in Granular (`settings.cc:49`).

---

## 1. Knobs

### Clowns (instrument): 52 knobs, ids 0-51

Id order = page order, 8 per page. Pots have no factory setting, so their defaults are ours
(marked *ours*); the rest come from `settings.cc:47-53`. What each knob does: section 2, Resonestor. Page 1 is Clowns FX's knob for knob, with
Feedback in Mode's place, as the owner chose for Beans FX (`docs/STANDARDS.md`, "Knob order"). The ids changed on 2026-12-22, when Mode went, and with them the class ID.

**Page 1: the panel**

| id | Name | Range | Default | Reads as | Feeds |
|---|---|---|---|---|---|
| 0 | Feedback | 0-100 % | 0 % | "40% harm" | `feedback`, `cv_scaler.cc:170-173` |
| 1 | Position | 0-100 % | 50 % *ours* | % | `position`, `cv_scaler.cc:140`. **In Clowns, kept within 13-97 %** (knob and jack together): the ends are silent on the module (section 2) |
| 2 | Size | 0-100 % | 50 % *ours* | chord name | `size`, `cv_scaler.cc:151-153` |
| 3 | Pitch | knob travel 0-1 | 0.5 = 0 st (pot at noon) | semitones, from the curve: "+7.0 st" | `pitch` through `lut_quantized_pitch`, `cv_scaler.cc:180-183` |
| 4 | Density | 0-100 % | 70 % *ours* | % | `density`, `cv_scaler.cc:147-149` |
| 5 | Texture | 0-100 % | 50 % *ours* | % | `texture`, `cv_scaler.cc:142-145` |
| 6 | Freeze | Off / On | Off | Off / On | `freeze`, `ui.cc:216-220` |
| 7 | Dry/Wet | 0-100 % | 100 % | "40% dist", "100% clean" | `dry_wet`, `cv_scaler.cc:159-163` |

**Page 2: the rest of the panel | keys**

| id | Name | Range | Default | Reads as | Feeds |
|---|---|---|---|---|---|
| 8 | Spread | 0-100 % | 50 % | % | `stereo_spread`, `cv_scaler.cc:175-178` |
| 9 | Reverb | 0-100 % | 0 % | "40% scat" | `reverb`, `cv_scaler.cc:165-168` |
| 10 | Blend To | Dry/Wet, Spread, Feedback, Reverb | Feedback in Clowns (*ours*: Dry/Wet starts full, so a cable could only turn it down), Dry/Wet in Clowns FX | name | which setting the Blend jack moves: `blend_parameter_`, `cv_scaler.cc:87-91` |
| 11 | Quality | Stereo, Mono, Lofi St, Lofi Mo | Stereo | name | `set_quality(0..3)`, `dsp/granular_processor.h:125-128`. No seconds in the names: Clowns records nothing |
| 12 | V/Oct | Key, or a fixed C0-C6 | Key | "Key" or "G1" | the note in the V/OCT jack (section 3) |
| 13 | Note Base | MIDI 0-127 | C3 (48) | note name | family row |
| 14 | Bend | 0-24 st | 2 | st | family row; added to V/Oct |
| 15 | LFO Phase | Free, Note | Free | name | family row |

**Pages 3 to 7:** ADSR and the jacks, same ids and rows in both plug-ins.

| Page | ids | Knobs in order |
|---|---|---|
| 3 | 16-23 | Env Attack, Env Decay, Env Sus, Env Rel; Blend Src, Amt, Shp, Rate |
| 4 | 24-31 | Pos Src, Amt, Shape, Rate; Size Src, Amt, Shape, Rate |
| 5 | 32-39 | Dens Src, Amt, Shape, Rate; Text Src, Amt, Shape, Rate |
| 6 | 40-47 | V/Oct Src, Amt, Shp, Rate; Frz Src, Amt, Shape, Rate |
| 7 | 48-51 | Trig Src, Amt, Shape, Rate |

ADSR, jack and LFO Phase rows have the family's ranges and defaults (`SharedRows.h`: `envelope`,
`jack`, `lfoPhase`).

### Clowns FX: 56 knobs, ids 0-55

All six modes. Same rows, plus **Mode** (0; names in section 2; default Granular) and **In Gain**; Quality reads "1s Stereo, 2s Mono, 4s Lofi St, 8s Lofi Mo" (the module's), then "4s Stereo, 4s Mono, 8s Lofi St" (ours, section 9), Position reaches both ends, and Size and the
four Blend settings read as in "Texts". Feedback is on page 2.

| Page | ids | Knobs in order |
|---|---|---|
| 1 | 0-7 | Mode, Position, Size, Pitch, Density, Texture, Freeze, Dry/Wet |
| 2 | 8-15 | Spread, Feedback, Reverb, Blend To, In Gain, Quality, V/Oct, Note Base |
| 3 | 16-23 | as Clowns: ADSR, Blend jack |
| 4 | 24-31 | as Clowns: Position jack, Size jack |
| 5 | 32-39 | as Clowns: Density jack, Texture jack |
| 6 | 40-47 | as Clowns: V/Oct jack, Freeze jack |
| 7 | 48-55 | Trig jack (48-51), LFO Phase (52), Bend (53), AutoFreeze (54), Strip Frz (55) |

| id | Name | Range | Default | Reads as | Feeds |
|---|---|---|---|---|---|
| 12 | In Gain | -18 to +6 dB | 0 dB *ours* | dB | the panel's INPUT GAIN pot; analog, so not in the firmware. The range is the manual's. The result is kept within the 16-bit range, as the converter does. |

The FX's jacks add **Follower** to Src. Clowns has no In Gain because nothing comes in.

### Curves the engine must use

| Control | Curve |
|---|---|
| Pitch | `lut_quantized_pitch`, read at knob x 1024. The curve lingers near -24, -12, -7, -4, -3, -1, -0.1, 0, 0, +0.1, +1, +3, +4, +7, +12, +24 (`resources/lookup_tables.py:143-156`). It is exactly 0 from 46.6 % to 53.3 % of the travel. Save the knob's travel, not semitones. |
| Dry/Wet | x 1.05 - 0.025, then kept in 0-1 (`cv_scaler.cc:161-162`), so both ends are really reached |
| Spread, Feedback, Reverb | straight, 0-1 |
| Pitch total | knob + V/Oct, kept in -48 to +48 st (`cv_scaler.cc:193-194`) |
| Every 0-1 value | hand the DSP at most 0.9999: at exactly 1 some tables are read one past the end (`feasibility.md`, "Stability") |

**Smoothing** (one-pole, per 1 ms block, `cv_scaler.cc:43-64`):

| Input | Coefficient | About |
|---|---|---|
| Position, knob + jack together | 0.05 | 8 Hz |
| Density, knob + jack together | 0.01 | 1.6 Hz |
| Size knob / Size jack | 0.01 / 0.1 | 1.6 / 17 Hz |
| Texture knob / Texture jack | 0.01 / 0.01 | 1.6 Hz |
| Pitch knob | 0.01, before the curve | 1.6 Hz |
| The four Blend knobs | 0.05 each | 8 Hz |
| Blend jack | 0.2, then 0.1 on the chosen setting; a setting you leave fades out at 0.002 (`cv_scaler.cc:87-91`) | about 0.5 s to fade |
| V/Oct | jumps if it moves more than 0.5 st, else 0.2 (`cv_scaler.cc:185-191`) | |

So **fast LFOs barely move Density and Texture**. That's the module.

Position and Density have one converter channel for pot and CV together: add, keep in 0-1, then
smooth. On Size and Texture, smooth each, add, then keep in 0-1.

### Texts that follow the mode

Through `formatDynamic`, from knob values only, as Plates does for chord names. The title never changes.
If the display doesn't redraw when Mode moves (device test 4), the text catches up when that knob moves.

| Knob | Mode | Text |
|---|---|---|
| Density | Granular | below 47 % "30% even"; 47-53 % "Trig only"; above "70% random" (`gp:97-104`) |
| Size | Resonestor | chord name (section 2) |
| Dry/Wet | Resonestor | "40% dist"; "100% clean" at both ends, where there is none |
| Spread | Oliverb | "40% diff" |
| Feedback | Oliverb / Resonestor | "40% rate" / "40% harm" |
| Reverb | Oliverb / Resonestor | "40% depth" / "40% scat" |

Everything else is a plain %. Seconds and milliseconds aren't shown: they depend on Quality and on
whether a clock is arriving at Trig, which the text can't know.

---

## 2. Modes

All six are in Clowns FX. **Clowns is always Resonestor** (owner, 2026-12-22).

List order and saved ids: 0 Granular, 1 Stretch, 2 Loop, 3 Spectral (`dsp/granular_processor.h:51-57`),
4 Oliverb, 5 Resonestor (P:`dsp/granular_processor.h`). Modes 0-3 run Mutable's code; 4 and 5 must match
Parasites' `GranularProcessor` in those modes. One mode runs at a time, as on the module.

### Mutable's four

| | Granular | Stretch | Loop | Spectral |
|---|---|---|---|---|
| **Position** | how far back grains start | how far back it plays | delay time; frozen: loop start | which of up to 6 stored spectra it writes and plays |
| **Size** | grain length, 32-512 ms (double in lo-fi) | window length | pitch-shifter window; frozen: loop length | bends the spectrum; 50 % = straight |
| **Pitch** | grain pitch | pitch, same speed | pitch shifter; frozen: speed and pitch | shifts the spectrum |
| **Density** | even left, random right, none at noon | smearing (diffuser) | smearing (diffuser) | how fast spectra refresh; phases randomize toward both ends |
| **Texture** | grain shape; above 75 % adds smearing | low-pass left, high-pass right | as Stretch | left: coarser levels; right: weakens strong partials |
| **Spread** | random panning of each grain | nothing | nothing | nothing |
| **Trig** | one grain now | jumps to the oldest sound, then travels to Position in the time between the last two Trigs | sets the delay to the time between Trigs; frozen: restarts the loop | nothing on the edge; **while held**, a glitch |
| **Freeze** | recording stops | recording stops | the delay becomes a loop | stored spectra stop changing |

Code: `gp:94-157, 214-257`; `granular_sample_player.h:90-117, 185-224`;
`looping_sample_player.h:82-126`; `wsola_sample_player.h:89-104, 239-258`;
`pvoc/frame_transformation.cc:76-105, 209-229, 303-310`.

- **Loop's clock** is forgotten when no Trig comes within the recording length (`looping_sample_player.h:75-81`).
- **Feedback**, all four: output back to input through a high-pass and a soft limiter. It fades out
  under Freeze, and the reverb rises by feedback x (2 - feedback) (`gp:190-203, 263-264`).
- **Stretch is silent in the pinned upstream copy.** Use the wrapper header from the spike
  (`feasibility.md`, "Fixing Stretch"), and test that Stretch makes sound.

### Oliverb (Parasites): a reverb

P:`dsp/granular_processor.cc:162-229`, P:`dsp/fx/oliverb.h`.

| Knob | Does |
|---|---|
| Position | pre-delay, up to a quarter of the recording length. With a clock at Trig: 16 steps from 1/16 to 12 times the clock (P:`wsola_sample_player.h:275-284`) |
| Size | room size |
| Pitch | shifts the tail on every pass; off near 0 st, fully on past +/-0.7 st |
| Density | tail length: decay = 1.3 x Density, plus a little for Pitch. Above about 77 % it feeds itself |
| Texture | low-pass left, high-pass right |
| Dry/Wet | dry/wet |
| Spread | diffusion |
| Feedback | speed of the movement |
| Reverb | depth of the movement |
| Freeze | mutes the input and holds the tail |
| Trig | the clock for Position |

### Resonestor (Parasites): two voices of four tuned strings

P:`dsp/granular_processor.cc:231-272`, P:`dsp/resonestor.h`. It skips the dry/wet mix and the module's
reverb (P:`gp:407, 421`), but **keeps the final soft clip** (P:`gp:434-437`): build that stage too.

| Knob | Does |
|---|---|
| Position | the burst: longer and darker left, shorter and brighter right. **Silent at 0 and 100 %** without input (measured) |
| Size | chord, below |
| Pitch, V/Oct | root. 0 st = 261.6 Hz, C4 (measured) |
| Density | ring time. From about 86 % the strings never die away: 58 s after a note, -35 to -44 dBFS at 86 %, -24 to -27 at 88 %, but below -74 at 85 % (measured, notes C3, C4, C5) |
| Texture | low-pass left; 50 % = open; band-pass, narrowing, right |
| Dry/Wet | distortion: random wobble of the string length. None at 0 or 100 %, so the default is clean |
| Spread | 50 % = centre. Up: spreads each voice's strings left and right. Down: one voice left, the other right |
| Feedback | harmonics: a second tap from the full string length to half of it |
| Reverb | scatter: random delay before three of the four strings, new at each Trig |
| Freeze | swaps voice once, then Trig stops swapping |
| Trig | swaps to the other voice and fires a noise burst. The old voice rings on |

Incoming sound also excites it, in the FX.

**Size's chords** (P:`dsp/resonestor.h:42-72`): 17 chords, one per 1/16 of the travel. The first half of each
step glides, the second half holds. Show the chord being held, or the nearest while gliding. Names are the
Parasites manual's, except three that don't match the notes in the code:

| # | Text | Notes (st) | # | Text | Notes (st) |
|---|---|---|---|---|---|
| 0 | Unison | 0 | 9 | Minor 7 | 0 3 7 10 |
| 1 | Fat | detuned | 10 | Minor | 0 3 7 12 |
| 2 | Superfat | detuned more | 11 | Sus2 | 0 2 7 12 |
| 3 | Fat Power | 0 0 7 7 | 12 | Major *(manual: Sus4)* | 0 4 7 12 |
| 4 | Fat Oct | 0 0 12 12 | 13 | Minor 9 | 0 3 7 14 |
| 5 | Octaves | 0 12 24 36 | 14 | Major 9 | 0 4 7 14 |
| 6 | Power | 0 7 12 19 | 15 | Min + 10 *(Minor 11)* | 0 3 7 16 |
| 7 | Major | 0 4 7 12 | 16 | Maj + 10 *(Major 11)* | 0 4 7 16 |
| 8 | Major 7 | 0 4 7 11 | | | |

---

## 3. Notes

**A note is Trig plus V/Oct, with the gate high while held**, as if a sequencer were patched in.

- **V/Oct = MIDI note - 60.** C4 plays the recording at its own pitch, and Resonestor plays the key
  you press. The Pitch knob and Bend add to it.
- **V/Oct knob on a fixed note:** every note uses that pitch. Notes still trig and still feed the
  Note source.
- **One V/Oct, newest note wins.** Letting go of it goes back to a note still held, without a new
  Trig (as Plates Mono). After the last key, the pitch stays, as a sequencer's CV does.
- **Every note-on is a Trig,** also while other keys are held. The gate stays high until the last
  key is up.
- **Notes that arrive together** are sent one after another, 2 blocks (2 ms) apart: the least the
  firmware can tell apart as two Trigs. In Resonestor a two-note chord then rings on both voices.
- **Trig, gate and the note's V/Oct arrive 5 blocks (5 ms) after the key.** The firmware delays Trig
  and gate by 5 readings (`kAdcLatency`, `cv_scaler.cc:203-210`, `cv_scaler.h:126`), by its name to
  let the pitch CV arrive first. Delay V/Oct with them, so both land in the same block: if pitch leads, the
  ringing Resonestor voice jumps to the new note. Keep the 5 in one constant. The Freeze gate isn't delayed.
- **Velocity and pressure do nothing by themselves.** The module has no such inputs. Both are
  sources on every jack.
- **Letting go doesn't stop the sound:** the module has no VCA. In Clowns FX, for a drone that follows the keys:
  Dry/Wet 0 %, Blend To Dry/Wet, Blend Src ADSR, Blend Amt 100 %. In Clowns, Density sets how long it rings.

In **Clowns FX**, MIDI notes do the same if they reach the effect. Until one does, V/Oct is 0.

### How Clowns makes sound with nothing plugged in

1. **Each note fires its own burst** (Resonestor). Measured with exact silence in: about -25 dBFS
   RMS, peak 0.49, one group of settings (`design/clouds/mods.md`).
2. **The drone:** Density from about 86 % up. The strings never stop, in tune with the pad: at 92 %, C3 to D#4 still ring at -19 to
   -22 dBFS after 20 s (measured 2026-12-22).

In **Clowns FX**, Feedback turned up also drones with nothing coming in, started by input noise. The rest of this section is about that.

**Input noise:** white noise, **-84 dBFS RMS** per channel (about 2 steps of the 16-bit converter), left and
right independent, always on. It's added after In Gain and before the 16-bit conversion, in both plug-ins.
No knob.

Why -84: from exact silence no mode ever starts. It's the quietest level tested at which all four
modes drone at Feedback 100 %. Measured today on Mutable's code with the Stretch fix, 1s Stereo,
Position, Size and Texture 50 %, Pitch 0, Reverb 0, 60 s runs; seconds until within 6 dB of the final level:

| Feedback 100 %, Density 20 % | -90 dBFS | **-84 dBFS** | -78 dBFS | Final level at -84 |
|---|---|---|---|---|
| Granular | 7 s | **6 s** | 6 s | -3 dBFS |
| Stretch | 19 s | **16 s** | 15 s | -12 dBFS |
| Loop | never | **18 s** | 14 s | -10 dBFS |
| Spectral | 7 s | **6 s** | 5 s | -4 dBFS |

- At -84 and Density 20 %: Feedback 70 % is enough for Granular (14 s), 85 % for Spectral (9 s). Stretch and
  Loop don't start at 85 %.
- **At the default Density, 70 %, Granular doesn't drone** (-73 dBFS after 60 s at Feedback 100 %): too few
  grains. Use about 20 %. An earlier test also got a drone at 85 % (`feasibility.md`).
- With Feedback at 0 the noise comes out at -92 dBFS or lower.
- **Oliverb never starts from this noise:** 20 runs of 40 to 60 s (Density 70 to 100 %, Feedback 100 %, Texture,
  Size, Pitch, Reverb, Position and Dry/Wet varied) all stay below -100 dBFS. Its Feedback is the speed of the
  movement, not a feedback. (review 1, 2026-12-21)
- **Not measured:** a real Clouds' noise. -84 is our choice, not a hardware figure. Resonestor was only measured
  at Density 100 % with notes held (-24 dBFS).
- Playing a drone 7 semitones up stops it in Stretch and Loop and slows it in Granular (measured,
  `feasibility.md`). The module's behaviour; kept.
- **A feedback drone from cold needs the pitch at C4.** A held note's V/Oct stays and shifts the feedback on every pass. Measured 2026-12-22 over 20 s at Feedback 100 %,
  Density 20 %: a pad 2 semitones or more away leaves Granular, Stretch and Loop below -37 dBFS, most below -70; 1 semitone away
  Granular is slower, Stretch is still building and Loop doesn't start. Spectral drones at every pitch tried (C3 to G4).

---

## 4. Jacks and shared rows

### Which jacks exist

Every CV and gate input on the module has one. Default Src Off, Amt 0 %.

| Jack | Amt 100 % | Notes |
|---|---|---|
| Position | +/- the full range | |
| Size | +/- the full range | In Resonestor, Note moves 1 chord per note |
| Density, Texture | +/- the full range | slow, see Smoothing |
| V/Oct | +/-24 st, on the Frings FM jack's quartic curve | adds to the played note. Note: 1 st per note |
| Blend | +/- the full range | **one jack for four settings**, as on the module: Blend To picks which |
| Freeze | gate | going high turns Freeze on, going low turns it off (`cv_scaler.cc:196-201`) |
| Trig | gate | going high is a Trig, high is the gate |

- **Gates:** high when source x Amt goes above 0.1, low again below 0.05. The threshold is ours: the module's
  is in its circuit, not the firmware.
- **Freeze, knob and jack:** one shared state, the last move wins, as with the button and the
  jack on the module.
- **Trig, notes and jack:** either one's rising edge is a Trig, even while the other is high. A clock is
  Trig Src LFO, Square, a synced Rate.
- **Note source:** continuous inputs as in the family, measured from Note Base, in both plug-ins (there's no
  Note knob in the FX to measure from).
- **Nothing has a default job** except keys and Bend. The strip and pressure work through a jack.

### Shared rows

| Row | Here? | Why |
|---|---|---|
| ADSR | yes | a source only, as on Frings. Notes gate it. A Trig from the jack runs it once, skipping Sustain |
| LFO Phase | yes | Note restarts the LFOs at each note-on, not at a Trig from the jack |
| Note Base, Bend | yes | as the family |
| Pitch (Key / fixed) | yes, titled **V/Oct** | "Pitch" is the module's own knob. `rows::pitchAndNoteBase` fixes the title, so the builder adds a title argument |
| Random Mod | **no** | the module has no random source; grains are already random, and every jack's LFO has Random and S&H |
| Velocity, Pressure, Clip | no | not on the module, which has its own soft limiter |
| Pitch Hold | no | made for Frings FX, to choose between the Note knob and the last pad. Here the note adds to Pitch and holds, like a CV |
| A > B and Spread (outputs) | no | left and right are one stereo sound (measured, `feasibility.md`). `OutputPair.h` isn't used. This Spread is the module's own, 0-100 % |

---

## 5. State

- All knobs are parameters, saved in the family's format. New random class IDs and new magics, one per plug-in.
  Mode and Quality are saved by stable id.
- **Clowns saves its knobs only:** it records nothing. Its state tag is `CLNS` (the first Clowns, with a Mode knob, was `CLWN`; its saves are refused).
- **In Clowns FX, a frozen recording is saved with the project** in modes 0-3, as the firmware's own save blocks
  (`gp:289-315`): 119-131 KB, saved and loaded back identically in all 16 mode and quality cases
  (measured, `feasibility.md`). Not frozen: nothing is saved but the knobs.
- **Format** (2026-12-22, permanent once projects exist): the shared section after the knobs
  (`core/vst/StateSection.h`), tag `REC1`, version 1; its content is mode, quality, the module's two buffer sizes,
  then the firmware's own save (`ClownsRecording.h`). Damaged or not for this build: the knobs load, the sound opens unfrozen.
- The firmware's save only knows "Spectral or not" (`gp:295`), so take the mode from the Mode knob.
- **Load order:** Mode and Quality, `Prepare()`, the recording, then the saved Freeze state. Without a
  recording, start unfrozen.
- **Save the real Freeze state** beside the recording: with a jack in use it can differ from the knob.
- **Buffer sizes** are the module's, 118,784 and 65,408 bytes (`clouds.cc:51-52`), in qualities 0-3, and section 9's in 4-6. The two
  sizes are saved with the recording, which is refused if they aren't its quality's.

**What wipes** (`gp:370-451`, P:`gp:523-541`):

| Change | Recording and Freeze |
|---|---|
| Among Granular, Stretch, Loop | kept |
| Into or out of Spectral, Oliverb or Resonestor | wiped, Freeze off |
| Any Quality change | wiped, Freeze off (Clowns has no recording: its Freeze stays as the knob says) |

If Mode or Quality moves in the same block as Freeze, do Mode and Quality first.

---

## 6. Page-1 fallback

As Frings: if only page 1 shows and Macros can't reach the rest, one knob, **Patch**, joins page 1.
- Id 52 on Clowns, 56 on Clowns FX: after everything, so no other id moves.
- It takes slot 8. **Texture** moves to the front of page 2, and the knobs after it move up one. Texture goes
  because Feedback, Dry/Wet and Freeze matter more if page 1 is all there is.
- Each setup fills one jack and leaves the rest alone:

| Patch | Jack | Src | Amt | Shape | Rate |
|---|---|---|---|---|---|
| Unpatched | | | | | |
| LFO>Pos | Position | LFO | 40 % | Sine | 1/4 |
| S&H>Pos | Position | LFO | 40 % | S&H | 1/4 |
| Note>Pos | Position | Note | 100 % | | |
| Note>Size | Size | Note | 100 % | | |
| LFO>Dens | Density | LFO | 40 % | Sine | 1 bar |
| LFO>Text | Texture | LFO | 40 % | Sine | 1 bar |
| ADSR>Blend | Blend | ADSR | 100 % | | |
| Strip>Frz | Freeze | Strip | 100 % | | |
| Clk>Trig | Trig | LFO | 100 % | Square | 1/4 |
| Follow>Trg (FX) | Trig | Follower | 100 % | | |

---

## 7. Known differences

**From the hardware, on purpose**

| What | Why |
|---|---|
| Blend is four knobs | one knob with four jobs needs the module's button and lights. Same values and curves; no "catch-up" behaviour (`cv_scaler.cc:93-122`) |
| Freeze is a knob, not a button | a plug-in has only knobs here |
| Notes 2 ms apart when they arrive together | section 3 |
| The V/Oct and Trig jacks add to the played notes | on the module, one cable each |
| Size jack reaches the full range | the firmware counts Texture and Blend CV double but Size CV once (`cv_scaler.cc:143, 152, 157`). Whether the circuit makes up for it wasn't checked |
| Oliverb and Resonestor use Mutable's Pitch curve | one knob can't change its curve with the mode. Parasites' has no wide zero and two steps at +12 (P:`resources/lookup_tables.py:148`) |
| Clowns' Position stops at 13 and 97 % | the module's ends are silent with nothing coming in, and an instrument's knob shouldn't switch it off (owner, 2026-12-22). Clowns FX reaches both |
| No load/save slots | the project does this |
| Nothing for calibration, bypass or the meter lights | module upkeep |

**The module's own behaviour, kept, that may surprise**

| What | Detail |
|---|---|
| A wipe turns Freeze off while the knob still says On | turn it Off and On again. The module's light goes out; a knob can't move itself |
| A frozen Oliverb or Resonestor sound isn't saved | the firmware saves only the recording, and loads it into Granular or Spectral. The project opens unfrozen |
| Resonestor plays an octave low in both lo-fi qualities, and Oliverb's times double | they run at half the rate with the same lengths (P:`gp:336-343`). Measured in Clowns: key 60 plays 48.0 |
| Dry sound is 9 dB quieter and loses the top above about 14 kHz | it goes through the module's mix and 32 kHz (measured). No make-up gain |
| Mode and quality changes: sound back after up to 1.6 s | measured. The module clicks here; the plug-ins fade 5 ms out and 5 ms in (`kChangeFadeBlocks`, `gaps.md` 1). A smaller step can still follow from the new mode itself (`docs/BACKLOG.md`) |
| Spectral is 160 ms late, 320 ms in lo-fi | how the mode works |
| Drones are loud, up to about -3 dBFS, and can pass full scale after conversion to the host's rate | measured. The plug-ins leave the level as the module has it. The web page alone turns it down (`PageLevel` in `site/engine-worklet.js`) and says so |
| 5 ms from key to Trig | section 3. Setting the constant to 0 should sound the same, 5 ms sooner |

**Parasites features left out:** its changes to Mutable's four modes (reverse, clocked divisions in
Loop, new grain shapes, spread in Loop and Stretch). The direction asks for its modes, and those
four "behaving as the firmware does".

## 8. What is least certain

1. Whether -84 dBFS feels like the module: nobody has measured a real one or listened.
2. The Size jack's range and the gate threshold: in the circuit, which wasn't read.
3. Resonestor with the noise running, at settings other than the ones tried.
4. Whether the longer texts ("70% random") fit the display.

## 9. On top of the module (Clowns FX only)

The owner, 2026-12-21: "I actually like those additions — we just need to figure out how to make them work well"; 2026-12-22: "You can
build all the stuff too". All off by default: an untouched Clowns FX is the module. Code: `ClownsHolds.h`, `Firmware::buffers()`. Measured
on made-up drum loops; nobody has listened.

**One idea makes them work: the spot is picked among the loud parts.** The recording's loudness is kept in 8 ms steps. When the strip or AutoFreeze
holds, the parts within 9 dB of the loudest one count, and the control runs over those only, newest to oldest. The module's Position
lands in silence about half the time on a drum loop; held live, this never did (18 dB quieter than the loop at worst, 5 qualities, 3 modes). On a saved 4 s sound the last bit of the strip can (`docs/BACKLOG.md`).

| id | Knob | Values | Does |
|---|---|---|---|
| 54 | **AutoFreeze** | Off, 4 bars, 2 bars, 1 bar, 1/2, Gaps | **Bars, 1/2:** plays the newest sound for one beat (half a beat at 1/2, never under 0.25 s, never more than the memory holds), then holds that beat until the time is up. Follows the song's bar lines; with the song stopped it runs on at its tempo. **Gaps:** what comes in goes straight out; when it has been quiet for a beat (30 dB under its recent peak, or under -60 dBFS), the last beat is held until sound returns. Silence is never recorded. |
| 55 | **Strip Frz** | Off, On | The touch strip: the first fifth is live; past it the sound holds, and the rest of the strip picks the spot. It stays where the finger left it. If the memory is emptied meanwhile (Quality, some Mode changes, a host restart), it lets go, as the module lets go of Freeze, until the strip is touched again. Picking Strip as a jack's source switches this off, as on Frings. |
| 13 | **Quality**, 4 to 6 | 4s Stereo, 4s Mono, 8s Lofi St | The module's first three qualities with the longest memory Granular can address, 131,064 samples a channel. Position reaches over all of it |

- **Position** while AutoFreeze holds picks the spot within the caught beat. In Spectral and Oliverb it does what it always does.
- **Who wins:** the strip, then the Freeze knob or jack, then AutoFreeze, which waits and starts again at its next beat.
- **Resonestor** has nothing to hold: both knobs do nothing there, and the page dims them.
- **Saved with the project:** only what the Freeze knob or jack holds, as before. A strip or AutoFreeze hold isn't. A held 4 s sound adds about 0.5 MB.
- **Older saves open as before;** the long recordings are the same section (`REC1` version 1) with their own sizes, which an older build refuses.
- **Loop can click** as AutoFreeze or the strip catches: up to 0.09 on a steady tone of 0.3, less than the module's own Freeze there (0.15), but every bar. The other modes don't.
- **After a time signature change in the middle of a song** AutoFreeze's bars may start in the wrong place: it counts them from the song's start.
- **Gaps** passes the sound through the plug-in's 32 kHz, so the very top is lost there too.
- **Left out:** the strip as a momentary button and as a timer, pads that hold, a glide between spots, a new time waiting for the bar line. Whether
  the strip reaches an effect on the Maschine+ is still untested (`strip-and-pads.md`); if it doesn't, AutoFreeze and Quality don't need it.
