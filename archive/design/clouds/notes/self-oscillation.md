# Does Clouds self-oscillate? (measured 2026-12-21)

**Correction, same day: ignore the Stretch column.** Stretch is silent in the upstream copy we pin, because of an upstream bug since March 2023: `Window::Start()` in `clouds/dsp/window.h` no longer clears `done_`. Commits fbb53ba and 0e3756f each removed one of two duplicate lines, and merge d1d8839 kept neither. Checked in the file and its history. So Stretch hasn't really been tested yet.

Owner's question: "It doesn't self oscillate?" Yes, once anything at all gets in. Unmodified upstream DSP, best quality, dry/wet 100 %, position 0.3, size 0.5, pitch 0, texture 0.5, no freeze, density 0.2 and 0.85, 60 s runs, level over the last 10 s, reverb 0.

| What goes in | Granular | Stretch | Loop delay | Spectral |
|---|---|---|---|---|
| exact digital silence | never | never | never | never |
| constant hiss at the last bit (about -90 dBFS) | from feedback 0.6-0.7 | never | never | from 0.8-0.9 |
| a 0.1 s quiet burst (-40 dBFS), then silence | from 0.6 | never | from 0.9 | from 0.6-0.7 |

Where it sustains, it settles between about -13 and -3 dBFS (RMS) and stays there: the soft limiter in the feedback path holds it (granular_processor.cc, "Apply feedback"). Feedback values are the raw 0-1 parameter, tested at 0, .3, .5, .6, .7, .8, .9, 1.

What it means: the module always has input noise, so turning feedback up is enough. A digital host can send exact silence, and then it needs a kick (any sound, or a trace of noise added in our shim: a design call). Freeze stops feedback (gain x (1 - freeze)).

Limits: one position, size, pitch and texture; Stretch may differ elsewhere. Reverb-1 runs were cut off partway; the completed rows agree. Nobody has listened to it. Code: `self-oscillation.cc` (g++ -DTEST with the upstream Clouds and stmlib sources).
