# Log

What changed, newest first: one entry per change that landed or is landing. Each says **what**,
**why**, the **owner decision** it rests on (verbatim lines are in `design/owner.md`), and the
**proof** (checks run). Add your entry at the top in the same commit as the change. Rules:
[`STANDARDS.md`](STANDARDS.md) · process: [`PROCESS.md`](PROCESS.md) · how to run the checks:
[`BUILDING.md`](BUILDING.md).

Status words: **landed** (on `main`), **landing** (on a branch, under review or integration),
**parked** (owner said not now). Every entry below that says "landing" has since landed on `main`;
the branches it names are gone.

Entries before 2026-12-21 were written afterwards from `git log origin/main`, `design/owner.md`,
`plugins/NOTES.md`, `web/NOTES.md` and the review files. (The sandbox clones are shallow and start
at 3051426; `git log origin/main` on GitHub has the full history back to 2366d2e.)

---

## 2026-12-27 — Docs: read by task, a one-page handoff, facts corrected (landed, `main`; site published)
- **What:** `CLAUDE.md` has a table of what to read for each kind of task, in place of the three reading lists (`HANDOFF.md`, `README.md`,
  `PROCESS.md`). `HANDOFF.md` is one page; its old text is `git show 916e6a6:HANDOFF.md`, and its "Architecture in brief" is now `plugins/STRUCTURE.md`
  "In brief", still checked against the code by `gen.py`. Wrong or old facts fixed in the specs, `CONTEXT.md`, `INSTALL.md`, `STRUCTURE.md` and the backlog.
- **Why:** starting up took about 187 KB of reading, and the handoff listed finished work as next.
- **Owner:** 2026-12-27 ("Docs cleanup first (Recommended)"). **Left:** BACKLOG 95, 96.
- **Proof:** no plug-in, web engine or playable-page file changed. `gen.py` runs clean; both generated pages checked at 390 and 1440. Fresh review:
  `docs/reviews/2026-12-27-docs-startup.md`.

## 2026-12-27 — The page-1 fallback is gone (landed, `main`; site published)
- **What:** removed the second build (`LAB_PAGE1_PATCH`), its Patch knob and setups, `param_tables/page1/`, its tests, and on the
  page the "If page 2 doesn't show" switch, the "Page 1 always shows…" lines and unknown ?1. The other unknowns move up: ?1 pad pressure,
  ?2 MIDI into an effect, ?3 screen redraw, ?4 tempo (older notes use the old numbers). A dead "?7" mark on Note Base is gone too. No knob, ID, default or sound of a real plug-in changed;
  Patch's engine role number stays, retired and unread, because role numbers are append-only (Beans' was the last one, so it is gone).
- **Fixed by it:** `page_dump.js` crashed on the switch (BACKLOG 94), the switch's wrong note (3a), the two builds' differing IDs (63).
- **Harnesses:** the bit-identity scripts leave a baseline's page-1 cases out; the baseline was rebuilt from 3051426 with the
  recipe in `BUILDING.md` §7. `dist/` repackaged: new bytes, same sound, so nothing to reinstall.
- **Owner:** 2026-12-27 ("Sure").
- **Proof:** 420 random-setting renders (60 per plug-in, half the knobs moved, notes, bend and strip), `main`'s build against this one: audio and saved
  states identical, all 420. Web engine: 140 of 140 identical. Exported tables identical to `main`'s. Native harness 583 + 6 as listed, states
  12/12; web harness 557 + 6. Page dump against `main`'s page: only the switch, its lines, ?1 and the renumbering differ. Validator 47/0 × 7, ctest 8/8, `plugin_checks.sh`
  passed, tap test 44/0, smoke `errors: none` at 390 and 1440. Fresh review: blocked, then passed
  (`docs/reviews/2026-12-27-no-page1.md`). **Not tested:** a Maschine+.

## 2026-12-26 — Device test 1 answered: knob pages show (landed, `main`)
- **What:** all seven plug-ins show more than one page of 8 knobs on the Maschine+. Recorded in `HANDOFF.md`. The page-1 fallback (`LAB_PAGE1_PATCH`,
  its tests, the page's "If page 2 doesn't show" switch and unknown ?1) has lost its reason; still there until the owner says to remove it.
- **Owner:** 2026-12-26 (knob pages).

## 2026-12-26 — All seven plug-ins work on the Maschine+ (landed, `main`)
- **What:** the README status table ticks "Works on Maschine+" for Clowns, Clowns FX, Beans and Beans FX, so for all seven; `HANDOFF.md` says so. Docs only. The answers to the
  detailed device tests (`INSTALL.md`: knob pages, pads and strip into an effect) aren't recorded yet.
- **Owner:** 2026-12-26 (Clowns; then everything).

## 2026-12-22 — Plates, Frings and Frings FX follow the knob-order rules (spec v1.9; landed, `main`; site published)
- **What:** knob order (`displayOrder`) and five names; the pages are in `design/params-spec.md` v1.9.
  - **Plates:** Out > Aux next to Spread on the last page, Glide on page 2, Random Mod's amount on page 3; jacks in page 1's
    order (Model, Harmonics, Timbre, Morph, FM, Level). Mode → Play Mode, Pitch → Key/Fixed.
  - **Frings:** the envelope first on page 3. Pitch → Key/Fixed. Pages 1 and 2 stay as they were: the mockup had Tune and Bend on
    page 1, but Tune doesn't change the pitch and does nothing on Modal, so Velocity and Pressure stay there.
  - **Frings FX:** Polyphony on page 1, Input Gain (was Input) on page 2, Dry/Wet (was Mix), the envelope first on page 3.
  - Page-1 fallback: Patch now displaces Polyphony on Frings FX.
  - **STANDARDS 3b (no setting that does nothing):** every engine and model in every mode, and every knob in each, measured on all three.
    Each knob does something in some setting. The page now dims the ones that are off: Decay and LPG Colour (Drone, and engines with their own
    envelope), Out > Aux on 6-Op FM, Frings' Tune on Modal, Frings FX's Strum and Strum Rate at Polyphony 1. Open: Frings' Tune, two sounds in Drone (BACKLOG).
  - The page's own wording follows. `plugins/tests/renamed.py` maps the baseline's five titles and its knob order (read
    from the committed tables), so the bit-identity harness still works; a build with another order fails it.
- **Why:** the owner: "There are new standards for a few things in the maschine lab repo. Make sure plates and frings follow
  them"; shown mockups of every page: "Proposed is great"; then, on Frings' Tune: "I want it to work like the module so don’t change the
  functionality change the layout".
- **Proof:** tables differ from 73dcf1e's only in page, slot and those titles. 360 random-setting renders (120 each, fixed
  seed), old against new: all identical, and so are the saves; each old save loads, re-saves the same bytes and sounds the same. Both
  bit-identity harnesses pass (native and web); run on the old build, the native one fails, as it should. Beans' and Clowns'
  four `.so` files and `mi.wasm` are byte-identical to `main`'s (aa54845). Validator 47/0 × 7 and ctest 8/8 in both builds, `plugin_checks.sh` passed. Page
  dump: only Plates, Frings and Frings FX lines differ; smoke `errors: none`; Impeccable 22, as before. Self-checked; no separate
  review (order and names only). **Not tested:** a Maschine+.

## 2026-12-22 — Playground header: only the "code on GitHub" link under the title (landed, `main`)

- **What:** the line under "Maschine+ plug-ins" now holds only the repo link. Owner: "Remove everything but the code on GitHub link in the copy underneath the site title".
- **Checked:** smoke at 390 and 1440, `errors: none`; still shown to the owner before publishing.

## 2026-12-22 — Playground: no Sound button, sound always on (landed, `tweak/sound-always`)

- **What:** removed the Sound button, its on/off toggle and the "Play sound on this page?" dialog; the first tap or key anywhere starts the audio. Status line before that: "Sound starts with your first tap or key". Tests that pressed the button (`smoke`, `shots`, `probe`, `samples_test`, `clowns_loudness`, `tap_switches`, `page_dump`, `panel_shots`) now tap the header. Owner: "I’m tired of the sound button just remove it and have sound always on".
- **Then (owner: "I don’t need the status line. I do need a link to the repo somewhere."):** the status line under the panel is hidden; it shows only when something needs you (an error, the device pausing the sound, the phone voice cap with its "lift" link). A "code on GitHub" link to the repo is in the header line. `clowns_loudness.js` reads the peak from the engine instead of the line.
- **Checked:** smoke at 390 and 1440, every tab sounds, `errors: none`; Impeccable 22 before and after; stills before/after shown to the owner.
- **Not checked:** `page_dump.js` fails on main too (`fbToggle` at page load, pre-existing): BACKLOG.

## 2026-12-22 — Clowns FX: AutoFreeze and Gaps, the strip on Freeze, 4 seconds in full quality (landed, `main`; site published)
- **What:** two knobs at the end of the table, **AutoFreeze** (54) and **Strip Frz** (55), both Off, and three longer memories at the end of the Quality
  list. New file `ClownsHolds.h`. Off, the sound is the module's, sample for sample. Spec section 9.
- **Why:** the owner: "I actually like those additions — we just need to figure out how to make them work well" and "You can build all the stuff too".
- **How it works well:** the spot is picked among the loud parts of what is held, so it doesn't land in silence.
- **Saved projects:** qualities 0-3 save and open as before; longer recordings carry their own sizes in the same section. No conversion needed.
  Host automation of Quality would mean something else (the list grew from 4 to 7); nobody has any.
- **Reviewed:** `docs/reviews/2026-12-22-clowns-4.md`, rounds 3 and 4.
- **Proof:** `clowns_checks.py` 22h; `clowns_fidelity.py` identical in every mode and quality; the page equals the plug-ins. Not tested: listening, a Maschine+, Safari.

## 2026-12-22 — Clowns is only what pads can play; on/off knobs switch with a tap; two rules for every plug-in (landed, `main`; site published)
- **What, plug-in:** Clowns (the instrument) is always Resonestor: no Mode knob, 52 knobs. Feedback takes Mode's place as knob 1, so page 1
  matches Clowns FX and Beans FX (the knob-order standard). LFO Phase moves to page 2, so the ADSR and jacks
  still start on page 3 with the same ids. Quality's names lose the seconds. Position (knob and jack) stays within 13 to 97 %, because the ends are silent. Blend To starts on Feedback, so the Blend jack does something. Freeze survives a new Quality.
  **New class ID and state tag** (`CLNS`), as every id on pages 1 and 2 moved; it had been on no Maschine+ that we know of. Dry/Wet in Resonestor reads "100% clean" at both ends. **Clowns FX** keeps
  all six modes; its sound, ids and class ID don't change.
- **Reviewed:** `docs/reviews/2026-12-22-clowns-4.md` (blocked on texts and docs; all fixed here).
- **What, page:** Clowns' tab without modes. One tap on an on/off knob, or on its screen, switches it, in every plug-in (Clip, Pitch Hold, Freeze,
  Seed Latch, Drone); Space and Enter too.
- **What, rules:** `CLAUDE.md` 9, `docs/STANDARDS.md` 3b (which settings a plug-in shows) and 6 (tap).
- **Why:** the owner: "Any mode should not give me settings that don’t do anything…" and "On the freeze/on off controls I want to be able to tap the
  button or the screen on the website (true for any plugin)" (`design/owner.md`, 2026-12-22).
- **Proof:** Clowns and Clowns FX equal the unmodified firmwares sample for sample (`clowns_fidelity.py`); the page equals the plug-ins, 28 of 28;
  a pad is heard at every Position, also with Texture at its ends; Density 92 % still rings after 20 s on all 16 pads; `tap_switches.js` 40 taps, no failures; all 16 pads sound on the page at
  phone and desktop size. Not tested: listening, a Maschine+, Safari.

## 2026-12-22 — Standard: knob order for new plug-ins (landed, `main`)
- **What:** seven rules in `docs/STANDARDS.md` §4 "Knob order", pointed to from `STRUCTURE` "Adding a plug-in". Docs only; existing plug-ins unchanged (BACKLOG 93 lists where they differ).
- **Owner:** 2026-12-22 (knob-order rules).

## 2026-12-22 — Beans and Beans FX: knob order like the other plug-ins (landed, `main`; site published)
- **What:** only `displayOrder` (`BeadsParams.h`). Bank is knob 1 on Beans, Feedback on Beans FX; page 1 matches Clowns FX knob for knob; page 2 has each Amt under its knob; page 3 starts with the envelope; Assign To follows the Assign jack. `design/beads/spec.md` v1.3 has the pages. `dist/` repackaged.
- **Why:** the owner: "Make sure knob order follows patterns from other plugins and is logical."
- **Proof:** the four exported tables are identical apart from page and slot. The other five `.so` files are byte-identical to `dist/`. Validator 47/0 × 7 and ctest 8/8 in both builds. 80 random-setting renders, old against new: 60 identical; the other 20 use the module's randomness, and the old build differs from itself there too. `plugin_checks.sh`: its Beans text check read knobs in page order and now sorts by ID. Page dump: only Beans and Beans FX lines differ; `smoke.js` no errors. Self-checked; no separate review (order only).

## 2026-12-22 — The page: the clock switch says what it does, Clowns says why it's silent (landed, `main`; site published)
- **What:** page only; no engine, table or plug-in change.
  - The switch reads "Drum loop on/off" on an FX tab with the drum loop going in, "Clock on/off" everywhere else. The Random Mod copy follows it.
  - Clowns: in Granular, Stretch, Loop, Spectral and Oliverb pads make no sound (nothing comes in), and the line under the screens now says so.
  - Clowns: a Granular, Stretch or Loop drone builds only with the pitch at C4. The last note stays on V/Oct and shifts the feedback on
    every pass. With another note held there, the line says which and what to tap.
  - When a phone pauses the sound by itself, the line above the screens says so and the next tap starts it (BACKLOG 92).
  - The top line ("Spec v1.2 · 18 Dec · not on the unit yet") is removed.
- **Why:** the owner: "Clowns sound isn’t working. Also clock on off isn’t what the toggle is doing on all fx tabs." and "Let’s remove the “on the unit” status from the page."
- **Proof:** reproduced in Node with the page's engine: last pad E3, then Feedback 100 %, Density 20 %: Granular stays near -77 dBFS
  for 22 s; C4 reaches -3. In Chromium at 390 and 1440: the switch's name and sound on all seven tabs, the drone after E3 and then C4, no errors.
  Resonestor pads sound at both sizes (peaks -6 to -10 dBFS). **Not tested:** Safari, an iPhone (WebKit can't be downloaded here).

## 2026-12-22 — Clowns and Clowns FX on top of Beans: seven plug-ins together (landed, `main`; site published)
- **Reviewed:** fresh review 3 of bf198b0, Pass (`docs/reviews/2026-12-22-clowns-3.md`). Its doc fixes are in the landing commit.
- **What:** `main` with Beans and Beans FX merged in. One build, one `mi.wasm`, one page with seven tabs (two rows on a phone).
  - **How a frozen Clowns recording is saved is settled:** the shared section (`core/vst/StateSection.h`), tag `REC1`,
    version 1, instead of Clowns' own tag and checksum. No project had the old one. From now on it is permanent.
  - Clowns uses the shared rate adapters. What stays apart from Beans, and why: `docs/BACKLOG.md`.
  - Review 2 (`docs/reviews/2026-12-22-clowns-2.md`): INSTALL warns that drones are loud; Resonestor's strings never stop
    from about 86 % Density, not 95 % (measured again); a NaN no longer silences `PageLevel` for good.
  - `web/tools/stamp_assets.py` gives `clowns.js` a versioned address too, so an old copy never meets a new page.
  - Checks: Beans stays section 21 of `plugin_checks.sh`, Clowns is 22, with 14 damaged or foreign recordings and 60 random damages.
- **Why:** the owner about Beans and Clowns: "I don't want their code fucked".
- **Proof** (clean build, against `main`'s own build of 6517b6f):
  - Plates, Frings, Frings FX, Beans, Beans FX: `.so` files, `moduleinfo.json` and tables byte-identical in both builds.
    500 random web renders (100 each) and their messages identical; 601/601 in `bitidentity_web.js` against `main`'s corpus.
    Page dump: only the page's own text. 40 of 42 panel stills identical once both pages have the same header, the
    other two show the header (the taller one moves the phone panels by a fraction of a pixel).
  - Clowns and Clowns FX sound as in 5b4a840: 168 plug-in renders and 200 web renders, random knobs, identical.
  - Validator 47/0 × 7 and ctest 8/8 in both builds; `plugin_checks.sh` passed; `fidelity.py` ran, `clowns_fidelity.py` 48/48,
    `clowns_level.js` all ok; `web/build.sh` reproduces `mi.wasm` (`ced5dd53dd53…`); no overs at the speakers in any mode; smoke
    `errors: none`, every address reopens its tab; Impeccable 22, as on `main`.
- **Not checked:** nobody has listened, and nothing of Clowns has run on a Maschine+.

## 2026-12-22 — Publishing stamps the page's files with a version (landed, `main`; republished)
- **What:** new `web/tools/stamp_assets.py`, run on the publish copy (`docs/BUILDING.md` §10): `param-tables.js`, `engine-worklet.js` and `mi.wasm` are loaded as `…?v=<hash>`. `site/` itself is unchanged.
- **Why:** right after Beans went live, a browser that still held the old `param-tables.js` got the new page and an empty panel (no knobs, no pads). It would have happened with every new plug-in.
- **Proof:** reproduced locally with the previous tables and the new page; with the stamp the page asks for a new address and plays, phone and desktop, no errors.

## 2026-12-22 — Beans and Beans FX (landed, `main`; page published)
- **What:** the two plug-ins, their page on the playground, and `dist/` with all five. README status updated; INSTALL §6 says to test in an empty project.
- **Why:** the owner: "I want to just build the module for maschine"; "Playground on the website when it’s ready"; the page's stills: "Yes, publish it".
- **Proof:** `docs/reviews/2026-12-21-beans-final-plugins.md` (Pass), `…-final-web.md` (blocked on two), `…-final-web-delta.md` (Pass). Not tested: a Maschine+, Safari, listening.

## 2026-12-21 — Final web review: fixes (branch `beans/web`)
- **What:** `#frings` and `#frings-fx` open their own tabs again (the merge had dropped main's line; `smoke.js` now reloads every
  plug-in's address). On the generated pages and in `plugins/STRUCTURE.md`, statements that Beans made untrue: the
  DSP's rate, five files per folder, the block sizes, who uses which shared code, the tests and tools list, the state's
  section, "none is planned yet". Beans' texts on the page take every knob name from its exported table (Key/Fixed in the
  Jacks caption).
- **Why:** `docs/reviews/2026-12-21-beans-final-web.md`, blockers B1 and B2, finding 1.
- **Proof:** every statement on both pages re-read against the code; page checks as in `docs/BUILDING.md` §8. No code under
  `plugins/` changed; `mi.wasm` unchanged.

## 2026-12-21 — Beans and Beans FX: review fixed, merged with `main`, renamed from Beads (landed, `main`)
- **What:**
  - **Names:** the plug-ins are **Beans** and **Beans FX** (bundles, menu, tables, tests, docs). "Beads" stays where it means
    Mutable's module or its code, and in folder, file and C++ names (`plugins/NOTES.md` "Names"). Class IDs and state
    magics (`BEAD`, `BDFX`) are unchanged.
  - **Merged with `main`** (spec v1.7 and later). Backlog items renumbered (73–79, 85–87), checks section 20 to 21.
  - **Review blocker B1 fixed:** a frozen recording whose checksum is right always comes back; before, an odd value beside it
    (the long loops of an unclocked delay) made the loader drop it. Two more faults found and fixed on the way: a
    recording frozen by a clock was let go on opening behind a rate converter, and a delay saved while changing
    clock opened at the old length.
  - **Spec v1.1–v1.2** (`design/beads/spec.md`): Dirty Tape's level at Dry/Wet 0 %, fault 2's guard, the names.
- **Why:** the owner: "The frozen recording has to save. If I save the project, close it, and open it up, it needs to be there
  with all the same settings and stuff"; "Great let’s change the name from beads to beans".
- **Proof:** on the tree merged with the rename and the web page. Validator 47/0 × 5 in both builds, ctest 6/6 × 2,
  `plugin_checks.sh` all passed (Beans: 0 of 97 checks failed), `beads_reference.py` all identical. Plates, Frings and
  Frings FX `.so` files byte-identical to `main`'s `dist/`. Both bit-identity harnesses pass (native 12/12, 614 + 6 as listed,
  states 18/18, 62/62; web 595 + 6 as listed); `fidelity.py` 44 cases. Before the fix the new test lost 99 of 2,064 frozen
  settings; after it, `beads_tests sweep 26` reopened all 29,088. Address, undefined-behaviour and thread checkers: only the
  known report (BACKLOG 87), run before these two merges, which don't touch Beans' code. `beads_guards 300`: 108 of 900 runs
  crash unguarded, 0 guarded. Page: 10,356 dump lines and 42 stills differ from `beans/web` only in the names; no console errors.
  Not run: anything on the Maschine+, listening, WebKit, Impeccable after the merge
- **Open:** the final review; the device test.

## 2026-12-21 — Beans and Beans FX on the playable page (landing, `beads/integrate`)
- **What:** two more entries in the page's picker, played by the plug-ins' own engine code in `site/mi.wasm`
  (`web/src/web_beads.cpp`, `web/sources.sh`, `web/build.sh`), their knobs from the exported tables, wiring, jacks,
  the page-1 switch, and the sources Frings FX has. One new diagram, "Grains": the recording as a line, each sounding
  grain a bead on it (place Time, length Size, height Pitch); it stops when frozen. The synth shows its bank's 16 waves
  instead. Drawn from the engine (`bd_picture()`), 30 times a second, only while on screen. A Freeze switch sits beside it.
- **Why:** owner, 2026-12-21: "Playground on the website when it’s ready".
- **Found on the way:** without flush-to-zero the effect took up to 56 % of a core here after its input went
  silent (Vintage); `flushDenormals()` in `web_beads.cpp` keeps it under 10 %.
- **Proof:** `fidelity.py`: ten Beans cases, five identical to the plug-ins, the rest 96 dB or more below the peak
  (`web/NOTES.md`). `bitidentity_web.js`: Plates, Frings and Frings FX as before (595 identical, 6 as listed).
  `page_dump.js`: those three differ only in the header, picker and credits; 24 of 26 `panel_shots.js` stills identical,
  the other two show the header. No console errors, no new sideways scroll. `ctest` 6/6. Architecture page regenerated.
- **Not run:** WebKit (its download is blocked here) and a real iPhone. Impeccable: 22 findings, was 21. The extra one is
  inherited, not new styling: the site's existing 10.5 px section heading (`h2.sec`), on the new Grains section. Left as it is.
- **Jacks notes per plug-in:** Beans and Beans FX have their own (Random, both halves of Amt, Note; `design/beads/spec.md` "Jacks")
  and don't show the Plates drum kit. Plates' and Frings' are unchanged.

## 2026-12-21 — Clowns: review 1's fixes, on top of the rename (landing, `clowns/finish`)
- **What:** `main` merged (Plates, Frings, Frings FX, new class IDs). Then the fixes of review 1
  (`docs/reviews/2026-12-21-clowns-1.md`), page and docs only; the engine and the plug-ins are unchanged:
  - **Loudness on the page** (`PageLevel`): a Clowns drone could clip hard and come back at full level.
  - **Oliverb** no longer promises a drone in Clowns: it is silent with nothing coming in.
  - The spec says what is built (5 ms fades) and measured (Oliverb). Upstream findings and two questions for the
    owner are in `docs/BACKLOG.md`. New checks: `web/tools/clowns_{fidelity,level,loudness}`.
  - The architecture and principles pages cover Clowns.
- **Why:** the reviewer blocked the playground on these.
- **Proof, loudness at the speakers** (Chromium, dBFS RMS, before → after; a default Clowns note is -22.7).
  Feedback 100 %, Density 20 %: Granular -3.6 → -14.1 (samples over full scale: 22,962 → 0), Stretch -10.8 → -14.7,
  Loop -10.5 → -14.8, Spectral -5.0 → -14.5, Oliverb silent both times. Resonestor, 8 notes: -23.6 → -23.7. Coming
  back to a drone: -6 dBFS at once → -63, then up over 1.5 s. Clowns FX: loudest case -4.4 (387 over) → -14.5 (0).
- **Proof, nothing else moved** (clean build): Plates, Frings and Frings FX binaries byte-identical to `main`'s own
  build in both builds; Clowns and Clowns FX (default build) to the reviewed commit's, 3b76ea9. Validator 47/0 for
  all five and ctest 6/6 in both builds; `plugin_checks.sh` passed. `web/build.sh` reproduces `mi.wasm`
  (`93727afad021…`). 601/601 web renders equal to `main`'s wasm and worklet (not to the 3051426 baseline, which is
  gone from the sandbox: BACKLOG 4; the entry below made the same comparison). Clowns, web against plug-ins:
  48/48. Panel stills equal to `main`'s but for the two page tops; page dump, only the page's own text. Smoke
  `errors: none`; Impeccable 21, as before.
- **Not checked:** nobody has listened, and nothing has run on a Maschine+.

## 2026-12-21 — Clowns and Clowns FX: engine, plug-ins and playground (landing, `clowns/build`)
- **What:** the Clouds module as two plug-ins from one source (`plugins/plugins/clowns/`), with Oliverb and
  Resonestor from the Parasites firmware in the same Mode list, and both on the playground
  (`site/clowns.js`, `web/src/web_clowns.cpp`). Spec: `design/clowns/spec.md`; choices it left open:
  `design/clowns/gaps.md`. Parasites is a new pinned third-party checkout. Shared code, additive:
  `RateAdapter.h` and `Follower` take a rate, `rows::pitchAndNoteBase` a title.
- **Owner:** 2026-12-21 (Clowns, what it is; where to try it; start mode).
- **Proof:** validator 47/0 for all five, both builds; `tests/clowns_fidelity.py`: every mode and quality,
  with notes and Freeze, equal to the unmodified firmwares sample for sample; `clowns_tests`; web equal to
  the plug-ins sample for sample (48 cases, 32 kHz). Plates, Frings and Frings FX: `.so` files byte-identical
  after the shared changes; 601/601 web renders identical; page dump and panel stills unchanged except the
  page's own headline, its links and credits.
- **Checks and package (`clowns/finish`):** `plugin_checks.sh` sections 0 and 21: perturbed heap, valgrind, notes, a
  frozen sound through save and load (16 mode and quality cases, 6 damaged files), jacks, drones, latency,
  384 knob corners, random knobs, NaN and inf input. All passed; validator 47/0 × 10, ctest 6/6 × 2. `dist/`
  from a clean build; the Plates, Frings and Frings FX binaries in it are unchanged.
- **Open:** `docs/BACKLOG.md`: drones over full scale, Freeze after a wipe, a step after some mode changes, the
  architecture page (since done, above).

## 2026-12-21 — Rename: Plates, Frings, Frings FX, new class IDs (landed, `feat/rename`)
- **What:** Plaits → **Plates**, Rings → **Frings**, Rings FX → **Frings FX** everywhere they are
  ours: host names (`kName`, `kInstrumentName`, `kEffectName`), bundles and `.so` (`Plates.vst3`,
  `Frings.vst3`, `FringsFX.vst3`), CMake targets and ctests (`Plates_param_tables`,
  `Frings_param_tables`), slugs and exported tables (`plates`, `frings`, `frings-fx`;
  `plugins/tests/param_tables/**`), **new random class IDs**, the archive
  (`dist/plates-frings-wip.tar.gz`), the playable page (tabs, headings, `LAB_PARAM_TABLES.plates`…,
  `#plates`/`#frings`/`#frings-fx`; the older `#rings`, `#rings-fx` links still work), the generated
  pages, the test scripts and the docs. Kept: upstream code and names (`plaits::`, `rings::`,
  `mi_plaits`, `mi_rings`, `tools/mi_render`), credits and licences ("a port of Mutable Instruments
  Plaits"), mentions of the hardware modules, owner quotes, history (this log, `REVIEW*.md`, dated
  design notes; `plugins/NOTES.md`, `web/NOTES.md`, `site/NOTES.md` got a note at the top), the
  state format, the folders, files and namespaces (`pvoice`, `resonator`). Shared code
  (`core/`, gen.py, harness scripts, web tools): only lines that name these plug-ins changed; shared
  identifiers with old names are listed in BACKLOG 71. Beans and Clowns untouched.
- **State tags (follow-up):** the hidden tag at the start of every saved state is new too:
  `PVOI` → `PLTS`, `RRES` → `FRNG`, `RRFX` → `FRFX`; saves of the earlier builds don't load (INSTALL,
  spec v1.8). `renamed.py state` maps a baseline save's tag (bytes 0–3) and nothing else; checked on a
  scratch copy of the baseline: one other byte flipped in a saved state makes the native harness fail.
  BACKLOG 70 closed.
- **Harnesses:** the 3051426 baseline keeps the old names. New `plugins/tests/renamed.py` maps its
  names, case IDs, file names and class IDs to the current ones, and nothing else; both harnesses
  and `bitidentity_expected.txt` use it (capture still writes the baseline's names).
  `bitidentity_v14.sh` maps the v1.3 bundle names the same way.
- **Spec:** v1.8 (names). STANDARDS §3 (names) and §4 (class IDs; the baseline map), STRUCTURE,
  INSTALL (delete the old `.vst3` folders; old projects won't find the plug-ins), HANDOFF,
  BUILDING (also: fidelity renders 34 cases, the page dump has 9,072 lines; both were stale).
- **Owner:** 2026-12-21 (names; names, scope): "Change names of. plaits to plates, and rings to
  frings", "Frings FX", "Everything, IDs too", "No read what I said. Plates and frings and frings fx
  are done. You are fine to change everything there. Clowns and beans are in progress"; "The website
  needs to be updated too"; state tag: "Change it too".
- **Proof:** both builds: validator 47/0 × 3 each; ctest 4/4 × 2; exported tables differ from the
  old ones only in slug, name and classId. `plugin_checks.sh`: ALL PLUG-IN CHECKS PASSED.
  `bitidentity_refactor.sh`: tables + moduleinfo 12/12, renders 614 identical + 6 listed, states
  18/18, new vst3render 62/62 (same as `main`). `bitidentity_web.js`: 595 identical + 6 listed.
  `web/build.sh`: `site/mi.wasm` byte-identical; `param-tables.js` and `web/gen` changed in names
  only. `fidelity.py` as before. Page dump: differs only in the names (every other changed word is
  a kept module or credit mention); 26 panel stills: same sizes, changes only where names are
  drawn; smoke `errors: none`; Impeccable 21 findings before and after. `gen.py` with `DESCRIBES`
  bumped. Package: `dist/` rebuilt from a clean build.

## 2026-12-21: standard: every plug-in gets a playable page

- **What:** new STANDARDS §6 rule: every plug-in, Beans, Beans FX and Clowns included, gets a playable page on the site, and isn't finished until it plays there. Owner: "The website needs to be updated too - and future projects should always be added to the website for playgroundinf".

## 2026-12-21 — Status table in the README, kept up to date by every agent (landed, `main`)
- **What:** `README.md` "Status": one row per plug-in, five stages. New rule: whoever moves a plug-in a stage updates its row on `main` right away (`CLAUDE.md` 6, `docs/PROCESS.md` "Keeping records", `docs/STANDARDS.md` §8). Recorded: Plates, Frings and Frings FX work on the owner's Maschine+.
- **Owner:** 2026-12-21 (status).

## 2026-12-21 — Plug-in names and table in the README (landed, `main`)
- **What:** `README.md` lists every plug-in and the module it replicates, with the owner's names: Plates, Frings, Frings FX, Beans, Beans FX, Clowns. Docs only: bundles, menu names and the site still say Plaits, Rings and Rings FX until the rename lands (branch `beads/integrate`; Clowns is being designed on its own branch).
- **Owner:** 2026-12-21 (names; README).

## 2026-12-21 — Beads and Beads FX (branch `beads/build`, to be reviewed)
- **What:** two plug-ins from one source, `plugins/plugins/beads/`: Beads (the module's synth mode) and Beads FX
  (cloud and delay), 47 knobs each (48 in the page-1 build), from `design/beads/spec.md` v1. Shared code:
  `core/engine/MultiRateAdapter.h` (24, 32 and 48 kHz DSP at one latency), `core/vst/StateSection.h` (data after
  the knobs in a state), `ParamEffect::setNormalized`, and a rate argument on `ProcessorAdapter`. Upstream unmodified;
  `upstream/beads_shim/` now also gives each instance its own random state.
- **Why:** the owner: "I want to just build the module for maschine", "The frozen recording has to save. If I save
  the project, close it, and open it up, it needs to be there with all the same settings and stuff".
- **Proof:** `design/beads/handback.md` lists the spec's 25 checks one by one. In short: 20 renders identical to
  upstream sample for sample; frozen recordings and held chords come back; no report from the address,
  undefined-behaviour and thread checkers beyond BACKLOG 87; validator 47/0 × 5 in both builds, ctest 6/6,
  `plugin_checks.sh` passes; Plaits, Rings and Rings FX `.so` files byte-identical to `dist/`.
- **Open:** a fresh review; the device test; the web page and the architecture page (BACKLOG 85, 86).

## 2026-12-21 — Beads DSP spike (branch `beads/dsp-spike`, exploratory)
- **What:** `mi_beads` in `plugins/upstream/CMakeLists.txt` (upstream unmodified, two small stand-ins in
  `upstream/beads_shim/`); `tools/beads_render` (reference renderer and CPU bench) and `beads_probe`
  (single-fact checks). No plug-in, no parameters, no web change.
- **Why:** facts for the designers before Beads is designed; findings are in `design/beads/tech.md`
  (on the Beads design branch).
- **Owner:** 2026-12-21: "let’s build another module — mutable instruments’ beads. Get a team goin."
- **Proof:** the three plug-ins rebuild byte-identical to `dist/` (`.so` sha256), validator 47/0 × 3,
  ctest 4/4; 37 Beads renders repeat byte for byte with no NaN; ASan/UBSan run on the same cases.

## 2026-12-21 — Outputs: Odd > Even, Spread and level matching (spec v1.7) (landing, `feat/outputs`)
- **What:**
  - **Rings, Rings FX: Odd > Even** (0–100 %, default 50 %) and **Spread** (−100 % to +100 %,
    default +100 %); **Plaits: Spread** (default 0 %; Out > Aux was already there). On the last
    pages: Plaits page 7, Rings and Rings FX page 6. IDs appended: Plaits 53; Rings 44–45; Rings FX
    45–46. Roles appended (Plaits 54; Rings 52–53).
  - **Gain law, shared:** `plugins/core/engine/OutputPair.h` (`pairGains`): `q = min(a, 1 − a)`,
    `left = (1 − a)A + aB + s·q(A − B)`, `right = (1 − a)A + aB − s·q(A − B)`. Each channel's gains
    are ≥ 0 and sum to 1; `a` = 0 or 1 → nothing to spread; `a` = 50 %, `s` = ±100 % → each output
    on its own side. Rows: `rows::outputBalance`, `rows::spread` in `SharedRows.h`. Smoothed like
    the module's pots (0.01 per DSP block).
  - **Automatic level matching** (`OutputPair::process`; owner: "Automatic level matching", "Yes do
    it for any settings  that get quieter"): a channel that blends both outputs is boosted by
    `sqrt((gA·PA + gB·PB) / blend power)`: power averages 100 ms; the boost rises over 100 ms, falls
    over 20 ms, moves over 10 ms for the first 100 ms of sound after a reset; ≥ 1, ≤ +12 dB, held in
    silence. **No peak cap** (owner: "Wait maybe clipping is fine and the user should just turn it
    fown"; "Yes, remove the cap"; the first build capped at the louder output's peak, which ducked
    hits and left some blends 1–3 dB short). Rings applies Clip again after the matching when Clip
    is On. Plaits now sums OUT and AUX over the voices separately and blends after (before: per
    voice).
  - **Bit-identical defaults:** Plaits runs its old code path while Out > Aux is exactly 0 or 100 %
    and Spread exactly 0; Rings passes ODD and EVEN through untouched at exactly 50 % / +100 %.
  - **Rings blend = ODD + EVEN** as they come out (the first build inverted EVEN). Measured with
    ideal level matching on 24 model / polyphony / input cases, against the two heard separately
    in 1/3-octave bands: plain sum off by 1.36 dB on average, worst band −12.3 dB; inverted 1.66 dB,
    worst band −27.6 dB (Rings FX Modal).
  - **Page-1 build:** Patch keeps its ID (Plaits 53, Rings 44, Rings FX 45); the new rows come after
    it there. No ID moves in either build, at the cost of the two builds differing after Patch
    (BACKLOG 63). `web/tools/make_param_tables.py` maps that build's layout onto the page's rows.
  - **Harnesses:** `tests/bitidentity_refactor.sh` accepts rows appended after the baseline's, at
    their defaults, and lists each (`tests/appended_rows.py`); both harnesses accept renders listed
    with a reason in `tests/bitidentity_expected.txt` (a listed render that comes out identical
    fails). New `tests/outputs_check.py` (plugin_checks section 20) and `testOutputPair` in
    `mi_tests`.
  - **Web:** the page's `ROWKEY` and knob explanations (Spread dims when only one output is heard),
    four fidelity cases. Stills: `design/outputs/stills/`.
  - **Docs:** spec v1.7 "Outputs"; STRUCTURE "Patterns: Two different outputs" (merged with main's
    9057141 copy: one copy, with the gain law and level matching); STANDARDS §4; BUILDING §6–7;
    PROCESS; web/README; HANDOFF; BACKLOG 62 closed, 63–66; the architecture and principles pages.
- **Review fixes (fresh review of 29653b7, docs only):** BACKLOG 63 and 64 restored (deleted by
  mistake in 7ae1728); spec "Clip" says Clip also acts after the matching and Plaits' matched blend
  can go over; the `PVoiceConfig.h` comment no longer says no clipping is possible; STANDARDS §4
  states the measured tolerance (BACKLOG 67); BACKLOG 69 added (the checks don't pin the matching's
  own numbers).
- **Changes the sound of old projects** (owner, 2026-12-21: "Yes, louder is fine"): Plaits saved with Out > Aux between 0 and 100 % (where the
  blend lost level). In the harnesses: 6 render cases (Out > Aux 60 %, 44.1 kHz) RMS +0.23 to
  +4.23 dB, peaks +0.41 to +4.12 dB; 4 saved states (Out > Aux 60 %) RMS +0.37 to +2.41 dB, peaks
  −0.46 to +2.72 dB. Nothing else moved.
- **Owner decisions:** 2026-12-21, "Don’t call them the same thing — but have it be the same
  separate 0-100 control for each out"; "Yes and also let spread go negative 100 which would flip
  left right signal"; the pattern: "Log this in architecture and patterns — when there are two
  separate outs that are different than standard stereo out it should work like this"; "Can you
  build in an offset?" → "Automatic level matching" → "Yes do it for any settings  that get quieter";
  then "Wait maybe clipping is fine and the user should just turn it fown" → "Yes, remove the cap".
- **Proof:** validator 47/0 × 6; ctest 4/4 × 2 (mi_tests `testOutputPair`: a −0.8-correlated blend
  that loses > 3 dB comes back within −1 / +0.5 dB, steady and on hits; the boost moves ≤ 0.5 dB per
  10 ms on hits; B = A gets no boost). Native harness: tables 12/12, renders 614 identical + 6 as
  listed, states 18/18 (4 renders as listed), own vst3render 62/62; web harness 595 identical + 6 as
  listed. `plugin_checks.sh` ALL PASSED (section 20: 694 renders; every blend within 1 dB of the
  outputs heard separately and at most 0.5 dB above them, Rings FX Modal Polyphony 4 allowed 1.0 and
  measuring +0.7 (BACKLOG 67); exact mirrors; no clicks; reported, not gated: peaks above the louder
  output worst +5.73 dB, median +0.93 dB; applied-gain step per 10 ms largest 3.9 dB, median 1.4 dB).
  Fidelity: the 4 v1.7 cases identical or < −400 dB. Page: dump changes only the new knobs and the
  Out > Aux / Odd > Even notes; stills pages 1–2 unchanged; smoke errors none; Impeccable 21
  (unchanged). Not listened to by a person.

## 2026-12-21 — Two-output pattern recorded on main ahead of the outputs change
- **What:** STANDARDS §4 row and STRUCTURE "Patterns" for modules with two different outputs (A > B knob, Spread −100..+100, last page, defaults reproduce the module, automatic level matching where a blend gets quieter).
- **Why:** the owner started new module teams from main; the pattern lives on `feat/outputs` until it lands, so it is recorded here first. The code and gain law follow when that branch lands.
- **Owner:** 2026-12-21 (pattern: two outputs; Rings blend level).

## 2026-12-21 — INSTALL: restart after RESCAN; menu path
- **What:** INSTALL §4 says to restart after RESCAN and gives the SHIFT + BROWSER → VST3 Instruments → WIP Lab path.
- **Why:** on the owner's Maschine+ the plug-ins were in LIST with no errors but only appeared in the plug-in menu after a full restart; Plaits then loaded and played.

## 2026-12-21 — House rules adopted; land and publish freely; notes off the site; STANDARDS pruned (landed, `main`)
- **What:**
  - `docs/HOUSE-RULES.md` (synced from github.com/adamtrabold/housekeeping at 5dbb4ba by its
    `scripts/adopt.sh`; `scripts/check.sh` reports it current) and `CLAUDE.md` rule 8 pointing to
    it. `adopt.sh` also added the template's `docs/reviews/.gitkeep`.
  - **Landing and publishing** (house rule GIT-4): `docs/PROCESS.md` ("Landing and publishing",
    replacing "Publishing and pushing"; "Parallel builders"), `docs/BUILDING.md` (header, §2, §10,
    Known gaps), `docs/STANDARDS.md` §8, `HANDOFF.md` and the generated pages no longer say
    "only on the owner's yes": once reviewed, agents merge to `main`, push and publish; they wait
    only for what needs his answer.
  - **Notes off the site** (SITE-4): BUILDING §10 deletes every `.md` from the publish copy
    (`site/` has no Markdown pages; today that is `site/NOTES.md`) and checks the commit with
    `git ls-tree` before pushing. BACKLOG 59 closed. The site was republished this way.
  - **`docs/STANDARDS.md` pruned from 73 rules to 29** against house rule HR-1. Kept: every rule
    that records the owner's words, and those that prevent a real, costly problem here (upstream
    never edited, licences, temporary names and unfrozen IDs, IDs/state/role numbers never move,
    the bit-identical refactor, the Atom target, zig 0.17.1, generated files, one source per fact,
    no snapshot engine, generated pages, the checks, the commit identity). Cut or merged, each
    with its source and where it now lives:
    - §1: owner decision verbatim then spec (`CLAUDE.md` 2) → still `CLAUDE.md` 2, house rule
      REC-2. "STRUCTURE decides how the code is put together" (`STRUCTURE`) → merged into the
      spec row. "Anything that changes what the owner hears or sees is a design call" (guard
      rails; `STRUCTURE`) → house rule QA-1, GIT-4 and design-buds.
    - §2: upstream fetched at pinned commits, never committed (`fetch_third_party.sh`,
      `plugins/.gitignore`) → enforced by `.gitignore`, described in BUILDING §2. NI copyright
      line, no GPL-3 test drivers, licence texts in the bundles (`STRUCTURE`; `docs/CONTEXT.md`;
      `package.sh`; `site/NOTES`) → merged into one licences row.
    - §3: where every name lives (`HANDOFF`) → `HANDOFF.md` and `plugins/NOTES.md` "Names".
      Vendor "WIP Lab" in `kVendor` (`plugins/NOTES.md`; guard rails) → `STRUCTURE`; its "not
      frozen, the owner's call" part merged into the names row.
    - §4: knob order is `displayOrder` (`STRUCTURE`; guard rails) → merged into the ID row. "Any
      difference is a blocker; explained ones go to the owner" (guard rails) and "a change meant
      to change the sound is a design decision" (`STRUCTURE`) → house rule QA-1, cited in the
      byte-identical row.
    - §5, all restating `plugins/STRUCTURE.md`, which keeps them: layers and `core_layer_check`
      (8d445f4; the build enforces it), the include rule (ebc4733), the `kDisplayOrder`
      `static_assert` (ebc4733; the compiler enforces it), `-Wall -Wextra` (2ac45f8), "into
      `core/` when a second plug-in needs it", the five files per plug-in, the table as the
      single source (→ also "one source per fact", §6), copying changed JSON over
      `tests/param_tables/` (ctest enforces it), naming, parameter titles ≤ 10 ASCII characters,
      the `lab::mi` namespace (core hand-back), C++20 / no allocation on the audio thread,
      modern CMake. §5 now points to `STRUCTURE`.
    - §6: `site/param-tables.js` and `web/gen/` generated (`web/README`) → merged into the §5
      generated-files row; the knob-change steps stay in `web/README`. `ROWKEY` (`web/README`)
      → the page checks it at load. `web/sources.sh` is the one list (`web/README`) → stays in
      `web/README`. "The page has no build step" (`web/README`) → house rule SITE-2. The
      architecture-page/`DESCRIBES` row (`gen.py`; `CLAUDE.md` 6) → merged with the generated
      pages row. "Edit `site/index.html` in place" (first HANDOFF; `web/NOTES`) → house rule
      SITE-5, which cites this incident. Relative paths, GitHub Pages (`site/NOTES`) → house
      rule SITE-1 and `site/NOTES.md`. Impeccable "site only" and "latest version" (owner) →
      merged into one row, both kept. When Impeccable runs (`CLAUDE.md` 1) → the skill's
      `tools/impeccable.md`, BUILDING §8. "A page change is proven like a refactor"
      (`STRUCTURE`, 3da698b) → house rule QA-1 and `PROCESS.md` "Site changes".
    - §7: validator, ctest, `plugin_checks.sh`, the harnesses, the `mi.wasm` rebuild (guard
      rails; `web/README`) → merged into one row (the harnesses are §4's).
    - §8: commit identity and no AI attribution (`CLAUDE.md` 4) → merged into one row (house rules
      GIT-1, GIT-2). Small commits that each build (`STRUCTURE`) → ordinary practice. LOG entry,
      new rule the same day, BACKLOG, reviewer blocks stale docs (`CLAUDE.md` 5–7, owner-approved)
      → merged into one records row; still `CLAUDE.md` 5–7 and REC-3. "Publish, push or merge
      only on the owner's yes" (`HANDOFF`; `PROCESS.md`) → replaced by his answer (GIT-4).
  - `design/owner.md`: his answers on landing and publishing and on notes files, and his choice
    to adopt the house rules here, verbatim. `HANDOFF.md` "Now" and "Next" no longer wait on
    landing the refactor (it landed at 99d7367, published); BACKLOG Next up 0 marked done;
    BUILDING §2 no longer checks out the unpushed `refactor/integrate`. `README.md` and
    `PROCESS.md` "Starting cold" list `docs/HOUSE-RULES.md`.
  - Generated pages (`web/tools/site_pages/gen.py`, `principles.body.html`): the build map's
    publish box, the principles page's Commits and new "Landing and publishing" lines, a link to
    the house rules (github.com/adamtrabold/housekeeping), the rules' source now "STANDARDS.md or
    STRUCTURE.md", and anchors for the renamed STANDARDS §8 and PROCESS section.
- **Why:** the owner's house rules and his answers of 2026-12-21; `docs/STANDARDS.md` had grown to
  rules he didn't need ("Don’t make rules for things that don’t need rules").
- **Owner:** 2026-12-21 (house rules Q1, Q7; "Adopt into maschine-lab"; rules; standards).
- **Proof:** `check.sh`: rules current, OK. `gen.py` run twice, both pages byte for byte (no
  `MISSING ANCHORS`); `DESCRIBES` stays 18828a2 (no code changed). Playwright on both generated
  pages at 390×844 and 1440×900, DPR 2: no console errors, no horizontal scroll; stills of the
  changed build-map box and the rules section. Docs and generated pages only; no build needed.
  Published `gh-pages` commit checked with `git ls-tree`: no `NOTES.md`.

## 2026-12-21 — Architecture page: no arrow crosses a lane heading (landing, `refactor/integrate`)
- **What:** in a two-lane diagram the fan from the box above now drops down the gap between the
  lanes and turns out under the lane headings (`web/tools/site_pages/svg.py`, `LANE_TOP`, `FAN_Y`),
  so no line crosses text. Affects "One table, two kinds of reader" and both splits of the Rings
  flow; every figure on both pages checked in stills at 390 and 1440 px.
- **Why:** legibility (orchestrator).
- **Proof:** `gen.py` twice, byte for byte; Playwright at 1440×900 and 390×844: no console errors,
  no horizontal scroll on either page; stills of every figure, both pages, both widths.

## 2026-12-21 — Final delta review; architecture page's handoff check made true (landing, `refactor/integrate`)
- **What:** the final delta review of 444413b, committed as
  [`reviews/2026-12-21-final-delta.md`](reviews/2026-12-21-final-delta.md) (blocked on one item).
  B1: the architecture page's section 5 listed three disagreements with `HANDOFF.md` that 18828a2
  had fixed; it now checks each bullet of "Architecture in brief" against the code, with
  evidence, and every bullet is an anchor in full, so `gen.py` stops if the paragraph's text
  changes. One claim was still loose (`dsp/` "the rest is covered by `common_tests`": `OnePole.h`
  and `Smoother.h` are used by nothing); `HANDOFF.md` now says so (BACKLOG 53). Also: BACKLOG 45
  loses its stale note (F1); BACKLOG 5, BUILDING §2 and Known gaps 1 say a worktree-folder clone
  *may* print the shallow-clone error (F2, didn't reproduce); `HANDOFF.md` says the page was
  regenerated since 209e568; `STRUCTURE.md`'s `cmake/` line adds `TargetLauncher.cmake`;
  BUILDING's "Verified on" names the review's full re-run at 444413b; the include rule
  (STRUCTURE, STANDARDS §5) says third-party library headers are included by name
  (`"speex_resampler.h"`).
- **Why:** the page has to say what is true; the docs fixes are the review's findings.
- **Owner:** 2026-12-21 (docs and process).
- **Proof:** `gen.py` run twice, both pages byte for byte; a one-character edit to a HANDOFF
  bullet stops it with `MISSING ANCHORS`; Playwright on `architecture.html` at 1440×900 and
  390×844: no console errors, no horizontal scroll. Docs only otherwise; no code changed, so
  `DESCRIBES` stays 18828a2.

## 2026-12-21 — Last fix round after the re-review (landing, `refactor/integrate`, 18828a2, and the pages' commit right after it)
- **What (docs):** `BUILDING.md` header and Known gaps: `gen.py` runs again (gap 6 removed).
  `BACKLOG.md`: item 5 corrected (only a clone of a worktree folder shows the shallow-clone error);
  55 counts 6 `bf`, 1 `rf`, 1 `tf` notes; commits on 56 and 57; item 0 and `HANDOFF.md` "Now"
  say the fixes are merged; new 58 (VST3 SDK headers as system headers) and 59 (owner question:
  publish `site/NOTES.md`?); sources cite LOG entries instead of uncommitted hand-backs.
  `STANDARDS.md` §5: the include rule is for our own files (NI's files keep their bare sibling
  includes; a `.cpp` may include its own header bare), the full list of committed build products;
  §6 sources fixed (owner 2026-12-18, the first HANDOFF at 3051426). `PROCESS.md`: from now on
  every review's report is committed as `docs/reviews/<date>-<topic>.md`. `HANDOFF.md`
  "Architecture in brief": two tables in `ResonatorParams.h`, what `core/dsp` serves, two presets.
  `STRUCTURE.md`: include rule, the tree's CMake targets vs namespaces (`lab::engine` target,
  `lab::mi` namespace), `cmake/` files. README's site-pages line; `INSTALL.md` names
  `dist/plaits-rings-wip.tar.gz`; `web/README` build time 15–20 s; `web/.gitignore` comment.
  Principles page: "how the team works" said once (`gen.py`), reviews → `docs/reviews/`.
- **What (code, no behaviour change):** `lab_target_warnings(mi_render)`; `exportJson()`'s
  precondition (a valid knob order) documented in `ParamExport.h`; `common_tests.cpp` without the
  unused `fstrdefs.h`, continuation lines joined (Modified line kept); `DryWetMix.h` header
  comment mentions the guard.
- **Why:** the fresh re-review of `refactor/integrate` at 7b1ebd2 (blocked on two stale docs).
- **Owner:** 2026-12-21 (docs and process): "I want to make sure there are clear build directions
  for any agent to pick things up in the future…"
- **Proof (this tree):** both builds exit 0, validator 47/0 × 3 each (`mi_render` and
  `common_tests` compile with no warning of ours); ctest 4/4 × 2; `plugin_checks.sh out/maschine-plus
  out/page1` all passed; native harness 12/12, 620/620, 18/18 states, 62/62, bit-identical;
  `web/build.sh` exit 0 (11 s), `site/` and `web/gen/` unchanged; web harness 601/601; `gen.py`
  with `DESCRIBES` bumped to 18828a2: both pages regenerated, then a second run reproduces them byte
  for byte.

## 2026-12-21 — Architecture and principles pages to the final code (landing, `refactor/integrate`, 7b1ebd2)
- **What:** both pages regenerated through `web/tools/site_pages/gen.py` against 22f46ad
  (`DESCRIBES` bumped from 209e568). Architecture page: `core_layer_check` and the declared layer
  links, `FormatName.h` / `FormatNames.h`, `cmake/LabWarnings.cmake`, `kVendor` and
  `isValidDisplayOrder` in `PluginInfo.h`, `plugin_checks.sh`'s page-1 argument, `package.sh`
  packaging every bundle, the page-1 Patch check in `make_param_tables.py`, the `DryWetMix` guard,
  the `mi.wasm` hash (computed by the generator); "Modularity" done / still open taken from
  `BACKLOG.md`; handoff check redone against `HANDOFF.md` "Architecture in brief". Two errors
  fixed (final review B): the `core/dsp` claims (12 headers serve `common_tests`, directly or
  through others; `OnePole.h` and `Smoother.h` are unused) and the "every row has a knob"
  evidence (now `fromTable`'s "page has no knob for" throw). Principles page: the Process section
  points to the owner's skill (design-buds) and keeps only this project's specifics; "Add a
  plug-in" follows `STRUCTURE.md`'s ten steps, web side included. `BACKLOG.md` 56 and 57 done.
- **Why:** the pages describe the code as it is; process stays the skill's.
- **Owner:** 2026-12-21 (process docs): "Let’s just not pull in rules that would have a conflict
  like that… I don’t know if we need to define in this document revisions and stuff like that,
  like what I wanna see when I may wanna load a different skill for that sort of thing?"
- **Proof:** generator run with every anchor found, the code map equal to the include scan, and
  the `DESCRIBES` check passing; from a fresh clone of this commit the generator reproduces both
  pages byte for byte. Playwright 1440×900 and 390×844: no console errors, no horizontal scroll on
  either page. Impeccable: `index.html` 21 (= baseline); the two pages only findings from the
  reused system.

## 2026-12-21 — Code: final-review fixes (landing, `fix/code`, 2ac45f8 … bef6830; merged into `fix/docs` fbcc9db)
- **What:** `core_layer_check` compiles every `core/dsp`, `core/params`, `core/engine` header
  without the VST3 SDK, and the layer links are declared (8d445f4); `-Wall -Wextra` on every
  target of ours through `lab_target_warnings` (2ac45f8); dated "Modified" lines on the
  NI-derived test files (2ac45f8); knob order checked (`isValidDisplayOrder`, a `static_assert`
  per plug-in), one vendor name `lab::params::kVendor`, small clean-ups (ebc4733); `DryWetMix`
  guard before `prepare` (ed7f039); `plugin_checks.sh` takes the page-1 build folder,
  `package.sh` packages every bundle in the build (4bb8af2); `make_param_tables.py` checks the
  page-1 row, a console error when `param-tables.js` is missing, `web/build.sh` quoting (bef6830).
- **Why:** the three fresh reviews of `refactor/integrate` (reviewer A blocked on the layer rule).
- **Owner:** 2026-12-21 (plan): "I want them built to best practices which your team is checking."
- **Proof (code builder):** native harness 12/12, 620/620, 18/18, 62/62 both builds; web 601/601
  (`mi.wasm` sha256 now `f405a0953a92…`, renders identical); validator 47/0 × 3 both builds;
  ctest 4/4 both; `plugin_checks.sh` all passed with 17d; `check_so.sh` passes; page dump
  identical, 26 stills identical, Impeccable 21. Each layer's negative test (a VST3 include) now
  fails the build. Re-run on the merged tree: next entry.
- **Open:** the architecture and principles pages describe 209e568 and must be regenerated
  (`docs/BACKLOG.md` 57).

## 2026-12-21 — Docs: final-review fixes, backlog, process defers to the skill (landing, `fix/docs`, 2c49539, 11ae223 and this entry's commit)
- **What:**
  - `docs/BUILDING.md`: commit identity set right after cloning (§2) and in the publish repo
    (§10), with a `git log -1 --format='%an <%ae>'` check before any push; the branch to use
    (`refactor/integrate` until it lands, then `main`; a GitHub clone has only pushed branches);
    every block starts with its own `cd "$REPO/…"`; §10's block ends at the dry run, the real push
    set apart "only on the owner's yes"; page checks on a per-agent port, output in `web/out/`,
    the server stopped at the end; Playwright installed outside the repo; the shallow-clone error
    explained; Impeccable's version read from `VENDOR.txt`; re-run from a fresh clone (header).
  - `docs/PROCESS.md` rewritten to hold only this project's specifics; the team process is the
    owner's skill (design-buds, authoritative copy github.com/adamtrabold/design-buds), not
    restated. `docs/STANDARDS.md` the same (team-process rows dropped), plus: Impeccable recorded,
    not pinned; architecture page and `DESCRIBES` updated with every code change; the 390 px
    scroll exception; commit identity in every clone; backlog and doc-update rules from
    `CLAUDE.md` 6–7.
  - `docs/BACKLOG.md` started (owner's yes), from the earlier draft plus the final reviews'
    open items; `plugins/NOTES.md` and `web/NOTES.md` backlog sections point to it;
    `web/NOTES.md`'s snapshot instructions marked historical.
  - `HANDOFF.md` rewritten for where things stand now (Jobs 1 and 3 done or superseded, kept as
    history; next: land the refactor on the owner's yes, then the device test); one reading order
    in `HANDOFF.md`, `README.md` and `PROCESS.md`; README's duplicate HANDOFF line and "coming"
    principles page fixed.
  - `plugins/STRUCTURE.md` "Adding a plug-in" through packaging, page-1 tables and the web
    playground (and how to use `resonator/` as a template for a plain effect); "Checking a
    change" runs ctest on both builds and points to the baseline capture. `web/README.md`: adding
    a plug-in on the web side; build time measured (~15 s).
  - LOG: commit hashes on the newest entries; harness commit 2f69e3d; page dump 8,833 lines.
- **Why:** the three final reviews of `refactor/integrate` (reviewer C blocked on the docs).
- **Owner:** 2026-12-21: "I want to make sure there are clear build directions for any agent to
  pick things up in the future…"; backlog "Yes, start it (Recommended)"; "Impeccable should be the
  latest version."; (process docs) "Let’s just not pull in rules that would have a conflict like
  that… I don’t know if we need to define in this document revisions and stuff like that, like
  what I wanna see when I may wanna load a different skill for that sort of thing?"
- **Proof:** `docs/BUILDING.md` run block by block from a fresh clone of `fix/docs` at 11ae223
  (with `fix/code` merged), as a cold agent would, identity set as §2 says: validator 47/0 × 3 in
  both builds (and `core_layer_check` built); ctest 4/4 × 2; `plugin_checks.sh out/maschine-plus
  out/page1` all passed; native harness 12/12, 620/620, 18/18, 62/62; `web/build.sh` exit 0,
  `git status` clean (`mi.wasm` `f405a0953a92…`); web harness 601/601; `fidelity.py` 30 cases;
  page checks on port 8773: dump 8,833 lines, 26 stills, `errors: none`, `phone scroll [ 393, 390 ]`
  (known), Impeccable 21; `package.sh` exit 0, only the `.tar.gz` changed; and, on the first fresh clone (2c49539, before the merge; the harness scripts are
  the same), the baseline capture block into a scratch folder (corpus `diff -rq` identical to
  `/home/claude/baseline-3051426`) and the publish block to the dry run (`git log -1` = the owner). `gen.py` stops (pages describe 209e568;
  `BACKLOG.md` 57). No AI attribution; commits as the owner.

## 2026-12-21 — Owner decisions: agent rules, backlog, buttons, parallelize, Impeccable, process docs (landing, `refactor/integrate` b15128c, edb3122; `fix/docs` 93d26d5, fd0f510)
- **What:** `CLAUDE.md` rules 5–7 (read the docs first; every landing adds a LOG entry and
  updates stale docs; new rules into STANDARDS the same day; problems into `docs/BACKLOG.md`;
  reviewers block stale docs). Owner decisions logged verbatim in `design/owner.md`.
- **Owner:** 2026-12-21: three lines for `CLAUDE.md` → "Yes, add them (Recommended)"; backlog →
  "Yes, start it (Recommended)"; "Always ask me questions with buttons when possible so I don’t
  have to type."; "Yeah sure - parallelize as much as possible"; "Impeccable should be the latest
  version."; process docs (quoted in the entry above).

## 2026-12-21 — The architecture and principles pages' generator, in the repo (landing, `refactor/integrate`, 4b80628, 2251b1c)
- **What:** the generator of `site/architecture.html` and `site/principles.html` committed as
  `web/tools/site_pages/` (repo-relative, python3 and git only) with a README; both pages
  regenerated by it (label: the code at 209e568; principles page no longer cites a commit for the
  docs). `BUILDING.md` §8 says how to run it; `STANDARDS.md` §6: the two pages are generated and
  edits go through the generator. Stale "being added on `refactor/site`" notes removed.
- **Why:** so any agent can change those pages from a clone, with the anchor checks.
- **Owner:** 2026-12-21 (docs and process): "I want to make sure there are clear build directions
  for any agent to pick things up in the future…"
- **Proof:** from a fresh clone of `refactor/integrate` at this commit, `python3
  web/tools/site_pages/gen.py` reproduces both pages byte for byte (`git status` clean, sha256
  equal); no missing anchors; code map matches the include scan.

## 2026-12-21 — Architecture page to the new layout; principles page (landing, `refactor/site`, 209e568; merged ef8decd)
- **What:** `site/architecture.html` redrawn from the code at b5684bc (NotePlugin, `core/` layers,
  PluginInfo, the JSON export, DryWetMix, `site/param-tables.js`, the repo-relative web build, the
  harnesses; modularity as "done / still open"). New `site/principles.html` summarising
  `plugins/STRUCTURE.md`, `docs/STANDARDS.md` and `docs/PROCESS.md`. One footer link added in
  `site/index.html`.
- **Why:** so the owner and the next agent can see the structure and the rules on the site.
- **Owner:** 2026-12-21: "I want them to follow principles and approaches I can use in the future. I
  want the website playground to be built the same." and "I want to make sure there are clear build
  directions for any agent to pick things up in the future…"
- **Proof:** every file:line on the pages looked up at generation time; code-map arrows checked
  against a scan of every include. Playwright 1440×900 and 390×844: no console errors, no horizontal
  scroll on either page. Impeccable: index.html = baseline (21); new findings only from the reused
  system. Native build, ctest 4/4 and `web/build.sh` on the branch reproduce the committed tables,
  `dist/` and `site/mi.wasm`.

## 2026-12-21 — Docs brought up to date with the integration (landing, `refactor/docs`, 7395602)
- **What:** `BUILDING.md` §8–9 and Known gaps for the integrated tree (web build, `param-tables.js`,
  `fidelity.py`, page tools `page_dump.js` / `panel_shots.js`, rebuilt `dist/`); `STANDARDS.md`
  gains the integration rules (one source per fact; a page change is proven like a refactor;
  `param-tables.js` generated, never hand-edited; `ROWKEY`; zig 0.17.1 pinned in both builds);
  links to `site/principles.html` (being added on `refactor/site`).
- **Owner:** 2026-12-21 (docs and process).
- **Proof:** from a fresh clone of `refactor/docs` at b5684bc: native build validator 47/0 × 3;
  `web/build.sh` exit 0, `git status` clean (`mi.wasm` sha256 `a7f3a6a5…`); `bitidentity_web.js` on
  that `mi.wasm` 601/601; `fidelity.py` 30 cases; `page_dump.js` 8,833 lines, vs 0a50fd8's page only
  the 54 `"max":1` lines; `panel_shots.js` 26 stills; `smoke.js` no errors; Impeccable 21 (=
  baseline); `package.sh` `dist/VST/` identical to the committed one.

## 2026-12-21 — Docs: build directions, standards, process, this log (landing, `refactor/docs`, e915de2)
- **What:** `docs/BUILDING.md`, `docs/STANDARDS.md`, `docs/PROCESS.md`, `docs/LOG.md`; a "Start
  here" section in `README.md`. A backlog draft was written outside the repo for the owner to
  decide on (no backlog file in the repo yet).
- **Why:** so any agent can pick the work up cold and keep the records going.
- **Owner:** 2026-12-21 (docs and process): "I want to make sure there are clear build directions
  for any agent to pick things up in the future. Let’s make sure we’re logging standards and rules
  and process along the way and that every future agent does the same"
- **Proof:** every command in `BUILDING.md` run from a fresh clone of `refactor/docs` (0e78148):
  native and page-1 builds with validator 47/0 × 3 each, ctest 4/4 × 2, `plugin_checks.sh` passed,
  native harness 12/12 + 620/620 + 18/18 + 62/62, baseline recapture from a 3051426 build
  identical to the existing baseline, `smoke.js` no errors, publish to `--dry-run`. At that commit
  `web/build.sh` and `fidelity.py` failed; both fixed by the integration (next entry).

## 2026-12-21 — Integration of the refactor branches (landing, `refactor/integrate`, b5684bc)
- **What:** `refactor/core` and `refactor/webtools` merged (6b18dec, 0e78148), then:
  - web build reads the engines from `plugins/core`, `web/gen/` regenerated (b36d573);
  - web glue uses the plug-ins' `DryWetMix.h` and input clean-up (0d44d71);
  - page and worklet take their knob tables from the plug-ins' exported tables:
    `web/tools/make_param_tables.py` (run by `web/build.sh`) writes `site/param-tables.js`;
    `site/index.html` edited in place, `ROWKEY` by row ID checked at load (906859a);
  - `zig-env.sh` requires zig 0.17.1 like `web/build.sh` (71755e8);
  - `probe.js`, `samples_test.js` fixed (ff84fc7); old sandbox paths in NOTES marked historical
    (f702378); `fidelity.py` renders the web side in Node through `render_cases.js` (cfd6773);
  - rules for page changes and single sources in `STRUCTURE.md` / `web/README.md` (3da698b);
  - `site/mi.wasm` and `dist/` rebuilt from the refactored code (05290c6); NOTES (664aebd, cdab68f);
    docs merged (b5684bc).
- **Why:** the two branches were built in parallel against 3051426; the web build read the folders
  the core refactor moved, and the page typed its own copy of every knob.
- **Owner:** 2026-12-21 (plan): "I want rings fx too… I want the website playground to be built
  the same."; (team): "Yeah sure - parallelize as much as possible"
- **Proof (integration builder, fresh clone):** validator 47/0 × 3 both builds; ctest 4/4 both;
  `plugin_checks.sh` all passed; `bitidentity_refactor.sh` 12/12, 620/620, 18/18, 62/62;
  `bitidentity_web.js` 601/601 on the rebuilt `mi.wasm` (sha256 `a7f3a6a5…`); `fidelity.py` 30
  cases (48 kHz Plaits and several Rings models exact, the rest < −120 dB re peak); page dump
  identical line for line apart from 0–100 % knobs now carrying `"max":1` (8,833 lines); 26 panel
  stills byte-identical; Impeccable 21 = baseline. Re-run independently from a fresh clone for the
  docs (entry above).
- **Left as was (flagged):** `plugin_checks.sh` still types ~300 IDs by hand; Rings FX Vel Target
  default 2 on the page vs 0 in the worklet (inaudible: the FX forces Vel Target off).
- **Next gate:** a fresh review of the integrated tree before it goes to `main` (PROCESS.md).

## 2026-12-21 — Shared core for the plug-ins (landing, `refactor/core`, 9 commits)
- **What:** shared code moved into `plugins/core/` as four layered libraries (67b4ab9); one
  `PluginInfo` per plug-in, tables exported as JSON and checked by ctest (b26cec5, a6098a7);
  shared parameter rows written once in `engine/SharedRows.h` (c31401a); one plug-in class
  `lab::vst::NotePlugin` plus `DryWetMix` and `Transport` (80a2d8f); shared control layer
  `engine/Controls.h` (0736ae7); `plugins/STRUCTURE.md` with the layout, naming and rules
  (edacd95, 3b8fc2c). Also carries the harness commit (e65b9e8).
- **Why:** the owner wants the pieces modular and reusable for future plug-ins; the architecture
  page's modularity findings listed what was duplicated.
- **Owner:** 2026-12-21 (handoff): "…making the pieces modular and non-monolithic as much as
  possible so that we can take these principles and sturctures easily into future plug ins." and
  2026-12-21 (plan).
- **Proof:** `bitidentity_refactor.sh`: tables 12/12, renders 620/620, states 18/18, new-host
  62/62, default and page-1 builds. Validator 47/0 × 3 both builds; ctest 4/4; `plugin_checks.sh`
  all passed. Web engine built from the new tree (only `sources.sh` changed, scratch):
  `bitidentity_web.js` 601/601 (`mi.wasm` bytes differ from the baseline from 0736ae7 on, renders
  identical).

## 2026-12-21 — Web build and tools run from the repo (landing, `refactor/webtools`)
- **What:** `web/build.sh` builds `site/mi.wasm` from `plugins/` directly (no snapshot); the file
  list moved to `web/sources.sh`; `--prof` replaces `build-prof.sh`; tools use repo-relative
  paths; `package.sh` writes the top-level `dist/` (d002aa5, bec11ac).
- **Why:** the web build only ran in the old sandbox (hard-coded paths, an uncommitted snapshot):
  architecture page finding 9.
- **Owner:** 2026-12-21 (plan): "I want the website playground to be built the same."
- **Proof:** `mi.wasm` rebuilt from a fresh clone: sha256 `44875b65…f326`, identical to 3051426's.
  `package.sh` output identical to the committed `dist/VST/`. Validator 47/0 × 3, ctest 2/2,
  `plugin_checks.sh` passed. Open then: `web/tools/fidelity.py` couldn't run (missing `test/offline.html`); fixed by
  the integration (cfd6773).

## 2026-12-21 — Bit-identity harnesses (landing, `refactor/harness`, 2f69e3d; carried into `refactor/core` as e65b9e8)
- **What:** `plugins/tests/bitidentity_refactor.sh` (native: tables, 620 renders, states, host)
  and `web/tools/bitidentity_web.js` (601 renders through the page's own worklet `Host`), plus the
  baseline corpus of commit 3051426 at `/home/claude/baseline-3051426` (outside the repo).
- **Why:** the guard rail for every refactor: sound, IDs and state must not move.
- **Owner:** 2026-12-21 (plan): "get the plugins to as stable as possible state before pulling
  them to machine."
- **Proof:** baseline vs itself 100 %; a fresh rebuild of 3051426 reproduces it 100 %; negative
  controls show differences (web: one Plaits default changed → 97 differ; native: builds swapped
  → 6 tables, 24 renders and Plaits states differ).

## 2026-12-21 — Owner decisions: no hurdy-gurdy; clean-up before the device test (landed, 6f835ed)
- **What:** `design/owner.md` records that the 2026-11-11 build order is not current, the plan
  (modular clean-up of Plaits, Rings, Rings FX and the web playground now, before the device
  test), and the docs-and-process request. `HANDOFF.md` Job 3 marked superseded.
- **Owner:** 2026-12-21: "We talked about porting plaits and rings to machine" / "You're confusing
  stuff from before they opened the source code"; "I want rings fx too…".

## 2026-12-21 — Architecture page; Impeccable for the site (landed, 0a50fd8)
- **What:** `site/architecture.html`: signal and control flow, code map, build and test map,
  state and IDs, where the code disagreed with `HANDOFF.md` (10 points), modularity findings and a
  proposed shared-core boundary. Linked from the footer of `index.html` (one edit). Impeccable
  vendored at `.claude/skills/impeccable` (skill v4.13.20, detector 4.13.16), site only. Published
  to `gh-pages`.
- **Why:** HANDOFF Job 1.
- **Owner:** 2026-12-21 (handoff): "…i want an architectural diagram with how this plugin works and
  how all the code is set up and next i want a team to double check…"; (Impeccable): "…not for the
  plugin but for the site"; (dark theme): "A" → light only.
- **Proof:** a fresh verifier checked every box against the code (file:line); 17 fixes applied in
  review round 1. Playwright 390/1440: no console errors, no horizontal page scroll. Impeccable:
  `index.html` 21 findings = baseline; `architecture.html` 11, all from the reused system. Native
  rebuild of 3051426: `.so` identical to `dist/`.

## 2026-12-21 — Handoff (landed, 3051426; ecbf0dd logged the DX7 "no")
- **What:** `HANDOFF.md`: where things stand, architecture in one paragraph, team and process,
  lessons learned, Jobs 1–3, backlog, a prompt for a new session. This commit is the **bit-identity
  baseline** for all refactors.
- **Owner:** 2026-12-21 (handoff): "i want a handoff yes…" / "i want the handoff to have future
  agents do this not you".
- Also 2026-12-21: loading your own DX7 banks or wavetables: "no".

## 2026-12-19 — Page fixes after the owner tried it (landed, 9328e31, 24c14c6, 2340339, e8d09c5, ed300ca)
- **What:** the Sound dialog and single nav restored after a wholesale page rebuild had wiped them
  (9328e31; origin of the rule "edit `site/index.html`, never regenerate it"); no double-tap zoom,
  finer knob drag, double-tap a knob to reset; Play/Stop became a Clock on/off switch; zoom off on
  phones; Sound button shows on/off.
- **Owner:** page requests while testing it; the commit messages are the record (these aren't in
  `design/owner.md`).

## 2026-12-19 — Spec v1.6: Review 4 fixes (landed, 3ff2e37)
- **What:** Rings FX input clipped to ±1 after the Input gain (as the module's codec), host input
  sanitised, a recovery guard that resets the engine on a non-finite block; the same in the web
  glue. INSTALL step E2 (Pitch Hold by ear).
- **Why:** REVIEW4 blocker B1: FM Voice with a hot input went permanently NaN (since v1.3).
- **Proof:** REVIEW4 round 2: **Pass**. `plugin_checks.sh` ×2 identical logs, `bitidentity_v14.sh`
  283 identical + 12 by design (v1.5) + 6 from the clip; 0 audio-thread allocations; fuzz seeds
  clean.

## 2026-12-19 — Pitch Hold knob on Rings FX (landed, 3ff2e37)
- **What:** knob "Pitch Hold" (ID 44, default On): Off = back to the Note knob after a pad tap, On =
  hold the last pad.
- **Owner:** 2026-12-19: "Make the a b decision a knob choice — not sure how to word it."

## 2026-12-19 — Spec v1.4 / v1.5 (landed: spec 4b2bf2e, 62e9e04; page preview f165712; build 3ff2e37)
- **What:** a jack per input (Src / Amt / Shape / Rate) with an LFO each; ADSR (Plaits Mode, and a
  patch source); Note as a source with Note Base and Pitch; the 17-chord set; strip steps chords
  (Rings too); Level jack tremolo; Rings FX Strum / Follower; page-1 Patch fallback build. v1.5:
  three changes after REVIEW3.
- **Owner:** 2026-12-18/19: "i feel like each input should have its own lfo"; "the plug in needs its
  own adsr…"; "oh i like 3 with a control for how pitch could be fixed or the key"; strip chords
  "yes"; tremolo "sure".
- **Proof:** with every new control at default, output bit-identical to v1.3; REVIEW3 (blocked,
  then fixed) and REVIEW4.

## 2026-12-18 — First build: Plaits, Rings, Rings FX; playable page (landed, 2366d2e … 0ad0131)
- **Commits:** 2366d2e (repo: spec, jobs, context, owner decisions), 3a267bf (visual model page),
  7b1a468 (playable page), c0ea351 (plug-in source, reviewed builds, INSTALL, spec v1.2), f52e761,
  f950db0 (rename to Plaits / Rings / Rings FX), e98ab9c (desktop VST parked), 0ad0131 (Wander →
  Random Mod, spec v1.3).
- **What:** three Linux VST3 plug-ins for Maschine+ OS 2.4 Custom VSTs from unmodified Mutable
  code (zig cross-build, glibc 2.35, x86-64-v2); the playable page (`site/`, engines in WebAssembly
  in an AudioWorklet); repo `adamtrabold/maschine-lab`. Random Mod (was "Wander"), Clip switch,
  Peace models in Rings, module names for now.
- **Owner:** 2026-12-18: "go ahead and spin up a team(s)…"; "make me a visual model of this too…";
  "lets name these rings and plaits direclty…"; "yeah add the clip switch"; Wander → "maybe random
  mod?"; desktop VST parked.
- **Proof:** REVIEW (blocked: uninitialised DSP state, dropped chord notes) → fixed → REVIEW2
  **Pass**.

## 2026-11-11 — Reaktor spike (superseded)
- **What:** a reference harness and `.ens` format research (`research/spike-summary-2026-11-11.md`).
  Replaced by the Custom VSTs route once OS 2.4 allowed third-party plug-ins.
- **Owner:** 2026-11-11: "i'd say plaits and rings are top…" (the rest of that order is no longer
  current, per 2026-12-21).
