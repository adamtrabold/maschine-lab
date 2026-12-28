# Checks behind ../concepts/5-fx-combined.md. python3 strip-pad.py <build folder with ./stock from ../concepts/clips/src/build.sh>
# Beat and chords from the clips, 120 BPM, Granular, best quality, wet only, sheet 1's settings. Numbers only; nobody has listened.
import sys, os
B = sys.argv[1]; here = os.path.dirname(os.path.abspath(__file__)); sys.dont_write_bytecode = True
sys.argv = ['', B, B]; sys.path.insert(0, here+'/../concepts/clips/src')
import numpy as np, render as R
SR = 48000; rms = R.rms; s = lambda y, a, b: y[int(a*SR):int(b*SR)]
S = 12.; n = int(S*1000); t = np.arange(n)/1000; x = R.band(S, [(0, S)])
def spec(y):   # third-octave levels, dB
    m = y.mean(1); w = np.abs(np.fft.rfft(m*np.hanning(len(m))))**2; f = np.fft.rfftfreq(len(m), 1/SR); e = 60*2**(np.arange(0, 22)/3)
    return np.array([10*np.log10(w[(f >= a) & (f < a*2**(1/3))].sum()+1e-9) for a in e])
def go(fz, pos=.2): return R.fx(x, S, dict(position=pos, freeze=fz))[1]
print('1. Pad held for d s from 6.5 s: mean third-octave difference from never pressed (dB), per 0.125 s from 6.5; and jump at press/release vs normal')
base = go(np.zeros(n))
for d in (.0625, .125, .25, .5, 1., 2.):
    y = go((t >= 6.5) & (t < 6.5+d)); print('  %.4f' % d, [round(float(np.abs(spec(s(y, a, a+.125))-spec(s(base, a, a+.125))).mean()), 1) for a in np.arange(6.5, 6.5+1.0, .125)],
        'largest step near press %.3f, release %.3f, normal %.3f' % tuple(np.abs(np.diff(q, axis=0)).max() for q in (s(y, 6.49, 6.53), s(y, 6.49+d, 6.53+d), base)))
print('2. Held from 6.5, strip across the held second: level at each spot (Position), dB')
for p in np.arange(0, 1.01, .1): print('  %.1f' % p, round(rms(s(go(t >= 6.5, np.where(t >= 6.5, p, .2)), 7.5, 10))), end='')
sweep = np.where(t < 7, .2, np.clip(.2+(t-7)/2*.8, .2, 1)); y = go(t >= 6.5, sweep); print('\n   slow slide 7-9 s, per 0.25 s', [round(rms(s(y, a, a+.25))) for a in np.arange(6.5, 10, .25)], 'largest step %.3f' % np.abs(np.diff(s(y, 7, 9), axis=0)).max())
print('3. Feedback .25: level 0-4 s into a long hold, per 0.5 s', [round(rms(s(go(t >= 6.5), a, a+.5))) for a in np.arange(6.5, 11, .5)])
GRAIN, AVAIL = 4096, 32704-8192   # at Size 50 %, best quality
def pinned(knob, shut, beat=.5):
    # Position while held: 0 newest, 20 % the start of the last beat with at least half of it recorded (20 ms early), 100 % oldest
    line = np.floor(shut/beat+1e-9)*beat; line = line if shut-line >= beat/2-1e-9 else line-beat
    home = np.clip(((shut-line)*32000+640-GRAIN)/AVAIL, 0, 1); return float(np.interp(knob, [0, .2, 1], [0, home, 1]))
print('4. Press at time a (beats at .0 and .5), level of the hold 0.5-1.5 s later: module 20 %% / 20 %% pinned to the last beat; playing, unheld cloud %.0f' % rms(s(base, 4, 10)))
r = []
for a in np.arange(4.02, 8.01, .125):
    v = [rms(s(go(t >= a, np.where(t >= a, p, .2)), a+.5, a+1.5)) for p in (.2, pinned(.2, a))]; r.append(v); print('  %.2f %.0f / %.0f' % (a, *v), end='')
r = np.array(r); print('\n   quietest %.0f / %.0f, median %.0f / %.0f, loudest %.0f / %.0f' % (*r.min(0), *np.median(r, 0), *r.max(0)))
