# Site build notes (builder, 2026-12-18)

Single static page: `index.html` (inline CSS/JS) + `fonts/` (Inter subset, self-hosted woff2, OFL licence alongside). Relative paths only; ready for GitHub Pages. Needs an http(s) origin for the fonts (file:// blocks them via CORS; Pages is fine). Screenshot script: `/home/claude/mplus/tools/shots.js` (serve the folder on :8765 first).

## Conventions followed
- Herbarium system: palette from the brief (ground #E6E4DF … ink #1B1B19), lamp (green only for "note held"), snapshot rule in the header, label + slips on the right at desktop (work left, 372 px label), sticky filter row with 2 px underline, A/B word toggles, 44×20 ink switch, 8 px grid, 16/48 px margins, breakpoints 600/1024.
- Prototype loads Inter from Google Fonts; that host is blocked here, so I self-hosted a subset of the system Inter (same face). Tabular figures are on values only: Inter's tnum also widens hyphens, which made "plug-ins" read "plug - ins".
- Prototype palette in app.html/index.html (#EBEBEB…) differs from the brief's palette; I used the brief's (matches common-how-it-looks-and-feels.md).

## Facts taken from source, not from the spec (flagged)
- Engines that skip the LPG: voice.cc registers 6-Op ×3, String, Modal, Kick, Snare, Hi-Hat as already enveloped. Chiptune and Speech set it at run time ("sometimes").
- DX7 patch names (decoded from plaits/resources.cc syx banks, bytes 118–127), index = floor(H × 1.02 × 32). Plaits chord names from chord_bank.cc (same 11 as the spec's Rings list), index = floor(H × 1.02 × 11).
- Rings FM Voice ratio from lut_fm_frequency_quantizer (shown as ×0.50 … ×8.00).
- Rings polyphony 3 pattern: kPingPattern {1,0,2,1,0,2,1,0} (part.cc); strum moves to the next voice before the new note sounds.

## Spec ambiguities / gaps (also listed on the page)
1. P-Voice "page 2" has 14 knobs (9–22) = pages 2 and 3 at 8 per page. Drawn as 3 pages.
2. Vel Target Strike feeds the audio input; Peace models ignore the input. Does Strike do anything on Peace? (Shown as a gap line when a Peace model is picked.)
3. Touch strip (CC1) depth into Morph / Position isn't given. Shown as "+ strip N", no %.
4. R-Res FX: touch strip and pressure not mentioned. Left out of its wiring diagram.
5. R-Res FX Bend: no range/default. Drawn as 0–24 st, default 2 (like R-Res).
6. Pitch Env in Drone is "forced to 0" but its display text isn't specified (Timbre/Morph Env say "off"). Shown dimmed with the knob value kept.
7. W Steps text between "Smooth" and "Steps" not given. Shown as %.
8. Voice allocation: "oldest first" read as: free voice idle longest, else steal the oldest note. Mono/Legato note-off with another key still held (return-to-note?) isn't specified; the model just releases.
9. R-Res pressure has no "rack" equivalent in the table; labelled "like a sustain pedal" (systems notes).
10. Dimming a knob (e.g. Glide outside Mono/Legato, W Div outside Tempo) is an illustration of "does nothing here"; the unit can't dim. Not a proposal.
11. Wander curve: glide length = (1 − Steps) × tick period, raised cosine; values = average of two draws. My reading of the spec, not lag_processor.cc line-for-line.
12. Mode diagrams are generic LPG engines; how Gate behaves on engines that skip the LPG (other than "sustained 6-Op") isn't in the spec, so it isn't drawn.

## Checks
- Playwright, 390×844 (touch, DPR 2) and 1440×900 (DPR 2): no console errors or warnings, no horizontal scroll (scrollWidth = 390 / 1440). Real mouse drag on a knob changes its value.
- Shots in `shots/` (phone-* and desk-*): top, knobs (default, 6-Op patch name, Chords + Drone, pages 2/3, fallback), wiring (P-Voice, R-Res, FX), modes + LPG grid, voices (poly 4, legato), Wander (tempo, stepped 1/4, note), unknowns, R-Res knobs (Sym Chord, Peace), strum poly 2 / 3, velocity hit, FX knobs + chain, full page.
- Not done: design gate / Impeccable (none provided); no fresh review; not committed to git.

# Playable panel (2026-12-18, web build)

The page now plays sound: the P-Voice / R-Res / R-Res FX engines, compiled to WebAssembly from the
same source as the plug-ins, run in an AudioWorklet (`engine-worklet.js` + `mi.wasm`). The deck at
the top is a functional stand-in for the unit (two windows, 8 knobs, pads, strips, transport) in
this site's own style, not a replica. Build, fidelity numbers and decisions:
`/home/claude/mplus/web/NOTES.md`. Licenses for the code in `mi.wasm`: `LICENSES.txt`.
