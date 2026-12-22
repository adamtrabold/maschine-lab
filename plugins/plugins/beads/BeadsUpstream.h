// SPDX-License-Identifier: MIT
//
// Access to a few private members of the unmodified Beads classes, from our side.
//
// C++ lets an explicit template instantiation name a private member. `Reach` uses that to hand out a
// pointer to the member: standard C++, no change to upstream's files or to the class layout. The
// names are upstream's own and are pinned with its commit (LICENSES.md).
//
//     processor.*reach(TransitionOf())      the member delay_mode_transition_ of `processor`

#pragma once

#include "beads/dsp/processor.h"
#include <cstdio>
// Upstream's synth header prints to the console each time a grain is reused in a TEST build, and this is
// one (upstream/CMakeLists.txt). Not on the audio thread: as in upstream/beads_shim/quiet_test_build.h.
#pragma push_macro("printf")
#undef printf
#define printf(...) ((void) 0)
#include "beads/dsp/synth.h"
#pragma pop_macro("printf")
#include "beads/gain_control.h"

#include <cstdint>

namespace beads_upstream {

template <typename Tag, typename Tag::Type member>
struct Reach
{
    friend typename Tag::Type reach(Tag) { return member; }
};
#define BEADS_REACH(name, owner, type, member)                                                                         \
    struct name { using Type = type owner::*; friend Type reach(name); };                                           \
    template struct Reach<name, &owner::member>;

/// For a member whose type is private too: the type is deduced.
template <typename Tag, auto member>
struct ReachAny
{
    friend auto reach(Tag) { return member; }
};


// Processor's four recorders (processor.h).
using Digital = beads::GranularProcessor<beads::RESOLUTION_16_BIT, beads::kDelayBufferSizeBits / 32, 1>;
using Vintage = beads::GranularProcessor<beads::RESOLUTION_12_BIT, beads::kDelayBufferSizeBits / 24, 1>;
using CleanTape = beads::GranularProcessor<beads::RESOLUTION_12_BIT, beads::kDelayBufferSizeBits / 24, 2>;
using DirtyTape = beads::GranularProcessor<beads::RESOLUTION_8_BIT, beads::kDelayBufferSizeBits / 16, 1>;
using CloudPlayer = beads::GranularPlayer<beads::DelayGrain, 32>;
using CloudGrains = beads::DelayGrain[32];
using CloudOrder = beads::DelayGrain *[32];
using WavePlayer = beads::GranularPlayer<beads::WavetableGrain, 32>;
using WaveGrains = beads::WavetableGrain[32];
using WaveOrder = beads::WavetableGrain *[32];
using Slicers = stmlib::HysteresisQuantizer2[beads::DelayController::NUM_HEADS];
using Pair = float[2];
using PanGains = float[2][2];
using StageTimes = float[4];

BEADS_REACH(DigitalOf, beads::Processor, Digital, processor_digital_)
BEADS_REACH(VintageOf, beads::Processor, Vintage, processor_vintage_digital_)
BEADS_REACH(CleanTapeOf, beads::Processor, CleanTape, processor_clean_tape_)
BEADS_REACH(DirtyTapeOf, beads::Processor, DirtyTape, processor_dirty_tape_)
BEADS_REACH(TriggersOf, beads::Processor, beads::TriggerGenerator, trigger_generator_)
BEADS_REACH(DelayOf, beads::Processor, beads::DelayController, delay_controller_)
BEADS_REACH(TransitionOf, beads::Processor, float, delay_mode_transition_)
BEADS_REACH(ReverbOf, beads::Processor, beads::Reverb, reverb_)

BEADS_REACH(BeforeReverbOf, beads::Processor, beads::Limiter, pre_reverb_limiter_)
BEADS_REACH(OutputLimiterOf, beads::Processor, beads::Limiter, output_limiter_)
BEADS_REACH(PeakOf, beads::Limiter, float, peak_)
BEADS_REACH(SmoothPeakOf, beads::Limiter, float, peak_lp_)

BEADS_REACH(DigitalPlayerOf, Digital, beads::DelayGranularPlayer, granular_player_)
BEADS_REACH(VintagePlayerOf, Vintage, beads::DelayGranularPlayer, granular_player_)
BEADS_REACH(CleanTapePlayerOf, CleanTape, beads::DelayGranularPlayer, granular_player_)
BEADS_REACH(DirtyTapePlayerOf, DirtyTape, beads::DelayGranularPlayer, granular_player_)

BEADS_REACH(PulseCountOf, beads::TriggerGenerator, int, pulse_count_)
BEADS_REACH(ResetIntervalOf, beads::TriggerGenerator, int, divider_reset_interval_)

BEADS_REACH(ClockOf, beads::DelayController, beads::DelayClock, clock_)
BEADS_REACH(MaxDelayOf, beads::DelayController, int, max_delay_)
BEADS_REACH(DensityFilterOf, beads::DelayController, stmlib::HysteresisFilter, density_filter_)
BEADS_REACH(SliceFilterOf, beads::DelayController, stmlib::HysteresisFilter, slice_index_filter_)
BEADS_REACH(SlicersOf, beads::DelayController, Slicers, numerator_quantizer_)
BEADS_REACH(FilterValueOf, stmlib::HysteresisFilter, float, value_)
BEADS_REACH(StepOf, stmlib::HysteresisQuantizer2, int, quantized_value_)
BEADS_REACH(DelayFmOf, beads::DelayController, float, fm_)
BEADS_REACH(IntervalsOf, beads::DelayClock, Pair, interval_)
BEADS_REACH(RotationOf, beads::DelayClock, int, rotate_)
BEADS_REACH(ChangeDueOf, beads::DelayClock, bool, schedule_change_)
BEADS_REACH(AverageOf, beads::DelayClock, float, average_interval_)
BEADS_REACH(SinceTickOf, beads::DelayClock, int, next_interval_)
BEADS_REACH(LongestTickOf, beads::DelayClock, int, max_interval_)

BEADS_REACH(ManualGainOf, beads::GainControl, float, manual_gain_)

BEADS_REACH(CloudGrainsOf, CloudPlayer, CloudGrains, grain_)
BEADS_REACH(CloudOrderOf, CloudPlayer, CloudOrder, grain_priority_list_)
BEADS_REACH(CloudDelayOf, beads::DelayGrain, int32_t, delay_)
BEADS_REACH(CloudSpeedOf, beads::DelayGrain, int32_t, speed_)
BEADS_REACH(CloudGainsOf, beads::DelayGrain, PanGains, gain_)

BEADS_REACH(WaveGrainsOf, WavePlayer, WaveGrains, grain_)
BEADS_REACH(WaveOrderOf, WavePlayer, WaveOrder, grain_priority_list_)
BEADS_REACH(SinceGrainOf, WavePlayer, int, grain_interval_)

BEADS_REACH(TimeLeftOf, beads::Grain, int, remaining_samples_)
BEADS_REACH(FadeOf, beads::Grain, beads::GrainEnvelope, envelope_)
BEADS_REACH(StealOf, beads::Grain, beads::VoiceStealingEnvelope, voice_stealing_envelope_)
BEADS_REACH(StealValueOf, beads::VoiceStealingEnvelope, float, value_)
BEADS_REACH(StealStepOf, beads::VoiceStealingEnvelope, float, decrement_)
BEADS_REACH(FadePhaseOf, beads::GrainEnvelope, float, phase_)
BEADS_REACH(FadeStepsOf, beads::GrainEnvelope, StageTimes, phase_increment_)
BEADS_REACH(FadeSmoothOf, beads::GrainEnvelope, float, smoothness_)

struct FadeStageOf { friend auto reach(FadeStageOf); };
template struct ReachAny<FadeStageOf, &beads::GrainEnvelope::stage_>;

BEADS_REACH(WavePhaseOf, beads::WavetableGrain, float, phase_)
BEADS_REACH(WaveFrequencyOf, beads::WavetableGrain, float, frequency_)
BEADS_REACH(WaveLevelOf, beads::WavetableGrain, float, envelope_sample_)
BEADS_REACH(WaveScaleUpOf, beads::WavetableGrain, float, scale_up_)
BEADS_REACH(WaveScaleDownOf, beads::WavetableGrain, float, scale_down_)
BEADS_REACH(WaveLeftOf, beads::WavetableGrain, float, gain_l_)
BEADS_REACH(WaveRightOf, beads::WavetableGrain, float, gain_r_)
BEADS_REACH(WaveIndexOf, beads::WavetableGrain, int, wave_integral_)
BEADS_REACH(WaveBetweenOf, beads::WavetableGrain, float, wave_fractional_)
BEADS_REACH(WaveTableOf, beads::WavetableGrain, const int16_t *, wave_start_)
BEADS_REACH(WaveSlopeOf, beads::WavetableGrain, beads::Differentiator, differentiator_)
BEADS_REACH(SlopePreviousOf, beads::Differentiator, float, previous_)
BEADS_REACH(SlopeLp1Of, beads::Differentiator, float, lp_)
BEADS_REACH(SlopeLp2Of, beads::Differentiator, float, lp_2_)
BEADS_REACH(SlopeCutoffOf, beads::Differentiator, float, cutoff_)
BEADS_REACH(SlopeScaleOf, beads::Differentiator, float, scale_)

} // namespace beads_upstream
