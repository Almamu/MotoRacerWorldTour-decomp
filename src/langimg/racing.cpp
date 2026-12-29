#include "common.h"
#include "langimg/hud.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/strutil.h"
#include "langimg/track.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-37-langimg-chunk36.md). */

extern "C" {

extern int gSignImages[];
extern int
    gWrongWaySigns[]; // not small: its address split, as the original loads it
}

int Mr3EntryFollowTrack(CModuleMr3 *o, int x, RaceEntry *b) {
  if (b && (((u32)b->m_flags >> 6) & 1) && o->m_race->m_sections.m_count > 0) {
    Vector3 pos;
    TrackSection *sec;
    int pt, found, k;
    TrackSection *a, *c;

    found = 0;
    {
      MATRIX *ps = b->m_bike->m_matp;
      int px = ps->t[0];
      int py = ps->t[1];
      int pz = ps->t[2];

      b->m_lastPt = b->m_pt;
      b->m_lastSec = b->m_sec;
      pt = b->m_pt;
      pos.vx = px;
      pos.vy = py;
      pos.vz = pz;
    }
    sec = TrackSectionAt(&o->m_race->m_sections, b->m_sec);
    k = b->m_pastEnd;
    if (TrackFindPointBehind(&o->m_race->m_sections, 1, &sec, &pt, &pos, &found,
                             &k)) {
      b->m_pastLine = found;
      b->m_sec = sec->m_id;
      b->m_pt = pt;
      b->m_pastEnd = k;
    }
    a = TrackSectionAt(&o->m_race->m_sections, b->m_sec);
    c = TrackSectionAt(&o->m_race->m_sections, b->m_lastSec);
    if (!b->m_crashing) {
      if (b->m_sec == b->m_lastSec) {
        if (b->m_pt != b->m_lastPt) {
          b->m_bits.m_back = b->m_pt < b->m_lastPt;
          if (((u32)b->m_flags >> 7) & 1) {
            if (TrackSectionIsBehind(a, c) &&
                (b->m_pt << 12) / a->m_pointCount < 0x333 &&
                (b->m_lastPt << 12) / c->m_pointCount >= 0xCCD) {
              b->m_bits.m_back = 0;
            }
          } else if (TrackSectionIsBehind(a, c) &&
                     (b->m_lastPt << 12) / c->m_pointCount < 0x333 &&
                     (b->m_pt << 12) / a->m_pointCount >= 0xCCD) {
            b->m_bits.m_back = 1;
          }
        }
      } else if (c && a && a->m_segment < c->m_segment) {
        b->m_bits.m_back = 0;
      }
    }
    Mr3WrongWay(o, x, b, a);
  }
  if (b->m_pointsRun == -0x7FFF && b->m_sec != -1 && b->m_pt != -1) {
    int sec0, pt0;
    TrackSection *start, *e, *first;

    b->m_toLine = 0;
    sec0 = o->m_race->m_sections.m_gates[0].m_sec;
    start = TrackSectionAt(&o->m_race->m_sections, sec0);
    pt0 = o->m_race->m_sections.m_gates[0].m_pt;
    e = TrackSectionAt(&o->m_race->m_sections, b->m_sec);
    first = 0;
    if (sec0 == b->m_sec) {
      if (b->m_pt >= pt0 && o->m_race->m_settings->m_gridLap) {
        b->m_toLine += start->m_pointCount - (b->m_pt - pt0);
      } else {
        b->m_toLine = pt0 - b->m_pt;
      }
    } else {
      for (;;) {
        if ((e->m_04 >> 1) & 1) {
          if (!first) {
            first = e;
          }
          if (e == start) {
            b->m_toLine += o->m_race->m_sections.m_gates[0].m_pt + 1;
            break;
          }
          b->m_toLine += e->m_pointCount;
        }
        e = e->m_next;
        if (e == first) {
          break;
        }
      }
    }
    if (!o->m_race->m_settings->m_gridLap) {
      b->m_pointsRun = -b->m_toLine;
      b->m_toLine = 0;
    } else {
      b->m_pointsRun = 0;
    }
  }
  {
    int pt = b->m_pt;
    int lpt = b->m_lastPt;
    int sec = b->m_sec;
    int lsec = b->m_lastSec;

    if (pt != -1 && sec != -1 && lpt != -1 && lsec != -1) {
      TrackSection *a = TrackSectionAt(&o->m_race->m_sections, sec);
      TrackSection *c = TrackSectionAt(&o->m_race->m_sections, lsec);

      if (sec != lsec) {
        if (a->m_segment != -1 && c->m_segment != -1) {
          if (c->m_segment < a->m_segment) {
            b->m_pointsRun++;
          } else if (a->m_segment < c->m_segment) {
            b->m_pointsRun--;
          }
        }
      } else if (a->m_segment != -1 && pt != lpt) {
        if (!lpt && a->m_pointCount >> 1 < pt) {
          b->m_pointsRun -= a->m_pointCount - pt;
        } else if (a->m_pointCount >> 1 < lpt && pt < a->m_pointCount >> 1) {
          b->m_pointsRun += pt + 1;
        } else {
          b->m_pointsRun += pt - lpt;
        }
      }
    }
  }
  return 0;
}

static inline void SetVec36(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

static inline int Dot36(Vector3 *a, Vector3 *b) {
  return a->vx * b->vx + a->vy * b->vy + a->vz * b->vz;
}

void Mr3WrongWay(CModuleMr3 *o, int x, RaceEntry *b, TrackSection *l) {
  if (!o->m_replaying && (o->m_playerFlags[b->m_index].b9) &&
      b->m_index != -1) {
    int ahead = 1;

    if (l) {
      TrackPathPoint *e = TrackSectionPoint(l, b->m_pt);

      if (e && b->m_bike) {
        Vector3 v, d;
        MATRIX *p = b->m_bike->m_matp;

        SetVec36(&v, p->m[0][2], p->m[1][2], p->m[2][2]);
        TrackPointDir(e, &d);
        ahead = (u32)Dot36(&d, &v) >> 31;
      }
    }
    if (!(b->m_flagBytes[0] >> 7) || !ahead) {
      if (b->m_lapProgress != -2) {
        int k = b->m_index;

        if (o->m_signs[k].m_image == gWrongWaySigns[0]) {
          // through a pointer: the index's offset plus the race, as the
          // original adds them
          VtEntry *v = &(o->m_signs + k)->m_0C[5];

          ((void (*)(void *))v->m_func)((char *)&o->m_signs[k] + v->m_delta);
        }
      }
    } else if (!b->m_crashing && MotoBaseSpeed(b->m_bike) >= 0 &&
               (b->m_lastPt != 1 || b->m_pt)) {
      Mr3ShowSign(o, 1, b->m_index, 1500);
    }
  }
}

void Mr3ShowSign(CModuleMr3 *o, int i, int s, int a) {
  Mr3Part *p = &o->m_signs[s];

  p->m_x = o->m_signX;
  p->m_y = o->m_signY;
  p->m_image = gSignImages[i];
  p->m_colour = 0xFFFFFF;
  p->m_showTime = a;
  p->m_align = 0x10;
  HudListAdd(gHud, o->m_hudScreen[s], (HudItem *)p, 5);
}

int Mr3RacingUpdate(CModuleMr3 *o) {
  Race *r = o->m_race;

  if (!(r->m_mode & 3)) {
    int found, i;
    RaceEntry *b;

    found = 0;
    i = 0;
    b = r->m_entries;
    do {
      if ((((u32)b->m_flags >> 6) & 1) && (u32)(b->m_flagBytes[1] - 1) < 2) {
        int k = (int)(b->m_flags << 26) >> 27;

        if (k == 1 || k == 3 || o->m_race->m_1E38) {
          found = 1;
        }
      }
      b++;
    } while (!found && ++i < 5);
    if (!found) {
      Mr3RaceOver(o);
    }
  }
  return o->m_race->m_kind != 3 && o->m_race->m_kind != 4;
}
