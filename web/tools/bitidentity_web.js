// Refactor guard for the web engine: mi.wasm (run by the page's own worklet code, engine-worklet.js's
// Host, offline in Node) must stay bit-identical to the build of commit 3051426.
//
//   node web/tools/bitidentity_web.js [new mi.wasm] [baseline dir] [--worklet engine-worklet.js]
//
//   new mi.wasm   default: site/mi.wasm of this checkout
//   baseline dir  default: /home/claude/baseline-3051426 (corpus in corpus/web, inputs in inputs/)
//   --worklet     the worklet whose Host drives the engine; default: site/engine-worklet.js of this
//                 checkout (the one that ships with the wasm)
//   CAPTURE=1     write the baseline corpus instead (done once, from 3051426; refuses to overwrite)
//
// Every case renders a WAV (bytes compared, header included) and the Host's messages (voice
// allocation, strums: compared as JSON). Plates, Frings, Frings FX; context rates 44.1 / 48 / 96 kHz;
// render calls of 128 frames (the worklet's) and odd sizes; every engine, mode, model, polyphony,
// jack x source, the performance controls, Random Mod, the Frings FX sources (input, drum
// loop, Plates into Frings FX, none), host NaN input, resets.
//
// Determinism: the wasm reads LAB_TEST_WANDER_SEED through WASI environ (as the native tests do)
// and its clock; the page's Host stubs both, so this harness answers them itself (seed 12345, a
// fixed clock) by wrapping WebAssembly.Instance. Nothing else of the Host is changed.
// Renders listed in plugins/tests/bitidentity_expected.txt (changes the owner asked for, with the
// reason) may differ in audio, never in messages; each is reported, and a listed case that comes out
// identical fails the run.
// The baseline was captured under the names before the rename (plaits-…, rings-… case IDs):
// plugins/tests/renamed.py maps case IDs and the case list between the two, and nothing else.
// Exit status 0 = everything identical (or differing only as listed).
'use strict';
const fs = require('fs'), path = require('path'), os = require('os'), { execFileSync } = require('child_process');
const repo = path.resolve(__dirname, '../..');
const argv = process.argv.slice(2);
let worklet = path.join(repo, 'site/engine-worklet.js');
const pos = [];
for (let i = 0; i < argv.length; i++) { if (argv[i] === '--worklet') worklet = path.resolve(argv[++i]); else pos.push(argv[i]); }
const wasmPath = path.resolve(pos[0] || path.join(repo, 'site/mi.wasm'));
const BASE = path.resolve(pos[1] || '/home/claude/baseline-3051426');
const CAPTURE = process.env.CAPTURE === '1';
const C = path.join(BASE, 'corpus/web'), IN = path.join(BASE, 'inputs');
const t0 = Date.now();

// ---- deterministic WASI environment and clock for the wasm
const ENV = Buffer.from('LAB_TEST_WANDER_SEED=12345\0');
const RealInstance = WebAssembly.Instance;
WebAssembly.Instance = function (module, imports) {
  let inst = null;
  const w = imports && imports.wasi_snapshot_preview1;
  if (w) {
    const mem = () => inst.exports.memory.buffer;
    if (w.environ_sizes_get) w.environ_sizes_get = (count, size) => { const v = new DataView(mem()); v.setUint32(count, 1, true); v.setUint32(size, ENV.length, true); return 0; };
    if (w.environ_get) w.environ_get = (ptrs, buf) => { new DataView(mem()).setUint32(ptrs, buf, true); new Uint8Array(mem(), buf, ENV.length).set(ENV); return 0; };
    if (w.clock_time_get) w.clock_time_get = (id, prec, out) => { new DataView(mem()).setBigUint64(out, 123456789000n, true); return 0; };
  }
  inst = new RealInstance(module, imports);
  return inst;
};
const { Host } = require(worklet);
const wasm = fs.readFileSync(wasmPath);

// ---- the cases (roles are plain values: see DEFAULTS in engine-worklet.js and the engines' Role enums)
// Plates roles == its VST3 param IDs (0 Engine .. 28 LFO Phase, jacks 29 + 4j: Src, Amt, Shape, Rate;
//   jack order Timbre, Morph, Harmonics, FM, Model, Level).
// Frings / Frings FX roles: 0 Model 1 Structure 2 Brightness 3 Damping 4 Position 5 Polyphony 6 Velocity
//   7 Pressure 8 Vel Target 9 Tune 10 Bend 11 Note 12 Input dB 13 Mix 14 Fine 15-19 Random Mod 20 Clip
//   21-24 ADSR 25 Pitch 26 Note Base 27 LFO Phase 28 Strum 29 Strum Rate, jacks 30 + 4j (Structure,
//   Brightness, Damping, Position, FM), 51 Pitch Hold: the baseline's number, 50 since the page-1
//   fallback's Patch (50) was removed. nowRole() translates it, so the case list stays the baseline's.
const nowRole = (pl, role) => pl !== 'P' && role > 50 ? role - 1 : role;
const hz = f => 0.5 + 0.5 * Math.log(f / 0.02) / Math.log(1000);
const N3 = [[48, 0, 0.5, 1], [55, 0.15, 0.5, 0.6], [60, 0.3, 0.4, 0.3]];
const RN = [[48, 0, 0.2, 1], [55, 0.05, 0.2, 0.7], [60, 0.1, 0.2, 0.5], [48, 0.6, 0.2, 1], [67, 0.9, 0.3, 0.8]];
const PERF = [[0.2, { mod: 0.7 }], [0.3, { bend: 0.7 }], [0.4, { chp: 0.6 }]];   // timed perf changes (bend -1..1)
const PRESS = [[48, 0.25, 0.8], [55, 0.35, 0.5]];
const cases = [];
const add = (area, c) => cases.push(Object.assign({ id: `${area}-${String(cases.filter(x => x.area === area).length).padStart(3, '0')}`, area, rate: 48000, block: 128, seconds: 1 }, c));
const P = (area, roles, c = {}) => add(area, Object.assign({ pl: 'P', roles, notes: N3 }, c));
const R = (area, roles, c = {}) => add(area, Object.assign({ pl: 'R', roles, notes: RN, seconds: 1.5 }, c));
const F = (area, roles, c = {}) => add(area, Object.assign({ pl: 'F', roles, notes: [], seconds: 2, source: 'mic', input: 'bursts' }, c));

for (let e = 0; e < 24; e++) for (let m = 0; m < 4; m++) P('plates-engine-mode-48k', { 0: e, 4: m, 1: .3, 2: .6, 3: .4 });
for (let e = 0; e < 24; e++) {
  P('plates-engine-44k', { 0: e, 4: 1, 1: .3, 2: .6, 3: .4 }, { rate: 44100 });
  P('plates-engine-96k', { 0: e, 4: 0, 1: .3, 2: .6, 3: .4 }, { rate: 96000, seconds: 0.8 });
}
const VN = [[48, 0, .6, 1], [52, .1, .6, .8], [55, .2, .6, .7], [59, .3, .6, .9], [62, .4, .6, .5], [64, .5, .6, 1], [48, .9, .3, .4], [72, 1, .4, 1]];
for (let v = 0; v < 6; v++) for (const e of [8, 20]) P('plates-voices', Object.assign({ 0: e, 10: v }, v < 2 ? { 16: .15 } : {}), { notes: VN, seconds: 1.5 });
for (const e of [0, 8, 11, 15, 21, 14]) {
  P('plates-knobs', { 0: e, 1: .7, 2: .2, 3: .9, 5: .8, 6: .8, 7: -.6, 8: .9, 9: .5, 11: .4, 13: .6, 14: 6, 15: 7 }, { rate: 44100, seconds: 1.2 });
  P('plates-adsr', { 0: e, 4: 3, 22: .01, 23: .3, 24: .4, 25: .5, 5: .1 }, { seconds: 1.5 });
  P('plates-perf', { 0: e, 12: -.6, 15: 12, 4: 1 }, { perf: PERF, pressure: PRESS, seconds: 1.2 });
}
for (const e of [6, 7, 14]) P('plates-strip-chords', { 0: e }, { notes: [[48, 0, 1, 1]], perf: [[0.1, { mod: 0.1 }], [0.5, { mod: 0.6 }], [0.8, { mod: 1 }]], rate: 44100, seconds: 1.2 });
for (const pitch of [0, 25, 49, 73]) P('plates-pitch-notebase', { 0: 21, 26: pitch, 27: 36, 45: 3, 46: 1 }, { notes: [[36, 0, .3, 1], [60, .4, .3, 1], [61, .7, .2, 1]] });
for (let j = 0; j < 6; j++) {
  for (let s = 1; s < 8; s++) {
    const r = { 0: j === 4 ? 0 : 8, 4: 1 }; r[29 + 4 * j] = s; r[30 + 4 * j] = .7; r[31 + 4 * j] = s % 7; r[32 + 4 * j] = hz(3 + s);
    if (s === 2 && j % 2) r[28] = 1;
    P('plates-jacks', r, { perf: PERF, pressure: PRESS, seconds: 1.2 });
  }
  const r = { 0: 8, 4: 1 }; r[29 + 4 * j] = 2; r[30 + 4 * j] = -.8; r[31 + 4 * j] = 4; r[32 + 4 * j] = .2;
  P('plates-jacks', r, { rate: 44100, seconds: 1.2 });
  const t = { 0: 8, 4: 1 }; t[29 + 4 * j] = 2; t[30 + 4 * j] = .4; t[31 + 4 * j] = 1; t[32 + 4 * j] = .3;
  P('plates-jacks', t, { transport: { playing: true, bpm: 132 }, seconds: 1.5 });
}
for (const [clk, tr] of [[0, { playing: true, bpm: 120 }], [0, { playing: false, bpm: 97 }], [1, null], [2, null]])
  for (const steps of [0, .5, 1]) P('plates-random-mod', { 0: 2, 17: .8, 18: clk, 19: 11, 20: 5, 21: steps }, { transport: tr, seconds: 1.5 });
for (const [rate, block] of [[44100, 37], [48000, 1000], [96000, 1], [48000, 1024]])
  P('plates-blocks', { 0: 10, 10: 3, 17: .5, 18: 1 }, { rate, block, seconds: block === 1 ? 0.2 : 1 });
P('plates-reset', { 0: 15, 10: 5 }, { at: [[0.4, { t: 'reset', pl: 'P' }]], rate: 44100, seconds: 1.2 });
P('plates-role-changes', { 0: 8 }, { at: [[0.1, { t: 'role', pl: 'P', role: 1, v: .2 }], [0.3, { t: 'role', pl: 'P', role: 2, v: .9 }], [0.6, { t: 'role', pl: 'P', role: 0, v: 11 }]], seconds: 1.2 });
P('plates-alloff', { 0: 8, 10: 5 }, { at: [[0.2, { t: 'alloff', pl: 'P', frame: -1 }]] });

for (let m = 0; m < 12; m++) {
  for (let poly = 1; poly <= 4; poly++) R('frings-model-poly-48k', { 0: m, 5: poly });
  R('frings-model-44k', { 0: m }, { rate: 44100, seconds: 1.2 });
  R('frings-model-96k', { 0: m }, { rate: 96000, seconds: 1 });
  R('frings-knobs', { 0: m, 1: .8, 2: .3, 3: .9, 4: .6, 6: .9, 9: 7, 10: 5, 20: 0 }, { block: 64 });
}
for (const m of [0, 2, 3, 6, 9]) for (let vt = 0; vt < 3; vt++)
  R('frings-vel-target', { 0: m, 8: vt, 6: 1 }, { notes: [[48, 0, .2, 1], [48, .4, .2, .3], [55, .8, .2, .6]], seconds: 1.2 });
for (const m of [0, 1, 2, 4, 5, 7]) {
  R('frings-perf', { 0: m, 7: .8, 10: 6 }, { perf: PERF, pressure: PRESS });
  R('frings-strip', { 0: m }, { perf: [[0.1, { mod: .2 }], [0.5, { mod: .9 }]], notes: [[48, 0, .2, 1], [48, .4, .2, 1], [52, .8, .2, 1]], rate: 44100, seconds: 1.2 });
}
for (const pitch of [0, 25, 61]) R('frings-pitch-notebase', { 0: 2, 25: pitch, 26: 36, 30: 3, 31: .8 }, { notes: [[36, 0, .2, 1], [40, .4, .2, 1], [72, .8, .2, 1]], seconds: 1.2 });
for (let j = 0; j < 5; j++) {
  for (let s = 1; s < 8; s++) {
    const r = { 0: 2 }; r[30 + 4 * j] = s; r[31 + 4 * j] = .7; r[32 + 4 * j] = s % 7; r[33 + 4 * j] = hz(2 + s);
    if (s === 2 && j % 2) r[27] = 1;
    R('frings-jacks', r, { perf: PERF, pressure: PRESS });
  }
  const r = { 0: 0 }; r[30 + 4 * j] = 2; r[31 + 4 * j] = -.8; r[32 + 4 * j] = 4; r[33 + 4 * j] = .3;
  R('frings-jacks', r, { rate: 44100, transport: { playing: true, bpm: 110 } });
}
R('frings-adsr', { 0: 3, 21: .05, 22: .3, 23: .3, 24: .4, 46: 1, 47: .8, 34: 1, 35: -.6 });
for (const [clk, tr] of [[0, { playing: true, bpm: 120 }], [0, { playing: false, bpm: 90 }], [1, null], [2, null]])
  for (const steps of [0, 1]) R('frings-random-mod', { 0: 1, 15: .9, 16: clk, 17: 5, 18: 8, 19: steps }, { transport: tr });
for (const [rate, block] of [[44100, 37], [96000, 1000], [48000, 1]]) R('frings-blocks', { 0: 4, 5: 4 }, { rate, block, seconds: block === 1 ? 0.2 : 1 });
R('frings-reset', { 0: 8, 5: 4 }, { at: [[0.5, { t: 'reset', pl: 'R' }]], rate: 44100 });

for (let m = 0; m < 6; m++) {
  for (const rate of [44100, 48000, 96000]) F('fx-model-rate', { 0: m }, { rate });
  for (const db of [-24, -6, 6, 12, 24]) F('fx-input-gain', { 0: m, 12: db }, { input: db >= 12 ? 'sine' : 'bursts' });
  F('fx-knobs', { 0: m, 1: .7, 2: .8, 3: .2, 4: .9, 11: 40, 13: .6, 5: 4, 14: 60, 10: 12, 20: 0 }, { rate: 44100 });
  for (const hold of [0, 1]) F('fx-midi-pitch-hold', { 0: m, 5: 2, 51: hold }, { notes: [[48, .1, .2, 1], [55, .5, .1, 1], [60, .5, .2, .5], [43, 1.2, .6, .8]] });
}
for (const mix of [0, .3, .7]) for (const rate of [44100, 48000, 96000]) F('fx-mix', { 0: 2, 13: mix }, { rate });
for (let poly = 1; poly <= 4; poly++) F('fx-poly-note', { 0: 1, 5: poly, 11: 24 + 7 * poly, 14: -40 });
for (let st = 0; st < 3; st++) for (const r of [.1, .6]) F('fx-strum', { 0: 0, 28: st, 29: r }, { transport: st === 1 && r > .5 ? { playing: true, bpm: 120 } : null });
for (let j = 0; j < 5; j++) for (let s = 1; s < 9; s++) {
  const r = { 0: 2, 5: 2 }; r[30 + 4 * j] = s; r[31 + 4 * j] = .7; r[32 + 4 * j] = s % 7; r[33 + 4 * j] = hz(2 + s);
  if (s === 2 && j % 2) r[27] = 1;
  F('fx-jacks', r, { notes: [[48, .1, .3, 1], [55, .9, .3, .6]], perf: PERF, pressure: PRESS });
}
F('fx-adsr', { 0: 3, 21: .05, 22: .3, 23: .3, 24: .4, 46: 1, 47: .8 }, { notes: [[60, .3, .4, 1]] });
for (const [clk, tr] of [[0, { playing: true, bpm: 128 }], [1, null], [2, null]]) F('fx-random-mod', { 0: 0, 15: 1, 16: clk, 17: 11, 18: 5, 19: .5 }, { transport: tr, notes: clk === 2 ? [[48, .1, .2, 1], [50, 1, .2, 1]] : [] });
F('fx-stereo', { 0: 5, 13: .5 }, { input: 'stereo' });
F('fx-stereo', { 0: 4, 13: .8 }, { input: 'stereo', rate: 44100 });
F('fx-source-loop', { 0: 2, 13: .7 }, { source: 'loop', input: null, transport: { playing: true, bpm: 120 } });
F('fx-source-loop', { 0: 0, 28: 1 }, { source: 'loop', input: null, transport: { playing: true, bpm: 96 }, rate: 44100, notes: [[48, .5, .2, 1]] });
F('fx-source-pv', { 0: 1, 13: .6 }, { source: 'pv', input: null, notes: N3, notesTo: 'P', rolesP: { 0: 8, 4: 1 } });
F('fx-source-pv', { 0: 3 }, { source: 'pv', input: null, notes: VN, notesTo: 'P', rolesP: { 0: 14, 10: 5 }, rate: 96000 });
F('fx-source-none', { 0: 0 }, { source: 'none', input: null, notes: [[48, .2, .2, 1]] });
for (const [rate, block] of [[44100, 37], [96000, 1000], [48000, 1]]) F('fx-blocks', { 0: 3, 13: .7 }, { rate, block, seconds: block === 1 ? 0.2 : 1.5 });
F('fx-guard', { 0: 3, 12: 24, 3: 0 }, { input: 'sine' });
F('fx-guard', { 0: 0, 13: .5 }, { input: 'nan' });
F('fx-reset', { 0: 1 }, { at: [[0.6, { t: 'reset', pl: 'F' }]], notes: [[48, .1, .2, 1]], rate: 44100 });

// ---- rendering
function readWav(file) {
  const b = fs.readFileSync(file);
  let p = 12, data = null, rate = 0;
  while (p < b.length) { const id = b.toString('ascii', p, p + 4), sz = b.readUInt32LE(p + 4); if (id === 'fmt ') rate = b.readUInt32LE(p + 12); if (id === 'data') data = [p + 8, sz]; p += 8 + sz + (sz & 1); }
  const n = data[1] / 8, L = new Float32Array(n), R = new Float32Array(n);
  for (let i = 0; i < n; i++) { L[i] = b.readFloatLE(data[0] + 8 * i); R[i] = b.readFloatLE(data[0] + 8 * i + 4); }
  return { rate, ch: [L, R] };
}
function wavBytes(rate, L, R) {
  const n = L.length, b = Buffer.alloc(44 + n * 8);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * 8, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16);
  b.writeUInt16LE(3, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(rate, 24); b.writeUInt32LE(rate * 8, 28);
  b.writeUInt16LE(8, 32); b.writeUInt16LE(32, 34); b.write('data', 36); b.writeUInt32LE(n * 8, 40);
  for (let i = 0; i < n; i++) { b.writeFloatLE(L[i], 44 + i * 8); b.writeFloatLE(R[i], 48 + i * 8); }
  return b;
}
function render(c) {
  const rate = c.rate, N = Math.round(c.seconds * rate), B = c.block;
  const host = new Host(wasm, rate);
  host.message({ t: 'active', pl: c.pl });
  if (c.pl === 'F') host.message({ t: 'source', src: c.source });
  for (const [k, v] of Object.entries(c.roles)) host.message({ t: 'role', pl: c.pl, role: nowRole(c.pl, +k), v });
  for (const [k, v] of Object.entries(c.rolesP || {})) host.message({ t: 'role', pl: 'P', role: +k, v });
  if (c.transport) host.message(Object.assign({ t: 'transport' }, c.transport));
  const target = c.notesTo || c.pl;
  let id = 1;
  for (const [pitch, start, len, vel] of c.notes) {
    const nid = id++;
    host.message({ t: 'on', pl: target, pitch, id: nid, vel, frame: Math.round(start * rate) });
    host.message({ t: 'off', pl: target, pitch, id: nid, frame: Math.round((start + len) * rate) });
  }
  for (const [pitch, at, p] of c.pressure || []) host.message({ t: 'press', pl: target, pitch, id: 1 + c.notes.findIndex(x => x[0] === pitch), p, frame: Math.round(at * rate) });
  // timed messages (perf, role, reset): applied before the render call that contains their time
  const perf = [0, 0, 0];
  const timed = [];
  for (const [at, m] of c.perf || []) timed.push([Math.round(at * rate), () => {
    if ('bend' in m) perf[0] = m.bend; if ('mod' in m) perf[1] = m.mod; if ('chp' in m) perf[2] = m.chp;
    host.message({ t: 'perf', pl: target, bend: perf[0], mod: perf[1], chp: perf[2] });
  }]);
  for (const [at, m] of c.at || []) timed.push([Math.round(at * rate), () => host.message(m)]);
  timed.sort((a, b) => a[0] - b[0]);
  let input = null;
  if (c.input) {
    const w = readWav(path.join(IN, `${c.input}${c.input === 'nan' ? 48000 : rate}.wav`));
    if (w.rate !== rate) throw new Error(`${c.id}: input rate ${w.rate} != ${rate}`);
    input = w.ch;
  }
  const L = new Float32Array(N), R = new Float32Array(N), msgs = [];
  for (let p = 0; p < N; p += B) {
    const n = Math.min(B, N - p);
    while (timed.length && timed[0][0] < p + n) timed.shift()[1]();
    const l = new Float32Array(n), r = new Float32Array(n);
    let inp = null;
    if (input) inp = [input[0].subarray(p, p + n), input[1].subarray(p, p + n)];
    host.process(l, r, n, inp);
    L.set(l, p); R.set(r, p);
    for (const m of host.out) msgs.push(Object.assign({ at: p }, m));
    host.out.length = 0;
  }
  return { wav: wavBytes(rate, L, R), msgs: Buffer.from(JSON.stringify(msgs) + '\n') };
}

// ---- run
const caseText = Buffer.from(cases.map(c => JSON.stringify(c)).join('\n') + '\n');
// The corpus keeps the baseline's names (plugins/tests/renamed.py): each case's ID there, and the
// case list as the baseline's under the current names.
const MAP = path.join(repo, 'plugins/tests/renamed.py');
const baseIds = execFileSync('python3', ['-I', MAP, 'old'], { input: cases.map(c => c.id).join('\n') + '\n' }).toString().split('\n');
const baseId = new Map(cases.map((c, i) => [c.id, baseIds[i]]));
let status = 0;
if (CAPTURE) {
  if (fs.existsSync(C)) { console.log(`${C} exists: refusing to overwrite a baseline corpus`); process.exit(2); }
  fs.mkdirSync(path.join(C, 'wav'), { recursive: true });
  fs.copyFileSync(wasmPath, path.join(C, 'mi.wasm')); fs.copyFileSync(worklet, path.join(C, 'engine-worklet.js'));
  fs.writeFileSync(path.join(C, 'cases.jsonl'), execFileSync('python3', ['-I', MAP, 'old'], { input: caseText }));
} else {
  if (!fs.existsSync(path.join(C, 'wav'))) { console.log(`no baseline corpus in ${C} (see ${BASE}/README.md)`); process.exit(2); }
  // (without the removed page-1 fallback's cases, which a corpus captured before 2026-12-27 has)
  const baseCases = execFileSync('python3', ['-I', MAP, 'text', path.join(C, 'cases.jsonl')]).toString().replace(/^\{"id":"[a-z]+-patch-.*\n/gm, '');
  if (baseCases !== caseText.toString()) { console.log('FAIL: the case list differs from the baseline\'s (cases.jsonl): the harness changed after capture'); status = 1; }
}
console.log(`web engine: ${wasmPath}\nworklet:    ${worklet}\nbaseline:   ${C}\n${cases.length} cases`);
const byArea = {};
let same = 0, diff = 0, expected = 0;
const EXPECTED = new Map(fs.readFileSync(path.join(repo, 'plugins/tests/bitidentity_expected.txt'), 'utf8').split('\n')
  .filter(l => l.trim() && !l.startsWith('#')).map(l => { const i = l.indexOf(' '); return [l.slice(0, i), l.slice(i + 1)]; }));
for (const c of cases) {
  let out;
  try { out = render(c); } catch (e) { out = { wav: Buffer.from('ERROR ' + e.message), msgs: Buffer.alloc(0) }; }
  const a = byArea[c.area] = byArea[c.area] || [0, 0];
  if (CAPTURE) {
    if (out.wav.toString('ascii', 0, 5) === 'ERROR') { console.log(`FAIL capture ${c.id}: ${out.wav}`); status = 1; }
    fs.writeFileSync(path.join(C, 'wav', baseId.get(c.id) + '.wav'), out.wav); fs.writeFileSync(path.join(C, 'wav', baseId.get(c.id) + '.msgs.json'), out.msgs);
    a[0]++; continue;
  }
  const bw = path.join(C, 'wav', baseId.get(c.id) + '.wav'), bm = path.join(C, 'wav', baseId.get(c.id) + '.msgs.json');
  const okW = fs.existsSync(bw) && fs.readFileSync(bw).equals(out.wav), okM = fs.existsSync(bm) && fs.readFileSync(bm).equals(out.msgs);
  const why = EXPECTED.get(c.id);
  if (okW && okM) { same++; a[0]++; if (why) { status = 1; console.log(`FAIL: ${c.id} is listed as expected to differ but is identical (bitidentity_expected.txt)`); } }
  else if (why && okM && fs.existsSync(bw)) { expected++; console.log(`differs as expected: ${c.id} (${why})`); }
  else {
    diff++; a[1]++; status = 1;
    console.log(`DIFFERS: ${c.id} (${okW ? '' : 'audio '}${okM ? '' : 'messages'}) ${JSON.stringify(c)}`);
    if (process.env.KEEP) { fs.mkdirSync(process.env.KEEP, { recursive: true }); fs.writeFileSync(path.join(process.env.KEEP, c.id + '.wav'), out.wav); }
  }
}
console.log(CAPTURE ? 'captured, by area:' : 'by area (identical / different):');
for (const [k, [s, d]] of Object.entries(byArea)) console.log(`  ${k.padEnd(28)} ${String(s).padStart(4)}${CAPTURE ? '' : ' / ' + d}`);
if (!CAPTURE) console.log(`corpus: ${same} identical, ${diff} different, ${expected} differing as expected (of ${cases.length})`);
console.log(`time: ${((Date.now() - t0) / 1000).toFixed(0)} s`);
console.log(CAPTURE ? `captured into ${C} (status ${status})` : status ? 'RESULT: DIFFERENCES (see above)'
  : expected ? `RESULT: bit-identical to the baseline except as listed above: ${expected} renders differing as bitidentity_expected.txt allows`
  : 'RESULT: bit-identical to the baseline');
process.exit(status);
