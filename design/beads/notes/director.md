# Director notes: Beads

## After the jam (turn 3, 2026-12-21). No scores yet.

**State:** jam ready, no second pass. Next: builder facts (`tech.md`, didn't exist at my turn), `jobs.md`, then concepts.

**My favourite, so be hard on it:** "one loop becomes a kit" (Freeze + Seed = Pads + Time Src = Note). Weak points: depends on device test 3 (MIDI into effects), and a grain cut from a loop may start mid-hit and not sound like a clean drum. Judge by ear, not by the story.

**Rulings and why**
- Two plug-ins, shown as one module: Rings / Rings FX precedent; owner 2026-12-21 "I want rings fx too". FX designed first, both land together.
- Page 2 under page 1. Freeze slot 1 on both; instrument's Bank on page 2, slot 1; page-1-only fallback swaps Bank for Reverb.
- Bank, Wave, Osc>Grains. Basis: owner on Wander, 2026-12-18, "i just want to know what the word means". Counter-precedent: Harmonics kept its label on chord engines.
- Random Mod dropped: owner asked for it, so the concept must tell him.
- No Grains / Delay knob: 1.5 s transition (processor.cc:37).
- String is the page's heart only if playable, and only from real grain data.

**Checked in source:** wavetable freeze blocks new grains and holds envelopes (wavetable_grain.h, wavetable_granular_player.h); the steady tone's pitch still follows while frozen (wavetable_voice.h); tone and grains mixed inside Synth::Render (synth.cc:119); delay slice count depends on slice length (delay_controller.cc). The page already has mic and sample input for Rings FX (site/index.html).
**Not checked:** state size limits on the device, grain reporting, MIDI into effects, CPU.

**Likely owner objections**
- "What does Seed mean?" The value has to explain it.
- Too many invented behaviours versus "just do it like the actual module does".
- Loading the effect makes his loop quieter.
- Being told in text what he should be able to hear or see.

**Owner decisions pending (buttons, with sound):** level at Dry/Wet 0% (I'd match); chords shared among grains or last note only (I'd share).

**Open for builder:** ADSR on the steady tone alone without editing upstream; pads as steps ago; live grain reporting; catch in saved state; Density text refresh when Seed changes; clock divider on the downbeat.

**What I'll look for in concepts:** Kit, Hold and String must differ in kind. Any concept must survive page 1 only and no MIDI into effects.
