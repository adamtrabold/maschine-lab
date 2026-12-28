# Maschine+ Plaits/Rings — spike summary (2026-11-11)

## A. Reference harness (`mplus/harness/`)

- Sources pinned: `pichenettes/eurorack` @ `f4cfa769…`, `pichenettes/stmlib` @ `e3bd7c9c…` (eurorack's submodule pin).
- Licence: all 148 compiled files MIT (checked per file). Upstream `plaits_test.cc` / `rings_test.cc` are GPL-3 — not compiled or copied. See `LICENSES.md`.
- Renderers `bin/plaits_render`, `bin/rings_render`: native 48 kHz, firmware block sizes (Plaits 12, Rings 24), 32-bit float stereo WAV, every parameter sweepable.
- Upstream code unmodified (`git status` clean); glue in `src/` via forced include.
- Reference set: 1278 files, 1.22 GB, `refset/manifest.json` — all 24 Plaits engines, all 6 Rings models, plus LPG-triggered and Rings polyphony/note sets.
- Checks: bit-identical re-renders, no NaN/Inf, nothing over full scale, manifest matches disk, fresh clone + build reproduces bit-for-bit.
- 36 near-silent files (Plaits grid, trigger unpatched: drums at morph 0, modal at timbre 0, speech at morph 0/1) — believed expected from source; not checked against a module.
- Benchmark (x86 server, relative only): Plaits 16–121 ns/sample (FM heaviest); Rings 46–364 ns/sample (modal heaviest).

**Verdict:** builder self-checks pass. Independent review pending (orchestrator couldn't spawn a reviewer).

**Risks:** renders at 48 kHz vs module's 47872.34 Hz (~4.6 cents sharp vs hardware); DC offset in some Rings renders (from upstream DSP); not covered — knob/CV smoothing, Rings "Disastrous Peace" mode, Plaits level input.

**Owner decision:** upstream README asks derivatives not to use the Mutable Instruments name and recommends not reusing module names, so the shared ensembles probably shouldn't be called "Plaits"/"Rings".

## B. .ens format research — see `ens-research/REPORT.md`

- No public .ens/.ism/.mdl parser or generator; no NI text/scripting export. Format undocumented.
- Computer use driving Reaktor is the only evidenced route.
- "Save in ≤ 6.4.3" is outdated: since M+ OS 1.5 (2023-12-13) the M+ runs Reaktor 6.5.x; rule now = don't save in a newer Reaktor than the M+'s (forum-reported).
- Forum-reported: IDs > 99 not shown; Maschine mapping is stored by re-saving in Reaktor; user ensembles need full Reaktor licence.

## Needed from the owner

1. Versions: desktop Reaktor, Reaktor on M+, M+ OS, Maschine desktop.
2. Confirm full Reaktor 6 licence.
3. Mac linked for computer use (Reaktor + Maschine installed) and a way to get files onto the M+ SD card.
4. Minimal-change sample files (REPORT §6).
5. Naming decision for shared instruments.

## Backlog

- Unchecked `fread` returns in `src/common.h` (compile warnings).
- Benchmarks noisy on 2-core shared VM; re-run on a quiet machine.
