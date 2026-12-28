# The rules

How to decide what goes in a plug-in, what must never change once people have it, and how work runs here. Use it like a design system's guidelines.

Rules for all of Adam's projects are in [housekeeping](https://github.com/adamtrabold/housekeeping). Where the two differ, this file wins. How the code is put together is in [STRUCTURE.md](STRUCTURE.md), and the commands are in [BUILDING.md](BUILDING.md).

**Designing a plug-in**
- [Which settings belong](#which-settings-belong)
- [Knob order](#knob-order)
- [Names and identity](#names-and-identity)
- [Two different outputs](#two-different-outputs)
- [What never changes](#what-never-changes)
- [Mutable's code and licences](#mutables-code-and-licences)

**The website**
- [The website](#the-website)

**Doing the work**
- [Checks before anything lands](#checks-before-anything-lands)
- [How work runs](#how-work-runs)

A rule earns a place here only if Adam said he wants it, or if it prevents a real, costly problem. Never delete one that is his stated preference.

## Which settings belong

**Every mode, option and knob does something you can hear, in the way that plug-in is used.** Adam: "Any mode should not give me settings that don’t do anything."

- **If a setting can't work for what the plug-in is, leave it out.** You play an instrument from the pads and nothing comes in, so a mode that only processes sound belongs in the effect. Being on the original module isn't a reason to keep it. This is why Clowns has only Resonestor, and Clowns FX has all six modes.
- **A knob that another setting switches off is fine,** as long as some setting makes it work. The website dims it while it's off (our choice, not Adam's words).
- **A knob shouldn't fall silent at one end by surprise.** If the module only goes silent there because nothing is coming in, the instrument's knob stops short of that point.
- **Check it by ear before review.** Play a pad in every mode at the default settings, then move every knob in each mode. For an effect, run the drum loop. Anything silent or unchanged is a problem to report. Clowns once passed three reviews with five silent modes.

## Knob order

The same kind of knob sits in the same place in every plug-in, so learning one teaches you the next. If a module doesn't fit a rule, ask Adam.

1. **Knob 1 is what kind of sound it is:** Engine, Model, Mode or Bank. If the module has nothing like that, use the knob that shares its place on the module. On Beans FX that's Feedback.
2. **Next come the module's main knobs, in one shared order:** where in the sound, size, pitch, density, then texture or shape. A module without these keeps its own panel order.
3. **Freeze is knob 7 and Dry/Wet is knob 8,** when they're on page 1.
4. **Page 2 is the rest of the sound:** quality, reverb, input level, velocity, tuning. If the module has amount knobs on its panel, they go here too, each under its own knob on page 1, as on Beans.
5. **Page 3 starts with the envelope:** Attack, Decay, Sustain, Release on knobs 1–4.
6. **Patching starts on page 4:** source, amount, shape, rate, always in that order. Two inputs to a page, in page 1's order.
7. **The same thing has the same name everywhere, and two different things never share a name.**

The two output knobs, when a plug-in has them, go at the end of the last page.

Two exceptions today. Frings keeps Velocity and Pressure on page 1, because Rings has only six main knobs. Clowns and Clowns FX don't follow every rule yet; what differs is in [BACKLOG.md](BACKLOG.md) and needs Adam's word.

## Names and identity

- The plug-ins are **Plates** (Plaits), **Frings** and **Frings FX** (Rings), **Beans** and **Beans FX** (Beads), and **Clowns** and **Clowns FX** (Clouds). Credits and licences still name the original modules. Mutable asks people not to use its name on their versions.
- Every plug-in has a class ID, a long random number the Maschine+ uses to find it, and a four-letter tag at the start of its saved settings. **A new plug-in gets new ones.** Never reuse another's.
- Names and class IDs aren't formally frozen yet. Freezing them is Adam's call. Until then, treat them as fixed, because changing them means existing projects no longer load.
- Parameter names are plain letters (ASCII), at most 10 characters, because that's what fits on the Maschine+'s screen.

## Two different outputs

Some modules have two outputs that are different sounds, not a left and right pair: OUT and AUX on Plaits, ODD and EVEN on Rings. Adam wants every module like that to work the same way:

- **An "A > B" knob,** 0–100 %, named for the module's own outputs (`Out > Aux`, `Odd > Even`). 0 % is only the first, 100 % is only the second, and in between is a blend.
- **A Spread knob,** −100 % to +100 %. Plus puts A toward the left and B toward the right. 0 % puts the blend on both sides. Minus swaps the sides.
- **Both go at the end of the last page,** and are added at the end of the parameter table.
- **The defaults reproduce the module's usual sound.** Plates: `Out > Aux` 0 %, Spread 0 %. Frings and Frings FX: `Odd > Even` 50 %, Spread +100 %, so ODD is left and EVEN is right.
- **The level is matched automatically** wherever a blend would come out quieter than the two outputs heard separately. The target is within 1 dB of them, and at most 0.5 dB above. One known exception: Frings FX on Modal at Polyphony 4, with a percussive input, goes 0.7 dB above.
- **There's no limit on peaks.** A matched blend can clip, and you turn it down yourself. This is Adam's call: "Yes, remove the cap".

The code already exists, so don't write your own. See [the output code](STRUCTURE.md#two-different-outputs) in STRUCTURE.md.

## What never changes

A saved Maschine project stores numbers, not names. Break one of these and people's projects open with the wrong settings, or not at all.

- **A parameter's ID is its row in the table.** Add rows at the end. Never reorder or remove one. Where a knob sits on the Maschine+ is a separate list (`displayOrder`), so knobs can move freely.
- **Class IDs and saved-state tags stay as they are,** unless Adam decides otherwise. The tags are `PLTS`, `FRNG`, `FRFX`, `BEAD`, `BDFX`, `CLNS` and `CLFX`. Frozen sounds and held chords have their own: `BREC`, `BRHD` and `REC1`. Adam changed the first three once, with the names, so projects saved with the original Plaits, Rings and Rings FX builds don't load.
- **A stored value keeps its meaning.** If it has to change, raise `stateVersion` and convert old values in `migrateState`. Lists are saved by a stable ID, so their order can change.
- **An engine input keeps its number** (its role). The website and its tests set inputs by number, so add new ones at the end.
- **Old saves keep loading.** Settings saved by the reference build (commit 3051426) must load into every later build with identical values. The only change allowed is swapping the old tag for the new one, which the tests do in `plugins/tests/renamed.py`.

## Mutable's code and licences

- Never edit anything in `plugins/third_party/`. That's Mutable's code, stmlib, the VST3 SDK, SpeexDSP and the other downloaded code. If it needs adapting, write the adapter in our folders.
- Files taken from Native Instruments' (NI's) examples keep their copyright line and get a dated "Modified" line saying what changed.
- Don't copy Mutable's test programs `plaits_test.cc` and `rings_test.cc`. They're under a stricter licence (GPL-3).
- Licence texts ship inside every plug-in and in `site/LICENSES.txt`. The full list is [plugins/LICENSES.md](../plugins/LICENSES.md).

## The website

- **Every plug-in gets a playable page,** made from the same engine code. A new plug-in isn't finished until it plays on the site.
- **Everything Adam should see lives on the site as pages.** It's the shared visual workspace.
- **Write each fact once.** If the page, a test or a tool needs a knob's name, range, default, list or page, it reads the exported table. If the table doesn't have it, add it to the export. Typed copies drift apart.
- **The website uses the plug-ins' engine code directly,** never a copied snapshot.
- **On/off knobs switch with one tap,** on the knob or on its screen, in every plug-in. The page does this for any list whose two texts are exactly `Off` and `On`.
- **Sound is always on.** It starts with the first tap or key, because browsers don't allow it sooner. Adam had the Sound button removed.
- **Keep the site's own look,** called Herbarium: ground `#E6E4DF`, ink `#1B1B19`, self-hosted Inter, 1.5 px ink lines, words with a 2 px underline as controls, an 8 px grid, and breakpoints at 600 and 1024. Green means only "a note is held". New pieces reuse the existing tokens.
- **The panel is a stand-in, not a replica** of NI's hardware or screens.
- **Light theme only for now.** Adam parked dark mode as a separate job.
- **Edit `site/index.html` in place.** Never regenerate it or copy another version over it. That once wiped out work Adam had approved.
- **Never edit `site/architecture.html` or `site/principles.html` by hand.** A script writes them. Any change to `plugins/`, `web/` or the playable page updates them in the same change, or adds an entry to [BACKLOG.md](BACKLOG.md) saying they're out of date. See [the generated pages](STRUCTURE.md#the-generated-site-pages).
- **Check every page change at 390×844 and 1440×900,** at double pixel density: no console errors and no sideways scroll. One known exception: `index.html` scrolls 3 px sideways on a phone. Don't make it worse.
- **Run Impeccable,** the design checker, on site pages only, never on plug-in code. A change adds no new findings. Keep it at the newest version; the installed one is recorded in `.claude/skills/impeccable/VENDOR.txt`.

## Checks before anything lands

Commands and expected results are in [BUILDING.md](BUILDING.md).

- The plug-ins build, and Steinberg's validator passes for each one (47 passed, 0 failed).
- The unit tests (`ctest`) and `plugins/tests/plugin_checks.sh` pass.
- `web/build.sh` rebuilds `site/mi.wasm` exactly as committed, unless you changed the engine on purpose.
- The compiler is exactly **zig 0.17.1**, for the plug-ins and the website. Another version gives different files, so the builds stop if they find one.
- Plug-ins must run on the Maschine+: Linux x86-64, glibc 2.35 or older, and no AVX or FMA instructions.
- Generated files are never edited by hand, and build output (`out/`) is never committed. These built files are committed, and only their scripts may change them:

| Files | Written by |
|---|---|
| `dist/` | `plugins/tools/package.sh` |
| `site/mi.wasm`, `site/param-tables.js`, `web/gen/*` | `web/build.sh` |
| `plugins/tests/param_tables/*.json` | copied from the plug-in build |
| `site/architecture.html`, `site/principles.html` | `web/tools/site_pages/gen.py` |

### A change that shouldn't change anything

Tidying code (a refactor) must not change a sound, a display text, an ID or a saved setting. Prove it:

- **For code in `plugins/` or `web/`,** two scripts compare hundreds of renders byte for byte with the baseline build, commit **3051426**: `plugins/tests/bitidentity_refactor.sh` and `web/tools/bitidentity_web.js`. Both must report `bit-identical to the baseline`. They cover Plates, Frings and Frings FX, which existed then. A newer plug-in has nothing to compare with until Adam moves the baseline.
- **For the page,** run `page_dump.js` and `panel_shots.js` before and after. There must be no difference.

Any difference blocks the change unless you can explain it exactly, and then it still goes to Adam.

**A change that's meant to be heard is a design decision,** not a refactor. It goes through the plug-in's guide first. The scripts allow two kinds:

- New rows at the end of a table, each at its default. Every existing render must stay identical.
- Renders that a change Adam asked for is meant to move. List each one with its reason in `plugins/tests/bitidentity_expected.txt`. A listed render that comes out identical fails too, so the list stays true.

## How work runs

Roles, review rounds, and what Adam sees and when come from his design-buds skill. If your copy differs from [github.com/adamtrabold/design-buds](https://github.com/adamtrabold/design-buds), use the GitHub one. Adam asked us not to restate it here, so this section covers only what's particular to this project.

Before you change code, build and check a fresh clone, so you know it worked when you started. A docs-only change doesn't need that.

### When Adam decides something

1. Write his exact words and the date in [DECISIONS.md](DECISIONS.md), at the top of the right topic.
2. Update the plug-in's guide if it changes what the plug-in does, and this file if it sets a rule.
3. Add it to [LOG.md](LOG.md) when the change lands.

The guides are the source of truth for what a plug-in does: [Plates and Frings](PLATES-AND-FRINGS.md), [Beans](BEANS.md), [Clowns](CLOWNS.md).

### Reviews happen on a fixed commit

Changes have landed in the middle of a review twice, so the review no longer described the code.

1. The builder commits, then hands over the commit hash and its tree hash (`git rev-parse HEAD^{tree}`).
2. A newly started agent reviews. It checks out that exact commit in its own folder (`git worktree add --detach $(mktemp -d)/rev <hash>`), confirms the tree hash, and builds and reviews only that copy.
3. Nothing lands on the branch until the review is back. Fixes get a new commit and another review of what changed.
4. The report is committed as `archive/docs/reviews/<date>-<topic>.md`: the verdict, what blocks the change and the evidence, other findings, and the checks run.

### Several builders at once

Adam wants work done in parallel as much as possible.

- Each builder gets its own branch and its own folder (a git worktree), started from the same commit. Set Adam's commit identity in each one.
- Each needs `plugins/third_party`: copy it in or run `plugins/fetch_third_party.sh`.
- Each uses its own port and temporary folders (`mktemp -d`), and keeps its build output in its own worktree.
- Split the work so branches touch different files.
- One integration branch then merges them in order and runs every check again. A fresh agent reviews the merged result before it lands.

### Landing and publishing

Once a change has passed review, agents merge it to `main`, push, and publish the site without asking.

Wait for Adam only when it needs his answer: a design call, a matter of taste, or a page that's meant to look different. For that page, show him phone and desktop stills first.

Check the commit's author before every push, and never force-push `main`. Agents' notes never go on the site. The steps are in [BUILDING.md](BUILDING.md).

### Keeping records

Adam wants any future agent to be able to pick this up. Do these in the same commit as the work, and a reviewer blocks the change if they're missing:

| What happened | Where it goes |
|---|---|
| Something landed | [LOG.md](LOG.md), new entry at the top: what, why, how it was checked |
| A new rule | this file, the same day |
| A change to how the code fits together | [STRUCTURE.md](STRUCTURE.md) |
| A new or changed build step | [BUILDING.md](BUILDING.md), after running it from a fresh clone |
| What's next has changed | [HANDOFF.md](../HANDOFF.md) |
| A problem outside your task | [BACKLOG.md](BACKLOG.md), with how to reproduce it or why it matters. Don't fix it in passing |
| A plug-in reached a new stage, or fell back | the status table in [README.md](../README.md) |

The status table is always true. Update it on `main` as soon as the stage changes, not when the branch lands. A new plug-in gets its row in both README tables when its design starts. Tick "Works on Maschine+" only when Adam says so.
