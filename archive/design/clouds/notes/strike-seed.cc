// Seed stock Clouds with a recorded Resonestor strike (its 0.5-1.0 s) instead of our sine. mode strike.raw 99 0 density seconds out
// env G = gain on the strike. Runs: concept-checks.py
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include "clouds/dsp/granular_processor.h"
using namespace clouds;
alignas(16) static uint8_t A[118784],B[65536-128]; static GranularProcessor gp;
int main(int c,char**v){int m=atoi(v[1]);FILE*q=fopen(v[2],"rb");float g=atof(getenv("G"));static short q_[640000];fread(q_,4,320000,q);double note=0,fz=atof(v[3]);float pt=atof(v[4]);int secs=atoi(v[6]);
 memset((void*)&gp,0,sizeof gp);srand(1);gp.Init(A,sizeof A,B,sizeof B);gp.set_quality(0);gp.set_silence(false);gp.set_playback_mode((PlaybackMode)m);
 auto*p=gp.mutable_parameters();p->position=.3;p->size=.5;p->density=atof(v[5]);p->texture=.5;p->dry_wet=1;p->stereo_spread=.5;p->reverb=0;p->feedback=.95;p->pitch=0;gp.Prepare();
 FILE*f=fopen(v[7],"wb");long s=0;
 for(int b=0;b<secs*1000;b++){ShortFrame in[32]={},out[32];double t=b/1000.;p->freeze=t>=fz;p->pitch=t>=fz+.5?pt:0;
  for(auto&x:in){x.l=x.r=(short)std::max(-32000.f,std::min(32000.f,s<16000?g*q_[2*(s+16000)]:0));s++;}
  gp.Process(in,out,32);gp.Prepare();fwrite(out,4,32,f);}
 fclose(f);}
