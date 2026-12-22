# maschine-lab: agent instructions

1. Work as the owner's design-buds skill describes.
2. `design/params-spec.md` is the source of truth for plug-in behaviour. Owner decisions go verbatim at the bottom of `design/owner.md`, then into the spec.
3. Never modify upstream Mutable DSP code; shims live separately.
4. No Claude or AI attribution in commits. Commit as the owner.
5. Before working, read `docs/BUILDING.md`, `docs/STANDARDS.md` and `docs/PROCESS.md`.
6. Every change that lands adds an entry to `docs/LOG.md` and updates any doc it makes out of date. Whenever a plug-in moves a stage (designed, built, reviewed, works on Maschine+, web page), update the status table in `README.md`. A new rule goes into `docs/STANDARDS.md` the same day. Problems found along the way go into `docs/BACKLOG.md`.
7. The reviewer blocks a change whose docs aren't updated.
8. Follow docs/HOUSE-RULES.md (synced from github.com/adamtrabold/housekeeping); this repo's own docs win where they differ.
9. Every setting does something you can hear, in the way that plug-in is used; a mode or knob that can't isn't there at all (an instrument has no sound-processing modes). One that another setting switches on is fine. On the page, on/off knobs switch with one tap on the knob or its screen. Both for every plug-in: `docs/STANDARDS.md` §3b and §6.
