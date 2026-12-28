# Final review, web and records: Beans and Beans FX (2026-12-21)

**Verdict: BLOCKED** (two small fixes). Commit 3e5387947a73da3652c03a556e49df024d9e5533, tree
cfd5316c8fb0a5195f553a03f5b160c3b2ef2099 (confirmed), against origin/main 20ccaf4. Scope: site/, web/, docs/,
README, HANDOFF, CLAUDE.md, design/. Plug-ins, dist/ and INSTALL.md are the other reviewer's.

## Blockers

**B1. Frings and Frings FX no longer reopen on their own tab (regression, reproduced).** The page writes
`#frings` / `#frings-fx` into the address, but the boot line (`site/index.html:2272`) no longer reads them:
the merge kept the Beans branch's older line and lost main's `h==='#frings'` and `h==='#frings-fx'`.
Main: `#frings` opens Frings; pick Frings FX, reload, Frings FX. This commit: both open **Plates**. An iPhone
reloads background tabs, so he would meet it. `page_dump.js` and `panel_shots.js` can't see it.
*Change:* accept both again, keep `#beans`, `#beans-fx` and the older links; check all nine addresses.

**B2. The generated pages say things that Beans made untrue** (`DESCRIBES` was moved to 2c0a792 over them):
- `architecture.body.html:46`: "the DSP always runs at 48 kHz". Beans FX runs at 24, 32 or 48; the page's own diagram says so.
- `gen.py:498`, under "All five match": "Plug-in folders, five files each; ResonatorParams.h holds two tables". `plugins/plugins/beads/` has 12 files, and BeadsParams.h holds two tables too.
- `principles.body.html:50`: "Each plug-in folder has the same five files" (its source, `plugins/STRUCTURE.md:79`, too).
- `principles.body.html:67`: "none is planned yet". Already on main, but Clowns is in the README as being designed.
*Change:* correct the texts and STRUCTURE.md, re-run `gen.py`.

## Findings (not blocking)
1. Beans, Jacks, with Note patched: the caption reads "Pitch Key: pads play their own pitch". On Beans that knob is **Key/Fixed**; Pitch is another knob (`drawPads()`).
2. Unknown ?3, linked from Beans FX's MIDI note, gives a fallback for Frings FX only. The shared "Gaps" list is about Plates and Frings, each named; it leaks no false claim into Beans.
3. After Sound off the Grains caption can keep its last text ("The held sound, still playing") until the next redraw. Seen in two of three tries.
4. When this lands: tick "Web page" and "Reviewed" for Beans and Beans FX in README, and change HANDOFF's "for its final review".

## Nits
- `design/beads/spec.md` gives Note Base as C-1–G8. The table is 0–127, which is C-1–G9, as the page says.
- The page header still says "Spec v1.2 · 18 Dec · not on the unit yet", and the footer v1.4 (both on main already).

## Reproduced (run here)
- **Playing, 390×844 and 1440×900, DPR 2, port 8781:** Beans and Beans FX, all 6 pages, every knob dragged (two-way switches need a drag of 120 px or more, as on main; mine was 90, so Freeze was tested by its button and the others not by drag). Pads, pressure, Jacks patching by click, all Patch setups of the page-1 switch, four sound sources, 150 fast plug-in switches with notes held, sound off/on. No console errors. The strip and bend were set in code, not dragged. The Samples source was selected with no files loaded.
- **Long play:** 4 minutes of Beans FX at full Density on the phone size: no error, no silent moment, heap steady at 10 MB, load median 21 %, highest 53 %. The audio clock ran 0.8 % behind the wall clock on this shared machine; a 25 s control showed no lag on main or here. I can't rule out short dropouts.
- **Engine offline:** 10 minutes of random settings each: no NaN, never above full scale, memory unchanged (19.9 MB; main 18.2 MB).
- **The diagram is real:** clicks recorded at known times were heard exactly where a bead stood: 139 of 139, within 5 ms, in all four Qualities at three Times. Bead height matches Pitch at five settings; Delay beads match the heard repeats within about 4 ms; silent middle gives no beads and no sound; frozen, the line is unchanged and beads go on; a held synth chord stays unchanged.
- **Fidelity:** 44 cases rendered against the plug-ins built in rev2a. Beans: five identical, the rest 96 dB or more below the peak, as recorded.
- **Plates, Frings, Frings FX:** web bit-identity 595 identical, 6 as listed. page_dump: 9,072 lines, differing only in header, picker, "real code" line and credits. 24 of 26 stills identical, the other two show the header. The exception is B1.
- **Builds:** `web/build.sh` reproduces mi.wasm (d7d7b8c7b4d3…) and param-tables.js; `gen.py` reproduces both pages. I spot-checked the Beans, web and site line references: they point at the right code. Both pages: no errors, no sideways scroll.
- **Impeccable:** index 21 → 22, architecture 10 → 10, principles 6 → 6, as LOG says.
- **WebKit:** tried once; the download is blocked here (HTTP 403). **Nothing was tested in Safari.**
- **Records:** no line of owner.md, LOG or BACKLOG on main was removed; backlog numbers unique; all 53 commits by the owner, no AI attribution; the publish set holds no notes files.

## Only read
- Knob explanations, Jacks notes and ranges against spec.md and the exported tables: they agree, apart from the points above. No slices, grid or kit feature; "slice" appears only for the module's own frozen Delay.
- **Safari:** same worklet, compiler flags and imports as the engine on main; memory views are remade after growth; a missing `performance` in the worklet is handled; touch areas set `touch-action`; sound starts from a tap. New risk is load: the diagram redraws up to 30 times a second. BACKLOG 80 covers the iPhone test.

## Open tasks found outside this work
- The page doesn't handle Safari interrupting audio (a call, a locked phone): the button would still say Sound on, and need two taps. Read, not reproduced; same on main.
- `page_dump.js` / `smoke.js`: add a check that each plug-in's address reopens it (would have caught B1).
