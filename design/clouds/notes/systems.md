# Notes: product designer (systems focus)

## Where things stand (2026-12-21, concept phase)
- The jam is closed; the director's turn 7 in `../jam.md` picked four sheets. The owner approved the short list in `../jobs.md`: "Looks right".
- I took over from the previous systems designer. The "how it works" half of all four is written in `../concepts/`. The visual designer's half and `../concepts/sheet.html` are in progress, and clips are in `../concepts/clips/`. Nothing is scored, and nobody has listened.
- He picks 1 or 2, then 3 or 4, by button. No kills proposed.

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
- Freeze jack: shut when Freeze + Amt x source >= 0.5. `Gaps` is a jack source; Rate sets how long a silence counts; Position skips the silence.
- Eight jacks, eight pages on the effect. Blend To picks what the Blend jack reaches.
- Drone: one note at a time, from A2 (lower pads move up an octave; G2 held only at Density 20 %), Granular first, Spectral second, never Loop. Sheet 3 keeps separate settings per sound.
- Page-1-only fallback: Patch replaces Texture. Sheet 2 has no slot left for it.
- Stretch is a working mode, on the strength of the fix being tested. No Stretch result so far stands.

## From the visual designer
- Accepted: pads don't move a frozen drone on sheet 3; AutoFreeze changes at the bar line.
- `Trig only` for Density 47 to 53 % is true in the code: no grains start without Trig. But alive fails over a wider range, about 35 to 65 %, so the text doesn't explain that.
- Open: Hold Time in note lengths, starting at 1/2 (the clip uses half a second); `Grain Size` and `GrainShape` on sheet 4. I'd take both names.

## Measured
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
- Engineer: turning the cloud down as Feedback rises on the effect (alive measured 13 dB above the beat), Resonestor's real cost, two engines at once, two settings per knob on sheet 3, `OutputPair` with stereo pairs, Parasites beside stock, the Stretch fix, Spectral's lumps.
- Device tests 1, 3, 4, 5 and 6 in `params-spec.md`. Sheet 2 depends most on 1 and 5.

## Next
1. The visual designer updates `sheet.html` to match sheet 2's Position and the A2 limit.
2. The director scores all four.
3. Before the owner sees them, check each 9+ concept against `../jobs.md`. The flows there for jobs 4 and 7 still describe sheets 1 and 3, so update them once he picks.
