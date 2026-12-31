/* RenderVertex::ProjectVertex: a file of its own, built without delayed
 * branches (-fno-delayed-branch, the Makefile): the original leaves its
 * return's delay slot empty after a plain store, which GCC with delayed
 * branches always fills (docs/source_files.md). */

#include "langimg/render.h"
#include <inline_c.h>
#include <libgte.h>

/* A vertex projected from its own position (V0 from its first two words): the
 * screen position at 0x0C, the depth at 6, the flags at 0x11 and 0x13 from the
 * GTE's (RENDER_VERTEX_FLAGGED when any of their bits is set), and next's
 * position kept at 0x14. */
void RenderVertex::ProjectVertex(SVector *next) {
  int projFlags;
  int depth;
  int offScreen, badDepth;

  GTE_LWC2(0, 0, this);
  GTE_LWC2(1, 4, this);
  gte_rtps();
  {
    int nextXY = *(int *)&next->vx;
    u16 nextZ = next->vz;

    this[1].m_posWord = nextXY;
    this[1].m_zDepth[0] = nextZ;
  }
  GTE_CFC2(projFlags, 31);
  GTE_SWC2(14, 0xC, this);
  projFlags >>= RENDER_VERTEX_PROJ_SHIFT;
  GTE_MFC2(depth, 19);
  offScreen =
      (projFlags & RENDER_VERTEX_PROJ_OFF_SCREEN) ? RENDER_VERTEX_FLAGGED : 0;
  badDepth =
      (projFlags & RENDER_VERTEX_PROJ_BAD_DEPTH) ? RENDER_VERTEX_FLAGGED : 0;
  m_zDepth[1] = depth;
  m_uvBytes[1] = offScreen;
  m_uvBytes[3] = badDepth;
}
