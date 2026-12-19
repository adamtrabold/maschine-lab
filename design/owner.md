# Owner decisions (verbatim)

- 2026-11-11: "i'd say plaits and rings are top (i use them a ton on my eurorack), then hurdy gurdy, then drone, then chords"
- 2026-11-11: "i dont want to do any of this myself, and i want everything to live in the file so i can share it"
- 2026-12-18: "i havent updated yet but yes im fine with the unlock go ahead and spin up a team(s) to tackle this and i can test once i get it rolling"
- 2026-12-18 (Wander, Fork A): "i like the fork idea. it should also be able to sync to clock and then have clock divs"
- 2026-12-18 (Rings easter-egg models in R-Res): "yeah sure that's great."
- 2026-12-18: "make me a visual model of this too i want to make sure all the functionality makes sense and text is hard. use the template / system we've been using for other project sites" / "lets put it on git" / "i want to make it a page"
- 2026-12-18: new repo → adamtrabold/maschine-lab
- 2026-12-18 (R-Res Peace models peaking +0.4 dBFS, A: lower 1 dB / B: leave): "yea let em clip clipping isnt always bad. that can be controlled right?" → B, no headroom change
- 2026-12-18 (chords into R-Res: A auto 10 ms strum / B module one-strike rule): "i think it should just not block multiple strikes at once. i dont want a programmed distance" → neither; simultaneous notes all strike together, no added spacing
- 2026-12-18 (clip switch offered): "yeah add the clip switch"
- 2026-12-18 (Rings max simultaneous strikes = Polyphony): "im fine witha maximum if thats how it works irl"
- 2026-12-18 (page): "it doesnt have to be a replica, just make it the same general form with this visual style"; "with the diagrams as well somehow, because the visual is helpful"; "make the maschine pads correlate with keyboard where it makes sense so that it can be played by a laptop or computerkeyboard." "(on the replica i mean, not in the real one)"; "yeah put it in the browser i want to test it"
- 2026-12-18 (chord levels, A one Rings / B 3 ms gap): "re a or b wouldnt we instead want them to just strike on top of each other" → offered C (one Rings per note), pending
- Note 2026-12-18: the "let em clip" decision rested on a +0.37 dBFS measurement that was a Strike-click leak (fixed); Peace models actually peak −4.8 to −10.3 dBFS. Clip stays On per "yeah add the clip switch".
- 2026-12-18 (chords: A one Rings / C one Rings per note): "just do it like the actual module does whatever that is." → A, one Rings engine
- 2026-12-18 (names): "lets name these rings and plaits direclty instead of these new names. mutable is open source and ill change before i actually put it on the maschine or publish it"
- 2026-12-18 (desktop VST): "lets not do vst straight from this -- id want a different UI for a real vst more like the actual module. dont want to work on that yet" → parked
- 2026-12-18 (Wander name): "i dont want it predictable -- i just want to know what the word means as wander feels more like drift or something. maybe random mod?" / "yeah" → Wander → Random Mod; W Clock/Div/Rate/Steps → Rnd Clock/Div/Rate/Steps (labels only, IDs unchanged)
