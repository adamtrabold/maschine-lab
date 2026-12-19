# Parameter spec — Plaits/Rings plug-ins for Maschine+ (v1.2, 2026-12-18)

Working names until you pick real ones: **P-Voice** (Plaits instrument),
**R-Res** (Rings instrument), **R-Res FX** (Rings effect).
Source checked: pichenettes/eurorack plaits/ui.cc, voice.cc, rings/cv_scaler.cc,
ui.cc, part.cc, strummer.h, marbles/random (in `design/ref/`).

## Changelog
- **v1.2 (2026-12-18):** you said "let em clip" and asked for a clip switch.
  Added **Clip** (Off / On, default On) as the last control of R-Res and
  R-Res FX. It copies Rings' hard clip at full scale. P-Voice doesn't get one:
  Plaits' clip already runs inside each voice, and the summed output can't
  clip (see **Clip**). Headroom is unchanged.
- **v1.1 (2026-12-18):** you chose Fork A, Wander, and asked for it to sync to
  the clock with clock divisions. Wander is now part of all three plug-ins:
  5 controls at the end of page 2, described in the new **Random Mod** section.
  If page 2 turns out not to exist, Wander moves onto page 1. Amount 0 = exactly
  the module.
- v1: first spec.

## Open questions

**Test on the unit first (the builder answers these, not you):**
1. Does Maschine+ show a page 2 for a non-NKS plug-in? Everything below works
   if it doesn't. Page 2 only adds tweaks.
2. Do the pads send per-note pressure, or one pressure value for all notes?
   (Both are handled.)
3. Does an insert effect get MIDI notes? R-Res FX works without them.
4. Does the display redraw a value's text when *another* knob changes it? Some
   labels depend on that, e.g. Harmonics shows the DX7 patch name on 6-Op.
   If not, the label just falls back to a %.
5. Does Maschine+ send tempo and song position to plug-ins, including when
   the transport is stopped? Wander has a fallback if it doesn't.

**Your calls (one at a time, most important first):**
1. Should the Rings easter egg (Disastrous Peace) be in the Model list
   (recommended), or left out?
2. Real names for the three plug-ins.

Note: Plaits firmware 1.2 has 24 engines in **3** banks of 8. The bank LEDs
are yellow, green and red. Below they're listed in the module's order.

---

## How CV is replaced (the core idea)

On the rack, TRIG pings the LPG and the internal decay envelope moves
TIMBRE/MORPH/FM through the attenuverters. A patched LEVEL sets accent.
Here the pads take over from the patch cables, so it works with no setup:

| Rack | Maschine+ |
|---|---|
| TRIG / gate | note-on / note-off |
| LEVEL CV (accent + LPG) | **velocity** |
| a hand on TIMBRE (P-Voice) | **pressure**, added to the knob (per note if the pads send it) |
| CV into V/OCT, FM | note + **pitch bend** |
| hand-turned / sequenced CV | Maschine modulation recording / automation on any knob |
| LFO / random (e.g. Marbles) | **Random Mod**: built-in random movement that can sync to tempo (end of page 2) |

The touch strip/mod wheel (CC1) adds to Morph on P-Voice and to Position on
R-Res. There's no knob for it.

---

## 1. P-Voice (instrument)

**Page 1, left side = the sound** (the module's big knobs). **Right side = how
it moves** (what CV used to do).

| # | id | Name | Range | Default | Shows | Drives in the DSP |
|---|---|---|---|---|---|---|
| 1 | engine | Engine | 24 steps | VA | the engine name (list below) | `patch.engine` 0–23. Changing it resets that engine, like the hardware. |
| 2 | harm | Harmonics | 0–100% | 50% | %. 6-Op: patch name. Chords: chord name. | `patch.harmonics` |
| 3 | timbre | Timbre | 0–100% | 50% | % | `patch.timbre` |
| 4 | morph | Morph | 0–100% | 50% | % | `patch.morph` |
| 5 | mode | Mode | Ping / Gate / Drone | Ping | the word | see Modes |
| 6 | decay | Decay | 0–100% | 50% | % | `patch.decay` (the hidden setting under MORPH on the module) |
| 7 | tenv | Timbre Env | −100…+100% | 0% | ±% | `timbre_modulation_amount` (the TIMBRE attenuverter, sweeping the internal envelope). On Chiptune it picks the envelope shape. |
| 8 | menv | Morph Env | −100…+100% | 0% | ±% | `morph_modulation_amount`. On Speech it sets speed. |

**Page 2 (in this order, so the most useful settings come first):**

| # | id | Name | Range | Default | Drives in the DSP |
|---|---|---|---|---|---|
| 9 | colour | LPG Colour | 0–100% | 50% | `patch.lpg_colour` (the hidden setting under TIMBRE) |
| 10 | penv | Pitch Env | −100…+100% | 0% | `frequency_modulation_amount` (pitch sweep from the envelope; on Speech it's prosody). Forced to 0 in Drone, where on the module it would only detune. |
| 11 | voices | Voices | Mono, Legato, 2, 4, 6, 8 | 4 | the number of Plaits voices |
| 12 | vel | Velocity | 0–100% | 100% | how much velocity reaches LEVEL (accent + LPG). 0% = exactly the module's unpatched ping. |
| 13 | press | Pressure | −100…+100% | +50% | pressure × amount, added to Timbre's knob value. It isn't sent to the TIMBRE CV input: once that input counts as patched, Timbre Env stops following the envelope and the Chiptune envelope turns off. The same goes for bend (added to the note, not the FM input) and CC1 (added to Morph). |
| 14 | outaux | Out > Aux | 0–100% | 0% | blends from OUT to the AUX output (each engine's alternate signal) |
| 15 | tune | Tune | ±12 st | 0 | added to the note |
| 16 | bend | Bend | 0–24 st | 2 | pitch bend range |
| 17 | glide | Glide | 0–1 s | 0 | only in Mono and Legato |
| 18–22 | | Wander block | | | see **Random Mod**. It moves Timbre and Morph. |

**Engine names (≤10 chars, in module order):**
VA VCF · PhaseDist · 6-Op FM 1 · 6-Op FM 2 · 6-Op FM 3 · WaveTerrn ·
StringMach · Chiptune | VA · Waveshape · 2-Op FM · Formant · Additive ·
Wavetable · Chords · Speech | Swarm · Noise · Particle · String · Modal ·
Kick · Snare · Hi-Hat.

**Modes (how a note plays the voice):**
- **Ping** (like patching TRIG). Note-on pings the LPG and fires the internal
  envelope. Velocity sets the accent and the LPG peak. To do that, velocity
  goes into the LEVEL input as a short pulse. The pulse has to last at least
  2 ms, because the firmware delays TRIG by 5 blocks and reads accent on the
  delayed edge. The LPG opens a little faster than the module's own ping on
  low notes.
  At Velocity 0% it uses the module's real ping path, so it sounds the same
  as the hardware.
  Note-off ends the gate: 6-Op releases, and the rest ring out. Use it for
  plucks, drums and bells.
- **Gate** (like an envelope into LEVEL). The LPG stays open at velocity height
  while you hold the note and closes with the vactrol's own tail when you let
  go. Decay and Colour shape that tail. Use it for pads, Chords, StringMach and
  sustained 6-Op.
- **Drone** (TRIG unpatched). This gives the hidden sustained versions:
  - Modal and String are bowed (excited all the time).
  - Kick, Snare and Hi-Hat sustain.
  - Swarm runs continuously.
  - 6-Op holds its sustain.
  - Speech and Chiptune switch to their free-running behaviour.
  The LPG is off. The note sets pitch and opens a VCA that follows velocity,
  with a 5 ms fade at each end. Timbre Env and Morph Env don't do anything here
  (on the module they need TRIG patched), so their display says "off".

**Voices:** the module is mono. Here each voice is a separate copy of the
Plaits DSP, and all of them share Engine and the knobs. Voices are assigned
oldest first. Pressure and velocity apply per voice.
- **Mono** retriggers every note.
- **Legato** doesn't retrigger notes that overlap, which suits Drone lines.

CPU (measured on x86 in the earlier harness, scaled roughly to the Atom):
- 4 voices of the heaviest engine (FM) ≈ 8% of one core.
- 8 voices ≈ 16%.

**MIDI:**
- velocity → Velocity (12)
- poly pressure → that voice; channel pressure → all voices
- bend → all voices
- CC1 → Morph (+)
- In Ping, note-off only matters to engines that use the gate.

**Out:** mono, the same signal on both sides. Pitch is corrected for the
host's sample rate (Plaits is tuned to 47872 Hz).

---

## 2. R-Res (instrument)

**Page 1:** the module's 5 knobs and 2 buttons, plus velocity.

| # | id | Name | Range | Default | Shows | Drives in the DSP |
|---|---|---|---|---|---|---|
| 1 | model | Model | 12 steps | Modal | the model name (list below) | `part.set_model` 0–5, or the easter-egg synth plus `set_fx` 0–5 |
| 2 | struct | Structure | 0–99.95% | 40% | %. Sym Chord and Peace models: the chord name (OCT 5 sus4 m m7 m9 m11 69 M9 M7 M). FM: ratio. | `patch.structure`. The chord number uses the firmware's ±0.1 hysteresis. |
| 3 | bright | Brightness | 0–100% | 50% | % | `patch.brightness` |
| 4 | damp | Damping | 0–100% | 60% | % | `patch.damping` (higher = rings longer) |
| 5 | pos | Position | 0–100% | 30% | %. On the Peace models it's the FX amount. | `patch.position` |
| 6 | voices | Polyphony | 1 / 2 / 3 / 4 | 2 | the number | `set_polyphony`. **3** is the hidden long-press mode (an odd round-robin pattern). |
| 7 | vel | Velocity | 0–100% | 60% | % | strike strength, explained below |
| 8 | press | Pressure | −100…+100% | +40% | ±% | pressure × amount → added to Damping (press to let everything ring) |

**Page 2:**

| # | id | Name | Range | Default | Drives in the DSP |
|---|---|---|---|---|---|
| 9 | veldst | Vel Target | Strike / Bright / Off | Strike | what velocity changes |
| 10 | tune | Tune | ±24 st | 0 | Rings' coarse transpose. It moves the reference pitch for the sympathetic strings, played notes stay correct. |
| 11 | bend | Bend | 0–24 st | 2 | → `performance_state.fm` |
| 12–16 | | Wander block | | | see **Random Mod**. It moves Position and Brightness. |
| 17 | clip | Clip | Off / On | On | see **Clip** |

**Model names:** Modal · Sympathet · String · FM Voice · Sym Chord · Str+Verb |
Peace Frmt · Peace Chor · Peace Verb · Peace Frm2 · Peace Ens · Peace Vrb2.
The six Peace models are the easter egg. They ignore the audio input and use
Structure for the chord, Damping for the envelope and Position for the FX.

**How notes play it (this is how Rings itself works):**
- Each note-on is a **strum**. It moves on to the next resonator in turn, and
  the previous ones keep ringing.
- The MIDI note goes in as if V/OCT were patched, so every voice keeps its
  own pitch. Tonic stays fixed, so new notes don't retune strings that are
  still ringing.
- **Note-off is ignored.** Damping and Pressure decide how long notes ring.
- Polyphony isn't a voice count in the usual sense. It's how many resonators
  share Rings' fixed budget, so more voices means fewer partials per voice.
  That's why the CPU cost stays flat.

**Velocity:** Rings has none. Two ways to add it:
- **Strike** (recommended): adds a click scaled by velocity into the audio
  input on the note. Firmware sends that input only to the voice being
  struck, so a hard hit rings that one voice louder and brighter while the
  others carry on unchanged. The module's own exciter still fires, so soft
  notes sound like the hardware.
- **Bright**: velocity pushes Brightness. That's the module's own path, but
  Brightness is shared by all voices, so it re-colours the strings that are
  still ringing.

**Out:**
- Polyphony 1: OUT/AUX are the two pickups, sent to L/R.
- Polyphony 2–4: odd voices go left, even voices go right, like the module.
- DC is removed after the output, because the FM Voice and Str+Verb models
  carry DC.

---

## 3. R-Res FX (effect)

The rack move "patch something into IN". Audio input → summed to mono →
the firmware's noise gate → the resonator, with the internal exciter off.

| # | id | Name | Range | Default | Shows | Drives in the DSP |
|---|---|---|---|---|---|---|
| 1 | model | Model | 6 steps | Modal | Modal…Str+Verb (no easter egg, because it ignores input) | `set_model` |
| 2 | struct | Structure | as above | 40% | % or chord | `patch.structure` |
| 3 | bright | Brightness | | 50% | % | `patch.brightness` |
| 4 | damp | Damping | | 60% | % | `patch.damping` |
| 5 | pos | Position | | 30% | % | `patch.position` |
| 6 | note | Note | C0–C5, in semitones | C2 | the note name | `tonic` (FREQUENCY knob, V/OCT unpatched: tonic = note, note = 0) |
| 7 | input | Input | −24…+24 dB | 0 dB | dB | gain before the resonator (the module's input level) |
| 8 | mix | Mix | 0–100% | 100% | % wet | dry/wet. 100% = the module. |

**Page 2:**
- 9 Polyphony (1/2/3/4, default 1)
- 10 Fine (±100 ct)
- 11 Bend (only does anything if MIDI arrives)
- 12–16 the Wander block (Position and Brightness)
- 17 Clip (Off / On, default On; see **Clip**)

**Strum:**
- With no MIDI: the firmware's **onset detector** strums on hits in the
  input. In poly it moves to the next voice on each hit, so chord models step
  through voices on each hit.
- If notes do arrive: note-on strums, and the note overrides Note, the same as
  patching V/OCT on the module.

---

## Clip (R-Res and R-Res FX; v1.2)

On the module, the last thing that happens before the output is a hard clip:
rings.cc turns `out` and `aux` into 16-bit values, and anything past full
scale is cut off. Clip copies that.

| id | Name | Values | Default | Shown as |
|---|---|---|---|---|
| clip | Clip | Off / On | **On** | "Off" / "On" |

**On** is the faithful setting, and it's what you asked for.
- The builder measured the Peace models peaking at +0.37 dBFS. With Clip on,
  those peaks are flattened exactly where the module flattens them.
- The other models rarely get there, because Rings' own limiter sits in
  front.

**What it does:**
- A hard clip at ±1.0 of the module's own output level, the same as
  full-scale 16-bit.
- It applies to L (OUT) and R (AUX) separately, after Rings has summed its
  voices, which is the same point as on the module. It does not reduce the
  bit depth, so no 16-bit quantization is added.
- **Order:** Rings output → **Clip** → the plug-in's DC removal → (FX: Mix)
  → out. It clips the signal with its DC still in, like the module, which is
  why FM Voice clips unevenly. Removing DC afterwards can leave peaks a hair
  past ±1.0.
- **FX:** only the wet signal is clipped. The dry signal and the Input gain
  aren't touched, and Mix comes after.
- If an output trim is ever added, it goes after Clip, so the clip point
  stays at the module's level.

**Off:** the signal can go over full scale. Maschine's mixer works in
floating point, so it only clips later if the level is still too high
further down the chain.

**Why P-Voice has no Clip:**
- Plaits already clips every voice inside unchanged upstream code (`Clip16`
  in voice.h and low_pass_gate.h), and we don't modify upstream. So each
  voice is already clipped the way the module clips.
- The plug-in then scales each voice by 1/8 (−18 dB), so even 8 voices
  can't exceed full scale. A switch at the sum would never do anything.
- Making it audible would need a pre-gain that clips several voices
  together. That isn't how the module behaves (it's mono), so it's left out.

## State (all three)

Everything is a parameter. There's no hidden state, so a project or preset
brings it all back on another unit.
- Saved state = the parameter values plus a format version. Engine and model
  are saved by stable ID, not by position in the list, so a later reorder
  won't break old projects.
- Not supported: Plaits user data uploads (custom wavetables and 6-Op
  banks), Rings calibration and Rings normalization detection. The plug-in
  sets all of them itself.

---

## Wander (all three plug-ins; you chose this, v1.1)

Wander is random movement like a Marbles output: a new random value every
clock tick, either stepped or glided. It stands in for the LFO or random
source you'd patch on the rack. **At Wander 0% nothing is added, so it's
exactly the module.**

**The block of 5 controls, in this order at the end of page 2:**

| id | Name | Range | Default | Shows | What it does |
|---|---|---|---|---|---|
| wamt | Random Mod | 0–100% | 0% | % | How far values move. Squared, so low settings stay subtle. |
| wclk | Rnd Clock | Tempo / Free / Note | Tempo | the word | What triggers each new random value (see below) |
| wdiv | Rnd Div | 17 steps | 1 bar | label (list below) | The rate when Rnd Clock is Tempo |
| wrate | Rnd Rate | 0.02–20 Hz, logarithmic | 0.5 Hz | "0.50 Hz" | The rate when Rnd Clock is Free or Note |
| wsteps | Rnd Steps | 0–100% | 20% | "Smooth" … "Steps" | The shape, like the STEPS knob on Marbles (below) |

Div and Rate are separate parameters, so switching Rnd Clock keeps both
settings. It also means no label depends on another knob.

**The Rnd Div list (17 steps, slowest first):**
8 bars · 4 bars · 2 bars · 1 bar · 1/2 dot · 1/2 · 1/2 trip · 1/4 dot · 1/4 ·
1/4 trip · 1/8 dot · 1/8 · 1/8 trip · 1/16 dot · 1/16 · 1/16 trip · 1/32

**What Rnd Clock does:**
- **Tempo:** locks to the Maschine grid.
  - The phase comes from the host's song position (VST3
    `projectTimeMusic`, in quarter notes) ÷ the division length, so Wander
    lands on the bar grid. The phase restarts by itself whenever the
    transport starts or jumps.
  - When the transport is stopped but tempo is still sent, Wander keeps
    running at the tempo rate on its own phase, so pads you play still move.
- **Free:** runs at Rnd Rate in Hz, independent of the song.
- **Note:** every note-on picks a new value and restarts the phase, then
  Wander carries on at Rnd Rate. Each hit gets its own random variation, like
  patching a gate into Marbles.
  - P-Voice: per voice.
  - R-Res: on every strum.
  - FX: on every strum, whether it comes from a detected hit or a note.

**If Maschine+ doesn't send tempo:**
- Tempo but no song position: runs at that tempo on its own phase. There's
  no grid lock.
- No tempo at all: treats it as 120 BPM, so the divisions keep their
  meaning.
- In neither case does it switch modes silently. The test on the unit will
  show whether this ever happens.

**Shape (Rnd Steps):** this copies the left half of the Marbles STEPS knob
(marbles/random/lag_processor.cc), so it has the same feel.
- 0% is the smoothest: a raised-cosine glide between values.
- Middle settings: a glide whose length follows the clock.
- 100%: pure stepped values (sample and hold).

The default of 20% gives a slow, rounded drift. Values centre on the knob
setting and lean slightly toward the middle (the average of two random
draws), so Wander spends most of its time close to where you set the knob.

**What it moves at Wander 100%.** The amounts are added to the knob values,
the same way pressure is, and kept within range.

| Plug-in | Moves, at Wander 100% | Doesn't move, and why |
|---|---|---|
| P-Voice | Timbre ±30%, Morph ±30% (two separate random streams) | Harmonics, because it swaps 6-Op patches and chords and would sound like glitches; pitch |
| R-Res and FX | Position ±25%, Brightness ±15% | Structure, because it changes chords and retunes; Damping, because it changes sustain |

**Per voice or shared:**
- **P-Voice:** each voice has its own random values. In Tempo mode they all
  step on the same grid but land on different values. Wander also works in
  Drone mode.
- **R-Res and FX:** one shared stream, because Rings' controls apply to every
  voice at once.

**State:** all 5 are parameters. A new random sequence starts at every
load; recall brings back the settings, not the exact sequence. Cost:
updated once per audio block, so negligible.

**If page 2 doesn't exist:** swap **Random Mod** (the amount) onto page 1, and
move what it replaces to the front of page 2:
- P-Voice: slot 8, replacing Morph Env.
- R-Res: slot 8, replacing Pressure.
- FX: slot 7, replacing Input.

The other settings stay at their defaults (Tempo, 1 bar, smooth), so the
amount knob on its own is already musical. Decide this after test 1; until
then, all 5 controls stay on page 2.

Out of scope for now: making the random sequence repeat (like Marbles'
déjà vu), and per-destination amounts.

## Alternative considered (not recommended)

Folding **Drone** into the top of the Decay knob would leave room for LPG
Colour on page 1. It's rejected because it would also drop **Gate**. And
modulation sweeping Decay could flip the mode mid-phrase without warning.


## Changelog addendum
- v1.3 (2026-12-18): owner renamed Wander → **Random Mod** (labels only; parameter ids `wander*` unchanged). Knobs: Random Mod, Rnd Clock, Rnd Div, Rnd Rate, Rnd Steps.
