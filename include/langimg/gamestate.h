#ifndef LANGIMG_GAMESTATE_H
#define LANGIMG_GAMESTATE_H

// The game's state (gGameState, 0x1744 bytes; chunks 71-72): the settings
// and the progress the menus edit (GameSettings, the 0x154 bytes chunk_27
// copies to the menus' scene as its script's variables and back), the player's
// bike setups (motor.h's MotorSetup, by track and bike), the tracks' records,
// the five seats of a race, and the race's own state (the mode, the track, the
// seats' points and ranks). Earlier passes called it the cards' state: it isn't
// the memory card's own (memcard.h), but its first 0x15AC bytes, up to the
// records' end, are what a save holds (chunks 69-71 hand gGameStatePtr and
// 0x15AC to the card's menus, and copy a loaded save back over it).
//
// Its readers are built at -G5956 (Makefile): gGameState is small data to cc1
// there and each of its fields is one access. GameState, Record and RecordTable
// are placeholder names (their functions methods); the rest plain names.

#include "common.h"
#include "langimg/motor.h"
#include "langimg/singleton.h"

#define RECORD_NAME_LENGTH 4 // Record::m_name's size: three initials, the end

// A record (12 bytes): a value (a time; -1 for none), the initials it was
// made with (three characters) and two more numbers
struct Record {
  int m_value;
  union {
    char m_name[RECORD_NAME_LENGTH]; // its maker's initials
    int m_nameWord;                  // the same, copied as one word
  };
  short m_racer; // the racer who made it (its index in the race); -1 after the
                 // race
  short m_grid;  // its entry's m_grid (RecordTable::Insert's d), -1 none

  // The records (chunk_71)
  Record();
  void Clear();
  void ClearRacer();
  // s's fields copied one by one (raceclock.cpp's inline); s's racer and grid
  // (racebikes.cpp's)
  inline void CopyFrom(Record *s);
  inline void CopyRacerGrid(Record *s);
  // Initials emptied, or set from s if it's one to three characters (returns 1
  // then; chunk_70b)
  static char *ClearName(char *name);
  static int SetName(char *to, char *from);
};

// A record table's best records (RecordTable::m_best)
#define RECORD_TABLE_BEST_COUNT 5

// A table of the five best records, in its order, and one more set on its
// own (0x4C bytes)
struct RecordTable {
  int m_lowFirst; // 1: the lower values first (times); 0: the higher
  Record m_best[RECORD_TABLE_BEST_COUNT];
  Record m_one;

  RecordTable();
  void ClearBest();
  void ClearOne();
  void Clear();
  void ClearRacers();
  // A value put in the five best in its order, the records after it moved
  // down one; 0 if it doesn't go in
  int Insert(u32 value, char *name, int grid, int racer);
  // The one record set, if it's empty or the value goes the table's way
  int SetOne(u32 value, char *name, int grid, int racer);
};

// A track's two tables (0x98 bytes)
typedef struct TrackRecords {
  RecordTable m_a, m_b;
} TrackRecords;

// A stage of a championship, from the data file (24 bytes)
typedef struct ChampStage {
  int *m_settings[3]; // by gGameState.m_difficulty, then race:
                      // gGameState.m_aiSkill's
  int *m_tracks;      // 0x0C: by race
  int m_races;        // how many races
  int m_bike;         // 0x14: the bike it's raced on
} ChampStage;

// A championship, from the data file: its stages
struct ChampProgress;
#define CHAMP_PODIUM_PLACES 3 // the places on a championship race's podium
typedef struct Championship {
  // The championships (GameSettings::m_curChamp; the menus' pages sc.course,
  // sc.cross, sc.worldtour)
  enum { CHAMP_ROAD, CHAMP_CROSS, CHAMP_WORLD_TOUR };

  ChampStage *m_stages;

  // Whether p is at its stage's last race
  int AtLastRace(ChampProgress *p);
  // The data file's championship i, the one being run (GameSettings::
  // m_curChamp), and whether that one is at its last race
  static Championship *Get(int i);
  static Championship *Current(void);
  static int CurrentAtLastRace(void);

  // The data file's (a pointer, database.cpp's), read as an array
  static Championship *s_all[];
} Championship;

// The game's counts: the tracks with a flag and setups (GameSettings::m_tracks,
// GameState::m_trackSetups), a race's seats, the championships and each one's
// stages, and the bikes of a class (a bank's rows: m_p1Bike + m_bike *
// GAME_CLASS_BIKES)
#define GAME_TRACK_COUNT 11
#define GAME_SEAT_COUNT 5
#define GAME_CHAMP_COUNT 3
#define GAME_CHAMP_STAGES 3
#define GAME_CLASS_BIKES 8
// GameState::m_ranks' words while sorted: the seat in the low bits, its points
// above
#define GAME_RANK_SEAT_MASK 0xF
#define GAME_RANK_POINTS_SHIFT 8

// A championship's progress (20 bytes)
struct ChampProgress {
  // A stage's place (m_place) besides 1 to 3, a podium's
  enum { PLACE_CLOSED = -1, PLACE_OPEN = 0 };

  int m_stage;                    // the stage being run (0 to 2)
  int m_race;                     // the race of the stage being run
  int m_place[GAME_CHAMP_STAGES]; // each stage's best place: 1 to 3 on the
                                  // podium, 0 open, -1 closed

  // Set up (cleared), cleared, and whether it's at its last stage
  ChampProgress();
  void Clear();
  int AtLastStage();
  // The progress of championship i, of the one being run
  static ChampProgress *Get(int i);
  static ChampProgress *Current(void);
};

// The sound's settings: a mode, then six volumes in percent
typedef struct SoundSettings {
  int m_mode;
  int m_volume[6];

  // Applied: the output mode, then the volumes (Sfx's channels)
  void Apply();
} SoundSettings;

#define GAME_SETTINGS_PAD_LAYOUTS_ANALOG 2 // m_padLayouts' first analog pad's

// The settings and the progress the menus edit (0x154 bytes, at the state's 4;
// GameSettings::Defaults has their defaults). They are the menu scenes' shared
// script variables, in this order (Scene::SetState copies them after the 2 + 20
// local ones: every Menu_N.Sdf lists the same 107 variables, the last 85
// these), so the fields take the variables' names: Language, Difficulty,
// NbPlayers, GameMode and GameMode2, ...
typedef struct GameSettings {
  // m_speedUnits' units
  enum { SPEED_UNITS_MPH, SPEED_UNITS_KMH };

  int m_language;   // Language
  int m_difficulty; // Difficulty (Race::SettingsFromMenu:
                    // gGameState.m_difficulty)
  int m_twoPlayers; // NbPlayers: 0 one player, 1 two (gGameState.m_twoPlayers);
                    // the MOTOS pages pick m_curTrack and m_category by it
  int m_gameMode[2]; // GameMode, GameMode2: the mode by m_twoPlayers
                     // (gGameState.m_mode)
  // 0x14: CurTrack, CurTrack2 (by m_twoPlayers), DragsterTrack, TrialTrack,
  // TrafficTrack
  int m_curTrack[5];
  int m_category[2][2]; // 0x28: CategorySpeed, CategoryDirt; for two players,
                        // CategorySpeed2, CategoryDirt2
  int m_champTeam;      // 0x38: ChampTeam
  // 0x3C: ChSpeedSeason, ChCrossSeason, ChWorldTourSeason (each with its
  // Track and Val1-Val3)
  ChampProgress m_champ[GAME_CHAMP_COUNT];
  int m_curChamp;   // 0x78: ChampType, the championship being run
  int m_thirdChamp; // 0x7C: ChWorldTourValid, set when the first two have all
                    // their stages placed
  // 0x80: ValidStdFrance, ValidSuzuka, ..., ValidIleMan3: a flag per track, set
  // by a championship's race on it
  int m_tracks[GAME_TRACK_COUNT];
  // 0xAC: ValidTrial, ValidTrial2, ValidFreeStyle, ValidTraffic,
  // ValidTraffic2, ValidDragster1, ValidDragster2, Valid500Speed, Valid250Dirt:
  // the flags m_flagPtrs points to
  int m_flags[9];
  int m_bike[2];         // 0xD0: P1_NoMoto, P2_NoMoto (the MOTOS pages' rows)
  int m_gear[2];         // 0xD8: P1_GearType, P2_GearType
  SoundSettings m_sound; // 0xE0: SndType, SndMaster, SndMoto, SndAmbience,
                         // SndSfx, SndVoice, SndCD
  int m_screenX; // 0xFC: PosScreenX, the screen's position (Display's m_x, -10
                 // to 20)
  int m_screenY; // 0x100: PosScreenY (m_y, 0 to 40)
  int m_is4_3;   // 0x104: Is4_3
  int m_splitMode;  // 0x108: Split_Mode (CModuleMr3::SetupRace's cameras for
                    // two)
  int m_speedUnits; // 0x10C: SpeedUnit: 0 mph, 1 km/h
                    // (SpeedInUnits, chunk_09)
  int m_byTrack;    // 0x110: CustomExpert: GameState::CurrentSetup picks from
                    // m_trackSetups, not by the laps
  int m_padLayouts[4];   // 0x114: Pad1, Pad2, DualShock1, DualShock2: each
                         // player's buttons' layout (chunk_68b's 8),
                         // [GAME_SETTINGS_PAD_LAYOUTS_ANALOG + i] for an analog
                         // pad
  int m_padVibration[2]; // 0x124: Vib1, Vib2: each player's vibration (0 off)
  // 0x12C: nBPStart, nBPModes, nBPOptions, nBPChamp, nBPPits, nBPTimeAttack,
  // nBPTrack1, nBPTrack2: the button each of those pages has selected
  int m_pageButton[8];
  int m_flagIndex;   // 0x14C: HandlingMsg: the flag set by a championship's
                     // race (m_flagPtrs' index), or -1
  int m_restartMenu; // 0x150: ReStartMenu: 2 or 5 once a championship's race
                     // is done
  // m_language: gLanguageNames' order
  enum {
    LANGUAGE_ENGLISH,
    LANGUAGE_FRENCH,
    LANGUAGE_GERMAN,
    LANGUAGE_ITALIAN,
    LANGUAGE_SPANISH,
    LANGUAGE_SWEDISH
  };
  // m_restartMenu: how the menus were left, 0 at the start. The mode pages'
  // buttons set 1-3 and 7-9 (Menu_N.Sdf's scripts), the race's code the others
  enum {
    RESTART_NONE,
    RESTART_MODES,        // a bonus mode (traffic, dragster, freestyle, trial)
    RESTART_CHAMPIONSHIP, // a championship (and its race done: ChampRaceDone)
    RESTART_QUICK_ARCADE,
    RESTART_CHANGE_TRACK, // the pause menu's: straight to the next race
    RESTART_NEXT_RACE,    // a championship's next race (Race::Start)
    RESTART_RETIRED,      // a two-player race given up (and the end
                          // cinematic's cheat); nothing tests it
    RESTART_TRAINING,
    RESTART_TIME_ATTACK,
    RESTART_SINGLE_RACE,
    RESTART_DEMO // a demo's end (CModuleMenu::Frame)
  };

  GameSettings();  // its championships set up, then Defaults
  void Defaults(); // the settings' defaults
} GameSettings;

// A seat of the race (8 bytes)
typedef struct Seat {
  u8 m_colour;
  s8 m_bike;  // the bike
  s8 m_rank;  // ranked by GameState::Rank
  int m_kind; // its entry's kind (RaceEntry::KIND_*; Race::PostModules): the
              // AI's gGameState.m_aiCount of them, a ghost in training and time
              // attack

  Seat();       // cleared
  void Clear(); // no bike, kind or rank
} Seat;

// The setups (and the menus' motors) of a bank: GameState::m_setups' blocks,
// and m_trackSetups' setups by track
#define GAME_SETUPS_PER_BANK 16

// What a save holds: GameState's first bytes, up to m_records' end
#define GAME_STATE_SAVE_SIZE 0x15AC

#define GAME_TRACK_IDS 18 // every track's id (m_track, m_records)

// The game's state (0x1744 bytes)
struct GameState {
  // The game mode (m_mode; GameSettings::m_gameMode, database.cpp's
  // gGameModeNames)
  enum {
    MODE_FREESTYLE,
    MODE_TRAFFIC,
    MODE_TRIAL,
    MODE_DRAGSTER,
    MODE_QUICK_ARCADE, // a series of races (SeriesStart)
    MODE_TRAINING,
    MODE_TIME_ATTACK,
    MODE_SINGLE_RACE,
    MODE_CHAMPIONSHIP,
    MODE_TRAINING_SHADOW // training against a shadow
  };
  // m_raceFlags' bits, after a race (GameState::ChampRaceDone, SeriesNext)
  enum {
    RACE_FLAG_PODIUM = 1,      // a championship's race ended on the podium
    RACE_FLAG_OFF_PODIUM = 2,  // or off it
    RACE_FLAG_SERIES_DONE = 4, // the quick arcade's last race won
    RACE_FLAG_LAST_STAGE = 8   // the championship's last stage done
  };
  // The bonuses (m_flagPtrs' index; m_bonus, m_settings.m_flagIndex,
  // m_raceVarBonus): two bikes and the bonus modes' races; 0 and 3 point to a
  // spare flag (the menus' "erreur" pages)
  enum {
    BONUS_NONE = -1,
    BONUS_SPARE,
    BONUS_500,
    BONUS_DRAGSTER,
    BONUS_SPARE2,
    BONUS_250,
    BONUS_FREESTYLE,
    BONUS_TRAFFIC,
    BONUS_TRIAL,
    BONUS_DRAGSTER2,
    BONUS_TRAFFIC2,
    BONUS_TRIAL2
  };
  // The START page's cheats (gCheatSeqs' values, StartPage::CheatKey): most
  // toggle their bit in m_cheats (1 << CHEAT_*), the unlocks act once
  enum {
    CHEAT_SLOW_AI,     // the AI's bikes accelerate a third as fast
    CHEAT_BUILD_TEXT,  // the build's version and date on the START page
    CHEAT_TURBO,       // the bikes' top speed, torque and grip raised
    CHEAT_LEAN,        // the bike leaned in steps when still (m_cheatLean)
    CHEAT_TIMERS,      // the speed and distance timers, the first lap's time
    CHEAT_ALL_TRACKS,  // every track's and mode's flag set
    CHEAT_BONUS_BIKES, // the two bonus bikes' flags set
    CHEAT_WORLD_TOUR,  // the third championship opened
    CHEAT_ALL_STAGES,  // every championship's stages opened (and the third)
    CHEAT_END_CINE,    // the menu left for the end cinematic
    CHEAT_DEBUG_BITS   // m_debugBits shown (CModuleMr3::DrawCheatBits)
  };

  int m_unused00; // 0x18 once reset, never read
  GameSettings m_settings;
  // 0x158: the race HUD's switches (set by GameState::Reset; MapMarker::Draw
  // reads bits 0-2 as one word, the race's frame sets bit 4)
  union {
    u32 m_bits;
    struct {
      u32 m_markersSides : 1;  // the map's markers at the left and right edges
      u32 m_markersBehind : 1; // and at the bottom (behind the camera)
      u32 m_markersOnScreen : 1; // and those within the screen
      u32 m_unusedBit3 : 1;      // only cleared
      u32 m_bothGauges
          : 1; // the two players' progress gauge drawn (each frame)
      u32 m_unusedBits : 26; // only cleared
    } m_bit;
  };
  // 0x15C: the player's bike setups: three blocks, picked by the track's laps
  MotorSetup m_setups[3 * GAME_SETUPS_PER_BANK];
  // 0x36C: or a block by track (m_settings.m_byTrack)
  MotorSetup m_trackSetups[GAME_TRACK_COUNT][GAME_SETUPS_PER_BANK];
  TrackRecords m_records[GAME_TRACK_IDS]; // 0xAFC: by track
  int m_unused15AC;              // cleared by GameState::Reset, never read
  Seat m_seats[GAME_SEAT_COUNT]; // 0x15B0
  // 0x15D8: the record table the solo races use (Race::MODES_SOLO: training,
  // against a shadow, time attack), cleared as each race module starts
  RecordTable m_soloRecords;
  u8 m_unused1624[4]; // nothing reads or writes them
  u32 m_raceFlags; // 0x1628: after a race, 1 on the podium, 2 not, 4 the last
                   // done, 8 the championship's last stage
  int m_raceFinished;  // 0x162C: a player's entry arrived (not all out:
                       // CModuleMr3::RaceOver); the championship goes on by it
  int *m_flagPtrs[11]; // 0x1630: GameState::SetFlagPtrs' pointers to the
                       // settings' flags
  // 0x165C: the race module's variables (CModuleMr3::SetVar's)
  int m_raceVarUpdateTop5;
  int m_raceVarEndOfRaceStatus;
  int m_raceVarIsReplay;
  int m_raceVarGameMode;
  int m_raceVarFinalPosition;
  int m_raceVarPointsRanking;
  int m_raceVarBonus;
  int m_raceVarBonusTrack;
  int m_raceVarPlayingBonus;
  int m_raceVarChampSeason;
  int m_raceVarSeasonFinished;
  int m_raceVarChampFinished;
  int m_raceVarQuickArcadeFinished;
  int m_raceVarNbPlayers;
  int m_seriesEntry; // 0x1694: mode 4's race, an entry of gSeriesTable
                     // (GameState::SeriesNext)
  int m_difficulty;  // 0x1698: the settings' m_difficulty, for the race
  int m_bike;        // 0x169C: the player's bike
  int m_track;       // 0x16A0: the current track
  int m_twoPlayers;  // 0x16A4
  int m_mode;        // 0x16A8: the game mode (MODE_*)
  int m_laps;        // 0x16AC: the race's laps (the track's, a series race's)
  int m_aiCount;     // 0x16B0: the AI's seats (a series race's)
  int m_aiSkill;     // 0x16B4: added to the AI's skill (Track::m_aiSkill,
                     // MotoAi::Setup), by the series race or bonus
  // 0x16B8: the players' bikes in their class (the settings' P1_NoMoto and
  // P2_NoMoto)
  int m_p1Bike;
  int m_p2Bike;
  // 0x16C0: the two players' seats' bikes (Race::SetupSeatBikes):
  // the settings' ChampTeam first, a championship's race's
  // player's bike
  int m_seatBikes[2];
  int m_retries;   // 0x16C8: the race's retries (QA_ELIMINATED's RETRY off from
                   // 3)
  int m_demoIndex; // the next demo (0-2)
  int m_demoTime;  // the demo's length (ms of the race's clock; the
                   // entries stop past it)
  int m_demo;      // 2 while a demo runs (Race::StartDemo), else 0
  int m_entryOrder[5]; // 0x16D8: the AI's entries then the players', -1 after
  int m_places[5];     // 0x16EC: the entries by place (CModuleMr3::RaceOver)
  int m_ranks[GAME_SEAT_COUNT];  // 0x1700: the seats ranked, the first first
  int m_points[GAME_SEAT_COUNT]; // 0x1714: by seat
  int m_wins[2];                 // 0x1728: a two-player race's wins, by entry
  int m_bonus;                   // the bonus race played (m_flagIndex), -1 none
  int m_showRecords; // 0x1734: the track's records shown while the next
                     // race loads (CModuleMr3::RaceNext sets it, a race
                     // from the menu clears it: Track::DrawRecords)
  int m_menuFresh;   // the menu module started fresh (CModuleMenu::Start),
                     // read and cleared as it comes back from a race
  int m_cheats;      // 0x173C: a bit per cheat or debug switch (1 << CHEAT_*),
                     // toggled by the START page's keys
  // 0x1740: debug bits (CModuleMr3::DrawCheatBits shows bits 0-3 with
  // CHEAT_DEBUG_BITS)
  union {
    int m_debugBits;
    struct {
      u32 m_blink
          : 1; // bit 0: blinks while the bits are shown (every 32 frames)
      u32 m_replayDesync : 1; // bit 1: the replay lost its sync (set by the
                              // bikes' code, cleared with ReplayInput::Clear)
    } m_debugBit;
  };

  // The state (chunks 71-72)
  // The player's setup saved for the current track and bike (m_p1Bike + m_bike
  // * 8 of its block), or 0 (when racing, or past the 11th track)
  MotorSetup *CurrentSetup();
  int Nop();
  void Reset();
  // A race done: its result applied by the mode
  int RaceDone();
  // A championship's stage chosen, if it's open
  int ChampChoose(int champ, int stage);
  int ChampRaceDone();
  int SeriesStart();
  int SeriesNext();
  void ClearPoints();
  // The two-player wins cleared (m_wins), and the places' first set to -1 (its
  // loop of five stores the same word: m_places[0] only)
  void ClearWins();
  void ClearPlaces();
  void ClearRanks();
  void Rank();
  inline int InChampionship(); // m_mode is MODE_CHAMPIONSHIP (modulemr3.cpp)
  int RankOf(int seat);
  // Rank's sort's comparison (qsort's), ignoring the low 4 bits
  static int CompareRanks(const void *left, const void *right);
  // m_raceFlags cleared (RaceDone; loading.cpp's, chunk_72). Static: it's
  // given the field's address
  static void ClearRaceFlags(u32 *flags);
  void SetFlagPtrs();
  // The stage's number (the championship's times 3 and the stage) at its last
  // race, or -1
  int FinalStage();
};

extern GameState gGameState;

// A track's entry in the data file's track list (0x1C bytes)
typedef struct TrackInfo {
  u8 m_unused00[0x14]; // nothing reads them
  int m_laps;          // copied to gGameState.m_laps for the race
  int m_class; // 1 to 3: a class chunks 27, 69 and 71 look a three-entry table
               // up by
} TrackInfo;

// The game's data file (Data\DB_D_n.sdf, the language's): its name made once,
// and its 11 roots loaded into their globals (the teams, the championships,
// the track list, the default records ...; database.cpp)
struct Database {
  static char *FileName(void);
  static int Load(void);

  static char *s_fileName;        // made by its first FileName
  static char s_fileNameFormat[]; // "Data\\DB_X_X.sdf"
};

// The data file's track list (Database::Load's tenth table; racecamera.cpp
// defines the pointer)
#define TRACK_LIST_COUNT 0x12 // the expected data file's tracks

struct TrackList {
  int m_count; // TRACK_LIST_COUNT when the file is the expected one
  TrackInfo *m_tracks;

private:
  friend struct Database;
  friend struct Singleton<TrackList>;
  // The data file's (bound by Database::Load)
  static TrackList *s_instance;
};

// What the boot executable (sces's Startup) leaves at 0x80010000 for the game:
// a magic, then the language chosen on its menu (the archive's state follows,
// at 0x80010008)
#define BOOT_INFO_MAGIC 0x12345670 // BootInfo::m_magic
struct BootInfo {
  int m_magic; // BOOT_INFO_MAGIC once the boot executable has run
  union {
    int m_language;
    u8 m_languageB; // its low byte (chunk_70b reads it so)
  };

private:
  friend struct Singleton<BootInfo>;
  // At 0x80010000, where the boot executable leaves it
  static BootInfo *s_instance;
};
// [0]: the language when the boot executable hasn't run (database.cpp's; the
// other words nothing reads)
extern int gDefaultLanguage[8];

// The records of all the tracks, as the default ones are copied over
// GameState::m_records whole (chunk_27)
struct GameRecords {
  TrackRecords m_byTrack[18];
};
// The default records (the data file's, Database::Load: chunk_70b)
extern GameRecords *gDefaultRecords;

// A value by a track's class (TrackInfo::m_class - 1), copied whole where it's
// read (chunks 36c, 69)
struct TrackClassTable {
  int m_byClass[3];
};
// &gGameState, declared void *: chunks 69-70 memcpy a save over the state
// through it, which GCC expands inline when the pointer is typed (aligned)
extern void *gGameStatePtr;

// The settings and the seats (chunk_71)

// Mode 4: a series of set races, the data file's root 3 (gSeriesTable: a count,
// then each race's bike, track and settings; chunk_29 sets the race up from its
// entry). Started at its first entry (or the one gSeriesStartEntry asks for),
// and on to the next after a race with m_raceFinished set (as a championship
// moves on with it); past the last, every track open. "Series" is a plain name:
// the game's own for the mode isn't known. A race of the series (24 bytes): its
// bike, track, m_aiCount, m_p1Bike and m_seatBikes, its laps and, by
// m_difficulty, m_aiSkill
typedef struct SeriesRace {
  int m_bike;
  int m_track;
  int m_aiCount;    // the AI's bikes (gGameState.m_aiCount)
  int m_p1Bike;     // the player's bike in its class (gGameState.m_p1Bike, the
                    // seat's)
  int m_laps;       // 0x10
  int m_aiSkill[3]; // the AI's skill added, by gGameState.m_difficulty
                    // (gGameState.m_aiSkill)
} SeriesRace;
typedef struct SeriesTable {
  int m_count;
  SeriesRace *m_races;
} SeriesTable;

#endif
