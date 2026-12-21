# Standards: the rules of this repo

One line per rule, with where it comes from. If a rule here and its source ever disagree, the
source wins: fix this file in the same commit. When you set a new rule while working, add it here
(and in the source file it belongs to) in the same commit, and log it in [`LOG.md`](LOG.md).

Related: [`BUILDING.md`](BUILDING.md) (how to build and check) · [`PROCESS.md`](PROCESS.md) (how
work runs) · [`LOG.md`](LOG.md) (what changed and why) ·
[`../plugins/STRUCTURE.md`](../plugins/STRUCTURE.md) (the code layout in detail) ·
[`../site/principles.html`](../site/principles.html) (the principles as a page on the site).

Sources, short names used below:
`CLAUDE.md` · `STRUCTURE` = `plugins/STRUCTURE.md` · `HANDOFF` = `HANDOFF.md` ·
`owner` = `design/owner.md` (dated, verbatim) · `web/README` · `web/NOTES` · `site/NOTES` ·
`BACKLOG` = [`BACKLOG.md`](BACKLOG.md) ·
`guard rails` = the refactor guard rails the owner's plan rests on (owner 2026-12-21, "I want them
built to best practices…"; written into every refactor brief).

## 1. Who decides what

| Rule | Source |
|---|---|
| How the team works (roles, rounds, reviews, what the owner sees, questions) is the owner's skill, currently **design-buds**; its authoritative copy is github.com/adamtrabold/design-buds (use it when a local copy differs). This repo doesn't restate it; [`PROCESS.md`](PROCESS.md) holds only this project's specifics. | `CLAUDE.md` 1; `owner` 2026-12-21 (process docs) |
| `design/params-spec.md` is the source of truth for what a plug-in does (knobs, ranges, behaviour). | `CLAUDE.md` 2 |
| An owner decision goes **verbatim, dated** at the bottom of `design/owner.md` first, then into the spec. | `CLAUDE.md` 2 |
| `plugins/STRUCTURE.md` decides how the code is put together; the spec decides what it does. | `STRUCTURE` "Rules for whoever works here next" |
| Anything that would change what the owner hears, sees on the device, or sees on the page is a **design call**: flag it, don't do it. | guard rails; `STRUCTURE` |
| The 2026-11-11 build order (hurdy-gurdy, drone, chords) is **not current**; the work is Plaits, Rings, Rings FX and the web playground. | `owner` 2026-12-21 (Job 3) |

## 2. Upstream and licences

| Rule | Source |
|---|---|
| Never edit upstream code in `plugins/third_party/` (Mutable, stmlib, VST3 SDK, SpeexDSP, NI examples). Adapting code is a "shim" in our folders. | `CLAUDE.md` 3; `STRUCTURE` |
| Upstream is fetched at pinned commits by `plugins/fetch_third_party.sh`; it is never committed. | `plugins/fetch_third_party.sh`, `plugins/.gitignore` |
| Files taken from NI's examples keep their copyright line and get a dated "Modified" line saying what changed. | `STRUCTURE` |
| Don't copy Mutable's GPL-3 test drivers (`plaits_test.cc`, `rings_test.cc`). | `docs/CONTEXT.md` "Source" |
| Licence texts travel inside each bundle (`Contents/Resources/`), made by `plugins/tools/package.sh`; the page's are in `site/LICENSES.txt`. | `package.sh`; `site/NOTES` |

## 3. Names and identity

| Rule | Source |
|---|---|
| "Plaits", "Rings", "Rings FX" are **temporary** module names; the owner renames before putting them on the device for real or publishing. | `owner` 2026-12-18 (names); `HANDOFF` |
| Where every name lives, and the old→new map: `plugins/NOTES.md` → "Names". | `HANDOFF` |
| Vendor "WIP Lab", written once: `lab::params::kVendor` (`core/params/PluginInfo.h`). Names and class IDs are **not frozen** yet. Freezing them is the owner's call (parked). | `plugins/NOTES.md`; guard rails |
| A new plug-in gets **new random class IDs** and a new four-letter state magic; never reuse another's. | `STRUCTURE` "Adding a plug-in" |

## 4. What never moves (IDs, state, sound)

| Rule | Source |
|---|---|
| A parameter's **ID is its row position** in the table. Add rows at the end; never reorder or remove one. | `STRUCTURE` "What never changes" |
| Knob order on the device is `displayOrder`, separate from IDs; knob order doesn't change in a refactor. | `STRUCTURE`; guard rails |
| Class IDs and state magics (`PVOI`, `RRES`, `RRFX`) never change. | `STRUCTURE`; guard rails |
| If a stored value changes meaning, raise `stateVersion` and convert in `migrateState`. Lists save by stable ID. | `STRUCTURE` |
| A state saved by the 3051426 build must load into any later build with identical values. | guard rails |
| Engine **role numbers** are append-only (the web build and its tests set engines by role number; only roles no knob drives are listed by number: `ROLEDEF` in `site/index.html`, `NO_KNOB` in `site/engine-worklet.js`). | `STRUCTURE` |
| A **refactor changes nothing you can hear or see**: every render byte-identical to the 3051426 baseline, native and web (`tests/bitidentity_refactor.sh`, `web/tools/bitidentity_web.js`, all sections 100 %). | guard rails; `STRUCTURE` |
| Any difference in a refactor is a blocker unless explained exactly; explained differences go to the owner. | guard rails |
| A change *meant* to change the sound is a design decision for the owner, never part of a refactor. | `STRUCTURE` "Checking a change" |

## 5. Code

Detail and examples are in [`plugins/STRUCTURE.md`](../plugins/STRUCTURE.md); these are the headlines.

| Rule | Source |
|---|---|
| Layers: plug-in folder → `core/vst` → `core/engine` → `core/params`. `params`, `engine`, `dsp` know nothing about VST3: the build enforces it for every header (`core_layer_check`, `plugins/core/CMakeLists.txt`). | `STRUCTURE` "Layers"; fix/code 8d445f4 |
| Nothing in `core/` includes a plug-in folder. In our own files, includes start at `core/`, inside `core/` too (`#include "engine/RateAdapter.h"`, never a bare sibling name; third-party library headers are included by name, e.g. `"speex_resampler.h"`). Files from NI's examples keep their includes as shipped (bare siblings in `core/dsp/`, `core/vst/`), and a `.cpp` may include its own header bare. | `STRUCTURE`; fix/code ebc4733 |
| Knob order (`kDisplayOrder`) lists every parameter ID exactly once; each `*Params.h` checks it with a `static_assert` (`lab::params::isValidDisplayOrder`). | `STRUCTURE` "Adding a plug-in"; fix/code ebc4733 |
| `-Wall -Wextra` on every target of ours: `lab_add_plugin` and `lab_add_param_export` do it; any other new target calls `lab_target_warnings()` (`cmake/LabWarnings.cmake`). | `STRUCTURE`; fix/code 2ac45f8 |
| Something moves into `core/` when a second plug-in needs it, not before. About to copy a block between plug-in folders? It belongs in `core/`. | `STRUCTURE` "What goes where" |
| Each plug-in folder has the same five files: `*Config.h`, `*Engine.h/.cpp`, `*Params.h`, `*Plugin.cpp`, `ExportParams.cpp`. | `STRUCTURE` |
| The parameter table in `*Params.h` is the single source of truth for knobs; shared rows live once in `core/engine/SharedRows.h`. | `STRUCTURE` |
| If an exported table changes on purpose, copy the new `<slug>.json` over `tests/param_tables/` in the same commit. | `STRUCTURE` |
| Naming: types `UpperCamelCase`, functions/variables `lowerCamelCase`, members end `_`, constants `kName`; roles `kRole…`, IDs `kParam…`, jacks `kJack…`. | `STRUCTURE` "Naming" |
| Parameter titles: ASCII, at most 10 characters, same text as title and short title. | `STRUCTURE` |
| The engine layer's namespace stays `lab::mi` until it's renamed together with `web/tools/make_gen.py`. | `STRUCTURE`; core hand-back |
| C++20, no allocation on the audio thread, warning-free under `-Wall -Wextra`. | `STRUCTURE` "Conventions followed" |
| Modern CMake: one library per layer, namespaced aliases (`lab::vst`), settings attached to targets. | `STRUCTURE` |
| Target: Linux x86-64, glibc ≤ 2.35, x86-64-v2 (SSE4.2, **no AVX/FMA**): the Maschine+ Atom E3940. | `docs/CONTEXT.md`; `plugins/toolchain/zig-env.sh` |
| zig is exactly **0.17.1** in **both** builds (other versions give other binaries): `plugins/toolchain/zig-env.sh` and `web/build.sh` stop on any other version. | `STRUCTURE`; `web/README`; integration 71755e8 |
| Build output stays in `out/` (git-ignored); never commit it. The only committed build products, each rebuilt by a script and checked by `git status` after it: `dist/` (`plugins/tools/package.sh`), `site/mi.wasm` and `site/param-tables.js` and `web/gen/*` (`web/build.sh`), `plugins/tests/param_tables/**/*.json` (copied from the build's export; ctest checks them), `site/architecture.html` and `site/principles.html` (`web/tools/site_pages/gen.py`). | `STRUCTURE`; `web/.gitignore`; [`BUILDING.md`](BUILDING.md) |

## 6. The web build and the site

| Rule | Source |
|---|---|
| **One source per fact.** If the page, a test or a tool needs something a plug-in already defines (a knob's name, range, default, list, page, role), read it from the exported table; don't type it again. If the table lacks it, extend the export rather than copy. | `STRUCTURE` (integration, 3da698b) |
| The web engine is the **same engine code** as the plug-ins, read straight from `plugins/`; no snapshot copies. The web glue uses `core/engine` pieces (`DryWetMix.h`, `Transport.h`, `RateAdapter.h`) directly. | `web/NOTES` 2026-12-21; `STRUCTURE` |
| **`site/param-tables.js` is generated, never hand-edited.** `web/build.sh` writes it from `plugins/tests/param_tables/` (default and `page1/`). To change a knob: edit `*Params.h`, rebuild, copy the new JSON over `tests/param_tables/`, run `web/build.sh`. | `web/README` "The knob tables"; `STRUCTURE` |
| **`ROWKEY`** in `site/index.html` maps each row ID (in row-ID order) to the page's short key for that knob; the page checks it at load and stops with a console error if a row has no knob or a knob no row. A new knob needs its `ROWKEY` entry and its explanation. | `web/README` "The knob tables" |
| What the web build compiles is listed in **one** file, `web/sources.sh`; a restructure of `plugins/` changes only that file. | `web/README`; `web/sources.sh` |
| `web/gen/` is generated by `web/tools/make_gen.py` on every build; `gen/ResonatorEngine.diff` shows exactly how it differs from the plug-in. | `web/README` |
| The page itself has no build step: plain HTML/CSS/JS in `site/`. | `web/README` |
| **`site/architecture.html` and `site/principles.html` are generated** by `web/tools/site_pages/gen.py`; edits go through the generator, never into the pages. Every run checks each file:line anchor, the code map against the includes, and that the code hasn't changed since the commit the pages describe. | `web/tools/site_pages/README.md`; owner 2026-12-21 (docs and process) |
| **A change to code under `plugins/`, `web/` or the playable page** (`site/index.html`, `site/engine-worklet.js`, `site/param-tables.js`, `site/mi.wasm`) updates `site/architecture.html` (through the generator) and bumps `DESCRIBES` in `web/tools/site_pages/gen.py` **in the same change**, or logs the update as open in [`BACKLOG.md`](BACKLOG.md). The generator refuses to run while they're out of step. | `web/tools/site_pages/gen.py`; `CLAUDE.md` 6 |
| **Edit `site/index.html` in place; never regenerate or copy it wholesale.** (A wholesale copy once wiped the owner's Sound dialog, the single nav and the header Sound button.) | the first HANDOFF's lessons (`git show 3051426:HANDOFF.md`); `web/NOTES` 2026-12-19 |
| The site uses its own **Herbarium** visual system: palette tokens (ground `#E6E4DF` … ink `#1B1B19`), Inter (self-hosted), 1.5 px ink rules, word segments with a 2 px underline, lamp green only for "note held", 8 px grid, breakpoints 600/1024. New pieces reuse the tokens. | `site/NOTES`; `web/NOTES` "Conventions followed" |
| The panel is a functional stand-in in the site's own style, **not a replica** of NI's hardware or screens. | `owner` 2026-12-18 (page); `HANDOFF` |
| Light theme only for now; dark mode is a separate later job (parked). | `owner` 2026-12-21 (architecture page) |
| Relative paths only; the site is served from GitHub Pages (`gh-pages` branch) and needs an http(s) origin for its fonts. | `site/NOTES` |
| Everything the owner should see lives on the site as pages. | `owner` 2026-12-18: "i want to make it a page"; the first HANDOFF (`git show 3051426:HANDOFF.md`, owner preferences) |
| **Impeccable is for the site only** (`site/`), never the plug-in code. | `owner` 2026-12-21 (Impeccable) |
| **Impeccable is not pinned:** it is kept at the newest `skill-v*` tag of github.com/pbakaus/impeccable, updated in place by the skill's `tools/impeccable.md` steps. The installed tag and detector version are **recorded** in `.claude/skills/impeccable/VENDOR.txt` (2026-12-21: `skill-v4.13.20`, the newest tag that day; detector `impeccable@4.13.16`); commands read the version from there. | `owner` 2026-12-21 (Impeccable version): "Impeccable should be the latest version." |
| When and how Impeccable runs (before/after a visual change, what blocks) is the skill's `tools/impeccable.md`; the command is in [`BUILDING.md`](BUILDING.md) §8. | `CLAUDE.md` 1 |
| **A page change is proven like a refactor:** `web/tools/page_dump.js` before and after (no diff, or every line explained), `web/tools/panel_shots.js` stills, no console errors, no new Impeccable finding. | `STRUCTURE` (integration, 3da698b) |
| Page checks: Playwright at 390×844 and 1440×900, DPR 2: no console errors, no horizontal scroll. **Known exception:** `index.html` scrolls 3 px sideways at 390 px today (`smoke.js`: `phone scroll [ 393, 390 ]`, pre-existing; [`BACKLOG.md`](BACKLOG.md) Bugs); a change must not make it worse, and new pages must pass. | `site/NOTES`; `web/NOTES` |

## 7. Checks that must pass

| Rule | Source |
|---|---|
| Validator **47/0** for each of the three plug-ins (runs during the build), default and page-1 builds. | guard rails; `plugins/NOTES.md` |
| `ctest` passes (unit tests + exported-table checks), default and page-1 builds. | guard rails; `STRUCTURE` |
| `plugins/tests/plugin_checks.sh` passes. | guard rails |
| Refactors: both bit-identity harnesses report `RESULT: bit-identical to the baseline`. | guard rails |
| `site/mi.wasm` rebuilt with `web/build.sh` must match what's committed (`git status` shows no change) unless the engine changed on purpose. | `web/README` |

## 8. Commits and records

| Rule | Source |
|---|---|
| Commit **as the owner**: `Adam Trabold <adamtrabold@users.noreply.github.com>`. A clone, a new worktree's repo or a publish repo doesn't carry this identity (the sandbox's global one isn't the owner's): set `user.name` and `user.email` in each one ([`BUILDING.md`](BUILDING.md) §2, §10), and check `git log -1 --format='%an <%ae>'` before any push. | `CLAUDE.md` 4 |
| **No Claude or AI attribution anywhere**: commit messages, code comments, files. | `CLAUDE.md` 4; `STRUCTURE` |
| Small commits, each builds and passes the checks. | `STRUCTURE` |
| Every change that lands gets an entry at the top of [`LOG.md`](LOG.md): what, why, the owner decision, the proof, the commit hash. It also updates every doc it makes out of date (see [`PROCESS.md`](PROCESS.md) "Keeping records"). | `CLAUDE.md` 6; `owner` 2026-12-21 (docs and process) |
| A new rule goes into this file the same day. | `CLAUDE.md` 6 |
| A problem found outside your task goes into [`BACKLOG.md`](BACKLOG.md) (Bugs with how to reproduce / Open tasks with why / Next up, with its source); don't fix it in passing. | `CLAUDE.md` 6; `owner` 2026-12-21 (backlog) |
| A reviewer blocks a change whose docs aren't updated. | `CLAUDE.md` 7 |
| Publish the site, push, or merge to `main` only on the owner's yes. | `HANDOFF`; [`PROCESS.md`](PROCESS.md) |
