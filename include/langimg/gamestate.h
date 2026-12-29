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
// Many of its fields have symbols of their own, as the game's other chunks
// read them: gGameBike, gGameTrack, gGameMode, gGameSettings, gGameSound,
// gGameCheats and the ones read as ints (gGameFlagIndex, gGameSetups,
// gGameTrackSetups, gGameRaceFlags, gGamePoints and D_ ones), declared below;
// gSpeedUnits (strutil.h); and, declared by their users (as arrays or their own
// views, for their code), gGameChamps, gGameCurChamp, gGameRecords, gGameSeats,
// gGameFlagPtrs and some D_ ones. The fields whose meaning isn't clear keep
// their D_ symbols. GameState, Record and RecordTable are placeholder names
// (their functions methods); the rest plain names.

#include "common.h"
#include "langimg/motor.h"

// A record (12 bytes): a value (a time; -1 for none), the initials it was
// made with (three characters) and two more numbers
struct Record {
  int m_value;
  char m_name[4];
  short m_racer; // the racer who made it (its index in the race); -1 after the
                 // race
  short m_grid;  // its entry's m_grid (RecordTable::Insert's d), -1 none

  // The records (chunk_71)
  Record *Init();
  void Clear();
  void ClearRacer();
};

// A table of the five best records, in its order, and one more set on its
// own (0x4C bytes)
struct RecordTable {
  int m_lowFirst; // 1: the lower values first (times); 0: the higher
  Record m_best[5];
  Record m_one;

  RecordTable *Init();
  void ClearBest();
  void ClearOne();
  void Clear();
  void ClearRacers();
  // A value put in the five best in its order, the records after it moved
  // down one; 0 if it doesn't go in
  int Insert(u32 value, char *name, int a, int b);
  // The one record set, if it's empty or the value goes the table's way
  int SetOne(u32 value, char *name, int a, int b);
};

#ifdef __cplusplus
extern "C" {
#endif

// A track's two tables (0x98 bytes)
typedef struct TrackRecords {
  RecordTable m_a, m_b;
} TrackRecords;

// A stage of a championship, from the data file (24 bytes)
typedef struct ChampStage {
  int *m_settings[3]; // by gGameDifficulty, then race: gGameAiSkill's
  int *m_tracks;      // 0x0C: by race
  int m_races;        // how many races
  int m_bike;         // 0x14: the bike it's raced on
} ChampStage;

// A championship, from the data file: its stages
typedef struct Championship {
  ChampStage *m_stages;
} Championship;

// A championship's progress (20 bytes)
struct ChampProgress {
  int m_stage;    // the stage being run (0 to 2)
  int m_race;     // the race of the stage being run
  int m_place[3]; // each stage's best place: 1 to 3 on the podium, 0 open, -1
                  // closed

  // Set up (cleared; GameSettingsInit, a plain function, calls it on each of
  // the three), cleared, and whether it's at its last stage
  ChampProgress *Init();
  void Clear();
  int AtLastStage();
};

// The sound's settings: a mode, then six volumes in percent
typedef struct SoundSettings {
  int m_mode;
  int m_volume[6];
} SoundSettings;

// The settings and the progress the menus edit (0x154 bytes, at the state's 4;
// GameSettingsDefaults has their defaults). They are the menu scenes' shared
// script variables, in this order (Scene::SetState copies them after the 2 + 20
// local ones: every Menu_N.Sdf lists the same 107 variables, the last 85
// these), so the fields take the variables' names: Language, Difficulty,
// NbPlayers, GameMode and GameMode2, ...
typedef struct GameSettings {
  int m_language;    // Language
  int m_difficulty;  // Difficulty (RaceSettingsFromMenu: gGameDifficulty)
  int m_twoPlayers;  // NbPlayers: 0 one player, 1 two (gGameTwoPlayers); the
                     // MOTOS pages pick m_curTrack and m_category by it
  int m_gameMode[2]; // GameMode, GameMode2: the mode by m_twoPlayers
                     // (gGameMode)
  // 0x14: CurTrack, CurTrack2 (by m_twoPlayers), DragsterTrack, TrialTrack,
  // TrafficTrack
  int m_curTrack[5];
  int m_category[2][2]; // 0x28: CategorySpeed, CategoryDirt; for two players,
                        // CategorySpeed2, CategoryDirt2
  int m_champTeam;      // 0x38: ChampTeam
  // 0x3C: ChSpeedSeason, ChCrossSeason, ChWorldTourSeason (each with its
  // Track and Val1-Val3)
  ChampProgress m_champ[3];
  int m_curChamp;   // 0x78: ChampType, the championship being run
  int m_thirdChamp; // 0x7C: ChWorldTourValid, set when the first two have all
                    // their stages placed
  // 0x80: ValidStdFrance, ValidSuzuka, ..., ValidIleMan3: a flag per track, set
  // by a championship's race on it
  int m_tracks[11];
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
  int m_speedUnits; // 0x10C: SpeedUnit: 0 mph, 1 km/h (gSpeedUnits;
                    // SpeedInUnits, chunk_09)
  int m_byTrack;    // 0x110: CustomExpert: GameState::CurrentSetup picks from
                    // m_trackSetups, not by the laps
  int m_padLayouts[4]; // 0x114: Pad1, Pad2, DualShock1, DualShock2: each
                       // player's buttons' layout (chunk_68b's 8), [2 + i] for
                       // an analog pad
  int m_padVibration[2]; // 0x124: Vib1, Vib2: each player's vibration (0 off)
  // 0x12C: nBPStart, nBPModes, nBPOptions, nBPChamp, nBPPits, nBPTimeAttack,
  // nBPTrack1, nBPTrack2: the button each of those pages has selected
  int m_pageButton[8];
  int m_flagIndex;   // 0x14C: HandlingMsg: the flag set by a championship's
                     // race (m_flagPtrs' index), or -1
  int m_restartMenu; // 0x150: ReStartMenu: 2 or 5 once a championship's race
                     // is done

  void Defaults(); // the settings' defaults
} GameSettings;

// A seat of the race (8 bytes)
typedef struct Seat {
  u8 m_colour;
  s8 m_bike;  // the bike
  s8 m_rank;  // ranked by GameState::Rank
  u8 m_03;    // no use as a field (only its place in the struct)
  int m_kind; // 1 a player, 2 the AI's (gGameAiCount of them), 3 the second
              // bike of modes 5, 6 and 9, 0 none (RacePostModules)

  void Clear(); // no bike, kind or rank
} Seat;

#ifdef __cplusplus
}
#endif

// The game's state (0x1744 bytes)
struct GameState {
  int m_00; // 0x18 once reset
  GameSettings m_settings;
  // 0x158 (gGameStateBits as a word): bit 4 the two players' progress gauge
  // drawn (set each frame by the race), bits 0-2 tested by the race's HUD
  union {
    u32 m_bits;
    struct {
      u32 m_b0 : 1;
      u32 m_b1 : 1;
      u32 m_b2 : 1;
      u32 m_b3 : 1;
      u32 m_b4 : 1;
      u32 m_b5 : 26;
      u32 m_b31 : 1;
    } m_bit;
  };
  MotorSetup m_setups[48]; // 0x15C: the player's bike setups: three blocks of
                           // 16, picked by the track's laps
  MotorSetup m_trackSetups[11]
                          [16]; // 0x36C: or 16 by track (m_settings.m_byTrack)
  TrackRecords m_records[18];   // 0xAFC: by track
  int m_15AC;                   // cleared by GameState::Reset, never read
  Seat m_seats[5];              // 0x15B0
  // 0x15D8: the record table races of flags 0x103 use (D_800D5E70; cleared as
  // each race module starts: what those races are isn't settled)
  RecordTable m_15D8;
  u8 m_1624[4];
  u32 m_raceFlags; // 0x1628: after a race, 1 on the podium, 2 not, 4 the last
                   // done, 8 the championship's last stage
  int m_raceFinished;  // 0x162C: a player's entry arrived (not all out:
                       // CModuleMr3::RaceOver); the championship goes on by it
  int *m_flagPtrs[11]; // 0x1630: GameState::SetFlagPtrs' pointers to the
                       // settings' flags
  // 0x165C: the race module's variables (gRaceVar*, CModuleMr3::SetVar's)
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
  int m_difficulty;  // 0x1698: the settings' (gGameDifficulty), for the race
  int m_bike;        // 0x169C: the player's bike (gGameBike)
  int m_track;       // 0x16A0: the current track
  int m_twoPlayers;  // 0x16A4
  int m_mode;        // 0x16A8: 8 a championship
  int m_laps;        // 0x16AC: the race's laps (the track's, a series race's)
  int m_aiCount;     // 0x16B0: the AI's seats (a series race's)
  int m_aiSkill;     // 0x16B4: added to the AI's skill (Track::m_aiSkill,
                     // MotoAi::Setup), by the series race or bonus
  // 0x16B8: the players' bikes in their class (the settings' P1_NoMoto and
  // P2_NoMoto; gGameP1Bike, gGameP2Bike)
  int m_p1Bike;
  int m_p2Bike;
  // 0x16C0: the two players' seats' bikes (Race::SetupSeatBikes;
  // gGameSeatBikes): the settings' ChampTeam first, a championship's race's
  // player's bike
  int m_seatBikes[2];
  int m_retries;       // 0x16C8: gGameRetries
  int m_demoIndex;     // gGameDemoIndex
  int m_demoTime;      // gGameDemoTime
  int m_demo;          // gGameDemo
  int m_entryOrder[5]; // 0x16D8: gGameEntryOrder
  int m_places[5];     // 0x16EC: gGamePlaces
  int m_ranks[5];      // 0x1700: the seats ranked, the first first
  int m_points[5];     // 0x1714: by seat
  int m_wins[2];       // 0x1728: gGameWins
  int m_bonus;         // gGameBonus
  int m_showRecords;   // 0x1734: gGameShowRecords
  int m_menuFresh;     // gGameMenuFresh
  int m_cheats; // 0x173C: a bit per cheat or debug switch, toggled by the START
                // page's keys
  // 0x1740: debug bits (Mr3DrawCheatBits shows bits 0-3 with cheat 0x400: bit
  // 0 blinks, bit 1 set by the bikes' code, cleared by the scene's sounds);
  // what they stand for isn't shown
  union {
    int m_debugBits;
    struct {
      u32 m_b0 : 1;
      u32 m_b1 : 1;
    } m_debugBit;
  };

  // The state (chunks 71-72)
  // The player's setup saved for the current track and bike (m_16B8 + m_bike *
  // 8 of its block), or 0 (when racing, or past the 11th track)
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
  int RankOf(int seat);
  void SetFlagPtrs();
  // The stage's number (the championship's times 3 and the stage) at its last
  // race, or -1
  int FinalStage();
};

#ifdef __cplusplus
extern "C" {
#endif

extern GameState gGameState;
// m_seats[4], the last seat: chunks 31 and 36c walk the seats from it,
// (&gGameLastSeat)[i - 4]
extern Seat gGameLastSeat;
// Fields read by their own symbols
extern int gGameBike;   // m_bike: the player's bike
extern int gGameTrack;  // m_track
extern int gGameMode;   // m_mode
extern int gGameCheats; // m_cheats
// gGameState declared small (an int), so its address is one la (chunks 27, 28,
// 29, 34, 37, 38, 69, 71, 72: as the 0x1744-byte struct, their code differs)
extern int gGameStateSmall asm("gGameState");
// m_settings and its m_sound declared small (ints): their address one la
extern int gGameSettingsSmall asm("gGameSettings");
extern int gGameSoundSmall asm("gGameSound");
// Fields read by their own symbols, second names into gGameState, by the -G8
// files (raceplaces, racebikes, racesetup, racepanel, gamemenu, modulemenu,
// menupages): there gGameState isn't small data and the field's own symbol is
// the original's code; the files built at -G5956 read the fields (Makefile,
// docs/decomp.md "Small data"). As ints, or arrays where every reader reads
// one; the D_ ones' meaning isn't clear; by their offset in gGameState. The
// settings' (gSettings*) take the menus' variables' names (GameSettings).
// Readers that read one as something else declare that view under another name,
// the symbol as its asm name
extern int gSettingsGameMode;    // m_10
extern int gGameCurChamp;        // m_7C
extern int gSettingsP1Bike;      // m_D4
extern int gSettingsP2Bike;      // m_D8
extern int gSettingsP1Gear;      // m_DC
extern int gSettingsSplitMode;   // m_10C
extern int gGameFlagIndex;       // m_150 (m_settings.m_14C)
extern int gSettingsRestartMenu; // m_154 (m_settings.m_150)
extern int
    gGameSetups; // m_15C: the player's setups (48), declared small (one la)
extern int
    gGameTrackSetups; // m_36C: the setups by track (11 by 16), declared small
extern int gGameRecords; // m_AFC: the records, declared small
// m_B48: m_records[0].m_b, the tracks' second tables, read through m_a as
// ((TrackRecords *)&gGameRecordsB)[track].m_a (races not of mode 4)
extern int gGameRecordsB;
extern int D_800D5E70;        // m_15D8 (its role in the menus isn't settled)
extern int gGameRaceFlags;    // m_1628
extern int gGameRaceFinished; // m_162C: m_raceFinished (a replayed demo sets
                              // it too)
// 0x165C-0x1693: the race module's script variables, each named after the
// variable CModuleMr3::SetVar sets it as ("UpdateTop5", "EndOfRaceStatus",
// ...); the menus read them back after the race
extern int gRaceVarEndOfRaceStatus;     // m_1660
extern int gRaceVarIsReplay;            // m_1664
extern int gRaceVarGameMode;            // m_1668
extern int gRaceVarFinalPosition;       // m_166C
extern int gRaceVarPointsRanking;       // m_1670
extern int gRaceVarBonus;               // m_1674
extern int gRaceVarBonusTrack;          // m_1678
extern int gRaceVarPlayingBonus;        // m_167C
extern int gRaceVarChampSeason;         // m_1680
extern int gRaceVarSeasonFinished;      // m_1684
extern int gRaceVarChampFinished;       // m_1688
extern int gRaceVarQuickArcadeFinished; // m_168C
extern int gRaceVarNbPlayers;           // m_1690
extern int gGameSeriesEntry;            // m_seriesEntry
extern int gGameDifficulty;             // m_1698
extern int gGameTwoPlayers;             // m_twoPlayers
extern int gGameLaps; // m_16AC: the race's laps (the track's, a series race's)
extern int gGameAiSkill;   // m_16B4: added to the AI's skill (Track::m_aiSkill,
                           // MotoAi::Setup), by the series race or bonus
extern int gGameP1Bike;    // m_16B8
extern int gGameP2Bike;    // m_16BC
extern int gGameRetries;   // m_16C8: the race's retries (QA_ELIMINATED's
                           // RETRY off from 3)
extern int gGameDemoIndex; // m_16CC: the next demo (0-2)
extern int gGameDemoTime;  // m_16D0: the demo's length (ms of the race's
                           // clock; the entries stop past it)
extern int gGameDemo;      // m_16D4: 2 while a demo runs (DemoStart), else 0
// m_16D8: the entries in order, the AI's then the players', -1 after
// (CModuleMr3::StoreEntryOrder; the results and the next race read it),
// declared small
extern int gGameEntryOrder;
extern int gGamePoints; // m_1714: m_points, a table of 5
// m_1728: a two-player race's wins, by entry (CModuleMr3::EntryFinished; the
// EndTwoPlayers page's Score1 and Score2)
extern int gGameWins;
extern int gGameWins2; // m_172C: the second's
extern int gGameBonus; // m_1730: the bonus race played (gGameFlagIndex), -1
                       // none
// m_1734: the track's records shown while the next race loads
// (CModuleMr3::RaceNext sets it, a race from the menu clears it:
// TrackRecordsDraw)
extern int gGameShowRecords;
// m_1738: the menu module started fresh (CModuleMenu::Start), read and cleared
// as it comes back from a race (CModuleMenu::CheckRaceReturn)
extern int gGameMenuFresh;
// m_1740: debug bits (Mr3DrawCheatBits shows bits 0-3 with cheat 0x400: bit 0
// blinks, bit 1 set by the bikes' code, cleared by the scene's sounds); what
// they stand for isn't shown
extern int D_800D5FD8;
extern Championship
    *gChampionships[]; // the data file's (a pointer), read as an array

// A track's entry in the data file's track list (0x1C bytes)
typedef struct TrackInfo {
  u8 m_00[0x14];
  int m_laps;  // copied to gGameLaps for the race
  int m_class; // 1 to 3: a class chunks 27, 69 and 71 look a three-entry table
               // up by
} TrackInfo;

// The data file's track list (DbLoad's tenth table; chunk_30 defines the
// pointer)
typedef struct TrackList {
  int m_count; // 0x12 when the file is the expected one
  TrackInfo *m_tracks;
} TrackList;

extern TrackList *gTrackList;

// What the boot executable (sces's Startup) leaves at 0x80010000 for the game:
// a magic, then the language chosen on its menu (the archive's state follows,
// at 0x80010008)
struct BootInfo {
  int m_magic; // 0x12345670 once the boot executable has run
  union {
    int m_language;
    u8 m_languageB; // its low byte (chunk_70b reads it so)
  };
};
extern BootInfo *gBootInfo; // 0x80010000 (chunk_71b's data)

// The records of all the tracks, as the default ones are copied over
// GameState::m_records whole (chunk_27)
struct GameRecords {
  TrackRecords m_byTrack[18];
};
// The default records (the data file's, DbLoad: chunk_70b)
extern GameRecords *gDefaultRecords;

// A value by a track's class (TrackInfo::m_18 - 1), copied whole where it's
// read (chunks 36c, 69)
struct TrackClassTable {
  int m_byClass[3];
};
// &gGameState, declared void *: chunks 69-70 memcpy a save over the state
// through it, which GCC expands inline when the pointer is typed (aligned)
extern void *gGameStatePtr;

// A record's initials set from s, if it's one to three characters (chunk_70b)
int RecordNameSet(char *d, char *s);

// The settings and the seats (chunk_71)
// The seats' and the settings' constructors, plain functions: GameStateInit,
// the state's users counter, builds them in place (gGameState is one object
// whose constructor GCC would otherwise run itself)
Seat *SeatInit(Seat *s);
void SoundSettingsApply(SoundSettings *s);
GameSettings *GameSettingsInit(GameSettings *s);

// Mode 4: a series of set races, the data file's root 3 (gSeriesTable: a count,
// then each race's bike, track and settings; chunk_29 sets the race up from its
// entry). Started at its first entry (or the one gSeriesStartEntry asks for),
// and on to the next after a race with m_162C set (as a championship moves on
// with it); past the last, every track open. "Series" is a plain name: the
// game's own for the mode isn't known.
// A race of the series (24 bytes): its bike, track, m_16B0, m_16B8 and m_16C0,
// its laps (m_16AC) and, by m_1698, m_16B4
typedef struct SeriesRace {
  int m_bike;
  int m_track;
  int m_aiCount;    // the AI's bikes (gGameAiCount)
  int m_p1Bike;     // the player's bike in its class (gGameP1Bike, the seat's)
  int m_laps;       // 0x10
  int m_aiSkill[3]; // the AI's skill added, by gGameDifficulty (gGameAiSkill)
} SeriesRace;
typedef struct SeriesTable {
  int m_count;
  SeriesRace *m_races;
} SeriesTable;
int RankCompare(int *a, int *b);
Championship *ChampionshipGet(int i);
Championship *ChampionshipCurrent(void);
ChampProgress *ChampProgressGet(int i);
ChampProgress *ChampProgressCurrent(void);
int ChampAtLastRace(Championship *c, ChampProgress *p);
int ChampCurrentAtLastRace(void);
// The state set up, by its first user
void GameStateInit(void);
// chunk_72's: m_raceFlags cleared (GameState::RaceDone)
void RaceFlagsClear(u32 *p);

#ifdef __cplusplus
}
#endif

#endif
