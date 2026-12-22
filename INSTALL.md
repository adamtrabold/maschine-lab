# Installing Plates, Frings, Beans, Clowns and their FX on your Maschine+

Plates is a port of Mutable Instruments Plaits; Frings and Frings FX are ports of Mutable
Instruments Rings (as an instrument, and processing your sound). Beans and Beans FX are ports of
Mutable Instruments Beads, in the same way; Clowns and Clowns FX of Mutable Instruments Clouds, with
two modes from Matthias Puech's Parasites firmware.

These are test builds. Your sounds are safe (try Beans in an empty project first, section 6), but the one-time unlock
in step 2 is NI's own warning-protected setting, so read its notice.

You need: the Maschine+, its SD card, a computer with a card reader, and the file
`dist/plates-frings-wip.tar.gz` from this repo (or the `dist/VST/` folder; both are made by
`plugins/tools/package.sh`, `docs/BUILDING.md` §9).

## 1. Update to OS 2.4
1. On the Maschine+, press **SETTINGS**, open the **SYSTEM** tab and check the version.
2. If it's older than 2.4, connect the Maschine+ to the internet and follow the update notice
   (or install the update from your computer with Native Access).

## 2. Unlock the advanced settings (once)
1. **SETTINGS** → **SYSTEM** → press **Button 2 (ADVANCED)**.
2. Read the warning, then press **UNLOCK**. NI says unlocking is permanent, is recorded on the
   device, and that unsupported changes may affect the warranty. Unlocking alone switches nothing on.

## 3. Copy the plug-ins
1. Unpack the archive on your computer. On a Mac, double-click it. On Windows, use 7-Zip (free)
   or open it with "Extract all" on Windows 11 (`.tar.gz` files may need opening twice). You get a
   folder `VST` with seven folders inside: `Plates.vst3`, `Frings.vst3`, `FringsFX.vst3`, `Beans.vst3`,
   `BeansFX.vst3`, `Clowns.vst3`, `ClownsFX.vst3`.
2. Put the Maschine+ SD card in your computer. Open `Native Instruments`, then `VST` (create the
   `VST` folder if it isn't there).
3. Copy the seven `.vst3` folders into it, as they are. Don't open or rename anything inside them.
   **If you installed an earlier build:** delete the old `Plaits.vst3`, `Rings.vst3` and
   `RingsFX.vst3` folders from this `VST` folder first. They are the same plug-ins under the names
   they had before 2026-12-21; delete them so only the new ones are scanned.
4. Eject the card properly and put it back in the Maschine+.

**Projects saved with the earlier builds won't find the plug-ins.** The rename gave them new
plug-in IDs (your choice, 2026-12-21: "Everything, IDs too"), so a project that used Plaits, Rings
or Rings FX won't find it, and settings saved by those builds don't load into the new ones (their
hidden settings tag is new too: "Change it too"). Load Plates, Frings or Frings FX in its place and
set the knobs again.

## 4. Switch them on
1. **SETTINGS** → **SYSTEM** → **ADVANCED**. Select **Custom VSTs** with the 4-D encoder and switch
   it on (Button 5 or Knob 5).
2. Press **RESCAN** (Button 6), wait for it to finish.
3. Press **LIST** (Button 7). You should see the seven plug-ins from **WIP Lab**. If one says it
   couldn't be scanned, write down (or photograph) the reason — that's what I need.

4. **Switch the Maschine+ off and on again.** On the owner's unit (2026-12-21) the plug-ins showed
   in LIST with no errors but only appeared in the plug-in menu after a full restart. New ones like Beans may
   need the same.
5. To load one: select a Sound's **first** plug-in slot, press **SHIFT + BROWSER**, then
   **VST3 Instruments** → **WIP Lab** → **Plates** (or **Frings**). Frings FX goes in a later slot of
   a Sound that already makes sound: **VST3 Effects** → **WIP Lab** → **Frings FX**. **Beans** and
   **Clowns** load like Plates, **Beans FX** and **Clowns FX** like Frings FX.

## 5. Ten-minute test
Please note the answer to each question (a phone photo of the screen is perfect).

**A. Do they load? (1 min)** — LIST shows all seven without an error? Load Plates on a Sound and
play a pad: do you hear it?

**B. Page 2 (spec question 1, 1 min)** — On Plates, the first knob page shows Engine, Harmonics,
Timbre, Morph, Play Mode, Decay, Timbre Env, Morph Env. Can you get to a **second page** (LPG Colour,
Pitch Env, Voices…)? Is there a third (Env Attack…Random Mod)? Do you see any knob called "Pitch Bend",
"Mod Wheel" or "Channel Pressure"? (You shouldn't.)

**C. Pressure (question 2, 2 min)** — Plates, Engine **VA**, Play Mode **Gate**. Hold two pads and press
harder on **one** of them only. Does just that note get brighter (per-note pressure), or both
(one pressure for all)? Or nothing?

**D. Display (question 4, 1 min)** — Turn **Engine** to **6-Op FM 1**. Does the Harmonics knob now
show a name like "SOLID BASS" instead of a %? Turn Engine to **Chords**: does Harmonics show a chord
name ("Minor 9")? Set Play Mode to **Drone**: do Timbre Env and Morph Env read "off"? If the text only
changes after you touch the Harmonics knob, say so.

**E. Effect gets MIDI? (question 3, 2 min)** — Put **Frings FX** on a drum Sound and play: you
should hear the drums ring through the resonator. Then play pads on that Sound with a melodic
pattern: does the ringing pitch follow the pads (MIDI reaches the effect) or stay on "Note" (it
doesn't)?

**E2. Pitch Hold, by ear (1 min, if MIDI reaches the effect)** — Frings FX, last page: **Pitch
Hold On** (the default). Tap a pad briefly while the drums play: the ringing should stay on that
pad's pitch until you tap another. Now set **Pitch Hold Off** and tap again: the ringing should go
back to the **Note** knob's pitch as soon as you let go. Which do you prefer for short pad taps?
(Turning it back On brings back the last pad you played, even one played while it was Off.)

**F. Tempo (question 5, 2 min)** — Plates, Play Mode **Drone**, Engine **VA**. Set
**Random Mod 100 %** (page 3), then on page 7 **Rnd Steps** to **Steps** and **Rnd Div 1/4**. Hold a pad with the transport **stopped**:
does the sound change in steps? Then press **PLAY** with the metronome on: do the steps land on the
clicks? Change the tempo: do they follow?

**G. CPU (1 min)** — Plates, Voices **8**, Engine **2-Op FM**, Play Mode **Gate**. Hold 8 pads (or a
chord on a keyboard). Any crackles or dropouts? If your Maschine+ shows a CPU meter, note the
value with and without the 8 notes held. Then the same with Frings, Polyphony 4, Model Modal.

**H. Chords and transport on Frings (1 min)** — Frings plays as many notes at once as its
**Polyphony** (default **2**): a three-pad chord sounds its last two notes; set Polyphony to 4 for
triads. Then hold a long ringing note (Damping high) and press **PLAY** and **STOP**: does the
ringing cut off when the transport starts or stops? Write down yes or no.

**Clowns (3 min)** — Load **Clowns** and tap pads: each should pluck a chord at the pad's pitch (**Size** picks
the chord). Turn **Density** to about 90 %: the strings should never stop. Put **Clowns FX** on a drum Sound and play the pattern: you should hear it in pieces. Turn **Freeze**
On: does the sound hold? Save the project, load it again: is the held sound still there? Set **Mode** to
**Spectral** on two Sounds at once: any crackles? Last page: **AutoFreeze** at 1 bar catches a beat each bar; **Gaps** fills the silences;
**Strip Frz** On, then slide the touch strip: does the sound hold? (Whether the strip reaches an effect is what we don't know.)

**Drones are loud: start low.** In **Clowns**, several notes with **Density** near 100 % build up. In **Clowns FX**,
**Feedback** near 100 % plays by itself after 5 to 20 quiet seconds, much louder than what goes in, and can clip, as on the module. Turn the Sound's
level down first. The web page turns them down for you; the plug-ins don't.

If you copied the first Clowns (it had a **Mode** knob): this one replaces it, and a project made with that one won't find it.

**Test 6. Macros beyond page 1 (spec v1.4, 2 min)** — Plates now has 7 knob pages (page 3: Env
Attack…Random Mod; pages 4–6: the jacks, e.g. **Timb Src / Timb Amt / Timb Shape / Timb Rate**;
page 6 also has **Level Src…Level Rate**; page 7: Random Mod's clock and the outputs). In Maschine+'s **Macro** settings
for the Sound, can you assign a Macro to **Timb Amt** (or any knob on page 4 or later)? Turn the
Macro: does the value change on the plug-in's own page? Write down yes or no. (If no, and only
page 1 is reachable, the "Patch" fallback build is the answer: see NOTES.md.)

**Test 7. Which note does pad 1 send? (spec v1.4, 2 min)** — Plates, Engine **Kick**, page 4:
**Model Src = Note**, **Model Amt = 100 %**; page 3: **Key/Fixed = C2**. Put the pads in **Keyboard**
mode with no scale and play pads 1, 2, 3: do you hear Kick, Snare, Hi-Hat? If pad 1 already gives
Snare or Hi-Hat, turn **Note Base** (page 3) until pad 1 is the Kick and write down the note it
shows (default C3). Also write down what Maschine+ calls MIDI note 60 (C3 or C4): the plug-in calls
it C4. Then switch the pads to **Pad** mode: do all pads play the same drum (they
should: every pad sends the same note there)? On page 6, set **Level Src = LFO**, **Level Amt
100 %**, **Level Shp = Square**, Play Mode **Gate** and hold a pad: does the volume chop in time?

## 6. Beans: ten more minutes

**Use a new, empty project for these tests.** Beans saves its frozen sound inside the project, about 0.8 MB
each, and nobody has tried saves that size in Maschine yet. Keep it away from projects you care about until
tests 1 and 2 pass. To keep a sound, freeze it with the **Freeze** knob: if a clock is doing the freezing
(**Frz Src** = Clock), the clock lets go a moment after the project opens and records over it, as the module does.

**1. Does a frozen sound come back? (the important one, 3 min)** — Put **Beans FX** on a drum Sound, play for a
few seconds, turn **Freeze** On (page 1) and **Dry/Wet** to 100 %. Save the project, close it, open it again:
is it still frozen, with the same sound and the same knobs? Then the same with **Size** all the way up
(`Delay`), and once with **Quality** (page 2) on **Dirty Tape**.

**2. Several at once (2 min)** — Four Sounds, each with its own frozen Beans FX. Save, close, open: do all four
come back, each with its own sound? How long do saving and opening take, and how big is the project?
(Each frozen one adds about 0.8 MB.) If that's fine, try eight.

**3. Undo (1 min)** — With one frozen, change a few things and use undo. Any click, dropout or wait?

**4. A held chord (1 min)** — **Beans** on a Sound, **Dry/Wet** 100 %, **Size** near the top. Tap three pads, turn
**Freeze** On, save, close, open: is the chord still there?

**5. CPU (1 min)** — Beans FX, **Density** and **Size** near the top; then Beans the same. Any crackles, at the
smallest audio buffer? Then with a few of them.

**6. Notes into the effect (1 min)** — Beans FX, page 3 **Seed Src** = Notes, page 2 **Seed Latch** Off, page 1
**Density** at `Middle`: do pads start grains? Do they also play the Sound's own instrument?

**7. In time (1 min)** — Beans FX, **Seed Src** = Clock, **Seed Latch** On, **Density** at `Even 100%`, and press
PLAY: does it sit on the beat from bar 1?

If anything crashes or misbehaves, note what you did just before. Everything goes back to normal by
switching **Custom VSTs** off.

If **PLAY and STOP stop responding** (the buttons don't even light): **SETTINGS → MIDI → MIDI Sync** is probably set to **Receive Clock**, which hands the transport to another device. Set it to Off. (Seen on the owner's unit, 2026-12-21; not caused by the plug-ins.)
