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

/* CModule, the modules' base (module.h), and the game menu's module on it,
 * written as plain functions on a struct
 * (docs/matching/issue-24-langimg-chunk23.md). */

extern "C" {
// A GCC 2 vtable entry
struct VtEntry {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

// What an entry plays
struct EntryData {
    int m_00;
    int m_04;
    union {
        short m_08;
        u8 m_len; // 0x08: a text's room
    };
    char *m_text; // 0x0C
};

// An entry found by name in an object list
struct NamedEntry {
    int m_00;
    unsigned m_flags : 11; // 0x04
    int m_08;
    int m_0C;
    EntryData *m_10;
};

// What holds an object list at 0x38
struct Holder {
    u8 m_00[0x38];
    CobjetList *m_38;
};

// An event: its kind, its scene
struct SceneEvent {
    int m_00;
    Scene *m_scene;
};

// The sounds by index (12 bytes each)
struct SoundSlot {
    int m_00;
    int m_04;
    int m_08;
};
extern SoundSlot *D_800C9EE4;

#define VCALL(o, i) ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))
// The same, for a method whose result isn't used (declared void: its function pointer and vtable take the other
// registers, CModuleGameMenuFrame)
#define VCALL1V(o, i, a) \
    (((void (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

extern int D_800CAE6C;
void SfxPlay(int a, int b);
void __builtin_delete(void *p);

extern char gEndMenuName[]; // chunk_21's
int CModuleGameMenuDisplayOff(CModuleGameMenu *o);
void func_8004047C(CModuleGameMenu *o, Holder *h, const char *name);
void func_8004041C(CModuleGameMenu *o, Holder *h, const char *name);
void CModuleGameMenuStop(CModuleGameMenu *o);
void func_80040034(CModuleGameMenu *o, int a);
void func_800402D0(CModuleGameMenu *o, Holder *h, const char *name, int x);
NamedEntry *func_80040178(CModuleGameMenu *o, Holder *h, const char *name, int x, ...);
int CModuleGameMenuDisplayOn(CModuleGameMenu *o);
NamedEntry *func_80040234(CModuleGameMenu *o, Holder *h, NamedEntry *e, int x);
void CModuleGameMenuDestroy(CModuleGameMenu *o);
void func_8003FF70(SceneEvent *ev, int a, SceneEvent *b);
NamedEntry *func_80040344(CModuleGameMenu *o, Holder *h, const char *name, unsigned int k);
int Mr3Text(CModuleMr3 *w, int x);
void __builtin_vec_delete(void *p);

// Seven words copied into a stage's m_varBuf + 0x40
struct Seven {
    int m_00[7];
};
extern int gGameSound; // a Seven, declared small so its address is one la

// The race's settings
struct Config {
    u8 m_00[0x40];
    int m_40, m_44, m_48, m_4C, m_50;
    u8 m_54[0x94];
    int m_E8[9]; // 0xE8
};
extern Config D_800CC030;
extern int gGameSettings;
extern int D_800C4938, D_800CBE90, D_800CBE94;
extern char D_800CAB78[]; // a text buffer of 64
extern char D_800CAB78_la __asm__("D_800CAB78");
extern char D_800CABB7;   // its last byte
extern char D_800C4F78[]; // what a text too long becomes
extern char D_800C4FC8[], D_800C4FD4[];
int CModuleGameMenuInitScene(CModuleGameMenu *o, int *a);
int CModuleGameMenuStart(CModuleGameMenu *o, int a);
// module.h's CModuleKeepStart declared int: with void, CModuleGameMenuStart's first loads took other
// registers
int CModuleKeepStartI(CModuleGameMenu *o, int a) asm("CModuleKeepStart");
void *__builtin_vec_new(unsigned int n);
void func_800405A0(CModuleGameMenu *o);
void func_80040B04(CModuleGameMenu *o);
int func_800955C4(int a, const char *name);
extern int D_800C54B8[]; // unsized, so its address is split as the original
extern char D_800C4FB8[];
extern char D_800C4F70[];
void func_800AFC0C(int a, CModuleGameMenu *o);
unsigned int strlen(const char *s);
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
int func_800401FC(CModuleGameMenu *o, int a, int b, int c, ...);
int func_8004009C(CModuleGameMenu *o, int a, int b, int c, char *ap);
void func_80040E18(CModuleGameMenu *o);
extern int D_800D49EC;
int CModuleGameMenuCreate(CModuleGameMenu *o);
void *func_80078244(void *p);
void *__builtin_new(unsigned int n);
int CModuleGameMenuDraw(CModuleGameMenu *o);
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
   func_8003FF70 on, the game menu's functions are another file's, with
   chunk_24 and chunk_25 (docs/data_map.md): their strings stay in the
   disassembly until the three are one source. */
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

void func_8003FF70(SceneEvent *ev, int a, SceneEvent *b) {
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
        if (stricmp(*names, D_800C4F70)) {
            for (i = 0; i < 2; i++) {
                SceneSetKey(s, 12, i, 0);
            }
            q[3] = 1;
            s->m_flags |= 4;
        }
    }
}

void func_80040034(CModuleGameMenu *o, int a) {
    int i;

    o->m_160 = 1;
    o->m_164 = a;
    for (i = 0; i < o->m_16C; i++) {
        SceneSetKey(o->m_A0, 12, i, 0);
    }
}

/* An entry's text from a format and its arguments, cut to its room. The buffer through a
 * small alias, for its one la; the empty room's test as an if/else around the first strncpy
 * (its length then tested in $v0 and copied to $a2 for the call the branches share). */
int func_8004009C(CModuleGameMenu *o, int h, int ent, int fmt, char *ap) {
    NamedEntry *e = (NamedEntry *)ent;

    if (e) {
        EntryData *d = e->m_10;
        char *buf;

        if (d->m_00 & 0x40000) {
            return ent;
        }
        buf = &D_800CAB78_la;
        D_800CABB7 = 0;
        buf[d->m_len] = 0;
        StrFormatV(buf, (const char *)fmt, ap);
        if (d->m_len < strlen(buf)) {
            if (d->m_len != 0) {
                strncpy(d->m_text, D_800C4F78, d->m_len + 1);
            } else {
                return ent;
            }
        } else {
            strncpy(d->m_text, buf, d->m_len + 1);
        }
        d->m_text[d->m_len] = 0;
    }
    return ent;
}

NamedEntry *func_80040178(CModuleGameMenu *o, Holder *h, const char *name, int x, ...) {
    char *ap = (char *)&x + sizeof(x);
    NamedEntry *e = (NamedEntry *)CobjetListFind(h->m_38, name, strlen(name));

    func_8004009C(o, (int)h, (int)e, x, ap);
    return e;
}

/* func_8004009C with the rest of the arguments as a list; returns b. */
int func_800401FC(CModuleGameMenu *o, int a, int b, int c, ...) {
    char *ap = (char *)&c + sizeof(c);

    func_8004009C(o, a, b, c, ap);
    return b;
}

NamedEntry *func_80040234(CModuleGameMenu *o, Holder *h, NamedEntry *e, int x) {
    EntryData *d = e->m_10;

    if (d->m_00 & 0x40000) {
        d->m_08 = o->m_138->m_37C[x];
    } else {
        e = (NamedEntry *)func_800401FC(o, (int)h, (int)e, Mr3Text(o->m_138, x));
    }
    return e;
}

void func_800402D0(CModuleGameMenu *o, Holder *h, const char *name, int x) {
    NamedEntry *e = (NamedEntry *)CobjetListFind(h->m_38, name, strlen(name));

    if (e) {
        func_80040234(o, h, e, x);
    }
}

NamedEntry *func_80040344(CModuleGameMenu *o, Holder *h, const char *name, unsigned int k) {
    NamedEntry *e = (NamedEntry *)CobjetListFind(h->m_38, name, strlen(name));

    e->m_flags &= ~2;
    if (k < 8 && D_800C9EE4[k].m_00) {
        func_800401FC(o, (int)h, (int)e, D_800C9EE4[k].m_00);
        e->m_flags |= 2;
    }
    return e;
}

void func_8004041C(CModuleGameMenu *o, Holder *h, const char *name) {
    ((NamedEntry *)CobjetListFind(h->m_38, name, strlen(name)))->m_flags |= 2;
}

void func_8004047C(CModuleGameMenu *o, Holder *h, const char *name) {
    ((NamedEntry *)CobjetListFind(h->m_38, name, strlen(name)))->m_flags &= ~2;
}

// The subclass's constructor (its vtable gCModuleGameMenuVtable). m_168's store is written after the
// others: the scheduler puts it back with the -1s, and the -1 then takes $a1 as the original's.
CModuleGameMenu *CModuleGameMenuInit(CModuleGameMenu *o) {
    CModuleKeepInit(o);
    o->m_vtable = gCModuleGameMenuVtable;
    GameMenuKeysInit(&o->m_keys);
    o->m_life = -1;
    o->m_display = -1;
    o->m_150 = -1;
    o->m_A0 = 0;
    o->m_kind = 0x12;
    o->m_60 = (int)D_800C54B8;
    o->m_140 = 0;
    o->m_15C = 0;
    o->m_148 = 0;
    o->m_141 = 0;
    o->m_13C = 0;
    o->m_170 = 0;
    o->m_160 = 0;
    o->m_164 = 0;
    o->m_168 = -1;
    o->m_16C = 0;
    o->m_f.m_b7 = 1;
    CModuleSetName(o, D_800C4FB8);
    return o;
}

/* A subclass's destructor (its vtable gCModuleGameMenuVtable). */
void CModuleGameMenuDelete(CModuleGameMenu *o, int flags) {
    o->m_vtable = gCModuleGameMenuVtable;
    CModuleDelete(o, flags);
}

void func_800405A0(CModuleGameMenu *o) {
    o->m_A0->m_images[0] = 0;
    o->m_A0->m_images[1] = (void *)D_800CC030.m_E8[0];
    o->m_A0->m_images[2] = (void *)D_800CC030.m_E8[1];
    o->m_A0->m_images[3] = (void *)D_800CC030.m_E8[2];
    o->m_A0->m_images[4] = (void *)D_800CC030.m_E8[3];
    o->m_A0->m_images[5] = (void *)D_800CC030.m_E8[4];
    o->m_A0->m_images[6] = (void *)D_800CC030.m_E8[5];
    o->m_A0->m_images[7] = (void *)D_800CC030.m_E8[6];
    o->m_A0->m_images[8] = (void *)D_800CC030.m_E8[7];
    o->m_A0->m_images[9] = (void *)D_800CC030.m_E8[8];
    o->m_A0->m_C0 = &gGameSettings;
    o->m_A0->m_BC = D_800CC030.m_40;
    o->m_A0->m_font = (void *)D_800CC030.m_4C;
    o->m_A0->m_C8 = 0x5A;
    o->m_A0->m_CC = 0x109;
    o->m_A0->m_D0 = 0x19A;
    o->m_A0->m_D4 = 0xDF;
}

int CModuleGameMenuCreate(CModuleGameMenu *o) {
    CModuleKeepCreate(o);
    o->m_9C = func_80078244(__builtin_new(0x194));
    return 1;
}

/* The stage set up: virtual call 25, its numbers and sounds, its two
 * tables (21 and 9 entries). */
int CModuleGameMenuStart(CModuleGameMenu *o, int a) {
    u8 *p = o->m_A0->m_varBuf;
    int r;
    int *t;

    CModuleKeepStartI(o, a);
    r = VCALL1(o, 25, a);
    func_80040B04(o);
    func_800405A0(o);
    o->m_138 = 0;
    o->m_A4 = 0;
    o->m_keys.m_owner = o;
    *(Seven *)(p + 0x40) = *(Seven *)&gGameSound;
    o->m_A0->m_layer.m_04 = 9;
    o->m_A0->m_sounds = new int[21];
    o->m_A0->m_sounds[1] = 0;
    o->m_A0->m_sounds[2] = 1;
    o->m_A0->m_sounds[3] = 2;
    o->m_A0->m_sounds[4] = 3;
    o->m_A0->m_sounds[5] = 4;
    o->m_A0->m_sounds[6] = 5;
    o->m_A0->m_sounds[7] = 6;
    o->m_A0->m_sounds[8] = 7;
    o->m_A0->m_sounds[9] = 8;
    o->m_A0->m_sounds[10] = 9;
    o->m_A0->m_sounds[11] = -1;
    o->m_A0->m_sounds[12] = -1;
    o->m_A0->m_sounds[13] = -1;
    o->m_A0->m_sounds[14] = -1;
    o->m_A0->m_sounds[15] = -1;
    o->m_A0->m_sounds[16] = -1;
    o->m_A0->m_sounds[17] = -1;
    o->m_A0->m_sounds[18] = -1;
    o->m_A0->m_sounds[19] = -1;
    o->m_A0->m_sounds[20] = -1;
    o->m_A0->m_eventSounds = new int[9];
    o->m_A0->m_eventSounds[0] = 7;
    o->m_A0->m_eventSounds[1] = -1;
    o->m_A0->m_eventSounds[2] = 3;
    o->m_A0->m_eventSounds[3] = 1;
    o->m_A0->m_eventSounds[4] = 9;
    o->m_A0->m_eventSounds[5] = -1;
    o->m_A0->m_eventSounds[6] = 0;
    o->m_A0->m_eventSounds[7] = 7;
    o->m_A0->m_eventSounds[8] = -1;
    return r;
}

int CModuleGameMenuInitScene(CModuleGameMenu *o, int *a) {
    DisplayTableGetDisplay(&gDisplayTable, *a);
    o->m_A0->m_screen = 9;
    OptionBindingsInit();
    o->m_14C = gGameSettings;
    SceneInit(o->m_A0, (SceneKeys *)o->m_60, gOptionBindings, &o->m_14C, 4, 1);
    SceneBegin(o->m_A0, &o->m_14C, 4, 1);
    SceneBindScript(o->m_A0);
    gCobjetAnims = o->m_70;
    D_800C4938 = o->m_74;
    gModels = o->m_78;
    D_800CBE90 = o->m_7C;
    D_800CBE94 = o->m_80;
    return 1;
}

void func_80040B04(CModuleGameMenu *o) {
    int v;

    FontSetKerning((Font *)D_800CC030.m_44, (u16)func_800955C4((int)gKernTables, D_800C4FC8),
                   0x15E);
    v = (u16)func_800955C4((int)gKernTables, D_800C4FD4);
    FontSetKerning((Font *)D_800CC030.m_48, v, 1000);
    FontSetKerning((Font *)D_800CC030.m_4C, v, 1000);
    gFontTable = KeyTableInit((KeyTable *)__builtin_new(0xC));
    KeyTableAlloc(gFontTable, 5);
    KeyTableAdd(gFontTable, D_800CC030.m_44, 0);
    KeyTableAdd(gFontTable, D_800CC030.m_48, 0);
    KeyTableAdd(gFontTable, D_800CC030.m_4C, 0);
    KeyTableAdd(gFontTable, D_800CC030.m_40, 0);
    KeyTableAdd(gFontTable, D_800CC030.m_50, 0);
    func_8003B47C(o->m_A0);
    func_800405A0(o);
}

int CModuleGameMenuDisplayOn(CModuleGameMenu *o) {
    int r = VCALL1(o, 20, 1);
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);

    if (p) {
        ((Screen *)p->m_vt[14].m_func((char *)p + p->m_vt[14].m_delta, ((int *)o->m_A0)[2]))
            ->m_camera = (Camera *)o->m_9C;
    }
    return r;
}

int CModuleGameMenuDisplayOff(CModuleGameMenu *o) {
    int v = VCALL(o, 21);
    int r = 0;

    if (v) {
        r = CModuleDisplayOff(o) != 0;
    }
    return r;
}

void CModuleGameMenuDestroy(CModuleGameMenu *o) {
    Scene *a;

    if (o->m_9C) {
        __builtin_delete(o->m_9C);
        o->m_9C = 0;
    }
    if ((a = o->m_A0)) {
        if (a->m_sounds) {
            __builtin_vec_delete(a->m_sounds);
            o->m_A0->m_sounds = 0;
        }
        if (o->m_A0->m_eventSounds) {
            __builtin_vec_delete(o->m_A0->m_eventSounds);
            o->m_A0->m_eventSounds = 0;
        }
    }
}

void CModuleGameMenuStop(CModuleGameMenu *o) {
    func_800AFC0C(o->m_60, o);
    OptionBindingsFree();
    func_80040E18(o);
    if (gFontTable) {
        KeyTableDelete(gFontTable, 3);
        gFontTable = 0;
    }
}

void func_80040E18(CModuleGameMenu *o) {
    if (D_800D49EC == 10) {
        SceneFree(o->m_A0, 1, 0);
    }
}

int CModuleGameMenuDraw(CModuleGameMenu *o) {
    CModuleKeepDraw(o);
    if (o->m_15C) {
        SceneDraw(o->m_A0, o->m_display);
    }
    return 1;
}

// The keys a scene's menu reads (14 words at its m_varBuf + 8)
struct Keys23 {
    int m_00, m_04, m_08, m_0C, m_10, m_14, m_18, m_1C, m_20, m_24, m_28, m_2C, m_30, m_34;
};
extern "C" {
void SfxStopRace(void);
void SfxRestartRace(void);
int func_800A6818(void);
void func_800A6788(int a, int b);
void func_800A67E8(int a);
void func_80048CFC(CModuleMr3 *w);
void func_80051A84(int a, CModuleMr3 *w);
int strncmp(const char *a, const char *b, unsigned int n);
extern int D_800CABB8;
extern int D_800D5EC4;
extern int D_800D5F60;
extern char D_800C4FE0[];
extern char D_800C4FE8[];
int CModuleGameMenuFrame(CModuleGameMenu *o);
}

static inline int Bit23(int n) {
    return 1 << n;
}

// The scene back to mode 0 and its flags 0 to 3 off
static inline void Reset23(void *p) {
    Scene *t = (Scene *)p;

    t->m_state = 0;
    t->m_prev = 0;
    t->m_flags = t->m_flags & ~Bit23(0) & ~Bit23(1) & ~Bit23(2) & ~Bit23(3);
}

/* The menu's frame: by the scene's mode, the key's record started (mode 0) or the keys read
 * (mode 6: back, a choice, the options), then the scene's flag 0x40 from the state. */
int CModuleGameMenuFrame(CModuleGameMenu *o) {
    Keys23 *k;
    char **v;
    char **names;
    int mode;
    int reset;
    int done;
    int quit;
    int on;
    int one;

    CModuleKeepFrame(o);
    k = (Keys23 *)(o->m_A0->m_varBuf + 8);
    SceneFrame(o->m_A0);
    {
        Scene *a = (Scene *)o->m_A0;

        a->m_04 = o->m_64;
        mode = a->m_state;
    }
    {
        // read before the store to m_15C, which ends its value's life for global CSE (read after it, the pointer is
        // kept from here to the end and every register after it changes)
        Scene *b = (Scene *)o->m_A0;

        o->m_15C = 1;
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

        if (o->m_13C == 1) {
            SfxStopRace();
        }
        if (o->m_13C == 3) {
            GameMenuKey *c = GameMenuKeysCurrent(&o->m_keys);

            if (c && (c->m_10 & ~0xFFF) == 0x4000) {
                SfxStopRace();
            }
        }
        l = &o->m_keys;
        if ((u32)(o->m_13C - 2) < 2) {
            VCALL1V(o, 23, 1);
        }
        GameMenuKeysFindCurrent(l);
        if (o->m_keys.m_found != -1) {
            GameMenuKey *r = &o->m_keys.m_keys[o->m_keys.m_found];

            SceneClearHistory(o->m_A0);
            SceneSetPage(o->m_A0, (ScenePage *)r->m_00, 0);
            reset = 1;
            Reset23(o->m_A0);
            r->m_08 = r->m_04;
            if (r->m_10 & 0xC00) {
                SfxStopRace();
            }
            if (r->m_10 & 3) {
                if (r->m_0C == -1) {
                    func_800A67E8(0);
                } else {
                    func_800A6788(r->m_0C, 1);
                }
            }
            o->m_keys.m_found = -1;
            o->m_13C = 3;
        } else if (o->m_13C == 3) {
            GameMenuKey *c = GameMenuKeysCurrent(l);

            if (c && !o->m_138->m_35C) {
                int f = c->m_10;
                int end = 0;

                if ((f & 0xC0) && c->m_08 >= 0) {
                    c->m_08 -= gTimerElapsed;
                    end = c->m_08 < 0;
                }
                if ((f & 0x30) && func_800A6818()) {
                    end = 1;
                }
                if (end && !GameMenuKeysFindNext(l)) {
                    SceneOpenPage(o->m_A0, D_800C4FE0, 0);
                }
            }
        }
        if (o->m_168 == 0) {
            int i;

            for (i = 0; i < o->m_16C; i++) {
                SceneSetKey(o->m_A0, 12, i, (SceneKeyFn)func_8003FF70);
            }
            o->m_16C = 0;
            o->m_168 = -1;
        } else if (o->m_168 != -1) {
            o->m_168--;
        }
        break;
    }
    case 4:
        func_800AFC0C(o->m_60, o);
        SceneKeysInit(o->m_A0);
        o->m_A0->m_state = 3;
        if (o->m_160) {
            o->m_168 = 10;
        }
        o->m_16C = o->m_164;
        break;
    case 6: {
        int &k34 = k->m_34;
        int &k00 = k->m_00;
        int &k30 = k->m_30;
        int &k04 = k->m_04;
        int &k08 = k->m_08;
        int &k0C = k->m_0C;
        int &k10 = k->m_10;
        int &k14 = k->m_14;
        int &k18 = k->m_18;
        int &k1C = k->m_1C;
        int &k20 = k->m_20;
        int &k24 = k->m_24;
        int &k28 = k->m_28;
        int &k2C = k->m_2C;

        quit = 0;
        D_800CABB8 = k24;
        if (o->m_13C == 3) {
            reset = 1;
            o->m_keys.m_04 = -1;
            if (GameMenuKeysFindNext(&o->m_keys)) {
                Reset23(o->m_A0);
            } else {
                done = 1;
            }
        } else if (o->m_13C == 2) {
            done = 1;
            on = 0;
        } else if (k2C) {
            SceneSetPage(o->m_A0, o->m_A4, 0);
        } else if (!k34) {
            if (k00) {
                o->m_138->m_304 = 0;
                done = 1;
                o->m_138->m_2F4 = one;
            } else if (k08) {
                D_800D5F60++;
                o->m_138->m_304 = 0;
                done = 1;
                o->m_138->m_2F4 = one;
            } else if (k18) {
                o->m_138->m_304 = one;
                o->m_138->m_2F4 = one;
                done = 1;
                o->m_A4 = (int)o->m_A0->m_page;
            } else if (!k04) {
                if (k0C || o->m_140) {
                    done = 1;
                    o->m_140 = 0;
                    o->m_170 = 10;
                    o->m_160 = 0;
                } else if (k30) {
                    quit = 1;
                    D_800D49EC = 4;
                } else if (k10) {
                    quit = 1;
                } else if (k14) {
                    D_800D5EC4 = 0;
                    if (o->m_138->m_race->m_00 & 0xA8) {
                        D_800D49EC = 6;
                    }
                    quit = 1;
                }
            }
        }
        if (k1C) {
            quit = 1;
        }
        if (quit) {
            SceneFree(o->m_A0, 1, 0);
            func_80048CFC(o->m_138);
        } else {
            if (o->m_138->m_2F4) {
                func_80051A84(o->m_138->m_494, o->m_138);
            }
            if (done) {
                if (on) {
                    SfxRestartRace();
                }
                VCALL1V(o->m_138, 22, 1);
                Reset23(o->m_A0);
                VCALL1V(o, 22, 0);
                VCALL1V(o, 23, 0);
                if (one) {
                    VCALL1V(o->m_138, 24, 1);
                    VCALL1V(o, 24, 0);
                }
                o->m_15C = 0;
            }
        }
        o->m_A0->m_state = 0;
        o->m_A0->m_prev = 0;
        SceneClearHistory(o->m_A0);
        o->m_13C = 0;
        SceneSetKey(o->m_A0, 0, 0, 0);
        SceneSetKey(o->m_A0, 0, 1, 0);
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
        Scene *s = (Scene *)o->m_A0;

        if (o->m_13C == 1 || o->m_13C == 3) {
            b = 1;
        }
        s->m_flags = (s->m_flags & ~0x40) | (b << 6);
    }
    if (o->m_13C == 3) {
        GameMenuKey *c = GameMenuKeysCurrent(&o->m_keys);

        if (c && (c->m_10 & ~0xFFF) == 0x1000) {
            o->m_A0->m_flags &= ~0x40;
        }
    }
    if (reset && names && !strncmp(*v, D_800C4FE8, 13)) {
        Mr3HidePlaces(o->m_138);
    }
    if (o->m_display != -1) {
        DisplayTableGet(&gDisplayTable, o->m_display)->m_14 |= 1;
    }
    return 1;
}
