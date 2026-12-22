// SPDX-License-Identifier: MIT
//
// Clowns and Clowns FX for the page: the C ABI that engine-worklet.js calls, like the rr_* functions
// of web_glue.cpp (same names after the prefix, same arguments), around the plug-ins' own engine
// (plugins/plugins/clowns). What ClownsPlugin.cpp does, minus VST3.

#include "ClownsEngine.h"

#include "engine/DryWetMix.h"
#include "engine/RateAdapter.h"

#include <algorithm>

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

namespace {

constexpr int kMaxFrames = 1024;   // as web_glue.cpp
lab::mi::Transport gTransport;

struct CL
{
    explicit CL(bool fx) : engine(fx), effect(fx) {}
    clowns::Engine engine;
    bool effect;
    lab::mi::GeneratorAdapter<clowns::Engine::kBlock, clowns::Engine::kRate> instrument;
    lab::mi::ProcessorAdapter<clowns::Engine::kBlock, clowns::Engine::kRate> processor;
    float inL[kMaxFrames], inR[kMaxFrames], outL[kMaxFrames], outR[kMaxFrames];
    int status[2];
};

} // namespace

EXPORT(cl_transport) void cl_transport(int tempoValid, double tempo, int playing, int positionValid, double ppq, double barQuarters)
{
    gTransport.tempoValid = tempoValid != 0;
    gTransport.tempo = tempo;
    gTransport.playing = playing != 0;
    gTransport.positionValid = positionValid != 0;
    gTransport.ppq = ppq;
    gTransport.barQuarters = barQuarters;
}
EXPORT(cl_new) CL *cl_new(double rate, int effect)
{
    CL *h = new CL(effect != 0);
    if (h->effect)
        h->processor.prepare(rate);
    else
        h->instrument.prepare(rate);
    return h;
}
EXPORT(cl_reset) void cl_reset(CL *h)
{
    h->engine.reset();
    if (h->effect)
        h->processor.reset();
    else
        h->instrument.reset();
}
EXPORT(cl_set) void cl_set(CL *h, int role, float value)
{
    if (role >= 0 && role < clowns::kNumRoles)
        h->engine.setRole(static_cast<clowns::Role>(role), value);
}
EXPORT(cl_perf) void cl_perf(CL *h, float bend, float modWheel, float channelPressure)
{
    h->engine.setPitchBend(bend);
    h->engine.setModWheel(modWheel);
    h->engine.setChannelPressure(channelPressure);
}
EXPORT(cl_begin) void cl_begin(CL *h) { h->engine.setTransport(gTransport); }
EXPORT(cl_note_on) void cl_note_on(CL *h, int pitch, float velocity) { h->engine.noteOn(pitch, velocity); }
EXPORT(cl_note_off) void cl_note_off(CL *h, int pitch) { h->engine.noteOff(pitch); }
EXPORT(cl_poly_pressure) void cl_poly_pressure(CL *h, int pitch, float p) { h->engine.polyPressure(pitch, p); }
EXPORT(cl_all_off) void cl_all_off(CL *h) { h->engine.allNotesOff(); }
EXPORT(cl_in_l) float *cl_in_l(CL *h) { return h->inL; }
EXPORT(cl_in_r) float *cl_in_r(CL *h) { return h->inR; }
EXPORT(cl_out_l) float *cl_out_l(CL *h) { return h->outL; }
EXPORT(cl_out_r) float *cl_out_r(CL *h) { return h->outR; }
/// Renders `frames` at `offset` within the in/out buffers.
EXPORT(cl_render) void cl_render(CL *h, int offset, int frames)
{
    offset = std::clamp(offset, 0, kMaxFrames);
    frames = std::clamp(frames, 0, kMaxFrames - offset);
    float *outL = h->outL + offset, *outR = h->outR + offset;
    if (!h->effect) {
        h->instrument.pull(outL, outR, frames, [h](float *l, float *r) { h->engine.process(nullptr, nullptr, l, r); });
        return;
    }
    lab::mi::copyFiniteOrZero(h->inL + offset, h->inL + offset, frames);
    lab::mi::copyFiniteOrZero(h->inR + offset, h->inR + offset, frames);
    h->processor.process(h->inL + offset, h->inR + offset, outL, outR, frames,
                         [h](const float *l, const float *r, float *ol, float *orr) { h->engine.process(l, r, ol, orr); });
}
/// [Trigs so far, 1 while the sound is held (the module's Freeze light)]
EXPORT(cl_status) int *cl_status(CL *h)
{
    h->status[0] = static_cast<int>(h->engine.trigs());
    h->status[1] = h->engine.frozen();
    return h->status;
}
EXPORT(cl_latency) int cl_latency(CL *h) { return h->effect ? h->processor.latencySamples() : 0; }
