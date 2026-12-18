# Renders every case natively (the VST3 plug-ins via vst3render) and in headless Chromium (the
# page's worklet + mi.wasm in an OfflineAudioContext), then compares. Needs the web root served on :8766.
import json, math, os, subprocess, sys
import numpy as np
sys.path.insert(0, '/home/claude/mplus/build/tools'); sys.path.insert(0, os.path.dirname(__file__))
from wavstats import read_wav, write_wav
from cases import CASES
W = '/home/claude/mplus/web'; N = W + '/native'; T = W + '/out/fidelity'; os.makedirs(T, exist_ok=True)
# noise bursts (like plugin_checks.sh) for R-Res FX
rate = 48000; n = int(2.0 * rate); x = np.zeros((n, 2)); rng = np.random.default_rng(1)
for t in (0.1, 0.6, 1.1):
    i = int(t * rate); L = int(0.005 * rate); x[i:i + L, 0] = rng.uniform(-0.5, 0.5, L); x[i:i + L, 1] = x[i:i + L, 0]
write_wav(T + '/in.wav', rate, x)
json.dump([x[:, 0].tolist(), x[:, 1].tolist()], open(T + '/in.json', 'w'))
for i, c in enumerate(CASES):
    c['id'] = 'c%02d' % i
    if c.get('input'): c['inputJson'] = T + '/in.json'
    cmd = [N + '/vst3render', '--rate', str(c['rate']), '--block', '128', '--out', f"{T}/{c['id']}.native.wav", '--seconds', str(c['seconds']),
           '--plugin', f"{N}/{c['plugin']}.vst3"]
    if c['params']: cmd += ['--params', ','.join(f'{k}={v}' for k, v in c['params'].items())]
    if c['notes']: cmd += ['--notes', c['notes']]
    if c.get('input'): cmd += ['--in', T + '/in.wav']
    subprocess.run(cmd, check=True, capture_output=True)
json.dump(CASES, open(T + '/cases.json', 'w'))
r = subprocess.run(['node', W + '/tools/chromium_render.js', T + '/cases.json', T], capture_output=True, text=True)
print(r.stdout.strip().splitlines()[-1], r.stderr[-500:])
rows = []
for c in CASES:
    ra, a = read_wav(f"{T}/{c['id']}.native.wav"); rb, b = read_wav(f"{T}/{c['id']}.web.wav")
    m = min(len(a), len(b)); a = a[:m].astype(np.float64); b = b[:m].astype(np.float64)
    d = np.abs(a - b); peak = np.abs(a).max(); rms = math.sqrt((a ** 2).mean()); erms = math.sqrt(((a - b) ** 2).mean())
    db = lambda v: 20 * math.log10(v) if v > 0 else -math.inf
    rows.append(dict(case=c['name'], rate=c['rate'], peak_native=db(peak), peak_web=db(np.abs(b).max()), max_diff=d.max(),
                     max_diff_re_peak=db(d.max() / peak) if peak else None, err_re_rms=db(erms / rms) if rms else None,
                     identical=100 * float((d == 0).mean())))
json.dump(rows, open(T + '/results.json', 'w'), indent=1)
print('| case | rate | peak native / web dBFS | max abs diff | max diff re peak | error RMS re signal | identical samples |')
print('|---|---|---|---|---|---|---|')
for r in rows:
    f = lambda v: '−∞' if v == -math.inf else '%.1f' % v
    print(f"| {r['case']} | {r['rate']/1000:g} k | {f(r['peak_native'])} / {f(r['peak_web'])} | {r['max_diff']:.2g} | {f(r['max_diff_re_peak'])} dB | {f(r['err_re_rms'])} dB | {r['identical']:.1f} % |")
