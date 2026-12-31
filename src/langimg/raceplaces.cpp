#pragma implementation "race_rotation.h"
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
#include "langimg/race_rotation.h"
#include "langimg/racehud.h"
#include "langimg/racepanel.h"
#include "langimg/replay.h"
#include "langimg/scene.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/skidmark.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/traffic.h"
#include "langimg/vecmath.h"
#include <libgte.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

/* chunk_36 from CModuleMr3::StartIdle on, with GCSE again (GCC 2.91.66, -G8,
 * split addresses; docs/matching/issue-37-langimg-chunk36.md):
 * CModuleMr3::EndMenuRanked matches only with it. */

extern int
    gWrongWaySigns[]; // not small: its address split, as the original loads it
extern int *gSeriesTable;

int CModuleMr3::StartIdle() {
  int i;
  RaceEntry *b = m_race->m_entries;

  for (i = 0; i < RACE_MAX_ENTRIES; b++, i++) {
    if ((((u32)b->m_flags >> 6) & 1) &&
        b->m_flagBytes[1] == RaceEntry::MODE_NOT_STARTED &&
        b->Kind() == RaceEntry::KIND_PLAYER &&
        gRace->m_race->m_settings->m_discipline !=
            RaceSettings::DISCIPLINE_FREESTYLE &&
        gRace->m_race->m_settings->m_discipline !=
            RaceSettings::DISCIPLINE_TRIAL &&
        m_race->m_clock < -SECONDS(4) && !b->m_player.m_on) {
      b->m_startTrack = RaceEntry::TRACK_WAITING;
    }
  }
  return 1;
}

// The end menus' pages are opened with their scene's button (OpenMenu's idx:
// the level's menu numbers them)
int CModuleMr3::EndMenu() {
  int opened = 0;

  if (!EndUpdate()) {
    if (!gGameState.m_demo) {

      if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
        char buf[32];
        ScenePage *page = m_gameMenu->m_scene->FindPage("EndTwoPlayers");

        sprintf(buf, "%d", gGameState.m_wins[0]);
        m_gameMenu->SetTextNamed(page, "f_score1", buf);
        sprintf(buf, "%d", gGameState.m_wins[1]);
        m_gameMenu->SetTextNamed(page, "f_score2", buf);
        m_gameMenu->OpenMenu("EndTwoPlayers", 6, 0);
      } else if (gGameState.m_mode != GameState::MODE_TRIAL) {
        if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
          m_gameMenu->OpenMenu("QA_Eliminated", 0, 0);
        }
      } else {
        m_gameMenu->OpenMenu("EndRestartReplay", 6, 0);
      }
      SetActive(0);
      opened = 1;
      m_bikesStep = 0;
      TakeInput(0);
    } else {
      EndRace();
    }
  }
  return opened;
}

int CModuleMr3::EndMenuRanked() {
  int opened = 0;
  RaceEntry *player = m_race->EntryAt(m_race->m_humanEntries[0]);

  if (!EndUpdate()) {
    if (!gGameState.m_demo) {
      int place = m_race->RankOf(0);

      switch (gGameState.m_mode) {
      case GameState::MODE_CHAMPIONSHIP: {
        Championship *champ = Championship::Current();
        ChampProgress *progress = ChampProgress::Current();
        int bonus = gGameState.m_bonus;
        int flag = gGameState.m_settings.m_flagIndex;

        if (bonus != -1) {
          m_gameMenu->OpenMenu("EndReplayExit", 1, 0);
        } else if (champ->AtLastRace(progress)) {
          if (place < 3) { // on the podium
            if (flag != bonus) {
              m_gameMenu->OpenMenu("EndReplayExit", 1, 0);
            } else if (progress->AtLastStage()) {
              m_gameMenu->OpenMenu("EndReplayExit", 1, 0);
            } else {
              m_gameMenu->OpenMenu("EndNextReplayRetire", 1, 0);
            }
          } else {
            m_gameMenu->OpenMenu("EndReplayExit", 1, 0);
          }
        } else {
          m_gameMenu->OpenMenu("EndNextReplayRetire", 1, 0);
        }
        break;
      }
      case GameState::MODE_QUICK_ARCADE:
        if (!player->m_place) {
          if (gGameState.m_seriesEntry >= *gSeriesTable - 1) {
            m_gameMenu->OpenMenu("QA_End", 0, 0);
          } else {
            m_gameMenu->OpenMenu("EndNextReplayRetire", 0, 0);
          }
        } else {
          m_gameMenu->OpenMenu("QA_Eliminated", 0, 0);
        }
        break;
      default:
        if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
          char buf[32];
          ScenePage *page = m_gameMenu->m_scene->FindPage("EndTwoPlayers");
          Race *race;
          RaceEntry *first, *second;

          sprintf(buf, "%d", gGameState.m_wins[0]);
          m_gameMenu->SetTextNamed(page, "f_score1", buf);
          sprintf(buf, "%d", gGameState.m_wins[1]);
          m_gameMenu->SetTextNamed(page, "f_score2", buf);
          race = m_race;
          first = race->EntryAt(race->m_humanEntries[0]);
          second = race->EntryAt(race->m_humanEntries[1]);
          if (race->m_mode == Race::MODE_FREESTYLE_2P) {
            IntToStr(buf, first->m_points);
            m_gameMenu->SetTextNamed(page, "f_time1", buf);
            IntToStr(buf, second->m_points);
            m_gameMenu->SetTextNamed(page, "f_time2", buf);
          } else {
            TimeToStr(buf, first->m_time, 0);
            m_gameMenu->SetTextNamed(page, "f_time1", buf);
            TimeToStr(buf, second->m_time, 0);
            m_gameMenu->SetTextNamed(page, "f_time2", buf);
          }
          m_gameMenu->OpenMenu("EndTwoPlayers", 2, 0);
        } else if (m_race->m_mode & Race::MODES_ONE_PLAYER) {
          m_gameMenu->OpenMenu("EndRestartReplay", 2, 0);
        } else {
          m_gameMenu->OpenMenu("EndRestart", 2, 0);
        }
        break;
      }
      SetActive(0);
      opened = 1;
      m_bikesStep = 0;
      TakeInput(0);
    } else {
      EndRace();
    }
  }
  return opened;
}

int CModuleMr3::CountdownUpdate() { return 1; }

// Five words, a demo's music (the race's three, then two more)
struct MusicTable {
  int m_music[5];
};

extern int
    gRaceSeed; // the race's random seed (Random::TimeSeed; a replay keeps it)
extern int gRaceMusicPicked; // the race's music track, by the track's class

/* The file's .data (0x800C690C): its strings, several read more than once
 * (chunk_36 and chunk_36b declare the first twelve too), declared above
 * unsized, so not small data; then the music tables RaceReset's locals are
 * initialized from (one copy of each, the replay's read twice), its "DEMO" and
 * chunk_37's bike name. */

// Group D46 matched it: the race read as o->m_race everywhere from the 1E08
// test on (no r), so GCSE's PRE register for it covers the 1E08 test, the 1DF4
// store, the counts (whose copy of it then survives) and the placement loop
// (the load after CModuleMr3::ResetEntry is PRE's), and it takes the original's
// $a3; and the tune's x pinned to $v0.
/* The race (re)started: its settings registered on the first start, the HUD's
 * messages set up, the tune chosen, the bikes, cameras and racers reset; or,
 * when the replay can't start, the race's two handlers called instead. */
void CModuleMr3::RaceReset() {
  int ok = 1;
  int i;

  m_reset = 1;
  if (!m_replaying) {
    gRaceSeed = Random::TimeSeed();
  }
  Random::Seed(1, gRaceSeed);
  if (!m_gameMenu) {
    m_gameMenu = (CModuleGameMenu *)gMr3ModuleRunner.Find(
        CModule::KIND_GAME_MENU, MODULE_SUB_ANY);
    m_gameMenu->m_mr3 = this;
  }
  if (gGameState.m_demo) {
    ok = m_demo->m_size && m_demo->m_frames > 0;
  }
  if (ok) {
    GameMenuKeys *keys;
    int music;

    s_introDone = 0;
    gReplayCaptionEntry = -1;
    gReplayIntroSkipFlag = 0;
    if (m_race->m_mode == Race::MODE_TRAINING_SHADOW) {
      s_ghostReplay.ClearWritten();
    }
    KeepGhost();
    m_race->ResetTimes();
    m_bikesState = 1;
    if (m_race->m_record) {
      m_race->m_record->ClearRacers();
    }
    if (!m_startCount) {
      SetVar("GameMode", &gGameState.m_raceVarGameMode, gGameState.m_mode);
      SetVar("PlayingBonus", &gGameState.m_raceVarPlayingBonus,
             gGameState.m_bonus);
      SetVar("NbPlayers", &gGameState.m_raceVarNbPlayers,
             (m_race->m_mode & Race::MODES_TWO_PLAYERS) ? 2 : 1);
      SetVar(s_pointsRankingName, &gGameState.m_raceVarPointsRanking, -1);
      SetVar(s_bonusName, &gGameState.m_raceVarBonus, -1);
      gGameState.m_settings.m_flagIndex = -1;
      SetVar("ChampSeason", &gGameState.m_raceVarChampSeason, -1);
      SetVar("SeasonFinished", &gGameState.m_raceVarSeasonFinished, 0);
      SetVar("ChampFinished", &gGameState.m_raceVarChampFinished, 0);
      if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
        ChampProgress *progress = ChampProgress::Current();
        Championship *champ = Championship::Current();

        SetVar("ChampSeason", &gGameState.m_raceVarChampSeason,
               progress->m_stage);
        SetVar("SeasonFinished", &gGameState.m_raceVarSeasonFinished,
               champ->AtLastRace(progress));
        SetVar("ChampFinished", &gGameState.m_raceVarChampFinished,
               progress->AtLastStage());
      }
      SetVar("QuickArcadeFinished", &gGameState.m_raceVarQuickArcadeFinished,
             0);
      if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE &&
          gGameState.m_seriesEntry >= *gSeriesTable - 1) {
        SetVar("QuickArcadeFinished", &gGameState.m_raceVarQuickArcadeFinished,
               1);
      }
    }
    SetVar("IsReplay", &gGameState.m_raceVarIsReplay, m_replaying);
    if (!m_replaying) {
      SetVar(s_finalPositionName, &gGameState.m_raceVarFinalPosition, -1);
    }
    // The results' pages, each a key shown for its length (ms, -1 until
    // left), with the speaker's line (b19, b20) or none
    keys = &m_gameMenu->m_keys;
    keys->Init();
    if (!(m_race->m_mode & Race::MODES_TWO_PLAYERS) && !m_replaying) {
      keys->Add(GameMenuKeys::KEY_RESULTS,
                m_gameMenu->m_scene->FindPage("Score_results"), 0, SECONDS(20),
                Sfx::SOUND_B18 + 1, 0, 1, 1);
      keys->Add(GameMenuKeys::KEY_EMPTY,
                m_gameMenu->m_scene->FindPage("Score_empty"), 0, SECONDS(5),
                Sfx::SOUND_NONE, 1, 0, 1);
      if (m_race->CountRacing() >= 2 || (m_race->m_mode & Race::MODES_GHOST)) {
        keys->Add(GameMenuKeys::KEY_END_RACE,
                  m_gameMenu->m_scene->FindPage("Score_EndRace"), 0,
                  SECONDS(20), Sfx::SOUND_B18 + 2, 0, 1, 1);
      }
      keys->Add(GameMenuKeys::KEY_TOP5,
                m_gameMenu->m_scene->FindPage("Score_Top5"), 0, -1,
                Sfx::SOUND_NONE, 0, 0, 1);
      if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
        keys->Add(GameMenuKeys::KEY_CHAMP,
                  m_gameMenu->m_scene->FindPage("Score_Champ"), 0, SECONDS(20),
                  Sfx::SOUND_NONE, 0, 0, 1);
      }
    }
    // The music's CD tracks (Music::Play's numbering), tables by the track's
    // class
    if (m_replaying) {
      int tick = gTimer.m_now.m_t >> 9; // the clock's 512 ms steps
      int pick3 = tick % 3;
      int pick2 = tick & 1;

      if (!gGameState.m_raceVarFinalPosition) {
        TrackClassTable winner = {{1, 6, 7}};

        gRaceMusicPicked = winner.m_byClass[pick3];
      } else {
        int pair[2];
        int discipline = m_race->m_settings->m_discipline;
        // A workaround: x pinned to $v0. Set first in both arms (the original
        // takes them into the branches' delay slots) it lives one insn longer
        // than y, and y takes $v0 (2 aligned; set second in the else arm, the
        // arm's constants swap).
        register int x asm("$2");
        int y;

        // The pair stored at the join, as the original interleaves the stores
        // with the index's sll and the address (group D37).
        // The off-road kinds (the music's off-road table's; 4 is another one)
        if (discipline == RaceSettings::DISCIPLINE_MOTOCROSS ||
            discipline == RaceSettings::DISCIPLINE_SUPERCROSS ||
            discipline == 4 || discipline == RaceSettings::DISCIPLINE_TRIAL ||
            discipline == RaceSettings::DISCIPLINE_FREESTYLE) {
          x = 2;
          y = 5;
        } else {
          x = 8;
          y = 9;
        }
        // Pinned: $a0 has many sets, so sched1 doesn't raise the sll as a birth
        // and it stays above the stores (plain, or pair[pick2]: 23 aligned)
        register int off asm("$4") = pick2 << 2;
        pair[0] = x;
        pair[1] = y;

        gRaceMusicPicked = *(int *)((char *)pair + off);
      }
      music = gRaceMusicPicked;
    } else {
      int kind =
          Singleton<TrackList>::Get()->m_tracks[gGameState.m_track].m_class;
      // The race's music, picked at random (rand()'s 0 to 32767 scaled): a
      // race's on a road track or an off-road one (the off-road kinds,
      // RaceSettings' disciplines), a demo's and a replay's
      TrackClassTable road = {{4, 10, 12}};
      TrackClassTable offRoad = {{13, 20, 21}};
      MusicTable demoRoad = {{4, 10, 12, 8, 9}};
      MusicTable demoOffRoad = {{13, 20, 21, 2, 5}};
      TrackClassTable replay = {{1, 6, 7}};

      if (gGameState.m_demo) {
        if (rand() * 2 / 32767 == 1) {
          music = replay.m_byClass[rand() * 2 / 32767];
        } else {
          int pick = rand() * 4 / 32767;

          if (kind == RaceSettings::DISCIPLINE_MOTOCROSS ||
              kind == RaceSettings::DISCIPLINE_SUPERCROSS || kind == 4 ||
              kind == RaceSettings::DISCIPLINE_TRIAL ||
              kind == RaceSettings::DISCIPLINE_FREESTYLE) {
            music = demoOffRoad.m_music[pick];
          } else {
            music = demoRoad.m_music[pick];
          }
        }
      } else {
        int pick = rand() * 2 / 32767;

        if (kind == RaceSettings::DISCIPLINE_MOTOCROSS ||
            kind == RaceSettings::DISCIPLINE_SUPERCROSS || kind == 4 ||
            kind == RaceSettings::DISCIPLINE_TRIAL ||
            kind == RaceSettings::DISCIPLINE_FREESTYLE) {
          music = offRoad.m_byClass[pick];
        } else {
          music = road.m_byClass[pick];
        }
      }
    }
    Music::Play(music, 1);
    {
      // A pin: the original loads m_498 into $a0 for the first bitfield clear
      // (ours $a2)
      register Mr3Step *steps asm("$4") = m_steps;

      steps->m_lastSecondSeq = 0;
    }
    m_steps->m_clockOn = 0;
    m_steps->m_stepRunning = 0;
    if (m_feeds[0]) {
      ((HudFeed *)m_feeds[0])->Clear();
    }
    if (m_feeds[1]) {
      ((HudFeed *)m_feeds[1])->Clear();
    }
    gHudVisibleList->Update(1);
    if (gGameState.m_demo) {
      HudText *text =
          gHudVisibleList->AddText(0, "DEMO", 0, 0, RGB(0xFF, 0xFF, 0), 0);

      if (text) {
        text->m_font = 0x12;
        text->m_life = 0;
        text->m_align = Font::ALIGN_LEFT;
        text->m_mask = 0x10;
      }
    }
    {
      Seq *seq;

      // A pin: the argument in $a0 set before the loop's guard and again after
      // the step, so the guard's beqz takes it from before (the original's
      // slot) and the loop's label is at the call; with the plain copy in the
      // body, the label sits on the copy and the beqz takes the next block's
      // lui (one insn more).
      register Seq *arg asm("$4");

      seq = m_seqs->m_first;
      arg = seq;
      if (seq) {
        do {
          arg->ResetLinks(-1);
          seq = seq->m_next;
          arg = seq;
        } while (seq);
      }
    }
    m_gameMenu->m_captionShown = -1;
    gTimer.Reset();
    m_race->m_timeLimit =
        SECONDS(m_race->m_settings->m_timeLimits[gGameState.m_difficulty]);
    if (m_race->m_mode & Race::MODES_ONE_PLAYER) {
      if (m_replaying) {
        m_replayInput->Rewind();
      } else {
        m_replayInput->Clear();
      }
    }
    for (i = RACE_MAX_PLAYERS - 1; i >= 0; i--) {
      (&((BikeControls *)m_controls)[i])->Clear();
    }
    for (i = RACE_MAX_PLAYERS - 1; i >= 0; i--) {
      m_signs[i].Release();
    }
    switch (gDisplayTable.GetDisplay(m_display)->m_screens.m_layout) {
    case ScreenList::LAYOUT_NONE:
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
      m_race->m_kind = Race::STATE_INTRO;
      m_steps->m_idx = 1;
    } else if (m_race->m_kind != Race::STATE_INTRO) {
      m_race->m_kind = Race::STATE_INTRO;
      if (!m_startCount) {
        m_steps->m_idx = 0;
      } else {
        m_steps->m_idx = 7; // a restart: the intro's last sequence alone
      }
    }
    m_race->m_clock = -SECONDS(6); // the countdown's
    CamerasReset();
    ShowGhost();
    m_track->Track::Reset(this);
    {
      int count;
      int gridOf[RACE_MAX_ENTRIES]; // each entry's place on the grid

      count = m_race->CountKind(RaceEntry::KIND_PLAYER) +
              m_race->CountKind(RaceEntry::KIND_AI);
      for (i = RACE_MAX_ENTRIES - 1; i != 0; i--) {
        gridOf[i] = -1;
      }
      for (; i < count; i++) {
        int k = gGameState.m_entryOrder[i];
        RaceEntry *b = &m_race->m_entries[k];
        // gridOf[i]'s address taken here, so &gridOf's GCSE copy lives two
        // insns in the loop and loop.c hoists it (one insn: "not desirable"),
        // and the address is a reduced giv stepping $s2 as the original's
        // (group D37). The store before the call goes in its delay slot, as
        // the original's; gridOf[i] = i there was 31 aligned.
        int *grid = &gridOf[i];

        // a player's or the AI's
        if ((((u32)b->m_flags >> 6) & 1) &&
            (u32)(b->Kind() - RaceEntry::KIND_PLAYER) < 2) {
          *grid = i;
          ResetEntry(b, k, i);
        }
      }
      // the ghosts on their players' places
      count = m_race->CountKind(RaceEntry::KIND_GHOST);
      for (i = 0; i < count; i++) {
        int k = m_race->m_ghostEntries[i];

        ResetEntry(m_race->EntryAt(k), k, gridOf[m_race->m_humanEntries[i]]);
      }
    }
    if (!m_replaying) {
      Race *race = m_race;
      Seat *seat;

      // Each seat marked with its entry in the race, from the last
      for (i = RACE_MAX_ENTRIES - 1,
          seat = &gGameState.m_seats[RACE_MAX_ENTRIES - 1];
           i >= 0; i--, seat--) {
        seat->m_rank = ((u32)race->m_entries[i].m_flags >> 6) & 1;
      }
      if (!m_replaying) {
        for (i = RACE_MAX_ENTRIES - 1; i >= 0; i--) {
          m_race->m_endTimes[i] = -1;
        }
      }
    }
    if (m_restarts) {
      int players = 0;
      RaceEntry *b = m_race->m_entries;
      int j;

      for (j = 0; j < RACE_MAX_ENTRIES; j++, b++) {
        if (b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
          int path = players++;

          b->SetPath(&m_restarts->m_paths[path]);
        }
      }
    }
    gFrustum.SetView(gFrustum.m_farMax, gFrustum.m_baseHalfFov, 0x800, 0);
    for (i = RACE_MAX_PLAYERS - 1; i >= 0; i--) {
      m_frustums[i].SetView(m_frustums[i].m_farMax, m_frustums[i].m_baseHalfFov,
                            0x800, 0);
    }
    Singleton<RacePanel>::Get()->Setup(this);
    for (i = RACE_MAX_PLAYERS - 1; i >= 0; i--) {
      s_slipstreamFrame[i] = -1;
      if (Singleton<RaceGap>::Get()) {
        Singleton<RaceGap>::Get()->Clear(i);
      }
      if (Singleton<TrickMsg>::Get()) {
        Singleton<TrickMsg>::Get()->Clear(i);
      }
    }
    s_slipstreamImage3 = 0;
    s_slipstreamImage2 = 0;
    s_slipstreamImage1 = 0;
    s_slipstreamImage0 = 0;
    memset(gProgressGauge, 0, sizeof(gProgressGauge));
    {
      // A pin, as the Seq::ResetLinks loop's: the argument set before the loop
      // and again after each call, so the bgez's slot takes the copy and the
      // call after the loop finds o already in $a0 (its slot a nop, as the
      // original's; with o passed, ours copies it there again). m_498's pointer
      // then pinned to $a0 too, or the scheduler hoists the copy above the
      // store and m_498 takes $a1.
      register CModuleMr3 *module asm("$4");

      {
        register Mr3Step *steps asm("$4") = m_steps;

        steps->m_lo = 0x1FFFFF; // its 21 bits set
      }
      module = this;
      for (i = 2; i >= 0; i--) { // the first three places' boxes
        module->ClearPlace(i);
        module = this;
      }
      MapMarker::Reset();
    }
    if (!m_replaying) {
      m_race->KeepPoints(1);
    }
    m_race->SetupSeatBikes();
    if (!m_replaying) {
      gGameState.m_raceFinished = 0;
    } else if (gGameState.m_demo) {
      gGameState.m_raceFinished = 1;
    }
    gParticles.Reset();
    Singleton<SkidMarks>::Get()->Reset();
    m_startCount++;
    if (m_race->EntryAt(m_race->m_humanEntries[0])) {
      ((Traffic *)m_traffic)->Traffic::Reset(m_race);
    }
    RestartSounds();
    if (m_race->m_mode & Race::MODES_FREESTYLE) {
      Race *race = m_race;
      // The first entry set in the loop's init: at its declaration, its add
      // comes before the counter's clear
      RaceEntry *e;
      int j;

      for (j = 0, e = race->m_entries; j < RACE_MAX_ENTRIES; e++, j++) {
        if (((u32)e->m_flags >> 6) & 1) {
          e->m_points = 0;
          e->m_pointsToAdd = 0;
        }
      }
    }
  } else {

    TakeInput(0);
    SetVisible(0);
    EndRace();
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gRacePlacesRodataPad __attribute__((section(".rodata"))) = 0;

/* chunk_37's head (docs/matching/issue-38-langimg-chunk37.md) */

// CModuleMr3::s_motoXItem's eight bytes, copied as a block (PlaceOnGrid)
struct ItemNameCopy {
  int m_words[2]; // "n_motoX" and its terminator, a word at a time
};

void CModuleMr3::StoreEntryOrder() {
  int human = 0;
  int ai = 0;
  int n = 0;
  int humans = m_race->CountKind(RaceEntry::KIND_PLAYER);
  int ais = m_race->CountKind(RaceEntry::KIND_AI);
  int left;

  if (ais > 0) {
    do {
      gGameState.m_entryOrder[n++] = m_race->m_aiEntries[ai++];
    } while (--ais);
  }
  if (humans > 0) {
    do {
      gGameState.m_entryOrder[n++] = m_race->m_humanEntries[human++];
    } while (--humans);
  }
  left = RACE_MAX_ENTRIES - 1 - n;
  if (left > 0) {
    do {
      gGameState.m_entryOrder[n++] = -1;
    } while (--left >= 0);
  }
}

void CModuleMr3::ResetEntry(RaceEntry *b, int n, int k) {
  MotoBase *bike;
  int j;

  if ((((u32)b->m_flags >> 6) & 1) == 0) {
    b->SetMode(RaceEntry::MODE_UNUSED);
    return;
  }
  b->ClearState();
  b->SetMode(RaceEntry::MODE_NOT_STARTED);
  b->m_time = (u32)-1;
  b->m_lap = -1;
  b->m_flags &= ~0x80; // m_bits.m_back
  b->m_nextGate = m_race->m_sections.m_startGate;
  b->m_lapProgress = -3; // a blink code (m_lastLapProgress)
  b->m_lastLapProgress = -1;
  b->m_raceProgress = -1;
  if (!m_replaying) {
    b->m_place = -1;
  }
  b->m_pointsToAdd = 0;
  for (j = 0; j < RACE_MAX_LAPS; j++) {
    m_race->m_lapTimes[n][j] = (u32)-1;
  }
  bike = b->m_bike;
  PlaceOnGrid(b, n, k);
  if (b->Kind() == RaceEntry::KIND_PLAYER) {
    ((CobjetMotoHumain *)bike)->Reset();
  } else if (b->Kind() == RaceEntry::KIND_AI) {
    ((MotoAi *)bike)->Reset(this);
  }
  PlaceBike(n);
  if (!(m_race->m_mode & Race::MODES_STUNTS)) {
    RaceEntryFindSection(b);
    b->m_pointsRun = RACE_ENTRY_POINTS_RUN_UNKNOWN;
    b->m_toLine = 0;
  }
  bike->PlaceColl(m_coll);
  if (b->Kind() == RaceEntry::KIND_PLAYER) {
    CollFace *face = 0;
    Vector3 pos = bike->m_pos;
    CollSurface *coll = m_coll;
    CollPos *body;
    int i = coll->FindFace(&pos, 0, 0);

    if (i != -1) {
      face = &coll->m_faces[i];
    }
    body = bike->m_bodyColl;
    body->m_lastFace = body->m_face;
    body->m_face = face;
    body->m_pos.Set(pos);
  }
  b->Restart();
  BikeSounds::ResetBike(n, b);
  m_track->PlaceBike(n, this, 1);
}

void CModuleMr3::PlaceOnGrid(RaceEntry *b, int n, int k) {
  MotoBase *bike = b->m_bike;
  MotoBase *marker;
  char name[sizeof(ItemNameCopy)];

  if (b->m_flags & 1) { // its flags' bit 0 (only this reads it)
    name[0] = 0;
    *(ItemNameCopy *)name = *(ItemNameCopy *)s_motoXItem;
    name[6] = k + '0'; // the X
    name[7] = 0;
    marker = (MotoBase *)m_objects->Find(name, 7);
    if (marker) {
      bike->m_matp->Copy(*marker->m_matp);
    }
  }
  bike->m_pos.Set(*bike->m_matp->Trans());
  bike->m_angles = ((SVector *)m_startAngles)[k];
  ((Cobjet *)bike)->SetRotationZYX(&bike->m_angles, &bike->m_pos);
  bike->m_lastPos.Set(bike->m_pos);
}

void CModuleMr3::RaceEntryFindSection(RaceEntry *b) {
  short i;
  int done;
  TrackPathPoint *first;

  if (m_race->m_sections.m_count > 0) {
    done = 0;
    b->m_sec = -1;
    i = 0;
    while (!done && i < m_race->m_sections.m_count) {
      b->m_pt = 1;
      first = (m_race->m_sections.SectionAt(i))->Point(b->m_pt - 1);
      if (m_race->m_sections.WalkTo(&i, &b->m_pt, &b->m_bike->m_pos,
                                    &b->m_pastLine, 1,
                                    (b->m_sec << 16) | b->m_pt, 1, first)) {
        b->m_sec = i;
        b->m_lastSec = i;
        b->m_lastPt = b->m_pt;
        done = 1;
        b->m_pastEnd = m_race->m_sections.SectionAt(i)->m_segment == -1;
      }
      i++;
    }
  }
}

void CModuleMr3::KeepGhost() {
  Race *race = m_race;
  RaceEntry *player;
  int ghostPlace;

  if (race->m_mode & Race::MODES_GHOST) {
    player = 0;
    if (race->m_humanEntries[0] >= 0) {
      player = &race->m_entries[race->m_humanEntries[0]];
    }
    ghostPlace = race->m_placeOf[race->m_ghostEntries[0]];
    if (player->m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
      if (!s_ghostReplay.m_written || s_ghostReplay.HasRoom() ||
          ghostPlace > 0) {
        s_ghostReplay.Copy(&s_recordingPath);
      }
    }
  }
}

void CModuleMr3::ShowGhost() {
  int i;
  RaceEntry *b;

  if (m_race->m_mode & Race::MODES_GHOST) {
    // the ghosts (m_ghostEntries' one) in the race (m_bits.m_racing) while
    // there's a run to replay
    if (s_ghostReplay.m_written) {
      for (i = 0; i < 1; i++) {
        b = m_race->EntryAt(m_race->m_ghostEntries[i]);
        b->m_flags |= 0x40;
      }
    } else {
      for (i = 0; i < 1; i++) {
        b = m_race->EntryAt(m_race->m_ghostEntries[i]);
        b->m_flags &= ~0x40;
      }
    }
  }
  Singleton<RacePanel>::Get()->SetRacers(this);
}

// v holds the -1 stored at 0x44 and the other arm's j (the permuter's): a -1
// written there, or through a local set only once, is CSE'd with the one k is
// compared with and kept in a saved register; the original loads it again.
int CModuleMr3::ShowFinish(RaceEntry *e, int index) {
  int v;
  int player = e->m_index;

  if (player != -1) {
    int mode = e->m_flagBytes[1];
    int place = e->m_place;

    if (mode == RaceEntry::MODE_ELIMINATED) {
      char *text = Text(6); // the entry out's
      HudText *hud;

      // the player's text id 3 + its index (Mr3ScriptStep::KIND_WAIT_HUD's)
      gHudVisibleList->RemoveId(player + 3);
      hud = gHudVisibleList->AddText(m_hudScreen[player], text, 0x800000, 0x50,
                                     RGB(0xFF, 0xFF, 0xFF), player + 3);
      if (hud) {
        hud->m_font = 0x11;
        hud->m_drawMode = Font::MODE_COLOUR;
        v = -1;
        hud->m_drawLevel = 0;
        hud->m_mask = v;
        hud->m_life = 0;
        hud->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
      }
    } else if (mode == RaceEntry::MODE_ARRIVED) {
      v = place;
      ShowPlace(v, player);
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

// The first three places have a box (m_pics)
void CModuleMr3::ShowPlace(u32 i, int k) {
  Screen *screen;

  if (i < 3 && k != -1) {
    screen =
        (&gDisplayTable.GetDisplay(m_display)->m_screens)->Get(m_hudScreen[k]);
    m_picTo.vz = (m_picTo.pad * gRacePicAspects[i]) >> 12;
    if (m_race->m_mode == Race::MODE_TRAINING_SHADOW) {
      m_picTo.vx = screen->m_innerW >> 3;
    } else {
      m_picTo.vx = (screen->m_innerW - m_picTo.vz) >> 1;
    }
    m_picLinesTo.vx = m_picTo.vx + (m_picTo.vz >> 1);
    m_picLinesFrom.vz = m_picLinesTo.vz = m_picTo.vx + m_picTo.vz + 2;
    m_pics[i].SetPlace(&m_picFrom);
    m_pics[i].MoveTo(&m_picTo, SECONDS(1));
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
    m_pics[i].MoveTo(&m_picFrom, SECONDS(1) / 2);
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
  char *text = 0;

  if (i != -1) {
    text = gTexts->Get(((u16 *)m_textIds)[i]);
  }
  return text;
}

// The tracks' names are the module's texts 0x39 on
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

/* The file's uninitialized globals (docs/data_map.md, ".bss"). The file is
 * built with -fconserve-space (the Makefile), so each is a common symbol (in
 * psylink's order of their names: maspsx_plus.py, "Commons") and gParticles,
 * whose elements have a constructor (empty), is built by GCC's static
 * initializer under its sentry
 * (__sngParticles): its two arrays' loops of 100, with nothing in them. In
 * .sbss (0x800CB3A0-0x800CB3C8) the music picked, 0x18 bytes nothing reads (a
 * word, then 0x14 bytes on 8: something of 8 bytes or more, which ASPSX put on
 * 8, as the file's .sbss starts on 8), CModuleMr3::s_introDone (chunk_30 and
 * chunk_32 read it too), the sentry, gReplayCaptionEntry (and chunk_35);
 * gParticles, over SBSS_MAX bytes, in .bss. chunk_36 and chunk_36b, the same
 * file's, are objects of their own (their flags). */
int gRaceMusicPicked;
int gRaceUnused;
int gMr3UnusedBuf[5];
int CModuleMr3::s_introDone;
int gReplayCaptionEntry;
Particles gParticles;

// The bikes' objects' names, n_motoX with X the place (PlaceOnGrid). Defined
// after its use: declared unsized (mr3.h), it isn't small data to cc1 (-G5956)
// there, and its address is split %hi/%lo as the original's
char CModuleMr3::s_motoXItem[] = "n_motoX";
