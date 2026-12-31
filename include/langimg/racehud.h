#ifndef LANGIMG_RACEHUD_H
#define LANGIMG_RACEHUD_H

// chunk_57's parts of the race HUD, two players' each: the time gap to the
// racer ahead or behind (Singleton<RaceGap>::Get()), the tricks' messages
// (Singleton<TrickMsg>::Get()), both objects of the level's SDF; the layouts of
// labels picked by the race's mode and kind (gHudLayouts, chunk_56's
// HudLayoutList::Find) and what they're drawn for (gHudContext). RaceGap and
// TrickMsg are placeholder names.

#include "common.h"
#include "langimg/race.h"
#include "langimg/screen.h"
#include "langimg/singleton.h"
#include "langimg/vrm.h"

// The gap's time for each player (0x64 bytes): where it slides from and to,
// its text (TimeSplit's, with colour codes) and an image beside it
#define RACE_GAP_SHOW_MS 3100 // how long a time is shown (m_timer)
#define RACE_GAP_SLIDE_MS 300 // its slides in and out

struct RaceGap {
  s8 m_font[2];    // the font's index (gRaceFont0 on)
  s8 m_placed[2];  // set once placed (CModuleMr3::Draw places it until then)
  short m_from[2]; // 0x04: x, slid from
  short m_to[2];   // 0x08: and to
  short m_y[2];    // 0x0C
  short m_x[2];    // 0x10: where it is now
  short m_margin[2];
  char m_text[2][0x20];   // 0x18
  short m_timer[2];       // 0x58: the slide's countdown (ms); < 0: hidden
  VrmTexture *m_image[2]; // 0x5C: its texture, or 0

  void Place(int player, int image, Screen *box, int flags);
  void SetTime(int player, int time, int symbol);
  void Slide(int player);
  void Draw(int player);
  void Clear(int player);

private:
  friend struct RaceSlots;
  friend struct Singleton<RaceGap>;
  // The level's, or 0 (an SDF object, bound by RaceSlots::Load)
  static RaceGap *s_instance;
};

// The tricks' messages for each player (0x8C bytes): a message slid in, held
// and out again, with an image and how far the trick is through as five stars
#define TRICK_MSG_SLIDE_MS 300 // a message's slides in and out
#define TRICK_MSG_STARS 5      // the progress's stars

struct TrickMsg {
  // A message's state (m_state)
  enum {
    STATE_NONE,
    STATE_IN,          // sliding in
    STATE_TRICK,       // held while the trick goes on
    STATE_SCORED,      // the trick done: its score shown (blinking)
    STATE_HALF_SCORED, // done late: half its score (blinking)
    STATE_MISSED,      // no score
    STATE_OUT          // sliding out
  };

  s8 m_placed[2]; // set once placed, cleared by Clear
  s8 m_below[2];  // under its screen rather than beside it
  short m_from[2];
  short m_to[2];
  short m_y[2]; // 0x0C
  short m_x[2]; // 0x10
  short m_value[2];
  short m_starX[2]; // 0x18: the stars'
  short m_starY[2];
  short m_unused20[2];    // cleared by Clear, never read
  int m_progress[2];      // 0x24: how far through the trick's track (4096ths)
  int m_start[2];         // 0x2C: when its state was set
  int m_length[2];        // 0x34: how long it lasts
  char m_text[2][0x20];   // 0x3C
  int m_state[2];         // 0x7C: STATE_*
  VrmTexture *m_image[2]; // 0x84: its texture, or 0

  void Place(int player, int image, Screen *box, int flags, int below);
  void Clear(int player);
  void TrickProgress(int player, RaceEntry *entry);
  void Update(int player, RaceEntry *entry);
  void SetTimer(int player, int length);
  void Show(int player, int trick);
  void SetState(int player, int state, int length, int value);
  // The third argument, which chunk_33 passes (its entry), isn't read
  int Draw(int player, RaceEntry *unused);

private:
  friend struct RaceSlots;
  friend struct Singleton<TrickMsg>;
  // The level's, or 0 (an SDF object, bound by RaceSlots::Load)
  static TrickMsg *s_instance;
};

// A trick's message (12 bytes, gTrickMessages's 24, chunk_38's data; chunk_57
// shows them): its name and score
struct TrickName {
  char *m_name;
  u16 m_score;    // read unsigned (chunks 38, 57)
  short m_sfx;    // the sound played with it (Sfx::Play)
  int m_unused08; // nothing reads or writes it as a field
};
// The tricks (gTrickMessages, gTrickMessageCount)
#define TRICK_MESSAGE_COUNT 24
extern TrickName gTrickMessages[];

// A label's frames, by the player: its texts in a row (a frame's characters
// each), or pointers to them (the label's ind)
union HudFrames {
  char m_chars[1];
  char *m_texts[1];
};

// A label of a layout (0x20 bytes): its position, parents, alignment, frame,
// timer and colours
struct HudLabel {
  RECT m_rect;         // where it is and its size (Font::Draw's)
  HudFrames *m_frames; // 0x08
  struct {
    int x : 10;
    int y : 10;
    int bx : 10; // its x before alignment
    int fl : 2;
  } m_place;
  int m_baseY; // its y before alignment
  struct {
    int px : 6; // the parents by index, or -1
    int py : 6;
    int z1 : 10;
    int z2 : 10;
  } m_links;
  struct {
    int ax : 10; // its alignment flags
    int ay : 10;
    int font : 4;
    int frame : 6;
    int ind : 2; // the frames through pointers
  } m_style;
  struct {
    int mask : 6;
    int timer : 16;
    int c1 : 5; // its colours, timed and not
    int c2 : 5;
  } m_timing;
};

// A layout: its labels, those it shows, and a parent whose labels fill the
// ones it hasn't
struct HudLayout {
  HudLayout *m_parent;
  HudLabel **m_labels;
  union {
    short m_shown0;   // 0x08: the labels shown at first
    int m_shown0Word; // the same stored as a word (chunk_37b)
  };
  union {
    short m_shown; // 0x0C: those shown, a bit each
    u16 m_shownU;  // the same read unsigned (chunk_37b)
  };
  short m_count;

  HudLabel *Get(int i, int force);
  void Inherit();
  void Draw(int first, int last, int stored);
};

// The layouts, by the race mode's bit, the race's kind (9) and the player (2)
#define HUD_LAYOUT_KINDS 9   // the race's kinds
#define HUD_LAYOUT_PLAYERS 2 // and players

struct HudLayoutList {
  HudLayout **m_layouts;
  int m_unused04; // nothing reads or writes it as a field
  int m_unused08; // nothing reads or writes it as a field

  // A layout's index and the layout for the race mode, kind and player
  int Index(int mode, int kind, int player);
  HudLayout *Find(int mode, int kind, int player);
};

// What the HUD is drawn for (gHudContext; HudContext::Set)
struct HudContext {
  Race *m_race;
  RaceEntry *m_entry; // 0x04: the racer shown
  int m_index;        // 0x08: and its index, or -1
  Screen *m_screen;
  int m_player; // 0x10: or -1
  int m_frame;  // the frame count, for blinking

  // gHudContext's six settings stored (whether the first four are all set),
  // and cleared (racehud.cpp)
  static int Set(Race *race, RaceEntry *entry, int index, Screen *screen,
                 int player, int frame);
  static void Clear();
};

// The start's lights (gStartLights, 0x34 bytes; chunk_33 steps them, chunk_32
// draws them): six lamps in two rows of three, lit one by one, then the go.
// Their box's centre, corner and size; the images (off, then the lamps' by
// their kinds), the lamps' kinds and levels; the step (STEP_*, each
// gStartLightSteps's length), how far along it is (in 4096ths), when it started
// and how long it is.
// The lamps' frame at its full size
#define START_LIGHTS_FULL_W 150
#define START_LIGHTS_FULL_H 50

#define START_LIGHTS_STEP_COUNT 12 // the steps (StartLights::STEP_*)
#define START_LIGHTS_LAMP_KINDS 3  // the lamps' kinds (StartLights::LAMP_*)
#define START_LIGHTS_LAMP_COUNT 6  // the lamps

struct StartLights {
  // The steps (m_step); the odd ones between the lamps' are waits
  enum {
    STEP_GROW,        // the box grows to its size
    STEP_RED_1 = 2,   // lamp 0 lit red
    STEP_RED_2 = 4,   // lamp 1
    STEP_RED_3 = 6,   // lamp 2
    STEP_GO = 8,      // lamps 3-5 lit green, 0-2 out
    STEP_SHRINK = 10, // the box shrinks away
    STEP_DONE         // not drawn
  };
  // A lamp's kind (m_kind; its image, m_img)
  enum { LAMP_OFF, LAMP_RED, LAMP_GREEN };
  short m_x, m_y;      // the centre
  short m_left, m_top; // 0x04
  short m_w, m_h;      // 0x08
  VrmTexture
      *m_img[START_LIGHTS_LAMP_KINDS]; // 0x0C: by kind (Vrm::s_table's 159-161)
  s8 m_kind[START_LIGHTS_LAMP_COUNT];  // 0x18: the lamps' (LAMP_*): 0-2 the red
                                       // ones, 3-5 the green
  u8 m_level[START_LIGHTS_LAMP_COUNT]; // 0x1E: and their shades
  short m_step;                        // 0x24: STEP_*
  int m_progress;                      // 0x28
  int m_start;                         // 0x2C
  int m_len;                           // 0x30

  void Init(int now);   // cleared, the first step from now
  void Update(int now); // stepped at time now
  void Draw();
};

extern HudContext gHudContext;     // what the HUD is drawn for
extern short gProgressGauge[4];    // the progress gauge's ends: x0, x1, y0, y1
extern HudLayoutList *gHudLayouts; // an SDF variable

// A marker on the map's edge (gMapMarkers): its kind, the racer's index and
// place, where it is; its distance, colour and the next in the list. Only
// mapmarker.cpp (the map's) makes and reads them.
#define MAP_MARKER_WHO_NONE 0xF // who: no racer (MapMarker::Reset)
// the edge markers' distance from the screen's
#define MAP_MARKER_EDGE_MARGIN 15

struct MapMarker {
  // Where it is (kind)
  enum {
    KIND_ON_SCREEN, // on the screen
    KIND_LEFT,      // off its left edge
    KIND_RIGHT,     // off its right edge
    KIND_BEHIND     // behind the camera (at its bottom)
  };
  u32 kind : 4; // KIND_*
  u32 who : 4;  // MAP_MARKER_WHO_NONE: none
  u32 place : 4;
  int x : 10;
  int y : 10;
  int m_dist;
  u32 m_colour;
  MapMarker *m_next;

  // The map's markers (chunk_57): all cleared (gMapMarkers), drawn for camera
  // (not for me) at a range (gMapDistanceShifts' index), and sorted into a list
  static void Reset();
  static void Draw(Race *race, Camera *camera, RaceEntry *me, int range);
  static MapMarker *Sort(MapMarker *marker, Camera *camera, MotoBase **bodies,
                         int range);
};
extern StartLights gStartLights; // the start's lights (racedraw.cpp)

#endif
