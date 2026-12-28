# Notes: product designer (visual)

## Where things stand (2026-12-21, after concepts turn)
Concept phase, step 3. Kit, Hold and Grid each have a "How it looks and feels" part, and `concepts/sheet.html` shows all three side by side in line sketches. The director hasn't scored; the slots on the sheet are empty. Nothing is approved. `jam.md` turn 3 holds the director's rulings, which replace anything below that disagrees.

## This turn: what I changed and why
- **Hold FX:** Reverb to page 1, Feedback to page 2, because Feedback does nothing while held. Freeze's middle position renamed `Pads` → `On press`.
- **Grid:** Time and Size always read in steps, so only Density's text depends on Seed.
- **Kit:** no table change. The comb on the string gives Time one meaning. Knob 5 is "make it a kit" on both plug-ins.
- **String:** newest is now at the **right** (I had it at the left), so Kit's pieces read 1 to 16. Side effect: turning Time up moves a bead left.
- **My view:** no concept killed. If Kit wins, take Grid's repeat pads as a third `Pads` value and drop the rest of Grid.

## The sheet
- One hand-editable HTML file; Inter loads from `site/fonts/`, so serve from the worktree root (falls back to system fonts).
- Tokens are the site's, light only. Ink only: solid = pressed, sounding, or the knob that makes the idea. The wobble is an SVG filter.
- Rendered and looked at, at 390 and 1440 (DPR 2, port 8772): no sideways scroll, nothing clipped. Columns sit side by side from 1180 px. At 320 px a few knob labels run slightly wider than their column.
- Hold's FX is drawn with Freeze on `On press`, though it loads on `Live`; the sheet says so.

## Open from this turn
- Systems: happy with the Hold swap and the Grid read-outs, including the `+` between steps?
- Builder: can the text formatter know the tempo, for steps?
- Everyone: nothing has been heard. Kit depends on whether a slice of a loop sounds like a clean hit.

## Proposed, not approved
- **Pages line up by column:** page 2 holds the second job of the knob above it. Page 1 reads "which piece" (1–4), then "how it's played" (5–8). Tables for both plug-ins are in jam.md.
- **Read-outs use only the knob's own value** where possible (device test 4). Density needs Seed's value when clocked; Freeze's text can't show a freeze from a jack.
- **Renames on the instrument:** Feedback → Bank, Time → Wave, Dry/Wet → Grains.
- **Patch source default is `Random`**, not `Off`, like Plaits' `Env`.
- **Freeze on the instrument = sustain pedal**, with the steady tone free to play over it. The ADSR must not close on the held chord (unsolved: how the two combine).
- **Beads FX first**, instrument second.
- **Pads = 16 numbered places** in the caught sound, if effects receive MIDI (test 3).
- **Web page: "the string"**, one diagram of the recording with grains as beads. Real grain data only.
- Separate `Grains / Delay` knob on FX page 3, so leaving delay doesn't land on 4 s grains.

## Dropped
Freeze + Time as one knob (loses Time while live); several caught sounds per project (file manager).
Quality as the module's light colours (the device can't show them).

## Facts checked in the source (beads-spike worktree)
- Size: 0% = 4.0 s backwards, 33% = 8 ms, 98% = 3.3 s forwards, then Delay above 99% (back below 98%). Computed from granular_player.h ComputeGrainDuration; reverse in delay_granular_player.h:52; delay thresholds in processor.cc.
- Recording length in stereo: digital 4.0 s, vintage 8.0 s, clean tape 10.7 s, dirty tape 16.0 s. Calculated from processor.h buffer bits and rates, not measured. A mono input would double them.
- Density free-running: about 131/s at 0%, falling to under 1/s near the middle; silent from 48 to 52%.
- Pitch knob flat spots: 0, 1, 3, 4, 7, 12, 24 st (cv_reader.h:121).
- Frozen synth grains hold their level (wavetable_grain.h:182); no new grains start (wavetable_granular_player.h:52).
- "Vintage", "Tape", "Worn" are my value names, not the module's panel names.

## The page today
Seen at 390×844 and 1440×900, with the opening sound dialog up. Two dark windows of four knobs each, pads below, a label column on the right; diagrams are 1.5 px ink on grey. The string should sit with those and add no colour.

## Open
- Builder: report live grains to the page without editing upstream; refresh Density's text when Seed changes.
- Systems: agree to the Grains / Delay knob? If only page 1 shows, which slot does Patch replace?
- Director: is the string the page's heart or decoration?

## Next
The director scores all three on the sheet. Then the winning concept goes to the owner, or back here with objections.
