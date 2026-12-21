# cmp.py native.wav web.wav -> one JSON line: max |diff|, diff re peak (dB), error RMS re signal RMS (dB), identical samples %
import json, math, os, sys, numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../plugins/tools'))
from wavstats import read_wav
ra, a = read_wav(sys.argv[1]); rb, b = read_wav(sys.argv[2])
n = min(len(a), len(b)); a = a[:n].astype(np.float64); b = b[:n].astype(np.float64)
d = np.abs(a - b); peak = np.abs(a).max(); rms = math.sqrt((a**2).mean()); erms = math.sqrt(((a-b)**2).mean())
db = lambda x: round(20*math.log10(x), 1) if x > 0 else '-inf'
print(json.dumps({'frames': n, 'peak_native_dBFS': db(peak), 'peak_web_dBFS': db(np.abs(b).max()), 'max_diff': float('%.3g' % d.max()),
  'max_diff_re_peak_dB': db(d.max()/peak) if peak else None, 'err_rms_re_signal_dB': db(erms/rms) if rms else None,
  'identical_pct': round(100*float((d == 0).mean()), 2)}))
