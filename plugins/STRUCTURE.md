# How the plug-ins are built

This folder builds three VST3 plug-ins for Maschine+ — Plaits, Rings and Rings FX — from
Mutable Instruments' original code. The same structure is meant to carry the next plug-in. This
page is the map: where things live, the rules that keep it tidy, and how to check a change.

If you know HTML, CSS and JavaScript: think of `core/` as a shared library that every page
imports, a plug-in folder as one page, and the parameter table as a JSON-like list that both the
plug-in and the website read.

## The layout

```
plugins/
├── core/                     shared by every plug-in
│   ├── dsp/       lab::dsp      small signal-processing blocks (from NI's SDK examples)
│   ├── params/    lab::params   the parameter table format, PluginInfo, the JSON export
│   ├── engine/    lab::engine   what the engines share: 48 kHz rate adapters, voice allocator,
│   │                            modulation (ADSR, LFO, Random Mod), knob smoothing, dry/wet mix,
│   │                            and the shared parameter rows (SharedRows.h)
│   └── vst/       lab::vst      the VST3 side: parameters and state, MIDI controllers, the
│                                plug-in class (NotePlugin), the factory, linker settings
├── plugins/
│   ├── pvoice/               Plaits
│   └── resonator/            Rings and Rings FX (one source, built twice)
├── upstream/                 compiles Mutable's code (third_party/, never edited)
├── cmake/                    lab_add_plugin, lab_add_param_export
├── tests/                    unit tests, end-to-end checks, exported tables, bit-identity harness
└── tools/                    render host (vst3render), upstream reference (mi_render), scripts
```

### Layers: who may use whom

```
   plug-in folder  ──uses──▶  core/vst  ──▶  core/engine  ──▶  core/params
                                  │                │
                                  ▼                ▼
                             VST3 SDK        Mutable / SpeexDSP (upstream)
```

- **`params`, `engine` and `dsp` know nothing about VST3.** That is what lets the web page and
  the tools use them. The build enforces it: the table export programs and `mi_tests` are built
  without the VST3 SDK, so a VST3 include in those layers fails the build.
- Nothing in `core/` includes anything from a plug-in folder.
- Includes start at `core/`: `#include "engine/RateAdapter.h"`, `#include "vst/NotePlugin.h"`.
- Upstream code (`third_party/`) is never edited. Anything that adapts it is a "shim" in our code.

## What goes where

**In `core/`:** anything a second plug-in would otherwise copy. The test is simple: if you are
about to copy a block from one plug-in folder into another, it belongs in `core/` instead.

**In a plug-in folder:** only what is that plug-in's own. Each folder has the same five files:

| File | What it holds | Example (Plaits) |
|---|---|---|
| `*Config.h` | build-time choices and owner decisions, each in one place | voice count, output gain, Patch presets |
| `*Engine.h/.cpp` | the shim: how this module is fed (its CVs, its output stage, its smoothing table). No VST3. | `PVoiceEngine` around `plaits::Voice` |
| `*Params.h` | **the table** (one row per knob) and the `PluginInfo` (names, class ID, state magic/version, knob order) | `kParams`, `kInfo` |
| `*Plugin.cpp` | connects the engine to `NotePlugin` (about 7 short functions), plus display texts that depend on other knobs and conversions of old saves | `formatDynamic`, `migrateState` |
| `ExportParams.cpp` | five lines: writes the table as JSON | |

Don't build an abstraction nothing uses: a piece moves into `core/` when a second plug-in needs
it, not before.

## The parameter table: the single source of truth

Each plug-in's `*Params.h` holds one table: a list of rows, one per knob. A row says the knob's
name, range, default, how it reads on the display, and which engine input (`role`) it drives:

```cpp
P{"Timbre", "Timbre", "%", Scale::Linear, Display::Percent, 0, 1, 0.5, 0, nullptr, kRoleTimbre},
```

Rows that several plug-ins share (Random Mod, the envelope, the jacks, Pitch, Bend, LFO Phase)
are written once in `core/engine/SharedRows.h` and joined in, much like `[...a, ...b]` in
JavaScript:

```cpp
inline const auto kParams = lab::params::concat(
    std::array{ P{...}, P{...} },                 // this plug-in's own rows
    rows::randomMod({kRoleWander, ...}),          // 5 shared rows
    rows::envelope({kRoleEnvAttack, ...}), ...);
```

Everything else reads the table: the VST3 parameters and their display texts, the saved state,
the knob pages on the device, and — through the JSON export — the web page and the tests.

### The exported tables (for the web page)

Every build writes `out/<preset>/params/<slug>.json` (`plaits`, `rings`, `rings-fx`). Each file
has the plug-in's identity (`name`, `classId`, `stateMagic`, `stateVersion`), `displayOrder`,
and one entry per parameter: `id`, `page` and `slot` on the device, `title`, `units`, `scale`,
`display`, `min`, `max`, `default`, `defaultNormalized`, `stepCount`, `role` (the engine input
number the web glue sets), the display `texts` of every step of a stepped knob, `stableIds` of a
list, and `formatter` (`rate`, `pitch`, `note`) where the text comes from a function. Texts that
depend on other knobs (a DX7 patch name, a chord name) are not in the file.

The committed copies in `tests/param_tables/` (and `page1/` for the page-1 build) are checked by
`ctest`: if a table changes, the test says which line. If the change is intended, copy the new
file over the committed one in the same commit, so the change shows up in review.

## What never changes (once a version is shared)

A saved project stores parameter IDs and values; the host finds the plug-in by its class ID.
Breaking these breaks people's projects.

- **Parameter IDs:** a row's position in the table is its ID. Add rows at the end; never
  reorder or remove one. The knob order on the device is separate (`displayOrder`), so knobs can
  move between pages without touching IDs.
- **Class IDs** (`PluginInfo::classId`) and the **state magic** (`PVOI`, `RRES`, `RRFX`).
- **The meaning of a stored value.** If a range or a list changes meaning, raise
  `stateVersion` and convert old values in `migrateState` (Plaits does this for its chords).
  Lists are saved by stable ID (`valueIds`), so a list can be reordered without a new version.
- **Engine roles** are not saved, but the web page sets engines by role number: treat the
  role enums like IDs (append only) until the page reads roles from the exported tables.

The state format itself is in `core/vst/State.h`: magic, version, then (ID, value) pairs. A
newer plug-in reads an older state; unknown IDs are skipped and missing ones get defaults.

## How a block of sound gets made

`NotePlugin::process()` (in `core/vst`) runs once per host block:

1. take the latest knob values and hand each row's plain value to the engine (`setRole`);
2. pass pitch bend, mod wheel, pressure and the host's tempo/transport (`startBlock`);
3. render up to each MIDI event, then apply it (`render`, `noteOn`, `noteOff`, `polyPressure`).

The engine runs at the module's own 48 kHz in the module's own block size (Plaits 12 samples,
Rings 24); `core/engine/RateAdapter.h` converts to the host's rate. The sound itself is
Mutable's code, unchanged.

## Adding a plug-in

1. Copy `plugins/pvoice/` (an instrument) or `plugins/resonator/` (an effect) to a new folder
   and rename the files. Add the folder to `CMakeLists.txt` (`add_subdirectory`).
2. In its `CMakeLists.txt`: `lab_add_plugin(<Name> VERSION 0.1.0 SOURCES ... LIBS <upstream lib>)`
   and `lab_add_param_export(<Name> SOURCES ExportParams.cpp SLUGS <slug>)`. Add the upstream
   sources to `upstream/CMakeLists.txt` if they are new.
3. Write the engine shim: a `Role` enum, `setRole`, `reset`, note functions, `render`/`process`
   at 48 kHz. Use `engine/Controls.h` for smoothing and jacks, `engine/Modulation.h` for sources.
4. Write the table and `PluginInfo` in `*Params.h`. Make **new random class IDs** and a new
   four-letter state magic; never reuse another plug-in's.
5. In `*Plugin.cpp`, derive from `lab::vst::NotePlugin`, connect the hooks, and end the file
   with `LAB_VST3_FACTORY(myplugin::kInfo, myplugin::Plugin)`.
6. Build, run `ctest`, commit the new `tests/param_tables/<slug>.json`.

## Checking a change

From `plugins/`:

```
cmake --preset maschine-plus-zig && cmake --build out/maschine-plus      # validator runs per plug-in: 47/0
cmake --preset maschine-plus-zig -B out/page1 -DLAB_PAGE1_PATCH=ON && cmake --build out/page1
(cd out/maschine-plus && ctest)                                           # unit tests + table check
tests/plugin_checks.sh                                                    # end-to-end behaviour
tests/bitidentity_refactor.sh out/maschine-plus /home/claude/baseline-3051426 out/page1
```

**Bit-identity** is how a refactor proves it changed nothing you can hear or see: the harness
renders 620 cases (all three plug-ins, 44.1/48/96 kHz, instrument and FX, page-1 build) with the
new build and compares every output file byte for byte with renders of the reference build
(commit 3051426), plus parameter tables, class IDs, display texts and saved states. A refactor
lands only with `RESULT: bit-identical to the baseline`. A change that is *meant* to change the
sound is a design decision for the owner, never part of a refactor.

## The web playground

The web build (`web/build.sh`) compiles the same engine code to `mi.wasm`; `web/sources.sh`
lists the folders it reads from `plugins/`. Since this layout, those are
`plugins/plugins/resonator plugins/plugins/pvoice plugins/core/engine plugins/core`. The page can
take its knob tables from the exported JSON instead of typing the rows again.

## Conventions followed

- Modern CMake: one library per layer, linked by namespaced aliases (`lab::vst`), include paths
  and features attached to targets, no global flags beyond the toolchain's.
- C++20 (for `std::span`), no allocation on the audio thread, `-Wall -Wextra`
  clean in our code.
- VST3 as NI's SDK examples do it: `SingleComponentEffect`, a table-driven `ParamEffect`, the
  state format of `State.h`, three exported symbols per binary.
- Files taken from NI's examples keep their copyright line and say what was modified and when.
- Commits are small, each builds, and each passes the bit-identity harness.
