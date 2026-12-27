# E: The list and the pattern

*Play from the first screen. Read how it behaves right under it. Decide on a pattern you can fill.*

## How it works

### Pages

| Address | Page |
|---|---|
| `/` | Front door |
| `/beans.html` and six more | Plug-in; `#dry-wet` opens it on that knob |
| `/compare.html#strip` | Compare |
| `/rules.html#where` | Rules |
| `/built.html#engine` | How it's built |

Every page links to the other three. Today's addresses forward.

### Front door
1. Title, "code on GitHub".
2. Seven rows: name, what it is, a pad. Hold to hear it; the name opens it. An effect plays the drum loop, one bar for a tap. A new pad stops the last.
3. Three links.

### Plug-in page, in order
1. **Name.** Tap it for the other six.
2. **The line.** Let go of a control and it says what that control does and any rule behind it. Two lines, always reserved; blank until then.
3. **Panel.** Eight knobs with values, page buttons, bend, strip, sixteen pads. Effects add the drum loop. Tempo, octave, velocity and samples sit under *More*.
4. **How it behaves.** Twelve lines, same order everywhere: pads, voices, release, velocity, pressure, bend, strip, freeze, outputs, saves, loses, unknown. A topic's name opens it in Compare.
5. **Pictures.** Today's moving diagrams, each beneath the line it explains.
6. **Different from the module,** with Adam's words where he decided it.

**Thick knob:** a rule fixed its place. **Box:** selected.

### Compare
One list: the twelve behaviours, then 23 more knob names that modules share. Pick one, see seven rows. Each opens its plug-in there.

*Strip:* Beans moves Wave; Plates moves Morph, or steps chords on chord engines; Clowns does nothing until a jack uses it.

On desktop, **everything at once**: twelve behaviours down, seven plug-ins across. On a phone the same table scrolls sideways inside its frame and the behaviour names stay put.

*Dry/Wet* has three numbered meanings, each with a knob and pad: your sound against the effect; steady tone against grains; wobble and distortion.

### Rules: four questions
- **Should this knob exist?** The rule, then "Any mode should not give me settings that don’t do anything", *Adam, 22 Dec 2026*, then Clowns, which lost five modes to it.
- **Where does it go?** The pattern: pages of eight, rule slots thick, the rest dashed. Page 1's knobs 2–6 are dashed but named, because their order is a rule: where in the sound, size, pitch, density, texture or shape. A module without these keeps its own order. Under the pattern, **Drop one in** lists the seven:
  - **Plates:** knobs 7 and 8 turn thin. *Not a break: it has no Freeze or Dry/Wet.*
  - **Beans, page 4:** *breaks* source, amount, shape, rate. Amounts are on page 2, because they're knobs on the module.
  - **Clowns, page 3:** *breaks* "patching starts on page 4". Waiting on Adam.

  Or fill a blank: name it, answer *can you hear it, in the way this is played?*, get the rule.
- **What's it called?** Type a name. *Reverb: taken. Same thing, or different?*
- **What can never change?** IDs, saved projects, the module's own code.

Every answer ends with **Copy for an agent**: rule, source, your draft.

### How it's built
Pick a plug-in; its files fill the gap. Follow a pad press down; one part opens at a time:

| Part | Files (Beans) | May you change it? |
|---|---|---|
| Wrapper: takes notes and knobs from Maschine+ | `core/vst/` | Yes, but it moves all seven. *The website skips it.* |
| Knob table | `BeadsParams.h` | Add at the end; never reorder |
| **The gap: this plug-in's own part** | `BeadsEngine.cpp` | Yes, this is where you work |
| Shared pieces | `core/engine/` | Yes, but check every plug-in using it |
| The module's own code | `third_party/` | Never |

**Patterns to reuse,** each with who uses it, a live example, files and a copy button:
1. **Two different outputs:** Plates, Frings, Frings FX. Turn Out > Aux and Spread, and hear it.
2. **Instrument and effect from one source.**
3. **Jacks:** source, amount, shape, rate.

**Deeper,** closed: today's code map, build and saving diagrams.

### Flows
- **Play → why:** let go of a knob → the line → its rule.
- **Compare → play:** strip → Beans → touch it.
- **Decide:** question → fill a blank → copy.
- **Fix:** any fact's *source* → file and line → copy.

### States
- **Before sound:** pads look ready. The first press loads all seven engines (826 KB).
- **Loading:** that pad says so, then plays your press even if you've let go. *Today that press is lost.*
- **No sound:** one line, only then: what to tap.
- **Not reviewed yet:** its row says so. Not built: no pad.
- **Unknown on the device:** "not tested on the unit yet", on the fact.
- **Missing line:** "not written yet".

### Phone and desktop
**Phone:** one column; one topic, or one pattern page, at a time. **Desktop:** behaviour beside the panel, the full table, all pattern pages side by side.

### Sources
Knobs: exported tables. Behaviour, meanings, breaks: `BEHAVIOUR.md` (new). Rules: `STANDARDS.md`, slots tagged. Parts, patterns: `STRUCTURE.md`. Stages: `README.md`. Quotes: `owner.md`.

### An eighth plug-in costs
Its table, twelve lines, "same or different?" for shared names, a README row, and the page code a plug-in needs today. The rest generates itself.

## Coverage

| Job | Where | Met |
|---|---|---|
| 1 Play | Front door, plug-in | Yes |
| 2 Behaviour | Under the panel | Yes* |
| 3 Compare | Compare | Yes* |
| 4 Why | The line, Rules | Yes |
| 5 Decide | Rules | Yes |
| 6 Built | How it's built | Yes |
| 7 Reuse | Its patterns | Yes |
| 8 Trust | *Source*, unknowns | Yes* |
| 9 Fix | *Source*, copy | Yes |
| 10 Share | Front door | Yes |

\*Needs `BEHAVIOUR.md`, which isn't written.

**Honest weakness.** The full panel is one tap further away than today.

## How it looks and feels

**The front door is seven pads.** Name on the left, pad under your right thumb, 48 px tall. All seven fit on the first screen in the sketch, so nobody scrolls before hearing something. Only the pad you're holding is green.

**The panel fits one phone screen.** About 590 px from the name to the last pad, because bend and touch strip share a row.

**The top line changes only when you let go.** Two lines are always reserved. *My push:* don't leave it blank before the first touch, because an empty gap looks broken. Say what the plug-in is: "A steady tone and a cloud of grains."

**One meaning per mark.**

| Mark | Means |
|---|---|
| Thick ring | a rule fixed its place |
| Dashed ring | yours to fill; a name in it means the order is fixed |
| × | not where the rule puts it |
| Box | the one you touched |
| Green | sounding now |
| Grey | nothing here |

Nothing else may be thick, not even an open part or a selected row.

**Dropping a plug-in into the pattern** is the moment to get right. Its knobs land together in about 150 ms and rule rings hold still. The × marks arrive just after, then the verdict: *Fits*, or *Breaks it, for a reason*. A break is never red. The reason has the same weight as the rule.

**Compare** plays its meanings one at a time. Names never move when you change the question, only the answers.

**How it's built** opens one part at a time, in place. "Change it?" is the last line of every part, so you can skim for it.

**Where it's still weak**
- **Rules asks the most.** The pattern, a draft, an answer and three more questions share one phone screen. If it feels crowded, the pattern gets its own page.
- **The whole table on a phone** shows two plug-ins at a time. It's for looking around; picking one behaviour is quicker.
