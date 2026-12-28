# Concept: Grid

**The idea.** Beads remembers the last few seconds; Grid measures them in steps instead. Every knob speaks the song's language ("4 steps ago", "2 steps long", "every 1/8"), so whatever you grab comes back on the beat.

## Beads FX

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| **1** | Freeze | Time | Size | Shape | Seed | Density | Pitch | Dry/Wet |
| *default* | Live | 4 steps | 1 step | 30% | 1/16 | Odds 60% | 0 st | 50% |
| **2** | Quality | Time Amt | Size Amt | Shape Amt | Pads | Feedback | Pitch Amt | Reverb |
| *default* | Digital 4s | 0% | 0% | 0% | Repeats | 0% | 0% | 10% |

Page 3: Input, Note Base, LFO Phase and the ADSR.

## Beads (synth)

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| **1** | Freeze | Wave | Size | Shape | Seed | Density | Pitch | Osc>Grains |
| *default* | Live | 20% | 2 steps | 30% | 1/16 | Every 1 | 0 st | 70% |
| **2** | Bank | Wave Amt | Size Amt | Shape Amt | Quality | Reverb | Pitch Amt | Env Rel |
| *default* | Bank 1 | 0% | 0% | 0% | Digital | 20% | 0% | 300 ms |

Page 3: Env Attack, Env Decay, Env Sus, Key Follow, Note Base, LFO Phase, Bend.

## One knob turns the grid on
**Seed** holds the clock rate itself: `Free` · `Hits` · `1 bar` … `1/8` · `1/16` · `1/32`.
- **On a rate:** Time and Size snap to steps (sixteenths), Density reads `Every 4` / `None` / `Odds 60%`, and Freeze lands on the next step.
- **On `Free`:** nothing snaps, and it's the plain module. Time and Size still read in steps (see "How it looks and feels").

**Beat repeat without the wait.** The module's own beat repeat lives in delay mode, which takes 1.5 s to enter. But held grains, one per tick, all reading the same place, *are* a beat repeat, and Freeze starts it on the next step. *From reading the code; needs a listen.* Delay is still there at the top of Size.

**On the synth, a held chord becomes an arpeggio,** because each tick takes the next held note. Density on the right drops notes by chance.

## Hands
- **Pads on the FX** (`Repeats`): hold one to catch and repeat, let go to return to live.

| Pads | Repeat length |
|---|---|
| 1–8 | 1 bar · 1/2 · 1/4 · 1/8 · 1/8 trip · 1/16 · 1/16 trip · 1/32 |
| 9–16 | the same lengths, **backwards** |

- `Pads` also offers `Slices` (each pad plays one of the last 16 steps, oldest first) and `Notes`.
- **Strip:** Time, a step at a time.
- **Pressure:** Reverb, for a throw on one repeat.
- **Bend:** pitch.

## Main flow
1. Put Beads FX on a drum loop. It's already echoing bits of itself in time.
2. Hold pad 4: the last 1/8 repeats. Slide to pad 6: tighter. Pad 14: tight and backwards. Let go.
3. No pads? Density to `Every 1`, then Freeze. Seed picks the speed, Time the step and Size the length.
4. Set `Time Src` to LFO and `Time LFO` to S&H: the loop reshuffles itself, on the beat.
5. Turn Seed to `Free` and the grid melts into fog.

## States that differ
- **Held:** steps count back from the song's own grid, not from when you pressed.
- **Stopped transport:** ticks keep running at the last tempo; 120 BPM if none ever arrives.
- **Silent middle:** sits between `Every 16` and `Odds`. A mute you can aim for.
- **Too slow a song:** a 1-bar repeat needs 60 BPM or more on Digital. Longer ones read `Too long`; `Vintage 8s` fixes it.
- **Built-in randomness doesn't snap.** Time Amt stays loose, as on the module. S&H on the jack is the in-time version.
- **Reopen:** the catch, its tempo and its grid position come back together.

## Fallbacks
- **Page 1 only.** FX Patch: `Open` · `Repeat` · `Reverse` · `Shuffle` · `Fog`. On the synth, Bank replaces Pitch, since pads already play pitch.
- **No pads into effects:** flow steps 1 and 3–5 don't need them. Freeze and Seed can both be recorded as automation. You lose only the punch-in pads.

## Jobs
- **Best:** 5, 8, 2. The safest on an untested device.
- **Worst:** 1 (away from `Free`, it's the least like the module) and 10 (Density needs Seed's value for its text; if test 4 fails, it's out of date until touched).

## Costs and risks
- Needs tempo **and song position** from Maschine (test 5). Without position, repeats keep time but may sit off the beat.
- Beat repeat is common on grooveboxes. The reason to use this one is that it melts into fog on one knob.
- He may miss the mess: Beads is loved for being loose.
- Builder: sample-accurate ticks, snapping, and the guard for the clock crash in `tech.md`.

# How it looks and feels
By the product designer (visual), 2026-12-21. Sketches: `sheet.html`. Nothing has been heard or tried on the device.

**One change I made above: Time and Size always read in steps.** Switching between seconds and steps made three knobs depend on Seed for their text. Now only Density does. On `Free` nothing snaps, so between two steps the text gets a plus: `4 steps +`. *Open: on a rate, the knob can still sit between steps and show the plus while the sound snaps. Is that honest enough? They also need the tempo to draw the text, and go out of date if it changes.*

**What the hands do.** Hold a pad and the beat stutters; slide to the next for a tighter one; lift and the loop is back. Bottom two rows play forwards, top two the same lengths backwards, so the hand learns one shape twice.

**How the knob row reads.** Like a sentence about a beat: "4 steps ago, 1 step long, every 1/16, 60% of the time." It's the clearest row of the three. `Odds 60%` and `Every 4` need no manual.

**The web page.** A ruler sits under the string, counting back from `now`. One bead snaps to it and is read again on every tick. The synth's chord walks along the ruler, and dashed beads are the notes chance dropped. Turn Seed to `Free` and the ruler goes.

**Challenge.** This may be a feature rather than an instrument. The pads of repeat lengths are the best single idea here, but they fit inside Kit as a pad map. I'd still score it whole: it leans least on the untested parts. **If Kit wins, move the repeat pads there and drop the rest.**
