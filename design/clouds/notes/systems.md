# Notes: product designer (systems focus)

## Where things stand (2026-12-21, jam pass 2, turn 4)
- My turns are 1 and 4 in `../jam.md`. `jobs.md` and concepts aren't started.
- `feasibility.md` hadn't landed. Assumed: one stock Clouds fits the processor, the mix can happen outside the module, a saved project can't carry the memory.
- The owner hasn't said whether he wants an instrument. Both outcomes work: B is separate, and dropping it takes nothing from A.

## Positions (proposed to the team, not approved)
- **A, patchable effect,** contains Alive. **B, instrument:** Resonestor leads, because the first pad makes a note. **C, answering:** may be only a Freeze setting.
- Page 1: Freeze, Position, Size, Pitch, Density, Texture, Feedback, Mix. Mode on page 2.
- Page-1-only build: slot 7 becomes Patch, whose setups include the mode.
- Eight jacks, eight pages. Blend To picks what the Blend jack reaches.
- Freeze jack: shut when Freeze + Amt x source >= 0.5. On + Saw Up at 1 bar is open one beat, held three.
- Freeze reads Off, On, In Gaps. In Gaps has its own detector, because the follower is too late and its scale is wrong.
- Hiss always on at about -90 dBFS. No burst in A.
- A wiping change waits while frozen. Freeze with nothing caught reads Waiting.
- Stock modes only in A. Oliverb and Beat-Repeat could be later plug-ins.

## Measured (code: `alive-pitch.cc`, `alive-pitch.py`)
- Self-sustaining sound doesn't hold a pitch other than 0. It climbs to hiss, falls to rumble, or dies.
- Grown at 0 and then frozen, it follows Pitch roughly. Spectral is the least accurate.
- Feedback to 0: a 40 dB fall takes 0.4 to 0.7 s.
- One setting of the other knobs only, and nobody has listened.
- Resonestor was run by the orchestrator, not me: `../mods.md`, last section, and `resonestor-test.cc`.

## Settled from code
- Stock Clouds' outputs are a stereo pair in all modes and qualities. No A > B, no Spread, no `OutputPair.h` hook.
- Resonestor: my reading is that the pattern doesn't apply, because its two voices alternate on each trigger. Confirm with the owner if B goes ahead. The hook would sit right after that mode.
- The module's "stereo spread" is called Grain Pan here (director, turn 3) and only acts in Granular.

## Open
- Owner: instrument or not. Level matching on dry/wet only if measurements show a dip.
- By ear: starting values, Alive's level on headphones, Bar Freeze's reverb, Spectral's tuning.
- Names: the shared key/fixed "Pitch" knob clashes with Clouds' Pitch; the 7.4 s memory setting needs a short name.
- Whether Random Mod is wanted here, since every jack's LFO already has random shapes. Kept for consistency.
- Device tests 1, 3, 4 and 6 in `params-spec.md`.

## Next
1. Read `feasibility.md`; revisit the three assumptions.
2. After the visual designer and director close the jam: write `jobs.md` with flows for catching, playing the catch, growing and stopping, returning to live, and reopening a project.
3. In the concepts: what every page-1 knob does in each mode.
