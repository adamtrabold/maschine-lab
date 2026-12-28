# 4. Clouds, both at once

**Tap a pad to strike a note. Hold it, and that note stays as a drone under everything you play next.** One of two choices for the instrument; the other is sheet 3.

The strikes are **Resonestor**, one mode of the Parasites mod. The drone is Mutable's own Clouds, feeding itself. Tap and hold are ours.

## How it works

### Page 1

| Drone, left four | | | | Strikes, right four | | | |
|---|---|---|---|---|---|---|---|
| Freeze | Feedback | Size | Texture | Chord | Ring | Tone | Drone>Para |
| Off | 90 % | 50 % | 50 % | `Major` | 85 % | 45 % | 50 % |

Every knob has one job, always. `Drone>Para` balances the two: 0 % is only the drone, 100 % only the strikes. It has no spaces because `Drone > Para` is 12 characters, and the limit is 10.

### What happens when you play it

1. **Tap a pad.** A chord rings and fades.
2. **Hold a pad for about half a second.** It strikes as usual, then the drone grows from the same note. Let go, and the drone stays.
3. **Tap other pads.** They strike over the drone. They never touch it.
4. **Hold a different pad.** The drone moves to that note. It dips for about half a second and never goes silent.
5. **Turn Feedback down.** The drone dies in under half a second. Turn it back up and hold a pad for a new one.
6. **Turn Freeze on.** The drone holds still and is locked, so no pad can move it.

In a pattern it works the same way: short notes strike, long notes move the drone.

### States

| State | You see | You hear |
|---|---|---|
| No drone | Freeze `Off` | strikes only |
| Planting | no text | the strike, then the drone rising under it |
| Living | Feedback `90%` | the drone, slowly changing, with strikes on top |
| Moving | no text | a dip, then the new note |
| Same pad held again | no change | the drone carries on, with no dip |
| Locked | Freeze `On`, Feedback `Rev 90%` | the drone, still. Every pad only strikes. |
| Freeze with no drone | Freeze `Waiting` | strikes only. The next held pad plants one, and it locks once it's grown. |
| Can't live | no text | with Feedback below about 60 %, a held note's drone fades out |
| Too low | no text | pads below A2 strike at their own pitch, but the drone grows an octave or more up, so a low E2 grows as E3 |
| `Drone>Para` at 0 % | the value | only the drone. Taps are silent; holds still move it. |
| Song stopped | no change | the drone goes on. Feedback is how you stop it. |
| Reopened | as you left it | a locked drone comes back. A living one doesn't, until a pad is held. |

### Later pages

- **2:** Hold Time, Reverb, the drone's Position, Grain Pan, Drive, Tune, Bend, Key Follow. The drone's Density stays at 20 % and has no knob, because its middle is silent. Its Position starts at 30 % and Reverb at 20 %.
- **Then** the envelope, the inputs and Random Mod, as on the effect.
- **Last page:** Spread, from his two-output rule.

**His two-output rule fits here as written,** because these are two different sounds. One exception needs his yes: the balance is on page 1, not the last page.

**If the device only shows page 1,** Patch replaces Texture. Tapping, holding, stopping and balancing all still work.

### Jobs

| | |
|---|---|
| Covers | 5, 6, 7, 8, 9, 10, 11, 12 |
| Weak spots | 6: you choose with your hand or the balance knob, not a named switch. 8: page 1 doesn't match the effect's. |
| Doesn't cover | 1 to 4, which belong to the effect |

### Draws on

From the jam: the director's "plant a drone, play over", and the finding that a living drone ignores new notes.

### What I changed from the director's version, and why

| Problem | Change |
|---|---|
| **The same pad did two things.** The first one planted and the rest struck, depending on something you can't see. You couldn't strike without planting first. | Every pad always strikes. Holding is what plants. |
| **You had to kill the drone to change its note.** | Hold another pad. In the measurement the level went from −4 to −11 dBFS and was back within a second. |
| **Shared knobs would change both sounds at once.** Size is grain length in one and the chord in the other. | Each side of the display gets its own four. |

I also tried letting the strike itself grow into the drone, which would need no added tone. **It doesn't work:** in 9 of 10 runs the drone settled on an overtone or drifted off the note. So the drone still grows from a plain tone we add.

### Risks, and what's unproven

- **Long notes in a melody drag the drone with them.** In the clip, one held D moves the drone off A, and it stays on D for 6 s, until another pad is held. Hold Time there is half a second, one beat at 120 BPM. Setting it in note lengths, starting at 1/2, is worth trying. Freeze and a longer Hold Time are the ways out. This is the one most likely to annoy him.
- **It may not be obvious.** Nothing on the device says "hold". He learns it from the page or by accident.
- **It's hard to stop.** The drone goes on after the song stops, and Feedback is the only way to end it.
- **The drone doesn't go low.** It holds from A2 up. E2 drifted off within about 10 s, so lower pads move up an octave, by our choice. Freezing it and pitching down an octave got within about a semitone at Density 80 %, but it was unreliable at 20 %, and frozen means it no longer changes.
- **Two engines at once.** On the build machine they came to roughly 3.3 % of a core, about the same as Plaits with 4 voices. With `feasibility.md`'s guess for the device, that's 13 to 20 % for each copy of the plug-in. Rough, and not the engineer's figure.
- **Level:** the drone measured about 20 dB louder than the strikes and needs matching.
- **Needs an engineer:** whether the shared output code can take two stereo sounds.
- **Unheard:** whether the two sit together. In the clip, each tap measured 2 to 6 dB above the drone at first. A chord over a drone will often clash.

**My view: keep it, and it's now the stronger of the two instruments,** if a clip shows the two sounds sit together. Sheet 3 is still the literal answer to what he asked.

## How it looks and feels

Sketch: `sheet.html`, card 4. Clip: `clips/4-both-at-once.mp3`. I haven't heard it; I can only read what it was made to do.

**The feel: a hurdy-gurdy.** One hand sets the floor, the other dances on it. Nothing has a mode, and every knob keeps its job.

| Moment | On the device | In the browser |
|---|---|---|
| Tap | no text | the pad's lamp goes green, and strings shake and fade |
| Planting | no text | an outline draws itself round the held pad; when it closes, the drone starts |
| Living | Feedback `90%` | that pad keeps its thick outline after you let go, and the strip loops under the strings |
| Moving | no text | the outline leaves one pad as it closes on the other |
| Locked | Freeze `On`, Feedback `Rev 90%` | the strip stops and the bar shuts; held pads no longer draw an outline |
| Freeze with no drone | `Waiting` | an empty strip, the bar raised |
| Too low | no text | the outlined pad shows the note that really sounds |

- **Green means held, outline means planted.** Two marks, two facts, and the site's green rule holds.
- **On the device, sound has to teach the hold.** The strike must still be ringing when the drone rises under it, so your hand connects the two. A gap between them would hide the gesture.
- **The two screens split drone and strikes.** The names have to say so by themselves, because nothing labels a screen.

**Pushback**
- **Half a second is a quarter note at 120 BPM,** so ordinary held notes would move the drone. I'd measure Hold Time in notes and start it at 1/2: one second at 120. The strike fills the wait. This goes straight at the risk most likely to annoy him.
- **`Size` and `Texture` don't say whose they are.** I'd use `Grain Size` and `GrainShape`: both fit in 10, and only the drone has grains. The sheet still shows the current names until the team agrees.
- **Ending the drone needs no new gesture.** I looked at "hold the same pad again to end it" and dropped it: a melody that repeats a long note would kill the drone. Feedback on page 1 is enough.
