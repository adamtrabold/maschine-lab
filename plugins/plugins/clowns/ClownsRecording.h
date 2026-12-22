// SPDX-License-Identifier: MIT
//
// A frozen sound on its way between the audio thread (which owns the engine) and the host's thread
// (which saves and loads projects). One slot holds one recording. Neither side ever waits inside a
// lock: a try...() that finds the other side in the slot returns false, and the audio thread simply
// tries again on its next block.
//
// The bytes in a saved project follow the parameters (core/vst/State.h), little-endian like them:
//     'R','E','C','1', then uint32: mode, quality, the module's two buffer sizes, bytes, checksum;
//     then the data
// A state without them has no recording, and opens unfrozen. `data` is what the module itself writes to its flash
// memory when you press its save button.

#pragma once

#include "ClownsFirmware.h"

#include <atomic>
#include <cstdint>
#include <memory>

namespace clowns {

/// bytes = 0: a project without a recording was loaded.
struct Recording
{
    uint32_t mode = 0, quality = 0, bytes = 0;
    uint32_t data[Firmware::kMaxRecording / 4] = {};
};

class RecordingSlot
{
public:
    /// Not on the audio thread (allocates).
    RecordingSlot() : recording_(new Recording()) {}

    bool full() const { return state_.load(std::memory_order_acquire) == kFull; }
    bool empty() const { return state_.load(std::memory_order_acquire) == kEmpty; }

    /// write(Recording &) returns whether the slot now holds a recording.
    template <typename Write>
    bool tryWrite(Write &&write)
    {
        if (!enter(kEmpty) && !enter(kFull))
            return false;
        state_.store(write(*recording_) ? kFull : kEmpty, std::memory_order_release);
        return true;
    }
    /// read(const Recording &) runs only if there is one: false otherwise. `take`: empty it after.
    template <typename Read>
    bool tryRead(Read &&read, bool take = false)
    {
        if (!enter(kFull))
            return false;
        read(static_cast<const Recording &>(*recording_));
        state_.store(take ? kEmpty : kFull, std::memory_order_release);
        return true;
    }
    bool tryClear()
    {
        int full = kFull;
        return state_.compare_exchange_strong(full, kEmpty, std::memory_order_acq_rel) || full == kEmpty;
    }

private:
    enum { kEmpty, kFull, kBusy };
    bool enter(int from) { return state_.compare_exchange_strong(from, kBusy, std::memory_order_acquire); }

    std::atomic<int> state_{kEmpty};
    std::unique_ptr<Recording> recording_;
};

/// FNV-1a over the data: a damaged project must not reach the engine.
inline uint32_t recordingChecksum(const Recording &r)
{
    uint32_t hash = 2166136261u;
    for (uint32_t i = 0; i < r.bytes / 4; ++i)
        hash = (hash ^ r.data[i]) * 16777619u;
    return hash;
}

} // namespace clowns
