# Analysis for alive-pitch.cc. Build it as ./alive (g++ -O2 -DTEST, upstream Clouds and stmlib sources), mkdir w, then run this.
import numpy as np,subprocess,sys
SR=32000
def go(*a):
    subprocess.run(['./alive',*map(str,a),'w/x.raw'],check=True)
    return np.fromfile('w/x.raw',dtype='<i2').reshape(-1,2)/32768
def db(x): return 20*np.log10(max(np.sqrt((x**2).mean()),1e-6))
def seg(x,a,b): return x[int(a*SR):int(b*SR)]
def peak(x):
    m=x.mean(1); w=np.abs(np.fft.rfft(m*np.hanning(len(m)))); f=np.fft.rfftfreq(len(m),1/SR); w[f<25]=0
    return f[w.argmax()], (f*w**2).sum()/((w**2).sum()+1e-20)
M=['Granular','Stretch','Loop','Spectral']
print('PITCH: feedback .95, density .8, 30 s. level / strongest Hz / centroid Hz at 3-5, 8-10, 28-30 s')
for m in (0,2,3):
  for s in ('noise','tone'):
    for p in (-12,0,7,12):
      x=go(m,.95,p,s,30,0,0,0,0,.8); print(f'{M[m]:9}{s:6}{p:4} ',' | '.join('%6.1f %6.0f %6.0f'%((db(seg(x,a,b)),)+peak(seg(x,a,b))) for a,b in((3,5),(8,10),(28,30))))
print('PITCH MOVED at 10 s from 0 to 7, tone seed: before / 1-3 s after / 18-20 s after')
for m in (0,2,3):
  x=go(m,.95,0,'tone',30,0,0,10,7,.8); print(M[m],' | '.join('%6.1f %6.0f %6.0f'%((db(seg(x,a,b)),)+peak(seg(x,a,b))) for a,b in((8,10),(11,13),(28,30))))
def fall(x,t0,drop=40):
    ref=db(seg(x,t0-2,t0)); t=t0
    while t<len(x)/SR-.1:
        if db(seg(x,t,t+.1))<ref-drop: return '%.1f s'%(t-t0)
        t+=.1
    return 'never'
print('STOP: feedback to 0 at 15 s, time to fall 40 dB; FREEZE at 15 s, level before / 1 s / 13 s after; peak')
for m in (0,2,3):
  x=go(m,.95,0,'noise',30,0,15,0,0,.8); y=go(m,.95,0,'noise',30,15,0,0,0,.8)
  print(M[m],'fb0:',fall(x,15),' freeze: %.1f / %.1f / %.1f'%(db(seg(y,13,15)),db(seg(y,16,17)),db(seg(y,28,30))),' peak before %.2f'%np.abs(seg(y,5,15)).max())
print('GROW at pitch 0 (feedback .95), FREEZE at 10 s, move pitch at 12 s; strongest Hz / level at 14-18 s. Tone seed 220 Hz')
for m in (0,2,3):
  r=[]
  for p in (-12,0,7,12):
    x=go(m,.95,0,'tone',18,10,0,12,p,.8); s=seg(x,14,18); r.append('%+d: %.0f Hz %.1f dB'%(p,peak(s)[0],db(s)))
  print(M[m],' | '.join(r))
print('feedback at pitch 7, level at 28-30 s, by feedback amount (tone seed)')
for m in (0,2,3): print(M[m],[ (fb,round(db(seg(go(m,fb,7,'tone',30,0,0,0,0,.8),28,30)),1)) for fb in (.3,.6,.8)])
