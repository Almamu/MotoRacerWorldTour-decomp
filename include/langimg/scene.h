#ifndef LANGIMG_SCENE_H
#define LANGIMG_SCENE_H

#include "common.h"
#include "input.h"
#include "langimg/cobjet.h"
#include "langimg/script.h"
#include "langimg/seq.h"

struct CModule; // module.h

// The scene a module shows (CModuleGameMenu's and CModuleMenu's
// m_scene: module.h): the menus'
// "UI manager" (docs/formats/sdf.md, "Menu pages and scripts"), root 0 of a
// menu scene and root 41 of a level (its in-game menu). It holds pages, one
// shown at a time, each with its rules, events, named lists and widget groups
// (menu.h); the script's variables and functions; and the code bound to it by
// name (its bindings). Chunks 20-22 run it, chunk_23 binds the script's
// functions, the modules (chunks 23-27) make and draw it. Scene is a
// placeholder name; its functions are its methods, but for the callbacks the
// script and the keys take by address (plain).

struct Frustum; // frustum.h: what the scene culls its objects with (m_frustum)
struct Widget;
struct WidgetGroup;
struct WidgetList;
struct Scene;

// A rule of a page (0x54 bytes, ScenePage::m_rules): what it does to the object
// named m_object when the page reaches phase m_phase and m_cond holds
struct PageRule {
  // What it sets (m_kind; tools/menu_script.py's ITEM_KINDS): each from m_arg
  // or m_value, or (_LIST) from a list's selection
  enum {
    KIND_VISIBILITY,
    KIND_VISIBILITY_LIST,
    KIND_SEQUENCE, // a sequence started
    KIND_SEQUENCE_LIST,
    KIND_WIDGET_STATE,
    KIND_SCRIPT, // m_value run
    KIND_MODEL,
    KIND_MODEL_LIST,
    KIND_TEXT,
    KIND_TEXT_LIST,
    KIND_VALUE,
    KIND_VALUE_LIST,
    KIND_SPRITE,
    KIND_SPRITE_LIST
  };
  // When (m_phase; ScenePage::RunRules' a)
  enum {
    PHASE_FRAME,           // each frame the page is shown
    PHASE_CHANGE,          // the page change starts
    PHASE_CLOSING_FORWARD, // the page left starts closing, going forward
    PHASE_CLOSING_BACK,    // or back
    PHASE_OPENING_FORWARD, // the page starts opening, going forward
    PHASE_OPENING_BACK,    // or back
    PHASE_CLOSING,         // the page left starts closing (either way)
    PHASE_OPENING,         // the page starts opening (either way)
    PHASE_LIST_CHANGED     // a list's or a group's selection changed
  };

  char
      m_object[0x20]; // the object (or widget, KIND_WIDGET_STATE) it applies to
  Script *m_cond;     // 0x20: when, or none
  int m_sub; // 0x24: its sub-kind (3 hide, 4 show, 5 show if, 9-11 rotate, ...)
  int m_phase; // 0x28: PHASE_*
  int m_kind;  // 0x2C: KIND_*
  union {
    s8 m_arg[0x20]; // a sequence's, list's, variable's or sprite's name, or a
                    // number
    int m_argi;
  };
  Script *m_value; // 0x50
};

// An event of a page (0x34 bytes, ScenePage::m_events): a sequence it plays
struct PageEvent {
  // When it plays (m_type)
  enum {
    TYPE_OPEN_FORWARD = 1, // the page opened going forward (from m_name)
    TYPE_CLOSE_FORWARD,    // closed going forward (to m_name)
    TYPE_OPEN_BACK,        // and the same going back
    TYPE_CLOSE_BACK,
    TYPE_LIST // a list's selection (m_name the entry)
  };

  int m_type;      // TYPE_*
  s8 m_name[0x20]; // the other page's (or the list entry's)
  Script *m_cond;  // 0x24
  int m_back;      // 0x28: played backwards
  int m_cont;      // 0x2C: from where it is
  Seq *m_seq;      // 0x30
};

// A named list (a page's, or the scene's): 32-byte names or words
struct SceneList {
  SceneList *m_next;
  char m_name[0x20];
  union {
    u32 m_word; // all of it: its entries are 32-byte strings if bit 24 or 25 is
                // set
    struct {
      int m_count : 24; // how many entries
      unsigned m_hi : 8;
    } m_n;
  };
  union { // 0x28
    void *m_data;
    char (*m_names)[0x20]; // its 32-byte strings
    int *m_words;
  };
};

// What the code binds by name (Scene::m_bindings, chunk_70's): a page's open,
// close and start hooks; the widgets' actions; the pages' frame callbacks
// (%sHANDLE, %sDRAW, %sENDDRAW, %sDISP) and their data
struct SceneHook {
  char *m_name;
  void (*m_fn)(Scene *s, int forward); // forward: not going back a page
};
struct SceneAction {
  // Why it's called (m_fn's why)
  enum { WHY_FOCUSED, WHY_LEFT, WHY_PRESSED, WHY_STEPPED };

  char *m_name;
  void (*m_fn)(Scene *s, int why, Widget *w); // why: WHY_*
};
struct SceneCallback {
  char *m_name;
  void (*m_fn)(Scene *s);
};
struct SceneNamed {
  char *m_name;
  void *m_value;
};
struct SceneBindings {
  SceneHook *m_hooks;
  int m_hookCount;
  SceneAction *m_actions;
  int m_actionCount;
  SceneCallback *m_callbacks;
  int m_callbackCount;
  SceneNamed *m_data;
  int m_dataCount;

  // The binding named name into *out, if there is one (scene.cpp,
  // scene_bind.cpp)
  void FindHook(const char *name, SceneHook **out);
  void FindAction(const char *name, SceneAction **out) {
    int j;

    for (j = 0; j < m_actionCount; j++) {
      if (!stricmp(m_actions[j].m_name, name)) {
        *out = &m_actions[j];
        break;
      }
    }
  }
  void FindCallback(const char *name, SceneCallback **out);
  void FindData(const char *name, SceneNamed **out);
};

// What a page's layer mode sets the scene's layer from (ScenePage::m_layerSet):
// its scroll, the cells' size (modes 2 and 3), and four colours (indices into
// Scene::m_colours, or values)
struct SceneLayerSet {
  int m_speedX, m_speedY, m_cellW, m_cellH;
  int m_colour0, m_colour1, m_colour2, m_colour3;
};

// A page (0x74 bytes, Scene::m_pages)
struct ScenePage {
  char *m_name;
  char *m_seqName; // 0x04: a sequence of the scene's, started when it opens, or
                   // none
  s8 m_caller[0x20]; // 0x08: the name it was opened by (the widget's, or a
                     // list's entry)
  int m_fog; // 0x28: its fog's distance, or 0; below 0, its objects aren't
             // culled
  int m_ruleCount : 8;  // 0x2C
  int m_eventCount : 8; // 0x2D
  unsigned m_state : 8; // 0x2E: the scene's state while it's shown
                        // (Scene::STATE_SHOWN or STATE_TYPING)
  int m_flat : 2;       // its objects are flat (a level's 2D menu)
  unsigned : 2;         // bits nothing reads
  int m_views
      : 2; // the players' views but one: (m_views + 1) * 3 widget groups
  unsigned : 2;
  unsigned m_callerFromList
      : 4;               // 0x30: its caller's name taken from the widget's list
  unsigned m_layer : 4;  // the layer's mode (Scene::m_layer)
  unsigned m_noBack : 1; // no back button (Scene::FLAG_NO_BACK)
  unsigned m_30_9
      : 1; // its back button's text is the scene's m_backText, not m_title
  unsigned m_title : 16; // its title's text id
  unsigned : 6;
  SceneLayerSet *m_layerSet; // 0x34
  CobjetList *m_objects;     // 0x38
  PageRule *m_rules;         // 0x3C
  PageEvent *m_events;       // 0x40
  Scene *m_scene;            // 0x44
  SceneList *m_lists;        // 0x48
  WidgetGroup *m_groups;     // 0x4C: (m_views + 1) * 3
  SeqSet m_seqs;             // 0x50
  void *m_data;              // 0x60: bound by its name (SceneBindings::m_data)
  void (*m_onHandle)(Scene *s);  // 0x64: each frame
  void (*m_onDraw)(Scene *s);    // before its objects are drawn
  void (*m_onEndDraw)(Scene *s); // after
  void (*m_onDisp)(Scene *s);    // 0x70

  // chunk_20: a page's rules, widgets and lists
  void ShowSteppers(Scene *s);
  CobjetText *ObjectText(const char *name);
  void RuleRotate(PageRule *r, Cobjet *o);
  void RunRules(int phase);
  void SetSprite(Cobjet *o, int id);
  void SetSpriteNamed(const char *name, int id);
  Widget *FindWidget(const char *name);
  int WidgetTextSelect(const char *name, int select, int save);
  SceneList *FindList(const char *name);
  void GroupsInit();
  PageEvent *FindEvent(int kind, const s8 *name);
  PageEvent *FindEventSeq(const char *name);
  WidgetList *GroupShow(int group, int mode, int keepFocused, int initFocus,
                        int focus, int force);
  WidgetList *GroupList(int group, int player);
  // Its counts' and flags' word at 0x2C, as chunk_20 reads it, shifting it
  // itself: there a test of m_flat compiles to a mask, and the original shifts
  u32 Bits() { return ((u32 *)&m_fog)[1]; }
  // Its layer's mode, as an int (Scene::Frame tests it so)
  int Layer() { return m_layer; }

private:
  // RunRules' text of an object (scenepage.cpp)
  inline CobjetText *TextOf(Cobjet *e, u32 f, u32 g);
};

// A colour of the layer: its word (a GPU packet's) or its bytes
union SceneLayerColour {
  int w;
  u8 c[4];
};

// SceneLayer::m_blend's bits: the tiles' blending (their pages' mode), and
// the tiles drawn semi-transparent
#define SCENE_LAYER_BLEND_TILES 3
#define SCENE_LAYER_BLEND_SEMI_TRANSPARENT 4
// A scene layer's sizes
#define SCENE_LAYER_TILE_COUNT 4     // the tiles, 2 by 2 (m_tiles)
#define SCENE_LAYER_COLOUR_COUNT 4   // the colours, 2 by 2 cells (m_colours)
#define SCENE_LAYER_TILE_SIZE 64     // a tile's width and height, in pixels
#define SCENE_LAYER_TILES_ACROSS 10  // the tiles drawn across the screen
#define SCENE_LAYER_TILES_DOWN 6     // and down
#define SCENE_LAYER_GRID_WIDTH 0x200 // the area the grid of colours covers
#define SCENE_LAYER_GRID_HEIGHT 0x100

// The scene's layer behind it (0x70 bytes; chunk_61c's functions): four tiled
// images scrolled (mode 1), or a grid of quads in four colours faded from one
// set to another (2 and 3), and the scroll
struct SceneLayer {
  // What it shows (m_mode)
  enum {
    MODE_OFF,
    MODE_TILES,          // the four tiled images
    MODE_COLOURS,        // the grid of colours
    MODE_COLOURS_UNDRAWN // the colours faded and scrolled, not drawn
  };

  int m_mode;   // what it shows (MODE_*)
  int m_screen; // the screen it is drawn on (selected through the display's
                // fifteenth virtual first)
  int m_speedX, m_speedY;
  int m_scrollX, m_scrollY; // 0x10
  int m_cellW, m_cellH;     // 0x18: the colours' grid
  u8 m_tint[4];             // 0x20: the tiles' colour
  SceneLayerColour m_colours[SCENE_LAYER_COLOUR_COUNT];
  SceneLayerColour
      m_from[SCENE_LAYER_COLOUR_COUNT]; // 0x34: the colours faded from
                                        // (chunk_69's flash sets them)
  SceneLayerColour m_to[SCENE_LAYER_COLOUR_COUNT]; // 0x44: and to
  int m_fadeTime;                                  // 0x54: how long
  union {
    int m_fade;       // 0x58: how far, 16.16
    short m_fadeH[2]; // [1]: its whole part
  };
  int m_blend;                         // 0x5C: BLEND_* bits
  int m_tiles[SCENE_LAYER_TILE_COUNT]; // 0x60: the tiles' images (where in
                                       // VRAM, a VrmTexture, chunk_61c)

  // chunk_21: the scene's frame, its pages and its history
  // chunk_61c: the layer. Its four tiles' images (MODE_TILES)
  void SetTiles(int topLeft, int topRight, int bottomLeft, int bottomRight);
  // Its mode and four colours
  void SetColours(int mode, int *topLeft, int *topRight, int *bottomLeft,
                  int *bottomRight);
  // A fade from its colours to these started (m_fadeTime and m_fade set by the
  // caller)
  void FadeTo(int *topLeft, int *topRight, int *bottomLeft, int *bottomRight);
  // Drawn: the tiles 5 by 3 around the scroll, or the grid of colours
  void Draw();
  // A frame: the colours faded, the scroll moved and wrapped
  void Update();
  // The colours faded a frame's step towards m_to
  void Fade();
};

// A player's context for its keys' handlers (Scene::m_players)
struct ScenePlayer {
  int m_bit; // 1 or 2 (a widget list's players are a mask of these)
  Scene *m_scene;
};
// A key handler: the pad layer's event, the module the scene is the menu of,
// and the player's context
typedef void (*SceneKeyFn)(Ev *ev, CModule *module, ScenePlayer *p);
// A player's key handlers (0x98 bytes, Scene::m_keys): the pad layer's
// handler for a port (input.h's InputHandler, its layout), its callbacks
// typed with the module the layer calls them with (CModule::m_padHandlers is
// the module's two) and the player (InputHandler::user)
struct SceneKeys {
  ScenePlayer *m_player; // 0x00: passed to each handler
  SceneKeyFn m_padType;  // 0x04: called when the pad's type changes
  SceneKeyFn m_digital[INPUT_DIGITAL_KEYS]; // 0x08: by button, digital pad
  SceneKeyFn m_analog[INPUT_ANALOG_KEYS];   // 0x44: the same, analog pad
  SceneKeyFn m_axes[INPUT_AXES];            // 0x84: an analog pad's sticks
  SceneKeyFn m_analogAny; // 0x94: any of an analog pad's buttons
};

// Where the scene starts (Scene::m_starts): the first whose condition holds
// gives the page shown and the history
struct SceneStart {
  int m_depth; // the history's, plus one
  Script *m_cond;
  ScenePage *m_page;
  ScenePage **m_history;
};

// The modules' sound tables' sizes (Scene::m_sounds, m_eventSounds)
#define SCENE_SOUND_COUNT 21
#define SCENE_EVENT_SOUND_COUNT 9

// The scene (at least 0xAC0 bytes)
// Scene::PlaySound's sounds: a widget's sound is an index into m_sounds, or
// SCENE_SOUND_OF_EVENT for the event's (m_eventSounds); a table's entry is the
// sound's id, or SCENE_SOUND_NONE
#define SCENE_SOUND_OF_EVENT (-1)
#define SCENE_SOUND_NONE (-1)
// Scene::m_timeLimit: none
#define SCENE_NO_TIME_LIMIT (-1)

// Typing (Scene::KeyUp, KeyDown): a held key repeats after
// SCENE_REPEAT_DELAY ms, then every SCENE_REPEAT_RATE ms
#define SCENE_REPEAT_DELAY 800
#define SCENE_REPEAT_RATE 100

struct Scene {
  // Where it is in showing its pages (m_state, and ScenePage::m_state)
  enum {
    STATE_SHOWN,     // the page shown, its widgets used
    STATE_CLOSING,   // the page left (m_prev) running its closing sequences
    STATE_OPENING,   // the new page running its opening sequences
    STATE_OPENED,    // the module set its keys: the change ends next frame
    STATE_OPEN_DONE, // the sequences ended; the module sets its keys and
                     // STATE_OPENED
    STATE_TYPING,    // a text typed in (WidgetText)
    STATE_LEFT,      // the scene left (FLAG_LEAVE)
    STATE_TIMED_OUT  // its time limit ran out (FLAG_TIMED_OUT)
  };
  // The keys SetKey sets a handler for: KEY_MENU every direction, press and
  // back; KEY_ANY any button (the pad layer's analog "any")
  enum {
    KEY_MENU,
    KEY_UP,
    KEY_DOWN,
    KEY_RIGHT,
    KEY_LEFT,
    KEY_PRESS,
    KEY_BACK,
    KEY_OPTION = 12, // the in-race menu's (CModuleGameMenu's OptionKey)
    KEY_ANY = 21
  };
  // The pad layer's events (Ev::value)
  enum { EV_RELEASED = 0, EV_HELD = 0xFE, EV_PRESSED = 0xFF };
  // m_flags' bits
  enum {
    FLAG_BACK_ONE = 1,        // back one page (BackOne): the variables restored
    FLAG_BACK_JUMP = 2,       // back some pages (Back): not kept in the history
    FLAG_LEAVE = 4,           // the scene to be left
    FLAG_TIMED_OUT = 8,       // its time limit ran out
    FLAG_FREED = 0x10,        // Free done
    FLAG_OPEN_SEQ = 0x20,     // the page's opening event's sequence started
    FLAG_BUTTONS = 0x40,      // the buttons drawn
    FLAG_WAIT_RELEASE = 0x80, // the keys ignored until released (nothing in
                              // the code sets it)
    FLAG_PAGE_ASKED = 0x100,  // a page change asked for (by the script)
    FLAG_NO_BACK = 0x200      // no back button (ScenePage::m_noBack)
  };

  u8 m_pad00[4];     // nothing reads these
  int m_inputEvents; // the module's pad events this frame
                     // (CModule::m_padEvents): any restarts the time limit's
                     // clock
  int m_screen;      // 0x08: the screen it's drawn to
  int m_fog;         // 0x0C: the fog's distance
  // While typing (STATE_TYPING), a key held up or down: how long since it was
  // pressed (its letter repeats once 800 ms have passed), then the time to the
  // next step
  int m_holdTime;   // 0x10
  int m_repeatTime; // 0x14: steps every 100 ms
  int m_okText;     // 0x18: text ids: the OK button's,
  int m_nextText;   // 0x1C: the next one's (shown when a list has the focus)
  int m_backText;   // 0x20: and the back button's (unless the page has its own)
  u8 m_pad24[0x14];
  Frustum *m_frustum;       // 0x38: its view frustum (made by Scene::Init)
  ScenePlayer m_players[2]; // 0x3C
  u8 m_pad4C[0x10];
  SceneBindings *m_bindings; // 0x5C
  CobjetList *m_overlay;     // 0x60: objects drawn over the page's
  SeqSet m_seqs;             // 0x64
  ScriptVars m_vars;         // 0x74: its script's variables and functions
  void *m_images[10]; // 0x90: the buttons' images (m_image picks the OK one)
  void *m_font;       // 0xB8
  int m_secondFont;   // the menu's second font (an image), only written
  int *m_language;    // the settings' language, only written
  int m_buttonBand;   // 0xC4: a band drawn under the buttons
  int m_okX;          // 0xC8: the buttons' x's
  int m_backX;        // 0xCC
  int m_nextX;        // 0xD0
  int m_buttonY;      // 0xD4: and their y
  SceneLayer m_layer; // 0xD8
  int *m_colours;     // 0x148: a table of colours (SceneLayerSet's indices)
  int m_colourCount;  // 0x14C: its size
  int m_light;        // 0x150: a light's index, or -1
  u8 m_pad154[8];
  int *m_sounds;      // 0x15C: by a widget's sound (Scene::PlaySound)
  int *m_eventSounds; // 0x160: by the event, for a widget's sound of -1
  int m_pageSound;    // 0x164: the page opened's (from the widget pressed)
  int m_backSound;    // 0x168: going back's
  SceneList *m_lists; // 0x16C
  int m_timeLimit;    // 0x170: or SCENE_NO_TIME_LIMIT
  int m_time;         // 0x174
  int m_image;        // 0x178: which of m_images is the OK button's
  u8 m_pad17C[0x8F4];
  int m_pageCount; // 0xA70
  u8 m_padA74[8];
  ScenePage *m_pages;    // 0xA7C
  ScenePage *m_page;     // 0xA80: the current one
  ScenePage *m_prev;     // 0xA84: the one being left, while m_state is
                         // STATE_CLOSING or STATE_OPEN_DONE
  ScenePage **m_history; // 0xA88
  int m_depth;           // 0xA8C: how many pages in it
  int m_state; // 0xA90: STATE_* (the keys' handlers also test an 8, which
               // nothing sets)
  int m_flags; // 0xA94: FLAG_*
  // The script's variables (Scene::SetState): a buffer of two words, the menu's
  // own (m_localWords of them, at m_varBuf + 8), then the shared ones, copied
  // from m_sharedSrc (the menus' GameSettings) and saved back to it by
  // Scene::SaveState
  int *m_shared; // 0xA98: in m_varBuf, after m_localWords + 2 words
  u8 *m_varBuf;  // 0xA9C
  u8 m_padAA0[4];
  u8 *m_varSaved;   // 0xAA4: m_varBuf's copy as the page opened (back restores
                    // it)
  int *m_sharedSrc; // 0xAA8
  unsigned int m_sharedWords; // 0xAAC
  unsigned int m_localWords;  // 0xAB0
  int m_startCount;           // 0xAB4
  SceneStart *m_starts;       // 0xAB8
  SceneKeys *m_keys;          // 0xABC: the players'

  // Its methods. chunk_20: empty, the modules call it once their scene is set
  // up (chunks 24, 27); its set-up and start
  void SetupEnd();
  void Init(SceneKeys *keys, SceneBindings *b, int *src, unsigned int size,
            int reuse);
  void Begin(int *src, unsigned int size, int c);
  // chunk_21: the scene's frame, its pages and its history
  void SetState(int *src, unsigned int size, unsigned int size2, int reuse,
                int copy);
  void Free(int a, int copy);
  void SaveState();
  SceneList *FindList(const char *name);
  void Draw(int display);
  void SetLayer(int mode, SceneLayerSet *set);
  void Frame();
  ScenePage *FindPage(const char *name);
  ScenePage *OpenPage(const char *name, int dec);
  ScenePage *SetPage(ScenePage *p, int dec);
  void Back(int n);
  void ClearHistory();
  void PushHistory();
  void BackOne();
  void Press(WidgetList *l);
  void BackKey(WidgetList *l);
  // chunk_22: the keys' handlers and the buttons drawn; the handler called
  // when the player's pad type changes (chunk_68b's settings page)
  void KeysInit();
  void SetButtonImage();
  void DrawButtons();
  void SetPadTypeKey(int player, SceneKeyFn handler);
  void SetKey(int key, int player, SceneKeyFn handler);
  int GetKey(int key, int player);
  // chunk_22b, chunk_23
  void BindPages();
  void ResolveObjects();
  void BindScript();
  void PlaySound(int event, int sound);

  // Back to STATE_SHOWN, no page being left, and the page change's and
  // leaving's flags off (gamemenu.cpp, CModuleGameMenu::Frame)
  inline void Reset();

  // The page shown: the one being left while the change runs (STATE_CLOSING
  // and STATE_OPEN_DONE)
  ScenePage *View() {
    ScenePage *v;

    if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
      v = m_prev;
    } else {
      v = m_page;
    }
    return v;
  }

  // A page's display hook (CModuleMenu gives it to the menus' pages without
  // one of their own)
  static int Disp(Scene *s);
  // A hook's name from fmt and an item's (scene.cpp's inline)
  static inline char *HookName(const char *fmt, const char *item);
  // The script's functions (ScriptFn, set by BindScript; ctx is the scene)
  static int ScriptPageDLInt(void *ctx, int *sp, int n);
  static int ScriptIf(void *ctx, int *sp, int n);
  static int ScriptChangePage(void *ctx, int *sp, int n);
  static int ScriptCondChangePage(void *ctx, int *sp, int n);
  static int ScriptGoBackPage(void *ctx, int *sp, int n);
  static int ScriptEndMenu(void *ctx, int *sp, int n);
  static int ScriptPlaySnd(void *ctx, int *sp, int n);
  static int ScriptCondPlaySnd(void *ctx, int *sp, int n);
  // The keys' handlers (SceneKeyFn, set by KeysInit)
  static void KeyClear(Ev *ev, CModule *module, ScenePlayer *p);
  static void KeyPress(Ev *ev, CModule *module, ScenePlayer *p);
  static void KeyBack(Ev *ev, CModule *module, ScenePlayer *p);
  static void KeyLeft(Ev *ev, CModule *module, ScenePlayer *p);
  static void KeyRight(Ev *ev, CModule *module, ScenePlayer *p);
  static void KeyUp(Ev *ev, CModule *module, ScenePlayer *p);
  static void KeyDown(Ev *ev, CModule *module, ScenePlayer *p);
};

// The script's names of its functions EndMenu and GoBack (chunk_18)
extern char gEndMenuName[], gGoBackName[];

// chunk_22b, chunk_23

#endif
