// SPDX-License-Identifier: MIT
// Writes Plaits' parameter table as JSON (params/ParamExport.h; built by lab_add_param_export).

#include "PVoiceParams.h"

#include "engine/FormatNames.h"
#include "params/ParamExport.h"

int main(int argc, char **argv)
{
    return lab::params::exportMain(argc, argv, {&pvoice::kInfo}, lab::mi::kFormatNames);
}
