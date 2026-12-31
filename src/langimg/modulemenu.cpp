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
#include "langimg/vrm.h"

// This file's data, declared before its definitions below
// gDemoTracks unsized (its address split, as the original's), gDemoTimes sized
// (small data to cc1: its address one la)
extern int gDemoTracks[], gDemoTimes[3];
extern void *gMenuStopBuffer; // only freed at the stop: nothing sets it
// The pages' data the SDF file's roots are loaded to (chunk_70b's)
extern void *gMotosPage, *gMotos2Page, *gLoadPage, *gSavePage;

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
// The three demos' tracks and lengths (ms), by gGameDemoIndex
int gDemoTracks[3] = {6, 0, 5};
int gDemoTimes[3] = {60000, 60000, 60000};

// chunk_26's tail's declarations (CModuleMenu's constructor and first methods)
extern u8 gMenuPadHandlers[];
extern s8 gMenuSkipRaceResult;

CModuleMenu::CModuleMenu() {
  m_life = -1;
  m_display = -1;
  m_kind = KIND_MENU;
  m_padHandlers = gMenuPadHandlers;
  m_scene = 0;
  m_camera = 0;
  m_motors = 0;
  m_unreadRoot = 0;
  m_fresh = 1;
  m_endCine = 0;
  m_endCineCheat = 0;
  m_flags |= 0x80;
  SetName("CModuleMenu");
}

CModuleMenu::~CModuleMenu() {}

void CModuleMenu::Load(int f) {
  if (f & 1) {
    if (m_fresh) {
      Vrm::Load("data\\menu\\banks\\MMenuVrm.vrm");
    } else {
      Vrm::Load("data\\menu\\sc_banks\\MENDVRM.vrm");
    }
  }
  if (f & 2) {
    int v;
    Scene *st;

    CModuleMenu::SetupScene();
    ((Font *)Vrm::s_table[48])
        ->SetKerning((u16)KernTables::Get()->Find("CENTURGI"), 0x15E);
    v = (u16)KernTables::Get()->Find("CENTURYG");
    ((Font *)Vrm::s_table[47])->SetKerning(v, 1000);
    ((Font *)Vrm::s_table[49])->SetKerning(v, 1000);
    gFontTable = new KeyTable;
    gFontTable->Alloc(4);
    gFontTable->Add((Font *)Vrm::s_table[48], 0);
    gFontTable->Add((Font *)Vrm::s_table[47], 0);
    gFontTable->Add((Font *)Vrm::s_table[49], 0);
    gFontTable->Add((Font *)Vrm::s_table[50], 0);
    m_scene->m_colourCount = 6;
    st = m_scene;
    st->m_colours = (int *)__builtin_vec_new(st->m_colourCount * 4);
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
       !gGameState.m_twoPlayers && gGameState.m_raceVarEndOfRaceStatus == 1 &&
       (!(gGameState.m_raceVarBonus == -1 || gGameState.m_raceVarBonus == 0 ||
          gGameState.m_raceVarBonus == 3) ||
        (gGameState.m_raceFlags & 0xD)))) {
    m_fresh = 0;
  } else {
    m_fresh = 1;
  }
  gGameState.m_menuFresh = 0;
}

// Tables of names, copied to the stack (this file's own data)
struct PageNames {
  char *m[11];
};
struct Names3 {
  char *m[3];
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
    MenuVars *e = &((MenuVarBuf *)m_scene->m_varBuf)->m_menu;
    PageNames a = {{"erreur", "sc.500", "sc.drag", "erreur", "sc.250",
                    "sc.freestyle", "sc.traffic", "sc.trial", "sc.drag2",
                    "sc.traffic2", "sc.trial2"}};
    Names3 b = {{"sc.Gold", "sc.Silver", "sc.Bronze"}};
    Names3 c = {{"sc.quick", "sc.quick2", "sc.quick3"}}; // copied, never read
    Names3 d = {{"sc.course", "sc.cross", "sc.worldtour"}};

    if (!m_fresh) {
      int k;

      e->m_vitesseCouple[1] = 0;
      k = -1;
      if (gGameState.m_raceVarChampFinished &&
          gGameState.m_raceVarPointsRanking < 3) {
        k = gGameState.m_settings.m_curChamp;
      }
      e->m_oldSelectTrack = gGameState.m_raceVarBonusTrack;
      e->m_goMotos2Mode = gGameState.m_raceVarBonus;
      e->m_nMotos = gGameState.m_raceVarPointsRanking;
      e->m_nMotosType = k;
      if (gGameState.m_raceVarBonus != -1 && gGameState.m_raceVarBonus != 1 &&
          gGameState.m_raceVarBonus != 4) {
        e->m_yesNo = 1;
      } else {
        e->m_yesNo = 0;
      }
      if (k == 2 && gGameState.m_raceVarChampFinished &&
          gGameState.m_raceVarPointsRanking < 3) {
        m_endCine = 1;
      }
      if (((u32)gGameState.m_raceFlags >> 2) & 1) {
        Music::Play(16, 0);
        m_scene->OpenPage("sc.quick", 0);
        m_endCine = 1;
      } else if (gGameState.m_raceVarSeasonFinished &&
                 gGameState.m_raceVarPointsRanking < 3 &&
                 gGameState.m_raceVarPointsRanking >= 0) {
        Music::Play(16, 0);
        m_scene->OpenPage(b.m[gGameState.m_raceVarPointsRanking], 0);
      } else if (gGameState.m_raceVarChampFinished &&
                 gGameState.m_raceVarPointsRanking < 3) {
        Music::Play(16, 0);
        m_scene->OpenPage(d.m[k], 0);
      } else if (gGameState.m_raceVarBonus != -1) {
        m_scene->OpenPage(a.m[gGameState.m_raceVarBonus], 0);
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
    BootInfo *s = BootInfo::Get();                                             \
                                                                               \
    if (s && s->m_magic == 0x12345670) {                                       \
      sprintf(name, fmt, s->m_language);                                       \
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
// temporary is what puts c5's store to its stack slot before the vtable's
// (issue-28's D105). The chunk is built with -fwritable-strings (langimg's
// literals are .data, none merged), so its literals are its own .data, at
// 0x800C5994 in config/langimg.yaml.
int CModuleMenu::Start(int *a) {
  int dbg;
  CanimBase *an0, *an1, *an2, *an3;
  Cobjet *c0, *c1, *c2, *c3, *c4, *c5;

  gDisplay = gDisplayTable.GetDisplay(*a);
  CModuleKeep::Start(a);
  CheckRaceReturn();
  dbg = gGameState.m_settings.m_restartMenu != 0;
  if (m_fresh) {
    m_cardIcon.m_frames = 1;
    m_cardIcon.m_clut = (CardClut *)gCardIconClut;
    m_cardIcon.m_frame[0] = (CardFrame *)gCardIconFrame;
    m_cardIcon.m_frame[1] = (CardFrame *)gCardIconFrame;
    m_cardIcon.m_frame[2] = (CardFrame *)gCardIconFrame;
    Card::Setup(&m_cardIcon, "BESCES-03037O", "Moto Racer World Tour");
  }
  an0 = new CanimVertex;
  an1 = new CanimMove;
  an2 = new CanimMoveCamera;
  an3 = new CanimSide;
  c0 = new Cobjet;
  c1 = new CobjetCameraMotion;
  c2 = new CobjetLightMotion;
  c3 = new CobjetInterface;
  c4 = new CobjetVFonts;
  c5 = new CobjetEnvMap;
  SdfClass syms[10] = {{"CanimVertex", (int)VtableOf(an0)},
                       {"CanimMove", (int)VtableOf(an1)},
                       {"CanimMoveCamera", (int)VtableOf(an2)},
                       {"CanimSide", (int)VtableOf(an3)},
                       {"Cobjet", (int)VtableOf(c0)},
                       {"CobjetCameraMotion", (int)VtableOf(c1)},
                       {"CobjetLightMotion", (int)VtableOf(c2)},
                       {"CobjetInterface", (int)VtableOf(c3)},
                       {"CobjetVFonts", (int)VtableOf(c4)},
                       {"CobjetEnvMap", (int)VtableOf(c5)}};
  delete an0;
  delete an1;
  delete an2;
  delete an3;
  delete c0;
  delete c1;
  delete c3;
  delete c4;
  delete c2;
  delete c5;
  Load(1);
  Sfx::LoadMenu();
  m_camera = new Camera;
  void *out[15] = {&m_scene,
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
      m_script = (void *)Sdf::Load(name, out, 15, syms, 10, 0, 0);
    } else {
      LANGUAGE_SPRINTF(name, "data\\final\\EndM_%d.Sdf");
      m_script = (void *)Sdf::Load(name, out, 15, syms, 10, 0, 0);
    }
  }
  gTexts = *(Texts **)m_texts;
  Vrm::FillTable();
  int b4 = m_fresh;
  if (b4) {
    // The world map's pictures and masks by track (-1: none)
    // clang-format off
    static int pics[18] = {
        104, 106, 102, 99, 100, 101, 95, 111, 105, 103, 96, 97, 97, 107, 109, 98, 107, 110,
    };
    static int pics2[18] = {
        105, 106, 95, 96, 103, 111, 104, 99, 100, 101, 102, 109, 110, 107, 107, 108, 97, 98,
    };
    static int masks[18] = {
        122, 124, 120, 117, 118, 119, 113, 129, 123, 121, 114, -1, -1, -1, -1, -1, -1, -1,
    };
    static int masks2[18] = {
        123, 124, 113, 114, 121, 129, 122, 117, 118, 119, 120, -1, -1, -1, -1, -1, -1, -1,
    };
    // clang-format on
    u32 i;
    WorldPage *b = new WorldPage;

    b->m_shown = -1;
    WorldPage::s_instance = b;
    for (i = 0; i < 18; i++) {
      WorldPage::Get()->m_pics[i] = (BsPicture *)Vrm::s_table[pics[i]];
      WorldPage::Get()->m_pics2[i] = (BsPicture *)Vrm::s_table[pics2[i]];
      if (masks[i] == -1) {
        WorldPage::Get()->m_masks[i] = 0;
      } else {
        WorldPage::Get()->m_masks[i] = (PictureMask *)Vrm::s_table[masks[i]];
      }
      if (masks2[i] == -1) {
        WorldPage::Get()->m_masks2[i] = 0;
      } else {
        WorldPage::Get()->m_masks2[i] = (PictureMask *)Vrm::s_table[masks2[i]];
      }
    }
    {
      VrmTexture *t = (VrmTexture *)Vrm::s_table[0x82];

      WorldPage::Get()->m_x = ((t->m_tpage << 6) & 0x3FF) + t->m_u0;
      WorldPage::Get()->m_y = ((t->m_tpage << 4) & 0x100) + t->m_v0;
      t = (VrmTexture *)Vrm::s_table[0x83];
      WorldPage::Get()->m_x2 = ((t->m_tpage << 6) & 0x3FF) + t->m_u0;
      WorldPage::Get()->m_y2 = ((t->m_tpage << 4) & 0x100) + t->m_v0;
      WorldPage::Get()->m_work.Alloc(0x2400);
    }
    ConfigPage::Get()->SetImages();
    gMenuData[0].m_value = gMotosPage;
    gMenuData[1].m_value = gMotos2Page;
    gMenuData[2].m_value = WorldPage::Get();
    gMenuData[3].m_value = gLoadPage;
    gMenuData[4].m_value = gSavePage;
    gMenuData[5].m_value = ConfigPage::Get();
    gMenuData[6].m_value = StandPage::Get();
    gMenuData[7].m_value = StandPage::Get();
    gMenuData[8].m_value = StandPage::Get();
    gMenuData[9].m_value = gLoadPage;
    gMenuData[10].m_value = WorldPage::Get();
    gMenuData[11].m_value = WorldPage::Get();
    gMenuData[12].m_value = WorldPage::Get();
    gMenuData[13].m_value = WorldPage::Get();
    gMenuData[14].m_value = WorldPage::Get();
  }
  BindingsInit();
  m_scene->Init((SceneKeys *)m_padHandlers, gMenuBindings,
                &gGameState.m_settings.m_language, 0x154, 1);
  MenuVars *q = &((MenuVarBuf *)m_scene->m_varBuf)->m_menu;
  TrackClassTable t = {{1, 1, 0}};
  {
    int k;

    k = TrackList::Get()->m_tracks[gGameState.m_track].m_class - 1;
    q->m_nMotos = -1;
    if ((u32)k < 3) {
      q->m_nMotos = t.m_byClass[k];
    }
  }
  m_scene->BindScript();
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  gLevelRoot3 = m_levelRoot3;
  gLevelRoot4 = m_levelRoot4;
  Load(2);
  gTexts = *(Texts **)m_texts;
  ShowRaceResult();
  m_scene->m_sounds = new int[21];
  m_scene->m_sounds[1] = 1;
  m_scene->m_sounds[2] = 0;
  m_scene->m_sounds[3] = 2;
  m_scene->m_sounds[4] = 3;
  m_scene->m_sounds[5] = 4;
  m_scene->m_sounds[6] = 5;
  m_scene->m_sounds[7] = 6;
  m_scene->m_sounds[8] = 7;
  m_scene->m_sounds[9] = 8;
  m_scene->m_sounds[10] = 9;
  m_scene->m_sounds[11] = 11;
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
  m_scene->m_eventSounds[1] = 4;
  m_scene->m_eventSounds[2] = 3;
  m_scene->m_eventSounds[3] = 1;
  m_scene->m_eventSounds[4] = -1;
  m_scene->m_eventSounds[5] = -1;
  m_scene->m_eventSounds[6] = -1;
  m_scene->m_eventSounds[7] = -1;
  m_scene->m_eventSounds[8] = -1;
  gGameState.m_settings.m_sound.Apply();
  Card::s_slots = new CardSlot;
  InputSetPortCount(2);
  if (dbg) {
    if (gGameState.m_settings.m_restartMenu == 10) {
      goto end;
    }
    m_scene->Begin(&gGameState.m_settings.m_language, 0x154, m_fresh);
    if (m_fresh) {
      Music::Play(11, 1);
    }
    goto done;
  } else {
    TrackClassTable u = {{2, 1, 0}};
    int *pu;
    int i, j;
    // The track loop's counter in $a1 and the entries' offset in $a2, as the
    // original's (pinned; the offset stepped by hand, added in the original's
    // operand order)
    register int k asm("$5");

    for (i = 0; i < 48; i++) {
      gGameState.m_setups[i] = ((Motor *)m_motors)[i].m_config.m_setups[0];
    }
    for (j = 0, pu = (int *)&u; j < 16; j++) {
      MotorSetup *dst;
      int off;

      k = 0;
      dst = &gGameState.m_trackSetups[0][j];
      off = 0;
      for (; k < 11; k++) {
        int m =
            ((TrackInfo *)(off + (u32)TrackList::Get()->m_tracks))->m_class - 1;

        off += sizeof(TrackInfo);

        *dst = ((Motor *)m_motors)[*(int *)((char *)pu + (m << 2)) * 16 + j]
                   .m_config.m_setups[0];
        dst += 16;
      }
    }
    *(GameRecords *)gGameState.m_records = *gDefaultRecords;
  }
end:
  if (m_fresh) {
    Music::Play(0x13, 0);
  }
done:
  return 1;
}

int CModuleMenu::DisplayOn() {
  Display *p = gDisplayTable.GetDisplay(m_display);
  int r = Attach(1);

  if (r) {
    ((Screen *)p->SelectScreen(m_scene->m_screen))->m_camera =
        (Camera *)m_camera;
  }
  return r;
}

int CModuleMenu::DisplayOff() {
  int v = Detach();
  int r = 0;

  if (v) {
    r = CModule::DisplayOff() != 0;
  }
  return r;
}

/* The race over: what it made freed, the settings kept. */
void CModuleMenu::Destroy() {
  WorldPage *b;
  Scene *a;

  Music::Stop(0);
  Sfx::UnloadMenu();
  if ((b = WorldPage::Get())) {
    b->m_work.Free();
    b->m_work.~WorkBuf();
    __builtin_delete(b);
    WorldPage::s_instance = 0;
  }
  InputReleaseAll(m_padHandlers, this);
  if (gMenuStopBuffer) {
    __builtin_vec_delete(gMenuStopBuffer);
    gMenuStopBuffer = 0;
  }
  if (Card::s_slots) {
    delete Card::s_slots;
    Card::s_slots = 0;
  }
  if (m_camera) {
    __builtin_delete(m_camera);
    m_camera = 0;
  }
  if (gFontTable) {
    delete gFontTable;
    gFontTable = 0;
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

// The game menu's step by the stage's state: 4 sets up the keys, 7 starts the
// next demo from two tables by gGameDemoIndex (clamped to 0-2), 6 quits to the
// module the flags at 0xB4 and 0xBC pick.
int CModuleMenu::Frame() {
  int s;

  CModuleKeep::Frame();
  m_scene->Frame();
  {
    Scene *a = m_scene;

    a->m_inputEvents = m_padEvents;
    s = a->m_state;
  }
  switch (s) {
  case 4:
    InputReleaseAll(m_padHandlers, this);
    m_scene->KeysInit();
    m_scene->m_state = 3;
    break;
  case 7: {
    Quit();
    gGameState.m_settings.m_restartMenu = 10;
    {
      int v = gGameState.m_demoIndex;
      int r;

      if (v >= 0) {
        r = 2;
        if (v < 3) {
          r = v;
        }
      } else {
        r = 0;
      }
      gGameState.m_demoIndex = r;
      {
        int k;

        // A workaround (docs/decomp.md, "Loop-note workarounds"): two nested do
        // { } while (0)s weigh the scaled index's set by two loop levels: with
        // 7 references it outranks gDemoTimes's la in local alloc and keeps
        // $v1, while the shift written first stays above gDemoTracks's
        // lui/addiu in both schedulers.
        do {
          do {
            k = r << 2;
          } while (0);
        } while (0);
        int c = *(int *)(k + (char *)gDemoTracks);
        int b = *(int *)(k + (char *)gDemoTimes);

        gGameState.m_demoTime = b;
        Race::StartDemo(c);
      }
    }
    if (++gGameState.m_demoIndex >= 3) {
      gGameState.m_demoIndex = 0;
    }
    break;
  }
  case 6:
    if (m_fresh) {
      if (m_endCineCheat) {
        if (m_scene->m_layer.m_fadeH[1] >= m_scene->m_layer.m_fadeTime) {
          gDisplay->Clear((RECT *)0);
          Quit();
          m_endCine = 1;
          m_endCineCheat = 0;
          gMr3ModuleRunner.Post(2, -1, ModuleMsg::WHAT_CREATE,
                                CModule::KIND_MENU, 2, &gMr3RaceArgs,
                                CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE |
                                    CModule::FLAG_INPUT);
          gGameState.m_settings.m_restartMenu = s;
        }
      } else {
        Quit();
        if ((u32)(gGameState.m_settings.m_restartMenu - 4) < 2) {
          if (gGameState.m_settings.m_restartMenu == 4) {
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
      gMr3ModuleRunner.Post(
          2, -1, ModuleMsg::WHAT_CREATE, CModule::KIND_MENU, 2, &gMr3RaceArgs,
          CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE | CModule::FLAG_INPUT);
    }
    break;
  }
  if (m_display != -1) {
    gDisplayTable.Get(m_display)->m_used |= 1;
  }
  return 1;
}

void CModuleMenu::Quit() {
  gMr3ModuleRunner.Post(0, -1, ModuleMsg::WHAT_DELETE, this);
  if (m_scene) {
    m_scene->Free(1, 1);
  }
}

int CModuleMenu::Attach(int f) {
  int r = 0;
  Display *p = gDisplayTable.GetDisplay(m_display);

  if (p) {
    r = CModuleKeep::SetLayout(1, 1);
    if (r) {
      m_models->SetZScales(0x3C, 0x3C);
      if (p->m_kind == 6) {
        int v;
        int a;

        p->m_clearBg = 1;
        *(int *)p->m_bg = 0; // the colour and m_16F
        p->m_x = ((GameSettings *)m_scene->m_shared)->m_screenX;
        p->m_y = ((GameSettings *)m_scene->m_shared)->m_screenY;
        p->ApplySettings();
        p->m_hook = Scene::Disp;
        p->m_hookArg = m_scene;
        p->m_vsyncWait = 0;
        r = 1;
        v = HeapLargestFree();
        a = v - 0x8000;
        printf("available mem : %d\n", v);
        p->AllocPackets((a / 2) & ~3);
      }
    }
  }
  if (!r) {
    Detach();
  }
  return r;
}

int CModuleMenu::Detach() {
  Display *p = gDisplayTable.GetDisplay(m_display);

  if (p->m_kind == 6) {
    p->m_hook = 0;
    p->m_vsyncWait = 1;
    p->m_clearBg = 0;
    p->ApplySettings();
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
