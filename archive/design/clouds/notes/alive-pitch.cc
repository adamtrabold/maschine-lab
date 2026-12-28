// Renders one case of stock Clouds to raw 16-bit stereo at 32 kHz.
// args: mode feedback pitch seed(noise|tone) secs freezeAt fbOffAt pitchAt pitch2 density out
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include "clouds/dsp/granular_processor.h"
using namespace clouds;
alignas(16) static uint8_t A[118784], B[65536-128]; static GranularProcessor gp;
int main(int c,char**v){
  int mode=atoi(v[1]); float fb=atof(v[2]), pit=atof(v[3]); bool tone=v[4][0]=='t';
  int secs=atoi(v[5]); float fz=atof(v[6]), off=atof(v[7]), pa=atof(v[8]), p2=atof(v[9]), den=atof(v[10]);
  memset((void*)&gp,0,sizeof gp); srand(1); gp.Init(A,sizeof A,B,sizeof B);
  gp.set_playback_mode((PlaybackMode)mode); gp.set_quality(0); gp.set_silence(false);
  Parameters*p=gp.mutable_parameters(); p->position=.3;p->size=.5;p->texture=.5;p->density=den;
  p->dry_wet=1;p->stereo_spread=.5;p->reverb=0;p->feedback=fb;p->pitch=pit; gp.Prepare();
  FILE*f=fopen(v[11],"wb"); long n=0;
  for(int b=0;b<secs*1000;b++){ float t=b/1000.f;
    p->freeze = fz>0&&t>=fz; p->feedback = off>0&&t>=off?0.f:fb; p->pitch = pa>0&&t>=pa?p2:pit;
    ShortFrame in[32],out[32];
    for(auto&x:in){ int s=0; if(b<500) s= tone? (int)(3277*sin(2*M_PI*220.0*n/32000)) : (b<100? rand()%2000-1000:0); x.l=x.r=s; n++; }
    gp.Process(in,out,32); gp.Prepare(); fwrite(out,4,32,f); }
  fclose(f); }
