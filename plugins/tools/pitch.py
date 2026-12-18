# SPDX-License-Identifier: MIT
"""Fundamental frequency of a stereo float WAV (left + right), between two times.

    python3 -I tools/pitch.py file.wav [start_s] [end_s] [min_hz]

Hann-windowed FFT, zero-padded 8x, parabolic interpolation on the log magnitude of the lowest
strong peak above min_hz. Prints Hz and the offset in cents from the nearest equal-tempered note
(A4 = 440 Hz).
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np  # noqa: E402
from wavstats import read_wav  # noqa: E402


def fundamental(path, start=0.5, end=None, min_hz=20.0):
    rate, x = read_wav(path)
    s = x[int(start * rate):(int(end * rate) if end else None)].sum(axis=1)
    s = s - s.mean()
    w = np.hanning(len(s))
    n = 1 << int(math.ceil(math.log2(len(s) * 8)))
    mag = np.abs(np.fft.rfft(s * w, n))
    freqs = np.fft.rfftfreq(n, 1.0 / rate)
    lo = int(min_hz / rate * n)
    top = mag[lo:].max()
    # lowest local maximum within 20 dB of the strongest
    for k in range(lo + 1, len(mag) - 1):
        if mag[k] > top * 0.1 and mag[k] >= mag[k - 1] and mag[k] >= mag[k + 1]:
            a, b, c = (math.log(mag[k - 1] + 1e-30), math.log(mag[k] + 1e-30), math.log(mag[k + 1] + 1e-30))
            p = 0.5 * (a - c) / (a - 2 * b + c)
            return (k + p) * rate / n, rate
    return float("nan"), rate


if __name__ == "__main__":
    path = sys.argv[1]
    start = float(sys.argv[2]) if len(sys.argv) > 2 else 0.5
    end = float(sys.argv[3]) if len(sys.argv) > 3 else None
    min_hz = float(sys.argv[4]) if len(sys.argv) > 4 else 20.0
    f, rate = fundamental(path, start, end, min_hz)
    note = 69 + 12 * math.log2(f / 440.0)
    print(f"{path}: rate {rate} Hz, f0 {f:.3f} Hz, note {note:.3f}, {100 * (note - round(note)):+.2f} cents")
