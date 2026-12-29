#include "common.h"
#include "gte.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/race.h"
#include "langimg/timer.h"
#include "langimg/trackcam.h"
#include "langimg/vecmath.h"
#include "langimg/world.h"
#include "match.h"
#include "psyq.h"

/* chunk_61 from TrackCamAtPoint to WorldViewStaticInit, the static initializer
 * that ends the file of chunk_60b and chunk_61, built without
 * -fno-expensive-optimizations (docs/matching/issue-62-langimg-chunk61.md). */

TrackCam *TrackCamAtPoint(TrackCamSet *o, CModuleMr3 *g, int time, RaceEntry *r,
                          TrackSections *t) {
  int lap, odd, k;

  if (r->m_sec == -1) {
    goto none;
  }
  lap = r->m_lap;
  odd = lap >= 0 ? lap % 2 : 0;
  if (!odd) {
    u32 w = t->m_sections[r->m_sec].m_points[r->m_pt].m_cams;

    k = (int)(w << 10) >> 25;
  } else {
    u32 w = t->m_sections[r->m_sec].m_points[r->m_pt].m_cams;

    k = (int)(w << 3) >> 25;
    if ((k & 0x3F) != 0x3F) {
      goto found;
    }
    k = (int)(w << 10) >> 25;
  }
  if ((k & 0x3F) == 0x3F) {
    goto none;
  }
found:
  if (o->m_current != o->m_byId[k]) {
    o->m_byId[k]->Enter();
  }
  o->m_current = o->m_byId[k];
  return o->m_byId[k];
none:
  return 0;
}

/* The nearest zone around v that applies to b, else the nearest. */
TrackCam *TrackCamNearest(TrackCamSet *l, CModuleMr3 *g, Vector3 *v, int b) {
  u32 best = 0x7FFFFFFF;
  u32 any = 0x7FFFFFFF;
  TrackCam *r = 0;
  TrackCam *ra = 0;
  TrackCam *p;
  Vector3 t;
  u32 d;

  for (p = l->m_list; p; p = p->m_next) {
    int m = 1 << b;

    VecSubTo(&t, v, &p->m_pos);
    d = VecLength(&t);
    if (!(p->m_skip & m) && p->InZone(v) == 1 && d < best) {
      best = d;
      r = p;
    }
    if (d < any) {
      any = d;
      ra = p;
    }
  }
  if (!r) {
    r = ra;
  }
  return r;
}

/* The file's static initializer: seven counters incremented, which nothing else
 * reads (as chunk_27a's, the counts of a header's objects constructed, by the
 * look of them; here nothing is built). */
void WorldViewStaticInit(void) {
  D_800CBDD4++;
  D_800CBDF4++;
  D_800CBDCC++;
  D_800CBDE4++;
  D_800CBDE8++;
  D_800CBDEC++;
  D_800CBDF0++;
}

/* chunk_61's and this chunk's .sbss (0x800CBDC8), one file's: their words
 * interleave, defined here in the order trackcam.h declares them
 * (docs/data_map.md, ".bss"). From 0x800CBDF8, six vectors of four words (x,
 * y, z and a fourth nothing reads): worldview_cam.cpp reads their x, y and z
 * as small words, one by one through $gp. */
extern "C" {
short gTrackCamLensFrom;
short gTrackCamLens;
int D_800CBDCC;
int gTrackCamFrames;
int D_800CBDD4;
int gTrackCamLastX;
int gTrackCamLastY;
int gTrackCamLastZ;
int D_800CBDE4;
int D_800CBDE8;
int D_800CBDEC;
int D_800CBDF0;
int D_800CBDF4;
int gTrackCamMoveX, gTrackCamMoveY, gTrackCamMoveZ, D_800CBE04;
int gTrackCamCubicX, gTrackCamCubicY, gTrackCamCubicZ, D_800CBE14;
int gTrackCamQuadX, gTrackCamQuadY, gTrackCamQuadZ, D_800CBE24;
int gTrackCamLinearX, gTrackCamLinearY, gTrackCamLinearZ, D_800CBE34;
int gTrackCamStartX, gTrackCamStartY, gTrackCamStartZ, D_800CBE44;
int gTrackCamEyeX, gTrackCamEyeY, gTrackCamEyeZ, D_800CBE54;
}
