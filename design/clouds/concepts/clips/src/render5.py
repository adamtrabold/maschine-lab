# Throwaway: concept 5's three strip ways. python3 render5.py <build folder from build.sh> <output folder>   (only ./stock is used)
# Same beat, chords, module and Mix as render.py. Prints its own measurements.
import sys; sys.dont_write_bytecode = True
import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, subprocess, render as R
B, OUT = R.B, R.OUT; SR = R.SR; rms = R.rms; s = lambda y, a, b: y[int(a*SR):int(b*SR)]
S, KB = 18., 255                                       # best quality with about 4 s of memory (feasibility.md)
MR, GRAIN = 32000, 4096; N = (KB*512-8 if KB else 32704-8); G = GRAIN/MR; MEM = N/MR; LIVE = G+.2*(32704-2*GRAIN)/MR   # live: the module's own 20 %, 0.28 s back
def setup(secs):
    global S, n, t, x; S = secs; n = int(S*1000); t = np.arange(n)/1000; x = R.band(S, [(0, S)])
setup(S)
def line(shut, beat=.5):   # start of the last beat that's at least half recorded
    l = np.floor(shut/beat+1e-9)*beat; return l if shut-l >= beat/2-1e-9 else l-beat
def sounding(rec, drop=9.):   # rec: what's in the memory. Seconds back of every spot whose grain is within `drop` dB of the loudest: the memory with its quiet parts cut out
    m = np.zeros(int(MEM*SR)); q = rec[-len(m):]; m[len(m)-len(q):] = q; w = np.hanning(int(G*SR)); u = np.arange(G, MEM-G, .005)
    e = np.array([np.sqrt(np.mean((m[len(m)-int(v*SR):][:len(w)]*w)**2)) for v in u]); return u[e >= e.max()*10**(-drop/20)]
def render(fz, strip=None):
    # strip None: the hold sits on the last beat (Position 20 %). Else 0..1 along the strip: newest to oldest, quiet parts skipped.
    lag = np.full(n, LIVE); m = x.mean(1); k = np.repeat(fz, 48); shut = opened = -9.; spot = LIVE; u = None
    for i in range(n):
        if fz[i]:
            if i == 0 or not fz[i-1]:
                shut = t[i]; home = np.clip(shut-line(shut)+.02, G, MEM-G); a = int(shut*SR); u = sounding(m[:a][~k[:a]]) if strip is not None else None
            spot = home if u is None else u[int(round(strip[i]*(len(u)-1)))]; lag[i] = spot
        else:
            if i and fz[i-1]: opened = t[i]
            e = t[i]-opened      # after a let-go the held sound runs on for one grain, then nothing older than the let-go is read
            lag[i] = spot+e if e < G else max(G, min(LIVE, e))
    return R.fx(x, S, dict(position=np.clip((lag*MR-GRAIN)/(N-2*GRAIN), 0, 1), freeze=fz), kb=KB)
def a():   # strip in Mod: first tenth live, then newest to oldest
    q = [(0, 0), (2.549, 0), (2.55, .12), (4.5, .12), (8.5, 1), (9.5, 1), (10.5, .5), (12.5, .5), (13., 0), (14.299, 0), (14.3, .55), (15.8, .55), (16., 0), (S, 0)]
    st = np.interp(t, *zip(*q)); return st > .1, np.clip((st-.1)/.9, 0, 1)
PRESS = [(2.55, 3.), (4.05, 4.5), (5.55, 6.), (6.8, 7.), (8.05, 12.), (13.05, 13.3), (14.05, 14.3), (15.05, 15.3)]
def b(): return np.any([(t >= p) & (t < q) for p, q in PRESS], 0), None
def c():   # cycle and listening time by strip step; the grid counts from the song's start
    fz = np.zeros(n, bool)
    for a0, z, cyc, lis in ((2, 4, 1, .25), (4, 8, 2, .5), (8, 18, 8, .5), (18, 25, 99, 0)):
        w = (t >= a0) & (t < z); fz[w] = (t[w] % cyc) >= lis
    return fz, None
def spec(y):
    m = y.mean(1); w = np.abs(np.fft.rfft(m*np.hanning(len(m)), 1 << 15))**2; f = np.fft.rfftfreq(1 << 15, 1/SR); e = 60*2**(np.arange(0, 42)/6)
    v = np.array([10*np.log10(w[(f >= q) & (f < q*2**(1/6))].mean()+1e-9) for q in e]); return v-v.mean()
def match(w, a0, z, shut):   # which 0.128 s of the original, in the last second before the hold, is the held sound most like?
    h = spec(s(w, a0, z)); o = np.arange(shut-.9, shut-.127, .02); return round(float(o[np.argmin([np.abs(spec(s(x, q, q+.128))-h).mean() for q in o])]), 2)
if __name__ == '__main__':
    for nm, f in (('5a', a), ('5b', b), ('5c', c)):
        setup(27. if nm == '5c' else 18.); fz, knob = f(); y, w = render(fz, knob); R.finish(nm, y)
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
    for nm, f, gos in (('5a', a, (12.9,)), ('5b', b, (12., 15.3)), ('5c', c, (3., 4., 6., 8., 16., 25.))):
        setup(27. if nm == '5c' else 18.); _, w0 = render(np.zeros(n, bool)); fz, knob = f(); _, w = render(fz, knob)
        for q in gos: print('  ', nm, 'let go', q, [round(float(np.abs(spec(s(w, q+i*.1, q+i*.1+.1))-spec(s(w0, q+i*.1, q+i*.1+.1))).mean()), 1) for i in range(8)])
