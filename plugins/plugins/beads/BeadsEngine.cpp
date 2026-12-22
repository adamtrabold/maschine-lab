// SPDX-License-Identifier: MIT

#include "BeadsEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace beads_plugin {

namespace {

constexpr float kPotSmoothing = 0.05f;   // cv_reader.cc, once per control block
constexpr float kPotTop = 65535.f / 65536.f;   // a 16-bit reading never quite reaches 1
constexpr float kWaveTop = 0.9999f;      // the synth reads past its wave tables at exactly 1 (BeadsCore.cpp)

/// cv_reader.h LAW_ATTENUVERTER, from travel -1..1: nothing for 6 % either side of the middle.
float attenuverter(float travel)
{
    const float v = 0.5f * travel;
    return 2.f / 0.47f * v * std::max(std::fabs(v) - 0.03f, 0.f);
}

/// gain_control.cc: gain = 1 + 39 (setting / 255)^4. The setting nearest to a gain in dB; 0 means Auto.
uint8_t gainSetting(int db)
{
    if (db < 0)
        return 0;
    const float x = std::pow(std::max(std::pow(10.f, static_cast<float>(db) / 20.f) - 1.f, 0.f) / 39.f, 0.25f);
    return static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(255.f * x)), 1, 255));
}

/// This instance's dice, for the length of one call into upstream.
struct Dice
{
    uint32_t &state;
    explicit Dice(uint32_t &s) : state(s) { stmlib::Random::Seed(s); }
    ~Dice() { state = stmlib::Random::state(); }
};

} // namespace

float Engine::Pot::read(float target, bool snap)
{
    value = snap ? target : value + kPotSmoothing * (target - value);
    if (std::fabs(target - value) < 1e-6f)
        value = target;   // arrive, so that a reopened project's knob is exactly where this one's is
    return still.Process(value);
}

Engine::Engine(bool effect) : random_(lab::mi::wanderSeed(this)), dice_(lab::mi::wanderSeed(this))
{
    if (effect)
        fx_ = std::make_unique<FxCore>();
    else
        synth_ = std::make_unique<SynthCore>();
    for (Pot *p : {&density_, &size_, &shape_, &pitch_, &amounts_[0], &amounts_[1], &amounts_[2], &amounts_[3], &mix_[0],
                   &mix_[1], &mix_[2], &densityAmount_, &assignAmount_})
        p->still.Init(0.f);
    time_.still.Init(0.001f);
    notes_.setActiveVoices(1);
    if (synth_)
        heldChord_.reserve(SynthCore::sectionSize());
    // Test hook, as in ResonatorEngine: a NaN in the DSP at this block, to exercise the recovery. Read here,
    // never on the audio thread.
    if (const char *at = std::getenv("LAB_TEST_NAN_AT_BLOCK"))
        testNanAtBlock_ = std::atol(at);
    // rings/dsp/strummer.h, for one call per control block. (The input reaches it at 48 kHz.)
    onsets_.Init(8.f / 48000.f, 160.f / 48000.f, 1600.f / 48000.f, kControlRate, 0.01f);
}

// ---------------------------------------------------------------- notes and transport

void Engine::queue(const Event &event)
{
    if (numEvents_ == kQueue) {   // never lose a note-off: the oldest happens early instead
        apply(events_[firstEvent_]);
        firstEvent_ = (firstEvent_ + 1) % kQueue;
        --numEvents_;
    }
    events_[(firstEvent_ + numEvents_++) % kQueue] = event;
}

/// The knobs as set, except for what a page-1 Patch setup overrides.
void Engine::readKnobs()
{
    std::copy(targets_, targets_ + kNumRoles, knobs_);
    const PatchPreset *presets = fx_ ? kFxPatchPresets : kPatchPresets;
    const int patch = std::clamp(choice(kRolePatch), 0, (fx_ ? kNumFxPatchPresets : kNumPatchPresets) - 1);
    for (const PatchSetting &s : presets[patch].sets)
        if (s.role >= 0)
            knobs_[s.role] = static_cast<float>(s.value);
}

void Engine::setTransport(const lab::mi::Transport &transport, double ahead)
{
    readKnobs();
    for (int j = 0; j < kNumJacks; ++j)
        lfoClocks_[j].beginHostBlock(transport, knobs_[jackRole(j, kJackRate)]);
    queue({Event::kTransport, static_cast<double>(now_) + ahead, transport, 0, 0, 0.f});
}

void Engine::noteOn(int pitch, int32_t noteId, float velocity, double ahead)
{
    queue({Event::kNoteOn, static_cast<double>(now_) + ahead, {}, pitch, noteId, velocity});
}

void Engine::noteOff(int pitch, int32_t noteId, double ahead)
{
    queue({Event::kNoteOff, static_cast<double>(now_) + ahead, {}, pitch, noteId, 0.f});
}

void Engine::polyPressure(int pitch, float pressure) { notePressure_[pitch & 127] = pressure; }

void Engine::apply(const Event &event)
{
    if (event.type == Event::kTransport) {
        transport_ = event.transport;
        return;
    }
    notePressure_[event.pitch & 127] = 0.f;
    if (event.type == Event::kNoteOn) {
        notes_.noteOn(event.pitch, event.noteId, event.velocity);
        note_ = static_cast<float>(event.pitch);
        velocity_ = toneVelocity_ = event.velocity;
        noteHeld_ = noteStarted_ = notePlayed_ = noteDip_ = true;
        adsr_.gateOn();
        return;
    }
    const lab::mi::VoiceAction action = notes_.noteOff(event.pitch, event.noteId);
    if (action.type == lab::mi::VoiceAction::Repitch) {   // back to a key still held: no new hit
        note_ = static_cast<float>(action.pitch);
    } else if (action.type == lab::mi::VoiceAction::Release) {
        noteHeld_ = false;
        adsr_.gateOff();
    }
}

// ---------------------------------------------------------------- one control block

/// The SEED and FREEZE inputs, sample by sample, taking the events of the block as they come.
void Engine::readGates(int n)
{
    const int seedFrom = choice(kRoleSeedSrc), freezeFrom = choice(kRoleFrzSrc);
    const bool freezeKnob = knobOn(kRoleFreeze);
    noteStarted_ = false;
    control_.tickNumber = -1;
    for (int i = 0; i < n; ++i) {
        while (!settling_ && numEvents_ > 0 && events_[firstEvent_].at <= static_cast<double>(now_ + i)) {
            const Event &event = events_[firstEvent_];
            apply(event);
            if (event.type == Event::kTransport) {
                transportSeen_ = true;
                const double late = std::clamp(static_cast<double>(now_ + i) - event.at, 0.0, 256.0);
                seedClock_.set(transport_, knobs_[kRoleSeedRate], sampleRate(), late);
                freezeClock_.set(transport_, knobs_[kRoleFrzRate], sampleRate(), late);
            }
            firstEvent_ = (firstEvent_ + 1) % kQueue;
            --numEvents_;
        }
        const bool notes = noteHeld_ && !noteDip_;   // every note-on goes low for one sample
        noteDip_ = false;
        GateClock::Sample seedClock{false, false}, freezeClock{false, false};
        if (!settling_) {
            seedClock = seedClock_.next();
            // Behind a rate converter the host's first transport comes a few ms after the first sample. A clock
            // that ran before it would tick at once and then stop, and let go of a reopened recording.
            if (transportSeen_ || !heldFromSave_)
                freezeClock = freezeClock_.next();
        }
        const bool seed = seedFrom == kGateNotes ? notes : (seedFrom == kGateClock && seedClock.gate);
        if (seedFrom == kGateClock && seedClock.tick)
            control_.tickNumber = seedClock_.number();
        seedFlags_ = stmlib::ExtractGateFlags(seedFlags_, seed);
        control_.seed[i] = seedFlags_;
        control_.freeze[i] = freezeKnob || (freezeFrom == kGateNotes ? noteHeld_ : (freezeFrom == kGateClock && freezeClock.gate));
    }
    control_.seedPatched = seedFrom != kGateOff;
    control_.latched = knobOn(kRoleSeedLatch);
}

bool Engine::mayChange()
{
    if (changing_.load(std::memory_order_relaxed))
        return true;   // only this thread sets it, and whoever saves has seen it
    changing_.store(true, std::memory_order_seq_cst);
    if (!saving_.load(std::memory_order_seq_cst))
        return true;
    changing_.store(false, std::memory_order_seq_cst);
    return false;
}

/// Settles whether this block is frozen from end to end, and lets go of the recording only when no one is
/// saving it. True: nothing that a save reads changes in this block.
bool Engine::holdFreeze(int n)
{
    bool *const freeze = control_.freeze;
    if (heldFromSave_) {
        // A project saved while a note or a clock held Freeze. That input speaks again when it next goes
        // high; until then the recording stays held.
        const bool speaks = std::any_of(freeze, freeze + n, [](bool f) { return f; });
        heldFromSave_ = !speaks && choice(kRoleFrzSrc) != kGateOff;
        if (heldFromSave_ || speaks)
            std::fill(freeze, freeze + n, true);
    }
    const bool held = std::all_of(freeze, freeze + n, [](bool f) { return f; });
    if (held)
        return true;
    if (mayChange())
        return false;
    std::fill(freeze, freeze + n, true);
    return true;
}

void Engine::readSources(int n, const float *inL, const float *inR)
{
    bool hit = noteStarted_;
    if (fx_) {
        // The follower and the hit detector run at 48 kHz: repeat samples at the lower rates.
        float mono[kMaxBlock];
        for (int i = 0; i < kMaxBlock; ++i) {
            const int k = i * n / kMaxBlock;
            mono[i] = 0.5f * (inL[k] + inR[k]);
        }
        follower_.process(mono, kMaxBlock);
        for (float &x : mono)
            x = std::clamp(x, -1.f, 1.f);   // hot input makes the detector's gain run away
        if (onsets_.Process(mono, kMaxBlock) && !noteHeld_) {
            adsr_.trigger();
            hit = true;
        }
    }
    constexpr double seconds = 1.0 / kControlRate;
    float pressure = channelPressure_;
    for (const float p : notePressure_)
        pressure = std::max(pressure, p);
    sources_.adsr = adsr_.process(static_cast<float>(seconds), knobs_[kRoleEnvAttack], knobs_[kRoleEnvDecay],
                                  knobs_[kRoleEnvSustain], knobs_[kRoleEnvRelease]);
    sources_.strip = strip_;
    sources_.bend = bend_;
    sources_.velocity = velocity_;
    sources_.pressure = pressure;
    sources_.follower = follower_.level();
    const bool phaseNote = knobOn(kRoleLfoPhase);
    for (int j = 0; j < kNumJacks; ++j) {
        jacks_[j].src = choice(jackRole(j, kJackSrc));
        jacks_[j].shape = choice(jackRole(j, kJackLfo));
        const bool tick = lfoClocks_[j].advance(seconds);
        if (phaseNote && hit)
            lfos_[j].restart();
        if (jacks_[j].src == lab::mi::kSrcLfo)
            lfos_[j].process(jacks_[j].shape, phaseNote, tick, lfoClocks_[j].phase(), lfoClocks_[j].hz(), seconds, random_);
    }
}

/// What a jack's input reads, in the module's units: full scale (5 V) is 1, or 60 semitones on Pitch.
Engine::JackInput Engine::readJack(int jack)
{
    const int src = jacks_[jack].src;
    if (src == lab::mi::kSrcUnpatched) {
        jackLp_[jack] = 0.f;
        return {};
    }
    const float above = notePlayed_ || synth_ ? note_ - knobs_[kRoleNoteBase] : 0.f;
    float value = 0.f;
    if (src == lab::mi::kSrcLfo)
        value = lfos_[jack].value();
    else if (src != lab::mi::kSrcNote)
        value = sources_.of(src);
    else if (jack == kJackPitch)
        value = above / 24.f;   // a semitone per note
    else if (jack == kJackDensity)
        value = above / 60.f;   // 1 V per octave
    else
        value = lab::mi::noteContinuous(above, 0.f);
    if (jack == kJackPitch)
        return {true, std::clamp(24.f * value, -60.f, 60.f)};
    // cv_reader.cc's smoothing, but not for what comes with a note: it has to be there before the grain.
    const float coefficient = src == lab::mi::kSrcNote || src == lab::mi::kSrcVelocity || snap_ || jack == kJackDensity ? 1.f
        : (jack == kJackAssign ? 0.1f : 0.5f);
    jackLp_[jack] += coefficient * (value - jackLp_[jack]);
    return {true, jackLp_[jack]};
}

/// What the assignable jack adds to a mix setting (beads.cc: the 0.002 hides the input's noise).
float Engine::assigned(int destination) const
{
    if (choice(kRoleAssignTo) != destination)
        return 0.f;
    return std::clamp(jackLp_[kJackAssign] * assignAmount_.value, -1.f, 1.f) - 0.002f;
}

void Engine::readControls()
{
    ControlBlock &c = control_;
    const lab::mi::JackUse uses = lab::mi::jackUse(jacks_, kNumJacks);
    stripLp_ = snap_ ? strip_ : stripLp_ + kPotSmoothing * (strip_ - stripLp_);
    const auto amount = [&](Role role) { return attenuverter(knobs_[role]); };
    const auto parameter = [&](Pot &pot, float target, int index, int jack) {
        beads::RandomizedParameter p;
        const JackInput in = readJack(jack);
        p.base = pot.read(target, snap_);
        p.attenuverter = amounts_[index].read(amount(static_cast<Role>(kRoleTimeAmt + index)), snap_);
        p.cv = in.cv;
        p.has_cv = in.patched;
        return p;
    };
    beads::Parameters &p = c.parameters;
    p.time = parameter(time_, std::min(knobs_[kRoleTime], kPotTop), 0, kJackTime);
    p.size = parameter(size_, std::min(knobs_[kRoleSize], kPotTop), 1, kJackSize);
    p.shape = parameter(shape_, std::min(knobs_[kRoleShape], kPotTop), 2, kJackShape);
    p.pitch = parameter(pitch_, pitchLaw(knobs_[kRolePitch]), 3, kJackPitch);
    p.monophonic_mode = false;
    if (synth_) {
        p.time.base = std::min(p.time.base + (uses.strip ? 0.f : stripLp_), kWaveTop);
        p.time.attenuverter = std::clamp(p.time.attenuverter, -kWaveTop, kWaveTop);
        const int fixed = choice(kRoleKeyFixed);
        const float note = fixed > 0 ? static_cast<float>(lab::mi::kPitchFixedLowest - 1 + fixed) : note_;
        p.pitch.cv = note - 48.f + (uses.bend ? 0.f : bend_ * knobs_[kRoleBend]);   // C3 = 0
        p.pitch.has_cv = true;
    }

    c.density.base = density_.read(std::min(knobs_[kRoleDensity], kPotTop), snap_);
    const float densityAmount = densityAmount_.read(knobs_[kRoleDensityAmt], snap_);
    c.density.cv = std::clamp(readJack(kJackDensity).cv * densityAmount, -1.f, 1.f);

    assignAmount_.read(knobs_[kRoleAssignAmt], snap_);
    readJack(kJackAssign);
    const auto mix = [&](int index, Role role) {   // beads.cc: 1.005, so that the pot reaches the end
        const float knob = mix_[index].read(std::min(knobs_[role], kPotTop), snap_);
        return std::clamp(knob * 1.005f + assigned(index), 0.f, 1.f);
    };
    c.mix.dry_wet = mix(1, kRoleDryWet);
    c.mix.reverb_amount = mix(2, kRoleReverb);
    c.mix.output_gate = false;
    if (fx_) {
        c.mix.feedback = mix(0, kRoleFeedback);
    } else {
        // The middle of the bank's share of the FEEDBACK knob. The jack: 100 % is all 12, or 1 per note.
        float bank = static_cast<float>(choice(kRoleBank));
        if (choice(kRoleAssignTo) == 0) {
            if (jacks_[kJackAssign].src == lab::mi::kSrcNote)
                bank += lab::mi::noteSteps(note_, knobs_[kRoleNoteBase], assignAmount_.value);
            else
                bank += 12.f * jackLp_[kJackAssign] * assignAmount_.value;
        }
        c.mix.feedback = std::clamp((bank + 0.5f) / 12.f, 0.f, 1.f);
    }
    c.quality = std::clamp(choice(kRoleQuality), 0, 3);
    const float velocity = knobs_[kRoleVelocity];
    toneLevel_ = knobOn(kRoleDrone) ? 1.f : sources_.adsr * (1.f - velocity + velocity * toneVelocity_);
}

void Engine::process(const float *inL, const float *inR, float *outL, float *outR)
{
    const int n = block();
    readKnobs();
    readGates(n);
    const bool held = holdFreeze(n);
    readSources(n, inL, inR);
    readControls();
    snap_ = false;
    if (testNanAtBlock_ >= 0 && testNanAtBlock_-- == 0)
        control_.mix.dry_wet = std::numeric_limits<float>::quiet_NaN();   // test hook only (see the constructor)
    {
        const Dice dice(dice_);
        if (fx_)
            fx_->process(control_, gainSetting(choice(kRoleInputGain)), inL, inR, outL, outR);
        else
            synth_->process(control_, toneLevel_, outL, outR);
    }
    now_ += n;

    // A last line of defence, never reached with the input cleaned and clipped: silence, and a new start
    // (in the effect, with an empty recording).
    if (!std::all_of(outL, outL + n, [](float x) { return std::isfinite(x); })
        || !std::all_of(outR, outR + n, [](float x) { return std::isfinite(x); })) {
        std::fill(outL, outL + n, 0.f);
        std::fill(outR, outR + n, 0.f);
        ++nonFiniteResets_;
        if (!mayChange())
            return;   // the recording is being saved: next block
        heldFromSave_ = false;
        if (fx_)
            fx_->restart();
        else
            synth_->reset(false);
    }

    if (settling_)
        return;
    if (fx_)
        fx_->note(time_.still.value());
    if (!held || !changing_.load(std::memory_order_relaxed))
        return;
    // Just caught. The recording lies still from here on. The synth's grains don't (they keep sounding),
    // so what a save gets is a copy of them as they are now.
    if (synth_)
        synth_->save(heldChord_);
    changing_.store(false, std::memory_order_seq_cst);
}

void Engine::reset()
{
    firstEvent_ = numEvents_ = 0;
    now_ = 0;
    notes_.reset();
    std::fill(std::begin(notePressure_), std::end(notePressure_), 0.f);
    noteHeld_ = noteDip_ = noteStarted_ = notePlayed_ = false;
    note_ = 48.f;
    adsr_.reset();
    follower_.reset();
    for (int j = 0; j < kNumJacks; ++j) {
        lfoClocks_[j].reset();
        lfos_[j].reset();
    }
    seedClock_.reset();
    freezeClock_.reset();
    readKnobs();
    seedClock_.set(transport_, knobs_[kRoleSeedRate], sampleRate(), 0.0);
    freezeClock_.set(transport_, knobs_[kRoleFrzRate], sampleRate(), 0.0);
    seedFlags_ = stmlib::GATE_FLAG_LOW;
    snap_ = true;
    if (fx_)
        fx_->quiet();
    else
        synth_->reset(!changing_.load(std::memory_order_relaxed));   // a held chord stays
}

// ---------------------------------------------------------------- quality

bool Engine::wantsChange() const
{
    if (!fx_ || (fx_->quality() == choice(kRoleQuality) && fx_->mono() == mono_))
        return false;
    return changing_.load(std::memory_order_relaxed);   // not while the recording is held
}

bool Engine::change()
{
    if (!mayChange())
        return false;
    const double from = sampleRate();
    fx_->configure(std::clamp(choice(kRoleQuality), 0, 3), mono_);
    // The waiting events count samples at the old rate.
    const double ratio = sampleRate() / from;
    for (int e = 0; e < numEvents_; ++e) {
        Event &event = events_[(firstEvent_ + e) % kQueue];
        event.at = static_cast<double>(now_) + (event.at - static_cast<double>(now_)) * ratio;
    }
    seedClock_.set(transport_, knobs_[kRoleSeedRate], sampleRate(), 0.0);
    freezeClock_.set(transport_, knobs_[kRoleFrzRate], sampleRate(), 0.0);
    return true;
}

// ---------------------------------------------------------------- saving

bool Engine::saveHeld(std::vector<uint8_t> &out)
{
    saving_.store(true, std::memory_order_seq_cst);
    const bool held = !changing_.load(std::memory_order_seq_cst);
    if (held) {
        if (fx_)
            fx_->save(out);
        else
            out = heldChord_;
    }
    saving_.store(false, std::memory_order_seq_cst);
    return held;
}

bool Engine::loadHeld(uint32_t version, std::span<const uint8_t> content)
{
    if (version != sectionVersion())
        return false;
    if (fx_) {
        float time = 0.f;
        if (!fx_->load(content, time))
            return false;
        mono_ = fx_->mono();
        // The pot's own small dead zone sits where it was, so Time points at the same moment.
        time_.still.Init(0.001f);
        time_.still.Process(time, 0.f);
    } else {
        if (!synth_->load(content))
            return false;
        heldChord_.assign(content.begin(), content.end());
    }
    heldFromSave_ = true;
    changing_.store(false, std::memory_order_seq_cst);
    return true;
}

void Engine::settle()
{
    readKnobs();
    if (!fx_)
        return;
    const bool held = !changing_.load(std::memory_order_relaxed);
    if (!held) {
        if (fx_->quality() != choice(kRoleQuality) || fx_->mono() != mono_)
            fx_->configure(std::clamp(choice(kRoleQuality), 0, 3), mono_);
        fx_->setDelay(knobs_[kRoleSize] > 0.99f);
    }
    fx_->settleGain(gainSetting(choice(kRoleInputGain)));
    settling_ = true;
    const float silence[kMaxBlock] = {};
    float out[2][kMaxBlock];
    for (int i = 0; i < kControlRate / 10; ++i)
        process(silence, silence, out[0], out[1]);
    settling_ = false;
    now_ = 0;
    fx_->settled();
    snap_ = true;
}

} // namespace beads_plugin
