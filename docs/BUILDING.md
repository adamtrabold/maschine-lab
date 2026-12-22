# Building and checking: from a fresh clone to everything built

**Verified on** 2026-12-21: every block below run as written, from a fresh clone
(`git clone /home/claude/maschine-lab`, branch `fix/docs` at 11ae223), in the cloud sandbox (Linux
x86-64, 2 cores), with the identity set as §2 says. Times from that run: `fetch_third_party.sh`
16 s; native build 1 min 12 s; page-1 build 1 min 14 s; `plugin_checks.sh` 1 min 52 s; native
harness 10 s; `web/build.sh` 12 s; web harness 22 s; the baseline capture (§7) about 5 minutes;
§10 to the dry run. Re-run in full on `refactor/integrate` at **444413b** by the final delta review
(both builds, ctest, `plugin_checks.sh`, both harnesses, `web/build.sh`, `gen.py`, the page checks):
[`reviews/2026-12-21-final-delta.md`](reviews/2026-12-21-final-delta.md); later runs at the top of
[`LOG.md`](LOG.md).
`gen.py` runs and reproduces both pages byte for byte since 7b1ebd2. §10 run in full, real push
included, on 2026-12-21 (`docs/LOG.md`, "House rules adopted").

Related: [`STANDARDS.md`](STANDARDS.md) (the rules) · [`PROCESS.md`](PROCESS.md) (how work runs) ·
[`LOG.md`](LOG.md) (what changed) · [`BACKLOG.md`](BACKLOG.md) (known problems) ·
[`../plugins/STRUCTURE.md`](../plugins/STRUCTURE.md) (code layout) ·
[`../web/README.md`](../web/README.md) (web build detail) · [`../INSTALL.md`](../INSTALL.md)
(putting it on the Maschine+).

**Plain-language map.** The plug-ins are C++ compiled into Linux libraries (`.so`) inside
`.vst3` folders. A *cross compiler* (zig) builds them on this machine for the Maschine+'s older
Linux and CPU. *CMake* is the recipe book, *Ninja* the cook. *ctest* runs the unit tests. The web
playground uses the same C++ compiled to WebAssembly (`site/mi.wasm`), which the page loads like
a script. All commands are typed in a terminal; lines starting `#` are comments.

**How to run the blocks.** Every block starts with a `cd` to where it must run, using `REPO`, the
absolute path of your clone (set in §2). Agent shells don't keep variables between calls: set
`REPO=/absolute/path/to/maschine-lab` again at the top of every new shell. Run each block as
written; the `cd` matters (`tests/plugin_checks.sh` only works from `plugins/`; the web commands
use paths from the repo root).

**Agents working in parallel** ([`PROCESS.md`](PROCESS.md) "Parallel builders"): each agent has its
own worktree, its own build folders (they live inside the worktree), its own **port** for the page
checks (8765, 8766, 8767, …) and its own **temp folders** (`mktemp -d`, never a fixed `/tmp/pub`).

## 1. Prerequisites

| Tool | Version used | Why |
|---|---|---|
| Linux x86-64 | Ubuntu, glibc 2.39 | the build and the test host run here |
| git | 2.43 | clone, fetch upstream |
| cmake | 3.28 (needs ≥ 3.25) | the build recipe |
| ninja | 1.11 | runs the build |
| Python 3 | 3.13, with **numpy** | tests and tools |
| **zig 0.17.1**, as the Python package `ziglang` | exactly 0.17.1 | the cross compiler (other versions give other binaries; both builds stop on any other version) |
| Node | 22 | the web harness and page tests |
| valgrind, binutils (`objdump`), `file` | any | `plugin_checks.sh` §0 and §1 |
| Playwright + Chromium (Node) | 1.63 | only for the page checks (`smoke.js`, `page_dump.js`, `panel_shots.js`, `shots.js`) |

```sh
pip install ziglang==0.17.1 numpy
python3 -m ziglang version             # must print 0.17.1
# Page checks only. Install OUTSIDE the repo: never `npm i` inside it (that would add
# node_modules/, package.json and package-lock.json to the repo root).
npm i -g playwright@1.63 && npx playwright install chromium
export NODE_PATH=$(npm root -g)        # so require('playwright') finds the global install
```
In the cloud sandbox Playwright is already installed and `NODE_PATH` already set; skip those two
lines there.

## 2. Clone, set the commit identity, fetch upstream

```sh
git clone https://github.com/adamtrabold/maschine-lab maschine-lab
cd maschine-lab
REPO=$PWD                              # the clone's absolute path; set it again in every new shell
# Commit as the owner (CLAUDE.md rule 4). A clone doesn't carry the repo's config, and the
# sandbox's global identity is not the owner's: set it in every clone and worktree.
git config user.name "Adam Trabold"
git config user.email adamtrabold@users.noreply.github.com
plugins/fetch_third_party.sh           # "third_party ready", about 10 s
```

**Which branch.** The current work is `main` (the refactor landed on 2026-12-21). To build another
branch, `git checkout <branch>` after cloning. A branch that was never pushed exists only
in the repo it was made in: a clone **from GitHub** has only what was pushed (today, `main`). In
the sandbox, clone the local repo instead, and clone the repo itself, not a worktree folder:
`git clone /home/claude/maschine-lab maschine-lab` (then `git checkout <branch>`). Cloning a
worktree folder (`/home/claude/wt/<name>`) may print `error: Could not read …` or `fatal: Failed
to traverse parents …`, because the sandbox repo is shallow (Known gaps 1); clone the repo itself.

`fetch_third_party.sh` clones Mutable's eurorack (+ stmlib), the Parasites firmware, Steinberg's VST3 SDK, SpeexDSP and
NI's Maschine+ SDK examples at pinned commits into `plugins/third_party/` (git-ignored, never
edited). Alternative in the sandbox: copy `plugins/third_party` from another worktree.

Before any push, check who the commits are by:
```sh
cd "$REPO"
git log -1 --format='%an <%ae>'        # must print: Adam Trabold <adamtrabold@users.noreply.github.com>
```

## 3. Native build (the seven plug-ins)

```sh
cd "$REPO/plugins"
cmake --preset maschine-plus-zig && cmake --build out/maschine-plus
```
The **Steinberg validator** runs on each plug-in as part of the build: `Result: 47 tests passed,
0 tests failed` seven times (Plates, Frings, Frings FX, Beans, Beans FX, Clowns, Clowns FX). Lines like `getParamValueByString …
doesn't return the original` are *Info*, not failures. The build also compiles
`core_layer_check`: every header of `core/dsp`, `core/params` and `core/engine` on its own without
the VST3 SDK, so a VST3 include in those layers fails the build (STANDARDS §5).

Output: `plugins/out/maschine-plus/VST3/Release/{Plates,Frings,FringsFX,Beans,BeansFX,Clowns,ClownsFX}.vst3`, tools in
`out/maschine-plus/bin/Release/` (`vst3render`, `mi_render`, `clouds_render`, `parasites_render`, `validator`), exported tables in
`out/maschine-plus/params/*.json`.

(`--preset maschine-plus` is the same build with NI's own SDK toolchain; it needs NI's SDK, which
couldn't be downloaded from the sandbox. Not run.)

## 4. Page-1 fallback build

The build used if the Maschine+ only shows the first page of 8 knobs (adds a Patch knob):

```sh
cd "$REPO/plugins"
cmake --preset maschine-plus-zig -B out/page1 -DLAB_PAGE1_PATCH=ON && cmake --build out/page1
```
Validator 47/0 × 7 again.

## 5. Unit tests (ctest)

```sh
cd "$REPO/plugins"
(cd out/maschine-plus && ctest)        # 8/8 passed
(cd out/page1 && ctest)                # 8/8 passed
```
The eight: `Plates_param_tables`, `Frings_param_tables`, `Beans_param_tables`, `Clowns_param_tables` (exported tables vs the
committed copies in `tests/param_tables/`, and `tests/param_tables/page1/` for the page-1 build), `common_tests`,
`mi_tests`, `beads_tests` (its quick version; 12 to 45 s), `clowns_tests`. If a table changes on purpose, copy the new JSON over the committed one in the same
commit.

## 6. End-to-end checks

```sh
cd "$REPO/plugins"
tests/plugin_checks.sh out/maschine-plus out/page1   # ends "ALL PLUG-IN CHECKS PASSED"
```
Arguments: the build folder (default `out/maschine-plus`) and the page-1 build folder (or
`LAB_PAGE1_BUILD`). A page-1 folder that is named but missing fails the run; with none named it
checks `out/page1` if built and otherwise prints `SKIPPED` for that section.
Covers: DSP state under a perturbed heap and valgrind; the binary checks (`tools/check_so.sh`:
glibc ≤ 2.35, no AVX/BMI, NEEDED libraries, three exports); the validator; and behaviour sections
(engines, modes, voices, jacks, Random Mod with a fixed seed, Clip, NaN recovery, the page-1
build; section 20: spec v1.7's Out > Aux / Odd > Even and Spread away from their defaults,
`tests/outputs_check.py`; section 21: Beans; section 22: Clowns). Deterministic: two runs give the same log.
Section 21 is Beans and Beans FX: every sample against upstream (`tests/beads_reference.py`), then
`tests/beads_tests.cpp` in full (`beads_tests Beans.vst3 BeansFX.vst3 [quick|sweep] [number]` runs one group).
`beads_tests … 26` is the rule that a frozen sound always comes back; run it with `sweep` (steps of 1 % of Density, about half
an hour) after any change to what Freeze saves or loads.

Section 22 is Clowns and Clowns FX: every sample against the unmodified firmwares (`tests/clowns_fidelity.py`), then
`tests/clowns_checks.py`: what Freeze holds through save and load, damaged states, jacks, drones, extremes.

Beans under the address, undefined-behaviour and thread checkers (needs g++; about 5 minutes):
```sh
tests/beads_sanitizers.sh quick        # "no report" three times
```
`out/maschine-plus/bin/Release/beads_guards 300` shows the crashes of upstream's delay mode, and that the
guard stops them (about 4 minutes).

## 7. Bit-identity harnesses (the refactor gate)

**What the baseline is.** Renders, parameter tables, class IDs, display texts and saved states of
the build of commit **3051426** (the "Add HANDOFF.md" commit, before any refactor). In the sandbox
it lives at `/home/claude/baseline-3051426/` (outside the repo; its `README.md` explains every
folder). If that folder doesn't exist, make it first:
[Capturing a baseline](#capturing-a-baseline-capture1) below. A refactor lands only if both
harnesses print `RESULT: bit-identical to the baseline`.

Native (needs both builds from §3 and §4):
```sh
cd "$REPO/plugins"
tests/bitidentity_refactor.sh out/maschine-plus /home/claude/baseline-3051426 out/page1
```
Tables + moduleinfo 12/12, renders 620/620 (614 identical, 6 as listed below), states 18/18 (every saved state loads with identical
values, re-saves the same bytes, renders identically), the new build's own `vst3render` 62/62.
`JOBS=n` renders n cases at a time (default 2).

Since spec v1.7 (2026-12-21) the tables and saves have rows the baseline doesn't (Spread, Odd >
Even). The harness accepts them only as rows appended after the baseline's, each at its default
(`tests/appended_rows.py`), and lists every one (`… identical but for rows appended: 53=0.5`).
Renders are compared byte for byte except those listed with their reason in
`tests/bitidentity_expected.txt` (v1.7's level matching changes six Plates cases and four saved
states with Out > Aux at 60 %, which the owner accepted: "Yes, louder is fine"; both harnesses read the list, and a listed render that comes out
identical fails). Today it ends `RESULT: bit-identical to the baseline except as listed above: 36
files with appended rows at their defaults, 10 renders differing as tests/bitidentity_expected.txt
allows`; the web harness: 595 identical, 6 differing as expected.

Web (needs only Node and the `site/mi.wasm` you're checking; rebuild it first with §8 if you
changed engine code):
```sh
cd "$REPO"
node web/tools/bitidentity_web.js site/mi.wasm /home/claude/baseline-3051426 --worklet site/engine-worklet.js
```
595 identical, 6 differing as `plugins/tests/bitidentity_expected.txt` allows. (The `mi.wasm` bytes differ from 3051426's since the core refactor; the sound
doesn't.) `KEEP=dir` keeps differing WAVs for listening.

### Capturing a baseline (`CAPTURE=1`)

Only needed if the baseline folder is missing (a new sandbox) or the owner moves the reference
point. Capture refuses to overwrite an existing corpus. The harness scripts come from the current
tree; the build being captured is 3051426's. Commit 3051426 must be in your repo's history: a
GitHub clone and a clone of `/home/claude/maschine-lab` have it (a clone of a worktree folder may
not: Known gaps 1).

```sh
cd "$REPO"
OLD=$(mktemp -d)/base3051426           # where 3051426 gets built
NEW=/home/claude/baseline-3051426      # the new baseline folder (must not exist yet)
# 1. Build commit 3051426 in its own worktree, both builds
git worktree add --detach $OLD 3051426
(cd $OLD && plugins/fetch_third_party.sh && cd plugins &&
 cmake --preset maschine-plus-zig && cmake --build out/maschine-plus &&
 cmake --preset maschine-plus-zig -B out/page1 -DLAB_PAGE1_PATCH=ON && cmake --build out/page1)

# 2. Native corpus (renders, tables, states, inputs, and 3051426's vst3render as the fixed host)
(cd plugins && CAPTURE=1 tests/bitidentity_refactor.sh $OLD/plugins/out/maschine-plus $NEW $OLD/plugins/out/page1)

# 3. Web corpus, from 3051426's committed wasm and worklet
W=$(mktemp -d)
git show 3051426:site/mi.wasm > $W/mi.wasm
git show 3051426:site/engine-worklet.js > $W/engine-worklet.js
CAPTURE=1 node web/tools/bitidentity_web.js $W/mi.wasm $NEW --worklet $W/engine-worklet.js

# 4. Compare as above. Then remove the 3051426 worktree:
git worktree remove --force $OLD
```
Last run 2026-12-21 (scratch folders): the 3051426 build took 2 min 36 s, validator 47/0 × 6,
its `.so` hashes match 3051426's `dist/` (`dcef9839…`, `265dfd8b…`, `f57b509b…`); native capture
13 s, web capture 22 s; both recaptured corpora byte-identical to
`/home/claude/baseline-3051426/corpus/` (`diff -rq`: no output).

## 8. Web build (`site/mi.wasm`, `site/param-tables.js`)

Needs the plug-ins' exported tables, which are committed (`plugins/tests/param_tables/`), and the
upstream code (§2). No native build needed for the build itself.

```sh
cd "$REPO"
web/build.sh
git status --short site web            # no output = rebuilt byte for byte
```
Writes `site/mi.wasm` (the committed one: sha256 `ced5dd53dd53…` with all seven) and **`site/param-tables.js`**
(generated by `web/tools/make_param_tables.py` from `plugins/tests/param_tables/`, default and
`page1/`; never edit it by hand). It also regenerates `web/gen/` (no change). To change a knob:
edit the plug-in's `*Params.h`, rebuild the plug-ins, copy the new `out/<preset>/params/*.json`
over `plugins/tests/param_tables/` (ctest says which), then `web/build.sh`. Detail:
[`web/README.md`](../web/README.md), "The knob tables".

`web/build.sh --prof` builds `web/out/mi-prof.wasm` with function names, for profiling.

### Web vs plug-ins

Needs the native build of §3 (`plugins/out/maschine-plus`, or `LAB_BUILD=<dir>`):
```sh
cd "$REPO"
python3 web/tools/fidelity.py          # "rendered 44 cases" and a table
```
Renders 44 cases through the page's worklet code in Node (`web/tools/render_cases.js`) and through
the plug-ins, and prints per-case differences: 48 kHz Plates and several Frings / Frings FX cases
exact, the rest more than 120 dB below the peak (wasm vs glibc maths in the resampler and LFOs).

Clowns and Clowns FX have their own, because their input noise is random (it fixes the seed on both sides):
```sh
python3 web/tools/clowns_fidelity.py   # "28 of 28 cases identical"
node web/tools/clowns_level.js         # the page's level control: all "ok"
```
`node web/tools/clowns_loudness.js [url]` measures what reaches the speakers in every mode, in Chromium.

### The architecture and principles pages (generated)

`site/architecture.html` and `site/principles.html` are generated from the repo; edit them through
the generator, never by hand. Needs python3 and git only (no build), and the commit named by
`DESCRIBES` in `gen.py` in your repo's history:
```sh
cd "$REPO"
python3 web/tools/site_pages/gen.py
git status --short site                # no output = the pages match the code
```
The run stops if any file:line anchor is missing, if the code map's arrows don't match the
includes, or if code under `plugins/`, `web/` or the playable page changed since the commit the
pages describe (`DESCRIBES`; notes and docs, `*.md`, don't count). So **a change to that code
updates the pages and `DESCRIBES` in the same change**, or logs the update as open in
[`BACKLOG.md`](BACKLOG.md) ([`STANDARDS.md`](STANDARDS.md) §6). Lines `note (text may be tight): …`
are warnings to look at, not failures. Detail:
[`web/tools/site_pages/README.md`](../web/tools/site_pages/README.md). Then the page checks below.

### Page checks (a page change is proven like a refactor)

Serve the page on your own port, write everything under `web/out/` (git-ignored), and stop the
server at the end:
```sh
cd "$REPO"
PORT=8765                              # parallel agents: each its own (8766, 8767, …)
OUT=web/out/page-check                 # git-ignored; parallel agents: each its own folder
mkdir -p $OUT
python3 -m http.server $PORT -d site >/dev/null 2>&1 & SERVER=$!
sleep 1
node web/tools/page_dump.js http://localhost:$PORT/index.html > $OUT/after.txt
node web/tools/panel_shots.js $OUT/shots http://localhost:$PORT/index.html
URL=http://localhost:$PORT/index.html node web/tools/smoke.js
IMP=$(sed -n 's/^Detector (npm): impeccable@//p' .claude/skills/impeccable/VENDOR.txt)
npx -y impeccable@$IMP detect --json site/index.html > $OUT/impeccable.json
python3 -c "import json,sys; print(len(json.load(open(sys.argv[1]))), 'findings')" $OUT/impeccable.json
kill $SERVER
```
`page_dump.js` writes everything the knob panel shows as text (13,807 lines today);
`panel_shots.js` makes 58 stills (every plug-in, pages 1–2, fallback off/on, 1440 and 390 px);
`smoke.js` loads the page at phone and desktop width, plays pads and prints `errors: none` (its
own screenshots go to `web/out/shots/`, shared by everyone using that worktree). The Impeccable
detector's version comes from `.claude/skills/impeccable/VENDOR.txt` ([`STANDARDS.md`](STANDARDS.md)
§6); it exits non-zero when it has findings, so compare the count (22 on `index.html` today) with
the count before your change, not the exit code.

For a page change: run `page_dump.js` and `panel_shots.js` on the page **before** the change too
(a worktree of the old commit, served on another port), then `diff` the dumps and compare the
stills. `smoke.js` also reports `phone scroll [ 393, 390 ]` today (Known gaps 3).
Also available: `render.js` (one case to a WAV), `shots.js` (deck and diagrams), `probe.js`,
`samples_test.js`.

## 9. Package to `dist/`

```sh
cd "$REPO"
plugins/tools/package.sh               # needs a clean §3 build
git status --short dist                # only dist/plates-frings-wip.tar.gz shows
```
Copies every bundle in `plugins/out/maschine-plus/VST3/Release/` (no names in the script) into
the repo's `dist/VST/`, so package from a **clean build**: a bundle left over there (an old or
renamed plug-in) would be packaged too. It puts the
licence texts inside each bundle, and writes `dist/plates-frings-wip.tar.gz` (the file the owner
copies to the SD card). From an unchanged tree `dist/VST/` comes out identical to the committed
one; only the `.tar.gz` bytes differ (gzip and file times). If you weren't repackaging on purpose,
undo it with `git checkout dist/`.

## 10. Publish the site (`gh-pages`)

The page is served from the `gh-pages` branch at https://adamtrabold.github.io/maschine-lab/.
Agents publish without asking once the work has landed on `main` ([`PROCESS.md`](PROCESS.md)
"Landing and publishing"). Publish a fresh copy of `site/` as a one-commit branch, **without the
agents' notes**: `site/` has no Markdown pages, so every `.md` file in it (`site/NOTES.md` today)
is internal and stays off the site (owner, 2026-12-21: "Keep them off"). First a **dry run**:

```sh
cd "$REPO"
PUB=$(mktemp -d)                       # a new empty folder (parallel agents never share one)
cp -r site/. "$PUB"/ && cd "$PUB"
find . -name '*.md' -delete            # agents' notes (NOTES.md) are never published
touch .nojekyll                        # keep it: GitHub Pages must serve the files as they are
python3 "$REPO/web/tools/stamp_assets.py" "$PUB"   # versioned addresses, so no browser mixes old and new files
git init -q -b gh-pages
git config user.name "Adam Trabold"    # a new repo has no identity of its own: set the owner's
git config user.email adamtrabold@users.noreply.github.com
git add -A && git commit -qm "Publish site: <what changed>"
git log -1 --format='%an <%ae>'        # must print: Adam Trabold <adamtrabold@users.noreply.github.com>
git ls-tree -r --name-only HEAD | grep '\.md$' && echo "STOP: notes in the publish"   # must print nothing
git remote add origin https://github.com/adamtrabold/maschine-lab
git -c push.negotiate=true push --dry-run -f origin gh-pages
```
The dry run prints `+ <old>...<new> gh-pages -> gh-pages (forced update)`. It may also print
`fatal: expected 'acknowledgments', received 'packfile'` and `warning: push negotiation failed;
proceeding anyway with push`: harmless (exit 0).

Then, from the same `$PUB` folder, the real push (forced: `gh-pages` is always one fresh commit;
never force-push `main`):

```sh
git -c push.negotiate=true push -f origin gh-pages
git ls-remote origin gh-pages          # the new commit's hash
```

In the sandbox, `github.io` can't be opened from the shell, so check the live page from a browser.

## 11. Install on the Maschine+

[`INSTALL.md`](../INSTALL.md): OS 2.4, the one-time unlock, copying the `.vst3` folders to
`Native Instruments/VST/` on the SD card, Custom VSTs on, RESCAN, LIST, and the ten-minute test.
What works on a Maschine+ so far: the status table in `README.md`.

## Everything in one go

After §1 and §2 (tools, clone, identity, `fetch_third_party.sh`), with the baseline in place (§7):
```sh
cd "$REPO/plugins"
cmake --preset maschine-plus-zig && cmake --build out/maschine-plus
cmake --preset maschine-plus-zig -B out/page1 -DLAB_PAGE1_PATCH=ON && cmake --build out/page1
(cd out/maschine-plus && ctest) && (cd out/page1 && ctest)
tests/plugin_checks.sh out/maschine-plus out/page1
tests/bitidentity_refactor.sh out/maschine-plus /home/claude/baseline-3051426 out/page1
cd "$REPO"
web/build.sh && git status --short site web
node web/tools/bitidentity_web.js site/mi.wasm /home/claude/baseline-3051426 --worklet site/engine-worklet.js
python3 web/tools/fidelity.py
python3 web/tools/site_pages/gen.py && git status --short site
# then the page-checks block of §8 (own port, web/out/, kill the server at the end)
plugins/tools/package.sh && git checkout dist/   # leave out the checkout when repackaging on purpose
```

## Known gaps

Open on this tree; each is also in [`BACKLOG.md`](BACKLOG.md).

1. **The baseline lives outside the repo** (`/home/claude/baseline-3051426`, 1.2 GB; the two
   corpora are 346 MB + 329 MB). A new sandbox has to recapture it (§7, about 5 minutes). The
   sandbox repo is shallow (history starts at 3051426). A clone of `/home/claude/maschine-lab`
   is fine (shallow too, but has 3051426, enough to build and recapture). A clone of a **worktree
   folder** (`/home/claude/wt/<name>`) may print `error: Could not read …` or `fatal: Failed to
   traverse parents …`; clone the repo itself instead. A clone from
   GitHub has the full history back to 2366d2e.
2. **NI's SDK preset** (`--preset maschine-plus`) never built: NI's download host is blocked from
   the sandbox.
3. **Page scrolls sideways on phones** by 3 px (`smoke.js`: `phone scroll [ 393, 390 ]`).
   Pre-existing; an exception to [`STANDARDS.md`](STANDARDS.md) §6 until fixed.
4. **`plugin_checks.sh` types ~300 parameter IDs by hand** instead of reading the tables (ctest
   already fails if an ID moves).
