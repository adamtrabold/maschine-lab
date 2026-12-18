# SPDX-License-Identifier: MIT
"""Compares two stereo float WAVs sample by sample:
    python3 -I tools/compare.py a.wav b.wav [end_seconds] [start_seconds] [lag_frames_of_b]

Prints the largest absolute difference and its level relative to the peak of a. Exit 0 if equal
(within 1e-6 of the peak).
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np  # noqa: E402
from wavstats import read_wav  # noqa: E402

ra, a = read_wav(sys.argv[1])
rb, b = read_wav(sys.argv[2])
lag = int(sys.argv[5]) if len(sys.argv) > 5 else 0
b = b[lag:]
n = min(len(a), len(b))
if len(sys.argv) > 3 and float(sys.argv[3]) > 0:
    n = min(n, int(float(sys.argv[3]) * ra))
start = int(float(sys.argv[4]) * ra) if len(sys.argv) > 4 else 0
d = np.abs(a[start:n] - b[start:n]).max()
peak = np.abs(a[start:n]).max()
rel = 20 * math.log10(d / peak) if d > 0 and peak > 0 else float("-inf")
print(f"{os.path.basename(sys.argv[1])} vs {os.path.basename(sys.argv[2])}: {n} frames, "
      f"peak {peak:.4f}, max |diff| {d:.3g} ({rel:.1f} dB re peak){'  IDENTICAL' if d == 0 else ''}")
sys.exit(0 if d <= 1e-6 * max(peak, 1e-9) else 1)
