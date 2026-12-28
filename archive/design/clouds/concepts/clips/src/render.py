# Throwaway: renders the four concept clips. python3 render.py <build folder from build.sh> <output folder>
# Input is synthesized here at 48 kHz. The modules run at 32 kHz; Mix happens outside them, on the 48 kHz original.
import numpy as np, subprocess, sys, json, os
from scipy.signal import resample_poly, butter, sosfilt, lfilter
B, OUT = sys.argv[1], sys.argv[2]; SR, MR = 48000, 32000
hz = lambda n: 440*2**((n-69)/12)
rms = lambda x: 20*np.log10(max(np.sqrt(np.mean(np.square(x))), 1e-7))
KEYS = ['position','size','pitch','density','texture','dry_wet','spread','feedback','reverb','freeze','trigger','gate']

def module(prog, mode, ctl, inp48, secs, kb=0):   # kb: memory per stereo side; 0 = the module's own
    n = int(secs*1000); k = np.zeros((n, 12), np.float32)
    for i, q in enumerate(KEYS): k[:, i] = ctl.get(q, 0)
    x = np.zeros((n*32, 2)) if inp48 is None else resample_poly(inp48, 2, 3, axis=0)[:n*32]
    assert np.abs(x).max() < 1, 'input clips'
    k.tofile(f'{B}/k.f32'); np.round(x*32767).astype('<i2').tofile(f'{B}/i.s16')
    subprocess.run([f'{B}/{prog}', str(mode), f'{B}/k.f32', f'{B}/i.s16', f'{B}/o.s16', '0', str(kb)], check=True)
    y = np.fromfile(f'{B}/o.s16', '<i2').reshape(-1, 2)/32768
    return resample_poly(y, 3, 2, axis=0)

# ---------- made-up beat and chords, 120 BPM ----------
def band(secs, playing):
    n = int(secs*SR); beat, ch = np.zeros((n, 2)), np.zeros((n, 2)); rng = np.random.default_rng(7)
    def add(buf, t, y, pan=0.):
        if not any(a <= t < b for a, b in playing): return
        s = int(t*SR); y = y[:n-s]; buf[s:s+len(y), 0] += y*(1-max(pan, 0)); buf[s:s+len(y), 1] += y*(1+min(pan, 0))
    T = lambda d: np.arange(int(d*SR))/SR
    hp = butter(4, 7000, 'high', fs=SR, output='sos'); bp = butter(2, [900, 6000], 'band', fs=SR, output='sos')
    def kick():
        t = T(.32); f = 50+130*np.exp(-t*38); return .8*np.exp(-t*11)*np.sin(2*np.pi*np.cumsum(f)/SR)*np.minimum(1, (t[-1]-t)/.02)
    def snare():
        t = T(.25); return .5*np.exp(-t*20)*(.5*np.sin(2*np.pi*185*t)+sosfilt(bp, rng.standard_normal(len(t)))*.7)*np.minimum(1, (t[-1]-t)/.02)
    def hat(a, d):
        t = T(.12); return a*np.exp(-t*d)*sosfilt(hp, rng.standard_normal(len(t)))*np.minimum(1, (t[-1]-t)/.02)
    chords = [(57, 60, 64, 67), (53, 57, 60, 64), (55, 60, 64, 67), (55, 59, 62, 67)]   # Am7 Fmaj7 C G
    def stab(notes, d):
        t = T(d); y = np.zeros((len(t), 2))
        for i, m in enumerate(notes):
            for side, det in ((0, .9985), (1, 1.0015)):
                for h in range(1, 13): y[:, side] += np.sin(2*np.pi*hz(m)*det*h*t+i+h)/h*np.exp(-t*(3.5+1.3*h))
        return .075*y*np.minimum(1, t/.004)[:, None]*np.minimum(1, (t[-1]-t)/.03)[:, None]
    for bar in range(int(np.ceil(secs/2))):
        o = bar*2.
        for b in (0, 1.25, 2): add(beat, o+b*.5 if b != 1.25 else o+.75, kick())
        for b in (1, 3): add(beat, o+b*.5, snare())
        for e in range(8): add(beat, o+e*.25, hat(.16 if e % 2 else .1, 45 if e != 7 else 22), .3)
        for b, d in ((0, .9), (1.5, .4), (3, .45)):
            t0 = o+b*.5
            if any(a <= t0 < z for a, z in playing):
                y = stab(chords[bar % 4], d); s = int(t0*SR); y = y[:n-s]; ch[s:s+len(y)] += y
    return .62*(beat+ch)

def fx(x, secs, ctl, wetgain=None, mix=.6, kb=0):
    base = dict(position=.2, size=.5, pitch=0, density=.8, texture=.6, dry_wet=1, spread=.5, feedback=.25, reverb=0)
    w = module('stock', 0, {**base, **ctl}, x, secs, kb); m = min(len(w), len(x)); w = w[:m]
    if wetgain is not None: w = w*np.interp(np.arange(m)/SR, np.arange(len(wetgain))/1000, wetgain)[:, None]
    return np.cos(mix*np.pi/2)*x[:m]+np.sin(mix*np.pi/2)*w, w
def smooth(g, a, r):   # g per 1 ms block; attack, release in ms
    y = np.zeros(len(g)); s = 0.
    for i, q in enumerate(g): s += np.clip(q-s, -1/r, 1/a); y[i] = s
    return y

def clip1(density=.8):
    S = 22.2; n = int(S*1000); t = np.arange(n)/1000
    x = band(S, [(0, 14)])
    fb = np.interp(t, [0, 10, 13, 21, 21.15], [.25, .25, .95, .95, 0])
    y, w = fx(x, S, dict(density=density, freeze=(t >= 4.35) & (t < 9), feedback=fb)); return y, dict(wet=w, dry=x)

def gaps(x, n):
    # shut: the door closes the moment the input goes quiet and opens again with the next sound, so no silence is ever recorded
    # held: 1 once the quiet has lasted one beat (0.5 s), which is when the cloud is heard; 0 as soon as sound is back
    p = np.abs(x).max(1)[:n*48].reshape(n, 48).max(1); loud = e = 0.; quiet = 0; shut = np.zeros(n, bool); held = np.zeros(n)
    for i, v in enumerate(p):
        e = max(v, e*np.exp(-1/20)); loud = max(e, loud*np.exp(-1/3000)); quiet = quiet+1 if e < .06*loud else 0
        shut[i] = quiet > 0 or loud == 0; held[i] = quiet >= 500
    return shut, held
def clip2(knob=0.):
    # knob = Position. While AutoFreeze runs it goes across the caught beat: 0 its first instant, 1 its end.
    S = 24.5; n = int(S*1000); t = np.arange(n)/1000; BEAT = .5; GRAIN, AVAIL = 4096, 32704-8192   # grain at Size 50 %, room left in the memory
    x = band(S, [(0, 14), (18, 20)]); shut, g = gaps(x, n); timed = (t >= 4) & (t < 12); gp = t >= 12; e = t % 2
    fz = np.where(timed, e >= BEAT, np.where(gp, shut, False))
    back = lambda caught: ((1-knob)*caught*MR+640-GRAIN)/AVAIL            # start a grain 20 ms before a point `caught` s back
    # listening: the last wash carries on for one grain (0.128 s), then the cloud goes live at the module's own 20 %
    listen = np.where(e < .128, back(BEAT)+e*MR/AVAIL, .2)
    rec = np.concatenate([[0], np.cumsum(~fz)[:-1]])/1000                 # recorded time only: the door's shut time doesn't count
    line = np.zeros(n); cur = 0.                                          # recorded time at the beat line before the last sound
    for i in range(n):
        if i % 500 == 0 and not shut[i:i+500].all(): cur = rec[i]
        line[i] = cur
    pos = np.where(timed, np.where(fz, back(BEAT), listen), np.where(gp, back(rec-line), knob))
    y, w = fx(x, S, dict(position=np.clip(pos, 0, 1), freeze=fz), smooth(np.where(gp, g, 1.), 60, 15))
    return y, dict(wet=w, dry=x, gap=g, freeze=fz)

# ---------- the instrument ----------
def reson(S, strikes, freeze=0):   # strikes: (time, midi note)
    n = int(S*1000); t = np.arange(n)/1000; pit = np.zeros(n); tr = np.zeros(n)
    for a, m in strikes: pit[t >= a] = m-60; tr[(t >= a) & (t < a+.06)] = 1
    return module('para', 5, dict(position=.5, size=.43, pitch=pit, density=.85, texture=.45, dry_wet=0, spread=.75, feedback=0, reverb=.2, trigger=tr, gate=tr), None, S)
fold = lambda m: m if m >= 45 else fold(m+12)     # "pads below A2 play the drone an octave or more up"
def drone(S, plants, offs, folded=True):   # plants: (time, note); offs: times Feedback goes to 0. A living drone is let go for the 0.5 s of the new seed.
    n = int(S*1000); t = np.arange(n)/1000; fb = np.full(n, .9); T = np.arange(int(S*SR))/SR; x = np.zeros(len(T))
    ev = sorted([(a, 'on', m) for a, m in plants]+[(a, 'off', 0) for a in offs]); alive = False
    for a, k, m in ev:
        if k == 'off': fb[t >= a] = 0; alive = False; continue
        fb[t >= a] = .9
        if alive: fb[(t >= a) & (t < a+.5)] = 0
        u = T-a; x += .5*np.clip(np.minimum(u/.01, (.5-u)/.01), 0, 1)*np.sin(2*np.pi*hz(fold(m) if folded else m)*u); alive = True
    return module('stock', 0, dict(position=.3, size=.5, density=.2, texture=.5, dry_wet=1, spread=.5, feedback=fb, reverb=.2), np.stack([x, x], 1), S)

def clip3(folded=True):
    P = [(.3, 57, 2.3), (2.1, 64, 4.3), (5.2, 60, 7.2), (7.8, 40, 10.6)]   # pad down, note, pad up: A3, E4 before A3 is let go, C4, low E2
    H = 11.4; p = reson(H, [(a, m) for a, m, _ in P]); d = drone(H, [(a, m) for a, m, _ in P], [4.3, 7.2, 10.6], folded)
    return p, d

def clip4():
    S = 23.5; b = .25
    hold = [(1.0, 57), (10.0, 62), (16.0, 57)]                             # struck at once; plants after half a second
    taps = [(.3, 57)]+[(4+i*b, m) for i, m in ((0, 64), (2, 69), (3, 64), (5, 62), (6, 64), (8, 57), (11, 64), (12, 69), (14, 64), (16, 62), (18, 64), (20, 57), (22, 64), (23, 64))]
    taps += [(12+i*b, m) for i, m in ((0, 57), (2, 64), (4, 69), (6, 64), (8, 57), (11, 64), (13, 57))]+[(18+i*b, m) for i, m in ((0, 64), (2, 69), (4, 64), (6, 57))]
    s = reson(S, sorted(taps+hold)); d = drone(S, [(a+.5, m) for a, m in hold], [21.])
    return s, d, sorted(taps), hold

# clip 1's first 12 s again, brought up to the others' loudness: in the full clip the living cloud is far louder than the beat
def finish(name, y, lufs=-18.2):
    n = len(y); f = int(.03*SR); y = y.copy(); y[:f//6] *= np.linspace(0, 1, f//6)[:, None]; e = int(.4*SR); y[-e:] *= np.linspace(1, 0, e)[:, None]**2
    y.astype('<f4').tofile(f'{B}/m.f32'); src = ['-f', 'f32le', '-ar', str(SR), '-ac', '2', '-i', f'{B}/m.f32']
    r = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', *src, '-af', 'ebur128', '-f', 'null', '-'], capture_output=True, text=True).stderr
    L = float(r.rsplit('I:', 1)[1].split()[0]); g = 10**((lufs-L)/20); pk = 20*np.log10(np.abs(y*g).max())
    (y*g).astype('<f4').tofile(f'{B}/m.f32')
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', *src, '-b:a', '192k', f'{OUT}/{name}.mp3'], check=True)
    print(f'{name}: {n/SR:.1f} s, gain {20*np.log10(g):+.1f} dB to {lufs} LUFS, peak before mp3 {pk:.1f} dBFS'); return y*g

if __name__ == '__main__':
    lv = lambda y, a, b, st: [round(rms(y[int(q*SR):int((q+st)*SR)])) for q in np.arange(a, b-1e-9, st)]
    y1, i1 = clip1(); y2, i2 = clip2(); p, d = clip3(); s4, d4, taps, hold = clip4()
    # level match: a strike's first second against the drone once it's grown, both alone
    gp3 = rms(np.concatenate([p[int(a*SR):int((a+1)*SR)] for a in (.3, 2.1, 5.2, 7.8)])); gd3 = rms(np.concatenate([d[int(a*SR):int((a+1)*SR)] for a in (1.1, 3.2, 6.1, 9.)]))
    md = 10**((gp3-gd3)/20); print('strike 1st second %.1f dBFS, grown drone %.1f, drone turned by %.1f dB' % (gp3, gd3, gp3-gd3))
    np.savez(f'{B}/parts.npz', w1=i1['wet'], x1=i1['dry'], w2=i2['wet'], x2=i2['dry'], gap=i2['gap'], fz=i2['freeze'], p=p, d=d, s4=s4, d4=d4)
    fade = int(.15*SR); a, b = p.copy(), d*md; a[-fade:] *= np.linspace(1, 0, fade)[:, None]
    y3 = np.concatenate([a, b]); y4 = s4+d4*md                              # Drone>Para 50 %: both at full, level-matched
    for nm, y in (('1-fx-by-hand', y1), ('1b-fx-by-hand-first-12-s-louder', y1[:12*SR]), ('2-fx-by-itself', y2), ('3-pick-a-sound', y3), ('4-both-at-once', y4)): finish(nm, y)
    json.dump(dict(taps=taps, hold=hold, md=md), open(f'{B}/ev.json', 'w'))
