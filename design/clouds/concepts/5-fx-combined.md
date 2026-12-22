# 5. Clowns FX, combined

Clowns FX is the owner's final name for the effect. Files 1 to 4 call it Clouds FX.

**Any hand can hold the sound: the knob, the strip, a pad, a cable or the clock.** Let go with all of them, and it's live again.

This is concept 1 with concept 2's AutoFreeze folded in, plus the strip and pads. His words: "I like all of these . What if the tougher controlled freeze? Or could we use a pad of it's in fx mode? I doubt it". Where this page differs from 1 and 2, this page is right.

**What he'd choose:** which way the strip works, below. Everything else follows.

## How it works

### Page 1: concept 1's, unchanged

| Freeze | Position | Size | Pitch | Density | Texture | Feedback | Mix |
|---|---|---|---|---|---|---|---|
| Off | 20 % | 50 % | 0 | 80 % | 60 % | 25 % | 60 % |

Page 2 starts with the other three hands: **AutoFreeze** (`Off`), **Pads** (`Freeze`) and **Strip** (`Find Spot`).

### One rule: if anything holds, it's held

| Hand | It holds | It lets go |
|---|---|---|
| **Freeze** knob | at `On` | at `Off` |
| **Pad** | while it's down | when it's up |
| **Strip** | away from its left end | back at the left end |
| **Freeze jack** | while Amt × source is 50 % or more | below that |
| **AutoFreeze** | in its own time | in its own time |

- **Hold always beats let go.** Turning one off does nothing while another still holds.
- **The first four beat AutoFreeze.** While any of them holds, AutoFreeze waits. When the last lets go, the cloud goes live until the next bar line, and then AutoFreeze carries on. In `Gaps`, you also hear the held cloud while you play.
- **Freeze says who's holding:** `On`, `Pad`, `Strip`, `Jack`, `Auto`, or `Off`. If several hold, it names the first in that order. Without this, a strip left halfway would look like a fault.
- **To keep a pad's or the strip's catch, turn Freeze on before you let go.** The knob takes over with no change in the sound.

**This isn't quite the module.** There, the button and the jack share one switch and the last move wins, so a falling gate lets go of a freeze you made by hand (`cv_scaler.cc`, `ui.cc`). Copying that would leave the knob reading `On` over a live cloud.

**One change from sheet 1:** a cable can hold, but it can't open what the knob holds. Opening on beat 1 and holding the rest is now `AutoFreeze 1 bar`.

### What you hear when it's held

**A hold starts at the last beat.** The module's 20 % lands wherever it lands, and that's often between hits. I pressed at 32 moments across the made-up beat and compared the held level. The live cloud was at −22 dBFS.

| Position 20 % means | Middle result | Quietest |
|---|---|---|
| the module's fixed spot | −34 dBFS | −52 |
| the start of the last beat | −25 dBFS | −31 |

So while it's held, whoever holds it, Position reads:

| 0 % | 20 % | 100 % |
|---|---|---|
| the newest sound | **the start of the last beat** | the oldest in memory, with the quiet parts skipped |

- "Last beat" means the last one that's at least half recorded. Press on beat 2 and you get beat 1.
- While it's live, Position is the module's own, as on sheet 1.
- **Letting go:** the held sound runs on for one grain, about an eighth of a second, and new sound takes over after about 0.2 s. It used to play what came before the hold for 0.3 s.
- **AutoFreeze `1/2` listens for half a beat, but never less than a quarter of a second.** Above 120 BPM it listens for a whole beat, or the new beat wouldn't be heard live.
- This replaces sheet 2's Position, so AutoFreeze starts on the downbeat without touching the knob.

### Memory: starts at 4 seconds

The module has about 1 second at best quality. Ours can hold about 4 at the same quality, tested clean. That's two bars at 120 BPM, so there's something to slide through. The module's own 1 second stays as a choice, and the lo-fi settings reach about 8. While it's live, 4 seconds should sound like 1, because Position keeps the module's reach (worked out, not compared).

### The strip: three ways

The strip runs left to right. In its **Mod** setting it stays where you leave it. In its **Pitch** setting it springs back when you lift.

**Director's ruling, round 2:** A is the start setting and B is a second one on the Strip knob. **C is cut after this round,** because it repeats AutoFreeze. It's here so you can see it.

| | **A. Find the spot** | **B. Touch to hold** | **C. How long (cut)** |
|---|---|---|---|
| Strip set to | Mod | Pitch | Mod |
| Left end or at rest | live | live | the AutoFreeze knob decides |
| Slide | it holds, and runs from newest to oldest, skipping the quiet parts | either way from the middle holds it; only the resting middle is live | `1/2`, `1 bar`, `2 bars`, `4 bars`, then stays |
| Lift | **still held** | **lets go** | the setting stays |
| Feels like | a finger on the tape | a momentary button | a gear lever |
| Good for | playing the held sound | quick stabs | builds and breakdowns |
| Catch | you must slide home to let go | no choice of spot, and the strip no longer bends pitch | the strip can't move Position |

**A, step by step**
1. The first fifth of the strip is live, so you can let go without looking.
2. Touch anywhere past it. The sound holds, at a spot that depends on where you touched.
3. Slide. Just past the left end is the newest sound; the right end is the oldest. The strip covers everything held, with the quiet parts cut out.
4. Lift. It stays. Slide to the left end to let go.

While the strip holds, it sets the spot and the Position knob waits. If the Freeze knob takes over, the spot stays until you turn Position.

**Does sliding always find sound?** Now it does. I tried 5 patterns, from a busy beat to a kick and snare to a held chord, at 5 tempos from 75 to 174 BPM, with 4 press moments each and 10 places along the strip. "Lost" means more than 15 dB below the live cloud.

| | Lost | Middle | Worst tenth |
|---|---|---|---|
| Before: last beat to oldest, 1 s | 37 % | −9 dB | −34 dB |
| Longer memory alone, 4 s | 37 % | −10 dB | −31 dB |
| Quiet parts skipped, 1 s | 1 % | −4 dB | −8 dB |
| **Quiet parts skipped, 4 s** | **0 %** | **−4 dB** | **−8 dB** |
| Quiet parts skipped, 8 s lo-fi | 0 % | −6 dB | −11 dB |

- "Quiet" means more than 9 dB below the loudest spot held. It holds at Sizes 25 % and 75 % too.
- Snapping to hits was tried and dropped. It lost 7 to 14 %, and at 1 s there were often only two hits to choose from.

**I recommend A.** The strip still moves Position, as on Rings. The difference is that here it sets the spot itself and doesn't add to the knob, because adding could never reach the newest sound. B breaks a rule he knows from Plaits and Rings, that bending moves pitch. C is the most different, and overlaps the AutoFreeze knob. Its `4 bars` takes 8 seconds a round at 120 BPM, so you set it and wait.

**The Strip knob** can hold more than one: `Find Spot` (the start), `Touch`, and `Position`, which is exactly what Rings does. If C ever comes back, its setting is called `Timing`. As on Rings, picking Strip as a source on any jack switches this job off. In `Touch`, that goes for Bend.

### The pads

**Any pad holds while it's down.** That's what a gate into the module's Freeze jack does, and in a pattern the note's length is the hold's length.

| Pads | What a note does |
|---|---|
| **`Freeze`** (starts here) | holds until the last pad is up |
| `Latch` | first hit holds, next hit lets go |
| `Play` | sets the pitch and fires a grain, as notes set the pitch and strum on Rings FX |
| `Off` | nothing, except as a source for jacks |

- **Every note does the same,** so there's no special pad to remember.
- **Hold and pick the spot:** set the Position input's source to Note. Each pad then holds a different spot. Use Keyboard mode.
- **`Latch` isn't the start** because in a loop with an odd number of hits, it flips every time round.
- **I left out "tap to latch, hold for momentary".** A short note in a pattern would latch by accident.
- **Very short hits do little.** A 1/32 note is shorter than one grain at Size 50 %, so it leaves a blip and not a hold. No jump at press or release was bigger than the playing's own (measured, not heard).

### The two set-ups

| | **Own Sound, first slot** | **Insert after an instrument** |
|---|---|---|
| How | Clowns FX sits alone in a Sound, and other Sounds are sent into it | Clowns FX is the next plug-in on the same Sound |
| Pads | **should reach it.** In Group mode one pad of the kit is Freeze, beside the drums. In Keyboard mode all 16 are. | go to the instrument |
| Strip | probably follows the pads | probably goes to the instrument |
| Still works | everything | knobs, AutoFreeze, `Gaps`, LFOs and Follower on the jacks |

He doubted a pad would work in effect mode. **As an insert he's probably right. In its own Sound it should.** None of this has been tried on the device.

**If neither reaches the effect anywhere,** nothing is lost from concepts 1 and 2. Every job still works from the knobs, the clock and the jacks. Pads and Strip sit on page 2 doing nothing, and Freeze never reads `Pad` or `Strip`. We'd then remove both.

### States

| State | Freeze reads | You hear |
|---|---|---|
| Live | `Off` | your sound, clouded |
| Held | `On`, `Pad`, `Strip` or `Jack` | the last beat, held. The strip picks its own spot. Feedback adds reverb and reads `Rev 25%`. |
| Freezing in time | `Auto` | live for one beat, then held |
| Hand over AutoFreeze | the hand's name | that catch stays |
| Just let go | whoever's left, or `Off` | the held sound for about an eighth of a second, then live |
| Hand off, AutoFreeze on | `Auto` | live until the next bar line |
| Held with nothing caught | `Waiting` | nothing; the next sound is caught. Letting go first cancels it. |
| Alive | `Off`, Feedback high | it carries on without you. Our code levels it. |
| Change held back | `Unfreeze>` beside the changed knob | the same sound, until nothing holds |
| Song stops, pad down | `Off` once the note ends | live |
| Reopened with Freeze `On` | `On` | the caught sound comes back |
| Reopened after a pad or strip hold | `Off` | live. A project doesn't remember where a finger was. |

### Later pages

- **2:** AutoFreeze, Pads, Strip, Mode, Memory, Reverb, Grain Pan, Input.
- **3:** envelope, LFO Phase and note settings.
- **4 to 7:** the eight inputs.
- **8:** Random Mod, and what no longer fits on 2 and 3.

**If the device only shows page 1,** Patch replaces Texture, as on sheet 1. Its list includes freezing each bar and `Gaps`. Pads and Strip still work, because they start switched on.

### Jobs

| | |
|---|---|
| Covers | 1, 2, 3, 4, 8, 9, 10, 11, 12 |
| Better than 1 and 2 | 2 (four hands, and a hold that lands on a beat) and 4 (no cable needed) |
| Only with AutoFreeze off | 3, carrying on by itself |
| Doesn't cover | 5, 6 and 7, which belong to the instrument |

### Risks, and what's unproven

- **Pads and strip are a bet.** NI's manual says notes go to a Sound's first plug-in. That the strip follows is our guess.
- **The strip can be forgotten.** In A it holds until you slide home. The word `Strip` is the only clue, and test 4 asks whether the device redraws it.
- **Skipping quiet parts skips quiet music.** A soft chord under loud drums can fall below the line, and the strip then can't reach it. The 9 dB needs setting by ear.
- **At 1 second the strip is short.** A slow, sparse beat can leave nothing but silence in memory: 5 % lost in that one pattern.
- **A frozen 4 seconds adds about half a megabyte to a project,** against 131 KB for 1 second. The size has to be settled before anyone saves a project.
- **It's a lot of ways to do one thing.** The single rule is what keeps it one idea. If he can't say which hand is holding, cut to the knob, pads and AutoFreeze.
- **The last-beat rule needs the beat.** With no song position from the device, it would count from an arbitrary point.
- **Measured in Granular only,** with sheet 1's knobs. Nobody has heard it, and concept 2's clip uses the old Position.

**Quick device test, before building:** Rings FX already reads notes and the strip.
1. Put it in the first slot of its own Sound. Set Strum to `Off` and send a sound in. Does a pad strum it, in Group mode and in Keyboard mode?
2. Does the strip move the sound, in Mod and in Pitch?
3. Repeat both with Rings FX after an instrument.

## How it looks and feels

Sheet: `sheet-2.html`. Clips: `clips/5a.mp3`, `5b.mp3`, `5c.mp3`, one per strip way. I haven't heard them; the labels on the page come from `clips/README.md`.

**The feel: grab it.** The player should never think about modes. They think "hold that", and use whichever hand is free.

**How it's drawn, everywhere.** Three rows on one time line: your loop, who's holding, the cloud. A black bar means holding. That picture replaces the jam's words wherever he sees it.

| Moment | On the device | In the browser |
|---|---|---|
| Live | Freeze `Off` | the strip of memory slides; no black bar |
| Held by one hand | Freeze names it: `Pad`, `Strip`, `On` | the strip stops; one black bar, labelled with the same word |
| Held by two | the first name in the order | two bars, one above the other. The cloud stays put until the last one ends. |
| Handing over to Freeze | `Pad`, then `On` | the bars overlap; nothing else changes |
| Just let go | the hand's name clears | the old marks go grey and thin out as new ones arrive, over about 0.2 s |
| Freezing in time | `Auto` | bars appear by themselves, in time |
| Waiting | `Waiting` | an outlined bar, not filled |

- **Green stays the finger, black is the hold.** A pad's lamp is green while it's down, as on the rest of the site.
- **The browser's touch strip draws the chosen way on itself:** a live end and the memory for `Find Spot`, two shaded halves with a live middle for `Touch`.
- **In `Find Spot`, draw the memory with its quiet parts already cut out,** so what's under the finger is what sounds.
- **Moving the strip should glide between spots,** not step. On the device, the held sound is the finger's only feedback.

**After the director's round 2 rulings**
- **A is the one to start on.** Its live end is a fifth of the strip, so he can hit it without looking.
- **B: both halves hold.** Only the resting middle is live. It stays as another value on the Strip knob.
- **C is cut after this round:** it repeats the AutoFreeze knob. He still sees it, marked "We'd leave this one out". On the page it's called Timing.
- **The question for him is which way the strip starts on,** not which one he gets. The Strip knob switches between them.
- **Fingers are drawn left to right,** as small strips, one per beat. A filled dot is the finger; an open dot is where the strip stays after he lets go.
- **"The spot" is explained once:** Position picks which moment of the memory you hear.

**The name.** Clowns FX. The sound it makes is still a cloud; I have no better word, and "Clowns makes clouds" explains itself.
