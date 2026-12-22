// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH
// Modified 2026-12-21: writeSection() and readSection().

#include "State.h"

#include "base/source/fstreamer.h"

#include <algorithm>
#include <cmath>

namespace lab::vst {

using Steinberg::IBStreamer;

namespace {

// More entries than any plug-in has parameters: the stream is not a state, and the count must
// not drive a long loop.
constexpr uint32_t kMaxEntries = 4096;

constexpr size_t kPiece = 65536;   // bytes read or written at a time

uint32_t crc32(std::span<const uint8_t> bytes)
{
    uint32_t table[256];
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int bit = 0; bit < 8; ++bit)
            c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        table[i] = c;
    }
    uint32_t crc = 0xFFFFFFFFu;
    for (const uint8_t byte : bytes)
        crc = table[(crc ^ byte) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

/// Reads until `size` bytes are there or the stream has no more. A host's stream may return fewer
/// bytes per call than asked.
size_t readBytes(Steinberg::IBStream *stream, uint8_t *out, size_t size)
{
    size_t done = 0;
    while (done < size) {
        Steinberg::int32 got = 0;
        const auto want = static_cast<Steinberg::int32>(std::min(size - done, kPiece));
        if (stream->read(out + done, want, &got) != Steinberg::kResultOk || got <= 0 || got > want)
            break;
        done += static_cast<size_t>(got);
    }
    return done;
}

bool writeBytes(Steinberg::IBStream *stream, const uint8_t *in, size_t size)
{
    for (size_t done = 0; done < size;) {
        Steinberg::int32 put = 0;
        const auto want = static_cast<Steinberg::int32>(std::min(size - done, kPiece));
        // The callee takes a non-const pointer but only reads from it.
        if (stream->write(const_cast<uint8_t *>(in) + done, want, &put) != Steinberg::kResultOk || put <= 0)
            return false;
        done += static_cast<size_t>(put);
    }
    return true;
}

} // namespace

bool writeState(Steinberg::IBStream *stream, uint32_t magic, uint32_t version, std::span<const double> values)
{
    if (!stream)
        return false;
    IBStreamer streamer(stream, kLittleEndian);
    if (!streamer.writeInt32u(magic) || !streamer.writeInt32u(version)
        || !streamer.writeInt32u(static_cast<uint32_t>(values.size())))
        return false;
    for (uint32_t id = 0; id < values.size(); ++id)
        if (!streamer.writeInt32u(id) || !streamer.writeDouble(values[id]))
            return false;
    return true;
}

bool readState(Steinberg::IBStream *stream, uint32_t magic, uint32_t &version, std::span<double> values)
{
    if (!stream)
        return false;
    IBStreamer streamer(stream, kLittleEndian);
    Steinberg::uint32 fileMagic = 0, fileVersion = 0, count = 0;
    if (!streamer.readInt32u(fileMagic) || fileMagic != magic || !streamer.readInt32u(fileVersion)
        || !streamer.readInt32u(count) || count > kMaxEntries)
        return false;
    for (uint32_t i = 0; i < count; ++i) {
        Steinberg::uint32 id = 0;
        double value = 0.0;
        if (!streamer.readInt32u(id) || !streamer.readDouble(value))
            return false;
        if (id < values.size() && std::isfinite(value))
            values[id] = std::clamp(value, 0.0, 1.0);
    }
    version = fileVersion;
    return true;
}

bool writeSection(Steinberg::IBStream *stream, uint32_t tag, uint32_t version, std::span<const uint8_t> content)
{
    if (!stream)
        return false;
    IBStreamer streamer(stream, kLittleEndian);
    return streamer.writeInt32u(tag) && streamer.writeInt32u(version)
        && streamer.writeInt32u(static_cast<uint32_t>(content.size())) && streamer.writeInt32u(crc32(content))
        && writeBytes(stream, content.data(), content.size());
}

SectionResult readSection(Steinberg::IBStream *stream, uint32_t tag, size_t maxSize, uint32_t &version,
                          std::vector<uint8_t> &content)
{
    content.clear();
    if (!stream)
        return SectionResult::Absent;
    for (;;) {
        uint8_t header[16];
        const size_t got = readBytes(stream, header, sizeof(header));
        if (got == 0)
            return SectionResult::Absent;
        if (got < sizeof(header))
            return SectionResult::Damaged;
        const auto field = [&](int i) {
            const uint8_t *b = header + 4 * i;
            return static_cast<uint32_t>(b[0]) | static_cast<uint32_t>(b[1]) << 8 | static_cast<uint32_t>(b[2]) << 16
                | static_cast<uint32_t>(b[3]) << 24;
        };
        const bool wanted = field(0) == tag;
        const size_t size = field(2);
        if (wanted && size > maxSize)
            return SectionResult::Damaged;
        std::vector<uint8_t> piece(std::min(size, kPiece));
        for (size_t done = 0; done < size;) {
            const size_t n = std::min(size - done, kPiece);
            if (readBytes(stream, piece.data(), n) != n) {
                content.clear();
                return SectionResult::Damaged;
            }
            if (wanted)
                content.insert(content.end(), piece.begin(), piece.begin() + static_cast<std::ptrdiff_t>(n));
            done += n;
        }
        if (!wanted)
            continue;
        if (crc32(content) != field(3)) {
            content.clear();
            return SectionResult::Damaged;
        }
        version = field(1);
        return SectionResult::Found;
    }
}

} // namespace lab::vst
