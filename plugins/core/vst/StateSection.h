// SPDX-License-Identifier: MIT
//
// Data after the knob entries of a saved state (State.h), for a plug-in that saves more than its
// knobs: Beads FX's frozen recording, Beads' held chord.

#pragma once

#include "pluginterfaces/base/ibstream.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace lab::vst {

/// After the entries, a plug-in may write sections: data that isn't a knob value, such as Beads FX's
/// frozen recording. A plug-in without any writes nothing here, and readState() stops after the
/// entries, so a reader that knows no sections isn't disturbed by them. This layout is permanent
/// too:
///
///     offset  size  field
///     0       4     tag: four ASCII characters that name the section
///     4       4     version, uint32: of this section's content, from 1
///     8       4     size, uint32: bytes of content
///     12      4     CRC-32 (the zip one) of the content
///     16      size  content
bool writeSection(Steinberg::IBStream *stream, uint32_t tag, uint32_t version, std::span<const uint8_t> content);

enum class SectionResult {
    Found,
    Absent,    // the stream ended, tidily, without it
    Damaged,   // cut short, too large, or the checksum is wrong: don't use it
};

/// Call right after readState(). Looks for the section `tag`, skipping others, and reads its content
/// if it is at most `maxSize` bytes and intact; `content` is empty otherwise. Memory grows only as
/// bytes really arrive, so a wrong size in a damaged file can't ask for more than that.
SectionResult readSection(Steinberg::IBStream *stream, uint32_t tag, size_t maxSize, uint32_t &version,
                          std::vector<uint8_t> &content);

} // namespace lab::vst
