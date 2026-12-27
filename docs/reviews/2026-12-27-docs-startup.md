# Review: docs start-up (steps 1–3), 2026-12-27

A fresh reviewer read 15429fc against 916e6a6. **Round 1: blocked**, on two text errors.

- **B1.** `HANDOFF.md` said Adam hadn't ranked the next jobs and put presets third; he had called presets "the next task on the roadmap" (2026-12-21). Fixed: both his statements, with dates.
- **B2.** `INSTALL.md` test B was closed, but it also asked whether "Pitch Bend", "Mod Wheel" or "Channel Pressure" show as knobs, which he hasn't answered. Fixed: that question stays open.
- **Findings, fixed:** the table in `CLAUDE.md` now says "rows", has a design row that points to the strip research, and gives reviewers the build steps; files a spec cites aren't called history; the touch strip request is in `design/owner.md`, marked as not verbatim; most of the nits.
- **Checked and fine:** nothing else found lost; `gen.py` clean; every path and section in the table exists; counts, versions and archive contents match the code.
- **Not checked by the reviewer:** builds, the device, the live site, the two generated pages' looks (the builder checked them at 390 and 1440), BACKLOG 95's list of reversed decisions, the old "landing" log entries.
- **Round 2 (a5fc4d2): Pass.** Its small corrections are in the commit after.

**The touch strip test, before and after.** The same question to a new agent each time, about where the strip stands and how it works in all seven plug-ins: 227 KB read before, 123 KB after (its own count, searches not included), with the same answers. The before-work reading fell from about 187 KB to 6 KB. What's left is mostly that no single place says what the strip does: BACKLOG 95, step 6.

