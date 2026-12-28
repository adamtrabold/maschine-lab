# Clouds: jobs

## The short list

**Clouds FX: put a sound through it**
1. Turn a sound I already have into a cloud.
2. Freeze a moment and stay in it. *
3. Let it carry on by itself, then stop it. *
4. Make it move in time, or when I stop playing. *

**Clouds: play it from the pads**

5. Hit a pad and hear a note, with nothing plugged in.
6. Choose between the Parasites sound and the drone.
7. Keep a sound going while I play or turn knobs. *

**Both**

8. Shape it by ear on eight knobs. *
9. Patch something into any input.
10. Know what it's doing. *
11. Open a project and know what comes back. *
12. Try it in the browser first. *

\* = inferred by the team. The rest come from the owner's words.

---

## Where they come from

| Job | From |
|---|---|
| 1 | "let's build another module — mutable instruments' clouds" |
| 3 | Inferred from "It doesn't self oscillate?" |
| 5, 6 | "Yes but I want both parasites and drone iptions". "Parasites" is read as Resonestor, the mode he was shown. |
| 9 | "each input should have its own lfo" (2026-12-18) |

The other inferred jobs come from what the module does and how Maschine is played.

## Flows: Clouds FX

**1. Make a cloud.** Put Clouds FX on a sound. It's already a cloud, with nothing touched. Mix sets how much of the original you hear. The original is mixed in outside the module, so it stays at full level and quality; through the module it would come back 9 dB quieter.

**2. Freeze a moment.** Turn Freeze on.
- If there's sound in the memory, it holds straight away.
- If there's only silence, it reads `Waiting` and catches the next sound.
- Position moves through what was caught. Pitch, Size and Texture change it.
- Turn Freeze off, and new sound comes in.

**3. Let it carry on.** Turn Feedback up, and the sound keeps going after the input stops. Turn Feedback down, and it dies in under a second.
- In Granular this works near the ends of Density, not in the middle.
- Keep Pitch at 0. Anywhere else, it slides away or dies out.
- Whether Stretch can carry on by itself isn't known yet. The earlier test hit a bug.

**4. Make it move.** Patch the Freeze input.
- **In time:** Freeze on, source LFO, shape Saw Up, one bar. It listens on beat 1 and holds for the other three.
- **When I stop:** source `Gaps`. It catches what you just played.

## Flows: Clouds

**5 and 6. Play it.** Hit a pad.
- **Parasites:** a struck string or chord that rings and fades. Size picks the chord. Density sets how long it rings.
- **Drone:** hold the pad, and a note grows and stays. Let go, and it stops. The next pad takes over in about half a second. One note at a time, from A2 up.
- `Sound` switches between them.

**7. Keep it going.** Turn Freeze on.
- **Drone:** the sound stays without your hand.
- **Parasites:** the last note rings out while you play others over it. It still fades.
- **Latch**, on page 2, keeps a drone alive and changing without your hand.

## Flows: both

**8. Shape it.** Page 1 works without the other pages. Six of its eight knobs are the same in both plug-ins.
- FX: Freeze · Position · Size · Pitch · Density · Texture · Feedback · Mix
- Clouds: Freeze · Position · Size · Sound · Density · Texture · Feedback · Reverb

**8b. Change the mode.** On the effect, page 2 has all four: Granular, Stretch, Loop and Spectral.
- Moving among Granular, Stretch and Loop keeps the memory and Freeze.
- **Going into or out of Spectral, or changing Memory, empties the memory and lets go of Freeze.** While frozen, the change waits and reads `Unfreeze>`, so a caught sound isn't lost by accident.
- With Freeze off it happens at once. Expect a short gap, from under a tenth of a second to about 1.6 s, and sometimes a click.

**9. Patch it.** Go to the input's page, pick a source, set the amount.

**10. Know what it's doing.** Text appears only where the ear can't tell: `Waiting`, `Rev 65%`, `Unfreeze>`. In the browser, a strip shows the memory: still when frozen, moving when alive.

**11. Reopen a project.** Every knob comes back. If it was saved while frozen, the caught sound comes back too, still frozen and in the same mode. Each one adds 119 to 131 KB to the project. Saving and reloading was tested on the module's code; it isn't built into the plug-in yet.

**12. Try it.** The playground plays the same engine, starting with a phrase that has nothing to set up.

## When something's missing

| If | Then |
|---|---|
| Pads don't reach effects on the device | Jobs 1 to 4 still work from knobs and patches |
| Only page 1 shows | One knob, Patch, replaces Texture and loads whole setups |
| Spectral overloads the device | Use fewer copies of it, or a mono Memory setting, which halves its peak. The engineer may be able to spread the work out. |
| Two sounds won't fit the processor at once | `Sound` runs one at a time, so they don't have to |

## Not known yet

- How any of this sounds. The flows rest on code and measurements.
- What the Parasites sound costs the processor. Granular and Loop are light. Spectral is light on average, but its peak is estimated at 55 to 85 % of one audio buffer in stereo.
- How Stretch behaves. It's silent in the published code because of a bug, and a fix from our side is being tested. These flows assume it works.
- Whether pads reach an effect, and whether pages past page 1 show. Both are device tests.
