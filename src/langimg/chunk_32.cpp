#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "langimg/spadstack.h"
#include "langimg/anim.h"
#include "langimg/frame.h"
#include "langimg/screen.h"
#include "langimg/display.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/racepanel.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-33-langimg-chunk32.md). */

extern "C" {
struct Tag32 {
    u8 m_00[8];
};
// A point of a bike's path, 32 bytes
struct Pt32 {
    Vector3 m_00;
    Tag32 m_0C;
    u16 m_14[4];
    int m_1C;
};
// A bike's path: its points
struct Path32 {
    int m_00;
    Pt32 *m_04;
};
struct Ctl32 {
    u8 m_00[4];
    s8 m_04;
};
struct Body32 {
    u8 m_00[0x30];
    struct Body32 *m_30;
    u8 m_34[0x20];
    struct Bike32 *m_54;
    u8 m_58[0xC];
    Vector3 m_64;
    u8 m_70[0x9C];
    int m_10C;
    u8 m_110[0x11C];
    Ctl32 **m_22C;
    u8 m_230[0x2F9];
    s8 m_529;
    s8 m_52A;
    u8 m_52B;
    int m_52C;
    int m_530;
};
// A bike, 0x568 bytes (chunk_38's Bike38)
struct Bike32 {
    union {
        u32 m_00;    // flags: bits 1-5, its kind
        u8 m_00b[4]; // 1: its state
        struct {
            u32 m_b0 : 1;
            int m_kind : 5;
        } m_f;
    };
    u8 m_04[0x2C];
    Body32 *m_30;
    u8 m_34[0xD];
    s8 m_41;
    s8 m_42;
    s8 m_43;
    s8 m_44;
    u8 m_45[0x144];
    s8 m_189;
    u8 m_18A[0x12E];
    Vector3 m_2B8;
    u8 m_2C4[0x58];
    int m_31C;
    s8 m_320;
    u8 m_321[4];
    s8 m_325;
    u8 m_326[0x38];
    short m_35E;
    u8 m_360[0x68];
    int m_3C8[2];
    u8 m_3D0[0x170];
    int m_540;
    int m_544;
    Vector3 m_548;
    union {
        Tag32 m_554;
        short m_554s[4];
    };
    Path32 *m_55C;
    int m_560;
    int m_564;
};
// A step of the race's sequence, 20 bytes
struct Step32 {
    int m_00; // its kind, 0 to 10
    int m_04;
    int m_08;
    Bike32 *m_0C;
    Body32 *m_10;
};
// The race's sequence of steps (the race's 0x494)
struct Seq32 {
    Step32 *m_00;
    int m_04; // the current step
    int m_08; // the count
};
// The run (chunk_38's Run38)
struct Ent32 {
    u8 m_00[0x15C];
    int m_15C;
};
// An element of a list, linked at 0x0C
struct Node32 {
    u8 m_00[0xC];
    struct Node32 *m_0C;
    u8 m_10[8];
    u32 m_18; // bits 0-1, bits 6-11: its kind
};
struct List32 {
    u8 m_00[4];
    Node32 *m_04;
};
// A sprite (what func_80053198 returns)
struct Spr32 {
    u8 m_00[8];
    short m_08;
    u8 m_0A[2];
    short m_0C;
};
// One of a sprite's parts (what func_800841BC returns)
struct Part32 {
    u8 m_00[0xC];
    struct {
        u32 a : 30;
        u32 b : 2;
    } m_0C;
    u8 m_10[4];
    struct {
        u32 a : 12;
        u32 b : 10;
    } m_14;
    struct {
        u32 a : 10;
    } m_18;
    struct {
        u32 a : 6;
        u32 b : 16;
        u32 c : 5;
    } m_1C;
};
// A player's view (the race's 0x43C)
struct Pl32 {
    u8 m_00[0xF8];
    Vector3 m_F8;
};
// What the vtable's call returns (func_80052868)
struct Ob32 {
    u8 m_00[0x9C];
    void *m_9C;
};
// The race (chunk_38's Own38)

/* The file's .data (0x800C675C): a header's colours nothing reads, then a
 * word this file reads with $gp; chunk_33's data follows (one file?) */
static int sColours[4] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int D_800C676C = 0;
extern u8 D_800C885C;
extern u8 D_800C885D;
extern int D_800C8860;
extern int D_800C89FC;
extern int D_800CB368;
extern int D_800CB374;
extern int D_800CB3BC;
extern int D_800CB410;
extern void *gHud;
extern int D_800CBD50;
extern int D_800CBD64;
extern int D_800CC07C;
extern int D_800CC07C_a[] __asm__("D_800CC07C");
extern int D_800CC084;
extern int D_800CC084_a[] __asm__("D_800CC084"); // split, loaded where it is read
extern char D_800D4798;
extern int D_800D49A4;
extern u32 D_800D49F0;
extern int D_800D5F30;
extern int gGameTrack;
extern int gGameMode;
extern int gGameCheats;
extern int D_800D5FD8;

extern void *D_800C8A00;
extern void *gSkidMarks;
extern int gParticles[];
void func_800831BC(int t, int i, int k, void *w, int flags);
void func_8008388C(void *h, int i, int k, void *w, int flags, int c);
void func_80052868(CModuleMr3 *o, Display *s);
extern int D_800CA948;
void CockpitDraw(int a, Bike32 *b, void *m);
void BikeDraw(CModuleMr3 *o, int i, Bike32 *b, void *m, void *prev, int l, int z);
void func_800A7034(void *f, ...);
void func_800544A8(CModuleMr3 *o);
void func_8004F828(int a, int b);
void ParticlesDraw(int *p);
void SkidMarksDraw(void *p);
void func_80053F54(CModuleMr3 *o, int i);
void func_80053D4C(CModuleMr3 *o);
void CobjetListDraw(void *l, int start, int n);
void func_80085258(void);
void func_80084E1C(Race *r, int a, Bike32 *b, int s);
void func_800547FC(CModuleMr3 *o, Display *s, int i, int a);
void func_800539DC(CModuleMr3 *o, int i);
void HudListDraw(void *c, int id);
void func_80086A78(void *m);
void HudFeedDraw(void *g);
void func_80084D58(void);
void func_80052720_o(CModuleMr3 *o) __asm__("func_80052720");
int SeqSetStart(List32 *l, Node32 *n, int a, int b, int c);
void MotoPlaceAt(Body32 *a, Vector3 *b, Tag32 *c);
void MotoPlaceFrom(Body32 *a, Body32 *b, CModuleMr3 *o);
void func_800536F4(CModuleMr3 *o, int i, Spr32 *s);
void func_80053738(CModuleMr3 *o, int i);
void func_800537FC(CModuleMr3 *o, int i, Bike32 *b);
void func_80067650(Body32 *a, Body32 *b, CModuleMr3 *o);
int HudListHasId(void *c, int id);
void SfxPlay(int a, int b);
void SfxStopRace(void);
void func_80077BE4(int img, int a, int x, int y);
int func_8008280C(int a, int b, int c, int d);
void func_80083618(int a, int i);
Part32 *func_800841BC(Spr32 *s, int b, int c);
void func_800842E8(Spr32 *s, int a, int b, int c);
int func_800846AC(Race *r, Bike32 *b, int k, Screen *s, int i, int f);
void func_800846FC(void);
void func_80084720(CModuleMr3 *o, Display *s);
void func_80085C28(int *a);
void func_800A6788(int a, int b);

int func_800514F4(Bike32 *b, CModuleMr3 *o);
int func_80051578(Bike32 *b);
void func_800515A8(Bike32 *b, int n, CModuleMr3 *o);
int func_80051618(Bike32 *b, CModuleMr3 *o);
void func_80051884(Bike32 *b);
void func_80051940(Bike32 *b, int x);
void func_80051A84(Seq32 *s, CModuleMr3 *o);
void func_80051AB0(Seq32 *s, int i, int kind, int a, Bike32 *b, Body32 *c);
int func_80051AE0(Seq32 *s, CModuleMr3 *o, int i);
int func_80051DC4(Seq32 *s, CModuleMr3 *o);
int func_80051EA4(Seq32 *s, CModuleMr3 *o);
Step32 *func_80052120(Seq32 *s);
int func_8005215C(CModuleMr3 *o);
void func_80052720(void);
void func_80052EB0(CModuleMr3 *o);
void func_80053048(CModuleMr3 *o);
Spr32 *func_80053198(CModuleMr3 *o, int i);
void func_80053250(CModuleMr3 *o, int i);
}

int func_800514F4(Bike32 *b, CModuleMr3 *o) {
    int n = func_80051618(b, o);
    int r = 0;

    if (n) {
        b->m_540 += n;
        n = b->m_540;
        if (b->m_544 < n) {
            b->m_544 = n;
            func_800515A8(b, n, o);
        }
        if (func_80051578(b)) {
            r = 1;
        }
    }
    return r;
}

int func_80051578(Bike32 *b) {
    if (!b->m_55C) {
        return 0;
    }
    return b->m_540 >= b->m_55C->m_00 - 1;
}

void func_800515A8(Bike32 *b, int n, CModuleMr3 *o) {
    Race *r = o->m_race;

    if (!(r->m_00 & 0xA8) && b->m_55C) {
        r->m_1DF0 = b->m_55C->m_04[n].m_14[D_800D5F30];
        SfxPlay(0x45, 0x7F);
    }
}

static inline void func_80051618_set(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

int func_80051618(Bike32 *b, CModuleMr3 *o) {
    int r;
    Path32 *p = b->m_55C;
    Vector3 pos;

    if (!p) {
        return 0;
    }
    r = 0;
    pos = b->m_30->m_64;
    if (b->m_540 + 1 < p->m_00) {
        Pt32 *pt = &p->m_04[b->m_540];
        Vector3 next = pt[1].m_00;
        Vector3 cur = pt->m_00;
        Vector3 d1, d2;
        int ok;

        VecSubTo(&d1, &next, &cur);
        d1.vy = 0;
        VecSubTo(&d2, &pos, &next);
        d2.vy = 0;
        ok = VecDotFix(&d2, &d1) > 0;
        if (ok) {
            if (VecLengthSq(&d2) > 0x10000000) {
                ok = 0;
            }
            if (ok) {
                if ((*b->m_30->m_22C)->m_04 == 6 && b->m_540 < b->m_55C->m_00 - 2) {
                    ok = 0;
                }
                if (ok) {
                    func_80051618_set(&b->m_548, &next);
                    r = 1;
                    if (b->m_540 < b->m_55C->m_00 - 1) {
                        b->m_554 = pt[1].m_0C;
                    }
                    if (gGameTrack == 11 && b->m_540 == 3 && b->m_44 == 1 && gRace &&
                        (gRace->m_race->m_00 & 0xA8)) {
                        b->m_554s[1] = 0;
                    }
                }
            }
        }
    }
    return r;
}

void func_80051884(Bike32 *b) {
    Body32 *s = b->m_30;

    if (s && s->m_529 && s->m_52A && !func_80051578(b)) {
        if (s->m_530 >= 0x899 || (s->m_530 >= 0x1F5 && !s->m_10C)) {
            MotoPlaceAt(s, &b->m_548, &b->m_554);
            if (!b->m_540) {
                s->m_52A = 0;
            }
            b->m_564 = 1;
        }
    }
}

void func_80051940(Bike32 *b, int x) {
    if (gRace->m_race->m_10->m_state == 5) {
        int on = b->m_564;
        int was = on;

        if (x >= 0xF01) {
            on = 0;
        } else if (x < 0x100) {
            on = 1;
        }
        if (on && !was) {
            b->m_560++;
            gRace->m_race->m_lapTimes[b->m_44][0] += 5000;
            if (b->m_43 != -1) {
                Spr32 *p;

                RacePanelSetLap(gRacePanel, b->m_43, b->m_560, 0);
                p = func_80053198(gRace, b->m_43);
                if (p) {
                    Part32 *q = func_800841BC(p, 2, 1);

                    if (q) {
                        q->m_1C.a = 1;
                        q->m_1C.b = 1000;
                        q->m_1C.c = 0;
                    }
                }
            }
        }
        b->m_564 = on;
    }
}

void func_80051A84(Seq32 *s, CModuleMr3 *o) {
    func_80051DC4(s, o);
    s->m_04 = -1;
}

void func_80051AB0(Seq32 *s, int i, int kind, int a, Bike32 *b, Body32 *c) {
    Step32 *p = &s->m_00[i];

    p->m_00 = kind;
    p->m_08 = a;
    p->m_0C = b;
    p->m_10 = c;
}

int func_80051AE0(Seq32 *s, CModuleMr3 *o, int i) {
    int r = 0;
    int n = s->m_08;

    if (i >= 0) {
        goto test;
    next:
        i++;
    test:
        if (i < n) {
            Step32 *p = &s->m_00[i];
            int kind = p->m_00;

            p->m_04 = p->m_08;
            switch (kind) {
            case 1:
            case 8:
            case 9:
            case 10:
                r = 1;
                // falls through (with a break, GCC lays the cases out differently)
            case 0:
                if (p->m_04 >= 0) {
                    r = 1;
                }
                break;
            case 2:
            case 4:
                if (!o->m_304 && !(o->m_race->m_00 & 0x102)) {
                    Race *rr = o->m_race;
                    Bike32 *b = 0;

                    if (rr->m_1E24[0] >= 0) {
                        b = &((Bike32 *)rr->m_entries)[rr->m_1E24[0]];
                    }
                    if (b->m_00b[1] == 3 && (!b->m_41 || kind == 4) && rr->m_1F58) {
                        Body32 *nb, *old;

                        if (kind == 2) {
                            func_800A6788(14, 0);
                        }
                        old = b->m_30;
                        nb = (Body32 *)o->m_race->m_1F58;
                        p->m_0C = b;
                        p->m_10 = b->m_30;
                        b->m_30 = nb;
                        b->m_00 = (b->m_00 & ~0x3E) | 4;
                        nb->m_54 = b;
                        func_80067650(nb, old, o);
                        p->m_04 = p->m_08;
                        r = 1;
                    }
                }
                break;
            case 3: {
                Step32 *q = &s->m_00[s->m_04];

                if (q->m_00 == 2) {
                    p->m_0C = q->m_0C;
                    p->m_10 = q->m_10;
                    p->m_04 = p->m_08;
                    r = 1;
                }
                break;
            }
            case 5: {
                Race *rr = o->m_race;

                if (!(rr->m_00 & 0xA8)) {
                    Bike32 *b = 0;

                    if (rr->m_1E24[0] >= 0) {
                        b = &((Bike32 *)rr->m_entries)[rr->m_1E24[0]];
                    }
                    if (b->m_00b[1] == 3) {
                        r = 1;
                        ((Ent32 *)o->m_43C[0])->m_15C = 6;
                        o->m_382 = 0;
                        SfxStopRace();
                    }
                }
                break;
            }
            case 7:
                r = SeqSetStart((List32 *)o->m_6C, (Node32 *)o->m_498->m_seqs[8], 1, 0, -1) != 0;
                break;
            case 6:
                break;
            }
            if (!r) {
                goto next;
            }
        }
    }
    s->m_04 = i;
    return r;
}

int func_80051DC4(Seq32 *s, CModuleMr3 *o) {
    int r = 0;

    if (s->m_04 >= 0 && s->m_04 < s->m_08) {
        Step32 *p = &s->m_00[s->m_04];

        r = 1;
        switch (p->m_00) {
        case 0:
        case 1:
        case 2:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
            break;
        case 3:
        case 4: {
            Bike32 *b = p->m_0C;
            Body32 *n, *old;

            b->m_00 = (b->m_00 & ~0x3E) | 2;
            n = p->m_10;
            old = b->m_30;
            b->m_30 = n;
            n->m_54 = b;
            MotoPlaceFrom(n, old, o);
            break;
        }
        case 5:
            o->m_382 = 1;
            break;
        }
    }
    if (r) {
        D_800CB3BC = 1;
    }
    return r;
}

// The search is a goto loop: written as a for or a while, GCC copies its first test before it.
int func_80051EA4(Seq32 *s, CModuleMr3 *o) {
    int r = 0;

    if (s->m_04 >= 0 && s->m_04 < s->m_08) {
        Step32 *p = &s->m_00[s->m_04];
        int done = 0;

        r = 1;
        switch (p->m_00) {
        case 8:
            p->m_04 -= gTimerElapsed;
            done = p->m_04 < 0 && (u32)(o->m_race->m_1E08 - 5) < 4;
            break;
        case 10:
            done = !HudListHasId(gHud, 3) && !HudListHasId(gHud, 4);
            break;
        case 9: {
            Node32 *n = ((List32 *)o->m_6C)->m_04;
            int found = 0;

            goto test;
        next:
            n = n->m_0C;
        test:
            if (n) {
                // A workaround: the do { } while (0) weighs the node's uses as a loop's, which
                // puts it in $a0 as in the original (the permuter's find).
                do {
                    if ((u32)(((n->m_18 >> 6) & 0x3F) - 5) >= 3 || !(n->m_18 << 30)) {
                        goto next;
                    }
                    found = 1;
                } while (0);
            }
            done = !found;
            break;
        }
        case 1:
            Mr3HidePlaces(o);
            done = 1;
            break;
        case 3:
        case 4:
            p->m_04 -= gTimerElapsed;
            if (p->m_04 < 0) {
                done = 1;
                o->m_382 = -1;
                SfxStopRace();
            }
            break;
        case 0:
        case 2:
            p->m_04 -= gTimerElapsed;
            if (D_800CB410 || p->m_04 < 0) {
                done = 1;
            }
            break;
        case 5:
            if (!((Ent32 *)o->m_43C[0])->m_15C) {
                done = 1;
            }
            break;
        case 7:
            if (!o->m_498->m_seqs[8] || !(((Node32 *)o->m_498->m_seqs[8])->m_18 << 30)) {
                done = 1;
            }
            break;
        case 6:
            break;
        }
        if (done) {
            func_80051DC4(s, o);
            r = func_80051AE0(s, o, s->m_04 + 1);
        }
        if (!r) {
            o->m_B8->m_keys.m_04 = -1;
        }
    }
    return r;
}

Step32 *func_80052120(Seq32 *s) {
    Step32 *p = 0;

    if (s->m_04 >= 0 && s->m_04 < s->m_08) {
        p = &s->m_00[s->m_04];
    }
    return p;
}

/* The race's draw: the HUD's two sets of lines, then each view's scene (func_80053F54), its
 * sprites, the map, the bikes' names, then the text. The index is the original's store-flag
 * (sltu in the delay slot) when written i = m != 0; with the flag in an if under it, or as
 * m && ..., the jump pass makes both store-flags. Needs -fmove-all-movables (the loop's
 * constants hoisted and spilled into $t0) and the loop's index apart from the blocks' (int j).
 * Two shapes from group D25c give the original's registers and branches:
 * - c is one variable for the first block's 0x100 and the second block's flag. It is then live
 *   in the first loop and can't share $s3 with f, takes $s4 first, and the 0x200 gets $s3;
 * - the 0x200 is set in both arms of the flag's if. The else arm then isn't empty, so the jump
 *   pass keeps the branch (no store-flag) and the j over the arm. reorg fills the bne's slot
 *   with the then arm's 0x200 and the j's with the 1. */
// Group X2: no local for o->m_C4, read at each use (12 -> 11 aligned).
int func_8005215C(CModuleMr3 *o) {
    int i;
    int c;

    gRace = (CModuleMr3 *)gModuleAdding;
    CModuleKeepDraw(o);
    if (D_800C89FC && !((s8 *)D_800C89FC)[2]) {
        int f;

        if (o->m_race->m_00 & 0xA8) {
            f = -1;
            i = 1;
        } else {
            f = 0x20;
            i = 0;
        }
        c = 0x100; // c, the flag below, is live here: $s4, not f's $s3
        do {
            func_800831BC(D_800C89FC, i, f, ScreenListGet(&gDisplay->m_screens, o->m_C4[i]), c);
        } while (--i >= 0);
    }
    if (D_800C8A00 && !((s8 *)D_800C8A00)[0]) {
        int w;

        c = 0;
        {
            int m = o->m_race->m_00 & 0xA8;

            i = m != 0;
            if (m && D_800D49A4 == 1) {
                w = 0x200;
                c = 1;
            } else {
                w = 0x200; // in both arms: the branch and the j, not a store-flag
            }
        }
        do {
            func_8008388C(D_800C8A00, i, 0x1E, ScreenListGet(&gDisplay->m_screens, o->m_C4[i]), w,
                          c);
        } while (--i >= 0);
    }
    func_80052868(o, gDisplay);
    func_800A7034((void *)func_800544A8, o);
    RacePanelUpdateRow(gRacePanel, -1, o);
    {
        int j;
        s8 *sel = o->m_470;
        void **grp = o->m_310;
        int *d4 = o->m_D4;

        for (j = 0; j < 2; j++, grp++, d4++) {
            Mr3Flags fl = o->m_488[j];

            if (fl.b0) {
                DisplayVtEntry *e = &gDisplay->m_vt[14];
                Screen *g = ((Screen * (*)(void *, int)) e->m_func)((char *)gDisplay + e->m_delta,
                                                                    o->m_BC[j]);
                void *s = g->m_camera;

                if (s) {
                    func_8004F828((int)o, (int)s);
                    if (fl.b7) {
                        ParticlesDraw(gParticles);
                        SPAD_STACK(0x1F800400);
                        SkidMarksDraw(gSkidMarks);
                        SPAD_STACK_END();
                    }
                    func_80053F54(o, j);
                    func_80053D4C(o);
                    if (fl.b4 && *o->m_84 > 0) {
                        CobjetListDraw((void *)o->m_74, 0, *o->m_84);
                    }
                    if (fl.b9 && o->m_race->m_1E08 == 3) {
                        int a;
                        Display *sys;

                        if (D_800D49F0 & 7) {
                            Race *r;
                            Bike32 *b;
                            int n;

                            func_80085258();
                            b = 0;
                            n = sel[j];
                            r = o->m_race;
                            if (n >= 0) {
                                b = &((Bike32 *)r->m_entries)[n];
                            }
                            func_80084E1C(r, (int)o->m_43C[j], b, r->m_08);
                        }
                        sys = gDisplay;
                        a = 0;
                        if (D_800D49A4 == 1 && (o->m_race->m_00 == 0x20 || o->m_race->m_00 == 8)) {
                            a = 1;
                        }
                        func_800547FC(o, sys, j, a);
                        {
                            int kind = o->m_race->m_10->m_state;

                            if (kind != 1 && kind != 2 && kind != 4 && kind != 5 && kind != 6) {
                                func_800539DC(o, j);
                            }
                        }
                    }
                    if (fl.b2) {
                        AnimListDraw((AnimList *)o->m_3E0, (Camera *)s);
                    }
                    if (fl.b8) {
                        HudListDraw(gHud, o->m_BC[j]);
                    }
                    if (!o->m_304 && fl.b9) {
                        func_80053250(o, j);
                        if (o->m_race->m_1E08 < 4 && !(o->m_race->m_00 & 0xA8) && o->m_484) {
                            func_80086A78(o->m_484);
                        }
                    }
                    if (fl.b8) {
                        HudListDraw(gHud, o->m_C4[j]);
                        HudListDraw(gHud, *d4);
                        HudFeedDraw(*grp);
                    }
                }
            }
        }
    }
    i = *(int *)((char *)gDisplay + 0x34) - 1;
    do {
        HudListDraw(gHud, i);
    } while (--i >= 0);
    func_80052EB0(o);
    if (o->m_35C) {
        func_80084D58();
    }
    o->m_490 = 0;
    func_80052720_o(o);
    gRace = 0;
    return 1;
}

/* Bit 0 of D_800D5FD8 blinks (cleared every 64 frames, set 32 frames later), and its bits 3 to 0
 * are written into D_800D4798 as a string of '0's and '1's and drawn. The digit's address is
 * taken before its test, from the text's own name (d, a copy of it, clears the first byte), and
 * the next byte's index is a variable of its own; the call's coordinates are read into locals
 * first. */
void func_80052720(void) {
    if (gGameCheats & 0x400) {
        int c = ++D_800C676C;
        int m;
        int i;
        DisplayVtEntry *e;

        if (!(c & 0x3F)) {
            D_800D5FD8 &= ~1;
        } else if (!(c & 0x1F)) {
            D_800D5FD8 |= 1;
        }
        m = 8;
        i = 0;
        {
            char *d = &D_800D4798;

            *d = 0;
            while (i < 4) {
                char *p = &(&D_800D4798)[i];
                char c = '0';

                if (D_800D5FD8 & m) {
                    c = '1';
                }
                m >>= 1;
                *p = c;
                {
                    int j = i + 1;
                    (&D_800D4798)[j] = 0;
                    i = j;
                }
            }
        }
        e = &gDisplay->m_vt[14];
        ((int (*)(void *, int))e->m_func)((char *)gDisplay + e->m_delta, 0);
        if (gFontColour != 0xFFFF) {
            gFontColour = 0xFFFF;
            FontSetColour();
        }
        {
            int x = gScreen->m_left + 0x1E;
            int y = gScreen->m_bottom;

            FontDraw((Font *)D_800CC07C_a[0], &D_800D4798, x, y, 0);
        }
    }
}

static inline void VecCopyL32(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Each bike's detail level for each player's view (by its distance, 4 when unseen), then
 * the bikes drawn for each view at the level the two views agree on. Compiled, not
 * hand-written (docs/matching/issue-33-langimg-chunk32.md, wave 14): the `sub` is
 * MULSHIFT's, the $t1 saved around each call GCC's caller-save. The views' tables are
 * indexed by j, not stepped through pointers: loop.c's givs are the original's stack
 * slots (group D41). */
void func_80052868(CModuleMr3 *o, Display *s) {
    int lv[2][5];
    Vector3 w;
    Vector3 t;
    Vector3 d;
    int depth;
    int j;
    int n = o->m_488[0].b0 + o->m_488[1].b0;

    for (j = 0; j < 2; j++) {
        Pl32 *p;

        if (o->m_488[j].b0 && (p = (Pl32 *)o->m_43C[j])) {
            int i;
            Bike32 *b = (Bike32 *)o->m_race->m_entries;

            for (i = 0; i < 5; b++, i++) {
                if ((b->m_00 >> 6) & 1) {
                    int l = 4;
                    int old;

                    if (i != 1 || o->m_race->m_00 != 2 || b->m_00b[1] != 3) {
                        int hit = FrustumContains(&o->m_49C[j], &b->m_30->m_64, 0x3000,
                                                  o->m_world->m_38, &depth);

                        if (hit || b->m_189) {
                            int ax, ay, az, mx, dist;
                            Vector3 *f = &p->m_F8;

                            if (hit) {
                                VecCopyL32(&w, &b->m_30->m_64);
                            } else {
                                VecCopyL32(&t, &b->m_2B8);
                                VecCopyL32(&w, &t);
                            }
                            VecSubTo(&d, &w, f);
                            ax = d.vx;
                            ay = d.vy;
                            az = d.vz;
                            if (ax < 0) {
                                ax = -ax;
                            }
                            if (ay < 0) {
                                ay = -ay;
                            }
                            if (az < 0) {
                                az = -az;
                            }
                            mx = ax;
                            if (mx < ay) {
                                mx = ay;
                            }
                            if (mx < az) {
                                mx = az;
                            }
                            dist = MULSHIFT((mx * 2 + ax + ay + az) / 3, D_800CA948 * 16, 12);
                            if (dist < 0xC000) {
                                l = 2;
                                if (n == 1) {
                                    l = 3;
                                }
                            } else if (dist < 0xF000) {
                                l = 2;
                            } else if (dist < 0x1E000) {
                                l = 1;
                            } else {
                                l = 0;
                            }
                            // The kind as shifts, not m_f.m_kind: GCC folds the bitfield's
                            // == 1 into andi 0x3E and a compare with 2
                            if ((o->m_race->m_1E08 == 4 && (int)(b->m_00 << 26) >> 27 == 1) ||
                                b->m_189 || (n == 1 && !gGameMode)) {
                                l = 3;
                            }
                        }
                    }
                    old = b->m_3C8[j];
                    if (l >= old) {
                        b->m_3C8[j] = l;
                        lv[j][i] = l;
                    } else {
                        b->m_3C8[j] = l;
                        lv[j][i] = old;
                    }
                }
            }
        }
    }
    {
        Ob32 *obj = 0;
        int key = -1;
        int i;
        Bike32 *b;

        o->m_394 = 0;
        b = (Bike32 *)o->m_race->m_entries;
        for (i = 0; i < 5; b++, i++) {
            if ((b->m_00 >> 6) & 1) {
                void *prev = 0;

                for (j = 0; j < 2; j++) {
                    if (o->m_488[j].b0) {
                        void *mdl;

                        if (key != o->m_BC[j]) {
                            DisplayVtEntry *e;

                            key = o->m_BC[j];
                            e = &s->m_vt[14];
                            obj =
                                ((Ob32 * (*)(void *, int)) e->m_func)((char *)s + e->m_delta, key);
                        }
                        mdl = obj->m_9C;
                        if (mdl) {
                            int z;

                            func_8004F828((int)o, (int)o->m_43C[j]);
                            if (j != 0 && (u32)(lv[j - 1][i] - 2) >= 2) {
                                prev = 0;
                            }
                            z = b->m_325 == 0;
                            if (b->m_43 == j) {
                                if ((u32)(o->m_430[j] - 8) < 2) {
                                    goto next;
                                }
                                if (b->m_320) {
                                    CockpitDraw(b->m_31C, b, mdl);
                                    BikeDraw(o, i, b, mdl, prev, 3, 0);
                                    goto next;
                                }
                            }
                            if (lv[j][i] != 4) {
                                BikeDraw(o, i, b, mdl, prev, lv[j][i], z);
                            }
                        next:
                            prev = mdl;
                            o->m_394 += b->m_35E;
                        }
                    }
                }
            }
        }
    }
}

// The text's mode and colours. The font is read into a local between the colour's
// stores, through an unsized alias: GCC then loads it after the second store, as the original.
void func_80052EB0(CModuleMr3 *o) {
    int t;
    DisplayVtEntry *e = &gDisplay->m_vt[14];
    Screen *g = ((Screen * (*)(void *, int)) e->m_func)((char *)gDisplay + e->m_delta, 10);

    if (gFontMode != 8 || gFontGrey != 0) {
        gFontMode = 8;
        gFontGrey = 0;
        FontSetColour();
    }
    if (gGameMode == 4 || gGameMode == 0 || o->m_race->m_00 == 4) {
        func_80053048(o);
    }
    if (o->m_304) {
        int f;

        D_800C885C = 4;
        D_800C8860 = 0xFFFFFF;
        f = D_800CC084_a[0];
        D_800C885D = 0x80;
        func_80077BE4(f, 0x20, g->m_right, g->m_top);
    }
    t = -(o->m_00 & 1);
    if (t && (u32)(o->m_race->m_1DF4 + 5499) < 7000 && D_800CB374) {
        func_80085C28(&D_800CB368);
    }
    if ((D_800D49F0 >> 4) & 1) {
        func_80084720(o, gDisplay);
    }
}

void func_80053048(CModuleMr3 *o) {
    Race *r = o->m_race;

    if (r->m_1E08 == 3) {
        int f = -1;

        if (r->m_1DF0 < 2000) {
            f = 2;
        } else if (r->m_1DF0 < 5000) {
            f = 4;
        } else if (r->m_1DF0 < 10000) {
            f = 8;
        }
        if (o->m_04 & f) {
            int x, y, w;

            if (gFontMode != 8 || gFontGrey != 0x80) {
                gFontMode = 8;
                gFontGrey = 0x80;
                FontSetColour();
                r = o->m_race;
            }
            y = 0x10;
            x = gScreen->m_top;
            if (gGameMode == 4) {
                x += 0x1C;
            }
            if ((r->m_00 & 0xA8) && !D_800D49A4) {
                x = gScreen->m_cy;
                y = 0x110;
            }
            gFontFlags = y;
            w = gScreen->m_cx;
            {
                // The font read through a pointer: as the plain global GCC loads it before
                // gRacePanel, the original after (the permuter's find).
                int *font = &D_800CBD64;

                FontDraw((Font *)*font, gRacePanel->m_lapTime, w, x, 0);
            }
        }
    }
}

Spr32 *func_80053198(CModuleMr3 *o, int i) {
    Race *r = o->m_race;
    int k = o->m_470[i];
    Bike32 *b = 0;

    if (k >= 0) {
        b = &((Bike32 *)r->m_entries)[k];
    }
    if (r->m_00 & 0xA8) {
        int v;

        if (b->m_00b[1] == 3) {
            v = 8;
        } else if (b->m_00b[1] == 4) {
            v = 6;
        } else {
            v = r->m_1E08;
        }
        return (Spr32 *)func_8008280C(D_800CBD50, r->m_00, v, i);
    }
    return (Spr32 *)func_8008280C(D_800CBD50, r->m_00, r->m_1E08, i);
}

void func_80053250(CModuleMr3 *o, int i) {
    DisplayVtEntry *e;
    Race *r;
    int n, m;
    Bike32 *b;
    Spr32 *sp;
    int k;

    if (gFontMode != 8 || gFontGrey != 0) {
        gFontMode = 8;
        gFontGrey = 0;
        FontSetColour();
    }
    e = &gDisplay->m_vt[14];
    ((int (*)(void *, int))e->m_func)((char *)gDisplay + e->m_delta, o->m_C4[i]);
    for (k = 2; k >= 0; k--) {
        if (o->m_3B8[k].m_5A == o->m_C4[i] && o->m_3B8[k].m_0C.vz > 0 && o->m_3B8[k].m_0C.pad > 0) {
            func_800865B4(&o->m_3B8[k]);
        }
    }
    r = o->m_race;
    n = o->m_470[i];
    b = 0;
    if (n >= 0) {
        b = &((Bike32 *)r->m_entries)[n];
    }
    if (!func_800846AC(r, b, n, gScreen, i, o->m_04)) {
        return;
    }
    sp = func_80053198(o, i);
    if (sp) {
        int t, t0, t1;
        int f;

        sp->m_0C = sp->m_08;
        t = gTimerNow.m_t;
        t0 = o->m_race->m_1E14[i];
        t1 = o->m_race->m_1E1C[i];
        if (t0 != -1 && t1 == -1 && t - t0 > 500 &&
            RacePanelSetTopSpeed(gRacePanel, (RaceEntry *)(void *)b)) {
            Part32 *q = func_800841BC(sp, 11, 1);

            if (q) {
                q->m_1C.a = 2;
                q->m_1C.b = 500;
                q->m_1C.c = 0;
            }
            o->m_race->m_1E1C[i] = t;
            o->m_490 = 1;
        }
        RacePanelUpdateRow(gRacePanel, i, o);
        f = sp->m_0C;
        if (!*(s8 *)gRacePanel->m_best) {
            f &= ~1;
            f &= ~2;
        } else {
            f |= 3;
        }
        if (o->m_race->m_10->m_state != 7 || !gRacePanel->m_topSpeed[i].m_first) {
            f &= ~0x200;
            f &= ~0x400;
            f &= ~0x800;
        } else {
            f |= 0xE00;
        }
        sp->m_0C = f;
        func_800842E8(sp, 0, 16, !o->m_490);
        if ((gFontPrimColour & 0xFFFFFF) != gFontColour) {
            gFontColour = gFontPrimColour & 0xFFFFFF;
            FontSetColour();
        }
        func_800536F4(o, i, sp);
    }
    if (D_800C89FC) {
        func_80083618(D_800C89FC, i);
    }
    if (gGameMode == 0 && (o->m_race->m_1E08 == 3 || o->m_race->m_1E08 == 4)) {
        RacePanelSetLapTime(gRacePanel, o->m_race);
        func_800537FC(o, i, b);
    } else if (gGameMode == 2 && o->m_race->m_1E08 == 3) {
        func_80053738(o, i);
    }
    if (o->m_race->m_00 == 8 && (m = D_800D49A4) == 1) {
        Part32 *q = func_800841BC(sp, 8, 0);

        if (q) {
            if (i == m) {
                q->m_14.b = 0;
                q->m_18.a = 0;
            } else {
                q->m_14.b = 0x20;
                q->m_18.a = 0x20;
            }
            q->m_0C.b = 1;
        }
    }
    func_800846FC();
}

/* The file's .sbss (0x800CB368-0x800CB3A0; docs/data_map.md, ".bss"): the start lights'
 * state (chunk_58's Set58, 0x34 bytes), which chunk_33 reads too; D_800CB374, its m_0C, is a
 * second name. */
extern "C" {
int D_800CB368_def[0xD] asm("D_800CB368");
}
__asm__(".globl D_800CB374");
SECOND_NAME("D_800CB374", "D_800CB368 + 0xC");
