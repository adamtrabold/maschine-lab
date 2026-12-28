# Review: P-Voice / R-Res / R-Res FX (spec v1.1 build), 2026-12-18

Reviewer: independent; I did not build or help build this work.

## Verdict: **BLOCKED**

There are two blockers. The first is a one-line fix in each of two files, and I checked that the fix works. Everything else is in good shape:
- clean rebuild, byte-identical to `dist/`;
- the validator passes 47/0 on all three;
- binaries meet the glibc ≤ 2.35, no-AVX and NEEDED rules;
- output matches my own independently built upstream harness bit for bit;
- the resampler is correct;
- load/unload is clean under valgrind;
- garbage state data is refused safely.

---

## Blockers

### B1. Uninitialised DSP state: segfault and an audio-thread hang (P-Voice, R-Res, R-Res FX)

**What:** the firmware's `plaits::Voice`, `rings::Part` and `rings::StringSynthPart` are static globals, so they start zeroed. Upstream `Init()` relies on that and leaves some members unset; for example, `StringSynthPart::Init` never sets `group_[i].chord`. The plug-ins allocate these with default-initialising `new`:
- `PVoiceEngine.cpp:80`: `new VoiceState[kMaxVoices]`
- `ResonatorEngine.cpp:53`: `new PartState`

The memory only happens to be zero when glibc hands back fresh mmap pages. Once the host has freed a similar block (a RESCAN that creates and deletes instances is enough, because glibc's dynamic mmap threshold rises after the first free), the next instance gets recycled heap memory.

**Evidence:**
- valgrind memcheck on the shipped `.so` reports "uninitialised value" in:
  - R-Res Peace models (`string_synth_part.cc:353`: `chords[polyphony_-1][group_[group].chord][i]`, an out-of-bounds index; also `string_synth_envelope.h:84` and `limiter.h:64`);
  - R-Res and R-Res FX models FM Voice and Str+Verb;
  - P-Voice in all three modes.
- Uninitialised bytes reach the written audio.
- Same renders with a non-zero heap (`MALLOC_MMAP_THRESHOLD_=200000000 MALLOC_PERTURB_=165`):
  - R-Res, all 6 Peace models: **segfault** (exit 139).
  - P-Voice in Drone, Chiptune engine: **audio thread spins forever** (killed after 10 min). gdb puts it in `plaits::SuperSquareOscillator::Render` → `NextBlepSample` (super_square_oscillator.h:131). On the Maschine+ this would freeze audio.
  - FX and R-Res FM Voice / Str+Verb, and P-Voice Ping and Gate: different output from the clean run (max diff 6–24 dB above peak).

**Fix (verified):** value-initialise, so the memory starts as zero, as in the firmware:
- `new VoiceState[kMaxVoices]()`
- `new PartState()`

I built a copy with only these two changes (`/tmp/rev/fix`). Under the same perturbed heap, all of the cases above render **bit-identical** to the shipped build's clean output, with no crash and no hang. Then:
- add a perturbed-heap run (or valgrind) to `tests/plugin_checks.sh`;
- rebuild and repackage.

### B2. R-Res drops notes played together, against the spec, and this isn't flagged

**What:** the spec (R-Res, "How notes play it") says: "Each note-on is a strum. It moves on to the next resonator in turn." NOTES.md says it was "kept as the firmware: … a chord played at once strums only its first note". That decision is not in the "please confirm" list, and the description is wrong.

**Evidence:**
- Three notes at the same offset (48, 55, 64), Polyphony 4, Modal: only **64, the last one**, sounds. Notes 48 and 55 come out at −127 and −95 dB.
- The cause: `Engine::noteOn` overwrites `lastNote_` before anything renders.
- The same chord spread over 15 ms: all three sound (−12 to −13 dB).

On Maschine pads, chords and two-pad hits are routine, so the owner would hear dropped notes within minutes.

**Fix:** either queue note-ons and hand them to Rings one strum at a time, or take it to the designers and owner as an explicit decision. Spacing strums ≥ 10 ms honours the upstream strummer inhibit at a small latency cost; bypassing the strummer for MIDI strums means not using upstream's `Strummer`. Whichever is chosen, correct the NOTES text.

---

## Other findings

1. **`tests/plugin_checks.sh` is non-deterministic and fails on re-run.**
   - My clean run failed two checks: "Wander tempo without position" and "Wander Note mode".
   - Over 12 repeats: no-position passed 8/12 and Note mode 6/12.
   - The behaviour itself is correct: with a 30 ms tolerance every detected step is on the grid. The failures come from Wander's per-load random seed (small random steps aren't detected) and from `steps.py`'s ±15 ms localisation.
   - So `out/plugin_checks.log` "ALL PASSED" is one lucky run.
   - Fix: a fixed seed for tests (e.g. a build or test flag), or a more robust detector.
2. **P-Voice is about 18 dB quieter than R-Res.** `kVoiceGain` is 1/8 per voice: one note peaks −24…−30 dBFS, while R-Res is near 0 dBFS. It's documented as a coordinator request, but it isn't in the confirm list. The owner should hear about it before testing.
3. **Peace models clip:** peaks of +0.36/+0.37 dBFS, and +0.42 dBFS in my render. The builder already flagged this ("needs a decision"); it still needs that decision.
4. **`process()` with `numSamples == 0` returns before handling events.** A note-off sent in a flush call would be lost and leave a stuck note. Handle events (or at least note-offs) even when there are no samples.
5. **R-Res FX allocates on the audio thread** (`scratch_.resize`) when a host exceeds `maxSamplesPerBlock`. It only happens with a misbehaving host, but a clamp-and-chunk would be safer.
6. **`setActive` doesn't reset the DSP.** Deactivate and reactivate leave Rings' strings and reverb, and the Plaits voice state, as they were. Old tails can come back after a reset. Low impact.
7. **R-Res FX category is `Fx|Modulation`.** This wasn't decided anywhere; `Fx|Filter` or `Fx|Reverb` would describe it better. Ask whether Maschine+ sorts by it.
8. **`check_so.sh` has an inaccurate comment.** It says LLVM emits TZCNT "only where the input is known non-zero". Four of the six sites (e.g. PVoice `0xab08b`) use `mov $64,dst; tzcnt src,dst`, which relies on BSF leaving the destination unchanged for zero. That behaviour holds on every Intel core and LLVM relies on it, so it's safe on the E3940, but the comment should say so.

## Nits

- Signed percentages show "35 %" instead of "+35 %" (spec: "±%"): Timbre/Morph/Pitch Env, both Pressure rows.
- R-Res Tune shows "+7.0 st" for whole semitones.
- Glide 0 shows "0.0 ms".
- `VoiceAllocator.h` points to a NOTES "Open design questions" section that doesn't exist.
- INSTALL.md says to "double-click" a `.tar.gz`. That works on macOS but not reliably on Windows.
- The validator warns "No bypass parameter found" for R-Res FX. Fine if Maschine+ bypasses on the host side.

## Spec conformance (params-spec.md v1.1)

I checked every row of all three tables against `PVoiceParams.h` and `ResonatorParams.h`: order, name (all ≤ 10 characters), range, default, steps, display text and the DSP input each drives.
- **All rows match**, apart from the display nits above.
- Engine list, model list, W Div list and W Clock list match the spec text.
- MIDI mapping (velocity, poly/channel pressure, bend, CC1), the three modes, Drone "off" labels, Pitch Env forced to 0 in Drone, the 47872 Hz correction, stable-ID state and Wander depths all match. Wander per voice vs shared also matches.
- The builder's 12 "spec left open" choices are all listed and none contradicts the spec.
- Decided without being flagged: **B2**, and findings 2 and 7.

## Upstream, licences, naming

- `git status` is clean in eurorack, stmlib, vst3sdk, the NI examples and speexdsp, and each is at the commit LICENSES.md pins.
- No GPL code in the project tree. `mi_render` is original.
- Bundles carry the MIT, BSD and Steinberg texts. libc++ (Apache-2.0 with LLVM exception) needs no notice.
- "Mutable Instruments" is not used as a product or vendor name; vendor is "WIP Lab". "plaits" appears only in RTTI namespace strings.

## Checks I ran

| Check | Result |
|---|---|
| Clean configure and build in `/tmp/rev/out` | OK; all 3 `.so` byte-identical to `dist/` (sha256 10150eab…, ab4efc3e…, 75324f9f…) |
| ctest | 2/2 |
| `tests/plugin_checks.sh /tmp/rev/out` | **2 FAIL** (Wander, flaky: finding 1); all other sections pass |
| Own objdump: GLIBC versions | max 2.34 (pthread_mutex*/dladdr), plus 2.29 pow/log |
| Own objdump: NEEDED | libc, libm, ld-linux only |
| Own objdump: exports | 3 entry points |
| Own objdump: flags | `-Bsymbolic`, BIND_NOW |
| Own disassembly scan | 0 v* or ymm/zmm instructions, no BMI/LZCNT/MOVBE/CPUID; POPCNT, SSE4.1 and TZCNT-as-BSF only |
| Steinberg validator | 47/0 ×3 |
| Own dlopen host: 50 cycles × 3 plug-ins, 3 instances each, setupProcessing 44.1/96/48 kHz, setActive toggles, ModuleExit/dlclose, exit while loaded | OK; valgrind clean |
| Rates 22.05/32/88.2/96/192 kHz × blocks 1/33/4096 (all three) | finite, no crash |
| Pitch at 96 and 32 kHz | P-Voice −0.08 ct, R-Res −0.01 ct |
| Resampler aliasing at 44.1 kHz (21.5–22.05 kHz) | −137 dB |
| Garbage state: random, empty, count 0xFFFFFFFF, v0, v2, truncated, NaN/Inf/out-of-range, unknown list IDs, another plug-in's magic | refused or clamped/defaulted; no crash |
| Independent fidelity: my own g++ harness of unmodified upstream, built outside the project (`/tmp/rev/ind`) | P-Voice Ping, 12 engines; R-Res, 5 model/polyphony pairs: **bit-identical** to the plug-ins at 48 kHz |
| valgrind memcheck and perturbed-heap renders | **B1** |
| R-Res chord render | **B2** |
| Design gate / Impeccable | not applicable: no GUI, only parameter text |

**Not verified:**
- anything on the device (CPU on the Atom, page 2, pressure, display redraw, tempo);
- whether Maschine+ calls `process` with 0 samples.

## Bugs / Open tasks / Next up (for the backlog; I did not edit NOTES.md)

**Bugs**
- B1: value-initialise the DSP state.
- B2: R-Res drops notes played together.
- Findings 4–6.

**Open tasks**
- Deterministic Wander seed for tests (finding 1).
- Add a valgrind or perturbed-heap step to `plugin_checks.sh`.
- Owner decisions: P-Voice level (finding 2), Peace headroom (finding 3), FX category (finding 7).
- Fix the `check_so.sh` comment.

**Next up**
- After the fix: rerun the checks three times to confirm they're stable, then repackage. `dist/` must be rebuilt, since today's archive contains the B1 bug.
