#include "common.h"
#include "stdarg.h"

/* A list of six entries, a class keeping five globals, an array of eight
 * items (docs/matching/issue-26-langimg-chunk25.md) */

extern "C" {
// An entry's flags: a 20-bit key and six 2-bit fields
struct Bits25 {
    u32 m_a : 2;
    u32 m_b : 2;
    u32 m_c : 2;
    u32 m_d : 2;
    int m_e : 2;
    u32 m_f : 2;
    int m_key : 20;
};
struct Elem25 {
    int m_00;
    int m_04;
    int m_08;
    int m_0C;
    Bits25 m_10;
};
struct Src25 {
    u8 m_00[0xA80];
    int m_A80;
};
struct Own25 {
    u8 m_00[0xA0];
    Src25 *m_A0;
};
struct List25 {
    int m_00;
    int m_04;
    Elem25 m_08[6];
    int m_80; // how many
    int m_84; // the current
    int m_88; // the next found
    Own25 *m_8C;
};
// A class that keeps five globals
struct Keep25 {
    u8 m_00; // its top bit a flag
    u8 m_01[3];
    int m_04;
    u8 m_08[0x10];
    int m_18;
    u8 m_1C[0x4C];
    void *m_68; // the vtable
    u8 m_6C[4];
    int m_70;
    int m_74;
    int m_78;
    int m_7C;
    int m_80;
};
// An item: free (m_00 1), or its kind and values
struct Item25 {
    int m_00;
    int m_04;
    int m_08; // when
    int m_0C; // the kind
    int m_10;
    int m_14;
    int m_18;
    int m_1C;
    int m_20;
    int m_24;
    int m_28;
    int m_2C; // how many of m_30
    int m_30[8];
};
struct Items25 {
    Item25 m_000[8];
    u8 m_280[0x1C];
    int m_29C;
    int m_2A0;
    int m_2A4;
    int m_2A8;
    int m_2AC;
    int m_2B0;
    int m_2B4;
};
struct Time25 {
    int m_t : 30;
    u32 m_f : 2;
};

extern int D_800C873C;
extern int D_800C4938;
extern int D_800C8C68;
extern int D_800CBE90;
extern int D_800CBE94;
extern int D_800C55E8; // stored at 0x68; declared small so its address is one la
extern char D_800CBC94[];
extern int D_800D60E8; // chunk_74's, declared small so its address is one la
extern Time25 D_800D6124;
void __builtin_delete(void *p);
Keep25 *func_8003FC94(Keep25 *k);
void func_8003FCF8(Keep25 *k);
int func_8003FD2C(Keep25 *k);
int func_8003FD4C(Keep25 *k, int a);
void func_8003FD54(Keep25 *k);
void func_8001687C(void);
void func_80017730(int a);
int func_80078FC4(char *t, int a);
void func_80078CCC(int f, int a, char *fmt, va_list ap);
void func_800462A4(Items25 *o, int a);
void func_8004642C(void *p, int a);
void func_80046408(void *p);
void func_800A594C(void *t);
void func_800A59D4(void *t);

void func_800449A8(List25 *l);
int func_80044A14(List25 *l, int key, int a, int f, int b, int c, int x, int y, int z);
int func_80044AFC(List25 *l, int i);
int func_80044B88(List25 *l);
int func_80044BF8(List25 *l);
Elem25 *func_80044C54(List25 *l);
Elem25 *func_80044C80(List25 *l, int key);
int func_80044CBC(void);
Keep25 *func_80044CC4(Keep25 *k);
void func_80044D0C(Keep25 *k, int a);
void func_80044D70(Keep25 *k);
int func_80044DB8(Keep25 *k);
int func_80044DFC(Keep25 *k);
void func_80044E94(Keep25 *k);
void func_80044ED8(Keep25 *k);
int func_80044F34(void);
void func_80044F3C(Keep25 *k, int a, char *fmt, va_list ap);
void func_80044F9C(Keep25 *k, int a, char *fmt, ...);
void func_80044FC8(Keep25 *k);
Items25 *func_80044FE8(Items25 *o);
void func_8004506C(Items25 *o, int flags);
void func_800450C0(Items25 *o, int a);
Item25 *func_80045154(Item25 *t);
Item25 *func_80045168(Item25 *t, int a, int b, int kind, ...);
}

// The five globals set from the object's copies
static inline void Restore25(Keep25 *k) {
    D_800C873C = k->m_70;
    D_800C4938 = k->m_74;
    D_800C8C68 = k->m_78;
    D_800CBE90 = k->m_7C;
    D_800CBE94 = k->m_80;
}

static inline void Clear25(void) {
    D_800C873C = 0;
    D_800C4938 = 0;
    D_800C8C68 = 0;
    D_800CBE90 = 0;
    D_800CBE94 = 0;
}

extern "C" {
// What an entry shows
struct EntryData25 {
    int m_00;
    int m_04;
    short m_08;
    char *m_0C;
};
// An entry found by name in an object list
struct Entry25 {
    int m_00;
    union {
        int m_04; // flags
        struct {
            unsigned m_flags : 11;
        } m_04f;
    };
    u8 m_08[4];
    int m_0C; // its colour
    EntryData25 *m_10;
};
// A definition: its name, its object list
struct Def25 {
    char *m_00;
    u8 m_04[0x34];
    void *m_38;
};
// A scene (chunk_23's Scene)
struct Scene25 {
    u8 m_00[0xA80];
    Def25 *m_A80;
    Def25 *m_A84;
    u8 m_A88[8];
    int m_A90;
};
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
struct Race25 {
    u8 m_00[4];
    int m_04;
};
// The race (chunk_23's NamedOwner)
struct Owner25 {
    u8 m_00[0x378];
    Race25 *m_378;
};
// The object (chunk_23's Named)
struct Named25 {
    unsigned m_b0 : 1;
    int m_b1 : 1;
    unsigned m_b2 : 30;
    u8 m_04[0x9C];
    Scene25 *m_A0;
    u8 m_A4[0x94];
    Owner25 *m_138;
    int m_13C;
    u8 m_140;
    s8 m_141;
    u8 m_142[2];
    int *m_144;
    union {
        int m_148;
        Duel25 *m_148p;
    };
    u8 m_14C[4];
    int m_150;
    int m_154;
    int m_158;
};
// A slot of the cards' state (D_800D4898's at 0x15B0)
struct Slot25 {
    s8 m_00;
    s8 m_01;
    u8 m_02[6];
};
struct Card25 {
    u8 m_00[0x15B0];
    Slot25 m_15B0[5];
};
struct Team25 {
    u8 m_00[0xC];
    int m_0C;
    int m_10;
};
struct Snd25 {
    char *m_00;
    u8 m_04[8];
};
extern int D_800D6100, D_800D60FC;
extern int D_800D5F6C, D_800D5F38, D_800D5F40, D_800D49A8;
extern int D_800D5F70; // five ints, declared small
extern Card25 D_800D4898;
extern Team25 *D_800C9EE0;
extern Snd25 *D_800C9EE4;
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
Def25 *func_8003CBA0(Scene25 *s, const char *name, int dec);
Entry25 *func_80017E10(void *l, const char *name, int len);
Entry25 *func_800401FC(Named25 *o, Def25 *d, Entry25 *e, const char *s, ...);
Entry25 *func_80040178(Named25 *o, Def25 *d, const char *name, ...);
Entry25 *func_80040234(Named25 *o, Def25 *d, Entry25 *e, int x);
Entry25 *func_80040344(Named25 *o, Def25 *d, const char *name, int k);
void func_8004041C(Named25 *o, Def25 *d, const char *name);
void func_8004047C(Named25 *o, Def25 *d, const char *name);
void func_8003A760(Def25 *d, Entry25 *e, int id);
s8 *func_8005C424(Owner25 *w, int x);
int func_800A5CD0(u32 ms, int *m, int *sec, int *cs);
int func_800A5DBC(char *buf, int t, int f);
char *func_800A5F90(char *buf, int n);
void func_800A6344(char *s);
void func_8004316C(Named25 *o, Run25 *r);
}

#ifdef NON_MATCHING
// A bike of the run by its index, if any
static inline Bike25 *Bike25At(Run25 *r, int i) {
    Bike25 *b = 0;

    if (i >= 0) {
        b = &r->m_2E8[i];
    }
    return b;
}

// A bike's name, with its number for some
#define BIKENAME25(o, d, e, b) \
    { \
        int kind = (b)->m_00f.m_kind; \
        if (kind == 1) { \
            func_800401FC(o, d, e, D_800C5274, (b)->m_48, (b)->m_4C); \
        } else { \
            func_800401FC(o, d, e, (b)->m_48); \
        } \
    }

// The cards' state declared 8 bytes long, as -G8 small data: GCC adds the slot's index
// before the table's address, as the original (934 off to 540). A slot is read as the first
// slot of the state 8 bytes on per index (CARDS25(i)->m_15B0[0]): the original keeps
// the base without 0x15B0 and folds 0x15B1 into each load (115 to 113 aligned)
extern Slot25 D_800D4898s[1] __asm__("D_800D4898");
#define CARDS25(i) ((Card25 *)&D_800D4898s[i])
/* The results' screens filled in, each by its definition's name: the
 * player's best lap and place, the places and times of a race, a duel's,
 * a bike's best lap, team and place, the run's best lap and course. */
void func_8004316C(Named25 *o, Run25 *r) {
    char buf[16];
    Entry25 *e3[5];
    Entry25 *e2[5];
    Entry25 *e1[5];
    Entry25 *e4[5];
    u32 list[5];
    int done[5];
    Scene25 *s = o->m_A0;
    Def25 *d;

    if (s->m_A90 == 1 || s->m_A90 == 4) {
        d = s->m_A84;
    } else {
        d = s->m_A80;
    }
    if (o->m_13C != 2 || !d || o->m_b1 >= 0) {
        return;
    }
    if (o->m_150 < 0 || (o->m_150 -= D_800D6100) < 0) {
        o->m_154 = D_800D60FC;
        func_8003CBA0(o->m_A0, D_800C4FE0, 0);
        return;
    }
    if (!o->m_141) {
        return;
    }
    if (!strcmp(d->m_00, D_800C51CC)) {
        int mn, sec, cs;
        Entry25 *e = func_80017E10(d->m_38, D_800C51DC, -1);
        int f;
        Bike25 *b;

        e->m_04f.m_flags &= ~2;
        f = 0;
        if (~r->m_1DF8 && func_800A5CD0(r->m_1DF8, &mn, &sec, &cs)) {
            s8 *t = func_8005C424(o->m_138, 0x2E);

            if (t && *t) {
                func_800401FC(o, d, e, D_800C51EC, t, mn, sec, cs);
                f = 1;
                e->m_04f.m_flags |= 2;
            }
        }
        e = func_80017E10(d->m_38, D_800C5200, -1);
        if (f) {
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        b = Bike25At(r, o->m_148);
        e = func_80017E10(d->m_38, D_800C5210, -1);
        if (b) {
            int n;

            e->m_04f.m_flags |= 2;
            n = r->m_04 - b->m_40;
            if (n >= 2) {
                s8 *t = func_8005C424(o->m_138, 0x4C);

                if (t && *t) {
                    char *p = func_800A5F90(&D_800D4798, n);

                    *p = ' ';
                    do {
                        strcpy(p + 1, (char *)t);
                    } while (0);
                    func_800401FC(o, d, e, &D_800D4798);
                } else {
                    e->m_04f.m_flags &= ~2;
                }
            } else if (n == 1) {
                s8 *t = func_8005C424(o->m_138, 0x2D);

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
    } else if (!strcmp(d->m_00, D_800C5220)) {
        int i, n, laps, last, mn, sec, cs;
        u32 first, sum;

        for (i = 0; i < 5; i++) {
            sprintf(buf, D_800C5138, i + 1);
            e3[i] = func_80017E10(d->m_38, buf, -1);
            e3[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C5230, i + 1);
            e2[i] = func_80017E10(d->m_38, buf, -1);
            e2[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C501C, i + 1);
            e1[i] = func_80017E10(d->m_38, buf, -1);
            e1[i]->m_04f.m_flags &= ~2;
            if (i == 0) {
                e1[0]->m_0C = 0xFFFF;
            }
            sprintf(buf, D_800C523C, i + 1);
            e4[i] = func_80017E10(d->m_38, buf, -1);
            e4[i]->m_04f.m_flags &= ~2;
            if (i == 0) {
                e4[0]->m_0C = 0xFFFF;
            }
        }
        first = -1;
        n = 0;
        laps = o->m_148;
        last = laps - 1;
        func_80040178(o, d, D_800C524C, D_800C5114, laps);
        func_80040178(o, d, D_800C5258, D_800C5114, r->m_04);
        func_80040178(o, d, D_800C5264, r->m_10->m_574);
        func_800A6344(&D_800D4798);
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
                    u32 dt = sum - first;

                    if (first == (u32)-1) {
                        dt = sum;
                        first = dt;
                    }
                    if (func_800A5CD0(dt, &mn, &sec, &cs)) {
                        func_800401FC(o, d, e4[i], D_800C5044, mn, sec, cs);
                        e4[i]->m_04f.m_flags |= 2;
                    }
                } else {
                    func_800401FC(o, d, e4[i], D_800C5054);
                    do {
                        e4[i]->m_04f.m_flags |= 2;
                    } while (0);
                }
                e3[i]->m_04f.m_flags |= 2;
                e2[i]->m_04f.m_flags |= 2;
            }
        }
    } else if (!strcmp(d->m_00, D_800C527C)) {
        int mn, sec, cs;
        Duel25 *p = o->m_148p;
        int a = p->m_00;
        int c = p->m_01;
        Bike25 *b0 = Bike25At(r, a);
        Bike25 *b1 = Bike25At(r, c);
        Entry25 *e;
        Card25 *sa;
        EntryData25 *t;

        e = func_80017E10(d->m_38, D_800C528C, -1);
        BIKENAME25(o, d, e, b0);
        e = func_80017E10(d->m_38, D_800C5298, -1);
        BIKENAME25(o, d, e, b1);
        sa = CARDS25(a);
        do {
            func_80040344(o, d, D_800C52A4, sa->m_15B0[0].m_01);
        } while (0);
        func_80040344(o, d, D_800C52B0, CARDS25(c)->m_15B0[0].m_01);
        e = func_80017E10(d->m_38, D_800C52BC, -1);
        if (o->m_158) {
            e->m_04 |= 2;
            func_8003A760(d, e, o->m_144[sa->m_15B0[0].m_01]);
        } else {
            e->m_04 &= ~2;
        }
        e = func_80017E10(d->m_38, D_800C52CC, -1);
        if (o->m_158) {
            e->m_04 |= 2;
            func_8003A760(d, e, o->m_144[CARDS25(c)->m_15B0[0].m_01]);
        } else {
            e->m_04 &= ~2;
        }
        t = func_80017E10(d->m_38, D_800C52DC, -1)->m_10;
        t->m_0C[0] = p->m_02 + '1';
        t->m_0C[1] = 0;
        t = func_80017E10(d->m_38, D_800C52EC, -1)->m_10;
        t->m_0C[0] = p->m_03 + '1';
        t->m_0C[1] = 0;
        e = func_80017E10(d->m_38, D_800C52FC, -1);
        func_800A5CD0(p->m_08 - p->m_04, &mn, &sec, &cs);
        if (mn > 0) {
            func_800401FC(o, d, e, D_800C5044, mn, sec, cs);
        } else {
            func_800401FC(o, d, e, D_800C530C, sec, cs);
        }
    } else if (!strcmp(d->m_00, D_800C5318)) {
        int i = o->m_148;
        Bike25 *b = Bike25At(r, i);

        if (b) {
            int mn, sec, cs;
            Entry25 *e = func_80017E10(d->m_38, D_800C51DC, -1);
            Entry25 *e5;
            Card25 *sl;

            e->m_04f.m_flags &= ~2;
            if (!D_800D5F6C) {
                int k = o->m_138->m_378->m_04 - 1;
                u32 best = -1;

                for (; k >= 0; k--) {
                    u32 t = r->m_F4[i][k];

                    if (t && t != (u32)-1 && (best == (u32)-1 || t < best)) {
                        best = t;
                    }
                }
                if (best && func_800A5CD0(best, &mn, &sec, &cs)) {
                    s8 *t = func_8005C424(o->m_138, 0x2E);

                    if (t && *t) {
                        func_800401FC(o, d, e, D_800C51EC, t, mn, sec, cs);
                        e->m_04f.m_flags |= 2;
                    }
                }
            }
            sl = CARDS25(i);
            func_80040344(o, d, D_800C5328, sl->m_15B0[0].m_01);
            e = func_80017E10(d->m_38, D_800C52BC, -1);
            if (o->m_158) {
                e->m_04 |= 2;
                func_8003A760(d, e, o->m_144[sl->m_15B0[0].m_01]);
            } else {
                e->m_04 &= ~2;
            }
            e = func_80017E10(d->m_38, D_800C5298, -1);
            BIKENAME25(o, d, e, b);
            if (r->m_40[i] != -1) {
                func_80040178(o, d, D_800C5334, D_800C5114, r->m_40[i] + 1);
                e->m_04f.m_flags |= 2;
            } else {
                e->m_04f.m_flags &= ~2;
            }
            e = func_80017E10(d->m_38, D_800C5340, -1);
            e->m_04f.m_flags &= ~2;
            e5 = func_80017E10(d->m_38, D_800C534C, -1);
            e5->m_04f.m_flags &= ~2;
            if (b->m_50 != -1) {
                if (D_800C9EE0[b->m_50].m_10 >= 2) {
                    func_800401FC(o, d, e, D_800C5118, D_800C9EE0[b->m_50].m_10,
                                  func_8005C424(o->m_138, 4));
                    e->m_04f.m_flags |= 2;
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
    } else if (!strcmp(d->m_00, D_800C5364)) {
        Entry25 *e = func_80017E10(d->m_38, D_800C51DC, -1);

        if (~r->m_1DF8 && D_800D5F38 != 13) {
            s8 *t = func_8005C424(o->m_138, 0x2E);

            func_800A5DBC(&D_800D4798, r->m_1DF8, 0);
            if (t && *t) {
                func_800401FC(o, d, e, D_800C5374, t, &D_800D4798);
            } else {
                func_800401FC(o, d, e, D_800C537C, &D_800D4798);
            }
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        e = func_80017E10(d->m_38, D_800C5388, -1);
        if (D_800D5F40 == 2 || D_800D5F40 == 0) {
            e->m_04f.m_flags &= ~2;
        } else {
            s8 *t;

            if ((u32)r->m_04 < 2) {
                t = func_8005C424(o->m_138, 0x4B);
            } else {
                t = func_8005C424(o->m_138, 0x4C);
            }

            if (t && *t) {
                char *p = func_800A5F90(&D_800D4798, r->m_04);

                *p = ' ';
                strcpy(p + 1, (char *)t);
            } else {
                D_800D4798 = 0;
            }
            func_800401FC(o, d, e, &D_800D4798);
        }
        if (D_800D49A8) {
            func_80040178(o, d, D_800C5394, r->m_10->m_57C);
        } else {
            func_80040178(o, d, D_800C5394, r->m_10->m_580);
        }
        strcpy(&D_800D4798, r->m_10->m_578);
        func_800A6344(&D_800D4798);
        func_80040178(o, d, D_800C534C, D_800C53A0, &D_800D4798);
        strcpy(&D_800D4798, r->m_10->m_574);
        func_800A6344(&D_800D4798);
        func_80040178(o, d, D_800C53A8, &D_800D4798);
    } else if (!strcmp(d->m_00, D_800C53B4)) {
        int i = o->m_148;
        Bike25 *b = Bike25At(r, i);
        Entry25 *e = func_80017E10(d->m_38, D_800C52BC, -1);
        int k;
        u32 best;
        char *buf6;

        if (o->m_158) {
            e->m_04 |= 2;
            func_8003A760(d, e, o->m_144[CARDS25(i)->m_15B0[0].m_01]);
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
            func_800A5DBC(buf6, best, 0);
            func_80040178(o, d, D_800C51DC, buf6)->m_04f.m_flags |= 2;
        } else {
            func_8004047C(o, d, D_800C51DC);
        }
        if (b->m_50 != -1) {
            func_80040178(o, d, D_800C5328, D_800C9EE4[b->m_50].m_00);
        }
        func_80040178(o, d, D_800C5298, b->m_48);
    } else if (!strcmp(d->m_00, D_800C53C4)) {
        int i;

        func_80040178(o, d, D_800C5264, r->m_10->m_574);
        for (i = 0; i < 5; i++) {
            sprintf(buf, D_800C5010, i + 1);
            e1[i] = func_80017E10(d->m_38, buf, -1);
            e1[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C53D4, i + 1);
            e2[i] = func_80017E10(d->m_38, buf, -1);
            e2[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C501C, i + 1);
            e3[i] = func_80017E10(d->m_38, buf, -1);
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
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_25", func_8004316C);
#endif

void func_800449A8(List25 *l) {
    Elem25 *e = l->m_08;
    int i;

    for (i = 6; i != 0; i--) {
        e->m_10.m_e = 0;
        e->m_10.m_key = 0;
        e->m_00 = 0;
        e->m_04 = -1;
        e->m_10.m_d = 0;
        e->m_0C = -1;
        e->m_10.m_a = 0;
        e->m_10.m_c = 0;
        e++;
    }
    l->m_00 = -1;
    l->m_04 = -1;
    l->m_80 = 0;
    l->m_84 = -1;
    l->m_88 = -1;
}

/* An entry added; returns its index. */
int func_80044A14(List25 *l, int key, int a, int f, int b, int c, int x, int y, int z) {
    if (l->m_80 < 5) {
        Elem25 *e = &l->m_08[l->m_80];

        // The plain fields' stores between the bitfields' keep the flags word stored three
        // times, as the original (GCC drops a word's store when the next one follows).
        e->m_00 = a;
        e->m_10.m_e = 1;
        e->m_10.m_key = key;
        e->m_10.m_f = f;
        e->m_04 = b;
        e->m_10.m_d = b != -1;
        e->m_0C = c;
        e->m_10.m_b = z;
        e->m_10.m_a = y;
        e->m_10.m_c = x;
        l->m_80++;
    }
    return l->m_80 - 1;
}

/* The first entry from i on that's on (m_e) and set (m_00). */
int func_80044AFC(List25 *l, int i) {
    int r = 0;

    if (l->m_80 > 0 && i >= 0 && i < l->m_80) {
        while (!l->m_08[i].m_10.m_e || !l->m_08[i].m_00) {
            if (++i >= l->m_80) {
                goto done;
            }
        }
        l->m_88 = i;
        r = 1;
    }
done:
    return r;
}

int func_80044B88(List25 *l) {
    int r = 0;

    if (l->m_00 != -1 && l->m_04 != -1 && l->m_84 >= l->m_04) {
        r = func_80044AFC(l, l->m_00);
    } else if (l->m_84 < l->m_80 - 1) {
        r = func_80044AFC(l, l->m_84 + 1);
    }
    return r;
}

int func_80044BF8(List25 *l) {
    int k = l->m_8C->m_A0->m_A80;
    int i = -1;

    if (k) {
        Elem25 *e;

        i = 5;
        e = &l->m_08[4];
        if (l->m_08[5].m_00 != k) {
        next:
            if (--i >= 0) {
                if (e->m_00 != k) {
                    e--;
                    goto next;
                }
            }
        }
    }
    l->m_84 = i;
    return i;
}

Elem25 *func_80044C54(List25 *l) {
    if (l->m_84 != -1) {
        return &l->m_08[l->m_84];
    }
    return 0;
}

Elem25 *func_80044C80(List25 *l, int key) {
    Elem25 *e;
    int i;

    for (i = 0, e = l->m_08; i < 6; i++) {
        int k2 = e->m_10.m_key;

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

Keep25 *func_80044CC4(Keep25 *k) {
    func_8003FC94(k);
    k->m_68 = (u8 *)&D_800C55E8;
    k->m_70 = 0;
    k->m_74 = 0;
    k->m_78 = 0;
    k->m_7C = 0;
    k->m_80 = 0;
    return k;
}

void func_80044D0C(Keep25 *k, int a) {
    Clear25();
    func_8001687C();
    func_8003FD4C(k, a);
}

void func_80044D70(Keep25 *k) {
    Clear25();
    func_8003FD2C(k);
}

int func_80044DB8(Keep25 *k) {
    Restore25(k);
    return 1;
}

int func_80044DFC(Keep25 *k) {
    Restore25(k);
    if ((k->m_00 >> 7) && k->m_74) {
        func_80017730(k->m_74);
    }
    k->m_04++;
    return 1;
}

void func_80044E94(Keep25 *k) {
    Restore25(k);
}

void func_80044ED8(Keep25 *k) {
    Restore25(k);
    func_8003FD54(k);
}

int func_80044F34(void) {
    return 1;
}

void func_80044F3C(Keep25 *k, int a, char *fmt, va_list ap) {
    func_80078CCC(func_80078FC4(D_800CBC94, k->m_18), a, fmt, ap);
}

void func_80044F9C(Keep25 *k, int a, char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    func_80044F3C(k, a, fmt, ap);
}

void func_80044FC8(Keep25 *k) {
    func_8003FCF8(k);
}

Items25 *func_80044FE8(Items25 *o) {
    Item25 *t = o->m_000;
    int i = 7;

    do {
        func_80045154(t);
        t++;
    } while (--i != -1);
    func_80046408(o->m_280);
    o->m_2A4 = -1;
    o->m_2A8 = -1;
    o->m_2AC = -1;
    o->m_2B0 = -1;
    o->m_2A0 = 0;
    o->m_2B4 = 0;
    o->m_29C = 0;
    return o;
}

void func_8004506C(Items25 *o, int flags) {
    func_800462A4(o, 0x13);
    func_8004642C(o->m_280, 2);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

/* The timer ticked, and the frame's time and the first kept. */
void func_800450C0(Items25 *o, int a) {
    int t;

    if (a) {
        func_800A594C(&D_800D60E8);
    } else {
        func_800A59D4(&D_800D60E8);
    }
    t = o->m_2AC;
    o->m_2A8 = t;
    o->m_2AC = D_800D6124.m_t;
    if (t == -1) {
        o->m_2A8 = o->m_2AC;
    }
    o->m_2A4 = o->m_2AC - o->m_2A8;
    if (o->m_2B0 == -1) {
        o->m_2B0 = o->m_2AC;
    }
}

Item25 *func_80045154(Item25 *t) {
    t->m_24 = 0;
    t->m_00 = 1;
    return t;
}

/* The first free item of eight, set up: its values by its kind follow. */
Item25 *func_80045168(Item25 *p, int a, int b, int kind, ...) {
    Item25 *t = 0;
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
        t->m_08 = D_800D6124.m_t;
        switch (kind) {
        case 0:
            break;
        case 1:
            t->m_14 = va_arg(ap, int);
            break;
        case 2:
            t->m_18 = va_arg(ap, int);
            t->m_1C = va_arg(ap, int);
            t->m_20 = va_arg(ap, int);
            t->m_24 = va_arg(ap, int);
            break;
        case 3:
        case 4:
        case 5:
            t->m_14 = va_arg(ap, int);
            t->m_20 = va_arg(ap, int);
            break;
        case 8:
            t->m_28 = va_arg(ap, int);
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
