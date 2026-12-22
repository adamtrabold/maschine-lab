# 3. Clouds, pick a sound

**One knob picks what the pads play: Parasites, a struck chord, or Drone, a note that grows while you hold it.** One of two choices for the instrument; the other is sheet 4.

Parasites here means **Resonestor**, one mode of the Parasites mod. It isn't Mutable's own Clouds.

## How it works

### Page 1

`Freeze · Position · Size · Sound · Density · Texture · Feedback · Reverb`

It's the effect's page with Sound in place of Pitch and Reverb in place of Mix. Sound starts on `Parasites`.

| Knob | Parasites | Start | Drone | Start |
|---|---|---|---|---|
| Freeze | protects the last note | Off | keeps the sound | Off |
| Position | how the strike sounds | 50 % | where in the memory it reads | 30 % |
| Size | the chord | `Major` | grain length | 50 % |
| Density | how long it rings | 85 % | how thick | 20 % |
| Texture | dark to narrow | 45 % | grain shape | 50 % |
| Feedback | overtones | 0 % | whether the note lives | 90 % |
| Reverb | staggers the chord's notes | 20 % | reverb | 20 % |

Each sound keeps its own settings, and the value says the job: `Major`, `Ring 85%`, `Harm 40%`.

### What happens when you play it

**Parasites**
1. Hit a pad. A string or chord rings and fades. Holding makes no difference.
2. Hit another. Two notes can ring at once; a third takes over the oldest.
3. Turn Freeze on. The last note is protected while you play others over it. It still fades.

**Drone**
1. Hold a pad. The note is there at once and reaches full level in about a second.
2. Let go. It drops away in under half a second.
3. Hold a pad, then another. The sound dips for about half a second and comes back as the new note. It doesn't go silent.
4. Turn Freeze on, or Latch on page 2. The note stays without your hand: still with Freeze, changing with Latch.

**Switching.** The sound you leave fades quickly and stops. Its settings wait, and so does anything frozen in it.

### States

| State | You see | You hear |
|---|---|---|
| Ringing | Sound `Parasites` | a note fading |
| Protected | Freeze `On` | the last note under the new ones |
| Growing, living | Sound `Drone` | the held note |
| Handing over | no text | a dip, then the new note |
| Kept | Freeze `On`, Feedback `Rev 90%` | the drone, still. Pads don't move it. |
| Can't live | no text | with Feedback below about 60 % or Density in the middle, the note dies while you hold it |
| Too low | no text | pads below A2 play the drone an octave or more up, so a low E2 sounds as E3 |
| Reopened | as you left it | a frozen drone comes back. A living one needs a pad. |

### Later pages

- **2:** Latch, Drone's mode (Granular or Spectral), Memory, Grain Pan, Drive, Tune, Bend, Key Follow.
- **Then** the envelope, the inputs and Random Mod, as on the effect.
- **Last page:** Parasites' own stereo knob, or his A > B and Spread. That's a separate question for him.

**If the device only shows page 1,** Patch replaces Texture, as on the effect.

### Jobs

| | |
|---|---|
| Covers | 5, 6, 7, 8, 9, 10, 11, 12 |
| Weak spot | 6: it's one or the other, never together |
| Doesn't cover | 1 to 4, which belong to the effect |

### Draws on

His words: "both parasites and drone iptions". From the jam: two sounds, one switch; the pad choosing the drone's note.

### Risks, and what's unproven

- **It may feel like two plug-ins in one box.** Six of the eight knobs keep their name and change their job.
- **The drone doesn't go low.** Notes hold from A2 up. G2 held at Density 20 % but not at 80 %, and E2 drifted off within about 10 s. So lower pads move up an octave, by our choice.
- **Two knobs can break a sound at the end of their range** and need limits. In Drone, Texture above about 75 % pulled the note off pitch. In Parasites, Position at 100 % makes the strike zero length, so there's no sound (read in the code, not run).
- **Parasites' own note is weak.** In all four strikes in the clip, the loudest part was an overtone, one to three and a half octaves above the pad.
- **Level:** the drone measured about 20 dB louder than Parasites. They must be matched.
- **Processor:** Parasites cost about six times as much as Granular in a rough test, near Plaits with 4 voices. Only one sound runs at a time.
- **Needs an engineer:** two sets of settings behind one set of knobs, and how they're saved.
- **Unheard:** all of it. The clip shows the handover: a dip of about 6 dB, back in under a second.

## How it looks and feels

Sketch: `sheet.html`, card 3. Clip: `clips/3-pick-a-sound.mp3`, the same four pads on each sound. I haven't heard it; I can only read what it was made to do.

**The feel: one box, two materials.** Parasites is something you hit. Drone is something you lean on. The same hand should feel the difference on the first pad.

| Moment | On the device | In the browser |
|---|---|---|
| Parasites, ringing | knobs read `Major`, `Ring 85%`, `Harm 0%` | a string per note of the chord, shaking less as it fades; at most two chords |
| Protected | Freeze `On` | the last chord's strings stay drawn thicker under the new ones |
| Drone, living | knobs read plain percentages | the moving strip with its loop, as on the effect; the held pad's lamp is green |
| Handing over | no text | the loop thins, the pad's lamp changes, the loop thickens |
| Kept | Freeze `On`, Feedback `Rev 90%` | the strip stops and the bar shuts |
| Can't live | no text | the loop breaks: a gap in the line |
| Too low | no text | the pad shows the note that really sounds, for example `E3` on an E2 pad |

- **Switching Sound changes the kind of picture,** strings to strip, so nobody thinks one sound has just been altered.
- **Texts carry the job, never the name.** They must be right the moment Sound is turned. If the device doesn't redraw the other knobs, they'll be stale until touched. That hurts this concept more than any other, because six knobs change at once.

**Pushback**
- **Cut pads over a frozen drone.** Two of four notes missed at the starting Density. Freeze should mean "keep this, hands off", and pads shouldn't move it. Then the page has nothing to apologise for.
- **The risk is real:** two sounds behind one set of names. It's the literal answer to his words, though, so he should see it.
