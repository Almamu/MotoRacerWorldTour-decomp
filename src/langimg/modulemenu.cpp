#include "common.h"
#include "psyq.h"

/* CModuleMenu's file (docs/source_files.md), from its constructor (the old
 * chunk_26's tail) to the class table's two destructors: a class on chunk_23's
 * named objects, its destructor and its handlers, written as plain functions on
 * a struct (docs/matching/issue-28-langimg-chunk27.md). Its data is
 * 0x800C56B0-0x800C5E0C, which ends with CModuleMenu's vtable. */

#include "input.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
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
#include "langimg/vtable.h"

// memcard.h's gCardSlots as a plain pointer: chunk_27 allocates and frees
// it, and its code differs with the header's array
extern "C" void *gCardSlotsPtr asm("gCardSlots");

// A module's virtual calls (its vtable is m_vtable), and the display's (m_vt)
#define VCALL(o, i)                                                            \
  ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
#define VCALL1(o, i, a)                                                        \
  (((int (*)(void *, int))(o)->m_vtable[i].m_func)(                            \
      (char *)(o) + (o)->m_vtable[i].m_delta, a))
#define VCALLD(o, i)                                                           \
  (((int (*)(void *))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta))
#define VCALLD1(o, i, a)                                                       \
  (((int (*)(void *, int))(o)->m_vt[i].m_func)(                                \
      (char *)(o) + (o)->m_vt[i].m_delta, a))

extern "C" {
// This file's data, declared before its definitions below
extern int gWorldPicIds, gWorldPic2Ids, gWorldMaskIds,
    gWorldMask2Ids; // declared small: one la each
// By the track's class: the menus' n_motos variable, and the bikes' setup bank
// the setups by track are copied from (as menupages' gSetupBankByClass)
extern TrackClassTable gNMotosByClass, gTrackSetupBankByClass;
extern int gCardIconClut, gCardIconFrame;
extern int gDemoTracks[], gDemoTimes[];
extern void *D_800C5868; // only freed at the stop: nothing sets it
extern char gEndCineMessage[], gEndCinePath[], gAvailableMemFormat[];
extern VtEntry gCobjetEnvMapVtable[] __asm__("_vt.12CobjetEnvMap");
// The class table's CobjetVFonts and CobjetEnvMap (CModuleMenuStart makes one
// of each): their vtables, a destructor each. CobjetVFonts' are this file's
// copies of chunk_28's (_vt.12CobjetVFonts, _._12CobjetVFonts; docs/decomp.md,
// "A chunk's copy of a function")
extern u8 gCobjetVFontsVtable_27[];
void CobjetEnvMapDelete(Cobjet *o, int f) __asm__("_._12CobjetEnvMap");
void CobjetVFontsDelete_27(CobjetVFonts *o, int f);
// The pages' data the SDF file's roots are loaded to (chunk_70b's)
extern void *gMotosPage, *gMotos2Page, *gLoadPage, *gSavePage;
extern int gDefaultLanguage;
// The main menus' named data (gMenuBindings' m_data): CModuleMenuStart sets
// their values. chunk_69 defines it; not in menupages.h, as a declaration there
// comes before chunk_69's own and moves gMenuData before gMenuDataRefs in its
// .sbss
extern SceneNamed gMenuData[15];
// gamestate.h's gGameShowRecords and gGameMenuFresh as the two-word array
// chunk_27 stores through (one symbol for both stores)
extern int gGameShowRecords_arr[2] __asm__("gGameShowRecords");
}

/* The start of the file's .data (0x800C56B0): chunk_27's tables, before this
 * chunk's strings (26/27 interleave: one file) */
int gCardIconClut_def[7] __asm__("gCardIconClut") = {
    0x36957BBC, 0x49265E2F, 0x0FBC2483, 0x73384D47,
    0x55CB6271, 0x2D070A9C, 0x7FFF25D5};
// clang-format off
int gCardIconFrame_def[72] __asm__("gCardIconFrame") = {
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
int gDemoTracks_def[3] __asm__("gDemoTracks") = {6, 0, 5};
int gDemoTimes_def[3] __asm__("gDemoTimes") = {60000, 60000, 60000};

// chunk_26's tail's declarations (CModuleMenu's constructor and first methods)
extern "C" {
extern u8 gMenuPadHandlers[];
extern s8 D_800C9D3D;
}

CModuleMenu *CModuleMenuInit(CModuleMenu *o) {
  CModuleKeepInit(o);
  o->m_vtable = gCModuleMenuVtable;
  o->m_life = -1;
  o->m_display = -1;
  o->m_kind = 0x11;
  o->m_padHandlers = gMenuPadHandlers;
  o->m_scene = 0;
  o->m_camera = 0;
  o->m_motors = 0;
  o->m_B0 = 0;
  o->m_fresh = 1;
  o->m_endCine = 0;
  o->m_endCineCheat = 0;
  o->m_00 |= 0x80;
  CModuleSetName(o, "CModuleMenu");
  return o;
}

void CModuleMenuDelete(CModuleMenu *o, int f) {
  o->m_vtable = gCModuleMenuVtable;
  CModuleDelete(o, f);
}

void CModuleMenuLoad(CModuleMenu *o, int f) {
  if (f & 1) {
    if (o->m_fresh) {
      VrmLoad("data\\menu\\banks\\MMenuVrm.vrm");
    } else {
      VrmLoad("data\\menu\\sc_banks\\MENDVRM.vrm");
    }
  }
  if (f & 2) {
    int v;
    Scene *st;

    CModuleMenuSetupScene(o);
    FontSetKerning((Font *)gVrmTable[48],
                   (u16)NameListFind((NameList *)gKernTables, "CENTURGI"),
                   0x15E);
    v = (u16)NameListFind((NameList *)gKernTables, "CENTURYG");
    FontSetKerning((Font *)gVrmTable[47], v, 1000);
    FontSetKerning((Font *)gVrmTable[49], v, 1000);
    gFontTable = KeyTableInit((KeyTable *)__builtin_new(0xC));
    KeyTableAlloc(gFontTable, 4);
    KeyTableAdd(gFontTable, (int)gVrmTable[48], 0);
    KeyTableAdd(gFontTable, (int)gVrmTable[47], 0);
    KeyTableAdd(gFontTable, (int)gVrmTable[49], 0);
    KeyTableAdd(gFontTable, (int)gVrmTable[50], 0);
    o->m_scene->m_colourCount = 6;
    st = o->m_scene;
    st->m_colours = (int *)__builtin_vec_new(st->m_colourCount * 4);
    o->m_scene->m_colours[0] = (int)gVrmTable[51];
    o->m_scene->m_colours[1] = (int)gVrmTable[52];
    o->m_scene->m_colours[2] = (int)gVrmTable[53];
    o->m_scene->m_colours[3] = (int)gVrmTable[54];
    o->m_scene->m_colours[4] = (int)gVrmTable[55];
    o->m_scene->m_colours[5] = (int)gVrmTable[56];
    o->m_scene->m_light = 0x84;
    SceneSetupEnd(o->m_scene);
  }
}

/* The stage given the race's settings. */
void CModuleMenuSetupScene(CModuleMenu *o) {
  o->m_scene->m_images[0] = 0;
  o->m_scene->m_images[1] = gVrmTable[58];
  o->m_scene->m_images[2] = gVrmTable[59];
  o->m_scene->m_images[3] = gVrmTable[60];
  o->m_scene->m_images[4] = gVrmTable[61];
  o->m_scene->m_images[5] = gVrmTable[62];
  o->m_scene->m_images[6] = gVrmTable[63];
  o->m_scene->m_images[7] = gVrmTable[64];
  o->m_scene->m_images[8] = gVrmTable[65];
  o->m_scene->m_images[9] = gVrmTable[66];
  o->m_scene->m_font = gVrmTable[49];
  o->m_scene->m_BC = (int)gVrmTable[50];
  o->m_scene->m_C0 = &gGameSettingsSmall;
  o->m_scene->m_okX = 50;
  o->m_scene->m_backX = 240;
  o->m_scene->m_nextX = 400;
  o->m_scene->m_buttonY = 230;
}

void CModuleMenuCheckRaceReturn(CModuleMenu *o) {
  if (D_800C9D3D ||
      (gGameMenuFresh && (gSettingsGameMode == 8 || gSettingsGameMode == 4) &&
       !gGameTwoPlayers && gRaceVarEndOfRaceStatus == 1 &&
       (!(gRaceVarBonus == -1 || gRaceVarBonus == 0 || gRaceVarBonus == 3) ||
        (gGameRaceFlags & 0xD)))) {
    o->m_fresh = 0;
  } else {
    o->m_fresh = 1;
  }
  gGameMenuFresh = 0;
}

extern "C" {
// Tables of names, copied to the stack (this file's own data)
struct Names26 {
  char *m[11];
};
struct Names3 {
  char *m[3];
};
extern Names26 gResultPagesByMode;
extern Names3 gResultPagesByPlace, gResultQuickPages, gResultChampPages;
extern char gResultScQuickPage[];
/* After the menu's strings (0x800C5868): chunk_27's word (read with $gp
 * there), then the scenes' names and their tables, named: "erreur" is in the
 * first table twice */
void *D_800C5868 = 0;
char gResultErreurPage[] = "erreur";
char gResultSc500Page[] = "sc.500";
char gResultScDragPage[] = "sc.drag";
char gResultSc250Page[] = "sc.250";
char gResultScFreestylePage[] = "sc.freestyle";
char gResultScTrafficPage[] = "sc.traffic";
char gResultScTrialPage[] = "sc.trial";
char gResultScDrag2Page[] = "sc.drag2";
char gResultScTraffic2Page[] = "sc.traffic2";
char gResultScTrial2Page[] = "sc.trial2";
Names26 gResultPagesByMode = {
    {gResultErreurPage, gResultSc500Page, gResultScDragPage, gResultErreurPage,
     gResultSc250Page, gResultScFreestylePage, gResultScTrafficPage,
     gResultScTrialPage, gResultScDrag2Page, gResultScTraffic2Page,
     gResultScTrial2Page}};
char gResultScGoldPage[] = "sc.Gold";
char gResultScSilverPage[] = "sc.Silver";
char gResultScBronzePage[] = "sc.Bronze";
Names3 gResultPagesByPlace = {
    {gResultScGoldPage, gResultScSilverPage, gResultScBronzePage}};
char gResultScQuickPage[] = "sc.quick";
char gResultScQuick2Page[] = "sc.quick2";
char gResultScQuick3Page[] = "sc.quick3";
Names3 gResultQuickPages = {
    {gResultScQuickPage, gResultScQuick2Page, gResultScQuick3Page}};
char gResultScCoursePage[] = "sc.course";
char gResultScCrossPage[] = "sc.cross";
char gResultScWorldtourPage[] = "sc.worldtour";
Names3 gResultChampPages = {
    {gResultScCoursePage, gResultScCrossPage, gResultScWorldtourPage}};
// gRaceVarBonus again, as a struct's field: GCC 2 assumes a store through a
// struct pointer can't change a plain scalar global, so it kept gRaceVarBonus's
// value across the stores through e; the original reads it again, as it does a
// field of a global struct
struct Word26 {
  int m_value;
};
extern Word26 gRaceVarBonusS asm("gRaceVarBonus");
// scene.h's SceneOpenPage declared int: $v1 for the 1 after it
int SceneOpenPageI(Scene *s, char *name, int a) asm("SceneOpenPage");
}

/* Back from a race: the race's display set from the settings, then the page for
 * the mode played opened (the podium's, a championship stage's, the quick
 * race's). */
void CModuleMenuShowRaceResult(CModuleMenu *o) {
  if (!D_800C9D3D) {
    MenuVars *e = &((MenuVarBuf *)o->m_scene->m_varBuf)->m_menu;
    Names26 a = gResultPagesByMode;
    Names3 b = gResultPagesByPlace;
    Names3 c = gResultQuickPages; // copied, never read
    Names3 d = gResultChampPages;

    if (!o->m_fresh) {
      int k;

      e->m_vitesseCouple[1] = 0;
      k = -1;
      if (gRaceVarChampFinished && gRaceVarPointsRanking < 3) {
        k = gGameCurChamp;
      }
      e->m_oldSelectTrack = gRaceVarBonusTrack;
      e->m_goMotos2Mode = gRaceVarBonus;
      e->m_nMotos = gRaceVarPointsRanking;
      e->m_nMotosType = k;
      if (gRaceVarBonusS.m_value != -1 && gRaceVarBonusS.m_value != 1 &&
          gRaceVarBonusS.m_value != 4) {
        e->m_yesNo = 1;
      } else {
        e->m_yesNo = 0;
      }
      if (k == 2 && gRaceVarChampFinished && gRaceVarPointsRanking < 3) {
        o->m_endCine = 1;
      }
      if (((u32)gGameRaceFlags >> 2) & 1) {
        MusicPlay(16, 0);
        SceneOpenPageI(o->m_scene, gResultScQuickPage, 0);
        o->m_endCine = 1;
      } else if (gRaceVarSeasonFinished && gRaceVarPointsRanking < 3 &&
                 gRaceVarPointsRanking >= 0) {
        MusicPlay(16, 0);
        SceneOpenPageI(o->m_scene, b.m[gRaceVarPointsRanking], 0);
      } else if (gRaceVarChampFinished && gRaceVarPointsRanking < 3) {
        MusicPlay(16, 0);
        SceneOpenPageI(o->m_scene, d.m[k], 0);
      } else if (gRaceVarBonus != -1) {
        SceneOpenPageI(o->m_scene, a.m[gRaceVarBonus], 0);
      }
    }
  }
}

// An object deleted through its virtual destructor
#define DEL27(p, vt)                                                           \
  if (p) {                                                                     \
    ((void (*)(void *, int))((VtEntry *)vt(p))[1].m_func)(                     \
        (char *)(p) + ((VtEntry *)vt(p))[1].m_delta, 3);                       \
  }

// The classes' constructors, inlined
static inline CanimMove *Move27(CanimMove *p) {
  CanimBaseInit(p);
  CANIM_VTABLE(p) = &gCanimMoveVtable;
  p->m_facePath = 0;
  return p;
}

static inline CobjetVFonts *Fonts27(CobjetVFonts *p) {
  CobjetInit(p);
  COBJET_VTABLE(p) = (VtEntry *)gCobjetVFontsVtable_27;
  p->m_colour = 0;
  p->m_text = 0;
  return p;
}

static inline Cobjet *EnvMap27(Cobjet *p) {
  CobjetInit(p);
  COBJET_VTABLE(p) = (VtEntry *)gCobjetEnvMapVtable;
  return p;
}

// The SDF file's name for the language: a sprintf in each arm, which
// cross-jumping merges from the format's address on (the name's address set
// first in each arm, as the original's; through an inline returning the number,
// the name's address is set after the fallback's load)
#define LangPrint27(name, fmt)                                                 \
  {                                                                            \
    BootInfo *s = gBootInfo;                                                   \
                                                                               \
    if (s && s->m_magic == 0x12345670) {                                       \
      sprintf(name, fmt, s->m_language);                                       \
    } else {                                                                   \
      sprintf(name, fmt, gDefaultLanguage);                                    \
    }                                                                          \
  }

/* The menus set up: the classes' vtables given to the menus' module, the
 * module loaded, the sounds' tables, the stage's tables. */
// Lang27's pointer and the track loop's counter pinned to the original's
// registers, the track loop's offset stepped by hand, the SDF's name and load
// written in each arm. The class table is an initializer: GCC builds it in a
// temporary and copies it in, and the initializer's clobber of the temporary is
// what puts c5's store to its stack slot before the vtable's (issue-28's D105).
// The chunk is built with -fwritable-strings (langimg's literals are .data,
// none merged), so its literals are its own .data, at 0x800C5994 in
// config/langimg.yaml.
int CModuleMenuStart(CModuleMenu *o, int *a) {
  int dbg;
  CanimBase *an0, *an1, *an2, *an3;
  Cobjet *c0, *c1, *c2, *c3, *c4, *c5;

  gDisplay = DisplayTableGetDisplay(&gDisplayTable, *a);
  CModuleKeepStart(o, (int)a);
  CModuleMenuCheckRaceReturn(o);
  dbg = gSettingsRestartMenu != 0;
  if (o->m_fresh) {
    o->m_cardIcon.m_frames = 1;
    o->m_cardIcon.m_clut = (CardClut *)&gCardIconClut;
    o->m_cardIcon.m_frame[0] = (CardFrame *)&gCardIconFrame;
    o->m_cardIcon.m_frame[1] = (CardFrame *)&gCardIconFrame;
    o->m_cardIcon.m_frame[2] = (CardFrame *)&gCardIconFrame;
    CardSetup(&o->m_cardIcon, "BESCES-03037O", "Moto Racer World Tour");
  }
  an0 = CanimVertexInit((CanimVertex *)__builtin_new(0x4C));
  an1 = Move27((CanimMove *)__builtin_new(0x9C));
  an2 = CanimMoveCameraInit((CanimMoveCamera *)__builtin_new(0xA0));
  an3 = CanimSideInit((CanimSide *)__builtin_new(0x48));
  c0 = CobjetInit((Cobjet *)__builtin_new(0x54));
  c1 = CobjetCameraMotionInit((CobjetCameraMotion *)__builtin_new(0x60));
  c2 = CobjetLightMotionInit((CobjetLightMotion *)__builtin_new(0x58));
  c3 = CobjetInterfaceInit((CobjetInterface *)__builtin_new(0x74));
  c4 = Fonts27((CobjetVFonts *)__builtin_new(0x5C));
  c5 = EnvMap27((Cobjet *)__builtin_new(0x58));
  SdfClass syms[10] = {{"CanimVertex", (int)CANIM_VTABLE(an0)},
                       {"CanimMove", (int)CANIM_VTABLE(an1)},
                       {"CanimMoveCamera", (int)CANIM_VTABLE(an2)},
                       {"CanimSide", (int)CANIM_VTABLE(an3)},
                       {"Cobjet", (int)COBJET_VTABLE(c0)},
                       {"CobjetCameraMotion", (int)COBJET_VTABLE(c1)},
                       {"CobjetLightMotion", (int)COBJET_VTABLE(c2)},
                       {"CobjetInterface", (int)COBJET_VTABLE(c3)},
                       {"CobjetVFonts", (int)COBJET_VTABLE(c4)},
                       {"CobjetEnvMap", (int)COBJET_VTABLE(c5)}};
  DEL27(an0, CANIM_VTABLE);
  DEL27(an1, CANIM_VTABLE);
  DEL27(an2, CANIM_VTABLE);
  DEL27(an3, CANIM_VTABLE);
  DEL27(c0, COBJET_VTABLE);
  DEL27(c1, COBJET_VTABLE);
  DEL27(c3, COBJET_VTABLE);
  DEL27(c4, COBJET_VTABLE);
  DEL27(c2, COBJET_VTABLE);
  DEL27(c5, COBJET_VTABLE);
  CModuleMenuLoad(o, 1);
  SfxLoadMenu();
  o->m_camera = CameraInit((Camera *)__builtin_new(0x194));
  void *out[15] = {&o->m_scene,  &o->m_models, &o->m_anims,     &o->m_7C,
                   &o->m_80,     &o->m_B0,     &o->m_motors,    &gMotosPage,
                   &gMotos2Page, &gLoadPage,   &gSavePage,      &gConfigPage,
                   &gStandPage,  &o->m_texts,  &gVrmTableHashes};
  {
    char name[0x20];

    // The load in each arm too: through one after the if, jump threading sends
    // the first arm's jumps past it, and cross-jumping merges only the last
    // call Each format a static array: one copy for both sprintfs (writable
    // literals aren't merged)
    if (o->m_fresh) {
      static char fmt[] = "data\\final\\Menu_%d.Sdf";

      LangPrint27(name, fmt);
      o->m_script = (void *)SdfLoad(name, out, 15, syms, 10, 0, 0);
    } else {
      static char fmt[] = "data\\final\\EndM_%d.Sdf";

      LangPrint27(name, fmt);
      o->m_script = (void *)SdfLoad(name, out, 15, syms, 10, 0, 0);
    }
  }
  gTexts = *(Texts **)o->m_texts;
  VrmTableFill();
  int b4 = o->m_fresh;
  if (b4) {
    u32 i;
    WorldPage *b = (WorldPage *)__builtin_new(0x144);

    WorkBufInit(&b->m_work);
    b->m_shown = -1;
    gWorldPage = b;
    for (i = 0; i < 18; i++) {
      gWorldPage->m_pics[i] = (BsPicture *)gVrmTable[(&gWorldPicIds)[i]];
      gWorldPage->m_pics2[i] = (BsPicture *)gVrmTable[(&gWorldPic2Ids)[i]];
      if ((&gWorldMaskIds)[i] == -1) {
        gWorldPage->m_masks[i] = 0;
      } else {
        gWorldPage->m_masks[i] = (PictureMask *)gVrmTable[(&gWorldMaskIds)[i]];
      }
      if ((&gWorldMask2Ids)[i] == -1) {
        gWorldPage->m_masks2[i] = 0;
      } else {
        gWorldPage->m_masks2[i] =
            (PictureMask *)gVrmTable[(&gWorldMask2Ids)[i]];
      }
    }
    {
      VrmTexture *t = (VrmTexture *)gVrmTable[0x82];

      gWorldPage->m_x = ((t->m_tpage << 6) & 0x3FF) + t->m_u0;
      gWorldPage->m_y = ((t->m_tpage << 4) & 0x100) + t->m_v0;
      t = (VrmTexture *)gVrmTable[0x83];
      gWorldPage->m_x2 = ((t->m_tpage << 6) & 0x3FF) + t->m_u0;
      gWorldPage->m_y2 = ((t->m_tpage << 4) & 0x100) + t->m_v0;
      WorkBufAlloc(&gWorldPage->m_work, 0x2400);
    }
    MenuConfigurationSetImages(gConfigPage->m_images);
    gMenuData[0].m_value = gMotosPage;
    gMenuData[1].m_value = gMotos2Page;
    gMenuData[2].m_value = gWorldPage;
    gMenuData[3].m_value = gLoadPage;
    gMenuData[4].m_value = gSavePage;
    gMenuData[5].m_value = gConfigPage;
    gMenuData[6].m_value = gStandPage;
    gMenuData[7].m_value = gStandPage;
    gMenuData[8].m_value = gStandPage;
    gMenuData[9].m_value = gLoadPage;
    gMenuData[10].m_value = gWorldPage;
    gMenuData[11].m_value = gWorldPage;
    gMenuData[12].m_value = gWorldPage;
    gMenuData[13].m_value = gWorldPage;
    gMenuData[14].m_value = gWorldPage;
  }
  MenuBindingsInit();
  SceneInit(o->m_scene, (SceneKeys *)o->m_padHandlers, gMenuBindings,
            &gGameSettingsSmall, 0x154, 1);
  MenuVars *q = &((MenuVarBuf *)o->m_scene->m_varBuf)->m_menu;
  TrackClassTable t = gNMotosByClass;
  {
    int *pt = (int *)&t;
    int k;

    k = gTrackList->m_tracks[gGameTrack].m_class - 1;
    q->m_nMotos = -1;
    if ((u32)k < 3) {
      q->m_nMotos = *(int *)((char *)pt + (k << 2));
    }
  }
  SceneBindScript(o->m_scene);
  gCobjetAnims = o->m_anims;
  gFarScaledObjects = o->m_objects;
  gModels = o->m_models;
  D_800CBE90 = o->m_7C;
  D_800CBE94 = o->m_80;
  CModuleMenuLoad(o, 2);
  gTexts = *(Texts **)o->m_texts;
  CModuleMenuShowRaceResult(o);
  o->m_scene->m_sounds = new int[21];
  o->m_scene->m_sounds[1] = 1;
  o->m_scene->m_sounds[2] = 0;
  o->m_scene->m_sounds[3] = 2;
  o->m_scene->m_sounds[4] = 3;
  o->m_scene->m_sounds[5] = 4;
  o->m_scene->m_sounds[6] = 5;
  o->m_scene->m_sounds[7] = 6;
  o->m_scene->m_sounds[8] = 7;
  o->m_scene->m_sounds[9] = 8;
  o->m_scene->m_sounds[10] = 9;
  o->m_scene->m_sounds[11] = 11;
  o->m_scene->m_sounds[12] = -1;
  o->m_scene->m_sounds[13] = -1;
  o->m_scene->m_sounds[14] = -1;
  o->m_scene->m_sounds[15] = -1;
  o->m_scene->m_sounds[16] = -1;
  o->m_scene->m_sounds[17] = -1;
  o->m_scene->m_sounds[18] = -1;
  o->m_scene->m_sounds[19] = -1;
  o->m_scene->m_sounds[20] = -1;
  o->m_scene->m_eventSounds = new int[9];
  o->m_scene->m_eventSounds[0] = 7;
  o->m_scene->m_eventSounds[1] = 4;
  o->m_scene->m_eventSounds[2] = 3;
  o->m_scene->m_eventSounds[3] = 1;
  o->m_scene->m_eventSounds[4] = -1;
  o->m_scene->m_eventSounds[5] = -1;
  o->m_scene->m_eventSounds[6] = -1;
  o->m_scene->m_eventSounds[7] = -1;
  o->m_scene->m_eventSounds[8] = -1;
  SoundSettingsApply((SoundSettings *)&gGameSoundSmall);
  gCardSlotsPtr = __builtin_new(0x46CC);
  InputSetPortCount(2);
  if (dbg) {
    if (gSettingsRestartMenu == 10) {
      goto end;
    }
    SceneBegin(o->m_scene, &gGameSettingsSmall, 0x154, o->m_fresh);
    if (o->m_fresh) {
      MusicPlay(11, 1);
    }
    goto done;
  } else {
    TrackClassTable u = gTrackSetupBankByClass;
    int *pu;
    int i, j;
    // The track loop's counter in $a1 and the entries' offset in $a2, as the
    // original's (pinned; the offset stepped by hand, added in the original's
    // operand order)
    register int k asm("$5");

    for (i = 0; i < 48; i++) {
      ((MotorSetup *)&gGameSetups)[i] =
          ((Motor *)o->m_motors)[i].m_config.m_setups[0];
    }
    for (j = 0, pu = (int *)&u; j < 16; j++) {
      MotorSetup *dst;
      int off;

      k = 0;
      dst = &((MotorSetup(*)[16]) & gGameTrackSetups)[0][j];
      off = 0;
      for (; k < 11; k++) {
        int m = ((TrackInfo *)(off + (u32)gTrackList->m_tracks))->m_class - 1;

        off += sizeof(TrackInfo);

        *dst = ((Motor *)o->m_motors)[*(int *)((char *)pu + (m << 2)) * 16 + j]
                   .m_config.m_setups[0];
        dst += 16;
      }
    }
    *(GameRecords *)&gGameRecords = *gDefaultRecords;
  }
end:
  if (o->m_fresh) {
    MusicPlay(0x13, 0);
  }
done:
  return 1;
}

int CModuleMenuDisplayOn(CModuleMenu *o) {
  Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);
  int r = VCALL1(o, 20, 1);

  if (r) {
    ((Screen *)VCALLD1(p, 14, o->m_scene->m_screen))->m_camera =
        (Camera *)o->m_camera;
  }
  return r;
}

int CModuleMenuDisplayOff(CModuleMenu *o) {
  int v = VCALL(o, 21);
  int r = 0;

  if (v) {
    r = CModuleDisplayOff(o) != 0;
  }
  return r;
}

/* The race over: what it made freed, the settings kept. */
void CModuleMenuDestroy(CModuleMenu *o) {
  WorldPage *b;
  Scene *a;

  MusicStop(0);
  SfxUnloadMenu();
  if ((b = gWorldPage)) {
    WorkBufFree(&b->m_work);
    WorkBufDelete(&b->m_work, 2);
    __builtin_delete(b);
    gWorldPage = 0;
  }
  InputReleaseAll(o->m_padHandlers, o);
  if (D_800C5868) {
    __builtin_vec_delete(D_800C5868);
    D_800C5868 = 0;
  }
  if (gCardSlotsPtr) {
    __builtin_delete(gCardSlotsPtr);
    gCardSlotsPtr = 0;
  }
  if (o->m_camera) {
    __builtin_delete(o->m_camera);
    o->m_camera = 0;
  }
  if (gFontTable) {
    KeyTableDelete(gFontTable, 3);
    gFontTable = 0;
  }
  if ((a = o->m_scene)) {
    if (a->m_sounds) {
      __builtin_vec_delete(a->m_sounds);
      o->m_scene->m_sounds = 0;
    }
    if (o->m_scene->m_eventSounds) {
      __builtin_vec_delete(o->m_scene->m_eventSounds);
      o->m_scene->m_eventSounds = 0;
    }
  }
  if (o->m_script) {
    free(o->m_script);
    o->m_script = 0;
  }
  o->m_models = 0;
  o->m_anims = 0;
  o->m_7C = 0;
  o->m_80 = 0;
  o->m_scene = 0;
  gGameShowRecords_arr[0] = 1;
  if (o->m_fresh) {
    gGameShowRecords_arr[1] = 1;
  }
  if (!o->m_endCine) {
    TrackRecordsDraw(o->m_fresh == 0);
  }
  MenuBindingsFree();
  VCALLD(gDisplay, 13);
  VrmFree();
  gCobjetAnims = o->m_anims;
  gFarScaledObjects = o->m_objects;
  gModels = o->m_models;
  D_800CBE90 = o->m_7C;
  D_800CBE94 = o->m_80;
  if (o->m_endCine) {
    printf(gEndCineMessage);
    DxrRun(gEndCinePath);
    TrackRecordsDraw(1);
    o->m_endCine = 0;
  }
}

int CModuleMenuDraw(CModuleMenu *o) {
  CModuleKeepDraw(o);
  SceneDraw(o->m_scene, o->m_display);
  return 1;
}

// The game menu's step by the stage's state: 4 sets up the keys, 7 starts the
// next demo from two tables by gGameDemoIndex (clamped to 0-2), 6 quits to the
// module the flags at 0xB4 and 0xBC pick. RaceStart is called as RaceStartI,
// declared int (mr3.h: the global load after the call takes the original's
// $v1). gDemoTimes is declared 8 bytes long (-G8 small data to cc1: its address
// one la) and gDemoTracks is the header's array (split).
extern int gDemoTimesS[2] __asm__("gDemoTimes");
int CModuleMenuFrame(CModuleMenu *o) {
  int s;

  CModuleKeepFrame(o);
  SceneFrame(o->m_scene);
  {
    Scene *a = o->m_scene;

    a->m_04 = o->m_padEvents;
    s = a->m_state;
  }
  switch (s) {
  case 4:
    InputReleaseAll(o->m_padHandlers, o);
    SceneKeysInit(o->m_scene);
    o->m_scene->m_state = 3;
    break;
  case 7: {
    CModuleMenuQuit(o);
    gSettingsRestartMenu = 10;
    {
      int v = gGameDemoIndex;
      int r;

      if (v >= 0) {
        r = 2;
        if (v < 3) {
          r = v;
        }
      } else {
        r = 0;
      }
      gGameDemoIndex = r;
      {
        int k;

        // Two nested do { } while (0)s weigh the scaled index's set by two loop
        // levels: with 7 references it outranks gDemoTimes's la in local alloc
        // and keeps $v1, while the shift written first stays above
        // gDemoTracks's lui/addiu in both schedulers.
        do {
          do {
            k = r << 2;
          } while (0);
        } while (0);
        int c = *(int *)(k + (char *)gDemoTracks);
        int b = *(int *)(k + (char *)gDemoTimesS);

        gGameDemoTime = b;
        DemoStart(c);
      }
    }
    if (++gGameDemoIndex >= 3) {
      gGameDemoIndex = 0;
    }
    break;
  }
  case 6:
    if (o->m_fresh) {
      if (o->m_endCineCheat) {
        if (o->m_scene->m_layer.m_fadeH[1] >= o->m_scene->m_layer.m_fadeTime) {
          VCALLD1(gDisplay, 4, 0);
          CModuleMenuQuit(o);
          o->m_endCine = 1;
          o->m_endCineCheat = 0;
          ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x11, 2,
                           &gRaceArgs, 7);
          gSettingsRestartMenu = s;
        }
      } else {
        CModuleMenuQuit(o);
        if ((u32)(gSettingsRestartMenu - 4) < 2) {
          if (gSettingsRestartMenu == 4) {
            gGameP1Bike = gSettingsP1Bike;
            gGameP2Bike = gSettingsP2Bike;
          }
          RaceStartI();
        } else {
          RaceStartFromMenu();
        }
      }
    } else if (((MenuVarBuf *)o->m_scene->m_varBuf)->m_menu.m_yesNo) {
      CModuleMenuQuit(o);
      gGameBonus = gGameFlagIndex;
      RaceStartI();
    } else {
      CModuleMenuQuit(o);
      ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x11, 2,
                       &gRaceArgs, 7);
    }
    break;
  }
  if (o->m_display != -1) {
    DisplayTableGet(&gDisplayTable, o->m_display)->m_used |= 1;
  }
  return 1;
}

void CModuleMenuQuit(CModuleMenu *o) {
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, o);
  if (o->m_scene) {
    SceneFree(o->m_scene, 1, 1);
  }
}

int CModuleMenuAttach(CModuleMenu *o) {
  int r = 0;
  Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);

  if (p) {
    r = CModuleKeepSetLayout(o, 1, 1);
    if (r) {
      ModelTableSetZScales(o->m_models, 0x3C, 0x3C);
      if (p->m_kind == 6) {
        int v;
        int a;

        p->m_clearBg = 1;
        *(int *)p->m_bg = 0; // the colour and m_16F
        p->m_x = ((GameSettings *)o->m_scene->m_shared)->m_screenX;
        p->m_y = ((GameSettings *)o->m_scene->m_shared)->m_screenY;
        DisplayApplySettings(p);
        p->m_hook = SceneDisp;
        p->m_hookArg = o->m_scene;
        p->m_vsyncWait = 0;
        r = 1;
        v = HeapLargestFree();
        a = v - 0x8000;
        printf(gAvailableMemFormat, v);
        VCALLD1(p, 12, (a / 2) & ~3);
      }
    }
  }
  if (!r) {
    VCALL(o, 21);
  }
  return r;
}

void CModuleMenuDetach(CModuleMenu *o) {
  Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);

  if (p->m_kind == 6) {
    p->m_hook = 0;
    p->m_vsyncWait = 1;
    p->m_clearBg = 0;
    DisplayApplySettings(p);
  }
  CModuleKeepDetach(o);
}

void CobjetEnvMapDelete(Cobjet *o, int f) { CobjetDelete(o, f); }

void CobjetVFontsDelete_27(CobjetVFonts *o, int f) {
  COBJET_VTABLE(o) = (VtEntry *)gCobjetVFontsVtable_27;
  CobjetDelete(o, f);
}

/* The rest of the file's .data (0x800C5A80): the menu's tables, its strings
 * (declared at the top), then what GCC writes at the end of the file:
 * CModuleMenu's vtable, two small ones, and chunk_26's zero table
 * (CModuleMenuInit's m_60), with chunk_35's D_800C5E09 a second name in its
 * last bytes. 26/27 are one file: chunk_26's data is before (0x800C56B0) and in
 * this run. */
// clang-format off
int gWorldPicIds_def[18] __asm__("gWorldPicIds") = {
    104, 106, 102, 99, 100, 101, 95, 111, 105, 103, 96, 97, 97, 107, 109, 98, 107, 110,
};
int gWorldPic2Ids_def[18] __asm__("gWorldPic2Ids") = {
    105, 106, 95, 96, 103, 111, 104, 99, 100, 101, 102, 109, 110, 107, 107, 108, 97, 98,
};
int gWorldMaskIds_def[18] __asm__("gWorldMaskIds") = {
    122, 124, 120, 117, 118, 119, 113, 129, 123, 121, 114, -1, -1, -1, -1, -1, -1, -1,
};
int gWorldMask2Ids_def[18] __asm__("gWorldMask2Ids") = {
    123, 124, 113, 114, 121, 129, 122, 117, 118, 119, 120, -1, -1, -1, -1, -1, -1, -1,
};
// clang-format on
TrackClassTable gNMotosByClass = {{1, 1, 0}};
TrackClassTable gTrackSetupBankByClass = {{2, 1, 0}};
char gEndCineMessage[] = "Go End Cine\n";
char gEndCinePath[] = "data\\cineendr.dxr";
char gAvailableMemFormat[] = "available mem : %d\n";
extern "C" {
VtEntry gCModuleMenuVtable_def[25] __asm__("_vt.11CModuleMenu") = {
    VT_NONE,
    VT_FUNC(CModuleMenuDelete),
    VT_FUNC(CModuleKeepCreate),
    VT_FUNC(CModuleMenuStart),
    VT_FUNC(CModuleMenuDraw),
    VT_FUNC(CModuleMenuFrame),
    VT_FUNC(CModuleKeepStop),
    VT_FUNC(CModuleMenuDestroy),
    VT_FUNC(CModuleEntry8),
    VT_FUNC(CModuleEntry9),
    VT_FUNC(CModuleEntry10),
    VT_FUNC(CModuleEntry11),
    VT_FUNC(CModuleEntry12),
    VT_FUNC(CModuleEntry13),
    VT_FUNC(CModuleEntry14),
    VT_FUNC(CModuleEntry15),
    VT_FUNC(CModuleEntry16),
    VT_FUNC(CModuleEntry17),
    VT_FUNC(CModuleMenuDisplayOn),
    VT_FUNC(CModuleMenuDisplayOff),
    VT_FUNC(CModuleMenuAttach),
    VT_FUNC(CModuleMenuDetach),
    VT_FUNC(CModuleSetActive),
    VT_FUNC(CModuleSetVisible),
    VT_FUNC(CModuleTakeInput),
};
VtEntry gCobjetEnvMapVtable_def[2] __asm__("_vt.12CobjetEnvMap") = {
    VT_NONE, VT_FUNC(CobjetEnvMapDelete)};
VtEntry gCobjetVFontsVtable_27_def[2] __asm__("gCobjetVFontsVtable_27") = {
    VT_NONE, VT_FUNC(CobjetVFontsDelete_27)};
}
int gMenuPadHandlers_def[77] __asm__("gMenuPadHandlers") = {0};
__asm__(".globl D_800C5E09\n.set D_800C5E09, gMenuPadHandlers + 0x131");
