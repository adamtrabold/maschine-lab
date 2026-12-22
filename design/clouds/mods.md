# Clouds: popular mods

Research, 2026-12-21. Findings and options only; nothing here is a design decision.

**How sure each line is.** *Code* means I read it in the source. *Claimed* means a manual, shop or forum says so. *Unknown* means I couldn't establish it. I read the code but didn't build, run or listen to any of it.

## Short version

- **Three alternative firmwares matter.** Parasites adds a big reverb and a playable resonator and reworks the original modes. Beat-Repeat adds clocked slicing. SuperParasites puts both in one, with eight modes.
- **One mode makes its own sound.** Parasites' Resonestor fires a burst of noise into tuned strings on each trigger, with nothing plugged in. That bears on the owner's question, "Does it come with a sound source?"
- **The hardware clones mostly agree on one fix:** give dry/wet, spread, feedback and reverb a knob each, instead of one shared Blend knob.
- **Licences are good news.** The firmware code is MIT, like our Mutable code. One Beat-Repeat file has no licence header. Several VCV Rack ports are GPL or closed, so take code from the firmware repos, not from the ports.
- **None of the firmwares can be compiled next to stock Clouds as they are.** They're edited copies that reuse the same names. Two ports show that renaming solves it.
- **Evidence for "most liked" is thin.** It's a few shop articles, a few forum posts and what ports chose to copy. No survey or download count.

## Comparison

All run at 32 kHz with the same memory as stock (118,784 + 65,408 bytes), so **no mod gives a longer memory**. *(Code: each repo's `clouds.cc:51-52, 115`; `supercell.cc:53-54, 124`.)*

| | Modes | Main additions | Runs on | Relation to stock code |
|---|---|---|---|---|
| **Stock** | 4 | n/a | Clouds, most clones | Our vendored `dsp/` matches upstream today |
| **Parasites** | 6 | Oliverb (reverb), Resonestor (resonator), reverse, clocked delay and stretch, new grain shapes | Clouds, uBurst, Monsoon | Edits 10 existing sound files, adds 3 |
| **Beat-Repeat** | 5 | Clocked slicer, Spectral Clouds filter. **Removes** stock Spectral | Clouds, uBurst, Monsoon | Light edits, adds a slicer and replaces the spectral files |
| **SuperParasites** | 8 | Both of the above, and keeps stock Spectral | Supercell, Microcell and relatives | Built from Parasites, with Beat-Repeat merged in |

Size of the sound code, in source lines: stock 4,276; Beat-Repeat 4,619; Parasites 5,339; SuperParasites 6,365. Compiled size and CPU cost are unknown.

## Parasites (Matthias Puech)

Source: [repo](https://github.com/mqtthiqs/parasites) at `32fa66f5acce1bff2f0a7bdd041e29bad3222557`, and its [manual](https://mqtthiqs.github.io/parasites/clouds.html). Paths are inside `clouds/`.

### Oliverb: the module becomes a reverb

*(Code: `dsp/granular_processor.cc:162-229`, `dsp/fx/oliverb.h`.)*

| Control | Does |
|---|---|
| Position | Gap before the reverb starts; follows a clock on Trig |
| Size | Room size |
| Density | Length of the tail; near the top it feeds itself |
| Pitch | Shifts the tail on every pass, for a shimmer effect |
| Texture | Darker to the left, thinner to the right |
| Freeze | Stops new input and holds the tail |
| Blend 1 to 4 | Mix, diffusion, movement speed, movement depth |

### Resonestor: a two-voice resonator that can play itself

*(Code: `dsp/granular_processor.cc:231-272`, `dsp/resonestor.h`.)*

- Each trigger swaps to the other voice and fires a noise burst (`resonestor.h:144-147, 173-203`). Incoming audio also excites it.
- Each voice has four tuned parts. **Size picks the chord** from a table (`resonestor.h:42-59`), Pitch and V/OCT set the root, Density sets the ring time, Texture filters, and Position shapes the burst.
- Blend becomes distortion, stereo, harmonics and scatter. There is no dry/wet in this mode (`granular_processor.cc:407`).
- With the stereo control fully down, one voice goes left and the other right (`resonestor.h:255-283`). **That may touch the owner's "two different outputs" rule,** which the jam found didn't apply to stock Clouds.
- The manual gives 220 Hz as the centre pitch; the code's base is 261.6 Hz (`resonestor.h:116`). Unresolved.

### Changes to the original modes

| Change | Where |
|---|---|
| Shortest grain is half as long: about 16 ms instead of 32 ms. Longest is unchanged at about 512 ms | `resources/lookup_tables.py`, grain size table |
| Lopsided grain shapes, for plucked or reversed-sounding grains | `dsp/grain.h:42-43` |
| Reverse, by holding Freeze | `ui.cc:275-277`, `dsp/grain.h:87` |
| Delay and Stretch lock to a clock, with Position choosing one of 16 divisions or multiples | `dsp/looping_sample_player.h:47-54` |
| Delay time responds ten times faster | `dsp/looping_sample_player.h:117` |
| Spread works in Delay and Stretch, swapping or crossing the sides. In stock it does nothing there | `dsp/looping_sample_player.h:112`, `dsp/wsola_sample_player.h` |
| Feedback comes in earlier on the knob | `dsp/granular_processor.cc:327` |
| **Freeze no longer adds extra reverb** | `dsp/granular_processor.cc:423-429` |
| Reverb sits after the mix, so it also affects the dry sound | `dsp/granular_processor.cc:407-432` |

**What it costs.** At the 16-bit qualities the most grains at once drops from 40 to 32 in mono, and from 32 to 26 in stereo (stock `dsp/granular_processor.cc:443`; the same calculation in Parasites). The author's changelog puts that down to memory. Stretch loses its stock trigger gesture, where a hit jumps to the oldest sound and travels back. Moving into or out of either new mode wipes the memory (`dsp/granular_processor.cc:523-541`).

## Beat-Repeat (Julius Kammerl)

Source: [repo](https://github.com/jkammerl/eurorack) at `3dae7807f928304247005ad6ccd9b206a08129c5` (v0.42), and its [manual](https://www.kammerl.de/audio/clouds/).

**Beat-Repeat mode** cuts the incoming sound into slices between clock ticks and repeats them. *(Code: `dsp/kammerl_player.h`; controls in `cv_scaler.cc:153-186`.)*

| Control | Does |
|---|---|
| Trig | The clock. Without one it has nothing to slice by |
| Freeze | Processes every slice. **Recording continues**, unlike stock (`dsp/granular_processor.cc:83`) |
| Position, Size | Loop start and length, snapping to musical fractions. The right half of Size plays back and forth |
| Pitch | Playback speed, from stopped to original |
| Density | Shrinks the loop as it repeats, like a bouncing ball |
| Texture | Steps through the last eight slices, or picks at random. Its CV input picks one directly |
| Blend 1 to 4 | Chance of a repeat, clock division, pitch style (including reverse and scratch), feedback |

- It's always fully wet and skips the reverb (`dsp/granular_processor.cc:300-302, 312`).
- Our short memory limits it. My arithmetic: eight slices need eight clock ticks of memory, so at best quality (about 1 s) and 120 BPM that's sixteenth notes.

**Spectral Clouds** splits the sound into bands (4 to 128, per the manual), and each trigger gives them new random levels. It **replaces** stock Spectral, so that mode is lost here.

## SuperParasites (Patrick Dowling)

Source: [repo](https://github.com/patrickdowling/superparasites) at `2e9ed7c8c860121baa287ccecfa0de4f4000dd7d`.

Its value is having all eight modes without reloading firmware. The README says it won't run on original Clouds hardware.

Three things I found by reading and haven't tested:

- **Beat-Repeat's slice stepping may follow the wrong input.** The Texture knob is read without the offset every other knob gets, which seems to land on the Size CV (`supercell/cv_scaler.cc:192`; compare line 130).
- **Stock Spectral in mono may have a faulty right side.** The step copying left to right is missing (`supercell/dsp/granular_processor.cc:148-162`).
- It drops Parasites' earlier-arriving feedback curve.

If we want both sets of modes, the two original repos look like the safer source.

## Hardware

| | Width | Changes to the panel | Source |
|---|---|---|---|
| **uBurst** | 8HP | Smaller; same functions | [After Later](https://afterlateraudio.com/blogs/news/understanding-clouds-and-its-derivatives) (a shop) |
| **Monsoon** | 12HP | Four sliders; a knob and CV for each Blend setting | [Repo](https://github.com/jakplugg/monsoon) `c6365a9b03c40f35776ee8d55dc54d1de9f667c4` |
| **Supercell** | 34HP | As above, plus CV depth knobs, VCAs, input and output mutes, meters, a manual trigger button and a built-in random source | [Synthtopia](https://www.synthtopia.com/content/2019/03/07/supercell-takes-mutable-instruments-clouds-to-the-next-level/) |
| **Microcell, Storm, nanoCell** | 14HP | Supercell without the CV depth knobs | After Later |
| **Typhoon** | 16HP | Monsoon's sliders with Microcell's features | After Later |

- Monsoon's Parasites build has the same sound code as the original once comments are ignored ([fork](https://github.com/boourns/eurorack), branch `parasites`, `48f833ad8ff74662e0a803d9a4583b4b30bd33ec`). The difference is the controls.
- One reader called Supercell a breakout of features already in the firmware; another disagreed.

**Beads** is Mutable's own successor, not a mod, but its designer's [notes](https://www.sequencer.de/synthesizer/goto/post?id=2140040) are the best list of what she wanted fixed.

## Software ports

| Port | Clouds content | Licence |
|---|---|---|
| [Audible Instruments](https://github.com/VCVRack/AudibleInstruments) `a1cd335` | Stock | GPL-3.0 or later |
| [Sanguine Mutants](https://github.com/Bloodbat/SanguineMutants) `580532a` | Nebulae (stock), Etesia (Parasites), Fluctus (Beat-Repeat) | GPL-3.0 or later; panel art non-commercial |
| [Arable / Parable](https://github.com/adbrant/ArableInstruments) `5710997` | Joni (stock), Neil (Parasites) | BSD-3 in the repo. Cardinal lists its Parable copy as GPL |
| [Southpole](https://github.com/gbrandt1/southpole-vcvrack) `197918a` | Smoke, and a Parasites version | MIT text in the repo, BSD-3 in the VCV library: a conflict |
| Grayscale Supercell for VCV | Supercell | Proprietary, per the VCV library |
| [mi-UGens](https://github.com/v7b1/mi-UGens) `10f6824` | Stock, for SuperCollider | GPL-3.0 text at the top level |
| [vb.mi-dev](https://github.com/v7b1/vb.mi-dev) `cd3a5c9` | Stock, for Max | MIT |

- Etesia, Nebulae and Neil convert to and from 32 kHz. mi-UGens passes the host's rate in instead (`MiClouds.cpp:128`).
- Aepelzen's "Parasites" plug-in covers Tides and Warps, not Clouds.

## What people like, and how strong the evidence is

| Finding | Evidence | Strength |
|---|---|---|
| Parasites is the most preferred firmware | After Later says most people prefer it | One shop's claim, but six years of clones and ports support it |
| Oliverb | One [KVR poster](https://www.kvraudio.com/forum/viewtopic.php?p=6566339) praises its range, and dislikes reaching settings through the shared knob | One person |
| Resonestor | One [VCV user](https://community.vcvrack.com/t/aepelzens-parasites-v2-0/20733) singles it out in Neil | One person |
| Beat-Repeat | One long-time user calls it fun in a [VCV thread](https://community.vcvrack.com/t/kammerl/1254); a [seller of the clones](https://modulargrid.net/e/forum/posts/index/11158) says it rewards patience | Two people, one with an interest |
| Separate Blend knobs | Monsoon, Supercell, Typhoon and Joni all add them | Strongest signal here: independent makers made the same change |

**My impression only:** Oliverb and separate Blend controls are the best loved, then Beat-Repeat, then Resonestor.

## Complaints about stock Clouds, and who addresses them

| Complaint | Raised by | Addressed by |
|---|---|---|
| Four settings behind one Blend knob, sharing one CV | After Later; the KVR poster | Monsoon, Supercell, Typhoon, several ports |
| Hidden modes and menu-diving | [Perfect Circuit](https://www.perfectcircuit.com/signal/mutable-clouds-retrospective), which says it frustrated the designer | Beads. The firmwares **add** modes, so they make it worse |
| No rhythmic or clocked features | The designer | Beat-Repeat; Parasites' clocked delay |
| Density and grain size affect each other | The designer | Beads |
| No built-in randomness for grains | The designer | Beads; Supercell's random source |
| Must switch between mono and stereo by hand | The designer | Beads |
| About one second of memory at best quality | Perfect Circuit reports it as a limit | None of the firmwares |

One complaint about the mods: After Later and Perfect Circuit both report a small loss of sound quality in Parasites. The lower grain count could be part of it; I haven't shown that.

## Licences

| Code | What the files say | Flag |
|---|---|---|
| Parasites, `clouds/` | MIT header on every C++ file | None |
| Beat-Repeat, `clouds/` | MIT header on every C++ file but one | **`dsp/kammerl_player.cc` (46 lines) has no header.** Its `.h` has one, the README says MIT for this code, and the manual links a notice I didn't open |
| SuperParasites, `supercell/` | MIT headers, three exceptions | The same file, plus `drivers/dac.cc` and `drivers/dac.h`, which we wouldn't need |
| Monsoon hardware repo | No licence found | Don't copy its drawings or panel |
| VCV ports | See the table above | Don't copy from the GPL or proprietary ones into an MIT repo |

- MIT asks us to keep the copyright notices, including Kammerl's, Puech's and Dowling's where present.
- Mutable's README (in the Beat-Repeat copy) asks that "Mutable Instruments" not be used on derivative works, and advises against reusing the module's name.
- This is a reading of the files, not legal advice.

## Could it sit beside our untouched upstream copy?

**Not as it is.** Each fork uses the same internal names (`namespace clouds`), so two copies in one plug-in would collide.

- **Whole fork, renamed.** Sanguine renamed its copies `etesia` and `fluctus`; Cardinal renames at build time (`plugins/Makefile:972, 2699`). It works, but doubles the engine.
- **Only the new parts.** Oliverb and Resonestor are self-contained files. They need Parasites' extended `fx_engine.h`, and Oliverb also needs one small lookup table. The slicer needs eight extra settings and works from a table stock already has.
- Oliverb reuses the 32 KB reverb memory. Resonestor takes 64 KB of the recording memory.

## What this offers the jam

Options, not recommendations.

1. **Separate Mix, Scatter, Feedback and Reverb.** The jam already splits Blend; the clones are strong support for it.
2. **Resonestor as the sound source.** It would answer the owner's question with something from the Clouds family, and it may be an alternative to "Its own rain". It needs triggers, so it depends on the MIDI device test or a clock.
3. **Beat-Repeat beside Tide.** Both put holding in time with the song. "Chance of a repeat" could be another answer to "who shuts the door?"
4. **Slice picking beside Contact sheet.** Choosing one of the last eight slices is close to pads as moments in time, and it's proven on hardware. It has eight slots, not sixteen.
5. **Freeze without the extra reverb.** Parasites removed the behaviour the jam worries will swell on a fast tide. That's a precedent if listening confirms the problem.
6. **Clocked Delay and Stretch.** Position as 16 musical divisions suits a Maschine player, but Stretch would lose its trigger gesture.
7. **Reverse and lopsided grains.** Small additions to Granular with a clear sound.
8. **Oliverb as an extra mode or a separate effect.** It has little to do with catching a moment, so it could also be its own module.
9. **Stock only for now.** Every added mode gives the knobs more meanings, which is the jam's hardest problem (job 4).

## Not verified

- Sound, CPU cost and compiled size of every mod.
- ModWiggler, the main forum for these modules: my searches returned no threads from it. Reddit appeared only through a mirror site, which I didn't use.
- Supercell's manual, and the source repos for uBurst and Typhoon, which I didn't find.
- The three possible SuperParasites faults above.
- Web pages were read through a summarising tool, so forum and shop points are second-hand paraphrase.

## Second check: does Resonestor really make its own sound?

Checked separately by reading the code (not run, not heard). Yes: a trigger starts a burst timer (`dsp/resonestor.h`, "initiate burst if trigger"), and the burst is the code's own random noise (`Random::GetFloat()`, "burst noise generation") sent into the tuned strings. It doesn't use the audio input, so exact digital silence shouldn't stop it. How it sounds, and its level and CPU, are still unknown.

**Then run, with the owner's yes (2026-12-21).** Input exact digital silence. Without triggers: exact silence out for 16 s. With triggers: sound at about -25 dBFS RMS, peak 0.49, no build-up. The first four notes' partials match a 261.6 Hz base (C4, not the manual's 220 Hz) and follow the pitch setting. Best quality, one group of settings, levels and pitch only. Code: `notes/resonestor-test.cc`. CPU not measured.
