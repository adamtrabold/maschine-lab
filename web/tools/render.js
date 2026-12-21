// Node harness: runs site/engine-worklet.js's Host (the exact code the page's worklet runs)
// offline and writes a WAV.  node web/tools/render.js case.json out.wav
const fs = require('fs'), path = require('path');
const { Host } = require(path.join(__dirname, '../../site/engine-worklet.js'));
const c = JSON.parse(fs.readFileSync(process.argv[2]));
const out = process.argv[3];
const rate = c.rate || 48000, N = Math.round((c.seconds || 1.5) * rate), B = c.block || 128;
const host = new Host(fs.readFileSync(path.join(__dirname, '../../site/mi.wasm')), rate);
host.message({ t: 'active', pl: c.pl });
if (c.source) host.message({ t: 'source', src: c.source });
for (const [k, v] of Object.entries(c.roles || {})) host.message({ t: 'role', pl: c.pl, role: +k, v });
if (c.transport) host.message(Object.assign({ t: 'transport' }, c.transport));
let id = 1;
const target = c.notesTo || c.pl;
for (const [pitch, start, len, vel] of c.notes || []) {
  const nid = id++;
  host.message({ t: 'on', pl: target, pitch, id: nid, vel, frame: Math.round(start * rate) });
  host.message({ t: 'off', pl: target, pitch, id: nid, frame: Math.round((start + len) * rate) });
}
let input = null;
if (c.input) { input = readWav(c.input); }
const L = new Float32Array(N), R = new Float32Array(N);
const t0 = process.hrtime.bigint();
for (let p = 0; p < N; p += B) {
  const n = Math.min(B, N - p);
  const l = new Float32Array(n), r = new Float32Array(n);
  let inp = null;
  if (input) inp = [input[0].subarray(p, p + n), input[1].subarray(p, p + n)];
  host.process(l, r, n, inp);
  L.set(l, p); R.set(r, p);
}
const ms = Number(process.hrtime.bigint() - t0) / 1e6;
writeWav(out, rate, L, R);
console.log(JSON.stringify({ out, realtime: (N / rate * 1000 / ms).toFixed(1) + 'x', msgs: host.out.slice(0, 8) }));

function writeWav(file, rate, L, R) {
  const n = L.length, b = Buffer.alloc(44 + n * 8);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * 8, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16);
  b.writeUInt16LE(3, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(rate, 24); b.writeUInt32LE(rate * 8, 28);
  b.writeUInt16LE(8, 32); b.writeUInt16LE(32, 34); b.write('data', 36); b.writeUInt32LE(n * 8, 40);
  for (let i = 0; i < n; i++) { b.writeFloatLE(L[i], 44 + i * 8); b.writeFloatLE(R[i], 48 + i * 8); }
  fs.writeFileSync(file, b);
}
function readWav(file) {
  const b = fs.readFileSync(file);
  let p = 12, fmt = null, data = null;
  while (p < b.length) { const id = b.toString('ascii', p, p + 4), sz = b.readUInt32LE(p + 4); if (id === 'fmt ') fmt = { tag: b.readUInt16LE(p + 8), ch: b.readUInt16LE(p + 10), bits: b.readUInt16LE(p + 22) }; if (id === 'data') data = [p + 8, sz]; p += 8 + sz + (sz & 1); }
  const ch = fmt.ch, bps = fmt.bits / 8, n = data[1] / (ch * bps);
  const L = new Float32Array(n), R = new Float32Array(n);
  for (let i = 0; i < n; i++) for (let c2 = 0; c2 < 2; c2++) {
    const o = data[0] + (i * ch + Math.min(c2, ch - 1)) * bps;
    const v = fmt.tag === 3 ? (bps === 8 ? b.readDoubleLE(o) : b.readFloatLE(o)) : (bps === 2 ? b.readInt16LE(o) / 32768 : b.readInt32LE(o) / 2147483648);
    (c2 ? R : L)[i] = v;
  }
  return [L, R];
}
