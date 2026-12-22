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
