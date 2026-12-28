# Building, checking and publishing

This takes you from a fresh clone to plug-ins that are built, checked and packaged, and a website that's published. To put them on the Maschine+, go to [INSTALL.md](../INSTALL.md).

The plug-ins are written in C++. A **cross compiler** (zig) turns that code into files the Maschine+ can run: older Linux, a modest Intel processor. **CMake** and **Ninja** run the build, and **ctest** runs the unit tests. The website plays the same C++ code, compiled to **WebAssembly** (`site/mi.wasm`), which the page loads like a script.

**Contents**

- [1. What you need](#1-what-you-need)
- [2. Clone and set up](#2-clone-and-set-up)
- [3. Build the plug-ins](#3-build-the-plug-ins)
- [4. (removed)](#4-removed)
- [5. Unit tests](#5-unit-tests)
- [6. Full plug-in checks](#6-full-plug-in-checks)
- [7. Prove the sound didn't change](#7-prove-the-sound-didnt-change)
- [8. Build and check the website](#8-build-and-check-the-website)
- [9. Package the plug-ins](#9-package-the-plug-ins)
- [10. Publish the website](#10-publish-the-website)
- [11. Install on the Maschine+](#11-install-on-the-maschine)
- [Everything in one go](#everything-in-one-go)
- [Known gaps](#known-gaps)

**Running the commands.** Every block starts by moving to the right folder, using `REPO`, the full path of your clone. An agent's shell forgets variables between calls, so set `REPO=/absolute/path/to/maschine-lab` again at the top of each new one. Lines starting with `#` are comments.

**Working in parallel.** Each agent needs its own worktree, build folders (they live inside the worktree), port for the page checks (8765, 8766, 8767 and so on) and temporary folders (`mktemp -d`).

## 1. What you need

| Tool | Version | Used for |
|---|---|---|
| Linux, x86-64 | Ubuntu, glibc 2.39 | building and testing |
| git | 2.43 | cloning |
| cmake | 3.28 (3.25 or newer) | the build |
| ninja | 1.11 | the build |
| Python 3 with numpy | 3.13 | tests and tools |
| zig, as the Python package `ziglang` | exactly 0.17.1 | the cross compiler |
| Node | 22 | web checks |
| valgrind, binutils (`objdump`), `file` | any | the full plug-in checks |
| Playwright with Chromium | 1.63 | page checks only |
| g++ | any | the Beans memory checks in § 6 only |

The build stops on any other zig version, because another version produces different files.

```sh
pip install ziglang==0.17.1 numpy
python3 -m ziglang version             # must print 0.17.1
# For the page checks only. The cloud sandbox already has these.
# Never run `npm i` inside the repo: it would add node_modules/ and package files to it.
npm i -g playwright@1.63 && npx playwright install chromium
export NODE_PATH=$(npm root -g)        # lets the page checks find Playwright
```

## 2. Clone and set up

Commits must be in Adam's name. A clone doesn't carry that setting, so set it in every clone.

```sh
git clone https://github.com/adamtrabold/maschine-lab maschine-lab
cd maschine-lab
REPO=$PWD                              # set this again in every new shell
git config user.name "Adam Trabold"
git config user.email adamtrabold@users.noreply.github.com
plugins/fetch_third_party.sh           # ends "third_party ready"
```

`fetch_third_party.sh` downloads the outside code at fixed versions into `plugins/third_party/`: Mutable Instruments, Parasites, Steinberg's VST3 SDK, SpeexDSP and NI's Maschine+ examples. Git ignores that folder. Never edit what's in it.

Current work is on `main`. A branch that was never pushed exists only in the clone where it was made, so clone that one to get it.

Before any push, check the name on the commit:

```sh
cd "$REPO"
git log -1 --format='%an <%ae>'        # must print: Adam Trabold <adamtrabold@users.noreply.github.com>
```

## 3. Build the plug-ins

```sh
cd "$REPO/plugins"
cmake --preset maschine-plus-zig && cmake --build out/maschine-plus
```

The build runs Steinberg's validator on each plug-in. Expect `Result: 47 tests passed, 0 tests failed` seven times. Lines such as `getParamValueByString … doesn't return the original` are information, not failures.

It also checks that the shared code in `core/dsp`, `core/params` and `core/engine` compiles without the VST3 SDK, and fails if it doesn't.

| What it makes | Where, inside `plugins/out/maschine-plus/` |
|---|---|
| The seven plug-ins | `VST3/Release/`: `Plates.vst3`, `Frings.vst3`, `FringsFX.vst3`, `Beans.vst3`, `BeansFX.vst3`, `Clowns.vst3`, `ClownsFX.vst3` |
| Test tools | `bin/Release/`: `vst3render`, `mi_render`, `clouds_render`, `parasites_render`, `validator` |
| Knob tables | `params/*.json` |

A second preset, `maschine-plus`, does the same build with NI's own SDK. It has never been run, because the SDK can't be downloaded from the sandbox.

If you add a header to `upstream/beads_shim/`, do a clean build. Ninja doesn't notice it.

## 4. (removed)

The page-1 fallback build is gone: the Maschine+ shows every knob page.

## 5. Unit tests

```sh
cd "$REPO/plugins"
(cd out/maschine-plus && ctest)        # 8 of 8 pass
```

The eight are `Plates_param_tables`, `Frings_param_tables`, `Beans_param_tables`, `Clowns_param_tables`, `common_tests`, `mi_tests`, `beads_tests` (its quick version) and `clowns_tests`.

The four `param_tables` tests compare the knob tables with the saved copies in `plugins/tests/param_tables/`. If you changed a knob on purpose, copy the new JSON over the saved one in the same commit.

## 6. Full plug-in checks

```sh
cd "$REPO/plugins"
tests/plugin_checks.sh out/maschine-plus   # ends "ALL PLUG-IN CHECKS PASSED"
```

This takes about 12 minutes. It checks:

- memory use, under valgrind and with memory deliberately filled with junk
- that the files will load on the Maschine+ (`tools/check_so.sh`: glibc 2.35 or older, no AVX or BMI instructions, the right libraries and exports)
- the validator again
- how the plug-ins behave: engines, modes, voices, jacks, Random Mod, Clip, recovery from bad numbers
- the two-output knobs away from their defaults (section 20)
- Beans and Beans FX (section 21) and Clowns and Clowns FX (section 22): every sample against the original code, and what Freeze keeps through save and load

Two runs give the same log.

**After changing what Freeze saves or loads in Beans,** run this too. It checks that a frozen sound always comes back, in steps of 1 % of Density. It takes about half an hour.

```sh
cd "$REPO/plugins"
B=out/maschine-plus
$B/bin/Release/beads_tests $B/VST3/Release/Beans.vst3 $B/VST3/Release/BeansFX.vst3 sweep 26
```

**Two more checks for Beans,** about 5 and 4 minutes:

```sh
cd "$REPO/plugins"
tests/beads_sanitizers.sh quick                      # memory and thread errors: "no report" three times
out/maschine-plus/bin/Release/beads_guards 300       # the original's delay mode crashes; our guard stops it
```

## 7. Prove the sound didn't change

After reorganising code, prove that sound, knobs and saved projects are exactly as before. Two scripts compare the build with a **baseline**: recordings, knob tables and saved states from commit `3051426`, made before the code was first reorganised.

The baseline is 1.2 GB and lives outside the repo, at `/home/claude/baseline-3051426/`. A new sandbox doesn't have it. If it's missing, [make it first](#making-the-baseline).

**Plug-ins** (build them first, § 3):

```sh
cd "$REPO/plugins"
tests/bitidentity_refactor.sh out/maschine-plus /home/claude/baseline-3051426
```

| Compared | Expected |
|---|---|
| Tables and module info | 6 of 6 |
| Recordings | 589 of 589: 583 identical, 6 different as listed |
| Saved states | 12 of 12 |
| The new build's own `vst3render` | 59 of 59 |

It ends with `RESULT: bit-identical to the baseline except as listed above`. Set `JOBS=n` to run several at once (the default is 2).

**Website** (needs Node and an up-to-date `site/mi.wasm`, § 8):

```sh
cd "$REPO"
node web/tools/bitidentity_web.js site/mi.wasm /home/claude/baseline-3051426 --worklet site/engine-worklet.js
```

Expect 557 identical and 6 different as listed. Set `KEEP=dir` to keep the recordings that differ, so you can listen to them.

**Differences the scripts accept:**

- Knobs added since the baseline, as long as they come after the old ones and sit at their defaults.
- The recordings listed in `plugins/tests/bitidentity_expected.txt`, each with its reason. They come from Plates' level matching, which Adam accepted. A listed recording that comes out identical counts as a failure.

### Making the baseline

It takes about 5 minutes, and won't overwrite an existing baseline. Commit `3051426` must be in your clone's history, as it is in a clone from GitHub.

```sh
cd "$REPO"
OLD=$(mktemp -d)/base3051426           # where the old commit gets built
NEW=/home/claude/baseline-3051426      # the new baseline (must not exist yet)
# 1. Build the old commit in its own worktree
git worktree add --detach $OLD 3051426
(cd $OLD && plugins/fetch_third_party.sh && cd plugins &&
 cmake --preset maschine-plus-zig && cmake --build out/maschine-plus)

# 2. Record the plug-ins
(cd plugins && CAPTURE=1 tests/bitidentity_refactor.sh $OLD/plugins/out/maschine-plus $NEW)

# 3. Record the website, from the old commit's own files
W=$(mktemp -d)
git show 3051426:site/mi.wasm > $W/mi.wasm
git show 3051426:site/engine-worklet.js > $W/engine-worklet.js
CAPTURE=1 node web/tools/bitidentity_web.js $W/mi.wasm $NEW --worklet $W/engine-worklet.js

# 4. Run the two comparisons above, then remove the worktree
git worktree remove --force $OLD
```

## 8. Build and check the website

```sh
cd "$REPO"
web/build.sh
git status --short site web            # prints nothing if you changed nothing
```

This needs the downloaded code from § 2, not the plug-in build. It writes three things, none of which you edit by hand: `site/mi.wasm`, `site/param-tables.js` and `web/gen/`.

**To change a knob:** edit the plug-in's `*Params.h`, rebuild the plug-ins, copy the new `plugins/out/maschine-plus/params/*.json` over `plugins/tests/param_tables/`, then run `web/build.sh`. How the web build fits together is in [STRUCTURE.md](STRUCTURE.md).

`web/build.sh --prof` makes `web/out/mi-prof.wasm`, which keeps function names for speed profiling.

### Does the website sound like the plug-ins?

These need the plug-ins built (§ 3), or `LAB_BUILD=<dir>` pointing at a build.

```sh
cd "$REPO"
python3 web/tools/fidelity.py          # "rendered 44 cases", then a table of differences
python3 web/tools/clowns_fidelity.py   # "28 of 28 cases identical"
node web/tools/clowns_level.js         # Clowns' volume control on the page: all "ok"
```

Read the `fidelity.py` table yourself, because the script never fails. Many cases are exact, and most of the rest differ by less than −120 dB below the peak. The largest known difference is −96 dB, in "Beans even grains, LFO > Wave, Freeze clock 2 Hz".

`node web/tools/clowns_loudness.js [url]` measures how loud each Clowns mode reaches the speakers, in Chromium.

### The architecture and principles pages

A script writes `site/architecture.html` and `site/principles.html`. Change them through the files in `web/tools/site_pages/`, never directly.

```sh
cd "$REPO"
python3 web/tools/site_pages/gen.py
git status --short site                # prints nothing if the pages match the code
```

The script stops if a line of code or text it points to is missing, or if the code changed since the commit named in `DESCRIBES` in `gen.py`. Changes to `.md` files don't count. So when you change code in `plugins/`, `web/` or the playable page, update these pages and `DESCRIBES` in the same change, or add it to the [backlog](BACKLOG.md).

`note (text may be tight): …` is a warning to look at that spot, not a failure.

### Page checks

```sh
cd "$REPO"
PORT=8765                              # your own port
OUT=web/out/page-check                 # your own folder; git ignores web/out/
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

| Check | What it does | Expected |
|---|---|---|
| `page_dump.js` | Writes everything the knob panel says as text | 12,504 lines |
| `panel_shots.js` | Takes screenshots of every plug-in, phone and desktop | nothing unexpected |
| `smoke.js` | Loads the page, plays pads, saves screenshots to `web/out/shots/` | `errors: none`, and `phone scroll [ 393, 390 ]`, a known bug |
| Impeccable | Looks for design problems | 22 findings |

Impeccable reports failure whenever it finds anything, so compare the count with the count before your change.

**When you change the page,** run `page_dump.js` and `panel_shots.js` on the old page too, from a worktree on another port. Then compare the text with `diff`, and the screenshots by eye.

`tap_switches.js` checks that on/off knobs switch with one tap. Also in `web/tools/`: `render.js` (one sound to a WAV file), `shots.js` (screenshots of the panel and diagrams), `probe.js` and `samples_test.js`.

## 9. Package the plug-ins

Start from a clean build. The script packages every plug-in in the build folder, including old or renamed ones left there.

```sh
cd "$REPO"
plugins/tools/package.sh
git status --short dist                # only dist/plates-frings-wip.tar.gz, if nothing changed
```

This replaces the whole `dist/` folder. It copies the plug-ins to `dist/VST/`, puts the licence texts inside each one, and makes `dist/plates-frings-wip.tar.gz`, the file for the SD card. All seven are in it, despite its name.

The archive's bytes change every time, even when the plug-ins don't. If you were only testing the script, undo it with `git checkout dist/`.

## 10. Publish the website

The site is at https://adamtrabold.github.io/maschine-lab/, served from the `gh-pages` branch. Agents publish without asking once the work is on `main`. Each publish replaces the branch with one fresh commit.

Notes for agents never go on the site, so the block removes any `.md` file. It also gives the page's files versioned addresses, so a browser never mixes old and new ones. It ends with a dry run:

```sh
cd "$REPO"
PUB=$(mktemp -d)                       # a new, empty folder
cp -r site/. "$PUB"/ && cd "$PUB"
find . -name '*.md' -delete
touch .nojekyll                        # GitHub must serve the files as they are
python3 "$REPO/web/tools/stamp_assets.py" "$PUB"   # only ever on this copy, not on site/
git init -q -b gh-pages
git config user.name "Adam Trabold"
git config user.email adamtrabold@users.noreply.github.com
git add -A && git commit -qm "Publish site: <what changed>"
git log -1 --format='%an <%ae>'        # must print: Adam Trabold <adamtrabold@users.noreply.github.com>
git ls-tree -r --name-only HEAD | grep '\.md$' && echo "STOP: notes in the publish"   # must print nothing
git remote add origin https://github.com/adamtrabold/maschine-lab
git -c push.negotiate=true push --dry-run -f origin gh-pages
```

The dry run prints `+ <old>...<new> gh-pages -> gh-pages (forced update)`. It may also print `fatal: expected 'acknowledgments', received 'packfile'` and `warning: push negotiation failed; proceeding anyway with push`. Both are harmless.

Then publish, from the same folder. Force-push only `gh-pages`, never `main`.

```sh
git -c push.negotiate=true push -f origin gh-pages
git ls-remote origin gh-pages          # shows the new commit
```

The sandbox's shell can't open `github.io`, so check the live page in a browser.

## 11. Install on the Maschine+

Follow [INSTALL.md](../INSTALL.md). What works on the device so far is in the [README](../README.md).

## Everything in one go

After § 1 and § 2, with the baseline in place (§ 7):

```sh
cd "$REPO/plugins"
cmake --preset maschine-plus-zig && cmake --build out/maschine-plus
(cd out/maschine-plus && ctest)
tests/plugin_checks.sh out/maschine-plus
tests/bitidentity_refactor.sh out/maschine-plus /home/claude/baseline-3051426
cd "$REPO"
web/build.sh && git status --short site web
node web/tools/bitidentity_web.js site/mi.wasm /home/claude/baseline-3051426 --worklet site/engine-worklet.js
python3 web/tools/fidelity.py
python3 web/tools/clowns_fidelity.py
python3 web/tools/site_pages/gen.py && git status --short site
# then the page checks in § 8
plugins/tools/package.sh && git checkout dist/   # leave out the checkout when you're repackaging on purpose
```

## Known gaps

The [backlog](BACKLOG.md) has the detail:

- The baseline lives outside the repo, so a new sandbox has to make it again (item 4).
- The build with NI's own SDK has never been run (item 23).
- The page scrolls sideways by 3 px on phones (item 3).
- `plugin_checks.sh` has about 300 knob IDs typed by hand (item 9).
