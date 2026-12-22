// SPDX-License-Identifier: MIT
// Writes the parameter tables of Clowns and Clowns FX as JSON (params/ParamExport.h; built by
// lab_add_param_export).

#include "ClownsParams.h"

#include "engine/FormatNames.h"
#include "params/ParamExport.h"

int main(int argc, char **argv)
{
    static constexpr lab::params::FormatName kFormats[] = {
        lab::mi::kFormatNames[0], lab::mi::kFormatNames[1], lab::mi::kFormatNames[2], {clowns::formatPitchKnob, "clouds-pitch"}};
    static_assert(std::size(kFormats) == std::size(lab::mi::kFormatNames) + 1);
    return lab::params::exportMain(argc, argv, {&clowns::kInstrumentInfo, &clowns::kEffectInfo}, kFormats);
}
