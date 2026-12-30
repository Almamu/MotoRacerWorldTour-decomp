#ifndef LANGIMG_CONTROLS_H
#define LANGIMG_CONTROLS_H

// A player's controls (chunk_38, 0x330 bytes; the race module's m_2F0 holds one
// a player, each entry's m_28 points to its own): the buttons held and the
// axes, as the pad's handlers set them, and a ring of the keys pressed, which
// the button sequences (the tricks' combinations, gBikeCombos) follow.
// CModuleMr3::RaceEntryControls hands them to the bike each frame; the replay
// records them (replay.h's ReplayControls is the same bytes as the recorder
// reads them). The handlers (pad2.h's H tables: the chunk's gPadConfig0 to
// gPadConfig7, the players' at gMr3PadHandlers) get the pad layer's event
// (pad2.h's Ev: its value first, 0xFF pressed, 0 let go, or the axis' value),
// the race module and the player's index. BikeControls is a placeholder name.

#include "common.h"
#include "input.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CModuleMr3;

// The button sequences (racebikes.cpp's gBikeCombos, BikeControls::Combos):
// each up to 8 keys (ControlsKey::m_key's bits), 0-terminated
struct BikeComboTable {
  enum {
    COMBO_COUNT = 24, // the sequences
    COMBO_KEYS = 9    // a sequence's keys and its 0
  };

  u16 m_keys[COMBO_COUNT][COMBO_KEYS];
  int m_count; // COMBO_COUNT, as many as there are (nothing reads it)
};
extern BikeComboTable gBikeCombos;

// A key of the ring (12 bytes)
struct ControlsKey {
  int m_key;         // its bit (the pad's: 0x10 up, 0x20 right, 0x40 down, 0x80
                     // left...)
  int m_pressed;     // when it was pressed (gTimer.m_frames)
  int m_releaseTime; // when it was let go, -1 while held
};

// A button sequence being entered: how far, and when its last key came (16
// bytes)
struct ControlsCombo {
  int m_entered;     // keys entered so far
  int m_lastTime;    // when the last was taken, -1 when none
  int m_lastPress;   // the last key's press
  int m_lastRelease; // and its release
};

struct BikeControls {
  // The buttons held (m_held, m_axisHeld; bike.h's MotoState takes them)
  enum {
    BUTTON_THROTTLE = 1,
    BUTTON_BRAKE = 2,
    BUTTON_LEFT = 4,
    BUTTON_RIGHT = 8,
    BUTTON_GEAR_UP = 0x10,
    BUTTON_GEAR_DOWN = 0x20,
    BUTTON_BOOST = 0x80,
    BUTTON_UP = 0x100,
    BUTTON_DOWN = 0x200
  };
  // A button's event value from the pad layer (Press, Key, the handlers)
  enum { KEY_RELEASED = 0, KEY_PRESSED = 0xFF };
  // The ring of keys, and how the sequences take them (in frames)
  enum {
    KEY_RING_SIZE = 32,
    KEY_RELEASE_GRACE = 2, // a key let go this recently still counts
    KEY_MAX_AGE = 6,       // a key pressed longer ago doesn't
    COMBO_TIMEOUT = 14     // a sequence with no key for this long is dropped
  };

  u16 m_held;     // the buttons held: BUTTON_*
  u16 m_axisHeld; // the same set by the axes
  s8 m_steer;     // the steering, -0x7F to 0x7F
  s8 m_throttle;  // the throttle (-0x7F) or the brakes (0x7F)
  u8 m_06;        // only written, never read
  s8 m_pitch;     // up (-0x7F) or down (0x7F): the pitch
  s8 m_steerAxis; // the steering is the axis' (PadSteerAxis), not the buttons'
  s8 m_throttleAxis; // the throttle is the axis'
  s8 m_pitchAxis;    // the pitch is the axis'
  s8 m_steerButtons; // the steering is the buttons'
  s8 m_rearView;     // the rear view held
  s8 m_seqDone;      // the sequence finished this frame, -1 when none
  s8 m_horn;     // the horn held (a finished sequence counts when it's let go)
  s8 m_lastHorn; // the last frame's m_0E
  ControlsKey m_keys[KEY_RING_SIZE]; // a ring
  int m_newest;                      // its newest
  int m_count;                       // how many
  int m_198; // a bit per sequence: its last key taken from the record before
             // the newest
  // The axes' buttons as an event of the pad layer's (pad2.h's Ev: its cur and
  // old at 0x08 and 0x0E, these m_axisCur and m_axisOld): set this frame, then
  // kept as the last frame's
  int m_19C;
  u8 m_1A0[4];
  u16 m_axisCur; // bits set this frame
  u16 m_1A6;     // only written, never read
  u16 m_1A8;     // only written, never read
  u16 m_axisOld; // the last frame's
  ControlsCombo m_combos[BikeComboTable::COMBO_COUNT];
  u8 m_32C[4];

  BikeControls(); // cleared (Clear)
  void Clear();
  void NewFrame();
  void Press(int bits, int st);
  ControlsKey *FindKey(int key);
  void Key(int key, int st);
  void Combos();
  void Buttons(Ev *e);
};

// A table of pad handlers (pad2.h's H, 0x98 bytes) as the game's copies them:
// its id (a pointer to the player's index), its handler for the pad's type,
// then the digital buttons' 15, and the analog pad's 16 buttons, 4 axes and its
// any-change handler. gPadConfigs points to the eight configurations
// (gPadConfig0 to gPadConfig7); RaceApplyOptions copies the chosen ones' halves
// into the players' tables (gMr3PadHandlers, the first of which the race
// module polls)
struct PadDigitalHandlers {
  void *m_f[15];
};
struct PadAnalogHandlers {
  void *m_f[21];
};
struct PadHandlers {
  int *m_id;
  void *m_type;
  PadDigitalHandlers m_digital;
  PadAnalogHandlers m_analog;
};
// The eight configurations
extern PadHandlers *gPadConfigs[8];
// The players' tables (chunk_38's data), declared unsized: not small data,
// their halves' addresses split as the original's
extern PadHandlers gMr3PadHandlers[];
// The game's options into the players' pad handlers (their configurations) and
// vibration, and the ports polled (one or two players)
void RaceApplyOptions(void);

// chunk_38: the controls cleared (Init returns them), a frame's start (the bits
// set kept as the last frame's), a key's bits set when pressed (st 0xFF), the
// ring's newest record of a key, a key pressed or let go, the sequences
// followed, and a pad event's buttons passed on

// The pad's handlers (st: the event's value; i: the player). PadFrame, each
// frame's (the axes past 85 as keys, then the buttons), and
// BikeControls::Buttons take the whole event
void PadFrame(Ev *e, CModuleMr3 *o, int *i);
void PadConnection(int *st, CModuleMr3 *o,
                   int *i); // the pad's type: none pauses
void PadUp(int *st, CModuleMr3 *o, int *i);
void PadDown(int *st, CModuleMr3 *o, int *i);
void PadSteerLeft(int *st, CModuleMr3 *o, int *i);
void PadSteerRight(int *st, CModuleMr3 *o, int *i);
void PadThrottle(int *st, CModuleMr3 *o, int *i);
void PadBrake(int *st, CModuleMr3 *o, int *i);
void PadBoost(int *st, CModuleMr3 *o, int *i);
void PadGearUp(int *st, CModuleMr3 *o, int *i);
void PadGearDown(int *st, CModuleMr3 *o, int *i);
void PadRearView(int *st, CModuleMr3 *o, int *i);
void PadView(int *st, CModuleMr3 *o,
             int *i); // the next camera view (races of kinds 2-3)
void PadHorn(int *st, CModuleMr3 *o,
             int *i); // the traffic makes way (Traffic::MakeWay)
void PadSteerAxis(int *st, CModuleMr3 *o, int *i);
void PadThrottleAxis(int *st, CModuleMr3 *o, int *i);
void PadPitchAxis(int *st, CModuleMr3 *o, int *i);
void PadNone0(void); // empty
void PadNone1(void);
void PadNone2(void);
void PadStart(int *st, CModuleMr3 *o,
              int *i); // a choice in a list, else the pause menu

#ifdef __cplusplus
}
#endif

#endif
