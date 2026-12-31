#ifndef LANGIMG_MENU_H
#define LANGIMG_MENU_H

#include "common.h"
#include "langimg/scene.h"

// The menus' widgets (docs/formats/sdf.md, "Menu pages and scripts"): the
// buttons of a scene's pages, in lists that take the focus in turn, held by a
// page's widget groups. A widget has an action (what pressing it does), the
// object it shows, and controls run as it's focused, left and pressed.
// Chunks 18-20 run them. Widget and WidgetList are placeholder names; their
// functions are methods, as are the widget kinds' and the controls'.

// A widget's control (WidgetControl::m_next's list): what it does on its
// trigger
struct WidgetControl {
  // What it does (m_type)
  enum {
    TYPE_COLOUR = 1, // the widget's text coloured
    TYPE_CURSOR,     // a cursor object moved onto the widget
    TYPE_LIST,       // a list selector stepped
    TYPE_VALUE,      // a widget group's value stepped
    TYPE_FORWARD     // passed on to another group's widget
  };
  // When (m_trigger)
  enum { TRIGGER_FOCUS, TRIGGER_LEAVE, TRIGGER_PRESS };

  int m_type;    // TYPE_*
  int m_trigger; // TRIGGER_*
  WidgetControl *m_next;
  union {
    char m_name[0x20]; // types 2 and 3: an object's or a named list's name
    int m_forward[2];  // type 5: the widget list ([0]) and its group ([1])
                       // pressed too
    struct {
      int m_value;   // the colour
      short m_pad10; // nothing reads it
      short m_page;  // 0x12: its colour page
    } m_col;         // type 1
    struct {
      s8 m_lo;
      s8 m_hi;
      s8 m_carryFocus;  // the group's new list takes the old one's focus
      s8 m_keepFocused; // the old list's focused widget isn't hidden
      int m_row;        // the widget group
      int m_wrap;       // 0x14: how it stops at the ends (WidgetList::WRAP_*)
      Script *m_script; // 0x18: its value at the start
    } m_num;            // type 4
  };
  // Type 3, the list selector
  s8 m_index;     // 0x2C
  s8 m_prevIndex; // last frame's
  s8 m_scroll;
  s8 m_listWrap;      // 0x2F: WidgetList::WRAP_*
  s8 m_own;           // 0x30: the index is the widget's own (its m_index)
  s8 m_scrollIsIndex; // m_scroll is the index
  s8 m_backwards;     // the last step was backwards
  Script *m_init;     // 0x34: its index, at the start

  // chunk_18: the list selector stepped by dir
  void ListStep(ScenePage *page, int dir, Widget *widget);
};

// m_flags' state (WidgetWord::m_state): 0 it can't be focused
#define WIDGET_STATE_BITS 0xF
#define WIDGET_STATE_PRESSABLE 1
#define WIDGET_SOUND_COUNT 8 // m_sounds' events (Widget::SOUND_*)

// A widget (0x48 bytes, more by its action: WidgetPage, WidgetSet, WidgetBack,
// WidgetStepper, WidgetText)
struct Widget {
  // What pressing it does (m_action), besides its scripts
  enum {
    ACTION_SCRIPTS = -1, // its scripts only
    ACTION_PAGE,         // a page opened (WidgetPage)
    ACTION_SET,          // a group's value set (WidgetSet)
    ACTION_BACK,         // back some pages (WidgetBack)
    ACTION_LEAVE,        // the scene left
    ACTION_STEP,         // a value stepped (WidgetStepper)
    ACTION_TEXT          // a text typed in (WidgetText)
  };

  // m_sounds' events (Scene::PlaySound's)
  enum {
    SOUND_FOCUS,     // focused, or a stepper stepped
    SOUND_LIST,      // a list control stepped
    SOUND_PRESS,     // pressed (a text: the next letter)
    SOUND_BACK,      // ACTION_BACK (a text: the previous letter)
    SOUND_PAGE,      // a page opened (the scene's m_pageSound)
    SOUND_SET,       // ACTION_SET, or a value control stepped
    SOUND_BACK_PAGE, // back a page (the scene's m_backSound)
    SOUND_FOCUS_MOVE // the focus moved to it
  };

  short m_action;    // ACTION_*
  u16 m_flags;       // & WIDGET_STATE_BITS: its state (0 can't be focused)
  u8 m_index;        // its index (WidgetControl::m_own)
  u8 m_pad05[3];     // nothing reads them
  char m_name[0x20]; // 0x08: also its action's binding
                     // (SceneBindings::m_actions)
  Cobjet *m_object;  // 0x28: a CobjetVFonts, or (flags bit 0) a Cobjet2dVFonts
  WidgetControl *m_controls; // 0x2C
  Script *m_scripts;         // 0x30: run when it's pressed
  int m_scriptCount;
  int m_grey;                      // 0x38: its colour when greyed out
  s8 m_sounds[WIDGET_SOUND_COUNT]; // 0x3C: by the event (SOUND_*), or -1 for
                                   // the scene's
  u8 m_pad44[4];                   // nothing reads them

  // chunk_19: the widgets' controls, values and focus
  void ControlsPress(ScenePage *page, WidgetList *list, int dir);
  int ControlsFocus(ScenePage *page, WidgetList *list, int dir, int probe);
  int Selected();
  int Unselected();
  int SetSelected(int index);
  char *SelectedName(ScenePage *p);
  void ControlsLeave(ScenePage *page, WidgetList *list, int dir);
  void SelectInit(int k);
  void LetterUp();
  void LetterDown();
};
// A widget's first word: its state, greyed out
struct WidgetWord {
  unsigned m_lo : 16;
  unsigned m_state : 4;
  int m_greyed : 2; // its colour is m_grey
  unsigned m_hi : 10;
};
// ACTION_PAGE: the page named m_page opened
struct WidgetPage : Widget {
  char m_page[0x20]; // 0x48
  s8 m_suffix;       // 0x68: the current page's caller's "_suffix" appended
  u8 m_pad69;        // nothing reads it
  s8 m_replace;      // 0x6A: the current page replaced in the history
};
// ACTION_SET: widget group m_groupIndex's value set (docs/formats/sdf.md)
struct WidgetSet : Widget {
  int m_groupIndex;
  int m_shownGroup;
};
// ACTION_BACK: back m_count pages
struct WidgetBack : Widget {
  int m_count; // 0x48
};
// ACTION_STEP: a variable stepped between two bounds
struct WidgetStepper : Widget {
  int *m_var; // 0x48
  int m_min;
  int m_max;
  int m_step;
  s8 m_seq[0x20]; // 0x58: the page's sequence's suffix (the value's place along
                  // it)
  char m_fn[0x20]; // 0x78: the binding called when it steps
                   // (SceneBindings::m_actions)

  // chunk_18: its value shown; stepped up or down (mode: WidgetList::WRAP_*)
  void Show(Scene *g);
  void Up(Scene *g, int mode);
  void Down(Scene *g, int mode);
};
// ACTION_TEXT: a text typed in, letter by letter (its object's CobjetText)
struct WidgetText : Widget {
  u8 m_pad48[4];    // nothing reads them
  int m_count;      // 0x4C: how many letters
  int m_which;      // 0x50: the one typed, or -1
  int m_saved;      // 0x54
  u8 m_firstLetter; // the first letter

  // chunk_18: the letter chosen moved on or back, or choice i shown (-1 none)
  void Next(Scene *a);
  void Prev(Scene *a);
  void Select(int i, Scene *g, ScenePage *it);
};

// A list of widgets (0x24 bytes), the focus moving through them
struct WidgetListKey {
  unsigned m_key : 10; // the key that presses its focused widget
  unsigned : 2;        // bits nothing reads
  int m_players
      : 16; // ScenePlayer::m_bit's of the players it takes the keys of
  unsigned : 4;
};
struct WidgetList {
  // How a step past the last (or first) entry ends (m_wrap, and the controls'
  // and steppers' own)
  enum {
    WRAP_FIXED = -1, // it doesn't move
    WRAP_ROUND,      // round to the other end
    WRAP_STOP,       // held at the end, and the step dropped
    WRAP_HOLD        // held at the end
  };
  // Show's modes: the focused widget selected, the others unselected, or both
  enum { SHOW_FOCUSED, SHOW_UNFOCUSED, SHOW_ALL = 3 };
  // m_flags' bits
  enum {
    FLAG_INIT_FOCUS = 0x400, // its focus set from m_init
    FLAG_SHOWN = 0x800       // set up (Show)
  };

  int m_wrap;       // how the focus moves: WRAP_*
  short m_forFocus; // shown while list m_forValue of another group has this
                    // focus (or -1)
  short m_forValue;
  short m_count; // 0x08
  short m_focus; // 0x0A
  Widget **m_widgets;
  Script m_init; // 0x10: its focus, at the start
  union {
    u32 m_flags; // FLAG_INIT_FOCUS, FLAG_SHOWN
    WidgetListKey m_key;
  };

  int Active(int flag);
  void ShowSteppers(Scene *s);
  void TextNext(Scene *s);
  void TextPrev(Scene *s);
  void LetterUp(Scene *s);
  void LetterDown(Scene *s);
  void FocusNext(Scene *s);
  // chunk_20
  void FocusPrev(Scene *s);
  void Show(ScenePage *page, int mode, int keepFocused, int initFocus,
            int focus, int force);
};

// A page's group of widget lists (12 bytes, ScenePage::m_groups): one shown at
// a time
struct WidgetGroup {
  int m_value; // which
  int m_count;
  WidgetList *m_lists;
};

#endif
