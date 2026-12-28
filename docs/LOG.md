# Log

What changed and why, newest first. The full old log, with every check that was run, is in [archive/docs/LOG.md](../archive/docs/LOG.md). Adam's decisions, in his words, are in [DECISIONS.md](DECISIONS.md).

**Adding an entry.** Put it at the top, in the same commit as the change: a date, a plain title, and one to four sentences on what changed and why it matters.

## 2026-12-27: House rules are linked, not copied

This repo had its own copy of Adam's rules for all his projects, which had to be kept in step by hand. Agents now read them in [housekeeping](https://github.com/adamtrabold/housekeeping) when they need them.

## 2026-12-27: The docs are cut down and rewritten in plain English

There were 75 docs and about 150,000 words, most of it old notes and reviews. Now 14 docs hold what's current, in about 35,000 words, and the README links to all of them. Everything else is in `archive/`, under its old path, including the earlier version of each rewritten doc. Comments in the code point to the new files; no code changed.

## 2026-12-27: Agents read by task

`CLAUDE.md` got a table of what to read for each kind of job, and `HANDOFF.md` became one page. Before this, an agent read about 187 KB just to get started, and the handoff listed finished work as next. Wrong facts in several docs were fixed too.

## 2026-12-27: The page-1 fallback is gone

A second version of each plug-in existed in case the Maschine+ showed only the first page of knobs. It shows them all, so that version, its Patch knob and its switch on the website were removed. The real plug-ins sound the same and keep the same knobs, so there was nothing to reinstall.

## 2026-12-26: All seven plug-ins work on the Maschine+

Adam tested them on his device. All seven show more than one page of knobs. The detailed questions in [INSTALL.md](../INSTALL.md) are still open.

## 2026-12-22: Plates, Frings and Frings FX follow the knob-order rules

Knobs moved so that related ones sit together, and five got the names used elsewhere, such as Play Mode, Key/Fixed and Dry/Wet. Saved projects still open and sound the same. The website now dims a knob when it can't do anything.

## 2026-12-22: The website is simpler, and its sound is always on

The Sound button is gone: your first tap or key starts the sound. The status line shows only when something needs you, and the header holds just a link to the code. The clock switch now says "Drum loop" on the effects, where that's what it does.

## 2026-12-22: Clowns FX can freeze by itself and from the touch strip

It gained two knobs, AutoFreeze and Strip Frz, and three longer memories, including 4 seconds in full quality. Both knobs start Off, and then the sound is exactly the module's.

## 2026-12-22: Clowns keeps only the mode that pads can play

Clowns the instrument is always Resonestor now, because its other modes make no sound without something coming in. Clowns FX keeps all six. Projects made with the first Clowns won't find the new one, because its ID changed.

## 2026-12-22: New rules for every plug-in

Knobs follow one order across plug-ins. Every setting has to do something you can hear. On the website, one tap switches any on/off knob. The rules are in [STANDARDS.md](STANDARDS.md).

## 2026-12-22: Seven plug-ins in one build, and a safer way to publish

Beans, Beans FX, Clowns and Clowns FX joined the other three, in one build and on one page. Beans' knobs moved to match the others. Publishing now gives the page's files versioned addresses, because a browser holding an old file had shown an empty knob panel.

## 2026-12-21: Beans and Beans FX

These are ports of Mutable's Beads, as an instrument and an effect. They were first called Beads. A frozen sound is saved inside the project, because Adam said it has to be there when he opens it again. They match the module's own code sample for sample.

## 2026-12-21: Clowns and Clowns FX

These are ports of Mutable's Clouds, plus two modes from the Parasites firmware. The website holds their drones at a safe volume, because they could clip hard. The plug-ins don't, as on the module.

## 2026-12-21: Plaits and Rings became Plates and Frings

The plug-ins, their files and their IDs all changed. Projects saved with the older builds won't find the new ones. Mutable's own names stay where they mean the modules or their code.

## 2026-12-21: Knobs for the two outputs

Frings and Frings FX got Odd > Even, and all three plug-ins got Spread. A blend of the two outputs is now matched in volume, so it doesn't get quieter. Older Plates projects with Out > Aux between 0 and 100 % can sound louder, which Adam accepted.

## 2026-12-21: The code was reorganised so new plug-ins can reuse it

Shared code moved into `plugins/core/`, and the website now builds from the same code and knob tables as the plug-ins. Recordings from before and after matched exactly. The scripts that prove it are still used ([BUILDING.md § 7](BUILDING.md#7-prove-the-sound-didnt-change)).

## 2026-12-21: Docs, house rules, and pages about how it's built

The build steps, standards, backlog and this log were started, so that any agent can pick up the work. Adam's house rules were added. Agents may now merge and publish reviewed work without asking, and every plug-in gets a playable page. The site got its architecture and principles pages.

## 2026-12-19: Patching, ADSR and Pitch Hold

Every input got its own source, amount and LFO, like a jack on the module. There's also an ADSR, notes as a source, more chords, and touch-strip chords. Frings FX got Pitch Hold, and a fix for loud input that could silence it for good.

## 2026-12-19: Website fixes after Adam tried it

Double-tapping a knob resets it, dragging is finer, and phones no longer zoom. Play/Stop became a clock switch. A rebuild of the page had wiped earlier work, so the page is now edited in place.

## 2026-12-18: First build

Plates, Frings and Frings FX (then Plaits, Rings and Rings FX) were built from Mutable's unmodified code, along with a page that plays them. A review found crashes and missing chord notes, and both were fixed.

## 2026-11-11: Reaktor test

The first idea was to rebuild the modules in Reaktor. It was dropped once Maschine+ OS 2.4 allowed other people's plug-ins.
