#include "common.h"
#include "match.h"
#include "psyq.h"
#include "langimg/frame.h"
#include "langimg/display.h"
#include "langimg/camera.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/loading.h"

/* The vectors' operators (docs/matching/issue-69-langimg-chunk68.md) */

extern "C" {
// Something with a table of states at 0xF4
struct Laps68 {
    u8 m_00[0xC0];
    int m_C0;
};
struct Sub68 {
    u8 m_00[0x18F];
    u8 m_18F;
    u8 m_190[4];
    Laps68 *m_194;
};
struct Tab68 {
    u8 m_00[0x48];
    int *m_48;
    u8 m_4C[4];
    int m_50;
};
struct Obj68 {
    u8 m_00[0x50];
    int m_50;
};
struct Snd68 {
    u8 m_00[4];
    Sub68 *m_04;
    u8 m_08[0xA0];
    int m_A8;
    int m_AC;
    int m_B0;
    int m_B4;
    u8 m_B8[0x20];
    Obj68 *m_D8[2];
    int m_E0[2];
    u8 m_E8[0xC];
    int m_F4[9];
    u8 m_118[0x2048];
    Tab68 *m_2160;
};
struct Dst68 {
    u8 m_00[0x114];
    int m_114[2];
    int m_11C[2];
    int m_124[2];
};
struct Pair68 {
    u8 m_00[0x18];
    int m_18[2];
};
struct Src68 {
    u8 m_00[8];
    Pair68 m_08;
};
// What func_800AE8A8 returns
struct Opt68 {
    int m_00;
    s8 m_04[2];
};
// The callback's key: a slot, 1 or 2, and the menu
struct Key68b {
    int m_00;
    struct Menu68 *m_04;
};
// The same object as Snd68, as func_8009A0B0 draws it: a player's HUD
struct Flag68 {
    u8 m_00[4];
    int m_04;
};
struct Val68 {
    u8 m_00[8];
    int m_08;
};
struct Lbl68 {
    u8 m_00[8];
    short m_08;
};
struct Txt68 {
    u8 m_00[0xC];
    char *m_0C;
};
struct Cnt68 {
    u8 m_00[0x48];
    int *m_48;
};
struct Flags68 {
    Flag68 *m_00;
    Flag68 *m_04;
};
struct Hud68 {
    int m_00[14];
    u8 m_38[0x18];
    int m_50;
    int m_54;
    int m_58;
    int m_5C;
    Val68 *m_60[20]; // ten per player
    Lbl68 *m_B0[2];
    Txt68 *m_B8[2];
    Flag68 *m_C0[2];
    Flags68 m_C8[2];
    Cnt68 *m_D8[2];
    int m_E0[2];
    int m_E8;
    int m_EC;
    int m_F0;
    int m_F4[2];
};
// Which of the HUD's values goes in each of its ten slots
struct Layout68 {
    u8 m_00[8];
    int m_08[14];
    u8 m_40[4];
    int m_44[20]; // m_44[17] and m_44[19] also flags
};

struct Hold68 {
    char *m_00; // a name
    u8 m_04[0x5C];
    Snd68 *m_60;
};
struct Menu68 {
    u8 m_00[0xA80];
    Hold68 *m_A80;
    Hold68 *m_A84;
    u8 m_A88[8];
    int m_A90;
    u8 m_A94[4];
    Dst68 *m_A98;
    Src68 *m_A9C;
};
struct Key68 {
    u8 m_00[8];
    s8 m_08; // '1' to '9'
};

void func_8009A0B0(Hud68 *s, Menu68 *m);
int func_800B031C(int i, int c);
int func_800B0264(int i);
int sprintf(char *buf, const char *fmt, ...);
// The layouts, read as a const array (func_8009A0B0: a load sched2 may move over the stores
// before it, the mechanism of #940)
extern Layout68 *const D_800C9290[1];

/* After chunk_67's data (0x800C8DBC; its file's or this one's), five words of
 * the game's: a seed chunk_36c sets (chunk_38 reads it), a word chunk_71
 * reads, the heap's sizes LIBSN's startup reads (_ramsize, 2 MB, and
 * _stacksize, 4 KB; chunk_28 prints the free memory with them) and a word
 * chunk_27 and chunk_70 read, then this file's layouts and their table. */
int D_800C8DBC = 0;
int D_800C8DC0 = 0;
int D_800C8DC4 = 0x200000;
int D_800C8DC8 = 0x1000;
int D_800C8DCC = 0;
// clang-format off
int D_800C8DD0[38] = {
    -1, -1, 1, 1, 0, 0, 6, 2,
    3, 5, 8, 9, 7, 4, -1, -1,
    -1, -1, -1, -1, -1, 8, 2, 3,
    7, 6, 9, 5, 4, -1, -1, 9,
    -1, 0, 1, -1, -1, -1,
};
int D_800C8E68[38] = {
    -1, -1, 1, 1, 0, 0, 8, 2,
    3, 7, 6, 9, 5, 4, -1, -1,
    -1, -1, -1, -1, -1, 6, -1, -1,
    5, 8, 9, 7, 4, -1, -1, -1,
    -1, 0, 1, -1, 2, -1,
};
int D_800C8F00[38] = {
    -1, -1, 1, 1, 0, 0, 6, 2,
    3, 5, 8, 4, 7, 9, -1, -1,
    -1, 1, 1, 0, 0, 6, -1, -1,
    5, 8, 9, 7, 4, -1, -1, -1,
    -1, -1, -1, -1, 2, -1,
};
int D_800C8F98[38] = {
    -1, -1, 1, 1, 0, 0, 6, 2,
    3, 5, 4, 9, 8, 7, -1, -1,
    -1, -1, -1, -1, -1, 6, -1, -1,
    5, 8, -1, 7, -1, -1, -1, 9,
    4, -1, 2, 0, 1, -1,
};
int D_800C9030[38] = {
    -1, -1, 1, 1, 0, 0, 5, 2,
    3, 4, 8, 9, 7, 6, -1, -1,
    -1, -1, -1, -1, -1, -1, 6, -1,
    -1, 8, 9, 7, 4, -1, -1, 5,
    4, 0, 1, -1, 2, -1,
};
int D_800C90C8[38] = {
    -1, -1, 1, 1, 0, 0, 3, 5,
    6, 2, 8, 9, 7, 4, -1, -1,
    -1, -1, -1, -1, -1, 8, -1, -1,
    7, 6, 9, 5, 4, -1, -1, -1,
    -1, -1, 2, 0, 1, -1,
};
int D_800C9160[38] = {
    -1, -1, 1, 1, 0, 0, 3, 8,
    7, 2, 6, 9, 5, 4, -1, -1,
    -1, -1, -1, -1, -1, 6, -1, -1,
    5, 8, 4, 7, 9, -1, -1, -1,
    -1, -1, 2, 0, 1, -1,
};
int D_800C91F8[38] = {
    -1, -1, 1, 1, 0, 0, 5, 2,
    3, 6, 9, 8, 4, 7, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 8, 4, 7, 9, -1, -1, 5,
    6, 0, 1, -1, 2, -1,
};
// clang-format on
int *D_800C9290_def[8] __asm__("D_800C9290") = {D_800C8DD0, D_800C8E68, D_800C8F00, D_800C8F98,
                                                D_800C9030, D_800C90C8, D_800C9160, D_800C91F8};

void func_8009A740(Menu68 *m, int a, Key68 *k);
void func_8009A84C(Menu68 *m);
void func_800A712C(void);
void func_8009FE70(void);
void func_800A1B4C(void);
void ModuleRunnerFrame(int *a, int i);
extern int gModuleRunner;

void func_8009A93C(Menu68 *m, int b);
int func_8009A9A4(int a, int b, int c, int d, int e);
void func_80099F2C(void);
typedef void (*Cb68)(int *v, int a, Key68b *k);
void func_8003EC6C(Menu68 *m, int a, Cb68 cb);
Opt68 *func_800AE8A8(void);
extern int D_800CC030[];
void func_80099F88(int *d);
void func_8009A524(int *v, int a, Key68b *k);
void func_8009A61C(Menu68 *m);
void func_8009A764(Menu68 *m, int b);
void func_8009A888(Menu68 *m);
}

// A square's 64 bits, as the game's asm macro: two nops before the mflo
#define SQR64(lo, hi, x) \
    __asm__ volatile("mult %2, %2\n\t" \
                     "nop\n\t" \
                     "nop\n\t" \
                     "mflo %0\n\t" \
                     "mfhi %1" \
                     : "=r"(lo), "=r"(hi) \
                     : "r"(x))

// The GTE's count of leading zeros (or ones)
#define GTE_LZC(r, x) \
    __asm__ volatile("mtc2 %1, $30\n\t" \
                     "nop\n\t" \
                     "nop\n\t" \
                     "mfc2 %0, $31" \
                     : "=r"(r) \
                     : "r"(x))

// The game's abs, as a macro: sra, xor, subu where GCC's builtin branches
#define ABS(x) (((x) ^ ((x) >> 31)) - ((x) >> 31))

// As chunk_67's VecSetLength (the same code). The original loads each value
// into one register and copies it into another ($a1) before its abs, taken in
// the load's register: the next value read before the previous store into a
// variable of its own, copied into x and its abs back into that variable (a,
// b, c). The halving into the function's r, b and a keeps vz's copy, and the
// call's result through a (r = a = ...) keeps vx's.
/* The vector scaled to a length of 1 << sh, each component shifted left by
 * sh and divided by the length (through MathShlDiv when the shift would
 * overflow). */
void VecSetLength64(Vector3 *v, int sh) {
    int n = VecLength64(v);
    int lim;
    int x;
    int r, a, b, c;

    if (n < 0) {
        n = (u32)n >> 1;
        r = v->vx >> 1;
        b = v->vy >> 1;
        a = v->vz >> 1;
        v->vx = r;
        v->vy = b;
        v->vz = a;
    }
    if (n) {
        lim = 1 << (30 - sh);
        a = v->vx;
        x = a;
        a = ABS(x);
        if (a < lim) {
            r = (x << sh) / n;
        } else {
            r = a = MathShlDiv(x, sh, n);
        }
        b = v->vy;
        v->vx = r;
        x = b;
        b = ABS(x);
        if (b < lim) {
            r = (x << sh) / n;
        } else {
            r = a = MathShlDiv(x, sh, n);
        }
        c = v->vz;
        v->vy = r;
        x = c;
        c = ABS(x);
        if (c < lim) {
            r = (x << sh) / n;
        } else {
            r = a = MathShlDiv(x, sh, n);
        }
        v->vz = r;
    }
}

// The high word's copy for the lzc (`addu $v1, $a3, $zero` in the beqz's
// delay slot) is a register variable in $v1, reused for 33 - z: as a pseudo
// CSE folds the copy into b (in or before the if, through an inline, OPAQUE).
// Each other variable is one of the original's registers: l0 the first and
// third squares' low words and the first carry ($v0), c the second's low word
// and the low sum ($a2), s0 the first low sum and the second carry ($a1), b
// the first and third high words and the high sum ($a3), h1 and hs ($v1). The
// three do { } while (0) give local alloc the original's order (a sweep of
// all 256 subsets); without any of them it's 12 to 16 off.
/* The length: a 32-bit square root, the square shifted down to fit. */
int VecLength(Vector3 *v) {
    u32 n = 0;
    int z;
    u32 l0, h1, s0, k0, hs, b, c;

    SQR64(l0, b, v->vx);
    SQR64(c, h1, v->vy);
    s0 = l0 + c;
    hs = b + h1;
    do {
        k0 = s0 < l0;
    } while (0);
    do {
        hs += k0;
    } while (0);
    SQR64(l0, b, v->vz);
    do {
        c = s0 + l0;
    } while (0);
    hs += b;
    s0 = c < s0;
    b = hs + s0;
    if (b) {
        register u32 t asm("$3") = b;

        GTE_LZC(z, t);
        t = 33 - z;
        n = t & ~1;
        c = (c >> n) | (b << (32 - n));
        n >>= 1;
    }
    return MathSqrt(c) << n;
}

/* The length: the square root of the 64-bit square. */
int VecLength64(Vector3 *v) {
    u32 l, h, l2, h2, h3, s;
    u32 tl, th;
    int r;

    SQR64(l, h, v->vx);
    SQR64(l2, h2, v->vy);
    s = l + l2;
    h += h2;
    h2 = h;
    l = s < l;
    h2 += l;
    SQR64(l, h3, v->vz);
    tl = s + l;
    do {
        h2 += h3;
    } while (0);
    s = tl < s;
    th = h2 + s;
    if (th) {
        r = MathSqrt64(tl, th);
    } else {
        r = MathSqrt(tl);
    }
    return r;
}

// Written as VecLengthSqShr, with the variables merged as the original's
// registers: l2 the second low word and the first carry, l the first low
// word and the second carry, the third low word in a variable of its own.
// The result is a register variable in $a1 (as VecLength's lzc copy, a
// workaround: unpinned, combine merges the copy into the sum), copied
// right after the low sum, and both high sums in do { } while (0).
/* The squared length, or 0xFFFFFFFF past 32 bits. */
u32 VecLengthSq(Vector3 *v) {
    u32 l, h, l2, h2, l3, s, tl;
    register u32 r asm("$5");

    SQR64(l, h, v->vx);
    SQR64(l2, h2, v->vy);
    s = l + l2;
    do {
        h += h2;
        h2 = h;
    } while (0);
    l2 = s < l;
    h2 += l2;
    SQR64(l3, h, v->vz);
    tl = s + l3;
    r = tl;
    do {
        h2 += h;
    } while (0);
    l = tl < s;
    h2 += l;
    if (h2) {
        r = -1;
    }
    return r;
}

// The variables merged as the original's registers: l the first and third
// low words, r the second and the result, s the first low sum and the second
// carry; the third's high word added in do { } while (0).
/* The squared length shifted right by n, or 0xFFFFFFFF past 32 bits. */
u32 VecLengthSqShr(Vector3 *v, int n) {
    u32 l, h0, r, h1, s, hs, k, c;

    SQR64(l, h0, v->vx);
    SQR64(r, h1, v->vy);
    s = l + r;
    hs = h0 + h1;
    k = s < l;
    hs += k;
    SQR64(l, h0, v->vz);
    c = s + l;
    do {
        hs += h0;
    } while (0);
    s = c < s;
    hs += s;
    r = (c >> n) | (hs << (32 - n));
    hs >>= n;
    if (hs) {
        r = -1;
    }
    return r;
}

Vector3 *VecMulShift(Vector3 *v, int k, int sh) {
    v->vx = MULSHIFT(v->vx, k, sh);
    v->vy = MULSHIFT(v->vy, k, sh);
    v->vz = MULSHIFT(v->vz, k, sh);
    return v;
}

Vector3 *VecMulFix32(Vector3 *v, int k) {
    v->vx = (v->vx * k) >> 12;
    v->vy = (v->vy * k) >> 12;
    v->vz = (v->vz * k) >> 12;
    return v;
}

Vector3 *VecMulFix(Vector3 *v, int k) {
    v->vx = MULSHIFT(v->vx, k, 12);
    v->vy = MULSHIFT(v->vy, k, 12);
    v->vz = MULSHIFT(v->vz, k, 12);
    return v;
}

Vector3 *VecMul(Vector3 *v, int k) {
    v->vx *= k;
    v->vy *= k;
    v->vz *= k;
    return v;
}

Vector3 *VecDiv(Vector3 *v, int k) {
    int x = v->vx / k;
    int y = v->vy / k;
    int z = v->vz / k;

    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

Vector3 *VecMulToK(Vector3 *d, int k, Vector3 *s) {
    d->vx = k * s->vx;
    d->vy = k * s->vy;
    d->vz = k * s->vz;
    return d;
}

Vector3 *VecMulTo(Vector3 *d, Vector3 *s, int k) {
    d->vx = k * s->vx;
    d->vy = k * s->vy;
    d->vz = k * s->vz;
    return d;
}

Vector3 *VecDivTo(Vector3 *d, Vector3 *s, int k) {
    d->vx = s->vx / k;
    d->vy = s->vy / k;
    d->vz = s->vz / k;
    return d;
}

Vector3 *VecNegTo(Vector3 *d, Vector3 *s) {
    long x = s->vx;
    long y = s->vy;
    long z = s->vz;

    x = -x;
    y = -y;
    z = -z;
    d->vx = x;
    d->vy = y;
    d->vz = z;
    return d;
}

Vector3 *VecAdd(Vector3 *v, Vector3 *a) {
    long x = v->vx;
    long y = v->vy;
    long z = v->vz;

    x += a->vx;
    y += a->vy;
    z += a->vz;
    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

Vector3 *VecAddScalar(Vector3 *v, int k) {
    int x = v->vx + k;
    int y = v->vy + k;
    int z = v->vz + k;

    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

Vector3 *VecSub(Vector3 *v, Vector3 *a) {
    long x = v->vx;
    long y = v->vy;
    long z = v->vz;

    x -= a->vx;
    y -= a->vy;
    z -= a->vz;
    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

Vector3 *VecSubScalar(Vector3 *v, int k) {
    int x = v->vx - k;
    int y = v->vy - k;
    int z = v->vz - k;

    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

Vector3 *VecAddTo(Vector3 *d, Vector3 *a, Vector3 *b) {
    long x = a->vx;
    long y = a->vy;
    long z = a->vz;

    x += b->vx;
    y += b->vy;
    z += b->vz;
    d->vx = x;
    d->vy = y;
    d->vz = z;
    return d;
}

Vector3 *VecSubTo(Vector3 *d, Vector3 *a, Vector3 *b) {
    long x = a->vx;
    long y = a->vy;
    long z = a->vz;

    x -= b->vx;
    y -= b->vy;
    z -= b->vz;
    d->vx = x;
    d->vy = y;
    d->vz = z;
    return d;
}

/* The cross product (4.12). */
Vector3 *VecCrossFix(Vector3 *d, Vector3 *a, Vector3 *b) {
    d->vx = MULSHIFT(a->vy, b->vz, 12) - MULSHIFT(a->vz, b->vy, 12);
    d->vy = MULSHIFT(a->vz, b->vx, 12) - MULSHIFT(a->vx, b->vz, 12);
    d->vz = MULSHIFT(a->vx, b->vy, 12) - MULSHIFT(a->vy, b->vx, 12);
    return d;
}

/* The cross product, with sh bits of fraction. */
Vector3 *VecCrossShift(Vector3 *d, Vector3 *a, Vector3 *b, int sh) {
    d->vx = MULSHIFT(a->vy, b->vz, sh) - MULSHIFT(a->vz, b->vy, sh);
    d->vy = MULSHIFT(a->vz, b->vx, sh) - MULSHIFT(a->vx, b->vz, sh);
    d->vz = MULSHIFT(a->vx, b->vy, sh) - MULSHIFT(a->vy, b->vx, sh);
    return d;
}

Vector3 *VecCrossShiftCall(Vector3 *d, Vector3 *a, Vector3 *b, int sh) {
    VecCrossShift(d, a, b, sh);
    return d;
}

/* The dot product (4.12). */
int VecDotFix(Vector3 *a, Vector3 *b) {
    int r = MULSHIFT(a->vx, b->vx, 12) + MULSHIFT(a->vy, b->vy, 12);

    r += MULSHIFT(a->vz, b->vz, 12);
    return r;
}

/* The dot product, with sh bits of fraction. */
int VecDotShift(Vector3 *a, Vector3 *b, int sh) {
    return MULSHIFT(a->vx, b->vx, sh) + MULSHIFT(a->vy, b->vy, sh) + MULSHIFT(a->vz, b->vz, sh);
}

/* The cross product. */
Vector3 *VecCross(Vector3 *d, Vector3 *a, Vector3 *b) {
    d->vx = a->vy * b->vz - a->vz * b->vy;
    d->vy = a->vz * b->vx - a->vx * b->vz;
    d->vz = a->vx * b->vy - a->vy * b->vx;
    return d;
}

Vector3 *VecShr(Vector3 *v, int k) {
    int x = v->vx >> k;
    int y = v->vy >> k;
    int z = v->vz >> k;

    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

Vector3 *VecShl(Vector3 *v, int k) {
    int x = v->vx << k;
    int y = v->vy << k;
    int z = v->vz << k;

    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

Vector3 *VecShlTo(Vector3 *d, Vector3 *s, int k) {
    long x = s->vx;
    long y = s->vy;
    long z = s->vz;

    x <<= k;
    y <<= k;
    z <<= k;
    d->vx = x;
    d->vy = y;
    d->vz = z;
    return d;
}

Vector3 *VecShrTo(Vector3 *d, Vector3 *s, int k) {
    long x = s->vx;
    long y = s->vy;
    long z = s->vz;

    x >>= k;
    y >>= k;
    z >>= k;
    d->vx = x;
    d->vy = y;
    d->vz = z;
    return d;
}

int VecEqual(Vector3 *a, Vector3 *b) {
    return a->vx == b->vx && a->vy == b->vy && a->vz == b->vz;
}

int VecNotEqual(Vector3 *a, Vector3 *b) {
    return a->vx != b->vx || a->vy != b->vy || a->vz != b->vz;
}

SVECTOR *SVecAdd(SVECTOR *v, SVECTOR *a) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    x += a->vx;
    y += a->vy;
    z += a->vz;
    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

SVECTOR *SVecAddTo(SVECTOR *d, SVECTOR *a, SVECTOR *b) {
    int x = a->vx;
    int y = a->vy;
    int z = a->vz;

    x += b->vx;
    y += b->vy;
    z += b->vz;
    d->vx = x;
    d->vy = y;
    d->vz = z;
    return d;
}

SVECTOR *SVecSubTo(SVECTOR *d, SVECTOR *a, SVECTOR *b) {
    int x = a->vx;
    int y = a->vy;
    int z = a->vz;

    x -= b->vx;
    y -= b->vy;
    z -= b->vz;
    d->vx = x;
    d->vy = y;
    d->vz = z;
    return d;
}

/* The game's start: the libraries, the cards, then the main loop. */
void func_80099F2C(void) {
    int i;

    func_800A712C();
    i = 0;
    GameInit();
    func_8009FE70();
    func_800A1B4C();
    gDisplay = DisplayTableGetDisplay(&gDisplayTable, 0);
    for (;;) {
        ModuleRunnerFrame(&gModuleRunner, i++);
    }
}

/* The settings, copied out of D_800CC030. */
void func_80099F88(int *d) {
    d[2] = D_800CC030[59];
    d[3] = D_800CC030[59];
    d[0] = D_800CC030[60];
    d[1] = D_800CC030[60];
    d[4] = D_800CC030[66];
    d[5] = D_800CC030[65];
    d[6] = D_800CC030[67];
    d[7] = D_800CC030[68];
    d[10] = D_800CC030[71];
    d[11] = D_800CC030[72];
    d[8] = D_800CC030[73];
    d[9] = D_800CC030[74];
    d[12] = D_800CC030[70];
    d[13] = D_800CC030[69];
    d[14] = D_800CC030[85];
    d[15] = D_800CC030[86];
    d[16] = D_800CC030[87];
    d[17] = D_800CC030[88];
    d[18] = D_800CC030[89];
    d[19] = D_800CC030[90];
    d[20] = D_800CC030[91];
    d[21] = D_800CC030[92];
    d[22] = D_800CC030[93];
    d[23] = D_800CC030[94];
}

/* The two players' HUD, each frame. */
void func_8009A0B0(Hud68 *s, Menu68 *m) {
    Hold68 *h = m->m_A80;
    int *col;
    int *sel;
    Snd68 *t;
    int i;
    int j;
    u32 k;
    int found;
    int dead; // the workaround's (below)
    Flag68 **c0;

    if (stricmp(h->m_00, "configuration")) {
        return;
    }
    col = m->m_A98->m_124;
    sel = m->m_A9C->m_08.m_18;
    t = h->m_60;
    // A workaround, with `dead` (below): through c0, GCSE doesn't fold that address into the
    // m_C0 store's, and both givs add the same register
    c0 = s->m_C0;
    for (i = 0; i < 2; i++) {
        sprintf(s->m_B8[i]->m_0C, "%d", *s->m_D8[i]->m_48 + 1);
        if (t->m_F4[i] > 0) {
            do {
                func_800B031C(i, ((int *)((u8 *)col + (i << 2)))[0] * 0xFF01);
            } while (0);
            t->m_F4[i]--;
        } else {
            func_800B031C(i, 0);
        }
        s->m_C0[i]->m_04 |= 2;
        if (s->m_E0[i] == 4) {
            s->m_B0[i]->m_08 = s->m_E8;
            // A workaround: a dead copy of the m_C0 address (flow deletes it, after loop). It is
            // now the m_C0 giv latest in the body (the third arm's reuses the first's register),
            // loop.c combines the others into it and emits the reduced givs' inits latest-first:
            // the m_C0 init goes before the m_E0 one, so sched1 sets $s7 before the col load
            dead = (int)&c0[i];
            Layout68 *l = D_800C9290[sel[i]];
            for (j = 0; j < 10; j++) {
                s->m_60[i * 10 + j]->m_08 = 0;
                for (k = 0; k < 14; k++) {
                    if (l->m_08[k] == j) {
                        s->m_60[i * 10 + j]->m_08 = s->m_00[k];
                        break;
                    }
                }
            }
        } else if (s->m_E0[i] == 7) {
            s->m_B0[i]->m_08 = s->m_EC;
            Layout68 *l = D_800C9290[sel[i]];
            for (j = 0; j < 10; j++) {
                s->m_60[i * 10 + j]->m_08 = 0;
                found = 0;
                if (j == 3) {
                    if (l->m_44[17] == 2) {
                        s->m_60[i * 10 + 2]->m_08 = s->m_50;
                        s->m_60[i * 10 + 3]->m_08 = s->m_54;
                        found = 1;
                    } else if (l->m_44[19] == 2) {
                        s->m_60[i * 10 + 2]->m_08 = s->m_58;
                        s->m_60[i * 10 + 3]->m_08 = s->m_5C;
                        found = 1;
                    }
                }
                if (!found) {
                    for (k = 0; k < 20; k++) {
                        if (l->m_44[k] == j) {
                            s->m_60[i * 10 + j]->m_08 = s->m_00[k];
                            break;
                        }
                    }
                }
            }
        } else {
            s->m_B0[i]->m_08 = s->m_F0;
            s->m_C0[i]->m_04 &= ~2;
            for (j = 0; j < 10; j++) {
                s->m_60[j + i * 10]->m_08 = 0;
            }
        }
        if (func_800B0264(i)) {
            s->m_C8[i].m_00->m_04 |= 2;
            s->m_C8[i].m_04->m_04 |= 2;
        } else {
            s->m_C8[i].m_00->m_04 &= ~2;
            s->m_C8[i].m_04->m_04 &= ~2;
        }
    }
    found += dead; // keeps `dead` through CSE (the counter is used)
    // A workaround: eight dead steps of a counter (CSE leaves them, flow deletes them) for the insn
    // count GCSE sees. PRE numbers the hoisted addresses' registers in its hash table's bucket
    // order, the table has about half as many buckets as the function has insns, and reload gives
    // the spilled ones their stack slots in register order: with these, 0x60, 0xB8 and 0xD8 take
    // 0x14, 0x18 and 0x1C as the original's (matching with 7 to 9).
    found++;
    found++;
    found++;
    found++;
    found++;
    found++;
    found++;
    found++;
}

/* A slot's choice changed: the values swapped to match. */
void func_8009A524(int *v, int a, Key68b *k) {
    Menu68 *m = k->m_04;
    Hold68 *h;
    Src68 *src;
    Pair68 *q;
    Snd68 *s;
    Dst68 *d;
    int n;
    int i;
    int x;
    if ((m->m_A90 == 1) || (m->m_A90 == 4)) {
        h = m->m_A84;
    } else {
        h = m->m_A80;
    }
    src = m->m_A9C;
    n = k->m_00;
    s = h->m_60;
    q = &src->m_08;
    i = n - 1;
    d = m->m_A98;
    if (s->m_E0[i] != 7) {
        d->m_114[i] = src->m_08.m_18[i];
    } else {
        d->m_114[n + 1] = src->m_08.m_18[i];
    }
    x = *v;
    s->m_E0[i] = x;
    if (x != 7) {
        q->m_18[i] = d->m_114[i];
        s->m_D8[i]->m_50 = 7;
    } else {
        q->m_18[i] = d->m_114[i + 2];
        s->m_D8[i]->m_50 = 6;
    }
}

void func_8009A61C(Menu68 *m) {
    Dst68 *d = m->m_A98;
    Src68 *src = m->m_A9C;
    Snd68 *s = m->m_A80->m_60;
    Pair68 *q = &src->m_08;
    Opt68 *o = func_800AE8A8();
    int n = o->m_00;
    int i;

    if (n >= 3) {
        n = 2;
    }
    q->m_18[0] = d->m_114[0];
    q->m_18[1] = d->m_114[1];
    for (i = 0; i < n; i++) {
        s->m_E0[i] = o->m_04[i];
        if (o->m_04[i] != 7) {
            src->m_08.m_18[i] = d->m_114[i];
        } else {
            src->m_08.m_18[i] = d->m_11C[i];
        }
    }
    func_8003EC6C(m, 0, func_8009A524);
    func_8003EC6C(m, 1, func_8009A524);
}

void func_8009A740(Menu68 *m, int a, Key68 *k) {
    m->m_A80->m_60->m_F4[k->m_08 - 0x31] = 5;
}

void func_8009A764(Menu68 *m, int b) {
    Hold68 *h;
    int i;

    if (m->m_A90 == 1 || m->m_A90 == 4) {
        h = m->m_A84;
    } else {
        h = m->m_A80;
    }
    func_8003EC6C(m, 0, 0);
    func_8003EC6C(m, 1, 0);
    if (b) {
        Dst68 *d = m->m_A98;
        Src68 *src = m->m_A9C;
        Snd68 *s = h->m_60;

        for (i = 0; i < 2; i++) {
            if (s->m_E0[i] != 7) {
                d->m_114[i] = src->m_08.m_18[i];
            } else {
                d->m_11C[i] = src->m_08.m_18[i];
            }
        }
    }
}

void func_8009A84C(Menu68 *m) {
    if (m->m_A80->m_60) {
        func_8009A0B0((Hud68 *)m->m_A80->m_60, m);
    }
}

void func_8009A888(Menu68 *m) {
    Snd68 *s = m->m_A80->m_60;
    Sub68 *p = s->m_04;
    int i;
    int j;

    s->m_2160->m_50 = p->m_194->m_C0;
    *s->m_2160->m_48 = p->m_18F + 1;
    s->m_A8 = 0;
    s->m_AC = 0;
    s->m_B0 = 0x7FFFFFFF;
    s->m_B4 = 0x7FFFFFFF;
    for (i = 0; i < p->m_194->m_C0; i++) {
        for (j = 0; j < 3; j++) {
            s->m_A8 = 0x1068;
            s->m_AC = 0x1388;
            s->m_B0 = 0;
            s->m_B4 = 0;
        }
    }
}

void func_8009A93C(Menu68 *m, int b) {
    Hold68 *h;
    Snd68 *s;
    Sub68 *p;

    if (m->m_A90 == 1 || m->m_A90 == 4) {
        h = m->m_A84;
    } else {
        h = m->m_A80;
    }
    s = h->m_60;
    p = s->m_04;
    if (b) {
        p->m_18F = *s->m_2160->m_48 - 1;
    }
}

/* A cubic ease: from d at a = b to e at a = c. */
int func_8009A9A4(int a, int b, int c, int d, int e) {
    int t = ((a - b) << 12) / (c - b);
    int k = e - d;
    int v;

    v = (-k * t + 0x800) / 4096 + k;
    v = (v * t + 0x800) / 4096 + k;
    return (v * t + 0x800) / 4096 + d;
}

// The curve's three points, per lap: a lap's position on the track (y, x)
struct Pt68 {
    u16 m_00;
    u16 m_02;
};
struct Laps68c {
    u8 m_00[0xC4];
    Pt68 m_C4[3][5];
};
struct Sub68c {
    u8 m_00[0x194];
    Laps68c *m_194;
};
struct Rec68 {
    u8 m_00[0x34];
    int m_34;
    u8 m_38[0x1C];
    int m_54;
    u8 m_58[0x198 - 0x58];
};
struct Grf68 {
    Rec68 *m_00;
    Sub68c *m_04;
    u8 m_08[0xC];
    int m_14;
    u8 m_18[0x90];
    int m_A8;
    int m_AC;
    int m_B0;
    int m_B4;
    u8 m_B8[0x2160 - 0xB8];
    Tab68 *m_2160;
    void *m_2164;
    void *m_2168;
    Txt68 *m_216C;
    Txt68 *m_2170;
    Txt68 *m_2174;
};
struct Hold68c {
    u8 m_00[0x60];
    Grf68 *m_60;
};
struct Menu68c {
    u8 m_00[0xA80];
    Hold68c *m_A80;
};
extern "C" {
extern int D_800D5F34;
extern int D_800D5F50;
extern char D_800C92C8[];
void CobjetScreenPosition(MATRIX *view, void *o, short *sxy);
}

// Links packet p in at ordering table entry ot (ui.h's ADD_PRIM)
#define ADD_PRIM68(ot, p) \
    do { \
        unsigned long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    } while (0)
// The same as a statement expression (ui.h's ADD_PRIM_E)
#define ADD_PRIM68_E(ot, p) \
    ({ \
        unsigned long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })
#define XY68(x, y) (((x) & 0xFFFF) | ((y) << 16))

// Each tick's two packets go through pointers of their own, declared in the
// loop (q for the tick's line, p from the draw mode on, r the copy for the next
// line's tag). The step `r = p; p = r + 2;` is the original's copy and step
// from the copy (addu $a2, $v1, $zero; addiu $v1, $a2, 8) with p and r pinned
// and p behind OPAQUE. CSE makes a copy the head of its class (what later reads
// are rewritten to) only when the source is a hard register or the copy lives
// past the block, so with p a pseudo it steps p from itself; with both hard,
// nothing rewrites the step's r (CSE never replaces a hard register; with p
// pinned alone r is the head and takes p's reads). The step is expanded into a
// temporary copied to $v1; the OPAQUE keeps the later reads on $v1, so the
// temporary dies in that copy and local alloc gives it $v1 (without it CSE
// reads the temporary, which takes $a3).
// The last line's tag is stored through a pointer variable (a plain
// `*t`, not marked as in a struct): stored as r[2], GCC's alias heuristic took it
// as unable to touch gPacketNext and reused the pointer for the last link where
// the original reads the global again.
/* A graph of the three points of the lap: the curve through them, eased, in a frame with ticks. */
extern "C" void func_8009AA2C(Menu68c *m) {
    Grf68 *s = m->m_A80->m_60;
    short c[4];
    int buf[256];
    int sx, sy, x0, x1, w, y0, y1, h;
    int lx, ly, x, y, i, j, k;
    u32 *r;

    CobjetScreenPosition(&gCamera->m_view, s->m_2164, &c[0]);
    CobjetScreenPosition(&gCamera->m_view, s->m_2168, &c[2]);
    x0 = c[0] + 10;
    lx = x0;
    y0 = c[1] - 10;
    ly = y0;
    x1 = c[2] - 10;
    w = c[2] - c[0] - 20;
    y1 = c[3] + 10;
    h = y0 - y1;
    if (!w || !h) {
        return;
    }
    k = D_800D5F50 + D_800D5F34 * 8 + s->m_14 * 16;
    sprintf(s->m_216C->m_0C, D_800C92C8,
            s->m_04->m_194->m_C4[1][*s->m_2160->m_48 - 1].m_00 * s->m_00[k].m_54 / 4096);
    sprintf(s->m_2170->m_0C, D_800C92C8,
            s->m_04->m_194->m_C4[1][*s->m_2160->m_48 - 1].m_02 * s->m_00[k].m_34 / 4096);
    sprintf(s->m_2174->m_0C, D_800C92C8, s->m_00[k].m_34);
    sx = (s->m_A8 - s->m_B0) / w;
    sy = (s->m_AC - s->m_B4) / h;
    for (i = 0; i < 3; i++) {
        x = (s->m_04->m_194->m_C4[i][*s->m_2160->m_48 - 1].m_02 - s->m_B0) / sx + x0;
        y = y0 - (s->m_04->m_194->m_C4[i][*s->m_2160->m_48 - 1].m_00 - s->m_B4) / sy;
        if (i != 0) {
            if (i == 1) {
                for (j = lx; j <= x; j++) {
                    buf[j - lx] = func_8009A9A4(j, lx, x, ly, y);
                }
            } else {
                for (j = lx; j <= x; j++) {
                    buf[j - lx] = func_8009A9A4(j, x, lx, y, ly);
                }
            }
            for (j = lx; j < x; j++) {
                u32 a = XY68(j, buf[j - lx]);
                u32 b = XY68(j + 1, buf[j - lx + 1]);
                u32 *e = (u32 *)gPacketNext;

                e[0] = 0x03000000;
                e[1] = 0x4000FFFF;
                e[2] = a;
                e[3] = b;
                ADD_PRIM68_E(gOt + 1, gPacketNext);
                gPacketNext += 0x10;
            }
        }
        lx = x;
        ly = y;
    }
    r = (u32 *)gPacketNext;
    r[0] = 0x05000000;
    r[5] = 0x55555555;
    r[1] = 0x4800FF00;
    r[2] = XY68(x0, y1);
    r[3] = XY68(x0, y0);
    r[4] = XY68(x1, y0);
    ADD_PRIM68_E(gOt + 1, gPacketNext);
    gPacketNext += 0x18;
    for (i = y0; y1 < i; i -= h / 5) {
        u32 *q;
        register u32 *p asm("$3");
        register u32 *r asm("$6");
        q = (u32 *)gPacketNext;
        q[0] = 0x03000000;
        q[1] = 0x4200FF00;
        q[2] = XY68(x0 - 2, i);
        q[3] = XY68(x1, i);
        ADD_PRIM68(gOt + 1, gPacketNext);
        p = (u32 *)gPacketNext;
        p[4] = 0x01000000;
        p += 4;
        p[1] = 0xE1000200;
        {
            unsigned long *ot = gOt + 1;

            gPacketNext = (u8 *)p;
            ADD_PRIM68(ot, gPacketNext);
        }
        r = p;
        p = r + 2;
        OPAQUE(p);
        gPacketNext = (u8 *)p;
        {
            u32 *t = r + 2;

            *t = 0x03000000;
        }
        p[1] = 0x4000FF00;
        p[2] = XY68(x0 - 2, i);
        p[3] = XY68(x0 + 2, i);
        ADD_PRIM68(gOt + 1, gPacketNext);
        gPacketNext += 0x10;
    }
    for (i = x0; i < x1; i += w / 5) {
        u32 *q;
        register u32 *p asm("$3");
        register u32 *r asm("$6");
        q = (u32 *)gPacketNext;
        q[0] = 0x03000000;
        q[1] = 0x4200FF00;
        q[2] = XY68(i, y0 - 2);
        q[3] = XY68(i, y1);
        ADD_PRIM68(gOt + 1, gPacketNext);
        p = (u32 *)gPacketNext;
        p[4] = 0x01000000;
        p += 4;
        p[1] = 0xE1000200;
        {
            unsigned long *ot = gOt + 1;

            gPacketNext = (u8 *)p;
            ADD_PRIM68(ot, gPacketNext);
        }
        r = p;
        p = r + 2;
        OPAQUE(p);
        gPacketNext = (u8 *)p;
        {
            u32 *t = r + 2;

            *t = 0x03000000;
        }
        p[1] = 0x4000FF00;
        p[2] = XY68(i, y0 - 2);
        p[3] = XY68(i, y0 + 2);
        ADD_PRIM68(gOt + 1, gPacketNext);
        gPacketNext += 0x10;
    }
}

/* After the file's data (0x800C92C4): a word chunk_27 and chunk_70 read, and
 * a format chunk_69 reads too (declared above, so not small data) */
int D_800C92C4 = 0;
char D_800C92C8[] = "%d";
