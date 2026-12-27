#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "langimg/ui.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/memcard.h"
#include "langimg/gamestate.h"
#include "langimg/scene.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"

/* The menus' pages' code, and the memory card pages' task
 * (docs/matching/issue-71-langimg-chunk70.md) */

extern "C" {

// The menu's own variables, at the scene's m_varBuf + 8 (the MOTOS page's view)
struct Sel70 {
    u8 m_00[8];
    int m_08;
    int m_0C;
    int m_10;
};
// And in its copy (m_varSaved + 8)
struct Sub70 {
    u8 m_00[8];
    int m_08;
};
// The MOTOS page's data (its ScenePage::m_data)
struct Num70 {
    u8 m_00[0x28];
    int *m_28;
};
struct Dig70 {
    u8 m_00[0x28];
    u8 *m_28;
};
struct Cell70 {
    u8 m_00[0x38];
    short *m_38;
};
struct Rect70 {
    short x, y, w, h;
};
struct Img70 {
    u8 m_00[0x18];
    Rect70 *m_18;
};
struct Pic70 {
    u8 m_00[0x20];
    Img70 *m_20;
    u8 m_24[0x58];
    Rect70 m_7C;
};
struct Page70 {
    int m_00;
    int m_04;
    int m_08;
    Num70 *m_0C;
    Num70 *m_10;
    Dig70 *m_14[6];
    Widget *m_2C;
    Pic70 *m_30;
    Cell70 *m_34[8];
    Cell70 *m_54[8];
    CobjetText *m_74;
    CobjetText *m_78[4];
    CardText *m_88;
    CardText *m_8C;
};

void __builtin_vec_delete(void *p);
void *__builtin_vec_new(int n);
int printf(const char *fmt, ...);
void MenuStartCheatKey();
void func_800A6788(int a, int b);
int func_800AE9CC(void);
extern int D_800D5F0C;
extern int gGameCheats;
extern char D_800C9BFC[];
extern int D_800C9C04;
// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss"; nothing reads
// D_800CBE9C)
extern int gMenuDataRefs, D_800CBE9C;
extern SceneNamed gMenuData[15];
int gMenuDataRefs, D_800CBE9C;
SceneNamed gMenuData[15];
extern int D_800C9C08, D_800C9C0C, D_800C9CEC, D_800C9BF8, D_800C9C18, D_800C8DCC, D_800C92C4;
extern char D_800C9C10[];
extern char D_800C9C1C[], D_800C9C2C[], D_800C9C3C[], D_800C9C48[], D_800C9C54[], D_800C9C60[];
extern char D_800C9C70[], D_800C9C84[], D_800C9C90[], D_800C9CA4[], D_800C9CB4[], D_800C9CC8[];

void MenuStartHandle(Scene *m);
void MenuStartDraw(void);
void MenuStartStart(Scene *m);
void MenuScOpen(void);
void MenuTimeAttackOpen(Scene *m);
void MenuTimeAttackClose(Scene *m);
void MenuDataStaticInit(void);
void CardStartupText(CardTask *o, int i);
int CardStartupUpdate(CardTask *o);
void CardLoadUpdate(CardTask *o);
void MenuLoadOpen(Scene *m);
void MenuLoadClose(Scene *m);
void MenuLoadHandle(Scene *m);
void MenuLoadDraw(Scene *m);
void MenuLectureHandle(Scene *m);
void func_8009E164(CardTask *o);
void CardTaskShowButtons(CardTask *o);
void CardTaskHideButtons(CardTask *o);
void CardTaskHideBox(CardTask *o);
void CardTaskShowBox(CardTask *o);
void CardTaskMessage(CardTask *o, int i);
void CardDrawGauge(CardTask *o, int x, int y, int w);
void MenuMotosDraw(void);
int MotosUpdate(Scene *m, ScenePage *h);
void MenuMotosHandle(Scene *m);
void MenuMotosOpen(Scene *m);
void MenuMotosClose(Scene *m, int a);
}

void MenuStartHandle(Scene *m) {
    ScenePage *h = m->m_page;
    Widget *b;
    WidgetList *x;
    int r;

    if (stricmp(h->m_name, "Start")) {
        return;
    }
    b = PageFindWidget(h, "B2");
    x = PageGroupList(h, 1, 0);
    r = func_800AE9CC();
    if (r != 2) {
        ((WidgetWord *)b)->m_state = 0;
        ((WidgetWord *)b)->m_greyed = 1;
        if (x->m_focus == 2) {
            WidgetListFocusPrev(x, m);
        }
        ((CobjetVFonts *)b->m_object)->m_colour = b->m_grey;
    } else {
        ((WidgetWord *)b)->m_state = 1;
        ((WidgetWord *)b)->m_greyed = 0;
        if (x->m_focus != 2) {
            ((CobjetVFonts *)b->m_object)->m_colour = 0x7F7F7F;
        }
    }
}

void MenuStartDraw(void) {
    if (gGameCheats & 2) {
        char *s = "Beta V 0.50e \nAug 25 2000-17:01:47.";
        int h = KeyTableKey(gFontTable, 1);

        gFontFlags = 0x210;
        FontDrawText((Font *)h, s, 0x100, 0x100);
    }
}

void MenuStartStart(Scene *m) {
    SceneSetKey(m, 0x15, 0, (SceneKeyFn)MenuStartCheatKey);
}

void MenuScOpen(void) {
    int k;

    if (D_800D5F0C == 1 || D_800D5F0C == 4) {
        k = 0x13;
    } else {
        k = 0x12;
    }
    func_800A6788(k, 0);
}

void MenuTimeAttackOpen(Scene *m) {
    m->m_light = 0x85;
}

void MenuTimeAttackClose(Scene *m) {
    m->m_light = 0x84;
}

/* The menus' bindings: each page's hooks, actions and callbacks by name.
   The handlers live in chunks 68, 69 and 71; declared here as they're only
   taken by address. */
extern "C" {
void MenuDragsterOpen();
void MenuTrialOpen();
void MenuTrafficOpen();
void MenuSrChampPreOpen();
void MenuSrSinglePreOpen();
void MenuLectureOpen();
void MenuLectureClose();
void MenuStandOpen();
void MenuStandClose();
void func_8009A888();
void func_8009A93C();
void MenuBdVitesseOpen();
void MenuBdVitesseClose();
void func_8009A61C();
void func_8009A764();
void MenuFirstPageOpen();
void MenuFirstPageClose();
void MenuWorldOpen();
void MenuSaveOpen();
void MenuSaveClose();
void MenuScreenPosStart();
void MenuScreenPosClose();
void MenuSoundClose();
void MenuActionPignon();
void MenuActionClear();
void MenuActionPitsYes();
void MenuActionPitsNo();
void func_8009A740();
void MenuActionClearChamp();
void MenuActionSndCb();
void MenuActionSndMasterCb();
void MenuSrDisp();
void MenuStandHandle();
void func_8009AA2C();
void MenuBdVitesseDraw();
void MenuBdVitesseHandle();
void func_8009A84C();
void MenuFirstPageDisp();
void MenuWorldEndDraw();
void MenuWorldDisp();
void MenuSaveDraw();
void MenuSaveHandle();
void MenuSoundHandle();
void MenuOptionClose();
void MenuOptionHandle();
}

// clang-format off
#define HOOK70(name, fn) {name, (void (*)(Scene *, int))fn}
#define ACTION70(name, fn) {name, (void (*)(Scene *, int, Widget *))fn}
#define NAMED70(name, fn) {name, (void *)fn}

// The hooks' and actions' names are named strings, each defined before its
// table: some are in two entries ("STANDOPEN", "STANDCLOSE") or in two tables
// (gOptionActions has gMenuActions' last two), and the file's literals aren't
// merged (-fwritable-strings). The callbacks' are literals, written out just
// before their table.

char D_800C9500[] = "DRAGSTEROPEN";
char D_800C9510[] = "TRIALOPEN";
char D_800C951C[] = "TRAFFICOPEN";
char D_800C9528[] = "SRCHAMPPREOPEN";
char D_800C9538[] = "SRSINGLEPREOPEN";
char D_800C9548[] = "LECTUREOPEN";
char D_800C9554[] = "LECTURECLOSE";
char D_800C9564[] = "STANDOPEN";
char D_800C9570[] = "STANDCLOSE";
char D_800C957C[] = "CURVEOPEN";
char D_800C9588[] = "CURVECLOSE";
char D_800C9594[] = "BDVITESSEOPEN";
char D_800C95A4[] = "BDVITESSECLOSE";
char D_800C95B4[] = "CONFIGURATIONSTART";
char D_800C95C8[] = "CONFIGURATIONCLOSE";
char D_800C95DC[] = "1ERPAGEOPEN";
char D_800C95E8[] = "1ERPAGECLOSE";
char D_800C95F8[] = "STARTSTART";
char D_800C9604[] = "MOTOSOPEN";
char D_800C9610[] = "MOTOSCLOSE";
char D_800C961C[] = "MOTOS2OPEN";
char D_800C9628[] = "MOTOS2CLOSE";
char D_800C9634[] = "WORLDOPEN";
char D_800C9640[] = "WORLD2OPEN";
char D_800C964C[] = "SAVEOPEN";
char D_800C9658[] = "SAVECLOSE";
char D_800C9664[] = "LOADOPEN";
char D_800C9670[] = "LOADCLOSE";
char D_800C967C[] = "SCREENPOSSTART";
char D_800C968C[] = "SCREENPOSCLOSE";
char D_800C969C[] = "SOUNDCLOSE";
char D_800C96A8[] = "TIMEATTACKOPEN";
char D_800C96B8[] = "TIMEATTACKCLOSE";
char D_800C96C8[] = "SC.500OPEN";
char D_800C96D4[] = "SC.DRAGOPEN";
char D_800C96E0[] = "SC.250OPEN";
char D_800C96EC[] = "SC.FREESTYLEOPEN";
char D_800C9700[] = "SC.TRAFFICOPEN";
char D_800C9710[] = "SC.TRIALOPEN";
char D_800C9720[] = "SC.DRAG2OPEN";
char D_800C9730[] = "SC.TRAFFIC2OPEN";
char D_800C9740[] = "SC.TRIAL2OPEN";
SceneHook gMenuHooks[] = {
    HOOK70(D_800C9500, MenuDragsterOpen),
    HOOK70(D_800C9510, MenuTrialOpen),
    HOOK70(D_800C951C, MenuTrafficOpen),
    HOOK70(D_800C9528, MenuSrChampPreOpen),
    HOOK70(D_800C9538, MenuSrSinglePreOpen),
    HOOK70(D_800C9548, MenuLectureOpen),
    HOOK70(D_800C9554, MenuLectureClose),
    HOOK70(D_800C9564, MenuStandOpen),
    HOOK70(D_800C9570, MenuStandClose),
    HOOK70(D_800C9564, MenuStandOpen),
    HOOK70(D_800C9570, MenuStandClose),
    HOOK70(D_800C957C, func_8009A888),
    HOOK70(D_800C9588, func_8009A93C),
    HOOK70(D_800C9594, MenuBdVitesseOpen),
    HOOK70(D_800C95A4, MenuBdVitesseClose),
    HOOK70(D_800C95B4, func_8009A61C),
    HOOK70(D_800C95C8, func_8009A764),
    HOOK70(D_800C95DC, MenuFirstPageOpen),
    HOOK70(D_800C95E8, MenuFirstPageClose),
    HOOK70(D_800C95F8, MenuStartStart),
    HOOK70(D_800C9604, MenuMotosOpen),
    HOOK70(D_800C9610, MenuMotosClose),
    HOOK70(D_800C961C, MenuMotosOpen),
    HOOK70(D_800C9628, MenuMotosClose),
    HOOK70(D_800C9634, MenuWorldOpen),
    HOOK70(D_800C9640, MenuWorldOpen),
    HOOK70(D_800C964C, MenuSaveOpen),
    HOOK70(D_800C9658, MenuSaveClose),
    HOOK70(D_800C9664, MenuLoadOpen),
    HOOK70(D_800C9670, MenuLoadClose),
    HOOK70(D_800C967C, MenuScreenPosStart),
    HOOK70(D_800C968C, MenuScreenPosClose),
    HOOK70(D_800C969C, MenuSoundClose),
    HOOK70(D_800C96A8, MenuTimeAttackOpen),
    HOOK70(D_800C96B8, MenuTimeAttackClose),
    HOOK70(D_800C96C8, MenuScOpen),
    HOOK70(D_800C96D4, MenuScOpen),
    HOOK70(D_800C96E0, MenuScOpen),
    HOOK70(D_800C96EC, MenuScOpen),
    HOOK70(D_800C9700, MenuScOpen),
    HOOK70(D_800C9710, MenuScOpen),
    HOOK70(D_800C9720, MenuScOpen),
    HOOK70(D_800C9730, MenuScOpen),
    HOOK70(D_800C9740, MenuScOpen),
};

char D_800C98B0[] = "PIGNON";
char D_800C98B8[] = "CLEAR";
char D_800C98C0[] = "PitsYes";
char D_800C98C8[] = "PitsNo";
char D_800C98D0[] = "VIB";
char D_800C98D4[] = "CLEARCHAMP";
char D_800C98E0[] = "SNDCB";
char D_800C98E8[] = "SNDMASTERCB";
SceneAction gMenuActions[] = {
    ACTION70(D_800C98B0, MenuActionPignon),
    ACTION70(D_800C98B8, MenuActionClear),
    ACTION70(D_800C98C0, MenuActionPitsYes),
    ACTION70(D_800C98C8, MenuActionPitsNo),
    ACTION70(D_800C98D0, func_8009A740),
    ACTION70(D_800C98D4, MenuActionClearChamp),
    ACTION70(D_800C98E0, MenuActionSndCb),
    ACTION70(D_800C98E8, MenuActionSndMasterCb),
};

SceneNamed gMenuCallbacks[] = {
    NAMED70("SRCHAMPDISP", MenuSrDisp),
    NAMED70("SRSINGLEDISP", MenuSrDisp),
    NAMED70("LECTUREHANDLE", MenuLectureHandle),
    NAMED70("STANDHANDLE", MenuStandHandle),
    NAMED70("CURVEDRAW", func_8009AA2C),
    NAMED70("BDVITESSEDRAW", MenuBdVitesseDraw),
    NAMED70("BDVITESSEHANDLE", MenuBdVitesseHandle),
    NAMED70("CONFIGURATIONHANDLE", func_8009A84C),
    NAMED70("1ERPAGEDISP", MenuFirstPageDisp),
    NAMED70("WORLDENDDRAW", MenuWorldEndDraw),
    NAMED70("WORLD2ENDDRAW", MenuWorldEndDraw),
    NAMED70("WORLDDISP", MenuWorldDisp),
    NAMED70("MOTOSHANDLE", MenuMotosHandle),
    NAMED70("MOTOSDRAW", MenuMotosDraw),
    NAMED70("MOTOS2HANDLE", MenuMotosHandle),
    NAMED70("MOTOS2DRAW", MenuMotosDraw),
    NAMED70("SAVEDRAW", MenuSaveDraw),
    NAMED70("SAVEHANDLE", MenuSaveHandle),
    NAMED70("LOADDRAW", MenuLoadDraw),
    NAMED70("LOADHANDLE", MenuLoadHandle),
    NAMED70("SOUNDHANDLE", MenuSoundHandle),
    NAMED70("STARTDRAW", MenuStartDraw),
    NAMED70("STARTHANDLE", MenuStartHandle),
};

// The option page's one-entry tables are 8 bytes, small data to GCC once
// defined, which moved OptionBindingsInit's address loads: it reads them
// through the unsized declarations below, as the original.
extern SceneHook gOptionHooks[];
extern SceneNamed gOptionCallbacks[], gOptionData[];

SceneHook gOptionHooks_def[] asm("gOptionHooks") = {
    HOOK70("OPTIONCLOSE", MenuOptionClose),
};

SceneAction gOptionActions[] = {
    ACTION70(D_800C98E0, MenuActionSndCb),
    ACTION70(D_800C98E8, MenuActionSndMasterCb),
};

SceneNamed gOptionCallbacks_def[] asm("gOptionCallbacks") = {
    NAMED70("OPTIONHANDLE", MenuOptionHandle),
};

SceneNamed gOptionData_def[] asm("gOptionData") = {
    {"", 0},
};
// clang-format on

void MenuBindingsInit(void) {
    SceneBindings *t = (SceneBindings *)__builtin_new(0x20);

    t->m_hooks = gMenuHooks;
    t->m_hookCount = 0x2C;
    t->m_actions = gMenuActions;
    t->m_actionCount = 8;
    t->m_callbacks = gMenuCallbacks;
    t->m_callbackCount = 0x17;
    t->m_data = gMenuData;
    t->m_dataCount = 0xF;
    gMenuBindings = t;
}

void OptionBindingsInit(void) {
    SceneBindings *t = (SceneBindings *)__builtin_new(0x20);

    t->m_hooks = gOptionHooks;
    t->m_hookCount = 1;
    t->m_actions = gOptionActions;
    t->m_actionCount = 2;
    t->m_callbacks = gOptionCallbacks;
    t->m_callbackCount = 1;
    t->m_data = gOptionData;
    t->m_dataCount = 1;
    gOptionBindings = t;
}

void MenuBindingsFree(void) {
    if (gMenuBindings) {
        __builtin_delete(gMenuBindings);
        gMenuBindings = 0;
    }
}

void OptionBindingsFree(void) {
    if (gOptionBindings) {
        __builtin_delete(gOptionBindings);
        gOptionBindings = 0;
    }
}

/* The settings' names and values, made by their first user. */
// One entry: cleared, set, copied in
#define ENTRY70(i, name, v) \
    memset(&e, 0, sizeof(e)); \
    e.m_name = name; \
    e.m_value = (void *)v; \
    d[i] = e

// The table through a pointer taken inside the if: with gMenuData[i] the
// address's low half came before the second memset and took its delay slot
void MenuDataStaticInit(void) {
    SceneNamed e;

    if (++gMenuDataRefs == 1) {
        SceneNamed *d = gMenuData;

        ENTRY70(0, "MOTOS", D_800C9C08);
        ENTRY70(1, "MOTOS2", D_800C9C0C);
        ENTRY70(2, "WORLD", D_800C9CEC);
        ENTRY70(3, "LOAD", D_800C9BF8);
        ENTRY70(4, "SAVE", D_800C9C18);
        ENTRY70(5, "CONFIGURATION", D_800C8DCC);
        ENTRY70(6, "BDVITESSE", D_800C92C4);
        ENTRY70(7, "CURVE", D_800C92C4);
        ENTRY70(8, "STAND", D_800C92C4);
        ENTRY70(9, "LECTURE", D_800C9BF8);
        ENTRY70(10, "SRCHAMP", D_800C9CEC);
        ENTRY70(11, "SRSINGLE", D_800C9CEC);
        ENTRY70(12, "DRAGSTER", D_800C9CEC);
        ENTRY70(13, "TRIAL", D_800C9CEC);
        ENTRY70(14, "TRAFFIC", D_800C9CEC);
    }
}

void CardStartupText(CardTask *o, int i) {
    o->m_5C->m_model = o->m_texts[i].m_text;
}

void CardStartupBegin(CardTask *o) {
    CardInit();
    CardSetGameOnly(1);
    CardTaskReset(o);
    CardStartupText(o, 0);
    o->m_running = 1;
}

void CardStartupEnd(CardTask *o) {
    CardQuit();
    CardTaskFree(o);
}

/* The demo's playback, each frame. */
int CardStartupUpdate(CardTask *o) {
    if (o->m_running) {
        o->m_result = CardUpdate(0, &o->m_progress);
        switch (o->m_state) {
        case 0:
            break;
        case 1:
            if (++o->m_timer > 800) {
                o->m_done = 0;
                o->m_running = 0;
                CardTaskReset(o);
            }
            if (CardState(0) == 0x12 && !o->m_failed) {
                CardRequestLoad(0, o->m_name, o->m_buffer, o->m_size);
                CardTaskReset(o);
                o->m_state = 2;
                CardStartupText(o, 5);
                CardTaskHideBox(o);
            }
            break;
        case 2:
            o->m_timer++;
            CardTaskShowBox(o);
            if (o->m_timer > 800) {
                o->m_done = 0;
                o->m_running = 0;
            }
            if (CardState(0) == 0x12 && o->m_result == 1) {
                o->m_done = 1;
                o->m_running = 0;
            }
            break;
        }
        switch (o->m_result) {
        case 2:
        case 4:
        case 7:
        case 11:
        case 14:
        case 15:
        case 17:
            o->m_done = 0;
            o->m_running = 0;
            o->m_failed = 1;
            break;
        }
    }
    return 0;
}

/* The memory card load task, each frame: its state (m_00) stepped by the
 * card's last result (m_08). */
void CardLoadUpdate(CardTask *o) {
    o->m_result = CardUpdate(0, &o->m_progress);
    switch (o->m_state) {
    case 0:
        break;
    case 1:
        if (CardState(0) == 0x12) {
            if ((u32)o->m_result >= 2 && o->m_result != 0x12) {
                o->m_state = 0;
            } else {
                CardTaskMessage(o, 9);
                CardTaskShowButtons(o);
                o->m_state = 4;
            }
        }
        break;
    case 4:
        if (*o->m_answer == 1) {
            CardTaskMessage(o, 5);
            CardRequestLoad(0, o->m_name, o->m_buffer, o->m_size);
            o->m_state = 2;
            CardTaskHideButtons(o);
            o->m_scene->m_flags |= 0x200;
        } else if (*o->m_answer == 2) {
            o->m_state = 0;
            CardTaskHideButtons(o);
            SceneBack(o->m_scene, 1);
        }
        break;
    case 2:
        if (CardState(0) == 0x12 && o->m_result == 1) {
            o->m_state = 19;
            o->m_timer = 0;
        }
        break;
    case 19:
        if (o->m_timer < 100) {
            o->m_timer++;
            CardTaskHideButtons(o);
            CardTaskMessage(o, 6);
        } else {
            SceneBack(o->m_scene, 1);
            o->m_done = 1;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 17:
        CardTaskHideButtons(o);
        CardTaskMessage(o, 7);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    }
    switch (o->m_result) {
    case 4:
    case 7:
    case 11:
    case 17:
        if (o->m_state == 2) {
            if (o->m_retries >= 6) {
                o->m_state = 17;
                CardCancel(0);
                o->m_timer++;
                CardTaskHideButtons(o);
                CardTaskMessage(o, 7);
                o->m_scene->m_flags &= ~0x200;
            } else {
                CardRequestLoad(0, o->m_name, o->m_buffer, o->m_size);
                o->m_retries++;
            }
        } else {
            CardTaskHideButtons(o);
            CardTaskMessage(o, 2);
            o->m_state = 0;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 14:
        CardTaskHideButtons(o);
        CardTaskMessage(o, 3);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 15:
        CardTaskHideButtons(o);
        CardTaskMessage(o, 4);
        o->m_state = 12;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 2:
        if (o->m_state == 2) {
            if (o->m_timer < 100) {
                o->m_timer++;
                CardTaskHideButtons(o);
                CardTaskMessage(o, 8);
            } else {
                SceneBack(o->m_scene, 1);
            }
        } else {
            CardCancel(0);
            o->m_state = 15;
            CardTaskHideButtons(o);
            CardTaskMessage(o, 1);
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 3:
        if (o->m_state != 12) {
            CardTaskReset(o);
        }
        break;
    }
}

void MenuLoadOpen(Scene *m) {
    CardTask *o = (CardTask *)m->m_page->m_data;

    CardInit();
    CardSetGameOnly(1);
    CardTaskInit(o, D_800C9BFC, 0, gGameStatePtr, 0x15AC);
    CardTaskReset(o);
}

void MenuLoadClose(Scene *m) {
    ScenePage *h;
    CardTask *o;
    GameSettings *d;
    Display *g;

    if (m->m_state == 1 || m->m_state == 4) {
        h = m->m_prev;
    } else {
        h = m->m_page;
    }
    o = (CardTask *)h->m_data;
    m->m_flags &= ~0x200;
    d = (GameSettings *)m->m_shared;
    if (o->m_done) {
        memcpy(gGameStatePtr, CardTaskData(o), 0x15AC);
        SceneSetState(m, (int *)&CardTaskData(o)->m_settings, 0x154, -1, 1, 1);
        m->m_light = 0x84;
        g = gDisplay;
        g->m_x = CardTaskData(o)->m_settings.m_screenX;
        g->m_y = CardTaskData(o)->m_settings.m_screenY;
        DisplayApplySettings(g);
        SoundSettingsApply(&d->m_sound);
    }
    d->m_114[8] = 3;
    CardTaskFree(o);
    CardQuit();
}

void MenuLoadHandle(Scene *m) {
    if (m->m_page->m_data) {
        CardLoadUpdate((CardTask *)m->m_page->m_data);
    }
}

void MenuLoadDraw(Scene *m) {
    if (m->m_page->m_data) {
        CardTaskDrawGauge((CardTask *)m->m_page->m_data);
    }
}

void MenuLectureHandle(Scene *m) {
    CardTask *o = (CardTask *)m->m_page->m_data;

    if (o && m->m_page != o->m_after) {
        CardStartupUpdate(o);
        if (!o->m_running && !D_800C9C04) {
            SceneSetPage(m, o->m_after, 0);
            D_800C9C04 = 1;
        }
    }
}

void *CardTaskInit(CardTask *o, char *a, int b, void *c, int n) {
    void *r;

    o->m_name = a;
    o->m_buffer = (u8 *)__builtin_vec_new(0x1FF0);
    memset(o->m_buffer, 0, 0x1FF0);
    r = memcpy(o->m_buffer + 0x400, c, n + 0x400);
    o->m_title = b;
    o->m_size = 0x1FF0;
    return r;
}

GameState *CardTaskData(CardTask *o) {
    return (GameState *)(o->m_buffer + 0x400);
}

void CardTaskFree(CardTask *o) {
    if (o->m_buffer) {
        __builtin_vec_delete(o->m_buffer);
        o->m_buffer = 0;
    }
}

void CardTaskReset(CardTask *o) {
    o->m_retries = 0;
    o->m_result = 0;
    o->m_progress = 0;
    o->m_timer = 0;
    o->m_done = 0;
    o->m_failed = 0;
    *o->m_answer = 0;
    o->m_state = 1;
    CardRequestCheck(0);
    CardTaskHideButtons(o);
    func_8009E164(o);
    CardTaskShowBox(o);
    o->m_message->m_model = o->m_texts[0].m_text;
}

void func_8009E164(CardTask *o) {
    *o->m_30 &= 0xFFF0FFFF;
    SceneSetButtonImage(o->m_scene);
}

void CardTaskShowButtons(CardTask *o) {
    o->m_buttons[0]->m_object->m_flags |= 2;
    o->m_buttons[1]->m_object->m_flags |= 2;
    *(int *)o->m_buttons[0] = (*(int *)o->m_buttons[0] & 0xFFF0FFFF) | 0x10000;
    *(int *)o->m_buttons[1] = (*(int *)o->m_buttons[1] & 0xFFF0FFFF) | 0x10000;
    SceneSetButtonImage(o->m_scene);
    *o->m_answer = 0;
}

void CardTaskHideButtons(CardTask *o) {
    o->m_buttons[0]->m_object->m_flags &= ~2;
    o->m_buttons[1]->m_object->m_flags &= ~2;
    *(int *)o->m_buttons[0] &= 0xFFF0FFFF;
    *(int *)o->m_buttons[1] &= 0xFFF0FFFF;
    SceneSetButtonImage(o->m_scene);
}

void CardTaskHideBox(CardTask *o) {
    o->m_box->m_flags &= ~2;
}

void CardTaskShowBox(CardTask *o) {
    o->m_box->m_flags |= 2;
}

void CardTaskMessage(CardTask *o, int i) {
    CardTaskShowBox(o);
    o->m_message->m_model = o->m_texts[i].m_text;
}

void CardTaskDrawGauge(CardTask *o) {
    CardDrawGauge(o, 0x29, 0xBE, o->m_progress * 430 / 1000);
}

// A draw mode packet: its tag and the mode word
static inline u_long *DrawMode70(u_long *p) {
    p[0] = 0x01000000;
    p[1] = 0xE1000220;
    return p;
}

// Each draw mode is set just past its primitive through d, a copy of the reloaded packet pointer
// stepped in place, and the next packet's pointer is stepped from a copy r of d (addu $a1, $v1,
// $zero; addiu $v1, $a1, 8): func_8009AA2C's pattern, d pinned to $v1, r a plain local behind
// OPAQUE (so it isn't folded into d), the step behind OPAQUE (see "A copy and a step from it" in
// the techniques); the second step goes into q ($a0), the bar's pointer, and each arm's draw mode
// is copied into j ($v0) for the step at the join (as chunk_57's func_80084E1C). The next tag is
// stored through a plain pointer (*t) so the line's link reads gPacketNext again; the last draw
// mode reads it through a volatile lvalue (the original loads it again right after the store),
// and the DELAY_SLOT_BARRIER keeps its constant after that store; its link as ADD_PRIM_E and the
// last step without a do-while put the epilogue's restores before the step, as the original's.
// Nothing may be pinned to $a1: the call's 0 argument into $a1 must stay raised in sched1.
/* A gauge: its frame, a tick, and the fill up to w (of 0x1AE). */
void CardDrawGauge(CardTask *o, int x, int y, int w) {
    Display *g = gDisplay;
    u_long *p;

    {
        // The method pinned to $v0: q and j set $a0 and $v0 more than once, so neither the this
        // adjustment into $a0 nor the method's load is raised in sched1, and the load (priority 3)
        // goes above the adjustment (4). The display is then live over the load and takes $t0.
        register void (*f)(void *, int) asm("$2") = (void (*)(void *, int))g->m_vt[14].m_func;

        f((char *)g + g->m_vt[14].m_delta, 0);
    }
    {
        // The first packet in a block-local pointer: local alloc gives it $a0 before x's low half
        // (p, which lives on to the tail, was a global left with $a1).
        u_long *s = (u_long *)gPacketNext;

        s[0] = 0x06000000;
        s[6] = 0x55555555;
        s[1] = 0x4E808000;
        s[2] = XY(x, y - 7);
        s[3] = XY(x + 0x1AE, y - 7);
        s[4] = XY(x + 0x1AE, y + 5);
        s[5] = XY(x, y + 5);
    }
    ADD_PRIM(gOt + 1, gPacketNext);
    // The do-while's loop note makes the insn after it a barrier in both schedulers. On this
    // empty asm rather than on d's load, 0xE1000220's lui/ori can go above d's copy; it clobbers
    // $v1 (d's, set next), so the link's temporaries still skip $v1 as with d's load there.
    CLOBBER_REG("$3");
    {
        register u_long *d asm("$3");
        u_long *r;
        u_long m; // the line's mode word

        d = (u_long *)gPacketNext;
        d[7] = 0x01000000;
        d += 7;
        d[1] = 0xE1000220;
        {
            u_long *ot = gOt + 1;

            gPacketNext = (u8 *)d;
            ADD_PRIM_E(ot, gPacketNext);
        }
        // The original has lui m, r's copy, ori m. m's halves split by an OPAQUE give the ori a
        // luid of its own between r's copy and the step; r set twice (two OPAQUEs) isn't raised in
        // sched1, so it stays in source order. m's life starts next to the link and r's two insns
        // later, so the link's temporaries skip $a0/$a1 for the original's $a3/$a2; m's three
        // OPAQUEs give it the higher priority, so it takes $a0 before r.
        m = 0x42000000;
        OPAQUE(m);
        r = d;
        OPAQUE(r);
        OPAQUE(r);
        OPAQUE(m);
        OPAQUE(m);
        m |= 0x8000;
        d = r + 2;
        OPAQUE(d);
        gPacketNext = (u8 *)d;
        {
            u_long *t = r + 2;

            *t = 0x03000000;
        }
        d[1] = m;
        d[2] = XY(x, y - 7);
        d[3] = XY(x, y + 5);
        ADD_PRIM(gOt + 1, gPacketNext);
    }
    {
        register u_long *d asm("$3");
        u_long *r;
        register u_long *q asm("$4");
        register u_long *j asm("$2");

        d = (u_long *)gPacketNext;
        d[4] = 0x01000000;
        d += 4;
        d[1] = 0xE1000220;
        {
            u_long *ot = gOt + 1;

            gPacketNext = (u8 *)d;
            ADD_PRIM(ot, gPacketNext);
        }
        r = d;
        OPAQUE(r);
        q = r + 2;
        OPAQUE(q);
        gPacketNext = (u8 *)q;
        if (w < 0x1AE) {
            {
                u_long *t = r + 2;

                *t = 0x05000000;
            }
            q[1] = 0x2A000040;
            q[2] = XY(x, y - 7);
            q[3] = XY(x + w, y - 7);
            q[4] = XY(x, y + 5);
            q[5] = XY(x + w, y + 5);
            ADD_PRIM(gOt + 1, gPacketNext);
            q = (u_long *)gPacketNext;
            q[6] = 0x01000000;
            q += 6;
            q[1] = 0xE1000220;
            {
                u_long *ot = gOt + 1;

                gPacketNext = (u8 *)q;
                ADD_PRIM(ot, gPacketNext);
            }
            j = q;
        } else {
            {
                u_long *t = r + 2;

                *t = 0x05000000;
            }
            q[1] = 0x2A002000;
            q[2] = XY(x, y - 7);
            q[3] = XY(x + w, y - 7);
            q[4] = XY(x, y + 5);
            q[5] = XY(x + w, y + 5);
            ADD_PRIM(gOt + 1, gPacketNext);
            q = (u_long *)gPacketNext;
            q[6] = 0x01000000;
            q += 6;
            q[1] = 0xE1000220;
            {
                u_long *ot = gOt + 1;

                gPacketNext = (u8 *)q;
                ADD_PRIM(ot, gPacketNext);
            }
            j = q;
        }
        gPacketNext = (u8 *)(j + 2);
    }
    DELAY_SLOT_BARRIER();
    p = *(u_long *volatile *)&gPacketNext;
    p[0] = 0x01000000;
    p[1] = 0xE1000220;
    {
        int z = 1;
        int n = gOtBuffer->m_len;

        if (z >= n) {
            z = n - 1;
        }
        ADD_PRIM_E(gOt + z, gPacketNext);
    }
    gPacketNext += 8;
}

void MenuMotosDraw(void) {
}

/* The selected entry's four digits shown; returns its index. */
int MotosUpdate(Scene *m, ScenePage *h) {
    GameSettings *d;
    Sel70 *q;
    Page70 *p;
    int k;
    int j;
    int r;
    Dig70 **e;

    if (strnicmp(h->m_name, D_800C9C10, 5)) {
        return -1;
    }
    d = (GameSettings *)m->m_shared;
    q = (Sel70 *)(m->m_varBuf + 8);
    p = (Page70 *)h->m_data;
    k = d->m_14[d->m_08];
    j = p->m_0C->m_28[k];
    r = WidgetSelected(p->m_2C);
    q->m_0C = r;
    q->m_10 = p->m_10->m_28[k];
    e = p->m_14;
    e += q->m_10 * (d->m_28[d->m_08][j] + 1);
    p->m_78[0]->m_letters[0] = (*e)->m_28[r * 4] + '0';
    p->m_78[0]->m_letters[1] = 0;
    p->m_78[1]->m_letters[0] = (*e)->m_28[r * 4 + 0x20] + '0';
    p->m_78[1]->m_letters[1] = 0;
    p->m_78[2]->m_letters[0] = (*e)->m_28[r * 4 + 0x40] + '0';
    p->m_78[2]->m_letters[1] = 0;
    p->m_78[3]->m_letters[0] = (*e)->m_28[r * 4 + 0x60] + '0';
    p->m_78[3]->m_letters[1] = 0;
    return j + d->m_28[d->m_08][j] * 2;
}

void MenuMotosHandle(Scene *m) {
    MotosUpdate(m, m->m_page);
}

// The two do { } while (0) weigh their values as in a loop (GCC 2's reference
// counts; tools/sweep.py finds): the image's read puts the page in $s0 and the
// result in $s1, the second y's read gives d and its field $a2 and $a3 (as
// plain statements, in any order, 2 off or more). In the loop, one cell
// pointer for both rows (a, set again for the second) gives the original's
// $v1 for both and the index $a0; through p->m_34[i]->m_38 directly they took
// $a2/$a1/$a0.
void MenuMotosOpen(Scene *m) {
    GameSettings *d = (GameSettings *)m->m_shared;
    Sel70 *q = (Sel70 *)(m->m_varBuf + 8);
    ScenePage *h = m->m_page;
    Page70 *p = (Page70 *)h->m_data;
    int y = d->m_D0[0];
    int r;
    int i;
    CobjetText *l;
    u16 v;
    Rect70 rc;
    Pic70 *pic;
    Img70 *img;
    Rect70 *pr;

    if (d->m_08 == 1) {
        if (q->m_08 == d->m_08) {
            l = p->m_74;
            v = p->m_00;
        } else {
            l = p->m_74;
            v = p->m_04;
            do {
                y = d->m_D0[1];
            } while (0);
        }
    } else {
        l = p->m_74;
        v = p->m_08;
    }
    l->m_model = v;
    r = MotosUpdate(m, h);
    if (r < 0) {
        return;
    }
    WidgetSetSelected(p->m_2C, y);
    pic = p->m_30;
    do {
        img = pic->m_20;
    } while (0);
    pr = &rc;
    pr->x = 0;
    pr->y = y << 9;
    pr->w = 0;
    *img->m_18 = rc;
    rc.y--;
    pic->m_7C = rc;
    for (i = 0; i < 8; i++) {
        Cell70 *a = p->m_34[i];

        *a->m_38 = p->m_88[r].m_text;
        a = p->m_54[i];
        *a->m_38 = p->m_8C[r * 8 + i].m_text;
    }
}

void MenuMotosClose(Scene *m, int a) {
    Sub70 *p = (Sub70 *)((u8 *)m->m_varSaved + 8);

    if (!a) {
        p->m_08 = 1;
    }
}

/* The memory card task, each frame: its state (m_00) stepped by the card's
 * last result (m_08). */
void CardSaveUpdate(CardTask *o) {
    o->m_result = CardUpdate(0, &o->m_progress);
    switch (o->m_state) {
    case 0:
        break;
    case 1:
        if (CardState(0) == 0x12) {
            if (o->m_result == 14) {
                if (CardFreeSpace(0) >= 0x2000) {
                    CardTaskMessage(o, 17);
                    CardTaskShowButtons(o);
                    o->m_state = 5;
                } else {
                    CardTaskMessage(o, 15);
                    o->m_state = 0;
                }
            } else {
                CardTaskMessage(o, 6);
                CardTaskShowButtons(o);
                o->m_state = 6;
            }
        }
        break;
    case 7:
        if (*o->m_answer == 1) {
            CardTaskMessage(o, 7);
            o->m_state = 9;
            CardTaskHideButtons(o);
            o->m_scene->m_flags |= 0x200;
        } else if (*o->m_answer == 2) {
            o->m_state = 0;
            CardTaskHideButtons(o);
            SceneBack(o->m_scene, 1);
        }
        break;
    case 6:
        if (*o->m_answer == 1) {
            CardErase(0, o->m_name);
        }
    case 5:
        if (*o->m_answer == 1) {
            CardTaskMessage(o, 11);
            CardRequestSave(0, o->m_name, (char *)o->m_title, o->m_buffer, o->m_size);
            o->m_state = 3;
            CardTaskHideButtons(o);
            o->m_scene->m_flags |= 0x200;
        } else if (*o->m_answer == 2) {
            o->m_state = 0;
            CardTaskHideButtons(o);
            SceneBack(o->m_scene, 1);
        }
        break;
    case 9:
        o->m_state = 10;
        break;
    case 10:
        o->m_state = 8;
        break;
    case 8:
        CardRequestFormat(0);
        o->m_state = 13;
        o->m_timer = 0;
        break;
    case 13:
        switch (o->m_result) {
        case 0:
            break;
        case 1:
            o->m_state = 21;
            break;
        }
        break;
    case 21:
        if (o->m_timer < 100) {
            o->m_timer++;
            CardTaskHideButtons(o);
            CardTaskMessage(o, 8);
        } else {
            CardTaskMessage(o, 11);
            CardRequestSave(0, o->m_name, (char *)o->m_title, o->m_buffer, o->m_size);
            o->m_state = 3;
            CardTaskHideButtons(o);
            o->m_timer = 0;
        }
        break;
    case 3:
        if (CardState(0) == 0x12 && o->m_result == 1) {
            o->m_state = 20;
            o->m_timer = 0;
        }
        break;
    case 20:
        if (o->m_timer < 100) {
            o->m_timer++;
            CardTaskHideButtons(o);
            CardTaskMessage(o, 12);
        } else {
            SceneBack(o->m_scene, 1);
            o->m_done = 1;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 18:
        CardTaskMessage(o, 13);
        CardTaskHideButtons(o);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    }
    switch (o->m_result) {
    case 9:
        printf(D_800C9C1C);
        CardTaskHideButtons(o);
        CardTaskMessage(o, 13);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 16:
        printf(D_800C9C2C);
        CardTaskHideButtons(o);
        CardTaskMessage(o, 9);
        o->m_state = 0;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 7:
        if (o->m_result == 7) {
            printf(D_800C9C3C);
        }
    case 8:
        if (o->m_result == 8) {
            printf(D_800C9C48);
        }
    case 11:
        if (o->m_result == 11) {
            printf(D_800C9C54);
        }
    case 4:
        if (o->m_result == 4) {
            printf(D_800C9C60);
        }
        if (o->m_state == 13) {
            printf(D_800C9C70, o->m_timer);
            if (o->m_timer < 100) {
                o->m_timer++;
                CardTaskHideButtons(o);
                CardTaskMessage(o, 9);
            } else {
                CardTaskReset(o);
                o->m_timer = 0;
            }
        } else if (o->m_state == 3) {
            printf(D_800C9C84);
            if (o->m_retries >= 6) {
                o->m_state = 18;
                CardCancel(0);
                o->m_timer++;
                CardTaskHideButtons(o);
                CardTaskMessage(o, 13);
                o->m_scene->m_flags &= ~0x200;
            } else {
                CardRequestSave(0, o->m_name, (char *)o->m_title, o->m_buffer, o->m_size);
                o->m_retries++;
            }
        } else {
            CardTaskHideButtons(o);
            CardTaskMessage(o, 13);
            o->m_state = 0;
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 15:
        printf(D_800C9C90);
        CardTaskShowButtons(o);
        CardTaskMessage(o, 5);
        o->m_state = 7;
        o->m_scene->m_flags &= ~0x200;
        break;
    case 2:
        printf(D_800C9CA4, o->m_state);
        if ((u32)(o->m_state - 13) < 2) {
            printf(D_800C9CB4, o->m_timer);
            o->m_state = 14;
            if (o->m_timer < 100) {
                o->m_timer++;
                CardTaskHideButtons(o);
                CardTaskMessage(o, 10);
            } else {
                CardTaskReset(o);
                o->m_timer = 0;
            }
        } else if (o->m_state == 3) {
            printf(D_800C9CC8, 3);
            CardTaskHideButtons(o);
            CardTaskMessage(o, 14);
            o->m_scene->m_flags &= ~0x200;
        } else {
            CardCancel(0);
            o->m_state = 15;
            CardTaskHideButtons(o);
            CardTaskMessage(o, 1);
            o->m_scene->m_flags &= ~0x200;
        }
        break;
    case 3:
        if (o->m_state != 7) {
            CardTaskReset(o);
        }
        break;
    }
}

/* The rest of the file's .data (0x800C9BF8): the card pages' words (chunk_27
 * reads them too) with the card file's name and the bikes' page prefix, and
 * the card task's messages, all declared above. */
int D_800C9BF8 = 0;
char D_800C9BFC[] = "MRWT";
int D_800C9C04 = 0;
int D_800C9C08 = 0;
int D_800C9C0C = 0;
char D_800C9C10[] = "MOTOS";
int D_800C9C18 = 0;
char D_800C9C1C[] = "MCE_SAVEERROR\n";
char D_800C9C2C[] = "MCE_FORMATERR\n";
char D_800C9C3C[] = "MCE_OPEN\n";
char D_800C9C48[] = "MCE_CREATE\n";
char D_800C9C54[] = "MCE_CLOSE\n";
char D_800C9C60[] = "MCE_FAILURE\n";
char D_800C9C70[] = "CARDWFORMAT F (%d)\n";
char D_800C9C84[] = "CARDSAVE\n";
char D_800C9C90[] = "MCE_NOTFORMATED\n";
char D_800C9CA4[] = "MCE_NOCARD(%d)\n";
char D_800C9CB4[] = "CARDWFORMAT (%d)\n";
char D_800C9CC8[] = "MCE_CARDWS(%d)\n";
