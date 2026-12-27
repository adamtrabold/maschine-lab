# How everything behaves: verified facts (read from code, 2026-12-27)

For the site's behaviour table. Code wins over spec. Nothing here was heard or tried on a Maschine+: "verified" means read in the code (upstream included), the exported tables, the spec or `design/owner.md`. **[run]** = the second agent also ran the plug-in's engine on a computer. **[spec]** = taken from the spec, not re-checked in code. **[page]** = the web page's claim.

Paths: `PV`/`PVP` = `plugins/plugins/pvoice/PVoiceEngine.cpp`/`PVoiceParams.h` · `RE`/`RP`/`RPl` = `resonator/ResonatorEngine.cpp`/`ResonatorParams.h`/`ResonatorPlugin.cpp` · `BE`/`BC`/`BP`/`BPl` = `beads/BeadsEngine.cpp`/`BeadsCore.cpp`/`BeadsParams.h`/`BeadsPlugin.cpp` · `CE`/`CC`/`CP`/`CPl` = `clowns/ClownsEngine.cpp`/`ClownsConfig.h`/`ClownsParams.h`/`ClownsPlugin.cpp` (all under `plugins/plugins/`) · `core/` = `plugins/core/` · `up/` = `plugins/third_party/` (fetched, not in git) · `owner:N` = `design/owner.md` line N.

## 1. Pads, voices, release

| Plug-in | A pad / note | At once | Release | Evidence |
|---|---|---|---|---|
| Plates | Plays that pitch (or the Key/Fixed note) | Voices: Mono, Legato, 2, 4 (default), 6, 8; a new note takes the voice already on that pitch, then a silent one, then the one released longest ago, then the oldest | By Play Mode. **Ping** (default): a hit; letting go does nothing [run], except on 6-Op FM, where it releases the patch's own envelope [run]. **Gate**: sounds while held, then the LPG closes (Decay). **ADSR**: held sound, ADSR release (never faster than Decay). **Drone**: sustains while held, 5 ms fade out, on every engine [run]. 6-Op, String, Modal and the drums always skip the LPG; Chiptune skips it outside Drone; Speech skips it on its word banks (Harmonics above about 44 %, the default 50 % included) outside Drone. **Chiptune never stops at the default Timbre Env 0 %** in Ping, Gate or ADSR: still at full level 30 s after note-off [run]; turn Timbre Env up for a decay. **Speech at its defaults in Ping is only a click**: about 10 ms, then silence, unless Velocity is 0 %, Harmonics is lower or Play Mode is Gate [run] | PV:55-61, 198-236, 442-455, 479-492; PVP:33,69; `core/engine/VoiceAllocator.h`:7-15, 187-210; `up/eurorack/plaits/dsp/voice.cc`:42-65, 182-191, 227-247; `engine2/chiptune_engine.cc`:67-70, 109-123; `engine2/six_op_engine.cc`:143; `engine/speech_engine.cc`:71, 121-124 |
| Frings | Strums a string at that pitch | Polyphony 1-4, default 2; notes played together all strike | None: strings ring on (Damping). Note-off only drops that note's pressure and, on the last key, closes the ADSR source | RE:114-141, 390-429; RP:79 |
| Frings FX | Sets the pitch and adds a strum (if notes reach an effect). A strum moves to the next string, so **at the default Polyphony 1 it changes nothing in the string sound** [run]: there a note only sets the pitch | Polyphony 1-4, default 1 | Pitch Hold On (default): pitch stays. Off: back to the Note knob | RE:257-265; RP:125,141; `up/eurorack/rings/dsp/part.cc`:480-494, 309, 337, 393 |
| Beans | Sets pitch, opens the ADSR (steady tone), and with Seed Src = Notes (default) starts grains (Seed Latch Off: a held key makes a roll of grains, paced by Density) | One note, newest wins; release returns to a held one with no new hit. Up to 32 grains | ADSR release on the steady tone only; grains and reverb ring on. Drone On: tone never stops | BE:62, 108-130, 154-168, 310-314, 344; BC:400; BP:227, 236 |
| Beans FX | Does nothing until Seed Src, Frz Src or a jack uses it (also gates the ADSR, restarts Note-phase LFOs) | Newest counts | As the source that uses it | BE:108-130, 154-169, 222, 242 |
| Clowns | Trig + pitch: fires a burst into a tuned-string voice (Resonestor) | One pitch at a time; each new note swaps between the module's 2 string voices, so the old one rings on. Simultaneous notes go 2 ms apart; sound 5 ms after the key | No VCA: rings on, length set by Density (from about 86 % it never dies [run]). Pitch stays, or goes back to a key still held, with no new hit | CE:130-167, 183-213; CC:29-33; `up/parasites/clouds/dsp/resonestor.h`:144-152, `granular_processor.cc`:263-268 |
| Clowns FX | Same Trig + pitch, in whatever Mode (if notes reach an effect) | As Clowns | As Clowns | CE:130-213 |

## 2. Velocity, pressure, bend

| Plug-in | Velocity (default job; knob) | Pressure (default job; knob) | Bend | Evidence |
|---|---|---|---|---|
| Plates | Loudness and brightness through the LPG; Velocity 100 % | Adds to Timbre; Pressure +50 % (±) | Pitch; Bend 2 st (0-24) | PVP:70-71; PV:285, 320, 373, 450-455 |
| Frings | Strike click (Vel Target: Strike / Bright / Off); Velocity 60 % | Adds to Damping; Pressure +40 % (±) | Pitch; Bend 2 st | RP:80-83; RE:256, 347, 410-420 |
| Frings FX | None (source only; no knob) | None (source only) | Pitch; Bend 2 st | RE:209, 256, 347 |
| Beans | Level of the steady tone only; Velocity 60 % (grains unaffected) | None (source only) | Pitch; Bend 2 st | BP:233; BE:227-235, 312, 344 |
| Beans FX | None (source only) | None (source only) | None (source only) | BE:227-235, 307 |
| Clowns | None (source only) | None (source only) | Pitch; Bend 2 st | CE:402-418, 479-480 |
| Clowns FX | None (source only) | None (source only) | Pitch; Bend 2 st | same |

For **strip, bend and pressure**, a default job stops as soon as that control is picked as a Src on any jack (`core/engine/Controls.h` `jackUse`:45-59). **Velocity keeps its default job** when it's also patched. Bend, wheel and channel pressure arrive through hidden, unsaved parameters; unverified on Maschine+ (`core/vst/NoteEffect.h`:6-12).

## 3. Touch strip (mod wheel, CC1)

| Plug-in | Default job | Switched off when | As a jack source | Evidence |
|---|---|---|---|---|
| Plates | Chord engines (Chords, StringMach, Chiptune): steps up the 17 chords from Harmonics. Others: adds to Morph | Strip picked on any jack | 0 to 1 | PV:292-298 |
| Frings | Adds to Position; on Sym Chord and the 6 Peace models steps through 11 chords | Strip picked on a jack | 0 to 1 | RE:220-225 |
| Frings FX | None | n/a | 0 to 1 | RE:222-225 |
| Beans | Adds to Wave | Strip picked on a jack | 0 to 1 | BE:308 |
| Beans FX | None | n/a | 0 to 1 | BE:232, 307 |
| Clowns | None | n/a | 0 to 1 | CE:410 |
| Clowns FX | None, unless **Strip Frz** On (default Off): first fifth live, the rest holds; in Granular, Stretch and Loop it also picks the spot (needs 0.25 s recorded and a fresh touch) | Strip picked on a jack; nothing to do in Resonestor | 0 to 1 | CE:484-495; CP:137-138; `ClownsHolds.h`:22-24, 169-172, 218 |

## 4. Freeze

| Plug-in | Where | Holds | Saved with the project | Evidence |
|---|---|---|---|---|
| Plates, Frings, Frings FX | None (not on the module) | - | - | tables |
| Beans | Knob 7 (p1); Frz Src Off / Notes / Clock (p3); either holds | The sounding grains; no new ones; steady tone still follows keys | Yes, the held grains. Nothing held on load → knob set to Off | BE:169, 387-393, 459; BPl:96-142; `up/eurorack/beads/dsp/wavetable_granular_player.h` `Render`, `wavetable_voice.h`:84-99 |
| Beans FX | same | Stops recording; grains read the held sound; dry passes; Feedback idle | Yes: the whole recording (a jack-held one too). Comes back held | BE:188-206, 456-457; BPl:96-142; `up/eurorack/beads/dsp/granular_processor.h` `ProcessInternal` |
| Clowns | Knob 7; Frz jack (p6). Last move wins | Resonestor: swaps voice once, then Trig stops alternating: new notes restrike that one voice, the other rings on | Knob only | CE:78, 275-276, 299-310; `resonestor.h`:144-152 |
| Clowns FX | Knob 7; Frz jack; also AutoFreeze and Strip Frz (p7). Strip beats knob/jack beats AutoFreeze | Recording (modes Granular, Stretch, Loop, Spectral), tail (Oliverb); Resonestor as Clowns | Recording in the first four modes, only when held by knob/jack. **Not** Oliverb/Resonestor, not strip or AutoFreeze holds. Changing Quality, or into/out of Spectral/Oliverb/Resonestor, wipes and unfreezes (knob still reads On) | CE:44, 227-244, 312-329; CPl:65-92; `ClownsHolds.h`:205-221; `up/parasites/clouds/dsp/granular_processor.cc`:81-93, 208-212 |

## 5. Outputs

| Plug-in | Outputs | Knobs (default) | Evidence |
|---|---|---|---|
| Plates | Module's OUT / AUX | Out > Aux 0 % (OUT only), Spread 0 % (mono); last page. Level matched when blended | PV:250-262, 512-515; `core/engine/OutputPair.h` |
| Frings, Frings FX | ODD / EVEN | Odd > Even 50 %, Spread +100 % (ODD left, EVEN right); last page. FX: acts on wet only | RE:465-483; RP:95,143 |
| Beans, Beans FX | Plain stereo pair | none | BC (`clipOut`) |
| Clowns, Clowns FX | Plain stereo pair | none (its "Spread" is the module's own 0-100 %) | CE:476, 515-517 |

## 6. Dry/Wet, input level

| Plug-in | Dry/Wet (knob 8) | Input level | Audio in | Evidence |
|---|---|---|---|---|
| Plates | none | none | none | `core/vst/NotePlugin.cpp`:25-27 |
| Frings | none | none | none | RE:244-247 |
| Frings FX | Default 100 %; linear, dry delayed to line up, keeps its stereo | Input Gain ±24 dB, 0; page 2; clipped at full scale | Summed to mono into the resonator | RE:228-238; RP:122-123; `core/engine/DryWetMix.h` |
| Beans | Default 50 %: **steady tone ↔ grains** (tone −6 dB at 0 %, as the module) | none (Velocity sits in that slot) | none | BP:225; BC:364-366 |
| Beans FX | Default 50 %: your sound ↔ grains; dry −2.5 dB at 0 % (lower on Dirty Tape, which soft-clips [spec]) | Input Gain: Auto, 0…+32 dB, default 0; page 2 | Mono or stereo | BP:193,201; BE:25-32, 361; `up/eurorack/beads/dsp/processor.cc`:211-215 |
| Clowns | Default 100 %. **Not a mix:** string wobble/distortion, "clean" at both ends | none | none | CP:50, 182; CE:475; `resonestor.h`:183, 213-219, 309-312 |
| Clowns FX | Default 100 % dry/wet (distortion in Resonestor) | In Gain −18…+6 dB, 0; page 2 | Stereo | CP:129; CE:383-397 |

## 7. Patching

Every jack: Src, Amt (Beans' Pitch excepted: it has an Amt but no jack), LFO shape (Sine, Triangle, Saw Up, Saw Down, Square, Random, S&H), Rate (left half 17 clock divisions 8 bars…1/32, right half 0.02-20 Hz; default 1 bar). LFO Phase: Free (default) or Note. Synced rates follow song position, run on when stopped, 120 BPM without tempo. Sources: ADSR, LFO, Note, Strip, Bend, Velocity, Pressure; effects add Follower (input level). (`core/engine/Modulation.h`, `Wander.h`)

| Plug-in | Jacks (in page order) | Src default | Other clocked things | LFO restarts (Note phase) | Evidence |
|---|---|---|---|---|---|
| Plates | Model, Harm, Timbre, Morph, FM, Level (6) | "Env" (internal envelope) on Timbre, Morph, FM; else Off. Patching one of those three turns its Env knob off (text "patched") | Random Mod clock | per voice, each note | PV:383-415, 456-471; `PVPlugin` formatDynamic |
| Frings | Structure, Brightness, Damping, Position, FM (5) | Off | Random Mod clock | every strum (note) | RE:315-342; RP:93 |
| Frings FX | same 5 | Off | + Strum Clock (Strum Rate) | every strum: notes, detected hits, Strum Clock | RE:266-267, 323; RP:139 |
| Beans | Wave, Size, Dens, Assign, Shape (5) + Seed, Frz gates (Off/Notes/Clock) | Wave/Size/Shape: "Random" (module's own); Dens/Assign Off. Assign To: Bank/Dry/Wet/Reverb | Seed Rate, Frz Rate | note-ons | BP:36, 133-136, 149-169, 239; BE:242, 250-283, 332-340 |
| Beans FX | Time, Size, Dens, Assign, Shape, Pitch (6) + Seed, Frz | as Beans; Assign To: Feedback/Dry/Wet/Reverb | Seed Rate, Frz Rate | notes, and detected hits while no note is held | BP:33, 208-211; BE:221-243 |
| Clowns | Blend, Pos, Size, Dens, Text, V/Oct, Frz, Trig (8). Blend moves Blend To: Dry/Wet, Spread, Feedback (default), Reverb | Off | none (for a clock: Trig Src LFO, Square) | note-ons only, not the Trig jack | CE:420-468, 202-204; CP:56, 111-112 |
| Clowns FX | same 8 (Blend To default Dry/Wet) | Off | AutoFreeze follows the song (4, 2, 1 bars or 1/2; Gaps follows the input) | note-ons only | CP:27, 54, 133-134; `ClownsHolds.h` |

Stepped inputs with Note source move one step per pad (at Amt 100 %): Model, chords, 6-Op patches (Plates; PV:357-364), chords (Frings Structure; RE:338), Resonestor chords (Clowns Size; CE:441), bank (Beans; BE:335). Continuous inputs: pads 1-16 = 0-100 %. Pitch-like inputs (FM, V/Oct, Beans FX Pitch): one semitone per pad at full Amt (PV:358; RE:337; CE:440; BE:264). Beans' Density: 1 V per octave (BE:266).
Beans' Amt for Time/Wave, Size, Shape, Pitch is the module's own knob. Nothing patched: both sides add randomness (right: anything goes; left: mostly small changes). Something patched: right = how much of the source, left = the source sets how much randomness. First 6 % each side does nothing (BE:18-23; `up/eurorack/beads/dsp/randomized_parameter.h` `value`).

## 8. Randomness

| Plug-in | What | Evidence |
|---|---|---|
| Plates | **Random Mod** (ours, default 0): adds to Timbre and Morph, ±30 %; clock Tempo / Free / Note | PV:265, 325-334; `PVoiceEngine.h`:118-119 |
| Frings, Frings FX | Random Mod: Position ±25 %, Brightness ±15 % | RE:358-376; `ResonatorEngine.h`:126-127 |
| Beans, Beans FX | No Random Mod: module's own (Src "Random" + Amt; Density right of middle) | BP:36; BE:35-40, 292-305 |
| Clowns, Clowns FX | No Random Mod: the module's own dice (grains, FX only; Resonestor's noise burst and scatter, both); a faint input noise (−84 dBFS) so feedback can start | CC:40-42; CE:395 |

All also have Random and S&H LFO shapes. Our random sequences (Random Mod, the LFO shapes, Beans' dice, Clowns' input noise) are new on every load (`core/engine/Wander.h` `wanderSeed`; BE:52; CE:51-52). Clowns' module dice are not: they start from the same seed each time (`clowns/ClownsFirmware.cpp`:228, 417).

## 9. Saved with the project

| Plug-in | Saved | Not saved |
|---|---|---|
| Plates | Every knob (jacks included) | Ringing voices, notes, bend/strip/pressure, random sequence |
| Frings | Every knob | Ringing strings, same as above |
| Frings FX | Every knob | **The held MIDI pitch** (Pitch Hold): after reopening, the Note knob applies until a new note (RE:104, 264) |
| Beans | Knobs + held grains | Unheld grains, reverb tail |
| Beans FX | Knobs + held recording (about 785 KB) | Unfrozen recording, reverb tail, grains in flight |
| Clowns | Knobs only | The ringing strings, the last pitch |
| Clowns FX | Knobs + knob/jack-held recording (first four modes) | Oliverb/Resonestor sound, strip/AutoFreeze holds |

Renaming changed class IDs and tags, so pre-rename Plates/Frings saves don't load (`design/params-spec.md` "State"; owner:92, 101, 102).

## 10. Knob 1, pages, layout (`displayOrder`, `plugins/tests/param_tables/*.json`)

| Plug-in | Knob 1 | Pages / knobs |
|---|---|---|
| Plates | Engine | 7 / 54 |
| Frings | Model | 6 / 46 |
| Frings FX | Model | 6 / 47 |
| Beans | Bank | 6 / 47 |
| Beans FX | Feedback | 6 / 47 |
| Clowns | Feedback | 7 / 52 |
| Clowns FX | Mode | 7 / 56 |

"X jack" = Src, Amt, Shape, Rate unless written otherwise.

**Plates**
1. Engine · Harmonics · Timbre · Morph · Play Mode · Decay · Timbre Env · Morph Env
2. LPG Colour · Pitch Env · Voices · Velocity · Pressure · Tune · Bend · Glide
3. Env Attack · Env Decay · Env Sus · Env Rel · Key/Fixed · Note Base · LFO Phase · Random Mod
4. Model jack · Harm jack
5. Timbre jack · Morph jack
6. FM jack · Level jack
7. Rnd Clock · Rnd Div · Rnd Rate · Rnd Steps · Out > Aux · Spread

**Frings**
1. Model · Structure · Brightness · Damping · Position · Polyphony · Velocity · Pressure
2. Vel Target · Tune · Bend · Random Mod · Rnd Clock · Rnd Div · Rnd Rate · Rnd Steps
3. Env Attack · Env Decay · Env Sus · Env Rel · Clip · Key/Fixed · Note Base · LFO Phase
4. Structure jack · Brightness jack
5. Damping jack · Position jack
6. FM jack · Odd > Even · Spread

**Frings FX**
1. Model · Structure · Brightness · Damping · Position · Note · Polyphony · Dry/Wet
2. Input Gain · Fine · Bend · Random Mod · Rnd Clock · Rnd Div · Rnd Rate · Rnd Steps
3. Env Attack · Env Decay · Env Sus · Env Rel · Clip · Strum · Strum Rate · LFO Phase
4. Structure jack · Brightness jack
5. Damping jack · Position jack
6. FM jack · Pitch Hold · Odd > Even · Spread

**Beans**
1. Bank · Wave · Size · Pitch · Density · Shape · Freeze · Dry/Wet
2. Quality · Wave Amt · Size Amt · Pitch Amt · Seed Latch · Shape Amt · Velocity · Reverb
3. Env Attack · Env Decay · Env Sus · Env Rel · Seed Src · Seed Rate · Frz Src · Frz Rate
4. Wave Src · Wave LFO · Wave Rate · Note Base · Size Src · Size LFO · Size Rate · LFO Phase
5. Dens jack · Assign jack
6. Assign To · Shape Src · Shape LFO · Shape Rate · Key/Fixed · Bend · Drone

**Beans FX**
1. Feedback · Time · Size · Pitch · Density · Shape · Freeze · Dry/Wet
2. Quality · Time Amt · Size Amt · Pitch Amt · Seed Latch · Shape Amt · Input Gain · Reverb
3. as Beans
4. Time Src · Time LFO · Time Rate · Note Base · Size Src · Size LFO · Size Rate · LFO Phase
5. Dens jack · Assign jack
6. Assign To · Shape Src · Shape LFO · Shape Rate · Pitch Src · Pitch LFO · Pitch Rate

**Clowns**
1. Feedback · Position · Size · Pitch · Density · Texture · Freeze · Dry/Wet
2. Spread · Reverb · Blend To · Quality · V/Oct · Note Base · Bend · LFO Phase
3. Env Attack · Env Decay · Env Sus · Env Rel · Blend jack
4. Position jack · Size jack
5. Density jack · Texture jack
6. V/Oct jack · Freeze jack
7. Trig jack

**Clowns FX**
1. Mode · Position · Size · Pitch · Density · Texture · Freeze · Dry/Wet
2. Spread · Feedback · Reverb · Blend To · In Gain · Quality · V/Oct · Note Base
3-6. as Clowns
7. Trig jack · LFO Phase · Bend · AutoFreeze · Strip Frz

## 11. Port of, and deliberate differences

| Plug-in | Port of | Differs on purpose | Why / owner's words |
|---|---|---|---|
| All | Mutable DSP, unmodified | CV jacks → a jack per input with its own LFO; built-in ADSR | owner:24 (2026-12-18) "i feel like each input should have its own lfo"; "no the plug in needs its own adsr control thrers no adsr to patch in on maschine" |
| All with keys | | Note as a patch source; Key/Fixed | owner:25 (2026-12-18) "oh i like 3 with a control for how pitch could be fixed or the key" |
| Plates | Plaits 1.2 (24 engines) | 17-chord set always on | owner:22 (2026-12-18) "yeah we should enable the extended chord set, …" |
| Plates, Frings ×2 | | Random Mod | owner:7 (2026-12-18) "i like the fork idea. it should also be able to sync to clock and then have clock divs"; named by owner:21 |
| Plates | | Play Mode ADSR, Voices up to 8, Glide, Velocity depth | ADSR: owner:24. No owner quote found for Voices/Glide |
| | | Level jack (tremolo) | owner:27, 28 (2026-12-19) "sure" |
| | | Out > Aux blend + Spread, level matched | owner:61 (2026-12-21) "Log this in architecture and patterns — when there are two separate outs that are different than standard stereo out it should work like this"; Spread on Plates: owner:56, 60 |
| Frings | Rings (6 resonators + 6 "Peace" easter-egg models) | Peace models in the Model list | owner:8 (2026-12-18) "yeah sure that's great." |
| | | Chords strike together, no added spacing | owner:12 (2026-12-18) "i think it should just not block multiple strikes at once. i dont want a programmed distance" |
| | | Clip switch (default On) | owner:11 (2026-12-18) "yea let em clip clipping isnt always bad. that can be controlled right?"; owner:13 (2026-12-18) "yeah add the clip switch" |
| | | Strip steps chords on Sym Chord/Peace | owner:26 (2026-12-19) "yes" |
| | | Tune and knob roles kept as the module | owner:116 (2026-12-22) "I want it to work like the module so don’t change the functionality change the layout" |
| Frings FX | Rings with your sound in | Strum knob (Onset/Clock/Off) [spec: design call]; Peace models left out (they ignore input; `ResonatorConfig.h`:21) | |
| | | Pitch Hold knob | owner:29 (2026-12-19) "Make the a b decision a knob choice — not sure how to word it." |
| Beans, Beans FX | Beads | Two plug-ins; the module becomes the synth when nothing is plugged into its audio inputs [spec] | owner:82 (2026-12-21) "I want to just build the module for maschine" |
| | | No Random Mod | owner:80 (2026-12-21) "Yes remove custom randomness if it already comes with it" |
| | | Frozen sound saves | owner:83 (2026-12-21) "The frozen recording has to save. If I save the project, close it, and open it up, it needs to be there with all the same settings and stuff" |
| | | ADSR on synth tone, Velocity, strip → Wave, Input Gain starts 0 dB not Auto; held grains saved on Beans | **Not confirmed by owner** (spec "Choices to confirm") |
| Clowns | Clouds hardware + Parasites firmware, Resonestor only | No Mode knob; Position held to 13-97 % (ends are silent) | owner:107 (2026-12-22) "Any mode should not give me settings that don’t do anything. … it shouldn’t be there at all"; CC:19-27 |
| Clowns FX | Clouds (4 modes) + Parasites Oliverb, Resonestor | Blend = 4 knobs; Freeze is a knob; 5 ms fade on mode change (CC:44-47) | owner:93 (2026-12-21) "I just want to be rebuilding the module as a plugin…yalll went off and concepted new instruments" |
| | | AutoFreeze, Strip Frz, longer memories (off by default) | owner:94 (2026-12-21) "I actually like those additions — we just need to figure out how to make them work well"; owner:105 (2026-12-22) "You can build all the stuff too" |

## 12. Unknown on the device (`HANDOFF.md`:13-21; `docs/BACKLOG.md` 37, 37a; `INSTALL.md`)

All seven are reported working (2026-12-26) and show every knob page. No answer yet on:

| Question | Affects |
|---|---|
| Do pad notes and the touch strip reach an effect? | Frings FX, Beans FX, Clowns FX |
| Does a frozen sound survive save, close, reopen? | Beans, Beans FX (FX first); Clowns FX saves one too |
| Pad pressure per note or one for all? | all instruments |
| Does knob text redraw when another knob changes it? ("patched", chord names, mode texts) | Plates, Frings, Frings FX, Clowns FX |
| CPU on the Atom; tempo/song position; Macros past page 1; pad 1's note (Note Base default C3); PLAY/STOP cutting Frings tails; Pitch Hold by ear; note-name octave | various |
| Do bend / CC1 / aftertouch arrive via IMidiMapping? (`NoteEffect.h`:11) | all |

# Patterns in use

| Pattern | Follows | Doesn't, and why | Owner |
|---|---|---|---|
| Knob 1 = kind of sound (`STANDARDS.md` §4) | Plates, Frings, Frings FX, Beans, Clowns FX | Beans FX (module has none: Feedback). Clowns (no Mode: Feedback, same slot) | owner:111 "Feedback first (Recommended)" (Beans FX); owner:112 "What rules can we write about knob order so all of our plugins follow a similar ux pattern" → "Yes, for new plug-ins (Recommended)"; extended to Plates and Frings by owner:113 |
| Main knobs in one order (where, size, pitch, density, shape) | Beans, Beans FX, Clowns, Clowns FX | Plates, Frings keep their module's panel order (rule allows) | owner:111 (Beans), owner:112. owner:115 "Proposed is great" was about Plates and Frings |
| Freeze on 7, Dry/Wet on 8 | Beans ×2, Clowns ×2; Frings FX Dry/Wet on 8 | Plates, Frings: neither exists | owner:112 |
| Envelope on page 3, knobs 1-4 | all seven | | owner:112 |
| Patching from page 4: Src, Amt, Shape, Rate, two inputs a page | Plates, Frings, Frings FX; Clowns ×2 keep the four-knob group | Clowns ×2 start on page 3 (Blend) (BACKLOG 93). Beans ×2: the Amt of Wave/Time, Size, Shape and Pitch sits on page 2 (module's knob), so those jacks are 3-knob sets; Dens and Assign keep all four. One jack on its page: FM (Frings ×2), Trig (Clowns ×2) | owner:24, owner:112 |
| A jack per input | all seven | Plates, Frings ×2, Beans ×2: no trigger or pitch (V/OCT) jack, notes do that (Seed and Frz are gate choices, Beans FX has Pitch). Clowns ×2 do have V/Oct and Trig jacks. One shared jack with a "To" knob, as on the module: Assign (Beans ×2), Blend (Clowns ×2) | owner:24 |
| A > B + Spread on last page, level matched | Plates, Frings, Frings FX | Beans, Clowns: true stereo pairs, not two different sounds | owner:60-62: "Yes and also let spread go negative 100 which would flip left right signal"; "Automatic level matching"; owner:81 "Yes, remove the cap" |
| Note source + Note Base | Plates, Frings, Beans ×2, Clowns ×2 | Frings FX has the Note source but no Note Base: it counts from the Note knob (RE:312-314) | owner:25 |
| Key/Fixed | Plates, Frings, Beans; Clowns ×2 as "V/Oct" (BACKLOG 93) | Frings FX (has Note knob), Beans FX (notes don't set pitch; has Pitch jack) | owner:25, owner:115 |
| On/off switches: one tap on knob or screen (web page) | every Off/On list (`site/index.html`:1086 `isSwitch()`; `STANDARDS.md` §6) | | owner:109 "On the freeze/on off controls I want to be able to tap the button or the screen on the website (true for any plugin)" |
| Dimmed when off (web page only; dimming is ours, not his words: `STANDARDS.md` §3b) | all pages: idle jack Amt/Shape/Rate; unused Rnd Div/Rate; Spread at A>B 0/100 %; per-plug-in cases (Plates: Decay and LPG Colour by engine/Drone, the Env knobs in Drone, Out > Aux on 6-Op, Glide outside Mono and Legato; Frings Velocity/Tune cases; Frings FX Strum and Strum Rate at Polyphony 1, Bend always ("only if MIDI arrives"); Beans FX Feedback when frozen; Clowns FX knobs unused in a mode) (`site/index.html`:778-871, 952-992; `site/clowns.js`:76, 92-96) | The device can't dim; only Plates shows "patched"/"off" text | owner:107 "It’s fine if there are disabled ones sometimes that turn on when another setting is set a certain way" |
| No setting that does nothing | rule for all | Clowns lost 5 modes to it | owner:107 |
| Instrument + FX from one source | Frings, Beans, Clowns | Plates (Plaits is a sound source; instrument only) | owner:36 (2026-12-21) "I want rings fx too."; owner:97 "Resonestor (Recommended)" (start modes) |

# Disagreements and doubts

1. **Key/Fixed + Tune on Frings.** `design/params-spec.md` "Key/Fixed" says a fixed note plays "plus Tune, Bend and the FM jack" for Plates and Frings. In code Tune adds only on Plates (PV:371, 433); on Frings it moves the reference string, not the pitch (RE:275-283, 405).
2. **Stale code comments:** `ResonatorConfig.h` still says "OWNER DECISION PENDING" (Peace models) and "OWNER QUESTION 1 … open" (strip chords); both were answered (owner:8, owner:26). `ResonatorParams.h`:56 says "owner decision pending" too.
3. **Same name, different thing** (against knob rule 7): Dry/Wet is a mix on the effects, tone↔grains on Beans, distortion on Clowns; Spread (output pair vs Clouds' stereo spread); Position (Frings vs Clowns); Feedback does "harmonics" in Resonestor. Only Spread and Position are in BACKLOG 93.
4. **Different names, same thing:** V/Oct vs Key/Fixed; In Gain vs Input Gain; "LFO" (Beans) vs "Shape/Shp" (BACKLOG 93). Also Time/Wave and Dens/Density abbreviations.
5. **Upstream DSP, now settled:** Ping ignores note-off except on 6-Op FM [run]; which engines skip the LPG (section 1); Resonestor's voice swap and Freeze (code); ring times: at Density 85 % the sound falls to −75 dB by 30 s, at 86 % it holds at −41 dB [run]; Beans FX dry −2.5 dB (code); strip / knob / AutoFreeze priority (code). Frings FX **Strum at Polyphony 1**: Onset, Clock and Off give bit-identical output on all six models [run]. It still triggers what listens to strums: the ADSR source, Note-phase LFOs and Random Mod on Note. `design/params-spec.md` doesn't say this.
6. **Chiptune on Plates sounds forever at its defaults** (section 1; owner not told, not in `docs/BACKLOG.md`). It is the module's own code: with TRIG patched, Timbre Env is the envelope and 0 % means none. `design/params-spec.md` "Engines that bypass the LPG" leaves Chiptune and Speech out; the page has them (`site/index.html`:727). At a negative Timbre Env only OUT decays, not AUX (`chiptune_engine.cc`:112-122).
7. **Speech on Plates is almost silent at its defaults** (section 1; same status). On the word banks the word's volume is the accent, which follows LEVEL (`speech_engine.cc`:135, `voice.cc`:160-162), and Ping sends LEVEL only a 2 ms pulse when Velocity is above 0 % (PV:450-451; `PVoiceConfig.h`:41). Both 6 and 7 bear on "No setting that does nothing" (`STANDARDS.md` §3b).
8. **Not checked:** web-page behaviour was read, not run; the figures marked [spec] for Dirty Tape; "Works on Maschine+" is the owner's report, not a test of any behaviour above.

# Checked by a second agent, 2026-12-27

Every row was checked against the code, the tables and `design/owner.md`. All 45 knob pages (349 knobs) were recomputed from `displayOrder` with a script: no differences. Every owner quote is verbatim. **[run]** used the engines built from the pinned upstream code.

**Wrong, corrected**
- Section 1: Ping ignoring note-off isn't true of 6-Op FM; Chiptune and Speech were missing from the engines that skip the LPG; the voice-stealing order lacked "same pitch" and "silent" first; a note into Frings FX changes only the pitch at the default Polyphony 1.
- Section 2: picking Velocity on a jack does **not** stop its default job; only strip, bend and pressure do.
- Section 3: Strip Frz picks a spot only in Granular, Stretch and Loop.
- Section 7: Beans' and Beans FX's jacks were not in page order; Beans' Amt adds randomness on both sides when nothing is patched; AutoFreeze isn't only bars.
- Section 8: not every random sequence is new on each load (Clowns' module dice restart from one seed); Clowns has no grains.
- Section 11: the Peace quote is owner:8, not 13; the strip-chords "yes" is owner:26. The module becomes a synth with nothing plugged in, not on silent input.
- Section 12: knob text that depends on another knob also affects both Frings FX and Clowns FX; Clowns has no such text (its mode is fixed).
- Patterns: Frings FX has no Note Base; Clowns does have V/Oct and Trig jacks; "Proposed is great" was about Plates and Frings only; Freeze 7 / Dry/Wet 8 is owner:112.

**Added:** upstream evidence for the old [spec] items, the Random Mod row and its quote, the clip-switch quote, doubts 6 and 7 (Chiptune never stops, Speech is a click; found by running, not known before).

**Still unverified:** everything in section 12 (needs the Maschine+), Dirty Tape's dry level, and the page's behaviour in a browser.
