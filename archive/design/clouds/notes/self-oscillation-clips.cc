// One 24 s clip per mode: 0.1 s quiet noise burst, then silence in. Feedback fades up, then controls move.
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include "clouds/dsp/granular_processor.h"
using namespace clouds;
alignas(16) static uint8_t A[118784], B[65536-128]; static GranularProcessor gp;
static float ramp(float t,float a,float b,float x,float y){ return t<=a?x:t>=b?y:x+(y-x)*(t-a)/(b-a); }
int main(int c,char**v){ int mode=atoi(v[1]); memset((void*)&gp,0,sizeof gp); srand(1); gp.Init(A,sizeof A,B,sizeof B);
 gp.set_playback_mode((PlaybackMode)mode); gp.set_quality(0); gp.set_silence(false); auto*p=gp.mutable_parameters();
 p->dry_wet=1; p->stereo_spread=.7; p->reverb=.35; p->texture=.5; p->position=.3; p->size=.5; p->density=.8; p->pitch=0; p->feedback=.95; gp.Prepare();
 FILE*f=fopen(v[2],"wb"); int N=24*1000;
 for(int b=0;b<N;b++){ float t=b/1000.f; 
  p->size=ramp(t,8,12,.5,.8); p->texture=ramp(t,12,15,.5,mode==3?.75f:.62f); p->pitch= t<16?0:(t<20?-12:7); p->position=ramp(t,4,8,.3,.7);
  p->feedback=t<21?.95f:ramp(t,21,22,.95,0);
  ShortFrame in[32],out[32]; for(auto&x:in){ int a=b<100?1000:0; x.l=a?rand()%(2*a)-a:0; x.r=a?rand()%(2*a)-a:0; }
  gp.Process(in,out,32); gp.Prepare(); fwrite(out,4,32,f);} fclose(f); }
