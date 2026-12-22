# Concept clips (2026-12-21)

Throwaway sound for judging the four sheets. **Nobody has listened to these.** Everything below is measured or read from the code; how they sound is for you to judge.

All are mp3, 192 kb/s, about −18.5 LUFS, with every peak below −1.8 dBFS. The beat, chords and notes are made up in code, at 120 BPM (one bar = 2 s). No samples.

## 1. `1-fx-by-hand.mp3` (22 s)

| Second | What happens |
|---|---|
| 0 | Beat and chords, already clouded. Nothing touched. |
| 4.35 | **Freeze on**, by hand, just after a chord. The beat carries on underneath. |
| 9 | **Freeze off.** New sound goes in again. |
| 10 to 13 | **Feedback turned up**, 25 % to 95 %. |
| 14 | **The playing stops.** The cloud carries on alone. |
| 21 | **Feedback down to 0.** It's gone in half a second. |

**Turn it down before second 12.** The cloud on its own is about 13 dB louder than the beat was. That's the module, and I left it in. **`1b-fx-by-hand-first-12-s-louder.mp3`** is the first 12 s again, at the other clips' loudness. Use it to compare with clip 2.

Settings: as on the sheet (Position 20, Size 50, Pitch 0, Density 80, Texture 60, Feedback 25, Mix 60).

**The named risk, "Alive is easy to miss":** confirmed. It carried on for the full 7 s at Density 20 % and 80 %. At 35, 50 and 65 % it was silent within about 2 s. It also changes: its strongest note moved from 188 to 146 Hz.

## 2. `2-fx-by-itself.mp3` (24.5 s)

| Second | What happens |
|---|---|
| 0 | **AutoFreeze Off.** Beat and chords, with the cloud about a second behind. |
| 4 | **AutoFreeze 1 bar**, for four bars. Holds start at 4.5, 6.5, 8.5 and 10.5, and let go on each bar line. |
| 12 | **AutoFreeze Gaps.** Playing: only the original. |
| 14 | **The playing stops.** The cloud comes in at 14.4 and hangs. |
| 18 | **The playing starts.** The cloud is cut. |
| 20 | **The playing stops.** The cloud comes in at 20.4 and hangs to the end. |

Settings: as on the sheet (Position 100, Size 50, Density 80, Feedback 25, Mix 60), Texture 60.

**Where it can't be rendered as the sheet says:**
- **"On beat 1 you hear the live cloud" isn't what happens.** To hold the downbeat, the cloud has to read half a second back, and nothing was recorded during the last hold. So beat 1 plays the *previous* bar's caught beat again, then dips by about 15 to 20 dB before the new hold. At second 6 the chord changes from C to G, and the cloud still has C.
- **With AutoFreeze Off, Position 100 % means the oldest sound in memory,** so the cloud runs about a second late. The sheet says "now it's sheet 1", but sheet 1 starts at 20 %.

**The named risk, "a wash, not a rhythm":** the level in beats 3 and 4 moved by 4 to 8 dB, against the sheet's "about 4". The kick is the strongest thing held in every bar. The four washes differ because the chords change each bar.

**Gaps, untested until now, works in this one example.** The hold is steady to about 3 dB, and about 9 dB quieter than the playing was, before Mix.

**My choices, because the sheet doesn't say:** a gap counts after half a second of quiet (from the jam), and Position 100 % in Gaps reaches back as far as the memory goes, about 0.4 s before the silence began.

## 3. `3-pick-a-sound.mp3` (23 s)

The same four pads twice: A3, E4 (pressed while A3 is still held), C4, then a low E2.

| | A3 | E4 | C4 | low E2 | Let go |
|---|---|---|---|---|---|
| **Parasites** | 0.3 | 2.1 | 5.2 | 7.8 | rings on, fades |
| **Drone** | 11.7 | 13.5 | 16.6 | 19.2 | 22.0 |

The drone also stops at 15.7 and 18.6, when the pad is let go.

Settings: as on the sheet, for each sound.

- **Drone's pitch is right:** A3, E4 and C4 within 4 cents.
- **Drone's low limit:** the low E2 plays an octave up, at 165 Hz, as the sheet says. Compare it with the same pad at 7.8.
- **Why the limit is there:** asked for the real E2, the drone holds it for about 10 s, then drifts up more than half an octave. C2 and D2 were wrong within 2 to 4 s. G2 and above held for 30 s. So at this setting the measured floor is G2, lower than the sheet's C3.
- **Parasites' strikes are in tune, but the note itself is weak.** The strongest part of each strike is an overtone, one to three and a half octaves up.
- **Handover from A3 to E4:** the level dips about 6 dB and is back in under a second. It never goes silent.
- **Letting go:** full level for about 0.3 s, then down 20 dB by 0.5 s.

## 4. `4-both-at-once.mp3` (23.5 s)

| Second | What happens |
|---|---|
| 0.3 | **Tap A3.** Only a strike. |
| 1.0 | **Hold A3.** It strikes, and at 1.5 the drone starts to grow from it. |
| 4 to 10 | **Taps** over the A drone. |
| **10.0** | **THE RISK: the melody holds a D4.** At 10.5 the drone lets go of A and moves to D. |
| 12 to 15.5 | **The melody goes on in A,** over a drone that's now on D. |
| 16 | **Hold A3** to bring the drone back. It moves at 16.5. |
| 18 to 20 | **Taps** over the A drone again. |
| 21 | **Feedback to 0.** The drone stops and the last strike rings out. |

Settings: as on the sheet (Feedback 90, Size 50, Texture 50, Chord Major, Ring 85, Tone 45, Drone>Para 50), Hold Time half a second.

**The named risk, "long notes drag the drone":** it does exactly that. D takes over within about half a second of the move. The drone then stays on D for 6 s, until another pad is held, landing within 5 cents of the note. The level dips about 7 dB on the way. D is an ordinary choice against A, not the worst one.

**Do the two sit together?** Each tap over the drone measured 2 to 6 dB louder than the drone in its first 0.2 s. Whether they clash is for your ears.

**My choices:** the sheet gives no Density, Position or Reverb for the drone, so I used sheet 3's (20, 30, 20). At 50 % both sounds play at full level, already matched.

## True of all of them

- **Level matching on 3 and 4:** the drone is turned down 22 dB, so that it matches a strike's first second. The sheets say about 20.
- **Mix** is done outside the module, with an equal-power curve. The sheets don't name one.
- **Not on the sheets, so my choice:** Reverb 0 and Grain Pan 50 % on the effect; Resonestor's stereo 75 %; the drone is started by a half-second plain tone at half of full scale.
- The mp3s fade over the last 0.4 s. In clip 2 that cuts off a cloud that would have gone on.

## Making them again

`src/build.sh <Parasites clone at 32fa66f> <temp folder>`, then `python3 src/render.py <temp folder> .` `src/measure.py` and `src/extra.py` print the numbers above. Upstream Clouds is unmodified, best quality, Granular, 32 kHz in blocks of 32.
