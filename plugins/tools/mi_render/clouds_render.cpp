// SPDX-License-Identifier: MIT
//
// clouds_render / parasites_render: the unmodified Clouds (or Parasites) processor rendered directly,
// the way the firmware runs it (clouds.cc, cv_scaler.cc), at its own 32 kHz: no VST3, no resampling,
// none of Clowns' code. The reference that Clowns is compared with. Written for this project; it
// does not use upstream's test driver.
//
//   clouds_render --out f.wav [--in in32k.wav] [--seconds 3] [--mode 0] [--quality 0]
//                 [--position 0.5] [--size 0.5] [--pitch 0] [--density 0.5] [--texture 0.5]
//                 [--blend 1] [--spread 0] [--feedback 0] [--reverb 0]
//                 [--freeze-at t] [--trig "0,0.5"] [--gate 0.1] [--note "0:0,0.5:7"]
//                 [--gain 1]
//   Pots are fixed, so the smoothing of cv_scaler.cc has settled. --blend is the DRY/WET setting
//   before cv_scaler.cc's 1.05x - 0.025. --trig: TRIG goes high at each time for --gate seconds.
//   --note: V/OCT in semitones from a time on, through cv_scaler.cc's note filter. Input and output
//   are 16 bits, as the codec's; the output file is 32-bit float, sample / 32768 * gain.

#include "clouds/dsp/granular_processor.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::vector<std::string> split(const std::string &text, char separator)
{
    std::vector<std::string> parts;
    std::stringstream stream(text);
    for (std::string part; std::getline(stream, part, separator);)
        parts.push_back(part);
    return parts;
}

// 32-bit float stereo, as tools/wavstats.py writes it.
std::vector<float> readWav(const std::string &path)
{
    std::ifstream file(path, std::ios::binary);
    std::vector<char> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    std::vector<float> samples;
    uint16_t format = 0, channels = 0, bits = 0;
    uint32_t rate = 0;
    for (size_t at = 12; at + 8 <= data.size();) {
        uint32_t size = 0;
        std::memcpy(&size, &data[at + 4], 4);
        const char *body = &data[at] + 8;
        if (!std::memcmp(&data[at], "fmt ", 4)) {
            std::memcpy(&format, body, 2);
            std::memcpy(&channels, body + 2, 2);
            std::memcpy(&rate, body + 4, 4);
            std::memcpy(&bits, body + 14, 2);
        } else if (!std::memcmp(&data[at], "data", 4)) {
            samples.resize(std::min<size_t>(size, data.size() - at - 8) / 4);
            std::memcpy(samples.data(), body, samples.size() * 4);
        }
        at += 8 + size + (size & 1);
    }
    if (bits != 32 || channels != 2 || rate != 32000) {
        fprintf(stderr, "%s: need 32 kHz stereo 32-bit float\n", path.c_str());
        exit(1);
    }
    return samples;
}

void writeWav(const std::string &path, const std::vector<float> &x)
{
    std::ofstream f(path, std::ios::binary);
    auto u32 = [&](uint32_t v) { f.write(reinterpret_cast<const char *>(&v), 4); };
    auto u16 = [&](uint16_t v) { f.write(reinterpret_cast<const char *>(&v), 2); };
    const uint32_t bytes = static_cast<uint32_t>(x.size() * 4);
    f.write("RIFF", 4), u32(36 + bytes), f.write("WAVEfmt ", 8), u32(16), u16(3), u16(2);
    u32(32000), u32(32000 * 8), u16(8), u16(32), f.write("data", 4), u32(bytes);
    f.write(reinterpret_cast<const char *>(x.data()), bytes);
}

// The firmware's processor is a global: zero bytes before Init().
struct Zeroed
{
    clouds::GranularProcessor processor;
};
alignas(8) uint8_t block_mem[118784];
alignas(8) uint8_t block_ccm[65536 - 128];

} // namespace

int main(int argc, char **argv)
{
    std::map<std::string, std::string> args;
    for (int i = 1; i + 1 < argc; i += 2)
        args[argv[i] + 2] = argv[i + 1];
    auto num = [&](const char *key, double fallback) { return args.count(key) ? atof(args[key].c_str()) : fallback; };

    auto zeroed = std::unique_ptr<Zeroed>(new Zeroed());
    clouds::GranularProcessor &processor = zeroed->processor;
    processor.Init(block_mem, sizeof(block_mem), block_ccm, sizeof(block_ccm));
    processor.set_quality(static_cast<int>(num("quality", 0)));
    processor.set_playback_mode(static_cast<clouds::PlaybackMode>(static_cast<int>(num("mode", 0))));
    processor.Prepare();

    std::vector<float> input;
    if (args.count("in"))
        input = readWav(args["in"]);
    std::vector<double> trigs;
    for (const std::string &t : split(args["trig"], ','))
        trigs.push_back(atof(t.c_str()));
    std::vector<std::pair<double, double>> notes;
    for (const std::string &n : split(args["note"], ','))
        notes.emplace_back(atof(split(n, ':')[0].c_str()), atof(split(n, ':')[1].c_str()));

    constexpr int kBlock = 32;
    const int blocks = static_cast<int>(num("seconds", 3) * 1000);
    const double gain = num("gain", 1), gate = num("gate", 0.1), freezeAt = num("freeze-at", 1e9);
    std::vector<float> output;
    float note = notes.empty() ? 0.f : static_cast<float>(notes[0].second);
    bool high = false;
    for (int b = 0; b < blocks; ++b) {
        const double time = b * 0.001 + 1e-9;
        clouds::ShortFrame in[kBlock] = {}, out[kBlock];
        for (int i = 0; i < kBlock; ++i)
            for (int c = 0; c < 2; ++c) {
                const size_t at = (static_cast<size_t>(b) * kBlock + i) * 2 + c;
                const float x = at < input.size() ? input[at] : 0.f;
                const int s = std::clamp(static_cast<int>(std::lrintf(x * 32768.f)), -32768, 32767);
                (c ? in[i].r : in[i].l) = static_cast<short>(s);
            }
        // cv_scaler.cc Read()
        clouds::Parameters *p = processor.mutable_parameters();
        p->position = static_cast<float>(num("position", 0.5));
        p->size = static_cast<float>(num("size", 0.5));
        p->density = static_cast<float>(num("density", 0.5));
        p->texture = static_cast<float>(num("texture", 0.5));
        p->dry_wet = std::clamp(static_cast<float>(num("blend", 1)) * 1.05f - 0.025f, 0.f, 1.f);
        p->stereo_spread = static_cast<float>(num("spread", 0));
        p->feedback = static_cast<float>(num("feedback", 0));
        p->reverb = static_cast<float>(num("reverb", 0));
        float target = 0.f;
        for (const auto &n : notes)
            if (time >= n.first)
                target = static_cast<float>(n.second);
        if (std::fabs(target - note) > 0.5f)
            note = target;
        else
            note += 0.2f * (target - note);
        p->pitch = std::clamp(static_cast<float>(num("pitch", 0)) + note, -48.f, 48.f);
        p->freeze = time >= freezeAt;
        bool gateNow = false;
        for (double t : trigs)
            gateNow = gateNow || (time >= t && time < t + gate);
        p->trigger = gateNow && !high;
        p->gate = gateNow;
        high = gateNow;
        processor.Process(in, out, kBlock);
        processor.Prepare();
        for (int i = 0; i < kBlock; ++i) {
            output.push_back(static_cast<float>(out[i].l / 32768.0 * gain));
            output.push_back(static_cast<float>(out[i].r / 32768.0 * gain));
        }
    }
    writeWav(args["out"], output);
    return 0;
}
