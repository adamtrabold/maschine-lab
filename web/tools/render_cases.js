// node web/tools/render_cases.js cases.json outdir -> <outdir>/<id>.web.wav for every case
// Renders each case through site/engine-worklet.js's Host (the code the page's AudioWorklet runs)
// with site/mi.wasm, offline in Node, in 128-frame calls as the browser makes them. Used by
// fidelity.py (web vs the native plug-ins). Case fields: pl, rate, seconds, roles {role: plain
// value}, notes "pitch:start:len:vel,...", source, inputJson ([L[], R[]] for Frings FX input).
'use strict';
const fs = require('fs'), path = require('path');
const SITE = path.join(__dirname, '../../site');
const { Host } = require(path.join(SITE, 'engine-worklet.js'));
const wasm = fs.readFileSync(path.join(SITE, 'mi.wasm'));
const cases = JSON.parse(fs.readFileSync(process.argv[2]));
const out = process.argv[3];
for (const c of cases) {
  const rate = c.rate, N = Math.round(c.seconds * rate), B = 128;
  const host = new Host(wasm, rate);
  host.message({ t: 'active', pl: c.pl });
  if (c.source) host.message({ t: 'source', src: c.source });
  for (const [k, v] of Object.entries(c.roles || {})) host.message({ t: 'role', pl: c.pl, role: +k, v });
  let id = 1;
  for (const s of c.notes ? c.notes.split(',') : []) {
    const [pitch, start, len, vel] = s.split(':').map(Number), nid = id++;
    host.message({ t: 'on', pl: c.pl, pitch, id: nid, vel, frame: Math.round(start * rate) });
    host.message({ t: 'off', pl: c.pl, pitch, id: nid, frame: Math.round((start + len) * rate) });
  }
  const input = c.inputJson ? JSON.parse(fs.readFileSync(c.inputJson)).map(a => Float32Array.from(a)) : null;
  const L = new Float32Array(N), R = new Float32Array(N);
  for (let p = 0; p < N; p += B) {
    const n = Math.min(B, N - p), l = new Float32Array(n), r = new Float32Array(n);
    const inp = input ? [input[0].subarray(p, p + n), input[1].subarray(p, p + n)] : null;
    host.process(l, r, n, inp);
    host.out.length = 0;
    L.set(l, p); R.set(r, p);
  }
  writeWav(path.join(out, c.id + '.web.wav'), rate, L, R);
}
console.log(`rendered ${cases.length} cases`);

function writeWav(file, rate, L, R) {
  const n = L.length, b = Buffer.alloc(44 + n * 8);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * 8, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16);
  b.writeUInt16LE(3, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(rate, 24); b.writeUInt32LE(rate * 8, 28);
  b.writeUInt16LE(8, 32); b.writeUInt16LE(32, 34); b.write('data', 36); b.writeUInt32LE(n * 8, 40);
  for (let i = 0; i < n; i++) { b.writeFloatLE(L[i], 44 + i * 8); b.writeFloatLE(R[i], 48 + i * 8); }
  fs.writeFileSync(file, b);
}
