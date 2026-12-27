# maschine-lab: agent instructions

**Start:** read `HANDOFF.md` (one page: where things stand, what's next). Then read only the rows below that fit your task, often two. Don't read the rest of the docs up front; this replaces "read everything in `docs/`" wherever it's still said.

| You're about to… | Read |
|---|---|
| Design something new, or change what a plug-in does or its knobs | that plug-in's spec (rule 2) · `docs/STANDARDS.md` §3b, §4 · `plugins/STRUCTURE.md` "Patterns" · touch strip or pads: `design/clouds/strip-and-pads.md` too. Then the next row, once you touch code |
| Work on plug-in code | that plug-in's spec · `plugins/STRUCTURE.md` · `docs/STANDARDS.md` §2, §4, §5, §7 · `docs/BUILDING.md` §1–§6, and §8 (the web engine is the same code) |
| Refactor `plugins/` or `web/` | the row above · `docs/PROCESS.md` "The bit-identity gate" · `docs/BUILDING.md` §7 |
| Add a plug-in | `plugins/STRUCTURE.md` · all of `docs/STANDARDS.md` · `web/README.md` "Adding a plug-in" |
| Change the playable page or the web engine | `docs/STANDARDS.md` §6 · `web/README.md` · `docs/BUILDING.md` §8 |
| Change the architecture or principles page | `web/tools/site_pages/README.md` · `docs/STANDARDS.md` §6 |
| Review, land or publish | the row for what changed · `docs/PROCESS.md` · `docs/STANDARDS.md` §7, §8 · `docs/BUILDING.md` §9, §10 |
| Install or test on the Maschine+ | `INSTALL.md` |
| Know what the device can and can't do | `docs/CONTEXT.md` |

**Search these, don't read them through:** `design/owner.md` (every owner decision, by date; a later line wins) · `docs/BACKLOG.md` (known problems) · `docs/LOG.md` (what changed and why).
**History, not current:** the `NOTES.md` files, `plugins/REVIEW*.md`, `docs/reviews/`, `research/`, and everything in `design/` except `owner.md`, the specs in rule 2 and the files a spec or this page points to.

## Rules

1. Work as the owner's design-buds skill describes.
2. The specs are the source of truth for plug-in behaviour: `design/params-spec.md` (Plates, Frings, Frings FX), `design/beads/spec.md` (Beans, Beans FX), `design/clowns/spec.md` (Clowns, Clowns FX). Owner decisions go verbatim at the bottom of `design/owner.md`, then into the spec.
3. Never modify upstream Mutable DSP code; shims live separately.
4. No Claude or AI attribution in commits. Commit as the owner: `Adam Trabold <adamtrabold@users.noreply.github.com>`, set in every clone.
5. Read by task, from the table above, before you change anything.
6. Every change that lands adds an entry to `docs/LOG.md` and updates any doc it makes out of date. Whenever a plug-in moves a stage (designed, built, reviewed, works on Maschine+, web page), update the status table in `README.md`. A new rule goes into `docs/STANDARDS.md` the same day. Problems found along the way go into `docs/BACKLOG.md`.
7. The reviewer blocks a change whose docs aren't updated.
8. Follow `docs/HOUSE-RULES.md` (synced from github.com/adamtrabold/housekeeping); this repo's own docs win where they differ. The ones every task needs: ask him with buttons (TALK-1); explain anything beyond HTML, CSS and JS in plain terms (TALK-2); don't hand him steps an agent can do (TALK-3); propose improvements to his standards, he decides (HR-2); use the cheapest model that does the task well (QA-2).
9. Every setting does something you can hear, in the way that plug-in is used; a mode or knob that can't isn't there at all (an instrument has no sound-processing modes). One that another setting switches on is fine. On the page, on/off knobs switch with one tap on the knob or its screen. Both for every plug-in: `docs/STANDARDS.md` §3b and §6.
