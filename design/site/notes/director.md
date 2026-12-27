# Notes: design director

**Where it stands (2026-12-27):** round 1 scored (`scores.md`): A 6, B 7, C 4, D 8. Nothing at 9. Round 2 draws E = D with B's pattern as the page where you decide (exact parts in `scores.md`).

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

## Open
1. How deep "How it's built" goes on a phone before it turns back into today's architecture page. (systems)
2. Does the whole panel, strip included, fit an iPhone in Safari? Not measured.
3. Do the drop-in and its breaks read without explanation? (visual)

**Next:** systems writes E, visual draws it beside A–D, then I score E.
