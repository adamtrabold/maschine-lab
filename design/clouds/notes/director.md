# Design director notes: Clouds

## State (2026-12-21)
Concept phase, jam pass 1, turn 3 done. No scores yet, no concepts yet. `mods.md` and `feasibility.md` didn't exist when I wrote.

## Steer given, and why
- **The player shuts the door (Freeze Off/On, page 1); clock, gap and hit are sources on a Freeze jack.** Freeze is a gate input on the module, and he asked for a jack per input. Unproven: the LFO's open share, and follower timing (150 ms fall) for Answer.
- **Pads = pitch + trigger by default; "when" = Position Src Note with Pitch Fixed.** His own 2026-12-18 answer to the same question.
- **Alive:** my direction. Feedback as a main control, opposite of Freeze. Grew from his "It doesn't self oscillate?" and the measurements.
- **Names:** Freeze, Feedback, Grain Pan; Density and Texture keep theirs. No metaphors on the device.
- **Concept shapes asked for:** A patchable, B alive, C answering.

## Cut or parked
- Cut: Far/Develop, Its own rain, Reach, Contact sheet's mechanism (picture kept).
- Parked: Choir (until mods.md), Shelf slots and Keep/Back (until feasibility).
- Thrown away, mine: letterpress catch that fades with each pull.

## Watch my own bias
- Alive is my favourite and nobody has heard it. If the clips are ugly or uncontrollable, drop it.
- The jack idea is tidy. Tidy could kill Answer; judge Answer by ear, not by how neatly it fits.
- "He wants Clouds to make sound itself" is inferred from two questions.

## Objections he's likely to raise (use when scoring)
- "What does this word mean?"
- "Does the actual module do that?"
- Can I patch it? Is it a knob?
- Too many pages, or something only reachable past page 1.
- Being asked questions the record already answers.

## Open
- Owner: instrument as well as effect? Ask with a clip. Doesn't block pass 2.
- Does self-oscillation follow pitch? How does it stop? Is −3 dBFS safe?
- What a project saved with Freeze on does when reopened.
- MIDI into an insert effect, and pages past page 1: device tests.

## Next
Systems designer takes pass 2. After it, check that A, B and C still differ in kind, and that page 1 stands alone with no pads.

---

# Update: jam closed (turn 7)

**Owner since my last turn:** "Yes but I want both parasites and drone iptions". So an effect plus an instrument. Every question goes to him with buttons.

## Sheets going forward (no scores yet, nothing drawn)
1. Clouds FX, by hand: Freeze switch, jacks everywhere.
2. Clouds FX, by itself: who works Freeze is a page-1 knob, times plus Gaps. Mine; replaces the answering sheet.
3. Clouds, pick a sound: Parasites / Drone switch. The literal answer to what he asked.
4. Clouds, both at once: plant a drone, strike Parasites over it. Mine; replaces "one that grows", which the seed results killed (first note wins by 20 dB or more).

He sees all four, rejected ones included, with score, opinion and changes. His stated preference for early concepts.

## Bias check
Sheets 2 and 4 are mine. Score them harder. Neither has been heard. If 3 is simply better, say so: it's what he asked for.

## Scoring tests to hold myself to
- 1: more than the panel on knobs? Survives page 1 only?
- 2: sounds like Clouds and not a stutter? Worth losing Texture?
- 3: one instrument, or two in a box? Handover speed?
- 4: plant versus strike obvious? Can the drone's note change without stopping? Processor?

## Likely objections
- "Why won't the drone go low?" Lost below about G2.
- "What does this word mean?"
- "Does the actual module do that?" The seed and planting are ours; Resonestor is a mod.

## Stereo recommendation
Keep Resonestor's own knob, named Stereo, not Spread: its negative side alternates pads, where his Spread swaps sides. A > B would mute every other pad. His call. On sheet 4, Drone > Para plus Spread does fit his rule, with the balance on page 1 as an exception he must approve.

## Open
- Can OutputPair take two stereo pairs?
- Resonestor's processor cost; two engines at once.
- Grow at C3, freeze, pitch down: a usable low drone?
- Stretch fix. Device tests: MIDI to an effect, pages past page 1.
- Name for sheet 2's knob.

## Next
Visual designer draws 2 and 4 first. Then I steer, then score all four in one pass.

---

# Round 1 scores (concept phase, first scoring)

Looked at `concepts/sheet.html` at 390 and 1440 px, the four concept files, the clip measurements. **I haven't listened to any clip.** Scores are on the idea. The owner sees all four this round.

| Concept | Score | Why not 9 |
|---|---|---|
| 1. FX, by hand | **8** | The best part, carrying on alone, is easy to miss and 13 dB too loud. Freezing in time sits behind a cable on page 4. |
| 2. FX, by itself | **6** | A setting, not a concept. Repeats if the loop does, stops alive, costs Texture. Can't reach 9 as its own choice. |
| 3. Pick a sound | **6** | Six knob names stop being true when Sound turns. No playing over the drone. |
| 4. Both at once | **8** | Long melody notes move the drone. No low drone. Whether the sounds sit together is unknown. |

Picks: **1** for the effect, **4** for the instrument. 2 and 4 began as my ideas; 2 went down, 4 held up mostly because of the designers' tap-and-hold fix.

## Likely owner objections
1. "Why is it so loud?" / "I couldn't find the carrying on."
2. "It does the same thing every bar."
3. "What does this knob do now?"
4. "I didn't tell the drone to move." / "Why won't it go low?" The low limit applies to 3 as well.

## Fixes
- **1:** level Alive in our code; AutoFreeze on page 2; Bar Freeze and Gaps in the one-page Patch list; browser phrase that stops.
- **3:** true knob names per sound if the host can rename them; stronger fundamental; job 7 is only half covered, because pads do nothing to a frozen drone.
- **4:** Hold Time at 1/2; grain names; optional stop with the song. Check that the strike still rings when the drone rises a second later.

## Rulings
- **Hold Time starts at 1/2 note:** yes. Fewer accidents, not none: a D held longer than a second at 120 BPM still moves the drone. Needs a new clip.
- **Grain Size and GrainShape in 4:** yes, in 4 only. The effect keeps the module's Size and Texture.
- **Fold 2 into 1 as a page-2 setting:** yes, my recommendation. He still sees 2 as a choice; a one-page device or his ear can overturn it.
- **Drop pitch control of a frozen drone in 3:** yes. Two of four notes missed.

## If he picks 4
- `jobs.md` flows 5 to 7 need rewriting: they describe the Sound switch and Latch.
- `Drone>Para` on page 1, not the last page, needs his yes (his two-output rule).
- Parasites' own stereo knob: still his call for 3. In 4, decide whether it stays beside Spread.

## Next
His reaction and his ear. Then round 2 on what he picks.
