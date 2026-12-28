#ifndef LANGIMG_RACEPANEL_H
#define LANGIMG_RACEPANEL_H

// chunk_56's race panel: the texts the race's HUD shows (its strings are in
// the level's SDF, whose variable gRacePanel points at them), one row for
// each player: its lap, place, lap times, speed and an icon, and the race's
// lap time, best lap, racers and laps. A colour is a code 1 and its three
// bytes before the text, 2 a sprite. Chunks 32, 34, 36c and 37 fill it as
// the race goes. Plain names: no class is known.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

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
  short m_mark;       // 0xDA: the mode's marker (a 3-byte string)
  u8 m_DC[0xC];
  char m_laps[16];  // 0xE8: "/" and the laps' count, then " laps" or " lap"
  int m_units[2];   // 0xF8: each row's speed units
  void *m_icons[2]; // 0x100: each row's icon
  u8 m_108[8];
};

extern RacePanel *gRacePanel; // the level's (an SDF variable)

void RacePanelClear(RacePanel *p);
void RacePanelSetup(RacePanel *p,
                    CModuleMr3 *m); // its texts, the racers and laps
void RacePanelSetRacers(RacePanel *p, CModuleMr3 *m);
void RacePanelSetBest(RacePanel *p, CModuleMr3 *m);
int RacePanelSetTopSpeed(RacePanel *p,
                         RaceEntry *e); // 1 if past the track's limit
// Row row's three lap times around the k-th (the k-th highlighted), of the
// entry f
void RacePanelSetLapTimes(RacePanel *p, int row, Race *r, int k, int f);
void RacePanelSetPlace(RacePanel *p, int row, Race *r, int flag, int col);
void RacePanelSetSpeed(RacePanel *p, int row, RaceEntry *e, int mode);
void RacePanelSetIcon(RacePanel *p, int row, RaceEntry *e, CModuleMr3 *m,
                      int f);
void RacePanelSetLap(RacePanel *p, int row, int v, int max);
void RacePanelSetLapTime(RacePanel *p, Race *r); // coloured by how fast
void RacePanelUpdateRow(RacePanel *p, int row,
                        CModuleMr3 *m); // for the rider shown
void RacePanelSetUnits(int i); // gSpeedUnits, and each row's units' text
// The race HUD's four fonts (gRaceFont0 to gRaceFont3) from gVrmTable
void RaceFontsInit(void);

#ifdef __cplusplus
}
#endif

#endif
