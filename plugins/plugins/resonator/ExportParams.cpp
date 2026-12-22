// SPDX-License-Identifier: MIT
// Writes the parameter tables of Frings and Frings FX as JSON (params/ParamExport.h; built by
// lab_add_param_export).

#include "ResonatorParams.h"

#include "engine/FormatNames.h"
#include "params/ParamExport.h"

int main(int argc, char **argv)
{
    return lab::params::exportMain(argc, argv, {&resonator::kInstrumentInfo, &resonator::kEffectInfo},
                                   lab::mi::kFormatNames);
}
