#include "common.h"
#include "psyq.h"
#include "gte.h"
#include "langimg/ui.h"
#include "langimg/mesh.h"
#include "langimg/cobjet.h"

/* A mesh's faces drawn, one function per kind of primitive: chunk_52's mesh code built with
 * -fmove-all-movables (docs/matching/issue-53-langimg-chunk52.md) */

extern "C" {
extern u8 *D_800C8C6C; // the primitive buffer's start this frame
extern int D_800C8C78; // the primitive buffer's size
void func_8007A6C4(MeshTri *t, SVECTOR *v, int n);
void func_8007A884(MeshTri *t, SVECTOR *v, int n);
void func_8007AA74(MeshTriG *t, SVECTOR *v, int n);
void func_8007AC90(MeshTriG *t, SVECTOR *v, int n);
void func_8007AED0(MeshQuadG *t, SVECTOR *v, int n);
void func_8007B164(MeshQuad *t, SVECTOR *v, int n);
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
// The mesh func_8007A198 draws
struct MeshCopies {
    short m_00; // its parts
    u8 m_02[0x16];
    u_long *m_18;   // each part's four points (SVECTORs)
    MeshQuad *m_1C; // each part's quad
    u8 m_20[8];
    MeshInst *m_28;
};

extern "C" {
extern int D_800CA7D8; // a racer object, declared small so its address is one la
void func_8001DFD8(int *r, int dist);
void func_8001E110(int *r);
void func_8001E1C8(int *r, u8 *s, int n, u8 *out, int stride);
}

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
// D_800C8C70 after the restores is sched2's. The light matrix set in two asm statements
// (SET_LIGHT_V2, a workaround: see there).
/* A mesh's copies drawn: its parts' points and quads copied to the scratchpad, the groups
 * the camera sees found, and each seen part's quad (POLY_FT4) drawn at each of its positions,
 * moved there with the GTE's translation. */
void func_8007A198(int *model, MATRIX *m) {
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
    func_8001DFD8(&D_800CA7D8, 0);
    func_8001E1C8(&D_800CA7D8, h->m_28->m_10, h->m_28->m_0B, (u8 *)d, 16);
    func_8001E110(&D_800CA7D8);
    c = D_800C8864;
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
    func_80098674(view, m, rp);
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
    func_8009887C(t, rp->t);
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

        ot = D_800CBDC0;
        p = (u_long *)D_800C8C70;
        last = D_800CBDC4->len;
        in = h->m_28;
        grp = in->m_00;
        parts = in->m_0A;
        pos = in->m_04;
        n = in->m_0B;
        cx = D_800C8864->m_pos.vx;
        cy = D_800C8864->m_pos.vy;
        cz = D_800C8864->m_pos.vz;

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
        D_800C8C70 = (u8 *)p;
    }
}

/* n flat triangles (POLY_F3) drawn, when the buffer has room: each projected, dropped when
 * the GTE flags an error or when it faces away (unless its bit 30 says otherwise; bit 7 then
 * halves its colour), linked at its average depth as func_80079C50's. */
void func_8007A6C4(MeshTri *t, SVECTOR *v, int n) {
    int used = D_800C8C70 - D_800C8C6C + 4;

    if (used + n * 4 < D_800C8C78) {
        u_long *p = (u_long *)D_800C8C70;
        int mask = 0x7FC7E000;
        MeshTri *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        int last = D_800CBDC4->len;
        u_long *ot = D_800CBDC0;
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
        D_800C8C70 = (u8 *)p;
    }
}

/* n semi-transparent flat triangles drawn as func_8007A6C4's, each with a draw mode packet
 * before it (its blending from the triangle's bits 5-6). */
void func_8007A884(MeshTri *t, SVECTOR *v, int n) {
    int used = D_800C8C70 - D_800C8C6C + 12;

    if (used + n * 4 < D_800C8C78) {
        u_long *p = (u_long *)D_800C8C70;
        int mask = 0x7FC7E000;
        MeshTri *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        int last = D_800CBDC4->len;
        u_long *ot = D_800CBDC0;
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
        D_800C8C70 = (u8 *)p;
    }
}

/* n Gouraud-shaded triangles (POLY_G3) drawn as func_8007A6C4's, all three colours halved
 * from behind. */
void func_8007AA74(MeshTriG *t, SVECTOR *v, int n) {
    int used = D_800C8C70 - D_800C8C6C + 4;

    if (used + n * 6 < D_800C8C78) {
        u_long *p = (u_long *)D_800C8C70;
        int mask = 0x7FC7E000;
        MeshTriG *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        int last = D_800CBDC4->len;
        u_long *ot = D_800CBDC0;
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
        D_800C8C70 = (u8 *)p;
    }
}

/* n semi-transparent Gouraud-shaded triangles drawn as func_8007AA74's, each with a draw mode
 * packet before it as func_8007A884's. */
void func_8007AC90(MeshTriG *t, SVECTOR *v, int n) {
    int used = D_800C8C70 - D_800C8C6C + 12;

    if (used + n * 6 < D_800C8C78) {
        u_long *p = (u_long *)D_800C8C70;
        int mask = 0x7FC7E000;
        MeshTriG *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        int last = D_800CBDC4->len;
        u_long *ot = D_800CBDC0;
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
        D_800C8C70 = (u8 *)p;
    }
}

/* n Gouraud-shaded quads (POLY_G4) drawn as func_8007B164's flat ones, all four colours halved
 * from behind. */
void func_8007AED0(MeshQuadG *t, SVECTOR *v, int n) {
    int used = D_800C8C70 - D_800C8C6C + 4;

    if (used + n * 8 < D_800C8C78) {
        u_long *p = (u_long *)D_800C8C70;
        int mask = 0x7FC7E000;
        MeshQuadG *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        SVECTOR *v2 = &v[c->m_04 & 0xFFFF];
        SVECTOR *v3 = &v[c->m_04 >> 16];
        int last = D_800CBDC4->len;
        u_long *ot = D_800CBDC0;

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
        D_800C8C70 = (u8 *)p;
    }
}

/* n flat quads (POLY_F4) drawn as func_8007A6C4's triangles: points 0, 1 and 3 projected, then
 * point 2; a quad whose first three points face away is tested again on its last three. */
void func_8007B164(MeshQuad *t, SVECTOR *v, int n) {
    int used = D_800C8C70 - D_800C8C6C + 4;

    if (used + n * 5 < D_800C8C78) {
        u_long *p = (u_long *)D_800C8C70;
        int mask = 0x7FC7E000;
        MeshQuad *c = t;
        SVECTOR *v0 = &v[c->m_00 & 0xFFFF];
        SVECTOR *v1 = &v[c->m_00 >> 16];
        SVECTOR *v2 = &v[c->m_04 & 0xFFFF];
        SVECTOR *v3 = &v[c->m_04 >> 16];
        int last = D_800CBDC4->len;
        u_long *ot = D_800CBDC0;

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
        D_800C8C70 = (u8 *)p;
    }
}
