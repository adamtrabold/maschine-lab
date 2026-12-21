# Tiny SVG builder for the architecture page. Draws in the Herbarium system's tokens only
# (CSS variables of site/index.html), so the figures follow the page's palette.
from html import escape as E

FS_T, FS_S, LH_T, LH_S = 13, 11.5, 17, 15
# A split: lane headings sit at the top; the fan's horizontal runs below them (FAN_Y), so no line
# crosses a heading; the lanes' boxes start at LANE_TOP.
LANE_TOP, FAN_Y = 34, 20
CW = 0.58   # rough Inter advance per px of font size, for fit warnings
WARN = []

KIND = {
    # fill, stroke, stroke-width, dash
    'own': ('var(--paper)', 'var(--ink)', 1.5, None),
    'ni':  ('var(--cell)', 'var(--ink2)', 1, None),
    'up':  ('var(--paper)', 'var(--ink2)', 1.2, '4 3'),
    'ext': ('none', 'var(--rule)', 1, None),
    'grp': ('none', 'var(--rule)', 1, None),
    'new': ('var(--paper)', 'var(--ink)', 1.5, '6 3'),
}

class Svg:
    def __init__(self, w, label):
        self.w, self.label, self.el, self.h = w, label, [], 0
        self.defs = ('<defs><marker id="{id}" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="7" markerHeight="7" '
                     'orient="auto-start-reverse"><path d="M1 1L7 4L1 7" fill="none" stroke="var(--ink)" stroke-width="1.3"/></marker></defs>')

    def fit(self, text, size, width, weight=400):
        if len(text) * size * CW * (1.06 if weight >= 600 else 1) > width:
            WARN.append(f'{self.label}: "{text}" may not fit {width:.0f}px')

    def text(self, x, y, s, size=FS_S, weight=400, fill='var(--ink2)', anchor='start', italic=False):
        self.el.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" font-weight="{weight}" fill="{fill}"'
                       f'{" text-anchor=%s" % chr(34) + anchor + chr(34) if anchor != "start" else ""}>{E(s)}</text>')

    def box(self, x, y, w, h, kind='own', tip=None):
        fill, stroke, sw, dash = KIND[kind]
        d = f' stroke-dasharray="{dash}"' if dash else ''
        t = f'<title>{E(tip)}</title>' if tip else ''
        self.el.append(f'<g><rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="{fill}" '
                       f'stroke="{stroke}" stroke-width="{sw}"{d}/>{t}</g>')

    def line(self, pts, arrow=True, dash=None, color='var(--ink)', sw=1.3):
        d = 'M' + ' L'.join(f'{x:.1f} {y:.1f}' for x, y in pts)
        m = ' marker-end="url(#MK)"' if arrow else ''
        da = f' stroke-dasharray="{dash}"' if dash else ''
        self.el.append(f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{sw}"{da}{m}/>')

    def curve(self, x1, y1, x2, y2, color='var(--ink2)', sw=1, arrow=True):
        my = (y1 + y2) / 2
        m = ' marker-end="url(#MK)"' if arrow else ''
        self.el.append(f'<path d="M{x1:.1f} {y1:.1f} C{x1:.1f} {my:.1f} {x2:.1f} {my:.1f} {x2:.1f} {y2:.1f}" fill="none" '
                       f'stroke="{color}" stroke-width="{sw}"{m}/>')

    def render(self, mid, aria):
        defs = self.defs.replace('{id}', mid)
        body = '\n'.join(e.replace('url(#MK)', f'url(#{mid})') for e in self.el)
        return (f'<svg viewBox="0 0 {self.w} {self.h:.0f}" role="img" aria-label="{E(aria)}">{defs}\n{body}\n</svg>')


# ---- a vertical chain of boxes (with nested children and side-by-side splits) -----------------
# item: dict(t=[title lines], s=[sub lines], k=kind, ref=tooltip, c=[children], tag='small cap')
#       or dict(split=[(heading, [items]), (heading, [items])])
#       arrow labels: item['a'] = text written next to the arrow INTO this item

def measure(it, w):
    if 'split' in it:
        cw = (w - 10) / 2
        return max(sum(measure(c, cw) + 22 for c in lane) + LANE_TOP for _, lane in it['split']) - 22 + 0
    h = 8 + LH_T * len(it.get('t', [])) + LH_S * len(it.get('s', [])) + 4
    if it.get('tag'):
        h += 13
    for c in it.get('c', []):
        h += measure(c, w - 20) + 6
    return h + (4 if it.get('c') else 0)

def draw(svg, it, x, y, w):
    """Draws one item; returns its height."""
    if 'split' in it:
        cw = (w - 10) / 2
        hmax = 0
        for i, (head, lane) in enumerate(it['split']):
            lx = x + i * (cw + 10)
            svg.fit(head.upper(), 10.5, cw - 6, 500)
            svg.text(lx + 2, y + 10, head.upper(), size=10.5, weight=500)
            yy = y + LANE_TOP
            for j, c in enumerate(lane):
                if j and not c.get('na'):
                    arrow_between(svg, lx + cw / 2, yy - 22, yy, c.get('a'))
                h = draw(svg, c, lx, yy, cw)
                yy += h + 22
            hmax = max(hmax, yy - 22 - y)
            it.setdefault('_lanes', []).append((lx + cw / 2, yy - 22))
        return hmax
    h = measure(it, w)
    svg.box(x, y, w, h, it.get('k', 'own'), it.get('ref'))
    ty = y + 8
    if it.get('tag'):
        svg.text(x + 10, ty + 9, it['tag'].upper(), size=10.5, weight=500)
        ty += 13
    for t in it.get('t', []):
        svg.fit(t, FS_T, w - 20, 600)
        svg.text(x + 10, ty + 12, t, size=FS_T, weight=600, fill='var(--ink)')
        ty += LH_T
    for s in it.get('s', []):
        svg.fit(s, FS_S, w - 20)
        svg.text(x + 10, ty + 11, s, size=FS_S)
        ty += LH_S
    ty += 4
    for c in it.get('c', []):
        ch = draw(svg, c, x + 10, ty, w - 20)
        ty += ch + 6
    return h

def arrow_between(svg, cx, y1, y2, label=None):
    svg.line([(cx, y1 + 1), (cx, y2 - 2)])
    if label:
        svg.text(cx + 8, (y1 + y2) / 2 + 4, label, size=11)

def chain(label, aria, items, w=400, pad=10, gap=22):
    svg = Svg(w, label)
    y = pad
    prev_split = None
    for i, it in enumerate(items):
        if i:
            if 'split' in it:
                # fan out into the two lanes
                cw = (w - 2 * pad - 10) / 2
                lanes = [pad + cw / 2, pad + cw + 10 + cw / 2]
                # down the gap between the lanes, then out under the headings
                svg.line([(w / 2, y - gap + 1), (w / 2, y + FAN_Y)], arrow=False)
                svg.line([(w / 2, y + FAN_Y), (lanes[0], y + FAN_Y), (lanes[0], y + LANE_TOP - 2)])
                svg.line([(w / 2, y + FAN_Y), (lanes[1], y + FAN_Y), (lanes[1], y + LANE_TOP - 2)])
            elif prev_split:
                my = y - gap - 12 + 1
                for lx, lb in prev_split:
                    svg.line([(lx, lb + 1), (lx, my), (w / 2, my)], arrow=False)
                svg.line([(w / 2, my), (w / 2, y - 2)])
                if it.get('a'):
                    svg.text(w / 2 + 8, y - 6, it['a'], size=11)
            else:
                arrow_between(svg, w / 2, y - gap, y, it.get('a'))
        h = draw(svg, it, pad, y, w - 2 * pad)
        prev_split = it.get('_lanes')
        y += h + gap + (24 if prev_split else 0)
    svg.h = y - gap + pad
    return svg.render(label, aria)


def legend():
    items = [('own', 'Our code'), ('ni', 'From NI’s SDK examples'), ('up', 'Upstream, unmodified'), ('ext', 'Outside: host, browser')]
    out = []
    for k, name in items:
        fill, stroke, sw, dash = KIND[k]
        d = f' stroke-dasharray="{dash}"' if dash else ''
        out.append(f'<span><svg width="22" height="14" aria-hidden="true"><rect x="1" y="1" width="20" height="12" fill="{fill}" '
                   f'stroke="{stroke}" stroke-width="{sw}"{d}/></svg>{name}</span>')
    return '<div class="legend">' + ''.join(out) + '</div>'
