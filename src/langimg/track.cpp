#include "langimg/track.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "match.h"

/* The track (Track): the AI's groups, its gates, the race state's frame,
 * the bikes placed, seeking along it, the rings and ranks of the entries, the
 * gaps (and RacePos::Unset); GCC 2.91.66, -G5956, -fconserve-space, split
 * addresses, -fmove-all-movables -fwritable-strings, after the collisions'
 * file (collision.cpp) and before the frustum's (frustum.cpp)
 * (docs/source_files.md, docs/matching/issue-6-langimg-chunk05.md). */

/* The track's AI entries (kind 0x44) grouped by their m_474. */
void Track::GroupAi(CModuleMr3 *module) {
  Race *race;
  int i;
  int j;

  m_unused00 = 0;
  for (i = 0; i < TRACK_GROUP_COUNT; i++) {
    m_groupSize[i] = 0;
  }
  race = module->m_race;
  for (j = 0; j < RACE_MAX_ENTRIES; j++) {
    RaceEntry *entry = race->EntryAt(j);

    // racing (bit 6) and RaceEntry::KIND_AI (bits 1-5): one test of both
    if ((entry->m_flags & (RACE_ENTRY_KIND_MASK | RACE_ENTRY_FLAG_RACING)) ==
        (RACE_ENTRY_FLAG_RACING | RaceEntry::KIND_AI
                                      << RACE_ENTRY_KIND_SHIFT)) {
      MotoAi *ai = (MotoAi *)entry->m_bike;
      int group = ai->m_group;

      m_groups[group][m_groupSize[group]] = ai;
      m_groupSize[group]++;
    }
  }
}

/* Whether the track has its gates. */
int Track::HasGates() { return m_lists != 0; }

/* The old chunk_05, from Track::Reset: the track and the frustum's first
 * functions. (docs/matching/issue-6-langimg-chunk05.md) */

/* Sorts the race's AI entries racing by their m_474, and resets the
 * rest. */
void Track::Reset(CModuleMr3 *module) {
  int count[TRACK_GROUP_COUNT];
  Race *race;
  int i;
  int j;

  for (i = 0; i < TRACK_GROUP_COUNT; i++) {
    count[i] = 0;
  }
  race = module->m_race;
  for (j = 0; j < RACE_MAX_ENTRIES; j++) {
    RaceEntry *entry = race->EntryAt(j);

    // racing (bit 6) and RaceEntry::KIND_AI (bits 1-5): one test of both
    if ((entry->m_flags & (RACE_ENTRY_KIND_MASK | RACE_ENTRY_FLAG_RACING)) ==
        (RACE_ENTRY_FLAG_RACING | RaceEntry::KIND_AI
                                      << RACE_ENTRY_KIND_SHIFT)) {
      MotoAi *ai = (MotoAi *)entry->m_bike;
      int group = ai->m_group;

      m_groups[group][count[group]] = ai;
      count[group]++;
    }
  }
  m_ringFirst = 0;
  m_groupBehind = 0;
  m_playerPlace = 7;
  m_rivalGroup = -1;
  m_finalStretch = 0;
  m_lastRivalGroup = -1;
  m_magic = 0x12345678;
}

/* The race state's frame: the entries stepped, the places sorted, and the
 * ring's vectors reset. */
void Track::Update(CModuleMr3 *module) {
  RaceEntry *entry;
  int i;

  if (!m_enabled) {
    return;
  }
  LinkRing(module);
  entry = module->m_race->m_entries;
  m_rivalGroup = -1;
  for (i = 0; i < RACE_MAX_ENTRIES; i++, entry++) {
    int racing = entry->m_bits.m_racing;

    if (racing) {
      PlaceBike(i, module, 0);
    }
  }
  GroupBehind(m_ringFirst);
  RankGroups();
  MotoAi::s_pressureMax = 0;
  entry = m_ringFirst;
  if (entry->m_bike->m_racePos.m_next) {
    do {
      MotoBase *bike = entry->m_bike;

      bike->m_avoidPush.SetAll(0);
      bike->m_sidePush.SetAll(0);
      bike->m_sidePushOther.SetAll(0);
      entry = bike->m_racePos.m_next;
      bike->m_avoidSpeed = ONE;
    } while (entry != m_ringFirst);
  }
}

/* An entry's place on the track stepped (docs/matching/issue-6-langimg-
 * chunk05.md): the planes across the points behind and ahead of it (their
 * headings) moved back or on until it's between them, its distance along
 * the lap interpolated between theirs, its neighbours by place, and for the
 * player's kind the rival ahead and the last lap's flag. Not yet placed:
 * the nearest point found over the whole track, then stepped again. The
 * walks name the planes by the entry's fields (&place->m_n1), which the loop
 * hoists and CSE turns into copies of the outer pointers; every plane,
 * the search's included, is made by TrackGate::Plane with the point's address
 * written in the call. n2 is set again (&place->m_n2) just before the second
 * walk's test: the walk's hoisted &place->m_n2 is then a copy of n2's register,
 * as the original's, not place + 0x2C again. The track is `Track *const track`
 * (as a method's `this` would be): its stack slot is then unchanging, so
 * stores through pointers don't kill a reload of it (sched2 lifts the
 * reloads above them, and post-reload CSE copies $t2 for the rival's
 * call). */
// The plane through a track point, across its heading: its normal and distance

inline int TrackGate::Plane(Vector3 *n) {
  n->vx = rcossin_tbl[m_heading & 0xFFF][1];
  n->vy = 0;
  n->vz = rcossin_tbl[m_heading & 0xFFF][0];
  return -n->Dot(m_pos);
}

void Track::PlaceBike(int entryIndex, CModuleMr3 *module, int again) {
  Track *const track = this;
  Race *race = module->m_race;
  RaceEntry *entry = 0;

  if (entryIndex >= 0) {
    entry = &race->m_entries[entryIndex];
  }

  if (!track->m_enabled) {
    return;
  }
  {
    MotoBase *bike = entry->m_bike;
    RacePos *place = &bike->m_racePos;
    Vector3 *pos = &bike->m_pos;

    if (place->m_placed) {
      Vector3 *n1 = &bike->m_racePos.m_n1;
      TrackGateList *list1 = &track->m_lists[place->m_sec1];
      TrackGateList *list2 = &track->m_lists[place->m_sec2];
      Vector3 *n2;

      place->m_s1 = place->m_n1Offset + n1->Dot(*pos);
      n2 = &place->m_n2;
      while (place->m_s1 < 0) {
        place->m_n2.Set(place->m_n1);
        place->m_n2Offset = place->m_n1Offset;
        place->m_pt2 = place->m_pt1;
        place->m_sec2 = place->m_sec1;
        if (--place->m_pt1 < 0) {
          if (place->m_sec1) {
            place->m_pt1 = 0;
            break;
          }
          place->m_pt1 = list1->m_count - 1;
        }
        place->m_n1Offset = list1->m_gates[place->m_pt1].Plane(&place->m_n1);
        place->m_s1 = place->m_n1Offset + place->m_n1.Dot(*pos);
      }
      n2 = &place->m_n2;
      place->m_s2 = -(place->m_n2Offset + n2->Dot(*pos));
      while (place->m_s2 <= 0) {
        Vector3 *normal1 = &place->m_n1;
        int jumpTo = -1;

        normal1->Set(place->m_n2);
        place->m_n1Offset = place->m_n2Offset;
        place->m_sec1 = place->m_sec2;
        place->m_pt1 = place->m_pt2;
        place->m_pt2++;
        if (place->m_sec1 == 1 &&
            (entry->m_flags << 26 >> 27) == RaceEntry::KIND_PLAYER) {
          int jumpFrom = -1;

          if (gGameState.m_track == 2 || gGameState.m_track == 0) {
            jumpFrom = 29;
          } else if (gGameState.m_track == 4) {
            jumpFrom = 19;
          }
          if (jumpFrom != -1 && place->m_pt2 >= jumpFrom) {
            if (gGameState.m_track == 2) {
              jumpTo = 0xE8;
            } else if (gGameState.m_track == 0) {
              jumpTo = 0x46;
            } else if (gGameState.m_track == 4) {
              jumpTo = 0x1CD;
            }
          }
        }
        if (place->m_pt2 >= list2->m_count || jumpTo != -1) {
          if (!place->m_sec2) {
            place->m_pt2 = 0;
          } else {
            if (jumpTo != -1) {
              place->m_pt2 = jumpTo;
            } else {
              place->m_pt2 = list2->m_rejoin;
            }
            place->m_sec2 = 0;
            place->m_sec1 = 0;
            if ((place->m_pt1 = place->m_pt2 - 1) < 0) {
              place->m_pt1 = track->m_lists->m_count - 1;
            }
            place->m_n1Offset =
                track->m_lists[place->m_sec1].m_gates[place->m_pt1].Plane(
                    &place->m_n1);
          }
        }
        list2 = &track->m_lists[place->m_sec2];
        list1 = &track->m_lists[place->m_sec1];
        place->m_n2Offset = list2->m_gates[place->m_pt2].Plane(&place->m_n2);
        place->m_s2 = -(place->m_n2Offset + place->m_n2.Dot(*pos));
        place->m_s1 = place->m_n1Offset + normal1->Dot(*pos);
      }
      {
        int span;
        Race *raceNow;
        int placeIndex;

        place->m_dist = list1->m_gates[place->m_pt1].m_dist;
        span = track->m_lists[place->m_sec2].m_gates[place->m_pt2].m_dist -
               place->m_dist;
        if (span < 0) {
          span += track->m_lapLength;
        }
        if (!span) {
          place->m_frac = 0;
        } else {
          place->m_frac = (place->m_s1 << 12) / (place->m_s1 + place->m_s2);
        }
        place->m_dist += span * place->m_frac >> 12;
        raceNow = module->m_race;
        placeIndex = raceNow->m_placeOf[entryIndex];
        place->m_place = placeIndex;
        placeIndex++;
        if (placeIndex >= raceNow->m_racing) {
          place->m_behind = 0;
        } else {
          place->m_behind = raceNow->EntryAt(raceNow->m_byPlace[placeIndex]);
        }
        placeIndex -= 2;
        if (placeIndex < 0) {
          place->m_ahead = 0;
        } else {
          place->m_ahead = raceNow->EntryAt(raceNow->m_byPlace[placeIndex]);
        }
        if ((entry->m_flags << 26 >> 27) == RaceEntry::KIND_PLAYER) {
          RaceEntry *ahead;

          track->m_ringFirst = entry;
          track->m_playerPlace = ++placeIndex;
          ahead = place->m_ahead;
          if (ahead && (ahead->m_flags << 26 >> 27) == RaceEntry::KIND_AI) {
            MotoAi *aheadAi = (MotoAi *)ahead->m_bike;
            int group = aheadAi->m_group;

            if (track->m_groupBehind != group) {
              if (abs(track->Gap(place, &aheadAi->m_racePos)) <
                      track->m_rivalRange &&
                  track->m_lastRivalGroup != group) {
                track->m_rivalGroup = group;
                track->m_lastRivalGroup = group;
              }
            } else {
              track->m_lastRivalGroup = -1;
            }
          }
          if (entry->m_lap != -1) {
            track->m_finalStretch = 0;
            if ((u32)entry->m_lap >= (u32)(raceNow->m_laps - 1) &&
                entry->m_lapProgress > 0x1000000 * 9 / 10) { // 9/10 of a lap
              track->m_finalStretch = 1;
            }
          }
        }
      }
    } else if (track->HasGates()) {
      int bestList = -1;
      int bestPoint = -1;
      int bestDist = 0x7FFFFFFF;
      int list;

      for (list = 0; list < track->m_listCount; list++) {
        int point;

        for (point = 0; point < track->m_lists[list].m_count; point++) {
          Vector3 normal;
          int offset;

          offset = track->m_lists[list].m_gates[point].Plane(&normal);
          if (normal.Dot(*pos) + offset >= 0) {
            int dist;

            Vector3 span = *pos - track->m_lists[list].m_gates[point].m_pos;
            dist = span.Length();
            if (dist < bestDist) {
              bestList = list;
              bestPoint = point;
              bestDist = dist;
            }
          }
        }
      }
      place->m_sec1 = bestList;
      place->m_pt1 = bestPoint;
      place->m_n1Offset =
          track->m_lists[bestList].m_gates[bestPoint].Plane(&place->m_n1);
      place->m_pt2 = place->m_pt1 + 1;
      place->m_sec2 = place->m_sec1;
      if (place->m_pt2 >= track->m_lists[place->m_sec2].m_count) {
        if (!place->m_sec2) {
          place->m_pt2 = 0;
        } else {
          place->m_pt2 = track->m_lists[place->m_sec2].m_rejoin;
          place->m_sec2 = 0;
        }
      }
      place->m_n2Offset =
          track->m_lists[place->m_sec2].m_gates[place->m_pt2].Plane(
              &place->m_n2);
      place->m_placed = 1;
      PlaceBike(entryIndex, module, again);
    }
    if (again) {
      entry->m_bike->m_racePos.m_lastDist = entry->m_bike->m_racePos.m_dist;
    }
  }
}

/* The point after p of section s, wrapping to the section's rejoin point
 * of section 0 (Track::Seek finds it the same way). */
inline void Track::NextPoint(int *list, int *point) {
  (*point)++;
  if (*point >= m_lists[*list].m_count) {
    *point = 0;
    if (*list) {
      *point = m_lists[*list].m_rejoin;
      *list = 0;
    }
  }
}

inline int Track::InGateSpan(TrackGateList *lists, int list, int point,
                             int to) {
  // The entry as an integer sum with the index first: the original's addu has
  // the scaled index as its first operand
  TrackGateList *gates =
      (TrackGateList *)(list * (int)sizeof(TrackGateList) + (int)lists);
  int nextList = list;
  int dist = gates->m_gates[point].m_dist;

  if (to >= dist) {
    int nextPoint = point + 1;
    int nextDist;

    if (nextPoint >= gates->m_count) {
      nextPoint = 0;
      if (list) {
        nextPoint = gates->m_rejoin;
        nextList = 0;
      }
    }
    nextDist = lists[nextList].m_gates[nextPoint].m_dist;
    if (nextDist < dist) {
      nextDist += m_lapLength;
    }
    return to < nextDist;
  }
  return 0;
}

/* A lane's position and direction at distance to along the track: *sec and *pt
 * walked forward (or back) from distance from until to falls between a point
 * and the next, the fraction between them, then the positions at the previous
 * point, this one and the one after next (Track::LinePos), the direction
 * between the last two normalised. */
void Track::Seek(int from, int to, Vector3 *pos, Vector3 *dir, int *sec,
                 int *pt, int lane) {
  TrackGateList *lists;
  int list, point, dist, nextDist, frac;
  register int nextList asm(
      "$16"); // the original's $s0 (as a pseudo it ranks below np and the rest)
  int nextPoint;
  Vector3 behind;

  // Each search tests the point through InGateSpan given the lists as read
  // there; the table is the last search's read (tab set after each loop: CSE
  // then reuses the loop's load, where a table set in the loop's condition is
  // copied for InGateSpan in the first search)
  if (to - from > 0) {
    list = *sec;
    while (point = *pt, !InGateSpan(m_lists, list, point, to)) {
      *pt = point + 1;
      list = *sec;
      if (point + 1 >= m_lists[list].m_count) {
        if (!list) {
          *pt = 0;
          list = *sec;
        } else {
          *pt = m_lists[list].m_rejoin;
          *sec = 0;
          list = 0;
        }
      }
    }
    lists = m_lists;
  } else {
    while (list = *sec, point = *pt, !InGateSpan(m_lists, list, point, to)) {
      *pt = point - 1;
      if (point - 1 < 0 && !*sec) {
        *pt = m_lists[0].m_count - 1;
      }
    }
    lists = m_lists;
  }
  nextList = list;
  {
    TrackGateList *gates =
        (TrackGateList *)(nextList * (int)sizeof(TrackGateList) + (int)m_lists);
    int count = gates->m_count;

    // nextList given a new value once its count is read: GCSE's PRE no longer
    // keeps nextList * 4 from the test for the read after the wrap (the
    // original computes it again there, in the count test's delay slot). After
    // the wrap instead, the asm would start the join and reorg couldn't fill
    // that slot from it.
    OPAQUE(nextList);
    nextPoint = point + 1;
    if (nextPoint >= count) {
      nextPoint = 0;
      if (nextList) {
        nextPoint = gates->m_rejoin;
        nextList = 0;
      }
    }
  }
  nextDist = lists[nextList].m_gates[nextPoint].m_dist;
  dist = lists[list].m_gates[point].m_dist;
  if (nextDist < dist) {
    nextDist += m_lapLength;
  }
  {
    int span = nextDist - dist;

    frac = ((to - dist) << 12) / span;
  }
  LinePos(pos, list, point, lane, frac, 0);
  {
    int prevPoint = *pt;
    int prevList = *sec;

    prevPoint--;

    if (prevPoint < 0 && !prevList) {
      prevPoint = m_lists[0].m_count - 1;
    }
    LinePos(&behind, prevList, prevPoint, lane, frac, 0);
  }
  list = nextList;
  point = nextPoint;
  NextPoint(&list, &point);
  LinePos(dir, list, point, lane, frac, 0);
  *dir -= behind;
  dir->Normalize();
}

/* A position on the track: between point pt of section sec and the next
 * one (frac in 4.12), across in lane by its interpolated width along the
 * line's normal on the ground; that normal in dir if asked. The width is
 * set twice (`offset = offset1 << 9;` among the first heading's statements,
 * `offset -= offset0 << 9;` after across.vy's): set once, the shift was tied to
 * the byte's $a1 (group D51). */
void Track::LinePos(Vector3 *out, int sec, int pt, int lane, int frac,
                    Vector3 *dir) {
  TrackGateList *gates;
  TrackGateList *nextGates;
  int nextSec = sec;
  int nextPt = pt;
  int offset0, offset1, offset;
  Vector3 across, heading, start;

  NextPoint(&nextSec, &nextPt);
  gates = (TrackGateList *)(sec * (int)sizeof(TrackGateList) + (int)m_lists);
  offset0 = gates->m_lines[lane][pt].m_offset;
  nextGates =
      (TrackGateList *)(nextSec * (int)sizeof(TrackGateList) + (int)m_lists);
  offset1 = nextGates->m_lines[lane][nextPt].m_offset;
  offset = offset1 << 9;
  across.vx = rcossin_tbl[gates->m_gates[pt].m_heading & 0xFFF][1];
  across.vy = 0;
  offset -= offset0 << 9;
  across.vz = rcossin_tbl[gates->m_gates[pt].m_heading & 0xFFF][0];
  heading.vx = rcossin_tbl[nextGates->m_gates[nextPt].m_heading & 0xFFF][1];
  heading.vy = 0;
  heading.vz = rcossin_tbl[nextGates->m_gates[nextPt].m_heading & 0xFFF][0];
  offset *= frac;
  offset >>= 12;
  offset += offset0 << 9;
  heading -= across;
  heading *= frac;
  heading >>= 12;
  heading += across;
  heading.Normalize();
  across.vx = heading.vz;
  across.vz = -heading.vx;
  if (dir) {
    dir->Copy(across);
  }
  across *= offset;
  across >>= 12;
  start = m_lists[sec].m_gates[pt].m_pos;
  out->Set(m_lists[nextSec].m_gates[nextPt].m_pos);
  *out -= start;
  *out *= frac;
  *out >>= 12;
  *out += start;
  *out += across;
}

/* The highest kind index along an entry's chain, of the entries of kind 2. */
void Track::GroupBehind(RaceEntry *e) {
  RaceEntry *behind;

  m_groupBehind = 0;
  for (behind = e->m_bike->m_racePos.m_behind; behind;
       behind = behind->m_bike->m_racePos.m_behind) {
    int kind = behind->m_bits.m_kind;

    if (kind == RaceEntry::KIND_AI &&
        m_groupBehind < ((MotoAi *)behind->m_bike)->m_group) {
      m_groupBehind = ((MotoAi *)behind->m_bike)->m_group;
    }
  }
}

/* Links the racing entries into a ring by distance; returns the one
 * behind the biggest gap. */
RaceEntry *Track::LinkRing(CModuleMr3 *module) {
  RaceEntry *list[RACE_MAX_ENTRIES];
  RaceEntry *entry;
  int count = 0;
  int k;
  int i;
  int j;
  int last;

  entry = module->m_race->m_entries;
  for (k = 0; k < RACE_MAX_ENTRIES; k++, entry++) {
    int racing = entry->m_bits.m_racing;

    if (racing) {
      list[count++] = entry;
    }
  }
  last = count - 1;
  for (j = last; j > 0; j--) {
    RacePos *nextPos = &list[0]->m_bike->m_racePos;

    for (i = 0; i < j; i++) {
      RacePos *pos = nextPos;

      nextPos = &list[i + 1]->m_bike->m_racePos;
      if (pos->m_dist > nextPos->m_dist) {
        RaceEntry *swap = list[i];

        list[i] = list[i + 1];
        list[i + 1] = swap;
        nextPos = pos;
      }
    }
  }
  for (j = 1; j < last; j++) {
    MotoBase *bike = list[j]->m_bike;

    bike->m_racePos.m_next = list[j + 1];
    bike->m_racePos.m_prev = list[j - 1];
  }
  if (count >= 2) {
    int gap;
    int best;
    int now;

    MotoBase *lastBike = list[last]->m_bike;
    MotoBase *firstBike = list[0]->m_bike;

    lastBike->m_racePos.m_next = list[0];
    lastBike->m_racePos.m_prev = list[count - 2];
    firstBike->m_racePos.m_prev = list[last];
    firstBike->m_racePos.m_next = list[1];
    gap = abs(Gap(&list[last]->m_bike->m_racePos, &list[0]->m_bike->m_racePos));
    best = 0;
    i = last;
    for (j = 0; j < count; j++) {
      int pairGap =
          abs(Gap(&list[i]->m_bike->m_racePos, &list[j]->m_bike->m_racePos));

      if (gap < pairGap) {
        gap = pairGap;
        best = j;
      }
      i = j;
    }
    now = gTimer.m_gameTime;
    for (j = 0; j < count; j++) {
      MotoBase *bike = list[j]->m_bike;

      RaceEntry *lastPrev = bike->m_racePos.m_lastPrev;
      RaceEntry *next = bike->m_racePos.m_next;

      if (lastPrev && lastPrev == next &&
          now - list[j]->m_neighbourTime > SECONDS(10)) {
        list[j]->m_neighbourTime = now;
        list[j]->m_neighbourTurnPositive = 0;
      }
      list[j]->m_bike->m_racePos.m_lastPrev = list[j]->m_bike->m_racePos.m_prev;
    }
    return list[best];
  }
  if (count) {
    MotoBase *bike = list[0]->m_bike;

    bike->m_racePos.m_next = 0;
    bike->m_racePos.m_prev = 0;
  }
  return 0;
}

/* Sorts each kind's entries, furthest first, and gives them their places. */
void Track::RankGroups() {
  int k;

  for (k = 0; k < m_groupCount; k++) {
    int size = m_groupSize[k];
    int i;
    int j;

    for (j = size - 1; j > 0; j--) {
      for (i = 0; i < j; i++) {
        MotoAi *first = m_groups[k][i];
        MotoAi *second = m_groups[k][j];

        if (first->m_racePos.m_place < second->m_racePos.m_place) {
          m_groups[k][i] = second;
          m_groups[k][j] = first;
        }
      }
    }
    for (j = 0; j < size; j++) {
      m_groups[k][j]->m_racePos.m_groupRank = j;
    }
  }
}

/* How far b is ahead of a, within half a lap either way. */
int Track::Gap(RacePos *a, RacePos *b) {
  int gap = b->m_dist - a->m_dist;
  int half = m_lapLength >> 1;

  while (gap > half) {
    gap -= m_lapLength;
  }
  while (gap < -half) {
    gap += m_lapLength;
  }
  return gap;
}

void RacePos::Unset() {
  RacePos *self = this;
  self->m_n1.Set(RACE_POS_UNSET, RACE_POS_UNSET, RACE_POS_UNSET);
  self->m_n1Offset = RACE_POS_UNSET;
  self->m_s1 = RACE_POS_UNSET;
  self->m_frac = RACE_POS_UNSET;
  self->m_n2.Set(RACE_POS_UNSET, RACE_POS_UNSET, RACE_POS_UNSET);
  self->m_n2Offset = RACE_POS_UNSET;
  self->m_s2 = RACE_POS_UNSET;
  self->m_sec1 = RACE_POS_UNSET;
  self->m_pt1 = RACE_POS_UNSET;
  self->m_sec2 = RACE_POS_UNSET;
  self->m_pt2 = RACE_POS_UNSET;
  self->m_next = 0;
  self->m_prev = 0;
  self->m_lastPrev = 0;
  self->m_ahead = 0;
  self->m_behind = 0;
  self->m_placed = 0;
  self->m_lastDist = 0;
  self->m_dist = 0;
  self->m_unused58 = 0;
  self->m_lastPrev = 0;
  self->m_lane = 0;
  self->m_ahead = 0;
  self->m_behind = 0;
  self->m_groupRank = 0;
  self->m_place = 0;
}
