// SPDX-License-Identifier: MIT
//
// A frozen sound on its way between the audio thread (which owns the engine) and the host's thread
// (which saves and loads projects). One slot holds one recording. Neither side ever waits inside a
// lock: a try...() that finds the other side in the slot returns false, and the audio thread simply
// tries again on its next block.
//
// In a saved project it is a section after the knobs (core/vst/StateSection.h: tag 'REC1', a version, a size,
// a checksum). Its content, version 1, little-endian and permanent:
//     uint32: mode (0-3), quality (0-6), that quality's large and small buffer sizes in bytes; then the data
// (Qualities 4-6, the longer memories, came on 2026-12-22. An older build refuses them, as it refuses other sizes.)
// A state without it has no recording, and opens unfrozen. `data` is what the module itself writes to its flash
// memory when you press its save button.

#pragma once

#include "ClownsFirmware.h"

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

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

constexpr uint32_t kRecordingVersion = 1;
constexpr size_t kRecordingHeader = 16;

inline std::vector<uint8_t> recordingToBytes(const Recording &r)
{
    std::vector<uint8_t> out;
    out.reserve(kRecordingHeader + r.bytes);
    const auto put = [&](uint32_t word) {
        for (int shift = 0; shift < 32; shift += 8)
            out.push_back(static_cast<uint8_t>(word >> shift));
    };
    const Firmware::Buffers size = Firmware::buffers(static_cast<int>(r.quality));
    for (const uint32_t word : {r.mode, r.quality, uint32_t(size.large), uint32_t(size.small)})
        put(word);
    for (uint32_t i = 0; i < r.bytes / 4; ++i)
        put(r.data[i]);
    return out;
}

/// False, and `r` not to be used, if this build can't play it: another mode or quality than there is,
/// or made with other buffer sizes.
inline bool recordingFromBytes(const std::vector<uint8_t> &in, Recording &r)
{
    const auto word = [&](size_t i) {
        const uint8_t *b = in.data() + 4 * i;
        return static_cast<uint32_t>(b[0]) | static_cast<uint32_t>(b[1]) << 8 | static_cast<uint32_t>(b[2]) << 16
            | static_cast<uint32_t>(b[3]) << 24;
    };
    if (in.size() <= kRecordingHeader || in.size() % 4 != 0 || in.size() > kRecordingHeader + sizeof(r.data)
        || word(0) > uint32_t(kSpectral) || word(1) >= uint32_t(Firmware::kNumQualities) || word(2) != Firmware::buffers(static_cast<int>(word(1))).large
        || word(3) != Firmware::buffers(static_cast<int>(word(1))).small)
        return false;
    r.mode = word(0);
    r.quality = word(1);
    r.bytes = static_cast<uint32_t>(in.size() - kRecordingHeader);
    for (uint32_t i = 0; i < r.bytes / 4; ++i)
        r.data[i] = word(4 + i);
    return true;
}

} // namespace clowns
