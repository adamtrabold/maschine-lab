# Notes: product designer (visual focus)

## Where things stand (2026-12-21, concept phase)
- "How it looks and feels" is written in all four files in `../concepts/`. The comparison page is `../concepts/sheet.html`: four line sketches, a player each, and an empty box each for the director (`id="director-1"` to `director-4`).
- Nothing is scored, and the owner hasn't seen the page.
- He picks 1 or 2 for the effect, then 3 or 4 for the instrument, by button.
- **I haven't heard any clip.** The time marks on the page come from `../concepts/clips/README.md`; check them if a clip is rendered again.
- Card 2 shows the fixed behaviour: beat 1 is the end of the old wash, then live and a little late. Position starts at 0 %.
- The drone's floor is A2, not C3. `../jobs.md` line 63 still says C3; that's the systems designer's file.

## The page
- Plain HTML and inline SVG, fonts embedded, the site's tokens. The clips are separate files in `clips/`, so the folder must be published whole.
- Phone order: 2, 4, 1, 3. At 1240 px and wider: 2, 1, 4, 3, so each pair sits together.
- Checked at 360, 390, 820 and 1440 px: no sideways scroll, no clipped or overlapping drawing text, no console errors, all the clips load. Clip 1 has a loudness warning and a second, louder cut of its first 12 s (`1b-...`). Checked in Chromium, not in Safari.
- Smallest text is about 13 px.

## Positions (mine, for the director)
- **Cut 2 as a separate choice.** Put AutoFreeze on page 2 of 1. Keep it only if the clip surprises us or the device shows one page.
- **3:** pads over a frozen drone are cut; the systems designer took this in.
- **4:** measure Hold Time in notes, starting at 1/2. Rename `Size` and `Texture` to `Grain Size` and `GrainShape`. The page still shows the current names.
- **4 is the stronger instrument,** if the two sounds sit together. 3 is the literal answer to his words.
- **1:** Density's silent middle reads `Trig only`. New; the systems designer should check it.

## The visual language, across all four
- Still = kept, moving = alive. A thick bar shuts the strip. A loop is feedback, thicker with more of it.
- Green only for a held pad. A thick outline = planted (4).
- Strings for Parasites, a strip for Clouds.
- Device text says only what the ear can't tell.

## Director's steering that binds me
Freeze is a switch. Plain names, no metaphors on the device. The ten-second test. Label what's measured, estimated or unheard. Print the drone's low limit. Show the mods we left out.

## Not on the page
- The stereo-knob question (Resonestor's own, or A > B and Spread) and the balance on page 1. Both are separate button questions.
- That Stretch depends on a fix still being tested.

## Open questions
- Does the device redraw other knobs' texts (test 4)? 3 depends on it most.
- Does the device send the bar position (test 5)? 2 depends on it.
- Does a one-second Hold Time feel slow? Needs hands.
- Is six the right count of knobs that change job in 3? It's from the concept file.

## Earlier sketches
`visual-strip-sketches.svg` (pass 1) and `visual-states.svg` (pass 2).

## Next
1. The director scores all four on the page.
2. The systems designer answers the pushback; then the names on card 4 can change.
3. Once he picks, write "How it looks and feels" for the handoff.
