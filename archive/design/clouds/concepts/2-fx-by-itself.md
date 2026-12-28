# 2. Clouds FX, by itself

**It catches one beat, holds it for the rest of the bar, and does it again.** One of two choices for the effect; the other is sheet 1.

## How it works

### Page 1

| Freeze | Position | Size | Pitch | Density | AutoFreeze | Feedback | Mix |
|---|---|---|---|---|---|---|---|
| Off | 0 % | 50 % | 0 | 80 % | 1 bar | 25 % | 60 % |

It's sheet 1's page with **AutoFreeze** in place of Texture, which moves to page 2.

**AutoFreeze:** `Off · 4 bars · 2 bars · 1 bar · 1/2 · Gaps`

### What happens when you play it

1. **Load it on a drum loop.** On beats 2 to 4, beat 1 hangs there as a wash. The original keeps playing underneath.
2. **Next bar,** the old wash runs on for about an eighth of a second, then lets go. For the rest of beat 1 the cloud is live, about a quarter of a second behind you, while the new beat is caught. On beat 2 it holds that one.
3. **Turn Position.** 0 % is the first instant of the caught beat: the kick. Turn up to move later in the beat. Later is usually quieter: about 10 dB at 25 % in the clip, 30 dB at the end.
4. **Turn Freeze on.** This moment stays, however long, and AutoFreeze waits. Turn it off, and AutoFreeze carries on at the next bar.
5. **Turn AutoFreeze to `Gaps`.** The cloud is silent while you play. Stop for one beat, and the last beat you played hangs in the air until you play again.
6. **Turn AutoFreeze to `Off`.** Now it works like sheet 1, with Texture on page 2. Position means what it means there: 0 % is the newest sound, and up goes further back. Sheet 1 starts at 20 %, so this cloud sits closer to the beat.

A new time takes over at the next bar line. `Off` and `Gaps` act at once.

### States

| State | You see | You hear |
|---|---|---|
| Listening | Freeze `Auto` | the end of the old wash, then the live cloud, for one beat. At `1/2`, half a beat. |
| Holding | Freeze `Auto` | that beat as a steady wash |
| Stays | Freeze `On` | the same wash until you turn it off |
| Gaps, you play | Freeze `Auto` | only the original. **At Mix 100 % that's silence.** |
| Gaps, you stop | Freeze `Auto` | after one beat of quiet, the last beat you played, held |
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
| **The starting setting could be nearly silent.** With the module's Position at 20 %, it held a hat at 120 BPM. At 90 BPM it held the gap between hits, at −51 dBFS. | With AutoFreeze on, Position is measured across the caught beat, and starts on the downbeat. Worked out that way, it held the kick at −20 dBFS at every tempo I tried, 70 to 174 BPM. |
| **Beat 1 replayed the old catch, then dropped 15 to 20 dB** (found by rendering the clip). | Our code uses one Position to listen and another to hold. Listening, it stays near the live sound. Beat 1 now plays the new chord, and the deepest dip is about 7 dB below the wash. |
| **100 % put the cloud a second behind** with AutoFreeze off. | The downbeat is now 0 %, which also works with AutoFreeze off. |
| **`Gaps` recorded the silence it was waiting through.** | The memory shuts the moment you go quiet and opens with the next sound. You only hear the cloud once the quiet has lasted a beat. |
| **It listened too long.** A quarter of 4 bars is a whole bar, more than the memory holds, so beat 1 was lost. | It always listens for one beat, whatever the length. |
| **`1/4` didn't hold one hit.** Every Position gave a mix of kick and snare. | `1/4` is gone. |
| **Freeze did nothing** unless the knob was set to Hand. | Freeze always means "this stays". `Hand` becomes `Off`. |

### Risks, and what's unproven

- **It holds a wash, not a rhythm.** In the clip, the level in beats 3 and 4 moved by 4 to 8 dB, and not in time with the beat. So it won't sound like a stutter. It may sound like a pad that restarts every bar.
- **It won't develop.** If every bar of the loop is the same, every wash is too. And while it's freezing in time, Feedback can't keep a cloud alive: with Feedback at 95 %, it died after the loop stopped, where plain Clouds went on.
- **It's one knob away from sheet 1.** Both have the same engine and the same later pages. What he's choosing is what's on page 1 and what it does when loaded. If he likes both, AutoFreeze can sit on page 2 of sheet 1.
- **Slow songs:** below about 70 BPM the first instant of a beat no longer fits the best-quality memory. It then needs to listen for half a beat.
- **Big Sizes blur it.** The grain length sets how long the old wash runs on and how far the live cloud trails. At Size 100 % a grain is half a second, a whole beat at 120 BPM.
- **`Gaps` works in one made-up example.** The hold stayed within about 2 dB, and about 10 dB quieter than the playing. Real playing with uneven rests is untested.
- **Not tested:** splitting the listening and holding Positions outside Granular, other Sizes, and the reverb swelling as it opens and closes.
- **Not known:** whether the device sends song position to an effect. Without it, the bar line would be a guess.

**My view: it survives, because every fix is outside Mutable's code and the clip now does what this page says.** It's still the weaker of the two. If the wash sounds dull, cut it as a separate choice and put AutoFreeze on page 2 of sheet 1. `Gaps` is worth keeping either way.

## How it looks and feels

Sketch: `sheet.html`, card 2. Clip: `clips/2-fx-by-itself.mp3`. I haven't heard it; I can only read what it was made to do.

**The feel: hands off.** A light on a timer. You set how often, then play something else. The pleasure is the moment each bar lets go and catches again.

| Moment | On the device | In the browser |
|---|---|---|
| Listening | Freeze `Auto` | the strip slides for one beat; that beat is filled in on a row of beats under it. The old marks run on for a moment, then new ones appear just behind the sound coming in. |
| Holding | Freeze `Auto` | the strip stops, the bar shuts, and the row counts through the empty beats |
| Stays | Freeze `On` | the row of beats stops counting |
| Gaps, you play | no change | the strip slides, with no cloud marks under it |
| Gaps, you stop | no change | the bar shuts, and marks show the cloud reading from before the silence |

- **The text stays `Auto` throughout.** Text flipping every beat would be noise, and the ear already knows.
- **The row of beats is this concept's one extra picture.** It also shows a player when the bar line is wrong.
- **Turning AutoFreeze** should take effect at the next bar line, so it never cuts in halfway. Turning it to `Off` or `Gaps` can act at once.

**Pushback**
- **I'd cut this as a separate choice** and put AutoFreeze on page 2 of concept 1. It holds a wash, that wash repeats if the loop does, and the setting stops alive, which is the best thing the module does by itself. It costs Texture and, on a one-page device, everything else.
- **What would change my mind:** a one-page device, or a clip where beat 1 letting go feels like breathing.
- **`Gaps` is the livelier half.** If it stays a choice, I'd draw it first. It's the only setting that answers the player.
