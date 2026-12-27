# How the plug-ins are built

This folder builds seven VST3 plug-ins for Maschine+ — Plates, Frings, Frings FX, Beans, Beans FX, Clowns and
Clowns FX, ports of Mutable Instruments' Plaits, Rings, Beads and Clouds — from Mutable Instruments' original code. The same
structure is meant to carry the next plug-in. This page is the map: where things live, the rules that keep it tidy, and how to check a change.

If you know HTML, CSS and JavaScript: think of `core/` as a shared library that every page
imports, a plug-in folder as one page, and the parameter table as a JSON-like list that both the
plug-in and the website read.

## In brief

Checked against the code by `web/tools/site_pages/gen.py`: if you edit a line here, edit it there too. The full
picture is `site/architecture.html`.

- `plugins/` is CMake on NI's maschine-plus-sdk-examples structure. Plug-ins: `plugins/plugins/pvoice/` (Plates), `plugins/plugins/resonator/` (Frings, built twice: instrument and FX), `plugins/plugins/beads/` (Beans) and `plugins/plugins/clowns/` (Clowns), both built twice the same way. Each has `*Params.h` (the parameter table, row index = VST3 param ID; `ResonatorParams.h` holds two, `kInstrumentParams` and `kEffectParams`), `*Config.h`, `*Engine.*` (the shim that feeds upstream DSP the way the firmware does), `*Plugin.cpp` (hooks into `NotePlugin`), `ExportParams.cpp`.
- Shared code in `plugins/core/`: `params/` (table format, export), `engine/` (shared engine pieces), `vst/` (the VST3 side), `dsp/` (NI's small DSP blocks; the plug-ins use only `Denormals.h`, 12 others are covered by `common_tests`, and `OnePole.h` and `Smoother.h` are unused: `docs/BACKLOG.md` 53).
- Upstream is compiled in place by `plugins/upstream/CMakeLists.txt` from `third_party/` (fetched by `plugins/fetch_third_party.sh` at pinned commits). Never edit it.
- Toolchain: zig 0.17.1 targeting glibc 2.35, x86-64-v2 (no AVX). Two CMake presets: `maschine-plus-zig` (the one used) and `maschine-plus` (NI's SDK toolchain; its download was blocked from the cloud sandbox, never built).
- Web: `web/build.sh` → `site/mi.wasm` and `site/param-tables.js`; details in `web/README.md`.

## The layout

```
plugins/
├── core/         shared by every plug-in. Each folder: CMake target · C++ namespace
│   ├── dsp/      lab::dsp · lab::dsp: small signal-processing blocks from NI's SDK examples
│   │             (the plug-ins use Denormals.h; common_tests covers the rest)
│   ├── params/   lab::params · lab::params: the parameter table format, PluginInfo, the JSON export
│   ├── engine/   lab::engine · lab::mi: what the engines share: rate adapters, voice
│   │             allocator, modulation (ADSR, LFO, Random Mod), knob smoothing, dry/wet mix,
│   │             two-output gains (OutputPair.h) and the shared parameter rows (SharedRows.h)
│   └── vst/      lab::vst · lab::vst: the VST3 side: parameters and state, MIDI controllers, the
│                 plug-in class (NotePlugin), the factory, linker settings
├── plugins/
│   ├── pvoice/               Plates
│   ├── resonator/            Frings and Frings FX (one source, built twice)
│   ├── beads/                Beans and Beans FX (one source, built twice)
│   └── clowns/               Clowns and Clowns FX (one source, built twice): Clouds, with two Parasites modes
├── upstream/                 compiles Mutable's code (third_party/, never edited); beads_shim/ and shim/ hold our
│                             stand-ins for a few Beads headers and one Clouds header
├── cmake/                    lab_add_plugin, lab_add_param_export (AddPlugin.cmake),
│                             lab_target_warnings (LabWarnings.cmake), the VST3 SDK (Vst3Sdk.cmake),
│                             running the built SDK tools in a cross build (TargetLauncher.cmake)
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
  the tools use them. The build enforces it: the target `core_layer_check`
  (`core/CMakeLists.txt`, part of every build) compiles each header in `core/dsp`, `core/params`
  and `core/engine` on its own, without the VST3 SDK, so a VST3 include in any of them fails the
  build. The links say the same: `lab_engine` uses `lab_params`, `lab_vst` uses `lab_engine`.
- Nothing in `core/` includes anything from a plug-in folder.
- In our own files, includes start at `core/`, inside `core/` too (third-party library headers are
  included by name, e.g. `#include "speex_resampler.h"`): `#include "engine/RateAdapter.h"`,
  `#include "vst/NotePlugin.h"`, never a bare sibling name like `"Modulation.h"`. Two exceptions:
  files taken from NI's examples keep their includes as shipped (bare siblings in `core/dsp/` and
  `core/vst/`, e.g. `#include "Math.h"`, `#include "State.h"`), and a `.cpp` may include its own
  header bare (`State.cpp` → `"State.h"`).
- Upstream code (`third_party/`) is never edited. Anything that adapts it is a "shim" in our code.

## Naming

- **Folders and namespaces by layer:** `core/<layer>/` is CMake target `lab::<layer>`; code is in
  namespace `lab::dsp`, `lab::params`, `lab::vst`. The engine layer keeps its older namespace
  `lab::mi` (the web build refers to it); rename only together with the web side.
- **Files:** one main class or topic per header, `UpperCamelCase.h` (`NotePlugin.h`,
  `DryWetMix.h`). A plug-in's files start with its folder's short name (`PVoice*`, `Resonator*`)
  and follow the five-part pattern below.
- **Code:** types `UpperCamelCase`, functions and variables `lowerCamelCase`, members end in `_`,
  constants and enum values `kName`. Engine inputs are `kRole...`, table IDs `kParam...` (or
  `kIn...` / `kFx...` where one folder has two tables), jacks `kJack...`.
- **Parameter titles:** ASCII, at most 10 characters (the device's label width), the same text as
  title and short title. Owner-facing names come from `design/params-spec.md`.
- **Exported tables:** `<slug>.json`, slug = lower-case plug-in name with hyphens (`frings-fx`).

## What goes where

**In `core/`:** anything a second plug-in would otherwise copy. The test is simple: if you are
about to copy a block from one plug-in folder into another, it belongs in `core/` instead.

**In a plug-in folder:** only what is that plug-in's own. Each folder has the same five parts (`beads/` and `clowns/` have more
files besides, below):

| File | What it holds | Example (Plates) |
|---|---|---|
| `*Config.h` | build-time choices and owner decisions, each in one place | voice count, output gain, pulse lengths |
| `*Engine.h/.cpp` | the shim: how this module is fed (its CVs, its output stage, its smoothing table). No VST3. | `PVoiceEngine` around `plaits::Voice` |
| `*Params.h` | **the table** (one row per knob) and the `PluginInfo` (names, class ID, state magic/version, knob order) | `kParams`, `kInfo` |
| `*Plugin.cpp` | connects the engine to `NotePlugin` (about 7 short functions), plus display texts that depend on other knobs and conversions of old saves | `formatDynamic`, `migrateState` |
| `ExportParams.cpp` | a few lines: writes the table as JSON | |

Don't build an abstraction nothing uses: a piece moves into `core/` when a second plug-in needs
it, not before.

`plugins/beads/` has four more, because its engine does more: `BeadsUpstream.h` (access to private members
of the unmodified classes), `BeadsCore.*` (the module's two halves and what Freeze holds), `DelayGuard.h`
(settings that crash upstream's delay mode) and `GateClock.h` (sample-exact clocks). Its engine is a library
(`beads_engine`) that the tools and tests also link.

`plugins/clowns/` has three more: `ClownsFirmware.*` (the module's engine behind one interface, compiled once for
Mutable's Clouds and once for Parasites), `ClownsHolds.h` (AutoFreeze, Gaps and the strip on Freeze) and `ClownsRecording.h` (what Freeze holds, between the threads and in the project).

An effect whose DSP changes its own sample rate uses `core/engine/MultiRateAdapter.h`: one
`ProcessorAdapter` per rate, all made in `prepare()`, at one reported latency.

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

Every build writes `out/<preset>/params/<slug>.json` (`plates`, `frings`, `frings-fx`, `beans`,
`beans-fx`, `clowns`, `clowns-fx`). Each file has the plug-in's identity (`name`, `classId`, `stateMagic`, `stateVersion`), `displayOrder`,
and one entry per parameter: `id`, `page` and `slot` on the device, `title`, `units`, `scale`,
`display`, `min`, `max`, `default`, `defaultNormalized`, `stepCount`, `role` (the engine input
number the web glue sets), the display `texts` of every step of a stepped knob, `stableIds` of a
list, and `formatter` (`rate`, `pitch`, `note`, or a plug-in's own, as Beans' `density`) where the text comes from a function. Texts that
depend on other knobs (a DX7 patch name, a chord name) are not in the file.

The committed copies in `tests/param_tables/` are checked by
`ctest`: if a table changes, the test says which line. If the change is intended, copy the new
file over the committed one in the same commit, so the change shows up in review.

## What never changes (once a version is shared)

A saved project stores parameter IDs and values; the host finds the plug-in by its class ID.
Breaking these breaks people's projects.

- **Parameter IDs:** a row's position in the table is its ID. Add rows at the end; never
  reorder or remove one. The knob order on the device is separate (`displayOrder`), so knobs can
  move between pages without touching IDs.
- **Class IDs** (`PluginInfo::classId`) and the **state magic** (the tag: `PLTS`, `FRNG`, `FRFX`, `BEAD`, `BDFX`,
  `CLNS`, `CLFX`).
  The owner changed the first three once, knowingly, with the names (2026-12-21: "Everything, IDs too",
  "Change it too"; the tags were `PVOI`, `RRES`, `RRFX`), so saves of the earlier builds don't load.
- **The meaning of a stored value.** If a range or a list changes meaning, raise
  `stateVersion` and convert old values in `migrateState` (Plates does this for its chords).
  Lists are saved by stable ID (`valueIds`), so a list can be reordered without a new version.
- **Engine roles** are not saved, but the web build and its tests set engines by role number:
  treat the role enums like IDs (append only). The page reads which role each knob drives from
  the exported tables; only the few roles no knob drives are listed by number (`ROLEDEF` in
  `site/index.html`, `NO_KNOB` in `site/engine-worklet.js`), and `bitidentity_web.js` cases use
  role numbers.

The state format itself is in `core/vst/State.h`: magic, version, then (ID, value) pairs. A
newer plug-in reads an older state; unknown IDs are skipped and missing ones get defaults.

**More than knobs in the state** (`core/vst/StateSection.h`): after the pairs a plug-in may write sections,
each with a four-letter tag, its own version, its size and a checksum. A plug-in without sections writes and
reads exactly what it did before. Beans FX saves its frozen recording this way (`BREC`), Beans its held
chord (`BRHD`), Clowns and Clowns FX their frozen recording (`REC1`, `ClownsRecording.h`); tags and layouts are as
permanent as the state magic. Read a section after `NotePlugin::setState()`, and open without it if anything is wrong.
In Beans the audio thread takes no part: a load builds a new engine on the host's thread and hands it over with one pointer, and a save copies only
while the engine keeps the held sound still (`BeadsPlugin.cpp`, `Engine::saveHeld`).
Clowns hands the recording itself over, in a slot that neither side waits for (`RecordingSlot`).

## How a block of sound gets made

`NotePlugin::process()` (in `core/vst`) runs once per host block:

1. take the latest knob values and hand each row's plain value to the engine (`setRole`);
2. pass pitch bend, mod wheel, pressure and the host's tempo/transport (`startBlock`);
3. render up to each MIDI event, then apply it (`render`, `noteOn`, `noteOff`, `polyPressure`).

The engine runs at the module's own rate in the module's own block size (48 kHz: Plaits 12 samples,
Rings 24, Beans 12; Beans FX 24, 32 or 48 kHz by Quality, in 6, 8 or 12;
Clowns 32 kHz, 32); `core/engine/RateAdapter.h` converts to the host's rate. The sound itself is
Mutable's code, unchanged.

## Patterns

### Two different outputs

The owner, 2026-12-21: "Log this in architecture and patterns — when there are two separate outs
that are different than standard stereo out it should work like this". A module whose two
outputs are different sounds, not a stereo pair (Plaits OUT / AUX, Rings ODD / EVEN), gets:

- an **"A > B" knob**, 0–100 %, named for the module's own outputs (`Out > Aux`, `Odd > Even`):
  0 % = A only, 100 % = B only, in between both, weighted;
- **Spread**, −100 % to +100 %: + puts A toward the left and B toward the right, 0 % = the blend
  in both channels, − swaps the sides;
- both on the **last page**, appended to the table (`rows::outputBalance`, `rows::spread` in
  `core/engine/SharedRows.h`), with **defaults that reproduce the module's usual sound** (Plates:
  Out > Aux 0 %, Spread 0 %; Frings: 50 % with +100 %, ODD left and EVEN right);
- **automatic level matching** wherever a blend comes out quieter than the two outputs heard
  separately (owner: "Yes do it for any settings  that get quieter").

All of it is `core/engine/OutputPair.h`, shared by the plug-ins and the web build; an engine feeds
it A and B at 48 kHz (`OutputPair::process`). With `a` = A > B, `s` = Spread, `q = min(a, 1 − a)`:

```
left  = (1 − a)·A + a·B + s·q·(A − B)
right = (1 − a)·A + a·B − s·q·(A − B)
```

Each channel's two gains `gA`, `gB` are ≥ 0 and add up to 1; at `a` = 0 or 1, `q` = 0 and Spread
does nothing; at `a` = 50 %, Spread ±100 % is A and B on their own sides exactly.

**Level matching.** Heard separately, a channel's two outputs carry `ref = gA·PA + gB·PB` (their
powers); the blend carries `ref − gA·gB·E[(A − B)²]`, so it can only lose level, as much as A and
B cancel. The channel is boosted by `sqrt(ref / blend)`, from one-pole power averages (100 ms); the boost
rises over 100 ms, falls over 20 ms, moves over 10 ms for the first 100 ms of sound after a reset,
never goes below 1 (only lost level comes back) or above +12 dB, and holds through silence. There
is **no peak cap** (owner, 2026-12-21: "Wait maybe clipping is fine and the user should just turn
it fown"; "Yes, remove the cap"): a matched blend can peak above the louder output, and overs are
the user's to turn down (an engine with a clip switch applies it after the matching). A channel
with `gA·gB = 0` gets exactly 1, no follower in its path.

**Keep the defaults bit-identical** by running the old code (or passing the outputs through) while
the smoothed values are exactly the defaults; anything else, including a saved blend, changes
sound, so list the cases it changes in `tests/bitidentity_expected.txt`. Smooth both knobs like
the module's pots. Blend the outputs as they come out of the module (Rings: ODD + EVEN; measured,
inverting EVEN removed more of the sound on some models than it saved on others). Spec:
`design/params-spec.md`, "Outputs".

### Two firmwares with the same names (Clowns)

Clouds and Parasites use the same class, file and namespace names. `upstream/CMakeLists.txt` compiles
Parasites with `clouds=clouds_parasites`, which renames its namespace only. `ClownsFirmware.cpp` is compiled
once against each, behind one plain interface (`ClownsFirmware.h`), and those two libraries keep the
upstream headers private. Nothing else includes `clouds/...`. The web build does the same (`web/build.sh`).

Work that comes in bursts (Spectral's FFT, once in 32 blocks) is cut into steps by `SpectralSteps` in the same
file; `clowns_tests` proves the output is the same as doing it at once.

## Adding a plug-in

A new plug-in touches the native side, the packaging and the web playground. Steps 1–7 give a
built, tested plug-in; 8 ships it; 9 puts it on the page; 10–11 are the records.

1. Copy `plugins/pvoice/` (an instrument) or `plugins/resonator/` (an effect) to a new folder
   and rename the files. Add the folder to `plugins/CMakeLists.txt` (`add_subdirectory`).
   `resonator/` builds **one source twice** (Frings and Frings FX, switched by `RESONATOR_EFFECT`):
   for a plain effect, drop the second `lab_add_plugin` and the `RESONATOR_EFFECT` definitions
   and `#if`s, and keep one build.
2. In its `CMakeLists.txt`: `lab_add_plugin(<Name> VERSION 0.1.0 SOURCES ... LIBS <upstream lib>)`
   and `lab_add_param_export(<Name> SOURCES ExportParams.cpp SLUGS <slug>)`. Add the upstream
   sources to `upstream/CMakeLists.txt` if they are new. Both helpers turn on the warnings
   (`-Wall -Wextra`); any other new target of ours (a tool, a test) calls
   `lab_target_warnings(<target>)` (`cmake/LabWarnings.cmake`).
3. Write the engine shim: a `Role` enum, `setRole`, `reset`, note functions, `render`/`process`
   at the module's own rate (48 kHz for most). Use `engine/Controls.h` for smoothing and jacks, `engine/Modulation.h` for sources.
   If the module has two different outputs, follow "Two different outputs" above.
4. Write the table and `PluginInfo` in `*Params.h`. Knob order and names follow `docs/STANDARDS.md` §4
   "Knob order". Make **new random class IDs** and a new
   four-letter state magic; never reuse another plug-in's. The vendor name is
   `lab::params::kVendor` (`core/params/PluginInfo.h`), one for all plug-ins. Copy the
   `static_assert`s at the end of the template's `*Params.h`: the knob order (`kDisplayOrder`) must
   list every parameter ID exactly once (`lab::params::isValidDisplayOrder`), and the table must
   fit `lab::params::kMaxParams`. A wrong order fails the build (and, failing that, the export and
   `ParamEffect::initialize`).
5. In `*Plugin.cpp`, derive from `lab::vst::NotePlugin`, connect the hooks, and end the file
   with `LAB_VST3_FACTORY(myplugin::kInfo, myplugin::Plugin)`.
6. Build (`docs/BUILDING.md` §3). The first ctest run fails on the missing table: commit the new
   `tests/param_tables/<slug>.json` (from `out/maschine-plus/params/`). Then ctest passes.
7. Add the new plug-in's checks to `tests/plugin_checks.sh` (it names each plug-in's parameter
   IDs and cases). The bit-identity harness covers only the plug-ins of the 3051426 baseline:
   a new plug-in has nothing to compare against until the owner moves the baseline.
8. **Shipping:** `tools/package.sh` copies every `<build>/VST3/Release/*.vst3` into the repo's
   `dist/` for the SD card: nothing to edit for a new plug-in. Package from a **clean build**
   (a bundle left over in the build folder would be packaged too), then check `dist/`.
   `INSTALL.md` says how it goes on the Maschine+.
9. **The web playground**, so the page plays the same engine (detail: `web/README.md`, "Adding a
   plug-in"): add the slug to `SLUGS` in `web/tools/make_param_tables.py`; the engine folder to
   `ENGINE_INCLUDE_DIRS` and any new upstream sources to `MI_SOURCES` in `web/sources.sh`; the
   engine's functions (`<x>_new`, `_set`, `_note_on`, … like `pv_*` / `rr_*`) in
   `web/src/web_glue.cpp` (Beans: `web/src/web_beads.cpp`); `SLUG` and `NO_KNOB` entries in `site/engine-worklet.js`; and in
   `site/index.html`, the `TABLE`, `PL`, `ROWKEY` and `ROLEDEF` entries plus the knob
   explanations. Run `web/build.sh`, then the page checks (`docs/BUILDING.md` §8).
   A plug-in's page code can live in a file of its own, as `site/clowns.js` and `web/src/web_clowns.cpp` do: the
   page calls it through `LAB_PLUGINS`, and the top of `clowns.js` lists what an entry can bring.
10. Give the plug-in its rows in both `README.md` tables when its design starts, and keep them true
    (`docs/PROCESS.md`, "Keeping records").
11. Update `site/architecture.html` through its generator and bump `DESCRIBES`
    (`web/tools/site_pages/`), and add the `docs/LOG.md` entry.

## Checking a change

From the root of a fresh clone (Linux x86-64; needs git, cmake ≥ 3.25, ninja, python3 with numpy, node for
the web check):

```
git config user.name "Adam Trabold"; git config user.email adamtrabold@users.noreply.github.com   # commit as the owner
pip install ziglang==0.17.1 numpy          # the cross compiler (other zig versions give other binaries)
plugins/fetch_third_party.sh               # upstream code at pinned commits, into plugins/third_party/
cd plugins
```

Then, from `plugins/`:

```
cmake --preset maschine-plus-zig && cmake --build out/maschine-plus      # validator runs per plug-in: 47/0
(cd out/maschine-plus && ctest)                                           # unit tests + table check
tests/plugin_checks.sh out/maschine-plus                                  # end-to-end behaviour
tests/bitidentity_refactor.sh out/maschine-plus /home/claude/baseline-3051426
```

And the web side, from the repo root (node; Playwright for the page checks):

```
web/build.sh                                                              # site/mi.wasm + site/param-tables.js
node web/tools/bitidentity_web.js site/mi.wasm /home/claude/baseline-3051426 --worklet site/engine-worklet.js
python3 web/tools/fidelity.py                                             # web vs plug-ins (needs the build above)
```

`/home/claude/baseline-3051426` is where the sandbox keeps the baseline; if it's missing, make it
as `docs/BUILDING.md` "Capturing a baseline (CAPTURE=1)" says. `docs/BUILDING.md` is the full,
checked version of these steps (identity, working folders, page checks, packaging).

**Bit-identity** is how a refactor proves it changed nothing you can hear or see: the harness
renders 589 cases (Plates, Frings and Frings FX, 44.1/48/96 kHz, instrument and FX) with the
new build and compares every output file byte for byte with renders of the reference build
(commit 3051426), plus parameter tables, class IDs, display texts and saved states. A refactor
lands only with `RESULT: bit-identical to the baseline`. A change that is *meant* to change the
sound is a design decision for the owner, never part of a refactor.

## The web playground

The web build (`web/build.sh`) compiles the same engine code to `mi.wasm`; `web/sources.sh`
lists the folders it reads from `plugins/`. Since this layout, those are
`plugins/plugins/resonator`, `plugins/plugins/pvoice`, `plugins/plugins/beads`,
`plugins/plugins/clowns` and `plugins/core`. The web glue
uses `core/engine` pieces directly (`DryWetMix.h`, `Transport.h`, `RateAdapter.h`) rather than
copies.

The page and its worklet take every knob's name, range, default, list texts, page and engine
role from the exported tables: `web/build.sh` turns `tests/param_tables/`
into `site/param-tables.js`. So after a table change: rebuild, copy the new
`out/<preset>/params/*.json` over `tests/param_tables/` (the ctest says which), then `web/build.sh`.
See `web/README.md`, "The knob tables".

## Rules for whoever works here next (people and agents)

- The plug-in's spec (`CLAUDE.md` rule 2) decides what it does; this file decides how the code is put
  together. When you set a new rule or convention while working, add it here in the same commit.
- A refactor changes no sound, no display text, no ID, no saved state: prove it with
  `tests/bitidentity_refactor.sh` (all sections 100 %) before it lands.
  A spec change that appends rows passes it with those rows listed as appended at their defaults
  (`tests/appended_rows.py`); its renders, old saves' included, must still be byte-identical.
  Anything that would change what the owner hears or sees is a design decision: ask, don't do it.
- Small commits, each of which builds and passes the checks, so a regression is easy to find.
- Never edit `third_party/`. Files from NI's examples keep their copyright and get a dated
  "Modified" line saying what changed.
- No AI attribution anywhere (commits, comments, files); commit as the owner.
- Build output stays in `out/` (ignored by git); never commit it.
- A bug or mess you find outside your task: add it to `docs/BACKLOG.md` (Bugs with how to
  reproduce / Open tasks with why / Next up, with its source) rather than fixing it in passing.
- A change to code here, in `web/` or in the playable page updates `site/architecture.html`
  (through `web/tools/site_pages/gen.py`) and bumps `DESCRIBES` there in the same change, or logs
  it as open in `docs/BACKLOG.md`.
- One source per fact. If the page, a test or a tool needs something a plug-in already defines
  (a knob's name, range, default, list, page), read it from the exported table; don't type it
  again. If the table lacks it, add it to the export rather than copying it.
- A change to the page is proven like a refactor: `web/tools/page_dump.js` before and after
  (no diff), `web/tools/panel_shots.js` stills, no console errors, and Impeccable
  (the command is in `docs/BUILDING.md` §8) with no new finding.
- Edit `site/index.html` in place; never regenerate it or copy another version over it (that
  once wiped a dialog the owner had asked for).

## Conventions followed

- Modern CMake: one library per layer, linked by namespaced aliases (`lab::vst`), include paths
  and features attached to targets, no global flags beyond the toolchain's.
- C++20 (for `std::span`), no allocation on the audio thread, `-Wall -Wextra`
  clean in our code.
- VST3 as NI's SDK examples do it: `SingleComponentEffect`, a table-driven `ParamEffect`, the
  state format of `State.h`, three exported symbols per binary.
- Files taken from NI's examples keep their copyright line and say what was modified and when.
- Commits are small, each builds, and each passes the bit-identity harness.
