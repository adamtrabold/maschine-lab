# Parameter spec — Plates / Frings plug-ins for Maschine+ (v1.9, 2026-12-22)

Plug-ins: **Plates** (instrument, a port of Mutable Instruments Plaits), **Frings** (instrument)
and **Frings FX** (effect), ports of Mutable Instruments Rings. Your names (v1.8).
Source checked: pichenettes/eurorack plaits/ui.cc, voice.cc, chords/,
rings/cv_scaler.cc, ui.cc, part.cc, strummer.h, marbles/random (in
`design/ref/`).

## Your calls
None open. v1.7's Frings blend question is answered: automatic level matching, "for any settings
that get quieter". Both v1.4 questions are answered: the Frings strip steps through
chords ("yes"), and Plates gets a Level jack for tremolo ("sure").

## Changes asked of the builder (designer's view, most important first)
1. **Frings FX: a single MIDI note switches onset strums off for the rest of
   the session.** Today, once any MIDI note arrives, onset strums stay off
   until the plug-in is reset. Two problems with that:
   - It's hidden state: a saved project can behave differently after it's
     reloaded.
   - It overrides the **Strum** knob.

   Ask: **Strum decides strumming.**
   - Onset keeps detecting hits even after MIDI arrives, and MIDI notes add
     strums.
   - MIDI only takes over pitch while a note is held, then Note returns.
   - *Done in the build. v1.6 makes the release pitch a knob: see Pitch
     Hold.*
2. **The Frings FM jack's Amt is linear** (Amt × 24 semitones), so small
   amounts are coarse: 10% is already 2.4 semitones, which is too much for
   vibrato.

   Ask: use the firmware's own quartic curve for the FREQUENCY attenuverter
   (cv_scaler.cc `LAW_QUARTIC_BIPOLAR`), normalized so that 100% is still
   24 semitones.
   - That puts small Amt values in the cents range.
   - Plates FM already uses voice.cc's curve.
3. **The page-1 fallback presets don't use the Level jack.**

   Ask: add **Tremolo** = Level Src LFO, Sine, 1/8, Amt 50%, in Play Mode Gate.

## Tests on the unit (the builder runs these)
1. Does a non-NKS plug-in get pages beyond page 1? Plates now has 7 pages.
   If not, see **Page-1 fallback**.
2. Do the pads send per-note pressure, or one value for all notes?
3. Does an insert effect receive MIDI notes?
4. Does the display redraw a value's text when *another* knob changes? This
   affects chord and patch names, and the "patched" label.
5. Does Maschine+ send tempo and song position, including when the
   transport is stopped?
6. Can **Macros** be assigned to plug-in knobs beyond page 1?
7. In Keyboard mode, which note does pad 1 send by default? (This sets
   Note Base's default; see **Note source**.) And confirm that Pad mode sends
   the same note from every pad for a plug-in Sound.

## Changelog
- **v1.9 (2026-12-22):** knob order and five names, by the knob-order rules (`docs/STANDARDS.md` §4). You saw
  every page before and after and said "Proposed is great". No id, default, value or sound changes, and saves load.
  - **Plates:** Mode is now **Play Mode**, Pitch is **Key/Fixed**. Out > Aux moves next to Spread on the last page;
    Glide takes its place on page 2 and Random Mod's amount takes Glide's on page 3. The jacks follow page 1:
    Model, Harmonics, Timbre, Morph, then FM, Level.
  - **Frings:** Pitch is now **Key/Fixed**. Page 3 starts with the envelope. Velocity and Pressure stay on page 1: Rings has
    six main knobs, and Tune doesn't transpose (it moves the reference string, as on the module; on Modal it does
    nothing). You: "I want it to work like the module so don’t change the functionality change the layout".
  - **Frings FX:** Input is now **Input Gain** and leads page 2, Polyphony takes its place on page 1, Mix is now
    **Dry/Wet**. Page 3 starts with the envelope.
- **v1.8 (2026-12-21):** names. You said "Change names of. plaits to plates, and rings to
  frings", "Frings FX", and "Everything, IDs too": the plug-ins are **Plates**, **Frings** and
  **Frings FX**, with new class IDs, so projects saved with earlier builds don't find them. The
  hidden tag at the start of saved settings is new too ("Change it too": PLTS, FRNG, FRFX), so
  settings saved by earlier builds don't load either. No knob, id, default or sound changes.
- **v1.7 (2026-12-21):** outputs. You asked for "the same separate 0-100 control for each
  out", named for the module's own outputs, plus Spread from −100 % to +100 %. See
  **Outputs**.
  - Frings and Frings FX get **Odd > Even** (0–100 %, default 50 %) and **Spread** (default
    +100 %); Plates gets **Spread** (default 0 %). All on the last page.
  - The defaults sound exactly as v1.6.
  - **Automatic level matching** where a blend gets quieter (all three); the Frings blend adds
    ODD and EVEN as the module does. Plates projects saved with Out > Aux between 0 and 100 %
    sound louder where their blend lost level (owner, 2026-12-21: "Yes, louder is fine").
  - Ids: Plates 53; Frings 44–45; Frings FX 45–46. In the page-1 fallback build Patch keeps its
    id, and these come after it.
- **v1.6 (2026-12-19):** Frings FX gets a new knob, **Pitch Hold** (Off /
  On, default **On**, id 44, the last control on page 6). You asked for the
  choice about the pitch after a short pad tap to be "a knob choice".
  - The page-1 fallback Patch knob moves to id 45 on Frings FX.
  - The FX input is now kept within ±1 after the Input gain, as the module's
    audio converter does. This also fixes a NaN, an invalid value that
    breaks the audio.
- **v1.5 (2026-12-19):** the spec now matches what was built.
  - **Plates Level jack** (you said "sure" to tremolo): ids 49–52, rules
    under **Level jack**.
  - **Plates pages 6–7 re-laid:** page 6 is Model and Level, page 7 is
    Random Mod. The fallback Patch knob is now id 53.
  - The Frings strip steps through chords (you said "yes").
  - The builder's choices for ADSR curves, strip and Note step sizes,
    Follower, Glide and the other details are recorded under **Built
    details**.
  - There are 3 open asks for the builder (above).
- **v1.4 (2026-12-18):**
  - **Patching ("a jack per input")**, which you chose: "each input should
    have its own lfo". Every real CV input of each module gets a jack with
    four knobs: source, amount, LFO shape and LFO rate.
  - **A built-in ADSR:** "the plug in needs its own adsr control". On
    Plates it's a new Mode, **ADSR** (volume and brightness through the
    LPG), and on every plug-in it's also a source you can patch.
  - **Note as a source**, plus a **Pitch** knob, Key or Fixed: "3 with a
    control for how pitch could be fixed or the key".
  - The **17-chord set** is always on.
  - **On chord engines, the strip picks the chord**, and chords change at
    note-on.
  - **Random Mod is kept as it is**, as a layer that adds to the knobs. The
    LFOs also get Random and S&H shapes.
  - **Names:** Plaits, Rings and Rings FX.
  - The ids of all existing knobs are unchanged, and the defaults sound the
    same as v1.3.
- v1.3: Wander renamed Random Mod (labels only).
- v1.2: Clip added to Frings and Frings FX.
- v1.1: Wander added, with clock sync and divisions.
- v1: first spec.

Note: Plaits 1.2 has 24 engines in 3 banks of 8 (yellow, green and red).

---

## How the rack maps here

| Rack | Maschine+ |
|---|---|
| TRIG / gate | note-on / note-off |
| LEVEL (accent + LPG) | velocity; the **ADSR** in Play Mode ADSR; the **Level jack** (tremolo, per-hit level) |
| a patch cable into an input | that input's **jack**: Src (the source), Amt, Shape, Rate |
| LFO / random module | each jack's own **LFO** (shapes include Random and S&H); **Random Mod** |
| a fixed voltage per step | **Note** source: each pad/key gives its own value |
| a sequencer into an input | Maschine modulation or automation on any knob |
| your hand | velocity, pressure, touch strip, bend |

**Default jobs of your hands** (each one switches off as soon as you pick it
as a Src on any jack):
- **Pressure:** added to Timbre (Plates) or Damping (Frings), by the Pressure
  knob.
- **Strip (CC1):**
  - Plates: on the chord engines (Chords, StringMach, Chiptune) it steps
    up the chord list from Harmonics. Otherwise it adds to Morph.
  - Frings: adds to Position. On Sym Chord and the Peace models it steps
    through Structure's chords (call 1).
- **Bend:** pitch, by the Bend knob.

---

## Jacks (all three plug-ins)

A jack = 4 knobs, **Src · Amt · Shape · Rate**. One source per jack, the
same as one cable per input.

**Src: the sources**
- **Env:** only on Plates Timbre, Morph and FM. This is the same as
  "unpatched": the internal decay envelope does the moving, scaled by Timbre
  Env, Morph Env or Pitch Env on pages 1–2. It's the default on those three
  jacks.
- **Off:** the default on every other jack. Nothing is patched.
- **ADSR:** the plug-in's ADSR, 0 to 1.
- **LFO:** this jack's own LFO, −1 to +1.
- **Note:** see **Note source**.
- **Strip:** 0 to 1. **Bend:** −1 to +1.
- **Velocity:** 0 to 1, held for the whole note.
- **Pressure:** 0 to 1.
- **Follower:** FX only. It follows the input's level (5 ms rise, 150 ms
  fall; 0 dBFS = 1).
- On Frings FX, Strip, Bend, Velocity, Pressure and Note only do something if
  MIDI reaches the effect (test 3).

**Amt:** −100…+100%, the attenuverter. How far 100% goes on each input is
in the tables below.

**Shape:** Sine · Triangle · Saw Up · Saw Down · Square · Random · S&H.
- Only used when Src is LFO.
- **Random** glides between new random values, like Random Mod at Rnd
  Steps 20%. **S&H** jumps between them.
- Both are unpredictable and never repeat.

**Rate:** one knob covers both kinds of rate.
- **Left half:** synced divisions: 8 bars · 4 bars · 2 bars · 1 bar ·
  1/2 dot · 1/2 · 1/2 trip · 1/4 dot · 1/4 · 1/4 trip · 1/8 dot · 1/8 ·
  1/8 trip · 1/16 dot · 1/16 · 1/16 trip · 1/32
- **Right half:** free, 0.02–20 Hz.
- The display shows "1/4 dot" or "0.50 Hz", worked out from the knob's own
  value only. The default is **1 bar**.
- Synced rates follow the same clock rules as Random Mod: they lock to song
  position, keep running at the tempo when the transport is stopped, and
  use 120 BPM if no tempo arrives.

**LFO Phase (one knob per plug-in):**
- **Free** (default): each jack's LFO runs continuously, and all voices
  share it.
- **Note:** every note-on restarts the LFOs. On Plates that's per voice, so
  each voice is in its own phase. On Frings it's on every strum.
- The Random and S&H shapes give each Plates voice its own values either
  way.

**Rule from the module (Plates Timbre, Morph and FM only):**
- Patching anything other than **Env** takes over from the internal
  envelope, so Timbre Env, Morph Env or Pitch Env stops doing anything.
  Their display then reads "patched" (test 4).
- This is exactly voice.cc's patched and unpatched behaviour.
- Frings has no such rule: on Frings, the jack just adds to the knob, like
  cv_scaler.cc.

**CPU:** the LFOs and the ADSR update once per audio block, per voice.
That's negligible next to the DSP.

### Note source
Each note gives its own value: the "one cable, a set voltage per pad"
move.
- **Continuous inputs** (Timbre, Morph, Harmonics on most engines, and
  Frings' knobs): pads 1–16 spread evenly from 0 to the Amt setting.
  - value = (note − **Note Base**) ÷ 15, kept between 0 and 1.
  - Pad 1 = 0, pad 16 = 100%.
- **Stepped inputs move 1 step per note at Amt 100%.** At 50%, it takes 2
  notes per step; a negative Amt moves down the list. The stepped inputs are:
  - **Model**
  - Harmonics on the chord engines (the 17 chords)
  - Harmonics on 6-Op (the 32 patches)
- **Pitch-like inputs** (Plates FM, Frings FM): 1 semitone per note at
  Amt 100%. With Key/Fixed on a note, this brings key-following back at any
  scale.
- **Use Keyboard mode, chromatic** (no scale). In Pad mode every pad sends
  the same note. With a scale on, some values get skipped.
- **Note Base** = the note pad 1 sends. Default **C3**, until test 7
  confirms it.

Example, a kit from one Plates: Engine Kick, Model Src Note, Model Amt
100%, Key/Fixed on a note.
- Pad 1 plays Kick, pad 2 Snare, pad 3 Hi-Hat.
- Plates reads Model when each note starts, so each voice keeps its own
  drum while it rings.
- A second jack, Morph Src Note, would give each pad a different Morph as
  well.

### Key/Fixed (Plates and Frings instrument; called Pitch before v1.9)
**Key/Fixed:** **Key** (default), or a fixed note from C0 to C6, all on one
knob. The display shows "Key" or the note name, e.g. "G1".
- **Fixed:** every note plays that pitch, plus Tune, Bend and the FM jack.
- Notes still trigger and still feed the Note source.

---

## ADSR

**Knobs:** Env Attack · Env Decay · Env Sus · Env Rel.

| Knob | Range | Default |
|---|---|---|
| Env Attack | 0.5 ms–10 s | 2 ms |
| Env Decay | 5 ms–10 s | 200 ms |
| Env Sus | 0–100% | 70% |
| Env Rel | 5 ms–10 s | 300 ms |

**Plates:**
- One ADSR per voice.
- **Play Mode = ADSR:** TRIG is patched as a gate, so the internal envelope, the
  Env knobs and 6-Op's gate still work. LEVEL = ADSR × velocity, with the
  Velocity knob setting the depth as in Ping and Gate.
- The LPG then opens and closes with the ADSR, so you get volume and
  brightness together, the vactrol way. Accent follows LEVEL.
- **The LPG can't close faster than its own Decay setting.** For a snappy
  Env Rel, keep Decay low; a high Decay adds the vactrol's slow tail on top.
- Engines that bypass the LPG (6-Op, String, Modal and the drums) ignore
  LEVEL in every Play Mode, the same as on the module. Use ADSR as a jack source
  on those.

**Frings:** a source only.
- One shared ADSR, because Rings' controls apply to every voice at once.
  The volume is still the strike plus Damping, as on the module.
- **Instrument:** it opens on each note-on (starting again from its current
  level) and releases when the last key is let go.
- **FX:** MIDI notes work the same as the instrument. Without MIDI, each
  detected hit runs Attack → Decay → Release and skips Sustain.

---

## Chords (Plates)
- **17-chord set, always on.** These are Jon Butler's chords, from
  plaits/dsp/chords: `JON_CHORDS` is defined for the whole build. Upstream
  code isn't edited.
- The chord engines use Harmonics as the chord: Chords, StringMach and
  Chiptune. The display reads:
  Octave · Fifth · Minor · Minor 7 · Minor 9 · Minor 11 · Major · Major 7 ·
  Major 9 · Sus4 · 6/9 · Major 6 · Spread M7 · Dom 7 · Dom 7 b9 · Half Dim ·
  Dim 7
- **What sets the chord:** the Harmonics knob is the home chord. The strip
  (its default job) moves up the list from there, stopping at the end. The
  Harm jack adds on top. Each chord gets about 6% of the range, which is 7–8
  strip values out of 128.
- **Timing:**
  - **Ping, Gate and ADSR:** each voice takes its chord at **note-on**, so
    changes land on the next note and ringing notes stay as they are.
  - **Drone and Legato:** the chord changes straight away, as on the module.
  - A knob change that arrives at the same moment as a note is applied
    before the note, so step automation lands on its step.
- **Old saves:** saves before v1.4 that are on a chord engine have their
  Harmonics moved to the chord with the same name in the new list. All 11
  old chords are in it.

---

## 1. Plates (instrument)

Order = page order (v1.9). **New** marks a knob that was new in v1.4; ids never change.

**Page 1: the sound | how it moves**

| # | id | Name | Range | Default | Notes |
|---|---|---|---|---|---|
| 1 | engine | Engine | 24 | VA | `patch.engine` |
| 2 | harm | Harmonics | 0–100% | 50% | Shows the patch name on 6-Op and the chord name on the chord engines |
| 3 | timbre | Timbre | 0–100% | 50% | |
| 4 | morph | Morph | 0–100% | 50% | |
| 5 | mode | Play Mode | Ping / Gate / Drone / **ADSR** | Ping | ADSR is new and comes last in the list. The index is what gets saved. |
| 6 | decay | Decay | 0–100% | 50% | `patch.decay` |
| 7 | tenv | Timbre Env | ±100% | 0% | Envelope → Timbre, when Timb Src = Env |
| 8 | menv | Morph Env | ±100% | 0% | Envelope → Morph, when Morph Src = Env |

**Page 2:** 9 LPG Colour · 10 Pitch Env (penv; envelope → FM
when FM Src = Env) · 11 Voices · 12 Velocity · 13 Pressure · 14 Tune ·
15 Bend · 16 Glide (0–1 s, default 0)

**Page 3: envelope and keys**

| # | Name | Range | Default |
|---|---|---|---|
| 17 | Env Attack | 0.5 ms–10 s | 2 ms |
| 18 | Env Decay | 5 ms–10 s | 200 ms |
| 19 | Env Sus | 0–100% | 70% |
| 20 | Env Rel | 5 ms–10 s | 300 ms |
| 21 | Key/Fixed | Key / C0–C6 | Key |
| 22 | Note Base | C-1–G8 | C3 |
| 23 | LFO Phase | Free / Note | Free |
| 24 | Random Mod | 0–100% | 0% (its other knobs: page 7) |

**Page 4: Model | Harmonics jacks**
Model Src · Model Amt · Model Shp · Model Rate · Harm Src · Harm Amt ·
Harm Shape · Harm Rate

**Page 5: Timbre | Morph jacks**
Timb Src · Timb Amt · Timb Shape · Timb Rate · Morph Src · Morph Amt ·
Morph Shp · Morph Rate

**Page 6: FM | Level jacks**
FM Src · FM Amt · FM Shape · FM Rate · Level Src · Level Amt · Level Shp ·
Level Rate

**Page 7: Random Mod's clock | outputs**
Rnd Clock · Rnd Div · Rnd Rate · Rnd Steps · Out > Aux · Spread (see **Outputs**)

**What Amt 100% does on each Plates jack:**

| Jack | Amt 100% | Notes |
|---|---|---|
| Timbre, Morph | ± the full knob range | Patching takes over from the envelope (the module's rule) |
| Harmonics | ± the full range | Note moves 1 chord or patch per note on the stepped engines. Chords change at note-on. |
| FM | ±24 semitones | Note: 1 semitone per note |
| Model | ±12 engines | Note: 1 engine per note. Read at each note's trigger, so voices can be on different engines. In Drone it changes continuously. The list stops at its ends. Pressure does nothing here, because a note's pressure is 0 when it starts. |
| Level | the source sweeps the volume from 0 to full | See **Level jack** |

**Not patchable:** TRIG and V/OCT. These come from the notes, and the
Key/Fixed knob.

**Level jack** (as built)
- **Src** starts at Off, which is the default and the v1.3 sound,
  bit-identical. Any other Src counts as a cable in LEVEL, so the LPG and
  accent follow it, as on the module.
- **LEVEL = what Play Mode sends to LEVEL × gain.**
  - gain = 1 − |Amt| × (1 − u), where u is the source on a 0–1 scale. LFO
    and Bend are rescaled from their ±1 range.
  - A negative Amt flips the source.
  - At Amt 0% nothing changes. At 100% the source sweeps the volume from 0 to
    full.
- **It only works while a note sounds.** Notes still start and stop the
  sound, and Velocity still sets the level. What Play Mode sends:
  - **Ping:** the short pulse at each hit. The Level jack therefore sets each
    hit's level and accent; it can't make tremolo, because the LPG closes
    on its own.
  - **Gate:** the velocity level while the key is held.
  - **ADSR:** ADSR × velocity.
  - **Drone:** a constant 1, which also turns the LPG on. That's how the
    module behaves with a cable in LEVEL.
- **The LPG can't close faster than its Decay.** For a hard chop, keep Decay
  low.
- In Ping (with Velocity at 0%) and in Drone, a Src other than Off at Amt 0%
  isn't silent-identical. That's the module's rule: patching LEVEL changes
  the LPG.

**Modes**
- **Ping**, **Gate** and **Drone** are unchanged from v1.3:
  - Ping is the pinged LPG, with velocity going to LEVEL as a pulse of at
    least 2 ms.
  - Gate keeps the LPG open while you hold the note.
  - Drone is TRIG unpatched, which gives the hidden sustained engines, with a
    VCA that has a 5 ms fade.
- **ADSR** is described above.

**Voices, MIDI and Out** are unchanged:
- Voices: N copies of Plaits, oldest note stolen first. Mono and Legato are
  available.
- Pressure is per voice when the pads send poly pressure.
- Each voice is scaled by 1/8.
- Pitch is corrected for the host's sample rate.

**Engine names:** VA VCF · PhaseDist · 6-Op FM 1 · 6-Op FM 2 · 6-Op FM 3 ·
WaveTerrn · StringMach · Chiptune | VA · Waveshape · 2-Op FM · Formant ·
Additive · Wavetable · Chords · Speech | Swarm · Noise · Particle · String ·
Modal · Kick · Snare · Hi-Hat

---

## 2. Frings (instrument)

**Page 1:** 1 Model · 2 Structure · 3 Brightness · 4 Damping ·
5 Position · 6 Polyphony · 7 Velocity · 8 Pressure

**Page 2:** 9 Vel Target · 10 Tune · 11 Bend · 12 Random Mod ·
13 Rnd Clock · 14 Rnd Div · 15 Rnd Rate · 16 Rnd Steps

**Page 3:** Env Attack · Env Decay · Env Sus · Env Rel · Clip
· Key/Fixed · Note Base · LFO Phase

**Page 4: Structure | Brightness jacks**
Struct Src · Struct Amt · Struct Shp · Struct Rt · Brt Src · Brt Amt ·
Brt Shape · Brt Rate

**Page 5: Damping | Position jacks**
Damp Src · Damp Amt · Damp Shape · Damp Rate · Pos Src · Pos Amt ·
Pos Shape · Pos Rate

**Page 6: FM jack | outputs**
FM Src · FM Amt · FM Shape · FM Rate · **Odd > Even** (id 44) · **Spread** (id 45), both new in
v1.7 (see **Outputs**); 2 knobs free for later

**What Amt 100% does on each Frings jack:**

| Jack | Amt 100% | Notes |
|---|---|---|
| Structure, Brightness, Damping, Position | ± the full range, added to the knob (cv_scaler.cc's sum) | On Sym Chord and Peace, Note moves 1 chord per note. Peace takes the chord at each strum. Sym Chord changes straight away and retunes, as on the module. |
| FM | ±24 semitones | Goes to `performance_state.fm`. Note: 1 semitone per note. |

**Not patchable:** STRUM and V/OCT, which come from the notes, and the
Key/Fixed knob.

**Unchanged:**
- Every note-on strums the next voice.
- Notes that arrive together each strike their own voice, up to
  Polyphony, with no added spacing.
- Note-off is ignored.
- Velocity goes to Strike (or Bright or Off), and Pressure goes to Damping.
- The 12 models are the 6 resonators plus the 6 Peace models.
- Clip works as in v1.2.

---

## 3. Frings FX (effect)

**Page 1:** Model · Structure · Brightness · Damping · Position
· Note · Polyphony · Dry/Wet

**Page 2:** 9 Input Gain · 10 Fine · 11 Bend · 12–16 the Random
Mod block

**Page 3:** Env Attack · Env Decay · Env Sus · Env Rel · Clip · Strum · Strum Rate ·
LFO Phase

**Pages 4–6:** the same jacks as the Frings instrument. The Src list adds
**Follower**. Page 6 then has **Pitch Hold** (id 44), **Odd > Even** (id 45) and **Spread**
(id 46); the last two are new in v1.7 and act on the Frings sound only, before Dry/Wet (see
**Outputs**).

| id | Name | Values | Default | What it does |
|---|---|---|---|---|
| 44 | Pitch Hold | Off / On | **On** | What pitch Frings FX uses after you let go of a MIDI note |

**The pitch after a MIDI note** (only applies if MIDI reaches the effect):
- **Pitch Hold On** (default): the last MIDI note's pitch stays until the
  next MIDI note, so a short pad tap sets the pitch and leaves it there.
  The Note knob is only used before any MIDI has arrived, and again after
  the plug-in is reset.
- **Pitch Hold Off:** the v1.5 behaviour. Pitch follows MIDI only while a
  note is held; when you let go, it goes back to the Note knob.
- In both settings, the Strum knob decides strumming, and onset detection
  keeps working after MIDI.

**Input Gain:** after it, the signal is kept within ±1, as the
module's audio converter does. This also stops a NaN, an invalid value
that breaks the audio.

**Strum:**
- **Onset** (default) = today's behaviour: hits in the input strum it.
- **Clock** = it strums on every Strum Rate tick. Strum Rate uses the same
  rate list as the jacks, default 1/4.
- **Off** = only MIDI notes strum.
- MIDI notes always strum, when they arrive.

**Note source in the FX:** values are measured from the Note knob's pitch,
not from Note Base.

---

## Outputs (all three, v1.7)

The modules have two outputs that are different sounds, not a stereo pair: Plaits OUT and
AUX, Rings ODD and EVEN. Each plug-in has a 0–100 % knob between its two outputs, named for
them, and **Spread**, on the last page. Owner, 2026-12-21: "Don’t call them the same thing —
but have it be the same separate 0-100 control for each out"; "Yes and also let spread go
negative 100 which would flip left right signal".

| Plug-in | Knob | id | Range | Default | Page |
|---|---|---|---|---|---|
| Plates | Out > Aux (existing) | 13 | 0–100 % | 0 % (OUT only) | 7 |
| Plates | **Spread** | 53 | −100 % to +100 % | 0 % | 7 |
| Frings | **Odd > Even** | 44 | 0–100 % | 50 % | 6 |
| Frings | **Spread** | 45 | −100 % to +100 % | +100 % | 6 |
| Frings FX | **Odd > Even** | 45 | 0–100 % | 50 % | 6 |
| Frings FX | **Spread** | 46 | −100 % to +100 % | +100 % | 6 |

- **A > B:** 0 % = the first output only, 100 % = the second only, in between both, weighted.
- **Spread:** with both outputs heard, +100 % puts OUT / ODD toward the left and AUX / EVEN
  toward the right; 0 % = the same blend in both channels; −100 % = the mirror (OUT / ODD
  right). At A > B 0 % or 100 % only one output is heard, so Spread has nothing to spread
  (the page dims it).
- **Defaults = the sound before v1.7, bit for bit.** Plates: with Out > Aux exactly 0 % or
  100 % and Spread 0 % it runs its old code. Frings: 50 % with +100 % is exactly ODD left, EVEN
  right; the code passes the outputs through untouched there.
- **Gain law** (`plugins/core/engine/OutputPair.h`): with `a` = A > B (0–1), `s` = Spread
  (−1…1), `q = min(a, 1 − a)`:
  `left = (1 − a)·A + a·B + s·q·(A − B)`, `right = (1 − a)·A + a·B − s·q·(A − B)`.
  The first part is the blend; the second moves A and B apart. In each channel the two gains
  are ≥ 0 and add up to 1.
  - At a = 50 %: Spread +100 % = A left, B right, exactly.
  - At a = 25 %, Spread +100 %: left = A, right = half A, half B (B is fully right, A only as
    far as keeps each side's total at 1).
- **Automatic level matching** (owner, 2026-12-21: "Automatic level matching"; "Yes do it for any
  settings that get quieter"). Two different outputs can partly cancel when blended, so a blend
  can come out quieter than the two heard separately (measured before matching: Plates up to
  −6 dB, e.g. Waveshape and VA VCF; Frings up to −7 dB on String and Sym Chord). Each channel
  that blends both outputs makes up what it lost:
  - **Reference:** heard separately, the two carry `gA·PA + gB·PB` (their powers times the
    channel's gains). A blend can only be at or under that.
  - **Boost:** `sqrt(reference / blend)`, from power averages over 100 ms; it rises over 100 ms
    and falls over 20 ms (so it doesn't linger into a part that no longer cancels); for the first
    100 ms of sound after a reset it moves over 10 ms, so the first note isn't left short. Never
    below 1 (nothing is turned down), at most +12 dB, held through silence.
  - **No peak cap** (owner, 2026-12-21: "Wait maybe clipping is fine and the user should just
    turn it fown"; "Yes, remove the cap"). A matched blend can peak above the louder output
    (measured up to +5.7 dB, median +0.9 dB over the test sounds). Overs are left to the user's
    level: on Frings and Frings FX, Clip On cuts them at full scale again after the matching (Clip
    Off lets them through); Plates has no clip, and its voices are scaled so 8 at full level
    can't reach full scale without the boost.
  - A channel that carries one output only (A > B 0 or 100 %, or each output on its own side)
    gets exactly 1: nothing in its path.
  - **Old projects:** a Plates project saved with Out > Aux between 0 and 100 % now sounds louder
    where its blend lost level (the harness's six such cases: RMS +0.2 to +4.2 dB; owner, 2026-12-21: "Yes, louder is fine").
- **The Frings blend adds ODD and EVEN as they come out** (the module's own one-cable mix).
  Measured with level matching, against the two heard separately, over 24 model / polyphony /
  input cases (1/3-octave bands): the plain sum is off by 1.4 dB on average, worst band −12 dB;
  inverting EVEN is off by 1.7 dB, worst band −28 dB (Frings FX Modal). Inverting helps the
  instrument's String and Sym Chord but removes more elsewhere.
- **Smoothing:** both knobs are smoothed like the module's pots (one-pole, 0.01 per DSP
  block), so a sweep doesn't click.
- **Frings FX:** the knobs act on the Frings sound only, before Dry/Wet. The dry signal keeps its
  own stereo.

## Random Mod (existing, kept)
It's unchanged from v1.3 and stays a layer that **adds to the knobs**:
- Plates: Timbre and Morph, ±30%.
- Frings: Position ±25% and Brightness ±15%.

Its controls are Rnd Clock (Tempo / Free / Note), Rnd Div, Rnd Rate and Rnd
Steps. The rules for tempo, missing tempo and per-voice values are as in
v1.3.

Because it adds on top, using it doesn't count as patching Timbre, so the
envelope keeps working.

---

## Clip (Frings and Frings FX)
Unchanged from v1.2. A hard clip at ±1.0 of the module's own output level,
on L and R separately, after Rings sums its voices. It comes before DC
removal and before Dry/Wet. Default **On**. Since v1.7 it also acts after Odd > Even's level matching
(see **Outputs**): with Clip On, a matched blend is cut at full scale again; with Clip Off it can
go over.
- Correction: the Peace models actually peak at −4.8 to −10.3 dBFS. The
  +0.37 dBFS reading was a click from Strike leaking through, and it has
  been fixed.
- Plates has no Clip: every voice is already clipped inside the unchanged
  upstream code, and at 1/8 per voice the plain sum can't clip. Since v1.7 a level-matched Out >
  Aux blend (up to +12 dB) can go over full scale with several loud voices; turning it down is
  the user's (owner: "Wait maybe clipping is fine and the user should just turn it fown").

---

## Built details (builder's choices, accepted)
- **ADSR:** linear attack from the current level. Decay and release are
  exponential and reach 99% in the set time.
- **Jacks:** Amt defaults to 0%. Rate defaults to 1 bar, and Strum Rate to
  1/4.
- **Strip steps:** Plates chord engines step floor(strip × 17) chords;
  Frings chord models step floor(strip × 11).
- **Note on Frings Structure** in the chord models: 0.1 per note, which is
  one chord.
- **Follower** reads the FX input before Input Gain, so that knob doesn't
  change its level.
- **FX Clock strum** after MIDI re-strikes the last MIDI note.
- **Velocity between 0 and 100%:** LEVEL = (1 − amount) + amount ×
  velocity.
- **Gate keeps TRIG patched**, so Timbre and Morph Env still work in Gate.
- **Glide:** linear in semitones, takes the set time whatever the interval,
  and never glides up from silence.
- **Mono:** letting go of a note goes back to the held note without a
  retrigger.
- **Pressure:** per voice it's the larger of poly and channel pressure,
  smoothed like a pot. On Frings it's the largest held value.
- **Tune:** Plates Tune is continuous. Frings Tune and FX Note are whole
  semitones.
- **Frings tonic at Tune 0 = C4.** That's where the sympathetic reference
  string sits.
- **Strike click:** one sample, height Velocity × velocity × 20.
- **DC blocker** at 10 Hz on Frings and on Frings FX's wet signal.
- **Dry/Wet** is a linear crossfade, smoothed over 10 ms.
- **Sym Chord at Polyphony 3–4:** the source's tables are unnamed
  intervals, so Structure shows %.
- **State format 2:** saves on chord engines from before v1.4 are remapped
  to the chord with the same name. 11 of 11 checked.
- Proof: the v1.3 bundles and v1.4 rendered identical audio in 301 of 301
  tests. Full checks are in build/NOTES.md.

## Page-1 fallback (if test 1 shows only page 1)
1. If **Macros** can reach knobs beyond page 1 (test 6), use them. Nothing
   else changes.
2. If not, one page-1 knob, **Patch** (id 53 on Plates, 44 on Frings, 45 on Frings FX), replaces slot 8.
   It keeps that id in v1.7: the Outputs knobs come after it in that build (Plates 54, Frings
   45–46, Frings FX 46–47), so no id moves in either build. That build has never shipped; a
   project saved in one build and opened in the other would read those ids differently.
   - Plates: Morph Env
   - Frings: Pressure
   - FX: Polyphony (Dry/Wet moves to slot 7)

   What it replaced moves to the front of page 2. Patch picks a named
   patching setup. Each setup sets Src, Amt, Shape and Rate on the jacks it
   uses, and leaves the rest alone.
   - **Plates:** Unpatched · ADSR Amp · ADSR>Timb · LFO>Timb · LFO>Morph ·
     S&H>Harm · Rnd>Morph · Note>Model · Note>Morph · Note>Harm ·
     Strip>FM · Vel>Timb · Drum Kit (Note>Model with Key/Fixed at C2) · Tremolo (ask 3)
   - **Frings and FX:** Unpatched · ADSR>Brt · LFO>Pos · S&H>Struc ·
     Note>Struc · Vel>Brt · Follow>Brt (FX) · Clk Strum (FX)

   This replaces the v1.1 plan to put Random Mod on page 1.

---

## State (all three)
- Everything is a parameter, saved with a format version (bumped to 1.4).
- Existing ids are unchanged; new ids are added after them. Page order is
  display only.
- v1.7: a save without the Outputs knobs loads them at their defaults, which are the v1.6
  sound (format version unchanged).
- **New knobs default to the v1.3 sound.** Every jack's Src is Env or Off,
  Play Mode is Ping, Key/Fixed is Key and LFO Phase is Free. So older saves sound the
  same, with one exception: the chord remap on chord engines (see
  **Chords**).
- Stepped knobs are saved as their index. Play Mode is saved as an index, so
  adding ADSR doesn't move older saves. If a save from before 1.4 stored a
  normalized value, it's converted from the old 3-value scale.
- Engine and model are saved by stable ID.
- Not supported: Plaits user data uploads, and Rings calibration and
  normalization detection.

## Alternative considered (not recommended)
Folding Drone into the top of the Decay knob. It's rejected because it drops
Gate, and modulation could flip the mode by accident.
