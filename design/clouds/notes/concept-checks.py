# Checks behind ../concepts/ (2026-12-21). Numbers only; nobody has listened. In one folder with a subfolder w/, build with g++ -O2 -DTEST:
#   auto (auto-freeze.cc), knobs (drone-knobs.cc), strikeseed (strike-seed.cc), drone (seed-pitch.cc): from stock Clouds
#   reso (seed-pitch.cc -DPARASITES): from Parasites 32fa66f, with stock stmlib
import numpy as np,subprocess,os,time
SR=32000
def read(p='w/o.raw'): return np.fromfile(p,dtype='<i2').reshape(-1,2).mean(1)/32768
def go(b,*a): subprocess.run(['./'+b]+[str(x) for x in a],check=True); return read()
db=lambda x:20*np.log10(max(np.sqrt((x**2).mean()),1e-6)); hz=lambda n:440*2**((n-69)/12)
def peak(x):
    w=np.abs(np.fft.rfft(x*np.hanning(len(x)),1<<19)); f=np.fft.rfftfreq(1<<19,1/SR); w[f<25]=0; return max(f[w.argmax()],1)
def bands(x):
    w=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; f=np.fft.rfftfreq(len(x),1/SR); t=w.sum()+1e-20
    return ' '.join('%s %3d%%'%(n,round(100*w[(f>a)&(f<b)].sum()/t)) for n,a,b in(('kick',50,300),('snare',400,1500),('hat',3000,8000)))
def held(bpm,cyc,op,pos):
    x=go('auto',bpm,cyc,op,round(pos,3),.25,40,99,'w/o.raw'); T=cyc*240/bpm; g=min(.3,(T-op*60/bpm)/3)
    return np.concatenate([x[int((k*T+op*60/bpm+g)*SR):int((k+1)*T*SR)] for k in range(2,int(38/T))])
print('1. What is held, by tempo and Position. Last column: Position worked out to start 20 ms before the caught downbeat')
for bpm in(90,120,150):
    for cyc,op in((1,1),(4,1),(.5,.5),(.25,.25)):
        for pos in(.2,.4,.6,min(1,max(0,(op*60/bpm*SR+640-4096)/(32704-8192)))): h=held(bpm,cyc,op,pos); print(bpm,cyc,'bar pos %.2f'%pos,bands(h),round(db(h)))
print('2. Level per eighth over a 120 BPM bar, never frozen and 1 bar')
for cyc in(0,1):
    x=go('auto',120,cyc,1,.2,.25,24,99,'w/o.raw'); print(cyc,[round(db(np.concatenate([x[int((k*2+i/8)*SR):int((k*2+(i+1)/8)*SR)] for k in range(3,10)]))) for i in range(16)])
print('3. Loop stops at 8 s, Feedback .95: level per second from 7 s')
for cyc,op in((0,1),(1,1),(.5,.5)): x=go('auto',120,cyc,op,.2,.95,30,8,'w/o.raw'); print(cyc,[round(db(x[t*SR:(t+1)*SR])) for t in range(7,30)])
os.environ.pop('K',None)
print('4. Grow, freeze at 10 s, pitch down: note, Hz, cents from target, level')
for m,d in((0,.2),(0,.8),(3,.8)):
    for n in(48,53,57,60):
        for pt in(-12,-24): x=go('knobs',m,n,10,pt,d,25,'w/o.raw')[15*SR:]; print(m,d,n,pt,round(peak(x)),round(1200*np.log2(peak(x)/hz(n+pt))),round(db(x)))
print('5. Does the drone survive each knob? A3, 20-25 s: cents off / level')
def t(d,pos,sz,tx,fb):
    os.environ['K']=f'{pos}:{sz}:{tx}:{fb}'; x=go('knobs',0,57,99,0,d,25,'w/o.raw')[20*SR:]; return 'silent' if db(x)<-90 else '%+d/%d'%(round(1200*np.log2(peak(x)/hz(57))),round(db(x)))
for d in(.2,.8):
    S=(0,.2,.4,.6,.8,1)
    for nm,f in(('Size',lambda s:t(d,.3,s,.5,.95)),('Texture',lambda s:t(d,.3,.5,s,.95)),('Position',lambda s:t(d,s,.5,.5,.95)),('Feedback',lambda s:t(d,.3,.5,.5,s))): print(d,nm,[(s,f(s)) for s in S])
os.environ.pop('K')
print('6. Level per 0.25 s: start, and handover at 10 s with Feedback off for 0.5 s')
for d in(.2,.8):
    os.environ['DIP']='10:.5'; x=go('drone',0,.95,d,16,'w/o.raw','0:.5:57:.5','10:.5:64:.5'); lv=lambda a,b:[round(db(x[int(q*SR):int((q+.25)*SR)])) for q in np.arange(a,b,.25)]; print(d,lv(0,3),lv(9.5,13))
del os.environ['DIP']
print('7. Seeded by the strike itself: struck Hz, drone Hz at 3-5 s and 20-25 s')
for st in(-9,-3,0,7,12):
    subprocess.run(['./reso','0','0','4','w/r.raw',f'.3:{st}'],check=True)
    for d in(.2,.8): os.environ['G']='1'; x=go('strikeseed',0,'w/r.raw',99,0,d,25,'w/o.raw'); print(round(hz(60+st)),d,round(peak(x[3*SR:5*SR])),round(peak(x[20*SR:])))
print('8. Cost: 60 s of sound, best of 5, includes writing the file')
for b,a in(('drone',['0','.95','.8','60','w/o.raw','0:.5:57:.5']),('reso',['.3','0','60','w/o.raw']+[f'{i}:{i%12}' for i in range(30)])):
    r=[]
    for _ in range(5): q=time.time(); subprocess.run(['./'+b]+a,check=True); r.append(time.time()-q)
    print(b,round(min(r)/.6,2),'%')
