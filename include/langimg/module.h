#ifndef LANGIMG_MODULE_H
#define LANGIMG_MODULE_H

#include "common.h"
#include "langimg/memcard.h"
#include "langimg/vtable.h"
#include "stdarg.h"

// The modules (chunks 23-27): CModule, their base (chunk_23), and the game's
// modules on it (CModuleGameMenu, CModuleMenu, CModuleMr3). The names are
// the game's: each constructor names its object after its class (CModule's
// default name is "CModule"), and the class table lists them.
//
// Their functions are methods, their constructors and destructors real
// (#1471), but not their virtual functions: the vtable is a member (m_vtable,
// at 0x68 after CModule's fields, where GCC 2 puts it), each constructor and
// destructor stores it, and the vtables are VtEntry tables of the methods'
// addresses (docs/decomp.md, "Virtual functions").
//
// A module is on display m_display (gDisplayTable's index, display.h), or
// none (-1). Each frame (chunk_26) a module that's m_active gets its
// virtual call 5, and one that's m_visible on the display its call 4 (it
// draws); the display then shows the frame.
//
// chunk_26 makes them by kind, all three on CModuleKeep: 0x10 CModuleMr3
// (0xD0C bytes, the race's: mr3.h), 0x11 CModuleMenu (0xD4) and 0x12
// CModuleGameMenu (0x174). Their vtables have 24 entries (CModuleGameMenu's
// and CModuleMr3's add more), named <Class><What> (CModuleMenu::Frame): 1 the
// destructor; 2 Create and 3 Start, given the message's argument (a module
// that returns 0 is deleted); 4 Draw and 5 Frame; 6 Stop and 7 Destroy,
// before it's deleted; 18 DisplayOn and 19 DisplayOff, when it's put on a
// display and taken off (CModule::SetDisplay, CModule::ClearDisplay); 20 Attach
// and 21 Detach, its display's layout set and undone (18 calls 20, and
// CModuleMenu::Attach hooks the scene to the display); 22 and 23 SetActive and
// SetVisible; 24 CModule::TakeInput; CModuleGameMenu's 25 its scene set up.

struct ScenePage;
struct Race;
struct MenuEntry;
struct CModuleMr3;

// The flags at 0x00, as signed 1-bit fields (chunk_26 tests them with sll,
// bgez)
struct CModuleFlags {
  int m_active : 1;  // bit 0: called each frame (virtual call 5)
  int m_visible : 1; // bit 1: drawn (virtual call 4)
  int m_input : 1; // m_padEvents read from m_padHandlers (InputPoll) while set
  // The input passed on (chunk_26): CModule::TakeInput asks for it
  // (m_inputAsked, m_inputOn) and numbers the module; the latest asker (the
  // highest m_id) is m_inputLatest, and once no button is held its m_input
  // becomes m_inputOn and every ask is cleared
  int m_inputLatest : 1;
  int m_inputAsked : 1;
  int m_inputOn : 1;
  int m_b6 : 1;
  int m_b7 : 1; // set when made and started, cleared after its call 5
};

// The base (0x6C bytes)
struct CModule {
  CModule();
  ~CModule();
  union {
    int m_00; // the raw word behind the named views (bit 7 set as it starts)
    u8 m_00b; // its low byte (bit 7 is m_b7)
    CModuleFlags m_f;
  };
  int m_frames; // 0x04: frames run (CModule::Frame); the HUD items shown by its
                // bits (hud.h, m_mask)
  int m_start;  // 0x08: when it started
  int m_life;   // 0x0C: how long it lasts, or -1
  int m_kind;   // 0x10
  int m_sub;    // 0x14: its sub-kind
  int m_display;     // 0x18: the display it's on, or -1
  char m_name[0x40]; // 0x1C
  int m_id; // 0x5C: numbered by CModule::TakeInput (from gModuleNextId)
  void *m_padHandlers; // 0x60: its pad handlers (InputPoll)
  int m_padEvents;     // the events InputPoll returned this frame
  VtEntry *m_vtable;   // 0x68

  void SetName(const char *name);
  int Create();
  int Start(int a);
  void Destroy();
  int SetDisplay(int s);
  int ClearDisplay();
  int DisplayOff();
  // Its other virtual functions, by entry: each returns 1 or 0 or does nothing.
  // CModule::Entry8 to 17 are entries the game's modules don't override (but
  // the game menu's 13, which returns 1) and whose use isn't known.
  int Draw();    // 4: 1
  int Frame();   // 5: m_frames counted
  void Stop();   // 6
  int Entry8();  // 1
  int Entry9();  // 1
  int Entry10(); // 1
  int Entry11(); // 1
  int Entry12(); // 1
  int Entry13(); // 0
  int Entry14(); // 0
  void Entry15();
  void Entry16();
  void Entry17();
  int DisplayOn(); // 18: 1
  int Attach();    // 20: 1
  int Detach();    // 21: 1
  void SetActive(int on);
  void TakeInput(int on);
  void SetVisible(int on);

  // The virtual calls, through m_vtable (its entries, above)
  int Virtual(int i) {
    return m_vtable[i].m_func((char *)this + m_vtable[i].m_delta);
  }
  int Virtual(int i, int a) {
    return ((int (*)(void *, int))m_vtable[i].m_func)(
        (char *)this + m_vtable[i].m_delta, a);
  }
  // The same, for an entry whose result isn't used (declared void: its function
  // pointer and the vtable take other registers, CModuleGameMenu::Frame)
  void VirtualVoid(int i) {
    ((void (*)(void *))m_vtable[i].m_func)((char *)this + m_vtable[i].m_delta);
  }
  void VirtualVoid(int i, int a) {
    ((void (*)(void *, int))m_vtable[i].m_func)(
        (char *)this + m_vtable[i].m_delta, a);
  }
  // By entry (after the calls above: GCC 2 inlines a call to an inline only
  // after that one's body)
  void VirtualDelete() { VirtualVoid(1, 3); } // the destructor, freeing it
  int VirtualCreate(int a) { return Virtual(2, a); }
  int VirtualStart(int a) { return Virtual(3, a); }
  int VirtualDraw() { return Virtual(4); }
  int VirtualFrame() { return Virtual(5); }
  void VirtualStop() { VirtualVoid(6); }
  void VirtualDestroy() { VirtualVoid(7); }
  int VirtualDisplayOn() { return Virtual(18); }
  int VirtualDisplayOff() { return Virtual(19); }
  int VirtualAttach(int a) { return Virtual(20, a); }
  int VirtualDetach() { return Virtual(21); }
  void VirtualSetActive(int on) { VirtualVoid(22, on); }
  void VirtualSetVisible(int on) { VirtualVoid(23, on); }
  void VirtualTakeInput(int on) { VirtualVoid(24, on); }
};

// chunk_24's class on CModule (its vtable gCModuleKeepVtable; no name is
// known): it keeps its own copies of five globals (the models' among them)
// and puts them back when it runs
struct CModuleKeep : CModule {
  // Its destructor is empty and inline: the subclasses' call CModule's
  // directly; its own out-of-line copy, for its vtable, is gamemenu.cpp's
  // plain CModuleKeepDelete
  CModuleKeep();
  ~CModuleKeep() {}
  struct SeqSet *m_seqs;      // its sequences (seq.h; chunks 32, 34, 36c)
  struct CanimTable *m_anims; // gCobjetAnims's (canim.h)
  int m_objects;              // gFarScaledObjects's: its objects (a CobjetList)
  struct ModelTable *m_models; // gModels' (cobjet.h)
  int m_7C;                    // D_800CBE90's
  int m_80;                    // D_800CBE94's

  // Its vtable's entries 2 to 7 and 21 (chunk_24): each but 2 and 3 first puts
  // its five globals back (the models' among them)
  void Create();    // 2: they're cleared, then CModule::Create
  int Start(int a); // 3: they're cleared, then CModule::Start
  int Draw();       // 4
  int Frame();      // 5: m_frames counted
  void Stop();      // 6
  void Destroy();   // 7: then CModule::Destroy
  int Detach();     // 21: 1
  // The layout of its display set (display.h's DisplayBase::SetLayout)
  int SetLayoutV(int force, int mode, va_list ap);
  int SetLayout(int force, int mode, ...);
};

// The scene a module shows (chunks 19-23's, made from a file: its items,
// views and scripts: scene.h)
struct Scene;
// The race's module (mr3.h)
struct CModuleMr3;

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

// What a key starts (GameMenuKeys' m_keys, by m_found)
struct GameMenuKey {
  int m_page;     // the page it opens (a ScenePage *), or 0
  int m_length;   // how long it lasts (m_timeLeft starts at it), or -1
  int m_timeLeft; // the time left
  int m_sound;    // a sound, or -1
  union {
    int m_10; // flags
    GameMenuKeyBits m_bits;
  };
};

// The game menu's keys (0x90 bytes, CModuleGameMenu + 0xA8; chunk_24)
struct GameMenuKeys {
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
  int Add(int key, void *a, int f, int b, int c, int x, int y, int z);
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
  int m_gestionMoto;  // copied to D_800CABB8 each frame
  int m_option;       // the options' page opened
  int m_previousMenu; // back to the page kept (m_keptPage)
  int m_changeTrack;  // quit, to choose another track
  int m_test;         // while set, the others aren't acted on
};

// The game menu's module (CModuleGameMenu, 0x174 bytes, kind 0x12: chunks
// 23-25)
struct CModuleGameMenu : CModuleKeep {
  CModuleGameMenu();
  ~CModuleGameMenu();
  u8 m_84[0x18];
  void *m_camera;      // Camera::Camera's (0x194 bytes)
  Scene *m_scene;      // 0xA0: the in-game menu (the level file's root 41)
  int m_keptPage;      // the page a replay was started from (ScenePage *)
  GameMenuKeys m_keys; // 0xA8
  CModuleMr3 *m_mr3;   // the race's module
  // 0x13C: what's shown: 0 nothing, 1 a menu (CModuleGameMenu::OpenMenu), 2 a
  // caption (CModuleGameMenu::ShowCaption), 3 the keys' pages
  int m_shown;
  s8 m_140;         // tested and cleared, never set
  s8 m_captionFill; // the caption's page to fill: 1 each frame, -1 once
  u8 m_142[2];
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
  int InitScene(int *a);
  int VirtualInitScene(int a) { return Virtual(25, a); } // entry 25
  int Start(int a);
  void SetupScene();
  void LoadFonts();
  MenuEntry *SetText(struct ScenePage *d, MenuEntry *e, const char *fmt, ...);
  MenuEntry *EntryFormatV(struct ScenePage *d, MenuEntry *e, const char *fmt,
                          char *ap);
  void FreeScene();
  int Create();
  int Draw();
  int Frame();
  void ShowResults(struct Race *r);
  void FillScore(struct Race *r);
  void FillResults(struct Race *r, struct ScenePage *d);
  void FillEndRace(struct Race *r, struct ScenePage *d);
  void FillTop5(struct Race *r, struct ScenePage *d);
  void FillChamp(struct Race *r, struct ScenePage *d);
  void OpenPage(char *name, int idx);
  // CModuleGameMenu::OpenPage, then the race's sounds stopped; its callers
  // (chunks 36c, 38) pass a fourth argument, 0, it doesn't read
  void OpenMenu(char *name, int idx, int unused);
  void ShowCaption(char *name, int x, int y, int e, int force, int g);
  void FillResultPages(struct Race *r);
};

// The menu's module (CModuleMenu, 0xD4 bytes, kind 0x11: chunks 26-27)
struct CModuleMenu : CModuleKeep {
  CModuleMenu();
  ~CModuleMenu();
  u8 m_84[0x18];
  u8 m_texts[4];  // a word its script sets: the menus' texts (gTexts)
  void *m_camera; // Camera::Camera's (0x194 bytes): the screen's camera
  Scene *m_scene;
  void *m_script; // its script's data (SdfLoad's)
  int m_motors;   // the bikes' motors (a Motor array, by class and bike: the
                  // setups are copied from them; the menu file's root 6)
  int m_B0;       // the menu file's root 5, never read
  int m_fresh;    // 1 when the menus start afresh, 0 back from a race
  int m_endCine;  // the end cinematic to play as the menus quit
  int m_endCineCheat;  // the START page's cheat key 9: the menus quit to the
                       // end cinematic once faded (m_endCine)
  CardIcon m_cardIcon; // 0xC0: the save files' icon (CardSetup)

  // CModuleMenu's methods (chunk_27): its script and scene loaded (f: 1 at its
  // start, 2 back from a race) and set up; m_fresh set: 0 when the menus come
  // back from a race (the mode's results to show), 1 when they start afresh
  // (the memory card set up); back from a race (m_fresh clear): the settings
  // given to the scene, its page for what was raced opened. Then its vtable's
  // entries 3 (Start), 18-19 (DisplayOn/Off), 7 (Destroy), 4 (Draw), 5 (Frame),
  // 20-21 (Attach, Detach) and its quit
  void Load(int f);
  void SetupScene();
  void CheckRaceReturn();
  void ShowRaceResult();
  int Start(int *a);
  int DisplayOn();
  int DisplayOff();
  void Destroy();
  int Draw();
  int Frame();
  void Quit();
  int Attach();
  void Detach();
};

extern "C" {
extern VtEntry gCModuleVtable[] __asm__("_vt.7CModule");
extern VtEntry gCModuleKeepVtable[];
// The same, declared small so its address is one la (chunk_24)
extern int gCModuleKeepVtableS __asm__("gCModuleKeepVtable");
// The two globals CModuleKeep keeps copies of (m_7C, m_80) with no other user
// known (chunk_68b defines them)
extern int D_800CBE90, D_800CBE94;
// gModuleRunner's m_nextId, m_time and m_list under names of their own
// (chunk_26 defines them)
extern int gModuleNextId; // the next m_id
// gModuleRunner's m_time, declared
// small (an int): CModule::Create reads it $gp-relative
extern int gModuleTime;
extern struct ModuleNode *gModuleList; // every named object

// The game menu's own (chunk_24): the entries of its scene's pages, found by
// name and given texts (CModuleGameMenu::SetTextNamed to
// CModuleGameMenu::HideEntry), its vtable's entries (CModuleGameMenu<What>,
// module.h's numbering), and the results pages filled from the race (GameMenu*)
struct ScenePage;
struct Race;
// What an entry plays
struct EntryData {
  int m_flags;
  int m_04; // no use as a field (only its place in the struct)
  union {
    short m_textId;
    u8 m_len; // 0x08: a text's room
  };
  union {
    char *m_text; // 0x0C
    char *m_0C;   // the same pointer: the entry's text buffer, written through
  };
};

// An entry found by name in an object list
struct MenuEntry {
  int m_00; // no use as a field (only its place in the struct)
  union {
    int m_04; // flags
    struct {
      unsigned m_flags : 11;
    } m_04f;
  };
  u8 m_08[4];
  int m_colour; // its colour
  EntryData *m_data;
};

// An event: its kind, its scene
struct SceneEvent {
  int m_00; // only tested for 0 (an event with none is skipped)
  Scene *m_scene;
};

void GameMenuOptionKey(SceneEvent *ev, int a, SceneEvent *b);
int CModuleGameMenuAttach(void);
int CModuleGameMenuDetach(void);
int GameMenuCompareTotals(const void *a, const void *b);
int CModuleGameMenuEntry13(void);

// The modules' vtables, under their mangled names
extern VtEntry gCModuleGameMenuVtable[] __asm__("_vt.15CModuleGameMenu");
extern VtEntry gCModuleMenuVtable[] __asm__("_vt.11CModuleMenu");
extern VtEntry gCModuleMr3Vtable[] __asm__("_vt.10CModuleMr3");

// gModuleRunner (below) declared small (an int): its address is one la, which
// maspsx expands to lui/addiu after the scheduler (the struct's fills a delay
// slot; chunks 26-29)
extern int gModuleRunnerS __asm__("gModuleRunner");
// Empty (chunk_74); ModuleRunner::Frame calls it with 0 at the frame's end
void FrameEndHook(int a);

// The modules' runner (chunks 25-26), gModuleRunner: the list of the modules
// that run, sorted by their sub-kind, and the messages that make, start and
// delete them. Each frame (ModuleRunner::Frame) it ticks, runs the messages,
// stops the modules whose time is up, and calls the rest.
}

// The runner's classes are outside extern "C" (their destructors' member
// calls need it: docs/decomp.md, "C++ names")
// A message (0x50 bytes; ModuleRunnerPost): free (m_00 1), or run in pass
// m_10 once its delay has passed
struct ModuleMsg {
  int m_free;     // 1: free
  int m_delay;    // its delay, or -1
  int m_postTime; // when it was posted
  int m_what; // what: 1 a module stopped and deleted, 2 one made, 8 the slots
              // set
  int m_pass; // the pass it runs in
  CModule *m_module; // the module
  int m_kind;        // the kind to make
  int m_subKind;     // its sub-kind
  int *m_arg;        // its setup's argument
  int m_moduleFlags;
  struct ModuleSlotsOwner *m_slotsOwner; // the slots' owner (8)
  int m_slotCount;                       // how many of m_30
  int m_slotKinds[8];                    // the slots' kinds
  ModuleMsg();                           // free, no module flags
};

// A node of the modules' list
struct ModuleNode {
  ModuleNode *m_next;
  ModuleNode *m_prev;
  CModule *m_obj;
};

// What the slots tell: the modules made for them, and their arguments
struct ModuleSlotsOwner {
  int m_level;       // the level file, as SdfLoad loaded it (freed at the stop)
  int *m_modules;    // the modules made, by slot
  int *m_args;       // their arguments
  int m_count;       // how many
  VtEntry *m_vtable; // 0x10

  // Its vtable's entries (each returns 1): 1 before the modules are added, 2
  // once they're added, 3 before they're removed, 4 after (ModuleRunner's)
  int Load();
  int Start();
  int Stop();
  int End();

  // The calls through m_vtable, by entry
  int Virtual(int i) {
    return m_vtable[i].m_func((char *)this + m_vtable[i].m_delta);
  }
  int VirtualLoad() { return Virtual(1); }
  int VirtualStop() { return Virtual(3); }
  int VirtualEnd() { return Virtual(4); }
};

// The race's slots owner (gRaceSlots, raceslots.cpp): its vtable's entries,
// 1 the level loaded, 2 its memory and views set up, 3 the music and race
// sounds stopped, 4 the views and VRM freed. The file's static initializer
// constructs it (RaceSlotsStaticInit); the entries are called through the
// VtEntry tables, which name them by their symbols
struct RaceSlots : ModuleSlotsOwner {
  int Load();
  int Start();
  int Stop();
  int End();
};

// The slots: a kind each, and the module made for it
struct ModuleSlots {
  ModuleSlotsOwner *m_owner;
  int *m_kinds;   // the kinds
  int *m_modules; // the modules made
  int *m_args;    // their arguments
  int *m_passes;  // their passes
  int *m_flags;
  int m_count;    // how many
  ModuleSlots();  // empty
  ~ModuleSlots(); // its arrays freed
};

struct ModuleRunner {
  ModuleMsg m_msgs[8];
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
  int Add(CModule *x, int sub, int life, int a);
  CModule *Find(int kind, int sub);
  ModuleNode *Last();
  int Remove(CModule *x);
  int RemoveKind(int kind);
  int Start(CModule *x, int life, int a);
  void SetSlots(ModuleSlotsOwner *owner, ...);
  void SetSlotsV(ModuleSlotsOwner *owner, int n, int *kinds);
  // Its messages' and slots' constructors, then no time or list; the kind
  // 0x13 modules removed, then the slots' destructor
  ModuleRunner();
  ~ModuleRunner();
};

extern "C" {
extern ModuleRunner gModuleRunner;
extern int gModuleRunnerUsers; // how many hold it (it's made by the first)
extern CModule *gModuleAdding; // the module being added or run

ModuleMsg *ModuleRunnerPost(ModuleMsg *msgs, int pass, int delay, int what,
                            ...);
// A word whose address the menu and race modules post (raceslots.cpp's .sbss;
// modulemenu.cpp and raceslots.cpp)
extern int gRaceArgs;
void ModuleRunnerRelease(void);
void ModuleRunnerAcquire(void);

// The pad layer's poll as the modules call it (lib/psyq/langimg/input/,
// pad2.h): the module's pad handlers (m_padHandlers) and the module, which the
// callbacks are passed; its events, nothing held, and every button released
// when the handlers change
int InputPoll(void *handlers, CModule *o);
int InputNoneHeld(void);
void InputReleaseAll(void *handlers, CModule *o);
}

#endif
