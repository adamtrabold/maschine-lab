# Decisions

What Adam decided about these plug-ins, the website and how agents work, in his own words. Look here before you undo something that seems odd.

**Adding to this file:** the moment he decides something, put it at the top of the right topic, with the date and his exact words, typos and all. If two decisions disagree, the later date wins. Keep the old one under the new one as "Before that".

Text in quotation marks is his, or the label of an option he picked. Everything else is a plain summary. Newest is first in each section. The plug-ins began with the names of the Mutable Instruments modules they copy, so older quotes say Plaits (now Plates), Rings (now Frings), Clouds (now Clowns) and Beads (now Beans).

## Contents

- [Every plug-in](#every-plug-in): [what we build](#what-we-build) · [settings](#settings) · [knob order](#knob-order) · [outputs and level](#outputs-and-level) · [patching and modulation](#patching-and-modulation) · [names](#names) · [saving](#saving) · [presets](#presets) · [testing on the Maschine+](#testing-on-the-maschine)
- [Plates](#plates)
- [Frings and Frings FX](#frings-and-frings-fx)
- [Beans and Beans FX](#beans-and-beans-fx)
- [Clowns and Clowns FX](#clowns-and-clowns-fx)
- [The website](#the-website)
- [Docs and how agents work](#docs-and-how-agents-work): [docs](#docs) · [rules](#rules) · [asking him things](#asking-him-things) · [teams, landing and publishing](#teams-landing-and-publishing)
- [Parked, or no](#parked-or-no)

## Every plug-in

### What we build

- **Make the plug-ins stable and well built before they go on the Maschine+, in a way later plug-ins can reuse.** 2026-12-21: "I want rings fx too. I want to get the plugins to as stable as possible state before pulling them to machine. I want them built to best practices which your team is checking. I want them to follow principles and approaches I can use in the future. I want the website playground to be built the same." This started the clean-up of the code into shared parts.
- **The work is Mutable's modules on the Maschine+, not the older list of instruments.** 2026-12-21: "We talked about porting plaits and rings to machine" and "You’re confusing stuff from before they opened the source code"
  - Before that: a build order that put Plaits and Rings first, then others. 2026-11-11: "i'd say plaits and rings are top (i use them a ton on my eurorack), then hurdy gurdy, then drone, then chords"
- **Break the code into separate parts that future plug-ins can use.** 2026-12-21: "i want a handoff yes but i want an architectural diagram with how this plugin works and how all the code is set up and next i want a team to double check everything is set up that way and then logically break off and do testing and making the pieces modular and non-monolithic as much as possible so that we can take these principles and sturctures easily into future plug ins." He wanted later agents to do it: "i want the handoff to have future agents do this not you"
- **Go ahead with custom plug-ins on the Maschine+.** 2026-12-18: "i havent updated yet but yes im fine with the unlock go ahead and spin up a team(s) to tackle this and i can test once i get it rolling"
- **Agents do the work, and it has to be shareable.** 2026-11-11: "i dont want to do any of this myself, and i want everything to live in the file so i can share it"
- **Mutable Instruments modules are what interests him most.** Before 2026-12-18, day not recorded: "the ones im most interested in ... getting mutable instruments stuff in there (closer to source is fine)"

### Settings

- **Every setting does something you can hear, in the way that plug-in is used.** 2026-12-22, about Clowns modes that made no sound from the pads: "Any mode should not give me settings that don’t do anything. It’s fine if there are disabled ones sometimes that turn on when another setting is set a certain way, but cases like this where it doesn’t work in a way core to the way it’s used (eg this is an instrument and the mode is for sound processing not playing) it shouldn’t be there at all" An instrument has no sound-processing modes.

### Knob order

- **Plates, Frings and Frings FX follow the knob-order rules too.** 2026-12-22: "There are new standards for a few things in the maschine lab repo. Make sure plates and frings follow them" Shown pictures of every page, before and after, he said: "Proposed is great" Frings has one exception: see [Frings and Frings FX](#frings-and-frings-fx).
  - Before that: the rules covered only new plug-ins. 2026-12-22: "Yes, for new plug-ins (Recommended)"
- **All plug-ins share one knob-order pattern.** 2026-12-22: "What rules can we write about knob order so all of our plugins follow a similar ux pattern" The seven rules are in [STANDARDS.md](STANDARDS.md).

### Outputs and level

- **Blends always match in level, even if they then clip.** 2026-12-21: "Wait maybe clipping is fine and the user should just turn it fown" Asked whether to remove the limit that held blends back, he chose: "Yes, remove the cap"
- **Match the level automatically wherever a blend comes out quieter.** 2026-12-21: "Yes do it for any settings  that get quieter" He first asked about Rings' blend: "Can you build in an offset?" Offered three ways, he chose: "Automatic level matching"
- **A module with two different outputs gets an "A > B" knob and a Spread knob.** 2026-12-21: "Log this in architecture and patterns — when there are two separate outs that are different than standard stereo out it should work like this" The full rule, as he sent it for new modules the same day:

  > "If your module has two outputs that are different sounds (not a stereo pair, like Plaits OUT/AUX or Rings ODD/EVEN), expose them as: an "A > B" knob, 0–100%, named for your module's own outputs (0% = A only, 100% = B only, in between = blend); a "Spread" knob, −100% to +100% (+ puts A left and B right, 0% = blend in both channels, − swaps the sides); both on the last page, added at the end of the param table; defaults that reproduce the module's usual sound; automatic level matching wherever a blend comes out quieter than the two outputs heard separately, never louder than the louder output"

  > "The shared code for this (core/engine/OutputPair.h) is still in review on the feat/outputs branch. Don't write your own version: build your plug-in so it can use OutputPair once that lands, and note in your hand-back where you'll hook it in."

  "Never louder than the louder output" was replaced later that day, when he had the limit removed (above).
- **Spread is in, and goes negative to swap left and right.** 2026-12-21: "Ok yes this is correct. But spread is probably now a good idea thinking it back." Asked to build it on Plaits, Rings and Rings FX, he said: "Yes and also let spread go negative 100 which would flip left right signal"
  - Before that: no Spread. 2026-12-21: "Ok match rings to plaits and forget the whole spread thing"
  - Before that: a width knob that works only when both outputs are blended. 2026-12-21: "Well first there should be a select on both to either just put the out as out or just put the aux as out or blend. I’d blend is selected the width knob would activate" He picked its name, "Spread", and its place, "Yes, last page". When he then said "Stop asking questions and answer mine dammit", an agent assumed the rest: Plaits keeps Out > Aux and gains Spread, and Rings and Rings FX gain Odd > Even and Spread. That was the agent's guess, not his words.
- **Each plug-in's output knob is named for its own module.** 2026-12-21: "Don’t call them the same thing — but have it be the same separate 0-100 control for each out" So Plates has Out > Aux, and Frings and Frings FX have Odd > Even.
- **Both outputs of a module must be reachable.** 2026-12-21: "We need to figure out a way to get those various output channels in there - merging with a mix knob or selecting the output type"

### Patching and modulation

- **A note can be a patch source, with a choice of fixed pitch or following the key.** 2026-12-18: "oh i like 3 with a control for how pitch could be fixed or the key" This answered his question about choosing sounds by voltage: "sometimes id patch a cable at a certain voltage to hit a certain morph setting for example so i could hit a kick then snare then hi hat or whatever with one cable and one module. how would that be achieved here"
- **The plug-in has its own ADSR envelope** (attack, decay, sustain, release). 2026-12-18: "no the plug in needs its own adsr control thrers no adsr to patch in on maschine"
- **Every input has its own LFO.** 2026-12-18: "i feel like each input should have its own lfo"
- **The module's inputs can be patched, and the touch strip is a control.** 2026-12-18: "idk these modules are patchable into any modifier -- right now there's no way to patch anything into them. the one thing we have control of is the touch strip which could be fun. also the idea the you could set an lfo to each of those inputs would be amazing."

### Names

- **The names are Plates, Frings, Beans and Clowns, plus an FX version of all but Plates.** 2026-12-21: "Yes but plaits is plates clouds is clowns rings is frings" He asked for the names in the repo straight away: "Put the name in the repo I just fixed it with the agent" The Beans and Clowns names are under those plug-ins.
  - Before that: use Mutable's own names for now. 2026-12-18: "lets name these rings and plaits direclty instead of these new names. mutable is open source and ill change before i actually put it on the maschine or publish it"
- **Rename everything inside Plates, Frings and Frings FX, not just the names you see.** 2026-12-21: "Change names of. plaits to plates, and rings to frings" Rings FX becomes "Frings FX". Asked how deep the rename goes: "Everything, IDs too" Asked about the hidden tag at the start of saved settings: "Change it too"
- **That rename leaves Beans and Clowns alone.** 2026-12-21: "Oh fuck no only change plates and frings", "I have teams working on beans and clowns", "I’ll have them deal with the internals I don’t want their code fucked yp" and "No read what I said. Plates and frings and frings fx are done. You are fine to change everything there. Clowns and beans are in progress" Beans and Clowns were still being built then.
- **The rename may break old saved projects.** 2026-12-21: "I don’t have any old projects using them so renaming is fine"

### Saving

- **Plates projects may play louder after level matching.** 2026-12-21: "Yes, louder is fine" This affects projects saved with Out > Aux between 0 and 100 %, by up to about 4 dB.
- What has to come back when you reopen a project with a frozen sound: see [Beans and Beans FX](#beans-and-beans-fx).

### Presets

- **He wants a way to save presets.** 2026-12-21: "Someday — I’d need to make presets and stuff. Would be cool to have a way too we should make it the next task on the roadmap. I’d like a way to save presets." The question was about showing presets in the Maschine+ browser. Not built yet.

### Testing on the Maschine+

- **Remove the one-page backup version.** 2026-12-27: "Sure" It existed in case the Maschine+ showed only one page of knobs, which it doesn't.
- **The touch strip is the next thing to explore.** 2026-12-26. His exact words weren't recorded. An agent's summary says he wants to go deep on it.
- **More than one page of knobs shows on all seven plug-ins.** 2026-12-26: "Multiple pages were on all of them"
- **All seven plug-ins work on his Maschine+.** 2026-12-26: "Beans too. And both fx versions. everything is tested and working"
  - Before that: Clowns only. 2026-12-26: "We can mark clpwns as tested in the readme"
  - Before that: Frings FX. 2026-12-21: "Frings fx is fine too"
  - Before that: Plates and Frings. 2026-12-21: "Plates and frings work— the others are in progress. Add a status table to the readme and make it part of operating procedure to update as you build (for all agents)" The status table is still a rule.

## Plates

What it does: [PLATES-AND-FRINGS.md](PLATES-AND-FRINGS.md).

- **OUT can go left and AUX right, but the blend stays the default.** 2026-12-21: "Yes, as an option" The Spread knob does this now. When he asked "Oh so I can already turn aux and out all the way off if I don’t want them?", the answer was yes: Out > Aux goes from only OUT to only AUX.
- **Add tremolo: an LFO on Level.** 2026-12-19: "sure" It works while a note is on.
- **Use the bigger chord set, but don't pick chords with pads.** 2026-12-18: "yeah we should enable the extended chord set, but it doesnt seem like hitting a pad to select chord type and playing a root on the right would make sense with that many options. maybe there could be a knob to either have the pitch mod control pitch or chord shape? or maybe the touch strip just does that on chord setting" There are 17 chords, and the touch strip steps through them.
- **Wander is called Random Mod.** 2026-12-18: "i dont want it predictable -- i just want to know what the word means as wander feels more like drift or something. maybe random mod?" and then "yeah" Frings has it too.
- **Random modulation can follow the clock.** 2026-12-18: "i like the fork idea. it should also be able to sync to clock and then have clock divs" Frings has this too.

## Frings and Frings FX

What they do: [PLATES-AND-FRINGS.md](PLATES-AND-FRINGS.md).

- **Tune works as it does on the module, and the layout changes instead.** 2026-12-22: "I want it to work like the module so don’t change the functionality change the layout" Velocity and Pressure are on page 1. Tune and Bend are on page 2.
  - Before that: Tune and Bend were on page 1, in the layout he approved with "Proposed is great" (2026-12-22).
- **Frings' stereo can be narrowed to mono.** 2026-12-21: "Yes, add a width knob" This became Spread: see [outputs and level](#outputs-and-level).
- **What Frings FX does with pitch after you let go of a pad is a knob.** 2026-12-19: "Make the a b decision a knob choice — not sure how to word it." An agent named it Pitch Hold. On keeps the last pad's pitch, and Off goes back to the Note knob. On is the default.
- **The touch strip steps through chords on Sym Chord and the Peace models.** 2026-12-19: "yes"
- **Chords play through one Rings, as on the module.** 2026-12-18: "just do it like the actual module does whatever that is."
  - Before that: he asked for notes to land together. 2026-12-18: "re a or b wouldnt we instead want them to just strike on top of each other"
- **Notes played together strike together, with no added gap.** 2026-12-18: "i think it should just not block multiple strikes at once. i dont want a programmed distance"
- **The number of notes at once is limited by Polyphony, as on the module.** 2026-12-18: "im fine witha maximum if thats how it works irl"
- **Add a Clip switch.** 2026-12-18: "yeah add the clip switch" It starts on.
- **Let it clip.** 2026-12-18: "yea let em clip clipping isnt always bad. that can be controlled right?" He was told the Peace models went slightly over the limit. That turned out to be a measuring mistake: they peak below it. The Clip switch stayed.
- **Include the module's hidden models.** 2026-12-18: "yeah sure that's great." These are the Peace models.

## Beans and Beans FX

What they do: [BEANS.md](BEANS.md).

- **Knob 1 on Beans FX is Feedback.** 2026-12-22: "Feedback first (Recommended)"
- **Beans' knobs follow the same order as the other plug-ins.** 2026-12-22: "Make sure knob order follows patterns from other plugins and is logical. I’ve noticed between you and clowns (don’t fix that one) the model/engine/bank are all in different places. I’m not sure if that makes sense or not" Bank is knob 1 on Beans.
- **The name is Beans.** 2026-12-21: "Great let’s change the name from beads to beans"
- **A frozen recording is saved with the project, along with every setting.** 2026-12-21: "The frozen recording has to save. If I save the project, close it, and open it up, it needs to be there with all the same settings and stuff"
- **Build the module as it is, with no invented features.** 2026-12-21: "I want to just build the module for maschine" The three concepts (Kit, Hold and Grid) were dropped.
- **No Random Mod, because the module has its own randomness.** 2026-12-21: "Yes remove custom randomness if it already comes with it"
- **Build Beads next.** 2026-12-21: "Following the principles of the maschine labs repo, and my own build standards and processes, let’s build another module — mutable instruments’ beads. Get a team goin."

## Clowns and Clowns FX

What they do: [CLOWNS.md](CLOWNS.md).

- **Clowns is only Resonestor, with no Mode knob. All six modes are in Clowns FX.** 2026-12-22, his answer about settings that do nothing: see [settings](#settings). The same day he asked "Why does granular only play at c4?" With nothing coming in, Granular plays its own feedback, and any other note shifts it again on every pass.
  - Before that: Clowns had all six modes and opened in Resonestor. 2026-12-21: "Resonestor (Recommended)" Clowns still opens there, and Clowns FX opens in Granular.
  - Before that: the pad version offered both the Parasites sound (Resonestor) and a feedback drone. 2026-12-21: "Yes but I want both parasites and drone iptions"
- **Build the additions.** 2026-12-22: "You can build all the stuff too" These are AutoFreeze, freezing from the touch strip and the 4-second recording. All are in Clowns FX.
- **Don't hold a pad to plant a drone under other notes.** 2026-12-21: "That’s the one I don’t think is useful — two bots at once I’d just want to play two things" For two sounds at once, load Clowns twice.
- **Keep the additions, and make them work well.** 2026-12-21: "I actually like those additions — we just need to figure out how to make them work well"
  - Before that: an agent had dropped them as inventions, after he asked for a plain rebuild (next entry).
- **Clowns is the Clouds module rebuilt as a plug-in, not a new instrument.** 2026-12-21: "What does it mean to not skip concept rounds? I think this is positioned incorrectly, what I meant is I just want to be rebuilding the module as a plugin…yalll went off and concepted new instruments"
  - Before that, 2026-12-21, he was choosing between three concepts for the effect: "I like all of these . What if the tougher controlled freeze? Or could we use a pad of it’s in fx mode? I doubt it" An agent read "tougher" as the touch strip.
  - On the way there he asked "How does the unit work I can’t remember?", "I guess I’m not understanding the workflow of these options diagram it out for me" and "Before I decide research how other maschine instruments handle granular synthesis — I think it has one?" None of these was a decision.
- **The name is Clowns, and it's final.** 2026-12-21: "Sorry it’s not an idea it’s final haha"
  - Before that: "Had a name idea - clowns instead of clouds" (2026-12-21)
- **Build our own, without trying the free versions first.** 2026-12-21: "This is all free let’s build my own"
- **The list of 12 things Clouds should be good for is right.** 2026-12-21: "Looks right"
- **Research popular modified versions of Clouds.** 2026-12-21: "Have the team also research popular mods" Oliverb and Resonestor come from one of them, Parasites.
- **It can make sound by itself.** 2026-12-21. He asked "Does it come with a sound source?" and was told no. He asked again, "It doesn’t self oscillate?", and was right: with Feedback up it does in Granular, Spectral and Loop, once any sound or hiss gets in.
- **Build Clouds next.** 2026-12-21: "Following the principles of the maschine labs repo, and my own build standards and processes, let’s build another module — mutable instruments’ clouds. Get a team goin."

## The website

- **The site waits until the docs are sorted out.** 2026-12-27, asked which site concept to build: "Before we deal with the site let’s deal with docs — there are so many files now I’m not sure how to navigate this myself though I’m sure it’s helpful for an agent. It feels like there is more stuff than needed or what is there is also written really oddly" No concept is chosen yet.
  - Before that: the site came straight after the docs. 2026-12-27: "You’re just clacking up docs don’t worry about roadmaps. Push the cleaned up docs if you’ve verified their correctness and then do the site"
- **The synths-to-go site is a reference, not something to copy.** 2026-12-27: "Note for the web design part — the synths to go site is *not* perfect…make the best decisions for this don’t just copy that verbatim"
- **The site explains how everything works, like a design system, and has playable versions.** 2026-12-27: "things like the behavior table should either be or also be on the website .. I think it should (like the synths to go project) outline the architectural facts and information about how these things are built. Think of it like the design system…playable versions for testing yes but also “here’s how all this stuff works and how you should make decisions”"
- **Under the site title there's only the GitHub link.** 2026-12-22: "Remove everything but the code on GitHub link in the copy underneath the site title"
- **No status line, but a link to the repo.** 2026-12-22: "I don’t need the status line. I do need a link to the repo somewhere."
- **Sound is always on, with no sound button.** 2026-12-22: "I’m tired of the sound button just remove it and have sound always on"
- **On/off knobs switch with one tap, on the knob or its screen, for every plug-in.** 2026-12-22: "On the freeze/on off controls I want to be able to tap the button or the screen on the website (true for any plugin)"
- **Don't show the "on the unit" status.** 2026-12-22: "Let’s remove the “on the unit” status from the page."
- **A switch says what it does.** 2026-12-22, a bug he reported: "Clowns sound isn’t working. Also clock on off isn’t what the toggle is doing on all fx tabs." The switch says "Drum loop" where it starts and stops the drum loop.
- **The Beans page can go live.** 2026-12-21: "Yes, publish it (Recommended)" Before that: "Playground on the website when it’s ready" (2026-12-21)
- **Every new plug-in gets a playable page.** 2026-12-21: "The website needs to be updated too - and future projects should always be added to the website for playgroundinf"
- **Try Clowns on the website first.** 2026-12-21: "Playground this on the website"
- **Agents' notes files stay off the published site.** 2026-12-21: "Keep them off (Recommended)"
- **Light theme only for now.** 2026-12-21: "A" Dark mode is a separate, later job.
- **Use the latest Impeccable, and only for the site.** Impeccable is a design skill for agents. 2026-12-21: "Impeccable should be the latest version." Before that: "well maybe we clone impeccable but not for the plugin but for the site" (2026-12-21)
- **The playable page has the general form of the Maschine+, not an exact copy.** 2026-12-18: "it doesnt have to be a replica, just make it the same general form with this visual style" and "with the diagrams as well somehow, because the visual is helpful"
- **You can play the pads from a computer keyboard, on the page only.** 2026-12-18: "make the maschine pads correlate with keyboard where it makes sense so that it can be played by a laptop or computerkeyboard." and "(on the replica i mean, not in the real one)"
- **The page runs in the browser.** 2026-12-18: "yeah put it in the browser i want to test it"
- **Make a visual model of the plug-ins, as a web page, on GitHub.** 2026-12-18: "make me a visual model of this too i want to make sure all the functionality makes sense and text is hard. use the template / system we've been using for other project sites", "lets put it on git" and "i want to make it a page" The repo is adamtrabold/maschine-lab.

## Docs and how agents work

### Docs

- **Leftover docs go in one archive folder.** 2026-12-27: "Put them in one archive folder" That's `archive/`.
- **Fewer docs, written plainly.** 2026-12-27: "Before we deal with the site let’s deal with docs". The full quote is under [The website](#the-website). The docs were cut and rewritten because of it.
- **Docs should cost agents little to read and make the state of things clear.** 2026-12-27: "Is the maschine lab repo getting bloated? I want to optimize the documentation so agents have the easiest, lowest cost, time possible, with maximum clarity and understanding of where we are where we’re going what they need to do." Asked where to start, he chose: "Docs cleanup first (Recommended)" Agents now read only what their task needs.
  - Before that: agents read all the docs first, log every change, and a reviewer blocks a change whose docs are out of date. 2026-12-21: "Yes, add them (Recommended)" Only the read-everything part was replaced.
- **The README has a table of the plug-ins and the modules they copy.** 2026-12-21: "The repo should add a table showing all the plugins they are replicsting"
- **Keep a list of known problems.** 2026-12-21: "Yes, start it (Recommended)" That's [BACKLOG.md](BACKLOG.md).
- **Write down how to build, plus the standards and rules, as you go.** 2026-12-21: "I want to make sure there are clear build directions for any agent to pick things up in the future. Let’s make sure we’re logging standards and rules and process along the way and that every future agent does the same"

### Rules

- **Put his rules where every agent will see them.** 2026-12-22, about useless settings and one-tap switches: "Can you write that and the note about what kind of settings to show and not show in the main Claude settings (or wherever the best place is) so other agents do that in other plugins?"
- **Link to his general house rules instead of keeping a copy.** 2026-12-27: "Why is housekeeping copied and not just called as nexessary" Asked whether to replace the copy with a link: "Yes" The rules are in [housekeeping](https://github.com/adamtrabold/housekeeping).
  - Before that: this repo kept its own copy. 2026-12-21: "Adopt into maschine-lab"
- **Suggest improvements to his standards.** 2026-12-21: "Agents should be looking for opportunities to improve my standards by default"
- **Don't delete a preference he has stated.** 2026-12-21: "Also don’t delete rules that are my stated preference"
- **Don't make rules for things that don't need them.** 2026-12-21: "Don’t make rules for things that don’t need rules. This is true for every agent working"
- **How the team works comes from the skill he loads, not from this repo.** 2026-12-21: "Let’s just not pull in rules that would have a conflict like that… I don’t know if we need to define in this document revisions and stuff like that, like what I wanna see when I may wanna load a different skill for that sort of thing?" The skill is currently design-buds.

### Asking him things

- **Show him a picture, not an abstract question.** 2026-12-22: "I can’t think about this in the abstract give me an image with a mockup of each page"
- **If he answers with a question, answer it and wait.** 2026-12-22: "Don’t just do shit I had a question that affects my answers"
- **Always ask with buttons.** 2026-12-21: "Always ask me questions with buttons" and, when an agent didn't, "Why are you not asking with buttons"
  - Before that: "Always ask me questions with buttons when possible so I don’t have to type." (2026-12-21)

### Teams, landing and publishing

- **Agents can merge and publish without asking, unless something needs his answer.** 2026-12-21: "Agents can land and publish freely (not sure the difference) unless it’s something that needs my answer. The site is our visual workspace."
  - Before that: agents asked each time. Asked about the big code clean-up, he said: "Merge, push and publish" (2026-12-21)
- **Run work in parallel as much as possible.** 2026-12-21: "Yeah sure - parallelize as much as possible"

## Parked, or no

- **Not now: double-tapping a knob to reset it.** 2026-12-21: "Not now" He had asked for it: "Next I actually want to make double tapping the encoder knob tops reset to default like they do in other insteuments" The Maschine+ has no such reset, and the only way found was a script for its system software.
- **No: loading your own DX7 banks or wavetables.** 2026-12-21: "no"
- **Parked: a desktop plug-in.** 2026-12-18: "lets not do vst straight from this -- id want a different UI for a real vst more like the actual module. dont want to work on that yet"
- **Parked: dark mode for the site.** See [The website](#the-website).
