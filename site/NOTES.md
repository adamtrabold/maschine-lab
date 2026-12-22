# Site build notes (builder, 2026-12-18)

**Renamed 2026-12-21** (owner: "Change names of. plaits to plates, and rings to frings", "Frings FX"): Plaits → **Plates**, Rings → **Frings**, Rings FX → **Frings FX** on the page, its tabs (`#plates`, `#frings`, `#frings-fx`; the older `#rings`, `#rings-fx` still work) and in the tables (`LAB_PARAM_TABLES.plates`, …). Entries below written before then use the old names for the same plug-ins.

Single static page: `index.html` (inline CSS/JS) + `fonts/` (Inter subset, self-hosted woff2, OFL licence alongside). Relative paths only; ready for GitHub Pages. Needs an http(s) origin for the fonts (file:// blocks them via CORS; Pages is fine). Screenshot script: `/home/claude/mplus/tools/shots.js` (historical path, before the repo; now `web/tools/shots.js`) (serve the folder on :8765 first).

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

The page now plays sound: the Plaits / Rings / Rings FX engines, compiled to WebAssembly from the
same source as the plug-ins, run in an AudioWorklet (`engine-worklet.js` + `mi.wasm`). The deck at
the top is a functional stand-in for the unit (two windows, 8 knobs, pads, strips, transport) in
this site's own style, not a replica. Build, fidelity numbers and decisions:
`/home/claude/mplus/web/NOTES.md` (historical path; now `web/NOTES.md` in this repo). Licenses for the code in `mi.wasm`: `LICENSES.txt`.

# Architecture page (2026-12-21, mapper, Job 1)

`architecture.html`: signal/control flow, code map, build and test map, state and IDs, where the code
disagrees with HANDOFF.md, modularity findings. Read from the code at commit 3051426 (tree 178c53f), not
the notes. Linked from the footer of `index.html` (one edit there, nothing else changed).
- Made by a generator kept outside the repo (`/home/claude/out/archgen/gen.py`): every file:line on the page is
  looked up at generation time and the build stops if an anchor is missing. Boxes carry their
  file:line as a hover title; each section has an "Evidence" list.
- Same system: CSS copied verbatim from `index.html` (tokens, type, label + slips, `.fig`, `.gaps`,
  `.uitem`, nav). New rules, marked in the file: figure max-width, the wide code map scrolls inside its
  frame on phones, `<details>` evidence lists. Box kinds use existing tokens only: ours = ink 1.5,
  NI = cell fill + ink2, upstream = ink2 dashed, outside = rule, proposed = ink dashed.
- Light only for now (owner, 2026-12-21); dark mode is a separate later job.
- Checks: Playwright 1440×900 and 390×844, DPR 2: no console errors, no horizontal page scroll
  (the code map scrolls inside its frame on phones), the footer link opens the page.
  Impeccable 4.13.16: index.html findings identical to the baseline (21); architecture.html 11, all
  from the reused system (10.5 px section caps, 11.5 px legend/caption, Inter, the ground colour).
- 2026-12-21, review round 1: all 17 fixes applied through the generator (code-map edges to the SDK
  and to upstream display names, Env-row count, build-map library and tool/test targets, web build
  steps, zig not pinned, state load order, wording). Checks re-run as above.

# Architecture page to the refactor; principles page (2026-12-21, mapper)

- `architecture.html` redrawn against the code at b5684bc (`refactor/integrate` + docs): NotePlugin
  flow, the table → JSON → `param-tables.js` flow, the code map by layer (`core/{vst,engine,params,dsp}`),
  the build map (two CMake functions, the repo-relative web build), the harnesses, state, a new
  handoff check, and "Modularity: done / still open" (open items from the hand-backs' backlogs).
- Code-map arrows now come from a scan of every `#include` in the mapped files; the generator stops
  if the drawn arrows and the scan differ. Generator: now in the repo,
  `web/tools/site_pages/` (its README says how to run it; the first one was never committed).
- New `principles.html`: plain-language summary of `plugins/STRUCTURE.md`, `docs/STANDARDS.md`,
  `docs/PROCESS.md`, adding a plug-in, one layers diagram; links to the full docs on GitHub (main).
  Same CSS as `architecture.html`, no new rules. Linked from the architecture page and from the
  `index.html` footer (one edit, next to "how the code is built").
- Checks: Playwright 1440×900 and 390×844, DPR 2, both new pages: no console errors, no horizontal
  scroll; footer links open both pages. Impeccable 4.13.16: index.html = baseline (21);
  architecture.html 10 and principles.html 6, all from the reused system (10.5 px section caps,
  11.5 px legend, Inter, the ground colour). Native build + ctest 4/4 and `web/build.sh` re-run on
  the branch: tables, `dist/` bundles and `site/mi.wasm` reproduce exactly.

# Beans and Beans FX (2026-12-21, `beans/web`)

Picker entries, knobs, wiring, jacks and the "Grains" section (`#grains`, in the place of "how it plays"; Random Mod is hidden,
Beans has the module's own randomness). System pieces reused: label + slips, `.btn` switch as Clock, `.fig`, `.log`.
New: `.wcell .vl.long`, a smaller value text where a phone cell would cut it ("Random 60%"). Details: `web/NOTES.md`.

# Clowns and Clowns FX (2026-12-21)

- Their page code is `clowns.js`, loaded before the page's script; `index.html` calls it once its own plug-in
  list exists. The hooks an entry can bring are listed at its top. No Random Mod, so that section hides.
- New CSS: `.xrows` (rows of the existing `.blk`) and `.tight` (13 px values on phones, so ten letters fit).
- `cl_status` reports whether the sound is held; the line under the screens shows it, because a mode or quality
  change lets go while the knob still says On.
- Checks: 390 and 1440 px, no console errors. Panel stills of the other three plug-ins byte-identical, page dump
  the same but for the headline, links and credits. Impeccable on `index.html`: 21, as before.
- The status line says "loud: this page turns it down N dB" while the page holds Clowns' level (`web/NOTES.md`).
  The plug-ins don't do this.
