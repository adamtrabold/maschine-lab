# Throwaway: python3 measure.py <build folder> <clips folder>, after render.py. Checks the finished mp3s and the separate parts.
import numpy as np, subprocess, sys, json
B, C = sys.argv[1], sys.argv[2]; SR = 48000; sys.argv = ['', B, C]
sys.path.insert(0, C+'/src'); import render as R
rms = R.rms; hz = R.hz; s = lambda y, a, b: y[int(a*SR):int(b*SR)]
def dec(f): return np.frombuffer(subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', f'{C}/{f}.mp3', '-f', 'f32le', '-ar', str(SR), '-ac', '2', '-'], capture_output=True).stdout, '<f4').reshape(-1, 2)
def top(y, a, b, lo=60):
    m = s(y, a, b).mean(1); N = 1 << 19; w = np.abs(np.fft.rfft(m*np.hanning(len(m)), N)); f = np.fft.rfftfreq(N, 1/SR); w[f < lo] = 0; return f[w.argmax()]
def note(y, a, b, m, lo=60): f = top(y, a, b, lo); return '%.0f Hz (%+.0f cents from MIDI %d)' % (f, 1200*np.log2(f/hz(m)), m)
def share(y, a, b, m):
    x = s(y, a, b).mean(1); w = np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; f = np.fft.rfftfreq(len(x), 1/SR); q = (f > hz(m-.5)) & (f < hz(m+.5)); return round(10*np.log10(w[q].sum()/w.sum()+1e-9))
def levels(y, st=.5): return [round(rms(s(y, t, t+st))) for t in np.arange(0, len(y)/SR-st+.01, st)]
for f in ('1-fx-by-hand', '1b-fx-by-hand-first-12-s-louder', '2-fx-by-itself', '3-pick-a-sound', '4-both-at-once'):
    y = dec(f); L = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', f'{C}/{f}.mp3', '-af', 'ebur128', '-f', 'null', '-'], capture_output=True, text=True).stderr.rsplit('I:', 1)[1].split()[0]
    dc = max(abs(y.mean(0))); dw = max(abs(s(y, t, t+.5).mean(0)).max() for t in np.arange(0, len(y)/SR-.5, .5))
    print(f'\n== {f}: {len(y)/SR:.2f} s, {L} LUFS, peak {20*np.log10(np.abs(y).max()):.1f} dBFS, DC {dc:.4f}, worst 0.5 s DC {dw:.4f}, first/last sample {np.abs(y[:20]).max():.4f} {np.abs(y[-20:]).max():.4f}, NaN {np.isnan(y).any()}\n   level per 0.5 s', levels(y))
z = np.load(B+'/parts.npz'); ev = json.load(open(B+'/ev.json'))
print('\n1 cloud alone per 0.5 s', levels(z['w1'])); w = z['w1']
print('  strongest Hz, frozen 5-7 and 7-9:', round(top(w, 5, 7)), round(top(w, 7, 9)), ' alive 15-17, 17-19, 19-21:', [round(top(w, a, a+2)) for a in (15, 17, 19)])
f0 = rms(s(w, 20, 21)); print('  after Feedback down at 21.0, level per 0.1 s re before', [round(rms(s(w, 21+i/10, 21.1+i/10))-f0) for i in range(10)])
w = z['w2']; t = np.arange(len(z['fz']))/1000; ch = np.flatnonzero(np.diff(z['fz'].astype(int)))+1; print('\n2 cloud alone per 0.25 s', levels(w, .25)); print('  freeze changes at', [(round(t[i], 3), int(z['fz'][i])) for i in ch]); g = np.flatnonzero(np.diff(z['gap']))+1; print('  gap changes at', [(round(t[i], 3), int(z['gap'][i])) for i in g])
print('  each hold: level spread, 0.1 s steps from 0.3 s in:', [(a, round(np.ptp([rms(s(w, a+.3+i*.1, a+.4+i*.1)) for i in range(11)]), 1)) for a in (4.5, 6.5, 8.5, 10.5)], ' strongest Hz', [round(top(w, a+.3, a+1.45, 40)) for a in (4.5, 6.5, 8.5, 10.5)])
print('  Gaps holds: strongest Hz', [round(top(w, a, b)) for a, b in ((15, 17.9), (21, 24))], 'dry level 12-14 %.0f, held 15-18 %.0f'%(rms(s(z['x2'], 12, 14)), rms(s(w, 15, 18))))
p, d = z['p'], z['d']; print('\n3 Parasites per 0.25 s', levels(p, .25)); print('  Drone per 0.25 s', levels(d*ev['md'], .25))
for nm, a, b, m, dm in (('A3', .4, 2.0, 57, 57), ('E4', 2.2, 4.2, 64, 64), ('C4', 5.3, 7.1, 60, 60), ('low E2', 7.9, 10.5, 40, 52)):
    q = top(p, a, b, 60); print('  %s: strike %s; share at root %s dB; drone (2nd half) %s'%(nm, note(p, a, b, m), share(p, a, b, m), note(d, (a+b)/2, b, dm)))
_, raw = R.clip3(False); print('  not folded, low E2 asked of the drone:', note(raw, 9.2, 10.5, 40, 40), 'level', round(rms(s(raw, 9.2, 10.5))-rms(s(d, 9.2, 10.5)), 1), 'dB re folded; per 0.5 s Hz', [round(top(raw, a, a+.5, 40)) for a in np.arange(7.8, 10.5, .5)])
for a in (4.3, 7.2, 10.6): f0 = rms(s(d, a-.3, a)); print('  let go at', a, [round(rms(s(d, a+i/10, a+.1+i/10))-f0) for i in range(8)])
S, D = z['s4'], z['d4']*ev['md']; print('\n4 strikes per 0.5 s', levels(S)); print('  drone per 0.25 s', levels(D, .25))
for a, b, m in ((3, 5, 57), (8, 10, 57), (11.8, 13.8, 62), (14, 16, 62), (17.8, 20.8, 57)): print('  drone %s-%s s: %s'%(a, b, note(D, a, b, m)))
print('  drone note share 0.25 s steps from 10.25, A3/D4 dB:', [(share(D, a, a+.25, 57), share(D, a, a+.25, 62)) for a in np.arange(10.25, 12.5, .25)])
up = [(a, m, round(rms(s(S, a, a+.2))-rms(s(D, a, a+.2)), 1)) for a, m in ev['taps'] if a > 3]; print('  each tap, strike minus drone in its first 0.2 s (dB):', up)
f0 = rms(s(D, 20, 21)); print('  after Feedback down at 21.0', [round(rms(s(D, 21+i/10, 21.1+i/10))-f0) for i in range(10)])
for nm, y in (('w1', z['w1']), ('w2', z['w2']), ('p', p), ('d', z['d']), ('s4', S), ('d4', z['d4'])): print('  module output peak', nm, round(20*np.log10(np.abs(y).max()), 1), 'DC %.4f'%abs(y.mean(0)).max())
