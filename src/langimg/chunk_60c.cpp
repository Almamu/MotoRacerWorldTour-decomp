#include "common.h"
#include "psyq.h"
#include "gte.h"

/* chunk_60 from func_8008A91C on, cut after func_8008A70C (chunk_60b)
 * (docs/matching/issue-61-langimg-chunk60.md). */

extern "C" {
// A pool of 0x68-byte items
struct Pool60 {
    int m_00;
    u8 *m_items;
    u8 **m_free;
    short m_0C, m_0E;
};

struct Node60;
struct Ent60 {
    Ent60 *m_prev;
    Ent60 *m_next;
    u8 m_08[4];
    struct Node60 *m_0C[2]; // per parity: nodes given back to the list at 0x3C
    struct Node60 *m_14[2];
    struct Node60 *m_1C[2]; // and to the list at 0x4C
    struct Node60 *m_24[2];
    u16 m_frame; // 0x2C
    s8 m_done[2];
    u8 m_30[5];
    s8 m_35;
    u8 m_36;
    u8 m_37; // bits 0 and 1: kept for each parity
    int m_38;
    int *m_3C;
    short m_40; // its id
};

struct Cnt60 {
    u8 m_00[8];
    u16 m_08; // the frame
    u8 m_0A[2];
    u8 m_0C[0x20]; // its ids (Ids60)
    union {
        Ent60 *m_2C;          // the entries in use
        struct Pool60 m_pool; // in their pool
    };
    u8 m_3C[0x10]; // two lists (List60)
    u8 m_4C[0x10];
    short m_5C[8];
};

// A list of nodes
struct Node60 {
    int m_00;
    Node60 *m_next;
};
struct List60 {
    u8 m_00[2];
    short m_n;
    u8 m_04[4];
    Node60 **m_nodes;
};

struct Face60;
void func_8008A91C(Cnt60 *o, Ent60 *e, struct Face60 *f, int b);
void func_8008AF5C(Cnt60 *o);
}

// A face's textures: two words, two u16s and its colour
struct Uv60 {
    u32 m_00;
    u32 m_04;
    u16 m_08;
    u16 m_0A;
    u32 m_0C;
};
// What the model's faces index
struct Tex60 {
    u8 m_00[0x16];
    u8 m_16; // 1: the faces carry their colours (12 bytes each, not 8)
    u8 m_17[5];
    u8 *m_1C; // the faces' textures
};
struct Mdl60 {
    u8 m_00[0x28];
    Tex60 *m_28;
};
// A face: its flags, its texture's offset, its depth and colour (or colours)
struct Face60 {
    u16 m_00;
    u16 m_02;
    u32 m_04;
    u32 m_08;
};
// A face's node: its texture, the next, its flags, depth and the packet
struct Prim60 {
    Uv60 *m_00;
    Prim60 *m_04;
    int m_08;
    u32 m_0C;
    u32 m_10[13];
};

static inline Prim60 *Take60(List60 *l) {
    if (l->m_n == 0) {
        return 0;
    }
    return (Prim60 *)l->m_nodes[--l->m_n];
}

#ifdef NON_MATCHING
/* An entry's n faces made into packets, one list of each kind (flat or
 * shaded, three or four points), each node from its kind's pool; the lists
 * kept for this frame's parity, with whether a pool ran out.
 * Parked, 97 off (90 aligned), registers only, in the four cases' bodies: the flags
 * word takes a register after the packet's values where the original has
 * $v1 for it, which moves the rest. GCC's first scheduling pass reads the
 * flag bits before the packet's stores, so the last value read for them
 * can't have $v0. What it took to get here: the lists' heads and tails as
 * eight scalars, initialized where they're declared (spilled: the
 * original's reloads through $t9 are theirs, not an array's), each case's
 * values declared in its own block, the faces as a pointer parameter, the
 * packet's address taken before the pool's test, and the fail flag set in
 * each case before the jump out (more references: it takes $s3), and the
 * four-point mask in a variable of its own (computed into k it took $a1).
 * Now 49 aligned (the shaded quad's mask after its first colour). Its
 * c0 = c[0] in a do { } while (0) is the one instruction too many (a nop:
 * the mask is then scheduled after the colours' loads, not before them as in
 * the original); written plainly the count is right (400, 85 by position) and
 * that case's order is the original's, but the registers move (70 aligned):
 * the original computes each case's mask first, in $v1. */
void func_8008A91C(Cnt60 *o, Ent60 *e, Face60 *f, int n) {
    Prim60 *h0 = 0, *h1 = 0, *h2 = 0, *h3 = 0;
    Prim60 *t0 = 0, *t1 = 0, *t2 = 0, *t3 = 0;
    int full;
    int step;
    int fail = 0;
    int par;

    full = (*(Mdl60 **)(o->m_00 + 4))->m_28->m_16 == 1;
    step = 8;
    if (full) {
        step = 12;
    }
    do {
        u32 fl = f->m_00;
        u32 q = fl & 0xC;
        int k = q == 0xC;
        Uv60 *uv;

        if (fl & 0x10) {
            k |= 2;
        }
        uv = (Uv60 *)((*(Mdl60 **)(o->m_00 + 4))->m_28->m_1C + f->m_02);
        switch (k) {
        case 0: {
            Prim60 *p;
            u32 *pk;
            int code;
            int m;
            u32 w;
            u32 c0;
            u32 u0, u1;
            u16 u2;

            p = Take60((List60 *)o->m_3C);
            pk = p->m_10;
            if (!p) {
                fail = 1;
                goto done;
            }
            code = (fl & 0x40) ? 0x26 : 0x24;
            w = f->m_04;
            if (full) {
                c0 = f->m_08 | (code << 24);
            } else {
                c0 = uv->m_0C | (code << 24);
            }
            u0 = uv->m_00;
            u1 = uv->m_04;
            u2 = uv->m_08;
            do {
                pk[1] = c0;
            } while (0);
            ((u8 *)pk)[3] = 7;
            pk[3] = u0;
            pk[5] = u1;
            ((u16 *)pk)[14] = u2;
            m = (int)((fl << 30) & 0xC0000000) >> 9;
            if (fl & 0x100) {
                m |= 0x10;
            }
            if (fl & 0x80) {
                m |= 0x20;
            }
            p->m_08 = m;
            p->m_0C = w;
            p->m_00 = uv;
            if (!h0) {
                h0 = p;
            } else {
                t0->m_04 = p;
            }
            t0 = p;
            break;
        }
        case 1: {
            Prim60 *p;
            u32 *pk;
            int code;
            int m;
            u32 w;
            u32 c0;
            u32 u0, u1;
            u16 u2, u3;

            p = Take60((List60 *)o->m_3C);
            pk = p->m_10;
            if (!p) {
                fail = 1;
                goto done;
            }
            code = (fl & 0x40) ? 0x2E : 0x2C;
            w = f->m_04;
            if (full) {
                c0 = f->m_08 | (code << 24);
            } else {
                c0 = uv->m_0C | (code << 24);
            }
            u0 = uv->m_00;
            u1 = uv->m_04;
            u2 = uv->m_08;
            u3 = uv->m_0A;
            do {
                ((u8 *)pk)[3] = 9;
            } while (0);
            pk[1] = c0;
            pk[3] = u0;
            pk[5] = u1;
            ((u16 *)pk)[18] = u2;
            ((u16 *)pk)[14] = u3;
            m = (int)((fl << 30) & 0xC0000000) >> 9;
            if (fl & 0x100) {
                m |= 0x10;
            }
            if (fl & 0x80) {
                m |= 0x20;
            }
            p->m_08 = m;
            p->m_0C = w;
            p->m_00 = uv;
            if (!h1) {
                h1 = p;
            } else {
                t1->m_04 = p;
            }
            t1 = p;
            break;
        }
        case 2: {
            Prim60 *p;
            u32 *pk;
            int code;
            int m;
            u32 w;
            u32 *c;
            u32 c0, c1, c2;
            u32 u0, u1;
            u16 u2;

            p = Take60((List60 *)o->m_4C);
            pk = p->m_10;
            if (!p) {
                fail = 1;
                goto done;
            }
            code = (fl & 0x40) ? 0x36 : 0x34;
            w = f->m_04;
            c = &uv->m_0C;
            if (full) {
                c = (u32 *)f->m_08;
            }
            c1 = c[1];
            c0 = c[0];
            c2 = c[2];
            u0 = uv->m_00;
            u1 = uv->m_04;
            ((u8 *)pk)[3] = 9;
            u2 = uv->m_08;
            pk[3] = u0;
            pk[6] = u1;
            ((u16 *)pk)[18] = u2;
            pk[1] = c0 | (code << 24);
            pk[4] = c1;
            pk[7] = c2;
            m = (int)((fl << 30) & 0xC0000000) >> 9;
            if (fl & 0x100) {
                do {
                    m |= 0x10;
                } while (0);
            }
            if (fl & 0x80) {
                m |= 0x20;
            }
            p->m_08 = m;
            p->m_0C = w;
            p->m_00 = uv;
            if (!h2) {
                h2 = p;
            } else {
                t2->m_04 = p;
            }
            t2 = p;
            break;
        }
        case 3: {
            Prim60 *p;
            u32 *pk;
            int code;
            int m;
            u32 w;
            u32 *c;
            u32 c0, c1, c2, c3;
            u32 u0, u1;
            u16 u2, u3;

            p = Take60((List60 *)o->m_4C);
            pk = p->m_10;
            if (!p) {
                fail = 1;
                goto done;
            }
            code = (fl & 0x40) ? 0x3E : 0x3C;
            w = f->m_04;
            c = &uv->m_0C;
            if (full) {
                c = (u32 *)f->m_08;
            }
            do {
                c0 = c[0];
            } while (0);
            m = (int)((fl << 30) & 0xC0000000) >> 9;
            c1 = c[1];
            c2 = c[2];
            c3 = c[3];
            u0 = uv->m_00;
            u1 = uv->m_04;
            u2 = uv->m_08;
            u3 = uv->m_0A;
            ((u8 *)pk)[3] = 12;
            pk[3] = u0;
            pk[6] = u1;
            ((u16 *)pk)[24] = u2;
            ((u16 *)pk)[18] = u3;
            pk[1] = c0 | (code << 24);
            pk[4] = c1;
            pk[10] = c2;
            pk[7] = c3;
            if (fl & 0x100) {
                m |= 0x10;
            }
            if (fl & 0x80) {
                m |= 0x20;
            }
            p->m_08 = m;
            p->m_0C = w;
            p->m_00 = uv;
            if (!h3) {
                h3 = p;
            } else {
                t3->m_04 = p;
            }
            t3 = p;
            break;
        }
        }
        f = (Face60 *)((u8 *)f + step);
    } while (--n);
done:
    par = o->m_08 & 1;
    e->m_37 = (e->m_37 & ~(1 << par)) | (fail << par);
    e->m_0C[par] = (Node60 *)h0;
    e->m_14[par] = (Node60 *)h1;
    e->m_1C[par] = (Node60 *)h2;
    e->m_24[par] = (Node60 *)h3;
    if (h0) {
        t0->m_04 = 0;
    }
    if (h1) {
        t1->m_04 = 0;
    }
    if (h2) {
        t2->m_04 = 0;
    }
    if (h3) {
        t3->m_04 = 0;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_60c", func_8008A91C);
#endif

/* The entries of this frame not done yet for its parity, done. */
void func_8008AF5C(Cnt60 *o) {
    int par = o->m_08 & 1;
    Ent60 *p = o->m_2C;

    while (p) {
        if (p->m_frame == o->m_08 && !p->m_done[par]) {
            func_8008A91C(o, p, (Face60 *)p->m_38, p->m_35);
            p->m_done[par] = 1;
        }
        p = p->m_next;
    }
}

extern "C" {
struct Vec60 {
    int vx, vy, vz;
};
// A point of a group: its position at 0xC, where it is seen from the camera
// at 0x18
struct Pt60 {
    u8 m_00[4];
    struct Pt60 *m_04; // the next
    u8 m_08[4];
    Vec60 m_0C;
    Vec60 m_18;
};
struct Grp60 {
    u8 m_00[0x1C];
    Pt60 *m_1C;
};
struct Cam60 {
    u8 m_00[0xF8];
    Vec60 m_F8; // its position
};
extern Cam60 *D_800C8864;
Vec60 *func_800998D0(Vec60 *d, Vec60 *a, Vec60 *b);
Vec60 *func_80099D48(Vec60 *v, int shift);
void func_8008B000(Grp60 *o);
}

// The rotation times IR, unscaled, and times V0, scaled by 12 bits
#define GTE_RTIR_SF0() __asm__ volatile("nop\n\tnop\n\t.word 0x4A41E012")
#define GTE_RTV0_N() __asm__ volatile(".word 0x4A486012")

// A value split in 15-bit halves, its sign on both
#define SPLIT60(x, hi) \
    do { \
        if (x < 0) { \
            x = -x; \
            hi = -(x >> 15); \
            x = -(x & 0x7FFF); \
        } else { \
            hi = x >> 15; \
            x &= 0x7FFF; \
        } \
    } while (0)

static inline void CopyVec60(Vec60 *d, Vec60 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// v rotated by the GTE's rotation into d, in two halves of 15 bits (the high
// one unscaled and shifted back by 3) for the precision
static inline void Rot60(Vec60 *v, Vec60 *d) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;
    int xh, yh, zh;

    SPLIT60(x, xh);
    SPLIT60(y, yh);
    SPLIT60(z, zh);
    GTE_MTC2(xh, 9);
    GTE_MTC2(yh, 10);
    GTE_MTC2(zh, 11);
    GTE_RTIR_SF0();
    GTE_MTC2((x & 0xFFFF) | (y << 16), 0);
    GTE_MTC2(z, 1);
    GTE_MFC2(xh, 25);
    GTE_MFC2(yh, 26);
    GTE_MFC2(zh, 27);
    GTE_RTV0_N();
    xh <<= 3;
    yh <<= 3;
    zh <<= 3;
    GTE_MFC2(x, 25);
    GTE_MFC2(y, 26);
    GTE_MFC2(z, 27);
    x += xh;
    y += yh;
    z += zh;
    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Each point of the group placed in the camera's view: its offset from the
 * camera, in 1/32, rotated by the GTE's rotation. */
void func_8008B000(Grp60 *o) {
    Pt60 *s;
    Vec60 u;
    Vec60 t;

    for (s = o->m_1C; s != 0; s = s->m_04) {
        func_800998D0(&t, &s->m_0C, &D_800C8864->m_F8);
        CopyVec60(&u, &t);
        func_80099D48(&u, 5);
        Rot60(&u, &s->m_18);
    }
}

#define GTE_RTPS_B60() __asm__ volatile(".word 0x4A180001")
extern "C" void func_8008B168(int *pts, short *idx, int n);

/* A strip's points projected into the scratchpad: for each index, the point's
 * screen position and depth, 8 bytes apart from 0x1F800000. The loop is entered
 * at its projection (the goto): each pass stores the last point's results and
 * loads the next one while the GTE works, as the original does. */
void func_8008B168(int *pts, short *idx, int n) {
    int *q;
    int *p;
    int i, x, y;

    n -= 2;
    i = *idx++;
    p = &pts[i * 2];
    GTE_LWC2(0, 0, p);
    GTE_LWC2(1, 4, p);
    i = *idx++;
    q = (int *)0x1F7FFFF8;
    goto start;
    do {
        GTE_SWC2(14, 0, q);
        GTE_SWC2(19, 0, q + 1);
        GTE_MTC2(x, 0);
        GTE_MTC2(y, 1);
    start:
        p = &pts[i * 2];
        GTE_RTPS_B60();
        i = *idx++;
        n--;
        x = p[0];
        y = *(u16 *)&p[1];
        q += 2;
    } while (n != -1);
    GTE_MTC2(x, 0);
    GTE_MTC2(y, 1);
    GTE_SWC2(14, 0, q);
    GTE_SWC2(19, 0, q + 1);
    q += 2;
    GTE_RTPS_B60();
    GTE_SWC2(14, 0, q);
    GTE_SWC2(19, 0, q + 1);
}
