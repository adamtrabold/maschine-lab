// SPDX-License-Identifier: MIT
// PageLevel (site/engine-worklet.js), what the page does to Clowns' loudness, tested offline:
//   node web/tools/clowns_level.js
// Quiet sound passes bit for bit; nothing reaches full scale; a drone settles at -14 dBFS or just below; coming back fades in.
const path = require('path');
const { PageLevel } = require(path.join(__dirname, '../../site/engine-worklet.js'));
const RATE = 44100, B = 128;
let bad = 0;
const check = (ok, what) => { bad += !ok; console.log((ok ? 'ok   ' : 'FAIL ') + what); };
const run = (level, seconds, f, each) => {
  for (let at = 0; at < seconds * RATE; at += B) {
    const L = Float32Array.from({ length: B }, (_, i) => f((at + i) / RATE)), R = L.map(x => -x), l = L.slice();
    level.process(L, R);
    each(l, L, R, at / RATE);
  }
};
const rms = () => { let s = 0, n = 0; return { add: L => { for (const x of L) { s += x * x; n++; } }, get: () => 10 * Math.log10(s / n) }; };
const tone = a => t => a * Math.sin(2 * Math.PI * 220 * t);
{
  let same = true;
  run(new PageLevel(RATE), 3, t => .35 * Math.exp(-6 * (t % 1)) * Math.sin(2 * Math.PI * 262 * t), (l, L) => { same = same && l.every((x, i) => x === L[i]); });
  check(same, 'decaying notes, peak -9 dBFS: bit for bit the engine\'s samples');
}
for (const [name, f] of [['tone at +6 dBFS', tone(2)], ['noise at +6 dBFS', () => 4 * Math.random() - 2], ['clicks at +12 dBFS', t => t % .5 < 1 / RATE ? 4 : 0]]) {
  let top = 0; const end = rms();
  run(new PageLevel(RATE), 6, f, (l, L, R, t) => { for (const x of L) top = Math.max(top, Math.abs(x)); if (t > 5) end.add(L); });
  check(top < 1, `${name}: highest sample ${top.toFixed(3)}`);
  // The rounding near full scale takes up to 1.5 dB more off a pure tone, never adds any.
  if (!name.startsWith('clicks')) check(end.get() < -13.5 && end.get() > -16, `${name}: settles at ${end.get().toFixed(1)} dBFS`);
}
{
  const level = new PageLevel(RATE); run(level, 5, tone(1), () => {});
  level.resume();
  let step = 0, last = null; const first = rms();
  run(level, 3, tone(1), (l, L, R, t) => { const r = rms(); r.add(L); if (t < .1) first.add(L); if (last !== null && t > .2) step = Math.max(step, r.get() - last); last = r.get(); });
  check(first.get() < -40 && Math.abs(last + 14) < 1, `back to a running drone: first 100 ms ${first.get().toFixed(0)} dBFS, then up to ${last.toFixed(1)}`);
  const quiet = new PageLevel(RATE); run(quiet, 5, tone(.001), () => {}); quiet.resume();
  check(quiet.fade === 1, 'back to silence: the first note isn\'t faded');
}
{
  const level = new PageLevel(RATE); let finite = true, last = null;
  run(level, 3, t => t > 1 && t < 1 + 2 / RATE ? NaN : t > 1.5 && t < 1.5 + 2 / RATE ? Infinity : .2 * Math.sin(2 * Math.PI * 220 * t), (l, L, R) => {
    finite = finite && L.every(Number.isFinite) && R.every(Number.isFinite); last = l.every((x, i) => x === L[i]); });
  check(finite && last, 'a NaN and an infinity: never passed on, and the sound after them is untouched');
}
process.exit(bad ? 1 : 0);
