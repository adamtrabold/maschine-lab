# Notes: product designer (visual focus)

## Round 2 (2026-12-21): where things stand
- The owner likes all the effect ideas. Concept 5 combines them; he picks which way the touch strip starts on, by button. The Strip knob holds the others.
- "How it looks and feels" is written in `../concepts/5-fx-combined.md`. The page is `../concepts/sheet-2.html`. Scored: effect 8, A 8, B 6, C 4. The director's fixes are in. He hasn't seen it.
- **What went wrong in round 1:** abstract state names and too much text. He asked for a diagram, then for how the real unit works. Sheet 2 is mostly pictures: one time line (your loop, who's holding, the cloud), a black bar for holding, and lines tying the pad to the real Freeze jack and the knob to the real button.
- Director's boxes: `director-5` for the whole, `director-5a`, `5b`, `5c` for the strip ways. All three clips are wired in; I haven't heard them. Labels come from `../concepts/clips/README.md`.
- Checked at 360, 390, 820 and 1440 px in Chromium. Not Safari.

**Ruled by the director:** A's live end is a fifth of the strip; both halves hold on B; C is cut after this round. A is the pick.

**Still to square in "How it works" (systems designer's part of file 5):** it says A's live end is a tenth, B holds on the right half only, and lists `How Long`. Clips 5a and 5b were made with the old sizes.

**Careful:** the page was made by a script in a temp folder. Edit `sheet-2.html` by hand from here; running the script again would overwrite the director's boxes. I did that once and restored them from commit 40f125d.

**Open:** whether pads and strip reach an effect at all; song position; pages past page 1. The page lists them under "Not tried on your Maschine+ yet".

**Next:** he picks a strip way; then the browser's strip gets designed properly. The instrument (3 or 4) is still unpicked.

## The name: Clowns and Clowns FX (final, owner, 2026-12-21)
"Clouds" now means only Mutable's module and its code. Round 1's `sheet.html` keeps the old names. What follows is my view, for the playground.

- **Look: play it straight.** The name is the joke; the page shouldn't repeat it. Same Herbarium page, same black and paper, no noses, wigs, big tops or circus lettering. A sober specimen label that says "Clowns" is funnier than a drawing of one.
- **One idea worth keeping from it:** far too many of them coming out of something small. That's what grains do. If the playground draws grains, they can pile out of one narrow door. It needs no caption.
- **Words:** knob names and value texts stay plain. A pun on a knob costs him every time he reads it. Page copy can be dry, once.
- **Tone:** a bit unruly, which suits a cloud that carries on after you stop.
- **What it could spoil:** the soft, drifting feeling that "clouds" gives for free. The first sound on the page has to do that instead. Some people find clowns creepy, which is one more reason to draw none.
- **Family:** next to Plaits and Rings it reads as a wink at the source, one letter from the module. Those two are temporary names, so he could rename them the same way, or Clowns will stand out as the only joke. That's his call. It also keeps us off Mutable's own module name, which their README asks for.
- **The sound is still a cloud.** No better word yet.

---

# Round 1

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
