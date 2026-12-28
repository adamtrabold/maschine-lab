# Beads jam

One turn at a time. Add new ideas or sharpen others; drop weak ones fast.

## Turn 1: product designer (systems), 2026-12-21

File:line references are to `plugins/third_party/eurorack/beads/`.

### Jobs (written before the specs; 1 is the owner's, the rest are inferred)
1. Play Beads on the Maschine+, sounding like the module.
2. Turn a sound I already have into texture.
3. Catch a moment, hold it, play with it.
4. Play it from pads with nothing feeding it.
5. Keep grains in time.
6. Let it move without my hands.
7. Go from subtle to gone, and back.
8. Know what it's doing without its lights.
9. Save it and get the same thing back.
10. Try it in the browser first.

### What's different from Rings FX
Rings FX is *hit*: sound goes in, strings answer. Beads *remembers*. It keeps the last few seconds and plays up to 32 small pieces of them, called grains. The basic move is **feed, catch, scrub**: run a loop in, Freeze, then sweep Time through what you caught.

It is really three instruments:
- **Grains:** the texture cloud.
- **Delay:** Size held at the very top for about 1.5 s; the wet sound dips as it switches (processor.cc:37, 112-119, 207). Add Freeze and it loops slices, with Time choosing the slice (delay_controller.cc:242-297). Clocked, that's **beat repeat**, my favourite groovebox trick here.
- **Wavetable synth:** when no cable is plugged in for 10 s. Feedback now picks one of 12 wave banks (synth.h:43, synth.cc:82), Time picks the wave, and Dry/Wet goes from a steady oscillator to grains.

### Structure: two plug-ins
**Beads** (instrument, the synth) and **Beads FX** (grains and delay). The module switches on an *unplugged cable*, not on silence (beads.cc:357-368). A rest in a loop must never turn it into a synth, so where you load it makes the choice.

### Playing it
**Seed is the heart.** One knob, *what starts grains*:
- **Free** (FX default): Density sets the rate, steady to the left, random to the right.
- **Clock:** we send the module a tempo pulse. Density left becomes a divider, 1 to 16; right becomes the chance of a grain (trigger_generator.cc:123-139).
- **Pads** (instrument default): Density in the middle gives one grain per hit. Off the middle, holding a pad makes a roll.

**Chords from one Beads.** Each grain fixes its pitch when it starts (wavetable_granular_player.h:62-71). With three pads held, each new grain can take the next held note, so the chord shimmers and we don't need several copies. The steady oscillator can only follow the last note, and it never stops by itself, so the instrument needs the owner's ADSR on its level.

**Freeze belongs under a finger.** The module has a Freeze input, so give Freeze a jack: an LFO square at 1 bar catches every other half bar. If effects receive pads (device test 3), hold a pad to freeze, and which pad picks the slice. If not, it's an On/Off knob that Maschine can record.

### Jacks: the module already did half of this
Time, Size, Shape and Pitch each have a small knob with two jobs (randomized_parameter.h:104-133). Unpatched, it's built-in randomness: left mostly small changes, right anything goes. Patched, right is modulation amount and left lets the source control the randomness.
- That knob **is** our Amt. Each jack needs only Src, Shape and Rate beside it. In delay, Size's becomes a filter (granular_processor.h:277).
- **Drop Random Mod here.** Beads has a better version built in.
- Density has no such knob, so its Amt is ours. The assignable input (Feedback, Dry/Wet or Reverb) becomes one jack with a target.

### First cut of page 1 (to be pushed around)
- **FX:** Density · Time · Size · Shape · Pitch · Freeze · Feedback · Dry/Wet
- **Instrument:** Density · Time · Size · Shape · Pitch · Feedback · Dry/Wet · Reverb

Page 2: the four small knobs, Seed, clock rate, Quality, and Reverb or Freeze. If only page 1 shows, FX loses Seed and randomness. The Patch knob has to bring them back.

### Two different outputs: the pattern does not apply
- **Normal use:** an ordinary stereo pair. Grains spread around the centre, wider as you add randomness (granular_player.h:85-127).
- **Mono input:** the one cable is copied to both sides (gain_control.cc:149-150). Same pair out; with no randomness, both sides match.
- **Synth:** the oscillator is identical on both sides (wavetable_voice.h:137-138); grains spread as above.
- **Hidden gate setting:** left becomes a mono mix, right a trigger voltage (processor.cc:248-253, synth.cc:136-141). These differ, but the right one is a cable signal, not a sound, and there's nothing here to patch it into. Leave it out.

So no A > B, no Spread, and nowhere to hook in `OutputPair.h`.

### Traps
- **Density's middle is silent** in Free and Clock (trigger_generator.cc:135-138, 280-287). It can't be the default there.
- **Auto gain is hidden memory:** it listens for about 5 s, then sets a level (gain_control.cc:44-111). Input should default to a fixed 0 dB, with Auto as a choice.
- **Dry isn't full level:** ×0.75 at Dry/Wet 0% (processor.cc:211-214), so loading the effect turns a loop down about 2.5 dB.
- **Quality wipes the recording** and mutes for a quarter second (beads.cc:292, 387-391). It's locked while frozen (ui.h:87-94). No jack.
- **LFOs can't reach Delay:** only the Size knob itself counts (processor.cc:114). Its display should read "Delay" at the top.

### Random draws
- *"Honour thy error" / darkroom / everything is a clock:* Freeze is the fixer bath, and a clock can dip the print. That gave Freeze its jack.
- *"Use an old idea" / sourdough starter / only one pad:* a starter is kept and fed. The caught sound should **live in the project file**. The module already keeps its own through power-off (background_buffer_backup.cc).

### Open
- **Builder:** can a project hold the caught sound (768,000 bytes, processor.h:51)? Can the divider start on the downbeat? It only resets after a gap of at least 4 s (trigger_generator.cc:150-158). Can notes hit together each get a grain with no audible gap?
- **Owner, later:** match the dry level to the original, or keep the module's drop?
- **Visual designer:** Feedback means "bank" and Time means "wave" on the instrument. Keep the module's names and let the value explain? And how does a knob page show that something is caught?

NEXT: product designer (visual focus) — make catch, slice and seed readable on eight knobs, and break my page 1.

## Turn 2: product designer (visual), 2026-12-21

Random draws: *"Make a blank valuable by putting it in an exquisite frame"* / bird ringing / eyes closed.

### Page 1, broken and rebuilt
Turn 1 follows the module's panel, which nobody will be looking at. Read the row as a sentence instead, one half per screen: **which piece** (1–4), then **how it's played** (5–8).

| Knob | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| **FX p1** | Freeze | Time | Size | Shape | Density | Pitch | Feedback | Dry/Wet |
| **FX p2** | Quality | Time Amt | Size Amt | Shape Amt | Seed | Pitch Amt | Reverb | Input |
| **Beads p1** | Bank | Wave | Size | Shape | Density | Pitch | Reverb | Grains |
| **Beads p2** | Freeze | Wave Amt | Size Amt | Shape Amt | Seed | Pitch Amt | *free* | Quality |

- *Eyes closed:* **page 2 sits underneath page 1.** Time's randomness is under Time, and Seed is under Density. Turn the page and your finger stays on the subject.
- Freeze sits beside Time: catch, then scrub.

### Read-outs do the explaining
A knob may only redraw its *own* text (device test 4), so each says what it can alone.
- **Freeze:** `Live` / `Held`. A jack can freeze too, and this text won't show that. The web page can.
- **Size:** `< 4.0 s` … `8 ms` … `3.3 s` … `Delay`. The bottom third plays backwards (delay_granular_player.h:52), and the shortest grain is a third of the way up.
- **Density:** `Even 8/s` … `None` … `Random 8/s`. The exquisite frame: the silent middle becomes a **mute you can aim for**. With Seed on Clock it reads `Every 4` / `None` / `Odds 60%`; that needs Seed's value, so it may lag until Density moves.
- **Pitch:** semitones. The module's knob has flat spots at 0, 1, 3, 4, 7, 12 and 24 (cv_reader.h:121). Keep them, so you can land an octave blind.
- **Quality:** `Digital 4s` · `Vintage 8s` · `Tape 11s` · `Worn 16s`. Stereo recording lengths, worked out from processor.h. The real choice is clean and short or rough and long.

### Pushing on turn 1
- **Bank and Wave, not Feedback and Time**, on the instrument. A value can't rescue a label that says Feedback and changes the wave. Dry/Wet becomes **Grains**, 0% = steady tone.
- **Patch source starts at `Random`, not `Off`.** Unpatched, the small knob *is* randomness, so `Off` would lie. Plaits already does this with `Env`.
- **Freeze on the instrument is a sustain pedal.** It stops new grains and holds the sounding ones (wavetable_grain.h:182, wavetable_granular_player.h:52). Freeze a shimmering chord and it hangs there, while the steady tone still follows notes: play a lead over your own frozen chord. Turn 1 missed it, and it's the best reason for the instrument to exist. The ADSR mustn't close on the held chord.
- **Challenge to the split:** two is right, but Beads is a texture machine first, so build **Beads FX first**.

### Pads as ring numbers
Bird ringers catch, tag, release. Freeze, and the 16 pads become numbered places in the caught sound, 1 newest, 16 oldest. That takes turn 1's slice pads into grains as well as delay. If effects can't receive pads (test 3), automate Time.

### The web page: the string
One diagram, drawn from the module's name. A 1.5 px ink line is the recording, newest at the left. Each grain is a **bead on it**:
- place = Time, length = Size, height = Pitch
- outline = Shape's real fade; an arrow for backwards
- up to 32, the engine's limit

Live, the line drifts right as sound comes in. Freeze, and it **stops dead**, closes at both ends and shows 16 numbered ticks. In delay, beads become evenly spaced taps. On the instrument, the line is the bank's row of waves.

It answers job 8 at a glance, fits a phone and uses the page's existing inks. Draw it from the engine's real grains, never a lookalike animation.

### Dropped
- **One knob for Freeze and Time** (bottom = live, turn up = caught): you lose Time while live.
- **Several caught sounds per project:** that turns an instrument into a file manager.

### Open
- **Builder:** can the engine report its live grains to the page without editing upstream code? Can Density's text refresh when Seed changes?
- **Systems:** Delay hides at the top of Size, so leaving it lands you on 4-second grains, not your old size. I'd give beat repeat its own `Grains / Delay` knob on FX page 3. Agree?
- **Director:** is the string the heart of the page, or decoration?

NEXT: design director — judge the column-aligned pages, the renames and FX-first before concepts.

## Turn 3: design director, 2026-12-21

Random draw: tide tables / turn it upside down / the opposite job.

### The direction: one loop becomes a kit
Everyone uses Beads to dissolve sound into fog. Do the opposite: **catch a loop and play it as hits.**

He already asked for this: *"i could hit a kick then snare then hi hat or whatever with one cable and one module."* On Plaits the answer was the **Note** source. On Beads FX:
- Freeze. Seed = Pads, Density in the middle, Time Src = Note.
- Each pad plays its own place in the caught sound. Raise Size and Reverb: fog again.

So the numbered pads need no feature of their own: they're a jack we already have. In Delay, frozen, that jack picks the slice.

**Tide-table version:** with Seed on Clock, pads count *steps ago*, not sixteenths of the memory, which only land on the beat at a few tempos. Builder: possible?

Pads must reach effects (device test 3). Fallback: a synced S&H on Time shuffles the caught loop, hands off.

### Rulings
- **Two plug-ins: yes**, like Rings and Rings FX; he said *"I want rings fx too."* Show them as one module.
- **FX first: yes**, for design and first listen; both land together.
- **Page 2 under page 1: yes.**
- **Freeze goes on the instrument's page 1.** Turn 2 calls it the reason the instrument exists, then hides it. It takes slot 1 on both; Bank moves to page 2, slot 1. If only page 1 shows, Bank replaces Reverb.
- **Bank and Wave: yes.** His test for a label: *"i just want to know what the word means."* Feedback doesn't fit a wave bank at all.
- **Grains becomes `Osc>Grains`** (10 characters). "Grains" reads as a count, which is Density's job. It's a mix inside the sound, so still no Spread.
- **`Random` as the unpatched source: yes.**
- **Dropping Random Mod: yes, but tell him.** He asked for it, with clock sync. Built-in randomness covers change per grain; Random and S&H LFOs cover the clocked part.
- **Saving the catch in the project: yes**, if the builder can. The module keeps its own.

### Dropped
- **The `Grains / Delay` knob.** Switching takes 1.5 s, so it can't be punched in. Park Size at the top; Freeze is the punch.

### A hole in "play over your frozen chord"
The steady tone and the grains leave the engine already mixed (synth.cc:119). An ADSR after that closes both and cuts the reverb tail. Grains end by themselves, so **only the steady tone needs the ADSR.** Builder: can we shape it alone, from our own folder, without editing upstream? If not, this shrinks to a held chord with no lead.

### The string: heart, on one condition
It's the heart if you can **play it**; otherwise it's decoration. Drag along the line for Time, stretch a bead for Size, lift it for Pitch. The knobs still do everything alone. He said *"the visual is helpful"* and *"text is hard."*

The page already takes a microphone and samples, so the first five seconds are: say something, hit Freeze, play your voice on the pads.

The instrument has no recording, so its line must look different: a row of waves, no "newest" end.

### Only he can decide
Ask with buttons, beside something he can hear:
1. **Loudness at Dry/Wet 0%.** The module drops a loop about 2.5 dB. Match the original, or keep the drop? He's said *"just do it like the actual module does"* and, about Rings' blend, to fix *"any settings  that get quieter."* I'd match.
2. **Chords on the instrument.** The module plays one pitch at a time. Share held notes among the grains, or last note only? I'd share, but it's our invention.

### Verdict
No second pass. Go to `jobs.md`, adding **"play a caught loop as hits."** Concepts should differ in kind: **Kit** (pads first), **Hold** (freeze and play over it), **String** (the page as the instrument).

NEXT: builder — measure the ADSR split, steps-ago pads, live grain reporting and saving the catch, while the systems designer writes `jobs.md`.
