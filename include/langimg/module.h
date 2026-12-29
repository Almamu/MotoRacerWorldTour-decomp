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
// They're written as plain functions on structs, so the vtable is a member
// (m_vtable, at 0x68 after CModule's fields, where GCC 2 puts it), and the
// constructors, destructors and vtables get their mangled names through
// asm() (docs/decomp.md, "Headers").
//
// A module is on display m_display (gDisplayTable's index, display.h), or
// none (-1). Each frame (chunk_26) a module that's m_active gets its
// virtual call 5, and one that's m_visible on the display its call 4 (it
// draws); the display then shows the frame.
//
// chunk_26 makes them by kind, all three on CModuleKeep: 0x10 CModuleMr3
// (0xD0C bytes, the race's: mr3.h), 0x11 CModuleMenu (0xD4) and 0x12
// CModuleGameMenu (0x174). Their vtables have 24 entries (CModuleGameMenu's
// and CModuleMr3's add more), named <Class><What> (CModuleMenuFrame): 1 the
// destructor; 2 Create and 3 Start, given the message's argument (a module
// that returns 0 is deleted); 4 Draw and 5 Frame; 6 Stop and 7 Destroy,
// before it's deleted; 18 DisplayOn and 19 DisplayOff, when it's put on a
// display and taken off (CModuleSetDisplay, CModuleClearDisplay); 20 Attach
// and 21 Detach, its display's layout set and undone (18 calls 20, and
// CModuleMenuAttach hooks the scene to the display); 22 and 23 SetActive and
// SetVisible; 24 CModuleTakeInput; CModuleGameMenu's 25 its scene set up.

extern "C" {

// The flags at 0x00, as signed 1-bit fields (chunk_26 tests them with sll,
// bgez)
struct CModuleFlags {
  int m_active : 1;  // bit 0: called each frame (virtual call 5)
  int m_visible : 1; // bit 1: drawn (virtual call 4)
  int m_input : 1; // m_padEvents read from m_padHandlers (InputPoll) while set
  // The input passed on (chunk_26): CModuleTakeInput asks for it (m_inputAsked,
  // m_inputOn) and numbers the module; the latest asker (the highest m_id) is
  // m_inputLatest, and once no button is held its m_input becomes m_inputOn and
  // every ask is cleared
  int m_inputLatest : 1;
  int m_inputAsked : 1;
  int m_inputOn : 1;
  int m_b6 : 1;
  int m_b7 : 1; // set when made and started, cleared after its call 5
};

// The base (0x6C bytes)
struct CModule {
  union {
    int m_00; // the raw word behind the named views (bit 7 set as it starts)
    u8 m_00b; // its low byte (bit 7 is m_b7)
    CModuleFlags m_f;
  };
  int m_frames;  // 0x04: frames run (CModuleFrame); the HUD items shown by its
                 // bits (hud.h, m_mask)
  int m_start;   // 0x08: when it started
  int m_life;    // 0x0C: how long it lasts, or -1
  int m_kind;    // 0x10
  int m_sub;     // 0x14: its sub-kind
  int m_display; // 0x18: the display it's on, or -1
  char m_name[0x40]; // 0x1C
  int m_id;          // 0x5C: numbered by CModuleTakeInput (from gModuleNextId)
  void *m_padHandlers; // 0x60: its pad handlers (InputPoll)
  int m_padEvents;     // the events InputPoll returned this frame
  VtEntry *m_vtable;   // 0x68
};

// chunk_24's class on CModule (its vtable gCModuleKeepVtable; no name is
// known): it keeps its own copies of five globals (the models' among them)
// and puts them back when it runs
struct CModuleKeep : CModule {
  struct SeqSet *m_seqs;      // its sequences (seq.h; chunks 32, 34, 36c)
  struct CanimTable *m_anims; // gCobjetAnims's (canim.h)
  int m_objects;              // gFarScaledObjects's: its objects (a CobjetList)
  struct ModelTable *m_models; // gModels' (cobjet.h)
  int m_7C;                    // D_800CBE90's
  int m_80;                    // D_800CBE94's
};

// The scene a module shows (chunks 19-23's, made from a file: its items,
// views and scripts: scene.h)
struct Scene;
// The race's module (mr3.h)
struct CModuleMr3;

struct CModuleGameMenu;

// A key's flags: GameMenuKeysAdd sets them as bit-fields, CModuleGameMenuFrame
// tests them as a word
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
                   // from this one (GameMenuKeysFindNext), or -1
  int m_loopAfter; // or -1
  GameMenuKey m_keys[6];
  int m_count;              // 0x80
  int m_current;            // 0x84: the key of the scene's page, or -1
  int m_found;              // 0x88: the one found next, or -1
  CModuleGameMenu *m_owner; // 0x8C
};

// The pause menu's script variables (14 words at its scene's m_varBuf + 8):
// what was chosen, read by CModuleGameMenuFrame. Named as the level file's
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
  u8 m_84[0x18];
  void *m_camera;      // Camera::Camera's (0x194 bytes)
  Scene *m_scene;      // 0xA0: the in-game menu (the level file's root 41)
  int m_keptPage;      // the page a replay was started from (ScenePage *)
  GameMenuKeys m_keys; // 0xA8
  CModuleMr3 *m_mr3;   // the race's module
  // 0x13C: what's shown: 0 nothing, 1 a menu (GameMenuOpenMenu), 2 a caption
  // (GameMenuShowCaption), 3 the keys' pages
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
  // The options' keys (key 12 of the scene): cleared (GameMenuClearKeys), then
  // set again m_keysDelay frames after the scene opens, m_keysToSet of them
  int m_keysCleared;
  int m_keysToSet;
  int m_keysDelay; // or -1
  int m_keysSet;
  int m_resumeWait; // frames after a resume (10, counted down by the race)
};

// The menu's module (CModuleMenu, 0xD4 bytes, kind 0x11: chunks 26-27)
struct CModuleMenu : CModuleKeep {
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
};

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
// small (an int): CModuleCreate reads it $gp-relative
extern int gModuleTime;
extern struct ModuleNode *gModuleList; // every named object

CModule *CModuleInit(CModule *o) __asm__("__7CModule");
void CModuleDelete(CModule *o, int flags) __asm__("_._7CModule");
void CModuleSetName(CModule *o,
                    const char *name) __asm__("SetName__7CModulePCc");
int CModuleCreate(CModule *o);
int CModuleStart(CModule *o, int a);
void CModuleDestroy(CModule *o);
int CModuleSetDisplay(CModule *o, int s);
int CModuleClearDisplay(CModule *o);
int CModuleDisplayOff(CModule *o);
// Its other virtual functions, by entry: each returns 1 or 0 or does nothing.
// CModuleEntry8 to 17 are entries the game's modules don't override (but the
// game menu's 13, which returns 1) and whose use isn't known.
int CModuleDraw(CModule *o);    // 4: 1
int CModuleFrame(CModule *o);   // 5: m_frames counted
void CModuleStop(CModule *o);   // 6
int CModuleEntry8(CModule *o);  // 1
int CModuleEntry9(CModule *o);  // 1
int CModuleEntry10(CModule *o); // 1
int CModuleEntry11(CModule *o); // 1
int CModuleEntry12(CModule *o); // 1
int CModuleEntry13(CModule *o); // 0
int CModuleEntry14(CModule *o); // 0
void CModuleEntry15(CModule *o);
void CModuleEntry16(CModule *o);
void CModuleEntry17(CModule *o);
int CModuleDisplayOn(CModule *o); // 18: 1
int CModuleAttach(CModule *o);    // 20: 1
int CModuleDetach(CModule *o);    // 21: 1
void CModuleSetActive(CModule *o, int on) __asm__("SetActive__7CModulei");
void CModuleTakeInput(CModule *o, int on) __asm__("TakeInput__7CModulei");
void CModuleSetVisible(CModule *o, int on) __asm__("SetVisible__7CModulei");

CModuleKeep *CModuleKeepInit(CModuleKeep *o);
void CModuleKeepDelete(CModuleKeep *o, int flags);
// Its vtable's entries 2 to 7 and 21 (chunk_24): each but 2 and 3 first puts
// its five globals back (the models' among them)
void CModuleKeepCreate(
    CModuleKeep *k); // 2: they're cleared, then CModuleCreate
void CModuleKeepStart(CModuleKeep *k,
                      int a);         // 3: they're cleared, then CModuleStart
int CModuleKeepDraw(CModuleKeep *k);  // 4
int CModuleKeepFrame(CModuleKeep *k); // 5: m_frames counted
void CModuleKeepStop(CModuleKeep *k); // 6
void CModuleKeepDestroy(CModuleKeep *k); // 7: then CModuleDestroy
int CModuleKeepDetach(CModuleKeep *k);   // 21: 1
// CModuleKeepStart declared int (CModuleGameMenuStart: with void, its first
// loads take other registers)
int CModuleKeepStartI(struct CModuleGameMenu *o, int a) asm("CModuleKeepStart");
// The layout of its display set (display.h's DisplayBase::SetLayout)
int CModuleKeepSetLayoutV(CModuleKeep *k, int force, int mode, va_list ap);
int CModuleKeepSetLayout(CModuleKeep *k, int force, int mode, ...);

// The game menu's keys (chunk_24)
void GameMenuKeysInit(GameMenuKeys *l);
int GameMenuKeysAdd(GameMenuKeys *l, int key, void *a, int f, int b, int c,
                    int x, int y, int z);
int GameMenuKeysFindFrom(GameMenuKeys *l, int i);
int GameMenuKeysFindNext(GameMenuKeys *l);
int GameMenuKeysFindCurrent(GameMenuKeys *l);
GameMenuKey *GameMenuKeysCurrent(GameMenuKeys *l);
GameMenuKey *GameMenuKeysFind(GameMenuKeys *l, int key);

// The game menu's own (chunk_24): the entries of its scene's pages, found by
// name and given texts (GameMenuSetTextNamed to GameMenuHideEntry), its
// vtable's entries (CModuleGameMenu<What>, module.h's numbering), and the
// results pages filled from the race (GameMenu*)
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

int CModuleGameMenuDisplayOff(CModuleGameMenu *o);
void GameMenuHideEntry(CModuleGameMenu *o, struct ScenePage *h,
                       const char *name);
void GameMenuShowEntry(CModuleGameMenu *o, struct ScenePage *h,
                       const char *name);
void CModuleGameMenuStop(CModuleGameMenu *o);
void GameMenuClearKeys(CModuleGameMenu *o, int a);
void GameMenuSetMr3TextNamed(CModuleGameMenu *o, struct ScenePage *h,
                             const char *name, int x);
MenuEntry *GameMenuSetTextNamed(CModuleGameMenu *o, struct ScenePage *h,
                                const char *name, const char *fmt, ...);
int CModuleGameMenuDisplayOn(CModuleGameMenu *o);
MenuEntry *GameMenuSetMr3Text(CModuleGameMenu *o, struct ScenePage *h,
                              MenuEntry *e, int x);
void CModuleGameMenuDestroy(CModuleGameMenu *o);
void GameMenuOptionKey(SceneEvent *ev, int a, SceneEvent *b);
MenuEntry *GameMenuSetListText(CModuleGameMenu *o, struct ScenePage *h,
                               const char *name, unsigned int k);
int CModuleGameMenuInitScene(CModuleGameMenu *o, int *a);
int CModuleGameMenuStart(CModuleGameMenu *o, int a);
void GameMenuSetupScene(CModuleGameMenu *o);
void GameMenuLoadFonts(CModuleGameMenu *o);
MenuEntry *GameMenuSetText(CModuleGameMenu *o, struct ScenePage *d,
                           MenuEntry *e, const char *fmt, ...);
MenuEntry *GameMenuEntryFormatV(CModuleGameMenu *o, struct ScenePage *d,
                                MenuEntry *e, const char *fmt, char *ap);
void GameMenuFreeScene(CModuleGameMenu *o);
int CModuleGameMenuCreate(CModuleGameMenu *o);
int CModuleGameMenuDraw(CModuleGameMenu *o);
int CModuleGameMenuFrame(CModuleGameMenu *o);
int CModuleGameMenuAttach(void);
int CModuleGameMenuDetach(void);
void GameMenuShowResults(CModuleGameMenu *o, struct Race *r);
void GameMenuFillScore(CModuleGameMenu *o, struct Race *r);
void GameMenuFillResults(CModuleGameMenu *o, struct Race *r,
                         struct ScenePage *d);
void GameMenuFillEndRace(CModuleGameMenu *o, struct Race *r,
                         struct ScenePage *d);
void GameMenuFillTop5(CModuleGameMenu *o, struct Race *r, struct ScenePage *d);
void GameMenuFillChamp(CModuleGameMenu *o, struct Race *r, struct ScenePage *d);
void GameMenuOpenPage(CModuleGameMenu *o, char *name, int idx);
// GameMenuOpenPage, then the race's sounds stopped; its callers (chunks 36c,
// 38) pass a fourth argument, 0, it doesn't read
void GameMenuOpenMenu(CModuleGameMenu *o, char *name, int idx, int unused);
void GameMenuShowCaption(CModuleGameMenu *o, char *name, int x, int y, int e,
                         int force, int g);
int GameMenuCompareTotals(const void *a, const void *b);
int CModuleGameMenuEntry13(void);
void GameMenuFillResultPages(CModuleGameMenu *o, struct Race *r);

// The modules' constructors, destructors and vtables, under their mangled
// names
extern VtEntry gCModuleGameMenuVtable[] __asm__("_vt.15CModuleGameMenu");
CModuleGameMenu *
CModuleGameMenuInit(CModuleGameMenu *o) __asm__("__15CModuleGameMenu");
void CModuleGameMenuDelete(CModuleGameMenu *o,
                           int flags) __asm__("_._15CModuleGameMenu");
extern VtEntry gCModuleMenuVtable[] __asm__("_vt.11CModuleMenu");
CModuleMenu *CModuleMenuInit(CModuleMenu *o) __asm__("__11CModuleMenu");
void CModuleMenuDelete(CModuleMenu *o, int flags) __asm__("_._11CModuleMenu");
// CModuleMenu's methods (chunk_27): its script and scene loaded (f: 1 at its
// start, 2 back from a race) and set up; m_fresh set: 0 when the menus come
// back from a race (the mode's results to show), 1 when they start afresh (the
// memory card set up); back from a race (m_fresh clear): the settings given to
// the scene, its page for what was raced opened. Then its vtable's entries 3
// (Start), 18-19 (DisplayOn/Off), 7 (Destroy), 4 (Draw), 5 (Frame), 20-21
// (Attach, Detach) and its quit
void CModuleMenuLoad(CModuleMenu *o, int f);
void CModuleMenuSetupScene(CModuleMenu *o);
void CModuleMenuCheckRaceReturn(CModuleMenu *o);
void CModuleMenuShowRaceResult(CModuleMenu *o);
int CModuleMenuStart(CModuleMenu *o, int *a);
int CModuleMenuDisplayOn(CModuleMenu *o);
int CModuleMenuDisplayOff(CModuleMenu *o);
void CModuleMenuDestroy(CModuleMenu *o);
int CModuleMenuDraw(CModuleMenu *o);
int CModuleMenuFrame(CModuleMenu *o);
void CModuleMenuQuit(CModuleMenu *o);
int CModuleMenuAttach(CModuleMenu *o);
void CModuleMenuDetach(CModuleMenu *o);
extern VtEntry gCModuleMr3Vtable[] __asm__("_vt.10CModuleMr3");
CModuleMr3 *CModuleMr3Init(CModuleMr3 *o) __asm__("__10CModuleMr3");
void CModuleMr3Delete(CModuleMr3 *o, int flags) __asm__("_._10CModuleMr3");

// gModuleRunner (below) declared small (an int): its address is one la, which
// maspsx expands to lui/addiu after the scheduler (the struct's fills a delay
// slot; chunks 26-29)
extern int gModuleRunnerS __asm__("gModuleRunner");
// Empty (chunk_74); ModuleRunnerFrame calls it with 0 at the frame's end
void FrameEndHook(int a);

// The modules' runner (chunks 25-26), gModuleRunner: the list of the modules
// that run, sorted by their sub-kind, and the messages that make, start and
// delete them. Each frame (ModuleRunnerFrame) it ticks, runs the messages,
// stops the modules whose time is up, and calls the rest.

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
};

// The slots: a kind each, and the module made for it
struct ModuleSlots {
  ModuleSlotsOwner *m_owner;
  int *m_kinds;   // the kinds
  int *m_modules; // the modules made
  int *m_args;    // their arguments
  int *m_passes;  // their passes
  int *m_flags;
  int m_count; // how many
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
};

extern ModuleRunner gModuleRunner;
extern int gModuleRunnerUsers; // how many hold it (it's made by the first)
extern CModule *gModuleAdding; // the module being added or run

ModuleRunner *ModuleRunnerInit(ModuleRunner *o);
void ModuleRunnerDelete(ModuleRunner *o, int flags);
void ModuleRunnerTick(ModuleRunner *o, int start);
ModuleMsg *ModuleMsgInit(ModuleMsg *m);
ModuleMsg *ModuleRunnerPost(ModuleMsg *msgs, int pass, int delay, int what,
                            ...);
// A word whose address the menu and race modules post (raceslots.cpp's .sbss;
// modulemenu.cpp and raceslots.cpp)
extern int gRaceArgs;
int ModuleRunnerRunMessages(ModuleRunner *o);
int ModuleRunnerFrame(ModuleRunner *o);
int ModuleRunnerAdd(ModuleRunner *o, CModule *x, int sub, int life, int a);
CModule *ModuleRunnerFind(ModuleRunner *o, int kind, int sub);
ModuleNode *ModuleRunnerLast(ModuleRunner *o);
int ModuleRunnerRemove(ModuleRunner *o, CModule *x);
int ModuleRunnerRemoveKind(ModuleRunner *o, int kind);
int ModuleRunnerStart(ModuleRunner *o, CModule *x, int life, int a);
ModuleSlots *ModuleSlotsInit(ModuleSlots *s);
void ModuleSlotsDelete(ModuleSlots *s, int flags);
void ModuleRunnerSetSlots(ModuleRunner *o, ModuleSlotsOwner *owner, ...);
void ModuleRunnerSetSlotsV(ModuleRunner *o, ModuleSlotsOwner *owner, int n,
                           int *kinds);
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
