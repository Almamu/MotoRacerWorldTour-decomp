#include "common.h"
#include "langimg/font.h"
#include "gte.h"
#include "mulshift.h"
#include "match.h"
#include "langimg/motor.h"
#include "langimg/display.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/bike.h"
#include "langimg/hud.h"
#include "langimg/rumble.h"

/* (docs/matching/issue-45-langimg-chunk44.md) */

extern "C" {
void __builtin_delete(void *p);
void __builtin_vec_delete(void *p);

// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_44(int a, short *v);
void func_800B031C(int a, int b);
void *__builtin_vec_new(unsigned int n);
void *memset(void *p, int c, unsigned int n);

extern u8 D_800C885C, D_800C885D;
extern int D_800C8860;
extern int D_800CC030[];
int func_80077BE4(int a, int b, int c, int d);

void func_80079AE4(void *m, int scale);
struct Shk44 {
    u8 m_00[0xC2];
    s8 m_C2; // a strong shake
    s8 m_C3; // a long one
};
// A player's racer as the pad's vibration reads it
struct Ply44 {
    u8 m_00[0x30];
    CobjetMotoHumain *m_30;
    u8 m_34[0x155];
    s8 m_189; // racing
    u8 m_18A[0x6];
    Shk44 m_190;
};
int MotoOffRoad(CobjetMotoHumain *b);
// ui.h's ADD_PRIM_E: links packet p in at ordering table entry ot (lwl/swl on the links' 3
// bytes), as a statement expression (HudFeedDraw's link registers need it)
#define ADD_PRIM44_E(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })
}

extern "C" {
// A short vector (SVECTOR)
struct SVec44 {
    short x, y, z, pad;
};
// What a bike's owner turns (its m_330)
struct Turn44 {
    u8 m_00[0x94];
    SVec44 m_94;
};
// A bike's owner: its kind in bits 1-5 of the first word
struct BOwn44 {
    int m_00;
    u8 m_04[0x32C];
    Turn44 *m_330;
};
struct BLnk44;
// The bike as the lean pass reads it
struct Bk44 {
    u8 m_00[0x54];
    BOwn44 *m_54;
    u8 m_58[0x7C];
    int m_D4; // the lean, with its rate at 0xD8
    int m_D8;
    u8 m_DC[0x71];
    s8 m_14D; // set: skipped
    u8 m_14E[0xA];
    s8 m_158; // on the ground
    u8 m_159[0x5B];
    BLnk44 *m_1B4;
    u8 m_1B8[0xC0];
    int m_278; // its speed
    u8 m_27C[0x24];
    int m_2A0;
    u8 m_2A4[0x44];
    int m_2E8;
    u8 m_2EC[8];
    int m_2F4;
    u8 m_2F8[0x60];
    int m_358;
    u8 m_35C[0x94];
    int m_3F0; // its state
    int m_3F4, m_3F8;
    u8 m_3FC[0x24];
    int m_420;
    u8 m_424[0x10];
    int m_434;
    u8 m_438[0x1C];
    int m_454;
};
// The next bike in the ring
struct BLnk44 {
    u8 m_00[0x30];
    Bk44 *m_30;
};
int func_80063428(Bk44 *b);
void func_80063434(Bk44 *b, int v);
int func_8006343C(Bk44 *b);
void func_80063448(Bk44 *b, int v);
void func_800692EC(Bk44 *b);
}

// The getter's call through Get44 sets its argument before the sum and the halving, as the
// original; called directly, the move comes out last before the jal.
static inline int Get44(Bk44 *b, int v, int *w) {
    *w = func_8006343C(b);
    return v;
}

/* The lean pass over the ring of bikes from b: each one's lean rate from its speed, and its three
 * lean targets eased in a quarter of the way (set at once when m_358 is). */
void func_800692EC(Bk44 *b) {
    BOwn44 *first = b->m_54;

    do {
        if (!b->m_14D) {
            int r = (b->m_278 << 12) / 1638;
            int s5, s4, s3;

            b->m_D8 = r;
            b->m_D4 += r * b->m_454 / 4096;
            if (b->m_158) {
                int d = b->m_2E8 - b->m_2F4;
                int st;

                s5 = -(d * 600) >> 12;
                if (s5 < -50) {
                    s5 = -50;
                } else if (s5 > 40) {
                    s5 = 40;
                }
                s4 = (d << 12) >> 12;
                if (s4 < -227) {
                    s4 = -227;
                } else if (s4 > 341) {
                    s4 = 341;
                }
                s3 = (d * 2000) >> 12;
                if (s3 < -1000) {
                    s3 = -1000;
                } else if (s3 > 800) {
                    s3 = 800;
                }
                st = b->m_3F0;
                if (st != 3 && st != 7 && st != 8) {
                    // A workaround: the turn pinned to the original's $a0, its product built in
                    // a pseudo (pinned, it is built in $a0 throughout).
                    register int a asm("$4");
                    int p;
                    int v;
                    int w;
                    SVec44 t;
                    SVec44 *pt;

                    if (st == 2) {
                        p = b->m_2A0 * 80;
                    } else {
                        p = b->m_2A0 * 40;
                    }
                    a = p;
                    if (b->m_434 - b->m_278 < 0) {
                        a = -a;
                    }
                    {
                        // A workaround: the quarter of a copy behind OPAQUE, rounded by hand. a / 4
                        // of the pinned turn drops the original's copy into $v0, and a2 / 4 puts
                        // the copy in $v1.
                        int a2 = a;

                        OPAQUE(a2);
                        v = a2 >= 0 ? a2 >> 2 : (a2 + 3) >> 2;
                    }
                    {
                        // A workaround: the negation pinned to $a0 and the clamp to $v1, copied
                        // into v in the next test's delay slot (as pseudos both prefer $v1/$a1).
                        register int n asm("$4") = -v;
                        register int c asm("$3") = n < -0x1000 ? -0x1000 : n > 0x1000 ? 0x1000 : n;
                        v = c;
                    }
                    if (st == 2) {
                        int f = 0x1000 - b->m_278 / 30;

                        if (f < 0) {
                            f = 0;
                        }
                        v = v * f / 4096;
                    }
                    v = Get44(b, (func_80063428(b) + v * 0xB33 / 4096) / 2, &w);
                    func_80063448(b, (v + w) / 2);
                    func_80063434(b, v);
                    {
                        // A workaround: the clamp and the quotient pinned to $v1, the shift left a
                        // pseudo. Local alloc gives the quotient a register free one insn either side
                        // of its life, which the pinned clamp's last use and the next load's $v1 aren't.
                        register int c asm("$3") = w < -0xB33 ? -0xB33 : w > 0xB33 ? 0xB33 : w;
                        pt = &t;
                        t.x = 0;
                        pt->y = 0;
                        {
                            int q = c << 12;
                            register int z asm("$3") = q / 25736;
                            pt->z = z;
                        }
                    }
                    do {
                        b->m_54->m_330->m_94 = t;
                    } while (0);
                }
            } else {
                s5 = 40;
                s4 = -227;
                s3 = -1000;
            }
            if (b->m_358) {
                b->m_3F4 = s5;
                b->m_3F8 = s4;
                b->m_420 = s3;
            } else {
                b->m_3F4 = (b->m_3F4 * 3 + s5) / 4;
                b->m_3F8 = (b->m_3F8 * 3 + s4) / 4;
                b->m_420 = (b->m_420 * 3 + s3) / 4;
            }
        }
        b = b->m_1B4->m_30;
    } while (((b->m_54->m_00 << 26) >> 27) == 2 && first != b->m_54);
}

void MatRotationSV_44(int a, short *v) {
    MatRotation(a, v[0], v[1], v[2]);
}

/* The motor set up from choice i of the parts: each gear's ratio (the gearbox's, final
 * drive's and wheel's factors multiplied, in 4096ths), the gear count, and its values scaled
 * by the engine's. */
void MotorApplySetup(MotorConfig *s, int i, Motor *m) {
    int j = 0;
    MotorSetup *c = &s->m_setups[i];

    if (s->m_gearCount > 0) {
        int *r = m->m_ratio;

        do {
            MotorParts *t = s->m_parts;

            *r++ = MathShlDiv(t->m_gearbox[j][c->m_gearbox[j]][0] *
                                  t->m_finalDrive[c->m_finalDrive][0] * t->m_wheel[c->m_wheel][0],
                              12,
                              t->m_gearbox[j][c->m_gearbox[j]][1] *
                                  t->m_finalDrive[c->m_finalDrive][1] * t->m_wheel[c->m_wheel][1]);
            j++;
        } while (j < s->m_gearCount);
    }
    {
        int v = m->m_horsepower * 736;
        int k;

        m->m_gears = s->m_gearCount;
        m->m_peakPower = v;
        {
            int sc = s->m_parts->m_atPeak[c->m_engine].a;

            m->m_peakPower = MULSHIFT(m->m_peakPower, sc, 12);
        }
        {
            int sc = s->m_parts->m_atPeak[c->m_engine].b;

            m->m_peakRpm = MULSHIFT(m->m_redline, sc, 12);
        }
        m->m_powerRedline = v;
        {
            int sc = s->m_parts->m_atRedline[c->m_engine].a;

            m->m_powerRedline = MULSHIFT(m->m_powerRedline, sc, 12);
        }
        m->m_power0 = v;
        {
            int sc = s->m_parts->m_atIdle[c->m_engine].a;

            m->m_power0 = MULSHIFT(m->m_power0, sc, 12);
        }
        {
            int sc = s->m_parts->m_atIdle[c->m_engine].b;

            k = MULSHIFT(m->m_redline, sc, 12);
        }
        m->m_idle = k;
        m->m_idle = (m->m_idle << 12) / m->m_redline;
    }
    MotorInit(m);
}

// rumble.h's gRumbleOn and gRumbleStep read as arrays: their addresses built apart, as the
// original's (as words, the functions' registers change)
extern "C" int gRumbleOnArr[] asm("gRumbleOn");
extern "C" int gRumbleStepArr[] asm("gRumbleStep");

Rumble *RumbleInit(Rumble *p) {
    int i;

    gRumbleStepArr[0] = 0;
    for (i = 0; i < 2; i++) {
        gRumbleEnabled[i] = 1;
    }
    gRumbleOnArr[0] = 0;
    RumbleReset(p);
    return p;
}

void RumbleReset(Rumble *p) {
    int i;

    for (i = 0; i < 2; i++) {
        gRumblePattern[i] = 0;
        p->m_since[i] = 0x4B;
        p->m_fade[i] = 6;
    }
}

void RumbleStop(Rumble *p) {
    int i;

    gRumbleOnArr[0] = 0;
    for (i = 0; i < 2; i++) {
        gRumbleEnabled[i] = 0;
        func_800B031C(i, 0);
    }
}

/* Each frame (a callback): each channel that's on gets its pattern's step from gRumblePatterns, or 0
 * while they're off; the step counts to 8. */
void RumbleVSync(void) {
    int i;
    int on = gRumbleOnArr[0];

    for (i = 0; i < 2; i++) {
        if (on) {
            if (gRumbleEnabled[i]) {
                func_800B031C(i, gRumblePatterns[gRumblePattern[i]][gRumbleStepArr[0]] |
                                     (gRumbleStrength[i] << 8));
            }
        } else if (gRumbleEnabled[i]) {
            func_800B031C(i, 0);
        }
    }
    gRumbleStepArr[0] = (gRumbleStepArr[0] + 1) & 7;
}

// The racer as the vibration reads it (a cast at each use: a local copy takes other registers)
#define PLY44(e) ((Ply44 *)(e))

/* Player i's pad vibration picked each frame, while it's on: its pattern (gRumblePattern) and
 * strength (gRumbleStrength) from the bike's speed, a jump, a landing and a crash; st holds two
 * counters per player (st->m_since[i] up to 75, st->m_fade[i]). */
void RumbleUpdate(Rumble *st, int i, RaceEntry *e) {
    int lvl = 0xFF;
    int any;
    CobjetMotoHumain *b;

    if (!gRumbleEnabled[i]) {
        return;
    }
    any = 0;
    if (!PLY44(e)->m_189) {
        st->m_since[i] = 75;
        gRumblePattern[i] = 0;
        gRumbleStrength[i] = 0;
    }
    if (PLY44(e)->m_189 && st->m_since[i] == 75) {
        any = 1;
        lvl = 0x6F;
        gRumblePattern[i] = 5;
        st->m_since[i] = 0;
    }
    b = PLY44(e)->m_30;
    if (MotoOffRoad(b)) {
        if (b->m_10C > 0x5000) {
            gRumblePattern[i] = b->m_10C / 81920 + 1;
            gRumblePattern[i] = gRumblePattern[i] < 0   ? 0
                                : gRumblePattern[i] > 6 ? 6
                                                        : gRumblePattern[i];
            any = 1;
        } else {
            gRumblePattern[i] = 0;
            any = 0;
        }
    }
    if (b->m_5B && st->m_since[i] == 75) {
        gRumblePattern[i] = 3;
        any = 1;
        st->m_fade[i] = 2;
        gRumbleStrength[i] = lvl;
    }
    if (st->m_fade[i] < 5 && st->m_since[i] == 75) {
        gRumblePattern[i] = 5;
        gRumbleStrength[i] = lvl - st->m_fade[i] * 2;
        st->m_fade[i]++;
        any = 1;
    }
    if (st->m_since[i] < 75) {
        Shk44 *q = &PLY44(e)->m_190;

        if (q->m_C3) {
            gRumblePattern[i] = 6;
            st->m_fade[i] = 3;
        } else if (st->m_fade[i] <= 0) {
            gRumblePattern[i] = 0;
        }
        if (q->m_C2) {
            gRumbleStrength[i] = 0x40;
        } else {
            gRumbleStrength[i] = 0x10;
        }
        st->m_since[i]++;
        any = 1;
        if (--gRumblePattern[i] <= 0) {
            gRumblePattern[i] = 0;
        }
        if (st->m_since[i] == 75) {
            st->m_fade[i] = 0;
        }
    }
    if (!any) {
        gRumblePattern[i] = 0;
    }
}

HudItem *HudItemInit(HudItem *o) {
    o->m_vt = gHudItemVtable;
    HudItemReset(o);
    return o;
}

void HudItemReset(HudItem *o) {
    o->m_kind = 1;
    o->m_colour = 0xFFFF;
    o->m_align = 0;
    o->m_40 = 8;
    o->m_42 = 0;
    o->m_mask = -1;
    o->m_moveStart = 0;
    o->m_moveEnd = 0;
}

/* The item's place on the screen: its own in pixels, or a fraction of the screen's inner size,
 * from its inner corner. */
void HudItemPlace(HudItem *o, Screen *x) {
    int a = o->m_x;
    int b = o->m_y;
    int sa = x->m_innerW;
    int sb = x->m_innerH;
    int ob = x->m_top;
    int oa = x->m_left;

    if ((u32)(a + 0x1FF) >= 0x3FF) {
        a = ((a >> 12) * sa) >> 12;
    }
    {
        int c; // the second in a variable of its own (scaled in place, b's copy is missing)

        if ((u32)(b + 0x1FF) >= 0x3FF) {
            c = ((b >> 12) * sb) >> 12;
        } else {
            c = b;
        }

        a += oa;
        c += ob;
        o->m_sx = a;
        o->m_sy = c;
    }
}

/* A move from the position to (x, y) set up over d frames from frame t: both ends shifted left
 * as far as the larger distance's leading zeros allow (GTE_LZC). One variable for both
 * distances (a global pseudo: x's distance and the 30 then share $v0) and a count of each
 * branch's own (local to its block, $v1). */
void HudItemMoveTo(HudItem *o, int x, int y, int t, short d) {
    int sx = 0;
    int sy = 0;
    int ox = o->m_x;
    int oy = o->m_y;
    int dd;
    int s;

    o->m_moveStart = gTimerRunTime + t;
    o->m_moveEnd = o->m_moveStart + d;
    if (x != ox) {
        int lz;

        dd = x - ox;
        GTE_LZC(lz, dd);
        sx = 30 - lz;
    }
    dd = y - oy;
    if (y != oy) {
        int lz;

        GTE_LZC(lz, dd);
        sy = 30 - lz;
    }
    s = sy;
    if (s < sx) {
        s = sx;
    }
    o->m_fromX = ox << s;
    o->m_fromY = oy << s;
    o->m_toX = x << s;
    o->m_toY = y << s;
    o->m_moveShift = s;
}

void HudItemAdded(void) {
}

/* The move set up by HudItemMoveTo at frame now: the position between its ends, or the end
 * once it's past (the move then over). */
void HudItemUpdate(HudItem *o, int now) {
    int last = o->m_moveEnd;
    int first = o->m_moveStart;
    int s = o->m_moveShift;
    int x0 = o->m_fromX;
    int x1 = o->m_toX;
    int y0 = o->m_fromY;
    int y1 = o->m_toY;
    int f;

    if (first < last && now >= first) {
        if (last < now) {
            o->m_x = x1 >> s;
            o->m_y = y1 >> s;
            o->m_moveStart = 0;
            o->m_moveEnd = 0;
            return;
        }
        f = ((now - first) << 16) / (last - first);
        o->m_x = (x0 >> s) + MULSHIFT(x1 - x0, f, s + 16);
        o->m_y = (y0 >> s) + MULSHIFT(y1 - y0, f, s + 16);
    }
}

// A virtual function: its argument passed on to the vtable's entry 7 untouched
int HudItemDraw(HudItem *o, int a) {
    if (o->m_mask & gModuleAdding->m_04) {
        o->m_colour &= 0xFFFFFF;
        ((void (*)(void *, int))o->m_vt[7].m_func)((char *)o + o->m_vt[7].m_delta, a);
        return 1;
    }
    return 0;
}

void HudItemRelease(HudItem *o) {
    HUD_VCALLV(o, 1);
}

HudText *HudTextInit(HudText *o) {
    HudItemInit(o);
    o->m_vt = gHudTextVtable;
    HudTextReset(o);
    return o;
}

void HudTextReset(HudText *o) {
    HudItemReset(o);
    o->m_kind = 1;
    o->m_font = 0x12;
    o->m_text = 0;
    o->m_slot = -1;
}

/* A text drawn: its colour and its mode set when they changed, then its text with the
 * font picked by the value at 0x4A; 0 without a font. */
int HudTextDrawAt(HudText *o, int a, short *h) {
    int r = 0;
    int font = D_800CC030[o->m_font];

    if (font) {
        r = 1;
        if (HudItemDraw(o, a)) {
            gFontFlags = o->m_align;
            if (o->m_colour != gFontColour) {
                gFontColour = o->m_colour;
                FontSetColour();
            }
            if (gFontMode != (u16)o->m_40 || gFontGrey != (u16)o->m_42) {
                gFontMode = o->m_40;
                gFontGrey = o->m_42;
                FontSetColour();
            }
            FontDraw((Font *)font, (char *)o->m_text, o->m_sx, o->m_sy, h);
        }
    }
    return r;
}

void HudTextDraw(HudItem *o, int a) {
    HUD_VCALL2(o, 8, a, 0);
}

void HudTextRelease(HudText *o) {
    HudTextPoolRemove((HudTextPool *)&gHudTextsSmall, o->m_slot);
    o->m_text = 0;
    o->m_slot = -1;
}

HudTextPool *HudTextPoolInit(HudTextPool *t) {
    t->m_items = 0;
    t->m_buf = 0;
    t->m_end = 0;
    HudTextPoolFree(t);
    return t;
}

void HudTextPoolDelete(HudTextPool *t, int flags) {
    HudTextPoolFree(t);
    if (flags & 1) {
        __builtin_delete(t);
    }
}

void HudTextPoolFree(HudTextPool *t) {
    t->m_count = 0;
    t->m_size = 0;
    if (t->m_items) {
        __builtin_vec_delete(t->m_items);
        t->m_items = 0;
    }
    if (t->m_buf) {
        __builtin_vec_delete(t->m_buf);
        t->m_buf = 0;
    }
    t->m_end = 0;
}

void HudTextPoolAlloc(HudTextPool *t, int n, short m) {
    HudText *a;
    HudText *q;
    int i;
    short k = n;

    t->m_count = n;
    t->m_size = m;
    a = (HudText *)__builtin_vec_new(k * sizeof(HudText));
    q = a;
    i = k - 1;
    if (i >= 0) {
        do {
            HudTextInit(q);
            q++;
        } while (--i != -1);
    }
    t->m_items = a;
    t->m_end = t->m_buf = (char *)__builtin_vec_new(t->m_size);
}

/* A text kept for the first text whose virtual function 6 returns 0: copied into the buffer's
 * free space when it fits; the text's index, or -1. */
int HudTextPoolAdd(HudTextPool *o, char *t, int len) {
    int r = -1;

    if (t && o->m_buf) {
        r = HudTextFirstUnused(o->m_items, o->m_count);
        if (len == -1) {
            len = strlen(t);
        }
        if (r != -1 && len < (int)(o->m_buf + o->m_size - o->m_end)) {
            ((HudText *)((r * 5 << 4) + (u8 *)o->m_items))->m_text = (int)o->m_end;
            strcpy(o->m_end, t);
            o->m_end += len + 1;
        }
    }
    return r;
}

/* A text's string taken out of the buffer: the strings after it moved down over it and their
 * texts' pointers moved with them. */
void HudTextPoolRemove(HudTextPool *o, int k) {
    if (k >= 0 && k < o->m_count) {
        HudText *s = &o->m_items[k];
        int n = 0;

        if (s->m_text) {
            int i;
            HudText *e;
            char *d, *f;

            n = strlen((char *)s->m_text) + 1;
            for (i = 0, e = o->m_items; i < o->m_count; i++, e++) {
                if (i != k && (u32)s->m_text < (u32)e->m_text) {
                    e->m_text -= n;
                }
            }
            for (d = (char *)s->m_text, f = d + n; d < o->m_end; d++, f++) {
                *d = *f;
            }
        }
        s->m_text = 0;
        s->m_slot = -1;
        o->m_end -= n;
    }
}

HudSprite *HudSpriteInit(HudSprite *o) {
    HudItemInit(o);
    o->m_vt = gHudSpriteVtable;
    HudSpriteReset(o);
    return o;
}

void HudSpriteReset(HudSprite *o) {
    HudItemReset(o);
    o->m_kind = 2;
    o->m_image = -1;
}

int HudSpriteDraw(HudSprite *o, int a) {
    int r = 0;

    if (HudItemDraw(o, a)) {
        D_800C885C = o->m_40;
        D_800C885D = o->m_42;
        D_800C8860 = o->m_colour;
        r = func_80077BE4(D_800CC030[o->m_image], o->m_align, o->m_sx, o->m_sy);
        if (!r) {
            HUD_VCALLV(o, 5);
        }
    }
    return r;
}

HudList *HudListInit(HudList *p) {
    p->m_items = 0;
    p->m_count = 0;
    p->m_free = -1;
    return p;
}

void HudListAlloc(HudList *c, int n) {
    if (n > 0) {
        if (n > 16) {
            n = 16;
        }
        c->m_items = (HudItem **)__builtin_vec_new(n * 4);
        c->m_count = n;
        memset(c->m_items, 0, n * 4);
        HudListClear(c);
        c->m_free = HudListFirstFree(c);
    }
}

/* s put in the first free place, with its kind and id; its index, or -1. */
int HudListAdd(HudList *c, int a, HudItem *s, short b) {
    int r = -1;

    if (c->m_free != -1 && s) {
        r = c->m_free;
        c->m_items[r] = s;
        s->m_added = gTimerRunTime;
        s->m_screen = a;
        s->m_id = b;
        HUD_VCALLV(s, 4);
        c->m_free = HudListFirstFree(c);
    }
    return r;
}

/* A text shown: its string kept in gHudTexts' buffer, the text added to the list,
 * given its position and colour; 0 when either is full. */
HudText *HudListAddText(HudList *c, int a, char *t, int x, int y, int col, short h) {
    HudText *s = 0;
    int r = -1;

    if (t) {
        int k = HudTextPoolAdd((HudTextPool *)&gHudTextsSmall, t, -1);

        if (k != -1) {
            s = (HudText *)((k * 5 << 4) + (u8 *)gHudTextItems);
            r = HudListAdd(c, a, s, h);
            if (r != -1) {
                s->m_x = x;
                s->m_y = y;
                s->m_colour = col;
                s->m_life = -1;
                s->m_slot = k;
            } else {
                HudTextPoolRemove((HudTextPool *)&gHudTextsSmall, k);
            }
        }
    }
    if (r == -1) {
        s = 0;
    }
    return s;
}

/* The item at i released and its place freed. */
void HudListRemove(HudList *c, int i) {
    if (i >= 0 && i < c->m_count) {
        HudItem *s = c->m_items[i];

        if (s) {
            HUD_VCALLV(s, 5);
        }
        c->m_items[i] = 0;
        c->m_free = i;
    }
}

/* The items with this id removed. */
void HudListRemoveId(HudList *c, int id) {
    int i = c->m_count - 1;
    HudItem **p = &c->m_items[i];

    if (i > 0) {
        do {
            if (*p && (*p)->m_id == id) {
                HudListRemove(c, i);
            }
            p--;
        } while (--i >= 0);
    }
}

/* An item with this id in the list. */
int HudListHasId(HudList *c, int id) {
    int i = c->m_count - 1;
    HudItem **p = &c->m_items[i];

    if (i > 0) {
        do {
            if (*p && (*p)->m_id == id) {
                return 1;
            }
            p--;
        } while (--i >= 0);
    }
    return 0;
}

/* Every item, from the last; none when there's only one (i > 0 is tested
 * before a loop that runs down to 0). */
void HudListClear(HudList *c) {
    int i = c->m_count - 1;

    if (i > 0) {
        do {
            HudListRemove(c, i);
        } while (--i >= 0);
    }
}

/* The first free place in the list, or -1. */
int HudListFirstFree(HudList *c) {
    int r = -1;

    if (c->m_items) {
        int n = c->m_count;
        int i = 0;
        HudItem **p = c->m_items;

        if (n > 0) {
            if (!*p++) {
                r = 0;
                goto done;
            }
            do {
                if (--n == 0) {
                    goto done;
                }
                i++;
            } while (*p++);
            r = i;
        }
    }
done:
    return r;
}

/* Each item from the last: removed when forced, or when its time is up (-1 always, 0
 * never), else its virtual function 2 called with the time. */
void HudListUpdate(HudList *c, int force) {
    if (c->m_items) {
        int now = gTimerRunTime;
        int i = c->m_count - 1;
        HudItem **p = &c->m_items[i];

        do {
            HudItem *o = *p;

            if (o) {
                int t = o->m_life;

                if (force || (t != 0 && (t == -1 || o->m_added + t < now))) {
                    HudListRemove(c, i);
                } else {
                    ((void (*)(void *, int))o->m_vt[2].m_func)((char *)o + o->m_vt[2].m_delta, now);
                }
            }
            p--;
        } while (--i >= 0);
    }
}

/* The list's items of a screen drawn: the GTE's matrix set once, each drawn (its virtual
 * function 3) with that player's view, or gScreen for the camera's own. */
void HudListDraw(HudList *c, int id) {
    int cam = gDisplay->m_screens.m_cur;
    int set = 0;

    if (c->m_items) {
        HudItem **p = c->m_items;
        int n = c->m_count - 1;

        do {
            HudItem *o = *p;

            if (o && o->m_vt[6].m_func((char *)o + o->m_vt[6].m_delta) && (s8)o->m_screen == id) {
                void *v;

                if (!set) {
                    func_80079AE4(0, 0x80000);
                    set = 1;
                }
                if (cam != id) {
                    DisplayVtEntry *e = &gDisplay->m_vt[14];

                    v = ((void *(*)(void *, int))e->m_func)((char *)gDisplay + e->m_delta, id);
                } else {
                    v = gScreen;
                }
                ((int (*)(void *, void *))o->m_vt[3].m_func)((char *)o + o->m_vt[3].m_delta, v);
            }
            p++;
        } while (--n);
    }
}

HudFeedSlot *HudFeedSlotInit(HudFeedSlot *p) {
    p->m_item = 0;
    p->m_state = 0;
    p->m_number = -1;
    p->m_prev = 0;
    p->m_next = 0;
    p->m_life = 0;
    return p;
}

void HudFeedSlotDraw(HudFeedSlot *r, int a) {
    HUD_VCALL2(r->m_item, 8, a, (int)&r->m_0C);
}

HudFeed *HudFeedInit(HudFeed *p) {
    p->m_screen = -1;
    p->m_serial = 0;
    p->m_slots = 0;
    p->m_count = 0;
    p->m_first = 0;
    p->m_last = 0;
    p->m_view = 0;
    p->m_nextX = 0;
    return p;
}

void HudFeedDelete(HudFeed *p, int flags) {
    HudFeedFree(p);
    if (flags & 1) {
        __builtin_delete(p);
    }
}

void HudFeedFree(HudFeed *p) {
    if (p->m_slots) {
        __builtin_vec_delete(p->m_slots);
        p->m_slots = 0;
    }
}

void HudFeedAlloc(HudFeed *p, int n) {
    HudFeedSlot *a;
    HudFeedSlot *q;
    int i;

    if (n > 16) {
        n = 16;
    }
    p->m_count = n;
    a = (HudFeedSlot *)__builtin_vec_new(n * sizeof(HudFeedSlot));
    q = a;
    i = n - 1;
    if (i >= 0) {
        do {
            HudFeedSlotInit(q);
            q++;
        } while (--i != -1);
    }
    p->m_slots = a;
}

void HudFeedSetScreen(HudFeed *p, int a) {
    p->m_screen = a;
    p->m_view = 0;
}

/* A feed drawn: its player's screen looked up once, each of its texts drawn on it (one shown
 * only when its mask is on), then a dark box over the view's area
 * (gouraud, semi-transparent) and its mode. */
void HudFeedDraw(HudFeed *g) {
    HudFeedSlot *e = g->m_first;

    if (e) {
        DisplayVtEntry *v = &gDisplay->m_vt[14];
        int h = ((int (*)(void *, int))v->m_func)((char *)gDisplay + v->m_delta, g->m_screen);
        RECT r;
        u32 *p;
        u32 grey;
        u32 *q;

        if (!g->m_view) {
            g->m_view = (Screen *)h;
        }
        do {
            int k = e->m_state;

            if (k) {
                if (k != 2 || (e->m_item->m_mask & gModuleAdding->m_04)) {
                    HudFeedSlotDraw(e, h);
                }
            }
            e = e->m_next;
        } while (e);
        ScreenGetRect((Screen *)h, &r);
        r.h += r.y;
        r.w = g->m_last->m_0C + g->m_last->m_10;
        p = (u32 *)gPacketNext;
        grey = 0x808080; // in a variable: loaded before the code word
        p[0] = 0x08000000;
        p[1] = 0x3A808080;
        p[3] = 0;
        p[5] = grey;
        p[7] = 0;
        p[2] = (u16)r.x | (r.y << 16);
        p[4] = (u16)r.w | (r.y << 16);
        p[6] = (u16)r.x | (r.h << 16);
        p[8] = (u16)r.w | (r.h << 16);
        ADD_PRIM44_E(gOt + 1, gPacketNext);
        // The mode packet through a pointer of its own, copied from the reloaded global
        q = (u32 *)gPacketNext;
        q[9] = 0x01000000;
        q += 9;
        q[1] = 0xE1000240;
        gPacketNext = (u8 *)q;
        ADD_PRIM44_E(gOt + 1, q);
        // In a do { } while (0): the pointer then takes $v0 (19 off without)
        do {
            q += 2;
        } while (0);
        gPacketNext = (u8 *)q;
    }
}

void HudFeedSlotIn(HudFeed *x, HudFeedSlot *r, int a) {
    HUD_VCALL1(r->m_item, 2, a);
    if (r->m_item->m_moveEnd == r->m_item->m_moveStart) {
        r->m_item->m_added = a;
        r->m_item->m_life = r->m_life;
        r->m_state = 2;
    }
}
