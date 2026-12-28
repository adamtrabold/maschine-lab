# Beads: jobs and flows

**What Beads has to let you do** (paste-ready)

1. Play Beads on the Maschine+, sounding like the module
2. Turn a sound I already have into texture
3. Catch a moment and move around in it
4. Play a caught loop as hits, one per pad
5. Keep grains and repeats on the beat
6. Play it as a synth, with nothing feeding it
7. Freeze a chord and play over it
8. Let it move without my hands
9. Go from subtle to gone, and back
10. Tell what it's doing at a glance
11. Save it, share it, get the same thing back
12. Play it in the browser first

---

## How to use this
Mark each job **supported** or **not supported** on every concept, and say where. A job passes only if everything under "Supported when" is true. One "not supported" sends the concept back.

**Owner's** means it comes from his words; the quote says what he was talking about. **Inferred** means the team added it. Everything the builder hasn't confirmed is marked *unproven*: `tech.md` didn't exist when this was written.

## The jobs

| # | Job | From | Supported when |
|---|---|---|---|
| 1 | Play Beads on the Maschine+, sounding like the module | **Owner's:** "let's build another module — mutable instruments' beads" | Every sound control on the module's panel has a home. Labels fit 10 characters. The essentials are on page 1, or come back through the Patch knob if only page 1 shows. |
| 2 | Turn a sound I already have into texture | Inferred | Beads FX on a loop gives audible grains straight away, with no setup. A rest in the loop never turns it into the synth. |
| 3 | Catch a moment and move around in it | Inferred | Freeze is one move on page 1. Time, beside it, moves through what was caught. One move goes back to live. |
| 4 | Play a caught loop as hits, one per pad | Inferred. He asked for this on Plaits: "i could hit a kick then snare then hi hat or whatever" | Each pad plays its own place, at one fixed pitch, with one hit per press. If effects can't receive pads, something still plays the catch as separate hits. |
| 5 | Keep grains and repeats on the beat | Inferred. He asked for clock sync and divisions on Random Mod | Grains can follow the tempo, divided or by chance. A caught loop can repeat a slice in time. |
| 6 | Play it as a synth, with nothing feeding it | Inferred | Pads play pitches. Letting go ends the sound. Wave and bank are easy to find and named for what they do. |
| 7 | Freeze a chord and play over it | Inferred | The grains hold after the pads are released, and new notes sound on top. Unfreezing clears it. |
| 8 | Let it move without my hands | **Owner's**, about these modules: "each input should have its own lfo" | Each modulation input takes an LFO. The built-in randomness works with nothing patched. |
| 9 | Go from subtle to gone, and back | Inferred | Dry/Wet, Feedback and Reverb reach both ends. At Dry/Wet 0% you hear the original, at the level he picks (question 1). |
| 10 | Tell what it's doing at a glance | Inferred | From the knob texts alone: live or held, grains or delay, steady or random. Where the device can't show something, the concept says so. |
| 11 | Save it, share it, get the same thing back | **Owner's**, about the project: "i want everything to live in the file so i can share it" | Reopening brings back every setting and the caught sound. Nothing depends on what the plug-in heard earlier. |
| 12 | Play it in the browser first | **Owner's**, about the page: "yeah put it in the browser i want to test it" | Every other job can be tried on the page, with the same engine, on a phone too. |

## The flows

**A. Texture (2, 9).** Put Beads FX on a loop → grains start → Size and Density shape them → Dry/Wet, Feedback and Reverb take it further → Dry/Wet back to 0%.

**B. Catch and scrub (3).** Loop playing → Freeze reads `Held` → sweep Time → Freeze off, back to live.

**C. Kit (4).** Freeze → Seed to Pads, Density to the middle → Time Src to Note, Time at 0%, Time Amt at 100% → play the pads → raise Size and Reverb to blur the hits.
- *Unproven:* pads reaching an effect (device test 3).
- *Fallback:* Seed on Clock with a synced S&H on Time shuffles the catch by itself.

**D. In time (5).** Seed to Clock → Density left divides, right sets the chance.
- *Beat repeat:* Size to the top and wait about 1.5 s → `Delay` → Freeze punches the repeat in → Time picks the slice.

**E. Synth (6).** Load Beads on a Sound → play pads → Bank and Wave choose the tone → `Osc>Grains` goes from steady tone to cloud.

**F. Hold and lead (7).** Hold a chord → Freeze → let go → play a lead on the steady tone → Freeze off.
- *Unproven:* shaping the steady tone without closing the grains. Without it, this is a held chord with no lead, and job 7 isn't supported.

**G. Hands off (8).** Turn a small knob for randomness → or pick LFO as its source → the same knob is now the amount. On Freeze, a square LFO catches in rhythm.

**H. Keep it (11).** Freeze → save → open on another Maschine+ → same settings, same catch.
- *Unproven:* storing the caught sound in the project.

**I. Browser (12, 10).** Open the page → say something → Freeze → play your voice on the pads, watching the string.

## For the concepts to solve
Found while walking the flows:
1. **Long hits collapse together.** When frozen, a grain can't start closer to the newest sound than its own length (delay_grain.h, `Start`). Digital holds 4 s, so 16 pads sit about a quarter second apart, and a 1 s grain makes roughly the first four pads play the same thing. Kit needs short grains or a different pad layout.
2. **Pads run backwards.** Pad 1 is newest, so playing 1 to 16 walks back in time. A negative Time Amt can't flip it: on Beads that means randomness.
3. **Kit pads mustn't change pitch.** Rings FX lets pads set pitch, so Beads FX needs an answer, such as the existing Pitch knob on Fixed.
4. **Kit takes five moves.** It wants one named setup.

## Waiting on the owner
1. Loudness at Dry/Wet 0%: match the original, or keep the module's drop of about 2.5 dB (affects 9)?
2. Chords on the instrument: share held notes among the grains, or last note only (affects 6 and 7)? With last note only, job 7 becomes "freeze a note".

## Not jobs
Several caught sounds per project, a separate Grains / Delay switch, and the module's trigger output: dropped in the jam.
