#include "langimg/plane.h"
#include "langimg/traffic.h"
#include "match.h"

/* The track's points and sections (TrackPathPoint, TrackSection): their
 * edges, directions, links and walks, the walks to a place (TrackSections)
 * and whether a position lies between two sections (TrackPathPoint::Between),
 * GCC 2.91.66, -G1024, split addresses, -fmove-all-movables
 * -fwritable-strings (the traffic's flags; the first functions, the old
 * chunk_47's tail, ended the replay paths' file, replaypath.cpp, and build
 * the same with these): before the Traffic mode's cars (traffic.cpp); its
 * data is the walk's guards, the first of the original file's, and its .sbss
 * the two normals (docs/source_files.md,
 * docs/matching/issue-49-langimg-chunk48.md). */

/* The point's edges, at its half width to either side of it (the width in
 * 64ths). */
void TrackPathPoint::Edges(Vector3 *plusSide, Vector3 *minusSide) {
  Vector3 offset;
  int cosine = TableCos(m_angle + DEGREES(90));
  int sine = TableSin(m_angle + DEGREES(90));

  offset.vx = (cosine * m_halfWidth) >> 6;
  offset.vy = 0;
  offset.vz = (sine * m_halfWidth) >> 6;
  if (plusSide) {
    plusSide->vx = m_x + offset.vx;
    plusSide->vy = 0;
    plusSide->vz = m_z + offset.vz;
  }
  if (minusSide) {
    minusSide->vx = m_x - offset.vx;
    minusSide->vy = 0;
    minusSide->vz = m_z - offset.vz;
  }
}

/* How far pos is ahead of the point, along its angle (4.12). */
int TrackPathPoint::Ahead(Vector3 *pos) {
  int dx = pos->vx - m_x;
  int dz = pos->vz - m_z;
  int cosine = rcossin_tbl[m_angle & 0xFFF][1];
  int sine = rcossin_tbl[m_angle & 0xFFF][0];

  return MULSHIFT(dx, cosine, 12) + MULSHIFT(dz, sine, 12);
}

/* The angle's sine and cosine, and 0 between. */
void TrackPathPoint::Dir(Vector3 *out) {
  out->vx = rcossin_tbl[m_angle & 0xFFF][1];
  out->vy = 0;
  out->vz = rcossin_tbl[m_angle & 0xFFF][0];
}

TrackPathPoint *TrackSection::Point(int i) { return &m_points[i]; }

TrackPathPoint *TrackSection::First() { return Point(0); }

TrackPathPoint *TrackSection::Last() { return Point(m_pointCount - 1); }

/* Whether key is one of the links' sections, from link on. */
int TrackSection::FindLink(TrackSection *key,
                           TrackSection::TrackSectionLink *link) {
  int found = 0;

next:
  if (link) {
    found = link->m_section == key;
    link = link->m_next;
    if (!found) {
      goto next;
    }
  }
  return found;
}

int TrackSection::IsBehind(TrackSection *key) {
  return FindLink(key, &m_behind);
}

/* A walk from point point of the section to the point pos is level with: *dist
 * its distance from the point reached, step the direction (back when
 * negative), between whether TrackPathPoint::Between must agree, end the point
 * before point (then the walks' previous point), stopAt a point not to pass
 * (then TRACK_SECTION_NO_POINT), unusedLimit not read. TRACK_SECTION_NO_POINT
 * when none. Written in the original's block order with gotos; each walk is a
 * for (;;) whose -1 is hoisted into a saved register by -fmove-all-movables. */
int TrackSection::Walk(int point, Vector3 *pos, int *dist, int step,
                       int between, TrackPathPoint *end, int unusedLimit,
                       int stopAt) {
  int result = TRACK_SECTION_NO_POINT;
  int done = 0;
  int i, j, distance;
  TrackPathPoint *current;

  if (point == TRACK_SECTION_NO_POINT) {
    goto out;
  }
  current = Point(point);
  if (!current) {
    goto out;
  }
  *dist = current->Ahead(pos);
  if (between) {
    int ok =
        (*dist < 0 && step > 0 &&
         TrackPathPoint::Between(*pos, end, current)) ||
        (*dist >= 0 && step < 0 && TrackPathPoint::Between(*pos, current, end));

    if (ok) {
      goto found;
    }
  }
  if (*dist >= 0) {
    goto ahead;
  }
  if (step > 0) {
    goto fwd;
  }
  if (point == 0) {
    goto first;
  }
  /* Back, from behind: the first point pos is ahead of */
  j = point - 1;
  if (done) {
    goto fail;
  }
  if (result != TRACK_SECTION_NO_POINT) {
    goto out;
  }
  for (;;) {
    if (j < 0) {
      goto out;
    }
    if (j == stopAt) {
      done = 1;
    } else {
      int pointDistance;

      end = current;
      current = Point(j);
      *dist = pointDistance = current->Ahead(pos);
      if (pointDistance >= 0 &&
          (!between || TrackPathPoint::Between(*pos, current, end))) {
        result = j;
      }
    }
    j--;
    if (done) {
      goto fail;
    }
    if (result != TRACK_SECTION_NO_POINT) {
      goto out;
    }
  }

fwd:
  distance = *dist;
  if (point == m_pointCount - 1) {
  none:
    result = TRACK_SECTION_NO_POINT;
    goto out;
  }
  i = point + 1;
  if (done) {
    goto b_end;
  }
  if (distance >= 0) {
    goto b_found;
  }
b_top:
  if (i >= m_pointCount) {
    goto b_end;
  }
  if (i == stopAt) {
    done = 1;
    goto b_next;
  }
  current = Point(i);
  distance = current->Ahead(pos);
b_next:
  i++;
  if (done) {
    goto b_end;
  }
  if (distance < 0) {
    goto b_top;
  }
b_end:
  if (distance < 0) {
    goto none;
  }
b_found:
  if (i == m_pointCount - 1) {
    result = point;
    *dist = distance;
    goto out;
  }
  if (done) {
    goto fail;
  }
  if (result != TRACK_SECTION_NO_POINT) {
    goto out;
  }
  for (;;) {
    if (i >= m_pointCount) {
      goto out;
    }
    end = current;
    if (i == stopAt) {
      done = 1;
      goto c_next;
    }
    current = Point(i);
    distance = current->Ahead(pos);
    if (distance >= 0) {
      if (i == m_pointCount - 1) {
        *dist = distance;
        result = m_pointCount - 1;
        goto c_next;
      }
    } else if (!between || TrackPathPoint::Between(*pos, end, current)) {
      result = i - 1;
      goto c_next;
    }
    *dist = distance;
  c_next:
    i++;
    if (done) {
      goto fail;
    }
    if (result != TRACK_SECTION_NO_POINT) {
      goto out;
    }
  }

ahead:
  if (step < 0) {
    goto back;
  }
  if (point == m_pointCount - 1) {
  found:
    result = point;
    goto out;
  }
  i = point + 1;
  if (done) {
    goto fail;
  }
  if (result != TRACK_SECTION_NO_POINT) {
    goto out;
  }
  for (;;) {
    if (i >= m_pointCount) {
      goto out;
    }
    end = current;
    if (i == stopAt) {
      done = 1;
      goto d_next;
    }
    current = Point(i);
    distance = current->Ahead(pos);
    if (distance >= 0) {
      if (i == m_pointCount - 1) {
        *dist = distance;
        result = m_pointCount - 1;
        goto d_next;
      }
    } else if (!between || TrackPathPoint::Between(*pos, end, current)) {
      result = i - 1;
      goto d_next;
    }
    *dist = distance;
  d_next:
    i++;
    if (done) {
      goto fail;
    }
    if (result != TRACK_SECTION_NO_POINT) {
      goto out;
    }
  }

back:
  if (point == 0) {
  first:
    result = 0;
    goto out;
  }
  if (result != TRACK_SECTION_NO_POINT) {
    goto out;
  }
  i = point - 1;
  for (;;) {
    if (i < 0) {
      goto out;
    }
    end = current;
    if (i == stopAt) {
      done = 1;
      goto e_next;
    }
    current = Point(i);
    distance = current->Ahead(pos);
    if (distance < 0 &&
        (!between || TrackPathPoint::Between(*pos, current, end))) {
      result = i + 1;
      *dist = distance;
      goto e_next;
    }
    *dist = distance;
  e_next:
    i--;
    if (result != TRACK_SECTION_NO_POINT) {
      break;
    }
  }
out:
  if (done) {
  fail:
    result = TRACK_SECTION_NO_POINT;
  }
  return result;
}

TrackSection *TrackSections::SectionAt(int i) {
  TrackSection *sections = m_sections;
  TrackSection *section = 0;

  if (sections && i != -1) {
    section = &sections[i];
  }
  return section;
}

/* A walk of step points from point *pt of section *sec, through
 * TrackSection::Walk, into the next or previous sections when it runs off one
 * end (TrackSections::WalkToNext); *sec and *pt updated. 0 (and *dist the
 * largest) when it ends nowhere. */
int TrackSections::WalkTo(short *sec, short *pt, Vector3 *pos, int *dist,
                          s8 step, int bounds, int f, TrackPathPoint *end) {
  int found = 0;
  int lowBound = -1;
  int highBound = -1;

  if (bounds != -1) {
    lowBound = bounds & 0xFFFF;
    highBound = (u32)bounds >> 16;
  }
  if (*pt != -1) {
    TrackSection *section = SectionAt(*sec);
    int point = *pt;

    if (section) {
      point =
          section->Walk(point, pos, dist, step, f, end, highBound, lowBound);

      if (point != -1) {
        if (point == 0) {
          if (step <= 0) {
            *pt = 0;
            if (WalkToNext(sec, pt, pos, dist, 0, bounds)) {
              found = 1;
            } else {
              found = *dist > 0;
            }
          } else {
            *pt = 0;
            found = 1;
          }
        } else if (point == section->m_pointCount - 1 && step >= 0) {
          *pt = point;
          if (WalkToNext(sec, pt, pos, dist, 1, bounds)) {
            found = 1;
          } else {
            short *nextId = &section->m_ahead.m_section->m_id;
            short nextSec, nextPt;

            nextPt = 0;
            nextSec = *nextId;
            if (nextId) {
              if (WalkToNext(&nextSec, &nextPt, pos, dist, 0, bounds) &&
                  *dist >= 0) {
                *pt = nextPt;
                *sec = nextSec;
                found = 1;
              }
            } else {
              found = *dist >= 0;
            }
          }
        } else {
          *pt = point;
          found = 1;
        }
      }
    }
  }
  if (!found) {
    *dist = 0x7FFFFFFF;
  }
  return found;
}

// WalkToNext's candidates, the links it follows
#define LANE_CANDIDATES_MAX 16

// A candidate point: its section, its distance and the point
struct LaneCandidate {
  int sec;
  int dist;
  int pt;

  // The 16 candidates emptied
  static inline void ClearAll(LaneCandidate *candidates);
};

inline void LaneCandidate::ClearAll(LaneCandidate *candidates) {
  int j;

  for (j = 0; j < LANE_CANDIDATES_MAX; j++) {
    candidates[j].sec = -1;
    candidates[j].dist = 0x7FFFFFFF;
    candidates[j].pt = -1;
  }
}

// found and onSegment are declared after the first call: both cross the later
// calls, so sched1 may move their sets above this one, and as the last insns
// expanded they come out after the copy into $fp, which sched2's tie keeps
// (found's 1 after the addu, as the original's). Declared first, they stay at
// the block's top (group D28c). The original's two loads before the init loop
// that nothing reads (bounds into $t2, -1 into $v1) are kept by the KEEP_LIVEs
// below, the -1
// pinned to $v1 (unpinned it takes $t1); no plainer source found gives them
// (group D28b).
int TrackSections::WalkToNext(short *sec, short *pt, Vector3 *pos, int *dist,
                              int dir, int bounds) {
  LaneCandidate candidates[LANE_CANDIDATES_MAX];
  short nextSec, nextPt;
  TrackSection *section = SectionAt(*sec);
  int found = 1;
  int onSegment = 0;
  TrackSection::TrackSectionLink *link;
  int i, best, nearest;
  int count;
  TrackPathPoint *end;
  int step; // an int, narrowed at the call (the original's sll/sra of the -1 or
            // 1)

  // Workaround: the original's dead loads of bounds and -1 before the init loop
  KEEP_LIVE(bounds);
  {
    register int minusOne asm("$3") = -1;
    KEEP_LIVE(minusOne);
  }
  LaneCandidate::ClearAll(candidates);
  switch (dir) {
  case 0: // behind
    link = &section->m_behind;
    break;
  case 1: // ahead
    link = &section->m_ahead;
    break;
  }
  count = 0;
  for (; link; link = link->m_next) {
    if (link->m_section) {
      TrackSection *next;

      nextSec = link->m_section->m_id;
      next = SectionAt(nextSec);
      switch (dir) {
      case 0:
        end = section->First();
        step = -1;
        nextPt = next->m_pointCount - 1;
        break;
      case 1:
        end = section->Last();
        nextPt = 0;
        step = 1;
        break;
      }
      if (WalkTo(&nextSec, &nextPt, pos, &candidates[count].dist, step, bounds,
                 1, end)) {
        candidates[count].sec = nextSec;
        candidates[count].pt = nextPt;
        onSegment = SectionAt(nextSec)->m_segment != -1;
      }
      count++;
    }
  }
  best = -1;
  nearest = 0x7FFFFFFF;
  for (i = 0; i < LANE_CANDIDATES_MAX; i++) {
    if (candidates[i].dist >= 0 && candidates[i].sec != -1 &&
        candidates[i].dist < nearest) {
      if (!onSegment || SectionAt(candidates[i].sec)->m_segment != -1) {
        nearest = candidates[i].dist;
        best = i;
      }
    }
  }
  if (best != -1) {
    *sec = candidates[best].sec;
    *pt = candidates[best].pt;
    *dist = candidates[best].dist;
  } else {
    found = 0;
  }
  return found;
}

int TrackSections::FindPointBehind(int deep, TrackSection **pSection,
                                   int *pPoint, Vector3 *pos, int *pAhead,
                                   int *pPastEnd) {
  int found = 0;
  int lastAhead = 0;
  TrackSection *section = *pSection;
  int ahead;

  do {
    int pointAhead = (section->Point(*pPoint))->Ahead(pos);

    *pAhead = pointAhead;
    if (pointAhead < 0) {
      goto back;
    }
    (*pPoint)++;
    lastAhead = pointAhead;
    ahead = *pAhead;
  } while (ahead >= 0 && *pPoint < section->m_pointCount);
  if (ahead < 0) {
  back:
    if (--(*pPoint) < 0) {
      if (section->m_segment == -1) {
        found = 1;
        *pPoint = 0;
        *pAhead = 0;
      } else if (deep) {
        TrackSection *neighbour = section->m_prev;
        int point = neighbour->m_pointCount - 1;

        if (FindPointBehind(0, &neighbour, &point, pos, pAhead, pPastEnd)) {
          section = neighbour;
          found = 1;
          *pPoint = point;
        }
      }
    } else {
      *pAhead = lastAhead;
      found = 1;
    }
  } else {
    (*pPoint)--;
    found = 1;
    if (section->m_segment == -1) {
      *pPastEnd = 1;
      section = section->m_next;
      section = section->m_prev;
      *pPoint = section->m_pointCount - 1;
      *pAhead = (section->Point(*pPoint))->Ahead(pos);
    } else if (deep) {
      TrackSection *neighbour = section->m_next;
      int point = 0;
      int savedAhead = *pAhead;

      if (FindPointBehind(0, &neighbour, &point, pos, pAhead, pPastEnd)) {
        section = neighbour;
        *pPoint = point;
      } else {
        *pAhead = savedAhead;
      }
    }
  }
  *pSection = section;
  return found;
}

// Two local statics' guards and the statics, the planes' normals (their
// constructors empty, so only the guards are set). The normals are small data
// (-G1024), so their addresses are one la each (with split addresses the second
// guard's delay slot takes the lui)
extern int gTrackAroundGuard1, gTrackAroundGuard2;
extern Vec4Padded gTrackAroundNormal1, gTrackAroundNormal2;

/* Whether pos lies between two sections from and to: in front of from's start
 * and behind to's, and inside the planes through their front and back points,
 * upright along the sections. */
int TrackPathPoint::Between(Vector3 pos, TrackPathPoint *from,
                            TrackPathPoint *to) {
  Vector3 fromFront, fromBack, toFront, toBack;
  Vector3 frontDir, backDir, frontNormal, backNormal;
  int between = 0;

  if (from->Ahead(&pos) >= 0 && to->Ahead(&pos) < 0) {
    from->Edges(&fromFront, &fromBack);
    to->Edges(&toFront, &toBack);
    {
      Vector3 edge = toFront - fromFront;
      Vector3 cross;
      Vector3 up;
      Vector3 up2;

      frontDir.Set(edge);
      edge.SetDiff(toBack, fromBack);
      backDir.Set(edge);
      frontDir.Normalize();
      backDir.Normalize();
      cross.SetCross(frontDir, *up.SetTo(0, ONE, 0));
      edge.SetShl(cross, 2);
      frontNormal.Set(edge);
      cross.SetCross(backDir, *up2.SetTo(0, ONE, 0));
      edge.SetShl(cross, 2);
      backNormal.Set(edge);
    }
    {
      Plane frontPlane;
      Plane backPlane;

      frontPlane.Init();
      backPlane.Init();
      if (!gTrackAroundGuard1) {
        gTrackAroundGuard1 = 1;
      }
      if (!gTrackAroundGuard2) {
        gTrackAroundGuard2 = 1;
      }
      frontPlane.m_n = &gTrackAroundNormal1;
      frontPlane.Set(&frontNormal, &fromFront);
      if (frontPlane.DistXZ(&pos) <= 0) {
        backPlane.m_n = &gTrackAroundNormal2;
        backPlane.Set(&backNormal, &fromBack);
        between = backPlane.DistXZ(&pos) >= 0;
      }
    }
  }
  return between;
}

/* The walk's guards, the first of the original file's .data (0x800C8454). */
int gTrackAroundGuard1 = 0;
int gTrackAroundGuard2 = 0;

/* This file's .sbss (0x800CB850; docs/data_map.md, ".bss"): two normals of
 * 16 bytes (a Vector3 and a word), each on 8. */
Vec4Padded gTrackAroundNormal1;
Vec4Padded gTrackAroundNormal2;
