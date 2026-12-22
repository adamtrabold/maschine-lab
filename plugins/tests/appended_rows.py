# SPDX-License-Identifier: MIT
#
# Used by bitidentity_refactor.sh when a file differs from the baseline: is the only difference
# parameter rows appended after the baseline's (new IDs, never moved ones), each at its default?
# That is how a spec change adds a knob (plugins/STRUCTURE.md, "What never changes"): an old
# project must load with the new knobs at their defaults and sound as before, except the renders
# tests/bitidentity_expected.txt lists with a reason (RENDER_LINE_MAY_DIFFER).
#
#   appended_rows.py table <baseline dump> <new dump>
#   appended_rows.py show  <baseline .show> <new .show> <new dump>
#                          (RENDER_LINE_MAY_DIFFER=1: ignore the render's "x.wav: 1.50 s, peak" line,
#                          for a state whose render is listed in bitidentity_expected.txt)
#   appended_rows.py state <baseline .state> <new .state> <new dump>
#
# Exit 0 and one line "appended: id=default ..." if so; exit 1 with the reason if not. Strict:
# every baseline row (or line, or saved entry) must be there byte for byte and in the same order;
# the new IDs must all be above the baseline's highest table ID and below the MIDI controller IDs
# (65536); a saved or shown new row must hold the default of the new build's own table.
import os, re, struct, sys

MIDI_FIRST = 65536
ROW = re.compile(r'^\s*\d+ id=(\d+) (.*)$')


def dump_rows(path):
    """id -> the line's text after the id, in file order; plus the other lines."""
    rows, other = [], []
    for line in open(path, encoding='utf-8', errors='replace').read().splitlines():
        m = ROW.match(line)
        if m:
            rows.append((int(m.group(1)), m.group(2)))
        elif not line.startswith('  parameters '):
            other.append(line)
    return rows, other


def defaults(path):
    out = {}
    for i, rest in dump_rows(path)[0]:
        m = re.search(r' default=([-0-9.e]+) ', rest)
        out[i] = float(m.group(1))
    return out


def check_new(base_ids, new_ids):
    table = [i for i in base_ids if i < MIDI_FIRST]
    top = max(table) if table else -1
    extra = [i for i in new_ids if i not in set(base_ids)]
    if not extra:
        return None, 'no appended rows: a real difference'
    bad = [i for i in extra if not top < i < MIDI_FIRST]
    if bad:
        return None, 'new IDs not appended after %d: %s' % (top, bad)
    return extra, None


def fail(msg):
    print('not only appended rows: ' + msg)
    sys.exit(1)


def table(base, new):
    b, bo = dump_rows(base)
    n, no = dump_rows(new)
    if bo != no:
        fail('a line other than a parameter row differs')
    extra, err = check_new([i for i, _ in b], [i for i, _ in n])
    if err:
        fail(err)
    if [r for r in n if r[0] not in extra] != b:
        fail('a baseline row changed or moved')
    cnt = lambda p: [l for l in open(p).read().splitlines() if l.startswith('  parameters ')]
    want = ['  parameters %d (index = knob order)' % (int(re.search(r'\d+', l).group()) + len(extra)) for l in cnt(base)]
    if cnt(new) != want:
        fail('parameter count is not the baseline count plus the appended rows')
    return extra, defaults(new)


SHOW = re.compile(r'^\s*(\d+) .*\(([-0-9.]+)\)$')


def show(base, new, dump):
    d = defaults(dump)
    b = open(base).read().splitlines()
    n = open(new).read().splitlines()
    if os.environ.get('RENDER_LINE_MAY_DIFFER'):   # a render listed in bitidentity_expected.txt
        stat = re.compile(r'^\S+\.wav: [0-9.]+ s, peak ')
        b = [l for l in b if not stat.match(l)]
        n = [l for l in n if not stat.match(l)]
    ids = lambda lines: [int(m.group(1)) for m in map(SHOW.match, lines) if m]
    extra, err = check_new(ids(b), ids(n))
    if err:
        fail(err)
    kept = []
    for line in n:
        m = SHOW.match(line)
        if m and int(m.group(1)) in extra:
            if abs(float(m.group(2)) - d[int(m.group(1))]) > 5e-7:   # shown with 6 decimals
                fail('appended row %s shows %s, not its default %r' % (m.group(1), m.group(2), d[int(m.group(1))]))
            continue
        kept.append(line)
    if kept != b:
        fail('a baseline line changed or moved')
    return extra, d


def read_state(path):
    raw = open(path, 'rb').read()
    magic, ver, count = raw[:4], *struct.unpack('<II', raw[4:12])
    entries = [struct.unpack('<Id', raw[12 + 12 * k:24 + 12 * k]) for k in range(count)]
    if len(raw) != 12 + 12 * count:
        fail('%s: trailing bytes' % path)
    return magic, ver, entries


def state(base, new, dump):
    d = defaults(dump)
    bm, bv, be = read_state(base)
    nm, nv, ne = read_state(new)
    if (bm, bv) != (nm, nv):
        fail('magic or state version differs')
    extra, err = check_new([i for i, _ in be], [i for i, _ in ne])
    if err:
        fail(err)
    if ne[:len(be)] != be or [i for i, _ in ne[len(be):]] != extra:
        fail('the baseline entries are not first, unchanged, with the new ones after')
    for i, v in ne[len(be):]:
        if v != d[i]:   # exact: a save writes the normalized default itself
            fail('appended row %d saved as %r, not its default %r' % (i, v, d[i]))
    return extra, d


kind, args = sys.argv[1], sys.argv[2:]
extra, d = {'table': table, 'show': show, 'state': state}[kind](*args)
print('appended: ' + ' '.join('%d=%r' % (i, d[i]) for i in extra))
