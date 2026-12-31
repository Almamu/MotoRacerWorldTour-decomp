#ifndef LANGIMG_RACEPANEL_H
#define LANGIMG_RACEPANEL_H

// chunk_56's race panel: the texts the race's HUD shows (its strings are in
// the level's SDF, whose variable Singleton<RacePanel>::Get() points at), one
// row for each player: its lap, place, lap times, speed and an icon, and the
// race's lap time, best lap, racers and laps. A colour is a code 1 and its
// three bytes before the text, 2 a sprite. Chunks 32, 34, 36c and 37 fill it as
// the race goes. RacePanel is a placeholder name.

#include "common.h"
#include "langimg/singleton.h"

struct Font;
struct RaceEntry;
struct Race;
struct CModuleMr3;

// A text of 16 bytes, and its first byte signed (chunk_32 tests it so: through
// a cast the address is added the other way)
struct RacePanelText {
  union {
    char m_s[16];
    s8 m_first;
  };
};

// The panel's strings (0x110 bytes)
#define RACE_PANEL_ROWS 2 // a row each player

struct RacePanel {
  char m_times[3][2][16]; // 0x00: each row's three lap times (a colour, then
                          // the time at 4)
  char m_place[2][16];    // 0x60: each row's place (a digit, or '-')
  char m_lap[2][8];       // 0x80: each row's lap
  char m_speed[2][4];     // 0x90: each row's speed
  RacePanelText m_topSpeed[2]; // 0x98: each row's speed past the track's limit
  char m_lapTime[16]; // 0xB8: the lap's time (a sprite, a colour, then the time
                      // at 7)
  char m_best[16];    // 0xC8: the best lap's time
  char m_racers[2];   // 0xD8: "/" and the racers' count
  char m_mark[3];     // 0xDA: the mode's marker
  u8 m_padDD[0xB];
  char m_laps[16];   // 0xE8: "/" and the laps' count, then " laps" or " lap"
  int m_units[2];    // 0xF8: each row's speed units
  void *m_icons[2];  // 0x100: each row's icon
  u8 m_unused108[8]; // only cleared (RacePanel::Clear)

  void Clear();
  void Setup(CModuleMr3 *module); // its texts, the racers and laps
  void SetRacers(CModuleMr3 *module);
  void SetBest(CModuleMr3 *module);
  int SetTopSpeed(RaceEntry *entry); // 1 if past the track's limit
  // Row row's three lap times around the lap-th (it highlighted), of the
  // entry
  void SetLapTimes(int row, Race *run, int lap, int entry);
  void SetPlace(int row, Race *race, int progress, int entry);
  void SetSpeed(int row, RaceEntry *entry, int kind);
  void SetIcon(int row, RaceEntry *entry, CModuleMr3 *module, int lap);
  void SetLap(int row, int lap, int max);
  void SetLapTime(Race *run);                  // coloured by how fast
  void UpdateRow(int row, CModuleMr3 *module); // for the rider shown

  // The speed's units set (gGameState's), and the level's panel's rows' units'
  // text
  static void SetUnits(int units);
  // The race HUD's four fonts (gRaceFont0) from Vrm::s_table
  static void InitFonts();

private:
  friend struct RaceSlots;
  friend struct Singleton<RacePanel>;
  // The level's (an SDF variable, bound by RaceSlots::Load)
  static RacePanel *s_instance;
};

// The SDF's units table (root 20): a title and each units' text
struct HudUnits {
  int m_unused00; // a word the PC tool left (no pointer: each track's file
                  // has another value); nothing reads it
  char *m_title;  // "Best speed"; nothing reads it
  int m_units[2]; // 0x08: by gGameState.m_settings.m_speedUnits

private:
  friend struct RaceSlots;
  friend struct Singleton<HudUnits>;
  // The level's (an SDF variable, bound by RaceSlots::Load)
  static HudUnits *s_instance;
};

// The HUD texts' colours, by a timing's colour index (racepanel.cpp's data)
extern int gHudColours[23];
// The racers' colours (racepanel.cpp's data; the progress gauge and the map's
// markers draw them)
extern u32 gRacerColours[4];
// The race HUD's four fonts, from Vrm::s_table (RacePanel::InitFonts;
// racehud.cpp's)
extern Font *gRaceFont0[4];

#endif
