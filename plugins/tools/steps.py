# SPDX-License-Identifier: MIT
"""Finds the times where a sound's brightness jumps (spectral centroid steps), e.g. Wander at
W Steps 100 % moving Timbre in sample-and-hold steps.

    python3 -I tools/steps.py file.wav first_s period_s [tolerance_s]

Prints the detected step times and checks them against the grid first + k * period: every
detected step must be on the grid (within tolerance, default 0.015 s) and at least half of the
grid points must have a detected step (a random step can be too small to see). Exit 0 if so.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np  # noqa: E402
from wavstats import read_wav  # noqa: E402

rate, x = read_wav(sys.argv[1])
first, period = float(sys.argv[2]), float(sys.argv[3])
tol = float(sys.argv[4]) if len(sys.argv) > 4 else 0.015
s = x[:, 0]
N, hop = 1024, 64
win = np.hanning(N)
freqs = np.fft.rfftfreq(N, 1 / rate)
cs = []
for i in range(0, len(s) - N, hop):
    m = np.abs(np.fft.rfft(s[i:i + N] * win))
    cs.append((m * freqs).sum() / (m.sum() + 1e-12))
cs = np.array(cs)
lag = N // hop
d = np.abs(cs[lag:] - cs[:-lag])
centre = (np.arange(len(d)) * hop + N) / rate          # the boundary between the two windows
thr = 6 * np.median(d) + 1.0
steps = []
for i in range(1, len(d) - 1):
    if d[i] > thr and d[i] >= d[i - 1] and d[i] >= d[i + 1]:
        if not steps or centre[i] - steps[-1] > period / 2:
            steps.append(centre[i])
end = len(s) / rate - N / rate
grid = [first + k * period for k in range(int((end - first) / period) + 1) if first + k * period > N / rate]
off = [t for t in steps if min(abs(t - g) for g in grid) > tol]
hit = sum(1 for g in grid if any(abs(t - g) <= tol for t in steps))
print("steps at", " ".join("%.3f" % t for t in steps))
print("grid points %d, with a detected step %d; steps off the grid: %d" % (len(grid), hit, len(off)))
sys.exit(0 if not off and hit * 2 >= len(grid) else 1)
