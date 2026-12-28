// Parasites Resonestor (mqtthiqs/parasites 32fa66f). Input is ALWAYS exact digital zero; only triggers and pitch arrive.
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "clouds/dsp/granular_processor.h"
using namespace clouds;
alignas(16) static uint8_t A[118784], B[65536-128]; static GranularProcessor gp;
int main(int c,char**v){ bool trig=atoi(v[1]); memset((void*)&gp,0,sizeof gp); gp.Init(A,sizeof A,B,sizeof B);
 gp.set_playback_mode(PLAYBACK_MODE_RESONESTOR); gp.set_quality(0); gp.set_silence(false); auto*p=gp.mutable_parameters();
 p->position=.5;p->size=.3;p->density=.85;p->texture=.42;p->dry_wet=0;p->stereo_spread=.75;p->feedback=0;p->reverb=.2;p->pitch=0; gp.Prepare();
 const float notes[]={0,3,7,10,12,10,7,3, -5,-2,2,5,7,5,2,-2}; FILE*f=fopen(v[2],"wb");
 for(int b=0;b<16000;b++){ int s=b/375; bool on=trig&&b%375<60&&b<13500; if(b%375==0&&b<13500)p->pitch=notes[s%16]; 
  if(b==6000)p->size=.6; p->trigger=on; p->gate=on; ShortFrame in[32]={},out[32]; gp.Process(in,out,32); gp.Prepare(); fwrite(out,4,32,f);} fclose(f);}
