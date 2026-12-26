#include "common.h"
#include "langimg/seq.h"
#include "langimg/display.h"
#include "langimg/timer.h"
#include "langimg/gamestate.h"
#include "langimg/racepanel.h"
#include "langimg/race.h"
#include "langimg/mr3.h"

/* The game's code built with GCC 2.91.66: more of the race
 * (docs/matching/issue-35-langimg-chunk34.md). */

extern "C" {
struct Vec34 {
    int x, y, z;
};
struct Body34 {
    u8 m_00[8];
    Vec34 m_08;
    u8 m_14[0xF8];
    int m_10C; // the lap's length
};
// An entry's bike, as chunk_34 reads it (race.h's RaceEntry::m_bike is its base, RaceEntryX)
#define BIKE34(e) ((Body34 *)(e)->m_bike)
// A record's fields, copied one by one (gamestate.h's Record)
struct Pos34 {
    int m_00, m_04;
    short m_08, m_0A;
};
// The race's five entries' lap times, copied whole
struct Times34x5 {
    u32 m_t[5][8];
};
// A player's camera (the module's m_43C; chunk_30's Cam30)
struct Obj34 {
    u8 m_00[0x11C];
    Vec34 m_11C;
    u8 m_128[0x2C];
    int m_154;
};
#define CAM34(o, i) ((Obj34 *)(o)->m_43C[i])
// module.h's GameMenuKeys, the game menu's at its m_keys
#define LIST34(n) (&(n)->m_keys)
// The race's records, the record to beat (race.h's m_1E3C)
#define REC34(r) ((RecordTable *)(r)->m_1E3C)
// A line of text (chunk_57's)
struct Text34 {
    u8 m_00[0x1C];
    unsigned m_kind : 6;
    unsigned m_time : 16;
    unsigned m_1D : 5;
};

extern int D_800D5F6C;
extern int D_800D5F68;
extern int gGameMode;
void func_80057B18(CModuleMr3 *o);
void func_8005108C(RaceEntry *b, int a);
extern int D_800D5FC0; // a count per racer
extern char D_800C685C[];
extern char D_800C686C[];
int SfxPlay(int id, int a);
// mr3.h's Mr3ShowFinish, called with the entry's index too: the calls set $a2
int Mr3ShowFinish34(CModuleMr3 *o, RaceEntry *b, int k) __asm__("Mr3ShowFinish");
extern int D_800D5F30;
void *func_8007142C(TrackSections *t, int i);
void ReplayInputAddEvent(void *c, int a, int b);
void func_80057814(CModuleMr3 *o, int k, RaceEntry *b, int g, int f);
void func_80056F64(CModuleMr3 *o, int k, RaceEntry *b);
int func_80056CD4(CModuleMr3 *o, int k, RaceEntry *b);
void func_80056F64(CModuleMr3 *o, int k, RaceEntry *b);
extern char D_800C687C[];
extern char D_800C688C[];
extern char D_800C689C[];
int func_80050D7C(Race *r, int k);
void *func_80053198(CModuleMr3 *o, int i);
Text34 *func_800841BC(void *n, int i, int force);
void *Mr3Text(CModuleMr3 *o, int x);
void func_80054744(CModuleMr3 *o, void *s, int t, int i, int a, int c, int d);
void func_8004FFE4(Race *r, int a);
void func_800574EC(CModuleMr3 *o, int k, RaceEntry *b);
void GameMenuShowCaption(CModuleGameMenu *o, char *name, int x, int y, int e, int force, int g);
void func_80055650(CModuleMr3 *o, RaceEntry *b, int k);

void func_800554E0(CModuleMr3 *o);
// Two globals read as tables: each one's high half then gets a register of its own and the load
// takes the %lo, where the plain globals are $gp-relative or one lw macro (chunk_37's D_800CC088)
extern int D_800D5FC8Arr[] asm("D_800D5FC8");
// ...but func_800557C4's two later tests read it plain (one lw macro, as the original's; group D32)
extern int D_800D5FC8;
void func_800557C4(CModuleMr3 *o);
void func_80055614(CModuleMr3 *o);
int func_8005663C(CModuleMr3 *o);
int func_800567CC(CModuleMr3 *o);
int func_80056874(CModuleMr3 *o);
int func_80056B68(CModuleMr3 *o, int k);

extern int gReplayPathPlayed, D_800CAF80, gReplayPathRecorded, D_800CB190, D_800CB194[8];
extern int *D_800C9EF4;
extern int gGameCurChamp, D_800D4948, D_800D4950, D_800D4954, D_800D495C, gGameFlagIndex;
extern int D_800D5EC4, D_800D5EF4, D_800D5EF8, D_800D5F04, D_800D5F08, D_800D5F0C, D_800D5F84[5],
    D_800D5FC8Arr[0];
extern int *gGameFlagPtrs[];
extern char D_800C6818[], D_800C6828[], D_800C6838[], D_800C6848[], D_800C6850[];
void func_80048CF4(CModuleMr3 *o, char *name, int *v, int a);
void func_80050F5C(Race *r);
int func_8005102C(Race *r, int a);
void func_800A6788(int a, int b);
void func_80051AB0(void *s, int i, int kind, int a, int b, int c);
void func_80051AE0(void *s, CModuleMr3 *o, int i);
void func_8004C4E4(CModuleMr3 *o, int a, int b);
void GameMenuShowResults(CModuleGameMenu *n, Race *r);
}

// The run's bike k, or 0
static inline RaceEntry *Bike34At(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

static inline void VecCopyL34(Vec34 *d, Vec34 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

// How many bikes are in the race
static inline int CountIn34(Race *r) {
    int n = 0;
    RaceEntry *first = r->m_entries;
    RaceEntry *p = &r->m_entries[4];

    do {
        if (((u32)p->m_flags >> 6) & 1) {
            n++;
        }
    } while (p-- != first);
    return n;
}

// How many players are in the race
static inline int CountPlayers34(Race *r) {
    int n = 0;
    RaceEntry *first = r->m_entries;
    RaceEntry *p = &r->m_entries[4];

    do {
        if (((u32)p->m_flags >> 6) & 1 && (int)(p->m_flags << 26) >> 27 == 1) {
            n++;
        }
    } while (p-- != first);
    return n;
}

// CountPlayers34 for func_800557C4's record loop: the count pinned to the original's $a1
static inline int CountPlayers34b(Race *r) {
    register int n asm("$5") = 0;
    RaceEntry *first = r->m_entries;
    RaceEntry *p = &r->m_entries[4];

    do {
        if (((u32)p->m_flags >> 6) & 1 && (int)(p->m_flags << 26) >> 27 == 1) {
            n++;
        }
    } while (p-- != first);
    return n;
}

// The second word through pointers: CSE then folds both words' addresses into the record's and
// the race's (0x44(rec), 0x1DFC(race)), as the original's; the shorts stay off the pointers
static inline void PosCopy34(Pos34 *d, Pos34 *s) {
    if (s) {
        d->m_00 = s->m_00;
        int *dn = &d->m_04;
        int *sn = &s->m_04;
        *dn = *sn;
        d->m_08 = s->m_08;
        d->m_0A = s->m_0A;
    }
}

// A time added to, kept under 0x36EE7F
static inline void AddTime34(u32 *p, u32 dt) {
    u32 t = *p + dt;

    if (t <= 0x36EE7E) {
        *p = t;
    } else {
        *p = 0x36EE7F;
    }
}

void func_800554E0(CModuleMr3 *o) {
    int i;

    o->m_race->m_1E08 = 2;
    DisplayTableGetDisplay(&gDisplayTable, o->m_display);
    for (i = 0; i < 2; i++) {
        RaceEntry *b = Bike34At(o->m_race, o->m_470[i]);

        if (b && b->m_bike) {
            Vec34 v = BIKE34(b)->m_08;

            VecCopyL34(&CAM34(o, i)->m_11C, &v);
        }
    }
    o->m_498->m_19 = 1;
    o->m_498->m_17 = 0;
    o->m_490 |= 1;
}

void func_80055614(CModuleMr3 *o) {
    if (o->m_304) {
        o->m_race->m_1E08 = 4;
    } else {
        o->m_race->m_1E08 = 3;
    }
    func_80057B18(o);
}

void func_80055650(CModuleMr3 *o, RaceEntry *b, int k) {
    if ((int)(b->m_flags << 26) >> 27 == 1) {
        if (b->m_41 >= 2) {
            b->m_327 = 24;
        } else if (b->m_41 >= 4) {
            b->m_327 = 23;
        }
    }
    if ((int)(b->m_flags << 26) >> 27 == 1) {
        int lim = !(o->m_race->m_00 & 0xA8) << 1;

        if (lim >= b->m_41) {
            SfxPlay(70, 127);
        }
    }
    if ((o->m_race->m_00 & 0xA8) && !b->m_41) {
        (*(int *)((u8 *)&D_800D5FC0 + (k << 2)))++;
    }
    if (b->m_43 != -1) {
        int n = 0;
        Race *r = o->m_race;
        RaceEntry *first = r->m_entries;
        RaceEntry *p = &r->m_entries[4];

        do {
            if (((u32)p->m_flags >> 6) & 1) {
                n++;
            }
        } while (p-- != first);
        if (n >= 2 && b->m_41 < 3) {
            Mr3ShowFinish34(o, b, k);
        }
    }
}

#ifdef NON_MATCHING
// 680 off, 134 aligned (215 before group X1 read D_800D5FC8 as a table, which the original loads
// with lui/lw, not $gp-relative; 170 before group D14: the ok loop through a stepped entry pointer
// with a block-local counter, gGameMode == 8 kept in a local (the original's xori/bnez), the bonus
// loop's own counter and its table read whole into an int, the ranks' m_1E24[i]; with group X2's
// blocks, 134). Shape right (30
// opcode runs out of place; most of the rest is registers): the original saves $s7 too, walks D_800D5F84 with its own pointer, and stores an entry's flags twice (three fields, then m_d) where this merges them; -fmove-all-movables (now the chunk's flag) put the loop's constants in saved registers (890 to 793 off).
int func_80051AE0__ret(void *s, CModuleMr3 *o, int i) __asm__("func_80051AE0");
int func_8006BFEC__ret(void *c, int a, int b) __asm__("ReplayInputAddEvent");
// Group X2: i declared in each of the three blocks that use it, the entries' flag loop stepping a
// pointer (170 -> 153 aligned).
// Group D21 (134 -> 110 aligned): the m_0C and m_194 loops each with a counter of its own (the
// original's $a3, not the record loop's $s0: 124), the pointers stepped before the counters (120),
// and the record loop's player count through CountPlayers34b, its count pinned to the original's
// $a1 (110). Left: that count's 1 and pointers in other registers, the champion block's -1 and
// D_800CB190's store scheduled otherwise.
// Group D32 (110 -> 74 aligned): the lap times' loop and the bikes' loop (CountIn34) each with a
// counter of their own (the original's $a2 and $a0, not $s0: 93), one do { } while (0) around
// D_800CB190's store instead of two (the same), and D_800D5FC8 read plain in the two later tests
// (the original's lui/lw through one register; its -1 then takes $v0 first: 74). The first test
// keeps the table form (179 plain).
// Declared small for func_800557C4: one la each (lui/addiu through one register), as the original's
extern int D_800D5F84_s asm("D_800D5F84");
extern int D_800CB194_s asm("D_800CB194");
// Group D34 (74 -> 15 aligned): the record's second word through pointers (PosCopy34), the menu's
// finds for keys 4, 1, 3 and 5 in one variable (f: the original's $a2, the count loop's $a0/$a1
// live over its life), the w loop's own counter, the first key's m_04 store between the cleared
// bits and m_d (the original stores the word twice), the 0xA8 arm's own (2, 8) call (its tail
// cross-jumped into the shared one), D_800D5F84 and D_800CB194 declared small (one la each),
// D_800CB190's store without its do, RecordTableInsert's last three arguments in locals in the
// order evaluated, and j = 0 set before two loops' entry pointers. Left: the hoisted 1 of the two
// player counts and the champion test's -1 scheduled after (the original has them first), the
// m_F4 loop's -1 after its entry test, the record copy's source pointer in $a0 ($a2), and
// gGameFlagPtrs's la ahead of the index's sll.
void func_800557C4(CModuleMr3 *o) {
    int ok;

    if ((o->m_race->m_00 & 0x100) && gReplayPathPlayed) {
        Bike34At(o->m_race, o->m_race->m_1E2B[0])->m_04 = D_800CAF80;
    }
    if (!(o->m_race->m_00 & 0x3D)) {
        func_8004FFE4(o->m_race, o->m_304);
    }
    if (o->m_304) {
        int i;
        i = 4;
        do {
            o->m_race->m_entries[i].m_04 = o->m_race->m_194[i];
        } while (--i >= 0);
    } else {
        int i;
        RecordTable *rec;

        ok = 0;
        if (CountPlayers34(o->m_race) > 0) {
            int k;

            ok = 1;
            {
                int j = 0;
                RaceEntry *e = o->m_race->m_entries;

                for (; j < 5; j++, e++) {
                    if ((e->m_flags & 0x7E) == 0x42 && e->m_flagBytes[1] != 4) {
                        ok = 0;
                    }
                }
            }
            if (ok) {
                Mr3ShowFinish34(o, Bike34At(o->m_race, o->m_race->m_1E24[0]), o->m_race->m_1E24[0]);
            }
            k = -1;
            if (o->m_race->m_1E24[0] != -1) {
                k = o->m_race->m_placeOf[o->m_race->m_1E24[0]];
            }
            func_80048CF4(o, D_800C6818, &D_800D5F04, k);
        }
        func_8006BFEC__ret(o->m_308, 9, 0);
        D_800D5EC4 = !ok;
        if (!ok) {
            SfxPlay(0x2F, 0x7F);
        }
        {
            Race *r = o->m_race;

            RaceEntry *e = r->m_entries;
            int j;

            for (j = 0; j < 5; e++, j++) {
                if (((u32)e->m_flags >> 6) & 1) {
                    e->m_0C += e->m_0E;
                    e->m_0E = 0;
                }
            }
        }
        {
            int j = 4;

            do {
                o->m_race->m_194[j] = o->m_race->m_entries[j].m_04;
            } while (--j >= 0);
        }
        if (o->m_race->m_1E3C) {
            for (i = CountPlayers34b(o->m_race) - 1; i >= 0; i--) {
                RaceEntry *b = Bike34At(o->m_race, o->m_race->m_1E24[i]);

                if (b->m_flagBytes[1] == 3) {
                    int t;

                    if (REC34(o->m_race)->m_lowFirst) {
                        t = b->m_04;
                    } else {
                        t = b->m_0C;
                    }
                    if (t > 0) {
                        int c = b->m_43;
                        char *nm = (char *)b->m_4C;
                        int a = b->m_08;

                        if (RecordTableInsert(REC34(o->m_race), t, nm, a, c) && o->m_race->m_1E39) {
                            o->m_race->m_1E39 = 1;
                        }
                    }
                }
            }
        }
        int champ = gGameMode == 8;

        if (champ && D_800D5FC8Arr[0] == -1) {
            int j = 0;
            RaceEntry *b = o->m_race->m_entries;

            for (; j < 5; b++, j++) {
                int lap = o->m_race->m_placeOf[j];

                if (lap != -1 && (b->m_flagBytes[1] == 3 || (int)(b->m_flags << 26) >> 27 != 1)) {
                    int t = D_800C9EF4[lap];

                    b->m_0C += t;
                }
                (&D_800D5F84_s)[j] = o->m_race->m_byPlace[j];
            }
            func_80050F5C(o->m_race);
            func_80048CF4(o, D_800C6828, &D_800D5F08, func_8005102C(o->m_race, 0));
        }
        o->m_race->m_1E10 = ok ? 2 : 1;
        func_80048CF4(o, D_800C6838, &D_800D5EF8, o->m_race->m_1E10);
        if ((o->m_race->m_00 & 0x100) && gReplayPathRecorded) {
            int k = o->m_race->m_1E24[0];

            if (o->m_race->m_entries[k].m_flagBytes[1] == 3) {
                int j;

                D_800CB190 = o->m_race->m_entries[k].m_04;
                for (j = 0; j < 8; j++) {
                    (&D_800CB194_s)[j] = o->m_race->m_lapTimes[k][j];
                }
            }
        }
        *(Times34x5 *)o->m_race->m_F4 = *(Times34x5 *)o->m_race->m_lapTimes;
        {
            int j;

            for (j = CountIn34(o->m_race) - 1; j >= 0; j--) {
                RaceEntry *b = Bike34At(o->m_race, j);

                if (b && b->m_lap < 8) {
                    o->m_race->m_F4[j][b->m_lap] = (u32)-1;
                }
            }
        }
        rec = REC34(o->m_race);
        if (rec) {
            PosCopy34((Pos34 *)o->m_race->m_1DF8, (Pos34 *)&rec->m_one);
        } else {
            RecordClear((Record *)o->m_race->m_1DF8);
        }
        o->m_race->m_1E04 = o->m_race->m_1DF4;
        if (gGameMode == 8 && D_800D5FC8 == -1 && func_8005102C(o->m_race, 0) < 3 &&
            ChampCurrentAtLastRace()) {
            int s = GameStateFinalStage((GameState *)&gGameStateSmall);

            if (D_800D5F30 == 2) {
                if (gGameCurChamp == 0) {
                    if (s == D_800D5F30 && D_800D495C && D_800D4954) {
                        s = 9;
                    }
                } else if (gGameCurChamp == 1 && s == 5 && D_800D4950 && D_800D4948) {
                    s = 10;
                }
            }
            if (s != -1 && *gGameFlagPtrs[s] == 0) {
                func_80048CF4(o, D_800C6848, &D_800D5F0C, s);
                gGameFlagIndex = s;
            }
        }
    }
    if (!D_800D5F6C) {
        int i;

        if (!o->m_304 && !D_800D5EC4) {
            func_800A6788(0x11, 0);
        }
        i = 0;
        if (o->m_304) {
            func_80051AB0((void *)o->m_494, i, 0, 5000, 0, 0);
        } else {
            if (o->m_race->m_00 & 0xA8) {
                func_80051AB0((void *)o->m_494, 0, 0, 5000, 0, 0);
                func_80051AB0((void *)o->m_494, 1, 1, -1, 0, 0);
                i = 3;
                func_80051AB0((void *)o->m_494, 2, 8, 1000, 0, 0);
            } else {
                o->m_30C = CAM34(o, 0)->m_154;
                func_8004C4E4(o, 0, 3);
                if (o->m_race->m_00 == 0x10) {
                    i = 1;
                    func_80051AB0((void *)o->m_494, 0, 0, 3000, 0, 0);
                } else if (!(o->m_race->m_00 & 0x3D)) {
                    int n = CountIn34(o->m_race);

                    i = 1;
                    if (n >= 2 && !D_800D5F04) {
                        func_80051AB0((void *)o->m_494, 0, 2, 18000, 0, 0);
                        i = 2;
                        func_80051AB0((void *)o->m_494, 1, 3, 1000, 0, 0);
                    } else {
                        func_80051AB0((void *)o->m_494, 0, 4, 18000, 0, 0);
                    }
                }
                func_80051AB0((void *)o->m_494, i++, 7, -1, 0, 0);
                func_80051AB0((void *)o->m_494, i++, 0, 1000, 0, 0);
            }
            func_80051AB0((void *)o->m_494, i++, 9, -1, 0, 0);
            func_80051AB0((void *)o->m_494, i, 10, -1, 0, 0);
        }
        func_80051AE0__ret((void *)o->m_494, o, 0);
        if (D_800D5EC4) {
            o->m_race->m_1E08 = 7;
        } else {
            o->m_race->m_1E08 = 5;
        }
        if (!o->m_304) {
            if (!D_800D5EC4) {
                GameMenuKey *e;
                u32 *w = (u32 *)&LIST34(o->m_B8)->m_keys[0].m_bits;
                int j;

                j = 6;
                do {
                    if ((*w & 0x300) && (*w & ~0xFFF) != 0x1000) {
                        *w &= ~0x300;
                    }
                    w += 5;
                } while (--j);
                e = GameMenuKeysFind(LIST34(o->m_B8), 1);
                e->m_0C = -1;
                e->m_bits.m_a = 0;
                e->m_bits.m_b = 0;
                e->m_bits.m_c = 0;
                e->m_04 = 3000;
                e->m_bits.m_d = 1;
            } else {
                CModuleGameMenu *n;
                GameMenuKey *e;
                GameMenuKey *f;

                func_80048CF4(o, D_800C6850, &D_800D5EF4, o->m_race->m_1E39);
                n = o->m_B8;
                if (LIST34(n)->m_count > 0) {
                    if (D_800D5FC8 != -1) {
                        f = GameMenuKeysFind(LIST34(n), 4);
                        if (f) {
                            f->m_bits.m_e = 0;
                        }
                    }
                    if (!(o->m_race->m_00 & 0xA8)) {
                        Race *q;

                        e = GameMenuKeysFind(LIST34(o->m_B8), 2);
                        e->m_04 = 10000;
                        e->m_bits.m_d = 1;
                        q = o->m_race;
                        if (!Bike34At(q, q->m_1E24[0])->m_41 && q->m_00 != 0x10 && q->m_00 != 4) {
                            f = GameMenuKeysFind(LIST34(o->m_B8), 1);

                            if (f) {
                                f->m_bits.m_e = 0;
                            }
                        }
                        e->m_0C = -1;
                        e->m_bits.m_a = 0;
                        e->m_bits.m_b = 0;
                        e->m_bits.m_c = 0;
                    }
                    f = GameMenuKeysFind(LIST34(o->m_B8), 3);
                    if (f) {
                        f->m_bits.m_e = CountIn34(o->m_race) >= 2;
                    }
                    f = GameMenuKeysFind(LIST34(o->m_B8), 5);
                    if (f) {
                        f->m_bits.m_e = o->m_race->m_1E39 == 1;
                    }
                }
            }
            GameMenuShowResults(o->m_B8, o->m_race);
            ((void (*)(void *, int))o->m_vtable[24].m_func)((u8 *)o + o->m_vtable[24].m_delta, 0);
        }
    } else {
        o->m_race->m_1E08 = 7;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_34", func_800557C4);
#endif

int func_8005663C(CModuleMr3 *o) {
    Mr3Step *c;
    int k, r;

    o->m_498->m_idx++;
    c = o->m_498;
    k = c->m_idx;
    r = 0;
    if (o->m_304 || k == 1) {
        r = 1;
    }
    if (k < 8 && *o->m_460 != -1 && k != -1) {
        if (r && SeqSetStart(o->m_6C, c->m_seqs[k], 1, 0, -1)) {
            if (o->m_304) {
                int x = o->m_498->m_seqs[k]->m_14;

                if (k == 2) {
                    GameMenuShowCaption(o->m_B8, D_800C685C, x, 1, 0, 0, 1);
                } else if (k == 7) {
                    GameMenuShowCaption(o->m_B8, D_800C686C, x, 1, 0, 1, 1);
                }
            }
            o->m_438[0] = 2;
            r = 1;
        } else {
            r = func_8005663C(o);
        }
    } else {
        r = 0;
        o->m_498->m_idx = -1;
    }
    return r;
}

int func_800567CC(CModuleMr3 *o) {
    if (o->m_race->m_1E08 == 1) {
        Mr3Step *c = o->m_498;

        if (c->m_idx == -1) {
            func_800554E0(o);
        } else {
            Seq *q = c->m_seqs[c->m_idx];

            if (q) {
                int st = q->m_state;

                if (st) {
                    goto done;
                }
            }
            if (!func_8005663C(o)) {
                func_800554E0(o);
            }
        }
    }
done:
    return o->m_race->m_1E08 != 1;
}

int func_80056874(CModuleMr3 *o) {
    int dt = gTimerFrameMs;
    int r;

    o->m_race->m_1DF4 += dt;
    r = 0;
    if (!o->m_498->m_15 && o->m_race->m_1DF4 >= -999) {
        o->m_498->m_15 = 1;
        SeqSetStart(o->m_6C, o->m_498->m_seqs[10], 1, 0, -1);
    }
    if (o->m_race->m_1DF4 >= 0) {
        r = 1;
        if (o->m_race->m_1E08 == 2) {
            func_80055614(o);
        }
        if ((u32)(o->m_race->m_1E08 - 5) < 4) {
            goto end;
        }
        o->m_race->m_1DF0 -= dt;
        if (o->m_race->m_1DF0 < 0) {
            int m = 0;

            if (o->m_race->m_00 == 16 || o->m_race->m_00 == 32) {
                m = 3;
            } else if (o->m_race->m_00 == 4 || gGameMode == 4) {
                m = 4;
            }
            if (m) {
                int i;
                RaceEntry *b;

                for (i = 0, b = o->m_race->m_entries; i < 5; i++, b++) {
                    if ((b->m_flags & 0x7E) == 0x42) {
                        func_8005108C(b, m);
                    }
                }
                if (m == 3 && (o->m_race->m_00 & 0x30)) {
                    Race *run = o->m_race;
                    RaceEntry *a = Bike34At(run, run->m_1E24[0]);

                    if (run->m_00 & 0x10) {
                        if (!o->m_304) {
                            a->m_41 = 0;
                        }
                        func_80055650(o, a, 0);
                    } else {
                        RaceEntry *c = Bike34At(run, run->m_1E24[1]);

                        if (!o->m_304) {
                            a->m_41 = a->m_0C < c->m_0C;
                            c->m_41 = c->m_0C < a->m_0C;
                        }
                        func_80055650(o, a, o->m_race->m_1E24[0]);
                        func_80055650(o, c, o->m_race->m_1E24[1]);
                    }
                }
            }
        }
    }
end:
    return r;
}

int func_80056B68(CModuleMr3 *o, int k) {
    RaceEntry *b = Bike34At(o->m_race, k);

    if (b && b->m_flagBytes[1] == 2) {
        u32 dt = gTimerRawMs;
        u32 *p;

        AddTime34(&b->m_04, dt);
        p = 0;
        if (b->m_lap == -1 && o->m_race->m_10->m_4D8) {
            p = &o->m_race->m_lapTimes[k][0];
        } else if (b->m_lap >= 0) {
            p = &o->m_race->m_lapTimes[k][b->m_lap];
        }
        if (p) {
            AddTime34(p, dt);
        }
        if (D_800D5F6C && D_800D5F68 < o->m_race->m_1DF4) {
            func_8005108C(b, 3);
        }
    }
    return 1;
}

int func_80056CD4(CModuleMr3 *o, int k, RaceEntry *b) {
    int r = 0;
    TrackSections *t = &o->m_race->m_sections;

    if (t->m_count > 0) {
        if (b->m_flagBytes[0] >> 7) {
            r = 1;
        } else if (t->m_lastGate != -1) {
            TrackPoint *g;
            s8 *e;
            int w;

            func_8007142C(t, b->m_20);
            g = &t->m_gates[b->m_42];
            if (!func_8007142C(t, g->m_sec)) {
                b->m_42--;
            }
            if (b->m_20 == g->m_sec && b->m_20 == b->m_24 && b->m_22 >= g->m_pt &&
                b->m_26 < g->m_pt) {
                if (!o->m_304 && k == o->m_race->m_1E24[0]) {
                    if (!b->m_42) {
                        ReplayInputAddEvent(o->m_308, 8, b->m_lap + 1);
                    } else {
                        ReplayInputAddEvent(o->m_308, 7, b->m_42);
                    }
                }
                e = t->m_C4[b->m_42];
                {
                    int v = e[D_800D5F30];

                    if (!k && gGameMode == 4) {
                        o->m_race->m_1DF0 += v * 1000;
                    }
                }
                w = e[3];
                if (w >= 0) {
                    int f = 0;

                    if ((u32)(o->m_race->m_1E08 - 3) < 2 && (!o->m_304 || b->m_42)) {
                        f = 1;
                    }
                    func_80057814(o, k, b, w, f);
                }
                if (!b->m_42) {
                    func_80056F64(o, k, b);
                }
                b->m_42++;
                if (t->m_lastGate < b->m_42) {
                    b->m_42 = 0;
                }
                r = 1;
            }
        }
    }
    return r;
}

void func_80056F64(CModuleMr3 *o, int k, RaceEntry *b) {
    if ((u32)(b->m_flagBytes[1] - 3) >= 2) {
        int len = BIKE34(b)->m_10C;
        int over = b->m_1C;
        int adj = 0;

        if (len && b->m_lap >= 0) {
            adj = over * 1000 / len;
            o->m_race->m_lapTimes[k][b->m_lap] -= adj;
        }
        if (o->m_race->m_10->m_4DC && (o->m_race->m_00 & 3) && !b->m_lap) {
            o->m_race->m_10->m_4DC = 0;
        }
        if (o->m_race->m_1E3C && (b->m_lap > 0 || (b->m_lap == 0 && !o->m_race->m_10->m_4DC))) {
            int kind = (int)(b->m_flags << 26) >> 27;

            if (kind == 1 && func_80050D7C(o->m_race, k)) {
                int idx;

                RacePanelSetBest(gRacePanel, o);
                o->m_490 = kind;
                idx = b->m_43;
                if (!o->m_304 && idx != -1) {
                    void *q = func_80053198(o, idx);

                    if (q) {
                        Text34 *x = func_800841BC(q, 1, 1);

                        if (x) {
                            x->m_kind = 4;
                            x->m_time = 5000;
                            x->m_1D = 0;
                        }
                    }
                }
            }
        }
        if (o->m_304 && b->m_43 != -1 && b->m_lap > 0) {
            u32 best = -1;
            int i;

            i = b->m_lap - 1;
            do {
                if (best == -1 || o->m_race->m_lapTimes[k][i] < best) {
                    best = o->m_race->m_lapTimes[k][i];
                }
                i--;
            } while (i >= 0);
            if (o->m_race->m_lapTimes[k][b->m_lap] < best) {
                GameMenuShowCaption(o->m_B8, D_800C687C, 5000, 1, k, 0, 1);
            }
        }
        {
            if ((u8)b->m_lap++ < 7 || (!b->m_lap && !o->m_race->m_10->m_4D8)) {
                o->m_race->m_lapTimes[k][b->m_lap] = 0;
                if (adj) {
                    o->m_race->m_lapTimes[k][b->m_lap] += adj;
                }
            }
        }
        if (!o->m_304) {
            if (b->m_lap == o->m_race->m_laps - 1) {
                if ((u32)o->m_race->m_laps >= 2 && b->m_43 != -1) {
                    void *t = Mr3Text(o, 45);

                    if (t) {
                        func_80054744(o, t, 4000, b->m_43, 2, 0xFF00, 4);
                    }
                    SfxPlay(56, 127);
                }
            } else if (b->m_lap >= o->m_race->m_lapsB) {
                func_8005108C(b, 3);
                if (len && adj) {
                    b->m_04 -= adj;
                }
                if (!(o->m_race->m_00 & 0x3D)) {
                    func_8004FFE4(o->m_race, o->m_304);
                    int p = o->m_race->m_placeOf[k];

                    b->m_41 = p;
                } else {
                    b->m_41 = 0;
                }
                func_80055650(o, b, k);
            }
        } else {
            if (b->m_lap >= o->m_race->m_lapsB) {
                func_8005108C(b, 3);
            }
            if (b->m_43 != -1) {
                if (b->m_lap > 0 && ((u8)b->m_lap & 1)) {
                    GameMenuShowCaption(o->m_B8, D_800C688C, 7000, 0, b->m_lap, 0, 1);
                } else {
                    GameMenuShowCaption(o->m_B8, D_800C689C, 3000, 1, k, 0, 1);
                }
            }
        }
    }
    if (b->m_flagBytes[1] == 3 && (o->m_race->m_00 & 3) &&
        b == Bike34At(o->m_race, o->m_race->m_1E24[0])) {
        func_800574EC(o, k, b);
    }
}
