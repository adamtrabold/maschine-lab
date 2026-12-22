# Concept: Kit

**The idea.** Catch a loop and it's cut into 16 pieces, one per pad, so you can play it back as hits. The synth works the same way: each wave bank holds 16 waves, one per pad.

## Beads FX

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| **1** | Freeze | Time | Size | Shape | Seed | Density | Pitch | Dry/Wet |
| *default* | Live | 25% | 250 ms | 50% | Free | Random 8/s | 0 st | 50% |
| **2** | Quality | Time Amt | Size Amt | Shape Amt | Pads | Feedback | Pitch Amt | Reverb |
| *default* | Digital 4s | 15% | 0% | 0% | Slices | 0% | 0% | 20% |

Page 3: Cut, Seed Rate, Input, LFO Phase and the ADSR.

## Beads (synth)

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| **1** | Freeze | Wave | Size | Shape | Pads | Pitch | Reverb | Osc>Grains |
| *default* | Live | 0% | 500 ms | 50% | Notes | 0 st | 20% | 60% |
| **2** | Bank | Wave Amt | Size Amt | Shape Amt | Seed | Pitch Amt | Density | Quality |
| *default* | Bank 1 | 0% | 0% | 0% | Hits | 0% | Steady 8/s | Digital |

Page 3: ADSR, Seed Rate, Note Base, LFO Phase, Bend.

## The two knobs that make it a kit
- **Pads**, what a pad picks:
  - FX: `Slices` (a place in the catch, always at one pitch) or `Notes` (a pitch, at the place Time sets).
  - Synth: `Notes` or `Waves` (16 waves at one pitch: a drum kit made of waves).
- **Cut**, where the slices fall: `Steps` (the song's last 16 sixteenths) or `Even` (16 equal parts).

Three problems from `jobs.md`, answered:
- **Order:** pad 1 is the oldest slice and pad 16 the newest, so 1 to 16 plays the loop forwards.
- **Long hits piling up:** near the end of the catch, a long hit gets shorter instead of starting earlier. Every pad keeps its own place. *Follows from `tech.md`; not built.*
- **Hits starting mid-drum:** `Steps` cuts on the song's own sixteenths, not from the moment you turned Freeze. While pads are playing slices, **Time nudges all 16 cuts** together, up to one slice.

At `Steps`, all 16 fit in Digital's 4 s from about 64 BPM up. Slower than that, the oldest pads are silent; `Vintage 8s` fixes it.

## Hands
- **Pads:** tap for a hit. On `Rolls`, hold for a roll.
- **Pressure:** roll speed.
- **Strip:** Size, from tick to wash.
- **Bend:** pitch.
- **Velocity:** how loud the hit is.

## Main flow
1. Play a loop through Beads FX; it's already a light texture.
2. Freeze → `Held`.
3. Seed → `Hits`. The pads are now the loop.
4. Dry/Wet to 100% to hear only the kit.
5. Nudge Time until the hits start cleanly.
6. Slide up the strip and add Reverb: the hits blur into fog.

That was five moves in `jobs.md`; the setup is now two, Freeze and Seed.

## States that differ
- **Live with Seed on Hits:** pads play moments from the moving recording, like echoes on demand.
- **Delay:** the pad picks the looping slice, and Cut is ignored. The engine chooses the slice size.
- **Silent middle:** harmless on `Hits`.
- **Reopen:** the cut points are saved with the catch.

## Fallbacks
- **Page 1 only.** FX Patch: `Open` · `Kit` · `Kit Rolls` · `Shuffle` · `Repeat`. On the synth, Bank replaces Reverb.
- **No pads into effects:** Seed on `Clock`, then record Time step by step in Maschine. It snaps to the 16 slices, so the pattern still plays the loop as hits. `Shuffle` does it by chance.

## Jobs
- **Best:** 4, 3, 11 (the catch is worth keeping).
- **Worst:** 7 (works, but nothing leads you to it) and 5 without a tempo.

## Costs and risks
- Leans hardest on pads reaching effects, the least certain thing on the device.
- A slice of a mixed loop may not sound like a clean drum. **Judge this by ear first.**
- `Slices`, `Waves` and `Cut` are ours, not the module's.
- Time has two meanings, a place or a nudge. Its text may lag until you touch it (test 4).
- Builder: a separate short engine call per note, plus the fix for lost notes in repeated chords.

# How it looks and feels
By the product designer (visual), 2026-12-21. Sketches: `sheet.html`. Nothing has been heard or tried on the device.

**What the hands do.** Left hand turns Freeze then Seed, once. After that both hands are on pads, as with any drum kit, and the strip is the one expressive move: slide up and the hits smear into fog.

**How the knob row reads.** *Which piece* (Freeze, Time, Size, Shape), then *how it's played* (Seed, Density, Pitch, Dry/Wet). Knob 5 is always "make it a kit": Seed on the FX, Pads on the synth. Keep that.

**Read-outs.** `Live` / `Held`. `Free` / `Hits` / `Rolls`. Size `250 ms`, or `< 250 ms` when backwards. Time stays a plain `25%` in every mode, so its text can never be out of date.

**The web page.** The string closes at both ends and a comb with 16 teeth drops onto it. Pads and pieces share numbers 1 to 16, left to right. A hit fills its piece with a solid bead. The synth shows its 16 waves in a row, and the one playing is underlined.

**Challenge: Time's two meanings.** The comb gives it one: Time slides whatever is on the string. In Free that's the loose beads, in Slices it's the comb. The systems design doesn't change; the picture explains it.

**Risk.** On the device nobody sees the comb, so lining up the cuts there is by ear.

**If this wins,** take Grid's repeat lengths as a third `Pads` value (`Slices`, `Notes`, `Repeats`). It's the same hardware move with a different pad map, and it gives Kit the beat repeat it lacks. *Cost: it needs tempo and song position (test 5).*
