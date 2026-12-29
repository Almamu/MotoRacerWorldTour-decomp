#ifndef LANGIMG_MENU_H
#define LANGIMG_MENU_H

#include "common.h"
#include "langimg/scene.h"

// The menus' widgets (docs/formats/sdf.md, "Menu pages and scripts"): the
// buttons of a scene's pages, in lists that take the focus in turn, held by a
// page's widget groups. A widget has an action (what pressing it does), the
// object it shows, and controls run as it's focused, left and pressed.
// Chunks 18-20 run them; no class is known, so the names are plain.

extern "C" {
// A widget's control (WidgetControl::m_next's list): what it does on its
// trigger
struct WidgetControl {
  int m_type;    // 1 a colour, 2 a cursor object, 3 a list selector, 4 a value
                 // selector, 5 forward to another widget
  int m_trigger; // 0 on focus, 1 on losing it, 2 on press
  WidgetControl *m_next;
  union {
    char m_name[0x20]; // types 2 and 3: an object's or a named list's name
    int m_forward[2];  // type 5: the widget list ([0]) and its group ([1])
                       // pressed too
    struct {
      int m_value;  // the colour
      short m_10h;  // no use as a field (only its place in the struct)
      short m_page; // 0x12: its colour page
    } m_col;        // type 1
    struct {
      s8 m_lo;
      s8 m_hi;
      s8 m_0E;          // no use as a field (only its place in the struct)
      s8 m_0F;          // no use as a field (only its place in the struct)
      int m_row;        // the widget group
      int m_wrap;       // 0x14: 0 wraps round, 1 and 2 stop at the ends
      Script *m_script; // 0x18: its value at the start
    } m_num;            // type 4
  };
  // Type 3, the list selector
  s8 m_index;     // 0x2C
  s8 m_prevIndex; // last frame's
  s8 m_scroll;
  s8 m_listWrap;      // 0x2F: 0 wraps round, 1 stops and signals, 2 stops
  s8 m_own;           // 0x30: the index is the widget's own (its m_04[0])
  s8 m_scrollIsIndex; // m_scroll is the index
  s8 m_backwards;     // the last step was backwards
  u8 m_33;            // no use as a field (only its place in the struct)
  Script *m_init;     // 0x34: its index, at the start
};

// A widget (0x48 bytes, more by its action: WidgetPage, WidgetSet, WidgetBack,
// WidgetStepper, WidgetText)
struct Widget {
  short m_action; // -1 its scripts only, 0 a page opened, 1 a group's value
                  // set, 2 back, 3 leave, 4 a value stepped, 5 a text typed in
  u16 m_flags;    // & 0xF: its state (0 can't be focused, 1 can be pressed)
  u8 m_04[4];     // [0]: its index
  char m_name[0x20]; // 0x08: also its action's binding
                     // (SceneBindings::m_actions)
  Cobjet *m_object;  // 0x28: a CobjetVFonts, or (flags bit 0) a Cobjet2dVFonts
  WidgetControl *m_controls; // 0x2C
  Script *m_scripts;         // 0x30: run when it's pressed
  int m_scriptCount;
  int m_grey;     // 0x38: its colour when greyed out
  s8 m_sounds[8]; // 0x3C: by the event (ScenePlaySound's i), or -1 for the
                  // scene's
  u8 m_44[4];
};
// A widget's first word: its state, greyed out
struct WidgetWord {
  unsigned m_lo : 16;
  unsigned m_state : 4;
  int m_greyed : 2; // its colour is m_grey
  unsigned m_hi : 10;
};
// Action 0: the page named m_page opened
struct WidgetPage : Widget {
  char m_page[0x20]; // 0x48
  s8 m_suffix;       // 0x68: the current page's caller's "_suffix" appended
  u8 m_69;           // no use as a field (only its place in the struct)
  s8 m_replace;      // 0x6A: the current page replaced in the history
};
// Action 1: widget group m_48's value set (docs/formats/sdf.md)
struct WidgetSet : Widget {
  int m_groupIndex;
  int m_shownGroup;
};
// Action 2: back m_count pages
struct WidgetBack : Widget {
  int m_count; // 0x48
};
// Action 4: a variable stepped between two bounds
struct WidgetStepper : Widget {
  int *m_var; // 0x48
  int m_min;
  int m_max;
  int m_step;
  s8 m_seq[0x20]; // 0x58: the page's sequence's suffix (the value's place along
                  // it)
  char m_fn[0x20]; // 0x78: the binding called when it steps
                   // (SceneBindings::m_actions)
};
// Action 5: a text typed in, letter by letter (its object's CobjetText)
struct WidgetText : Widget {
  u8 m_48[4];
  int m_count;      // 0x4C: how many letters
  int m_which;      // 0x50: the one typed, or -1
  int m_saved;      // 0x54
  u8 m_firstLetter; // the first letter
};

// A list of widgets (0x24 bytes), the focus moving through them
struct WidgetListKey {
  unsigned m_key : 10; // the key that presses its focused widget
  unsigned m_b : 2;
  int m_players
      : 16; // ScenePlayer::m_bit's of the players it takes the keys of
  unsigned m_c : 4;
};
struct WidgetList {
  int m_wrap; // how the focus moves: 0 wraps round, 1 and 2 stop at the ends,
              // -1 stays
  short m_04; // shown while list m_06 of another group has the focus m_04
  short m_forValue;
  short m_count; // 0x08
  short m_focus; // 0x0A
  Widget **m_widgets;
  Script m_init; // 0x10: its focus, at the start
  union {
    u32 m_flags; // 0x400 its focus set from m_init, 0x800 set up
    WidgetListKey m_key;
  };
};

// A page's group of widget lists (12 bytes, ScenePage::m_groups): one shown at
// a time
struct WidgetGroup {
  int m_value; // which
  int m_count;
  WidgetList *m_lists;
};

// chunk_18: the list selector stepped by dir
void ControlListStep(WidgetControl *c, ScenePage *p, int dir, Widget *w);

// chunk_19: the widgets' controls, values and focus
void WidgetControlsPress(Widget *w, ScenePage *p, WidgetList *l, int a);
int WidgetControlsFocus(Widget *w, ScenePage *p, WidgetList *l, int a, int b);
int WidgetSelected(Widget *w);
int WidgetUnselected(Widget *w);
int WidgetSetSelected(Widget *w, int v);
char *WidgetSelectedName(Widget *w, ScenePage *p);
void WidgetControlsLeave(Widget *w, ScenePage *p, WidgetList *l, int a);
void WidgetSelectInit(Widget *w, int k);
void WidgetLetterUp(Widget *w);
void WidgetLetterDown(Widget *w);
void WidgetTextNext(WidgetText *w, Scene *s);
void WidgetTextPrev(WidgetText *w, Scene *s);
void WidgetTextSelect(WidgetText *w, int i, Scene *s, ScenePage *p);
void WidgetStepperShow(WidgetStepper *w, Scene *s);
void WidgetStepperUp(WidgetStepper *w, Scene *s, int mode);
void WidgetStepperDown(WidgetStepper *w, Scene *s, int mode);
int WidgetListActive(WidgetList *l, int flag);
void WidgetListShowSteppers(WidgetList *l, Scene *s);
void WidgetListTextNext(WidgetList *l, Scene *s);
void WidgetListTextPrev(WidgetList *l, Scene *s);
void WidgetListLetterUp(WidgetList *l, Scene *s);
void WidgetListLetterDown(WidgetList *l, Scene *s);
void WidgetListFocusNext(WidgetList *l, Scene *s);

// chunk_20
void WidgetListFocusPrev(WidgetList *l, Scene *s);
void WidgetListShow(WidgetList *l, ScenePage *p, int a, int b, int c, int d,
                    int e);
WidgetList *PageGroupShow(ScenePage *p, int g, int a, int b, int c, int d,
                          int e);
WidgetList *PageGroupList(ScenePage *p, int g, int a);

// chunk_21: a widget pressed, and the back key
void ScenePress(Scene *s, WidgetList *l);
void SceneBackKey(Scene *s, WidgetList *l);
}

#endif
