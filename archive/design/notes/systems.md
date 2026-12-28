# Systems designer notes — round 1 (2026-12-18)

## Where things stand
- jobs.md written first (J1–J8, F1–F4). Then I read the upstream source and
  wrote params-spec.md (one recommended spec per plug-in, Fork A, and one
  rejected alternative).
- There was no design director or visual designer in this run, so there's no
  jam.md and no concepts/. The owner decides.

## Idea generation (what was drawn, how it was used)
Draws came from Python `random.SystemRandom`:
1. "Give way to your worst impulse" | radio DJ crossfading | every knob is bipolar
2. "Give way to your worst impulse" | mise en place | nothing has a default

How each draw was used:
- **Worst impulse:** cram a whole mode into the end of the Decay knob
  ("Hold/Drone" at full). I explored it and kept it as the rejected
  alternative. What survived is a single **Mode** knob that replaces
  "patch or unpatch TRIG/LEVEL".
- **DJ crossfade:** the **Out > Aux** blend. Plaits' AUX output is a whole
  second signal per engine, and a crossfade makes it reachable.
- **Bipolar:** every "CV depth" knob (Timbre Env, Morph Env, Pitch Env,
  Pressure) is bipolar, like an attenuverter.
- **Mise en place / defaults:** every default should sound like the module
  "with a trigger patched", so a pad hit with no knob moves plays a pinged
  Plaits. Velocity and pressure work with no setup.

Biggest structural idea: page 1 is split. The left 4 knobs are the module's
big knobs (the sound). The right 4 are "what CV used to do" (how it moves).

## Decisions and why
- **Pressure, bend and CC1 are added to the knob value, not to the CV
  inputs.** In voice.cc, once an input counts as patched its attenuverter
  follows the CV instead of the internal envelope, which would kill Timbre
  Env and the Chiptune envelope.
- **Ping with velocity uses LEVEL patched** with a pulse held ≥2 ms, so the
  5-block TRIG delay still reads accent. At Velocity 0 it uses the exact
  native ping.
- **Drone = TRIG unpatched.** This is the only way to reach the hidden
  sustain modes: bowed Modal/String, sustained drums and 6-Op, continuous
  Swarm.
- **Plaits poly = N copies of Voice** (the module is mono), default 4.
  Cost estimated at ≈2%/voice on the Atom at the worst engine (from the
  harness numbers ×~4).
- **Rings instrument: MIDI is fed as if V/OCT were patched** (note per
  voice, tonic fixed). If tonic followed the played note, new notes would
  retune voices that are still ringing. The FX keeps the harness rule
  (tonic = Note knob, note = 0).
- **Rings velocity = "Strike":** a velocity-scaled click into `in`. part.cc
  copies `in` only to the active voice, so it's per-note. "Bright" is kept
  as an option.
- **Rings ignores note-off** (that's the module). Pressure goes to Damping,
  like a sustain pedal.
- **The easter egg is in the instrument's Model list** (6 Peace variants)
  but not in the FX, because string_synth ignores the input.
- **Polyphony 3 is exposed.** It's the hidden long-press mode in rings/ui.cc.
- **Context-dependent display text:** 6-Op patch names (the DX7 names are
  exactly 10 chars) and chord names. This depends on whether the host
  refreshes the text (open question 4).

## Open questions
- To test on the unit: page 2 exists? per-note pressure? MIDI into insert FX?
  display text refresh?
- For the owner: Fork A (Wander), easter egg in the list, names.
- Default knob values were picked by reasoning. Tune them by ear at build.

## Owner preference to respect (from project memory)
- He asks for one question at a time. He also likes options side by side.
  This brief asked for one spec plus real forks only, so the forks are
  limited to Fork A.

## Next
- Once the owner answers Fork A and the unit tests come back, revise page 2.
  If page 2 doesn't exist, check whether anything on page 2 should be
  promoted.
- Answer the builder's questions about the shim (the LEVEL pulse, the
  V/OCT-style feed, the Strike click shape).

## Round 2 (v1.1): the owner chose Wander, with clock sync and divisions
- I spec'd a block of 5 controls at the end of page 2 in all three plug-ins:
  Wander, W Clock (Tempo/Free/Note), W Div (17 steps), W Rate (Hz) and
  W Steps (shape, copied from marbles/random/lag_processor.cc).
- Div and Rate are separate parameters, so no label depends on another knob.
- Tempo mode takes its phase from projectTimeMusic. If there's no song
  position it runs on the tempo alone; if there's no tempo it assumes 120 BPM.
- What it moves: P-Voice Timbre/Morph ±30%, per voice. Rings Position ±25% and
  Brightness ±15%, shared. Harmonics and Structure are excluded because they
  make jumps.
- If page 2 doesn't exist, the amount knob moves to page 1 (see the spec).

## Round 3 (v1.2): Clip
- The owner said "let em clip" and asked for a clip switch. **Clip**
  (Off/On, default On) is slot 17 in R-Res and FX.
- It's a hard clip at ±1.0 of the module's level, applied to L and R
  separately after Rings sums its voices. It comes before DC removal and
  before the FX Mix, and before any output trim.
- P-Voice has no switch: upstream already clips each voice with Clip16, and
  1/8 per voice means the sum can't clip.

## Round 4 (v1.4): patching, ADSR, Note source
- The owner chose A, a jack per input: Src/Amt/Shape/Rate per real CV input.
  - Plaits jacks: Timbre, Morph, Harm, FM, Model.
  - Rings jacks: Struct, Bright, Damp, Pos, FM.
  - Rings FX also gets Strum Onset/Clock/Off.
- Plaits keeps the module's patched rule: any Src other than Env takes over
  from the internal envelope, and the page-1/2 Env knobs go inactive.
- ADSR: on Plaits it's Mode ADSR (TRIG as a gate, LEVEL = ADSR × velocity;
  the LPG can't fall faster than Decay). On Rings it's a source only, with
  volume left to strike plus Damping.
- Note source: continuous inputs spread 16 pads from Note Base; stepped
  inputs move 1 step per note; pitch inputs move 1 semitone per note.
  Pitch is Key or a fixed note on one knob.
- Random Mod is kept as a layer that adds to the knobs. LFO shapes include
  Random and S&H.
- Pages: Plaits 7, Rings and FX 6 each. If only page 1 shows: Macros (test
  6), otherwise a "Patch" setups knob replaces slot 8.
- The repo copy (/home/claude/maschine-lab/design/params-spec.md) is still
  v1.3 and needs syncing.

## Round 5 (v1.5): spec matched to the build
- Added the Level jack (ids 49–52) with the builder's gating formula. In
  Ping it only sets per-hit level and accent; in Gate, ADSR and Drone it
  gives tremolo.
- Plaits pages 6–7 re-laid; Patch is now id 53. The builder's choices are
  recorded under "Built details".
- Asks for the builder:
  1. FX: drop the sticky MIDI-patched rule, so the Strum knob decides.
  2. Rings FM Amt: use the firmware's quartic curve.
  3. Add a Tremolo fallback preset.
- No owner questions are open.
