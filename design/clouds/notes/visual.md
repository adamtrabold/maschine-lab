# Notes: product designer (visual focus)

## Where things stand (2026-12-21, jam turn 5, pass 2)
- My turns are 2 and 5 in `../jam.md`. No concept sheets, `jobs.md` or scores yet. `feasibility.md` hadn't landed.
- **Owner's decision:** the effect, plus an instrument played from the pads with both sounds. His words: "Yes but I want both parasites and drone iptions". I read "parasites" as Resonestor, the choice he was shown.
- Sketches: `visual-strip-sketches.svg` (pass 1) and `visual-states.svg` (six states with device text). Low fidelity; ideas, not a look.

## Positions now (mine unless marked; none approved)

**Effect (Clouds FX)**
- C is not a concept: on a loop with no gaps it does nothing. It becomes a jack source, `Gaps` (0 while you play, 1 once you've stopped), patched to Freeze and Blend. Freeze stays Off / On.
- Device text says only what the ear can't tell. So `Waiting` gets text and the gaps states don't.
- Kept against alive = still against moving. Kept: strip still, thick bar, Feedback reads `Rev 65%`. Alive: strip moving, nothing at the door, a loop back in whose thickness is Feedback.
- Waiting: any sound in the memory, shut at once. Only silence: wait, then shut when the memory is full or the sound stops. The threshold sits above the added -90 dBFS hiss.
- Page 1 agreed: Freeze, Position, Size, Pitch, Density, Texture, Feedback, Mix. In the fallback, Patch replaces Texture, not Feedback.

**Instrument (Clouds)**
- Two versions to show him: a `Sound` switch (`Parasites` / `Drone`), or one sound that grows (a Parasites strike feeding Clouds). I'd build the switch and test the other.
- Drone: the pad sets the pitch of a seed, not the Pitch knob. It lives while held and dies when let go. `Latch` keeps it.
- The two sounds need level matching before anyone compares them.
- Page 1 is unsolved: Feedback, Freeze and Latch have no known Parasites job.

**Both**
- Names proposed: Key Follow, `7.4s LoFi M`, `Unfreeze>` in place of `Spectral *`.
- No green in the strip: the site keeps green for "note held".
- Playground: reuse the Rings FX sources, plus a default phrase of four unmistakable sounds.

## Dropped since pass 1
Contact sheet's own mechanism (kept as the picture of Position Src = Note), Reach, Develop, the self-filling shelf, Answer as its own concept. The director's reasons are in turn 3.

## Director's steering that binds me
Freeze is a jack. Pads mean pitch plus trigger. Plain names, no metaphors on the device. The ten-second test. Freeze never catches nothing. Show kept against alive.

## Sheets proposed
1. Clouds FX. 2. Clouds FX, answering (a patch). 3. Clouds, one switch. 4. Clouds, one that grows. Requirements are in turn 5. He makes two choices: answering or not, and 3 or 4.

## Facts
- Granular Density 47 to 53 % starts no grains by itself: `dsp/granular_processor.cc:97-104`.
- Freeze fade between feedback and reverb: about 2 s (my arithmetic, line 190, 32-sample blocks).
- A 1/4-note gap at 120 BPM is 0.5 s: half the 1.0 s memory, an eighth of the 4.1 s one.
- From the systems designer's measurements: fed 220 Hz at Pitch 0, Granular and Spectral held it for 30 s; Loop drifted to 135 Hz.

## Open questions
- Does a seed hold its pitch across the pads, and what does a second note do? Unmeasured.
- Processor cost of Resonestor and Clouds together. Unknown.
- Can Rate set how long a silence counts as a gap? Does a Gaps hold ever end?
- How do the answering patch and the growing sound actually sound? Unheard.
- How long can a value text be on the device? Unknown.
- Owner: did "parasites" mean only Resonestor?
- Device tests 1 (pages past page 1), 3 (MIDI into an effect), 4 (text redraw).

## Next
1. Systems designer: the seed measurement and the instrument's page 1.
2. The director's call on the four sheets and on `Gaps`.
3. Build the sheets together. Check them at 390 px.
