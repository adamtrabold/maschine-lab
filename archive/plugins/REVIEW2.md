# Review 2: P-Voice / R-Res / R-Res FX (spec v1.2 build), 2026-12-18

Reviewer: independent. I didn't build this work or write REVIEW.md. All checks ran on the shipped `dist/` binaries or on a clean scratch rebuild in `/tmp/rev2`, which is byte-identical to them. I didn't edit the tree apart from this file.

## Verdict: **PASS**

There are no blockers. B1 and B2 are fixed, and so are REVIEW.md's findings 1, 3 (now void), 4, 5, 6 and 8. Findings 2 and 7 are correctly listed as pending owner decisions. I found no regressions. The open items below are for the designers and the owner to decide. None of them stops the on-device test.

## Previous blockers

**B1, uninitialised DSP state: fixed.**
- I rendered 36 cases under `MALLOC_MMAP_THRESHOLD_=200000000 MALLOC_PERTURB_=165`, with `vst3render` on the dist `.so`s:
  - R-Res, all 12 models at Polyphony 4;
  - R-Res FX, all 6 models;
  - P-Voice, engines 0/2/7/13/21/23 × Ping/Gate/Drone, 8 voices.
- Every case finished and was **bit-identical** to the same render on a clean heap. That includes the old segfault cases (Peace) and the old hang (Drone + Chiptune).
- valgrind memcheck found 0 errors on 5 risky configurations. These included a Peace chord, an FM Voice chord with Wander and Clip Off, Str+Verb with a reactivate, Chiptune in Drone, and FX Str+Verb with MIDI.
- My own dlopen host also ran clean under valgrind, and under the perturbed heap (below).

**B2, R-Res notes played together: fixed, as the owner asked ("not block multiple strikes").**
- I tested Models 0–5 × Polyphony 1–4 × chords of 2–5 notes at the same offset. Every chord with no more notes than Polyphony sounds all its notes at their pitches.
- Larger chords keep the last *Polyphony* notes. That is the "maximum" the owner accepted.
- Peace models: chords at Polyphony 4 come out at the same levels as the same notes 20 ms apart (±0.1 dB).
- A false alarm I ruled out: String and Str+Verb at Structure 0.4 look "missing" in a ±1 % pitch window. That is the dispersion detune noted in NOTES. At Structure 0.2 every note is present.
- The 9-sample (0.19 ms) spacing, and the reasoning behind it, check out against upstream `note_filter.h`. A strum doesn't write to the delayed stable note, so 8 settle calls are needed. The spacing is disclosed and flagged.

## Previous findings

| # | Status | My evidence |
|---|---|---|
| 1 flaky checks | Fixed | `plugin_checks.sh` against dist, 3 runs: all passed, logs byte-identical to each other and to the builder's `out/plugin_checks.log` (paths aside) |
| 2 P-Voice −18 dB | Pending, listed | — |
| 3 Peace overs | Void: builder's claim **verified** | See "Peace overs" below |
| 4 0-sample flush | Fixed | Section 13 passes ×3. My host sends a 0-sample block with events every 17th block: no crash, no non-finite output |
| 5 FX allocation | Fixed | Allocation counter (below): `--block 1000 --announce 128` gives the same plug-in allocation count for 1 s and 8 s |
| 6 setActive reset | Fixed, alloc-free | See finding 4 for a side effect |
| 7 FX category | Pending, listed | — |
| 8 TZCNT comment | Fixed | — |
| Display nits | Fixed | "+50 %", "+0 st", "0 ms" seen with `--show-params`. INSTALL.md now covers Windows |

## Peace "+0.37 dBFS" overs were the Strike click: verified

I built a scratch variant (`/tmp/rev2/variant`) with Strike re-enabled on the Peace models. Default parameters, notes at 0.05/0.3/0.6/1.2 s, Clip Off:

| | Variant (Strike applied) | Dist (Strike not applied) |
|---|---|---|
| Peak level, Peace models 6–11 | −0.01 to +0.46 dBFS | −4.80 to −10.31 dBFS |
| Where the peak falls | at 0.0500 s, the note-on sample | wherever the music peaks |

Model 10 in the variant peaks at exactly +0.37 dBFS. The cause: `string_synth_part.cc` copies the input to both outputs, so the click passes straight through, and only the soft limiter softens it.

## Findings

1. **Chord levels are uneven (flagged; decision needed).** With the default 0 ms spacing, notes of a chord differ from the same notes 20 ms apart:
   - Sympathetic: −7.1, −8.5 and +4.2 dB;
   - Modal: +4.9, +6.7 and −0.4 dB;
   - FM Voice: within 0.1 dB.

   I reproduced this three times (section 14). It is inherent to one Rings striking several voices within 0.19 ms. The 3 ms switch fixes it but is a "programmed distance". The owner should hear both before deciding. I didn't run `chord_spacing_variant.sh`.
2. **The spec and an owner decision rest on a premise that turned out false.**
   - Spec v1.2's Clip section still says "the builder measured the Peace models peaking at +0.37 dBFS", and the owner's "let em clip" answered that.
   - Nothing changes in the build: Clip is On by default, and the Peace models now peak at −4.8 dBFS or lower.
   - Still, the designers should correct the spec text and tell the owner.
3. **Velocity does nothing on the Peace models at the default Vel Target (Strike).**
   - The render is bit-identical to Vel Target Off. This follows from finding 2's fix and the spec ("they ignore the input").
   - NOTES doesn't present this to the owner as a consequence. The designers could make Peace use Bright, or say so in the spec.
4. **`setProcessing(true)` now resets the DSP too, not only `setActive`.**
   - Upside: no allocation, and cheap (≤ 90 µs P-Voice, ≤ 28 µs R-Res on the build machine).
   - Downside: if Maschine+ toggles processing on transport start/stop, ringing strings, reverb tails and R-Res FX's "MIDI seen" state are cut each time.
   - This goes beyond what REVIEW.md asked for. Add it to the on-device test, or limit the reset to `setActive`.
5. **Default Polyphony is 2, so a triad played as a chord sounds 2 notes.** This is accepted behaviour (the owner's "maximum"), but the owner's first test will likely hit it. Worth a line in INSTALL.md.

## Nits
- `plugin_checks.sh` section 15, FX: the wet signal never reaches full scale (On = Off = −2.79 dBFS), so the check doesn't test FX Clip. My hot-input test does show it working:
  - Modal, Mix 100 %: Clip On +0.22 dBFS (post-DC overshoot, which the spec allows), Off +2.09 dBFS;
  - Mix 50 %, Clip On: −0.04 dBFS.
- The Wander checks pass by fixing the seed, not by making `steps.py` robust. A different seed could fail again.
- `wanderSeed`'s `static counter` isn't thread-safe. This is benign, since it runs only in the constructor.

## Check 3: new code, item by item
- **Chord path.**
  - Real-time cost: chords every 0.25 s cost the same CPU as single notes (0.7–1.5 % at 44.1 kHz / 128).
  - The slowest block was ≤ 389 µs of 2902 µs, measured on a busy machine.
  - Output is identical across host blocks 1/7/128/4096 at 44.1, 48 and 96 kHz, with chords, Wander Note mode and Polyphony 4.
  - No allocation (below).
- **Clip placement** matches spec v1.2: clip at 48 kHz on OUT/AUX, then DC removal, then resampler and Mix; FX clips the wet signal only.
- **Chunked FX:** in-place safe (the dry signal is copied first); no allocation.
- **Strike on Peace:** disabled (finding 3).
- **Wander test seed:**
  - `getenv` is called only in the Engine constructor, not on the audio thread or in `reset()`.
  - Without the variable, two loads give different output. With it, they are identical.
  - `strings` shows only the variable name in the binaries.

## Checks I ran

| Check | Result |
|---|---|
| Clean rebuild in a scratch copy | All 3 `.so` and the tarball contents byte-identical to dist (`9815657c…`, `6929136f…`, `3146dac8…`) |
| Steinberg validator | 47/0 ×3 |
| ctest | 2/2 |
| objdump/readelf on dist | GLIBC max 2.34; NEEDED libm/libc/ld-linux; 3 exports; SYMBOLIC + BIND_NOW; 0 VEX/ymm/zmm/BMI/LZCNT/MOVBE/CPUID; 6 TZCNT each (as documented) |
| `plugin_checks.sh` vs dist, 3 runs | All passed, identical logs |
| Perturbed heap, 36 renders | All finish, all bit-identical |
| valgrind memcheck | 5 renders + host cycle ×3 plug-ins: 0 errors |
| Own dlopen host (`/tmp/rev2/host`) | Per plug-in: 12 load/unload cycles × 3 instances; rates 22.05–192 kHz × blocks 1–4096; random chords and note-offs; 0-sample blocks; setActive/setProcessing toggles; ModuleExit/dlclose. No crash, no non-finite output; also clean under perturbed heap |
| State fuzz | ~3,000 per plug-in: random, bit-flipped, truncated, NaN/Inf/huge floats. Each refused or clamped; output finite |
| Audio-thread allocation (LD_PRELOAD counter, by caller) | Plug-in allocations the same for 1 s and 8 s renders with chords, pressure, Wander, model/polyphony/engine automation, flush events, oversize FX blocks and reactivate |
| Peace overs | Variant build (above) |
| Upstream | `git status` clean in eurorack, stmlib, vst3sdk, NI examples and speexdsp, at the LICENSES.md commits |

**Not verified:** anything on the device, including CPU on the Atom, whether Maschine+ toggles `setProcessing`, and chord event order from the pads.

## Bugs / Open tasks / Next up (outside this work; I didn't edit backlogs)
- **Open task (process, CLAUDE.md rule 2):** `/home/claude/maschine-lab/design/owner.md` is missing two verbatim owner decisions: "im fine witha maximum if thats how it works irl" and "yeah add the clip switch". Also, `maschine-lab/design/params-spec.md` is still v1.1, while `mplus/design/params-spec.md` is v1.2.
- **Open task:** correct spec v1.2's Clip rationale (finding 2), and decide Peace velocity (finding 3).
- **Next up:** owner listening test, 0 vs 3 ms chord spacing (finding 1); add a `setProcessing` / transport check to INSTALL.md (finding 4).
