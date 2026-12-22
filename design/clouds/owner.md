# Clouds: the owner's words

Decisions are logged verbatim at the bottom of `design/owner.md` too.

- 2026-12-21 (start): "Following the principles of the maschine labs repo, and my own build standards and processes, let’s build another module — mutable instruments’ clouds. Get a team goin."
- 2026-12-21 (Clouds, asked how he wants to use it: both effect and instrument / effect only / instrument only): "Does it come with a sound source?" → answered: no, it only processes incoming sound; use not decided yet, team works on an effect first until he says otherwise
- 2026-12-21 (Clouds, sound source, follow-up): "It doesn’t self oscillate?" → measured: yes, with feedback up, in Granular, Spectral and Loop delay, once any sound or hiss gets in; never from exact digital silence (`design/clouds/notes/self-oscillation.md`). Corrects the earlier answer.
- 2026-12-21 (Clouds, mods): "Have the team also research popular mods"
- 2026-12-21 (Clouds, a pad-played version as well as the effect? with Resonestor / with the feedback drone / just the effect): "Yes but I want both parasites and drone iptions" → Clouds is an effect plus an instrument played from the pads; the instrument offers both the Parasites sound (Resonestor) and the feedback drone
- 2026-12-21 (questions, again): "Why are you not asking with buttons" → house rule TALK-1 stands: every question to him uses buttons
- 2026-12-21 (Clouds jobs): shown the 12-job short list in `design/clouds/jobs.md` and asked if anything is wrong or missing → "Looks right"
- 2026-12-21 (Clouds, round 1: which effect to take further?): "Before I decide research how other maschine instruments handle granular synthesis — I think it has one?" → no choice made yet; research first
- 2026-12-21 (Clouds, after the research on existing granular, which found free ports such as Unracked; suggested trying one on the unit first): "This is all free let’s build my own" → build our own; no trial of the existing port first
- 2026-12-21 (Clouds, which effect, asked again): "I guess I’m not understanding the workflow of these options diagram it out for me" → drew the signal path and who turns Freeze in each option; no choice made yet
- 2026-12-21 (Clouds, who should turn Freeze on and off): "How does the unit work I can’t remember?" → answered from the firmware; no choice made yet
- 2026-12-21 (Clouds, which effect to build): "I like all of these . What if the tougher controlled freeze? Or could we use a pad of it’s in fx mode? I doubt it" → likes all three; read "tougher" as the touch strip; findings in `design/clouds/strip-and-pads.md`; the effect goes forward as 1 with 2 folded in, plus strip and pad control of Freeze to be designed
- 2026-12-21 (Clouds name): "Had a name idea - clowns instead of clouds" → name idea logged ("Clowns" / "Clowns FX"); nothing renamed yet
- 2026-12-21 (Clouds name, final): "Sorry it’s not an idea it’s final haha" → the plug-ins are **Clowns** (instrument) and **Clowns FX** (effect). Final name, unlike the temporary Plaits / Rings names. "Clouds" now means only the Mutable module and its upstream code; the work folder and branch keep their old paths
- 2026-12-21 (Clowns, direction corrected): asked whether to keep sketching or build now → "What does it mean to not skip concept rounds? I think this is positioned incorrectly, what I meant is I just want to be rebuilding the module as a plugin…yalll went off and concepted new instruments" → concept work stopped. Clowns is the Clouds module rebuilt as a plug-in, the way Plaits and Rings were
