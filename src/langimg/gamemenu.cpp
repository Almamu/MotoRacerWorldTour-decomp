#include "common.h"
#include "input.h"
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
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The game menu's module: CModuleGameMenu, its entries' texts and the results
 * pages. One file of the original (docs/data_map.md): its strings in one run,
 * then its vtable. These were chunk_23's tail (from GameMenuOptionKey),
 * chunk_24 and chunk_25 (docs/matching/issue-24-langimg-chunk23.md,
 * issue-25-langimg-chunk24.md, issue-26-langimg-chunk25.md); the three
 * declared the entry functions with their own structs, one struct now.
 * CModuleKeep's methods are the next file's (modulekeep.cpp). */

// The file's data and .sbss (defined below under names of their own), as its
// code reads them
extern char gGameMenuTextBuf[]; // a text buffer of 64
extern char gGameMenuTextBuf_la __asm__("gGameMenuTextBuf");
extern char gGameMenuTextBufLast; // its last byte
extern int D_800CABB8;
extern int gGameMenuPadHandlers[]; // unsized, so its address is split as the
                                   // original (modulekeep.cpp)

void GameMenuOptionKey(Ev *ev, CModule *module, ScenePlayer *p) {
  Scene *s = p->m_scene;
  int i;

  if (!ev->val) {
    GameMenuVars *q = &((GameMenuVarBuf *)s->m_varBuf)->m_menu;
    ScenePage *page;

    if (s->m_state == 1 || s->m_state == 4) {
      page = s->m_prev;
    } else {
      page = s->m_page;
    }
    if (stricmp(page->m_name, "Option")) {
      for (i = 0; i < 2; i++) {
        s->SetKey(12, i, 0);
      }
      q->m_resume = 1;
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
                                         const char *fmt, va_list ap) {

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
  va_list ap;
  MenuEntry *e;

  va_start(ap, fmt);
  e = (MenuEntry *)h->m_objects->Find(name, strlen(name));
  EntryFormatV(h, e, fmt, ap);
  return e;
}

/* CModuleGameMenu::EntryFormatV with the rest of the arguments as a list;
 * returns the entry. */
MenuEntry *CModuleGameMenu::SetText(ScenePage *d, MenuEntry *e, const char *fmt,
                                    ...) {
  va_list ap;

  va_start(ap, fmt);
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
  MenuEntry *e = (MenuEntry *)h->m_objects->Find(name, strlen(name));

  if (e) {
    SetMr3Text(h, e, x);
  }
}

MenuEntry *CModuleGameMenu::SetListText(ScenePage *h, const char *name,
                                        unsigned int k) {
  MenuEntry *e = (MenuEntry *)h->m_objects->Find(name, strlen(name));

  e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
  if (k < 8 && gTeamNames[k].m_name) {
    SetText(h, e, gTeamNames[k].m_name);
    e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
  }
  return e;
}

void CModuleGameMenu::ShowEntry(ScenePage *h, const char *name) {
  ((MenuEntry *)h->m_objects->Find(name, strlen(name)))->m_04f.m_flags |=
      Cobjet::FLAG_SHOWN;
}

void CModuleGameMenu::HideEntry(ScenePage *h, const char *name) {
  ((MenuEntry *)h->m_objects->Find(name, strlen(name)))->m_04f.m_flags &=
      ~Cobjet::FLAG_SHOWN;
}

// The subclass's constructor. m_168's store
// is written after the others: the scheduler puts it back with the -1s, and the
// -1 then takes $a1 as the original's.
CModuleGameMenu::CModuleGameMenu() {
  m_keys.Init();
  m_life = -1;
  m_display = -1;
  m_captionTime = -1;
  m_scene = 0;
  m_kind = KIND_GAME_MENU;
  m_padHandlers = gGameMenuPadHandlers;
  m_140 = 0;
  m_drawScene = 0;
  m_captionArg = 0;
  m_captionFill = 0;
  m_shown = SHOWN_NONE;
  m_resumeWait = 0;
  m_keysCleared = 0;
  m_keysToSet = 0;
  m_keysDelay = -1;
  m_keysSet = 0;
  m_f.m_b7 = 1;
  SetName("CModuleGameMenu");
}

CModuleGameMenu::~CModuleGameMenu() {}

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
  m_scene->m_language = &gGameState.m_settings.m_language;
  m_scene->m_secondFont = (int)gVrmTable[16];
  m_scene->m_font = gVrmTable[19];
  m_scene->m_okX = 0x5A;
  m_scene->m_backX = 0x109;
  m_scene->m_nextX = 0x19A;
  m_scene->m_buttonY = 0xDF;
}

int CModuleGameMenu::Create(int *args) {
  CModuleKeep::Create(args);
  m_camera = new Camera;
  return 1;
}

/* The stage set up: InitScene, its numbers and sounds, its two
 * tables (21 and 9 entries). */
int CModuleGameMenu::Start(int *args) {
  GameMenuVarBuf *p = (GameMenuVarBuf *)m_scene->m_varBuf;
  int r;

  CModuleKeep::Start(args);
  r = InitScene(args);
  LoadFonts();
  CModuleGameMenu::SetupScene();
  m_mr3 = 0;
  m_keptPage = 0;
  m_keys.m_owner = this;
  p->m_sound = gGameState.m_settings.m_sound;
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

int CModuleGameMenu::InitScene(int *args) {
  gDisplayTable.GetDisplay(*args);
  m_scene->m_screen = 9;
  OptionBindingsInit();
  m_settings = gGameState.m_settings.m_language;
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

  ((Font *)gVrmTable[17])
      ->SetKerning((u16)gKernTables->Find("CENTURGI"), 0x15E);
  v = (u16)gKernTables->Find("CENTURYG");
  ((Font *)gVrmTable[18])->SetKerning(v, 1000);
  ((Font *)gVrmTable[19])->SetKerning(v, 1000);
  gFontTable = new KeyTable;
  gFontTable->Alloc(5);
  gFontTable->Add((Font *)gVrmTable[17], 0);
  gFontTable->Add((Font *)gVrmTable[18], 0);
  gFontTable->Add((Font *)gVrmTable[19], 0);
  gFontTable->Add((Font *)gVrmTable[16], 0);
  gFontTable->Add((Font *)gVrmTable[20], 0);
  m_scene->SetupEnd();
  CModuleGameMenu::SetupScene();
}

int CModuleGameMenu::DisplayOn() {
  int r = Attach(1);
  Display *p = gDisplayTable.GetDisplay(m_display);

  if (p) {
    p->SelectScreen(m_scene->m_screen)->m_camera = (Camera *)m_camera;
  }
  return r;
}

int CModuleGameMenu::DisplayOff() {
  int v = Detach();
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
    delete gFontTable;
    gFontTable = 0;
  }
}

void CModuleGameMenu::FreeScene() {
  if (gGameState.m_settings.m_restartMenu == 10) {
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

static inline int Bit(int n) { return 1 << n; }

// The flags cleared one at a time: as Scene's FLAG_* constants they fold into
// one mask, and the original has an and per bit
inline void Scene::Reset() {
  m_state = STATE_SHOWN;
  m_prev = 0;
  m_flags = m_flags & ~Bit(0) & ~Bit(1) & ~Bit(2) & ~Bit(3);
}

/* The menu's frame: by the scene's mode, the key's record started (mode 0) or
 * the keys read (mode 6: back, a choice, the options), then the scene's flag
 * 0x40 from the state. */
int CModuleGameMenu::Frame() {
  GameMenuVars *k;
  ScenePage *v;
  ScenePage *names;
  int mode;
  int reset;
  int done;
  int quit;
  int on;
  int one;

  CModuleKeep::Frame();
  k = &((GameMenuVarBuf *)m_scene->m_varBuf)->m_menu;
  m_scene->Frame();
  {
    Scene *a = (Scene *)m_scene;

    a->m_inputEvents = m_padEvents;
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
      v = b->m_prev;
    } else {
      v = b->m_page;
    }
  }
  names = v;
  done = 0;
  on = 1;
  one = 1;
  switch (mode) {
  case 0: {
    GameMenuKeys *l;

    if (m_shown == SHOWN_MENU) {
      SfxStopRace();
    }
    if (m_shown == SHOWN_KEYS) {
      GameMenuKey *c = m_keys.Current();

      if (c && (c->m_10 & ~0xFFF) == 0x4000) {
        SfxStopRace();
      }
    }
    l = &m_keys;
    if (m_shown == SHOWN_CAPTION || m_shown == SHOWN_KEYS) {
      SetVisible(1);
    }
    l->FindCurrent();
    if (m_keys.m_found != -1) {
      GameMenuKey *r = &m_keys.m_keys[m_keys.m_found];

      m_scene->ClearHistory();
      m_scene->SetPage(r->m_page, 0);
      reset = 1;
      m_scene->Reset();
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
      m_shown = SHOWN_KEYS;
    } else if (m_shown == SHOWN_KEYS) {
      GameMenuKey *c = l->Current();

      if (c && !m_mr3->m_paused) {
        int f = c->m_10;
        int end = 0;

        if ((f & 0xC0) && c->m_timeLeft >= 0) {
          c->m_timeLeft -= gTimer.m_elapsed;
          end = c->m_timeLeft < 0;
        }
        if ((f & 0x30) && MusicEnded()) {
          end = 1;
        }
        if (end && !l->FindNext()) {
          m_scene->OpenPage("EndMenu", 0);
        }
      }
    }
    if (m_keysDelay == 0) {
      int i;

      for (i = 0; i < m_keysSet; i++) {
        m_scene->SetKey(12, i, GameMenuOptionKey);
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
    int &gestion = k->m_gestionMoto;
    int &k28 = k->m_option;
    int &k2C = k->m_previousMenu;

    quit = 0;
    D_800CABB8 = gestion;
    if (m_shown == SHOWN_KEYS) {
      reset = 1;
      m_keys.m_loopAfter = -1;
      if (m_keys.FindNext()) {
        m_scene->Reset();
      } else {
        done = 1;
      }
    } else if (m_shown == SHOWN_CAPTION) {
      done = 1;
      on = 0;
    } else if (k2C) {
      m_scene->SetPage(m_keptPage, 0);
    } else if (!k34) {
      if (k00) {
        m_mr3->m_replaying = 0;
        done = 1;
        m_mr3->m_restart = one;
      } else if (k08) {
        gGameState.m_retries++;
        m_mr3->m_replaying = 0;
        done = 1;
        m_mr3->m_restart = one;
      } else if (k18) {
        m_mr3->m_replaying = one;
        m_mr3->m_restart = one;
        done = 1;
        m_keptPage = m_scene->m_page;
      } else if (!k04) {
        if (k0C || m_140) {
          done = 1;
          m_140 = 0;
          m_resumeWait = 10;
          m_keysCleared = 0;
        } else if (k30) {
          quit = 1;
          gGameState.m_settings.m_restartMenu = 4;
        } else if (k10) {
          quit = 1;
        } else if (k14) {
          gGameState.m_raceFinished = 0;
          if (m_mr3->m_race->m_mode & Race::MODES_TWO_PLAYERS) {
            gGameState.m_settings.m_restartMenu = 6;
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
        m_mr3->m_script->Stop(m_mr3);
      }
      if (done) {
        if (on) {
          SfxRestartRace();
        }
        m_mr3->SetActive(1);
        m_scene->Reset();
        SetActive(0);
        SetVisible(0);
        if (one) {
          m_mr3->TakeInput(1);
          TakeInput(0);
        }
        m_drawScene = 0;
      }
    }
    m_scene->m_state = 0;
    m_scene->m_prev = 0;
    m_scene->ClearHistory();
    m_shown = SHOWN_NONE;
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
    gestion = 0;
    k28 = 0;
    k2C = 0;
    break;
  }
  }
  {
    int b = 0;
    Scene *s = (Scene *)m_scene;

    if (m_shown == SHOWN_MENU || m_shown == SHOWN_KEYS) {
      b = 1;
    }
    s->m_flags = (s->m_flags & ~0x40) | (b << 6);
  }
  if (m_shown == SHOWN_KEYS) {
    GameMenuKey *c = m_keys.Current();

    if (c && (c->m_10 & ~0xFFF) == 0x1000) {
      m_scene->m_flags &= ~0x40;
    }
  }
  if (reset && names && !strncmp(v->m_name, "SCORE_RESULTS", 13)) {
    m_mr3->HidePlaces();
  }
  if (m_display != -1) {
    gDisplayTable.Get(m_display)->m_used |= 1;
  }
  return 1;
}

/* Was chunk_24: the results pages (docs/matching/issue-25-langimg-chunk24.md).
 */

int CModuleGameMenu::Attach(int f) { return 1; }

int CModuleGameMenu::Detach() { return 1; }

// The results screen: each line's place, name, flag and time, then the best
// lap's.
void CModuleGameMenu::ShowResults(Race *r) {
  char buf[16];
  int mn, sec, cs;
  Scene *s;
  RecordTable *res;
  int f;

  SfxStopRace();
  Rumble::s_motorsOn = 0;
  m_shown = SHOWN_KEYS;
  if (m_keys.FindFrom(0)) {
    s = m_scene;
    m_shown = SHOWN_KEYS;
    s->m_state = 0;
    s->m_prev = 0;
    f = s->m_flags;
    f &= ~1;
    f &= ~2;
    f &= ~4;
    f &= ~8;
    s->m_flags = f;
    TakeInput(1);
    SetActive(1);
    res = r->m_record;
    if (res) {
      ScenePage *d = m_scene->FindPage("Score_Top5");
      MenuEntry *e;
      MenuEntry *c = (MenuEntry *)d->m_objects->Find("f_nb (1)", -1);
      Record *l;
      EntryData *t;
      int i, on;

      if (c) {
        if (gGameState.m_settings.m_language == 5) {
          c->m_04 &= ~2;
        } else {
          c->m_04 |= 2;
        }
      }
      for (i = 0; i < 5; i++) {
        l = &res->m_best[i];
        on = l->m_racer != -1;
        sprintf(buf, "f_%d (1)", i + 1);
        t = ((MenuEntry *)d->m_objects->Find(buf, -1))->m_data;
        t->m_0C[1] = 0;
        t->m_0C[0] = i + '1';
        sprintf(buf, "f_name%d (1)", i + 1);
        e = (MenuEntry *)d->m_objects->Find(buf, -1);
        e->m_data->m_0C = l->m_name;
        if (((s8 *)l->m_name)[0]) { // read signed, as the original
          e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
        } else {
          e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
        sprintf(buf, "name%d", i + 1);
        d->WidgetTextSelect(buf, on, 1);
        sprintf(buf, "f_score%d (1)", i + 1);
        e = (MenuEntry *)d->m_objects->Find(buf, -1);
        if (res->m_lowFirst) {
          if (TimeSplit(l->m_value, &mn, &sec, &cs)) {
            SetText(d, e, "%2d:%02d:%02d", mn, sec, cs)->m_04f.m_flags |=
                Cobjet::FLAG_SHOWN;
          } else {
            SetText(d, e, "--:--:--")->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          }
        } else {
          if (l->m_value != 0) {
            if (l->m_value != -1) {
              SetText(d, e, "%5d", l->m_value)->m_04f.m_flags |=
                  Cobjet::FLAG_SHOWN;
              continue;
            }
          }
          e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
      }
      l = &res->m_one;
      on = l->m_racer != -1;
      memcpy(buf, "f_btname", 9);
      e = (MenuEntry *)d->m_objects->Find(buf, strlen(buf));
      t = e->m_data;
      if (!res->m_lowFirst || gGameState.m_mode == GameState::MODE_TRIAL) {
        e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      } else {
        e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      }
      t->m_0C = l->m_name;
      d->WidgetTextSelect("btname", on, 1);
      memcpy(buf, "f_btime", 8);
      e = (MenuEntry *)d->m_objects->Find(buf, strlen(buf));
      if (res->m_lowFirst && gGameState.m_mode != GameState::MODE_TRIAL) {
        e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
        if (TimeSplit(l->m_value, &mn, &sec, &cs)) {
          SetText(d, e, "%2d:%02d:%02d", mn, sec, cs);
        } else {
          SetText(d, e, "--:--:--");
        }
      } else {
        e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      }
      e = (MenuEntry *)d->m_objects->Find("f_pheuk (1)", -1);
      if (!res->m_lowFirst || gGameState.m_mode == GameState::MODE_TRIAL) {
        e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      } else {
        e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      }
      if (on) {
        d->m_state = 5;
      }
    }
    FillScore(r);
    return;
  }
  m_shown = SHOWN_NONE;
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
    if (!strcmp(d->m_name, "SCORE_RESULTS")) {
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

// The race's summary: the place, the time and the best lap.
void CModuleGameMenu::FillResults(Race *r, ScenePage *d) {
  int f[3];
  char buf[16];
  MenuEntry *pl, *tm, *bl, *pn, *tn, *bn;
  RaceEntry *b;
  int k;

  memset(f, 0, sizeof(f));
  pl = (MenuEntry *)d->m_objects->Find("f_label1 (1)", -1);
  tm = (MenuEntry *)d->m_objects->Find("f_label2 (1)", -1);
  bl = (MenuEntry *)d->m_objects->Find("f_label3 (1)", -1);
  pn = (MenuEntry *)d->m_objects->Find("f_value1 (1)", -1);
  tn = (MenuEntry *)d->m_objects->Find("f_value2 (1)", -1);
  bn = (MenuEntry *)d->m_objects->Find("f_value3 (1)", -1);
  pl->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
  tm->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
  bl->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
  pn->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
  tn->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
  bn->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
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
      if (n >= 2 && !(r->m_mode & (Race::MODE_TRAINING | Race::MODES_STUNTS))) {
        int place = r->m_placeOf[k];

        if (place >= 3) {
          SetMr3Text(d, pl, 0x23)->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          SetText(d, pn, "%d", place + 1)->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          f[0] = 1;
        }
      }
      if (r->m_mode != Race::MODE_FREESTYLE && r->m_mode != Race::MODE_TRIAL) {
        if (TimeToStr(buf, b->m_time, 0)) {
          SetMr3Text(d, tm, 0x24)->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          SetText(d, tn, buf)->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          f[1] = 1;
        }
      }
      if (r->m_mode == Race::MODE_FREESTYLE) {
        SetMr3Text(d, bl, 0x2B)->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
        SetText(d, bn, "%d %s", b->m_points, m_mr3->Text(0x31))
            ->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
        f[2] = 1;
      } else if (r->m_mode == Race::MODE_TRIAL) {
        if (TimeToStr(buf, b->m_time, 0)) {
          SetMr3Text(d, bl, 0x24)->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          SetText(d, bn, buf)->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          f[2] = 1;
        }
      } else if (!(r->m_mode & Race::MODES_STUNTS)) {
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
          SetMr3Text(d, bl, 0x2E)->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          SetText(d, bn, buf)->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          f[1] = 1;
        } else {
          bn->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
      }
    }
  }
  {
    MenuEntry *a = (MenuEntry *)d->m_objects->Find("fond2 (1)", -1);
    MenuEntry *c = (MenuEntry *)d->m_objects->Find("fond3 (1)", -1);

    if (f[0]) {
      a->m_04 |= 2;
      c->m_04 &= ~2;
    } else {
      c->m_04 |= 2;
      a->m_04 &= ~2;
    }
  }
}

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
    sprintf(buf, "f_ov%d (1)", i + 1);
    e = (MenuEntry *)d->m_objects->Find(buf, -1);
    on = b;
    if (on) {
      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    sprintf(buf, "f_%d (1)", i + 1);
    e = (MenuEntry *)d->m_objects->Find(buf, -1);
    ed = e->m_data;
    if (on) {
      ed->m_0C[1] = 0;
      ed->m_0C[0] = i + '1';
      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      e->m_colour = 0xFFFFFF;
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    sprintf(buf, "f_name%d (1)", i + 1);
    e = (MenuEntry *)d->m_objects->Find(buf, -1);
    if (on) {
      SetText(d, e, b->m_name);
      e->m_colour = 0xFFFFFF;
      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      if ((short)b->m_bits.m_kind == 1) {
        e->m_colour = 0xFFFF;
      } else {
        e->m_colour = 0xFFFFFF;
      }
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    sprintf(buf, "f_score%d (1)", i + 1);
    e = (MenuEntry *)d->m_objects->Find(buf, -1);
    if (on) {
      CModuleMr3 *w = m_mr3;
      int t;

      if (w->m_replaying || b->m_flagBytes[1] == 3) {
        t = w->m_replaying ? r->m_endTimes[k] : b->m_time;
        if (t != -1) {
          int mn, sec, cs;

          TimeSplit(t, &mn, &sec, &cs);
          SetText(d, e, "%2d:%02d:%02d", mn, sec, cs);
        } else {
          SetText(d, e, "--:--:--");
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
      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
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
      sprintf(buf, "f_name%d (1)", i + 1);
      e = (MenuEntry *)d->m_objects->Find(buf, -1);
      RecordNameSet(name, e->m_data->m_0C);
    }
    name += 12;
    id += 3;
  }
  e = (MenuEntry *)d->m_objects->Find("f_btname (1)", -1);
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

      t = &gGameState.m_seats[k];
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
    sprintf(buf, "f_name%d (1)", i + 1);
    e = (MenuEntry *)d->m_objects->Find(buf, -1);
    ed = e->m_data;
    if (on) {
      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      if ((b->m_flags << 26 >> 27) == 1) {
        SetText(d, e, b->m_name);
      } else {
        SetText(d, e, b->m_name);
      }
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    on = on && ((s8 *)ed->m_0C)[0];
    sprintf(buf, "f_%d (1)", i + 1);
    e = (MenuEntry *)d->m_objects->Find(buf, -1);
    ed = e->m_data;
    ed->m_0C[1] = 0;
    if (on && k != -1) {
      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      ed->m_0C[0] = i + '1';
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    sprintf(buf, "f_score%d (1)", i + 1);
    e = (MenuEntry *)d->m_objects->Find(buf, -1);
    if (on && b) {
      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      SetText(d, e, "%4d", b->m_points);
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
  }
}

void CModuleGameMenu::OpenPage(const char *name, int idx) {
  ScenePage *d;
  MenuEntry *a, *b;
  Scene *s;
  int f;

  m_scene->ClearHistory();
  d = m_scene->OpenPage(name, 0);
  if (!d) {
    return;
  }
  a = (MenuEntry *)d->m_objects->Find("fond (1)", -1);
  b = (MenuEntry *)d->m_objects->Find("fonda (1)", -1);
  if (b) {
    if (a) {
      if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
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
      if (gGameState.m_retries >= 3) {
        ScriptOp *r;

        ((WidgetWord *)p)->m_state = 0;
        q->m_action = 3;
        r = d->m_groups[1].m_lists->m_init.m_ops;
        r->m_op = 0;
        switch (r->m_kind) {
        case 2:
        case 3:
          *r->m_address = 0;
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
  Rumble::s_motorsOn = 0;
  TakeInput(1);
  SetActive(1);
  SetVisible(1);
}

void CModuleGameMenu::OpenMenu(const char *name, int idx, int unused) {
  OpenPage(name, idx);
  m_shown = SHOWN_MENU;
  SfxStopRace();
}

/* As CModuleGameMenu::OpenPage, from outside: skipped within 2000 of the last
 * one (unless forced) or while busy. */
void CModuleGameMenu::ShowCaption(const char *name, int x, int y, int e,
                                  int force, int g) {
  Scene *s;
  int f, b;
  int on;

  if (m_captionShown != -1 && gTimer.m_gameTime - m_captionShown <= 2000 &&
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
  TakeInput(0);
  // The second call's 1 in a variable: with the literal, GCC sets the flag
  // below to 1 and then -1 over it; the original has two arms. The fifth
  // argument stored first, then x, as the original loads it before storing x
  // (the permuter's find).
  on = 1;
  SetActive(on);
  m_captionArg = e;
  m_captionTime = x;
  m_captionFill = y ? -1 : 1;
  m_shown = SHOWN_CAPTION;
  m_captionSprite = g;
}

// qsort's comparison of two riders' words, (total time << 8) | index
// (CModuleGameMenu::FillResultPages)
int GameMenuCompareTotals(const void *a, const void *b) {
  return (*(int *)a & ~7) - (*(int *)b & ~7);
}

// A bike's name, with its number for some. The name and number read into locals
// before the call: the format's lui then comes before the stack arguments'
// stores, as the original's (group D61). A macro: the entry (e) is read in
// each arm, as the original reads it; an inline function reads it once first
#define SET_BIKE_NAME(o, d, e, b)                                              \
  {                                                                            \
    int kind = (b)->m_bits.m_kind;                                             \
    if (kind == 1) {                                                           \
      char *nm = (b)->m_name;                                                  \
      char *no = (b)->m_recordName;                                            \
      o->SetText(d, e, "%s (%s)", nm, no);                                     \
    } else {                                                                   \
      o->SetText(d, e, (b)->m_name);                                           \
    }                                                                          \
  }

// The game state declared 8 bytes long, as -G8 small data: GCC adds the slot's
// index before the table's address, as the original (934 off to 540). A seat is
// read as the first seat of the state 8 bytes on per index
// (SeatState(i)->m_seats[0]): the original keeps the base without 0x15B0 and
// folds 0x15B1 into each load (115 to 113 aligned)
extern Seat gGameStateBySeat[1] __asm__("gGameState");
static inline GameState *SeatState(int i) {
  return (GameState *)&gGameStateBySeat[i];
}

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
  if (m_shown != SHOWN_CAPTION || !d || m_f.m_visible >= 0) {
    return;
  }
  if (m_captionTime < 0 || (m_captionTime -= gTimer.m_frameMs) < 0) {
    m_captionShown = gTimer.m_gameTime;
    m_scene->OpenPage("EndMenu", 0);
    return;
  }
  if (!m_captionFill) {
    return;
  }
  if (!strcmp(d->m_name, "REPLAY_REPLAY")) {
    int mn, sec, cs;
    e = (MenuEntry *)d->m_objects->Find("f_beslap (1)", -1);
    int f;
    RaceEntry *b;

    e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    f = 0;
    if (~r->BestLapTime() && TimeSplit(r->BestLapTime(), &mn, &sec, &cs)) {
      s8 *t = (s8 *)m_mr3->Text(0x2E);

      if (t && *t) {
        SetText(d, e, "%s   %2d:%02d:%02d", t, mn, sec, cs);
        f = 1;
        e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      }
    }
    e = (MenuEntry *)d->m_objects->Find("f_bandbas2 (1)", -1);
    if (f) {
      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    b = r->EntryAt(m_captionArg);
    e = (MenuEntry *)d->m_objects->Find("f_reslap (1)", -1);
    if (b) {
      int n;

      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      n = r->m_laps - b->m_lap;
      if (n >= 2) {
        s8 *t = (s8 *)m_mr3->Text(0x4C);

        if (t && *t) {
          char *p = IntToStr(gTextWork, n);

          *p = ' ';
          strcpy(p + 1, (char *)t);
          SetText(d, e, gTextWork);
        } else {
          e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
      } else if (n == 1) {
        s8 *t = (s8 *)m_mr3->Text(0x2D);

        if (t && *t) {
          SetText(d, e, (char *)t);
        } else {
          e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
      } else {
        e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      }
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
  } else if (!strcmp(d->m_name, "REPLAY_CLASTOUR")) {
    int i, n, laps, last, mn, sec, cs;
    u32 sum;

    for (i = 0; i < 5; i++) {
      sprintf(buf, "f_ov%d (1)", i + 1);
      e3[i] = (MenuEntry *)d->m_objects->Find(buf, -1);
      e3[i]->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      sprintf(buf, "f_pos%d (1)", i + 1);
      e2[i] = (MenuEntry *)d->m_objects->Find(buf, -1);
      e2[i]->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      sprintf(buf, "f_name%d (1)", i + 1);
      e1[i] = (MenuEntry *)d->m_objects->Find(buf, -1);
      e1[i]->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      if (i == 0) {
        e1[0]->m_colour = 0xFFFF;
      }
      sprintf(buf, "f_temps%d (1)", i + 1);
      e4[i] = (MenuEntry *)d->m_objects->Find(buf, -1);
      e4[i]->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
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
    SetTextNamed(d, "f_num1 (1)", "%d", laps);
    SetTextNamed(d, "f_num2 (1)", "%d", r->m_laps);
    SetTextNamed(d, "f_circui (1)", r->m_settings->m_trackName);
    strupr(gTextWork);
    // n = 0 after the calls: scheduled after the first call's arguments, as the
    // original's
    n = 0;
    for (i = 0; i < 5; i++) {
      int k = last;
      RaceEntry *b = r->EntryAt(i);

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
        b = r->EntryAt(k);

        SET_BIKE_NAME(this, d, e1[i], b);
        e1[i]->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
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
            SetText(d, e4[i], "%2d:%02d:%02d", mn, sec, cs);
            e4[i]->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          }
        } else {
          SetText(d, e4[i], "--:--:--");
          e4[i]->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
        }
        e3[i]->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
        e2[i]->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      }
    }
  } else if (!strcmp(d->m_name, "REPLAY_DIFPILOT")) {
    int mn, sec, cs;
    Mr3Pair *p = (Mr3Pair *)m_captionArg; // the caption's argument
                                          // (chunk_35: the racers' gap)
    int a = p->m_behind;
    int c = p->m_ahead;
    RaceEntry *b0 = r->EntryAt(a);
    RaceEntry *b1 = r->EntryAt(c);
    GameState *sa;
    EntryData *t;

    e = (MenuEntry *)d->m_objects->Find("f_name1 (1)", -1);
    SET_BIKE_NAME(this, d, e, b0);
    e = (MenuEntry *)d->m_objects->Find("f_name2 (1)", -1);
    SET_BIKE_NAME(this, d, e, b1);
    sa = SeatState(a);
    SetListText(d, "f_team1 (1)", sa->m_seats[0].m_bike);
    SetListText(d, "f_team2 (1)", SeatState(c)->m_seats[0].m_bike);
    // The sprites' entries as block locals: they don't live across a call, so
    // they stay in $a3, as the original's; e (the names' and the time's) takes
    // $s1 (group D61)
    {
      MenuEntry *e = (MenuEntry *)d->m_objects->Find("f_ecurie1 (1)", -1);

      if (m_captionSprite) {
        e->m_04 |= 2;
        d->SetSprite((Cobjet *)e, m_bikeSprites[sa->m_seats[0].m_bike]);
      } else {
        e->m_04 &= ~2;
      }
    }
    {
      MenuEntry *e = (MenuEntry *)d->m_objects->Find("f_ecurie2 (1)", -1);

      if (m_captionSprite) {
        e->m_04 |= 2;
        d->SetSprite((Cobjet *)e,
                     m_bikeSprites[SeatState(c)->m_seats[0].m_bike]);
      } else {
        e->m_04 &= ~2;
      }
    }
    t = ((MenuEntry *)d->m_objects->Find("f_9c419136 (1)", -1))->m_data;
    t->m_0C[0] = p->m_behindPlace + '1';
    t->m_0C[1] = 0;
    t = ((MenuEntry *)d->m_objects->Find("f_dbe1ebe6 (1)", -1))->m_data;
    t->m_0C[0] = p->m_aheadPlace + '1';
    t->m_0C[1] = 0;
    e = (MenuEntry *)d->m_objects->Find("f_02b4d698 (1)", -1);
    TimeSplit(p->m_aheadTime - p->m_behindTime, &mn, &sec, &cs);
    if (mn > 0) {
      SetText(d, e, "%2d:%02d:%02d", mn, sec, cs);
    } else {
      SetText(d, e, "%2d:%02d", sec, cs);
    }
  } else if (!strcmp(d->m_name, "REPLAY_PILOTE")) {
    int i = m_captionArg;
    RaceEntry *b = r->EntryAt(i);

    if (b) {
      int mn, sec, cs;
      e = (MenuEntry *)d->m_objects->Find("f_beslap (1)", -1);
      MenuEntry *e5;
      GameState *sl;

      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      if (!gGameState.m_demo) {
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
            SetText(d, e, "%s   %2d:%02d:%02d", t, mn, sec, cs);
            e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          }
        }
      }
      sl = SeatState(i);
      SetListText(d, "f_team (1)", sl->m_seats[0].m_bike);
      {
        MenuEntry *e = (MenuEntry *)d->m_objects->Find("f_ecurie1 (1)", -1);

        if (m_captionSprite) {
          e->m_04 |= 2;
          d->SetSprite((Cobjet *)e, m_bikeSprites[sl->m_seats[0].m_bike]);
        } else {
          e->m_04 &= ~2;
        }
      }
      e = (MenuEntry *)d->m_objects->Find("f_name2 (1)", -1);
      SET_BIKE_NAME(this, d, e, b);
      if (r->m_placeOf[i] != -1) {
        SetTextNamed(d, "f_rank (1)", "%d", r->m_placeOf[i] + 1);
        e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
      } else {
        e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      }
      // The last entries' own variable (group D61)
      MenuEntry *en = (MenuEntry *)d->m_objects->Find("f_age (1)", -1);
      en->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      e5 = (MenuEntry *)d->m_objects->Find("f_pays (1)", -1);
      e5->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      if (b->m_team != -1) {
        if (gTeams[b->m_team].m_riders >= 2) {
          // The text and the count read into locals first, in that order, with
          // the format a literal (its address split): sched1 places
          // the format's lui after the count's address, as the original (group
          // D65)
          s8 *t = (s8 *)m_mr3->Text(4);
          int c = gTeams[b->m_team].m_riders;
          SetText(d, en, "%d %s", c, t);
          en->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          ShowEntry(d, "f_bandhaut");
        } else {
          HideEntry(d, "f_bandhaut");
        }
        if (gTeams[b->m_team].m_text != -1) {
          SetMr3Text(d, e5, gTeams[b->m_team].m_text + 0xE);
          e5->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
        }
      }
    } else {
      m_captionTime = 0;
    }
  } else if (!strcmp(d->m_name, "REPLAY_PRESENT")) {
    e = (MenuEntry *)d->m_objects->Find("f_beslap (1)", -1);

    if (~r->BestLapTime() && gGameState.m_track != 13) {
      s8 *t = (s8 *)m_mr3->Text(0x2E);

      TimeToStr(gTextWork, r->BestLapTime(), 0);
      if (t && *t) {
        SetText(d, e, "%s %s", t, gTextWork);
      } else {
        SetText(d, e, "Best lap %s", gTextWork);
      }
      e->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    e = (MenuEntry *)d->m_objects->Find("f_lap (1)", -1);
    if (gGameState.m_mode == GameState::MODE_TRIAL ||
        gGameState.m_mode == GameState::MODE_FREESTYLE) {
      e->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    } else {
      s8 *t;
      // The buffer's address in a variable for the number and the
      // empty string (the call after them takes it as a constant):
      // set into a pseudo, it is the one already in $s2 for a later
      // call's stack argument, as the original's (113 to 108
      // aligned, the original's 1551 instructions)
      char *buf = gTextWork;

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
      SetText(d, e, gTextWork);
    }
    if (gGameState.m_settings.m_speedUnits) {
      SetTextNamed(d, "f_klm (1)", r->m_settings->m_lengthKm);
    } else {
      SetTextNamed(d, "f_klm (1)", r->m_settings->m_lengthMiles);
    }
    strcpy(gTextWork, r->m_settings->m_country);
    strupr(gTextWork);
    SetTextNamed(d, "f_pays (1)", "(%s)", gTextWork);
    strcpy(gTextWork, r->m_settings->m_trackName);
    strupr(gTextWork);
    SetTextNamed(d, "f_track (1)", gTextWork);
  } else if (!strcmp(d->m_name, "REPLAY_BESTLAP")) {
    int i = m_captionArg;
    RaceEntry *b = r->EntryAt(i);
    MenuEntry *e = (MenuEntry *)d->m_objects->Find("f_ecurie1 (1)", -1);
    int k;
    u32 best;
    char *buf6;

    if (m_captionSprite) {
      // the slot's address first: it takes $v1 and the flags $v0, as the
      // original's
      GameState *g = SeatState(i);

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
    gTextWork[0] = 0;
    buf6 = gTextWork;
    if (best != (u32)-1) {
      TimeToStr(buf6, best, 0);
      SetTextNamed(d, "f_beslap (1)", buf6)->m_04f.m_flags |=
          Cobjet::FLAG_SHOWN;
    } else {
      HideEntry(d, "f_beslap (1)");
    }
    if (b->m_team != -1) {
      SetTextNamed(d, "f_team (1)", gTeamNames[b->m_team].m_name);
    }
    SetTextNamed(d, "f_name2 (1)", b->m_name);
  } else if (!strcmp(d->m_name, "REPLAY_STARTING")) {
    int i;

    SetTextNamed(d, "f_circui (1)", r->m_settings->m_trackName);
    for (i = 0; i < 5; i++) {
      sprintf(buf, "f_%d (1)", i + 1);
      e1[i] = (MenuEntry *)d->m_objects->Find(buf, -1);
      e1[i]->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      sprintf(buf, "f_oval%d (1)", i + 1);
      e2[i] = (MenuEntry *)d->m_objects->Find(buf, -1);
      e2[i]->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
      sprintf(buf, "f_name%d (1)", i + 1);
      e3[i] = (MenuEntry *)d->m_objects->Find(buf, -1);
      e3[i]->m_04f.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    for (i = 0; i < 5; i++) {
      int k = gGameState.m_entryOrder[i];

      if (k != -1) {
        RaceEntry *b = r->EntryAt(k);

        if (((u32)b->m_flags >> 6) & 1) {
          SetText(d, e3[i], b->m_name);
          e3[i]->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          e2[i]->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
          e1[i]->m_04f.m_flags |= Cobjet::FLAG_SHOWN;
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
int GameMenuKeys::Add(int key, ScenePage *a, int f, int b, int c, int x, int y,
                      int z) {
  if (m_count < 5) {
    GameMenuKey *e = &m_keys[m_count];

    // The plain fields' stores between the bitfields' keep the flags word
    // stored three times, as the original (GCC drops a word's store when the
    // next one follows).
    e->m_page = a;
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
  ScenePage *k = m_owner->m_scene->m_page;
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

// 0 in CModule, never called
int CModuleGameMenu::IsGameMenu() { return 1; }

// An empty string after the others, which nothing reads
char gGameMenuEmptyText[] = "";

/* GCC writes CModuleGameMenu's vtable here, at the end of the file's data
   (the original's file ends here: CModuleKeep's file follows, modulekeep.cpp).
 */

/* The .sbss of the game menu's file (0x800CAB68-0x800CABC0; docs/data_map.md,
 * ".bss"), in this order, under names of their own so the order is theirs:
 * gTrackVis (which chunk_29 and chunk_33 read), a 63-byte buffer and the byte
 * after it (CModuleGameMenu::EntryFormatV), and two words
 * (CModuleGameMenu::Frame). */
int gTrackVis_def[4] asm("gTrackVis");
char gGameMenuTextBuf_def[0x3F] asm("gGameMenuTextBuf");
char gGameMenuTextBufLast_def asm("gGameMenuTextBufLast");
int D_800CABB8_def[2] asm("D_800CABB8");
