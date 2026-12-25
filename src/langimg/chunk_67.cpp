#include "common.h"
#include "gte.h"
#include "langimg/vecmath.h"

/* Matrices and vectors: transposes, inverses, angles, minima (docs/matching/issue-68-langimg-chunk67.md) */

extern "C" {
// A sine and cosine pair
struct SinCos67 {
    short s;
    short c;
};
struct Time67 {
    int m_t : 30;
    u32 m_f : 2;
};
extern Time67 D_800D6124;
#define ABS67(a) (((a) ^ ((a) >> 31)) - ((a) >> 31))
#define MIN67(a, b) ((a) < (b) ? (a) : (b))
#define MAX67(a, b) ((a) > (b) ? (a) : (b))
// The 64-bit maths drives HI and LO by hand: the divide or multiply in one
// asm statement, each result moved out in its own, so GCC schedules other
// work between them (MathDiv64). A C division compiles to one insn, its
// quotient and remainder moved out together; a 64-bit product goes through a
// register pair.
#define DIVU67(a, b) __asm__ volatile("divu\t$0,%0,%1" : : "r"(a), "r"(b))
#define MULTU67(a, b) __asm__ volatile("multu\t%0, %1" : : "r"(a), "r"(b))
#define MFLO67(x) __asm__ volatile("mflo %0" : "=r"(x))
#define MFHI67(x) __asm__ volatile("mfhi %0" : "=r"(x))
#define MULTU67_LH(lo, hi, x) \
    __asm__ volatile("multu %2, %2\n\tnop\n\tnop\n\tmflo %0\n\tmfhi %1" \
                     : "=r"(lo), "=r"(hi) \
                     : "r"(x))
extern int D_800C8D98; // a table
extern SinCos67 gSinCosTable[];
extern u16 gAcosTable[]; // an arc cosine table
int ratan2(long y, long x);
void func_8009793C(void);
// A script's value or operation (8 bytes): the value or its address, the
// operation, the value's kind (1 a function, 2 a variable's address, 3 and
// 4 a constant)
struct Ent67 {
    int m_00;
    u16 m_04;
    u16 m_06;
    Ent67() {
        m_00 = 0;
        m_04 = 0;
        m_06 = 0;
    }
    ~Ent67() {
    }
};
// A variable's slot (8 bytes): set once written
struct Slot67 {
    int m_00;
    int m_04;
};
// The script's variables: their values and slots
struct Vars67 {
    int *m_00;
    Slot67 *m_04;
    u8 m_08[0xC];
    int m_14; // how many
};
// A function called by a script
struct Fn67 {
    u8 m_00[0x20];
    int (*m_20)(int a, int *args, int n);
    int m_24;
    int m_28; // its arguments
};
// A script: its operations and variables
struct Script67 {
    Ent67 *m_00;
    int m_04; // the error
    int m_08; // how many operations
    Vars67 *m_0C;
};
int func_80097128(Script67 *s);
// Codegen: MatLookAt and MatLookAlong match only with these declared void
// (their results unused; vecmath.h has them returning d)
void VecCrossV(Vector3 *d, Vector3 *a, Vector3 *b) asm("VecCross");
void VecShrToV(Vector3 *d, Vector3 *s, int k) asm("VecShrTo");
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) asm("VecSubTo");
}

static inline void SetVec67(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void VecCopyL67(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// The variable slot of an address, or 0
static inline Slot67 *Slot67Of(Vars67 *v, int *p) {
    Slot67 *r = 0;

    if (p >= v->m_00 && p < v->m_00 + v->m_14) {
        r = &v->m_04[p - v->m_00];
    }
    return r;
}

int func_80097128(Script67 *s) {
    int vals[256];
    int n = 0;
    Ent67 ents[256];
    int i;
    int v;
    u16 t;
    int k;

    for (i = 0; i < s->m_08; i++) {
        if (s->m_00[i].m_04 != 0 && s->m_00[i].m_04 != 18) {
            if (ents[n - 1].m_06 == 2) {
                Slot67 *sl = Slot67Of(s->m_0C, (int *)ents[n - 1].m_00);

                if (sl && !sl->m_04) {
                    goto unset;
                }
            }
            if ((u32)(s->m_00[i].m_04 - 2) >= 2 && ents[n - 2].m_06 == 2) {
                Slot67 *sl = Slot67Of(s->m_0C, (int *)ents[n - 2].m_00);

                if (sl && !sl->m_04) {
                    goto unset;
                }
            }
        }
        switch (s->m_00[i].m_04) {
        case 0:
            switch (s->m_00[i].m_06) {
            case 2:
                v = *(int *)s->m_00[i].m_00;
                break;
            case 3:
            case 4:
                v = s->m_00[i].m_00;
                break;
            }
            vals[n] = v;
            ents[n] = s->m_00[i];
            n++;
            break;
        case 17:
            vals[n - 1] = *(int *)vals[n - 1];
            break;
        case 1:
            if (s->m_00[i].m_06 == 1) {
                Fn67 *f = (Fn67 *)s->m_00[i].m_00;
                int r = f->m_20(f->m_24, (int *)((n << 2) + (int)vals), f->m_28);
                int k;

                vals[n - ((Fn67 *)s->m_00[i].m_00)->m_28] = r;
                k = n + 1;
                n = k - ((Fn67 *)s->m_00[i].m_00)->m_28;
            }
            break;
        case 18:
            k = ents[0].m_06;
            if (k == 3) {
                ents[0].m_00 = vals[n - 2];
            }
            t = k;
            if (t == 2) {
                goto set;
            }
            if (t == 3) {
            set:
                int x = vals[n - 1];
                Slot67 *sl;

                ents[0].m_04 = 0;
                switch (ents[0].m_06) {
                case 2:
                case 3:
                    *(int *)ents[0].m_00 = x;
                    break;
                case 4:
                    ents[0].m_00 = x;
                    break;
                }
                sl = Slot67Of(s->m_0C, (int *)ents[0].m_00);
                if (sl) {
                    sl->m_04 = 1;
                }
                return *(int *)ents[0].m_00;
            }
            s->m_04 = 3;
            return 0;
        case 8:
            vals[n - 2] = vals[n - 2] + vals[n - 1];
            n--;
            break;
        case 7:
            vals[n - 2] = vals[n - 2] - vals[n - 1];
            n--;
            break;
        case 4:
            vals[n - 2] = vals[n - 2] * vals[n - 1];
            n--;
            break;
        case 5:
            if (!vals[n - 1]) {
                vals[n - 2] = 0;
            } else {
                vals[n - 2] = vals[n - 2] / vals[n - 1];
            }
            n--;
            break;
        case 6:
            vals[n - 2] = vals[n - 2] % vals[n - 1];
            n--;
            break;
        case 14:
            vals[n - 2] = vals[n - 2] == vals[n - 1];
            n--;
            break;
        case 13:
            vals[n - 2] = vals[n - 2] != vals[n - 1];
            n--;
            break;
        case 15:
            vals[n - 2] = vals[n - 2] && vals[n - 1];
            n--;
            break;
        case 16:
            vals[n - 2] = vals[n - 2] || vals[n - 1];
            n--;
            break;
        case 3:
            if (vals[n - 1]) {
                vals[n - 1] = 0;
            } else {
                vals[n - 1] = 1;
            }
            break;
        case 2:
            vals[n - 1] = -vals[n - 1];
            break;
        case 9:
            vals[n - 2] = vals[n - 2] < vals[n - 1];
            n--;
            break;
        case 10:
            vals[n - 2] = vals[n - 2] > vals[n - 1];
            n--;
            break;
        case 11:
            vals[n - 2] = vals[n - 2] <= vals[n - 1];
            n--;
            break;
        case 12:
            vals[n - 2] = vals[n - 2] >= vals[n - 1];
            n--;
            break;
        }
    }
    return vals[0];
unset:
    s->m_04 = 4;
    return 0;
}

void func_8009793C(void) {
}

/* A 64-bit value (lo, hi) divided by a 32-bit one, 16 bits at a time: the
 * divisor rounded up to its top half for the estimates, the estimate's
 * product taken off in 64 bits. */
int MathDiv64(u32 lo, u32 hi, u32 d) {
    int n = 2;
    u32 dh = (d >> 16) + ((d & 0xFFFF) != 0);
    u32 q = 0;

    while (!(hi >> 16) && n) {
        hi = (hi << 16) | (lo >> 16);
        lo <<= 16;
        n--;
    }
    while (n || hi >= d) {
        if (hi >= d) {
            u32 x;

            DIVU67(hi, d);
            MFLO67(x);
            q += x;
            MFHI67(hi);
            if (n) {
                if (!(hi >> 16)) {
                    hi = (hi << 16) | (lo >> 16);
                    lo <<= 16;
                    n--;
                }
                q <<= 16;
            }
        } else {
            u32 t;
            u32 pl, ph;
            int s;

            DIVU67(hi, dh);
            MFLO67(t);
            MULTU67(t << 16, d);
            q += t;
            MFLO67(pl);
            MFHI67(ph);
            hi -= ph;
            hi -= lo < pl;
            lo -= pl;
            s = 0;
            if (!(hi >> 16) && n) {
                hi = (hi << 16) | (lo >> 16);
                lo <<= 16;
                n--;
                s = 1;
            }
            if (s && n && hi < d) {
                q <<= 16;
            }
        }
    }
    return q;
}

/* (a << s) / b through a 64-bit division. The magnitude is shifted in place
 * after the high word is taken: the high word is computed first and the low
 * one goes straight into the argument register. */
int MathShlDiv(int a, int s, int b) {
    int nb = b >> 31;
    int na;
    int r;

    if (nb) {
        b = -b;
    }
    na = a >> 31;
    if (na) {
        a = -a;
    }
    {
        u32 hi = (u32)a >> (32 - s);

        a <<= s;
        r = MathDiv64(a, hi, b);
    }
    if (na != nb) {
        r = -r;
    }
    return r;
}

/* A square root, rounded, by pairs of bits from the GTE's leading zeros. */
int MathSqrt(int x) {
    u32 v;
    u32 r;
    u32 rem;
    int n;

    if ((u32)x < 2) {
        return x;
    }
    v = x;
    r = 0;
    rem = 0;
    n = 15;
    if (x >= 0) {
        int z;
        GTE_LZC(z, x);
        z /= 2;
        n -= z;
        v = x << (z * 2);
    }
    do {
        u32 t;
        rem = (rem << 2) | (v >> 30);
        r <<= 1;
        t = (r << 1) + 1;
        v <<= 2;
        if (rem >= t) {
            r++;
            rem -= t;
        }
    } while (--n != -1);
    if (x - r * r >= r - 1) {
        r++;
    }
    return r;
}

/* A 64-bit value's square root (lo, hi), rounded, two bits a pass from the
 * GTE's leading zeros: 30 passes on a 32-bit remainder, then two on 64. */
int MathSqrt64(u32 lo, u32 hi) {
    u32 xl;
    u32 xh;
    u32 rh;
    u32 rl;
    u32 r;
    int n;

    if (lo < 2 && !hi) {
        return lo;
    }
    xl = lo;
    xh = hi;
    rh = 0;
    rl = 0;
    r = 0;
    n = 29;
    if ((int)xh >= 0) {
        int z;

        GTE_LZC(z, xh);
        z /= 2;
        n -= z;
        xh = (xh << (z * 2)) | (xl >> (32 - z * 2));
        xl <<= z * 2;
    }
    do {
        u32 t;

        rl = (rl << 2) | (xh >> 30);
        xh = (xh << 2) | (xl >> 30);
        r <<= 1;
        t = (r << 1) + 1;
        xl <<= 2;
        if (rl >= t) {
            r++;
            rl -= t;
        }
    } while (--n != -1);
    n = 1;
    do {
        u32 tl, th, s;

        rh = (rh << 2) | (rl >> 30);
        rl = (rl << 2) | (xh >> 30);
        r <<= 1;
        s = r << 1;
        th = s < r;
        tl = s + 1;
        th += tl < s;
        xh <<= 2;
        if (rh != th ? rh >= th : rl >= tl) {
            r++;
            rh -= th;
            rh -= rl < tl;
            rl -= tl;
        }
    } while (--n != -1);
    if (r != (u32)-1) {
        u32 m = r - 1;

        MULTU67_LH(xl, xh, r);
        xh = hi - xh;
        xh -= lo < xl;
        xl = lo - xl;
        if (xh || xl >= m) {
            r++;
        }
    }
    return r;
}

/* A matrix looking from a to b, y up. */
MATRIX *MatLookAt(MATRIX *m, Vector3 *a, Vector3 *b) {
    Vector3 z;
    Vector3 x;
    Vector3 y;
    Vector3 d;
    Vector3 up;

    VecSubToV(&d, b, a);
    VecCopyL67(&z, &d);
    VecNormalize(&z);
    SetVec67(&up, 0, 0x1000, 0);
    VecCrossV(&d, &up, &z);
    VecCopyL67(&x, &d);
    VecNormalize(&x);
    VecCrossV(&d, &z, &x);
    VecCopyL67(&y, &d);
    VecNormalize(&y);
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    m->m[0][0] = x.vx;
    m->m[1][0] = x.vy;
    m->m[2][0] = x.vz;
    m->m[0][1] = y.vx;
    m->m[1][1] = y.vy;
    m->m[2][1] = y.vz;
    m->m[0][2] = z.vx;
    m->m[1][2] = z.vy;
    m->m[2][2] = z.vz;
    return m;
}

// A signed multiply and its low word, each its own statement (as DIVU67)
#define MULT67(a, b) __asm__ volatile("mult\t%0, %1" : : "r"(a), "r"(b))
// IR times IR0 (gpf 1) and the outer product of the rotation's diagonal and
// IR (op 1), with their nops
#define GTE_GPF67() __asm__ volatile("nop\n\tnop\n\t.word 0x4B98003D")
#define GTE_OP67() __asm__ volatile("nop\n\tnop\n\t.word 0x4B78000C")

/* The rotation matrix from three angles (4096 a turn), its products of sines
 * and cosines through the GTE's gpf and op and the multiplier. */
void MatRotation(MATRIX *m, int ax, int ay, int az) {
    int r4;
    int r5;
    SinCos67 *t = gSinCosTable;
    SinCos67 *e;
    int sx, cx, sy, cy, sz, cz;
    int v, w;
    u32 p;

    e = &t[ax & 0xFFF];
    cx = e->c;
    sx = e->s;
    e = &t[ay & 0xFFF];
    cy = e->c;
    sy = e->s;
    e = &t[az & 0xFFF];
    cz = e->c;
    sz = e->s;
    MULT67(sx, sy);
    GTE_MTC2(cy, 8);
    GTE_MTC2(cz, 9);
    GTE_MTC2(-sz, 10);
    GTE_MTC2(-sx, 11);
    GTE_GPF67();
    m->m[0][2] = sy;
    GTE_MFC2(r4, 9);
    GTE_MFC2(r5, 10);
    GTE_MFC2(w, 11);
    MFLO67(p);
    v = p >> 12;
    GTE_MTC2(cx, 9);
    MULT67(cx, sy);
    GTE_MTC2(-v, 10);
    GTE_MTC2(sz, 11);
    GTE_CTC2(v, 0);
    GTE_CTC2(cx, 2);
    GTE_CTC2(cz, 4);
    GTE_OP67();
    m->m[0][0] = r4;
    m->m[0][1] = r5;
    m->m[1][2] = w;
    GTE_MFC2(r4, 9);
    GTE_MFC2(r5, 10);
    MFLO67(p);
    v = p >> 12;
    GTE_MTC2(sx, 9);
    MULT67(cx, cy);
    GTE_MTC2(v, 10);
    GTE_MTC2(sz, 11);
    GTE_CTC2(-v, 0);
    GTE_CTC2(sx, 2);
    GTE_OP67();
    m->m[1][0] = r4;
    m->m[1][1] = r5;
    GTE_MFC2(r4, 9);
    GTE_MFC2(r5, 10);
    m->m[2][0] = r4;
    m->m[2][1] = r5;
    MFLO67(p);
    m->m[2][2] = p >> 12;
}

/* The rotation matrix from a vector of three angles, the products in the
 * other order of axes from MatRotation's. */
void MatRotationV(MATRIX *m, SVECTOR *r) {
    int r4;
    int r5;
    SinCos67 *t = gSinCosTable;
    SinCos67 *e;
    int sx, cx, sy, cy, sz, cz;
    int x, y;
    int v, w;
    u32 p;

    x = r->vx;
    y = r->vy;
    e = &t[x & 0xFFF];
    cx = e->c;
    sx = e->s;
    e = &t[y & 0xFFF];
    cy = e->c;
    sy = e->s;
    x = r->vz;
    e = &t[x & 0xFFF];
    cz = e->c;
    sz = e->s;
    MULT67(sx, sy);
    GTE_MTC2(cx, 8);
    GTE_MTC2(sy, 9);
    GTE_MTC2(sz, 10);
    GTE_MTC2(cz, 11);
    GTE_GPF67();
    m->m[1][2] = -sx;
    GTE_MFC2(r4, 9);
    GTE_MFC2(r5, 10);
    GTE_MFC2(w, 11);
    MFLO67(p);
    v = p >> 12;
    GTE_MTC2(cz, 9);
    MULT67(cy, sx);
    GTE_MTC2(-sz, 10);
    GTE_MTC2(cy, 11);
    GTE_CTC2(sz, 0);
    GTE_CTC2(cz, 2);
    GTE_CTC2(v, 4);
    GTE_OP67();
    m->m[0][2] = r4;
    m->m[1][0] = r5;
    m->m[1][1] = w;
    GTE_MFC2(r4, 9);
    GTE_MFC2(r5, 10);
    MFLO67(p);
    v = p >> 12;
    GTE_MTC2(v, 9);
    MULT67(cx, cy);
    GTE_MTC2(sy, 10);
    GTE_MTC2(sz, 11);
    GTE_CTC2(-sy, 0);
    GTE_CTC2(v, 2);
    GTE_CTC2(cz, 4);
    GTE_OP67();
    m->m[0][0] = r4;
    m->m[0][1] = r5;
    GTE_MFC2(r4, 9);
    GTE_MFC2(r5, 10);
    m->m[2][0] = r4;
    m->m[2][1] = r5;
    MFLO67(p);
    m->m[2][2] = p >> 12;
}

/* d = s's transpose, its translation copied. */
void MatTranspose(MATRIX *d, MATRIX *s) {
    short a;
    short b;
    short c;
    int x;
    int y;
    int z;

    a = s->m[0][0];
    b = s->m[1][0];
    c = s->m[2][0];
    d->m[0][0] = a;
    d->m[0][1] = b;
    d->m[0][2] = c;
    a = s->m[0][1];
    b = s->m[1][1];
    c = s->m[2][1];
    d->m[1][0] = a;
    d->m[1][1] = b;
    d->m[1][2] = c;
    a = s->m[0][2];
    b = s->m[1][2];
    c = s->m[2][2];
    d->m[2][0] = a;
    d->m[2][1] = b;
    d->m[2][2] = c;
    x = s->t[0];
    y = s->t[1];
    z = s->t[2];
    d->t[0] = x;
    d->t[1] = y;
    d->t[2] = z;
}

// d = -s, all three loads first
static inline void VecNegL67(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = -x;
    d->vy = -y;
    d->vz = -z;
}

/* m inverted in place: transposed, its translation through it and negated. */
void MatInvert(MATRIX *m) {
    Vector3 v;
    short t;

    t = m->m[0][1];
    m->m[0][1] = m->m[1][0];
    m->m[1][0] = t;
    t = m->m[0][2];
    m->m[0][2] = m->m[2][0];
    m->m[2][0] = t;
    t = m->m[1][2];
    m->m[1][2] = m->m[2][1];
    m->m[2][1] = t;
    VecRotate(m, (Vector3 *)m->t, &v);
    {
        int x = v.vx;
        int y = v.vy;
        int z = v.vz;

        x = -x;
        y = -y;
        z = -z;
        m->t[0] = x;
        m->t[1] = y;
        m->t[2] = z;
    }
}

/* d = s inverted. */
MATRIX *MatInverse(MATRIX *d, MATRIX *s) {
    Vector3 *t = (Vector3 *)d->t;
    short a;
    short b;
    short c;

    a = s->m[0][0];
    b = s->m[1][0];
    c = s->m[2][0];
    d->m[0][0] = a;
    d->m[0][1] = b;
    d->m[0][2] = c;
    a = s->m[0][1];
    b = s->m[1][1];
    c = s->m[2][1];
    d->m[1][0] = a;
    d->m[1][1] = b;
    d->m[1][2] = c;
    a = s->m[0][2];
    b = s->m[1][2];
    c = s->m[2][2];
    d->m[2][0] = a;
    d->m[2][1] = b;
    d->m[2][2] = c;
    VecRotate(d, (Vector3 *)s->t, t);
    VecNegL67(t, t);
    return d;
}

/* A matrix looking along s's third column, y up. */
MATRIX *MatLookAlong(MATRIX *m, MATRIX *s) {
    Vector3 up;
    Vector3 fwd;
    Vector3 side;
    Vector3 u;
    Vector3 t;
    Vector3 *pu;

    SetVec67(&up, 0, 0x1000, 0);
    fwd.vx = s->m[2][0];
    fwd.vy = s->m[2][1];
    fwd.vz = s->m[2][2];
    VecCrossV(&side, &up, &fwd);
    VecNormalize(&side);
    pu = &u;
    VecCrossV(&t, &fwd, &side);
    VecShrToV(pu, &t, 12);
    VecCopyL67(&up, &u);
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    m->m[0][0] = side.vx;
    m->m[1][0] = side.vy;
    m->m[2][0] = side.vz;
    m->m[0][1] = up.vx;
    m->m[1][1] = up.vy;
    m->m[2][1] = up.vz;
    m->m[0][2] = fwd.vx;
    m->m[1][2] = fwd.vy;
    m->m[2][2] = fwd.vz;
    return m;
}

/* A rotation about y from s's direction (x and z of its third column), its length approximated. */
MATRIX *MatRotationY(MATRIX *m, MATRIX *s) {
    int x = s->m[0][2];
    int z = s->m[2][2];
    int ax = x < 0 ? -x : x;
    int az = z < 0 ? -z : z;
    int mx = az;

    if (az < ax) {
        mx = ax;
    }
    mx = 0x1000000 / ((ax + az + mx * 2) / 3);
    m->m[1][0] = 0;
    m->m[0][1] = 0;
    m->m[2][1] = 0;
    m->m[1][2] = 0;
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    m->m[1][1] = 0x1000;
    x = x * mx >> 12;
    m->m[2][0] = -x;
    m->m[0][2] = x;
    z = z * mx >> 12;
    m->m[0][0] = z;
    m->m[2][2] = z;
    return m;
}

/* The angles of a rotation matrix. */
SVECTOR *MatAngles(MATRIX *m, SVECTOR *r) {
    r->vx = 0x400 - gAcosTable[(0x1000 - m->m[1][2]) >> 1];
    r->vy = ratan2(m->m[0][2], m->m[2][2]);
    r->vz = ratan2(m->m[1][0], m->m[1][1]);
    return r;
}

/* The angles of a rotation matrix, the other way (through the cosine of y). */
SVECTOR *func_800984A0(MATRIX *m, SVECTOR *r) {
    int a = m->m[0][2];
    int c = MathSqrt(0x1000000 - a * a);
    int y;
    int x;

    if (c > 0) {
        int w;

        r->vy = ratan2(a, c);
        w = (m->m[2][2] << 12) / c;
        r->vx = ratan2(-(m->m[1][2] << 12) / c, w);
        x = (m->m[0][0] << 12) / c;
        y = -(m->m[0][1] << 12) / c;
    } else {
        r->vy = a >= 0 ? 0x400 : -0x400;
        r->vx = 0;
        x = m->m[1][1];
        y = m->m[1][0];
    }
    r->vz = ratan2(y, x);
    return r;
}

// The rotation matrix times IR, unshifted, with the two nops before it (mvmva
// 0, 0, 3, 3, 0); times IR, V0 and V1, shifted, without them (mvmva 1, 0, 3,
// 3, 0; 1, 0, 0, 3, 0; 1, 0, 1, 3, 0)
#define GTE_RTIR_SF0() __asm__ volatile("nop\n\tnop\n\t.word 0x4A41E012")
#define GTE_RTIR_N() __asm__ volatile(".word 0x4A49E012")
#define GTE_RTV0_N() __asm__ volatile(".word 0x4A486012")
#define GTE_RTV1_N() __asm__ volatile(".word 0x4A48E012")
// The rotation matrix from m's first 5 words, through two registers GCC picks
// (the second listed first: $v0 and $v1 in VecRotate)
#define GTE_SET_ROT_R(m) \
    do { \
        int r0_, r1_; \
        __asm__ volatile("lw %1, 0(%2)\n\tlw %0, 4(%2)\n\t" \
                         "ctc2 %1, $0\n\tctc2 %0, $1\n\t" \
                         "lw %1, 8(%2)\n\tlw %0, 12(%2)\n\tctc2 %1, $2\n\t" \
                         "lw %1, 16(%2)\n\tctc2 %0, $3\n\tctc2 %1, $4" \
                         : "=&r"(r1_), "=&r"(r0_) \
                         : "r"(m)); \
    } while (0)

/* The GTE's rotation matrix times n, into out: n's columns through IR, V0 and
 * V1 in turn, the products' columns packed back into rows. Returns out. */
static inline MATRIX *MulRotM67(MATRIX *n, MATRIX *out) {
    int *s = (int *)n;
    int *d = (int *)out;
    int x, y, z, u, p, q;

    x = s[0];
    y = s[1];
    z = s[3];
    GTE_MTC2(x, 9);
    GTE_MTC2(y >> 16, 10);
    GTE_MTC2(z, 11);
    x = (u32)x >> 16;
    z = (u32)z >> 16;
    GTE_RTIR_N();
    u = s[2];
    GTE_MTC2(z, 1);
    x |= u << 16;
    GTE_MTC2(x, 0);
    GTE_MFC2(x, 9);
    GTE_MFC2(z, 10);
    GTE_MFC2(p, 11);
    GTE_RTV0_N();
    u = (y & 0xFFFF) | (u & 0xFFFF0000);
    GTE_MTC2(u, 2);
    GTE_LWC2(3, 16, s);
    GTE_MFC2(y, 9);
    GTE_MFC2(u, 10);
    GTE_MFC2(q, 11);
    GTE_RTV1_N();
    d[0] = (x & 0xFFFF) | (y << 16);
    d[3] = (p & 0xFFFF) | (q << 16);
    GTE_MFC2(x, 9);
    GTE_MFC2(y, 10);
    d[1] = (x & 0xFFFF) | (z << 16);
    d[2] = (u & 0xFFFF) | (y << 16);
    GTE_SWC2(11, 16, d);
    return out;
}

/* The GTE's rotation matrix times n. */
MATRIX *MatMulGte(MATRIX *n, MATRIX *out) {
    return MulRotM67(n, out);
}

// The rotation matrix from m's first 5 words, through $v1 and $a2
#define GTE_SET_ROT_VA2(m) \
    __asm__ volatile("lw $3, 0(%0)\n\tlw $6, 4(%0)\n\t" \
                     "ctc2 $3, $0\n\tctc2 $6, $1\n\t" \
                     "lw $3, 8(%0)\n\tlw $6, 12(%0)\n\tctc2 $3, $2\n\t" \
                     "lw $3, 16(%0)\n\tctc2 $6, $3\n\tctc2 $3, $4" \
                     : \
                     : "r"(m) \
                     : "$3", "$6")

/* m times n (m set as the GTE's rotation matrix): MulRotM67's steps, written
 * out. The matrix goes through $v1 and $a2 (GTE_SET_ROT_R picked $a3);
 * through MulRotM67, two of n's words swap $t0 and $t1. */
MATRIX *MatMul(MATRIX *m, MATRIX *n, MATRIX *out) {
    int *s = (int *)n;
    int *d = (int *)out;
    int *e;
    int x, y, z, u, p, q;

    GTE_SET_ROT_VA2(m);
    x = s[0];
    y = s[1];
    z = s[3];
    GTE_MTC2(x, 9);
    GTE_MTC2(y >> 16, 10);
    GTE_MTC2(z, 11);
    x = (u32)x >> 16;
    z = (u32)z >> 16;
    GTE_RTIR_N();
    u = s[2];
    GTE_MTC2(z, 1);
    x |= u << 16;
    GTE_MTC2(x, 0);
    GTE_MFC2(x, 9);
    GTE_MFC2(z, 10);
    GTE_MFC2(p, 11);
    GTE_RTV0_N();
    u = (y & 0xFFFF) | (u & 0xFFFF0000);
    GTE_MTC2(u, 2);
    GTE_LWC2(3, 16, s);
    GTE_MFC2(y, 9);
    GTE_MFC2(u, 10);
    GTE_MFC2(q, 11);
    GTE_RTV1_N();
    d[0] = (x & 0xFFFF) | (y << 16);
    d[3] = (p & 0xFFFF) | (q << 16);
    e = d;
    GTE_MFC2(x, 9);
    GTE_MFC2(y, 10);
    d[1] = (x & 0xFFFF) | (z << 16);
    d[2] = (u & 0xFFFF) | (y << 16);
    GTE_SWC2(11, 16, e);
    return out;
}

/* A vector through the rotation matrix at full precision: each component's
 * top bits (x >> 15, the sign kept apart) through IR unshifted, its low 15
 * bits through V0, then the two added. Returns out. */
static inline Vector3 *MulRot67(Vector3 *v, Vector3 *out) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;
    int hx, hy, hz;

    if (x < 0) {
        x = -x;
        hx = -(x >> 15);
        x = -(x & 0x7FFF);
    } else {
        hx = x >> 15;
        x &= 0x7FFF;
    }
    if (y < 0) {
        y = -y;
        hy = -(y >> 15);
        y = -(y & 0x7FFF);
    } else {
        hy = y >> 15;
        y &= 0x7FFF;
    }
    if (z < 0) {
        z = -z;
        hz = -(z >> 15);
        z = -(z & 0x7FFF);
    } else {
        hz = z >> 15;
        z &= 0x7FFF;
    }
    GTE_MTC2(hx, 9);
    GTE_MTC2(hy, 10);
    GTE_MTC2(hz, 11);
    GTE_RTIR_SF0();
    GTE_MTC2((x & 0xFFFF) | (y << 16), 0);
    GTE_MTC2(z, 1);
    GTE_MFC2(hx, 25);
    GTE_MFC2(hy, 26);
    GTE_MFC2(hz, 27);
    GTE_RTV0_N();
    hx <<= 3;
    hy <<= 3;
    hz <<= 3;
    GTE_MFC2(x, 25);
    GTE_MFC2(y, 26);
    GTE_MFC2(z, 27);
    x += hx;
    y += hy;
    z += hz;
    out->vx = x;
    out->vy = y;
    out->vz = z;
    return out;
}

/* v through m's rotation (the GTE's rotation matrix set from it). */
Vector3 *VecRotate(MATRIX *m, Vector3 *v, Vector3 *out) {
    GTE_SET_ROT_R(m);
    return MulRot67(v, out);
}

/* v through the GTE's rotation matrix. */
Vector3 *VecRotateGte(Vector3 *v, Vector3 *out) {
    return MulRot67(v, out);
}

/* The rotation by a about axis v (4.12): v times the sine of half a, the
 * cosine of half a in w. */
Quaternion *QuatFromAxis(Quaternion *d, Vector3 *v, int a) {
    int sn = gSinCosTable[(a >> 1) & 0xFFF].s;

    d->x = v->vx * sn >> 12;
    d->y = v->vy * sn >> 12;
    d->z = v->vz * sn >> 12;
    d->w = gSinCosTable[(a >> 1) & 0xFFF].c;
    return d;
}

/* Vector v turned by quaternion q into o (o's old value used for its dot
 * product with q's axis), in 4.12. */
void QuatRotate(Quaternion *q, Vector3 *o, Vector3 *v) {
    int s = (q->w * q->w - q->x * q->x - q->y * q->y - q->z * q->z) << 4 >> 16;
    int d = (q->x * o->vx + q->y * o->vy + q->z * o->vz) << 4 >> 16;

    o->vx = (s * v->vx + 2 * (q->x * d) +
             (((q->w * q->y) >> 11) * v->vz - ((q->w * q->z) >> 11) * v->vy)) >>
            12;
    o->vy = (s * v->vy + 2 * (q->y * d) +
             (((q->w * q->z) >> 11) * v->vx - ((q->w * q->x) >> 11) * v->vz)) >>
            12;
    o->vz = (s * v->vz + 2 * (q->z * d) +
             (((q->w * q->x) >> 11) * v->vy - ((q->w * q->y) >> 11) * v->vx)) >>
            12;
}

#ifdef NON_MATCHING
// Registers and the stores' order (the same products and sums): 30 off
// aligned, from 46 (greedy tools/sweep.py passes: four swaps and three dos)
/* A rotation matrix from a quaternion. */
void QuatMatrix(Quaternion *q, MATRIX *m) {
    int y = q->y;
    int z = q->z;
    int x = q->x;
    int w = q->w;
    int yy = y * y;
    int zz = z * z;
    int xy = x * y;
    int wz = w * z;
    int xz = x * z;
    int wy = w * y;
    int xx = x * x;
    int yz;
    int wx;

    do {
        m->t[0] = 0;
    } while (0);
    do {
        m->t[1] = 0;
    } while (0);
    m->t[2] = 0;
    wx = w * x;
    yz = y * z;
    m->m[1][0] = (xy + wz) >> 11;
    m->m[0][2] = (xz + wy) >> 11;
    m->m[0][1] = (xy - wz) >> 11;
    m->m[0][0] = 0x1000 - ((yy + zz) >> 11);
    m->m[1][1] = 0x1000 - ((xx + zz) >> 11);
    m->m[2][0] = (xz - wy) >> 11;
    m->m[2][2] = 0x1000 - ((xx + yy) >> 11);
    // (in do { } while (0), a sweep's find)
    do {
        m->m[1][2] = (yz - wx) >> 11;
    } while (0);
    m->m[2][1] = (yz + wx) >> 11;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_67", QuatMatrix);
#endif

int func_80098CE4(void) {
    return D_800D6124.m_t + 0x12345678;
}

void RandSeed(int i, int v) {
    *(int *)((u8 *)&D_800C8D98 + (i << 2)) = v;
}

/* Slot i's next random number (Park and Miller's, by Schrage's method), 0 to 0x7FFF. */
int Rand(int i) {
    int *p = (int *)((u8 *)&D_800C8D98 + (i << 2));
    int s = *p;
    int hi;
    int lo;
    int r;

    if (!s) {
        s = *p = (i << 16) + i;
    }
    hi = (s >> 16) * 16807;
    lo = (s & 0xFFFF) * 16807;
    r = lo + ((hi & 0x7FFF) << 16) + (hi >> 15);
    *p = r;
    if (r < 0) {
        r += 0x80000001;
    }
    *p = r;
    if (r > 0x7FFF) {
        r &= 0x7FFF;
    }
    return r;
}

/* a = the smaller of a and b, by component. */
void VecMin(Vector3 *a, Vector3 *b) {
    a->vx = MIN67(a->vx, b->vx);
    a->vy = MIN67(a->vy, b->vy);
    a->vz = MIN67(a->vz, b->vz);
}

/* a = the larger of a and b, by component. */
void VecMax(Vector3 *a, Vector3 *b) {
    a->vx = MAX67(a->vx, b->vx);
    a->vy = MAX67(a->vy, b->vy);
    a->vz = MAX67(a->vz, b->vz);
}

/* v scaled to a length of 4096. */
void VecNormalize(Vector3 *v) {
    int len = VecLength(v);

    if (len) {
        int l = (u32)len >> 12;
        int r;

        if (0x3FFFF >= ABS67(v->vx)) {
            r = (v->vx << 12) / len;
        } else {
            r = v->vx / l;
        }
        v->vx = r;
        if (0x3FFFF >= ABS67(v->vy)) {
            r = (v->vy << 12) / len;
        } else {
            r = v->vy / l;
        }
        v->vy = r;
        if (0x3FFFF >= ABS67(v->vz)) {
            r = (v->vz << 12) / len;
        } else {
            r = v->vz / l;
        }
        v->vz = r;
    }
}

// As chunk_68's VecSetLength64 (the same code). The original loads each
// component into one register and copies it into another ($a1, which it is
// used from), the abs taken in the load's register: the next component read
// before the previous one's store into a variable of its own, copied into t
// and its abs back into that variable (a, b, c). The halving into the
// function's r, b and a keeps z's copy, and the call's result through a (r =
// a = ...) keeps x's.
/* v scaled to a length of 1 << s. */
void VecSetLength(Vector3 *v, int s) {
    int len = VecLength(v);
    int lim;
    int t, r, a, b, c;

    if (len < 0) {
        len = (u32)len >> 1;
        r = v->vx >> 1;
        b = v->vy >> 1;
        a = v->vz >> 1;
        v->vx = r;
        v->vy = b;
        v->vz = a;
    }
    if (len) {
        lim = 1 << (30 - s);
        a = v->vx;
        t = a;
        a = ABS67(t);
        if (a < lim) {
            r = (t << s) / len;
        } else {
            r = a = MathShlDiv(t, s, len);
        }
        b = v->vy;
        v->vx = r;
        t = b;
        b = ABS67(t);
        if (b < lim) {
            r = (t << s) / len;
        } else {
            r = a = MathShlDiv(t, s, len);
        }
        c = v->vz;
        v->vy = r;
        t = c;
        c = ABS67(t);
        if (c < lim) {
            r = (t << s) / len;
        } else {
            r = a = MathShlDiv(t, s, len);
        }
        v->vz = r;
    }
}
