# 1. Clouds FX, by hand

**You freeze it, and you can patch anything into it.** One of two choices for the effect; the other is sheet 2.

## How it works

### Page 1

| Freeze | Position | Size | Pitch | Density | Texture | Feedback | Mix |
|---|---|---|---|---|---|---|---|
| Off | 20 % | 50 % | 0 | 80 % | 60 % | 25 % | 60 % |

The first four choose the moment, the last four what becomes of it. Values are starting points to tune by ear.

### What happens when you play it

1. **Load it on a sound.** It's a cloud already, with nothing touched.
2. **Turn Freeze on.** The last second is held, and the new sound stops going in. You still hear the original through Mix.
3. **Turn Position, Size, Pitch and Texture.** You move around inside that second.
4. **Turn Freeze off.** New sound comes in.
5. **Turn Feedback up, then stop playing.** The cloud carries on alone and slowly changes. Feedback down kills it in under a second.
6. **Patch Freeze to an LFO** (page 4). It opens on beat 1 and holds the other three.

### States

| State | You see | You hear |
|---|---|---|
| Open | Freeze `Off` | your sound, clouded |
| Kept | Freeze `On`, Feedback `Rev 25%` | one moment, held. Feedback now adds reverb; that's how the module works. |
| Alive | Freeze `Off`, Feedback high | it carries on without you |
| Waiting | Freeze `Waiting` | nothing has come in yet; the next sound is caught |
| Change held back | `Unfreeze>` | the same sound. Changing Memory, or going into or out of Spectral, would erase it, so the change waits. |
| Refilling | no text | a gap of up to about 1.6 s after one of those changes |
| Reopened | as you left it | if it was saved frozen, the caught sound comes back |

### Later pages

- **2:** Mode (Granular, Stretch, Loop, Spectral), Memory, Reverb, Grain Pan and other set-up.
- **3:** envelope and note settings.
- **4 to 7:** eight inputs, two to a page. Each has its own source, amount, shape and rate. `Gaps` is a source, so freezing when you stop playing is a patch.
- **8:** Random Mod.

**If the device only shows page 1,** Patch replaces Texture. Each choice loads a whole setup, mode included.

### Jobs

| | |
|---|---|
| Covers | 1, 2, 3, 4, 8, 9, 10, 11, 12 |
| Weak spot | 4, moving in time, needs a cable on page 4 |
| Doesn't cover | 5, 6 and 7, which belong to the instrument |

### Draws on

From the jam: Tide's hold in time, now a cable; Alive; a jack for every input; answering, now a patch.

### Risks, and what's unproven

- **It may be just the module's panel on knobs.** What's new is the inputs, the frozen sound that comes back with the project, and the states above. The inputs start on page 4.
- **Alive is easy to miss.** In Granular it needs Density near either end and Pitch at 0. In the middle of Density it goes silent.
- **Stretch depends on a fix** that's still being tested. If it fails, Stretch leaves the list.
- **Spectral is lumpy.** One calculation is estimated at 55 to 85 % of an audio buffer on the device.
- **Unheard:** all starting values.

## How it looks and feels

