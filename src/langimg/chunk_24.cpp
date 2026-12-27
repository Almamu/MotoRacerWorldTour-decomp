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
#include "langimg/rumble.h"
#include "langimg/gamestate.h"
#include "stdarg.h"

/* The game menu's module: CModuleGameMenu, its entries' texts, the results
 * pages, and CModuleKeep, its base. One file of the original (docs/data_map.md):
 * its strings in one run, shared between the three parts, then the vtables.
 * These were chunk_23's tail (from func_8003FF70), chunk_24 and
 * chunk_25 (docs/matching/issue-24-langimg-chunk23.md,
 * issue-25-langimg-chunk24.md, issue-26-langimg-chunk25.md); the three
 * declared the entry functions with their own structs (NamedEntry, Entry24,
 * Entry25; Holder for ScenePage), one struct now. */

extern "C" {
// What an entry plays
struct EntryData {
    int m_00;
    int m_04;
    union {
        short m_08;
        u8 m_len; // 0x08: a text's room
    };
    union {
        char *m_text; // 0x0C
        char *m_0C;
    };
};

// An entry found by name in an object list
struct MenuEntry {
    int m_00;
    union {
        int m_04; // flags
        struct {
            unsigned m_flags : 11;
        } m_04f;
    };
    u8 m_08[4];
    int m_0C; // its colour
    EntryData *m_10;
};

// An event: its kind, its scene
struct SceneEvent {
    int m_00;
    Scene *m_scene;
};

// The sounds by index (12 bytes each): a name and two words
struct Snd25 {
    char *m_00;
    u8 m_04[8];
};
extern Snd25 *D_800C9EE4;

#define VCALL(o, i) ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))
// The same, for a method whose result isn't used (declared void: its function pointer and vtable take the other
// registers, CModuleGameMenuFrame)
#define VCALL1V(o, i, a) \
    (((void (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

extern int D_800CAE6C;
void __builtin_delete(void *p);

extern char gEndMenuName[]; // chunk_21's
int CModuleGameMenuDisplayOff(CModuleGameMenu *o);
void func_8004047C(CModuleGameMenu *o, ScenePage *h, const char *name);
void func_8004041C(CModuleGameMenu *o, ScenePage *h, const char *name);
void CModuleGameMenuStop(CModuleGameMenu *o);
void func_80040034(CModuleGameMenu *o, int a);
void func_800402D0(CModuleGameMenu *o, ScenePage *h, const char *name, int x);
MenuEntry *func_80040178(CModuleGameMenu *o, ScenePage *h, const char *name, const char *fmt, ...);
int CModuleGameMenuDisplayOn(CModuleGameMenu *o);
MenuEntry *func_80040234(CModuleGameMenu *o, ScenePage *h, MenuEntry *e, int x);
void CModuleGameMenuDestroy(CModuleGameMenu *o);
void func_8003FF70(SceneEvent *ev, int a, SceneEvent *b);
MenuEntry *func_80040344(CModuleGameMenu *o, ScenePage *h, const char *name, unsigned int k);
char *Mr3Text(CModuleMr3 *w, int x);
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
extern char D_800CABB7; // its last byte
int CModuleGameMenuInitScene(CModuleGameMenu *o, int *a);
int CModuleGameMenuStart(CModuleGameMenu *o, int a);
// module.h's CModuleKeepStart declared int: with void, CModuleGameMenuStart's first loads took other
// registers
int CModuleKeepStartI(CModuleGameMenu *o, int a) asm("CModuleKeepStart");
void func_800405A0(CModuleGameMenu *o);
void func_80040B04(CModuleGameMenu *o);
int func_800955C4(int a, const char *name);
extern int D_800C54B8[]; // unsized, so its address is split as the original
void func_800AFC0C(int a, CModuleGameMenu *o);
unsigned int strlen(const char *s);
int func_8003FEEC(CModuleGameMenu *o);
int func_8003FEF4(CModuleGameMenu *o);
int func_8003FF24(CModuleGameMenu *o);
int func_8003FF2C(CModuleGameMenu *o);
int func_8003FF34(CModuleGameMenu *o);
int func_8003FF3C(CModuleGameMenu *o);
int func_8003FF44(CModuleGameMenu *o);
void func_8003FEFC(CModuleGameMenu *o);
void func_8003FF04(CModuleGameMenu *o);
void func_8003FF0C(CModuleGameMenu *o);
int func_8003FF14(CModuleGameMenu *o);
int func_8003FF1C(CModuleGameMenu *o);
MenuEntry *func_800401FC(CModuleGameMenu *o, ScenePage *d, MenuEntry *e, const char *fmt, ...);
MenuEntry *func_8004009C(CModuleGameMenu *o, ScenePage *d, MenuEntry *e, const char *fmt, char *ap);
void func_80040E18(CModuleGameMenu *o);
extern int D_800D49EC;
int CModuleGameMenuCreate(CModuleGameMenu *o);
void *func_80078244(void *p);
void *__builtin_new(unsigned int n);
int CModuleGameMenuDraw(CModuleGameMenu *o);
}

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
        if (stricmp(*names, "Option")) {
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
MenuEntry *func_8004009C(CModuleGameMenu *o, ScenePage *h, MenuEntry *e, const char *fmt,
                         char *ap) {

    if (e) {
        EntryData *d = e->m_10;
        char *buf;

        if (d->m_00 & 0x40000) {
            return e;
        }
        buf = &D_800CAB78_la;
        D_800CABB7 = 0;
        buf[d->m_len] = 0;
        StrFormatV(buf, fmt, ap);
        if (d->m_len < strlen(buf)) {
            if (d->m_len != 0) {
                strncpy(d->m_text,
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

MenuEntry *func_80040178(CModuleGameMenu *o, ScenePage *h, const char *name, const char *fmt, ...) {
    char *ap = (char *)&fmt + sizeof(fmt);
    MenuEntry *e = (MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name));

    func_8004009C(o, h, e, fmt, ap);
    return e;
}

/* func_8004009C with the rest of the arguments as a list; returns the entry. */
MenuEntry *func_800401FC(CModuleGameMenu *o, ScenePage *d, MenuEntry *e, const char *fmt, ...) {
    char *ap = (char *)&fmt + sizeof(fmt);

    func_8004009C(o, d, e, fmt, ap);
    return e;
}

MenuEntry *func_80040234(CModuleGameMenu *o, ScenePage *h, MenuEntry *e, int x) {
    EntryData *d = e->m_10;

    if (d->m_00 & 0x40000) {
        d->m_08 = o->m_138->m_37C[x];
    } else {
        e = func_800401FC(o, h, e, Mr3Text(o->m_138, x));
    }
    return e;
}

void func_800402D0(CModuleGameMenu *o, ScenePage *h, const char *name, int x) {
    MenuEntry *e = (MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name));

    if (e) {
        func_80040234(o, h, e, x);
    }
}

MenuEntry *func_80040344(CModuleGameMenu *o, ScenePage *h, const char *name, unsigned int k) {
    MenuEntry *e = (MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name));

    e->m_04f.m_flags &= ~2;
    if (k < 8 && D_800C9EE4[k].m_00) {
        func_800401FC(o, h, e, D_800C9EE4[k].m_00);
        e->m_04f.m_flags |= 2;
    }
    return e;
}

void func_8004041C(CModuleGameMenu *o, ScenePage *h, const char *name) {
    ((MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name)))->m_04f.m_flags |= 2;
}

void func_8004047C(CModuleGameMenu *o, ScenePage *h, const char *name) {
    ((MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name)))->m_04f.m_flags &= ~2;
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
    CModuleSetName(o, "CModuleGameMenu");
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

    FontSetKerning((Font *)D_800CC030.m_44, (u16)func_800955C4((int)gKernTables, "CENTURGI"),
                   0x15E);
    v = (u16)func_800955C4((int)gKernTables, "CENTURYG");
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

char D_800C4FE0[] = "EndMenu";
char D_800C4FE8[] = "SCORE_RESULTS";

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

/* Was chunk_24: the results pages (docs/matching/issue-25-langimg-chunk24.md). */

extern "C" {
// What a definition's track plays
struct Play24 {
    int *m_00;
    short m_04;
    u16 m_06;
};
struct Track24 {
    u8 m_00[0x10];
    Play24 *m_10;
};
struct Group24 {
    u8 m_00[0x14];
    Track24 *m_14;
};
// An object found by name in a definition
struct Obj24 {
    unsigned m_00 : 16;
    unsigned m_10 : 4;
};
// A slot of 12 bytes: an id and a short name
struct Slot24 {
    int m_00;
    int m_04;
    char m_08[4];
};
// A bike (0x568 bytes)
struct Bike24 {
    union {
        u32 m_00;
        u8 m_00b[4]; // 1: its state
        struct {
            unsigned m_b0 : 1;
            int m_kind : 5;
            unsigned m_b6 : 1;
        } m_00f;
    };
    int m_04;
    u8 m_08[4];
    short m_0C;
    u8 m_0E[0x3A];
    int m_48;
    u8 m_4C[0x51C];
};
// A line of the results: who, the name shown, whether it is set
struct ResultLine24 {
    int m_id;
    s8 m_name[4];
    short m_08;
    short m_0A;
};
// The run's results: five lines and the best lap's
struct Result24 {
    int m_00;
    ResultLine24 m_lines[6];
};
// Names copied whole to the stack
struct Str9_24 {
    int m_00;
    int m_04;
    char m_08;
};
struct Str8_24 {
    int m_00;
    int m_04;
};
struct Pair24 {
    s8 m_00[8];
};

extern int gGameSettings;
extern char D_800C4FF8[];
extern char D_800C5004[];
extern char D_800C502C[];
extern char D_800C5060[];
extern int D_800C5064[];
extern char D_800C5070[];
extern int D_800C5078[];
extern char D_800C5080[];
extern char D_800C50B4[];
extern char D_800C50C4[];
extern char D_800C50D4[];
extern char D_800C50E4[];
extern char D_800C50F4[];
extern char D_800C5104[];
extern char D_800C5114[];
extern char D_800C5118[];
extern char D_800C5120[];
extern char D_800C512C[];
extern Pair24 gGameSeats[];
extern char D_800C5010[];
extern char D_800C5034[];
extern char D_800C5138[];
extern char D_800C5044[];
extern char D_800C5054[];
extern int gGameMode;
extern int D_800D5F60;
extern char D_800C4FE8[];
extern char D_800C501C[];

int sprintf(char *buf, const char *fmt, ...);
int func_800A0078(char *d, char *s);
void SfxStopRace(void);
void *memset(void *p, int c, unsigned int n);

int CModuleGameMenuAttach(void);
int CModuleGameMenuDetach(void);
void GameMenuShowResults(CModuleGameMenu *o, Race *r);
void GameMenuFillScore(CModuleGameMenu *o, Race *r);
void GameMenuFillResults(CModuleGameMenu *o, Race *r, ScenePage *d);
void GameMenuFillEndRace(CModuleGameMenu *o, Race *r, ScenePage *d);
void GameMenuFillTop5(CModuleGameMenu *o, Race *r, ScenePage *d);
void GameMenuFillChamp(CModuleGameMenu *o, Race *r, ScenePage *d);
void GameMenuOpenPage(CModuleGameMenu *o, char *name, int idx);
void GameMenuOpenMenu(CModuleGameMenu *o, char *name, int idx);
void GameMenuShowCaption(CModuleGameMenu *o, char *name, int x, int y, int e, int force, int g);
int func_80043150(const void *a, const void *b);
}

int CModuleGameMenuAttach(void) {
    return 1;
}

int CModuleGameMenuDetach(void) {
    return 1;
}

char D_800C4FF8[] = "Score_Top5";
char D_800C5004[] = "f_nb (1)";
char D_800C5010[] = "f_%d (1)";
char D_800C501C[] = "f_name%d (1)";
char D_800C502C[] = "name%d";
char D_800C5034[] = "f_score%d (1)";
char D_800C5044[] = "%2d:%02d:%02d";
char D_800C5054[] = "--:--:--";
char D_800C5060[] = "%5d";
char D_800C5064_def[] asm("D_800C5064") = "f_btname";
char D_800C5070[] = "btname";
char D_800C5078_def[] asm("D_800C5078") = "f_btime";
char D_800C5080[] = "f_pheuk (1)";

// The results screen: each line's place, name, flag and time, then the best lap's.
void GameMenuShowResults(CModuleGameMenu *o, Race *r) {
    char buf[16];
    int mn, sec, cs;
    Scene *s;
    ModuleVtEntry *v;
    Result24 *res;
    int f;

    SfxStopRace();
    gRumbleOn = 0;
    o->m_13C = 3;
    if (GameMenuKeysFindFrom(&o->m_keys, 0)) {
        s = o->m_A0;
        o->m_13C = 3;
        s->m_state = 0;
        s->m_prev = 0;
        f = s->m_flags;
        f &= ~1;
        f &= ~2;
        f &= ~4;
        f &= ~8;
        s->m_flags = f;
        v = &o->m_vtable[24];
        ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
        v = &o->m_vtable[22];
        ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
        res = (Result24 *)r->m_1E3C;
        if (res) {
            ScenePage *d = SceneFindPage(o->m_A0, D_800C4FF8);
            MenuEntry *e;
            MenuEntry *c = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5004, -1);
            ResultLine24 *l;
            EntryData *t;
            int i, on;

            if (c) {
                if (gGameSettings == 5) {
                    c->m_04 &= ~2;
                } else {
                    c->m_04 |= 2;
                }
            }
            for (i = 0; i < 5; i++) {
                l = &res->m_lines[i];
                on = l->m_08 != -1;
                sprintf(buf, D_800C5010, i + 1);
                t = ((MenuEntry *)CobjetListFind(d->m_objects, buf, -1))->m_10;
                t->m_0C[1] = 0;
                t->m_0C[0] = i + '1';
                sprintf(buf, D_800C501C, i + 1);
                e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
                e->m_10->m_0C = (char *)l->m_name;
                if (l->m_name[0]) {
                    e->m_04f.m_flags |= 2;
                } else {
                    e->m_04f.m_flags &= ~2;
                }
                sprintf(buf, D_800C502C, i + 1);
                PageWidgetTextSelect(d, buf, on, 1);
                sprintf(buf, D_800C5034, i + 1);
                e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
                if (res->m_00) {
                    if (TimeSplit(l->m_id, &mn, &sec, &cs)) {
                        func_800401FC(o, d, e, D_800C5044, mn, sec, cs)->m_04f.m_flags |= 2;
                    } else {
                        func_800401FC(o, d, e, D_800C5054)->m_04f.m_flags |= 2;
                    }
                } else {
                    if (l->m_id != 0) {
                        if (l->m_id != -1) {
                            func_800401FC(o, d, e, D_800C5060, l->m_id)->m_04f.m_flags |= 2;
                            continue;
                        }
                    }
                    e->m_04f.m_flags &= ~2;
                }
            }
            l = &res->m_lines[5];
            on = l->m_08 != -1;
            memcpy(buf, D_800C5064, 9);
            e = (MenuEntry *)CobjetListFind(d->m_objects, buf, strlen(buf));
            t = e->m_10;
            if (!res->m_00 || gGameMode == 2) {
                e->m_04f.m_flags &= ~2;
            } else {
                e->m_04f.m_flags |= 2;
            }
            t->m_0C = (char *)l->m_name;
            PageWidgetTextSelect(d, D_800C5070, on, 1);
            memcpy(buf, D_800C5078, 8);
            e = (MenuEntry *)CobjetListFind(d->m_objects, buf, strlen(buf));
            if (res->m_00 && gGameMode != 2) {
                e->m_04f.m_flags |= 2;
                if (TimeSplit(l->m_id, &mn, &sec, &cs)) {
                    func_800401FC(o, d, e, D_800C5044, mn, sec, cs);
                } else {
                    func_800401FC(o, d, e, D_800C5054);
                }
            } else {
                e->m_04f.m_flags &= ~2;
            }
            e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5080, -1);
            if (!res->m_00 || gGameMode == 2) {
                e->m_04f.m_flags &= ~2;
            } else {
                e->m_04f.m_flags |= 2;
            }
            if (on) {
                d->m_state = 5;
            }
        }
        GameMenuFillScore(o, r);
        return;
    }
    o->m_13C = 0;
}

void GameMenuFillScore(CModuleGameMenu *o, Race *r) {
    Scene *s = o->m_A0;
    ScenePage *d;

    if (s->m_state == 1 || s->m_state == 4) {
        d = s->m_prev;
    } else {
        d = s->m_page;
    }
    if (d) {
        if (!strcmp(d->m_name, D_800C4FE8)) {
            GameMenuFillResults(o, r, d);
        } else if (!strcmp(d->m_name, "SCORE_ENDRACE")) {
            GameMenuFillEndRace(o, r, d);
        } else if (!strcmp(d->m_name, "SCORE_TOP5")) {
            GameMenuFillTop5(o, r, d);
        } else if (!strcmp(d->m_name, "SCORE_CHAMP")) {
            GameMenuFillChamp(o, r, d);
        }
    }
}

char D_800C50B4[] = "f_label1 (1)";
char D_800C50C4[] = "f_label2 (1)";
char D_800C50D4[] = "f_label3 (1)";
char D_800C50E4[] = "f_value1 (1)";
char D_800C50F4[] = "f_value2 (1)";
char D_800C5104[] = "f_value3 (1)";
char D_800C5114[] = "%d";
char D_800C5118[] = "%d %s";
char D_800C5120[] = "fond2 (1)";
char D_800C512C[] = "fond3 (1)";

// The race's summary: the place, the time and the best lap.
void GameMenuFillResults(CModuleGameMenu *o, Race *r, ScenePage *d) {
    int f[3];
    char buf[16];
    MenuEntry *pl, *tm, *bl, *pn, *tn, *bn;
    Bike24 *b;
    int k;

    memset(f, 0, sizeof(f));
    pl = (MenuEntry *)CobjetListFind(d->m_objects, D_800C50B4, -1);
    tm = (MenuEntry *)CobjetListFind(d->m_objects, D_800C50C4, -1);
    bl = (MenuEntry *)CobjetListFind(d->m_objects, D_800C50D4, -1);
    pn = (MenuEntry *)CobjetListFind(d->m_objects, D_800C50E4, -1);
    tn = (MenuEntry *)CobjetListFind(d->m_objects, D_800C50F4, -1);
    bn = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5104, -1);
    pl->m_04f.m_flags &= ~2;
    tm->m_04f.m_flags &= ~2;
    bl->m_04f.m_flags &= ~2;
    pn->m_04f.m_flags &= ~2;
    tn->m_04f.m_flags &= ~2;
    bn->m_04f.m_flags &= ~2;
    k = r->m_1E24[0];
    if (k != -1) {
        b = 0;
        if (k >= 0) {
            b = (Bike24 *)&r->m_entries[k];
        }
        if (b) {
            int n = 0;
            Bike24 *e0 = (Bike24 *)r->m_entries;
            Bike24 *p = e0 + 4;

            do {
                if ((p->m_00 >> 6) & 1) {
                    n++;
                }
            } while (p-- != e0);
            if (n >= 2 && !(r->m_00 & 0x3D)) {
                int place = r->m_placeOf[k];

                if (place >= 3) {
                    func_80040234(o, d, pl, 0x23)->m_04f.m_flags |= 2;
                    func_800401FC(o, d, pn, D_800C5114, place + 1)->m_04f.m_flags |= 2;
                    f[0] = 1;
                }
            }
            if (r->m_00 != 0x10 && r->m_00 != 4) {
                if (TimeToStr(buf, b->m_04, 0)) {
                    func_80040234(o, d, tm, 0x24)->m_04f.m_flags |= 2;
                    func_800401FC(o, d, tn, buf)->m_04f.m_flags |= 2;
                    f[1] = 1;
                }
            }
            if (r->m_00 == 0x10) {
                func_80040234(o, d, bl, 0x2B)->m_04f.m_flags |= 2;
                func_800401FC(o, d, bn, D_800C5118, b->m_0C, Mr3Text(o->m_138, 0x31))
                    ->m_04f.m_flags |= 2;
                f[2] = 1;
            } else if (r->m_00 == 4) {
                if (TimeToStr(buf, b->m_04, 0)) {
                    func_80040234(o, d, bl, 0x24)->m_04f.m_flags |= 2;
                    func_800401FC(o, d, bn, buf)->m_04f.m_flags |= 2;
                    f[2] = 1;
                }
            } else if (!(r->m_00 & 0x3C)) {
                u32 best = -1;
                int i;

                for (i = r->m_laps - 1; i >= 0; i--) {
                    if (i > 0 || !r->m_10->m_4DC) {
                        u32 t = r->m_lapTimes[k][i];

                        if (t != (u32)-1 && (t < best || best == (u32)-1)) {
                            best = t;
                        }
                    }
                }
                if (best != (u32)-1) {
                    TimeToStr(buf, best, 0);
                    func_80040234(o, d, bl, 0x2E)->m_04f.m_flags |= 2;
                    func_800401FC(o, d, bn, buf)->m_04f.m_flags |= 2;
                    f[1] = 1;
                } else {
                    bn->m_04f.m_flags &= ~2;
                }
            }
        }
    }
    {
        MenuEntry *a = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5120, -1);
        MenuEntry *c = (MenuEntry *)CobjetListFind(d->m_objects, D_800C512C, -1);

        if (f[0]) {
            a->m_04 |= 2;
            c->m_04 &= ~2;
        } else {
            c->m_04 |= 2;
            a->m_04 &= ~2;
        }
    }
}

char D_800C5138[] = "f_ov%d (1)";

/* The five bikes' lines: number, name, model and time or state. The time's two sources as
 * one test (`w->m_304 || state == 3`, the time chosen by a ternary on the same flag), the
 * states as an if/else chain, and the kind compared through a (short) cast (as an int
 * bitfield compare GCC masks it with andi; the original shifts it out). */
void GameMenuFillEndRace(CModuleGameMenu *o, Race *r, ScenePage *d) {
    char buf[16];
    int i;

    for (i = 0; i < 5; i++) {
        int k = r->m_byPlace[i];
        Bike24 *b = 0;
        Bike24 *on;
        MenuEntry *e;
        EntryData *ed;

        if (k >= 0) {
            b = (Bike24 *)&r->m_entries[k];
        }
        sprintf(buf, D_800C5138, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        on = b;
        if (on) {
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        sprintf(buf, D_800C5010, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        ed = e->m_10;
        if (on) {
            ed->m_0C[1] = 0;
            ed->m_0C[0] = i + '1';
            e->m_04f.m_flags |= 2;
            e->m_0C = 0xFFFFFF;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        sprintf(buf, D_800C501C, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        if (on) {
            func_800401FC(o, d, e, b->m_48);
            e->m_0C = 0xFFFFFF;
            e->m_04f.m_flags |= 2;
            if ((short)b->m_00f.m_kind == 1) {
                e->m_0C = 0xFFFF;
            } else {
                e->m_0C = 0xFFFFFF;
            }
        } else {
            e->m_04f.m_flags &= ~2;
        }
        sprintf(buf, D_800C5034, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        if (on) {
            CModuleMr3 *w = o->m_138;
            int t;

            if (w->m_304 || b->m_00b[1] == 3) {
                t = w->m_304 ? r->m_194[k] : b->m_04;
                if (t != -1) {
                    int mn, sec, cs;

                    TimeSplit(t, &mn, &sec, &cs);
                    func_800401FC(o, d, e, D_800C5044, mn, sec, cs);
                } else {
                    func_800401FC(o, d, e, D_800C5054);
                }
            } else if (b->m_00b[1] == 2) {
                int m = w->m_04 & 3;

                if (m == 0) {
                    func_800401FC(o, d, e, "-   ");
                } else if (m == 1) {
                    func_800401FC(o, d, e, " -  ");
                } else if (m == 2) {
                    func_800401FC(o, d, e, "  - ");
                } else {
                    func_800401FC(o, d, e, "   -");
                }
            } else if (b->m_00b[1] == 1) {
                func_800401FC(o, d, e, "----");
            } else if (b->m_00b[1] == 4) {
                char *str = Mr3Text(w, 0x29);

                if (str) {
                    func_800401FC(o, d, e, str);
                } else {
                    func_800401FC(o, d, e, "****");
                }
            }
            if ((short)b->m_00f.m_kind == 1) {
                e->m_0C = 0xFFFF;
            } else {
                e->m_0C = 0xFFFFFF;
            }
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
    }
}

void GameMenuFillTop5(CModuleGameMenu *o, Race *r, ScenePage *d) {
    char buf[16];
    Slot24 *base = (Slot24 *)r->m_1E3C;
    char *name = base->m_08;
    int *id = &base->m_04;
    int i;
    MenuEntry *e;

    for (i = 0; i < 5; i++) {
        if (id && *id != -1) {
            sprintf(buf, D_800C501C, i + 1);
            e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            func_800A0078(name, e->m_10->m_0C);
        }
        name += 12;
        id += 3;
    }
    e = (MenuEntry *)CobjetListFind(d->m_objects, "f_btname (1)", -1);
    func_800A0078((char *)base + 0x44, e->m_10->m_0C);
}

// Each of the five places' lines: the bike's name, its place digit and its time. The kind's test picks between two identical calls: GCC cross-jumps them after reload and the test's sll/sra stay, as in the original.
void GameMenuFillChamp(CModuleGameMenu *o, Race *r, ScenePage *d) {
    char buf[16];
    int i;

    for (i = 0; i < 5; i++) {
        int k = r->m_18[i];
        Pair24 *t;
        Bike24 *b;
        int on;
        MenuEntry *e;
        EntryData *ed;

        if (k != -1) {
            Bike24 *x;

            t = &gGameSeats[k];
            x = 0;
            if (k >= 0) {
                x = (Bike24 *)&r->m_entries[k];
            }
            b = x;
        } else {
            t = 0;
            b = 0;
        }
        on = 0;
        if (t) {
            on = t->m_00[2] != 0;
        }
        sprintf(buf, D_800C501C, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        ed = e->m_10;
        if (on) {
            e->m_04f.m_flags |= 2;
            if (((int)b->m_00 << 26 >> 27) == 1) {
                func_800401FC(o, d, e, b->m_48);
            } else {
                func_800401FC(o, d, e, b->m_48);
            }
        } else {
            e->m_04f.m_flags &= ~2;
        }
        on = on && ((s8 *)ed->m_0C)[0];
        sprintf(buf, D_800C5010, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        ed = e->m_10;
        ed->m_0C[1] = 0;
        if (on && k != -1) {
            e->m_04f.m_flags |= 2;
            ed->m_0C[0] = i + '1';
        } else {
            e->m_04f.m_flags &= ~2;
        }
        sprintf(buf, D_800C5034, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        if (on && b) {
            e->m_04f.m_flags |= 2;
            func_800401FC(o, d, e, "%4d", b->m_0C);
        } else {
            e->m_04f.m_flags &= ~2;
        }
    }
}

void GameMenuOpenPage(CModuleGameMenu *o, char *name, int idx) {
    ScenePage *d;
    MenuEntry *a, *b;
    Scene *s;
    ModuleVtEntry *v;
    int f;

    SceneClearHistory(o->m_A0);
    d = SceneOpenPage(o->m_A0, name, 0);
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
        Obj24 *p = (Obj24 *)PageFindWidget(d, "RETRY");
        Obj24 *q = (Obj24 *)PageFindWidget(d, "Retire");

        if (p && q) {
            if (D_800D5F60 >= 3) {
                Play24 *r;

                p->m_10 = 0;
                *(short *)q = 3;
                r = ((Group24 *)d->m_groups)->m_14->m_10;
                r->m_04 = 0;
                switch (r->m_06) {
                case 2:
                case 3:
                    *r->m_00 = 0;
                    break;
                case 4:
                    r->m_00 = 0;
                    break;
                }
            } else {
                p->m_10 = 1;
            }
        }
    }
    if (idx != -1) {
        func_800402D0(o, d, "f_title (1)", idx);
    }
    s = o->m_A0;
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
    v = &o->m_vtable[24];
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
    v = &o->m_vtable[22];
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
    v = &o->m_vtable[23];
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
}

void GameMenuOpenMenu(CModuleGameMenu *o, char *name, int idx) {
    GameMenuOpenPage(o, name, idx);
    o->m_13C = 1;
    SfxStopRace();
}

/* As GameMenuOpenPage, from outside: skipped within 2000 of the last one (unless forced) or while busy. */
void GameMenuShowCaption(CModuleGameMenu *o, char *name, int x, int y, int e, int force, int g) {
    Scene *s;
    ModuleVtEntry *v;
    int f, b;
    int on;

    if (o->m_154 != -1 && gTimerGameTime - o->m_154 <= 2000 && !force) {
        return;
    }
    b = o->m_f.m_visible;
    if (b) {
        return;
    }
    if (o->m_13C) {
        return;
    }
    SceneClearHistory(o->m_A0);
    if (!SceneOpenPage(o->m_A0, name, 0)) {
        return;
    }
    s = o->m_A0;
    s->m_state = 0;
    s->m_prev = 0;
    f = s->m_flags;
    f &= ~1;
    f &= ~2;
    f &= ~4;
    f &= ~8;
    s->m_flags = f;
    v = &o->m_vtable[24];
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
    v = &o->m_vtable[22];
    // The second call's 1 in a variable: with the literal, GCC sets the flag below to 1 and
    // then -1 over it; the original has two arms. The fifth argument stored first, then x, as
    // the original loads it before storing x (the permuter's find).
    on = 1;
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, on);
    o->m_148 = e;
    o->m_150 = x;
    o->m_141 = y ? -1 : 1;
    o->m_13C = 2;
    o->m_158 = g;
}

int func_80043150(const void *a, const void *b) {
    return (*(int *)a & ~7) - (*(int *)b & ~7);
}

/* Was chunk_25: a list of six entries, a class keeping five globals (CModuleKeep), an array of eight items
 * (docs/matching/issue-26-langimg-chunk25.md) */

extern "C" {
// An entry's flags: a 20-bit key and six 2-bit fields

extern int D_800C4938;
extern int D_800CBE90;
extern int D_800CBE94;
// Declared small so its address is one la (module.h's is an unsized array)
extern int gCModuleKeepVtableS __asm__("gCModuleKeepVtable");
void __builtin_delete(void *p);
void CobjetAnglesClear(void);

int func_80044CBC(void);
}

// The five globals set from the object's copies
static inline void Restore25(CModuleKeep *k) {
    gCobjetAnims = k->m_70;
    D_800C4938 = k->m_74;
    gModels = k->m_78;
    D_800CBE90 = k->m_7C;
    D_800CBE94 = k->m_80;
}

static inline void Clear25(void) {
    gCobjetAnims = 0;
    D_800C4938 = 0;
    gModels = 0;
    D_800CBE90 = 0;
    D_800CBE94 = 0;
}

extern "C" {
// A bike (0x568 bytes)
struct Bike25 {
    union {
        u32 m_00;
        struct {
            unsigned m_b0 : 1;
            int m_kind : 5;
            unsigned m_b6 : 1;
        } m_00f;
    };
    u8 m_04[0x3C];
    s8 m_40; // its laps
    u8 m_41[7];
    char *m_48; // its name
    int m_4C;
    int m_50; // its team, or -1
    u8 m_54[0x514];
};
// The race's course
struct Course25 {
    u8 m_00[0x574];
    char *m_574;
    char *m_578;
    char *m_57C;
    char *m_580;
};
// The run (chunk_38's Run38)
struct Run25 {
    int m_00;
    int m_04; // laps
    u8 m_08[8];
    Course25 *m_10;
    u8 m_14[0x2C];
    int m_40[5]; // each bike's place
    u8 m_54[0xA0];
    u32 m_F4[5][8]; // each bike's lap times
    u8 m_194[0x154];
    Bike25 m_2E8[5];
    u8 m_1DF0[8];
    u32 m_1DF8; // the best lap, or -1
};
// A duel's result
struct Duel25 {
    s8 m_00; // the bikes
    s8 m_01;
    u8 m_02; // their numbers
    u8 m_03;
    int m_04; // the start and end times
    int m_08;
};
struct Team25 {
    u8 m_00[0xC];
    int m_0C;
    int m_10;
};
extern int D_800D5F6C, gGameTrack, gGameMode;
extern int D_800D5F70; // five ints, declared small
extern Team25 *D_800C9EE0;
extern char D_800D4798;
extern char D_800C4FE0[], D_800C51CC[], D_800C51DC[], D_800C51EC[], D_800C5200[];
extern char D_800C5210[], D_800C5220[], D_800C5138[], D_800C5230[], D_800C501C[];
extern char D_800C523C[], D_800C524C[], D_800C5114[], D_800C5258[], D_800C5264[];
extern char D_800C5274[], D_800C5044[], D_800C5054[], D_800C527C[], D_800C528C[];
extern char D_800C5298[], D_800C52A4[], D_800C52B0[], D_800C52BC[], D_800C52CC[];
extern char D_800C52DC[], D_800C52EC[], D_800C52FC[], D_800C530C[], D_800C5318[];
extern char D_800C5328[], D_800C5334[], D_800C5340[], D_800C534C[], D_800C5118[];
extern char D_800C5358[], D_800C5364[], D_800C5374[], D_800C537C[], D_800C5388[];
extern char D_800C5394[], D_800C53A0[], D_800C53A8[], D_800C53B4[], D_800C53C4[];
extern char D_800C5010[], D_800C53D4[];
int strcmp(const char *a, const char *b);
char *strcpy(char *d, const char *s);
int sprintf(char *buf, const char *fmt, ...);
void qsort(void *b, int n, int size, int (*cmp)(const void *, const void *));
int func_80043150(const void *a, const void *b);
void GameMenuFillResultPages(CModuleGameMenu *o, Run25 *r);
}

// A bike of the run by its index, if any
static inline Bike25 *Bike25At(Run25 *r, int i) {
    Bike25 *b = 0;

    if (i >= 0) {
        b = &r->m_2E8[i];
    }
    return b;
}

// A bike's name, with its number for some. The name and number read into locals before the call:
// the format's lui then comes before the stack arguments' stores, as the original's (group D61)
#define BIKENAME25(o, d, e, b) \
    { \
        int kind = (b)->m_00f.m_kind; \
        if (kind == 1) { \
            char *nm = (b)->m_48; \
            int no = (b)->m_4C; \
            func_800401FC(o, d, e, D_800C5274, nm, no); \
        } else { \
            func_800401FC(o, d, e, (b)->m_48); \
        } \
    }

// The game state declared 8 bytes long, as -G8 small data: GCC adds the slot's index
// before the table's address, as the original (934 off to 540). A seat is read as the first
// seat of the state 8 bytes on per index (CARDS25(i)->m_seats[0]): the original keeps
// the base without 0x15B0 and folds 0x15B1 into each load (115 to 113 aligned)
extern Seat gGameStateBySeat[1] __asm__("gGameState");
#define CARDS25(i) ((GameState *)&gGameStateBySeat[i])
char D_800C51CC[] = "REPLAY_REPLAY";
char D_800C51DC[] = "f_beslap (1)";
char D_800C51EC[] = "%s   %2d:%02d:%02d";
char D_800C5200[] = "f_bandbas2 (1)";
char D_800C5210[] = "f_reslap (1)";
char D_800C5220[] = "REPLAY_CLASTOUR";
char D_800C5230[] = "f_pos%d (1)";
char D_800C523C[] = "f_temps%d (1)";
char D_800C524C[] = "f_num1 (1)";
char D_800C5258[] = "f_num2 (1)";
char D_800C5264[] = "f_circui (1)";
char D_800C5274[] = "%s (%s)";
char D_800C527C[] = "REPLAY_DIFPILOT";
char D_800C528C[] = "f_name1 (1)";
char D_800C5298[] = "f_name2 (1)";
char D_800C52A4[] = "f_team1 (1)";
char D_800C52B0[] = "f_team2 (1)";
char D_800C52BC[] = "f_ecurie1 (1)";
char D_800C52CC[] = "f_ecurie2 (1)";
char D_800C52DC[] = "f_9c419136 (1)";
char D_800C52EC[] = "f_dbe1ebe6 (1)";
char D_800C52FC[] = "f_02b4d698 (1)";
char D_800C530C[] = "%2d:%02d";
char D_800C5318[] = "REPLAY_PILOTE";
char D_800C5328[] = "f_team (1)";
char D_800C5334[] = "f_rank (1)";
char D_800C5340[] = "f_age (1)";
char D_800C534C[] = "f_pays (1)";
char D_800C5358[] = "f_bandhaut";
char D_800C5364[] = "REPLAY_PRESENT";
char D_800C5374[] = "%s %s";
char D_800C537C[] = "Best lap %s";
char D_800C5388[] = "f_lap (1)";
char D_800C5394[] = "f_klm (1)";
char D_800C53A0[] = "(%s)";
char D_800C53A8[] = "f_track (1)";
char D_800C53B4[] = "REPLAY_BESTLAP";
char D_800C53C4[] = "REPLAY_STARTING";
char D_800C53D4[] = "f_oval%d (1)";

// Group D61 (101 -> 56 aligned): first declared after the first loop, the stack arguments in
// locals, the sprites' entries as block locals. Group D63 (56 -> 1 aligned): one e for every
// arm, the run's time split in an if/else, n = 0 after the calls. Group D65: the team line's
// text and count in locals (matched).
/* The results' screens filled in, each by its definition's name: the
 * player's best lap and place, the places and times of a race, a duel's,
 * a bike's best lap, team and place, the run's best lap and course. */
void GameMenuFillResultPages(CModuleGameMenu *o, Run25 *r) {
    char buf[16];
    MenuEntry *e3[5];
    MenuEntry *e2[5];
    MenuEntry *e1[5];
    MenuEntry *e4[5];
    u32 list[5];
    int done[5];
    Scene *s = o->m_A0;
    ScenePage *d;
    // One entry variable for all the arms: its pseudo then sums their references and lives, and the
    // duel's and bike's arms give their bikes $s0 before it, as the original's (group D63)
    MenuEntry *e;

    if (s->m_state == 1 || s->m_state == 4) {
        d = s->m_prev;
    } else {
        d = s->m_page;
    }
    if (o->m_13C != 2 || !d || o->m_f.m_visible >= 0) {
        return;
    }
    if (o->m_150 < 0 || (o->m_150 -= gTimerFrameMs) < 0) {
        o->m_154 = gTimerGameTime;
        SceneOpenPage(o->m_A0, D_800C4FE0, 0);
        return;
    }
    if (!o->m_141) {
        return;
    }
    if (!strcmp(d->m_name, D_800C51CC)) {
        int mn, sec, cs;
        e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C51DC, -1);
        int f;
        Bike25 *b;

        e->m_04f.m_flags &= ~2;
        f = 0;
        if (~r->m_1DF8 && TimeSplit(r->m_1DF8, &mn, &sec, &cs)) {
            s8 *t = (s8 *)Mr3Text(o->m_138, 0x2E);

            if (t && *t) {
                func_800401FC(o, d, e, D_800C51EC, t, mn, sec, cs);
                f = 1;
                e->m_04f.m_flags |= 2;
            }
        }
        e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5200, -1);
        if (f) {
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        b = Bike25At(r, o->m_148);
        e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5210, -1);
        if (b) {
            int n;

            e->m_04f.m_flags |= 2;
            n = r->m_04 - b->m_40;
            if (n >= 2) {
                s8 *t = (s8 *)Mr3Text(o->m_138, 0x4C);

                if (t && *t) {
                    char *p = IntToStr(&D_800D4798, n);

                    *p = ' ';
                    do {
                        strcpy(p + 1, (char *)t);
                    } while (0);
                    func_800401FC(o, d, e, &D_800D4798);
                } else {
                    e->m_04f.m_flags &= ~2;
                }
            } else if (n == 1) {
                s8 *t = (s8 *)Mr3Text(o->m_138, 0x2D);

                if (t && *t) {
                    func_800401FC(o, d, e, (char *)t);
                } else {
                    e->m_04f.m_flags &= ~2;
                }
            } else {
                e->m_04f.m_flags &= ~2;
            }
        } else {
            e->m_04f.m_flags &= ~2;
        }
    } else if (!strcmp(d->m_name, D_800C5220)) {
        int i, n, laps, last, mn, sec, cs;
        u32 sum;

        for (i = 0; i < 5; i++) {
            sprintf(buf, D_800C5138, i + 1);
            e3[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e3[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C5230, i + 1);
            e2[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e2[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C501C, i + 1);
            e1[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e1[i]->m_04f.m_flags &= ~2;
            if (i == 0) {
                e1[0]->m_0C = 0xFFFF;
            }
            sprintf(buf, D_800C523C, i + 1);
            e4[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e4[i]->m_04f.m_flags &= ~2;
            if (i == 0) {
                e4[0]->m_0C = 0xFFFF;
            }
        }
        // first declared here, after the first loop: its pseudo then comes after the loop's
        // hoisted addresses and its spill slot after theirs (0xFC), as the original's (group D61)
        u32 first = -1;
        laps = o->m_148;
        last = laps - 1;
        func_80040178(o, d, D_800C524C, D_800C5114, laps);
        func_80040178(o, d, D_800C5258, D_800C5114, r->m_04);
        func_80040178(o, d, D_800C5264, r->m_10->m_574);
        strupr(&D_800D4798);
        // n = 0 after the calls: scheduled after the first call's arguments, as the original's
        n = 0;
        for (i = 0; i < 5; i++) {
            int k = last;
            Bike25 *b = Bike25At(r, i);

            if (b && (b->m_00 >> 6) & 1) {
                sum = 0;
                done[i] = 1;
                do {
                    u32 t = r->m_F4[i][k];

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
            qsort(list, n, 4, func_80043150);
        }
        if (n > 0) {
            for (i = 0; i < n; i++) {
                u32 v = list[i];
                int k = v & 0xFF;
                Bike25 *b;

                sum = v >> 8;
                b = Bike25At(r, k);

                BIKENAME25(o, d, e1[i], b);
                e1[i]->m_04f.m_flags |= 2;
                if (done[k]) {
                    // dt set in an if/else (and no do around the else arm's store): this arm's
                    // flags build their own -0x800 and the else arm's reuse e1's, as the original's
                    // (group D63)
                    u32 dt;

                    if (first == (u32)-1) {
                        dt = sum;
                        first = dt;
                    } else {
                        dt = sum - first;
                    }
                    if (TimeSplit(dt, &mn, &sec, &cs)) {
                        func_800401FC(o, d, e4[i], D_800C5044, mn, sec, cs);
                        e4[i]->m_04f.m_flags |= 2;
                    }
                } else {
                    func_800401FC(o, d, e4[i], D_800C5054);
                    e4[i]->m_04f.m_flags |= 2;
                }
                e3[i]->m_04f.m_flags |= 2;
                e2[i]->m_04f.m_flags |= 2;
            }
        }
    } else if (!strcmp(d->m_name, D_800C527C)) {
        int mn, sec, cs;
        Duel25 *p = (Duel25 *)o->m_148;
        int a = p->m_00;
        int c = p->m_01;
        Bike25 *b0 = Bike25At(r, a);
        Bike25 *b1 = Bike25At(r, c);
        GameState *sa;
        EntryData *t;

        e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C528C, -1);
        BIKENAME25(o, d, e, b0);
        e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5298, -1);
        BIKENAME25(o, d, e, b1);
        sa = CARDS25(a);
        func_80040344(o, d, D_800C52A4, sa->m_seats[0].m_01);
        func_80040344(o, d, D_800C52B0, CARDS25(c)->m_seats[0].m_01);
        // The sprites' entries as block locals: they don't live across a call, so they stay in
        // $a3, as the original's; e (the names' and the time's) takes $s1 (group D61)
        {
            MenuEntry *e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C52BC, -1);

            if (o->m_158) {
                e->m_04 |= 2;
                PageSetSprite(d, (Cobjet *)e, o->m_144[sa->m_seats[0].m_01]);
            } else {
                e->m_04 &= ~2;
            }
        }
        {
            MenuEntry *e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C52CC, -1);

            if (o->m_158) {
                e->m_04 |= 2;
                PageSetSprite(d, (Cobjet *)e, o->m_144[CARDS25(c)->m_seats[0].m_01]);
            } else {
                e->m_04 &= ~2;
            }
        }
        t = ((MenuEntry *)CobjetListFind(d->m_objects, D_800C52DC, -1))->m_10;
        t->m_0C[0] = p->m_02 + '1';
        t->m_0C[1] = 0;
        t = ((MenuEntry *)CobjetListFind(d->m_objects, D_800C52EC, -1))->m_10;
        t->m_0C[0] = p->m_03 + '1';
        t->m_0C[1] = 0;
        e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C52FC, -1);
        TimeSplit(p->m_08 - p->m_04, &mn, &sec, &cs);
        if (mn > 0) {
            func_800401FC(o, d, e, D_800C5044, mn, sec, cs);
        } else {
            func_800401FC(o, d, e, D_800C530C, sec, cs);
        }
    } else if (!strcmp(d->m_name, D_800C5318)) {
        int i = o->m_148;
        Bike25 *b = Bike25At(r, i);

        if (b) {
            int mn, sec, cs;
            e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C51DC, -1);
            MenuEntry *e5;
            GameState *sl;

            e->m_04f.m_flags &= ~2;
            if (!D_800D5F6C) {
                int k = o->m_138->m_race->m_laps - 1;
                u32 best = -1;

                for (; k >= 0; k--) {
                    u32 t = r->m_F4[i][k];

                    if (t && t != (u32)-1 && (best == (u32)-1 || t < best)) {
                        best = t;
                    }
                }
                if (best && TimeSplit(best, &mn, &sec, &cs)) {
                    s8 *t = (s8 *)Mr3Text(o->m_138, 0x2E);

                    if (t && *t) {
                        func_800401FC(o, d, e, D_800C51EC, t, mn, sec, cs);
                        e->m_04f.m_flags |= 2;
                    }
                }
            }
            sl = CARDS25(i);
            func_80040344(o, d, D_800C5328, sl->m_seats[0].m_01);
            {
                MenuEntry *e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C52BC, -1);

                if (o->m_158) {
                    e->m_04 |= 2;
                    PageSetSprite(d, (Cobjet *)e, o->m_144[sl->m_seats[0].m_01]);
                } else {
                    e->m_04 &= ~2;
                }
            }
            e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5298, -1);
            BIKENAME25(o, d, e, b);
            if (r->m_40[i] != -1) {
                func_80040178(o, d, D_800C5334, D_800C5114, r->m_40[i] + 1);
                e->m_04f.m_flags |= 2;
            } else {
                e->m_04f.m_flags &= ~2;
            }
            // The last entries' own variable (group D61)
            MenuEntry *en = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5340, -1);
            en->m_04f.m_flags &= ~2;
            e5 = (MenuEntry *)CobjetListFind(d->m_objects, D_800C534C, -1);
            e5->m_04f.m_flags &= ~2;
            if (b->m_50 != -1) {
                if (D_800C9EE0[b->m_50].m_10 >= 2) {
                    // The text and the count read into locals first, in that order, with
                    // D_800C5118 unsized (its address split): sched1 places the format's lui
                    // after the count's address, as the original (group D65)
                    s8 *t = (s8 *)Mr3Text(o->m_138, 4);
                    int c = D_800C9EE0[b->m_50].m_10;
                    func_800401FC(o, d, en, D_800C5118, c, t);
                    en->m_04f.m_flags |= 2;
                    func_8004041C(o, d, D_800C5358);
                } else {
                    func_8004047C(o, d, D_800C5358);
                }
                if (D_800C9EE0[b->m_50].m_0C != -1) {
                    func_80040234(o, d, e5, D_800C9EE0[b->m_50].m_0C + 0xE);
                    e5->m_04f.m_flags |= 2;
                }
            }
        } else {
            o->m_150 = 0;
        }
    } else if (!strcmp(d->m_name, D_800C5364)) {
        e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C51DC, -1);

        if (~r->m_1DF8 && gGameTrack != 13) {
            s8 *t = (s8 *)Mr3Text(o->m_138, 0x2E);

            TimeToStr(&D_800D4798, r->m_1DF8, 0);
            if (t && *t) {
                func_800401FC(o, d, e, D_800C5374, t, &D_800D4798);
            } else {
                func_800401FC(o, d, e, D_800C537C, &D_800D4798);
            }
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C5388, -1);
        if (gGameMode == 2 || gGameMode == 0) {
            e->m_04f.m_flags &= ~2;
        } else {
            s8 *t;
            // The buffer's address in a variable for the number and the
            // empty string (the call after them takes it as a constant):
            // set into a pseudo, it is the one already in $s2 for a later
            // call's stack argument, as the original's (113 to 108
            // aligned, the original's 1551 instructions)
            char *buf = &D_800D4798;

            if ((u32)r->m_04 < 2) {
                t = (s8 *)Mr3Text(o->m_138, 0x4B);
            } else {
                t = (s8 *)Mr3Text(o->m_138, 0x4C);
            }

            if (t && *t) {
                char *p = IntToStr(buf, r->m_04);

                *p = ' ';
                strcpy(p + 1, (char *)t);
            } else {
                *buf = 0;
            }
            func_800401FC(o, d, e, &D_800D4798);
        }
        if (gSpeedUnits) {
            func_80040178(o, d, D_800C5394, r->m_10->m_57C);
        } else {
            func_80040178(o, d, D_800C5394, r->m_10->m_580);
        }
        strcpy(&D_800D4798, r->m_10->m_578);
        strupr(&D_800D4798);
        func_80040178(o, d, D_800C534C, D_800C53A0, &D_800D4798);
        strcpy(&D_800D4798, r->m_10->m_574);
        strupr(&D_800D4798);
        func_80040178(o, d, D_800C53A8, &D_800D4798);
    } else if (!strcmp(d->m_name, D_800C53B4)) {
        int i = o->m_148;
        Bike25 *b = Bike25At(r, i);
        MenuEntry *e = (MenuEntry *)CobjetListFind(d->m_objects, D_800C52BC, -1);
        int k;
        u32 best;
        char *buf6;

        if (o->m_158) {
            // the slot's address first: it takes $v1 and the flags $v0, as the original's
            GameState *g = CARDS25(i);

            e->m_04 |= 2;
            PageSetSprite(d, (Cobjet *)e, o->m_144[g->m_seats[0].m_01]);
        } else {
            e->m_04 &= ~2;
        }
        k = b->m_40 - 1;
        best = -1;
        if (k >= 8) {
            k = 7;
        }
        for (; k >= 0; k--) {
            u32 t = r->m_F4[i][k];

            if (t && t != (u32)-1 && (best == (u32)-1 || t < best)) {
                best = t;
            }
        }
        D_800D4798 = 0;
        buf6 = &D_800D4798;
        if (best != (u32)-1) {
            TimeToStr(buf6, best, 0);
            func_80040178(o, d, D_800C51DC, buf6)->m_04f.m_flags |= 2;
        } else {
            func_8004047C(o, d, D_800C51DC);
        }
        if (b->m_50 != -1) {
            func_80040178(o, d, D_800C5328, D_800C9EE4[b->m_50].m_00);
        }
        func_80040178(o, d, D_800C5298, b->m_48);
    } else if (!strcmp(d->m_name, D_800C53C4)) {
        int i;

        func_80040178(o, d, D_800C5264, r->m_10->m_574);
        for (i = 0; i < 5; i++) {
            sprintf(buf, D_800C5010, i + 1);
            e1[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e1[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C53D4, i + 1);
            e2[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e2[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C501C, i + 1);
            e3[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e3[i]->m_04f.m_flags &= ~2;
        }
        for (i = 0; i < 5; i++) {
            int k = (&D_800D5F70)[i];

            if (k != -1) {
                Bike25 *b = Bike25At(r, k);

                if ((b->m_00 >> 6) & 1) {
                    func_800401FC(o, d, e3[i], b->m_48);
                    e3[i]->m_04f.m_flags |= 2;
                    e2[i]->m_04f.m_flags |= 2;
                    e1[i]->m_04f.m_flags |= 2;
                }
            }
        }
    }
    if (o->m_141 == -1) {
        o->m_141 = 0;
    }
}

void GameMenuKeysInit(GameMenuKeys *l) {
    GameMenuKey *e = l->m_keys;
    int i;

    for (i = 6; i != 0; i--) {
        e->m_bits.m_e = 0;
        e->m_bits.m_key = 0;
        e->m_00 = 0;
        e->m_04 = -1;
        e->m_bits.m_d = 0;
        e->m_0C = -1;
        e->m_bits.m_a = 0;
        e->m_bits.m_c = 0;
        e++;
    }
    l->m_00 = -1;
    l->m_04 = -1;
    l->m_count = 0;
    l->m_current = -1;
    l->m_found = -1;
}

/* An entry added; returns its index. */
int GameMenuKeysAdd(GameMenuKeys *l, int key, void *a, int f, int b, int c, int x, int y, int z) {
    if (l->m_count < 5) {
        GameMenuKey *e = &l->m_keys[l->m_count];

        // The plain fields' stores between the bitfields' keep the flags word stored three
        // times, as the original (GCC drops a word's store when the next one follows).
        e->m_00 = (int)a;
        e->m_bits.m_e = 1;
        e->m_bits.m_key = key;
        e->m_bits.m_f = f;
        e->m_04 = b;
        e->m_bits.m_d = b != -1;
        e->m_0C = c;
        e->m_bits.m_b = z;
        e->m_bits.m_a = y;
        e->m_bits.m_c = x;
        l->m_count++;
    }
    return l->m_count - 1;
}

/* The first entry from i on that's on (m_e) and set (m_00). */
int GameMenuKeysFindFrom(GameMenuKeys *l, int i) {
    int r = 0;

    if (l->m_count > 0 && i >= 0 && i < l->m_count) {
        while (!l->m_keys[i].m_bits.m_e || !l->m_keys[i].m_00) {
            if (++i >= l->m_count) {
                goto done;
            }
        }
        l->m_found = i;
        r = 1;
    }
done:
    return r;
}

int GameMenuKeysFindNext(GameMenuKeys *l) {
    int r = 0;

    if (l->m_00 != -1 && l->m_04 != -1 && l->m_current >= l->m_04) {
        r = GameMenuKeysFindFrom(l, l->m_00);
    } else if (l->m_current < l->m_count - 1) {
        r = GameMenuKeysFindFrom(l, l->m_current + 1);
    }
    return r;
}

int GameMenuKeysFindCurrent(GameMenuKeys *l) {
    int k = (int)l->m_owner->m_A0->m_page;
    int i = -1;

    if (k) {
        GameMenuKey *e;

        i = 5;
        e = &l->m_keys[4];
        if (l->m_keys[5].m_00 != k) {
        next:
            if (--i >= 0) {
                if (e->m_00 != k) {
                    e--;
                    goto next;
                }
            }
        }
    }
    l->m_current = i;
    return i;
}

GameMenuKey *GameMenuKeysCurrent(GameMenuKeys *l) {
    if (l->m_current != -1) {
        return &l->m_keys[l->m_current];
    }
    return 0;
}

GameMenuKey *GameMenuKeysFind(GameMenuKeys *l, int key) {
    GameMenuKey *e;
    int i;

    for (i = 0, e = l->m_keys; i < 6; i++) {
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

int func_80044CBC(void) {
    return 1;
}

CModuleKeep *CModuleKeepInit(CModuleKeep *k) {
    CModuleInit(k);
    k->m_vtable = (ModuleVtEntry *)&gCModuleKeepVtableS;
    k->m_70 = 0;
    k->m_74 = 0;
    k->m_78 = 0;
    k->m_7C = 0;
    k->m_80 = 0;
    return k;
}

void CModuleKeepStart(CModuleKeep *k, int a) {
    Clear25();
    CobjetAnglesClear();
    CModuleStart(k, a);
}

void CModuleKeepCreate(CModuleKeep *k) {
    Clear25();
    CModuleCreate(k);
}

int CModuleKeepDraw(CModuleKeep *k) {
    Restore25(k);
    return 1;
}

int CModuleKeepFrame(CModuleKeep *k) {
    Restore25(k);
    if ((k->m_00b >> 7) && k->m_74) {
        CobjetListFindTops((CobjetList *)k->m_74);
    }
    k->m_04++;
    return 1;
}

void CModuleKeepStop(CModuleKeep *k) {
    Restore25(k);
}

void CModuleKeepDestroy(CModuleKeep *k) {
    Restore25(k);
    CModuleDestroy(k);
}

int CModuleKeepDetach(CModuleKeep *k) {
    return 1;
}

int CModuleKeepSetLayoutV(CModuleKeep *k, int force, int mode, va_list ap) {
    return DisplaySetLayout(DisplayTableGetDisplay(&gDisplayTable, k->m_display), force, mode, ap);
}

int CModuleKeepSetLayout(CModuleKeep *k, int force, int mode, ...) {
    va_list ap;

    va_start(ap, mode);
    return CModuleKeepSetLayoutV(k, force, mode, ap);
}

void CModuleKeepDelete(CModuleKeep *k, int flags) {
    CModuleDelete(k, flags);
}

ModuleRunner *ModuleRunnerInit(ModuleRunner *o) {
    ModuleMsg *t = o->m_msgs;
    int i = 7;

    do {
        ModuleMsgInit(t);
        t++;
    } while (--i != -1);
    ModuleSlotsInit(&o->m_slots);
    o->m_2A4 = -1;
    o->m_2A8 = -1;
    o->m_2AC = -1;
    o->m_2B0 = -1;
    o->m_2A0 = 0;
    o->m_list = 0;
    o->m_29C = 0;
    return o;
}

void ModuleRunnerDelete(ModuleRunner *o, int flags) {
    ModuleRunnerRemoveKind(o, 0x13);
    ModuleSlotsDelete(&o->m_slots, 2);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

/* The timer ticked, and the frame's time and the first kept. */
void ModuleRunnerTick(ModuleRunner *o, int a) {
    int t;

    if (a) {
        TimerStart((Timer *)&gTimerSmall);
    } else {
        TimerUpdate((Timer *)&gTimerSmall);
    }
    t = o->m_2AC;
    o->m_2A8 = t;
    o->m_2AC = gTimerNow.m_t;
    if (t == -1) {
        o->m_2A8 = o->m_2AC;
    }
    o->m_2A4 = o->m_2AC - o->m_2A8;
    if (o->m_2B0 == -1) {
        o->m_2B0 = o->m_2AC;
    }
}

ModuleMsg *ModuleMsgInit(ModuleMsg *t) {
    t->m_24 = 0;
    t->m_00 = 1;
    return t;
}

/* The first free item of eight, set up: its values by its kind follow. */
ModuleMsg *ModuleRunnerPost(ModuleMsg *p, int a, int b, int kind, ...) {
    ModuleMsg *t = 0;
    va_list ap;
    int i = 0;
    int x;

    while (!t) {
        if (i >= 8) {
            break;
        }
        if (p->m_00 == 1) {
            t = p;
        }
        p++;
        i++;
    }
    va_start(ap, kind);
    if (t) {
        t->m_00 = 0;
        t->m_0C = kind;
        t->m_04 = b;
        t->m_10 = a;
        t->m_08 = gTimerNow.m_t;
        switch (kind) {
        case 0:
            break;
        case 1:
            t->m_14 = (CModule *)va_arg(ap, int);
            break;
        case 2:
            t->m_18 = va_arg(ap, int);
            t->m_1C = va_arg(ap, int);
            t->m_20 = (int *)va_arg(ap, int);
            t->m_24 = va_arg(ap, int);
            break;
        case 3:
        case 4:
        case 5:
            t->m_14 = (CModule *)va_arg(ap, int);
            t->m_20 = (int *)va_arg(ap, int);
            break;
        case 8:
            t->m_28 = (ModuleSlotsOwner *)va_arg(ap, int);
            t->m_2C = 0;
            if (t->m_28) {
                int *q = t->m_30;

            more:
                x = va_arg(ap, int);
                if (x) {
                    *(int *)((char *)q + (t->m_2C++ << 2)) = x;
                    goto more;
                }
            }
            break;
        }
    }
    return t;
}

// The word after its jump table, the end of this file's .rodata
extern "C" const int D_800B74B0 __attribute__((section(".rodata"))) = 0;

// An empty string after the others, which nothing reads (splat joins it to D_800C53D4)
char D_800C53E4[] = "";

/* The end of the file's data: the vtables (GCC 2 writes them after the file's other data), with
   a zero table between them (CModuleGameMenuInit's m_60). */
// clang-format off
#define VT24(fn) {0, 0, (int (*)(void *))fn}
ModuleVtEntry gCModuleGameMenuVtable[26] = {
    {0, 0, 0},
    VT24(CModuleGameMenuDelete),
    VT24(CModuleGameMenuCreate),
    VT24(CModuleGameMenuStart),
    VT24(CModuleGameMenuDraw),
    VT24(CModuleGameMenuFrame),
    VT24(CModuleGameMenuStop),
    VT24(CModuleGameMenuDestroy),
    VT24(func_8003FF44),
    VT24(func_8003FF3C),
    VT24(func_8003FF34),
    VT24(func_8003FF2C),
    VT24(func_8003FF24),
    VT24(func_80044CBC),
    VT24(func_8003FF14),
    VT24(func_8003FF0C),
    VT24(func_8003FF04),
    VT24(func_8003FEFC),
    VT24(CModuleGameMenuDisplayOn),
    VT24(CModuleGameMenuDisplayOff),
    VT24(CModuleGameMenuAttach),
    VT24(CModuleGameMenuDetach),
    VT24(CModuleSetActive),
    VT24(CModuleSetVisible),
    VT24(func_8003FE78),
    VT24(CModuleGameMenuInitScene),
};
int D_800C54B8_def[76] asm("D_800C54B8") = {0};
ModuleVtEntry gCModuleKeepVtable[25] = {
    {0, 0, 0},
    VT24(CModuleKeepDelete),
    VT24(CModuleKeepCreate),
    VT24(CModuleKeepStart),
    VT24(CModuleKeepDraw),
    VT24(CModuleKeepFrame),
    VT24(CModuleKeepStop),
    VT24(CModuleKeepDestroy),
    VT24(func_8003FF44),
    VT24(func_8003FF3C),
    VT24(func_8003FF34),
    VT24(func_8003FF2C),
    VT24(func_8003FF24),
    VT24(func_8003FF1C),
    VT24(func_8003FF14),
    VT24(func_8003FF0C),
    VT24(func_8003FF04),
    VT24(func_8003FEFC),
    VT24(func_8003FEF4),
    VT24(CModuleDisplayOff),
    VT24(func_8003FEEC),
    VT24(CModuleKeepDetach),
    VT24(CModuleSetActive),
    VT24(CModuleSetVisible),
    VT24(func_8003FE78),
};
#undef VT24
// clang-format on
