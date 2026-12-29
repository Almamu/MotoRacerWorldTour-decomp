#include "common.h"
#include "langimg/bike.h"
#include "langimg/bikesound.h"
#include "langimg/controls.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/particle.h"
#include "langimg/picture.h"
#include "langimg/race.h"
#include "langimg/racehud.h"
#include "langimg/racepanel.h"
#include "langimg/replay.h"
#include "langimg/scene.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/skidmark.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/track.h"
#include "langimg/traffic.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"

/* chunk_36 from CModuleMr3::StartIdle on, with GCSE again (GCC 2.91.66, -G8,
 * split addresses; docs/matching/issue-37-langimg-chunk36.md):
 * CModuleMr3::EndMenuRanked matches only with it. */

extern "C" {

extern int
    gWrongWaySigns[]; // not small: its address split, as the original loads it
extern char gMr3EndTwoPlayersName[];
extern char gMr3IntFormat[];
extern char gMr3Score1Item[];
extern char gMr3Score2Item[];
extern char gMr3QaEliminatedName[];
extern char gMr3EndRestartReplayName[];
extern char gMr3EndReplayExitName[];
extern char gMr3EndNextReplayRetireName[];
extern char gMr3QaEndName[];
extern char gMr3Time1Item[];
extern char gMr3Time2Item[];
extern char gMr3EndRestartName[];
extern int *gSeriesTable;
int ChampionshipCurrent_36(void) asm("ChampionshipCurrent");
int ChampProgressCurrent_36(void) asm("ChampProgressCurrent");
int ChampAtLastRace_36(int a, int b) asm("ChampAtLastRace");
int ChampAtLastStage_36(int a) asm("ChampAtLastStage");
}

int CModuleMr3::StartIdle() {
  int i;
  RaceEntry *b = m_race->m_entries;

  for (i = 0; i < 5; b++, i++) {
    if ((((u32)b->m_flags >> 6) & 1) && b->m_flagBytes[1] == 1 &&
        (int)(b->m_flags << 26) >> 27 == 1 &&
        gRace->m_race->m_settings->m_discipline != 6 &&
        gRace->m_race->m_settings->m_discipline != 5 &&
        m_race->m_clock < -4000 && !b->m_player.m_on) {
      b->m_startTrack = 25;
    }
  }
  return 1;
}

int CModuleMr3::EndMenu() {
  int r = 0;

  if (!EndUpdate()) {
    if (!gGameDemo) {
      VtEntry *v;

      if (m_race->m_mode & 0xA8) {
        char buf[32];
        ScenePage *h = m_gameMenu->m_scene->FindPage(gMr3EndTwoPlayersName);

        sprintf(buf, gMr3IntFormat, gGameWins);
        GameMenuSetTextNamed(m_gameMenu, h, gMr3Score1Item, buf);
        sprintf(buf, gMr3IntFormat, gGameWins2);
        GameMenuSetTextNamed(m_gameMenu, h, gMr3Score2Item, buf);
        GameMenuOpenMenu(m_gameMenu, gMr3EndTwoPlayersName, 6, 0);
      } else if (gGameMode != 2) {
        if (gGameMode == 4) {
          GameMenuOpenMenu(m_gameMenu, gMr3QaEliminatedName, 0, 0);
        }
      } else {
        GameMenuOpenMenu(m_gameMenu, gMr3EndRestartReplayName, 6, 0);
      }
      v = (VtEntry *)&m_vtable[22];
      ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 0);
      r = 1;
      m_bikesStep = 0;
      v = (VtEntry *)&m_vtable[24];
      ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 0);
    } else {
      EndRace();
    }
  }
  return r;
}

// The run's bike k, or 0
static inline RaceEntry *Bike36At(Race *r, int k) {
  RaceEntry *b = 0;

  if (k >= 0) {
    b = &r->m_entries[k];
  }
  return b;
}

int CModuleMr3::EndMenuRanked() {
  int r = 0;
  RaceEntry *b = Bike36At(m_race, m_race->m_humanEntries[0]);

  if (!EndUpdate()) {
    if (!gGameDemo) {
      VtEntry *v;
      int place = m_race->RankOf(0);

      switch (gGameMode) {
      case 8: {
        int a = ChampionshipCurrent_36();
        int c = ChampProgressCurrent_36();
        int k = gGameBonus;
        int m = gGameFlagIndex;

        if (k != -1) {
          GameMenuOpenMenu(m_gameMenu, gMr3EndReplayExitName, 1, 0);
        } else if (ChampAtLastRace_36(a, c)) {
          if (place < 3) {
            if (m != k) {
              GameMenuOpenMenu(m_gameMenu, gMr3EndReplayExitName, 1, 0);
            } else if (ChampAtLastStage_36(c)) {
              GameMenuOpenMenu(m_gameMenu, gMr3EndReplayExitName, 1, 0);
            } else {
              GameMenuOpenMenu(m_gameMenu, gMr3EndNextReplayRetireName, 1, 0);
            }
          } else {
            GameMenuOpenMenu(m_gameMenu, gMr3EndReplayExitName, 1, 0);
          }
        } else {
          GameMenuOpenMenu(m_gameMenu, gMr3EndNextReplayRetireName, 1, 0);
        }
        break;
      }
      case 4:
        if (!b->m_place) {
          if (gGameSeriesEntry >= *gSeriesTable - 1) {
            GameMenuOpenMenu(m_gameMenu, gMr3QaEndName, 0, 0);
          } else {
            GameMenuOpenMenu(m_gameMenu, gMr3EndNextReplayRetireName, 0, 0);
          }
        } else {
          GameMenuOpenMenu(m_gameMenu, gMr3QaEliminatedName, 0, 0);
        }
        break;
      default:
        if (m_race->m_mode & 0xA8) {
          char buf[32];
          ScenePage *h = m_gameMenu->m_scene->FindPage(gMr3EndTwoPlayersName);
          Race *run;
          RaceEntry *p, *q;

          sprintf(buf, gMr3IntFormat, gGameWins);
          GameMenuSetTextNamed(m_gameMenu, h, gMr3Score1Item, buf);
          sprintf(buf, gMr3IntFormat, gGameWins2);
          GameMenuSetTextNamed(m_gameMenu, h, gMr3Score2Item, buf);
          run = m_race;
          p = Bike36At(run, run->m_humanEntries[0]);
          q = Bike36At(run, run->m_humanEntries[1]);
          if (run->m_mode == 0x20) {
            IntToStr(buf, p->m_points);
            GameMenuSetTextNamed(m_gameMenu, h, gMr3Time1Item, buf);
            IntToStr(buf, q->m_points);
            GameMenuSetTextNamed(m_gameMenu, h, gMr3Time2Item, buf);
          } else {
            TimeToStr(buf, p->m_time, 0);
            GameMenuSetTextNamed(m_gameMenu, h, gMr3Time1Item, buf);
            TimeToStr(buf, q->m_time, 0);
            GameMenuSetTextNamed(m_gameMenu, h, gMr3Time2Item, buf);
          }
          GameMenuOpenMenu(m_gameMenu, gMr3EndTwoPlayersName, 2, 0);
        } else if (m_race->m_mode & 0x54) {
          GameMenuOpenMenu(m_gameMenu, gMr3EndRestartReplayName, 2, 0);
        } else {
          GameMenuOpenMenu(m_gameMenu, gMr3EndRestartName, 2, 0);
        }
        break;
      }
      v = (VtEntry *)&m_vtable[22];
      ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 0);
      r = 1;
      v = (VtEntry *)&m_vtable[24];
      m_bikesStep = 0;
      ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 0);
    } else {
      EndRace();
    }
  }
  return r;
}

int CModuleMr3::CountdownUpdate() { return 1; }

extern "C" {
// Five words, the demos' music tables (gMusicRoadDemo, gMusicOffRoadDemo:
// the race's three, then two more), copied as a block; only this file has them
struct Tab36_5 {
  int m_music[5];
};

extern int
    gRaceSeed; // the race's random seed (RandTimeSeed; a replay keeps it)
extern int gMr3IntroDone;
extern int gReplayCaptionEntry;
extern char gMr3GameModeName[];
extern char gMr3PlayingBonusName[];
extern char gMr3NbPlayersName[];
extern char gMr3BonusName[];
extern char gMr3ChampSeasonName[];
extern char gMr3SeasonFinishedName[];
extern char gMr3ChampFinishedName[];
extern char gMr3QuickArcadeFinishedName[];
extern char gMr3IsReplayName[];
extern char gMr3ScoreResultsName[];
extern char gMr3ScoreEmptyName[];
extern char gMr3ScoreEndRaceName[];
extern char gMr3ScoreTop5Name[];
extern char gMr3ScoreChampName[];
extern char gMr3DemoText[];
extern int gRaceMusic; // the race's music track, by the track's class
// The race's music, picked at random: a replay's (gMusicReplay), a race's on a
// road track (gMusicRoad) or an off-road one (gMusicOffRoad: KIND36's
// disciplines), and a demo's (five each)
extern TrackClassTable gMusicReplay;
extern TrackClassTable gMusicRoad;
extern TrackClassTable gMusicOffRoad;
extern Tab36_5 gMusicRoadDemo;
extern Tab36_5 gMusicOffRoadDemo;
extern int gGameEntryOrder_arr[] __asm__("gGameEntryOrder");
extern int gSlipstreamImage3;
extern short gProgressGauge[4];
void MapMarkersReset(CModuleMr3 *o);
}

// How many bikes are in the race
static inline int InRace36(Race *r) {
  int n = 0;
  RaceEntry *b;

  // The first bike first: the original sets the end pointer before the walk's
  RaceEntry *e = r->m_entries;

  b = &r->m_entries[4];
  do {
    if (((u32)b->m_flags >> 6) & 1) {
      n++;
    }
  } while (b-- != e);
  return n;
}
// How many bikes of a kind are in the race, the end pointer set before the
// walk's start as the original's
static inline int OfKind36e(Race *r, int kind) {
  int n = 0;
  RaceEntry *b;
  RaceEntry *e = r->m_entries;

  b = &r->m_entries[4];
  do {
    if ((((u32)b->m_flags >> 6) & 1) && (int)(b->m_flags << 26) >> 27 == kind) {
      n++;
    }
  } while (b-- != e);
  return n;
}

// The kinds of tracks with the second set of tunes
#define KIND36(k) ((k) == 1 || (k) == 2 || (k) == 4 || (k) == 5 || (k) == 6)

// Group D46 matched it: the race read as o->m_race everywhere from the 1E08
// test on (no r), so GCSE's PRE register for it covers the 1E08 test, the 1DF4
// store, the counts (whose copy of it then survives) and the placement loop
// (the load after CModuleMr3::ResetEntry is PRE's), and it takes the original's
// $a3; and the tune's x pinned to $v0.
/* The race (re)started: its settings registered on the first start, the HUD's
 * messages set up, the tune chosen, the bikes, cameras and racers reset; or,
 * when the replay can't start, the race's two handlers called instead. */
extern int gGameEntryOrder_s asm("gGameEntryOrder");
// Group X2: the entries' clearing loop stepping a pointer, gGameLastSeat and
// gGameEntryOrder through small aliases (71 -> 55 aligned).
void CModuleMr3::RaceReset() {
  int ok = 1;
  int i;

  m_reset = 1;
  if (!m_replaying) {
    gRaceSeed = RandTimeSeed();
  }
  RandSeed(1, gRaceSeed);
  if (!m_gameMenu) {
    // A workaround: the kind set first, pinned to $a1 behind OPAQUE (GCC loads
    // constant arguments in order, the runner's address first; the original
    // sets $a1 first).
    register int kind asm("$5") = 0x12;

    OPAQUE(kind);
    m_gameMenu = (CModuleGameMenu *)ModuleRunnerFind(&gModuleRunner, kind, 5);
    m_gameMenu->m_mr3 = this;
  }
  if (gGameDemo) {
    ok = m_demo->m_size && m_demo->m_frames > 0;
  }
  if (ok) {
    GameMenuKeys *l;
    int music;

    gMr3IntroDone = 0;
    gReplayCaptionEntry = -1;
    gMr3IntroSkipped = 0;
    if (m_race->m_mode == 2) {
      ReplayPathClearWritten(&gReplayPathPlayedSmall);
    }
    KeepGhost();
    m_race->ResetTimes();
    m_bikesState = 1;
    if (m_race->m_record) {
      RecordTableClearRacers(m_race->m_record);
    }
    if (!m_startCount) {
      SetVar(gMr3GameModeName, &gRaceVarGameMode, gGameMode);
      SetVar(gMr3PlayingBonusName, &gRaceVarPlayingBonus, gGameBonus);
      SetVar(gMr3NbPlayersName, &gRaceVarNbPlayers,
             (m_race->m_mode & 0xA8) ? 2 : 1);
      SetVar(gMr3PointsRankingName, &gRaceVarPointsRanking, -1);
      SetVar(gMr3BonusName, &gRaceVarBonus, -1);
      gGameFlagIndex = -1;
      SetVar(gMr3ChampSeasonName, &gRaceVarChampSeason, -1);
      SetVar(gMr3SeasonFinishedName, &gRaceVarSeasonFinished, 0);
      SetVar(gMr3ChampFinishedName, &gRaceVarChampFinished, 0);
      if (gGameMode == 8) {
        int *p = (int *)ChampProgressCurrent_36();
        int q = ChampionshipCurrent_36();

        SetVar(gMr3ChampSeasonName, &gRaceVarChampSeason, *p);
        SetVar(gMr3SeasonFinishedName, &gRaceVarSeasonFinished,
               ChampAtLastRace_36(q, (int)p));
        SetVar(gMr3ChampFinishedName, &gRaceVarChampFinished,
               ChampAtLastStage_36((int)p));
      }
      SetVar(gMr3QuickArcadeFinishedName, &gRaceVarQuickArcadeFinished, 0);
      if (gGameMode == 4 && gGameSeriesEntry >= *gSeriesTable - 1) {
        SetVar(gMr3QuickArcadeFinishedName, &gRaceVarQuickArcadeFinished, 1);
      }
    }
    SetVar(gMr3IsReplayName, &gRaceVarIsReplay, m_replaying);
    if (!m_replaying) {
      SetVar(gMr3FinalPositionName, &gRaceVarFinalPosition, -1);
    }
    l = &m_gameMenu->m_keys;
    GameMenuKeysInit(l);
    if (!(m_race->m_mode & 0xA8) && !m_replaying) {
      GameMenuKeysAdd(l, 2, m_gameMenu->m_scene->FindPage(gMr3ScoreResultsName),
                      0, 20000, 14, 0, 1, 1);
      GameMenuKeysAdd(l, 1, m_gameMenu->m_scene->FindPage(gMr3ScoreEmptyName),
                      0, 5000, -1, 1, 0, 1);
      if (InRace36(m_race) >= 2 || (m_race->m_mode & 0x102)) {
        GameMenuKeysAdd(l, 3,
                        m_gameMenu->m_scene->FindPage(gMr3ScoreEndRaceName), 0,
                        20000, 15, 0, 1, 1);
      }
      GameMenuKeysAdd(l, 5, m_gameMenu->m_scene->FindPage(gMr3ScoreTop5Name), 0,
                      -1, -1, 0, 0, 1);
      if (gGameMode == 8) {
        GameMenuKeysAdd(l, 4, m_gameMenu->m_scene->FindPage(gMr3ScoreChampName),
                        0, 20000, -1, 0, 0, 1);
      }
    }
    if (m_replaying) {
      int t = (gTimerNowWord << 2) >> 11;
      int k3 = t % 3;
      int k1 = t & 1;

      if (!gRaceVarFinalPosition) {
        TrackClassTable a = gMusicReplay;

        gRaceMusic = a.m_byClass[k3];
      } else {
        int a[2];
        int k = m_race->m_settings->m_discipline;
        // A workaround: x pinned to $v0. Set first in both arms (the original
        // takes them into the branches' delay slots) it lives one insn longer
        // than y, and y takes $v0 (2 aligned; set second in the else arm, the
        // arm's constants swap).
        register int x asm("$2");
        int y;

        // The pair stored at the join, as the original interleaves the stores
        // with the index's sll and the address (group D37).
        if (KIND36(k)) {
          x = 2;
          y = 5;
        } else {
          x = 8;
          y = 9;
        }
        // Pinned: $a0 has many sets, so sched1 doesn't raise the sll as a birth
        // and it stays above the stores (plain, or a[k1]: 23 aligned)
        register int off asm("$4") = k1 << 2;
        a[0] = x;
        a[1] = y;

        gRaceMusic = *(int *)((char *)a + off);
      }
      music = gRaceMusic;
    } else {
      int kind = gTrackList->m_tracks[gGameTrack].m_class;
      TrackClassTable a = gMusicRoad;
      TrackClassTable b = gMusicOffRoad;
      Tab36_5 c = gMusicRoadDemo;
      Tab36_5 d = gMusicOffRoadDemo;
      TrackClassTable e = gMusicReplay;

      if (gGameDemo) {
        if (rand() * 2 / 32767 == 1) {
          music = e.m_byClass[rand() * 2 / 32767];
        } else {
          int k = rand() * 4 / 32767;

          if (KIND36(kind)) {
            music = d.m_music[k];
          } else {
            music = c.m_music[k];
          }
        }
      } else {
        int k = rand() * 2 / 32767;

        if (KIND36(kind)) {
          music = b.m_byClass[k];
        } else {
          music = a.m_byClass[k];
        }
      }
    }
    MusicPlay(music, 1);
    {
      // A pin: the original loads m_498 into $a0 for the first bitfield clear
      // (ours $a2)
      register Mr3Step *mb asm("$4") = m_steps;

      mb->m_lastSecondSeq = 0;
    }
    m_steps->m_clockOn = 0;
    // In a do (the sweep's; 91 to 86 aligned with the next one)
    do {
      m_steps->m_17 = 0;
    } while (0);
    if (m_feeds[0]) {
      HudFeedClear((HudFeed *)m_feeds[0]);
    }
    if (m_feeds[1]) {
      HudFeedClear((HudFeed *)m_feeds[1]);
    }
    HudListUpdate(gHud, 1);
    if (gGameDemo) {
      HudText *t = HudListAddText(gHud, 0, gMr3DemoText, 0, 0, 0xFFFF, 0);

      if (t) {
        t->m_font = 0x12;
        t->m_life = 0;
        t->m_align = 0;
        t->m_mask = 0x10;
      }
    }
    {
      Seq *s;

      // A pin: the argument in $a0 set before the loop's guard and again after
      // the step, so the guard's beqz takes it from before (the original's
      // slot) and the loop's label is at the call; with the plain copy in the
      // body, the label sits on the copy and the beqz takes the next block's
      // lui (one insn more).
      register Seq *a asm("$4");

      s = m_seqs->m_first;
      a = s;
      if (s) {
        do {
          SeqResetLinks(a, -1);
          s = s->m_next;
          a = s;
        } while (s);
      }
    }
    m_gameMenu->m_captionShown = -1;
    TimerReset(&gTimer);
    m_race->m_timeLimit =
        m_race->m_settings->m_timeLimits[gGameDifficulty] * 1000;
    if (m_race->m_mode & 0x54) {
      if (m_replaying) {
        ReplayInputRewind(m_replayInput);
      } else {
        ReplayInputClear(m_replayInput);
      }
    }
    for (i = 1; i >= 0; i--) {
      BikeControlsClear(&((BikeControls *)m_controls)[i]);
    }
    for (i = 1; i >= 0; i--) {
      VtEntry *v = &m_signs[i].m_0C[5];

      ((void (*)(void *))v->m_func)((char *)&m_signs[i] + v->m_delta);
    }
    switch (gDisplayTable.GetDisplay(m_display)->m_screens.m_layout) {
    case -1:
    case 1:
      break;
    case 0:
      SetPlayerEntry(1, -1);
      SetPlayerEntry(0, 0);
      break;
    case 2:
    case 3:
      SetPlayerEntry(0, 0);
      SetPlayerEntry(1, 1);
      break;
    }
    if (m_replaying) {
      m_race->m_kind = 1;
      m_steps->m_idx = 1;
    } else if (m_race->m_kind != 1) {
      m_race->m_kind = 1;
      if (!m_startCount) {
        m_steps->m_idx = 0;
      } else {
        m_steps->m_idx = 7;
      }
    }
    m_race->m_clock = -6000;
    CamerasReset();
    ShowGhost();
    TrackReset(m_track, this);
    {
      int n;
      int a[5];

      n = OfKind36e(m_race, 1) + OfKind36e(m_race, 2);
      for (i = 4; i != 0; i--) {
        a[i] = -1;
      }
      for (; i < n; i++) {
        int k = (&gGameEntryOrder_s)[i];
        RaceEntry *b = &m_race->m_entries[k];
        // a[i]'s address taken here, so &a's GCSE copy lives two insns in the
        // loop and loop.c hoists it (one insn: "not desirable"), and the
        // address is a reduced giv stepping $s2 as the original's (group D37).
        // The store before the call goes in its delay slot, as the original's;
        // a[i] = i there was 31 aligned.
        int *pa = &a[i];

        if ((((u32)b->m_flags >> 6) & 1) &&
            (u32)(((int)(b->m_flags << 26) >> 27) - 1) < 2) {
          *pa = i;
          ResetEntry(b, k, i);
        }
      }
      n = OfKind36e(m_race, 3);
      for (i = 0; i < n; i++) {
        int k = m_race->m_kind3Entries[i];

        ResetEntry(Bike36At(m_race, k), k, a[m_race->m_humanEntries[i]]);
      }
    }
    if (!m_replaying) {
      Race *r = m_race;
      Seat *mk;

      // gGameLastSeat is the last seat (gamestate.h): each seat marked with its
      // entry in the race
      for (i = 4, mk = &gGameLastSeat; i >= 0; i--, mk--) {
        mk->m_rank = ((u32)r->m_entries[i].m_flags >> 6) & 1;
      }
      if (!m_replaying) {
        for (i = 4; i >= 0; i--) {
          m_race->m_endTimes[i] = -1;
        }
      }
    }
    if (m_restarts) {
      int n = 0;
      RaceEntry *b = m_race->m_entries;
      int j;

      for (j = 0; j < 5; j++, b++) {
        if ((b->m_flags & 0x7E) == 0x42) {
          int m = n++;

          b->SetPath(&m_restarts->m_paths[m]);
        }
      }
    }
    FrustumSetView((Frustum *)&gFrustumSmall, gFrustumFarMax,
                   gFrustumBaseHalfFov, 0x800, 0);
    for (i = 1; i >= 0; i--) {
      FrustumSetView(&m_frustums[i], m_frustums[i].m_farMax,
                     m_frustums[i].m_baseHalfFov, 0x800, 0);
    }
    RacePanelSetup(gRacePanel, this);
    for (i = 1; i >= 0; i--) {
      gSlipstreamFrame[i] = -1;
      if (gRaceGap) {
        RaceGapClear((RaceGap *)gRaceGap, i);
      }
      if (gTrickMsg) {
        TrickMsgClear((TrickMsg *)gTrickMsg, i);
      }
    }
    gSlipstreamImage3 = 0;
    gSlipstreamImage2 = 0;
    gSlipstreamImage1 = 0;
    gSlipstreamImage0 = 0;
    memset(gProgressGauge, 0, 8);
    {
      // A pin, as the SeqResetLinks loop's: the argument set before the loop
      // and again after each call, so the bgez's slot takes the copy and the
      // call after the loop finds o already in $a0 (its slot a nop, as the
      // original's; with o passed, ours copies it there again). m_498's pointer
      // then pinned to $a0 too, or the scheduler hoists the copy above the
      // store and m_498 takes $a1.
      register CModuleMr3 *a asm("$4");

      {
        register Mr3Step *mb asm("$4") = m_steps;

        mb->m_lo = 0x1FFFFF;
      }
      a = this;
      for (i = 2; i >= 0; i--) {
        a->ClearPlace(i);
        a = this;
      }
      MapMarkersReset(a);
    }
    if (!m_replaying) {
      m_race->KeepPoints(1);
    }
    m_race->SetupSeatBikes();
    if (!m_replaying) {
      gGameRaceFinished = 0;
    } else if (gGameDemo) {
      gGameRaceFinished = 1;
    }
    ParticlesReset(&gParticles);
    SkidMarksReset(gSkidMarks);
    m_startCount++;
    if (Bike36At(m_race, m_race->m_humanEntries[0])) {
      TrafficReset((Traffic *)m_traffic, m_race);
    }
    RestartSounds();
    if (m_race->m_mode & 0x30) {
      Race *r = m_race;
      // The first entry set in the loop's init: at its declaration, its add
      // comes before the counter's clear
      RaceEntry *e;
      int j;

      for (j = 0, e = r->m_entries; j < 5; e++, j++) {
        if (((u32)e->m_flags >> 6) & 1) {
          e->m_points = 0;
          e->m_pointsToAdd = 0;
        }
      }
    }
  } else {
    VtEntry *v;

    v = (VtEntry *)&m_vtable[24];
    ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 0);
    v = (VtEntry *)&m_vtable[23];
    ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 0);
    EndRace();
  }
}

// The word after its jump table, the end of this file's .rodata
extern "C" const int D_800B76FC __attribute__((section(".rodata"))) = 0;

/* The file's .data (0x800C690C): its strings, several read more than once
 * (chunk_36 and chunk_36b declare the first twelve too), the tracks' tables
 * and chunk_37's bike name: all named, declared above, so not small data. */
char gMr3EndTwoPlayersName[] = "EndTwoPlayers";
char gMr3IntFormat[] = "%d";
char gMr3Score1Item[] = "f_score1";
char gMr3Score2Item[] = "f_score2";
char gMr3QaEliminatedName[] = "QA_Eliminated";
char gMr3EndRestartReplayName[] = "EndRestartReplay";
char gMr3EndReplayExitName[] = "EndReplayExit";
char gMr3EndNextReplayRetireName[] = "EndNextReplayRetire";
char gMr3QaEndName[] = "QA_End";
char gMr3Time1Item[] = "f_time1";
char gMr3Time2Item[] = "f_time2";
char gMr3EndRestartName[] = "EndRestart";
char gMr3GameModeName[] = "GameMode";
char gMr3PlayingBonusName[] = "PlayingBonus";
char gMr3NbPlayersName[] = "NbPlayers";
char gMr3ChampSeasonName[] = "ChampSeason";
char gMr3SeasonFinishedName[] = "SeasonFinished";
char gMr3ChampFinishedName[] = "ChampFinished";
char gMr3QuickArcadeFinishedName[] = "QuickArcadeFinished";
char gMr3IsReplayName[] = "IsReplay";
char gMr3ScoreResultsName[] = "Score_results";
char gMr3ScoreEmptyName[] = "Score_empty";
char gMr3ScoreEndRaceName[] = "Score_EndRace";
char gMr3ScoreTop5Name[] = "Score_Top5";
char gMr3ScoreChampName[] = "Score_Champ";
TrackClassTable gMusicReplay = {{1, 6, 7}};
TrackClassTable gMusicRoad = {{4, 10, 12}};
TrackClassTable gMusicOffRoad = {{13, 20, 21}};
Tab36_5 gMusicRoadDemo = {{4, 10, 12, 8, 9}};
Tab36_5 gMusicOffRoadDemo = {{13, 20, 21, 2, 5}};
char gMr3DemoText[] = "DEMO";
// chunk_37's CModuleMr3::PlaceOnGrid copies it
char gMr3MotoXItem[] = "n_motoX";

/* chunk_37's head (docs/matching/issue-38-langimg-chunk37.md) */

extern "C" {
// gMr3MotoXItem's eight bytes, copied as a block (CModuleMr3::PlaceOnGrid);
// only this file copies them so
struct Name37 {
  int m_00; // no use as a field (only its place in the struct)
  int m_04; // no use as a field (only its place in the struct)
};
extern int gMr3StaticUsers;
extern int D_800C6AB0_37[] asm("gMr3MotoXItem"); // "n_motoX"
extern int gRaceFont0[];                         // the fonts
extern int gRaceFont0_s asm("gRaceFont0"); // the same, small to cc1: one la
extern int
    gGameEntryOrder_37 asm("gGameEntryOrder"); // four ints, declared small

// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_37(CModuleMr3 *o, short *v);
}

static inline int Mr3CountKind(Race *r, int kind) {
  int n = 0;
  RaceEntry *end = &r->m_entries[0];
  RaceEntry *p = &r->m_entries[4];

  do {
    if (((u32)p->m_flags >> 6) & 1 && (int)(p->m_flags << 26) >> 27 == kind) {
      n++;
    }
  } while (p-- != end);
  return n;
}

void CModuleMr3::StoreEntryOrder() {
  int i1 = 0;
  int i2 = 0;
  int n = 0;
  int n1 = Mr3CountKind(m_race, 1);
  int n2 = Mr3CountKind(m_race, 2);
  int k;

  if (n2 > 0) {
    do {
      (&gGameEntryOrder_37)[n++] = m_race->m_aiEntries[i2++];
    } while (--n2);
  }
  if (n1 > 0) {
    do {
      (&gGameEntryOrder_37)[n++] = m_race->m_humanEntries[i1++];
    } while (--n1);
  }
  k = 4 - n;
  if (k > 0) {
    do {
      (&gGameEntryOrder_37)[n++] = -1;
    } while (--k >= 0);
  }
}

static inline void VecCopy37(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// A matrix copied as three groups of words, each group loaded before it is
// stored: the rotation in 3 and 2 words, the translation in 3
static inline void MatCopy37(MATRIX *d, MATRIX *s) {
  int *dw = (int *)d;
  int *sw = (int *)s;

  {
    int a = sw[0];
    int b = sw[1];
    int c = sw[2];

    dw[0] = a;
    dw[1] = b;
    dw[2] = c;
  }
  {
    int a = sw[3];
    int b = sw[4];

    dw[3] = a;
    dw[4] = b;
  }
  {
    int a = sw[5];
    int b = sw[6];
    int c = sw[7];

    dw[5] = a;
    dw[6] = b;
    dw[7] = c;
  }
}

void CModuleMr3::ResetEntry(RaceEntry *b, int n, int k) {
  MotoBase *s;
  int j;

  if ((((u32)b->m_flags >> 6) & 1) == 0) {
    b->SetMode(0);
    return;
  }
  b->ClearState();
  b->SetMode(1);
  b->m_time = (u32)-1;
  b->m_lap = -1;
  b->m_flags &= ~0x80;
  b->m_nextGate = m_race->m_sections.m_startGate;
  b->m_lapProgress = -3;
  b->m_14 = -1;
  b->m_raceProgress = -1;
  if (!m_replaying) {
    b->m_place = -1;
  }
  b->m_pointsToAdd = 0;
  for (j = 0; j < 8; j++) {
    m_race->m_lapTimes[n][j] = (u32)-1;
  }
  s = b->m_bike;
  PlaceOnGrid(b, n, k);
  if ((int)(b->m_flags << 26) >> 27 == 1) {
    ((CobjetMotoHumain *)s)->Reset();
  } else if ((int)(b->m_flags << 26) >> 27 == 2) {
    ((MotoAi *)s)->Reset(this);
  }
  PlaceBike(n);
  if (!(m_race->m_mode & 0x3C)) {
    RaceEntryFindSection(b);
    b->m_pointsRun = -0x7FFF;
    b->m_toLine = 0;
  }
  s->PlaceColl((CollSurface *)m_coll);
  if ((int)(b->m_flags << 26) >> 27 == 1) {
    CollFace *nd = 0;
    Vector3 v = s->m_pos;
    CollSurface *g = (CollSurface *)m_coll;
    CollPos *h;
    int i = CollSurfaceFindFace(g, &v, 0, 0);

    if (i != -1) {
      nd = &g->m_faces[i];
    }
    h = s->m_bodyColl;
    h->m_lastFace = (int)h->m_face;
    h->m_face = nd;
    VecCopy37(&h->m_pos, &v);
  }
  b->Restart();
  SfxBikeReset(n, b);
  TrackPlaceBike(m_track, n, this, 1);
}

void CModuleMr3::PlaceOnGrid(RaceEntry *b, int n, int k) {
  MotoBase *s = b->m_bike;
  MotoBase *f;
  char name[8];

  if (b->m_flags & 1) {
    name[0] = 0;
    *(Name37 *)name = *(Name37 *)D_800C6AB0_37;
    name[6] = k + '0';
    name[7] = 0;
    f = (MotoBase *)CobjetListFind((CobjetList *)m_objects, name, 7);
    if (f) {
      MatCopy37(s->m_matp, f->m_matp);
    }
  }
  VecCopy37(&s->m_pos, (Vector3 *)s->m_matp->t);
  *(SVECTOR *)&s->m_rx = ((SVECTOR *)m_startAngles)[k];
  CobjetSetRotationZYX((Cobjet *)s, (SVECTOR *)&s->m_rx, &s->m_pos);
  VecCopy37(&s->m_lastPos, &s->m_pos);
}

void CModuleMr3::RaceEntryFindSection(RaceEntry *b) {
  short i;
  int done;
  TrackPathPoint *e;

  if (m_race->m_sections.m_count > 0) {
    done = 0;
    b->m_sec = -1;
    i = 0;
    while (!done && i < m_race->m_sections.m_count) {
      b->m_pt = 1;
      e = TrackSectionPoint(TrackSectionAt(&m_race->m_sections, i),
                            b->m_pt - 1);
      if (TrackWalkTo(&m_race->m_sections, &i, &b->m_pt, &b->m_bike->m_pos,
                      &b->m_pastLine, 1, (b->m_sec << 16) | b->m_pt, 1, e)) {
        b->m_sec = i;
        b->m_lastSec = i;
        b->m_lastPt = b->m_pt;
        done = 1;
        b->m_pastEnd = TrackSectionAt(&m_race->m_sections, i)->m_segment == -1;
      }
      i++;
    }
  }
}

void CModuleMr3::KeepGhost() {
  Race *r = m_race;
  RaceEntry *b;
  int k;

  if (r->m_mode & 0x102) {
    b = 0;
    if (r->m_humanEntries[0] >= 0) {
      b = &r->m_entries[r->m_humanEntries[0]];
    }
    k = r->m_placeOf[r->m_kind3Entries[0]];
    if (b->m_flagBytes[1] == 3) {
      if (!gReplayPathPlayedSmall ||
          ReplayPathHasRoom((ReplayPath *)&gReplayPathPlayedSmall) || k > 0) {
        ReplayPathCopy((ReplayPath *)&gReplayPathPlayedSmall,
                       (ReplayPath *)&gReplayPathRecordedSmall);
      }
    }
  }
}

static inline RaceEntry *Bike37At(Race *r, int k) {
  RaceEntry *b = 0;

  if (k >= 0) {
    b = &r->m_entries[k];
  }
  return b;
}

void CModuleMr3::ShowGhost() {
  int i;
  RaceEntry *b;

  if (m_race->m_mode & 0x102) {
    if (gReplayPathPlayedSmall) {
      for (i = 0; i < 1; i++) {
        b = Bike37At(m_race, m_race->m_kind3Entries[i]);
        b->m_flags |= 0x40;
      }
    } else {
      for (i = 0; i < 1; i++) {
        b = Bike37At(m_race, m_race->m_kind3Entries[i]);
        b->m_flags &= ~0x40;
      }
    }
  }
  RacePanelSetRacers(gRacePanel, this);
}

// v holds the -1 stored at 0x44 and the other arm's j (the permuter's): a -1
// written there, or through a local set only once, is CSE'd with the one k is
// compared with and kept in a saved register; the original loads it again.
int CModuleMr3::ShowFinish(RaceEntry *e) {
  int v;
  int k = e->m_index;

  if (k != -1) {
    int t = e->m_flagBytes[1];
    int j = e->m_place;

    if (t == 4) {
      char *a = Text(6);
      HudText *p;

      HudListRemoveId(gHud, k + 3);
      p = HudListAddText(gHud, m_hudScreen[k], a, 0x800000, 0x50, 0xFFFFFF,
                         k + 3);
      if (p) {
        p->m_font = 0x11;
        p->m_drawMode = 8;
        v = -1;
        p->m_drawLevel = 0;
        p->m_mask = v;
        p->m_life = 0;
        p->m_align = 0x110;
      }
    } else if (t == 3) {
      v = j;
      ShowPlace(v, k);
    }
  }
  return 0;
}

void CModuleMr3::HidePlaces() {
  int i;

  for (i = 2; i >= 0; i--) {
    HidePlace(i);
  }
}

void CModuleMr3::ShowPlace(u32 i, int k) {
  Screen *t;

  if (i < 3 && k != -1) {
    t = (&gDisplayTable.GetDisplay(m_display)->m_screens)->Get(m_hudScreen[k]);
    m_picTo.vz = (m_picTo.pad * *(int *)((u8 *)&gPicAspects + (i << 2))) >> 12;
    if (m_race->m_mode == 2) {
      m_picTo.vx = t->m_innerW >> 3;
    } else {
      m_picTo.vx = (t->m_innerW - m_picTo.vz) >> 1;
    }
    m_picLinesTo.vx = m_picTo.vx + (m_picTo.vz >> 1);
    m_picLinesFrom.vz = m_picLinesTo.vz = m_picTo.vx + m_picTo.vz + 2;
    Mr3PicSetPlace(&m_pics[i], &m_picFrom);
    Mr3PicMoveTo(&m_pics[i], &m_picTo, 1000);
    m_pics[i].m_owner = m_hudScreen[k];
    m_pics[i].m_linesFrom.vx = m_picLinesFrom.vx;
    m_pics[i].m_linesFrom.vy = m_picLinesFrom.vy;
    m_pics[i].m_linesTo.vx = m_picLinesTo.vx;
    m_pics[i].m_linesTo.vy = m_picLinesTo.vy;
    m_pics[i].m_linesFrom.vz = m_picLinesFrom.vz;
    m_pics[i].m_linesFrom.pad = m_picLinesFrom.pad;
    m_pics[i].m_linesTo.vz = m_picLinesTo.vz;
    m_pics[i].m_linesTo.pad = m_picLinesTo.pad;
  }
}

void CModuleMr3::HidePlace(u32 i) {
  if (i < 3) {
    Mr3PicMoveTo(&m_pics[i], &m_picFrom, 500);
    m_pics[i].m_linesFrom.vx = m_pics[i].m_lines.vx;
    m_pics[i].m_linesFrom.vy = m_pics[i].m_lines.vy;
    m_pics[i].m_linesTo.vx = m_picLinesFrom.vx;
    m_pics[i].m_linesTo.vy = m_picLinesFrom.vy;
    m_pics[i].m_linesFrom.vz = m_pics[i].m_lines.vz;
    m_pics[i].m_linesFrom.pad = m_pics[i].m_lines.pad;
    m_pics[i].m_linesTo.vz = m_picLinesFrom.vz;
    m_pics[i].m_linesTo.pad = m_picLinesFrom.pad;
  }
}

void CModuleMr3::ClearPlace(int i) { m_pics[i].m_owner = -1; }

char *CModuleMr3::Text(int i) {
  char *r = 0;

  if (i != -1) {
    r = TextsGet(gTexts, ((u16 *)m_textIds)[i]);
  }
  return r;
}

char *CModuleMr3::TrackName(int i) {
  char *r = 0;

  switch (i) {
  case 0:
    r = Text(0x39);
    break;
  case 1:
    r = Text(0x3A);
    break;
  case 2:
    r = Text(0x3B);
    break;
  case 3:
    r = Text(0x3C);
    break;
  case 4:
    r = Text(0x3D);
    break;
  case 5:
    r = Text(0x3E);
    break;
  case 6:
    r = Text(0x3F);
    break;
  case 7:
    r = Text(0x40);
    break;
  case 8:
    r = Text(0x41);
    break;
  case 9:
    r = Text(0x42);
    break;
  case 10:
    r = Text(0x43);
    break;
  case 11:
    r = Text(0x44);
    break;
  case 12:
    r = Text(0x45);
    break;
  case 13:
    r = Text(0x46);
    break;
  case 14:
    r = Text(0x47);
    break;
  case 15:
    r = Text(0x48);
    break;
  case 16:
    r = Text(0x49);
    break;
  case 17:
    r = Text(0x4A);
    break;
  }
  return r;
}

void Mr3StaticInit(void) {
  int i;

  if (++gMr3StaticUsers == 1) {
    i = 100;
    while (i--) {
    }
    i = 100;
    while (i--) {
    }
  }
}

void MatRotationSV_37(CModuleMr3 *o, short *v) {
  MatRotation((MATRIX *)o, v[0], v[1], v[2]);
}

/* The file's .sbss (0x800CB3A0-0x800CB3C8; docs/data_map.md, ".bss"), under
 * names of their own so the order is theirs: the music picked (an int; the 0x18
 * bytes after it nothing reads), gMr3IntroDone (chunk_30 and chunk_32 read it
 * too), Mr3StaticInit's users count, gReplayCaptionEntry (and chunk_35).
 * chunk_36 and chunk_36b, the same file's, are objects of their own (their
 * flags). */
extern "C" {
int gRaceMusic_def[7] asm("gRaceMusic");
int gMr3IntroDone_def asm("gMr3IntroDone");
int gMr3StaticUsers_def asm("gMr3StaticUsers");
int gReplayCaptionEntry_def asm("gReplayCaptionEntry");
}
