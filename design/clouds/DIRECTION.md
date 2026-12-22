# Clowns: what we are building

**The Clouds module, rebuilt as a plug-in.** The owner, 2026-12-21: "I just want to be rebuilding the module as a plugin…yalll went off and concepted new instruments".

This replaces everything in `concepts/`, `jam.md` and `jobs.md` as direction. Those stay as history. Still good: `feasibility.md`, `mods.md`, `strip-and-pads.md`, `notes/self-oscillation.md`.

**In**
- The module: its four modes, four qualities, Freeze, Position, Size, Pitch, Density, Texture, the four Blend settings, input gain, Trig and V/Oct, behaving as the firmware does. Defaults are the module's.
- The Parasites firmware's modes, because he asked for Parasites, as further entries in the same Mode list.
- The drone he asked for: the module's own feedback, turned up. Nothing added beyond what the module's input noise does.
- Played from pads as the module is played from a sequencer: a note is Trig plus V/Oct.
- Two plug-ins from one source, as with Rings: **Clowns** (instrument) and **Clowns FX** (effect).
- What he decided for the whole family: a jack per input with its own LFO, ADSR and Note source; the parameter table, state and web playground conventions.
- A frozen sound comes back with the project (the module saves its recordings too).

**Changed 2026-12-22:** Clowns (the instrument) is only Resonestor. The owner: a mode that processes sound "shouldn’t be there at all" in an instrument. All six modes are in Clowns FX, and so are the additions below; Clowns drones with Density up.

**On top of the module; built 2026-12-22 in Clowns FX, `design/clowns/spec.md` section 9** (the owner, 2026-12-21: "I actually like those additions — we just need to figure out how to make them work well")

AutoFreeze and Gaps, the touch strip on Freeze, and the longer recording (about 4 s).

- The module is built first and works without them.
- Each one is added afterwards, with new knobs at the end of the table and **off by default**, so an untouched Clowns is the module.
- They're worked out by playing them (the web playground, then the device), not by more sketches. The concept files, clips and measurements are the starting point.
- Known problems to solve: the strip and pads reaching an effect is unproven; AutoFreeze can get repetitive.

**Still out:** the drone and Parasites notes at once (the owner: "I'd just want to play two things", so load Clowns twice); knobs renamed away from the module's names; `Drone>Para`.
