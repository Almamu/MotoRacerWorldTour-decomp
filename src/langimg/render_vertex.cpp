/* RenderVertex::ProjectVertex: a file of its own, built without delayed
 * branches (-fno-delayed-branch, the Makefile): the original leaves its
 * return's delay slot empty after a plain store, which GCC with delayed
 * branches always fills (docs/source_files.md). */

#include "langimg/render.h"
#include <inline_c.h>
#include <libgte.h>

/* A vertex projected from its own position (V0 from its first two words): the
 * screen position at 0x0C, the depth at 6, the flags at 0x11 and 0x13 from the
 * GTE's (2 when any of their bits is set), and p's position kept at 0x14. */
void RenderVertex::ProjectVertex(SVector *p) {
  int f;
  int d;
  int a, b;

  GTE_LWC2(0, 0, this);
  GTE_LWC2(1, 4, this);
  gte_rtps();
  {
    int t = *(int *)&p->vx;
    u16 h = p->vz;

    this[1].m_posWord = t;
    this[1].m_zDepth[0] = h;
  }
  GTE_CFC2(f, 31);
  GTE_SWC2(14, 0xC, this);
  f >>= 13;
  GTE_MFC2(d, 19);
  a = (f & 0x3F) ? 2 : 0;
  b = (f & 0x3C) ? 2 : 0;
  m_zDepth[1] = d;
  m_uvBytes[1] = a;
  m_uvBytes[3] = b;
}
