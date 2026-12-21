// SPDX-License-Identifier: MIT
//
// The C ABI the page's AudioWorklet calls. It does what the VST3 plug-in classes do
// (PVoicePlugin.cpp, ResonatorPlugin.cpp) around the same engines, minus VST3:
//   - roles are set from plain values (the page's knobs) once per render call,
//   - transport is set once per render call, before that call's notes,
//   - the GeneratorAdapter / ProcessorAdapter (RateAdapter.h, SpeexDSP) convert 48 kHz <-> the
//     context's rate exactly as in the plug-ins,
//   - R-Res FX: Mix with the dry signal delayed by the adapter's latency (copied from
//     ResonatorPlugin.cpp render(); the plug-in keeps it in its VST3 class, so it is forked here).
//
// Memory: every allocation is zero-filled (operator new below), so engine state never starts
// from leftovers, whatever the engines' constructors leave uninitialised (review finding,
// 2026-12-18: `new VoiceState[...]` / `new PartState` are default-initialised).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <vector>

#define private public   // read-only access to the voice allocator for the page's diagrams
#include "PVoiceEngine.h"
#include "ResonatorEngine.h"
#undef private
#include "RateAdapter.h"

namespace pvoice { void webFlushDenormals(Engine &engine); }   // web_pvoice.cpp

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

// ---------- zero-filled allocation ----------
void *operator new(size_t n) { void *p = std::calloc(1, n ? n : 1); if (!p) std::abort(); return p; }
void *operator new[](size_t n) { return operator new(n); }
void *operator new(size_t n, std::align_val_t a)
{
    const size_t al = static_cast<size_t>(a);
    void *p = std::aligned_alloc(al, (n + al - 1) / al * al);
    if (!p) std::abort();
    std::memset(p, 0, n);
    return p;
}
void *operator new[](size_t n, std::align_val_t a) { return operator new(n, a); }
void operator delete(void *p) noexcept { std::free(p); }
void operator delete[](void *p) noexcept { std::free(p); }
void operator delete(void *p, size_t) noexcept { std::free(p); }
void operator delete[](void *p, size_t) noexcept { std::free(p); }
void operator delete(void *p, std::align_val_t) noexcept { std::free(p); }
void operator delete[](void *p, std::align_val_t) noexcept { std::free(p); }
void operator delete(void *p, size_t, std::align_val_t) noexcept { std::free(p); }
void operator delete[](void *p, size_t, std::align_val_t) noexcept { std::free(p); }

namespace {

constexpr int kMaxFrames = 1024;   // one render call; the worklet calls with <= 128

lab::mi::Transport gTransport;

// Flush denormals: wasm has no FTZ mode. The engines were written for an FPU with FTZ
// (Cortex-M4, and the plug-ins set it); here denormals only cost time, not sound.

struct PV
{
    pvoice::Engine engine;
    lab::mi::GeneratorAdapter<pvoice::Engine::kBlock> adapter;
    float outL[kMaxFrames], outR[kMaxFrames];
    int status[3 * pvoice::kMaxVoices + 1];
};

struct RR
{
    explicit RR(bool fx) : engine(fx), effect(fx) {}
    resonator::Engine engine;
    bool effect;
    lab::mi::GeneratorAdapter<resonator::Engine::kBlock> instrument;
    lab::mi::ProcessorAdapter<resonator::Engine::kBlock> processor;
    float inL[kMaxFrames], inR[kMaxFrames], outL[kMaxFrames], outR[kMaxFrames];
    std::vector<float> dryL, dryR;
    size_t dryPos = 0;
    float mix = 1.f, mixCoefficient = 1.f;
    bool mixSnap = true;
    int status[4 + 16];
};

} // namespace

// ---------- shared ----------
EXPORT(web_transport) void web_transport(int tempoValid, double tempo, int playing, int positionValid, double ppq,
                                         double barQuarters)
{
    gTransport.tempoValid = tempoValid != 0;
    gTransport.tempo = tempo;
    gTransport.playing = playing != 0;
    gTransport.positionValid = positionValid != 0;
    gTransport.ppq = ppq;
    gTransport.barQuarters = barQuarters;
}

// ---------- P-Voice ----------
EXPORT(pv_new) PV *pv_new(double rate)
{
    PV *h = new PV();
    h->adapter.prepare(rate);
    h->engine.reset();   // as setActive(): roles are the defaults until the page sets them
    h->adapter.reset();
    return h;
}
EXPORT(pv_reset) void pv_reset(PV *h) { h->engine.reset(); h->adapter.reset(); }
EXPORT(pv_set) void pv_set(PV *h, int role, float value)
{
    if (role >= 0 && role < pvoice::kNumRoles)
        h->engine.setRole(static_cast<pvoice::Role>(role), value);
}
EXPORT(pv_perf) void pv_perf(PV *h, float bend, float modWheel, float channelPressure)
{
    h->engine.setPitchBend(bend);
    h->engine.setModWheel(modWheel);
    h->engine.setChannelPressure(channelPressure);
}
EXPORT(pv_begin) void pv_begin(PV *h) { h->engine.setTransport(gTransport); }
/// Returns the voice the note went to (-1 if none).
EXPORT(pv_note_on) int pv_note_on(PV *h, int pitch, int id, float velocity)
{
    h->engine.noteOn(pitch, id, velocity);
    return h->engine.allocator_.findVoice(pitch, id);
}
EXPORT(pv_note_off) void pv_note_off(PV *h, int pitch, int id) { h->engine.noteOff(pitch, id); }
EXPORT(pv_poly_pressure) void pv_poly_pressure(PV *h, int pitch, int id, float p) { h->engine.polyPressure(pitch, id, p); }
EXPORT(pv_all_off) void pv_all_off(PV *h) { h->engine.allNotesOff(); }
/// Renders `frames` at `offset` within the out buffers.
EXPORT(pv_render) void pv_render(PV *h, int offset, int frames)
{
    offset = std::clamp(offset, 0, kMaxFrames);
    frames = std::clamp(frames, 0, kMaxFrames - offset);
    auto render = [h](float *l, float *r) {
        h->engine.render(l, r);
        pvoice::webFlushDenormals(h->engine);
    };
    h->adapter.pull(h->outL + offset, h->outR + offset, frames, render);
}
EXPORT(pv_out_l) float *pv_out_l(PV *h) { return h->outL; }
EXPORT(pv_out_r) float *pv_out_r(PV *h) { return h->outR; }
/// [active voices, then per voice: gate, sounding, pitch]
EXPORT(pv_status) int *pv_status(PV *h)
{
    auto &a = h->engine.allocator_;
    h->status[0] = a.activeVoices();
    for (int i = 0; i < pvoice::kMaxVoices; ++i) {
        h->status[1 + 3 * i] = a.voices_[i].gate;
        h->status[2 + 3 * i] = a.voices_[i].sounding;
        h->status[3 + 3 * i] = a.voices_[i].pitch;
    }
    return h->status;
}

// ---------- R-Res / R-Res FX ----------
EXPORT(rr_new) RR *rr_new(double rate, int effect)
{
    RR *h = new RR(effect != 0);
    if (h->effect) {
        h->processor.prepare(rate);
        const size_t delay = static_cast<size_t>(h->processor.latencySamples());
        h->dryL.assign(delay + 1, 0.f);
        h->dryR.assign(delay + 1, 0.f);
        h->mixCoefficient = 1.f - std::exp(-1.f / (resonator::kMixSmoothingSeconds * static_cast<float>(rate)));
    } else {
        h->instrument.prepare(rate);
    }
    if (h->effect)   // R-Res FX's Polyphony row defaults to 1 (ResonatorParams.h)
        h->engine.setRole(resonator::kRolePolyphony, 1.f);
    h->engine.reset();
    h->processor.reset();
    h->instrument.reset();
    return h;
}
EXPORT(rr_reset) void rr_reset(RR *h)
{
    h->engine.reset();
    if (h->effect) {
        h->processor.reset();
        std::fill(h->dryL.begin(), h->dryL.end(), 0.f);
        std::fill(h->dryR.begin(), h->dryR.end(), 0.f);
        h->dryPos = 0;
        h->mixSnap = true;
    } else {
        h->instrument.reset();
    }
}
EXPORT(rr_set) void rr_set(RR *h, int role, float value)
{
    if (role >= 0 && role < resonator::kNumRoles)
        h->engine.setRole(static_cast<resonator::Role>(role), value);
}
EXPORT(rr_perf) void rr_perf(RR *h, float bend, float modWheel, float channelPressure)
{
    h->engine.setPitchBend(bend);
    h->engine.setModWheel(modWheel);
    h->engine.setChannelPressure(channelPressure);
}
EXPORT(rr_begin) void rr_begin(RR *h) { h->engine.setTransport(gTransport); }
EXPORT(rr_note_on) void rr_note_on(RR *h, int pitch, float velocity) { h->engine.noteOn(pitch, velocity); }
EXPORT(rr_note_off) void rr_note_off(RR *h, int pitch) { h->engine.noteOff(pitch); }
EXPORT(rr_poly_pressure) void rr_poly_pressure(RR *h, int pitch, float p) { h->engine.polyPressure(pitch, p); }
EXPORT(rr_in_l) float *rr_in_l(RR *h) { return h->inL; }
EXPORT(rr_in_r) float *rr_in_r(RR *h) { return h->inR; }
EXPORT(rr_out_l) float *rr_out_l(RR *h) { return h->outL; }
EXPORT(rr_out_r) float *rr_out_r(RR *h) { return h->outR; }
/// Renders `frames` at `offset` within the in/out buffers (so the worklet can split a block at
/// event times, like the plug-ins do).
EXPORT(rr_render) void rr_render(RR *h, int offset, int frames)
{
    offset = std::clamp(offset, 0, kMaxFrames);
    frames = std::clamp(frames, 0, kMaxFrames - offset);
    float *outL = h->outL + offset, *outR = h->outR + offset;
    if (!h->effect) {
        h->instrument.pull(outL, outR, frames, [h](float *l, float *r) { h->engine.process(nullptr, nullptr, l, r); });
        return;
    }
    // Non-finite input samples become 0, as ResonatorPlugin.cpp render() (REVIEW4).
    for (int k = offset; k < offset + frames; ++k) {
        if (!std::isfinite(h->inL[k])) h->inL[k] = 0.f;
        if (!std::isfinite(h->inR[k])) h->inR[k] = 0.f;
    }
    const float *inL = h->inL + offset, *inR = h->inR + offset;
    h->processor.process(inL, inR, outL, outR, frames,
                         [h](const float *l, const float *r, float *ol, float *orr) { h->engine.process(l, r, ol, orr); });
    // Mix (ResonatorPlugin.cpp render(), unchanged logic).
    const float target = std::clamp(h->engine.role(resonator::kRoleMix), 0.f, 1.f);
    if (h->mixSnap)
        h->mix = target;
    h->mixSnap = false;
    const size_t length = h->dryL.size();
    for (int s = 0; s < frames; ++s) {
        h->dryL[h->dryPos] = inL[s];
        h->dryR[h->dryPos] = inR[s];
        const size_t read = (h->dryPos + 1) % length;
        h->dryPos = read;
        h->mix += h->mixCoefficient * (target - h->mix);
        outL[s] = h->mix * outL[s] + (1.f - h->mix) * h->dryL[read];
        outR[s] = h->mix * outR[s] + (1.f - h->mix) * h->dryR[read];
    }
}
/// [strum count, polyphony, MIDI key held, 0, then the voices of the last 16 strums (index = count % 16)]
EXPORT(rr_status) int *rr_status(RR *h)
{
    const unsigned n = h->engine.webStrums();
    h->status[0] = static_cast<int>(n);
    h->status[1] = h->engine.webPolyphony();
    h->status[2] = h->engine.webMidiHeld();   // a MIDI key held (spec v1.5: no MIDI-seen state)
    h->status[3] = 0;
    for (unsigned i = 0; i < 16; ++i)
        h->status[4 + i] = h->engine.webStrumVoice(i);
    return h->status;
}
EXPORT(rr_latency) int rr_latency(RR *h) { return h->effect ? h->processor.latencySamples() : 0; }
