# Clowns: gaps in the spec, and what was built

Each is one constant or a few lines, easy to change.

1. **Mode and quality changes fade (5 ms out, 5 ms in).** The module clicks here; the build brief says
   "without clicks". Built with the fade, and kept; the spec now says so. `kChangeFadeBlocks = 0` in `ClownsConfig.h` gives the module's click.
   It stops the old sound being cut. A step can still follow from the new mode itself: `docs/BACKLOG.md`.
2. **A frozen sound survives a stop and start.** Hosts reset a plug-in around transport changes. The module has no
   such thing; losing a held sound there would surprise, so it is put back.
3. **Note source before any note:** 0, as an empty jack. (Frings starts from C4.)
4. **Jack amounts are smoothed** like the attenuverters on Frings (0.005 per block). The module has none.
5. **The strip and pressure are smoothed** at 0.01 per block, as in the family.
6. **A Trig from the jack runs the ADSR once only while no key is down,** as on Frings FX.
7. **Size's chord name while gliding** changes a quarter of the way into each step, half way through the glide.
8. **The additions' numbers** (`ClownsHolds.h`): loud = within 9 dB of the loudest part, the strip's live end = a fifth, AutoFreeze listens for a beat,
   Gaps waits a beat and calls 30 dB under the recent peak quiet. All ours, set by measuring; to be set by ear.
