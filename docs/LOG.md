# Log

What changed, newest first: one entry per change that landed or is landing. Each says **what**,
**why**, the **owner decision** it rests on (verbatim lines are in `design/owner.md`), and the
**proof** (checks run). Add your entry at the top in the same commit as the change. Rules:
[`STANDARDS.md`](STANDARDS.md) · process: [`PROCESS.md`](PROCESS.md) · how to run the checks:
[`BUILDING.md`](BUILDING.md).

Status words: **landed** (on `main`), **landing** (on a branch, under review or integration),
**parked** (owner said not now).

Entries before 2026-12-21 were written afterwards from `git log origin/main`, `design/owner.md`,
`plugins/NOTES.md`, `web/NOTES.md` and the review files. (The sandbox clones are shallow and start
at 3051426; `git log origin/main` on GitHub has the full history back to 2366d2e.)

---

## 2026-12-21 — Architecture page to the new layout; principles page (landing, `refactor/site`)
- **What:** `site/architecture.html` redrawn from the code at b5684bc (NotePlugin, `core/` layers,
  PluginInfo, the JSON export, DryWetMix, `site/param-tables.js`, the repo-relative web build, the
  harnesses; modularity as "done / still open"). New `site/principles.html` summarising
  `plugins/STRUCTURE.md`, `docs/STANDARDS.md` and `docs/PROCESS.md`. One footer link added in
  `site/index.html`.
- **Why:** so the owner and the next agent can see the structure and the rules on the site.
- **Owner:** 2026-12-21: "I want them to follow principles and approaches I can use in the future. I
  want the website playground to be built the same." and "I want to make sure there are clear build
  directions for any agent to pick things up in the future…"
- **Proof:** every file:line on the pages looked up at generation time; code-map arrows checked
  against a scan of every include. Playwright 1440×900 and 390×844: no console errors, no horizontal
  scroll on either page. Impeccable: index.html = baseline (21); new findings only from the reused
  system. Native build, ctest 4/4 and `web/build.sh` on the branch reproduce the committed tables,
  `dist/` and `site/mi.wasm`.

## 2026-12-21 — Docs brought up to date with the integration (landing, `refactor/docs`)
- **What:** `BUILDING.md` §8–9 and Known gaps for the integrated tree (web build, `param-tables.js`,
  `fidelity.py`, page tools `page_dump.js` / `panel_shots.js`, rebuilt `dist/`); `STANDARDS.md`
  gains the integration rules (one source per fact; a page change is proven like a refactor;
  `param-tables.js` generated, never hand-edited; `ROWKEY`; zig 0.17.1 pinned in both builds);
  links to `site/principles.html` (being added on `refactor/site`).
- **Owner:** 2026-12-21 (docs and process).
- **Proof:** from a fresh clone of `refactor/docs` at b5684bc: native build validator 47/0 × 3;
  `web/build.sh` exit 0, `git status` clean (`mi.wasm` sha256 `a7f3a6a5…`); `bitidentity_web.js` on
  that `mi.wasm` 601/601; `fidelity.py` 30 cases; `page_dump.js` 8,833 lines, vs 0a50fd8's page only
  the 54 `"max":1` lines; `panel_shots.js` 26 stills; `smoke.js` no errors; Impeccable 21 (=
  baseline); `package.sh` `dist/VST/` identical to the committed one.

## 2026-12-21 — Docs: build directions, standards, process, this log (landing, `refactor/docs`, e915de2)
- **What:** `docs/BUILDING.md`, `docs/STANDARDS.md`, `docs/PROCESS.md`, `docs/LOG.md`; a "Start
  here" section in `README.md`. A backlog draft was written outside the repo for the owner to
  decide on (no backlog file in the repo yet).
- **Why:** so any agent can pick the work up cold and keep the records going.
- **Owner:** 2026-12-21 (docs and process): "I want to make sure there are clear build directions
  for any agent to pick things up in the future. Let’s make sure we’re logging standards and rules
  and process along the way and that every future agent does the same"
- **Proof:** every command in `BUILDING.md` run from a fresh clone of `refactor/docs` (0e78148):
  native and page-1 builds with validator 47/0 × 3 each, ctest 4/4 × 2, `plugin_checks.sh` passed,
  native harness 12/12 + 620/620 + 18/18 + 62/62, baseline recapture from a 3051426 build
  identical to the existing baseline, `smoke.js` no errors, publish to `--dry-run`. At that commit
  `web/build.sh` and `fidelity.py` failed; both fixed by the integration (next entry).

## 2026-12-21 — Integration of the refactor branches (landing, `refactor/integrate`, b5684bc)
- **What:** `refactor/core` and `refactor/webtools` merged (6b18dec, 0e78148), then:
  - web build reads the engines from `plugins/core`, `web/gen/` regenerated (b36d573);
  - web glue uses the plug-ins' `DryWetMix.h` and input clean-up (0d44d71);
  - page and worklet take their knob tables from the plug-ins' exported tables:
    `web/tools/make_param_tables.py` (run by `web/build.sh`) writes `site/param-tables.js`;
    `site/index.html` edited in place, `ROWKEY` by row ID checked at load (906859a);
  - `zig-env.sh` requires zig 0.17.1 like `web/build.sh` (71755e8);
  - `probe.js`, `samples_test.js` fixed (ff84fc7); old sandbox paths in NOTES marked historical
    (f702378); `fidelity.py` renders the web side in Node through `render_cases.js` (cfd6773);
  - rules for page changes and single sources in `STRUCTURE.md` / `web/README.md` (3da698b);
  - `site/mi.wasm` and `dist/` rebuilt from the refactored code (05290c6); NOTES (664aebd, cdab68f);
    docs merged (b5684bc).
- **Why:** the two branches were built in parallel against 3051426; the web build read the folders
  the core refactor moved, and the page typed its own copy of every knob.
- **Owner:** 2026-12-21 (plan): "I want rings fx too… I want the website playground to be built
  the same." / "Yeah sure - parallelize as much as possible"
- **Proof (integration builder, fresh clone):** validator 47/0 × 3 both builds; ctest 4/4 both;
  `plugin_checks.sh` all passed; `bitidentity_refactor.sh` 12/12, 620/620, 18/18, 62/62;
  `bitidentity_web.js` 601/601 on the rebuilt `mi.wasm` (sha256 `a7f3a6a5…`); `fidelity.py` 30
  cases (48 kHz Plaits and several Rings models exact, the rest < −120 dB re peak); page dump
  identical line for line apart from 0–100 % knobs now carrying `"max":1` (8,834 lines); 26 panel
  stills byte-identical; Impeccable 21 = baseline. Re-run independently from a fresh clone for the
  docs (entry above).
- **Left as was (flagged):** `plugin_checks.sh` still types ~300 IDs by hand; Rings FX Vel Target
  default 2 on the page vs 0 in the worklet (inaudible: the FX forces Vel Target off).
- **Next gate:** a fresh review of the integrated tree before it goes to `main` (PROCESS.md).

## 2026-12-21 — Shared core for the plug-ins (landing, `refactor/core`, 9 commits)
- **What:** shared code moved into `plugins/core/` as four layered libraries (67b4ab9); one
  `PluginInfo` per plug-in, tables exported as JSON and checked by ctest (b26cec5, a6098a7);
  shared parameter rows written once in `engine/SharedRows.h` (c31401a); one plug-in class
  `lab::vst::NotePlugin` plus `DryWetMix` and `Transport` (80a2d8f); shared control layer
  `engine/Controls.h` (0736ae7); `plugins/STRUCTURE.md` with the layout, naming and rules
  (edacd95, 3b8fc2c). Also carries the harness commit (e65b9e8).
- **Why:** the owner wants the pieces modular and reusable for future plug-ins; the architecture
  page's modularity findings listed what was duplicated.
- **Owner:** 2026-12-21 (handoff): "…making the pieces modular and non-monolithic as much as
  possible so that we can take these principles and sturctures easily into future plug ins." and
  2026-12-21 (plan).
- **Proof:** `bitidentity_refactor.sh`: tables 12/12, renders 620/620, states 18/18, new-host
  62/62, default and page-1 builds. Validator 47/0 × 3 both builds; ctest 4/4; `plugin_checks.sh`
  all passed. Web engine built from the new tree (only `sources.sh` changed, scratch):
  `bitidentity_web.js` 601/601 (`mi.wasm` bytes differ from the baseline from 0736ae7 on, renders
  identical).

## 2026-12-21 — Web build and tools run from the repo (landing, `refactor/webtools`)
- **What:** `web/build.sh` builds `site/mi.wasm` from `plugins/` directly (no snapshot); the file
  list moved to `web/sources.sh`; `--prof` replaces `build-prof.sh`; tools use repo-relative
  paths; `package.sh` writes the top-level `dist/` (d002aa5, bec11ac).
- **Why:** the web build only ran in the old sandbox (hard-coded paths, an uncommitted snapshot):
  architecture page finding 9.
- **Owner:** 2026-12-21 (plan): "I want the website playground to be built the same."
- **Proof:** `mi.wasm` rebuilt from a fresh clone: sha256 `44875b65…f326`, identical to 3051426's.
  `package.sh` output identical to the committed `dist/VST/`. Validator 47/0 × 3, ctest 2/2,
  `plugin_checks.sh` passed. Open then: `web/tools/fidelity.py` couldn't run (missing `test/offline.html`); fixed by
  the integration (cfd6773).

## 2026-12-21 — Bit-identity harnesses (landing, `refactor/harness`, e65b9e8)
- **What:** `plugins/tests/bitidentity_refactor.sh` (native: tables, 620 renders, states, host)
  and `web/tools/bitidentity_web.js` (601 renders through the page's own worklet `Host`), plus the
  baseline corpus of commit 3051426 at `/home/claude/baseline-3051426` (outside the repo).
- **Why:** the guard rail for every refactor: sound, IDs and state must not move.
- **Owner:** 2026-12-21 (plan): "get the plugins to as stable as possible state before pulling
  them to machine."
- **Proof:** baseline vs itself 100 %; a fresh rebuild of 3051426 reproduces it 100 %; negative
  controls show differences (web: one Plaits default changed → 97 differ; native: builds swapped
  → 6 tables, 24 renders and Plaits states differ).

## 2026-12-21 — Owner decisions: no hurdy-gurdy; clean-up before the device test (landed, 6f835ed)
- **What:** `design/owner.md` records that the 2026-11-11 build order is not current, the plan
  (modular clean-up of Plaits, Rings, Rings FX and the web playground now, before the device
  test), and the docs-and-process request. `HANDOFF.md` Job 3 marked superseded.
- **Owner:** 2026-12-21: "We talked about porting plaits and rings to machine" / "You're confusing
  stuff from before they opened the source code"; "I want rings fx too…".

## 2026-12-21 — Architecture page; Impeccable for the site (landed, 0a50fd8)
- **What:** `site/architecture.html`: signal and control flow, code map, build and test map,
  state and IDs, where the code disagreed with `HANDOFF.md` (10 points), modularity findings and a
  proposed shared-core boundary. Linked from the footer of `index.html` (one edit). Impeccable
  vendored at `.claude/skills/impeccable` (skill v4.13.20, detector 4.13.16), site only. Published
  to `gh-pages`.
- **Why:** HANDOFF Job 1.
- **Owner:** 2026-12-21 (handoff): "…i want an architectural diagram with how this plugin works and
  how all the code is set up and next i want a team to double check…"; (Impeccable): "…not for the
  plugin but for the site"; (dark theme): "A" → light only.
- **Proof:** a fresh verifier checked every box against the code (file:line); 17 fixes applied in
  review round 1. Playwright 390/1440: no console errors, no horizontal page scroll. Impeccable:
  `index.html` 21 findings = baseline; `architecture.html` 11, all from the reused system. Native
  rebuild of 3051426: `.so` identical to `dist/`.

## 2026-12-21 — Handoff (landed, 3051426; ecbf0dd logged the DX7 "no")
- **What:** `HANDOFF.md`: where things stand, architecture in one paragraph, team and process,
  lessons learned, Jobs 1–3, backlog, a prompt for a new session. This commit is the **bit-identity
  baseline** for all refactors.
- **Owner:** 2026-12-21 (handoff): "i want a handoff yes…" / "i want the handoff to have future
  agents do this not you".
- Also 2026-12-21: loading your own DX7 banks or wavetables: "no".

## 2026-12-19 — Page fixes after the owner tried it (landed, 9328e31, 24c14c6, 2340339, e8d09c5, ed300ca)
- **What:** the Sound dialog and single nav restored after a wholesale page rebuild had wiped them
  (9328e31; origin of the rule "edit `site/index.html`, never regenerate it"); no double-tap zoom,
  finer knob drag, double-tap a knob to reset; Play/Stop became a Clock on/off switch; zoom off on
  phones; Sound button shows on/off.
- **Owner:** page requests while testing it; the commit messages are the record (these aren't in
  `design/owner.md`).

## 2026-12-19 — Spec v1.6: Review 4 fixes (landed, 3ff2e37)
- **What:** Rings FX input clipped to ±1 after the Input gain (as the module's codec), host input
  sanitised, a recovery guard that resets the engine on a non-finite block; the same in the web
  glue. INSTALL step E2 (Pitch Hold by ear).
- **Why:** REVIEW4 blocker B1: FM Voice with a hot input went permanently NaN (since v1.3).
- **Proof:** REVIEW4 round 2: **Pass**. `plugin_checks.sh` ×2 identical logs, `bitidentity_v14.sh`
  283 identical + 12 by design (v1.5) + 6 from the clip; 0 audio-thread allocations; fuzz seeds
  clean.

## 2026-12-19 — Pitch Hold knob on Rings FX (landed, 3ff2e37)
- **What:** knob "Pitch Hold" (ID 44, default On): Off = back to the Note knob after a pad tap, On =
  hold the last pad.
- **Owner:** 2026-12-19: "Make the a b decision a knob choice — not sure how to word it."

## 2026-12-19 — Spec v1.4 / v1.5 (landed: spec 4b2bf2e, 62e9e04; page preview f165712; build 3ff2e37)
- **What:** a jack per input (Src / Amt / Shape / Rate) with an LFO each; ADSR (Plaits Mode, and a
  patch source); Note as a source with Note Base and Pitch; the 17-chord set; strip steps chords
  (Rings too); Level jack tremolo; Rings FX Strum / Follower; page-1 Patch fallback build. v1.5:
  three changes after REVIEW3.
- **Owner:** 2026-12-18/19: "i feel like each input should have its own lfo"; "the plug in needs its
  own adsr…"; "oh i like 3 with a control for how pitch could be fixed or the key"; strip chords
  "yes"; tremolo "sure".
- **Proof:** with every new control at default, output bit-identical to v1.3; REVIEW3 (blocked,
  then fixed) and REVIEW4.

## 2026-12-18 — First build: Plaits, Rings, Rings FX; playable page (landed, 2366d2e … 0ad0131)
- **Commits:** 2366d2e (repo: spec, jobs, context, owner decisions), 3a267bf (visual model page),
  7b1a468 (playable page), c0ea351 (plug-in source, reviewed builds, INSTALL, spec v1.2), f52e761,
  f950db0 (rename to Plaits / Rings / Rings FX), e98ab9c (desktop VST parked), 0ad0131 (Wander →
  Random Mod, spec v1.3).
- **What:** three Linux VST3 plug-ins for Maschine+ OS 2.4 Custom VSTs from unmodified Mutable
  code (zig cross-build, glibc 2.35, x86-64-v2); the playable page (`site/`, engines in WebAssembly
  in an AudioWorklet); repo `adamtrabold/maschine-lab`. Random Mod (was "Wander"), Clip switch,
  Peace models in Rings, module names for now.
- **Owner:** 2026-12-18: "go ahead and spin up a team(s)…"; "make me a visual model of this too…";
  "lets name these rings and plaits direclty…"; "yeah add the clip switch"; Wander → "maybe random
  mod?"; desktop VST parked.
- **Proof:** REVIEW (blocked: uninitialised DSP state, dropped chord notes) → fixed → REVIEW2
  **Pass**.

## 2026-11-11 — Reaktor spike (superseded)
- **What:** a reference harness and `.ens` format research (`research/spike-summary-2026-11-11.md`).
  Replaced by the Custom VSTs route once OS 2.4 allowed third-party plug-ins.
- **Owner:** 2026-11-11: "i'd say plaits and rings are top…" (the rest of that order is no longer
  current, per 2026-12-21).
