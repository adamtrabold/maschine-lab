// SPDX-License-Identifier: MIT
//
// beads_guards: runs settings that can crash Beads' delay mode through the whole unmodified engine,
// with no guard, with the first proposal and with the full guard (beads_guard.h). Every run is a
// child process, so a crash is counted rather than ending the program. The recording sits between
// pages that may not be touched, so reading outside it is a crash too.
//
//   beads_guards [runs per kind, default 300] [none|first|full: run only that guard, for a sanitizer build]

#include "beads_spike.h"

#include <cstdlib>
#include <cstring>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

using namespace spike;

/// Our own dice: upstream's are part of what is being tested.
struct Dice
{
    uint32_t state;
    float next() { state = state * 1664525u + 1013904223u; return static_cast<float>(state >> 8) / 16777216.f; }
    float between(float a, float b) { return a + (b - a) * next(); }
    int below(int n) { return static_cast<int>(next() * static_cast<float>(n)); }
    bool chance(float p) { return next() < p; }
};

uint8_t *fencedRecording()
{
    constexpr size_t fence = 1 << 20;
    void *m = mmap(nullptr, 3 * kBank + 2 * fence, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    uint8_t *inside = static_cast<uint8_t *>(m) + fence;
    if (m == MAP_FAILED || mprotect(inside, 3 * kBank, PROT_READ | PROT_WRITE) != 0) {
        perror("beads_guards");
        exit(1);
    }
    return inside;
}

/// Runs the engine two samples at a time; `drive` sets up each call and says whether a tick starts it.
template <typename Drive>
bool play(Beads &b, float seconds, Drive drive)
{
    const auto frames = static_cast<int>(b.dsp->sample_rate() * seconds);
    uint32_t noise = 1;
    Setup s;
    for (int i = 0; i < frames; i += 2) {
        FloatFrame in[2], out[2];
        for (auto &f : in) {
            noise = noise * 1664525u + 1013904223u;
            f.l = f.r = static_cast<float>(static_cast<int32_t>(noise)) / 2147483648.f * 0.3f;
        }
        bool patched = true;
        const bool tick = drive(i, s, patched);
        b.run(s, in, out, 2, tick, patched);
        for (const auto &f : out)
            if (!std::isfinite(f.l) || !std::isfinite(f.r))
                return false;
    }
    return true;
}

/// A clock whose first tick falls 2 to 40 samples after delay mode begins, at 60 to 180 BPM.
bool earlyTick(Beads &b, Dice &d)
{
    const float rate = b.dsp->sample_rate();
    const int period = static_cast<int>(rate * 60 / d.between(60, 180) / 4) & ~1;
    const int first = static_cast<int>(rate * 1.5f) + 2 * (1 + d.below(20));
    const float density = d.chance(0.5f) ? d.between(0, 0.1f) : d.between(0.9f, 1);
    const float time = d.next(), shape = d.next();
    return play(b, 2.2f, [&](int i, Setup &s, bool &) {
        s.size = 1;
        s.density = density;
        s.time = time;
        s.shape = shape;
        s.freeze = i > first - 200;
        s.button = beads::SEED_BUTTON_STATE_LOCKED;
        return i >= first % period && (i - first) % period == 0 && i >= first;
    });
}

/// No clock, Seed latched, a strongly negative density CV near the two spots.
bool densityCv(Beads &b, Dice &d)
{
    const float density = 0.5f + (d.chance(0.5f) ? 1.f : -1.f) * d.between(0.23f, 0.29f);
    const float cv = d.between(-1, -0.6f), time = d.next(), shape = d.next();
    const float freezeAt = d.between(1.6f, 2.4f) * b.dsp->sample_rate();
    // Upstream reads outside only once the loop has run past the write position, so put that close.
    *b.dsp->mutable_delay_write_ptr() = static_cast<int>(freezeAt + d.between(0.05f, 1) * b.dsp->sample_rate()) / b.dsp->ratio();
    return play(b, 4, [&](int i, Setup &s, bool &patched) {
        s.size = 1;
        s.density = density;
        s.densityCv = cv;
        s.time = time;
        s.shape = shape;
        s.freeze = static_cast<float>(i) > freezeAt;
        s.button = beads::SEED_BUTTON_STATE_LOCKED;
        return patched = false;
    });
}

/// Everything at once: every setting jumps at random moments, the clock is plugged and unplugged, and
/// ticks come at song speeds, very fast or not at all.
bool anything(Beads &b, Dice &d)
{
    int period = 6000, nextTick = 0, nextChange = 0;
    bool plugged = false;
    return play(b, 8, [&](int i, Setup &s, bool &patched) {
        if (i >= nextChange) {
            nextChange = i + 2 * (1 + d.below(d.chance(0.3f) ? 100 : 12000));
            s.size = d.chance(0.9f) ? 1.f : d.next();
            s.density = d.next();
            s.densityCv = d.chance(0.5f) ? d.between(-1, 1) : 0.f;
            s.time = d.chance(0.2f) ? 1.f : d.next();
            s.amount = d.chance(0.3f) ? d.between(-1, 1) : 0.f;
            s.shape = d.next();
            s.pitch = d.chance(0.3f) ? d.between(-24, 24) : 0.f;
            s.freeze = d.chance(0.7f);
            s.button = static_cast<beads::SeedButtonState>(d.below(3));
            plugged = d.chance(0.5f);
            const float seconds = d.chance(0.3f) ? d.between(0.0001f, 0.02f) : d.between(0.02f, 3.99f);
            period = std::max(static_cast<int>(b.dsp->sample_rate() * seconds) & ~1, 2);
        }
        patched = plugged;
        if (i < nextTick)
            return false;
        nextTick = i + period;
        return true;
    });
}

using Case = bool (*)(Beads &, Dice &);

struct Outcome { int crashed = 0, notANumber = 0; };

/// How `runs` varied runs of a case end.
Outcome survey(Case run, Guard guard, int runs, uint8_t *recording)
{
    Outcome o;
    for (int i = 0; i < runs; ++i) {
        const pid_t child = fork();
        if (child == 0) {
            Dice d { static_cast<uint32_t>(i) * 2654435769u + 7u };
            for (int k = 0; k < 4; ++k)
                d.next();
            Beads b(i % 4, i % 8 >= 4, recording);
            b.guard = DelayGuard(guard);
            _exit(run(b, d) ? 0 : 99);
        }
        int status = 0;
        waitpid(child, &status, 0);
        const bool wrong = WIFEXITED(status) && WEXITSTATUS(status) == 99;
        o.notANumber += wrong;
        o.crashed += !wrong && status != 0;
    }
    return o;
}

} // namespace

int main(int argc, char **argv)
{
    const int runs = argc > 1 ? atoi(argv[1]) : 300;
    const char *only = argc > 2 ? argv[2] : nullptr;
    uint8_t *recording = fencedRecording();
    const struct { const char *name; Case run; } cases[] = { { "early tick", earlyTick }, { "density CV", densityCv }, { "anything", anything } };
    const struct { const char *name; Guard guard; } guards[] = { { "none", Guard::None }, { "first", Guard::First }, { "full", Guard::Full } };
    bool safe = true;
    for (const auto &c : cases)
        for (const auto &g : guards) {
            if (only && strcmp(only, g.name) != 0)
                continue;
            const Outcome o = survey(c.run, g.guard, runs, recording);
            printf("%-11s guard %-6s %3d of %d runs crashed, %d with a value that isn't a number\n", c.name, g.name, o.crashed, runs, o.notANumber);
            fflush(stdout);
            safe = safe && (g.guard != Guard::Full || (o.crashed == 0 && o.notANumber == 0));
        }
    return safe ? 0 : 1;
}
