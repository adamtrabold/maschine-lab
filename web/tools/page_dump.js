// Dumps everything the knob panel shows, as text, so a change to how the page builds its knobs can
// be diffed before/after. Nothing is clicked that makes sound.
//
//   python3 -m http.server 8765 -d site &
//   node web/tools/page_dump.js [url] > after.txt        # default url http://localhost:8765/index.html
//   diff before.txt after.txt                            # no output = the panel is unchanged
//
// What it dumps, per plug-in (Plates, Frings, Frings FX, Beans, Beans FX, Clowns, Clowns FX) and with the page-1 fallback off and on:
//   - each knob's definition as the page uses it (key, name, kind, default, range, list, texts);
//   - every page of the screens as rendered (names, value texts, aria texts, page note, inspector);
//   - every knob's value text, dim reason and notes at 11 positions, for every engine x mode
//     (Plates), model x Vel Target (Frings), model x Strum (Frings FX), Seed Src x Seed Latch (Beans, Beans FX),
//     mode x quality (Clowns, Clowns FX);
//   - the engine role values the page sends (rolesOf) at the defaults and at other positions;
//   - the page's whole text at the defaults.
// Console errors and warnings are printed last, as "console: ...".
const { chromium } = require('playwright');
const URL = process.argv[2] || 'http://localhost:8765/index.html';

(async () => {
  const b = await chromium.launch();
  const ctx = await b.newContext({ viewport: { width: 1440, height: 900 } });
  const p = await ctx.newPage();
  const errs = [];
  p.on('console', m => { if (m.type() === 'error' || m.type() === 'warning') errs.push(m.text()); });
  p.on('pageerror', e => errs.push('PAGEERR ' + e.message));
  await p.addInitScript(() => { try { localStorage.setItem('ml-sound', 'off'); } catch (e) {} });   // no Sound dialog
  await p.goto(URL);
  await p.evaluate(() => document.fonts.ready);
  await p.waitForTimeout(300);
  const lines = await p.evaluate(() => {
    const out = [];
    const J = v => JSON.stringify(v);
    const POS = [0, .05, .1, .25, .333, .5, .667, .75, .9, .95, 1];
    const reset = pl => { for (const q of PL[pl].params) STATE[pl][q.id] = q.def; chordState[pl] = null; };
    const setFB = on => { if (FB !== on) fbToggle(); };
    for (const pl of ['P', 'R', 'F', 'B', 'BX', 'C', 'G']) {
      setPlugin(pl);
      reset(pl); emit('reset');
      out.push(`## ${pl} body ` + J(document.body.innerText));
      for (const q of PL[pl].params)
        out.push(`${pl} def ${q.id} ` + J({ name: q.name, t: q.t, def: q.def, min: q.min, max: q.max, list: q.list, range: q.range, dfmt: q.dfmt, dsp: q.dsp, qs: q.q, fb: q.fb }));
      for (const fb of [false, true]) {
        setFB(fb);
        const pages = pagesFor(pl);
        out.push(`${pl} fb=${fb} pages ` + J(pages));
        for (let i = 0; i < pages.length; i++) {
          goPage(i);
          for (const sel of pages[i]) {
            if (!sel) continue;
            SEL = sel; buildInsp(); updScreens();
            out.push(`${pl} fb=${fb} page ${i} sel ${sel} cells ` + J([...document.querySelectorAll('#screens .wcell')].map(w => [w.className, w.innerText])));
            out.push(`${pl} fb=${fb} page ${i} sel ${sel} knobs ` + J([...document.querySelectorAll('#screens .kc')].map(c => [c.className, c.getAttribute('aria-label'), c.getAttribute('aria-valuetext')])));
            out.push(`${pl} fb=${fb} page ${i} sel ${sel} insp ` + J(document.querySelector('#insp').innerText) + ' note ' + J(document.querySelector('#pagenote').innerHTML) + ' ' + J(document.querySelector('#dk-pg').textContent));
          }
        }
        // role values the page sends
        reset(pl); out.push(`${pl} fb=${fb} roles default ` + J(rolesOf(pl)));
        for (const n of [0, .25, .5, .75, 1]) {
          for (const q of PL[pl].params) STATE[pl][q.id] = fromNorm(q, n);
          out.push(`${pl} fb=${fb} roles all@${n} ` + J(rolesOf(pl)));
        }
        reset(pl);
      }
      setFB(false);
      // value texts in every context
      const ctxs = pl === 'P' ? [['engine', 24], ['mode', 4]] : pl === 'R' ? [['model', 12], ['veldst', 3]] : pl === 'F' ? [['model', 6], ['strum', 3]] : pl === 'B' || pl === 'BX' ? [['seedsrc', 3], ['latch', 2]] : [['mode', 6], ['qual', 4]];
      for (let a = 0; a < ctxs[0][1]; a++) for (let c = 0; c < ctxs[1][1]; c++) {
        reset(pl);
        STATE[pl][ctxs[0][0]] = a; STATE[pl][ctxs[1][0]] = c;
        const st = STATE[pl];
        for (const q of PL[pl].params) {
          const keep = st[q.id];
          const row = POS.map(n => { st[q.id] = fromNorm(q, n); return [st[q.id], q.fmt(st[q.id], st), q.dim ? q.dim(st) : null, q.note ? q.note(st) : null]; });
          st[q.id] = keep;
          out.push(`${pl} ${ctxs[0][0]}=${a} ${ctxs[1][0]}=${c} ${q.id} ` + J(row));
        }
        out.push(`${pl} ${ctxs[0][0]}=${a} ${ctxs[1][0]}=${c} roles ` + J(rolesOf(pl)));
      }
      reset(pl); emit('reset');
    }
    setPlugin('P');
    return out;
  });
  console.log(lines.join('\n'));
  for (const e of errs) console.log('console: ' + e);
  await b.close();
})();
