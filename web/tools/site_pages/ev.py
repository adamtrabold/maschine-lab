# Evidence helper: file:line for an anchor string, checked at generation time.
import pathlib, sys
ROOT = pathlib.Path(__file__).resolve().parents[3]   # the repo root (web/tools/site_pages/ is three below it)
_cache = {}
MISSING = []

def R(path, anchor, nth=1):
    """'path:line' of the nth line containing anchor (exact substring)."""
    p = ROOT / path
    if path not in _cache:
        _cache[path] = p.read_text(errors='replace').splitlines()
    hits = [i + 1 for i, l in enumerate(_cache[path]) if anchor in l]
    if len(hits) < nth:
        MISSING.append((path, anchor))
        return f'{path}:?'
    return f'{path}:{hits[nth - 1]}'

def RR(path, a, b):
    """'path:start-end' from anchor a to anchor b (first hit of b after a)."""
    s = R(path, a)
    if s.endswith('?'):
        return s
    start = int(s.rsplit(':', 1)[1])
    lines = _cache[path]
    for i in range(start - 1, len(lines)):
        if b in lines[i]:
            return f'{path}:{start}-{i + 1}'
    MISSING.append((path, b))
    return f'{path}:{start}-?'
