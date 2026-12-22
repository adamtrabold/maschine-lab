# Clouds: jam

One turn at a time. End each turn with `NEXT: <role> — <why>`.

## Product designer (systems focus) — turn 1

### Jobs (written from the owner's words only, before opening any spec)

"Another module — mutable instruments' clouds", in the maschine-lab line.

1. **Put a sound I already have into the cloud.** Take something playing on the Maschine+ and turn it into texture. *(From his words: that is what Clouds is.)*
2. **Catch a moment and hold it.** Hear something good go by, freeze it, and stay inside it. *(Inferred.)*
3. **Play the caught thing.** Pitch it, move through it and strike it from pads or a pattern, in key and in time. *(Inferred: Maschine is a playing surface.)*
4. **Shape it by ear with my hands on eight knobs,** without having to know which mode I'm in to know what a knob does. *(Inferred.)*
5. **Set how much of it I hear against the original,** and get back to dry. *(Inferred.)*
6. **Let it move by itself,** so a held sound doesn't go stale. *(Inferred from how modules get used in a rack.)*
7. **Come back tomorrow to the same sound.** Reopen a project and know what will be there and what won't. *(Inferred: a captured buffer isn't a knob value.)*
8. **Know what the module is doing with no screen of its own.** Is it frozen? Is anything coming in? *(Inferred.)*
9. **Find out in the browser whether I like it,** before putting it on the device. *(Inferred from the project's playground.)*
10. **Recognise it as Clouds,** and as a sibling of the modules already made. *(From "following the principles" and "clouds".)*

**Added after reading the specs** (so kept apart from the list above):

11. **Use it even if pads don't reach an effect.** *(Inferred: whether an insert effect gets MIDI is still device test 3 in `params-spec.md`.)*
12. **Patch movement into its inputs,** the way Plaits and Rings already allow. *(From his 2026-12-18 words: "each input should have its own lfo".)*

### What the code says that changes the design

Paths are inside `plugins/third_party/eurorack/clouds/`. Memory lengths are my arithmetic from the firmware's buffer sizes.

| Finding | Where | What it means here |
|---|---|---|
| The memory is short: about **1.0 s** in the best quality (16-bit stereo), 1.9 s in 16-bit mono, 4.1 s in 8-bit stereo, 7.4 s in 8-bit mono. | `clouds.cc:51-52`, `dsp/granular_processor.cc:391-442` | At 120 BPM the best quality can't hold a bar (2 s). To a player, quality is really "how long is the memory". |
| Changing quality, or moving into or out of Spectral, **wipes the memory and unfreezes**. Moving among the other three modes keeps both. | `dsp/granular_processor.cc:370-451`, `dsp/granular_processor.h:130-138` | One wrong turn loses the caught sound. Neither knob should be a modulation target, and we need an answer for the loss. |
| In Granular, pitch is fixed **per grain, when the grain starts**. | `dsp/granular_sample_player.h:187-190, 225-234` | Feeding a different held note to each new grain should give **chords from one Clouds**, which one V/OCT cable can't hold. Untested. |
| The trigger does something else in each mode. Granular: seeds one grain. Stretch: jumps to the oldest sound, then travels back to Position over about the time between the last two triggers. Loop: restarts the loop, and two triggers set its length. Spectral: nothing. | `dsp/granular_sample_player.h:90-96`, `dsp/wsola_sample_player.h:89-101`, `dsp/looping_sample_player.h:76-88` | "Trigger" is a poor name for a player. A clock into it is worth a lot in Stretch and Loop. |
| Spectral ignores the trigger but glitches for **as long as the gate is high**, with one of four glitches picked at random. | `dsp/pvoc/frame_transformation.cc:76-102, 153-207` | Holding a pad is the natural glitch control. |
| Density and Texture change meaning by mode. Density: grain rate, diffusion, or spectral refresh. Texture: grain shape, filter, or spectral quantising. | `dsp/granular_processor.cc:96-107, 134-143, 215-257` | Job 4 is the hard one. Fixed names can't be fully honest in all four modes. |
| Freezing fades feedback out and turns its amount into extra reverb. | `dsp/granular_processor.cc:190-202, 262-265` | A frozen sound changes character by itself. |
| The module can store its memory in **four slots**, and loading one comes back frozen. | `ui.cc:276-308`, `settings.h:68-83`, `dsp/granular_processor.cc:289-368` | "Keep this catch" is a real Clouds function. Our saves hold knob values only, so it's new work. |
| The CV inputs are Position, Density, Size, V/OCT, Blend and Texture, plus the Freeze and Trig gates. Blend's CV goes to whichever Blend setting is selected. | `drivers/adc.h:36-47`, `cv_scaler.cc:84-91, 196-210` | Five candidate jacks, plus two gates that could each take a clock. |

### Outputs: is Clouds a "two different outputs" module? No.

Checked against the owner's 2026-12-21 rule (`docs/STANDARDS.md` §4, `plugins/STRUCTURE.md` "Patterns"). The outputs are a stereo pair in every mode and quality, so **no A > B knob, no output Spread and no `OutputPair.h` hook**.

| Case | What happens to left and right | Where |
|---|---|---|
| In and out, every case | Left dry goes to left out, right to right. The reverb sums both sides and returns a different tail to each, like any stereo reverb. | `dsp/frame.h:39`, `dsp/granular_processor.cc:279-285`, `dsp/fx/reverb.h:96-133` |
| Granular, stereo | Each side is read from its own memory. Random panning moves part of one side into the other. | `dsp/grain.h:164-168`, `dsp/granular_sample_player.h:191-204` |
| Stretch and Loop, stereo | Left from the left memory, right from the right. | `dsp/window.h:90-98`, `dsp/looping_sample_player.h:102-110, 154-162` |
| Spectral, stereo | One vocoder per side. Each picks its own random glitch, so the sides can differ while glitching, but neither is a separate "kind" of output. | `dsp/pvoc/phase_vocoder.cc:91-98`, `dsp/pvoc/frame_transformation.cc:98-102` |
| Mono qualities, every mode | The input is summed first. Granular pans the one signal; Stretch, Loop and Spectral send the same signal to both sides, before diffusion and reverb. | `dsp/granular_processor.cc:181-186, 146-150`, `dsp/grain.h:161-163`, `dsp/window.h:91-93`, `dsp/looping_sample_player.h:103-105, 155-157` |
| 8-bit qualities | The down and up converters keep the sides apart. | `dsp/sample_rate_converter.h:69-79` |

**The name clash.** The module has its own "stereo spread": how far each grain is thrown at random across left and right. It's read only by Granular (`dsp/granular_sample_player.h:191`; I found no other reader in `dsp/`), so it's a dead knob in the other three modes. The owner's Spread is a different control, so this one shouldn't use the word. My proposal is **Scatter**; **Grain Pan** is the plainer alternative, and says which mode it belongs to.

### The draw

Run with Python's `secrets`, from lists I wrote first: strategy 5 of 12, **"Remove specifics and convert to ambiguities"**; field 4 of 16, **tide tables**; second field 11 of 16, **well digging**; constraint 7 of 8, **every action must be undoable**.

### Directions

**0. The module, unfolded.** An effect with the panel laid out on knobs, Blend split into four, Freeze as an on/off knob. It's the first idea anyone would have, so I'm setting it aside. It stays as the yardstick: anything below has to beat it.

**1. Tide** (from tide tables). A tide table tells you when the water comes in and when it holds. Freeze stops being a button and becomes a rhythm: let sound in for a beat, hold it for three, in time with the song. One control runs from always open, through divisions, to held.
- Works with no pads at all, so it survives device test 3 going badly.
- Moves by itself.
- Risk: grabbing one exact moment still needs a plain Hold.

**2. Well** (from well digging). Sixteen pads are sixteen depths into the memory. Pad 1 is just now, pad 16 is the oldest sound left. Holding a pad stops the memory and plays from that depth; letting go lets sound in again.
- Pads give *when*, not pitch.
- Our Note source already spreads 16 pads over 0 to 100 %, so Position gets this almost free.
- Risk: it's nothing if MIDI doesn't reach the effect.

**3. Choir** (from the per-grain pitch finding). Hold a chord, and each new grain takes the next held note. A drum hit or one vocal vowel becomes a playable chord.
- It turns Clouds into something you play in key.
- Risk: Granular only. The other modes have one pitch at a time, so they'd take the last note. It needs MIDI too.

**4. Shelf** (from "every action must be undoable"). The thing you work with is the *catch*, not the knobs. Every freeze goes on a four-place shelf, like the module's four slots. One knob goes back to an earlier catch, or to Live. The next freeze doesn't destroy the last one, and the shelf saves with the project.
- The only direction that fully answers job 7.
- Risk: the most new engineering, and a much bigger saved project.

**5. Far** (from "convert to ambiguities"). One knob from *here* to *far away* that moves mix, scatter, feedback and reverb along a designed path. The four separate knobs sit on a later page. The module's single Blend knob sets these one at a time; this moves them together.
- One knob to perform with.
- Risk: the path is a matter of taste and has to be tuned by ear, by him.

**6. Its own rain** (inversion: no input). An instrument with a small sound source inside, so pads alone make clouds.
- Never needs routing.
- Risk: it drifts from what Clouds is, and it runs a second engine. It's here to test whether "effect" is an assumption.

### Where I lean

An **effect**, because putting a sound through it is what Clouds does. **Tide** is the spine because it works whatever the device test says. **Well** and **Choir** are two answers to the same question, what a pad means, so a concept should pick one as its default. **Shelf** goes in if saving the memory is feasible. **Far** is a page-1 idea that could sit on any of them. I'd drop 6 unless the owner wants to play Clouds with nothing feeding it.

**Page 1, a first position to argue with:** the hold control, Position, Size, Pitch, Density, Texture, Mix or Far, and Mode. Quality goes on a later page under a name about memory length.

### For the visual designer

- The memory is the picture: a short strip of sound filling up, stopping, and being read from. What does the player see on a tide, or when a pad reaches down to a depth?
- How do Density and Texture show that they mean something else in each mode, without a manual?
- The playground needs something to feed it. Our own Plaits and Rings playing into it is my first thought. Is there a better one?

### Needed from feasibility

1. CPU per mode on the Atom, with Spectral's peaks and not only its average.
2. Running at 32 kHz: `plugins/core/engine/RateAdapter.h:36` is fixed at 48 kHz. What delay does conversion add, and what is Spectral's own?
3. The module's own mix would pass the dry sound through 32 kHz and lose the top end. Can we run the module fully wet and mix outside it with `DryWetMix.h`? That one is a linear crossfade; the module uses its own fade tables (`dsp/granular_processor.cc:274-285`).
4. Can the memory be copied out and back during playback without a gap, and can our saved state carry roughly 120 to 130 KB per catch?
5. Can pitch change every 32-sample block without side effects (Choir)?
6. How loud are the modes, qualities and mix positions against each other? The owner's level matching is about blending two outputs. Whether he wants it for dry/wet too isn't stated, so it becomes a question for him if the measurements show a dip.

NEXT: product designer (visual focus) — the memory strip and the hold gesture decide which of Tide, Well and Shelf a player can grasp, and that should be tested before I structure anything further.
