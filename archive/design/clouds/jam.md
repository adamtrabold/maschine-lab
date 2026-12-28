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

## Product designer (visual focus) — turn 2

The owner, asked how he wants to use Clouds, replied: "Does it come with a sound source?" It doesn't, and he hasn't decided. So the effect is the main case below.

Sketches of the ideas marked *(sketch N)*: `notes/visual-strip-sketches.svg`. Line drawings only, not a proposed look.

### The draw

Run with Python's `secrets`, from lists I wrote first: strategy 7 of 12, **"Work at a different speed"**; field 4 of 16, **birdwatching**; second field 3 of 16, **darkroom printing**; constraint 5 of 8, **one finger only**.

### Your question: can the strip and the hold gesture make Tide, Well and Shelf graspable?

In the browser, yes for all three. On the device nobody sees the strip, so each has to be graspable by ear or by finger. They come out differently:

| | By ear, no picture | Verdict |
|---|---|---|
| **Tide** | Yes, if the door opens on the beat. You hear the bar change. | Keep. Needs the two fixes below. |
| **Well** | Not as written. | Reshape into Contact sheet, below. |
| **Shelf** | Only if you put things there yourself. | Shrink: keeping is a deliberate act. |

**The picture** *(sketches 1, 2)*. A strip with *now* at the right and *oldest* at the left, and a door at the *now* end. Open: sound enters and the strip slides. Held: the door is a thick bar and the strip stands still. **Still means held** is the whole lesson. The door and a word say it too, so it works with reduced motion. The green lamp stays for "note held", as the site's rule says.

### Tide: keep, with two things to fix

- **It holds a patchwork, not one catch** *(sketch 3)*. At 120 BPM one beat is 0.5 s and the best quality remembers about 1.0 s, so half of what's held is from the time before. I like that: old and new lie side by side with a seam. But Position decides which one you hear, so Tide should start near *now* or it will sound late.
- **The freeze's own reverb is slower than the beat.** The fade between feedback and added reverb moves 0.0005 per 32-sample block (`dsp/granular_processor.cc:190`), a time constant of about 2 s at 32 kHz. On a fast tide it never settles, so with Feedback up the reverb will swell and sink. That may be lovely or seasick; someone has to listen.

### Well becomes Contact sheet *(sketch 5)*

Two problems with sixteen even depths:
- At best quality they're about 60 ms apart, so neighbouring pads will sound nearly alike.
- Letting go lets sound in again, so the memory has changed before the next pad. You can't play a phrase from one catch.

The darkroom answer is a contact sheet: every frame of the roll, small, side by side.
- **Each pad is one sixteenth note of the memory.** Pad 1 is just now, pad 16 is a bar ago. That's the step grid a Maschine player already has in their hands.
- **The first pad shuts the door. It opens again on the next bar line after the last pad is let go,** so a phrase stays on one catch.
- **In the browser each pad draws its own slice of sound.** The pads become the picture.
- Cost: 16 sixteenths at 120 BPM is 2 s. That needs the 4.1 s memory (8-bit stereo). Best quality reaches about 8 pads, 16-bit mono about 15. Pads past the end should be blank in the browser and repeat the oldest slice on the device.
- It's still nothing if MIDI doesn't reach the effect.

### Shelf: smaller

If every freeze is shelved, Tide fills four places in four bars and nobody knows what's on them. Instead: **Keep** puts the current catch on the shelf, and a knob reads `Live`, `1`, `2`, `3`, `4`, or `2 empty`. Separately, one step **Back** undoes the last hold. Back is the part you want in the moment; the shelf is for tomorrow.

### New directions

**7. Answer** (birdwatching: you only hear birds once you stop moving) *(sketch 4)*. While you play, it listens and stays quiet. When you stop, it shuts the door and speaks from what you just played. Come back in and it hushes.
- The hold gesture is *not playing*. No pads, no button, no MIDI.
- It solves "what is it doing?" without a screen: you're playing, so it's listening.
- Unlike Tide, it follows the player and not the clock.
- Risks: a part with no gaps never triggers it; it needs a level threshold; and it notices the gap a moment late, so it must read from just before the silence.

**8. Reach** (one finger) *(sketch 6)*. Holding and going back are one movement. The far right of the touch strip is Live. Anywhere else holds the sound, and further left goes further back. Slide home to let sound in.
- The strip under the finger *is* the memory strip in the browser. It's the closest the device gets to a picture.
- It needs no "finger lifted" message, only a position. As a knob, it needs no MIDI at all.
- Cost: you lose Position while sound is still coming in, which is Loop mode's delay time. So it's a gesture on top of Hold and Position, not a replacement.
- Unknown: whether the strip (CC1) reaches an insert effect. Same risk as device test 3.

**9. Develop** (darkroom, and "work at a different speed"). A caught sound comes up slowly, like a print in the tray, but in reverse: at first you recognise it, then over 1, 4 or 8 bars it dissolves. One knob sets how long.
- This is **Far** with time in it, and I'd fold Far into it: turn by hand, or let it travel after each catch.
- It gives a held sound somewhere to go, not just a wobble.

**10. Test strip** (darkroom: one print, exposed in steps to find the right one). Hold a catch, then run a finger over the pads: the same sound at sixteen settings of one knob. Our Note source already does this on any jack, so it's a preset and a browser demo, not a new feature.

### One hold, four ways to work it

Tide, Answer and a plain hold aren't three modules. They're one question: **who shuts the door?** `Hand`, `Clock`, `Gap`, plus `Hit` (a loud sound comes in, and the door shuts behind it). One knob, with the division or threshold next to it. That's my strongest structural suggestion, and yours to break.

### Playing with no picture

- **Hold shouldn't catch silence.** If nothing has come in, it should wait and read `Waiting`. Otherwise the first thing a new player does is freeze nothing and think it's broken.
- **Density has a dead spot in the middle.** In Granular, 47 to 53 % sets the overlap to zero, so no grains start on their own (`dsp/granular_processor.cc:97-104`). A 50 % default would sound broken. Start elsewhere.
- **Let the value carry the honesty, not the name.** Density and Texture keep their names, so the hand learns where they are. The value says what they do in this mode:

| | Granular | Stretch, Loop | Spectral |
|---|---|---|---|
| **Density** | `Even 30%` · `Pads only` · `Random 30%` | `Smear 30%` | `Refresh 30%` |
| **Texture** | `Hard` to `Soft`, then `Smear 30%` | `Dark 30%` · `Open` · `Thin 30%` | `Coarse 30%` (placeholder) |

A knob's text can always be right while you turn it. Whether it also updates when *Mode* changes is device test 4. If it doesn't, the text is stale until touched, which is survivable. `Pads only` must change if pads don't reach the effect.

### In the browser

- **What feeds it:** the page already has Drum loop, Plaits, Microphone and Samples for Rings FX. Reuse them. I'd add one default: a loop of **four sounds nobody could mix up**, played by our own Plaits. When you reach back, you can say "that's the bell", which proves the depth worked.
- **Density and Texture, shown:** in Granular, marks under the strip show where each grain reads: how many is Density, their edges are Texture, their length is Size. Stretch shows one window moving, Loop shows brackets, Spectral shows a held spectrum and not a strip. Changing mode changes the *kind* of drawing. This needs the engine to report grains to the page without touching upstream code; a question for the engineer.
- **The wipe, shown before it happens:** on the quality knob, and on moves into or out of Spectral, the strip empties. Say so next to the knob.

### Dropped or parked

- **0, unfolded:** agreed, yardstick only.
- **2, Well as sixteen even depths:** dropped for Contact sheet.
- **4, Shelf that fills itself:** dropped for Keep and Back.
- **5, Far on its own:** folded into Develop.
- **3, Choir:** kept, not as the default. It's the one that plays in key, but it's Granular only and needs MIDI. A good second meaning for the pads.
- **6, Its own rain:** open, not dropped, because the owner asked about a sound source. **It would add something the module doesn't have.** Clouds only processes incoming sound. Plaits feeding Clouds may give him the same thing with nothing invented.

### Where I lean

**Who shuts the door** as the spine, with **Answer** as the surprise and **Clock** as the safe one. **Contact sheet** for pads. **Develop** as the one performing knob. All but Contact sheet work with no MIDI.

### Added for feasibility

7. Can we detect a gap or a hit in the input cheaply, and how late?
8. Can the page learn where grains read, without changing upstream code?
9. How does the freeze reverb behave with the door opening every beat?

NEXT: design director — there are now two spines to choose between (the clock shuts the door, or the player does) and two meanings for pads (when, or pitch). That's a steering call, and the systems designer should structure whichever survives.


## Design director — turn 3

Steering, not scoring. Nothing here is a final choice.

### What I'm steering by (his words, `design/owner.md`)

| He said | So here |
|---|---|
| "each input should have its own lfo"; "these modules are patchable into any modifier" | He thinks in cables. A new behaviour should be a patch first, a feature second. |
| "just do it like the actual module does whatever that is" | Ties go to the module. |
| "i just want to know what the word means" | Plain names. Our metaphors stay in this file. |
| "Make the a b decision a knob choice" | Real either/ors become a setting with a good default. |
| "i dont want it predictable" | Unruly is welcome where he turned it up himself. |
| "oh i like 3 with a control for how pitch could be fixed or the key" | He has already met "pads mean pitch or something else", and solved it. |
| "Does it come with a sound source?" / "It doesn't self oscillate?" | He may want Clouds to make sound itself. That's my inference, not a decision. |

### The draw

Python's `secrets`, lists written first: strategy 9 of 12, **"Remove specifics and convert to ambiguities"** (turn 1 drew it too); field 14 of 16, **letterpress**; second field 15 of 16, **beekeeping**; twist 3 of 8, **the first ten seconds decide**.

- *Letterpress* gave me a catch that prints fainter each time until it's re-inked. Thrown away: it's a sampler with a gimmick, and Clouds doesn't do it.
- *Beekeeping* gave me direction 11.
- *Ten seconds* gave me a test for every concept, below.

### Who shuts the door? The player. Everyone else is a cable.

Freeze is a button **and a gate input** on the module (`drivers/gate_input.h:45`). So give it a jack, like every other input he patches:

- **Freeze**, on page 1: Off / On. The hand, and the default.
- **Freeze jack**, later page, using the four knobs he knows: Src, Amt, Shape, Rate.
  - Src LFO, Square, synced = **Tide**.
  - Src Follower (Rings FX has it) = **Hit**. Amt negative = **Answer**.
  - Shape S&H = a door nobody can predict. Nobody proposed that one, and it came free.

That's "convert to ambiguities" applied for real: three features become one input. Two things may break it. A square LFO is open half the time, so "open one, held three" needs a way to set the share. And a follower falling over 150 ms may shut the door late, on silence. If the jack can't do Answer well, Answer earns its own setting. It's the best surprise on the table; don't lose it to tidiness.

### What do pads mean? Pitch and a trigger. "When" is a patch.

- **Default: pitch plus trigger,** as in the rack and in Plaits and Rings.
- **When:** Position Src = Note, Pitch = Fixed. That's his own kick, snare, hi-hat trick from 2026-12-18, aimed at the memory. The Amt knob sets how far back pad 16 reaches.
- Keep the **contact sheet as the browser's picture** of that patch. It's the clearest drawing in the jam.
- All of it depends on MIDI reaching an effect. Page 1 has to be good with no pads.

### New direction

**11. Alive** (beekeeping: you don't play bees, you feed them and they carry on). Feedback is how Clouds makes its own sound, so treat it as a main control and not as seasoning.
- **Two ways to make sound last, and they're opposites.** Freeze: the memory stands still. Feedback: it keeps being rewritten by itself. The module makes them exclusive, because freezing fades feedback out over about 2 s. A player should feel that as *kept* against *alive*.
- **They chain.** Feed it, let it grow, freeze what it became, open it again. That's a performance on two controls.
- **It may answer the sound-source question with the real module.** Measured: after a 0.1 s quiet burst it sustains from Feedback 0.6 in Granular, 0.6–0.7 in Spectral and 0.9 in Loop. Stretch never did at the settings tested.
- **The spark.** Exact digital silence never starts it. Faint hiss, like a real input's, starts Granular and Spectral but not Loop. A short burst on a pad hit starts all three. Hiss is closer to the module; the burst is something we'd be adding, and we'd say so.
- **Risks.** It settles at −13 to −3 dBFS, which is loud, and it doesn't stop by itself. Nobody has listened to it. Whether it follows pitch is unmeasured: it may be a drone you steer, not notes you play.

### Cut, folded, kept

| Idea | Call | Why |
|---|---|---|
| 0 Unfolded | **Promoted from yardstick to base** | With his jacks on it, it's no longer the obvious answer. It's what he asked for. |
| 1 Tide | Folded into the Freeze jack | A patch, not a feature |
| 2 Well, and Contact sheet | Mechanism cut, picture kept | The Position jack does it. "Reopens on the next bar" is a hidden rule. |
| 3 Choir | Parked | Needs MIDI, works in one mode, and the module has one pitch. Comes back if `mods.md` shows players love it. |
| 4 Shelf | Cut to one question | What does a saved project do with Freeze on? Four slots wait for feasibility. |
| 5 / 9 Far and Develop | **Cut** | One knob secretly moving four others. The movement is an LFO on a jack. |
| 6 Its own rain | **Cut** | A second engine. Alive gets there with Clouds itself. |
| 7 Answer | **Kept** | The best surprise, and it needs no MIDI |
| 8 Reach | **Cut** | It takes Position away while sound is live. Strip adds to Position by default, as on Rings. |
| 10 Test strip | Already exists | A browser demo |
| Keep / Back | Parked | Good, but it's a second memory. After feasibility. |

**Names.** On the device: **Freeze**, not Hold (Rings FX already has Pitch Hold, which means something else). **Feedback**, not Alive. **Grain Pan**, not Scatter: it says what it does. Density and Texture keep their names, and the value carries the mode's meaning. I back that fully.

### Push harder

- **Ten seconds.** Load it on a drum loop and touch nothing: is it already a cloud? Turn one knob: is it obviously a different one? That's the test for the defaults, and it rules out Density at 50 %.
- **Freeze must never catch nothing.** `Waiting` is right, and it needs a rule for quiet input.
- **In the browser, show kept against alive.** A still strip is solved. What does a strip look like when it's feeding on itself, with nothing coming in at the door?

### Concepts I'd like to see, different in kind

- **A. Clouds, patchable.** The module, with a jack on every input including Freeze and Trig. The knobs are the interface.
- **B. Clouds, alive.** Feedback, Freeze and the spark come first; page 1 is built around kept and alive. Works as an effect, and could be an instrument.
- **C. Clouds, answering.** It listens to the player and speaks in the gaps. The least like the module and the most like a bandmate.

A and B may merge. Don't merge them early.

### Pass 2 must resolve

1. **Page 1, all eight,** if it's the only page that works. Which jack setups go on the fallback Patch knob?
2. **How many jacks?** Position, Size, Pitch, Density, Texture, Blend, Freeze and Trig make 32 knobs on 4 pages. Which earn it? Blend's one input serves four settings: which does ours reach?
3. **Freeze as a jack:** the threshold, the open share, and whether Answer survives a follower.
4. **How Alive starts and stops.** Hiss, burst or both? What ends it, and is the level safe on headphones?
5. **Does Alive follow pitch?** Measure it, then render short clips. This decides whether an instrument is honest.
6. **What wipes the memory** (quality, and moves into or out of Spectral), and how the player is protected from it.
7. **Freeze in a reopened project:** the sound back, or `Waiting`?
8. **`mods.md` and `feasibility.md`:** which mod ideas change A, B or C, and what the processor rules out.

### For the owner, not yet

One foundation question is his alone: **should Clouds also come as an instrument, played from the pads with nothing feeding it?** It should go to him with a clip of the self-oscillation attached, so he answers by ear. It doesn't block pass 2, since B works as an effect either way.

NEXT: product designer (systems focus) — the Freeze jack and the page-1 eight decide whether A and B are two concepts or one, and that's structure. Read `mods.md` and `feasibility.md` first if they've landed.

## Product designer (systems focus) — turn 4 (pass 2)

`feasibility.md` hadn't landed when I wrote this. Assumed until it does: one stock Clouds fits the processor, the mix can happen outside the module, and a saved project can't carry the sound memory.

### The draw

Python's `secrets`, lists written first: strategy 11 of 12, **"Once the search is in progress, something will be found"**; field 7 of 16, **lock keeping**; twist 6 of 8, **it must work with one hand**.

- *The search* became the rule for freezing nothing: Freeze starts looking, and shuts when it has something.
- *Lock keeping*: two gates, never both open. That's Answer. While you play, the way in is open and the way out is shut.
- *One hand* is the test for B below: each step a single move.

### Does Alive follow pitch? Not while it's alive. Yes once it's frozen.

Measured on unmodified stock code: best quality, density 0.8, feedback 0.95, no reverb, one setting of everything else. Code: `notes/alive-pitch.cc` and `.py`. Nobody has listened to these runs.

**Moving Pitch while it feeds itself.** The sound passes through the pitch change again on every trip, so it climbs or falls until it's hiss, rumble or gone.

| Pitch, after 30 s, fed a 220 Hz tone | Granular | Loop | Spectral |
|---|---|---|---|
| 0 | holds 220 Hz | settles near 135 Hz | holds 218 Hz |
| +7 | hiss near 15 kHz, quieter | silent | bright noise, still loud |
| −12 | silent | silent | rumble near 60 Hz |

**Growing it at Pitch 0, freezing it, then moving Pitch.** Freezing cuts the feedback, so pitch is applied once. Strongest frequency:

| | −12 | 0 | +7 | +12 |
|---|---|---|---|---|
| Granular | 105 Hz | 223 Hz | 334 Hz | 443 Hz |
| Loop | 70 Hz | 132 Hz | 198 Hz | 278 Hz |
| Spectral | 119 Hz | 229 Hz | 323 Hz | 413 Hz |

It follows, roughly. Most readings are within a semitone of the target, and Spectral at +12 is nearly 2 semitones flat. So stock Clouds with nothing feeding it is honest in this form: **alive is a drone you grow, frozen is something you play.**

### Are A and B one concept or two?

**As an effect, one.** Alive needs only Feedback on page 1 and a trace of hiss, and A has both. **As an instrument, B is its own concept,** because its flow is different. So:

- **A. Clouds, patchable** (effect). Contains Alive.
- **B. Clouds from the pads** (instrument). Goes ahead only if the owner wants one. Dropping it takes nothing away from A.
- **C. Clouds, answering** (effect).

### 1. Page 1

`Freeze · Position · Size · Pitch · Density · Texture · Feedback · Mix`

- **Mode is on page 2.** The module hides it behind a long press too (`ui.cc:248-250`), and moves into or out of Spectral wipe the memory.
- **Starting values** to tune by ear: Position 20 %, Size 50 %, Pitch 0, Density 70 %, Texture 60 %, Feedback 25 %, Mix 60 %.

**If only page 1 works,** and Macros can't reach the rest, slot 7 becomes **Patch**, and each choice is a whole setup *including the mode*: Grains · Stretch · Loop · Spectral · Bar Freeze · Pads>Pos · LFO>Pos · Alive. On the other plug-ins Patch takes slot 8; here that would cost Mix, which an effect needs more.

### 2. Jacks: all eight

| Page | |
|---|---|
| 2 | Mode · Memory · Reverb · Grain Pan · Blend To · Input · Bend · Pitch Hold |
| 3 | Env Attack · Env Decay · Env Sus · Env Rel · key/fixed pitch · Note Base · LFO Phase · one free |
| 4 | **Freeze, Trig** |
| 5 | Position, Size |
| 6 | Pitch, Density |
| 7 | Texture, Blend |
| 8 | Random Mod, as on the other plug-ins |

- **Blend To** says which setting the Blend jack reaches: Mix (default), Grain Pan, Feedback, Reverb. That's the module's own rule (`cv_scaler.cc:76, 84-91`).
- **Memory** is the quality setting, named for what a player notices, e.g. `1.0s St`, `1.9s Mono`, `4.1s LoFi`. The fourth, 7.4 s lo-fi mono, needs a short name.
- Mode and Memory get no jack, because they wipe.
- Plaits and Rings call the key/fixed knob "Pitch", which clashes with Clouds' own Pitch on page 1. One needs another name.

### 3. The Freeze jack: the clock works, Answer doesn't

**Rule:** shut when *Freeze (0 or 1) + Amt × source* is at least 0.5. The open share then needs no new knob:

| Freeze | LFO shape, Rate 1 bar, Amt 100 % | Result in 4/4 |
|---|---|---|
| On | Saw Up | **open on beat 1, held for 2 to 4** |
| Off | Saw Up | open for 1 to 3, held on beat 4 |
| On or Off | Square | half and half |

With Freeze On and Saw Up, turning Amt down from 100 % to 50 % narrows the opening from a quarter of the bar to nothing.

**A follower can't do Answer.**
- It reads 0 to 1 against full scale, so the 0.5 line sits at −6 dBFS. Much ordinary playing never reaches it.
- It's late. Falling over 150 ms, it takes about 350 ms to drop to a tenth. At best quality that's a third of the memory filled with silence.
- It can't hush the output while you play, and that's half the idea.

So Answer earns its own setting: Freeze reads `Off · On · In Gaps`. In Gaps judges quiet against how loud you've just been playing, mutes the cloud while you play, and shifts Position back past the silence it caught. **That's concept C, and it can live in A as one more step of Freeze.** C stays a separate concept only if building page 1 around listening makes something A can't be.

### 4. How Alive starts and stops

- **Starts:** always-on hiss at the last bit, about −90 dBFS, standing in for a real input's noise. It starts Granular and Spectral. Loop needs a real sound first. No burst in A.
- **Stops:** Feedback to 0. Measured time to fall 40 dB: 0.4 s Granular, 0.5 s Loop, 0.7 s Spectral.
- **Level:** don't assume it's safe. Granular held about −5 dBFS, with peaks at 0.95 of full scale. It needs a listen on headphones before anyone picks a ceiling, and the browser should start quieter.

### 6 and 7. Wiping, and reopening

- **While Freeze is on, a change that would wipe the memory waits** until you unfreeze, and the value says so, e.g. `Spectral *`. With Freeze off it happens at once, because new sound refills the memory in seconds.
- **Freeze On with nothing caught reads `Waiting`.** It listens, and shuts once the memory has filled after sound first arrives. The same rule covers a project saved with Freeze On.
- So a reopened project brings back every knob, but **not the caught sound**. If feasibility says the memory can be saved, it comes back frozen, as the module's own slots do.

### 8. The mods

| Idea | Call | Why |
|---|---|---|
| Blend split into separate knobs | **In** | Independent makers all made the same change |
| Freeze without extra reverb | **Listen first** | Only matters if Bar Freeze sounds seasick |
| Resonestor | **B's main candidate** | See below |
| Beat-Repeat, Oliverb | **Later, perhaps as their own plug-ins** | Each gives every knob another meaning, which is job 4's problem |
| Clocked delay, reverse, lopsided grains | **Out for now** | They need edited copies of the stock files |
| Choir | **Stays parked** | The research doesn't mention it |

### B: two ways to make sound from pads

Resonestor has now been run (`mods.md`, last section): silent without triggers, plays on them from exact silence, follows pitch from C4, and doesn't build up. That changes B.

| | Struck (Resonestor) | Grown (stock Clouds) |
|---|---|---|
| Flow | hit a pad, hear a note | start it, let it grow, freeze it, then play |
| Pitch | follows it | only once frozen, and roughly |
| Level | about −25 dBFS RMS, steady | about −4 to −15 dBFS, and keeps going |
| Weak at | not stock Clouds; processor cost unknown | no notes until it's frozen |

**If he wants an instrument, lead with Struck:** the first pad makes a note. Grown is a second character, and he can already do it in A by hand, so B doesn't have to carry it. Feeding Struck into A's stock Clouds is also possible with two plug-ins and nothing new built.

**Resonestor and the two-output pattern.** I read its output stage (Parasites `32fa66f`, `clouds/dsp/resonestor.h:144-152, 255-283`). My reading is that **the pattern doesn't apply**. The two voices are the same instrument taking turns: each trigger swaps them, so an A > B knob at either end would mute every other hit. The mode has its own control, running from both voices in both sides to one voice per side. At that far end left and right do carry different notes, so if B goes ahead, confirm this with the owner. If he wants the pattern, `OutputPair.h` would hook in right after this mode, with its voices held fully apart.

### Still open

- Owner: does he want an instrument?
- By ear: the starting values, Alive's level, Bar Freeze's reverb, Spectral's tuning.
- Feasibility: processor cost (Resonestor's too), delay, whether the memory can be saved.
- Device: does MIDI reach an effect, and do pages past page 1 show?

NEXT: product designer (visual focus) — A's page 1, `Waiting`, `In Gaps` and kept against alive all need to be readable, and C needs an answer to whether it's a concept or a setting. Then the director can close the jam.

## Product designer (visual focus) — turn 5 (pass 2)

**The owner decided while I was writing.** Asked whether he wants a pad-played Clouds as well as the effect: "Yes but I want both parasites and drone iptions". So it's an effect plus an instrument, and the instrument has both sounds. The Parasites choice he was shown was Resonestor, so that's how I read "parasites".

`feasibility.md` hadn't landed. States are drawn in `notes/visual-states.svg`, line sketches only.

### The draw

Python's `secrets`, lists written first: strategy 8 of 12, **"Use fewer notes"**; field 9 of 16, **subtitles**; constraint 8 of 8, **remove one knob**.

- *Subtitles* gave me the rule for the device: **the text says only what the ear can't tell.**
- *Fewer notes* and *remove one knob* undid `In Gaps` as a step of Freeze, below.

### C is a setting. Better: it's a cable.

**Not a concept,** because it fails the ten-second test. Load it on a drum loop that never stops, and nothing happens. A patch can afford that; a plug-in can't.

**And I'd move it off the Freeze knob.** Freeze should stay `Off / On`, a switch you can slam without looking. With a third step, a hard twist right lands on the wrong one. Instead, add one source to the effect's Src list, next to Follower: **`Gaps`**. It's 0 while you play and 1 once you've stopped.

| Patch | You get |
|---|---|
| Freeze Src `Gaps` | the sound is caught when you stop |
| plus Mix 0 %, Blend Src `Gaps`, Amt 60 % | the cloud is silent while you play, then answers |
| Size, Pitch or Texture Src `Gaps` | things nobody listed |

- It follows "patchable into any modifier", and puts the muting on a knob he can see.
- It avoids a trap: if In Gaps muted the cloud itself, then at Mix 100 % you'd hear nothing at all while playing.
- **Cost:** two jacks on two pages instead of one step. So it needs a one-tap **Load** button in the browser, like the Plaits drum kit has, and a place in the fallback Patch list.
- **How long a silence counts?** Longer than the space between notes, or every sixteenth is a gap. Say 1/4 note: 0.5 s at 120 BPM. That's half of the 1.0 s memory gone to silence, but an eighth of the 4.1 s one, so this patch should load with the longer memory. Systems designer: could Rate set this when Src is `Gaps`?
- Position still has to skip the silence, as you said. It must judge the *input*, not the output, or a cloud that feeds itself never leaves a gap.

### Making the states readable

| State | Device reads | Ear tells you | Browser draws |
|---|---|---|---|
| **Waiting** | Freeze `Waiting` | nothing, so text has to | empty strip, the bar hanging above the open door |
| **Open** | Freeze `Off` | your playing, clouded | strip moving, arrow in |
| **Kept** | Freeze `On`, Feedback `Rev 65%` | same moment, forever | strip still, thick bar |
| **Alive** | Freeze `Off`, Feedback `65%` | carries on without you, and changes | strip moving, nothing at the door, a loop from the strip back in |
| **Gaps, you play** | no change | just you | strip moving, no grain marks |
| **Gaps, you stop** | no change | the cloud | thick bar, grain marks start before the gap |

- **Kept against alive is still against moving.** The loop's thickness is Feedback. When Freeze shuts, the loop lets go over the module's own 2 s.
- **`Rev 65%` is true.** Frozen, the module turns Feedback into reverb. That one word says which world you're in, and why the knob now sounds different.
- **No `Alive` text.** The point where it sustains differs by mode and was measured at one group of settings, so the word would sometimes lie.
- **If the device doesn't redraw** (test 4), `Waiting` suffers most: it would say `On` over silence. Harmless, because the next sound is caught and heard. `Rev` would be stale until Feedback is touched.

**I'd change the Waiting rule.** "Shuts once the memory has filled" makes Freeze feel late if you hit something and freeze straight after. Instead:
- Any sound in the memory: **shut at once.**
- Only silence: wait. Then shut when the memory is full or the sound has stopped, whichever is first.
- "Silence" has to sit above our own −90 dBFS hiss.

**`Spectral *`:** a star doesn't say what to do. I'd use `Unfreeze>`.

### The effect's page 1: agreed, with one change to the fallback

Keep the eight and their order. The first four are *which moment*, the last four are *what becomes of it*.

**In the page-1-only fallback, Patch should replace Texture, not Feedback.** Feedback is the only way to start and stop alive by hand, and it's half of kept against alive. Each Patch can set a good Texture. Add the Gaps patch to the list; I'd give up `LFO>Pos` for it.

### The instrument: Parasites and Drone

**What a pad does has to be one rule for both: hit it and a note starts.** Drone breaks that today. Alive, moving Pitch turns it to hiss or rumble; it's only playable once frozen, and only roughly.

**A way round it: play the seed, not the Pitch knob.** In the systems designer's test, stock Clouds fed a 220 Hz tone with Pitch at 0 still held 220 Hz (Granular) and 218 Hz (Spectral) after 30 s. So let the pad choose the pitch of what goes *in*, and leave Pitch alone. Loop drifted to 135 Hz, so it's out. Not tested: other notes, a second note while the first still lives, or anything by ear. The seed is ours, not the module's, and the page should say so.

**Two ways they could live together, different in kind:**

| | **Two sounds, one switch** | **One sound that grows** |
|---|---|---|
| How | Page 1 starts with `Sound`: `Parasites` or `Drone` | Every pad strikes Parasites, and that note feeds Clouds. Feedback decides if it dies or stays. |
| Feels like | Two instruments in one box | A plucked string that refuses to end |
| Good | Exactly the options he asked for. One engine at a time. | One gesture, no mode, and the seed problem solves itself |
| Risk | Knobs change meaning when you switch | Two engines at once, processor cost unknown. He asked for *options*, and this hides them. |

**I'd build the switch and test the growing one.** The switch is what he said. If the growing one sounds good and the processor allows it, it becomes how `Drone` gets its seed, so the switch still stands.

**Holding and stopping.**
- **Drone lives while the pad is held.** Let go, and Feedback falls to 0: measured, it drops 40 dB in 0.4 s in Granular and 0.7 s in Spectral. Nothing runs away, and his hand always knows how to stop it.
- **Latch**, `Off / On`, keeps it going without the hand. Default Off.
- **Parasites** rings for as long as Density says, held or not.
- **Freeze** keeps the drone. Then pads move Pitch, and the pitch is approximate: most readings were within a semitone, Spectral at +12 nearly 2 flat. Say it on the page. Don't let him find it.

**Level.** Parasites measured about −25 dBFS and the drone −4 to −15. Flipping the switch would jump by 10 dB or more on headphones. The two need matching before anyone hears them side by side.

**Page 1, a first position for you to break:** `Sound · Position · Size · Density · Texture · Feedback · Freeze · Latch`. Pitch moves to page 2, because the pads do that job. Feedback, Freeze and Latch have no Parasites job that I know of, and three dead knobs is too many. That's the hardest thing left here.

### Names

| Now | Mine | Why |
|---|---|---|
| the effect | **Clouds FX** | Matches Rings and Rings FX. All module names are temporary. |
| the instrument | **Clouds** | Same pattern |
| Struck / Grown | `Parasites` / `Drone` | His own words. The browser can add "Resonestor" for people who know it. |
| key/fixed "Pitch" | **Key Follow**, On / Off | Ends the clash with Clouds' own Pitch |
| the fourth memory | `7.4s LoFi M`, beside `4.1s LoFi` | Seconds first |

Blend To is good.

### The concept sheets

On all of them: one drawing, one sentence, the eight knobs with real names and starting values, and one line saying what it costs. Readable at 390 px without zooming, text 15 px or larger, and a sound to press.

| Sheet | The drawing must show | The line he decides on |
|---|---|---|
| **1. Clouds FX** | One strip at three moments: open, kept, alive. A finger on Freeze, then on Feedback. One cable from an LFO to Freeze, open on beat 1. | "The module, with a cable for every input." |
| **2. Clouds FX, answering** | Two rows, *you* and *cloud*, taking turns, and the two cables. Labelled **a patch on sheet 1**. | "It waits for you to stop." |
| **3. Clouds, one switch** | The same pad twice. Parasites: a burst, a ringing string that fades. Drone: a hand holding, a strip feeding itself, the hand lifting, silence. | "Two sounds. You pick." |
| **4. Clouds, one that grows** | One pad, one string, and the loop getting thicker as Feedback turns up, until the note doesn't end. | "One sound. You decide if it dies." |

- **He makes two choices:** answering, yes or no; and sheet 3 or 4. Both work as tappable buttons.
- Sheets 3 and 4 say plainly that Parasites is a **mod**, not Mutable's own Clouds, and that Drone's pitch is approximate once frozen.
- Each effect sheet uses the same four-sound phrase, so the difference he hears is the idea.
- He has clips of the drone and Resonestor. Open, kept, answering and growing still need rendering.
- Our Plaits playing into Clouds FX drops from a sheet to a browser source.
- **For the director:** the effect has one concept and one patch, not two rivals. I think that's honest. If you want a rival, name what it should disagree about.

### Still open

- Does a held seed keep its pitch across the pads, and what does a second note do to the first? This decides whether Drone is honest as I've drawn it. It can be measured with the code already in `notes/`.
- Does a `Gaps` hold ever end? Stop for good and it sustains forever, like any freeze. My lean is yes, forever, because that's the module.
- Did "parasites" mean only Resonestor, or more of that firmware? I've assumed Resonestor. Sheet 3 can name it, so he can correct us.
- Whether his two-output rule touches Resonestor's stereo control: the systems designer's question, now live.

NEXT: product designer (systems focus) — measure the seed across several notes, then fix the instrument's page 1, where three knobs have no Parasites job. After that the director can close the jam on the four sheets.

## Product designer (systems focus) — turn 6

The owner wants the effect **and** an instrument with both sounds. An interim `feasibility.md` landed as I finished. What it changes is at the end of this turn.

### The seed: it works, within limits

Measured on unmodified stock code, best quality, Pitch at 0, a sine seed, 30 s runs. Code: `notes/seed-pitch.cc` and `.py`. Numbers only; nobody has listened.

**Does the drone keep the note that seeded it?** Cents off after 25 to 30 s:

| Note | Granular, Density 20 % | Spectral, Density 80 % |
|---|---|---|
| C2 | lost | lost |
| G2 | 0 to +8 | +46 at Feedback 80 %, lost at 95 % |
| C3 | +6 to +10 | +5 to +12 |
| G3 | −6 | −26 to −28 |
| C4 to C6 | within 5 | within 5 |

- **Playable from C3 up.** Low notes die because the module filters lows out of its feedback, from about 85 to 110 Hz at these settings (my arithmetic, `dsp/granular_processor.cc:190-196`). Lower pads should be moved up an octave, and the page should say so.
- **Loop is out.** It drifted off every note.
- **Granular only sustains near the ends of Density:** up to about 20 to 30 %, and from about 75 to 80 %. Between, it fell silent, even at Feedback 95 %.

**What does a second note do?** By itself, almost nothing: the first note wins. Even a loud second seed ended 20 dB or more below it. But if Feedback drops to 0 **for half a second** while the new note is seeded, the new note takes over, within 3 cents, in both modes.

**So the Drone rule is:** a new pad lets go of the old note and grows the new one, taking about half a second. One note at a time. Two notes seeded together both survived in Granular, but in Spectral one swamped the other.

### A correction to my turn 4

I proposed Density 70 % as the effect's starting value. **Feedback can't sustain there in Granular,** so Alive would seem broken. Start at **80 %**, still to be tuned by ear.

### The three knobs with no Parasites job

Two of them do have one, in the mod's own code (Parasites `32fa66f`, `clouds/dsp/granular_processor.cc:231-272`):

| Knob | In Drone | In Parasites |
|---|---|---|
| **Feedback** | whether the note lives | **harmonics:** moves the overtones (line 247) |
| **Freeze** | keeps the sound as it is | **protects the last note:** it rings on while new pads all use the other voice (`resonestor.h:144-152`). Measured: the first note stayed present through three more pads, where without Freeze it was gone after two. It still fades. |
| **Latch** | the note goes on without the hand | none |

So **Latch goes to page 2**. Freeze already keeps a Drone going hands-free.

### The instrument's page 1

`Freeze · Position · Size · Sound · Density · Texture · Feedback · Reverb`

It's the effect's page with two swaps: **Sound** takes Pitch's place, because pads do pitch, and **Reverb** takes Mix's, because there's nothing dry to mix. Six knobs stay under the same fingers in both plug-ins.

| Knob | Parasites | Drone |
|---|---|---|
| Freeze | protect the last note | keep the sound |
| Position | how hard and bright the strike is | where in the memory it reads |
| Size | the chord | grain length |
| Sound | `Parasites` | `Drone` |
| Density | how long it rings | how thick; dead in the middle |
| Texture | dark to open to narrow | grain shape |
| Feedback | harmonics | does it live |
| Reverb | staggers the strings of the chord | reverb |

- The value text says the job, as we agreed for the effect: `Harm 40%`, `Ring 60%`, a chord name.
- **The two sounds keep separate settings.** Otherwise a good Parasites setting could switch to a silent Drone. This needs two values behind each shared knob, so the engineer has to say how that saves. If it can't, Sound loads safe starting values.
- Page 2: Latch, Drone's mode (Grains or Spectral), Memory, Grain Pan, Drive (Parasites' distortion), Tune, Bend, Key Follow.
- **Level:** the two must be matched before he hears them side by side.

### Your changes, answered

| Change | Answer |
|---|---|
| **`Gaps` as a jack source** | **Yes.** Better than mine: Freeze stays a plain switch, and the muting is on a knob he can see. |
| Rate sets how long a silence counts | **Yes.** Rate does nothing unless Src is LFO, so it's free. Its default is 1 bar, so the Load button must set 1/4. |
| Position skips the silence | **Yes, only when Freeze's Src is `Gaps`.** Gaps listens to the input, never the output. |
| A Gaps hold lasts forever | **Yes.** It ends when he plays again. |
| Freeze shuts at once if any sound is in the memory | **Yes.** Mine would have felt late. |
| Fallback: Patch replaces Texture | **Yes, on both plug-ins.** Feedback matters more. |
| Fallback list: Gaps in, `LFO>Pos` out | **Yes.** |
| Latch | **Yes, on page 2.** |
| Clouds FX, Clouds, Key Follow, `Unfreeze>`, `Rev 65%` | **Yes.** |

C is a patch, then, and not a concept.

### Switch, or one sound that grows?

**The switch.** He asked for options, and it runs one engine at a time. The growing one has a problem the numbers show: a second note doesn't take over unless the first is let go, so strikes over a living note would mostly vanish. It could still be worth a sheet if the director wants him to choose.

### The two-output rule and Resonestor

My reading from turn 4 stands: its two voices take turns, so an A > B knob would mute every other pad. **This is now live and is the owner's call,** with buttons: *keep the mod's own stereo control* (my recommendation) or *use your A > B and Spread*. If the second, `OutputPair.h` hooks in straight after Resonestor.

### Still open

- Owner: the stereo question above, and whether "parasites" meant only Resonestor.
- By ear: everything. Start with half-second handovers, which may feel slow.
- Engineer: Resonestor's processor cost, separate settings per sound, and carrying Parasites beside stock, since both use the same internal names.

### What the interim feasibility report changes

- **A caught sound can be saved with the project,** 119 to 131 KB each. That overturns my turn 4: a project saved while frozen should come back frozen, with its sound. `Waiting` is then only for a memory with nothing in it.
- **Stretch is silent in our copy of the code,** because of an upstream bug. A fix outside that code looks possible but is untested. Until it works, Stretch stays off the Mode list and the fallback Patch list. What I said about Stretch came from reading the code, not from hearing it.
- **Spectral's cost comes in lumps.** Its worst block is estimated at 55 to 85 % of one audio buffer on the device. So **Drone starts in Granular**, and Spectral is the second choice until that work is spread out.
- **The dry sound should be mixed outside the module,** which loses 9 dB and the top end otherwise.
- **Two-output rule:** the report notes one exception, that Spectral's glitch differs per side in stereo. It's still one glitching stereo sound, so I'd leave the rule out there.

NEXT: design director — the seed holds, page 1 is settled and `jobs.md` is written. Close the jam: which sheets go ahead, and whether the growing sound gets one.

## Design director — turn 7, closing the jam

Still no scores: there are no sheets to score yet. Scores and my opinion go on every sheet once they're drawn, including the ones I'd reject.

### The draw

Python's `secrets`, lists written first: strategy 7 of 8, **"Repetition is a form of change"**; field 10 of 10, **signal boxes**; twist 4 of 4, **it must be explained in five words**. I used the twist: every sheet's title below is five words or fewer.

### Does strike-to-drone survive the seed results? Not as drawn. Upside down, yes.

Sheet 4 said every strike feeds the cloud. The numbers say the first note wins and a second one ends 20 dB or more below it. Play a phrase and most of your strikes vanish into the first. As drawn, it's out.

But read that result the other way: **a drone that ignores what you play over it is exactly what a drone is for.** Plant one note, then play Parasites on top. That's the bagpipe, the hurdy-gurdy, the tanpura. It also takes "I want both" at its word: both *at the same time*, not one or the other. So this replaces sheet 4.

### The answering patch isn't a second effect. This is.

I agree with both designers: answering is a patch, and two effect sheets that share an engine and a page 1 aren't a choice. A real rival has to disagree with sheet 1 about something, and there is something: **who works Freeze.** Sheet 1 says your hand, with automation by cable on later pages, which may not show on the device. The rival puts the automation on page 1.

### The four sheets

| Sheet | In five words | Verdict |
|---|---|---|
| **1. Clouds FX, by hand** | You freeze it. Patch anything. | **Keep.** Freeze is a switch, every input has a jack. |
| **2. Clouds FX, by itself** | It freezes in time. | **Replaces** "answering", which becomes one of its settings. |
| **3. Clouds, pick a sound** | Parasites or Drone. Switch. | **Keep.** |
| **4. Clouds, both at once** | Plant a drone, play over. | **Replaces** "one sound that grows". |

He makes two choices: 1 or 2, then 3 or 4. Both by button.

**Sheet 2, enough to draw it.** Page 1 is sheet 1's, except that Texture gives way to one knob for who works Freeze: `Hand` · `4 bars` · `2 bars` · `1 bar` · `1/2` · `1/4` · `Gaps`. Freeze stays Off / On and works at `Hand`. With a time chosen, it listens at the start of each one and holds the rest. `Gaps` holds what you just played when you stop, and is silent while you play. The knob needs a plain name of 10 characters or fewer. It starts on `1 bar`, so a drum loop does something with nothing touched.

**Sheet 4, enough to draw it.** With no drone living, the first pad plants one. Later pads strike Parasites over it. Those strikes don't feed the cloud, so nothing can disturb the drone. Feedback down kills it, and the next pad plants a new one. Page 1 needs a balance knob between the two, and Sound goes.

### What each has to prove, and what keeps it under 9

| | Has to prove | Under 9 if |
|---|---|---|
| **1** | Freeze and Feedback read as *kept* and *alive* in one drawing. It's a cloud before he touches anything. | It's just the module's panel on knobs. Or the best parts sit past page 1 with no answer for a page-1-only device. |
| **2** | Something musical on a drum loop in ten seconds, and `Gaps` on a phrase with rests. | It sounds like a stutter effect and not like Clouds. Or the reverb swelling on fast settings is seasick. Or he'd rather have Texture back. |
| **3** | Both sounds are good alone, matched in level, and the knobs that change meaning say so. | It's two plug-ins sharing a box. Or the half-second handover makes Drone feel broken. |
| **4** | You can tell which pad plants and which strikes, without a manual. The two sounds sit together. | He plants by accident, or can't change the drone's note without stopping. Or two engines are too much for the device. |

**On 3 and 4 both: the drone doesn't go low.** Notes below about G2 are lost. "Why won't it go low?" is the first thing I'd expect him to say. Print the limit on the sheet. Before the sheets go out, try growing at C3, freezing, and pitching down an octave: that gave 105 Hz from a 220 Hz seed in turn 4. It would be low but frozen, and so no longer alive.

**On every sheet:** measured, estimated and unheard things are labelled as such. If a clip doesn't exist, the sheet says so and doesn't imply a sound.

### Rulings on what was left

- **Stretch is a working mode,** on the strength of the fix being tested. If it fails, it leaves the Mode list and nothing else changes.
- **Drone starts in Granular.** Spectral is the second choice until its processor lumps are spread out.
- **Separate settings per sound** on sheet 3: yes. A switch that lands on silence is a bug to a player.
- **"Parasites" means Resonestor,** because that's what the question offered him. Sheet 3 names it, so he can correct us.
- **The rest of the mods.** He asked for that research, so he should see what we left out. A short strip under the sheets: Oliverb (a big shimmer reverb, and our researcher's impression of the best loved) and Beat-Repeat (clocked slicing). Not in this module; good candidates for their own.
- **Alive on the effect** stays inside sheets 1 and 2.

### The stereo question: my recommendation

**Keep the mod's own control, and don't call it Spread.** I checked its code (`clouds/dsp/granular_processor.cc:231-272`, `clouds/dsp/resonestor.h:255-283` in Parasites). It's one knob with mono in the middle:

| Turned | You hear |
|---|---|
| Fully left | one pad on the right, the next on the left, taking turns |
| Middle | everything in both sides |
| Fully right | each chord's strings split between the sides |

- **A > B would break it.** The two voices are the same instrument taking turns, so either end silences every other pad. His rule is for two *different sounds*, and these aren't.
- **Spread would mislead.** On his other plug-ins, negative swaps the sides. Here, negative does something else. One word with two meanings is what he keeps catching us on.
- So call it **Stereo**, −100 to +100 %, with values like `Pads 60%` · `Mono` · `Chord 60%`, on the last page.
- **What he gives up:** the same two knobs in every module. That's a fair thing to want, so it's his choice. Two buttons and a short clip of each end: *Keep Parasites' stereo knob (recommended)* or *Use A > B and Spread*. If he picks the second, `OutputPair.h` hooks in straight after Resonestor, with its voices fully separated.
- **Sheet 4 raises it again, for real.** Parasites and Drone *are* two different sounds. A balance knob named `Drone > Para` and his own Spread fit there exactly as written, and `OutputPair.h` would do the work. The one exception is that the balance belongs on page 1, not the last page, and that needs his yes. The drone and Resonestor are each stereo already, so an engineer must say whether `OutputPair` can take stereo pairs.

### Before he sees anything

1. Quick low-fidelity line sketches, readable on a phone.
2. My score, my opinion and what I'd change, on every sheet.
3. Clips where they can be rendered. Sheet 2's one-bar freeze on a drum loop and sheet 4's drone with strikes over it matter most, because both are arguments only an ear can settle.

The jam is closed.

NEXT: product designer (visual focus) — draw the four sheets, starting with 2 and 4. They're the new ones, and if either can't be drawn in one picture, I'd rather know before the other two are polished.
