#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "mulshift.h"

/* chunk_12's func_8002993C, built with -fno-gcse
 * (docs/matching/issue-13-langimg-chunk12.md). */

extern "C" {
void func_800297B4(Bike *b, Bike *o, int again);
void func_8002993C(Bike *b);
void func_8002A260(void);
int func_8002E684(Bike *b, Motion *m);
int abs(int x);
void func_8002A268(Bike *b, Vector3 *v);
void func_8002A3F0(Bike *b);
void func_8002A7A0(Bike *b, int steer, int f);
void func_8002AF8C(Bike *b);
void func_8002B40C(Bike *b, int front);
extern int D_800D5F40;
extern int D_800D5F30;
Vector3 *func_80099D74(Vector3 *v, int shift); // v << shift
Vector3 *func_80099D48(Vector3 *v, int shift); // v >> shift
Vector3 *func_800995C4(Vector3 *v, int len);
Vector3 *func_800997A4(Vector3 *d, Vector3 *s); // d = -s
void func_800990E8(Vector3 *v, int sh);
void func_80026648(Bike *b, Motion *m);
void func_8002A394(Bike *b);
void func_8002AF3C(Bike *b);
void func_8002ABE8(Bike *b);
Vector3 *func_800994F0(Vector3 *v, int a, int shift); // v * a >> shift
void func_80031078(Bike *b);
void func_80031138(Bike *b);
void func_80031500(Bike *b);
void func_80098F94(Vector3 *v, int shift); // normalized
// func_800998D0 (a - b) as this file's original saw it: returning nothing.
// The definition (chunk_68) returns d; declared so, func_8002A3F0's last
// copy gets its registers swapped.
void func_800998D0_void(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("func_800998D0");
int func_80099C20(Vector3 *a, Vector3 *b, int shift); // a dot product
int func_8009923C(Vector3 *v);
void func_80022D20(Vector3 *out,
                   Vector3 *in); // returns out (chunk_08), declared void as this file saw it
void func_80023140(Vector3 *v, int len, int shift);
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopyF(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

#ifdef NON_MATCHING
/* The bike's drag on the ground: the rolling resistance and the slip's
 * (0x308), and the grip's (0x300) by the motor's kind, from the ends at
 * 0x104/0x10C of the motor (the grip ramp at 0x29A for kind 2); a wheelie
 * held too long on kind 1 or 2 makes the owner fall (-4). Built with
 * -fno-gcse: with GCSE the motor's flags are kept in a register across the
 * second test, where the original loads them again. 0x14A read into a
 * variable before the two pointers are set (the original's load order).
 * Left (32 off, registers only): the two pointers' saved registers
 * swapped, and the motor pointer in kind 1 ($a1 in the original). */
void func_8002993C(Bike *b) {
    int f;
    Motor *mo;

    if (!b->m_5CC->m_10) {
        return;
    }
    if (b->m_149) {
        f = b->m_motor->m_15A;
    } else {
        f = b->m_motor->m_15A * 3;
    }
    if (b->m_14F & 1) {
        if (abs(func_8002E684(b, 0)) > 0xF000) {
            f += MULSHIFT(0x36B0, abs(func_8002E684(b, 0)), 12) / (b->m_118 / 4096);
        }
    } else if (b->m_14F & 2) {
        if (b->m_58 == 2) {
            if (abs(func_8002E684(b, 0)) > 0x7000) {
                f += MULSHIFT(0xFA0, abs(func_8002E684(b, 0)), 12) / (b->m_118 / 4096);
            }
        } else if (abs(func_8002E684(b, 0)) > 0xF000) {
            f += MULSHIFT(0x1F40, abs(func_8002E684(b, 0)), 12) / (b->m_118 / 4096);
        }
    }
    b->m_300.vz += f;
    if (b->m_58 == 2) {
        int dot = func_80099C20(&b->m_330, &b->m_2A0, 31);

        if (b->m_14F & 2 && b->m_29C > 0x3000 && dot < 0x333) {
            b->m_4DC += b->m_298;
            if (b->m_4DC > 150) {
                b->m_54->m_187 = -4;
                b->m_4DC = 0;
            }
        } else {
            b->m_4DC = 0;
        }
    }
    f = 0;
    if (b->m_58 == 1) {
        int a = b->m_14A;
        Vector3 *h = &b->m_330;
        Vector3 *v = &b->m_2A0;
        int dot;

        if (a || (b->m_149 && !b->m_4D9)) {
            int x, k;

            b->m_4DC = 0;
            x = func_8002E684(b, 0);
            if (x > 0xA000) {
                mo = b->m_motor;
                k = mo->m_10C;
            } else if (x < 0) {
                mo = b->m_motor;
                k = mo->m_104;
            } else {
                mo = b->m_motor;
                k = mo->m_104 - (mo->m_104 - mo->m_10C) * x / 40960;
            }
            f = MULSHIFT(b->m_32C, k, 12) / 4096;
            if (mo->m_108) {
                if (mo->m_108 << 12 < b->m_29C) {
                    f = 0;
                } else {
                    f = f * (0x1000 - (b->m_29C << 12) / (mo->m_108 << 12)) / 4096;
                }
            }
        } else if (b->m_4D9) {
            int c, w;

            mo = b->m_motor;
            f = MULSHIFT(b->m_32C, mo->m_10C, 12) / 4096;
            c = abs(b->m_440);
            if (c > 0x1000) {
                c = 0x1000;
            }
            w = 0x1000 - b->m_29C / (b->m_118 / 4096);
            if (w < 0x400) {
                w = 0x400;
            }
            c += w;
            if (c > 0x1000) {
                c = 0x1000;
            }
            f = f * c / 4096;
            if (b->m_29C <= 0x7FFF) {
                int g = MULSHIFT(b->m_32C, mo->m_104, 12) / 4096;

                f = g + MULSHIFT(f - g, b->m_29C, 12) / 8;
            }
        } else {
            f = MULSHIFT(b->m_32C, b->m_motor->m_104, 12) / 4096;
        }
        dot = func_80099C20(h, v, 31);
        if (b->m_29C > 0xA000 && (!b->m_149 ? dot < 0x199 : dot < -0x199)) {
            b->m_4DC += b->m_298;
            if (b->m_4DC > 300) {
                b->m_54->m_187 = -4;
                b->m_4DC = 0;
            }
        } else {
            b->m_4DC = 0;
        }
    } else {
        Motor *mo = b->m_motor;

        if (mo->m_20 & 1 && b->m_48C) {
            if (b->m_29C <= 0x9FFF) {
                f = MULSHIFT(b->m_32C, mo->m_10C, 12) / 4096;
            }
        } else {
            if (!(mo->m_20 & 1)) {
                if (b->m_14F & 2) {
                    b->m_29A += b->m_298;
                } else if (b->m_29A > 0) {
                    b->m_29A -= b->m_298;
                } else {
                    goto still;
                }
                b->m_29A = b->m_29A < 0 ? 0 : b->m_29A > 300 ? 300 : b->m_29A;
                if (b->m_14F & 2 || b->m_29A >= 300) {
                    b->m_29A = 300;
                    f = MULSHIFT(b->m_32C, b->m_motor->m_10C, 12) / 4096;
                } else if (b->m_29A <= 0) {
                    b->m_29A = 0;
                    f = MULSHIFT(b->m_32C, b->m_motor->m_104, 12) / 4096;
                } else {
                    mo = b->m_motor;
                    f = MULSHIFT(b->m_32C, mo->m_104 - (mo->m_104 - mo->m_10C) * b->m_29A / 300,
                                 12) /
                        4096;
                }
                goto done;
            }
        still: {
            Motor *m2 = b->m_motor;

            b->m_29A = 0;
            f = MULSHIFT(b->m_32C, m2->m_104, 12) / 4096;
            if (m2->m_108) {
                if (m2->m_108 << 12 < b->m_29C) {
                    f = 0;
                } else {
                    f = f * (0x1000 - b->m_29C / m2->m_108) / 4096;
                }
            }
        }
        }
    }
done:
    b->m_300.vx += f;
    if (b->m_488 > 0 && b->m_488 != 0x1000) {
        b->m_300.vx = b->m_300.vx * b->m_488 / 4096;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_12b", func_8002993C);
#endif
