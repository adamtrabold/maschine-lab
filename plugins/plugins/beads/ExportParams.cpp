// SPDX-License-Identifier: MIT
// Writes the parameter tables of Beads and Beads FX as JSON (params/ParamExport.h; built by
// lab_add_param_export).

#include "BeadsParams.h"

#include "params/ParamExport.h"

int main(int argc, char **argv)
{
    return lab::params::exportMain(argc, argv, {&beads_plugin::kInstrumentInfo, &beads_plugin::kEffectInfo},
                                   beads_plugin::kFormatNames);
}
