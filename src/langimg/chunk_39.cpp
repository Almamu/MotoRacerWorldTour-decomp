#include "common.h"
#include "langimg/anim.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/timer.h"
#include "langimg/seq.h"
#include "langimg/mr3.h"

/* Entries of 0x330 bytes and their flags (docs/matching/issue-40-langimg-chunk39.md) */

extern "C" {
// A record of the ring
struct Rec39 {
    int m_00; // the key
    int m_04; // when pressed
    int m_08; // when released, -1 while held
};
// A button sequence being entered: how far, and when its last key came
struct Combo39 {
    int m_00; // keys entered so far
    int m_04; // when the last was taken, -1 when none
    int m_08; // the last key's press
    int m_0C; // and its release
};
// An entry, 0x330 bytes
struct Ent39 {
    u16 m_00; // flags
    u16 m_02; // more flags
    s8 m_04;
    s8 m_05;
    u8 m_06;
    s8 m_07;
    u8 m_08;
    u8 m_09;
    u8 m_0A;
    u8 m_0B;
    u8 m_0C;
    s8 m_0D; // the sequence finished this frame, -1 when none
    s8 m_0E;
    s8 m_0F;        // the last frame's m_0E
    Rec39 m_10[32]; // a ring
    int m_190;      // its newest
    int m_194;      // how many
    int m_198;      // a bit per sequence: its last key taken from the record before the newest
    int m_19C;
    u8 m_1A0[4];
    u16 m_1A4; // bits set this frame
    u16 m_1A6;
    u16 m_1A8;
    u16 m_1AA; // the last frame's
    Combo39 m_1AC[24];
    u8 m_32C[4];
};
// A vtable's entry as chunk_39 calls it, with an argument (module.h's ModuleVtEntry)
struct VtEntry39 {
    short m_delta;
    short m_index;
    void (*m_func)(void *self, int a);
};
#define VCALL39(o, i, a) VT39(o)[i].m_func((char *)(o) + VT39(o)[i].m_delta, a)
#define VT39(o) ((VtEntry39 *)(o)->m_vtable)
// A lap's counter (the module's m_43C)
struct Lap39 {
    u8 m_00[0x15C];
    int m_15C;
};
// What an entry's m_2C points at, as chunk_39 reads it (chunk_41's Mode41)
struct Mode39 {
    u8 m_00[0x3EC];
    int m_3EC; // the game mode
};
// The module's lists, as chunk_39 reads them (mr3.h leaves them untyped), and an entry's bike
// (race.h's RaceEntryX)
#define ENTS39(o) ((Ent39 *)(o)->m_2F0)
#define CHARS39(o) ((Cobjet **)(o)->m_464)
#define BIKE39(e) ((Def39 *)(e)->m_bike)
struct Vec39 {
    int x;
    int y;
    int z;
};
struct Def39 {
    u8 m_00[8];
    Vec39 m_08;
    u8 m_14[0x45];
    s8 m_59;
    u8 m_5A[0x1A];
    short m_74;
    u8 m_76[0xA6];
    Vec39 m_11C;
    u8 m_128[0x25];
    s8 m_14D;
    s8 m_14E;
    u8 m_14F[9];
    s8 m_158;
};
// A trick's name and sounds, 12 bytes
struct Trick39 {
    char *m_00;
    u16 m_04;
    short m_06;
    u8 m_08[4];
};
// The trick's text (HudListAddText)
struct Text39 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x34];
    int m_3C;
    u8 m_40[0xA];
    short m_4A;
};
struct Ctl39 {
    u8 m_00[4];
    struct Sel39 *m_04;
    u8 m_08[4];
    int m_0C;
    u8 m_10[0x26];
    u16 m_36;
};
struct Sel39 {
    u8 m_00[0x10];
    int m_10;
};
struct Hud39 {
    u8 m_00[0x100];
    Ctl39 m_100;
};
struct Lnk39 {
    u8 m_00[8];
    Hud39 *m_08;
    u8 m_0C[0x28];
    u8 m_34;
};
// A pad's buttons, now and before
struct Pad39 {
    int m_00;
    u8 m_04[4];
    u16 m_08;
    u16 m_0A;
    u16 m_0C;
    u16 m_0E;
};
// A sprite's frames
struct Prim39 {
    u8 m_00[0xC];
    u16 m_0C;
    u16 m_0E;
    u16 m_10;
    u8 m_12[2];
    u16 m_14;
    u16 m_16;
};
struct Uv39 {
    u16 m_00;
    u16 m_02;
    u16 m_04;
    u16 m_06;
    u16 m_08;
};
struct Anim39 {
    u8 m_00; // frames a row
    u8 m_01; // a frame's width
    u8 m_02; // its height
    u8 m_03; // how many prims
    s8 m_04; // the clut moves too
    u8 m_05[3];
    Prim39 **m_08;
    Uv39 *m_0C;
};
void func_80061284(RaceEntry *o);
void func_8005F464(Ent39 *e);
void func_8005F480(Ent39 *e, int bits, int st);
Rec39 *func_8005F4A4(Ent39 *e, int key);
void func_800600B8(int *st, CModuleMr3 *o, int *i);
void func_80060134(int *st, CModuleMr3 *o, int *i);
void func_800601B0(int *st, CModuleMr3 *o, int *i);
void func_8006022C(int *st, CModuleMr3 *o, int *i);
void func_8005FEB0(int *st, CModuleMr3 *o, int *i);
void func_8005FF34(int *st, CModuleMr3 *o, int *i);
void func_8005FFB8(int *st, CModuleMr3 *o, int *i);
void func_80060038(int *st, CModuleMr3 *o, int *i);
void func_8005FB98(int *st, CModuleMr3 *o, int *i);
void func_8005FC40(int *st, CModuleMr3 *o, int *i);
void func_80060298(int *st, CModuleMr3 *o, int *i);
void func_800605A4(int *st, CModuleMr3 *o, int *i);
void func_80060410(int *st, CModuleMr3 *o, int *i);
void func_800608A8(int *st, CModuleMr3 *o, int *i);
void func_8004C430(CModuleMr3 *o, int i);
void func_8005F380(Ent39 *e);
void func_80060668(int *st, CModuleMr3 *o, int *i);
// The button sequences (u16 [][9], 0-terminated), declared small: one la each time
/* The table itself, the first of this file's .data (0x800C6FD8), before the functions' literals */
short D_800C6FD8[218] = {
    0x40, 0x10, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x80, 0x40, 0x20, 0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x40, 0x40, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x80, 0x10, 0x20, 0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x40, 0x10, 0x20, 0x40, 0x0,  0x0,  0x0,  0x0,  0x0,  0x10, 0x40, 0x10,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x80, 0x20, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x20,
    0x10, 0x80, 0x10, 0x20, 0x0,  0x0,  0x0,  0x0,  0x80, 0x10, 0x20, 0x10, 0x80, 0x0,  0x0,  0x0,
    0x0,  0x20, 0x40, 0x80, 0x40, 0x20, 0x0,  0x0,  0x0,  0x0,  0x80, 0x40, 0x20, 0x40, 0x80, 0x0,
    0x0,  0x0,  0x0,  0x40, 0x80, 0x10, 0x40, 0x20, 0x10, 0x0,  0x0,  0x0,  0x80, 0x10, 0x20, 0x40,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x40, 0x10, 0x40, 0x40, 0x10, 0x0,  0x0,  0x0,  0x0,  0x20, 0x40,
    0x80, 0x10, 0x0,  0x0,  0x0,  0x0,  0x0,  0x20, 0x80, 0x40, 0x10, 0x40, 0x0,  0x0,  0x0,  0x0,
    0x40, 0x10, 0x10, 0x80, 0x40, 0x20, 0x10, 0x0,  0x0,  0x10, 0x10, 0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x20, 0x20, 0x80, 0x80, 0x0,  0x0,  0x0,  0x0,  0x0,  0x20, 0x40, 0x80, 0x10, 0x20,
    0x80, 0x20, 0x80, 0x0,  0x10, 0x10, 0x80, 0x40, 0x40, 0x40, 0x0,  0x0,  0x0,  0x10, 0x10, 0x40,
    0x40, 0x80, 0x80, 0x20, 0x20, 0x0,  0x20, 0x80, 0x40, 0x10, 0x80, 0x0,  0x0,  0x0,  0x0,  0x40,
    0x80, 0x10, 0x10, 0x80, 0x40, 0x0,  0x0,  0x0,  0x18, 0x0,
};
extern int D_800C6FD8_s asm("D_800C6FD8");
void func_80073E54(int a, RaceEntry *b, Track *c);
void CockpitReset(void *a, RaceEntry *b);
void RiderReset(int *p);
void func_80081F28(void *c, Vec39 *v);
void func_80060340(int *st, CModuleMr3 *o, int *i);
void func_800604D0(int *st, CModuleMr3 *o, int *i);
void func_8005FAB8(Ent39 *e, Pad39 *p);
void func_8005F514(Ent39 *e, int key, int st);
void func_8006139C(Anim39 *a, int f);
extern int D_800D5F6C;
void func_80048CFC(CModuleMr3 *o);
void func_8005F638(Ent39 *e);
void func_8005FCE8(Pad39 *p, CModuleMr3 *o, int *i);
extern int D_800D5FC8;
extern int gGameMode;
extern int D_800CB410;
void func_8005663C(CModuleMr3 *o);
void GameMenuOpenMenu(CModuleGameMenu *m, char *name, int a, int b);
void func_80040034(CModuleGameMenu *m, int a);
void func_80060650(void);
void func_80060658(void);
void func_80060660(void);
int func_8006095C(int *a, int *b);
void func_80061250(RaceEntry *o);
extern void *D_800C8A00;
extern void *gHud;
extern int D_800C7570;
extern int D_800C75D0[];
extern int D_800C75D0_s asm("D_800C75D0");
extern s8 D_800C75F4[];
extern int D_800C75F4_s asm("D_800C75F4");
extern s8 D_800C75F6;
extern s8 D_800C75F7;
extern Trick39 D_800C72C0[];
extern char D_800C7638[];
void func_80060980(RaceEntry *o, u8 *p);
void func_80022CCC(int *p, int v);
void MotoCrash(Def39 *d, void *v);
void func_800673CC(Def39 *d);
void func_80083D40(void *h, int i, int k);
void func_80083E14(void *h, int i, int a, int t, int v);
int SfxPlay(int id, int a);
Text39 *HudListAddText(void *c, int a, char *s, int d, int e, int f, int g);
int sprintf(char *d, const char *f, ...);
void RiderAnimFromInput(int *p, RaceEntry *o, u8 *a);
void RiderAnimHold(int *p, RaceEntry *o, u8 *a);
void RiderAnimRide(int *p, RaceEntry *o, u8 *a, int f);
}

void func_8005F464(Ent39 *e) {
    u16 v = e->m_1A4;

    e->m_1A4 = 0;
    e->m_1A6 = 0;
    e->m_1A8 = 0;
    e->m_19C = 0;
    e->m_1AA = v;
}

void func_8005F480(Ent39 *e, int bits, int st) {
    if (st == 0xFF) {
        e->m_1A4 |= bits;
    }
}

/* The ring's newest record with the key, going back; 0 when none. */
Rec39 *func_8005F4A4(Ent39 *e, int key) {
    int found = 0;
    int i = e->m_190;
    int n = e->m_194;
    Rec39 *r = &e->m_10[i];

    goto test;
    // A workaround (the permuter): inside a do/while (0), GCC keeps i live
    // when found, and undoes the i-- it took into the delay slot
    do {
    next:
        i--;
        n--;
        if (i < 0) {
            i = 31;
            r = &e->m_10[31];
        } else {
            r--;
        }
    test:
        if (n > 0) {
            if (r->m_00 != key) {
                goto next;
            }
            found = 1;
        }
        if (found) {
            return r;
        }
    } while (0);
    return 0;
}

/* A key pressed (0xFF) pushed on the ring unless still held; released (0), its record closed. */
void func_8005F514(Ent39 *e, int key, int st) {
    Rec39 *r = func_8005F4A4(e, key);
    int held = 0;

    if (r) {
        held = (u32)r->m_08 >> 31;
    }
    if (st == 0xFF) {
        if (!held) {
            if (++e->m_190 >= 32) {
                e->m_190 = 0;
            }
            if (++e->m_194 > 32) {
                e->m_194 = 32;
            }
            e->m_10[e->m_190].m_00 = key;
            e->m_10[e->m_190].m_04 = gTimerFrames;
            e->m_10[e->m_190].m_08 = -1;
        }
    } else if (st == 0) {
        if (held) {
            r->m_08 = gTimerFrames;
        }
    }
}

// The table through a small alias (one la, which -fmove-all-movables leaves in the loop) read
// through a local so that its address stays in $t1 across the call, as the original's; the
// previous key's offset added to it as an int. m_0D is set before best so that CSE doesn't share
// the -1; the flags shifted into a local (the permuter's) for $a3 and $t2.
/* The button sequences followed: each takes its next key from the ring when it was pressed in
 * time after the last, and is dropped when another key came in between or it waited too long. A
 * finished one, while 0x0E has just been let go, is the frame's (0x0D), and every sequence starts
 * again. */
void func_8005F638(Ent39 *e) {
    int best;
    int most;
    int i;
    int now;

    e->m_0D = -1;
    best = -1;
    most = 0;
    now = gTimerFrames;
    for (i = 23; i >= 0; i--) {
        u32 n = e->m_1AC[i].m_00;
        int key;
        u16 *tab;
        int miss;

        if (n >= 9) {
            continue;
        }
        {
            int o = n * 2 + i * 18;
            tab = (u16 *)&D_800C6FD8_s;
            key = *(u16 *)(o + (char *)tab);
        }
        miss = 1;
        if (!key) {
            if (!n) {
                continue;
            }
            if (e->m_0F && !e->m_0E && (!best || most < (int)n)) {
                best = i;
                most = n;
            }
        } else {
            Rec39 *r = func_8005F4A4(e, key);
            int ok = 0;

            if (r && (r->m_08 < 0 || r->m_08 >= now - 2)) {
                ok = 1;
            }
            if (ok) {
                int t = r->m_04;

                if (e->m_1AC[i].m_04 >= t) {
                    ok = 0;
                }
                if (t < now - 6) {
                    ok = 0;
                }
                if (e->m_1AC[i].m_08 != -1 && t < e->m_1AC[i].m_08 - 1) {
                    ok = 0;
                }
                if (!n && !e->m_0E) {
                    ok = 0;
                }
                if (ok) {
                    e->m_1AC[i].m_00 = ++n;
                    e->m_1AC[i].m_04 = now;
                    e->m_1AC[i].m_08 = r->m_04;
                    miss = 0;
                    e->m_1AC[i].m_0C = r->m_08;
                }
            }
        }
        if (miss && e->m_194 && n) {
            int m = n - 1;
            int o = m * 2 + i * 18;
            int prev = *(u16 *)(o + (int)tab);
            int k = e->m_190;
            int drop = 0;

            if (e->m_10[k].m_00 != prev) {
                drop = e->m_10[k].m_04 > e->m_1AC[i].m_08;
            }
            if (drop) {
                if (e->m_194 >= 2) {
                    int f = e->m_198;
                    int j = k - 1;
                    int s;

                    if (j < 0) {
                        j = 31;
                    }
                    s = f >> i;
                    if (e->m_10[j].m_00 == prev && !(s & 1) && e->m_10[k].m_04 >= e->m_10[j].m_04 &&
                        (e->m_10[k].m_08 == -1 || e->m_10[j].m_08 == -1 ||
                         e->m_10[k].m_08 < e->m_10[j].m_08)) {
                        drop = 0;
                        e->m_198 = f | (1 << i);
                    }
                }
                if (drop) {
                    e->m_1AC[i].m_00 = 0;
                    e->m_1AC[i].m_04 = -1;
                    e->m_198 &= ~(1 << i);
                }
            }
        }
        if (e->m_1AC[i].m_00 && e->m_1AC[i].m_04 < now - 14) {
            e->m_1AC[i].m_00 = 0;
            e->m_1AC[i].m_04 = -1;
            e->m_198 &= ~(1 << i);
        }
    }
    if (best >= 0) {
        int j;
        int k;

        e->m_0D = best;
        for (j = 0; j < 24; j++) {
            e->m_1AC[j].m_00 = 0;
            e->m_1AC[j].m_04 = now;
            e->m_1AC[j].m_08 = -1;
            e->m_1AC[j].m_0C = -1;
        }
        e->m_198 = 0;
        for (k = 0; k < 32; k++) {
            if (e->m_10[k].m_08 == -1) {
                e->m_10[k].m_08 = now;
            }
        }
    }
    e->m_0F = e->m_0E;
}

/* Unless pressed (0x0E), the held records closed now; else each changed button passed on. */
void func_8005FAB8(Ent39 *e, Pad39 *p) {
    int i;

    if (!e->m_0E) {
        int j;

        for (j = 0; j < 32; j++) {
            if (e->m_10[j].m_08 == -1) {
                e->m_10[j].m_08 = gTimerFrames;
            }
        }
    } else {
        int bit = 1;

        for (i = 0; i < 20; i++) {
            if (!(bit & 0xFF06)) {
                int a = p->m_08 & bit;

                if (a != (p->m_0E & bit)) {
                    func_8005F514(e, bit, a ? 0xFF : 0);
                }
            }
            bit <<= 1;
        }
    }
}

void func_8005FB98(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        e->m_08 = 0;
        e->m_0B = 1;
        if (v == 0xFF) {
            e->m_04 = -0x7F;
            e->m_00 |= 4;
        } else if (v == 0) {
            e->m_00 &= ~4;
            if (e->m_00 & 8) {
                e->m_04 = 0x7F;
            } else {
                e->m_04 = 0;
            }
        }
        func_8005F480(e, 0x80, v);
    }
}

void func_8005FC40(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        e->m_08 = 0;
        e->m_0B = 1;
        if (v == 0xFF) {
            e->m_04 = 0x7F;
            e->m_00 |= 8;
        } else if (v == 0) {
            e->m_00 &= ~8;
            if (e->m_00 & 4) {
                e->m_04 = -0x7F;
            } else {
                e->m_04 = 0;
            }
        }
        func_8005F480(e, 0x20, v);
    }
}

/* The frame's input: the analogue values past 85 as directions, then the pad's buttons. */
void func_8005FCE8(Pad39 *p, CModuleMr3 *o, int *i) {
    Ent39 *e;

    if (D_800D5F6C && p->m_08) {
        func_80048CFC(o);
        VCALL39(o, 24, 0);
        VCALL39(o, 23, 0);
        VCALL39(o, 22, 0);
    }
    e = &ENTS39(o)[*i];
    if (!o->m_304) {
        Pad39 t;

        func_8005F464(e);
        if (e->m_04 < -84) {
            func_8005F480(e, 0x80, 0xFF);
        } else if (e->m_04 >= 85) {
            func_8005F480(e, 0x20, 0xFF);
        }
        if (e->m_05 < -84) {
            func_8005F480(e, 0x1000, 0xFF);
        } else if (e->m_05 >= 85) {
            func_8005F480(e, 0x4000, 0xFF);
        }
        if (e->m_07 < -84) {
            func_8005F480(e, 0x10, 0xFF);
        } else if (e->m_07 >= 85) {
            func_8005F480(e, 0x40, 0xFF);
        }
        func_8005FAB8(e, (Pad39 *)&e->m_19C);
        t.m_0A = 0;
        t.m_0C = 0;
        t.m_00 = 0;
        t.m_08 = p->m_08;
        t.m_0E = p->m_0E;
        t.m_08 &= ~0x100;
        t.m_0E &= ~0x100;
        // The copy without bit 8 is never used: the pad goes on as it is
        func_8005FAB8(e, p);
        func_8005F638(e);
    }
}

void func_8005FEB0(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_07 = -0x7F;
            e->m_00 |= 0x100;
        }
        if (v == 0) {
            e->m_07 = 0;
            e->m_00 &= ~0x100;
        }
        e->m_0A = 0;
        func_8005F480(e, 0x10, v);
    }
}

void func_8005FF34(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_07 = 0x7F;
            e->m_00 |= 0x200;
        }
        if (v == 0) {
            e->m_07 = 0;
            e->m_00 &= ~0x200;
        }
        e->m_0A = 0;
        func_8005F480(e, 0x40, v);
    }
}

void func_8005FFB8(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        e->m_09 = 0;
        if (v == 0xFF) {
            e->m_00 |= 0x1;
        }
        if (v == 0) {
            e->m_00 &= ~0x1;
        }
        func_8005F480(e, 0x4000, v);
    }
}

void func_80060038(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        e->m_09 = 0;
        if (v == 0xFF) {
            e->m_00 |= 0x2;
        }
        if (v == 0) {
            e->m_00 &= ~0x2;
        }
        func_8005F480(e, 0x8000, v);
    }
}

void func_800600B8(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_00 |= 0x80;
        }
        if (v == 0) {
            e->m_00 &= ~0x80;
        }
        func_8005F480(e, 0x200, v);
    }
}

void func_80060134(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_00 |= 0x10;
        }
        if (v == 0) {
            e->m_00 &= ~0x10;
        }
        func_8005F480(e, 0x800, v);
    }
}

void func_800601B0(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_00 |= 0x20;
        }
        if (v == 0) {
            e->m_00 &= ~0x20;
        }
        func_8005F480(e, 0x400, v);
    }
}

void func_8006022C(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        func_8005F480(e, 0x2000, v);
        e->m_0C = v == 0xFE || v == 0xFF;
    }
}

void func_80060298(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        int k = *i;
        int v = *st;

        func_8005F480(&ENTS39(o)[k], 0x1000, v);
        if (!o->m_304 && (u32)(o->m_race->m_1E08 - 2) < 2 && v == 0xFF) {
            func_8004C430(o, k);
        }
    }
}

void func_80060340(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        int k = *i;
        Ent39 *e = &ENTS39(o)[k];
        int v = *st;

        func_8005F480(e, 0x100, v);
        e->m_0E = v != 0;
        if (v == 0xFF) {
            Race *r = o->m_race;
            RaceEntry *b = 0;

            if (k >= 0) {
                b = &r->m_entries[k];
            }
            b->m_324 = 1;
            func_80073E54(o->m_3F4, b, o->m_3EC);
        }
    }
}

void func_80060410(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int x = *st;

        e->m_08 = 1;
        e->m_0B = 0;
        e->m_02 &= ~0xC;
        e->m_04 = x * 127 / 98;
        if (x < 0) {
            e->m_00 = (e->m_00 | 4) & ~8;
        } else if (x > 0) {
            e->m_00 = (e->m_00 | 8) & ~4;
        } else {
            e->m_00 &= ~0xC;
        }
    }
}

void func_800604D0(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        int x = *st;
        Ent39 *e = &ENTS39(o)[*i];
        u16 f = e->m_02 & ~3;

        e->m_02 = f;
        e->m_05 = x * 127 / 98;
        if (e->m_05 >= 64) {
            e->m_02 = f | 2;
            e->m_09 = 1;
        } else if (e->m_05 < -15) {
            e->m_02 = f | 1;
            e->m_09 = 1;
        } else if (e->m_00 & 2) {
            e->m_05 = 0x7F;
        } else if (e->m_00 & 1) {
            e->m_05 = -0x7F;
        } else {
            e->m_05 = 0;
        }
    }
}

/* A value from -98 to 98 scaled to a byte; past 21 either way, a direction's bit. */
void func_800605A4(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        int x = *st;
        Ent39 *e = &ENTS39(o)[*i];
        u16 f = e->m_02 & ~0x300;

        e->m_02 = f;
        e->m_07 = x * 127 / 98;
        if (e->m_07 >= 22) {
            e->m_02 = f | 0x200;
        } else if (e->m_07 < -21) {
            e->m_02 = f | 0x100;
        } else {
            e->m_07 = 0;
        }
        e->m_0A = 1;
    }
}

void func_80060650(void) {
}

void func_80060658(void) {
}

void func_80060660(void) {
}

/* Start pressed: a choice made when a list is up; else the pause menu, by the race's kind. */
void func_80060668(int *st, CModuleMr3 *o, int *i) {
    // A workaround (the permuter): the body in a do/while (0) for the registers
    do {
        if (o && *st == 0xFF) {
            CModuleGameMenu *m = o->m_B8;
            int none = m->m_keys.m_found;

            if (none == -1) {
                Mr3Step *l;
                int k;

                if (o->m_304) {
                    m->m_150 = none;
                }
                l = o->m_498;
                k = l->m_idx;
                if ((u32)k < 7) {
                    Seq *c = l->m_seqs[k];

                    if (*CHARS39(o)) {
                        CobjetStopAnims(*CHARS39(o), -1);
                    }
                    SeqResetLinks(c, -1);
                    o->m_498->m_idx = 7;
                    func_8005663C(o);
                } else if (o->m_B8 && o->m_B8->m_170 <= 0) {
                    int f = 1;

                    if (o->m_304) {
                        if (o->m_race->m_1E08 == 4) {
                            D_800CB410 = f;
                        }
                        f = 0;
                    } else if (o->m_race->m_00 & 0xA8) {
                        GameMenuOpenMenu(o->m_B8, "PauseTwoPlayers", 3, 0);
                        func_80040034(o->m_B8, 2);
                    } else {
                        func_80040034(o->m_B8, 1);
                        if (D_800D5FC8 != none || (gGameMode != 8 && gGameMode != 4)) {
                            GameMenuOpenMenu(o->m_B8, "PauseWithRestart", 3, 0);
                        } else {
                            GameMenuOpenMenu(o->m_B8, "PauseRetire", 3, 0);
                        }
                    }
                    if (f) {
                        int j;

                        VCALL39(o, 22, 0);
                        VCALL39(o, 24, 0);
                        for (j = 0; j < 2; j++) {
                            func_8005F380(&ENTS39(o)[j]);
                        }
                    }
                }
            }
        }
    } while (0);
}

void func_800608A8(int *st, CModuleMr3 *o, int *i) {
    int buf[4];

    if (o) {
        if (i && o->m_2F0) {
            func_8005F380(&ENTS39(o)[*i]);
        }
        if (*st == 0) {
            memset(buf, 0, sizeof(buf));
            buf[0] = 0xFF;
            o->m_B8->m_170 = 0;
            func_80060668(buf, o, i);
        }
    }
}

int func_8006095C(int *a, int *b) {
    int x = *a;
    int y = *b;
    int r = -1;

    if (x >= y) {
        r = y < x;
    }
    return r;
}

// A vector copied, all three loads first
static inline void VecCopy39(Vec39 *d, Vec39 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

// The model held (0x14D) and not let go (0x14E)
static inline int Held39(Def39 *d) {
    return d->m_14D && !d->m_14E;
}

/* A bike's animation each frame: its pose, a crash's and a trick's clips, the trick's name
 * shown (never: show stays 0, but the original keeps the block), then the pose's next step.
 * The clip table, the font's name and D_800C75D0 through small aliases, one la each as the
 * original's. */
void func_80060980(RaceEntry *o, u8 *p) {
    Ent39 *e = (Ent39 *)o->m_28;
    u32 now = gTimerGameTime;
    int show;
    int none;
    int still;
    Vec39 v;
    char buf[0x80];
    Lnk39 *l = (Lnk39 *)&o->m_anim;
    AnimTrackPlayer *pl;

    AnimSetPoseListed((Anim *)l, (Pose *)(p + 0xE0), 0x18, &D_800C7570);
    o->m_3DC = 0;
    if (now - o->m_530 < 250) {
        if (o->m_534) {
            func_80022CCC(&o->m_3EC, 0x320);
        } else {
            func_80022CCC(&o->m_3EC, -0x320);
        }
    } else {
        func_80022CCC(&o->m_3EC, 0);
    }
    show = 0;
    still = BIKE39(o)->m_158;
    if (!still) {
        o->m_186++;
    }
    if (o->m_185) {
        o->m_curPose = (Pose *)(p + 0x1C);
    }
    if (o->m_187 > 0) {
        Def39 *d = BIKE39(o);

        o->m_187 = 0;
        v = d->m_11C;
        if (d->m_59) {
            MotoCrash(d, 0);
        } else {
            func_800673CC(d);
        }
        o->m_3F4 = 0;
    } else {
        none = -1;
        if ((u8)(o->m_187 + 4) < 4) {
            if (!o->m_189) {
                Def39 *d;

                VecCopy39((Vec39 *)&o->m_1E0, &BIKE39(o)->m_11C);
                if ((u8)(o->m_187 + 2) < 2) {
                    o->m_187 = 2;
                    if (still & 1) {
                        if (o->m_1E0.vy & 1) {
                            o->m_2FC = 0;
                        } else {
                            o->m_2FC = 1;
                        }
                        TrackStart(&o->m_player,
                                   (AnimTrack *)o->m_3E0[((s8 *)&D_800C75F4_s)[o->m_2FC]], now,
                                   (int)o->m_curPose);
                    } else {
                        o->m_2FC = 2;
                        TrackStart(&o->m_player, (AnimTrack *)o->m_3E0[D_800C75F6], now,
                                   (int)o->m_curPose);
                    }
                    o->m_2F8 = 0;
                } else if (o->m_187 == -3) {
                    o->m_187 = 2;
                    o->m_2FC = 3;
                    TrackStart(&o->m_player, (AnimTrack *)o->m_3E0[D_800C75F7], now,
                               (int)o->m_curPose);
                    o->m_2F8 = 0;
                } else if (o->m_187 == -4) {
                    o->m_187 = 2;
                    if (BIKE39(o)->m_74 <= 0) {
                        o->m_2FC = 5;
                    } else {
                        o->m_2FC = 4;
                    }
                    TrackStart(&o->m_player, (AnimTrack *)o->m_3E0[((s8 *)&D_800C75F4_s)[o->m_2FC]],
                               now, (int)o->m_curPose);
                    o->m_2F8 = 0;
                }
                d = BIKE39(o);
                o->m_187 = 0;
                if (d->m_59) {
                    MotoCrash(d, 0);
                } else {
                    func_800673CC(d);
                }
                o->m_3F4 = 0;
                if (!o->m_player.m_on) {
                    o->m_187 = 0;
                }
            } else {
                o->m_187 = 0;
            }
        } else {
            int k = o->m_327;

            if (k != none) {
                pl = &o->m_player;
                if (!o->m_player.m_on) {
                    TrackStart(pl, (AnimTrack *)o->m_3E0[k], now, (int)o->m_curPose);
                }
                o->m_327 = none;
            } else if (e) {
                if (o->m_326) {
                    e->m_0D = k;
                } else {
                    if (e->m_0D != k) {
                        if (e->m_0D < o->m_3DE - 26) {
                            o->m_3DD = e->m_0D + 26;
                            if (!still && !o->m_3D8) {
                                if (o->m_43 != k && D_800C8A00) {
                                    func_80083D40(D_800C8A00, o->m_43, o->m_3DD - 26);
                                }
                                o->m_3D8 = gTimerGameTime;
                            }
                        }
                        e->m_0D = -1;
                    }
                    if (still) {
                        o->m_3D8 = 0;
                        o->m_3D4 = now;
                    } else if (o->m_3D8 && o->m_3D4 + 100 < now) {
                        TrackStart(&o->m_player, (AnimTrack *)o->m_3E0[o->m_3DD], now,
                                   (int)o->m_curPose);
                        o->m_326 = 1;
                        o->m_3D1 = 0;
                        ((Lap39 *)gRace->m_43C[o->m_43])->m_15C = 1;
                    }
                }
            }
        }
    }
    pl = &o->m_player;
    if (show && o->m_3DE > 26 && o->m_3DD >= 26) {
        Trick39 *t = &D_800C72C0[o->m_3DD];

        if (t->m_00) {
            int id;
            Screen *f;
            Text39 *x;

            if (o->m_3E4) {
                ((Text39 *)o->m_3E4)->m_04 = 1;
            }
            id = gRace->m_C4[0];
            f = ScreenListGet(&DisplayTableGetDisplay(&gDisplayTable, gRace->m_display)->m_screens,
                              id);
            sprintf(buf, D_800C7638, t->m_00, t->m_04);
            {
                int fx = f->m_cx;
                int fy = f->m_bottom - 10;

                x = HudListAddText(gHud, id, buf, fx, fy, -1, 0);
            }
            if (x) {
                x->m_04 = 1000;
                x->m_3C = 0x210;
                x->m_4A = 0x13;
                o->m_3E4 = x;
            }
            show = 0;
        }
    }
    if (o->m_player.m_on) {
        int done;

        TrackPlay(pl, now);
        o->m_curPose = &o->m_player.m_pose; // the pose the track plays
        AnimEasePoseListed((Anim *)l, o->m_curPose, 1, &D_800C75D0_s);
        o->m_3DC = pl->m_track->m_0C;
        done = !o->m_player.m_on;
        if (o->m_326) {
            Trick39 *t = &D_800C72C0[o->m_3DD];
            u32 start = pl->m_start;
            u32 len = pl->m_track->m_length;
            u32 el = now - start; // before the still test: the branch's delay slot

            if (!still) {
                if (el > len >> 1 && !o->m_3D1) {
                    SfxPlay(t->m_06, 0x7F);
                    o->m_3D1 = 1;
                }
                if (done) {
                    o->m_3D2 = t->m_04;
                    if (o->m_43 != -1 && D_800C8A00) {
                        func_80083E14(D_800C8A00, o->m_43, 3, 2000, o->m_3D2);
                    }
                }
            } else {
                u32 q = len >> 2;
                u32 a = start + q;
                u32 end = start + len - q;

                if (a < now && now < end) {
                    done = 1;
                    o->m_player.m_on = 0;
                    o->m_187 = -1;
                }
                if (o->m_326 == 1 && now >= end) {
                    int h = t->m_04 >> 1;

                    o->m_3D2 = h;
                    if (o->m_43 != -1 && D_800C8A00) {
                        func_80083E14(D_800C8A00, o->m_43, 4, 2000, h);
                    }
                    o->m_326++;
                }
            }
        }
        if (done) {
            o->m_3D8 = 0;
            o->m_3D4 = now;
            o->m_326 = 0;
            o->m_3D1 = 0;
        }
    } else if ((int)(o->m_flags << 26) >> 27 == 1) {
        if (o->m_3F4 || !o->m_curPose) {
            if (o->m_189) {
                o->m_curPose = (Pose *)(p + 0x1C);
            } else {
                int k = ((Mode39 *)o->m_2C)->m_3EC;

                if ((u32)(k - 5) < 2) {
                    RiderAnimFromInput(&o->m_3EC, o, p);
                } else {
                    RiderAnimRide(&o->m_3EC, o, p, k != 1);
                }
                if (!o->m_187) {
                    o->m_3DC = 0xF;
                }
            }
        }
    } else {
        Def39 *d = BIKE39(o);
        int free = !d->m_14D;

        if (free) {
            int k = ((Mode39 *)o->m_2C)->m_3EC;

            if ((u32)(k - 5) < 2) {
                RiderAnimHold(&o->m_3EC, o, p);
            } else {
                RiderAnimRide(&o->m_3EC, o, p, k == 2);
                if (!o->m_187) {
                    o->m_3DC = 0xF;
                }
            }
        } else if (Held39(d)) {
            o->m_curPose = (Pose *)(p + 0x1C);
        }
    }
    if (still) {
        o->m_186 = 0;
    }
    if (o->m_3F4) {
        AnimEasePoseListed((Anim *)l, o->m_curPose, 0x18, &D_800C7570);
    } else {
        AnimSetAnglesListed((Anim *)l, o->m_curPose, 0x18, &D_800C7570);
        o->m_3F4 = 1;
    }
}

void func_80061250(RaceEntry *o) {
    func_80061284(o);
    o->m_185 = 0;
    o->m_3E4 = 0;
    o->m_3DD = 0x1A;
}

// The channel at 0x100 of a link's object
static inline Ctl39 *Chan39Of(Lnk39 *l) {
    return &l->m_08->m_100;
}

// Both cameras placed at a model's position
static inline void Cams39(RaceEntry *o, Def39 *d) {
    Vec39 v = d->m_08;

    func_80081F28(o->m_54, &v);
    func_80081F28(o->m_C8, &v);
}

/* A bike's state reset: its sound stopped, its controls cleared, its cameras placed. */
void func_80061284(RaceEntry *o) {
    Lnk39 *l;
    Ctl39 *c;

    o->m_325 = 0;
    o->m_530 = -10000;
    o->m_534 = 0;
    if (o->m_31C) {
        CockpitReset(o->m_31C, o);
    }
    RiderReset(&o->m_3EC);
    o->m_3F4 = 0;
    o->m_187 = 0;
    o->m_188 = 0;
    o->m_189 = 0;
    o->m_18A = 0;
    l = (Lnk39 *)&o->m_anim;
    Chan39Of(l)->m_36 &= ~0x1000;
    c = Chan39Of(l);
    if (!(c->m_36 & 0x1000)) {
        c->m_0C = c->m_04 ? c->m_04->m_10 : 0;
    }
    l->m_34 = 0;
    o->m_player.m_on = 0;
    o->m_3D8 = 0;
    o->m_3D4 = 0;
    o->m_326 = 0;
    o->m_3D1 = 0;
    o->m_3D2 = 0;
    if (BIKE39(o)) {
        Cams39(o, BIKE39(o));
    }
    o->m_184 = 0;
    o->m_538 = -1;
}

// The division by hand: the original has the two scales' loads between its div and the
// mfhi, and mfhi before mflo, which a C division (one insn to GCC, its moves together)
// can't give: each step is a volatile asm (docs/matching_techniques.md, "Divides and
// multiplies by hand").
#define DIV39(a, b) __asm__ volatile("div\t$0,%0,%1" : : "r"(a), "r"(b))
#define MFLO39(x) __asm__ volatile("mflo %0" : "=r"(x))
#define MFHI39(x) __asm__ volatile("mfhi %0" : "=r"(x))

/* Frame f's texture coordinates (and clut row) set on the prims. The coordinates are read
 * first and added after: with the add in each read, the m_06 or m_08 giv is the one left
 * out of the combined pointer, and the adds go in another order. */
void func_8006139C(Anim39 *a, int f) {
    int n = a->m_03;

    if (n) {
        int clut = 0;
        int uv;
        Prim39 **p;
        Uv39 *u;

        if (a->m_04) {
            clut = ((f >> 2) << 6) | (f & 3);
        }
        {
            int q, r, w, h;

            DIV39(f, a->m_00);
            w = a->m_01;
            h = a->m_02;
            MFHI39(r);
            MFLO39(q);
            uv = (r * w) | ((q * h) << 8);
        }
        u = a->m_0C;
        p = a->m_08;
        for (; n != 0; n--) {
            Prim39 *q = *p++;
            int u0 = u->m_02;
            int u1 = u->m_04;
            int u2 = u->m_06;
            int u3 = u->m_08;
            int c = u->m_00;

            u0 += uv;
            u1 += uv;
            u2 += uv;
            u3 += uv;
            c += clut;
            q->m_0E = c;
            q->m_0C = u0;
            q->m_10 = u1;
            q->m_14 = u2;
            q->m_16 = u3;
            u++;
        }
    }
}
