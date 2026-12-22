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
#include <cstdlib>
#include <limits>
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
    case kRoleOddEven:     // spec v1.7; not on the module either, smoothed like a pot so a sweep doesn't zipper
    case kRoleSpread:
        return 0.01f;
    case jackRole(kJackStructure, kJackAmt):   // jack amounts: attenuverters (cv_scaler.cc, 0.005)
    case jackRole(kJackBrightness, kJackAmt):
    case jackRole(kJackDamping, kJackAmt):
    case jackRole(kJackPosition, kJackAmt):
    case jackRole(kJackFm, kJackAmt):
        return 0.005f;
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
    // Test hook (tests only, like LAB_TEST_WANDER_SEED): inject a NaN into the DSP input at this
    // DSP block, to exercise the recovery guard. Read once here, never on the audio thread.
    if (const char *at = std::getenv("LAB_TEST_NAN_AT_BLOCK"))
        testNanAtBlock_ = std::atol(at);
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
    inLevel_ = 0.f;
    std::fill(std::begin(notePressure_), std::end(notePressure_), 0.f);
    std::fill(std::begin(noteHeld_), std::end(noteHeld_), false);
    dcX_[0] = dcX_[1] = dcY_[0] = dcY_[1] = 0.f;
    outputPair_.reset();
    wanderClock_.reset();
    adsr_.reset();
    heldNotes_ = 0;
    fxMidiPlayed_ = false;
    for (int j = 0; j < kNumJacks; ++j) {
        jackClocks_[j].reset();
        jackLfos_[j].reset();
    }
    strumClock_.reset();
    follower_.reset();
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
    fxMidiPlayed_ = true;
    ++queueCount_;
    if (!noteHeld_[pitch & 127])
        ++heldNotes_;
    noteHeld_[pitch & 127] = true;
    notePressure_[pitch & 127] = 0.f;
    adsr_.gateOn();   // spec v1.4: opens on each note-on, from its current level
}

void Engine::noteOff(int pitch)
{
    // Rings has no note-off: the strings ring on. Only the pressure bookkeeping ends.
    if (noteHeld_[pitch & 127] && --heldNotes_ <= 0) {
        heldNotes_ = 0;
        adsr_.gateOff();   // releases when the last key is let go
    }
    noteHeld_[pitch & 127] = false;
    notePressure_[pitch & 127] = 0.f;
}

lab::mi::JackSettings Engine::jackSettings(int jack) const
{
    lab::mi::JackSettings j = lab::mi::readJack(targets_, smoothed_, jackRole(jack, kJackSrc));
    const int patch = static_cast<int>(std::lround(targets_[kRolePatch]));
    const PatchPreset *presets = effect_ ? kFxPatchPresets : kPatchPresets;
    const int count = effect_ ? kNumFxPatchPresets : kNumPatchPresets;
    if (patch > 0 && patch < count)   // page-1 fallback: the named setup overrides its jack
        lab::mi::applyPatchCable(j, presets[patch].cable, jack);
    return j;
}

int Engine::effectiveStrum() const
{
    const int patch = static_cast<int>(std::lround(targets_[kRolePatch]));
    if (effect_ && patch > 0 && patch < kNumFxPatchPresets && kFxPatchPresets[patch].strum >= 0)
        return kFxPatchPresets[patch].strum;
    return std::clamp(static_cast<int>(std::lround(targets_[kRoleStrum])), 0, 2);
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
    lab::mi::smoothRoles(targets_, smoothed_, kNumRoles, snap_, smoothingCoefficient);
    float pressure = channelPressure_;
    for (int n = 0; n < 128; ++n)
        pressure = std::max(pressure, notePressure_[n]);
    pressureLp_ = snap_ ? pressure : pressureLp_ + kPerformanceSmoothing * (pressure - pressureLp_);
    modWheelLp_ = snap_ ? modWheel_ : modWheelLp_ + kPerformanceSmoothing * (modWheel_ - modWheelLp_);
    if (snap_)
        outputPair_.reset();
    snap_ = false;

    const int maxModel = effect_ || !kPeaceInInstrument ? 5 : 11;
    const int modelId = std::clamp(static_cast<int>(std::lround(targets_[kRoleModel])), 0, maxModel);
    const int polyphony = std::clamp(static_cast<int>(std::lround(targets_[kRolePolyphony])), 1, rings::kMaxPolyphony);
    configure(modelId, polyphony);

    // Pots (cv_scaler.cc ATTENUVERT clamps), plus the performance controls the spec adds.
    const int velTarget = effect_ ? kVelOff : static_cast<int>(std::lround(targets_[kRoleVelTarget]));
    const double blockSeconds = kBlock / 48000.0;
    rings::Patch patch;

    // ---- Jacks (spec v1.4). A source picked on any jack stops doing its default job. ----
    lab::mi::JackSettings jacks[kNumJacks];
    for (int j = 0; j < kNumJacks; ++j)
        jacks[j] = jackSettings(j);
    const lab::mi::JackUse uses = lab::mi::jackUse(jacks, kNumJacks);
    const bool usesStrip = uses.strip, usesBend = uses.bend, usesPressure = uses.pressure;
    const bool chordModel = isChordModel(modelId);
    // The strip's default job: add to Position; on Sym Chord and the Peace models step through
    // Structure's chords (ResonatorConfig.h kStripStepsChords, owner question 1).
    const bool stripChords = kStripStepsChords && chordModel && !usesStrip && !effect_;
    // Whole chords from the strip's latest value, not the smoothed one (as Plates, Review 3 finding 1).
    const float stripChordOffset = stripChords ? std::floor(modWheel_ * rings::kNumChords + 1e-4f) * 0.1f : 0.f;
    const float stripPosition = !effect_ && !usesStrip && !stripChords ? modWheelLp_ : 0.f;

    // Input.
    if (effect_) {
        const float gain = std::pow(10.f, smoothed_[kRoleInputGain] / 20.f);
        for (int s = 0; s < kBlock; ++s) {   // rings.cc noise gate, after the input gain
            // The module's codec clips its input at full scale (REVIEW4 B1): without this, FM Voice's
            // gain follower runs away on hot input (fm_voice.cc, unstable ONE_POLE) into NaN.
            const float sample = std::clamp(0.5f * (inLeft[s] + inRight[s]) * gain, -1.f, 1.f);
            const float error = sample * sample - inLevel_;
            inLevel_ += error * (error > 0.0f ? 0.1f : 0.0001f);
            const float g = inLevel_ <= kNoiseGateThreshold ? (1.0f / kNoiseGateThreshold) * inLevel_ : 1.0f;
            p.in[s] = g * sample;
        }
        // Follower source: the input's own level (before Input gain), 0 dBFS = 1.
        float mono[kBlock];
        for (int s = 0; s < kBlock; ++s)
            mono[s] = 0.5f * (inLeft[s] + inRight[s]);
        follower_.process(mono, kBlock);
    } else {
        // IN unpatched: the firmware zeroes it (DetectAudioNormalization). The Strike clicks are
        // added on top below, not gated: they are not an audio input of the module.
        std::fill(p.in, p.in + kBlock, 0.f);
    }

    if (testNanAtBlock_ >= 0 && blocksProcessed_++ == testNanAtBlock_)
        p.in[0] = std::numeric_limits<float>::quiet_NaN();   // test hook only (see the constructor)

    // cv_scaler.cc CvScaler::Read with MIDI in place of the CVs.
    rings::PerformanceState ps;
    ps.internal_exciter = !effect_;
    ps.fm = std::clamp((usesBend ? 0.f : bend_ * targets_[kRoleBendRange]) + (effect_ ? smoothed_[kRoleFine] * 0.01f : 0.f), -48.f, 48.f);
    // FX (spec v1.5): the Strum knob alone decides what strums. Onset = the firmware's onset
    // detector (STRUM unpatched); Clock = a clock into STRUM; Off = none. MIDI notes always add
    // strums, and take over the pitch only while a note is held (no state kept from earlier notes).
    const bool onsets = effect_;   // the effect runs the strummer in every block
    // Pitch Hold (owner, after Review 3): On = a MIDI pitch stays after release until the next MIDI
    // note (a sequencer holding V/OCT); the Note knob applies before any MIDI and after a reset.
    // Off = the pitch goes back to the Note knob when the last key is released (spec v1.5).
    const bool pitchHeld = effect_ && fxMidiPlayed_ && targets_[kRolePitchHold] >= 0.5f;
    const bool midiPitch = !effect_ || heldNotes_ > 0 || queueCount_ > 0 || pitchHeld;
    const int strumMode = effect_ ? effectiveStrum() : kStrumOnset;
    const bool clockStrum = effect_ && strumMode == kStrumClock && strumClock_.advance(blockSeconds);
    if (onsets) {
        // V/OCT unpatched: tonic = FREQUENCY (continuous), note = 0 (MIDI pitch: in the loop below).
        ps.internal_note = true;
        ps.internal_strum = strumMode == kStrumOnset;
        ps.tonic = smoothed_[kRoleNote];
        ps.note = 0.f;
    } else {
        // Instrument: V/OCT and STRUM patched: tonic = quantized reference, note = MIDI - tonic.
        const float reference = static_cast<float>(kTonicBase) + smoothed_[kRoleTune];
        const float hysteresis = reference - static_cast<float>(p.transposeQ) > 0.0f ? -0.3f : +0.3f;
        p.transposeQ = static_cast<int32_t>(std::floor(reference + hysteresis + 0.5f));
        ps.internal_note = false;
        ps.internal_strum = false;
        ps.tonic = static_cast<float>(p.transposeQ);
        ps.note = lastNote_ - ps.tonic;
    }
    ps.strum = onsets && clockStrum;

    // rings.cc FillBuffer: the strummer first. With STRUM unpatched (Frings FX without MIDI) it is
    // the firmware's onset detector, 10 ms inhibit included. MIDI strums don't go through it: the
    // owner asked that notes played together all strike (no 10 ms lockout between them).
    if (p.easterEgg)
        p.strummer.Process(nullptr, kBlock, &ps);
    else
        p.strummer.Process(p.in, kBlock, &ps);
    const bool onsetStrum = onsets && ps.strum;
    const bool anyStrum = onsetStrum || queueCount_ > 0;
    if (onsetStrum && heldNotes_ == 0)
        adsr_.trigger();   // FX, no key held: each hit runs Attack -> Decay -> Release

    // Sources (shared: Rings' controls apply to every voice at once).
    const bool lfoPhaseNote = targets_[kRoleLfoPhase] >= 0.5f;
    lab::mi::SourceValues sources;
    sources.adsr = adsr_.process(static_cast<float>(blockSeconds), targets_[kRoleEnvAttack], targets_[kRoleEnvDecay],
                                 targets_[kRoleEnvSustain], targets_[kRoleEnvRelease]);
    sources.strip = modWheelLp_;
    sources.bend = bend_;
    // Review 3 B1: in a block that strums, the jacks read the queued note's own pitch and velocity
    // (the strike is excited in this block), not the previous note's.
    const bool strumsQueued = queueCount_ > 0;
    const float jackNote = strumsQueued ? queue_[queueStart_].pitch : sourceNote_;
    sources.velocity = strumsQueued ? queue_[queueStart_].velocity : lastVelocity_;
    sources.pressure = pressureLp_;
    sources.follower = follower_.level();
    // Note: from Note Base (instrument) or from the Note knob's pitch (FX); only with MIDI.
    const bool haveNote = !effect_ || heldNotes_ > 0 || strumsQueued || pitchHeld;
    const float noteFrom = effect_ ? smoothed_[kRoleNote] : targets_[kRoleNoteBase];
    float jackValue[kNumJacks] = {};
    // FM Amt (spec v1.5): cv_scaler.cc's LAW_QUARTIC_BIPOLAR for the FREQUENCY attenuverter,
    // 3.3 x (2x)^4 with the sign, normalized to 1 at 100 %: Amt^4. 10 % = 0.24 ct, 30 % = 19 ct.
    const float fmA = jacks[kJackFm].amt;
    const float fmAmt = fmA < 0.f ? -(fmA * fmA * fmA * fmA) : fmA * fmA * fmA * fmA;
    for (int j = 0; j < kNumJacks; ++j) {
        const lab::mi::JackSettings &jk = jacks[j];
        const bool tick = jackClocks_[j].advance(blockSeconds);
        if (lfoPhaseNote && anyStrum)
            jackLfos_[j].restart();   // LFO Phase Note: on every strum
        if (jk.src == lab::mi::kSrcUnpatched)
            continue;
        if (jk.src == lab::mi::kSrcLfo)
            sources.lfo = jackLfos_[j].process(jk.shape, lfoPhaseNote, tick, jackClocks_[j].phase(), jackClocks_[j].hz(),
                                               blockSeconds, wanderRandom_);
        if (jk.src != lab::mi::kSrcNote) {
            jackValue[j] = (j == kJackFm ? fmAmt * 24.f : jk.amt) * sources.of(jk.src);   // FM: +-24 st at 100 %
            continue;
        }
        if (!haveNote)
            continue;
        if (j == kJackFm)
            jackValue[j] = (jackNote - noteFrom) * fmAmt;                             // 1 semitone per note
        else if (j == kJackStructure && chordModel)
            jackValue[j] = lab::mi::noteSteps(jackNote, noteFrom, jk.amt) * 0.1f;     // 1 chord per note
        else
            jackValue[j] = jk.amt * lab::mi::noteContinuous(jackNote, noteFrom);
    }

    // Knob + CV x attenuverter, clamped (cv_scaler.cc ATTENUVERT), plus the default jobs.
    const float structureSum = smoothed_[kRoleStructure] + jackValue[kJackStructure] + stripChordOffset;
    patch.structure = std::clamp(structureSum, 0.f, 0.9995f);
    patch.damping = std::clamp(smoothed_[kRoleDamping] + (effect_ || usesPressure ? 0.f : targets_[kRolePressure] * pressureLp_)
                                   + jackValue[kJackDamping],
                               0.f, 1.f);
    patch.position = std::clamp(smoothed_[kRolePosition] + stripPosition + jackValue[kJackPosition], 0.f, 1.f);
    ps.fm = std::clamp(ps.fm + jackValue[kJackFm], -48.f, 48.f);
    // Chord from STRUCTURE (knob + CV), with the firmware's hysteresis.
    const float chord = structureSum * static_cast<float>(rings::kNumChords - 1);
    const float chordHysteresis = chord - static_cast<float>(p.chord) > 0.0f ? -0.1f : +0.1f;
    p.chord = std::clamp(static_cast<int32_t>(chord + chordHysteresis + 0.5f), 0, rings::kNumChords - 1);
    ps.chord = p.chord;

    // Wander, which in Note mode restarts on every strum (a note, or a detected hit in the
    // effect). Nothing at all at 0 % (bit-identical to no Wander).
    const double wanderRate = targets_[kRoleWanderRate];
    const bool clockTick = wanderClock_.advance(blockSeconds, wanderRate);
    if (anyStrum)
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
    const float brightnessBase = std::clamp(smoothed_[kRoleBrightness] + jackValue[kJackBrightness], 0.f, 1.f);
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
        if (queueCount_ > 0) {
            if (callsSinceStrum_ < kSettleCalls) {
                size = 1;                              // let the note filter settle first
            } else if (samplesSinceStrum_ < kChordStrumSpacingSamples) {
                size = std::min(size, kChordStrumSpacingSamples - samplesSinceStrum_);   // optional gap
            } else {
                const QueuedNote note = queue_[queueStart_];
                queueStart_ = (queueStart_ + 1) % kStrumQueue;
                --queueCount_;
                strum = true;
                sourceNote_ = note.pitch;
                // Pitch Fixed (instrument): every note plays that pitch; the note still feeds Note.
                const int pitchSetting = effect_ ? 0 : static_cast<int>(std::lround(targets_[kRolePitch]));
                lastNote_ = pitchSetting > 0 ? static_cast<float>(lab::mi::kPitchFixedLowest - 1 + pitchSetting) : note.pitch;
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
        if (midiPitch)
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

    // Recovery guard (REVIEW4 B1): if the DSP produced a non-finite sample in this 24-sample block,
    // the block is output as silence and the whole engine is reset (as setActive) at its end, so a
    // NaN or inf can never latch in the DSP or DC-blocker state. Never true with finite input since
    // the input clamp above; it is a last line of defence.
    bool finite = true;
    for (int s = 0; s < kBlock; ++s)
        finite = finite && std::isfinite(out[s]) && std::isfinite(aux[s]);
    if (!finite) {
        std::fill(outLeft, outLeft + kBlock, 0.f);
        std::fill(outRight, outRight + kBlock, 0.f);
        ++nonFiniteResets_;
        reset();
        return;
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

    // Odd > Even and Spread, with level matching (spec v1.7, engine/OutputPair.h). At their defaults
    // (50 %, +100 %) the outputs above pass untouched: bit for bit the pre-v1.7 sound.
    const float balance = smoothed_[kRoleOddEven], spread = smoothed_[kRoleSpread];
    if (balance == 0.5f && spread == 1.f) {
        outputPair_.reset();
        return;
    }
    float odd[kBlock], even[kBlock];
    std::copy(outLeft, outLeft + kBlock, odd);
    std::copy(outRight, outRight + kBlock, even);
    outputPair_.process(odd, even, outLeft, outRight, kBlock, balance, spread);
    // The make-up gain has no peak cap (owner: "Yes, remove the cap"); with Clip On, overs are cut at
    // full scale again here, as the module's output would (Clip Off: they pass).
    if (clip) {
        for (int s = 0; s < kBlock; ++s) {
            outLeft[s] = std::clamp(outLeft[s], -1.f, 1.f);
            outRight[s] = std::clamp(outRight[s], -1.f, 1.f);
        }
    }
}

} // namespace resonator

// WEB: read-only accessor for the page.
int resonator::Engine::webPolyphony() const { return p_->polyphony; }
