// SPDX-License-Identifier: MIT
//
// P-Voice: polyphonic host for the unmodified plaits::Voice, at 48 kHz in blocks of 12 samples,
// played the way design/params-spec.md (v1) replaces the module's CV with MIDI:
//
//   module                              here
//   TRIG / gate                         note-on / note-off (Mode Ping or Gate; Drone = unpatched)
//   LEVEL CV                            velocity × Velocity amount (Ping: 2 ms pulse; Gate: held)
//   hand on TIMBRE                      pressure × Pressure amount, added to Timbre (per voice)
//   V/OCT, FM                           note + Tune + pitch bend (added to the note, not the FM input)
//   hand on MORPH                       mod wheel (CC1), added to Morph
//   pots, smoothed per block            parameters, same one-pole coefficients (plaits/ui.cc)
//
// Pitch: the Plaits DSP computes pitch for its real converter rate, 47872.34 Hz
// (plaits/dsp/dsp.h kCorrectedSampleRate). Here it runs at exactly 48 kHz, so every note is
// lowered by 12 * log2(48000 / 47872.34) semitones.
//
// The engine knows nothing about VST3: the plug-in sets each Role from the table row that drives it.

#pragma once

#include "PVoiceConfig.h"
#include "VoiceAllocator.h"
#include "Wander.h"

#include <cstdint>
#include <memory>

namespace pvoice {

enum Role : int32_t {
    kRoleEngine,      // 0..23, plaits engine index in voice.cc order
    kRoleHarmonics,   // 0..1
    kRoleTimbre,      // 0..1
    kRoleMorph,       // 0..1
    kRoleMode,        // 0 Ping, 1 Gate, 2 Drone
    kRoleDecay,       // 0..1, patch.decay
    kRoleTimbreEnv,   // -1..1, timbre_modulation_amount
    kRoleMorphEnv,    // -1..1, morph_modulation_amount
    kRoleColour,      // 0..1, patch.lpg_colour
    kRolePitchEnv,    // -1..1, frequency_modulation_amount (0 in Drone)
    kRoleVoices,      // list position: 0 Mono, 1 Legato, 2 "2", 3 "4", 4 "6", 5 "8"
    kRoleVelocity,    // 0..1, how much velocity reaches LEVEL
    kRolePressure,    // -1..1, pressure amount onto Timbre
    kRoleOutAux,      // 0..1, OUT -> AUX crossfade
    kRoleTune,        // semitones
    kRoleBendRange,   // semitones
    kRoleGlide,       // seconds (Mono and Legato only)
    kRoleWander,      // 0..1, Wander amount (squared in use)
    kRoleWanderClock, // 0 Tempo, 1 Free, 2 Note
    kRoleWanderDiv,   // 0..16, kWanderDivisions
    kRoleWanderRate,  // Hz
    kRoleWanderSteps, // 0..1
    kNumRoles
};

enum Mode { kModePing = 0, kModeGate = 1, kModeDrone = 2 };

/// Values for roles that no table row drives (the spec's defaults).
constexpr float kRoleDefaults[kNumRoles] = {
    8.f,   // engine: VA
    0.5f, 0.5f, 0.5f,
    0.f,   // Ping
    0.5f,  // decay
    0.f, 0.f,
    0.5f,  // colour
    0.f,
    3.f,   // voices: 4
    1.f,   // velocity 100 %
    0.5f,  // pressure +50 %
    0.f,   // out > aux
    0.f,   // tune
    2.f,   // bend range
    0.f,   // glide
    0.f,   // wander: off = exactly the module
    0.f,   // Tempo
    3.f,   // 1 bar
    0.5f,  // 0.5 Hz
    0.2f,  // steps
};

// Wander at 100 %: how far it moves Timbre and Morph (spec v1.1).
constexpr float kWanderTimbreDepth = 0.30f;
constexpr float kWanderMorphDepth = 0.30f;

class Engine
{
public:
    static constexpr int kBlock = 12;   // plaits kBlockSize, as plaits.cc renders

    Engine();
    ~Engine();

    void reset();
    /// Called once per host block, before that block's notes. A Voices change applies at once,
    /// so the block's notes already go to the new layout.
    void setRole(Role role, float value)
    {
        targets_[role] = value;
        if (role == kRoleVoices)
            updateVoiceLayout();
    }
    void setPitchBend(float bend) { bend_ = bend; }          // -1..1
    void setModWheel(float value) { modWheel_ = value; }     // 0..1
    void setChannelPressure(float value) { channelPressure_ = value; }   // 0..1
    /// Once per host block, after setRole and before the block's notes.
    void setTransport(const lab::mi::Transport &transport);

    void noteOn(int pitch, int32_t noteId, float velocity);
    void noteOff(int pitch, int32_t noteId);
    void polyPressure(int pitch, int32_t noteId, float pressure);
    void allNotesOff();

    /// One block of kBlock samples at 48 kHz. Mono: the same signal is written to both.
    void render(float *left, float *right);

private:
    struct VoiceState;

    void applyAction(const lab::mi::VoiceAction &action);
    void updateVoiceLayout();

    std::unique_ptr<VoiceState[]> voices_;
    lab::mi::VoiceAllocator<kMaxVoices> allocator_;
    float targets_[kNumRoles];
    float smoothed_[kNumRoles];
    float bend_ = 0.f;
    float modWheel_ = 0.f, modWheelLp_ = 0.f;
    float channelPressure_ = 0.f;
    float pitchCorrection_ = 0.f;
    bool snap_ = true;
    lab::mi::WanderClock wanderClock_;
    lab::mi::WanderRandom wanderRandom_;
};

} // namespace pvoice
