# Review 4: Plaits / Rings / Rings FX, the Pitch Hold round (2026-12-19)

Reviewer: independent. I didn't build this work and didn't write REVIEW.md, REVIEW2.md or REVIEW3.md. I reviewed a copy in `/tmp/rev4/` and the only file I changed in the tree is this one.

**The tree I reviewed:** build `fac931ba1443b317`, web `41e8d526f2b3b026`, archive `0455dd53e2a9f7c4`. I recomputed all three on my copy and they match. The live tree was still at the same hashes when I finished.
- The archive unpacks to exactly `dist/VST`.
- A clean rebuild of my copy (`cmake --preset maschine-plus-zig`) gives the same .so bytes as the dist: `dcef9839…`, `8a827bbe…`, `86e2d16f…`.
- The web snapshot matches the build sources, and rebuilding `mi.wasm` from it gives the same bytes as the shipped `site/mi.wasm` (`54f8d664…`).

## Verdict: **BLOCKED**: one blocker. It is old (in v1.3 too), not caused by this round.

Everything this round was asked to do is done and checks out: REVIEW3 B1 and findings 1 and 3, Pitch Hold, the overshoot claim, and no regressions. The blocker turned up during the regression fuzz.

## Blocker

**B1. Rings FX can output NaN (not-a-number samples), and once it does it stays broken until the plug-in is reset. It's reachable with ordinary knob settings.**

- **Repro, on the dist:** Model FM Voice, Input +9 dB or more, and a 0 dBFS 220 Hz sine as input.
  - At 44.1 kHz with 64-frame blocks: +6 and +8 dB are fine; +9, +10, +11 and +12 dB all give NaN.
  - Full-scale noise bursts give NaN from +12 dB; a 0 dBFS kick from +18 dB.
  - The other five models stay finite up to +24 dB.
- **It's permanent.** With Input automated back down to +0 dB at 1.0 s and the model switched to Modal at 1.5 s, 100 % of the samples after 1 s are still NaN.
- **Mix 0 % doesn't save it.** Fully dry still outputs NaN, because NaN × 0 is NaN. Inside Maschine+ this could silence the group or the master.
- **Not a regression.** v1.3 (`out/baseline-v13`) and v1.5 (the REVIEW3 dist) fail the same way.
- **The fuzz found it.** My host's state fuzz gave non-finite output on seeds 2 and 7 for this build, and on seeds 6 and 12 for v1.5. I narrowed seed 2 down to a single saved state with Damping 0, then to plain parameters: Model FM Voice plus a hot Input.
- **Cause.**
  - The module's codec clips its input at full scale. The plug-in doesn't, so after the Input gain the FM Voice's envelope follower sees values far above 1.
  - In upstream `fm_voice.cc`, `fm_amount_` then grows without bound.
  - That pushes the coefficient of `ONE_POLE(gain_, gain, 0.005f + 0.045f * fm_amount_)` past 2. The filter becomes unstable, runs off to inf, then to NaN, and the NaN stays in the DSP and DC-filter state.
- **Fix (module-faithful, in the shim, not upstream).** Clip the exciter input to ±1 after the Input gain, as the module's codec would. In `ResonatorEngine.cpp` (~line 244):

  `const float sample = std::clamp(0.5f * (inLeft[s] + inRight[s]) * gain, -1.f, 1.f);`

  - I tried this on a scratch copy (not in the tree). All the cases above came out finite, and fuzz seeds 2, 6, 7 and 12 gave 0 non-finite samples.
  - It changes nothing while |input × gain| ≤ 1. The builder still needs to re-run `bitidentity_v14.sh` to confirm.
- **Test to add:** FX FM Voice with a 0 dBFS sine at Input +24 dB must give finite output, plus a few state-fuzz seeds. Optionally, also reset the DSP if a block comes out non-finite.

## What was asked: checked

1. **REVIEW3 B1 (a strike used the previous note's Note and Velocity): fixed.**
   - My own renders, Rings and Rings FX, Modal. The same second note after velocity 1 vs 0.1 (Vel>Brt, Vel>FM) and after C5 vs C4 (Note>Brt, Note>Struct): −190 to −201 dB, i.e. identical. REVIEW3 measured centroids 1942 vs 681 Hz; I now get 792/792 Hz.
   - FX with the Note knob on C4, so the jack isn't clamped: Brt, Struct and Pos are identical on Modal and String.
   - The other models still show some dependence on what was played before. That's inherent: it shows up just as much with no jack at all (first note C6 vs C4, no jacks: Sympathetic +5.3 dB, String +2.6 dB, Sym Chord +6.6 dB residual). The causes are the exciter's random state, the sympathetic strings' tails, and FM Voice's free-running phase. On FM Voice, Vel>FM gives a +4 dB waveform residual but the magnitude spectra agree to −32 dB and the envelope to 0.4 dB, so only the phase differs. Not a bug.
2. **Finding 1 (strip chords lag): fixed.**
   - A Plaits note played together with a strip jump, and 5 or 30 ms after it, equals Harmonics set on chord 8 (engine 6 −194 dB, engine 14 −204 dB).
   - Rings: a Peace model is identical (−225 dB). Sym Chord is −62 dB, which is sympathetic-string state, not the chord.
3. **Finding 3 (stepped Note with a negative Amt): fixed.** Model Src Note at −50 % moves on the same pads as +50 % (pad 3 and 4 = −1, pad 5 = −2), measured by spectral match against the engine knob (−48 to −104 dB). At −100 % it steps on every pad.
4. **Previous blockers stay fixed.**
   - REVIEW B1, zeroed DSP state: section 0 (perturbed heap + valgrind) passes, and so do my own perturbed-heap and valgrind runs.
   - REVIEW B2, notes played together strike together: section 14, and the fidelity chord case.

## Pitch Hold: as the owner asked

- **Behaviour.** My own renders: input hits every 0.5 s, the Note knob on C2, 50 ms MIDI taps, classified by spectral match against Note-knob reference renders.
  - **On (default):** C4 holds after release until the next note (E4), and the Note knob applies before any MIDI.
  - **Reset:** `--reactivate` goes back to the Note knob, then the next tap takes over.
  - **Off:** back to C2 when the key is released. A held key keeps C4 until it's released.
  - **Automated changes:** On→Off mid-session goes back to the knob.
  - Same result at 44.1 and 96 kHz, with blocks of 1, 37 and 4096 (held 262 Hz vs 65 Hz).
- **No MIDI:** On == Off, sample for sample. Default == explicit On.
- **State.**
  - Off saved, then loaded, reads Off and renders identically to the parameters set directly.
  - A v1.5 save and a v1.3 save, neither with row 44, load as **On**. A v1.5 save renders identically to explicit On.
- **IDs.** `--show-params` for v1.5 vs now: Plaits and Rings unchanged. Rings FX only appends `44 Pitch Hold = On`. The fallback build moves FX Patch to 45; it never shipped.
- **Web.** The knob is on Rings FX page 6/6, after the FM jack (screenshot `/tmp/rev4/w/fx-last-page.png`). Fidelity has a Pitch Hold Off case, and the default-On MIDI case matches native at −416 dB.

## The "Plaits over full scale at non-48 kHz" claim: verified, not a bug

I built an instrumented scratch copy that dumps the 48 kHz signal going into the resampler and the host-rate signal coming out. Then I used REVIEW3's repro (88.2 kHz, 1-frame blocks, seed 5).

| Case | 48 kHz peak | Output peak | Independent Kaiser-sinc resample of the dumped 48 kHz stream |
|---|---|---|---|
| 1 | 1.0000 | 1.2548 | 1.2358 (residual −31.5 dB vs the plug-in) |
| 2 | 1.0000 | 1.4996 | 1.4188 (residual −35.1 dB) |

- At 44.1 kHz with three seeds, the 48 kHz stream is always ≤ 1.0000 and the outputs reach 1.08–1.09.
- So the overs are inter-sample peaks of content that's clipped at full scale. The builder's claim holds.
- **For the owner:** Maschine+ runs at 44.1 kHz, so loud Plaits patches can leave the plug-in a few dB over 0 dBFS. Maschine's float mixing carries that. This is in the spirit of "let em clip".

## Regressions: none

| Check | Result |
|---|---|
| `plugin_checks.sh` ×3 (sections 0–18: validator 47/0 ×3, glibc ≤ 2.34, no VEX/BMI, NEEDED libm/libc/ld, 3 exports, perturbed heap + valgrind) | all passed; the three logs are byte-identical |
| `bitidentity_v14.sh` | 289/289 identical, plus the 12 FX+MIDI renders that differ by design |
| ctest | 2/2 |
| Fallback build `out/page1`: validator | 47/0 ×3 |
| Own host (REVIEW3's `t3` harness: I read it and recompiled it in `/tmp/rev4/host`): dlopen/dlclose ×6, rates 22.05–192 k, blocks 1–4096, 0-sample blocks, setProcessing toggles, random automation of every parameter, notes/chords/pressure/bend, transport jumps, state fuzz (~3600 states per run), state round trip | 0 round-trip errors and **0 allocations inside process()** on every run. Non-finite output: Rings FX only; that's B1 |
| The same under `MALLOC_PERTURB_` and a high mmap threshold | clean (apart from B1) |
| valgrind, own host, all 3 plug-ins | 0 errors |
| Fixed 44.1 kHz, blocks 1 / 128 / 4096 | finite, 0 allocations |
| Web `fidelity.py`, on my copy with paths patched | 29 cases, no console errors. 48 kHz Plaits 100 % identical; the rest −122 to −445 dB |
| Web `smoke.js` | no errors, no horizontal scroll at 390 / 1440 |
| Web probe, both widths | the sound dialog shows on first visit and not again after a reload (stays on). Only one plug-in switcher is visible (`#nav`, 3 tabs); `#dk-pl` is hidden; no other plug-in selector |

No design gate or Impeccable detector exists in this project (web NOTES says so). The only visual change is one knob in the existing knob grid. I checked it by screenshot.

## Findings

1. **Spec-text lag (not blocking).**
   - `params-spec.md` v1.5 doesn't mention Pitch Hold. Its change ask #1 still says "MIDI only takes over pitch while a note is held, then Note returns", which is now the *Off* setting, not the default.
   - It needs: the page 6 row, the default On, the old-save default, the Note source keeping the held note while On (`haveNote` includes `pitchHeld`), and a changelog line.
   - `owner.md` has the decision verbatim. Under CLAUDE.md rule 2 it should go into the spec next.
2. **INSTALL.md's on-device test has no Pitch Hold step.** The owner asked for the knob in order to choose by ear. Add a step: short pad taps with Pitch Hold On, then Off.
3. **Pitch Hold remembers across Off.** Playing a tap while Off, then turning Pitch Hold On later, brings back that old pad's pitch (measured: C4 returns at the next hits). It's consistent with "hold the last pad", but the help text should say so.
4. **Chords in Rings and Rings FX.** All notes of a chord that start in the same block use the first note's Note and Velocity jack values. The builder documented this. It's unavoidable, because Rings' controls are shared across voices.

## Nits

- On String, the first 24 samples of a strike ramp brightness from the previous block's value: Vel>Brt shows a −45 dB residual. That's upstream's `ParameterInterpolator`, module-faithful.
- REVIEW3's "0 non-finite" only covered its own seeds. NOTES repeats it. Correct it once B1 is fixed.

## Bugs / Open tasks / Next up (outside this round; I didn't edit NOTES or the backlog)

- **Bug:** B1 above, present since v1.3.
- **Open task:** update the spec for Pitch Hold (finding 1), and add the INSTALL step (finding 2).
- **Next up:** add the hot-input / NaN test and a few state-fuzz seeds to `plugin_checks.sh`, so this class of bug is caught.

**Not verified:** anything on the device; the web page on a real phone.

Scripts: `/tmp/rev4/s/` (`b1.py`, `b1fx.py`, `b1rand.py`, `b1m3.py`, `strip.py`, `strip2.py`, `neg2.py`, `ph2.py`, `isp.py`, `min.py`, `statebisect.py`). Host: `/tmp/rev4/host/` (`t3`, and `t4`, which dumps the state at the first NaN). Logs: `/tmp/rev4/pc1-3.log`, `bitid.log`, `w/t3.log`, `w/fidelity.out`, `w/smoke.out`.

---

# Round 2: the REVIEW4 fixes (delta review)

**Tree I reviewed:** a copy in `/tmp/rev5/`. Build `482288db2c433fbe`, web `66fa5446fb58c0ef`, archive `fef766f3e3e4891e`, all recomputed and matching.
- The archive unpacks to exactly `dist/VST`.
- A clean rebuild of my copy gives the same .so bytes as the dist: Plaits `dcef9839…` (unchanged), Rings `265dfd8b…`, RingsFX `f57b509b…`.
- The web snapshot matches the build sources. Rebuilding `mi.wasm` gives the shipped bytes (`44875b65…`).

**What changed since round 1:**
- `ResonatorEngine.cpp/.h`: the input clamp, the recovery guard, the test hook.
- `ResonatorPlugin.cpp`: host input sanitised; the same in `web_glue.cpp`.
- `mi_render` clamps its input too; `bitidentity_v14.sh`, `plugin_checks.sh` §15 and §19, INSTALL E2.

## Verdict: **PASS**

**B1 is fixed.**
- My round-1 repro now comes out finite: FM Voice, a 0 dBFS sine at 44.1 kHz with Input +12 dB, and the latching case (+24 dB, then 0 dB, then Modal).
- The model × input sweep is all finite: 3 inputs × 6 models × −24 / +12 / +24 dB, then +24 dB again.
- My fuzz seeds that produced NaN (2, 6, 7, 12) and four more: 0 non-finite.

**The guard can't fire on normal content.**
- It only acts when the DSP has already produced a non-finite sample. Since the clamp, the DSP can't do that from finite input.
- I checked this with an instrumented scratch copy that logs every time the guard fires:
  - 0 fires over 12 fuzz seeds × 4 cycles each, on Rings and Rings FX. Those runs cover random automation, rates of 22.05–192 kHz, blocks of 1–4096, and state fuzz.
  - 0 fires over 108 hot-input FX renders (Input −24 / 0 / +24 dB, Damping 0 / 1, Brightness 1).
  - The test hook does make it fire, which confirms the logging works.
- When the guard does fire, the cost is one 24-sample block of silence (0.5 ms) plus a reset of the engine, as setActive does.
  - FX: 24 zero samples.
  - Rings: the ringing note is cut, since the reset clears it.
  - Before the NaN, the output is identical to a clean render.
- It runs without allocating: `PartState` is rebuilt in place (placement new), and `rt_allocs` stays 0.

**The test hook is inert unless set.**
- `getenv` is called only in the `Engine` constructor. The engine is a plug-in member, so that runs at instantiation, never on the audio thread. `reset()` doesn't read it.
- While it's unset, `testNanAtBlock_ = -1` and the counter never advances.
- Proof: `bitidentity_v14.sh` gives 283/283 identical without the variable set.

**The 6 changed renders are explained, and the explanation is correct.** My own computation on the test's input:
- At 48 kHz, peak × gain is 0.858: nothing to clip, and those renders stay identical.
- At 44.1 kHz the samples are ≤ 0.84, but my Kaiser resample to 48 kHz peaks at 1.12, with 7 samples above 1. The builder's 1.34 comes from SpeexDSP; it's the same effect.
- So only the 44.1 kHz hot-input cases can change, and the 0 dB-input FX cases at 44.1 kHz stay identical.

**Regressions: none.**

| Check | Result |
|---|---|
| `plugin_checks.sh` ×2 (validator 47/0 ×3; glibc ≤ 2.34, no VEX/BMI, NEEDED, exports; perturbed heap + valgrind §0; §19 new) | passed both times; the logs are byte-identical |
| `bitidentity_v14.sh` | 283 identical, 0 different, + 12 v1.5 by design, + 6 from the clip. The 2 negative controls differ, as they should |
| ctest | 2/2 |
| Own host, all 3 plug-ins: clean, perturbed heap (`MALLOC_PERTURB_`), valgrind | 0 non-finite, 0 round-trip errors, **0 allocations inside process()**, 0 valgrind errors |
| Web `fidelity.py` (my copy, paths patched) | 30 cases, no console errors. The new "FX FM Voice, Input +24 dB" case is 100 % identical |
| Web `smoke.js` | no errors. The dialog shows on first visit and not after a reload; no horizontal scroll at 390 / 1440 |

**Spec v1.6** covers Pitch Hold (id 44, default On, page 6), the input clip, and the changelog. That closes round 1's finding 1. INSTALL E2 adds the Pitch Hold step by ear, which closes finding 2.

**Nits (not blocking):**
- The spec doesn't say two things that INSTALL E2 and NOTES do: with Pitch Hold On, the Note source keeps the held note's value after release; and switching On brings back a pad played while it was Off. It also doesn't say that old saves load as On.
- `ResonatorEngine.h:203`: the `nonFiniteResets_` comment is stuck on the end of the `testNanAtBlock_` line.
- §15 no longer shows the FX Clip cutting anything, because with the input clipped there's nothing over full scale to cut. Rings' Clip test still covers the code path, which both plug-ins share.

**Not verified:** anything on the device.

Scripts and logs: `/tmp/rev5/` (`pc1.log`, `pc2.log`, `bitid.log`, `w/fidelity.out`, `w/smoke.out`; the instrumented guard build is in `rb/`).
