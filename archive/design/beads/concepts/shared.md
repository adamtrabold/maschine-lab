# Shared by all three concepts

By the product designer (systems), 2026-12-21. Everything here is the same in Kit, Hold and Grid. *Unproven* = needs the device or the builder. Default values are starting points, to be set by ear.

## The three, side by side

| | **Kit** | **Hold** | **Grid** |
|---|---|---|---|
| Beads is | a box of 16 pieces | a sustain pedal for any sound | a ruler laid over the last few beats |
| A pad picks | **which piece** | **when to catch**, and at what pitch | **how long the repeat is** |
| Works fully without pads reaching effects | no | partly | nearly all of it |

**String isn't one of the three.** Job 12 needs a playable page whichever concept wins, and String alone would leave the Maschine+ with nothing new. So it's shared, below. **Grid takes its place**, grown from the director's tide-table idea, because it asks the least of the untested device.

## Structure
- **Two plug-ins:** Beads FX (grains and delay) and Beads (the synth). A rest in a loop can't turn one into the other.
- **Six pages.** Pages 1–2 are in each concept. Page 2 sits under page 1, column by column where it can. Page 3 is leftovers. Pages 4–6 are the jacks.
- **No Random Mod** (his answer), and no A > B or Spread (Beads' outputs are an ordinary stereo pair).
- **Osc>Grains** is the module's Dry/Wet on the synth: steady tone at 0%, grains at 100%.

## Seed: what starts a grain

| Value | What it does |
|---|---|
| `Free` | Grains run by themselves; Density sets the rate. On the synth this drones, as the module does. |
| `Clock` | In time; Density left divides, right sets the chance. On the synth, only while a pad is down. |
| `Hits` | One grain per press. We send the engine Density's middle, so the knob can stay where it is. |
| `Rolls` | Grains for as long as a pad is down, at Density's rate. |

Grid replaces `Clock` with the rates themselves and has no `Rolls`.

## Jacks (pages 4–6)
- **Time (Wave on the synth), Size, Shape, Pitch:** `Src`, `LFO`, `Rate` each (`Time Src`, `Time LFO`, `Time Rate`). The amount is already on page 2. It says `LFO`, not `Shape`, because Beads has its own Shape.
- **Density:** `Dens Src`, `Dens Amt`, `Dens LFO`, `Dens Rate`.
- **Freeze:** `Frz Src`, `Frz LFO`, `Frz Rate`. Held while the source is in its upper half.
- **One spare:** `Mod Target` (Feedback, Dry/Wet or Reverb; on the synth Bank, Osc>Grains or Reverb), `Mod Src`, `Mod Amt`, `Mod LFO`, `Mod Rate`.
- **Sources:** Random, Off, ADSR, LFO, Note, Strip, Bend, Velocity, Pressure, plus Follower on the FX. The first four jacks start on `Random`, the rest on `Off`.
- **What Amt does,** as on the module. On `Random`: right is even randomness, left is mostly small changes. With a source: right is how much of it, left lets it control how *much* randomness.
- **Exception, synth Pitch:** the module's knob there only adds randomness, so we scale the source ourselves.
- A hand control's default job switches off once you pick it as a source, as on Plaits.

## Chords
Beads has one pitch, so each new grain takes the next held note and the steady tone follows the last one. *Waiting on his answer; "last note only" is the fallback.* The ADSR shapes only the steady tone, so grains and reverb ring on.

## States

| State | What happens | What you see |
|---|---|---|
| Live | Recording. Dry passes through. | Freeze: `Live` |
| Held | Recording stops. Dry still passes, so use Dry/Wet 100% to hear the catch alone. Feedback does nothing. | `Held`. A freeze from a jack doesn't show on the device; the page shows it. |
| Delay | Size at the very top for 1.5 s, with a dip in the sound. Size Amt becomes a filter. | Size: `Delay` |
| Silent middle | Density's middle starts no grains in Free and Clock. It's never a default. | Density: `None` |
| Quality change | Wipes the recording; Time finds silence until it refills. While Held it waits until you let go. | `Digital 4s` · `Vintage 8s` · `Tape 11s` · `Worn 16s` (stereo) |
| Reopen, Held | Settings and catch return, with the catch's Quality. | `Held` |
| Reopen, Live | Settings return, the recording starts empty. In Delay, the first 1.5 s are grains unless the builder can hide that. | `Live` |

*Unproven:* Maschine accepting a 784 KB save. If it refuses, a Held project reopens as `Live`, so the text doesn't lie, and job 11 fails.

## Fallbacks
- **Page 1 only:** a `Patch` knob takes Shape's slot, and each setup brings its own Shape. On the synth, Bank also takes a slot, named per concept. Quality stays on Digital. If Macros reach later pages, none of this is needed.
- **No pads into effects:** the synth isn't affected. Each concept gives its FX answer.
- **Ask with device test 3:** when pads do reach an effect, do they also play the Sound's own instrument? If so, the FX needs its own Sound, fed from the loop's.

## The web page: the String
One line is the recording, newest at the **right**, so Kit's pieces read 1 to 16 left to right, and every grain is a bead drawn from the engine's real ones. **You play it:** drag along for Time, stretch a bead for Size, lift it for Pitch. Pads work from touch and the computer keyboard, and the knobs do everything alone. The microphone is the first thing to try. The synth shows a row of 16 waves instead.

## Coverage
✓ supported · ◐ only if the unproven part holds · ✗ not supported

| Job | Kit | Hold | Grid |
|---|---|---|---|
| 1 Sounds like the module | ✓ | ✓ | ✓ with Seed on Free |
| 2 Sound into texture | ✓ | ✓ | ✓ |
| 3 Catch and move around | ✓ | ✓ | ✓ |
| 4 Loop as hits | ◐ pads; shuffle fallback | ◐ pads, more moves | ◐ pads; shuffle fallback |
| 5 On the beat | ✓ | ✓ | ✓ best |
| 6 Synth | ✓ | ✓ | ✓ |
| 7 Freeze a chord, play over it | ✓ with shared notes | ✓ with shared notes | ✓ with shared notes |
| 8 Moves without hands | ✓ | ✓ | ✓ |
| 9 Subtle to gone | ◐ his level choice | ◐ same | ◐ same |
| 10 Tell at a glance | ✓ | ✓ weakest | ◐ needs test 4 |
| 11 Same thing back | ◐ save size | ◐ save size | ◐ save size |
| 12 Browser | ✓ | ✓ | ✓ |

On paper only: nothing has been heard yet.
