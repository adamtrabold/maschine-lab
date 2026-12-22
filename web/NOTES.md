# Playable page — builder notes (web build, 2026-12-18)

**Renamed 2026-12-21** (owner: "Change names of. plaits to plates, and rings to frings", "Frings FX"): Plaits → **Plates**, Rings → **Frings**, Rings FX → **Frings FX** on the page, its tabs (`#plates`, `#frings`, `#frings-fx`; the older `#rings`, `#rings-fx` still work) and in the tables (`LAB_PARAM_TABLES.plates`, …). Entries below written before then use the old names for the same plug-ins.

Names: the owner renamed the plug-ins ("lets name these rings and plaits direclty instead of these new names"): P-Voice → **Plaits**, R-Res → **Rings**, R-Res FX → **Rings FX**, everywhere on the page and below. Old links (`#p-voice`, `#r-res`, `#r-res-fx`) still open the right tab. The header's "Waiting on you: Real names for the three" is removed (answered).

Velocity on the Peace models at Vel Target Strike: the engine skips the Strike click there (plug-in review 2, finding 3), so the page shows Velocity as "no effect", dimmed, with the reason in the knob details; the Strike line in the wiring diagram reads "off on Peace models".

The visual model page now plays sound: the Plaits / Rings / Rings FX engines, compiled from the
same source as the Maschine+ plug-ins, run in an AudioWorklet. `site/` is a full drop-in
replacement for `/home/claude/maschine-lab/site/` (static files, relative paths, nothing to build
on the host). Not committed or pushed.

## What's in `site/`

| File | What |
|---|---|
| `index.html` | the page: the new playable panel ("deck") at the top, the existing diagrams below, now driven by what you play |
| `engine-worklet.js` | AudioWorklet: loads `mi.wasm`, splits blocks at event times, transport, drum loop, stats |
| `mi.wasm` | 319 KB: Plaits, Rings, Marbles' lag processor, stmlib (unmodified upstream), SpeexDSP resampler, the plug-ins' engine code, the C ABI glue |
| `fonts/` | unchanged |
| `LICENSES.txt` | third-party licenses for what's in `mi.wasm` (linked from the footer) |
| `NOTES.md` | the original site notes plus a pointer here |

GitHub Pages serves `.wasm` as `application/wasm`; the page fetches it and hands the bytes to the
worklet, which compiles it with `new WebAssembly.Module` (no streaming compile needed, no
SharedArrayBuffer, no COOP/COEP).

## How it's built (`build.sh`)

> **Historical (2026-12-18), kept as written.** The snapshot, `tools/snapshot.sh` and the
> `/home/claude/mplus` paths below are gone: since 2026-12-21 `build.sh` reads the engine code
> straight from `plugins/` (list in `sources.sh`). Current build: `web/README.md`; this file's
> "2026-12-21" sections.

- Toolchain: **zig 0.17.1** (`python3 -m ziglang`), `-target wasm32-wasi -mexec-model=reactor`,
  libc++ and wasi-libc linked in, `--gc-sections`, stripped. emsdk not used. The module imports
  four WASI functions; the worklet stubs them (`clock_time_get` only seeds Wander).
- Flags as the plug-ins' upstream build: `-DTEST -O2 -fno-fast-math`, C++17. wasm has no FMA and
  no x87, so float arithmetic follows the source as on x86-64-v2.
- Sources:
  - upstream: `/home/claude/mplus/build/third_party/{eurorack,speexdsp}`, read-only, unmodified
    (resample.c without `USE_SSE`: no SIMD in this build).
  - plug-in engine code: **a snapshot** in `snapshot/` (`tools/snapshot.sh`; taken
    2026-12-18 21:40:58 UTC, after the rename and review 2 (changes since the 21:22 snapshot were
    comments and names only; the web glue's FX reset now also resets the dry-delay position, as
    the plug-in's `resetDsp()` does), sha256 of every file in `snapshot/SHA256SUMS`). This is the version
    with the review's zero-init fix, Clip (spec v1.2) and the owner's chord decision (no 10 ms
    lockout, each simultaneous note gets its own strike, `RESONATOR_CHORD_SPACING` 0). If the
    plug-in tree changes again: `tools/snapshot.sh && ./build.sh && python3 tools/fidelity.py`.
- Compiled unchanged from the snapshot: `PVoiceEngine.cpp/.h`, `PVoiceConfig.h`,
  `VoiceAllocator.h`, `Wander.h`, `RateAdapter.h` (the same SpeexDSP quality-5 converter between
  48 kHz and the context's rate, bypassed at 48 kHz), `ResonatorConfig.h`.

### Where the web build differs from the plug-ins (all of it)

1. **`src/web_glue.cpp`** — replaces the VST3 classes (`PVoicePlugin.cpp`, `ResonatorPlugin.cpp`):
   roles set from plain knob values once per render call, transport once per call before its
   notes, notes applied at their sample offset (the worklet splits the block, as the plug-ins
   do), Rings FX Mix with the dry signal delayed by the adapter latency — **copied** from
   `ResonatorPlugin.cpp render()` because it lives in the VST3 class there. Every allocation is
   zero-filled (`operator new` → `calloc`), so no engine state ever starts from leftovers.
2. **`src/web_pvoice.cpp`** = `PVoiceEngine.cpp` compiled in one TU with one added function,
   `webFlushDenormals`: after every 12-sample DSP block, Plaits' Modal engine's excitation filter
   and 24 mode-filter states are set to 0 when they're below `FLT_MIN` (exactly what the
   plug-ins' FTZ/DAZ would store). Why: wasm has no flush-to-zero; on x86 one ringing Modal
   voice cost 11–15 % of a core in its tail, 1.8 % with this. Output identical to native (table).
3. **`gen/ResonatorEngine.{h,cpp}`** — generated by `tools/make_gen.py` from the snapshot; exact
   diff in `gen/ResonatorEngine.diff`:
   - read-only accessors for the page (strum count, which voice each strum went to, MIDI seen);
   - a **denormal guard**: ±1e-20 at Nyquist added to the resonator input each block (−400 dB re
     full scale). Rings has too many stateful parts (strings, delay lines, reverb) to flush one
     by one; without it Rings Modal ran at 16–25 % of a core, with it 2–5 %. Measured effect:
     ≤ 1.4e-21 absolute (only visible where the plug-in's output is exactly 0).
   - `#define private public` around the includes, to read `rings::Part::active_voice_` without
     editing upstream (access only; no layout change).
4. **Clip** (spec v1.2): no fork needed any more — the snapshot's plug-in engine has it
   (`kRoleClip`, default On). On the page it's on page 3 of Rings and Rings FX.
5. Wander's random seed comes from `Date.now()` instead of `CLOCK_MONOTONIC` (WASI stub).

## The panel ("deck") — a functional stand-in, not a replica

Per the coordinator's constraint: it mirrors the **arrangement** of the unit (two display windows
side by side, each with 4 parameter names and values for the current page and "page n / m"; 8
knobs directly beneath in the same order; page ◀ ▶; a 4×4 pad grid; pitch bend and touch strips;
transport + tempo; plug-in selector). It uses this page's own system — palette, Inter, ruled
lines, the ink "window" is our own drawing. No NI graphics, logos, legends or styling.

- Phone (390): selector + Sound on, window 1 + its 4 knobs, window 2 + its 4 knobs, page /
  transport row, pads (thumb area), then strips, octave, velocity. Desktop (1440): windows side by
  side, then strips/options left, pads right. No horizontal scroll at 390 (checked).
- The label column ("Play it" slips) moved after the deck on all widths so the deck comes first on
  phones.
- Knobs: drag up/down on a knob or on its value in the window; tap selects it for the details
  panel below. The old page tabs, fallback switch, engine line and details stay under the deck.
- **Velocity on touch** (builder's pick, shown on screen): *tap height* — the top of a pad = 127,
  the bottom ≈ 19 — default; or *fixed* with a slider. Touch has no velocity and iPhones since the
  11 report no force, so position was the clearest.
- **Pressure on touch**: hold a pad and slide up (70 px = full); sent as per-note (poly) pressure
  for that pad; a grey fill rises in the pad. The wiring diagram's Pressure slider sends channel
  pressure (both paths exist in the plug-ins, ?2).
- Pitch bend strip springs back to centre; touch strip holds its value (double-tap resets).
- Octave − / + (C3–D♯4 by default, pad 1 = bottom-left = lowest, chromatic).
- **Computer keyboard** (`event.code`, so physical positions on any layout):
  `1 2 3 4` / `Q W E R` / `A S D F` / `Z X C V` = the pads, top row to bottom row (Z = pad 1);
  letters shown on the pads; held keys light the pad; chords work; auto-repeat ignored.
  Velocity = the fixed-velocity slider, **Shift** = accent (127). **Hold G** = pressure ramps up
  on held notes (falls when released). **− / =** octave, **[ / ]** page, **Space** play/stop
  (not when a button, link, tab or input has focus). Keys are ignored while a text field has
  focus, and with Ctrl/Cmd/Alt held. The legend sits under the pads (hidden on touch devices).
- **Web MIDI** (Chrome/Edge/Firefox desktop; Safari has none): asked for when you tap Sound on.
  Note on/off with real velocity, poly aftertouch → poly pressure, channel pressure, pitch bend,
  CC1 → touch strip, CC120/123 → all off. Pads light for incoming notes in range.
- **Phones: voices capped at 4** for Plaits (`pointer: coarse`): the Voices knob still shows 6/8;
  the status line says "phone cap: playing 4 voices · lift". Builder's call for glitch safety.
- **Status line**: rate, engine load (time spent in the worklet's `process()` ÷ the audio time it
  produced, over 250 ms; `Date.now()` because Chrome's worklet has no `performance`, so it is
  coarse below ~1 %), output peak, MIDI devices.

### Sound on / iOS
2026-12-22 (owner: "I’m tired of the sound button just remove it and have sound always on"): the Sound button and the first-visit dialog are gone; sound is always on and starts with the first tap or key anywhere on the page (browsers only start audio from one). The notes below are history.
Audio starts only from the **Sound on** tap (AudioContext created and resumed in the tap
handler). One line under it: "no sound on iPhone? flip the silent switch". Tapping again
suspends/resumes.

### Rings FX input
Three sources under the windows when Rings FX is selected:
- **Drum loop** (default): synthesised in the worklet (kick, snare, hats, one bar of 16ths), locked
  to the page tempo, plays while the transport runs; choosing it starts the transport.
- **Plaits**: pads play Plaits (with its own knobs, as set on the Plaits tab) into Rings FX.
- **Microphone**: `getUserMedia` with echo cancellation / noise suppression / AGC off. Use
  headphones.
- Pads in Drum loop / Microphone send MIDI notes to Rings FX (V/OCT + STRUM patched, as the
  plug-in). After the first note onset strums stay off, as on the plug-in, until "reset" (link in
  the source line) — that calls the engine's reset.

### Rings FX source "Samples" (owner: "i want a way to select a sample from the maschine too")
- **Open folder** (`<input webkitdirectory>`: a Maschine+ SD card or library folder from a card
  reader; desktop browsers), **Pick files** (`<input type=file multiple accept="audio/*">`: the
  iPhone Files app), or **drop** folders/files onto the panel (walks dropped folders).
- Lists .wav .wave .aif .aiff .aifc .mp3 .m4a .flac; everything else is skipped and counted
  ("2 other files skipped"). Files the browser can't decode are struck through ("can't decode").
  Folder menu (with counts, plus "All files"), a name filter, up to 300 rows shown (filter for more).
- **Kit mapping**: the first 16 files of the chosen folder (natural sort) go to pads 1–16 (pad 1 =
  bottom-left), like loading a kit; choosing another folder re-maps. Tap a file = preview (dry,
  straight out) and pick it; then tap a pad to put it there. The selected pad's row has a **Loop**
  switch and Clear.
- **Playing**: a pad plays its sample (one-shot, restarts on a new hit; level = velocity, linear).
  With Loop on, a tap starts the loop and the next tap stops it (lit while looping). Keys and MIDI
  notes in the pad range play the pads the same way.
- **Into Rings FX** as audio, like the plug-in inserted on a Sound: pads send **no notes** to the
  effect, so it strums from its onset detector (whether the unit passes pad notes to an insert is
  unknown, ?3 — the plug-in works either way). Builder's reading of "match the plug-in".
- **Decoding**: `decodeAudioData` on the page's AudioContext, which resamples to the context
  rate; the engine's own resampler then takes it to 48 kHz, as with host audio. Decoded lazily
  (the 16 pad samples are preloaded; others on preview). **Memory cap: 120 s of decoded audio in
  total, each sample cut at 20 s** (≈ 40 MB stereo at 44.1 kHz); least-recently-used samples not
  on a pad are dropped first and decoded again when needed. Shown in the info line.
- **Nothing is uploaded**: files are read in the browser only (said in the info line).
- Phone: the browser sits between the source choice and the pads; the list is ≤ 28 % of the
  screen and can be hidden ("Hide list").
- Checked (Playwright, a test folder of 21 WAVs + 2 other files, 390 and 1440): 21 found / 2
  skipped, pads 1–16 = files 01–16, a pad hit produced onset strums in Rings FX, reassigning
  from a filtered list, Loop start/stop, switching folder re-maps; no console errors; no
  horizontal scroll. Not tried: a real Maschine+ card, iPhone Files app.

### Transport / Wander
Play/Stop + tempo (60–180) on the deck, mirrored by the Wander section's own transport/tempo
controls (they now drive the same transport). The worklet passes tempo, playing, song position
(quarter notes from 0 at Play, frozen when stopped) and 4/4 to `WanderClock`, exactly the
`Transport` the plug-ins build from VST3's ProcessContext. Stopped = tempo but no movement of the
position, so Wander runs on its own phase at the tempo (the plug-in's fallback).

### Diagrams follow the playing (coordinator's request; mechanism = builder's call)
All playing goes through one path (`noteOn/noteOff/notePress/perfChanged`), which also updates:
- **Wiring** (`#play`): note, velocity, pressure, bend and strip values and the traced lines move
  live; its own pad and sliders now play/drive the engine too.
- **Mode** (Plaits): a live playhead runs while a pad is held and after release (same time axis
  as "Play a note", which now also plays a real note). The lamp follows.
- **Voices** (Plaits): each note lands on the voice the **engine** chose (the worklet reports
  `findVoice` after the note-on); the diagram's own simulation fills in only when sound is off.
  Its keys play real notes.
- **Strum** (Rings): each strum is drawn on the resonator the engine actually strummed (Rings'
  `active_voice_`, reported per strum, also for chords); "(from the engine)" in the log line.
- **Effect chain** (Rings FX): a live line under the onset figure: "Last strum: voice n of m · from
  a hit in the audio / from a note". The animated figure itself is still the drawn example.
- **Wander plot**: uses the real transport (play/stop, tempo, start time). The plotted curve is
  still the page's own illustration, not the engine's random values (not exposed).
- Phone: diagrams are directly under the deck; a "Diagrams below follow what you play: wiring ·
  modes · wander" link row at the bottom of the deck jumps to them.

## Checks (2026-12-18)

### Fidelity: headless Chromium (OfflineAudioContext + the page's worklet + mi.wasm) vs the native plug-ins (vst3render, 128-frame blocks)
`python3 tools/fidelity.py` (serves nothing itself: needs `python3 -m http.server 8766` in this
folder). Native binaries: `native/` (copied with the snapshot). Max diff is absolute (full scale
= 1.0).

| case | rate | peak native / web dBFS | max abs diff | max diff re peak | error RMS re signal | identical samples |
|---|---|---|---|---|---|---|
| P Ping VA VCF | 48 k | -27.9 / -27.9 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Ping 6-Op FM 1 | 48 k | -25.6 / -25.6 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Ping Chords | 48 k | -21.5 / -21.5 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Ping Modal | 48 k | -18.1 / -18.1 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Ping Kick | 48 k | -21.8 / -21.8 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Gate VA | 48 k | -23.7 / -23.7 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Gate Chords | 48 k | -21.5 / -21.5 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Drone Modal | 48 k | -18.1 / -18.1 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Drone VA | 48 k | -22.9 / -22.9 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Ping 2-Op FM, 4 voices, chord | 48 k | -14.5 / -14.5 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Wander 0 (Free 20 Hz, Steps 100%) | 48 k | -24.6 / -24.6 | 0 | −∞ dB | −∞ dB | 100.0 % |
| P Ping VA @44.1k | 44.1 k | -24.6 / -24.6 | 7.5e-09 | -137.9 dB | -146.1 dB | 65.8 % |
| R Modal | 48 k | -1.5 / -1.5 | 0 | −∞ dB | −∞ dB | 100.0 % |
| R String | 48 k | -3.2 / -3.2 | 0 | −∞ dB | −∞ dB | 100.0 % |
| R FM Voice | 48 k | -2.9 / -2.9 | 0 | −∞ dB | −∞ dB | 100.0 % |
| R Sym Chord | 48 k | -9.4 / -9.4 | 0 | −∞ dB | −∞ dB | 100.0 % |
| R Peace Frmt | 48 k | -4.2 / -4.2 | 1.2e-21 | -414.3 dB | -444.6 dB | 100.0 % |
| R Modal @44.1k | 44.1 k | -1.4 / -1.4 | 1.2e-07 | -137.1 dB | -145.9 dB | 69.6 % |
| R Modal, 3-note chord at once | 48 k | -1.6 / -1.6 | 0 | −∞ dB | −∞ dB | 100.0 % |
| FX Modal, noise-burst input | 48 k | -4.9 / -4.9 | 1.4e-21 | -412.0 dB | -423.9 dB | 95.0 % |
| FX String, noise-burst input | 48 k | -20.2 / -20.2 | 2.6e-23 | -431.4 dB | -445.3 dB | 95.0 % |

Why the differences:
- **48 kHz: bit-identical** except where the Rings denormal guard shows (≤ 1.4e-21, i.e. where the
  plug-in outputs exactly 0 between noise bursts; "100 %" on Peace is rounding of 99.99x %).
- **44.1 kHz: −137 dB re peak** (max 1.2e-7). The DSP is identical; the SpeexDSP resampler is
  compiled without SSE here (wasm, scalar loop), so its filter sums round in a different order.
- Wander > 0 isn't compared sample by sample: each instance seeds its own random sequence (both
  native and web). Wander 0 with the other Wander knobs moved is bit-identical, as required.

The Node harness (`tools/render.js`, same `engine-worklet.js` code path) gives the same numbers.

### Load (V8 in Node, Xeon 2.3 GHz, 48 kHz, `tools`-style bench; browsers similar)
Plaits held notes (Gate): 2-Op FM 4 voices 3.1 % / 8 voices 5.6 %; Chords 4.7 / 9.4 %; Modal
2.0 / 3.8 %; 6-Op 1.7 / 2.9 %. Rings Modal poly 4 3.2 %, Str+Verb poly 4 4.4 %. Rings FX + drum
loop 1.8 %; FX fed by 4 Plaits voices 3.9 %. 4 voices at 44.1 kHz (resampler on) 4.2 %. About
3× the native plug-ins. Not measured on an iPhone (ARM handles denormals without penalty, so the
guards matter mainly on x86 desktops).

### Page
- Playwright (Chromium) at 390×844 (touch, DPR 2) and 1440×900 (DPR 2): no console errors or
  warnings, `scrollWidth` = 390 / 1440, Sound on starts the engines, pads/keys/chords sound and
  light, Rings and FX strums reported, works with no MIDI (none in headless). Shots in `shots/`.
- Not tested: real iPhone Safari, real MIDI hardware, microphone with a real device (Chromium's
  fake device only), Firefox/Safari desktop.

## Known gaps / open
- **Plaits level** is the plug-ins' −18 dB per voice (pending owner decision), so one voice
  peaks around −20 dBFS: quiet on a phone speaker. No page volume added (design call).
- Wander plot illustrates; it doesn't show the engine's actual random values.
- The drum loop is a simple synthesised groove, not a sample.
- iOS: Safari 14.1 or later needed (AudioWorklet). Older iOS shows "This browser can't run the engines".
- The panel is a functional stand-in, drawn in this site's style; it is **not** a replica of the
  unit's screens or hardware styling.

## Backlog (not fixed in passing)

> **Moved:** the live backlog is `docs/BACKLOG.md` (2026-12-21). The items below are kept as
> history; each open one is there.

- ~~**Open task:** if the plug-in tree changes again, re-run `tools/snapshot.sh && ./build.sh &&
  python3 tools/fidelity.py`.~~ Obsolete since 2026-12-21: no snapshot; `web/build.sh` reads
  `plugins/` directly, and `python3 web/tools/fidelity.py` compares web and plug-ins.
- **Open task:** `tools/make_gen.py` anchors on three lines of `ResonatorEngine.cpp`; it fails
  loudly if they change.
- **Next up:** an iPhone test of load and touch feel (cap of 4 voices may be liftable).

## Conventions followed
The site's own Herbarium system (palette tokens, Inter, 1.5 px ink rules, word segments with 2 px
underline, `.btn`, `.ctl`, lamp green = note held). New pieces (`.deck`, `.win`, `.wcell`,
`.knobs`, `.pd`, `.strip`) reuse those tokens; the window's dark ground is `--ink` with `--paper`
text plus two greys (#B9B6AF, #4A4945) — the only new colours. No design gate / Impeccable was
provided, so none was run.

## 2026-12-19: Wander labels renamed (owner)
Visible labels only, in `site/index.html`: Wander → **Random Mod** (section heading, nav link text,
plot label, page text), W Clock/W Div/W Rate/W Steps → **Rnd Clock/Rnd Div/Rnd Rate/Rnd Steps**.
Element ids, anchors (`#wander`), JS state keys (`wamt`, `wclk`, …) and the engine code are
unchanged, so no source compiled into `mi.wasm` changed and it was not rebuilt. The `snapshot/`
copy of `PVoiceParams.h`/`ResonatorParams.h` still has the old labels; those files aren't compiled
into the wasm, and the next `tools/snapshot.sh` picks up the new ones. `tools/fidelity.py` re-run:
all cases as before, console errors: none. The rest of this file still says "Wander" for the feature.

## 2026-12-19 — spec v1.4 (+ owner's Level jack)
- Snapshot retaken (`tools/snapshot.sh`) after the v1.4 build; `build.sh` now compiles upstream
  and the engines with `-DJON_CHORDS` (same as the plug-ins' PUBLIC definition on `mi_plaits`);
  object cache cleared, `site/mi.wasm` rebuilt. No glue change needed (roles are by index).
- Worklet: role defaults extended to the engines' v1.4 `kRoleDefaults` (Plaits 54, Rings/FX 51).
- `tools/cases.py`: Mode normalized as index/3 (4 modes); 6 new cases (ADSR mode, LFO>Timbre +
  ADSR>Morph, drum kit, Level tremolo, Rings LFO>Position + Note>Structure on Sym Chord, FX Strum
  Clock + Follower). `fidelity.py`: 27 cases, console errors none. All 48 kHz Plaits cases 100 %
  identical (v1.4 ones too); the Rings LFO case differs by ≤ 2.3e-7 (−123 dB re peak: wasm libm
  `sinf` vs glibc in the LFO); others as before.
- Page: v1.4 knobs on the deck in the plug-ins' page order (Plaits 7 pages: page 6 = Model jack |
  Level jack, page 7 = Random Mod; Rings / FX 6 pages); Mode ADSR; Plaits chord names = the 17
  JON chords; "If page 2 doesn't show" now shows the v1.4 Patch knob in slot 8 (it drives the
  engines' Patch role, so the presets really play). New section "Jacks: patch cables": jack view
  (tap a source, then an input; cables labelled with Amt/shape/rate), Note-source demo (16 pads
  from Note Base with what each pad selects; "Load the drum kit"). Mode diagram has an ADSR row
  drawn from the Env knobs. Checked at 390 and 1440 px: no horizontal scroll, no console errors;
  `smoke.js` passes.

## 2026-12-19 — spec v1.5
- Snapshot retaken, `mi.wasm` rebuilt. `tools/make_gen.py`: accessor `webMidiHeld()` (a MIDI key
  held) replaces `webMidiSeen()` (the engine no longer keeps a MIDI-seen flag); `src/web_glue.cpp`
  `rr_status` slot 2 now means "key held".
- Page: Patch list + "Tremolo"; Rings FX texts say a held key replaces Note and hits still strum
  (no reset needed); the held state clears on release.
- `tools/cases.py`: + "FX v1.5 MIDI note + input hits, FM jack ADSR 30%". fidelity: 28 cases,
  console errors none; smoke.js passes, no horizontal scroll at 390/1440.

## 2026-12-19 — Review 3 round
- Snapshot retaken after the B1 / finding 1 / finding 3 fixes; `mi.wasm` rebuilt (no glue change).
- Page: Note-source pad labels step towards 0 for negative Amt (as `Modulation.h noteSteps`).
- `fidelity.py`: 28 cases, console errors none; 48 kHz Plaits all 100 % identical; others as before.
  `smoke.js` clean; no horizontal scroll at 390 / 1440.

## 2026-12-19 — Pitch Hold (Rings FX)
- Snapshot retaken, `mi.wasm` rebuilt. Worklet role defaults: Rings/FX 52 roles (+ Pitch Hold = 1).
- index.html edited in place (coordinator's owner changes kept: `#dk-pl` hidden, Sound button in the
  header, `#snd-ask` dialog + `ml-sound`). New FX knob "Pitch Hold" (page 6), role 51.
- Tests updated for the dialog: `smoke.js` / `shots.js` click `#snd-yes`, switch plug-ins with the
  top tabs; smoke.js checks the dialog shows on first visit and not after a reload.
- fidelity: 29 cases, console errors none; smoke: no errors, no horizontal scroll at 390 / 1440.

## 2026-12-19 — Review 4 round
- Snapshot retaken (the Rings FX input clip and the recovery guard come with the engine source);
  `src/web_glue.cpp`: non-finite input samples become 0 (as the plug-in); `mi.wasm` rebuilt.
- index.html edited in place (coordinator's dialog / header Sound / hidden `#dk-pl` kept): the
  Pitch Hold note says turning it On later brings back the last MIDI pitch.
- fidelity: 30 cases (+ "FX FM Voice, Input +24 dB": 100 % identical, finite), console errors none;
  smoke: no errors, dialog on first visit only, no horizontal scroll.

## 2026-12-21 — build and tools run from the repo

The build and tools now run from a fresh clone; nothing points at the old sandbox paths.
How-to for newcomers: `web/README.md`.

- **One command:** `web/build.sh` → `site/mi.wasm` (any working folder). `web/build.sh --prof` →
  `web/out/mi-prof.wasm` (same build, not stripped); it replaces `tools/build-prof.sh`, which had
  drifted (no `-DJON_CHORDS`, compiled `PVoiceEngine.cpp` instead of `src/web_pvoice.cpp`).
  The script checks for zig 0.17.1 and for `plugins/third_party/`, and does a clean build every time
  (the old mtime check missed header and flag changes). Objects in `web/out/obj/` (git-ignored).
- **No snapshot any more:** the build reads the engine code straight from `plugins/` (where it lives
  in this repo) and upstream from `plugins/third_party/`. The snapshot existed because the plug-in
  tree used to be a separate, moving sandbox folder; in one repo, a commit pins both together, and a
  copy could only drift. `tools/snapshot.sh` removed. Its other job (copying `vst3render` and the
  bundles to `web/native/`) is gone too: `tools/fidelity.py` reads them from the plug-ins' build
  folder (`plugins/out/maschine-plus`, or `LAB_BUILD=<dir>`).
- **One list:** what the build compiles (upstream files, engine include folders, the folder
  `make_gen.py` reads) is in `web/sources.sh`, paths relative to the repo root. A restructure of
  `plugins/` only needs that file changed.
- `tools/make_gen.py <source folder> <output folder>`: now takes its input folder instead of
  assuming `snapshot/`. `gen/ResonatorEngine.{h,cpp}` unchanged byte for byte; only the file labels in
  `gen/ResonatorEngine.diff` changed (`snapshot/…` → `plugins/plugins/resonator/…`).
- Tools: `fidelity.py`, `cmp.py` find `wavstats.py` in `plugins/tools/`; `render.js` loads
  `../../site/` (it pointed at `web/site/`); `smoke.js`, `shots.js`, `samples_test.js` write
  screenshots to `web/out/shots/`.
- `src/web_glue.cpp`: comment typo GeneatorAdapter → GeneratorAdapter (comment only).
- `plugins/tools/package.sh` writes the repo's top-level `dist/` (it wrote `plugins/dist/`), and
  stops with a message if a bundle is missing instead of half-filling `dist/`.

**Proof:** `site/mi.wasm` rebuilt with `web/build.sh` from this tree, from inside the worktree, from
`/`, and from a fresh `git clone` (third_party copied in): sha256
`44875b6566a37b75d5e0f683475cfe65168feda8b920b2a7bff33c70e627f326`, the same as commit 3051426's.
`node web/tools/render.js` runs against it.

**Open:** `tools/chromium_render.js` (used by `fidelity.py`) opens `test/offline.html`, which was
never committed (it lived only in the old sandbox), so `fidelity.py` can't run from a clone yet.
`render.js` (Node, same worklet code) still works.
`plugins/tools/package.sh` run from the clone on a fresh `maschine-plus-zig` build of this tree:
`dist/VST/` identical to the committed one (`diff -r`), archive contents identical (only the
`.tar.gz` bytes differ: gzip and file times). Validator 47/0 × 3, ctest 2/2,
`tests/plugin_checks.sh` passed.

## 2026-12-21 (integration): the web build on `plugins/core`, one knob table for page and plug-ins

- **Build repointed:** `web/sources.sh` reads the engines from `plugins/core/engine plugins/core`
  (was `plugins/common/mi`). `gen/ResonatorEngine.{h,cpp,diff}` regenerated (include lines,
  hunk offsets). `mi.wasm` from the new layout is a different binary (sha256 `a7f3a6a5e087…`
  after the glue change below; `44875b65…` at 3051426) and renders identically.
- **Glue on the shared core:** `src/web_glue.cpp` uses `core/engine/DryWetMix.h` (Rings FX Mix with
  the latency-aligned dry signal, and `copyFiniteOrZero` for non-finite input) instead of its own
  copies; includes start at `core/` (`engine/RateAdapter.h`). `src/web_pvoice.cpp`: stale
  "snapshot" comment fixed.
- **One table:** `tools/make_param_tables.py` (run by `build.sh`) writes `site/param-tables.js` from
  `plugins/tests/param_tables/` (default and `page1/`; ctest checks them against the plug-ins).
  - `site/engine-worklet.js`: role defaults = each row's default by its `role`, plus `NO_KNOB`
    (the roles no knob of that plug-in drives: Rings 11–14, 28, 29, 51; Rings FX 6–9, 25, 26).
    Same values as the old hand-typed `DEFAULTS`, bit for bit (checked as doubles and float32).
  - `site/index.html`: each knob's name, default, range (min/max), list texts, the knob pages
    (default and fallback layouts) and which role it drives come from the table (`fromTable`,
    `tablePages`, `ROLEKEY`). Also from the table: `ENG`, `DIVS`, the jack source lists, the shape
    list, the Patch lists. Kept on the page: its key per row (`ROWKEY`, by row ID), explanations,
    dims, notes, the `range` texts, `ROLEDEF` (roles with no knob), and value texts the tables
    don't have or that read differently here — DX7 patch names (`DX`), chord names (`JON`,
    `CHORDS`), FM ratios (`FMLUT`), Pitch / Note Base / Note names with ♯, Tune / Input / Fine with
    a real minus, "wet" on Mix, Smooth/Steps on Rnd Steps.
  - Why a generated JS file and not `fetch()` of the JSON: a plain `<script>` loads before the page
    code (no async start-up), `addModule` loads the same file into the AudioWorklet, and Node
    `require`s it for `bitidentity_web.js` / `render.js`.
  - Conversions page value ↔ plain value are now one rule (`toPlain` / `fromPlain`): lists and
    `fromMin` knobs count from the row's min (Rings Polyphony 1–4, Rings FX Note 12–72);
    exponential rows (Env Attack/Decay/Rel, Rnd Rate) keep the knob position 0–1 on the page.
    Same formulas as before, so the same numbers.
  - `ROWKEY` is checked against the table at load (every row needs a knob and every knob a row;
    a mismatch is a console error).
- **Tools:** `page_dump.js` (everything the knob panel shows, as text, for a before/after diff),
  `panel_shots.js` (panel stills), `render_cases.js` (fidelity's web side in Node; replaces
  `chromium_render.js`, whose `test/offline.html` was never committed). `probe.js` and
  `samples_test.js` fixed for the current page (first-visit Sound dialog, hidden `#dk-pl`).
  `.gitignore`: `__pycache__/`.

**Proof (from a fresh clone of `refactor/integrate`, third_party copied in):**
- `bitidentity_web.js site/mi.wasm <baseline 3051426> --worklet site/engine-worklet.js`: 601/601
  identical. `mi.wasm` from the clone = the worktree's, byte for byte.
- `page_dump.js` before (commit 0e78148's site) vs after: 8,834 lines, identical except that the
  0–100 % knobs now carry `max: 1` explicitly (the page used `max || 1`). That covers every knob's
  label and value text at 11 positions in every engine × mode (Plaits), model × Vel Target
  (Rings), model × Strum (Rings FX), dims and notes, inspector texts, the page layouts with the
  fallback off and on, the role values sent to the engines, and the page's whole text.
- `panel_shots.js`: 26 stills (3 plug-ins × pages 1–2 × fallback off/on, plus the top, at
  1440×900 and 390×844 DPR 2) byte-identical before/after (`/home/claude/out/integrate-shots/`).
  Console errors: none. `smoke.js`: sound starts, all three plug-ins play, no errors.
- Impeccable 4.13.16 on `site/index.html`: 21 findings, the same 21 as before; none new.
- `fidelity.py` (web vs plug-ins, 30 cases, web side now in Node): 19 of the 21 cases in the
  2026-12-18 table read the same; the two Chords cases peak at −21.6 instead of −21.5 dBFS on both
  sides (the v1.4 17-chord table, not this change; still 0 difference web vs plug-in). All
  48 kHz Plaits cases and Rings Modal/String/FM Voice/Sym Chord are 100 % identical; the rest
  differ by less than −120 dB re peak (44.1 kHz resampling, the FX path).

# Beans and Beans FX (2026-12-21, `beans/web`)

- **Files:** `src/web_beads.cpp` (C ABI `bd_*`, the denormal flush, `bd_picture()`), `sources.sh` and `build.sh` (Beads'
  sources apart, with `plugins/upstream/beads_shim/` first and `-DRandom=BeansRandom`: the shim's and stmlib's random
  generators share a name, and in one `.wasm` the linker would keep only one).
- **Page keys:** `B` (Beans), `BX` (Beans FX). Jack rows are `bt bs bh bp bd ba` + `src amt shp rate`.
- **Diagram:** the worklet posts `bd_picture()` 30 times a second while the figure is on screen (`{t:'watch'}`). Recording
  columns are read back from upstream's delay line after each block; a grain's elapsed time is counted here because
  upstream only keeps what is left. In Delay the taps' places are the engine's; how loud a running tap is, is worked
  out from the same knobs (upstream doesn't keep it), only to leave silent ones out.
- **Page differences from the plug-in:** the input is always stereo (no mono mode); nothing is saved between visits, as
  for the others.
- **Fidelity** (max difference re peak): even grain per note, FM 2 / Vintage / reverb / Drone, FX Digital, FX Clean
  Tape with Freeze, FX clocked Delay: identical. LFO > Wave with Freeze −96 dB; Dirty Tape −129 dB; Vintage backwards
  −130 dB; 44.1 kHz −143 dB. Settings that use the dice can't be compared: each engine seeds its own.
- **Knob texts** (Density, Size, Pitch) against the C++ formatters at 4,004 positions: all alike but "-0.0 st" (BACKLOG 83).
- **CPU** (Chromium, shared 2-core sandbox, share of the audio thread, median): Rings FX 9.5 %, Beans held 9 %, Beans FX
  12 %, with its diagram 15 %, busiest cloud 30 %. Load rose in silence until the flush: Vintage 56 % → under 10 %.
- **Size:** `mi.wasm` 344,834 → 597,315 bytes (gzip 183 → about 315 KB).

# Clowns (2026-12-21)

- `web/src/web_clowns.cpp` holds the `cl_*` functions with the same arguments as `rr_*`, so the worklet picks a
  function by prefix (`PREFIX`, `fn()`). It keeps its own transport (`cl_transport`), so `web_glue.cpp` is unchanged.
- Clouds and Parasites are compiled in their own step of `build.sh`, each with `ClownsFirmware.cpp`.
- 28 cases (Clowns FX in 6 modes, Clowns in its one; 4 qualities, notes, Freeze at 1.5 s) at 32 kHz with a fixed seed: equal to
  the plug-ins sample for sample. 2 to 7 % of real time each in Node. `mi.wasm` 573 KB (was 343 KB).
- The 601 Plates, Frings and Frings FX renders are identical to the build before Clowns.
- **Loudness is handled in the page, not the engine:** `PageLevel` in `site/engine-worklet.js`, after `Host.process`,
  for Clowns and Clowns FX only. Two gains with one-pole meters: a slow one holds a sustained sound at -14 dBFS RMS,
  a quick one stops a swell at -12; then a soft knee from 0.7 up, never above 0.95. Below those it changes nothing,
  bit for bit. `Host` is untouched, so the web still equals the plug-ins.
- A block with a NaN or infinity in it is played as silence, so the meters recover.
- In one `.wasm` with Beans: Clouds' and Parasites' code have their own namespaces, Beads' random generator its own name,
  and the C functions their own prefix (`cl_`, `bd_`), so nothing clashes (the web renders of all seven are equal to those before the merge).
- Going back to a Clowns that was still sounding fades in over 1.5 s (`{t:'resume'}`).
