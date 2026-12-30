#include "common.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/mesh.h"
#include "langimg/screen.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgte.h>
#include <stdarg.h>

/* The animations' last file (canim.cpp): CanimVertex, a model's points;
 * its data is its vtable, and PosFromVec's copy (a deferred inline) ends it. */

CanimVertexKey::CanimVertexKey() { m_points = 0; }

CanimVertex::CanimVertex() { Clear(); }

void CanimVertex::Clear() {
  m_id = KIND_VERTEX;
  m_model = -1;
  m_keys = 0;
  m_points = 0;
  m_count = 0;
  m_offset = 0;
}

CanimVertex::~CanimVertex() {
  if (m_points) {
    __builtin_vec_delete(m_points);
    m_points = 0;
  }
}

// The SVECTOR sums and differences below are built into the existing local
// (a placement new: an assignment copies a temporary)

/* The step started: with a key, snapped to it, or its points kept (as
 * CanimVertex::KeepState); then the base's start. */
void CanimVertex::Start(int a, int b, int c, int d) {
  if (m_key) {
    if (c) {
      ApplyKey();
    } else {
      SVECTOR r;
      SVECTOR *pr = &r;
      int i = m_count - 1;
      int *idx = &m_points[i];
      SVECTOR *out = &m_start[i];
      SVECTOR *pts = ((Model *)gModels->m_items[m_model])->Points();

      do {
        int k = *idx--;

        out--;
        new (&r) SVECTOR(pts[k] - m_offset[k]);
        {
          short x = r.vx;
          short y = pr->vy;
          short z = pr->vz;

          out[1].vx = x;
          out[1].vy = y;
          out[1].vz = z;
        }
      } while (--i >= 0);
    }
  }
  CanimBase::Start(a, b, c, d);
}

/* At its key at once: each point, from the last, the key's point moved by its
 * offset into the model's points, and the key's point kept as the
 * step's start. */
void CanimVertex::ApplyKey() {
  if (m_key) {
    SVECTOR a;
    SVECTOR *pa = &a;
    int i = m_count - 1;
    SVECTOR *from = &((CanimVertexKey *)m_key)->m_points[i];
    SVECTOR *out = &m_start[i];
    int *idx = &m_points[i];
    SVECTOR *pts = ((Model *)gModels->m_items[m_model])->Points();

    do {
      int k = *idx--;

      new (&a) SVECTOR(m_offset[k] + *from--);
      out--;
      {
        short x = a.vx;
        short y = pa->vy;
        short z = pa->vz;

        pts[k].vx = x;
        pts[k].vy = y;
        pts[k].vz = z;
      }
      {
        short x = from[1].vx;
        short y = from[1].vy;
        short z = from[1].vz;

        out[1].vx = x;
        out[1].vy = y;
        out[1].vz = z;
      }
    } while (--i >= 0);
  }
}

/* Its points kept as the step's start: each, from the last, its model point (by
 * its index) less its offset. */
void CanimVertex::KeepState() {
  SVECTOR r;
  SVECTOR *pr = &r;
  int i = m_count - 1;
  int *idx = &m_points[i];
  SVECTOR *out = &m_start[i];
  SVECTOR *pts = ((Model *)gModels->m_items[m_model])->Points();

  do {
    int k = *idx--;

    out--;
    new (&r) SVECTOR(pts[k] - m_offset[k]);
    {
      short x = r.vx;
      short y = pr->vy;
      short z = pr->vz;

      out[1].vx = x;
      out[1].vy = y;
      out[1].vz = z;
    }
  } while (--i >= 0);
}

/* The model's points set from the key's (with a duration, m_progress of the way
 * from the step's start); 1 if they were set. */
int CanimVertex::Update() {
  int r = 0;

  if (CanimBase::Update()) {
    CanimVertexKey *sa = (CanimVertexKey *)m_nextKey;
    CanimVertexKey *sb = (CanimVertexKey *)m_endKey;

    if (sa || sb) {
      CanimVertexKey *src = sa ? sa : sb;

      if (m_duration <= 0) {
        SVECTOR a;
        SVECTOR *pa = &a;
        int i = m_count - 1;
        SVECTOR *from = &src->m_points[i];
        SVECTOR *pts = ((Model *)gModels->m_items[m_model])->Points();
        int *idx = &m_points[i];

        do {
          int k = *idx--;

          new (&a) SVECTOR(m_offset[k] + *from--);
          {
            short x = a.vx;
            short y = pa->vy;
            short z = pa->vz;

            pts[k].vx = x;
            pts[k].vy = y;
            pts[k].vz = z;
          }
        } while (--i >= 0);
        r = 1;
      } else {
        SVECTOR a;
        Vector3 w, v;
        SVECTOR *pa = &a;
        Vector3 *pw = &w;
        int i = m_count - 1;
        SVECTOR *from = &src->m_points[i];
        SVECTOR *off = &m_start[i];
        SVECTOR *pts = ((Model *)gModels->m_items[m_model])->Points();
        int *idx = &m_points[i];

        do {
          int k = *idx--;
          SVECTOR *d;

          new (&a) SVECTOR(*(SVECTOR *)from - *(SVECTOR *)off);
          {
            int y = pa->vy;
            int x = a.vx;
            int z;

            v.vx = x;
            z = pa->vz;
            v.vy = y;
            w.vx = x;
            w.vy = y;
            v.vz = z;
            w.vz = z;
          }
          v.SetMul(*pw, m_progress);
          from--;
          {
            int x = v.vx;
            int y = v.vy;
            int z = v.vz;

            w.vx = x;
            w.vy = y;
            w.vz = z;
          }
          *pw >>= 16;
          d = &pts[k];
          new (pa) SVECTOR(m_offset[k] + *off);
          off--;
          {
            short x = a.vx;
            short y = pa->vy;
            short z = pa->vz;

            d->vx = x;
            d->vy = y;
            d->vz = z;
          }
          PosFromVec(pa, (Vector3 *)pw);
          SVecAdd(d, pa);
        } while (--i >= 0);
        r = 1;
      }
    }
  }
  return r;
}

CanimKey *CanimVertex::NewKey() { return new CanimVertexKey; }

// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
