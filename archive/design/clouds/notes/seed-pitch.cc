// Does a drone keep the pitch of the note that seeded it? Stock Clouds, or Parasites Resonestor with -DPARASITES.
// Raw 16-bit stereo, 32 kHz, best quality.
// Drone:      mode feedback density seconds out  start:len:midi:amp ...   (sine seeds; times in seconds; amp 0-1)
// Resonestor: feedback freezeAt seconds out  start:semitones ...           (input is exact silence; triggers only)
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include "clouds/dsp/granular_processor.h"
using namespace clouds;
alignas(16) static uint8_t A[118784], B[65536-128]; static GranularProcessor gp;
static float dipAt=0,dipLen=0; // env DIP=at:len turns feedback off for that long, to hand the drone to a new note
struct Ev{ float at,len,note,amp; };
int main(int c,char**v){
  memset((void*)&gp,0,sizeof gp); srand(1); gp.Init(A,sizeof A,B,sizeof B); gp.set_quality(0); gp.set_silence(false);
  Parameters*p=gp.mutable_parameters(); Ev e[32]; int n=0;
#ifdef PARASITES
  gp.set_playback_mode(PLAYBACK_MODE_RESONESTOR); float fz=atof(v[2]); int secs=atoi(v[3]); const char*o=v[4];
  for(int i=5;i<c;i++,n++) sscanf(v[i],"%f:%f",&e[n].at,&e[n].note);
  p->position=.5;p->size=.3;p->density=.85;p->texture=.42;p->dry_wet=0;p->stereo_spread=.75;p->reverb=.2;p->feedback=atof(v[1]);
#else
  gp.set_playback_mode((PlaybackMode)atoi(v[1])); int secs=atoi(v[4]); const char*o=v[5];
  for(int i=6;i<c;i++,n++) sscanf(v[i],"%f:%f:%f:%f",&e[n].at,&e[n].len,&e[n].note,&e[n].amp);
  p->position=.3;p->size=.5;p->density=atof(v[3]);p->texture=.5;p->dry_wet=1;p->stereo_spread=.5;p->reverb=0;p->feedback=atof(v[2]);p->pitch=0;
#endif
  const float fb0=p->feedback; if(getenv("DIP")) sscanf(getenv("DIP"),"%f:%f",&dipAt,&dipLen);
  gp.Prepare(); FILE*f=fopen(o,"wb"); long s=0;
  for(int b=0;b<secs*1000;b++){ float t=b/1000.f; p->feedback=(dipLen>0&&t>=dipAt&&t<dipAt+dipLen)?0:fb0; ShortFrame in[32]={},out[32];
#ifdef PARASITES
    p->freeze=fz>0&&t>=fz; p->trigger=false;
    for(int i=0;i<n;i++) if(t>=e[i].at&&t<e[i].at+.06f){ p->pitch=e[i].note; p->trigger=true; }
    p->gate=p->trigger;
#else
    for(auto&x:in){ double y=0; float ts=s/32000.f; for(int i=0;i<n;i++) if(ts>=e[i].at&&ts<e[i].at+e[i].len){
        float a=std::min(1.f,std::min((ts-e[i].at)/.01f,(e[i].at+e[i].len-ts)/.01f));
        y+=a*e[i].amp*sin(2*M_PI*440*pow(2,(e[i].note-69)/12)*ts);} x.l=x.r=(short)(32767*y); s++; }
#endif
    gp.Process(in,out,32); gp.Prepare(); fwrite(out,4,32,f); }
  fclose(f); }
