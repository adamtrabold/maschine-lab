// Grow a drone from a sine seed, freeze it at freezeAt, then set Pitch. mode note freezeAt pitch density seconds out
// env K=position:size:texture:feedback overrides the knobs. Runs: concept-checks.py
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include "clouds/dsp/granular_processor.h"
using namespace clouds;
alignas(16) static uint8_t A[118784],B[65536-128]; static GranularProcessor gp;
int main(int c,char**v){int m=atoi(v[1]);double note=atof(v[2]),fz=atof(v[3]);float pt=atof(v[4]);int secs=atoi(v[6]);
 memset((void*)&gp,0,sizeof gp);srand(1);gp.Init(A,sizeof A,B,sizeof B);gp.set_quality(0);gp.set_silence(false);gp.set_playback_mode((PlaybackMode)m);
 auto*p=gp.mutable_parameters();p->position=.3;p->size=.5;p->density=atof(v[5]);p->texture=.5;p->dry_wet=1;p->stereo_spread=.5;p->reverb=0;p->feedback=.95;if(getenv("K"))sscanf(getenv("K"),"%f:%f:%f:%f",&p->position,&p->size,&p->texture,&p->feedback);p->pitch=0;gp.Prepare();
 FILE*f=fopen(v[7],"wb");long s=0;
 for(int b=0;b<secs*1000;b++){ShortFrame in[32]={},out[32];double t=b/1000.;p->freeze=t>=fz;p->pitch=t>=fz+.5?pt:0;
  for(auto&x:in){double y=s<16000?.5*sin(2*M_PI*440*pow(2,(note-69)/12)*s/32000.):0;x.l=x.r=(short)(32000*y);s++;}
  gp.Process(in,out,32);gp.Prepare();fwrite(out,4,32,f);}
 fclose(f);}
