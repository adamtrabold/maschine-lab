# site_pages: the generator of two site pages

`gen.py` writes two pages of the site from the repo itself:

- **`site/architecture.html`**: how the code is built. The diagrams (signal flow, the table's
  readers, the code map, the build map, state), the file list, the check list, where the code
  is checked against `plugins/STRUCTURE.md` "In brief", and what the refactor did and left open. Every box and claim
  carries a file:line.
- **`site/principles.html`**: the structure, rules and process in plain language, summarised from
  `plugins/STRUCTURE.md`, `docs/STANDARDS.md` and `docs/PROCESS.md`, with links to them on GitHub.

Both pages are **generated: don't edit them by hand.** Change the text or diagrams here, then run
the generator. (`site/index.html` is the opposite: edited in place, never generated.)

## Run it

```sh
python3 web/tools/site_pages/gen.py     # from anywhere; needs python3 and git, nothing else
git diff site/                           # see what changed
```

It needs the clone's history back to the commit in `DESCRIBES` (a normal `git clone` has it).
It doesn't need a build, the upstream code or a network.

## The checks it runs (every page change gets them)

1. **Anchor check.** Every file:line on the pages is found at generation time by searching the
   file for a piece of its text (`ev.py`, `R(...)`). If any text isn't found, the run stops with
   `MISSING ANCHORS` and writes nothing. So when the code moves, the pages can't silently point at
   the wrong line: find the new text, fix the anchor, run again.
2. **Code-map check.** `incmap.py` scans every `#include` in the mapped files and sorts them into
   the map's groups. The run stops with `CODE MAP MISMATCH` if an arrow is drawn that no include
   backs, or an include has no arrow.
3. **Commit check.** `DESCRIBES` in `gen.py` is the commit whose code the pages describe (it's
   printed on the architecture page). The run stops if the code in `plugins/` or `web/` (not
   `.md` files, not this folder) or the playable page (`site/index.html`, the worklet,
   `param-tables.js`, `mi.wasm`) changed since then. Then review both pages against the code, update what changed, and set `DESCRIBES` to the
   new commit.

A page change then gets the site's usual checks (`docs/STANDARDS.md` §6): Playwright at
390×844 and 1440×900 (no console errors, no horizontal scroll), Impeccable before and after, and
stills to the owner before it lands.

## Files

| File | What it is |
|---|---|
| `gen.py` | the content: diagrams as lists of boxes, the lists, the evidence; writes both pages |
| `architecture.body.html`, `principles.body.html` | the page skeletons (`{{NAME}}` is filled in by `gen.py`) |
| `css.py` | the pages' CSS: rules copied from `site/index.html` (the Herbarium system) plus a few of their own |
| `svg.py` | draws the diagrams as inline SVG, in the site's tokens |
| `ev.py` | the anchor lookup (`R`, `RR`) |
| `incmap.py` | the include scan behind the code map |

Small "text may be tight" notes at the end of a run are a rough width estimate for diagram text;
check the stills.
