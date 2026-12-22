# Can concept 5's strip (way A) always find sound? python3 strip-spots.py <build folder from ../concepts/clips/src/build.sh>
# Five made-up patterns, five tempos, four press moments each, four ways to lay the memory along the strip, three memories.
# SIZE=0.25 or 0.75 in the environment repeats it at another Size, for way 'skip' only.
# Real module (Granular, sheet 1's knobs, wet only). At each of 10 strip positions: level of the held cloud, against the live cloud in the bar before.
import numpy as np, subprocess, sys, os, concurrent.futures as cf
B = sys.argv[1]; SR = 32000; hz = lambda n: 440*2**((n-69)/12); SIZE = float(os.environ.get('SIZE', .5)); G = {.25: 2048, .5: 4096, .75: 8192}[SIZE]   # grain length at that Size, samples
rms = lambda x: 20*np.log10(max(np.sqrt(np.mean(np.square(x))), 1e-6))
def pattern(kind, bpm, secs):   # 32 kHz mono
    n = int(secs*SR); y = np.zeros(n+SR*3); b = 60/bpm; rng = np.random.default_rng(3); T = lambda d: np.arange(int(d*SR))/SR
    def add(t, v): i = int(t*SR); y[i:i+len(v)] += v if i < n else 0
    kick = lambda: .8*np.exp(-T(.3)*11)*np.sin(2*np.pi*np.cumsum(50+130*np.exp(-T(.3)*38))/SR)
    snare = lambda: .5*np.exp(-T(.25)*20)*(.5*np.sin(2*np.pi*185*T(.25))+.5*rng.standard_normal(len(T(.25))))
    hat = lambda: .1*np.exp(-T(.1)*45)*np.diff(rng.standard_normal(len(T(.1))+1))
    def note(m, d, a=.35): t = T(d); return a*np.exp(-t*4)*sum(np.sin(2*np.pi*hz(m)*h*t)/h**1.3 for h in range(1, 9))*np.minimum(1, (d-t)/.02)
    for bar in range(int(secs/b/4)+1):
        o = bar*4*b
        if kind in ('beat', 'sparse', 'floor'):
            for k in ((0, 1.5, 2) if kind == 'beat' else (0,) if kind == 'sparse' else (0, 1, 2, 3)): add(o+k*b, kick())
            for k in ((1, 3) if kind == 'beat' else (2,) if kind == 'sparse' else ()): add(o+k*b, snare())
            if kind != 'sparse':
                for k in (np.arange(0, 4, .5) if kind == 'beat' else np.arange(.5, 4, 1)): add(o+k*b, hat())
        if kind == 'line':
            for k, m, d in ((0, 57, .4), (.75, 60, .3), (1.5, 64, .5), (3, 62, .3)): add(o+k*b, note(m+(bar % 2)*3, d*b))
        if kind == 'pad':
            t = T(4*b); add(o, .12*sum(np.sin(2*np.pi*hz(m+(bar % 2)*5)*t+m) for m in (48, 55, 60, 64))*np.minimum(1, np.minimum(t, 4*b-t)/.1))
    y = y[:n]; return .7*y/np.abs(y).max()
def module(x, ctl, q, kb, tag):
    n = len(x)//32; k = np.zeros((n, 12), np.float32); base = (ctl['pos'], SIZE, 0, .8, .6, 1, .5, .25, 0, ctl['fz'], 0, 0)
    for i, v in enumerate(base): k[:, i] = v
    k.tofile(f'{B}/k{tag}'); np.round(np.repeat(x[:n*32, None], 2, 1)*32000).astype('<i2').tofile(f'{B}/i{tag}')
    subprocess.run([f'{B}/stock', '0', f'{B}/k{tag}', f'{B}/i{tag}', f'{B}/o{tag}', str(q), str(kb)], check=True); return np.fromfile(f'{B}/o{tag}', '<i2').reshape(-1, 2)/32768
def spots(way, x, shut, mem, rate, bpm, s, drop=9.):
    """seconds back from the shut door where a grain starts, for strip position s in 0..1. Works from the input alone, as our code would"""
    g = G/rate; b = 60/bpm; l = np.floor(shut/b+1e-9)*b; l = l if shut-l >= b/2-1e-9 else l-b; home = min(mem-g, shut-l+.02)
    if way == 'old': return home+s*(mem-g-home)
    if way == 'even': return g+s*(mem-2*g)
    u = np.arange(g, mem-g+1e-9, .005); a = int(shut*SR); w = np.hanning(int(g*SR))
    e = np.array([np.sqrt(np.mean((x[max(0, a-int(v*SR)):max(0, a-int(v*SR))+len(w)]*w)**2)) for v in u])
    if way == 'skip':  # the memory with its quiet parts cut out
        k = u[e >= e.max()*10**(-drop/20)]; return k[int(round(s*(len(k)-1)))]
    if way == 'hits':  # equal steps, one per hit, newest first
        lv = np.sqrt(np.convolve(x[:a]**2, np.ones(160)/160)[:a][::160]+1e-12); r = np.maximum(lv[2:]-lv[:-2], 0); on = []
        for i in range(1, len(r)-1):
            t = i*.005
            if r[i] >= r[i-1] and r[i] > r[i+1] and r[i] > .15*r[-int(4/.005):].max() and t > shut-mem+g and t < shut-g*.5 and (not on or t-on[-1] > .08): on.append(t)
        h = [min(mem-g, max(g, shut-t+.02)) for t in on[::-1]] or list(np.linspace(g, mem-g, 8)); return h[min(len(h)-1, int(s*len(h)))]
MEMS = {'1 s, best': (0, 0, 32704-8, 32000), '4 s, best': (0, 255, 130560-8, 32000), '8 s, lo-fi': (2, 128, 131072-8, 16000)}
POS = np.linspace(0, 1, 10); HOLD = .7; WAYS = ('old', 'even', 'skip', 'hits') if SIZE == .5 else ('skip',)
def case(a):
    way, memn, kind, bpm, j = a; q, kb, N, rate = MEMS[memn]; mem = N/rate; fill = np.ceil((mem+1)/(240/bpm))*240/bpm
    shut = fill+(.31+j*1.27)*60/bpm; S = shut+HOLD*len(POS)+.1; x = pattern(kind, bpm, S); n = int(S*1000); t = np.arange(n)/1000; pos = np.full(n, .2)
    lag = [spots(way, x, shut, mem, rate, bpm, s) for s in POS]
    for i, v in enumerate(lag): pos[t >= shut+i*HOLD] = np.clip((v*rate-G)/(N-2*G), 0, 1)
    y = module(x, dict(pos=pos, fz=t >= shut), q, kb, f'{os.getpid()}'); c = lambda p, z: y[int(p*SR):int(z*SR)]
    live = rms(c(shut-240/bpm, shut)); return (way, memn, kind, bpm), [rms(c(shut+i*HOLD+.3, shut+(i+1)*HOLD))-live for i in range(len(POS))], len(set(np.round(lag, 2)))
if __name__ == '__main__':
    kinds = ('beat', 'sparse', 'floor', 'line', 'pad'); jobs = [(w, m, k, b, j) for w in WAYS for m in MEMS for k in kinds for b in (75, 95, 120, 140, 174) for j in range(4)]
    with cf.ProcessPoolExecutor(2) as ex: res = list(ex.map(case, jobs, chunksize=8))
    print('held cloud against the live cloud, dB. "lost" = more than 15 dB down'); print(f'{"":26}median  worst tenth  quietest  lost  different spots of 10')
    def row(nm, r): v = np.array([q for _, q, _ in r]).ravel(); print(f'{nm:26}{np.median(v):6.0f}{np.percentile(v, 10):10.0f}{v.min():11.0f}{100*np.mean(v < -15):7.0f} %{np.median([d for *_, d in r]):8.0f}')
    for w in WAYS:
        for m in MEMS: row(f'{w:5} {m}', [r for r in res if r[0][:2] == (w, m)])
    if SIZE != .5: sys.exit()
    for w in ('old', 'skip', 'hits'):
        for m in MEMS:
            for k in kinds: row(f'  {w} {m} {k}', [r for r in res if r[0][:3] == (w, m, k)])
    for w in ('old', 'skip', 'hits'):
        for b in (75, 95, 120, 140, 174): row(f'  {w} all {b} BPM', [r for r in res if r[0][0] == w and r[0][3] == b])
