#include "common.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/race.h"
#include "langimg/timer.h"
#include "langimg/trackcam.h"
#include "langimg/vecmath.h"
#include "langimg/world.h"
#include "match.h"
#include <inline_c.h>

/* chunk_61 from TrackCamSet::AtPoint to the static initializer that ends the
 * file of chunk_60b and chunk_61, built without
 * -fno-expensive-optimizations (docs/matching/issue-62-langimg-chunk61.md). */

TrackCam *TrackCamSet::AtPoint(CModuleMr3 *g, int time, RaceEntry *r,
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
    if ((k & CAM_NONE) != CAM_NONE) {
      goto found;
    }
    k = (int)(w << 10) >> 25;
  }
  if ((k & CAM_NONE) == CAM_NONE) {
    goto none;
  }
found:
  if (m_current != m_byId[k]) {
    m_byId[k]->Enter();
  }
  m_current = m_byId[k];
  return m_byId[k];
none:
  return 0;
}

/* The nearest zone around v that applies to b, else the nearest. */
TrackCam *TrackCamSet::Nearest(CModuleMr3 *g, Vector3 *v, int b) {
  u32 best = 0x7FFFFFFF;
  u32 any = 0x7FFFFFFF;
  TrackCam *r = 0;
  TrackCam *ra = 0;
  TrackCam *p;
  u32 d;

  for (p = m_list; p; p = p->m_next) {
    int m = 1 << b;

    Vector3 t = *v - p->m_pos;
    d = t.Length();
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

/* chunk_61's and this chunk's .sbss (0x800CBDC8), one file's: commons
 * (-fconserve-space) in psylink's order of their names and their sentries'
 * (maspsx_plus.py, "Commons"; each vector aligned to 8, as ASPSX aligned an
 * object of 8 bytes or more). GCC's static initializer builds the vectors, in
 * this order: their constructor is empty, so it's their sentries' counts
 * alone. worldview_cam.cpp reads their x, y and z as small words, one by one
 * through $gp. The camera's state, TrackCam's static members: their
 * names (_8TrackCam.s_...) keep the commons' order. */
short TrackCam::s_prevLens;
short TrackCam::s_lensAngle;
int TrackCam::s_sinceChange;
TrackCamVector TrackCam::s_eyeMove;
TrackCamVector TrackCam::s_viewPosition;
TrackCamVector TrackCam::s_previousEye;
TrackCamVector TrackCam::s_eyeEaseA;
TrackCamVector TrackCam::s_eyeEaseB;
TrackCamVector TrackCam::s_eyeEaseC;
TrackCamVector TrackCam::s_eyeEaseD;
