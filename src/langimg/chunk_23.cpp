#include "common.h"

/* A class of named objects with a state machine (the vtable D_800C4EA8),
 * written as plain functions on a struct
 * (docs/matching/issue-24-langimg-chunk23.md). */

extern "C" {
// A GCC 2 vtable entry
struct VtEntry {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

struct NamedOwner;

// The object (its size isn't known here)
struct Named {
    unsigned m_on : 1; // 0x00 bit 0
    unsigned m_b1 : 1;
    unsigned m_b2 : 2;
    unsigned m_used : 1; // bit 4
    unsigned m_b5 : 1;   // bit 5
    unsigned m_b6 : 1;
    unsigned m_b7 : 1; // bit 7
    int m_04;
    int m_08;
    int m_0C;
    int m_10;
    u8 m_14[4];
    int m_state;       // 0x18: -1 when idle
    char m_name[0x40]; // 0x1C
    int m_id;          // 0x5C
    int m_60;
    int m_64;
    VtEntry *m_vtable; // 0x68
    int m_6C;
    int m_70, m_74, m_78, m_7C, m_80;
    u8 m_84[0x18];
    void *m_9C;
    void *m_A0;
    int m_A4;
    u8 m_A8[4]; // a list (chunk_25's)
    int m_AC;
    struct Rec23 {
        int m_00; // a name
        int m_04;
        int m_08;
        int m_0C; // a sound, or -1
        int m_10; // flags
    } m_B0[4];    // what a key starts, by m_130
    u8 m_100[0x30];
    int m_130;
    struct Named *m_134;
    NamedOwner *m_138;
    int m_13C;
    signed char m_140;
    u8 m_141;
    u8 m_142[6];
    int m_148;
    int m_14C;
    int m_150;
    u8 m_154[8];
    int m_15C;
    int m_160;
    int m_164;
    int m_168;
    int m_16C;
    int m_170;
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

// What m_138 points at
struct NamedOwner {
    u8 m_00[0x68];
    VtEntry *m_vtable;
    u8 m_6C[0x288];
    int m_2F4;
    u8 m_2F8[0xC];
    int m_304;
    u8 m_308[0x54];
    int m_35C;
    u8 m_360[0x18];
    int *m_378;
    short *m_37C;
    u8 m_380[0x114];
    int m_494;
};

// What m_A0 points at: two arrays
struct NamedArrays {
    u8 m_00[0x15C];
    int *m_15C;
    int *m_160;
};

// What holds an object list at 0x38
struct Holder {
    u8 m_00[0x38];
    void *m_38;
};

// An array element of 0x74 bytes with an object list at 0x38
struct SceneItem {
    u8 m_00[0x38];
    void *m_38;
    u8 m_3C[0x38];
};

// A script's handler by name (0x2C bytes): the function and its context
struct Handler23 {
    char m_00[0x20];
    void *m_20;
    void *m_24;
    u8 m_28[4];
};
struct Handlers23 {
    u8 m_00[8];
    Handler23 *m_08;
    u8 m_0C[0xC];
    int m_18; // how many
};
// The view a scene shows (chunk_22's)
struct View23 {
    u8 m_00[0x30];
    u8 m_30;
    u8 m_31[3];
    int m_34;
};
// A scene: its items
struct Scene {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x6C];
    Handlers23 m_74; // its script's handlers
    u8 m_90[0x9E0];
    int m_count; // 0xA70
    u8 m_A74[8];
    SceneItem *m_items; // 0xA7C
    char **m_A80;
    char **m_A84;
    u8 m_A88[8];
    int m_A90;
    int m_A94;
    u8 m_A98[4];
    u8 *m_A9C;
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

extern VtEntry D_800C4EA8[]; // the vtable
extern char D_800C4EA0[];    // the default name
extern int D_800CAE6C;
extern int D_800CAE60; // the next id
extern int D_800CBC94[1];
void func_8006CA84(int a, int b);
void __builtin_delete(void *p);

void func_8003FC28(Named *o, int i, int j);
Named *func_8003FC94(Named *o);
void func_8003FCF8(Named *o, int flags);
int func_8003FD2C(Named *o);
int func_8003FD4C(Named *o);
void func_8003FD54(Named *o);
int func_8003FD5C(Named *o, int s);
int func_8003FDD4(Named *o);
int func_8003FE1C(Named *o);
void func_8003FE2C(Named *o, const char *name);
void func_8003FE5C(Named *o, int on);
void func_8003FE78(Named *o, int on);
void func_8003F6B8(Scene *s);
void func_8003F740(Scene *s);
void func_8003F314(Scene *s);
void func_8003E3AC(Scene *s);
void func_8003BD5C(Scene *s, int a, int b);
int func_800A6100(const char *a, const char *b, int n);
int func_8003D674(Scene *s, int *sp);
int func_8003D714(Scene *s, int *sp);
int func_8003D73C(Scene *s, int *sp);
int func_8003D7F0(Scene *s, int *sp);
int func_8003D8B4(Scene *s, int *sp);
int func_8003D8FC(Scene *s, int *sp);
int func_8003D924(Scene *s, int *sp);
int func_8003D970(Scene *s, int *sp);
extern char D_800C4DDC[], D_800C4E54[], D_800C4E60[], D_800C4E64[], D_800C4E70[], D_800C4E80[],
    D_800C4E8C[], D_800C4E94[];
int func_80040CC8(Named *o);
void func_8004047C(Named *o, Holder *h, const char *name);
void func_8004041C(Named *o, Holder *h, const char *name);
void func_80040DB8(Named *o);
void func_80040034(Named *o, int a);
void func_800402D0(Named *o, Holder *h, const char *name, int x);
NamedEntry *func_80040178(Named *o, Holder *h, const char *name, int x, ...);
int func_80040C34(Named *o);
NamedEntry *func_80017E10(void *l, const char *name, int len); // by name
void func_80017730(void *l);
void func_8001865C(void *l);
NamedEntry *func_80040234(Named *o, Holder *h, NamedEntry *e, int x);
void func_80040D1C(Named *o);
Named *func_800404D0(Named *o);
void func_8003FF70(SceneEvent *ev, int a, SceneEvent *b);
NamedEntry *func_80040344(Named *o, Holder *h, const char *name, unsigned int k);
int func_8005C424(NamedOwner *w, int x);
void __builtin_vec_delete(void *p);

// A stage (what m_A0 points at)
struct Stage {
    u8 m_00[8];
    int m_08;
    u8 m_0C[0x84];
    int m_90;
    int m_94[9]; // 0x94
    int m_B8, m_BC;
    int *m_C0;
    u8 m_C4[4];
    int m_C8, m_CC, m_D0, m_D4;
    u8 m_D8[4];
    int m_DC;
    u8 m_E0[0x7C];
    int *m_15C;
    int *m_160;
    u8 m_164[0x938];
    u8 *m_A9C;
};

// Seven words copied into a stage's m_A9C + 0x40
struct Seven {
    int m_00[7];
};
extern int D_800D497C; // a Seven, declared small so its address is one la

// The race's settings
struct Config {
    u8 m_00[0x40];
    int m_40, m_44, m_48, m_4C, m_50;
    u8 m_54[0x94];
    int m_E8[9]; // 0xE8
};
extern Config D_800CC030;
extern int D_800D489C;
extern int D_800C9360;
extern int D_800C873C, D_800C4938, D_800C8C68, D_800CBE90, D_800CBE94;
extern char D_800CAB78[]; // a text buffer of 64
extern char D_800CAB78_la __asm__("D_800CAB78");
extern char D_800CABB7;   // its last byte
extern char D_800C4F78[]; // what a text too long becomes
extern int D_800C8D8C;
extern char D_800C4FC8[], D_800C4FD4[];
int func_800A6168(char *buf, const char *fmt, char *ap); // vsprintf
int func_80040A24(Named *o, int *a);
int func_800406E0(Named *o, int a);
int func_80044D0C(
    Named *o,
    int a); // int here: declared void (as chunk_25 defines it), func_800406E0's first loads took other registers
void *__builtin_vec_new(unsigned int n);
void func_800405A0(Named *o);
void func_80040B04(Named *o);
void func_8009D350(void);
void func_8003B484(void *a, int b, int c, int *d, int e, int f);
void func_8003B51C(void *a, int *b, int c, int d);
void func_8003B47C(void *a);
int func_800955C4(int a, const char *name);
void func_8007F2AC(int a, int b, int c);
int func_8008106C(void *p);
void func_80081154(int a, int b);
void func_800811C4(int a, int b, int c);
void func_80044CC4(Named *o);
void func_800449A8(void *p);
extern int D_800C54B8[]; // unsized, so its address is split as the original
extern char D_800C4FB8[];
extern char D_800C4F70[];
int func_800A60AC(const char *a, const char *b);
void func_800AFC0C(int a, Named *o);
void func_8009D3E4(void);
extern int D_800C89E8;
void func_8008107C(int a, int b);
void func_8003EC90(void *a, int b, int c, int d);
Named *func_80078FC4(int *list, int s);
unsigned int strlen(const char *s);
int func_8003FEE4(Named *o);
int func_8003FEEC(Named *o);
int func_8003FEF4(Named *o);
int func_8003FF24(Named *o);
int func_8003FF2C(Named *o);
int func_8003FF34(Named *o);
int func_8003FF3C(Named *o);
int func_8003FF44(Named *o);
int func_8003FF68(Named *o);
void func_8003FEFC(Named *o);
void func_8003FF04(Named *o);
void func_8003FF0C(Named *o);
void func_8003FF4C(Named *o);
int func_8003FF14(Named *o);
int func_8003FF1C(Named *o);
void func_8003FEC4(Named *o, int on);
int func_8003FF54(Named *o);
void func_80040578(Named *o, int flags);
int func_800401FC(Named *o, int a, int b, int c, ...);
int func_8004009C(Named *o, int a, int b, int c, char *ap);
void func_80040E18(Named *o);
extern int D_800D49EC;
void func_8003B734(void *a, int b, int c);
int func_800406A4(Named *o);
void func_80044D70(Named *o);
void *func_80078244(void *p);
void *__builtin_new(unsigned int n);
int func_80040E50(Named *o);
int func_80044DB8(Named *o);
void func_8003B850(void *a, int s);
extern VtEntry D_800C53E8[];
}

void func_8003F6B8(Scene *s) {
    int i;

    for (i = 0; i < s->m_count; i++) {
        func_80017730(s->m_items[i].m_38);
        func_8001865C(s->m_items[i].m_38);
    }
}

// The handler named so, or 0
static inline Handler23 *Find23(Handlers23 *t, const char *name) {
    Handler23 *r = 0;

    if (t->m_08) {
        int i;

        for (i = 0; i < t->m_18; i++) {
            int n = strlen(t->m_08[i].m_00);

            if (n && !func_800A6100(name, t->m_08[i].m_00, n)) {
                r = &t->m_08[i];
                break;
            }
        }
    }
    return r;
}

/* Eight of the script's handlers, found by name, given their functions and
 * the scene; then func_8003F6B8 on the items, func_8003F314, chunk_22's
 * func_8003E3AC and func_8003BD5C with two of the view's values. */
void func_8003F740(Scene *s) {
    Handler23 *h;

    h = Find23(&s->m_74, D_800C4E54);
    h->m_20 = (void *)func_8003D674;
    h->m_24 = s;
    h = Find23(&s->m_74, D_800C4E60);
    h->m_20 = (void *)func_8003D714;
    h->m_24 = s;
    h = Find23(&s->m_74, D_800C4E64);
    h->m_20 = (void *)func_8003D73C;
    h->m_24 = s;
    h = Find23(&s->m_74, D_800C4E70);
    h->m_20 = (void *)func_8003D7F0;
    h->m_24 = s;
    h = Find23(&s->m_74, D_800C4E80);
    h->m_20 = (void *)func_8003D8B4;
    h->m_24 = s;
    h = Find23(&s->m_74, D_800C4DDC);
    h->m_20 = (void *)func_8003D8FC;
    h->m_24 = s;
    h = Find23(&s->m_74, D_800C4E8C);
    h->m_20 = (void *)func_8003D924;
    h->m_24 = s;
    h = Find23(&s->m_74, D_800C4E94);
    h->m_20 = (void *)func_8003D970;
    h->m_24 = s;
    func_8003F6B8(s);
    func_8003F314(s);
    func_8003E3AC(s);
    func_8003BD5C(s, ((View23 *)s->m_A80)->m_30 >> 4, ((View23 *)s->m_A80)->m_34);
}

/* A sound from the first table by j, or from the second by i when j is -1, played unless -1. */
void func_8003FC28(Named *o, int i, int j) {
    int *a = (int *)o->m_15C;
    int *b;
    int s;

    if (!a || !(b = (int *)o->m_160)) {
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
            func_8006CA84(s, 0x7F);
        }
    } while (0);
}

/* The constructor (its vtable D_800C4EA8). */
Named *func_8003FC94(Named *o) {
    o->m_vtable = D_800C4EA8;
    o->m_04 = o->m_10 = *(int *)o = 0;
    o->m_0C = -1;
    o->m_state = -1;
    o->m_60 = 0;
    o->m_64 = 0;
    o->m_b7 = 1;
    func_8003FE2C(o, D_800C4EA0);
    return o;
}

void func_8003FCF8(Named *o, int flags) {
    o->m_vtable = D_800C4EA8;
    if (flags & 1) {
        __builtin_delete(o);
    }
}

int func_8003FD2C(Named *o) {
    o->m_08 = D_800CAE6C;
    o->m_b7 = 1;
    return 1;
}

int func_8003FD4C(Named *o) {
    return 1;
}

void func_8003FD54(Named *o) {
}

/* Starts state s, if idle and it exists: the virtual call 18. */
int func_8003FD5C(Named *o, int s) {
    int r = 0;

    if (o->m_state == -1 && s >= 0 && s < 1 && D_800CBC94[s]) {
        o->m_state = s;
        r = VCALL(o, 18);
    }
    return r;
}

/* Stops the state: the virtual call 19. */
int func_8003FDD4(Named *o) {
    VCALL(o, 19);
    o->m_state = -1;
    return 1;
}

int func_8003FE1C(Named *o) {
    o->m_state = -1;
    return 1;
}

void func_8003FE2C(Named *o, const char *name) {
    strncpy(o->m_name, name, 0x3F);
    o->m_name[0x3F] = 0;
}

void func_8003FE5C(Named *o, int on) {
    o->m_on = on;
}

/* Marks the object used, and numbers it. */
void func_8003FE78(Named *o, int on) {
    if (on) {
        o->m_used = 1;
        o->m_b5 = on;
        o->m_id = D_800CAE60++;
    }
}

void func_8003FEC4(Named *o, int on) {
    o->m_b1 = on;
}

int func_8003FEE4(Named *o) {
    return 1;
}

int func_8003FEEC(Named *o) {
    return 1;
}

int func_8003FEF4(Named *o) {
    return 1;
}

void func_8003FEFC(Named *o) {
}

void func_8003FF04(Named *o) {
}

void func_8003FF0C(Named *o) {
}

int func_8003FF14(Named *o) {
    return 0;
}

int func_8003FF1C(Named *o) {
    return 0;
}

int func_8003FF24(Named *o) {
    return 1;
}

int func_8003FF2C(Named *o) {
    return 1;
}

int func_8003FF34(Named *o) {
    return 1;
}

int func_8003FF3C(Named *o) {
    return 1;
}

int func_8003FF44(Named *o) {
    return 1;
}

void func_8003FF4C(Named *o) {
}

int func_8003FF54(Named *o) {
    o->m_04++;
    return 1;
}

int func_8003FF68(Named *o) {
    return 1;
}

void func_8003FF70(SceneEvent *ev, int a, SceneEvent *b) {
    Scene *s = b->m_scene;
    int i;

    if (!ev->m_00) {
        int *q = (int *)(s->m_A9C + 8);
        char **names;

        if (s->m_A90 == 1 || s->m_A90 == 4) {
            names = s->m_A84;
        } else {
            names = s->m_A80;
        }
        if (func_800A60AC(*names, D_800C4F70)) {
            for (i = 0; i < 2; i++) {
                func_8003EC90(s, 12, i, 0);
            }
            q[3] = 1;
            s->m_A94 |= 4;
        }
    }
}

void func_80040034(Named *o, int a) {
    int i;

    o->m_160 = 1;
    o->m_164 = a;
    for (i = 0; i < o->m_16C; i++) {
        func_8003EC90(o->m_A0, 12, i, 0);
    }
}

#ifdef NON_MATCHING
/* Registers: the room's length, which the original loads into $v0 and copies to $a2 for the strncpy the two branches share; GCC loads it into $a2 (4 off). The buffer through a small alias, for its one la. */
/* An entry's text from a format and its arguments, cut to its room. */
int func_8004009C(Named *o, int h, int ent, int fmt, char *ap) {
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
        func_800A6168(buf, (const char *)fmt, ap);
        if (d->m_len < strlen(buf)) {
            int len = d->m_len;

            if (!len) {
                return ent;
            }
            strncpy(d->m_text, D_800C4F78, len + 1);
        } else {
            strncpy(d->m_text, buf, d->m_len + 1);
        }
        d->m_text[d->m_len] = 0;
    }
    return ent;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_23", func_8004009C);
#endif

NamedEntry *func_80040178(Named *o, Holder *h, const char *name, int x, ...) {
    char *ap = (char *)&x + sizeof(x);
    NamedEntry *e = func_80017E10(h->m_38, name, strlen(name));

    func_8004009C(o, (int)h, (int)e, x, ap);
    return e;
}

/* func_8004009C with the rest of the arguments as a list; returns b. */
int func_800401FC(Named *o, int a, int b, int c, ...) {
    char *ap = (char *)&c + sizeof(c);

    func_8004009C(o, a, b, c, ap);
    return b;
}

NamedEntry *func_80040234(Named *o, Holder *h, NamedEntry *e, int x) {
    EntryData *d = e->m_10;

    if (d->m_00 & 0x40000) {
        d->m_08 = o->m_138->m_37C[x];
    } else {
        e = (NamedEntry *)func_800401FC(o, (int)h, (int)e, func_8005C424(o->m_138, x));
    }
    return e;
}

void func_800402D0(Named *o, Holder *h, const char *name, int x) {
    NamedEntry *e = func_80017E10(h->m_38, name, strlen(name));

    if (e) {
        func_80040234(o, h, e, x);
    }
}

NamedEntry *func_80040344(Named *o, Holder *h, const char *name, unsigned int k) {
    NamedEntry *e = func_80017E10(h->m_38, name, strlen(name));

    e->m_flags &= ~2;
    if (k < 8 && D_800C9EE4[k].m_00) {
        func_800401FC(o, (int)h, (int)e, D_800C9EE4[k].m_00);
        e->m_flags |= 2;
    }
    return e;
}

void func_8004041C(Named *o, Holder *h, const char *name) {
    func_80017E10(h->m_38, name, strlen(name))->m_flags |= 2;
}

void func_8004047C(Named *o, Holder *h, const char *name) {
    func_80017E10(h->m_38, name, strlen(name))->m_flags &= ~2;
}

// The subclass's constructor (its vtable D_800C53E8). m_168's store is written after the
// others: the scheduler puts it back with the -1s, and the -1 then takes $a1 as the original's.
Named *func_800404D0(Named *o) {
    func_80044CC4(o);
    o->m_vtable = D_800C53E8;
    func_800449A8(o->m_A8);
    o->m_0C = -1;
    o->m_state = -1;
    o->m_150 = -1;
    o->m_A0 = 0;
    o->m_10 = 0x12;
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
    o->m_b7 = 1;
    func_8003FE2C(o, D_800C4FB8);
    return o;
}

/* A subclass's destructor (its vtable D_800C53E8). */
void func_80040578(Named *o, int flags) {
    o->m_vtable = D_800C53E8;
    func_8003FCF8(o, flags);
}

void func_800405A0(Named *o) {
    ((Stage *)o->m_A0)->m_90 = 0;
    ((Stage *)o->m_A0)->m_94[0] = D_800CC030.m_E8[0];
    ((Stage *)o->m_A0)->m_94[1] = D_800CC030.m_E8[1];
    ((Stage *)o->m_A0)->m_94[2] = D_800CC030.m_E8[2];
    ((Stage *)o->m_A0)->m_94[3] = D_800CC030.m_E8[3];
    ((Stage *)o->m_A0)->m_94[4] = D_800CC030.m_E8[4];
    ((Stage *)o->m_A0)->m_94[5] = D_800CC030.m_E8[5];
    ((Stage *)o->m_A0)->m_94[6] = D_800CC030.m_E8[6];
    ((Stage *)o->m_A0)->m_94[7] = D_800CC030.m_E8[7];
    ((Stage *)o->m_A0)->m_94[8] = D_800CC030.m_E8[8];
    ((Stage *)o->m_A0)->m_C0 = &D_800D489C;
    ((Stage *)o->m_A0)->m_BC = D_800CC030.m_40;
    ((Stage *)o->m_A0)->m_B8 = D_800CC030.m_4C;
    ((Stage *)o->m_A0)->m_C8 = 0x5A;
    ((Stage *)o->m_A0)->m_CC = 0x109;
    ((Stage *)o->m_A0)->m_D0 = 0x19A;
    ((Stage *)o->m_A0)->m_D4 = 0xDF;
}

int func_800406A4(Named *o) {
    func_80044D70(o);
    o->m_9C = func_80078244(__builtin_new(0x194));
    return 1;
}

/* The stage set up: virtual call 25, its numbers and sounds, its two
 * tables (21 and 9 entries). */
int func_800406E0(Named *o, int a) {
    u8 *p = ((Stage *)o->m_A0)->m_A9C;
    int r;
    int *t;

    func_80044D0C(o, a);
    r = VCALL1(o, 25, a);
    func_80040B04(o);
    func_800405A0(o);
    o->m_138 = 0;
    o->m_A4 = 0;
    o->m_134 = o;
    *(Seven *)(p + 0x40) = *(Seven *)&D_800D497C;
    ((Stage *)o->m_A0)->m_DC = 9;
    ((Stage *)o->m_A0)->m_15C = new int[21];
    ((Stage *)o->m_A0)->m_15C[1] = 0;
    ((Stage *)o->m_A0)->m_15C[2] = 1;
    ((Stage *)o->m_A0)->m_15C[3] = 2;
    ((Stage *)o->m_A0)->m_15C[4] = 3;
    ((Stage *)o->m_A0)->m_15C[5] = 4;
    ((Stage *)o->m_A0)->m_15C[6] = 5;
    ((Stage *)o->m_A0)->m_15C[7] = 6;
    ((Stage *)o->m_A0)->m_15C[8] = 7;
    ((Stage *)o->m_A0)->m_15C[9] = 8;
    ((Stage *)o->m_A0)->m_15C[10] = 9;
    ((Stage *)o->m_A0)->m_15C[11] = -1;
    ((Stage *)o->m_A0)->m_15C[12] = -1;
    ((Stage *)o->m_A0)->m_15C[13] = -1;
    ((Stage *)o->m_A0)->m_15C[14] = -1;
    ((Stage *)o->m_A0)->m_15C[15] = -1;
    ((Stage *)o->m_A0)->m_15C[16] = -1;
    ((Stage *)o->m_A0)->m_15C[17] = -1;
    ((Stage *)o->m_A0)->m_15C[18] = -1;
    ((Stage *)o->m_A0)->m_15C[19] = -1;
    ((Stage *)o->m_A0)->m_15C[20] = -1;
    ((Stage *)o->m_A0)->m_160 = new int[9];
    ((Stage *)o->m_A0)->m_160[0] = 7;
    ((Stage *)o->m_A0)->m_160[1] = -1;
    ((Stage *)o->m_A0)->m_160[2] = 3;
    ((Stage *)o->m_A0)->m_160[3] = 1;
    ((Stage *)o->m_A0)->m_160[4] = 9;
    ((Stage *)o->m_A0)->m_160[5] = -1;
    ((Stage *)o->m_A0)->m_160[6] = 0;
    ((Stage *)o->m_A0)->m_160[7] = 7;
    ((Stage *)o->m_A0)->m_160[8] = -1;
    return r;
}

int func_80040A24(Named *o, int *a) {
    func_80078FC4(D_800CBC94, *a);
    ((Stage *)o->m_A0)->m_08 = 9;
    func_8009D350();
    o->m_14C = D_800D489C;
    func_8003B484(o->m_A0, o->m_60, D_800C9360, &o->m_14C, 4, 1);
    func_8003B51C(o->m_A0, &o->m_14C, 4, 1);
    func_8003F740((Scene *)o->m_A0);
    D_800C873C = o->m_70;
    D_800C4938 = o->m_74;
    D_800C8C68 = o->m_78;
    D_800CBE90 = o->m_7C;
    D_800CBE94 = o->m_80;
    return 1;
}

void func_80040B04(Named *o) {
    int v;

    func_8007F2AC(D_800CC030.m_44, (u16)func_800955C4(D_800C8D8C, D_800C4FC8), 0x15E);
    v = (u16)func_800955C4(D_800C8D8C, D_800C4FD4);
    func_8007F2AC(D_800CC030.m_48, v, 1000);
    func_8007F2AC(D_800CC030.m_4C, v, 1000);
    D_800C89E8 = func_8008106C(__builtin_new(0xC));
    func_80081154(D_800C89E8, 5);
    func_800811C4(D_800C89E8, D_800CC030.m_44, 0);
    func_800811C4(D_800C89E8, D_800CC030.m_48, 0);
    func_800811C4(D_800C89E8, D_800CC030.m_4C, 0);
    func_800811C4(D_800C89E8, D_800CC030.m_40, 0);
    func_800811C4(D_800C89E8, D_800CC030.m_50, 0);
    func_8003B47C(o->m_A0);
    func_800405A0(o);
}

int func_80040C34(Named *o) {
    int r = VCALL1(o, 20, 1);
    Named *p = func_80078FC4(D_800CBC94, o->m_state);

    if (p) {
        ((Named *)VCALL1(p, 14, ((int *)o->m_A0)[2]))->m_9C = o->m_9C;
    }
    return r;
}

int func_80040CC8(Named *o) {
    int v = VCALL(o, 21);
    int r = 0;

    if (v) {
        r = func_8003FE1C(o) != 0;
    }
    return r;
}

void func_80040D1C(Named *o) {
    NamedArrays *a;

    if (o->m_9C) {
        __builtin_delete(o->m_9C);
        o->m_9C = 0;
    }
    if ((a = (NamedArrays *)o->m_A0)) {
        if (a->m_15C) {
            __builtin_vec_delete(a->m_15C);
            ((NamedArrays *)o->m_A0)->m_15C = 0;
        }
        if (((NamedArrays *)o->m_A0)->m_160) {
            __builtin_vec_delete(((NamedArrays *)o->m_A0)->m_160);
            ((NamedArrays *)o->m_A0)->m_160 = 0;
        }
    }
}

void func_80040DB8(Named *o) {
    func_800AFC0C(o->m_60, o);
    func_8009D3E4();
    func_80040E18(o);
    if (D_800C89E8) {
        func_8008107C(D_800C89E8, 3);
        D_800C89E8 = 0;
    }
}

void func_80040E18(Named *o) {
    if (D_800D49EC == 10) {
        func_8003B734(o->m_A0, 1, 0);
    }
}

int func_80040E50(Named *o) {
    func_80044DB8(o);
    if (o->m_15C) {
        func_8003B850(o->m_A0, o->m_state);
    }
    return 1;
}

// The keys a scene's menu reads (14 words at its m_A9C + 8)
struct Keys23 {
    int m_00, m_04, m_08, m_0C, m_10, m_14, m_18, m_1C, m_20, m_24, m_28, m_2C, m_30, m_34;
};
// What func_80044C54 gives
struct Cue23 {
    u8 m_00[8];
    int m_08; // time left
    int m_0C;
    int m_10; // flags
};
extern "C" {
void func_80044DFC(Named *o);
void func_8003BF0C(void *s);
void func_8006F7D4(void);
void func_8006F7A0(void);
Cue23 *func_80044C54(void *l);
int func_80044B88(void *l);
int func_80044BF8(void *l);
void func_8003CD30(void *s);
void func_8003CC78(void *s, int name, int a);
void *func_8003CBA0(void *s, const char *name, int a);
int func_800A6818(void);
void func_800A6788(int a, int b);
void func_800A67E8(int a);
void func_80048CFC(NamedOwner *w);
void func_80051A84(int a, NamedOwner *w);
void func_8005C0E4(NamedOwner *w);
Named *func_80078FE8(int *list, int s);
int strncmp(const char *a, const char *b, unsigned int n);
extern int D_800CABB8;
extern int D_800D5EC4;
extern int D_800D5F60;
extern int D_800D6128;
extern char D_800C4FE0[];
extern char D_800C4FE8[];
int func_80040E98(Named *o);
}

static inline int Bit23(int n) {
    return 1 << n;
}

// The scene back to mode 0 and its flags 0 to 3 off
static inline void Reset23(void *p) {
    Scene *t = (Scene *)p;

    t->m_A90 = 0;
    t->m_A84 = 0;
    t->m_A94 = t->m_A94 & ~Bit23(0) & ~Bit23(1) & ~Bit23(2) & ~Bit23(3);
}

#ifdef NON_MATCHING
// 576 of 621 off, nearly all of it one instruction out of place from the start: the original loads the scene's mode
// into the m_64 load's delay slot before the store to m_04 (into $a1), GCC after the store (into $a0); with -fno-gcse
// that part is right but the rest is further off. The keys as references (spilled pointers, as the original), the
// four flag clears through Bit23 (four ands, not one) and the second pointer to the names (on the stack) are the
// original's.
/* The menu's frame: by the scene's mode, the key's record started (mode 0) or the keys read
 * (mode 6: back, a choice, the options), then the scene's flag 0x40 from the state. */
int func_80040E98(Named *o) {
    Keys23 *k;
    char **v;
    char **names;
    int mode;
    int reset;
    int done;
    int quit;
    int on;
    int one;

    func_80044DFC(o);
    k = (Keys23 *)(((Scene *)o->m_A0)->m_A9C + 8);
    func_8003BF0C(o->m_A0);
    {
        Scene *a = (Scene *)o->m_A0;

        a->m_04 = o->m_64;
        mode = a->m_A90;
    }
    o->m_15C = 1;
    reset = 0;
    if (((Scene *)o->m_A0)->m_A90 == 1 || ((Scene *)o->m_A0)->m_A90 == 4) {
        v = ((Scene *)o->m_A0)->m_A84;
    } else {
        v = ((Scene *)o->m_A0)->m_A80;
    }
    names = v;
    done = 0;
    on = 1;
    one = 1;
    switch (mode) {
    case 0: {
        void *l;

        if (o->m_13C == 1) {
            func_8006F7D4();
        }
        if (o->m_13C == 3) {
            Cue23 *c = func_80044C54(o->m_A8);

            if (c && (c->m_10 & ~0xFFF) == 0x4000) {
                func_8006F7D4();
            }
        }
        l = o->m_A8;
        if ((u32)(o->m_13C - 2) < 2) {
            VCALL1(o, 23, 1);
        }
        func_80044BF8(l);
        if (o->m_130 != -1) {
            Named::Rec23 *r = &o->m_B0[o->m_130];

            func_8003CD30(o->m_A0);
            func_8003CC78(o->m_A0, r->m_00, 0);
            reset = 1;
            Reset23(o->m_A0);
            r->m_08 = r->m_04;
            if (r->m_10 & 0xC00) {
                func_8006F7D4();
            }
            if (r->m_10 & 3) {
                if (r->m_0C == -1) {
                    func_800A67E8(0);
                } else {
                    func_800A6788(r->m_0C, 1);
                }
            }
            o->m_130 = -1;
            o->m_13C = 3;
        } else if (o->m_13C == 3) {
            Cue23 *c = func_80044C54(l);

            if (c && !o->m_138->m_35C) {
                int f = c->m_10;
                int end = 0;

                if ((f & 0xC0) && c->m_08 >= 0) {
                    c->m_08 -= D_800D6128;
                    end = c->m_08 < 0;
                }
                if ((f & 0x30) && func_800A6818()) {
                    end = 1;
                }
                if (end && !func_80044B88(l)) {
                    func_8003CBA0(o->m_A0, D_800C4FE0, 0);
                }
            }
        }
        if (o->m_168 == 0) {
            int i;

            for (i = 0; i < o->m_16C; i++) {
                func_8003EC90(o->m_A0, 12, i, (int)func_8003FF70);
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
        func_8003E3AC((Scene *)o->m_A0);
        ((Scene *)o->m_A0)->m_A90 = 3;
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
            o->m_AC = -1;
            if (func_80044B88(o->m_A8)) {
                Reset23(o->m_A0);
            } else {
                done = 1;
            }
        } else if (o->m_13C == 2) {
            done = 1;
            on = 0;
        } else if (k2C) {
            func_8003CC78(o->m_A0, o->m_A4, 0);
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
                o->m_A4 = (int)((Scene *)o->m_A0)->m_A80;
            } else if (!k04) {
                if (k0C || o->m_140) {
                    done = 1;
                    o->m_140 = 0;
                    o->m_170 = 10;
                    o->m_160 = 0;
                } else if (k30) {
                    D_800D49EC = 4;
                    quit = 1;
                } else if (k10) {
                    quit = 1;
                } else if (k14) {
                    D_800D5EC4 = 0;
                    if (*o->m_138->m_378 & 0xA8) {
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
            func_8003B734(o->m_A0, 1, 0);
            func_80048CFC(o->m_138);
        } else {
            if (o->m_138->m_2F4) {
                func_80051A84(o->m_138->m_494, o->m_138);
            }
            if (done) {
                if (on) {
                    func_8006F7A0();
                }
                VCALL1(o->m_138, 22, 1);
                Reset23(o->m_A0);
                VCALL1(o, 22, 0);
                VCALL1(o, 23, 0);
                if (one) {
                    VCALL1(o->m_138, 24, 1);
                    VCALL1(o, 24, 0);
                }
                o->m_15C = 0;
            }
        }
        ((Scene *)o->m_A0)->m_A90 = 0;
        ((Scene *)o->m_A0)->m_A84 = 0;
        func_8003CD30(o->m_A0);
        o->m_13C = 0;
        func_8003EC90(o->m_A0, 0, 0, 0);
        func_8003EC90(o->m_A0, 0, 1, 0);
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

        if (o->m_13C == 1 || o->m_13C == 3) {
            b = 1;
        }
        ((Scene *)o->m_A0)->m_A94 = (((Scene *)o->m_A0)->m_A94 & ~0x40) | (b << 6);
    }
    if (o->m_13C == 3) {
        Cue23 *c = func_80044C54(o->m_A8);

        if (c && (c->m_10 & ~0xFFF) == 0x1000) {
            ((Scene *)o->m_A0)->m_A94 &= ~0x40;
        }
    }
    if (reset && names && !strncmp(*v, D_800C4FE8, 13)) {
        func_8005C0E4(o->m_138);
    }
    if (o->m_state != -1) {
        func_80078FE8(D_800CBC94, o->m_state)->m_14[0] |= 1;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_23", func_80040E98);
#endif
