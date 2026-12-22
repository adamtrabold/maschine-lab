// SPDX-License-Identifier: MIT
//
// The two hands Clowns FX adds to the module's Freeze, both off by default: AutoFreeze (in time, or in the gaps
// of what comes in) and the touch strip. design/clowns/spec.md section 9. They only decide, once per block,
// whether the recording is held and which spot of it plays; the firmware does the rest.
//
// The spot is chosen among the loud parts of what is held (LoudParts), so it never lands in a silence between two hits.

#pragma once

#include "engine/Modulation.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace clowns {

enum AutoFreeze { kAutoOff, kAuto4Bars, kAuto2Bars, kAuto1Bar, kAutoHalf, kAutoGaps, kNumAutoFreeze };

constexpr float kStripLive = 0.2f;           // the first fifth of the strip lets go
constexpr float kStripMoved = 0.02f;         // this far is a new touch
constexpr float kStripMemory = 0.25f;        // seconds recorded before the strip can hold
constexpr float kLoudPart = 0.126f;          // a part counts as loud down to 9 dB below the loudest one (power)
constexpr float kShortestListen = 0.25f;     // seconds AutoFreeze listens for at least
constexpr float kGapQuiet = 0.0316f;         // Gaps: quiet = 30 dB below the recent peak...
constexpr float kGapFloor = 0.001f;          // ...or below -60 dBFS
constexpr float kGapPeakSeconds = 8.f;       // how slowly the recent peak is forgotten
constexpr float kGapIn = 0.03f, kGapOut = 0.08f;   // seconds: the held sound's fades

/// How loud the recording is, 8 ms at a time, newest first. Knows only what was recorded: it stands still while held.
class LoudParts
{
public:
    static constexpr int kBlocks = 8, kBins = 1056;   // 8.4 s

    void clear()
    {
        bins_.fill(0.f);
        head_ = blocks_ = count_ = 0;
        sum_ = 0.f;
        filled_ = 0;
    }
    void record(float power)
    {
        sum_ += power;
        if (++blocks_ < kBlocks)
            return;
        head_ = (head_ + 1) % kBins;
        bins_[head_] = sum_ / kBlocks;
        filled_ = std::min(filled_ + 1, kBins);
        sum_ = 0.f;
        blocks_ = 0;
    }
    /// A recording that came with the project, or back after a restart: its loudness, newest first.
    void fill(const float *bins, int count)
    {
        clear();
        filled_ = std::min(count, kBins);
        for (int i = 0; i < filled_; ++i)
            bins_[(kBins - i) % kBins] = bins[i];
    }
    int recorded() const { return filled_ * kBlocks; }
    /// Finds the loud parts among the newest `blocks`.
    void find(int blocks)
    {
        const int n = std::clamp(blocks / kBlocks, 0, filled_);
        float top = 0.f;
        for (int i = 0; i < n; ++i)
            top = std::max(top, bins_[(head_ - i + kBins) % kBins]);
        count_ = 0;
        for (int i = 0; i < n && top > 0.f; ++i)
            if (bins_[(head_ - i + kBins) % kBins] >= top * kLoudPart)
                loud_[count_++] = static_cast<int16_t>(i);
    }
    bool any() const { return count_ > 0; }
    /// Blocks before the newest sound: 0 = the newest loud part, 1 = the oldest. -1: nothing there.
    float blocksBack(float spot) const
    {
        if (count_ == 0)
            return -1.f;
        const int i = std::clamp(static_cast<int>(spot * static_cast<float>(count_)), 0, count_ - 1);
        return static_cast<float>((loud_[i] + 1) * kBlocks + blocks_);
    }

private:
    std::array<float, kBins> bins_{};
    std::array<int16_t, kBins> loud_{};
    int head_ = 0, blocks_ = 0, count_ = 0, filled_ = 0;
    float sum_ = 0.f;
};

/// The song's position in quarter notes, one block at a time; at the song's tempo when it is stopped.
class SongClock
{
public:
    void setTransport(const lab::mi::Transport &t)
    {
        tempo_ = t.tempoValid && t.tempo > 0.0 ? t.tempo : 120.0;
        bar_ = t.barQuarters > 0.0 ? t.barQuarters : 4.0;
        if (!t.playing || !t.positionValid)
            return;
        // Small differences are the host's block edges; following them would cross a bar line twice.
        const double off = t.ppq - quarters_;
        quarters_ += std::fabs(off) > 0.05 ? off : 0.1 * off;
    }
    void advance(double seconds) { quarters_ += seconds * tempo_ / 60.0; }
    double bar() const { return bar_; }
    double beatSeconds() const { return 60.0 / tempo_; }
    double within(double length) const { return quarters_ - length * std::floor(quarters_ / length); }

private:
    double quarters_ = 0.0, tempo_ = 120.0, bar_ = 4.0;
};

class Holds
{
public:
    enum Hand { kNobody, kStrip, kAuto };
    struct Block
    {
        bool hold = false;
        bool listening = false;    // AutoFreeze is catching: play the newest sound
        float blocksBack = -1.f;   // the spot to play, or -1: Position as the module has it
        bool gaps = false;         // the sound coming in goes straight out, and the module's is faded by `level`
        float level = 1.f;
    };

    void reset()
    {
        clear();
        envelope_ = peak_ = level_ = 0.f;
        quiet_ = 1 << 20;
        playing_ = false;
    }
    /// The memory is empty: nothing to hold. As the module lets go of Freeze then, the strip lets go too, until it is
    /// touched again.
    void clear()
    {
        stripWaits_ = true;
        stripAt_ = -1.f;
        parts_.clear();
        hand_ = kNobody;
        caught_ = false;
        listened_ = 0;
        heard_ = false;
    }
    /// The memory holds a saved sound, this loud.
    void fill(const float *bins, int count) { parts_.fill(bins, count); }
    Hand hand() const { return hand_; }
    SongClock &clock() { return clock_; }

    /// `strip`: 0..1, or 0 when it isn't used. `spot`: the Position knob. `byHand`: the Freeze knob or jack holds.
    /// `power`: the mean square of what comes in. `memory`: blocks the recording holds.
    Block next(int autoFreeze, float strip, float spot, bool byHand, float power, int memory, double blockSeconds)
    {
        clock_.advance(blockSeconds);
        const float dt = static_cast<float>(blockSeconds);
        const float amplitude = std::sqrt(power);
        envelope_ += (amplitude - envelope_) * (amplitude > envelope_ ? 0.5f : std::min(1.f, dt / 0.03f));
        peak_ = std::max(envelope_, peak_ * (1.f - dt / kGapPeakSeconds));
        const float edge = std::max(peak_ * kGapQuiet, kGapFloor);
        playing_ = envelope_ > (playing_ ? edge : 1.4f * edge);
        quiet_ = playing_ ? 0 : std::min(quiet_ + 1, 1 << 20);
        heard_ = heard_ || playing_;

        const int beat = static_cast<int>(clock_.beatSeconds() / blockSeconds);
        if (stripAt_ < 0.f)
            stripAt_ = strip;
        stripWaits_ = stripWaits_ && strip >= kStripLive && std::fabs(strip - stripAt_) < kStripMoved;
        const bool stripHolds = strip >= kStripLive && !stripWaits_ && static_cast<float>(parts_.recorded()) * dt >= kStripMemory;
        Block b;
        bool autoHolds = false;
        int window = memory;
        if (autoFreeze == kAutoGaps) {
            b.gaps = true;
            autoHolds = !playing_;   // nothing silent goes into the memory
            window = std::min(beat, memory);
            const bool sounds = byHand || stripHolds || (heard_ && quiet_ >= beat);
            level_ = std::clamp(level_ + (sounds ? dt / kGapIn : -dt / kGapOut), 0.f, 1.f);
            b.level = level_;
        } else if (autoFreeze > kAutoOff) {
            level_ = 0.f;
            const double length = autoFreeze == kAuto4Bars ? 4 * clock_.bar() : autoFreeze == kAuto2Bars ? 2 * clock_.bar()
                                : autoFreeze == kAuto1Bar ? clock_.bar() : 2.0;
            const double shortest = kShortestListen / clock_.beatSeconds();
            const double listen = std::min({std::max(autoFreeze == kAutoHalf ? 0.5 : 1.0, shortest), 0.75 * length,
                                            0.9 * memory * blockSeconds / clock_.beatSeconds()});
            window = static_cast<int>(listen * clock_.beatSeconds() / blockSeconds) - 2 * LoudParts::kBlocks;   // not the end of the last catch
            if (clock_.within(length) < listen) {
                if (caught_)
                    listened_ = 0;
                caught_ = false;
                listened_ = byHand || stripHolds ? 0 : listened_ + 1;
            } else {
                caught_ = caught_ || listened_ > window * 3 / 4;   // most of the beat was heard live
                autoHolds = caught_;
                listened_ = caught_ ? listened_ : 0;
            }
            b.listening = !autoHolds;
        } else {
            level_ = 0.f;
        }
        if (byHand || stripHolds) {   // a hand holds: AutoFreeze waits, and starts again at its next beat
            caught_ = false;
            listened_ = 0;
        }

        const Hand hand = stripHolds ? kStrip : autoHolds && !byHand ? kAuto : kNobody;
        b.hold = hand != kNobody;
        if (hand != hand_ && hand != kNobody)
            parts_.find(hand == kStrip ? memory : window);
        hand_ = hand;
        if (!b.hold && !byHand)
            parts_.record(power);
        if (hand == kStrip)
            b.blocksBack = parts_.blocksBack((strip - kStripLive) / (1.f - kStripLive));
        else if (hand == kAuto)
            b.blocksBack = parts_.any() ? parts_.blocksBack(spot) : spot * static_cast<float>(window);   // a silent beat is held as silence
        return b;
    }

private:
    LoudParts parts_;
    SongClock clock_;
    Hand hand_ = kNobody;
    bool caught_ = false, playing_ = false, heard_ = false;
    bool stripWaits_ = true;
    float stripAt_ = -1.f;
    int listened_ = 0, quiet_ = 1 << 20;
    float envelope_ = 0.f, peak_ = 0.f, level_ = 0.f;
};

} // namespace clowns
