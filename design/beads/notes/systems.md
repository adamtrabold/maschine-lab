# Notes: product designer (systems)

## Where things stand (2026-12-21)
The owner chose a straight port: "I want to just build the module for maschine". Kit, Hold and Grid are dropped (`concepts/` is history). **`spec.md` v1 is written and is what the builder builds from.** Nothing is built or heard yet.

## Decisions in the spec, and why
- The firmware decides first, then the main spec. 47 rows on each plug-in, IDs 0–46 in page order; Patch is 47 on page-1 builds.
- SEED is two knobs, as on the module: `Seed Src` (the cable) and `Seed Latch` (the button). FREEZE is the knob plus `Frz Src`.
- `Random` as the unpatched source, because the module's small knobs are randomness when nothing is plugged in (like Plaits' `Env`).
- Last note only. The synth has no Pitch jack, since the notes occupy that input.
- Density's text is worked out from its own value, so it's true in every Seed setting and doesn't depend on device test 4.
- Page-1 fallback displaces Shape, not slot 8, because Dry/Wet has to stay.
- Saving the frozen recording is required (owner: "The frozen recording has to save…"). Settings only when it isn't frozen.

## For the owner
Six choices are listed at the top of `spec.md`, each with a default. The two that matter most: Input Gain starting at 0 dB instead of the module's Auto, and whether a held synth chord can be saved.

## Unproven
- Saving and restoring the synth's sounding grains.
- Maschine accepting a state of about 784 KB per instance; notes reaching an effect; CPU on the device.
- Entering Delay directly on load. The spec allows two ways.

## Next
The builder builds. I answer spec questions, and update `spec.md` if a fact turns out differently.
