#include "common.h"
#include "psyq.h"
#include "gte.h"
#include "langimg/ui.h"
#include "langimg/mesh.h"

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

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_52b", func_8007A198);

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
