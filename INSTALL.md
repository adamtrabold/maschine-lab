# Installing on the Maschine+

This page puts Plates, Frings, Frings FX, Beans, Beans FX, Clowns and Clowns FX on a Maschine+. All seven load and play on Adam's. They're still test builds, so please read the [warnings](#before-you-play) before you play.

- [Install](#install)
- [Before you play](#before-you-play)
- [If something goes wrong](#if-something-goes-wrong)
- [Tests that still need an answer](#tests-that-still-need-an-answer)

## Install

You need the Maschine+, its SD card, a computer with a card reader, and [dist/plates-frings-wip.tar.gz](dist/plates-frings-wip.tar.gz) from this repo. All seven plug-ins are in that file, despite its name.

### 1. Check the system version

1. Press **SETTINGS** and open the **SYSTEM** tab.
2. If the version is older than 2.4, connect the Maschine+ to the internet and follow the update notice. You can also update from your computer with Native Access.

### 2. Unlock the advanced settings (once)

1. In **SETTINGS → SYSTEM**, press **Button 2 (ADVANCED)**.
2. Read NI's warning, then press **UNLOCK**.

Unlocking is permanent. NI says it's recorded on the device, and that unsupported changes may affect the warranty. Unlocking by itself doesn't switch anything on.

### 3. Copy the plug-ins

1. Unpack the file on your computer. On a Mac, double-click it. On Windows, use 7-Zip, or **Extract all** on Windows 11 (you may need to do it twice). You get a folder called `VST` with seven folders inside.
2. Put the SD card in your computer. Open `Native Instruments`, then `VST`. If there's no `VST` folder, make one.
3. If you see `Plaits.vst3`, `Rings.vst3` or `RingsFX.vst3` there, delete them. They're the same plug-ins under their old names.
4. Copy the seven `.vst3` folders in. Don't open or rename anything inside them.
5. Eject the card properly and put it back in the Maschine+.

### 4. Switch them on

1. Go to **SETTINGS → SYSTEM → ADVANCED**. Select **Custom VSTs** with the 4-D encoder and switch it on (Button 5 or Knob 5).
2. Press **RESCAN** (Button 6) and wait for it to finish.
3. Press **LIST** (Button 7). You should see seven plug-ins from **WIP Lab**. If one couldn't be scanned, take a photo of the reason.
4. Turn the Maschine+ off and on again. On Adam's, the plug-ins only appeared in the menu after a restart.

### 5. Load one

- **Plates, Frings, Beans and Clowns** are instruments. Select a Sound's first plug-in slot, press **SHIFT + BROWSER**, then choose **VST3 Instruments → WIP Lab**.
- **Frings FX, Beans FX and Clowns FX** are effects. Pick a later slot in a Sound that already makes sound, then choose **VST3 Effects → WIP Lab**. To play one from the pads, it probably has to be in the first slot of its own Sound, with other Sounds sent into it (test 1 below).

## Before you play

**Drones can get very loud. Turn down that Sound's level on the Maschine+ first.**

- In **Clowns**, several notes build up when **Density** is near 100 %.
- In **Clowns FX**, **Feedback** near 100 % starts to play by itself after 5 to 20 quiet seconds. It gets much louder than what goes in, and it can clip.

The website turns these down for you. The plug-ins don't.

**Try Beans in a new, empty project.** It saves its frozen sound inside the project, about 0.8 MB each, and we don't know yet how Maschine handles that. Keep it away from projects you care about until tests 2 and 15 below pass.

**To keep a frozen sound, use the Freeze knob.** If a clock is doing the freezing (**Frz Src** = Clock), it lets go a moment after the project opens and records over the sound.

**Projects made with older builds won't find some plug-ins.** That's true of Plaits, Rings and Rings FX, and of the first Clowns, which had a **Mode** knob. Load the new plug-in and set the knobs again.

## If something goes wrong

- **A plug-in crashes or misbehaves.** Note what you did just before. Switching **Custom VSTs** off puts everything back to normal.
- **PLAY and STOP do nothing, and don't light up.** Go to **SETTINGS → MIDI → MIDI Sync**. If it says **Receive Clock**, another device is in charge of the transport. Set it to **Off**. The plug-ins don't cause this.

## Tests that still need an answer

The first two matter most. Do the rest in any order, and write down what happens. A photo of the screen is perfect.

### The two that matter most

**1. Do pads and the touch strip reach an effect?** NI's manual says notes go to the first plug-in in a Sound, so the effect has to come first.

1. On an empty Sound, load **Frings FX** in the **first** slot. Send your drum Sound into that Sound, so the drums ring.
2. Play a melody on the Frings FX Sound's own pads. Does the ringing follow the pads, or stay on the **Note** knob's pitch?
3. Swap Frings FX for **Clowns FX** and turn **Strip Frz** On (last page). With the drums playing and the strip in **Mod** mode, slide along it. Does the sound hold?
4. If either one worked, try the effect in a later slot, after an instrument. Does it still work there? Do the pads also play the instrument?

**2. Does a frozen sound come back?** Use a new, empty project. Put **Beans FX** on a drum Sound and play for a few seconds. Turn **Freeze** On and **Dry/Wet** to 100 %. Save the project, close it and open it again.

- Is it still frozen, with the same sound and the same knobs?
- Try again with **Size** all the way up (`Delay`).
- Try once with **Quality** (page 2) on **Dirty Tape**.

### Plates

**3. Pad pressure.** Set Engine to **VA** and Play Mode to **Gate**. Hold two pads and press harder on one. Does only that note get brighter, do both, or does nothing change?

**4. Names on the screen.**

1. Turn Engine to **6-Op FM 1**. Does Harmonics show a name such as "SOLID BASS" instead of a %?
2. Turn Engine to **Chords**. Does it show a chord name such as "Minor 9"?
3. Set Play Mode to **Drone**. Do Timbre Env and Morph Env say "off"?

If the text only changes once you touch that knob, write that down.

**5. Tempo.** Set Play Mode to **Drone** and Engine to **VA**. Set **Random Mod** to 100 % (page 3), **Rnd Steps** to **Steps** and **Rnd Div** to **1/4** (page 7).

1. With the transport stopped, hold a pad. Does the sound change in steps?
2. Press **PLAY** with the metronome on. Do the steps land on the clicks?
3. Change the tempo. Do they follow?

**6. Processor load.** Set Voices to **8**, Engine to **2-Op FM** and Play Mode to **Gate**, then hold 8 notes. Any crackles? If you can see a CPU meter, note it with and without the notes. Then try Frings with Polyphony **4** and Model **Modal**.

**7. Macros.** In the Sound's Macro settings, can you assign a Macro to **Timb Amt** (page 5)? When you turn the Macro, does the knob move on the plug-in's own page?

**8. Which note is pad 1?**

1. Set Engine to **Kick**, **Key/Fixed** to **C2** (page 3), **Model Src** to **Note** and **Model Amt** to **100 %** (page 4).
2. Put the pads in **Keyboard** mode with no scale and play pads 1, 2 and 3. Do you hear kick, snare, hi-hat?
3. If not, turn **Note Base** (page 3) until pad 1 is the kick, and write down what it shows. It starts at C3.
4. What does the Maschine+ call MIDI note 60: C3 or C4? The plug-in says C4.
5. Switch to **Pad** mode. Do all the pads play the same drum? They should.
6. On page 6, set **Level Src** to **LFO**, **Level Amt** to **100 %** and **Level Shp** to **Square**. Set Play Mode to **Gate** and hold a pad. Does the volume chop in time?

### Frings and Frings FX

**9. PLAY and STOP.** On **Frings**, turn Damping up and play a long, ringing note. Press **PLAY**, then **STOP**. Does either one cut the ringing off? (Frings plays as many notes at once as its **Polyphony**, which starts at 2. Set it to 4 for three-note chords.)

**10. Pitch Hold,** only if test 1 says pads reach an effect. On the last page, **Pitch Hold** starts **On**. Tap a pad while the drums play: the ringing should stay on that pitch. Set it **Off** and tap again: it should go back to the **Note** knob when you let go. Which do you prefer?

### Clowns

**11. Pads.** In **Clowns**, does each pad pluck a chord at its own pitch? **Size** picks the chord. At about 90 % **Density** the strings should never stop.

**12. Freeze.** Put **Clowns FX** on a drum Sound and play: you should hear the pattern in pieces. Turn **Freeze** On. Does the sound hold? Save the project and load it again. Is it still there?

**13. Processor load.** Set **Mode** to **Spectral** on two Sounds at once. Any crackles?

**14. AutoFreeze** (last page). Does **AutoFreeze** at 1 bar catch a beat each bar? Set it to **Gaps**: does it fill the silences?

### Beans

Use a new, empty project for these.

**15. Several at once.** Make four Sounds, each with its own frozen Beans FX. Save, close and open. Does each come back with its own sound? How long do saving and opening take, and how big is the project? If that's fine, try eight.

**16. Undo.** With one frozen, change a few things, then undo. Any click, gap or wait?

**17. A held chord.** On **Beans**, set **Dry/Wet** to 100 % and **Size** near the top. Tap three pads and turn **Freeze** On. Save, close and open. Is the chord still there?

**18. Processor load.** On **Beans FX**, turn **Density** and **Size** near the top. Any crackles at the smallest audio buffer? Try **Beans** the same way, then a few at once.

**19. Starting grains from pads,** only if test 1 says pads reach an effect. On **Beans FX**, in the first slot of its own Sound, set **Seed Src** to **Notes** (page 3), **Seed Latch** to **Off** (page 2) and **Density** to `Middle` (page 1). Do pads start grains?

**20. In time.** On **Beans FX**, set **Seed Src** to **Clock**, **Seed Latch** to **On** and **Density** to `Even 100%`. Press **PLAY**. Is it on the beat from bar 1?

### Any plug-in

**21. Stray knobs.** Look through the knob pages of each plug-in. Do you see a knob called "Pitch Bend", "Mod Wheel" or "Channel Pressure"? You shouldn't.
