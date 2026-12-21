# maschine-lab — handoff (2026-12-21)

Repo: **adamtrabold/maschine-lab** · Playable page: https://adamtrabold.github.io/maschine-lab/ (served from the `gh-pages` branch)

Read in this order: `CLAUDE.md` → this file → the bottom of `design/owner.md` (Adam's decisions, verbatim) → `design/params-spec.md` (v1.6, the source of truth) → `plugins/NOTES.md` (builder's notes) → `plugins/REVIEW4.md`.

## Where things stand

- **Three Maschine+ (OS 2.4 "Custom VSTs") plug-ins**, built from unmodified, MIT-licensed Mutable Instruments DSP: **Plaits** (instrument), **Rings** (instrument), **Rings FX** (effect). The module names are temporary. Adam will rename them before putting them on the device for real or publishing; `plugins/NOTES.md` → "Names" maps the old names to the new and lists where each name lives.
- **Spec v1.6** is built and passed a fresh review (`plugins/REVIEW4.md`, round 2: Pass). It includes:
  - a jack per input (Src / Amt / Shape / Rate) with an LFO on each input
  - an ADSR (Plaits Mode = ADSR, plus ADSR as a patch source)
  - Note as a source, with Note Base and Pitch (follow the key / fixed)
  - the 17-chord set (JON_CHORDS)
  - the touch strip stepping through chords
  - tremolo (the Level jack)
  - Random Mod
  - Clip
  - Pitch Hold (Rings FX)
  - the Rings FX input clip and NaN recovery guard
  - a page-1 fallback build (`-DLAB_PAGE1_PATCH=ON`)
- **Defaults are bit-identical to v1.3:** `bitidentity_v14.sh` gives 283/283 identical; 18 FX renders differ by design, 12 changed in v1.5 and 6 by the input clip.
- **Built output:** `dist/VST/{Plaits,Rings,RingsFX}.vst3` (about 2 MB in total) and `dist/plaits-rings-wip.tar.gz`. Install and on-device test: `INSTALL.md`.
- **Nothing has run on a Maschine+ yet.** Adam hasn't updated to OS 2.4 yet. The biggest unknown is **test 1: does a non-NKS plug-in show more than one page of 8 knobs?** Plaits has 7 pages; Rings and Rings FX have 6 each.
- **Playable web page** (`site/`): the same engine code compiled to WebAssembly, running in an AudioWorklet.
  - It has a panel laid out like a groovebox, in the project's own style (not a copy of NI's design), with pads, screens, 8 knobs, strip, Clock and Sound.
  - Diagrams below the panel react to playing, and there's a Jacks view.
  - Laptop keys and Web MIDI work.
  - Rings FX takes samples from an SD-card folder.
  - Phone: zoom is off; double-tap a knob to reset it.
- **Parked by Adam:** a desktop VST for Mac/Windows ("I'd want a different UI ... more like the actual module. dont want to work on that yet"). Loading your own DX7 banks or wavetables: "no".

## Architecture in one paragraph (to be verified; see job 1)

`plugins/` is CMake on NI's maschine-plus-sdk-examples structure.
- **Plug-ins:** `plugins/plugins/pvoice/` (Plaits) and `plugins/plugins/resonator/` (Rings, built twice: instrument and FX).
- **Each plug-in** is:
  - `*Params.h`, the one parameter table (row index = VST3 param ID)
  - `*Config.h`
  - `*Engine.*`, the shim that feeds upstream DSP the way the firmware does
  - `*Plugin.cpp`, the VST3 glue
- **Shared code in `plugins/core/`** (since 2026-12-21; `plugins/STRUCTURE.md` has the layout and rules): `engine/` (RateAdapter, VoiceAllocator, Modulation, Wander = Random Mod, Transport, Controls, DryWetMix, SharedRows), `params/` (the table format, PluginInfo, JSON export), `vst/` (ParamEffect, NoteEffect, NotePlugin, Factory, State, DsoFinalize, exports.map), `dsp/` (NI).
- **Upstream** is compiled in place by `plugins/upstream/CMakeLists.txt` from `third_party/` (fetched by `plugins/fetch_third_party.sh`, at pinned commits). Never edit it.
- **Toolchain:** zig 0.17.1 targeting glibc 2.35, x86-64-v2 (no AVX). NI's SDK download was blocked from the cloud sandbox.
- **Web:** `web/build.sh` compiles the same engine sources, read straight from `plugins/` (list in `web/sources.sh`), plus `web/src/web_glue.cpp` to `site/mi.wasm`, and writes `site/param-tables.js` from the plug-ins' exported tables. `site/engine-worklet.js` runs the engines, and `site/index.html` is the page; both take their knob tables from `param-tables.js`. Details: `web/README.md`.

## Team and process (Adam's design-buds skill — read it)

- The main session is the **orchestrator**. It makes no design calls and talks to Adam only when there's a real event.
- **Roles and models:**
  - product designer (systems): Opus
  - builder: Opus
  - reviewer: Opus, always a **fresh** agent that never reviews its own work
  - mechanical sweeps or screenshots: Sonnet or Haiku
- **Paste role briefs verbatim**, from the design-buds skill's `roles/` folder.
- **Every owner decision goes verbatim** at the bottom of `design/owner.md` first, then into the spec.
- **Adam's preferences** (also in project memory):
  - one question at a time
  - options side by side, with a recommendation
  - plain language (he knows HTML/CSS/JS, not C++ or tooling)
  - short replies
  - everything visible lives on the site as pages
- **Commits:** as Adam (`Adam Trabold <adamtrabold@users.noreply.github.com>`), with **no AI attribution**.
- **Lessons learned:**
  - Review a **frozen tree**: record the tree hash (NOTES.md says how) and have the reviewer verify it on a copy. Twice, changes landed mid-review.
  - **Edit `site/index.html`, never regenerate it.** A wholesale copy once wiped Adam's requested Sound dialog, the single nav and the header Sound button.
  - **Publish:** copy `site/` to a fresh git repo on the `gh-pages` branch and force-push. Use `git -c push.negotiate=true push` from the shallow clone.
  - **Cloud sandbox:** the shell can reach GitHub and package registries only. `docs.native-instruments.com` and `github.io` are blocked from the shell.

## Next jobs, in this order

### Job 1 — Architecture page, generated from the code and independently verified (no code changes)

- **Mapper** (Opus): read the actual code in `plugins/` and `web/`, not the notes, and produce an **architecture page on the site** (`site/architecture.html`, linked from the main page, in the same visual system). It needs:
  1. **Signal and control flow:** MIDI and host → NoteEffect / VoiceAllocator → Modulation (jacks) → Engine shim → upstream DSP → Clip / DC / Mix → RateAdapter → host. Show Rings FX's input path too.
  2. **Code map:** every module and file, what it owns, and what depends on what. Show upstream vs NI-derived vs our own code.
  3. **Build and test map:** toolchain, CMake targets, page-1 fallback, the web build, and what each test script proves.
  4. **State and IDs:** param tables, state versions and migrations.

  Draw real diagrams, inline SVG, in both light and dark themes. Keep the words short.
- **Verifier** (fresh Opus reviewer): check every box and arrow on the page against the code, with file:line evidence. Anything wrong gets fixed on the page, not in the code.
- **Same pass, findings only:** a "Modularity findings" section listing:
  - where code is tangled, duplicated (instrument vs FX vs web glue) or one-off
  - what a second plug-in would have to copy today
  - a proposed shared-core boundary

  It's a **plan, not a refactor.**

### Job 2 — Adam tests on the Maschine+ (`INSTALL.md`)

Then fix what the device shows, through the designer → builder → fresh reviewer loop:
- **Test 1, extra pages:** if only page 1 shows, apply the spec's page-1 plan (Macros if test 6 passes, otherwise the Patch fallback).
- **CPU on the Atom.**
- **Pad pressure:** per note, or one value for all notes?
- **Insert effects:** do they receive MIDI?
- **Label redraw:** does the display update one knob's label when another knob changes it?
- **Pad 1's note number** (test 7), which sets Note Base's default.
- **Transport reset:** whether stopping or starting the transport cuts Rings tails.
- **Pitch Hold** (E2).

### Job 3 — Pull out a shared core while building plug-in #2

> **Superseded 2026-12-21 (see the bottom of `design/owner.md`).** No next plug-in is planned; the hurdy-gurdy/drone/chords order predates the Custom VSTs route. The shared core is being built now from Plaits, Rings, Rings FX and the web playground, before the device test, with the same guard rails (bit-identical, IDs and state fixed, fresh review). The text below is kept as history.

- **Adam's order after Plaits and Rings:** hurdy-gurdy, then the drone (Lyra-8 / Subharmonicon ideas: cross-mod voices, subharmonics, autonomous drift), then the ChoralRoot-style chord instrument (lowest).
- **Build the hurdy-gurdy on a shared core** extracted from Job 1's findings: the engine-shim pattern, jacks/LFO/ADSR, RateAdapter, NoteEffect, param-table conventions, state versioning, web glue, test harness. Whatever #2 actually reuses becomes the core. Don't over-abstract ahead of that.
- **Guard rails:**
  - The existing plug-ins stay **bit-identical** through any refactor: `tests/bitidentity_v14.sh` plus the fidelity set, with every result explained.
  - IDs and state never move.
  - A fresh review runs on a frozen tree.
- **Design work comes first:** the hurdy-gurdy needs its own design loop with Adam (jobs, options side by side) before any building.

## Backlog (from builder notes and reviews)

- **No bypass on Rings FX:** the validator notes Rings FX has no bypass parameter.
- **Shared random state:** stmlib's `Random` is one static shared by all instances (a benign race if the host runs them on parallel threads).
- **Label redraw:** if test 4 fails, consider `restartComponent(kParamValuesChanged)` from the UI thread.
- **Spec text gaps:** with Pitch Hold On, the Note source keeps its value; turning On recalls the last MIDI pitch; old saves load as On.
- **Chord jack values:** every note of a chord in one block uses the first note's jack values.
- **Plaits peaks at non-48 kHz rates:** inter-sample peaks above 1.0 at host rates other than 48 kHz, only with many in-phase voices. Not a bug; level is Adam's call.
- **NI SDK:** build once with it (`maschine-plus` preset) if its host becomes reachable.
- **Before sharing:**
  - freeze the names, class IDs and row order
  - Mutable asks derivatives not to keep the module names; Adam knows and will rename
  - the repo and page are public

## Prompt to paste into a new session

> Attach and clone my repo adamtrabold/maschine-lab. Read CLAUDE.md, then HANDOFF.md, then the bottom of design/owner.md. You're the orchestrator, working as my design-buds skill describes, and you make no design calls yourself. Start Job 1 from HANDOFF.md: a mapper agent builds the architecture page from the actual code, a fresh reviewer verifies it against the code, and the same pass lists modularity findings, all without changing any code. Tell me in 3 lines where things stand and what you need from me, then go.
