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
| **Clowns** | Resonestor, the tuned strings of [Clouds](https://github.com/pichenettes/eurorack/tree/master/clouds) with the Parasites firmware, played from the pads | instrument |
| **Clowns FX** | [Clouds](https://github.com/pichenettes/eurorack/tree/master/clouds), processing your sound | effect |

The original modules are by Émilie Gillet / Mutable Instruments.

## Status

| Plug-in | Designed | Built | Reviewed | Works on Maschine+ | Web page |
|---|---|---|---|---|---|
| **Plates** | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Frings** | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Frings FX** | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Beans** | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Beans FX** | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Clowns** | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Clowns FX** | ✓ | ✓ | ✓ | ✓ | ✓ |

Updated 2026-12-26. ✓ done · – not started. "Works on Maschine+" is ticked only when Adam says so;
the detailed device tests are in [`INSTALL.md`](INSTALL.md). Every agent keeps this table true as it
works ([`docs/PROCESS.md`](docs/PROCESS.md), "Keeping records").

## Start here

**Agents:** [`CLAUDE.md`](CLAUDE.md), then [`HANDOFF.md`](HANDOFF.md) (where things stand, what's next). `CLAUDE.md` has a table of what to read for each kind of task.

**People:** play it on [the site](https://adamtrabold.github.io/maschine-lab/), or put it on a Maschine+ with [`INSTALL.md`](INSTALL.md).

On the site, generated from these files: the rules and way of working in short,
[`site/principles.html`](site/principles.html), and how the code fits together,
[`site/architecture.html`](site/architecture.html).

Also:
- `docs/` — how to build, the standards, the process, the log and the backlog
- `design/` — the specs and the owner's decisions
- `research/` — earlier spikes (Reaktor route, now replaced)
- `site/` — the playable visual model (GitHub Pages): https://adamtrabold.github.io/maschine-lab/
- `plugins/` — plug-in source (run `plugins/fetch_third_party.sh` first); `dist/` — built plug-ins; `INSTALL.md` — how to install and test on the Maschine+
- `web/` — the browser build of the engines

Not affiliated with or endorsed by Mutable Instruments or Native Instruments. DSP code © Emilie Gillet, MIT licence.
