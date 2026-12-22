# Plates / Frings / Frings FX for Maschine+ — builder notes

**Renamed 2026-12-21** (owner: "Change names of. plaits to plates, and rings to frings", "Frings FX",
"Everything, IDs too"): Plaits → **Plates**, Rings → **Frings**, Rings FX → **Frings FX**, with new
class IDs. Sections written before then use the old names for the same plug-ins; see "Names".

Updated 2026-12-19 (Review 4 round; spec v1.5 + Pitch Hold). Status: **spec v1.5 = v1.4 build + 3 changes; spec v1.4 (jacks, LFOs, ADSR, Note source, Pitch,
JON chords, FX Strum/Follower, page-1 Patch fallback) implemented, plus the owner's Level jack
(2026-12-19); with every new control at default the output is bit-identical to v1.3; all checks
pass on the build machine.** Nothing has run on a Maschine+ yet —
"verified" below means verified on the build machine (x86-64 Linux, glibc 2.39). The owner's
on-device test is in INSTALL.md.

## What's built

| Bundle | Name (test build) | What | Buses | Rows |
|---|---|---|---|---|
| `Plates.vst3` | Plates | Plaits as an instrument, Mono/Legato/2/4/6/8 voices | events in → stereo out | 53 (+ Patch in the fallback build) |
| `Frings.vst3` | Frings | Rings as an instrument, one Rings with its own polyphony 1–4, incl. the 6 Peace models | events in → stereo out | 44 (+ Patch) |
| `FringsFX.vst3` | Frings FX | Rings as an effect, host audio = exciter, dry/wet | stereo/mono in + events in → stereo out | 45 (+ Patch) |

- Ready to copy: `dist/VST/*.vst3`, archive `dist/plates-frings-wip.tar.gz` (rebuilt after the 2026-12-21 rename). Each bundle
  carries LICENSES.md and the full third-party license texts in `Contents/Resources/`.
- Vendor "WIP Lab". Names, class IDs: **not frozen** (owner decision pending; class IDs and state
  magics changed from the provisional build, so nothing saved with that build loads).
- Owner decisions built in, each switchable in one place:
  - Random Mod IN (all three) — to remove, delete the 5 rows from the tables.
  - Peace models in Frings — `ResonatorConfig.h kPeaceInInstrument` (confirmed yes).
  - Names/vendor — `PVoiceConfig.h`, `ResonatorConfig.h`.

## Layout

Since 2026-12-21 the shared code is in `core/`; **`STRUCTURE.md`** explains the layout, the rules
and how to add a plug-in. Short version:

```
CMakeLists.txt, CMakePresets.json   preset maschine-plus-zig (used), maschine-plus (NI SDK, untested)
toolchain/                          zig wrappers + CMake toolchain file (glibc 2.35, x86_64_v2)
cmake/                              lab_add_plugin, lab_add_param_export (NI-derived, "Modified" notes)
core/dsp       lab::dsp             NI's DSP building blocks (header-only)
core/params    lab::params          the table format (ParamTable), PluginInfo, JSON export; no VST3
core/engine    lab::engine          RateAdapter, VoiceAllocator, Modulation, Wander, Transport, Controls,
                                    DryWetMix, SharedRows; no VST3 (namespace lab::mi)
core/vst       lab::vst             ParamEffect, State, NoteEffect, NotePlugin, Factory, DsoFinalize, exports.map
upstream/CMakeLists.txt             Plaits, Rings, Marbles' lag processor, stmlib, SpeexDSP; unmodified
plugins/pvoice/                     PVoiceConfig.h, PVoiceParams.h (THE table + PluginInfo), PVoiceEngine.*,
                                    PVoicePlugin.cpp, ExportParams.cpp
plugins/resonator/                  ResonatorConfig.h, ResonatorParams.h (THE tables), ResonatorEngine.*,
                                    ResonatorPlugin.cpp (built twice), ExportParams.cpp
tools/                              vst3render (NI, + transport options), mi_render (upstream reference harness),
                                    check_so.sh, pitch.py, compare.py, steps.py, wavstats.py (NI), package.sh
tests/                              common_tests (NI), mi_tests, param_tables/ (exported tables, checked by
                                    ctest), plugin_checks.sh, bitidentity_*.sh
INSTALL.md                          for the owner: install + 10-minute on-device test
```

Conventions: NI's example project (CMake `lab_add_plugin`, a `lab::params::ParamSpec` table with
row index = parameter ID, `ParamEffect` and its state format, Zacken/Spur plug-in shape). Upstream
Mutable code is compiled in place, never edited (`-DTEST -O2`, as upstream's desktop builds).
Entries below dated before 2026-12-21 use the old paths (`common/mi` = `core/engine` or `core/vst`,
`common/vst` = `core/vst` or `core/params`).

## Toolchain (Phase 1, unchanged — summary)

NI's SDK installer host is blocked here (HTTP 403 from the sandbox proxy), so the plug-ins are
cross-built with zig 0.17.1 (`-target x86_64-linux-gnu.2.35 -mcpu=x86_64_v2`, libc++ static).
Two zig-specific fixes are linked into every plug-in: `DsoFinalize.cpp` (runs static destructors on
`dlclose`; without it the host crashes at exit — reproduced with NI's own moduleinfotool) and an
export map + `-Bsymbolic` (only the 3 VST3 entry points visible). Also `--gc-sections` now.

Checks on the current binaries (`tools/check_so.sh`, every run of `tests/plugin_checks.sh`):

| | Plaits.so | Rings.so | RingsFX.so |
|---|---|---|---|
| newest GLIBC symbol | 2.34 (≤ 2.35 ✔) | 2.34 | 2.34 |
| VEX/EVEX, ymm/zmm, BMI/LZCNT/ADX | 0 / 0 / 0 of 117 478 | 0 / 0 / 0 of 98 705 | 0 / 0 / 0 of 99 361 |
| TZCNT (= REP BSF on the Atom, safe; see check_so.sh) | 6 | 6 | 6 |
| NEEDED | libm, libc, ld-linux-x86-64 | same | same |
| exports | GetPluginFactory, ModuleEntry, ModuleExit | same | same |
| Steinberg validator | 47 passed / 0 failed | 47 / 0 | 47 / 0 |

sha256 of the .so (first 16 hex), Pitch Hold round: Plaits `dcef9839dc4427da`, Rings `8a827bbe366c67d7`, RingsFX `86e2d16f2c1f7856`
(Review 3 round: Rings `0233a35bd848ae66`, RingsFX `2461dc421a2549ef`)
(v1.5: `428fcf5636c3197f`, `2d7fa7e7d88770da`, `4e0777b300e32904`)
(v1.4: `41dd3dddbb65d1f9`, `5e5e67af2cc42860`, `dd417d513faeb30c`)
(v1.3: `83d7aeb61e208f39`, `2056685121698452`, `d0492d015e063479`; kept in `out/baseline-v13/`).

## Review 4 round (REVIEW4.md, 2026-12-19)
**Current tree (hand-back):** build tree `482288db2c433fbe`, web tree `66fa5446fb58c0ef`, `dist/plaits-rings-wip.tar.gz`
`fef766f3e3e4891e`; .so: Plaits `dcef9839dc4427da` (unchanged), Rings `265dfd8b017ef3a7`, RingsFX
`f57b509ba4d40612`. Recompute as under "Review 3 round". Checks: validator 47/0 × 3 (+ `out/page1`),
binary checks (glibc ≤ 2.34, no VEX/BMI, TZCNT 6), `plugin_checks.sh` 3/3 identical logs (sections
0–19), ctest 2/2, `bitidentity_v14.sh` 283/283 (+12 v1.5, +6 codec clip), web fidelity 30 / smoke clean.
**B1 fixed: Rings FX NaN on hot input** (since v1.3: FM Voice + Input ≥ +9 dB + a 0 dBFS sine
→ NaN for good, even at Mix 0 %).
- **Input clip (module codec):** `plugins/resonator/ResonatorEngine.cpp`, FX input loop:
  `sample = clamp(0.5·(L+R)·Input gain, −1, 1)` before the noise gate. Nothing changes while
  |input × gain| ≤ 1. `tools/mi_render` clips its `--in` the same way (it feeds the DSP like the
  module), so the fidelity tests compare like with like.
- **Recovery guard:** `ResonatorEngine.cpp`, right after the DSP calls of each 24-sample DSP block,
  before Clip and the DC blocker: if any OUT/AUX sample is non-finite, that block is output as
  silence and `Engine::reset()` runs (the same reset as setActive: DSP re-constructed, DC blocker,
  follower, queue, ADSR). So NaN/inf can't latch. Counted in `nonFiniteResets_` (diagnostic).
  Both Rings and Rings FX. With the input clip it never triggers on finite input; it's the backstop.
- **Host input:** `ResonatorPlugin.cpp` render(): a non-finite host input sample becomes 0 before
  the input resampler and the dry path (else it latches in the resampler and leaks through Mix).
  Web: the same in `web/src/web_glue.cpp`.
- **Test hook:** `LAB_TEST_NAN_AT_BLOCK=n` (env, read once in the constructor, like
  `LAB_TEST_WANDER_SEED`) puts a NaN into the DSP input at DSP block n, to exercise the guard.
- **Changed renders (bitidentity_v14.sh):** 283/283 identical, plus the 12 FX+MIDI (v1.5), plus
  **6 by this fix**: Rings FX, 44.1 kHz host, Input +4.8 dB on noise bursts, all 6 models. Their
  samples are ≤ 0.86 × gain, but the 44.1 → 48 kHz input resampling reconstructs inter-sample peaks
  up to ~1.34, which the codec clip now cuts. The same case at 48 kHz (no resampling) is identical.
- **Section 15 changed:** the FX Clip test fed clicks of 16 (+24 dB) and expected the DSP over full
  scale. With the codec clip they reach the DSP as 1.0, and Rings FX stays below full scale (−10
  dBFS there; full-scale squares at the resonance reach 0.99): Clip has nothing to cut in the effect
  (kept as a guard). The test now checks plug-in == DSP fed the clipped input, and Clip On == Off.
- **Tests (section 19):** the reviewer's repro (FM Voice, 0 dBFS sine, Input +9/+12/+24 dB, 64-frame
  blocks): finite (−2.5…−2.2 dBFS); +24 dB then Input 0 dB and Modal: finite and sounding. Sweep:
  6 models × sine/full-scale noise × −24…+24 dB, Damping 0: 84/84 finite. Guard: a NaN forced into
  the DSP input → identical to the clean render before it, finite after, level back within 0.1 dB.
  Host NaN/inf input at 44.1 and 48 kHz, Mix 50 %: finite, still sounding.
- **Reviewer's fuzz seeds** (`/tmp/rev4/host/t3 RingsFX.so 6 <seed> 300`, not in the tree): seeds 2,
  6, 7, 12: 0 non-finite (the Pitch Hold round's dist: 23 and 208 on seeds 2 and 7). The earlier
  "0 non-finite" in this file only covered REVIEW3's own seeds; it held for those seeds only.
- **Finding 2:** INSTALL test **E2** (Pitch Hold On vs Off by ear, short taps). **Finding 3:** help
  text (web knob note, INSTALL E2): turning Pitch Hold On later brings back the last MIDI pitch, even
  one played while it was Off (the plug-in remembers the last MIDI note until a reset).
- Findings 1 (spec lag) and 4 (chords share jack values): for the designer / already documented.

## Pitch Hold round (owner, after Review 3 finding 2, 2026-12-19)
**Tree at that hand-back (reviewed by REVIEW4):** build tree `fac931ba1443b317`, web tree `41e8d526f2b3b026`, `dist/plaits-rings-wip.tar.gz`
`0455dd53e2a9f7c4`; .so: Plaits `dcef9839dc4427da` (unchanged), Rings `8a827bbe366c67d7`, RingsFX
`86e2d16f2c1f7856`. Same recompute commands as under "Review 3 round". Checks: validator 47/0 × 3
(+ `out/page1` 47/0 × 3), `plugin_checks.sh` 3/3 identical logs (sections 0–18), ctest 2/2,
`bitidentity_v14.sh` 289/289 (+12 by design), web fidelity 29 cases / smoke clean.
Owner: "Make the a b decision a knob choice". Built as the coordinator specified:
- **Rings FX `Pitch Hold`** (Off / On, **default On**), **ID 44**, the last row (page 6, after the
  FM jack). Saved in the state like every parameter; a format-2 save without it loads as On.
  - **On:** after a MIDI note, its pitch stays after release until the next MIDI note (a
    sequencer holding V/OCT); the Note knob applies before any MIDI and again after a reset
    (setActive / setProcessing). That memory is explicit now: it only acts with this knob On.
    Turning On later brings back the last MIDI pitch, even one played while Off (REVIEW4 f3).
  - **Off:** spec v1.5 as built: back to the Note knob when the last key is released.
  - Strumming is unchanged either way (the Strum knob decides; MIDI notes add strums).
- Code: `plugins/resonator/ResonatorEngine.h` (`kRolePitchHold` appended after `kRolePatch`,
  default 1; member `fxMidiPlayed_`), `ResonatorEngine.cpp` (`reset` clears it, `noteOn` sets it;
  `pitchHeld` feeds `midiPitch` and `haveNote`), `ResonatorParams.h` (`kFxPitchHold = 44`,
  `kOffOnNames`, the row). **Fallback build only:** FX Patch moves from 44 to 45 (it never shipped;
  no existing id moves in the default build).
- Bit-identity: everything without MIDI stays identical to v1.3 (289/289); FX + MIDI differs from
  v1.5 by design (default On).
- **Rings instrument:** no such issue. It has no Note knob to return to: a note's pitch stays until
  the next note whatever note-offs do (measured: a 50 ms tap on C5 still rings at C5 1–2 s later), i.e.
  it already behaves like Pitch Hold On. Not changed.
- Tests: `plugin_checks.sh` 18d (On keeps C4 two octaves above the Note knob after a 50 ms tap, Off
  goes back; without MIDI On == Off sample for sample; the value survives a state round trip); 17b
  now sets Pitch Hold Off; 18a's FX cases use Off (with On, the steady noise input keeps exciting
  the first note's pitch until the second note, by design).
- Web: Pitch Hold knob on Rings FX page 6, role 51 in the worklet (Rings instrument: default 1,
  unused); fidelity case "FX Pitch Hold Off, MIDI note + input hits". **index.html edited in
  place** (the coordinator's hidden `#dk-pl`, header Sound button and `#snd-ask` dialog with
  `ml-sound` are kept); `tools/smoke.js` / `shots.js` now answer the dialog (`#snd-yes`) and use the
  top tabs (`#nav [data-pl]`), and smoke.js checks that the dialog shows on first visit and not
  after a reload (remembered "on").

## Review 3 round (REVIEW3.md, 2026-12-19)
Starting tree: the v1.5 round (dist `428fcf56…`, `2d7fa7e7…`, `4e0777b3…`). Defaults stay
bit-identical to v1.3 (`bitidentity_v14.sh`: 289/289, + the 12 FX+MIDI renders changed by v1.5).

- **B1 fixed (Rings, Rings FX): a strike used the previous note's Note / Velocity.**
  `plugins/resonator/ResonatorEngine.cpp`, source block (~lines 306–345): in a block with a queued
  note, the jacks read that note's pitch (`jackNote`) and velocity (`sources.velocity`) from
  `queue_[queueStart_]` before the jack values are computed; `haveNote` also counts a queued note
  (a tap released before its strum). `sourceNote_` / `lastVelocity_` themselves are untouched, so
  Vel Target Bright and everything else stay bit-identical. With a chord (several notes in one
  block) the jacks read the first one; later blocks read the last (Rings' controls are shared).
  Test `plugin_checks.sh` 18a (reviewer's repro, permanent): the same second note after vel 1 vs
  vel 0.1 (Vel>Brt), after C5 vs C4 (Note>Brt, Note>Struct), Rings and Rings FX: identical (was
  max |diff| 0.68 on the v1.5 dist). Sym Chord: the first chord's sympathetic strings still ring at
  1 s, so the check there is "difference after the 2nd strike ≤ the tail before it" (0.0049 vs
  0.0056; with B1 it was −4.4 dB re peak).
- **Finding 1 fixed: chord steps read the strip's latest value**, not the smoothed one:
  `PVoiceEngine.cpp` `stripChords` (`modWheel_`), and the same in `ResonatorEngine.cpp`
  `stripChordOffset` for Rings' chord models. Steps are whole chords, so smoothing only added lag.
  Test 18b: a note played with a strip jump to step 8 == Harmonics set on that chord (engines 6, 14).
- **Finding 3 fixed: stepped Note with a negative Amt** rounds towards 0 (`common/mi/Modulation.h`
  `noteSteps`): −50 % first moves on pad 3, as +50 %. Positive Amt unchanged. Unit tests in
  `mi_tests`; test 18c (pad 2 at −50 % is still the home engine; pad 3 == the DSP with ENGINE CV
  −1/23). Web page pad labels use the same rule.
- **Finding 2 (FX pitch after a short tap): not changed**, for the owner (built as spec v1.5 asks).
- **Finding 4 (Amt curves per jack): kept**, module-faithful: Plaits Timbre/Morph/FM = voice.cc's
  attenuverter curve (0.24× at 50 %), Rings FM = quartic (0.06×), the rest linear (0.5×). No bug
  seen. Help text should say "Amt 50 %" is not half on every jack.
- **Findings 5–7, nits:** `PVoiceParams.h` header comment fixed (22–52; Patch 53). 17a comment says
  why strum times move with MIDI (the detector strums every other hit of that input; the MIDI strike
  shifts the alternation). INSTALL test 7 asks what Maschine calls MIDI 60 (the plug-in says C4, i.e.
  C3 = 48). Synced LFOs / Random Mod re-lock to the song position at every host block, so with
  synced rates the output is not bit-identical across host block sizes (−28 to −84 dB residual);
  Free and Phase-Note rates are. For designers: Mode ADSR at the default Decay 50 % has a long LPG
  tail over a short Env Rel; suggest Decay ≤ 10 % in help text.
- **Bugs item, "Plaits over full scale at non-48 kHz host rates": not a bug; not changed.**
  Reproduced with the reviewer's host (`/tmp/rev3/host/t3`, 88.2 kHz, 1-frame blocks, random
  automation): 1.50 (seed 5), 1.10 without the setProcessing toggles. An instrumented scratch copy
  (not in the tree) logged the 48 kHz signal going into the resampler: its peak never exceeds 1.000,
  also in the 256 samples before each over. At the 1.50 moment the settings were Pitch fixed (F1),
  Out>Aux 90 %, Mode ADSR, many retriggered voices: voices at the same pitch, in phase, clipped
  (each at 1/8) → a full-scale wave with steep edges. A band-limited reconstruction of such a wave
  has inter-sample peaks above its samples; the resampler is such a reconstruction (as is a DAC at
  48 kHz). SpeexDSP quality 5, 48 kHz → host: worst-case gain for |input| ≤ 1 is 2.24 (44.1 k),
  2.42 (88.2 / 96 k), so 1.5 is within what legitimate ≤ 1.0 content can produce. Larger values
  with the toggles: each reset restarts the voices from silence into full-scale content (a step).
  Default settings stay ≤ −0.4 dBFS (section 7). Fixing it would mean a limiter or less gain;
  that's a level decision for the owner, not a bug fix.

**Tree under review next (frozen at hand-back; historical: the paths below are the pre-repo working folder `/home/claude/mplus`, kept as recorded):** build tree hash `99b0d5a1f3beaefa`, web tree hash `4f84348f21a39c48`,
`dist/plaits-rings-wip.tar.gz` `fe5be4ca3ba47806` (first 16 hex of sha256). Recompute:
`cd /home/claude/mplus/build && find . -type f ! -path './out/*' ! -path './dist/*' ! -name NOTES.md ! -name 'REVIEW*.md' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum`
(web: `cd ../web && find . -type f ! -path './out/*' ! -path './shots/*' ! -path './native/*' ! -name NOTES.md -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum`).

**Checks this round:** build OK, validator 47/0 × 3 (and `out/page1` 47/0 × 3); `plugin_checks.sh`
3/3 passed, identical logs (sections 0–18); ctest 2/2; `bitidentity_v14.sh` 289/289 (+12 by
design); web: snapshot retaken, `mi.wasm` rebuilt, `fidelity.py` 28 cases, console errors none,
`smoke.js` clean. dist rebuilt: Plaits `dcef9839dc4427da`, Rings `0233a35bd848ae66`, RingsFX
`2461dc421a2549ef` (sha256 of the .so, first 16 hex).

## Spec v1.5 round (2026-12-19) — three changes, exact places
Defaults stay bit-identical to v1.3 (`tests/bitidentity_v14.sh`: 289 of 289 identical; the 12
Rings FX renders *with MIDI notes* now differ by design and are counted apart, all 12 differ).

1. **Rings FX: no hidden MIDI state; the Strum knob decides.** `plugins/resonator/ResonatorEngine.cpp`
   - removed `midiSeen_` (was set in `noteOn`, cleared in `reset`; `ResonatorEngine.h` member line
     removed);
   - lines 262–266: `onsets = effect_` (the strummer runs in every FX block, with the Strum knob's
     mode: Onset / Clock / Off), `midiPitch = !effect_ || heldNotes_ > 0 || queueCount_ > 0`;
     the instrument branch keeps its quantized-tonic code (reference = C4 + Tune only); the old
     "clock re-strikes the MIDI note" queue path is gone (Clock strums go through the strummer);
   - line 296: the one-shot ADSR fires on onset/clock strums only when no key is held;
   - line 310: Note source only while a key is held;
   - line 389: queued MIDI strums are taken in the FX in every mode (`if (queueCount_ > 0)`);
   - line 414: `ps.note = MIDI − tonic` only while `midiPitch`, else 0 (the Note knob's pitch).
   **Rule:** hits (Onset) or the clock (Clock) strum whatever MIDI does; MIDI notes add strums; while
   a key is held the pitch is the key, when the last key is let go the pitch is the Note knob again.
   Consequence, as on the module when V/OCT is unplugged: the voice struck last follows the pitch
   change, so a still-ringing MIDI note slides to the Note pitch on release (note filter, ~4 ms).
   Web: `web/tools/make_gen.py` accessor `webMidiHeld()` replaces `webMidiSeen()`;
   `web/src/web_glue.cpp` line 247.
2. **Rings FM jack Amt quartic** (both Rings and Rings FX). `ResonatorEngine.cpp` lines 313–316
   (`fmAmt = sign × Amt⁴`, cv_scaler.cc `LAW_QUARTIC_BIPOLAR` 3.3·(2x)⁴ normalized to 1 at 100 %),
   used at lines 328 and 334. 10 % = 0.24 ct, 30 % = 19 ct, 50 % = 1.5 st, 100 % = 24 st (and Note
   = 1 st per note). Measured (17c): +20.3 / +150.6 / +2407 ct for 30 / 50 / 100 %. The other Rings
   jacks stay linear (the module uses a quadratic law on those; not asked).
3. **Tremolo preset**: `plugins/pvoice/PVoiceConfig.h` line 78, `{"Tremolo", 1 (Gate), -1, Level ←
   LFO Sine 1/8, 50 %}`; Plaits Patch list now 14 entries (fallback build only). Web: `PATCH_P`.
- Tests: `tests/plugin_checks.sh` section 17 (lines 642–): 17a onsets keep strumming after a MIDI
  note (v1.3 binary: silent after the note; v1.5: 4 of 5 hits strum, same as with no MIDI); 17b pitch
  two octaves up while C4 is held, back on the Note knob (C2) after; 17c quartic Amt; 17d Tremolo ==
  the same settings by hand (fallback build in `out/page1`). `tests/bitidentity_v14.sh` lines 19,
  29, 122 (FX+MIDI counted as "by design"). 3 runs, identical logs; validator 47/0 × 3 (also
  `out/page1`); ctest 2/2.
- Web: snapshot retaken, `mi.wasm` rebuilt, fidelity 28 cases (new: FX v1.5 MIDI note + input
  hits + FM jack), console errors none; page texts no longer say "onset strums are off until
  reset", and the "key held" state clears on release.

## Spec v1.4 round (2026-12-19)

### What was built
- **Jacks**, 4 knobs each (Src · Amt · Shape · Rate): Plaits Timbre, Morph, Harmonics, FM, Model
  **and Level** (owner, see below); Rings / Rings FX Structure, Brightness, Damping, Position, FM.
  `common/mi/Modulation.h` holds the shared pieces (sources, rate knob, LFO, ADSR, Follower, Note).
- **Plaits Timbre/Morph/FM**: any Src other than Env is a cable in that jack, exactly as voice.cc
  with a cable detected: `Modulations::*_patched = true`, the CV in `Modulations`, the jack's Amt as
  the attenuverter (`timbre/morph/frequency_modulation_amount`), so Timbre/Morph/Pitch Env stop
  doing anything (display "patched"). CVs are divided by 0.9975 (= voice.cc's attenuverter curve at
  100 %), so Amt 100 % is exactly the spec's "full range" / "24 st" / "1 st per note".
  Harmonics: `m.harmonics` (amt × value; Note on chord/6-Op engines: whole steps). Model:
  `m.engine` (23 per unit, read by voice.cc at each trigger; Amt 100 % = ±12 engines).
  Checked against the unmodified DSP fed the same CV: 4 engines × 5 jacks bit-identical (16a).
- **Rings jacks** add to the knob before the clamp, like cv_scaler.cc (no takeover rule); FM ±24 st
  into `performance_state.fm`. Chord from Structure + CV, with the firmware's hysteresis.
- **LFO** per jack. Plaits: per voice (own phase in LFO Phase Note, own random values for Random /
  S&H); one shared clock per jack in Phase Free. Rings: one per jack, restarts on every strum in
  Phase Note. Synced rates use Random Mod's clock (song position lock, tempo when stopped, 120 BPM
  fallback). All updated once per DSP block (Plaits 12 samples, Rings 24): control rate.
- **ADSR**: Plaits one per voice; Mode ADSR = TRIG as gate + LEVEL = ADSR × velocity level (LPG).
  Rings one shared: opens on each note-on from its current level, releases when the last key is
  let go; Rings FX without MIDI: each detected or clock strum runs A → D → R (one-shot).
- **Note source / Note Base / Pitch** (Key or fixed C0–C6) on Plaits and Rings; FX Note is
  measured from the Note knob's pitch, 0 without MIDI.
- **Rings FX Strum** Onset (firmware detector) / Clock (Strum Rate, default 1/4) / Off;
  **Follower** source (5 ms / 150 ms, of the input before the Input gain, 0 dBFS = 1).
- **Strip**: Plaits chord engines step up the 17 chords from Harmonics; Rings Sym Chord and Peace
  step through Structure's 11 chords (owner answer 1: "yes"; switch `ResonatorConfig.h
  kStripStepsChords`). Any jack using Strip / Bend / Pressure switches off that hand's default job.
- **Chords at note-on** in Ping / Gate / ADSR (per voice latch); straight away in Drone and Legato.
- **JON_CHORDS (17 chords)**: enabled with a compile definition, upstream untouched:
  `upstream/CMakeLists.txt`: `target_compile_definitions(mi_plaits PUBLIC JON_CHORDS)` (PUBLIC so
  every target that includes plaits headers sees the same table). Web build: `-DJON_CHORDS` in
  `web/build.sh`.
- **State format 2** (all three). Plaits migrates format-1 saves on a chord engine: Harmonics →
  centre of the same-named chord in the 17-chord list (`kOldChordToNew` in PVoicePlugin.cpp).
  Rings' chords are unchanged (nothing to remap). New parameters load at defaults = the v1.3 sound.
- **Page-1 fallback** (`cmake -DLAB_PAGE1_PATCH=ON`): a Patch knob in slot 8 (Plaits: Morph Env,
  Rings: Pressure, FX: Input move to the front of page 2). Built and validated (47/0 × 3) in
  `out/page1`; presets in `PVoiceConfig.h` / `ResonatorConfig.h`; a preset overrides only the jacks
  it names, the knobs keep their values.

### Owner answer 2: Level jack on Plaits (tremolo)
Owner: "sure". Built as a sixth Plaits jack, **Level Src / Level Amt / Level Shp / Level Rate**,
IDs 49–52 (Src list starts at Off). **Gating rule** (PVoiceEngine.cpp, `levelJack`):
- With Src ≠ Off, LEVEL counts as patched (as a cable in LEVEL on the module) in every Mode, so the
  LPG and the accent follow it (voice.cc: `compressed_level`, `lpg_envelope_.ProcessLP`).
- LEVEL = (the Mode's own LEVEL) × gain. The Mode's own LEVEL: **Ping** the 8-block pulse at each
  hit (velocity level); **Gate** the velocity level while the key is held, 0 after; **ADSR** ADSR ×
  velocity level; **Drone** 1 (the plug-in's start/stop fade does the gating).
- gain = 1 − |Amt| × (1 − u); u = the source as 0..1 (LFO and Bend: (s + 1)/2; the others as they
  are; Note: pads 1–16 → 0..1), and 1 − u for a negative Amt. So Amt 0 % = no change, 100 % = the
  source sweeps the level from 0 to full.
- So the source moves the volume only while a note sounds; notes still start and stop the sound,
  and Velocity still sets the level. The LPG can't close faster than its Decay: for a hard chop keep
  Decay low (test 16k: −16 dB on the down half of a square at Decay 5 %).
- Src Off (default) = bit-identical to before. Src ≠ Off at Amt 0 % is not identical in Ping with
  Velocity 0 % and in Drone: there LEVEL was unpatched (the module's free LPG), and a cable in
  LEVEL changes that, as on the module.
- **Layout change vs spec v1.4 (for the designer):** Plaits page 6 = **Model Src · Model Amt ·
  Model Shp · Model Rate · Level Src · Level Amt · Level Shp · Level Rate**; page 7 = **Random Mod ·
  Rnd Clock · Rnd Div · Rnd Rate · Rnd Steps** (the spec had Random Mod's first four on page 6 and
  Rnd Steps alone on page 7). Pages 1–5 unchanged. Fallback build: Patch is ID 53 (was 49; it has
  never shipped). v1.5 adds the Tremolo preset (Level).

### Proof and tests
- **Bit-identity** `tests/bitidentity_v14.sh` (v1.3 bundles in `out/baseline-v13` vs v1.4, byte
  compare of the WAVs): **301 of 301 identical** — Plaits 143 (21 non-chord engines × Ping/Gate/
  Drone × 44.1/48 kHz, voices/velocity/Out>Aux/pressure/bend/strip/glide/Random Mod), Plaits chord
  engines 33 (v1.3 saves of all 11 old chords × 3 engines loaded into v1.4), Rings 77, Rings FX 48;
  2 negative controls differ as designed (JON table at the same Harmonics; strip on Sym Chord).
- `plugin_checks.sh` section 16 (deterministic, 3 runs, identical logs): 16a jack takeover == DSP
  (20 cases); 16b each source → each jack moves the sound (Plaits 41, Rings 35, FX 40;
  Model × Pressure skipped: Model is read at the trigger and a note's pressure starts at 0); 16c LFO
  sync to song position / no-tempo 120 BPM / free 5 Hz / Phase Note / 6 shapes all distinct; 16d
  ADSR gating, Sustain, Env Rel vs LPG Decay; 16e drum kit (== DSP with ENGINE CV; pads 48/49/50
  spectrally Kick/Snare/Hi-Hat; first voice keeps its drum; Pitch fixed); 16f strip chord stepping
  and latch at note-on (Plaits), Rings Sym Chord stepping; 16g format-1 states → same-named chord,
  11/11; 16h FX Strum Off/Clock (12/12 strikes on the 1/8 song grid) and Follower; 16k Level jack;
  16i displays; 16j perturbed heap with the modulators running. `mi_tests`: rate knob, shapes,
  clocks, ADSR, Note, Follower.
- Existing tests: Plaits Mode is now a 4-item list, so tests use Gate = 1/3, Drone = 2/3, ADSR = 1
  (normalized); saves store Mode by index, unaffected.
- **CPU** (build machine, offline render of 20 s at 44.1 kHz, best of 3, includes host start-up):
  Plaits VA 8 voices v1.3 2.0 % → v1.4 default 2.2 % → 6 LFO jacks + Mode ADSR 2.5 %; Plaits 6-Op
  2.6 % → 3.0 % (2.5 % with jacks: Model jack moves the engine); Rings Modal poly 4 1.3 % → 1.4 % →
  1.5 % (5 LFO jacks); Rings FX 2.1 % → 2.0 % → 2.2 %. Within measurement noise of a few tenths.
- No allocation on the audio thread: all modulator state is fixed-size members; Patch name tables
  are filled at construction.

### Builder choices (v1.4, please confirm)
1. Amt default 0 %; Rate default 1 bar (1/4 for Strum Rate); Env Attack minimum 0.5 ms.
2. ADSR curves: linear attack from the current level; exponential decay/release reaching 99 % in
   the set time.
3. Rings FM attenuverter: quartic since v1.5 (see below); Rings Note on Structure of chord models = 0.1 per
   note (one chord).
4. Strip on Plaits chord engines: floor(strip × 17) steps; on Rings chord models floor(strip × 11).
5. Patch presets' amounts (`kPatchPresets`); a preset overrides only its own jack(s) and Mode/Pitch.
6. Follower reads the input before the Input gain.
7. Rings FX Clock strum with MIDI re-strikes the last MIDI note.
8. A note's pressure starts at 0 (unchanged from v1.3), so Pressure into Model does nothing.
9. Validator "Info" lines: parameters whose text is a note name ("C2", "Key") don't parse back from
   text (getParamValueByString); not a failure, typing values isn't used on Maschine+.

## Review 2 round (REVIEW2.md)
- Passed with no blockers. Owner decision on chords (verbatim): "just do it like the actual
  module does whatever that is." → kept as built: one Rings, notes played together each strum
  their own voice 9 samples apart, no 3 ms spacing (`RESONATOR_CHORD_SPACING` stays 0; the
  switch and `tests/chord_spacing_variant.sh` remain for reference). Chord levels stay uneven
  (Modal/Sympathetic up to ~8 dB), as measured.
- Rings FX Clip test (REVIEW2 nit) now drives past full scale: clicks of +24 dB into Modal take
  the DSP to +0.23 dBFS; Clip On == the DSP clipped at ±1.0 then DC-blocked (`mi_render
  --clip --dc-block`), sample for sample after the 24-sample latency; Off is not clipped; at Mix
  50 % the dry clicks pass unclipped (wet only).
- Renamed (see "Names"). Rebuilt dist; `plugin_checks.sh` passes, and two runs gave
  byte-identical logs.
- Not done here (for the designers/owner, from REVIEW2): spec v1.2's Clip rationale rests on the
  Peace overs that turned out to be the Strike click (finding 2); velocity does nothing on the
  Peace models at Vel Target Strike (finding 3); `setProcessing(true)` also resets the DSP, which
  would cut tails if Maschine+ toggles processing on transport start/stop (finding 4: added to
  INSTALL.md's test); default Polyphony 2 plays 2 notes of a triad (finding 5: added to INSTALL.md).
- Files changed this round: `plugins/pvoice/PVoiceConfig.h`, `plugins/pvoice/CMakeLists.txt`,
  `plugins/resonator/ResonatorConfig.h`, `plugins/resonator/CMakeLists.txt` (names and targets);
  comments only in other `plugins/*` and `common/mi/VoiceAllocator.h`, `tools/mi_render`;
  `tests/plugin_checks.sh`, `tests/chord_spacing_variant.sh`, `tools/package.sh`, INSTALL.md,
  NOTES.md, LICENSES.md.

## Names (owner decision, 2026-12-18)

Verbatim: "lets name these rings and plaits direclty instead of these new names. mutable is open
source and ill change before i actually put it on the maschine or publish it". Mutable's README
asks derivatives not to keep the module names; the owner knows and will rename before publishing.
Vendor stays "WIP Lab"; class IDs stay unfrozen.

| Was (spec v1–v1.2) | Now: display name | Bundle folder / CMake target | Where to change it |
|---|---|---|---|
| P-Voice | Plaits | `Plaits.vst3` / `Plaits` | `PVoiceConfig.h kName`; `plugins/pvoice/CMakeLists.txt` |
| R-Res | Rings | `Rings.vst3` / `Rings` | `ResonatorConfig.h kInstrumentName`; `plugins/resonator/CMakeLists.txt` |
| Beads | Beans | `Beans.vst3` / `Beans` | `BeadsConfig.h kInstrumentName`; `plugins/beads/CMakeLists.txt`; slug in `BeadsParams.h` |
| Beads FX | Beans FX | `BeansFX.vst3` / `BeansFX` | `BeadsConfig.h kEffectName`; the same |
| R-Res FX | Rings FX | `RingsFX.vst3` / `RingsFX` (no space in a folder name) | `ResonatorConfig.h kEffectName`; `plugins/resonator/CMakeLists.txt` |

Control labels (owner, 2026-12-19, after asking what "wander" means: "maybe random mod?" … "yeah"):
Wander → **Random Mod**, W Clock → **Rnd Clock**, W Div → **Rnd Div**, W Rate → **Rnd Rate**,
W Steps → **Rnd Steps** — the labels only (`PVoiceParams.h`, `ResonatorParams.h`). Parameter IDs,
row order, the saved state and the code (`Wander.h`, `kRoleWander*`, `LAB_TEST_WANDER_SEED`) keep
the old name, so nothing saved breaks. The spec still calls the feature "Wander".

Also: `tools/package.sh` (bundle list, archive `plaits-rings-wip.tar.gz`), `tests/plugin_checks.sh`
(`PV=`/`RR=`/`FX=` and the name loops), `tests/chord_spacing_variant.sh`, INSTALL.md.
Source files, folders and C++ namespaces keep their old names (`plugins/pvoice/PVoice*`,
`plugins/resonator/Resonator*`, `namespace pvoice`/`resonator`), so the web build's file layout
is unchanged. In this file, older sections now say Plaits/Rings/Rings FX too.

### Renamed again (owner, 2026-12-21)

Verbatim: "Change names of. plaits to plates, and rings to frings"; asked what Rings FX becomes →
"Frings FX"; asked whether to keep the class IDs so saved projects load → "Everything, IDs too".

| Was | Now: display name | Bundle folder / CMake target | Slug (exported table) | Class ID |
|---|---|---|---|---|
| Plaits | Plates | `Plates.vst3` / `Plates` | `plates` | new (`PVoiceParams.h`) |
| Rings | Frings | `Frings.vst3` / `Frings` | `frings` | new (`ResonatorParams.h`) |
| Rings FX | Frings FX | `FringsFX.vst3` / `FringsFX` | `frings-fx` | new (`ResonatorParams.h`) |

State tags (magics) new too (owner: "Change it too"): `PVOI` → `PLTS`, `RRES` → `FRNG`, `RRFX` →
`FRFX`; saves of the earlier builds don't load. Kept: the state format, the folders, files and
namespaces (`pvoice`, `resonator`), the upstream library targets (`mi_plaits`, `mi_rings`) and
`tools/mi_render` (it renders Mutable's own code). The archive is `dist/plates-frings-wip.tar.gz`.
The 3051426 baseline keeps the old names; `tests/renamed.py` maps them for both harnesses.
Sections of this file written before 2026-12-21 keep the old names.

## Review round (REVIEW.md) — what changed

**B1, uninitialised DSP state — fixed.** Reproduced first, exactly as the reviewer did
(`MALLOC_MMAP_THRESHOLD_=200000000 MALLOC_PERTURB_=165`): Rings Peace segfaulted (exit 139),
Plaits Drone/Chiptune hung (killed by timeout). Fix: `new VoiceState[kMaxVoices]()` and
`new PartState()` (value-initialised = zero bytes first, as the firmware's static globals). Audit:
those were the only DSP-state allocations in the plug-ins; `mi_render` had the same flaw
(`make_unique<plaits::Voice>()` does NOT zero a class with a user-provided constructor) and now
uses static objects like the firmware. After the fix, the same renders finish and are
bit-identical to the clean-heap renders. Permanent test: `plugin_checks.sh` section 0 — perturbed
heap on Plaits 8 engines × 3 modes, Rings 12 models, Rings FX 6 models (each must finish within
120 s and equal the clean render), plus valgrind memcheck (5 risky configurations, must be clean).

**Deterministic tests.** `LAB_TEST_WANDER_SEED` (read once per instance in the constructor; only
the test script sets it) fixes Random Mod's sequence. The Note-mode check now covers 5 s at 2 Hz.
`plugin_checks.sh` was run 10 times: **10/10 passed, all 10 logs byte-identical.**

**Stuck notes.** `process()` with 0 samples (a flush) now handles its events (all three plug-ins).
Test: vst3render `--flush-events`; the note-off arrives and the tail matches the normal render.

**Rings FX, oversize blocks.** Processed in pieces that fit the buffers sized in
`setupProcessing` (≤ 4096); no allocation on the audio thread. Test: `--block 1000 --announce 128`
gives the same output as blocks of 128.

**Reset.** `setActive` and `setProcessing(true)` now rebuild the DSP state from zero + `Init()`
(placement into the same memory, no allocation). Test: vst3render `--reactivate` — the tail is
gone after the reset (−240 dB) for all three.

**Clip (spec v1.2).** Rings and Rings FX row 17, Off/On, default On: hard clip of OUT/AUX at ±1.0
after the voices, before the DC removal; FX: wet only. Verified: a hot Strike that takes Rings to
+0.5 dBFS: Clip On output == the DSP clipped and DC-blocked (`mi_render --clip --dc-block`),
sample for sample; Off differs. All fidelity tests now run with Clip On (no difference below full
scale).

**Correction — the Peace "overs" were ours, not Rings'.** The +0.36/+0.37 dBFS peaks I reported
before came from the **Strike click**: StringSynthPart copies its input to its outputs
(string_synth_part.cc:339), so the click came out as a raw spike. The module's Peace output in
those renders peaks at −4.5 dBFS. Strike is now not applied on the Peace models (the spec says
they ignore the input; Bright still works). Peace peaks now: −4.5 to −12.4 dBFS. So the
"needs a decision" item about Peace headroom is void.

**Display.** Bipolar % rows show their sign ("+35 %"); whole-semitone rows show "+7 st"; Glide 0
shows "0 ms". `check_so.sh`'s TZCNT comment now says what LLVM really relies on (BSF leaving the
destination unchanged for zero, with the width preloaded). INSTALL.md: unpacking on Windows.

**B2, notes played together on Rings — built per the owner ("just not block multiple strikes at
once … i dont want a programmed distance").**
- MIDI note-ons are queued; each gets its own strum (Rings' own round-robin and Polyphony are
  unchanged). MIDI strums no longer pass through the strummer's 10 ms inhibit; the effect's
  onset detector (no MIDI) keeps it, as the firmware.
- Why not exactly the same sample: one Rings call takes one strum, and on a strum Part freezes the
  voice that was sounding at `NoteFilter::stable_note()`, which is the stable note **delayed by 8
  control steps** (note_filter.h; Part::Init: 0.004 s × 2 kHz). Strumming in consecutive
  24-sample blocks would freeze each earlier chord note at the note from *before* the chord
  (wrong pitches). So when a strum would come too soon, the engine cuts the block into 1-sample
  Rings calls until 8 control steps have passed, then strums. **A chord's notes start 9 samples
  (0.19 ms) apart** — the minimum the unmodified DSP allows. I don't consider that a programmed
  distance (it's below audibility and follows from the DSP's design), but it is measurable.
- Single notes, and notes ≥ 4 ms apart, keep the firmware's 24-sample cadence (fidelity tests
  unchanged). The 1-sample calls compress up to 8 control steps into 8 samples: inaudible on the
  resonator models; on the Peace models their envelopes advance 8 steps early (≈ 4 ms of envelope).
  CPU: a 4-note chord every 0.25 s costs the same as single notes (slowest block 64 µs of 2902).
- **Test result (coordinator's test):** 3-note chord at Polyphony 4 — **all three notes present at
  their pitches** (Modal, Sympathetic, FM Voice). **Levels are NOT all within 1 dB** of the same notes
  20 ms apart: Modal +4.9/+6.7/−0.4 dB, Sympathetic −7.1/−8.5/+4.2 dB, FM Voice within 0.1 dB.
  Cause: Rings excites only the active voice; when the next voice becomes active 0.19 ms later, the
  earlier voice's excitation filter closes (part.cc: inactive voices get a 10 Hz cutoff), so its
  strike is cut short. That is inherent to one Rings striking several voices at once.
  - Measured spacing vs. match (Modal/Sympathetic): ≥ 2–3 ms between strums brings every note
    within 1 dB. **One switch** gives that: `-DRESONATOR_CHORD_SPACING=144` (3 ms at 48 kHz;
    `ResonatorConfig.h`). `tests/chord_spacing_variant.sh` builds that variant and passes the 1 dB
    test (all 9 notes within 0.5 dB). It is a deliberate 3 ms gap per note — the owner's
    "programmed distance" — so it is NOT the default. **Owner/designer decision.**
- Chord larger than Polyphony: Rings' round-robin re-strikes the oldest voice, so only the last
  *Polyphony* notes sound (Polyphony 2, 3 notes: the first note is gone, −132 dB; Polyphony 4,
  5 notes: the first is gone). Same as the module with fast strums.
- Plugin_checks section 14 checks presence and pitch, and prints the levels (not checked against
  1 dB on the default build).

**Not changed (owner decisions pending):** Plaits level (1/8 per voice, −18 dB; one constant,
`PVoiceConfig.h kVoiceGain`); Rings FX category `Fx|Modulation` (one line, `ResonatorPlugin.cpp
kCategory`); no bypass parameter (the validator notes it; fine if Maschine+ bypasses itself).

**Observation, not a bug:** Rings' String model at Structure 0.4 sounds ~1.4 semitones sharp of
the note (dispersion; the plug-in is sample-identical to upstream fed the same way, and Structure
≤ 0.25, no dispersion, is exactly in tune). Worth a listen on the device next to the module.

### Files changed in this round (for the web build)
No file was moved or renamed; the engine-wrapper layout is unchanged.
- Engine wrappers: `plugins/pvoice/PVoiceEngine.cpp` (value-init, reset by re-construction);
  `plugins/resonator/ResonatorEngine.h`, `ResonatorEngine.cpp` (value-init, reset, strum queue +
  1-sample settle calls, Clip, Strike off on Peace, Random Mod reordered after the strummer);
  `plugins/resonator/ResonatorConfig.h` (`kChordStrumSpacingSamples` / `RESONATOR_CHORD_SPACING`);
  `plugins/resonator/ResonatorParams.h` (Clip rows, `kClipNames`).
- Shared: `common/mi/Wander.h` (test seed via `std::getenv`, `<cstdlib>`); `common/mi/VoiceAllocator.h`
  (comment only); `common/vst/ParamTable.cpp` (display texts).
- VST3 side only: `plugins/pvoice/PVoicePlugin.cpp`, `plugins/resonator/ResonatorPlugin.cpp`,
  `plugins/resonator/CMakeLists.txt`.
- Tools/tests/docs: `tools/vst3render/vst3render.cpp` (`--flush-events`, `--announce`,
  `--reactivate`), `tools/mi_render/mi_render.cpp` (static DSP objects, `--clip`),
  `tools/check_so.sh` (comment), new `tools/notelevels.py`, `tests/plugin_checks.sh` (sections 0,
  13–15, fixed seed), new `tests/chord_spacing_variant.sh`, `INSTALL.md`, `NOTES.md`.

## How the spec was built

### Plaits
- Rows 1–22 exactly as spec v1.1 (names, order, ranges, defaults; Engine/Mode/Voices/Rnd Clock/Rnd Div
  lists with the spec's texts). Engine is saved by stable ID = Plaits engine index.
- **Modes** (per voice, `PVoiceEngine.cpp`):
  - Ping: TRIG patched. Velocity 0 % → LEVEL unpatched (the module's own ping, verified
    sample-identical to the DSP fed that way, all 24 engines). Velocity > 0 → LEVEL patched with a
    pulse of 8 blocks (2 ms; the 5-block TRIG delay + the retrigger block are covered).
  - Gate: TRIG patched + LEVEL held at the velocity level while the note is held.
  - Drone: TRIG and LEVEL unpatched (LPG bypassed by the firmware), Pitch Env forced to 0, a
    5 ms linear VCA at the velocity level. Timbre Env/Morph Env display "off".
  - All three verified sample-identical to the DSP fed the same way (8 engines each; Drone after
    the 5 ms fade).
- Pressure (poly → that voice; channel → all) × Pressure, added to Timbre; CC1 added to Morph;
  bend added to the note. None goes to a CV input, as the spec says (keeps Timbre Env and the
  Chiptune envelope working).
- Voices: Mono (retrigger), Legato (overlap = pitch change, no trigger), 2/4/6/8. Glide only in
  Mono/Legato. Out > Aux crossfade, mono out. Tune ±12 st, Bend 0–24 st.
- **Headroom** (coordinator's request): every voice is scaled by **1/8 (−18 dB)**. A voice's DSP
  output is 16-bit (< 1.0), the Out>Aux crossfade and the Drone VCA keep it < 1.0, so 8 voices sum
  to < 1.0 — the plug-in's own 48 kHz output can't go over full scale at any setting. **At other host
  rates** the resampler reconstructs the band-limited wave, and inter-sample peaks of full-scale
  content come out above 1.0 (Review 3 Bugs item; see "Review 3 round"). Same gain whatever Voices is set to (no level
  jump when changing it). Cost: one voice peaks at −18 dBFS at most. Measured: the loudest of 42
  renders (7 engines × Out/Aux × 3 modes, 8 notes at velocity 1, knobs at 90 %) peaked at −0.4 dBFS.
- Display texts that depend on other knobs: Harmonics shows the DX7 patch name on 6-Op FM 1–3
  (read from Plaits' own banks, same quantization as six_op_engine.cc) and the chord name on
  Chords; Timbre/Morph Env show "off" in Drone.

### Rings
- Rows 1–17 as spec v1.2 (17 = Clip). Model 12 entries: 6 resonator models + 6 Peace (easter egg + FX type),
  saved by stable ID 0–11.
- **Pitch = V/OCT patched** (checked against rings/cv_scaler.cc): `tonic = 60 + Tune` (whole
  semitones, the firmware's ±0.3 hysteresis), `note = MIDI note − tonic`, STRUM patched = note-on.
  The played pitch is always the MIDI note (A4 → 439.997 Hz with Tune 0 and Tune +7, verified). Each
  internal voice keeps its own note, so new notes no longer retune strings that still ring.
  **Sympathetic-string behaviour** (part.cc ComputeSympatheticStringsNotes): string 1 of each voice
  sits on the tonic (C4 + Tune), the others follow the played note — the tonic string is a drone
  reference that Tune moves; in Sym Chord the chord is built on the played note.
- Verified sample-identical to the DSP fed this way: 12 models × polyphony 1/2/4, plus Strike.
- Velocity: Strike (a click into the input on the strum; the firmware routes it to the struck
  voice only; not on the Peace models, which pass the input straight to their outputs), Bright (+ Velocity × velocity on Brightness, from that strum on), Off.
  Measured on String, Velocity 100 %: Strike vel 1 vs 0.2 = −20.4 vs −26.5 dB RMS; Bright −21.5 vs
  −25.2; Off identical.
- Pressure × amount → Damping (verified: full pressure turns a silent tail at 1.5–2.5 s into
  −44 dB RMS). CC1 → Position. Bend → `performance_state.fm`.
- DC removed after the output (10 Hz first-order high-pass, both channels).
- Notes played together: each strikes its own resonator, 0.19 ms apart (see "Review round", B2).
  The earlier text here ("only its first note") was wrong: before the fix only the *last* note of
  a chord sounded, because each note-on overwrote the previous one before anything rendered.

### Rings FX
- Rows 1–17 as spec v1.2 (17 = Clip, wet only). Note C0–C5 shows note names ("C2"); Input ±24 dB before the firmware
  noise gate; Mix with the dry signal delayed by the plug-in's latency (Mix 0 % = the input delayed
  by exactly 24 samples at 48 kHz / 110 at 44.1 kHz, verified sample-identical).
- No MIDI: V/OCT and STRUM unpatched, tonic = Note (+ Fine), onset-detector strums. Verified
  sample-identical to the DSP (6 models). Once a MIDI note arrives: V/OCT + STRUM patched as Rings,
  with Note as the tonic reference (so the played pitch is the MIDI note).

### Random Mod (spec v1.1, all three)
- 5 rows at the end of page 2: Random Mod (squared), Rnd Clock Tempo/Free/Note, Rnd Div (17), Rnd Rate
  0.02–20 Hz log ("0.50 Hz"), Rnd Steps ("Smooth"…%…"Steps").
- Shape: **Marbles' own LagProcessor**, compiled unmodified from `marbles/random/lag_processor.cc`,
  with smoothness = 1 − Rnd Steps (the left half of Marbles' STEPS). Values: average of two uniform
  draws, centred. Depths at 100 %: Plaits Timbre ±30 %, Morph ±30 % (2 streams per voice); Rings
  Position ±25 %, Brightness ±15 % (one shared pair). Added to the knobs like pressure, clamped.
- Clock (`common/mi/Wander.h`), updated once per DSP block:
  - Tempo: at each host block the position in cycles is taken from `projectTimeMusic` ÷ division
    (bars from the time signature), so steps land on the grid and follow locates/loops; between
    host blocks it runs at the tempo. Transport start → a new value. Small drift between our
    block clock and the host's position never makes a double step.
  - Transport stopped with tempo / tempo without position: own phase at that tempo. No tempo: 120 BPM.
  - Free: Rnd Rate. Note: new value + phase restart per note (Plaits per voice; Rings every strum;
    FX every strum, detected hit or note), then Rnd Rate.
- The plug-ins ask the host for tempo, song position, transport state and time signature
  (VST3 IProcessContextRequirements).
- Own random generator per instance (not stmlib's shared one), new seed at every load.
- **Tests:** amount 0 = bit-identical (all three, with the other Random Mod controls changed and a
  running transport); amount 100 % changes the sound; unit tests of the clock (lock at 120 BPM
  from ppq 0 and 0.75, odd host blocks, locate, stopped, no position, no tempo, 3/4, Free, Note);
  in the audio: steps detected on the 1/8 grid of the song position (11 of 12 grid points, none off
  grid, with a negative control), after a locate, and for each fallback and Free/Note.

### Shared
- Sample rate: DSP at 48 kHz, SpeexDSP resampler to the host rate (bypassed at 48 kHz). Pitch
  verified at 44.1 and 48 kHz (Plaits −0.08 ct incl. the 47872 Hz correction, Rings −0.01 ct).
- Host block size: 17/128/1000-frame renders identical (Plaits, Rings FX, 48 and 44.1 kHz).
- State: save → reload → identical render for all three; lists stored by stable ID (checked in
  the state bytes).
- Hidden parameters (not on the table, not saved): pitch bend, CC1, channel pressure via
  IMidiMapping.

## Builder choices the spec left open (flagged, not design decisions — please confirm)
1. **Velocity amount between 0 and 100 %** (Plaits): LEVEL = (1 − amount) + amount × velocity.
   The spec fixes only 0 % (module ping) and the meaning of 100 %.
2. **Gate mode keeps TRIG patched** (note = gate) as well as LEVEL. Otherwise Timbre/Morph Env
   would do nothing in Gate, and the spec only says they're off in Drone.
3. **Glide**: linear in semitones, taking Glide seconds whatever the interval; never from silence.
4. Mono: releasing a note while another is held returns to it without a retrigger; a legato note
   takes the new note's velocity.
5. Pressure: poly and channel pressure are combined as the larger of the two (per voice);
   smoothed like a pot (0.01 per block). Rings: the largest held-note pressure or channel pressure.
6. Plaits **Tune is continuous** (±12.0 st). Rings Tune and FX Note are whole semitones.
7. Rings **tonic reference at Tune 0 = C4** (`ResonatorConfig.h kTonicBase`): where the
   sympathetic drone string sits. The spec doesn't say.
8. **Strike click**: one sample of height Velocity × velocity × 20 (`kStrikeGain`), not through
   the noise gate. 20 gives a graded response (vel 1 ≈ +4–6 dB over Off, vel 0.3 ≈ +1–2 dB); 50
   saturated the limiter even at low velocities.
9. Bright: Brightness + Velocity × velocity, unsmoothed, held until the next strum.
10. DC blocker 10 Hz; also applied to Rings FX's wet signal (same models carry DC).
11. Rings FX: ~~once a MIDI note has arrived, onset strums stay off until reset~~ — replaced in
    spec v1.5 (see "Spec v1.5 round"). Fine and Bend go to `fm`. Mix is a linear crossfade, smoothed 10 ms.
12. Random Mod in Note mode keeps running at Rnd Rate after the note (spec: "carries on at Rnd Rate").

## Can't be built exactly as written / needs a decision
1. **Display text depending on another knob** (Harmonics patch/chord names, Structure chord/ratio,
   Env "off"): the plug-in answers with the right text whenever the host asks, but VST3 gives no
   audio-thread-safe way to tell the host "this text changed" when Engine/Model moves. Whether
   Maschine+ re-asks is on-device question 4.
2. **Sym Chord at Polyphony 3 and 4**: part.cc's tables there are two-note intervals with no
   names in the source; Structure shows % for those (names would be invented). Peace models have
   named chords at every polyphony.
3. ~~Peace models peak above full scale~~ — void: that was the Strike click leaking through
   (see "Review round").
4. The page-1 fallback (Patch knob) waits for on-device tests 1 and 6, as the spec says (built, off by default).

## Removed since the provisional build
- Plug-in-level multi-Part polyphony for Rings (`RESONATOR_MAX_PARTS`): the spec's Polyphony is
  Rings' own. The Rings "pitch feed" switch: Rings is V/OCT-patched by spec.

## Unverified (needs the device — INSTALL.md has the test)
- Loading on OS 2.4 (RESCAN/LIST). Load-bearing: glibc ≥ 2.34 symbols (device has 2.35),
  SSE4.2/POPCNT (E3940 has them).
- Spec questions 1–5: page 2; per-note pressure; MIDI into an insert effect; display redraw;
  tempo/song position (incl. stopped transport).
- Hidden parameters kept off the knobs; IMidiMapping used for bend/CC1/aftertouch.
- CPU on the Atom. Build machine (Xeon 2.3 GHz, 44.1 kHz, 128-frame blocks): Plaits 8 voices
  held, 2-Op FM 4.2 %, Chords 2.5 %, 6-Op 1.6 %; 4 voices 2-Op FM 2.3 %; Rings modal poly 4 1.2 %;
  Rings FX 1.6 %. The spec's estimate for the Atom (4 voices FM ≈ 8 %) implies ~3.5× slower.

## Rebuild / re-check
(Historical, as run before the repo existed, from `/home/claude/mplus/build`. Today: `plugins/STRUCTURE.md`, "Checking a change".)
```
cd /home/claude/mplus/build
cmake --preset maschine-plus-zig && cmake --build --preset maschine-plus-zig   # validator runs per plug-in
(cd out/maschine-plus && ctest)                                                 # common_tests, mi_tests
tests/plugin_checks.sh                                                          # sections 0-16, deterministic
tests/bitidentity_v14.sh                                                        # v1.3 vs v1.4, byte compare
cmake --preset maschine-plus-zig -B out/page1 -DLAB_PAGE1_PATCH=ON && cmake --build out/page1   # Patch fallback
tests/chord_spacing_variant.sh                                                  # the 3 ms chord option (B2)
tools/package.sh                                                                # -> dist/
```
Last run (2026-12-19, v1.4): build OK (validator 47/0 × 3, fallback build 47/0 × 3), ctest 2/2,
`plugin_checks.sh` 3/3 passed with identical logs, `bitidentity_v14.sh` 301/301 identical.
Earlier (2026-12-18): `plugin_checks.sh` 10/10 passed with byte-identical
logs (`out/plugin_checks.log`), `chord_spacing_variant.sh` passed, dist rebuilt and validated.

## 2026-12-21: integration of refactor/core and refactor/webtools

Branch `refactor/integrate` = main + `refactor/core` + `refactor/webtools`, then:
- web build repointed at `core/`, web glue on `core/engine/DryWetMix.h`, page and worklet read
  the exported tables (details: `web/NOTES.md`, same date; `web/README.md`).
- `toolchain/zig-env.sh` requires zig 0.17.1, as `web/build.sh` does (another version builds
  different binaries). No change to what gets built.
- `site/mi.wasm` and `dist/` rebuilt from this code.

Checked from a fresh clone (third_party copied in): both builds, validator 47/0 × 3 each; ctest
4/4 in each; `tests/plugin_checks.sh` all passed; `tests/bitidentity_refactor.sh` tables 12/12,
renders 620/620, states 18/18, host 62/62: bit-identical to 3051426; `check_so.sh` passes for the
three `dist/` binaries (their bytes differ from 3051426's; the harness proves the sound doesn't).

`tests/plugin_checks.sh` still types parameter IDs by hand (about 300 of them in 109 renders, mixed
across the three plug-ins). Reading them from the exported JSON is a rewrite, not a contained
change, so it stays (Backlog). A changed ID can't slip through anyway: ctest compares every
exported table with the committed one.

## Backlog

> **Moved:** the live backlog is `docs/BACKLOG.md` (2026-12-21). The items below are kept as
> history; each open one is there.

- **Open tasks:** Rings FX has no bypass parameter (validator note); add one if Maschine+ needs it.
- **Open tasks:** stmlib `Random` is one static state shared by all Plaits/Rings instances (noise,
  drums); a benign data race if the host runs instances on parallel threads. Random Mod does not use it.
- **Open tasks:** if the display doesn't redraw (question 4), consider sending
  `restartComponent(kParamValuesChanged)` from the UI thread on Engine/Model changes.
- **Next up:** after the device test — freeze names, class IDs and row order; apply the Random Mod
  page-1 swap if page 2 doesn't exist; B2 chord spacing (0 or 3 ms); Plaits level.
- **Open tasks:** build once with NI's SDK (`maschine-plus` preset) if its host becomes reachable.
- **Bugs:** the page note under the knobs, fallback on, page 1, says "Page 1 with Random Mod
  swapped in. … moves to the front of page 2", but the slot shows **Patch** (repro: site, any
  plug-in, switch "If page 2 doesn't show" on, page 1). Wording is a design call; not changed.
- **Open tasks:** export the engines' role defaults with the tables, so the page (`ROLEDEF`) and
  worklet (`NO_KNOB`) stop listing the roles no knob drives. They disagree on one: Rings FX
  Vel Target (page 2, worklet 0); inaudible, because the effect forces Vel Target off.
- **Open tasks:** `tests/plugin_checks.sh` parameter IDs by name from `out/<preset>/params/*.json`
  (a rewrite of the script; ctest already catches an ID change).
- **Open tasks:** texts the tables don't carry stay typed in the page: DX7 patch names, chord
  names (Plaits and Rings), the FM ratio table, and the inspector's range texts. The page also
  writes some values differently from the device (C♯3 vs C#3, − vs -): whether the page should
  match the device exactly is a design call.
- **Open tasks:** `web_glue.cpp` reads the voice allocator through `#define private public`; give
  the engines a small read-only status accessor instead.
- **Next up:** rename the engine namespace `lab::mi` → `lab::engine` together with
  `web/tools/make_gen.py`'s anchors. (`site/architecture.html` to the new layout: done, 209e568.)
