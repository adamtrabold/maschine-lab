# Throwaway: is 5a's quiet slide typical? Held level at five strip positions, for presses across two bars. python3 strip5a.py <build folder> <output folder>
import sys, os; sys.dont_write_bytecode = True; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, render5 as F
r = []
for p in np.arange(4.05, 8., .25):
    v = [F.rms(F.s(F.render(F.t >= p, np.full(F.n, k))[1], p+.3, p+1.5)) for k in (.2, .4, .6, .8, 1.)]; r.append(v)
    print('press %.2f, reach beyond the last beat %.2f s:' % (p, max(0, 28608/32000-(p-F.line(p)))), [round(q) for q in v])
r = np.array(r); print('median', np.median(r, 0).round(), 'below -35:', (r < -35).sum(0), 'of', len(r))
