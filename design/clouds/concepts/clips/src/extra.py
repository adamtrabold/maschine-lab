# Throwaway: follow-up checks on numbers that didn't match the concept files. python3 extra.py <build folder> <clips folder>
import numpy as np, sys
B, C = sys.argv[1], sys.argv[2]; sys.path.insert(0, C+'/src'); import render as R
SR = 48000; rms = R.rms; hz = R.hz; s = lambda y, a, b: y[int(a*SR):int(b*SR)]
def spec(y, a, b): m = s(y, a, b).mean(1); N = 1 << 19; return np.fft.rfftfreq(N, 1/SR), np.abs(np.fft.rfft(m*np.hanning(len(m)), N))
def at(y, a, b, m): f, w = spec(y, a, b); q = (f > hz(m-.4)) & (f < hz(m+.4)); return round(20*np.log10(w[q].max()/w.max()+1e-9))
def lv(y, a, b, st=.5): return [round(rms(s(y, t, t+st))) for t in np.arange(a, b-1e-9, st)]
y1, i1 = R.clip1(); w = i1['wet']; raw = np.fromfile(B+'/o.s16', '<i2'); print('1 samples at 16-bit full scale: %.2f %%, first at %.1f s' % (100*np.mean(np.abs(raw) >= 32760), (np.flatnonzero(np.abs(raw) >= 32760)[:1]/64000).tolist()[0] if (np.abs(raw) >= 32760).any() else -1))
print('  output: beat 0-4 s %.1f, frozen %.1f, Feedback up and playing 13-14 %.1f, alone 15-21 %.1f' % tuple(rms(s(y1, a, b)) for a, b in ((0, 4), (5, 9), (13, 14), (15, 21))))
for d in (.2, .35, .5, .65, .8): y, i = R.clip1(d); print('  Density %.2f, cloud alone 14-21 s:' % d, lv(i['wet'], 14, 21, 1))
y2, i2 = R.clip2(); w = i2['wet']; x = i2['dry']
print('2 chords change C (E4) to G (D4) at 6.0. E4 / D4 / C4 / B3 re loudest, 6.02-6.48 "live" beat: cloud', [at(w, 6.02, 6.48, m) for m in (64, 62, 60, 59)], 'original', [at(x, 6.02, 6.48, m) for m in (64, 62, 60, 59)], '; hold 6.7-7.9 cloud', [at(w, 6.7, 7.9, m) for m in (64, 62, 60, 59)])
for a in (4, 6, 8, 10): print('  bar at', a, 'cloud per 0.1 s', lv(w, a, a+2, .1), 'beats 3-4 spread %.1f dB' % np.ptp([rms(s(w, a+1+i*.1, a+1.1+i*.1)) for i in range(10)]))
print('3 low notes, not folded, feedback .9 density .2, seeded 0.5 s: strongest Hz / level at 2-4, 8-10, 18-20, 28-30 s')
for m in (36, 38, 40, 43, 45, 48, 52):
    d = R.drone(30., [(0., m)], [], False); r = []
    for a in (2, 8, 18, 28):
        f, q = spec(d, a, a+2); q[f < 25] = 0; p = f[q.argmax()]; r.append('%.0f (%+.0f c) %.0f dB' % (p, 1200*np.log2(p/hz(m)), rms(s(d, a, a+2))))
    print('  MIDI', m, '%.0f Hz:' % hz(m), r)
