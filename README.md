# maschine-lab

Seven plug-ins that put Mutable Instruments modules on the Maschine+, built from Mutable's own open-source code. [Play them in your browser](https://adamtrabold.github.io/maschine-lab/).

| Plug-in | What it is | Type | Guide |
|---|---|---|---|
| **Plates** | [Plaits](https://github.com/pichenettes/eurorack/tree/master/plaits) | instrument | [Plates and Frings](docs/PLATES-AND-FRINGS.md) |
| **Frings** | [Rings](https://github.com/pichenettes/eurorack/tree/master/rings) | instrument | [Plates and Frings](docs/PLATES-AND-FRINGS.md) |
| **Frings FX** | Rings, processing your sound | effect | [Plates and Frings](docs/PLATES-AND-FRINGS.md) |
| **Beans** | [Beads](https://github.com/pichenettes/eurorack/tree/master/beads), as a synth | instrument | [Beans](docs/BEANS.md) |
| **Beans FX** | Beads, processing your sound | effect | [Beans](docs/BEANS.md) |
| **Clowns** | the tuned strings from [Clouds](https://github.com/pichenettes/eurorack/tree/master/clouds) with the Parasites firmware, played from the pads | instrument | [Clowns](docs/CLOWNS.md) |
| **Clowns FX** | Clouds, processing your sound | effect | [Clowns](docs/CLOWNS.md) |

## Find your way

**Using them**
- [Install them on a Maschine+](INSTALL.md)

**Where things stand**
- [Now and next](HANDOFF.md)
- [Open problems and ideas](docs/BACKLOG.md)
- [What changed](docs/LOG.md)
- [What Adam decided, in his words](docs/DECISIONS.md)

**Making them**
- [The rules](docs/STANDARDS.md): which knobs belong, where they go, what never changes
- [How the code fits together](docs/STRUCTURE.md), and what the Maschine+ can and can't do
- [How to build, check and publish](docs/BUILDING.md)

**For agents:** start with [CLAUDE.md](CLAUDE.md). [Adam's rules for all his projects](https://github.com/adamtrabold/housekeeping) are in their own repo.

## Folders

| Folder | What's in it |
|---|---|
| `docs/` | everything written, apart from the pages at the top level |
| `plugins/` | the plug-ins' code |
| `web/` | builds the same code for the browser |
| `site/` | the website |
| `dist/` | the finished plug-ins, ready to copy to an SD card |
| `archive/` | old notes, reviews, sketches and earlier versions of these docs. Nothing in it is current |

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

Updated 2026-12-27. "Works on Maschine+" is ticked only when Adam says so.

The original modules are by Émilie Gillet / Mutable Instruments. This project isn't affiliated with or endorsed by Mutable Instruments or Native Instruments. DSP code © Emilie Gillet, MIT licence; all licences: [plugins/LICENSES.md](plugins/LICENSES.md).
