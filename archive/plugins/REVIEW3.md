# Review 3: Plaits / Rings / Rings FX, spec v1.4 build + the v1.5 round (2026-12-19)

Reviewer: independent. I didn't build this work or write REVIEW.md or REVIEW2.md. I worked on scratch copies and edited nothing in the tree except this file.

- **Pass 1:** the v1.4 build. dist `41dd3ddd…`, `5e5e67af…`, `dd417d51…`; source identical to the web snapshot.
- **Pass 2:** the v1.5 round the coordinator announced. dist `428fcf56…`, `2d7fa7e7…`, `4e0777b3…`. Copied at 00:39; the tree hasn't changed since.
- I checked v1.4 against spec v1.4 and the v1.5 changes against the spec v1.5 asks. Spec v1.5 already covers v1.4's spec-text lag (page 6/7, Patch id 53).

## Verdict: **BLOCKED** (one blocker, in Rings / Rings FX)

## Blocker

**B1. Rings and Rings FX: a strike uses the *previous* note's Note and Velocity values.**

- **Where** (`ResonatorEngine.cpp`): the jack values are computed once per 24-sample block, from `sourceNote_` and `lastVelocity_` (lines ~306–339). The strum then pops the queued note and updates both (lines ~395–403), so the new values only arrive in the *next* block.
- **Why it matters:** the strike is excited during that first block. So what a pad sounds like depends on which pad came before it. This breaks the spec's Note source ("each note gives its own value") and Velocity ("held for the whole note"). It also breaks the fallback preset Vel>Brt.
- **Evidence:** Modal, Damping 0, Vel Target Off, the first note fully decayed (−240 dB) before the second. The control is the same renders with no jack, which come out bit-identical (−190 dB).

  | Same second note (pad C4, velocity 0.1) | Spectral centroid |
  |---|---|
  | Vel>Brt 100 %, after a velocity-1 note | 1942 Hz |
  | Vel>Brt 100 %, after a velocity-0.1 note | 681 Hz |
  | Note>Brt 100 %, Pitch fixed C4, after pad C5 | 1674 Hz |
  | Note>Brt 100 %, Pitch fixed C4, after pad C4 | 371 Hz |

  - Note>Structure: −3.7 dB residual (Modal), −4.4 dB residual (Sym Chord).
  - Same results on the v1.5 dist.
  - Scripts: `/tmp/rev3/scripts/notelag.py`, `notelag2.py`.
- **Not affected:** Plaits. Its per-voice values are set at note-on, and TRIG is 5 blocks late.
- **Fix:** take the queued note's pitch and velocity (`sourceNote_` / `lastVelocity_`) *before* computing the jack values in a block that will strum. Or recompute the Note/Velocity-dependent jack values at the strum call. Add a test like the one above: the same pad must sound the same whatever was played before it.

## Hard requirements: met

- **Existing ids:** v1.3 rows 0–21 (Plaits) and 0–16 (Rings, FX) are unchanged in id, name and default (`--show-params`, v1.3 vs current).
- **Defaults bit-identical to v1.3:**
  - `bitidentity_v14.sh` re-run: 301/301 on v1.4. On v1.5, 289/289, plus 12 Rings FX renders with MIDI that differ by design.
  - My own fuzz: random v1.3 saves (all old params, including Mode Gate/Drone and chord engines) saved by the v1.3 binary and loaded into the new one:
    - v1.4: 25/25 identical per plug-in;
    - v1.5: Plaits 20/20, Rings 20/20, FX 10/10 without MIDI. The 10 FX cases with MIDI differ, as spec v1.5 intends.
- **Jack takeover:** the code matches `voice.cc` `ApplyModulations` (the `*_patched` flags, the attenuverter curve, `engine_cv_` latched at the trigger, Chiptune/Speech special cases) and `engine_quantizer_` (23 per unit). Section 16a (== DSP) passes.
- **Rings FM curve:** the quartic matches `cv_scaler.cc LAW_QUARTIC_BIPOLAR` 3.3·(2x)⁴, normalized. Measured Note>FM pad +12: 12.000 / 0.750 / 0.094 st at Amt 100 / 50 / 30 %, against 12 / 0.75 / 0.097 expected.
- **No audio-thread allocation:** my LD_PRELOAD counter counts only inside `process()`. It saw 0 allocations over about 1.2 M blocks, with random automation of every parameter, chords, pressure, transport jumps and 0-sample blocks (v1.4 and v1.5).
- **CPU:** plausible. Plaits VA 8 voices at 44.1 k: v1.3 2.0–2.3 %, v1.4 1.9–2.3 %, with 6 LFO jacks + ADSR 2.1–2.4 %. Rings Modal poly 4: 1.4 % → 1.6 % with 5 jacks.

## Findings

1. **Strip → chord lags behind note-on (Plaits chord engines).** The latch reads the *smoothed* CC1 (`modWheelLp_`, about 25 ms time constant).
   - A note that arrives with a strip jump to chord 8 plays the old chord (matches chord 0 at −206 dB).
   - Notes 10–60 ms later play intermediate chords. At 120 ms they're right.
   - A player who moves the strip and then hits a pad gets the wrong chord. Use the unsmoothed CC1 for chord steps.
   - `striplag.py`. Same on v1.5.
2. **v1.5 FX, owner-audible consequence:** MIDI pitch holds only while a key is held. A 50 ms pad tap struck with an input hit rings at C4, then drops two octaves to the Note knob (C2) about 50 ms later. Held 800 ms, it stays at C4 until release (`fx15b.py`). This is built as spec v1.5 asks, and it is the module's V/OCT-unplugged behaviour. But Maschine pads send short notes, so the owner should hear this before it's settled.
3. **Stepped Note with a negative Amt is asymmetric** (`noteSteps` uses `floor`). At +50 % the first move is on pad 3; at −50 % it's already on pad 2. This was checked through the CV path (`note2.py`). Spec: "At 50 %, it takes 2 notes per step." Use truncation towards 0.
4. **"Amt 50 %" means different things on different jacks:**

   | Jacks | Curve | 50 % gives |
   |---|---|---|
   | Plaits Timbre / Morph / FM | `voice.cc` | 0.24× (Plaits Note>FM pad +7 at 50 % = 1.66 st) |
   | Plaits Harmonics / Model / Level, Rings non-FM | linear | 0.5× |
   | Rings FM | quartic | 0.06× |

   Each is defensible. The designers should know before writing help text; the module uses a quadratic law on Rings' other attenuverters.
5. **Note-name convention, for device test 7:** the plug-in names MIDI 48 "C3" (C−1 = 0), so 127 is "G9", not the spec's "G8". If Maschine labels MIDI 60 "C3", its labels and the plug-in's are an octave apart, as is Note Base's default. Confirm on the device together with test 7.
6. **Synced LFOs aren't bit-exact across host block sizes.** The phase re-locks to the song position every host block. The residual is −28 to −84 dB re signal between 128- and 4096-frame blocks; Free-rate and Phase-Note LFOs are bit-exact. This is the same design as Random Mod, and the song-position lock and locate work (my check on a Level-jack square: falls at 0.1/0.6 s, rises at 0.35/0.85 s; after `--jump 1.0:4.0` the edges move to 1.25/1.5 s). It's only worth noting because NOTES says "block size doesn't change the output".
7. **Fallback build:** inserting Patch shifts every later page by one slot, so the jacks straddle pages. This is harmless, since the fallback assumes only page 1 is visible. The FX's Patch takes slot 8 and Input leaves; the spec says it replaces Input (slot 7). This is a spec-text nit.

## Nits

- The `PVoiceParams.h` header comment still says "22–48 new … 49: Patch". It's now 22–52, and Patch is 53.
- Test 17a: with MIDI, the detected strums fall on different hit times (1.125, 1.625 …) from the run without MIDI (0.875, 1.375 …). The test only counts strums; say why the times move, or check them.
- Mode ADSR at the default Decay 50 %: the LPG tail swamps Env Rel. A 20 ms release still rings at −3 dB per 70 ms. The spec says so, but the default makes Env Rel look broken. The designers could suggest a lower Decay for this mode.

## Checks I ran

| Check | v1.4 | v1.5 |
|---|---|---|
| `bitidentity_v14.sh` | 301/301 | 289/289 + 12 by design |
| `plugin_checks.sh` ×3 (includes validator 47/0 ×3, glibc ≤ 2.34 / no VEX/BMI / NEEDED / exports, perturbed heap + valgrind section 0, sections 13–17) | all pass, logs identical | all pass, logs byte-identical |
| v1.3-save fuzz into the new build | 75/75 | 50/50 (MIDI FX cases differ by design) |
| Own host: dlopen/dlclose cycles, rates 22.05–192 k, blocks 1–4096, random automation of all params, chords, 0-sample blocks, setProcessing toggles, state fuzz (random, bit-flip, truncate, NaN/Inf, other versions), state round trip | 0 non-finite, 0 round-trip errors, 0 RT allocations | same |
| Perturbed heap (`MALLOC_MMAP_THRESHOLD_=200000000 MALLOC_PERTURB_=165`) in own host | clean | clean |
| valgrind (own host, 3 / 2 plug-ins) | 0 errors | 0 errors |
| Fallback build `out/page1`: validator, check_so | 47/0 ×3 | 47/0; 17d Tremolo == by hand |
| Behaviour (scripts in `/tmp/rev3/scripts`): ADSR Mono retrigger from current level / Legato no retrigger / release vs LPG Decay; Note continuous mapping (bit-exact = Velocity k/15, clamped); Model Note ±steps; Pitch Fixed (G2/C6 exact, Tune and FM Note on top); Rings Fixed; LFO sync + locate; FX Strum / pitch after release; FM quartic | as above | as above |
| Web (copy in `/tmp/rev3/…/web`): `fidelity.py` | 27 cases, numbers as NOTES, console errors none | 28 cases, the same |
| Web: `smoke.js` | no errors | no errors |

My own extra jack-UI probe script timed out. That's my script, not the page; the jack UI was otherwise only covered by the builder's checks.

Previous blockers stay fixed: B1 (zeroed DSP state, perturbed heap section 0 and my runs) and B2 (chords, section 14).

**Not verified:** anything on the device, and the web page on a real phone.

## Bugs / Open tasks / Next up (outside this work)

- **Bug (pre-existing, v1.3 too):** Plaits peaks above full scale at host rates other than 48 kHz under random automation with 1-frame blocks.
  - With the same random sequences: v1.3 up to 1.63 at 88.2 k and 1.38 at 44.1 k; v1.4 up to 1.49 and 1.14.
  - At 48 kHz it's ≤ 1.000 in both.
  - NOTES' "no clipping is possible at any setting" holds only at 48 kHz.
  - Likely the resampler; I didn't isolate a single setting.
- **Open task (process):** spec v1.5 and the v1.5 build landed while the review was running. Freeze the tree when a review starts, or say which hash is under review.
