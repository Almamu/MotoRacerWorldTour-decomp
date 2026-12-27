#include "common.h"
#include "psyq.h"
#include "mulshift.h"
#include "gte.h"
#include "langimg/ui.h"
#include "langimg/anim.h"
#include "langimg/backdrop.h"
#include "langimg/vecmath.h"
#include "langimg/camera.h"
#include "langimg/render.h"
#include "langimg/screen.h"
#include "match.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "stdarg.h"
#include "langimg/cobjet.h"
#include "langimg/frame.h"
#include "langimg/strutil.h"
#include "langimg/archive.h"
#include "langimg/bitstream.h"
#include "langimg/plane.h"
#include "langimg/vrm.h"

/* The backdrop (the old chunk_64's tail, after the animations' file's deferred inlines;
 * docs/matching/issue-65-langimg-chunk64.md) and what chunk_65 held: one file, whose data
 * the colours start (docs/source_files.md). */

// The identity, rows from the diagonal out
static inline void IdentMat64(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][2] = 0x1000;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

static inline void ZeroVec64(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void CopyVec64(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The backdrop's matrix: no rotation, its position seen from the camera scaled
 * by its factors, then moved back by the camera's position. */
void BackdropMatrix(Backdrop *o, MATRIX *m) {
    Vector3 c;
    Vector3 v;
    int x, y, z;

    ZeroVec64(&c);
    if (gCamera) {
        CopyVec64(&c, &gCamera->m_pos);
    }
    x = c.vx - o->m_posX;
    y = c.vy - o->m_posY;
    z = c.vz - o->m_posZ;
    x = MULSHIFT(x, o->m_1C, 12);
    y = MULSHIFT(y, o->m_20, 12);
    z = MULSHIFT(z, o->m_1C, 12);
    v.vx = x * o->m_24 / o->m_04;
    v.vy = y * o->m_24 / o->m_08;
    v.vz = z * o->m_24 / o->m_04;
    VecAdd(&v, &c);
    {
        int tx = v.vx;
        int ty = v.vy;
        int tz = v.vz;

        IdentMat64(m);
        m->t[0] = tx;
        m->t[1] = ty;
        m->t[2] = tz;
    }
}

// The polygon a of n points clipped against a plane (each point's distance to it
// in m_10's high half) into b: the new count (hand-written, config/langimg/handwritten.txt)
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_65", ClipPolygonPlane);

// Matched from 118 off aligned. What it took: each packet loop's loaded values as block
// locals set once (three per group, each dying once, so local alloc gives them $v0, $v1, $a0
// and the packet's copy rr $a1, ahead of the loop's givs), rr = pk where the original copies
// it, the fields stored through ((GT3_64 *)pk)-> and the texture's as uv0, uv1, uv2, tpage,
// clut (which gives loop.c's address givs the original's three pointers), ADD_PRIM_E (no
// do { } while (0) to weigh rr's uses) and the entry's index set at the top of each body (so
// its addiu is hoisted before the length's constant); the face's last two colours in block
// locals; the plane loop's own counter j and its own swap pointer s; the first point's
// address read in both lwc2s (*pts), so reload loads it once into $s7 as the original's.
// A clipped vertex, 20 bytes: the view-space point (the screen position at 0 once projected)
struct Clip64 {
    int m_00, m_04, m_08;
    int m_color; // the colour
    union {
        int w;
        struct {
            u16 uv;
            short d; // the distance to the plane clipped against
        } h;
    } m_10;
};
// The packets: a 3-byte link and a length, then words
struct GT3_64 {
    u8 m_00[3];
    u8 len;
    int c0, xy0;
    u16 uv0, clut;
    int c1, xy1;
    u16 uv1, tpage;
    int c2, xy2;
    u16 uv2, pad;
};
struct FT3_64 {
    u8 m_00[3];
    u8 len;
    int c0, xy0;
    u16 uv0, clut;
    int xy1;
    u16 uv1, tpage;
    int xy2;
    u16 uv2, pad;
};
struct G3_64 {
    u8 m_00[3];
    u8 len;
    int c0, xy0, c1, xy1, c2, xy2;
};
struct F3_64 {
    u8 m_00[3];
    u8 len;
    int c0, xy0, xy1, xy2;
};

extern "C" {
int ClipPolygonPlane(Clip64 *a, Clip64 *b, int n);
}

// The colour matrix times IR, nothing added (mvmva 1, 2, 3, 3, 0), without the nops
#define GTE_MVMVA_CIR_B() __asm__ volatile(".word 0x4A4DE012")

/* A face drawn: its points transformed, clipped against the four planes in the scratchpad
   at 0x1F800010 (dropped if all are out), projected and drawn as a fan of triangles. */
void BackdropDrawFace(void *o, BackdropFace *f) {
    Clip64 a[9];
    Clip64 b[9];
    Clip64 *v, *w, *t;
    int **pts = (int **)0x1F800000;
    u32 fl;
    int n, k, gour, x, y, cnt, i, d;
    int *pl;
    int xy;
    u8 *pk;
    int abr, tp, cl;
    u_long *ot0;
    int e;

    fl = f->m_flags;
    n = ((fl >> 27) & 3) + 1;
    k = n;
    v = a;
    GTE_LWC2(0, 0, *pts);
    GTE_LWC2(1, 4, *pts);
    do {
        GTE_MVMVA_LV0TR();
        k--;
        pts++;
        if (k) {
            int *q = *pts;
            x = q[0];
            y = q[1];
        }
        GTE_SWC2(9, 0, v);
        GTE_SWC2(10, 4, v);
        GTE_SWC2(11, 8, v);
        GTE_MTC2(x, 0);
        GTE_MTC2(y, 1);
        v++;
    } while (k);

    a[0].m_10.h.uv = f->m_uv0;
    a[1].m_10.h.uv = f->m_uv1;
    a[2].m_10.h.uv = f->m_uv2;
    a[3].m_10.h.uv = f->m_uv3;
    gour = fl & 4;
    if (gour) {
        int *c = (int *)f->m_color;
        int c0 = c[0];
        int c1 = c[1];
        a[0].m_color = c0 & 0xF7FFFFFF;
        a[1].m_color = c1 & 0xF7FFFFFF;
        {
            int c2 = c[2];
            int c3 = c[3];
            a[2].m_color = c2 & 0xF7FFFFFF;
            a[3].m_color = c3 & 0xF7FFFFFF;
        }
    } else {
        int c = f->m_color & 0xF7FFFFFF;
        a[0].m_color = c;
        a[1].m_color = c;
        a[2].m_color = c;
        a[3].m_color = c;
    }

    v = a;
    w = b;
    i = 4;
    pl = (int *)0x1F800010;
    do {
        int b;
        y = pl[0];
        b = pl[1];
        GTE_CTC2(y, 16);
        GTE_CTC2(b, 17);
        int j = n;
        cnt = 0;
        t = v;
        do {
            GTE_LWC2(9, 0, t);
            GTE_LWC2(10, 4, t);
            GTE_LWC2(11, 8, t);
            j--;
            t++;
            GTE_MVMVA_CIR_B();
            GTE_MFC2(d, 25);
            t[-1].m_10.h.d = d;
            if (d < 0) {
                cnt++;
            }
        } while (j);
        if (!cnt) {
            return;
        }
        if (cnt != n) {
            n = ClipPolygonPlane(v, w, n);
            if (!n) {
                return;
            }
            Clip64 *s = v;
            v = w;
            w = s;
        }
        pl += 2;
    } while (--i);

    w = v;
    i = n;
    xy = (u16)v->m_00 + (v->m_04 << 16);
    do {
        GTE_MTC2(xy, 0);
        GTE_LWC2(1, 8, w);
        GTE_RTPS();
        i--;
        xy = (u16)w[1].m_00 + (w[1].m_04 << 16);
        GTE_SWC2(14, 0, w);
        w++;
    } while (i);

    w = v;
    v++;
    n -= 2;
    abr = (int)(fl << 19) >> 30;
    pk = gPacketNext;
    tp = f->m_tpage;
    cl = f->m_clut;
    ot0 = gOt;
    if (fl & 1) {
        if (gour) {
            do {
                u8 *rr;
                e = abr + 0x8BE;
                do {
                    ((GT3_64 *)pk)->len = 9;
                } while (0);
                {
                    int e0 = w->m_color;
                    int e1 = v[0].m_color;
                    int e2 = v[1].m_color;
                    ((GT3_64 *)pk)->c0 = e0;
                    ((GT3_64 *)pk)->c1 = e1;
                    ((GT3_64 *)pk)->c2 = e2;
                }
                {
                    int e0 = w->m_00;
                    int e1 = v[0].m_00;
                    int e2 = v[1].m_00;
                    ((GT3_64 *)pk)->xy0 = e0;
                    ((GT3_64 *)pk)->xy1 = e1;
                    ((GT3_64 *)pk)->xy2 = e2;
                }
                {
                    int e0 = w->m_10.w;
                    int e1 = v[0].m_10.w;
                    int e2 = v[1].m_10.w;
                    rr = pk;
                    ((GT3_64 *)pk)->uv0 = e0;
                    ((GT3_64 *)pk)->uv1 = e1;
                    ((GT3_64 *)pk)->uv2 = e2;
                }
                ((GT3_64 *)pk)->tpage = tp;
                ((GT3_64 *)pk)->clut = cl;
                pk += sizeof(GT3_64);
                ADD_PRIM_E(&ot0[e], rr);
                v++;
            } while (--n);
        } else {
            do {
                u8 *rr;
                e = abr + 0x8BE;
                ((FT3_64 *)pk)->len = 7;
                ((FT3_64 *)pk)->c0 = w->m_color;
                {
                    int e0 = w->m_00;
                    int e1 = v[0].m_00;
                    int e2 = v[1].m_00;
                    ((FT3_64 *)pk)->xy0 = e0;
                    ((FT3_64 *)pk)->xy1 = e1;
                    ((FT3_64 *)pk)->xy2 = e2;
                }
                {
                    int e0 = w->m_10.w;
                    int e1 = v[0].m_10.w;
                    int e2 = v[1].m_10.w;
                    rr = pk;
                    ((FT3_64 *)pk)->uv0 = e0;
                    ((FT3_64 *)pk)->uv1 = e1;
                    ((FT3_64 *)pk)->uv2 = e2;
                }
                ((FT3_64 *)pk)->tpage = tp;
                ((FT3_64 *)pk)->clut = cl;
                pk += sizeof(FT3_64);
                ADD_PRIM_E(&ot0[e], rr);
                v++;
            } while (--n);
        }
    } else {
        if (gour) {
            do {
                u8 *rr;
                e = abr + 0x8BE;
                ((G3_64 *)pk)->len = 6;
                {
                    int e0 = w->m_color;
                    int e1 = v[0].m_color;
                    int e2 = v[1].m_color;
                    rr = pk;
                    ((G3_64 *)pk)->c0 = e0;
                    ((G3_64 *)pk)->c1 = e1;
                    ((G3_64 *)pk)->c2 = e2;
                }
                {
                    int e0 = w->m_00;
                    int e1 = v[0].m_00;
                    int e2 = v[1].m_00;
                    ((G3_64 *)pk)->xy0 = e0;
                    ((G3_64 *)pk)->xy1 = e1;
                    ((G3_64 *)pk)->xy2 = e2;
                }
                pk += sizeof(G3_64);
                ADD_PRIM_E(&ot0[e], rr);
                v++;
            } while (--n);
        } else {
            do {
                u8 *rr;
                e = abr + 0x8BE;
                ((F3_64 *)pk)->len = 4;
                ((F3_64 *)pk)->c0 = v[0].m_color;
                {
                    int e0 = w->m_00;
                    int e1 = v[0].m_00;
                    int e2 = v[1].m_00;
                    rr = pk;
                    ((F3_64 *)pk)->xy0 = e0;
                    ((F3_64 *)pk)->xy1 = e1;
                    ((F3_64 *)pk)->xy2 = e2;
                }
                pk += sizeof(F3_64);
                ADD_PRIM_E(&ot0[e], rr);
                v++;
            } while (--n);
        }
    }
    gPacketNext = pk;
}

// vrm.h's (uninitialized: this file's .sbss, docs/data_map.md ".bss")
int D_800CBE6C, D_800CBE70, D_800CBE74, D_800CBE78, D_800CBE7C;
VrmChunk *gVrmChunks;
char *gVrmData;
int gVrmChunkCount;
int D_800CBE8C;

/* The world's drawing and the render state (chunk_65), the VRM banks, the CD and the screen
 * (was chunk_66): one file of the original. Its data starts with the four colours a header's
 * unused table gives each file that includes it, then gRndSplitLength, which only the old
 * chunk_66 reads, before chunk_65's tables (docs/data_map.md;
 * docs/matching/issue-66-langimg-chunk65.md, issue-67-langimg-chunk66.md). */
static int sColours[4] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
// The render state's split length: read as a u16 (below), set as an int by chunk_28
int gRndSplitLength_def[2] __asm__("gRndSplitLength") = {80, 0x400100};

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
void SetDrawOffset(void *p, u_short *ofs);
void GteSetViewMatrix(MATRIX *m, int scale);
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
        GteSetViewMatrix(&mat, o->m_scale);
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
            mdl = ((Mdls65 *)gModels)->m_00[l->m_models[v]];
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
// 8 bytes of something a point indexes
struct Rec66 {
    int m_00, m_04;
};
Rec66 *WorldSetAnchor(int i, Rec66 *recs);
struct VPos66;
int RndFaceIsFront(VPos66 *a, VPos66 *b, VPos66 *c);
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
            pts = (Pt65 *)WorldSetAnchor(last, (Rec66 *)recs);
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
                    } else if (!RndFaceIsFront((VPos66 *)&v[0], (VPos66 *)&v[1], (VPos66 *)&v[3]) &&
                               !RndFaceIsFront((VPos66 *)&v[2], (VPos66 *)&v[3], (VPos66 *)&v[1])) {
                        goto next;
                    }
                } else {
                    if (!any) {
                        int m;

                        GTE_MFC2(m, 24);
                        if (m < 0) {
                            goto next;
                        }
                    } else if (!RndFaceIsFront((VPos66 *)&v[0], (VPos66 *)&v[1], (VPos66 *)&v[2])) {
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

/* Was chunk_66 (docs/matching/issue-67-langimg-chunk66.md) */

/* (docs/matching/issue-67-langimg-chunk66.md) */

extern "C" {
#define VCALLV1(o, i, a) \
    (((void (*)(void *, int))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta, a))

// sines and cosines by angle: each pair read as one word
extern int gSinCosTableW[] __asm__("gSinCosTable");

// A named item of a list
struct Item66 {
    int m_00;
    char m_name[1];
};

// A list of named items
struct List66 {
    Item66 **m_items;
    int m_count;
};

void func_800AC0B0(void *a, void *b);
void *func_800B5730(void *p, int size);
Vector3 *ApplyRotMatrixLV(Vector3 *a, Vector3 *b);

struct Root66 {
    char m_00[2];
};
void *memcpy(void *d, const void *s, unsigned int n);
int func_800955C4(List66 *l, char *name);

extern s8 D_800C9D74;
void *__builtin_new(unsigned int n);
void *malloc(unsigned int n);

#define VCALL2(o, i, a, b) \
    (((int (*)(void *, int, int))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta, a, b))

extern short gTanTable[];
void func_80096E28(short *a, Vector3 *v, int s);
}

extern "C" {
extern u16 gRndSplitLength;
long SetSp(long sp);
}
// A vertex's position (chunk_65's Vtx65)
struct VPos66 {
    short x, y, z;
};
// The rotation times V0, plus the translation (mvmva 1, 0, 0, 0, 0)
#define GTE_RTV0TR66() __asm__ volatile("nop\n\tnop\n\t.word 0x4A480012")
// The outer product of the rotation's diagonal and IR (op 1)
#define GTE_OP66() __asm__ volatile("nop\n\tnop\n\t.word 0x4B78000C")
// The rotation times IR (mvmva 1, 0, 3, 3, 0)
#define GTE_RTIR66() __asm__ volatile("nop\n\tnop\n\t.word 0x4A49E012")
// The light matrix times IR (mvmva 1, 1, 3, 3, 0)
#define GTE_LIR66() __asm__ volatile("nop\n\t.word 0x4A4BE012")
// The flags and MAC1 read in one statement: two registers live together
// (written as two moves, GCC gave them one register and the result $v0 first)
#define GTE_GET_FLAG_MAC1(f, m) __asm__ volatile("cfc2 %0, $31\n\tmfc2 %1, $25" : "=r"(f), "=r"(m))

/* Whether the face a, b, c faces the camera (WorldDrawObjects' test where a
 * point is off the screen and NCLIP can't tell): its normal (the cross product
 * of two edges, each normalised by VecShiftTo22Bits) through the rotation,
 * against a's position through the rotation and translation scaled by the
 * state's 0x24 (the light matrix holds it for the product): 1 when their
 * product is below 1. */
int RndFaceIsFront(VPos66 *a, VPos66 *b, VPos66 *c) {
    register RenderState *g asm("$25");
    int t;
    Vector3 e1;
    Vector3 e2;
    Vector3 n;
    int m[5];
    short q[4];
    int x, y;
    int f;

    GTE_LWC2(0, 0, a);
    GTE_LWC2(1, 4, a);
    GTE_RTV0TR66();
    GTE_CFC2(t, 0);
    m[0] = t;
    GTE_CFC2(t, 1);
    m[1] = t;
    GTE_CFC2(t, 2);
    m[2] = t;
    GTE_CFC2(t, 3);
    m[3] = t;
    GTE_CFC2(t, 4);
    m[4] = t;
    e1.vx = b->x - a->x;
    e1.vy = b->y - a->y;
    e1.vz = b->z - a->z;
    e2.vx = c->x - a->x;
    e2.vy = c->y - a->y;
    e2.vz = c->z - a->z;
    VecShiftTo22Bits(&e1);
    VecShiftTo22Bits(&e2);
    GTE_MFC2(x, 9);
    q[0] = x;
    GTE_MFC2(y, 10);
    q[1] = y;
    GTE_MFC2(x, 11);
    q[2] = x;
    t = e1.vx;
    GTE_CTC2(t, 0);
    t = e1.vy;
    GTE_CTC2(t, 2);
    t = e1.vz;
    GTE_CTC2(t, 4);
    t = e2.vx;
    GTE_MTC2(t, 9);
    t = e2.vy;
    GTE_MTC2(t, 10);
    t = e2.vz;
    GTE_MTC2(t, 11);
    GTE_OP66();
    GTE_CFC2(f, 31);
    GTE_MFC2(t, 25);
    n.vx = t;
    GTE_MFC2(t, 26);
    n.vy = t;
    GTE_MFC2(t, 27);
    n.vz = t;
    VecShiftTo22Bits(&n);
    GTE_LWC2(9, 0, &n.vx);
    GTE_LWC2(10, 0, &n.vy);
    GTE_LWC2(11, 0, &n.vz);
    t = m[0];
    GTE_CTC2(t, 0);
    t = m[1];
    GTE_CTC2(t, 1);
    t = m[2];
    GTE_CTC2(t, 2);
    t = m[3];
    GTE_CTC2(t, 3);
    t = m[4];
    GTE_CTC2(t, 4);
    GTE_RTIR66();
    q[0] = (q[0] * g->m_24) >> 8;
    q[2] = (q[2] * g->m_24) >> 8;
    t = *(int *)&q[0];
    GTE_CTC2(t, 8);
    t = *(int *)&q[2];
    GTE_CTC2(t, 9);
    GTE_CFC2(f, 31);
    GTE_LIR66();
    GTE_GET_FLAG_MAC1(y, x);
    return x < 1;
}

/* A track point moved into the camera's frame (the GTE's translation), and what
 * it indexes. ApplyRotMatrixLV returns its output (PsyQ's VECTOR *): declared
 * void, the rotated words were loaded into $v0 and $v1. The translation goes in
 * with three ctc2s, its words read into fresh locals in the order y, z, x. */
Rec66 *WorldSetAnchor(int i, Rec66 *recs) {
    Vector3 v;
    int x;
    int y;
    int z;
    WorldBlock *p;
    Camera *c = gCamera;

    y = -c->m_pos.vy >> 5;
    p = &gRace->m_world->m_blocks[i];
    x = p->m_x << 12;
    z = p->m_z << 12;
    x -= c->m_pos.vx;
    z -= c->m_pos.vz;
    v.vy = y;
    v.vx = x >> 5;
    v.vz = z >> 5;
    ApplyRotMatrixLV(&v, &v);
    {
        int ty = v.vy;
        int tz = v.vz;
        int tx = v.vx;
        GTE_CTC2(tx, 5);
        GTE_CTC2(ty, 6);
        GTE_CTC2(tz, 7);
    }
    return &recs[p->m_idx];
}

/* The models drawn through chunk_65's renderer: its state set up in the
 * scratchpad from the screen (4 subdivisions, 5 for some views of the run),
 * the rotation and translation doubled for it, the stack moved into the
 * scratchpad around WorldDrawObjects, then the matrix put back. */
void WorldDraw(void) {
    register RenderState *g asm("$25");
    Screen *sc;
    Race *r;
    int r0, r1, r2, r3, r4, t0, t1, t2;
    int m;
    int x, y;
    long sp;

    // The state's address set in $t9 by an asm: assigned in C, the screen's
    // pointer is loaded before the prologue and the registers move
    __asm__ volatile("lui $25, 0x1F80");
    sc = gScreen;
    x = sc->x;
    g->m_x0 = x;
    y = sc->y;
    g->m_y0 = y;
    x += sc->w;
    g->m_x1 = x;
    y += sc->h;
    g->m_y1 = y;
    g->m_packet = gPacketNext;
    g->m_freeVtx = (RenderVertex *)0x1F800028;
    g->m_ot = gOt + 1;
    g->m_subdivLeft = 4;
    {
        int a = sc->m_F8;

        g->m_1E = a;
    }
    {
        int b = sc->m_FA;

        g->m_20 = b;
    }
    g->m_splitLength = gRndSplitLength;
    g->m_24 = *(u16 *)&sc->m_lens.m_4C;
    r = gRace->m_race;
    if (!(r->m_00 & 0xA8)) {
        if (r->m_10->m_state == 5) {
            g->m_subdivLeft = 5;
        } else {
            int v = gRace->m_430[0];

            if (v < 9) {
                if (!(v < 7)) {
                    g->m_subdivLeft = 5;
                }
            }
        }
    }
    GTE_CTC2(0, 27);
    GTE_CTC2(0, 28);
    GTE_CFC2(r0, 0);
    GTE_CFC2(r1, 1);
    GTE_CFC2(r2, 2);
    GTE_CFC2(r3, 3);
    GTE_CFC2(r4, 4);
    GTE_CFC2(t0, 5);
    GTE_CFC2(t1, 6);
    GTE_CFC2(t2, 7);
    m = 0x7FFF7FFF;
    {
        int a = (r0 & m) << 1;
        int b = (r1 & m) << 1;
        int c = (r2 & m) << 1;
        int d = (r3 & m) << 1;
        int e = r4 << 1;
        int f = t0 << 1;
        int h = t1 << 1;
        int k = t2 << 1;

        GTE_CTC2(a, 0);
        GTE_CTC2(b, 1);
        GTE_CTC2(c, 2);
        GTE_CTC2(d, 3);
        GTE_CTC2(e, 4);
        GTE_CTC2(f, 5);
        GTE_CTC2(h, 6);
        GTE_CTC2(k, 7);
    }
    sp = SetSp(0x1F8003F0);
    WorldDrawObjects();
    SetSp(sp);
    GTE_CTC2(r0, 0);
    GTE_CTC2(r1, 1);
    GTE_CTC2(r2, 2);
    GTE_CTC2(r3, 3);
    GTE_CTC2(r4, 4);
    GTE_CTC2(t0, 5);
    GTE_CTC2(t1, 6);
    GTE_CTC2(t2, 7);
}

/* The index of the item with this name (any case), or -1. */
int func_800955C4(List66 *l, char *name) {
    char buf[257];
    int r = -1;
    int i;

    strncpy(buf, name, 256);
    buf[256] = 0;
    strupr(buf);
    if (l->m_items) {
        for (i = 0; r == -1 && i < l->m_count; i++) {
            if (l->m_items[i] && l->m_items[i]->m_name && !stricmp(buf, l->m_items[i]->m_name)) {
                r = i;
            }
        }
    }
    return r;
}

/* The constructor. */
void ScreenInit(Screen *o) {
    o->m_44 = 1;
    o->x = 0x7FFFFFFF;
    o->y = 0x7FFFFFFF;
    o->w = 0x7FFFFFFF;
    o->h = 0x7FFFFFFF;
    o->m_areaW = 0;
    o->m_areaH = 0;
    o->m_F8 = 0;
    o->m_FA = 0;
    o->m_FC = 0;
    o->m_FE = 0;
    o->m_depthPlaced = 0;
    o->m_40 = 0;
    o->m_placed = 0;
    o->m_48 = 0;
    o->m_ot = 0;
    o->m_94 = 0;
    o->m_prev = 0;
    o->m_nbLeft = 0;
    o->m_nbRight = 0;
    o->m_nbAbove = 0;
    o->m_nbBelow = 0;
    o->m_posX = 0x7FFFFFFF;
    o->m_posY = 0x7FFFFFFF;
    o->m_width = 0x7FFFFFFF;
    o->m_height = 0x7FFFFFFF;
    o->m_gapLeft = 0;
    o->m_gapRight = 0;
    o->m_gapAbove = 0;
    o->m_gapBelow = 0;
    o->m_marginLeft = 0;
    o->m_marginRight = 0;
    o->m_marginTop = 0;
    o->m_marginBottom = 0;
    o->m_4C = 0x110;
    o->m_camera = 0;
    o->m_F0 = 0x276000;
    o->m_F4 = 0x276000;
    o->m_depth = 0;
    o->m_depthScale = 0;
    o->m_depthStart = 0x1000;
    o->m_depthEnd = 0x1000;
}

int ScreenGetRect(Screen *o, RECT *r) {
    int ok = 0;

    if (o->m_placed) {
        r->x = o->x;
        r->y = o->y;
        r->w = o->w;
        r->h = o->h;
        ok = 1;
    }
    return ok;
}

/* The size set, if both are at least 2. */
int ScreenSetArea(Screen *o, int a, int b) {
    int r = 0;

    if (a >= 2 && b >= 2) {
        r = 1;
        o->m_areaW = a;
        o->m_areaH = b;
    }
    return r;
}

int ScreenSetLeft(Screen *o, Screen *a, int b) {
    o->m_nbLeft = a;
    o->m_gapLeft = b;
    o->m_placed = 0;
    return 1;
}

int ScreenSetRight(Screen *o, Screen *a, int b) {
    o->m_nbRight = a;
    o->m_gapRight = b;
    o->m_placed = 0;
    return 1;
}

int ScreenSetAbove(Screen *o, Screen *a, int b) {
    o->m_nbAbove = a;
    o->m_gapAbove = b;
    o->m_placed = 0;
    return 1;
}

int ScreenSetBelow(Screen *o, Screen *a, int b) {
    o->m_nbBelow = a;
    o->m_gapBelow = b;
    o->m_placed = 0;
    return 1;
}

int ScreenSetPrev(Screen *o, Screen *a) {
    o->m_prev = a;
    o->m_placed = 0;
    return 1;
}

int ScreenSetWidth(Screen *o, int a) {
    o->m_width = a;
    o->m_placed = 0;
    return 1;
}

int ScreenSetHeight(Screen *o, int a) {
    o->m_height = a;
    o->m_placed = 0;
    return 1;
}

int ScreenSetX(Screen *o, int a) {
    o->m_posX = a;
    o->m_placed = 0;
    return 1;
}

int ScreenSetY(Screen *o, int a) {
    o->m_posY = a;
    o->m_placed = 0;
    return 1;
}

int ScreenSetMarginLeft(Screen *o, int a) {
    o->m_marginLeft = a;
    o->m_placed = 0;
    return 1;
}

int ScreenSetMarginRight(Screen *o, int a) {
    o->m_marginRight = a;
    o->m_placed = 0;
    return 1;
}

int ScreenSetMarginTop(Screen *o, int a) {
    o->m_marginTop = a;
    o->m_placed = 0;
    return 1;
}

int ScreenSetMarginBottom(Screen *o, int a) {
    o->m_marginBottom = a;
    o->m_placed = 0;
    return 1;
}

/* At least 2 by 2. */
void ScreenRectMin(RECT *r) {
    if (r->w < 2) {
        r->w = 2;
    }
    if (r->h < 2) {
        r->h = 2;
    }
}

int func_800958D8(Screen *o) {
    return 1;
}

/* Placed after the one before it (m_50), if that one is placed. */
int ScreenPlaceDepth(Screen *o) {
    o->m_depthPlaced = 1;
    if (o->m_prev) {
        if (o->m_prev->m_depthPlaced) {
            o->m_depthStart = o->m_prev->m_depthEnd + 0x1000;
        } else {
            o->m_depthPlaced = 0;
        }
    } else {
        o->m_depthStart = 0;
    }
    o->m_depthEnd = o->m_depthStart + o->m_depth;
    return 1;
}

/* Placed against its neighbours (m_54 left, m_58 right, m_5C above, m_60
 * below) or by its sizes and positions (0x7FFFFFFF when unset), then its
 * edges and centre; m_38 cleared if a neighbour isn't placed yet. */
// A size: absolute above 1.0 (16.16), else a fraction of the whole, stored in *out. Storing in
// each arm (not returning the value) makes a later read of the field a load: the original's
// lhu after the join where the two stores were cross-jumped into one.
static inline void SizeTo66(short *out, int v, int *whole, int d) {
    if (v > 0x10000) {
        *out = v >> 16;
    } else {
        *out = v * (*whole - d) >> 16;
    }
}
// The same, returned
static inline int Size66(int v, int *whole, int d) {
    if (v > 0x10000) {
        return v >> 16;
    }
    return v * (*whole - d) >> 16;
}

// Each leaf stores rc.w (rc.h) itself: jump2 cross-jumps those stores into the shared one
// the original's leaves jump to. A failed neighbour's block is the right (below) one's else, a
// leaf without neighbours keeps its x (y) in an int.
int ScreenPlace(Screen *o) {
    int r = 0;
    RECT rc;
    Screen *a, *b;
    short e;

    o->m_placed = 1;
    a = o->m_nbLeft;
    if (a) {
        b = o->m_nbRight;
        if (b) {
            if (!a->m_placed || !b->m_placed) {
                goto fail_x;
            }
            rc.x = o->m_gapLeft + (a->x + a->w);
            rc.w = b->x - o->m_gapRight - rc.x + 1;
        } else {
            if (!a->m_placed) {
                goto fail_x;
            }
            rc.x = o->m_gapLeft + (a->x + a->w);
            if (o->m_width != 0x7FFFFFFF) {
                rc.w = Size66(o->m_width, &o->m_areaW, 0);
            } else {
                rc.w = o->m_areaW - o->m_gapRight - rc.x;
            }
        }
    } else {
        Screen *c;

        c = o->m_nbRight;

        if (c) {
            if (c->m_placed) {
                e = c->x - o->m_gapRight;
                if (o->m_width != 0x7FFFFFFF) {
                    SizeTo66(&rc.w, o->m_width, &o->m_areaW, 0);
                    rc.x = e - rc.w + 1;
                } else if (o->m_posX != 0x7FFFFFFF) {
                    SizeTo66(&rc.x, o->m_posX, &o->m_areaW, 1);
                    rc.w = e - rc.x + 1;
                } else {
                    rc.x = o->m_gapLeft;
                    rc.w = e - rc.x + 1;
                }
            } else {
            fail_x:
                o->m_placed = 0;
            }
        } else {
            int x;

            if (o->m_posX != 0x7FFFFFFF) {
                x = Size66(o->m_posX, &o->m_areaW, 1);
            } else {
                x = o->m_gapLeft;
            }
            rc.x = x;
            if (o->m_width != 0x7FFFFFFF) {
                rc.w = Size66(o->m_width, &o->m_areaW, 0);
            } else {
                rc.w = o->m_areaW - o->m_gapRight - x;
            }
        }
    }

    if (o->m_placed) {
        a = o->m_nbAbove;
        if (a) {
            b = o->m_nbBelow;
            if (b) {
                if (!a->m_placed || !b->m_placed) {
                    goto fail_y;
                }
                rc.y = o->m_gapAbove + (a->y + a->h);
                rc.h = b->y - o->m_gapBelow - rc.y + 1;
            } else {
                if (!a->m_placed) {
                    goto fail_y;
                }
                rc.y = o->m_gapAbove + (a->y + a->h);
                if (o->m_height != 0x7FFFFFFF) {
                    rc.h = Size66(o->m_height, &o->m_areaH, 0);
                } else {
                    rc.h = o->m_areaH - o->m_gapBelow - rc.y;
                }
            }
        } else {
            Screen *c;

            c = o->m_nbBelow;

            if (c) {
                if (c->m_placed) {
                    int f = c->y - o->m_gapBelow;

                    if (o->m_height != 0x7FFFFFFF) {
                        SizeTo66(&rc.h, o->m_height, &o->m_areaH, 0);
                        rc.y = f - rc.h + 1;
                    } else if (o->m_posY != 0x7FFFFFFF) {
                        SizeTo66(&rc.y, o->m_posY, &o->m_areaH, 1);
                        rc.h = f - rc.y + 1;
                    } else {
                        rc.y = o->m_gapAbove;
                        rc.h = f - rc.y;
                    }
                } else {
                fail_y:
                    o->m_placed = 0;
                }
            } else {
                int y;

                if (o->m_posY != 0x7FFFFFFF) {
                    y = Size66(o->m_posY, &o->m_areaH, 1);
                } else {
                    y = o->m_gapAbove;
                }
                rc.y = y;
                if (o->m_height != 0x7FFFFFFF) {
                    rc.h = Size66(o->m_height, &o->m_areaH, 0);
                } else {
                    rc.h = o->m_areaH - o->m_gapBelow - y;
                }
            }
        }
    }
    if (o->m_placed) {
        r = 1;
        ScreenRectMin(&rc);
        o->x = rc.x;
        o->w = rc.w;
        o->y = rc.y;
        o->h = rc.h;
        o->m_left = rc.x + o->m_marginLeft;
        o->m_right = rc.x + rc.w - 1 - o->m_marginRight;
        o->m_top = rc.y + o->m_marginTop;
        o->m_bottom = rc.y + rc.h - 1 - o->m_marginBottom;
        o->m_FC = o->m_F8 = o->x + rc.w / 2;
        o->m_FE = o->m_FA = o->y + rc.h / 2;
    } else {
        o->x = 0;
        o->y = 0;
        o->w = 2;
        o->h = 2;
        o->m_left = 0;
        o->m_right = 1;
        o->m_top = 0;
        o->m_bottom = 1;
    }
    o->m_cx = (o->m_left + o->m_right) / 2;
    o->m_cy = (o->m_top + o->m_bottom) / 2;
    o->m_innerW = o->m_right - o->m_left + 1;
    o->m_innerH = o->m_bottom - o->m_top + 1;
    return r;
}

// The projection's derived values (chunk_65's LensUpdate, chunk_60's LensSetup)
static inline void Proj66Set(CameraLens *p) {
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

/* The view's projection given its size, then passed to its owner. */
void ScreenUpdateLens(Screen *o) {
    CameraLens *p = &o->m_lens;

    int x = o->w;
    int y = o->h;

    p->m_08 = x;
    p->m_0C = y;
    Proj66Set(p);
    o->m_F0 = p->m_3C << 12;
    if (o->m_camera) {
        o->m_camera->m_lens = p;
    }
}

/* The scale set (0x1555 when D_800C9D74 is set), then, for n > 0, the
 * object at 0x98 (made first if there's none) given n and x through its
 * third virtual function. Returns what that returned, or 0. */
// The scale stored in both branches (the stores cross-jumped into one, the
// value left in $v0 as the original's), and the object made inside the test
// of the one if, so r stays a variable to the shared return.
int ScreenAllocOt(Screen *o, int a, int n, int x) {
    int r = 0;
    CameraLens *s = &o->m_lens;

    if (D_800C9D74) {
        s->m_44 = 0x1555;
    } else {
        s->m_44 = 0x1000;
    }
    if (n > 0) {
        if (o->m_ot || (o->m_ot = OtBufferInit((OtBuffer *)__builtin_new(0x18)))) {
            r = VCALL2(o->m_ot, 2, n, x);
            s->m_1C = n;
        }
    }
    return r;
}

void ScreenFreeOt(Screen *o) {
    if (o->m_ot) {
        VCALLV1(o->m_ot, 1, 3);
    }
}

int ScreenSetDepth(Screen *o, int a) {
    o->m_depth = a;
    o->m_depthEnd = o->m_depthStart + a;
    if (a && o->m_ot) {
        o->m_depthScale = (o->m_ot->m_len << 18) / (a >> 6);
    } else {
        o->m_depthScale = 0;
    }
    o->m_depthPlaced = 0;
    return 1;
}

/* The entry with this id, or 0. */
VrmChunk *VrmFindChunk(int hash) {
    int i;
    VrmChunk *r = 0;

    for (i = 0; i < gVrmChunkCount; i++) {
        if (gVrmChunks[i].m_hash == hash) {
            r = &gVrmChunks[i];
            break;
        }
    }
    return r;
}

/* A pack loaded: its entries, an image sent to VRAM, the rest freed; the
 * LPAL entries' pointers made absolute. The count's and the entries'
 * stores are volatile so they keep their order, the entries' after h[1]'s
 * load, as the original's (for GCC the loads through h never alias the
 * globals, since h's base is the call's $v0). The entries' pointer e is set
 * only once: as a pseudo set once, sched1 raises its priority, and it goes
 * under DrawSync's $a0 = 0 as the original's. */
int VrmLoad(char *name) {
    int size;
    int *h = (int *)LoadFile(name, 0, &size);
    char *a;
    int y;
    char *b;
    int i;
    int n;
    int k;
    int e; // the entries
    int m;
    int d;
    int t;
    int r;
    int x;
    int m2;

    e = (int)(h + 2);
    gVrm = h;
    n = h[0];
    *(volatile int *)&gVrmChunkCount = n;
    /* The size cut to the image's end: size - (size - (x + 16)), which the
     * original computes. Written as one expression it folds to x + 16; with
     * the inner size updated in place (t) and the outer a copy (r), combine
     * can't substitute the copy across t's update. */
    t = size;
    k = h[1];
    *(VrmChunk *volatile *)&gVrmChunks = (VrmChunk *)e;
    m = n * 12;
    d = e + m;
    gVrmData = (char *)d;
    r = t;
    x = k + m;
    y = x + 8;
    a = (char *)h + y;
    y = x + 16;
    b = (char *)h + y;
    m2 = m + 16;
    k += m2;
    t -= k;
    size = r - t;
    DrawSync(0);
    func_800AC0B0(a, b);
    DrawSync(0);
    gVrm = func_800B5730(gVrm, size);
    for (i = 0; i < gVrmChunkCount; i++) {
        if (gVrmChunks[i].m_tag == VRM_TAG_LPAL) {
            int *p = (int *)(gVrmData + gVrmChunks[i].m_offset);

            p[2] = (int)gVrmData + p[2];
        }
    }
    return 1;
}

int VrmFree(void) {
    if (gVrm) {
        free(gVrm);
        gVrm = 0;
    }
    return 1;
}

// A sector (alignment unknown, so copied as bytes)
struct CdSector {
    u8 m_00[0x800];
};
// What CdReadVolume reads: sectors 16 and 17, then the root's directory record
struct CdVolumeRead {
    CdSector m_sectors[2];
    s8 m_root[0x35];
};

// The volume (0x800D2ED0-0x800D4788): file statics over 8 bytes, which GCC
// writes as .lcomm, so this file's .bss (docs/data_map.md, ".bss")
static CdSector gCdVolume;            // the volume descriptor kept
static CdVolumeRead gCdVolumeSectors; // the sectors read
static char gCdPath[0x83];            // the path, after the directory record read
// The volume descriptor's root directory record
#define gCdVolumeRoot ((s8 *)&gCdVolume + 0x9C)

/* The disc's sector 16 read and kept; the path reset to its root, after the
 * volume's name. */
int CdReadVolume(void) {
    if (!CdReadRawRetry(0x10, (u32 *)&gCdVolumeSectors, 2)) {
        return 0;
    }
    gCdVolume = gCdVolumeSectors.m_sectors[0];
    *(Root66 *)gCdPath = *(Root66 *)gCdRootPath;
    memcpy(gCdPath - 0x35, gCdVolumeRoot, gCdVolumeRoot[0x20] + 0x21);
    return 1;
}

// The root's path, "\\": what CdReadVolume copies (an inlined strcpy), after it
// in .rodata. Defined after the function so that it isn't folded into a copy.
extern "C" const char gCdRootPath[4] __attribute__((section(".rodata"))) = "\\";

/* The CD's shell open bit. */
int CdShellOpen(void) {
    u32 res[8];

    CdControlB(1, 0, (u_char *)res);
    return (res[0] >> 4) & 1;
}

/* n sectors read from pos: at double speed, until a disk error. */
int CdReadRaw(int pos, u32 *buf, int n) {
    u_char param[8];
    u_char res[8];
    CdlLOC loc;
    int i = 0;
    int r;

    param[0] = 0x80;
    if (!CdControlB(0xE, param, res)) {
        return 0;
    }
    CdIntToPos(pos, &loc);
    if (!CdControlB(6, (u_char *)&loc, res)) {
        return 0;
    }
    do {
        r = CdReady(0, res);
        if (r == 5) {
            return 0;
        }
        if (r == 1) {
            if (!CdGetSector(buf, 0x200)) {
                return 0;
            }
            buf += 0x200;
            i++;
        }
    } while (i < n);
    return CdControlB(9, 0, res) != 0;
}

/* A CD read, tried 20 times: the drive started again when its shell was
 * opened, and for the last ten tries. */
int CdReadRawRetry(int pos, u32 *buf, int n) {
    int tries = 20;
    int opened = 0;
    int ok;

    for (;;) {
        while (CdShellOpen()) {
            opened = 1;
        }
        if (opened || tries < 10) {
            CdInit();
            opened = 0;
        }
        ok = CdReadRaw(pos, buf, n);
        if (--tries < 0) {
            return 0;
        }
        if (ok) {
            return 1;
        }
    }
}

/* The stream emptied. */
void BitStreamClear(BitStream *b) {
    b->m_words = 0;
    b->m_blks = 0;
    b->m_word = 0;
    b->m_blk = 0;
    b->m_wordsLeft = 0;
    b->m_halvesLeft = 0;
    b->m_wordCount = 0;
    b->m_halfCount = 0;
    b->m_owned = 0;
    b->m_size = 0;
    b->m_mode = 0;
    BitStreamRewind(b);
}

/* Back to the start. */
void BitStreamRewind(BitStream *b) {
    b->m_bit = 0;
    b->m_word = b->m_words;
    b->m_blk = b->m_blks;
    b->m_wordsLeft = b->m_wordCount;
    b->m_halvesLeft = b->m_halfCount;
}

/* The stream over the blocks first, then the words (allocated if none are
 * given); its size, what fitted. The blocks' size rounded and their share
 * are variables of their own (with bytes and n reused, 13 off). */
int BitStreamAlloc(BitStream *b, u32 size, u32 *words, u32 cap, BitStreamBlock *blks, u32 bytes) {
    int left = (size >> 2) << 2;
    int n;
    u32 by;

    cap = (cap >> 2) << 2;
    by = (bytes >> 4) << 4;
    if (blks && by) {
        int h = by >> 2;
        int m;

        b->m_blks = blks;
        m = h < left ? h : left;
        b->m_halfCount = (u32)m >> 1;
        left -= m;
    }
    if (left) {
        if (words) {
            b->m_words = words;
            n = cap ? (cap < left ? cap : left) : left;
        } else {
            b->m_words = (u32 *)malloc(left);
            b->m_owned = 1;
            n = left;
        }
        b->m_wordCount = (u32)n >> 2;
        left -= n;
    }
    return b->m_size = size - left;
}

/* The destructor. */
void BitStreamFree(BitStream *b) {
    if (b->m_owned && b->m_words) {
        free(b->m_words);
        BitStreamClear(b);
    }
    BitStreamClear(b);
}

int BitStreamHasBuffer(BitStream *b) {
    int r = 0;

    if (b->m_words || b->m_blks) {
        r = 1;
    }
    return r;
}

/* At the end. */
int BitStreamAtEnd(BitStream *b) {
    int r = 0;

    if (!b->m_wordsLeft) {
        r = !b->m_halvesLeft;
    }
    return r;
}

int BitStreamTell(BitStream *b) {
    return b->m_size - BitStreamLeft(b);
}

int BitStreamLeft(BitStream *b) {
    return b->m_wordsLeft * 4 + b->m_halvesLeft * 2;
}

void BitStreamOpen(BitStream *b, int mode) {
    if (b->m_mode) {
        BitStreamClose(b);
    }
    BitStreamRewind(b);
    b->m_mode = mode;
    if (mode == 2) {
        BitStreamSetWord(b, 0);
    }
}

void BitStreamClose(BitStream *b) {
    b->m_mode = 0;
}

void BitStreamSetWord(BitStream *b, u32 v) {
    if (!BitStreamAtEnd(b)) {
        if (b->m_halvesLeft) {
            b->m_blk->m_lo = v;
            b->m_blk->m_hi = v >> 16;
        } else {
            *b->m_word = v;
        }
    }
}

u32 BitStreamGetWord(BitStream *b) {
    u32 r = 0;

    if (!BitStreamAtEnd(b)) {
        if (b->m_halvesLeft) {
            r = b->m_blk->m_lo | (b->m_blk->m_hi << 16);
        } else {
            r = *b->m_word;
        }
    }
    return r;
}

/* On to the next word. */
void BitStreamNextWord(BitStream *b) {
    if (!BitStreamAtEnd(b)) {
        if (b->m_halvesLeft) {
            b->m_halvesLeft -= 2;
            b->m_blk++;
        } else {
            b->m_wordsLeft--;
            b->m_word++;
        }
    }
}

/* n bits of v written. */
void BitStreamWrite(BitStream *b, int n, u32 v) {
    int pos = b->m_bit + n;
    u32 x;

    n = 32 - n;
    x = (v << n) >> n;
    BitStreamSetWord(b, BitStreamGetWord(b) | (x << b->m_bit));
    if (pos >= 32) {
        BitStreamNextWord(b);
        pos -= 32;
        BitStreamSetWord(b, b->m_bit ? x >> (32 - b->m_bit) : 0);
    }
    b->m_bit = pos;
}

/* n bits read, sign-extended. */
int BitStreamRead(BitStream *b, int n) {
    int pos = b->m_bit + n;
    u32 v = BitStreamGetWord(b) >> b->m_bit;

    if (pos >= 32) {
        BitStreamNextWord(b);
        pos -= 32;
        if (b->m_bit) {
            v |= BitStreamGetWord(b) << (32 - b->m_bit);
        }
    }
    b->m_bit = pos;
    n = 32 - n;
    return (int)(v << n) >> n;
}

/* s copied into d. */
void BitStreamCopy(BitStream *d, BitStream *s) {
    if (BitStreamHasBuffer(s)) {
        BitStreamOpen(d, 2);
        BitStreamRewind(s);
        while (!BitStreamAtEnd(d)) {
            BitStreamSetWord(d, BitStreamGetWord(s));
            BitStreamNextWord(d);
            BitStreamNextWord(s);
        }
        BitStreamRewind(d);
    }
}

/* v written with the first width of the list (to -1) it fits, after a 1 bit
 * (a 0 bit for each width it doesn't). */
// The range's two ends in locals (lo = -lim, hi = lim - 1), and the next
// width read in the loop's test: its copy into w goes in the back branch's
// delay slot, as the original's.
void BitStreamWriteVar(BitStream *b, int v, ...) {
    va_list ap;
    int w;

    va_start(ap, v);
    while ((w = va_arg(ap, int)) != -1) {
        int lim = 1 << (w - 1);
        int lo = -lim;
        int hi = lim - 1;

        if (v >= lo && v <= hi) {
            BitStreamWrite(b, 1, 1);
            BitStreamWrite(b, w, v);
            return;
        }
        BitStreamWrite(b, 1, 0);
    }
}

/* For each width of the list (to -1), a bit: when it's set, a value of that
 * width read. */
int BitStreamReadVar(BitStream *b, int n, ...) {
    int r = 0;
    int w = n;
    va_list ap;

    va_start(ap, n);
    while (w != -1) {
        if (BitStreamRead(b, 1)) {
            r = BitStreamRead(b, w);
            break;
        }
        w = va_arg(ap, int);
    }
    va_end(ap);
    return r;
}

/* A vector from an angle's sine and cosine, with s bits of fraction. */
void func_80096E28(short *a, Vector3 *v, int s) {
    int t = 0;

    if (*a >= 0) {
        t = gSinCosTableW[*a];
    }
    v->vx = ((t >> 16) << 18) >> (30 - s);
    v->vy = 0;
    v->vz = (t << 18) >> (30 - s);
}

Plane *PlaneInit(Plane *p) {
    p->m_n = 0;
    p->m_d = 0;
    p->m_flip = 0;
    return p;
}

/* The plane through v with the normal n. */
void PlaneSet(Plane *p, Vector3 *n, Vector3 *v) {
    Vector3 *d = p->m_n;
    int x = n->vx;
    int y = n->vy;
    int z = n->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
    PlaneSetPoint(p, v);
}

/* The plane's distance set from a point on it. */
void PlaneSetPoint(Plane *p, Vector3 *v) {
    int x = MULSHIFT(p->m_n->vx, v->vx, 26);
    int y = MULSHIFT(p->m_n->vy, v->vy, 26);
    int z = MULSHIFT(p->m_n->vz, v->vz, 26);

    p->m_d = -(x + y + z);
    p->m_flip = 0;
}

/* A point's distance from a plane, on x and z only. */
int PlaneDistXZ(Plane *p, Vector3 *v) {
    int d;

    if (p->m_flip) {
        d = MULSHIFT(v->vx, -p->m_n->vx, 26);
        d += MULSHIFT(v->vz, -p->m_n->vz, 26);
    } else {
        d = MULSHIFT(v->vx, p->m_n->vx, 26);
        d += MULSHIFT(v->vz, p->m_n->vz, 26);
    }
    return d + p->m_d;
}

/* A point's distance from a plane. */
int PlaneDist(Plane *p, Vector3 *v) {
    int vx = v->vx;
    int vy = v->vy;
    int vz = v->vz;
    int x = p->m_n->vx;
    int y = p->m_n->vy;
    int z = p->m_n->vz;

    if (p->m_flip) {
        x = -x;
        y = -y;
        z = -z;
    }
    return MULSHIFT(vx, x, 26) + MULSHIFT(vy, y, 26) + MULSHIFT(vz, z, 26) + p->m_d;
}

/* The kerning tables, the screen drawn to and the texture bank, this file's .data (0x800C8D8C) */
struct KernTables *gKernTables = 0;
Screen *gScreen = 0;
void *gVrm = 0;
