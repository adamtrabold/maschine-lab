# SPDX-License-Identifier: MIT
#
# Spec v1.7 "Outputs": the A > B knob (Plaits' Out > Aux, Rings' Odd > Even), Spread and the
# automatic level matching, at settings other than their defaults (the defaults are covered by the
# bit-identity harness). Renders with vst3render and checks: the corners do what the spec says
# (exact where the gain law is exact), Spread -100 % mirrors +100 %, no setting peaks above the
# louder single output, a blend's level is within 1 dB of the outputs heard separately where it
# would lose level (and never boosted above that), the matching doesn't pump, and moving either
# knob doesn't click.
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
STEPS = []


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

# Plaits: VA VCF, VA, Waveshape (its blend loses most), Chords, Swarm, Modal. Rings: the 6 models at
# Polyphony 1, two at 4. Rings FX: the 6 models on the percussive input, two at Polyphony 4.
SOUNDS = {'Plaits': ['0=%r' % (e / 23) for e in (0, 8, 9, 14, 16, 20)],
          'Rings': ['0=%r,5=0' % (m / 5) for m in range(6)] + ['0=0.4', '0=0.8'],
          'RingsFX': ['0=%r,8=0' % (m / 5) for m in range(6)] + ['0=0,8=1', '0=1,8=1']}


def gains(a, s):   # core/engine/OutputPair.h pairGains
    q = min(a, 1 - a) * s
    return (1 - a) + q, a - q, (1 - a) - q, a + q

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
        # 4. Level matching. The outputs heard separately: A from A > B 0 %, B from 100 % (the DSP
        # doesn't depend on the knob). A channel with gains gA, gB carries ref = gA PA + gB PB when
        # they don't interfere; the plain blend gA A + gB B carries less where they cancel. The
        # plug-in must make up that loss to within 1 dB, and never boost above max(ref, plain).
        A, Bo = only_a[:, 0], only_b[:, 0]
        PA, PB = np.mean(A ** 2), np.mean(Bo ** 2)
        lo, hi, limited, gainstep = 1e9, -1e9, [], 0.0
        for a in (0.25, 0.5, 0.75):
            for sp in (0, 0.5):
                y = render(plugin, p(plugin, a, sp, pre))
                gl, bl, gr, br = gains(a, sp)
                for ch, (ga, gb) in enumerate(((gl, bl), (gr, br))):
                    plain = ga * A + gb * Bo
                    ref = ga * PA + gb * PB
                    lv = 10 * np.log10(np.mean(y[:, ch] ** 2) / ref)
                    hi = max(hi, 10 * np.log10(np.mean(y[:, ch] ** 2) / max(ref, np.mean(plain ** 2))))
                    # Short by more than 1 dB only where the peak rule stops it: the output then
                    # peaks within 1.5 dB of the louder output.
                    if lv < -1.0:
                        head = db(loud) - db(np.abs(y[:, ch]).max())
                        limited.append((a, sp, ch, lv, head))
                        if head > 1.5:
                            lo = min(lo, lv)
                    else:
                        lo = min(lo, lv)
                    # The applied gain (out / plain) in 10 ms windows where the blend sounds (above
                    # -30 dB of its peak): its largest step per window, reported (the slow boost is
                    # bounded by mi_tests; the peak ceiling acts like a limiter, instantly).
                    w = 480
                    m = (len(plain) // w) * w
                    rp = np.sqrt(np.mean(plain[:m].reshape(-1, w) ** 2, 1))
                    ro = np.sqrt(np.mean(y[:m, ch].reshape(-1, w) ** 2, 1))
                    ok = rp > rp.max() * 10 ** (-30 / 20)
                    both = ok[1:] & ok[:-1]
                    if both.any():
                        gdb = 20 * np.log10(np.maximum(ro, 1e-20) / np.maximum(rp, 1e-20))
                        gainstep = max(gainstep, float(np.abs(np.diff(gdb))[both].max()))
        check(lo >= -1.0 and hi <= 0.5, '%s %s: level against the outputs heard separately %+.1f dB at worst, never above '
              'them or the plain blend by more than %+.1f dB (6 settings x 2 channels)' % (plugin, snd, lo, hi))
        for a, sp, ch, lv, head in limited:
            print('   note %s %s: A > B %d %%, Spread %d %%, %s: %+.1f dB, held by the peak rule (peak %.1f dB under the louder output)'
                  % (plugin, snd, a * 100, sp * 100, 'LR'[ch], lv, head))
        STEPS.append(gainstep)
        print('   info %s %s: applied gain moves at most %.1f dB per 10 ms' % (plugin, snd, gainstep))

    # 5. Clicks: knobs jumped while sounding (smoothed), into and out of the defaults.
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

print('%d renders; applied gain step per 10 ms: largest %.1f dB, median %.1f dB' % (count[0], max(STEPS), float(np.median(STEPS))))
print('OUTPUT CHECKS PASSED' if not failed else 'OUTPUT CHECKS FAILED (%d)' % len(failed))
sys.exit(1 if failed else 0)
