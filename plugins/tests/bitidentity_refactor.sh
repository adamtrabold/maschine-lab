#!/bin/sh
# Refactor guard: the plug-ins must stay bit-identical to the build of commit 3051426.
#
#   tests/bitidentity_refactor.sh [new build dir] [baseline dir] [new page-1 build dir]
#
#   new build dir        CMake build dir of the default build      (default: out/maschine-plus)
#   baseline dir         reference corpus of 3051426                (default: /home/claude/baseline-3051426)
#   new page-1 build dir CMake build dir built with -DLAB_PAGE1_PATCH=ON (default: out/page1)
#
# A build dir is what the maschine-plus-zig preset makes: VST3/Release/*.vst3 and
# bin/Release/vst3render. Paths are relative to plugins/ (this script's parent) unless absolute.
#
# What it checks, each against the baseline, byte for byte:
#   1. Parameter tables, straight from each plug-in's own factory and IEditController (python
#      ctypes, no host code): class IDs, names, categories, vendor; every parameter in knob order
#      with its ID, titles, units, step count, default, flags and its display text and plain value
#      at 0 / .25 / .5 / .75 / 1 / default. Default and page-1 builds. Plus each bundle's
#      moduleinfo.json.
#   2. The render corpus: every case of the list below rendered with the new plug-ins and compared
#      with the baseline WAV (the file bytes, header included). Plates, Frings, Frings FX; host rates
#      44.1 / 48 / 96 kHz; odd block sizes; every engine, mode, model, polyphony, jack x source,
#      the performance controls, Random Mod (seeded with LAB_TEST_WANDER_SEED), host behaviours
#      (reactivate, event flush, note IDs, broken maxSamplesPerBlock, song-position jumps), the
#      Frings FX recovery guard (LAB_TEST_NAN_AT_BLOCK), and the page-1 build with every Patch.
#   3. State compatibility: the baseline's saved states (non-default values; plus hand-made older
#      ones: format version 1, and a v2 save without the newest rows) loaded into the new build:
#      the values it shows, the state it saves back (must be the same bytes) and the sound must
#      match the baseline; and a fresh save from the new build must equal the baseline's save.
#   4. Host check: a sample of cases rendered by the new build's own vst3render (the corpus is
#      rendered by the baseline's vst3render, so section 2 tests the plug-ins alone).
#   Rows appended by a later spec (new parameter IDs after the baseline's, never a moved one) are
#   the one allowed difference in sections 1 and 3: tests/appended_rows.py checks that a file
#   differs only by them, and that every loaded or saved one holds its default; each is listed.
#   Renders (sections 2 and 4, and every state's .wav) are compared byte for byte, except those
#   listed with their reason in tests/bitidentity_expected.txt (changes the owner asked for); each
#   is reported, and a listed one that comes out identical fails the run.
#   The baseline was captured under the names before the rename (Plaits, Rings, RingsFX; old class
#   IDs and state tags): tests/renamed.py maps its names, case IDs, file names, class IDs and each
#   saved state's tag (bytes 0-3) to the current ones, and nothing else (values, every other state
#   byte and samples are compared as they are).
# Exit status 0 = everything identical. Any difference is listed and makes it non-zero.
#
# CAPTURE=1 tests/bitidentity_refactor.sh <build> <baseline> <page-1 build>   writes the baseline
# corpus from that build instead (done once, from 3051426; it refuses to overwrite a corpus).
# JOBS=n renders n cases at a time (default 2).
set -u
export LAB_TEST_WANDER_SEED=12345
unset LAB_TEST_NAN_AT_BLOCK
export LC_ALL=C
here=$(cd "$(dirname "$0")/.." && pwd)
abs() { case $1 in /*) echo "$1";; *) echo "$here/$1";; esac; }
B=$(abs "${1:-out/maschine-plus}")
BASE=$(abs "${2:-/home/claude/baseline-3051426}")
B1=$(abs "${3:-out/page1}")
JOBS=${JOBS:-2}
CAPTURE=${CAPTURE:-0}
C=$BASE/corpus/native
IN=$BASE/inputs
MAP=$here/tests/renamed.py
PLUGINS="Plates Frings FringsFX"
# A capture runs on the 3051426 build, whose bundles and corpus files have the names before the
# rename: names() gives them the names of the build being run.
names() { if [ "$CAPTURE" = 1 ]; then python3 -I "$MAP" old; else cat; fi; }
BUNDLES=$(echo "$PLUGINS" | names)
start=$(date +%s)
status=0
fail() { echo "FAIL: $*"; status=1; }

for d in "$B/VST3/Release" "$B1/VST3/Release"; do
    for p in $BUNDLES; do [ -d "$d/$p.vst3" ] || { echo "missing $d/$p.vst3"; exit 2; }; done
done
if [ "$CAPTURE" = 1 ]; then
    [ -e "$C" ] && { echo "$C exists: refusing to overwrite a baseline corpus"; exit 2; }
    mkdir -p "$C/wav" "$C/params" "$C/states" "$BASE/bin" "$IN"
    cp "$B/bin/Release/vst3render" "$BASE/bin/vst3render"
    OUT=$C
else
    [ -d "$C/wav" ] || { echo "no baseline corpus in $C (see $BASE/README.md)"; exit 2; }
    T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
    OUT=$T; mkdir -p "$T/wav" "$T/params" "$T/states"
    # The baseline's text files under the current names (tests/renamed.py); binaries are read from
    # $C under the baseline's names.
    BT=$T/base; mkdir -p "$BT/params" "$BT/states"
    python3 -I "$MAP" text "$C/cases.txt" > "$BT/cases.txt"
    for f in "$C"/params/* "$C"/states/*.show; do
        rel=${f#"$C"/}; python3 -I "$MAP" text "$f" > "$BT/$(echo "$rel" | python3 -I "$MAP" new)"
    done
    for f in "$C"/states/*.state "$C"/states/*.resaved; do   # saved states: the tag only
        rel=${f#"$C"/}; python3 -I "$MAP" state "$f" "$BT/$(echo "$rel" | python3 -I "$MAP" new)" || exit 2
    done
fi
HOST=$BASE/bin/vst3render   # a fixed host for the corpus: section 2 then tests only the plug-ins
[ -x "$HOST" ] || { echo "missing $HOST"; exit 2; }

# ---------------------------------------------------------------- inputs (made once, at capture)
if [ "$CAPTURE" = 1 ]; then
python3 -I - "$IN" <<'EOF'
import math, random, struct, sys
d = sys.argv[1]
def wav(path, rate, frames):
    data = b''.join(struct.pack('<ff', l, r) for l, r in frames)
    hdr = b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 3, 2, rate, rate * 8, 8, 32) + b'data' + struct.pack('<I', len(data))
    open(path, 'wb').write(hdr + data)
for rate in (44100, 48000, 96000):
    random.seed(7); n = int(rate * 2.0); s = [0.0] * n
    for k in range(8):   # 8 decaying noise bursts, as tests/bitidentity_v14.sh
        at = int(rate * 0.25 * k)
        for i in range(int(rate * 0.03)):
            if at + i < n: s[at + i] += random.uniform(-0.5, 0.5) * (1 - i / (rate * 0.03))
    wav('%s/bursts%d.wav' % (d, rate), rate, [(v, v) for v in s])
    # stereo-different: a plucked-ish sawtooth on the left, bursts on the right
    wav('%s/stereo%d.wav' % (d, rate), rate, [(0.4 * (((i * 220 / rate) % 1) * 2 - 1) * math.exp(-3 * (i % (rate // 2)) / rate), s[i]) for i in range(n)])
    # a full-scale sine (the REVIEW4 hot-input case)
    wav('%s/sine%d.wav' % (d, rate), rate, [(math.sin(2 * math.pi * 220 * i / rate),) * 2 for i in range(n)])
# host input with NaN and infinities (REVIEW4: must not latch)
random.seed(9); rate = 48000; n = rate * 2
f = [(random.uniform(-0.3, 0.3),) * 2 if (i // 4800) % 3 == 0 else (0.0, 0.0) for i in range(n)]
for i in (12000, 12001, 30000): f[i] = (float('nan'), float('inf'))
f[50000] = (float('-inf'), float('nan'))
wav('%s/nan48000.wav' % d, rate, f)
EOF
fi
for f in bursts44100 bursts48000 bursts96000 stereo44100 stereo48000 stereo96000 sine44100 sine48000 sine96000 nan48000; do
    [ -s "$IN/$f.wav" ] || { echo "missing input $IN/$f.wav"; exit 2; }
done

# ---------------------------------------------------------------- 1. parameter tables
echo "== 1. Parameter tables, class IDs, moduleinfo.json"
cat > "$OUT/paramdump.py" <<'EOF'
# Dumps a VST3 module's classes and each class's parameter table through the plug-in's own
# factory and IEditController (ctypes; x86-64 Linux, non-COM UID byte order).
import ctypes, struct, sys
lib = ctypes.CDLL(sys.argv[1], mode=ctypes.RTLD_LOCAL)
lib.ModuleEntry.argtypes = [ctypes.c_void_p]; lib.ModuleEntry.restype = ctypes.c_bool
lib.ModuleExit.restype = ctypes.c_bool; lib.GetPluginFactory.restype = ctypes.c_void_p
assert lib.ModuleEntry(ctypes.c_void_p(lib._handle)), 'ModuleEntry failed'
P = ctypes.c_void_p
def vfn(obj, index, restype, *argtypes):
    vtbl = ctypes.cast(ctypes.cast(obj, ctypes.POINTER(P))[0], ctypes.POINTER(P))
    return ctypes.CFUNCTYPE(restype, P, *argtypes)(vtbl[index])
def uid(*w): return struct.pack('>IIII', *w)
IID_IEditController = uid(0xDCD7BBE3, 0x7742448D, 0xA874AACC, 0x979C759E)
IID_IComponent = uid(0xE831FF31, 0xF2D54301, 0x928EBBEE, 0x25697802)
class PClassInfo(ctypes.Structure):
    _fields_ = [('cid', ctypes.c_ubyte * 16), ('cardinality', ctypes.c_int32), ('category', ctypes.c_char * 32), ('name', ctypes.c_char * 64)]
class PFactoryInfo(ctypes.Structure):
    _fields_ = [('vendor', ctypes.c_char * 64), ('url', ctypes.c_char * 256), ('email', ctypes.c_char * 128), ('flags', ctypes.c_int32)]
class ParameterInfo(ctypes.Structure):
    _fields_ = [('id', ctypes.c_uint32), ('title', ctypes.c_uint16 * 128), ('shortTitle', ctypes.c_uint16 * 128),
                ('units', ctypes.c_uint16 * 128), ('stepCount', ctypes.c_int32), ('defaultNormalizedValue', ctypes.c_double),
                ('unitId', ctypes.c_int32), ('flags', ctypes.c_int32)]
def s16(a):
    out = []
    for c in a:
        if not c: break
        out.append(chr(c))
    return ''.join(out)
f = P(lib.GetPluginFactory())
fi = PFactoryInfo(); vfn(f, 3, ctypes.c_int32, ctypes.POINTER(PFactoryInfo))(f, ctypes.byref(fi))
print('factory vendor=%r url=%r email=%r flags=%d' % (fi.vendor, fi.url, fi.email, fi.flags))
for i in range(vfn(f, 4, ctypes.c_int32)(f)):
    ci = PClassInfo(); vfn(f, 5, ctypes.c_int32, ctypes.c_int32, ctypes.POINTER(PClassInfo))(f, i, ctypes.byref(ci))
    print('class %d cid=%s cardinality=%d category=%r name=%r' % (i, bytes(ci.cid).hex().upper(), ci.cardinality, ci.category, ci.name))
    if ci.category != b'Audio Module Class':
        continue
    obj = P()
    r = vfn(f, 6, ctypes.c_int32, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(P))(f, bytes(ci.cid), IID_IComponent, ctypes.byref(obj))
    assert r == 0 and obj.value, 'createInstance failed'
    ec = P()
    r = vfn(obj, 0, ctypes.c_int32, ctypes.c_char_p, ctypes.POINTER(P))(obj, IID_IEditController, ctypes.byref(ec))
    assert r == 0 and ec.value, 'no IEditController'
    assert vfn(obj, 3, ctypes.c_int32, P)(obj, None) == 0, 'initialize failed'
    count = vfn(ec, 8, ctypes.c_int32)(ec)
    print('  parameters %d (index = knob order)' % count)
    for k in range(count):
        pi = ParameterInfo(); vfn(ec, 9, ctypes.c_int32, ctypes.c_int32, ctypes.POINTER(ParameterInfo))(ec, k, ctypes.byref(pi))
        txt = []
        for v in (0.0, 0.25, 0.5, 0.75, 1.0, pi.defaultNormalizedValue):
            buf = (ctypes.c_uint16 * 128)()
            vfn(ec, 10, ctypes.c_int32, ctypes.c_uint32, ctypes.c_double, ctypes.POINTER(ctypes.c_uint16 * 128))(ec, pi.id, v, ctypes.byref(buf))
            plain = vfn(ec, 12, ctypes.c_double, ctypes.c_uint32, ctypes.c_double)(ec, pi.id, v)
            txt.append('%s|%r' % (s16(buf), plain))
        print('  %2d id=%u title=%r short=%r units=%r steps=%d default=%r unit=%d flags=%d display(0,.25,.5,.75,1,def)=%s' % (
            k, pi.id, s16(pi.title), s16(pi.shortTitle), s16(pi.units), pi.stepCount, pi.defaultNormalizedValue,
            pi.unitId, pi.flags, ' ; '.join(txt)))
    vfn(obj, 4, ctypes.c_int32)(obj)
    vfn(ec, 2, ctypes.c_uint32)(ec); vfn(obj, 2, ctypes.c_uint32)(obj)
lib.ModuleExit()
EOF
pt_same=0; pt_diff=0
APPENDED=$here/tests/appended_rows.py
appended=0   # files that differ only by appended rows at their defaults (appended_rows.py)
EXPECTED_FILE=$here/tests/bitidentity_expected.txt
expected=0   # renders that differ as tests/bitidentity_expected.txt says they may
reason() { grep -v '^#' "$EXPECTED_FILE" | awk -v id="$1" '$1 == id { $1 = ""; sub(/^ /, ""); print; f = 1 } END { exit !f }'; }
for build in std page1; do
    V=$B/VST3/Release; [ $build = page1 ] && V=$B1/VST3/Release
    for p in $BUNDLES; do
        python3 -I "$OUT/paramdump.py" "$V/$p.vst3/Contents/x86_64-linux/$p.so" > "$OUT/params/$p-$build.txt" 2>&1 || fail "param dump $p ($build)"
        cp "$V/$p.vst3/Contents/Resources/moduleinfo.json" "$OUT/params/$p-$build.moduleinfo.json" 2>/dev/null || fail "no moduleinfo.json: $p ($build)"
        [ "$CAPTURE" = 1 ] && continue
        for f in "$p-$build.txt" "$p-$build.moduleinfo.json"; do
            if cmp -s "$BT/params/$f" "$OUT/params/$f"; then pt_same=$((pt_same + 1))
            elif [ "${f%.txt}" != "$f" ] && msg=$(python3 -I "$APPENDED" table "$BT/params/$f" "$OUT/params/$f"); then
                pt_same=$((pt_same + 1)); appended=$((appended + 1)); echo "params/$f: identical but for rows $msg"
            else pt_diff=$((pt_diff + 1)); fail "params/$f differs:"; diff "$BT/params/$f" "$OUT/params/$f" | head -20; fi
        done
    done
done
[ "$CAPTURE" = 1 ] || echo "parameter tables + moduleinfo: $pt_same identical, $pt_diff different (of 12)"

# ---------------------------------------------------------------- 2. the corpus
# One case per line: id build plugin [env:VAR=value ...] vst3render options...
# build = std | page1. Values are VST3 normalized values (row index = parameter ID; see the
# *Params.h tables and design/params-spec.md). @IN@ is the inputs dir.
python3 -I - > "$OUT/cases.txt" <<'EOF'
import math
cases = []
def n(x): return ('%.10f' % x).rstrip('0').rstrip('.') if x not in (0, 1) else str(int(x))
def add(area, plugin, args, build='std', env=''):
    # one line, single spaces, no trailing blank (xargs -L joins a line that ends in a blank)
    cases.append(' '.join(('%s-%03d %s %s %s %s' % (area, sum(c.startswith(area + '-') for c in cases), build, plugin, env, args)).split()))
def prm(d): return '--params ' + ','.join('%s=%s' % (k, n(v) if isinstance(v, float) or isinstance(v, int) else v) for k, v in d.items())
def rate_hz(f): return 0.5 + 0.5 * math.log(f / 0.02) / math.log(1000)   # jack Rate, right half (Hz)
ALL_PERF = '65536=0.85@0.3,65537=0.7@0.2,65538=0.6@0.4'
N3 = '--notes 48:0:0.5:1,55:0.15:0.5:0.6,60:0.3:0.4:0.3'
PRESS = '--pressure 48:0.25:0.8,55:0.35:0.5'

# ---- Plates: params 0 Engine (/23) 1 Harm 2 Timbre 3 Morph 4 Mode (/3) 5 Decay 6 Timbre Env 7 Morph Env
# 8 Colour 9 Pitch Env 10 Voices (/5) 11 Velocity 12 Pressure 13 Out>Aux 14 Tune 15 Bend 16 Glide
# 17-21 Random Mod 22-25 ADSR 26 Pitch (/73) 27 Note Base (/127) 28 LFO Phase, jacks 29+4j (Src/7, Amt, Shape/6, Rate)
# jack order: Timbre, Morph, Harmonics, FM, Model, Level
base = {1: .3, 2: .6, 3: .4}
for e in range(24):
    for m in range(4):
        add('plates-engine-mode-48k', 'Plates', '--rate 48000 --block 128 --seconds 1 %s %s' % (prm({0: e / 23, 4: m / 3, **base}), N3))
for e in range(24):
    add('plates-engine-44k', 'Plates', '--rate 44100 --block 100 --seconds 1 %s %s' % (prm({0: e / 23, 4: 1 / 3, **base}), N3))
    add('plates-engine-96k', 'Plates', '--rate 96000 --block 333 --seconds 0.8 %s %s' % (prm({0: e / 23, 4: 0, **base}), N3))
for v in range(6):
    for e in (8, 20):
        g = {16: 0.15} if v < 2 else {}
        add('plates-voices', 'Plates', '--rate 48000 --block 128 --seconds 1.5 %s --notes 48:0:0.6:1,52:0.1:0.6:0.8,55:0.2:0.6:0.7,59:0.3:0.6:0.9,62:0.4:0.6:0.5,64:0.5:0.6:1,48:0.9:0.3:0.4,72:1.0:0.4:1' % prm({0: e / 23, 10: v / 5, **g}))
for e in (0, 8, 11, 15, 21, 14):
    add('plates-knobs', 'Plates', '--rate 44100 --block 128 --seconds 1.2 %s %s' % (prm({0: e / 23, 1: .7, 2: .2, 3: .9, 5: .8, 6: .9, 7: .2, 8: .9, 9: .75, 11: .4, 13: .6, 14: .75, 15: 7 / 24}), N3))
    add('plates-adsr', 'Plates', '--rate 48000 --block 64 --seconds 1.5 %s %s' % (prm({0: e / 23, 4: 1, 22: .3, 23: .55, 24: .4, 25: .6, 5: .1}), N3))
    add('plates-perf', 'Plates', '--rate 48000 --block 128 --seconds 1.2 --params 0=%s,12=0.2,15=0.5,4=0.3333333333,%s %s %s' % (n(e / 23), ALL_PERF, N3, PRESS))
for e in (6, 7, 14):   # chord engines: the strip steps chords
    add('plates-strip-chords', 'Plates', '--rate 44100 --block 128 --seconds 1.2 --params 0=%s,65537=0.1@0.1,65537=0.6@0.5,65537=1@0.8 --notes 48:0:1:1' % n(e / 23))
for pitch in (0, 25, 49, 73):
    add('plates-pitch-notebase', 'Plates', '--rate 48000 --block 128 --seconds 1 %s --notes 36:0:0.3:1,60:0.4:0.3:1,61:0.7:0.2:1' % prm({0: 21 / 23, 26: pitch / 73, 27: 36 / 127, 41: 3 / 7, 42: 1.0, 45: 3 / 7, 46: 1.0}))
for j in range(6):
    for s in range(1, 8):
        p = {0: (0 if j == 4 else 8) / 23, 4: 1 / 3, 29 + 4 * j: s / 7, 30 + 4 * j: .85, 31 + 4 * j: (s % 7) / 6, 32 + 4 * j: rate_hz(3 + s)}
        if s == 2 and j % 2: p[28] = 1   # LFO Phase Note
        add('plates-jacks', 'Plates', '--rate 48000 --block 128 --seconds 1.2 --params %s,%s %s %s' % (prm(p).split(' ')[1], ALL_PERF, N3, PRESS))
    p = {0: 8 / 23, 4: 1 / 3, 29 + 4 * j: 2 / 7, 30 + 4 * j: .1, 31 + 4 * j: 4 / 6, 32 + 4 * j: .2}   # negative Amt, synced-free rate
    add('plates-jacks', 'Plates', '--rate 44100 --block 128 --seconds 1.2 %s %s' % (prm(p), N3))
    p = {0: 8 / 23, 4: 1 / 3, 29 + 4 * j: 2 / 7, 30 + 4 * j: .7, 31 + 4 * j: 1 / 6, 32 + 4 * j: .3}   # LFO synced to tempo
    add('plates-jacks', 'Plates', '--rate 48000 --block 128 --seconds 1.5 --tempo 132 --play-from 0 %s %s' % (prm(p), N3))
for clk, extra in ((0, '--tempo 120 --play-from 0'), (0, '--tempo 97'), (0, '--tempo 140 --play-from 3.5 --jump 0.7:0'), (0, '--tempo 120 --play-from 0 --no-position'),
                   (0.5, ''), (1, '')):
    for steps in (0, .5, 1):
        add('plates-random-mod', 'Plates', '--rate 48000 --block 128 --seconds 1.5 %s %s %s' % (extra, prm({0: 2 / 23, 17: .8, 18: clk, 19: 11 / 16, 20: .7, 21: steps}), N3))
for rate, blk in ((44100, 1), (44100, 7), (48000, 17), (96000, 255), (44100, 1000), (96000, 4096), (48000, 31)):
    sec = 0.3 if blk == 1 else 1
    add('plates-blocks', 'Plates', '--rate %d --block %d --seconds %s %s %s' % (rate, blk, sec, prm({0: 10 / 23, 10: .6, 17: .5, 18: .5}), N3))
add('plates-host', 'Plates', '--rate 48000 --block 256 --seconds 1.2 --flush-events %s %s' % (prm({0: 8 / 23}), N3))
add('plates-host', 'Plates', '--rate 48000 --block 512 --announce 64 --seconds 1.2 %s %s' % (prm({0: 8 / 23}), N3))
add('plates-host', 'Plates', '--rate 44100 --block 128 --seconds 1.2 --reactivate 0.4 %s %s' % (prm({0: 15 / 23, 10: 1}), N3))
add('plates-host', 'Plates', '--rate 48000 --block 128 --seconds 1.2 --note-ids %s --notes 48:0:0.5:1,48:0.1:0.5:0.5,48:0.2:0.2:0.8 --pressure 48:0.15:0.9' % prm({0: 8 / 23, 10: 1, 12: 1.0}))
add('plates-host', 'Plates', '--rate 48000 --block 128 --seconds 1.2 --params 0=0.3478260870,1=0.2@0.1,2=0.9@0.3,3=0.1@0.5,0=0.5@0.6 %s' % N3)

# ---- Frings: 0 Model (/11) 1 Structure 2 Brightness 3 Damping 4 Position 5 Polyphony ((n-1)/3) 6 Velocity 7 Pressure
# 8 Vel Target (/2) 9 Tune ((st+24)/48) 10 Bend 11-15 Random Mod 16 Clip 17-20 ADSR 21 Pitch 22 Note Base 23 LFO Phase,
# jacks 24+4j (Src/7) order Structure, Brightness, Damping, Position, FM
RN = '--notes 48:0:0.2:1,55:0.05:0.2:0.7,60:0.1:0.2:0.5,48:0.6:0.2:1,67:0.9:0.3:0.8'
for m in range(12):
    for poly in (1, 2, 3, 4):
        add('frings-model-poly-48k', 'Frings', '--rate 48000 --block 128 --seconds 1.5 %s %s' % (prm({0: m / 11, 5: (poly - 1) / 3}), RN))
    add('frings-model-44k', 'Frings', '--rate 44100 --block 100 --seconds 1.2 %s %s' % (prm({0: m / 11}), RN))
    add('frings-model-96k', 'Frings', '--rate 96000 --block 333 --seconds 1 %s %s' % (prm({0: m / 11}), RN))
    add('frings-knobs', 'Frings', '--rate 48000 --block 64 --seconds 1.5 %s %s' % (prm({0: m / 11, 1: .8, 2: .3, 3: .9, 4: .6, 6: .9, 9: 31 / 48, 10: 5 / 24, 16: 0}), RN))
for m in (0, 2, 3, 6, 9):
    for vt in range(3):
        add('frings-vel-target', 'Frings', '--rate 48000 --block 128 --seconds 1.2 %s --notes 48:0:0.2:1,48:0.4:0.2:0.3,55:0.8:0.2:0.6' % prm({0: m / 11, 8: vt / 2, 6: 1.0}))
for m in (0, 1, 2, 4, 5, 7):
    add('frings-perf', 'Frings', '--rate 48000 --block 128 --seconds 1.5 --params 0=%s,7=0.9,10=0.25,%s %s %s' % (n(m / 11), ALL_PERF, RN, PRESS))
    add('frings-strip', 'Frings', '--rate 44100 --block 128 --seconds 1.2 --params 0=%s,65537=0.2@0.1,65537=0.9@0.5 --notes 48:0:0.2:1,48:0.4:0.2:1,52:0.8:0.2:1' % n(m / 11))
for pitch in (0, 25, 61):
    add('frings-pitch-notebase', 'Frings', '--rate 48000 --block 128 --seconds 1.2 %s --notes 36:0:0.2:1,40:0.4:0.2:1,72:0.8:0.2:1' % prm({0: 2 / 11, 21: pitch / 73, 22: 36 / 127, 24: 3 / 7, 25: .9}))
for j in range(5):
    for s in range(1, 8):
        p = {0: 2 / 11, 24 + 4 * j: s / 7, 25 + 4 * j: .85, 26 + 4 * j: (s % 7) / 6, 27 + 4 * j: rate_hz(2 + s)}
        if s == 2 and j % 2: p[23] = 1
        add('frings-jacks', 'Frings', '--rate 48000 --block 128 --seconds 1.5 --params %s,%s %s %s' % (prm(p).split(' ')[1], ALL_PERF, RN, PRESS))
    add('frings-jacks', 'Frings', '--rate 44100 --block 128 --seconds 1.5 --tempo 110 --play-from 0 %s %s' % (prm({0: 0, 24 + 4 * j: 2 / 7, 25 + 4 * j: .1, 26 + 4 * j: 4 / 6, 27 + 4 * j: .3}), RN))
add('frings-adsr', 'Frings', '--rate 48000 --block 128 --seconds 1.5 %s %s' % (prm({0: 3 / 11, 17: .4, 18: .5, 19: .3, 20: .5, 40: 1 / 7, 41: .9, 28: 1 / 7, 29: .2}), RN))
for clk, extra in ((0, '--tempo 120 --play-from 0'), (0, '--tempo 90'), (0, '--tempo 120 --play-from 1 --jump 0.6:8'), (.5, ''), (1, '')):
    for steps in (0, 1):
        add('frings-random-mod', 'Frings', '--rate 48000 --block 128 --seconds 1.5 %s %s %s' % (extra, prm({0: 1 / 11, 11: .9, 12: clk, 13: 5 / 16, 14: .8, 15: steps}), RN))
for rate, blk in ((44100, 1), (48000, 13), (96000, 1001), (44100, 4096)):
    add('frings-blocks', 'Frings', '--rate %d --block %d --seconds %s %s %s' % (rate, blk, .3 if blk == 1 else 1, prm({0: 4 / 11, 5: 1}), RN))
add('frings-host', 'Frings', '--rate 48000 --block 256 --seconds 1.2 --flush-events %s %s' % (prm({0: 0}), RN))
add('frings-host', 'Frings', '--rate 44100 --block 128 --seconds 1.5 --reactivate 0.5 %s %s' % (prm({0: 8 / 11, 5: 1}), RN))
add('frings-host', 'Frings', '--rate 48000 --block 128 --seconds 1.2 --note-ids %s %s %s' % (prm({0: 2 / 11, 7: 1.0}), RN, PRESS))
add('frings-host', 'Frings', '--rate 48000 --block 512 --announce 32 --seconds 1.2 %s %s' % (prm({0: 3 / 11}), RN))
add('frings-guard', 'Frings', '--rate 48000 --block 128 --seconds 1.2 %s %s' % (prm({0: 3 / 11}), RN), env='env:LAB_TEST_NAN_AT_BLOCK=30')

# ---- Frings FX: 0 Model (/5) 1-4 as Frings 5 Note ((n-12)/60) 6 Input ((dB+24)/48) 7 Mix 8 Polyphony 9 Fine ((c+100)/200)
# 10 Bend 11-15 Random Mod 16 Clip 17 Strum (/2) 18 Strum Rate 19-22 ADSR 23 LFO Phase, jacks 24+4j (Src/8), 44 Pitch Hold
def fx(area, rate, p, extra='', blk=128, sec=2, src='bursts', env=''):
    add(area, 'FringsFX', '--rate %d --block %d --seconds %s --in @IN@/%s%d.wav %s %s' % (rate, blk, sec, src, rate, prm(p), extra), env=env)
for m in range(6):
    for rate, blk in ((44100, 100), (48000, 128), (96000, 333)):
        fx('fx-model-rate', rate, {0: m / 5}, blk=blk)
    for db in (-24, -6, 6, 12, 24):
        fx('fx-input-gain', 48000, {0: m / 5, 6: (db + 24) / 48}, src='sine' if db >= 12 else 'bursts')
    fx('fx-knobs', 44100, {0: m / 5, 1: .7, 2: .8, 3: .2, 4: .9, 5: 40 / 60, 7: .6, 8: 1, 9: .8, 10: .5, 16: 0})
    for hold in (0, 1):
        fx('fx-midi-pitch-hold', 48000, {0: m / 5, 8: 1 / 3, 44: hold}, '--notes 48:0.1:0.2:1,55:0.5:0.1:1,60:0.5:0.2:0.5,43:1.2:0.6:0.8')
    fx('fx-midi-44k', 44100, {0: m / 5, 44: 0}, '--notes 48:0.1:0.2:1,62:0.9:0.3:0.6')
for mix in (0, .3, .7):
    for rate in (44100, 48000, 96000):
        fx('fx-mix', rate, {0: 2 / 5, 7: mix})
for poly in range(4):
    fx('fx-poly-note', 48000, {0: 1 / 5, 8: poly / 3, 5: (24 + 7 * poly) / 60, 9: .3})
for st in range(3):
    for r in (.1, .6):
        fx('fx-strum', 48000, {0: 0, 17: st / 2, 18: r}, '--tempo 120 --play-from 0' if st == 1 and r > .5 else '')
for j in range(5):
    for s in range(1, 9):
        p = {0: 2 / 5, 8: 1 / 3, 24 + 4 * j: s / 8, 25 + 4 * j: .85, 26 + 4 * j: (s % 7) / 6, 27 + 4 * j: rate_hz(2 + s)}
        if s == 2 and j % 2: p[23] = 1
        fx('fx-jacks', 48000, p, '--params %s --notes 48:0.1:0.3:1,55:0.9:0.3:0.6 %s' % (ALL_PERF, PRESS))
fx('fx-adsr', 48000, {0: 3 / 5, 19: .4, 20: .5, 21: .3, 22: .5, 40: 1 / 8, 41: .9}, '--notes 60:0.3:0.4:1')
for clk, extra in ((0, '--tempo 128 --play-from 2'), (.5, ''), (1, '--notes 48:0.1:0.2:1,50:1:0.2:1')):
    fx('fx-random-mod', 48000, {0: 0, 11: 1, 12: clk, 13: 11 / 16, 14: .7, 15: .5}, extra)
fx('fx-stereo', 48000, {0: 5 / 5, 7: .5}, src='stereo')
fx('fx-stereo', 44100, {0: 4 / 5, 7: .8}, src='stereo')
fx('fx-stereo', 48000, {0: 0, 7: .5}, '--mono-in', src='stereo')
fx('fx-stereo', 96000, {0: 2 / 5, 7: .5}, '--mono-in', src='stereo')
for rate, blk in ((44100, 1), (48000, 17), (96000, 999), (44100, 4096)):
    fx('fx-blocks', rate, {0: 3 / 5, 7: .7}, blk=blk, sec=.3 if blk == 1 else 1.5)
fx('fx-host', 48000, {0: 1 / 5}, '--flush-events --notes 48:0.1:0.2:1', blk=256)
fx('fx-host', 44100, {0: 1 / 5}, '--reactivate 0.6 --notes 48:0.1:0.2:1')
fx('fx-host', 48000, {0: 1 / 5}, '--announce 64', blk=512)
fx('fx-guard', 48000, {0: 3 / 5, 6: 1, 3: 0}, src='sine')
fx('fx-guard', 48000, {0: 0, 7: .5}, src='nan')
fx('fx-guard', 48000, {0: 2 / 5}, env='env:LAB_TEST_NAN_AT_BLOCK=40')
fx('fx-guard', 44100, {0: 4 / 5, 7: .5}, env='env:LAB_TEST_NAN_AT_BLOCK=10')

# ---- page-1 build (-DLAB_PAGE1_PATCH=ON): Patch = id 53 (Plates), 44 (Frings), 45 (Frings FX)
for k in range(14):
    add('page1-plates', 'Plates', '--rate 48000 --block 128 --seconds 1.2 --params 0=0.3478260870,53=%s,65537=0.6@0.3 %s %s' % (n(k / 13), N3, PRESS), build='page1')
for k in range(6):
    add('page1-frings', 'Frings', '--rate 48000 --block 128 --seconds 1.2 --params 0=0.1818181818,44=%s,65537=0.6@0.3 %s' % (n(k / 5), RN), build='page1')
for k in range(8):
    add('page1-fx', 'FringsFX', '--rate 48000 --block 128 --seconds 1.5 --in @IN@/bursts48000.wav --params 45=%s --notes 48:0.6:0.2:1' % n(k / 7), build='page1')
add('page1-plates', 'Plates', '--rate 44100 --block 128 --seconds 1 %s' % N3, build='page1')
add('page1-frings', 'Frings', '--rate 44100 --block 128 --seconds 1 %s' % RN, build='page1')
add('page1-fx', 'FringsFX', '--rate 44100 --block 128 --seconds 1 --in @IN@/bursts44100.wav --params 44=0 --notes 48:0.3:0.2:1', build='page1')
print('\n'.join(cases))
EOF
if [ "$CAPTURE" = 1 ]; then names < "$OUT/cases.txt" > "$OUT/cases.tmp" && mv "$OUT/cases.tmp" "$OUT/cases.txt"
else cmp -s "$BT/cases.txt" "$OUT/cases.txt" || fail "the case list differs from the baseline's (cases.txt): the harness changed after capture"; fi
# Each case's ID in the baseline corpus, then the case: "baseline-id id build plugin ...".
cut -d' ' -f1 "$OUT/cases.txt" | python3 -I "$MAP" old > "$OUT/baseids.txt"
paste -d' ' "$OUT/baseids.txt" "$OUT/cases.txt" > "$OUT/pairs.txt"
total=$(wc -l < "$OUT/cases.txt")
echo "== 2. Render corpus: $total cases (JOBS=$JOBS)"
# The page-1 corpus needs the patch counts this list assumes: 14 / 6 / 8.
for pc in $(echo "Plates:53:13 Frings:44:5 FringsFX:45:7" | names); do
    p=${pc%%:*}; rest=${pc#*:}; id=${rest%%:*}; steps=${rest#*:}
    grep -q " id=$id title='Patch' .* steps=$steps " "$OUT/params/$p-page1.txt" || fail "$p page-1 Patch is not id $id with $steps steps"
done
cat > "$OUT/one.sh" <<'EOF'
# one case: id build plugin [env:VAR=value ...] options...   (env: HOST V_std V_page1 IN DEST)
id=$1; build=$2; plugin=$3; shift 3
envs=""
while [ $# -gt 0 ]; do case $1 in env:*) envs="$envs ${1#env:}"; shift;; *) break;; esac; done
eval "V=\$V_$build"
args=$(printf '%s\n' "$*" | sed "s|@IN@|$IN|g")
# shellcheck disable=SC2086
env $envs "$HOST" --plugin "$V/$plugin.vst3" $args --out "$DEST/$id.wav" >/dev/null 2>"$DEST/$id.err"
echo $? > "$DEST/$id.rc"
EOF
render_all() {   # host, std dir, page1 dir, dest, case file
    HOST=$1 V_std=$2 V_page1=$3 DEST=$4 IN=$IN xargs -P "$JOBS" -L 1 sh "$OUT/one.sh" < "$5"
}
render_all "$HOST" "$B/VST3/Release" "$B1/VST3/Release" "$OUT/wav" "$OUT/cases.txt"
same=0; diff=0
summary=$(mktemp)
while read -r bid id rest; do
    area=${id%-*}
    rc=$(cat "$OUT/wav/$id.rc")
    if [ "$CAPTURE" = 1 ]; then
        [ -s "$OUT/wav/$id.wav" ] || fail "capture: $id did not render: $(head -c 300 "$OUT/wav/$id.err")"
        [ "$rc" = 0 ] || [ "$rc" = 2 ] || fail "capture: $id exit $rc"
        echo "$area" >> "$summary"; continue
    fi
    if [ -s "$OUT/wav/$id.wav" ] && cmp -s "$C/wav/$bid.wav" "$OUT/wav/$id.wav" && [ "$rc" = "$(cat "$C/wav/$bid.rc")" ]; then
        same=$((same + 1)); echo "$area same" >> "$summary"
        reason "$id" >/dev/null && fail "$id is listed as expected to differ but is identical (tests/bitidentity_expected.txt)"
    elif [ -s "$OUT/wav/$id.wav" ] && [ "$rc" = "$(cat "$C/wav/$bid.rc")" ] && why=$(reason "$id"); then
        expected=$((expected + 1)); echo "$area expected" >> "$summary"
        echo "differs as expected: $id ($why)"
    else
        diff=$((diff + 1)); echo "$area diff" >> "$summary"
        echo "DIFFERS: $id $rest (exit $rc, baseline $(cat "$C/wav/$bid.rc"))"
        head -c 300 "$OUT/wav/$id.err"
        status=1
    fi
done < "$OUT/pairs.txt"
if [ "$CAPTURE" = 1 ]; then
    echo "captured, by area:"; sort "$summary" | uniq -c
    rm -f "$OUT"/wav/*.err
else
    echo "by area (identical / different):"
    cut -d' ' -f1 "$summary" | sort -u | while read -r a; do
        printf '  %-28s %4d / %d\n' "$a" "$(grep -c "^$a same" "$summary")" "$(grep -c "^$a diff" "$summary")"
    done
    echo "corpus: $same identical, $diff different, $expected differing as expected (of $total)"
fi
rm -f "$summary"

# ---------------------------------------------------------------- 3. state compatibility
echo "== 3. State compatibility"
# Non-default values for every plug-in (default and page-1 build), saved by the baseline.
python3 -I - > "$OUT/statecases.txt" <<'EOF'
p = 'Plates 0=0.6086956522,1=0.7,2=0.2,3=0.9,4=1,5=0.8,6=0.9,7=0.2,8=0.9,9=0.75,10=0.6,11=0.4,12=0.2,13=0.6,14=0.75,15=0.2916666667,16=0.1,17=0.5,18=0.5,19=0.6875,20=0.7,21=0.4,22=0.3,23=0.55,24=0.4,25=0.6,26=0.3424657534,27=0.2834645669,28=1,29=0.2857142857,30=0.85,31=0.5,32=0.7,45=0.4285714286,46=1,49=0.2857142857,50=0.8,51=0.6666666667,52=0.8'
r = 'Frings 0=0.6363636364,1=0.8,2=0.3,3=0.9,4=0.6,5=1,6=0.9,7=0.9,8=0.5,9=0.6458333333,10=0.2083333333,11=0.9,12=0.5,13=0.3125,14=0.8,15=1,16=0,17=0.4,18=0.5,19=0.3,20=0.5,21=0,22=0.2834645669,23=1,28=0.2857142857,29=0.85,30=0.6666666667,31=0.6,40=0.1428571429,41=0.9'
f = 'FringsFX 0=0.6,1=0.7,2=0.8,3=0.2,4=0.9,5=0.6666666667,6=0.6,7=0.6,8=1,9=0.8,10=0.5,11=1,12=0.5,13=0.6875,14=0.7,15=0.5,16=0,17=0.5,18=0.6,19=0.4,20=0.5,21=0.3,22=0.5,23=1,24=1,25=0.85,26=0.3333333333,27=0.6,44=0'
for build, extra in (('std', ('', '', '')), ('page1', (',53=0.5384615385', ',44=0.6', ',45=0.7142857143'))):
    for line, x in zip((p, r, f), extra):
        print(build, line + x)
EOF
names < "$OUT/statecases.txt" > "$OUT/statecases.tmp" && mv "$OUT/statecases.tmp" "$OUT/statecases.txt"
while read -r build plugin params; do
    V=$B/VST3/Release; [ "$build" = page1 ] && V=$B1/VST3/Release
    in=""; case $plugin in *FX) in="--in $IN/bursts48000.wav";; esac
    notes="--notes 48:0:0.4:1,55:0.2:0.4:0.7,60:0.5:0.4:0.9"
    k=$plugin-$build; bk=$(echo "$k" | python3 -I "$MAP" old)
    # the save: same params, same save (the state format and every value are unchanged)
    "$HOST" --rate 48000 --block 128 --seconds 0.1 $in --plugin "$V/$plugin.vst3" --params "$params" --state-out "$OUT/states/$k.state" --out "$OUT/states/x.wav" >/dev/null 2>&1 || fail "state save $k"
    if [ "$CAPTURE" != 1 ]; then
        if cmp -s "$BT/states/$k.state" "$OUT/states/$k.state"; then
            echo "$k: a new save with the same values = the baseline's save (bytes)"
        elif msg=$(python3 -I "$APPENDED" state "$BT/states/$k.state" "$OUT/states/$k.state" "$OUT/params/$plugin-$build.txt"); then
            appended=$((appended + 1)); echo "$k: a new save = the baseline's save, plus rows $msg"
        else
            fail "$k: the new build saves different bytes ($msg)"
        fi
    fi
done < "$OUT/statecases.txt"
if [ "$CAPTURE" = 1 ]; then
    # Hand-made older saves, from the baseline's: version 1 with only the v1.0 rows (Plates: a chord
    # engine, so the chord remap runs), and a version-2 save without the newest rows.
    python3 -I - "$C/states" $BUNDLES <<'EOF'
import struct, sys
d = sys.argv[1]; instrument = sys.argv[2]
def rd(path):
    b = open(path, 'rb').read(); magic, ver, n = b[:4], *struct.unpack('<II', b[4:12])
    return magic, ver, [struct.unpack('<Id', b[12 + 12 * k:24 + 12 * k]) for k in range(n)]
def wr(path, magic, ver, entries):
    open(path, 'wb').write(magic + struct.pack('<II', ver, len(entries)) + b''.join(struct.pack('<Id', i, v) for i, v in entries))
for p, v1rows, v2rows in zip(sys.argv[2:5], (17, 11, 11), (29, 24, 44)):
    magic, ver, e = rd('%s/%s-std.state' % (d, p))
    e = [(i, v) for i, v in e]
    if p == instrument: e[0] = (0, 14 / 1023); e[1] = (1, 0.55)   # Chords (List rows are saved as stable ID / 1023), an old-table chord
    wr('%s/%s-v1.state' % (d, p), magic, 1, e[:v1rows])
    wr('%s/%s-v2short.state' % (d, p), magic, ver, e[:v2rows])
EOF
fi
for st in "$C"/states/*.state; do
    bk=$(basename "$st" .state)
    if [ "$CAPTURE" = 1 ]; then k=$bk; else k=$(echo "$bk" | python3 -I "$MAP" new); fi
    plugin=${k%%-*}; kind=${k#*-}
    [ "$CAPTURE" = 1 ] || st=$BT/states/$k.state   # the baseline's save with the current tag
    V=$B/VST3/Release; [ "$kind" = page1 ] && V=$B1/VST3/Release
    in=""; case $plugin in *FX) in="--in $IN/bursts48000.wav";; esac
    notes="--notes 48:0:0.4:1,55:0.2:0.4:0.7,60:0.5:0.4:0.9"
    "$HOST" --rate 48000 --block 128 --seconds 1.5 $in --plugin "$V/$plugin.vst3" --preset "$st" $notes \
        --state-out "$OUT/states/$k.resaved" --out "$OUT/states/$k.wav" --show-params > "$OUT/states/$k.show" 2>&1 || fail "load $k"
    # the plug-in path differs between builds; the shown values must not
    sed -i -e '1s|.*|(plug-in)|' -e "s|$OUT/states/||g" "$OUT/states/$k.show"
    [ "$CAPTURE" = 1 ] && continue
    sx=""; sx_why=$(reason "state:$k") && sx=1
    ok=1; plus=""; msg=""; dump=$OUT/params/$plugin-std.txt; [ "$kind" = page1 ] && dump=$OUT/params/$plugin-page1.txt
    for ext in show resaved wav; do
        base=$C/states/$bk.$ext; [ $ext = wav ] || base=$BT/states/$k.$ext   # .show and .resaved under the current names and tag
        if cmp -s "$base" "$OUT/states/$k.$ext"; then
            [ $ext = wav ] && [ -n "$sx" ] && fail "state:$k is listed as expected to differ but renders identically (tests/bitidentity_expected.txt)"
            continue
        fi
        mode=$ext; [ $ext = resaved ] && mode=state
        if [ $ext = wav ] && [ -n "$sx" ]; then
            expected=$((expected + 1)); plus="$plus (its render differs as expected: $sx_why)"; echo "state $k: .wav differs as expected ($sx_why)"
        elif [ $ext = show ] && [ -n "$sx" ] && msg=$(RENDER_LINE_MAY_DIFFER=1 python3 -I "$APPENDED" show "$base" "$OUT/states/$k.show" "$dump"); then
            echo "state $k: .show identical but for its render's peak line and rows $msg"
            appended=$((appended + 1)); plus="$plus (plus the appended rows at their defaults)"
        elif [ $ext != wav ] && msg=$(python3 -I "$APPENDED" $mode "$base" "$OUT/states/$k.$ext" "$dump"); then
            appended=$((appended + 1)); plus=" (plus the appended rows at their defaults)"; echo "state $k: .$ext identical but for rows $msg"
        else
            ok=0; fail "state $k: .$ext differs ${msg:-}"
        fi
    done
    [ $ok = 1 ] && if [ -n "$sx" ]; then echo "$k: baseline save loads with identical values, re-saves the same bytes$plus"
    else echo "$k: baseline save loads with identical values, re-saves the same bytes, renders identically$plus"; fi
done
[ "$CAPTURE" = 1 ] && rm -f "$OUT/states/x.wav"

# ---------------------------------------------------------------- 4. host check
if [ "$CAPTURE" != 1 ]; then
    echo "== 4. Host check: 1 case in 10 rendered by the new build's own vst3render"
    if [ -x "$B/bin/Release/vst3render" ]; then
        awk 'NR % 10 == 1' "$OUT/pairs.txt" > "$OUT/hostpairs.txt"
        cut -d' ' -f2- "$OUT/hostpairs.txt" > "$OUT/hostcases.txt"
        mkdir -p "$OUT/hostwav"
        render_all "$B/bin/Release/vst3render" "$B/VST3/Release" "$B1/VST3/Release" "$OUT/hostwav" "$OUT/hostcases.txt"
        hs=0; hd=0
        while read -r bid id rest; do
            if cmp -s "$C/wav/$bid.wav" "$OUT/hostwav/$id.wav"; then hs=$((hs + 1)); else hd=$((hd + 1)); echo "DIFFERS (new vst3render): $id"; status=1; fi
        done < "$OUT/hostpairs.txt"
        echo "new vst3render: $hs identical, $hd different"
    else
        fail "no $B/bin/Release/vst3render"
    fi
fi

echo "time: $(( $(date +%s) - start )) s"
if [ "$CAPTURE" = 1 ]; then
    cp "$OUT/cases.txt" "$C/cases.txt" 2>/dev/null || true
    rm -f "$OUT/one.sh" "$OUT/paramdump.py" "$OUT/statecases.txt" "$OUT/baseids.txt" "$OUT/pairs.txt"
    echo "captured into $C (status $status)"
elif [ $status = 0 ] && { [ $appended -gt 0 ] || [ $expected -gt 0 ]; }; then
    echo "RESULT: bit-identical to the baseline except as listed above: $appended files with appended rows at their defaults, $expected renders differing as tests/bitidentity_expected.txt allows"
elif [ $status = 0 ]; then
    echo "RESULT: bit-identical to the baseline"
else
    echo "RESULT: DIFFERENCES (see above)"
fi
exit $status
