# maschine-lab

Mutable Instruments Plaits, Rings and Beads as Linux VST3 plug-ins for the Maschine+ (OS 2.4 Custom VSTs), built by agents from the unmodified, MIT-licensed upstream DSP.

Plug-ins (module names for now; to be renamed before sharing — see plugins/NOTES.md):
- **Plaits** — instrument
- **Rings** — instrument
- **Rings FX** — effect
- **Beads** — instrument (the module's synth mode)
- **Beads FX** — effect (grains and delay; a frozen recording saves with the project)

Status: in progress. Plaits has loaded and played on a Maschine+; the full device test is still to do, and Beads hasn't been on one.

## Start here

New to the repo (person or agent)? Read in this order:
1. [`CLAUDE.md`](CLAUDE.md) — the rules every agent follows
2. [`HANDOFF.md`](HANDOFF.md) — where things stand and what's next
3. the bottom of [`design/owner.md`](design/owner.md) — the owner's decisions, verbatim
4. [`docs/`](docs/):
   - [`BUILDING.md`](docs/BUILDING.md) — from a fresh clone to everything built and checked
   - [`STANDARDS.md`](docs/STANDARDS.md) — the rules, and where each comes from
   - [`PROCESS.md`](docs/PROCESS.md) — this project's way of working (team process: the owner's design-buds skill)
   - [`HOUSE-RULES.md`](docs/HOUSE-RULES.md) — the owner's rules for all his projects, from [adamtrabold/housekeeping](https://github.com/adamtrabold/housekeeping)
   - [`LOG.md`](docs/LOG.md) — what changed, why, and the proof; add an entry with every change
   - [`BACKLOG.md`](docs/BACKLOG.md) — known bugs, open tasks, next up
5. [`design/params-spec.md`](design/params-spec.md) — what the plug-ins do (source of truth); Beads and Beads FX: [`design/beads/spec.md`](design/beads/spec.md)
6. [`plugins/STRUCTURE.md`](plugins/STRUCTURE.md) — how the code is put together

On the site, generated from these files: the rules and way of working in short,
[`site/principles.html`](site/principles.html), and how the code fits together,
[`site/architecture.html`](site/architecture.html).

Also:
- `design/jobs.md` — what the plug-ins need to let you do
- `docs/CONTEXT.md` — platform facts and lessons
- `research/` — earlier spikes (Reaktor route, now replaced)
- `site/` — the playable visual model (GitHub Pages): https://adamtrabold.github.io/maschine-lab/
- `plugins/` — plug-in source (run `plugins/fetch_third_party.sh` first); `dist/` — built plug-ins; `INSTALL.md` — how to install and test on the Maschine+
- `web/` — the browser build of the engines

Not affiliated with or endorsed by Mutable Instruments or Native Instruments. DSP code © Emilie Gillet, MIT licence.
