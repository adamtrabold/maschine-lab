# Plates, Frings and Frings FX

What these three plug-ins do. This is the source of truth for how they behave: if the code does something else, one of the two is wrong.

- [What each one is](#what-each-one-is)
- [Knob pages](#knob-pages)
- [What each knob does](#what-each-knob-does)
- [Pads, velocity, pressure, bend and strip](#pads-velocity-pressure-bend-and-strip)
- [Jacks](#jacks)
- [Envelopes](#envelopes)
- [Chords](#chords)
- [Outputs](#outputs)
- [Random Mod](#random-mod)
- [Clip](#clip)
- [What saves](#what-saves)
- [Where they differ from the modules](#where-they-differ-from-the-modules)
- [Open choices](#open-choices)
- [Details for whoever changes the code](#details-for-whoever-changes-the-code)

## What each one is

- **Plates** is an instrument: Mutable Instruments Plaits, with its 24 engines and up to 8 voices.
- **Frings** is an instrument: Mutable Instruments Rings, played from the pads. It has the module's 6 models plus its 6 hidden "Peace" models.
- **Frings FX** is an effect: Rings with your sound going into it. It has the 6 main models only, because the Peace models ignore incoming sound.

All three run Mutable's own sound code, unmodified.

## Knob pages

Eight knobs a page, in the order the Maschine+ shows them.

**Plates**
1. Engine · Harmonics · Timbre · Morph · Play Mode · Decay · Timbre Env · Morph Env
2. LPG Colour · Pitch Env · Voices · Velocity · Pressure · Tune · Bend · Glide
3. Env Attack · Env Decay · Env Sus · Env Rel · Key/Fixed · Note Base · LFO Phase · Random Mod
4. Model Src · Model Amt · Model Shp · Model Rate · Harm Src · Harm Amt · Harm Shape · Harm Rate
5. Timb Src · Timb Amt · Timb Shape · Timb Rate · Morph Src · Morph Amt · Morph Shp · Morph Rate
6. FM Src · FM Amt · FM Shape · FM Rate · Level Src · Level Amt · Level Shp · Level Rate
7. Rnd Clock · Rnd Div · Rnd Rate · Rnd Steps · Out > Aux · Spread

**Frings**
1. Model · Structure · Brightness · Damping · Position · Polyphony · Velocity · Pressure
2. Vel Target · Tune · Bend · Random Mod · Rnd Clock · Rnd Div · Rnd Rate · Rnd Steps
3. Env Attack · Env Decay · Env Sus · Env Rel · Clip · Key/Fixed · Note Base · LFO Phase
4. Struct Src · Struct Amt · Struct Shp · Struct Rt · Brt Src · Brt Amt · Brt Shape · Brt Rate
5. Damp Src · Damp Amt · Damp Shape · Damp Rate · Pos Src · Pos Amt · Pos Shape · Pos Rate
6. FM Src · FM Amt · FM Shape · FM Rate · Odd > Even · Spread

**Frings FX**
1. Model · Structure · Brightness · Damping · Position · Note · Polyphony · Dry/Wet
2. Input Gain · Fine · Bend · Random Mod · Rnd Clock · Rnd Div · Rnd Rate · Rnd Steps
3. Env Attack · Env Decay · Env Sus · Env Rel · Clip · Strum · Strum Rate · LFO Phase
4. and 5. The same as Frings
6. FM Src · FM Amt · FM Shape · FM Rate · Pitch Hold · Odd > Even · Spread

## What each knob does

### Plates

The LPG (low-pass gate) is Plaits' built-in volume and tone control: a sound gets quieter and duller together.

| Knob | Range | Default | What it does |
|---|---|---|---|
| Engine | 24 engines, below | VA | Picks the kind of sound |
| Harmonics, Timbre, Morph | 0–100 % | 50 % | The module's three main knobs; their job depends on the engine |
| Play Mode | Ping, Gate, Drone, ADSR | Ping | How a note starts and stops, below |
| Decay | 0–100 % | 50 % | How fast the LPG and the internal envelope fall |
| Timbre Env, Morph Env | ±100 % | 0 % | How far the internal envelope moves Timbre or Morph |
| LPG Colour | 0–100 % | 50 % | The LPG's tone |
| Pitch Env | ±100 % | 0 % | How far the internal envelope moves pitch |
| Voices | Mono, Legato, 2, 4, 6, 8 | 4 | Notes at once |
| Velocity | 0–100 % | 100 % | How much velocity matters |
| Pressure | ±100 % | +50 % | How far pressure moves Timbre |
| Tune | ±12 st, continuous | 0 | Transposes |
| Bend | 0–24 st | 2 | Pitch-bend range |
| Glide | 0–1 s | 0 | Slides between notes, in Mono and Legato only |
| Key/Fixed | Key, C0–C6 | Key | Follow the pads, or play one pitch from every pad (Tune, Bend and FM still move it) |
| Note Base | C-1 to G9 | C3 | The note pad 1 sends; the Note source counts from here |

**Engines:** VA VCF · PhaseDist · 6-Op FM 1 · 6-Op FM 2 · 6-Op FM 3 · WaveTerrn · StringMach · Chiptune · VA · Waveshape · 2-Op FM · Formant · Additive · Wavetable · Chords · Speech · Swarm · Noise · Particle · String · Modal · Kick · Snare · Hi-Hat

**Play Mode**
- **Ping:** a hit. Letting go does nothing, except on the 6-Op FM engines, where it releases the patch's own envelope.
- **Gate:** sounds while held, then the LPG closes at the speed set by Decay.
- **ADSR:** volume and brightness follow the envelope on page 3.
- **Drone:** a steady tone while held, with a 5 ms fade in and out. Timbre Env, Morph Env and Pitch Env do nothing here. Decay and LPG Colour do nothing either, unless the Level jack is in use.

**Engines that don't follow the LPG.** 6-Op FM, String, Modal, Kick, Snare and Hi-Hat shape their own volume in every Play Mode. So do Chiptune, and Speech on its word banks (Harmonics above about 44 %), except in Drone. Gate and ADSR can't shape their volume, but you can still patch ADSR to a jack. Velocity and the Level jack still set the accent (how hard the hit is), except on Chiptune, where they do nothing.

**Two engines surprise you at their defaults.** Both come from the module's own code.
- **Chiptune** never stops in Ping, Gate or ADSR while Timbre Env is 0 %. Turn Timbre Env up for a decay.
- **Speech** in Ping is only a 10 ms click. Set Velocity to 0 %, lower Harmonics or use Gate.

### Frings and Frings FX

| Knob | Range | Default | What it does |
|---|---|---|---|
| Model | 12 models; 6 on Frings FX | Modal | Picks the resonator |
| Structure | 0–100 % | 40 % | The module's Structure; picks the chord on Sym Chord and Peace |
| Brightness | 0–100 % | 50 % | The module's Brightness |
| Damping | 0–100 % | 60 % | How long it rings; higher is longer |
| Position | 0–100 % | 30 % | Where the string is struck |
| Polyphony | 1–4 | 2; 1 on Frings FX | Strings that can ring at once |
| Bend | 0–24 st | 2 | Pitch-bend range |

**Models:** Modal · Sympathet · String · FM Voice · Sym Chord · Str+Verb · Peace Frmt · Peace Chor · Peace Verb · Peace Frm2 · Peace Ens · Peace Vrb2

Only on **Frings**:

| Knob | Range | Default | What it does |
|---|---|---|---|
| Velocity | 0–100 % | 60 % | How much velocity matters |
| Vel Target | Strike, Bright, Off | Strike | Velocity sets how hard the string is struck, or adds to Brightness |
| Pressure | ±100 % | +40 % | How far pressure moves Damping |
| Tune | ±24 st, whole steps | 0 | Moves the reference string, not the note you play. Does nothing on Modal. From reading the code, new notes only use it on Sympathet with Structure below about 14 % |
| Key/Fixed | Key, C0–C6 | Key | As on Plates, except that Tune doesn't move a fixed note |
| Note Base | C-1 to G9 | C3 | As on Plates |

Adam wants Tune to stay as the module has it ([decisions](DECISIONS.md)).

Only on **Frings FX**:

| Knob | Range | Default | What it does |
|---|---|---|---|
| Note | C0–C5, whole steps | C2 | The pitch when no pad sets it |
| Fine | ±100 ct | 0 | Fine tuning |
| Input Gain | ±24 dB | 0 dB | Level into the resonator, cut at full scale as on the module |
| Dry/Wet | 0–100 % | 100 % | Your sound against the resonator |
| Strum | Onset, Clock, Off | Onset | What moves on to the next string: hits in your sound, Strum Rate, or only notes |
| Strum Rate | as a jack's Rate | 1/4 | Speed of Strum's Clock |
| Pitch Hold | Off, On | On | Keep a pad's pitch after you let go, or go back to Note |

At Polyphony 1 there is no next string, so Strum doesn't change the sound itself. A strum still starts the ADSR source and restarts Random Mod and LFOs set to Note.

With Pitch Hold on, Note only applies until the first pad arrives, and again after a reset. Turning Pitch Hold on later brings back the last pad's pitch, even one played while it was off. Projects saved before Pitch Hold existed open with it on.

The knobs not listed here are covered under Jacks, Envelopes, Outputs, Random Mod and Clip.

## Pads, velocity, pressure, bend and strip

**Plates**
- A new note takes the voice already on that pitch, then a silent one, then the one released longest ago, then the oldest.
- **Mono** starts every note again; **Legato** only changes pitch while another key is held. In both, letting go returns to a key still held, without a new hit.
- **Velocity** sets loudness and brightness. At 0 %, every note plays at full level.

**Frings**
- Each note strikes the next string. Notes played together all strike, with no added gap (Adam's call).
- A chord bigger than Polyphony keeps only its last notes: at the default 2, a triad sounds two.
- Letting go does nothing. Strings ring for as long as Damping says.
- **Velocity** does nothing on the Peace models with Vel Target on Strike.

**Frings FX** (if notes reach an effect)
- A note sets the pitch and adds a strum, whatever Strum is set to. Velocity, pressure and the strip do nothing until you patch them.

| Control | Plates | Frings | Frings FX |
|---|---|---|---|
| Pressure | adds to Timbre | adds to Damping | nothing |
| Bend | pitch | pitch | pitch |
| Touch strip | adds to Morph; on chord engines, steps up the chords | adds to Position; on Sym Chord and Peace, steps up the chords | nothing |

Picking Strip, Bend or Pressure as the source of any jack switches off its job in this table. Velocity keeps its job when patched.

**Not known on the Maschine+ yet:** whether notes and the strip reach an effect, whether pads send pressure per note, and whether bend, strip and pressure arrive as expected. The tests are in [INSTALL.md](../INSTALL.md).

## Jacks

Each input that takes a cable on the module has a jack here, made of four knobs. One source per jack, like one cable.

- **Src:** Off, ADSR, LFO, Note, Strip, Bend, Velocity, Pressure. Frings FX adds **Follower**, the level of the incoming sound.
- **Amt:** ±100 %, default 0 %.
- **Shape** (used when Src is LFO): Sine, Triangle, Saw Up, Saw Down, Square, Random, S&H. Random glides between new values; S&H jumps.
- **Rate:** the left half is in time with the song: 8 bars, 4 bars, 2 bars, 1 bar, 1/2 dot, 1/2, 1/2 trip, 1/4 dot, 1/4, 1/4 trip, 1/8 dot, 1/8, 1/8 trip, 1/16 dot, 1/16, 1/16 trip, 1/32. The right half is free, 0.02–20 Hz. Default 1 bar.

**LFO Phase** (one per plug-in): **Free** (default) lets the LFOs run on. **Note** restarts them on every note, per voice on Plates, or on every strum on Frings and Frings FX.

Timed rates follow the song position. They keep running when the song is stopped, and use 120 BPM if no tempo arrives.

**On Plates, Timbre, Morph and FM start at Env instead of Off.** Env means nothing is plugged in, so the internal envelope moves them through Timbre Env, Morph Env and Pitch Env. Any other source replaces the envelope, even at Amt 0 %, and that Env knob then reads "patched". This is the module's own rule. Everywhere else a jack adds to its knob.

| Jack | At Amt 100 % |
|---|---|
| Plates Timbre, Morph, Harmonics | the full knob range, up or down |
| Plates FM | ±24 semitones |
| Plates Model | ±12 engines, stopping at the ends of the list. Read when a note starts, or all the time in Drone |
| Plates Level | the source sweeps the volume from nothing to full |
| Frings Structure, Brightness, Damping, Position | the full knob range, up or down |
| Frings FM | ±24 semitones |

Pressure does nothing on the Model jack, because a note's pressure is 0 when it starts.

**Amt isn't even on every jack.** At 50 %, Plates Timbre, Morph and FM move about 24 % of the full amount, and Frings FM about 6 %. The rest move half. The modules' curves are the reason, and they make small amounts fine enough for vibrato.

**Level is for tremolo.** It only works while a note sounds, and velocity still sets the level. In Ping it sets how hard each hit is. For a hard chop, keep Decay low.

**Note** gives each pad its own value, like a fixed voltage per step:
- Most inputs: pads 1–16 spread evenly from 0 to Amt.
- Plates Model, Harmonics on the chord and 6-Op engines, and Structure on Sym Chord and Peace: one step per pad at 100 %, one per two pads at 50 %, downwards for a negative Amt.
- FM: one semitone per pad at 100 %.
- Frings FX counts from the Note knob, because it has no Note Base. It gives 0 until a pad has played and, with Pitch Hold Off, whenever no pad is held.

Use Keyboard mode with no scale: in Pad mode every pad sends the same note, and a scale skips values.

*A drum kit from one Plates:* Engine Kick, Model Src Note, Model Amt 100 %, Key/Fixed on a note. Pad 1 plays Kick, pad 2 Snare, pad 3 Hi-Hat, and each keeps ringing as itself.

## Envelopes

| Knob | Range | Default |
|---|---|---|
| Env Attack | 0.5 ms–10 s | 2 ms |
| Env Decay | 5 ms–10 s | 200 ms |
| Env Sus | 0–100 % | 70 % |
| Env Rel | 5 ms–10 s | 300 ms |

- **Plates** has one per voice. It shapes the sound in Play Mode ADSR, and can be patched in any mode. The LPG can't close faster than Decay, so for a short Env Rel turn Decay down too.
- **Frings** shares one, only as a jack source. It starts on each note and releases when the last key is let go.
- **Frings FX** does the same with notes. With no key held, each strum runs attack, decay and release, skipping sustain.

Plates also has the module's internal envelope, set by Decay, which feeds Timbre Env, Morph Env and Pitch Env.

## Chords

**Plates: 17 chords**, on Chords, StringMach and Chiptune: Octave · Fifth · Minor · Minor 7 · Minor 9 · Minor 11 · Major · Major 7 · Major 9 · Sus4 · 6/9 · Major 6 · Spread M7 · Dom 7 · Dom 7 b9 · Half Dim · Dim 7

**Frings: 11 chords**, on Sym Chord and Peace: OCT · 5 · sus4 · m · m7 · m9 · m11 · 69 · M9 · M7 · M

Harmonics (Structure on Frings) sets the home chord. The strip moves up the list from there and stops at the end, and the jack adds on top.

- **Plates** takes the chord when a note starts, so ringing notes keep theirs. In Drone and Legato it changes at once.
- **Peace** takes it at each strum. **Sym Chord** changes at once and retunes, as on the module.

## Outputs

Each module has two outputs that are different sounds, not a stereo pair. Two knobs on the last page combine them.

| Knob | Range | Plates default | Frings and Frings FX default |
|---|---|---|---|
| Out > Aux (Plates), Odd > Even (Frings) | 0 % first output only, 100 % second only | 0 % | 50 % |
| Spread | −100 % to +100 % | 0 % | +100 % |

- **Spread:** + puts the first output left and the second right, 0 % puts the same blend in both, − swaps the sides. With only one output heard it has nothing to spread.
- **At the defaults** Plates plays OUT in mono, and Frings plays ODD left and EVEN right.
- **Level matching is automatic.** Two different sounds can partly cancel when blended, so a blend that comes out quieter is turned up to match. There is no limit on peaks, so it can go over full scale: turn it down, or use Clip on Frings. That's Adam's call.
- **Frings FX:** both knobs act on the resonator only. Your dry sound keeps its own stereo.

## Random Mod

Slow or stepped random movement on top of the knobs. It never repeats, and starts differently on every load. It doesn't count as patching, so Timbre Env keeps working.

| Knob | Range | Default |
|---|---|---|
| Random Mod | 0–100 % | 0 % (off) |
| Rnd Clock | Tempo, Free, Note | Tempo |
| Rnd Div (for Tempo) | the 17 divisions listed under Jacks | 1 bar |
| Rnd Rate (for Free and Note) | 0.02–20 Hz | 0.50 Hz |
| Rnd Steps | Smooth to Steps | 20 % |

At 100 % it moves Plates' Timbre and Morph by up to 30 %, separately for each voice. On Frings and Frings FX it moves Position by up to 25 % and Brightness by up to 15 %.

**Note** picks a new value on each note (or strum), then carries on at Rnd Rate.

## Clip

Frings and Frings FX only. **On** (default) cuts anything over full scale, as the module does. **Off** lets it through. On Frings FX it acts on the resonator, not your dry sound.

Plates has no Clip. Its voices are turned down so that eight can't go over by themselves; only a level-matched blend of several loud voices can.

## What saves

Every knob saves with the project. These don't: ringing sound, held notes, bend, strip and pressure positions, the random sequence, and the pitch Pitch Hold is holding. After reopening, Frings FX uses Note until a new pad.

Projects saved before the plug-ins were renamed (as Plaits, Rings and Rings FX) don't load.

## Where they differ from the modules

| Difference | Why |
|---|---|
| Every patchable input has its own source, amount and LFO | There are no cables on the Maschine+ |
| Trigger and pitch have no jack | The pads do that |
| A built-in ADSR | There's nothing to patch one in from |
| Key/Fixed and the Note source | One pitch with a different sound per pad, as with a sequencer on the rack |
| Plates has up to 8 voices, Glide and a Velocity amount | It's played from pads |
| Plates always uses the 17-chord set | The module's own 11 are all in it |
| Frings' Peace models are in the Model list | On the module they're hidden |
| Frings notes played together all strike | The module ignores a strum that comes too soon after another |
| Clip can be turned off | Adam wanted the choice |
| Out > Aux, Odd > Even, Spread and level matching | Two mono outputs have to fit one stereo pair |
| Frings FX has Strum and Pitch Hold | They replace plugging in or pulling out a cable |
| Random Mod | Our addition |
| No loading your own sound banks into Plates | Adam said no |

## Open choices

Adam hasn't confirmed these. They work as described above.

**How something sounds**
- Chiptune never stopping, and Speech being only a click, at their defaults.
- Sounds that die away in Drone: patches 17, 26, 27, 28 and 32 of 6-Op FM 2 (the default Harmonics lands on 17), and Speech with Morph at 100 %.
- Plates' level: one voice peaks at −18 dBFS at most, which is quiet.
- Velocity doing nothing on Peace with Vel Target on Strike.
- The feel of the controls: the Velocity curve, Glide taking the same time for any interval, the envelope curves, the strength of Strike, and C4 as Frings' reference string.

**Names and setup**
- Tune means two things: it transposes on Plates, but moves the reference string on Frings.
- Frings FX is filed under `Fx|Modulation`. Filter or Reverb might fit better.
- The plug-in IDs and knob IDs aren't frozen. They should be before anyone else gets the plug-ins.
- Note Base's default of C3 is a guess until we know what pad 1 sends.

## Details for whoever changes the code

Plates is in `plugins/plugins/pvoice/`, Frings and Frings FX in `plugins/plugins/resonator/`. What they share is in `plugins/core/engine/`. The exported knob tables are in `plugins/tests/param_tables/`.

**IDs and saving**
- A knob's ID never changes. Add new ones at the end; page order (`displayOrder`) is separate.
- Lists (Engine, Model, Play Mode and so on) save by a stable ID, so they can be reordered.
- A save that lacks a knob loads it at its default. New knobs must default to the old sound.
- Saved settings start with a tag, `PLTS`, `FRNG` or `FRFX`, and format version 2. Plates still converts version 1 chord settings to the chord of the same name.

**Text on the display**
- Harmonics shows the patch name on 6-Op FM and the chord name on chord engines. Structure shows the chord name on Peace and on Sym Chord at Polyphony 1–2, a ratio such as "x2.00" on FM Voice, and % otherwise. At Polyphony 3–4, Sym Chord's intervals have no names in the source.
- These show the knob's own value, not what the strip or a jack adds.
- Timbre Env and Morph Env read "off" in Drone. Pitch Env doesn't, though it is off too.
- Rnd Steps reads "Smooth" at 0 % and "Steps" at 100 %. Knobs that go both ways show a sign. MIDI note 60 is C4.
- It isn't known whether the Maschine+ redraws a text when a different knob changes it.

**Timing**
- The engines run at 48 kHz and are converted to the host's rate. Control values update once per block: 12 samples on Plates, 24 on Frings. Knobs are smoothed like the module's pots.
- Chord steps read the strip's latest value, unsmoothed, so a note played with a strip move gets the new chord. A knob change that arrives with a note applies before it.
- A reset clears all sound, notes and held pitch. If the Maschine+ resets on PLAY or STOP, tails will be cut; that's untested.

**Plates**
- LEVEL (the module's loudness input) = (1 − Velocity) + Velocity × note velocity. Ping sends it as a 2 ms pulse; Gate while held; ADSR multiplies it by the envelope. In Ping at Velocity 0 %, LEVEL is unpatched, which is the module's own ping. In Drone it scales the 5 ms fade.
- The trigger stays patched in Ping, Gate and ADSR, so the internal envelope works there.
- **Level jack:** any source counts as a cable in LEVEL. Gain = 1 − |Amt| × (1 − u), where u is the source from 0 to 1. LFO and Bend are rescaled to fit, and a negative Amt flips u. In Drone, LEVEL is 1 × gain, which turns the LPG on. So in Drone, and in Ping at Velocity 0 %, picking a source changes the sound even at Amt 0 %.
- **Amt curve** for Timbre, Morph and FM: a × max(|a| − 0.05, 0.05) × 1.05. Sources are divided by 0.9975, so 100 % is exact.
- **Two engines use the Env knobs differently.** On Chiptune, Timbre Env sets the engine's own envelope, so patching Timbre removes the decay. On Speech's word banks, Pitch Env sets the intonation and Morph Env the speed.
- Strip chords = floor(strip × 17). Glide is linear in semitones and never starts from silence. A legato note takes the new velocity.
- Pressure is the larger of per-note and channel pressure. On Frings it is the largest of all held notes.
- Each voice is scaled by 1/8, whatever Voices is set to. At host rates other than 48 kHz, conversion can still push peaks over full scale.
- Pitch is corrected for Plaits' true rate of 47,872 Hz.
- The 17 chords come from building with `JON_CHORDS`.

**Frings and Frings FX**
- Frings plays as if pitch and strum were patched: the reference is C4 + Tune in whole semitones, and the played note is always the MIDI note. In Sym Chord the chord is built on the played note.
- **Strike** is a one-sample click of Velocity × velocity × 20. It is skipped on Peace, which would pass it straight to the output. **Bright** adds Velocity × velocity to Brightness until the next strum.
- **Notes played together** start 9 samples (0.19 ms) apart, the closest the module's code allows. On Modal and Sympathet this makes their levels uneven, by up to about 8 dB. A 3 ms gap would even them out (`RESONATOR_CHORD_SPACING=144`), but Adam doesn't want one.
- In the block where a note strikes, the jacks read that note's pitch and velocity, not the last one's. In a chord they share one value.
- **FM Amt** is Amt⁴ with its sign: 10 % is 0.24 ct, 30 % is 19 ct, 50 % is 1.5 st. Other jacks are linear. Strip chords = floor(strip × 11), and each chord is 0.1 of Structure.
- **Frings FX input:** summed to mono, gain, cut at ±1, then the module's noise gate. The cut matters: without it, hot input on FM Voice turns into invalid numbers and the sound dies. As a backstop, any block with an invalid number plays as silence and resets the engine.
- Follower reads the input before Input Gain, with a 5 ms rise and 150 ms fall; 0 dBFS is 1.
- The module's minimum gap between strums still applies to Onset (40 ms) and Clock (10 ms), but not to notes.
- The dry sound is delayed to line up with the resonator (24 samples at 48 kHz, 110 at 44.1 kHz). Dry/Wet is a straight crossfade, smoothed over 10 ms.
- **Order at the end:** Clip, a 10 Hz filter that removes DC (a constant offset), Odd > Even and Spread, Clip again, then Dry/Wet.
- String at Structure 40 % sounds about 1.4 semitones sharp. That's the module, not a bug.

**Envelopes and random**
- Attack is a straight line from the current level. Decay and release are exponential and get 99 % of the way in the set time.
- The Random Mod knob is squared, so 50 % gives a quarter of the depth. Values are the average of two random draws, shaped by the smoothing code from Mutable's Marbles.
- The Random shape is the same thing at Rnd Steps 20 %. On Plates each voice gets its own random values.
- Starting the song, or jumping to another place in it, gives a new value.

**Outputs** (`plugins/core/engine/OutputPair.h`)
- With a = A > B (0–1), s = Spread (−1 to 1) and q = min(a, 1 − a):
  left = (1 − a)·A + a·B + s·q·(A − B), and right = (1 − a)·A + a·B − s·q·(A − B).
- **Level matching**, per side: boost = √((gA·PA + gB·PB) ÷ blend power), where g is each output's gain and P its power averaged over 100 ms. It rises over 100 ms and falls over 20 ms, or takes 10 ms both ways for the first 100 ms of sound after a reset. It is never below 1 or above +12 dB, and holds through silence.
- A side that carries one output gets no boost. At the defaults the outputs pass through untouched, and changes must keep that bit for bit.
- Frings adds ODD and EVEN as they come out. Flipping EVEN was measured, and loses more of the sound overall.
