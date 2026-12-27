#include "common.h"
#include "gte.h"
#include "langimg/vecmath.h"
#include "langimg/script.h"
#include "langimg/timer.h"
#include "match.h"
#include "psyq.h"
#include "langimg/frame.h"
#include "langimg/display.h"
#include "langimg/camera.h"
#include "mulshift.h"
#include "langimg/strutil.h"
#include "langimg/loading.h"

/* The script's evaluator, the math, matrices and vectors: the old chunk_67 (transposes, inverses,
 * angles, minima; docs/matching/issue-68-langimg-chunk67.md) and chunk_68's head, the vectors'
 * operators to SVecSubTo (docs/matching/issue-69-langimg-chunk68.md). */

extern "C" {
// A sine and cosine pair
struct SinCos67 {
    short s;
    short c;
};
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
static inline ScriptSlot *Slot67Of(ScriptVars *v, int *p) {
    ScriptSlot *r = 0;

    if (p >= v->m_values && p < v->m_values + v->m_count) {
        r = &v->m_slots[p - v->m_values];
    }
    return r;
}

int ScriptEval(Script *s) {
    int vals[256];
    int n = 0;
    ScriptOp ents[256];
    int i;
    int v;
    u16 t;
    int k;

    for (i = 0; i < s->m_08; i++) {
        if (s->m_00[i].m_04 != 0 && s->m_00[i].m_04 != 18) {
            if (ents[n - 1].m_06 == 2) {
                ScriptSlot *sl = Slot67Of(s->m_0C, (int *)ents[n - 1].m_00);

                if (sl && !sl->m_set) {
                    goto unset;
                }
            }
            if ((u32)(s->m_00[i].m_04 - 2) >= 2 && ents[n - 2].m_06 == 2) {
                ScriptSlot *sl = Slot67Of(s->m_0C, (int *)ents[n - 2].m_00);

                if (sl && !sl->m_set) {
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
                ScriptFn *f = (ScriptFn *)s->m_00[i].m_00;
                int r = f->m_fn(f->m_ctx, (int *)((n << 2) + (int)vals), f->m_argc);
                int k;

                vals[n - ((ScriptFn *)s->m_00[i].m_00)->m_argc] = r;
                k = n + 1;
                n = k - ((ScriptFn *)s->m_00[i].m_00)->m_argc;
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
                ScriptSlot *sl;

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
                    sl->m_set = 1;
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

/* The angles of a rotation matrix, as Rx Ry Rz (MatAngles' are Ry Rx Rz): y from m[0][2]
 * (its sine), x and z through its cosine. */
SVECTOR *MatAnglesXYZ(MATRIX *m, SVECTOR *r) {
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

/* A rotation matrix from a quaternion. */
void QuatMatrix(Quaternion *q, MATRIX *m) {
    int yy = q->y * q->y;
    int zz = q->z * q->z;
    int xy = q->x * q->y;
    int wz = q->w * q->z;
    int xz = q->x * q->z;
    int wy = q->w * q->y;
    int xx = q->x * q->x;
    int yz = q->y * q->z;
    int wx = q->w * q->x;

    m->m[0][0] = 0x1000 - ((yy + zz) >> 11);
    m->m[0][1] = (xy - wz) >> 11;
    m->m[0][2] = (xz + wy) >> 11;
    m->m[1][0] = (xy + wz) >> 11;
    m->m[1][1] = 0x1000 - ((xx + zz) >> 11);
    m->m[1][2] = (yz - wx) >> 11;
    m->m[2][0] = (xz - wy) >> 11;
    m->m[2][1] = (yz + wx) >> 11;
    m->m[2][2] = 0x1000 - ((xx + yy) >> 11);
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
}

int RandTimeSeed(void) {
    return gTimerNow.m_t + 0x12345678;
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

/* The table itself, this file's .data (0x800C8D98) */
int D_800C8D98_tab[9] __asm__("D_800C8D98") = {
    (int)0x89696798, (int)0xBADEBEAF, 0x39859835, 0x33243094, 0x1A3D5E7F,
    0x45F8A6C1,      0x12345678,      0x25DF9E00, 0x45AC895F,
};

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

void func_8009A0B0(Hud68 *s, Menu68 *m);
// The layouts, read as a const array (func_8009A0B0: a load sched2 may move over the stores
// before it, the mechanism of #940)

typedef void (*Cb68)(int *v, int a, Key68b *k);
Opt68 *func_800AE8A8(void);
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
