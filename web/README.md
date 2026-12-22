# web/ — how the playground's sound engine is built

The page in `site/` is plain HTML, CSS and JavaScript. Its sound comes from one file,
`site/mi.wasm`: the same C++ engine code the Maschine+ plug-ins use, compiled to
WebAssembly (a binary format browsers can run, the way they run JavaScript). This folder
holds everything that makes that file. The page itself needs no build step; you only
rebuild `mi.wasm` when the engine code changes.

## Build it

From the repo root (any folder works):

```sh
plugins/fetch_third_party.sh      # once: downloads the upstream Mutable Instruments code
pip install ziglang==0.17.1       # once: the compiler (zig, packaged for Python)
web/build.sh                      # -> site/mi.wasm and site/param-tables.js, about 15–20 s
```

`zig` must be exactly 0.17.1: another version gives a slightly different `mi.wasm`, and the
script stops if it finds one. Check the result is what's committed with `git status` (no change
to `site/mi.wasm` means it rebuilt byte for byte), or `sha256sum site/mi.wasm`.

`web/build.sh --prof` makes the same engine with its function names kept, in
`web/out/mi-prof.wasm`, for the browser's performance profiler. It doesn't touch `site/`.

## What's where

| Path | What it is |
|---|---|
| `build.sh` | the build. Like a recipe: compile each source file, then link them into one `.wasm` |
| `sources.sh` | **the list of what gets compiled** and where it lives. If the plug-in folders move, edit this file only |
| `src/web_glue.cpp` | the functions the page calls (`engine-worklet.js` → `mi.wasm`); does the job the VST3 classes do in the plug-ins |
| `src/web_beads.cpp` | the same job as `web_glue.cpp` for Beans and Beans FX, plus the picture of the sounding grains the page draws |
| `src/web_clowns.cpp` | the same for Clowns and Clowns FX (`cl_*`, matching the `rr_*` functions). Its page code is `site/clowns.js` |
| `src/web_pvoice.cpp` | the Plates engine plus one web-only function (clears tiny numbers browsers are slow at) |
| `tools/make_param_tables.py` | writes `site/param-tables.js` (below); run by `build.sh` |
| `gen/` | a copy of the Frings engine with the web's small additions, made by `tools/make_gen.py` on every build. `gen/ResonatorEngine.diff` shows exactly what differs from the plug-in |
| `tools/` | test scripts (below) |
| `tools/site_pages/` | generates `site/architecture.html` and `site/principles.html` from the repo (its own README) |
| `out/` | build and test output; not committed |

The engine code itself isn't copied here: the build reads it straight from `plugins/`, so the
page and the plug-ins can't drift apart. The same goes for the shared pieces around the engines:
`web_glue.cpp` uses the plug-ins' own `core/engine/DryWetMix.h` (Frings FX's Dry/Wet and input clean-up)
and `Transport.h`.

## The knob tables: one source for plug-ins and page

Each plug-in's parameter table (its `*Params.h`) is exported as JSON by the plug-in build and
committed in `plugins/tests/param_tables/` (ctest fails if the plug-in and the committed file
differ). `build.sh` turns those files into **`site/param-tables.js`** (generated, never edit), and:

- `site/index.html` takes every knob's **name, default, range, list texts and page** from it, and
  which engine input (role) each knob drives. The page keeps only what is its own: its short key
  for each row (`ROWKEY`, in row-ID order), the explanations, dims and notes, and value texts that
  read better on the page (`C♯3` with a real sharp, `−` minus signs) or depend on other knobs (DX7
  patch and chord names, which the tables don't carry).
- `site/engine-worklet.js` takes each engine input's starting value from it.

A JS file rather than fetching the JSON: it loads with a plain `<script>` before the page's own
code (no waiting), the AudioWorklet can load it the same way (`addModule`), and Node can
`require` it for the test harnesses.

**Changing a knob** (name, range, default, list): change the plug-in's `*Params.h`, rebuild the
plug-ins, copy the new `out/<preset>/params/*.json` over `plugins/tests/param_tables/` (and
`page1/`), then `web/build.sh`. The page follows. Adding a knob also needs its key in `ROWKEY` and
its explanation in the page's knob list; the page stops with a console error if a row has no knob
or a knob no row. The page's rows are the default build's, in ID order, with the page-1 build's Patch
last (`ROWKEY` ends with `'patch'`); since spec v1.7 Patch has a lower ID than the newest rows in
the page-1 build, and `make_param_tables.py` maps that build's layout onto the page's rows.

## Test it

These need Node with Playwright, installed **outside** the repo (`docs/BUILDING.md` §1: never
`npm i` inside it) and, for the page tests, the site served locally on your own port
(`python3 -m http.server 8765 -d site`; the full, checked page-check block, with per-agent ports,
output under `web/out/` and stopping the server, is `docs/BUILDING.md` §8).

| Command | What it checks |
|---|---|
| `node web/tools/render.js case.json out.wav` | renders one case through the page's own worklet code, no browser |
| `node web/tools/smoke.js` | loads the page at phone and desktop width, plays pads, reports console errors; screenshots in `web/out/shots/` |
| `node web/tools/shots.js` | screenshots of the deck and diagrams |
| `python3 web/tools/fidelity.py` | web vs plug-in, sample by sample, for every case in `tools/cases.py` (web side: `render_cases.js`, the worklet's code in Node). Needs the plug-ins built (`plugins/out/maschine-plus`, or set `LAB_BUILD`); no server |
| `node web/tools/bitidentity_web.js site/mi.wasm <baseline> --worklet site/engine-worklet.js` | the refactor guard: 601 renders byte for byte against a baseline build (the sandbox keeps the one of commit 3051426 at `/home/claude/baseline-3051426`; to make it, `docs/BUILDING.md` "Capturing a baseline (CAPTURE=1)") |
| `node web/tools/page_dump.js [url] > web/out/after.txt` | everything the knob panel shows, as text (every knob, position, engine/model context, page layout, the role values sent). Dump before and after a page change and `diff` |
| `node web/tools/panel_shots.js <dir> [url]` | stills of the knob panel, every plug-in, pages 1–2, fallback off/on, 1440×900 and 390×844 (DPR 2) |
| `python3 web/tools/clowns_fidelity.py` | the same for Clowns and Clowns FX: 28 cases, with the random seed fixed on both sides, equal sample for sample |
| `node web/tools/tap_switches.js [url]` | one tap switches every on/off knob in every plug-in, on the knob and its screen, by touch, mouse and Space |
| `node web/tools/clowns_level.js` | `PageLevel`, what the page does to Clowns' loudness: quiet sound untouched, no overs, a drone held at -14 dBFS, a fade on coming back. Offline |
| `node web/tools/clowns_loudness.js [url]` | how loud Clowns and Clowns FX are at the speakers, every mode, in Chromium (3.5 minutes) |
| `node web/tools/probe.js`, `node web/tools/samples_test.js <folder>` | worklet messages for one note; the Samples source with a folder of WAVs |

## Adding a plug-in

The native steps are in `plugins/STRUCTURE.md`, "Adding a plug-in". On the web side, so the page
plays the same engine:

1. `web/tools/make_param_tables.py`: add the new slug to `SLUGS` (its tables must be committed in
   `plugins/tests/param_tables/` and `page1/`).
2. `web/sources.sh`: add the plug-in's folder to `ENGINE_INCLUDE_DIRS` (it holds the plug-in
   folders and `plugins/core`), and any new upstream
   sources to `MI_SOURCES`.
3. `web/src/web_glue.cpp`: export the engine's functions for the worklet, like Plates' `pv_*`
   and Frings' `rr_*` (`_new`, `_reset`, `_set`, `_note_on`, `_note_off`, render…), with the
   `EXPORT` macro. If the engine needs a web-only wrapper, add it as `web/src/web_<name>.cpp`
   like `web_pvoice.cpp` (or, for a plug-in with a glue of its own, `web_beads.cpp`). Check the load for
   20 s after the sound stops: wasm has no flush-to-zero (`flushDenormals()` there).
4. `site/engine-worklet.js`: the plug-in's `SLUG` entry, its `NO_KNOB` entry (roles no knob
   drives, by number), and creating its engine with the new exports.
5. `site/index.html` (edit in place): the `TABLE`, `PL`, `ROWKEY` and `ROLEDEF` entries, and each
   knob's explanation in the page's knob list.
6. `web/build.sh`, then the page checks (`docs/BUILDING.md` §8), `site/architecture.html` through
   its generator (`tools/site_pages/`), and a `docs/LOG.md` entry.

Details, measurements and the history of every decision: `NOTES.md`. Known problems:
`docs/BACKLOG.md`.
