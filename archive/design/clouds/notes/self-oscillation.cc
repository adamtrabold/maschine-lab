#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <vector>
#include "clouds/dsp/granular_processor.h"
using namespace clouds;
alignas(16) static uint8_t A[118784], B[65536-128];
static GranularProcessor gp;
// seed: 0 digital silence, 1 hiss of +-1 LSB (about -90 dBFS) always, 2 a 0.1 s quiet noise burst (-40 dBFS) then silence
void run(int mode,int seed,float fb,float dens,float pitch,float rev){
  memset((void*)&gp,0,sizeof gp); memset(A,0,sizeof A); memset(B,0,sizeof B); srand(1);
  gp.Init(A,sizeof A,B,sizeof B); gp.set_playback_mode((PlaybackMode)mode); gp.set_quality(0);
  Parameters*p=gp.mutable_parameters(); p->position=.3;p->size=.5;p->pitch=pitch;p->density=dens;p->texture=.5;
  p->dry_wet=1;p->stereo_spread=.5;p->feedback=fb;p->reverb=rev; gp.set_silence(false); gp.Prepare();
  double acc=0,early=0; int pk=0; long n=0,zc=0; short last=0; const int T=60*1000;
  for(int b=0;b<T;b++){ ShortFrame in[32],out[32]; for(auto&f:in){ int a= seed==1?1: (seed==2&&b<100)?327:0; f.l=a?rand()%(2*a+1)-a:0; f.r=a?rand()%(2*a+1)-a:0;}
    gp.Process(in,out,32); gp.Prepare();
    for(auto&f:out){ double e=(double)f.l*f.l+(double)f.r*f.r; if(b>=T-10000){acc+=e;n+=2; pk=std::max(pk,abs(f.l)); if((f.l>=0)!=(last>=0))zc++; last=f.l;} if(b>=1000&&b<2000)early+=e; } }
  double r=sqrt(acc/n)/32768, e=sqrt(early/64000)/32768;
  printf("  %6.1f",r>0?20*log10(r):-999.);
}
int main(){ const char*M[]={"Granular","Stretch","Loop delay","Spectral"}; const char*S[]={"digital silence","hiss -90 dB","0.1 s burst, then silence"};
 float F[]={0,.3,.5,.6,.7,.8,.9,1};
 for(float rev:{0.f,1.f}) for(int s=0;s<3;s++){ printf("\nseed: %s, reverb %.0f. RMS dBFS during the last 10 s of 60 s\n%-22s",S[s],rev,"feedback"); for(float f:F)printf("  %6.1f",f); puts("");
  for(int m=0;m<4;m++) for(float d:{.2f,.85f}){ printf("%-10s dens %.2f  ",M[m],d); for(float f:F) run(m,s,f,d,0,rev); puts(""); fflush(stdout);} } }
