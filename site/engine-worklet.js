// SPDX-License-Identifier: MIT
// AudioWorklet that runs mi.wasm: the Plaits / Rings / Rings FX engines compiled from the same
// source as the Maschine+ plug-ins (see NOTES.md). No SharedArrayBuffer: the page talks to it
// through the port.
// Needs param-tables.js loaded first (the page adds it to the worklet before this file; in Node
// it is required): the knobs' defaults come from the plug-ins' own tables.
//
// Messages in (port):
//   {t:'init', wasm:ArrayBuffer}
//   {t:'role', pl:'P'|'R'|'F', role, v}          a knob's plain value (engine role)
//   {t:'roles', pl, values:[...]}                 all roles at once
//   {t:'active', pl}                              which plug-in plays (only it is computed)
//   {t:'source', src:'loop'|'pv'|'mic'|'samples'|'none'}   Rings FX input ('mic'/'samples': the node's audio input)
//   {t:'perf', pl, bend, mod, chp}                pitch bend -1..1, touch strip 0..1, channel pressure 0..1
//   {t:'on'|'off'|'press', pl, pitch, id, vel|p, frame?}   notes; frame = absolute sample (tests), else now
//   {t:'transport', playing, bpm}
//   {t:'reset', pl}
//   {t:'ping', n}                                 answered with {t:'pong', n} (all earlier messages are applied)
// Messages out: {t:'ready'} · {t:'voice', id, voice} · {t:'strum', pl, voice, poly, src} · {t:'stats', load, peak, midi}
"use strict";

// The plug-ins' parameter tables (param-tables.js, generated from the plug-ins' exported tables).
// In the browser the page loads param-tables.js into the worklet scope first; in Node it is required.
const TABLES = (typeof module !== 'undefined' && module.exports) ? require('./param-tables.js') : globalThis.LAB_PARAM_TABLES;
const SLUG = { P: 'plaits', R: 'rings', F: 'rings-fx' };
// Engine inputs (roles) that no knob of that plug-in drives, so its table doesn't carry them: the
// engines' own defaults (kRoleDefaults in ResonatorEngine.h). Rings has no Note/Input/Mix/Fine,
// Strum or Pitch Hold knob; Rings FX has no Velocity, Pressure, Vel Target, Tune, Pitch or Note Base.
const NO_KNOB = {
  P: {},
  R: { 11: 36, 12: 0, 13: 1, 14: 0, 28: 0, 29: 8.5 / 34, 51: 1 },
  F: { 6: .6, 7: .4, 8: 0, 9: 0, 25: 0, 26: 48 },
};
// Each role's starting value, by role number: the default of the knob that drives it, else NO_KNOB.
function roleDefaults(pl) {
  const d = [];
  for (const row of TABLES[SLUG[pl]].params) d[row.role] = row.default;
  for (const role in NO_KNOB[pl]) d[role] = NO_KNOB[pl][role];
  for (let i = 0; i < d.length; i++) if (d[i] === undefined) throw new Error(`role ${i} of ${pl} has no default`);
  return d;
}
const DEFAULTS = { P: roleDefaults('P'), R: roleDefaults('R'), F: roleDefaults('F') };   // 54, 52, 52 roles

class Host {
  constructor(bytes, rate) {
    const module = new WebAssembly.Module(bytes);
    let mem = null;
    const wasi = {
      fd_write: (fd, iov, n, out) => { new DataView(mem.buffer).setUint32(out, 0, true); return 0; },
      fd_close: () => 0,
      fd_seek: () => 0,
      clock_time_get: (id, prec, out) => {
        const ns = BigInt(Math.round((Date.now() % 1e9) * 1e6));
        new DataView(mem.buffer).setBigUint64(out, ns, true);
        return 0;
      },
      proc_exit: () => { throw new Error('wasm exit'); },
    };
    const imports = {};
    for (const imp of WebAssembly.Module.imports(module)) {
      imports[imp.module] = imports[imp.module] || {};
      if (imp.kind === 'function') imports[imp.module][imp.name] = wasi[imp.name] || (() => 0);
    }
    const inst = new WebAssembly.Instance(module, imports);
    this.x = inst.exports;
    mem = this.x.memory;
    this.mem = mem;
    this.x._initialize();
    this.rate = rate;
    this.h = { P: this.x.pv_new(rate), R: this.x.rr_new(rate, 0), F: this.x.rr_new(rate, 1) };
    this.roles = {};
    for (const k of ['P', 'R', 'F']) this.roles[k] = Float32Array.from(DEFAULTS[k]);
    this.perf = { P: [0, 0, 0], R: [0, 0, 0], F: [0, 0, 0] };
    this.active = 'P';
    this.source = 'loop';
    this.events = [];
    this.frame = 0;          // absolute sample count
    this.transport = { playing: false, bpm: 120, ppq: 0 };
    this.strums = { R: 0, F: 0 };
    this.out = [];           // messages to post
    this.drums = new Drums(rate);
  }

  f32(ptr, n) { return new Float32Array(this.mem.buffer, ptr, n); }
  i32(ptr, n) { return new Int32Array(this.mem.buffer, ptr, n); }

  message(m) {
    switch (m.t) {
      case 'role': this.roles[m.pl][m.role] = m.v; break;
      case 'roles': this.roles[m.pl].set(m.values); break;
      case 'active':
        if (m.pl !== this.active) this.allOff(this.active);
        this.active = m.pl;
        break;
      case 'source':
        if (m.src !== this.source && this.source === 'pv') this.allOff('P');
        this.source = m.src;
        break;
      case 'perf': this.perf[m.pl] = [m.bend, m.mod, m.chp]; break;
      case 'transport':
        if (m.playing && !this.transport.playing) this.transport.ppq = 0;   // start from bar 1
        this.transport.playing = !!m.playing;
        if (m.bpm) this.transport.bpm = m.bpm;
        break;
      case 'reset':   // as the plug-ins' resetDsp(): roles first, then the engine
        this.begin(m.pl);
        if (m.pl === 'P') this.x.pv_reset(this.h.P); else this.x.rr_reset(this.h[m.pl]);
        break;
      case 'on': case 'off': case 'press': case 'alloff':
        this.events.push(Object.assign({ frame: m.frame == null ? -1 : m.frame }, m));
        break;
    }
  }

  allOff(pl) { if (pl === 'P') this.x.pv_all_off(this.h.P); }

  apply(e) {
    const x = this.x, pl = e.pl;
    if (e.t === 'alloff') { this.allOff(pl); return; }
    if (pl === 'P') {
      const h = this.h.P;
      if (e.t === 'on') { const v = x.pv_note_on(h, e.pitch, e.id, e.vel); this.out.push({ t: 'voice', id: e.id, voice: v }); }
      else if (e.t === 'off') x.pv_note_off(h, e.pitch, e.id);
      else x.pv_poly_pressure(h, e.pitch, e.id, e.p);
    } else {
      const h = this.h[pl];
      if (e.t === 'on') x.rr_note_on(h, e.pitch, e.vel);
      else if (e.t === 'off') x.rr_note_off(h, e.pitch);
      else x.rr_poly_pressure(h, e.pitch, e.p);
    }
  }

  begin(pl) {
    const x = this.x, h = this.h[pl], r = this.roles[pl], p = this.perf[pl];
    if (pl === 'P') {
      for (let i = 0; i < r.length; i++) x.pv_set(h, i, r[i]);
      x.pv_perf(h, p[0], p[1], p[2]);
      x.pv_begin(h);
    } else {
      for (let i = 0; i < r.length; i++) x.rr_set(h, i, r[i]);
      x.rr_perf(h, p[0], p[1], p[2]);
      x.rr_begin(h);
    }
  }

  /// Renders n frames into L/R (Float32Arrays). `input` = [L, R] or null (mic).
  process(L, R, n, input) {
    const x = this.x, tr = this.transport;
    x.web_transport(1, tr.bpm, tr.playing ? 1 : 0, 1, tr.ppq, 4);
    const pl = this.active;
    const usePV = pl === 'P' || (pl === 'F' && this.source === 'pv');
    if (usePV) this.begin('P');
    if (pl !== 'P') this.begin(pl);
    // FX input for this block.
    let inL = null, inR = null;
    if (pl === 'F') {
      inL = this.f32(x.rr_in_l(this.h.F), n); inR = this.f32(x.rr_in_r(this.h.F), n);
      if (this.source === 'loop') this.drums.render(inL, inR, n, tr);
      else if ((this.source === 'mic' || this.source === 'samples') && input && input[0]) { inL.set(input[0].subarray(0, n)); inR.set((input[1] || input[0]).subarray(0, n)); }
      else if (this.source !== 'pv') { inL.fill(0); inR.fill(0); }
    }
    // Split the block at event times, as the plug-ins do (render up to the event, then apply it).
    const start = this.frame;
    let pos = 0;
    this.events.sort((a, b) => a.frame - b.frame);
    while (pos < n) {
      let until = n;
      while (this.events.length) {
        const e = this.events[0];
        const at = e.frame < 0 ? 0 : e.frame - start;
        if (at > pos) { until = Math.min(n, at); break; }
        this.events.shift();
        this.apply(e);
      }
      if (until > pos) this.renderSegment(pl, usePV, pos, until - pos);
      pos = until;
    }
    // Events at the very end of the block (frame == start + n) wait for the next block.
    // Output.
    if (pl === 'P') {
      L.set(this.f32(x.pv_out_l(this.h.P), n)); R.set(this.f32(x.pv_out_r(this.h.P), n));
    } else {
      L.set(this.f32(x.rr_out_l(this.h[pl]), n)); R.set(this.f32(x.rr_out_r(this.h[pl]), n));
      const s = this.i32(x.rr_status(this.h[pl]), 20);
      // one message per strum, oldest first (several can happen in one block: a chord)
      for (let k = Math.max(this.strums[pl], s[0] - 16); k < s[0]; k++)
        this.out.push({ t: 'strum', pl, voice: s[4 + (k % 16)], poly: s[1], midi: s[2] });
      this.strums[pl] = s[0];
    }
    this.frame += n;
    if (tr.playing) tr.ppq += n / this.rate * tr.bpm / 60;
  }

  renderSegment(pl, usePV, off, len) {
    const x = this.x;
    if (usePV) {
      x.pv_render(this.h.P, off, len);
      if (pl === 'F') {
        // Plaits into Rings FX: Plaits's output is the FX's audio input.
        const P = this.h.P, F = this.h.F;
        this.f32(x.rr_in_l(F) + off * 4, len).set(this.f32(x.pv_out_l(P) + off * 4, len));
        this.f32(x.rr_in_r(F) + off * 4, len).set(this.f32(x.pv_out_r(P) + off * 4, len));
      }
    }
    if (pl !== 'P') x.rr_render(this.h[pl], off, len);
  }
}

// The built-in drum loop for Rings FX (synthesised here, not a sample): one bar of 16ths,
// locked to the page transport. Plays only while the transport runs.
class Drums {
  constructor(rate) {
    this.rate = rate; this.step = -1; this.seed = 22222;
    this.k = { t: 1e9 }; this.s = { t: 1e9 }; this.h = { t: 1e9, open: false };
    this.kph = 0; this.hp = 0; this.hpx = 0; this.sn = 0;
  }
  noise() { let s = this.seed; s ^= s << 13; s ^= s >>> 17; s ^= s << 5; this.seed = s >>> 0; return (this.seed / 4294967296) * 2 - 1; }
  render(L, R, n, tr) {
    const KICK = [1, 0, 0, 0, 0, 0, .7, 0, 1, 0, .5, 0, 0, 0, 0, 0];
    const SNARE = [0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, .25, 1, 0, 0, .35];
    const HAT = [.6, .25, .9, .25, .6, .25, .9, .3, .6, .25, .9, .25, .6, .25, 1, .3];
    const dt = 1 / this.rate;
    let ppq = tr.ppq;
    const dq = dt * tr.bpm / 60;
    for (let i = 0; i < n; i++) {
      if (tr.playing) {
        const step = Math.floor(ppq * 4) % 16;
        if (step !== this.step) {
          this.step = step;
          if (KICK[step]) this.k = { t: 0, a: KICK[step] };
          if (SNARE[step]) this.s = { t: 0, a: SNARE[step] };
          if (HAT[step]) this.h = { t: 0, a: HAT[step] * .5, open: step === 14 };
        }
        ppq += dq;
      } else this.step = -1;
      let y = 0;
      const k = this.k;
      if (k.t < .6) { const f = 48 + 110 * Math.exp(-k.t / .03); this.kph += f * dt; y += k.a * .9 * Math.sin(2 * Math.PI * this.kph) * Math.exp(-k.t / .22); k.t += dt; }
      const s = this.s;
      if (s.t < .4) { const nz = this.noise(); y += s.a * (.45 * nz * Math.exp(-s.t / .09) + .35 * Math.sin(2 * Math.PI * 185 * s.t) * Math.exp(-s.t / .06)); s.t += dt; }
      const h = this.h;
      if (h.t < .5) { const nz = this.noise(); const hp = nz - this.hpx; this.hpx = nz; y += h.a * .5 * hp * Math.exp(-h.t / (h.open ? .14 : .025)); h.t += dt; }
      L[i] = y * .7; R[i] = y * .7;
    }
  }
}

if (typeof registerProcessor === 'function') {
  class MiProcessor extends AudioWorkletProcessor {
    constructor() {
      super();
      this.host = null; this.pending = [];
      this.busy = 0; this.span = 0; this.peak = 0; this.lastStats = 0;
      this.clock = (typeof performance !== 'undefined' && performance.now) ? () => performance.now() : () => Date.now();
      this.port.onmessage = (ev) => {
        const m = ev.data;
        if (m.t === 'init') {
          try { this.host = new Host(m.wasm, sampleRate); for (const p of this.pending) this.host.message(p); this.pending = []; this.port.postMessage({ t: 'ready', rate: sampleRate, latency: this.host.x.rr_latency(this.host.h.F) }); }
          catch (e) { this.port.postMessage({ t: 'error', msg: String(e && e.message || e) }); }
          return;
        }
        if (m.t === 'ping') { this.port.postMessage({ t: 'pong', n: m.n }); return; }
        if (this.host) this.host.message(m); else this.pending.push(m);
      };
    }
    process(inputs, outputs) {
      const out = outputs[0];
      if (!this.host || !out || out.length < 1) return true;
      const t0 = this.clock();
      const L = out[0], R = out[1] || out[0];
      try { this.host.process(L, R, L.length, inputs[0]); }
      catch (e) { this.port.postMessage({ t: 'error', msg: String(e && e.message || e) }); this.host = null; return true; }
      for (let i = 0; i < L.length; i++) { const a = Math.max(Math.abs(L[i]), Math.abs(R[i])); if (a > this.peak) this.peak = a; }
      this.busy += this.clock() - t0; this.span += L.length / sampleRate * 1000;
      for (const m of this.host.out) this.port.postMessage(m);
      this.host.out.length = 0;
      if (this.span >= 250) {
        this.port.postMessage({ t: 'stats', load: this.busy / this.span, peak: this.peak, frame: this.host.frame, ppq: this.host.transport.ppq });
        this.busy = this.span = this.peak = 0;
      }
      return true;
    }
  }
  registerProcessor('mi-engines', MiProcessor);
}
if (typeof module !== 'undefined') module.exports = { Host };
