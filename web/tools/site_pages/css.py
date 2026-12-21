# The pages' CSS: rules copied verbatim from site/index.html (by selector), so the pages stay in
# the site's Herbarium system, plus the few rules of their own (marked in the output).
import pathlib

def page_css(root):
    idx = (pathlib.Path(root) / 'site' / 'index.html').read_text()
    style = idx.split('<style>', 1)[1].split('</style>', 1)[0]
    lines = style.splitlines()
    want = ['@font-face', ':root{', '*{box-sizing', 'html{-webkit', 'body{', '::selection', ':focus-visible', 'a{color', 'a.u{',
            '.wrap{', '.cap{', '.ink2{', 'code{', 'svg text{', '.lampline{', '.lamp{', '.lamp.snapshot', 'header.band{', '.hgrid{',
            '.hgrid>div:first-child', '.name{', '.sub{', 'nav.filters{', 'nav.filters::-webkit', 'nav.filters button,nav.filters a{',
            '.navin{', 'section.s{', '.sgrid{', '.sgrid>.work', 'h2.sec{', '@media(min-width:1024px){', '  :root{--m:48px}', '  .name{font-size:26px}',
            '  section.s{padding-top:44px}', '  .sgrid{grid-template-columns', '  .sgrid>.label{order:2', '}', '.label{', '.lh{', '.lh b{', '.lf{',
            '.slip{', '.slip b{', '.slip.top{', '.oneline{', '.fig{', '.fig svg{', '.cap2{', '.mini-h{', '.legend{', '.legend svg{',
            '.ulist{', '.uitem{', '.uitem .num{', '.uitem h3{', '.uitem .ifno{', '.uitem .ifno b{', '.gaps{', '.gaps li{', '.gaps li span{',
            'footer{', '@media (prefers-reduced-motion']
    out = []
    in_media = False
    for l in lines:
        if l.startswith('@media(min-width:1024px){') and l.strip().endswith('{'):
            # only the first multi-line 1024 block (sections)
            if any('section.s{padding-top:44px}' in x for x in lines[lines.index(l):lines.index(l) + 7]):
                in_media = True
                out.append(l)
            continue
        if in_media:
            out.append(l)
            if l == '}':
                in_media = False
            continue
        if l.startswith('@media(min-width'):
            continue
        if any(l.startswith(w) for w in want if not w.startswith('  ') and w != '}'):
            out.append(l)
    css = '\n'.join(out)
    own = '''
/* ---- architecture and principles pages only (new rules; everything above is copied from index.html) ---- */
.fig+.fig,.fig+.legend+.fig{margin-top:10px}
.fig svg{max-width:560px;margin:0 auto}
.fig.wide svg{max-width:none}
.fig.wide{overflow-x:auto}
.fig.wide svg{min-width:640px}
details.ev{margin-top:8px}
details.ev summary{font-size:12.5px;color:var(--ink2);cursor:pointer;padding:6px 0;min-height:32px}
details.ev .gaps li{font-size:12.5px}
.gaps li b{font-weight:600}
.gaps code{font-size:11.5px;word-break:break-all}
.uitem .ifno code{word-break:break-all}
'''
    return css + own
