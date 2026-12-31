#include "common.h"
#include "langimg/hud.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/strutil.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-37-langimg-chunk36.md). */

extern int gSignImages[];
extern int
    gWrongWaySigns[]; // not small: its address split, as the original loads it

int CModuleMr3::EntryFollowTrack(int index, RaceEntry *entry) {
  if (entry && (((u32)entry->m_flags >> 6) & 1) &&
      m_race->m_sections.m_count > 0) {
    Vector3 pos;
    TrackSection *sec;
    int pt, found, pastEnd;
    TrackSection *section, *lastSection;

    found = 0;
    {
      Matrix *matrix = entry->m_bike->m_matp;
      int x = matrix->t[0];
      int y = matrix->t[1];
      int z = matrix->t[2];

      entry->m_lastPt = entry->m_pt;
      entry->m_lastSec = entry->m_sec;
      pt = entry->m_pt;
      pos.vx = x;
      pos.vy = y;
      pos.vz = z;
    }
    sec = m_race->m_sections.SectionAt(entry->m_sec);
    pastEnd = entry->m_pastEnd;
    // deep 1: on into the next or previous sections
    if (m_race->m_sections.FindPointBehind(1, &sec, &pt, &pos, &found,
                                           &pastEnd)) {
      entry->m_pastLine = found;
      entry->m_sec = sec->m_id;
      entry->m_pt = pt;
      entry->m_pastEnd = pastEnd;
    }
    section = m_race->m_sections.SectionAt(entry->m_sec);
    lastSection = m_race->m_sections.SectionAt(entry->m_lastSec);
    if (!entry->m_crashing) {
      if (entry->m_sec == entry->m_lastSec) {
        if (entry->m_pt != entry->m_lastPt) {
          entry->m_bits.m_back = entry->m_pt < entry->m_lastPt;
          if (((u32)entry->m_flags >> 7) & 1) {
            // across the line: from the last fifth of a section into the
            // first of the one behind it (the points as fractions, 4.12)
            if (section->IsBehind(lastSection) &&
                (entry->m_pt << 12) / section->m_pointCount < FIXED(0.2) &&
                (entry->m_lastPt << 12) / lastSection->m_pointCount >
                    FIXED(0.8)) {
              entry->m_bits.m_back = 0;
            }
          } else if (section->IsBehind(lastSection) &&
                     (entry->m_lastPt << 12) / lastSection->m_pointCount <
                         FIXED(0.2) &&
                     (entry->m_pt << 12) / section->m_pointCount > FIXED(0.8)) {
            entry->m_bits.m_back = 1;
          }
        }
      } else if (lastSection && section &&
                 section->m_segment < lastSection->m_segment) {
        entry->m_bits.m_back = 0;
      }
    }
    WrongWay(index, entry, section);
  }
  if (entry->m_pointsRun == RACE_ENTRY_POINTS_RUN_UNKNOWN &&
      entry->m_sec != -1 && entry->m_pt != -1) {
    int gateSec, gatePt;
    TrackSection *gateSection, *section, *firstCounted;

    entry->m_toLine = 0;
    gateSec = m_race->m_sections.m_gates[0].m_sec;
    gateSection = m_race->m_sections.SectionAt(gateSec);
    gatePt = m_race->m_sections.m_gates[0].m_pt;
    section = m_race->m_sections.SectionAt(entry->m_sec);
    firstCounted = 0;
    if (gateSec == entry->m_sec) {
      if (entry->m_pt >= gatePt && m_race->m_settings->m_gridLap) {
        entry->m_toLine += gateSection->m_pointCount - (entry->m_pt - gatePt);
      } else {
        entry->m_toLine = gatePt - entry->m_pt;
      }
    } else {
      for (;;) {
        if ((section->m_flags >> TRACK_SECTION_COUNTED_SHIFT) & 1) {
          if (!firstCounted) {
            firstCounted = section;
          }
          if (section == gateSection) {
            entry->m_toLine += m_race->m_sections.m_gates[0].m_pt + 1;
            break;
          }
          entry->m_toLine += section->m_pointCount;
        }
        section = section->m_next;
        if (section == firstCounted) {
          break;
        }
      }
    }
    if (!m_race->m_settings->m_gridLap) {
      entry->m_pointsRun = -entry->m_toLine;
      entry->m_toLine = 0;
    } else {
      entry->m_pointsRun = 0;
    }
  }
  {
    int pt = entry->m_pt;
    int lastPt = entry->m_lastPt;
    int sec = entry->m_sec;
    int lastSec = entry->m_lastSec;

    if (pt != -1 && sec != -1 && lastPt != -1 && lastSec != -1) {
      TrackSection *section = m_race->m_sections.SectionAt(sec);
      TrackSection *lastSection = m_race->m_sections.SectionAt(lastSec);

      if (sec != lastSec) {
        if (section->m_segment != -1 && lastSection->m_segment != -1) {
          if (lastSection->m_segment < section->m_segment) {
            entry->m_pointsRun++;
          } else if (section->m_segment < lastSection->m_segment) {
            entry->m_pointsRun--;
          }
        }
      } else if (section->m_segment != -1 && pt != lastPt) {
        if (!lastPt && section->m_pointCount >> 1 < pt) {
          entry->m_pointsRun -= section->m_pointCount - pt;
        } else if (section->m_pointCount >> 1 < lastPt &&
                   pt < section->m_pointCount >> 1) {
          entry->m_pointsRun += pt + 1;
        } else {
          entry->m_pointsRun += pt - lastPt;
        }
      }
    }
  }
  return 0;
}

inline int Vector3::DotWhole(Vector3 *other) {
  return vx * other->vx + vy * other->vy + vz * other->vz;
}

void CModuleMr3::WrongWay(int index, RaceEntry *entry, TrackSection *section) {
  if (!m_replaying && (m_playerFlags[entry->m_index].b9) &&
      entry->m_index != -1) {
    int ahead = 1;

    if (section) {
      TrackPathPoint *point = section->Point(entry->m_pt);

      if (point && entry->m_bike) {
        Vector3 heading, dir;
        Matrix *matrix = entry->m_bike->m_matp;

        heading.Set(matrix->m[0][2], matrix->m[1][2], matrix->m[2][2]);
        point->Dir(&dir);
        ahead = (u32)dir.DotWhole(&heading) >> 31;
      }
    }
    if (!(entry->m_flagBytes[0] >> 7) || !ahead) {
      if (entry->m_lapProgress != -2) { // not blinking (race.h's codes)
        int player = entry->m_index;

        if (m_signs[player].m_image == gWrongWaySigns[0]) {
          m_signs[player].Release();
        }
      }
    } else if (!entry->m_crashing && entry->m_bike->Speed() >= 0 &&
               (entry->m_lastPt != 1 || entry->m_pt)) {
      ShowSign(1, entry->m_index, SECONDS(1.5)); // sign 1: the wrong way's
    }
  }
}

void CModuleMr3::ShowSign(int sign, int player, int ms) {
  HudSprite *sprite = &m_signs[player];

  sprite->m_x = m_signX;
  sprite->m_y = m_signY;
  sprite->m_image = gSignImages[sign];
  sprite->m_colour = RGB(0xFF, 0xFF, 0xFF); // white
  sprite->m_life = ms;
  sprite->m_align = VrmTexture::ALIGN_CENTRE;
  gHudVisibleList->Add(m_hudScreen[player], sprite, 5); // the item's id
}

int CModuleMr3::RacingUpdate() {
  Race *race = m_race;

  if (!(race->m_mode & Race::MODES_TRAINING)) {
    int found, i;
    RaceEntry *entry;

    found = 0;
    i = 0;
    entry = race->m_entries;
    do {
      // racing, not started or running (the modes after MODE_NOT_STARTED)
      if ((((u32)entry->m_flags >> 6) & 1) &&
          (u32)(entry->m_flagBytes[1] - RaceEntry::MODE_NOT_STARTED) < 2) {
        int kind = (int)(entry->m_flags << 26) >> 27;

        if (kind == RaceEntry::KIND_PLAYER || kind == RaceEntry::KIND_GHOST ||
            m_race->m_aiKeepsRacing) {
          found = 1;
        }
      }
      entry++;
    } while (!found && ++i < RACE_MAX_ENTRIES);
    if (!found) {
      RaceOver();
    }
  }
  return m_race->m_kind != Race::STATE_RACING &&
         m_race->m_kind != Race::STATE_REPLAYING;
}
