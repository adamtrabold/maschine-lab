# Notes: product designer (systems)

## Where things stand (2026-12-21, after jam turn 1)
Concept phase. Turn 1 is in `jam.md`. Not written yet: `jobs.md` (after the jam) and concepts.
No director steering yet. Builder's `tech.md` wasn't there when I wrote.

## Method
The ten jobs in `jam.md` were written before any spec or source. Only job 1 is the owner's words;
the rest are inferred. Source read: beads-spike worktree. Manual: one search and one fetch, seen as
a summary, not the page itself. It said 8 wave banks; the code has 12 (synth.h:43).

## Proposed, not approved
- Two plug-ins: Beads (instrument, synth mode) and Beads FX (grains, delay). The module switches on
  an unplugged cable, not silence, so loading place replaces detection.
- Seed knob: Free / Clock / Pads. Clock uses the module's divider and probability.
- Chords from one engine: each new grain takes the next held note. Steady oscillator follows the last
  note and needs the ADSR on its level.
- Freeze gets a jack; pads freeze and pick slices only if effects receive MIDI (device test 3).
- The four attenurandomizers are the jack Amt knobs. No Random Mod on Beads.
- Input defaults to fixed 0 dB, Auto as a choice. Caught sound saved in the project if possible.
- Density must not default to the middle in Free or Clock (silent).

## Two-output pattern: does not apply
Checked in all cases (jam.md has file:line). L/R is a stereo pair. The hidden gate setting puts a
trigger voltage on the right; left out. So no OutputPair hook.

## Left out, with reason
Mono mode and Trim: behind ENABLE_ADVANCED_FEATURES, which ui.h:43 has commented out, so they aren't
in the shipped module. Calibration and autosave toggles: hardware only.

## Open
Builder: state size (768,000 bytes), divider on the downbeat, simultaneous notes each getting a grain.
Owner, later: dry level (module drops it about 2.5 dB). Visual: labels on the instrument, showing "caught".

## Next
Visual designer's turn. Then react, write `jobs.md`, build concepts together.
