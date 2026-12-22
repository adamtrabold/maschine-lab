// SPDX-License-Identifier: MIT
//
// Shim, found before the upstream header of the same name on the include path. At the pinned commit
// (f4cfa76) upstream's Window::Start() no longer clears done_: the line was there twice, two commits
// (fbb53ba, 0e3756f) each removed one copy, and their merge (d1d8839) removed both. No window ever
// plays, so Stretch mode is silent. This wraps the untouched upstream class and puts that one
// assignment back. Every file that includes the header must see the shim.
#pragma once
#include "clouds/dsp/audio_buffer.h"
#include "clouds/resources.h"

#pragma push_macro("private")
#undef private
#define Window WindowUpstream
#define private protected
#include_next "clouds/dsp/window.h"
#pragma pop_macro("private")
#undef Window

namespace clouds {

class Window : public WindowUpstream
{
public:
    void Start(int32_t buffer_size, int32_t start, int32_t width, int32_t phase_increment)
    {
        WindowUpstream::Start(buffer_size, start, width, phase_increment);
        done_ = false;
    }
};

} // namespace clouds
