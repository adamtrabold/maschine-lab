# Notes: visual designer

**Where it stands (2026-12-27):** jam pass 2, turn 2 done. "How it looks and feels" added to concepts A–D. `concepts/sheet.html` drawn and checked. No director scores yet, no owner reaction yet.

## The sheet
- Built by `notes/sheet-tools/build.py` (writes `concepts/sheet.html`). `notes/sheet-tools/shot.js` renders it to `/tmp/sheet-*.png` and prints overflow and text under 12 px. **Edit build.py, not the HTML; but rebuilding overwrites anything typed into the HTML's director blocks,** so once the director has filled them, edit the HTML directly.
- Director blocks: `<!-- DIRECTOR A -->` … `<!-- /DIRECTOR A -->`, with empty `<dd>`s for score, opinion, what I'd change.
- Checked at 390 (dark host) and 1440 (light host): no sideways scroll, no element overflows, nothing under 12 px. About 11,700 px tall on a phone, so it has jump links.
- Values are the real on-screen defaults, read from the running page (Plates, Beans) and `site/param-tables.js`. Behaviour comes from `facts.md`; quotes from `design/owner.md` lines 107 and 111.

## Positions (mine, not decided)
- Line weight is the visual language: thick = a rule fixed it, thin = the plug-in chose it, dashed = undecided. Grey = doesn't have one. Lamp green = note held, only.
- B reshaped: seven names and pads under the block; tapping a name drops its knobs into the blanks while the rules stay still.
- C: kill as the site, keep as a Words page plus the "taken" check when naming a knob.
- A: add "All of Beans" (twelve lines at once). B replaces A if B works.
- D is the one to beat. My pick today: D's front door and Compare + B's block for deciding. He should see them unmixed first.
- Explain on release, fixed two-line space above the knobs. No motion before the first press.

## Changed after the director's turn
- V3 (break the rule) dropped. V2 (lid) is only the shared drawing now. "Five quiet marks" on knob 8 was wrong: three meanings.

## Not checked
- Thick vs thin (2.8 vs 1.3) on a real phone in daylight. B depends on it.
- Whether eight knobs + sixteen pads clear Safari's bars on a real iPhone (about 500 px in the sketch).
- Whether each plug-in's sound can start straight from D's list without loading delay.
- (Checked) "The website skips the shell" is right: `web/src/web_glue.cpp` does the VST3 classes' job instead.
- facts.md marks some behaviour as spec only, including Clowns' Freeze (C, frame 2).

## Open questions
1. Do thick and thin read at a glance? (director)
2. Knob 1 has exceptions (Beans FX and Clowns start with Feedback), so the sheet says "if it has one". Is that how the block should draw a rule with exceptions? (systems)

**Next:** the director scores all four on the sheet; then the owner reacts; then mix.
