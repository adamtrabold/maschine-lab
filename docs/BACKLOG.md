# Backlog

Every open problem, question and idea that nobody is working on yet. Finished items are removed; the old list, with everything closed, is in [archive/docs/BACKLOG.md](../archive/docs/BACKLOG.md).

- [Decisions for Adam](#decisions-for-adam)
- [Bugs](#bugs)
- [Things to check on the Maschine+](#things-to-check-on-the-maschine)
- [Code and tools](#code-and-tools)
- [Site](#site)
- [Parked](#parked)
- [Ideas](#ideas)

**Adding to it.** If you find a problem you aren't fixing now, add it here with the next free number (120). Remove an item when it's fixed. Never reuse or change a number, because code and other docs point to them. Agents don't settle anything under "Decisions for Adam".

## Decisions for Adam

### How the plug-ins sound and behave

**108. Chiptune on Plates never stops.** With the default Timbre Env (0 %), the note keeps sounding after you let go, in Ping, Gate and ADSR. The module's code does this too. Keep it, or change it?

**109. Speech on Plates is almost silent at its defaults.** You hear a 10 ms click, then nothing. Its volume follows the note's level, and Ping sends only a very short pulse. Keep it, or change it?

**107. Two Plates sounds die away in Drone.** They are five of the 32 patches in 6-Op FM 2 (17, 26, 27, 28 and 32; the default lands on 17), and Speech with Morph at 100 %. The module does the same.

**30. Velocity does nothing on Frings' Peace models when Vel Target is Strike.** Strike clicks into the audio input, and those models ignore the input.

**99. Clowns FX drones can go over full scale.** With nothing coming in, Density 20 % and Feedback 100 % in Granular peak at +5.0 dBFS at 44.1 kHz. The module does this too. The website turns it down; should the plug-in?

**105. Clowns plays an octave low in both lo-fi qualities.** The module does this, because it runs at half the rate there. It's odd on an instrument with pads.

**101. Clowns FX's Freeze knob still says On after the sound is wiped.** Changing Quality, or going into or out of Spectral, Oliverb or Resonestor, empties the memory. Nothing is held until you turn Freeze off and on again. The website says so; the Maschine+ can't.

**116. Beans and Clowns treat an empty Freeze differently.** If a project has no recording to load, Beans turns Freeze off and Clowns leaves it on with nothing held. Pick one. They also load recordings with separate code, which can stay separate.

**27. Plates is quiet.** One note peaks around −20 dBFS, which leaves room for eight voices. It's hard to hear on a phone.

**28. Plates can go over full scale when the host isn't running at 48 kHz.** Converting the rate can push peaks up to 1.49 times full scale, at 88.2 kHz with random settings. This isn't a bug; the level is Adam's call.

**68. Two blended outputs on Plates can also go over full scale.** Matching the volume of a blend adds up to 5.7 dB, and Plates has no Clip switch. It takes several loud voices at once. Adam chose to have no limit on the peaks.

**32. In Plates' ADSR mode, Decay at its default 50 % hides Env Rel.** The sound's own tail is longer than the release. A lower Decay could be suggested for that mode.

**34. Chords share one set of patching values.** When several notes start at the same moment, they all use the first note's jack values.

**36. Choices the builder made where the design was silent.** Confirm or change them: how Velocity scales, how Glide moves, the strength of the Strike click, where Frings' drone strings sit, and others. The lists are under "Builder choices" in [archive/plugins/NOTES.md](../archive/plugins/NOTES.md).

### Names and order

**93. Where knobs still break the naming and order rules.** The rules are in [STANDARDS.md](STANDARDS.md).

- **Order:** on Clowns and Clowns FX, patching starts on page 3 with Blend.
- **Two names for one thing:** V/Oct on Clowns is Key/Fixed elsewhere. In Gain on Clowns FX is Input Gain elsewhere. A jack's LFO shape is "LFO" on Beans and "Shape" elsewhere.
- **One name for two things:** Spread (Clowns and the others), Position (Frings and Clowns), Dry/Wet (a plain mix on the effects, something else on Beans and Clowns), and Feedback in Resonestor.

Changing the order is safe for saved projects.

**106. Tune means two things.** On Plates it transposes. On Frings it moves only the drone strings, and does nothing on Modal. From reading the code, it may only matter on Sympathet with Structure below about 14 %. Adam wants it to work like the module, so the question is only whether to rename it.

**26. Fix the names and IDs for good.** Before sharing the plug-ins, freeze their names, IDs and knob order, so other people's projects keep opening. This was waiting for the device test, and all seven now work.

**29. Where Frings FX sits in the menu.** It's filed as `Fx|Modulation`. `Fx|Filter` or `Fx|Reverb` might fit better. Check first whether the Maschine+ sorts by this.

**35. Sym Chord shows a % at Polyphony 3 and 4.** Mutable never named those chords, so names would be ours.

### Other

**84. Two choices on the Beans page.** The newest sound is on the left of the diagram. Freeze sits beside the diagram, and could also sit by the pads. Both stay as they are until Adam says otherwise.

**98. Three house rules don't match this repo.** REC-3 says to read all of `docs/` before working; here agents read only what the task needs. TALK-2 points to a line of an old `HANDOFF.md`. REC-2 puts Adam's words at the bottom of `design/owner.md`; here they go at the top of a topic in `docs/DECISIONS.md`. Change them in adamtrabold/housekeeping? Its `adopt.sh` and `check.sh` also expect every project to have a copy of the rules, and this one now links to them.

**102. Tell Mutable about a bug?** Stretch has been silent in the published Clouds code since March 2023. A merge removed two copies of a line (`done_ = false;` in `clouds/dsp/window.h`) instead of one. Ours works, because we put it back.

## Bugs

### Clowns

**100. A click can follow a mode change on Clowns FX.** The first change into Loop after a start or a wipe steps by up to 0.15, about 20 ms in. After a wipe, Granular and Spectral play the recording's hard edge 160 to 300 ms later. Test with a steady 110 Hz tone. A longer fade would hide the first one.

**111. Clowns FX clicks in Loop each time AutoFreeze or the touch strip catches.** It measures 0.09 on a steady 0.3 tone; the module's own Freeze makes 0.15. Listen first. A short fade around the catch would hide it.

**112. The end of the touch strip can be almost silent on a saved Clowns FX sound.** It happened with Granular in 4s Stereo, frozen at 4.6 s: −57 dB at the very end. Freezing 0.2 s earlier or later is fine. Start with the oldest loudness values in `Firmware::loudness()`.

**113. Extreme sound can make Spectral clip the wrong way.** A sum overflows in `overlap()` in `ClownsFirmware.cpp`, as in Mutable's code. That one sample jumps to the opposite side.

**104. Stretch may join its pieces differently from the hardware.** `clouds/dsp/correlator.cc` line 60 does something that works one way on the module's chip and another on ours. It affects about 1 in 32 joins. This comes from reading the code, not from measuring.

### Beans

**77. Undo may cause a short blip while Beans is playing.** For a few milliseconds the old sound engine gets the new knob values. This was seen in the code, not heard.

**78. A counter in Beans can overflow after about 12 hours.** It takes Delay with Seed patched and no clock arriving. Stop counting `sinceTick_` at `kSpacing` in `DelayGuard.h`.

**79. Two small Beans FX problems.** A delay saved unfrozen with Size between 98 and 99 % reopens as a cloud. After loading a project, the old engine (about 1 MB) stays in memory until the next save or load.

**83. Beans' Pitch can read "-0.0 st".** It happens just left of the middle. Fix the rounding in `formatPitchTravel` in `BeadsParams.h`. The website shows "+0.0 st".

**90. Beans FX can save an empty Freeze.** It takes setting Freeze while the plug-in is stopped, then saving before any sound has run. This is unlikely on the Maschine+, which runs all the time.

### Shared code

**67. Volume matching overshoots on one sound.** On Frings FX with Modal, Polyphony 4 and drums going in, a blend of the two outputs comes out 0.7 dB too loud. No setting tried fixed it without making other sounds too quiet. The check allows it.

**22. Synced LFOs differ slightly with the audio buffer size.** The difference between buffers of 128 and 4096 is −28 to −84 dB. They line up with the song position again at every buffer.

**15.** **stmlib `Random` is one static shared by all instances**: every copy of a plug-in draws from one random-number generator. It's harmless, and it's Mutable's code, so we can't edit it. Random Mod doesn't use it.

**16. Random Mod's starting number has the same weakness.** The counter in `wanderSeed` (`core/engine/Wander.h`) isn't protected when two plug-ins start at once. It's harmless.

**87. A Mutable table is read one value past its end, in every plug-in.** This is `lut_raised_cosine` in `marbles/random/lag_processor.cc`, used by the Random LFO shape and Random Mod. The value is multiplied by 0, so you can't hear it. To see it, run `tests/beads_sanitizers.sh quick`. To fix it, keep the phase below 1 in `Wander.h` and `LfoVoice`.

**103. Clowns reads two more tables one value past their end.** They are `lut_window` (`clouds/dsp/grain.h` line 101) and `lut_raised_cos` (Parasites' `random_oscillator.h` line 69). The value is multiplied by 0 here too, and this is outside code we don't edit.

## Things to check on the Maschine+

The steps are in [INSTALL.md](../INSTALL.md).

**37. The tests without an answer.** Pad pressure, pads into an effect, names redrawing on screen, tempo, processor load, PLAY and STOP cutting off Frings, Pitch Hold by ear, Macros, pad 1's note, and whether note 60 is called C3 or C4. One has no test there: whether the Maschine+ ever sends empty audio buffers.

**37a. Does a frozen Beans sound come back?** Save, close and reopen a project with a frozen Beans FX. This is the most important one. Each frozen sound adds about 785 KB.

**38. If names don't redraw,** tell the host that the text changed whenever Engine or Model moves: `restartComponent(kParamValuesChanged)`, from the screen's thread.

**76. Listen for a dropout when Quality changes on Beans FX.** Use the smallest audio buffer. The change may cost about 0.5 ms on the Maschine+'s processor.

**118. Set AutoFreeze and Gaps by ear on Clowns FX.** Their numbers were set by measuring, for example what counts as loud and how quiet a gap is. They're in `ClownsHolds.h`.

## Code and tools

### Tidying the code

**7.** **Engines read test hooks from the environment**, so test-only code ships in the plug-ins. The hooks are `LAB_TEST_NAN_AT_BLOCK` in `ResonatorEngine.cpp` and `LAB_TEST_WANDER_SEED` in `core/engine/Wander.h`. They do nothing unless set.

**12.** **Rename the engine namespace** from `lab::mi` to `lab::engine`. Change `web/tools/make_gen.py` at the same time, because it looks for the old name.

**13. The web code generator is fragile.** `web/tools/make_gen.py` anchors on three lines of `ResonatorEngine.cpp`. It stops with an error if they change.

**14.** **Export the engines' role defaults with the tables**, so the page (`ROLEDEF`) and `engine-worklet.js` (`NO_KNOB`) stop keeping their own copies. This also fixes 3b.

**14a. The web code gets at private data by a trick.** `web_glue.cpp` reads the voice allocator through `#define private public`. Give the engines a small read-only way to ask instead.

**17. We're close to the limit on knobs per plug-in: `kMaxParams` is 64** (`core/params/ParamTable.h`). Clowns FX uses 56 and Plates 54.

**18. Two comments ran together** on the `testNanAtBlock_` line in `ResonatorEngine.h`.

**53.** **Unused shared DSP headers**: nothing uses `OnePole.h` and `Smoother.h` in `plugins/core/dsp/`. Remove them, or write down why they stay.

**58. The build prints Steinberg's warnings around ours.** Mark the VST3 SDK's folders as `SYSTEM` includes, so our own warnings stand out.

**71. Old names are left in the code.** `plaits_flow`, `rings_flow` and the `{{PLAITS}}` and `{{RINGS}}` placeholders are in `web/tools/site_pages/`, and the `rr_*` functions are in `web_glue.cpp`. Rename them when nobody else is editing those files.

**73. Do a clean build after adding a header to `upstream/beads_shim/`.** Ninja doesn't notice it by itself.

**81. `web_beads.cpp` copies about 60 lines from `BeadsPlugin.cpp`.** Move the shared steps to one file that both use.

### Tests and checks

**119. Nothing checks the docs automatically.** A small script should catch dead links, start-up docs that have grown too long, and site pages that don't match their source.

**4. The sound baseline is missing.** It lives outside the repo, and the sandbox no longer has it. Make it again before the next reorganisation ([BUILDING.md § 7](BUILDING.md#7-prove-the-sound-didnt-change)), or find it a permanent home.

**110. Check every Beans mode and knob.** Each one has to do something you can hear. Plates, Frings, Frings FX and Clowns have been checked this way; Beans and Beans FX haven't.

**9.** **`plugin_checks.sh` types ~300 parameter IDs by hand.** It should read them by name from the exported knob tables. The unit tests already catch an ID that moves.

**115. `web/tools/fidelity.py` never fails.** It only prints a table, so a wrong knob shows up as one large number. Give each case a limit. Also find out why "Beans even grains, LFO > Wave, Freeze clock 2 Hz" is at −96 dB when most cases are below −120.

**19. The full checks no longer show Frings FX's Clip cutting** (section 15). Its input is now limited first. The Frings test covers the shared code.

**20. The Random Mod checks pass only with a fixed starting number.** `tools/steps.py` isn't reliable without one.

**21. Test 17a counts strums but doesn't check when they happen.**

**64. The two-output checks run only at 48 kHz,** with one pattern of notes (`tests/outputs_check.py`). Other rates should match, but nothing proves it.

**69. No test pins the volume-matching numbers.** Someone could change its timings or its +12 dB limit unnoticed. Record the expected level of each recording in `bitidentity_expected.txt`, and test the numbers directly.

**88. One Beans save test can't fail.** The "change of clock" test saves about 10 ms after the change is over. It should save during the change.

**89. The Beans torn-copy test misses a broken lock in 2 of 6 runs** (check 14 in `beads_tests`).

**54. Some page tools always write to the same folder.** `smoke.js`, `shots.js` and `samples_test.js` use `web/out/shots/`, so agents sharing a worktree overwrite each other. Let each take a folder.

**23. Build once with NI's own SDK** (`--preset maschine-plus`), if its download can be reached. The sandbox blocks it.

**117. Old packages make up most of the repo's download.** Past copies of `dist/plates-frings-wip.tar.gz` are about 47 of its 67 MB. Put new ones in GitHub Releases, under a name that says all seven are in it.

## Site

**96. The site as the project's design system.** Adam wants playable versions, and also "here’s how all this stuff works and how you should make decisions". It should be built from the same files agents read, with no second copy. It includes a behaviour table: what the strip, pads, Freeze, outputs and saving do in each plug-in. Adam: "things like the behavior table should either be or also be on the website". Five concepts are on the branch `site/design-system`, in `design/site/`. The design director scored E highest, at 9. Adam hasn't chosen: he asked to sort out the docs first. synths-to-go is a reference, not a template: "make the best decisions for this don’t just copy that verbatim". Today's principles page is a hand-written summary, and lacks the knob-order rules and the rule that every setting does something you can hear.

**3.** **Page scrolls sideways on phones by 3 px.** At 390 px wide the page is 393 px. `node web/tools/smoke.js` shows it as `phone scroll [ 393, 390 ]`.

**82. Jacks view is empty until you move a knob,** and doesn't redraw when you switch between Plates, Frings and Frings FX. Beans redraws it.

**114. Clowns FX's Density text doesn't fit its screen on a phone.** The text is "100% random".

**91. The footer is out of date.** It says the content comes from params-spec v1.4.

**97. The page's "Gaps" list is out of date.** It says how far the strip pushes Morph and Position isn't set, but the strip adds the full range. Check every line, together with 91 and 96.

**3b. Vel Target on Frings FX has two different defaults.** It's 2 in `site/index.html` and 0 in `site/engine-worklet.js`. You can't hear it, because the effect ignores Vel Target. Item 14 fixes it.

**3c. Without `site/param-tables.js`, the knob panel is dead.** The browser's console says why. Should the page say so too? That's a design call.

**10.** **Texts the tables don't carry are typed in the page**: DX7 patch names, chord names, the FM ratio table and the range texts. Some values also look different from the device (C♯3 and C#3). Whether they should match is a design call.

**55. Some labels on the architecture page may be tight.** `gen.py` prints 12 `note (text may be tight)` lines. Look at those spots at 390 and 1440 px.

**31. "Amt 50 %" isn't the same amount on every jack.** The curves differ. Keep that in mind when writing help text.

**40. Try the page on an iPhone.** Check how it loads and how touch feels. The limit of 4 voices on phones may not be needed.

**80. Try Beans in Safari on an iPhone.** Check loading, sound, the Freeze switch and how smoothly the diagram moves.

## Parked

Adam said not now. Don't start these without asking him.

**25.** **Frings FX has no bypass parameter**, a standard switch that lets a host turn an effect off. Steinberg's validator mentions it.

**41. Dark mode for the site.** The site is light only.

**42. A desktop version** with a screen that looks more like the module.

**61. Double-tap a knob on the Maschine+ to reset it.** The device has no such reset. It might work with a script in OS 2.4 that uses knob touches; Adam would have to export the Custom Resources once. Nobody has tested whether the plug-in page accepts a script like that.

## Ideas

**60. Save presets, then show them in the Maschine+ browser.** Today the plug-ins load only from the plug-in menu. Adam said: "I’d like a way to save presets." It starts with a design pass with him, on how saving works on the device.
