#include "common.h"
#include "langimg/hud.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/strutil.h"

/* chunk_36's CModuleMr3::EndUpdate, built with -fno-gcse (GCC 2.91.66, -G8,
 * split addresses; docs/matching/issue-37-langimg-chunk36.md); chunk_36c goes
 * on from CModuleMr3::StartIdle. */

extern "C" {
extern int
    gWrongWaySigns[]; // not small: its address split, as the original loads it
}

/* The run's list searched for each player's entry (the first entry tested, then
 * the other four counted down: a rotated `while` with an exit) and its value
 * kept, then the step checked. The chunk's -fno-gcse is for this search: with
 * GCSE the list's address is kept across its join, where the original reads it
 * again. */
int CModuleMr3::EndUpdate() {
  int busy = 1;
  int r = 0;
  Race *run;

  if (m_gameMenu->m_shown == CModuleGameMenu::SHOWN_KEYS ||
      m_gameMenu->m_keys.m_found != -1) {
    if (!(m_race->m_mode & (Race::MODES_STUNTS | Race::MODE_TRAINING))) {
      m_race->SortPlaces(m_replaying);
    }
    m_gameMenu->FillScore(m_race);
    run = m_race;
  } else {
    run = m_race;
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
          gTeams[k].m_record = found->m_nameWord;
          run = m_race;
        }
      }
    }
  }
  if (run->m_kind == Race::STATE_FINISHED || run->m_kind == Race::STATE_OVER) {
    Mr3ScriptStep *st = m_script->Current();

    if (!busy && st) {
      if (st->m_kind >= Mr3ScriptStep::KIND_VICTORY_LAP &&
          st->m_kind <= Mr3ScriptStep::KIND_AUTOPILOT) {
        st->m_left = -1;
      } else if (st->m_kind == Mr3ScriptStep::KIND_WAIT_HUD) {
        gHudVisibleList->RemoveId(3);
        gHudVisibleList->RemoveId(4);
      }
    }
    r = m_script->Update(this);
  }
  return r || busy;
}
