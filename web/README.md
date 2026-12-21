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
web/build.sh                      # -> site/mi.wasm, about a minute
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
| `src/web_pvoice.cpp` | the Plaits engine plus one web-only function (clears tiny numbers browsers are slow at) |
| `gen/` | a copy of the Rings engine with the web's small additions, made by `tools/make_gen.py` on every build. `gen/ResonatorEngine.diff` shows exactly what differs from the plug-in |
| `tools/` | test scripts (below) |
| `out/` | build and test output; not committed |

The engine code itself isn't copied here: the build reads it straight from `plugins/`, so the
page and the plug-ins can't drift apart.

## Test it

These need Node with Playwright (`npm i playwright && npx playwright install chromium`) and,
for the page tests, the site served locally (`python3 -m http.server 8765 -d site`).

| Command | What it checks |
|---|---|
| `node web/tools/render.js case.json out.wav` | renders one case through the page's own worklet code, no browser |
| `node web/tools/smoke.js` | loads the page at phone and desktop width, plays pads, reports console errors; screenshots in `web/out/shots/` |
| `node web/tools/shots.js` | screenshots of the deck and diagrams |
| `python3 web/tools/fidelity.py` | web vs plug-in, sample by sample, for every case in `tools/cases.py`. Needs the plug-ins built (`plugins/out/maschine-plus`, or set `LAB_BUILD`) and is currently missing its test page (see `NOTES.md`, 2026-12-21) |

Details, measurements and the history of every decision: `NOTES.md`.
