#include "common.h"
#include <libgpu.h>
#include <stdio.h>
#include <stdlib.h>

/* CModuleMenu's file (docs/source_files.md), from its constructor (the old
 * chunk_26's tail) to GCC's destructors of the class table's CobjetEnvMap and
 * CobjetVFonts (docs/matching/issue-28-langimg-chunk27.md). Its data is
 * 0x800C56B0-0x800C5E0C, which ends with the vtables: CModuleMenu's, then
 * those two classes'. */

#include "input.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/envmap.h"
#include "langimg/font.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/memcard.h"
#include "langimg/menupages.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/picture.h"
#include "langimg/rumble.h"
#include "langimg/scene.h"
#include "langimg/screen.h"
#include "langimg/sdf.h"
#include "langimg/sfx.h"
#include "langimg/strutil.h"
#include "langimg/units.h"
#include "langimg/vrm.h"

// This file's data, declared before its definitions below
// gDemoTracks unsized (its address split, as the original's), gDemoTimes sized
// (small data to cc1: its address one la)
extern int gDemoTracks[], gDemoTimes[MENU_DEMO_COUNT];
extern void *gMenuStopBuffer; // only freed at the stop: nothing sets it

/* The start of the file's .data (0x800C56B0): chunk_27's tables, before this
 * chunk's strings (26/27 interleave: one file) */
int gCardIconClut[7] = {0x36957BBC, 0x49265E2F, 0x0FBC2483, 0x73384D47,
                        0x55CB6271, 0x2D070A9C, 0x7FFF25D5};
// clang-format off
int gCardIconFrame[72] = {
    0x6987DDDD, 0xDDDD7896, 0x333380DD, 0xDD086333, 0x3333320D, 0xD0233323,
    0x3551518D, 0xD81555D8, 0x45454537, 0x73533453, 0x45454538, 0x84151453,
    0x45454539, 0x99533453, 0x44444436, 0x644B3443, 0x33333336, 0x63333333,
    0x4A4A4A39, 0x94AAAAA3, 0x4A4A4A38, 0x8444A443, 0x4A4A4A37, 0x7664A336,
    0x4CAAAC8D, 0xD834A336, 0x44444B0D, 0xD0234333, 0x666680DD, 0xDD086333,
    0x6987DDDD, 0xDDDD7896, 0x341F7C0D, 0x001F0000, 0x701F7C18, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x22204513, 0x31540222,
    0x22045131, 0x13154022, 0x20451315, 0x51315402, 0x04513154, 0x45131540,
    0x45131540, 0x04513154, 0x51315402, 0x20451315, 0x13154022, 0x22045131,
    0x31540222, 0x22204513, 0x31540222, 0x22204513, 0x13154022, 0x22045131,
    0x51315402, 0x20451315, 0x45131540, 0x04513154, 0x04513154, 0x45131540,
    0x20451315, 0x51315402, 0x22045131, 0x13154022, 0x22204513, 0x31540222,
};
// clang-format on
// The three demos' tracks and lengths (ms), by gGameState.m_demoIndex
int gDemoTracks[MENU_DEMO_COUNT] = {6, 0, 5};
int gDemoTimes[MENU_DEMO_COUNT] = {SECONDS(60), SECONDS(60), SECONDS(60)};

// chunk_26's tail's declarations (CModuleMenu's constructor and first methods)
extern u8 gMenuPadHandlers[];
extern s8 gMenuSkipRaceResult;

CModuleMenu::CModuleMenu() {
  m_life = MODULE_LIFE_FOREVER;
  m_display = MODULE_NO_DISPLAY;
  m_kind = KIND_MENU;
  m_padHandlers = gMenuPadHandlers;
  m_scene = 0;
  m_camera = 0;
  m_motors = 0;
  m_unreadRoot = 0;
  m_fresh = 1;
  m_endCine = 0;
  m_endCineCheat = 0;
  m_flags |= FLAG_FIRST_FRAME;
  SetName("CModuleMenu");
}

CModuleMenu::~CModuleMenu() {}

void CModuleMenu::Load(int what) {
  if (what & LOAD_VRM) {
    if (m_fresh) {
      Vrm::Load("data\\menu\\banks\\MMenuVrm.vrm");
    } else {
      Vrm::Load("data\\menu\\sc_banks\\MENDVRM.vrm");
    }
  }
  if (what & LOAD_SCENE) {
    int kerning;
    Scene *scene;

    CModuleMenu::SetupScene();
    ((Font *)Vrm::s_table[48])
        ->SetKerning((u16)Singleton<KernTables>::Get()->Find("CENTURGI"),
                     0x15E);
    kerning = (u16)Singleton<KernTables>::Get()->Find("CENTURYG");
    ((Font *)Vrm::s_table[47])->SetKerning(kerning, 1000);
    ((Font *)Vrm::s_table[49])->SetKerning(kerning, 1000);
    gFontTable = new KeyTable;
    gFontTable->Alloc(4);
    gFontTable->Add((Font *)Vrm::s_table[48], 0);
    gFontTable->Add((Font *)Vrm::s_table[47], 0);
    gFontTable->Add((Font *)Vrm::s_table[49], 0);
    gFontTable->Add((Font *)Vrm::s_table[50], 0);
    m_scene->m_colourCount = 6;
    scene = m_scene;
    scene->m_colours = new int[scene->m_colourCount];
    m_scene->m_colours[0] = (int)Vrm::s_table[51];
    m_scene->m_colours[1] = (int)Vrm::s_table[52];
    m_scene->m_colours[2] = (int)Vrm::s_table[53];
    m_scene->m_colours[3] = (int)Vrm::s_table[54];
    m_scene->m_colours[4] = (int)Vrm::s_table[55];
    m_scene->m_colours[5] = (int)Vrm::s_table[56];
    m_scene->m_light = 0x84;
    m_scene->SetupEnd();
  }
}

/* The stage given the race's settings. */
void CModuleMenu::SetupScene() {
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
  m_scene->m_font = Vrm::s_table[49];
  m_scene->m_secondFont = (int)Vrm::s_table[50];
  m_scene->m_language = &gGameState.m_settings.m_language;
  m_scene->m_okX = 50;
  m_scene->m_backX = 240;
  m_scene->m_nextX = 400;
  m_scene->m_buttonY = 230;
}

void CModuleMenu::CheckRaceReturn() {
  if (gMenuSkipRaceResult ||
      (gGameState.m_menuFresh &&
       (gGameState.m_settings.m_gameMode[0] == GameState::MODE_CHAMPIONSHIP ||
        gGameState.m_settings.m_gameMode[0] == GameState::MODE_QUICK_ARCADE) &&
       !gGameState.m_twoPlayers &&
       gGameState.m_raceVarEndOfRaceStatus == Race::END_STATUS_ARRIVED &&
       (!(gGameState.m_raceVarBonus == GameState::BONUS_NONE ||
          gGameState.m_raceVarBonus == GameState::BONUS_SPARE ||
          gGameState.m_raceVarBonus == GameState::BONUS_SPARE2) ||
        (gGameState.m_raceFlags &
         (GameState::RACE_FLAG_PODIUM | GameState::RACE_FLAG_SERIES_DONE |
          GameState::RACE_FLAG_LAST_STAGE))))) {
    m_fresh = 0;
  } else {
    m_fresh = 1;
  }
  gGameState.m_menuFresh = 0;
}

// Tables of names, copied to the stack (this file's own data)
struct PageNames {
  char *m_names[11];
};
struct Names3 {
  char *m_names[3];
};
/* After the menu's strings (0x800C5868): chunk_27's word (read with $gp
 * there); ShowRaceResult's literals and tables follow it (the file is built
 * without -fwritable-strings: "erreur", twice in the first table, is one) */
void *gMenuStopBuffer = 0;

/* Back from a race: the race's display set from the settings, then the page for
 * the mode played opened (the podium's, a championship stage's, the quick
 * race's). */
void CModuleMenu::ShowRaceResult() {
  if (!gMenuSkipRaceResult) {
    MenuVars *vars = &((MenuVarBuf *)m_scene->m_varBuf)->m_menu;
    // by bonus, by podium place, by championship
    PageNames bonusPages = {{"erreur", "sc.500", "sc.drag", "erreur", "sc.250",
                             "sc.freestyle", "sc.traffic", "sc.trial",
                             "sc.drag2", "sc.traffic2", "sc.trial2"}};
    Names3 podiumPages = {{"sc.Gold", "sc.Silver", "sc.Bronze"}};
    Names3 quickPages = {
        {"sc.quick", "sc.quick2", "sc.quick3"}}; // copied, never read
    Names3 champPages = {{"sc.course", "sc.cross", "sc.worldtour"}};

    if (!m_fresh) {
      int champ; // the championship won, or -1

      vars->m_vitesseCouple[1] = 0;
      champ = -1;
      if (gGameState.m_raceVarChampFinished &&
          gGameState.m_raceVarPointsRanking < CHAMP_PODIUM_PLACES) {
        champ = gGameState.m_settings.m_curChamp;
      }
      vars->m_oldSelectTrack = gGameState.m_raceVarBonusTrack;
      vars->m_goMotos2Mode = gGameState.m_raceVarBonus;
      vars->m_nMotos = gGameState.m_raceVarPointsRanking;
      vars->m_nMotosType = champ;
      // a bonus race to play (the bikes' bonuses aren't)
      if (gGameState.m_raceVarBonus != GameState::BONUS_NONE &&
          gGameState.m_raceVarBonus != GameState::BONUS_500 &&
          gGameState.m_raceVarBonus != GameState::BONUS_250) {
        vars->m_yesNo = 1;
      } else {
        vars->m_yesNo = 0;
      }
      if (champ == Championship::CHAMP_WORLD_TOUR &&
          gGameState.m_raceVarChampFinished &&
          gGameState.m_raceVarPointsRanking < CHAMP_PODIUM_PLACES) {
        m_endCine = 1;
      }
      // the CD's tracks (Music::Play's): 16 the results' tune
      // RACE_FLAG_SERIES_DONE (shifted out, as the original)
      if (((u32)gGameState.m_raceFlags >> 2) & 1) {
        Music::Play(16, 0);
        m_scene->OpenPage("sc.quick", 0);
        m_endCine = 1;
      } else if (gGameState.m_raceVarSeasonFinished &&
                 gGameState.m_raceVarPointsRanking < CHAMP_PODIUM_PLACES &&
                 gGameState.m_raceVarPointsRanking >= 0) {
        Music::Play(16, 0);
        m_scene->OpenPage(
            podiumPages.m_names[gGameState.m_raceVarPointsRanking], 0);
      } else if (gGameState.m_raceVarChampFinished &&
                 gGameState.m_raceVarPointsRanking < CHAMP_PODIUM_PLACES) {
        Music::Play(16, 0);
        m_scene->OpenPage(champPages.m_names[champ], 0);
      } else if (gGameState.m_raceVarBonus != GameState::BONUS_NONE) {
        m_scene->OpenPage(bonusPages.m_names[gGameState.m_raceVarBonus], 0);
      }
    }
  }
}

// The SDF file's name for the language: a sprintf in each arm, which
// cross-jumping merges from the format's address on (the name's address set
// first in each arm, as the original's; through an inline returning the number,
// the name's address is set after the fallback's load)
#define LANGUAGE_SPRINTF(name, fmt)                                            \
  {                                                                            \
    BootInfo *boot = Singleton<BootInfo>::Get();                               \
                                                                               \
    if (boot && boot->m_magic == BOOT_INFO_MAGIC) {                            \
      sprintf(name, fmt, boot->m_language);                                    \
    } else {                                                                   \
      sprintf(name, fmt, gDefaultLanguage[0]);                                 \
    }                                                                          \
  }

/* The menus set up: the classes' vtables given to the menus' module, the
 * module loaded, the sounds' tables, the stage's tables. */
// LANGUAGE_SPRINTF's pointer and the track loop's counter pinned to the
// original's registers, the track loop's offset stepped by hand, the SDF's name
// and load written in each arm. The class table is an initializer: GCC builds
// it in a temporary and copies it in, and the initializer's clobber of the
// temporary is what puts envMap's store to its stack slot before the vtable's
// (issue-28's D105). The chunk is built with -fwritable-strings (langimg's
// literals are .data, none merged), so its literals are its own .data, at
// 0x800C5994 in config/langimg.yaml.
int CModuleMenu::Start(int *args) {
  int restarted;
  // an object of each class the script names, for its vtable
  CanimBase *canimVertex, *canimMove, *canimMoveCamera, *canimSide;
  Cobjet *cobjet, *cameraMotion, *lightMotion, *interface, *vfonts, *envMap;

  gDisplay = gDisplayTable.GetDisplay(*args);
  CModuleKeep::Start(args);
  CheckRaceReturn();
  restarted = gGameState.m_settings.m_restartMenu != GameSettings::RESTART_NONE;
  if (m_fresh) {
    m_cardIcon.m_frames = 1; // a still icon
    m_cardIcon.m_clut = (CardClut *)gCardIconClut;
    m_cardIcon.m_frame[0] = (CardFrame *)gCardIconFrame;
    m_cardIcon.m_frame[1] = (CardFrame *)gCardIconFrame;
    m_cardIcon.m_frame[2] = (CardFrame *)gCardIconFrame;
    Card::Setup(&m_cardIcon, "BESCES-03037O", "Moto Racer World Tour");
  }
  canimVertex = new CanimVertex;
  canimMove = new CanimMove;
  canimMoveCamera = new CanimMoveCamera;
  canimSide = new CanimSide;
  cobjet = new Cobjet;
  cameraMotion = new CobjetCameraMotion;
  lightMotion = new CobjetLightMotion;
  interface = new CobjetInterface;
  vfonts = new CobjetVFonts;
  envMap = new CobjetEnvMap;
  SdfClass classes[10] = {{"CanimVertex", (int)VtableOf(canimVertex)},
                          {"CanimMove", (int)VtableOf(canimMove)},
                          {"CanimMoveCamera", (int)VtableOf(canimMoveCamera)},
                          {"CanimSide", (int)VtableOf(canimSide)},
                          {"Cobjet", (int)VtableOf(cobjet)},
                          {"CobjetCameraMotion", (int)VtableOf(cameraMotion)},
                          {"CobjetLightMotion", (int)VtableOf(lightMotion)},
                          {"CobjetInterface", (int)VtableOf(interface)},
                          {"CobjetVFonts", (int)VtableOf(vfonts)},
                          {"CobjetEnvMap", (int)VtableOf(envMap)}};
  delete canimVertex;
  delete canimMove;
  delete canimMoveCamera;
  delete canimSide;
  delete cobjet;
  delete cameraMotion;
  delete interface;
  delete vfonts;
  delete lightMotion;
  delete envMap;
  Load(LOAD_VRM);
  Sfx::LoadMenu();
  m_camera = new Camera;
  void *roots[15] = {&m_scene,
                     &m_models,
                     &m_anims,
                     &m_levelRoot3,
                     &m_levelRoot4,
                     &m_unreadRoot,
                     &m_motors,
                     &gMotosPage,
                     &gMotos2Page,
                     &gLoadPage,
                     &gSavePage,
                     &ConfigPage::s_instance,
                     &StandPage::s_instance,
                     &m_texts,
                     &Vrm::s_tableHashes};
  {
    char name[0x20];

    // The load in each arm too: through one after the if, jump threading sends
    // the first arm's jumps past it, and cross-jumping merges only the last
    // call Each format a static array: one copy for both sprintfs (writable
    // literals aren't merged)
    if (m_fresh) {
      LANGUAGE_SPRINTF(name, "data\\final\\Menu_%d.Sdf");
      m_script =
          (void *)Sdf::Load(name, roots, sizeof(roots) / sizeof(*roots),
                            classes, sizeof(classes) / sizeof(*classes), 0, 0);
    } else {
      LANGUAGE_SPRINTF(name, "data\\final\\EndM_%d.Sdf");
      m_script =
          (void *)Sdf::Load(name, roots, sizeof(roots) / sizeof(*roots),
                            classes, sizeof(classes) / sizeof(*classes), 0, 0);
    }
  }
  gTexts = *(Texts **)m_texts;
  Vrm::FillTable();
  int fresh = m_fresh;
  if (fresh) {
    // The world map's pictures and masks by track (-1: none)
    // clang-format off
    static int pics[WORLD_PICTURE_COUNT] = {
        104, 106, 102, 99, 100, 101, 95, 111, 105, 103, 96, 97, 97, 107, 109, 98, 107, 110,
    };
    static int pics2[WORLD_PICTURE_COUNT] = {
        105, 106, 95, 96, 103, 111, 104, 99, 100, 101, 102, 109, 110, 107, 107, 108, 97, 98,
    };
    static int masks[WORLD_PICTURE_COUNT] = {
        122, 124, 120, 117, 118, 119, 113, 129, 123, 121, 114, -1, -1, -1, -1, -1, -1, -1,
    };
    static int masks2[WORLD_PICTURE_COUNT] = {
        123, 124, 113, 114, 121, 129, 122, 117, 118, 119, 120, -1, -1, -1, -1, -1, -1, -1,
    };
    // clang-format on
    u32 i;
    WorldPage *world = new WorldPage;

    world->m_shown = -1;
    WorldPage::s_instance = world;
    for (i = 0; i < WORLD_PICTURE_COUNT; i++) {
      Singleton<WorldPage>::Get()->m_pics[i] =
          (BsPicture *)Vrm::s_table[pics[i]];
      Singleton<WorldPage>::Get()->m_pics2[i] =
          (BsPicture *)Vrm::s_table[pics2[i]];
      if (masks[i] == -1) {
        Singleton<WorldPage>::Get()->m_masks[i] = 0;
      } else {
        Singleton<WorldPage>::Get()->m_masks[i] =
            (PictureMask *)Vrm::s_table[masks[i]];
      }
      if (masks2[i] == -1) {
        Singleton<WorldPage>::Get()->m_masks2[i] = 0;
      } else {
        Singleton<WorldPage>::Get()->m_masks2[i] =
            (PictureMask *)Vrm::s_table[masks2[i]];
      }
    }
    {
      // Each place in VRAM: its texture page's (bits 0-3 the x in 64-pixel
      // steps, bit 4 the y in 256-line steps) plus its corner in the page
      VrmTexture *texture = (VrmTexture *)Vrm::s_table[0x82];

      Singleton<WorldPage>::Get()->m_x =
          ((texture->m_tpage << 6) & 0x3FF) + texture->m_u0;
      Singleton<WorldPage>::Get()->m_y =
          ((texture->m_tpage << 4) & 0x100) + texture->m_v0;
      texture = (VrmTexture *)Vrm::s_table[0x83];
      Singleton<WorldPage>::Get()->m_x2 =
          ((texture->m_tpage << 6) & 0x3FF) + texture->m_u0;
      Singleton<WorldPage>::Get()->m_y2 =
          ((texture->m_tpage << 4) & 0x100) + texture->m_v0;
      Singleton<WorldPage>::Get()->m_work.Alloc(WORLD_WORK_SIZE);
    }
    Singleton<ConfigPage>::Get()->SetImages();
    gMenuData[0].m_value = gMotosPage;
    gMenuData[1].m_value = gMotos2Page;
    gMenuData[2].m_value = Singleton<WorldPage>::Get();
    gMenuData[3].m_value = gLoadPage;
    gMenuData[4].m_value = gSavePage;
    gMenuData[5].m_value = Singleton<ConfigPage>::Get();
    gMenuData[6].m_value = Singleton<StandPage>::Get();
    gMenuData[7].m_value = Singleton<StandPage>::Get();
    gMenuData[8].m_value = Singleton<StandPage>::Get();
    gMenuData[9].m_value = gLoadPage;
    gMenuData[10].m_value = Singleton<WorldPage>::Get();
    gMenuData[11].m_value = Singleton<WorldPage>::Get();
    gMenuData[12].m_value = Singleton<WorldPage>::Get();
    gMenuData[13].m_value = Singleton<WorldPage>::Get();
    gMenuData[14].m_value = Singleton<WorldPage>::Get();
  }
  BindingsInit();
  m_scene->Init((SceneKeys *)m_padHandlers, gMenuBindings,
                &gGameState.m_settings.m_language, sizeof(GameSettings), 1);
  MenuVars *vars = &((MenuVarBuf *)m_scene->m_varBuf)->m_menu;
  TrackClassTable motosByClass = {{1, 1, 0}};
  {
    int trackClass;

    trackClass =
        Singleton<TrackList>::Get()->m_tracks[gGameState.m_track].m_class - 1;
    vars->m_nMotos = -1;
    if ((u32)trackClass <
        sizeof(motosByClass.m_byClass) / sizeof(*motosByClass.m_byClass)) {
      vars->m_nMotos = motosByClass.m_byClass[trackClass];
    }
  }
  m_scene->BindScript();
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  gLevelRoot3 = m_levelRoot3;
  gLevelRoot4 = m_levelRoot4;
  Load(LOAD_SCENE);
  gTexts = *(Texts **)m_texts;
  ShowRaceResult();
  m_scene->m_sounds = new int[SCENE_SOUND_COUNT];
  m_scene->m_sounds[1] = Sfx::SOUND_CANCEL;
  m_scene->m_sounds[2] = Sfx::SOUND_BACK;
  m_scene->m_sounds[3] = Sfx::SOUND_CLACK;
  m_scene->m_sounds[4] = Sfx::SOUND_CONTINUE;
  m_scene->m_sounds[5] = Sfx::SOUND_DEPLETT;
  m_scene->m_sounds[6] = Sfx::SOUND_FOCUS;
  m_scene->m_sounds[7] = Sfx::SOUND_GLASSBRK;
  m_scene->m_sounds[8] = Sfx::SOUND_SELECT;
  m_scene->m_sounds[9] = Sfx::SOUND_TITLE;
  m_scene->m_sounds[10] = Sfx::SOUND_VENT1;
  m_scene->m_sounds[11] = Sfx::SOUND_SELECT2;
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
  m_scene->m_eventSounds[1] = Sfx::SOUND_DEPLETT;
  m_scene->m_eventSounds[2] = Sfx::SOUND_CONTINUE;
  m_scene->m_eventSounds[3] = Sfx::SOUND_CANCEL;
  m_scene->m_eventSounds[4] = SCENE_SOUND_NONE;
  m_scene->m_eventSounds[5] = SCENE_SOUND_NONE;
  m_scene->m_eventSounds[6] = SCENE_SOUND_NONE;
  m_scene->m_eventSounds[7] = SCENE_SOUND_NONE;
  m_scene->m_eventSounds[8] = SCENE_SOUND_NONE;
  gGameState.m_settings.m_sound.Apply();
  Card::s_slots = new CardSlot;
  Input::SetPortCount(2); // the two pads
  if (restarted) {
    if (gGameState.m_settings.m_restartMenu == GameSettings::RESTART_DEMO) {
      goto end;
    }
    m_scene->Begin(&gGameState.m_settings.m_language, sizeof(GameSettings),
                   m_fresh);
    if (m_fresh) {
      Music::Play(11, 1); // the menus' tune
    }
    goto done;
  } else {
    TrackClassTable bankByClass = {{2, 1, 0}};
    int *banks;
    int i, j;
    // The track loop's counter in $a1 and the entries' offset in $a2, as the
    // original's (pinned; the offset stepped by hand, added in the original's
    // operand order)
    register int track asm("$5");

    for (i = 0;
         i < (int)(sizeof(gGameState.m_setups) / sizeof(*gGameState.m_setups));
         i++) {
      gGameState.m_setups[i] = ((Motor *)m_motors)[i].m_config.m_setups[0];
    }
    for (j = 0, banks = (int *)&bankByClass; j < GAME_SETUPS_PER_BANK; j++) {
      MotorSetup *setup;
      int offset;

      track = 0;
      setup = &gGameState.m_trackSetups[0][j];
      offset = 0;
      for (; track < (int)(sizeof(gGameState.m_trackSetups) /
                           sizeof(*gGameState.m_trackSetups));
           track++) {
        int trackClass =
            ((TrackInfo *)(offset + (u32)Singleton<TrackList>::Get()->m_tracks))
                ->m_class -
            1;

        offset += sizeof(TrackInfo);

        *setup =
            ((Motor *)m_motors)[*(int *)((char *)banks + (trackClass << 2)) *
                                    GAME_SETUPS_PER_BANK +
                                j]
                .m_config.m_setups[0];
        setup += GAME_SETUPS_PER_BANK;
      }
    }
    *(GameRecords *)gGameState.m_records = *gDefaultRecords;
  }
end:
  if (m_fresh) {
    Music::Play(0x13, 0); // (which tune it is isn't known)
  }
done:
  return 1;
}

int CModuleMenu::DisplayOn() {
  Display *display = gDisplayTable.GetDisplay(m_display);
  int attached = Attach(1);

  if (attached) {
    ((Screen *)display->SelectScreen(m_scene->m_screen))->m_camera =
        (Camera *)m_camera;
  }
  return attached;
}

int CModuleMenu::DisplayOff() {
  int detached = Detach();
  int result = 0;

  if (detached) {
    result = CModule::DisplayOff() != 0;
  }
  return result;
}

/* The race over: what it made freed, the settings kept. */
void CModuleMenu::Destroy() {
  WorldPage *world;
  Scene *scene;

  Music::Stop(0);
  Sfx::UnloadMenu();
  if ((world = Singleton<WorldPage>::Get())) {
    world->m_work.Free();
    delete world;
    WorldPage::s_instance = 0;
  }
  InputEvents::ReleaseAll(m_padHandlers, this);
  if (gMenuStopBuffer) {
    delete[] gMenuStopBuffer;
    gMenuStopBuffer = 0;
  }
  if (Card::s_slots) {
    delete Card::s_slots;
    Card::s_slots = 0;
  }
  if (m_camera) {
    delete m_camera;
    m_camera = 0;
  }
  if (gFontTable) {
    delete gFontTable;
    gFontTable = 0;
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
  if (m_script) {
    free(m_script);
    m_script = 0;
  }
  m_models = 0;
  m_anims = 0;
  m_levelRoot3 = 0;
  m_levelRoot4 = 0;
  m_scene = 0;
  gGameState.m_showRecords = 1;
  if (m_fresh) {
    gGameState.m_menuFresh = 1;
  }
  if (!m_endCine) {
    Track::DrawRecords(m_fresh == 0);
  }
  BindingsFree();
  gDisplay->FreePackets();
  Vrm::Free();
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  gLevelRoot3 = m_levelRoot3;
  gLevelRoot4 = m_levelRoot4;
  if (m_endCine) {
    printf("Go End Cine\n");
    Dxr::Run("data\\cineendr.dxr");
    Track::DrawRecords(1);
    m_endCine = 0;
  }
}

int CModuleMenu::Draw() {
  CModuleKeep::Draw();
  m_scene->Draw(m_display);
  return 1;
}

// The menu's step by the scene's state: the keys set up once a page has
// opened, the next demo started when the menus time out (from two tables by
// gGameState.m_demoIndex, clamped to the demos), and the menus left to the
// race, or to the end's menus, as m_fresh and m_endCineCheat say.
int CModuleMenu::Frame() {
  int state;

  CModuleKeep::Frame();
  m_scene->Frame();
  {
    Scene *scene = m_scene;

    scene->m_inputEvents = m_padEvents;
    state = scene->m_state;
  }
  switch (state) {
  case Scene::STATE_OPEN_DONE:
    InputEvents::ReleaseAll(m_padHandlers, this);
    m_scene->KeysInit();
    m_scene->m_state = Scene::STATE_OPENED;
    break;
  case Scene::STATE_TIMED_OUT: {
    Quit();
    gGameState.m_settings.m_restartMenu = GameSettings::RESTART_DEMO;
    {
      int index = gGameState.m_demoIndex;
      int demo;

      if (index >= 0) {
        demo = MENU_DEMO_COUNT - 1;
        if (index < MENU_DEMO_COUNT) {
          demo = index;
        }
      } else {
        demo = 0;
      }
      gGameState.m_demoIndex = demo;
      {
        int offset;

        // A workaround (docs/decomp.md, "Loop-note workarounds"): two nested do
        // { } while (0)s weigh the scaled index's set by two loop levels: with
        // 7 references it outranks gDemoTimes's la in local alloc and keeps
        // $v1, while the shift written first stays above gDemoTracks's
        // lui/addiu in both schedulers.
        do {
          do {
            offset = demo << 2;
          } while (0);
        } while (0);
        int track = *(int *)(offset + (char *)gDemoTracks);
        int time = *(int *)(offset + (char *)gDemoTimes);

        gGameState.m_demoTime = time;
        Race::StartDemo(track);
      }
    }
    if (++gGameState.m_demoIndex >= MENU_DEMO_COUNT) {
      gGameState.m_demoIndex = 0;
    }
    break;
  }
  case Scene::STATE_LEFT:
    if (m_fresh) {
      if (m_endCineCheat) {
        if (m_scene->m_layer.m_fadeH[1] >= m_scene->m_layer.m_fadeTime) {
          gDisplay->Clear((RECT *)0);
          Quit();
          m_endCine = 1;
          m_endCineCheat = 0;
          gMr3ModuleRunner.Post(2, MODULE_MSG_NO_DELAY, ModuleMsg::WHAT_CREATE,
                                CModule::KIND_MENU, 2, &gMr3RaceArgs,
                                CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE |
                                    CModule::FLAG_INPUT);
          // STATE_LEFT's value: RESTART_RETIRED's
          gGameState.m_settings.m_restartMenu = state;
        }
      } else {
        Quit();
        // RESTART_CHANGE_TRACK or RESTART_NEXT_RACE
        if ((u32)(gGameState.m_settings.m_restartMenu -
                  GameSettings::RESTART_CHANGE_TRACK) < 2) {
          if (gGameState.m_settings.m_restartMenu ==
              GameSettings::RESTART_CHANGE_TRACK) {
            gGameState.m_p1Bike = gGameState.m_settings.m_bike[0];
            gGameState.m_p2Bike = gGameState.m_settings.m_bike[1];
          }
          Race::Start();
        } else {
          Race::StartFromMenu();
        }
      }
    } else if (((MenuVarBuf *)m_scene->m_varBuf)->m_menu.m_yesNo) {
      Quit();
      gGameState.m_bonus = gGameState.m_settings.m_flagIndex;
      Race::Start();
    } else {
      Quit();
      gMr3ModuleRunner.Post(2, MODULE_MSG_NO_DELAY, ModuleMsg::WHAT_CREATE,
                            CModule::KIND_MENU, 2, &gMr3RaceArgs,
                            CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE |
                                CModule::FLAG_INPUT);
    }
    break;
  }
  if (m_display != MODULE_NO_DISPLAY) {
    gDisplayTable.Get(m_display)->m_used |= DISPLAY_USED_BY_MODULE;
  }
  return 1;
}

void CModuleMenu::Quit() {
  gMr3ModuleRunner.Post(0, MODULE_MSG_NO_DELAY, ModuleMsg::WHAT_DELETE, this);
  if (m_scene) {
    m_scene->Free(1, 1);
  }
}

int CModuleMenu::Attach(int newLayout) {
  int attached = 0;
  Display *display = gDisplayTable.GetDisplay(m_display);

  if (display) {
    attached = CModuleKeep::SetLayout(1, ScreenList::LAYOUT_TILED);
    if (attached) {
      m_models->SetZScales(0x3C, 0x3C);
      if (display->m_kind == DISPLAY_BASE_KIND_PLAYSTATION) {
        int largest;
        int spare;

        display->m_clearBg = 1;
        *(int *)display->m_bg = 0; // the colour and m_16F
        display->m_x = ((GameSettings *)m_scene->m_shared)->m_screenX;
        display->m_y = ((GameSettings *)m_scene->m_shared)->m_screenY;
        display->ApplySettings();
        display->m_hook = Scene::Disp;
        display->m_hookArg = m_scene;
        display->m_vsyncWait = 0;
        attached = 1;
        largest = HeapLargestFree();
        spare = largest - MENU_HEAP_KEPT;
        printf("available mem : %d\n", largest);
        display->AllocPackets((spare / 2) & ~3); // half of it, in words
      }
    }
  }
  if (!attached) {
    Detach();
  }
  return attached;
}

int CModuleMenu::Detach() {
  Display *display = gDisplayTable.GetDisplay(m_display);

  if (display->m_kind == DISPLAY_BASE_KIND_PLAYSTATION) {
    display->m_hook = 0;
    display->m_vsyncWait = 1;
    display->m_clearBg = 0;
    display->ApplySettings();
  }
  return CModuleKeep::Detach();
}

/* The rest of the file's .data (0x800C5A80): Start's literals, statics and
 * constants and the other functions' literals, in order of first use; then
 * what GCC writes at the end of the file:
 * CModuleMenu's vtable, two small ones, and chunk_26's zero table
 * (CModuleMenu::CModuleMenu's m_60), with chunk_35's gForcePlayerCrash a second
 * name in its last bytes. 26/27 are one file: chunk_26's data is before
 * (0x800C56B0) and in this run. */

/* GCC writes the file's vtables here, at the end of its data: CModuleMenu's,
   then CobjetEnvMap's and CobjetVFonts' (envmap.h and cobjettext.h are
   included before mr3.h: GCC writes them last class first). */
