// SPDX-License-Identifier: MIT

#include "ClownsEngine.h"

#include <algorithm>
#ifndef __wasm__
#include <chrono>
#include <thread>
#endif

namespace clowns {

namespace {

// Per block, as cv_scaler.cc filters the pots (transformations_). Position and Density aren't here:
// there the pot and the CV share one converter channel, so process() smooths their sum.
float smoothingCoefficient(int role)
{
    switch (role) {
    case kRoleSize:
    case kRolePitch:   // before its curve
    case kRoleTexture:
    case kRoleInGain:  // analog on the module; like a pot
        return 0.01f;
    case kRoleDryWet:
    case kRoleSpread:
    case kRoleFeedback:
    case kRoleReverb:
        return 0.05f;
    default:
        // Jack amounts: the module has no attenuverters; the family's (Frings) coefficient.
        if (role >= kRoleJackFirst && role <= kRoleJackLast && (role - kRoleJackFirst) % 4 == kJackAmt)
            return 0.005f;
        return 1.f;
    }
}
constexpr float kPositionSmoothing = 0.05f, kDensitySmoothing = 0.01f;
constexpr float kSizeJackSmoothing = 0.1f, kTextureJackSmoothing = 0.01f;
constexpr float kBlendJackSmoothing = 0.2f, kBlendChosen = 0.1f, kBlendOthers = 0.002f;   // UpdateBlendParameters
constexpr float kPerformanceSmoothing = 0.01f;   // strip, pressure: as the family

float unit(float x) { return std::clamp(x, 0.f, kAlmostOne); }

constexpr bool hasRecording(int mode) { return mode <= kSpectral; }
/// granular_processor.cc Prepare(): among these three, a change of mode keeps the memory.
constexpr bool sharesMemory(int mode) { return mode < kSpectral; }

} // namespace

Engine::Engine(bool effect)
    : effect_(effect), clouds_(makeClouds()), parasites_(makeParasites()), random_(lab::mi::wanderSeed(this)),
      noise_(lab::mi::wanderSeed(&noise_))
{
    std::copy(std::begin(kRoleDefaults), std::end(kRoleDefaults), targets_);
    if (effect)
        targets_[kRoleMode] = kEffectStartMode;
    std::copy(std::begin(targets_), std::end(targets_), smoothed_);
    reset();
}

int Engine::targetMode() const { return std::clamp(static_cast<int>(std::lround(targets_[kRoleMode])), 0, kNumModes - 1); }
int Engine::targetQuality() const { return std::clamp(static_cast<int>(std::lround(targets_[kRoleQuality])), 0, Firmware::kNumQualities - 1); }

void Engine::reset()
{
    if (mode_ >= 0)
        keepRecording();   // a sound frozen a moment ago
    const bool keep = frozen_ && saved_.full();
    mode_ = targetMode();
    quality_ = targetQuality();
    firmware().start(mode_, quality_);
    frozen_ = false;
    if (keep)
        saved_.tryRead([&](const Recording &r) {
            frozen_ = static_cast<int>(r.quality) == quality_ && hasRecording(mode_) && firmware().loadRecording(r.data, r.bytes);
        });
    freezeKnob_ = targets_[kRoleFreeze] >= 0.5f;
    frozen_ = frozen_ || (!effect_ && freezeKnob_);   // Clowns has no recording: held is what the knob says
    freezeJack_ = trigJack_ = false;
    if (loaded_.full())
        openRecording();

    snap_ = true;
    fade_ = kChangeFadeBlocks;
    heldCount_ = 0;
    queueStart_ = queueCount_ = 0;
    blocksSinceTrig_ = 1 << 20;
    played_ = false;
    sounding_ = 60;
    velocity_ = 0.f;
    note_ = 0.f;
    std::fill(std::begin(delay_), std::end(delay_), Arrival{});
    delayAt_ = 0;
    std::fill(std::begin(notePressure_), std::end(notePressure_), 0.f);
    std::fill(std::begin(blendMod_), std::end(blendMod_), 0.f);
    sizeJack_ = textureJack_ = blendJack_ = 0.f;
    adsr_.reset();
    for (int j = 0; j < kNumJacks; ++j) {
        clocks_[j].reset();
        lfos_[j].reset();
    }
    follower_.reset();
    holds_.reset();
    listenToRecording();
}

/// The strip picks its spot by loudness: works it out for a recording that wasn't heard coming in.
void Engine::listenToRecording()
{
    if (!effect_ || !frozen_ || mode_ > kLoop)
        return;
    std::array<float, LoudParts::kBins> bins;
    holds_.fill(bins.data(), firmware().loudness(bins.data(), LoudParts::kBins, LoudParts::kBlocks));
}

void Engine::setTransport(const lab::mi::Transport &transport)
{
    for (int j = 0; j < kNumJacks; ++j)
        clocks_[j].beginHostBlock(transport, jackSettings(j).rate);
    holds_.clock().setTransport(transport);
}

lab::mi::JackSettings Engine::jackSettings(int jack) const
{
    lab::mi::JackSettings j = lab::mi::readJack(targets_, smoothed_, jackRole(jack, kJackSrc));
    const int patch = static_cast<int>(std::lround(targets_[kRolePatch]));
    if (patch > 0 && patch < (effect_ ? kNumFxPatchPresets : kNumPatchPresets))
        lab::mi::applyPatchCable(j, kPatchPresets[patch].cable, jack);
    return j;
}

// ---- Notes: Trig and V/Oct from a sequencer ----------------------------------------------------

void Engine::noteOn(int pitch, float velocity)
{
    noteOff(pitch);   // a repeated key: only its newest press counts
    if (heldCount_ == kMaxHeld) {
        std::copy(held_ + 1, held_ + heldCount_, held_);
        --heldCount_;
    }
    held_[heldCount_++] = {static_cast<int8_t>(pitch & 127), false};
    if (queueCount_ == kQueue) {   // more at once than anyone has fingers: drop the oldest
        queueStart_ = (queueStart_ + 1) % kQueue;
        --queueCount_;
    }
    queue_[(queueStart_ + queueCount_++) % kQueue] = {static_cast<int8_t>(pitch & 127), velocity};
    notePressure_[pitch & 127] = 0.f;
    adsr_.gateOn();
}

void Engine::noteOff(int pitch)
{
    pitch &= 127;
    int at = heldCount_ - 1;
    while (at >= 0 && held_[at].pitch != pitch)
        --at;
    if (at < 0)
        return;
    std::copy(held_ + at + 1, held_ + heldCount_, held_ + at);
    --heldCount_;
    notePressure_[pitch] = 0.f;
    if (sounding_ == pitch) {   // back to the newest key still held; with none, the pitch stays
        for (int i = heldCount_ - 1; i >= 0; --i)
            if (held_[i].sent) {
                sounding_ = held_[i].pitch;
                break;
            }
    }
    if (heldCount_ == 0)
        adsr_.gateOff();
}

void Engine::allNotesOff()
{
    while (heldCount_ > 0)
        noteOff(held_[heldCount_ - 1].pitch);
    queueCount_ = 0;
}

void Engine::polyPressure(int pitch, float pressure)
{
    for (int i = 0; i < heldCount_; ++i)
        if (held_[i].pitch == (pitch & 127))
            notePressure_[pitch & 127] = pressure;
}

/// This block's TRIG, gate and V/OCT, as they left the keys kTrigDelayBlocks ago.
Engine::Arrival Engine::nextArrival(bool trigJack)
{
    Arrival now;
    now.gate = trigJack || heldCount_ > 0 || queueCount_ > 0;
    now.trig = trigJack && !trigJack_;
    trigJack_ = trigJack;
    blocksSinceTrig_ = std::min(blocksSinceTrig_ + 1, 1 << 20);
    if (queueCount_ > 0 && blocksSinceTrig_ >= kTrigSpacingBlocks) {
        const Queued note = queue_[queueStart_];
        queueStart_ = (queueStart_ + 1) % kQueue;
        --queueCount_;
        for (int i = 0; i < heldCount_; ++i)
            held_[i].sent = held_[i].sent || held_[i].pitch == note.pitch;
        sounding_ = note.pitch;
        velocity_ = note.velocity;
        played_ = true;
        blocksSinceTrig_ = 0;
        now.trig = true;
        if (targets_[kRoleLfoPhase] >= 0.5f)
            for (auto &lfo : lfos_)
                lfo.restart();
    }
    const int fixed = static_cast<int>(std::lround(targets_[kRoleVOct]));
    if (played_)
        now.vOct = static_cast<float>(fixed > 0 ? lab::mi::kPitchFixedLowest - 1 + fixed : sounding_) - 60.f;
    constexpr int kLength = kTrigDelayBlocks + 1;
    delay_[delayAt_] = now;
    delayAt_ = (delayAt_ + 1) % kLength;
    return delay_[delayAt_];   // the oldest: kTrigDelayBlocks blocks ago
}

/// cv_scaler.cc: the V/OCT input jumps between notes and glides over anything smaller.
float Engine::smoothedVOct(float volts)
{
    if (snap_ || std::fabs(volts - note_) > 0.5f)
        note_ = volts;
    else
        note_ += 0.2f * (volts - note_);
    return note_;
}

// ---- Mode, quality, Freeze and the recording ---------------------------------------------------

/// The buttons. What empties the memory also lets go of Freeze (granular_processor.cc Prepare()).
void Engine::change(int mode, int quality)
{
    if (mode == mode_ && quality == quality_)
        return;
    const bool otherFirmware = (mode < kOliverb) != (mode_ < kOliverb);
    const bool wipes = quality != quality_ || (mode != mode_ && !(sharesMemory(mode) && sharesMemory(mode_)));
    mode_ = mode;
    quality_ = quality;
    if (otherFirmware)
        firmware().start(mode, quality);
    else
        firmware().select(mode, quality);
    if (wipes && effect_) {   // Clowns has no recording to lose: there its knob stays true
        frozen_ = false;
        holds_.clear();
    }
}

/// A project's recording (or the news that it has none) is waiting in loaded_.
void Engine::openRecording()
{
    bool done = false;
    loaded_.tryRead([&](const Recording &r) {
        // Into saved_ first, so that a save right after the load finds it (and not an older one).
        if (!saved_.tryWrite([&](Recording &s) {
                if (r.bytes > 0)
                    s = r;
                return r.bytes > 0;
            }))
            return;   // the host is reading there: next block
        done = true;
        frozen_ = false;
        if (r.bytes == 0)
            return;
        // The knobs say which mode; the recording only knows "Spectral or not".
        const bool fits = static_cast<int>(r.quality) == targetQuality() && hasRecording(targetMode())
                          && sharesMemory(targetMode()) == sharesMemory(static_cast<int>(r.mode));
        change(fits ? targetMode() : static_cast<int>(r.mode), static_cast<int>(r.quality));
        firmware().start(mode_, quality_);
        frozen_ = firmware().loadRecording(r.data, r.bytes);
        holds_.clear();
        listenToRecording();
    });
    if (!done)
        return;
    loaded_.tryClear();
    freezeKnob_ = targets_[kRoleFreeze] >= 0.5f;   // loading isn't a turn of the knob
    if (!effect_)
        frozen_ = freezeKnob_;
}

/// Mode, quality and project changes, each behind a short fade. True while one is waiting for
/// silence.
bool Engine::applyChanges()
{
    const bool waiting = targetMode() != mode_ || targetQuality() != quality_ || loaded_.full();
    if (!waiting) {
        fade_ = std::min(fade_ + 1, kChangeFadeBlocks);
        return false;
    }
    if (fade_ > 0 && !snap_) {
        --fade_;
        return true;
    }
    if (loaded_.full())
        openRecording();
    else
        change(targetMode(), targetQuality());
    return loaded_.full();
}

/// The one decision whether the sound is held: the knob (the module's button) and the jack each move
/// it, and the last move wins.
void Engine::updateFreeze(float knob, bool jackHigh)
{
    const bool on = knob >= 0.5f;
    if (on != freezeKnob_)
        frozen_ = on;
    if (jackHigh != freezeJack_)
        frozen_ = jackHigh;
    freezeKnob_ = on;
    freezeJack_ = jackHigh;
}

/// Leaves a copy of the frozen recording for the host's next save. Once per freeze: a frozen
/// recording doesn't change.
void Engine::keepRecording()
{
    if (!frozen_ || !hasRecording(mode_)) {
        if (!saved_.empty())
            saved_.tryClear();
        return;
    }
    if (!saved_.empty() || !firmware().settled())
        return;
    saved_.tryWrite([&](Recording &r) {
        r.mode = static_cast<uint32_t>(mode_);
        r.quality = static_cast<uint32_t>(quality_);
        r.bytes = static_cast<uint32_t>(firmware().saveRecording(r.data));
        return true;
    });
}

namespace {
/// The host's thread may wait a moment for the audio thread to leave a slot; never the other way.
template <typename Try>
bool patiently(Try &&attempt)
{
    for (int i = 0; i < 200; ++i) {
        if (attempt())
            return true;
#ifndef __wasm__   // one thread there: nobody to wait for
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
#endif
    }
    return false;
}
} // namespace

bool Engine::saveRecording(Recording &out)
{
    auto copy = [&](const Recording &r) { out = r; };
    out.bytes = 0;
    // A project loaded and saved again before any audio ran: what it brought is still in loaded_.
    bool pending = false;
    patiently([&] { return (pending = loaded_.tryRead(copy)) || loaded_.empty(); });
    if (!pending)
        patiently([&] { return saved_.tryRead(copy) || saved_.empty(); });
    return out.bytes > 0;
}

void Engine::loadRecording(const Recording *recording)
{
    patiently([&] {
        return loaded_.tryWrite([&](Recording &r) {
            if (recording)
                r = *recording;
            else
                r.bytes = 0;
            return true;
        });
    });
}

// ---- One block ---------------------------------------------------------------------------------

void Engine::process(const float *inLeft, const float *inRight, float *outLeft, float *outRight)
{
    const double blockSeconds = static_cast<double>(kBlock) / kRate;
    lab::mi::smoothRoles(targets_, smoothed_, kNumRoles, snap_, smoothingCoefficient);

    const int fadeFrom = fade_;
    const bool changing = applyChanges();

    // ---- Input: In Gain, the module's noise, 16 bits ----
    int16_t in[2 * kBlock], out[2 * kBlock];
    const bool haveInput = effect_ && inLeft && inRight;
    const float gain = haveInput ? std::pow(10.f, smoothed_[kRoleInGain] / 20.f) : 0.f;
    float mono[kBlock] = {}, dry[2][kBlock] = {}, power = 0.f;
    for (int s = 0; s < kBlock; ++s)
        for (int c = 0; c < 2; ++c) {
            float x = haveInput ? (c ? inRight : inLeft)[s] : 0.f;
            if (!std::isfinite(x))
                x = 0.f;
            mono[s] += 0.5f * x;
            dry[c][s] = std::clamp(x * gain, -1.f, 1.f);
            power += dry[c][s] * dry[c][s];
            x = x * gain + kInputNoisePeak * (2.f * noise_.uniform() - 1.f);
            in[2 * s + c] = static_cast<int16_t>(std::lrint(std::clamp(x * 32768.f, -32768.f, 32767.f)));
        }
    if (effect_)
        follower_.process(mono, kBlock);

    // ---- Sources ----
    float pressure = channelPressure_;
    for (float p : notePressure_)
        pressure = std::max(pressure, p);
    pressureLp_ += (snap_ ? 1.f : kPerformanceSmoothing) * (pressure - pressureLp_);
    stripLp_ += (snap_ ? 1.f : kPerformanceSmoothing) * (strip_ - stripLp_);
    lab::mi::SourceValues sources;
    sources.adsr = adsr_.process(static_cast<float>(blockSeconds), targets_[kRoleEnvAttack], targets_[kRoleEnvDecay],
                                 targets_[kRoleEnvSustain], targets_[kRoleEnvRelease]);
    sources.strip = stripLp_;
    sources.bend = bend_;
    sources.pressure = pressureLp_;
    sources.follower = follower_.level();
    // A note whose Trig leaves in this block is already the one the jacks read.
    const bool leaving = queueCount_ > 0 && blocksSinceTrig_ + 1 >= kTrigSpacingBlocks;
    const bool haveNote = played_ || leaving;
    const float jackNote = leaving ? queue_[queueStart_].pitch : sounding_;
    sources.velocity = leaving ? queue_[queueStart_].velocity : velocity_;

    lab::mi::JackSettings jacks[kNumJacks];
    for (int j = 0; j < kNumJacks; ++j)
        jacks[j] = jackSettings(j);
    const float noteBase = targets_[kRoleNoteBase];
    const float vAmt = jacks[kJackVOct].amt;
    const float vOctAmt = (vAmt < 0.f ? -1.f : 1.f) * vAmt * vAmt * vAmt * vAmt;   // as the FM jack of Frings
    const bool lfoPhaseNote = targets_[kRoleLfoPhase] >= 0.5f;
    float jack[kNumJacks] = {};
    for (int j = 0; j < kNumJacks; ++j) {
        const lab::mi::JackSettings &k = jacks[j];
        const bool tick = clocks_[j].advance(blockSeconds);
        if (k.src == lab::mi::kSrcUnpatched)
            continue;
        if (k.src == lab::mi::kSrcLfo)
            sources.lfo = lfos_[j].process(k.shape, lfoPhaseNote, tick, clocks_[j].phase(), clocks_[j].hz(), blockSeconds, random_);
        if (k.src != lab::mi::kSrcNote)
            jack[j] = (j == kJackVOct ? vOctAmt * 24.f : k.amt) * sources.of(k.src);
        else if (!haveNote)
            continue;
        else if (j == kJackVOct)
            jack[j] = vOctAmt * (jackNote - noteBase);                              // 1 semitone per note
        else if (j == kJackSize && mode_ == kResonestor)
            jack[j] = lab::mi::noteSteps(jackNote, noteBase, k.amt) / 16.f;         // 1 chord per note
        else
            jack[j] = k.amt * lab::mi::noteContinuous(jackNote, noteBase);
    }
    auto gate = [&](int j, bool high) { return jack[j] > (high ? kGateLow : kGateHigh); };

    // ---- Trig, V/Oct, Freeze ----
    const bool trigJack = gate(kJackTrig, trigJack_);
    if (trigJack && !trigJack_ && heldCount_ == 0)
        adsr_.trigger();   // no key down: Attack, Decay, Release, once
    const Arrival arrival = nextArrival(trigJack);
    // While a mode or quality change waits for its fade, Freeze waits too: the change comes first.
    if (!changing)
        updateFreeze(targets_[kRoleFreeze], gate(kJackFreeze, freezeJack_));

    // ---- cv_scaler.cc Read() ----
    const float once = snap_ ? 1.f : 0.f;
    auto follow = [&](float &value, float target, float coefficient) { value += std::max(once, coefficient) * (target - value); };
    const float positionLow = effect_ ? 0.f : kInstrumentPositionLow, positionHigh = effect_ ? 1.f : kInstrumentPositionHigh;
    follow(position_, std::clamp(targets_[kRolePosition] + jack[kJackPosition], positionLow, positionHigh), kPositionSmoothing);
    follow(density_, std::clamp(targets_[kRoleDensity] + jack[kJackDensity], 0.f, 1.f), kDensitySmoothing);
    follow(sizeJack_, jack[kJackSize], kSizeJackSmoothing);
    follow(textureJack_, jack[kJackTexture], kTextureJackSmoothing);
    follow(blendJack_, jack[kJackBlend], kBlendJackSmoothing);
    const int blendTo = std::clamp(static_cast<int>(std::lround(targets_[kRoleBlendTo])), 0, 3);
    for (int i = 0; i < 4; ++i)
        follow(blendMod_[i], i == blendTo ? blendJack_ : 0.f, i == blendTo ? kBlendChosen : kBlendOthers);

    FirmwareInputs k;
    k.position = unit(position_);
    k.density = unit(density_);
    k.size = unit(smoothed_[kRoleSize] + sizeJack_);
    k.texture = unit(smoothed_[kRoleTexture] + textureJack_);
    k.dryWet = unit((smoothed_[kRoleDryWet] + blendMod_[0]) * 1.05f - 0.025f);
    k.spread = unit(smoothed_[kRoleSpread] + blendMod_[1]);
    k.feedback = unit(smoothed_[kRoleFeedback] + blendMod_[2]);
    k.reverb = unit(smoothed_[kRoleReverb] + blendMod_[3]);
    const bool bendTaken = lab::mi::jackUse(jacks, kNumJacks).bend;
    const float vOct = arrival.vOct + (bendTaken ? 0.f : bend_ * targets_[kRoleBendRange]) + jack[kJackVOct];
    k.pitch = std::clamp(pitchFromKnob(smoothed_[kRolePitch]) + smoothedVOct(vOct), -48.f, 48.f);
    k.freeze = frozen_;
    Holds::Block hold;
    if (effect_) {
        // Resonestor has nothing to hold: there Freeze only stops its voices alternating.
        const bool can = mode_ != kResonestor;
        const bool strip = can && targets_[kRoleStripFreeze] >= 0.5f && !lab::mi::jackUse(jacks, kNumJacks).strip;
        hold = holds_.next(can ? static_cast<int>(std::lround(targets_[kRoleAutoFreeze])) : kAutoOff, strip ? stripLp_ : 0.f, k.position, frozen_,
                           power / (2 * kBlock), firmware().recordingBlocks(), blockSeconds);
        k.freeze = k.freeze || hold.hold;
        if (mode_ < kSpectral && hold.blocksBack >= 0.f)
            k.position = firmware().positionOf(hold.blocksBack, k);
        else if (mode_ < kSpectral && hold.listening && !frozen_)
            k.position = 0.f;
    }
    k.trigger = arrival.trig;
    k.gate = arrival.gate;
    trigs_ += arrival.trig;
    snap_ = false;

    if (!firmware().process(k, in, out)) {
        // Never seen: the inputs are finite and 16 bits wide. Silence and a fresh start rather than
        // a NaN that stays.
        std::fill(outLeft, outLeft + kBlock, 0.f);
        std::fill(outRight, outRight + kBlock, 0.f);
        ++nonFiniteResets_;
        firmware().start(mode_, quality_);
        frozen_ = !effect_ && freezeKnob_;
        return;
    }
    keepRecording();
    const float levelStep = (hold.level - holdLevel_) / kBlock;

    constexpr float kFull = kChangeFadeBlocks > 0 ? static_cast<float>(kChangeFadeBlocks * kBlock) : 1.f;
    for (int s = 0; s < kBlock; ++s) {
        outLeft[s] = static_cast<float>(out[2 * s]) / 32768.f;
        outRight[s] = static_cast<float>(out[2 * s + 1]) / 32768.f;
        if (hold.gaps || dryLevel_ > 0.f) {   // Gaps: what comes in goes straight out, the held sound between
            holdLevel_ += levelStep;
            dryLevel_ = std::clamp(dryLevel_ + (hold.gaps ? 1.f : -1.f) / 320.f, 0.f, 1.f);
            const float level = 1.f - dryLevel_ * (1.f - holdLevel_);
            outLeft[s] = outLeft[s] * level + dry[0][s] * dryLevel_;
            outRight[s] = outRight[s] * level + dry[1][s] * dryLevel_;
        }
        if (fadeFrom != kChangeFadeBlocks || fade_ != kChangeFadeBlocks) {
            const float level = static_cast<float>(fadeFrom * kBlock + (fade_ - fadeFrom) * (s + 1)) / kFull;
            outLeft[s] *= level;
            outRight[s] *= level;
        }
    }
}

} // namespace clowns
