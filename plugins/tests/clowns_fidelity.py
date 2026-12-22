# SPDX-License-Identifier: MIT
"""Clowns and Clowns FX against the unmodified firmwares, sample for sample.

    LAB_TEST_WANDER_SEED=12345 python3 -I tests/clowns_fidelity.py <build dir>

Each mode and quality is rendered twice at 32 kHz, the module's own rate (no conversion): by the
plug-in, and by clouds_render / parasites_render, which run upstream's processor as clouds.cc does and
share no code with Clowns. Every sample must be equal. Notes, chords, a frozen part and all the
knobs away from their defaults are covered. Exit status 0: all identical.
"""
import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools'))
import numpy as np  # noqa: E402
from wavstats import read_wav, write_wav  # noqa: E402

BUILD = sys.argv[1]
BIN = os.path.join(BUILD, 'bin', 'Release')
SEED = '12345'
os.environ['LAB_TEST_WANDER_SEED'] = SEED
MODES = ['Granular', 'Stretch', 'Loop', 'Spectral', 'Oliverb', 'Resonestor']
SECONDS = 3
DELAY = 0.005   # Trig, gate and V/Oct reach the module 5 blocks after the key
KNOBS = dict(position=0.37, size=0.61, density=0.83, texture=0.58, blend=0.9, spread=0.7, feedback=0.45, reverb=0.3)
IDS = {'Clowns': dict(position=1, size=2, density=4, texture=5, freeze=6, feedback=7, blend=8, spread=9, reverb=10, quality=12),
       'ClownsFX': dict(position=1, size=2, density=4, texture=5, freeze=6, blend=7, spread=8, feedback=9, reverb=10, quality=13)}
# (pitch, start, length): single notes, then two at once (sent 2 blocks apart)
NOTES = [(60, 0.1, 0.2), (67, 0.5, 0.3), (55, 1.0, 0.4), (62, 1.0, 0.4), (72, 2.2, 0.3)]
VOCT = [(0, 0), (0.5, 7), (1.0, -5), (1.002, 2), (2.2, 12)]
TRIGS = [(0.1, 0.2), (0.5, 0.3), (1.0, 0.4), (2.2, 0.3)]


def run(*args):
    subprocess.run([str(a) for a in args], check=True, stdout=subprocess.DEVNULL)


def main():
    bad = 0
    with tempfile.TemporaryDirectory() as tmp:
        rng = np.random.default_rng(7)
        t = np.arange(SECONDS * 32000) / 32000
        x = np.stack([0.4 * np.sin(2 * np.pi * 220 * t) * np.exp(-3 * (t % 0.5)), 0.2 * rng.uniform(-1, 1, len(t))], 1)
        write_wav(tmp + '/in.wav', 32000, x)
        for plugin, ids in IDS.items():
            fx = plugin == 'ClownsFX'
            for mode in range(6):
                for quality in range(4):
                    for freeze in (None, 1.5):
                        for spread in ([0.7, 0.2] if mode == 5 else [0.7]):
                            k = dict(KNOBS, spread=spread)
                            if mode == 4:
                                k['density'] = 0.6   # above, the reverb feeds itself
                            ref = [os.path.join(BIN, 'parasites_render' if mode > 3 else 'clouds_render'), '--out', tmp + '/ref.wav',
                                   '--seconds', SECONDS, '--mode', mode, '--quality', quality, '--noise', SEED]
                            for name, value in k.items():
                                ref += ['--' + name, value]
                            bundle = os.path.join(BUILD, 'VST3', 'Release', plugin + '.vst3')
                            knobs = [f'0={mode / 5}', f'{ids["quality"]}={quality / 3}'] + [f'{ids[n]}={v}' for n, v in k.items()]
                            plug = [os.path.join(BIN, 'vst3render'), '--rate', 32000, '--block', 32, '--seconds', SECONDS, '--out', tmp + '/plg.wav']
                            if fx:
                                ref += ['--in', tmp + '/in.wav']
                                plug += ['--in', tmp + '/in.wav']
                            plug += ['--plugin', bundle, '--preset', tmp + '/state', '--notes',
                                     ','.join(f'{p}:{a}:{n}:1' for p, a, n in NOTES)]
                            if freeze:
                                ref += ['--freeze-at', freeze]
                                plug += ['--params', f'{ids["freeze"]}=1@{freeze}']
                            # One reference gate per held stretch; the chord's second note is a second edge.
                            ref += ['--trig', ','.join(f'{a + DELAY}:{b}' for a, b in TRIGS), '--retrig', 1.002 + DELAY,
                                    '--note', ','.join(f'{a + DELAY}:{s}' for a, s in VOCT)]
                            run(*ref)
                            # The knobs come in as a saved project, so the plug-in starts in this mode as the
                            # reference does, instead of switching to it from its default.
                            run(BIN + '/vst3render', '--rate', 32000, '--seconds', 0.01, '--out', tmp + '/x.wav', '--plugin', bundle,
                                '--params', ','.join(knobs), '--state-out', tmp + '/state')
                            run(*plug)
                            a, b = read_wav(tmp + '/ref.wav')[1], read_wav(tmp + '/plg.wav')[1]
                            if fx:
                                b = b[32:]   # one block to collect the input: the reported latency
                            n = min(len(a), len(b))
                            diff = np.abs(a[:n] - b[:n])
                            level = np.sqrt((a[:n] ** 2).mean())
                            # With nothing coming in, Clowns' first five modes play only the input noise in 3 s.
                            if diff.max() > 0 or level < (1e-3 if fx or mode == 5 else 1e-8):
                                bad += 1
                                print(f'FAIL: {plugin} {MODES[mode]} quality {quality} freeze {freeze} spread {spread}: max difference {diff.max():.3g}'
                                      f' from {np.argmax(diff.max(1)) / 32000:.4f} s (first {np.argmax(diff.max(1) > 0) / 32000:.4f} s), level {level:.3g}')
    print('Clowns against the firmwares: ' + (f'{bad} case(s) differ' if bad else 'every mode and quality identical, with notes and Freeze, both plug-ins'))
    return 1 if bad else 0


sys.exit(main())
