# After a let-go, when does the live cloud play new sound? python3 let-go.py <build folder>
# AutoFreeze 1/2: listens for half a beat in every two. Each two beats have their own steady pitch, so old and new can't be mixed up. Knobs as in strip-spots.py.
import sys, os, importlib.util as iu; sys.dont_write_bytecode = True
sp = iu.spec_from_file_location('ss', os.path.dirname(os.path.abspath(__file__))+'/strip-spots.py'); ss = iu.module_from_spec(sp); sp.loader.exec_module(ss)
import numpy as np
SR, N, G = ss.SR, 130560-8, .128; LIVE = .281; F = (300., 420., 590., 820.)
def run(bpm, fixed):
    b = 60/bpm; n = int(24*b*1000); t = np.arange(n)/1000; T = np.arange(n*32)/SR; x = np.zeros(len(T))
    for i in range(12): w = (T >= i*2*b) & (T < (i+1)*2*b); x[w] = .4*np.sin(2*np.pi*F[i % 4]*T[w])
    e = t % (2*b); fz = e >= b/2; lag = np.where(fz, b/2+.02, LIVE)
    if fixed: lag = np.where(fz, np.maximum(G, b/2+.02), np.where(e < G, b/2+.02+e, np.maximum(G, np.minimum(LIVE, e))))
    y = ss.module(x, dict(pos=np.clip((lag*SR-4096)/(N-8192), 0, 1), fz=fz), 0, 255, 'g').mean(1); r = []; first = []
    for i in range(6, 12):
        new, sh = F[i % 4], []
        for a in np.arange(0, b*2-.05, .02):
            q = y[int((i*2*b+a)*SR):][:int(.05*SR)]; p = [abs(np.sum(q*np.hanning(len(q))*np.exp(-2j*np.pi*f*np.arange(len(q))/SR))) for f in F]; sh.append(p[F.index(new)]**2/sum(v*v for v in p))
        k = int((b/2-.05)/.02)+1; r.append(max(sh[:k])); first.append(next((j*.02+.025 for j, v in enumerate(sh) if v > .5), 9))
    return np.median(r), np.median(first)
for bpm in (75, 95, 120, 140, 174): print(f'{bpm} BPM, listens {30/bpm:.2f} s: most the new sound reaches while live, and when it takes over (s): before %.0f %%, %.2f; after %.0f %%, %.2f' % tuple(v*(100 if i % 2 == 0 else 1) for i, v in enumerate(run(bpm, False)+run(bpm, True))))
