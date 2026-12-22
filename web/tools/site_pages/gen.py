#!/usr/bin/env python3
# Generates site/architecture.html and site/principles.html from the code (see README.md here).
#
#   python3 web/tools/site_pages/gen.py            (from anywhere; writes both pages)
#
# Every file:line on the pages is looked up at generation time (ev.R): a missing anchor stops the
# run. The code map's arrows come from a scan of every #include (incmap.py) and must match what is
# drawn. DESCRIBES is the commit whose code the pages describe: the run stops if the code in
# plugins/, web/ (apart from this folder and .md files) or the playable page changed since then, so
# the label can't go stale.
import sys, pathlib, subprocess, hashlib
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from ev import R, RR, MISSING, ROOT
from svg import chain, legend, Svg, WARN, E, draw, arrow_between
import incmap
from css import page_css

DESCRIBES = '342e280'   # update together with the pages when the code they describe changes
CODE_PATHS = ['plugins', 'web', 'site/index.html', 'site/engine-worklet.js', 'site/clowns.js', 'site/param-tables.js', 'site/mi.wasm',
              ':(exclude)web/tools/site_pages', ':(exclude,glob)**/*.md']   # notes and docs don't count as code

def check_describes():
    git = ['git', '-C', str(ROOT)]
    if subprocess.run(git + ['cat-file', '-e', DESCRIBES + '^{commit}'], capture_output=True).returncode:
        sys.exit(f'gen.py: commit {DESCRIBES} is not in this clone (a shallow clone?): fetch it, or update DESCRIBES')
    changed = subprocess.run(git + ['diff', '--name-only', DESCRIBES, '--'] + CODE_PATHS, capture_output=True, text=True).stdout.split()
    if changed:
        sys.exit('gen.py: the code changed since ' + DESCRIBES + ' (' + ', '.join(changed[:5]) +
                 '): review both pages against it, then set DESCRIBES to the new commit')

check_describes()
COMMIT = DESCRIBES
WASM = hashlib.sha256((ROOT / 'site' / 'mi.wasm').read_bytes()).hexdigest()
PV = 'plugins/plugins/pvoice/'
RS = 'plugins/plugins/resonator/'
CL = 'plugins/plugins/clowns/'
EW = 'site/engine-worklet.js'
EN = 'plugins/core/engine/'
VS = 'plugins/core/vst/'
PA = 'plugins/core/params/'
WB = 'web/'
GH = 'https://github.com/adamtrabold/maschine-lab/blob/main/'
BL = 'docs/BACKLOG.md'
MODLINE = 'get a dated "Modified" line'
CH9 = "A chord's notes start 9 samples"
LOOP = "if (this.source === 'loop') this.drums.render"
ADDMOD = "addModule('param-tables.js')"
EXPDEF = "export the engines' role defaults"
TXT = "texts the tables don't carry"
NISDK = "build once with NI's SDK"

def C(s):
    return f'<code>{E(s)}</code>'

def gaps(items):
    return '<ul class="gaps">' + ''.join(f'<li>{i}</li>' for i in items) + '</ul>'

def ev(items):
    lis = ''.join(f'<li>{E(a)} <code>{E(b)}</code></li>' for a, b in items)
    return f'<details class="ev"><summary>Evidence ({len(items)})</summary><ul class="gaps">{lis}</ul></details>'

# =============================== 1. FLOWS ===============================
noteplugin_box = lambda: dict(
    a='process()', t=['NotePlugin::process · core/vst'], s=['the same loop for every plug-in:', 'knobs → setRole, then split at events'],
    ref=f"{R(VS+'NotePlugin.cpp','tresult PLUGIN_API NotePlugin::process')} · {R(VS+'NotePlugin.cpp','    pushRoles();',3)} · {R(VS+'NotePlugin.cpp','render(data, position, until - position)')}",
    c=[dict(k='ni', t=['ParamEffect · State'], s=['table rows → VST3 params, saved state'],
            ref=f"{R(VS+'ParamEffect.cpp','ParamEffect::initialize')} · {R(VS+'ParamEffect.cpp','void ParamEffect::applyParameterChanges')}"),
       dict(t=['NoteEffect'], s=['bend, CC1, pressure as hidden params'],
            ref=f"{R(VS+'NoteEffect.h','getMidiControllerAssignment')} · {R(VS+'NoteEffect.h','void extraParameterChanged')}")])

plaits_flow = [
    dict(k='ext', t=['Host (Maschine+)'], s=['MIDI notes, knob moves, transport,', 'audio blocks at 44.1 kHz, any size']),
    noteplugin_box(),
    dict(a='hooks', t=['PVoicePlugin.cpp · Plates’ own'], s=['setRole, startBlock, render, notes:', 'one line each, into the engine'],
         ref=f"{R(PV+'PVoicePlugin.cpp','void setRole(int32_t role, float value) override')} · {R(PV+'PVoicePlugin.cpp','void startBlock(')} · {R(PV+'PVoicePlugin.cpp','void render(ProcessData &data')}"),
    dict(a='pull(frames)', t=['GeneratorAdapter · engine/RateAdapter.h'], s=['asks the engine for 12-sample', 'blocks at a fixed 48 kHz'],
         ref=f"{R(PV+'PVoicePlugin.cpp','adapter_.pull(left, right, frames')} · {R(EN+'RateAdapter.h','class GeneratorAdapter')}"),
    dict(a='render() per 12 samples', t=['Engine shim · PVoiceEngine.cpp'], s=['feeds each voice the module’s CVs'],
         ref=R(PV+'PVoiceEngine.cpp', 'void Engine::render'),
         c=[dict(t=['engine/Controls.h'], s=['knob smoothing, jack knobs, Patch cables'],
                 ref=f"{R(PV+'PVoiceEngine.cpp','lab::mi::smoothRoles(')} · {R(PV+'PVoiceEngine.cpp','lab::mi::readJack(')} · {R(PV+'PVoiceEngine.cpp','lab::mi::jackUse(')}"),
            dict(t=['engine/VoiceAllocator.h'], s=['note → voice: steal, mono, legato'],
                 ref=R(PV+'PVoiceEngine.cpp', 'applyAction(allocator_.noteOn')),
            dict(t=['engine/Modulation.h · Wander.h'], s=['ADSR, LFO, Note, Random Mod → 6 inputs'],
                 ref=f"{R(PV+'PVoiceEngine.cpp','lab::mi::SourceValues sources;')} · {R(PV+'PVoiceEngine.cpp','v.wanderTimbre.process')}")]),
    dict(k='up', a='Patch + Modulations', t=['plaits::Voice::Render'], s=['×8 voices · Mutable’s code, as is'],
         ref=R(PV+'PVoiceEngine.cpp', 'v.voice.Render')),
    dict(a='16-bit frames', t=['Output stage (in the shim)'], s=['un-invert, Drone fade, ×1/8 per voice;', 'one output: L = R, else OutputPair'],
         ref=f"{R(PV+'PVoiceEngine.cpp','outAux) * static_cast')} · {R(PV+'PVoiceEngine.cpp','x *= v.vca')} · {R(PV+'PVoiceEngine.cpp','left[s] += x * kVoiceGain')} · {R(PV+'PVoiceEngine.cpp','std::copy(left, left + kBlock, right)')} · {R(PV+'PVoiceEngine.cpp','outputPair_.process(sumOut')}"),
    dict(k='up', a='48 kHz', t=['SpeexDSP resampler'], s=['48 kHz → host rate (bypassed at 48)'],
         ref=f"{R(EN+'RateAdapter.h','bypass_ = std::fabs(hostRate - kDspRate)')} · {R(EN+'RateAdapter.h','speex_resampler_process_float')}"),
    dict(k='ext', a='stereo out', t=['Host'], s=[]),
]

rings_flow = [
    dict(k='ext', t=['Host'], s=['MIDI, knobs, transport; FX: audio in']),
    noteplugin_box(),
    dict(a='hooks', t=['ResonatorPlugin.cpp · one file, 2 builds'], s=['RESONATOR_EFFECT 0 = Frings, 1 = Frings FX', 'Frings’ own: adapters, FX input and Dry/Wet'],
         ref=f"{R(RS+'ResonatorPlugin.cpp','#if RESONATOR_EFFECT')} · {R(RS+'ResonatorPlugin.cpp','void render(ProcessData &data')}"),
    dict(split=[
        ('Frings', [dict(t=['GeneratorAdapter'], s=['pulls 24-sample', 'blocks'], ref=R(RS+'ResonatorPlugin.cpp', 'instrumentAdapter_.pull')),
                   dict(t=['IN: silent'], s=['+ Strike click (Vel', 'Target Strike; not', 'on Peace models)'],
                        ref=f"{R(RS+'ResonatorEngine.cpp','std::fill(p.in, p.in + kBlock, 0.f)')} · {R(RS+'ResonatorEngine.cpp','note.velocity * kStrikeGain')}")]),
        ('Frings FX · input path', [
            dict(t=['NaN → 0'], s=['copyFiniteOrZero', '(DryWetMix.h), ≤ 4096'],
                 ref=f"{R(RS+'ResonatorPlugin.cpp','lab::mi::copyFiniteOrZero(inL + at')} · {R(EN+'DryWetMix.h','inline void copyFiniteOrZero')} · {R(RS+'ResonatorPlugin.cpp','kMaxScratch = ')}"),
            dict(t=['ProcessorAdapter'], s=['Speex up to 48 kHz,', 'FIFO of 24 samples'],
                 ref=f"{R(RS+'ResonatorPlugin.cpp','effectAdapter_.process')} · {R(EN+'RateAdapter.h','class ProcessorAdapter')}"),
            dict(t=['Input (in the shim)'], s=['L+R / 2 × Input Gain,', 'clip ±1, noise gate', 'Follower: level'],
                 ref=f"{R(RS+'ResonatorEngine.cpp','std::clamp(0.5f * (inLeft')} · {R(RS+'ResonatorEngine.cpp','inLevel_ <= kNoise')} · {R(RS+'ResonatorEngine.cpp','follower_.process')}")]),
    ]),
    dict(a='process() per 24 samples', t=['Engine shim · ResonatorEngine.cpp'], s=['one Rings: its own polyphony, no allocator', 'notes queue up, strums 9 samples apart'],
         ref=f"{R(RS+'ResonatorEngine.cpp','void Engine::process')} · {R(RS+'ResonatorEngine.cpp',CH9)}",
         c=[dict(k='up', t=['1 · rings::Strummer'], s=['FX Onset: the module’s detector'], ref=R(RS+'ResonatorEngine.cpp', 'p.strummer.Process(p.in')),
            dict(t=['2 · Controls.h · Modulation.h · Wander.h'], s=['5 jacks, one ADSR, Random Mod'],
                 ref=f"{R(RS+'ResonatorEngine.cpp','lab::mi::smoothRoles(')} · {R(RS+'ResonatorEngine.cpp','jackLfos_[j].process')} · {R(RS+'ResonatorEngine.cpp','wanderPosition_.process')}"),
            dict(k='up', t=['3 · rings::Part / StringSynthPart'], s=['the 6 models / the 6 Peace models'],
                 ref=f"{R(RS+'ResonatorEngine.cpp','p.part.Process')} · {R(RS+'ResonatorEngine.cpp','p.synth.Process')}")]),
    dict(a='ODD, EVEN', t=['NaN guard → Clip → DC → outputs'], s=['non-finite block: silence + reset; Clip ±1,', '10 Hz high-pass; then OutputPair'],
         ref=f"{R(RS+'ResonatorEngine.cpp','if (!finite)')} · {R(RS+'ResonatorEngine.cpp','const bool clip')} · {R(RS+'ResonatorEngine.cpp','dcY_[0] = l')} · {R(RS+'ResonatorEngine.cpp','outputPair_.process(odd, even')}"),
    dict(split=[
        ('Frings', [dict(k='up', t=['Speex 48 kHz →', 'host rate'], s=[], ref=R(EN+'RateAdapter.h', 'class GeneratorAdapter'))]),
        ('Frings FX', [dict(k='up', t=['Speex → host rate'], s=['latency reported'],
                           ref=f"{R(EN+'RateAdapter.h','down_.process(outL_.data()')} · {R(RS+'ResonatorPlugin.cpp','getLatencySamples')}"),
                      dict(t=['DryWetMix (core/engine)'], s=['wet + dry delayed', 'by the latency'],
                           ref=f"{R(RS+'ResonatorPlugin.cpp','mix_.process(')} · {R(EN+'DryWetMix.h','class DryWetMix')}")]),
    ]),
    dict(k='ext', a='stereo out', t=['Host'], s=[]),
]

BD = 'plugins/plugins/beads/'
beans_flow = [
    dict(k='ext', t=['Host'], s=['MIDI, knobs, transport; FX: audio in']),
    noteplugin_box(),
    dict(a='hooks', t=['BeadsPlugin.cpp · one file, 2 builds'], s=['BEADS_EFFECT 0 = Beans, 1 = Beans FX', 'a loaded state arrives as a new engine'],
         ref=f"{R(BD+'BeadsPlugin.cpp','#ifndef BEADS_EFFECT')} · {R(BD+'BeadsPlugin.cpp','void takeLoaded()')}"),
    dict(split=[
        ('Beans', [dict(t=['GeneratorAdapter'], s=['pulls 12-sample', 'blocks at 48 kHz'], ref=R(BD+'BeadsPlugin.cpp', 'instrumentAdapter_.pull'))]),
        ('Beans FX', [dict(t=['MultiRateAdapter'], s=['24, 32 or 48 kHz by', 'Quality, one latency'],
                           ref=f"{R(BD+'BeadsPlugin.cpp','effectAdapter_.process(')} · {R(EN+'MultiRateAdapter.h','class MultiRateAdapter')}")]),
    ]),
    dict(a='process(), 4,000 a second', t=['Engine shim · BeadsEngine.cpp'], s=['what the module’s pots, jacks, SEED and', 'FREEZE would read; notes on their sample'],
         ref=f"{R(BD+'BeadsEngine.cpp','void Engine::process(')} · {R(BD+'BeadsEngine.cpp','void Engine::readGates(')} · {R(BD+'BeadsEngine.cpp','void Engine::readControls()')}",
         c=[dict(t=['GateClock.h · DelayGuard.h'], s=['Seed and Freeze clocks; crash guards'],
                 ref=f"{R(BD+'GateClock.h','class GateClock')} · {R(BD+'DelayGuard.h','class DelayGuard')}")]),
    dict(split=[
        ('Beans', [dict(k='up', t=['beads: Synth’s parts'], s=['steady tone × ADSR,', '32 grains, reverb'], ref=R(BD+'BeadsCore.cpp', 'void SynthCore::process('))]),
        ('Beans FX', [dict(k='up', t=['beads::Processor'], s=['the recording, 32', 'grains or the delay'], ref=R(BD+'BeadsCore.cpp', 'void FxCore::process('))]),
    ]),
    dict(t=['Back through the adapter'], s=['to the host’s rate, clip ±1; Beans FX', 'fades around a change of Quality'],
         ref=f"{R(BD+'BeadsPlugin.cpp','static void clipTo(')} · {R(BD+'BeadsPlugin.cpp','void renderPiece(')}"),
    dict(k='ext', a='stereo out', t=['Host'], s=['project state: knobs, then what', 'Freeze holds (StateSection)']),
]

clowns_flow = [
    dict(k='ext', t=['Host'], s=['MIDI, knobs, transport; FX: audio in']),
    noteplugin_box(),
    dict(a='hooks', t=['ClownsPlugin.cpp · one file, 2 builds'], s=['CLOWNS_EFFECT 0 = Clowns, 1 = Clowns FX', 'its own: adapters, a held recording in the save'],
         ref=f"{R(CL+'ClownsPlugin.cpp','constexpr bool kEffect = CLOWNS_EFFECT != 0;')} · {R(CL+'ClownsPlugin.cpp','void render(ProcessData &data')} · {R(CL+'ClownsPlugin.cpp','tresult PLUGIN_API getState')}"),
    dict(split=[
        ('Clowns', [dict(t=['GeneratorAdapter'], s=['pulls 32-sample', 'blocks at 32 kHz'], ref=R(CL+'ClownsPlugin.cpp', 'instrumentAdapter_.pull')),
                    dict(t=['IN: input noise'], s=['-84 dBFS, always on;', 'nothing else comes in'], ref=R(CL+'ClownsConfig.h', 'constexpr float kInputNoisePeak'))]),
        ('Clowns FX · input path', [
            dict(t=['NaN → 0 · Processor-', 'Adapter'], s=['Speex to 32 kHz,', 'blocks of 32'],
                 ref=f"{R(CL+'ClownsPlugin.cpp','lab::mi::copyFiniteOrZero(inL + offset')} · {R(CL+'ClownsPlugin.cpp','effectAdapter_.process(')}"),
            dict(t=['Input (in the shim)'], s=['× In Gain + the noise,', '16 bits · Follower'],
                 ref=f"{R(CL+'ClownsEngine.cpp','x = x * gain + kInputNoisePeak')} · {R(CL+'ClownsEngine.cpp','follower_.process(mono, kBlock)')}")]),
    ]),
    dict(a='process() per 32 samples', t=['Engine shim · ClownsEngine.cpp'], s=['the panel, jacks and buttons, as cv_scaler.cc', 'and ui.cc; a note is Trig and V/Oct'],
         ref=f"{R(CL+'ClownsEngine.cpp','void Engine::process')} · {R(CL+'ClownsEngine.cpp','void Engine::noteOn')}",
         c=[dict(t=['Modulation.h · Controls.h'], s=['8 jacks, one ADSR, LFOs'],
                 ref=f"{R(CL+'ClownsEngine.h','lab::mi::Adsr adsr_;')} · {R(CL+'ClownsEngine.h','lab::mi::LfoVoice lfos_[kNumJacks];')}"),
            dict(t=['Mode, Quality: 5 ms fades'], s=['out before the change, in after it'],
                 ref=f"{R(CL+'ClownsConfig.h','constexpr int kChangeFadeBlocks')} · {R(CL+'ClownsEngine.cpp','bool Engine::applyChanges()')}"),
            dict(t=['ClownsRecording.h'], s=['held sound ↔ the saved project, no locks'],
                 ref=f"{R(CL+'ClownsEngine.h','RecordingSlot saved_;')} · {R(CL+'ClownsEngine.cpp','void Engine::keepRecording()')}")]),
    dict(a='ClownsFirmware.h', t=['ClownsFirmware.cpp, built twice'], s=['one runs at a time: by Mode, or Resonestor in Clowns;', 'spreads Spectral’s work over blocks'],
         ref=f"{R(CL+'ClownsEngine.h','Firmware &firmware()')} · {R(CL+'CMakeLists.txt','foreach(firmware clouds parasites)')}"),
    dict(split=[
        ('Modes 1–4', [dict(k='up', t=['Mutable’s Clouds'], s=['Granular, Stretch,', 'Loop, Spectral'], ref=R(CL+'ClownsFirmware.cpp', 'std::unique_ptr<Firmware> makeClouds()'))]),
        ('Modes 5–6', [dict(k='up', t=['Parasites’ Clouds'], s=['Oliverb, Resonestor'], ref=R(CL+'ClownsFirmware.cpp', 'std::unique_ptr<Firmware> makeParasites()'))]),
    ]),
    dict(k='up', a='32 kHz', t=['SpeexDSP resampler'], s=['32 kHz → host rate; no separate dry path:', 'Dry/Wet is the module’s'],
         ref=f"{R(EN+'RateAdapter.h','class GeneratorAdapter')} · {R(EN+'RateAdapter.h','class ProcessorAdapter')}"),
    dict(k='ext', a='stereo out', t=['Host'], s=[]),
]

web_flow = [
    dict(t=['index.html · the page'], s=['knob names, ranges, defaults, lists,', 'pages, roles: from param-tables.js', '+ clowns.js: Clowns’ own part of the page'],
         ref=f"{R('site/index.html','<script src=\"param-tables.js\"></script>')} · {R('site/index.html','const TABLE={P:LAB_PARAM_TABLES.plates')} · {R('site/index.html','function rolesOf(pl)')} · {R('site/index.html','<script src=\"clowns.js\"></script>')}"),
    dict(a='postMessage', t=['engine-worklet.js · AudioWorklet'], s=['start values from the tables + NO_KNOB;', 'sets every role each block; FX input:', 'loop, Plates, mic or samples'],
         ref=f"{R('site/engine-worklet.js','const TABLES = ')} · {R('site/engine-worklet.js','const NO_KNOB = {')} · {R('site/engine-worklet.js','for (let i = 0; i < r.length; i++) x.pv_set(h, i, r[i]);')} · {R('site/engine-worklet.js',LOOP)}"),
    dict(a='C calls', t=['web_glue.cpp, web_clowns.cpp · the C ABI'], s=['use core/engine’s RateAdapter and', 'DryWetMix, as the plug-ins do'],
         ref=f"{R(WB+'src/web_glue.cpp','#include \"engine/DryWetMix.h\"')} · {R(WB+'src/web_glue.cpp','lab::mi::DryWetMix mix;')} · {R(WB+'src/web_glue.cpp','lab::mi::copyFiniteOrZero(h->inL')}"),
    dict(t=['Engine shims, read from plugins/'], s=['Plates: PVoiceEngine.cpp #included,', '+ denormal flush · Frings: generated copy', 'gen/ResonatorEngine.* (+ accessors, guard)', '· Clowns: the plug-in’s files, as they are'],
         ref=f"{R(WB+'src/web_pvoice.cpp','#include \"PVoiceEngine.cpp\"')} · {R(WB+'sources.sh','ENGINE_INCLUDE_DIRS=')} · {R(WB+'build.sh','make_gen.py\" \"$RESONATOR_ENGINE_DIR\"')}"),
    dict(t=['web_beads.cpp · Beans'], s=['the steps of BeadsPlugin.cpp’s render,', 'and bd_picture(): the grains, for the page'],
         ref=f"{R(WB+'src/web_beads.cpp','void renderFx(')} · {R(WB+'src/web_beads.cpp','EXPORT(bd_picture) ')} · {R('site/index.html','function drawGrains()')}"),
    dict(k='up', t=['Same upstream DSP → site/mi.wasm'], s=['plaits, rings, beads, clouds, parasites,', 'marbles, stmlib, Speex'], ref=f"{R(WB+'sources.sh','MI_SOURCES=')} · {R(WB+'build.sh','for fw in clouds parasites; do')}"),
    dict(a='back in the worklet', t=['PageLevel · Clowns and Clowns FX only'], s=['holds drones down and fades a returning', 'sound in; the plug-ins don’t do this'], ref=R(EW, 'class PageLevel {')),
]

table_flow = [
    dict(t=['*Params.h · the table'], s=['own rows + shared rows (SharedRows.h),', 'joined with concat; row index = ID'],
         ref=f"{R(PV+'PVoiceParams.h','inline const auto kParams = lab::params::concat(')} · {R(PV+'PVoiceParams.h','rows::randomMod(')} · {R(PA+'ParamTable.h','constexpr std::array<ParamSpec, (N + ...)> concat(')}"),
    dict(a='', t=['PluginInfo'], s=['name, class ID, state magic/version,', 'table, knob order: plain data'],
         ref=f"{R(PA+'PluginInfo.h','struct PluginInfo')} · {R(PV+'PVoiceParams.h','inline const lab::params::PluginInfo kInfo = {')}"),
    dict(split=[
        ('VST3 (the device)', [
            dict(t=['NotePlugin, ParamEffect'], s=['VST3 parameters,', 'display texts, state'],
                 ref=f"{R(VS+'NotePlugin.cpp','NoteEffect(info.params, info.stateMagic, info.stateVersion)')} · {R(VS+'NotePlugin.cpp','setDisplayOrder(info.displayOrder)')}"),
            dict(na=True, t=['LAB_VST3_FACTORY'], s=['also reads it: class ID,', 'name, category'], ref=R(VS+'Factory.h', '#define LAB_VST3_FACTORY(info, PluginClass)'))]),
        ('JSON (the page, the tests)', [
            dict(t=['ExportParams.cpp'], s=['→ out/<preset>/', 'params/<slug>.json'],
                 ref=f"{R(PV+'ExportParams.cpp','exportMain(')} · {R('plugins/cmake/AddPlugin.cmake','COMMAND ${name}_params ${CMAKE_BINARY_DIR}/params')}"),
            dict(t=['tests/param_tables/'], s=['committed copies;', 'ctest compares'], ref=R('plugins/cmake/AddPlugin.cmake', 'add_test(NAME ${name}_param_tables')),
            dict(t=['make_param_tables.py'], s=['run by web/build.sh'], ref=R(WB+'build.sh', 'python3 -I "$WEB/tools/make_param_tables.py"')),
            dict(t=['site/param-tables.js'], s=['page, worklet and', 'Node harnesses'],
                 ref=f"{R(WB+'tools/make_param_tables.py','OUT = ')} · {R('site/engine-worklet.js','const TABLES = ')}")]),
    ]),
]

# =============================== 2. CODE MAP ===============================
def codemap():
    w = 740
    s = Svg(w, 'cm')
    LX, LW, RX, RW = 44, 276, 410, 280
    G = {}
    def grp(key, x, y, wd, tag, lines, kind='own', tip=''):
        h = 10 + 13 + 17 * len(lines) + 6
        s.box(x, y, wd, h, kind, tip)
        s.text(x + 10, y + 19, tag.upper(), size=10.5, weight=500)
        for i, (ln, k2) in enumerate(lines):
            s.fit(ln, 13, wd - 20, 600)
            s.text(x + 10, y + 23 + 17 * i + 13, ln, size=13, weight=400 if k2 == 'note' else 600,
                   fill='var(--ink2)' if k2 == 'note' else 'var(--ink)')
        G[key] = (x, y, wd, h)
        return h
    files = lambda g: ' · '.join(incmap.GROUP_FILES[g])
    yA = 10
    hA = grp('PLUG', LX, yA, LW, 'Plug-in classes', [('PVoicePlugin.cpp', 1), ('ResonatorPlugin.cpp', 1), ('BeadsPlugin.cpp · ClownsPlugin.cpp', 1), ('the hooks NotePlugin calls', 'note')], tip=files('PLUG'))
    grp('WEB', RX, yA, RW, 'Web glue (wasm)', [('web_glue.cpp · web_pvoice.cpp', 1), ('web_beads.cpp · web_clowns.cpp', 1)], tip=files('WEB'))
    yB = yA + hA + 34
    hB = grp('TAB', LX, yB, LW, 'Tables + PluginInfo', [('PVoiceParams.h', 1), ('ResonatorParams.h', 1), ('BeadsParams.h · ClownsParams.h', 1), ('ExportParams.cpp ×4', 1)], tip=files('TAB'))
    hS = grp('SHIM', RX, yB, RW, 'Engine shims', [('PVoiceEngine.h / .cpp', 1), ('ResonatorEngine.h / .cpp', 1), ('BeadsEngine · BeadsCore · guards', 1), ('ClownsEngine · ClownsFirmware', 1), ('web: gen/ResonatorEngine.*', 1)], tip=files('SHIM'))
    yC = yB + max(hB, hS) + 34
    hV = grp('VST', LX, yC, LW, 'core/vst · VST3 side', [('NotePlugin · NoteEffect', 1), ('Factory · DsoFinalize', 1), ('ParamEffect · State (NI)', 1), ('StateSection', 1)], tip=files('VST'))
    hC = grp('CFG', RX, yC, RW, 'Build choices', [('PVoiceConfig.h', 1), ('ResonatorConfig.h', 1), ('BeadsConfig.h · ClownsConfig.h', 1)], tip=files('CFG'))
    yD = yC + max(hV, hC) + 34
    half = (LW - 10) / 2
    hD = grp('DSP', LX, yD, half, 'core/dsp (NI)', [('Denormals.h', 1)], kind='ni', tip=files('DSP'))
    hP = grp('PAR', LX + half + 10, yD, half, 'core/params', [('ParamTable', 1), ('PluginInfo', 1), ('ParamExport', 1), ('FormatName', 1)], tip=files('PAR'))
    yE_eng = yC + hC + 34
    hE = grp('ENG', RX, yE_eng, RW, 'core/engine · no VST3', [('Controls · Modulation · Wander', 1), ('Transport · RateAdapter · MultiRate', 1),
                                                               ('VoiceAllocator · DryWetMix', 1), ('SharedRows · FormatNames', 1)], tip=files('ENG'))
    yF = max(yD + max(hD, hP), yE_eng + hE) + 40
    grp('SDK', LX, yF, LW, 'Upstream', [('Steinberg VST3 SDK', 1)], kind='up', tip='plugins/third_party/vst3sdk')
    grp('UP', RX, yF, RW, 'Upstream', [('plaits · rings · beads · clouds', 1), ('stmlib · marbles lag · SpeexDSP', 1)], kind='up', tip='plugins/third_party/eurorack, parasites, speexdsp')
    s.h = yF + G['UP'][3] + 12
    L = s.line
    def side(k, which, f):
        x, y, wd, h = G[k]
        return {'l': (x, y + h * f), 'r': (x + wd, y + h * f), 't': (x + wd * f, y), 'b': (x + wd * f, y + h)}[which]
    drawn = set()
    def edge(a, b, pts):
        L(pts)
        drawn.add((a, b))
    # straight down, same column
    edge('PLUG', 'TAB', [side('PLUG', 'b', .3), side('TAB', 't', .3)])
    edge('WEB', 'SHIM', [side('WEB', 'b', .3), side('SHIM', 't', .3)])
    edge('SHIM', 'CFG', [side('SHIM', 'b', .3), side('CFG', 't', .3)])
    edge('CFG', 'ENG', [side('CFG', 'b', .3), side('ENG', 't', .3)])
    edge('ENG', 'UP', [side('ENG', 'b', .3), side('UP', 't', .3)])
    vx, vy, vw, vh = G['VST']
    edge('VST', 'DSP', [(LX + half * .5, vy + vh), (LX + half * .5, yD - 2)])
    edge('VST', 'PAR', [(LX + half + 10 + half * .3, vy + vh), (LX + half + 10 + half * .3, yD - 2)])
    # tables -> shims: across, same row
    edge('TAB', 'SHIM', [side('TAB', 'r', .3), (RX - 2, G['TAB'][1] + G['TAB'][3] * .3)])
    # left channels
    def lchan(a, b, x, fa, yb):
        pa = side(a, 'l', fa)
        edge(a, b, [pa, (x, pa[1]), (x, yb), (G[b][0] - 2, yb)])
    lchan('PLUG', 'VST', LX - 16, .55, G['VST'][1] + 22)
    lchan('VST', 'SDK', LX - 30, .8, G['SDK'][1] + 22)
    # centre channels (between the columns), each its own x
    cx = [LX + LW + 10 + 11 * i for i in range(7)]
    def cchan(a, b, i, fa, yb, into='l', bx=None):
        pa = side(a, 'r', fa)
        end = (G[b][0] - 2 if into == 'l' else G[b][0] + G[b][2] + 2, yb)
        edge(a, b, [pa, (cx[i], pa[1]), (cx[i], yb), end])
    cchan('PLUG', 'SHIM', 0, .25, G['SHIM'][1] + 14)
    cchan('PLUG', 'ENG', 1, .45, G['ENG'][1] + 16)
    cchan('PLUG', 'UP', 2, .7, G['UP'][1] + 16)
    cchan('TAB', 'ENG', 3, .6, G['ENG'][1] + 42)
    cchan('TAB', 'CFG', 6, .72, G['CFG'][1] + 24)
    # tables -> params: down the centre, into the params box from the right
    pa = side('TAB', 'r', .85)
    edge('TAB', 'PAR', [pa, (cx[4], pa[1]), (cx[4], G['PAR'][1] + G['PAR'][3] - 16), (G['PAR'][0] + G['PAR'][2] + 2, G['PAR'][1] + G['PAR'][3] - 16)])
    pv = side('VST', 'r', .5)
    edge('VST', 'ENG', [pv, (cx[5], pv[1]), (cx[5], G['ENG'][1] + 68), (RX - 2, G['ENG'][1] + 68)])
    pe = (RX, G['PAR'][1] + G['PAR'][3] * .45)
    assert G['ENG'][1] < pe[1] < G['ENG'][1] + G['ENG'][3]
    edge('ENG', 'PAR', [pe, (G['PAR'][0] + G['PAR'][2] + 2, pe[1])])
    assert G['PAR'][1] < pe[1] < G['PAR'][1] + G['PAR'][3] - 24, 'ENG->PAR not level with PAR'
    # right channels
    rx = [RX + RW + 11 * (i + 1) for i in range(4)]
    def rchan(a, b, i, fa, yb):
        pa = side(a, 'r', fa)
        edge(a, b, [pa, (rx[i], pa[1]), (rx[i], yb), (RX + RW + 2, yb)])
    rchan('WEB', 'ENG', 0, .5, G['ENG'][1] + 18)
    rchan('SHIM', 'ENG', 1, .5, G['ENG'][1] + 34)
    rchan('SHIM', 'UP', 2, .8, G['UP'][1] + 18)
    rchan('WEB', 'UP', 3, .8, G['UP'][1] + 34)
    return s.render('cm', 'Code map: groups of files and which group includes which, from the plug-in classes at the top to upstream code at the bottom'), drawn

# =============================== 3. BUILD MAP ===============================
build_flow = [
    dict(split=[
        ('Plug-ins (CMake)', [
            dict(k='ni', t=['CMakePresets.json'], s=['maschine-plus-zig', 'maschine-plus (NI SDK)'], ref=R('plugins/CMakePresets.json', '"name": "maschine-plus-zig"')),
            dict(t=['zig toolchain'], s=['stops unless zig is', '0.17.1 · glibc 2.35', 'x86-64-v2 · static libc++'],
                 ref=f"{R('plugins/toolchain/zig-env.sh','ZIG_WANT=0.17.1')} · {R('plugins/toolchain/zig-env.sh','ZIG_TARGET=')}"),
            dict(t=['upstream/CMakeLists'], s=['mi_plaits (JON_CHORDS)', 'mi_rings · mi_marbles', 'mi_beads · mi_clouds', 'mi_parasites', 'mi_stmlib · speex (SSE)'],
                 ref=f"{R('plugins/upstream/CMakeLists.txt','mi_dsp_library(mi_plaits')} · {R('plugins/upstream/CMakeLists.txt','PRIVATE USE_SSE EXPORT=)')} · {R('plugins/upstream/CMakeLists.txt','mi_dsp_library(mi_parasites')}"),
            dict(k='ni', t=['core/CMakeLists'], s=['lab::dsp · lab::params', 'lab::engine · lab::vst', '+ core_layer_check'],
                 ref=f"{R('plugins/core/CMakeLists.txt','add_library(lab::dsp ALIAS lab_dsp)')} · {R('plugins/core/CMakeLists.txt','add_library(lab::vst ALIAS lab_vst)')} · {R('plugins/core/CMakeLists.txt','add_library(core_layer_check OBJECT')}"),
            dict(k='ni', t=['lab_add_plugin()'], s=['Plates · Frings · FringsFX', 'Beans · BeansFX', 'Clowns · ClownsFX', '+ validator, moduleinfo'],
                 ref=f"{R('plugins/cmake/AddPlugin.cmake','function(lab_add_plugin target)')} · {R('plugins/cmake/AddPlugin.cmake','COMMAND validator')}"),
            dict(t=['lab_add_param_export()'], s=['Plates_, Frings_,', 'Beans_, Clowns_params', '→ out/<preset>/params', '+ a ctest per folder'],
                 ref=f"{R('plugins/cmake/AddPlugin.cmake','function(lab_add_param_export name)')} · {R(RS+'CMakeLists.txt','lab_add_param_export(Frings')}"),
            dict(t=['tools/package.sh'], s=['every bundle built', '→ dist/VST + licences'], ref=f"{R('plugins/tools/package.sh','set -- "$B"/VST3/Release/*.vst3')} · {R('plugins/tools/package.sh','dist=$(cd')}"),
            dict(k='ni', na=True, t=['Also built: tools, tests'], s=['vst3render · mi_render', 'beads_render · beads_tests', 'clouds_render · clowns_tests', 'common_tests · mi_tests', '(vst3render, common_tests: NI)'],
                 ref=f"{R('plugins/CMakeLists.txt','add_subdirectory(tools/vst3render)')} · {R('plugins/tests/CMakeLists.txt','add_executable(common_tests')} · {R('plugins/tests/CMakeLists.txt','add_executable(mi_tests')}"),
        ]),
        ('Web page (shell)', [
            dict(t=['web/sources.sh'], s=['what to compile, from', 'plugins/ (one file)'], ref=R(WB+'sources.sh', 'ENGINE_INCLUDE_DIRS=')),
            dict(t=['web/build.sh'], s=['from any folder; stops', 'unless zig is 0.17.1'], ref=f"{R(WB+'build.sh','ROOT=$(cd')} · {R(WB+'build.sh','want=0.17.1')}"),
            dict(t=['make_param_tables.py'], s=['→ site/param-tables.js'], ref=R(WB+'build.sh', 'python3 -I "$WEB/tools/make_param_tables.py"')),
            dict(t=['make_gen.py'], s=['→ web/gen/Resonator-', 'Engine.* + its .diff'], ref=R(WB+'build.sh', 'make_gen.py" "$RESONATOR_ENGINE_DIR"')),
            dict(t=['compile, wasm32'], s=['-O2, no fast-math, -DTEST;', 'resampler without SSE'],
                 ref=f"{R(WB+'build.sh','CF=')} · {R(WB+'build.sh','$SPX/libspeexdsp/resample.c')}"),
            dict(t=['site/mi.wasm'], s=['written in place', 'sha256 ' + WASM[:12] + '…'], ref=R(WB+'build.sh', 'out=$ROOT/site/mi.wasm')),
            dict(k='ext', t=['site/ → gh-pages'], s=['agents publish;', 'NOTES.md left out'], ref='docs/BUILDING.md §10'),
        ]),
    ]),
]

# =============================== 4. STATE ===============================
def statefig():
    w = 400
    s = Svg(w, 'st')
    y = 10
    s.text(10, y + 10, 'WHAT getState() WRITES (little-endian)', size=10.5, weight=500)
    y += 18
    x = 10
    for name, sz, cw in [('magic', '4 B', 52), ('version', '4 B', 60), ('count', '4 B', 52), ('ID · value', '4 + 8 B', 92), ('ID · value', '…', 92)]:
        s.box(x, y, cw, 40, 'ni', R(VS + 'State.h', 'offset  size'))
        s.text(x + cw / 2, y + 17, name, size=12, weight=600, fill='var(--ink)', anchor='middle')
        s.text(x + cw / 2, y + 32, sz, size=11, anchor='middle')
        x += cw + 4
    y += 52
    s.text(10, y + 6, 'PluginInfo: PLTS · FRNG · FRFX v2; BEAD · BDFX, CLNS · CLFX v1', size=11.5)
    y += 17
    s.text(10, y + 6, 'Beans and Clowns add a section after them: what Freeze holds', size=11.5)
    y += 22
    steps = [
        dict(k='ext', t=['Host loads a project or preset'], s=[]),
        dict(k='ni', a='setState()', t=['readState: magic must match'], s=['IDs it doesn’t know: skipped'],
             ref=R(VS + 'ParamEffect.cpp', 'if (!readState(state')),
        dict(k='ni', t=['Version check, then defaults'], s=['0, or newer than this build: refused', 'IDs not in the save: default'],
             ref=f"{R(VS+'ParamEffect.cpp','version == 0 || version > stateVersion_')} · {R(VS+'ParamEffect.cpp','loaded[id] = toNormalized(spec, spec.defaultPlain);')}"),
        dict(k='ni', t=['List rows by stable ID'], s=['valueIds unset everywhere,', 'so stable ID = list position'],
             ref=f"{R(VS+'ParamEffect.cpp','List rows are stored by stable ID')} · {R(PA+'ParamTable.cpp','int32_t listStableId')}"),
        dict(a='if version 1', t=['migrateState()'], s=['Plates: old 11-chord Harmonics →', 'same-named chord of 17 · others: none'],
             ref=R(PV + 'PVoicePlugin.cpp', 'bool migrateState')),
        dict(a='next process()', t=['NotePlugin::pushRoles()'], s=['not called by setState: runs at the next', 'process / setActive / setProcessing;', 'row.role names the engine input'],
             ref=f"{R(VS+'NotePlugin.cpp','    pushRoles();')} · {R(VS+'NotePlugin.cpp','    pushRoles();',2)} · {R(VS+'NotePlugin.cpp','    pushRoles();',3)} · {R(VS+'NotePlugin.cpp','void NotePlugin::pushRoles()')}"),
    ]
    for i, it in enumerate(steps):
        if i:
            arrow_between(s, w / 2, y - 22, y, it.get('a'))
        y += draw(s, it, 10, y, w - 20) + 22
    s.h = y - 22 + 10
    return s.render('st', 'State format and the steps that load a saved state')

# =============================== EVIDENCE ===============================
ev_flow = [
    ('One process loop for every plug-in', RR(VS+'NotePlugin.cpp', 'tresult PLUGIN_API NotePlugin::process', 'data.outputs[0].silenceFlags')),
    ('Plug-in classes derive from NotePlugin', f"{R(PV+'PVoicePlugin.cpp','class Plugin : public lab::vst::NotePlugin')} · {R(RS+'ResonatorPlugin.cpp','class Plugin : public lab::vst::NotePlugin')}"),
    ('Hooks a plug-in connects', RR(VS+'NotePlugin.h', 'virtual void setRole(int32_t role, float value) = 0;', 'virtual void polyPressure')),
    ('Every row with a role → setRole', R(VS+'NotePlugin.cpp', 'setRole(role, static_cast<float>(plain(')),
    ('Hidden bend / CC1 / pressure parameters', R(VS+'NoteEffect.h', 'parameters.addParameter(STR16("Pitch Bend")')),
    ('Transport read from ProcessContext, in core/engine', f"{R(VS+'NotePlugin.cpp','lab::mi::transportFrom(data.processContext)')} · {R(EN+'Transport.h','Transport transportFrom(const Context *context)')}"),
    ('Plates renders 12 samples a block, Frings 24', f"{R(PV+'PVoiceEngine.h','static constexpr int kBlock = 12;')} · {R(RS+'ResonatorEngine.h','static constexpr int kBlock = 24;')}"),
    ('Knob smoothing shared, coefficients per engine', f"{R(EN+'Controls.h','inline void smoothRoles(')} · {R(PV+'PVoiceEngine.cpp','float smoothingCoefficient(int role)')}"),
    ('Allocator only in Plates', R(PV+'PVoiceEngine.h', 'lab::mi::VoiceAllocator<kMaxVoices> allocator_;')),
    ('Plates voice gain = 1/8', R(PV+'PVoiceConfig.h', 'constexpr float kVoiceGain = 1.f / 8.f;')),
    ('Strummer runs every block (FX onset detector)', R(RS+'ResonatorEngine.cpp', 'p.strummer.Process(p.in')),
    ('Notes queue; chord strums 9 samples apart', f"{R(RS+'ResonatorEngine.cpp',CH9)} · {R(RS+'ResonatorEngine.h','static constexpr int kSettleCalls = 8;')}"),
    ('Clowns: 32-sample blocks at 32 kHz', f"{R(CL+'ClownsEngine.h','static constexpr int kBlock = Firmware::kBlock;')} · {R(CL+'ClownsEngine.h','static constexpr int kRate = Firmware::kRate;')}"),
    ('Clowns: the held recording follows the knobs in the save', f"{R(CL+'ClownsPlugin.cpp','constexpr uint32_t kRecordingTag')} · {R(CL+'ClownsPlugin.cpp','tresult PLUGIN_API setState')}"),
    ('Stretch: our window.h is found before upstream’s', R('plugins/upstream/CMakeLists.txt', 'target_include_directories(mi_clouds SYSTEM BEFORE')),
    ('NaN guard resets the engine', R(RS+'ResonatorEngine.cpp', '++nonFiniteResets_;')),
    ('Clip before DC removal; 10 Hz corner', f"{R(RS+'ResonatorEngine.cpp','here before the DC removal')} · {R(RS+'ResonatorConfig.h','constexpr float kDcBlockHz = 10.f;')}"),
    ('Mix: core/engine/DryWetMix.h, used by the FX plug-in and the web glue', f"{R(EN+'DryWetMix.h','class DryWetMix')} · {R(RS+'ResonatorPlugin.cpp','lab::mi::DryWetMix mix_;')} · {R(WB+'src/web_glue.cpp','lab::mi::DryWetMix mix;')}"),
    ('FX reports latency to the host', R(RS+'ResonatorPlugin.cpp', 'return kEffect ? static_cast<uint32>(effectAdapter_.latencySamples())')),
    ('Factory from PluginInfo', f"{R(PV+'PVoicePlugin.cpp','LAB_VST3_FACTORY(pvoice::kInfo, pvoice::Plugin)')} · {R(RS+'ResonatorPlugin.cpp','LAB_VST3_FACTORY(resonator::kInfo, resonator::Plugin)')}"),
    ('Page loads the tables before its code; worklet too', f"{R('site/index.html','<script src=\"param-tables.js\"></script>')} · {R('site/index.html',ADDMOD)}"),
    ('Page checks every row has a knob', R('site/index.html', "throw new Error('page has no knob for '")),
    ('Roles no knob drives, typed in page and worklet', f"{R('site/index.html','const ROLEDEF={')} · {R('site/engine-worklet.js','const NO_KNOB = {')}"),
    ('Web: Plates engine compiled by #include', R(WB+'src/web_pvoice.cpp', '#include "PVoiceEngine.cpp"')),
    ('Web: Frings engine is a generated copy', R(WB+'gen/ResonatorEngine.diff', '+++ ')),
]

cm_svg, drawn = codemap()
inc = incmap.scan()
if set(inc) != drawn:
    print('CODE MAP MISMATCH: missing', set(inc) - drawn, 'extra', drawn - set(inc))
    sys.exit(1)
GN = {'PLUG': 'plug-in classes', 'TAB': 'tables', 'SHIM': 'engine shims', 'CFG': 'build choices', 'WEB': 'web glue',
      'VST': 'core/vst', 'ENG': 'core/engine', 'PAR': 'core/params', 'DSP': 'core/dsp', 'SDK': 'VST3 SDK', 'UP': 'Mutable / Speex'}
ev_code = []
for (a, b), lst in sorted(inc.items()):
    for where, what in lst:
        ev_code.append((f'{GN[a]} → {GN[b]}: "{what}"', where))

# ---- files ----
F = lambda p, owns, origin: (p, owns, origin)
files = [
    ('Plates · plugins/plugins/pvoice/', [
        F('PVoicePlugin.cpp', 'connects the engine to NotePlugin; display texts; migrateState; factory', 'ours'),
        F('PVoiceParams.h', 'the table (54 rows, 55 with Patch), PluginInfo kInfo, knob pages', 'ours'),
        F('PVoiceEngine.h / .cpp', 'roles, voices, jacks, Random Mod, LPG modes, output stage', 'ours'),
        F('PVoiceConfig.h', 'max voices, gain, ping pulse, Patch setups', 'ours'),
        F('ExportParams.cpp', 'writes the table as JSON', 'ours'),
        F('CMakeLists.txt', 'Plates target, PVOICE_MAX_VOICES, the export', 'ours')]),
    ('Frings, Frings FX · plugins/plugins/resonator/', [
        F('ResonatorPlugin.cpp', 'both plug-in classes (RESONATOR_EFFECT): adapters, FX input, Mix', 'ours'),
        F('ResonatorParams.h', 'two tables: Frings 46 rows, FX 47 (+1 with Patch), two PluginInfos', 'ours'),
        F('ResonatorEngine.h / .cpp', 'one Part, strum queue, FX input stage, Clip, DC, NaN guard, Odd > Even and Spread', 'ours'),
        F('ResonatorConfig.h', 'tonic base, strike gain, chord spacing, Patch setups', 'ours'),
        F('ExportParams.cpp', 'writes both tables as JSON', 'ours'),
        F('CMakeLists.txt', 'Frings and FringsFX from the same sources, the export', 'ours')]),
    ('Beans, Beans FX · plugins/plugins/beads/', [
        F('BeadsPlugin.cpp', 'both plug-in classes (BEADS_EFFECT): adapters, the fade around Quality, state with what Freeze holds', 'ours'),
        F('BeadsParams.h', 'two tables of 47 rows (48 with Patch), two PluginInfos, the knobs’ own texts', 'ours'),
        F('BeadsEngine.h / .cpp', 'the module’s inputs, 4,000 times a second: knobs, notes, jacks, Seed, Freeze', 'ours'),
        F('BeadsCore.h / .cpp', 'the module’s two halves, and saving and loading what Freeze holds', 'ours'),
        F('BeadsUpstream.h · DelayGuard.h · GateClock.h', 'access to upstream’s private members; crash guards; sample-exact clocks', 'ours'),
        F('BeadsConfig.h · ExportParams.cpp · CMakeLists.txt', 'roles, the Pitch curve, Patch setups; the export; Beans and BeansFX', 'ours')]),
    ('Clowns, Clowns FX · plugins/plugins/clowns/', [
        F('ClownsPlugin.cpp', 'both plug-in classes (CLOWNS_EFFECT): 32 kHz adapters, texts that follow Mode, the recording in the save', 'ours'),
        F('ClownsParams.h', 'two tables: Clowns 52 rows, FX 56 (+1 with Patch), two PluginInfos', 'ours'),
        F('ClownsEngine.h / .cpp', 'roles, notes to Trig and V/Oct, jacks, Freeze, input noise, fades around changes', 'ours'),
        F('ClownsFirmware.h / .cpp', 'the module’s engine behind one interface, compiled once per firmware', 'ours, partly after Mutable’s stft.cc'),
        F('ClownsHolds.h', 'AutoFreeze, Gaps and the strip on Freeze (the effect)', 'ours'),
        F('ClownsRecording.h', 'hands a held recording between the audio and host threads', 'ours'),
        F('ClownsConfig.h', 'which mode Clowns is, noise level, gate and fade times, Patch setups', 'ours'),
        F('ExportParams.cpp', 'writes both tables as JSON', 'ours'),
        F('CMakeLists.txt', 'the two firmwares, Clowns and ClownsFX, the export', 'ours')]),
    ('core/vst · lab::vst (VST3)', [
        F('NotePlugin.h / .cpp', 'buses, process loop, events, role push, reset', 'ours'),
        F('NoteEffect.h', 'IMidiMapping: bend, CC1, channel pressure', 'ours'),
        F('Factory.h', 'LAB_VST3_FACTORY from a PluginInfo', 'ours'),
        F('ParamEffect.h / .cpp', 'table → VST3 params, display, state load/save, migrate hook', 'NI, modified'),
        F('State.h / .cpp', 'the state byte layout', 'NI (State.h modified)'),
        F('StateSection.h / .cpp', 'data after the knobs in a state', 'ours'),
        F('DsoFinalize.cpp · exports.map', 'static destructors on unload; export only 3 symbols', 'ours')]),
    ('core/engine · namespace lab::mi (no VST3)', [
        F('Controls.h', 'smoothRoles, readJack, PatchCable, jackUse', 'ours'),
        F('Modulation.h · Wander.h', 'sources, LFO, ADSR, Follower, Note source; Random Mod', 'ours, wraps upstream marbles'),
        F('Transport.h', 'host transport, read from a ProcessContext-like struct', 'ours'),
        F('RateAdapter.h · VoiceAllocator.h', '48 kHz ↔ host rate and blocks; note → voice', 'ours'),
        F('MultiRateAdapter.h', 'several rates behind one latency (Beans FX)', 'ours'),
        F('DryWetMix.h', 'Mix with the dry delayed (does nothing before prepare); copyFiniteOrZero', 'ours'),
        F('OutputPair.h', 'two different outputs → left, right: the A > B and Spread gain law, automatic level matching', 'ours'),
        F('SharedRows.h', 'rows that plug-ins share: Random Mod, envelope, jacks, Key/Fixed, Bend, LFO Phase, A > B, Spread', 'ours'),
        F('FormatNames.h', 'the export names of the shared text formatters (rate, pitch, note)', 'ours')]),
    ('core/params · lab::params (no VST3)', [
        F('ParamTable.h / .cpp', 'row format (ASCII texts), scales, displays, parsing, concat', 'NI, modified'),
        F('PluginInfo.h', 'what a plug-in is, as plain data; kVendor; isValidDisplayOrder', 'ours'),
        F('FormatName.h', 'a formatter’s name for the export', 'ours'),
        F('ParamExport.h / .cpp', 'the JSON export and its --check', 'ours')]),
    ('core/dsp · lab::dsp', [F('15 headers', 'Denormals.h is used by NotePlugin.cpp; 12 serve common_tests, directly or through others; OnePole.h and Smoother.h are used by nothing', 'NI, unchanged')]),
    ('Build · plugins/', [
        F('CMakeLists.txt · CMakePresets.json', 'project, options (LAB_PAGE1_PATCH for every plug-in), presets', 'NI, modified'),
        F('cmake/AddPlugin.cmake', 'lab_add_plugin, lab_add_param_export', 'NI, modified'),
        F('cmake/LabWarnings.cmake', 'lab_target_warnings: -Wall -Wextra on every target of ours', 'ours'),
        F('cmake/Vst3Sdk · TargetLauncher', 'SDK fetch; running the validator', 'NI (Vst3Sdk modified)'),
        F('core/CMakeLists.txt', 'the four libraries, their declared links, core_layer_check', 'NI, modified'),
        F('upstream/CMakeLists.txt', 'eurorack, stmlib, marbles, Parasites, SpeexDSP, unedited', 'ours'),
        F('upstream/beads_shim/', 'for Beads only: a stand-in codec header, a random generator with its own state per instance, no debug print', 'ours'),
        F('upstream/shim/', 'a wrapper for Clouds’ window.h, which leaves Stretch silent as published', 'ours'),
        F('toolchain/ · fetch_third_party.sh', 'zig wrappers (pinned 0.17.1); upstream at pinned commits', 'ours')]),
    ('Tests and tools · plugins/', [
        F('tests/CMakeLists.txt · common_tests.cpp', 'NI’s unit tests of core/dsp and the table', 'NI, modified'),
        F('tests/mi_tests.cpp', 'core/engine and core/params, built without VST3', 'ours'),
        F('tests/beads_tests.cpp', 'Beans and Beans FX as a host sees them, above all what Freeze holds; ctest runs the quick version', 'ours'),
        F('tests/beads_reference.py · beads_sanitizers.sh', 'Beans against upstream, sample by sample; the memory, undefined-behaviour and thread checkers', 'ours'),
        F('tests/clowns_tests.cpp', 'the Clowns engine, built without VST3', 'ours'),
        F('tests/clowns_fidelity.py · clowns_checks.py', 'Clowns against the unmodified firmwares; its behaviour', 'ours'),
        F('tests/param_tables/ (+ page1/)', 'committed exported tables, checked by ctest', 'generated, committed'),
        F('tests/plugin_checks.sh', 'end-to-end checks on the built bundles (args: build dir, page-1 build dir)', 'ours'),
        F('tests/bitidentity_refactor.sh · appended_rows.py · renamed.py', 'the refactor gate, native side; rows a spec appends pass only at their defaults; the baseline’s old names and IDs mapped to today’s', 'ours'),
        F('tests/outputs_check.py', 'A > B and Spread away from their defaults: corners, mirror, peaks, level matching, clicks', 'ours'),
        F('tests/bitidentity_expected.txt', 'renders the owner’s changes may move, each with its reason (read by both harnesses)', 'ours'),
        F('tests/bitidentity_v14.sh · chord_spacing_variant.sh', 'v1.3 = v1.4 sound; the 3 ms chord build', 'ours'),
        F('tools/vst3render', 'offline host: render, state, transport', 'NI, modified'),
        F('tools/mi_render · beads_render', 'the unmodified DSP fed like the firmware', 'ours'),
        F('tools/*.py · check_so.sh · package.sh', 'WAV measurements, binary checks, dist/ from every bundle built', 'ours (wavstats.py: NI)')]),
    ('Web · web/', [
        F('build.sh · sources.sh', 'the wasm build, from the repo; what it compiles', 'ours'),
        F('src/web_glue.cpp · web_pvoice.cpp', 'C ABI for the worklet; Plates + a denormal flush', 'ours'),
        F('src/web_beads.cpp', 'the same for Beans and Beans FX, and the picture of the grains the page draws', 'ours'),
        F('src/web_clowns.cpp', 'the same C ABI for Clowns and Clowns FX', 'ours'),
        F('gen/ResonatorEngine.* · .diff', 'generated copy of the Frings shim with web additions', 'ours, generated'),
        F('tools/make_gen.py · make_param_tables.py', 'the two generators build.sh runs (the second checks page-1 adds exactly Patch, and maps its IDs)', 'ours'),
        F('tools/stamp_assets.py', 'run when publishing: gives each file the page loads a versioned address', 'ours'),
        F('tools/site_pages/', 'generates this page and the principles page, with the anchor checks', 'ours'),
        F('tools/*.js · *.py', 'bit-identity, fidelity, page dump, panel stills, smoke', 'ours')]),
    ('Site · site/', [
        F('index.html', 'the playable page; its knob tables from param-tables.js', 'ours'),
        F('clowns.js', 'Clowns’ and Clowns FX’s part of the page', 'ours'),
        F('engine-worklet.js', 'AudioWorklet host for mi.wasm; PageLevel for Clowns', 'ours'),
        F('param-tables.js · mi.wasm', 'generated by web/build.sh, committed', 'built'),
        F('architecture.html · principles.html', 'generated by web/tools/site_pages/gen.py, committed', 'built')]),
]
def filelist():
    out = []
    for head, rows in files:
        out.append(f'<div class="mini-h">{E(head)}</div>')
        out.append('<ul class="gaps">' + ''.join(f'<li><b>{E(p)}</b> <span>· {E(o)} · {E(org)}</span></li>' for p, o, org in rows) + '</ul>')
    return ''.join(out)

tests = [
    ('core_layer_check (build)', 'every core/dsp, params and engine header compiles alone without the VST3 SDK'),
    ('ctest (8)', 'common_tests, mi_tests, beads_tests, clowns_tests, and Plates_, Frings_, Beans_ and Clowns_param_tables: each exported table equals its committed copy'),
    ('validator (every build)', 'Steinberg’s 47 conformance tests on each bundle; a failure fails the build'),
    ('tests/plugin_checks.sh [build] [page-1 build]', 'end-to-end behaviour: fidelity to the upstream DSP, pitch, block sizes, state, headroom, modes, jacks, Random Mod, NaN guard; §17d needs the page-1 build (a given dir that’s missing fails; none found: SKIPPED)'),
    ('tests/bitidentity_refactor.sh', 'the refactor gate: tables, 620 renders, saved states and vst3render of Plates, Frings and Frings FX against the 3051426 baseline, byte for byte, except renders listed with their reason in bitidentity_expected.txt'),
    ('web/tools/bitidentity_web.js', 'the same gate for mi.wasm: 601 renders of the same three plug-ins through the worklet’s own code'),
    ('web/tools/fidelity.py + render_cases.js', 'web vs the plug-ins, sample by sample'),
    ('web/tools/clowns_fidelity.py · clowns_level.js · clowns_loudness.js', 'Clowns on the page = the plug-ins, 28 cases; what PageLevel does; loudness at the speakers in Chromium'),
    ('web/tools/page_dump.js · panel_shots.js', 'a page change: the knob panel as text before/after, and stills'),
    ('web/tools/smoke.js · shots.js · probe.js · samples_test.js', 'the page loads and plays at phone and desktop width; screenshots; the Samples source'),
    ('tests/bitidentity_v14.sh', 'v1.3 bundles and these render byte-identical WAVs, except the by-design chord and strip cases (needs out/baseline-v13)'),
    ('tests/chord_spacing_variant.sh', 'builds the 3 ms strum gap and checks it lands within 1 dB'),
    ('tools/check_so.sh', 'glibc ≤ 2.35, no AVX, only glibc NEEDED, 3 exports'),
]

# The check of HANDOFF.md's "Architecture in brief" against the code. Each bullet is an anchor in
# full: if HANDOFF's text changes at all, R() can't find it and the run stops, so this section is
# rechecked whenever the paragraph is edited.
HO_PLUGINS = "- `plugins/` is CMake on NI's maschine-plus-sdk-examples structure. Plug-ins: `plugins/plugins/pvoice/` (Plates), `plugins/plugins/resonator/` (Frings, built twice: instrument and FX), `plugins/plugins/beads/` (Beans) and `plugins/plugins/clowns/` (Clowns), both built twice the same way. Each has `*Params.h` (the parameter table, row index = VST3 param ID; `ResonatorParams.h` holds two, `kInstrumentParams` and `kEffectParams`), `*Config.h`, `*Engine.*` (the shim that feeds upstream DSP the way the firmware does), `*Plugin.cpp` (hooks into `NotePlugin`), `ExportParams.cpp`."
HO_CORE = "- Shared code in `plugins/core/`: `params/` (table format, export), `engine/` (shared engine pieces), `vst/` (the VST3 side), `dsp/` (NI's small DSP blocks; the plug-ins use only `Denormals.h`, 12 others are covered by `common_tests`, and `OnePole.h` and `Smoother.h` are unused: `docs/BACKLOG.md` 53)."
HO_UPSTREAM = '- Upstream is compiled in place by `plugins/upstream/CMakeLists.txt` from `third_party/` (fetched by `plugins/fetch_third_party.sh` at pinned commits). Never edit it.'
HO_TOOLCHAIN = "- Toolchain: zig 0.17.1 targeting glibc 2.35, x86-64-v2 (no AVX). Two CMake presets: `maschine-plus-zig` (the one used) and `maschine-plus` (NI's SDK toolchain; its download was blocked from the cloud sandbox, never built)."
HO_WEB = '- Web: `web/build.sh` → `site/mi.wasm` and `site/param-tables.js`; details in `web/README.md`.'
handoff = [
    ('Four plug-in folders, each with the five parts it names; Beans and Clowns have more files besides. ResonatorParams.h, BeadsParams.h and ClownsParams.h hold two tables each.', HO_PLUGINS,
     f'{C(R("plugins/CMakeLists.txt","Built on NI\'s Maschine+ SDK example project"))} · {C(R(PV+"CMakeLists.txt","lab_add_plugin(Plates"))} · {C(R(RS+"CMakeLists.txt","lab_add_plugin(FringsFX"))} · {C(R(BD+"CMakeLists.txt","lab_add_plugin(BeansFX"))} · {C(R(CL+"CMakeLists.txt","lab_add_plugin(ClownsFX"))} · {C(R(BD+"BeadsParams.h","inline const auto kInstrumentParams = lab::params::concat("))} · {C(R(PV+"ExportParams.cpp","exportMain("))} · {C(R(RS+"ResonatorParams.h","inline const auto kInstrumentParams = lab::params::concat("))} · {C(R(RS+"ResonatorParams.h","inline const auto kEffectParams = lab::params::concat("))} · {C(R(PV+"PVoicePlugin.cpp","class Plugin : public lab::vst::NotePlugin"))}'),
    ('core/: params, engine, vst, dsp; the plug-ins use only Denormals.h from dsp.', HO_CORE,
     f'{C(R(PA+"ParamExport.h","namespace lab::params {"))} · {C(R(VS+"NotePlugin.cpp","#include \"dsp/Denormals.h\""))} · {C(R("plugins/tests/common_tests.cpp","#include \"dsp/Allpass.h\""))} · {C(R(BL,"**Unused shared DSP headers**"))}'),
    ('Upstream compiled in place, fetched at pinned commits, never edited.', HO_UPSTREAM,
     f'{C(R("plugins/upstream/CMakeLists.txt","Nothing here edits or copies upstream files."))} · {C(R("plugins/fetch_third_party.sh","get eurorack https://github.com/pichenettes/eurorack.git"))}'),
    ('zig 0.17.1, glibc 2.35, x86-64-v2; two presets, one never built.', HO_TOOLCHAIN,
     f'{C(R("plugins/toolchain/zig-env.sh","ZIG_WANT=0.17.1"))} · {C(R("plugins/toolchain/zig-env.sh","ZIG_TARGET="))} · {C(R("plugins/toolchain/zig-env.sh","ZIG_CPU="))} · {C(R("plugins/CMakePresets.json","\"name\": \"maschine-plus-zig\""))} · {C(R("plugins/CMakePresets.json","\"name\": \"maschine-plus\","))}'),
    ('web/build.sh writes site/mi.wasm and site/param-tables.js.', HO_WEB,
     f'{C(R(WB+"build.sh","out=$ROOT/site/mi.wasm"))} · {C(R(WB+"build.sh","python3 -I \"$WEB/tools/make_param_tables.py\""))} · {C(R(WB+"tools/make_param_tables.py","OUT = "))}'),
]

done = [
    f'<b>One process loop.</b> <span>pushRoles, events, flush path, reset and buses moved into core/vst/NotePlugin; the factory into LAB_VST3_FACTORY. {C(RR(VS+"NotePlugin.cpp","tresult PLUGIN_API NotePlugin::process","data.outputs[0].silenceFlags"))} · {C(R(VS+"Factory.h","#define LAB_VST3_FACTORY"))}</span>',
    f'<b>One control layer.</b> <span>Smoothing, jack knobs, Patch cables and the uses-scan are in engine/Controls.h, called by the Plates and Frings engines. Beans takes only the uses-scan: its knobs and jacks read as Beads’ own do. {C(R(EN+"Controls.h","inline void smoothRoles("))} · {C(R(PV+"PVoiceEngine.cpp","lab::mi::smoothRoles("))} · {C(R(RS+"ResonatorEngine.cpp","lab::mi::smoothRoles("))}</span>',
    f'<b>Shared rows written once.</b> <span>Random Mod, envelope, jacks, Key/Fixed, Bend and LFO Phase rows come from SharedRows.h; Beans takes the envelope, Bend and LFO Phase. {C(R(EN+"SharedRows.h","constexpr std::array<ParamSpec, 5> randomMod("))} · {C(R(RS+"ResonatorParams.h","rows::randomMod(kRandomModRoles)"))}</span>',
    f'<b>What a plug-in is, as data.</b> <span>PluginInfo holds names, class ID, state magic/version, table and knob order; NotePlugin and the export read it. One vendor name, lab::params::kVendor. {C(R(PA+"PluginInfo.h","struct PluginInfo"))} · {C(R(PA+"PluginInfo.h","inline constexpr const char *kVendor"))}</span>',
    f'<b>A wrong knob order fails.</b> <span>isValidDisplayOrder: every ID exactly once; a static_assert in each *Params.h, and the export and ParamEffect refuse one too. {C(R(PA+"PluginInfo.h","constexpr bool isValidDisplayOrder("))} · {C(R(PV+"PVoiceParams.h","static_assert(lab::params::isValidDisplayOrder("))} · {C(R(VS+"ParamEffect.cpp","if (!isValidDisplayOrder(displayOrder_"))}</span>',
    f'<b>Mix and input clean-up shared.</b> <span>DryWetMix.h is used by Frings FX and by the web glue instead of a copy, and its input clean-up by Beans FX; it does nothing before prepare(). {C(R(RS+"ResonatorPlugin.cpp","mix_.process("))} · {C(R(WB+"src/web_glue.cpp","lab::mi::DryWetMix mix;"))} · {C(R(EN+"DryWetMix.h","Before prepare() there is no delay to read"))}</span>',
    f'<b>One table for plug-ins and page.</b> <span>Tables are exported as JSON, checked by ctest, and turned into site/param-tables.js for the page and worklet; the page-1 tables must add exactly Patch (its IDs are mapped onto the page’s rows). {C(R("plugins/cmake/AddPlugin.cmake","function(lab_add_param_export name)"))} · {C(R("site/index.html","const TABLE={P:LAB_PARAM_TABLES.plates"))} · {C(R(WB+"tools/make_param_tables.py","patch = [i for i, r in enumerate(p1_rows)"))}</span>',
    f'<b>Layers without VST3, enforced.</b> <span>core_layer_check compiles every dsp, params and engine header alone without the SDK; the links between layers are declared. {C(R("plugins/core/CMakeLists.txt","add_library(core_layer_check OBJECT"))} · {C(R("plugins/core/CMakeLists.txt","target_link_libraries(lab_engine INTERFACE lab_params"))} · {C(R("plugins/core/CMakeLists.txt","target_link_libraries(lab_vst PUBLIC"))}</span>',
    f'<b>Warnings everywhere.</b> <span>-Wall -Wextra on every target of ours from one helper. {C(R("plugins/cmake/LabWarnings.cmake","function(lab_target_warnings)"))} · {C(R("plugins/core/CMakeLists.txt","lab_target_warnings(lab_vst)"))}</span>',
    f'<b>Web build from the repo.</b> <span>No snapshot and no paths outside the repo: build.sh reads plugins/ through sources.sh and writes site/ directly. {C(R(WB+"build.sh","ROOT=$(cd"))} · {C(R(WB+"sources.sh","ENGINE_INCLUDE_DIRS="))}</span>',
    f'<b>Scripts that don’t name plug-ins.</b> <span>package.sh packages every bundle the build made; plugin_checks.sh takes the page-1 build as an argument. {C(R("plugins/tools/package.sh","set -- \"$B\"/VST3/Release/*.vst3"))} · {C(R("plugins/tests/plugin_checks.sh","P1B=${2:-${LAB_PAGE1_BUILD:-}}"))}</span>',
    f'<b>Small fixes.</b> <span>zig pinned to 0.17.1 in both builds; LAB_PAGE1_PATCH is one top-level option; note names from formatNoteName; NI files carry their “Modified” lines. {C(R("plugins/toolchain/zig-env.sh","ZIG_WANT=0.17.1"))} · {C(R("plugins/CMakeLists.txt","option(LAB_PAGE1_PATCH"))} · {C(R(RS+"ResonatorPlugin.cpp","lab::mi::formatNoteName(note, text, size)"))} · {C(R("plugins/tests/common_tests.cpp","// Modified 2026-12-21"))}</span>',
    f'<b>Proof.</b> <span>When the refactor landed, both bit-identity harnesses reported identical to 3051426 (native 12/12 tables, 620/620 renders, 18/18 states, 62/62 vst3render, both builds; web 601/601); since then the owner’s level matching moves six cases and four saved states. Recorded in docs/LOG.md. {C(R("docs/LOG.md","## 2026-12-21 — Code: final-review fixes"))}</span>',
]

still_open = [
    f'<b>Roles no knob drives are typed twice</b> <span>(ROLEDEF, NO_KNOB) and disagree on Frings FX Vel Target; export engine role defaults with the tables. {C(R("site/index.html","const ROLEDEF={"))} · {C(R("site/engine-worklet.js","const NO_KNOB = {"))} · {C(R(BL,"**Export the engines\' role defaults with the tables**"))}</span>',
    f'<b>plugin_checks.sh types ~300 IDs by hand.</b> <span>Read them by name from the exported tables (ctest already catches an ID change). {C(R(BL,"**`plugin_checks.sh` types ~300 parameter IDs by hand.**"))}</span>',
    f'<b>Texts the tables don’t carry</b> <span>stay typed in the page: DX7 patch names, chord names, the FM ratio table, range texts; whether the page should match the device exactly is a design call. {C(R(BL,"**Texts the tables don\'t carry are typed in the page**"))}</span>',
    f'<b>“#define private public”</b> <span>to read engine state in the web glue, web_pvoice and the generated Frings copy; give the engines a read-only status accessor. {C(R(WB+"src/web_glue.cpp","#define private public"))} · {C(R(WB+"src/web_pvoice.cpp","#define protected public"))} · {C(R(BL,"reads the voice allocator through `#define private public`"))}</span>',
    f'<b>Engine namespace still lab::mi</b> <span>in core/engine; rename together with make_gen.py’s anchors, which are brittle too. {C(R(EN+"Controls.h","namespace lab::mi {"))} · {C(R(BL,"**Rename the engine namespace"))} · {C(R(BL,"anchors on three lines of `ResonatorEngine.cpp`"))}</span>',
    f'<b>Test hooks read from the environment inside engines</b> <span>(LAB_TEST_NAN_AT_BLOCK, LAB_TEST_WANDER_SEED). {C(R(RS+"ResonatorEngine.cpp","LAB_TEST_NAN_AT_BLOCK"))} · {C(R(BL,"**Engines read test hooks from the environment**"))}</span>',
    f'<b>Unused shared DSP headers:</b> <span>OnePole.h and Smoother.h in core/dsp are included by nothing. {C(R(BL,"**Unused shared DSP headers**"))}</span>',
    f'<b>A 64-row cap.</b> <span>Plates uses 55 with Patch. {C(R(PA+"ParamTable.h","constexpr size_t kMaxParams = 64;"))} · {C(R(BL,"is 64** (`core/params/ParamTable.h`)"))}</span>',
    f'<b>Bugs on the page:</b> <span>3 px of sideways scroll on phones; fallback on, page 1, the note says “Random Mod swapped in” but the slot shows Patch (wording: a design call). {C(R(BL,"**Page scrolls sideways on phones by 3 px.**"))} · {C(R(BL,"**Page-1 fallback note says the wrong thing.**"))}</span>',
    f'<b>Waiting for the owner or the device:</b> <span>no bypass on Frings FX (parked); stmlib’s shared static Random (upstream); build once with NI’s SDK. The full list: docs/BACKLOG.md. {C(R(BL,"**Frings FX has no bypass parameter**"))} · {C(R(BL,"**stmlib `Random` is one static shared by all instances**"))}</span>',
]

PAGES = []

def page(body, out, repl):
    html = (HERE / body).read_text().replace('{{CSS}}', page_css(ROOT))
    for k, v in repl.items():
        assert '{{' + k + '}}' in html, k
        html = html.replace('{{' + k + '}}', v)
    assert '{{' not in html, html[html.index('{{'):html.index('{{') + 40]
    PAGES.append((pathlib.Path(out), html))   # written at the end, only if every page built

page('architecture.body.html', ROOT / 'site/architecture.html', {
    'COMMIT': COMMIT,
    'LEGEND': legend(),
    'PLAITS': chain('pf', 'Plates: from the host through NotePlugin, the shim and upstream DSP back to the host', plaits_flow),
    'RINGS': chain('rf', 'Frings and Frings FX: instrument and effect paths', rings_flow),
    'BEANS': chain('nf', 'Beans and Beans FX: instrument and effect paths', beans_flow),
    'CLOWNS': chain('kf', 'Clowns and Clowns FX: instrument and effect paths, and the two firmwares', clowns_flow),
    'WEB': chain('wf', 'The web page: same engines in an AudioWorklet', web_flow),
    'TABLEFLOW': chain('tf', 'One parameter table, read by the plug-ins and, through the JSON export, by the page', table_flow),
    'EV_FLOW': ev(ev_flow),
    'CODEMAP': cm_svg,
    'EV_CODE': ev(ev_code),
    'FILES': filelist(),
    'BUILD': chain('bf', 'Build map: plug-ins with CMake, web page with shell scripts', build_flow),
    'TESTS': gaps([f'<b>{E(a)}</b> <span>· {E(b)}</span>' for a, b in tests]),
    'STATE': statefig(),
    'HANDOFF': ''.join(f'<div class="uitem"><div class="num">{i+1}</div><div><h3>{E(t)}</h3><div class="ifno">Matches. HANDOFF {C(R("HANDOFF.md", line))} · code {d}</div></div></div>' for i, (t, line, d) in enumerate(handoff)),
    'DONE': gaps(done),
    'OPEN': gaps(still_open),
})

# =============================== PRINCIPLES PAGE ===============================
layers_fig = [
    dict(t=['A plug-in folder'], s=['its engine shim, its table, its Config,', 'its Plugin.cpp hooks, ExportParams.cpp'],
         ref=R('plugins/STRUCTURE.md', '| `*Config.h` |')),
    dict(a='uses', tag='core/', t=[], s=[], k='grp',
         c=[dict(t=['core/vst'], s=['the VST3 side: NotePlugin, parameters, state']),
            dict(t=['core/engine'], s=['rate adapters, modulation, smoothing, Mix,', 'two outputs, shared rows · no VST3']),
            dict(t=['core/params'], s=['the table format, PluginInfo, JSON export', 'no VST3'])],
         ref=R('plugins/STRUCTURE.md', '### Layers: who may use whom')),
    dict(k='up', a='uses', t=['Upstream, never edited'], s=['Mutable’s DSP, SpeexDSP, the VST3 SDK']),
]

add_steps = [
    ('Copy a folder', 'plugins/pvoice/ for an instrument or plugins/resonator/ for an effect (one build of it, for a plain effect); rename the files; add it to plugins/CMakeLists.txt.'),
    ('Two CMake lines', 'lab_add_plugin(…) and lab_add_param_export(…), which also turn on the warnings; new upstream sources go in upstream/CMakeLists.txt.'),
    ('Write the shim', 'a Role enum, setRole, reset, notes, render at the module’s own rate (Plaits and Rings 48 kHz, Clouds 32), using engine/Controls.h and engine/Modulation.h.'),
    ('Write the table', 'rows and PluginInfo in *Params.h: new random class IDs, a new four-letter state magic, the shared vendor name, and the knob-order static_asserts.'),
    ('Connect it', 'derive from lab::vst::NotePlugin, fill in the hooks, end with LAB_VST3_FACTORY.'),
    ('Build both builds', 'default and page-1; commit the new tables (tests/param_tables/ and page1/) so ctest passes in both.'),
    ('Test it', 'add its checks to tests/plugin_checks.sh. The bit-identity harness has no baseline for a new plug-in until the owner moves it.'),
    ('Ship it', 'tools/package.sh, from a clean build, puts every bundle in dist/; INSTALL.md says how it goes on the Maschine+.'),
    ('Put it on the page', 'its slug for the tables, its engine in web/sources.sh, its functions in web_glue.cpp or a file beside it, its entries in the worklet and index.html; web/build.sh, then the page checks.'),
    ('Record it', 'its rows in the README tables (from the day its design starts), this page’s generator and DESCRIBES, and the docs/LOG.md entry.'),
]
patterns = [
    ('Two different outputs', 'a module whose two outputs are different sounds, not a stereo pair (Plaits OUT / AUX, Rings ODD / EVEN), gets an “A > B” knob, 0–100 %, named for its own outputs, and Spread, −100 % to +100 % (negative swaps left and right), both on the last page, with defaults that sound like the module; a blend that comes out quieter is level-matched, with no peak cap (overs are the user’s to turn down). One gain law for all: core/engine/OutputPair.h. Owner, 2026-12-21.'),
]
rules_never = [
    ('Parameter IDs', 'a row’s position is its ID: add at the end, never reorder or remove.'),
    ('Class IDs and state magics', 'PLTS, FRNG, FRFX, BEAD, BDFX, CLNS, CLFX never change.'),
    ('Stored meaning', 'if a stored value changes meaning, raise stateVersion and convert in migrateState.'),
    ('Engine role numbers', 'append only: the page and its tests set engines by number.'),
    ('Sound in a refactor', 'byte-identical to the 3051426 baseline, native and web. A change meant to change the sound is a design decision.'),
]
rules_code = [
    ('Layers', 'plug-in → core/vst → core/engine → core/params; params, engine and dsp know nothing about VST3 (the build enforces it).'),
    ('Into core/', 'when a second plug-in would otherwise copy it, not before.'),
    ('One source per fact', 'the page, tests and tools read the exported tables; if something is missing, add it to the export.'),
    ('Upstream', 'never edit third_party/; NI files keep their copyright and get a dated “Modified” line.'),
    ('Toolchain', 'zig exactly 0.17.1; Linux x86-64, glibc ≤ 2.35, no AVX/FMA (the Maschine+ Atom).'),
    ('The site', 'edit index.html in place, never regenerate it; Herbarium tokens; light only for now; Impeccable on site pages only.'),
]
rules_process = [
    ('Decisions', 'the owner’s words, verbatim and dated, at the bottom of design/owner.md first; then the spec or STANDARDS.md; then logged.'),
    ('The bit-identity gate', 'a refactor of plugins/ or web/ lands only when both harnesses report identical to the 3051426 baseline.'),
    ('Generated pages', 'a change to the code updates this site’s architecture and principles pages through their generator, or logs them as out of date.'),
    ('Parallel work', 'one git worktree and branch per builder, own ports and temp folders, then an integration branch.'),
    ('Keep records as you go', 'what landed → LOG.md; a new rule → STANDARDS.md; a new command → BUILDING.md; a problem found → BACKLOG.md; a review’s report → docs/reviews/. Same commit as the work.'),
    ('Commits', 'as the owner, no AI attribution.'),
    ('Landing and publishing', 'once reviewed, agents merge to main, push and publish the site without asking; they wait only for what needs the owner’s answer. NOTES.md files never go on the site.'),
]
def rulelist(rs):
    return gaps([f'<b>{E(a)}</b> <span>· {E(b)}</span>' for a, b in rs])
pr_ev = [
    ('Layout and layers', R('plugins/STRUCTURE.md', '## The layout')), ('Five files per folder', R('plugins/STRUCTURE.md', '**In a plug-in folder:**')),
    ('Adding a plug-in, end to end', R('plugins/STRUCTURE.md', '## Adding a plug-in')), ('Pattern: two different outputs', R('plugins/STRUCTURE.md', '### Two different outputs')), ('What never changes', R('plugins/STRUCTURE.md', '## What never changes')),
    ('Standards: code', R('docs/STANDARDS.md', '## 5. Code')), ('Standards: web and site', R('docs/STANDARDS.md', '## 6. The web build and the site')),
    ('Standards: records', R('docs/STANDARDS.md', '## 8. Commits, records, landing')),
    ('Process: team process is the skill’s', R('docs/PROCESS.md', 'currently **design-buds**')), ('Process: owner decisions', R('docs/PROCESS.md', '### Owner decisions')),
    ('Process: parallel builders', R('docs/PROCESS.md', '### Parallel builders')), ('Process: bit-identity gate', R('docs/PROCESS.md', '### The bit-identity gate')),
    ('Process: landing and publishing', R('docs/PROCESS.md', '### Landing and publishing')),
    ('Process: keeping records', R('docs/PROCESS.md', '### Keeping records as you go (every agent)')),
    ('Owner’s words on process docs', R('docs/PROCESS.md', 'Let’s just not pull in rules that would have a conflict like that')),
    ('Fresh-clone build steps', R('docs/BUILDING.md', '## Everything in one go')),
]
page('principles.body.html', ROOT / 'site/principles.html', {
    'LAYERS': chain('lf', 'Layers: a plug-in folder uses core, core uses upstream', layers_fig),
    'ADD': gaps([f'<b>{i + 1} · {E(a)}</b> <span>· {E(b)}</span>' for i, (a, b) in enumerate(add_steps)]),
    'NEVER': rulelist(rules_never), 'CODE': rulelist(rules_code), 'PATTERNS': rulelist(patterns), 'PROCESS': rulelist(rules_process),
    'EV': ev(pr_ev),
})
# The anchor check, after every page is built and before anything is written.
if MISSING:
    print('MISSING ANCHORS:', MISSING)
    sys.exit(1)
for out, html in PAGES:
    out.write_text(html)
    print('written', out.relative_to(ROOT), len(html.encode()), 'bytes')
for w in WARN:
    print('note (text may be tight):', w)
