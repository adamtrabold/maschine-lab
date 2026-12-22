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
| Too low | no text | pads below C3 strike at their own pitch, but the drone grows an octave or more up |
| `Drone>Para` at 0 % | the value | only the drone. Taps are silent; holds still move it. |
| Song stopped | no change | the drone goes on. Feedback is how you stop it. |
| Reopened | as you left it | a locked drone comes back. A living one doesn't, until a pad is held. |

### Later pages

- **2:** Hold Time, Reverb, the drone's Position, Grain Pan, Drive, Tune, Bend, Key Follow. The drone's Density isn't a normal knob, because its middle is silent.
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

- **Long notes in a melody drag the drone with them.** Freeze and a longer Hold Time are the ways out. This is the one most likely to annoy him.
- **It may not be obvious.** Nothing on the device says "hold". He learns it from the page or by accident.
- **It's hard to stop.** The drone goes on after the song stops, and Feedback is the only way to end it.
- **The drone doesn't go low.** It holds from C3 up and is lost below about G2. Freezing it and pitching down an octave got within about a semitone at Density 80 %, but it was unreliable at 20 %, and frozen means it no longer changes.
- **Two engines at once.** On the build machine they came to roughly 3.3 % of a core, about the same as Plaits with 4 voices. With `feasibility.md`'s guess for the device, that's 13 to 20 % for each copy of the plug-in. Rough, and not the engineer's figure.
- **Level:** the drone measured about 20 dB louder than the strikes and needs matching.
- **Needs an engineer:** whether the shared output code can take two stereo sounds.
- **Unheard:** whether the two sit together at all. A chord over a drone will often clash.

**My view: keep it, and it's now the stronger of the two instruments,** if a clip shows the two sounds sit together. Sheet 3 is still the literal answer to what he asked.

## How it looks and feels

