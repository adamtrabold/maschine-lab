// SPDX-License-Identifier: MIT
//
// Host for the unmodified rings::Part / rings::StringSynthPart / rings::Strummer at 48 kHz in
// blocks of 24 samples, fed the way the firmware feeds them (rings/rings.cc FillBuffer,
// rings/cv_scaler.cc CvScaler::Read), with MIDI in place of the CV and trigger inputs as
// design/params-spec.md v1 describes. One Part, as on the module: Polyphony is Rings' own.
//
//   module                                   Frings (instrument)           Frings FX (effect)
//   IN jack                                  unpatched: internal exciter   host audio, mono, noise gate
//   STRUM                                    patched: note-on              unpatched: onset detector;
//                                                                          once MIDI arrives: note-on
//   V/OCT                                    patched: MIDI note            unpatched (tonic = Note);
//                                                                          once MIDI arrives: patched
//   FREQUENCY pot                            Tune (tonic reference)        Note (+ Fine)
//   FM CV                                    pitch bend                    pitch bend + Fine
//   STRUCTURE / BRIGHTNESS / DAMPING /       knobs, smoothed per block (lp 0.01, cv_scaler.cc),
//   POSITION pots                            plus pressure -> Damping, CC1 -> Position,
//                                            velocity -> Brightness (Vel Target Bright)
//   STRUCTURE -> chord                       +-0.1 hysteresis, as cv_scaler.cc
//   POLYPHONY / MODEL buttons, easter egg    Polyphony / Model (Peace models = easter egg + fx)

#pragma once

#include "ResonatorConfig.h"
#include "engine/Modulation.h"
#include "engine/Wander.h"
#include "engine/OutputPair.h"

#include <cmath>
#include <cstdint>
#include <memory>

namespace resonator {

enum Role : int32_t {
    kRoleModel,       // stable ID: 0..5 rings::ResonatorModel, 6..11 Peace (easter egg, FxType 0..5)
    kRoleStructure,   // 0..0.9995
    kRoleBrightness,  // 0..1
    kRoleDamping,     // 0..1
    kRolePosition,    // 0..1
    kRolePolyphony,   // 1..4
    kRoleVelocity,    // 0..1 (instrument)
    kRolePressure,    // -1..1 onto Damping (instrument)
    kRoleVelTarget,   // 0 Strike, 1 Bright, 2 Off (instrument)
    kRoleTune,        // semitones, moves the tonic (instrument)
    kRoleBendRange,   // semitones
    kRoleNote,        // MIDI note of the tonic, 12..72 (effect)
    kRoleInputGain,   // dB (effect)
    kRoleMix,         // 0..1 wet (effect; applied by the plug-in)
    kRoleFine,        // cents (effect)
    kRoleWander,      // 0..1, Wander amount (squared in use)
    kRoleWanderClock, // 0 Tempo, 1 Free, 2 Note
    kRoleWanderDiv,   // 0..16
    kRoleWanderRate,  // Hz
    kRoleWanderSteps, // 0..1
    kRoleClip,        // 0 Off, 1 On: hard clip at +-1.0, as the module's 16-bit output (spec v1.2)
    // spec v1.4
    kRoleEnvAttack,   // seconds
    kRoleEnvDecay,    // seconds
    kRoleEnvSustain,  // 0..1
    kRoleEnvRelease,  // seconds
    kRolePitch,       // instrument: 0 = Key, 1..73 = fixed C0..C6
    kRoleNoteBase,    // instrument: MIDI note pad 1 sends (Note source)
    kRoleLfoPhase,    // 0 Free, 1 Note (restart on every strum)
    kRoleStrum,       // effect: 0 Onset, 1 Clock, 2 Off
    kRoleStrumRate,   // effect: rate knob (left half synced divisions, right half Hz)
    kRoleJackFirst,   // 5 jacks x (Src, Amt, Shape, Rate)
    kRoleJackLast = kRoleJackFirst + 5 * 4 - 1,
    kRolePatch,       // page-1 fallback (LAB_PAGE1_PATCH builds only)
    kRolePitchHold,   // effect: 0 Off, 1 On (owner, Review 3 finding 2): MIDI pitch stays after release
    kRoleOddEven,     // 0..1 (spec v1.7): 0 ODD only .. 1 EVEN only; engine/OutputPair.h
    kRoleSpread,      // -1..1 (spec v1.7): ODD toward the left, EVEN toward the right
    kNumRoles
};

/// The real CV inputs of Rings that get a jack (spec v1.4; cv_scaler.cc).
enum Jack { kJackStructure, kJackBrightness, kJackDamping, kJackPosition, kJackFm, kNumJacks };
enum JackField { kJackSrc, kJackAmt, kJackShape, kJackRate };
constexpr Role jackRole(int jack, int field) { return static_cast<Role>(kRoleJackFirst + jack * 4 + field); }
enum StrumMode { kStrumOnset = 0, kStrumClock = 1, kStrumOff = 2 };
/// Sym Chord and the Peace models take Structure as the chord (part.cc / string_synth_part.cc).
constexpr bool isChordModel(int modelId) { return modelId == 4 || modelId >= 6; }

enum VelTarget { kVelStrike = 0, kVelBright = 1, kVelOff = 2 };

/// Values of roles that no table row drives (the spec's defaults).
constexpr float kRoleDefaults[kNumRoles] = {
    0.f,    // model: Modal
    0.4f,   // structure
    0.5f,   // brightness
    0.6f,   // damping
    0.3f,   // position
    2.f,    // polyphony (Frings; Frings FX's row defaults to 1)
    0.6f,   // velocity
    0.4f,   // pressure
    0.f,    // vel target: Strike
    0.f,    // tune
    2.f,    // bend range
    36.f,   // note: C2
    0.f,    // input gain dB
    1.f,    // mix
    0.f,    // fine
    0.f,    // wander: off = exactly the module
    0.f,    // Tempo
    3.f,    // 1 bar
    0.5f,   // 0.5 Hz
    0.2f,   // steps
    1.f,    // clip: On
    0.002f, 0.2f, 0.7f, 0.3f,   // ADSR: 2 ms, 200 ms, 70 %, 300 ms
    0.f,    // Pitch: Key
    48.f,   // Note Base: C3
    0.f,    // LFO Phase: Free
    0.f,    // Strum: Onset
    8.5f / 34.f,   // Strum Rate: 1/4
    // jacks: Src Off, Amt 0 % (the module's attenuverters at noon), Sine, 1 bar
    0.f, 0.f, 0.f, 3.5f / 34.f,  0.f, 0.f, 0.f, 3.5f / 34.f,  0.f, 0.f, 0.f, 3.5f / 34.f,
    0.f, 0.f, 0.f, 3.5f / 34.f,  0.f, 0.f, 0.f, 3.5f / 34.f,
    0.f,    // Patch: Unpatched
    1.f,    // Pitch Hold: On (Frings FX)
    0.5f,   // Odd > Even 50 % with
    1.f,    // Spread +100 %: ODD left, EVEN right, as before v1.7
};
static_assert(sizeof(kRoleDefaults) / sizeof(kRoleDefaults[0]) == kNumRoles);

// Wander at 100 %: how far it moves Position and Brightness (spec v1.1). One shared stream each.
constexpr float kWanderPositionDepth = 0.25f;
constexpr float kWanderBrightnessDepth = 0.15f;

class Engine
{
public:
    static constexpr int kBlock = 24;   // rings kMaxBlockSize, as rings.cc runs the codec

    explicit Engine(bool effect);
    ~Engine();

    void reset();
    void setRole(Role role, float value) { targets_[role] = value; }
    float role(Role role) const { return targets_[role]; }
    void setPitchBend(float bend) { bend_ = bend; }               // -1..1
    void setModWheel(float value) { modWheel_ = value; }          // 0..1
    void setChannelPressure(float value) { channelPressure_ = value; }
    /// Once per host block, after setRole and before the block's notes.
    void setTransport(const lab::mi::Transport &transport)
    {
        wanderClock_.beginHostBlock(transport, static_cast<int>(std::lround(targets_[kRoleWanderClock])),
                                    static_cast<int>(std::lround(targets_[kRoleWanderDiv])));
        for (int j = 0; j < kNumJacks; ++j)
            jackClocks_[j].beginHostBlock(transport, jackSettings(j).rate);
        strumClock_.beginHostBlock(transport, targets_[kRoleStrumRate]);
    }
    lab::mi::JackSettings jackSettings(int jack) const;   // the knobs, or the Patch fallback's setup
    int effectiveStrum() const;

    void noteOn(int pitch, float velocity);
    void noteOff(int pitch);
    void polyPressure(int pitch, float pressure);

    /// One block of kBlock samples at 48 kHz. `inLeft`/`inRight` only for the effect. Output is
    /// the resonator only (wet), after DC removal, then Odd > Even and Spread (OutputPair.h).
    void process(const float *inLeft, const float *inRight, float *outLeft, float *outRight);

    // WEB: read-only, for the page's diagrams.
    int webPolyphony() const;
    unsigned webStrums() const { return webStrums_; }
    int webStrumVoice(unsigned n) const { return webStrumVoice_[n % 16]; }
    bool webMidiHeld() const { return heldNotes_ > 0; }   // spec v1.5: MIDI pitch only while held
    unsigned nonFiniteResets() const { return nonFiniteResets_; }

private:
    struct PartState;
    void configure(int modelId, int polyphony);

    bool effect_;
    std::unique_ptr<PartState> p_;
    float targets_[kNumRoles];
    float smoothed_[kNumRoles];
    bool snap_ = true;
    float bend_ = 0.f;
    float modWheel_ = 0.f, modWheelLp_ = 0.f;
    float channelPressure_ = 0.f, pressureLp_ = 0.f;
    float notePressure_[128] = {};
    bool noteHeld_[128] = {};
    float lastNote_ = 60.f;
    float lastVelocity_ = 0.f;
    // MIDI note-ons waiting for their strum (several can arrive at the same instant).
    struct QueuedNote
    {
        float pitch;
        float velocity;
    };
    static constexpr int kStrumQueue = 16;
    // Control steps (DSP calls) between two strums so that NoteFilter's 8-step delayed stable note
    // holds the previous strum's note (note_filter.h; Part::Init: 0.004 s x 2 kHz = 8).
    static constexpr int kSettleCalls = 8;
    QueuedNote queue_[kStrumQueue] = {};
    int queueStart_ = 0, queueCount_ = 0;
    int callsSinceStrum_ = kSettleCalls;
    int samplesSinceStrum_ = 1 << 20;
    float inLevel_ = 0.f;     // rings.cc noise-gate follower (effect)
    float dcX_[2] = {}, dcY_[2] = {};
    lab::mi::OutputPair outputPair_;   // spec v1.7: Odd > Even, Spread, level matching (48 kHz)
    lab::mi::WanderClock wanderClock_;
    lab::mi::WanderNotePhase wanderNote_;
    lab::mi::WanderRandom wanderRandom_;
    lab::mi::WanderStream wanderPosition_, wanderBrightness_;
    unsigned webStrums_ = 0;       // WEB
    int webStrumVoice_[16] = {};   // WEB
    // spec v1.4
    lab::mi::Adsr adsr_;
    int heldNotes_ = 0;
    lab::mi::LfoClock jackClocks_[kNumJacks];
    lab::mi::LfoVoice jackLfos_[kNumJacks];
    lab::mi::LfoClock strumClock_;
    lab::mi::Follower follower_;
    unsigned nonFiniteResets_ = 0;
    long testNanAtBlock_ = -1, blocksProcessed_ = 0;   // LAB_TEST_NAN_AT_BLOCK (tests only)   // recovery guard count (diagnostics; not reset by reset())
    bool fxMidiPlayed_ = false;   // effect: a MIDI note played since the last reset (Pitch Hold On)
    float sourceNote_ = 60.f;   // the MIDI note played (Note source); lastNote_ is the pitch played
};

} // namespace resonator
