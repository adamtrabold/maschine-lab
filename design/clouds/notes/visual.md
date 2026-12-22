# Notes: product designer (visual focus)

## Where things stand (2026-12-21, jam turn 2)
- My first jam entry is in `../jam.md`. No director steering yet, no concepts, no scores. `feasibility.md` didn't exist when I wrote.
- Sketches: `visual-strip-sketches.svg` (six low-fidelity line drawings, checked rendered). They show ideas, not a look.
- The owner hasn't decided effect, instrument or both. He asked "Does it come with a sound source?" It doesn't. Effect is the main case. "Its own rain" stays open and must always say it adds something the module doesn't have.

## Positions so far (mine, none decided)
- **The strip:** now at right, oldest at left, a door at the now end. Moving = open, still = held. A door shape and a word carry it too, for reduced motion. No green: the site keeps green for "note held".
- **Who shuts the door?** One hold control: Hand, Clock (Tide), Gap (Answer), Hit.
- **Contact sheet** replaces Well: each pad is one sixteenth note back, and draws its own slice in the browser. Even depths were about 60 ms apart at best quality, and letting go wiped the catch.
- **Keep and Back** replace the shelf that fills itself.
- **Develop** absorbs Far: the travel from here to far, by hand or over bars after a catch.
- **Reach:** the touch strip as the memory, with Live at one end. An extra gesture, since it gives up Position while live.
- **Test strip:** a preset and demo using the existing Note source.
- **Choir:** second meaning for pads, not the default.
- Density and Texture keep their names; the value text says what they do in the current mode.
- Playground: reuse the Rings FX sources, plus a default loop of four unmistakable sounds.

## Facts I checked in upstream code (read-only)
- Granular Density 47 to 53 % = zero overlap, so no self-started grains: `dsp/granular_processor.cc:97-104`. Don't default to 50 %.
- Granular Texture above 75 % adds diffusion: lines 105-107 and 214-221.
- Freeze fade between feedback and reverb: 0.0005 per block (line 190), blocks of 32 (`dsp/frame.h:37`), so about 2 s at 32 kHz. My arithmetic, not heard.
- Loop mode, not held: Position is the delay time, unless triggers set it. Held: Position and Size pick the loop. `dsp/looping_sample_player.h:90-123`.
- Sixteenths at 120 BPM that fit each memory (from the systems designer's lengths): 1.0 s = 8, 1.9 s = 15, 4.1 s = 32, 7.4 s = 59.

## Director's objections
None yet.

## Open questions
- Owner: effect, instrument or both.
- Device tests 3 (MIDI, and so pads and strip, into an insert effect), 4 (text redraw), 5 (tempo and position).
- Feasibility: gap and hit detection and its delay; grain positions for the page; the freeze reverb on a fast tide.
- Does 8-bit quality sound good enough to be Contact sheet's default? Nobody has listened.
- Wording for Spectral's Texture value ("Coarse" is a placeholder).
- Whether the memory opens again on the bar line, or at once, when the transport is stopped.

## Next
1. Take the director's steering: which spine, which meaning for pads.
2. Read `feasibility.md` when it lands.
3. With the systems designer, build concepts that differ in kind, each with the strip drawn in every state: empty, open, waiting, held, reopening, kept, wiped.
