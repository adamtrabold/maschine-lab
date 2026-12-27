# maschine-lab: handoff (updated 2026-12-27)

One page: where things stand and what's next. What to read for a task: the table in `CLAUDE.md`. Keep it to a page: replace lines, don't add to them; what's done goes in `docs/LOG.md`.

Playable site: https://adamtrabold.github.io/maschine-lab/ (the `gh-pages` branch)

## Where things stand

- **Seven plug-ins for the Maschine+ (OS 2.4 Custom VSTs), all built, reviewed, on the site and working on Adam's Maschine+** (his word, 2026-12-26: "everything is tested and working"): Plates, Frings, Frings FX, Beans, Beans FX, Clowns, Clowns FX. What each one is, and its stage: `README.md`.
- **All work is on `main`;** no other work branch is open. The current builds are in `dist/`.
- **Specs:** `design/params-spec.md` v1.9.1 (Plates, Frings, Frings FX), `design/beads/spec.md` v1.3 (Beans), `design/clowns/spec.md` (Clowns).

## Not known yet, from the device

Knob pages are answered: every plug-in shows more than one (2026-12-26). Adam hasn't given an answer to these; how to test them is in `INSTALL.md` (the strip into an effect: only for Clowns FX there):

- Do pads (MIDI) and the touch strip reach an **effect**? The biggest one.
- Does a **frozen Beans** sound come back after save, close and reopen? He requires it.
- Pad pressure: per note, or one value for all?
- Does the screen redraw one knob's text when another knob changes it?
- CPU on the Atom, tempo sync, Macros past page 1, pad 1's note number, and whether PLAY / STOP cuts Frings' tails.

## Next jobs

He put presets next on 2026-12-21 and the touch strip next on 2026-12-26, and hasn't said which comes first. Ask him before starting either.

1. **The touch strip.** He wants to go deep on it. It starts with a design pass with him. The first question above decides what an effect can do; what's known so far, and a quick test: `design/clouds/strip-and-pads.md`.
2. **A way to save presets,** then presets in the Maschine+ browser: `docs/BACKLOG.md` 60. Starts with a design pass with him.
3. **Docs and site.** Plan agreed 2026-12-27, steps 1–3 done (this page, the `CLAUDE.md` table, facts corrected). Left: `docs/BACKLOG.md` 95 (the docs) and 96 (the site as the project's design system, a design loop).

**Parked by Adam:** a desktop VST, dark mode for the site, a Frings FX bypass, knob reset to default. Freezing names and class IDs was parked until he'd tested; he has, so it can be asked (`docs/BACKLOG.md` 26). Loading your own DX7 banks or wavetables: "no".

## Prompt to paste into a new session

> Attach and clone my repo adamtrabold/maschine-lab. Read CLAUDE.md, then HANDOFF.md, and nothing else yet. You're the orchestrator, working as my design-buds skill describes, and you make no design calls yourself. Tell me in 3 lines where things stand and what you need from me.
