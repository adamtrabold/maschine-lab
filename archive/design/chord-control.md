# Chord control — proposal (not in the spec yet)

You asked for the extended chord set, and for the touch strip or bend to be
able to pick the chord shape. Here are 3 options side by side, with a
recommendation.

## Facts from the source
- **Three engines read Harmonics as the chord:** Chords, StringMach and
  Chiptune. They all use one shared chord table (plaits/dsp/chords). So
  anything below applies to all three.
- **The extended set (Jon Butler, 17 chords)** is a single switch in the
  source that's set when the code is compiled, and it covers the whole
  plug-in. Switching between both tables while it runs would mean building
  the Plaits code twice. That's possible, but heavy.
- **All 11 of the module's chords are also in the 17-chord set.** Only the
  order and spacing are different.
- **Harmonics has a little "stickiness"** (7.5% of a step) so it doesn't
  flicker between chords. With 17 chords, each one gets about 6% of the knob
  or strip (7–8 strip values out of 128). That's fine to hit by hand.
- **Chiptune in Ping or Gate already changes chord only on a note.** On the
  module, Chords and StringMach change the moment the knob moves.

## Extended chords: recommendation

**Always on, with no switch.**
- A switch would cost a second copy of the Plaits code in the build.
- Every module chord is still there, so nothing is lost.

**Existing saves:** when a project from before this change loads on one of
the three chord engines, Harmonics is moved to the **same-named chord** in
the new list. The saved state gets a new format version so the plug-in
knows to do this. Test projects keep their chords. The only change is that
more chords sit in between.

**Display** (Harmonics on the chord engines, ≤10 chars):
Octave · Fifth · Minor · Minor 7 · Minor 9 · Minor 11 · Major · Major 7 ·
Major 9 · Sus4 · 6/9 · Major 6 · Spread M7 · Dom 7 · Dom 7 b9 · Half Dim ·
Dim 7

## Picking chord shape live: 3 options

|  | **A. Strip follows the engine** | **B. "Strip To" knob** | **C. Sequence it** |
|---|---|---|---|
| How | When Engine is a chord engine, the strip picks the chord. Otherwise it moves Morph, as now. | Page-2 knob, **Strip To**: Auto / Morph / Harmonics / Timbre. A matching **Bend To**: Pitch / Harmonics. | No new control. Record Harmonics per step with Maschine modulation, the way you'd sequence CV into Harmonics on the rack. |
| Setup | none | one knob, Auto by default | none |
| Works off chord engines | no (Morph) | yes: strip → Harmonics sweeps any engine | yes |
| Bend as chord | no | yes, optional (springs back = a momentary chord change) | no |
| Lost | You can't keep Morph on the strip while using Chords | one page-2 slot (two with Bend To); unreachable if page 2 doesn't exist | live feel; it's all per step |
| Matches your words | "the touch strip just does that on chord setting" | "a knob to either have the pitch mod control pitch or chord shape" | the rack way |

**Shared by A and B: how the strip and the knob combine.** The two are
**added together**:
- **Harmonics sets the "home" chord, and the strip moves up the list from
  there**, stopping at the end of the list.
- With the strip at rest you hear the home chord, so the knob still means
  something.
- This works whether the strip springs back or stays where you leave it.
  That's still unknown on Maschine+, so it's a test on the unit.
  - If it springs back: chord changes are momentary.
  - If it stays: they latch.
- The Harmonics display shows the chord you're actually hearing (knob +
  strip). That depends on display question 4.

**Shared by all three: chords change in time with notes.** In Ping and Gate,
each voice takes its chord at **note-on**, so moving the strip or the
automation changes the *next* note and leaves ringing notes alone. Chiptune
already works this way.
- In Drone and Legato, chords follow the strip or knob straight away, as on
  the module.
- The plug-in has to apply a knob change that arrives at the same moment as
  a note *before* the note, so step automation lands on its step.

## Recommendation: **B, with Auto as the default**
On a chord engine, Auto behaves exactly like A, so you get your "strip just
does that" with zero setup. And the knob is there when you want the strip
on Morph, or want it to sweep Harmonics on other engines (6-Op patches, VA).
C works in every option anyway, because the note-on timing is shared.

- **Bend To defaults to Pitch.** Using the bend to pick chords is an option,
  not the default.
- **Place:** Strip To and Bend To go on page 2, right after Bend (#16), and
  everything after them moves down. Page 1 stays the same.

## Rings (Sym Chord and the Peace models)
**Yes, give it the same Strip To with Auto.** On Sym Chord and the Peace
models, Auto sends the strip to Structure, adding to the knob the same way.
On other models it stays on Position.
- Rings has only its own 11 chords. There's no extended table for Rings, so
  the list stays as it is.
- The Peace models already take their chord on each strum, so they change in
  time with notes.
- Sym Chord changes straight away, and the sympathetic strings retune. That's
  how the module behaves, and it stays that way.
- R-Res FX has no strip unless MIDI reaches insert effects (test 3), so it
  doesn't get Strip To.
