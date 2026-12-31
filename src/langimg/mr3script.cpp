#include "langimg/bike.h"
#include "langimg/music.h"
#include "langimg/seq.h"
#include "langimg/sfx.h"

/* The race's scripts (Mr3Script: the steps started, ended and stepped), between
 * the race entries' checkpoints (raceentry.cpp) and the race's drawing
 * (racedraw.cpp) in the original object
 * (docs/matching/issue-33-langimg-chunk32.md). */

void Mr3Script::Stop(CModuleMr3 *o) {
  EndStep(o);
  m_cur = -1;
}

void Mr3Script::Set(int i, int kind, int length, RaceEntry *b,
                    CobjetMotoHumain *c) {
  Mr3ScriptStep *step = &m_steps[i];

  step->m_kind = kind;
  step->m_length = length;
  step->m_entry = b;
  step->m_bike = c;
}

int Mr3Script::Start(CModuleMr3 *o, int i) {
  int started = 0;
  int n = m_count;

  if (i >= 0) {
    goto test;
  next:
    i++;
  test:
    if (i < n) {
      Mr3ScriptStep *step = &m_steps[i];
      int kind = step->m_kind;

      step->m_left = step->m_length;
      switch (kind) {
      case Mr3ScriptStep::KIND_HIDE_PLACES:
      case Mr3ScriptStep::KIND_WAIT_OVER:
      case Mr3ScriptStep::KIND_WAIT_SEQS:
      case Mr3ScriptStep::KIND_WAIT_HUD:
        started = 1;
        // falls through (with a break, GCC lays the cases out differently)
      case Mr3ScriptStep::KIND_WAIT:
        if (step->m_left >= 0) {
          started = 1;
        }
        break;
      case Mr3ScriptStep::KIND_VICTORY_LAP:
      case Mr3ScriptStep::KIND_AUTOPILOT:
        if (!o->m_replaying && !(o->m_race->m_mode & Race::MODES_GHOST)) {
          Race *race = o->m_race;
          RaceEntry *b = 0;

          if (race->m_humanEntries[0] >= 0) {
            b = &race->m_entries[race->m_humanEntries[0]];
          }
          if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED &&
              (!b->m_place || kind == Mr3ScriptStep::KIND_AUTOPILOT) &&
              race->m_ghostBike) {
            CobjetMotoHumain *aiBike, *old;

            if (kind == Mr3ScriptStep::KIND_VICTORY_LAP) {
              Music::Play(14, 0); // the victory's, the CD's track 15
            }
            old = (CobjetMotoHumain *)b->m_bike;
            aiBike = (CobjetMotoHumain *)o->m_race->m_ghostBike;
            step->m_entry = b;
            step->m_bike = (CobjetMotoHumain *)b->m_bike;
            b->m_bike = aiBike;
            // m_bits.m_kind (bits 1-5) set to the AI's
            b->m_flags = (b->m_flags & ~0x3E) | RaceEntry::KIND_AI << 1;
            aiBike->m_entry = b;
            ((MotoAi *)aiBike)->Copy((MotoAi *)old, o);
            step->m_left = step->m_length;
            started = 1;
          }
        }
        break;
      case Mr3ScriptStep::KIND_VICTORY_LAP_END: {
        Mr3ScriptStep *current = &m_steps[m_cur];

        if (current->m_kind == Mr3ScriptStep::KIND_VICTORY_LAP) {
          step->m_entry = current->m_entry;
          step->m_bike = current->m_bike;
          step->m_left = step->m_length;
          started = 1;
        }
        break;
      }
      case Mr3ScriptStep::KIND_STOP_BIKES: {
        Race *race = o->m_race;

        if (!(race->m_mode & Race::MODES_TWO_PLAYERS)) {
          RaceEntry *b = 0;

          if (race->m_humanEntries[0] >= 0) {
            b = &race->m_entries[race->m_humanEntries[0]];
          }
          if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
            started = 1;
            o->m_cameras[0]->m_swingState = Camera::SWING_WON;
            o->m_bikesState = 0;
            Sfx::StopRace();
          }
        }
        break;
      }
      case Mr3ScriptStep::KIND_SEQ:
        started = o->m_seqs->Start(o->m_steps->m_seqs[8], 1, 0, -1) != 0;
        break;
      case Mr3ScriptStep::KIND_NOTHING:
        break;
      }
      if (!started) {
        goto next;
      }
    }
  }
  m_cur = i;
  return started;
}

int Mr3Script::EndStep(CModuleMr3 *o) {
  int ended = 0;

  if (m_cur >= 0 && m_cur < m_count) {
    Mr3ScriptStep *step = &m_steps[m_cur];

    ended = 1;
    switch (step->m_kind) {
    case Mr3ScriptStep::KIND_WAIT:
    case Mr3ScriptStep::KIND_HIDE_PLACES:
    case Mr3ScriptStep::KIND_VICTORY_LAP:
    case Mr3ScriptStep::KIND_NOTHING:
    case Mr3ScriptStep::KIND_SEQ:
    case Mr3ScriptStep::KIND_WAIT_OVER:
    case Mr3ScriptStep::KIND_WAIT_SEQS:
    case Mr3ScriptStep::KIND_WAIT_HUD:
      break;
    case Mr3ScriptStep::KIND_VICTORY_LAP_END:
    case Mr3ScriptStep::KIND_AUTOPILOT: {
      RaceEntry *b = step->m_entry;
      CobjetMotoHumain *playerBike, *old;

      // m_bits.m_kind back to the player's
      b->m_flags = (b->m_flags & ~0x3E) | RaceEntry::KIND_PLAYER << 1;
      playerBike = step->m_bike;
      old = (CobjetMotoHumain *)b->m_bike;
      b->m_bike = playerBike;
      playerBike->m_entry = b;
      // PlaceFrom called with the module in $a2 as well
      ((void (*)(CobjetMotoHumain *, CobjetMotoHumain *,
                 CModuleMr3 *))&CobjetMotoHumain::PlaceFrom)(playerBike, old,
                                                             o);
      break;
    }
    case Mr3ScriptStep::KIND_STOP_BIKES:
      o->m_bikesState = 1;
      break;
    }
  }
  if (ended) {
    CModuleMr3::s_introDone = 1;
  }
  return ended;
}

// The search is a goto loop: written as a for or a while, GCC copies its first
// test before it.
int Mr3Script::Update(CModuleMr3 *o) {
  int running = 0;

  if (m_cur >= 0 && m_cur < m_count) {
    Mr3ScriptStep *step = &m_steps[m_cur];
    int done = 0;

    running = 1;
    switch (step->m_kind) {
    case Mr3ScriptStep::KIND_WAIT_OVER:
      step->m_left -= gTimer.m_elapsed;
      done =
          step->m_left < 0 && (o->m_race->m_kind >= Race::STATE_OVER &&
                               o->m_race->m_kind <= Race::STATE_ENTRY_ARRIVED);
      break;
    case Mr3ScriptStep::KIND_WAIT_HUD:
      // the players' texts (ShowFinish's ids, 3 + the player)
      done = !gHudVisibleList->HasId(3) && !gHudVisibleList->HasId(4);
      break;
    case Mr3ScriptStep::KIND_WAIT_SEQS: {
      Seq *seq = o->m_seqs->m_first;
      int found = 0;

      if (seq) {
        do {
          // those of modes 5 to 7 still running; m_state << 30, as below
          if ((u32)(seq->m_mode - 5) < 3 && (seq->m_state << 30)) {
            found = 1;
            break;
          }
          seq = seq->m_next;
        } while (seq);
      }
      done = !found;
      break;
    }
    case Mr3ScriptStep::KIND_HIDE_PLACES:
      o->HidePlaces();
      done = 1;
      break;
    case Mr3ScriptStep::KIND_VICTORY_LAP_END:
    case Mr3ScriptStep::KIND_AUTOPILOT:
      step->m_left -= gTimer.m_elapsed;
      if (step->m_left < 0) {
        done = 1;
        o->m_bikesState = -1;
        Sfx::StopRace();
      }
      break;
    case Mr3ScriptStep::KIND_WAIT:
    case Mr3ScriptStep::KIND_VICTORY_LAP:
      step->m_left -= gTimer.m_elapsed;
      if (gReplayIntroSkipFlag || step->m_left < 0) {
        done = 1;
      }
      break;
    case Mr3ScriptStep::KIND_STOP_BIKES:
      if (o->m_cameras[0]->m_swingState == Camera::SWING_NONE) {
        done = 1;
      }
      break;
    case Mr3ScriptStep::KIND_SEQ:
      // m_state << 30: the original tests the two bits with sll; written
      // !m_state, GCC uses andi
      if (!o->m_steps->m_seqs[8] || !(o->m_steps->m_seqs[8]->m_state << 30)) {
        done = 1;
      }
      break;
    case Mr3ScriptStep::KIND_NOTHING:
      break;
    }
    if (done) {
      EndStep(o);
      running = Start(o, m_cur + 1);
    }
    if (!running) {
      o->m_gameMenu->m_keys.m_loopAfter = -1;
    }
  }
  return running;
}

Mr3ScriptStep *Mr3Script::Current() {
  Mr3ScriptStep *step = 0;

  if (m_cur >= 0 && m_cur < m_count) {
    step = &m_steps[m_cur];
  }
  return step;
}
