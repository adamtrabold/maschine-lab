// Stills of the knob panel (screens + inspector) for every plug-in, page 1 and page 2, with the
// page-1 fallback off and on, at 1440x900 and 390x844 (DPR 2). For before/after checks of a page change.
//
//   python3 -m http.server 8765 -d site &
//   node web/tools/panel_shots.js <out dir> [url]
//
// Prints console errors and warnings ("errors none" when there are none).
const { chromium } = require('playwright');
const path = require('path'), fs = require('fs');
const OUT = process.argv[2] || path.join(__dirname, '../out/panel-shots');
const URL = process.argv[3] || 'http://localhost:8765/index.html';
fs.mkdirSync(OUT, { recursive: true });

(async () => {
  const b = await chromium.launch();
  const errs = [];
  for (const [w, h, tag] of [[1440, 900, 'desk'], [390, 844, 'phone']]) {
    const ctx = await b.newContext({ viewport: { width: w, height: h }, deviceScaleFactor: 2, hasTouch: w < 600, isMobile: w < 600 });
    const p = await ctx.newPage();
    p.on('console', m => { if (m.type() === 'error' || m.type() === 'warning') errs.push(tag + ': ' + m.text()); });
    p.on('pageerror', e => errs.push(tag + ' PAGEERR ' + e.message));
    await p.addInitScript(() => { try { localStorage.setItem('ml-sound', 'off'); } catch (e) {} });
    await p.goto(URL);
    await p.evaluate(() => document.fonts.ready);
    await p.waitForTimeout(400);
    await p.screenshot({ path: path.join(OUT, `${tag}-top.png`) });
    for (const pl of ['P', 'R', 'F', 'B', 'BX', 'C', 'G']) for (const fb of [false, true]) for (const pg of [0, 1]) {
      await p.evaluate(([pl, fb, pg]) => { setPlugin(pl); if (FB !== fb) fbToggle(); goPage(pg); }, [pl, fb, pg]);
      await p.waitForTimeout(150);
      const panel = await p.$('#screens');
      await panel.scrollIntoViewIfNeeded();
      const box = await p.evaluate(() => {
        const a = document.querySelector('#screens').getBoundingClientRect(), c = document.querySelector('#insp').getBoundingClientRect();
        const x = Math.min(a.left, c.left), y = Math.min(a.top, c.top);
        return { x: Math.max(0, x + scrollX), y: Math.max(0, y + scrollY), width: Math.max(a.right, c.right) - x, height: Math.max(a.bottom, c.bottom) - y };
      });
      await p.screenshot({ path: path.join(OUT, `${tag}-${pl}-fb${fb ? 1 : 0}-page${pg + 1}.png`), clip: box, fullPage: true });
    }
    await p.evaluate(() => { if (FB) fbToggle(); setPlugin('P'); });
    await ctx.close();
  }
  console.log('errors', errs.length ? errs : 'none');
  await b.close();
})();
