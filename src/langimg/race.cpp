#include "common.h"
#include "langimg/bike.h"
#include "langimg/cockpit.h"
#include "langimg/display.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "mulshift.h"
#include <libgte.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

/* The race: its entries' times, places and laps, the seats and their bikes
 * made and freed, the records, the tracks' kinds and the ranking by points
 * (Race), GCC 2.91.66, -G5956, split addresses, -fmove-all-movables
 * -fwritable-strings: its own file before the race entries' (raceentry.cpp),
 * linked where it was (docs/source_files.md;
 * docs/matching/issue-32-langimg-chunk31.md). */

extern int *gTrackTypes;

/* The race's tables reset. */
void Race::ResetTimes() {
  int i;
  int j;

  for (i = 0; i < RACE_MAX_ENTRIES; i++) {
    m_byPlace[i] = -1;
    m_placeOf[i] = -1;
    m_aiEntries[i] = -1;
    for (j = 0; j < RACE_MAX_LAPS; j++) {
      m_lapTimes[i][j] = (u32)-1;
    }
    if (!gRace->m_replaying) {
      for (j = 0; j < RACE_MAX_LAPS; j++) {
        m_endLapTimes[i][j] = (u32)-1;
        m_endTimes[i] = -1;
      }
    }
    for (j = 0; j < TRACK_MAX_GATES; j++) {
      m_splits[i][j].Clear();
    }
  }
  for (i = 0; i < RACE_MAX_PLAYERS; i++) {
    m_topSpeedTime[i] = -1;
    m_topSpeedShown[i] = -1;
  }
  m_hudRedraw = 0;
  m_endStatus = 0;
  m_racing = 0;
  m_clock = -1;
  m_replayFlags = 0;
}

/* qsort's comparisons: the keys without their entry's index */
int Race::CompareDown(const void *a, const void *b) {
  int x = *(const int *)a & ~RACE_PLACE_ENTRY_MASK;
  int y = *(const int *)b & ~RACE_PLACE_ENTRY_MASK;

  return y - x;
}

int Race::CompareUp(const void *a, const void *b) {
  return (*(const int *)a & ~RACE_PLACE_ENTRY_MASK) -
         (*(const int *)b & ~RACE_PLACE_ENTRY_MASK);
}

// The mode is read into an int and compared as a u8 (the original's andi 0xFF
// before the tests of MODE_ARRIVED, MODE_ELIMINATED and MODE_NOT_STARTED). The
// lists are indexed by their counts (racing[racingCount++], out[outCount++]):
// the first list's address is then a giv set after the loop's others (the
// original's addiu $s4 after $t3 and $fp; *pa++ from a pointer set in the
// loop's init came before them) and the second's a hoisted invariant spilled
// after the givs (0x70). The last loops reuse i for each bike's index (the
// original's $s1, i's register, which gives i, the lap and the first list's
// pointer their saved registers); the lap is read as one sum, the loop's steps
// entry first. The point's -1 is tested as a short (else CSE stores the -1
// constant's register, not the point's). The division's dividend is read into
// fraction before it is shifted (the original's $a3), and an arrived entry's
// value or'd into a variable of its own (the shift stays in $v0, the or in
// $v1).
/* The race's order: the bikes racing (by lap, then by where they are on
 * their segment), the ones arrived, then the others by time, each group
 * sorted, into m_byPlace and each bike's place into m_placeOf. The keys
 * (PLACE_*) hold the entry's index in their low bits. */
void Race::SortPlaces(int unused) {
  int racing[RACE_MAX_ENTRIES];
  int out[RACE_MAX_ENTRIES];
  int arrived[RACE_MAX_ENTRIES];
  u32 racingCount, outCount, arrivedCount;
  int i;
  int trial, freestyle;
  int *key;
  int (*compare)(const void *, const void *);
  RaceEntry *entry;

  memset(racing, 0, sizeof(racing));
  memset(out, 0, sizeof(out));
  memset(arrived, 0, sizeof(arrived));
  racingCount = 0;
  arrivedCount = 0;
  outCount = 0;
  trial = m_mode & MODES_TRIAL;
  freestyle = m_mode & MODES_FREESTYLE;
  for (i = 0, entry = m_entries; i < RACE_MAX_ENTRIES; entry++, i++) {
    m_placeOf[i] = -1;
    if (entry->Racing()) {
      int mode = entry->m_flagBytes[1]; // its mode (RaceEntry::SetMode)

      if (mode == RaceEntry::MODE_NOT_STARTED ||
          mode == RaceEntry::MODE_RUNNING) {
        if (!trial && !freestyle) {
          int lap = entry->m_lap + 1;
          TrackSection *section = m_sections.SectionAt(entry->m_sec);

          if (section) {
            register int point asm("$5") = entry->m_pt; // the original's $a1
            int segment = section->m_segment;

            // m_lapProgress's blink codes (-1 to -3, MapMarker::Draw): -1 on
            // no point, -2 on a section of no segment
            if ((short)point == -1) {
              racing[racingCount++] = (lap << RACE_PLACE_LAP_SHIFT) | i;
              entry->m_lapProgress = point;
            } else if (segment == -1) {
              racing[racingCount++] = (lap << RACE_PLACE_LAP_SHIFT) | i;
              entry->m_lapProgress = -2;
            } else if (entry->m_pastLine >= 0) {
              int stepLength = section->Point(point)->m_step * 4;
              int fraction = entry->m_pastLine;

              // how far it is past the point, in 4096ths of its step
              fraction = (fraction << 12) / stepLength;

              if (fraction >= ONE) {
                fraction = ONE - 1;
              }
              EntryLapProgress(entry, section, fraction);
              racing[racingCount++] =
                  (lap << RACE_PLACE_LAP_SHIFT) |
                  (entry->m_raceProgress << RACE_PLACE_PROGRESS_SHIFT) | i;
            }
          }
        }
      } else if ((u8)mode == RaceEntry::MODE_ARRIVED) {
        int value, arrivedKey;

        if (freestyle) {
          value = entry->m_points << RACE_PLACE_PROGRESS_SHIFT;
        } else {
          value = entry->m_time << RACE_PLACE_PROGRESS_SHIFT;
        }
        arrivedKey = value | i;
        arrived[arrivedCount++] = arrivedKey;
      } else if ((u8)mode == RaceEntry::MODE_ELIMINATED ||
                 (u8)mode == RaceEntry::MODE_NOT_STARTED) {
        out[outCount++] = (entry->m_time << RACE_PLACE_PROGRESS_SHIFT) | i;
      }
    }
  }
  if (freestyle) {
    compare = Race::CompareDown;
  } else {
    compare = Race::CompareUp;
  }
  m_racing = 0;
  if (racingCount >= 2) {
    qsort(racing, racingCount, sizeof(int), Race::CompareDown);
  }
  if (outCount >= 2) {
    qsort(out, outCount, sizeof(int), Race::CompareDown);
  }
  if (arrivedCount >= 2) {
    qsort(arrived, arrivedCount, sizeof(int), compare);
  }
  for (key = arrived; arrivedCount; arrivedCount--) {
    i = *key++ & RACE_PLACE_ENTRY_MASK;
    m_placeOf[i] = m_racing;
    m_byPlace[m_racing++] = i;
  }
  for (key = racing; racingCount; racingCount--) {
    i = *key++ & RACE_PLACE_ENTRY_MASK;
    m_placeOf[i] = m_racing;
    m_byPlace[m_racing++] = i;
  }
  for (key = out; outCount; outCount--) {
    i = *key++ & RACE_PLACE_ENTRY_MASK;
    m_placeOf[i] = m_racing;
    m_byPlace[m_racing++] = i;
  }
}

/* Where entry is along its segment: the segment's start plus its length times
 * the fraction of it run (in 2048ths: 0x800 the whole), plus fraction (in
 * 4096ths of a point's step). The segment's number in a local (t's loaded
 * first, compared second), the distance into it taken in place, the divisor in
 * a local. */
void Race::EntryLapProgress(RaceEntry *entry, TrackSection *section,
                            int fraction) {
  int pointCount = section->m_pointCount;
  int segment = section->m_segment;
  u32 segmentFraction;
  int lapProgress;
  int pointsRun;

  if (pointCount >= 2) {
    u32 point = entry->m_pt;
    int lineSection = m_sections.m_gates[0].m_sec;

    if (entry->m_sec == lineSection) {
      u32 linePoint = m_sections.m_gates[0].m_pt;

      if (point >= linePoint) {
        point -= linePoint;
        segmentFraction = (point << 11) / (pointCount - linePoint);
      } else {
        segment = m_sections.m_lineSegment;
        segmentFraction = (point << 11) / linePoint;
      }
    } else {
      segmentFraction = (point << 11) / (pointCount - 1);
    }
  } else {
    segmentFraction = 0x800;
  }
  entry->m_lapProgress =
      m_sections.m_segStart[segment] +
      MULSHIFT(segmentFraction, m_sections.m_segSpan[segment], 11);
  lapProgress =
      entry->m_lapProgress +
      MULSHIFT(fraction, m_sections.m_segSpan[segment] / section->m_pointCount,
               12);
  pointsRun = entry->m_pointsRun;
  entry->m_lapProgress = lapProgress;
  entry->m_lastLapProgress = lapProgress;
  if (pointsRun != RACE_ENTRY_POINTS_RUN_UNKNOWN) {
    int raceLength = m_length + entry->m_toLine;

    // in 0x40000ths of the race, the fraction's 4096ths as 64ths of a point
    entry->m_raceProgress =
        (pointsRun << 18) / raceLength + (fraction << 6) / raceLength;
  }
}

/* Each entry's kind from its seat, then its place on the grid: the players'
 * by the race's mode, the other racing ones in the first free places. */
void Race::SetupSeats(Mr3RaceArgs *args) {
  int gridEntry[16]; // by place on the grid: its entry, -1 none
  int i, place;

  for (i = RACE_MAX_ENTRIES - 1; i >= 0; i--) {
    RaceEntry *entry = &m_entries[i];
    RaceEntry::RaceEntryBits bits;

    gridEntry[i] = -1;
    entry->SetMode(RaceEntry::MODE_UNUSED);
    bits = entry->m_bits;
    bits.m_kind = gGameState.m_seats[i].m_kind;
    bits.m_racing = (u32)bits.m_kind != RaceEntry::KIND_NONE;
    entry->m_bits = bits;
    if (entry->Kind() == RaceEntry::KIND_PLAYER) {
      if (m_mode == MODE_TRIAL_2P || m_mode == MODE_FREESTYLE_2P ||
          gGameState.m_mode == GameState::MODE_DRAGSTER) {
        place = i;
      } else if (gGameState.m_mode == GameState::MODE_TRAFFIC) {
        // the first player at the back of the five, the second in front
        place = i == 0 ? RACE_MAX_ENTRIES - 1 : 0;
      } else {
        // the seat's colour is its place (read signed, lb)
        place = (s8)gGameState.m_seats[i].m_colour;
      }
      entry->m_grid = place;
      gridEntry[place] = i;
    }
  }
  for (i = RACE_MAX_ENTRIES - 1, place = 0; i >= 0; i--) {
    RaceEntry *entry = &m_entries[i];

    if (entry->Racing()) {
      if (entry->Kind() != RaceEntry::KIND_PLAYER) {
        while (place < RACE_GRID_PLACES && gridEntry[place] != -1) {
          place++;
        }
        entry->m_grid = place;
        gridEntry[place++] = i;
      }
    }
  }
}

/* Each seat's bike: the players' (the first seats) from m_seatBikes when that
 * many entries are the players', the others their own index. */
void Race::SetupSeatBikes() {
  int i;

  for (i = RACE_MAX_ENTRIES - 1; i >= 0; i--) {
    if (i < RACE_MAX_PLAYERS) {
      if (i < CountKind(RaceEntry::KIND_PLAYER)) {
        gGameState.m_seats[i].m_bike = gGameState.m_seatBikes[i];
        goto done;
      }
    }
    gGameState.m_seats[i].m_bike = i;
  done:
    m_entries[i].m_number = i;
  }
}

/* The entries' points saved to the game state's (by seat), or loaded from
 * them. */
void Race::KeepPoints(int load) {
  RaceEntry *entry = m_entries;
  int i = 0;

  if (load) {
    for (; i < RACE_MAX_ENTRIES; i++) {
      entry->m_points = gGameState.m_points[i];
      entry++;
    }
  } else {
    for (; i < RACE_MAX_ENTRIES; i++) {
      gGameState.m_points[i] = entry->m_points;
      entry++;
    }
  }
}

/* An entry's bike made for its kind (RaceEntry::KIND_*), placed and named,
 * with its five collision positions. */
MotoBase *Race::MakeBike(const char *name, int kind) {
  MotoBase *bike = 0;
  Vector3 pos;
  SVector angles;

  pos.Zero();
  angles.vx = 0;
  angles.vy = 0;
  angles.vz = 0;
  switch (kind) {
  case -1: // none either
  case RaceEntry::KIND_NONE:
    break;
  case RaceEntry::KIND_AI:
    bike = new MotoAi;
    break;
  case RaceEntry::KIND_PLAYER:
  case RaceEntry::KIND_GHOST:
    bike = new CobjetMotoHumain;
    break;
  }
  if (bike) {
    ((Cobjet *)bike)->SetLods(&pos, &angles, 0);
    bike->m_pos.Set(pos);
    bike->m_angles = angles;
    ((Cobjet *)bike)->SetRotationXYZ(&bike->m_angles, &bike->m_pos);
    ((CName *)bike)->Set(name);
    bike->m_bodyColl = new CollPos;
    bike->m_aheadColl = new CollPos;
    bike->m_behindColl = new CollPos;
    bike->m_frontColl = new CollPos;
    bike->m_rearColl = new CollPos;
    // shown; 0x10000 set and 4 cleared too, their meaning unknown
    bike->m_flags = (bike->m_flags | 0x10000 | CNamed::FLAG_SHOWN) & ~4;
  }
  return bike;
}

/* The entries' bikes made and named, each entry listed by its kind and given
 * its kind's next team; the ghost's "Moto X" too. */
void Race::MakeBikes() {
  char name[32];
  RaceEntry *entry = m_entries;
  int i;

  m_humanCount = 0;
  m_ghostCount = 0;
  m_aiCount = 0;
  for (i = 0; i < RACE_MAX_PLAYERS; i++) {
    m_humanEntries[i] = -1;
  }
  {
    // The byte array walked by a pointer, its -1 set before the loop.
    s8 none = -1;
    s8 *ghostEntry;

    for (i = 0, ghostEntry = m_ghostEntries; i >= 0; i--) {
      *ghostEntry-- = none;
    }
  }
  for (i = 0; i < RACE_MAX_ENTRIES; i++) {
    m_aiEntries[i] = -1;
  }
  for (i = 0; i < RACE_MAX_ENTRIES; i++, entry++) {
    if (entry->Racing()) {
      sprintf(name, "Moto %d", i + 1);
      entry->m_info = m_info;
      // its kind read as Kind() does, written out: through the inline, GCC
      // keeps the kind in another register and the tests' order changes
      entry->m_bike = MakeBike(name, (entry->m_flags << 26) >> 27);
      if (entry->m_bike) {
        int kind = (entry->m_flags << 26) >> 27;

        if (kind == RaceEntry::KIND_PLAYER) {
          m_humanEntries[m_humanCount] = i;
          entry->SetTeam(RaceEntry::TEAM_PLAYER + m_humanCount);
          m_humanCount++;
        } else if (kind == RaceEntry::KIND_GHOST) {
          m_ghostEntries[m_ghostCount] = i;
          entry->SetTeam(m_ghostCount + RaceEntry::TEAM_GHOST);
          m_ghostCount++;
        } else if (kind == RaceEntry::KIND_AI) {
          m_aiEntries[m_aiCount] = i;
          entry->SetTeam(m_aiCount + RaceEntry::TEAM_AI);
          m_aiCount++;
        }
      } else {
        entry->m_flags &= ~RACE_ENTRY_FLAG_RACING;
      }
    }
  }
  if (m_humanCount && m_mode == MODE_RACE) {
    MotoBase *ghostBike = MakeBike("Moto X", RaceEntry::KIND_AI);

    m_ghostBike = ghostBike;
    if (ghostBike) {
      ghostBike->m_top = 1;
    }
  }
}

void Race::FreeBikes() {
  int i;
  RaceEntry *entry = m_entries;

  i = 0;
  while (i < RACE_MAX_ENTRIES) {
    if (entry->m_bike) {
      delete entry->m_bike;
      entry->m_bike = 0;
    }
    entry->m_shadows.Free();
    entry->m_riderShadow.Free();
    i++;
    entry++;
  }
  if (m_ghostBike) {
    delete m_ghostBike;
    m_ghostBike = 0;
  }
}

/* An entry's lap time (or its points) put in the track's one record, while
 * racing. */
int Race::EntryRecord(int k) {
  int set = 0;

  if (m_record && m_kind == STATE_RACING) {
    RaceEntry *entry = &m_entries[k];

    if (entry->Racing()) {
      u8 mode = entry->m_flagBytes[1];

      if (mode != RaceEntry::MODE_ELIMINATED &&
          mode != RaceEntry::MODE_UNUSED) {
        int value;
        char *initials;

        if (m_record->m_lowFirst) {
          value = m_lapTimes[k][entry->m_lap];
        } else {
          value = entry->m_points;
        }
        initials = entry->m_recordName;
        set = m_record->SetOne(value, initials, -1 /* no grid place */,
                               entry->m_index);
        if (set && m_updateTop5) {
          m_updateTop5 = TOP5_UPDATED;
        }
      }
    }
  }
  return set;
}

int Race::TrackKind(int track) { return Race::KindOfType(gTrackTypes[track]); }

int Race::KindOfType(int type) {
  int kind = Race::TRACK_NONE;

  switch (type) {
  case RaceSettings::DISCIPLINE_NONE:
    break;
  case RaceSettings::DISCIPLINE_MOTOCROSS:
    kind = Race::TRACK_MOTOCROSS;
    break;
  case RaceSettings::DISCIPLINE_TRIAL:
    kind = Race::TRACK_TRIAL;
    break;
  case RaceSettings::DISCIPLINE_FREESTYLE:
    kind = Race::TRACK_FREESTYLE;
    break;
  case RaceSettings::DISCIPLINE_SUPERCROSS:
    kind = Race::TRACK_SUPERCROSS;
    break;
  case RaceSettings::DISCIPLINE_SPEED:
    kind = Race::TRACK_SPEED;
    break;
  case RaceSettings::DISCIPLINE_DRAGSTER:
    kind = Race::TRACK_DRAGSTER;
    break;
  }
  return kind;
}

int Race::ComparePoints(const void *a, const void *b) {
  int x = *(const int *)a & ~RACE_RANK_ENTRY_MASK;
  int y = *(const int *)b & ~RACE_RANK_ENTRY_MASK;

  return y - x;
}

void Race::ClearRanking() {
  int i;

  for (i = RACE_MAX_ENTRIES - 1; i >= 0; i--) {
    m_rankByPoints[i] = -1;
  }
}

/* The entries in the race, ordered by their points (RANK_* keys). */
void Race::RankByPoints() {
  int count = 0;
  int i;

  ClearRanking();
  for (i = RACE_MAX_ENTRIES - 1; i >= 0; i--) {
    // Racing() written out: through the inline, the loop walks the entries
    // another way
    if (((u32)m_entries[i].m_flags >> RACE_ENTRY_RACING_SHIFT) & 1) {
      m_rankByPoints[count++] =
          i | (m_entries[i].m_points << RACE_RANK_POINTS_SHIFT);
    }
  }
  if (count >= 2) {
    qsort(m_rankByPoints, count, sizeof(int), Race::ComparePoints);
  }
  for (i = count - 1; i >= 0; i--) {
    m_rankByPoints[i] &= RACE_RANK_ENTRY_MASK;
  }
}

int Race::RankOf(int index) {
  int i = RACE_MAX_ENTRIES - 1;
  int *ranked = &m_rankByPoints[RACE_MAX_ENTRIES - 1];

  for (; i >= 0; i--) {
    if (*ranked-- == index) {
      goto found;
    }
  }
  return -1;
found:
  return i;
}
