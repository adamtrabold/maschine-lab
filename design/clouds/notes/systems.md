# Notes: product designer (systems focus)

## Where things stand (2026-12-21, jam turn 1)
- Jobs list and first jam entry are in `../jam.md`. `jobs.md` and concepts aren't started.
- `feasibility.md` didn't exist when I wrote this turn.
- No director steering yet.

## Positions so far (mine, none decided)
- Effect first. "The module, unfolded" is the yardstick and not a direction.
- Leaning: Tide (freeze as a rhythm) as the spine, one of Well (pads = depth in the memory) or Choir (held notes shared across grains) for pads, Shelf (four kept catches) if feasible, Far (one macro over the four Blend settings) as a page-1 idea.
- Its own rain (instrument with a built-in source): drop unless the owner wants it.
- Page 1, first position: hold control, Position, Size, Pitch, Density, Texture, Mix or Far, Mode. Quality later, named for memory length.
- Mode and quality shouldn't be modulation targets: quality changes and any move into or out of Spectral wipe the memory.

## Settled from code
- Clouds' outputs are a stereo pair in all 4 modes and all 4 qualities. The owner's two-output pattern (A > B, Spread, `OutputPair.h`) doesn't apply, and there's no hook for it. Evidence is in `../jam.md`, "Outputs".
- The module's own "stereo spread" is random grain panning and only acts in Granular. It must not be called Spread. Proposed: Scatter, or Grain Pan. The team hasn't agreed a name.
- The other findings, with file:line, are in the table in `../jam.md`.

## Not known
- CPU, total delay, and loudness of modes against each other. All asked of feasibility.
- Whether chords by per-grain pitch sound good. The code allows it; nobody has heard it.

## Open questions
- Owner: what does he picture doing with it: sounds through it, playing it from pads, or both?
- Owner, only if measurements show a dip: does his automatic level matching extend to dry/wet?
- Device test 3 (does an insert effect get MIDI?). Well and Choir depend on it; Tide, Far and Shelf don't.
- Device test 4 (does text on one knob redraw when another changes?). Mode-dependent texts depend on it.
- Can a saved project carry the memory? "Everything is a parameter" in `params-spec.md` (State) would have to change.
- Playground: what feeds the effect.

## Next
1. React to the visual designer's turn, then the director's steering.
2. Read `feasibility.md` when it lands; cut or reshape Shelf and Choir on what it says.
3. After the jam: write `jobs.md`, with flows for catching, playing the catch, returning to live, and reopening a project.
4. In the concepts: a table of what every page-1 knob does in each of the four modes, and the fallback if the device shows only one page.
