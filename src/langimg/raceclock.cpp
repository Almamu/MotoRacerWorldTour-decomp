#include "common.h"
#include "langimg/display.h"
#include "langimg/gamestate.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/race.h"
#include "langimg/racehud.h"
#include "langimg/racepanel.h"
#include "langimg/replay.h"
#include "langimg/seq.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "match.h"

/* The game's code built with GCC 2.91.66: more of the race
 * (docs/matching/issue-35-langimg-chunk34.md). */

extern int *gPlacePoints; // the data file's root 5: points by place (300, 100,
                          // 60, 30, 0)

// A championship's last stages whose podium opens one more bonus race
// (RaceOver): m_flagPtrs' index of the flag it sets (by GameState::SetFlagPtrs,
// a stage's own is the stage, FinalStage's numbering)
enum {
  BONUS_TRAFFIC_2 = 9, // m_flags[4] (ValidTraffic2): the first championship's
                       // third stage, with ValidDragster1 and ValidTraffic set
  BONUS_TRIAL_2 = 10   // m_flags[1] (ValidTrial2): the second's third (5),
                       // with ValidFreeStyle and ValidTrial set
};

// The file's strings, CModuleMr3's static members: raceplaces.cpp reads three
// of them ("FinalPosition", "PointsRanking", "Bonus"), and they're this file's
// data, before chunk_35's. Their declarations (mr3.h) are unsized, so none is
// taken for small data.
char CModuleMr3::s_finalPositionName[] = "FinalPosition";
char CModuleMr3::s_pointsRankingName[] = "PointsRanking";
char CModuleMr3::s_endOfRaceStatusName[] = "EndOfRaceStatus";
char CModuleMr3::s_bonusName[] = "Bonus";
char CModuleMr3::s_updateTop5Name[] = "UpdateTop5";
char CModuleMr3::s_replayPresentName[] = "Replay_Present";
char CModuleMr3::s_replayStartingName[] = "Replay_Starting";
char CModuleMr3::s_replayBestLapName[] = "Replay_BestLap";
char CModuleMr3::s_replayClasTourName[] = "Replay_ClasTour";
char CModuleMr3::s_replayReplayName[] = "Replay_Replay";

// The second word through pointers: CSE then folds both words' addresses into
// the record's and the race's (0x44(rec), 0x1DFC(race)), as the original's; the
// shorts stay off the pointers. Workarounds (group D34b): the source pointer
// pinned to the original's $a2 and kept from CSE (OPAQUE: pinned alone, the
// shorts were read off the record, 0x48(rec)), the words read through the plain
// src so they still fold, and the first short's temporary pinned to the
// original's $a0 (in $v0 it left $a0 to the pointer). With the pointer in $a2,
// the m_lapTimes loop's -1 also goes into its entry test's delay slot, as the
// original's ($a2 is no longer live at the branch's target).
// A record's fields, copied one by one
inline void Record::CopyFrom(Record *src) {
  register Record *pinned asm("$6") = src;

  OPAQUE(pinned);
  if (pinned) {
    m_value = src->m_value;
    int *destName = (int *)m_name;
    int *srcName = (int *)src->m_name;
    *destName = *srcName;
    {
      register short racer asm("$4") = pinned->m_racer;

      m_racer = racer;
    }
    m_grid = pinned->m_grid;
  }
}

// A time added to, kept at most Race::TIME_MAX
inline void CModuleMr3::AddTime(u32 *time, u32 dt) {
  u32 sum = *time + dt;

  if (sum < Race::TIME_MAX) {
    *time = sum;
  } else {
    *time = Race::TIME_MAX;
  }
}

void CModuleMr3::StartCountdown() {
  int i;

  m_race->m_kind = Race::STATE_COUNTDOWN;
  gDisplayTable.GetDisplay(m_display);
  for (i = 0; i < 2; i++) { // the players'
    RaceEntry *entry = m_race->EntryAt(m_playerEntry[i]);

    if (entry && entry->m_bike) {
      Vector3 bikePos = entry->m_bike->Cobjet::m_pos;

      m_cameras[i]->m_at.Set(bikePos);
    }
  }
  m_steps->m_clockOn = 1;
  m_steps->m_stepRunning = 0;
  m_hudRedraw |= 1;
}

void CModuleMr3::StartRacing() {
  if (m_replaying) {
    m_race->m_kind = Race::STATE_REPLAYING;
  } else {
    m_race->m_kind = Race::STATE_RACING;
  }
  RaceStart();
}

void CModuleMr3::EntryFinished(RaceEntry *b, int k) {
  // places count from 0: 2 is third
  if (b->Kind() == RaceEntry::KIND_PLAYER) {
    if (b->m_place >= 2) {
      b->m_startTrack = RaceEntry::TRACK_BEATEN;
    } else if (b->m_place >= 4) {
      b->m_startTrack = RaceEntry::TRACK_BEATEN_FAR;
    }
  }
  if (b->Kind() == RaceEntry::KIND_PLAYER) {
    // the last place with the finish's sound: third alone, first for two
    int lastCheered = !(m_race->m_mode & Race::MODES_TWO_PLAYERS) << 1;

    if (lastCheered >= b->m_place) {
      Sfx::Play(Sfx::SOUND_FINISH, Sfx::VOLUME_MAX);
    }
  }
  if ((m_race->m_mode & Race::MODES_TWO_PLAYERS) && !b->m_place) {
    gGameState.m_wins[k]++;
  }
  if (b->m_index != -1) {
    int racing = 0;
    Race *race = m_race;
    RaceEntry *first = race->m_entries;
    RaceEntry *entry = &race->m_entries[Race::MAX_ENTRIES - 1];

    do {
      if (((u32)entry->m_flags >> 6) & 1) { // m_bits.m_racing
        racing++;
      }
    } while (entry-- != first);
    if (racing >= 2 && b->m_place < 3) { // on the podium, not alone
      ShowFinish(b, k);
    }
  }
}

// The race's end: lap times and records saved, the champion's bonus times and
// flags, then the results menu set up. Matched by groups X1 to D34b
// (docs/matching/issue-35-langimg-chunk34.md); the workarounds are the asm
// aliases above and in Record::CopyFrom, its two pins and OPAQUE, and one
// CLOBBER_REG in the champion block.
void CModuleMr3::RaceOver() {
  int allOut; // the players' entries are all out

  if ((m_race->m_mode & Race::MODE_TIME_ATTACK) && s_ghostReplay.m_written) {
    m_race->EntryAt(m_race->m_kind3Entries[0])->m_time =
        s_ghostReplay.m_raceTime;
  }
  if (!(m_race->m_mode & (Race::MODES_STUNTS | Race::MODE_TRAINING))) {
    m_race->SortPlaces(m_replaying);
  }
  if (m_replaying) {
    int i;
    i = Race::MAX_ENTRIES - 1;
    do {
      m_race->m_entries[i].m_time = m_race->m_endTimes[i];
    } while (--i >= 0);
  } else {
    int i;
    RecordTable *rec;

    allOut = 0;
    if (m_race->CountKind(RaceEntry::KIND_PLAYER) > 0) {
      int place;

      allOut = 1;
      {
        int j = 0;
        RaceEntry *e = m_race->m_entries;

        for (; j < Race::MAX_ENTRIES; j++, e++) {
          if (e->m_bits.m_racing &&
              e->m_bits.m_kind == RaceEntry::KIND_PLAYER &&
              e->m_flagBytes[1] != RaceEntry::MODE_ELIMINATED) {
            allOut = 0;
          }
        }
      }
      if (allOut) {
        ShowFinish(m_race->EntryAt(m_race->m_humanEntries[0]),
                   m_race->m_humanEntries[0]);
      }
      place = -1;
      if (m_race->m_humanEntries[0] != -1) {
        place = m_race->m_placeOf[m_race->m_humanEntries[0]];
      }
      SetVar(s_finalPositionName, &gGameState.m_raceVarFinalPosition, place);
    }
    m_replayInput->AddEvent(ReplayInput::EVENT_RACE_OVER, 0);
    gGameState.m_raceFinished = !allOut;
    if (!allOut) {
      Sfx::Play(Sfx::SOUND_RACECOMPLETED, Sfx::VOLUME_MAX);
    }
    {
      Race *race = m_race;

      RaceEntry *e = race->m_entries;
      int j;

      for (j = 0; j < Race::MAX_ENTRIES; e++, j++) {
        if (((u32)e->m_flags >> 6) & 1) { // m_bits.m_racing
          e->m_points += e->m_pointsToAdd;
          e->m_pointsToAdd = 0;
        }
      }
    }
    {
      int j = Race::MAX_ENTRIES - 1;

      do {
        m_race->m_endTimes[j] = m_race->m_entries[j].m_time;
      } while (--j >= 0);
    }
    if (m_race->m_record) {
      for (i = m_race->CountKind(RaceEntry::KIND_PLAYER) - 1; i >= 0; i--) {
        RaceEntry *b = m_race->EntryAt(m_race->m_humanEntries[i]);

        if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
          int score;

          if (m_race->m_record->m_lowFirst) {
            score = b->m_time;
          } else {
            score = b->m_points;
          }
          if (score > 0) {
            int index = b->m_index;
            char *name = b->m_recordName;
            int grid = b->m_grid;

            if (m_race->m_record->Insert(score, name, grid, index) &&
                m_race->m_updateTop5) {
              m_race->m_updateTop5 = 1;
            }
          }
        }
      }
    }
    int champ = gGameState.m_mode == GameState::MODE_CHAMPIONSHIP;

    if (champ && gGameState.m_bonus == -1) {
      int j = 0;

      // Workaround: read plain (one lw macro, its -1 in the slot of the
      // the mode test's branch, as the original's), the race pointer took $a0
      // everywhere; $a0 clobbered while it is live keeps it in the original's
      // $t0 (group D34b)
      CLOBBER_REG("$4");
      RaceEntry *b = m_race->m_entries;

      for (; j < Race::MAX_ENTRIES; b++, j++) {
        int place = m_race->m_placeOf[j];

        if (place != -1 && (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED ||
                            b->Kind() != RaceEntry::KIND_PLAYER)) {
          int points = gPlacePoints[place];

          b->m_points += points;
        }
        gGameState.m_places[j] = m_race->m_byPlace[j];
      }
      m_race->RankByPoints();
      SetVar(s_pointsRankingName, &gGameState.m_raceVarPointsRanking,
             m_race->RankOf(0));
    }
    m_race->m_endStatus =
        allOut ? Race::END_STATUS_OUT : Race::END_STATUS_ARRIVED;
    SetVar(s_endOfRaceStatusName, &gGameState.m_raceVarEndOfRaceStatus,
           m_race->m_endStatus);
    if ((m_race->m_mode & Race::MODE_TIME_ATTACK) &&
        s_recordingPath.m_written) {
      int player = m_race->m_humanEntries[0];

      if (m_race->m_entries[player].m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
        int j;

        s_recordingPath.m_raceTime = m_race->m_entries[player].m_time;
        for (j = 0; j < Race::MAX_LAPS; j++) {
          s_recordingPath.m_lapTimes[j] = m_race->m_lapTimes[player][j];
        }
      }
    }
    *(DemoLapTimes *)m_race->m_endLapTimes =
        *(DemoLapTimes *)m_race->m_lapTimes;
    {
      int j;

      for (j = m_race->CountRacing() - 1; j >= 0; j--) {
        RaceEntry *b = m_race->EntryAt(j);

        if (b && b->m_lap < Race::MAX_LAPS) {
          m_race->m_endLapTimes[j][b->m_lap] = (u32)-1;
        }
      }
    }
    rec = m_race->m_record;
    if (rec) {
      ((Record *)m_race->m_bestLap)->CopyFrom(&rec->m_one);
    } else {
      ((Record *)m_race->m_bestLap)->Clear();
    }
    m_race->m_endClock = m_race->m_clock;
    if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP &&
        gGameState.m_bonus == -1 && m_race->RankOf(0) < 3 &&
        Championship::CurrentAtLastRace()) {
      int flag = gGameState.FinalStage(); // the flag the podium sets

      // the hardest difficulty (2) and the championships' first two (0, 1)
      if (gGameState.m_difficulty == 2) {
        if (gGameState.m_settings.m_curChamp == 0) {
          if (flag == gGameState.m_difficulty &&
              gGameState.m_settings.m_flags[5] &&
              gGameState.m_settings.m_flags[3]) {
            flag = BONUS_TRAFFIC_2;
          }
        } else if (gGameState.m_settings.m_curChamp == 1 && flag == 5 &&
                   gGameState.m_settings.m_flags[2] &&
                   gGameState.m_settings.m_flags[0]) {
          flag = BONUS_TRIAL_2;
        }
      }
      if (flag != -1 && *gGameState.m_flagPtrs[flag] == 0) {
        SetVar(s_bonusName, &gGameState.m_raceVarBonus, flag);
        gGameState.m_settings.m_flagIndex = flag;
      }
    }
  }
  if (!gGameState.m_demo) {
    int step;

    if (!m_replaying && !gGameState.m_raceFinished) {
      Music::Play(0x11, 0); // the CD's track 18, the players all out
    }
    // the race's end's script; its length -1 for none
    step = 0;
    if (m_replaying) {
      m_script->Set(step, Mr3ScriptStep::KIND_WAIT, SECONDS(5), 0, 0);
    } else {
      if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
        m_script->Set(0, Mr3ScriptStep::KIND_WAIT, SECONDS(5), 0, 0);
        m_script->Set(1, Mr3ScriptStep::KIND_HIDE_PLACES, -1, 0, 0);
        step = 3;
        m_script->Set(2, Mr3ScriptStep::KIND_WAIT_OVER, SECONDS(1), 0, 0);
      } else {
        m_keptView = m_cameras[0]->m_viewKind;
        SetCameraView(0, Camera::VIEW_DEFAULT);
        if (m_race->m_mode == Race::MODE_FREESTYLE) {
          step = 1;
          m_script->Set(0, Mr3ScriptStep::KIND_WAIT, SECONDS(3), 0, 0);
        } else if (!(m_race->m_mode &
                     (Race::MODES_STUNTS | Race::MODE_TRAINING))) {
          int racing = m_race->CountRacing();

          step = 1;
          if (racing >= 2 && !gGameState.m_raceVarFinalPosition) {
            m_script->Set(0, Mr3ScriptStep::KIND_VICTORY_LAP, SECONDS(18), 0,
                          0);
            step = 2;
            m_script->Set(1, Mr3ScriptStep::KIND_VICTORY_LAP_END, SECONDS(1), 0,
                          0);
          } else {
            m_script->Set(0, Mr3ScriptStep::KIND_AUTOPILOT, SECONDS(18), 0, 0);
          }
        }
        m_script->Set(step++, Mr3ScriptStep::KIND_SEQ, -1, 0, 0);
        m_script->Set(step++, Mr3ScriptStep::KIND_WAIT, SECONDS(1), 0, 0);
      }
      m_script->Set(step++, Mr3ScriptStep::KIND_WAIT_SEQS, -1, 0, 0);
      m_script->Set(step, Mr3ScriptStep::KIND_WAIT_HUD, -1, 0, 0);
    }
    m_script->Start(this, 0);
    if (gGameState.m_raceFinished) {
      m_race->m_kind = Race::STATE_FINISHED;
    } else {
      m_race->m_kind = Race::STATE_OVER;
    }
    if (!m_replaying) {
      // The results' keys (GameMenuKeys::KEY_*, RaceReset adds them)
      if (!gGameState.m_raceFinished) {
        GameMenuKey *key;
        // each key's m_bits as a word: m_d (bits 8-9) cleared but for
        // KEY_EMPTY's (m_key, bits 12 on)
        u32 *bits = (u32 *)&m_gameMenu->m_keys.m_keys[0].m_bits;
        int j;

        j = 6; // m_keys'
        do {
          if ((*bits & 0x300) && (*bits & ~0xFFF) != 0x1000) {
            *bits &= ~0x300;
          }
          bits += sizeof(GameMenuKey) / sizeof(u32);
        } while (--j);
        key = m_gameMenu->m_keys.Find(GameMenuKeys::KEY_EMPTY);
        key->m_sound = -1;
        key->m_bits.m_a = 0;
        key->m_bits.m_b = 0;
        key->m_bits.m_c = 0;
        key->m_length = SECONDS(3);
        key->m_bits.m_d = 1;
      } else {
        CModuleGameMenu *menu;
        GameMenuKey *key;
        GameMenuKey *found;

        SetVar(s_updateTop5Name, &gGameState.m_raceVarUpdateTop5,
               m_race->m_updateTop5);
        menu = m_gameMenu;
        if (menu->m_keys.m_count > 0) {
          if (gGameState.m_bonus != -1) {
            found = menu->m_keys.Find(GameMenuKeys::KEY_CHAMP);
            if (found) {
              found->m_bits.m_e = 0;
            }
          }
          if (!(m_race->m_mode & Race::MODES_TWO_PLAYERS)) {
            Race *race;

            key = m_gameMenu->m_keys.Find(GameMenuKeys::KEY_RESULTS);
            key->m_length = SECONDS(10);
            key->m_bits.m_d = 1;
            race = m_race;
            if (!race->EntryAt(race->m_humanEntries[0])->m_place &&
                race->m_mode != Race::MODE_FREESTYLE &&
                race->m_mode != Race::MODE_TRIAL) {
              found = m_gameMenu->m_keys.Find(GameMenuKeys::KEY_EMPTY);

              if (found) {
                found->m_bits.m_e = 0;
              }
            }
            key->m_sound = -1;
            key->m_bits.m_a = 0;
            key->m_bits.m_b = 0;
            key->m_bits.m_c = 0;
          }
          found = m_gameMenu->m_keys.Find(GameMenuKeys::KEY_END_RACE);
          if (found) {
            found->m_bits.m_e = m_race->CountRacing() >= 2;
          }
          found = m_gameMenu->m_keys.Find(GameMenuKeys::KEY_TOP5);

          if (found) {
            found->m_bits.m_e = m_race->m_updateTop5 == 1;
          }
        }
      }
      m_gameMenu->ShowResults(m_race);
      TakeInput(0);
    }
  } else {
    m_race->m_kind = Race::STATE_FINISHED;
  }
}

// The intro's sequences are the steps' first 8 (1 also outside a replay; 2 and
// 7 have the replay's captions)
int CModuleMr3::NextIntroSeq() {
  Mr3Step *steps;
  int step, started;

  m_steps->m_idx++;
  steps = m_steps;
  step = steps->m_idx;
  started = 0;
  if (m_replaying || step == 1) {
    started = 1;
  }
  if (step < 8 && *m_stepSeqsOn != -1 && step != -1) {
    if (started && m_seqs->Start(steps->m_seqs[step], 1, 0, -1)) {
      if (m_replaying) {
        int duration = m_steps->m_seqs[step]->m_duration;

        if (step == 2) {
          m_gameMenu->ShowCaption(s_replayPresentName, duration, 1, 0, 0, 1);
        } else if (step == 7) {
          m_gameMenu->ShowCaption(s_replayStartingName, duration, 1, 0, 1, 1);
        }
      }
      m_camCut[0] = 2;
      started = 1;
    } else {
      started = NextIntroSeq();
    }
  } else {
    started = 0;
    m_steps->m_idx = -1;
  }
  return started;
}

int CModuleMr3::IntroUpdate() {
  if (m_race->m_kind == Race::STATE_INTRO) {
    Mr3Step *steps = m_steps;

    if (steps->m_idx == -1) {
      StartCountdown();
    } else {
      Seq *seq = steps->m_seqs[steps->m_idx];

      if (seq) {
        int state = seq->m_state;

        if (state) {
          goto done;
        }
      }
      if (!NextIntroSeq()) {
        StartCountdown();
      }
    }
  }
done:
  return m_race->m_kind != Race::STATE_INTRO;
}

int CModuleMr3::ClockUpdate() {
  int dt = gTimer.m_frameMs;
  int started;

  m_race->m_clock += dt;
  started = 0;
  if (!m_steps->m_lastSecondSeq && m_race->m_clock > -SECONDS(1)) {
    m_steps->m_lastSecondSeq = 1;
    m_seqs->Start(m_steps->m_seqs[10], 1, 0, -1);
  }
  if (m_race->m_clock >= 0) {
    started = 1;
    if (m_race->m_kind == Race::STATE_COUNTDOWN) {
      StartRacing();
    }
    if ((m_race->m_kind >= Race::STATE_OVER &&
         m_race->m_kind <= Race::STATE_ENTRY_ARRIVED)) {
      goto end;
    }
    m_race->m_timeLimit -= dt;
    if (m_race->m_timeLimit < 0) {
      int mode = RaceEntry::MODE_UNUSED; // the players' entries' at the end

      if (m_race->m_mode == Race::MODE_FREESTYLE ||
          m_race->m_mode == Race::MODE_FREESTYLE_2P) {
        mode = RaceEntry::MODE_ARRIVED;
      } else if (m_race->m_mode == Race::MODE_TRIAL ||
                 gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
        mode = RaceEntry::MODE_ELIMINATED;
      }
      if (mode) {
        int i;
        RaceEntry *b;

        for (i = 0, b = m_race->m_entries; i < Race::MAX_ENTRIES; i++, b++) {
          if (b->m_bits.m_racing &&
              b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
            b->SetMode(mode);
          }
        }
        if (mode == RaceEntry::MODE_ARRIVED &&
            (m_race->m_mode & Race::MODES_FREESTYLE)) {
          Race *race = m_race;
          RaceEntry *first = race->EntryAt(race->m_humanEntries[0]);

          if (race->m_mode & Race::MODE_FREESTYLE) {
            if (!m_replaying) {
              first->m_place = 0;
            }
            EntryFinished(first, 0);
          } else {
            RaceEntry *second = race->EntryAt(race->m_humanEntries[1]);

            if (!m_replaying) {
              first->m_place = first->m_points < second->m_points;
              second->m_place = second->m_points < first->m_points;
            }
            EntryFinished(first, m_race->m_humanEntries[0]);
            EntryFinished(second, m_race->m_humanEntries[1]);
          }
        }
      }
    }
  }
end:
  return started;
}

int CModuleMr3::EntryAddTime(int k) {
  RaceEntry *b = m_race->EntryAt(k);

  if (b && b->m_flagBytes[1] == RaceEntry::MODE_RUNNING) {
    u32 dt = gTimer.m_rawMs;
    u32 *lapTime;

    AddTime(&b->m_time, dt);
    lapTime = 0;
    if (b->m_lap == -1 && m_race->m_settings->m_lapZeroFromStart) {
      lapTime = &m_race->m_lapTimes[k][0];
    } else if (b->m_lap >= 0) {
      lapTime = &m_race->m_lapTimes[k][b->m_lap];
    }
    if (lapTime) {
      AddTime(lapTime, dt);
    }
    if (gGameState.m_demo && gGameState.m_demoTime < m_race->m_clock) {
      b->SetMode(RaceEntry::MODE_ARRIVED);
    }
  }
  return 1;
}

int CModuleMr3::EntryPassGate(int k, RaceEntry *b) {
  int passed = 0;
  TrackSections *sections = &m_race->m_sections;

  if (sections->m_count > 0) {
    if (b->m_flagBytes[0] >> 7) { // m_bits.m_back, read unsigned
      passed = 1;
    } else if (sections->m_lastGate != -1) {
      TrackPoint *gate;
      s8 *info;
      int split;

      sections->SectionAt(b->m_sec);
      gate = &sections->m_gates[b->m_nextGate];
      if (!sections->SectionAt(gate->m_sec)) {
        b->m_nextGate--;
      }
      if (b->m_sec == gate->m_sec && b->m_sec == b->m_lastSec &&
          b->m_pt >= gate->m_pt && b->m_lastPt < gate->m_pt) {
        if (!m_replaying && k == m_race->m_humanEntries[0]) {
          if (!b->m_nextGate) {
            m_replayInput->AddEvent(ReplayInput::EVENT_LAP, b->m_lap + 1);
          } else {
            m_replayInput->AddEvent(ReplayInput::EVENT_GATE, b->m_nextGate);
          }
        }
        // the gate's bytes: the seconds it adds by difficulty (0-2), then its
        // split, or -1
        info = sections->m_gateInfo[b->m_nextGate];
        {
          int bonus = info[gGameState.m_difficulty];

          if (!k && gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
            m_race->m_timeLimit += SECONDS(bonus);
          }
        }
        split = info[3];
        if (split >= 0) {
          int shown = 0;

          if ((m_race->m_kind >= Race::STATE_RACING &&
               m_race->m_kind <= Race::STATE_REPLAYING) &&
              (!m_replaying || b->m_nextGate)) {
            shown = 1;
          }
          EntryGateTime(k, b, split, shown);
        }
        if (!b->m_nextGate) {
          EntryLapDone(k, b);
        }
        b->m_nextGate++;
        if (sections->m_lastGate < b->m_nextGate) {
          b->m_nextGate = 0;
        }
        passed = 1;
      }
    }
  }
  return passed;
}

void CModuleMr3::EntryLapDone(int k, RaceEntry *b) {
  // neither arrived nor out
  if ((u32)(b->m_flagBytes[1] - RaceEntry::MODE_ARRIVED) >= 2) {
    int speed = b->m_bike->m_moveSpeed;
    int over = b->m_pastLine;
    int overTime = 0; // the time since it crossed the line (ms)

    if (speed && b->m_lap >= 0) {
      overTime = SECONDS(over) / speed;
      m_race->m_lapTimes[k][b->m_lap] -= overTime;
    }
    if (m_race->m_settings->m_lapZeroNoBest &&
        (m_race->m_mode & Race::MODES_TRAINING) && !b->m_lap) {
      m_race->m_settings->m_lapZeroNoBest = 0;
    }
    if (m_race->m_record &&
        (b->m_lap > 0 ||
         (b->m_lap == 0 && !m_race->m_settings->m_lapZeroNoBest))) {
      int kind = b->Kind();

      if (kind == RaceEntry::KIND_PLAYER && m_race->EntryRecord(k)) {
        int index;

        RacePanel::Get()->SetBest(this);
        m_hudRedraw = kind; // 1, set
        index = b->m_index;
        if (!m_replaying && index != -1) {
          HudLayout *layout = PlayerHudLayout(index);

          if (layout) {
            HudLabel *label = layout->Get(1, 1); // the best lap's

            if (label) {
              label->m_timing.mask = 4;
              label->m_timing.timer = SECONDS(5);
              label->m_timing.c1 = 0;
            }
          }
        }
      }
    }
    if (m_replaying && b->m_index != -1 && b->m_lap > 0) {
      u32 best = (u32)-1;
      int i;

      i = b->m_lap - 1;
      do {
        if (best == (u32)-1 || m_race->m_lapTimes[k][i] < best) {
          best = m_race->m_lapTimes[k][i];
        }
        i--;
      } while (i >= 0);
      if (m_race->m_lapTimes[k][b->m_lap] < best) {
        m_gameMenu->ShowCaption(s_replayBestLapName, SECONDS(5), 1, k, 0, 1);
      }
    }
    {
      if ((u8)b->m_lap++ < Race::MAX_LAPS - 1 ||
          (!b->m_lap && !m_race->m_settings->m_lapZeroFromStart)) {
        m_race->m_lapTimes[k][b->m_lap] = 0;
        if (overTime) {
          m_race->m_lapTimes[k][b->m_lap] += overTime;
        }
      }
    }
    if (!m_replaying) {
      if (b->m_lap == m_race->m_laps - 1) {
        if ((u32)m_race->m_laps >= 2 && b->m_index != -1) {
          char *text = Text(45); // the final lap's

          if (text) {
            Message(text, SECONDS(4), b->m_index, 2, 0xFF00, 4);
          }
          Sfx::Play(Sfx::SOUND_FINALLAP, Sfx::VOLUME_MAX);
        }
      } else if (b->m_lap >= m_race->m_lapsB) {
        b->SetMode(RaceEntry::MODE_ARRIVED);
        if (speed && overTime) {
          b->m_time -= overTime;
        }
        if (!(m_race->m_mode & (Race::MODES_STUNTS | Race::MODE_TRAINING))) {
          m_race->SortPlaces(m_replaying);
          int place = m_race->m_placeOf[k];

          b->m_place = place;
        } else {
          b->m_place = 0;
        }
        EntryFinished(b, k);
      }
    } else {
      if (b->m_lap >= m_race->m_lapsB) {
        b->SetMode(RaceEntry::MODE_ARRIVED);
      }
      if (b->m_index != -1) {
        if (b->m_lap > 0 && ((u8)b->m_lap & 1)) {
          m_gameMenu->ShowCaption(s_replayClasTourName, SECONDS(7), 0, b->m_lap,
                                  0, 1);
        } else {
          m_gameMenu->ShowCaption(s_replayReplayName, SECONDS(3), 1, k, 0, 1);
        }
      }
    }
  }
  if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED &&
      (m_race->m_mode & Race::MODES_TRAINING) &&
      b == m_race->EntryAt(m_race->m_humanEntries[0])) {
    LapRestart(k, b);
  }
}
