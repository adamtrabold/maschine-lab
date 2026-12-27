# Jam: the site as the design system

## Pass 1, turn 1: systems

### Jobs, from the owner's words (written before the brief)
1. See how a plug-in behaves, in every mode (the behaviour table).
2. Learn how these things are built: the parts and how they connect.
3. Make a decision about something new, and know it fits.
4. Play a plug-in to test it.
5. (inferred) Go from a sound or knob to the reason it's like that, and back.
6. (inferred) Compare plug-ins: what's shared, what's an exception.
7. (inferred) Trust it: know the page matches the repo today.
8. (inferred) Get from "that's wrong" to the file an agent should change.
9. (inferred, added after the brief) Someone he shares it with gets what this is within a minute.

### Thrown away
The first idea: six tabs (Play, How it works, Patterns, Decisions, Architecture, Status). It sorts by kind of document, so the knob is in one tab and its reason in another. Status isn't a place either; it's a mark on the thing.

Drawn by a random generator: *crosswords, air traffic control, knitting charts, case law* · *no menu, reader answers first, begins at the end, only shows differences* · Oblique Strategy: *Repetition is a form of change.*

### Three structures, different in kind
**S1. The instrument is the site.** No menu. Whatever you touched last is explained beside the panel: what it does, which rule put it there, who else has it. You learn by playing. *Weak at:* questions that aren't about one knob.

**S2. The chart is the site** (knitting chart). Seven plug-ins down, one thing across: knob 1–8, strip, pads, Freeze, outputs, what saves. Sameness goes quiet, difference shows. Tap a cell and that plug-in opens at that knob, ready to play. The behaviour table and the plug-in switcher become one object. *Weak at:* a first-time visitor.

**S3. The question is the site** (case law). It opens on "What are you deciding?" and answers with rulings. *Weak at:* just wanting to play.

### Interaction ideas
**1. Last touched is explained.** No help mode, no "?" buttons. Turning Freeze plays it *and* explains it, so one-tap switches keep working.

**2. The chart that mutters.** Checked in the seven tables today: Dry/Wet is knob 8 in all five plug-ins that have it, Freeze is knob 7 in all four. That repetition *is* the rule, visible before you read it. Then the breaks: Spread is on the last page in Plates and Frings, but first on page 2 in Clowns, because there it's a different thing with the same name. On a phone: pick one thing, see seven rows. No sideways scrolling.

**3. Rulings, not principles.** Each rule is a case: the question, the ruling, his words and date, who follows it, the exceptions, what it replaced. Example: "Does a mode stay because the module had it?" No. "it shouldn't be there at all." Clowns lost five of six modes. `STANDARDS.md` is already close to this shape.

**4. The blank** (crossword). A new plug-in's page 1 as eight empty slots, some already spoken for: 1 is the kind of sound, 7 is Freeze, 8 is Dry/Wet. Put a knob in a slot and it asks before it tells: *Can you hear it? In the way this is played? Does another setting switch it on?* Your answer first, then the ruling and a real plug-in that did it. It ends with a filled page he can copy to an agent. This is "how you should make decisions" as something you do.

**5. Follow the note** (air traffic control). Architecture as a journey, not a file map: a pad press is handed from stop to stop until it's sound. Each stop says what it does, its file, and *may you change this?* (Mutable's code: never.) It must be honest that the web page skips the plug-in wrapper the Maschine+ uses.

**6. Begins at the end.** The full list of everything sits at the bottom of every page, like a book's index.

### Flows worth testing
- *Play → why:* turn a knob → its explanation → its ruling → the other plug-ins on it → play one of those.
- *Compare → play:* chart → odd cell → that knob, live.
- *Decide:* the blank → a question → the ruling → copy the page.
- *Wrong → fixed:* any fact → its source file → copy a line for an agent.

### My lean (challenge it)
S2 as the spine, with idea 1 inside every plug-in; rulings are what both link to. The blank is an eighth row on the chart: the plug-in that doesn't exist yet. But a chart may be a cold front door, so perhaps Plates sits open and playable under it.

### Needs care
- **Sources.** Knob positions come from the exported tables. Strip, pads and Freeze behaviour has no single file yet (BACKLOG 95, step 6). Agents and the page must read the same new one.
- **"Same name, different thing"** can't be computed from names; someone has to state it in that file.
- **Rulings** must be generated from `STANDARDS.md`. They must stay cheap for agents to read.

**For the visual designer:** what does "sameness goes quiet" look like in Herbarium? And can the chart make someone want to press it?

## Pass 1, turn 2: visual

### Can the chart be a warm front door?
**No.** On a 390 phone, seven plug-ins by eight knobs gives cells about 40 px wide: too small to press, too small for "Harmonics". A chart also answers a question you already have, and a visitor has none yet. What makes you want to press is sound.

The chart is still the best thing in turn 1. It should be the *second* thing you meet, reached from a knob you're already holding.

### Drawn by a random generator
*cooking show, playground, taxidermy drawer, weather map* · *you can only subtract, only one thing on screen, sound comes before sight* · Oblique Strategies: *Do nothing for as long as possible*; *Disconnect from desire.*

Weather map: dropped, a costume.

### Directions, different in kind

**V1. Sweep the chart** (one thing on screen, sound before sight). You see one knob, thumb-sized, and one pad. Swipe sideways and it's the *same knob on the next plug-in*, still sounding. On knob 7, it goes Timbre Env, Velocity, Polyphony, then Freeze four times. You learn the rule through your thumb. *Weak at:* overview, and anything on desktop.

**V2. Lift the lid** (taxidermy drawer). Architecture stops being a page: it's the underside of the instrument. Drag the panel up and the parts are pinned beneath it, each knob's line running down to the part it moves. Hold a pad and the route it takes darkens. Mutable's parts keep the dashed outline they have today: look, don't touch. This is "Follow the note" with a place to live. *Weak at:* rules that cover several plug-ins.

**V3. Break the rule** (playground). A rule is a toy you can misuse. "Dry/Wet is knob 8": move it to knob 1, switch plug-in, and try to find it without looking. You feel the reason before you read it. Only the page's layout changes, never the engine. *Weak at:* rules with nothing to feel, like "IDs never change". Those stay as plain rulings.

**V4. Cross it out** (cooking show, only subtract). A plug-in is what's left after the cuts, so start with everything the module had and strike lines through it. Clowns shows six modes with five struck. Tap a struck one: it plays in Clowns FX, beside his words, "it shouldn't be there at all". You hear the decision. Pairs with the blank: strike first, then fill eight slots. *Weak at:* a plug-in with no module behind it.

### Sharper versions of turn 1
- **Last touched is explained, but only when you let go.** Do nothing while a finger is down; text that changes mid-gesture ruins playing. On release, one line appears in a fixed two-line space, so nothing below it jumps. It goes *above* the knobs, because the hand covers what's below.
- **The chart that mutters, in Herbarium.** Same as its neighbours: hairline, grey, no word. Different: 1.5 px ink and the word. So knob 8 is five quiet marks, with "Morph Env" and "Pressure" standing out. On a phone it's one knob and seven full-width rows, each big enough to press. Desktop gets the grid.
- **"Same name, different thing"** needs a mark of its own, or quiet will lie. I'd print the word with a short gloss: "Spread · of the grains" (wording to check against the spec).
- **Rulings** open with his words at reading size, then the rule.

### The first screen at 390
Today the pads start about 590 px down, under seven tabs and a page of settings. Instead:
1. One sentence saying what this is.
2. The plug-in's name, which you swipe or tap to change.
3. The eight knobs, each with its value beside it instead of in a separate black screen.
4. All sixteen pads, reachable without scrolling.

Sound starts with the first press. Nothing moves until then. Lamp green still means only "note held": the page's one colour, put there by your finger.

### Drop
- S3 as the front door. Keep its rulings.
- The full index at the foot of every page. Make it one page.
- "4 unknowns" in the header. Put each unknown on the thing it's about.
- The stacks of boxed label-and-fact rows. Equal weight, so nothing gets read.

### My lean (challenge it)
The instrument is the door. From any knob there are three ways on: **across** (the same knob on the others: V1 on a phone, the chart on desktop), **under** (the lid), and **why** (the ruling, breakable where it can be). V4 and the blank are where you go to make something new.

**For the director:** is three moves one idea, or three? If only one survives, I'd fight for *across*.
**For systems:** where does someone land who arrives with a question and no knob?

## Pass 1, turn 3: director

### One idea or three?
**One, if it's this: every fact hangs on something you can hold.** Across, under and why are three questions about the same knob. *Across* and *why* stay; *under* leaves the knob.

But the hardest reader is deciding about a plug-in with no knobs yet. So the big idea, and my test for everything: **the site is for the next plug-in. The seven are its evidence.**

Random draw: *sewing pattern, recipe card, card game rules, dictionary*. Card game rules is dead: a hand-written tour is a second copy, which is how the principles page went stale.

### My directions

**D1. The dictionary.** The site is its words: Dry/Wet, Freeze, strip, "two outputs". An entry has numbered meanings, who uses each, his dated words, and a knob you can turn.
> **Dry/Wet** · knob 8 · 1. your sound against the effect (Frings FX, Beans FX, Clowns FX) · 2. steady tone against grains (Beans) · 3. wobble and distortion (Clowns, and Clowns FX in Resonestor)

The seven tables hold 349 knobs but only 159 names. This is where someone lands with a question and no knob: they look up the word. *Weak at:* seeing one whole plug-in.

**D2. The block** (sewing pattern: one master shape every garment is cut from). One panel, eight slots, drawn once. Each slot shows what the plug-ins agree on: 3 is Size in four of seven, 7 is Freeze in four, 8 is Dry/Wet in five. Press a slot to see all seven, then play one. Leave it empty and it's systems' blank. Eight slots fit a phone. *Weak at:* a stranger who wants sound first.

**D3. The plain one.** Play and Read. Each plug-in has one page: playable on top, its behaviour below. Then rules, then how it's built. Draw it as well as the others, because it may win.

### Push
- **The chart:** quiet by *meaning*, not name. "Five quiet marks" on knob 8 is wrong: that's three meanings.
- **V1, sweep:** lovely on a phone, as a way through the chart. Don't promise one unbroken sound: effects need the drum loop, instruments need a note.
- **V2, the lid:** make it a whole option, but drop a line from every knob to its part. That's 349 to keep by hand. Draw the shared route once, with one gap where each plug-in's own part drops in.
- **V4, cross it out:** the best way to *hear* a decision. It opens the blank; it isn't a site.
- **The first screen:** yes to values beside knobs. It's still the same general form. Values must stay tappable; he asked for that.
- **Explain on release:** yes.

### Kill
- S1 as its own option (it's inside the instrument one) and S3 as a front door (its rulings live on).
- V3, break the rule, as a direction. Without looking, glass gives you nothing to find.

### The two worries

| Option | One source? | An eighth plug-in |
|---|---|---|
| Instrument | tables, plus the new behaviour file | one more name; today's tabs already wrap |
| Block | tables; "same thing?" must be stated once | counts change by themselves |
| Dictionary | same, plus rules tagged by word | adds a name to old entries, a few new words |
| Lid | shared route once; each plug-in's part in its own file | fills the gap |
| Plain | tables, behaviour file, rules | one more page |

All five need the behaviour file (BACKLOG 95, step 6). Meanings go in it too. If a plug-in's row is missing, the page should print "not written yet", never leave it out quietly.

### What he should see
Five sketches that differ in what you *meet first*: an **instrument**, a **block**, a **word**, the **underside**, a **plain page**. Mixing comes after he reacts.

My bias, so push it: the block, the only one where learning the rules and making the next plug-in are the same act.

**For systems:** does the block survive Plates and Frings, which agree with the others on so little? And what's the smallest behaviour file that feeds all five?
**For visual:** what makes the block worth pressing before you know what it is?

## Pass 2, turn 1: systems

### Does the block survive Plates and Frings?
**As eight slots of agreement, no.** Frings and Frings FX are one module; so are the other pairs. Count modules, not plug-ins, and Size, Pitch, Density and Freeze are in **two of four**. Plates shares no page-1 name with anyone.

**As a pattern with seams, yes.** Across all pages:
- **Fixed in all four modules:** Attack, Decay, Sustain, Release on page 3, knobs 1–4.
- **Fixed if you have it:** knob 1 is the kind of sound; Freeze 7; Dry/Wet 8; two different outputs on the last page.
- **Free:** the rest of page 1.

So draw rules as seams and leave the rest blank: *this one is yours to decide.*

**No knob in hand?** They land on a word: Freeze, strip, saving.

### The smallest behaviour file
One file, `docs/BEHAVIOUR.md`. One flat line per fact: `plug-in.topic: sentence | how we know`.

```
- beans.strip: Moves Wave, until a jack uses it. | code BeadsEngine.cpp "uses.strip ? 0.f : stripLp_" | unconfirmed
- beans.freeze: Holds the grains sounding now. | code BeadsEngine.cpp "synth_->save(heldChord_)"
- beans.unknown: Does a frozen sound come back after you reopen the project? | device
- word.Dry/Wet: tone against grains | beans
- word.Dry/Wet: wobble and distortion | clowns
```

**Twelve topics:** pads, voices, release, velocity, pressure, bend, strip, freeze, outputs, saves, loses, unknown. Knob names, ranges and pages stay in the tables. `word` lines exist only where one name means two things.

**Agents** search `.strip:` for all seven or `beans.` for one. **Pages** are generated from it, using the check we already have: if the quoted code is gone, nothing publishes. It can't catch a wrong sentence; the reviewer does.

**Tested today:** Beans' twelve lines and all seven strip lines parse, and Beans' ten code quotes were found. Beans is 172 words, so expect about 1,200 in all. The strip question costs 99 words; that test agent read 227 KB.

**A new plug-in adds** twelve lines, plus an answer for each name another module already uses: *same thing, or different?* Today 43 of 159 names cross modules.

### On the underside
I'm not giving it a file. It can't compare, decide or show behaviour without borrowing another option, so it fails four jobs alone. Its drawing, the shared route with one gap, becomes "How it's built" in all four concepts.

## Pass 2, turn 2: visual

### What makes the block worth pressing cold?
**Not the blanks.** An empty form asks for work. What you want to press is a name that *fills* it. So the block sits above the seven names and two rows of pads. Tap Beans: its knobs drop into the blanks, the inked rules stay put, and the pads play. Tap Clowns and the blanks change again. The ink that didn't move is the rule, and nobody had to explain it.

That makes B an instrument with its rules showing. It also answers systems' worry about Plates: Plates fills nearly every blank its own way, and you see that at a glance.

**Ink is the whole visual language.** Thick is a rule, thin is this plug-in's choice, dashed is undecided. Three weights, no colour, no legend after the first minute. Any concept can use it.

### Where I'd push
- **C: kill it as the site, keep it as a page.** Its best screen is Dry/Wet, and that's one word in 159. "Reverb: taken" is its other great moment, and it works just as well when you name a knob in B.
- **D: the one to beat.** The seven pads make it the quickest to understand. Its Rules page is where it goes flat, and B's block would fix exactly that.
- **A: fine, but it teaches nothing until you ask.** B with a plug-in dropped in does everything A does, plus the ink.

**If I had to choose today:** D's front door and Compare, with B's block as the page where you decide. But he should react to them unmixed first.

**For the director:** can you tell thick from thin at a glance on the sheet? If not, B has no idea left.

## Pass 2, turn 3: director

**I'm changing my mind on mixing.** I said it should wait until he reacts. But D is missing B's best half, B is missing D's front door, and neither gets to 9 alone. Draw the mix as **E**, beside the four, so he can still see what each part came from.

**C: kill it as the site.** It stays on the sheet, scored, as a rejected one. Its playable meanings go to Compare; its name check goes to B's draft.

**The underside goes in "How it's built".** Agreed, but it isn't finished: the same four boxes sit in all four concepts, and that's the part he asked for first.

**Thick against thin:** I can see it at both sizes. What I can't tell is what it means, because thick also marks the last knob touched (A), the selected row and the gap. Thick means "a rule fixed this" and nothing else. Selected gets a box.

**"The ink never moves" isn't true yet.** Drop in Plates and knobs 7 and 8 stop being Freeze and Dry/Wet. Beans' page 4 and Clowns' page 3 break the patching rule. Draw those breaks: they teach more than a perfect fit.
