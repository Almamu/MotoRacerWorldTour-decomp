#include "common.h"
#include "langimg/camera.h"
#include "langimg/backdrop.h"
#include "langimg/render.h"
#include "langimg/ui.h"
#include "langimg/screen.h"
#include "gte.h"
#include "match.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-66-langimg-chunk65.md). */

extern "C" {
// A point of the model, 8 bytes
struct Pt65 {
    short m_00[4];
};
// A vertex with the model point it was made from (WorldDrawObjects')
struct VtxP65 {
    RenderVertex m_v;
    int m_14; // the point's first two shorts
    u16 m_18; // and its third
};

extern short gTanTable[];
extern s8 gSubdivTriTurns[];  // by the new vertices: the turns
extern s8 gSubdivTriSplit[];  // and the split
extern s8 gSubdivQuadTurns[]; // the same for four vertices
extern s8 gSubdivQuadSplit[];
extern short gSinCosTable[][2]; // sines and cosines by angle (chunk_05)

long ratan2(long y, long x);

void BackdropDrawTris(void *o, Pt65 *v, BackdropFace *f, int n);
void BackdropDrawQuads(void *o, Pt65 *v, BackdropFace *f, int n);
void BackdropSetView(Backdrop *w, int i, RenderVertex *v, int d);
void RndProjectVertex(VtxP65 *v, Pt65 *p);
}

// The rotation, from a matrix's first 5 words, through $v0 and $v1
#define GTE_SET_ROT_V(m) \
    __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t" \
                     "ctc2 $2, $0\n\tctc2 $3, $1\n\t" \
                     "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t" \
                     "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4" \
                     : \
                     : "r"(m) \
                     : "$2", "$3")
// The rotation and translation made the light matrix and background colour,
// the rotation set to the identity and the translation cleared
#define GTE_LIGHT_FROM_RT() \
    __asm__ volatile( \
        "cfc2 $5, $0\n\tcfc2 $4, $1\n\tcfc2 $7, $2\n\tcfc2 $2, $3\n\tcfc2 $3, $4\n\t" \
        "ctc2 $5, $8\n\tctc2 $4, $9\n\tctc2 $7, $10\n\tctc2 $2, $11\n\tctc2 $3, $12\n\t" \
        "cfc2 $5, $5\n\tcfc2 $4, $6\n\tcfc2 $7, $7\n\t" \
        "ctc2 $5, $13\n\tctc2 $4, $14\n\tctc2 $7, $15\n\t" \
        "addiu $5, $0, 0x1000\n\taddu $4, $0, $0\n\t" \
        "ctc2 $5, $0\n\tctc2 $4, $1\n\tctc2 $5, $2\n\tctc2 $4, $3\n\tctc2 $5, $4\n\t" \
        "ctc2 $4, $5\n\tctc2 $4, $6\n\tctc2 $4, $7" \
        : \
        : \
        : "$2", "$3", "$4", "$5", "$7")
#define GTE_RTPS_N() __asm__ volatile(".word 0x4A180001")

extern "C" {
struct Ofs65 {
    short x, y;
};
// A mesh: its points and faces
struct Mesh65 {
    short m_00;
    short m_02;
    short m_pointCount; // the points
    u8 m_06[0x12];
    Pt65 *m_points;
    BackdropFace *m_faces;
};
struct Mdl65 {
    int m_00;
    Mesh65 *m_mesh;
    u8 m_08[8];
    u16 m_faceLists[25]; // the face lists: the count << 6 | the kind
};
struct Mdls65 {
    Mdl65 **m_00;
};
extern Mdls65 *gModels;
void SetDrawOffset(void *p, u_short *ofs);
void func_80079AE4(MATRIX *m, int scale);
}

// a * b with b's translation turned by a added to a's (CompMatrix's steps)
static inline void Comp65(MATRIX *a, MATRIX *b, MATRIX *o) {
    MatMul(a, b, o);
    VecRotateGte((Vector3 *)b->t, (Vector3 *)o->t);
    VecAdd((Vector3 *)o->t, (Vector3 *)a->t);
}

/* Player i's backdrop drawn behind everything (the ordering table's entries
 * 0x8BB-0x8BF, past the depths'): the GTE's projection offset and distance set
 * for its view, the draw offset moved, its matrix (BackdropMatrix), the
 * camera's rotation turned and its y row flipped (scaled by the lens) when the
 * bike's 0x320 is set, its model's points projected into the scratchpad with
 * their clip flags, its planes copied there, the light matrix set from the
 * rotation and the faces drawn by kind; then everything put back, and the
 * screen filled with the run's colour first (a tile, half height if half). */
void BackdropDraw(Backdrop *o, int i, int half) {
    Ofs65 b;
    Ofs65 a;
    MATRIX mat;

    if (o->m_lod) {
        int h, ofx, ofy;
        RaceEntry *e;
        int n;
        Mdl65 *mdl;
        Mesh65 *ms;
        Pt65 *pts;

        o->m_player = i;
        GTE_CFC2(h, 26);
        GTE_CTC2(o->m_projDist[i], 26);
        GTE_CFC2(ofx, 24);
        GTE_CFC2(ofy, 25);
        GTE_CTC2(0x8000, 24);
        GTE_CTC2(0x8000, 25);
        a.x = 0;
        a.y = (u8)gDrawBuffer << 8;
        b = a;
        SetDrawOffset(gPacketNext, (u_short *)&b);
        ADD_PRIM_E(gOt + 0x8BB, gPacketNext);
        gPacketNext += 0xC;
        BackdropMatrix(o, &mat);
        func_80079AE4(&mat, o->m_scale);
        {
            CModuleMr3 *g = gRace;
            Race *hd;

            n = g->m_470[i];
            hd = g->m_race;
            e = 0;
            if (n >= 0) {
                e = &hd->m_entries[n];
            }
        }
        if (e->m_320) {
            MATRIX m;
            MATRIX *pm = &m;

            m.m[0][0] = 0x1000;
            m.m[1][0] = 0;
            m.m[0][1] = 0;
            m.m[2][0] = 0;
            m.m[0][2] = 0;
            {
                MATRIX t;
                int c = gSinCosTable[80][1];
                Camera *cam = gCamera;
                int s = gSinCosTable[80][0];

                m.m[2][2] = c;
                m.m[1][1] = c;
                m.m[1][2] = -s;
                m.m[2][1] = s;
                Comp65(pm, &cam->m_00, &t);
            }
            {
                MATRIX r;

                MatMul(pm, &gCamera->m_00, &r);
                {
                    CameraLens *z = gCamera->m_lens;

                    if (z) {
                        r.m[1][0] = MULSHIFT((int)r.m[1][0], z->m_40, 12);
                        r.m[1][1] = MULSHIFT((int)r.m[1][1], z->m_40, 12);
                        r.m[1][2] = MULSHIFT((int)r.m[1][2], z->m_40, 12);
                        r.t[1] = MULSHIFT(r.t[1], z->m_40, 12);
                    }
                }
                r.m[1][0] = -r.m[1][0];
                r.m[1][1] = -r.m[1][1];
                r.m[1][2] = -r.m[1][2];
                GTE_SET_ROT_V(&r);
            }
        }
        {
            BackdropModels *l = o->m_lod;
            int v;

            n = l->m_3C;
            v = 0;
            if (n <= 0) {
                v = n - 1;
            }
            l->m_3D = v;
            mdl = gModels->m_00[l->m_models[v]];
        }
        ms = mdl->m_mesh;
        pts = ms->m_points;
        if (ms->m_00) {
            int k = ms->m_pointCount;
            Pt65 *p = pts;
            u8 *clip;
            int *d;
            int j;
            BackdropFace *f;
            Mdl65 *m2;

            GTE_LWC2(0, 0, p);
            GTE_LWC2(1, 4, p);
            p++;
            clip = (u8 *)0x1F80002F;
            do {
                int xy, z, fl;

                GTE_RTPS_N();
                xy = *(int *)&p->m_00[0];
                z = (u16)p->m_00[2];
                p++;
                clip++;
                k--;
                GTE_CFC2(fl, 31);
                GTE_MTC2(xy, 0);
                GTE_MTC2(z, 1);
                *clip = (fl >> 13) & 0x3F;
            } while (k);
            d = (int *)0x1F800010;
            {
                int q;

                for (q = 0; q < 5; q++) {
                    if (q != 1) {
                        d[0] = ((o->m_planes[0][q].vx >> 14) & 0xFFFF) +
                               ((o->m_planes[0][q].vy >> 14) << 16);
                        d[1] = o->m_planes[0][q].vz >> 14;
                        d += 2;
                    }
                }
            }
            GTE_LIGHT_FROM_RT();
            f = ms->m_faces;
            j = 0;
            // The faces through a copy of the model's pointer, the loop in a
            // do { } while (0): global alloc's order then gives the list's
            // address and the view, the model and the planes' constant 1, the
            // original's registers (a workaround).
            m2 = mdl;
            do {
                for (; j < 25; j++) {
                    int c = m2->m_faceLists[j];
                    int t;

                    if (!c) {
                        break;
                    }
                    t = c & 0x3F;
                    c >>= 6;
                    switch (t - 5) {
                    case 0:
                    case 2:
                    case 8:
                    case 9:
                        BackdropDrawTris(o, pts, f, c);
                        break;
                    case 4:
                    case 6:
                    case 10:
                    case 11:
                        BackdropDrawQuads(o, pts, f, c);
                        break;
                    }
                    f += c;
                }
            } while (0);
        }
        b.x += ofx >> 16;
        b.y += ofy >> 16;
        SetDrawOffset(gPacketNext, (u_short *)&b);
        ADD_PRIM_E(gOt + 0x8BF, gPacketNext);
        gPacketNext += 0xC;
        GTE_CTC2(ofx, 24);
        GTE_CTC2(ofy, 25);
        GTE_CTC2(h, 26);
    }
    {
        u8 *p = gPacketNext;
        Screen *s;
        int h;

        *(int *)(p + 4) = *(u32 *)gRace->m_race->m_10->m_534; // the screen's colour
        s = gScreen;
        {
            int t = s->w;
            ((short *)p)[6] = t;
        }
        h = s->h;
        ((short *)p)[7] = h;
        {
            int t = s->x;
            ((short *)p)[4] = t;
        }
        {
            int t = s->y;
            ((short *)p)[5] = t;
        }
        if (half) {
            ((short *)p)[7] = (short)h / 2;
        }
        *(int *)p = 0x3000000;
        p[7] = 0x60;
        ADD_PRIM_E(gOt + 0x8BF, gPacketNext);
        gPacketNext += 0x10;
    }
}

/* The n faces of three points drawn: each point's vertex put in the
 * scratchpad, and the face drawn unless all three are clipped by one plane.
 * The pointer starts one face before the first, the third index is read
 * through a cast (through the union's u16 its load came after the first
 * store), and the clip flags are read into locals before they're and-ed. */
void BackdropDrawTris(void *o, Pt65 *v, BackdropFace *f, int n) {
    int i = n;
    u8 *clip = (u8 *)0x1F800030;

    f--;
    for (; i; i--) {
        int i0, i1, i2;
        int c0, c1, c2;

        f++;
        i1 = f->m_00;
        i2 = *(u16 *)&f->m_04w;
        i0 = i1 & 0xFFFF;
        i1 >>= 16;

        ((Pt65 **)0x1F800000)[0] = &v[i0];
        ((Pt65 **)0x1F800000)[1] = &v[i1];
        ((Pt65 **)0x1F800000)[2] = &v[i2];
        c0 = clip[i0];
        c1 = clip[i1];
        c2 = clip[i2];
        if (!(c0 & c1 & c2)) {
            BackdropDrawFace(o, f);
        }
    }
}

/* As BackdropDrawTris, with four points. */
void BackdropDrawQuads(void *o, Pt65 *v, BackdropFace *f, int n) {
    int i = n;
    u8 *clip = (u8 *)0x1F800030;

    f--;
    for (; i; i--) {
        int i0, i1, i2, i3;
        int c0, c1, c2, c3;

        f++;
        i1 = f->m_00;
        i3 = f->m_04w;
        i0 = i1 & 0xFFFF;
        i1 >>= 16;
        i2 = i3 & 0xFFFF;
        i3 >>= 16;

        ((Pt65 **)0x1F800000)[0] = &v[i0];
        ((Pt65 **)0x1F800000)[1] = &v[i1];
        ((Pt65 **)0x1F800000)[2] = &v[i2];
        ((Pt65 **)0x1F800000)[3] = &v[i3];
        c0 = clip[i0];
        c1 = clip[i1];
        c2 = clip[i2];
        c3 = clip[i3];
        if (!(c0 & c1 & c2 & c3)) {
            BackdropDrawFace(o, f);
        }
    }
}

// A plane's normal set (chunk_06's VecSet): each call's address computed
// from the view and i on its own, as the original does
static inline void SetPl65(Vector3 *p, int x, int y, int z) {
    p->vx = x;
    p->vy = y;
    p->vz = z;
}

/* A view's five planes from a projection of its own. The projection's body
 * is LensUpdate's written out: as an inline function GCC called it. The
 * angle is read back from the projection, as chunk_06's FrustumTransform does
 * (from a register, GCC folds the / 2 into ratan2's * 2). */
void BackdropSetView(Backdrop *w, int i, RenderVertex *v, int d) {
    CameraLens q;
    CameraLens *p = &q;
    int a, t, k, c, j;

    p->m_00 = 200;
    p->m_04 = 150;
    p->m_1C = 0x800;
    p->m_20 = 0x37;
    p->m_08 = 0x200;
    p->m_24 = 0x4C;
    p->m_0C = 0x100;
    p->m_34 = 0x2AA;
    p->m_10 = 0x2AA;
    p->m_44 = 0x1000;
    LensUpdate(p);
    p->m_34 = d;
    p->m_08 = v->m_08;
    p->m_0C = v->m_0C;
    a = p->m_20 * p->m_44 / p->m_24;
    p->m_14 = p->m_00;
    p->m_18 = p->m_04;
    p->m_28 = p->m_08;
    p->m_2C = p->m_0C;
    p->m_30 = p->m_10;
    p->m_40 = a;
    t = (p->m_08 << 12) / (gTanTable[(p->m_10 / 2) & 0xFFF] * 2);
    p->m_3C = t;
    p->m_38 = ratan2(p->m_0C << 12, t * (a << 1)) * 2;
    k = (p->m_30 / 2) & 0xFFF;
    c = (gTanTable[k] << 8) / gTanTable[(p->m_34 / 2) & 0xFFF];
    w->m_projDist[i] = p->m_3C;
    SetPl65(&w->m_planes[i][0], -gSinCosTable[k][1] << 14, 0, -gSinCosTable[k][0] << 14);
    SetPl65(&w->m_planes[i][1], 0, 0, 0xFC000000);
    SetPl65(&w->m_planes[i][2], gSinCosTable[k][1] << 14, 0, -gSinCosTable[k][0] << 14);
    j = (p->m_38 / 2) & 0xFFF;
    SetPl65(&w->m_planes[i][3], 0, -gSinCosTable[j][1] << 14, -gSinCosTable[j][0] << 14);
    SetPl65(&w->m_planes[i][4], 0, gSinCosTable[j][1] << 14, -gSinCosTable[j][0] << 14);
    p->m_4C = (p->m_40 * p->m_40) >> 16;
    p->m_48 = c;
}

void LensUpdate(CameraLens *p) {
    int a = p->m_20 * p->m_44 / p->m_24;
    int t;

    p->m_14 = p->m_00;
    p->m_18 = p->m_04;
    p->m_28 = p->m_08;
    p->m_30 = p->m_10;
    p->m_2C = p->m_0C;
    p->m_40 = a;
    t = (p->m_08 << 12) / (gTanTable[(p->m_10 / 2) & 0xFFF] * 2);
    p->m_3C = t;
    p->m_38 = ratan2(p->m_0C << 12, t * (a << 1)) * 2;
    p->m_4C = (p->m_40 * p->m_40) >> 16;
    p->m_48 = (gTanTable[(p->m_30 / 2) & 0xFFF] << 8) / gTanTable[(p->m_34 / 2) & 0xFFF];
}

// The original moves c into $a2 again for RndFaceOnScreen (CLOBBER_REG: GCC sees
// it's still there and drops the move) and sets k after the prologue's stores
// (DELAY_SLOT_BARRIER).
void RndSubdivTri(RenderVertex *a, RenderVertex *b, RenderVertex *c) {
    register RenderState *g_rnd65 asm("$25");
    int k;
    RenderVertex *save;
    RenderVertex *ab, *bc, *ca;
    u8 fa, fb, fc;
    int all;
    s8 any;
    int n;

    DELAY_SLOT_BARRIER();
    k = 0;
    save = g_rnd65->m_freeVtx;
    g_rnd65->m_subdivLeft--;
    fa = a->m_10b[3];
    fb = b->m_10b[3];
    fc = c->m_10b[3];
    all = fc & (fa & fb);
    any = fc | (fa | fb);
    if (all) {
        goto done;
    }
    CLOBBER_REG("$6");
    if (!any && !RndFaceOnScreen(a, b, c, c)) {
        goto done;
    }
    if (!g_rnd65->m_subdivLeft) {
        goto draw;
    }
    ab = RndSplitEdge(a, b);
    if (ab) {
        k = 1;
    }
    bc = RndSplitEdge(b, c);
    if (bc) {
        k += 2;
    }
    ca = RndSplitEdge(c, a);
    if (ca) {
        k += 4;
    }
    if (!k) {
        goto draw;
    }
    k--;
    n = gSubdivTriTurns[k];
    k = gSubdivTriSplit[k];
    if (n) {
        do {
            RenderVertex *t = a;

            a = b;
            b = c;
            c = t;
            t = ab;
            ab = bc;
            bc = ca;
            ca = t;
        } while (--n);
    }
    switch (k) {
    case 0:
        RndSubdivTri(a, ab, c);
        RndSubdivTri(ab, b, c);
        goto done;
    case 1:
        RndSubdivQuad(a, ab, bc, c);
        RndSubdivTri(ab, b, bc);
        goto done;
    case 2:
        RndSubdivTri(ab, b, bc);
        RndSubdivTri(ab, ca, a);
        RndSubdivTri(ab, bc, ca);
        RndSubdivTri(bc, c, ca);
        goto done;
    }
draw:
    RndDrawQuad(a, b, c, a);
done:
    g_rnd65->m_freeVtx = save;
    g_rnd65->m_subdivLeft++;
}

// The original moves d into $a3 again for RndFaceOnScreen (CLOBBER_REG: GCC sees
// it's still there and drops the move) and makes its last stores before the
// epilogue's loads (DELAY_SLOT_BARRIER).
void RndSubdivQuad(RenderVertex *a, RenderVertex *b, RenderVertex *c, RenderVertex *d) {
    register RenderState *g_rnd65 asm("$25");
    int k;
    RenderVertex *save;
    RenderVertex *ab, *bc, *cd, *da, *m;
    int all;
    s8 any;
    int n;

    k = 0;
    save = g_rnd65->m_freeVtx;
    g_rnd65->m_subdivLeft--;
    all = d->m_10b[3] & (c->m_10b[3] & (a->m_10b[3] & b->m_10b[3]));
    any = d->m_10b[3] | (c->m_10b[3] | (a->m_10b[3] | b->m_10b[3]));
    if (all) {
        goto done;
    }
    CLOBBER_REG("$7");
    if (!any && !RndFaceOnScreen(a, b, c, d)) {
        goto done;
    }
    if (!g_rnd65->m_subdivLeft) {
        goto draw;
    }
    ab = RndSplitEdge(a, b);
    if (ab) {
        k = 1;
    }
    bc = RndSplitEdge(b, c);
    if (bc) {
        k += 2;
    }
    cd = RndSplitEdge(c, d);
    if (cd) {
        k += 4;
    }
    da = RndSplitEdge(d, a);
    if (da) {
        k += 8;
    }
    if (!k) {
        goto draw;
    }
    k--;
    n = gSubdivQuadTurns[k];
    k = gSubdivQuadSplit[k];
    if (n) {
        do {
            m = a;
            a = b;
            b = c;
            c = d;
            d = m;
            m = ab;
            ab = bc;
            bc = cd;
            cd = da;
            da = m;
        } while (--n);
    }
    if (k != 2) {
        m = g_rnd65->m_freeVtx++;
        RndMidVertex(a, c, m);
    }
    switch (k) {
    case 0:
        RndSubdivTri(m, c, d);
        RndSubdivQuad(a, ab, m, d);
        RndSubdivQuad(ab, b, c, m);
        goto done;
    case 1:
        RndSubdivQuad(a, ab, m, d);
        RndSubdivQuad(ab, b, bc, m);
        RndSubdivQuad(m, bc, c, d);
        goto done;
    case 2:
        RndSubdivQuad(a, ab, cd, d);
        RndSubdivQuad(ab, b, c, cd);
        goto done;
    case 3:
        RndSubdivTri(m, a, ab);
        RndSubdivTri(m, d, a);
        RndSubdivTri(m, cd, d);
        RndSubdivQuad(ab, b, bc, m);
        RndSubdivQuad(m, bc, c, cd);
        goto done;
    case 4:
        RndSubdivQuad(a, ab, m, da);
        RndSubdivQuad(ab, b, bc, m);
        RndSubdivQuad(da, m, cd, d);
        RndSubdivQuad(m, bc, c, cd);
        goto done;
    }
draw:
    RndDrawQuad(a, b, c, d);
done:
    g_rnd65->m_freeVtx = save;
    g_rnd65->m_subdivLeft++;
    DELAY_SLOT_BARRIER();
}

/* A face's screen bounds tested against the renderer's: 0 when it's wholly
 * outside them. The last test's failure is a goto to a return 0 of its own
 * (with a return, GCC folds the test into slt/xori), and the original keeps
 * the return 1 out of that branch's delay slot: DELAY_SLOT_BARRIER. */
int RndFaceOnScreen(RenderVertex *a, RenderVertex *b, RenderVertex *c, RenderVertex *d) {
    register RenderState *g_rnd65 asm("$25");
    int lo, hi, lo2, hi2;

    lo = hi = a->m_0Cs[0];
    if (b->m_0Cs[0] < lo) {
        lo = b->m_0Cs[0];
    }
    if (hi < b->m_0Cs[0]) {
        hi = b->m_0Cs[0];
    }
    if (c->m_0Cs[0] < lo) {
        lo = c->m_0Cs[0];
    }
    if (hi < c->m_0Cs[0]) {
        hi = c->m_0Cs[0];
    }
    if (d->m_0Cs[0] < lo) {
        lo = d->m_0Cs[0];
    }
    if (hi < d->m_0Cs[0]) {
        hi = d->m_0Cs[0];
    }
    if (hi >= g_rnd65->m_x0 && g_rnd65->m_x1 >= lo) {
        lo2 = hi2 = a->m_0Cs[1];
        if (b->m_0Cs[1] < lo2) {
            lo2 = b->m_0Cs[1];
        }
        if (hi2 < b->m_0Cs[1]) {
            hi2 = b->m_0Cs[1];
        }
        if (c->m_0Cs[1] < lo2) {
            lo2 = c->m_0Cs[1];
        }
        if (hi2 < c->m_0Cs[1]) {
            hi2 = c->m_0Cs[1];
        }
        if (d->m_0Cs[1] < lo2) {
            lo2 = d->m_0Cs[1];
        }
        if (hi2 < d->m_0Cs[1]) {
            hi2 = d->m_0Cs[1];
        }
        if (hi2 < g_rnd65->m_y0) {
            return 0;
        }
        if (g_rnd65->m_y1 < lo2) {
            goto none;
        }
        DELAY_SLOT_BARRIER();
        return 1;
    }
    return 0;
none:
    return 0;
}

/* An edge split: a new vertex from the pool when its length on the screen,
 * less the nearer depth's share, is over the state's 0x22 (always, when either
 * end is flagged). The default length is set after a barrier
 * (DELAY_SLOT_BARRIER): before the prologue's stores, it moved the vertices'
 * copies into other registers. */
RenderVertex *RndSplitEdge(RenderVertex *a, RenderVertex *b) {
    register RenderState *g_rnd65 asm("$25");
    int d;

    DELAY_SLOT_BARRIER();
    d = 0x400;
    if (!a->m_10c[3] && !b->m_10c[3]) {
        int dx = a->m_0Cs[0] - b->m_0Cs[0];
        int dy = a->m_0Cs[1] - b->m_0Cs[1];
        int z = a->m_04s[1];

        if (b->m_04s[1] < z) {
            z = b->m_04s[1];
        }
        if (dx < 0) {
            dx = -dx;
        }
        if (dy < 0) {
            dy = -dy;
        }
        d = dx + dy + (dy >> 1) - (z >> 7);
    }
    if (g_rnd65->m_splitLength < d) {
        RenderVertex *m = g_rnd65->m_freeVtx++;

        RndMidVertex(a, b, m);
        return m;
    }
    return 0;
}

/* The vertex halfway between a and b: its position projected (the screen
 * position at 0x0C, the depth at 6), its colours averaged, and its flags at
 * 0x11 and 0x13 set from the GTE's (2 when any of their bits is set). The
 * barrier at the top (DELAY_SLOT_BARRIER, as in RndSplitEdge) keeps the copy
 * of m out of $a2 first: sched1 otherwise moves it down to m's first use and
 * the pitch y can't take $a2. The depth's sum in a variable of its own,
 * halved after the pitch, keeps it one local ($t0) loaded fifth. */
void RndMidVertex(RenderVertex *a, RenderVertex *b, RenderVertex *m) {
    int x, y;
    u32 c, c2, w, w2;
    u32 f, g;
    int d;

    DELAY_SLOT_BARRIER();
    x = (a->m_00s[0] + b->m_00s[0]) >> 1;
    y = (a->m_00s[1] + b->m_00s[1]) >> 1;
    int z = a->m_04s[0] + b->m_04s[0];
    y <<= 16;
    x &= 0xFFFF;
    y += x;
    z >>= 1;
    GTE_MTC2(y, 0);
    GTE_MTC2(z, 1);
    GTE_RTPS();
    c = a->m_10;
    c2 = b->m_10;
    w = a->m_08;
    w2 = b->m_08;
    m->m_00 = y;
    m->m_04s[0] = z;
    m->m_10 = (c + c2) >> 1;
    m->m_08 = ((w + w2) & 0xFEFEFE) >> 1;
    GTE_CFC2(g, 31);
    f = g >> 13;
    GTE_SWC2(14, 0xC, m);
    GTE_MFC2(d, 19);
    m->m_04s[1] = d;
    if ((int)(f & 0x3F) > 0) {
        m->m_10b[1] = 2;
    } else {
        m->m_10b[1] = 0;
    }
    if ((int)(f & 0x3C) > 0) {
        m->m_10b[3] = 2;
    } else {
        m->m_10b[3] = 0;
    }
    DELAY_SLOT_BARRIER();
}

/* A vertex projected from its own position (V0 from its first two words): the
 * screen position at 0x0C, the depth at 6, the flags at 0x11 and 0x13 from the
 * GTE's (2 when any of their bits is set), and p's position kept at 0x14.
 * The original leaves the return's delay slot empty: DELAY_SLOT_BARRIER. */
void RndProjectVertex(VtxP65 *v, Pt65 *p) {
    int f;
    int d;
    int a, b;

    GTE_LWC2(0, 0, v);
    GTE_LWC2(1, 4, v);
    GTE_RTPS();
    {
        int t = *(int *)&p->m_00[0];
        u16 h = p->m_00[2];

        v->m_14 = t;
        v->m_18 = h;
    }
    GTE_CFC2(f, 31);
    GTE_SWC2(14, 0xC, v);
    f >>= 13;
    GTE_MFC2(d, 19);
    a = (f & 0x3F) ? 2 : 0;
    b = (f & 0x3C) ? 2 : 0;
    v->m_v.m_04s[1] = d;
    v->m_v.m_10b[1] = a;
    v->m_v.m_10b[3] = b;
    DELAY_SLOT_BARRIER();
}

/* A quadrangle drawn: a, b, d, c as a textured packet (FT4) or a textured,
 * Gouraud-shaded one (GT4, by the state's flag at 0x1A), semi-transparent by
 * the flag at 0x1B, linked at the vertices' average depth (plus the state's
 * bias, within the ordering table's 0 to 0x7FA). The texture coordinates are
 * the bytes 0 and 2 of each vertex's word at 0x10. */
// The original copies the four vertices to $t7 and $s0-$s2 at the start: pinned there, each
// through OPAQUE, as GCC otherwise folds a pinned copy back into its argument register. The
// reloaded packet pointer is pinned to the original's $s5 (no OPAQUE: in this block it holds),
// the ordering table's entry computed before it, and the pointer the inline returns goes through
// OPAQUE so that it is copied into $v0 before it is stepped, as the original's; that result is
// pinned to $v0 too, which keeps the entry's address out of $v0 (the original's $v1). With $s5
// taken, the screen positions are pinned to the original's $s3, $s4 and $t8 (the third takes its
// $t6 unpinned), and the first packet pointer to $v0 (pins, workarounds). The texture words: d's
// computed before c's (d's is $t4, c's $t5 as the original's). The entry's offset (z * 4) in a
// local pinned to the original's $a0: the asm's two temporaries then skip it and take $a2/$a1
// (workaround); a DELAY_SLOT_BARRIER() after the colour word's store keeps its sll after that
// store (a second set of $a0 in the function lets sched1 move it up). The FT4's 9 held in $v1 (a
// register variable it dies into, read by KEEP_LIVE after the first store), so the code's shift
// takes $a0, and its colour or-ed before a DELAY_SLOT_BARRIER(), the offset's sll between the
// or and the store as the original's (workarounds).
// The packet linked through an inline: the ordering table's entry is then read
// before the packet pointer, as the original's.
static inline u8 *AddPrim65(u_long *ot, u8 *p) {
    ADD_PRIM(ot, p);
    return p;
}
void RndDrawQuad(RenderVertex *a0, RenderVertex *b0, RenderVertex *c0, RenderVertex *d0) {
    register RenderState *g_rnd65 asm("$25");
    // The original's registers for the vertices (pins; OPAQUE keeps each copy)
    register RenderVertex *a asm("$15") = a0;
    register RenderVertex *b asm("$16") = b0;
    register RenderVertex *c asm("$17") = c0;
    register RenderVertex *d asm("$18") = d0;
    // The screen positions and the first packet pointer in the original's registers (pins)
    register int xy0 asm("$19");
    register int xy1 asm("$20");
    int xy2;
    register int xy3 asm("$24");
    int uv0, uv1, uv2, uv3;
    int code;
    int z;
    register u_long *p asm("$2");
    register u8 *q asm("$2"); // the original's $v0 for the result (pin)

    OPAQUE(a);
    OPAQUE(b);
    OPAQUE(c);
    OPAQUE(d);
    {
        int za = a->m_04s[1];
        int zb = b->m_04s[1];
        int zc = c->m_04s[1];
        int zd = d->m_04s[1];

        GTE_MTC2(za, 17);
        GTE_MTC2(zb, 18);
        GTE_MTC2(zc, 19);
        GTE_MTC2(zd, 16);
    }
    xy0 = a->m_0C;
    xy1 = b->m_0C;
    GTE_AVSZ4();
    uv0 = a->m_10;
    uv1 = b->m_10;
    uv3 = c->m_10;
    uv2 = d->m_10;
    xy3 = c->m_0C;
    xy2 = d->m_0C;
    uv0 = (uv0 & 0xFF) | ((uv0 >> 8) & 0xFF00) | (g_rnd65->m_clut << 16);
    uv1 = (uv1 & 0xFF) | ((uv1 >> 8) & 0xFF00) | (g_rnd65->m_tpage << 16);
    uv3 = (uv3 & 0xFF) | ((uv3 >> 8) & 0xFF00);
    uv2 = (uv2 & 0xFF) | ((uv2 >> 8) & 0xFF00);
    code = g_rnd65->m_semiTrans ? 2 : 0;
    {
        int bias = g_rnd65->m_depthBias;
        int o;

        GTE_MFC2(o, 7);
        z = bias + o;
    }
    if (z < 0) {
        z = 0;
    }
    if (z > 0x7FA) {
        z = 0x7FA;
    }
    if (g_rnd65->m_gouraud) {
        p = (u_long *)g_rnd65->m_packet;
        code |= 0x3C;
        ((u8 *)p)[3] = 0xC;
        {
            int ca = a->m_08;
            int cb = b->m_08;
            int cc = c->m_08;
            int cd = d->m_08;
            int c24 = code << 24;

            p[2] = xy0;
            p[5] = xy1;
            p[8] = xy2;
            p[11] = xy3;
            p[3] = uv0;
            p[6] = uv1;
            ((u16 *)p)[18] = uv2;
            ((u16 *)p)[24] = uv3;
            p[1] = ca | c24;
            DELAY_SLOT_BARRIER(); // the offset's sll after this store (workaround)
            p[4] = cb;
            p[7] = cd;
            p[10] = cc;
        }
        {
            register int z4 asm("$4") = z * 4; // the original's $a0 (pin, see above)
            u_long *ot = (u_long *)((u8 *)g_rnd65->m_ot + z4);
            register u8 *pk asm("$21") = g_rnd65->m_packet; // the original's $s5 (pin)

            q = AddPrim65(ot, pk);
            OPAQUE(q); // copied into $v0 before the step (workaround)
            q += 0x34;
        }
    } else {
        int ca;
        int c24;
        int nine = 9;

        p = (u_long *)g_rnd65->m_packet;
        ((u8 *)p)[3] = nine;
        register int hold asm("$3") = nine; // $v1 held over the shift (workaround, see above)
        code |= 0x2C;
        ca = a->m_08;
        c24 = code << 24;
        p[2] = xy0;
        KEEP_LIVE(hold);
        p[4] = xy1;
        p[6] = xy2;
        p[8] = xy3;
        p[3] = uv0;
        p[5] = uv1;
        ((u16 *)p)[14] = uv2;
        ((u16 *)p)[18] = uv3;
        ca |= c24;
        DELAY_SLOT_BARRIER(); // the offset's sll after the or (workaround)
        p[1] = ca;
        {
            register int z4 asm("$4") = z * 4; // the original's $a0 (pin, see above)
            u_long *ot = (u_long *)((u8 *)g_rnd65->m_ot + z4);
            register u8 *pk asm("$21") = g_rnd65->m_packet; // the original's $s5 (pin)

            q = AddPrim65(ot, pk);
            OPAQUE(q); // copied into $v0 before the step (workaround)
            q += 0x28;
        }
    }
    do {
        g_rnd65->m_packet = q;
    } while (0);
}

extern "C" {
// The course's faces and textures
struct Set65 {
    u8 m_00[0x16];
    u8 m_wide; // 1: each face has a colour word at 8
    u8 m_17;
    u8 *m_faces;    // the faces (8 or 12 bytes)
    u8 *m_textures; // the textures
};
// A face's texture: its coordinates (the clut and the page in the top halves), its colours
struct Tex65 {
    int m_00, m_04, m_08;
    int m_colors[4];
};
// A face (8 bytes, 12 with its colour word)
struct FaceC65 {
    u16 m_flags;   // flags: 0xC four points, 0x10 shaded, 0x40 semi-transparent, 0x100 two-sided
    u16 m_texture; // its texture's offset
    u32 m_points;  // its points, a byte each
    int m_08;
};
Pt65 *WorldSetAnchor(int i, Pt65 *recs);
int RndFaceIsFront(RenderVertex *a, RenderVertex *b, RenderVertex *c);
void WorldDrawObjects(void);
}

#define GTE_NCLIP_N() __asm__ volatile("nop\n\tnop\n\t.word 0x4B400006")

/* The course drawn through the renderer: each object's part, its points from the
 * track point it follows (WorldSetAnchor, again only when that changes), each face's
 * points projected, culled (all out, or facing away unless two-sided), bounded
 * (RndFaceOnScreen), given its texture and colours and drawn, subdivided.
 * The face's words are read off f itself (loop's strength reduction makes the
 * f + 8 pointer, set after the hoisted &v[1] and &v[2]); j = 0 before the
 * face count's test (its store fills the branch's delay slot); the four-point
 * flag's mask in a variable of its own (computed into the flag, its extra
 * references gave it $s5 over the face pointer's). */
void WorldDrawObjects(void) {
    register RenderState *g_rnd65 asm("$25");
    RenderVertex v[5];
    CModuleMr3 *gm = gRace;
    int za, zb;
    int s;
    int last;
    Pt65 *recs;
    u8 *faces;
    u8 *texs;
    Pt65 *pts;
    int wide;
    int step;
    WorldCell **list;
    int cnt;

    if (!gm) {
        return;
    }
    GTE_CFC2(za, 29);
    GTE_CFC2(zb, 30);
    s = gFrustumFar >> 12;
    {
        int a = 0x8000000 / (s * 3 << 12);
        int b = 0x8000000 / (s << 14);
        GTE_CTC2(a, 29);
        GTE_CTC2(b, 30);
    }
    {
        World *c = gm->m_world;
        WorldMesh *gr = c->m_mesh;
        Set65 *st = (Set65 *)gr->m_28;

        last = -1;
        step = 8;
        wide = st->m_wide == 1;
        recs = (Pt65 *)gr->m_points;
        faces = st->m_faces;
        texs = st->m_textures;
        if (wide) {
            step = 12;
        }
        cnt = c->m_countA;
        list = c->m_visA;
    }
    for (; cnt; cnt--) {
        WorldCell *o = *list++;
        WorldSector *pa;
        int nf;
        u8 *f;
        short *idx;
        int j;

        if (!o) {
            continue;
        }
        if (o->m_sector == -1) {
            continue;
        }
        pa = &gm->m_world->m_sectors[o->m_sector];
        f = faces + pa->m_firstFace * step;
        idx = &gm->m_world->m_indices[pa->m_firstIndex];
        nf = pa->m_faceCount;
        if (pa->m_block != last) {
            last = pa->m_block;
            pts = WorldSetAnchor(last, recs);
        }
        j = 0;
        if (!nf) {
            continue;
        }
        do {
            int k = ((int *)f)[1];
            Pt65 *p0 = &pts[idx[k & 0xFF]];
            Pt65 *p1 = &pts[idx[(k >> 8) & 0xFF]];
            Pt65 *p2 = &pts[idx[(k >> 16) & 0xFF]];
            Pt65 *p3;
            int all, any;
            u32 fl;
            int quad, one;

            int w0 = *(int *)&p0->m_00[0];
            u16 z0 = p0->m_00[2];

            *(int *)&v[0].m_00 = w0;
            v[0].m_04s[0] = z0;
            p3 = &pts[idx[(k >> 24) & 0xFF]];
            RndProjectVertex((VtxP65 *)&v[0], p1);
            RndProjectVertex((VtxP65 *)&v[1], p2);
            RndProjectVertex((VtxP65 *)&v[2], p3);
            all = (s8)(v[0].m_10b[1] & v[1].m_10b[1] & v[2].m_10b[1]);
            any = (s8)(v[0].m_10b[1] | v[1].m_10b[1] | v[2].m_10b[1]);
            fl = ((FaceC65 *)f)->m_flags;
            {
                u32 q = fl & 0xC;

                quad = q == 0xC;
            }
            one = ((fl >> 8) ^ 1) & 1;
            if (quad) {
                RndProjectVertex((VtxP65 *)&v[3], p3);
                {
                    int t3 = v[3].m_10b[1];

                    all = (s8)(all & t3);
                    any = (s8)(any | t3);
                }
            }
            GTE_NCLIP();
            if (all) {
                goto next;
            }
            if (one) {
                if (quad) {
                    if (!any) {
                        int sxy = v[0].m_0C;
                        int m;

                        GTE_MFC2(m, 24);
                        if (m < 0) {
                            GTE_MTC2(sxy, 13);
                            GTE_NCLIP_N();
                            GTE_MFC2(m, 24);
                            if (m > 0) {
                                goto next;
                            }
                        }
                    } else if (!RndFaceIsFront(&v[0], &v[1], &v[3]) &&
                               !RndFaceIsFront(&v[2], &v[3], &v[1])) {
                        goto next;
                    }
                } else {
                    if (!any) {
                        int m;

                        GTE_MFC2(m, 24);
                        if (m < 0) {
                            goto next;
                        }
                    } else if (!RndFaceIsFront(&v[0], &v[1], &v[2])) {
                        goto next;
                    }
                }
            }
            if (quad) {
                if (!RndFaceOnScreen(&v[0], &v[1], &v[2], &v[3])) {
                    goto next;
                }
            } else {
                if (!RndFaceOnScreen(&v[0], &v[1], &v[2], &v[2])) {
                    goto next;
                }
            }
            {
                Tex65 *t;
                int sh = fl & 0x10;
                u32 a, b, c;

                g_rnd65->m_semiTrans = fl & 0x40;
                g_rnd65->m_gouraud = sh;
                g_rnd65->m_depthBias = (int)(fl << 30) >> 25;
                t = (Tex65 *)(texs + ((u16 *)f)[1]);
                if (sh) {
                    int *cs = t->m_colors;
                    if (wide) {
                        cs = *(int **)(f + 8);
                    }
                    int c0 = cs[0];
                    int c1 = cs[1];
                    int c2 = cs[2];
                    int c3 = cs[3];
                    v[0].m_08 = c0;
                    v[1].m_08 = c1;
                    v[2].m_08 = c2;
                    v[3].m_08 = c3;
                } else {
                    int col;
                    if (wide) {
                        col = *(int *)(f + 8);
                    } else {
                        col = t->m_colors[0];
                    }
                    v[0].m_08 = col;
                    v[1].m_08 = col;
                    v[2].m_08 = col;
                    v[3].m_08 = col;
                }
                a = t->m_00;
                b = t->m_04;
                c = t->m_08;
                g_rnd65->m_clut = a >> 16;
                g_rnd65->m_tpage = b >> 16;
                v[0].m_10b[0] = a;
                v[1].m_10b[0] = b;
                v[2].m_10b[0] = c;
                v[0].m_10b[2] = a >> 8;
                v[1].m_10b[2] = b >> 8;
                v[2].m_10b[2] = c >> 8;
                u32 c3 = c >> 16;

                if (quad) {
                    v[3].m_10b[0] = c3;
                    v[3].m_10b[2] = c >> 24;
                    RndSubdivQuad(&v[0], &v[1], &v[2], &v[3]);
                    RndDrawEdges(&v[0], 4);
                } else {
                    RndSubdivTri(&v[0], &v[1], &v[2]);
                    RndDrawEdges(&v[0], 3);
                }
            }
        next:
            j++;
            f += step;
        } while (j < nf);
    }
    gPacketNext = g_rnd65->m_packet;
    GTE_CTC2(za, 29);
    GTE_CTC2(zb, 30);
}

/* An edge drawn as a quadrangle: a and b, each moved a pixel up and down on
 * the screen (the screen position's y) and 0xA00 deeper. */
// Each end's words are read into locals once (the same four reused for b)
// and stored into both vertices that share them, in the original's order.
void RndDrawEdge(RenderVertex *a, RenderVertex *b) {
    RenderVertex q[4];
    int c, w, z, p;

    w = a->m_08;
    c = a->m_0C;
    z = a->m_10;
    q[0].m_08 = w;
    q[3].m_08 = w;
    q[0].m_10 = z;
    q[3].m_10 = z;
    q[0].m_0C = c - 0x10000;
    q[3].m_0C = c + 0x10000;
    p = a->m_04 + 0xA000000;
    q[0].m_04 = p;
    q[3].m_04 = p;
    w = b->m_08;
    c = b->m_0C;
    z = b->m_10;
    p = b->m_04 + 0xA000000;
    q[1].m_04 = p;
    q[2].m_04 = p;
    q[1].m_08 = w;
    q[1].m_0C = c - 0x10000;
    q[1].m_10 = z;
    q[2].m_08 = w;
    q[2].m_0C = c + 0x10000;
    q[2].m_10 = z;
    RndDrawQuad(&q[0], &q[1], &q[2], &q[3]);
}

void RndDrawEdges(RenderVertex *v, int n) {
    RenderVertex *p = v;

    n--;
    do {
        if (!(p[0].m_10b[1] | p[1].m_10b[1])) {
            RndDrawEdge(p, p + 1);
        }
        p++;
    } while (--n);
    if (!(v->m_10b[1] | p->m_10b[1])) {
        RndDrawEdge(v, p);
    }
}

/* v shifted, all three components alike, so the largest has 10 leading zero
 * (or one) bits: the GTE's count of each, the least of them. */
// Each component shifted in place in both branches: the branches' identical
// stores are cross-jumped into one tail, as the original's. With the shifted
// values in locals and stored once after the if, x and z took other registers.
void VecShiftTo22Bits(Vector3 *v) {
    int n;
    int t;

    GTE_LZC(n, v->vx);
    GTE_LZC(t, v->vy);
    if (t < n) {
        n = t;
    }
    GTE_LZC(t, v->vz);
    if (t < n) {
        n = t;
    }
    n = 32 - n;
    if (n) {
        n -= 10;
        if (n < 0) {
            n = -n;
            v->vx <<= n;
            v->vy <<= n;
            v->vz <<= n;
        } else if (n > 0) {
            v->vx >>= n;
            v->vy >>= n;
            v->vz >>= n;
        }
    }
}

/* The subdivisions' tables, this file's .data (0x800C8D5C) */
s8 gSubdivTriTurns[8] = {0, 1, 0, 2, 2, 1, 0, 0};
s8 gSubdivTriSplit[8] = {0, 0, 1, 0, 1, 1, 2, 0};
s8 gSubdivQuadTurns[16] = {0, 1, 0, 2, 0, 1, 0, 3, 3, 1, 3, 2, 2, 1, 0, 0};
s8 gSubdivQuadSplit[16] = {0, 0, 1, 0, 2, 1, 3, 0, 1, 2, 3, 1, 3, 3, 4, 0};
