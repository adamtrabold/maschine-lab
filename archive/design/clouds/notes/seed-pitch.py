# Runs for seed-pitch.cc. Build it twice in one folder: ./drone from stock Clouds, ./reso from Parasites 32fa66f with -DPARASITES
# (both g++ -O2 -DTEST), and mkdir w. Part 1 below, part 2 after it.
import numpy as np,subprocess
SR=32000
def run(b,*a):
    a=list(map(str,a)); k=4 if b=='./drone' else 3; a.insert(k,'w/o.raw'); subprocess.run([b]+a,check=True)
    return np.fromfile('w/o.raw',dtype='<i2').reshape(-1,2)/32768
def db(x): return 20*np.log10(max(np.sqrt((x**2).mean()),1e-6))
def spec(x):
    m=x.mean(1); N=1<<19; w=np.abs(np.fft.rfft(m*np.hanning(len(m)),N)); f=np.fft.rfftfreq(N,1/SR); w[f<25]=0; return f,w
hz=lambda n:440*2**((n-69)/12)
def at(x,n):   # energy within 50 cents of note n, in dB below the whole
    f,w=spec(x); b=(f>hz(n-.5))&(f<hz(n+.5)); return 10*np.log10((w[b]**2).sum()/((w**2).sum()+1e-20)+1e-9)
def cents(x,n):
    f,w=spec(x); return 1200*np.log2(max(f[w.argmax()],1)/hz(n))
s=lambda x,a,b:x[int(a*SR):int(b*SR)]
MODES=((0,'Granular'),(2,'Loop'),(3,'Spectral')); NOTES=(36,43,48,55,60,64,67,72,79,84)
if __name__=='__main__':
    for fb in (.8,.95):
        print(f'\nONE SEED 0.5 s at -20 dBFS, feedback {fb}, density .8: cents off / level / share at the note (dB), at 25-30 s')
        for m,name in MODES:
            print(f'{name:9}',' '.join('%d:%+.0f/%.0f/%.0f'%(n,cents(s(x,25,30),n),db(s(x,25,30)),at(s(x,25,30),n)) for n in NOTES for x in [run('./drone',m,fb,.8,30,f'0:.5:{n}:.1')]))
    print('\nSECOND NOTE (64) at 10 s over a drone on 57, feedback .95. Share of each note (dB) at 12-14 s and 26-30 s, by second seed level')
    for m,name in MODES:
        for amp in (.1,.5,.9):
            x=run('./drone',m,.95,.8,30,'0:.5:57:.1',f'10:.5:64:{amp}')
            print(f'{name:9} seed {amp}: ',' | '.join('57 %.0f, 64 %.0f'%(at(s(x,a,b),57),at(s(x,a,b),64)) for a,b in((12,14),(26,30))))
    print('\nGRANULAR density / feedback, note 60: cents off, level at 25-30 s')
    for d in (.2,.6,.7,.8,.95): print(d,[(fb,round(cents(s(x,25,30),60)),round(db(s(x,25,30)))) for fb in (.6,.7,.8,.95) for x in [run('./drone',0,fb,d,30,'0:.5:60:.1')]])
    print('\nRESONESTOR feedback knob (harmonics): level and strongest partials, note C4')
    for fb in (0,.25,.5,.75,1):
        x=run('./reso',fb,0,4,'.5:0'); f,w=spec(s(x,.6,2.6)); w=w.copy(); pk=[]
        for _ in range(5):
            i=w.argmax(); pk.append((round(f[i]),round(20*np.log10(w[i]/spec(s(x,.6,2.6))[1].max())))); w[(f>f[i]*.97)&(f<f[i]*1.03)]=0
        print(fb,round(db(s(x,.6,2.6)),1),pk)
    print('\nRESONESTOR freeze at 1.5 s, notes C4 at .5, then +5 at 2, +7 at 4, +12 at 6: level per 1 s')
    for fz in (0,1.5): x=run('./reso',0,fz,10,'.5:0','2:5','4:7','6:12'); print('freeze' if fz else 'none  ',[round(db(s(x,t,t+1))) for t in range(10)],'C4 share at 2.5-3.9 s %.0f, 4.5-5.9 s %.0f, 6.5-9 s %.0f dB'%tuple(at(s(x,a,b),60) for a,b in((2.5,3.9),(4.5,5.9),(6.5,9))))
    import os
    print('HANDOVER: drone on 57, at 10 s feedback off for X s while a new seed (64, -6 dBFS) plays. Share 57 / 64 (dB), cents off 64, level at 26-30 s')
    for m,name in ((0,'Granular'),(3,'Spectral')):
        for X in (.2,.5,1,1.5):
            os.environ['DIP']=f'10:{X}'; x=run('./drone',m,.95,.2 if m==0 else .8,30,'0:.5:57:.5',f'10:{X}:64:.5'); y=s(x,26,30)
            print(f'{name:9} {X}: 57 {at(y,57):.0f}, 64 {at(y,64):.0f}, {cents(y,64):+.0f} cents, {db(y):.0f} dBFS')
    del os.environ['DIP']
    print('TWO NOTES SEEDED TOGETHER (57+64), share of each at 3-5 and 26-30 s')
    for m,name in ((0,'Granular'),(3,'Spectral')):
        x=run('./drone',m,.95,.2 if m==0 else .8,30,'0:.5:57:.3','0:.5:64:.3'); print(name,' | '.join('57 %.0f, 64 %.0f'%(at(s(x,a,b),57),at(s(x,a,b),64)) for a,b in((3,5),(26,30))))
    print('GRANULAR density .2, all notes, feedback .95 then .7: cents off / share')
    for fb in (.95,.7): print(fb,' '.join('%d:%+.0f/%.0f'%(n,cents(s(x,25,30),n),at(s(x,25,30),n)) for n in NOTES for x in [run('./drone',0,fb,.2,30,f'0:.5:{n}:.1')]))
    print('GRANULAR which densities sustain (level at 25-30 s), 2 s seed at -10 dBFS')
    for fb in (.7,.95): print(fb,[(d,round(db(s(run('./drone',0,fb,d,30,'0:2:60:.3'),25,30)))) for d in (.05,.1,.2,.3,.4,.45,.6,.65,.7,.75,.8,.9)])
