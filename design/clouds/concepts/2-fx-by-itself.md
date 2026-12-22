# 2. Clouds FX, by itself

**It catches one beat, holds it for the rest of the bar, and does it again.** One of two choices for the effect; the other is sheet 1.

## How it works

### Page 1

| Freeze | Position | Size | Pitch | Density | AutoFreeze | Feedback | Mix |
|---|---|---|---|---|---|---|---|
| Off | 100 % | 50 % | 0 | 80 % | 1 bar | 25 % | 60 % |

It's sheet 1's page with **AutoFreeze** in place of Texture, which moves to page 2.

**AutoFreeze:** `Off · 4 bars · 2 bars · 1 bar · 1/2 · Gaps`

### What happens when you play it

1. **Load it on a drum loop.** On beat 1 you hear the live cloud. On beats 2 to 4 that beat hangs there as a steady wash. The original keeps playing underneath.
2. **Next bar,** it lets go, catches the new beat 1 and holds that.
3. **Turn Position.** 100 % is the first instant of the caught beat: the kick. Turn down to move later in the beat, for example to a hat.
4. **Turn Freeze on.** This moment stays, however long, and AutoFreeze waits. Turn it off, and AutoFreeze carries on at the next bar.
5. **Turn AutoFreeze to `Gaps`.** The cloud is silent while you play. Stop, and what you just played hangs in the air until you play again.
6. **Turn AutoFreeze to `Off`.** Now it's sheet 1.

### States

| State | You see | You hear |
|---|---|---|
| Listening | Freeze `Auto` | the live cloud, for one beat. At `1/2`, half a beat. |
| Holding | Freeze `Auto` | that beat as a steady wash |
| Stays | Freeze `On` | the same wash until you turn it off |
| Gaps, you play | Freeze `Auto` | only the original. **At Mix 100 % that's silence.** |
| Gaps, you stop | Freeze `Auto` | the last thing you played, held |
| The loop stops | no change | in the timed settings it catches silence, so the cloud fades out by itself |
| Nothing caught yet | Freeze `Waiting`, only when set to `On` | nothing |
| Song stopped | no change | it keeps time at the project's tempo |
| Reopened | as you left it | if Freeze was `On`, the caught sound comes back |

`Waiting`, `Unfreeze>` and refilling are the same as sheet 1.

### Later pages

- **2:** Texture comes first, then Mode, Memory, Reverb and the rest.
- **3 to 8:** the same as sheet 1. The Freeze input still works alongside AutoFreeze: it's frozen if either says so.

**If the device only shows page 1,** this is the concept that keeps its main idea. But there's no room left for Patch, so you'd lose the other modes and all patching.

### Jobs

| | |
|---|---|
| Covers | 1, 2, 4, 8, 9, 10, 11, 12 |
| Only with AutoFreeze off | 3, carrying on by itself |
| Doesn't cover | 5, 6 and 7, which belong to the instrument |

### Draws on

From the jam: Tide, answering, and the director's "it freezes in time".

### What I changed from the director's version, and why

I ran it on a made-up drum loop: kick, snare and hat at different pitches, Granular, best quality. These are measurements; nobody has listened.

| Problem | Change |
|---|---|
| **The starting setting could be nearly silent.** With the module's Position at 20 %, it held a hat at 120 BPM. At 90 BPM it held the gap between hits, at −51 dBFS. | Position is measured across the caught beat, and starts on the downbeat. Worked out that way, it held the kick at −20 dBFS at every tempo I tried, 70 to 174 BPM. |
| **It listened too long.** A quarter of 4 bars is a whole bar, more than the memory holds, so beat 1 was lost. | It always listens for one beat, whatever the length. |
| **`1/4` didn't hold one hit.** Every Position gave a mix of kick and snare. | `1/4` is gone. |
| **Freeze did nothing** unless the knob was set to Hand. | Freeze always means "this stays". `Hand` becomes `Off`. |

### Risks, and what's unproven

- **It holds a wash, not a rhythm.** With 1 bar at 120 BPM, the level stayed within about 4 dB from beat 3 on, with no sign of the groove. So it won't sound like a stutter. It may sound like a pad that restarts every bar.
- **It won't develop.** If every bar of the loop is the same, every wash is too. And while it's freezing in time, Feedback can't keep a cloud alive: with Feedback at 95 %, it died after the loop stopped, where plain Clouds went on.
- **It's one knob away from sheet 1.** Both have the same engine and the same later pages. What he's choosing is what's on page 1 and what it does when loaded. If he likes both, AutoFreeze can sit on page 2 of sheet 1.
- **Slow songs:** below about 70 BPM the first instant of a beat no longer fits the best-quality memory. It then needs to listen for half a beat.
- **Not tested:** `Gaps`, Position across the beat outside Granular, and the reverb swelling as it opens and closes.
- **Not known:** whether the device sends song position to an effect. Without it, the bar line would be a guess.

**My view: keep it, but as the weaker of the two unless the clip surprises us.** Kill it if the held wash sounds dull on a real loop.

## How it looks and feels

