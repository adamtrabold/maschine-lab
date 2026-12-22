# maschine-lab

Mutable Instruments modules as Linux VST3 plug-ins for the Maschine+ (OS 2.4 Custom VSTs), built by agents from the unmodified, MIT-licensed upstream DSP.

## The plug-ins

| Plug-in | Replicates | Type |
|---|---|---|
| **Plates** | [Plaits](https://github.com/pichenettes/eurorack/tree/master/plaits) | instrument |
| **Frings** | [Rings](https://github.com/pichenettes/eurorack/tree/master/rings) | instrument |
| **Frings FX** | [Rings](https://github.com/pichenettes/eurorack/tree/master/rings), processing your sound | effect |
| **Beans** | [Beads](https://github.com/pichenettes/eurorack/tree/master/beads), as a synth | instrument |
| **Beans FX** | [Beads](https://github.com/pichenettes/eurorack/tree/master/beads), processing your sound | effect |
| **Clowns** | [Clouds](https://github.com/pichenettes/eurorack/tree/master/clouds), played from the pads | instrument |
| **Clowns FX** | [Clouds](https://github.com/pichenettes/eurorack/tree/master/clouds), processing your sound | effect |

The original modules are by Émilie Gillet / Mutable Instruments. The files, the plug-in menu and the
site still say Plaits, Rings and Rings FX until the rename lands.

## Status

| Plug-in | Designed | Built | Reviewed | Works on Maschine+ | Web page |
|---|---|---|---|---|---|
| **Plates** | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Frings** | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Frings FX** | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Beans** | ✓ | ✓ | in progress | – | – |
| **Beans FX** | ✓ | ✓ | in progress | – | – |
| **Clowns** | in progress | in progress | – | – | – |
| **Clowns FX** | in progress | in progress | – | – | – |

Updated 2026-12-21. ✓ done · – not started. "Works on Maschine+" is ticked only when Adam says so;
the detailed device tests are in [`INSTALL.md`](INSTALL.md). Every agent keeps this table true as it
works ([`docs/PROCESS.md`](docs/PROCESS.md), "Keeping records").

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
5. [`design/params-spec.md`](design/params-spec.md) — what the plug-ins do (source of truth); Beans and Beans FX: [`design/beads/spec.md`](design/beads/spec.md)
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
