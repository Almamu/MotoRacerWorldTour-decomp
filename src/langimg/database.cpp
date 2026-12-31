#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/hud.h"
#include "langimg/loading.h"
#include "langimg/menupages.h"
#include "langimg/module.h"
#include "langimg/sdf.h"
#include "langimg/sfx.h"
#include <string.h>

/* The game's set-up (Game::Setup), the data file (Database) and the records'
 * tables (Record, RecordTable), the end of the card pages' original object
 * (the old chunk_71's tail, docs/matching/issue-72-langimg-chunk71.md). The
 * object's data and .sbss are defined here, at its end, as the original has
 * them: the sound preview's (optionpages.cpp's), the world pages'
 * (worldpage.cpp's), then the game's and the data file's. */

extern int
    gUnreadCardPagesWord; // after it in this file's .sbss; nothing reads it
extern char gCardSaveFileName[];

extern int gTeams, gTeamNames, gSeriesTable, gPlacePoints, gDemoReplays,
    gDbTexts;
extern int *gTrackTypes; // each track's type (the data file's root 4)
extern int gUnreadGameSetupWord, gCardPagesDisplay;

/* The game's state set up once: counters, the cards, the tracks' laps. */
// gDisplayTable and gGameState are small data (gGameState from -G5956), so
// their addresses are one la at each use, as the original's. The counter's
// result is held in a local and stored after the two flags (0 first): stored
// straight from the call, the last call's stack arguments came out in other
// registers and order.
int Game::Setup(void) {
  int ok;

  Sfx::Init();
  CobjetAngles::Clear();
  gUnreadGameSetupWord = 0;
  gHudVisibleList = new HudList;
  gHudVisibleList->Alloc(0x40);
  gHudTextObjects.Alloc(0x10, 0x400);
  ok = Database::Load();
  gGameState.SetFlagPtrs();
  if (ok) {
    if (Singleton<TrackList>::Get()->m_count == TRACK_LIST_COUNT) {
      int i;

      for (i = 0; i < TRACK_LIST_COUNT; i++) {
        gTrackTypes[i] = Singleton<TrackList>::Get()->m_tracks[i].m_class;
      }
    }
    int display = gDisplayTable.Find(gDisplayTable.Get(0));
    gGameState.m_demo = 0;
    gGameState.m_bonus = -1;
    gCardPagesDisplay = display;
    ok = gMr3ModuleRunner.Post(2, -1, ModuleMsg::WHAT_CREATE,
                               CModule::KIND_MENU, 2, &gCardPagesDisplay,
                               CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE |
                                   CModule::FLAG_INPUT) != 0;
  }
  return ok;
}

/* A data file's name (Data\DB_D_n.sdf), made by its first user. */
char *Database::FileName(void) {
  if (!s_fileName) {
    int language;

    s_fileName = new char[16];
    strncpy(s_fileName, s_fileNameFormat, 16);
    s_fileName[15] = 0;
    s_fileName[8] = 'D';
    if (Singleton<BootInfo>::Get() &&
        Singleton<BootInfo>::Get()->m_magic == BOOT_INFO_MAGIC) {
      language = Singleton<BootInfo>::Get()->m_languageB;
    } else {
      language = (u8)gDefaultLanguage[0];
    }
    s_fileName[10] = language + '0'; // DB_D_n's n
  }
  return s_fileName;
}

char *Record::ClearName(char *name) {
  *name = 0;
  return name;
}

/* A name of up to three characters copied. */
int Record::SetName(char *to, char *from) {
  int set = 0;

  if (from && *(s8 *)from) {
    if (strlen(from) < RECORD_NAME_LENGTH) {
      strncpy(to, from, RECORD_NAME_LENGTH);
      to[RECORD_NAME_LENGTH - 1] = 0;
      set = 1;
    }
  }
  return set;
}

Record::Record() {
  ClearName(m_name);
  Clear();
}

void Record::Clear() {
  m_value = -1;
  m_grid = -1;
  m_racer = -1;
  m_name[0] = 0;
}

void Record::ClearRacer() { m_racer = -1; }

RecordTable::RecordTable() {
  m_lowFirst = 1;
  Clear();
}

void RecordTable::ClearBest() {
  int i;

  for (i = RECORD_TABLE_BEST_COUNT - 1; i >= 0; i--) {
    m_best[i].Clear();
  }
}

void RecordTable::ClearOne() { m_one.Clear(); }

void RecordTable::Clear() {
  ClearBest();
  ClearOne();
}

void RecordTable::ClearRacers() {
  int i = RECORD_TABLE_BEST_COUNT;
  Record *record = m_best;

  for (; i != 0; i--) {
    record->ClearRacer();
    record++;
  }
  m_one.ClearRacer();
}

/* The file's end (the old chunk_71): the records' insertions
 * (RecordTable::Insert, RecordTable::SetOne) and the data file
 * (Database::Load), then the file's data and .sbss
 * (docs/matching/issue-72-langimg-chunk71.md) */

// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss")
short SndPreview::s_volume;
int gUnreadCardPagesWord;
int gCardPagesDisplay;

/* A value put in the group's table of five in its order, the entries after
 * it moved down one; 0 if it doesn't go in. */
// The two searches are the same shape, a first compare and a do-while (a while
// or a for is rotated, the counter's increment duplicated): the ascending one
// compares the value the -1 test read (entryValue), the descending one reads
// its first entry again. Written with gotos, the ascending loop let CSE follow
// the jump into the descending one and reuse that value, which only
// -fno-cse-follow-jumps undid. The copy loop has its own `if (i <
// RECORD_TABLE_BEST_COUNT - 1)`: with only the for's guard, j =
// RECORD_TABLE_BEST_COUNT - 1 is set before the guard's branch and takes its
// delay slot, where the original has inserted = 1.
int RecordTable::Insert(u32 value, char *name, int grid, int racer) {
  int inserted = 0;

  if (value != (u32)-1) {
    int i = 0;
    Record *record = m_best;
    int j;
    u32 entryValue;

    if (~record->m_value) {
      if (m_lowFirst) {
        entryValue = record->m_value;
        if (entryValue < value) {
          do {
            record++;
            if (++i >= RECORD_TABLE_BEST_COUNT) {
              goto out;
            }
            entryValue = record->m_value;
          } while (~entryValue && entryValue < value);
        }
      } else {
        if (value < (u32)record->m_value) {
          do {
            record++;
            if (++i >= RECORD_TABLE_BEST_COUNT) {
              goto out;
            }
            entryValue = record->m_value;
          } while (~entryValue && value < entryValue);
        }
      }
    }
    if (i < RECORD_TABLE_BEST_COUNT) {
      inserted = 1;
      if (i < RECORD_TABLE_BEST_COUNT - 1) {
        for (j = RECORD_TABLE_BEST_COUNT - 1; i < j; j--) {
          Record *entry = &m_best[j];

          entry->m_value = entry[-1].m_value;
          entry->m_nameWord = entry[-1].m_nameWord;
          entry->m_racer = entry[-1].m_racer;
          entry->m_grid = entry[-1].m_grid;
        }
      }
      m_best[i].m_grid = grid;
      m_best[i].m_value = value;
      m_best[i].m_racer = racer;
      // the name's word stored through m_name: as m_nameWord (the union's
      // member) the stores are scheduled otherwise (94 instructions)
      *(int *)m_best[i].m_name = *(int *)name;
    }
  }
out:
  return inserted;
}

/* The last entry set, if it's empty or the value goes the group's way. */
int RecordTable::SetOne(u32 value, char *name, int grid, int racer) {
  int set = 0;
  u32 oneValue = m_one.m_value;

  if (oneValue == (u32)-1 || (value < oneValue && m_lowFirst) ||
      (oneValue < value && !m_lowFirst)) {
    m_one.m_value = value;
    m_one.m_grid = grid;
    m_one.m_racer = racer;
    m_one.m_nameWord = *(int *)name;
    set = 1;
  }
  return set;
}

/* The data file (Data\DB_D_n.sdf, Database::FileName) loaded, its 11 roots to
 * these globals. */
int Database::Load(void) {
  void *roots[11];
  void **rootList = roots;

  roots[0] = &gTeams;
  roots[1] = &gTeamNames;
  roots[2] = Championship::s_all;
  roots[3] = &gSeriesTable;
  roots[4] = &gTrackTypes;
  roots[5] = &gPlacePoints;
  roots[6] = &gDemoReplays;
  roots[7] = &gDbTexts;
  roots[8] = &KernTables::s_instance;
  roots[9] = &TrackList::s_instance;
  roots[10] = &gDefaultRecords;
  FileName();
  return Sdf::Load(s_fileName, rootList, sizeof(roots) / sizeof(*roots), 0, 0,
                   0, 0) != 0;
}

/* This chunk's .data (0x800C9CD8), its two files': the sound preview's
 * part (the card file's name, the preview's state, a word chunk_27 and
 * chunk_70 read, its pages' names, then two words nothing reads), and from
 * 0x800C9D3C the game state's part (the file of the strings in .rodata):
 * words chunk_72, 26, 27, 71 and 05/27b/65 read (gMenuSkipRaceResult,
 * chunk_26's, a second name in the first), the game modes' table (nothing reads
 * it), the tracks' short names (chunk_28 and chunk_29 read the table), the game
 * state's words (gamestate.h) and the data file's name. All declared above
 * or second names. */
char gCardSaveFileName[] = "MRWT";
int SndPreview::s_handle = -1;
int SndPreview::s_stopTime = 0;
s8 SndPreview::s_on = 0;
s8 SndPreview::s_master = 0;
WorldPage *WorldPage::s_instance = 0;
char gWorldPagePrefix[] = "WORLD";
char gWorldBlk2Item[] = "f_blk2";
char gWorldT0Item[] = "f_t0";
char gWorldTabInt03Name[] = "TabInt03";
char gWorldMotoItem[] = "f_MOTO";
char gWorldSelWorldName[] = "SelWorld";
char gWorldSelWorld2Name[] = "SelWorld2";
int gUnreadSndPreviewWords[2] = {-1, 0}; // nothing reads it

s8 Game::s_initDone = 0; // set to 1 by Game::Init; nothing reads it
// While set, CModuleMenu starts as back from a race (m_fresh 0) but opens no
// race's page; nothing sets it
s8 gMenuSkipRaceResult = 0;
int gDefaultLanguage[8] = {0, -1, 0, -1, 0, -1, 0, -1};
int gSeriesStartEntry[5] = {-1, -1, -1, -1, -1};
s8 gWidescreen = 0;
int gUnreadGameWord0 = 30000; // no code names these two
int gUnreadGameWord1 = 0;
char gGameModeFreeStyleName[] = "FreeStyle";
char gGameModeTrafficName[] = "Traffic";
char gGameModeTrialName[] = "Trial";
char gGameModeDragsterName[] = "Dragster";
char gGameModeQuickArcadeName[] = "QuickArcade";
char gGameModeTrainingName[] = "Training";
char gGameModeTimeAttackName[] = "TimeAttack";
char gGameModeSingleRaceName[] = "SingleRace";
char gGameModeChampionshipName[] = "Championship";
char gGameModeTrainingWithShadowName[] = "TrainingWithShadow";
// A game mode's number and name (this file's own table; no code names it)
struct GameModeName {
  int m_id;
  char *m_name;
};
GameModeName gGameModeNames[10] = {
    {GameState::MODE_FREESTYLE, gGameModeFreeStyleName},
    {GameState::MODE_TRAFFIC, gGameModeTrafficName},
    {GameState::MODE_TRIAL, gGameModeTrialName},
    {GameState::MODE_DRAGSTER, gGameModeDragsterName},
    {GameState::MODE_QUICK_ARCADE, gGameModeQuickArcadeName},
    {GameState::MODE_TRAINING, gGameModeTrainingName},
    {GameState::MODE_TIME_ATTACK, gGameModeTimeAttackName},
    {GameState::MODE_SINGLE_RACE, gGameModeSingleRaceName},
    {GameState::MODE_CHAMPIONSHIP, gGameModeChampionshipName},
    {GameState::MODE_TRAINING_SHADOW, gGameModeTrainingWithShadowName},
};
char gTrackShortSdf[] = "Sdf";
char gTrackShortSuz[] = "Suz";
char gTrackShortBar[] = "Bar";
char gTrackShortChi[] = "Chi";
char gTrackShortRey[] = "Rey";
char gTrackShortUsa[] = "Usa";
char gTrackShortSac[] = "Sac";
char gTrackShortEas[] = "Eas";
char gTrackShortIdM[] = "IdM";
char gTrackShortIM2[] = "IM2";
char gTrackShortIM3[] = "IM3";
char gTrackShortTri[] = "Tri";
char gTrackShortTr2[] = "Tr2";
char gTrackShortFSt[] = "FSt";
char gTrackShortTfc[] = "Tfc";
char gTrackShortTf2[] = "Tf2";
char gTrackShortDr1[] = "Dr1";
char gTrackShortDr2[] = "Dr2";
char *gTrackShortNames[18] = {
    gTrackShortSdf, gTrackShortSuz, gTrackShortBar, gTrackShortChi,
    gTrackShortRey, gTrackShortUsa, gTrackShortSac, gTrackShortEas,
    gTrackShortIdM, gTrackShortIM2, gTrackShortIM3, gTrackShortTri,
    gTrackShortTr2, gTrackShortFSt, gTrackShortTfc, gTrackShortTf2,
    gTrackShortDr1, gTrackShortDr2,
};
GameRecords *gDefaultRecords = 0;
int gTeams = 0;
int gTeamNames = 0;
Championship *Championship::s_all[1] = {0};
int gSeriesTable = 0;
int *gTrackTypes = 0;
int gPlacePoints = 0;
int gDemoReplays = 0;
int gDbTexts = 0;
char *Database::s_fileName = 0;
char Database::s_fileNameFormat[] = "Data\\DB_X_X.sdf";
