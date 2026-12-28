# Review: Beans and Beans FX, the plug-ins, `dist/` and INSTALL, at 3e53879

Delta review after [`2026-12-21-beads.md`](2026-12-21-beads.md) (blocked on B1). Fresh reviewer, built none of this.
Commit `3e5387947a73da3652c03a556e49df024d9e5533`, tree `cfd5316c8fb0a5195f553a03f5b160c3b2ef2099`, checked before and after.
"Reproduced" means I ran it; "read" means I only saw it in the code. Nothing ran on a Maschine+ and nobody listened.
The site, `web/` and the other docs are another reviewer's.

## 1. Verdict: **PASS**, no blockers

B1 is fixed. I found no way to lose a recording that Freeze is holding with the knob or a note. One held by a clock comes
back too, but is soon recorded over (F1).

## 2. Findings, none blocking

- **F1. A recording frozen by the clock comes back, then is recorded over (reproduced).** Frz Src = Clock, 1 bar, 120 BPM: about
  1 second after opening with the song stopped, 2.8 seconds when it plays from beat 0.5. The module does the same, and the
  builder flagged it (`handback.md`, "Gaps"). But the owner said "it needs to be there", and neither INSTALL nor his decisions
  mention this case. **Tell him:** to keep a sound for good, use the Freeze knob.
- **F2. The new test for "saved in the middle of a change of clock" can't fail (reproduced).** The fix is right, the test
  isn't: it passes with the old `BeadsCore.cpp` too, because it saves about 10 ms after the change is over. My version saves
  50 to 90 ms after the last tick: the old code reopens with loops of 33,600 samples where the original goes on to 7,200; the new code
  gives 7,200 each time. Fix: shorten the last `play(0.15…)` in `changingClock()` to 0.10.
- **F3. Check 14 does see torn copies, but not every time (reproduced).** I broke the lock in a temporary copy
  (`mayChange()` ignoring `saving_`). Full runs found 28, 5 and 0 torn of 400; quick runs 15, 20 and 0 of 60. So a broken lock
  passed 2 of 6 runs on this busy machine; the hand-back says "about 190 of 400". The old test passed on the same broken code, as
  the builder said. The real code: 0 torn in every run. Worth making it repeatable.
- **F4. Freeze turned On while the plug-in isn't running, then saved before any more audio (reproduced):** the save has
  Freeze On but no recording, and reopens Off and empty. It takes a host that sends the knob in an empty call to a stopped
  plug-in. Unlikely on a Maschine+, where audio always runs.
- **F5. INSTALL says "Nothing here can damage your sounds or projects".** Whether Maschine copes with Beans' large saves is
  still unknown (`tech.md`), and section 6 tests exactly that. Say: use a new, empty project for section 6.

**Nits**
- (read) BACKLOG 78, after about 12 hours without a tick: once the guard's count overflows, ticks are ignored for a long time. In a
  reopened delay the module's own count overflows 4 s before the guard's, so a tick in those 4 s would reach it with a negative length.
- The archive is still called `plates-frings-wip.tar.gz`, though it holds Beans.

## 3. The six questions

**1. Can a held recording be lost? Not in my runs (reproduced).** My own test host, not theirs:
- **1,800 random runs, 0 failures**, on the `dist/` files. Every knob random; all qualities; stereo and mono; cloud and delay;
  frozen by knob, notes or clock; a Quality change waiting in some; saved and reopened at 44.1, 48 or 96 kHz; blocks of 16 to 512.
- **Eight loading orders:** before set-up; between set-up and activation; after activation; into a playing plug-in; three
  loads in a row; five loads while another thread plays; and saved again before any set-up. The usual project-opening calls are among them
  (state to the plug-in, then to its controller, then set-up). Some streams gave under 1 KB at a time, couldn't seek, or started mid-file.
- **Checked each time:** two saves in a row are identical, the save right after loading is identical, all knobs match. For knob-held
  ones, the recording also survives playing on, a change of host rate, and a second save and reopen.
- **The same host finds the old fault:** 11 of 500 runs fail with the old `BeadsCore`.
- **The first review's table again** (Density 30 to 70 %, 328 settings): 0 lost, levels within 2.1 dB.
- **Hours:** 1 hour frozen, clocked and not: recording unchanged, reopens. Longer wasn't run.
- **Page-1 build:** 300 runs, one "not saved": my random Patch had picked `Clk Freeze`, which rightly overrules the note.
- **Saving at the instant Freeze flips:** some saves have the knob Off beside a recording; they open unfrozen. None with the
  knob On and a recording lost it.

**2. The two extra faults: both fixes are right (reproduced).** Without the first, in a temporary copy, 4 of 4 qualities let go at
44.1 kHz and 2 of 4 at 48 kHz; with it, none. It only applies until the host's first tempo message. The second: see F2. No side effects
found in the runs above.

**3. Crash guards: sound (reproduced).** My fuzzer writes odd values into the saved fields, with a right checksum, then plays with
extreme tempos, ticks a few samples apart, and Freeze and Quality changes: 600 runs plain and 250 under ASan/UBSan. No crash, no report, output
within ±1, every recording kept. Also clean: the loading test under ASan/UBSan (100 runs) and the thread checker (64), and
saving and loading against a playing thread for 40 s per plug-in under each. The project's `beads_sanitizers.sh quick`: only the known
Marbles report (BACKLOG 87).

**4. The tear test:** see F3.

**5. `dist/`: right (reproduced).**
- All five bundles match my clean build byte for byte; the licence files are what `package.sh` adds, and running it in a scratch copy
  gives the same `dist/VST`. The archive's contents match `dist/VST`.
- Plates, Frings and Frings FX `.so` are identical to `origin/main` (20ccaf4), which is fully merged.
- Class IDs and state tags: five different ones each. Beans' tags are unchanged by the rename.
- `check_so.sh` passes on all five: glibc 2.34 at most, no AVX or BMI, three exports. Both licence files are in every bundle.
- **INSTALL (read):** the steps are complete and followable without build tools. Saving is test 1 of the Beans section and marked as the
  important one; that section comes after the ten-minute test of the others. See F5.

**6. Project checks (reproduced):** validator 47/0 for all five in both builds, ctest 6/6 in both, `plugin_checks.sh` "ALL PLUG-IN
CHECKS PASSED" (Beans: 0 of 97 failed). I also ran the native bit-identity harness: identical except the 10 renders already listed as expected.

## 4. Not checked

The Maschine+; listening; more than 1 hour of running; the half-hour `sweep 26`; `beads_guards` (I used my own fuzzer); the web build
and its harness. The previous review's F2 (spec text) is fixed (read).

## 5. Outside this work

**Bugs:** none. **Open tasks:** F2, F3, F4 and the overflow nit belong in `docs/BACKLOG.md` (I was told to change nothing else).
**Next up:** none.
