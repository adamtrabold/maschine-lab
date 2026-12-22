// SPDX-License-Identifier: MIT
//
// Plates (a port of Mutable Instruments Plaits) as a VST3 plug-in: what is Plates' own on the VST3 side, namely how
// its engine connects (rate adapter, note events with IDs), the display texts that depend on other
// parameters, and the conversion of old saves. Buses, the process loop, parameters, state and
// MIDI controllers come from lab::vst::NotePlugin (core/vst) and PluginInfo kInfo (PVoiceParams.h);
// the sound is in PVoiceEngine (around the unmodified plaits::Voice).
// Modelled on NI's Zacken (maschine-plus-sdk-examples, plugins/zacken/ZackenPlugin.cpp).

#include "PVoiceEngine.h"
#include "PVoiceParams.h"

#include "vst/NotePlugin.h"
#include "engine/RateAdapter.h"
#include "vst/Factory.h"

#include "plaits/resources.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace pvoice {

// Plaits' chord tables (plaits/dsp/chords/chord_bank.cc). Built with JON_CHORDS (17 chords, spec
// v1.4); the 11 default chords are kept for converting older saves.
constexpr const char *kChordNames[kNumChords] = {"Octave",  "Fifth",   "Minor",    "Minor 7",   "Minor 9", "Minor 11",
                                                 "Major",   "Major 7", "Major 9",  "Sus4",      "6/9",     "Major 6",
                                                 "Spread M7", "Dom 7", "Dom 7 b9", "Half Dim", "Dim 7"};
// v1.3 chord index (OCT 5 sus4 m m7 m9 m11 69 M9 M7 M) -> the same-named v1.4 chord.
constexpr int kOldChordToNew[11] = {0, 1, 9, 2, 3, 4, 5, 10, 8, 7, 6};

class Plugin : public lab::vst::NotePlugin
{
public:
    Plugin() : NotePlugin(kInfo, kNumRoles) {}

    static FUnknown *createInstance(void *) { return static_cast<IAudioProcessor *>(new Plugin); }

    tresult PLUGIN_API setupProcessing(ProcessSetup &setup) override
    {
        adapter_.prepare(setup.sampleRate);
        return NotePlugin::setupProcessing(setup);
    }

protected:
    bool formatDynamic(ParamID id, ParamValue value, char *text, size_t size) override
    {
        const int engine = static_cast<int>(std::lround(plain(kParamEngine)));
        const int mode = static_cast<int>(std::lround(plain(kParamMode)));
        if (id == kParamHarmonics) {
            const float h = static_cast<float>(lab::params::toPlain(kParams[kParamHarmonics], value));
            if (engine >= 2 && engine <= 4) {
                // six_op_engine.cc: patch_index_quantizer_ (32 steps, not symmetric) of harmonics * 1.02;
                // the name is bytes 118..127 of the packed DX7 voice (plaits/dsp/fm/patch.h).
                const int index = std::clamp(static_cast<int>(h * 1.02f * 32.f), 0, 31);
                const uint8_t *data = plaits::fm_patches_table[engine - 2] + index * 128 + 118;
                char name[11] = {};
                for (int i = 0; i < 10; ++i)
                    name[i] = static_cast<char>(data[i] & 0x7f);
                for (int i = 9; i >= 0 && name[i] == ' '; --i)
                    name[i] = 0;
                snprintf(text, size, "%s", name);
                return true;
            }
            if (isChordEngine(engine)) {
                // chord_bank.h set_chord: kNumChords steps, not symmetric, of harmonics * 1.02.
                snprintf(text, size, "%s", kChordNames[std::clamp(static_cast<int>(h * 1.02f * kNumChords), 0, kNumChords - 1)]);
                return true;
            }
        }
        if (id == kParamWanderSteps) {
            lab::mi::formatWanderSteps(lab::params::toPlain(kParams[kParamWanderSteps], value), text, size);
            return true;
        }
        // A patched jack takes over from the internal envelope (voice.cc): its Env knob does nothing.
        const auto patched = [this](int jack) { return std::lround(plain(static_cast<ParamID>(jackParam(jack, kJackSrc)))) != 0; };
        if ((id == kParamTimbreEnv && patched(kJackTimbre)) || (id == kParamMorphEnv && patched(kJackMorph))
            || (id == kParamPitchEnv && patched(kJackFm))) {
            snprintf(text, size, "patched");
            return true;
        }
        if ((id == kParamTimbreEnv || id == kParamMorphEnv) && mode == kModeDrone) {
            snprintf(text, size, "off");
            return true;
        }
        return false;
    }

    // Saves from before v1.4 (state version 1) on a chord engine: Harmonics moves to the middle of
    // the same-named chord in the 17-chord list (spec v1.4, "Chords", old saves).
    bool migrateState(uint32_t fromVersion, std::span<double> values) override
    {
        if (fromVersion < 2) {
            const int engine = static_cast<int>(std::lround(lab::params::toPlain(kParams[kParamEngine], values[kParamEngine])));
            if (isChordEngine(engine)) {
                const double h = lab::params::toPlain(kParams[kParamHarmonics], values[kParamHarmonics]);
                const int oldChord = std::clamp(static_cast<int>(static_cast<float>(h) * 1.02f * 11.f), 0, 10);
                const double newH = (kOldChordToNew[oldChord] + 0.5) / (1.02 * kNumChords);
                values[kParamHarmonics] = lab::params::toNormalized(kParams[kParamHarmonics], newH);
            }
        }
        return true;
    }

private:
    // ---- The engine, connected to NotePlugin ----
    void setRole(int32_t role, float value) override { engine_.setRole(static_cast<Role>(role), value); }
    void resetDsp() override
    {
        engine_.reset();
        adapter_.reset();
    }
    void startBlock(float bend, float modWheel, float channelPressure, const lab::mi::Transport &transport) override
    {
        engine_.setPitchBend(bend);
        engine_.setModWheel(modWheel);
        engine_.setChannelPressure(channelPressure);
        engine_.setTransport(transport);
    }
    void render(ProcessData &data, int32 offset, int32 frames) override
    {
        float *left = data.outputs[0].channelBuffers32[0] + offset;
        float *right = data.outputs[0].channelBuffers32[1] + offset;
        adapter_.pull(left, right, frames, [this](float *l, float *r) { engine_.render(l, r); });
    }
    void noteOn(int16_t pitch, int32_t noteId, float velocity) override { engine_.noteOn(pitch, noteId, velocity); }
    void noteOff(int16_t pitch, int32_t noteId) override { engine_.noteOff(pitch, noteId); }
    void polyPressure(int16_t pitch, int32_t noteId, float pressure) override { engine_.polyPressure(pitch, noteId, pressure); }

    Engine engine_;
    lab::mi::GeneratorAdapter<Engine::kBlock> adapter_;
};

} // namespace pvoice

LAB_VST3_FACTORY(pvoice::kInfo, pvoice::Plugin)
