# Building and checking: from a fresh clone to everything built

Every command below was run from a fresh clone of branch `refactor/docs` (commit 0e78148) on
2026-12-21, in the cloud sandbox (Linux x86-64, 2 cores). Where a step failed, it says so and the
reason is under [Known gaps](#known-gaps). Times are from that run.

Related: [`STANDARDS.md`](STANDARDS.md) (the rules) · [`PROCESS.md`](PROCESS.md) (how work runs) ·
[`LOG.md`](LOG.md) (what changed) · [`../plugins/STRUCTURE.md`](../plugins/STRUCTURE.md) (code
layout) · [`../web/README.md`](../web/README.md) (web build detail) ·
[`../INSTALL.md`](../INSTALL.md) (putting it on the Maschine+).

**Plain-language map.** The plug-ins are C++ compiled into Linux libraries (`.so`) inside
`.vst3` folders. A *cross compiler* (zig) builds them on this machine for the Maschine+'s older
Linux and CPU. *CMake* is the recipe book, *Ninja* the cook. *ctest* runs the unit tests. The web
playground uses the same C++ compiled to WebAssembly (`site/mi.wasm`), which the page loads like
a script. All commands are typed in a terminal; lines starting `#` are comments.

## 1. Prerequisites

| Tool | Version used | Why |
|---|---|---|
| Linux x86-64 | Ubuntu, glibc 2.39 | the build and the test host run here |
| git | 2.43 | clone, fetch upstream |
| cmake | 3.28 (needs ≥ 3.25) | the build recipe |
| ninja | 1.11 | runs the build |
| Python 3 | 3.13, with **numpy** | tests and tools |
| **zig 0.17.1**, as the Python package `ziglang` | exactly 0.17.1 | the cross compiler (other versions give other binaries) |
| Node | 22 | the web harness and page tests |
| valgrind, binutils (`objdump`), `file` | any | `plugin_checks.sh` §0 and §1 |
| Playwright + Chromium (Node) | 1.63 | only for page tests (`smoke.js`, `shots.js`) |

```sh
pip install ziglang==0.17.1 numpy      # ran: already satisfied
python3 -m ziglang version             # ran: 0.17.1
# Page tests only:
npm i playwright && npx playwright install chromium   # not run: Playwright 1.63 was already installed
```

## 2. Clone and fetch upstream

```sh
git clone https://github.com/adamtrabold/maschine-lab && cd maschine-lab
git checkout refactor/docs             # or main, once merged
plugins/fetch_third_party.sh           # ran: "third_party ready", 9 s
```

`fetch_third_party.sh` clones Mutable's eurorack (+ stmlib), Steinberg's VST3 SDK, SpeexDSP and
NI's Maschine+ SDK examples at pinned commits into `plugins/third_party/` (git-ignored, never
edited). Alternative in the sandbox: copy `plugins/third_party` from another worktree.

All commands from here on are run from the repo root unless they start with `cd`.

## 3. Native build (the three plug-ins)

```sh
cd plugins
cmake --preset maschine-plus-zig && cmake --build out/maschine-plus
```
Ran: exit 0, 206 steps, 1 min 21 s. The **Steinberg validator** runs on each plug-in as part of
the build: `Result: 47 tests passed, 0 tests failed` three times (Plaits, Rings, Rings FX). Lines
like `getParamValueByString … doesn't return the original` are *Info*, not failures.

Output: `plugins/out/maschine-plus/VST3/Release/{Plaits,Rings,RingsFX}.vst3`, tools in
`out/maschine-plus/bin/Release/` (`vst3render`, `mi_render`, `validator`), exported tables in
`out/maschine-plus/params/*.json`.

(`--preset maschine-plus` is the same build with NI's own SDK toolchain; it needs NI's SDK, which
couldn't be downloaded from the sandbox. Not run.)

## 4. Page-1 fallback build

The build used if the Maschine+ only shows the first page of 8 knobs (adds a Patch knob):

```sh
cmake --preset maschine-plus-zig -B out/page1 -DLAB_PAGE1_PATCH=ON && cmake --build out/page1
```
Ran (from `plugins/`): exit 0, 2 min 11 s, validator 47/0 × 3.

## 5. Unit tests (ctest)

```sh
(cd out/maschine-plus && ctest)        # ran: 4/4 passed
(cd out/page1 && ctest)                # ran: 4/4 passed
```
The four: `Plaits_param_tables`, `Rings_param_tables` (exported tables vs the committed copies
in `tests/param_tables/`), `common_tests`, `mi_tests`. If a table changes on purpose, copy the new
JSON over the committed one in the same commit.

## 6. End-to-end checks

```sh
tests/plugin_checks.sh                 # ran: "ALL PLUG-IN CHECKS PASSED", 1 min 58 s
```
Covers: DSP state under a perturbed heap and valgrind; the binary checks (`tools/check_so.sh`:
glibc ≤ 2.35, no AVX/BMI, NEEDED libraries, three exports); the validator; and behaviour sections
(engines, modes, voices, jacks, Random Mod with a fixed seed, Clip, NaN recovery, page-1 build if
`out/page1` exists). Deterministic: two runs give the same log.

## 7. Bit-identity harnesses (the refactor gate)

**What the baseline is.** Renders, parameter tables, class IDs, display texts and saved states of
the build of commit **3051426** (the "Add HANDOFF.md" commit, before any refactor). In the sandbox
it lives at `/home/claude/baseline-3051426/` (outside the repo; its `README.md` explains every
folder). A refactor lands only if both harnesses print `RESULT: bit-identical to the baseline`.

Native (from `plugins/`; needs both builds from §3 and §4):
```sh
tests/bitidentity_refactor.sh out/maschine-plus /home/claude/baseline-3051426 out/page1
```
Ran: exit 0, 13 s. Tables + moduleinfo 12/12, renders 620/620, states 18/18 (every saved state
loads with identical values, re-saves the same bytes, renders identically), the new build's own
`vst3render` 62/62. `JOBS=n` renders n cases at a time (default 2).

Web (from the repo root; needs only Node):
```sh
node web/tools/bitidentity_web.js site/mi.wasm /home/claude/baseline-3051426 --worklet site/engine-worklet.js
```
Ran: exit 0, 32 s, 601/601 identical. On this branch `site/mi.wasm` is still the committed
3051426 build (the web build fails here, §8), so this run proves the harness works, not the
refactor. `KEEP=dir` keeps differing WAVs for listening.

### Capturing a baseline (`CAPTURE=1`)

Only needed if the baseline folder is missing (a new sandbox) or the owner moves the reference
point. Capture refuses to overwrite an existing corpus. The harness scripts come from the current
tree; the build being captured is 3051426's:

```sh
# From the repo root. OLD = where 3051426 gets built; NEW = the new, empty baseline folder.
OLD=/tmp/base3051426; NEW=/tmp/baseline-new
# 1. Build commit 3051426 in its own worktree, both builds
git worktree add --detach $OLD 3051426
(cd $OLD && plugins/fetch_third_party.sh && cd plugins &&
 cmake --preset maschine-plus-zig && cmake --build out/maschine-plus &&
 cmake --preset maschine-plus-zig -B out/page1 -DLAB_PAGE1_PATCH=ON && cmake --build out/page1)

# 2. Native corpus (renders, tables, states, inputs, and 3051426's vst3render as the fixed host)
(cd plugins && CAPTURE=1 tests/bitidentity_refactor.sh $OLD/plugins/out/maschine-plus $NEW $OLD/plugins/out/page1)

# 3. Web corpus, from 3051426's committed wasm and worklet
mkdir -p /tmp/w3051426
git show 3051426:site/mi.wasm > /tmp/w3051426/mi.wasm
git show 3051426:site/engine-worklet.js > /tmp/w3051426/engine-worklet.js
CAPTURE=1 node web/tools/bitidentity_web.js /tmp/w3051426/mi.wasm $NEW --worklet /tmp/w3051426/engine-worklet.js

# 4. Then compare as above, with $NEW in place of /home/claude/baseline-3051426
```
Ran (2026-12-21, scratch folders in place of `/tmp`): the 3051426 worktree build took 2 min 36 s,
validator 47/0 × 6, and its `.so` hashes match the committed `dist/` (`dcef9839…`, `265dfd8b…`,
`f57b509b…`). Native capture exit 0, 13 s; web capture exit 0, 22 s. Both recaptured corpora are
byte-identical to `/home/claude/baseline-3051426/corpus/` (`diff -rq`: no output), and the
current build compares 100 % against the new capture.

## 8. Web build (`site/mi.wasm`)

```sh
web/build.sh                           # -> site/mi.wasm, about a minute
git status                             # no change to site/mi.wasm = rebuilt byte for byte
```
**Ran on this branch: FAILED** (exit 1, 27 s):
`PVoiceConfig.h:9: fatal error: 'engine/Controls.h' file not found`. `web/sources.sh` still lists
`plugins/common/mi`, which the core refactor moved to `plugins/core/`. Also, the run rewrote
`web/gen/ResonatorEngine.{h,cpp,diff}` (the include lines changed by the core refactor). The
integration branch is fixing both; see Known gaps.

`web/build.sh --prof` builds `web/out/mi-prof.wasm` with function names, for profiling (not run).
More: [`web/README.md`](../web/README.md).

### Page and web tool checks

```sh
python3 -m http.server 8765 -d site &  # serve the page locally
node web/tools/smoke.js                # ran: "errors: none"; phone and desktop; screenshots in web/out/shots/
echo '{"pl":"P","notes":[[60,0.1,0.5,0.8]]}' > case.json
node web/tools/render.js case.json out.wav     # ran: Plaits note, peak -22.7 dBFS ("pl" is P, R or F)
python3 web/tools/fidelity.py          # ran: FAILED (missing test page, Known gaps)
```
`smoke.js` reported `phone scroll [ 393, 390 ]`: the page scrolls sideways by 3 px at 390 px
width (a known bug, backlog). `shots.js` (screenshots of the deck and diagrams) was not run.

## 9. Package to `dist/`

```sh
plugins/tools/package.sh               # ran: exit 0
```
Copies the three bundles from `plugins/out/maschine-plus` into the repo's `dist/VST/`, puts the
licence texts inside each bundle, and writes `dist/plaits-rings-wip.tar.gz` (the file the owner
copies to the SD card). On this branch the new `.so` files differ in bytes from the committed
`dist/` (3051426's build): the refactor moved code, so the binaries changed while every render
stayed identical (§7). Repackaging `dist/` is part of landing a release, not of a docs change: it
was not committed.

## 10. Publish the site (`gh-pages`) — only on the owner's yes

The page is served from the `gh-pages` branch at https://adamtrabold.github.io/maschine-lab/.
Publish a fresh copy of `site/` as a one-commit branch:

```sh
rm -rf /tmp/pub && mkdir /tmp/pub && cp -r site/. /tmp/pub/ && cd /tmp/pub
touch .nojekyll                        # keep it: GitHub Pages must serve the files as they are
git init -q -b gh-pages && git add -A
git commit -qm "Publish site: <what changed>"        # as the owner (user.name/email from the repo config)
git remote add origin https://github.com/adamtrabold/maschine-lab
git -c push.negotiate=true push -f origin gh-pages
```
Ran up to and including `push --dry-run` (prints `+ 3d8398c...44378d7 gh-pages -> gh-pages
(forced update)` and a harmless "push negotiation failed; proceeding anyway" warning). The real
push was **not** run: publishing needs the owner's yes. In the sandbox, `github.io` can't be
opened from the shell, so check the live page from a browser.

## 11. Install on the Maschine+

[`INSTALL.md`](../INSTALL.md): OS 2.4, the one-time unlock, copying the `.vst3` folders to
`Native Instruments/VST/` on the SD card, Custom VSTs on, RESCAN, LIST, and the ten-minute test.
Nothing has run on a Maschine+ yet.

## Everything in one go

```sh
pip install ziglang==0.17.1 numpy
plugins/fetch_third_party.sh
cd plugins
cmake --preset maschine-plus-zig && cmake --build out/maschine-plus
cmake --preset maschine-plus-zig -B out/page1 -DLAB_PAGE1_PATCH=ON && cmake --build out/page1
(cd out/maschine-plus && ctest) && (cd out/page1 && ctest)
tests/plugin_checks.sh
tests/bitidentity_refactor.sh out/maschine-plus /home/claude/baseline-3051426 out/page1
cd ..
web/build.sh
node web/tools/bitidentity_web.js site/mi.wasm /home/claude/baseline-3051426 --worklet site/engine-worklet.js
```

## Known gaps

Steps that failed or couldn't be run from the fresh clone, 2026-12-21. Not fixed here (docs
only); the orchestrator reconciles them with the integration branch.

1. **`web/build.sh` fails on this branch** — `engine/Controls.h` not found, because
   `web/sources.sh` still points at `plugins/common/mi` (moved to `plugins/core/` by the core
   refactor). Fix in progress on `refactor/integrate`: `ENGINE_INCLUDE_DIRS` →
   `plugins/core/engine plugins/core`, commit the regenerated `web/gen/` and its `.diff`. Until
   then the web harness can only be run against the committed `site/mi.wasm`.
2. **`web/build.sh` leaves `web/gen/` modified** after that failure (make_gen runs before the
   compile). `git checkout -- web/gen` restores it.
3. **`web/tools/fidelity.py` fails** — `chromium_render.js` opens `test/offline.html`, which was
   never committed (it lived in the old sandbox). It crashes with an `IndexError`. `render.js`
   (Node, same worklet code) and the web bit-identity harness do work.
4. **The baseline lives outside the repo** (`/home/claude/baseline-3051426`, 1.2 GB; the two
   corpora are 346 MB + 329 MB). A new sandbox has to recapture it (§7, about 5 minutes). The
   sandbox's clones are shallow at 3051426: a `git clone` *of such a clone* is broken (`git log`
   fails with "Could not read ecbf0dd…"). `git worktree add` from the existing clone works (ran); a clone from
   GitHub has the full history (checked: `git log origin/main` goes back to 2366d2e).
5. **NI's SDK preset** (`--preset maschine-plus`) never built: NI's download host is blocked from
   the sandbox.
6. **Page scrolls sideways on phones** by 3 px (`smoke.js`: 393 vs 390). Pre-existing.
7. **`dist/` is 3051426's build.** Packaging the refactored tree changes the `.so` bytes (not the
   sound). Whether and when to repackage is part of landing the refactor.
8. **The real publish push** wasn't run (needs the owner's yes); only `--dry-run`.
