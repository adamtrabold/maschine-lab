# maschine-lab: for agents

Read [HANDOFF.md](HANDOFF.md) first (one page). Then read only the rows that fit your task, often two. This replaces "read everything in `docs/`" wherever it's still said.

| You're about to… | Read |
|---|---|
| Design something new, or change what a plug-in or knob does | that plug-in's guide (rule 2) · `docs/STANDARDS.md` · for pads or the touch strip, "What the Maschine+ can and can't do" in `docs/STRUCTURE.md` · then the next row, once you touch code |
| Work on plug-in code, or add a plug-in | that plug-in's guide · `docs/STANDARDS.md` · `docs/STRUCTURE.md` · `docs/BUILDING.md` §1–§8 |
| Change the website or its sound engine | the website part of `docs/STANDARDS.md` · the web part of `docs/STRUCTURE.md` · `docs/BUILDING.md` §8 |
| Review, land or publish | the row for what changed · "How work runs" in `docs/STANDARDS.md` · `docs/BUILDING.md` §9, §10 |
| Test on the Maschine+ | `INSTALL.md` |

Search these instead of reading them through: `docs/DECISIONS.md`, `docs/BACKLOG.md`, `docs/LOG.md`. Skip `archive/`: nothing in it is current.

## Rules

1. Work as Adam's design-buds skill describes.
2. Each plug-in's guide is the source of truth for what it does: `docs/PLATES-AND-FRINGS.md`, `docs/BEANS.md`, `docs/CLOWNS.md`. When Adam decides something, put his exact words and the date in `docs/DECISIONS.md` first (house rules call this file `design/owner.md`), then update the guide.
3. Never change Mutable's own code. Anything that adapts it lives in our folders.
4. Commit as Adam: `Adam Trabold <adamtrabold@users.noreply.github.com>`, set in every clone. No Claude or AI attribution anywhere.
5. Read by task, from the table above, before you change anything.
6. When a change lands, add a short entry to `docs/LOG.md` and fix every doc it makes untrue, in the same commit. If a plug-in reaches a new stage, update the table in `README.md`. A new rule goes in `docs/STANDARDS.md` the same day. A problem you're not fixing goes in `docs/BACKLOG.md`.
7. A reviewer blocks a change whose docs aren't updated.
8. Adam's rules for all his projects are in [housekeeping](https://github.com/adamtrabold/housekeeping). Read them there before you land, publish or make a new rule; don't copy them here. This repo's own docs win where they differ. The ones every task needs: ask Adam with buttons; explain anything beyond HTML, CSS and JS in plain terms; don't hand him steps an agent can do; suggest improvements to his standards and let him decide; use the cheapest model that does the job well.
9. Every setting does something you can hear, in the way that plug-in is used. One that can't isn't there at all. One that another setting switches on is fine. On the website, on/off knobs switch with one tap on the knob or its screen.
10. Write docs in plain English that Adam can follow: short sentences, how things are now, no codes or review history. Don't add a new doc if an existing one can hold it. Finished working files (notes, reviews, sketches) go in `archive/`.
