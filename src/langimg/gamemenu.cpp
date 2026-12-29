#include "common.h"
#include "langimg/bikesound.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"
#include "langimg/module.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/rumble.h"
#include "langimg/scene.h"
#include "langimg/screen.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "stdarg.h"

/* The game menu's module: CModuleGameMenu, its entries' texts, the results
 * pages, and CModuleKeep, its base. One file of the original
 * (docs/data_map.md): its strings in one run, shared between the three parts,
 * then the vtables. These were chunk_23's tail (from GameMenuOptionKey),
 * chunk_24 and chunk_25 (docs/matching/issue-24-langimg-chunk23.md,
 * issue-25-langimg-chunk24.md, issue-26-langimg-chunk25.md); the three
 * declared the entry functions with their own structs (NamedEntry, Entry24,
 * Entry25; Holder for ScenePage), one struct now. */

extern "C" {
// The file's short strings (8 bytes or less) declared unsized before their
// definitions: the compiler then takes them as not small data (-G8), its code
// addressing them with lui/addiu
extern char gGameMenuEndMenuName[], gGameMenuNameFormat[],
    gGameMenuValueFormat[], gGameMenuBtnameName[], gGameMenuIntFormat[],
    gGameMenuIntStrFormat[];
extern char gGameMenuNameParenFormat[], gGameMenuTwoStrFormat[],
    gGameMenuParenFormat[];

#define VCALL(o, i)                                                            \
  ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
#define VCALL1(o, i, a)                                                        \
  (((int (*)(void *, int))(o)->m_vtable[i].m_func)(                            \
      (char *)(o) + (o)->m_vtable[i].m_delta, a))
// The same, for a method whose result isn't used (declared void: its function
// pointer and vtable take the other registers, CModuleGameMenu::Frame)
#define VCALL1V(o, i, a)                                                       \
  (((void (*)(void *, int))(o)->m_vtable[i].m_func)(                           \
      (char *)(o) + (o)->m_vtable[i].m_delta, a))

// The file's data and .sbss (defined below under names of their own), as its
// code reads them
extern char gGameMenuTextBuf[]; // a text buffer of 64
extern char gGameMenuTextBuf_la __asm__("gGameMenuTextBuf");
extern char gGameMenuTextBufLast; // its last byte
extern int D_800CABB8;
extern int
    gGameMenuPadHandlers[]; // unsized, so its address is split as the original
extern int gGameMenuBtnameItem[]; // two strings read as words (memcpy'd)
extern int gGameMenuBtimeItem[];
}

void GameMenuOptionKey(SceneEvent *ev, int a, SceneEvent *b) {
  Scene *s = b->m_scene;
  int i;

  if (!ev->m_00) {
    int *q = (int *)(s->m_varBuf + 8);
    char **names;

    if (s->m_state == 1 || s->m_state == 4) {
      names = (char **)s->m_prev;
    } else {
      names = (char **)s->m_page;
    }
    if (stricmp(*names, "Option")) {
      for (i = 0; i < 2; i++) {
        s->SetKey(12, i, 0);
      }
      q[3] = 1;
      s->m_flags |= 4;
    }
  }
}

void CModuleGameMenu::ClearKeys(int a) {
  int i;

  m_keysCleared = 1;
  m_keysToSet = a;
  for (i = 0; i < m_keysSet; i++) {
    m_scene->SetKey(12, i, 0);
  }
}

/* An entry's text from a format and its arguments, cut to its room. The buffer
 * through a small alias, for its one la; the empty room's test as an if/else
 * around the first strncpy (its length then tested in $v0 and copied to $a2 for
 * the call the branches share). */
MenuEntry *CModuleGameMenu::EntryFormatV(ScenePage *h, MenuEntry *e,
                                         const char *fmt, char *ap) {

  if (e) {
    EntryData *d = e->m_data;
    char *buf;

    if (d->m_flags & 0x40000) {
      return e;
    }
    buf = &gGameMenuTextBuf_la;
    gGameMenuTextBufLast = 0;
    buf[d->m_len] = 0;
    StrFormatV(buf, fmt, ap);
    if (d->m_len < strlen(buf)) {
      if (d->m_len != 0) {
        strncpy(
            d->m_text,
            "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX",
            d->m_len + 1);
      } else {
        return e;
      }
    } else {
      strncpy(d->m_text, buf, d->m_len + 1);
    }
    d->m_text[d->m_len] = 0;
  }
  return e;
}

MenuEntry *CModuleGameMenu::SetTextNamed(ScenePage *h, const char *name,
                                         const char *fmt, ...) {
  char *ap = (char *)&fmt + sizeof(fmt);
  MenuEntry *e = (MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name));

  EntryFormatV(h, e, fmt, ap);
  return e;
}

/* CModuleGameMenu::EntryFormatV with the rest of the arguments as a list;
 * returns the entry. */
MenuEntry *CModuleGameMenu::SetText(ScenePage *d, MenuEntry *e, const char *fmt,
                                    ...) {
  char *ap = (char *)&fmt + sizeof(fmt);

  EntryFormatV(d, e, fmt, ap);
  return e;
}

MenuEntry *CModuleGameMenu::SetMr3Text(ScenePage *h, MenuEntry *e, int x) {
  EntryData *d = e->m_data;

  if (d->m_flags & 0x40000) {
    d->m_textId = m_mr3->m_textIds[x];
  } else {
    e = SetText(h, e, m_mr3->Text(x));
  }
  return e;
}

void CModuleGameMenu::SetMr3TextNamed(ScenePage *h, const char *name, int x) {
  MenuEntry *e = (MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name));

  if (e) {
    SetMr3Text(h, e, x);
  }
}

MenuEntry *CModuleGameMenu::SetListText(ScenePage *h, const char *name,
                                        unsigned int k) {
  MenuEntry *e = (MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name));

  e->m_04f.m_flags &= ~2;
  if (k < 8 && gTeamNames[k].m_name) {
    SetText(h, e, gTeamNames[k].m_name);
    e->m_04f.m_flags |= 2;
  }
  return e;
}

void CModuleGameMenu::ShowEntry(ScenePage *h, const char *name) {
  ((MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name)))
      ->m_04f.m_flags |= 2;
}

void CModuleGameMenu::HideEntry(ScenePage *h, const char *name) {
  ((MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name)))
      ->m_04f.m_flags &= ~2;
}

// The subclass's constructor (its vtable gCModuleGameMenuVtable). m_168's store
// is written after the others: the scheduler puts it back with the -1s, and the
// -1 then takes $a1 as the original's.
CModuleGameMenu::CModuleGameMenu() {
  m_vtable = gCModuleGameMenuVtable;
  m_keys.Init();
  m_life = -1;
  m_display = -1;
  m_captionTime = -1;
  m_scene = 0;
  m_kind = 0x12;
  m_padHandlers = (void *)gGameMenuPadHandlers;
  m_140 = 0;
  m_drawScene = 0;
  m_captionArg = 0;
  m_captionFill = 0;
  m_shown = 0;
  m_resumeWait = 0;
  m_keysCleared = 0;
  m_keysToSet = 0;
  m_keysDelay = -1;
  m_keysSet = 0;
  m_f.m_b7 = 1;
  SetName("CModuleGameMenu");
}

/* A subclass's destructor (its vtable gCModuleGameMenuVtable). */
CModuleGameMenu::~CModuleGameMenu() { m_vtable = gCModuleGameMenuVtable; }

void CModuleGameMenu::SetupScene() {
  m_scene->m_images[0] = 0;
  m_scene->m_images[1] = gVrmTable[58];
  m_scene->m_images[2] = gVrmTable[59];
  m_scene->m_images[3] = gVrmTable[60];
  m_scene->m_images[4] = gVrmTable[61];
  m_scene->m_images[5] = gVrmTable[62];
  m_scene->m_images[6] = gVrmTable[63];
  m_scene->m_images[7] = gVrmTable[64];
  m_scene->m_images[8] = gVrmTable[65];
  m_scene->m_images[9] = gVrmTable[66];
  m_scene->m_C0 = &gGameSettingsSmall;
  m_scene->m_BC = (int)gVrmTable[16];
  m_scene->m_font = gVrmTable[19];
  m_scene->m_okX = 0x5A;
  m_scene->m_backX = 0x109;
  m_scene->m_nextX = 0x19A;
  m_scene->m_buttonY = 0xDF;
}

int CModuleGameMenu::Create() {
  CModuleKeep::Create();
  m_camera = new Camera;
  return 1;
}

/* The stage set up: virtual call 25, its numbers and sounds, its two
 * tables (21 and 9 entries). */
int CModuleGameMenu::Start(int a) {
  u8 *p = m_scene->m_varBuf;
  int r;

  CModuleKeepStartI(this, a);
  r = VCALL1(this, 25, a);
  LoadFonts();
  CModuleGameMenu::SetupScene();
  m_mr3 = 0;
  m_keptPage = 0;
  m_keys.m_owner = this;
  *(SoundSettings *)(p + 0x40) = *(SoundSettings *)&gGameSoundSmall;
  m_scene->m_layer.m_screen = 9;
  m_scene->m_sounds = new int[21];
  m_scene->m_sounds[1] = 0;
  m_scene->m_sounds[2] = 1;
  m_scene->m_sounds[3] = 2;
  m_scene->m_sounds[4] = 3;
  m_scene->m_sounds[5] = 4;
  m_scene->m_sounds[6] = 5;
  m_scene->m_sounds[7] = 6;
  m_scene->m_sounds[8] = 7;
  m_scene->m_sounds[9] = 8;
  m_scene->m_sounds[10] = 9;
  m_scene->m_sounds[11] = -1;
  m_scene->m_sounds[12] = -1;
  m_scene->m_sounds[13] = -1;
  m_scene->m_sounds[14] = -1;
  m_scene->m_sounds[15] = -1;
  m_scene->m_sounds[16] = -1;
  m_scene->m_sounds[17] = -1;
  m_scene->m_sounds[18] = -1;
  m_scene->m_sounds[19] = -1;
  m_scene->m_sounds[20] = -1;
  m_scene->m_eventSounds = new int[9];
  m_scene->m_eventSounds[0] = 7;
  m_scene->m_eventSounds[1] = -1;
  m_scene->m_eventSounds[2] = 3;
  m_scene->m_eventSounds[3] = 1;
  m_scene->m_eventSounds[4] = 9;
  m_scene->m_eventSounds[5] = -1;
  m_scene->m_eventSounds[6] = 0;
  m_scene->m_eventSounds[7] = 7;
  m_scene->m_eventSounds[8] = -1;
  return r;
}

int CModuleGameMenu::InitScene(int *a) {
  gDisplayTable.GetDisplay(*a);
  m_scene->m_screen = 9;
  OptionBindingsInit();
  m_settings = gGameSettingsSmall;
  m_scene->Init((SceneKeys *)m_padHandlers, gOptionBindings, &m_settings, 4, 1);
  m_scene->Begin(&m_settings, 4, 1);
  m_scene->BindScript();
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  D_800CBE90 = m_7C;
  D_800CBE94 = m_80;
  return 1;
}

void CModuleGameMenu::LoadFonts() {
  int v;

  FontSetKerning((Font *)gVrmTable[17],
                 (u16)NameListFind((NameList *)gKernTables, "CENTURGI"), 0x15E);
  v = (u16)NameListFind((NameList *)gKernTables, "CENTURYG");
  FontSetKerning((Font *)gVrmTable[18], v, 1000);
  FontSetKerning((Font *)gVrmTable[19], v, 1000);
  gFontTable = KeyTableInit((KeyTable *)__builtin_new(0xC));
  KeyTableAlloc(gFontTable, 5);
  KeyTableAdd(gFontTable, (int)gVrmTable[17], 0);
  KeyTableAdd(gFontTable, (int)gVrmTable[18], 0);
  KeyTableAdd(gFontTable, (int)gVrmTable[19], 0);
  KeyTableAdd(gFontTable, (int)gVrmTable[16], 0);
  KeyTableAdd(gFontTable, (int)gVrmTable[20], 0);
  m_scene->SetupEnd();
  CModuleGameMenu::SetupScene();
}

int CModuleGameMenu::DisplayOn() {
  int r = VCALL1(this, 20, 1);
  Display *p = gDisplayTable.GetDisplay(m_display);

  if (p) {
    p->SelectScreen(((int *)m_scene)[2])->m_camera = (Camera *)m_camera;
  }
  return r;
}

int CModuleGameMenu::DisplayOff() {
  int v = VCALL(this, 21);
  int r = 0;

  if (v) {
    r = CModule::DisplayOff() != 0;
  }
  return r;
}

void CModuleGameMenu::Destroy() {
  Scene *a;

  if (m_camera) {
    __builtin_delete(m_camera);
    m_camera = 0;
  }
  if ((a = m_scene)) {
    if (a->m_sounds) {
      __builtin_vec_delete(a->m_sounds);
      m_scene->m_sounds = 0;
    }
    if (m_scene->m_eventSounds) {
      __builtin_vec_delete(m_scene->m_eventSounds);
      m_scene->m_eventSounds = 0;
    }
  }
}

void CModuleGameMenu::Stop() {
  InputReleaseAll(m_padHandlers, this);
  OptionBindingsFree();
  FreeScene();
  if (gFontTable) {
    KeyTableDelete(gFontTable, 3);
    gFontTable = 0;
  }
}

void CModuleGameMenu::FreeScene() {
  if (gSettingsRestartMenu == 10) {
    m_scene->Free(1, 0);
  }
}

int CModuleGameMenu::Draw() {
  CModuleKeep::Draw();
  if (m_drawScene) {
    m_scene->Draw(m_display);
  }
  return 1;
}

static inline int Bit23(int n) { return 1 << n; }

// The scene back to mode 0 and its flags 0 to 3 off
static inline void Reset23(void *p) {
  Scene *t = (Scene *)p;

  t->m_state = 0;
  t->m_prev = 0;
  t->m_flags = t->m_flags & ~Bit23(0) & ~Bit23(1) & ~Bit23(2) & ~Bit23(3);
}

char gGameMenuEndMenuName[] = "EndMenu";
char gGameMenuScoreResultsName[] = "SCORE_RESULTS";

/* The menu's frame: by the scene's mode, the key's record started (mode 0) or
 * the keys read (mode 6: back, a choice, the options), then the scene's flag
 * 0x40 from the state. */
int CModuleGameMenu::Frame() {
  GameMenuVars *k;
  char **v;
  char **names;
  int mode;
  int reset;
  int done;
  int quit;
  int on;
  int one;

  CModuleKeep::Frame();
  k = (GameMenuVars *)(m_scene->m_varBuf + 8);
  m_scene->Frame();
  {
    Scene *a = (Scene *)m_scene;

    a->m_04 = m_padEvents;
    mode = a->m_state;
  }
  {
    // read before the store to m_15C, which ends its value's life for global
    // CSE (read after it, the pointer is kept from here to the end and every
    // register after it changes)
    Scene *b = (Scene *)m_scene;

    m_drawScene = 1;
    reset = 0;
    if (b->m_state == 1 || b->m_state == 4) {
      v = (char **)b->m_prev;
    } else {
      v = (char **)b->m_page;
    }
  }
  names = v;
  done = 0;
  on = 1;
  one = 1;
  switch (mode) {
  case 0: {
    GameMenuKeys *l;

    if (m_shown == 1) {
      SfxStopRace();
    }
    if (m_shown == 3) {
      GameMenuKey *c = m_keys.Current();

      if (c && (c->m_10 & ~0xFFF) == 0x4000) {
        SfxStopRace();
      }
    }
    l = &m_keys;
    if ((u32)(m_shown - 2) < 2) {
      VCALL1V(this, 23, 1);
    }
    l->FindCurrent();
    if (m_keys.m_found != -1) {
      GameMenuKey *r = &m_keys.m_keys[m_keys.m_found];

      m_scene->ClearHistory();
      m_scene->SetPage((ScenePage *)r->m_page, 0);
      reset = 1;
      Reset23(m_scene);
      r->m_timeLeft = r->m_length;
      if (r->m_10 & 0xC00) {
        SfxStopRace();
      }
      if (r->m_10 & 3) {
        if (r->m_sound == -1) {
          MusicStop(0);
        } else {
          MusicPlay(r->m_sound, 1);
        }
      }
      m_keys.m_found = -1;
      m_shown = 3;
    } else if (m_shown == 3) {
      GameMenuKey *c = l->Current();

      if (c && !m_mr3->m_paused) {
        int f = c->m_10;
        int end = 0;

        if ((f & 0xC0) && c->m_timeLeft >= 0) {
          c->m_timeLeft -= gTimerElapsed;
          end = c->m_timeLeft < 0;
        }
        if ((f & 0x30) && MusicEnded()) {
          end = 1;
        }
        if (end && !l->FindNext()) {
          m_scene->OpenPage(gGameMenuEndMenuName, 0);
        }
      }
    }
    if (m_keysDelay == 0) {
      int i;

      for (i = 0; i < m_keysSet; i++) {
        m_scene->SetKey(12, i, (SceneKeyFn)GameMenuOptionKey);
      }
      m_keysSet = 0;
      m_keysDelay = -1;
    } else if (m_keysDelay != -1) {
      m_keysDelay--;
    }
    break;
  }
  case 4:
    InputReleaseAll(m_padHandlers, this);
    m_scene->KeysInit();
    m_scene->m_state = 3;
    if (m_keysCleared) {
      m_keysDelay = 10;
    }
    m_keysSet = m_keysToSet;
    break;
  case 6: {
    int &k34 = k->m_test;
    int &k00 = k->m_restart;
    int &k30 = k->m_changeTrack;
    int &k04 = k->m_restartReplay;
    int &k08 = k->m_retry;
    int &k0C = k->m_resume;
    int &k10 = k->m_exit;
    int &k14 = k->m_retire;
    int &k18 = k->m_replay;
    int &k1C = k->m_next;
    int &k20 = k->m_playBonus;
    int &k24 = k->m_gestionMoto;
    int &k28 = k->m_option;
    int &k2C = k->m_previousMenu;

    quit = 0;
    D_800CABB8 = k24;
    if (m_shown == 3) {
      reset = 1;
      m_keys.m_loopAfter = -1;
      if (m_keys.FindNext()) {
        Reset23(m_scene);
      } else {
        done = 1;
      }
    } else if (m_shown == 2) {
      done = 1;
      on = 0;
    } else if (k2C) {
      m_scene->SetPage((ScenePage *)m_keptPage, 0);
    } else if (!k34) {
      if (k00) {
        m_mr3->m_replaying = 0;
        done = 1;
        m_mr3->m_restart = one;
      } else if (k08) {
        gGameRetries++;
        m_mr3->m_replaying = 0;
        done = 1;
        m_mr3->m_restart = one;
      } else if (k18) {
        m_mr3->m_replaying = one;
        m_mr3->m_restart = one;
        done = 1;
        m_keptPage = (int)m_scene->m_page;
      } else if (!k04) {
        if (k0C || m_140) {
          done = 1;
          m_140 = 0;
          m_resumeWait = 10;
          m_keysCleared = 0;
        } else if (k30) {
          quit = 1;
          gSettingsRestartMenu = 4;
        } else if (k10) {
          quit = 1;
        } else if (k14) {
          gGameRaceFinished = 0;
          if (m_mr3->m_race->m_mode & 0xA8) {
            gSettingsRestartMenu = 6;
          }
          quit = 1;
        }
      }
    }
    if (k1C) {
      quit = 1;
    }
    if (quit) {
      m_scene->Free(1, 0);
      m_mr3->EndRace();
    } else {
      if (m_mr3->m_restart) {
        Mr3ScriptStop(m_mr3->m_script, m_mr3);
      }
      if (done) {
        if (on) {
          SfxRestartRace();
        }
        VCALL1V(m_mr3, 22, 1);
        Reset23(m_scene);
        VCALL1V(this, 22, 0);
        VCALL1V(this, 23, 0);
        if (one) {
          VCALL1V(m_mr3, 24, 1);
          VCALL1V(this, 24, 0);
        }
        m_drawScene = 0;
      }
    }
    m_scene->m_state = 0;
    m_scene->m_prev = 0;
    m_scene->ClearHistory();
    m_shown = 0;
    m_scene->SetKey(0, 0, 0);
    m_scene->SetKey(0, 1, 0);
    k34 = 0;
    k00 = 0;
    k30 = 0;
    k04 = 0;
    k08 = 0;
    k0C = 0;
    k10 = 0;
    k14 = 0;
    k18 = 0;
    k1C = 0;
    k20 = 0;
    k24 = 0;
    k28 = 0;
    k2C = 0;
    break;
  }
  }
  {
    int b = 0;
    Scene *s = (Scene *)m_scene;

    if (m_shown == 1 || m_shown == 3) {
      b = 1;
    }
    s->m_flags = (s->m_flags & ~0x40) | (b << 6);
  }
  if (m_shown == 3) {
    GameMenuKey *c = m_keys.Current();

    if (c && (c->m_10 & ~0xFFF) == 0x1000) {
      m_scene->m_flags &= ~0x40;
    }
  }
  if (reset && names && !strncmp(*v, gGameMenuScoreResultsName, 13)) {
    m_mr3->HidePlaces();
  }
  if (m_display != -1) {
    gDisplayTable.Get(m_display)->m_used |= 1;
  }
  return 1;
}

/* Was chunk_24: the results pages (docs/matching/issue-25-langimg-chunk24.md).
 */

extern "C" {
// gGameState's m_seats (gamestate.h: its users declare it)
extern Seat gGameSeats[];
}

int CModuleGameMenuAttach(void) { return 1; }

int CModuleGameMenuDetach(void) { return 1; }

char gGameMenuScoreTop5Name[] = "Score_Top5";
char gGameMenuNbItem[] = "f_nb (1)";
char gGameMenuNumberItemFormat[] = "f_%d (1)";
char gGameMenuNameItemFormat[] = "f_name%d (1)";
char gGameMenuNameFormat[] = "name%d";
char gGameMenuScoreItemFormat[] = "f_score%d (1)";
char gGameMenuTimeFormat[] = "%2d:%02d:%02d";
char gGameMenuNoTimeText[] = "--:--:--";
char gGameMenuValueFormat[] = "%5d";
char gGameMenuBtnameItem_def[] asm("gGameMenuBtnameItem") = "f_btname";
char gGameMenuBtnameName[] = "btname";
char gGameMenuBtimeItem_def[] asm("gGameMenuBtimeItem") = "f_btime";
char gGameMenuPheukItem[] = "f_pheuk (1)";

// The results screen: each line's place, name, flag and time, then the best
// lap's.
void CModuleGameMenu::ShowResults(Race *r) {
  char buf[16];
  int mn, sec, cs;
  Scene *s;
  VtEntry *v;
  RecordTable *res;
  int f;

  SfxStopRace();
  gRumbleOn = 0;
  m_shown = 3;
  if (m_keys.FindFrom(0)) {
    s = m_scene;
    m_shown = 3;
    s->m_state = 0;
    s->m_prev = 0;
    f = s->m_flags;
    f &= ~1;
    f &= ~2;
    f &= ~4;
    f &= ~8;
    s->m_flags = f;
    v = &m_vtable[24];
    ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 1);
    v = &m_vtable[22];
    ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 1);
    res = r->m_record;
    if (res) {
      ScenePage *d = m_scene->FindPage(gGameMenuScoreTop5Name);
      MenuEntry *e;
      MenuEntry *c =
          (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuNbItem, -1);
      Record *l;
      EntryData *t;
      int i, on;

      if (c) {
        if (gGameSettingsSmall == 5) {
          c->m_04 &= ~2;
        } else {
          c->m_04 |= 2;
        }
      }
      for (i = 0; i < 5; i++) {
        l = &res->m_best[i];
        on = l->m_racer != -1;
        sprintf(buf, gGameMenuNumberItemFormat, i + 1);
        t = ((MenuEntry *)CobjetListFind(d->m_objects, buf, -1))->m_data;
        t->m_0C[1] = 0;
        t->m_0C[0] = i + '1';
        sprintf(buf, gGameMenuNameItemFormat, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        e->m_data->m_0C = (char *)l->m_name;
        if (((s8 *)l->m_name)[0]) { // read signed, as the original
          e->m_04f.m_flags |= 2;
        } else {
          e->m_04f.m_flags &= ~2;
        }
        sprintf(buf, gGameMenuNameFormat, i + 1);
        d->WidgetTextSelect(buf, on, 1);
        sprintf(buf, gGameMenuScoreItemFormat, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        if (res->m_lowFirst) {
          if (TimeSplit(l->m_value, &mn, &sec, &cs)) {
            SetText(d, e, gGameMenuTimeFormat, mn, sec, cs)->m_04f.m_flags |= 2;
          } else {
            SetText(d, e, gGameMenuNoTimeText)->m_04f.m_flags |= 2;
          }
        } else {
          if (l->m_value != 0) {
            if (l->m_value != -1) {
              SetText(d, e, gGameMenuValueFormat, l->m_value)->m_04f.m_flags |=
                  2;
              continue;
            }
          }
          e->m_04f.m_flags &= ~2;
        }
      }
      l = &res->m_one;
      on = l->m_racer != -1;
      memcpy(buf, gGameMenuBtnameItem, 9);
      e = (MenuEntry *)CobjetListFind(d->m_objects, buf, strlen(buf));
      t = e->m_data;
      if (!res->m_lowFirst || gGameMode == 2) {
        e->m_04f.m_flags &= ~2;
      } else {
        e->m_04f.m_flags |= 2;
      }
      t->m_0C = (char *)l->m_name;
      d->WidgetTextSelect(gGameMenuBtnameName, on, 1);
      memcpy(buf, gGameMenuBtimeItem, 8);
      e = (MenuEntry *)CobjetListFind(d->m_objects, buf, strlen(buf));
      if (res->m_lowFirst && gGameMode != 2) {
        e->m_04f.m_flags |= 2;
        if (TimeSplit(l->m_value, &mn, &sec, &cs)) {
          SetText(d, e, gGameMenuTimeFormat, mn, sec, cs);
        } else {
          SetText(d, e, gGameMenuNoTimeText);
        }
      } else {
        e->m_04f.m_flags &= ~2;
      }
      e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuPheukItem, -1);
      if (!res->m_lowFirst || gGameMode == 2) {
        e->m_04f.m_flags &= ~2;
      } else {
        e->m_04f.m_flags |= 2;
      }
      if (on) {
        d->m_state = 5;
      }
    }
    FillScore(r);
    return;
  }
  m_shown = 0;
}

void CModuleGameMenu::FillScore(Race *r) {
  Scene *s = m_scene;
  ScenePage *d;

  if (s->m_state == 1 || s->m_state == 4) {
    d = s->m_prev;
  } else {
    d = s->m_page;
  }
  if (d) {
    if (!strcmp(d->m_name, gGameMenuScoreResultsName)) {
      FillResults(r, d);
    } else if (!strcmp(d->m_name, "SCORE_ENDRACE")) {
      FillEndRace(r, d);
    } else if (!strcmp(d->m_name, "SCORE_TOP5")) {
      FillTop5(r, d);
    } else if (!strcmp(d->m_name, "SCORE_CHAMP")) {
      FillChamp(r, d);
    }
  }
}

char gGameMenuLabel1Item[] = "f_label1 (1)";
char gGameMenuLabel2Item[] = "f_label2 (1)";
char gGameMenuLabel3Item[] = "f_label3 (1)";
char gGameMenuValue1Item[] = "f_value1 (1)";
char gGameMenuValue2Item[] = "f_value2 (1)";
char gGameMenuValue3Item[] = "f_value3 (1)";
char gGameMenuIntFormat[] = "%d";
char gGameMenuIntStrFormat[] = "%d %s";
char gGameMenuFond2Item[] = "fond2 (1)";
char gGameMenuFond3Item[] = "fond3 (1)";

// The race's summary: the place, the time and the best lap.
void CModuleGameMenu::FillResults(Race *r, ScenePage *d) {
  int f[3];
  char buf[16];
  MenuEntry *pl, *tm, *bl, *pn, *tn, *bn;
  RaceEntry *b;
  int k;

  memset(f, 0, sizeof(f));
  pl = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuLabel1Item, -1);
  tm = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuLabel2Item, -1);
  bl = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuLabel3Item, -1);
  pn = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuValue1Item, -1);
  tn = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuValue2Item, -1);
  bn = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuValue3Item, -1);
  pl->m_04f.m_flags &= ~2;
  tm->m_04f.m_flags &= ~2;
  bl->m_04f.m_flags &= ~2;
  pn->m_04f.m_flags &= ~2;
  tn->m_04f.m_flags &= ~2;
  bn->m_04f.m_flags &= ~2;
  k = r->m_humanEntries[0];
  if (k != -1) {
    b = 0;
    if (k >= 0) {
      b = &r->m_entries[k];
    }
    if (b) {
      int n = 0;
      RaceEntry *e0 = r->m_entries;
      RaceEntry *p = e0 + 4;

      do {
        if (((u32)p->m_flags >> 6) & 1) {
          n++;
        }
      } while (p-- != e0);
      if (n >= 2 && !(r->m_mode & 0x3D)) {
        int place = r->m_placeOf[k];

        if (place >= 3) {
          SetMr3Text(d, pl, 0x23)->m_04f.m_flags |= 2;
          SetText(d, pn, gGameMenuIntFormat, place + 1)->m_04f.m_flags |= 2;
          f[0] = 1;
        }
      }
      if (r->m_mode != 0x10 && r->m_mode != 4) {
        if (TimeToStr(buf, b->m_time, 0)) {
          SetMr3Text(d, tm, 0x24)->m_04f.m_flags |= 2;
          SetText(d, tn, buf)->m_04f.m_flags |= 2;
          f[1] = 1;
        }
      }
      if (r->m_mode == 0x10) {
        SetMr3Text(d, bl, 0x2B)->m_04f.m_flags |= 2;
        SetText(d, bn, gGameMenuIntStrFormat, b->m_points, m_mr3->Text(0x31))
            ->m_04f.m_flags |= 2;
        f[2] = 1;
      } else if (r->m_mode == 4) {
        if (TimeToStr(buf, b->m_time, 0)) {
          SetMr3Text(d, bl, 0x24)->m_04f.m_flags |= 2;
          SetText(d, bn, buf)->m_04f.m_flags |= 2;
          f[2] = 1;
        }
      } else if (!(r->m_mode & 0x3C)) {
        u32 best = (u32)-1;
        int i;

        for (i = r->m_laps - 1; i >= 0; i--) {
          if (i > 0 || !r->m_settings->m_lapZeroNoBest) {
            u32 t = r->m_lapTimes[k][i];

            if (t != (u32)-1 && (t < best || best == (u32)-1)) {
              best = t;
            }
          }
        }
        if (best != (u32)-1) {
          TimeToStr(buf, best, 0);
          SetMr3Text(d, bl, 0x2E)->m_04f.m_flags |= 2;
          SetText(d, bn, buf)->m_04f.m_flags |= 2;
          f[1] = 1;
        } else {
          bn->m_04f.m_flags &= ~2;
        }
      }
    }
  }
  {
    MenuEntry *a =
        (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuFond2Item, -1);
    MenuEntry *c =
        (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuFond3Item, -1);

    if (f[0]) {
      a->m_04 |= 2;
      c->m_04 &= ~2;
    } else {
      c->m_04 |= 2;
      a->m_04 &= ~2;
    }
  }
}

char gGameMenuOvItemFormat[] = "f_ov%d (1)";

/* The five bikes' lines: number, name, model and time or state. The time's two
 * sources as one test (`w->m_304 || state == 3`, the time chosen by a ternary
 * on the same flag), the states as an if/else chain, and the kind compared
 * through a (short) cast (as an int bitfield compare GCC masks it with andi;
 * the original shifts it out). */
void CModuleGameMenu::FillEndRace(Race *r, ScenePage *d) {
  char buf[16];
  int i;

  for (i = 0; i < 5; i++) {
    int k = r->m_byPlace[i];
    RaceEntry *b = 0;
    RaceEntry *on;
    MenuEntry *e;
    EntryData *ed;

    if (k >= 0) {
      b = &r->m_entries[k];
    }
    sprintf(buf, gGameMenuOvItemFormat, i + 1);
    e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
    on = b;
    if (on) {
      e->m_04f.m_flags |= 2;
    } else {
      e->m_04f.m_flags &= ~2;
    }
    sprintf(buf, gGameMenuNumberItemFormat, i + 1);
    e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
    ed = e->m_data;
    if (on) {
      ed->m_0C[1] = 0;
      ed->m_0C[0] = i + '1';
      e->m_04f.m_flags |= 2;
      e->m_colour = 0xFFFFFF;
    } else {
      e->m_04f.m_flags &= ~2;
    }
    sprintf(buf, gGameMenuNameItemFormat, i + 1);
    e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
    if (on) {
      SetText(d, e, b->m_name);
      e->m_colour = 0xFFFFFF;
      e->m_04f.m_flags |= 2;
      if ((short)b->m_bits.m_kind == 1) {
        e->m_colour = 0xFFFF;
      } else {
        e->m_colour = 0xFFFFFF;
      }
    } else {
      e->m_04f.m_flags &= ~2;
    }
    sprintf(buf, gGameMenuScoreItemFormat, i + 1);
    e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
    if (on) {
      CModuleMr3 *w = m_mr3;
      int t;

      if (w->m_replaying || b->m_flagBytes[1] == 3) {
        t = w->m_replaying ? r->m_endTimes[k] : b->m_time;
        if (t != -1) {
          int mn, sec, cs;

          TimeSplit(t, &mn, &sec, &cs);
          SetText(d, e, gGameMenuTimeFormat, mn, sec, cs);
        } else {
          SetText(d, e, gGameMenuNoTimeText);
        }
      } else if (b->m_flagBytes[1] == 2) {
        int m = w->m_frames & 3;

        if (m == 0) {
          SetText(d, e, "-   ");
        } else if (m == 1) {
          SetText(d, e, " -  ");
        } else if (m == 2) {
          SetText(d, e, "  - ");
        } else {
          SetText(d, e, "   -");
        }
      } else if (b->m_flagBytes[1] == 1) {
        SetText(d, e, "----");
      } else if (b->m_flagBytes[1] == 4) {
        char *str = w->Text(0x29);

        if (str) {
          SetText(d, e, str);
        } else {
          SetText(d, e, "****");
        }
      }
      if ((short)b->m_bits.m_kind == 1) {
        e->m_colour = 0xFFFF;
      } else {
        e->m_colour = 0xFFFFFF;
      }
      e->m_04f.m_flags |= 2;
    } else {
      e->m_04f.m_flags &= ~2;
    }
  }
}

void CModuleGameMenu::FillTop5(Race *r, ScenePage *d) {
  char buf[16];
  RecordTable *base = r->m_record;
  char *name = base->m_best[0].m_name;
  int *id = &base->m_best[0].m_value;
  int i;
  MenuEntry *e;

  for (i = 0; i < 5; i++) {
    if (id && *id != -1) {
      sprintf(buf, gGameMenuNameItemFormat, i + 1);
      e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
      RecordNameSet(name, e->m_data->m_0C);
    }
    name += 12;
    id += 3;
  }
  e = (MenuEntry *)CobjetListFind(d->m_objects, "f_btname (1)", -1);
  RecordNameSet(base->m_one.m_name, e->m_data->m_0C);
}

// Each of the five places' lines: the bike's name, its place digit and its
// time. The kind's test picks between two identical calls: GCC cross-jumps them
// after reload and the test's sll/sra stay, as in the original.
void CModuleGameMenu::FillChamp(Race *r, ScenePage *d) {
  char buf[16];
  int i;

  for (i = 0; i < 5; i++) {
    int k = r->m_rankByPoints[i];
    Seat *t;
    RaceEntry *b;
    int on;
    MenuEntry *e;
    EntryData *ed;

    if (k != -1) {
      RaceEntry *x;

      t = &gGameSeats[k];
      x = 0;
      if (k >= 0) {
        x = &r->m_entries[k];
      }
      b = x;
    } else {
      t = 0;
      b = 0;
    }
    on = 0;
    if (t) {
      on = t->m_rank != 0;
    }
    sprintf(buf, gGameMenuNameItemFormat, i + 1);
    e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
    ed = e->m_data;
    if (on) {
      e->m_04f.m_flags |= 2;
      if ((b->m_flags << 26 >> 27) == 1) {
        SetText(d, e, b->m_name);
      } else {
        SetText(d, e, b->m_name);
      }
    } else {
      e->m_04f.m_flags &= ~2;
    }
    on = on && ((s8 *)ed->m_0C)[0];
    sprintf(buf, gGameMenuNumberItemFormat, i + 1);
    e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
    ed = e->m_data;
    ed->m_0C[1] = 0;
    if (on && k != -1) {
      e->m_04f.m_flags |= 2;
      ed->m_0C[0] = i + '1';
    } else {
      e->m_04f.m_flags &= ~2;
    }
    sprintf(buf, gGameMenuScoreItemFormat, i + 1);
    e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
    if (on && b) {
      e->m_04f.m_flags |= 2;
      SetText(d, e, "%4d", b->m_points);
    } else {
      e->m_04f.m_flags &= ~2;
    }
  }
}

void CModuleGameMenu::OpenPage(char *name, int idx) {
  ScenePage *d;
  MenuEntry *a, *b;
  Scene *s;
  VtEntry *v;
  int f;

  m_scene->ClearHistory();
  d = m_scene->OpenPage(name, 0);
  if (!d) {
    return;
  }
  a = (MenuEntry *)CobjetListFind(d->m_objects, "fond (1)", -1);
  b = (MenuEntry *)CobjetListFind(d->m_objects, "fonda (1)", -1);
  if (b) {
    if (a) {
      if (gGameMode == 8) {
        a->m_04 &= ~2;
        b->m_04 |= 2;
      } else {
        a->m_04 |= 2;
        b->m_04 &= ~2;
      }
    } else {
      b->m_04 |= 2;
    }
  } else if (a) {
    a->m_04 |= 2;
  }
  if (!stricmp(d->m_name, "QA_ELIMINATED")) {
    Widget *p = d->FindWidget("RETRY");
    Widget *q = d->FindWidget("Retire");

    if (p && q) {
      if (gGameRetries >= 3) {
        ScriptOp *r;

        ((WidgetWord *)p)->m_state = 0;
        q->m_action = 3;
        r = d->m_groups[1].m_lists->m_init.m_ops;
        r->m_op = 0;
        switch (r->m_kind) {
        case 2:
        case 3:
          *(int *)r->m_value = 0;
          break;
        case 4:
          r->m_value = 0;
          break;
        }
      } else {
        ((WidgetWord *)p)->m_state = 1;
      }
    }
  }
  if (idx != -1) {
    SetMr3TextNamed(d, "f_title (1)", idx);
  }
  s = m_scene;
  s->m_state = 0;
  s->m_prev = 0;
  f = s->m_flags;
  f &= ~1;
  f &= ~2;
  f &= ~4;
  f &= ~8;
  s->m_flags = f;
  SfxStopRace();
  gRumbleOn = 0;
  v = &m_vtable[24];
  ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 1);
  v = &m_vtable[22];
  ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 1);
  v = &m_vtable[23];
  ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 1);
}

void CModuleGameMenu::OpenMenu(char *name, int idx, int unused) {
  OpenPage(name, idx);
  m_shown = 1;
  SfxStopRace();
}

/* As CModuleGameMenu::OpenPage, from outside: skipped within 2000 of the last
 * one (unless forced) or while busy. */
void CModuleGameMenu::ShowCaption(char *name, int x, int y, int e, int force,
                                  int g) {
  Scene *s;
  VtEntry *v;
  int f, b;
  int on;

  if (m_captionShown != -1 && gTimerGameTime - m_captionShown <= 2000 &&
      !force) {
    return;
  }
  b = m_f.m_visible;
  if (b) {
    return;
  }
  if (m_shown) {
    return;
  }
  m_scene->ClearHistory();
  if (!m_scene->OpenPage(name, 0)) {
    return;
  }
  s = m_scene;
  s->m_state = 0;
  s->m_prev = 0;
  f = s->m_flags;
  f &= ~1;
  f &= ~2;
  f &= ~4;
  f &= ~8;
  s->m_flags = f;
  v = &m_vtable[24];
  ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, 0);
  v = &m_vtable[22];
  // The second call's 1 in a variable: with the literal, GCC sets the flag
  // below to 1 and then -1 over it; the original has two arms. The fifth
  // argument stored first, then x, as the original loads it before storing x
  // (the permuter's find).
  on = 1;
  ((void (*)(void *, int))v->m_func)((char *)this + v->m_delta, on);
  m_captionArg = e;
  m_captionTime = x;
  m_captionFill = y ? -1 : 1;
  m_shown = 2;
  m_captionSprite = g;
}

// qsort's comparison of two riders' words, (total time << 8) | index
// (CModuleGameMenu::FillResultPages)
int GameMenuCompareTotals(const void *a, const void *b) {
  return (*(int *)a & ~7) - (*(int *)b & ~7);
}

/* Was chunk_25: a list of six entries, a class keeping five globals
 * (CModuleKeep), an array of eight items
 * (docs/matching/issue-26-langimg-chunk25.md) */

// The five globals set from the object's copies
static inline void Restore25(CModuleKeep *k) {
  gCobjetAnims = k->m_anims;
  gFarScaledObjects = k->m_objects;
  gModels = k->m_models;
  D_800CBE90 = k->m_7C;
  D_800CBE94 = k->m_80;
}

static inline void Clear25(void) {
  gCobjetAnims = 0;
  gFarScaledObjects = 0;
  gModels = 0;
  D_800CBE90 = 0;
  D_800CBE94 = 0;
}

extern "C" {}

// A bike of the run by its index, if any
// The race's best lap: its record's time, read unsigned (-1 for none)
#define RACE_BEST24(r) (*(u32 *)(r)->m_bestLap)

static inline RaceEntry *RaceEntryAt24(Race *r, int i) {
  RaceEntry *b = 0;

  if (i >= 0) {
    b = &r->m_entries[i];
  }
  return b;
}

// A bike's name, with its number for some. The name and number read into locals
// before the call: the format's lui then comes before the stack arguments'
// stores, as the original's (group D61)
#define BIKENAME25(o, d, e, b)                                                 \
  {                                                                            \
    int kind = (b)->m_bits.m_kind;                                             \
    if (kind == 1) {                                                           \
      char *nm = (b)->m_name;                                                  \
      int no = (b)->m_recordName;                                              \
      o->SetText(d, e, gGameMenuNameParenFormat, nm, no);                      \
    } else {                                                                   \
      o->SetText(d, e, (b)->m_name);                                           \
    }                                                                          \
  }

// The game state declared 8 bytes long, as -G8 small data: GCC adds the slot's
// index before the table's address, as the original (934 off to 540). A seat is
// read as the first seat of the state 8 bytes on per index
// (CARDS25(i)->m_seats[0]): the original keeps the base without 0x15B0 and
// folds 0x15B1 into each load (115 to 113 aligned)
extern Seat gGameStateBySeat[1] __asm__("gGameState");
#define CARDS25(i) ((GameState *)&gGameStateBySeat[i])
char gGameMenuReplayReplayName[] = "REPLAY_REPLAY";
char gGameMenuBeslapItem[] = "f_beslap (1)";
char gGameMenuNamedTimeFormat[] = "%s   %2d:%02d:%02d";
char gGameMenuBandbas2Item[] = "f_bandbas2 (1)";
char gGameMenuReslapItem[] = "f_reslap (1)";
char gGameMenuReplayClastourName[] = "REPLAY_CLASTOUR";
char gGameMenuPosItemFormat[] = "f_pos%d (1)";
char gGameMenuTempsItemFormat[] = "f_temps%d (1)";
char gGameMenuNum1Item[] = "f_num1 (1)";
char gGameMenuNum2Item[] = "f_num2 (1)";
char gGameMenuCircuiItem[] = "f_circui (1)";
char gGameMenuNameParenFormat[] = "%s (%s)";
char gGameMenuReplayDifpilotName[] = "REPLAY_DIFPILOT";
char gGameMenuName1Item[] = "f_name1 (1)";
char gGameMenuName2Item[] = "f_name2 (1)";
char gGameMenuTeam1Item[] = "f_team1 (1)";
char gGameMenuTeam2Item[] = "f_team2 (1)";
char gGameMenuEcurie1Item[] = "f_ecurie1 (1)";
char gGameMenuEcurie2Item[] = "f_ecurie2 (1)";
char gGameMenu9c419136Item[] = "f_9c419136 (1)";
char gGameMenuDbe1ebe6Item[] = "f_dbe1ebe6 (1)";
char gGameMenu02b4d698Item[] = "f_02b4d698 (1)";
char gGameMenuShortTimeFormat[] = "%2d:%02d";
char gGameMenuReplayPiloteName[] = "REPLAY_PILOTE";
char gGameMenuTeamItem[] = "f_team (1)";
char gGameMenuRankItem[] = "f_rank (1)";
char gGameMenuAgeItem[] = "f_age (1)";
char gGameMenuPaysItem[] = "f_pays (1)";
char gGameMenuBandhautItem[] = "f_bandhaut";
char gGameMenuReplayPresentName[] = "REPLAY_PRESENT";
char gGameMenuTwoStrFormat[] = "%s %s";
char gGameMenuBestLapFormat[] = "Best lap %s";
char gGameMenuLapItem[] = "f_lap (1)";
char gGameMenuKlmItem[] = "f_klm (1)";
char gGameMenuParenFormat[] = "(%s)";
char gGameMenuTrackItem[] = "f_track (1)";
char gGameMenuReplayBestlapName[] = "REPLAY_BESTLAP";
char gGameMenuReplayStartingName[] = "REPLAY_STARTING";
char gGameMenuOvalItemFormat[] = "f_oval%d (1)";

// Group D61 (101 -> 56 aligned): first declared after the first loop, the stack
// arguments in locals, the sprites' entries as block locals. Group D63 (56 -> 1
// aligned): one e for every arm, the run's time split in an if/else, n = 0
// after the calls. Group D65: the team line's text and count in locals
// (matched).
/* The results' screens filled in, each by its definition's name: the
 * player's best lap and place, the places and times of a race, a duel's,
 * a bike's best lap, team and place, the run's best lap and course. */
void CModuleGameMenu::FillResultPages(Race *r) {
  char buf[16];
  MenuEntry *e3[5];
  MenuEntry *e2[5];
  MenuEntry *e1[5];
  MenuEntry *e4[5];
  u32 list[5];
  int done[5];
  Scene *s = m_scene;
  ScenePage *d;
  // One entry variable for all the arms: its pseudo then sums their references
  // and lives, and the duel's and bike's arms give their bikes $s0 before it,
  // as the original's (group D63)
  MenuEntry *e;

  if (s->m_state == 1 || s->m_state == 4) {
    d = s->m_prev;
  } else {
    d = s->m_page;
  }
  if (m_shown != 2 || !d || m_f.m_visible >= 0) {
    return;
  }
  if (m_captionTime < 0 || (m_captionTime -= gTimerFrameMs) < 0) {
    m_captionShown = gTimerGameTime;
    m_scene->OpenPage(gGameMenuEndMenuName, 0);
    return;
  }
  if (!m_captionFill) {
    return;
  }
  if (!strcmp(d->m_name, gGameMenuReplayReplayName)) {
    int mn, sec, cs;
    e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuBeslapItem, -1);
    int f;
    RaceEntry *b;

    e->m_04f.m_flags &= ~2;
    f = 0;
    if (~RACE_BEST24(r) && TimeSplit(RACE_BEST24(r), &mn, &sec, &cs)) {
      s8 *t = (s8 *)m_mr3->Text(0x2E);

      if (t && *t) {
        SetText(d, e, gGameMenuNamedTimeFormat, t, mn, sec, cs);
        f = 1;
        e->m_04f.m_flags |= 2;
      }
    }
    e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuBandbas2Item, -1);
    if (f) {
      e->m_04f.m_flags |= 2;
    } else {
      e->m_04f.m_flags &= ~2;
    }
    b = RaceEntryAt24(r, m_captionArg);
    e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuReslapItem, -1);
    if (b) {
      int n;

      e->m_04f.m_flags |= 2;
      n = r->m_laps - b->m_lap;
      if (n >= 2) {
        s8 *t = (s8 *)m_mr3->Text(0x4C);

        if (t && *t) {
          char *p = IntToStr(&gTextBuf, n);

          *p = ' ';
          do {
            strcpy(p + 1, (char *)t);
          } while (0);
          SetText(d, e, &gTextBuf);
        } else {
          e->m_04f.m_flags &= ~2;
        }
      } else if (n == 1) {
        s8 *t = (s8 *)m_mr3->Text(0x2D);

        if (t && *t) {
          SetText(d, e, (char *)t);
        } else {
          e->m_04f.m_flags &= ~2;
        }
      } else {
        e->m_04f.m_flags &= ~2;
      }
    } else {
      e->m_04f.m_flags &= ~2;
    }
  } else if (!strcmp(d->m_name, gGameMenuReplayClastourName)) {
    int i, n, laps, last, mn, sec, cs;
    u32 sum;

    for (i = 0; i < 5; i++) {
      sprintf(buf, gGameMenuOvItemFormat, i + 1);
      e3[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
      e3[i]->m_04f.m_flags &= ~2;
      sprintf(buf, gGameMenuPosItemFormat, i + 1);
      e2[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
      e2[i]->m_04f.m_flags &= ~2;
      sprintf(buf, gGameMenuNameItemFormat, i + 1);
      e1[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
      e1[i]->m_04f.m_flags &= ~2;
      if (i == 0) {
        e1[0]->m_colour = 0xFFFF;
      }
      sprintf(buf, gGameMenuTempsItemFormat, i + 1);
      e4[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
      e4[i]->m_04f.m_flags &= ~2;
      if (i == 0) {
        e4[0]->m_colour = 0xFFFF;
      }
    }
    // first declared here, after the first loop: its pseudo then comes after
    // the loop's hoisted addresses and its spill slot after theirs (0xFC), as
    // the original's (group D61)
    u32 first = (u32)-1;
    laps = m_captionArg;
    last = laps - 1;
    SetTextNamed(d, gGameMenuNum1Item, gGameMenuIntFormat, laps);
    SetTextNamed(d, gGameMenuNum2Item, gGameMenuIntFormat, r->m_laps);
    SetTextNamed(d, gGameMenuCircuiItem, r->m_settings->m_trackName);
    strupr(&gTextBuf);
    // n = 0 after the calls: scheduled after the first call's arguments, as the
    // original's
    n = 0;
    for (i = 0; i < 5; i++) {
      int k = last;
      RaceEntry *b = RaceEntryAt24(r, i);

      if (b && ((u32)b->m_flags >> 6) & 1) {
        sum = 0;
        done[i] = 1;
        do {
          u32 t = r->m_endLapTimes[i][k];

          // a lap not run counts 200000 (the -1 added)
          if (t == (u32)-1) {
            sum += 200000 + t;
            done[i] = 0;
          } else {
            sum += t;
          }
        } while (--k >= 0);
        if (sum != (u32)-1) {
          list[n++] = (sum << 8) | i;
        }
      }
    }
    if (n >= 2) {
      qsort(list, n, 4, GameMenuCompareTotals);
    }
    if (n > 0) {
      for (i = 0; i < n; i++) {
        u32 v = list[i];
        int k = v & 0xFF;
        RaceEntry *b;

        sum = v >> 8;
        b = RaceEntryAt24(r, k);

        BIKENAME25(this, d, e1[i], b);
        e1[i]->m_04f.m_flags |= 2;
        if (done[k]) {
          // dt set in an if/else (and no do around the else arm's store): this
          // arm's flags build their own -0x800 and the else arm's reuse e1's,
          // as the original's (group D63)
          u32 dt;

          if (first == (u32)-1) {
            dt = sum;
            first = dt;
          } else {
            dt = sum - first;
          }
          if (TimeSplit(dt, &mn, &sec, &cs)) {
            SetText(d, e4[i], gGameMenuTimeFormat, mn, sec, cs);
            e4[i]->m_04f.m_flags |= 2;
          }
        } else {
          SetText(d, e4[i], gGameMenuNoTimeText);
          e4[i]->m_04f.m_flags |= 2;
        }
        e3[i]->m_04f.m_flags |= 2;
        e2[i]->m_04f.m_flags |= 2;
      }
    }
  } else if (!strcmp(d->m_name, gGameMenuReplayDifpilotName)) {
    int mn, sec, cs;
    Mr3Pair *p = (Mr3Pair *)m_captionArg; // the caption's argument
                                          // (chunk_35: the racers' gap)
    int a = p->m_behind;
    int c = p->m_ahead;
    RaceEntry *b0 = RaceEntryAt24(r, a);
    RaceEntry *b1 = RaceEntryAt24(r, c);
    GameState *sa;
    EntryData *t;

    e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuName1Item, -1);
    BIKENAME25(this, d, e, b0);
    e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuName2Item, -1);
    BIKENAME25(this, d, e, b1);
    sa = CARDS25(a);
    SetListText(d, gGameMenuTeam1Item, sa->m_seats[0].m_bike);
    SetListText(d, gGameMenuTeam2Item, CARDS25(c)->m_seats[0].m_bike);
    // The sprites' entries as block locals: they don't live across a call, so
    // they stay in $a3, as the original's; e (the names' and the time's) takes
    // $s1 (group D61)
    {
      MenuEntry *e =
          (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuEcurie1Item, -1);

      if (m_captionSprite) {
        e->m_04 |= 2;
        d->SetSprite((Cobjet *)e, m_bikeSprites[sa->m_seats[0].m_bike]);
      } else {
        e->m_04 &= ~2;
      }
    }
    {
      MenuEntry *e =
          (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuEcurie2Item, -1);

      if (m_captionSprite) {
        e->m_04 |= 2;
        d->SetSprite((Cobjet *)e, m_bikeSprites[CARDS25(c)->m_seats[0].m_bike]);
      } else {
        e->m_04 &= ~2;
      }
    }
    t = ((MenuEntry *)CobjetListFind(d->m_objects, gGameMenu9c419136Item, -1))
            ->m_data;
    t->m_0C[0] = p->m_behindPlace + '1';
    t->m_0C[1] = 0;
    t = ((MenuEntry *)CobjetListFind(d->m_objects, gGameMenuDbe1ebe6Item, -1))
            ->m_data;
    t->m_0C[0] = p->m_aheadPlace + '1';
    t->m_0C[1] = 0;
    e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenu02b4d698Item, -1);
    TimeSplit(p->m_aheadTime - p->m_behindTime, &mn, &sec, &cs);
    if (mn > 0) {
      SetText(d, e, gGameMenuTimeFormat, mn, sec, cs);
    } else {
      SetText(d, e, gGameMenuShortTimeFormat, sec, cs);
    }
  } else if (!strcmp(d->m_name, gGameMenuReplayPiloteName)) {
    int i = m_captionArg;
    RaceEntry *b = RaceEntryAt24(r, i);

    if (b) {
      int mn, sec, cs;
      e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuBeslapItem, -1);
      MenuEntry *e5;
      GameState *sl;

      e->m_04f.m_flags &= ~2;
      if (!gGameDemo) {
        int k = m_mr3->m_race->m_laps - 1;
        u32 best = (u32)-1;

        for (; k >= 0; k--) {
          u32 t = r->m_endLapTimes[i][k];

          if (t && t != (u32)-1 && (best == (u32)-1 || t < best)) {
            best = t;
          }
        }
        if (best && TimeSplit(best, &mn, &sec, &cs)) {
          s8 *t = (s8 *)m_mr3->Text(0x2E);

          if (t && *t) {
            SetText(d, e, gGameMenuNamedTimeFormat, t, mn, sec, cs);
            e->m_04f.m_flags |= 2;
          }
        }
      }
      sl = CARDS25(i);
      SetListText(d, gGameMenuTeamItem, sl->m_seats[0].m_bike);
      {
        MenuEntry *e =
            (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuEcurie1Item, -1);

        if (m_captionSprite) {
          e->m_04 |= 2;
          d->SetSprite((Cobjet *)e, m_bikeSprites[sl->m_seats[0].m_bike]);
        } else {
          e->m_04 &= ~2;
        }
      }
      e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuName2Item, -1);
      BIKENAME25(this, d, e, b);
      if (r->m_placeOf[i] != -1) {
        SetTextNamed(d, gGameMenuRankItem, gGameMenuIntFormat,
                     r->m_placeOf[i] + 1);
        e->m_04f.m_flags |= 2;
      } else {
        e->m_04f.m_flags &= ~2;
      }
      // The last entries' own variable (group D61)
      MenuEntry *en =
          (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuAgeItem, -1);
      en->m_04f.m_flags &= ~2;
      e5 = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuPaysItem, -1);
      e5->m_04f.m_flags &= ~2;
      if (b->m_team != -1) {
        if (gTeams[b->m_team].m_riders >= 2) {
          // The text and the count read into locals first, in that order, with
          // gGameMenuIntStrFormat unsized (its address split): sched1 places
          // the format's lui after the count's address, as the original (group
          // D65)
          s8 *t = (s8 *)m_mr3->Text(4);
          int c = gTeams[b->m_team].m_riders;
          SetText(d, en, gGameMenuIntStrFormat, c, t);
          en->m_04f.m_flags |= 2;
          ShowEntry(d, gGameMenuBandhautItem);
        } else {
          HideEntry(d, gGameMenuBandhautItem);
        }
        if (gTeams[b->m_team].m_text != -1) {
          SetMr3Text(d, e5, gTeams[b->m_team].m_text + 0xE);
          e5->m_04f.m_flags |= 2;
        }
      }
    } else {
      m_captionTime = 0;
    }
  } else if (!strcmp(d->m_name, gGameMenuReplayPresentName)) {
    e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuBeslapItem, -1);

    if (~RACE_BEST24(r) && gGameTrack != 13) {
      s8 *t = (s8 *)m_mr3->Text(0x2E);

      TimeToStr(&gTextBuf, RACE_BEST24(r), 0);
      if (t && *t) {
        SetText(d, e, gGameMenuTwoStrFormat, t, &gTextBuf);
      } else {
        SetText(d, e, gGameMenuBestLapFormat, &gTextBuf);
      }
      e->m_04f.m_flags |= 2;
    } else {
      e->m_04f.m_flags &= ~2;
    }
    e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuLapItem, -1);
    if (gGameMode == 2 || gGameMode == 0) {
      e->m_04f.m_flags &= ~2;
    } else {
      s8 *t;
      // The buffer's address in a variable for the number and the
      // empty string (the call after them takes it as a constant):
      // set into a pseudo, it is the one already in $s2 for a later
      // call's stack argument, as the original's (113 to 108
      // aligned, the original's 1551 instructions)
      char *buf = &gTextBuf;

      if ((u32)r->m_laps < 2) {
        t = (s8 *)m_mr3->Text(0x4B);
      } else {
        t = (s8 *)m_mr3->Text(0x4C);
      }

      if (t && *t) {
        char *p = IntToStr(buf, r->m_laps);

        *p = ' ';
        strcpy(p + 1, (char *)t);
      } else {
        *buf = 0;
      }
      SetText(d, e, &gTextBuf);
    }
    if (gSpeedUnits) {
      SetTextNamed(d, gGameMenuKlmItem, r->m_settings->m_lengthKm);
    } else {
      SetTextNamed(d, gGameMenuKlmItem, r->m_settings->m_lengthMiles);
    }
    strcpy(&gTextBuf, r->m_settings->m_country);
    strupr(&gTextBuf);
    SetTextNamed(d, gGameMenuPaysItem, gGameMenuParenFormat, &gTextBuf);
    strcpy(&gTextBuf, r->m_settings->m_trackName);
    strupr(&gTextBuf);
    SetTextNamed(d, gGameMenuTrackItem, &gTextBuf);
  } else if (!strcmp(d->m_name, gGameMenuReplayBestlapName)) {
    int i = m_captionArg;
    RaceEntry *b = RaceEntryAt24(r, i);
    MenuEntry *e =
        (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuEcurie1Item, -1);
    int k;
    u32 best;
    char *buf6;

    if (m_captionSprite) {
      // the slot's address first: it takes $v1 and the flags $v0, as the
      // original's
      GameState *g = CARDS25(i);

      e->m_04 |= 2;
      d->SetSprite((Cobjet *)e, m_bikeSprites[g->m_seats[0].m_bike]);
    } else {
      e->m_04 &= ~2;
    }
    k = b->m_lap - 1;
    best = (u32)-1;
    if (k >= 8) {
      k = 7;
    }
    for (; k >= 0; k--) {
      u32 t = r->m_endLapTimes[i][k];

      if (t && t != (u32)-1 && (best == (u32)-1 || t < best)) {
        best = t;
      }
    }
    gTextBuf = 0;
    buf6 = &gTextBuf;
    if (best != (u32)-1) {
      TimeToStr(buf6, best, 0);
      SetTextNamed(d, gGameMenuBeslapItem, buf6)->m_04f.m_flags |= 2;
    } else {
      HideEntry(d, gGameMenuBeslapItem);
    }
    if (b->m_team != -1) {
      SetTextNamed(d, gGameMenuTeamItem, gTeamNames[b->m_team].m_name);
    }
    SetTextNamed(d, gGameMenuName2Item, b->m_name);
  } else if (!strcmp(d->m_name, gGameMenuReplayStartingName)) {
    int i;

    SetTextNamed(d, gGameMenuCircuiItem, r->m_settings->m_trackName);
    for (i = 0; i < 5; i++) {
      sprintf(buf, gGameMenuNumberItemFormat, i + 1);
      e1[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
      e1[i]->m_04f.m_flags &= ~2;
      sprintf(buf, gGameMenuOvalItemFormat, i + 1);
      e2[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
      e2[i]->m_04f.m_flags &= ~2;
      sprintf(buf, gGameMenuNameItemFormat, i + 1);
      e3[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
      e3[i]->m_04f.m_flags &= ~2;
    }
    for (i = 0; i < 5; i++) {
      int k = (&gGameEntryOrder)[i];

      if (k != -1) {
        RaceEntry *b = RaceEntryAt24(r, k);

        if (((u32)b->m_flags >> 6) & 1) {
          SetText(d, e3[i], b->m_name);
          e3[i]->m_04f.m_flags |= 2;
          e2[i]->m_04f.m_flags |= 2;
          e1[i]->m_04f.m_flags |= 2;
        }
      }
    }
  }
  if (m_captionFill == -1) {
    m_captionFill = 0;
  }
}

void GameMenuKeys::Init() {
  GameMenuKey *e = m_keys;
  int i;

  for (i = 6; i != 0; i--) {
    e->m_bits.m_e = 0;
    e->m_bits.m_key = 0;
    e->m_page = 0;
    e->m_length = -1;
    e->m_bits.m_d = 0;
    e->m_sound = -1;
    e->m_bits.m_a = 0;
    e->m_bits.m_c = 0;
    e++;
  }
  m_loopTo = -1;
  m_loopAfter = -1;
  m_count = 0;
  m_current = -1;
  m_found = -1;
}

/* An entry added; returns its index. */
int GameMenuKeys::Add(int key, void *a, int f, int b, int c, int x, int y,
                      int z) {
  if (m_count < 5) {
    GameMenuKey *e = &m_keys[m_count];

    // The plain fields' stores between the bitfields' keep the flags word
    // stored three times, as the original (GCC drops a word's store when the
    // next one follows).
    e->m_page = (int)a;
    e->m_bits.m_e = 1;
    e->m_bits.m_key = key;
    e->m_bits.m_f = f;
    e->m_length = b;
    e->m_bits.m_d = b != -1;
    e->m_sound = c;
    e->m_bits.m_b = z;
    e->m_bits.m_a = y;
    e->m_bits.m_c = x;
    m_count++;
  }
  return m_count - 1;
}

/* The first entry from i on that's on (m_e) and set (m_page). */
int GameMenuKeys::FindFrom(int i) {
  int r = 0;

  if (m_count > 0 && i >= 0 && i < m_count) {
    while (!m_keys[i].m_bits.m_e || !m_keys[i].m_page) {
      if (++i >= m_count) {
        goto done;
      }
    }
    m_found = i;
    r = 1;
  }
done:
  return r;
}

int GameMenuKeys::FindNext() {
  int r = 0;

  if (m_loopTo != -1 && m_loopAfter != -1 && m_current >= m_loopAfter) {
    r = FindFrom(m_loopTo);
  } else if (m_current < m_count - 1) {
    r = FindFrom(m_current + 1);
  }
  return r;
}

int GameMenuKeys::FindCurrent() {
  int k = (int)m_owner->m_scene->m_page;
  int i = -1;

  if (k) {
    GameMenuKey *e;

    i = 5;
    e = &m_keys[4];
    if (m_keys[5].m_page != k) {
    next:
      if (--i >= 0) {
        if (e->m_page != k) {
          e--;
          goto next;
        }
      }
    }
  }
  m_current = i;
  return i;
}

GameMenuKey *GameMenuKeys::Current() {
  if (m_current != -1) {
    return &m_keys[m_current];
  }
  return 0;
}

GameMenuKey *GameMenuKeys::Find(int key) {
  GameMenuKey *e;
  int i;

  for (i = 0, e = m_keys; i < 6; i++) {
    int k2 = e->m_bits.m_key;

    e++;
    if (k2 == key) {
      goto found;
    }
  }
  return 0;
found:
  return e - 1;
}

// CModule's entry 13 (CModule::Entry13, 0), 1 for the game menu
int CModuleGameMenuEntry13(void) { return 1; }

CModuleKeep::CModuleKeep() {
  m_vtable = (VtEntry *)&gCModuleKeepVtableS;
  m_anims = 0;
  m_objects = 0;
  m_models = 0;
  m_7C = 0;
  m_80 = 0;
}

void CModuleKeep::Start(int a) {
  Clear25();
  CobjetAnglesClear();
  CModule::Start(a);
}

void CModuleKeep::Create() {
  Clear25();
  CModule::Create();
}

int CModuleKeep::Draw() {
  Restore25(this);
  return 1;
}

int CModuleKeep::Frame() {
  Restore25(this);
  if ((m_00b >> 7) && m_objects) {
    CobjetListFindTops((CobjetList *)m_objects);
  }
  m_frames++;
  return 1;
}

void CModuleKeep::Stop() { Restore25(this); }

void CModuleKeep::Destroy() {
  Restore25(this);
  CModule::Destroy();
}

int CModuleKeep::Detach() { return 1; }

int CModuleKeep::SetLayoutV(int force, int mode, va_list ap) {
  return (gDisplayTable.GetDisplay(m_display))->SetLayout(force, mode, ap);
}

int CModuleKeep::SetLayout(int force, int mode, ...) {
  va_list ap;

  va_start(ap, mode);
  return SetLayoutV(force, mode, ap);
}

// CModuleKeep's destructor out of line, for its vtable: the inline empty
// ~CModuleKeep() isn't emitted (module.h), so it's written plain, CModule's
// called by its symbol
void CModuleDtor24(CModule *o, int flags) asm("_._7CModule");
void CModuleKeepDelete(CModuleKeep *k, int flags) { CModuleDtor24(k, flags); }

// An empty string after the others, which nothing reads (splat joins it to
// gGameMenuOvalItemFormat)
char gGameMenuEmptyText[] = "";

/* The end of the file's data: the vtables (GCC 2 writes them after the file's
   other data), with a zero table between them
   (CModuleGameMenu::CModuleGameMenu's m_60). */

// The entries, the methods by their symbols (a table can't take a method's
// address as a function)
void CModuleGameMenuCreateVt() asm("Create__15CModuleGameMenu");
void CModuleGameMenuStartVt() asm("Start__15CModuleGameMenui");
void CModuleGameMenuDrawVt() asm("Draw__15CModuleGameMenu");
void CModuleGameMenuFrameVt() asm("Frame__15CModuleGameMenu");
void CModuleGameMenuStopVt() asm("Stop__15CModuleGameMenu");
void CModuleGameMenuDestroyVt() asm("Destroy__15CModuleGameMenu");
void CModuleEntry8Vt() asm("Entry8__7CModule");
void CModuleEntry9Vt() asm("Entry9__7CModule");
void CModuleEntry10Vt() asm("Entry10__7CModule");
void CModuleEntry11Vt() asm("Entry11__7CModule");
void CModuleEntry12Vt() asm("Entry12__7CModule");
void CModuleEntry14Vt() asm("Entry14__7CModule");
void CModuleEntry15Vt() asm("Entry15__7CModule");
void CModuleEntry16Vt() asm("Entry16__7CModule");
void CModuleEntry17Vt() asm("Entry17__7CModule");
void CModuleGameMenuDisplayOnVt() asm("DisplayOn__15CModuleGameMenu");
void CModuleGameMenuDisplayOffVt() asm("DisplayOff__15CModuleGameMenu");
void CModuleSetActiveVt() asm("SetActive__7CModulei");
void CModuleSetVisibleVt() asm("SetVisible__7CModulei");
void CModuleTakeInputVt() asm("TakeInput__7CModulei");
void CModuleGameMenuInitSceneVt() asm("InitScene__15CModuleGameMenuPi");
void CModuleKeepCreateVt() asm("Create__11CModuleKeep");
void CModuleKeepStartVt() asm("Start__11CModuleKeepi");
void CModuleKeepDrawVt() asm("Draw__11CModuleKeep");
void CModuleKeepFrameVt() asm("Frame__11CModuleKeep");
void CModuleKeepStopVt() asm("Stop__11CModuleKeep");
void CModuleKeepDestroyVt() asm("Destroy__11CModuleKeep");
void CModuleEntry13Vt() asm("Entry13__7CModule");
void CModuleDisplayOnVt() asm("DisplayOn__7CModule");
void CModuleDisplayOffVt() asm("DisplayOff__7CModule");
void CModuleAttachVt() asm("Attach__7CModule");
void CModuleKeepDetachVt() asm("Detach__11CModuleKeep");
void CModuleGameMenuDeleteVt() asm("_._15CModuleGameMenu");
// clang-format off
#define VT24(fn) {0, 0, (int (*)(void *))fn}
VtEntry gCModuleGameMenuVtable[26] = {
    {0, 0, 0},
    VT24(CModuleGameMenuDeleteVt),
    VT24(CModuleGameMenuCreateVt),
    VT24(CModuleGameMenuStartVt),
    VT24(CModuleGameMenuDrawVt),
    VT24(CModuleGameMenuFrameVt),
    VT24(CModuleGameMenuStopVt),
    VT24(CModuleGameMenuDestroyVt),
    VT24(CModuleEntry8Vt),
    VT24(CModuleEntry9Vt),
    VT24(CModuleEntry10Vt),
    VT24(CModuleEntry11Vt),
    VT24(CModuleEntry12Vt),
    VT24(CModuleGameMenuEntry13),
    VT24(CModuleEntry14Vt),
    VT24(CModuleEntry15Vt),
    VT24(CModuleEntry16Vt),
    VT24(CModuleEntry17Vt),
    VT24(CModuleGameMenuDisplayOnVt),
    VT24(CModuleGameMenuDisplayOffVt),
    VT24(CModuleGameMenuAttach),
    VT24(CModuleGameMenuDetach),
    VT24(CModuleSetActiveVt),
    VT24(CModuleSetVisibleVt),
    VT24(CModuleTakeInputVt),
    VT24(CModuleGameMenuInitSceneVt),
};
int gGameMenuPadHandlers_def[76] asm("gGameMenuPadHandlers") = {0};
VtEntry gCModuleKeepVtable[25] = {
    {0, 0, 0},
    VT24(CModuleKeepDelete),
    VT24(CModuleKeepCreateVt),
    VT24(CModuleKeepStartVt),
    VT24(CModuleKeepDrawVt),
    VT24(CModuleKeepFrameVt),
    VT24(CModuleKeepStopVt),
    VT24(CModuleKeepDestroyVt),
    VT24(CModuleEntry8Vt),
    VT24(CModuleEntry9Vt),
    VT24(CModuleEntry10Vt),
    VT24(CModuleEntry11Vt),
    VT24(CModuleEntry12Vt),
    VT24(CModuleEntry13Vt),
    VT24(CModuleEntry14Vt),
    VT24(CModuleEntry15Vt),
    VT24(CModuleEntry16Vt),
    VT24(CModuleEntry17Vt),
    VT24(CModuleDisplayOnVt),
    VT24(CModuleDisplayOffVt),
    VT24(CModuleAttachVt),
    VT24(CModuleKeepDetachVt),
    VT24(CModuleSetActiveVt),
    VT24(CModuleSetVisibleVt),
    VT24(CModuleTakeInputVt),
};
#undef VT24
// clang-format on

/* The .sbss of the game menu's file (0x800CAB68-0x800CABC0; docs/data_map.md,
 * ".bss"), in this order, under names of their own so the order is theirs:
 * gTrackVis (which chunk_29 and chunk_33 read), a 63-byte buffer and the byte
 * after it (CModuleGameMenu::EntryFormatV), and two words
 * (CModuleGameMenu::Frame). */
extern "C" {
int gTrackVis_def[4] asm("gTrackVis");
char gGameMenuTextBuf_def[0x3F] asm("gGameMenuTextBuf");
char gGameMenuTextBufLast_def asm("gGameMenuTextBufLast");
int D_800CABB8_def[2] asm("D_800CABB8");
}
