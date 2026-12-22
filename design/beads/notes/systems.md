# Notes: product designer (systems)

## Where things stand (2026-12-21, concept phase, my first turn)
Three concepts are written in `concepts/`: `kit.md`, `hold.md`, `grid.md`, plus `shared.md` for everything identical (jacks, Seed, states, chords, fallbacks, web page, coverage table). No scores yet. The visual designer hasn't added to them. Nothing has been heard, and all defaults are guesses to be set by ear.

## What I changed from the director's suggestion, and why
- **String became shared**, not a concept: job 12 needs it whichever concept wins, and alone it gives the Maschine+ nothing new.
- **Grid took its place**, from the director's tide-table idea: the recording measured in steps. It depends least on pads reaching effects.

## Settled by the director or owner
- Two plug-ins shown as one module; FX first. Page 2 under page 1. Freeze slot 1; instrument's Bank on page 2 slot 1. Bank, Wave, `Osc>Grains`. `Random` as the unpatched source.
- No `Grains / Delay` knob. No A > B or Spread, so no `OutputPair.h` hook.
- Random Mod is off both plug-ins (owner: "Yes remove custom randomness if it already comes with it").

## Decisions in the concepts
- **Seed** = `Free · Clock · Hits · Rolls`. `Hits` sends Density's middle for you, so Kit's setup drops from five moves to two. Grid puts the rates on Seed instead.
- **Kit:** `Pads` knob (Slices / Notes; Notes / Waves on the synth), pad 1 oldest, late pads shorten long hits, cuts on the song's sixteenths, Time nudges all cuts. 16 steps plus up to one partial step fit in 4 s from about 64 BPM (17 × ¼ beat).
- **Hold:** Freeze gains a `Pads` position on the FX. Default stays `Live`, so notes for the Sound's own instrument don't freeze it.
- **Grid:** held grains on a clock at one place are a beat repeat without delay mode's 1.5 s wait. Read from `delay_grain.h` and `trigger_generator.cc`, not run.
- **Randomness in Grid stays unsnapped:** snapping it would mean replacing the module's own dice, against the owner's answer.
- **Page 1 only:** Patch takes Shape's slot. On the synth, Bank replaces Reverb (Grid: Pitch).

## My lean, for the director
The concepts can merge: one `Pads` knob could hold Slices, Repeats and Notes. I'd look hard at Grid's Seed and steps with Kit's slices as a pad setting, keeping Hold's synth flow. That's strongest if pads don't reach effects.

## Weak spots to attack
- Kit: do slices of a mixed loop sound like hits? Hold: surprising enough? Grid: too tidy for Beads?
- Texts that depend on another knob (test 4), worst in Grid.
- A held synth chord can't be saved, since sounding grains aren't in the state.

## Open
- **Builder:** listen to the held-grain beat repeat and to kit slices from a real loop; confirm a different Size per note; hide the 1.5 s of grains when a Delay project reopens; Quality waiting while Held.
- **Device:** tests 1, 3, 4, 5; whether pads that reach an effect also play the Sound's own instrument; whether a 784 KB save is accepted.
- **Owner:** loudness at Dry/Wet 0% (I'd match); chords shared or last note only (I'd share).

## Next
Visual designer's turn on the concepts, then the director scores. I check each 9+ concept against `jobs.md`, using the table in `shared.md` as a start.
