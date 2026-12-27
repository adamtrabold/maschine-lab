# Notes: design director

**Where it stands (2026-12-27):** round 3 scored (`scores.md`): **E 9, ready for the owner.** A 6, B 7, C 4, D 8 go with it on the same sheet, each with its opinion.

## After round 3
- All six fixes landed. I corrected one table cell by hand (Frings FX pads also add a strum).
- **Most likely pushback:** the full panel is a tap further away; Rules is a full screen on a phone. Neither changes the idea.
- **If he turns E down,** write his reason here first: it's the best signal of what a 9 means to him.

## After round 2
- **Blocks 9:** the behaviour table he named isn't drawn. Also no control for dropping a plug-in in, and page 1's middle knobs look free when their order is a rule.
- **Pattern across rounds:** what he asked for plainly gets written, not drawn. Check his nouns against the frames before scoring.
- **Answered:** E feels like one site. Thick reads as "a rule fixed this" with one caption; "Fits / Breaks it, for a reason" works.
- **Checked:** Plates' and Frings' output defaults and Spread's direction match `STRUCTURE.md`; the Beads file names exist.
- **For the build, not the sketch:** `BEHAVIOUR.md` isn't written; Safari's visible height isn't measured; Rules may be crowded on a phone.

## After round 1
- **Blocks 9:** "How it's built" is the same four boxes everywhere; no panel shows the touch strip; D only lets you read rules; B hides the plug-ins that break the pattern.
- **Decided:** C killed as the site, stays on the sheet as rejected. The underside lives in "How it's built". Thick line = "a rule fixed this", nothing else.
- **Changed my mind:** mixing no longer waits for the owner; E is drawn beside A–D.
- **My favourite was the block; it got 7.** It isn't a front door. Don't let E score 9 just because it contains it.
- **To check when scoring E:** does it still feel simple, or is it five concepts in a coat? Is every fact in one place? Can he tell what thick means without a legend?

## Positions from jam pass 1 (some overtaken by round 1)
- Test for everything: the site is for the *next* plug-in; the seven are its evidence. Across / under / why = one idea ("every fact hangs on something you can hold"); "under" leaves the knob and becomes its own option.
- Five options for the sheet, by what you meet first: instrument (visual's lean + S1 + across + why), block (D2 + chart + blank + V4 as its opening), dictionary (D1), underside (V2, shared route once), plain (D3). Don't merge before he reacts.
- Dead: S1 as its own option, S3 as front door, V3 as a direction, "five hands" tour, a line from every knob to its part.
- My favourite is the block. Score it hardest.

## Checked
- `site/param-tables.js`: 349 knobs, 159 distinct names; 5 names in all seven, 58 in only one. Page 1: slots 3, 4, 5 = Size, Pitch, Density in the four Beans/Clowns plug-ins; slot 7 Freeze in the same four; slot 8 Dry/Wet in five.
- Dry/Wet has three meanings (`facts.md` §6). Same-name-different-thing also: Spread, Position, Feedback (`facts.md`, Disagreements 3).
- Principles and architecture are generated, but their text is hand-kept in `gen.py` and the body files; code anchors are checked, wording isn't.
- Read the 390 and 1440 stills: tabs wrap to two lines at 390; boxed label/fact rows have equal weight.

## Not checked
- Whether sound can carry across a plug-in change in the web engine.
- Whether 8 knobs + 16 pads fit Safari's visible height at 390.
- How much of `STANDARDS.md` a script can turn into rulings as written; tagging rules by word would be new.

## Likely owner objections, for scoring
- "I can't think about this in the abstract": the sketch must show real knobs and real words.
- Too clever to find the behaviour table (dictionary, underside).
- Pads pushed down or slower to reach than today (all but the instrument).
- The plain one copying synths-to-go; he said that site isn't perfect.
- Anything added that he removed: sound button, status line, extra header copy. Visual's one-sentence intro at the top is a risk here: he cut that copy on 12-22.

## Next
The owner looks at the sheet. After he picks: check `handoff.md` against what he approved and `owner.md`. For the build: `BEHAVIOUR.md` must exist first; measure the panel in Safari; every table cell needs its source checked, since the sketch's words came from `facts.md`, parts of which are spec only.
