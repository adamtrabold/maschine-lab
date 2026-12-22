#!/usr/bin/env python3
"""Stamp a publish copy of site/ so a browser can't mix a new page with old saved files.

Usage: stamp_assets.py <publish folder>     (docs/BUILDING.md section 10; never run it on site/ itself)

GitHub Pages lets browsers keep a file for about 10 minutes. Right after a publish, a phone can hold the
old param-tables.js and get the new index.html, and the knob panel comes up empty. Adding a hash of the
file's content to its address (param-tables.js?v=1a2b3c4d) makes a changed file a new address.
"""
import hashlib
import pathlib
import re
import sys

if len(sys.argv) != 2:
    sys.exit(__doc__)
folder = pathlib.Path(sys.argv[1]).resolve()
if folder == (pathlib.Path(__file__).resolve().parents[2] / 'site'):
    sys.exit('stamp_assets.py: give it the publish copy, not site/ itself')
page = folder / 'index.html'
html = page.read_text(encoding='utf-8')
# each file the page loads by name, and how often it must appear (a changed page must update this)
for name, uses in {'param-tables.js': 2, 'clowns.js': 1, 'engine-worklet.js': 1, 'mi.wasm': 1}.items():
    version = hashlib.sha256((folder / name).read_bytes()).hexdigest()[:8]
    html, n = re.subn(r'''((?:src=|fetch\(|addModule\()["'])''' + re.escape(name) + r'''(?=["'])''',
                      lambda m: f'{m.group(1)}{name}?v={version}', html)
    if n != uses:
        sys.exit(f'stamp_assets.py: {name} is loaded {n} times in index.html, expected {uses}; nothing written')
    print(f'{name}?v={version}')
page.write_text(html, encoding='utf-8')
