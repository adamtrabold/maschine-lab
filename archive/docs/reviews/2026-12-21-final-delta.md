# Review round 5 (delta): `refactor/integrate` at 444413b

Reviewer: fresh (built and reviewed none of this before). Tree: frozen copy `/home/claude/frozen5`,
HEAD `444413b47e14a8ccdba2ac92000cf6726b66abca`, `git status --porcelain` empty before and after.
All building was done in a copy (`/home/claude/rev5-out/work`). Delta read in full:
`git diff 7b1ebd2..HEAD` (18828a2 fixes, 444413b pages).

## 1. Verdict: **BLOCKED** (one blocker)

- **B1. The architecture page's "Handoff check" (section 5) is now false.** It says the code
  disagrees with HANDOFF.md's paragraph, "checked against the paragraph as it reads on this
  branch", and quotes "the one parameter table". 18828a2 fixed that paragraph (fix item 6), so
  the three disagreements it lists no longer exist, but 444413b regenerated the page with the
  section unchanged.

Everything else passes: all code checks, both bit-identity harnesses, the generator
(byte for byte), the page checks, and every round-4 fix item.

## 2. Per-job table

There's no `jobs.md` for this refactor. These jobs come from the owner's words (written before
reading the build).

| # | Job (owner's words) | Result | Evidence |
|---|---|---|---|
| 1 | A handoff | PASS | `HANDOFF.md` "Now", "Architecture in brief", "Next jobs" match the tree: fix/code and fix/docs are both ancestors of HEAD; two tables in `ResonatorParams.h` (l.89, l.137); presets `maschine-plus-zig`, `maschine-plus`; the plug-ins reach core/dsp only through `Denormals.h` (`core/vst/NotePlugin.cpp:5`). |
| 2 | An architecture diagram of how the plug-in works and how the code is set up | **BLOCKER** | B1. The rest of the page matches the code: generator anchor and include-map checks pass; it describes 18828a2, and no code changed after that. |
| 3 | A team double-checks it's set up that way | PASS | This review round; reports now go to `docs/reviews/` (`PROCESS.md` step 4). |
| 4 | Testing | PASS | ctest 4/4 × 2, `plugin_checks.sh` all passed, both harnesses 100 %. |
| 5 | Modular, not monolithic, reusable for future plug-ins | PASS | Layers enforced (`core_layer_check` builds); `STRUCTURE.md` tree checked against `core/CMakeLists.txt`: targets `lab::dsp/params/engine/vst`; namespaces `lab::dsp`, `lab::params`, `lab::mi`, `lab::vst`. |
| 6 | The web playground built the same way | PASS | `web/build.sh` rebuilds `site/mi.wasm` byte for byte (sha256 `f405a095…babc` before = after); git status clean; web harness 601/601. |
| 7 | Build directions any agent can follow | PASS | Ran BUILDING §3–§8 commands as written in the copy; all behaved as described. |
| 8 | Standards, rules and process logged as we go | PASS (one finding) | LOG top entry covers 18828a2 and 444413b. STANDARDS §5 and §6 are fixed. PROCESS has a reviews folder. See finding F1 on BACKLOG. |

## 3. Round-4 fix list: verified

| Item | Status | Evidence |
|---|---|---|
| (1) BUILDING header and Known gaps 6 on `gen.py` | Fixed | Header says gen.py runs; gap 6 removed; gen.py ran here and reproduced both pages byte for byte. |
| (2) BACKLOG 5 shallow-clone wording | Fixed as asked; see F2 | Clone of `/home/claude/maschine-lab` works (rc 0, has 3051426). |
| (3) Include rule limited to our own files | Fixed, accurate | Every bare include in `core/` is in an NI file (`core/dsp/*`, `ParamEffect.cpp`, `State.cpp`) or is a `.cpp` including its own header. The one other is `RateAdapter.h` → `"speex_resampler.h"`, an upstream library header, not a sibling (see N4). |
| (4) STANDARDS §5 list of committed build products | Fixed, complete | `git ls-files` shows no other generated files: dist/, site/mi.wasm, site/param-tables.js, web/gen/*, plugins/tests/param_tables/**, the two pages. `web/.gitignore` comment corrected. |
| (5) STANDARDS §6 sources | Fixed | They now cite `git show 3051426:HANDOFF.md` and the owner's 2026-12-18 words. |
| (6) HANDOFF "Now" / BACKLOG 0 / "Architecture in brief" | Fixed in HANDOFF | **The page wasn't updated to match: B1.** |
| (7) PROCESS reviews → `docs/reviews/`; BACKLOG cites LOG entries | Fixed | Every LOG entry that BACKLOG's sources name exists (l.70, 89, 198, 226, 274). |
| (8) BACKLOG 56/57 commits; 55 counts | Fixed | gen.py printed 8 notes: 6 `bf`, 1 `rf`, 1 `tf`. |
| Nits (LOG hash, README, INSTALL, principles page, STRUCTURE tree, web/README time) | Fixed | The principles page now says "How the team works" once and points reviews to `docs/reviews/`. |
| (a) `lab_target_warnings(mi_render)` | Fixed | No warnings from our files in either build log (every warning is in third_party or zig's libc++). |
| (b) `exportJson()` precondition | Fixed, accurate | `ParamExport.cpp:169` checks it; static_asserts at `PVoiceParams.h:130` and `ResonatorParams.h:200,202`. |
| (c) `common_tests.cpp` include and alignment | Fixed | Builds clean; ctest passes. |
| (d) `DryWetMix.h` comment | Fixed, accurate | Guard at l.52. |
| (e) BACKLOG 58 and 59 | Added | — |

## 4. Blocker detail and required fixes

1. **B1: fix section 5 of `site/architecture.html` ("Handoff check").** In
   `web/tools/site_pages/gen.py` (`disagree`, about l.450) and `architecture.body.html` (l.33,
   l.125–126), either remove the section or make it say that HANDOFF's paragraph now matches the
   code. Regenerate with `gen.py`, then rerun it to show it's byte for byte, and add a LOG entry.
   Why it got through: gen.py doesn't check HANDOFF text, because `*.md` files are left out of
   its checks. Whether to keep the section is a page-content call, so the orchestrator decides
   whether to ask the owner. The current text is false either way.

## 5. Scope questions

None.

## 6. Other findings (fix in the same round; not blocking)

- **F1.** BACKLOG item 45 still says "The architecture page still lists it until it is
  regenerated (item 57)". Item 57 is done, and the page now shows common_tests as "NI, modified".
  Drop that sentence.
- **F2.** BACKLOG 5 and BUILDING §2 / Known gaps 1 say that cloning a worktree folder prints
  `error: Could not read ecbf0dd…`. I couldn't reproduce this: all 8 folders in
  `/home/claude/wt/` cloned with rc 0 and no output. I did see that error from
  `git merge-base` in a copied repo that has no `shallow` file. The advice ("clone the repo
  itself") is still right; the description of when the error appears may not be. Reword it as
  "may print", or drop it.

## 7. Nits

- **N1.** HANDOFF says the architecture page was "redrawn for the new layout at 209e568". It has
  been regenerated since, at 7b1ebd2 and 444413b.
- **N2.** STRUCTURE.md's `cmake/` line names three of the four files; it leaves out
  `TargetLauncher.cmake`.
- **N3.** BUILDING's "Verified on" header still names 11ae223 as the fresh-clone run. The re-run
  pointer to LOG covers 18828a2. This round re-ran everything on 444413b, so the header can say
  so.
- **N4.** STANDARDS §5 / STRUCTURE include rule: it could say that third-party library headers
  (`"speex_resampler.h"`) are included by name as well.

## 8. Checks run (all in `/home/claude/rev5-out/work`, a copy of the frozen tree)

- Native build `maschine-plus-zig`: exit 0, validator "47 tests passed, 0 tests failed" × 3. Page-1 build: exit 0, × 3. No warnings from our files.
- ctest: 4/4 in both builds.
- `tests/plugin_checks.sh out/maschine-plus out/page1`: "ALL PLUG-IN CHECKS PASSED", rc 0.
- Native harness against `/home/claude/baseline-3051426`: tables 12/12, renders 620/620, states 18/18 (loads identical, re-saves the same bytes, renders identically, and a fresh save equals the baseline's bytes × 6), host 62/62. "RESULT: bit-identical to the baseline".
- `web/build.sh`: rc 0; `site/mi.wasm` sha256 unchanged (`f405a0953a92…babc`); `git status` clean.
- Web harness: 601/601, bit-identical.
- `web/tools/site_pages/gen.py`: rc 0, both pages rewritten byte for byte (`git status --short site` empty), 8 "tight" notes.
- Playwright on `architecture.html` and `principles.html` at 390 and 1440 px: no console errors or warnings, no failed requests, scrollWidth = clientWidth, every in-page anchor resolves. Stills are in `/home/claude/rev5-out/pw/`.
- Doc checks against the tree: LOG entries, BACKLOG sources and consistency, HANDOFF claims, STANDARDS §5 list against `git ls-files`, the include rule against `grep`, STRUCTURE targets and namespaces against CMake and the source, and branch ancestry.

Logs: `/home/claude/rev5-out/{build-main,build-page1,checks,native-harness,webbuild,web-harness,gen}.log`.

## 9. Problems outside this work

- **Open tasks:** none new. F2 belongs with BACKLOG 5.
