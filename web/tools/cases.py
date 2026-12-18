# The fidelity cases: web (engine role = plain value) and native (VST3 param id = normalized value).
import json
def pv(name, engine, mode, notes='48:0:0.7:0.7', seconds=1.5, extra_web=None, extra_nat=None, rate=48000):
    roles={0:engine,1:.3,2:.6,3:.4,4:mode}; roles.update(extra_web or {})
    params={0:engine/23,1:.3,2:.6,3:.4,4:mode/2}; params.update(extra_nat or {})
    return dict(name=name, pl='P', plugin='Plaits', rate=rate, seconds=seconds, roles=roles, params=params, notes=notes)
def rr(name, model, poly=2, notes='48:0:0.3:0.8,55:0.5:0.3:0.8,60:1.0:0.3:0.8', seconds=2.5, rate=48000):
    return dict(name=name, pl='R', plugin='Rings', rate=rate, seconds=seconds, roles={0:model,5:poly}, params={0:model/11,5:(poly-1)/3}, notes=notes)
CASES = [
    pv('P Ping VA VCF', 0, 0), pv('P Ping 6-Op FM 1', 2, 0), pv('P Ping Chords', 14, 0),
    pv('P Ping Modal', 20, 0), pv('P Ping Kick', 21, 0),
    pv('P Gate VA', 8, 1), pv('P Gate Chords', 14, 1),
    pv('P Drone Modal', 20, 2, notes='48:0:1.2:1'), pv('P Drone VA', 8, 2, notes='48:0:1.2:1'),
    pv('P Ping 2-Op FM, 4 voices, chord', 10, 0, notes='48:0:0.8:0.9,52:0:0.8:0.6,55:0:0.8:0.8,60:0.3:0.6:1'),
    pv('P Wander 0 (Free 20 Hz, Steps 100%)', 8, 0, extra_web={17:0,18:1,20:20,21:1}, extra_nat={17:0,18:.5,20:1,21:1}),
    pv('P Ping VA @44.1k', 8, 0, rate=44100),
    rr('R Modal', 0), rr('R String', 2), rr('R FM Voice', 3), rr('R Sym Chord', 4), rr('R Peace Frmt', 6),
    rr('R Modal @44.1k', 0, rate=44100),
    rr('R Modal, 3-note chord at once', 0, notes='48:0:0.3:0.8,52:0:0.3:0.8,55:0:0.3:0.8'),
    dict(name='FX Modal, noise-burst input', pl='F', plugin='RingsFX', rate=48000, seconds=2.0, roles={0:0}, params={0:0}, notes='', input=True, source='mic'),
    dict(name='FX String, noise-burst input', pl='F', plugin='RingsFX', rate=48000, seconds=2.0, roles={0:2}, params={0:2/5}, notes='', input=True, source='mic'),
]
if __name__ == '__main__':
    print(json.dumps(CASES))
