# SPDX-License-Identifier: MIT
"""Beans and Beans FX against the module's own sound code (archive/design/beads/spec.md, checks 1 to 3):

    python3 -I tests/beads_reference.py [build folder, default out/maschine-plus]

Renders the same settings with the plug-ins (vst3render) and with upstream's DSP fed as the firmware
does (beads_render), the same dice in both, and compares every sample. Beans FX is shifted by the latency
it reports. Exit status 1 if any sample differs.
"""
import os
import struct
import subprocess
import sys
import tempfile

import numpy as np

BUILD = sys.argv[1] if len(sys.argv) > 1 else "out/maschine-plus"
BIN = os.path.join(BUILD, "bin/Release")
RATE, SECONDS, LATENCY = 48000, 5, 188
work = tempfile.mkdtemp()
failures = 0


def write_wav(path, x):
    data = np.asarray(x, np.float32).tobytes()
    head = struct.pack("<IHHIIHH", 16, 3, 2, RATE, RATE * 8, 8, 32)
    with open(path, "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVEfmt " + head + b"data" + struct.pack("<I", len(data)) + data)


def read_wav(path):
    with open(path, "rb") as f:
        return np.frombuffer(f.read()[44:], np.float32).reshape(-1, 2)


def run(*command):
    result = subprocess.run(command, env=dict(os.environ, LAB_TEST_WANDER_SEED="33"), capture_output=True, text=True)
    if result.returncode:
        sys.exit(f"{' '.join(command)}\n{result.stderr}")


def loop():
    t = np.arange(RATE * SECONDS) / RATE
    x = np.zeros((len(t), 2))
    dice = np.random.default_rng(1)
    for i in range(SECONDS * 4):
        at = i * RATE // 4
        s = t[: len(t) - at]
        hz = 110 * 2 ** ([0, 3, 7, 10][i % 4] / 12)
        x[at:, 0] += 0.3 * np.exp(-6 * s) * np.sin(2 * np.pi * hz * s)
        x[at:, 1] += 0.25 * np.exp(-6 * s) * np.sin(3 * np.pi * hz * s) + 0.05 * np.exp(-60 * s) * dice.standard_normal(len(s))
    return x


def compare(name, effect, params, options, notes=""):
    """`params`: normalized, by ID, "value@seconds" for a change. `options`: beads_render's."""
    global failures
    ours, theirs = os.path.join(work, "ours.wav"), os.path.join(work, "theirs.wav")
    source = os.path.join(work, "in.wav")
    plugin = os.path.join(BUILD, "VST3/Release", "BeansFX.vst3" if effect else "Beans.vst3")
    command = [os.path.join(BIN, "vst3render"), "--out", ours, "--seconds", str(SECONDS)]
    command += (["--in", source] if effect else []) + ["--plugin", plugin]
    command += ["--params", ",".join(f"{k}={v}" for k, v in params.items())]
    run(*(command + (["--notes", notes] if notes else [])))
    command = [os.path.join(BIN, "beads_render"), "granular" if effect else "synth", "--out", theirs, "--seconds", str(SECONDS)]
    command += ["--random", "33", "--gain", "1"] + (["--in", source] if effect else [])
    for key, value in options.items():
        command += ["--" + key.replace("_", "-"), str(value)]
    run(*command)
    a, b = read_wav(ours)[LATENCY if effect else 0:], read_wav(theirs)
    n = min(len(a), len(b))
    worst, peak = np.abs(a[:n] - b[:n]).max(), np.abs(b[:n]).max()
    good = worst == 0 and peak > 0.01
    failures += not good
    print(f"{'pass' if good else 'FAIL'}  {name}: peak {peak:.3f}, largest difference {worst:.2g}")


write_wav(os.path.join(work, "in.wav"), loop())
# IDs: 0 Density 1 Time 2 Size 3 Shape 4 Pitch 5 Freeze 6 Feedback/Bank 7 Dry/Wet 8 Seed Latch 9-12 amounts
# 13 Quality 15 Reverb 16 Seed Src 46 Drone. beads_render: pots, 0.5 = noon.
D = dict(time=0.1, size=0.75, shape=0.5, pitch=0.5, density=0.8, dry_wet=0.5)
# Notes that rise on the sample where beads_render's SEED does: it copies the firmware's 2.5 ms delay, and
# a note's gate is low for its first sample.
NOTES = ",".join(f"60:{(i * 12000 + 119.5) / RATE:.7f}:{6001 / RATE:.7f}:1" for i in range(SECONDS * 4))
SEED = dict(seed_hz=4)
print("1  Beans FX against upstream's Processor")
compare("defaults", True, {}, D)
compare("random Time, Size, Shape, Pitch", True, {9: 0.875, 10: 0.75, 11: 0.25, 12: 0.125},
        D | dict(time_amount=0.875, size_amount=0.75, shape_amount=0.25, pitch_amount=0.125))
compare("steady, pitched, Feedback, Reverb", True, {0: 0.3, 4: 0.9, 6: 0.6, 15: 0.7},
        D | dict(density=0.3, pitch=0.9, feedback=0.6, reverb=0.7))
compare("frozen cloud", True, {5: "1@0.96"}, D | dict(freeze="0.96:9"))
compare("clean tape", True, {13: 1 / 3}, D | dict(quality=1))
compare("delay", True, {0: 0.3, 2: 1, 7: 1}, D | dict(density=0.3, size=1, dry_wet=1))
compare("delay, pitched and filtered", True, {0: 0.3, 2: 1, 4: 0.75, 7: 1, 10: 0.25},
        D | dict(density=0.3, size=1, pitch=0.75, dry_wet=1, size_amount=0.25))
compare("delay, frozen", True, {0: 0.3, 1: 0.4, 2: 1, 5: "1@2.56", 7: 1},
        D | dict(density=0.3, time=0.4, size=1, dry_wet=1, freeze="2.56:9"))
compare("seed, latched, Even", True, {0: 0.1, 7: 1, 16: 0.5}, D | dict(density=0.1, dry_wet=1) | SEED, NOTES)
compare("seed, latched, Random", True, {0: 0.75, 7: 1, 16: 0.5}, D | dict(density=0.75, dry_wet=1) | SEED, NOTES)
compare("seed, unlatched, Middle", True, {0: 0.5, 7: 1, 8: 0, 16: 0.5}, D | dict(density=0.5, dry_wet=1, seed_button="off") | SEED, NOTES)
compare("seed, unlatched, roll", True, {0: 0.25, 7: 1, 8: 0, 16: 0.5}, D | dict(density=0.25, dry_wet=1, seed_button="off") | SEED, NOTES)
compare("seed, delay", True, {0: 0.475, 2: 1, 7: 1, 16: 0.5}, D | dict(density=0.475, size=1, dry_wet=1) | SEED, NOTES)

print("2  Beans, Drone On, against upstream's Synth")
S = D | dict(time=0.25)
drone = {16: 0, 46: 1}
for bank in (0, 4, 11):
    feedback = ((bank + 0.5) / 12 + 0.002) / 1.005
    compare(f"bank {bank}, no grains", False, drone | {6: bank / 11}, S | dict(feedback=feedback, seed_button="off"))
    # The last bank rolls Time on our side, which uses the dice in another order: no randomness there.
    amounts = {} if bank == 11 else {9: 0.75, 12: 0.75}
    compare(f"bank {bank}, grains, Reverb", False, drone | {6: bank / 11, 8: 1, 15: 0.5} | amounts,
            S | dict(feedback=feedback, reverb=0.5) | ({} if bank == 11 else dict(time_amount=0.75, pitch_amount=0.75)))
compare("dirty tape's bits, frozen", False, drone | {8: 1, 13: 0, 5: "1@0.96"},
        S | dict(feedback=(0.5 / 12 + 0.002) / 1.005, quality=0, freeze="0.96:9"))

print("3  Dry/Wet 0 %, a sine at -6 dBFS, upstream alone (the plug-in's figures: beads_tests 3)")
for quality, rate in ((0, 24000), (1, 48000), (2, 32000), (3, 48000)):
    RATE = rate
    t = np.arange(rate * 2) / rate
    tone = 0.5 * np.sin(2 * np.pi * 440 * t)
    write_wav(os.path.join(work, "tone.wav"), np.stack([tone, tone], 1))
    out = os.path.join(work, "level.wav")
    run(os.path.join(BIN, "beads_render"), "granular", "--in", os.path.join(work, "tone.wav"), "--out", out, "--seconds", "2",
        "--gain", "1", "--quality", str(quality), "--dry-wet", "0")
    x = read_wav(out)[rate:, 0]
    print(f"      quality {quality}: {20 * np.log10(np.sqrt((x ** 2).mean()) / (0.5 / np.sqrt(2))):.2f} dB")
print(f"{failures} differences" if failures else "all identical")
sys.exit(1 if failures else 0)
