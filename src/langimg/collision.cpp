#include "langimg/collision.h"
#include "langimg/mr3.h"
#include "match.h"
#include <inline_c.h>
#include <memory.h>

/* The collisions (collision.h): the positions on the ground (CollPos), the
 * faces' grids searched, their local frames, heights and the push out of
 * them (CollFace, CollSurface); GCC 2.91.66, -G5956, -fconserve-space, split
 * addresses, -fmove-all-movables -fwritable-strings, after the dashboard's
 * file (dashboard.cpp) (docs/source_files.md,
 * docs/matching/issue-5-langimg-chunk04.md). */

// CollPos::Move's last two faces (a local pair, copied whole; not a layout)
struct FacePair {
  CollFace *m_last;
  CollFace *m_prev;
};

CollPos::CollPos() {
  m_face = 0;
  m_lastFace = 0;
}

// Empty: GCC writes the delete flag's test
CollPos::~CollPos() {}

/* Whether a position is in the grid and its cell is set
 * (CollFace::InsideLocal).
 */
int CollFace::Contains(Vector3 *pos) {
  SVector local;

  if (!ToLocal(pos, &local)) {
    return 0;
  }
  return InsideLocal(&local, 0);
}

/* The set's grid a position is in: CollFace::FindNearFace's, else (unless
 * exact) the first through the index, or -1. */
int CollSurface::FindFace(Vector3 *pos, CollFace *prev, int exact) {
  int found = m_faces->FindNearFace(pos, m_count, prev);
  int x;
  int z;
  int cell;

  if (found >= 0) {
    return found;
  }
  if (exact) {
    return -1;
  }
  x = (pos->vx >> 12) / m_cell;
  z = (pos->vz >> 12) / m_cell;
  cell = z * m_w + x;
  if (m_index && cell >= 0 && cell < m_w * m_d) {
    short *range = m_index[cell];
    int count = range[1] - range[0] + 1;

    if (count <= 0) {
      return -1;
    }
    found = (m_faces + range[0])->FindIn(pos, count, prev);
    if (found >= 0) {
      found += range[0];
    }
  } else {
    found = m_faces->FindIn(pos, m_count, prev);
  }
  return found;
}

/* The first of n grids a position is in, or -1. The loop as a do-while
 * under an if: as a while (left && ...), the test of left after the loop either
 * blocks the jump straight to i = -1 or is dropped on the call's exit. The
 * arguments copied to locals declared after i put the prologue in the
 * original's order. */
int CollFace::FindIn(Vector3 *position, int n, CollFace *prev) {
  int i = 0;
  CollFace *face = this;
  Vector3 *pos = position;
  int left = n;
  int inside;

  if (left) {
    do {
      inside = face->CollFace::Contains(pos);
      face++;
      if (inside) {
        break;
      }
      i++;
    } while (--left);
  }
  if (!left) {
    i = -1;
  }
  return i;
}

/* One exit (the early returns as gotos to the last return r), the
 * neighbours' tests as if/else and one nb for both loops
 * (docs/matching/issue-5-langimg-chunk04.md). */
/* The index of the grid holding v, from start, one of its neighbours,
 * or one of theirs not tried yet; -1 if none. */
int CollFace::FindNearFace(Vector3 *position, int n_unused, CollFace *start) {
  CollFace *seen[14];
  Vector3 pos = *position;
  int match = -1;
  int seenCount = 0;
  int i, j, k;
  CollFace *nb;

  if (!start) {
    goto done;
  }
  if (start->CollFace::Contains(&pos)) {
    match = start - this;
    goto done;
  }
  for (i = 0; i < COLL_FACE_EDGE_COUNT; i++) {
    if (match != -1) {
      goto done;
    }
    if (start->m_nb[i] == COLL_FACE_NB_NONE) {
      nb = 0;
    } else {
      nb = start + start->m_nb[i];
    }
    if (nb && nb->CollFace::Contains(&pos)) {
      match = nb - this;
    }
  }
  if (match != -1) {
    return match;
  }
  seen[seenCount++] = start;
  for (i = 0; i < COLL_FACE_EDGE_COUNT; i++) {
    if (start->m_nb[i] != COLL_FACE_NB_NONE) {
      seen[seenCount++] = start + start->m_nb[i];
    }
  }
  for (i = 0; i < COLL_FACE_EDGE_COUNT; i++) {
    if (match != -1) {
      goto done;
    }
    if (start->m_nb[i] == COLL_FACE_NB_NONE) {
      nb = 0;
    } else {
      nb = start + start->m_nb[i];
    }
    if (!nb) {
      continue;
    }
    for (j = 0; j < COLL_FACE_EDGE_COUNT; j++) {
      CollFace *nb2;
      int found;

      if (match != -1) {
        break;
      }
      if (nb->m_nb[j] == COLL_FACE_NB_NONE) {
        nb2 = 0;
      } else {
        nb2 = nb + nb->m_nb[j];
      }
      if (!nb2) {
        continue;
      }
      found = 0;
      for (k = 0; k < seenCount; k++) {
        if (seen[k] == nb2) {
          found = 1;
          break;
        }
      }
      if (found) {
        continue;
      }
      seen[seenCount++] = nb2;
      if (nb2->CollFace::Contains(&pos)) {
        match = nb2 - this;
      }
    }
  }
done:
  return match;
}

/* Whether a cell position is inside a grid: its distances from the four
 * sides' planes (each an angle in the low 12 bits, a distance in the high
 * 16; the fourth only when its bit 15 is clear, else the third again),
 * through the GTE, stored in d when given; whether none is negative. */
// Workarounds (group D40), on top of the pins below (sinCos in $t0, the light's
// first word in $t3, the third table word in $v0 behind a barrier, the fourth
// plane's bit test in signs):
// - the background colour's first and third values pinned to the original's $v0
// and $t0, the
//   third after a do-while: a pinned set isn't raised in sched1 and would go up
//   to the top, and the loop note makes it a barrier, so it follows the other
//   two as the original's;
// - the first table index pinned to $v0: its andi then keeps its source place,
// before the
//   table's la, and the pin's register isn't closed by the colour's widened
//   life.
int CollFace::InsideLocal(SVector *local, int *dists) {
  int edge = m_edges[0];
  int edge1 = m_edges[1];
  int edge2 = m_edges[2];
  register int sinCos asm("$8");
  int sinCos1;
  register int sinCos2 asm("$2"); // loaded once $v0 is free, as the original
  int dist0, dist1, dist2;
  int dist3;
  int signs;

  {
    register int offset0 asm("$2") = edge >> 16;
    int offset1 = edge1 >> 16;

    do {
    } while (0);
    register int offset2 asm("$8") = edge2 >> 16;

    GTE_SET_BK(offset0, offset1, offset2);
  }
  {
    register int angle0 asm("$2") = edge & COLL_FACE_ANGLE_MASK;

    sinCos = *(int *)rcossin_tbl[angle0];
  }
  sinCos1 = *(int *)rcossin_tbl[edge1 & COLL_FACE_ANGLE_MASK];
  {
    int light1 = (sinCos & 0xFFFF) | (sinCos1 & 0xFFFF0000);
    register u32 light0 asm("$11") = (u32)sinCos >> 16;
    int light2;
    const int *table2 = (int *)rcossin_tbl[edge2 & COLL_FACE_ANGLE_MASK];

    // The third word's load after the second word's and/or (which frees $v0),
    // not up among the other loads; its address computed before (group D25b).
    DELAY_SLOT_BARRIER();
    sinCos2 = *table2;
    light2 = sinCos1 << 16;
    GTE_SET_LIGHT(light0, light1, light2, (u32)sinCos2 >> 16, sinCos2);
  }
  GTE_LWC2(0, 0, local);
  GTE_LWC2(1, 4, local);
  GTE_MVMVA_LV0BK();
  edge = m_edges[3];
  sinCos = *(int *)rcossin_tbl[edge & COLL_FACE_ANGLE_MASK];
  GTE_GET_MAC(dist0, dist1, dist2);
  signs =
      edge &
      COLL_FACE_EDGE_NONE; // r's register for the test: $v0, as the original
  if (!signs) {
    register u32 cos3 asm("$11") = (u32)sinCos >> 16;

    int sin3 = sinCos & 0xFFFF;
    int offset3 = edge >> 16;

    GTE_CTC2(cos3, 8);
    GTE_CTC2(sin3, 9);
    GTE_CTC2(offset3, 13);
    GTE_MVMVA_LV0BK();
  }
  signs = dist0 | dist1 | dist2;
  if (dists) {
    dists[0] = dist0;
    dists[1] = dist1;
    dists[2] = dist2;
  }
  GTE_MFC2(dist3, 25);
  signs |= dist3;
  if (dists) {
    dists[3] = dist3;
  }
  return (u32)~signs >> 31;
}

/* The distances of a and b from a plane (its angle in the low 12 bits,
 * its distance in the high 16), through the GTE; whether they're on
 * either side. */
// A workaround: the table's word, the operands and the results pinned to the
// original's registers. As pseudos, combine folds *(int *)b into
// GTE_SET_LIGHT's asm as a memory operand (loaded by reload, in an address
// register), and local alloc and sched order the rest otherwise.
int CollFace::EdgeDistances(int *plane, SVector *a, SVector *b, long *dists) {
  int edge = *plane;
  register int sinCos asm("$4") =
      *(int *)rcossin_tbl[edge & COLL_FACE_ANGLE_MASK];
  int dist = edge >> 16;
  int zero = 0;
  int distA;
  register int distB asm("$4");
  int crosses;
  register int aZ asm("$2");

  GTE_SET_V0((u32)sinCos >> 16, sinCos);
  GTE_SET_BK(dist, zero, dist);
  {
    register int bXY asm("$3");
    int bZ;

    aZ = (u16)a->vz;
    bXY = *(int *)b;
    bZ = (int)b->vz;
    GTE_SET_LIGHT(*(int *)a, aZ, zero, bXY, bZ);
  }
  GTE_MVMVA_LV0BK();
  GTE_GET_MAC13(distA, distB);
  crosses = (u32)(distA ^ distB) >> 31;
  dists[0] = distA;
  dists[1] = distB;
  return crosses;
}

/* a over a - b, 4.12; 0 if they're equal. */
int CollFace::EdgeRatio(int a, int b) {
  if (a == b) {
    return 0;
  }
  return (a << 12) / (a - b);
}

/* From a towards b by t (4.12). */
void CollFace::Lerp(int t, SVector *a, SVector *b, SVector *out) {
  out->vx = a->vx + (b->vx - a->vx) * t / ONE;
  out->vy = a->vy + (b->vy - a->vy) * t / ONE;
  out->vz = a->vz + (b->vz - a->vz) * t / ONE;
}

/* Where a to b crosses the plane: a moved along it when a is behind, the
 * interpolation otherwise. The plane's angle is taken from the pointer
 * itself, as the original does. */
int CollFace::EdgeClamp(int *plane, SVector *a, SVector *b, SVector *out) {
  long dists[2];

  EdgeDistances(plane, a, b, dists);
  if (dists[0] < 0) {
    int sinCos = *(int *)rcossin_tbl[(int)plane & COLL_FACE_ANGLE_MASK];

    out->vx = a->vx - ((dists[0] * (sinCos >> 16)) >> 12);
    out->vy = a->vy;
    out->vz = a->vz - ((dists[0] * (short)sinCos) >> 12);
  } else {
    Lerp(EdgeRatio(dists[0], dists[1]), a, b, out);
  }
  return 1;
}

/* A position's cell in the grid; 0 if out of range. */
int CollFace::ToLocal(Vector3 *pos, SVector *local) {
  int x = (pos->vx - m_x) >> COLL_FACE_LOCAL_SHIFT;
  int y = (pos->vy - (m_y >> 8)) >> COLL_FACE_LOCAL_SHIFT;
  int z = (pos->vz - m_z) >> COLL_FACE_LOCAL_SHIFT;

  if ((short)x != x) {
    return 0;
  }
  if ((short)z != z) {
    return 0;
  }
  local->vx = x;
  local->vy = y;
  local->vz = z;
  return 1;
}

/* A cell's position. */
void CollFace::FromLocal(SVector *local, Vector3 *pos) {
  int originY;

  pos->vx = (local->vx << COLL_FACE_LOCAL_SHIFT) + m_x;
  originY = m_y >> 8;
  pos->vy = (local->vy << COLL_FACE_LOCAL_SHIFT) + originY;
  pos->vz = (local->vz << COLL_FACE_LOCAL_SHIFT) + m_z;
}

/* The floor's height under a position (24.8), from the slope of the half
 * of the cell it's in (the other half's when a second slope is set and the
 * position is past its line), and that slope's normal in n when given. */
int CollFace::Height(Vector3 *pos, Vector3 *normal) {
  short *plane2 = m_plane2;
  short *plane = m_plane;
  int split = m_split;
  int light0;
  int light1;
  int light2;
  int splitOffset;
  int plane2Offset;
  int dx;
  int dz;
  int splitSide;
  int planeDist;
  int dy;

  if (split & COLL_FACE_EDGE_NONE) {
    light0 = 0;
    light1 = 0;
    light2 = 0;
    splitOffset = 0;
    plane2Offset = 0;
  } else {
    int sinCos;

    splitOffset = split >> 16;
    sinCos = *(int *)rcossin_tbl[split & COLL_FACE_ANGLE_MASK];
    plane2Offset = plane2[3];
    light0 = (u32)sinCos >> 16;
    light1 = (sinCos & 0xFFFF) | (m_plane2[0] << 16);
    light2 = (u16)plane2[1] | (plane2[2] << 16);
  }
  {
    int normalZ = plane[2];
    int planeOffset = plane[3];
    int normalXY = (u16)plane[0] | (plane[1] << 16);

    GTE_CTC2(light0, 8);
    GTE_CTC2(light1, 9);
    GTE_CTC2(light2, 10);
    GTE_CTC2(normalXY, 11);
    GTE_CTC2(normalZ, 12);
    GTE_CTC2(splitOffset, 13);
    GTE_CTC2(plane2Offset, 14);
    GTE_CTC2(planeOffset, 15);
  }
  dx = (pos->vx - m_x) >> COLL_FACE_LOCAL_SHIFT;
  dy = 0;
  dz = (pos->vz - m_z) >> COLL_FACE_LOCAL_SHIFT;
  GTE_MTC2(dx, 9);
  GTE_MTC2(dy, 10);
  GTE_MTC2(dz, 11);
  GTE_MVMVA_LIRBK();
  GTE_GET_MAC13(splitSide, planeDist);
  if (splitSide > 0) {
    plane = plane2;
    GTE_MFC2(planeDist, 26);
  }
  if (normal) {
    int x = plane[0];
    x <<= 12;
    int y = plane[1] << 12;
    int z = plane[2] << 12;

    normal->vy = y;
    normal->vx = x;
    normal->vz = z;
  }
  int height = planeDist << 12;
  height = (height / plane[1]) << COLL_FACE_LOCAL_SHIFT;
  return (m_y >> 8) - height;
}

/* A position put back on the floor (CollFace::Height's slopes): when it's
 * under the slope of the half it's in, it's moved out along that slope's
 * normal (both halves tried when the cell has two); when it's above on the
 * first try, its height is the slope's there. The result in out, the slope's
 * normal in n when given. */
void CollFace::PushOut(Vector3 *pos, Vector3 *out, Vector3 *normal) {
  short *plane = m_plane;
  short *plane2 = m_plane2;
  int split = m_split;
  int light0;
  int light1;
  int light2;
  int splitOffset;
  int plane2Offset;
  int tries;
  int triesLeft;
  int x;
  int y;
  int z;
  int splitSide;
  int planeDist;

  if (split & COLL_FACE_EDGE_NONE) {
    light0 = 0;
    light1 = 0;
    light2 = 0;
    splitOffset = 0;
    plane2Offset = 0;
    tries = 1;
  } else {
    int sinCos;

    splitOffset = split >> 16;
    tries = 2;
    sinCos = *(int *)rcossin_tbl[split & COLL_FACE_ANGLE_MASK];
    plane2Offset = plane2[3];
    light0 = (u32)sinCos >> 16;
    light1 = (sinCos & 0xFFFF) | (plane2[0] << 16);
    light2 = (u16)plane2[1] | (plane2[2] << 16);
  }
  {
    int normalZ = plane[2];
    int planeOffset = plane[3];
    int normalXY = (u16)plane[0] | (plane[1] << 16);

    // The light matrix as single moves (one asm with all eight inputs
    // gave normalXY and normalZ each other's registers), then the background
    // colour
    GTE_CTC2(light0, 8);
    GTE_CTC2(light1, 9);
    GTE_CTC2(light2, 10);
    GTE_CTC2(normalXY, 11);
    GTE_CTC2(normalZ, 12);
    GTE_SET_BK(splitOffset, plane2Offset, planeOffset);
  }
  y = 0;
  // i's set and n->vy's store below in do-while (0)s, a workaround: the loop
  // weight on their references gives i and y the original's $t1 and $t2
  // (docs/decomp.md, "Loop-note workarounds")
  do {
    triesLeft = tries;
  } while (0);
  x = (pos->vx - m_x) >> COLL_FACE_LOCAL_SHIFT;
  z = (pos->vz - m_z) >> COLL_FACE_LOCAL_SHIFT;
  goto test;
first:
  y = -(planeDist << 12) / plane[1];
  goto done;
  do {
    x -= (planeDist * plane[0]) >> 16;
    y -= (planeDist * plane[1]) >> 16;
    z -= (planeDist * plane[2]) >> 16;
    if (--triesLeft == 0) {
      goto done;
    }
  test:
    GTE_SET_IR(x, y, z);
    GTE_MVMVA_LIRBK();
    GTE_GET_MAC13(splitSide, planeDist);
    if (splitSide > 0) {
      plane = plane2;
      GTE_MFC2(planeDist, 26);
    }
  } while (planeDist < 0);
  if (tries == triesLeft) {
    goto first;
  }
done:
  out->vx = (x << COLL_FACE_LOCAL_SHIFT) + m_x;
  {
    int originY = m_y >> 8;
    out->vy = (y << COLL_FACE_LOCAL_SHIFT) + originY;
  }
  out->vz = (z << COLL_FACE_LOCAL_SHIFT) + m_z;
  if (normal) {
    x = plane[0];
    x <<= 12;
    y = plane[1];
    y <<= 12;
    z = plane[2];
    z <<= 12;
    normal->vx = x;
    do {
      normal->vy = y;
    } while (0);
    normal->vz = z;
  }
}

/* A vector copied, all three loads first. Macros, not an inline, because
 * CollPos::Move's v is pinned (a workaround): passed to an inline, the pinned
 * pointer is copied into a pseudo (an `addu` to $v0) and the loop's nearest = 0
 * moves to its entry. The copy out of v (VEC_COPY_P) takes its source
 * through a pointer of its own, as an inline's parameter, so &t->m_pos's vy
 * and vz are read off the loop's hoisted address as in the original. */
#define VEC_COPY(d, s)                                                         \
  ({                                                                           \
    int x_ = (s)->vx;                                                          \
    int y_ = (s)->vy;                                                          \
    int z_ = (s)->vz;                                                          \
    (d)->vx = x_;                                                              \
    (d)->vy = y_;                                                              \
    (d)->vz = z_;                                                              \
  })
#define VEC_COPY_P(d, s)                                                       \
  ({                                                                           \
    Vector3 *s_ = (s);                                                         \
    int x_ = s_->vx;                                                           \
    int y_ = s_->vy;                                                           \
    int z_ = s_->vz;                                                           \
    (d)->vx = x_;                                                              \
    (d)->vy = y_;                                                              \
    (d)->vz = z_;                                                              \
  })

/* A position moved through the grids from the one it was in: each grid's
 * cell tested, else its nearest side crossed into the neighbour there (10
 * times at most, never back to the last two); on a side with no neighbour
 * the position is put on that side. Returns the side, or -1. When no grid
 * is found that way, the set's grid holding it.
 *
 * The blocks are in the original's order (the cell test at the loop's
 * bottom, the no-neighbour side last). The sides' loop is a do-while: as
 * a for, its entry test kept the slopes' address (sp+0x30) hoisted out of
 * the outer loop and spilled. The copy at the cell test is in the loop's
 * condition, so its &t->m_pos is the loop's hoisted one ($s3); each found
 * branch copies for itself (cross-jumping merges the stores) and the
 * lookup sets edge in each branch. */
int CollPos::Move(Vector3 *target) {
  FacePair last;
  union {
    FacePair init;
    int dist[2];
  } u;
  SVector local;
  int dists[4];
  SVector from;
  SVector clamped;
  int stepsLeft;
  int bestDist;
  CollFace *cur;
  CollFace *next;
  int edge;

  /* The original saves every register before copying the parameters.
   * Workarounds: the empty asm keeps memset's arguments after the saves;
   * the parameters are copied after it, self behind OPAQUE (else CSE folds
   * the copy back into the parameter, copied among the saves), to pinned
   * to the original's $s5 (as a pseudo it takes $s2 and rotates the
   * others). A pinned copy is a hard register to sched1, so self's copy, a
   * pseudo set once, goes first and memset's first argument between. */
  DELAY_SLOT_BARRIER();
  CollPos *self = this;
  OPAQUE(self);
  register Vector3 *to asm("$21") = target;
  {
    /* Read once: through the copy CSE no longer forwards it. */
    CollFace *face = self->m_face;

    u.init.m_last = face;
    u.init.m_prev = face;
  }
  last = u.init;
  memset(u.dist, 0, sizeof(u.dist));
  stepsLeft = COLL_POS_MOVE_STEPS;
  bestDist = 0;
  cur = self->m_face;
  if (!cur) {
    stepsLeft = 0;
    goto out;
  }
  while (edge = -1, cur->ToLocal(to, &local),
         !cur->InsideLocal(&local, dists) || (VEC_COPY(&self->m_pos, to), 0)) {
    int side;
    int nearest = 0;

    side = cur->m_edgeParts[3].m_angle < 0 ? 2 : 3;
    do {
      if (dists[side] < nearest) {
        int nb = cur->m_nb[side];

        edge = side;
        if (nb == COLL_FACE_NB_NONE) {
          next = 0;
        } else {
          next = cur + nb;
        }
        nearest = dists[side];
      }
    } while (--side != -1);
    if (next) {
      if (next == last.m_last) {
        if (dists[edge] < bestDist) {
          cur = next;
        }
        edge = -1;
        VEC_COPY(&self->m_pos, to);
        goto out;
      }
      if (next == last.m_prev) {
        if (u.dist[0] < bestDist) {
          if (bestDist < dists[edge]) {
            cur = next;
          }
        } else {
          cur = dists[edge] < u.dist[0] ? last.m_last : next;
        }
        edge = -1;
        VEC_COPY(&self->m_pos, to);
        goto out;
      }
      last.m_prev = last.m_last;
      last.m_last = cur;
      u.dist[1] = u.dist[0];
      u.dist[0] = bestDist;
      bestDist = dists[edge];
      cur = next;
    } else {
      cur->ToLocal(&self->m_pos, &from);
      cur->EdgeClamp(&cur->m_edges[edge], &from, &local, &clamped);
      cur->FromLocal(&clamped, &self->m_pos);
      VEC_COPY_P(to, &self->m_pos);
      goto out;
    }
    if (!--stepsLeft) {
      goto lookup;
    }
  }
out:
  if (!stepsLeft) {
    CollSurface *surface;
    CollFace *found;
    int index;

  lookup:
    found = 0;
    surface = gRace->m_coll;
    index = surface->FindFace(to, self->m_face, 0);
    if (index != -1) {
      found = surface->m_faces + index;
    }
    cur = found;
    if (cur) {
      edge = -1;
      self->m_face = cur;
      VEC_COPY(&self->m_pos, to);
    } else {
      edge = -1;
      cur = self->m_face;
    }
  }
  self->m_face = cur;
  return edge;
}
