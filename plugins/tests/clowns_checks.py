# SPDX-License-Identifier: MIT
"""End-to-end checks of Clowns and Clowns FX as a host uses them (design/clowns/spec.md).

    python3 -I tests/clowns_checks.py <build dir> [page-1 build dir]

Run by tests/plugin_checks.sh, section 22. That the sound is the firmwares' own is
tests/clowns_fidelity.py; the engine without VST3 is tests/clowns_tests.cpp. Exit status 0: all ok.
"""
import os
import struct
import subprocess
import sys
import tempfile
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools'))
import numpy as np  # noqa: E402
from wavstats import read_wav, write_wav  # noqa: E402

BUILD = sys.argv[1]
PAGE1 = sys.argv[2] if len(sys.argv) > 2 else None
os.environ.setdefault('LAB_TEST_WANDER_SEED', '12345')
MODES = ['Granular', 'Stretch', 'Loop', 'Spectral', 'Oliverb', 'Resonestor']
# Parameter IDs (ClownsParams.h). Jacks: Src, Amt, Shape, Rate from the first ID.
# Clowns has no Mode: it is Resonestor. Its jacks have the same IDs as the effect's.
C = dict(pos=0, size=1, pitch=2, dens=3, text=4, freeze=5, fb=6, dw=7, spread=8, reverb=9, quality=11, voct=12, bend=14)
G = dict(mode=0, pos=1, size=2, pitch=3, dens=4, text=5, freeze=6, dw=7, spread=8, fb=9, reverb=10, gain=12, quality=13, voct=14, auto=54, strip=55)
LONG = 6   # the FX's Quality list: 0-3 the module's, 4-6 the longer memories
JPOS, JFREEZE, JTRIG = 24, 44, 48
STRIP = 65537
failures = 0
tmp = tempfile.mkdtemp()


def check(ok, what):
    global failures
    failures += not ok
    print(('   ok   ' if ok else '   FAIL ') + what)


def render(plugin, params=(), notes='', seconds=1.0, rate=44100, x=None, preset=None, state=None, build=BUILD, extra=()):
    """params: (id, normalized[, time]). Returns the stereo output; vst3render exits 2 on NaN or inf."""
    out = tmp + '/o.wav'
    cmd = [build + '/bin/Release/vst3render', '--rate', rate, '--seconds', seconds, '--out', out, *extra]
    if x is not None:
        write_wav(tmp + '/i.wav', rate, x)
        cmd += ['--in', tmp + '/i.wav']
    cmd += ['--plugin', f'{build}/VST3/Release/{plugin}.vst3']
    if preset:
        cmd += ['--preset', preset]
    if params:
        cmd += ['--params', ','.join(f'{p[0]}={p[1]:.9g}' + (f'@{p[2]}' if len(p) > 2 else '') for p in params)]
    if notes:
        cmd += ['--notes', notes]
    if state:
        cmd += ['--state-out', state]
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True)
    if r.returncode not in (0, 2):
        raise SystemExit(f'clowns_checks: vst3render exit {r.returncode}: {r.stderr}')
    return read_wav(out)[1]


def rms(x):
    return 10 * np.log10(np.mean(np.asarray(x, float) ** 2) + 1e-20)


def pitch(x, rate=44100):
    """The played MIDI note: the lowest partial within 20 dB of the strongest (as tools/pitch.py)."""
    s = np.abs(np.fft.rfft(x.sum(1) * np.hanning(len(x)), 1 << 19))
    f = np.arange(len(s)) * rate / (1 << 19)
    peak = (s[1:-1] > s[:-2]) & (s[1:-1] >= s[2:]) & (f[1:-1] > 50) & (s[1:-1] > 0.1 * s[f > 50].max())
    return 69 + 12 * np.log2(f[1:-1][peak][0] / 440)


def tone(seconds, rate=44100, hz=220, level=0.3):
    t = np.arange(int(seconds * rate)) / rate
    return np.repeat((level * np.sin(2 * np.pi * hz * t))[:, None], 2, 1)


def noise(seconds, rate=44100, level=0.3, seed=1):
    return np.random.default_rng(seed).uniform(-level, level, (int(seconds * rate), 2))


def notes_and_pitch():
    print('-- 22a. Notes')
    x = render('Clowns', notes='60:0.05:0.3:1')
    check(-25 < 20 * np.log10(np.abs(x).max()) < 0, f'one pad at the defaults is heard (peak {20 * np.log10(np.abs(x).max()):.1f} dBFS)')
    quietest = min(rms(render('Clowns', [(C['pos'], v)], f'{n}:0.05:0.3:1')[2205:13230]) for v in (0, 0.01, 0.1, 0.9, 0.99, 1) for n in (36, 60, 84))
    quietest = min(quietest, *(rms(render('Clowns', [(C['pos'], v), (C['text'], t)], '60:0.05:0.3:1')[2205:13230]) for v in (0, 0.1, 0.5, 1) for t in (0, 0.8, 1)))
    check(quietest > -48, f'a pad is heard wherever Position is, ends included (quietest {quietest:.1f} dBFS)')
    jack = [(C['pos'], 0), (JPOS, 4 / 7), (JPOS + 1, 0)]   # the strip pulls it below 0
    low = rms(render('Clowns', jack + [(STRIP, 1)], '60:0.3:0.3:1')[13230:24255])
    check(low > -45, f'and with a jack pulling it past the end ({low:.1f} dBFS)')
    a, b = (render('Clowns', p, '60:0.05:0.3:1') for p in ([], [(20, 1 / 7), (21, 1)]))
    check(rms(a - b) > -50, f'the Blend jack does something at the defaults ({rms(a - b):.1f} dBFS)')
    f = [(C['freeze'], 1), (C['quality'], 1 / 3, 0.2)]
    a, b = (render('Clowns', p, '60:0.4:0.1:1,67:0.7:0.1:1,64:1:0.1:1', seconds=1.5) for p in (f, f[1:]))
    check(rms(a - b) > -50, f'Freeze stays on through a new Quality ({rms(a - b):.1f} dBFS)')
    notes, states = '60:0.5:0.1:1,67:0.8:0.1:1,64:1.1:0.1:1', {}
    for on in (0, 1):
        render('Clowns', [(C['freeze'], on)], seconds=0.3, state=tmp + f'/f{on}')
        states[on] = [render('Clowns', notes=notes, seconds=1.6, preset=tmp + f'/f{on}'),
                      render('Clowns', [(C['freeze'], on)], notes, seconds=1.6, extra=['--reactivate', 0.3])]
    for i, what in enumerate(('a saved project', 'the host stopping and starting it')):
        d = rms(states[0][i] - states[1][i])
        check(d > -50, f'Freeze On still works after {what} ({d:.1f} dBFS)')
    unison = [(C['size'], 0), (C['dens'], 0.8)]
    got = [pitch(render('Clowns', unison, f'{n}:0.02:0.8:1')[8000:]) for n in (48, 60, 67, 72)]
    check(max(abs(g - n) for g, n in zip(got, (48, 60, 67, 72))) < 0.15, 'Resonestor plays the key: ' + ', '.join(f'{g:.2f}' for g in got))
    fixed = pitch(render('Clowns', unison + [(C['voct'], 49 / 73)], '72:0.02:0.8:1')[8000:])
    check(abs(fixed - 60) < 0.15, f'V/Oct on C4: key 72 plays {fixed:.2f}')
    bent = pitch(render('Clowns', unison + [(65536, 1.0)], '60:0.02:0.8:1')[8000:])
    check(abs(bent - 62) < 0.15, f'bend up 2 st: key 60 plays {bent:.2f}')
    back = pitch(render('Clowns', unison + [(C['dens'], 0.93)], '60:0.02:1.9:1,67:0.4:0.4:1', seconds=2)[int(1.2 * 44100):])
    check(abs(back - 60) < 0.2, f'letting go of 67 goes back to the held 60: {back:.2f}')


def recording():
    print('-- 22b. A frozen sound in the saved project')
    x = np.concatenate([tone(1.5), np.zeros((22050, 2))])
    ok = quiet = same = True
    for mode in range(4):
        for quality in range(7):
            p = [(G['mode'], mode / 5), (G['quality'], quality / LONG), (G['pos'], 0.1)]
            render('ClownsFX', p + [(G['freeze'], 1, 1.4)], seconds=1.6, x=x, state=tmp + '/a')
            loaded = render('ClownsFX', preset=tmp + '/a', seconds=2, state=tmp + '/b')
            level = rms(loaded[44100:])
            same &= open(tmp + '/a', 'rb').read() == open(tmp + '/b', 'rb').read()
            if level < -60:
                ok = False
                print(f'        {MODES[mode]} quality {quality}: {level:.1f} dBFS after loading')
            render('ClownsFX', p, seconds=1.6, x=x, state=tmp + '/n')
            quiet &= os.path.getsize(tmp + '/n') < 1000
    check(ok, 'loads and sounds with nothing coming in: 4 modes x 7 qualities')
    check(same, 'saves again as the same bytes')
    check(quiet, 'not frozen: only the knobs are saved')
    # From here on Granular, 1s Stereo.
    render('ClownsFX', [(G['pos'], 0.1), (G['freeze'], 1, 1.4)], seconds=1.6, x=x, state=tmp + '/a')
    good = open(tmp + '/a', 'rb').read()
    kept = render('ClownsFX', preset=tmp + '/a', seconds=2, extra=['--reactivate', 1])
    check(rms(kept[int(1.3 * 44100):]) > -60, 'still held after the host stops and starts the plug-in')
    after = render('ClownsFX', [(G['freeze'], 0, 0.5)], preset=tmp + '/a', seconds=3)
    check(rms(after[int(2.2 * 44100):]) < -75, 'Freeze Off lets go: silence once the memory has run out')
    # The layout: core/vst/StateSection.h and ClownsRecording.h. Kept by hand here, so a change to it fails.
    at = good.index(b'REC1')
    version, size, checksum, mode, quality, large, small = struct.unpack('<7I', good[at + 4:at + 32])
    content = good[at + 16:]
    check((version, size, checksum) == (1, len(content), zlib.crc32(content)) and (mode, quality, large, small) == (0, 0, 118784, 65408),
          f'saved as section REC1 version 1: {size} bytes, checksum, mode, quality and buffer sizes')
    check(good.count(b'REC1') == 1, 'once')

    def section(content, tag=b'REC1', version=1):
        return good[:at] + tag + struct.pack('<III', version, len(content), zlib.crc32(content)) + content

    def word(i, value):
        return section(content[:4 * i] + struct.pack('<I', value) + content[4 * i + 4:])
    unknown = b'XTRA' + struct.pack('<III', 1, 5, zlib.crc32(b'hello')) + b'hello'
    for name, data in {'as saved': section(content), 'after a section it does not know': good[:at] + unknown + good[at:]}.items():
        open(tmp + '/d', 'wb').write(data)
        check(rms(render('ClownsFX', preset=tmp + '/d', seconds=1.5)[22050:]) > -60, f'recording {name}: loads')
    # Damaged, then well-formed but not for this build.
    damaged = {
        'cut short': good[:-1000], 'cut in its header': good[:at + 9], 'one byte wrong': good[:-5000] + bytes([good[-5000] ^ 1]) + good[-4999:],
        'absurd length': good[:at + 8] + struct.pack('<I', 0xfffffff0) + good[at + 12:],
        'version 2': section(content, version=2), 'empty': section(b''), 'only its header': section(content[:16]),
        'not whole words': section(content[:-3]), 'shorter than its mode needs': section(content[:-4]),
        'longer than any': section(content + bytes(200000)), 'mode 4': word(0, 4), 'mode 99': word(0, 99), 'quality 4 with the short memory': word(1, 4), 'quality 7': word(1, 7),
        'other buffer sizes': word(2, 262144)}
    for name, data in damaged.items():
        open(tmp + '/d', 'wb').write(data)
        y = render('ClownsFX', preset=tmp + '/d', seconds=1.5)
        check(np.isfinite(y).all() and rms(y[22050:]) < -75, f'recording {name}: opens unfrozen, no crash')
    # Whatever is in there: 60 random ones, a third with a checksum that is right for the damage.
    random = np.random.default_rng(1)
    fine = True
    for i in range(60):
        if i % 3 == 0:
            data = good[:random.integers(0, len(good))]
        else:
            head = bytearray(good if i % 3 == 1 else content)
            for _ in range(random.integers(1, 20)):
                head[random.integers(0, min(len(head), 400) if random.random() < .5 else len(head))] = random.integers(0, 256)
            data = bytes(head) if i % 3 == 1 else section(bytes(head))
        open(tmp + '/d', 'wb').write(data)
        try:
            fine &= bool(np.isfinite(render('ClownsFX', preset=tmp + '/d', seconds=0.5)).all())
        except SystemExit as e:   # damaged knobs may be refused (exit 1); a crash is a negative exit status
            if 'exit -' in str(e):
                fine = False
                print(f'        case {i}: {e}')
    check(fine, '60 random damages: no crash, all finite')


def freeze():
    print('-- 22c. Freeze, wipes, jacks')
    x = np.concatenate([tone(1.5), np.zeros((int(2.5 * 44100), 2))])
    p = [(G['pos'], 0.1)]
    held = render('ClownsFX', p + [(G['freeze'], 1, 1.4)], seconds=4, x=x)
    free = render('ClownsFX', p, seconds=4, x=x)
    check(rms(held[3 * 44100:]) > -45 and rms(free[3 * 44100:]) < -75, f'Freeze holds the sound ({rms(held[3 * 44100:]):.1f} against {rms(free[3 * 44100:]):.1f} dBFS)')
    y = render('ClownsFX', p + [(G['freeze'], 1, 1.4), (G['mode'], 0.4, 2)], seconds=4, x=x)
    check(rms(y[3 * 44100:]) > -45, 'Granular to Loop keeps it')
    for what, change in (('Quality', (G['quality'], 1 / LONG, 2)), ('Spectral', (G['mode'], 0.6, 2)), ('Oliverb', (G['mode'], 0.8, 2))):
        y = render('ClownsFX', p + [(G['freeze'], 1, 1.4), change], seconds=4, x=x)
        check(rms(y[int(3.4 * 44100):]) < -60, f'{what} empties it')
    strip = p + [(JFREEZE, 4 / 8), (JFREEZE + 1, 1)]
    y = render('ClownsFX', strip + [(STRIP, 1, 1.4)], seconds=4, x=x)
    z = render('ClownsFX', strip + [(STRIP, 1, 1.4), (STRIP, 0, 1.9)], seconds=4, x=x)
    check(rms(y[3 * 44100:]) > -45 and rms(z[int(3.5 * 44100):]) < -75, 'the strip on the Freeze jack holds and lets go')
    # Trig jack: a square LFO at 4 Hz (rate knob, right half) gives Resonestor a burst each cycle.
    rate = 0.5 + 0.5 * np.log(4 / 0.02) / np.log(1000)
    y = render('Clowns', [(C['dens'], 0.4), (JTRIG, 2 / 7), (JTRIG + 1, 1), (JTRIG + 2, 4 / 6), (JTRIG + 3, rate)], seconds=3)
    e = np.array([rms(y[i:i + 441]) for i in range(22050, len(y) - 441, 441)])
    hits = int(((e[1:] - e[:-1]) > 6).sum())
    check(9 <= hits <= 11, f'an LFO on the Trig jack plays {hits} hits in 2.5 s at 4 Hz')
    # Mode and quality changes: the old sound fades instead of being cut. Only the change itself is
    # judged, 12 ms: what the new mode then does by itself (Loop sliding to its delay the first time,
    # a recording that starts from empty) can still step, as on the module (docs/BACKLOG.md).
    x = tone(2, hz=110)
    worst = 0
    for a in range(6):
        for change in [(G['mode'], b / 5, 1.5) for b in range(6) if b != a] + [(G['quality'], q / LONG, 1.5) for q in (1, 4)]:
            y = render('ClownsFX', p + [(G['mode'], a / 5), change], seconds=2, x=x)
            worst = max(worst, np.abs(np.diff(y[int(1.495 * 44100):int(1.512 * 44100)], axis=0)).max())
    check(worst < 0.02, f'30 mode changes and 12 quality changes: no cut (largest step {worst:.3f}, tone level 0.3)')


def drones():
    print('-- 22d. The drone, from the input noise alone')
    for mode, seconds in ((0, 12), (1, 30), (2, 35), (3, 14)):
        x = render('ClownsFX', [(G['mode'], mode / 5), (G['dens'], 0.2), (G['fb'], 1)], seconds=seconds, x=np.zeros((seconds * 44100, 2)))
        level = rms(x[-44100:])
        check(level > -20, f'{MODES[mode]}, Feedback 100 %, Density 20 %: {level:.1f} dBFS after {seconds} s')
    x = render('ClownsFX', seconds=5, x=np.zeros((5 * 44100, 2)))
    check(rms(x[44100:]) < -85, f'Feedback 0: {rms(x[44100:]):.1f} dBFS')
    print('-- 22d. Clowns: strings that never stop, on every pad')
    levels = [rms(render('Clowns', [(C['dens'], 0.92)], f'{n}:0.1:0.2:1', seconds=20)[-44100:]) for n in range(48, 64)]
    check(min(levels) > -40, f'Density 92 %: C3 to D#4 all still ring after 20 s ({min(levels):.1f} to {max(levels):.1f} dBFS)')


def host():
    print('-- 22e. The host: latency, rates, block sizes')
    for rate, want in ((44100, 167), (48000, 180), (96000, 360)):
        x = np.zeros((rate // 2, 2))
        x[rate // 10] = 0.5
        y = render('ClownsFX', [(G['dw'], 0)], seconds=0.5, rate=rate, x=x)
        got = int(np.abs(y[:, 0]).argmax()) - rate // 10
        check(abs(got - want) <= 1, f'dry impulse at {rate} Hz arrives {got} samples late (latency {want})')
    a = render('ClownsFX', x=noise(1), extra=['--block', 64])
    for block in (1, 17, 441, 1024):
        b = render('ClownsFX', x=noise(1), extra=['--block', block])
        check(np.array_equal(a, b), f'blocks of {block}: the same as 64')
    b = render('ClownsFX', x=noise(1), extra=['--block', 512, '--announce', 32])
    check(np.array_equal(a, b), 'a host sending more than it announced')


def drums(seconds, bpm=120, stop=None, rate=44100):
    n, beat = int(seconds * rate), 60 / bpm
    x, t, rng = np.zeros(n), np.arange(int(0.35 * rate)) / rate, np.random.default_rng(3)
    kick = 0.8 * np.sin(2 * np.pi * (50 * t + 3 * (1 - np.exp(-t * 30)))) * np.exp(-t * 14)
    snare = 0.5 * (0.7 * rng.uniform(-1, 1, len(t)) + 0.5 * np.sin(2 * np.pi * 190 * t)) * np.exp(-t * 22)
    hat = 0.18 * rng.uniform(-1, 1, len(t)) * np.exp(-t * 70)
    for k in range(int((stop or seconds) / beat * 2)):
        for hit in ([kick] if k % 4 == 0 else [snare] if k % 4 == 2 else []) + [hat]:
            a = int(k * beat / 2 * rate)
            m = min(len(hit), n - a)
            x[a:a + m] += hit[:max(m, 0)]
    return np.repeat(x[:, None], 2, 1)


def additions():
    print('-- 22h. AutoFreeze, the strip, the longer memory')
    S = 44100

    def level(y, a, b):
        return rms(y[int(a * S):int(b * S)])
    x = drums(8)
    plain = render('ClownsFX', seconds=8, x=x, extra=['--tempo', 120])
    off = render('ClownsFX', [(G['auto'], 0), (G['strip'], 0), (STRIP, 1, 1)], seconds=8, x=x, extra=['--tempo', 120])
    check(np.array_equal(plain, off), 'both Off: the strip changes nothing')
    # The loop stops 1.2 beats into bar 2 (2.6 s): what is still there came from the hold.
    for a, name, until in ((1, '4 bars', 7.9), (2, '2 bars', 3.9), (3, '1 bar', 3.9), (4, '1/2', 2.9)):
        for bpm in (90, 120, 174):
            k = 120 / bpm
            y = render('ClownsFX', [(G['auto'], a / 5), (G['dens'], 0.95)], seconds=10 * k, x=drums(10 * k, bpm, stop=(0.6 if a in (1, 2) else 2.6) * k), extra=['--tempo', bpm])
            start = 1.0 if a in (1, 2) else 2.7
            held = min(level(y, t * k, (t + 0.1) * k) for t in np.arange(start, until - 0.1, 0.1))
            check(held > -50, f'AutoFreeze {name} at {bpm} BPM: held until the time is up (quietest 0.1 s {held:.0f} dBFS)')
            if a != 1:
                gone = level(y, (until + 2.3) * k, (until + 3.3) * k)
                check(gone < held - 20, f'   and lets go ({gone:.0f} dBFS)')
    x = drums(8, stop=4)
    for mode in range(5):
        y = render('ClownsFX', [(G['mode'], mode / 5), (G['auto'], 1)], seconds=8, x=x, extra=['--tempo', 120])
        dry = np.roll(x, 167, 0)
        check(level(y - dry, 0.5, 3.4) < -25 and min(level(y, t, t + 0.5) for t in np.arange(5, 8, 0.5)) > -45,
              f'Gaps, {MODES[mode]}: the loop goes straight through, then its last beat hangs ({level(y, 5, 8):.0f} dBFS)')
    # The strip: ten places along it, each must have sound.
    for quality in (0, 2, 4, 5, 6):
        for mode in range(3):
            levels = [level(render('ClownsFX', [(G['strip'], 1), (G['quality'], quality / LONG), (G['mode'], mode / 5), (STRIP, v, 5.1)], seconds=7.5,
                                   x=drums(7.5, stop=5.1)), 6.3, 7.5) for v in np.linspace(0.22, 1, 8)]
            check(min(levels) > -50, f'the strip, {MODES[mode]}, quality {quality}: every place has sound ({min(levels):.0f} to {max(levels):.0f} dBFS)')
    y = render('ClownsFX', [(G['strip'], 1), (STRIP, 0.6, 3), (STRIP, 0.1, 5)], seconds=9, x=drums(9, stop=3.5))
    check(level(y, 4, 5) > -50 and level(y, 7.5, 9) < -80, f'the strip holds, and its first fifth lets go ({level(y, 4, 5):.0f}, then {level(y, 7.5, 9):.0f} dBFS)')
    # The memory emptied while the strip is up: live again until it is touched, never stuck on silence.
    for mode in range(5):
        up = [(G['strip'], 1), (G['mode'], mode / 5), (STRIP, 0.6, 1)]
        wiped = {'a new Quality': (up + [(G['quality'], 1 / LONG, 2)], ()), 'a stop and start': (up, ('--reactivate', 2)), 'up from the start': (up[:2] + [(STRIP, 0.6)], ())}
        got = {k: level(render('ClownsFX', p, seconds=8, x=drums(8), extra=['--tempo', 120, *e]), 4, 8) for k, (p, e) in wiped.items()}
        check(min(got.values()) > -45, f'{MODES[mode]}, the strip up, then ' + ', '.join(f'{k}: {v:.0f}' for k, v in got.items()) + ' dBFS')
        y = render('ClownsFX', up + [(G['quality'], 1 / LONG, 2), (STRIP, 0.8, 4)], seconds=8, x=drums(8, stop=4.5), extra=['--tempo', 120])
        check(level(y, 7, 8) > -60, f'   touched again, it holds ({level(y, 7, 8):.0f} dBFS)')
    # A frozen sound from a project: the strip finds its spots there too, in the short and the long memory, 16 and 8 bits.
    for quality in (0, 1, 2, 4, 6):
        p = [(G['strip'], 1), (G['quality'], quality / LONG), (G['mode'], 0.2)]
        render('ClownsFX', p + [(G['freeze'], 1, 5.1)], seconds=5.3, x=drums(5.3), state=tmp + '/s')
        got = [render('ClownsFX', [(STRIP, v, 0.1)], preset=tmp + '/s', seconds=2.5) for v in np.linspace(0.25, 1, 6)]
        levels = [level(y, 1.2, 2.5) for y in got]
        check(min(levels) > -45 and rms(got[0] - got[3]) > -50, f'the strip on a saved sound, quality {quality}: {min(levels):.0f} to {max(levels):.0f} dBFS')
    a = render('ClownsFX', [(G['mode'], 1), (G['auto'], 1), (G['strip'], 1), (STRIP, 1, 1)], seconds=3, x=noise(3))
    b = render('ClownsFX', [(G['mode'], 1), (STRIP, 1, 1)], seconds=3, x=noise(3))
    check(np.array_equal(a, b), 'Resonestor: neither does anything')
    # How long each quality records: Loop with no feedback, Position 100 %, is a delay of the whole memory.
    x = np.zeros((11 * S, 2))
    x[S:S + 4410] = tone(0.1, hz=440, level=0.5)
    got = []
    for quality, want in enumerate((1.02, 1.86, 4.09, 7.42, 4.1, 4.1, 8.19)):
        y = render('ClownsFX', [(G['quality'], quality / LONG), (G['mode'], 0.4), (G['pos'], 1), (G['size'], 0)], seconds=11, x=x)
        loud = [i for i in range(int(1.4 * S), len(y) - 441, 441) if rms(y[i:i + 441]) > -40]
        got.append(loud[-1] / S - 1.09 if loud else 0)
        check(abs(got[-1] - want) < 0.12, f'quality {quality} records {got[-1]:.2f} s')


def stress():
    print('-- 22f. Extreme knobs, hot input, NaN')
    x = noise(1.2, level=1.0)
    x[:, 1] = np.sign(x[:, 1])
    knobs = ['pos', 'size', 'pitch', 'dens', 'text', 'fb', 'dw', 'spread', 'reverb']
    rng = np.random.default_rng(11)
    bad, total, peak = [], 0, 0
    for plugin, ids in (('Clowns', C), ('ClownsFX', G)):
        for mode in range(6) if plugin == 'ClownsFX' else [5]:
            for quality in range(7 if plugin == 'ClownsFX' else 4):
                corners = [np.zeros(9), np.ones(9)] + [rng.integers(0, 2, 9) for _ in range(6)]
                for corner in corners:
                    p = ([(ids['mode'], mode / 5)] if plugin == 'ClownsFX' else []) + [(ids['quality'], quality / (LONG if plugin == 'ClownsFX' else 3))] + [(ids[k], v) for k, v in zip(knobs, corner)]
                    p += [(ids['freeze'], 1, 0.7), (ids['freeze'], 0, 0.9)]
                    if plugin == 'ClownsFX':
                        p += [(ids['gain'], 1), (ids['auto'], (mode + quality) % 6 / 5), (ids['strip'], quality % 2), (STRIP, 0.9, 0.6), (STRIP, 0, 0.8)]
                    y = render(plugin, p, '24:0.1:0.3:1,108:0.3:0.3:1,60:0.5:0.1:1', seconds=1.2, x=x if plugin == 'ClownsFX' else None)
                    total += 1
                    peak = max(peak, np.abs(np.nan_to_num(y)).max())
                    if not np.isfinite(y).all():
                        bad.append(f'{plugin} {MODES[mode]} q{quality} {corner}')
    check(not bad, f'{total} knob corners, every mode and quality: finite, highest peak {20 * np.log10(peak):+.1f} dBFS' + ''.join('\n        ' + b for b in bad[:5]))
    bad = 0
    for plugin, count in (('Clowns', 52), ('ClownsFX', 56)):   # every row jumping about, every 20 ms
        for seed in range(6):
            r = np.random.default_rng(seed)
            p = [(int(r.integers(0, count)), float(r.choice([0, 1, r.uniform()])), round(t, 3)) for t in np.arange(0.02, 6, 0.004)]
            y = render(plugin, p, ','.join(f'{r.integers(0, 128)}:{t:.2f}:0.2:1' for t in np.arange(0.1, 6, 0.15)), seconds=6,
                       x=noise(6, level=1.0, seed=seed) if plugin == 'ClownsFX' else None)
            bad += not np.isfinite(y).all()
    check(bad == 0, 'all knobs jumping at random for 6 s, 12 runs: finite')
    bad = []
    for rate in (32000, 44100):
        for mode in range(6):
            p = [(G['mode'], mode / 5), (G['fb'], 0.5)]
            x = noise(2, rate=rate)
            clean = rms(render('ClownsFX', p, seconds=2, rate=rate, x=x)[int(1.4 * rate):])
            x[int(0.5 * rate)] = np.nan
            x[int(0.7 * rate)] = np.inf
            y = render('ClownsFX', p, seconds=2, rate=rate, x=x)
            level = rms(y[int(1.4 * rate):])
            if not np.isfinite(y).all() or abs(level - clean) > 6:
                bad.append(f'{MODES[mode]} at {rate} Hz: {level:.1f} dBFS, without them {clean:.1f}')
    check(not bad, 'NaN and inf in the input, 6 modes, 32 and 44.1 kHz: finite, and playing on' + ''.join('\n        ' + b for b in bad))


def page1():
    if not PAGE1:
        print('-- 22g. SKIPPED: no page-1 build')
        return
    print('-- 22g. Page-1 build: Patch')
    a = render('Clowns', [(C['dens'], 0.4)], seconds=3, build=PAGE1, extra=['--tempo', 120])
    b = render('Clowns', [(C['dens'], 0.4), (52, 9 / 9)], seconds=3, build=PAGE1, extra=['--tempo', 120])
    c = render('Clowns', [(C['dens'], 0.4), (JTRIG, 2 / 7), (JTRIG + 1, 1), (JTRIG + 2, 4 / 6), (JTRIG + 3, 8.5 / 34)], seconds=3, extra=['--tempo', 120])
    check(rms(a) < -80 and rms(b) > -50, 'Clk>Trig plays by itself; Unpatched does not')
    check(np.array_equal(b, c), 'and is the same as patching the Trig jack by hand')


for part in (notes_and_pitch, recording, freeze, drones, additions, host, stress, page1):
    part()
subprocess.run(['rm', '-rf', tmp])
print(f'Clowns checks: {failures} failure(s)' if failures else 'Clowns checks: all ok')
sys.exit(1 if failures else 0)
