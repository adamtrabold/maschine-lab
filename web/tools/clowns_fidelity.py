# SPDX-License-Identifier: MIT
"""Clowns on the page against the plug-ins: 28 cases (4 qualities; Clowns FX in all 6 modes), sample for sample.

    python3 web/tools/clowns_fidelity.py      (needs node and the plug-ins built, as fidelity.py)

At 32 kHz, Clowns' own rate, with notes, Feedback, Reverb, and Freeze at 1.5 s, and the same random seed on
both sides (fidelity.py can't seed the page's side, and Clowns has input noise). Exit status 0: all equal.
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'plugins', 'tools'))
import numpy as np  # noqa: E402
from wavstats import read_wav, write_wav  # noqa: E402

B = os.environ.get('LAB_BUILD', os.path.join(ROOT, 'plugins/out/maschine-plus'))
os.environ['LAB_TEST_WANDER_SEED'] = '12345'


def run(*cmd):
    return subprocess.run([str(c) for c in cmd], check=True, capture_output=True, text=True).stdout


bad = 0
with tempfile.TemporaryDirectory() as T:
    t = np.arange(96000) / 32000
    rng = np.random.default_rng(1)
    write_wav(T + '/i.wav', 32000, np.stack([.4 * np.sin(1382 * t) * np.exp(-3 * (t % .5)), .2 * rng.uniform(-1, 1, 96000)], 1))
    freeze = (48000 - 48000 % 128) / 32000
    for pl, name, fb, quality in (('C', 'Clowns', 0, 11), ('G', 'ClownsFX', 9, 13)):   # Clowns has no Mode: Resonestor
        reverb, frz = (9, 6) if pl == 'C' else (10, 6)
        for m in range(6) if pl == 'G' else [5]:
            for q in range(4):
                fx = ['--in', T + '/i.wav'] if pl == 'G' else []
                render = [B + '/bin/Release/vst3render', '--rate', 32000, '--block', 128]
                plugin = ['--plugin', f'{B}/VST3/Release/{name}.vst3']
                run(*render, '--seconds', 0.01, '--out', T + '/x.wav', *plugin, '--params', (f'0={m / 5},' if pl == 'G' else '') + f'{quality}={q / (6 if pl == "G" else 3)},{fb}=0.4,{reverb}=0.3', '--state-out', T + '/state')
                run(*render, '--seconds', 3, '--out', T + '/n.wav', *fx, *plugin, '--preset', T + '/state', '--params', f'{frz}=1@{freeze}',
                    '--notes', '60:0.1:0.3:1,67:0.6:0.3:1,72:0.6:0.4:1')
                run('node', HERE + '/clowns_fidelity.js', pl, m, q, T + '/w.f32', *fx[1:])
                a, b = read_wav(T + '/n.wav')[1], np.fromfile(T + '/w.f32', '<f4').reshape(-1, 2)
                d = np.abs(a[:96000] - b[:96000]).max()
                if d or np.abs(a).max() < 0.01:
                    bad += 1
                    print(f'{name} mode {m} quality {q}: largest difference {d:.3g}, peak {np.abs(a).max():.3g}')
print(f'{28 - bad} of 28 cases identical')
sys.exit(1 if bad else 0)
