# Notes: product designer (systems focus)

## Where things stand (2026-12-21, jam turn 6)
- My turns are 1, 4 and 6 in `../jam.md`. `../jobs.md` is written, short list first. No concepts yet.
- **Owner's decision:** effect plus instrument, the instrument with both the Parasites sound and the drone. "Parasites" is read as Resonestor.
- An interim `feasibility.md` landed at the end of turn 6 and is folded in. Resonestor, drone, delay and the web build are still to come in it.

## Positions (proposed, not approved)
- **Clouds FX** page 1: Freeze, Position, Size, Pitch, Density, Texture, Feedback, Mix. Density starts at 80 %, not 70 %.
- **Clouds** page 1: Freeze, Position, Size, Sound, Density, Texture, Feedback, Reverb. Same places as the effect; Sound for Pitch, Reverb for Mix.
- Latch on page 2. The two sounds keep separate settings, if the engineer can save them.
- Drone: one note at a time, from C3, about half a second to change notes, Granular first, Spectral second (its cost comes in lumps). Never Loop.
- Answering is a patch: `Gaps` as a jack source, Rate sets how long a silence counts, Position skips the silence.
- Freeze shuts at once if any sound is in the memory; otherwise `Waiting`.
- A project saved while frozen comes back with its sound.
- Stretch is designed as a working mode, on the coordinator's instruction; a fix from our side is being tested. This replaces "Stretch stays off the lists" at the end of my turn 6 in `../jam.md`, which I was asked not to edit.
- No Stretch result of mine stands: I only read its code. `self-oscillation.md`'s Stretch column is invalid too.
- Mix happens outside the module; through it the dry sound loses 9 dB.
- Changing Memory, or entering or leaving Spectral, wipes the memory, so it waits while frozen. The saved sound must also store its mode.
- Freeze jack: shut when Freeze + Amt x source >= 0.5.
- Eight jacks, eight pages on the effect. Blend To picks what the Blend jack reaches.
- Fallback: Patch replaces Texture on both plug-ins.
- Switch over the growing sound. A new strike over a living note mostly vanishes.

## Measured
- `seed-pitch.cc/.py`: seeds hold their note from C3 up; the first note wins unless Feedback drops for about 0.5 s; Granular sustains only near the ends of Density.
- `alive-pitch.cc/.py`: moving Pitch while alive ruins the note; frozen, it follows roughly.
- Resonestor's Freeze keeps the last note's voice from being taken over. It still fades.
- Sine seeds, best quality, few settings. Nobody has listened.

## Settled from code
- Stock Clouds' outputs are a stereo pair. The two-output pattern doesn't apply.
- In Resonestor, Feedback sets harmonics, Reverb staggers the chord's strings, dry/wet is distortion.

## Open
- Owner, with buttons: Resonestor's own stereo control (recommended), or his A > B and Spread? Did "parasites" mean only Resonestor?
- By ear: all of it, first the half-second handover, levels between the two sounds, and starting values.
- Engineer: Resonestor's cost, separate settings per sound, Parasites beside stock with clashing names, the Stretch fix, spreading out Spectral's work.
- Device tests 1, 3, 4 and 6 in `params-spec.md`.
- Whether Random Mod is wanted, since every jack's LFO has random shapes.

## Next
1. The director closes the jam and picks the sheets.
2. With the visual designer: the concept sheets, including what every page-1 knob does in each mode.
3. Before the owner sees them: check each 9+ concept against `jobs.md`.
