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
| Kept | Freeze `On`, Feedback `Rev 90%` | the drone, still. Pads then move its pitch, but only roughly. |
| Can't live | no text | with Feedback below about 60 % or Density in the middle, the note dies while you hold it |
| Too low | no text | pads below C3 play the drone an octave or more up |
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
- **The drone doesn't go low.** Notes hold from C3 up and are lost below about G2.
- **Two knobs can break a sound at the end of their range** and need limits. In Drone, Texture above about 75 % pulled the note off pitch. In Parasites, Position at 100 % makes the strike zero length, so there's no sound (read in the code, not run).
- **Pads over a frozen drone may not be worth offering.** Pitched down an octave at Density 20 %, where Drone starts, two of four notes came out nowhere near the target. At 80 % they were within about a semitone.
- **Level:** the drone measured about 20 dB louder than Parasites. They must be matched.
- **Processor:** Parasites cost about six times as much as Granular in a rough test, near Plaits with 4 voices. Only one sound runs at a time.
- **Needs an engineer:** two sets of settings behind one set of knobs, and how they're saved.
- **Unheard:** the half-second handover. There are clips of Parasites and of the drone, but not of this playing.

## How it looks and feels

