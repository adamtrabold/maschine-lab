// AutoFreeze on a drum loop. Stock Clouds, Granular, best quality, 32 kHz raw stereo, wet only. Runs: concept-checks.py
// bpm barsPerCycle(0 = never freeze) openBeats position feedback seconds stopAt out
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include "clouds/dsp/granular_processor.h"
using namespace clouds;
alignas(16) static uint8_t A[118784],B[65536-128]; static GranularProcessor gp;
int main(int c,char**v){ double bpm=atof(v[1]),cyc=atof(v[2]),open=atof(v[3]);float pos=atof(v[4]),fb=atof(v[5]);int secs=atoi(v[6]);double stop=atof(v[7]);
 memset((void*)&gp,0,sizeof gp);srand(1);gp.Init(A,sizeof A,B,sizeof B);gp.set_quality(0);gp.set_silence(false);gp.set_playback_mode(PLAYBACK_MODE_GRANULAR);
 auto*p=gp.mutable_parameters();p->position=pos;p->size=.5;p->density=.8;p->texture=.6;p->dry_wet=1;p->stereo_spread=.5;p->reverb=0;p->feedback=fb;p->pitch=0;gp.Prepare();
 FILE*f=fopen(v[8],"wb");double spb=32000*60/bpm;long s=0;
 for(int b=0;b<secs*1000;b++){ShortFrame in[32]={},out[32];double beat=s/spb;double cp=cyc>0?fmod(beat/4/cyc,1):0;p->freeze=cyc>0&&cp*cyc*4>=open;
  for(auto&x:in){double bt=s/spb,h=fmod(bt,1),t=h*spb/32000,y=0;int k=(int)bt%4;
   if(k==0||k==2)y+=.7*exp(-t*12)*sin(2*M_PI*110*t);            // kick, 110 Hz
   if(k==1||k==3)y+=.5*exp(-t*18)*sin(2*M_PI*700*t);            // snare stand-in, 700 Hz
   if(h>=.5){double u=(h-.5)*spb/32000;y+=.3*exp(-u*40)*sin(2*M_PI*5000*u);} // hat, 5 kHz
   if(s/32000.>=stop)y=0; x.l=x.r=(short)(32000*y);s++;}
  gp.Process(in,out,32);gp.Prepare();fwrite(out,4,32,f);}
 fclose(f);}
