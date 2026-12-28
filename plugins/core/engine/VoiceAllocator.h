// SPDX-License-Identifier: MIT
//
// Note-to-voice assignment for the instruments. Real-time safe: fixed arrays, no allocation.
//
// Poly (active voices > 1):
//   - a note-on goes to, in this order: the voice that already plays the same pitch (retrigger),
//     a voice that is idle (silent), the voice released longest ago, the voice started longest
//     ago (steal);
//   - a note-off releases the voice that plays that note (by note ID when the host sends IDs,
//     otherwise by pitch).
// Mono (active voices == 1): last-note priority with a stack of held notes. A note-on retriggers
//   (Action::Start), except in legato mode while another note is held (Action::Repitch, with the
//   new velocity). Releasing the sounding note while others are held returns to the most recent
//   held note as a pitch change, without a new trigger (Action::Repitch); releasing the last
//   held note releases the voice.
//
// Spec v1.1 (Plates "Voices"): oldest first, Mono retriggers, Legato doesn't. The details the
// spec left open (returning to a held note, legato velocity) are listed in archive/plugins/NOTES.md, "Builder
// choices"; the code keeps the rules in this one file.

#pragma once

#include <cstdint>

namespace lab::mi {

struct VoiceAction
{
    enum Type { None, Start, Release, Repitch };
    Type type = None;
    int voice = -1;
    int pitch = 0;          // MIDI note number
    float velocity = 0.f;   // 0..1
};

template <int kMaxVoices>
class VoiceAllocator
{
public:
    void reset()
    {
        for (auto &v : voices_)
            v = Slot{};
        stackSize_ = 0;
        clock_ = 0;
    }

    void setActiveVoices(int count)
    {
        count = count < 1 ? 1 : (count > kMaxVoices ? kMaxVoices : count);
        active_ = count;
    }
    int activeVoices() const { return active_; }
    void setLegato(bool legato) { legato_ = legato; }
    bool legato() const { return active_ == 1 && legato_; }

    /// The voice that plays this note (for poly pressure), or -1.
    int findVoice(int pitch, int32_t noteId) const
    {
        for (int i = 0; i < active_; ++i)
            if (voices_[i].gate && matchesSlot(voices_[i], pitch, noteId))
                return i;
        return -1;
    }

    /// The engine reports when a released voice has gone silent.
    void setIdle(int voice)
    {
        if (!voices_[voice].gate)
            voices_[voice].sounding = false;
    }
    bool sounding(int voice) const { return voices_[voice].sounding; }

    VoiceAction noteOn(int pitch, int32_t noteId, float velocity)
    {
        VoiceAction action;
        action.type = VoiceAction::Start;
        action.pitch = pitch;
        action.velocity = velocity;
        if (active_ == 1) {
            const bool overlap = stackSize_ > 0 && voices_[0].gate;
            pushHeld(pitch, noteId, velocity);
            action.voice = 0;
            if (legato_ && overlap) {
                action.type = VoiceAction::Repitch;
                voices_[0].pitch = pitch;
                voices_[0].noteId = noteId;
                return action;
            }
        } else {
            action.voice = pickVoice(pitch);
        }
        Slot &slot = voices_[action.voice];
        slot.gate = true;
        slot.sounding = true;
        slot.pitch = pitch;
        slot.noteId = noteId;
        slot.started = ++clock_;
        return action;
    }

    VoiceAction noteOff(int pitch, int32_t noteId)
    {
        VoiceAction action;
        if (active_ == 1) {
            const bool wasTop = stackSize_ > 0 && matches(held_[stackSize_ - 1], pitch, noteId);
            removeHeld(pitch, noteId);
            if (!wasTop)
                return action;
            if (stackSize_ > 0) {
                const Held &top = held_[stackSize_ - 1];
                action.type = VoiceAction::Repitch;
                action.voice = 0;
                action.pitch = top.pitch;
                action.velocity = top.velocity;
                voices_[0].pitch = top.pitch;
                voices_[0].noteId = top.noteId;
                return action;
            }
            if (!voices_[0].gate)
                return action;
            voices_[0].gate = false;
            voices_[0].released = ++clock_;
            action.type = VoiceAction::Release;
            action.voice = 0;
            action.pitch = pitch;
            return action;
        }
        for (int i = 0; i < active_; ++i) {
            Slot &slot = voices_[i];
            if (slot.gate && matchesSlot(slot, pitch, noteId)) {
                slot.gate = false;
                slot.released = ++clock_;
                action.type = VoiceAction::Release;
                action.voice = i;
                action.pitch = pitch;
                return action;
            }
        }
        return action;
    }

    /// Releases every held note (all-notes-off, deactivation). Writes up to kMaxVoices actions.
    int releaseAll(VoiceAction *actions)
    {
        int n = 0;
        stackSize_ = 0;
        for (int i = 0; i < kMaxVoices; ++i) {
            if (voices_[i].gate) {
                voices_[i].gate = false;
                voices_[i].released = ++clock_;
                actions[n].type = VoiceAction::Release;
                actions[n].voice = i;
                actions[n].pitch = voices_[i].pitch;
                ++n;
            }
        }
        return n;
    }

private:
    struct Slot
    {
        bool gate = false;
        bool sounding = false;
        int pitch = -1;
        int32_t noteId = -1;
        uint64_t started = 0;
        uint64_t released = 0;
    };
    struct Held
    {
        int pitch;
        int32_t noteId;
        float velocity;
    };

    static bool matches(const Held &h, int pitch, int32_t noteId)
    {
        return noteId != -1 && h.noteId != -1 ? h.noteId == noteId : h.pitch == pitch;
    }
    static bool matchesSlot(const Slot &s, int pitch, int32_t noteId)
    {
        return noteId != -1 && s.noteId != -1 ? s.noteId == noteId : s.pitch == pitch;
    }

    int pickVoice(int pitch)
    {
        for (int i = 0; i < active_; ++i)
            if (voices_[i].sounding && voices_[i].pitch == pitch)
                return i;
        int best = -1;
        for (int i = 0; i < active_; ++i)
            if (!voices_[i].sounding && (best < 0 || voices_[i].released < voices_[best].released))
                best = i;
        if (best >= 0)
            return best;
        for (int i = 0; i < active_; ++i)
            if (!voices_[i].gate && (best < 0 || voices_[i].released < voices_[best].released))
                best = i;
        if (best >= 0)
            return best;
        best = 0;
        for (int i = 1; i < active_; ++i)
            if (voices_[i].started < voices_[best].started)
                best = i;
        return best;
    }

    void pushHeld(int pitch, int32_t noteId, float velocity)
    {
        removeHeld(pitch, noteId);
        if (stackSize_ == kStack) {
            for (int i = 1; i < kStack; ++i)
                held_[i - 1] = held_[i];
            --stackSize_;
        }
        held_[stackSize_++] = Held{pitch, noteId, velocity};
    }
    void removeHeld(int pitch, int32_t noteId)
    {
        int w = 0;
        for (int r = 0; r < stackSize_; ++r)
            if (!matches(held_[r], pitch, noteId))
                held_[w++] = held_[r];
        stackSize_ = w;
    }

    static constexpr int kStack = 16;
    Slot voices_[kMaxVoices];
    Held held_[kStack];
    int stackSize_ = 0;
    int active_ = 1;
    bool legato_ = false;
    uint64_t clock_ = 0;
};

} // namespace lab::mi
