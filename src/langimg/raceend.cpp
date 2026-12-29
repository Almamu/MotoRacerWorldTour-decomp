#include "common.h"
#include "langimg/hud.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/strutil.h"

/* chunk_36's Mr3EndUpdate, built with -fno-gcse (GCC 2.91.66, -G8, split
 * addresses; docs/matching/issue-37-langimg-chunk36.md); chunk_36c goes on from
 * Mr3StartIdle. */

extern "C" {
extern int
    gWrongWaySigns[]; // not small: its address split, as the original loads it
}

/* The run's list searched for each player's entry (the first entry tested, then
 * the other four counted down: a rotated `while` with an exit) and its value
 * kept, then the step checked. The chunk's -fno-gcse is for this search: with
 * GCSE the list's address is kept across its join, where the original reads it
 * again. */
int Mr3EndUpdate(CModuleMr3 *o) {
  int busy = 1;
  int r = 0;
  Race *run;

  if (o->m_gameMenu->m_shown == 3 || o->m_gameMenu->m_keys.m_found != -1) {
    if (!(o->m_race->m_mode & 0x3D)) {
      RaceSortPlaces(o->m_race, o->m_replaying);
    }
    GameMenuFillScore(o->m_gameMenu, o->m_race);
    run = o->m_race;
  } else {
    run = o->m_race;
    busy = 0;
    if (run->m_1E39 == 1) {
      int k;

      for (k = 1; k >= 0; k--) {
        Record *found = 0;
        Record *e = run->m_record->m_best;
        int n = 5;

        while (e->m_racer != k) {
          if (!--n) {
            goto none;
          }
          e++;
        }
        found = e;
      none:
        if (!found) {
          e = &run->m_record->m_one;
          if (e->m_racer == k) {
            found = e;
          }
        }

        if (found) {
          gTeams[k].m_record = *(int *)found->m_name;
          run = o->m_race;
        }
      }
    }
  }
  if (run->m_kind == 7 || run->m_kind == 5) {
    Mr3ScriptStep *st = Mr3ScriptCurrent(o->m_script);

    if (!busy && st) {
      if ((u32)(st->m_kind - 2) < 3) {
        st->m_left = -1;
      } else if (st->m_kind == 10) {
        HudListRemoveId(gHud, 3);
        HudListRemoveId(gHud, 4);
      }
    }
    r = Mr3ScriptUpdate(o->m_script, o);
  }
  return r || busy;
}
