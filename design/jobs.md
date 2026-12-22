# Jobs — Plaits/Rings-style plug-ins on Maschine+

> Names since 2026-12-21 (owner): the Plaits plug-in is **Plates**, the Rings instrument **Frings**, Rings FX **Frings FX**. Below, "Plaits" and "Rings" mean those plug-ins where they aren't the modules on the rack.

Written from the owner's words (CONTEXT.md) before reading any spec or source.
"Inferred" = not said by the owner; my reading of what the said jobs need.

## Jobs

**J1. Play the Plaits voice from Maschine+ as I play it on the rack.**
Load it as an instrument on a Sound, play it from pads/keys, and reach the
same core moves: pick an engine, set pitch, sweep HARMONICS / TIMBRE / MORPH,
hear it pinged through the LPG or drone free.

**J2. Play the Rings resonator as an instrument.**
Load it on a Sound, play notes from pads/keys and get plucked/struck strings,
modal bars, sympathetic chords — with STRUCTURE / BRIGHTNESS / DAMPING /
POSITION and the resonator model in reach.

**J3. Run any Maschine sound or group through Rings.**
Put Rings as an insert effect so a drum loop, sample or other synth excites
the resonator — the rack's "patch something into IN" move.

**J4. (inferred) Get the "CV movement" without CV.**
On the rack, modulation patched into TIMBRE/MORPH/FM/LEVEL makes it alive.
Here the substitutes are pad velocity, pad pressure, pitch bend, Maschine
modulation recording and automation. Each plug-in has to give those sources
somewhere musical to land, by default, without a patch cable.

**J5. (inferred) Find things fast on an 8-knob, tiny-text screen.**
The first 8 knobs must carry the instrument. Engine/model names must be
readable in ~10 characters. If Maschine+ shows only one page, nothing
essential may be lost.

**J6. (inferred) Recall it exactly and share it.**
Owner: "everything to live in the file so I can share it." A Maschine project
or preset must bring back the engine, all knob values and the play mode on
another unit with the same plug-in installed — no hidden state outside the
parameter list.

**J7. (inferred) Reach the module's secrets.**
Plaits' second bank, Rings' easter egg (Disastrous Peace), Rings' polyphony
and FM/inharmonic modes — he uses these modules "a ton", so the hidden
functions are part of the instrument, not extras.

**J8. (inferred) Stay in budget.**
Several instances on an Atom CPU, no clicks/dropouts. Polyphony choices must
respect that.

## Flows

**F1 Plaits pad jam:** add Sound → Plug-in → Plaits(working name) → knob 1
picks engine (name on display) → play pads; velocity opens the LPG; pressure
pushes MORPH → record → automate TIMBRE with Maschine modulation.

**F2 Rings keys:** add Sound → Rings instrument → pick model on knob 1 → play
keys; each note strikes; chords on sympathetic model come from STRUCTURE.

**F3 Rings as FX:** select a group/sound → insert FX → Rings FX → set a pitch
on a knob (or play notes into it) → the input audio rings the strings; dry/wet
blends.

**F4 Recall/share:** save project → copy to another Maschine+ with the
plug-in → opens identical.
