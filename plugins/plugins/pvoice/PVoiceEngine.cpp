// SPDX-License-Identifier: MIT

#include "PVoiceEngine.h"

#include "engine/OutputPair.h"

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
    case jackRole(kJackTimbre, kJackAmt):    // jack amounts: attenuverters
    case jackRole(kJackMorph, kJackAmt):
    case jackRole(kJackHarmonics, kJackAmt):
    case jackRole(kJackFm, kJackAmt):
    case jackRole(kJackModel, kJackAmt):
    case jackRole(kJackLevel, kJackAmt):
    case kRoleTimbreEnv:   // attenuverters
    case kRoleMorphEnv:
    case kRolePitchEnv: return 0.005f;
    case kRoleTimbre:
    case kRoleMorph:
    case kRoleDecay:       // hidden parameters take the smoothed value of the MORPH/TIMBRE pots
    case kRoleColour:
    case kRoleOutAux:      // not a pot on the module; smoothed like one so a sweep doesn't zipper
    case kRoleSpread:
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
    // spec v1.4
    lab::mi::Adsr adsr;                             // one ADSR per voice
    lab::mi::LfoVoice lfo[kNumJacks];               // per jack: Note-phase, own random values
    float noteSource = 60.f;                        // the MIDI note played (Note source, Pitch Fixed)
    bool latchPending = false;                      // chord engines: take the chord at note-on
    float latchedHarmonics = 0.f;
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
    for (auto &clock : jackClocks_)
        clock.reset();
    snap_ = true;
    outputPair_.reset();
}

void Engine::setTransport(const lab::mi::Transport &transport)
{
    wanderClock_.beginHostBlock(transport, static_cast<int>(std::lround(targets_[kRoleWanderClock])),
                                static_cast<int>(std::lround(targets_[kRoleWanderDiv])));
    transport_ = transport;
    for (int j = 0; j < kNumJacks; ++j)
        jackClocks_[j].beginHostBlock(transport, jackSettings(j).rate);
}

lab::mi::JackSettings Engine::jackSettings(int jack) const
{
    lab::mi::JackSettings j = lab::mi::readJack(targets_, smoothed_, jackRole(jack, kJackSrc));
    const int patch = static_cast<int>(std::lround(targets_[kRolePatch]));
    if (patch > 0 && patch < kNumPatchPresets)   // page-1 fallback: the named setup overrides its jacks
        for (const PatchCable &c : kPatchPresets[patch].cables)
            lab::mi::applyPatchCable(j, c, jack);
    return j;
}

int Engine::effectiveMode() const
{
    const int patch = static_cast<int>(std::lround(targets_[kRolePatch]));
    if (patch > 0 && patch < kNumPatchPresets && kPatchPresets[patch].mode >= 0)
        return kPatchPresets[patch].mode;
    return std::clamp(static_cast<int>(std::lround(targets_[kRoleMode])), 0, 3);
}

int Engine::effectivePitch() const
{
    const int patch = static_cast<int>(std::lround(targets_[kRolePatch]));
    if (patch > 0 && patch < kNumPatchPresets && kPatchPresets[patch].pitch >= 0)
        return kPatchPresets[patch].pitch;
    return static_cast<int>(std::lround(targets_[kRolePitch]));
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
        v.adsr.gateOff();
        return;
    }
    v.noteSource = static_cast<float>(action.pitch);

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
        v.adsr.gateOn();          // from its current level
        v.latchPending = true;    // chord engines: the chord is taken at this note-on
        if (targets_[kRoleLfoPhase] >= 0.5f)
            for (auto &lfo : v.lfo)
                lfo.restart();    // LFO Phase Note: per voice
    }
    // Repitch (legato, or Mono returning to a held note): new pitch and velocity, no trigger.
}

void Engine::render(float *left, float *right)
{
    lab::mi::smoothRoles(targets_, smoothed_, kNumRoles, snap_, smoothingCoefficient);
    modWheelLp_ = snap_ ? modWheel_ : modWheelLp_ + kPerformanceSmoothing * (modWheel_ - modWheelLp_);
    snap_ = false;

    std::fill(left, left + kBlock, 0.f);

    const int engine = std::clamp(static_cast<int>(std::lround(targets_[kRoleEngine])), 0, plaits::kMaxEngines - 1);
    const int mode = effectiveMode();
    const float velocityAmount = targets_[kRoleVelocity];
    const float pressureAmount = targets_[kRolePressure];
    const float outAux = std::clamp(smoothed_[kRoleOutAux], 0.f, 1.f);
    // Outputs (spec v1.7, engine/OutputPair.h). With one output heard (Out > Aux exactly 0 or 100 %)
    // and Spread exactly 0 the code below is the pre-v1.7 code, so those projects (the default
    // included) sound bit for bit as before. Otherwise OUT and AUX are summed over the voices
    // separately, then blended, spread and level-matched.
    const bool pair = smoothed_[kRoleSpread] != 0.f || (outAux != 0.f && outAux != 1.f);
    float sumOut[kBlock], sumAux[kBlock];
    if (pair) {
        std::fill(sumOut, sumOut + kBlock, 0.f);
        std::fill(sumAux, sumAux + kBlock, 0.f);
    } else {
        outputPair_.reset();
    }
    const float fadeStep = 1.f / (kDroneFadeSeconds * 48000.f);
    // Wander: nothing at all at 0 % (bit-identical to no Wander).
    const float wander = targets_[kRoleWander] * targets_[kRoleWander];
    const int wanderMode = static_cast<int>(std::lround(targets_[kRoleWanderClock]));
    const double blockSeconds = kBlock / 48000.0;
    const double wanderRate = targets_[kRoleWanderRate];
    const bool clockTick = wanderClock_.advance(blockSeconds, wanderRate);   // Tempo / Free
    const float wanderSteps = targets_[kRoleWanderSteps];

    // ---- Jacks (spec v1.4). A source picked on any jack stops doing its default job. ----
    lab::mi::JackSettings jacks[kNumJacks];
    bool jackTick[kNumJacks];
    float jackPhase[kNumJacks];
    double jackHz[kNumJacks];
    for (int j = 0; j < kNumJacks; ++j) {
        jacks[j] = jackSettings(j);
        jackTick[j] = jackClocks_[j].advance(blockSeconds);
        jackPhase[j] = jackClocks_[j].phase();
        jackHz[j] = jackClocks_[j].hz();
    }
    const lab::mi::JackUse uses = lab::mi::jackUse(jacks, kNumJacks);
    const bool usesStrip = uses.strip, usesBend = uses.bend, usesPressure = uses.pressure;
    const float bend = usesBend ? 0.f : bend_ * targets_[kRoleBendRange];
    const bool lfoPhaseNote = targets_[kRoleLfoPhase] >= 0.5f;
    const int pitchSetting = effectivePitch();
    const float noteBase = targets_[kRoleNoteBase];
    const bool chordEngine = isChordEngine(engine);
    // Chords change at note-on in Ping, Gate and ADSR; straight away in Drone and Legato.
    const bool latchChords = chordEngine && mode != kModeDrone && !allocator_.legato();
    // The strip's default job: on the chord engines, step up the chord list from Harmonics; on the
    // others, add to Morph.
    // Chord steps read the strip's latest value, not the smoothed one (Review 3, finding 1): a note
    // played together with a strip move takes the new chord. Steps are whole chords anyway.
    const float stripChords = chordEngine && !usesStrip
                                  ? std::floor(modWheel_ * kNumChords + 1e-4f) / (1.02f * kNumChords) : 0.f;
    const float stripMorph = !chordEngine && !usesStrip ? modWheelLp_ : 0.f;
    const float envA = targets_[kRoleEnvAttack], envD = targets_[kRoleEnvDecay];
    const float envS = targets_[kRoleEnvSustain], envR = targets_[kRoleEnvRelease];
    // ApplyModulations (voice.cc) shapes an attenuverter a as a * max(|a| - 0.05, 0.05) * 1.05:
    // 0.9975 at 100 %. External values are divided by that, so Amt 100 % is exactly the spec's
    // "full range" / "24 semitones" / "1 semitone per note".
    constexpr float kAttenuverterAt100 = (1.f - 0.05f) * 1.05f;

    // Velocity 0 % = the module's unpatched ping: LEVEL is not patched at all.
    // Level jack (owner, 2026-12-19, "sure" to an LFO tremolo): a cable in LEVEL. With any Src
    // LEVEL counts as patched, as on the module (accent + LPG follow it), in every Mode.
    const bool levelJack = jacks[kJackLevel].src != lab::mi::kSrcUnpatched;
    const bool levelPatched = levelJack || mode == kModeGate || mode == kModeAdsr || (mode == kModePing && velocityAmount > 0.f);

    for (int i = 0; i < kMaxVoices; ++i) {
        VoiceState &v = voices_[i];
        const float adsr = v.adsr.process(static_cast<float>(blockSeconds), envA, envD, envS, envR);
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

        // Sources for this voice.
        lab::mi::SourceValues sources;
        sources.adsr = adsr;
        sources.strip = modWheelLp_;
        sources.bend = bend_;
        sources.velocity = v.velocity;
        sources.pressure = v.pressureLp;
        float jackValue[kNumJacks] = {};
        for (int j = 0; j < kNumJacks; ++j) {
            const lab::mi::JackSettings &jk = jacks[j];
            if (jk.src == lab::mi::kSrcUnpatched)
                continue;
            if (jk.src == lab::mi::kSrcLfo)
                sources.lfo = v.lfo[j].process(jk.shape, lfoPhaseNote, jackTick[j], jackPhase[j], jackHz[j], blockSeconds,
                                               wanderRandom_);
            if (jk.src != lab::mi::kSrcNote) {
                jackValue[j] = sources.of(jk.src);
                continue;
            }
            // Note: continuous inputs spread pads 1-16 over 0..1; stepped inputs move whole steps;
            // FM moves 1 semitone per note (at Amt 100 %).
            switch (j) {
            case kJackFm: jackValue[j] = v.noteSource - noteBase; break;
            case kJackModel: jackValue[j] = lab::mi::noteSteps(v.noteSource, noteBase, jk.amt); break;
            case kJackHarmonics:
                jackValue[j] = chordEngine || isSixOpEngine(engine) ? lab::mi::noteSteps(v.noteSource, noteBase, jk.amt)
                                                                   : lab::mi::noteContinuous(v.noteSource, noteBase);
                break;
            default: jackValue[j] = lab::mi::noteContinuous(v.noteSource, noteBase); break;
            }
        }

        plaits::Patch &p = v.patch;
        plaits::Modulations &m = v.modulations;
        m = plaits::Modulations{};
        p.note = smoothed_[kRoleTune];
        p.harmonics = smoothed_[kRoleHarmonics];
        p.timbre = std::clamp(smoothed_[kRoleTimbre] + (usesPressure ? 0.f : pressureAmount * v.pressureLp) + wanderTimbre, 0.f, 1.f);
        p.morph = std::clamp(smoothed_[kRoleMorph] + stripMorph + wanderMorph, 0.f, 1.f);
        p.timbre_modulation_amount = smoothed_[kRoleTimbreEnv];
        p.morph_modulation_amount = smoothed_[kRoleMorphEnv];
        // Drone: with TRIG unpatched the firmware adds the FM amount as a fixed detune; the spec
        // forces it to 0 there.
        p.frequency_modulation_amount = mode == kModeDrone ? 0.f : smoothed_[kRolePitchEnv];
        p.engine = engine;
        p.decay = smoothed_[kRoleDecay];
        p.lpg_colour = smoothed_[kRoleColour];

        // Patched TIMBRE / MORPH / FM: as voice.cc with a cable detected (ui.cc normalization):
        // the *_patched flag is set, the jack's Amt is the attenuverter, the CV goes to
        // Modulations, and the internal envelope (Timbre/Morph/Pitch Env) no longer moves it.
        if (jacks[kJackTimbre].src != lab::mi::kSrcUnpatched) {
            m.timbre_patched = true;
            m.timbre = jackValue[kJackTimbre] / kAttenuverterAt100;
            p.timbre_modulation_amount = jacks[kJackTimbre].amt;
        }
        if (jacks[kJackMorph].src != lab::mi::kSrcUnpatched) {
            m.morph_patched = true;
            m.morph = jackValue[kJackMorph] / kAttenuverterAt100;
            p.morph_modulation_amount = jacks[kJackMorph].amt;
        }
        if (jacks[kJackFm].src != lab::mi::kSrcUnpatched) {
            m.frequency_patched = true;
            const float semitones = jacks[kJackFm].src == lab::mi::kSrcNote ? jackValue[kJackFm] : 24.f * jackValue[kJackFm];
            m.frequency = semitones / kAttenuverterAt100;
            p.frequency_modulation_amount = jacks[kJackFm].amt;
        }
        // HARMONICS: the CV adds to the knob (voice.cc); the jack's Amt scales it.
        float harmonicsCv = 0.f;
        if (jacks[kJackHarmonics].src != lab::mi::kSrcUnpatched) {
            const bool stepped = jacks[kJackHarmonics].src == lab::mi::kSrcNote && (chordEngine || isSixOpEngine(engine));
            const float step = 1.f / (1.02f * (chordEngine ? kNumChords : 32));
            harmonicsCv = stepped ? jackValue[kJackHarmonics] * step : jacks[kJackHarmonics].amt * jackValue[kJackHarmonics];
        }
        // MODEL: the CV adds to the engine choice, 23 engines per unit (voice.cc engine_quantizer_);
        // with TRIG patched the voice reads it at each trigger. Amt 100 % = +-12 engines; Note = 1
        // engine per note.
        if (jacks[kJackModel].src != lab::mi::kSrcUnpatched)
            m.engine = jacks[kJackModel].src == lab::mi::kSrcNote ? jackValue[kJackModel] / 23.f
                                                                   : jacks[kJackModel].amt * jackValue[kJackModel] * 12.f / 23.f;
        // Chords: the home chord (Harmonics) + the strip's steps + the jack, taken at note-on.
        if (latchChords) {
            if (v.latchPending)
                v.latchedHarmonics = std::clamp(targets_[kRoleHarmonics] + stripChords + harmonicsCv, 0.f, 1.f);
            p.harmonics = v.latchedHarmonics;
        } else {
            p.harmonics = std::clamp(p.harmonics + stripChords, 0.f, 1.f);
            m.harmonics = harmonicsCv;
        }
        v.latchPending = false;

        if (v.glideBlocks > 0) {
            v.glidePitch += v.glideStep;
            if (--v.glideBlocks == 0)
                v.glidePitch = v.pitch;
        }
        // Pitch Fixed: every note plays that pitch (plus Tune, Bend and the FM jack).
        const float played = pitchSetting > 0 ? static_cast<float>(lab::mi::kPitchFixedLowest - 1 + pitchSetting) : v.glidePitch;
        const float note = played + bend + pitchCorrection_;
        if (v.snapPitch)
            v.pitchLp = note;
        else
            v.pitchLp += 0.7f * (note - v.pitchLp);
        v.snapPitch = false;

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
        else if (mode == kModeAdsr)
            m.level = adsr * level;   // the LPG opens and closes with the ADSR; accent follows LEVEL
        if (levelJack) {
            // Gating rule (NOTES.md): the source scales the Mode's own LEVEL (Ping: the pulse at each
            // hit; Gate: velocity level while held; ADSR: ADSR x velocity level; Drone: 1, the
            // plug-in's start/stop fade does the gating). So it moves the volume only while a
            // note sounds; notes still start and stop it. Gain = 1 - |Amt| x (1 - u), u = the
            // source as 0..1 (LFO and Bend: (s + 1) / 2), inverted for a negative Amt.
            const float s = jackValue[kJackLevel];
            const int src = jacks[kJackLevel].src;
            float u = src == lab::mi::kSrcLfo || src == lab::mi::kSrcBend ? 0.5f * (s + 1.f) : s;
            u = std::clamp(u, 0.f, 1.f);
            const float amt = jacks[kJackLevel].amt;
            if (amt < 0.f)
                u = 1.f - u;
            const float gain = 1.f - std::fabs(amt) * (1.f - u);
            m.level = (mode == kModeDrone ? 1.f : m.level) * gain;
        }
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
            if (pair) {
                // OUT and AUX kept apart (each |x| < 1, so each sum stays < 1 as before).
                const float vca = mode == kModeDrone ? v.vca : 1.f;
                const float o = -static_cast<float>(v.frames[s].out) / 32768.f * vca;
                const float a = -static_cast<float>(v.frames[s].aux) / 32768.f * vca;
                peak = std::max(peak, std::max(std::fabs(o), std::fabs(a)));   // either output sounding
                sumOut[s] += o * kVoiceGain;
                sumAux[s] += a * kVoiceGain;
                continue;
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
    if (pair)
        outputPair_.process(sumOut, sumAux, left, right, kBlock, outAux, smoothed_[kRoleSpread]);
    else
        std::copy(left, left + kBlock, right);
}

} // namespace pvoice
