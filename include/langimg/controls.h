#ifndef LANGIMG_CONTROLS_H
#define LANGIMG_CONTROLS_H

// A player's controls (chunk_38, 0x330 bytes; the race module's m_controls
// holds one a player, each entry's m_28 points to its own): the buttons held
// and the axes, as the pad's handlers set them, and a ring of the keys pressed,
// which the button sequences (the tricks' combinations, gBikeCombos) follow.
// CModuleMr3::RaceEntryControls hands them to the bike each frame; the replay
// records them (replay.h's ReplayInput). The handlers (input.h's InputHandler
// tables: the chunk's gPadConfig0 to gPadConfig7, the players' at
// gMr3PadHandlers) get the pad layer's event (input.h's Ev: its value first,
// 0xFF pressed, 0 let go, or the axis' value), the race module and the player's
// index. BikeControls is a placeholder name.

#include "common.h"
#include "input.h"

struct CModuleMr3;

#define BIKE_COMBO_TABLE_COMBO_COUNT 24 // the sequences
#define BIKE_COMBO_TABLE_COMBO_KEYS 9   // a sequence's keys and its 0

// The button sequences (racebikes.cpp's gBikeCombos, BikeControls::Combos):
// each up to 8 keys (ControlsKey::m_key's bits), 0-terminated
struct BikeComboTable {
  u16 m_keys[BIKE_COMBO_TABLE_COMBO_COUNT][BIKE_COMBO_TABLE_COMBO_KEYS];
  int m_count; // BIKE_COMBO_TABLE_COMBO_COUNT, as many as there are (nothing
               // reads it)
};
extern BikeComboTable gBikeCombos;

// A key of the ring (12 bytes)
struct ControlsKey {
  int m_key;         // its bit (the pad's, BikeControls::PAD_*)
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

// BikeControls::m_steer, m_throttle and m_pitch: from minus this to this
#define BIKE_CONTROLS_AXIS_MAX 0x7F

// The ring of keys, and how the sequences take them (in frames)
#define BIKE_CONTROLS_KEY_RING_SIZE 32
// a key let go this recently still counts
#define BIKE_CONTROLS_KEY_RELEASE_GRACE 2
#define BIKE_CONTROLS_KEY_MAX_AGE 6 // a key pressed longer ago doesn't
// a sequence with no key for this long is dropped
#define BIKE_CONTROLS_COMBO_TIMEOUT 14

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
  // The ring's keys (Press, Key, ControlsKey::m_key, gBikeCombos): the pad's
  // buttons, in the controller's bit order (each handler presses the one the
  // first layout binds it to)
  enum {
    PAD_SELECT = 0x1,
    PAD_L3 = 0x2,
    PAD_R3 = 0x4,
    PAD_START = 0x8,
    PAD_UP = 0x10,
    PAD_RIGHT = 0x20,
    PAD_DOWN = 0x40,
    PAD_LEFT = 0x80,
    PAD_L2 = 0x100,
    PAD_R2 = 0x200,
    PAD_L1 = 0x400,
    PAD_R1 = 0x800,
    PAD_TRIANGLE = 0x1000,
    PAD_CIRCLE = 0x2000,
    PAD_CROSS = 0x4000,
    PAD_SQUARE = 0x8000
  };

  u16 m_held;     // the buttons held: BUTTON_*
  u16 m_axisHeld; // the same set by the axes
  s8 m_steer;     // the steering, -0x7F to 0x7F
  s8 m_throttle;  // the throttle (-0x7F) or the brakes (0x7F)
  u8 m_unused06;  // only written, never read
  s8 m_pitch;     // up (-0x7F) or down (0x7F): the pitch
  s8 m_steerAxis; // the steering is the axis' (PadHandlers::SteerAxis), not the
                  // buttons'
  s8 m_throttleAxis; // the throttle is the axis'
  s8 m_pitchAxis;    // the pitch is the axis'
  s8 m_steerButtons; // the steering is the buttons'
  s8 m_rearView;     // the rear view held
  s8 m_seqDone;      // the sequence finished this frame, -1 when none
  s8 m_horn;     // the horn held (a finished sequence counts when it's let go)
  s8 m_lastHorn; // the last frame's m_horn
  ControlsKey m_keys[BIKE_CONTROLS_KEY_RING_SIZE]; // a ring
  int m_newest;                                    // its newest
  int m_count;                                     // how many
  // a bit per combo: its last key taken from the record before the newest
  // (once per combo, until it's entered or dropped)
  int m_comboOutOfOrder;
  // The axes' buttons as an event of the pad layer's: its cur the bits set
  // this frame, its old the last frame's (its val, pressed and released only
  // cleared, its port untouched)
  Ev m_axisEvent;
  ControlsCombo m_combos[BIKE_COMBO_TABLE_COMBO_COUNT];
  u8 m_pad32C[4];

  BikeControls(); // cleared (Clear)
  void Clear();
  void NewFrame();
  void Press(int bits, int st);
  ControlsKey *FindKey(int key);
  void Key(int key, int st);
  void Combos();
  void Buttons(Ev *e);
};

// A table of pad handlers (input.h's InputHandler, 0x98 bytes) as the game's
// copies them: its id (a pointer to the player's index), its handler for the
// pad's type, then the digital buttons' 15, and the analog pad's 16 buttons, 4
// axes and its any-change handler. gPadConfigs points to the eight
// configurations (gPadConfig0 to gPadConfig7); CModuleMr3::ApplyOptions copies
// the chosen ones' halves into the players' tables (gMr3PadHandlers, the first
// of which the race module polls)
typedef void (*PadEventHandler)(Ev *ev, CModuleMr3 *o, int *i);
// The two halves of input.h's InputHandler layout: the digital buttons', and
// the analog pad's buttons, axes and any-change handler
struct PadDigitalHandlers {
  PadEventHandler m_f[INPUT_DIGITAL_KEYS];
};
struct PadAnalogHandlers {
  PadEventHandler m_f[INPUT_ANALOG_KEYS + INPUT_AXES + 1];
};

struct PadHandlers {
  int *m_id;
  PadEventHandler m_type;
  PadDigitalHandlers m_digital;
  PadAnalogHandlers m_analog;

  // The race's pad handlers, the tables' entries (racebikes.cpp; ev: the
  // event, its value first; o: the race module; i: the player). Frame, each
  // frame's (the axes past 85 as keys, then the buttons), and
  // BikeControls::Buttons take the whole event
  static void Frame(Ev *ev, CModuleMr3 *o, int *i);
  // The configuration of index i (gPadConfigs's; racebikes.cpp's inline)
  static inline PadHandlers *Config(int i);
  static void Connection(Ev *ev, CModuleMr3 *o,
                         int *i); // the pad's type: none pauses
  static void Up(Ev *ev, CModuleMr3 *o, int *i);
  static void Down(Ev *ev, CModuleMr3 *o, int *i);
  static void SteerLeft(Ev *ev, CModuleMr3 *o, int *i);
  static void SteerRight(Ev *ev, CModuleMr3 *o, int *i);
  static void Throttle(Ev *ev, CModuleMr3 *o, int *i);
  static void Brake(Ev *ev, CModuleMr3 *o, int *i);
  static void Boost(Ev *ev, CModuleMr3 *o, int *i);
  static void GearUp(Ev *ev, CModuleMr3 *o, int *i);
  static void GearDown(Ev *ev, CModuleMr3 *o, int *i);
  static void RearView(Ev *ev, CModuleMr3 *o, int *i);
  static void View(Ev *ev, CModuleMr3 *o,
                   int *i); // the next camera view (races of kinds 2-3)
  static void Horn(Ev *ev, CModuleMr3 *o,
                   int *i); // the traffic makes way (Traffic::MakeWay)
  static void SteerAxis(Ev *ev, CModuleMr3 *o, int *i);
  static void ThrottleAxis(Ev *ev, CModuleMr3 *o, int *i);
  static void PitchAxis(Ev *ev, CModuleMr3 *o, int *i);
  // Empty: the second player's analog gear buttons (gMr3PadHandlers[1]),
  // and every configuration's button after Start
  static void NoGearDown(Ev *ev, CModuleMr3 *o, int *i);
  static void NoGearUp(Ev *ev, CModuleMr3 *o, int *i);
  static void NoAction(Ev *ev, CModuleMr3 *o, int *i);
  static void Start(Ev *ev, CModuleMr3 *o,
                    int *i); // a choice in a list, else the pause menu
};
// The eight configurations
extern PadHandlers *gPadConfigs[8];
// The players' tables (chunk_38's data), declared unsized: not small data,
// their halves' addresses split as the original's
extern PadHandlers gMr3PadHandlers[];

// chunk_38: the controls cleared (Init returns them), a frame's start (the bits
// set kept as the last frame's), a key's bits set when pressed (st 0xFF), the
// ring's newest record of a key, a key pressed or let go, the sequences
// followed, and a pad event's buttons passed on

#endif
