# Scans every quoted #include in the mapped files and resolves it to a group of the code map.
# Returns {(from_group, to_group): [(file:line, included path), ...]} for edges between groups.
import pathlib, re
ROOT = pathlib.Path(__file__).resolve().parents[3]   # the repo root (web/tools/site_pages/ is three below it)

GROUP_FILES = {
    'PLUG': ['plugins/plugins/pvoice/PVoicePlugin.cpp', 'plugins/plugins/resonator/ResonatorPlugin.cpp',
             'plugins/plugins/beads/BeadsPlugin.cpp', 'plugins/plugins/clowns/ClownsPlugin.cpp'],
    'TAB': ['plugins/plugins/pvoice/PVoiceParams.h', 'plugins/plugins/resonator/ResonatorParams.h',
            'plugins/plugins/pvoice/ExportParams.cpp', 'plugins/plugins/resonator/ExportParams.cpp',
            'plugins/plugins/beads/BeadsParams.h', 'plugins/plugins/beads/ExportParams.cpp',
            'plugins/plugins/clowns/ClownsParams.h', 'plugins/plugins/clowns/ExportParams.cpp'],
    'SHIM': ['plugins/plugins/pvoice/PVoiceEngine.h', 'plugins/plugins/pvoice/PVoiceEngine.cpp',
             'plugins/plugins/resonator/ResonatorEngine.h', 'plugins/plugins/resonator/ResonatorEngine.cpp',
             'web/gen/ResonatorEngine.h', 'web/gen/ResonatorEngine.cpp',
             *('plugins/plugins/beads/' + f for f in ('BeadsEngine.h', 'BeadsEngine.cpp', 'BeadsCore.h', 'BeadsCore.cpp',
                                                      'BeadsUpstream.h', 'DelayGuard.h', 'GateClock.h')),
             *('plugins/plugins/clowns/' + f for f in ('ClownsEngine.h', 'ClownsEngine.cpp', 'ClownsFirmware.h', 'ClownsFirmware.cpp',
                                                       'ClownsHolds.h', 'ClownsRecording.h'))],
    'CFG': ['plugins/plugins/pvoice/PVoiceConfig.h', 'plugins/plugins/resonator/ResonatorConfig.h',
            'plugins/plugins/beads/BeadsConfig.h', 'plugins/plugins/clowns/ClownsConfig.h'],
    'WEB': ['web/src/web_glue.cpp', 'web/src/web_pvoice.cpp', 'web/src/web_beads.cpp', 'web/src/web_clowns.cpp'],
}
for layer, key in [('vst', 'VST'), ('engine', 'ENG'), ('params', 'PAR'), ('dsp', 'DSP')]:
    GROUP_FILES[key] = sorted(str(p.relative_to(ROOT)) for p in (ROOT / 'plugins/core' / layer).iterdir()
                              if p.suffix in ('.h', '.cpp'))

FILE_GROUP = {f: g for g, fs in GROUP_FILES.items() for f in fs}
PLAIN = {'PVoiceEngine.h': 'SHIM', 'PVoiceEngine.cpp': 'SHIM', 'ResonatorEngine.h': 'SHIM', 'ClownsEngine.h': 'SHIM',
         'PVoiceParams.h': 'TAB', 'ResonatorParams.h': 'TAB', 'PVoiceConfig.h': 'CFG', 'ResonatorConfig.h': 'CFG',
         'BeadsEngine.h': 'SHIM', 'BeadsParams.h': 'TAB', 'BeadsConfig.h': 'CFG', 'speex_resampler.h': 'UP'}

def resolve(src, inc):
    top = inc.split('/')[0]
    if top in ('engine', 'vst', 'params', 'dsp') and '/' in inc:
        return {'engine': 'ENG', 'vst': 'VST', 'params': 'PAR', 'dsp': 'DSP'}[top]
    if top in ('pluginterfaces', 'public.sdk', 'base'):
        return 'SDK'
    if top in ('plaits', 'rings', 'clouds', 'stmlib', 'marbles', 'beads'):
        return 'UP'
    if inc in PLAIN:
        return PLAIN[inc]
    if '/' not in inc:                       # same folder
        g = FILE_GROUP.get(str(pathlib.Path(src).parent / inc))
        if g:
            return g
    raise SystemExit(f'incmap: cannot resolve {src}: "{inc}"')

def scan():
    edges = {}
    for f, g in FILE_GROUP.items():
        for n, line in enumerate((ROOT / f).read_text().splitlines(), 1):
            m = re.match(r'\s*#include "([^"]+)"', line)
            if not m:
                continue
            to = resolve(f, m.group(1))
            if to != g:
                edges.setdefault((g, to), []).append((f'{f}:{n}', m.group(1)))
    return edges

if __name__ == '__main__':
    for k, v in sorted(scan().items()):
        print(k, len(v), v[0])
