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
 * its data is its vtable, and SVector::FromVector's copy (a deferred inline)
 * ends it. */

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
    delete[] m_points;
    m_points = 0;
  }
}

// The SVector sums and differences below are built into the existing local
// (a placement new: an assignment copies a temporary)

/* The step started: with a key, snapped to it, or its points kept (as
 * CanimVertex::KeepState); then the base's start. */
void CanimVertex::Start(int duration, int dir, int snap, int late) {
  if (m_key) {
    if (snap) {
      ApplyKey();
    } else {
      SVector kept;
      SVector *keptRef = &kept;
      int i = m_count - 1;
      int *indexes = &m_points[i];
      SVector *out = &m_start[i];
      SVector *modelPoints = gModels->m_items[m_model]->Points();

      do {
        int index = *indexes--;

        out--;
        new (&kept) SVector(modelPoints[index] - m_offset[index]);
        {
          short x = kept.vx;
          short y = keptRef->vy;
          short z = keptRef->vz;

          out[1].vx = x;
          out[1].vy = y;
          out[1].vz = z;
        }
      } while (--i >= 0);
    }
  }
  CanimBase::Start(duration, dir, snap, late);
}

/* At its key at once: each point, from the last, the key's point moved by its
 * offset into the model's points, and the key's point kept as the
 * step's start. */
void CanimVertex::ApplyKey() {
  if (m_key) {
    SVector moved;
    SVector *movedRef = &moved;
    int i = m_count - 1;
    SVector *from = &((CanimVertexKey *)m_key)->m_points[i];
    SVector *out = &m_start[i];
    int *indexes = &m_points[i];
    SVector *modelPoints = gModels->m_items[m_model]->Points();

    do {
      int index = *indexes--;

      new (&moved) SVector(m_offset[index] + *from--);
      out--;
      {
        short x = moved.vx;
        short y = movedRef->vy;
        short z = movedRef->vz;

        modelPoints[index].vx = x;
        modelPoints[index].vy = y;
        modelPoints[index].vz = z;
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
  SVector kept;
  SVector *keptRef = &kept;
  int i = m_count - 1;
  int *indexes = &m_points[i];
  SVector *out = &m_start[i];
  SVector *modelPoints = gModels->m_items[m_model]->Points();

  do {
    int index = *indexes--;

    out--;
    new (&kept) SVector(modelPoints[index] - m_offset[index]);
    {
      short x = kept.vx;
      short y = keptRef->vy;
      short z = keptRef->vz;

      out[1].vx = x;
      out[1].vy = y;
      out[1].vz = z;
    }
  } while (--i >= 0);
}

/* The model's points set from the key's (with a duration, m_progress of the way
 * from the step's start); 1 if they were set. */
int CanimVertex::Update() {
  int updated = 0;

  if (CanimBase::Update()) {
    CanimVertexKey *next = (CanimVertexKey *)m_nextKey;
    CanimVertexKey *end = (CanimVertexKey *)m_endKey;

    if (next || end) {
      CanimVertexKey *src = next ? next : end;

      if (m_duration <= 0) {
        SVector moved;
        SVector *movedRef = &moved;
        int i = m_count - 1;
        SVector *from = &src->m_points[i];
        SVector *modelPoints = gModels->m_items[m_model]->Points();
        int *indexes = &m_points[i];

        do {
          int index = *indexes--;

          new (&moved) SVector(m_offset[index] + *from--);
          {
            short x = moved.vx;
            short y = movedRef->vy;
            short z = movedRef->vz;

            modelPoints[index].vx = x;
            modelPoints[index].vy = y;
            modelPoints[index].vz = z;
          }
        } while (--i >= 0);
        updated = 1;
      } else {
        SVector moved;
        Vector3 step, scaled;
        SVector *movedRef = &moved;
        Vector3 *stepRef = &step;
        int i = m_count - 1;
        SVector *from = &src->m_points[i];
        SVector *start = &m_start[i];
        SVector *modelPoints = gModels->m_items[m_model]->Points();
        int *indexes = &m_points[i];

        do {
          int index = *indexes--;
          SVector *dest;

          new (&moved) SVector(*from - *start);
          {
            int y = movedRef->vy;
            int x = moved.vx;
            int z;

            scaled.vx = x;
            z = movedRef->vz;
            scaled.vy = y;
            step.vx = x;
            step.vy = y;
            scaled.vz = z;
            step.vz = z;
          }
          scaled.SetMul(*stepRef, m_progress);
          from--;
          {
            int x = scaled.vx;
            int y = scaled.vy;
            int z = scaled.vz;

            step.vx = x;
            step.vy = y;
            step.vz = z;
          }
          *stepRef >>= PROGRESS_SHIFT;
          dest = &modelPoints[index];
          new (movedRef) SVector(m_offset[index] + *start);
          start--;
          {
            short x = moved.vx;
            short y = movedRef->vy;
            short z = movedRef->vz;

            dest->vx = x;
            dest->vy = y;
            dest->vz = z;
          }
          movedRef->FromVector(*stepRef);
          *dest += *movedRef;
        } while (--i >= 0);
        updated = 1;
      }
    }
  }
  return updated;
}

CanimKey *CanimVertex::NewKey() { return new CanimVertexKey; }

// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
