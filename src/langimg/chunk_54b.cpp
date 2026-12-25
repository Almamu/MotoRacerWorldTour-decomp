#include "common.h"
#include "psyq.h"
#include "gte.h"

/* The game's code built with GCC 2.91.66, unsplit addresses: chunk_54 cut at
 * func_8007ED28 (docs/matching/issue-55-langimg-chunk54.md). */

extern "C" {
struct Vec54 {
    long vx, vy, vz;
};
// A texture's corners (u and v at 0 and 1, 0xA and 0xB)
struct Tex54 {
    u8 m_00, m_01;
    u8 m_02[8];
    u8 m_0A, m_0B;
};
// A sprite facing the camera: its matrix at 0x18
struct Spr54 {
    u8 m_00[0x14];
    MATRIX *m_14; // the camera's
    MATRIX m_18;
};

extern Tex54 *D_800CBCA4;
extern Vec54 D_800CBCA8;
Vec54 *func_800998D0(Vec54 *d, Vec54 *a, Vec54 *b); // a - b
void func_800990E8(Vec54 *v, int sh);
Vec54 *func_80099908(Vec54 *d, Vec54 *a, Vec54 *b); // a cross product
void func_80098E9C(Vec54 *v);
void func_80098768(MATRIX *m, Vec54 *v, Vec54 *out);
Vec54 *func_800997D0(Vec54 *v, Vec54 *a);
MATRIX *func_800985A8(MATRIX *m, MATRIX *out); // returns out

extern u8 *gPacketNext; // the end of the primitives built this frame

void func_8007ED28(MATRIX *e, Vec54 *v, SVECTOR *a, u32 *b, int n);
void func_8007F000(Spr54 *o);
void func_8007F21C(u8 *p, u32 c);
}

static inline void VecCopyL54(Vec54 *d, Vec54 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SetVec54(Vec54 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The light colour matrix, from a matrix's first 5 words (through $v0 and $v1)
#define GTE_SET_LCM_V(m) \
    __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t" \
                     "ctc2 $2, $16\n\tctc2 $3, $17\n\t" \
                     "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $18\n\t" \
                     "lw $2, 16(%0)\n\tctc2 $3, $19\n\tctc2 $2, $20" \
                     : \
                     : "r"(m) \
                     : "$2", "$3")
// cc, one nop before it
#define GTE_CC_1() __asm__ volatile("nop\n\t.word 0x4B38041C")

/* A model's vertices lit facing the camera: func_8007F000's sprite matrix (the
 * overlay's texture corners) as the light colour matrix, each vertex's packed
 * normal (three signed bytes) through cc, the colour in its pad. */
void func_8007ED28(MATRIX *e, Vec54 *v, SVECTOR *a, u32 *b, int n) {
    Tex54 *t = D_800CBCA4;
    MATRIX r;
    MATRIX m;
    Vec54 d, f, c, w;
    int du, dv, x0, x1, x2, y0, y1, y2;
    Vec54 *tp;
    MATRIX *rp;

    func_800998D0(&w, v, &D_800CBCA8);
    VecCopyL54(&c, &w);
    func_800990E8(&c, 12);
    SetVec54(&w, 0, -0x1000, 0);
    func_80099908(&d, &w, &c);
    func_80098E9C(&d);
    func_80099908(&f, &c, &d);
    m.m[0][0] = d.vx;
    m.m[0][1] = d.vy;
    m.m[0][2] = d.vz;
    m.m[1][0] = f.vx;
    m.m[1][1] = f.vy;
    m.m[1][2] = f.vz;
    m.m[2][0] = 0;
    m.m[2][1] = 0;
    m.m[2][2] = 0;
    rp = &r;
    tp = (Vec54 *)r.t;
    func_80098768(&m, (Vec54 *)e->t, tp);
    func_800997D0(tp, (Vec54 *)m.t);
    // the call in a block of its own, for the matrices' pointers' registers
    do {
        func_800985A8(e, rp);
    } while (0);
    du = t->m_0A - t->m_00;
    x0 = r.m[0][0] * du;
    x1 = r.m[0][1] * du;
    x2 = r.m[0][2] * du;
    dv = t->m_0B - t->m_01;
    y0 = r.m[1][0] * dv;
    y1 = r.m[1][1] * dv;
    y2 = r.m[1][2] * dv;
    r.m[0][0] = x0 >> 5;
    r.m[0][1] = x1 >> 5;
    r.m[0][2] = x2 >> 5;
    r.m[1][0] = y0 >> 5;
    r.m[1][1] = y1 >> 5;
    r.m[1][2] = y2 >> 5;
    {
        int u = (t->m_00 + t->m_0A) * 8;
        int w2 = (t->m_01 + t->m_0B) * 8;
        u32 k;
        int x, y, z;

        GTE_SET_LCM_V(rp);
        GTE_CTC2(u, 13);
        GTE_CTC2(w2, 14);
        GTE_CTC2(0, 15);
        GTE_MTC2(-1, 6);
        k = *b++;
        x = k << 24;
        y = (k << 16) & 0xFF000000;
        z = (k << 8) & 0xFF000000;
        x >>= 22;
        y >>= 22;
        z >>= 22;
        GTE_SET_IR(x, y, z);
        a--;
        do {
            int col;

            GTE_CC_1();
            k = *b++;
            a++;
            x = k << 24;
            y = (k << 16) & 0xFF000000;
            z = (k << 8) & 0xFF000000;
            x >>= 22;
            y >>= 22;
            z >>= 22;
            GTE_MFC2(col, 22);
            GTE_SET_IR(x, y, z);
            a->pad = col;
        } while (--n);
    }
}

void func_8007F000(Spr54 *o) {
    Tex54 *t = D_800CBCA4;

    if (t) {
        MATRIX m;
        Vec54 d, e, c, a, b;
        MATRIX *cam;
        int du, dv, x0, x1, x2, y0, y1, y2;
        Vec54 *tp;
        MATRIX *r;

        {
            int x = o->m_14->t[0];
            int y = o->m_14->t[1];
            int z = o->m_14->t[2];

            a.vx = x;
            a.vy = y;
            a.vz = z;
        }
        func_800998D0(&b, &a, &D_800CBCA8);
        VecCopyL54(&c, &b);
        func_800990E8(&c, 12);
        SetVec54(&b, 0, -0x1000, 0);
        func_80099908(&d, &b, &c);
        func_80098E9C(&d);
        func_80099908(&e, &c, &d);
        m.m[0][0] = d.vx;
        m.m[0][1] = d.vy;
        m.m[0][2] = d.vz;
        m.m[1][0] = e.vx;
        m.m[1][1] = e.vy;
        m.m[1][2] = e.vz;
        m.m[2][0] = 0;
        m.m[2][1] = 0;
        m.m[2][2] = 0;
        cam = o->m_14;
        tp = (Vec54 *)o->m_18.t;
        r = &o->m_18;
        func_80098768(&m, (Vec54 *)cam->t, tp);
        func_800997D0(tp, (Vec54 *)m.t);
        func_800985A8(cam, r);
        du = t->m_0A - t->m_00;
        x0 = o->m_18.m[0][0] * du;
        x1 = o->m_18.m[0][1] * du;
        x2 = o->m_18.m[0][2] * du;
        dv = t->m_0B - t->m_01;
        y0 = o->m_18.m[1][0] * dv;
        y1 = o->m_18.m[1][1] * dv;
        y2 = o->m_18.m[1][2] * dv;
        o->m_18.m[0][0] = x0 >> 5;
        o->m_18.m[0][1] = x1 >> 5;
        o->m_18.m[0][2] = x2 >> 5;
        o->m_18.m[1][0] = y0 >> 5;
        o->m_18.m[1][1] = y1 >> 5;
        o->m_18.m[1][2] = y2 >> 5;
        {
            int u0 = t->m_00;
            int u1 = t->m_0A;
            int v0 = t->m_01;
            int v1 = t->m_0B;

            r->t[2] = 0;
            r->t[0] = (u0 + u1) * 8;
            r->t[1] = (v0 + v1) * 8;
        }
    }
}

/* The model's colour applied to the packets drawn since prim: each packet's
 * first colour depth-cued (DPCL, IR0 0) towards it, as 15 bits. */
void func_8007F21C(u8 *prim, u32 c) {
    u8 *p = prim;
    u8 *end = gPacketNext;
    int z = 0;
    u32 k;

    GTE_MTC2(z, 8);
    {
        u32 r = (c >> 2) & 0x1F;
        u32 g = (c >> 5) & 0x3E0;

        // the last steps in a do { } while (0), as a macro's: it weighs
        // their registers for the allocator (the result in $a0, the blue
        // in the colour's own register)
        do {
            c >>= 8;
            c &= 0x7C00;
            k = r | g;
            k |= c;
        } while (0);
    }
    while (p < end) {
        int n = ((s8 *)p)[3];

        GTE_LWC2(6, 4, p);
        GTE_MTC2(k, 28);
        GTE_DPCL();
        GTE_SWC2(22, 4, p);
        p += n * 4 + 4;
    }
}
