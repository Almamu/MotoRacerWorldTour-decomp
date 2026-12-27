#include "common.h"
#include "match.h"
#include "psyq.h"
#include "langimg/frame.h"
#include "langimg/display.h"
#include "langimg/camera.h"
#include "langimg/strutil.h"
#include "langimg/keyseq.h"
#include "langimg/gamestate.h"
#include "langimg/scene.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"
#include "langimg/font.h"
#include "langimg/ui.h"
#include "langimg/memcard.h"

/* The menus' pages (the old chunk_69; docs/matching/issue-70-langimg-chunk69.md) and their
 * bindings (the old chunk_70's head, below): one file (docs/source_files.md). */

struct Vec69 {
    int x;
    int y;
    int z;
};

struct Scr69 {
    u8 m_00[4];
    Motor *m_04;
    MotorSetup m_08; // the player's setup, as the page opened
    u8 m_13;
    union {
        short m_14;
        int m_14w; // the track, read as a word by StandShowStats
    };
    int m_18;
    u8 m_1C[0x14];
    CobjetText *m_30;
    u8 m_34[0x1C];
    CobjetText *m_50;
    u8 m_54[8];
    WidgetStepper *m_5C[8]; // the setup's steppers
    u8 m_7C[0x14];
    CobjetText *m_90;
    CobjetText *m_94;
    Widget *m_98; // its state set (WidgetWord)
    void *m_9C;   // the graph's corners' objects
    void *m_A0;
    Cobjet *m_A4;
    u8 m_A8[0x10];
    int m_B8[0x21]; // the speeds sampled
    int m_13C;
    int m_140;
    u8 m_144[0x1EB4];
    MotorStats m_1FF8[6]; // per track and units
    u8 m_2160[0x18];
    int m_2178;             // the graph's top value
    int m_217C;             // its bottom value
    CobjetText *m_2180[11]; // the measures' lines
    int m_21AC[2];          // the units' names, kph and mph
    int m_21B4;
    u8 m_21B8[4];
    int m_21BC;
    Widget *m_21C0;
    Widget *m_21C4;
    Cobjet *m_21C8;
    Cobjet *m_21CC;
    short m_21D0;
    u8 m_21D2[2];
    int m_21D4;
    int m_21D8;
    int m_21DC;
    int m_21E0;
};

struct Rec69 {
    int m_00;
    u8 m_04[8];
    int m_0C;
    short *m_10;
    u8 m_14[0x30];
    int m_44;
    int m_48;
};

struct Trk69 {
    u8 m_00[0x18];
    int m_18;
};

struct Lvl69 {
    u8 m_00[4];
    Trk69 *m_04;
};

struct Tab69 {
    int m_00[3];
};

// chunk_58's buffer
struct Buf69 {
    void *m_00;
    int m_04;
    int m_08;
};

extern Tab69 D_800C933C[];
extern Lvl69 *D_800C6710;
extern short *D_800D5F34;
extern int D_800D5F34_ asm("D_800D5F34"); // also read here as a number
extern int D_800D5F50;
extern Tab69 D_800C9330;
extern int gGameTrack;
extern char D_800C9348[];
extern char D_800C9354[];
extern int D_800C94C8;
extern int D_800CC1F0[];
extern int gSpeedUnits; // the units: 0 kph, 1 mph
extern int D_800C8C0C;

// The camera, its view matrix at 0x60 (cobjet.h's Camera)
extern char D_800C92C8[];

// Links packet p in at ordering table entry ot (ui.h's ADD_PRIM)
#define ADD_PRIM69(ot, p) \
    do { \
        unsigned long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    } while (0)
#define XY69(x, y) (((x) & 0xFFFF) | ((y) << 16))
// ADD_PRIM69 as a plain block: the do's loop weighs the asm's temporaries double
// (2 references), so in MenuBdVitesseDraw's frame they were picked before the 1 (group D68)
#define ADD_PRIM69_BLOCK(ot, p) \
    { \
        unsigned long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    }

extern "C" {
Buf69 *func_80086E68(Buf69 *b);
void func_80086E7C(Buf69 *b, int f);
void func_80086F14(Buf69 *b, void *p, int n);
void func_80087468(Buf69 *b, int a, int c, int d, int e, int f);
void BdVitesseUpdate(Scr69 *s, Scene *o);
void func_8004ADB0(void);
void func_8004AFBC(void);
int SfxPlay(int id, int a); // returns a handle (chunk_71)
void StandShowPits(ScenePage *v, int a);
void func_800A6788(int a, int b);
void MenuStandClose(Scene *o, int f);
void MenuBdVitesseDraw(Scene *o);
void StandShowStats(Scene *o);
char *func_80086A38(int b, int i);
void MenuStandOpen(Scene *o);
int sprintf(char *buf, const char *fmt, ...);
void MenuStandHandle(Scene *o);
void MenuSrChampPreOpen(Scene *o);
void MenuSrSinglePreOpen(Scene *o);
void MenuLectureClose(Scene *o);
void func_800A67E8(int a);
void MenuBdVitesseClose(Scene *o, int f);
void MenuBdVitesseHandle(Scene *o);
void MenuActionPignon(Scene *o, int a, WidgetStepper *r);
void MenuBdVitesseOpen(Scene *o);
void MenuActionPitsYes(Scene *o, int s);
void MenuActionPitsNo(Scene *o, int s);
// A script's item: its code at 8
struct Key69 {
    u8 m_00[8];
    u16 m_08;
};
struct Who69 {
    u8 m_00[0xBC];
    int m_BC;
};
extern int gGameCheats;
void MenuStartCheatKey(Key69 *it, Who69 *w, ScenePlayer *c);
void MenuActionClear(Scene *o, int s);
void MenuFirstPageOpen(Scene *o);
void MenuFirstPageDisp(Scene *o);
void MenuFirstPageClose(Scene *o);
void MenuLectureOpen(Scene *o);
void MenuActionClearChamp(Scene *o, int s);
}

// Matches with k++ at the body's end rather than in the for, the table read
// as base + offset (*((u8 *)p + o2 + 0x20)), buf through a pointer set at the
// body's top (bp: its address then lives long enough for loop to move it out,
// and buf[k] becomes a giv of its own, the original's $s7), and k again as the
// last loop's counter (the original's $s4 there). The row is a function-scope
// variable (used in three blocks it is global alloc's, so local alloc can't
// tie its load to o2: the original's $t0), the after-loop sections index a and
// b by a k * 4 of their own (base first in the addu, as the original), and the
// third column's array is a pointer set in the body (an invariant loop moves
// after the first test). b is a block local of the loop's body, declared after
// the first sprintf, and of each section after it: GCSE's PRE then computes
// s + 0x3C at the end of the first test's block, after the count's load (its
// expression numbered after the format's), so b's spill store follows the
// load and takes the test's delay slot. Items 6 and 7 are copied through i
// (i = 6; ...; i++;) and k is stepped after the last section too: those
// dead sets (flow deletes them) are still there when GCSE runs, and its
// expression table has 125 buckets rather than 123, which numbers PRE's
// registers so s + 0x3C's and s + 0x5C's spill slots come out in the
// original's order.
// The page's name, read twice (here and in MenuBdVitesseDraw), stored once
char D_800C92CC[] = "BdVitesse";

void BdVitesseUpdate(Scr69 *s, Scene *o) {
    ScenePage *v = o->m_page;

    if (s->m_18 && !stricmp(v->m_name, D_800C92CC)) {
        int i, k, best, found, row;
        int buf[6];
        CobjetText **a;

        k = 0;
        for (i = 0; i < s->m_04->m_config.m_gearCount; i++) {
            s->m_04->m_config.m_setups[1].m_gearbox[i] = *(u8 *)s->m_5C[i]->m_var;
        }
        i = 6; // m_gearbox[6] and [7] run on to the final drive and the wheel
        s->m_04->m_config.m_setups[1].m_gearbox[i] = *(u8 *)s->m_5C[i]->m_var;
        i++;
        s->m_04->m_config.m_setups[1].m_gearbox[i] = *(u8 *)s->m_5C[i]->m_var;
        i++;
        MotorApplySetup(&s->m_04->m_config, s->m_04->m_setup, s->m_04);
        MotorGearTopSpeeds(s->m_04, buf);
        a = (CobjetText **)s->m_1C;
        for (i = 0; i < s->m_04->m_config.m_gearCount; i++) {
            int *bp = buf;
            CobjetText **c = (CobjetText **)s->m_7C;
            int o2;

            row = *s->m_5C[k]->m_var;
            o2 = row * 2 + i * 12;

            sprintf(a[k]->m_letters, D_800C92C8, *((u8 *)s->m_04->m_config.m_parts + o2 + 0x20));
            CobjetText **b = (CobjetText **)(s->m_1C + 0x20);
            sprintf(b[k]->m_letters, D_800C92C8, *((u8 *)s->m_04->m_config.m_parts + o2 + 0x21));
            sprintf(c[k]->m_letters, D_800C92C8, SpeedInUnits(bp[k]));
            k++;
        }
        if (s->m_04->m_config.m_gearCount == 5) {
            k++;
        }
        {
            int o2, k4 = k * 4;
            CobjetText **b = (CobjetText **)(s->m_1C + 0x20);

            row = *s->m_5C[k]->m_var;
            o2 = row * 2;
            sprintf((*(CobjetText **)((u8 *)a + k4))->m_letters, D_800C92C8,
                    *((u8 *)s->m_04->m_config.m_parts + o2 + 0x68));
            sprintf((*(CobjetText **)((u8 *)b + k4))->m_letters, D_800C92C8,
                    *((u8 *)s->m_04->m_config.m_parts + o2 + 0x69));
        }
        k++;
        {
            int o2, k4 = k * 4;
            CobjetText **b = (CobjetText **)(s->m_1C + 0x20);

            row = *s->m_5C[k]->m_var;
            o2 = row * 2;
            sprintf((*(CobjetText **)((u8 *)a + k4))->m_letters, D_800C92C8,
                    *((u8 *)s->m_04->m_config.m_parts + o2 + 0x70));
            sprintf((*(CobjetText **)((u8 *)b + k4))->m_letters, D_800C92C8,
                    *((u8 *)s->m_04->m_config.m_parts + o2 + 0x71));
        }
        k++;
        MotorSimAccel(s->m_04, s->m_B8, 16, 2000);
        best = 0;
        found = 0;
        s->m_2178 = 0;
        s->m_217C = 0x7FFFFFFF;
        for (k = 1999; k >= 0; k--) {
            int v = s->m_B8[k];

            if (best < v) {
                if (!found) {
                    best = v;
                }
            } else if (v * 36 / 40960 < best * 36 / 40960) {
                found = 1;
            }
        }
        switch (s->m_14w) {
        case 0:
            s->m_2178 = 0x6F1C7;
            break;
        case 1:
            s->m_2178 = 0x29AAA;
            break;
        case 2:
            s->m_2178 = 0x378E3;
            break;
        }
        s->m_217C = 0;
        sprintf(s->m_94->m_letters, D_800C92C8, SpeedInUnits(best));
        s->m_18 = 0;
    }
}

// The table at 0x194 indexed through a hand-scaled byte offset (as chunk_37 and chunk_48), which gives the original's base + offset order
void MenuBdVitesseOpen(Scene *o) {
    Scr69 *s = (Scr69 *)o->m_page->m_data;
    Motor *d = s->m_04;
    int k = 0;
    int i;

    if (d->m_config.m_gearCount == 5) {
        s->m_30->m_letters[0] = 0;
        s->m_50->m_letters[0] = 0;
        s->m_90->m_letters[0] = 0;
        ((WidgetWord *)s->m_98)->m_state = 0;
        s->m_A4->m_flags &= ~2;
    } else {
        ((WidgetWord *)s->m_98)->m_state = 1;
        s->m_A4->m_flags |= 2;
    }
    for (i = 0; i < 6; i++) {
        s->m_5C[k]->m_max = *(int *)((u8 *)d->m_config.m_parts + (i << 2)) - 1;
        *s->m_5C[k]->m_var = (u8)d->m_config.m_setups[1].m_gearbox[i];
        MenuActionPignon(o, 3, s->m_5C[k]);
        k++;
    }
    s->m_5C[k]->m_max = ((int *)d->m_config.m_parts)[6] - 1;
    *s->m_5C[k]->m_var = (u8)d->m_config.m_setups[1].m_finalDrive;
    MenuActionPignon(o, 3, s->m_5C[k]);
    k++;
    s->m_5C[k]->m_max = ((int *)d->m_config.m_parts)[7] - 1;
    *s->m_5C[k]->m_var = (u8)d->m_config.m_setups[1].m_wheel;
    MenuActionPignon(o, 3, s->m_5C[k]);
    s->m_08 = d->m_config.m_setups[1];
    s->m_18 = 1;
}

/* The name copied to the screen's drawing, unless f. */
void MenuBdVitesseClose(Scene *o, int f) {
    ScenePage *v;
    Scr69 *sc;
    Motor *d;

    if (o->m_state == 1 || o->m_state == 4) {
        v = o->m_prev;
    } else {
        v = o->m_page;
    }
    sc = (Scr69 *)v->m_data;
    d = sc->m_04;
    if (!f) {
        d->m_config.m_setups[1] = sc->m_08;
    }
}

void MenuBdVitesseHandle(Scene *o) {
    if (o->m_page->m_data) {
        BdVitesseUpdate((Scr69 *)o->m_page->m_data, o);
    }
}

static inline void VecCopyL69(Vec69 *d, Vec69 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

void MenuActionPignon(Scene *o, int a, WidgetStepper *r) {
    int f = (*r->m_var << 12) / (r->m_max - r->m_min);
    Cobjet *t = r->m_object;
    Scr69 *sc = (Scr69 *)o->m_page->m_data;
    Vec69 v;

    VecCopyL69(&v, (Vec69 *)t->m_matp->t);
    v.x = f * 3234 / 4096 - 1617;
    t->m_matp->t[0] = v.x;
    t->m_matp->t[1] = v.y;
    t->m_matp->t[2] = v.z;
    sc->m_18 = 1;
}

// The speed graph: the frame, both rows of ticks and the curve with its draw modes in the
// original's order. Every packet is a block-local of its own (the frame's, the ticks', the
// curve's line and draw mode, group D73) and the switch's 1 a variable set among the frame's
// stores (group D66).
void MenuBdVitesseDraw(Scene *o) {
    ScenePage *v = o->m_page;
    Scr69 *g = (Scr69 *)v->m_data;
    short c[4]; // the two corners' screen positions
    int x0, y0, x1, y1, lx, ly, w, h, n, x, y, d;
    int one; // the switch's case 1 (below)

    if (stricmp(v->m_name, D_800C92CC)) {
        return;
    }
    CobjetScreenPosition(&gCamera->m_view, (Cobjet *)g->m_9C, (long *)&c[0]);
    CobjetScreenPosition(&gCamera->m_view, (Cobjet *)g->m_A0, (long *)&c[2]);
    x0 = c[0];
    y0 = c[1];
    x1 = c[2];
    y1 = c[3];
    w = x1 - x0;
    h = y0 - y1;
    lx = x0;
    ly = y0;
    if (!w) {
        return;
    }
    if (!h) {
        return;
    }
    u32 *pf = (u32 *)gPacketNext; // the frame's packet, a block-local (group D73)
    pf[0] = 0x05000000;
    // The last word stored second: the 0x55555555 is then built first, in $a1, and the
    // packet takes $a2, as the original (group D82)
    pf[5] = 0x55555555;
    pf[1] = 0x4800FF00;
    pf[2] = XY69(x0, y1);
    one = 1;
    pf[3] = XY69(x0, y0);
    pf[4] = XY69(x1, y0);
    ADD_PRIM69_BLOCK(gOt + 1, gPacketNext);
    KEEP_LIVE(one);
    gPacketNext += 0x18;
    switch (g->m_14w) {
    case 0:
        n = 4;
        break;
    case 1:
        n = 3;
        break;
    case 2:
        n = 2;
        break;
    }
    for (x = y1; x < y0; x += h / n) {
        u32 *q = (u32 *)gPacketNext; // each row's tick in a block-local: the original's $a0

        q[0] = 0x03000000;
        q[1] = 0x4000FF00;
        q[2] = XY69(x0 - 2, x);
        q[3] = XY69(x0 + 2, x);
        // The link as a plain block: the do's NOTE_INSN_LOOP_END made the divide after it a
        // scheduling barrier, so the step's copy went before it (group D82)
        ADD_PRIM69_BLOCK(gOt + 1, gPacketNext);
        gPacketNext += 0x10;
    }
    for (x = x0; x < x1; x += w / 5) {
        u32 *q = (u32 *)gPacketNext; // each row's tick in a block-local: the original's $a0

        q[0] = 0x03000000;
        q[1] = 0x4000FF00;
        q[2] = XY69(x, y0 - 2);
        q[3] = XY69(x, y0 + 2);
        ADD_PRIM69(gOt + 1, gPacketNext);
        gPacketNext += 0x10;
    }
    {
        int k = 0x7D0000 / w;
        int s = (g->m_2178 - g->m_217C) / h;

        for (x = x0; x < x1; x += 16) {
            d = (g->m_B8[(x - x0) * k / 4096] - g->m_217C) / s;
            y = y0 - d;
            u32 *q1 = (u32 *)gPacketNext; // the line's packet: the original's $a1
            q1[0] = 0x03000000;
            q1[1] = 0x4200FFFF;
            q1[2] = XY69(lx, ly);
            q1[3] = XY69(x, y);
            ADD_PRIM69(gOt + 1, gPacketNext);
            // The draw mode's packet: its first word stored before the step and the second
            // after it, through the stepped pointer (the original's $v1, no copy for the
            // + 4). A workaround: the step in a do { } while (0) (written plainly 41
            // aligned, with the do 24, group D73).
            u32 *q2 = (u32 *)gPacketNext;
            q2[4] = 0x01000000;
            do {
                q2 += 4;
            } while (0);
            q2[1] = 0xE1000220;
            {
                unsigned long *ot = gOt + 1;

                gPacketNext = (u8 *)q2;
                ADD_PRIM69(ot, gPacketNext);
            }
            // A workaround: the last step is a load of gPacketNext that reload_cse makes a
            // copy of $v1 (addu $v0, $v1, $zero). OPAQUE(q2) makes cse2 forget that
            // gPacketNext holds q2, so the load survives it; the asm is then dead and flow
            // deletes it before reload. lx = x first: sched1 then puts the load after it
            // and the load's pseudo takes $v0 (group D82).
            OPAQUE(q2);
            lx = x;
            gPacketNext += 8;
            ly = y;
        }
    }
}

// A speed's line in StandShowStats, written twice and stored once
char D_800C92D8[] = "0 - %d %s";

// A time in hundredths as seconds and hundredths, or none (its two formats
// stored once, though it's inlined four times)
static inline void Time69(Scr69 *s, int k, int v) {
    if (v) {
        sprintf(s->m_2180[k]->m_letters, "%d.%02ds", v / 100, v % 100);
    } else {
        sprintf(s->m_2180[k]->m_letters, "-.-");
    }
}

/* The run's measures, sampled from its speeds, in tenths, then shown. */
void StandShowStats(Scene *o) {
    Scr69 *s = (Scr69 *)o->m_page->m_data;
    Motor *d = s->m_04;
    MotorStats *r;
    int n;
    char *a;

    MotorApplySetup(&d->m_config, d->m_setup, d);
    MotorSimAccel(d, s->m_B8, 16, 2000);
    r = &s->m_1FF8[s->m_14w + gSpeedUnits * 3];
    r->m_speed1Time = 0;
    r->m_speed2Time = 0;
    r->m_dist1Time = 0;
    r->m_dist2Time = 0;
    r->m_topSpeedTime = 0;
    r->m_rangeTime = 0;
    MotorRunStats(d, s->m_B8, 16, 2000, r);
    r->m_speed1Time /= 10;
    r->m_speed2Time /= 10;
    r->m_dist1Time /= 10;
    r->m_dist2Time /= 10;
    r->m_topSpeedTime /= 10;
    r->m_rangeTime /= 10;
    sprintf(s->m_2180[8]->m_letters, D_800C92D8, r->m_speed1,
            func_80086A38(D_800C8C0C, s->m_21AC[!gSpeedUnits]));
    Time69(s, 0, r->m_speed1Time);
    sprintf(s->m_2180[9]->m_letters, D_800C92D8, r->m_speed2,
            func_80086A38(D_800C8C0C, s->m_21AC[!gSpeedUnits]));
    Time69(s, 1, r->m_speed2Time);
    Time69(s, 2, r->m_dist1Time);
    Time69(s, 3, r->m_dist2Time);
    sprintf(s->m_2180[10]->m_letters, "%d - %d %s", r->m_rangeLo, r->m_rangeHi,
            func_80086A38(D_800C8C0C, s->m_21AC[!gSpeedUnits]));
    Time69(s, 4, r->m_rangeTime);
    sprintf(s->m_2180[5]->m_letters, "%d %02s", SpeedInUnits(r->m_topSpeed),
            func_80086A38(D_800C8C0C, s->m_21AC[!gSpeedUnits]));
    if (r->m_topSpeedTime) {
        a = func_80086A38(D_800C8C0C, s->m_21B4);
        sprintf(s->m_2180[6]->m_letters, "%s %d.%02ds", a, r->m_topSpeedTime / 100,
                r->m_topSpeedTime % 100);
    } else {
        sprintf(s->m_2180[6]->m_letters, "%s -.-", func_80086A38(D_800C8C0C, s->m_21B4));
    }
    n = SpeedInUnits(r->m_dist1Speed);
    sprintf(s->m_2180[7]->m_letters, "%s %d %s", func_80086A38(D_800C8C0C, s->m_21BC), n,
            func_80086A38(D_800C8C0C, s->m_21AC[!gSpeedUnits]));
}

/* The view's four items shown (flag 2) or hidden, and its layout's two
 * values set to match. */
void StandShowPits(ScenePage *v, int on) {
    Scr69 *s = (Scr69 *)v->m_data;

    if (on) {
        s->m_21C0->m_object->m_flags |= 2;
        s->m_21C4->m_object->m_flags |= 2;
        s->m_21C8->m_flags |= 2;
        s->m_21CC->m_flags |= 2;
        v->m_groups[1].m_lists->m_count = 0;
        v->m_groups[0].m_lists->m_count = 2;
        PageGroupShow(v, 0, 3, 0, 1, -1, 0);
    } else {
        s->m_21C0->m_object->m_flags &= ~2;
        s->m_21C4->m_object->m_flags &= ~2;
        s->m_21C8->m_flags &= ~2;
        s->m_21CC->m_flags &= ~2;
        v->m_groups[1].m_lists->m_count = s->m_21D0;
        v->m_groups[0].m_lists->m_count = 0;
    }
}

void MenuStandHandle(Scene *o) {
    ScenePage *v = o->m_page;
    Scr69 *sc = (Scr69 *)v->m_data;

    if (stricmp(v->m_name, "Stand")) {
        return;
    }
    if (sc->m_21E0) {
        if (sc->m_21D8) {
            Scr69 *s2 = (Scr69 *)v->m_data;
            Rec69 *q = (Rec69 *)(o->m_varBuf + 8);

            s2->m_04->m_config.m_setups[1] = s2->m_04->m_config.m_setups[0];
            q->m_44 = (u8)s2->m_04->m_config.m_setups[1].m_tyres;
            q->m_48 = (u8)s2->m_04->m_config.m_setups[1].m_suspension;
            StandShowStats(o);
            StandShowPits(v, 0);
            s2->m_21E0 = 0;
        } else if (sc->m_21DC) {
            StandShowPits(v, 0);
            sc->m_21E0 = 0;
        }
        SceneSetButtonImage(o);
    } else if (sc->m_21D4) {
        StandShowPits(v, 1);
        sc->m_21E0 = 1;
        SceneSetButtonImage(o);
    }
    sc->m_21D4 = 0;
    sc->m_21D8 = 0;
    sc->m_21DC = 0;
}

/* The view's record picked by the mode, the track's laps and the
 * player, its name the saved one; then the view's items hidden. */
void MenuStandOpen(Scene *o) {
    ScenePage *v = o->m_page;
    Rec69 *q = (Rec69 *)(o->m_varBuf + 8);
    Scr69 *s = (Scr69 *)v->m_data;
    Tab69 t = D_800C9330;

    if (!s->m_04) {
        Motor *d = *(Motor **)s->m_00;
        int k = t.m_00[D_800C6710->m_04[gGameTrack].m_18 - 1];

        *(int *)&s->m_14 = k;
        d += D_800D5F50 + D_800D5F34_ * 8 + k * 16;
        s->m_04 = d;
        d->m_config.m_setups[1] = *GameStateCurrentSetup((GameState *)&gGameStateSmall);
        q->m_44 = (u8)s->m_04->m_config.m_setups[1].m_tyres;
        q->m_48 = (u8)s->m_04->m_config.m_setups[1].m_suspension;
        func_800A6788(3, 1);
        d->m_setup = 1;
        *(int *)&s->m_21D0 = v->m_groups[1].m_lists->m_count;
    }
    s->m_21D4 = 0;
    s->m_21D8 = 0;
    s->m_21DC = 0;
    s->m_21E0 = 0;
    StandShowPits(v, 0);
    StandShowStats(o);
}

void MenuStandClose(Scene *o, int f) {
    ScenePage *v;
    Scr69 *sc;
    Rec69 *q;

    if (o->m_state == 1 || o->m_state == 4) {
        v = o->m_prev;
    } else {
        v = o->m_page;
    }
    q = (Rec69 *)(o->m_varBuf + 8);
    sc = (Scr69 *)v->m_data;
    StandShowPits(v, 0);
    if (!f) {
        MotorSetup *d;

        sc->m_04->m_config.m_setups[1].m_tyres = q->m_44;
        sc->m_04->m_config.m_setups[1].m_suspension = q->m_48;
        d = GameStateCurrentSetup((GameState *)&gGameStateSmall);
        *d = sc->m_04->m_config.m_setups[1];
        sc->m_04 = 0;
        func_800A6788(11, 1);
    }
}

void MenuActionPitsYes(Scene *o, int s) {
    Scr69 *sc = (Scr69 *)o->m_page->m_data;

    if (s == 2) {
        sc->m_21D8 = 1;
    }
}

void MenuActionPitsNo(Scene *o, int s) {
    Scr69 *sc = (Scr69 *)o->m_page->m_data;

    if (s == 2) {
        sc->m_21DC = 1;
    }
}

void MenuActionClear(Scene *o, int s) {
    Scr69 *sc = (Scr69 *)o->m_page->m_data;

    if (s == 2) {
        sc->m_21D4 = 1;
    }
}

/* The record set up for the current track (gGameTrack): its number in the
 * screen and the record, its value from the table by the track's laps, an
 * entry's line printed into the screen's text. */
// The record's address is kept in one saved register, as the original's: h
// is cleared after the first call (a dead store, deleted later), so CSE
// forgets that q is h + 8. Otherwise it rewrites q->m_00's address as
// h->m_08, and h is kept in a saved register of its own.
void MenuSrChampPreOpen(Scene *o) {
    u8 *h = o->m_varBuf;
    Rec69 *q = (Rec69 *)(h + 8);
    ScenePage *v = o->m_page;
    Scr69 *sc = (Scr69 *)v->m_data;
    GameSettings *p = (GameSettings *)o->m_shared;

    SceneSaveState(o);
    h = 0;
    if (p->m_150 != 5) {
        func_8004ADB0();
    }
    func_8004AFBC();
    if (sc) {
        Tab69 t = D_800C933C[0];
        Championship *l;
        ChampProgress *ps;
        ChampStage *e;

        q->m_00 = sc->m_140 = gGameTrack;
        sc->m_13C = -1;
        q->m_0C = t.m_00[D_800C6710->m_04[gGameTrack].m_18 - 1];
        l = ChampionshipCurrent();
        ps = ChampProgressCurrent();
        e = l->m_stages + ps->m_stage;
        sprintf(PageObjectText(v, D_800C9348)->m_letters, D_800C9354, ps->m_race + 1, e->m_races);
        q->m_10 = D_800D5F34 + q->m_0C;
    }
}

// The record's address in one saved register through h cleared after the
// first call, as MenuSrChampPreOpen; the pad read before the screen.
void MenuSrSinglePreOpen(Scene *o) {
    u8 *h = o->m_varBuf;
    Rec69 *q = (Rec69 *)(h + 8);
    GameSettings *p = (GameSettings *)o->m_shared;
    Scr69 *sc = (Scr69 *)o->m_page->m_data;

    SceneSaveState(o);
    h = 0;
    if (p->m_150 != 5) {
        func_8004ADB0();
    }
    func_8004AFBC();
    if (sc) {
        Tab69 t = D_800C933C[0];

        q->m_00 = sc->m_140 = gGameTrack;
        sc->m_13C = -1;
        q->m_0C = t.m_00[D_800C6710->m_04[gGameTrack].m_18 - 1];
        q->m_00 = sc->m_140 = gGameTrack;
        q->m_10 = D_800D5F34 + q->m_0C;
    }
}

void MenuFirstPageOpen(Scene *o) {
    o->m_timeLimit = 20000;
    o->m_time = 0;
    o->m_flags &= ~0x40;
}

void MenuFirstPageDisp(Scene *o) {
    if (!o->m_state) {
        int a = D_800CC1F0[0];
        char *p = new char[0x7000];
        Buf69 b;

        func_80086E68(&b);
        func_80086F14(&b, p, 0x7000);
        func_80087468(&b, a, 1, 0, gDrawBuffer << 8, 0);
        if (p) {
            delete[] p;
        }
        func_80086E7C(&b, 2);
    }
    SceneClearHistory(o);
}

void MenuFirstPageClose(Scene *o) {
    SceneSaveState(o);
    o->m_timeLimit = -1;
    o->m_time = 0;
    func_800A67E8(1);
}

void MenuLectureOpen(Scene *o) {
    CardTask *sc = (CardTask *)o->m_page->m_data;

    CardStartupBegin(sc);
    CardTaskInit(sc, (char *)&D_800C94C8, 0, gGameStatePtr, 0x15AC);
}

void MenuLectureClose(Scene *o) {
    ScenePage *v;
    CardTask *sc;
    GameSettings *p;

    if (o->m_state == 1 || o->m_state == 4) {
        v = o->m_prev;
    } else {
        v = o->m_page;
    }
    sc = (CardTask *)v->m_data;
    p = (GameSettings *)o->m_shared;
    if (sc->m_done) {
        Display *g;

        memcpy(gGameStatePtr, CardTaskData(sc), 0x15AC);
        SceneSetState(o, (int *)&CardTaskData(sc)->m_settings, 0x154, -1, 1, 1);
        g = gDisplay;
        g->m_x = CardTaskData(sc)->m_settings.m_screenX;
        g->m_y = CardTaskData(sc)->m_settings.m_screenY;
        DisplayApplySettings(g);
        SoundSettingsApply(&p->m_sound);
    }
    CardStartupEnd(sc);
    p->m_114[8] = 0;
    p->m_114[6] = 0;
    func_800A6788(11, 1);
    SceneClearHistory(o);
    o->m_flags |= 0x40;
    SfxPlay(12, 0x7F);
}

void MenuActionClearChamp(Scene *o, int s) {
    GameSettings *p = (GameSettings *)o->m_shared;
    u32 i;

    if (s == 2) {
        p->m_thirdChamp = 0;
        for (i = 0; i < 3; i++) {
            p->m_champ[i].m_stage = 0;
            p->m_champ[i].m_race = 0;
            p->m_champ[i].m_place[0] = 0;
            p->m_champ[i].m_place[1] = -1;
            p->m_champ[i].m_place[2] = -1;
        }
    }
}

/* A script's cheat: its code looked up in gCheatSeqs's list, then the
 * matching effect (or a debug flag toggled), and a flash. */
void MenuStartCheatKey(Key69 *it, Who69 *w, ScenePlayer *c) {
    Scene *o = c->m_scene;
    ScenePage *v;
    GameSettings *p;
    int k;

    if (o->m_state == 1 || o->m_state == 4) {
        v = o->m_prev;
    } else {
        v = o->m_page;
    }
    p = (GameSettings *)o->m_shared;
    k = KeySeqFeed(it->m_08, (KeySeq *)&gCheatSeqs, gCheatSeqCount, -1);
    if (k != -1) {
        switch (k) {
        case 5: {
            int i;

            for (i = 0; i < 18; i++) {
                p->m_tracks[i] = 1; // the tracks, then the first 7 flags
            }
            break;
        }
        case 6:
            p->m_flags[7] = 1;
            p->m_flags[8] = 1;
            break;
        case 8: {
            u32 i;

            for (i = 0; i < 3; i++) {
                p->m_champ[i].m_stage = 0;
                p->m_champ[i].m_race = 0;
                p->m_champ[i].m_place[0] = 0;
                p->m_champ[i].m_place[1] = 0;
                p->m_champ[i].m_place[2] = 0;
            }
        }
        case 7:
            p->m_thirdChamp = 1;
            break;
        case 9:
            o->m_flags |= 4;
            w->m_BC = 1;
            break;
        default:
            gGameCheats ^= 1 << k;
            break;
        }
    }
    if (v->m_layerSet && k != -1) {
        int lo = 0xDFDFDF;
        int hi = 0xFFFFFF;
        SceneLayer *f = &o->m_layer;

        o->m_layer.m_from[1] = hi;
        o->m_layer.m_from[2] = hi;
        o->m_layer.m_from[0] = lo;
        o->m_layer.m_from[3] = lo;
        f->m_54 = 500;
        f->m_58 = 0;
        SfxPlay(6, 127);
    }
}

/* The rest of the file's .data (0x800C9330): its tables and strings, chunk_70's
 * two bindings' pointers (read with $gp there), the cheats' sequences and the
 * card file's name. chunk_70's words among this file's: 69/70 interleave, one
 * file? */
Tab69 D_800C9330 = {{2, 1, 0}};
Tab69 D_800C933C[1] = {{{1, 1, 0}}};
char D_800C9348[] = "f_track (1)";
char D_800C9354[] = "%d/%d";
SceneBindings *gMenuBindings = 0;
SceneBindings *gOptionBindings = 0;
// The cheats' sequences (keyseq.h): each a value and its keys
KeySeq gCheatSeqs_def[11] __asm__("gCheatSeqs") = {
    {0, 0, 0, 0, {0x40, 0x10, 0x10, 0x20, 0x1000, 0x8000, 0x200, 0}},
    {0, 0, 0, 1, {0x80, 0x20, 0x80, 0x20, 0x8000, 0x2000, 0, 0}},
    {0, 0, 0, 2, {0x20, 0x80, 0x40, 0x10, 0x2000, 0x10, 0x40, 0}},
    {0, 0, 0, 3, {0x80, 0x10, 0x20, 0x40, 0x1000, 0x20, 0x20, 0}},
    {0, 0, 0, 4, {0x2000, 0x8000, 0x2000, 0x10, 0x10, 0x10, 0, 0}},
    {0, 0, 0, 5, {0x8000, 0x1000, 0x2000, 0x2000, 0x10, 0x10, 0x80, 0}},
    {0, 0, 0, 6, {0x8000, 0x1000, 0x8000, 0x2000, 0x20, 0x10, 0x20, 0}},
    {0, 0, 0, 7, {0x8000, 0x1000, 0x2000, 0x1000, 0x80, 0x400, 0x200, 0}},
    {0, 0, 0, 8, {0x8000, 0x8000, 0x1000, 0x1000, 0x2000, 0x40, 0x40, 0}},
    {0, 0, 0, 9, {0x8000, 0x8000, 0x8000, 0x2000, 0x2000, 0x2000, 0x10, 0}},
    {0, 0, 0, 10, {0x10, 0x10, 0x80, 0x40, 0x40, 0x20, 0x2000, 0}},
};
int gCheatSeqCount = 11;
char D_800C94C8_def[] __asm__("D_800C94C8") = "MRWT";

/* The old chunk_70's head: the start page, the menus' bindings and the settings' table, made by
 * MenuDataStaticInit, the static initializer that ends the file
 * (docs/matching/issue-71-langimg-chunk70.md) */

extern "C" {

// The menu's own variables, at the scene's m_varBuf + 8 (the MOTOS page's view)
// And in its copy (m_varSaved + 8)
// The MOTOS page's data (its ScenePage::m_data)

void MenuStartCheatKey();
int func_800AE9CC(void);
extern int D_800D5F0C;
// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss"; gMenuData
// aligned to 8)
extern int gMenuDataRefs;
extern SceneNamed gMenuData[15];
int gMenuDataRefs;
SceneNamed gMenuData[15];
extern int D_800C9C08, D_800C9C0C, D_800C9CEC, D_800C9BF8, D_800C9C18, D_800C8DCC, D_800C92C4;

void MenuStartHandle(Scene *m);
void MenuStartDraw(void);
void MenuStartStart(Scene *m);
void MenuScOpen(void);
void MenuTimeAttackOpen(Scene *m);
void MenuTimeAttackClose(Scene *m);
void MenuDataStaticInit(void);
void MenuLoadOpen(Scene *m);
void MenuLoadClose(Scene *m);
void MenuLoadHandle(Scene *m);
void MenuLoadDraw(Scene *m);
void MenuLectureHandle(Scene *m);
void MenuMotosDraw(void);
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
