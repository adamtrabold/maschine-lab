# Notes: product designer (systems)

## Where things stand (2026-12-21)
Jam closed after one pass (`jam.md`, turns 1 to 3). `jobs.md` is written: 12 jobs, 9 flows. No concepts
yet; they wait for the builder's facts. `tech.md` didn't exist when `jobs.md` was written.

## Settled by the director
- Two plug-ins, shown as one module. FX first for design and first listen; both land together.
- Page 2 sits under page 1, column by column. Freeze is slot 1 on both.
- Instrument labels: Bank, Wave, `Osc>Grains`. Bank on page 2 slot 1; if only page 1 shows, it replaces Reverb.
- `Random` is the unpatched source. No Random Mod, but tell the owner.
- Save the catch in the project if the builder can.
- No `Grains / Delay` knob: the switch takes 1.5 s. I agree. Freeze is the punch.
- Numbered pads are the Time jack with Note as source, not a new feature.
- Concepts differ in kind: Kit, Hold, String.
- Two-output pattern doesn't apply (reasons in jam turn 1), so no `OutputPair.h` hook.

## Found while writing the flows
Four things for the concepts, listed in `jobs.md`: long grains collapse neighbouring pads, pads run newest
to oldest and Amt can't flip them, pads mustn't transpose in Kit, Kit needs one named setup.

## Open
- **Builder:** ADSR on the steady tone only (job 7 depends on it), steps-ago pads, live grain reporting,
  saving the catch, downbeat, simultaneous notes, Density text refreshing when Seed changes.
- **Owner:** loudness at Dry/Wet 0%; chords shared among grains or last note only.

## Next
Read `tech.md`, mark each "unproven" flow proven or not, then build the concepts with the visual designer
and check each 9+ concept against `jobs.md`.
