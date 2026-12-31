#include "common.h"
#include "langimg/hud.h"
#include "langimg/mr3.h"
#include "langimg/race.h"

/* chunk_36's CModuleMr3::EndUpdate, built with -fno-gcse (GCC 2.91.66, -G8,
 * split addresses; docs/matching/issue-37-langimg-chunk36.md); chunk_36c goes
 * on from CModuleMr3::StartIdle. */

extern int
    gWrongWaySigns[]; // not small: its address split, as the original loads it

/* The run's list searched for each player's entry (the first entry tested, then
 * the other four counted down: a rotated `while` with an exit) and its value
 * kept, then the step checked. The chunk's -fno-gcse is for this search: with
 * GCSE the list's address is kept across its join, where the original reads it
 * again. */
int CModuleMr3::EndUpdate() {
  int busy = 1;
  int scriptBusy = 0;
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
    if (run->m_updateTop5 == Race::TOP5_UPDATED) {
      int player;

      // each player's record (the last first), its initials kept
      for (player = MODULE_MR3_PLAYER_COUNT - 1; player >= 0; player--) {
        Record *found = 0;
        Record *record = run->m_record->m_best;
        int left = RECORD_TABLE_BEST_COUNT;

        while (record->m_racer != player) {
          if (!--left) {
            goto none;
          }
          record++;
        }
        found = record;
      none:
        if (!found) {
          record = &run->m_record->m_one;
          if (record->m_racer == player) {
            found = record;
          }
        }

        if (found) {
          gTeams[player].m_initialsWord = found->m_nameWord;
          run = m_race;
        }
      }
    }
  }
  if (run->m_kind == Race::STATE_FINISHED || run->m_kind == Race::STATE_OVER) {
    Mr3ScriptStep *step = m_script->Current();

    if (!busy && step) {
      if (step->m_kind >= Mr3ScriptStep::KIND_VICTORY_LAP &&
          step->m_kind <= Mr3ScriptStep::KIND_AUTOPILOT) {
        step->m_left = -1;
      } else if (step->m_kind == Mr3ScriptStep::KIND_WAIT_HUD) {
        gHudVisibleList->RemoveId(MR3_HUD_END_TEXT);
        gHudVisibleList->RemoveId(MR3_HUD_END_TEXT + 1);
      }
    }
    scriptBusy = m_script->Update(this);
  }
  return scriptBusy || busy;
}
