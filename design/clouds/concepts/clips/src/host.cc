// Throwaway: feeds one GranularProcessor the way the firmware does: 32 kHz, blocks of 32 frames, Prepare() after each.
// Built twice by build.sh: ./stock (unmodified upstream Clouds) and ./para (Parasites 32fa66f, for Resonestor).
// args: mode controls.f32 in.s16 out.s16      controls = 12 floats per block, in the order read below
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "clouds/dsp/granular_processor.h"
using namespace clouds;
alignas(16) static uint8_t A[118784], B[65536 - 128];
static GranularProcessor gp;
int main(int c, char **v) {
  if (c < 5) return 1;
  memset((void *)&gp, 0, sizeof gp);
  gp.Init(A, sizeof A, B, sizeof B);
  gp.set_quality(0); gp.set_silence(false); gp.set_playback_mode((PlaybackMode)atoi(v[1])); gp.Prepare();
  FILE *k = fopen(v[2], "rb"), *i = fopen(v[3], "rb"), *o = fopen(v[4], "wb");
  if (!k || !i || !o) return 2;
  float q[12]; ShortFrame in[32], out[32];
  while (fread(q, 4, 12, k) == 12 && fread(in, 4, 32, i) == 32) {
    Parameters *p = gp.mutable_parameters();
    p->position = q[0]; p->size = q[1]; p->pitch = q[2]; p->density = q[3]; p->texture = q[4]; p->dry_wet = q[5];
    p->stereo_spread = q[6]; p->feedback = q[7]; p->reverb = q[8];
    p->freeze = q[9] > .5f; p->trigger = q[10] > .5f; p->gate = q[11] > .5f;
    gp.Process(in, out, 32); gp.Prepare(); fwrite(out, 4, 32, o);
  }
  fclose(o);
}
