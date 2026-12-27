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
