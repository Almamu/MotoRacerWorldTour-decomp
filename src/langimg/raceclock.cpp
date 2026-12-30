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
#include "langimg/track.h"
#include "langimg/vecmath.h"
#include "match.h"

/* The game's code built with GCC 2.91.66: more of the race
 * (docs/matching/issue-35-langimg-chunk34.md). */

extern "C" {

extern char gMr3ReplayPresentName[];
extern char gMr3ReplayStartingName[];
extern char gMr3ReplayBestLapName[];
extern char gMr3ReplayClasTourName[];
extern char gMr3ReplayReplayName[];
extern int *gPlacePoints; // the data file's root 5: points by place (300, 100,
                          // 60, 30, 0)
extern char gMr3FinalPositionName[], gMr3PointsRankingName[],
    gMr3EndOfRaceStatusName[], gMr3BonusName[], gMr3UpdateTop5Name[];
}

// The file's strings, named: chunk_36c reads three of them ("FinalPosition",
// "PointsRanking", "Bonus"), and they're this file's data, before chunk_35's.
// The extern declarations above come first, so none is taken for small data.
char gMr3FinalPositionName[] = "FinalPosition";
char gMr3PointsRankingName[] = "PointsRanking";
char gMr3EndOfRaceStatusName[] = "EndOfRaceStatus";
char gMr3BonusName[] = "Bonus";
char gMr3UpdateTop5Name[] = "UpdateTop5";
char gMr3ReplayPresentName[] = "Replay_Present";
char gMr3ReplayStartingName[] = "Replay_Starting";
char gMr3ReplayBestLapName[] = "Replay_BestLap";
char gMr3ReplayClasTourName[] = "Replay_ClasTour";
char gMr3ReplayReplayName[] = "Replay_Replay";

// How many bikes are in the race
static inline int CountBikes(Race *r) {
  int n = 0;
  RaceEntry *first = r->m_entries;
  RaceEntry *p = &r->m_entries[4];

  do {
    if (((u32)p->m_flags >> 6) & 1) {
      n++;
    }
  } while (p-- != first);
  return n;
}

// How many players are in the race. The 1 set first, in a local of its own: the
// loop's hoisted copy of it then goes ahead of n = 0, as the original's (both
// of CModuleMr3::RaceOver's counts; group D34b)
static inline int CountPlayers(Race *r) {
  int one = 1;
  int n = 0;
  RaceEntry *first = r->m_entries;
  RaceEntry *p = &r->m_entries[4];

  do {
    if (((u32)p->m_flags >> 6) & 1 && (int)(p->m_flags << 26) >> 27 == one) {
      n++;
    }
  } while (p-- != first);
  return n;
}

// The second word through pointers: CSE then folds both words' addresses into
// the record's and the race's (0x44(rec), 0x1DFC(race)), as the original's; the
// shorts stay off the pointers. Workarounds (group D34b): the source pointer
// pinned to the original's $a2 and kept from CSE (OPAQUE: pinned alone, the
// shorts were read off the record, 0x48(rec)), the words read through the plain
// w so they still fold, and the first short's temporary pinned to the
// original's $a0 (in $v0 it left $a0 to the pointer). With the pointer in $a2,
// the m_lapTimes loop's -1 also goes into its entry test's delay slot, as the
// original's ($a2 is no longer live at the branch's target).
// A record's fields, copied one by one
static inline void RecordCopy(Record *d, Record *w) {
  register Record *s asm("$6") = w;

  OPAQUE(s);
  if (s) {
    d->m_value = w->m_value;
    int *dn = (int *)d->m_name;
    int *sn = (int *)w->m_name;
    *dn = *sn;
    {
      register short t asm("$4") = s->m_racer;

      d->m_racer = t;
    }
    d->m_grid = s->m_grid;
  }
}

// A time added to, kept under 0x36EE7F
static inline void AddTime(u32 *p, u32 dt) {
  u32 t = *p + dt;

  if (t <= 0x36EE7E) {
    *p = t;
  } else {
    *p = 0x36EE7F;
  }
}

void CModuleMr3::StartCountdown() {
  int i;

  m_race->m_kind = Race::STATE_COUNTDOWN;
  gDisplayTable.GetDisplay(m_display);
  for (i = 0; i < 2; i++) {
    RaceEntry *b = RaceGetEntry(m_race, m_playerEntry[i]);

    if (b && b->m_bike) {
      Vector3 v = b->m_bike->Cobjet::m_pos;

      m_cameras[i]->m_at.Set(v);
    }
  }
  m_steps->m_clockOn = 1;
  m_steps->m_17 = 0;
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
  if ((int)(b->m_flags << 26) >> 27 == RaceEntry::KIND_PLAYER) {
    if (b->m_place >= 2) {
      b->m_startTrack = 24;
    } else if (b->m_place >= 4) {
      b->m_startTrack = 23;
    }
  }
  if ((int)(b->m_flags << 26) >> 27 == RaceEntry::KIND_PLAYER) {
    int lim = !(m_race->m_mode & Race::MODES_TWO_PLAYERS) << 1;

    if (lim >= b->m_place) {
      SfxPlay(70, 127);
    }
  }
  if ((m_race->m_mode & Race::MODES_TWO_PLAYERS) && !b->m_place) {
    gGameState.m_wins[k]++;
  }
  if (b->m_index != -1) {
    int n = 0;
    Race *r = m_race;
    RaceEntry *first = r->m_entries;
    RaceEntry *p = &r->m_entries[4];

    do {
      if (((u32)p->m_flags >> 6) & 1) {
        n++;
      }
    } while (p-- != first);
    if (n >= 2 && b->m_place < 3) {
      ShowFinish(b, k);
    }
  }
}

// The race's end: lap times and records saved, the champion's bonus times and
// flags, then the results menu set up. Matched by groups X1 to D34b
// (docs/matching/issue-35-langimg-chunk34.md); the workarounds are the asm
// aliases above and in RecordCopy, its two pins and OPAQUE, and one CLOBBER_REG
// in the champion block.
void CModuleMr3::RaceOver() {
  int ok;

  if ((m_race->m_mode & Race::MODE_TIME_ATTACK) && gMr3PlaybackPath.m_written) {
    RaceGetEntry(m_race, m_race->m_kind3Entries[0])->m_time =
        gMr3PlaybackPath.m_raceTime;
  }
  if (!(m_race->m_mode & (Race::MODES_STUNTS | Race::MODE_TRAINING))) {
    m_race->SortPlaces(m_replaying);
  }
  if (m_replaying) {
    int i;
    i = 4;
    do {
      m_race->m_entries[i].m_time = m_race->m_endTimes[i];
    } while (--i >= 0);
  } else {
    int i;
    RecordTable *rec;

    ok = 0;
    if (CountPlayers(m_race) > 0) {
      int k;

      ok = 1;
      {
        int j = 0;
        RaceEntry *e = m_race->m_entries;

        for (; j < 5; j++, e++) {
          if (e->m_bits.m_racing &&
              e->m_bits.m_kind == RaceEntry::KIND_PLAYER &&
              e->m_flagBytes[1] != RaceEntry::MODE_ELIMINATED) {
            ok = 0;
          }
        }
      }
      if (ok) {
        ShowFinish(RaceGetEntry(m_race, m_race->m_humanEntries[0]),
                   m_race->m_humanEntries[0]);
      }
      k = -1;
      if (m_race->m_humanEntries[0] != -1) {
        k = m_race->m_placeOf[m_race->m_humanEntries[0]];
      }
      SetVar(gMr3FinalPositionName, &gGameState.m_raceVarFinalPosition, k);
    }
    m_replayInput->AddEvent(9, 0);
    gGameState.m_raceFinished = !ok;
    if (!ok) {
      SfxPlay(0x2F, 0x7F);
    }
    {
      Race *r = m_race;

      RaceEntry *e = r->m_entries;
      int j;

      for (j = 0; j < 5; e++, j++) {
        if (((u32)e->m_flags >> 6) & 1) {
          e->m_points += e->m_pointsToAdd;
          e->m_pointsToAdd = 0;
        }
      }
    }
    {
      int j = 4;

      do {
        m_race->m_endTimes[j] = m_race->m_entries[j].m_time;
      } while (--j >= 0);
    }
    if (m_race->m_record) {
      for (i = CountPlayers(m_race) - 1; i >= 0; i--) {
        RaceEntry *b = RaceGetEntry(m_race, m_race->m_humanEntries[i]);

        if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
          int t;

          if (m_race->m_record->m_lowFirst) {
            t = b->m_time;
          } else {
            t = b->m_points;
          }
          if (t > 0) {
            int c = b->m_index;
            char *nm = (char *)b->m_recordName;
            int a = b->m_grid;

            if (m_race->m_record->Insert(t, nm, a, c) && m_race->m_1E39) {
              m_race->m_1E39 = 1;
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

      for (; j < 5; b++, j++) {
        int lap = m_race->m_placeOf[j];

        if (lap != -1 &&
            (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED ||
             (int)(b->m_flags << 26) >> 27 != RaceEntry::KIND_PLAYER)) {
          int t = gPlacePoints[lap];

          b->m_points += t;
        }
        gGameState.m_places[j] = m_race->m_byPlace[j];
      }
      m_race->RankByPoints();
      SetVar(gMr3PointsRankingName, &gGameState.m_raceVarPointsRanking,
             m_race->RankOf(0));
    }
    m_race->m_endStatus = ok ? 2 : 1;
    SetVar(gMr3EndOfRaceStatusName, &gGameState.m_raceVarEndOfRaceStatus,
           m_race->m_endStatus);
    if ((m_race->m_mode & Race::MODE_TIME_ATTACK) &&
        gMr3RecordingPath.m_written) {
      int k = m_race->m_humanEntries[0];

      if (m_race->m_entries[k].m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
        int j;

        gMr3RecordingPath.m_raceTime = m_race->m_entries[k].m_time;
        for (j = 0; j < 8; j++) {
          gMr3RecordingPath.m_lapTimes[j] = m_race->m_lapTimes[k][j];
        }
      }
    }
    *(DemoLapTimes *)m_race->m_endLapTimes =
        *(DemoLapTimes *)m_race->m_lapTimes;
    {
      int j;

      for (j = CountBikes(m_race) - 1; j >= 0; j--) {
        RaceEntry *b = RaceGetEntry(m_race, j);

        if (b && b->m_lap < 8) {
          m_race->m_endLapTimes[j][b->m_lap] = (u32)-1;
        }
      }
    }
    rec = m_race->m_record;
    if (rec) {
      RecordCopy((Record *)m_race->m_bestLap, &rec->m_one);
    } else {
      ((Record *)m_race->m_bestLap)->Clear();
    }
    m_race->m_endClock = m_race->m_clock;
    if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP &&
        gGameState.m_bonus == -1 && m_race->RankOf(0) < 3 &&
        ChampCurrentAtLastRace()) {
      int s = gGameState.FinalStage();

      if (gGameState.m_difficulty == 2) {
        if (gGameState.m_settings.m_curChamp == 0) {
          if (s == gGameState.m_difficulty &&
              gGameState.m_settings.m_flags[5] &&
              gGameState.m_settings.m_flags[3]) {
            s = 9;
          }
        } else if (gGameState.m_settings.m_curChamp == 1 && s == 5 &&
                   gGameState.m_settings.m_flags[2] &&
                   gGameState.m_settings.m_flags[0]) {
          s = 10;
        }
      }
      if (s != -1 && *gGameState.m_flagPtrs[s] == 0) {
        SetVar(gMr3BonusName, &gGameState.m_raceVarBonus, s);
        gGameState.m_settings.m_flagIndex = s;
      }
    }
  }
  if (!gGameState.m_demo) {
    int i;

    if (!m_replaying && !gGameState.m_raceFinished) {
      MusicPlay(0x11, 0);
    }
    i = 0;
    if (m_replaying) {
      m_script->Set(i, Mr3ScriptStep::KIND_WAIT, 5000, 0, 0);
    } else {
      if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
        m_script->Set(0, Mr3ScriptStep::KIND_WAIT, 5000, 0, 0);
        m_script->Set(1, Mr3ScriptStep::KIND_HIDE_PLACES, -1, 0, 0);
        i = 3;
        m_script->Set(2, Mr3ScriptStep::KIND_WAIT_OVER, 1000, 0, 0);
      } else {
        m_keptView = m_cameras[0]->m_viewKind;
        SetCameraView(0, Camera::VIEW_DEFAULT);
        if (m_race->m_mode == Race::MODE_FREESTYLE) {
          i = 1;
          m_script->Set(0, Mr3ScriptStep::KIND_WAIT, 3000, 0, 0);
        } else if (!(m_race->m_mode &
                     (Race::MODES_STUNTS | Race::MODE_TRAINING))) {
          int n = CountBikes(m_race);

          i = 1;
          if (n >= 2 && !gGameState.m_raceVarFinalPosition) {
            m_script->Set(0, Mr3ScriptStep::KIND_VICTORY_LAP, 18000, 0, 0);
            i = 2;
            m_script->Set(1, Mr3ScriptStep::KIND_VICTORY_LAP_END, 1000, 0, 0);
          } else {
            m_script->Set(0, Mr3ScriptStep::KIND_AUTOPILOT, 18000, 0, 0);
          }
        }
        m_script->Set(i++, Mr3ScriptStep::KIND_SEQ, -1, 0, 0);
        m_script->Set(i++, Mr3ScriptStep::KIND_WAIT, 1000, 0, 0);
      }
      m_script->Set(i++, Mr3ScriptStep::KIND_WAIT_SEQS, -1, 0, 0);
      m_script->Set(i, Mr3ScriptStep::KIND_WAIT_HUD, -1, 0, 0);
    }
    m_script->Start(this, 0);
    if (gGameState.m_raceFinished) {
      m_race->m_kind = Race::STATE_FINISHED;
    } else {
      m_race->m_kind = Race::STATE_OVER;
    }
    if (!m_replaying) {
      if (!gGameState.m_raceFinished) {
        GameMenuKey *e;
        u32 *w = (u32 *)&m_gameMenu->m_keys.m_keys[0].m_bits;
        int j;

        j = 6;
        do {
          if ((*w & 0x300) && (*w & ~0xFFF) != 0x1000) {
            *w &= ~0x300;
          }
          w += 5;
        } while (--j);
        e = m_gameMenu->m_keys.Find(1);
        e->m_sound = -1;
        e->m_bits.m_a = 0;
        e->m_bits.m_b = 0;
        e->m_bits.m_c = 0;
        e->m_length = 3000;
        e->m_bits.m_d = 1;
      } else {
        CModuleGameMenu *n;
        GameMenuKey *e;
        GameMenuKey *f;

        SetVar(gMr3UpdateTop5Name, &gGameState.m_raceVarUpdateTop5,
               m_race->m_1E39);
        n = m_gameMenu;
        if (n->m_keys.m_count > 0) {
          if (gGameState.m_bonus != -1) {
            f = n->m_keys.Find(4);
            if (f) {
              f->m_bits.m_e = 0;
            }
          }
          if (!(m_race->m_mode & Race::MODES_TWO_PLAYERS)) {
            Race *q;

            e = m_gameMenu->m_keys.Find(2);
            e->m_length = 10000;
            e->m_bits.m_d = 1;
            q = m_race;
            if (!RaceGetEntry(q, q->m_humanEntries[0])->m_place &&
                q->m_mode != Race::MODE_FREESTYLE &&
                q->m_mode != Race::MODE_TRIAL) {
              f = m_gameMenu->m_keys.Find(1);

              if (f) {
                f->m_bits.m_e = 0;
              }
            }
            e->m_sound = -1;
            e->m_bits.m_a = 0;
            e->m_bits.m_b = 0;
            e->m_bits.m_c = 0;
          }
          f = m_gameMenu->m_keys.Find(3);
          if (f) {
            f->m_bits.m_e = CountBikes(m_race) >= 2;
          }
          f = m_gameMenu->m_keys.Find(5);
          if (f) {
            f->m_bits.m_e = m_race->m_1E39 == 1;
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

int CModuleMr3::NextIntroSeq() {
  Mr3Step *c;
  int k, r;

  m_steps->m_idx++;
  c = m_steps;
  k = c->m_idx;
  r = 0;
  if (m_replaying || k == 1) {
    r = 1;
  }
  if (k < 8 && *m_460 != -1 && k != -1) {
    if (r && m_seqs->Start(c->m_seqs[k], 1, 0, -1)) {
      if (m_replaying) {
        int x = m_steps->m_seqs[k]->m_duration;

        if (k == 2) {
          m_gameMenu->ShowCaption(gMr3ReplayPresentName, x, 1, 0, 0, 1);
        } else if (k == 7) {
          m_gameMenu->ShowCaption(gMr3ReplayStartingName, x, 1, 0, 1, 1);
        }
      }
      m_camCut[0] = 2;
      r = 1;
    } else {
      r = NextIntroSeq();
    }
  } else {
    r = 0;
    m_steps->m_idx = -1;
  }
  return r;
}

int CModuleMr3::IntroUpdate() {
  if (m_race->m_kind == Race::STATE_INTRO) {
    Mr3Step *c = m_steps;

    if (c->m_idx == -1) {
      StartCountdown();
    } else {
      Seq *q = c->m_seqs[c->m_idx];

      if (q) {
        int st = q->m_state;

        if (st) {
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
  int r;

  m_race->m_clock += dt;
  r = 0;
  if (!m_steps->m_lastSecondSeq && m_race->m_clock >= -999) {
    m_steps->m_lastSecondSeq = 1;
    m_seqs->Start(m_steps->m_seqs[10], 1, 0, -1);
  }
  if (m_race->m_clock >= 0) {
    r = 1;
    if (m_race->m_kind == Race::STATE_COUNTDOWN) {
      StartRacing();
    }
    if ((m_race->m_kind >= Race::STATE_OVER &&
         m_race->m_kind <= Race::STATE_ENTRY_ARRIVED)) {
      goto end;
    }
    m_race->m_timeLimit -= dt;
    if (m_race->m_timeLimit < 0) {
      int m = 0;

      if (m_race->m_mode == Race::MODE_FREESTYLE ||
          m_race->m_mode == Race::MODE_FREESTYLE_2P) {
        m = 3;
      } else if (m_race->m_mode == Race::MODE_TRIAL ||
                 gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
        m = 4;
      }
      if (m) {
        int i;
        RaceEntry *b;

        for (i = 0, b = m_race->m_entries; i < 5; i++, b++) {
          if (b->m_bits.m_racing &&
              b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
            b->SetMode(m);
          }
        }
        if (m == 3 && (m_race->m_mode & Race::MODES_FREESTYLE)) {
          Race *run = m_race;
          RaceEntry *a = RaceGetEntry(run, run->m_humanEntries[0]);

          if (run->m_mode & Race::MODE_FREESTYLE) {
            if (!m_replaying) {
              a->m_place = 0;
            }
            EntryFinished(a, 0);
          } else {
            RaceEntry *c = RaceGetEntry(run, run->m_humanEntries[1]);

            if (!m_replaying) {
              a->m_place = a->m_points < c->m_points;
              c->m_place = c->m_points < a->m_points;
            }
            EntryFinished(a, m_race->m_humanEntries[0]);
            EntryFinished(c, m_race->m_humanEntries[1]);
          }
        }
      }
    }
  }
end:
  return r;
}

int CModuleMr3::EntryAddTime(int k) {
  RaceEntry *b = RaceGetEntry(m_race, k);

  if (b && b->m_flagBytes[1] == RaceEntry::MODE_RUNNING) {
    u32 dt = gTimer.m_rawMs;
    u32 *p;

    AddTime(&b->m_time, dt);
    p = 0;
    if (b->m_lap == -1 && m_race->m_settings->m_lapZeroFromStart) {
      p = &m_race->m_lapTimes[k][0];
    } else if (b->m_lap >= 0) {
      p = &m_race->m_lapTimes[k][b->m_lap];
    }
    if (p) {
      AddTime(p, dt);
    }
    if (gGameState.m_demo && gGameState.m_demoTime < m_race->m_clock) {
      b->SetMode(RaceEntry::MODE_ARRIVED);
    }
  }
  return 1;
}

int CModuleMr3::EntryPassGate(int k, RaceEntry *b) {
  int r = 0;
  TrackSections *t = &m_race->m_sections;

  if (t->m_count > 0) {
    if (b->m_flagBytes[0] >> 7) {
      r = 1;
    } else if (t->m_lastGate != -1) {
      TrackPoint *g;
      s8 *e;
      int w;

      t->SectionAt(b->m_sec);
      g = &t->m_gates[b->m_nextGate];
      if (!t->SectionAt(g->m_sec)) {
        b->m_nextGate--;
      }
      if (b->m_sec == g->m_sec && b->m_sec == b->m_lastSec &&
          b->m_pt >= g->m_pt && b->m_lastPt < g->m_pt) {
        if (!m_replaying && k == m_race->m_humanEntries[0]) {
          if (!b->m_nextGate) {
            m_replayInput->AddEvent(8, b->m_lap + 1);
          } else {
            m_replayInput->AddEvent(7, b->m_nextGate);
          }
        }
        e = t->m_gateInfo[b->m_nextGate];
        {
          int v = e[gGameState.m_difficulty];

          if (!k && gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
            m_race->m_timeLimit += v * 1000;
          }
        }
        w = e[3];
        if (w >= 0) {
          int f = 0;

          if ((m_race->m_kind >= Race::STATE_RACING &&
               m_race->m_kind <= Race::STATE_REPLAYING) &&
              (!m_replaying || b->m_nextGate)) {
            f = 1;
          }
          EntryGateTime(k, b, w, f);
        }
        if (!b->m_nextGate) {
          EntryLapDone(k, b);
        }
        b->m_nextGate++;
        if (t->m_lastGate < b->m_nextGate) {
          b->m_nextGate = 0;
        }
        r = 1;
      }
    }
  }
  return r;
}

void CModuleMr3::EntryLapDone(int k, RaceEntry *b) {
  if ((u32)(b->m_flagBytes[1] - 3) >= 2) {
    int len = b->m_bike->m_moveSpeed;
    int over = b->m_pastLine;
    int adj = 0;

    if (len && b->m_lap >= 0) {
      adj = over * 1000 / len;
      m_race->m_lapTimes[k][b->m_lap] -= adj;
    }
    if (m_race->m_settings->m_lapZeroNoBest &&
        (m_race->m_mode & Race::MODES_TRAINING) && !b->m_lap) {
      m_race->m_settings->m_lapZeroNoBest = 0;
    }
    if (m_race->m_record &&
        (b->m_lap > 0 ||
         (b->m_lap == 0 && !m_race->m_settings->m_lapZeroNoBest))) {
      int kind = (int)(b->m_flags << 26) >> 27;

      if (kind == 1 && m_race->EntryRecord(k)) {
        int idx;

        gRacePanel->SetBest(this);
        m_hudRedraw = kind;
        idx = b->m_index;
        if (!m_replaying && idx != -1) {
          HudLayout *q = PlayerHudLayout(idx);

          if (q) {
            HudLabel *x = q->Get(1, 1);

            if (x) {
              x->m_1C.mask = 4;
              x->m_1C.timer = 5000;
              x->m_1C.c1 = 0;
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
        m_gameMenu->ShowCaption(gMr3ReplayBestLapName, 5000, 1, k, 0, 1);
      }
    }
    {
      if ((u8)b->m_lap++ < 7 ||
          (!b->m_lap && !m_race->m_settings->m_lapZeroFromStart)) {
        m_race->m_lapTimes[k][b->m_lap] = 0;
        if (adj) {
          m_race->m_lapTimes[k][b->m_lap] += adj;
        }
      }
    }
    if (!m_replaying) {
      if (b->m_lap == m_race->m_laps - 1) {
        if ((u32)m_race->m_laps >= 2 && b->m_index != -1) {
          char *t = Text(45);

          if (t) {
            Message(t, 4000, b->m_index, 2, 0xFF00, 4);
          }
          SfxPlay(56, 127);
        }
      } else if (b->m_lap >= m_race->m_lapsB) {
        b->SetMode(RaceEntry::MODE_ARRIVED);
        if (len && adj) {
          b->m_time -= adj;
        }
        if (!(m_race->m_mode & (Race::MODES_STUNTS | Race::MODE_TRAINING))) {
          m_race->SortPlaces(m_replaying);
          int p = m_race->m_placeOf[k];

          b->m_place = p;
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
          m_gameMenu->ShowCaption(gMr3ReplayClasTourName, 7000, 0, b->m_lap, 0,
                                  1);
        } else {
          m_gameMenu->ShowCaption(gMr3ReplayReplayName, 3000, 1, k, 0, 1);
        }
      }
    }
  }
  if (b->m_flagBytes[1] == RaceEntry::MODE_ARRIVED &&
      (m_race->m_mode & Race::MODES_TRAINING) &&
      b == RaceGetEntry(m_race, m_race->m_humanEntries[0])) {
    LapRestart(k, b);
  }
}
