#include "common.h"
#include "langimg/font.h"
#include "langimg/mr3.h"
#include "langimg/scene.h"
#include "langimg/menupages.h"
#include "langimg/module.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
/* The scene's script bindings and CModule, the modules' base (module.h): one
 * file of the original, ending with CModule's vtable. The game menu's module
 * that followed it is chunk_24's (docs/data_map.md;
 * docs/matching/issue-24-langimg-chunk23.md). */

extern "C" {
#define VCALL(o, i) ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))

extern int D_800CAE6C;
void SfxPlay(int a, int b);
void __builtin_delete(void *p);

extern char gEndMenuName[]; // chunk_21's
int func_8003FEE4(CModuleGameMenu *o);
int func_8003FEEC(CModuleGameMenu *o);
int func_8003FEF4(CModuleGameMenu *o);
int func_8003FF24(CModuleGameMenu *o);
int func_8003FF2C(CModuleGameMenu *o);
int func_8003FF34(CModuleGameMenu *o);
int func_8003FF3C(CModuleGameMenu *o);
int func_8003FF44(CModuleGameMenu *o);
int func_8003FF68(CModuleGameMenu *o);
void func_8003FEFC(CModuleGameMenu *o);
void func_8003FF04(CModuleGameMenu *o);
void func_8003FF0C(CModuleGameMenu *o);
void func_8003FF4C(CModuleGameMenu *o);
int func_8003FF14(CModuleGameMenu *o);
int func_8003FF1C(CModuleGameMenu *o);
int func_8003FF54(CModuleGameMenu *o);
}

void func_8003F6B8(Scene *s) {
    int i;

    for (i = 0; i < s->m_pageCount; i++) {
        CobjetListFindTops(s->m_pages[i].m_objects);
        CobjetListResolveTextures((CobjetList *)s->m_pages[i].m_objects);
    }
}

// The handler named so, or 0
static inline ScriptFn *Find23(ScriptVars *t, const char *name) {
    ScriptFn *r = 0;

    if (t->m_fns) {
        int i;

        for (i = 0; i < t->m_fnCount; i++) {
            int n = strlen(t->m_fns[i].m_name);

            if (n && !strnicmp(name, t->m_fns[i].m_name, n)) {
                r = &t->m_fns[i];
                break;
            }
        }
    }
    return r;
}

/* Eight of the script's handlers, found by name, given their functions and
 * the scene; then func_8003F6B8 on the items, SceneBindPages, chunk_22's
 * SceneKeysInit and SceneSetLayer with two of the view's values. */
void SceneBindScript(Scene *s) {
    ScriptFn *h;

    h = Find23(&s->m_vars, "PageDLInt");
    h->m_fn = (int (*)(void *, int *, int))ScriptPageDLInt;
    h->m_ctx = s;
    h = Find23(&s->m_vars, "if");
    h->m_fn = (int (*)(void *, int *, int))ScriptIf;
    h->m_ctx = s;
    h = Find23(&s->m_vars, "ChangePage");
    h->m_fn = (int (*)(void *, int *, int))ScriptChangePage;
    h->m_ctx = s;
    h = Find23(&s->m_vars, "CondChangePage");
    h->m_fn = (int (*)(void *, int *, int))ScriptCondChangePage;
    h->m_ctx = s;
    h = Find23(&s->m_vars, "GoBackPage");
    h->m_fn = (int (*)(void *, int *, int))ScriptGoBackPage;
    h->m_ctx = s;
    h = Find23(&s->m_vars, gEndMenuName);
    h->m_fn = (int (*)(void *, int *, int))ScriptEndMenu;
    h->m_ctx = s;
    h = Find23(&s->m_vars, "PlaySnd");
    h->m_fn = (int (*)(void *, int *, int))ScriptPlaySnd;
    h->m_ctx = s;
    h = Find23(&s->m_vars, "CondPlaySnd");
    h->m_fn = (int (*)(void *, int *, int))ScriptCondPlaySnd;
    h->m_ctx = s;
    func_8003F6B8(s);
    SceneBindPages(s);
    SceneKeysInit(s);
    SceneSetLayer(s, s->m_page->m_layer, s->m_page->m_layerSet);
}

/* A sound from the first table by j, or from the second by i when j is -1, played unless -1. */
void ScenePlaySound(Scene *o, int i, int j) {
    int *a = o->m_sounds;
    int *b;
    int s;

    if (!a || !(b = o->m_eventSounds)) {
        return;
    }
    int none = -1;
    if (j == none) {
        s = b[i];
    } else if (j) {
        s = a[j];
    } else {
        return;
    }
    // A workaround: the do { } while (0) counts as a loop for the register priorities, and
    // puts -1 in $v1 and the first table in $a3 as in the original (the permuter's find).
    do {
        if (s != none) {
            SfxPlay(s, 0x7F);
        }
    } while (0);
}

/* The constructor (its vtable gCModuleVtable). */
CModule *CModuleInit(CModule *o) {
    o->m_vtable = gCModuleVtable;
    o->m_04 = o->m_kind = *(int *)o = 0;
    o->m_life = -1;
    o->m_display = -1;
    o->m_60 = 0;
    o->m_64 = 0;
    o->m_f.m_b7 = 1;
    CModuleSetName(o, "CModule");
    return o;
}

void CModuleDelete(CModule *o, int flags) {
    o->m_vtable = gCModuleVtable;
    if (flags & 1) {
        __builtin_delete(o);
    }
}

int CModuleCreate(CModule *o) {
    o->m_start = D_800CAE6C;
    o->m_f.m_b7 = 1;
    return 1;
}

int CModuleStart(CModule *o, int a) {
    return 1;
}

void CModuleDestroy(CModule *o) {
}

/* Starts state s, if idle and it exists: the virtual call 18. */
int CModuleSetDisplay(CModule *o, int s) {
    int r = 0;

    if (o->m_display == -1 && s >= 0 && s < 1 && gDisplayTable.m_items[s]) {
        o->m_display = s;
        r = VCALL(o, 18);
    }
    return r;
}

/* Stops the state: the virtual call 19. */
int CModuleClearDisplay(CModule *o) {
    VCALL(o, 19);
    o->m_display = -1;
    return 1;
}

int CModuleDisplayOff(CModule *o) {
    o->m_display = -1;
    return 1;
}

void CModuleSetName(CModule *o, const char *name) {
    strncpy(o->m_name, name, 0x3F);
    o->m_name[0x3F] = 0;
}

void CModuleSetActive(CModule *o, int on) {
    o->m_f.m_active = on;
}

/* Marks the object used, and numbers it. */
void func_8003FE78(CModule *o, int on) {
    if (on) {
        o->m_f.m_b4 = 1;
        o->m_f.m_b5 = on;
        o->m_id = D_800CAE60++;
    }
}

void CModuleSetVisible(CModule *o, int on) {
    o->m_f.m_visible = on;
}

int func_8003FEE4(CModuleGameMenu *o) {
    return 1;
}

int func_8003FEEC(CModuleGameMenu *o) {
    return 1;
}

int func_8003FEF4(CModuleGameMenu *o) {
    return 1;
}

void func_8003FEFC(CModuleGameMenu *o) {
}

void func_8003FF04(CModuleGameMenu *o) {
}

void func_8003FF0C(CModuleGameMenu *o) {
}

int func_8003FF14(CModuleGameMenu *o) {
    return 0;
}

int func_8003FF1C(CModuleGameMenu *o) {
    return 0;
}

int func_8003FF24(CModuleGameMenu *o) {
    return 1;
}

int func_8003FF2C(CModuleGameMenu *o) {
    return 1;
}

int func_8003FF34(CModuleGameMenu *o) {
    return 1;
}

int func_8003FF3C(CModuleGameMenu *o) {
    return 1;
}

int func_8003FF44(CModuleGameMenu *o) {
    return 1;
}

void func_8003FF4C(CModuleGameMenu *o) {
}

int func_8003FF54(CModuleGameMenu *o) {
    o->m_04++;
    return 1;
}

int func_8003FF68(CModuleGameMenu *o) {
    return 1;
}

/* CModule's vtable, at the end of its file's data: the original file ends
   here (GCC 2 writes a file's vtables after its other data). From
   func_8003FF70 on, the game menu's functions are another file's: chunk_24. */
// clang-format off
#define VT23(fn) {0, 0, (int (*)(void *))fn}
ModuleVtEntry gCModuleVtable[25] = {
    {0, 0, 0},
    VT23(CModuleDelete),
    VT23(CModuleCreate),
    VT23(CModuleStart),
    VT23(func_8003FF68),
    VT23(func_8003FF54),
    VT23(func_8003FF4C),
    VT23(CModuleDestroy),
    VT23(func_8003FF44),
    VT23(func_8003FF3C),
    VT23(func_8003FF34),
    VT23(func_8003FF2C),
    VT23(func_8003FF24),
    VT23(func_8003FF1C),
    VT23(func_8003FF14),
    VT23(func_8003FF0C),
    VT23(func_8003FF04),
    VT23(func_8003FEFC),
    VT23(func_8003FEF4),
    VT23(CModuleDisplayOff),
    VT23(func_8003FEEC),
    VT23(func_8003FEE4),
    VT23(CModuleSetActive),
    VT23(CModuleSetVisible),
    VT23(func_8003FE78),
};
#undef VT23
// clang-format on
