# The fidelity cases: web (engine role = plain value) and native (VST3 param id = normalized value).
import json
def pv(name, engine, mode, notes='48:0:0.7:0.7', seconds=1.5, extra_web=None, extra_nat=None, rate=48000):
    roles={0:engine,1:.3,2:.6,3:.4,4:mode}; roles.update(extra_web or {})
    params={0:engine/23,1:.3,2:.6,3:.4,4:mode/3}; params.update(extra_nat or {})
    return dict(name=name, pl='P', plugin='Plates', rate=rate, seconds=seconds, roles=roles, params=params, notes=notes)
def rr(name, model, poly=2, notes='48:0:0.3:0.8,55:0.5:0.3:0.8,60:1.0:0.3:0.8', seconds=2.5, rate=48000, extra_web=None, extra_nat=None):
    roles={0:model,5:poly}; roles.update(extra_web or {}); params={0:model/11,5:(poly-1)/3}; params.update(extra_nat or {})
    return dict(name=name, pl='R', plugin='Frings', rate=rate, seconds=seconds, roles=roles, params=params, notes=notes)
import math
def hz(f): return 0.5 + 0.5 * math.log(f / 0.02) / math.log(1000)   # Rate knob, right half
# v1.4 jacks. Plates roles == param IDs: jack j at 29 + 4j (Src, Amt, Shape, Rate); 4 = Mode.
# Frings roles: jacks at 30 + 4j, Strum 28, Strum Rate 29; params: jacks at 24 + 4j, Strum 17, Rate 18.
def bn(name, web, nat, rate=48000, notes='48:0:0.6:0.8,55:0.8:0.5:0.6,60:1.5:0.4:1', seconds=2.5):
    return dict(name=name, pl='B', plugin='Beans', rate=rate, seconds=seconds, roles=web, params=nat, notes=notes)
def bfx(name, web, nat, rate=48000, seconds=2.0):
    return dict(name=name, pl='BX', plugin='BeansFX', rate=rate, seconds=seconds, roles=web, params=nat, notes='', input=True, source='mic')
CASES = [
    pv('P Ping VA VCF', 0, 0), pv('P Ping 6-Op FM 1', 2, 0), pv('P Ping Chords', 14, 0),
    pv('P Ping Modal', 20, 0), pv('P Ping Kick', 21, 0),
    pv('P Gate VA', 8, 1), pv('P Gate Chords', 14, 1),
    pv('P Drone Modal', 20, 2, notes='48:0:1.2:1'), pv('P Drone VA', 8, 2, notes='48:0:1.2:1'),
    pv('P Ping 2-Op FM, 4 voices, chord', 10, 0, notes='48:0:0.8:0.9,52:0:0.8:0.6,55:0:0.8:0.8,60:0.3:0.6:1'),
    pv('P Wander 0 (Free 20 Hz, Steps 100%)', 8, 0, extra_web={17:0,18:1,20:20,21:1}, extra_nat={17:0,18:.5,20:1,21:1}),
    pv('P Ping VA @44.1k', 8, 0, rate=44100),
    pv('P v1.4 ADSR mode VA', 8, 3, notes='48:0:0.8:0.9,55:0.4:0.8:0.6'),
    pv('P v1.4 LFO sine > Timbre, ADSR > Morph', 8, 1, extra_web={29:2,30:.8,32:hz(3),33:1,34:.6}, extra_nat={29:2/7,30:.9,32:hz(3),33:1/7,34:.8}),
    pv('P v1.4 drum kit (Note > Model, Pitch C2)', 21, 0, notes='48:0:0.3:1,49:0.4:0.3:1,50:0.8:0.3:1', extra_web={45:3,46:1,26:25}, extra_nat={45:3/7,46:1,26:25/73}),
    pv('P v1.4 Level tremolo (square 4 Hz)', 8, 1, extra_web={5:.05,49:2,50:1,51:4,52:hz(4)}, extra_nat={5:.05,49:2/7,50:1,51:4/6,52:hz(4)}),
    rr('R v1.4 LFO > Position, Note > Structure (Sym Chord)', 4, extra_web={42:2,43:.6,45:hz(2),30:3,31:1}, extra_nat={36:2/7,37:.8,39:hz(2),24:3/7,25:1}),
    rr('R Modal', 0), rr('R String', 2), rr('R FM Voice', 3), rr('R Sym Chord', 4), rr('R Peace Frmt', 6),
    rr('R Modal @44.1k', 0, rate=44100),
    rr('R Modal, 3-note chord at once', 0, notes='48:0:0.3:0.8,52:0:0.3:0.8,55:0:0.3:0.8'),
    dict(name='FX Modal, noise-burst input', pl='F', plugin='FringsFX', rate=48000, seconds=2.0, roles={0:0}, params={0:0}, notes='', input=True, source='mic'),
    dict(name='FX v1.4 Strum Clock 4 Hz, Follower > Brightness', pl='F', plugin='FringsFX', rate=48000, seconds=2.0, roles={0:0,5:4,28:1,29:hz(4),34:8,35:1}, params={0:0,8:1,17:.5,18:hz(4),28:1,29:1}, notes='', input=True, source='mic'),
    dict(name='FX v1.5 MIDI note + input hits, FM jack ADSR 30%', pl='F', plugin='FringsFX', rate=48000, seconds=2.0, roles={0:0,5:4,46:1,47:.3}, params={0:0,8:1,40:1/8,41:.65}, notes='60:0.3:0.2:1', input=True, source='mic'),
    dict(name='FX Pitch Hold Off, MIDI note + input hits', pl='F', plugin='FringsFX', rate=48000, seconds=2.0, roles={0:2,5:4,51:0}, params={0:2/5,8:1,44:0}, notes='60:0.3:0.1:1', input=True, source='mic'),
    dict(name='FX FM Voice, Input +24 dB (codec clip, REVIEW4)', pl='F', plugin='FringsFX', rate=48000, seconds=2.0, roles={0:3,12:24,3:0}, params={0:3/5,6:1,3:0}, notes='', input=True, source='mic'),
    dict(name='FX String, noise-burst input', pl='F', plugin='FringsFX', rate=48000, seconds=2.0, roles={0:2}, params={0:2/5}, notes='', input=True, source='mic'),
    # v1.7 Outputs: Plates Out > Aux role/ID 13, Spread role 54 / ID 53; Frings Odd > Even role 52 / ID 44
    # (FX 45), Spread role 53 / ID 45 (FX 46). Spread's normalized value is (s + 1) / 2.
    pv('P v1.7 Out > Aux 50 %, Spread -60 %', 14, 1, notes='48:0:0.8:0.9,55:0.3:0.8:0.7', extra_web={13:.5,54:-.6}, extra_nat={13:.5,53:.2}),
    rr('R v1.7 String, Odd > Even 30 %, Spread +40 %', 2, extra_web={52:.3,53:.4}, extra_nat={44:.3,45:.7}),
    rr('R v1.7 Modal, Spread -100 % (sides swapped)', 0, extra_web={53:-1}, extra_nat={45:0}),
    dict(name='FX v1.7 String, Odd > Even 70 %, Spread 0', pl='F', plugin='FringsFX', rate=48000, seconds=2.0, roles={0:2,52:.7,53:0}, params={0:2/5,45:.7,46:.5}, notes='', input=True, source='mic'),
    # Beans and Beans FX. Roles: BeadsConfig.h; IDs: BeadsParams.h. Only settings without dice: each engine seeds
    # its own from the clock. Grains evenly spaced or counted from the notes (one grain per note at the middle pans at random), no Amt; the delay; Freeze from a clock.
    bn('Beans default, but an even grain per note', web={0:0,9:1}, nat={0:0,8:1}),
    bn('Beans FM 2, Vintage, reverb, Drone', web={0:0,9:1,7:9,14:2,17:.5,51:1}, nat={0:0,8:1,6:9/11,13:2/3,15:.5,46:1}),
    bn('Beans even grains, LFO > Wave, Freeze clock 2 Hz', web={0:.15,9:1,28:2,30:hz(1.3),10:.8,20:2,21:hz(2)},
       nat={0:.15,8:1,24:2/7,26:hz(1.3),9:.9,18:1,19:hz(2)}),
    bn('Beans even grain per note @44.1k', rate=44100, web={0:0,9:1}, nat={0:0,8:1}),
    bfx('Beans FX even grains, Digital', web={0:.15,1:.02}, nat={0:.15,1:.02}),
    bfx('Beans FX even grains, Dirty Tape, feedback, reverb', web={0:.15,1:.02,14:0,6:.6,17:.5}, nat={0:.15,1:.02,13:0,6:.6,15:.5}),
    bfx('Beans FX even grains backwards, +7 st, Vintage', web={0:.15,1:.05,2:.1,4:.7,14:2}, nat={0:.15,1:.05,2:.1,4:.85,13:2/3}),
    bfx('Beans FX Clean Tape, Freeze clock 1 Hz', web={0:.15,1:.02,14:1,20:2,21:hz(1)}, nat={0:.15,1:.02,13:1/3,18:1,19:hz(1)}),
    bfx('Beans FX Delay, Seed clock 4 Hz', web={0:.5,2:1,1:0,18:2,19:hz(4),8:.7}, nat={0:.5,2:1,1:0,16:1,17:hz(4),7:.7}, seconds=4.0),
    bfx('Beans FX even grains, Digital @44.1k', rate=44100, web={0:.15,1:.02}, nat={0:.15,1:.02}),
]
if __name__ == '__main__':
    print(json.dumps(CASES))
