#include "common.h"
#include "langimg/mr3.h"
#include "langimg/scene.h"
#include "stdarg.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/module.h"
#include "langimg/timer.h"
#include "langimg/gamestate.h"

/* A list of six entries, a class keeping five globals, an array of eight
 * items (docs/matching/issue-26-langimg-chunk25.md) */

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
struct Snd25 {
    char *m_00;
    u8 m_04[8];
};
extern int D_800D5F6C, gGameTrack, gGameMode;
extern int D_800D5F70; // five ints, declared small
extern Team25 *D_800C9EE0;
extern Snd25 *D_800C9EE4;
extern char D_800D4798;
extern char D_800C4FE0[], D_800C51CC[], D_800C51DC[], D_800C51EC[], D_800C5200[];
extern char D_800C5210[], D_800C5220[], D_800C5138[], D_800C5230[], D_800C501C[];
extern char D_800C523C[], D_800C524C[], D_800C5114[], D_800C5258[], D_800C5264[];
extern char D_800C5274[], D_800C5044[], D_800C5054[], D_800C527C[], D_800C528C[];
extern char D_800C5298[], D_800C52A4[], D_800C52B0[], D_800C52BC[], D_800C52CC[];
extern char D_800C52DC[], D_800C52EC[], D_800C52FC[], D_800C530C[], D_800C5318[];
extern char D_800C5328[], D_800C5334[], D_800C5340[], D_800C534C[], D_800C5118[6];
// D_800C5118 ("%d %s") with its size: 6 bytes, small to cc1 (GameMenuFillResultPages, group D52)
extern char D_800C5358[], D_800C5364[], D_800C5374[], D_800C537C[], D_800C5388[];
extern char D_800C5394[], D_800C53A0[], D_800C53A8[], D_800C53B4[], D_800C53C4[];
extern char D_800C5010[], D_800C53D4[];
int strcmp(const char *a, const char *b);
char *strcpy(char *d, const char *s);
int sprintf(char *buf, const char *fmt, ...);
void qsort(void *b, int n, int size, int (*cmp)(const void *, const void *));
int func_80043150(const void *a, const void *b);
Entry25 *func_800401FC(CModuleGameMenu *o, ScenePage *d, Entry25 *e, const char *s, ...);
Entry25 *func_80040178(CModuleGameMenu *o, ScenePage *d, const char *name, ...);
Entry25 *func_80040234(CModuleGameMenu *o, ScenePage *d, Entry25 *e, int x);
Entry25 *func_80040344(CModuleGameMenu *o, ScenePage *d, const char *name, int k);
void func_8004041C(CModuleGameMenu *o, ScenePage *d, const char *name);
void func_8004047C(CModuleGameMenu *o, ScenePage *d, const char *name);
s8 *Mr3Text(CModuleMr3 *w, int x);
void GameMenuFillResultPages(CModuleGameMenu *o, Run25 *r);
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
// Group D61 (101 -> 56 aligned): first declared after the first loop, the stack arguments in
// locals, the sprites' entries as block locals. Group D63 (56 -> 1 aligned): one e for every
// arm, the run's time split in an if/else, n = 0 after the calls. Left: D_800C5118's lui after
// the count's load (one pair of insns in the other order).
/* The results' screens filled in, each by its definition's name: the
 * player's best lap and place, the places and times of a race, a duel's,
 * a bike's best lap, team and place, the run's best lap and course. */
void GameMenuFillResultPages(CModuleGameMenu *o, Run25 *r) {
    char buf[16];
    Entry25 *e3[5];
    Entry25 *e2[5];
    Entry25 *e1[5];
    Entry25 *e4[5];
    u32 list[5];
    int done[5];
    Scene *s = o->m_A0;
    ScenePage *d;
    // One entry variable for all the arms: its pseudo then sums their references and lives, and the
    // duel's and bike's arms give their bikes $s0 before it, as the original's (group D63)
    Entry25 *e;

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
        e = (Entry25 *)CobjetListFind(d->m_objects, D_800C51DC, -1);
        int f;
        Bike25 *b;

        e->m_04f.m_flags &= ~2;
        f = 0;
        if (~r->m_1DF8 && TimeSplit(r->m_1DF8, &mn, &sec, &cs)) {
            s8 *t = Mr3Text(o->m_138, 0x2E);

            if (t && *t) {
                func_800401FC(o, d, e, D_800C51EC, t, mn, sec, cs);
                f = 1;
                e->m_04f.m_flags |= 2;
            }
        }
        e = (Entry25 *)CobjetListFind(d->m_objects, D_800C5200, -1);
        if (f) {
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        b = Bike25At(r, o->m_148);
        e = (Entry25 *)CobjetListFind(d->m_objects, D_800C5210, -1);
        if (b) {
            int n;

            e->m_04f.m_flags |= 2;
            n = r->m_04 - b->m_40;
            if (n >= 2) {
                s8 *t = Mr3Text(o->m_138, 0x4C);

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
                s8 *t = Mr3Text(o->m_138, 0x2D);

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
            e3[i] = (Entry25 *)CobjetListFind(d->m_objects, buf, -1);
            e3[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C5230, i + 1);
            e2[i] = (Entry25 *)CobjetListFind(d->m_objects, buf, -1);
            e2[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C501C, i + 1);
            e1[i] = (Entry25 *)CobjetListFind(d->m_objects, buf, -1);
            e1[i]->m_04f.m_flags &= ~2;
            if (i == 0) {
                e1[0]->m_0C = 0xFFFF;
            }
            sprintf(buf, D_800C523C, i + 1);
            e4[i] = (Entry25 *)CobjetListFind(d->m_objects, buf, -1);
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
        EntryData25 *t;

        e = (Entry25 *)CobjetListFind(d->m_objects, D_800C528C, -1);
        BIKENAME25(o, d, e, b0);
        e = (Entry25 *)CobjetListFind(d->m_objects, D_800C5298, -1);
        BIKENAME25(o, d, e, b1);
        sa = CARDS25(a);
        func_80040344(o, d, D_800C52A4, sa->m_seats[0].m_01);
        func_80040344(o, d, D_800C52B0, CARDS25(c)->m_seats[0].m_01);
        // The sprites' entries as block locals: they don't live across a call, so they stay in
        // $a3, as the original's; e (the names' and the time's) takes $s1 (group D61)
        {
            Entry25 *e = (Entry25 *)CobjetListFind(d->m_objects, D_800C52BC, -1);

            if (o->m_158) {
                e->m_04 |= 2;
                PageSetSprite(d, (Cobjet *)e, o->m_144[sa->m_seats[0].m_01]);
            } else {
                e->m_04 &= ~2;
            }
        }
        {
            Entry25 *e = (Entry25 *)CobjetListFind(d->m_objects, D_800C52CC, -1);

            if (o->m_158) {
                e->m_04 |= 2;
                PageSetSprite(d, (Cobjet *)e, o->m_144[CARDS25(c)->m_seats[0].m_01]);
            } else {
                e->m_04 &= ~2;
            }
        }
        t = ((Entry25 *)CobjetListFind(d->m_objects, D_800C52DC, -1))->m_10;
        t->m_0C[0] = p->m_02 + '1';
        t->m_0C[1] = 0;
        t = ((Entry25 *)CobjetListFind(d->m_objects, D_800C52EC, -1))->m_10;
        t->m_0C[0] = p->m_03 + '1';
        t->m_0C[1] = 0;
        e = (Entry25 *)CobjetListFind(d->m_objects, D_800C52FC, -1);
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
            e = (Entry25 *)CobjetListFind(d->m_objects, D_800C51DC, -1);
            Entry25 *e5;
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
                    s8 *t = Mr3Text(o->m_138, 0x2E);

                    if (t && *t) {
                        func_800401FC(o, d, e, D_800C51EC, t, mn, sec, cs);
                        e->m_04f.m_flags |= 2;
                    }
                }
            }
            sl = CARDS25(i);
            func_80040344(o, d, D_800C5328, sl->m_seats[0].m_01);
            {
                Entry25 *e = (Entry25 *)CobjetListFind(d->m_objects, D_800C52BC, -1);

                if (o->m_158) {
                    e->m_04 |= 2;
                    PageSetSprite(d, (Cobjet *)e, o->m_144[sl->m_seats[0].m_01]);
                } else {
                    e->m_04 &= ~2;
                }
            }
            e = (Entry25 *)CobjetListFind(d->m_objects, D_800C5298, -1);
            BIKENAME25(o, d, e, b);
            if (r->m_40[i] != -1) {
                func_80040178(o, d, D_800C5334, D_800C5114, r->m_40[i] + 1);
                e->m_04f.m_flags |= 2;
            } else {
                e->m_04f.m_flags &= ~2;
            }
            // The last entries' own variable (group D61)
            Entry25 *en = (Entry25 *)CobjetListFind(d->m_objects, D_800C5340, -1);
            en->m_04f.m_flags &= ~2;
            e5 = (Entry25 *)CobjetListFind(d->m_objects, D_800C534C, -1);
            e5->m_04f.m_flags &= ~2;
            if (b->m_50 != -1) {
                if (D_800C9EE0[b->m_50].m_10 >= 2) {
                    // The format declared with its size (6 bytes, small to cc1): its address one
                    // insn for CSE, 108 to 101 aligned (group D52)
                    func_800401FC(o, d, en, D_800C5118, D_800C9EE0[b->m_50].m_10,
                                  Mr3Text(o->m_138, 4));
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
        e = (Entry25 *)CobjetListFind(d->m_objects, D_800C51DC, -1);

        if (~r->m_1DF8 && gGameTrack != 13) {
            s8 *t = Mr3Text(o->m_138, 0x2E);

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
        e = (Entry25 *)CobjetListFind(d->m_objects, D_800C5388, -1);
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
                t = Mr3Text(o->m_138, 0x4B);
            } else {
                t = Mr3Text(o->m_138, 0x4C);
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
        Entry25 *e = (Entry25 *)CobjetListFind(d->m_objects, D_800C52BC, -1);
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
            e1[i] = (Entry25 *)CobjetListFind(d->m_objects, buf, -1);
            e1[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C53D4, i + 1);
            e2[i] = (Entry25 *)CobjetListFind(d->m_objects, buf, -1);
            e2[i]->m_04f.m_flags &= ~2;
            sprintf(buf, D_800C501C, i + 1);
            e3[i] = (Entry25 *)CobjetListFind(d->m_objects, buf, -1);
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
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_25", GameMenuFillResultPages);
#endif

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
