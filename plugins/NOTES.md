# Plaits / Rings / Rings FX for Maschine+ — builder notes

Updated 2026-12-18 (review 2 round). Status: **spec v1.2 (Random Mod + Clip) implemented; REVIEW.md
and REVIEW2.md addressed; renamed to Plaits / Rings / Rings FX (owner); all checks pass on the
build machine.** Nothing has run on a Maschine+ yet —
"verified" below means verified on the build machine (x86-64 Linux, glibc 2.39). The owner's
on-device test is in INSTALL.md.

## What's built

| Bundle | Name (test build) | What | Buses | Rows |
|---|---|---|---|---|
| `Plaits.vst3` | Plaits | Plaits instrument, Mono/Legato/2/4/6/8 voices | events in → stereo out | 22 |
| `Rings.vst3` | Rings | Rings instrument, one Rings with its own polyphony 1–4, incl. the 6 Peace models | events in → stereo out | 17 |
| `RingsFX.vst3` | Rings FX | Rings effect, host audio = exciter, dry/wet | stereo/mono in + events in → stereo out | 17 |

- Ready to copy: `dist/VST/*.vst3`, archive `dist/plaits-rings-wip.tar.gz` (rebuilt after the rename). Each bundle
  carries LICENSES.md and the full third-party license texts in `Contents/Resources/`.
- Vendor "WIP Lab". Names, class IDs: **not frozen** (owner decision pending; class IDs and state
  magics changed from the provisional build, so nothing saved with that build loads).
- Owner decisions built in, each switchable in one place:
  - Random Mod IN (all three) — to remove, delete the 5 rows from the tables.
  - Peace models in Rings — `ResonatorConfig.h kPeaceInInstrument` (confirmed yes).
  - Names/vendor — `PVoiceConfig.h`, `ResonatorConfig.h`.

## Layout (`/home/claude/mplus/build/`)

```
CMakeLists.txt, CMakePresets.json   preset maschine-plus-zig (used), maschine-plus (NI SDK, untested)
toolchain/                          zig wrappers + CMake toolchain file (glibc 2.35, x86_64_v2)
cmake/, common/dsp, common/vst      from NI's maschine-plus-sdk-examples (MIT); changed files say "Modified 2026-12-18"
common/mi/                          RateAdapter.h, VoiceAllocator.h, NoteEffect.h (bend/CC1/channel pressure,
                                    context requirements), Wander.h, DsoFinalize.cpp, exports.map
upstream/CMakeLists.txt             Plaits, Rings, Marbles' lag processor, stmlib from third_party/eurorack, unmodified
plugins/pvoice/                     PVoiceConfig.h, PVoiceParams.h (THE table), PVoiceEngine.*, PVoicePlugin.cpp
plugins/resonator/                  ResonatorConfig.h, ResonatorParams.h (THE tables), ResonatorEngine.*, ResonatorPlugin.cpp (built twice)
tools/                              vst3render (NI, + transport options), mi_render (upstream reference harness),
                                    check_so.sh, pitch.py, compare.py, steps.py, wavstats.py (NI), package.sh
tests/                              common_tests (NI), mi_tests, plugin_checks.sh
INSTALL.md                          for the owner: install + 10-minute on-device test
```

Conventions: NI's example project (CMake `lab_add_plugin`, `lab::vst::ParamSpec` table with row
index = parameter ID, `ParamEffect` and its state format, Zacken/Spur plug-in shape). Upstream
Mutable code is compiled in place, never edited (`-DTEST -O2`, as upstream's desktop builds).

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

sha256 (first 16 hex): Plaits `83d7aeb61e208f39`, Rings `2056685121698452`, RingsFX `d0492d015e063479`.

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
  to < 1.0 — no clipping is possible at any setting. Same gain whatever Voices is set to (no level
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
11. Rings FX: once a MIDI note has arrived, V/OCT/STRUM stay "patched" (onset strums off, as the
    firmware does with V/OCT patched) until the plug-in is reset (re-activated). Fine and Bend go
    to `fm`. Mix is a linear crossfade, smoothed 10 ms.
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
4. The Random Mod "page 1 fallback" swap waits for on-device question 1, as the spec says.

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
```
cd /home/claude/mplus/build
cmake --preset maschine-plus-zig && cmake --build --preset maschine-plus-zig   # validator runs per plug-in
(cd out/maschine-plus && ctest)                                                 # common_tests, mi_tests
tests/plugin_checks.sh                                                          # sections 0-15, deterministic
tests/chord_spacing_variant.sh                                                  # the 3 ms chord option (B2)
tools/package.sh                                                                # -> dist/
```
Last run (2026-12-18): build OK, ctest 2/2, `plugin_checks.sh` 10/10 passed with byte-identical
logs (`out/plugin_checks.log`), `chord_spacing_variant.sh` passed, dist rebuilt and validated.

## Backlog
- **Open tasks:** Rings FX has no bypass parameter (validator note); add one if Maschine+ needs it.
- **Open tasks:** stmlib `Random` is one static state shared by all Plaits/Rings instances (noise,
  drums); a benign data race if the host runs instances on parallel threads. Random Mod does not use it.
- **Open tasks:** if the display doesn't redraw (question 4), consider sending
  `restartComponent(kParamValuesChanged)` from the UI thread on Engine/Model changes.
- **Next up:** after the device test — freeze names, class IDs and row order; apply the Random Mod
  page-1 swap if page 2 doesn't exist; B2 chord spacing (0 or 3 ms); Plaits level.
- **Open tasks:** build once with NI's SDK (`maschine-plus` preset) if its host becomes reachable.
