#ifndef LANGIMG_MODULE_H
#define LANGIMG_MODULE_H

#include "common.h"
#include "langimg/gamestate.h"
#include "langimg/memcard.h"
#include <stdarg.h>

// The modules (chunks 23-27): CModule, their base (chunk_23), and the game's
// modules on it (CModuleGameMenu, CModuleMenu, CModuleMr3). The names are
// the game's: each constructor names its object after its class (CModule's
// default name is "CModule"), and the class table lists them.
//
// Their virtual functions are GCC's: the vtable pointer at 0x68, after
// CModule's data, and each class's vtable written in the file that defines
// its first virtual function that isn't inline (docs/decomp.md, "Vtables").
//
// A module is on display m_display (gDisplayTable's index, display.h), or
// none (-1). Each frame (chunk_26) a module that's m_active gets its Frame,
// and one that's m_visible on the display its Draw; the display then shows
// the frame.
//
// chunk_26 makes them by kind, all three on CModuleKeep: 0x10 CModuleMr3
// (0xD0C bytes, the race's: mr3.h), 0x11 CModuleMenu (0xD4) and 0x12
// CModuleGameMenu (0x174): Create and Start, given the message's argument (a
// module whose Create returns 0 is deleted); Draw and Frame; Stop and Destroy
// before it's deleted; DisplayOn and DisplayOff when it's put on a display
// and taken off (CModule::SetDisplay, CModule::ClearDisplay); Attach and
// Detach, its display's layout set and undone (DisplayOn calls Attach, and
// CModuleMenu::Attach hooks the scene to the display); SetActive, SetVisible
// and TakeInput. CModuleGameMenu adds InitScene, CModuleMr3 SetupRace and
// FreeBikes.

struct ScenePage;
struct CobjetList; // cobjet.h
struct Race;
struct MenuEntry;
struct CModuleMr3;

// The flags at 0x00, as signed 1-bit fields (chunk_26 tests them with sll,
// bgez)
struct CModuleFlags {
  int m_active : 1;  // bit 0: its Frame called each frame
  int m_visible : 1; // bit 1: drawn (its Draw)
  int m_input : 1; // m_padEvents read from m_padHandlers (InputPoll) while set
  // The input passed on (chunk_26): CModule::TakeInput asks for it
  // (m_inputAsked, m_inputOn) and numbers the module; the latest asker (the
  // highest m_id) is m_inputLatest, and once no button is held its m_input
  // becomes m_inputOn and every ask is cleared
  int m_inputLatest : 1;
  int m_inputAsked : 1;
  int m_inputOn : 1;
  int : 1; // a bit nothing reads
  int m_firstFrame
      : 1; // set when made and started, cleared after its first Frame
};

#define CMODULE_FIRST_FRAME_SHIFT 7 // CModule::FLAG_FIRST_FRAME's bit

// The base (0x6C bytes: its data, then the vtable pointer GCC puts after it)
struct CModule {
  // The kinds the runner makes (m_kind, ModuleMsg::WHAT_CREATE's)
  enum {
    KIND_MR3 = 0x10, // the race (CModuleMr3)
    KIND_MENU,       // the menus (CModuleMenu)
    KIND_GAME_MENU,  // the in-race menu (CModuleGameMenu)
    KIND_ANY         // ModuleRunner::Find and RemoveKind: every kind
  };
  // The flags' bits (m_flags, CModuleFlags; ModuleMsg::m_moduleFlags)
  enum {
    FLAG_ACTIVE = 1,
    FLAG_VISIBLE = 2,
    FLAG_INPUT = 4,
    FLAG_FIRST_FRAME = 0x80 // m_firstFrame
  };
  // The sub-kinds order the runner's list (m_sub, 0 to 4)
  enum {
    SUB_LAST = 4, // the last (ModuleRunner::Add puts SUB_ANY here)
    SUB_ANY       // ModuleRunner::Find: every sub-kind
  };
  enum {
    LIFE_FOREVER = -1, // m_life: it lasts until it's removed
    NO_DISPLAY = -1,   // m_display: on none
    NAME_LENGTH = 0x40 // m_name's size
  };

  CModule();
  virtual ~CModule();
  union {
    int m_flags; // the raw word behind the named views (bit 7 set as it starts)
    u8 m_flagsByte; // its low byte (bit 7 is m_firstFrame)
    CModuleFlags m_f;
  };
  int m_frames; // 0x04: frames run (CModule::Frame); the HUD items shown by its
                // bits (hud.h, m_mask)
  int m_start;  // 0x08: when it started
  int m_life;   // 0x0C: how long it lasts, or LIFE_FOREVER
  int m_kind;   // 0x10: KIND_*
  int m_sub;    // 0x14: its sub-kind
  int m_display;            // 0x18: the display it's on, or NO_DISPLAY
  char m_name[NAME_LENGTH]; // 0x1C
  int m_id; // 0x5C: numbered by CModule::TakeInput (the runner's m_nextId)
  void *m_padHandlers; // 0x60: its pad handlers (InputPoll)
  int m_padEvents;     // the events InputPoll returned this frame

  // Made and started, given the message's argument (ModuleMsg's m_arg: the
  // display first, then what the kind takes, Mr3RaceArgs for the race): a
  // module whose Create returns 0 is deleted
  virtual int Create(int *args);
  virtual int Start(int *args);
  virtual int Draw();  // each frame while m_visible
  virtual int Frame(); // each frame while m_active: m_frames counted
  virtual void Stop(); // before it's deleted
  virtual void Destroy();
  // Never called in the game, named from their bodies only (docs/decomp.md,
  // "What stays"): the first five return 1 in every class, IsGameMenu 0 but in
  // the game menu, Busy 0 in every class; the last three do nothing
  // (CModuleMr3's Ignore too)
  virtual int Ready();
  virtual int Allowed();
  virtual int Accepted();
  virtual int Valid();
  virtual int Enabled();
  virtual int IsGameMenu();
  virtual int Busy();
  virtual void Ignore();
  virtual void Skip();
  virtual void Pass();
  // Put on its display and taken off (CModule::SetDisplay,
  // CModule::ClearDisplay); its display's layout set (DisplayOn's f: 1) and
  // undone
  virtual int DisplayOn();
  virtual int DisplayOff();
  virtual int Attach(int newLayout);
  virtual int Detach();
  virtual void SetActive(int on);
  virtual void SetVisible(int on);
  virtual void TakeInput(int on);

  void SetName(const char *name);
  int SetDisplay(int display);
  int ClearDisplay();
};

// chunk_24's class on CModule (no name is known): it keeps its own copies of
// five globals (the models' among them) and puts them back when it runs. It
// declares no destructor: GCC's own (which doesn't store the vtable pointer)
// ends its file (modulekeep.cpp), after the vtable's other functions
struct CModuleKeep : CModule {
  CModuleKeep();
  struct SeqSet *m_seqs;       // its sequences (seq.h; chunks 32, 34, 36c)
  struct CanimTable *m_anims;  // gCobjetAnims's (canim.h)
  CobjetList *m_objects;       // its objects (gFarScaledObjects while it runs)
  struct ModelTable *m_models; // gModels' (cobjet.h)
  // gLevelRoot3's and gLevelRoot4's: the level file's roots 3 and 4 (in a
  // race's file 16 zero bytes, then the level's folder path twice and a table
  // of short points), which nothing reads
  int m_levelRoot3;
  int m_levelRoot4;

  // Each but Create and Start first puts its five globals back
  int Create(int *args); // they're cleared, then CModule::Create
  int Start(int *args);  // they're cleared, then CModule::Start
  int Draw();
  int Frame(); // m_frames counted
  void Stop();
  void Destroy(); // then CModule::Destroy
  int Detach();
  // The layout of its display set (display.h's DisplayBase::SetLayout)
  int SetLayoutV(int force, int mode, va_list ap);
  int SetLayout(int force, int mode, ...);
};

// The scene a module shows (chunks 19-23's, made from a file: its items,
// views and scripts: scene.h)
struct Scene;
struct Ev;          // input.h
struct ScenePlayer; // scene.h

struct CModuleGameMenu;

// A key's flags: GameMenuKeys::Add sets them as bit-fields,
// CModuleGameMenu::Frame tests them as a word
struct GameMenuKeyBits {
  u32 m_a : 2;
  u32 m_b : 2;
  u32 m_c : 2;
  u32 m_d : 2;
  int m_e : 2; // on
  u32 m_f : 2;
  int m_key : 20;
};

// GameMenuKey::m_word's key number (m_bits.m_key): its bits and shift
#define GAME_MENU_KEY_MASK (~0xFFF)
#define GAME_MENU_KEY_SHIFT 12

// What a key starts (GameMenuKeys' m_keys, by m_found)
struct GameMenuKey {
  // m_word's 2-bit fields (GameMenuKeyBits), as masks
  enum {
    FLAG_MUSIC = 3,          // m_a: m_sound played as its page opens (-1: the
                             // music stopped)
    FLAG_UNTIL_MUSIC = 0x30, // m_c: over when the music ends
    FLAG_TIMED = 0xC0,       // m_d: over after m_length
    FLAG_ON = 0x300,         // m_e
    FLAG_SOUNDS_OFF = 0xC00  // m_f: the race's sounds stopped as it opens
  };
  // The keys (m_key): the end of the race's pages, in the order they're
  // shown (CModuleMr3's, raceplaces.cpp)
  enum {
    KEY_EMPTY = 1, // Score_empty
    KEY_RESULTS,   // Score_results
    KEY_END_RACE,  // Score_EndRace
    KEY_CHAMP,     // Score_Champ
    KEY_TOP5       // Score_Top5
  };

  ScenePage *m_page; // the page it opens, or 0
  int m_length;      // how long it lasts (m_timeLeft starts at it), or -1
  int m_timeLeft;    // the time left
  int m_sound;       // a sound, or -1
  union {
    int m_word; // flags
    GameMenuKeyBits m_bits;
  };
};

// The game menu's keys (0x90 bytes, CModuleGameMenu + 0xA8; chunk_24)
struct GameMenuKeys {
  // The keys the race's end adds (GameMenuKeyBits::m_key; CModuleMr3::
  // RaceReset), by the scene's page each opens
  enum {
    KEY_EMPTY = 1, // "Score_empty"
    KEY_RESULTS,   // "Score_results"
    KEY_END_RACE,  // "Score_EndRace"
    KEY_CHAMP,     // "Score_Champ"
    KEY_TOP5       // "Score_Top5"
  };

  int m_loopTo;    // once the key m_loopAfter is reached, the next is found
                   // from this one (GameMenuKeys::FindNext), or -1
  int m_loopAfter; // or -1
  GameMenuKey m_keys[6];
  int m_count;              // 0x80
  int m_current;            // 0x84: the key of the scene's page, or -1
  int m_found;              // 0x88: the one found next, or -1
  CModuleGameMenu *m_owner; // 0x8C

  // The game menu's keys (chunk_24)
  void Init();
  int Add(int key, ScenePage *a, int f, int b, int c, int x, int y, int z);
  int FindFrom(int i);
  int FindNext();
  int FindCurrent();
  GameMenuKey *Current();
  GameMenuKey *Find(int key);
};

// The pause menu's script variables (14 words at its scene's m_varBuf + 8):
// what was chosen, read by CModuleGameMenu::Frame. Named as the level file's
// menu (root 41) names them, after its first two (_CurALSelect,
// _CurALUnSelect): its buttons set them (tools/menu_script.py)
struct GameMenuVars {
  int m_restart;       // the race restarted
  int m_restartReplay; // (no button of the game sets it)
  int m_retry;         // restarted, the retries counted (gGameRetries)
  int m_resume;        // the race resumed
  int m_exit;          // quit to the menus
  int m_retire;        // quit, the race given up
  int m_replay;        // the race's replay played
  int m_next;          // quit, to the next race
  int m_playBonus;
  int m_gestionMoto;  // copied to gGestionMoto each frame
  int m_option;       // the options' page opened
  int m_previousMenu; // back to the page kept (m_keptPage)
  int m_changeTrack;  // quit, to choose another track
  int m_test;         // while set, the others aren't acted on
};
// The pause menu's variables' buffer (Scene::m_varBuf): two words, its own,
// then the shared ones (the sound's settings, copied from gGameSound)
struct GameMenuVarBuf {
  int m_pad00[2]; // the scene's two words: nothing reads them through this
  GameMenuVars m_menu;
  SoundSettings m_sound; // 0x40
};

#define GAME_MENU_SCREEN 9       // the display's screen its scene is drawn on
#define GAME_MENU_RESULT_LINES 5 // the results pages' lines (f_name1-f_name5)
#define GAME_MENU_RESUME_WAIT 10 // m_resumeWait's frames after a resume
#define GAME_MENU_KEYS_DELAY 10  // m_keysDelay's frames
#define GAME_MENU_MAX_RETRIES 3  // QA_ELIMINATED's RETRY off from these

// The game menu's module (CModuleGameMenu, 0x174 bytes, kind 0x12: chunks
// 23-25)
struct CModuleGameMenu : CModuleKeep {
  CModuleGameMenu();
  ~CModuleGameMenu();
  u8 m_pad84[0x18];
  void *m_camera;        // Camera::Camera's (0x194 bytes)
  Scene *m_scene;        // 0xA0: the in-game menu (the level file's root 41)
  ScenePage *m_keptPage; // the page a replay was started from
  GameMenuKeys m_keys;   // 0xA8
  CModuleMr3 *m_mr3;     // the race's module
  // What's shown (m_shown)
  enum {
    SHOWN_NONE,
    SHOWN_MENU,    // a menu (OpenMenu)
    SHOWN_CAPTION, // a caption (ShowCaption)
    SHOWN_KEYS     // the keys' pages
  };

  int m_shown;         // 0x13C: SHOWN_*
  s8 m_resumePending;  // resumes the race like m_resume: tested and cleared,
                       // never set
  s8 m_captionFill;    // the caption's page to fill: 1 each frame, -1 once
  int *m_bikeSprites;  // the bikes' sprites, by bike (the results' pages)
  int m_captionArg;    // the caption's argument (an entry, the laps, a gap)
  int m_settings;      // the scene's shared word (gGameSettingsSmall's copy)
  int m_captionTime;   // the caption's time left (ms), or -1
  int m_captionShown;  // when the last caption was shown, or -1
  int m_captionSprite; // the caption's page shows the player's bike's sprite
  int m_drawScene;     // the scene is drawn (set by the first frame)
  // The options' keys (key 12 of the scene): cleared
  // (CModuleGameMenu::ClearKeys), then set again m_keysDelay frames after the
  // scene opens, m_keysToSet of them
  int m_keysCleared;
  int m_keysToSet;
  int m_keysDelay; // or -1
  int m_keysSet;
  int m_resumeWait; // frames after a resume (10, counted down by the race)

  int DisplayOff();
  void HideEntry(struct ScenePage *h, const char *name);
  void ShowEntry(struct ScenePage *h, const char *name);
  void Stop();
  void ClearKeys(int a);
  void SetMr3TextNamed(struct ScenePage *h, const char *name, int x);
  MenuEntry *SetTextNamed(struct ScenePage *h, const char *name,
                          const char *fmt, ...);
  int DisplayOn();
  MenuEntry *SetMr3Text(struct ScenePage *h, MenuEntry *e, int x);
  void Destroy();
  MenuEntry *SetListText(struct ScenePage *h, const char *name, unsigned int k);
  // Its own virtual function (after CModule's): the scene set up for its
  // display (Start calls it)
  virtual int InitScene(int *args);
  int Start(int *args);
  void SetupScene();
  void LoadFonts();
  MenuEntry *SetText(struct ScenePage *d, MenuEntry *e, const char *fmt, ...);
  MenuEntry *EntryFormatV(struct ScenePage *d, MenuEntry *e, const char *fmt,
                          va_list ap);
  void FreeScene();
  int Create(int *args);
  int IsGameMenu();          // 1
  int Attach(int newLayout); // 1
  int Detach();              // 1
  int Draw();
  int Frame();
  void ShowResults(struct Race *r);
  void FillScore(struct Race *r);
  void FillResults(struct Race *r, struct ScenePage *d);
  void FillEndRace(struct Race *r, struct ScenePage *d);
  void FillTop5(struct Race *r, struct ScenePage *d);
  void FillChamp(struct Race *r, struct ScenePage *d);
  void OpenPage(const char *name, int idx);
  // CModuleGameMenu::OpenPage, then the race's sounds stopped; its callers
  // (chunks 36c, 38) pass a fourth argument, 0, it doesn't read
  void OpenMenu(const char *name, int idx, int unused);
  void ShowCaption(const char *name, int x, int y, int e, int force, int g);
  void FillResultPages(struct Race *r);
  // The in-game options' scene bindings (gOptionBindings, menupages.cpp)
  // made, and freed
  static void BindingsInit(void);
  static void BindingsFree(void);
  // Its key 12 handler (a SceneKeyFn: scene.h), and qsort's comparison of two
  // riders' total times (FillResultPages)
  static void OptionKey(Ev *ev, CModule *module, ScenePlayer *p);
  static int CompareTotals(const void *a, const void *b);
};

// Attach: the heap left over once the packets' buffers have half the rest
#define MENU_HEAP_KEPT 0x8000
// The demos (gDemoTracks, gDemoTimes; gGameState.m_demoIndex)
#define MENU_DEMO_COUNT 3

// The menu's module (CModuleMenu, 0xD4 bytes, kind 0x11: chunks 26-27)
struct CModuleMenu : CModuleKeep {
  CModuleMenu();
  ~CModuleMenu();
  u8 m_pad84[0x18];
  u8 m_texts[4];  // a word its script sets: the menus' texts (gTexts)
  void *m_camera; // Camera::Camera's (0x194 bytes): the screen's camera
  Scene *m_scene;
  void *m_script;   // its script's data (Sdf::Load's)
  int m_motors;     // the bikes' motors (a Motor array, by class and bike: the
                    // setups are copied from them; the menu file's root 6)
  int m_unreadRoot; // the menu file's root 5 (the level's root 33), never read
  int m_fresh;      // 1 when the menus start afresh, 0 back from a race
  int m_endCine;    // the end cinematic to play as the menus quit
  int m_endCineCheat;  // the START page's cheat key 9: the menus quit to the
                       // end cinematic once faded (m_endCine)
  CardIcon m_cardIcon; // 0xC0: the save files' icon (Card::Setup)
  // What Load loads (its flags: Start asks for both, one after the other)
  enum {
    LOAD_VRM = 1,  // the textures' bank (the menus' or the end's)
    LOAD_SCENE = 2 // the scene set up: its fonts, colours and light
  };

  // CModuleMenu's methods (chunk_27): its script and scene loaded (LOAD_*) and
  // set up; m_fresh set: 0 when the menus come
  // back from a race (the mode's results to show), 1 when they start afresh
  // (the memory card set up); back from a race (m_fresh clear): the settings
  // given to the scene, its page for what was raced opened. Then its virtual
  // functions (Start, DisplayOn/Off, Destroy, Draw, Frame, Attach, Detach) and
  // its quit
  void Load(int f);
  void SetupScene();
  void CheckRaceReturn();
  void ShowRaceResult();
  int Start(int *args);
  int DisplayOn();
  int DisplayOff();
  void Destroy();
  int Draw();
  int Frame();
  void Quit();
  int Attach(int newLayout);
  int Detach();
  // The main menus' scene bindings (gMenuBindings, menupages.cpp) made, and
  // freed
  static void BindingsInit(void);
  static void BindingsFree(void);
};

// The two globals CModuleKeep keeps copies of (m_levelRoot3, m_levelRoot4) with
// no other user known (chunk_68b defines them)
extern int gLevelRoot3, gLevelRoot4;

// The game menu's own (chunk_24): the entries of its scene's pages, found by
// name and given texts (CModuleGameMenu::SetTextNamed to
// CModuleGameMenu::HideEntry), and the results pages filled from the race
// What an entry plays
struct EntryData {
  int m_flags;
  int m_pad04; // nothing reads it
  union {
    short m_textId;
    u8 m_len; // 0x08: a text's room
  };
  char *m_text; // 0x0C: the entry's text buffer
};

// An entry found by name in an object list
struct MenuEntry {
  int m_pad00; // its name: nothing reads it through this
  union {
    int m_flagsWord; // its flags (Cobjet::FLAG_*) as a word
    struct {
      unsigned m_flags : 11;
    } m_bits;
  };
  u8 m_pad08[4];
  int m_colour; // its colour
  EntryData *m_data;
};

// The modules' runner (chunks 25-26), gMr3ModuleRunner: the list of the modules
// that run, sorted by their sub-kind, and the messages that make, start and
// delete them. Each frame (ModuleRunner::Frame) it ticks, runs the messages,
// stops the modules whose time is up, and calls the rest.

// The runner's classes are outside extern "C" (their destructors' member
// calls need it: docs/decomp.md, "C++ names")
#define MODULEMSG_NO_DELAY -1 // m_delay: run in the next pass

// A message (0x50 bytes; ModuleRunner::Post): free (m_free 1), or run in pass
// m_pass once its delay has passed
struct ModuleMsg {
  // What it does (m_what)
  enum {
    WHAT_NONE,        // nothing
    WHAT_DELETE,      // m_module stopped and deleted
    WHAT_CREATE,      // a module of m_kind made, for a slot or added
    WHAT_SET_DISPLAY, // m_module put on the display m_value
    WHAT_SET_SUB,     // m_module's sub-kind set to m_value
    WHAT_SET_LIFE,    // m_module's life set to m_value
    WHAT_SLOT_MADE,   // a slot's module made (counted, then WHAT_NONE)
    WHAT_SLOT_GONE,   // a slot's module deleted (counted, then WHAT_NONE)
    WHAT_SET_SLOTS    // the runner's slots set (m_slotsOwner, m_slotKinds)
  };

  int m_free;        // 1: free
  int m_delay;       // its delay, or MODULEMSG_NO_DELAY
  int m_postTime;    // when it was posted
  int m_what;        // what it does (WHAT_*)
  int m_pass;        // the pass it runs in
  CModule *m_module; // the module
  int m_kind;        // the kind to make
  int m_subKind;     // its sub-kind
  union {
    int *m_arg;  // its setup's argument (WHAT_CREATE)
    int m_value; // the display, sub-kind or life set (WHAT_SET_*)
  };
  int m_moduleFlags;
  struct ModuleSlotsOwner *m_slotsOwner; // the slots' owner (8)
  int m_slotCount;                       // how many of m_slotKinds
  int m_slotKinds[8];                    // the slots' kinds
  ModuleMsg();                           // free, no module flags
};

// A node of the modules' list
struct ModuleNode {
  ModuleNode *m_next;
  ModuleNode *m_prev;
  CModule *m_obj;
};

// What the slots tell: the modules made for them, and their arguments. Its
// vtable pointer follows its data (0x10)
struct ModuleSlotsOwner {
  int m_level; // the level file, as Sdf::Load loaded it (freed at the stop)
  CModule **m_modules; // the modules made, by slot
  int **m_args;        // their arguments
  int m_count;         // how many

  ModuleSlotsOwner() {
    m_level = 0;
    m_modules = 0;
    m_args = 0;
    m_count = 0;
  }
  // Each returns 1 here: called before the modules are added, once they're
  // added, before they're removed and after (ModuleRunner's)
  virtual int Load() { return 1; }
  virtual int Start() { return 1; }
  virtual int Stop() { return 1; }
  virtual int End() { return 1; }
};

// The race's slots owner (gMr3ModuleSlots, raceslots.cpp): Load the level
// loaded, Start its memory and views set up, Stop the music and race sounds
// stopped, End the views and VRM freed. The file's static initializer
// constructs it
struct RaceSlots : ModuleSlotsOwner {
  int Load();
  int Start();
  int Stop();
  int End();
};

// The slots: a kind each, and the module made for it
struct ModuleSlots {
  ModuleSlotsOwner *m_owner;
  int *m_kinds;        // the kinds
  CModule **m_modules; // the modules made
  int **m_args;        // their arguments
  int *m_passes;       // their passes
  int *m_flags;
  int m_count;    // how many
  ModuleSlots();  // empty
  ~ModuleSlots(); // its arrays freed
};

#define MODULERUNNER_TIME_UNSET                                                \
  -1 // m_time and m_startTime before the first tick

struct ModuleRunner {
  enum {
    MSG_COUNT = 8, // the messages (m_msgs)
    PASS_COUNT = 5 // the passes the messages run in (ModuleMsg::m_pass)
  };

  ModuleMsg m_msgs[MSG_COUNT];
  ModuleSlots m_slots; // 0x280
  int m_frames;        // frames run
  int m_nextId;        // the next module's m_id
  int m_frameTime;     // the frame's time
  int m_lastTime;      // the last frame's
  int m_time;          // the time
  int m_startTime;     // the first frame's
  ModuleNode *m_list;  // 0x2B4

  void Tick(int start);
  int RunMessages();
  int Frame();
  int Add(CModule *module, int sub, int life, int *args);
  CModule *Find(int kind, int sub);
  ModuleNode *Last();
  int Remove(CModule *module);
  int RemoveKind(int kind);
  int Start(CModule *module, int life, int *args);
  void SetSlots(ModuleSlotsOwner *owner, ...);
  void SetSlotsV(ModuleSlotsOwner *owner, int count, int *kinds);
  // The first free message of the eight, set up to run in the pass after the
  // delay (or -1): what's after what is what it does takes (ModuleMsg::WHAT_*)
  ModuleMsg *Post(int pass, int delay, int what, ...);
  // Its messages' and slots' constructors, then no time or list; the kind
  // 0x13 modules removed, then the slots' destructor
  ModuleRunner();
  ~ModuleRunner();
};

extern ModuleRunner gMr3ModuleRunner;
extern CModule *gModuleAdding; // the module being added or run

extern "C" {

// The pad layer's poll as the modules call it (lib/psyq/langimg/input/,
// pad2.h): the module's pad handlers (m_padHandlers) and the module, which the
// callbacks are passed; its events, nothing held, and every button released
// when the handlers change
int InputPoll(void *handlers, CModule *o);
int InputNoneHeld(void);
void InputReleaseAll(void *handlers, CModule *o);
}

#endif
