# maschine-lab

Mutable Instruments Plaits and Rings as Linux VST3 plug-ins for the Maschine+ (OS 2.4 Custom VSTs), built by agents from the unmodified, MIT-licensed upstream DSP.

Plug-ins (module names for now; to be renamed before sharing — see plugins/NOTES.md):
- **Plaits** — instrument
- **Rings** — instrument
- **Rings FX** — effect

Status: in progress, not yet tested on a Maschine+.

## Start here

New to the repo (person or agent)? Read `CLAUDE.md`, `HANDOFF.md`, then `docs/`:
- [`docs/BUILDING.md`](docs/BUILDING.md) — from a fresh clone to everything built and checked
- [`docs/STANDARDS.md`](docs/STANDARDS.md) — the rules, and where each comes from
- [`docs/PROCESS.md`](docs/PROCESS.md) — how work runs: team, reviews, decisions, publishing
- [`docs/LOG.md`](docs/LOG.md) — what changed, why, and the proof; add an entry with every change
- [`site/principles.html`](site/principles.html) — the same principles as a page on the site (coming with the next site update)

- `design/params-spec.md` — the knob layout and behaviour (source of truth for the plug-ins)
- `design/jobs.md` — what the plug-ins need to let you do
- `docs/CONTEXT.md` — platform facts and lessons
- `HANDOFF.md` — start here in a new session
- `research/` — earlier spikes (Reaktor route, now replaced)
- `site/` — the playable visual model (GitHub Pages): https://adamtrabold.github.io/maschine-lab/
- `plugins/` — plug-in source (run `plugins/fetch_third_party.sh` first); `dist/` — built plug-ins; `INSTALL.md` — how to install and test on the Maschine+
- `web/` — the browser build of the engines

Not affiliated with or endorsed by Mutable Instruments or Native Instruments. DSP code © Emilie Gillet, MIT licence.
