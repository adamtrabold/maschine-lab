# Final web review, delta: fixes for B1 and B2 (2026-12-21)

**Verdict: PASS.** Commit 5150931, tree 56b071e3389338c38df152110d271a17d9d93b2e (confirmed), against 3e53879.
Delta only: the rest rests on `2026-12-21-beans-final-web.md`, whose committed copy is unaltered.

## Reproduced
- **B1 fixed.** All nine addresses (`#plates`, `#frings`, `#frings-fx`, `#beans`, `#beans-fx`, `#rings`, `#rings-fx`, `#r-res`, `#r-res-fx`) open the right plug-in, and again after a reload. Picking each of the five and reloading keeps it.
- `smoke.js`, which now checks this too: errors none.
- `gen.py` at this commit reproduces both pages. Neither scrolls sideways at 390 or 1440 px.
- `page_dump.js` before and after: only the Beans FX pads sentence differs (a jack is set to "Note", not "Notes"; correct).
- The Beans Jacks caption now names Key/Fixed.
- `mi.wasm`, the tables, the worklet and `dist/` are unchanged; under `plugins/` only STRUCTURE.md changed.

## Read against the code
- **B2 fixed.** The changed statements on both pages and in STRUCTURE.md are true of this commit: rates 24/32/48 kHz and blocks 6/8/12, output clip and Quality fade, five parts plus Beans' extra files, two tables each, which shared code and rows Beans takes, the shim, tests and tools, the harnesses covering the first three plug-ins only, the state's section, Clowns in progress. I did not re-run the harnesses or tests they describe.

## Beyond the two blockers
- Beans' texts on the page now take knob names from the exported tables. This goes further than finding 1 asked, is logged, and follows the one-source rule; the dump shows no unintended text change.

## Not run
Safari, long play, web bit-identity (same `mi.wasm` and worklet as already checked), Impeccable (no style changes).
