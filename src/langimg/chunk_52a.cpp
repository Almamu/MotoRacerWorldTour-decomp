#include "common.h"
#include "psyq.h"
#include "gte.h"
#include "mulshift.h"
#include "match.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/mesh.h"
#include "langimg/camera.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "langimg/ui.h"
#include "langimg/cobjet.h"
#include "langimg/frustum.h"

/* The drawing code: a model's meshes and faces drawn through the GTE, by kind of primitive. One
 * original file (docs/source_files.md), built as two objects for their flags: this one (the old
 * chunk_52a, 52b, 53 and 54, -fmove-all-movables) and chunk_54c (the rest, to its static
 * initializer). Its data is the old chunk_53's (0x800C88FC), the drawing loops by kind.
 * (docs/matching/issue-53-langimg-chunk52.md) */

extern "C" {
// The frame's globals read as arrays, for DisplayDrawArea's high halves: GCC then builds each
// one's high half in a register of its own and loads through %lo (lui, lui, lw, lw) where a
// plain global is loaded as one lw macro
extern u_long *gOtArr[] asm("gOt");
extern OtBuffer *gOtBufferArr[] asm("gOtBuffer");
// The rotation matrix, as GTE_SET_ROT but through $v0 and $v1 (chunk_56's). The do { } while (0)
// (a macro's usual wrapper) moves ModelDrawSprite's registers to the original's.
#define GTE_SET_ROT_V(m) \
    do { \
        __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t" \
                         "ctc2 $2, $0\n\tctc2 $3, $1\n\t" \
                         "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t" \
                         "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4" \
                         : \
                         : "r"(m) \
                         : "$2", "$3"); \
    } while (0)
extern MATRIX *D_800C8868; // the camera
void GteSetViewMatrix(MATRIX *m, int scale);
void ModelDrawQuad(MeshQuad *q, SVECTOR *v, u_long code);
}

// Links packet p in at ordering table entry ot (ui.h's ADD_PRIM)
#define ADD_PRIM52(ot, p) \
    { \
        u_long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    }
// Entry z of ordering table ot. Through an inline, z is computed before it's scaled (written
// out, GCC folds the -1 into the address)
static inline u_long *OtAt52(u_long *ot, int z) {
    return ot + z;
}
#define OT_LAST52 OtAt52(gOtArr[0], gOtBufferArr[0]->m_len + gOtBufferArr[0]->m_margin - 1)

// The camera times m (its translation through the camera first) as an inline taking the camera,
// with `s = &t` after it: the parameter's copy to $a0 goes in the first call's delay slot.
static inline void Comp52(MATRIX *c, MATRIX *m, MATRIX *s) {
    VecRotate(c, (Vector3 *)m->t, (Vector3 *)s->t);
    VecAdd((Vector3 *)s->t, (Vector3 *)c->t);
    MatMulGte(m, s);
}

/* The GTE's matrix: the camera's, or m's through it; the translation scaled (1.0 is 0x100000). */
void GteSetViewMatrix(MATRIX *m, int scale) {
    MATRIX t;
    MATRIX *s;
    int x;
    int y;
    int z;

    if (m) {
        Comp52(D_800C8868, m, &t);
        s = &t;
    } else {
        s = D_800C8868;
        GTE_SET_ROT_V(s);
    }
    if (scale == 0x100000) {
        x = s->t[0] >> 4;
        y = s->t[1] >> 4;
        z = s->t[2] >> 4;
    } else {
        x = MULSHIFT(s->t[0], scale, 24);
        y = MULSHIFT(s->t[1], scale, 24);
        z = MULSHIFT(s->t[2], scale, 24);
    }
    GTE_SET_TRANS(x, y, z);
}

/* A textured quad (POLY_FT4) drawn with the given colour code: its points projected, the
 * quad dropped when the GTE flags an error, linked at its average depth (biased by the
 * quad's bits 11-12, kept below the table's last five entries). */
void ModelDrawQuad(MeshQuad *q, SVECTOR *v, u_long code) {
    int mask = 0x7FC7E000;
    u_long *p = (u_long *)gPacketNext;
    u_long *ot = gOt;
    SVECTOR *v0 = &v[q->m_00 & 0xFFFF];
    SVECTOR *v1 = &v[q->m_00 >> 16];
    SVECTOR *v2 = &v[q->m_04 & 0xFFFF];
    SVECTOR *v3 = &v[q->m_04 >> 16];
    int n = gOtBuffer->m_len;
    u_long *s;
    int flags;
    int flag;
    int z;

    GTE_LWC2(0, 0, v0);
    GTE_LWC2(1, 4, v0);
    GTE_LWC2(2, 0, v1);
    GTE_LWC2(3, 4, v1);
    GTE_LWC2(4, 0, v3);
    GTE_LWC2(5, 4, v3);
    GTE_RTPT();
    flags = q->m_18;
    s = p;
    p[0] = 0x09000000;
    p[1] = code;
    GTE_CFC2(flag, 31);
    if (!(flag & mask)) {
        GTE_SWC2(12, 8, s);
        GTE_SWC2(13, 16, s);
        GTE_SWC2(14, 24, s);
        GTE_LWC2(0, 0, v2);
        GTE_LWC2(1, 4, v2);
        GTE_RTPS();
        {
            u_long a = q->m_10;
            u_long b = q->m_0C;
            u16 c = q->m_14;
            u16 d = q->m_16;

            p[5] = a;
            p[3] = b;
            ((u16 *)p)[18] = c;
            ((u16 *)p)[14] = d;
            ((u16 *)p)[11] += 0x20;
        }
        GTE_CFC2(flag, 31);
        if (!(flag & mask)) {
            int otz;
            int bias;

            GTE_SWC2(14, 32, s);
            GTE_AVSZ4();
            bias = flags << 19;
            bias &= 0xC0000000;
            bias >>= 25;
            GTE_MFC2(otz, 7);
            z = bias + otz;
            if (z >= n - 5) {
                z = n - 6;
            }
            ADD_PRIM52(ot + z, p);
            p += 10;
        }
    }
    gPacketNext = (u8 *)p;
}

// A model's shape: its points and its quad
struct Shp52 {
    u8 m_00[0x18];
    SVECTOR *m_18;
    MeshQuad *m_1C;
};
struct Mdl52 {
    u8 m_00[4];
    Shp52 *m_04;
};
extern "C" {
extern short gSinCosTable[][2]; // cosines and sines by angle (4.12)
void ModelDrawSprite_52(Mdl52 *o,
                        MATRIX *m) asm("ModelDrawSprite"); // cobjet.h's, as this part reads it
}

static inline int Sin52(int a) {
    return gSinCosTable[a][1];
}

static inline int Cos52(int a) {
    return gSinCosTable[a][0];
}

// The matrix's second row and translation scaled by the lens (chunk_51's func_8007857C)
static inline void ScaleRow52(MATRIX *m, CameraLens *l) {
    m->m[1][0] = MULSHIFT((int)m->m[1][0], l->m_40, 12);
    m->m[1][1] = MULSHIFT((int)m->m[1][1], l->m_40, 12);
    m->m[1][2] = MULSHIFT((int)m->m[1][2], l->m_40, 12);
    m->t[1] = MULSHIFT(m->t[1], l->m_40, 12);
}

// The numerator read into a local before the first shifted denominator, and the screen position
// sign-extended in a statement of its own, gave most registers (38 off before); the angle kept in
// the screen position's variable (`ofx >>= 16; sxy = ((sxy - ofx) << 2) & 0xFFF;`) its $a1, and
// MAC1-3 read and set one register at a time (GTE_MFC2 and GTE_CTC2, not GTE_GET_MAC and
// GTE_SET_TRANS) their $v1, $a0, $v0. The OPAQUE(k) before GTE_SET_ROT_VA is an insn of its own
// between the last MULSHIFT and the rotation: local alloc widens a value's life by its neighbours
// (room for sched2), and without it the MULSHIFT's unused temporary reached GTE_SET_ROT_VA's
// clobbers ($v1, $a0) and took $a3 for the original's $v1.
/* A sprite in 3D: the model's quad drawn facing the camera at m's position, turned by where it
 * lands on the screen, as bright as m faces the camera (nothing when it faces away). */
void ModelDrawSprite_52(Mdl52 *o, MATRIX *m) {
    int za, zb;
    Camera *c;
    MATRIX *ci;
    SVECTOR d;
    Vector3 n;
    Vector3 a;
    Vector3 b;
    MATRIX r;
    u8 col[4];
    int k;

    GTE_GET_ZSF(za, zb);
    c = gCamera;
    d.vx = (m->t[0] - c->m_pos.vx) >> 5;
    d.vy = (m->t[1] - c->m_pos.vy) >> 5;
    d.vz = (m->t[2] - c->m_pos.vz) >> 5;
    n.vx = d.vx;
    n.vy = d.vy;
    n.vz = d.vz;
    ci = (MATRIX *)&c->m_20;
    VecNormalize(&n);
    {
        int x = m->m[0][2];
        int y = m->m[1][2];
        int z = m->m[2][2];

        a.vx = x;
        a.vy = y;
        a.vz = z;
    }
    {
        int x = ci->m[0][2];
        int y = ci->m[1][2];
        int z = ci->m[2][2];

        b.vx = x;
        b.vy = y;
        b.vz = z;
    }
    k = ((n.vx * a.vx + n.vy * a.vy + n.vz * a.vz) >> 16) - 40;
    if (k < 0) {
        GTE_SET_ZSF(za, zb);
        return;
    }
    if (k >= 0x100) {
        k = 0xFF;
    }
    {
        CameraLens *l = gCamera->m_lens;
        int num = l->m_1C << 16;
        int h = l->m_14 << 11;
        int z3 = num / ((l->m_14 << 12) + h);
        int z4 = num / (l->m_14 << 13);
        int flag;
        int sxy, ofx;
        int x, y, z;

        GTE_CTC2(z3, 29);
        GTE_CTC2(z4, 30);
        GTE_SET_ROT_V(&gCamera->m_40);
        GTE_CTC2(0, 5);
        GTE_CTC2(0, 6);
        GTE_CTC2(0, 7);
        GTE_LWC2(0, 0, &d);
        GTE_LWC2(1, 4, &d);
        GTE_RTPS();
        GTE_CFC2(flag, 31);
        if (flag & 0x7FC7E000) {
            GTE_SET_ZSF(za, zb);
            return;
        }
        GTE_MFC2(sxy, 14);
        GTE_CFC2(ofx, 24);
        ofx >>= 16;
        sxy = (short)sxy;
        sxy = ((sxy - ofx) << 2) & 0xFFF;
        GTE_MFC2(x, 25);
        GTE_MFC2(y, 26);
        GTE_MFC2(z, 27);
        GTE_CTC2(x, 5);
        GTE_CTC2(y, 6);
        GTE_CTC2(z, 7);
        r.m[0][0] = Sin52(sxy);
        r.m[0][1] = Cos52(sxy);
        r.m[0][2] = 0;
        r.m[1][0] = Cos52(sxy);
        r.m[1][1] = -Sin52(sxy);
        r.m[1][2] = 0;
        r.m[2][0] = 0;
        r.m[2][1] = 0;
        r.m[2][2] = 0x1000;
        ScaleRow52(&r, l);
        OPAQUE(k);
        GTE_SET_ROT_VA(&r);
        {
            u8 *pc = col;
            u8 v;

            pc[3] = 0x2E;
            v = k;
            pc[0] = v;
            pc[1] = v;
            pc[2] = v;
        }
        ModelDrawQuad(o->m_04->m_1C, o->m_04->m_18, *(u_long *)col);
    }
    GTE_SET_ZSF(za, zb);
}

/* Was chunk_52b */

/* A mesh's faces drawn, one function per kind of primitive: chunk_52's mesh code built with
 * -fmove-all-movables (docs/matching/issue-53-langimg-chunk52.md) */

extern "C" {
void ModelDrawF3(MeshTri *t, SVECTOR *v, int n);
void ModelDrawF3Semi(MeshTri *t, SVECTOR *v, int n);
void ModelDrawG3(MeshTriG *t, SVECTOR *v, int n);
void ModelDrawG3Semi(MeshTriG *t, SVECTOR *v, int n);
void ModelDrawG4(MeshQuadG *t, SVECTOR *v, int n);
void ModelDrawF4(MeshQuad *t, SVECTOR *v, int n);
}

// A mesh's copies: groups of parts, each part's quad drawn at a run of positions
struct MeshInst {
    u_long *m_00;  // per group, 16 words: per part, its run's first position and (<< 16) length
    Vector3 *m_04; // the positions
    u8 m_08[2];
    u8 m_0A; // parts per group
    u8 m_0B; // groups
    u8 m_0C[4];
    u8 *m_10; // the groups' bounding spheres (16 bytes each)
};
// The mesh ModelDrawCopies draws
struct MeshCopies {
    short m_00; // its parts
    u8 m_02[0x16];
    u_long *m_18;   // each part's four points (SVECTORs)
    MeshQuad *m_1C; // each part's quad
    u8 m_20[8];
    MeshInst *m_28;
};

extern "C" {}

// rtps and mvmva (the light matrix times IR) without their nops
#define RTPS_B() __asm__ volatile(".word 0x4A180001")
#define MVMVA_LIR_B() __asm__ volatile(".word 0x4A4BE012")
// The light matrix, through $v0 and $v1, in two statements (workaround). As one asm (gte.h's
// GTE_SET_LIGHT_M) the view and r are block-local pseudos of 3 uses each, and sched1 puts r's set
// after the call's first two argument moves, so r lives two insns shorter and local alloc gives it
// $s1, the view's in the original (the regprio dumps; no order of the C changes it). Two asm
// statements give the view a fourth use, as the original's priorities need.
#define SET_LIGHT_V2(m) \
    do { \
        __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\tctc2 $2, $8\n\tctc2 $3, $9" \
                         : \
                         : "r"(m) \
                         : "$2", "$3"); \
        __asm__ volatile("lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $10\n\t" \
                         "lw $2, 16(%0)\n\tctc2 $3, $11\n\tctc2 $2, $12" \
                         : \
                         : "r"(m) \
                         : "$2", "$3"); \
    } while (0)
// The rotation matrix, through $v0 and $v1
#define SET_ROT_V(m) \
    __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t" \
                     "ctc2 $2, $0\n\tctc2 $3, $1\n\t" \
                     "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t" \
                     "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4" \
                     : \
                     : "r"(m) \
                     : "$2", "$3")

// Compiled C, not hand-written: one spill register ($s6) is GCC 2.x reload's, and the store to
// gPacketNext after the restores is sched2's. The light matrix set in two asm statements
// (SET_LIGHT_V2, a workaround: see there).
/* A mesh's copies drawn: its parts' points and quads copied to the scratchpad, the groups
 * the camera sees found, and each seen part's quad (POLY_FT4) drawn at each of its positions,
 * moved there with the GTE's translation. */
void ModelDrawCopies(int *model, MATRIX *m) {
    MeshCopies *h = (MeshCopies *)model[1];
    u_long *d;
    u_long *e = (u_long *)0x1F800000;
    u_long *s = h->m_18;
    int n = h->m_00;
    u_long *quads;
    Camera *c;
    MATRIX r;
    MATRIX *view;
    MATRIX *rp;
    long t[3];

    do {
        u_long a0 = s[0];
        u_long a1 = s[1];
        u_long a2 = s[2];
        u_long a3 = s[3];
        u_long a4 = s[4];
        u_long a5 = s[5];
        u_long a6 = s[6];
        u_long a7 = s[7];

        e[0] = a0;
        e[1] = a1;
        e[2] = a2;
        e[3] = a3;
        e[4] = a4;
        e[5] = a5;
        e[6] = a6;
        e[7] = a7;
        e += 8;
        s += 8;
    } while (--n);
    d = e;
    quads = e;
    {
        u_long *f = d;
        MeshQuad *q = h->m_1C;

        n = h->m_00;
        do {
            u_long a0 = q->m_08;
            u_long a1 = q->m_0C;
            u_long a2 = q->m_10;
            u_long a3 = *(u_long *)&q->m_14;

            f[0] = a0;
            f[1] = a1;
            f[2] = a2;
            f[3] = a3;
            f += 4;
            q++;
        } while (--n);
        d = f;
    }
    FrustumCullBegin((Frustum *)&gFrustumSmall, 0);
    FrustumSpheresVisible((Frustum *)&gFrustumSmall, (Sphere *)h->m_28->m_10, h->m_28->m_0B,
                          (u8 *)d, 16);
    FrustumCullEnd((Frustum *)&gFrustumSmall);
    c = gCamera;
    {
        CameraLens *l = c->m_lens;
        int num = l->m_1C << 16;
        int a = l->m_14 << 11;
        int z3 = num / ((l->m_14 << 12) + a);
        int z4 = num / (l->m_14 << 13);

        GTE_CTC2(z3, 29);
        GTE_CTC2(z4, 30);
    }
    view = &c->m_view;
    rp = &r;
    MatMul(view, m, rp);
    {
        long *a = m->t;
        long *b;
        long x, y, z;

        // read in first, then the pointer from view: c's register takes b, b[0] read through
        // c before it moves (0x74($s0))
        x = a[0];
        y = a[1];
        z = a[2];
        b = view->t;
        x -= b[0];
        y -= b[1];
        z -= b[2];

        t[0] = x;
        t[1] = y;
        t[2] = z;
    }
    VecRotateGte((Vector3 *)t, (Vector3 *)rp->t);
    SET_LIGHT_V2(view);
    SET_ROT_V(rp);
    {
        int last;
        u_long *ot;
        u_long *grp;
        int parts;
        Vector3 *pos;
        u_long *p;
        MeshInst *in;
        int cx;
        int cy;
        int cz;

        ot = gOt;
        p = (u_long *)gPacketNext;
        last = gOtBuffer->m_len;
        in = h->m_28;
        grp = in->m_00;
        parts = in->m_0A;
        pos = in->m_04;
        n = in->m_0B;
        cx = gCamera->m_pos.vx;
        cy = gCamera->m_pos.vy;
        cz = gCamera->m_pos.vz;

        do {
            if (*(signed char *)d) {
                u_long *w = grp;
                u_long *q = quads;
                int k = parts;
                u_long *v = (u_long *)0x1F800000;

                do {
                    int e = *w;

                    if (e) {
                        Vector3 *pp;
                        int lim;
                        int x, y, z;

                        GTE_LWC2(2, 8, v);
                        GTE_LWC2(3, 12, v);
                        GTE_LWC2(4, 16, v);
                        GTE_LWC2(5, 20, v);
                        pp = &pos[e & 0xFFFF];
                        e >>= 16;
                        lim = last - 5;
                        x = pp->vx;
                        y = pp->vy;
                        z = pp->vz;
                        x -= cx;
                        y -= cy;
                        z -= cz;
                        x >>= 5;
                        y >>= 5;
                        z >>= 5;
                        do {
                            u_long *ps;
                            int flag;
                            int tx, ty, tz;
                            int otz;

                            GTE_MTC2(x, 9);
                            GTE_MTC2(y, 10);
                            GTE_MTC2(z, 11);
                            pp++;
                            ps = p;
                            MVMVA_LIR_B();
                            x = pp->vx;
                            y = pp->vy;
                            z = pp->vz;
                            x -= cx;
                            y -= cy;
                            z -= cz;
                            x >>= 5;
                            y >>= 5;
                            z >>= 5;
                            GTE_CFC2(flag, 31);
                            if (flag) {
                                continue;
                            }
                            GTE_LWC2(0, 0, v);
                            GTE_LWC2(1, 4, v);
                            GTE_MFC2(tx, 25);
                            GTE_MFC2(ty, 26);
                            GTE_MFC2(tz, 27);
                            GTE_CTC2(tx, 5);
                            GTE_CTC2(ty, 6);
                            GTE_CTC2(tz, 7);
                            if (tz < 0) {
                                continue;
                            }
                            GTE_RTPT_B();
                            {
                                u_long col = q[0];
                                u_long uv0 = q[1];
                                u_long uv1 = q[2];
                                u_long uv3 = ((u16 *)q)[6];
                                u_long uv2 = ((u16 *)q)[7];

                                p[0] = 0x09000000;
                                p[1] = col;
                                p[3] = uv0;
                                p[5] = uv1;
                                p[7] = uv2;
                                p[9] = uv3;
                            }
                            GTE_CFC2(flag, 31);
                            if (flag) {
                                continue;
                            }
                            GTE_LWC2(0, 24, v);
                            GTE_LWC2(1, 28, v);
                            GTE_SWC2(12, 8, ps);
                            GTE_SWC2(13, 16, ps);
                            GTE_SWC2(14, 32, ps);
                            RTPS_B();
                            GTE_CFC2(flag, 31);
                            GTE_AVSZ4();
                            if (flag) {
                                continue;
                            }
                            GTE_SWC2(14, 24, ps);
                            GTE_MFC2(otz, 7);
                            if (otz >= lim) {
                                otz = last - 6;
                            }
                            ADD_PRIM_E(ot + otz, p);
                            p += 10;
                        } while (--e);
                    }
                    w++;
                    q += 4;
                    v += 8;
                } while (--k);
            }
            grp += 16;
            d = (u_long *)((u8 *)d + 1);
        } while (--n);
        gPacketNext = (u8 *)p;
    }
}

/* n flat triangles (POLY_F3) drawn, when the buffer has room: each projected, dropped when
 * the GTE flags an error or when it faces away (unless its bit 30 says otherwise; bit 7 then
 * halves its colour), linked at its average depth as ModelDrawQuad's. */
void ModelDrawF3(MeshTri *t, SVECTOR *v, int n) {
    int used = gPacketNext - gPacketStart + 4;

    if (used + n * 4 < gPacketSize) {
        u_long *p = (u_long *)gPacketNext;
        int mask = 0x7FC7E000;
        MeshTri *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        int last = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *v2 = &v[c->m_04];

        if (n) {
            do {
                u_long *s;
                int flags;
                int flag;
                int opz;
                int otz;
                int bias;
                int z;
                u_long col;

                GTE_LWC2(0, 0, v0);
                GTE_LWC2(1, 4, v0);
                GTE_LWC2(2, 0, v1);
                GTE_LWC2(3, 4, v1);
                GTE_LWC2(4, 0, v2);
                GTE_LWC2(5, 4, v2);
                t = c++;
                GTE_RTPT_B();
                v0 = &v[c->m_00 & 0xFFFF];
                v1 = &v[c->m_00 >> 16];
                v2 = &v[c->m_04];
                flags = t->m_18;
                GTE_CFC2(flag, 31);
                if (flag & mask) {
                    continue;
                }
                GTE_NCLIP();
                col = t->m_08;
                s = p;
                p[0] = 0x04000000;
                GTE_MFC2(opz, 24);
                if (opz < 0) {
                    if ((flags >> 30 & 1) != 1) {
                        continue;
                    }
                    if (flags & 0x80) {
                        col = (col >> 1) + 0x10000000;
                    }
                }
                p[1] = col;
                GTE_SWC2(12, 8, s);
                GTE_SWC2(13, 12, s);
                GTE_SWC2(14, 16, s);
                GTE_AVSZ3();
                bias = flags << 19;
                bias &= 0xC0000000;
                bias >>= 25;
                GTE_MFC2(otz, 7);
                z = bias + otz;
                if (z >= last - 5) {
                    z = last - 6;
                }
                ADD_PRIM_E(ot + z, p);
                p += 5;
            } while (--n);
        }
        gPacketNext = (u8 *)p;
    }
}

/* n semi-transparent flat triangles drawn as ModelDrawF3's, each with a draw mode packet
 * before it (its blending from the triangle's bits 5-6). */
void ModelDrawF3Semi(MeshTri *t, SVECTOR *v, int n) {
    int used = gPacketNext - gPacketStart + 12;

    if (used + n * 4 < gPacketSize) {
        u_long *p = (u_long *)gPacketNext;
        int mask = 0x7FC7E000;
        MeshTri *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        int last = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *v2 = &v[c->m_04];

        if (n) {
            do {
                u_long *s;
                int flags;
                int flag;
                int opz;
                int otz;
                int bias;
                int z;
                u_long col;

                GTE_LWC2(0, 0, v0);
                GTE_LWC2(1, 4, v0);
                GTE_LWC2(2, 0, v1);
                GTE_LWC2(3, 4, v1);
                GTE_LWC2(4, 0, v2);
                GTE_LWC2(5, 4, v2);
                t = c++;
                GTE_RTPT_B();
                v0 = &v[c->m_00 & 0xFFFF];
                v1 = &v[c->m_00 >> 16];
                v2 = &v[c->m_04];
                flags = t->m_18;
                GTE_CFC2(flag, 31);
                if (flag & mask) {
                    continue;
                }
                GTE_NCLIP();
                col = t->m_08;
                s = p + 2;
                p[0] = 0x06000000;
                p[2] = 0;
                p[1] = (flags & 0x60) + 0xE1000600;
                GTE_MFC2(opz, 24);
                if (opz < 0) {
                    if ((flags >> 30 & 1) != 1) {
                        continue;
                    }
                    if (flags & 0x80) {
                        col = (col >> 1) + 0x11000000;
                    }
                }
                GTE_SWC2(12, 8, s);
                GTE_SWC2(13, 12, s);
                GTE_SWC2(14, 16, s);
                GTE_AVSZ3();
                s[1] = col;
                bias = flags << 19;
                bias &= 0xC0000000;
                bias >>= 25;
                GTE_MFC2(otz, 7);
                z = bias + otz;
                if (z >= last - 5) {
                    z = last - 6;
                }
                ADD_PRIM_E(ot + z, p);
                p += 7;
            } while (--n);
        }
        gPacketNext = (u8 *)p;
    }
}

/* n Gouraud-shaded triangles (POLY_G3) drawn as ModelDrawF3's, all three colours halved
 * from behind. */
void ModelDrawG3(MeshTriG *t, SVECTOR *v, int n) {
    int used = gPacketNext - gPacketStart + 4;

    if (used + n * 6 < gPacketSize) {
        u_long *p = (u_long *)gPacketNext;
        int mask = 0x7FC7E000;
        MeshTriG *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        int last = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *v2 = &v[c->m_04];

        if (n) {
            do {
                u_long *s;
                int flags;
                int flag;
                int opz;
                int otz;
                int bias;
                int z;
                u_long *cols;
                u_long c0;
                u_long c1;
                u_long c2;

                GTE_LWC2(0, 0, v0);
                GTE_LWC2(1, 4, v0);
                GTE_LWC2(2, 0, v1);
                GTE_LWC2(3, 4, v1);
                GTE_LWC2(4, 0, v2);
                GTE_LWC2(5, 4, v2);
                t = c++;
                GTE_RTPT_B();
                v0 = &v[c->m_00 & 0xFFFF];
                v1 = &v[c->m_00 >> 16];
                v2 = &v[c->m_04];
                flags = t->m_18;
                cols = t->m_08;
                c0 = cols[0];
                c1 = cols[1];
                c2 = cols[2];
                GTE_CFC2(flag, 31);
                if (flag & mask) {
                    continue;
                }
                GTE_NCLIP();
                s = p;
                p[0] = 0x06000000;
                p[1] = c0;
                p[3] = c1;
                p[5] = c2;
                GTE_MFC2(opz, 24);
                if (opz < 0) {
                    if ((flags >> 30 & 1) != 1) {
                        continue;
                    }
                    if (flags & 0x80) {
                        p[1] = (c0 >> 1) + 0x18000000;
                        p[3] = c1 >> 1;
                        p[5] = c2 >> 1;
                    }
                }
                GTE_SWC2(12, 8, s);
                GTE_SWC2(13, 16, s);
                GTE_SWC2(14, 24, s);
                GTE_AVSZ3();
                bias = flags << 19;
                bias &= 0xC0000000;
                bias >>= 25;
                GTE_MFC2(otz, 7);
                z = bias + otz;
                if (z >= last - 5) {
                    z = last - 6;
                }
                ADD_PRIM_E(ot + z, p);
                p += 7;
            } while (--n);
        }
        gPacketNext = (u8 *)p;
    }
}

/* n semi-transparent Gouraud-shaded triangles drawn as ModelDrawG3's, each with a draw mode
 * packet before it as ModelDrawF3Semi's. */
void ModelDrawG3Semi(MeshTriG *t, SVECTOR *v, int n) {
    int used = gPacketNext - gPacketStart + 12;

    if (used + n * 6 < gPacketSize) {
        u_long *p = (u_long *)gPacketNext;
        int mask = 0x7FC7E000;
        MeshTriG *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        int last = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *v2 = &v[c->m_04];

        if (n) {
            do {
                u_long *s;
                int flags;
                int flag;
                int opz;
                int otz;
                int bias;
                int z;
                u_long *cols;
                u_long c0;
                u_long c1;
                u_long c2;

                GTE_LWC2(0, 0, v0);
                GTE_LWC2(1, 4, v0);
                GTE_LWC2(2, 0, v1);
                GTE_LWC2(3, 4, v1);
                GTE_LWC2(4, 0, v2);
                GTE_LWC2(5, 4, v2);
                t = c++;
                GTE_RTPT_B();
                v0 = &v[c->m_00 & 0xFFFF];
                v1 = &v[c->m_00 >> 16];
                v2 = &v[c->m_04];
                flags = t->m_18;
                cols = t->m_08;
                c0 = cols[0];
                c1 = cols[1];
                c2 = cols[2];
                GTE_CFC2(flag, 31);
                if (flag & mask) {
                    continue;
                }
                GTE_NCLIP();
                s = p + 2;
                p[0] = 0x08000000;
                p[2] = 0;
                p[1] = (flags & 0x60) + 0xE1000600;
                p[3] = c0;
                p[5] = c1;
                p[7] = c2;
                GTE_MFC2(opz, 24);
                if (opz < 0) {
                    if ((flags >> 30 & 1) != 1) {
                        continue;
                    }
                    if (flags & 0x80) {
                        p[3] = (c0 >> 1) + 0x19000000;
                        p[5] = c1 >> 1;
                        p[7] = c2 >> 1;
                    }
                }
                GTE_SWC2(12, 8, s);
                GTE_SWC2(13, 16, s);
                GTE_SWC2(14, 24, s);
                GTE_AVSZ3();
                bias = flags << 19;
                bias &= 0xC0000000;
                bias >>= 25;
                GTE_MFC2(otz, 7);
                z = bias + otz;
                if (z >= last - 5) {
                    z = last - 6;
                }
                ADD_PRIM_E(ot + z, p);
                p += 9;
            } while (--n);
        }
        gPacketNext = (u8 *)p;
    }
}

/* n Gouraud-shaded quads (POLY_G4) drawn as ModelDrawF4's flat ones, all four colours halved
 * from behind. */
void ModelDrawG4(MeshQuadG *t, SVECTOR *v, int n) {
    int used = gPacketNext - gPacketStart + 4;

    if (used + n * 8 < gPacketSize) {
        u_long *p = (u_long *)gPacketNext;
        int mask = 0x7FC7E000;
        MeshQuadG *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        SVECTOR *v2 = &v[c->m_04 & 0xFFFF];
        SVECTOR *v3 = &v[c->m_04 >> 16];
        int last = gOtBuffer->m_len;
        u_long *ot = gOt;

        if (n) {
            do {
                u_long *s;
                SVECTOR *w;
                int flags;
                int flag;
                int opz;
                int otz;
                int bias;
                int z;
                u_long *cols;
                u_long c0;
                u_long c1;
                u_long c2;
                u_long c3;
                u_long *e;

                GTE_LWC2(0, 0, v0);
                GTE_LWC2(1, 4, v0);
                GTE_LWC2(2, 0, v1);
                GTE_LWC2(3, 4, v1);
                GTE_LWC2(4, 0, v3);
                GTE_LWC2(5, 4, v3);
                t = c++;
                w = v2;
                GTE_RTPT_B();
                v0 = &v[c->m_00 & 0xFFFF];
                v1 = &v[c->m_00 >> 16];
                v2 = &v[c->m_04 & 0xFFFF];
                v3 = &v[c->m_04 >> 16];
                flags = t->m_18;
                GTE_CFC2(flag, 31);
                if (flag & mask) {
                    continue;
                }
                GTE_NCLIP();
                s = p;
                p[0] = 0x08000000;
                GTE_MFC2(opz, 24);
                GTE_SWC2(12, 8, s);
                GTE_SWC2(13, 16, s);
                GTE_SWC2(14, 24, s);
                GTE_LWC2(0, 0, w);
                GTE_LWC2(1, 4, w);
                GTE_RTPS();
                cols = t->m_08;
                c0 = cols[0];
                c1 = cols[1];
                c2 = cols[2];
                c3 = cols[3];
                GTE_CFC2(flag, 31);
                if (flag & mask) {
                    continue;
                }
                GTE_SWC2(14, 32, s);
                if (opz < 0) {
                    int opz2;

                    GTE_NCLIP();
                    GTE_MFC2(opz2, 24);
                    if (opz2 >= -12) {
                        if ((flags >> 30 & 1) != 1) {
                            continue;
                        }
                        if (flags & 0x80) {
                            c0 = (c0 >> 1) + 0x1C000000;
                            c1 >>= 1;
                            c2 >>= 1;
                            c3 >>= 1;
                        }
                    }
                }
                GTE_AVSZ4();
                p[1] = c0;
                p[3] = c1;
                p[5] = c3;
                p[7] = c2;
                bias = flags << 19;
                bias &= 0xC0000000;
                bias >>= 25;
                GTE_MFC2(otz, 7);
                z = bias + otz;
                if (z >= last - 5) {
                    z = last - 6;
                }
                // The entry in a local, linked with ADD_PRIM (its do { } while (0)): with
                // ADD_PRIM_E, p and the flags swap registers
                e = ot + z;
                ADD_PRIM(e, p);
                p += 9;
            } while (--n);
        }
        gPacketNext = (u8 *)p;
    }
}

/* n flat quads (POLY_F4) drawn as ModelDrawF3's triangles: points 0, 1 and 3 projected, then
 * point 2; a quad whose first three points face away is tested again on its last three. */
void ModelDrawF4(MeshQuad *t, SVECTOR *v, int n) {
    int used = gPacketNext - gPacketStart + 4;

    if (used + n * 5 < gPacketSize) {
        u_long *p = (u_long *)gPacketNext;
        int mask = 0x7FC7E000;
        MeshQuad *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        SVECTOR *v2 = &v[c->m_04 & 0xFFFF];
        SVECTOR *v3 = &v[c->m_04 >> 16];
        int last = gOtBuffer->m_len;
        u_long *ot = gOt;

        if (n) {
            do {
                u_long *s;
                SVECTOR *w;
                int flags;
                int flag;
                int opz;
                int otz;
                int bias;
                int z;
                u_long col;

                GTE_LWC2(0, 0, v0);
                GTE_LWC2(1, 4, v0);
                GTE_LWC2(2, 0, v1);
                GTE_LWC2(3, 4, v1);
                GTE_LWC2(4, 0, v3);
                GTE_LWC2(5, 4, v3);
                t = c++;
                w = v2;
                GTE_RTPT_B();
                v0 = &v[c->m_00 & 0xFFFF];
                v1 = &v[c->m_00 >> 16];
                v2 = &v[c->m_04 & 0xFFFF];
                v3 = &v[c->m_04 >> 16];
                flags = t->m_18;
                GTE_CFC2(flag, 31);
                if (flag & mask) {
                    continue;
                }
                GTE_NCLIP();
                s = p;
                p[0] = 0x05000000;
                GTE_MFC2(opz, 24);
                GTE_SWC2(12, 8, s);
                GTE_SWC2(13, 12, s);
                GTE_SWC2(14, 16, s);
                GTE_LWC2(0, 0, w);
                GTE_LWC2(1, 4, w);
                GTE_RTPS();
                col = t->m_08;
                p[1] = col;
                GTE_CFC2(flag, 31);
                if (flag & mask) {
                    continue;
                }
                GTE_SWC2(14, 20, s);
                if (opz < 0) {
                    int opz2;

                    GTE_NCLIP();
                    GTE_MFC2(opz2, 24);
                    if (opz2 >= -12) {
                        if ((flags >> 30 & 1) != 1) {
                            continue;
                        }
                        if (flags & 0x80) {
                            p[1] = (col >> 1) + 0x14000000;
                        }
                    }
                }
                GTE_AVSZ4();
                bias = flags << 19;
                bias &= 0xC0000000;
                bias >>= 25;
                GTE_MFC2(otz, 7);
                z = bias + otz;
                if (z >= last - 5) {
                    z = last - 6;
                }
                ADD_PRIM_E(ot + z, p);
                p += 6;
            } while (--n);
        }
        gPacketNext = (u8 *)p;
    }
}

/* Was chunk_53 */

/* The game's code built with GCC 2.91.66, mostly GTE code marked
 * hand-written (docs/matching/issue-54-langimg-chunk53.md). */

extern "C" {
struct Vec53 {
    int x, y, z;
};
// A model's data: its count at 0xA (a power of two), its codes at 0xC
struct Data53 {
    u8 m_00[0xA];
    u8 m_0A;
    u8 m_0B;
    int m_0C;
    int m_10;
    u8 m_14[0xC];
    int m_20;
};
// A model's description
struct Desc53 {
    short m_00; // the faces' count
    u8 m_02[2];
    short m_04;
    u8 m_06; // flags: 2, 4
    u8 m_07[0x11];
    int m_18;
    int m_1C;
    u8 m_20[8];
    Data53 *m_28;
};
// A flat textured quad face (0x1C bytes): its four vertices' indices, its
// packet's words, and its flags
struct FaceF53 {
    u32 m_00; // the first two vertices
    u32 m_04; // the last two
    u32 m_08; // the colour and code
    int m_0C; // the first UV and the CLUT (from D_800C88FC)
    int m_10; // the second and the page
    u16 m_14; // the fourth
    u16 m_16; // the third
    u32 m_18; // flags, as Face53's
};
// A model to draw
struct Obj53 {
    short m_00;
    u8 m_02[2];
    Desc53 *m_04;
    int m_08;
    u16 m_0C; // the Z averages' scale factors
    u16 m_0E;
    u16 m_10[1]; // its codes: a kind in the low 6 bits, a count above
    u8 m_12[6];
    SVECTOR *m_18; // the vertices
    FaceF53 *m_1C; // the faces
};

extern int D_800C8904;
void ModelEnvMapUVs(MATRIX *e, Vec53 *v, int a, int b, int c);
void ModelSetMatrix(MATRIX *e, int a);
int SetSp(int sp);
void ModelDrawCells(Obj53 *o);
void ModelDrawFaces(Obj53 *o);
void ModelDrawFT4(FaceF53 *f, SVECTOR *v, int n);
void ModelDrawF4Semi(FaceF53 *f, SVECTOR *v, int n);
// A shaded quad face: FaceF53 with its four colours through a pointer at 8
struct FaceQ53 {
    u32 m_00;
    u32 m_04;
    u32 *m_08; // the four colours (and the code)
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void ModelDrawG4Semi(FaceQ53 *f, SVECTOR *v, int n);
void ModelDrawGT4(FaceQ53 *f, SVECTOR *v, int n);
typedef void (*Draw53)(int a, int b, int n, int c);
extern int
    gModelDrawByKindCell; // the drawing functions (ModelDrawCells's), declared small as gModelDrawByKind
typedef void (*DrawF53)(FaceF53 *f, SVECTOR *v, int n);
// The drawing loops by kind (ModelDrawFaces's). Declared small, so its address
// is one la: as a table GCC splits it, the high half in another register
extern int gModelDrawByKind;
void ModelApplyColour(u8 *p, u32 c);
// A face, as copied to the scratchpad
struct Face28 {
    int m[7];
};
void ClearOTagR(int *ot, int n);

void ModelDrawFT4Faces(Obj53 *o, MATRIX *e, int d);
void ModelDrawFT4Cell(FaceF53 *f, SVECTOR *v, int n, s8 *c);
}

// The GTE's operations as these drawing loops issue them, without the two
// nops of GTE_RTPT: the original puts its own instructions there
#define GTE_RTPT_N() __asm__ volatile(".word 0x4A280030")
#define GTE_AVSZ3_N() __asm__ volatile(".word 0x4B58002D")
#define GTE_RTPS_N() __asm__ volatile(".word 0x4A180001")
// The three vertices loaded one word per asm: each pointer is then used twice,
// which weighs it for the register allocator as the original's (one asm for
// the six gave the vertex pointers rotated registers)
#define GTE_LDV3(a, b, c) \
    ({ \
        GTE_LWC2(0, 0, a); \
        GTE_LWC2(1, 4, a); \
        GTE_LWC2(2, 0, b); \
        GTE_LWC2(3, 4, b); \
        GTE_LWC2(4, 0, c); \
        GTE_LWC2(5, 4, c); \
    })
// The screen coordinates stored the same way, one swc2 per asm (ModelDrawFT4's
// store pointer only gets the original's register so)
#define GTE_STSXY3(p, a, b, c) \
    ({ \
        GTE_SWC2(12, a, p); \
        GTE_SWC2(13, b, p); \
        GTE_SWC2(14, c, p); \
    })
// ui.h's ADD_PRIM_E: a statement expression, since GCC counts a
// do { } while (0) as a loop, which weighs the entry's registers
#define ADD_PRIM53(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

extern "C" {
// A face of a model (0x1C bytes): its three vertices' indices, its packet's
// words, and its flags
struct Face53 {
    u32 m_00; // the first two vertices
    u16 m_04; // the third
    u16 m_06;
    u32 m_08; // the colour and code
    int m_0C; // the first UV and the CLUT (from D_800C88FC)
    int m_10; // the second and the page
    u16 m_14; // the third
    u16 m_16;
    u32 m_18; // flags: bits 11-12 the depth's bias, in 32 entries (signed), 30 two-sided
};
extern int D_800C88FC;
void ModelDrawFT3(Face53 *f, SVECTOR *v, int n);
// A shaded face: its three colours through a pointer at 8
struct FaceG53 {
    u32 m_00;
    u16 m_04;
    u16 m_06;
    u32 *m_08; // the three colours (and the code)
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void ModelDrawGT3(FaceG53 *f, SVECTOR *v, int n);
void ModelDrawFT3Cell(Face53 *f, SVECTOR *v, int n, s8 *c);
void ModelDrawGT3Cell(FaceG53 *f, SVECTOR *v, int n, s8 *c);
}

/* A model's shaded quads (POLY_G4) behind a draw mode (its transparency from
 * the face's flags) projected, culled and added to the ordering table;
 * semi-transparent faces get their colours halved. */
void ModelDrawG4Semi(FaceQ53 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 12;

    if (used + n * 8 < gPacketSize) {
        u32 *p = p0;
        int mask;
        FaceQ53 *g;
        u32 i;

        // the mask's halves around the face pointer's copy, as the original's:
        // the high half set first and hidden by OPAQUE, so CSE doesn't fold
        // the or into one constant (whose lui and ori GCC keeps together).
        // Combine puts the constant into the asm's input, so reload loads it
        // just before the asm: the OPAQUE goes before the copy to keep the
        // lui there
        mask = 0x7FC70000;
        OPAQUE(mask);
        g = f;
        mask |= 0xE000;
        i = g->m_00;
        u32 j = g->m_04;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *d = v + (j & 0xFFFF);
        int len;
        SVECTOR *c;

        // the last vertex's offset computed in j's register, as the original's
        j >>= 16;
        j <<= 3;
        len = gOtBuffer->m_len;
        c = (SVECTOR *)((u8 *)v + j);

        for (; n != 0; n--) {
            u32 c0, c1, c2, c3;
            int fl, z, m, s;
            int k;
            u32 *col;
            u32 *q;
            SVECTOR *e;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            e = d;
            GTE_RTPT_N();
            i = g->m_00;
            j = g->m_04;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            d = v + (j & 0xFFFF);
            j >>= 16;
            j <<= 3;
            c = (SVECTOR *)((u8 *)v + j);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            q = p + 2;
            p[0] = 0xA000000;
            p[2] = 0;
            p[1] = (k & 0x60) + 0xE1000600;
            GTE_MFC2(s, 24);
            GTE_STSXY3(q, 8, 16, 24);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            col = f->m_08;
            c0 = col[0];
            c1 = col[1];
            c2 = col[2];
            c3 = col[3];
            GTE_CFC2(m, 31);
            if (m & mask) {
                continue;
            }
            GTE_SWC2(14, 32, q);
            if (s < 0) {
                GTE_NCLIP();
                GTE_MFC2(m, 24);
                if (m >= -12) {
                    if ((k >> 30) & 1) {
                        if (k & 0x80) {
                            c0 = (c0 >> 1) + 0x1D000000;
                            c1 >>= 1;
                            c2 >>= 1;
                            c3 >>= 1;
                        }
                    } else {
                        continue;
                    }
                }
            }
            GTE_AVSZ4();
            {
                int oz;
                int bz = (int)((k << 19) & 0xC0000000) >> 25;

                q[1] = c0;
                q[3] = c1;
                q[5] = c3;
                q[7] = c2;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 11;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model's shaded textured triangles (POLY_GT3) projected, culled and added
 * to the ordering table: ModelDrawFT3's loop with three colours. */
void ModelDrawGT3(FaceG53 *f, SVECTOR *v, int n) {
    u32 *p = (u32 *)gPacketNext;
    int used = (u8 *)p - gPacketStart + 4;

    if (used + n * 9 < gPacketSize) {
        int mask = 0x7FC7E000;
        FaceG53 *g = f;
        u32 i = g->m_00;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *c = v + g->m_04;

        for (; n != 0; n--) {
            int fl, z;
            u32 k;
            u32 *col;
            u32 *q;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            GTE_RTPT_N();
            i = g->m_00;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + g->m_04;
            col = f->m_08;
            {
                u32 c0 = col[0];
                u32 c1 = col[1];
                u32 c2 = col[2];

                GTE_CFC2(fl, 31);
                if (fl & mask) {
                    continue;
                }
                GTE_NCLIP();
                q = p;
                p[0] = 0x9000000;
                p[7] = c2;
                p[1] = c0;
                p[4] = c1;
            }
            if (!((k >> 30) & 1)) {
                GTE_MFC2(fl, 24);
                if (fl < 0) {
                    continue;
                }
            }
            GTE_STSXY3(q, 8, 20, 32);
            GTE_AVSZ3_N();
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv2 = f->m_14;
                int oz;
                int bz;

                p[3] = uv0;
                bz = (int)((k << 19) & 0xC0000000) >> 25;
                p[6] = uv1;
                *(u16 *)&p[9] = uv2;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 10;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model's shaded textured quads (POLY_GT4): ModelDrawFT4's loop with four
 * colours. */
void ModelDrawGT4(FaceQ53 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 4;

    if (used + n * 7 < gPacketSize) {
        u32 *p = p0;
        int mask;
        FaceQ53 *g;
        u32 i;

        // the mask's halves around the face pointer's copy, as the original's:
        // the high half set first and hidden by OPAQUE, so CSE doesn't fold
        // the or into one constant (whose lui and ori GCC keeps together).
        // Combine puts the constant into the asm's input, so reload loads it
        // just before the asm: the OPAQUE goes before the copy to keep the
        // lui there
        mask = 0x7FC70000;
        OPAQUE(mask);
        g = f;
        mask |= 0xE000;
        i = g->m_00;
        u32 j = g->m_04;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *d = v + (j & 0xFFFF);
        SVECTOR *c;

        // the last vertex's offset computed in j's register, as the original's
        j >>= 16;
        j <<= 3;
        c = (SVECTOR *)((u8 *)v + j);

        for (; n != 0; n--) {
            u32 c0, c1, c2, c3;
            int fl, z, m, s;
            u32 k;
            u32 *col;
            u32 *q;
            SVECTOR *e;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            e = d;
            GTE_RTPT_N();
            i = g->m_00;
            j = g->m_04;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            d = v + (j & 0xFFFF);
            j >>= 16;
            j <<= 3;
            c = (SVECTOR *)((u8 *)v + j);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            q = p;
            p[0] = 0xC000000;
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv3 = f->m_14;
                u16 uv2 = f->m_16;
                p[3] = uv0;
                p[6] = uv1;
                *(u16 *)&p[12] = uv3;
                *(u16 *)&p[9] = uv2;
            }
            GTE_MFC2(s, 24);
            GTE_STSXY3(q, 8, 20, 32);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            col = f->m_08;
            {
                c0 = col[0];
                c1 = col[1];
                c2 = col[2];
                c3 = col[3];

                GTE_CFC2(m, 31);
                if (m & mask) {
                    continue;
                }
                GTE_SWC2(14, 44, q);
                if (!((k >> 30) & 1)) {
                    if (s < 0) {
                        GTE_NCLIP();
                        GTE_MFC2(m, 24);
                        if (m >= -12) {
                            continue;
                        }
                    }
                }
                GTE_AVSZ4();
                {
                    int oz;
                    int bz = (int)((k << 19) & 0xC0000000) >> 25;
                    p[1] = c0;
                    p[4] = c1;
                    p[7] = c3;
                    p[10] = c2;
                    GTE_MFC2(oz, 7);
                    z = bz + oz;
                }
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 13;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model's flat textured triangles (POLY_FT3) projected, culled and added
 * to the ordering table. The face list is read one face ahead (the next
 * face's vertex pointers computed while the GTE projects), the screen
 * coordinates stored through a copy of the packet pointer (`q = p` after the
 * nclip), and the depth limit written in the test (`len - 5`, which
 * -fmove-all-movables hoists to a saved register). */
void ModelDrawFT3(Face53 *f, SVECTOR *v, int n) {
    u32 *p = (u32 *)gPacketNext;
    int used = (u8 *)p - gPacketStart + 4;

    if (used + n * 7 < gPacketSize) {
        int mask = 0x7FC7E000;
        Face53 *g = f;
        u32 i = g->m_00;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *c = v + g->m_04;

        for (; n != 0; n--) {
            int fl, z;
            u32 col, k;
            u32 *q;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            GTE_RTPT_N();
            i = g->m_00;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + g->m_04;
            col = f->m_08;
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            q = p;
            p[0] = 0x7000000;
            p[1] = col;
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv2 = f->m_14;
                p[3] = uv0;
                p[5] = uv1;
                *(u16 *)&p[7] = uv2;
            }
            if (!((k >> 30) & 1)) {
                GTE_MFC2(fl, 24);
                if (fl < 0) {
                    continue;
                }
            }
            GTE_STSXY3(q, 8, 16, 24);
            GTE_AVSZ3_N();
            {
                int oz;
                int bz = (int)((k << 19) & 0xC0000000) >> 25;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 8;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model's flat textured quads (POLY_FT4) projected, culled and added to the
 * ordering table: the first three vertices through rtpt, the fourth through
 * rtps, a quad culled when both its halves face away (unless two-sided). */
void ModelDrawFT4(FaceF53 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 4;

    if (used + n * 9 < gPacketSize) {
        u32 *p = p0;
        int mask;
        FaceF53 *g;
        u32 i;

        // the mask's halves around the face pointer's copy, as the original's:
        // the high half set first and hidden by OPAQUE, so CSE doesn't fold
        // the or into one constant (whose lui and ori GCC keeps together).
        // Combine puts the constant into the asm's input, so reload loads it
        // just before the asm: the OPAQUE goes before the copy to keep the
        // lui there
        mask = 0x7FC70000;
        OPAQUE(mask);
        g = f;
        mask |= 0xE000;
        i = g->m_00;
        u32 j = g->m_04;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *d = v + (j & 0xFFFF);
        SVECTOR *c;

        // the last vertex's offset computed in j's register, as the original's
        j >>= 16;
        j <<= 3;
        c = (SVECTOR *)((u8 *)v + j);

        for (; n != 0; n--) {
            int fl, z, m, s;
            u32 k;
            u32 *q;
            SVECTOR *e;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            e = d;
            GTE_RTPT_N();
            i = g->m_00;
            j = g->m_04;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            d = v + (j & 0xFFFF);
            j >>= 16;
            j <<= 3;
            c = (SVECTOR *)((u8 *)v + j);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            p[0] = 0x9000000;
            p[1] = f->m_08;
            q = p;
            GTE_MFC2(s, 24);
            GTE_STSXY3(q, 8, 16, 24);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv3 = f->m_14;
                u16 uv2 = f->m_16;
                p[3] = uv0;
                p[5] = uv1;
                *(u16 *)&p[9] = uv3;
                *(u16 *)&p[7] = uv2;
            }
            GTE_CFC2(m, 31);
            if (m & mask) {
                continue;
            }
            GTE_SWC2(14, 32, q);
            if (!((k >> 30) & 1)) {
                if (s < 0) {
                    GTE_NCLIP();
                    GTE_MFC2(m, 24);
                    if (m >= -12) {
                        continue;
                    }
                }
            }
            GTE_AVSZ4();
            {
                int oz;
                int bz = (int)((k << 19) & 0xC0000000) >> 25;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 10;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model drawn from its codes (ModelDraw's, without flag 2): the Z
 * averages' scale factors set from the model, its vertices and faces copied
 * to the scratchpad when they fit (and the model isn't the one copied last),
 * the codes run through the table gModelDrawByKind (at most 25), the factors put
 * back and the model's colour applied to the packets drawn (ModelApplyColour)
 * unless it's neutral. */
void ModelDrawFaces(Obj53 *o) {
    u8 *pk = (u8 *)gPacketNext;
    int z3, z4, k, n, nv, sz, same;
    Desc53 *d;
    SVECTOR *v;
    FaceF53 *f;
    u16 *p;
    u16 *c;

    GTE_GET_ZSF(z3, z4);
    GTE_CTC2(o->m_0C, 29);
    GTE_CTC2(o->m_0E, 30);
    d = o->m_04;
    v = (SVECTOR *)d->m_18;
    nv = d->m_04;
    f = (FaceF53 *)d->m_1C;
    sz = nv * 8;
    c = o->m_10;
    if (sz < 0x378) {
        int *s = (int *)v;
        int *t = (int *)0x1F800000;
        int nf;

        same = D_800C8904 == (int)o;
        v = (SVECTOR *)0x1F800000;
        if (!same) {
            int i;

            D_800C8904 = (int)o;
            i = nv;
            do {
                int a = s[0];
                int b = s[1];

                s += 2;
                t[0] = a;
                t[1] = b;
                t += 2;
            } while (--i);
        }
        nf = d->m_00;
        if ((u32)(nf * 28 + sz) < 0x378) {
            Face28 *fs = (Face28 *)f;
            Face28 *ft;

            f = (FaceF53 *)(sz + 0x1F800000);
            ft = (Face28 *)f;
            if (!same) {
                int i = nf;

                do {
                    *ft++ = *fs++;
                } while (--i);
            }
        }
    }
    p = c;
    k = 25;
    while ((n = *p++)) {
        DrawF53 g = ((DrawF53 *)&gModelDrawByKind)[n & 0x3F];

        n >>= 6;
        if (g) {
            g(f, v, n);
        }
        f = (FaceF53 *)((u8 *)f + n * 28);
        if (!--k) {
            break;
        }
    }
    GTE_SET_ZSF(z3, z4);
    if (D_800C8900 != 0x808080) {
        ModelApplyColour(pk, D_800C8900);
    }
}

// The scratchpad's matrix: the camera's view times a model's
#define SCRATCH_MAT53 ((MATRIX *)0x1F8003E0)

// Matched in group 3ai by porting chunk_38's/chunk_64's eye-relative translation (VecSub40,
// VecSub64): pointer locals to the two translations and the six loads first, written out in
// the block (through an inline taking &d, &d stays in a register). The rotation from the
// scratchpad: each `lw` an asm of its own with the address as a constant operand (reload
// builds the address afresh per asm, alternating $t2/$t1), the words at 8 and 12 in one asm
// (one register for both). The asm stands in for a macro of the original; the C forms (one
// asm for all five, or the words read in C) keep $s2 or fold the address into the loads.
#define LW53(r, o, p) __asm__ volatile("lw $" #r ", " #o "(%0)" : : "r"(p) : "$2", "$3")
#define LW53_2(r, o, q, k, p) \
    __asm__ volatile("lw $" #r ", " #o "(%0)\n\tlw $" #q ", " #k "(%0)" : : "r"(p) : "$2", "$3")
#define CTC53(r, c) __asm__ volatile("ctc2 $" #r ", $" #c)
void ModelSetMatrix(MATRIX *e, int scale) {
    Camera *c = gCamera;
    MATRIX *sm = SCRATCH_MAT53;
    Vec53 d;
    int x, y, z;

    MatMul(&c->m_view, e, sm);
    {
        Vec53 *mt = (Vec53 *)e->t;
        Vec53 *et = (Vec53 *)c->m_view.t;
        long ax = mt->x;
        long ay = mt->y;
        long az = mt->z;
        long bx = et->x;
        long by = et->y;
        long bz = et->z;

        ax -= bx;
        ay -= by;
        az -= bz;
        d.x = ax;
        d.y = ay;
        d.z = az;
    }
    VecRotateGte((Vector3 *)&d, (Vector3 *)SCRATCH_MAT53->t);
    if (scale == 0x80000) {
        x = sm->t[0] >> 5;
        y = sm->t[1] >> 5;
        z = sm->t[2] >> 5;
    } else {
        x = MULSHIFT(sm->t[0], scale, 24);
        y = MULSHIFT(sm->t[1], scale, 24);
        z = MULSHIFT(sm->t[2], scale, 24);
    }
    LW53(2, 0, SCRATCH_MAT53);
    LW53(3, 4, SCRATCH_MAT53);
    CTC53(2, 0);
    CTC53(3, 1);
    LW53_2(2, 8, 3, 12, SCRATCH_MAT53);
    CTC53(2, 2);
    LW53(2, 16, SCRATCH_MAT53);
    CTC53(3, 3);
    CTC53(2, 4);
    GTE_SET_TRANS(x, y, z);
}

void ModelDraw(int *model, MATRIX *e) {
    Obj53 *o = (Obj53 *)model;
    int sp;

    if (o->m_04->m_06 & 4) {
        Vec53 v;

        v.x = e->t[0];
        v.y = e->t[1];
        v.z = e->t[2];

        ModelEnvMapUVs(e, &v, o->m_04->m_18, o->m_04->m_28->m_20, o->m_04->m_04);
    }
    ModelSetMatrix(e, o->m_08);
    sp = SetSp(0x1F8003F0);
    if (o->m_04->m_06 & 2) {
        D_800C8904 = 0;
        ModelDrawCells(o);
    } else {
        ModelDrawFaces(o);
    }
    SetSp(sp);
}

void ModelDrawFT4Faces(Obj53 *o, MATRIX *e, int d) {
    int z3, z4, k, z;

    GTE_GET_ZSF(z3, z4);
    ModelSetMatrix(e, d);
    k = (d >> 8) * gCamera->m_lens->m_14;
    z = gCamera->m_lens->m_1C << 16;
    GTE_SET_ZSF(z / (k * 3), z / (k * 4));
    ModelDrawFT4(o->m_1C, o->m_18, o->m_00);
    GTE_SET_ZSF(z3, z4);
}

/* A model's flat quads (POLY_F4) behind a draw mode, as ModelDrawG4Semi's with
 * one colour (halved for semi-transparent faces). */
void ModelDrawF4Semi(FaceF53 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 12;

    if (used + n * 5 < gPacketSize) {
        u32 *p = p0;
        int mask;
        FaceF53 *g;
        u32 i;

        // the mask's halves around the face pointer's copy, as the original's:
        // the high half set first and hidden by OPAQUE, so CSE doesn't fold
        // the or into one constant (whose lui and ori GCC keeps together).
        // Combine puts the constant into the asm's input, so reload loads it
        // just before the asm: the OPAQUE goes before the copy to keep the
        // lui there
        mask = 0x7FC70000;
        OPAQUE(mask);
        g = f;
        mask |= 0xE000;
        i = g->m_00;
        u32 j = g->m_04;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *d = v + (j & 0xFFFF);
        int len;
        SVECTOR *c;

        // the last vertex's offset computed in j's register, as the original's
        j >>= 16;
        j <<= 3;
        len = gOtBuffer->m_len;
        c = (SVECTOR *)((u8 *)v + j);

        for (; n != 0; n--) {
            int fl, z, m, s;
            int k;
            u32 *q;
            SVECTOR *e;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            e = d;
            GTE_RTPT_N();
            i = g->m_00;
            j = g->m_04;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            d = v + (j & 0xFFFF);
            j >>= 16;
            j <<= 3;
            c = (SVECTOR *)((u8 *)v + j);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            q = p + 2;
            p[0] = 0x7000000;
            p[2] = 0;
            p[1] = (k & 0x60) + 0xE1000600;
            GTE_MFC2(s, 24);
            GTE_STSXY3(q, 8, 12, 16);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            {
                u32 col = f->m_08;

                p[3] = col;
                GTE_CFC2(m, 31);
                if (m & mask) {
                    continue;
                }
                GTE_SWC2(14, 20, q);
                if (s < 0) {
                    GTE_NCLIP();
                    GTE_MFC2(m, 24);
                    if (m > 0) {
                        if ((k >> 30) & 1) {
                            if (f->m_18 & 0x80) {
                                p[3] = (col >> 1) + 0x15000000;
                            }
                        } else {
                            continue;
                        }
                    }
                }
            }
            GTE_AVSZ4();
            {
                int oz;
                int bz = (int)((k << 19) & 0xC0000000) >> 25;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 8;
        }
        gPacketNext = (u8 *)p;
    }
}

// A workaround, with the two register variables below: the first cull call through an inline
// that takes the codes' pointer as an argument and returns it. The original has the pointer's
// addiu in the call's delay slot, after the call's argument moves; called directly, the moves
// are emitted after every statement before the call, and the scheduler (all of priority 1, in
// luid order) puts the pointer first. The inline's moves come out ahead of the pointer's set.
static inline u16 *Begin53(Frustum *f, int n, u16 *r) {
    FrustumCullBegin(f, n);
    return r;
}

// The table's end is ot + (m * 4 - 1), so the count's register is the one stepped back.
void ModelDrawCells(Obj53 *o0) {
    // A workaround: the object's copy pinned to $v0 and the codes' pointer to $s2. Through the
    // inline, the returned pointer is a pseudo of its own that the loop's pointer doesn't share
    // (a saved register more), and the object's copy takes the pointer's register.
    register Obj53 *o asm("$2") = o0;
    int z3, z4, a, b, sh, n, m, c, k;
    Desc53 *d;
    register u16 *p asm("$18");
    int *ot;

    GTE_GET_ZSF(z3, z4);
    d = o->m_04;
    a = d->m_1C;
    b = d->m_18;
    p = Begin53((Frustum *)&gFrustumSmall, -1, o->m_10);
    FrustumSpheresVisible((Frustum *)&gFrustumSmall, d->m_28->m_10, d->m_28->m_0B,
                          (void *)0x1F800008, 16);
    FrustumCullEnd((Frustum *)&gFrustumSmall);
    n = d->m_28->m_0A;
    sh = 0;
    while (n) {
        n >>= 1;
        sh++;
    }
    m = 4 << sh;
    ot = (int *)gPacketNext;
    *(int *)0x1F800000 = sh + 2;
    gPacketNext = (u8 *)(ot + m * 4);
    *(int **)0x1F800004 = ot;
    ClearOTagR(ot, m * 4);
    {
        u32 *e = (u32 *)gOt + (gOtBuffer->m_len + gOtBuffer->m_margin);

        *ot = e[-6];
        e[-6] = (u32)(ot + (m * 4 - 1)) & 0xFFFFFF;
    }
    k = 25;
    c = d->m_28->m_0C;
    while ((n = *p++)) {
        Draw53 f = ((Draw53 *)&gModelDrawByKindCell)[n & 0x3F];

        n >>= 6;
        if (f) {
            f(a, b, n, c);
        }
        a += n * 28;
        c += n * 2;
        if (!--k) {
            break;
        }
    }
    GTE_SET_ZSF(z3, z4);
}

/* A model's flat textured quads (POLY_FT4) seen from the camera's cell: a face
 * is drawn when its code's cell (its second byte) is visible in the
 * scratchpad's table, its UVs shifted down to a smaller mipmap by its depth
 * (when its flag 0x200 is set), its depth from its code's first byte.
 * What matched it: the face pointer a copy of the argument made after the
 * mask, the bias in the second flags' variable, the shift read before it, and
 * the table's index summed into it in one statement (all register choices). */
void ModelDrawFT4Cell(FaceF53 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int mask = 0x7FC7E000;
    FaceF53 *f = f0;
    u32 *p = (u32 *)gPacketNext;
    u32 *ot;
    SVECTOR *a, *b, *d, *cc;
    u32 i, j;

    c -= 2;
    ot = *(u32 **)0x1F800004;
again:
    while (!vis[c[3]]) {
        f++;
        c += 2;
        if (--n == 0) {
            break;
        }
    }
    i = f->m_00;
    j = f->m_04;
    a = v + (i & 0xFFFF);
    b = v + (i >> 16);
    d = v + (j & 0xFFFF);
    j >>= 16;
    j <<= 3;
    cc = (SVECTOR *)((u8 *)v + j);
    for (; n != 0; n--) {
        int fl, m, lvl;
        u32 k;
        u32 col;
        u32 *q;
        FaceF53 *g;
        SVECTOR *e;

        if (!vis[c[3]]) {
            goto again;
        }
        GTE_LDV3(a, b, cc);
        g = f;
        f = g + 1;
        e = d;
        GTE_RTPT_N();
        i = f->m_00;
        j = f->m_04;
        a = v + (i & 0xFFFF);
        b = v + (i >> 16);
        d = v + (j & 0xFFFF);
        j >>= 16;
        j <<= 3;
        cc = (SVECTOR *)((u8 *)v + j);
        GTE_CFC2(fl, 31);
        c += 2;
        if (fl & mask) {
            continue;
        }
        k = g->m_18;
        col = g->m_08;
        p[0] = 0x9000000;
        p[1] = col;
        q = p;
        GTE_AVSZ3_N();
        GTE_LWC2(0, 0, e);
        GTE_LWC2(1, 4, e);
        lvl = 0;
        if (k & 0x200) {
            GTE_MFC2(lvl, 7);
        }
        GTE_STSXY3(q, 8, 16, 24);
        GTE_RTPS_N();
        {
            int uv0 = g->m_0C;
            int uv1 = *(int *)&g->m_10;
            int uv2 = *(int *)&g->m_14;
            int clut, tp, uv3, msk, sh;

            GTE_CFC2(m, 31);
            GTE_SWC2(14, 32, q);
            lvl >>= 9;
            if (m & mask) {
                continue;
            }
            if (lvl >= 4) {
                lvl = 3;
            }
            clut = uv0 >> 16;
            uv0 >>= lvl;
            tp = uv1 >> 16;
            uv1 >>= lvl;
            uv2 >>= lvl;
            uv3 = uv2 >> 16;
            msk = (0xF0F0 >> lvl) | 0xF0F;
            uv0 &= msk;
            uv1 &= msk;
            uv2 &= msk;
            uv3 &= msk;
            ((u16 *)p)[11] = tp;
            ((u16 *)p)[7] = clut;
            ((u16 *)p)[6] = uv0;
            sh = *(int *)0x1F800000;
            m = (int)((k << 19) & 0xC0000000) >> 30;
            ((u16 *)p)[10] = uv1;
            ((u16 *)p)[14] = uv3;
            ((u16 *)p)[18] = uv2;
            m = ((m + 2) << sh) + c[0] * 4 + lvl;
            ADD_PRIM53(ot + m, p);
        }
        p += 10;
    }
    gPacketNext = (u8 *)p;
}

/* A model's flat textured triangles (POLY_FT3) seen from the camera's cell,
 * ModelDrawFT4Cell's loop with three vertices. Besides its shapes: the scratchpad
 * read through a pointer (its address is then one pseudo from the function's
 * start, which loses its register and is rebuilt in the loop as the
 * original's lui), the face pointer's copy declared at the top (so it, not
 * the face pointer, is CSE's name for the face and the loop makes no
 * pointers from it), and the first face's indices read twice. */
void ModelDrawFT3Cell(Face53 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int *spad = (int *)0x1F800000;
    int mask = 0x7FC7E000;
    Face53 *f = f0;
    u32 *p = (u32 *)gPacketNext;
    u32 *ot;
    SVECTOR *a, *b, *cc;
    u32 i;
    u32 j;
    Face53 *g = f;

    c -= 2;
    ot = (u32 *)spad[1];
again:
    while (!vis[c[3]]) {
        f++;
        c += 2;
        if (--n == 0) {
            break;
        }
    }
    a = v + (f->m_00 & 0xFFFF);
    b = v + (f->m_00 >> 16);
    cc = v + f->m_04;
    for (; n != 0; n--) {
        int fl, m, lvl;
        u32 k;
        u32 col;
        u32 *q;

        if (!vis[c[3]]) {
            goto again;
        }
        GTE_LDV3(a, b, cc);
        g = f;
        f = g + 1;
        c += 2;
        GTE_RTPT_N();
        i = f->m_00;
        j = f->m_04;
        k = g->m_18;
        p[0] = 0x7000000;
        a = v + (i & 0xFFFF);
        b = v + (i >> 16);
        cc = v + j;
        q = p;
        GTE_CFC2(fl, 31);
        if (fl & mask) {
            continue;
        }
        {
            int uv0 = g->m_0C;
            int uv1 = g->m_10;
            int uv2 = *(int *)&g->m_14;
            int clut, tp, msk, sh;

            GTE_STSXY3(q, 8, 16, 24);
            GTE_AVSZ3_N();
            lvl = 0;
            col = g->m_08;
            p[1] = col;
            if (k & 0x200) {
                GTE_MFC2(lvl, 7);
            }
            lvl >>= 9;
            if (lvl >= 4) {
                lvl = 3;
            }
            clut = uv0 >> 16;
            uv0 >>= lvl;
            tp = uv1 >> 16;
            uv1 >>= lvl;
            uv2 >>= lvl;
            msk = (0xF0F0 >> lvl) | 0xF0F;
            uv0 &= msk;
            uv1 &= msk;
            uv2 &= msk;
            ((u16 *)p)[11] = tp;
            ((u16 *)p)[7] = clut;
            ((u16 *)p)[6] = uv0;
            sh = spad[0];
            m = (int)((k << 19) & 0xC0000000) >> 30;
            ((u16 *)p)[10] = uv1;
            ((u16 *)p)[14] = uv2;
            m = ((m + 2) << sh) + c[0] * 4 + lvl;
            ADD_PRIM53(ot + m, p);
        }
        p += 8;
    }
    gPacketNext = (u8 *)p;
}

/* A model's shaded textured triangles (POLY_GT3) seen from the camera's cell,
 * ModelDrawFT3Cell's loop with three colours and the mipmap always taken; the
 * packet's copy for the swc2s made after the flags' test (made before it, it
 * overlaps the flags and takes another register). */
void ModelDrawGT3Cell(FaceG53 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int *spad = (int *)0x1F800000;
    int mask = 0x7FC7E000;
    FaceG53 *f = f0;
    u32 *p = (u32 *)gPacketNext;
    u32 *ot;
    SVECTOR *a, *b, *cc;
    u32 i;
    FaceG53 *g = f;

    c -= 2;
    ot = (u32 *)spad[1];
again:
    while (!vis[c[3]]) {
        f++;
        c += 2;
        if (--n == 0) {
            break;
        }
    }
    a = v + (f->m_00 & 0xFFFF);
    b = v + (f->m_00 >> 16);
    cc = v + f->m_04;
    for (; n != 0; n--) {
        int fl, m, lvl;
        u32 k;
        u32 *q;
        u32 *col;
        u32 c0, c1, c2;

        if (!vis[c[3]]) {
            goto again;
        }
        GTE_LDV3(a, b, cc);
        g = f;
        f = g + 1;
        c += 2;
        GTE_RTPT_N();
        i = f->m_00;
        k = g->m_18;
        a = v + (i & 0xFFFF);
        b = v + (i >> 16);
        cc = v + f->m_04;
        col = g->m_08;
        c0 = col[0];
        c1 = col[1];
        c2 = col[2];
        GTE_CFC2(fl, 31);
        if (fl & mask) {
            continue;
        }
        q = p;
        {
            int uv0 = g->m_0C;
            int uv1 = g->m_10;
            int uv2 = *(int *)&g->m_14;
            int clut, tp, msk, sh;

            p[0] = 0x9000000;
            p[1] = c0;
            p[4] = c1;
            p[7] = c2;
            GTE_STSXY3(q, 8, 20, 32);
            GTE_AVSZ3_N();
            GTE_MFC2(lvl, 7);
            lvl >>= 9;
            if (lvl >= 4) {
                lvl = 3;
            }
            clut = uv0 >> 16;
            uv0 >>= lvl;
            tp = uv1 >> 16;
            uv1 >>= lvl;
            uv2 >>= lvl;
            msk = (0xF0F0 >> lvl) | 0xF0F;
            uv0 &= msk;
            uv1 &= msk;
            uv2 &= msk;
            ((u16 *)p)[13] = tp;
            ((u16 *)p)[7] = clut;
            ((u16 *)p)[6] = uv0;
            ((u16 *)p)[12] = uv1;
            ((u16 *)p)[18] = uv2;
            sh = spad[0];
            m = (int)((k << 19) & 0xC0000000) >> 30;
            m = ((m + 2) << sh) + c[0] * 4 + lvl;
            ADD_PRIM53(ot + m, p);
        }
        p += 10;
    }
    gPacketNext = (u8 *)p;
}

/* Was chunk_54 */

/* The drawing loops (docs/matching/issue-55-langimg-chunk54.md). The double-drawn loops
 * (-fno-gcse) and ModelEnvMapUVs, EnvMapSetMatrix and ModelApplyColour (unsplit addresses) are the
 * file's second object, chunk_54c. */

extern "C" {}

// The GTE's operations as chunk_53's drawing loops issue them (chunk_53.cpp):
// one instruction per asm, no nops before rtpt, one before rtps
#define GTE_RTPT_N() __asm__ volatile(".word 0x4A280030")
#define GTE_RTPS_1() __asm__ volatile("nop\n\t.word 0x4A180001")
#define GTE_LDV3(a, b, c) \
    ({ \
        GTE_LWC2(0, 0, a); \
        GTE_LWC2(1, 4, a); \
        GTE_LWC2(2, 0, b); \
        GTE_LWC2(3, 4, b); \
        GTE_LWC2(4, 0, c); \
        GTE_LWC2(5, 4, c); \
    })
#define GTE_STSXY3(p, a, b, c) \
    ({ \
        GTE_SWC2(12, a, p); \
        GTE_SWC2(13, b, p); \
        GTE_SWC2(14, c, p); \
    })
#define ADD_PRIM54(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

#define GTE_RTPS_N() __asm__ volatile(".word 0x4A180001")
#define GTE_AVSZ3_N() __asm__ volatile(".word 0x4B58002D")

extern "C" {
// A shaded textured quad face: FaceF54 with its four colours through a pointer at 8
struct FaceQ54 {
    u32 m_00;
    u32 m_04;
    u32 *m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void ModelDrawGT4Cell(FaceQ54 *f, SVECTOR *v, int n, s8 *c);
}

/* A model's shaded textured quads (POLY_GT4) seen from the camera's cell, as
 * chunk_53's ModelDrawFT4Cell with four colours (the last two swapped, as the
 * vertices). The UVs are copied into the packet first, then read again for the
 * mipmap. */
void ModelDrawGT4Cell(FaceQ54 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int *spad = (int *)0x1F800000;
    int mask = 0x7FC7E000;
    FaceQ54 *f = f0;
    u32 *p = (u32 *)gPacketNext;
    u32 *ot;
    SVECTOR *a, *b, *d, *cc;
    u32 i, j;
    FaceQ54 *g = f;

    c -= 2;
    ot = (u32 *)spad[1];
again:
    while (!vis[c[3]]) {
        f++;
        c += 2;
        if (--n == 0) {
            break;
        }
    }
    i = f->m_00;
    j = f->m_04;
    a = v + (i & 0xFFFF);
    b = v + (i >> 16);
    d = v + (j & 0xFFFF);
    j >>= 16;
    j <<= 3;
    cc = (SVECTOR *)((u8 *)v + j);
    for (; n != 0; n--) {
        int fl, m, lvl;
        u32 k;
        u32 *q;
        u32 *col;
        SVECTOR *e;

        if (!vis[c[3]]) {
            goto again;
        }
        GTE_LDV3(a, b, cc);
        g = f;
        f = g + 1;
        e = d;
        GTE_RTPT_N();
        i = f->m_00;
        j = f->m_04;
        a = v + (i & 0xFFFF);
        b = v + (i >> 16);
        d = v + (j & 0xFFFF);
        j >>= 16;
        j <<= 3;
        cc = (SVECTOR *)((u8 *)v + j);
        k = g->m_18;
        GTE_CFC2(fl, 31);
        c += 2;
        if (fl & mask) {
            continue;
        }
        p[0] = 0xC000000;
        {
            int uv0 = g->m_0C;
            int uv1 = g->m_10;
            u16 uv3 = g->m_14;
            u16 uv2 = g->m_16;

            q = p;
            p[3] = uv0;
            p[6] = uv1;
            *(u16 *)&p[12] = uv3;
            *(u16 *)&p[9] = uv2;
        }
        GTE_AVSZ3_N();
        GTE_LWC2(0, 0, e);
        GTE_LWC2(1, 4, e);
        lvl = 0;
        if (k & 0x200) {
            GTE_MFC2(lvl, 7);
        }
        GTE_STSXY3(q, 8, 20, 32);
        GTE_RTPS_N();
        col = g->m_08;
        {
            u32 c0 = col[0];
            u32 c1 = col[1];
            u32 c2 = col[2];
            u32 c3 = col[3];

            p[1] = c0;
            p[4] = c1;
            p[7] = c3;
            p[10] = c2;
        }
        {
            int uv0 = g->m_0C;
            int uv1 = g->m_10;
            int uv2 = *(int *)&g->m_14;
            int clut, tp, uv3, msk, sh;

            GTE_CFC2(m, 31);
            GTE_SWC2(14, 44, q);
            lvl >>= 9;
            if (m & mask) {
                continue;
            }
            if (lvl >= 4) {
                lvl = 3;
            }
            clut = uv0 >> 16;
            uv0 >>= lvl;
            tp = uv1 >> 16;
            uv1 >>= lvl;
            uv2 >>= lvl;
            uv3 = uv2 >> 16;
            msk = (0xF0F0 >> lvl) | 0xF0F;
            uv0 &= msk;
            uv1 &= msk;
            uv2 &= msk;
            uv3 &= msk;
            ((u16 *)p)[13] = tp;
            ((u16 *)p)[7] = clut;
            ((u16 *)p)[6] = uv0;
            sh = spad[0];
            m = (int)((k << 19) & 0xC0000000) >> 30;
            ((u16 *)p)[12] = uv1;
            ((u16 *)p)[18] = uv3;
            ((u16 *)p)[24] = uv2;
            m = ((m + 2) << sh) + c[0] * 4 + lvl;
            ADD_PRIM54(ot + m, p);
        }
        p += 13;
    }
    gPacketNext = (u8 *)p;
}

extern "C" {
// A quad face (0x1C bytes): its four vertices' indices, its colour, its flags
struct FaceF54 {
    u32 m_00;
    u32 m_04;
    u32 m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void ModelDrawF4Cell(FaceF54 *f, SVECTOR *v, int n, s8 *c);
}

/* A model's flat quads (POLY_F4) seen from the camera's cell, as chunk_53's
 * ModelDrawFT4Cell without the texture: the depth's bias only, no code. */
void ModelDrawF4Cell(FaceF54 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int *spad = (int *)0x1F800000;
    int mask = 0x7FC7E000;
    FaceF54 *f = f0;
    u32 *p = (u32 *)gPacketNext;
    u32 *ot;
    SVECTOR *a, *b, *d, *cc;
    u32 i, j;
    FaceF54 *g = f;

    c -= 2;
    ot = (u32 *)spad[1];
again:
    while (!vis[c[3]]) {
        f++;
        c += 2;
        if (--n == 0) {
            break;
        }
    }
    i = f->m_00;
    j = f->m_04;
    a = v + (i & 0xFFFF);
    b = v + (i >> 16);
    d = v + (j & 0xFFFF);
    j >>= 16;
    j <<= 3;
    cc = (SVECTOR *)((u8 *)v + j);
    for (; n != 0; n--) {
        int fl, m, s;
        u32 k;
        u32 *q;
        SVECTOR *e;

        if (!vis[c[3]]) {
            goto again;
        }
        GTE_LDV3(a, b, cc);
        g = f;
        f = g + 1;
        e = d;
        GTE_RTPT_N();
        i = f->m_00;
        j = f->m_04;
        k = g->m_18;
        a = v + (i & 0xFFFF);
        b = v + (i >> 16);
        d = v + (j & 0xFFFF);
        j >>= 16;
        j <<= 3;
        cc = (SVECTOR *)((u8 *)v + j);
        GTE_CFC2(fl, 31);
        if (fl & mask) {
            continue;
        }
        q = p;
        p[0] = 0x5000000;
        p[1] = g->m_08;
        GTE_MFC2(s, 24);
        GTE_STSXY3(q, 8, 12, 16);
        GTE_LWC2(0, 0, e);
        GTE_LWC2(1, 4, e);
        c += 2;
        GTE_RTPS_1();
        GTE_CFC2(m, 31);
        if (m & mask) {
            continue;
        }
        GTE_SWC2(14, 20, q);
        {
            int sh = spad[0];

            m = (int)((k << 19) & 0xC0000000) >> 30;
            m = (m + 2) << sh;
            ADD_PRIM54(ot + m, p);
        }
        p += 6;
    }
    gPacketNext = (u8 *)p;
}

/* The drawing functions by face kind and the UVs' and colour's words, this file's .data
 * (0x800C88FC); the tables defined under second names, read through the one-int
 * declarations above */
extern "C" {
void ModelDrawF3();
void ModelDrawF3Semi();
void ModelDrawG3();
void ModelDrawG3Semi();
void ModelDrawF4();
void ModelDrawG4();
void ModelDrawF3Env();
void ModelDrawG3Env();
void ModelDrawF4Env();
void ModelDrawG4Env();
void ModelDrawFT3Env();
void ModelDrawGT3Env();
void ModelDrawFT4Env();
void ModelDrawGT4Env();
void ModelDrawF4Cell();
void ModelDrawGT4Cell();
}
int D_800C88FC = 0;
int D_800C8900 = 0x808080;
int D_800C8904 = 0;
void *gModelDrawByKind_def[25] __asm__("gModelDrawByKind") = {0,
                                                              0,
                                                              0,
                                                              0,
                                                              0,
                                                              (void *)ModelDrawF3,
                                                              (void *)ModelDrawF3Semi,
                                                              (void *)ModelDrawG3,
                                                              (void *)ModelDrawG3Semi,
                                                              (void *)ModelDrawF4,
                                                              (void *)ModelDrawF4Semi,
                                                              (void *)ModelDrawG4,
                                                              (void *)ModelDrawG4Semi,
                                                              (void *)ModelDrawFT3,
                                                              (void *)ModelDrawGT3,
                                                              (void *)ModelDrawFT4,
                                                              (void *)ModelDrawGT4,
                                                              (void *)ModelDrawF3Env,
                                                              (void *)ModelDrawG3Env,
                                                              (void *)ModelDrawF4Env,
                                                              (void *)ModelDrawG4Env,
                                                              (void *)ModelDrawFT3Env,
                                                              (void *)ModelDrawGT3Env,
                                                              (void *)ModelDrawFT4Env,
                                                              (void *)ModelDrawGT4Env};
void *gModelDrawByKindCell_def[25] __asm__("gModelDrawByKindCell") = {0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      (void *)ModelDrawF4Cell,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      (void *)ModelDrawFT3Cell,
                                                                      (void *)ModelDrawGT3Cell,
                                                                      (void *)ModelDrawFT4Cell,
                                                                      (void *)ModelDrawGT4Cell,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0,
                                                                      0};
