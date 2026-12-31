#include "common.h"
#include "input.h"
#include "langimg/bikesound.h"
#include "langimg/cobjet.h"
#include "langimg/cobjettext.h"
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
#include "langimg/sfx.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/trackvis.h"
#include "langimg/units.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The game menu's module: CModuleGameMenu, its entries' texts and the results
 * pages. One file of the original (docs/data_map.md): its strings in one run,
 * then its vtable. These were chunk_23's tail (from
 * CModuleGameMenu::OptionKey), chunk_24 and chunk_25
 * (docs/matching/issue-24-langimg-chunk23.md, issue-25-langimg-chunk24.md,
 * issue-26-langimg-chunk25.md); the three declared the entry functions with
 * their own structs, one struct now. CModuleKeep's methods are the next file's
 * (modulekeep.cpp). */

/* The .sbss of the game menu's file (0x800CAB68-0x800CABC0; docs/data_map.md,
 * ".bss"), in this order: TrackVis::s_instance (which the race's files read),
 * two words nothing reads, a 63-byte buffer and the byte after it
 * (CModuleGameMenu::EntryFormatV: its last byte, through $gp), and the bike
 * management option (CModuleGameMenu::Frame). Defined sized here, ahead of
 * their uses: the buffer's address is then one la to cc1 (-G5956), as the
 * original's. */
TrackVis *TrackVis::s_instance;
int gGameMenuUnusedWords[2]; // nothing reads them
char gGameMenuTextBuf[0x3F];
char gGameMenuTextBufLast;
int gGestionMoto; // the GestionMoto option (GameMenuVars): nothing reads it
extern int gGameMenuPadHandlers[]; // unsized, so its address is split as the
                                   // original (modulekeep.cpp)

void CModuleGameMenu::OptionKey(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  int i;

  if (!ev->value) {
    GameMenuVars *vars = &((GameMenuVarBuf *)scene->m_varBuf)->m_menu;
    ScenePage *page;

    if (scene->m_state == Scene::STATE_CLOSING ||
        scene->m_state == Scene::STATE_OPEN_DONE) {
      page = scene->m_prev;
    } else {
      page = scene->m_page;
    }
    if (stricmp(page->m_name, "Option")) {
      for (i = 0;
           i < (int)(sizeof(scene->m_players) / sizeof(*scene->m_players));
           i++) {
        scene->SetKey(Scene::KEY_OPTION, i, 0);
      }
      vars->m_resume = 1;
      scene->m_flags |= Scene::FLAG_LEAVE;
    }
  }
}

void CModuleGameMenu::ClearKeys(int count) {
  int i;

  m_keysCleared = 1;
  m_keysToSet = count;
  for (i = 0; i < m_keysSet; i++) {
    m_scene->SetKey(Scene::KEY_OPTION, i, 0);
  }
}

/* An entry's text from a format and its arguments, cut to its room. The buffer
 * through a small alias, for its one la; the empty room's test as an if/else
 * around the first strncpy (its length then tested in $v0 and copied to $a2 for
 * the call the branches share). */
MenuEntry *CModuleGameMenu::EntryFormatV(ScenePage *page, MenuEntry *entry,
                                         const char *fmt, va_list ap) {

  if (entry) {
    EntryData *data = entry->m_data;
    char *buf;

    if (data->m_flags & CobjetText::FLAG_FROM_TEXTS) {
      return entry;
    }
    buf = gGameMenuTextBuf;
    gGameMenuTextBufLast = 0;
    buf[data->m_len] = 0;
    StrFormatV(buf, fmt, ap);
    if (data->m_len < strlen(buf)) {
      if (data->m_len != 0) {
        strncpy(
            data->m_text,
            "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX",
            data->m_len + 1);
      } else {
        return entry;
      }
    } else {
      strncpy(data->m_text, buf, data->m_len + 1);
    }
    data->m_text[data->m_len] = 0;
  }
  return entry;
}

MenuEntry *CModuleGameMenu::SetTextNamed(ScenePage *page, const char *name,
                                         const char *fmt, ...) {
  va_list ap;
  MenuEntry *entry;

  va_start(ap, fmt);
  entry = (MenuEntry *)page->m_objects->Find(name, strlen(name));
  EntryFormatV(page, entry, fmt, ap);
  return entry;
}

/* CModuleGameMenu::EntryFormatV with the rest of the arguments as a list;
 * returns the entry. */
MenuEntry *CModuleGameMenu::SetText(ScenePage *data, MenuEntry *entry,
                                    const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  EntryFormatV(data, entry, fmt, ap);
  return entry;
}

MenuEntry *CModuleGameMenu::SetMr3Text(ScenePage *page, MenuEntry *entry,
                                       int text) {
  EntryData *data = entry->m_data;

  if (data->m_flags & CobjetText::FLAG_FROM_TEXTS) {
    data->m_textId = m_mr3->m_textIds[text];
  } else {
    entry = SetText(page, entry, m_mr3->Text(text));
  }
  return entry;
}

void CModuleGameMenu::SetMr3TextNamed(ScenePage *page, const char *name,
                                      int text) {
  MenuEntry *entry = (MenuEntry *)page->m_objects->Find(name, strlen(name));

  if (entry) {
    SetMr3Text(page, entry, text);
  }
}

MenuEntry *CModuleGameMenu::SetListText(ScenePage *page, const char *name,
                                        unsigned int team) {
  MenuEntry *entry = (MenuEntry *)page->m_objects->Find(name, strlen(name));

  entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
  if (team < TEAM_NAME_COUNT && gTeamNames[team].m_name) {
    SetText(page, entry, gTeamNames[team].m_name);
    entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
  }
  return entry;
}

void CModuleGameMenu::ShowEntry(ScenePage *page, const char *name) {
  ((MenuEntry *)page->m_objects->Find(name, strlen(name)))->m_bits.m_flags |=
      Cobjet::FLAG_SHOWN;
}

void CModuleGameMenu::HideEntry(ScenePage *page, const char *name) {
  ((MenuEntry *)page->m_objects->Find(name, strlen(name)))->m_bits.m_flags &=
      ~Cobjet::FLAG_SHOWN;
}

// The subclass's constructor. m_168's store
// is written after the others: the scheduler puts it back with the -1s, and the
// -1 then takes $a1 as the original's.
CModuleGameMenu::CModuleGameMenu() {
  m_keys.Init();
  m_life = MODULE_LIFE_FOREVER;
  m_display = MODULE_NO_DISPLAY;
  m_captionTime = -1;
  m_scene = 0;
  m_kind = KIND_GAME_MENU;
  m_padHandlers = gGameMenuPadHandlers;
  m_resumePending = 0;
  m_drawScene = 0;
  m_captionArg = 0;
  m_captionFill = 0;
  m_shown = SHOWN_NONE;
  m_resumeWait = 0;
  m_keysCleared = 0;
  m_keysToSet = 0;
  m_keysDelay = -1;
  m_keysSet = 0;
  m_f.m_firstFrame = 1;
  SetName("CModuleGameMenu");
}

CModuleGameMenu::~CModuleGameMenu() {}

void CModuleGameMenu::SetupScene() {
  m_scene->m_images[0] = 0;
  m_scene->m_images[1] = Vrm::s_table[58];
  m_scene->m_images[2] = Vrm::s_table[59];
  m_scene->m_images[3] = Vrm::s_table[60];
  m_scene->m_images[4] = Vrm::s_table[61];
  m_scene->m_images[5] = Vrm::s_table[62];
  m_scene->m_images[6] = Vrm::s_table[63];
  m_scene->m_images[7] = Vrm::s_table[64];
  m_scene->m_images[8] = Vrm::s_table[65];
  m_scene->m_images[9] = Vrm::s_table[66];
  m_scene->m_language = &gGameState.m_settings.m_language;
  m_scene->m_secondFont = (int)Vrm::s_table[16];
  m_scene->m_font = Vrm::s_table[19];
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
  GameMenuVarBuf *varBuf = (GameMenuVarBuf *)m_scene->m_varBuf;
  int result;

  CModuleKeep::Start(args);
  result = InitScene(args);
  LoadFonts();
  CModuleGameMenu::SetupScene();
  m_mr3 = 0;
  m_keptPage = 0;
  m_keys.m_owner = this;
  varBuf->m_sound = gGameState.m_settings.m_sound;
  m_scene->m_layer.m_screen = GAME_MENU_SCREEN;
  m_scene->m_sounds = new int[SCENE_SOUND_COUNT];
  m_scene->m_sounds[1] = Sfx::SOUND_BACK;
  m_scene->m_sounds[2] = Sfx::SOUND_CANCEL;
  m_scene->m_sounds[3] = Sfx::SOUND_CLACK;
  m_scene->m_sounds[4] = Sfx::SOUND_CONTINUE;
  m_scene->m_sounds[5] = Sfx::SOUND_DEPLETT;
  m_scene->m_sounds[6] = Sfx::SOUND_FOCUS;
  m_scene->m_sounds[7] = Sfx::SOUND_GLASSBRK;
  m_scene->m_sounds[8] = Sfx::SOUND_SELECT;
  m_scene->m_sounds[9] = Sfx::SOUND_TITLE;
  m_scene->m_sounds[10] = Sfx::SOUND_VENT1;
  m_scene->m_sounds[11] = SCENE_SOUND_NONE;
  m_scene->m_sounds[12] = SCENE_SOUND_NONE;
  m_scene->m_sounds[13] = SCENE_SOUND_NONE;
  m_scene->m_sounds[14] = SCENE_SOUND_NONE;
  m_scene->m_sounds[15] = SCENE_SOUND_NONE;
  m_scene->m_sounds[16] = SCENE_SOUND_NONE;
  m_scene->m_sounds[17] = SCENE_SOUND_NONE;
  m_scene->m_sounds[18] = SCENE_SOUND_NONE;
  m_scene->m_sounds[19] = SCENE_SOUND_NONE;
  m_scene->m_sounds[20] = SCENE_SOUND_NONE;
  m_scene->m_eventSounds = new int[SCENE_EVENT_SOUND_COUNT];
  m_scene->m_eventSounds[0] = Sfx::SOUND_SELECT;
  m_scene->m_eventSounds[1] = SCENE_SOUND_NONE;
  m_scene->m_eventSounds[2] = Sfx::SOUND_CONTINUE;
  m_scene->m_eventSounds[3] = Sfx::SOUND_CANCEL;
  m_scene->m_eventSounds[4] = Sfx::SOUND_VENT1;
  m_scene->m_eventSounds[5] = SCENE_SOUND_NONE;
  m_scene->m_eventSounds[6] = Sfx::SOUND_BACK;
  m_scene->m_eventSounds[7] = Sfx::SOUND_SELECT;
  m_scene->m_eventSounds[8] = SCENE_SOUND_NONE;
  return result;
}

int CModuleGameMenu::InitScene(int *args) {
  gDisplayTable.GetDisplay(*args);
  m_scene->m_screen = GAME_MENU_SCREEN;
  BindingsInit();
  m_settings = gGameState.m_settings.m_language;
  m_scene->Init((SceneKeys *)m_padHandlers, gOptionBindings, &m_settings,
                sizeof(m_settings), 1);
  m_scene->Begin(&m_settings, sizeof(m_settings), 1);
  m_scene->BindScript();
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  gLevelRoot3 = m_levelRoot3;
  gLevelRoot4 = m_levelRoot4;
  return 1;
}

void CModuleGameMenu::LoadFonts() {
  int kerning;

  ((Font *)Vrm::s_table[17])
      ->SetKerning((u16)Singleton<KernTables>::Get()->Find("CENTURGI"), 0x15E);
  kerning = (u16)Singleton<KernTables>::Get()->Find("CENTURYG");
  ((Font *)Vrm::s_table[18])->SetKerning(kerning, 1000);
  ((Font *)Vrm::s_table[19])->SetKerning(kerning, 1000);
  gFontTable = new KeyTable;
  gFontTable->Alloc(5);
  gFontTable->Add((Font *)Vrm::s_table[17], 0);
  gFontTable->Add((Font *)Vrm::s_table[18], 0);
  gFontTable->Add((Font *)Vrm::s_table[19], 0);
  gFontTable->Add((Font *)Vrm::s_table[16], 0);
  gFontTable->Add((Font *)Vrm::s_table[20], 0);
  m_scene->SetupEnd();
  CModuleGameMenu::SetupScene();
}

int CModuleGameMenu::DisplayOn() {
  int attached = Attach(1);
  Display *display = gDisplayTable.GetDisplay(m_display);

  if (display) {
    display->SelectScreen(m_scene->m_screen)->m_camera = (Camera *)m_camera;
  }
  return attached;
}

int CModuleGameMenu::DisplayOff() {
  int detached = Detach();
  int result = 0;

  if (detached) {
    result = CModule::DisplayOff() != 0;
  }
  return result;
}

void CModuleGameMenu::Destroy() {
  Scene *scene;

  if (m_camera) {
    delete m_camera;
    m_camera = 0;
  }
  if ((scene = m_scene)) {
    if (scene->m_sounds) {
      delete[] scene->m_sounds;
      m_scene->m_sounds = 0;
    }
    if (m_scene->m_eventSounds) {
      delete[] m_scene->m_eventSounds;
      m_scene->m_eventSounds = 0;
    }
  }
}

void CModuleGameMenu::Stop() {
  InputEvents::ReleaseAll(m_padHandlers, this);
  BindingsFree();
  FreeScene();
  if (gFontTable) {
    delete gFontTable;
    gFontTable = 0;
  }
}

void CModuleGameMenu::FreeScene() {
  if (gGameState.m_settings.m_restartMenu == GameSettings::RESTART_DEMO) {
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

static inline int Bit(int bit) { return 1 << bit; }

// The flags cleared one at a time: as Scene's FLAG_* constants they fold into
// one mask, and the original has an and per bit
inline void Scene::Reset() {
  m_state = STATE_SHOWN;
  m_prev = 0;
  m_flags = m_flags & ~Bit(0) & ~Bit(1) & ~Bit(2) & ~Bit(3);
}

/* The menu's frame: by the scene's state, the keys' pages followed (shown) or
 * what was chosen acted on (left: back, a choice, the options), then the
 * scene's buttons shown or not. */
int CModuleGameMenu::Frame() {
  GameMenuVars *vars;
  ScenePage *page;
  ScenePage *view;
  int state;
  int reset;
  int done;
  int quit;
  int restartSounds;
  int one;

  CModuleKeep::Frame();
  vars = &((GameMenuVarBuf *)m_scene->m_varBuf)->m_menu;
  m_scene->Frame();
  {
    Scene *scene = (Scene *)m_scene;

    scene->m_inputEvents = m_padEvents;
    state = scene->m_state;
  }
  {
    // read before the store to m_15C, which ends its value's life for global
    // CSE (read after it, the pointer is kept from here to the end and every
    // register after it changes)
    Scene *scene = (Scene *)m_scene;

    m_drawScene = 1;
    reset = 0;
    if (scene->m_state == Scene::STATE_CLOSING ||
        scene->m_state == Scene::STATE_OPEN_DONE) {
      page = scene->m_prev;
    } else {
      page = scene->m_page;
    }
  }
  view = page;
  done = 0;
  restartSounds = 1;
  one = 1;
  switch (state) {
  case Scene::STATE_SHOWN: {
    GameMenuKeys *keys;

    if (m_shown == SHOWN_MENU) {
      Sfx::StopRace();
    }
    if (m_shown == SHOWN_KEYS) {
      GameMenuKey *key = m_keys.Current();

      if (key && (key->m_word & GAME_MENU_KEY_MASK) ==
                     GameMenuKeys::KEY_CHAMP << GAME_MENU_KEY_SHIFT) {
        Sfx::StopRace();
      }
    }
    keys = &m_keys;
    if (m_shown == SHOWN_CAPTION || m_shown == SHOWN_KEYS) {
      SetVisible(1);
    }
    keys->FindCurrent();
    if (m_keys.m_found != -1) {
      GameMenuKey *found = &m_keys.m_keys[m_keys.m_found];

      m_scene->ClearHistory();
      m_scene->SetPage(found->m_page, 0);
      reset = 1;
      m_scene->Reset();
      found->m_timeLeft = found->m_length;
      if (found->m_word & GAME_MENU_KEY_FLAG_SOUNDS_OFF) {
        Sfx::StopRace();
      }
      if (found->m_word & GAME_MENU_KEY_FLAG_MUSIC) {
        if (found->m_sound == -1) {
          Music::Stop(0);
        } else {
          Music::Play(found->m_sound, 1);
        }
      }
      m_keys.m_found = -1;
      m_shown = SHOWN_KEYS;
    } else if (m_shown == SHOWN_KEYS) {
      GameMenuKey *key = keys->Current();

      if (key && !m_mr3->m_paused) {
        int flags = key->m_word;
        int over = 0;

        if ((flags & GAME_MENU_KEY_FLAG_TIMED) && key->m_timeLeft >= 0) {
          key->m_timeLeft -= gTimer.m_elapsed;
          over = key->m_timeLeft < 0;
        }
        if ((flags & GAME_MENU_KEY_FLAG_UNTIL_MUSIC) && Music::Ended()) {
          over = 1;
        }
        if (over && !keys->FindNext()) {
          m_scene->OpenPage("EndMenu", 0);
        }
      }
    }
    if (m_keysDelay == 0) {
      int i;

      for (i = 0; i < m_keysSet; i++) {
        m_scene->SetKey(Scene::KEY_OPTION, i, OptionKey);
      }
      m_keysSet = 0;
      m_keysDelay = -1;
    } else if (m_keysDelay != -1) {
      m_keysDelay--;
    }
    break;
  }
  case Scene::STATE_OPEN_DONE:
    InputEvents::ReleaseAll(m_padHandlers, this);
    m_scene->KeysInit();
    m_scene->m_state = Scene::STATE_OPENED;
    if (m_keysCleared) {
      m_keysDelay = GAME_MENU_KEYS_DELAY;
    }
    m_keysSet = m_keysToSet;
    break;
  case Scene::STATE_LEFT: {
    int &test = vars->m_test;
    int &restart = vars->m_restart;
    int &changeTrack = vars->m_changeTrack;
    int &restartReplay = vars->m_restartReplay;
    int &retry = vars->m_retry;
    int &resume = vars->m_resume;
    int &exitMenu = vars->m_exit;
    int &retire = vars->m_retire;
    int &replay = vars->m_replay;
    int &next = vars->m_next;
    int &playBonus = vars->m_playBonus;
    int &gestion = vars->m_gestionMoto;
    int &option = vars->m_option;
    int &previousMenu = vars->m_previousMenu;

    quit = 0;
    gGestionMoto = gestion;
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
      restartSounds = 0;
    } else if (previousMenu) {
      m_scene->SetPage(m_keptPage, 0);
    } else if (!test) {
      if (restart) {
        m_mr3->m_replaying = 0;
        done = 1;
        m_mr3->m_restart = one;
      } else if (retry) {
        gGameState.m_retries++;
        m_mr3->m_replaying = 0;
        done = 1;
        m_mr3->m_restart = one;
      } else if (replay) {
        m_mr3->m_replaying = one;
        m_mr3->m_restart = one;
        done = 1;
        m_keptPage = m_scene->m_page;
      } else if (!restartReplay) {
        if (resume || m_resumePending) {
          done = 1;
          m_resumePending = 0;
          m_resumeWait = GAME_MENU_RESUME_WAIT;
          m_keysCleared = 0;
        } else if (changeTrack) {
          quit = 1;
          gGameState.m_settings.m_restartMenu =
              GameSettings::RESTART_CHANGE_TRACK;
        } else if (exitMenu) {
          quit = 1;
        } else if (retire) {
          gGameState.m_raceFinished = 0;
          if (m_mr3->m_race->m_mode & Race::MODES_TWO_PLAYERS) {
            gGameState.m_settings.m_restartMenu = GameSettings::RESTART_RETIRED;
          }
          quit = 1;
        }
      }
    }
    if (next) {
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
        if (restartSounds) {
          Sfx::RestartRace();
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
    m_scene->m_state = Scene::STATE_SHOWN;
    m_scene->m_prev = 0;
    m_scene->ClearHistory();
    m_shown = SHOWN_NONE;
    m_scene->SetKey(Scene::KEY_MENU, 0, 0);
    m_scene->SetKey(Scene::KEY_MENU, 1, 0);
    test = 0;
    restart = 0;
    changeTrack = 0;
    restartReplay = 0;
    retry = 0;
    resume = 0;
    exitMenu = 0;
    retire = 0;
    replay = 0;
    next = 0;
    playBonus = 0;
    gestion = 0;
    option = 0;
    previousMenu = 0;
    break;
  }
  }
  {
    int buttons = 0;
    Scene *scene = (Scene *)m_scene;

    if (m_shown == SHOWN_MENU || m_shown == SHOWN_KEYS) {
      buttons = 1;
    }
    // FLAG_BUTTONS is bit 6
    scene->m_flags = (scene->m_flags & ~Scene::FLAG_BUTTONS) | (buttons << 6);
  }
  if (m_shown == SHOWN_KEYS) {
    GameMenuKey *key = m_keys.Current();

    if (key && (key->m_word & GAME_MENU_KEY_MASK) ==
                   GameMenuKeys::KEY_EMPTY << GAME_MENU_KEY_SHIFT) {
      m_scene->m_flags &= ~Scene::FLAG_BUTTONS;
    }
  }
  if (reset && view &&
      !strncmp(page->m_name, "SCORE_RESULTS", sizeof("SCORE_RESULTS") - 1)) {
    m_mr3->HidePlaces();
  }
  if (m_display != MODULE_NO_DISPLAY) {
    gDisplayTable.Get(m_display)->m_used |= DISPLAY_USED_BY_MODULE;
  }
  return 1;
}

/* Was chunk_24: the results pages (docs/matching/issue-25-langimg-chunk24.md).
 */

int CModuleGameMenu::Attach(int newLayout) { return 1; }

int CModuleGameMenu::Detach() { return 1; }

// The results screen: each line's place, name, flag and time, then the best
// lap's.
void CModuleGameMenu::ShowResults(Race *race) {
  char buf[16];
  int minutes, seconds, hundredths;
  Scene *scene;
  RecordTable *records;
  int flags;

  Sfx::StopRace();
  Rumble::s_motorsOn = 0;
  m_shown = SHOWN_KEYS;
  if (m_keys.FindFrom(0)) {
    scene = m_scene;
    m_shown = SHOWN_KEYS;
    scene->m_state = Scene::STATE_SHOWN;
    scene->m_prev = 0;
    flags = scene->m_flags;
    flags &= ~Scene::FLAG_BACK_ONE;
    flags &= ~Scene::FLAG_BACK_JUMP;
    flags &= ~Scene::FLAG_LEAVE;
    flags &= ~Scene::FLAG_TIMED_OUT;
    scene->m_flags = flags;
    TakeInput(1);
    SetActive(1);
    records = race->m_record;
    if (records) {
      ScenePage *page = m_scene->FindPage("Score_Top5");
      MenuEntry *entry;
      MenuEntry *numberEntry =
          (MenuEntry *)page->m_objects->Find("f_nb (1)", -1);
      Record *record;
      EntryData *data;
      int i, named;

      if (numberEntry) {
        if (gGameState.m_settings.m_language ==
            GameSettings::LANGUAGE_SWEDISH) {
          numberEntry->m_flagsWord &= ~Cobjet::FLAG_SHOWN;
        } else {
          numberEntry->m_flagsWord |= Cobjet::FLAG_SHOWN;
        }
      }
      for (i = 0; i < RECORD_TABLE_BEST_COUNT; i++) {
        record = &records->m_best[i];
        named = record->m_racer != -1;
        sprintf(buf, "f_%d (1)", i + 1);
        data = ((MenuEntry *)page->m_objects->Find(buf, -1))->m_data;
        data->m_text[1] = 0;
        data->m_text[0] = i + '1';
        sprintf(buf, "f_name%d (1)", i + 1);
        entry = (MenuEntry *)page->m_objects->Find(buf, -1);
        entry->m_data->m_text = record->m_name;
        if (((s8 *)record->m_name)[0]) { // read signed, as the original
          entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
        } else {
          entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
        sprintf(buf, "name%d", i + 1);
        page->WidgetTextSelect(buf, named, 1);
        sprintf(buf, "f_score%d (1)", i + 1);
        entry = (MenuEntry *)page->m_objects->Find(buf, -1);
        if (records->m_lowFirst) {
          if (TimeSplit(record->m_value, &minutes, &seconds, &hundredths)) {
            SetText(page, entry, "%2d:%02d:%02d", minutes, seconds, hundredths)
                ->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          } else {
            SetText(page, entry, "--:--:--")->m_bits.m_flags |=
                Cobjet::FLAG_SHOWN;
          }
        } else {
          if (record->m_value != 0) {
            if (record->m_value != -1) {
              SetText(page, entry, "%5d", record->m_value)->m_bits.m_flags |=
                  Cobjet::FLAG_SHOWN;
              continue;
            }
          }
          entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
      }
      record = &records->m_one;
      named = record->m_racer != -1;
      memcpy(buf, "f_btname", sizeof("f_btname"));
      entry = (MenuEntry *)page->m_objects->Find(buf, strlen(buf));
      data = entry->m_data;
      if (!records->m_lowFirst || gGameState.m_mode == GameState::MODE_TRIAL) {
        entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      } else {
        entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      }
      data->m_text = record->m_name;
      page->WidgetTextSelect("btname", named, 1);
      memcpy(buf, "f_btime", sizeof("f_btime"));
      entry = (MenuEntry *)page->m_objects->Find(buf, strlen(buf));
      if (records->m_lowFirst && gGameState.m_mode != GameState::MODE_TRIAL) {
        entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
        if (TimeSplit(record->m_value, &minutes, &seconds, &hundredths)) {
          SetText(page, entry, "%2d:%02d:%02d", minutes, seconds, hundredths);
        } else {
          SetText(page, entry, "--:--:--");
        }
      } else {
        entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      }
      entry = (MenuEntry *)page->m_objects->Find("f_pheuk (1)", -1);
      if (!records->m_lowFirst || gGameState.m_mode == GameState::MODE_TRIAL) {
        entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      } else {
        entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      }
      if (named) {
        page->m_state = Scene::STATE_TYPING; // the record's name typed in
      }
    }
    FillScore(race);
    return;
  }
  m_shown = SHOWN_NONE;
}

void CModuleGameMenu::FillScore(Race *race) {
  Scene *scene = m_scene;
  ScenePage *page;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  if (page) {
    if (!strcmp(page->m_name, "SCORE_RESULTS")) {
      FillResults(race, page);
    } else if (!strcmp(page->m_name, "SCORE_ENDRACE")) {
      FillEndRace(race, page);
    } else if (!strcmp(page->m_name, "SCORE_TOP5")) {
      FillTop5(race, page);
    } else if (!strcmp(page->m_name, "SCORE_CHAMP")) {
      FillChamp(race, page);
    }
  }
}

// The race's summary: the place, the time and the best lap.
void CModuleGameMenu::FillResults(Race *race, ScenePage *page) {
  int shown[3];
  char buf[16];
  MenuEntry *placeLabel, *timeLabel, *bestLabel, *placeValue, *timeValue,
      *bestValue;
  RaceEntry *entry;
  int human;

  memset(shown, 0, sizeof(shown));
  placeLabel = (MenuEntry *)page->m_objects->Find("f_label1 (1)", -1);
  timeLabel = (MenuEntry *)page->m_objects->Find("f_label2 (1)", -1);
  bestLabel = (MenuEntry *)page->m_objects->Find("f_label3 (1)", -1);
  placeValue = (MenuEntry *)page->m_objects->Find("f_value1 (1)", -1);
  timeValue = (MenuEntry *)page->m_objects->Find("f_value2 (1)", -1);
  bestValue = (MenuEntry *)page->m_objects->Find("f_value3 (1)", -1);
  placeLabel->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
  timeLabel->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
  bestLabel->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
  placeValue->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
  timeValue->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
  bestValue->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
  human = race->m_humanEntries[0];
  if (human != -1) {
    entry = 0;
    if (human >= 0) {
      entry = &race->m_entries[human];
    }
    if (entry) {
      int racing = 0;
      RaceEntry *first = race->m_entries;
      RaceEntry *last = first + RACE_MAX_ENTRIES - 1;

      do {
        if (((u32)last->m_flags >> 6) & 1) { // m_bits.m_racing
          racing++;
        }
      } while (last-- != first);
      if (racing >= 2 &&
          !(race->m_mode & (Race::MODE_TRAINING | Race::MODES_STUNTS))) {
        int place = race->m_placeOf[human];

        if (place >= CHAMP_PODIUM_PLACES) {
          SetMr3Text(page, placeLabel, CModuleMr3::TEXT_PLACE)
              ->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          SetText(page, placeValue, "%d", place + 1)->m_bits.m_flags |=
              Cobjet::FLAG_SHOWN;
          shown[0] = 1;
        }
      }
      if (race->m_mode != Race::MODE_FREESTYLE &&
          race->m_mode != Race::MODE_TRIAL) {
        if (TimeToStr(buf, entry->m_time, 0)) {
          SetMr3Text(page, timeLabel, CModuleMr3::TEXT_TIME)->m_bits.m_flags |=
              Cobjet::FLAG_SHOWN;
          SetText(page, timeValue, buf)->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          shown[1] = 1;
        }
      }
      if (race->m_mode == Race::MODE_FREESTYLE) {
        SetMr3Text(page, bestLabel, CModuleMr3::TEXT_SCORE)->m_bits.m_flags |=
            Cobjet::FLAG_SHOWN;
        SetText(page, bestValue, "%d %s", entry->m_points,
                m_mr3->Text(CModuleMr3::TEXT_POINTS))
            ->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
        shown[2] = 1;
      } else if (race->m_mode == Race::MODE_TRIAL) {
        if (TimeToStr(buf, entry->m_time, 0)) {
          SetMr3Text(page, bestLabel, CModuleMr3::TEXT_TIME)->m_bits.m_flags |=
              Cobjet::FLAG_SHOWN;
          SetText(page, bestValue, buf)->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          shown[2] = 1;
        }
      } else if (!(race->m_mode & Race::MODES_STUNTS)) {
        u32 best = (u32)-1;
        int i;

        for (i = race->m_laps - 1; i >= 0; i--) {
          if (i > 0 || !race->m_settings->m_lapZeroNoBest) {
            u32 lapTime = race->m_lapTimes[human][i];

            if (lapTime != (u32)-1 && (lapTime < best || best == (u32)-1)) {
              best = lapTime;
            }
          }
        }
        if (best != (u32)-1) {
          TimeToStr(buf, best, 0);
          SetMr3Text(page, bestLabel, CModuleMr3::TEXT_BEST_LAP)
              ->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          SetText(page, bestValue, buf)->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          shown[1] = 1;
        } else {
          bestValue->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
      }
    }
  }
  {
    MenuEntry *background2 =
        (MenuEntry *)page->m_objects->Find("fond2 (1)", -1);
    MenuEntry *background3 =
        (MenuEntry *)page->m_objects->Find("fond3 (1)", -1);

    if (shown[0]) {
      background2->m_flagsWord |= Cobjet::FLAG_SHOWN;
      background3->m_flagsWord &= ~Cobjet::FLAG_SHOWN;
    } else {
      background3->m_flagsWord |= Cobjet::FLAG_SHOWN;
      background2->m_flagsWord &= ~Cobjet::FLAG_SHOWN;
    }
  }
}

/* The five bikes' lines: number, name, model and time or state. The time's two
 * sources as one test (`module->m_replaying || mode == MODE_ARRIVED`, the
 * time chosen by a ternary
 * on the same flag), the states as an if/else chain, and the kind compared
 * through a (short) cast (as an int bitfield compare GCC masks it with andi;
 * the original shifts it out). */
void CModuleGameMenu::FillEndRace(Race *race, ScenePage *page) {
  char buf[16];
  int i;

  for (i = 0; i < GAME_MENU_RESULT_LINES; i++) {
    int index = race->m_byPlace[i];
    RaceEntry *racer = 0;
    RaceEntry *shown;
    MenuEntry *line;
    EntryData *data;

    if (index >= 0) {
      racer = &race->m_entries[index];
    }
    sprintf(buf, "f_ov%d (1)", i + 1);
    line = (MenuEntry *)page->m_objects->Find(buf, -1);
    shown = racer;
    if (shown) {
      line->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      line->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    sprintf(buf, "f_%d (1)", i + 1);
    line = (MenuEntry *)page->m_objects->Find(buf, -1);
    data = line->m_data;
    if (shown) {
      data->m_text[1] = 0;
      data->m_text[0] = i + '1';
      line->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      line->m_colour = RGB(255, 255, 255);
    } else {
      line->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    sprintf(buf, "f_name%d (1)", i + 1);
    line = (MenuEntry *)page->m_objects->Find(buf, -1);
    if (shown) {
      SetText(page, line, racer->m_name);
      line->m_colour = RGB(255, 255, 255);
      line->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      if ((short)racer->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
        line->m_colour = RGB(255, 255, 0); // a player's in yellow
      } else {
        line->m_colour = RGB(255, 255, 255);
      }
    } else {
      line->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    sprintf(buf, "f_score%d (1)", i + 1);
    line = (MenuEntry *)page->m_objects->Find(buf, -1);
    if (shown) {
      CModuleMr3 *module = m_mr3;
      int time;

      if (module->m_replaying ||
          racer->m_flagBytes[1] == RaceEntry::MODE_ARRIVED) {
        time = module->m_replaying ? race->m_endTimes[index] : racer->m_time;
        if (time != -1) {
          int minutes, seconds, hundredths;

          TimeSplit(time, &minutes, &seconds, &hundredths);
          SetText(page, line, "%2d:%02d:%02d", minutes, seconds, hundredths);
        } else {
          SetText(page, line, "--:--:--");
        }
      } else if (racer->m_flagBytes[1] == RaceEntry::MODE_RUNNING) {
        int dash = module->m_frames & 3; // the dash moved along, a step a frame

        if (dash == 0) {
          SetText(page, line, "-   ");
        } else if (dash == 1) {
          SetText(page, line, " -  ");
        } else if (dash == 2) {
          SetText(page, line, "  - ");
        } else {
          SetText(page, line, "   -");
        }
      } else if (racer->m_flagBytes[1] == RaceEntry::MODE_NOT_STARTED) {
        SetText(page, line, "----");
      } else if (racer->m_flagBytes[1] == RaceEntry::MODE_ELIMINATED) {
        char *text = module->Text(CModuleMr3::TEXT_OUT);

        if (text) {
          SetText(page, line, text);
        } else {
          SetText(page, line, "****");
        }
      }
      if ((short)racer->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
        line->m_colour = RGB(255, 255, 0); // a player's in yellow
      } else {
        line->m_colour = RGB(255, 255, 255);
      }
      line->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      line->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
  }
}

void CModuleGameMenu::FillTop5(Race *race, ScenePage *page) {
  char buf[16];
  RecordTable *records = race->m_record;
  char *name = records->m_best[0].m_name;
  int *value = &records->m_best[0].m_value;
  int i;
  MenuEntry *entry;

  for (i = 0; i < RECORD_TABLE_BEST_COUNT; i++) {
    if (value && *value != -1) {
      sprintf(buf, "f_name%d (1)", i + 1);
      entry = (MenuEntry *)page->m_objects->Find(buf, -1);
      Record::SetName(name, entry->m_data->m_text);
    }
    name += sizeof(Record); // the next record's
    value += sizeof(Record) / sizeof(*value);
  }
  entry = (MenuEntry *)page->m_objects->Find("f_btname (1)", -1);
  Record::SetName(records->m_one.m_name, entry->m_data->m_text);
}

// Each of the five places' lines: the bike's name, its place digit and its
// time. The kind's test picks between two identical calls: GCC cross-jumps them
// after reload and the test's sll/sra stay, as in the original.
void CModuleGameMenu::FillChamp(Race *race, ScenePage *page) {
  char buf[16];
  int i;

  for (i = 0; i < GAME_MENU_RESULT_LINES; i++) {
    int seatIndex = race->m_rankByPoints[i];
    Seat *seat;
    RaceEntry *racer;
    int shown;
    MenuEntry *line;
    EntryData *data;

    if (seatIndex != -1) {
      RaceEntry *found;

      seat = &gGameState.m_seats[seatIndex];
      found = 0;
      if (seatIndex >= 0) {
        found = &race->m_entries[seatIndex];
      }
      racer = found;
    } else {
      seat = 0;
      racer = 0;
    }
    shown = 0;
    if (seat) {
      shown = seat->m_rank != 0;
    }
    sprintf(buf, "f_name%d (1)", i + 1);
    line = (MenuEntry *)page->m_objects->Find(buf, -1);
    data = line->m_data;
    if (shown) {
      line->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      if ((racer->m_flags << 26 >> 27) ==
          RaceEntry::KIND_PLAYER) { // m_bits.m_kind
        SetText(page, line, racer->m_name);
      } else {
        SetText(page, line, racer->m_name);
      }
    } else {
      line->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    shown = shown && ((s8 *)data->m_text)[0];
    sprintf(buf, "f_%d (1)", i + 1);
    line = (MenuEntry *)page->m_objects->Find(buf, -1);
    data = line->m_data;
    data->m_text[1] = 0;
    if (shown && seatIndex != -1) {
      line->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      data->m_text[0] = i + '1';
    } else {
      line->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    sprintf(buf, "f_score%d (1)", i + 1);
    line = (MenuEntry *)page->m_objects->Find(buf, -1);
    if (shown && racer) {
      line->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      SetText(page, line, "%4d", racer->m_points);
    } else {
      line->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
  }
}

void CModuleGameMenu::OpenPage(const char *name, int title) {
  ScenePage *page;
  MenuEntry *background, *championBackground;
  Scene *scene;
  int flags;

  m_scene->ClearHistory();
  page = m_scene->OpenPage(name, 0);
  if (!page) {
    return;
  }
  background = (MenuEntry *)page->m_objects->Find("fond (1)", -1);
  championBackground = (MenuEntry *)page->m_objects->Find("fonda (1)", -1);
  if (championBackground) {
    if (background) {
      if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
        background->m_flagsWord &= ~Cobjet::FLAG_SHOWN;
        championBackground->m_flagsWord |= Cobjet::FLAG_SHOWN;
      } else {
        background->m_flagsWord |= Cobjet::FLAG_SHOWN;
        championBackground->m_flagsWord &= ~Cobjet::FLAG_SHOWN;
      }
    } else {
      championBackground->m_flagsWord |= Cobjet::FLAG_SHOWN;
    }
  } else if (background) {
    background->m_flagsWord |= Cobjet::FLAG_SHOWN;
  }
  if (!stricmp(page->m_name, "QA_ELIMINATED")) {
    Widget *retryWidget = page->FindWidget("RETRY");
    Widget *retireWidget = page->FindWidget("Retire");

    if (retryWidget && retireWidget) {
      if (gGameState.m_retries >= GAME_MENU_MAX_RETRIES) {
        ScriptOp *op;

        ((WidgetWord *)retryWidget)->m_state = 0; // can't be focused
        retireWidget->m_action = Widget::ACTION_LEAVE;
        // the group's first value set to 0
        op = page->m_groups[1].m_lists->m_init.m_ops;
        op->m_op = ScriptOp::OP_PUSH;
        switch (op->m_kind) {
        case ScriptOp::KIND_VARIABLE:
        case ScriptOp::KIND_POINTER:
          *op->m_address = 0;
          break;
        case ScriptOp::KIND_CONSTANT:
          op->m_value = 0;
          break;
        }
      } else {
        ((WidgetWord *)retryWidget)->m_state = WIDGET_STATE_PRESSABLE;
      }
    }
  }
  if (title != -1) {
    SetMr3TextNamed(page, "f_title (1)", title);
  }
  scene = m_scene;
  scene->m_state = Scene::STATE_SHOWN;
  scene->m_prev = 0;
  flags = scene->m_flags;
  flags &= ~Scene::FLAG_BACK_ONE;
  flags &= ~Scene::FLAG_BACK_JUMP;
  flags &= ~Scene::FLAG_LEAVE;
  flags &= ~Scene::FLAG_TIMED_OUT;
  scene->m_flags = flags;
  Sfx::StopRace();
  Rumble::s_motorsOn = 0;
  TakeInput(1);
  SetActive(1);
  SetVisible(1);
}

void CModuleGameMenu::OpenMenu(const char *name, int title, int unused) {
  OpenPage(name, title);
  m_shown = SHOWN_MENU;
  Sfx::StopRace();
}

/* As CModuleGameMenu::OpenPage, from outside: skipped within two seconds of
 * the last one (unless forced) or while busy. */
void CModuleGameMenu::ShowCaption(const char *name, int time, int fillOnce,
                                  int arg, int force, int sprite) {
  Scene *scene;
  int flags, visible;
  int on;

  if (m_captionShown != -1 &&
      gTimer.m_gameTime - m_captionShown <= SECONDS(2) && !force) {
    return;
  }
  visible = m_f.m_visible;
  if (visible) {
    return;
  }
  if (m_shown) {
    return;
  }
  m_scene->ClearHistory();
  if (!m_scene->OpenPage(name, 0)) {
    return;
  }
  scene = m_scene;
  scene->m_state = Scene::STATE_SHOWN;
  scene->m_prev = 0;
  flags = scene->m_flags;
  flags &= ~Scene::FLAG_BACK_ONE;
  flags &= ~Scene::FLAG_BACK_JUMP;
  flags &= ~Scene::FLAG_LEAVE;
  flags &= ~Scene::FLAG_TIMED_OUT;
  scene->m_flags = flags;
  TakeInput(0);
  // The second call's 1 in a variable: with the literal, GCC sets the flag
  // below to 1 and then -1 over it; the original has two arms. The argument
  // stored first, then the time, as the original loads it before storing the
  // time (the permuter's find).
  on = 1;
  SetActive(on);
  m_captionArg = arg;
  m_captionTime = time;
  m_captionFill = fillOnce ? -1 : 1;
  m_shown = SHOWN_CAPTION;
  m_captionSprite = sprite;
}

// qsort's comparison of two riders' words, (total time << 8) | index
// (CModuleGameMenu::FillResultPages)
int CModuleGameMenu::CompareTotals(const void *first, const void *second) {
  return (*(int *)first & ~7) - (*(int *)second & ~7);
}

// A bike's name, with its number for some. The name and number read into locals
// before the call: the format's lui then comes before the stack arguments'
// stores, as the original's (group D61). A macro: the entry is read in each
// arm, as the original reads it; an inline function reads it once first
#define SET_BIKE_NAME(module, page, entry, racer)                              \
  {                                                                            \
    int kind = (racer)->m_bits.m_kind;                                         \
    if (kind == RaceEntry::KIND_PLAYER) {                                      \
      char *name = (racer)->m_name;                                            \
      char *number = (racer)->m_recordName;                                    \
      module->SetText(page, entry, "%s (%s)", name, number);                   \
    } else {                                                                   \
      module->SetText(page, entry, (racer)->m_name);                           \
    }                                                                          \
  }

// Group D61 (101 -> 56 aligned): first declared after the first loop, the stack
// arguments in locals, the sprites' entries as block locals. Group D63 (56 -> 1
// aligned): one entry for every arm, the run's time split in an if/else,
// count = 0 after the calls. Group D65: the team line's text and count in
// locals (matched).
/* The results' screens filled in, each by its definition's name: the
 * player's best lap and place, the places and times of a race, a duel's,
 * a bike's best lap, team and place, the run's best lap and course. */
void CModuleGameMenu::FillResultPages(Race *race) {
  char buf[16];
  // The pages' lines' entries, a column each (which depends on the page)
  MenuEntry *rows3[GAME_MENU_RESULT_LINES];
  MenuEntry *rows2[GAME_MENU_RESULT_LINES];
  MenuEntry *rows1[GAME_MENU_RESULT_LINES];
  MenuEntry *rows4[GAME_MENU_RESULT_LINES];
  u32 totals[RACE_MAX_ENTRIES];   // (total time << 8) | entry, of those racing
  int finished[RACE_MAX_ENTRIES]; // every lap run, by entry
  Scene *scene = m_scene;
  ScenePage *page;
  // One entry variable for all the arms: its pseudo then sums their references
  // and lives, and the duel's and bike's arms give their bikes $s0 before it,
  // as the original's (group D63)
  MenuEntry *entry;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  if (m_shown != SHOWN_CAPTION || !page || m_f.m_visible >= 0) {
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
  if (!strcmp(page->m_name, "REPLAY_REPLAY")) {
    int minutes, seconds, hundredths;
    entry = (MenuEntry *)page->m_objects->Find("f_beslap (1)", -1);
    int shown;
    RaceEntry *racer;

    entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    shown = 0;
    if (~race->BestLapTime() &&
        TimeSplit(race->BestLapTime(), &minutes, &seconds, &hundredths)) {
      s8 *text = (s8 *)m_mr3->Text(CModuleMr3::TEXT_BEST_LAP);

      if (text && *text) {
        SetText(page, entry, "%s   %2d:%02d:%02d", text, minutes, seconds,
                hundredths);
        shown = 1;
        entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      }
    }
    entry = (MenuEntry *)page->m_objects->Find("f_bandbas2 (1)", -1);
    if (shown) {
      entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    racer = race->EntryAt(m_captionArg);
    entry = (MenuEntry *)page->m_objects->Find("f_reslap (1)", -1);
    if (racer) {
      int lapsLeft;

      entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      lapsLeft = race->m_laps - racer->m_lap;
      if (lapsLeft >= 2) {
        s8 *text = (s8 *)m_mr3->Text(CModuleMr3::TEXT_LAPS);

        if (text && *text) {
          char *end = IntToStr(gTextWork, lapsLeft);

          *end = ' ';
          strcpy(end + 1, (char *)text);
          SetText(page, entry, gTextWork);
        } else {
          entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
      } else if (lapsLeft == 1) {
        s8 *text = (s8 *)m_mr3->Text(CModuleMr3::TEXT_FINAL_LAP);

        if (text && *text) {
          SetText(page, entry, (char *)text);
        } else {
          entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
        }
      } else {
        entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      }
    } else {
      entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
  } else if (!strcmp(page->m_name, "REPLAY_CLASTOUR")) {
    int i, count, laps, last, minutes, seconds, hundredths;
    u32 total;

    for (i = 0; i < GAME_MENU_RESULT_LINES; i++) {
      sprintf(buf, "f_ov%d (1)", i + 1);
      rows3[i] = (MenuEntry *)page->m_objects->Find(buf, -1);
      rows3[i]->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      sprintf(buf, "f_pos%d (1)", i + 1);
      rows2[i] = (MenuEntry *)page->m_objects->Find(buf, -1);
      rows2[i]->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      sprintf(buf, "f_name%d (1)", i + 1);
      rows1[i] = (MenuEntry *)page->m_objects->Find(buf, -1);
      rows1[i]->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      if (i == 0) {
        rows1[0]->m_colour = RGB(255, 255, 0); // the first in yellow
      }
      sprintf(buf, "f_temps%d (1)", i + 1);
      rows4[i] = (MenuEntry *)page->m_objects->Find(buf, -1);
      rows4[i]->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      if (i == 0) {
        rows4[0]->m_colour = RGB(255, 255, 0);
      }
    }
    // first declared here, after the first loop: its pseudo then comes after
    // the loop's hoisted addresses and its spill slot after theirs (0xFC), as
    // the original's (group D61)
    u32 first = (u32)-1;
    laps = m_captionArg;
    last = laps - 1;
    SetTextNamed(page, "f_num1 (1)", "%d", laps);
    SetTextNamed(page, "f_num2 (1)", "%d", race->m_laps);
    SetTextNamed(page, "f_circui (1)", race->m_settings->m_trackName);
    strupr(gTextWork);
    // count = 0 after the calls: scheduled after the first call's arguments, as
    // the original's
    count = 0;
    for (i = 0; i < RACE_MAX_ENTRIES; i++) {
      int lap = last;
      RaceEntry *racer = race->EntryAt(i);

      if (racer && ((u32)racer->m_flags >> 6) & 1) { // m_bits.m_racing
        total = 0;
        finished[i] = 1;
        do {
          u32 lapTime = race->m_endLapTimes[i][lap];

          // a lap not run counts 200 s (the -1 added)
          if (lapTime == (u32)-1) {
            total += SECONDS(200) + lapTime;
            finished[i] = 0;
          } else {
            total += lapTime;
          }
        } while (--lap >= 0);
        if (total != (u32)-1) {
          totals[count++] = (total << 8) | i;
        }
      }
    }
    if (count >= 2) {
      qsort(totals, count, sizeof(*totals), CompareTotals);
    }
    if (count > 0) {
      for (i = 0; i < count; i++) {
        u32 word = totals[i]; // (total << 8) | entry
        int entryIndex = word & 0xFF;
        RaceEntry *racer;

        total = word >> 8;
        racer = race->EntryAt(entryIndex);

        SET_BIKE_NAME(this, page, rows1[i], racer);
        rows1[i]->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
        if (finished[entryIndex]) {
          // gap set in an if/else (and no do around the else arm's store): this
          // arm's flags build their own -0x800 and the else arm's reuse e1's,
          // as the original's (group D63)
          u32 gap;

          if (first == (u32)-1) {
            gap = total;
            first = gap;
          } else {
            gap = total - first;
          }
          if (TimeSplit(gap, &minutes, &seconds, &hundredths)) {
            SetText(page, rows4[i], "%2d:%02d:%02d", minutes, seconds,
                    hundredths);
            rows4[i]->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          }
        } else {
          SetText(page, rows4[i], "--:--:--");
          rows4[i]->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
        }
        rows3[i]->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
        rows2[i]->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      }
    }
  } else if (!strcmp(page->m_name, "REPLAY_DIFPILOT")) {
    int minutes, seconds, hundredths;
    Mr3Pair *gap = (Mr3Pair *)m_captionArg; // the caption's argument
                                            // (chunk_35: the racers' gap)
    int behind = gap->m_behind;
    int ahead = gap->m_ahead;
    RaceEntry *behindRacer = race->EntryAt(behind);
    RaceEntry *aheadRacer = race->EntryAt(ahead);
    EntryData *data;

    entry = (MenuEntry *)page->m_objects->Find("f_name1 (1)", -1);
    SET_BIKE_NAME(this, page, entry, behindRacer);
    entry = (MenuEntry *)page->m_objects->Find("f_name2 (1)", -1);
    SET_BIKE_NAME(this, page, entry, aheadRacer);
    SetListText(page, "f_team1 (1)", gGameState.m_seats[behind].m_bike);
    SetListText(page, "f_team2 (1)", gGameState.m_seats[ahead].m_bike);
    // The sprites' entries as block locals: they don't live across a call, so
    // they stay in $a3, as the original's; e (the names' and the time's) takes
    // $s1 (group D61)
    {
      MenuEntry *entry =
          (MenuEntry *)page->m_objects->Find("f_ecurie1 (1)", -1);

      if (m_captionSprite) {
        entry->m_flagsWord |= Cobjet::FLAG_SHOWN;
        page->SetSprite((Cobjet *)entry,
                        m_bikeSprites[gGameState.m_seats[behind].m_bike]);
      } else {
        entry->m_flagsWord &= ~Cobjet::FLAG_SHOWN;
      }
    }
    {
      MenuEntry *entry =
          (MenuEntry *)page->m_objects->Find("f_ecurie2 (1)", -1);

      if (m_captionSprite) {
        entry->m_flagsWord |= Cobjet::FLAG_SHOWN;
        page->SetSprite((Cobjet *)entry,
                        m_bikeSprites[gGameState.m_seats[ahead].m_bike]);
      } else {
        entry->m_flagsWord &= ~Cobjet::FLAG_SHOWN;
      }
    }
    data = ((MenuEntry *)page->m_objects->Find("f_9c419136 (1)", -1))->m_data;
    data->m_text[0] = gap->m_behindPlace + '1';
    data->m_text[1] = 0;
    data = ((MenuEntry *)page->m_objects->Find("f_dbe1ebe6 (1)", -1))->m_data;
    data->m_text[0] = gap->m_aheadPlace + '1';
    data->m_text[1] = 0;
    entry = (MenuEntry *)page->m_objects->Find("f_02b4d698 (1)", -1);
    TimeSplit(gap->m_aheadTime - gap->m_behindTime, &minutes, &seconds,
              &hundredths);
    if (minutes > 0) {
      SetText(page, entry, "%2d:%02d:%02d", minutes, seconds, hundredths);
    } else {
      SetText(page, entry, "%2d:%02d", seconds, hundredths);
    }
  } else if (!strcmp(page->m_name, "REPLAY_PILOTE")) {
    int index = m_captionArg;
    RaceEntry *racer = race->EntryAt(index);

    if (racer) {
      int minutes, seconds, hundredths;
      entry = (MenuEntry *)page->m_objects->Find("f_beslap (1)", -1);
      MenuEntry *country;

      entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      if (!gGameState.m_demo) {
        int lap = m_mr3->m_race->m_laps - 1;
        u32 best = (u32)-1;

        for (; lap >= 0; lap--) {
          u32 lapTime = race->m_endLapTimes[index][lap];

          if (lapTime && lapTime != (u32)-1 &&
              (best == (u32)-1 || lapTime < best)) {
            best = lapTime;
          }
        }
        if (best && TimeSplit(best, &minutes, &seconds, &hundredths)) {
          s8 *text = (s8 *)m_mr3->Text(CModuleMr3::TEXT_BEST_LAP);

          if (text && *text) {
            SetText(page, entry, "%s   %2d:%02d:%02d", text, minutes, seconds,
                    hundredths);
            entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          }
        }
      }
      SetListText(page, "f_team (1)", gGameState.m_seats[index].m_bike);
      {
        MenuEntry *entry =
            (MenuEntry *)page->m_objects->Find("f_ecurie1 (1)", -1);

        if (m_captionSprite) {
          entry->m_flagsWord |= Cobjet::FLAG_SHOWN;
          page->SetSprite((Cobjet *)entry,
                          m_bikeSprites[gGameState.m_seats[index].m_bike]);
        } else {
          entry->m_flagsWord &= ~Cobjet::FLAG_SHOWN;
        }
      }
      entry = (MenuEntry *)page->m_objects->Find("f_name2 (1)", -1);
      SET_BIKE_NAME(this, page, entry, racer);
      if (race->m_placeOf[index] != -1) {
        SetTextNamed(page, "f_rank (1)", "%d", race->m_placeOf[index] + 1);
        entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
      } else {
        entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      }
      // The last entries' own variable (group D61)
      MenuEntry *riders = (MenuEntry *)page->m_objects->Find("f_age (1)", -1);
      riders->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      country = (MenuEntry *)page->m_objects->Find("f_pays (1)", -1);
      country->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      if (racer->m_team != -1) {
        if (gTeams[racer->m_team].m_riders >= 2) {
          // The text and the count read into locals first, in that order, with
          // the format a literal (its address split): sched1 places
          // the format's lui after the count's address, as the original (group
          // D65)
          s8 *text = (s8 *)m_mr3->Text(CModuleMr3::TEXT_TEAM_RIDERS);
          int count = gTeams[racer->m_team].m_riders;
          SetText(page, riders, "%d %s", count, text);
          riders->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          ShowEntry(page, "f_bandhaut");
        } else {
          HideEntry(page, "f_bandhaut");
        }
        if (gTeams[racer->m_team].m_text != -1) {
          SetMr3Text(page, country,
                     gTeams[racer->m_team].m_text +
                         CModuleMr3::TEXT_FIRST_COUNTRY);
          country->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
        }
      }
    } else {
      m_captionTime = 0;
    }
  } else if (!strcmp(page->m_name, "REPLAY_PRESENT")) {
    entry = (MenuEntry *)page->m_objects->Find("f_beslap (1)", -1);

    if (~race->BestLapTime() &&
        gGameState.m_track != 13) { // (track 13 shows no best lap)
      s8 *text = (s8 *)m_mr3->Text(CModuleMr3::TEXT_BEST_LAP);

      TimeToStr(gTextWork, race->BestLapTime(), 0);
      if (text && *text) {
        SetText(page, entry, "%s %s", text, gTextWork);
      } else {
        SetText(page, entry, "Best lap %s", gTextWork);
      }
      entry->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    entry = (MenuEntry *)page->m_objects->Find("f_lap (1)", -1);
    if (gGameState.m_mode == GameState::MODE_TRIAL ||
        gGameState.m_mode == GameState::MODE_FREESTYLE) {
      entry->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    } else {
      s8 *text;
      // The buffer's address in a variable for the number and the
      // empty string (the call after them takes it as a constant):
      // set into a pseudo, it is the one already in $s2 for a later
      // call's stack argument, as the original's (113 to 108
      // aligned, the original's 1551 instructions)
      char *buf = gTextWork;

      if ((u32)race->m_laps < 2) {
        text = (s8 *)m_mr3->Text(CModuleMr3::TEXT_LAP);
      } else {
        text = (s8 *)m_mr3->Text(CModuleMr3::TEXT_LAPS);
      }

      if (text && *text) {
        char *end = IntToStr(buf, race->m_laps);

        *end = ' ';
        strcpy(end + 1, (char *)text);
      } else {
        *buf = 0;
      }
      SetText(page, entry, gTextWork);
    }
    if (gGameState.m_settings.m_speedUnits) {
      SetTextNamed(page, "f_klm (1)", race->m_settings->m_lengthKm);
    } else {
      SetTextNamed(page, "f_klm (1)", race->m_settings->m_lengthMiles);
    }
    strcpy(gTextWork, race->m_settings->m_country);
    strupr(gTextWork);
    SetTextNamed(page, "f_pays (1)", "(%s)", gTextWork);
    strcpy(gTextWork, race->m_settings->m_trackName);
    strupr(gTextWork);
    SetTextNamed(page, "f_track (1)", gTextWork);
  } else if (!strcmp(page->m_name, "REPLAY_BESTLAP")) {
    int index = m_captionArg;
    RaceEntry *racer = race->EntryAt(index);
    MenuEntry *sprite = (MenuEntry *)page->m_objects->Find("f_ecurie1 (1)", -1);
    int lap;
    u32 best;
    char *text;

    if (m_captionSprite) {

      sprite->m_flagsWord |= Cobjet::FLAG_SHOWN;
      page->SetSprite((Cobjet *)sprite,
                      m_bikeSprites[gGameState.m_seats[index].m_bike]);
    } else {
      sprite->m_flagsWord &= ~Cobjet::FLAG_SHOWN;
    }
    lap = racer->m_lap - 1;
    best = (u32)-1;
    if (lap >= RACE_MAX_LAPS) {
      lap = RACE_MAX_LAPS - 1;
    }
    for (; lap >= 0; lap--) {
      u32 lapTime = race->m_endLapTimes[index][lap];

      if (lapTime && lapTime != (u32)-1 &&
          (best == (u32)-1 || lapTime < best)) {
        best = lapTime;
      }
    }
    gTextWork[0] = 0;
    text = gTextWork;
    if (best != (u32)-1) {
      TimeToStr(text, best, 0);
      SetTextNamed(page, "f_beslap (1)", text)->m_bits.m_flags |=
          Cobjet::FLAG_SHOWN;
    } else {
      HideEntry(page, "f_beslap (1)");
    }
    if (racer->m_team != -1) {
      SetTextNamed(page, "f_team (1)", gTeamNames[racer->m_team].m_name);
    }
    SetTextNamed(page, "f_name2 (1)", racer->m_name);
  } else if (!strcmp(page->m_name, "REPLAY_STARTING")) {
    int i;

    SetTextNamed(page, "f_circui (1)", race->m_settings->m_trackName);
    for (i = 0; i < GAME_MENU_RESULT_LINES; i++) {
      sprintf(buf, "f_%d (1)", i + 1);
      rows1[i] = (MenuEntry *)page->m_objects->Find(buf, -1);
      rows1[i]->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      sprintf(buf, "f_oval%d (1)", i + 1);
      rows2[i] = (MenuEntry *)page->m_objects->Find(buf, -1);
      rows2[i]->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
      sprintf(buf, "f_name%d (1)", i + 1);
      rows3[i] = (MenuEntry *)page->m_objects->Find(buf, -1);
      rows3[i]->m_bits.m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    for (i = 0; i < GAME_MENU_RESULT_LINES; i++) {
      int entryIndex = gGameState.m_entryOrder[i];

      if (entryIndex != -1) {
        RaceEntry *racer = race->EntryAt(entryIndex);

        if (((u32)racer->m_flags >> 6) & 1) { // m_bits.m_racing
          SetText(page, rows3[i], racer->m_name);
          rows3[i]->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          rows2[i]->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
          rows1[i]->m_bits.m_flags |= Cobjet::FLAG_SHOWN;
        }
      }
    }
  }
  if (m_captionFill == -1) {
    m_captionFill = 0;
  }
}

void GameMenuKeys::Init() {
  GameMenuKey *key = m_keys;
  int i;

  for (i = sizeof(m_keys) / sizeof(*m_keys); i != 0; i--) {
    key->m_bits.m_e = 0;
    key->m_bits.m_key = 0;
    key->m_page = 0;
    key->m_length = -1;
    key->m_bits.m_d = 0;
    key->m_sound = -1;
    key->m_bits.m_a = 0;
    key->m_bits.m_c = 0;
    key++;
  }
  m_loopTo = -1;
  m_loopAfter = -1;
  m_count = 0;
  m_current = -1;
  m_found = -1;
}

/* An entry added; returns its index. */
int GameMenuKeys::Add(int number, ScenePage *page, int soundsOff, int length,
                      int sound, int untilMusic, int music, int bitsB) {
  if (m_count < 5) { // one fewer than m_keys' six
    GameMenuKey *key = &m_keys[m_count];

    // The plain fields' stores between the bitfields' keep the flags word
    // stored three times, as the original (GCC drops a word's store when the
    // next one follows).
    key->m_page = page;
    key->m_bits.m_e = 1;
    key->m_bits.m_key = number;
    key->m_bits.m_f = soundsOff;
    key->m_length = length;
    key->m_bits.m_d = length != -1;
    key->m_sound = sound;
    key->m_bits.m_b = bitsB;
    key->m_bits.m_a = music;
    key->m_bits.m_c = untilMusic;
    m_count++;
  }
  return m_count - 1;
}

/* The first entry from i on that's on (m_e) and set (m_page). */
int GameMenuKeys::FindFrom(int i) { // i: the first key looked at
  int found = 0;

  if (m_count > 0 && i >= 0 && i < m_count) {
    while (!m_keys[i].m_bits.m_e || !m_keys[i].m_page) {
      if (++i >= m_count) {
        goto done;
      }
    }
    m_found = i;
    found = 1;
  }
done:
  return found;
}

int GameMenuKeys::FindNext() {
  int found = 0;

  if (m_loopTo != -1 && m_loopAfter != -1 && m_current >= m_loopAfter) {
    found = FindFrom(m_loopTo);
  } else if (m_current < m_count - 1) {
    found = FindFrom(m_current + 1);
  }
  return found;
}

int GameMenuKeys::FindCurrent() {
  ScenePage *page = m_owner->m_scene->m_page;
  int i = -1;

  if (page) {
    GameMenuKey *key;

    i = 5;
    key = &m_keys[4];
    if (m_keys[5].m_page != page) {
    next:
      if (--i >= 0) {
        if (key->m_page != page) {
          key--;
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
  GameMenuKey *entry;
  int i;

  for (i = 0, entry = m_keys; i < (int)(sizeof(m_keys) / sizeof(*m_keys));
       i++) {
    int number = entry->m_bits.m_key;

    entry++;
    if (number == key) {
      goto found;
    }
  }
  return 0;
found:
  return entry - 1;
}

// 0 in CModule, never called
int CModuleGameMenu::IsGameMenu() { return 1; }

// An empty string after the others, which nothing reads
char gGameMenuEmptyText[] = "";

/* GCC writes CModuleGameMenu's vtable here, at the end of the file's data
   (the original's file ends here: CModuleKeep's file follows, modulekeep.cpp).
 */
