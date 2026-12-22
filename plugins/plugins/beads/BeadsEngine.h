// SPDX-License-Identifier: MIT
//
// Beans (the module's synth mode) and Beans FX (its cloud and delay) at the module's own rates, one
// control block (1/4000 s) at a time: the knobs, notes, jacks and clocks of design/beads/spec.md in, what
// the firmware's cv_reader.cc and beads.cc would have read out, into BeadsCore. No VST3 here.
//
//   module                         Beans FX                          Beans
//   audio inputs                   host audio                        unpatched
//   PITCH jack                     jack                              the played note + bend
//   SEED button / jack             Seed Latch / Seed Src             the same
//   FREEZE button / jack           Freeze / Frz Src                  the same
//   TIME, SIZE, SHAPE jacks        jacks; "Random": nothing patched  the same (TIME is Wave)
//   DENSITY, assignable jacks      jacks                             the same
//   steady tone                    -                                 has an ADSR, unless Drone is On
//
// Threads: everything runs on the audio thread, except saveHeld() (any thread, at any time) and what
// is called on an engine that isn't playing yet: loadHeld(), settle().

#pragma once

#include "BeadsConfig.h"
#include "BeadsCore.h"
#include "GateClock.h"

#include "engine/Controls.h"
#include "engine/Modulation.h"
#include "engine/VoiceAllocator.h"

#include "rings/dsp/onset_detector.h"

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace beads_plugin {

class Engine
{
public:
    explicit Engine(bool effect);

    // ---- Rate and size of the next block (they follow the effect's quality)
    int sampleRate() const { return fx_ ? fx_->sampleRate() : 48000; }
    int block() const { return fx_ ? fx_->block() : kMaxBlock; }
    int quality() const { return fx_ ? fx_->quality() : 3; }

    /// Whether anything has been played since the start or reset().
    bool started() const { return now_ > 0; }

    // ---- Settings
    void setRole(int32_t role, float value) { targets_[role] = value; }
    void setPitchBend(float bend) { bend_ = bend; }   // -1..1
    void setModWheel(float value) { strip_ = value; }   // 0..1
    void setChannelPressure(float value) { channelPressure_ = value; }

    // ---- Things that happen at a moment. `ahead`: samples at sampleRate() from the start of the next
    // block; past moments (below 0) happen at its start.
    void setTransport(const lab::mi::Transport &transport, double ahead);
    void noteOn(int pitch, int32_t noteId, float velocity, double ahead);
    void noteOff(int pitch, int32_t noteId, double ahead);
    void polyPressure(int pitch, float pressure);

    /// block() samples. The input is only read in the effect.
    void process(const float *inL, const float *inR, float *outL, float *outR);

    /// Notes off, clocks and envelopes to the start, no sounding tails. What Freeze holds stays, and in
    /// the effect the recording stays.
    void reset();

    // ---- The effect's quality and input channels: each change wipes the recording, so it waits while
    // Freeze holds it, and the caller picks the moment (to fade around it).
    void setMono(bool mono) { mono_ = mono; }
    bool wantsChange() const;
    /// False if it has to wait after all (the recording is being saved).
    bool change();

    // ---- Saving what Freeze holds
    /// The section's content (BeadsCore.h), or false if nothing is held. Never makes the audio thread
    /// wait: if Freeze lets go meanwhile, the audio thread goes on as if frozen until this returns.
    bool saveHeld(std::vector<uint8_t> &out);
    uint32_t sectionTag() const { return fx_ ? FxCore::kSectionTag : SynthCore::kSectionTag; }
    uint32_t sectionVersion() const { return fx_ ? FxCore::kSectionVersion : SynthCore::kSectionVersion; }
    size_t sectionSize() const { return fx_ ? FxCore::sectionSize() : SynthCore::sectionSize(); }
    /// Into a new engine: false if the content is no good (then use another new engine).
    bool loadHeld(uint32_t version, std::span<const uint8_t> content);
    /// Into a new engine whose roles are set, after loadHeld() if there is something held: brings every
    /// smoothed value to rest, and delay mode on if it should be, so that the first block sounds as
    /// it should. Takes a few milliseconds.
    void settle();

    unsigned nonFiniteResets() const { return nonFiniteResets_; }

private:
    struct Pot   // cv_reader.h PotChannel, after its curve
    {
        float value = 0.f;
        stmlib::HysteresisFilter still;
        float read(float target, bool snap);
    };
    struct Event
    {
        enum Type { kTransport, kNoteOn, kNoteOff } type;
        double at;   // in samples since the engine started
        lab::mi::Transport transport;
        int pitch;
        int32_t noteId;
        float velocity;
    };
    struct JackInput { bool patched = false; float cv = 0.f; };

    bool knobOn(Role role) const { return knobs_[role] >= 0.5f; }
    int choice(Role role) const { return static_cast<int>(std::lround(knobs_[role])); }
    void queue(const Event &event);
    void apply(const Event &event);
    void readKnobs();
    void readGates(int n);
    bool holdFreeze(int n);
    void readSources(int n, const float *inL, const float *inR);
    void readControls();
    JackInput readJack(int jack);
    float assigned(int destination) const;

    std::unique_ptr<FxCore> fx_;
    std::unique_ptr<SynthCore> synth_;

    float targets_[kNumRoles] = {};
    float knobs_[kNumRoles] = {};   // targets_ with the page-1 Patch applied
    float bend_ = 0.f, strip_ = 0.f, channelPressure_ = 0.f, stripLp_ = 0.f;
    bool mono_ = false;
    bool snap_ = true;       // the next block takes every knob as it is, without a glide
    bool settling_ = false;

    // Events wait here for their sample. A host block rarely has more than a few.
    static constexpr int kQueue = 64;
    Event events_[kQueue] = {};
    int firstEvent_ = 0, numEvents_ = 0;
    int64_t now_ = 0;        // samples since the engine started: the next block's first
    lab::mi::Transport transport_;

    // Notes: the last one counts.
    lab::mi::VoiceAllocator<1> notes_;
    float notePressure_[128] = {};
    bool noteHeld_ = false, noteDip_ = false, noteStarted_ = false, notePlayed_ = false;
    float note_ = 48.f, velocity_ = 0.f, toneVelocity_ = 0.f;

    // Sources
    lab::mi::Adsr adsr_;
    lab::mi::LfoClock lfoClocks_[kNumJacks];
    lab::mi::LfoVoice lfos_[kNumJacks];
    lab::mi::WanderRandom random_;
    lab::mi::Follower follower_;
    rings::OnsetDetector onsets_;   // the effect: hits run the ADSR when no note is held, as on Frings FX
    lab::mi::SourceValues sources_;
    lab::mi::JackSettings jacks_[kNumJacks];
    float jackLp_[kNumJacks] = {};

    // Gates
    GateClock seedClock_, freezeClock_;
    stmlib::GateFlags seedFlags_ = stmlib::GATE_FLAG_LOW;
    bool heldFromSave_ = false;   // held by a loaded project, though nothing patched into Freeze says so yet
    bool transportSeen_ = false;   // the host's tempo and position have arrived

    Pot density_, time_, size_, shape_, pitch_, amounts_[4], mix_[3], densityAmount_, assignAmount_;
    ControlBlock control_;
    float toneLevel_ = 0.f;

    uint32_t dice_;               // upstream's random generator, this instance's own state
    unsigned nonFiniteResets_ = 0;
    long testNanAtBlock_ = -1;   // LAB_TEST_NAN_AT_BLOCK (tests only)

    // Saving. The audio thread raises changing_ before it touches what a save would read, then looks at
    // saving_; saveHeld() raises saving_, then looks at changing_. Whichever comes second sees the other.
    std::atomic<bool> changing_{true};
    std::atomic<bool> saving_{false};
    bool mayChange();
    std::vector<uint8_t> heldChord_;   // the synth: the grains as they were when Freeze caught them
};

} // namespace beads_plugin
