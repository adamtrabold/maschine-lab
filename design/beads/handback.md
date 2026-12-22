# Beans and Beans FX: builder's hand-back

**Since then:** renamed from Beads to Beans; merged with `main` (spec v1.7 of the other three) on `beads/integrate`; what was re-run is at the top of `docs/LOG.md`.

2026-12-21, branch `beads/build`. Built from `spec.md` v1 (af870ca). Nobody has listened to it, and nothing has run on a
Maschine+. "Render" means the offline test host on this machine.

## The acceptance checks

| # | Check | Result | Evidence, and what it doesn't cover |
|---|---|---|---|
| 1 | FX matches `beads_render` | **pass** | 13 settings, every sample identical. Digital and Clean Tape only: Vintage and Dirty Tape go through the rate converter, so they weren't compared sample by sample |
| 2 | Beans with Drone On matches upstream's `Synth` | **pass** | 7 settings, 3 banks, with and without grains: identical |
| 3 | Dry/Wet 0% is −2.5 dB | **pass against spec v1.1** (failed v1 on Dirty Tape) | −3.4 dB there, −2.5 on the other three. Upstream alone gives the same: that quality soft-clips its input. v1's figure was wrong for it, not the plug-in; corrected in v1.1 |
| 4 | Defaults sound | **pass** | FX: wet sound after 0.4 s. Beans: sounds on the note, silent after the release |
| 5 | 12 banks | **pass** | the same from below and from above, all different |
| 6 | Seed table | **pass** | 14 rows counted. The random rows are only checked to lie in a range |
| 7 | Last note, and back | **pass** | 261.6, 392.0, 261.8 Hz; no new grain |
| 8 | Save, new instance, save again | **pass now; the first hand-back was wrong** | it passed only at the settings it tried. The review found frozen delays with Density near the middle that lost their recording. Fixed, and swept since: see "After the review" |
| 9 | Two copies for 10 s | **pass** | identical in the same 16 cases |
| 10 | Original against reopened | **pass on three, partly on Dirty Tape** | grains identical on Digital, Vintage and Clean Tape. Dirty Tape matches in level only: its tape wobble is random and isn't saved |
| 11 | Frozen Delay reopened | **pass** | full level from the first loop. Clocked: right from the first repeat, within the module's own 1 ms tolerance (14,389 samples for 14,400), then it follows the clock |
| 12 | Quality change waiting | **pass** | old recording kept; letting go changes and wipes |
| 13 | Not frozen: knobs only | **pass** | 576 bytes |
| 14 | Saving while Freeze flips | **pass** | 400 saves with a recording, none torn; thread checker clean on the short run. The first version of this test couldn't see a torn save; this one finds about 190 of 400 with the lock broken on purpose |
| 15 | State cut at 20 places | **pass** | also one wrong bit, and 300 states per plug-in with wrong values under a right checksum |
| 16 | Held chord on the synth | **pass** | see below |
| 17 | The three faults, checkers on | **pass** | one known report outside Beads (`docs/BACKLOG.md` 87). The checkers ran the short version of the tests |
| 18 | 10 minutes of random settings | **pass** | both plug-ins, without the checkers; 1 minute with them |
| 19 | Rates, pitch, latency | **pass** | latency 188 samples at 48 kHz, 175 at 44.1, 376 at 96, the same for every quality |
| 20 | Clock on the sample and the beat | **pass** | 60, 120, 174 BPM; ÷4 after stops and jumps. Exact samples checked on the FX at 48 kHz. On the synth, the first tick after PLAY can be up to 11 samples late (from the code) |
| 21 | Two instances | **pass** | side by side, and on two threads at once |
| 22 | Names and tables | **pass** | all 47 rows of both compared with the spec by script |
| 23 | Validator, ctest, `plugin_checks.sh` | **pass** | 47/0 × 5, 6/6, in both builds |
| 24 | Plaits, Rings, Frings FX unchanged | **pass** | their `.so` files are byte-identical to `dist/`. Since the merge with `main` both bit-identity harnesses pass too |
| 25 | `third_party/` untouched | **pass** | `git status` clean in each checkout |

Not run at all: the seven device tests, any listening, the web build.

## Choice 4: the held chord comes back

All 32 grains are saved in full (3.8 KB) and go on from the moment Freeze caught them. A three-note chord came back within
0.0000015 of the original, with all three notes. So did 30 dense clouds of short grains.

## Where the build differs from the spec, and why

1. **Fault 1's guard** needed two more steps than 32 samples: the count starts again when the recording is wiped (random
   testing crashed without it), and the density jack's leftover is cleared when a clock takes over.
2. **Fault 2's guard is a different one.** −4.8 V doesn't help: 22 of 150 runs crashed, as many as with no guard. The
   plug-in limits the loop to the recording's length instead. 300 runs, no crash. Shorter loops should sound the same (worked out, not measured).
3. **No fade-in, almost:** the synth's first quarter of a millisecond after opening is a ramp.

## After the review (`docs/reviews/2026-12-21-beads.md`)

- **B1, recordings lost:** the loader refused a good recording if any small value beside it was odd. Now only a wrong size, a
  wrong checksum, or a missing quality or channel count refuses it; everything else is brought into range. The held chord follows
  the same rule. F1, the badly timed save, is closed twice over: the values are also read as one set.
- **Found while testing it, both fixed:** a recording frozen by a clock was let go within milliseconds of opening whenever the
  rate converter is in use (at 44.1 kHz, always); and a delay saved while it was changing clock opened at the old length.
- **Test:** `beads_tests 26` saves and reopens 2,064 frozen settings; `beads_tests sweep 26` does it in steps of 1 % of Density.
- **Open, logged:** F3, F4 and the nits are `docs/BACKLOG.md` 76–79.

## Gaps the spec leaves open

- **Frozen by a note or a clock, not the knob:** it reopens frozen, and stays so until that input next goes high. With
  a clock that is soon, so the recording is then overwritten, as it would have been before saving.
- **Loading a state into a running Beans FX** empties a recording that wasn't frozen in that state. On Beans it cuts a held note.
- **Size:** a frozen Beans FX is 785,064 bytes in the project. Compressing could make it 25–90% of that; not done.

## Also found

- Beads' objects don't clear their own memory. The first build sounded different from one instance to the next; fixed, and
  checked with a heap full of old values.
- CPU here: Beans FX up to 3.1% of a core at 44.1 kHz, Beans 3.6%, Frings FX 1.7%. The Atom is untested.

## Next

A fresh review, then the device tests in `INSTALL.md` section 6. The web page and the architecture page are open
(`docs/BACKLOG.md` 85 and 86). Checks: `docs/BUILDING.md` §5 and §6.
