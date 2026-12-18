// SPDX-License-Identifier: MIT

#include "PVoiceEngine.h"

#include "plaits/dsp/dsp.h"
#include "plaits/dsp/voice.h"
#include "stmlib/utils/buffer_allocator.h"

#include <algorithm>
#include <cmath>
#include <new>

namespace pvoice {

namespace {

constexpr float kBlocksPerSecond = 48000.f / Engine::kBlock;

// Per-block one-pole coefficients of the module's pot controllers (plaits/ui.cc, Ui::Init), run
// once per block as Ui::Poll() is. 1 = not smoothed (discrete, or not a pot on the module).
float smoothingCoefficient(int role)
{
    switch (role) {
    case kRoleTune:        // FREQUENCY pot
    case kRoleHarmonics:
    case kRoleTimbreEnv:   // attenuverters
    case kRoleMorphEnv:
    case kRolePitchEnv: return 0.005f;
    case kRoleTimbre:
    case kRoleMorph:
    case kRoleDecay:       // hidden parameters take the smoothed value of the MORPH/TIMBRE pots
    case kRoleColour:
    case kRoleOutAux:      // not a pot on the module; smoothed like one so a sweep doesn't zipper
        return 0.01f;
    default: return 1.f;
    }
}

// Pressure and the mod wheel act like a hand on TIMBRE / MORPH: the same smoothing as those pots.
constexpr float kPerformanceSmoothing = 0.01f;

// A released voice counts as silent after this many blocks below kSilence (200 ms).
constexpr int kSilentBlocks = 800;
constexpr float kSilence = 1e-4f;   // -80 dB re the voice's full scale

struct Layout
{
    int voices;
    bool legato;
};
// The spec's Voices list: Mono, Legato, 2, 4, 6, 8.
constexpr Layout kLayouts[6] = {{1, false}, {1, true}, {2, false}, {4, false}, {6, false}, {8, false}};

} // namespace

struct Engine::VoiceState
{
    plaits::Voice voice;
    alignas(16) char ram[16384];   // as plaits.cc: shared_buffer[16384], shared by all engines
    plaits::Patch patch{};
    plaits::Modulations modulations{};
    float pitch = 60.f;            // MIDI note being played
    float glidePitch = 60.f;       // pitch after Glide
    float glideStep = 0.f;
    int glideBlocks = 0;
    float pitchLp = 60.f;          // ui.cc: ONE_POLE(pitch_lp_, modulations_->note, 0.7f)
    bool snapPitch = true;
    float velocity = 1.f;
    bool gate = false;
    int lowBlocks = 0;             // blocks to hold TRIG low before raising it (retrigger)
    int pulseBlocks = 0;           // Ping: blocks left of the LEVEL pulse
    float polyPressure = 0.f;
    float pressureLp = 0.f;
    float vca = 0.f;               // Drone
    int silentBlocks = kSilentBlocks;
    lab::mi::WanderNotePhase wanderNote;            // Note mode: this voice's own phase
    lab::mi::WanderStream wanderTimbre, wanderMorph;
    plaits::Voice::Frame frames[kBlock];
};

// The firmware's plaits::Voice is a static global, so it starts as zero bytes, and Voice::Init()
// relies on that: it leaves some members unset. `new VoiceState[n]()` value-initializes (zero, then
// the default member initializers), which gives the same start. Plain `new VoiceState[n]` would
// leave recycled heap bytes there (review B1: hangs and crashes with a perturbed heap).
Engine::Engine() : voices_(new VoiceState[kMaxVoices]()), wanderRandom_(lab::mi::wanderSeed(this))
{
    std::copy(std::begin(kRoleDefaults), std::end(kRoleDefaults), targets_);
    std::copy(std::begin(kRoleDefaults), std::end(kRoleDefaults), smoothed_);
    pitchCorrection_ = -12.f * std::log2(plaits::kSampleRate / plaits::kCorrectedSampleRate);
    reset();
}

Engine::~Engine() = default;

void Engine::reset()
{
    // Every voice as at power-up: zeroed, then Voice::Init(), as plaits.cc does. No old tails
    // survive a reset (setActive / setProcessing). No allocation: placement into the same memory.
    for (int i = 0; i < kMaxVoices; ++i) {
        VoiceState *v = &voices_[i];
        v->~VoiceState();
        v = new (v) VoiceState();
        stmlib::BufferAllocator allocator(v->ram, sizeof(v->ram));
        v->voice.Init(&allocator);
    }
    allocator_.reset();
    const Layout layout = kLayouts[std::clamp(static_cast<int>(std::lround(targets_[kRoleVoices])), 0, 5)];
    allocator_.setActiveVoices(std::min(layout.voices, kMaxVoices));
    allocator_.setLegato(layout.legato);
    wanderClock_.reset();
    snap_ = true;
}

void Engine::setTransport(const lab::mi::Transport &transport)
{
    wanderClock_.beginHostBlock(transport, static_cast<int>(std::lround(targets_[kRoleWanderClock])),
                                static_cast<int>(std::lround(targets_[kRoleWanderDiv])));
}

void Engine::updateVoiceLayout()
{
    const Layout layout = kLayouts[std::clamp(static_cast<int>(std::lround(targets_[kRoleVoices])), 0, 5)];
    allocator_.setLegato(layout.legato);
    const int voices = std::min(layout.voices, kMaxVoices);
    if (voices != allocator_.activeVoices()) {
        allNotesOff();   // held notes are released; their sound decays as after a note-off
        allocator_.reset();
        allocator_.setActiveVoices(voices);
    }
}

void Engine::noteOn(int pitch, int32_t noteId, float velocity)
{
    applyAction(allocator_.noteOn(pitch, noteId, velocity));
}

void Engine::noteOff(int pitch, int32_t noteId)
{
    applyAction(allocator_.noteOff(pitch, noteId));
}

void Engine::polyPressure(int pitch, int32_t noteId, float pressure)
{
    const int voice = allocator_.findVoice(pitch, noteId);
    if (voice >= 0)
        voices_[voice].polyPressure = pressure;
}

void Engine::allNotesOff()
{
    lab::mi::VoiceAction actions[kMaxVoices];
    const int n = allocator_.releaseAll(actions);
    for (int i = 0; i < n; ++i)
        applyAction(actions[i]);
}

void Engine::applyAction(const lab::mi::VoiceAction &action)
{
    if (action.voice < 0 || action.type == lab::mi::VoiceAction::None)
        return;
    VoiceState &v = voices_[action.voice];
    if (action.type == lab::mi::VoiceAction::Release) {
        v.gate = false;
        return;
    }

    const bool silent = v.silentBlocks >= kSilentBlocks;
    const float glideSeconds = targets_[kRoleGlide];
    v.pitch = static_cast<float>(action.pitch);
    v.velocity = action.velocity;
    // Glide: Mono and Legato only, from the pitch the voice is sounding, never out of silence.
    // Linear in semitones, taking Glide seconds whatever the interval (builder's choice, NOTES.md).
    if (allocator_.activeVoices() == 1 && glideSeconds > 0.f && !silent) {
        v.glideBlocks = std::max(1, static_cast<int>(glideSeconds * kBlocksPerSecond));
        v.glideStep = (v.pitch - v.glidePitch) / static_cast<float>(v.glideBlocks);
    } else {
        v.glideBlocks = 0;
        v.glidePitch = v.pitch;
    }

    if (action.type == lab::mi::VoiceAction::Start) {
        if (silent)
            v.snapPitch = true;      // start the pitch smoothing at the new note
        v.lowBlocks = v.gate ? 1 : 0;   // TRIG must go low for a block before it can rise again
        v.pulseBlocks = kPingPulseBlocks + v.lowBlocks;
        v.gate = true;
        v.silentBlocks = 0;
        v.polyPressure = 0.f;
        v.pressureLp = 0.f;
        v.wanderNote.restart();   // Wander Note mode: a new value per note
    }
    // Repitch (legato, or Mono returning to a held note): new pitch and velocity, no trigger.
}

void Engine::render(float *left, float *right)
{
    for (int r = 0; r < kNumRoles; ++r) {
        if (snap_)
            smoothed_[r] = targets_[r];   // exact: no glide after loading a state or a reset
        else
            smoothed_[r] += smoothingCoefficient(r) * (targets_[r] - smoothed_[r]);
    }
    modWheelLp_ = snap_ ? modWheel_ : modWheelLp_ + kPerformanceSmoothing * (modWheel_ - modWheelLp_);
    snap_ = false;

    std::fill(left, left + kBlock, 0.f);

    const int engine = std::clamp(static_cast<int>(std::lround(targets_[kRoleEngine])), 0, plaits::kMaxEngines - 1);
    const int mode = std::clamp(static_cast<int>(std::lround(targets_[kRoleMode])), 0, 2);
    const float velocityAmount = targets_[kRoleVelocity];
    const float pressureAmount = targets_[kRolePressure];
    const float outAux = std::clamp(smoothed_[kRoleOutAux], 0.f, 1.f);
    const float bend = bend_ * targets_[kRoleBendRange];
    const float fadeStep = 1.f / (kDroneFadeSeconds * 48000.f);
    // Wander: nothing at all at 0 % (bit-identical to no Wander).
    const float wander = targets_[kRoleWander] * targets_[kRoleWander];
    const int wanderMode = static_cast<int>(std::lround(targets_[kRoleWanderClock]));
    const double blockSeconds = kBlock / 48000.0;
    const double wanderRate = targets_[kRoleWanderRate];
    const bool clockTick = wanderClock_.advance(blockSeconds, wanderRate);   // Tempo / Free
    const float wanderSteps = targets_[kRoleWanderSteps];

    // Velocity 0 % = the module's unpatched ping: LEVEL is not patched at all.
    const bool levelPatched = mode == kModeGate || (mode == kModePing && velocityAmount > 0.f);

    for (int i = 0; i < kMaxVoices; ++i) {
        VoiceState &v = voices_[i];
        if (!v.gate && v.silentBlocks >= kSilentBlocks)
            continue;

        // How far velocity reaches LEVEL: 0 % -> always full level, 100 % -> level = velocity.
        // (Builder's mapping; the spec fixes only the end points' meaning. NOTES.md.)
        const float level = (1.f - velocityAmount) + velocityAmount * v.velocity;

        const float pressureTarget = std::max(v.polyPressure, channelPressure_);
        v.pressureLp += kPerformanceSmoothing * (pressureTarget - v.pressureLp);

        // Wander: each voice its own two streams; Tempo/Free tick on the shared grid, Note on
        // this voice's own phase.
        const bool noteTick = v.wanderNote.advance(blockSeconds, wanderRate);
        float wanderTimbre = 0.f, wanderMorph = 0.f;
        if (wander > 0.f) {
            const bool tick = wanderMode == lab::mi::kWanderNote ? noteTick : clockTick;
            const float phase = wanderMode == lab::mi::kWanderNote ? v.wanderNote.phase() : wanderClock_.phase();
            wanderTimbre = wander * kWanderTimbreDepth * v.wanderTimbre.process(tick, wanderRandom_, wanderSteps, phase);
            wanderMorph = wander * kWanderMorphDepth * v.wanderMorph.process(tick, wanderRandom_, wanderSteps, phase);
        }

        plaits::Patch &p = v.patch;
        p.note = smoothed_[kRoleTune];
        p.harmonics = smoothed_[kRoleHarmonics];
        p.timbre = std::clamp(smoothed_[kRoleTimbre] + pressureAmount * v.pressureLp + wanderTimbre, 0.f, 1.f);
        p.morph = std::clamp(smoothed_[kRoleMorph] + modWheelLp_ + wanderMorph, 0.f, 1.f);
        p.timbre_modulation_amount = smoothed_[kRoleTimbreEnv];
        p.morph_modulation_amount = smoothed_[kRoleMorphEnv];
        // Drone: with TRIG unpatched the firmware adds the FM amount as a fixed detune; the spec
        // forces it to 0 there.
        p.frequency_modulation_amount = mode == kModeDrone ? 0.f : smoothed_[kRolePitchEnv];
        p.engine = engine;
        p.decay = smoothed_[kRoleDecay];
        p.lpg_colour = smoothed_[kRoleColour];

        if (v.glideBlocks > 0) {
            v.glidePitch += v.glideStep;
            if (--v.glideBlocks == 0)
                v.glidePitch = v.pitch;
        }
        const float note = v.glidePitch + bend + pitchCorrection_;
        if (v.snapPitch)
            v.pitchLp = note;
        else
            v.pitchLp += 0.7f * (note - v.pitchLp);
        v.snapPitch = false;

        plaits::Modulations &m = v.modulations;
        m = plaits::Modulations{};
        m.note = v.pitchLp;
        m.trigger_patched = mode != kModeDrone;
        m.level_patched = levelPatched;
        if (v.lowBlocks > 0) {
            --v.lowBlocks;
            m.trigger = 0.f;
        } else {
            m.trigger = v.gate ? 1.f : 0.f;
        }
        if (mode == kModePing)
            m.level = v.pulseBlocks > 0 ? level : 0.f;
        else if (mode == kModeGate)
            m.level = v.gate ? level : 0.f;
        if (v.pulseBlocks > 0)
            --v.pulseBlocks;

        v.voice.Render(p, m, v.frames, kBlock);

        // The DSP writes 16-bit samples, inverted (voice.cc ChannelPostProcessor's negative
        // post-gain): invert back.
        const float vcaTarget = v.gate ? level : 0.f;
        if (mode != kModeDrone)
            v.vca = 0.f;
        float peak = 0.f;
        for (int s = 0; s < kBlock; ++s) {
            float x = -((1.f - outAux) * static_cast<float>(v.frames[s].out) + outAux * static_cast<float>(v.frames[s].aux))
                      / 32768.f;
            if (mode == kModeDrone) {
                if (v.vca < vcaTarget)
                    v.vca = std::min(vcaTarget, v.vca + fadeStep);
                else if (v.vca > vcaTarget)
                    v.vca = std::max(vcaTarget, v.vca - fadeStep);
                x *= v.vca;
            }
            peak = std::max(peak, std::fabs(x));
            left[s] += x * kVoiceGain;
        }
        if (v.gate || peak > kSilence) {
            v.silentBlocks = 0;
        } else if (++v.silentBlocks >= kSilentBlocks) {
            allocator_.setIdle(i);
        }
    }
    std::copy(left, left + kBlock, right);
}

} // namespace pvoice
