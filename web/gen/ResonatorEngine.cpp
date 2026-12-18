// SPDX-License-Identifier: MIT

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <new>
#define private public   // WEB: read rings::Part::active_voice_ (access only, no layout change)
#include "ResonatorEngine.h"

#include "rings/dsp/dsp.h"
#include "rings/dsp/part.h"
#include "rings/dsp/string_synth_part.h"
#include "rings/dsp/strummer.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>

namespace resonator {

namespace {

// cv_scaler.cc channel_settings_: every pot has lp_coefficient 0.01, applied once per block.
float smoothingCoefficient(int role)
{
    switch (role) {
    case kRoleStructure:
    case kRoleBrightness:
    case kRoleDamping:
    case kRolePosition:
    case kRoleTune:        // FREQUENCY pot (then quantized with hysteresis, as with V/OCT patched)
    case kRoleNote:        // FREQUENCY pot (V/OCT unpatched: continuous)
    case kRoleFine:
    case kRoleInputGain:   // not a pot on the module; smoothed like one
        return 0.01f;
    default: return 1.f;
    }
}

constexpr float kPerformanceSmoothing = 0.01f;   // pressure, CC1: like a hand on the pot
constexpr float kNoiseGateThreshold = 0.00003f;  // rings.cc

} // namespace

struct Engine::PartState
{
    rings::Part part;
    rings::StringSynthPart synth;
    rings::Strummer strummer;
    uint16_t reverb[32768];   // rings.cc: reverb_buffer[32768], shared by part and synth
    int32_t chord = 0;        // cv_scaler.cc chord_ (hysteresis state)
    int32_t transposeQ = 0;   // cv_scaler.cc transpose_ (hysteresis state)
    int modelId = -1, polyphony = -1;
    bool easterEgg = false;
    float in[Engine::kBlock];
};

// The firmware's rings::Part, StringSynthPart and Strummer are static globals, so they start as
// zero bytes, and their Init() relies on that (e.g. StringSynthPart::Init never sets
// group_[i].chord). `new PartState()` value-initializes (zero first), which gives the same start.
// Plain `new PartState` would leave recycled heap bytes there (review B1: crashes with a
// perturbed heap).
Engine::Engine(bool effect) : effect_(effect), p_(new PartState()), wanderRandom_(lab::mi::wanderSeed(this))
{
    std::copy(std::begin(kRoleDefaults), std::end(kRoleDefaults), targets_);
    std::copy(std::begin(kRoleDefaults), std::end(kRoleDefaults), smoothed_);
    reset();
}

Engine::~Engine() = default;

void Engine::reset()
{
    // The whole Rings as at power-up: zeroed, then rings.cc's Init() order. No old tails survive
    // a reset (setActive / setProcessing). No allocation: placement into the same memory.
    PartState *p = p_.get();
    p->~PartState();
    p = new (p) PartState();
    p->strummer.Init(0.01f, rings::kSampleRate / rings::kMaxBlockSize);
    p->part.Init(p->reverb);
    p->synth.Init(p->reverb);

    queueStart_ = queueCount_ = 0;
    callsSinceStrum_ = kSettleCalls;
    samplesSinceStrum_ = 1 << 20;
    midiSeen_ = false;
    inLevel_ = 0.f;
    std::fill(std::begin(notePressure_), std::end(notePressure_), 0.f);
    std::fill(std::begin(noteHeld_), std::end(noteHeld_), false);
    dcX_[0] = dcX_[1] = dcY_[0] = dcY_[1] = 0.f;
    wanderClock_.reset();
    snap_ = true;
}

void Engine::noteOn(int pitch, float velocity)
{
    // Queued: notes that arrive together each get their own strum (see process()). A full queue
    // (more than kStrumQueue notes in the same instant) drops the oldest waiting note.
    if (queueCount_ == kStrumQueue) {
        queueStart_ = (queueStart_ + 1) % kStrumQueue;
        --queueCount_;
    }
    queue_[(queueStart_ + queueCount_) % kStrumQueue] = QueuedNote{static_cast<float>(pitch), velocity};
    ++queueCount_;
    midiSeen_ = true;
    noteHeld_[pitch & 127] = true;
    notePressure_[pitch & 127] = 0.f;
}

void Engine::noteOff(int pitch)
{
    // Rings has no note-off: the strings ring on. Only the pressure bookkeeping ends.
    noteHeld_[pitch & 127] = false;
    notePressure_[pitch & 127] = 0.f;
}

void Engine::polyPressure(int pitch, float pressure)
{
    if (noteHeld_[pitch & 127])
        notePressure_[pitch & 127] = pressure;
}

void Engine::configure(int modelId, int polyphony)
{
    PartState &p = *p_;
    const bool easterEgg = modelId >= 6;
    const int model = easterEgg ? modelId - 6 : modelId;
    if (easterEgg != p.easterEgg) {
        // Part and StringSynthPart share the reverb memory (as in rings.cc). The firmware leaves it
        // as it is when the easter egg toggles; cleared here so that one cannot play the other's
        // leftovers. Then the newly selected one starts from Init(), as after power-up.
        std::memset(p.reverb, 0, sizeof(p.reverb));
        if (easterEgg)
            p.synth.Init(p.reverb);
        else
            p.part.Init(p.reverb);
        p.easterEgg = easterEgg;
        p.modelId = p.polyphony = -1;
    }
    // set_polyphony() re-initializes the resonators even when the value is the same: only on a
    // change, as the firmware's button handler does.
    if (polyphony != p.polyphony) {
        p.part.set_polyphony(polyphony);
        p.synth.set_polyphony(polyphony);
        p.polyphony = polyphony;
    }
    if (modelId != p.modelId) {
        p.part.set_model(static_cast<rings::ResonatorModel>(model));
        p.synth.set_fx(static_cast<rings::FxType>(model));
        p.modelId = modelId;
    }
}

void Engine::process(const float *inLeft, const float *inRight, float *outLeft, float *outRight)
{
    PartState &p = *p_;
    for (int r = 0; r < kNumRoles; ++r) {
        if (snap_)
            smoothed_[r] = targets_[r];   // exact: no glide after loading a state or a reset
        else
            smoothed_[r] += smoothingCoefficient(r) * (targets_[r] - smoothed_[r]);
    }
    float pressure = channelPressure_;
    for (int n = 0; n < 128; ++n)
        pressure = std::max(pressure, notePressure_[n]);
    pressureLp_ = snap_ ? pressure : pressureLp_ + kPerformanceSmoothing * (pressure - pressureLp_);
    modWheelLp_ = snap_ ? modWheel_ : modWheelLp_ + kPerformanceSmoothing * (modWheel_ - modWheelLp_);
    snap_ = false;

    const int maxModel = effect_ || !kPeaceInInstrument ? 5 : 11;
    const int modelId = std::clamp(static_cast<int>(std::lround(targets_[kRoleModel])), 0, maxModel);
    const int polyphony = std::clamp(static_cast<int>(std::lround(targets_[kRolePolyphony])), 1, rings::kMaxPolyphony);
    configure(modelId, polyphony);

    // Pots (cv_scaler.cc ATTENUVERT clamps), plus the performance controls the spec adds.
    const int velTarget = effect_ ? kVelOff : static_cast<int>(std::lround(targets_[kRoleVelTarget]));
    rings::Patch patch;
    patch.structure = std::clamp(smoothed_[kRoleStructure], 0.f, 0.9995f);
    patch.damping = std::clamp(smoothed_[kRoleDamping] + (effect_ ? 0.f : targets_[kRolePressure] * pressureLp_), 0.f, 1.f);
    patch.position = std::clamp(smoothed_[kRolePosition] + (effect_ ? 0.f : modWheelLp_), 0.f, 1.f);

    // Input.
    if (effect_) {
        const float gain = std::pow(10.f, smoothed_[kRoleInputGain] / 20.f);
        for (int s = 0; s < kBlock; ++s) {   // rings.cc noise gate, after the input gain
            const float sample = 0.5f * (inLeft[s] + inRight[s]) * gain;
            const float error = sample * sample - inLevel_;
            inLevel_ += error * (error > 0.0f ? 0.1f : 0.0001f);
            const float g = inLevel_ <= kNoiseGateThreshold ? (1.0f / kNoiseGateThreshold) * inLevel_ : 1.0f;
            p.in[s] = g * sample;
        }
    } else {
        // IN unpatched: the firmware zeroes it (DetectAudioNormalization). The Strike clicks are
        // added on top below, not gated: they are not an audio input of the module.
        std::fill(p.in, p.in + kBlock, 0.f);
    }

    // cv_scaler.cc CvScaler::Read with MIDI in place of the CVs.
    rings::PerformanceState ps;
    ps.internal_exciter = !effect_;
    ps.fm = std::clamp(bend_ * targets_[kRoleBendRange] + (effect_ ? smoothed_[kRoleFine] * 0.01f : 0.f), -48.f, 48.f);
    const bool onsets = effect_ && !midiSeen_;
    if (onsets) {
        // V/OCT and STRUM unpatched: tonic = FREQUENCY (continuous), note = 0, strum from onsets.
        ps.internal_note = true;
        ps.internal_strum = true;
        ps.tonic = smoothed_[kRoleNote];
        ps.note = 0.f;
    } else {
        // V/OCT and STRUM patched: tonic = quantized FREQUENCY reference, note = MIDI - tonic.
        const float reference = effect_ ? smoothed_[kRoleNote] : static_cast<float>(kTonicBase) + smoothed_[kRoleTune];
        const float hysteresis = reference - static_cast<float>(p.transposeQ) > 0.0f ? -0.3f : +0.3f;
        p.transposeQ = static_cast<int32_t>(std::floor(reference + hysteresis + 0.5f));
        ps.internal_note = false;
        ps.internal_strum = false;
        ps.tonic = static_cast<float>(p.transposeQ);
        ps.note = lastNote_ - ps.tonic;
    }
    ps.strum = false;
    // Chord from STRUCTURE, with the firmware's hysteresis (no STRUCTURE CV).
    const float chord = smoothed_[kRoleStructure] * static_cast<float>(rings::kNumChords - 1);
    const float chordHysteresis = chord - static_cast<float>(p.chord) > 0.0f ? -0.1f : +0.1f;
    p.chord = std::clamp(static_cast<int32_t>(chord + chordHysteresis + 0.5f), 0, rings::kNumChords - 1);
    ps.chord = p.chord;

    // rings.cc FillBuffer: the strummer first. With STRUM unpatched (R-Res FX without MIDI) it is
    // the firmware's onset detector, 10 ms inhibit included. MIDI strums don't go through it: the
    // owner asked that notes played together all strike (no 10 ms lockout between them).
    if (p.easterEgg)
        p.strummer.Process(nullptr, kBlock, &ps);
    else
        p.strummer.Process(p.in, kBlock, &ps);
    const bool onsetStrum = onsets && ps.strum;

    // Wander, which in Note mode restarts on every strum (a note, or a detected hit in the
    // effect). Nothing at all at 0 % (bit-identical to no Wander).
    const double blockSeconds = kBlock / 48000.0;
    const double wanderRate = targets_[kRoleWanderRate];
    const bool clockTick = wanderClock_.advance(blockSeconds, wanderRate);
    if (onsetStrum || (!onsets && queueCount_ > 0))
        wanderNote_.restart();
    const bool noteTick = wanderNote_.advance(blockSeconds, wanderRate);
    const float wander = targets_[kRoleWander] * targets_[kRoleWander];
    if (wander > 0.f) {
        const bool noteMode = std::lround(targets_[kRoleWanderClock]) == lab::mi::kWanderNote;
        const bool tick = noteMode ? noteTick : clockTick;
        const float phase = noteMode ? wanderNote_.phase() : wanderClock_.phase();
        const float steps = targets_[kRoleWanderSteps];
        patch.position = std::clamp(
            patch.position + wander * kWanderPositionDepth * wanderPosition_.process(tick, wanderRandom_, steps, phase), 0.f, 1.f);
        wanderBrightness_.process(tick, wanderRandom_, steps, phase);
    }
    const float brightnessBase = std::clamp(smoothed_[kRoleBrightness], 0.f, 1.f);
    const float wanderBrightness = wander > 0.f ? wander * kWanderBrightnessDepth * wanderBrightness_.output() : 0.f;

    // The DSP calls of this block. Normally one call of 24 samples, as the firmware. When MIDI
    // strums are waiting, Rings needs its note filter settled between two strums: on a strum,
    // Part (and StringSynthPart) freeze the voice that was sounding at NoteFilter::stable_note(),
    // which is the stable note delayed by 8 control steps (note_filter.h, 4 ms "edge avoidance" at
    // the firmware's 2 kHz control rate). A second strum fewer than 8 control steps after the first
    // would freeze the first new voice at the note from before the chord. So before a strum that
    // comes too soon, the block is cut into 1-sample calls until 8 control steps have passed
    // (8 samples, 0.17 ms), then the strum. A chord's notes start 9 samples (0.19 ms) apart. A
    // single note, or notes 4 ms or more apart, take the firmware's own 24-sample cadence.
    for (int s = 0; s < kBlock; ++s)   // WEB: denormal guard (no FTZ in wasm), -400 dB
        p.in[s] += (s & 1) ? -1e-20f : 1e-20f;

    float out[kBlock], aux[kBlock];
    int pos = 0;
    while (pos < kBlock) {
        bool strum = pos == 0 && onsetStrum;
        int size = kBlock - pos;
        if (!onsets && queueCount_ > 0) {
            if (callsSinceStrum_ < kSettleCalls) {
                size = 1;                              // let the note filter settle first
            } else if (samplesSinceStrum_ < kChordStrumSpacingSamples) {
                size = std::min(size, kChordStrumSpacingSamples - samplesSinceStrum_);   // optional gap
            } else {
                const QueuedNote note = queue_[queueStart_];
                queueStart_ = (queueStart_ + 1) % kStrumQueue;
                --queueCount_;
                strum = true;
                lastNote_ = note.pitch;
                lastVelocity_ = note.velocity;
                // Strike: not on the Peace models. They have no use for the input, but
                // StringSynthPart copies it straight to its outputs (string_synth_part.cc), so the
                // click would come out as a raw spike (it was the +0.4 dBFS "over" measured before).
                if (!effect_ && !p.easterEgg && std::lround(targets_[kRoleVelTarget]) == kVelStrike)
                    p.in[pos] += targets_[kRoleVelocity] * note.velocity * kStrikeGain;
                if (queueCount_ > 0)
                    size = 1;                          // more to strike: the next call is the first settle step
            }
        }
        ps.strum = strum;
        if (!onsets)
            ps.note = lastNote_ - ps.tonic;
        patch.brightness = std::clamp(
            brightnessBase + (velTarget == kVelBright ? targets_[kRoleVelocity] * lastVelocity_ : 0.f) + wanderBrightness,
            0.f, 1.f);
        if (p.easterEgg)
            p.synth.Process(ps, patch, p.in + pos, out + pos, aux + pos, static_cast<size_t>(size));
        else
            p.part.Process(ps, patch, p.in + pos, out + pos, aux + pos, static_cast<size_t>(size));
        callsSinceStrum_ = strum ? 0 : std::min(callsSinceStrum_ + 1, kSettleCalls);
        samplesSinceStrum_ = strum ? size : std::min(samplesSinceStrum_ + size, 1 << 20);
        pos += size;
        if (strum)   // WEB: which voice this strum went to
            webStrumVoice_[webStrums_++ % 16] = p.easterEgg ? p.synth.active_group_ : p.part.active_voice_;
    }

    // Clip (spec v1.2): the module's last step is a hard clip at full scale (rings.cc Clip16 on
    // the summed voices); here before the DC removal, so it clips with the DC still in, as there.
    const bool clip = targets_[kRoleClip] >= 0.5f;
    // DC removal: first-order high-pass (FM Voice and Str+Verb carry DC).
    const float r = 1.f - 2.f * 3.14159265f * kDcBlockHz / 48000.f;
    for (int s = 0; s < kBlock; ++s) {
        float l = out[s], rr = aux[s];
        if (clip) {
            l = std::clamp(l, -1.f, 1.f);
            rr = std::clamp(rr, -1.f, 1.f);
        }
        dcY_[0] = l - dcX_[0] + r * dcY_[0];
        dcX_[0] = l;
        dcY_[1] = rr - dcX_[1] + r * dcY_[1];
        dcX_[1] = rr;
        outLeft[s] = dcY_[0];    // OUT (odd)
        outRight[s] = dcY_[1];   // AUX (even)
    }
}

} // namespace resonator

// WEB: read-only accessor for the page.
int resonator::Engine::webPolyphony() const { return p_->polyphony; }
