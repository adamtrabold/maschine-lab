# Notes: product designer (systems focus)

## Names
- **Final, from the owner (2026-12-21): Clowns** (instrument) and **Clowns FX** (effect). "Clouds" means only Mutable's module and its code. Files, folders and the branch keep their names, and concept files 1 to 4 aren't rewritten.

## Where things stand (2026-12-21, after round 1)
- Round 1 scores: 1 FX by hand 8, 2 FX by itself 6, 3 pick a sound 6, 4 both at once 8 (`../scores.md`).
- **Owner on the effect:** "This is all free let's build my own", then "I like all of these . What if the tougher controlled freeze? Or could we use a pad of it's in fx mode? I doubt it". "Tougher" is read as the touch strip.
- So the effect is `../concepts/5-fx-combined.md`: 1, with 2 folded in, plus strip and pads. My half is written, the clips 5a to 5c exist, and the visual designer is drawing it in `../concepts/sheet-2.html`. Not scored or shown yet. Files 1 to 4 stay as they were shown.
- The instrument (3 or 4) hasn't been chosen by the owner.

## Concept 5: decisions, for the director to accept or overrule
- **One rule:** knob, pad, strip and jack are ORed; any of them beats AutoFreeze. Freeze's text names the holder. The module itself is "last move wins".
- **The jack can only hold,** never open what the knob holds. This drops sheet 1's Freeze On + Saw Up trick; AutoFreeze 1 bar does that job.
- **Position while held:** 0 % newest, 20 % the start of the last beat at least half recorded, 100 % oldest, with quiet parts skipped. The same for every hand, and it replaces sheet 2's "0 % is the downbeat, up is later".
- **Director's round 2 rulings:** strip way A is the start setting, with a live end a fifth of the strip long; B is a second setting, and both halves hold; C is cut after this round (`Timing` if it ever returns).
- **Strip,** as first offered: A Find Spot (recommended; newest to oldest over everything held, skipping quiet parts; it sets the spot and doesn't add to the knob), B Touch (Pitch setting, springs back), C How Long (picks the AutoFreeze time).
- **Pads:** Freeze (momentary, default), Latch, Play (Rings FX's behaviour), Off. Any note.
- **Memory starts at 4 s, best quality;** 1 s stays as a choice. While live, Position keeps the module's own reach, so 4 s sounds like 1 s until it's held. It makes a frozen save about 0.5 MB.
- **Let-go:** the held spot runs on for one grain, then nothing older than the let-go is read. AutoFreeze 1/2 listens for at least 0.25 s, so a whole beat above 120 BPM.
- AutoFreeze is Off on load, on page 2.
- A caught sound is only saved when the Freeze knob is On.

## What I changed, for the director to accept or overrule
**Sheet 2**
- The knob is **AutoFreeze**: Off, 4 bars, 2 bars, 1 bar, 1/2, Gaps. `Hand` became `Off`; `1/4` is gone.
- Freeze On always means "this stays", over AutoFreeze. Before, Freeze did nothing in the timed settings. Its Off position reads `Auto` while AutoFreeze runs.
- It listens for one beat, whatever the length. The jam had a quarter of the time chosen.
- With AutoFreeze on, Position runs across the caught beat and starts at 0 %, the downbeat. Off, it's the module's own Position. (It was 100 % at first, which put the cloud a second late with AutoFreeze off.)
- The shim uses two Positions: near live (20 %) while listening, the caught beat while holding. The old wash carries over for one grain. Without this, beat 1 replayed the old catch.
- In Gaps the memory shuts as soon as the input goes quiet, so silence is never recorded. The cloud is heard after one quiet beat, from the last beat line on.
- A new time takes over at the bar line; Off and Gaps act at once.

**Sheet 4**
- Every pad strikes; **holding** about half a second plants the drone or moves it. This replaces "the first pad plants".
- Left four knobs are the drone, right four the strikes. No shared knobs, so page 1 no longer matches the effect's.
- `Drone>Para` has no spaces, to fit 10 characters.

**Sheets 1 and 3** follow the jam.

## Positions that still hold
- FX page 1: Freeze, Position, Size, Pitch, Density 80 %, Texture, Feedback, Mix. Mix happens outside the module.
- Freeze shuts at once if any sound is in the memory; otherwise `Waiting`. Memory changes, and moves into or out of Spectral, wait while frozen: `Unfreeze>`.
- A project saved while frozen comes back with its sound. The saved sound must also store its mode.
- Freeze jack: sheet 1 has "shut when Freeze + Amt x source >= 0.5"; concept 5 replaces that with Amt x source >= 0.5, ORed. `Gaps` is a jack source; Rate sets how long a silence counts; Position skips the silence.
- Eight jacks, eight pages on the effect. Pages 2 and 3 were reshuffled in concept 5; Pitch Hold and other overflow go to page 8. Exact slots aren't set. Blend To picks what the Blend jack reaches.
- Drone: one note at a time, from A2 (lower pads move up an octave; G2 held only at Density 20 %), Granular first, Spectral second, never Loop. Sheet 3 keeps separate settings per sound.
- Page-1-only fallback: Patch replaces Texture. Sheet 2 has no slot left for it.
- Stretch is a working mode, on the strength of the fix being tested. No Stretch result so far stands.

## From the visual designer
- Accepted: pads don't move a frozen drone on sheet 3; AutoFreeze changes at the bar line.
- `Trig only` for Density 47 to 53 % is true in the code: no grains start without Trig. But alive fails over a wider range, about 35 to 65 %, so the text doesn't explain that.
- Open: Hold Time in note lengths, starting at 1/2 (the clip uses half a second); `Grain Size` and `GrainShape` on sheet 4. I'd take both names.

## Measured
- **`strip-pad.py` (concept 5):** 32 presses across a made-up beat. Holding at the module's own 20 % came out at a median of -34 dBFS (quietest -52), against a live cloud at -22. Pinned to the last beat: median -25, quietest -31. A 1/32 press (62 ms) is shorter than a grain and changes the sound only briefly. No step at press or release bigger than normal playing's. Across a held second the level ranges from -22 to -48 dBFS, which is why the strip skips quiet parts.
- **`strip-spots.py`:** 5 patterns, 5 tempos, 4 presses, 10 places. Places more than 15 dB under the live cloud: old strip 37 %, longer memory alone 37 %, skipping quiet parts 1 % at 1 s and 0 % at 4 s and 8 s lo-fi, snapping to hits 7 to 14 %. The skip works from the input alone, within 9 dB of the loudest spot, and also at Size 25 and 75 %.
- **`let-go.py`:** new sound takes over 0.2 s after a let-go, was 0.3 s. With a half-beat listen at 140 and 174 BPM it still comes too late, hence the 0.25 s minimum.

Sine or synthetic sources, best quality, few settings, numbers only.

Earlier: `seed-pitch.cc/.py`, `alive-pitch.cc/.py`.

This turn: `concept-checks.py`, with `auto-freeze.cc`, `drone-knobs.cc`, `strike-seed.cc`.
- **AutoFreeze, Granular:** the hold is a steady wash with no groove in it. At the module's Position 20 % what's held depends on the tempo: a hat at 120 BPM, near silence (-51 dBFS) at 90. With Position worked out from the tempo, it's the kick at -20 dBFS from 70 to 174 BPM.
- At 1/4 every Position gave a mix of hits.
- Freezing in time stops Feedback from sustaining, even at 95 %. When the loop stops, it fades out.
- **Drone knobs (A3):** safe across Size at Density 20 %. At 80 %, small Sizes lose the note. Texture above about 75 % pulls it off pitch at both. It needs Feedback of about 60 % or more.
- **Handover:** the level dips from about -4 to -11 dBFS and recovers within a second. It never goes silent.
- **A strike as the seed fails:** 9 of 10 runs ended on an overtone or off the note.
- **Low drone** (grow at C3 to C4, freeze, pitch down an octave): within about a semitone at Density 80 %; unreliable at 20 %. Spectral up to 2 semitones off.
- **Cost, rough:** drone 0.43 %, Resonestor 2.87 % of a core on the build machine, file writing included. The engineer should replace these.

## Settled from code
- Stock Clouds' outputs are a stereo pair, so the two-output pattern doesn't apply to the effect. It does fit sheet 4.
- Resonestor: Feedback sets overtones, Reverb staggers the chord's strings, dry/wet is distortion. Position at 100 % gives the strike zero length (`dsp/granular_processor.cc`, `dsp/resonestor.h`, burst duration = 1 - position), so the knob must stop short.

## Open
- Owner, by button: Resonestor's stereo control (the director recommends keeping it, named Stereo) or A > B and Spread. On sheet 4, the balance on page 1 instead of the last page.
- By ear: sheet 2's one-beat hold on a real drum loop, and sheet 4's strikes over a drone. Both decide their sheets. Then levels and starting values.
- Untested: `Gaps` on real playing, Position across the beat outside Granular, and the reverb swell in time.
- Engineer: finding the quiet parts of the memory when it shuts, on the audio thread, and the 4 s memory in a saved project.
- By ear: the 9 dB line, and soft parts under loud drums.
- Engineer: turning the cloud down as Feedback rises on the effect (alive measured 13 dB above the beat), Resonestor's real cost, two engines at once, two settings per knob on sheet 3, `OutputPair` with stereo pairs, Parasites beside stock, the Stretch fix, Spectral's lumps.
- Device tests 1, 3, 4, 5 and 6 in `params-spec.md`. Sheet 2 depends most on 1 and 5.

## Settled about the device (NI's MK3 manual, read through a summariser; not tried)
- Strip: left to right. Mod stays where it was left; Pitch springs back. Which Sound receives it isn't stated.
- Group mode: each pad is one Sound, and hitting it puts that Sound in focus. Keyboard mode: all 16 pads play the focused Sound.
- Notes go to a Sound's first plug-in (`../strip-and-pads.md`).

## Next
1. The visual designer writes and draws concept 5: the one rule, and the three strip ways as a choice.
2. Clips 5a to 5c are done. Still missing: pads, and AutoFreeze with nothing else (concept 2's clip uses the old Position).
3. The director scores 5. Then the owner picks a strip way, by button.
4. Device: Rings FX in its own Sound, first slot, and again as an insert. Do pads and strip arrive? Also test 5 (song position).
5. Before he sees it as a 9+, check it against `../jobs.md`; flows 2 and 4 there need the strip, pads and AutoFreeze.
6. The instrument: he hasn't picked between 3 and 4. If 4, flows 5 to 7 need rewriting.
