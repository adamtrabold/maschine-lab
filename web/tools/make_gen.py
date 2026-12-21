#!/usr/bin/env python3
# Makes web/gen/ResonatorEngine.{h,cpp} from the plug-in's ResonatorEngine source, with the web build's
# only changes, and writes gen/ResonatorEngine.diff so the difference is exact and reviewable:
#   1. read-only accessors for the page's diagrams (strum count, the voice each strum went to,
#      MIDI-seen state),
#   2. a denormal guard (wasm has no flush-to-zero; the plug-ins run with FTZ/DAZ): ±1e-20 at
#      Nyquist added to the resonator input, -400 dB re full scale.
#   python3 -I web/tools/make_gen.py <folder with ResonatorEngine.{h,cpp}> <output folder>
# (web/build.sh calls it with the folder named in web/sources.sh.)
import difflib, pathlib, sys
if len(sys.argv) != 3:
    sys.exit('usage: make_gen.py <ResonatorEngine source folder> <output folder>')
src = pathlib.Path(sys.argv[1])
gen = pathlib.Path(sys.argv[2]); gen.mkdir(exist_ok=True)
label = src.as_posix().rstrip('/')   # shown in the diff's headers
h = (src / 'ResonatorEngine.h').read_text()
c = (src / 'ResonatorEngine.cpp').read_text()
H, C = h, c

def sub(text, old, new, what):
    if text.count(old) != 1:
        sys.exit(f'make_gen: anchor for {what} not found exactly once (plug-in source changed?)')
    return text.replace(old, new)

if 'kRoleClip' not in H:
    sys.exit('make_gen: this source has no kRoleClip (spec v1.2); expected the plug-in version with Clip')
H = sub(H, "    void process(const float *inLeft, const float *inRight, float *outLeft, float *outRight);\n",
           "    void process(const float *inLeft, const float *inRight, float *outLeft, float *outRight);\n\n"
           "    // WEB: read-only, for the page's diagrams.\n"
           "    int webPolyphony() const;\n    unsigned webStrums() const { return webStrums_; }\n"
           "    int webStrumVoice(unsigned n) const { return webStrumVoice_[n % 16]; }\n"
           "    bool webMidiHeld() const { return heldNotes_ > 0; }   // spec v1.5: MIDI pitch only while held\n", 'accessors')
H = sub(H, "    lab::mi::WanderStream wanderPosition_, wanderBrightness_;\n",
           "    lab::mi::WanderStream wanderPosition_, wanderBrightness_;\n"
           "    unsigned webStrums_ = 0;       // WEB\n    int webStrumVoice_[16] = {};   // WEB\n", 'counter')
# Upstream Part/StringSynthPart keep the active voice private: this copy reads it.
C = sub(C, '#include "ResonatorEngine.h"\n',
           '#include <algorithm>\n#include <cmath>\n#include <cstring>\n#include <memory>\n#include <new>\n'
           '#define private public   // WEB: read rings::Part::active_voice_ (access only, no layout change)\n'
           '#include "ResonatorEngine.h"\n', 'include')
C = sub(C, "    float out[kBlock], aux[kBlock];\n    int pos = 0;\n",
           "    for (int s = 0; s < kBlock; ++s)   // WEB: denormal guard (no FTZ in wasm), -400 dB\n"
           "        p.in[s] += (s & 1) ? -1e-20f : 1e-20f;\n\n"
           "    float out[kBlock], aux[kBlock];\n    int pos = 0;\n", 'denormal')
C = sub(C, "        pos += size;\n    }\n",
           "        pos += size;\n"
           "        if (strum)   // WEB: which voice this strum went to\n"
           "            webStrumVoice_[webStrums_++ % 16] = p.easterEgg ? p.synth.active_group_ : p.part.active_voice_;\n"
           "    }\n", 'strum log')
C += ("\n// WEB: read-only accessor for the page.\n"
      "int resonator::Engine::webPolyphony() const { return p_->polyphony; }\n")
(gen / 'ResonatorEngine.h').write_text(H)
(gen / 'ResonatorEngine.cpp').write_text(C)
d = list(difflib.unified_diff(h.splitlines(True), H.splitlines(True), label + '/ResonatorEngine.h', 'gen/ResonatorEngine.h'))
d += list(difflib.unified_diff(c.splitlines(True), C.splitlines(True), label + '/ResonatorEngine.cpp', 'gen/ResonatorEngine.cpp'))
(gen / 'ResonatorEngine.diff').write_text(''.join(d))
print('make_gen: ok')
