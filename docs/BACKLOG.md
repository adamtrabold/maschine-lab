# Backlog

Every known problem outside the work at hand, in one place (`CLAUDE.md` rule 6; owner,
2026-12-21: asked to start `docs/BACKLOG.md` → "Yes, start it (Recommended)"). Three kinds:
**Bugs** (something broken, with how to reproduce it), **Open tasks** (something that needs
doing, with why), **Next up** (what the owner might want next). Each item says where it came
from.

**How to use it.** Add an item when you find a problem you're not fixing in your task; don't fix
it in passing. When an item is fixed, strike it through and add the commit (`~~…~~ fixed,
abc1234`); move it to "Done" at the next tidy-up. Items marked *design call* or *owner* are
decisions for the owner, not for an agent: flag them, don't decide them. Numbers are stable
labels for this file only; don't reuse a number.

Sources, short names (every one can be opened from a clone): `pN` = `plugins/NOTES.md` "Backlog"
(history) · `w` = `web/NOTES.md` "Backlog"/"Known gaps" (history) · `HO` = the first `HANDOFF.md`
(`git show 3051426:HANDOFF.md`) · `R1`…`R4` = `plugins/REVIEW*.md` · `core`, `int`, `map` = the
`docs/LOG.md` entries "Shared core for the plug-ins", "Integration of the refactor branches" and
"Architecture page; Impeccable for the site" (the builders' hand-backs themselves weren't
committed) · `docs` = found running `docs/BUILDING.md` from a fresh clone · `final A/B/C` = the
three fresh reviews of `refactor/integrate` on 2026-12-21 (A native, B web and site, C docs),
recorded in the `docs/LOG.md` entries "Code: final-review fixes" and "Docs: final-review fixes"
(the review reports weren't committed; from now on they are, `docs/PROCESS.md`) · `spike` =
`research/spike-summary-2026-11-11.md`.

Started 2026-12-21 from a draft kept outside the repo during the refactor (state: `refactor/integrate`
at edb3122 plus this round's fixes).

## Bugs

3. **Page scrolls sideways on phones by 3 px.** Serve `site/`, run `node web/tools/smoke.js`:
   `phone scroll [ 393, 390 ]` (scrollWidth 393 at 390 px wide). Pre-existing at 3051426. An
   exception to STANDARDS §6 "no horizontal scroll" until fixed; the fix is a page change, so it
   goes through the page checks and the owner. (map; docs; final C)
3b. **Frings FX Vel Target: page and worklet disagree.** `ROLEDEF` in `site/index.html` sets it to
   2, `NO_KNOB` in `site/engine-worklet.js` to 0. Inaudible today: the effect forces Vel Target
   off. Fixed for good by item 14. (int; final B)
3c. **The page hard-depends on `site/param-tables.js`.** Delete or rename it and load the page:
   the panel is dead. Since **bef6830** the page logs a clear console error and the worklet says
   what it needs; whether the page should also *show* a message is a *design call*. (final B)

- **Clowns FX drones can go over full scale.** Granular, nothing coming in, Density 20 %, Feedback 100 %: the engine peaks at
  -1.2 dBFS at its own 32 kHz, but +5.0 dBFS after conversion to 44.1 kHz (+4.9 at 48). Render:
  `vst3render --rate 44100 --seconds 12 --in silence.wav --plugin ClownsFX.vst3 --params "0=0,4=0.2,9=1" --out x.wav`. The
  clipped wave swings past its samples between them. The web page turns it down (`PageLevel`); on the Maschine+
  it is as the module. Whether to change that is a *design call* for the owner. (2026-12-21; review 1)
- **Clowns: a step can still follow a mode change, after the fade.** Clowns FX with a steady 110 Hz tone (level 0.3):
  - the first change into Loop after a start or a wipe steps by up to 0.15, about 20 ms after the change. Loop
    starts from no delay and slides to Position (`looping_sample_player.h`), as on the module. Later changes: 0.03.
  - after a wipe, the emptied recording starts abruptly, so Granular or Spectral play that edge (0.06 to 0.09)
    160 to 300 ms later.
  Found while the engine was frozen for review; not changed. A longer fade would hide the first. (2026-12-21)
- **Clowns: Freeze still says On after a wipe.** Clowns FX, Freeze On, then change Quality (or go into or out of
  Spectral, Oliverb or Resonestor): the memory is emptied and nothing is held, as on the module, but the
  knob can't move itself. Off and On again holds. The playground says so under the screens; the
  Maschine+ can't. *Design call.* (spec section 7; 2026-12-21)
- **Upstream: Stretch is silent in Mutable's published Clouds** since March 2023, at our pinned commit too.
  Two commits (fbb53ba, 0e3756f) each removed one of two duplicate `done_ = false;` lines in
  `clouds/dsp/window.h`, and their merge (d1d8839) lost both. We wrap the header
  (`plugins/upstream/shim/`), so Clowns is fine. *Owner's call*: whether to report it to Mutable.

- **Upstream: three tables are read one value past their end** (AddressSanitizer): `clouds/dsp/grain.h:101`
  (`lut_window`), Parasites `random_oscillator.h:69` (`lut_raised_cos`), `marbles/random/lag_processor.cc:79`
  (`lut_raised_cosine`; also in Plates and Frings). 4 bytes, read only, and multiplied by 0 at that point, so
  no audible effect is expected and none showed. Upstream code: not edited. (Clowns review 1, 2026-12-21)
- **Stretch may splice differently from the hardware.** `clouds/dsp/correlator.cc:60` shifts by 32, which C++ leaves
  undefined: 0 on the module's ARM chip, unshifted on x86 and WebAssembly. About 1 in 32 splice candidates. From
  reading, not measured on ARM; `clowns_fidelity.py` can't see it. (Clowns review 1, 2026-12-21)

- **Clowns plays an octave low in both lo-fi qualities** (key 60 plays 48.0): the module runs at half the rate with the same string
  lengths. Kept as the module; a pad that plays the wrong octave is odd in an instrument. *Design call.* (2026-12-22)
- **Frings' Tune and Plates' Tune are two different things with one name** (STANDARDS 4, rule 7). Plates' transposes; Frings' only moves the reference
  string, as the module does with V/OCT patched, and does nothing on Modal. How it works stays (owner, 2026-12-22: "I want it to work like the
  module"); whether to rename it is a *design call*. (2026-12-22)
- **Two Plates sounds die in Drone** (STANDARDS 3b): 5 of the 32 patches of 6-Op FM 2 (17, 26, 27, 28, 32; the default Harmonics lands on 17), and
  Speech with Morph at 100 %. As the module. *Design call.* (2026-12-22)
- **Plates: Chiptune never stops at its defaults.** Engine Chiptune, Timbre Env 0 % (the default), Play Mode Ping, Gate or ADSR: let go of the
  pad and it keeps sounding. Found by running the engine; evidence in `design/site/facts.md`, "Disagreements and doubts". As the module or
  not, *design call.* (2026-12-27)
- **Plates: Speech at its defaults is a 10 ms click, then silence.** Same source. *Design call.* (2026-12-27)
- **Check Beans against STANDARDS 3b** (no setting that does nothing, owner 2026-12-22): every mode and knob, measured as Clowns' were. Plates, Frings and
  Frings FX were checked 2026-12-22: every knob does something in some setting; what's left is the two items above.

- **Clowns FX, Loop: a click each time AutoFreeze or the strip catches** (0.09 on a steady 0.3 tone; the module's Freeze makes 0.15). Listen first; a short
  fade around the catch would hide it. (Clowns review 4, 2026-12-22)
- **Clowns FX: the very end of the strip can be almost silent on a saved 4 s sound.** Granular, 4s Stereo, frozen at 4.6 s: -57 dB at 100 %, -21 at 97 %;
  frozen 0.2 s earlier or later it's fine. Look at the oldest loudness bins (`Firmware::loudness()`). (Clowns review 4, 2026-12-22)
- **Spectral's overlap can overflow** on extreme sound: `ClownsFirmware.cpp` `overlap()`, -2147483648 + -1, as in Mutable's `stft.cc`; that sample clips to the
  wrong side. (Clowns review 4, 2026-12-22)
- **Clowns FX's Density text "100% random" doesn't fit its screen on a phone** (Clowns review 4). (2026-12-22)

## Open tasks

- **BUILDING §8 says inexact `fidelity.py` cases are "more than 120 dB below the peak"**, but "Beans even grains, LFO > Wave, Freeze clock 2 Hz" is at -96 dB (before this change too). Fix the sentence or look at the case. (same review)

- **`web/tools/fidelity.py` never fails**: it prints a table, and a case that sets the wrong knob only shows as a big number. A limit per case would catch it. (review of the page-1 removal, 2026-12-27)

- **Beans and Clowns still do some things twice.** They share the saved section (`StateSection.h`) and the rate adapters. Kept
  apart, because sharing them would change Beans or do nothing for Clowns: how a loaded recording reaches the
  audio thread (Beans swaps in a new engine, Clowns fills a slot), and `MultiRateAdapter` (Clowns has one rate). With no
  recording to load, Beans turns its Freeze knob Off and Clowns leaves it On, unfrozen: a *design call*. (2026-12-22)

### Engineering
4. **The baseline lives outside the repo** (`/home/claude/baseline-3051426`, 1.2 GB). A new
   sandbox must rebuild 3051426 and recapture it (`docs/BUILDING.md` §7, about 5 minutes). Why:
   the refactor gate depends on it; a durable home would save the recapture. (docs) **Gone from the
   sandbox** since at least 2026-12-21: recapture it before the next refactor. Clowns was compared with
   `main`'s own build instead. (Clowns review 1)
5. **Sandbox repo is shallow** (history starts at 3051426). A clone of `/home/claude/maschine-lab`
   works and has 3051426; a clone of a **worktree folder** (`/home/claude/wt/<name>`) may print
   `error: Could not read …` / `fatal: Failed to traverse parents …` (`docs/BUILDING.md` §2 and
   Known gaps 1 say to clone the repo itself). Open only as: a GitHub
   clone is the one with full history. (docs; final C)
7. **Engines read test hooks from the environment** (`LAB_TEST_NAN_AT_BLOCK` in
   `ResonatorEngine.cpp`, `LAB_TEST_WANDER_SEED` in `core/engine/Wander.h`, via `getenv` at
   construction). Why: test-only paths in shipping binaries; inert unless set (R4 round 2). (core)
9. **`plugin_checks.sh` types ~300 parameter IDs by hand.** Why: read them by name from
   `out/<preset>/params/*.json` so a table change can't desync the tests. A rewrite; ctest
   already catches an ID change. (core; int; final C)
10. **Texts the tables don't carry are typed in the page**: DX7 patch names, chord names, the FM
    ratio table, the inspector's range texts. The page also writes some values differently from
    the device (C♯3 vs C#3, − vs -): whether it should match is a *design call*. Why: one source
    per fact. (core; int)
12. **Rename the engine namespace `lab::mi` → `lab::engine`** together with
    `web/tools/make_gen.py`, which matches `lab::mi::` lines. (core; STRUCTURE)
13. **`web/tools/make_gen.py` anchors on three lines of `ResonatorEngine.cpp`**; it fails loudly
    if they change. Why: brittle generator. (w)
14. **Export the engines' role defaults with the tables**, so the page (`ROLEDEF`) and worklet
    (`NO_KNOB`) stop listing roles by number (fixes Bug 3b). Role numbers stay append-only
    meanwhile. (core; int)
14a. **`web_glue.cpp` reads the voice allocator through `#define private public`**; give the
    engines a small read-only status accessor. (int; map)
15. **stmlib `Random` is one static shared by all instances**: a benign data race if the host runs
    instances on parallel threads; Random Mod doesn't use it. Upstream, can't be edited. (p; HO)
16. **`wanderSeed`'s static counter isn't thread-safe** (constructor only; benign). (R2 nit)
17. **`kMaxParams` is 64** (`core/params/ParamTable.h`); Clowns FX uses 56, Plates 54. Why: headroom
    for new rows. (map)
18. **Comment merged onto one line**, `plugins/plugins/resonator/ResonatorEngine.h`
    (`nonFiniteResets_` comment after `testNanAtBlock_`). (R4 round 2 nit)
19. **`plugin_checks.sh` §15 no longer shows the FX Clip cutting** (the input clip leaves nothing
    over full scale); Frings' Clip test covers the shared path. (R2 nit; R4)
20. **Random Mod checks pass by fixing the seed**, not by making `tools/steps.py` robust. (R2 nit)
21. **Test 17a counts strums but not their times.** (R3 nit)
22. **Synced LFOs aren't bit-exact across host block sizes** (re-lock to song position every
    block; −28 to −84 dB residual between 128 and 4096 frames); NOTES' "block size doesn't change
    the output" should say so. (R3 finding 6)
23. **Build once with NI's SDK** (`--preset maschine-plus`) if its download host becomes
    reachable. (p; HO)
24. **Research harness** (`src/common.h` unchecked `fread`s): not in this repo; probably obsolete.
    (spike)
53. **Unused shared DSP headers**: `plugins/core/dsp/OnePole.h` and `Smoother.h` are included by
    nothing. Why: dead code in `core/` (STRUCTURE: nothing moves into core before a second user).
    Remove, or keep with a reason. (final A)
54. **Page tools use fixed output folders.** `web/tools/smoke.js` always writes to
    `web/out/shots/`, and the tools default to port 8765; parallel agents in one worktree collide.
    `docs/BUILDING.md` §8 now passes a port and folder where the tools allow it. Why: let every
    tool take an output folder. (final C)
55. **The generated pages' "text may be tight" notes.** `python3 web/tools/site_pages/gen.py`
    prints 8 `note (text may be tight): …` lines: 6 `bf` (build-flow boxes), 1 `rf` and 1 `tf`
    on the architecture page. Why: check them in the stills at 390 and 1440 px; a fix is a page change.
    (final C)
57. ~~**The architecture and principles pages are out of date** after `fix/code`~~ fixed, **7b1ebd2**: both
    regenerated against 22f46ad, `DESCRIBES` bumped (docs/LOG.md, "Architecture and principles
    pages to the final code"). (fix/docs round)
56. ~~**The principles page restates team process.**~~ fixed, **7b1ebd2**: its Process section now points to
    the owner's skill (design-buds) and keeps only this project's specifics, as `docs/PROCESS.md`
    does (same LOG entry). (fix/docs round)

74. ~~**Beads: guard three upstream faults in the future engine shim**~~ fixed on `beads/build` (`plugins/plugins/beads/DelayGuard.h`, `BeadsCore.cpp`).
75. ~~**Site pages don't cover the Beads spike.**~~ now item 86.

### Owner / design decisions waiting (flag, don't decide)
59. ~~**Should the published site include `site/NOTES.md`?**~~ closed 2026-12-21: the owner
    answered "Keep them off (Recommended)" (house rules Q7, `design/owner.md`); `docs/BUILDING.md`
    §10 now leaves every `.md` in `site/` out of the publish, and the site was republished
    without it (`docs/LOG.md`, "House rules adopted"). (final code re-review)
25. **Frings FX has no bypass parameter** (validator note). *Parked by the owner.* (p; HO; R1)
26. **Freeze names, class IDs and row order before sharing.** Renamed 2026-12-21 (Plates, Frings,
    Frings FX, new class IDs); freezing was *parked until after the device test*; he has tested all
    seven since (2026-12-26), so it can be asked. (p; HO)
27. **Plates level**: −18 dB per voice (one voice peaks around −20 dBFS); quiet on a phone. (R1;
    w; p)
28. **Plates over full scale at non-48 kHz host rates** (inter-sample peaks via the resampler; up
    to 1.49 at 88.2 k with random automation). Not a bug (R4); level is the owner's call. (R3; R4;
    HO)
29. **Frings FX category is `Fx|Modulation`**; `Fx|Filter` or `Fx|Reverb` might fit better. Ask
    whether the Maschine+ sorts by it. (R1 finding 7; R2)
30. **Velocity does nothing on the Peace models at Vel Target = Strike.** (R2 finding 3)
31. **"Amt 50 %" means different things per jack** (curves differ per input). Designers should
    know before writing help text. (R3 finding 4)
32. **Mode ADSR at default Decay 50 %**: the LPG tail swamps Env Rel; a lower Decay could be
    suggested for that mode. (R3 nit)
33. **Spec text gaps (Pitch Hold)**: with Pitch Hold On the Note source keeps the held value;
    turning On recalls the last MIDI pitch; old saves load as On. (R4 round 2; HO)
34. **Chord jack values**: every note of a chord in one block uses the first note's jack values.
    (R4 finding 4; HO)
35. **Sym Chord at Polyphony 3–4 shows %** (upstream has no names; names would be invented).
    (p "Can't be built exactly")
36. **Builder choices the spec left open** (12 items in `plugins/NOTES.md` "Builder choices"):
    confirm or change. (p)

62. ~~**Frings' blend polarity is a trade-off**~~ decided by the owner, 2026-12-21: automatic level
    matching ("Yes do it for any settings  that get quieter"); with it the plain ODD + EVEN keeps
    more of the sound than the inverted one, so the blend adds them as the module does (spec v1.7
    "Outputs"). (outputs, 2026-12-21)
64. **`tests/outputs_check.py` tests at 48 kHz only**, one note pattern; the knobs' smoothing and the
    level matching run at 48 kHz inside the engine, so other host rates should match, but no check
    says so. (outputs, 2026-12-21)
65. ~~**Level matching is held short by the peak rule on some sounds**~~ closed: the owner removed
    the peak cap (2026-12-21, "Yes, remove the cap"), so blends now match in full. (outputs)
66. ~~**The peak rule ducks hits.**~~ closed with 65: no peak cap, no ducking. What is left is the
    boost itself falling over 20 ms where a blend stops cancelling (largest applied-gain step 3.9 dB
    per 10 ms, Frings String Polyphony 2; median 1.4 dB). (outputs)
67. **Level matching overshoots on one sound** (Frings FX Modal, Polyphony 4, percussive input):
    within each hit the blend swings between cancelling and adding, and the boost made up on the
    first part carries into the second for its 20 ms fall: +0.7 dB above the outputs heard
    separately over the whole render (the check allows this one sound up to +1.0 dB, elsewhere
    +0.5). A shorter fall leaves other sounds short; no setting tried met both (simulated over 22
    sounds). (outputs, 2026-12-21)
68. **Matched blends can peak above full scale on Plates** (no clip switch there): the peak cap is
    gone by the owner's choice, and the measured peaks go up to +5.7 dB above the louder output.
    Plates' 1/8 voice gain leaves 18 dB of room for one voice, so overs need several loud voices.
    (outputs, 2026-12-21)
69. **The checks don't pin the level matching's own numbers** (fresh review of 29653b7).
    `plugins/tests/bitidentity_expected.txt` lets a listed render change by any amount (halving the
    +12 dB limit still passed both harnesses), and `testOutputPair` in `mi_tests` checks what the
    timings do (level within −1 / +0.5 dB, boost steps ≤ 0.5 dB per 10 ms), not the timing constants
    (100 ms power, 100 ms rise, 20 ms fall, 10 ms warm start) or the +12 dB limit themselves. Why: a
    later change to them would pass unnoticed. Fix: record each listed render's expected level (or
    hash) and test the constants and the limit directly. (review, 2026-12-21)
70. ~~**The rename kept the state magics `RRES`, `RRFX` (and `PVOI`).**~~ Decided by the owner,
    2026-12-21: "Change it too" → the tags are `PLTS`, `FRNG`, `FRFX`; saves of the earlier builds
    don't load; `tests/renamed.py` maps the baseline's tags for the harness (only bytes 0–3).
    (rename, 2026-12-21)
71. **Old names left in shared identifiers**, not renamed so the Beans and Clowns branches merge
    cleanly (owner: "I'll have them deal with the internals"): `plaits_flow`, `rings_flow` and the
    `{{PLAITS}}` / `{{RINGS}}` placeholders in `web/tools/site_pages/gen.py` and
    `architecture.body.html`; the web glue's `rr_*` exports. Rename when nobody else is editing
    them. (rename, 2026-12-21)
72. ~~**The renamed build hasn't been on the Maschine+.**~~ closed 2026-12-27: all seven work there (owner,
    2026-12-26: "everything is tested and working"; which builds he had on isn't recorded). Was: Plates, Frings and Frings FX were ticked as
    working on the builds before the rename; the new class IDs mean a fresh RESCAN, and the old
    `Plaits.vst3`, `Rings.vst3`, `RingsFX.vst3` folders should be deleted from the card
    (`INSTALL.md` §3). (rename, 2026-12-21)

### Beads (`beads/build`, 2026-12-21; renumbered at the merges with `main`)
85. ~~**Beans on the web playground.**~~ done (`docs/LOG.md`, "Beans and Beans FX on the playable page").
86. ~~**Architecture page: Beans, `MultiRateAdapter`, `StateSection`**~~ done (same entry).
87. **Marbles' LagProcessor reads one value past its curve** when a phase rounds to 1.0
    (`marbles/random/lag_processor.cc`, `lut_raised_cosine`): every plug-in, Random LFO shape and Random
    Mod. Multiplied by 0, so silent. Reproduce: `tests/beads_sanitizers.sh quick` (the known report). Fix:
    keep the phase below 1 in `engine/Wander.h` and `LfoVoice`; the shared `.so` bytes change. (`beads/build`)
88. **Beans: the "change of clock" save test can't fail.** `beads_tests` saves about 10 ms after the change is over, so it
    passes on the old, broken code too. Save during the change. (Beans final review, plug-ins)
89. **Beans: the torn-copy test misses a broken lock in 2 of 6 runs.** Check 14 finds torn copies, but not every time. (same)
90. **Beans FX: Freeze set while the plug-in is stopped, then saved before any sound has run, saves no recording.** Unlikely
    on the Maschine+, whose engine runs all the time. (same)
91. **The page's footer is old** (it says params-spec v1.4; the header line was removed 2026-12-22). (Beans final review, web)
92. ~~**Safari pausing the page's sound** (a call, a locked phone): the button still says Sound on~~ fixed 2026-12-22: the next
    tap or key starts it again, and the line above the screens says it's paused. Checked by suspending the sound in Chromium, not in Safari.
73. **Tools need a clean build after a new header in `upstream/beads_shim/`**: ninja doesn't notice a header that
    now comes first on the include path. (`beads/build`)
76. **Listen for a dropout when Quality changes** on Beans FX, at the smallest buffer: the change costs about 0.1 ms in one
    block here, perhaps 0.5 ms on the Atom, inside the fade. (review 2026-12-21, F3)
77. **A short blip is possible on undo with Beans playing**: the old engine plays on with the new knob values for the few
    ms the new one takes to build. Read in the code, not heard. (review, F4)
78. **`DelayGuard::sinceTick_` has no upper limit**: about 12 hours in Delay with Seed patched and no tick overflow it. Fix:
    stop counting at `kSpacing`. (review, nit)
79. **Beans FX, small:** a delay saved unfrozen with Size between 98 and 99 % reopens as a cloud; the engine replaced by a
    load (about 1 MB) stays in memory until the next save or load. (review, nits)

### Beans on the page (`beans/web`, 2026-12-21)
80. **Test Beans on an iPhone in Safari**: load, sound, the Freeze switch, the diagram's smoothness. WebKit couldn't be
    installed here. (`beans/web`)
81. **`web_beads.cpp` copies the render steps of `BeadsPlugin.cpp`** (adapters, the fade around Quality, `ahead()`), about 60
    lines, because they live in the VST3 class. Why: one source per fact. Move them to a header both use. (`beans/web`)
82. **Jacks view isn't redrawn when the plug-in changes** between Plates, Frings and Frings FX, and is empty until a knob
    moves. Reproduce: load the page, look at Jacks; or pick Frings, move a knob, pick Plates. Beans redraws it. Not fixed
    because those three must stay unchanged in this work. (`beans/web`)
83. **Beans' Pitch reads "-0.0 st"** just left of the middle (travel -0.056 to -0.070): `formatPitchTravel` in
    `BeadsParams.h` rounds a tiny negative. The page shows "+0.0 st". (`beans/web`)
84. *Design calls:* newest sound at the diagram's **left** (as Time reads; `design/beads/concepts/shared.md` says right,
    `jam.md` turn 2 left); whether Freeze also belongs by the pads. Coordinator,
    2026-12-21: keep both as built while the owner looks at the stills. (`beans/web`)
93. **Where plug-ins still differ from the knob-order rules** (`STANDARDS` §4 "Knob order"). Plates, Frings and Frings FX
    follow them since spec v1.9 (2026-12-22). What's left needs the owner's word: **Clowns, Clowns FX:** patching starts
    on page 3, with Blend. **Names:** V/Oct (Clowns) is Key/Fixed everywhere else; In Gain
    (Clowns FX) is Input Gain elsewhere; a jack's LFO shape is "LFO" on Beans and "Shape" elsewhere. **One name, two
    things:** Spread (Clowns), and Position (Frings: where the string is struck; Clowns: where in the recording). The
    order is `displayOrder` only, safe for saves. (owner, 2026-12-22)

## Next up

95. **Docs, second pass** (plan agreed 2026-12-27; steps 1–3 done). Why: an agent asked about the touch strip read 227 KB
    where about 30 KB would have done. Left, by the plan's numbers:
    4. small `CLAUDE.md` files in `plugins/`, `web/` and `design/`, which load only when an agent works there;
    5. one home per fact: other docs link to it. No stated preference of his is lost; a reversed decision in
       `design/owner.md` gets a "replaced by" mark, his words untouched (known: names "rings and plaits" 12-18; what Clowns
       offers 12-21; Spread, dropped and restored 12-21; older plug-ins keep their knob order 12-22; and `design/clouds/owner.md`);
    6. a behaviour table (strip, pads, Freeze, outputs, what saves, per plug-in) and short pattern files: the source of 96;
    7. history to `docs/archive/`, after pulling out what's still live (the 12 open builder choices in `plugins/NOTES.md`, item
       36; the naming rule in "Names"). About 40 code and tool files name these docs: fix the links in the same change;
    8. this file keeps only open items; new `LOG.md` entries are about 5 lines;
    9. a check for dead links, oversized start-up docs, finished work marked "landing", and site pages that don't match their
       source. A fresh reviewer confirms no rule was lost. Then rerun the touch strip test to prove it.
    Also: `dist/plates-frings-wip.tar.gz` holds all seven plug-ins now, and old copies of it are about 47 MB of the 67 MB git
    history: put new archives in GitHub Releases, under a true name.
96. **The site as the project's design system.** *Design loop.* Owner, 2026-12-27 (verbatim in `design/owner.md`): playable
    versions, and also "here’s how all this stuff works and how you should make decisions". Built from the same files agents
    read, no second copy. Proposed parts, for the designers to challenge: Play, How it works (the behaviour table), Patterns, Making
    decisions, Architecture, Status. **synths-to-go is a reference, not a template:** "the synths to go site is *not*
    perfect…make the best decisions for this don’t just copy that verbatim". Known gaps today: the principles page is a
    hand-written summary, and it has neither the knob-order rules nor "no setting that does nothing".
97. **The playable page's "Gaps" list is old.** It says how far the strip pushes Morph / Position "isn't set"; the engines
    add the full range (`PVoiceEngine.cpp`, `ResonatorEngine.cpp`). `ResonatorConfig.h` also still calls the strip's chord steps
    an open owner question; he said "yes" (2026-12-19). Check every line of it; goes with 91 and 96. (2026-12-27)
98. **Two house rules now differ from this repo's docs.** REC-3 says to read all of `docs/` before working; here it's by task
    (`CLAUDE.md`). TALK-2 cites a line of the old `HANDOFF.md`. *Owner:* change them in adamtrabold/housekeeping? (2026-12-27)


61. **Knob reset to default (parked, owner "Not now", 2026-12-21).** Maschine+ has no stock reset
    for a knob's value (ERASE + knob clears modulation only). The likely route is an OS 2.4 Lua
    script on the plug-in page (double-tap, or ERASE + double-tap) using knob-touch events; it needs
    Adam to export Custom Resources once. Unproven: whether the stock plug-in page takes the hook and
    whether a script can land exactly on the default.
60. **Presets: a way to save them, then show them in the Maschine+ browser** (NKS presets, previews,
    artwork). The plug-ins load from the plug-in menu only; the browser lists presets and ours ship
    none. Next on the roadmap after the device test, he said on 2026-12-21; starts with a design pass with him: how
    saving works on the unit. (owner 2026-12-21, verbatim in
    `design/owner.md`; `HANDOFF.md` "Next jobs")
0. ~~**Land the refactor**~~ done 2026-12-21: merged to `main` (99d7367; owner decision logged at
   9d1031c), pushed, site published. (HANDOFF)
58. **Mark the VST3 SDK headers as system headers** (`SYSTEM` include directories), so the build
    stops printing the SDK's pre-existing `-Wpragma-pack` warnings around our own. Why: our
    warnings get lost in that noise. (final code re-review)
37a. **Beans device test** (`INSTALL.md` "Beans"): above all, save, close and reopen with a frozen Beans FX;
    a state is 785 KB. (design/beads/spec.md)
37. **Device test** (`INSTALL.md`; `HANDOFF.md` "Not known yet"). All seven work (2026-12-26); no answer recorded for: ~~page 2+ visible?~~ (yes, 2026-12-26), per-note pressure, MIDI into
    an insert effect, label redraw, tempo/song position, CPU on the Atom, transport cutting Frings
    tails, Pitch Hold by ear, pad 1's note number, note-name octave (R3 finding 5), whether the
    Maschine+ sends 0-sample blocks (R1). (p; HO; R1; R3)
38. **Then, by result:** if labels don't redraw, `restartComponent
    (kParamValuesChanged)` from the UI thread on Engine/Model changes. (p; HO)
39. **Chord spacing B2** (0 vs 3 ms; `tests/chord_spacing_variant.sh`): owner listening test.
    (p; R2 finding 1)
40. **iPhone test** of the page's load and touch feel (the 4-voice cap may be liftable). (w)
41. **Dark mode for the site.** *Parked by the owner* ("A" → light only, 2026-12-21).
42. **Desktop VST with a module-like UI.** *Parked by the owner* (2026-12-18).

## Done

Fixed by the refactor and integration (2026-12-21, `refactor/integrate`):
- Web build only ran in the old sandbox (snapshot, hard-coded paths) → builds from `plugins/`
  directly, **d002aa5**; failed again after the core refactor → **b36d573**. (map; core; docs)
- `fidelity.py` couldn't run from a clone → web side rendered in Node, **cfd6773**. (w; docs)
- `dist/` and `mi.wasm` were 3051426's builds → rebuilt from the refactored code, **05290c6**.
- zig not pinned in the native build → **71755e8**.
- Page and worklet typed their own knob tables → `site/param-tables.js`, **906859a**; web glue's
  copy of the Frings FX Mix → `core/engine/DryWetMix.h`, **0d44d71**.
- `build-prof.sh` wrong file and flags → `web/build.sh --prof`, **d002aa5**; `package.sh` wrote
  `plugins/dist/` → top-level `dist/`, **d002aa5**.
- `LAB_PAGE1_PATCH` scope, `lab_mi` linking the VST3 SDK, a stale `rate_tests.cpp` comment →
  **67b4ab9**; duplicated rows, plug-in class, controls → **c31401a, 80a2d8f, 0736ae7**.
- `probe.js`, `samples_test.js` broken against the current page → **ff84fc7**.
- 39a. Architecture page to the new layout, plus a principles page → **209e568**; their generator
  in the repo → **4b80628, 2251b1c**.
- `web/NOTES.md` still told agents to run the removed `tools/snapshot.sh` → marked historical
  (`fix/docs`, 2026-12-21).

Final review, 2026-12-21 (`fix/code`, on `main`):
43. ~~**Layer rule not enforced for every header**~~ fixed, **8d445f4**: `core_layer_check`
    compiles every `core/dsp`, `core/params`, `core/engine` header without the VST3 SDK;
    `lab_engine` → `lab_params`, `lab_vst` → `lab_engine` declared. (final A, blocker B1)
44. ~~**`-Wall -Wextra` only on the plug-ins**~~ fixed, **2ac45f8** (`lab_target_warnings`). (final A)
45. ~~**NI-derived files without a dated "Modified" line**~~ (`tests/common_tests.cpp`,
    `tests/CMakeLists.txt`) fixed, **2ac45f8**. (final A)
46. ~~**`kVendor` typed twice**~~ fixed, **ebc4733** (`lab::params::kVendor`). (final C)
47. ~~**`package.sh` names the three plug-ins**~~ fixed, **4bb8af2** (packages every bundle in the
    build; use a clean build). (final A)
48. ~~**`plugin_checks.sh` §17d hard-codes `out/page1`**~~ fixed, **4bb8af2** (second argument or
    `LAB_PAGE1_BUILD`). (final A)
49. ~~**`DryWetMix::process` divides by zero before `prepare`**~~ fixed, **ed7f039** (renders
    identical; `mi.wasm` bytes changed). (final A)
50. ~~**`ParamEffect` silently falls back to ID order**~~ fixed, **ebc4733**
    (`isValidDisplayOrder`, `static_assert` per plug-in). (final A)
51. ~~**`make_param_tables.py` page-1 check**~~ fixed, **bef6830**. (final B)
52. ~~**Small code nits**~~ fixed, **8d445f4, ebc4733, ed7f039, bef6830**: `FormatName` in its own
    header, unused `NotePlugin::info()` and the `kMaxParams` alias removed, header comments,
    blank lines, engine includes from `core/`, `web/build.sh` quoting, `render.js` usage. (final A, B)

Closed before the refactor: R1 B1/B2 and findings (verified in R2); R2's missing owner quotes;
R3 B1 (verified in R4); R4 B1 hot-input NaN (input clip and recovery guard, 3ff2e37).
