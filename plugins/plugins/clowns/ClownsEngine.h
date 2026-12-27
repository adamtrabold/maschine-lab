// SPDX-License-Identifier: MIT
//
// Clowns: the Clouds module with its panel, jacks and buttons, played by knobs and MIDI. The sound
// is the module's firmware (ClownsFirmware.h); this is what the firmware's cv_scaler.cc and ui.cc do
// around it, once per block of 32 samples at 32 kHz, as design/clowns/spec.md describes:
//
//   module                          Clowns                       Clowns FX
//   IN jacks                        unpatched: input noise       host audio x In Gain + input noise
//   TRIG jack, gate                 notes, and the Trig jack     the same
//   V/OCT jack                      the note, Bend, V/Oct jack   the same (0 until a note arrives)
//   FREEZE button and jack          Freeze knob, Freeze jack     the same
//   pots, BLEND's four settings     a knob each; one Blend jack for the setting Blend To names
//   MODE, quality buttons           Mode, Quality                the same
//
// One firmware runs at a time: Mutable's for modes 0-3, Parasites' for 4-5.

#pragma once

#include "ClownsConfig.h"
#include "ClownsFirmware.h"
#include "ClownsHolds.h"
#include "ClownsRecording.h"
#include "engine/Modulation.h"

#include <cmath>
#include <cstdint>
#include <memory>

namespace clowns {

/// Append only: the web build sets engines by these numbers.
enum Role : int32_t {
    kRoleMode,
    kRolePosition,     // 0..1
    kRoleSize,         // 0..1
    kRolePitch,        // 0..1, the pot's travel
    kRoleDensity,      // 0..1
    kRoleTexture,      // 0..1
    kRoleFreeze,       // 0 / 1
    kRoleDryWet,       // the four Blend settings, 0..1, in the order of cv_scaler.h BlendParameter
    kRoleSpread,
    kRoleFeedback,
    kRoleReverb,
    kRoleBlendTo,      // 0..3: which of the four the Blend jack moves
    kRoleQuality,      // 0..3 the module's, 4..6 longer (Firmware::buffers)
    kRoleVOct,         // 0 = Key, 1..73 = fixed C0..C6
    kRoleNoteBase,     // MIDI note
    kRoleBendRange,    // semitones
    kRoleInGain,       // dB (effect)
    kRoleEnvAttack,    // seconds
    kRoleEnvDecay,
    kRoleEnvSustain,   // 0..1
    kRoleEnvRelease,
    kRoleLfoPhase,     // 0 Free, 1 Note
    kRoleJackFirst,    // 8 jacks x (Src, Amt, Shape, Rate)
    kRoleJackLast = kRoleJackFirst + 8 * 4 - 1,
    kRoleRetired,      // was the page-1 fallback's Patch; nothing reads it. Role numbers are append-only
    kRoleAutoFreeze,   // AutoFreeze (ClownsHolds.h; effect)
    kRoleStripFreeze,  // 0 / 1: the touch strip holds and picks the spot (effect)
    kNumRoles
};

enum Jack { kJackPosition, kJackSize, kJackDensity, kJackTexture, kJackVOct, kJackBlend, kJackFreeze, kJackTrig, kNumJacks };
enum JackField { kJackSrc, kJackAmt, kJackShape, kJackRate };
constexpr Role jackRole(int jack, int field) { return static_cast<Role>(kRoleJackFirst + jack * 4 + field); }

/// Values before a table row or the page sets them (the instrument's; the effect opens in Granular).
constexpr float kRoleDefaults[kNumRoles] = {
    static_cast<float>(kInstrumentMode),   // Clowns has no knob for it
    0.5f, 0.5f, 0.5f, 0.7f, 0.5f,   // Position, Size, Pitch, Density, Texture
    0.f,                            // Freeze
    1.f, 0.5f, 0.f, 0.f,            // Dry/Wet, Spread, Feedback, Reverb (settings.cc)
    0.f, 0.f,                       // Blend To Dry/Wet, Quality 1s Stereo
    0.f, 48.f, 2.f,                 // V/Oct Key, Note Base C3, Bend 2
    0.f,                            // In Gain
    0.002f, 0.2f, 0.7f, 0.3f,       // ADSR
    0.f,                            // LFO Phase Free
    // jacks: Src Off, Amt 0 %, Sine, 1 bar
    0.f, 0.f, 0.f, 3.5f / 34.f,  0.f, 0.f, 0.f, 3.5f / 34.f,  0.f, 0.f, 0.f, 3.5f / 34.f,  0.f, 0.f, 0.f, 3.5f / 34.f,
    0.f, 0.f, 0.f, 3.5f / 34.f,  0.f, 0.f, 0.f, 3.5f / 34.f,  0.f, 0.f, 0.f, 3.5f / 34.f,  0.f, 0.f, 0.f, 3.5f / 34.f,
    0.f,                            // retired
    0.f, 0.f,                       // AutoFreeze Off, Strip Frz Off
};
static_assert(sizeof(kRoleDefaults) / sizeof(kRoleDefaults[0]) == kNumRoles);

class Engine
{
public:
    static constexpr int kBlock = Firmware::kBlock;
    static constexpr int kRate = Firmware::kRate;

    explicit Engine(bool effect);

    // ---- The audio thread (or any thread while no audio runs) ----

    /// As at power-up with the current knobs. A frozen recording survives it, as it survives the
    /// module being switched off once saved.
    void reset();
    void setRole(Role role, float value) { targets_[role] = value; }
    float role(Role role) const { return targets_[role]; }
    void setPitchBend(float bend) { bend_ = bend; }               // -1..1
    void setModWheel(float value) { strip_ = value; }             // 0..1, the touch strip
    void setChannelPressure(float value) { channelPressure_ = value; }
    /// Once per host block, after setRole and before the block's notes.
    void setTransport(const lab::mi::Transport &transport);
    void noteOn(int pitch, float velocity);
    void noteOff(int pitch);
    void polyPressure(int pitch, float pressure);
    void allNotesOff();
    /// One block at 32 kHz. `inLeft`/`inRight`: only the effect reads them (they may be null).
    void process(const float *inLeft, const float *inRight, float *outLeft, float *outRight);

    /// Is anything holding the sound? The one place that knows, whatever froze it.
    bool frozen() const { return frozen_ || holds_.hand() != Holds::kNobody; }
    /// Who: 0 nobody, 1 the Freeze knob or jack, 2 the strip, 3 AutoFreeze.
    int heldBy() const { return holds_.hand() == Holds::kStrip ? 2 : frozen_ ? 1 : holds_.hand() == Holds::kAuto ? 3 : 0; }
    int mode() const { return mode_; }
    unsigned trigs() const { return trigs_; }   // Trigs so far (the web page shows them)
    unsigned nonFiniteResets() const { return nonFiniteResets_; }

    // ---- The host's thread, any time ----

    /// The frozen recording to save with the project. False: nothing is frozen that can be saved.
    bool saveRecording(Recording &out);
    /// A project was loaded, after its knobs: its recording, or null if it has none (it then opens
    /// unfrozen, whatever its Freeze knob says).
    void loadRecording(const Recording *recording);

private:
    struct Held
    {
        int8_t pitch;
        bool sent;   // its Trig has gone out
    };
    struct Arrival   // what the TRIG and V/OCT jacks carry in one block
    {
        bool trig = false, gate = false;
        float vOct = 0.f;
    };

    lab::mi::JackSettings jackSettings(int jack) const;
    Firmware &firmware() { return mode_ < kOliverb ? *clouds_ : *parasites_; }
    int targetMode() const;
    int targetQuality() const;
    void change(int mode, int quality);
    bool applyChanges();
    void openRecording();
    void updateFreeze(float knob, bool jackHigh);
    void keepRecording();
    void listenToRecording();
    Arrival nextArrival(bool trigJack);
    float smoothedVOct(float volts);

    const bool effect_;
    std::unique_ptr<Firmware> clouds_, parasites_;
    int mode_ = -1, quality_ = 0;

    float targets_[kNumRoles];
    float smoothed_[kNumRoles];
    bool snap_ = true;
    // cv_scaler.cc's filters
    float position_ = 0.f, density_ = 0.f, sizeJack_ = 0.f, textureJack_ = 0.f, blendJack_ = 0.f;
    float blendMod_[4] = {};
    float note_ = 0.f;

    // Freeze: the module's own (knob and jack), then the effect's two extra hands
    bool frozen_ = false;
    Holds holds_;
    float holdLevel_ = 0.f, dryLevel_ = 0.f;   // Gaps: the held sound's fade, and the way in and out of Gaps
    bool freezeKnob_ = false, freezeJack_ = false;   // as last seen
    bool trigJack_ = false;
    RecordingSlot saved_;    // audio -> host: the frozen recording
    RecordingSlot loaded_;   // host -> audio: a project's

    // Fades around changes: kChangeFadeBlocks = full level
    int fade_ = kChangeFadeBlocks;

    // Notes
    static constexpr int kMaxHeld = 32;
    Held held_[kMaxHeld] = {};   // oldest first
    int heldCount_ = 0;
    struct Queued
    {
        int8_t pitch;
        float velocity;
    };
    static constexpr int kQueue = 16;
    Queued queue_[kQueue] = {};
    int queueStart_ = 0, queueCount_ = 0;
    int blocksSinceTrig_ = 1 << 20;
    bool played_ = false;           // a note has been played since the reset
    int8_t sounding_ = 60;          // the note on V/OCT before the V/Oct knob
    float velocity_ = 0.f;
    Arrival delay_[kTrigDelayBlocks + 1] = {};
    int delayAt_ = 0;
    unsigned trigs_ = 0;

    // Sources
    float bend_ = 0.f, strip_ = 0.f, channelPressure_ = 0.f;
    float notePressure_[128] = {};
    float stripLp_ = 0.f, pressureLp_ = 0.f;
    lab::mi::Adsr adsr_;
    lab::mi::LfoClock clocks_[kNumJacks];
    lab::mi::LfoVoice lfos_[kNumJacks];
    lab::mi::FollowerAt<kRate> follower_;
    lab::mi::WanderRandom random_, noise_;

    unsigned nonFiniteResets_ = 0;
};

} // namespace clowns
