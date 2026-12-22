// SPDX-License-Identifier: MIT
//
// Tests of Clowns' engine without VST3. `clowns_tests bench` prints the cost of each mode instead.

#include "ClownsFirmware.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

using namespace clowns;

// Every allocation in the process, to prove the audio path makes none.
static long gAllocations = 0;
void *operator new(size_t size)
{
    ++gAllocations;
    if (void *p = std::malloc(size ? size : 1))
        return p;
    throw std::bad_alloc();
}
void operator delete(void *p) noexcept { std::free(p); }
void operator delete(void *p, size_t) noexcept { std::free(p); }

namespace {

int failures = 0;
void check(bool ok, const std::string &what)
{
    if (!ok) {
        ++failures;
        printf("FAIL: %s\n", what.c_str());
    }
}

constexpr int kBlock = Firmware::kBlock;

struct Noise
{
    uint32_t s = 12345;
    float bi()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return static_cast<float>(s >> 8) / 8388608.f - 1.f;
    }
};

/// Knobs that move all the time, with hits, holds and freezes.
FirmwareInputs moving(int block)
{
    auto wave = [&](float hz, float phase) { return 0.5f + 0.49f * std::sin(6.2831853f * (hz * block * 0.001f + phase)); };
    FirmwareInputs k;
    k.position = wave(0.7f, 0.f);
    k.size = wave(0.31f, 0.3f);
    k.pitch = 24.f * (wave(0.23f, 0.1f) - 0.5f);
    k.density = wave(0.17f, 0.6f);
    k.texture = wave(0.41f, 0.8f);
    k.dryWet = 1.f;
    k.spread = wave(0.13f, 0.5f);
    k.feedback = 0.5f * wave(0.11f, 0.2f);
    k.reverb = 0.5f * wave(0.19f, 0.4f);
    k.freeze = block % 3000 > 2200;
    k.trigger = block % 400 == 0;
    k.gate = block % 1500 < 200;
    return k;
}

std::vector<int16_t> render(Firmware &f, int blocks, int from = 0, uint32_t seed = 12345, bool *finite = nullptr)
{
    Noise noise{seed};
    std::vector<int16_t> out(static_cast<size_t>(blocks) * kBlock * 2);
    int16_t in[kBlock * 2];
    for (int b = 0; b < blocks; ++b) {
        for (auto &x : in)
            x = static_cast<int16_t>(9000.f * noise.bi());
        const bool ok = f.process(moving(from + b), in, &out[static_cast<size_t>(b) * kBlock * 2]);
        if (finite)
            *finite = *finite && ok;
    }
    return out;
}

double rms(const std::vector<int16_t> &x)
{
    double sum = 0;
    for (int16_t v : x)
        sum += double(v) * v;
    return std::sqrt(sum / x.size()) / 32768.0;
}

std::unique_ptr<Firmware> make(bool parasites) { return parasites ? makeParasites() : makeClouds(); }
std::string name(bool parasites, int mode, int quality)
{
    return std::string(parasites ? "Parasites" : "Clouds") + " mode " + std::to_string(mode) + " quality " + std::to_string(quality);
}

void testFirmware()
{
    for (bool parasites : {false, true})
        for (int mode = 0; mode < (parasites ? 6 : 4); ++mode)
            for (int quality = 0; quality < 4; ++quality) {
                const std::string what = name(parasites, mode, quality);
                auto a = make(parasites), b = make(parasites);
                a->start(mode, quality);
                b->start(mode, quality);
                b->setSpreadSpectral(false);
                const long before = gAllocations;
                bool finite = true;
                auto x = render(*a, 6000, 0, 12345, &finite);
                check(gAllocations - before <= 1, what + ": no allocation while playing");   // 1: render's own vector
                check(finite, what + ": finite");
                check(rms(x) > 0.003, what + ": makes sound (rms " + std::to_string(rms(x)) + ")");
                check(x == render(*b, 6000), what + ": spread calculation == all at once");
                // start() is a true power-up.
                a->start(mode, quality);
                check(x == render(*a, 6000), what + ": start() starts over exactly");
                if (mode > 3)
                    continue;
                // Save and load, frozen, in the middle of whatever Spectral is doing.
                for (int extra : {0, 7}) {
                    render(*a, 2300 + extra);   // frozen since 2200
                    std::vector<uint32_t> data(Firmware::kMaxRecording / 4), again(data.size());
                    const size_t bytes = a->saveRecording(data.data());
                    check(bytes == a->recordingSize() && bytes <= Firmware::kMaxRecording, what + ": recording size");
                    b->start(mode, quality);
                    check(!b->loadRecording(data.data(), bytes - 4), what + ": short recording refused");
                    auto wrong = data;
                    wrong[2] = 0x7fffffff;
                    if (mode != 3)
                        check(!b->loadRecording(wrong.data(), bytes), what + ": write head out of range refused");
                    check(b->loadRecording(data.data(), bytes), what + ": recording loads");
                    b->saveRecording(again.data());
                    check(data == again, what + ": recording saves back the same");
                    b->select(mode, quality ^ 1);
                    check(!b->loadRecording(data.data(), bytes), what + ": other quality refused");
                }
            }
    // A second engine running in between changes nothing.
    auto a = makeClouds(), b = makeClouds(), c = makeParasites();
    a->start(0, 0);
    b->start(0, 0);
    c->start(5, 0);
    std::vector<int16_t> alone = render(*a, 1000), mixed;
    a->start(0, 0);
    Noise noise;
    int16_t in[kBlock * 2], out[kBlock * 2], other[kBlock * 2];
    for (int k = 0; k < 1000; ++k) {
        for (auto &x : in)
            x = static_cast<int16_t>(9000.f * noise.bi());
        a->process(moving(k), in, out);
        b->process(moving(k + 77), in, other);
        c->process(moving(k + 99), in, other);
        mixed.insert(mixed.end(), out, out + kBlock * 2);
    }
    check(alone == mixed, "engines side by side don't change each other");
}

void bench()
{
    printf("microseconds per 1 ms block (average, worst; each block the fastest of 7 runs)\n");
    for (bool parasites : {false, true})
        for (int mode = 0; mode < (parasites ? 6 : 4); ++mode)
            for (int quality = 0; quality < 4; ++quality)
                for (bool spread : {false, true}) {
                    if (mode != 3 && !spread)
                        continue;
                    std::vector<double> best(3000, 1e9);
                    for (int run = 0; run < 7; ++run) {
                        auto f = make(parasites);
                        f->start(mode, quality);
                        f->setSpreadSpectral(spread);
                        Noise noise;
                        int16_t in[kBlock * 2], out[kBlock * 2];
                        for (size_t b = 0; b < best.size(); ++b) {
                            for (auto &x : in)
                                x = static_cast<int16_t>(9000.f * noise.bi());
                            const auto t = std::chrono::steady_clock::now();
                            f->process(moving(static_cast<int>(b)), in, out);
                            best[b] = std::min(best[b], std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t).count());
                        }
                    }
                    double sum = 0, worst = 0;
                    for (double t : best)
                        sum += t, worst = std::max(worst, t);
                    printf("%-30s %s %6.1f %6.1f\n", name(parasites, mode, quality).c_str(), spread ? "spread " : "at once", sum / best.size(), worst);
                }
}

} // namespace

int main(int argc, char **argv)
{
    if (argc > 1 && std::string(argv[1]) == "bench") {
        bench();
        return 0;
    }
    testFirmware();
    printf(failures ? "%d failure(s)\n" : "clowns_tests: all passed\n", failures);
    return failures ? 1 : 0;
}
