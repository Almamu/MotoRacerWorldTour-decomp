#include "common.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/race.h"
#include "langimg/trackcam.h"
#include "langimg/vecmath.h"
#include "langimg/world.h"

/* chunk_61 from TrackCamSet::AtPoint to the static initializer that ends the
 * file of chunk_60b and chunk_61, built without
 * -fno-expensive-optimizations (docs/matching/issue-62-langimg-chunk61.md). */

TrackCam *TrackCamSet::AtPoint(CModuleMr3 *module, int time, RaceEntry *entry,
                               TrackSections *sections) {
  int lap, oddLap, camId;

  if (entry->m_sec == -1) {
    goto none;
  }
  lap = entry->m_lap;
  oddLap = lap >= 0 ? lap % 2 : 0;
  if (!oddLap) {
    u32 cams = sections->m_sections[entry->m_sec].m_points[entry->m_pt].m_cams;

    camId = (int)(cams << 10) >> 25; // bits 15-21: the even laps' camera
  } else {
    u32 cams = sections->m_sections[entry->m_sec].m_points[entry->m_pt].m_cams;

    camId = (int)(cams << 3) >> 25; // bits 22-28: the odd laps'
    if ((camId & TRACK_CAM_SET_CAM_NONE) != TRACK_CAM_SET_CAM_NONE) {
      goto found;
    }
    camId = (int)(cams << 10) >> 25;
  }
  if ((camId & TRACK_CAM_SET_CAM_NONE) == TRACK_CAM_SET_CAM_NONE) {
    goto none;
  }
found:
  if (m_current != m_byId[camId]) {
    m_byId[camId]->Enter();
  }
  m_current = m_byId[camId];
  return m_byId[camId];
none:
  return 0;
}

/* The nearest zone around pos that applies to player, else the nearest. */
TrackCam *TrackCamSet::Nearest(CModuleMr3 *module, Vector3 *pos, int player) {
  u32 best = 0x7FFFFFFF; // further than any
  u32 bestAny = 0x7FFFFFFF;
  TrackCam *nearest = 0;
  TrackCam *nearestAny = 0;
  TrackCam *cam;
  u32 dist;

  for (cam = m_list; cam; cam = cam->m_next) {
    int playerBit = 1 << player;

    Vector3 offset = *pos - cam->m_pos;
    dist = offset.Length();
    if (!(cam->m_skip & playerBit) && cam->InZone(pos) == 1 && dist < best) {
      best = dist;
      nearest = cam;
    }
    if (dist < bestAny) {
      bestAny = dist;
      nearestAny = cam;
    }
  }
  if (!nearest) {
    nearest = nearestAny;
  }
  return nearest;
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
