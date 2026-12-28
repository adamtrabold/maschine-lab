# How the code fits together

What happens between a pad press and the speaker, where everything lives, and what the Maschine+ can and can't do. The rules are in [STANDARDS.md](STANDARDS.md), and the commands are in [BUILDING.md](BUILDING.md).

- [The short version](#the-short-version)
- [Where things live](#where-things-live)
- [The knob table](#the-knob-table)
- [How sound gets made](#how-sound-gets-made)
- [Two different outputs](#two-different-outputs)
- [Saving](#saving)
- [Adding a plug-in](#adding-a-plug-in)
- [The website's sound](#the-websites-sound)
- [The generated site pages](#the-generated-site-pages)
- [What the Maschine+ can and can't do](#what-the-maschine-can-and-cant-do)
- [Facts about the original modules](#facts-about-the-original-modules)
- [Code conventions](#code-conventions)
- [In brief](#in-brief), for agents

## The short version

You press a pad. The Maschine+ sends the note to the plug-in. Our shared code passes the note and the current knob values to that plug-in's engine. The engine turns them into what the original module would see at its knobs and jacks, then runs Mutable's own code to make the sound. The result is converted to the Maschine+'s sample rate and goes to the speaker.

If you know HTML, CSS and JavaScript, think of it like this:

- **`plugins/core/` is the shared library.** Every plug-in uses it, the way every page imports the same script.
- **A folder in `plugins/plugins/` is one page.** It holds only what's particular to that module.
- **The knob table is a JSON-like list,** one row per knob. The plug-in and the website both read it, so a knob is described once.
- **`plugins/third_party/` is other people's code,** like `node_modules`. It's downloaded, and never edited.

There are seven plug-ins but four folders. Frings, Beans and Clowns are each built twice from one folder, as an instrument and as an effect.

The website plays the same engines. They're compiled a second time, into a file browsers can run.

## Where things live

| Folder | What's in it |
|---|---|
| `plugins/core/params/` | the knob table format and its JSON export |
| `plugins/core/engine/` | shared by the engines: sample-rate conversion, voices, envelope, LFOs, Random Mod, knob smoothing, dry/wet, the two-output code, shared table rows |
| `plugins/core/vst/` | everything that talks to the Maschine+: parameters, saving, notes, the base class `NotePlugin` |
| `plugins/core/dsp/` | small sound blocks from NI's examples |
| `plugins/plugins/` | the four plug-in folders |
| `plugins/third_party/` | downloaded code, never edited |
| `plugins/upstream/` | compiles Mutable's code; `beads_shim/` and `shim/` hold our stand-ins for a few of its headers |
| `plugins/cmake/`, `plugins/toolchain/` | build helpers and compiler settings |
| `plugins/tests/` | tests and the committed knob tables |
| `plugins/tools/` | render tools and the packaging script |
| `web/` | builds the website's sound engine, and tests it |
| `site/` | the website |
| `dist/` | finished plug-ins, ready for the SD card |

### Layers

A plug-in folder uses `core/vst`, which uses `core/engine`, which uses `core/params`. Nothing in `core/` may use a plug-in folder.

`params`, `engine` and `dsp` know nothing about VST3. That's what lets the website and the tools use them. The build checks it: `core_layer_check` compiles each of their headers without the VST3 SDK, so a stray VST3 include fails.

### What goes in core and what doesn't

If you're about to copy a block from one plug-in folder to another, it belongs in `core/`. Don't move it there before a second plug-in needs it.

### A plug-in folder

Every folder has the same five parts:

| File | What it holds |
|---|---|
| `*Config.h` | choices fixed when it's built, such as voice count and output level |
| `*Engine.h`, `*Engine.cpp` | the shim: how this module is fed. No VST3 |
| `*Params.h` | the knob table, plus `PluginInfo`: name, class ID, state tag and version, knob order |
| `*Plugin.cpp` | connects the engine to `NotePlugin`; also display texts that depend on other knobs, and conversions of old saves |
| `ExportParams.cpp` | writes the table as JSON |

Two folders have more:

- **`beads/`**: `BeadsCore.*` (the module's two halves and what Freeze holds), `BeadsUpstream.h` (reaches private parts of Mutable's classes without editing them), `DelayGuard.h` (blocks settings that crash Mutable's delay) and `GateClock.h` (exact clocks). Its engine is a library, `beads_engine`, that the tools and tests also use.
- **`clowns/`**: `ClownsFirmware.*` (the module's engine behind one interface), `ClownsHolds.h` (AutoFreeze, Gaps, and the strip on Freeze) and `ClownsRecording.h` (what Freeze holds, while playing and in the project).

## The knob table

Each `*Params.h` holds a list with one row per knob: its name, range, default, how it reads on the screen, and its `role`, the engine input it drives.

```cpp
P{"Timbre", "Timbre", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleTimbre},
```

Everything else reads this list: the Maschine+'s knobs and texts, saved projects, the website and the tests. A table can have at most 64 rows (`kMaxParams`).

Rows that several plug-ins share, such as the envelope, the jacks and Random Mod, are written once in `core/engine/SharedRows.h`. A plug-in joins them in with `lab::params::concat(...)`, much like `[...a, ...b]` in JavaScript.

### The exported tables

Every build writes each table to `plugins/out/<preset>/params/<slug>.json`. The slugs are `plates`, `frings`, `frings-fx`, `beans`, `beans-fx`, `clowns` and `clowns-fx`.

Each file has the plug-in's `name`, `classId`, `stateMagic` (the tag), `stateVersion` and `displayOrder`. Each knob has:

- `id`, `page`, `slot`, `title`, `units`, `role`
- `scale`, `display`, `min`, `max`, `default`, `defaultNormalized`, `stepCount`
- `texts`, what the screen shows at each step of a stepped knob
- `stableIds`, for a list
- `formatter`, where a function writes the text

Texts that depend on other knobs, such as DX7 patch names and chord names, aren't in the file.

Copies are committed in `plugins/tests/param_tables/`. `ctest` fails if they differ from the build and says which line, so a changed knob always shows up in review.

### Changing a knob

1. Edit the row in `*Params.h` and rebuild the plug-ins.
2. Copy the new JSON files from `plugins/out/maschine-plus/params/` over the ones in `plugins/tests/param_tables/`.
3. Run `web/build.sh`. The page picks up the new name, range, default and list.

**A new knob** goes at the end of the table. It also needs its key in `ROWKEY` and an explanation in the page's knob list, both in `site/index.html` (for Clowns, `site/clowns.js`). `ROWKEY` is in ID order. The page shows a console error if a row has no knob, or a knob no row.

**An engine input that no knob drives** has its value in two places, by role number: `NO_KNOB` in `site/engine-worklet.js` and `ROLEDEF` in `site/index.html`. Change both.

## How sound gets made

The Maschine+ asks for sound one small block at a time. For each block, `NotePlugin::process()`:

1. gives the engine the latest knob values (`setRole`)
2. passes on bend, touch strip, pressure, tempo and transport (`startBlock`)
3. makes sound up to each note, then applies the note (`render`, `noteOn`, `noteOff`, `polyPressure`)

Each engine runs at its module's own rate and block size:

| Plug-in | Rate | Samples per block |
|---|---|---|
| Plates | 48 kHz | 12 |
| Frings, Frings FX | 48 kHz | 24 |
| Beans | 48 kHz | 12 |
| Beans FX | 24, 32 or 48 kHz, by Quality | 6, 8 or 12 |
| Clowns, Clowns FX | 32 kHz | 32 |

`core/engine/RateAdapter.h` converts to the Maschine+'s rate. An effect whose own rate changes, like Beans FX, uses `MultiRateAdapter.h`: one converter per rate, all made in `prepare()`, and one reported delay.

**Clowns holds two versions of Clouds,** Mutable's and Parasites. They use the same names, so Parasites is compiled with `clouds=clouds_parasites` to rename its namespace. `ClownsFirmware.cpp` is compiled once against each. Nothing else may include `clouds/...`. The website build does the same.

Spectral mode's heaviest work comes once in 32 blocks. `SpectralSteps`, in the same file, spreads it out, and `clowns_tests` proves the sound is unchanged.

## Two different outputs

What the knobs do and why is in [STANDARDS.md](STANDARDS.md#two-different-outputs). The code is `core/engine/OutputPair.h`, shared by the plug-ins and the website. The rows are `rows::outputBalance` and `rows::spread` in `SharedRows.h`.

An engine gives it A and B at 48 kHz (`OutputPair::process`). With `a` = A > B, `s` = Spread and `q = min(a, 1 − a)`:

```
left  = (1 − a)·A + a·B + s·q·(A − B)
right = (1 − a)·A + a·B − s·q·(A − B)
```

So Spread does nothing at 0 % or 100 %, and at 50 % a full Spread puts A and B entirely on their own sides.

**Level matching.** A blend loses level where A and B cancel. The code compares the blend's power with that of the two outputs heard separately and boosts by the difference.

- Power is averaged over 100 ms.
- The boost rises over 100 ms and falls over 20 ms. For the first 100 ms after a reset it moves over 10 ms.
- It never goes below 1 or above +12 dB, and it holds through silence.
- A side that plays only one output isn't touched.
- A plug-in with a Clip switch clips after the matching.

**When you use it:**

- At exactly the default values, run the old path, so existing sound stays byte-identical.
- Smooth both knobs like the module's own.
- Blend the outputs as the module gives them. For Rings that's ODD plus EVEN: inverting EVEN lost more on some models than it saved on others.

## Saving

A saved project holds the plug-in's four-letter tag, a version, and a list of knob IDs and values (`core/vst/State.h`). Unknown IDs are skipped and missing knobs get their defaults, so adding knobs doesn't break old projects. What must never change is in [STANDARDS.md](STANDARDS.md#what-never-changes).

After the knobs, a plug-in can save more in sections (`core/vst/StateSection.h`). Each has its own tag, version, size and checksum.

| Section | Plug-in | Holds |
|---|---|---|
| `BREC` | Beans FX | the frozen recording |
| `BRHD` | Beans | the held chord |
| `REC1` | Clowns, Clowns FX | the frozen recording |

Read a section after `NotePlugin::setState()`. If anything is wrong with it, open without it.

Loading and saving must never make the sound wait:

- **Beans** builds a whole new engine off the audio thread and swaps it in with one pointer. A save copies only while the held sound is keeping still (`BeadsPlugin.cpp`, `Engine::saveHeld`).
- **Clowns** passes the recording through a slot that neither side waits for (`RecordingSlot`).

## Adding a plug-in

Steps 1–7 give you a tested plug-in, 8 packages it, 9 puts it on the website, and 10 keeps the records. Read [STANDARDS.md](STANDARDS.md) first.

1. **Copy a folder.** Use `plugins/plugins/pvoice/` for an instrument or `plugins/plugins/resonator/` for an effect. Rename the files and add the folder to `plugins/CMakeLists.txt`. `resonator/` builds twice, so for an effect alone, drop the second `lab_add_plugin` and everything about `RESONATOR_EFFECT`.
2. **Set up its build.** In its `CMakeLists.txt`, call `lab_add_plugin(<Name> VERSION 0.1.0 SOURCES ... LIBS <upstream lib>)` and `lab_add_param_export(<Name> SOURCES ExportParams.cpp SLUGS <slug>)`. Add any new Mutable files to `plugins/upstream/CMakeLists.txt`. Any other new target, such as a test, calls `lab_target_warnings(<target>)`.
3. **Write the engine:** a `Role` list, `setRole`, `reset`, the note functions, and `render` or `process` at the module's own rate. Use `engine/Controls.h` for smoothing and jacks, and `engine/Modulation.h` for modulation. If the module has two different outputs, use `OutputPair.h`.
4. **Write the table and `PluginInfo`** in `*Params.h`, with new random class IDs and a new four-letter tag. The vendor name is shared (`lab::params::kVendor`). Copy the `static_assert` lines from the folder you started with. They stop the build if the knob order misses or repeats a knob, or the table is too long.
5. **Connect it.** In `*Plugin.cpp`, extend `lab::vst::NotePlugin` and end with `LAB_VST3_FACTORY(myplugin::kInfo, myplugin::Plugin)`.
6. **Build and test.** The first `ctest` run fails because the table isn't committed yet. Copy `plugins/out/maschine-plus/params/<slug>.json` into `plugins/tests/param_tables/`, commit it, and run it again.
7. **Add its checks** to `plugins/tests/plugin_checks.sh`.
8. **Package it** with `plugins/tools/package.sh`. The script finds new plug-ins by itself, but start from a clean build, because it also packages anything left over. Then check `dist/`.
9. **Put it on the website:**
   - `web/tools/make_param_tables.py`: add the slug to `SLUGS`.
   - `web/sources.sh`: add the engine folder to `ENGINE_INCLUDE_DIRS` and new Mutable files to `MI_SOURCES`. If names clash with another module's, compile it apart, as Beans and Clowns do.
   - `web/src/`: add the functions the page calls (`_new`, `_reset`, `_set`, `_note_on`, `_note_off`, render), marked `EXPORT`. Plates (`pv_*`) and Frings (`rr_*`) are in `web_glue.cpp`. Beans (`bd_*`) and Clowns (`cl_*`) have their own files.
   - `site/engine-worklet.js`: add its `SLUG` and `NO_KNOB` entries, and create its engine.
   - `site/index.html`: add its `TABLE`, `PL`, `ROWKEY` and `ROLEDEF` entries and an explanation of each knob. Its page code can live in its own file, like `site/clowns.js`, whose first lines list what it can bring.
   - Run `web/build.sh`, then the page checks. Watch the processor load for 20 seconds after the sound stops, for the reason under [How it differs](#how-it-differs-from-the-plug-ins).
10. **Keep the records.** Update the generated site pages, add a [LOG.md](LOG.md) entry, and keep its rows in both README tables true from the day its design starts.

## The website's sound

The page is plain HTML, CSS and JavaScript with no build step. Its sound comes from `site/mi.wasm`: the plug-ins' C++ engines compiled to WebAssembly, a format browsers can run. You only rebuild it when engine code or a knob table changes.

A tap goes from `site/index.html` to `site/engine-worklet.js`, which runs on the browser's audio thread. That calls the functions in `mi.wasm`.

`web/build.sh` reads the engines straight from `plugins/`, so the page and the plug-ins can't drift apart. It also turns the committed knob tables into `site/param-tables.js`. The page takes every knob's name, default, range, list, page and role from there.

The page keeps only what's its own: explanations, dimming, and texts that read better on a page (`C♯3`) or depend on other knobs.

| Path in `web/` | What it is |
|---|---|
| `build.sh` | the build. `--prof` makes `web/out/mi-prof.wasm`, for the browser's profiler |
| `sources.sh` | the list of what gets compiled. If plug-in folders move, change it here |
| `src/web_glue.cpp` | the functions the page calls, for Plates and Frings |
| `src/web_pvoice.cpp` | the Plates engine plus one web-only function |
| `src/web_beads.cpp`, `src/web_clowns.cpp` | the same for Beans and Clowns |
| `gen/` | the Frings engine with small web additions, remade on every build; `ResonatorEngine.diff` shows them |
| `tools/` | tests and generators |
| `out/` | build and test output, not committed |

`tools/make_gen.py`, which writes `gen/`, looks for three exact lines in `ResonatorEngine.cpp`. It stops with an error if they change.

### How it differs from the plug-ins

At 48 kHz most renders are identical, sample for sample. The differences:

- **Very small numbers.** As a sound dies away its numbers get tiny, and some processors slow down badly on them. The plug-ins round them to zero automatically, but WebAssembly can't. So the web code clears them by hand in Plates and Beans, and adds an inaudible signal (−400 dB) to Frings' input.
- **Other sample rates.** At 44.1 kHz the converter rounds slightly differently, more than 120 dB below the sound.
- **Randomness.** Each engine starts its random numbers differently, so random settings can't be compared directly. The Clowns test fixes the starting point.
- **Loudness of Clowns and Clowns FX.** Their drones are about 19 dB louder than their notes. The page (`PageLevel`, in the worklet) holds sustained sound at −14 dBFS and rounds off peaks. The plug-ins don't.
- **Phones play at most 4 Plates voices** unless you lift the cap. It hasn't been tested on an iPhone, so it may not be needed.
- **Beans FX's input is always stereo.**
- **Nothing is saved between visits.**

The effects can take a drum loop, Plates, the microphone or your own samples. Samples stay in the browser and are never uploaded. A sample is cut at 20 seconds, and at most 120 seconds are kept in memory.

### Tools for testing it

Setup and expected results are in [BUILDING.md](BUILDING.md). Install Node packages outside the repo.

| Tool in `web/tools/` | What it's for |
|---|---|
| `fidelity.py`, `clowns_fidelity.py` | compare the website with the plug-ins, sample by sample |
| `bitidentity_web.js` | compare with the baseline build |
| `smoke.js` | load the page, play pads, report console errors |
| `page_dump.js` | write out everything the knob panel shows, to compare before and after |
| `panel_shots.js`, `shots.js` | stills of the panel, and of the deck and diagrams |
| `tap_switches.js` | check that one tap switches every on/off knob |
| `clowns_level.js`, `clowns_loudness.js` | check the loudness handling for Clowns |
| `render.js` | render one test case to a WAV, without a browser |
| `probe.js`, `samples_test.js` | look at one note's messages; test a folder of samples |
| `stamp_assets.py` | when publishing, give changed files new addresses so browsers don't mix old and new |

## The generated site pages

`web/tools/site_pages/gen.py` writes `site/architecture.html` (how the code is built) and `site/principles.html` (the rules in plain language). Change the text or diagrams in that folder, never in the pages themselves. Then run:

```sh
python3 web/tools/site_pages/gen.py
git diff site/
```

It needs only Python and git, plus the repo's history back to the commit named in `DESCRIBES`. It stops, and writes nothing, if:

- **A reference is missing** (`MISSING ANCHORS`). Every file and line on the pages is found by searching for a piece of its text. If that text moved or changed, including in these docs, fix the reference.
- **The code map is wrong** (`CODE MAP MISMATCH`). Its arrows must match the real `#include` lines.
- **The code has changed** since the commit in `DESCRIBES`. Check both pages against the code, update them, then set `DESCRIBES` to the new commit.

| File | What it holds |
|---|---|
| `gen.py` | the content and diagrams |
| `architecture.body.html`, `principles.body.html` | the page layouts; `gen.py` fills in each `{{NAME}}` |
| `css.py` | the styles, taken from `site/index.html` plus a few |
| `svg.py` | draws the diagrams |
| `ev.py`, `incmap.py` | look up references, and scan the includes |

"Text may be tight" at the end of a run is a rough guess about diagram labels. Look at the stills.

## What the Maschine+ can and can't do

These are for Maschine+ OS 2.4, from [NI's manual](https://docs.native-instruments.com/online-guides/maschine-plus-manual/en/maschine-plus-lab) unless it says otherwise.

**It can**
- Load Linux VST3 and VST2 plug-ins from `Native Instruments/VST` on the SD card, after a one-time unlock ([INSTALL.md](../INSTALL.md)). LIST shows any that failed.
- Show several pages of 8 knobs. Adam has seen this on all seven plug-ins.
- List instruments with instruments and effects with effects.
- Load plug-ins and set their parameters through a server on the device (MCP, port 3019). SSH root access is available.

**It can't**
- Show a plug-in's own interface. You only get knobs, with names, units and texts from our table.
- Name or group the knob pages, or list presets, without NKS, NI's format for partners.
- Reset a knob to its default. ERASE plus the knob only clears its modulation.

**Its processor** is an Intel Atom E3940: 4 cores at 1.6 GHz, up to 1.8. It has SSE4.2 but not AVX. Plug-ins need glibc 2.35 or older. How hard ours work it hasn't been measured.

### Pads and the touch strip into an effect

**Nobody has tried this on the device yet.** It decides whether the strip or a pad can work Freeze on an effect. From NI's manuals:

- **Notes go to the first plug-in in a Sound.** An effect can sit in that first slot, and other Sounds can be sent into it. So an effect in its own Sound should get that Sound's pads. The manual says this about incoming MIDI notes; that pads and the strip do the same is our guess.
- **An effect placed after an instrument won't get the notes.** The instrument does.
- **The strip in Mod mode sends mod wheel (CC1)** and stays where you leave it. The manual doesn't say whether effects receive it.
- **The strip in Perform mode only drives NI's own Perform FX.**
- **Lock snapshots** let pads recall up to 64 snapshots without MIDI, but each recalls every parameter in the project, not just Freeze. (This is from the MK3 manual; the Maschine+ has LOCK too.)
- **Lua scripts** can read pads and the strip. There's no documented way for one to set a plug-in's parameter.

A quick test: put Frings FX, which already reads notes and CC1, in the first slot of its own Sound. Clowns FX has a **Strip Frz** setting made for this. The steps are test 1 in [INSTALL.md](../INSTALL.md).

The other open questions are in [HANDOFF.md](../HANDOFF.md) and [BACKLOG.md](BACKLOG.md).

## Facts about the original modules

These matter when you write or change an engine. The code is [pichenettes/eurorack](https://github.com/pichenettes/eurorack) and [pichenettes/stmlib](https://github.com/pichenettes/stmlib), under the MIT licence.

- **Plaits is tuned for 47,872.34 Hz.** At 48 kHz it plays about 4.6 cents sharp, so our engine lowers every note to correct it.
- **Plaits with nothing in its trigger jack runs freely** and skips its low-pass gate. Nine of its engines never use the gate.
- **Rings with nothing in V/OCT** needs `performance_state.tonic` set to the note and `performance_state.note` set to 0. `tonic` alone sets the pitch of the sympathetic strings.
- **Rings picks its chord from Structure:** the knob times 10, rounded, from 0 to 10. It resists changing by 0.1 so it doesn't flicker.
- **Rings' FM voice output sits well off centre** (a DC offset), and its string-and-reverb a little.
- **How heavy they are,** measured on a desktop processor and useful only for comparison: Plaits 16–121 ns per sample (FM is heaviest), Rings 46–364 (Modal is heaviest, and Polyphony 1 slowest).

## Code conventions

**Names**
- `core/<layer>/` is the build target `lab::<layer>`. Its code is in the namespace of the same name, except `core/engine`, which still uses `lab::mi`. Rename that only together with the website's code.
- One main class or topic per header, `UpperCamelCase.h`. A plug-in's files start with its short name (`PVoice*`, `Resonator*`).
- Types are `UpperCamelCase`, functions and variables `lowerCamelCase`. Members end in `_`, and constants are `kName`.
- Engine inputs are `kRole...`, jacks are `kJack...`, and table IDs are `kParam...` (`kIn...` and `kFx...` where a folder has two tables).
- A knob's title and short title are the same text. Names come from the plug-in's guide.

**Includes** start at `core/`, even inside it: `"engine/RateAdapter.h"`, never just `"RateAdapter.h"`. Libraries' own headers go by name. Two exceptions: files from NI's examples keep theirs, and a `.cpp` may include its own header by name.

**Code**
- C++20, no memory allocation on the audio thread, and no warnings from `-Wall -Wextra` in our code.
- In CMake, one library per layer. Settings are attached to a target, never global.
- VST3 the way NI's examples do it: `SingleComponentEffect`, a table-driven `ParamEffect`, and three exported symbols per plug-in.

**Commits** are small, and each one builds and passes the checks, so a regression is easy to find.

## In brief

`web/tools/site_pages/gen.py` checks these five lines against the code. If you edit one here, edit it there too.

- `plugins/` is CMake on NI's maschine-plus-sdk-examples structure. Plug-ins: `plugins/plugins/pvoice/` (Plates), `plugins/plugins/resonator/` (Frings, built twice: instrument and FX), `plugins/plugins/beads/` (Beans) and `plugins/plugins/clowns/` (Clowns), both built twice the same way. Each has `*Params.h` (the parameter table, row index = VST3 param ID; `ResonatorParams.h` holds two, `kInstrumentParams` and `kEffectParams`), `*Config.h`, `*Engine.*` (the shim that feeds upstream DSP the way the firmware does), `*Plugin.cpp` (hooks into `NotePlugin`), `ExportParams.cpp`.
- Shared code in `plugins/core/`: `params/` (table format, export), `engine/` (shared engine pieces), `vst/` (the VST3 side), `dsp/` (NI's small DSP blocks; the plug-ins use only `Denormals.h`, 12 others are covered by `common_tests`, and `OnePole.h` and `Smoother.h` are unused: `docs/BACKLOG.md` 53).
- Upstream is compiled in place by `plugins/upstream/CMakeLists.txt` from `third_party/` (fetched by `plugins/fetch_third_party.sh` at pinned commits). Never edit it.
- Toolchain: zig 0.17.1 targeting glibc 2.35, x86-64-v2 (no AVX). Two CMake presets: `maschine-plus-zig` (the one used) and `maschine-plus` (NI's SDK toolchain; its download was blocked from the cloud sandbox, never built).
- Web: `web/build.sh` → `site/mi.wasm` and `site/param-tables.js`; details in `docs/STRUCTURE.md`.

Some words in those lines: **VST3** is the plug-in format, **CMake** is the build tool, **DSP** is the code that makes sound, **upstream** is other people's code, and a **shim** is our adapter around it.
