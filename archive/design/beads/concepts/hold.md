# Concept: Hold

**The idea.** Freeze is a sustain pedal for any sound: put a finger down and the moment stays, lift it and the music carries on. Then you play over what you're holding.

## Beads FX

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| **1** | Freeze | Time | Size | Shape | Density | Pitch | Reverb | Dry/Wet |
| *default* | Live | 5% | 400 ms | 70% | Random 12/s | 0 st | 30% | 50% |
| **2** | Quality | Time Amt | Size Amt | Shape Amt | Seed | Pitch Amt | Feedback | Key Follow |
| *default* | Digital 4s | 10% | 0% | 0% | Free | 0% | 20% | On |

Page 3: Seed Rate, Input, Note Base, LFO Phase and the ADSR.

## Beads (synth)

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| **1** | Freeze | Wave | Size | Shape | Density | Pitch | Reverb | Osc>Grains |
| *default* | Live | 20% | 1.0 s | 70% | Random 12/s | 0 st | 30% | 50% |
| **2** | Bank | Wave Amt | Size Amt | Shape Amt | Seed | Pitch Amt | Env Rel | Quality |
| *default* | Bank 1 | 10% | 0% | 0% | Rolls | 0% | 300 ms | Digital |

Page 3: Env Attack, Env Decay, Env Sus, Seed Rate, Key Follow, Note Base, LFO Phase, Bend.

## Freeze has three positions on the FX
- `Live`: recording.
- `On press`: live until you hold a pad. The pad catches that instant and plays it at the pad's pitch; letting go returns to live. Every press is a fresh catch.
- `Held`: stays caught until you turn it back.

It starts on `Live`, because on `On press` every note meant for the Sound's own instrument could also freeze it.

The synth has only `Live` and `Held`. There, `Held` stops new grains and hangs on to the ones sounding, while the steady tone keeps following your notes.

## Hands
- **Pads:** FX: catch and pitch. Several pads spread the grains over a chord. Synth: notes.
- **Strip:** Time on the FX, so you slide through the catch with a finger; Wave on the synth.
- **Pressure:** Reverb. Lean in and it blooms. (Not Feedback, which does nothing while held.)
- **Bend:** pitch.

## Main flows
**FX, grab a moment**
1. A track plays through Beads FX. Freeze → `On press`.
2. Hold a pad as something good goes by. It hangs there.
3. Add pads for a chord, slide the strip to move through the moment, lean in for reverb.
4. Lift off. Back to live.

**Synth, play over yourself**
1. Hold a chord until the grains fill in.
2. Other hand: Freeze → `Held`. Let go of the chord; it stays.
3. Play a lead on the steady tone.
4. Freeze → `Live`. The chord fades as its grains finish.

## States that differ
- **`On press` on the FX:** the text can't say whether a finger is down. Your finger knows, and the web page shows it.
- **Synth Held at `Osc>Grains` 100%:** there's no steady tone, so no lead. That's why it starts at 50%.
- **Synth Held with nothing sounding:** you hold silence, though the lead still plays.
- **Delay:** holding a pad loops a slice, and the strip picks which one.
- **Reopen:** an FX catch returns. **A held synth chord doesn't**, because sounding grains aren't in the save. It needs playing again.

## Fallbacks
- **Page 1 only.** FX Patch: `Open` · `Chop` (Freeze follows a 1-bar square LFO) · `Drift` · `Swell` · `Kit`. On the synth, Bank replaces Reverb.
- **No pads into effects:** the Freeze knob still catches and can be recorded as automation. Time takes over from the strip, and Pitch from the pads. You lose the finger-down feel and the chords.

## Jobs
- **Best:** 7, 3, 2. Closest to how people already use Beads.
- **Worst:** 4 (Freeze, Seed on `Hits`, `Time Src` on Note, Time 0%, Time Amt 100%, Key Follow off, and long hits still pile up), then 10 and 11.

## Costs and risks
- **The most faithful of the three.** Our additions are the `On press` position, the shared chord and the ADSR on the tone.
- The least surprising. It could read as "Beads, ported well".
- The synth flow needs two hands: one on the pads, one on the knob.
- If he picks "last note only" for chords, the synth half shrinks to one held note.
- Builder: the synth's parts reassembled in our folder for the ADSR. The spike showed this matches the original exactly with the ADSR fully open.

# How it looks and feels
By the product designer (visual), 2026-12-21. Sketches: `sheet.html`. Nothing has been heard or tried on the device.

**Two changes I made above**
- **Reverb and Feedback swap places on the FX.** Feedback does nothing while the sound is held, so page 1 of the holding concept had a dead knob. Reverb now sits at knob 7 on both plug-ins, and it's what pad pressure moves too.
- **Freeze's middle position is `On press`, not `Pads`.** It says when it happens. `Pads` is also a knob name in Kit and Grid.

**What the hands do.** One finger is the whole FX: down holds, lean blooms, lift lets go. The other hand slides the strip through the moment. The synth takes two hands for one second: chord in one, Freeze in the other.

**How the knob row reads.** One knob matters, and it's first: `Live` · `On press` · `Held`. The other seven are the module, in its own words.

**Read-outs.** The weakest part. On `On press` the text can't say whether something is caught. That's acceptable because your finger is the light, but not when a jack freezes it.

**The web page.** Press, and the drifting string stops dead with a box around the caught place. A bead stands above it for each note held, higher for higher. The synth shows still, flat lines for the held chord and a moving wave above for the lead.

**Risk.** The best to touch and the least to look at. It lives or dies on pads reaching effects: with a knob instead of a finger, it's just Freeze.
