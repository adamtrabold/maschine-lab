# The baseline (commit 3051426) was captured before the plug-ins got their names Plates, Frings and
# Frings FX and new class IDs (owner, 2026-12-21: "Change names of. plaits to plates, and rings to
# frings", "Frings FX", "Everything, IDs too"), new class IDs and new state tags ("Change it
# too"), and before their knobs were reordered and five of them renamed (owner, 2026-12-22: "Proposed is
# great", spec v1.9). Both bit-identity harnesses compare against it through this map and nothing
# else: names, slugs, case IDs, file names, class IDs, a saved state's tag (its first 4 bytes), and in a
# parameter dump or .show the five knob titles and the order of the lines (from the committed
# tests/param_tables/, so a build with another order still fails). Never an ID, a value, any other byte
# of a state, or a sample.
#
#   renamed.py old              stdin -> stdout: current names -> the baseline's (case IDs,
#                               bundle and file names)
#   renamed.py new              stdin -> stdout: the baseline's names -> the current ones
#   renamed.py text <file>      prints a baseline text file (case list, parameter dump,
#                               moduleinfo.json, a state's .show) with the baseline's names and
#                               class IDs replaced by the current ones, and its knobs' titles and
#                               order by today's
#   renamed.py state <in> <out> copies a baseline .state / .resaved with its tag (bytes 0-3) set
#                               to the current one; every other byte is copied as it is
import json
import os
import re
import sys

# (baseline, current): bundle / host names first, then slugs and case-ID prefixes.
NAMES = [('Plaits', 'Plates'), ('Rings', 'Frings'), ('plaits', 'plates'), ('rings', 'frings')]
# Class IDs as the parameter dump and moduleinfo.json print them (the four FUID words in hex).
CIDS = [('3E9A5C217B4D4F189C02A6E351D7B941', '3764A824E8032515942DABFE84FAF0F9'),   # Plates
        ('5B07D2E9C3414A6EB58F0D7219AE64C4', '4125B49B7D7223113908C08D69BA4291'),   # Frings
        ('A4C81F372E6B4D958F13B7C06D29E5A2', 'E7E29D7A73AFB38F32908553326625A4')]   # Frings FX
# State tags (PluginInfo::stateMagic), the first 4 bytes of every saved state.
TAGS = {b'PVOI': b'PLTS', b'RRES': b'FRNG', b'RRFX': b'FRFX'}

# Knob titles: (baseline bundle, ID) -> (baseline, current).
TITLES = {('Plaits', 4): ('Mode', 'Play Mode'), ('Plaits', 26): ('Pitch', 'Key/Fixed'),
          ('Rings', 21): ('Pitch', 'Key/Fixed'),
          ('RingsFX', 6): ('Input', 'Input Gain'), ('RingsFX', 7): ('Mix', 'Dry/Wet')}
SLUGS = {'Plaits': 'plates', 'Rings': 'frings', 'RingsFX': 'frings-fx'}
KNOB = re.compile(r'^(\s*)(\d+ id=)?(\d+)( .*)$')   # "   4 id=4 title='Mode' ..." or "  4 Mode = Ping (0.0)"


def layout(text, path):
    """A baseline parameter dump or .show with today's knob titles, its knob lines in today's order."""
    m = re.match(r'(Plaits|RingsFX|Rings)-(\w+)\.(txt|show)$', os.path.basename(path))
    if not m:
        return text
    bundle, build = m.group(1), 'page1' if m.group(2) == 'page1' else ''
    table = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'param_tables', build, SLUGS[bundle] + '.json')
    order = {i: n for n, i in enumerate(json.load(open(table, encoding='utf-8'))['displayOrder'])}
    lines = text.splitlines(keepends=True)
    at, knobs = [], []
    for n, line in enumerate(lines):
        k = KNOB.match(line.rstrip('\n'))
        if not k or int(k.group(3)) not in order:
            continue
        i, rest = int(k.group(3)), k.group(4)
        if (bundle, i) in TITLES:
            old, new = TITLES[bundle, i]
            if k.group(2):
                was, now = (" title='%s' short='%s' " % (t, t) for t in (old, new))
            else:
                was, now = ' %s = ' % old, ' %s = ' % new
            if not rest.startswith(was):
                sys.exit('renamed.py: %s: knob %d is not %r' % (path, i, old))
            rest = now + rest[len(was):]
        at.append(n)
        knobs.append((order[i], i, rest, bool(k.group(2))))
    for n, (_, i, rest, dump) in zip(at, sorted(knobs)):
        lines[n] = ('%4d id=%d%s\n' % (at.index(n), i, rest)) if dump else '  %d%s\n' % (i, rest)
    return ''.join(lines)


def swap(text, pairs):
    # whole names only: not inside another word ("strings"), but "RingsFX", "Rings-std" and
    # "rings-fx" are names
    for a, b in pairs:
        text = re.sub(r'(?<![A-Za-z])%s(?![a-z])' % a, b, text)
    return text


if sys.argv[1] == 'old':
    sys.stdout.write(swap(sys.stdin.read(), [(b, a) for a, b in NAMES]))
elif sys.argv[1] == 'new':
    sys.stdout.write(swap(sys.stdin.read(), NAMES))
elif sys.argv[1] == 'text':
    text = open(sys.argv[2], encoding='utf-8').read()
    for a, b in CIDS:
        text = text.replace(a, b)
    sys.stdout.write(swap(layout(text, sys.argv[2]), NAMES))
elif sys.argv[1] == 'state':
    raw = open(sys.argv[2], 'rb').read()
    if raw[:4] not in TAGS:
        sys.exit('renamed.py: %s does not start with a baseline tag (%r)' % (sys.argv[2], raw[:4]))
    open(sys.argv[3], 'wb').write(TAGS[raw[:4]] + raw[4:])
else:
    sys.exit('usage: renamed.py old | new | text <file> | state <in> <out>')
