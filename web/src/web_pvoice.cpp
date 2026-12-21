// SPDX-License-Identifier: MIT
//
// P-Voice's engine for the web build: PVoiceEngine.cpp (read from plugins/plugins/pvoice/,
// unmodified) compiled in this translation unit, plus one function the plug-in doesn't need.
//
// webFlushDenormals: wasm has no flush-to-zero mode, and the plug-ins run with FTZ/DAZ set
// (lab::dsp::ScopedFlushDenormals). Plaits' modal resonator (engine "Modal") lets its excitation filter and 24
// mode SVF states decay into denormals after a note, and on x86 CPUs each denormal operation costs ~100x:
// one ringing Modal voice measured 11-15 % of a core instead of ~1 %. After every 12-sample DSP
// block the glue sets those states to zero when they are denormal, which is what FTZ would have
// stored. Only values below FLT_MIN (1.2e-38) change.
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <memory>
#define private public
#define protected public
#include "PVoiceEngine.cpp"
#undef private
#undef protected

namespace pvoice {

constexpr float kFlush = FLT_MIN;   // exactly what FTZ treats as zero

void webFlushDenormals(Engine &engine)
{
    for (int i = 0; i < kMaxVoices; ++i) {
        plaits::ModalVoice &mv = engine.voices_[i].voice.modal_engine_.voice_;
        for (float *x : {&mv.excitation_filter_.state_1_[0], &mv.excitation_filter_.state_2_[0]})
            if (std::fabs(*x) < kFlush) *x = 0.f;
        plaits::Resonator &r = mv.resonator_;
        for (auto &f : r.mode_filters_)
            for (int k = 0; k < plaits::kModeBatchSize; ++k) {
                if (std::fabs(f.state_1_[k]) < kFlush) f.state_1_[k] = 0.f;
                if (std::fabs(f.state_2_[k]) < kFlush) f.state_2_[k] = 0.f;
            }
    }
}

} // namespace pvoice
