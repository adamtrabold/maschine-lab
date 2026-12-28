# Can the touch strip or a pad work Freeze on an effect? (2026-12-21)

The owner: "I like all of these . What if the tougher controlled freeze? Or could we use a pad of it's in fx mode? I doubt it" ("tougher" read as the touch strip.)

From NI's online manuals, partly through a summariser. **Nothing here has been tried on the device.**

- **Notes go to the first plug-in slot of a Sound** (Maschine+ manual, "Audio routing, remote control, and macro controls"). Effects can sit in that first slot, and then the Sound is a bus that other Sounds can be sent to (same manual, "Using effects", "Working with plug-ins").
  - So: Clouds FX in its **own Sound, first slot**, with other sounds sent into it → that Sound's pads should reach it.
  - As a normal insert **after** an instrument (slot 2 or later) → the notes go to the instrument, not to Clouds.
  - The manual says this about incoming MIDI notes; that pads and the strip follow the same path is our inference.
- **Strip, Mod mode:** sends mod wheel (CC1). It stays where you last touched it; it doesn't spring back. The manual doesn't say whether effects get it.
- **Strip, Perform mode:** only drives NI's own Perform FX.
- **Lock snapshots** (MK3 manual; the Maschine+ also has LOCK): pads recall up to 64 snapshots of all modulatable parameters in the project. Needs no MIDI, but it recalls everything, not only Freeze.
- **Lua scripts** can read pad and wheel events. No documented function for setting a plug-in's parameter.
- **More than one knob page** for a non-NKS plug-in is still undocumented.

Quick test with what exists: Rings FX (already reads notes and CC1) in the first slot of its own Sound.
