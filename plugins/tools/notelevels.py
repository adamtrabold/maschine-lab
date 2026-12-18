# SPDX-License-Identifier: MIT
"""Level of each given note's fundamental in a stereo float WAV, from both channels.

    python3 -I tools/notelevels.py file.wav start_s end_s note [note ...]

For each MIDI note: the strongest spectral peak within +-1.5 % of its frequency (Hann window,
power of left + power of right), in dB, and the measured frequency. Prints one line per note.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np  # noqa: E402
from wavstats import read_wav  # noqa: E402

rate, x = read_wav(sys.argv[1])
a, b = int(float(sys.argv[2]) * rate), int(float(sys.argv[3]) * rate)
seg = x[a:b]
w = np.hanning(len(seg))
n = 1 << int(math.ceil(math.log2(len(seg) * 4)))
power = sum(np.abs(np.fft.rfft(seg[:, c] * w, n)) ** 2 for c in (0, 1))
freqs = np.fft.rfftfreq(n, 1.0 / rate)
norm = (w.sum() / 2) ** 2
for note in sys.argv[4:]:
    f = 440.0 * 2 ** ((int(note) - 69) / 12)
    band = (freqs > f * 0.985) & (freqs < f * 1.015)
    k = np.argmax(np.where(band, power, 0))
    print("%s %.2f %.2f" % (note, 10 * math.log10(power[k] / norm + 1e-30), freqs[k]))
