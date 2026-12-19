# Installing Plaits, Rings and Rings FX on your Maschine+

These are test builds. Nothing here can damage your sounds or projects, but the one-time unlock
in step 2 is NI's own warning-protected setting, so read its notice.

You need: the Maschine+, its SD card, a computer with a card reader, and the file
`plaits-rings-wip.tar.gz` (or the `dist/VST` folder).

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
   folder `VST` with three folders inside: `Plaits.vst3`, `Rings.vst3`, `RingsFX.vst3`.
2. Put the Maschine+ SD card in your computer. Open `Native Instruments`, then `VST` (create the
   `VST` folder if it isn't there).
3. Copy the three `.vst3` folders into it, as they are. Don't open or rename anything inside them.
4. Eject the card properly and put it back in the Maschine+.

## 4. Switch them on
1. **SETTINGS** → **SYSTEM** → **ADVANCED**. Select **Custom VSTs** with the 4-D encoder and switch
   it on (Button 5 or Knob 5).
2. Press **RESCAN** (Button 6), wait for it to finish.
3. Press **LIST** (Button 7). You should see the three plug-ins from **WIP Lab**. If one says it
   couldn't be scanned, write down (or photograph) the reason — that's what I need.

Plaits and Rings are in a Sound's plug-in menu with the **instruments**; Rings FX is with the
**effects**.

## 5. Ten-minute test
Please note the answer to each question (a phone photo of the screen is perfect).

**A. Do they load? (1 min)** — LIST shows all three without an error? Load Plaits on a Sound and
play a pad: do you hear it?

**B. Page 2 (spec question 1, 1 min)** — On Plaits, the first knob page shows Engine, Harmonics,
Timbre, Morph, Mode, Decay, Timbre Env, Morph Env. Can you get to a **second page** (LPG Colour,
Pitch Env, Voices…)? Is there a third (Random Mod, Rnd Clock…)? Do you see any knob called "Pitch Bend",
"Mod Wheel" or "Channel Pressure"? (You shouldn't.)

**C. Pressure (question 2, 2 min)** — Plaits, Engine **VA**, Mode **Gate**. Hold two pads and press
harder on **one** of them only. Does just that note get brighter (per-note pressure), or both
(one pressure for all)? Or nothing?

**D. Display (question 4, 1 min)** — Turn **Engine** to **6-Op FM 1**. Does the Harmonics knob now
show a name like "SOLID BASS" instead of a %? Turn Engine to **Chords**: does Harmonics show a chord
name ("m9")? Set Mode to **Drone**: do Timbre Env and Morph Env read "off"? If the text only
changes after you touch the Harmonics knob, say so.

**E. Effect gets MIDI? (question 3, 2 min)** — Put **Rings FX** on a drum Sound and play: you
should hear the drums ring through the resonator. Then play pads on that Sound with a melodic
pattern: does the ringing pitch follow the pads (MIDI reaches the effect) or stay on "Note" (it
doesn't)?

**F. Tempo (question 5, 2 min)** — Plaits, Mode **Drone**, Engine **VA**. On page 2/3 set
**Random Mod 100 %**, **Rnd Steps** to **Steps**, **Rnd Div 1/4**. Hold a pad with the transport **stopped**:
does the sound change in steps? Then press **PLAY** with the metronome on: do the steps land on the
clicks? Change the tempo: do they follow?

**G. CPU (1 min)** — Plaits, Voices **8**, Engine **2-Op FM**, Mode **Gate**. Hold 8 pads (or a
chord on a keyboard). Any crackles or dropouts? If your Maschine+ shows a CPU meter, note the
value with and without the 8 notes held. Then the same with Rings, Polyphony 4, Model Modal.

**H. Chords and transport on Rings (1 min)** — Rings plays as many notes at once as its
**Polyphony** (default **2**): a three-pad chord sounds its last two notes; set Polyphony to 4 for
triads. Then hold a long ringing note (Damping high) and press **PLAY** and **STOP**: does the
ringing cut off when the transport starts or stops? Write down yes or no.

If anything crashes or misbehaves, note what you did just before. Everything goes back to normal by
switching **Custom VSTs** off.
