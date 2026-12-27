# Notes: visual designer

**Where it stands (2026-12-27):** round 3 drawn, E only. The director's six fixes from round 2 (E scored 8) are in `concepts/sheet.html`. E's director block still holds the round 2 score, to be replaced when it's re-scored. A–D unchanged. The owner hasn't reacted yet.

## Round 3: the six fixes
1. Compare on Strip, all seven rows (frame 3), beside Dry/Wet (frame 4).
2. The whole behaviour table, twelve behaviours by seven plug-ins, replaces the desktop front door. At 390 it scrolls inside its frame with the first column fixed (checked by scrolling it: `/tmp/sheet3-table-scrolled-390.png`). It shows about two plug-ins at a time there.
3. "Drop one in" with the seven names (frame 5). Frame 6 shows two of them dropped in.
4. Knobs 2–6 are named in the rule's order: dashed ring, name inside the rule, plus "a module without these keeps its own order". This answers old open question 2.
5. "The module's own code" has a plain outline.
6. "Never reorder" sits on the `BeadsParams.h` line; the separate row is gone.

The table's words are in `TABLE` in `build.py`, shortened from `facts.md` sections 1–5, 9 and 12. The Strip frame reads the same list, so they can't disagree. When `BEHAVIOUR.md` exists, use its wording instead.

## The sheet
- `notes/sheet-tools/build.py` writes `concepts/sheet.html`. **It now keeps every director block as it stands in the HTML,** so it's safe to rerun after scores go in. Checked: A–D came through unchanged.
- `notes/sheet-tools/shot.js` renders `/tmp/sheet3-*.png` and prints overflow and text under 12 px. Last run: only the table's own frame scrolls sideways, at 390; nothing under 12 px.
- Length at 390: about 21,300 px in all. Jump links at the top.

## Decisions in E, and why
- One meaning per mark: thick = a rule fixed its place, and nothing else. Selected = box, broken rule = ×, sounding = green, nothing here = grey, undecided = dashed. (The director: thick can't also mean "selected".)
- Bend and touch strip share a row, so the panel is about 590 px, name to last pad.
- The top line starts with what the plug-in is, not blank. This differs from systems' "blank until then"; the director should decide.
- Beans page 4 is drawn as a break with a reason. `docs/STANDARDS.md` "Knob order" 4 allows amounts on page 2 when they're knobs on the module.
- Quotes: signed Adam, only on the thing he was talking about. Knob order = `owner.md` line 112; two outputs = line 61.

## Fixed in A–D after the second fact check
- Quotes signed Adam. The Bank quote is gone from B's Reverb frame.
- Frings FX is "your sound through those strings": at its default Polyphony 1, a strum doesn't change the string sound.
- Clowns' Freeze: new notes restrike one string voice. The untested "frozen sound after a reopen" isn't only Beans.
- Thick outlines removed from everything that isn't a rule.
- Not changed: D still draws play buttons where it promises pads. The director's comments refer to these sketches, and E has the real pads.

## Not checked
- A real iPhone: thick against thin in daylight, and whether 590 px clears Safari's bars.
- Playing straight from the front door: the engines (826 KB, systems' figure) load on the first press.
- Plates at its defaults is fine (VA engine), but facts.md says Chiptune never stops and Speech is only a click at their defaults. The owner hasn't been told. That's a plug-in matter, not the site's, but he'd hear it here.

## Open questions
1. The top line before the first touch: blank, or what the plug-in is? (director)
2. Is Rules too much for one phone screen? If so, the pattern gets its own page. (director)

**Next:** the director re-scores E; then the owner.
