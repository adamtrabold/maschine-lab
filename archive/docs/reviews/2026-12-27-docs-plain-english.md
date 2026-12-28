# Review: docs cut to 15 and rewritten in plain English, 2026-12-27

Three fresh readers checked commit 3623cf4.

- **Plug-in guides: blocked, one wrong line,** now fixed: changing Quality lets go of Freeze on Clowns FX only, not on Clowns. Eight smaller fixes made. Knob pages, ranges and defaults match the exported tables for all seven plug-ins.
- **Rules and records: blocked, three losses,** now fixed: agents working on code were no longer sent to the rules; the behaviour table for the site and the idea of an automatic docs check had dropped out of the backlog. Every quote of Adam's is in `docs/DECISIONS.md`, word for word. Plug-ins built and passed the validator and unit tests; the website's sound file rebuilt byte for byte.
- **Finding things as Adam would:** 8 of 10 questions answered fully and 2 partly. Led to a "Waiting on Adam" list in `HANDOFF.md`, tests in `INSTALL.md` numbered most important first, and test 1 rewritten: it had put the effect in a slot that, by NI's manual, gets no notes.

Not checked: the byte-for-byte sound comparison with the reference build (the baseline is missing), Impeccable, NI's manual, and anything on a Maschine+.
