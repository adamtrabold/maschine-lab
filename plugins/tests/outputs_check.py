# SPDX-License-Identifier: MIT
#
# Spec v1.7 "Outputs": the A > B knob (Plaits' Out > Aux, Rings' Odd > Even) and Spread, at settings
# other than their defaults (the defaults are covered by the bit-identity harness). Renders with
# vst3render and checks: the corners do what the spec says (exact where the gain law is exact),
# Spread -100 % mirrors +100 %, no setting peaks above the louder single output, Rings' blend
# doesn't cancel (EVEN inverted), and moving either knob, or crossing Spread +-100 %, doesn't click.
#
#   python3 tests/outputs_check.py <build dir> [work dir]      (needs numpy; exit 0 = passed)
import os, subprocess, sys, tempfile

import numpy as np

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(here, '..', 'tools'))
from wavstats import read_wav  # noqa: E402

B = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', 'out', 'maschine-plus'))
T = sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp()
R = os.path.join(B, 'bin', 'Release', 'vst3render')
V = os.path.join(B, 'VST3', 'Release')
failed = []


def check(ok, text):
    print(('   ok   ' if ok else '   FAIL ') + text)
    if not ok:
        failed.append(text)


def db(x):
    return 20 * np.log10(max(float(x), 1e-12))


# Plug-in -> (A > B id, Spread id). Spread's normalized value is (s + 1) / 2.
IDS = {'Plaits': (13, 53), 'Rings': (44, 45), 'RingsFX': (45, 46)}
NOTES = {'Plaits': '48:0:1.2:0.9,55:0.4:1.2:0.8,60:0.8:1.2:0.9,67:1.2:1.2:0.8',
         'Rings': '48:0:1.2:0.9,55:0.4:1.2:0.8,60:0.8:1.2:0.9,67:1.2:1.2:0.8'}
count = [0]


def render(plugin, params, seconds=2.6, extra=()):
    count[0] += 1
    out = os.path.join(T, 'o%d.wav' % count[0])
    args = [R, '--rate', '48000', '--seconds', str(seconds), '--out', out]
    if plugin == 'RingsFX':
        args += ['--in', inp]
    args += ['--plugin', os.path.join(V, plugin + '.vst3'), '--params', params] + list(extra)
    if plugin != 'RingsFX':
        args += ['--notes', NOTES[plugin]]
    subprocess.run(args, check=True, capture_output=True)
    return read_wav(out)[1]


def p(plugin, a, s, more=''):
    ia, isp = IDS[plugin]
    return '%d=%r,%d=%r%s' % (ia, a, isp, (s + 1) / 2, more)


# Rings FX input: decaying noise bursts, the same both sides.
rng = np.random.default_rng(3)
x = np.zeros(int(48000 * 2.6))
for k in range(10):
    i = int(48000 * 0.25 * k)
    n = 1440
    x[i:i + n] += rng.uniform(-0.5, 0.5, n) * np.linspace(1, 0, n)
inp = os.path.join(T, 'in.wav')
sys.path.insert(0, os.path.join(here, '..', 'tools'))
from wavstats import write_wav  # noqa: E402
write_wav(inp, 48000, np.stack([x, x], 1))

# Models for Rings: Modal, String (worst cancellation), Sym Chord, Str+Verb. Plaits: engines VA, Chords, Swarm.
SOUNDS = {'Plaits': ['0=%r' % (e / 23) for e in (8, 14, 16)],
          'Rings': ['0=0', '0=0.4', '0=0.8', '0=1', '0=0.4,5=0'],
          'RingsFX': ['0=0,7=1', '0=0.4,7=1', '0=0.8,7=1']}

for plugin in ('Plaits', 'Rings', 'RingsFX'):
    print('-- %s' % plugin)
    for snd in SOUNDS[plugin]:
        pre = ',' + snd
        only_a = render(plugin, p(plugin, 0, 0, pre))
        only_b = render(plugin, p(plugin, 1, 0, pre))
        loud = max(np.abs(only_a).max(), np.abs(only_b).max())
        # 1. One output only: Spread has nothing to spread (left = right).
        for a in (0, 1):
            y = render(plugin, p(plugin, a, 1, pre))
            check(np.array_equal(y[:, 0], y[:, 1]), '%s %s: %s > only, Spread +100 %%: left = right' % (plugin, snd, 'AB'[a]))
        # 2. Spread -100 % is +100 % mirrored, exactly.
        for a in (0.3, 0.5, 0.8):
            yp = render(plugin, p(plugin, a, 1, pre))
            ym = render(plugin, p(plugin, a, -1, pre))
            check(np.array_equal(yp[:, ::-1], ym), '%s %s: A > B %d %%: Spread -100 %% = +100 %% with left and right swapped'
                  % (plugin, snd, a * 100))
        # 3. Peaks: no setting above the louder single output (each channel's gains add up to 1).
        worst = -1e9
        for a in (0.25, 0.5, 0.75):
            for s in (-1, -0.5, 0.5, 0.99, 1):
                y = render(plugin, p(plugin, a, s, pre))
                worst = max(worst, db(np.abs(y).max()) - db(loud))
        check(worst <= 0.01, '%s %s: highest peak over 15 settings %+.2f dB against the louder single output' % (plugin, snd, worst))
        # 4. The blend at Spread 0 against the outputs apart (A > B 50 %, Spread +100 %), RMS of L+R.
        apart = render(plugin, p(plugin, 0.5, 1, pre))
        mono = render(plugin, p(plugin, 0.5, 0, pre))
        rms = lambda y: np.sqrt(np.mean(y ** 2))
        lv = db(rms(mono[:, 0])) - db(np.sqrt((rms(apart[:, 0]) ** 2 + rms(apart[:, 1]) ** 2) / 2))
        # Measured, not a pass mark: two uncorrelated outputs blend 3 dB down; correlated ones more or
        # less, by their polarity (spec v1.7 "Outputs": EVEN is inverted in Rings' blend, which helps the
        # instrument's String and Sym Chord and hurts Rings FX Modal on a percussive input, about -10 dB).
        # The check only catches a near-total cancellation.
        check(lv > -12, '%s %s: blend at Spread 0 is %+.1f dB against each output on its own side' % (plugin, snd, lv))

    # 5. Clicks: knobs jumped while sounding (smoothed); crossing Spread +-100 % (EVEN's polarity, 10 ms fade).
    ia, isp = IDS[plugin]
    snd = SOUNDS[plugin][1]
    moves = [('A > B 0 -> 100 %', '%d=0,%d=1,%d=1@0.6' % (isp, ia, ia)),
             ('Spread -100 -> +100 %', '%d=0.5,%d=0,%d=1@0.6' % (ia, isp, isp)),
             ('Spread +100 -> 99 %', '%d=0.5,%d=1,%d=0.995@0.6' % (ia, isp, isp)),
             ('Spread 99 -> +100 %', '%d=0.5,%d=0.995,%d=1@0.6' % (ia, isp, isp))]
    for name, prm in moves:
        y = render(plugin, prm + ',' + snd)
        # A click is a step far above the signal's own sample-to-sample steps: compare the largest
        # second difference within 30 ms of the move with the largest elsewhere in 0.3-1.0 s.
        d2 = np.abs(np.diff(y, 2, axis=0)).max(1)
        at = int(0.6 * 48000)
        near = d2[at - 100:at + 1440].max()
        far = np.concatenate([d2[int(0.3 * 48000):at - 100], d2[at + 1440:int(1.0 * 48000)]]).max()
        # Level: no 5 ms window right after the move louder than 1 dB above both sides' loudest.
        w = 240
        env = np.array([np.sqrt(np.mean(y[k:k + w] ** 2)) for k in range(int(0.3 * 48000), int(1.0 * 48000), w)])
        k0 = (at - int(0.3 * 48000)) // w
        jump = db(env[k0:k0 + 6].max()) - db(max(env[:k0 - 1].max(), env[k0 + 6:].max()))
        check(near <= far * 1.05 and jump < 1.0,
              '%s: %s: largest step near the move %.1f%% of the largest elsewhere, level %+.1f dB' % (plugin, name, 100 * near / far, jump))

print('%d renders' % count[0])
print('OUTPUT CHECKS PASSED' if not failed else 'OUTPUT CHECKS FAILED (%d)' % len(failed))
sys.exit(1 if failed else 0)
