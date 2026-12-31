#include "langimg/racepanel.h"
#include "common.h"
#include "langimg/dashboard.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/mesh.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/racehud.h"
#include "langimg/screen.h"
#include "langimg/shadow.h"
#include "langimg/strutil.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include <inline_c.h>
#include <libgte.h>
#include <memory.h>

/* The race panel (RacePanel): its fonts, units, rows and times, the progress
 * gauge's place and the HUD's layouts' lookups, after the shadows' file
 * (shadow.cpp) (docs/source_files.md,
 * docs/matching/issue-57-langimg-chunk56.md). */

/* The start of the file's .data (0x800C89F4), before its strings: the race
 * panel's words (this file reads the first two with $gp), chunk_57's
 * colours, two words chunk_36 reads and chunk_58's dashboard: 56/57/58
 * interleave (chunk_57's data is at 0x800C8B44 too, chunk_58's at
 * 0x800C8B58), one file? */
RacePanel *RacePanel::s_instance = 0;
HudUnits *HudUnits::s_instance = 0;
RaceGap *RaceGap::s_instance = 0;
TrickMsg *TrickMsg::s_instance = 0;
int gHudColours[23] = {
    RGB(0xFF, 0, 0),       RGB(0, 0xFF, 0),       RGB(0, 0, 0xFF),
    RGB(0, 0xFF, 0xFF),    RGB(0xFF, 0, 0xFF),    RGB(0xFF, 0xFF, 0),
    RGB(0x80, 0, 0),       RGB(0, 0x80, 0),       RGB(0, 0, 0x80),
    RGB(0, 0x80, 0x80),    RGB(0x80, 0, 0x80),    RGB(0x80, 0x80, 0),
    RGB(0xC0, 0, 0),       RGB(0, 0xC0, 0),       RGB(0, 0, 0xC0),
    RGB(0, 0xC0, 0xC0),    RGB(0xC0, 0, 0xC0),    RGB(0xC0, 0xC0, 0),
    RGB(0xFF, 0xFF, 0xFF), RGB(0xC0, 0xC0, 0xC0), RGB(0x80, 0x80, 0x80),
    RGB(0x50, 0x50, 0x50), RGB(0, 0, 0),
};
u32 gRacerColours[4] = {RGB(0x80, 0x80, 0x80), RGB(0xFF, 0xFF, 0),
                        RGB(0x80, 0x80, 0), RGB(0, 0xC0, 0xC0)};
int gSignImages[1] = {-1};
int gWrongWaySigns[2] = {22, 23};
DashboardDef gDashboardDef = {
    0x0001000C,
    9,
    0x0A4F,
    0,
    0x000F,
    4,
    2,
    8,
    0x14,
    0x30,
    0,
    0,
    {0, 0x00FFFFFF, 0x00A0A0A0, 0x000000FF, 0x000000A0},
};

// The file's own helpers, not layouts (only this file uses them): a colour
// stored where it isn't aligned, and four characters copied as a word
struct PackedWord {
  int word;
} __attribute__((packed));
struct Str4 {
  char chars[4];
};

void RacePanel::InitFonts() {
  gRaceFont0[0] = (Font *)Vrm::s_table[19];
  gRaceFont0[1] = (Font *)Vrm::s_table[18];
  gRaceFont0[2] = (Font *)Vrm::s_table[17];
  gRaceFont0[3] = (Font *)Vrm::s_table[20];
}

void RacePanel::SetUnits(int units) {
  gGameState.m_settings.m_speedUnits = units;
  Singleton<RacePanel>::Get()->m_units[0] =
      Singleton<HudUnits>::Get()->m_units[units];
  Singleton<RacePanel>::Get()->m_units[1] =
      Singleton<HudUnits>::Get()->m_units[units];
}

// A rectangle's four values set, as setRECT does
static inline void SetRect(short *rect, int x, int y, int width, int height) {
  rect[0] = x;
  rect[1] = y;
  rect[2] = width;
  rect[3] = height;
}

/* The progress gauge's ends (gProgressGauge: x0, x1, y0, y1) from the screens'
 * layout, when its flag is set. */
// The second's width and the third's x read into locals first give the loads'
// order.
void Display::PlaceProgressGauge(CModuleMr3 *module) {
  short *gauge;
  int edge;
  Screen *screen;
  Screen *view;

  if (gGameState.m_bit.m_bothGauges) {
    gauge = gProgressGauge;
    if (!(module->m_race->m_mode & Race::MODES_TWO_PLAYERS)) {
      screen = m_screens.Get(module->m_panelScreen[0]);
      {
        // A workaround: the bottom, the right and the height pinned to the
        // original's registers (as pseudos the height is tied to the bottom's
        // load and the right takes $a0), and the left's load kept first by a
        // barrier (a pinned value gets no boost from sched1, so the left, a
        // pseudo, sank under the other two). The stores written out: SetRect
        // copies its parameters into pseudos.
        int left = screen->m_left;

        DELAY_SLOT_BARRIER();
        register int bottom asm("$2") = screen->m_bottom;
        register int right asm("$5") = screen->m_right;
        register int lastRow asm("$4") = bottom - 1;

        gauge[0] = left;
        gauge[1] = right;
        gauge[2] = lastRow;
        gauge[3] = lastRow;
      }
    } else {
      screen = m_screens.Get(module->m_hudScreen[0]);
      view = m_screens.Get(module->m_viewScreen[0]);
      if (gGameState.m_settings.m_splitMode == 1) {
        int top = screen->m_top;

        edge = view->x + view->w;
        SetRect(gauge, edge, edge, top, view->m_bottom);
      } else {
        int x = view->m_left;

        edge = view->y + view->h;
        SetRect(gauge, x, view->m_right, edge, edge);
      }
    }
  }
}

/* The layouts' index: by the race mode x's bit (its size in bits, by the GTE's
 * leading zeros), the race's kind b (of 9) and the player c (of 2). */
int HudLayoutList::Index(int mode, int kind, int player) {
  int leadingZeros;

  GTE_LZC(leadingZeros, mode);
  return (kind + (32 - leadingZeros) * HUD_LAYOUT_KINDS) * HUD_LAYOUT_PLAYERS +
         player;
}

HudLayout *HudLayoutList::Find(int mode, int kind, int player) {
  return m_layouts[Index(mode, kind, player)];
}

/* The panel's strings emptied. */
void RacePanel::Clear() {
  int i;

  // the times indexed [i][0..2] as if a row's three: [i][2] is [i + 1][0],
  // so the last time of row 1 is never emptied (the original's stores)
  for (i = 0; i < RACE_PANEL_ROWS; i++) {
    m_times[i][0][0] = 0;
    m_times[i][1][0] = 0;
    m_times[i][2][0] = 0;
    m_place[i][0] = 0;
    m_lap[i][0] = 0;
    m_topSpeed[i].m_s[0] = 0;
    m_speed[i][0] = 0;
  }
  m_best[0] = 0;
  m_lapTime[0] = 0;
  m_racers[0] = 0;
  m_laps[0] = 0;
  memset(m_units, 0, sizeof(m_units));
  memset(m_icons, 0, sizeof(m_icons));
  memset(m_unused108, 0, sizeof(m_unused108));
}

/* The panel set up: its cells, the riders' count and the laps. */
void RacePanel::Setup(CModuleMr3 *module) {
  int i;
  int j;

  RacePanel::Clear();
  if (gGameState.m_mode == GameState::MODE_TRIAL) {
    for (i = 0; i < RACE_PANEL_ROWS; i++) {
      m_lap[i][0] = Font::CHAR_ICON;
      m_lap[i][1] = 0x1C; // its Vrm::s_table index
      m_lap[i][2] = ' ';
      m_lap[i][3] = '0';
      m_lap[i][4] = 0;
    }
  } else if (gGameState.m_mode == GameState::MODE_FREESTYLE) {
    for (j = 0; j < 2; j++) {
      m_lap[j][0] = 0;
    }
  }
  m_laps[0] = '/';
  m_laps[1] = module->m_race->m_laps + '0';
  if ((u32)module->m_race->m_laps >= 2) {
    memcpy(&m_laps[2], " Laps", 6);
  } else {
    memcpy(&m_laps[2], " Lap", 5);
  }
  SetRacers(module);
  if (module->m_race->m_record) {
    SetBest(module);
  }
  RacePanel::SetUnits(gGameState.m_settings.m_speedUnits);
}

/* How many bikes are racing, and the mode's marker. */
void RacePanel::SetRacers(CModuleMr3 *module) {
  RaceEntry *entry;
  RaceEntry *end;
  int count;

  m_racers[0] = '/';
  count = 0;
  end = &module->m_race->m_entries[0];
  entry = &module->m_race->m_entries[RACE_MAX_ENTRIES - 1];
  do {
    // m_bits.m_racing, as a shift of the word (the bit-field builds otherwise)
    if (((u32)entry->m_flags >> 6) & 1) {
      count++;
    }
  } while (entry-- != end);
  m_racers[1] = count + '0';
  if (module->m_race->m_mode & Race::MODES_TWO_PLAYERS) {
    m_mark[0] = 0;
  } else {
    memcpy(m_mark, " \x82", 3);
  }
}

void RacePanel::SetBest(CModuleMr3 *module) {
  int time = module->m_race->m_record->m_one.m_value;

  if (time != -1) {
    TimeToStr(m_best, time, 0);
  } else {
    m_best[0] = 0;
  }
}

// Each track's speed limit, for RacePanel::SetTopSpeed
int gTrackSpeedLimits[GAME_TRACK_IDS] = {
    KMH(90),  KMH(300), KMH(90),  KMH(80),  KMH(120), KMH(120),
    KMH(300), KMH(300), KMH(300), KMH(300), KMH(300), KMH(30),
    KMH(30),  KMH(100), KMH(200), KMH(200), KMH(500), KMH(500),
};

/* A rider's speed, when past the mode's limit. */
int RacePanel::SetTopSpeed(RaceEntry *entry) {
  int over = 0;
  int topSpeed = entry->m_topSpeed;
  int index = entry->m_index;

  if (gTrackSpeedLimits[gGameState.m_track] < topSpeed) {
    over = 1;
    *IntToStr(m_topSpeed[index].m_s, SpeedInUnits(topSpeed)) = 0;
  }
  return over;
}

// The chunk's -fmove-all-movables hoists the times'
// base, f * 32 and -1 (the original's $s5-$s7); one variable for the colour
// stored in each arm isn't a movable (two sets) and keeps the original's two
// stores.
/* A row's three times around the k-th, the k-th highlighted. */
void RacePanel::SetLapTimes(int row, Race *run, int lap, int entry) {
  int laps[3];
  int highlighted;
  int i;
  int time;

  highlighted = 2; // the last of the three
  if (gGameState.m_mode == GameState::MODE_TRIAL) {
    char *text = m_times[0][row];

    if (run->m_lapTimes[entry][0] != (u32)-1) {
      TimeToStr(text, run->m_lapTimes[entry][0], 0);
    }
  } else {
    if (run->m_settings->m_lapZeroFromStart && lap == -1) {
      lap = 0;
    }
    if (lap >= 0) {
      laps[0] = lap - 2;
      laps[1] = lap - 1;
      laps[2] = lap;
      while (laps[0] < 0) {
        laps[0] = laps[1];
        laps[1] = laps[2];
        laps[2] = -1;
        highlighted--;
      }
    } else {
      laps[0] = laps[1] = laps[2] = -1;
    }
    for (i = 2; i >= 0; i--) {
      char *text = m_times[i][row];

      time = -1;
      if (laps[i] >= 0) {
        time = run->m_lapTimes[entry][laps[i]];
      }
      if (time != -1) {
        if (time != 0) {
          TimeToStr(text + 4, time, 0);
          {
            // A workaround: the colour word pinned to $t1, the original's (a
            // reload register there, as for a constant whose pseudo got none);
            // as a pseudo it takes $v0.
            register int colourWord asm("$9");

            if (highlighted == i) {
              colourWord =
                  RGB(0xFF, 0xFF, 0) << 8 | Font::CHAR_COLOUR; // yellow
              ((PackedWord *)text)->word = colourWord;
            } else {
              colourWord =
                  RGB(0xFF, 0xFF, 0xFF) << 8 | Font::CHAR_COLOUR; // white
              ((PackedWord *)text)->word = colourWord;
            }
          }
        } else {
          text[0] = 0;
        }
      } else {
        text[0] = 0;
      }
    }
  }
}

/* A grid cell: col's value as a digit (from '1'), or '-'. */
void RacePanel::SetPlace(int row, Race *race, int progress, int entry) {
  char *text = m_place[row];
  int place = race->m_placeOf[entry];

  text[1] = 0;
  if (place >= 0 && progress >= 0) {
    text[0] = place + '1';
  } else {
    text[0] = '-';
  }
}

void RacePanel::SetSpeed(int row, RaceEntry *entry, int kind) {
  char *text = m_speed[row];
  int speed = 0;

  if ((u32)(kind - RaceEntry::KIND_PLAYER) < 2) { // a player or the AI
    int units = SpeedInUnits(entry->m_bike->Speed());

    speed = (units ^ (units >> 31)) - (units >> 31);
  }
  if (speed < 1000) { // three digits at most
    IntToStr(text, speed);
  } else {
    *(Str4 *)text = *(Str4 *)"999";
  }
}

void RacePanel::SetIcon(int row, RaceEntry *entry, CModuleMr3 *module,
                        int lap) {
  void *message = 0;
  Race *run = module->m_race;

  if (module->m_frames & 4) { // blinking
    switch (entry->m_flagBytes[1]) {
    case RaceEntry::MODE_NOT_STARTED:
      message = "NOT STARTED";
      break;
    case RaceEntry::MODE_ARRIVED:
      if (run->m_kind == Race::STATE_RACING) {
        message = "FINISHED";
      }
      break;
    case RaceEntry::MODE_ELIMINATED:
      message = "GAME OVER";
      break;
    default:
      if (lap == -1) {
        message = "RUN TO START";
      }
      break;
    }
  }
  m_icons[row] = message;
}

void RacePanel::SetLap(int row, int lap, int max) {
  char *text = m_lap[row];

  if (gGameState.m_mode == GameState::MODE_FREESTYLE) {
    IntToStr(text, lap);
  } else if (gGameState.m_mode == GameState::MODE_TRIAL) {
    IntToStrPad(text + 2, lap, 2, ' ');
  } else {
    text[1] = 0;
    if (lap >= 0) {
      if (max < lap) {
        lap = max;
      }
      text[0] = lap + '1';
    } else {
      text[0] = '-';
    }
  }
}

// The do { } while (0) gives the time and the pointer the original's registers.
/* The lap's time, coloured by how fast; dashes past 9999998. */
void RacePanel::SetLapTime(Race *run) {
  int time = run->m_timeLimit;
  char *text = &m_lapTime[3];
  int colour;

  m_lapTime[0] = Font::CHAR_ICON;
  m_lapTime[1] = 0x1F; // its Vrm::s_table index
  m_lapTime[2] = ' ';
  if (time <= 9999998) { // what the clock shows at most
    if (time >= 0) {
      TimeToStrMinSec(&m_lapTime[7], time, 2);
      if (time < SECONDS(5)) {
        colour = RGB(0xFF, 0, 0); // red
      } else if (time < SECONDS(15)) {
        colour = RGB(0xFF, 0x80, 0); // orange
      } else {
        colour = RGB(0xFF, 0xFF, 0); // yellow
      }
      ((PackedWord *)text)->word = (colour << 8) | Font::CHAR_COLOUR;
    } else {
      m_lapTime[3] = 0;
    }
  } else {
    {
      // A workaround: the dashes' colour word pinned to $a3, the original's (a
      // pseudo takes $v1), and stored through q, the pointer's register before
      // it moves on: OPAQUE keeps GCC from folding q into &m_lapTime[3] at the
      // store.
      register int dashesWord asm("$7") =
          RGB(0xC0, 0xC0, 0xC0) << 8 | Font::CHAR_COLOUR;

      OPAQUE(text);
      ((PackedWord *)text)->word = dashesWord;
    }
    text = &m_lapTime[7];
    text[4] = '-';
    text[5] = '-';
    text[6] = '-';
    text[7] = 0;
  }
}

/* A row of the panel, for the rider shown. */
void RacePanel::UpdateRow(int row, CModuleMr3 *module) {
  HudContext *context;
  RaceEntry *entry;
  int index;
  int lap;
  int mode;
  int progress;
  int laps;
  int max;

  if (row == -1) {
    return;
  }
  context = &gHudContext;
  entry = context->m_entry;
  index = context->m_index;
  lap = entry->m_lap;
  mode = entry->m_bits.m_kind;
  laps = module->m_race->m_laps;
  max = laps - 1;
  if (lap >= laps) {
    lap = max;
  }
  progress = entry->m_lapProgress;
  if (gGameState.m_mode != GameState::MODE_TRIAL) {
    SetLap(row, lap, max);
  }
  SetLapTimes(row, module->m_race, lap, index);
  if (gGameState.m_mode != GameState::MODE_TRIAL) {
    SetPlace(row, module->m_race, progress, index);
  }
  SetSpeed(row, entry, mode);
  SetIcon(row, entry, module, lap);
  SetLapTime(module->m_race);
}
