# Throwaway: concept 5's three strip ways. python3 render5.py <build folder from build.sh> <output folder>   (only ./stock is used)
# Same beat, chords, module and Mix as render.py. Prints its own measurements.
import sys; sys.dont_write_bytecode = True
import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, subprocess, render as R
B, OUT = R.B, R.OUT; SR = R.SR; rms = R.rms; s = lambda y, a, b: y[int(a*SR):int(b*SR)]
S = 18.; n = int(S*1000); t = np.arange(n)/1000; x = R.band(S, [(0, S)]); GRAIN, AVAIL = 4096, 32704-8192
def line(shut, beat=.5):   # start of the last beat that's at least half recorded
    l = np.floor(shut/beat+1e-9)*beat; return l if shut-l >= beat/2-1e-9 else l-beat
def held(knob, shut):      # file 5: 0 newest, 20 % the start of the last beat (a grain starts 20 ms early), 100 % oldest
    home = np.clip(((shut-line(shut))*32000+640-GRAIN)/AVAIL, 0, 1); return np.interp(knob, [0, .2, 1], [0, home, 1])
def render(fz, knob):
    pos = np.full(n, .2); shut = 0.
    for i in range(n):
        if fz[i] and (i == 0 or not fz[i-1]): shut = t[i]
        if fz[i]: pos[i] = held(knob[i], shut)
    return R.fx(x, S, dict(position=pos, freeze=fz))
def a():   # strip in Mod: first tenth live, then from the Position knob (20 %) to the oldest
    q = [(0, 0), (2.549, 0), (2.55, .12), (4.5, .12), (8.5, 1), (9.5, 1), (10.5, .5), (12.5, .5), (13., 0), (14.299, 0), (14.3, .55), (15.8, .55), (16., 0), (S, 0)]
    st = np.interp(t, *zip(*q)); return st > .1, .2+np.clip((st-.1)/.9, 0, 1)*.8
PRESS = [(2.55, 3.), (4.05, 4.5), (5.55, 6.), (6.8, 7.), (8.05, 12.), (13.05, 13.3), (14.05, 14.3), (15.05, 15.3)]
def b(): return np.any([(t >= p) & (t < q) for p, q in PRESS], 0), np.full(n, .2)
def c():   # cycle and listening time by strip step; the grid counts from the song's start
    fz = np.zeros(n, bool)
    for a0, z, cyc, lis in ((2, 4, 1, .25), (4, 8, 2, .5), (8, 12, 4, .5), (12, 16, 99, 0)):
        w = (t >= a0) & (t < z); fz[w] = (t[w] % cyc) >= lis
    return fz, np.full(n, .2)
def spec(y):
    m = y.mean(1); w = np.abs(np.fft.rfft(m*np.hanning(len(m)), 1 << 15))**2; f = np.fft.rfftfreq(1 << 15, 1/SR); e = 60*2**(np.arange(0, 42)/6)
    v = np.array([10*np.log10(w[(f >= q) & (f < q*2**(1/6))].mean()+1e-9) for q in e]); return v-v.mean()
def match(w, a0, z, shut):   # which 0.128 s of the original, in the last second before the hold, is the held sound most like?
    h = spec(s(w, a0, z)); o = np.arange(shut-.9, shut-.127, .02); return round(float(o[np.argmin([np.abs(spec(s(x, q, q+.128))-h).mean() for q in o])]), 2)
if __name__ == '__main__':
    for nm, f in (('5a', a), ('5b', b), ('5c', c)):
        fz, knob = f(); y, w = render(fz, knob); R.finish(nm, y)
        e = np.flatnonzero(np.diff(fz.astype(int)))+1; ev = [(round(float(t[i]), 3), 'hold' if fz[i] else 'live') for i in e]; print('  ', ev)
        d = np.frombuffer(subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', f'{OUT}/{nm}.mp3', '-f', 'f32le', '-ar', str(SR), '-ac', '2', '-'], capture_output=True).stdout, '<f4').reshape(-1, 2)
        L = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', f'{OUT}/{nm}.mp3', '-af', 'ebur128', '-f', 'null', '-'], capture_output=True, text=True).stderr.rsplit('I:', 1)[1].split()[0]
        print(f'   mp3: {len(d)/SR:.2f} s, {L} LUFS, peak {20*np.log10(np.abs(d).max()):.1f} dBFS, DC {abs(d.mean(0)).max():.4f}, edges {np.abs(d[:10]).max():.4f} {np.abs(d[-10:]).max():.4f}, biggest step near a change %.3f, original alone %.3f' % (max(np.abs(np.diff(s(w, t[i]-.01, t[i]+.03), axis=0)).max() for i in e), np.abs(np.diff(x, axis=0)).max()))
        k = np.repeat(fz, 48); age = np.zeros(n); q = 0
        for i in range(n): q = 0 if i and fz[i] != fz[i-1] else q+1; age[i] = q
        g = np.repeat(age, 48) >= 128; k = k[:len(w)]; g = g[:len(w)]
        print('   cloud alone, a grain after each change: held %.1f dBFS, live %.1f; with the original, held %.1f live %.1f' % (rms(w[k & g]), rms(w[~k & g]), rms(y[k & g]), rms(y[~k & g])))
        for i, j in zip(e, list(e[1:])+[n]):
            p, z = t[i], t[j] if j < n else S
            r = '%s %.2f-%.2f: %.0f dBFS' % ('hold' if fz[i] else 'live', p, z, rms(s(w, p+min(.128, (z-p)/3), z)))
            if fz[i]: r += ', beat wanted at %.2f, most like the original at %.2f' % (line(p), match(w, p+min(.128, (z-p)/3), min(z, p+1.9), p))
            print('    ', r)
        print('   cloud per 0.25 s', [round(rms(s(w, q, q+.25))) for q in np.arange(0, S, .25)])
        if nm == '5c': np.save(B+'/w5c.npy', w)
    # after a let-go, how long until the live cloud matches one that was never held? (third-octave difference, 0.1 s steps)
    _, w0 = render(np.zeros(n, bool), np.full(n, .2))
    for nm, f, gos in (('5a', a, (12.9,)), ('5b', b, (12., 15.3)), ('5c', c, (3., 4., 6., 8., 16.))):
        fz, knob = f(); _, w = render(fz, knob)
        for q in gos: print('  ', nm, 'let go', q, [round(float(np.abs(spec(s(w, q+i*.1, q+i*.1+.1))-spec(s(w0, q+i*.1, q+i*.1+.1))).mean()), 1) for i in range(8)])
