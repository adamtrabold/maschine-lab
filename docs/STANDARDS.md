# Standards: the rules of this repo

Only rules that record the owner's decisions (`design/owner.md`) or prevent a real, costly problem
in this project. The owner, 2026-12-21: "Don’t make rules for things that don’t need rules. This is
true for every agent working" and "Also don’t delete rules that are my stated preference". Rules
for all his projects (commits, records, landing and publishing, sites) are in
[`HOUSE-RULES.md`](HOUSE-RULES.md), copied from github.com/adamtrabold/housekeeping; how the code
is put together is [`../plugins/STRUCTURE.md`](../plugins/STRUCTURE.md). This file doesn't repeat
either. Where they differ, this file wins (`CLAUDE.md` 8).

One line per rule, with where it comes from. If a rule here and its source ever disagree, the
source wins: fix this file in the same commit. A new rule goes here the same day, only if it
passes the test above, and is logged in [`LOG.md`](LOG.md). The rules cut on 2026-12-21, each with
its source, are listed in that day's `LOG.md` entry "House rules adopted".

Related: [`BUILDING.md`](BUILDING.md) (how to build and check) · [`PROCESS.md`](PROCESS.md) (how
work runs) · [`LOG.md`](LOG.md) (what changed and why) ·
[`../site/principles.html`](../site/principles.html) (the principles as a page on the site).

Sources, short names used below:
`CLAUDE.md` · `STRUCTURE` = `plugins/STRUCTURE.md` · `HANDOFF` = `HANDOFF.md` ·
`owner` = `design/owner.md` (dated, verbatim) · `web/README` · `web/NOTES` · `site/NOTES` ·
`BACKLOG` = [`BACKLOG.md`](BACKLOG.md) · `HR` = [`HOUSE-RULES.md`](HOUSE-RULES.md) ·
`guard rails` = the refactor guard rails the owner's plan rests on (owner 2026-12-21, "I want them
built to best practices…"; written into every refactor brief).

## 1. Who decides what

| Rule | Source |
|---|---|
| How the team works (roles, rounds, reviews, what the owner sees, questions) is the owner's skill, currently **design-buds**; its authoritative copy is github.com/adamtrabold/design-buds (use it when a local copy differs). This repo doesn't restate it; [`PROCESS.md`](PROCESS.md) holds only this project's specifics. | `CLAUDE.md` 1; `owner` 2026-12-21 (process docs) |
| Each plug-in's spec is the source of truth for what it does (knobs, ranges, behaviour): `design/params-spec.md` (Plates, Frings, Frings FX), `design/beads/spec.md` (Beans), `design/clowns/spec.md` (Clowns); `plugins/STRUCTURE.md` for how the code is put together. | `CLAUDE.md` 2; `STRUCTURE` |
| The 2026-11-11 build order (hurdy-gurdy, drone, chords) is **not current**; the work is Plates, Frings, Frings FX, Beans, Beans FX, Clowns, Clowns FX and the web playground. | `owner` 2026-12-21 (Job 3; Beads; Clowns) |

## 2. Upstream and licences

| Rule | Source |
|---|---|
| Never edit upstream code in `plugins/third_party/` (Mutable, stmlib, VST3 SDK, SpeexDSP, NI examples). Adapting code is a "shim" in our folders. | `CLAUDE.md` 3; `STRUCTURE` |
| Licences: files taken from NI's examples keep their copyright line and get a dated "Modified" line; don't copy Mutable's GPL-3 test drivers (`plaits_test.cc`, `rings_test.cc`); licence texts ship in each bundle (`plugins/tools/package.sh`) and in `site/LICENSES.txt`. | `STRUCTURE`; `docs/CONTEXT.md` "Source"; `site/NOTES` |

## 3. Names and identity

| Rule | Source |
|---|---|
| The plug-ins are named **Plates**, **Frings**, **Frings FX**, **Beans**, **Beans FX**, **Clowns** and **Clowns FX** (ports of Mutable Instruments Plaits, Rings, Beads and Clouds; credits and licences still name the modules). The first three were renamed 2026-12-21 with **new class IDs** (old projects don't find them). Names and class IDs are **not frozen** yet; freezing them is the owner's call (he parked it until after the device test; he has tested all seven since, 2026-12-26). | `owner` 2026-12-21 (names): "Change names of. plaits to plates, and rings to frings", "Frings FX", "Everything, IDs too"; `BACKLOG` 26 |
| A new plug-in gets **new random class IDs** and a new four-letter state magic; never reuse another's. | `STRUCTURE` "Adding a plug-in" |

## 3b. Which settings a plug-in shows

| Rule | Source |
|---|---|
| **No setting that does nothing.** Every mode, option and knob in a plug-in does something you can hear, in the way that plug-in is used. | owner 2026-12-22: "Any mode should not give me settings that don’t do anything." |
| **If a mode or knob can't work for what the plug-in is, leave it out.** An instrument is played from pads with nothing coming in, so a mode that only processes sound isn't in the instrument; it goes in the FX. Being on the original module isn't a reason to keep it. (Clowns lost five of its six modes to this.) | owner 2026-12-22: "it shouldn’t be there at all" |
| **A knob that another setting switches off is fine**, if some setting of the plug-in makes it work. | owner 2026-12-22: "It’s fine if there are disabled ones sometimes that turn on when another setting is set a certain way" |
| Dim such a knob on the page while it's off. | how the page already does it (ours, not his words) |
| **A knob's travel doesn't end in silence by surprise.** If the module goes silent at an end only because nothing comes in, the instrument stops short of it. | from the rules above (Clowns' Position) |
| **Check it, don't assume it:** before review, play a pad (or run the drum loop, for an FX) in every mode at the defaults, and move every knob in each. Anything silent or unchanged is a finding. | 2026-12-22: Clowns passed three reviews with five silent modes |

## 4. What never moves (IDs, state, sound)

| Rule | Source |
|---|---|
| A parameter's **ID is its row position** in the table. Add rows at the end; never reorder or remove one. Knob order on the device is `displayOrder`, separate from IDs. | `STRUCTURE` "What never changes" |
| Class IDs and state tags (magics: `PLTS`, `FRNG`, `FRFX`, `BEAD`, `BDFX`, `CLNS`, `CLFX`; sections: `BREC`, `BRHD`, `REC1`) never change, unless the owner decides otherwise: the rename gave Plates, Frings and Frings FX new class IDs and new tags (they were `PVOI`, `RRES`, `RRFX`), so saves of the earlier builds don't load (2026-12-21). | `STRUCTURE`; guard rails; `owner` 2026-12-21: "Everything, IDs too", "Change it too" |
| If a stored value changes meaning, raise `stateVersion` and convert in `migrateState`. Lists save by stable ID. | `STRUCTURE` |
| A state saved by the 3051426 build must load into any later build with identical values, once its tag is the current one (the rename changed the tags on purpose; the harness changes bytes 0–3 and nothing else, `plugins/tests/renamed.py`). | guard rails; `owner` 2026-12-21: "Change it too" |
| Engine **role numbers** are append-only (the web build and its tests set engines by role number; only roles no knob drives are listed by number: `ROLEDEF` in `site/index.html`, `NO_KNOB` in `site/engine-worklet.js`). | `STRUCTURE` |
| **Two different outputs** (not a stereo pair, like Plaits OUT / AUX, Rings ODD / EVEN): an "A > B" knob, 0–100 %, named for the module's own outputs, plus **Spread**, −100 % to +100 % (negative swaps left and right), both on the last page, with defaults that reproduce the module's usual sound. Where a blend comes out quieter than the two outputs heard separately, the level is matched automatically: within 1 dB of them and at most 0.5 dB above (one measured exception, Rings FX Modal at Polyphony 4 on a percussive input, +0.7 dB: BACKLOG 67), with no peak cap (overs are the user's to turn down). Shared code: `core/engine/OutputPair.h`; pattern: `STRUCTURE` "Two different outputs". | `owner` 2026-12-21: "Log this in architecture and patterns — when there are two separate outs that are different than standard stereo out it should work like this"; level matching: "Yes do it for any settings  that get quieter"; no peak cap: "Wait maybe clipping is fine and the user should just turn it fown", "Yes, remove the cap" |
| A spec change that **appends rows** passes the bit-identity harness only if they are its sole difference in tables and saves, each at its default (`plugins/tests/appended_rows.py`, run by `bitidentity_refactor.sh`); every render, an old save's included, must still be byte-identical, except renders the owner's own change moves, each listed with its reason in `plugins/tests/bitidentity_expected.txt` (a listed one that comes out identical fails). | guard rails; spec v1.7 (LOG 2026-12-21, "Outputs"); `owner` 2026-12-21: "Yes do it for any settings  that get quieter" |
| A **refactor changes nothing you can hear or see**: every render byte-identical to the 3051426 baseline, native and web (`tests/bitidentity_refactor.sh`, `web/tools/bitidentity_web.js`, all sections 100 %). The baseline was captured under the names before the rename: `plugins/tests/renamed.py` maps its names, case IDs, class IDs and each saved state's tag (bytes 0–3) to the current ones and nothing else. Differences and changes meant to change the sound: `HR` QA-1. | guard rails; `STRUCTURE`; `HR` QA-1 |

### Knob order

For every agent who designs or builds a plug-in (owner, 2026-12-22: "What rules can we write about knob order so
all of our plugins follow a similar ux pattern" → "Yes, for new plug-ins"). Plates, Frings and Frings FX
follow it too since spec v1.9 (owner, 2026-12-22: "Make sure plates and frings follow them", then "Proposed is great" to
mockups of every page), except that Frings keeps Velocity and Pressure on page 1, as Rings has only six main knobs. Clowns isn't changed; where it differs is BACKLOG 93. If a module doesn't fit a rule, ask the owner.

1. **Knob 1 is what kind of sound it is:** Engine, Model, Mode, Bank. If the module has nothing like that, the knob
   that shares its place on the module (Beans FX: Feedback).
2. **Then the module's main knobs, in one shared order:** where in the sound, size, pitch, density, texture or shape.
   A module without these keeps its own panel order.
3. **Freeze is knob 7 and Dry/Wet is knob 8,** when they are on page 1.
4. **Page 2 is the rest of the sound:** quality, reverb, input level, velocity, tuning. Amounts that are knobs on the
   module's own panel go here too, each under its own knob on page 1 (Beans).
5. **Page 3 starts with the envelope:** Attack, Decay, Sustain, Release on knobs 1–4.
6. **Patching starts on page 4:** source, amount, shape, rate, always in that order, two inputs to a page, the inputs
   in page 1's order.
7. **The same thing gets the same name in every plug-in, and two different things never share one.**

A > B and Spread stay at the end of the last page ("Two different outputs", above).

## 5. Code

How the code is put together (layers, what goes in `core/`, a plug-in's files, naming, includes,
warnings, C++ and CMake conventions) is [`plugins/STRUCTURE.md`](../plugins/STRUCTURE.md); the
build enforces the layers. Only what breaks the device or the proof is repeated here.

| Rule | Source |
|---|---|
| Target: Linux x86-64, glibc ≤ 2.35, x86-64-v2 (SSE4.2, **no AVX/FMA**): the Maschine+ Atom E3940. | `docs/CONTEXT.md`; `plugins/toolchain/zig-env.sh` |
| zig is exactly **0.17.1** in **both** builds (other versions give other binaries): `plugins/toolchain/zig-env.sh` and `web/build.sh` stop on any other version. | `STRUCTURE`; `web/README`; integration 71755e8 |
| **Generated files are never hand-edited** and build output (`out/`) is never committed. The only committed build products, each rebuilt by its script and checked by `git status` after it: `dist/` (`plugins/tools/package.sh`), `site/mi.wasm`, `site/param-tables.js` and `web/gen/*` (`web/build.sh`), `plugins/tests/param_tables/**/*.json` (copied from the build's export; ctest checks them), `site/architecture.html` and `site/principles.html` (`web/tools/site_pages/gen.py`). | `STRUCTURE`; `web/README`; [`BUILDING.md`](BUILDING.md) |

## 6. The web build and the site

| Rule | Source |
|---|---|
| **Every plug-in gets a playable page on the site** (the web playground), built the same way as the plug-in: a new plug-in isn't finished until it plays on the site, and its README status row ticks "Web page". | owner 2026-12-21: "The website needs to be updated too - and future projects should always be added to the website for playgroundinf" |
| **One source per fact.** If the page, a test or a tool needs something a plug-in already defines (a knob's name, range, default, list, page, role), read it from the exported table; don't type it again. If the table lacks it, extend the export rather than copy. (The page and worklet once typed their own tables.) | `STRUCTURE` (integration, 3da698b) |
| The web engine is the **same engine code** as the plug-ins, read straight from `plugins/`; no snapshot copies. (A snapshot once left the web build runnable only in one sandbox.) | `web/NOTES` 2026-12-21; `STRUCTURE` |
| **`site/architecture.html` and `site/principles.html` are generated** by `web/tools/site_pages/gen.py`; edits go through the generator. A change to code under `plugins/`, `web/` or the playable page (`site/index.html`, `site/engine-worklet.js`, `site/param-tables.js`, `site/mi.wasm`) updates them and bumps `DESCRIBES` in `gen.py` **in the same change**, or logs the update as open in [`BACKLOG.md`](BACKLOG.md); the generator refuses to run while they're out of step. | `web/tools/site_pages/README.md`; `CLAUDE.md` 6; owner 2026-12-21 (docs and process) |
| Everything the owner should see lives on the site as pages. | `owner` 2026-12-18: "i want to make it a page"; the first HANDOFF (`git show 3051426:HANDOFF.md`, owner preferences) |
| The site uses its own **Herbarium** visual system: palette tokens (ground `#E6E4DF` … ink `#1B1B19`), Inter (self-hosted), 1.5 px ink rules, word segments with a 2 px underline, lamp green only for "note held", 8 px grid, breakpoints 600/1024. New pieces reuse the tokens. | `owner` 2026-12-18 ("use the template / system we've been using for other project sites"); `site/NOTES` |
| The panel is a functional stand-in in the site's own style, **not a replica** of NI's hardware or screens. | `owner` 2026-12-18 (page); `HANDOFF` |
| **On/off knobs switch with one tap on the page,** on the knob or on its screen, in every plug-in (Freeze and any other Off/On list). `isSwitch()` in `site/index.html` does it for every Off/On row by itself: name the two texts `Off` and `On`. | owner 2026-12-22: "On the freeze/on off controls I want to be able to tap the button or the screen on the website (true for any plugin)" |
| Light theme only for now; dark mode is a separate later job (parked). | `owner` 2026-12-21 (architecture page) |
| **Impeccable is for the site only** (`site/`), never the plug-in code, and **not pinned**: it is kept at the newest `skill-v*` tag of github.com/pbakaus/impeccable, updated in place by the skill's `tools/impeccable.md` steps. The installed tag and detector version are recorded in `.claude/skills/impeccable/VENDOR.txt` (2026-12-21: `skill-v4.13.20`; detector `impeccable@4.13.16`). | `owner` 2026-12-21 (Impeccable; Impeccable version: "Impeccable should be the latest version.") |
| Page checks (BUILDING §8): Playwright at 390×844 and 1440×900, DPR 2: no console errors, no horizontal scroll. **Known exception:** `index.html` scrolls 3 px sideways at 390 px today (`smoke.js`: `phone scroll [ 393, 390 ]`, pre-existing; [`BACKLOG.md`](BACKLOG.md) Bugs 3); a change must not make it worse, and new pages must pass. | `site/NOTES`; `web/NOTES`; `HR` SITE-3 |

## 7. Checks that must pass

| Rule | Source |
|---|---|
| Before anything lands, the build passes: validator **47/0** for each plug-in, `ctest`, `plugins/tests/plugin_checks.sh`; `site/mi.wasm` rebuilt with `web/build.sh` matches what's committed unless the engine changed on purpose. Refactors also need both bit-identity harnesses (§4). Commands: [`BUILDING.md`](BUILDING.md). | guard rails; `STRUCTURE`; `web/README` |

## 8. Commits, records, landing

| Rule | Source |
|---|---|
| Commit **as the owner**, `Adam Trabold <adamtrabold@users.noreply.github.com>`, with **no Claude or AI attribution** anywhere. The sandbox's global identity isn't the owner's: set it in every clone, worktree and publish repo ([`BUILDING.md`](BUILDING.md) §2, §10). | `CLAUDE.md` 4; `HR` GIT-1, GIT-2 |
| Records as you go: every change that lands gets a [`LOG.md`](LOG.md) entry and updates every doc it makes out of date; a new rule goes here the same day; problems found go to [`BACKLOG.md`](BACKLOG.md); a reviewer blocks a change whose docs aren't updated ([`PROCESS.md`](PROCESS.md) "Keeping records"). | `CLAUDE.md` 5–7 (owner 2026-12-21: "Yes, add them (Recommended)"); `owner` 2026-12-21 (docs and process; backlog) |
| **The status table in `README.md` is always true.** Every agent updates its plug-in's row on `main` as the stage changes, not when the branch lands; "Works on Maschine+" only on the owner's word ([`PROCESS.md`](PROCESS.md) "Keeping records"). | `CLAUDE.md` 6; `owner` 2026-12-21 (status table) |
| Agents merge to `main`, push and publish the site **without asking**, once the work is reviewed; they wait only for what needs the owner's answer (a design call, his taste). The publish leaves out `site/NOTES.md` and any other agent notes ([`BUILDING.md`](BUILDING.md) §10). | `owner` 2026-12-21 (landing and publishing; notes on the site); `HR` GIT-4, SITE-4 |
