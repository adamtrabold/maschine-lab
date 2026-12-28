# Modulation: patching into the modules' inputs (proposal)

You said there's no way to patch anything into these modules yet, that the
touch strip could be fun, and that being able to set an LFO on each input
would be amazing. This proposal covers that. It replaces chord-control.md's
A/B/C, but keeps what you already agreed:
- the 17-chord set is always on;
- on chord engines, the strip picks the chord;
- in Ping and Gate, chords change on the next note.

Nothing here changes the spec yet.

## The real inputs (from the firmware)

**Plaits (voice.cc, ui.cc)**

| Input | On the module | Here |
|---|---|---|
| TIMBRE, MORPH, FM | Each has an attenuverter. **Unpatched:** the attenuverter sets how much the internal decay envelope moves it. **Patched:** it scales the cable instead, and the envelope no longer affects that input. | patchable |
| HARMONICS | CV adds straight to the knob. No attenuverter. | patchable (we add an amount knob) |
| MODEL | CV adds to the engine choice. With TRIG patched, it's **read once per trigger**, so the engine can change from note to note. | patchable |
| LEVEL | Patched: the LPG follows the CV and sets accent. | stays velocity. A cable here would stop notes from gating the sound. |
| TRIG, V/OCT | | come from the notes |

**Rings (cv_scaler.cc)**

| Input | On the module | Here |
|---|---|---|
| STRUCTURE, BRIGHTNESS, DAMPING, POSITION | CV × attenuverter, added to the knob. No change in behaviour when patched. | patchable |
| FREQUENCY | FM, with a steep (quartic) attenuverter | patchable |
| STRUM | Unpatched: the instrument strums when the note changes; the FX strums on hits in the input | instrument: notes. **FX: patchable** (an LFO strum gives synced strums) |
| V/OCT, IN | | notes, and audio |

**Sources available to patch:**
- **Env:** Plaits' internal envelope, which is the same as unpatched.
- **Strip, Bend, Velocity, Pressure:** your hands.
- **LFO**
- **Random:** the existing Random Mod generator. It stays unpredictable and
  never repeats.
- **Follower:** FX only. It follows the level of the incoming audio.

Strip, Bend, Velocity and Pressure keep doing what they do now (see the
spec) until you patch one of them somewhere. When you do, its default job
switches off.

## 3 structures, side by side

|  | **A. A jack per input** | **B. A page per source** | **C. A small mod matrix** |
|---|---|---|---|
| Idea | Each input works like a jack with its own LFO and a source picker: one cable per jack. | Each source (LFO 1, LFO 2, Random, Strip, Pressure, Velocity) gets a page with an amount knob for every input. | 6 "cables", each with Source, Dest and Amount, plus 3 shared LFOs |
| Example page | `Timb Src · Timb Amt · Timb Shape · Timb Rate · Morph Src · Morph Amt · Morph Shape · Morph Rate` | `LFO1 Shape · LFO1 Rate · >Timbre · >Morph · >Harm · >FM · >Model · (spare)` | `Src 1 · Dest 1 · Amt 1 · Src 2 · Dest 2 · Amt 2 · LFOA Shape · LFOA Rate` |
| Extra pages | P-Voice: 3 · R-Res: 3 · FX: 3 | 6 | 3 |
| How it feels | Like the rack: go to the input and patch it | Pick a source and dial in where it goes | Like a synth menu. You have to read Src and Dest names. |
| "An LFO on each input" | **yes, literally** | 2 LFOs shared by all inputs | 3 LFOs shared |
| Several sources into one input | no (one cable per jack) | yes, they add together | yes |
| Faithful to "patched" | **yes:** patching Timbre takes over from the envelope, and the attenuverter scales the cable | no, it all adds on top | no |
| Reaches Decay, Colour, etc. | no, only the real inputs | no | yes, any knob |
| Existing knobs reused | Timbre Env, Morph Env and Pitch Env become the attenuverters, as on the module | none | none |
| CPU | 5 LFOs per voice at control rate, which is negligible | negligible | negligible |

## Recommendation: **A, a jack per input**
It's literally your "an LFO on each input", and it's what you already do on
the rack. It also keeps the module's own rule that a cable takes over from
the envelope.

Saves don't change:
- The Timbre Env, Morph Env and Pitch Env knobs become the attenuverters,
  with their ids unchanged.
- Every jack's source defaults to **Env** (Plaits) or **Off** (Rings).
- So old projects sound exactly the same.

### A in detail

**Each jack has 4 knobs:**
- **Src**, the source:
  - Plaits Timbre, Morph and FM: Env (the default), Strip, Bend, Velocity,
    Pressure, LFO, Random.
  - The other jacks: the same list with Off instead of Env.
  - FX: also Follower.
- **Amt:** bipolar, the attenuverter.
- **Shape:** Sine · Triangle · Saw Up · Saw Down · Square · Random (smooth)
  · S&H. Only used when Src is LFO.
- **Rate:** one knob. The left half steps through the 17 synced divisions
  (8 bars … 1/32, including dotted and triplets). The right half is free
  rate, 0.02–20 Hz. The display shows "1/4 dot" or "0.50 Hz", from the
  knob's own value only.

**P-Voice pages (after the existing 2):**
- **P3:** Timb Src · Timb Amt · Timb Shape · Timb Rate · Morph Src · Morph Amt
  · Morph Shape · Morph Rate
- **P4:** Harm Src · Harm Amt · Harm Shape · Harm Rate · FM Src · FM Amt ·
  FM Shape · FM Rate
- **P5:** Model Src · Model Amt · Model Shape · Model Rate · LFO Phase · (spare
  ×3)

**R-Res and FX pages:**
- **P3:** Struct and Bright
- **P4:** Damp and Pos
- **P5:**
  - Instrument: FM jack + LFO Phase.
  - FX: FM jack + **Strum Src** (Onset / LFO / Notes) + Strum Rate.

**LFO Phase:** Free, or Note. Note restarts the LFOs on every note: per voice
on P-Voice, on every strum on Rings. Synced rates lock to the song position,
as Random Mod does.

**Musical details:**
- **LFO or Random into Model:** a different engine on every note. Plaits
  reads Model at the trigger, so it really is per note. In Drone it changes
  continuously.
- **Into Harmonics on a chord engine:** the chord changes on the next note,
  per voice, so you get chord arpeggios.
- **Velocity or Pressure into Timbre:** fixed for each note. Because the
  input counts as patched, the envelope stops moving Timbre, exactly like
  the module.

## If only page 1 shows
- **Test first:** can Maschine+ **Macros** be assigned to plug-in knobs
  beyond page 1? If yes, macros give you access to the jacks, and nothing
  needs to change.
- **If not:** one page-1 knob, **Patch** (replacing Morph Env), picks from a
  list of about 16 named cable setups at set amounts. For example:
  - Unpatched
  - LFO>Timbre, Rnd>Morph, Rnd>Model
  - Strip>Harm, Strip>FM
  - Vel>Timbre, S&H>Harm
  - …
  It's coarse, but it's reachable.

## Open
- Does Random Mod's own block (Random Mod, Rnd Clock, Rnd Div, Rnd Rate,
  Rnd Steps) stay as its own layer that adds to the knobs, or does it become
  just the "Random" source? I recommend keeping it for compatibility and
  merging it later.
- Level isn't patchable, for the reason in the table. Say if you want an
  LFO tremolo anyway.
