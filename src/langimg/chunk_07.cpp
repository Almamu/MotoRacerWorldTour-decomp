#include "common.h"
#include "langimg/race.h"
#include "langimg/cobjet.h"
#include "langimg/ui.h"
#include "langimg/particle.h"
#include "gte.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66, -G8, unsplit addresses
 * (docs/matching/issue-8-langimg-chunk07.md). */

extern "C" {
// chunk_68's a - b (it returns dst), declared void where func_800203A8
// calls it
void func_800998D0_void(Vector3 *dst, Vector3 *a, Vector3 *b) __asm__("func_800998D0");
#define NODE_NONE -32000

// A node (0x38 bytes): linked to others by their distance in the array
struct Node {
    u8 m_00[6];
    short m_06; // its position, in 1/32
    u8 m_08[6];
    short m_0E;
    u8 m_10[6];
    short m_16;
    u8 m_18[6];
    u8 m_1E; // its direction's x and z
    u8 m_1F;
    u8 m_20[6];
    short m_next; // 0x26: to the next, or NODE_NONE
    u8 m_28[6];
    short m_prev; // 0x2E: to the previous, or NODE_NONE
    u8 m_30[6];
    short m_slot; // 0x36: its slot, or -1
};

// Three angles
struct Ang07 {
    short x, y, z;
};

// A slot (0x18 bytes): a position and its first node
struct NodeSlot {
    Vector3 m_pos;
    int m_0C; // its size
    Ang07 m_10;
    short m_first;
};

// The nodes' pool
struct NodePool {
    Node *m_nodes;
    NodeSlot m_slots[200];
    short m_12C4;
    short m_count;
    short m_cursor;
    short m_12CA;
};

void func_800200E4(void);
void func_800200EC(Node *n);
Node *func_80020104(Node *n);
void func_8002012C(Node *n, int d);
int func_80020154(Node *n);
Node *func_800201A4(Node *n);
void func_800201E4(NodeSlot *s);
int func_800201F0(NodeSlot *s);
void func_80020200(NodePool *p);
int func_80020298(NodePool *p, Node *mem, u32 size);
void func_800202E0(NodePool *p, int slot);
void func_8002034C(NodePool *p, int i);
void func_8002083C(NodePool *p);
void func_80021138(SVECTOR *out, Vector3 *in);
Vector3 *func_80099DCC(Vector3 *d, Vector3 *s, int k);
Vector3 *func_80099DA0(Vector3 *d, Vector3 *s, int k);
Vector3 *func_8009986C(Vector3 *v, int k);
Vector3 *func_80099808(Vector3 *v, int k);
void func_80098DD4(Vector3 *a, Vector3 *b);
void func_80098E38(Vector3 *a, Vector3 *b);
Vector3 *func_80099D48(Vector3 *v, int k);
void func_800203A8(NodePool *p, MATRIX *m, Vector3 *pos, int w, int slot);
int func_80020868(NodePool *p, int a, Vector3 *pos, int c);
int func_80020998(NodePool *p, int handle, int a, Vector3 *pos, int c);
void func_80020AB0(NodePool *p);
void func_80020AE4(NodePool *p, u8 *seen);
void func_80020C48(NodePool *p, u8 *seen);
void func_8001DFD8(Racer *r, int dist);
void func_8001E110(Racer *r);
extern Racer D_800CA7D8;
void func_800210B0(void);
void func_8001F7E4(Particles *ps);
void func_8001FCC8(Particles *ps);
void func_8001FEE4(Particles *ps);
int func_800B6318(void); // rand
extern int D_800CA960;
extern short D_800CA968[256]; // random 4.12 fractions
}

/* GTE_SET_ROT_VA with its last two ctc2s as asms of their own: the
 * matrix address dies two insns before the lens's load, which can then
 * share its register ($v0) under local alloc's widened lives (one asm, or
 * one ctc2 split off, kept the address off $v0); three statements, as a
 * do-while around them moves the blocks */
#define GTE_SET_ROT_VA_LOADS(m) \
    __asm__ volatile("lw $3, 0(%0)\n\tlw $4, 4(%0)\n\t" \
                     "ctc2 $3, $0\n\tctc2 $4, $1\n\t" \
                     "lw $3, 8(%0)\n\tlw $4, 12(%0)\n\tctc2 $3, $2\n\t" \
                     "lw $3, 16(%0)" \
                     : \
                     : "r"(m) \
                     : "$3", "$4"); \
    __asm__ volatile("ctc2 $4, $3"); \
    __asm__ volatile("ctc2 $3, $4")

#ifdef NON_MATCHING
/* Registers (104 aligned, 153 by position; 105 and 269, one instruction
 * long, before group 1z; 172 aligned before group 1x's greedy sweep). The
 * len's do-while holds the reads of cx, the OT and the prims with it (alone
 * it held back len's load, a nop more). The particles have the original's $fp, cz is spilled and len
 * and the OT have $t8/$t9 as there; left: q0 is spilled (the original's
 * $t3, with the corners of the second sprite stored through it), so the
 * counter n keeps $s2 where the original spills it, and the MULSHIFTs'
 * reloads take other registers (docs/matching/issue-8-langimg-chunk07.md,
 * group 1s). */
extern "C" u8 *D_800CC030[]; // the sprites: uv0 and clut, uv1 and tpage, uv2, uv3

#define GTE_DPCS() __asm__ volatile("nop\n\tnop\n\t.word 0x4A780010")
#define GTE_RTPS_ONLY() __asm__ volatile(".word 0x4A180001")

/* The particles drawn as sprites (POLY_FT4, 9 words), through the camera:
 * the particle's sprite (D_800CC030, by m_28), sized by the depth cue
 * (m_58 the scale, IR0 after rtps) and its two ramps, coloured by depth
 * cueing its colour towards its far colour by its age. Drawn twice for
 * the particles that ask for it, the second with the next blend mode.
 * Lines (func_8001FCC8) if m_4B08 is set; the count drawn in m_4B0E. */
static inline int OtZ07(int z, int lim, int len) {
    if (z >= lim) {
        z = len - 6;
    }
    return z;
}

void func_8001F7E4(Particles *ps) {
    Camera *cam;
    CameraLens *lens;
    int k;
    u_long *ot;
    u_long *p;
    int len;
    int cx;
    int cy;
    int cz;
    int n;
    int last;
    Particle *e;
    int i;
    int uv0, tp, uv2, uv3;
    u8 **spr;

    func_8001FEE4(ps);
    i = 100;
    if (ps->m_4B08) {
        func_8001FCC8(ps);
        return;
    }
    e = ps->m_items;
    cam = D_800C8864;
    GTE_SET_ROT_VA(&cam->m_view);
    do {
        lens = cam->m_lens;
    } while (0);
    k = lens->m_1C << 16;
    GTE_SET_ZSF(k / ((lens->m_14 << 12) + (lens->m_14 << 11)), k / (lens->m_14 << 13));
    do {
        len = D_800CBDC4->len;
        cx = cam->m_pos.vx;
        ot = D_800CBDC0;
        p = (u_long *)D_800C8C70;
    } while (0);
    cy = cam->m_pos.vy;
    cz = cam->m_pos.vz;
    ot -= 50;
    GTE_CTC2(0, 5);
    GTE_CTC2(0, 6);
    GTE_CTC2(0, 7);
    GTE_CTC2(0, 28);
    n = 0;
    spr = D_800CC030;
    last = 0;
    for (; i != 0; i--, e++) {
        ParticleDef *d;
        int dbl;
        u_long *q, *p0, *q0;
        int ws, scale, flag, c, age, w, h, sxy, sz, x, y, z, lim;

        if (!e->m_life) {
            continue;
        }
        p0 = p;
        q = p + 10;
        q0 = q;
        {
            int ax = e->m_pos.vx - cx;
            int ay = e->m_pos.vy - cy;
            int az = e->m_pos.vz - cz;

            ax >>= 5;
            ay >>= 5;
            az >>= 5;

            GTE_MTC2(XY(ax, ay), 0);
            GTE_MTC2(az, 1);
        }
        GTE_CTC2((u16)e->m_58, 27);
        GTE_RTPS();
        d = e->m_def;
        dbl = d->m_05;
        if (last != e->m_28) {
            u8 *s = spr[e->m_28];

            do {
                last = e->m_28;
            } while (0);
            uv0 = ((int *)s)[0];
            tp = ((int *)s)[1];
            uv2 = ((u16 *)s)[4];
            uv3 = ((u16 *)s)[5];
            tp |= d->m_04 << 21;
        }
        p[3] = uv0;
        p[5] = tp;
        p[0] = 0x9000000;
        do {
            p[7] = uv2;
        } while (0);
        p[9] = uv3;
        if (dbl) {
            q[0] = 0x9000000;
            q[3] = uv0;
            q[5] = tp + 0x200000;
            q[7] = uv2;
            q[9] = uv3;
        }
        GTE_CFC2(flag, 31);
        if (flag) {
            continue;
        }
        GTE_MFC2(scale, 8);
        c = d->m_38;
        GTE_LWC2(6, 0x34, d);
        {
            int fb = (c >> 12) & 0xFF0;
            int fr = (c << 4) & 0xFF0;
            int fg = (c >> 4) & 0xFF0;

            GTE_CTC2(fr, 21);
            GTE_CTC2(fg, 22);
            GTE_CTC2(fb, 23);
        }
        GTE_MTC2((u16)e->m_alpha, 8);
        GTE_DPCS();
        GTE_SWC2(22, 4, p0);
        do {
            lim = len - 5;
        } while (0);
        if (dbl) {
            GTE_SWC2(22, 4, q0);
        }
        age = e->m_alpha;
        if (age < d->m_mid) {
            c = MULSHIFT(e->m_a.m_step[0], age, e->m_a.m_shift[0]);
            h = d->m_b[0] + MULSHIFT(e->m_b.m_step[0], age, e->m_b.m_shift[0]);
            w = scale * (d->m_a[0] + c) >> 15;
        } else {
            age -= d->m_mid;
            c = MULSHIFT(e->m_a.m_step[1], age, e->m_a.m_shift[1]);
            w = scale * (d->m_a[1] + c) >> 15;
            h = d->m_b[1] + MULSHIFT(e->m_b.m_step[1], age, e->m_b.m_shift[1]);
        }
        h = scale * h >> 15;
        ws = w >> 1;
        GTE_MFC2(sxy, 14);
        GTE_MFC2(sz, 19);
        y = sxy >> 16;
        GTE_MTC2(sz, 17);
        GTE_MTC2(sz, 18);
        x = (short)sxy;
        GTE_AVSZ3();
        {
            int x0 = (x - ws) & 0xFFFF;
            int y0 = (y - h) << 16;
            int a = x0 | y0;
            int x1 = (x + ws) & 0xFFFF;
            int b = x1 | y0;
            int y1 = y << 16;
            int cc = x1 | y1;
            int dd = x0 | y1;

            p[2] = a;
            p[4] = b;
            p[8] = cc;
            p[6] = dd;
            if (dbl) {
                q[4] = b;
                q[8] = cc;
                q[6] = dd;
                q[2] = a;
            }
        }
        GTE_MFC2(z, 7);
        ADD_PRIM_E(ot + OtZ07(z, lim, len), p);
        p = q0;
        if (dbl) {
            ADD_PRIM_E(ot + OtZ07(z, lim, len), p);
            p = q + 10;
        }
        n++;
    }
    D_800C8C70 = (u8 *)p;
    ps->m_4B0E = n;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_07", func_8001F7E4);
#endif

#ifdef NON_MATCHING
/* Registers only (12 off, 10 aligned): the Z scale's two shifts, the loop counter and
 * the camera's position in other registers (the flag, read into a variable
 * of its own, is in the original's $v0). The vectors are read as
 * func_8001FEE4 reads them, and the ordering table's entry is a local. The
 * counter's priority is just above cx's and cy's (its live range 86 insns,
 * it would need 89 to go after them). */
/* The particles drawn as lines (LINE_F2, white) from their position to
 * their last one, through the camera; the count drawn in m_4B0E. */
void func_8001FCC8(Particles *ps) {
    Camera *cam = D_800C8864;
    CameraLens *lens;
    int k;
    int code;
    int tag;
    u_long *ot;
    u_long *p;
    int len;
    int cx;
    int cy;
    int cz;
    int n;
    Particle *e;
    int i;

    i = 100; /* first: the count's li goes up among the prologue's stores */
    /* A macro's do-while, likely: the lens is read after it, in $v0 */
    do {
        GTE_SET_ROT_VA(&cam->m_view);
    } while (0);
    lens = cam->m_lens;
    k = lens->m_1C << 16;
    GTE_SET_ZSF(k / ((lens->m_14 << 12) + (lens->m_14 << 11)), k / (lens->m_14 << 13));
    code = 0x40FFFFFF;
    ot = D_800CBDC0;
    p = (u_long *)D_800C8C70;
    len = D_800CBDC4->len;
    cy = cam->m_pos.vy;
    cx = cam->m_pos.vx;
    cz = cam->m_pos.vz;
    ot -= 50;
    GTE_SET_TRANS_0();
    n = 0;
    tag = 0x3000000;
    e = ps->m_items;
    for (; i != 0; e++, i--) {
        u_long *q = p;
        int z;

        if (!e->m_life) {
            continue;
        }
        {
            int ax = e->m_pos.vx - cx;
            int ay = e->m_pos.vy - cy;
            int az = e->m_pos.vz - cz;
            int bx = e->m_prev.vx - cx;
            int by = e->m_prev.vy - cy;
            int bz = e->m_prev.vz - cz;
            int xy;

            do {
                ax >>= 5;
                ay >>= 5;
                az >>= 5;
            } while (0);
            bx >>= 5;
            by >>= 5;
            bz >>= 5;
            GTE_MTC2(XY(ax, ay), 0);
            GTE_MTC2(az, 1);
            xy = XY(bx, by);
            GTE_MTC2(xy, 2);
            GTE_MTC2(bz, 3);
            GTE_MTC2(xy, 4);
            GTE_MTC2(bz, 5);
        }
        GTE_RTPT();
        p[0] = tag;
        p[1] = code;
        {
            int flag;

            GTE_CFC2(flag, 31);
            if (flag) {
                continue;
            }
        }
        GTE_AVSZ3();
        GTE_SWC2(12, 8, q);
        GTE_SWC2(13, 12, q);
        GTE_MFC2(z, 7);
        if (z >= len - 5) {
            z = len - 6;
        }
        {
            u_long *o = ot + z;

            ADD_PRIM(o, p);
        }
        p += 4;
        n++;
    }
    ps->m_4B0E = n;
    D_800C8C70 = (u8 *)p;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_07", func_8001FCC8);
#endif

#ifdef NON_MATCHING
/* Registers only (14 off, 14 aligned; 22 before group 1ab): the vertices'
 * ends, the ordering table and the loop's pointer and count in other
 * registers. The rotation's last two ctc2s split off gave the matrix
 * address the original's $v0, and the Z scale's << 11 in a variable of its
 * own the two shifts' registers. The flag read into a variable of its own puts it in $v0, as
 * the original. Left: the ordering table would have to be allocated after
 * ps (its 4 references over 61 insns outrank ps's 5 over 166), and the
 * count (8 over 80) after the giv for &e->m_prev.vz (7 over 53). */
/* The lines queued for the frame drawn (LINE_F2, white) as func_8001FCC8
 * draws the particles, and the queue emptied. */
void func_8001FEE4(Particles *ps) {
    Camera *cam = D_800C8864;
    CameraLens *lens;
    int count = ps->m_nlines;
    int k;
    int code;
    int tag;
    u_long *ot;
    u_long *p;
    int len;
    int cx;
    int cy;
    int cz;
    Particle *e;

    GTE_SET_ROT_VA_LOADS(&cam->m_view);
    do {
        lens = cam->m_lens;
    } while (0);
    k = lens->m_1C << 16;
    {
        int h = lens->m_14 << 11;
        GTE_SET_ZSF(k / ((lens->m_14 << 12) + h), k / (lens->m_14 << 13));
    }
    code = 0x40FFFFFF;
    len = D_800CBDC4->len;
    p = (u_long *)D_800C8C70;
    ot = D_800CBDC0;
    cx = cam->m_pos.vx;
    cy = cam->m_pos.vy;
    cz = cam->m_pos.vz;
    GTE_SET_TRANS_0();
    tag = 0x3000000;
    for (e = ps->m_lines; count != 0; e++, count--) {
        u_long *q = p;
        int z;

        {
            int ax = e->m_pos.vx - cx;
            int ay = e->m_pos.vy - cy;
            int az = e->m_pos.vz - cz;
            int bx = e->m_prev.vx - cx;
            int by = e->m_prev.vy - cy;
            int bz = e->m_prev.vz - cz;
            int xy;

            do {
                ax >>= 5;
                ay >>= 5;
                az >>= 5;
            } while (0);
            bx >>= 5;
            by >>= 5;
            bz >>= 5;
            GTE_MTC2(XY(ax, ay), 0);
            GTE_MTC2(az, 1);
            xy = XY(bx, by);
            GTE_MTC2(xy, 2);
            GTE_MTC2(bz, 3);
            GTE_MTC2(xy, 4);
            GTE_MTC2(bz, 5);
        }
        GTE_RTPT();
        p[0] = tag;
        p[1] = code;
        {
            int flag;

            GTE_CFC2(flag, 31);
            if (flag) {
                continue;
            }
        }
        GTE_AVSZ3();
        GTE_SWC2(12, 8, q);
        GTE_SWC2(13, 12, q);
        GTE_MFC2(z, 7);
        if (z >= len - 5) {
            z = len - 6;
        }
        ADD_PRIM(ot + z, p);
        p += 4;
    }
    ps->m_nlines = 0;
    D_800C8C70 = (u8 *)p;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_07", func_8001FEE4);
#endif

void func_800200E4(void) {
}

void func_800200EC(Node *n) {
    n->m_next = NODE_NONE;
    n->m_prev = NODE_NONE;
    n->m_slot = -1;
}

/* The node's next, or 0. */
Node *func_80020104(Node *n) {
    Node *r = 0;

    if (n->m_next != NODE_NONE) {
        r = n + n->m_next;
    }
    return r;
}

/* Links n after the node d away. */
void func_8002012C(Node *n, int d) {
    n->m_prev = d;
    n[(short)d].m_next = -d;
}

/* Unlinks a node from its previous; returns its slot if it was its slot's
 * first, -1 otherwise. */
int func_80020154(Node *n) {
    int r = -1;

    if (n->m_slot != -1) {
        if (n->m_prev != NODE_NONE) {
            n[n->m_prev].m_next = NODE_NONE;
            n->m_prev = NODE_NONE;
        } else {
            r = n->m_slot;
        }
        n->m_slot = -1;
    }
    return r;
}

/* Unlinks a node from its next; returns the next, or 0. */
Node *func_800201A4(Node *n) {
    Node *r = 0;

    if (n->m_slot != -1) {
        if (n->m_next != NODE_NONE) {
            r = n + n->m_next;
            r->m_prev = NODE_NONE;
            n->m_next = NODE_NONE;
        }
        n->m_slot = -1;
    }
    return r;
}

void func_800201E4(NodeSlot *s) {
    s->m_first = NODE_NONE;
}

int func_800201F0(NodeSlot *s) {
    int r = s->m_first;

    s->m_first = NODE_NONE;
    return r;
}

void func_80020200(NodePool *p) {
    int i;

    p->m_12CA = 0;
    p->m_cursor = 0;
    if (p->m_nodes) {
        for (i = 0; i < p->m_count; i++) {
            func_800200EC(&p->m_nodes[i]);
        }
    }
    for (i = 0; (u32)i < 200; i++) {
        func_800201E4(&p->m_slots[i]);
    }
}

/* Gives the pool its memory: as many nodes as fit, 1600 at most. Returns
 * what's left. */
int func_80020298(NodePool *p, Node *mem, u32 size) {
    int n = size / sizeof(Node);

    if (n > 1600) {
        n = 1600;
    }
    p->m_count = n;
    p->m_nodes = mem;
    return size - (short)n * sizeof(Node);
}

/* Empties a slot. */
void func_800202E0(NodePool *p, int slot) {
    int i = func_800201F0(&p->m_slots[slot]);

    if (i != NODE_NONE) {
        Node *n = &p->m_nodes[i];

        while ((n = func_800201A4(n))) {
        }
    }
}

/* Takes a node out; its slot emptied if it was the first. */
void func_8002034C(NodePool *p, int i) {
    int slot = func_80020154(&p->m_nodes[i]);

    if (slot != -1) {
        func_800201F0(&p->m_slots[slot]);
    }
}

static inline void VecSet07(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void VecCopy07(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecFromAng07(Vector3 *d, Ang07 *a) {
    int x = a->x;
    int y = a->y;
    int z = a->z;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* A node's ends from a matrix and a width at a position; its slot's box
 * grown to them and its angles. */
static inline void Rot07(Vector3 *v) {
    func_8009887C((long *)v, (long *)v);
}

/* A node's two ends placed by the matrix, its slot's box grown to them, the
 * previous node turned towards it (func_800998D0 called through a void
 * declaration, as this caller saw it). */
void func_800203A8(NodePool *p, MATRIX *m, Vector3 *pos, int w, int slot) {
    Vector3 l, r, f, u, n, d, e, g, h, k, q, sv, t, x;
    Node *nd;
    int sz, sx, sy;

    VecSet07(&l, -w / 2, 0, 0);
    r.vx = w / 2;
    r.vy = 0;
    r.vz = 0;
    func_80098768(m, (long *)&l, (long *)&l);
    Rot07(&r);
    func_800997D0((long *)&l, (long *)pos);
    func_800997D0((long *)&r, (long *)pos);
    func_800998D0_void(&e, &r, &l);
    VecCopy07(&f, &e);
    func_80099DCC(&e, &l, 12);
    VecCopy07(&n, &e);
    func_80099DA0(&e, &n, 12);
    VecCopy07(&d, &e);
    func_800998D0_void(&e, &l, &d);
    VecCopy07(&u, &e);
    {
        int s = p->m_slots[slot].m_0C;

        VecCopy07(&e, &p->m_slots[slot].m_pos);
        VecCopy07(&g, &p->m_slots[slot].m_pos);
        func_8009986C(&e, s);
        func_80099808(&g, s);
    }
    func_80098DD4(&e, &l);
    func_80098E38(&g, &l);
    func_80098DD4(&e, &r);
    func_80098E38(&g, &r);
    {
        Vector3 *ph = &h;

        func_80099898(&k, &e, &g);
        func_80099DCC(ph, &k, 1);
    }
    VecCopy07(&p->m_slots[slot].m_pos, &h);
    sy = g.vy - e.vy;
    sx = g.vx - e.vx;
    if (sy < sx) {
        sy = sx;
    }
    sz = g.vz - e.vz;
    if (sz < sy) {
        sz = sy;
    }
    p->m_slots[slot].m_0C = sz >> 1;
    nd = func_80020104(&p->m_nodes[p->m_cursor]);
    if (nd) {
        int hx = nd->m_06;
        int hy = nd->m_0E;
        int hz = nd->m_16;

        h.vx = hx;
        h.vy = hy;
        h.vz = hz;
        VecFromAng07(&t, &p->m_slots[slot].m_10);
        func_80099DA0(&sv, &t, 7);
        VecCopy07(&q, &sv);
        func_800997D0((long *)&q, (long *)&h);
        func_80099DCC(&x, &l, 5);
        func_800998D0_void(&sv, &q, &x);
        VecCopy07(&h, &sv);
        nd->m_06 = h.vx;
        nd->m_0E = h.vy;
        nd->m_16 = h.vz;
    }
    func_80021138((SVECTOR *)&h, &n);
    p->m_slots[slot].m_10 = *(Ang07 *)&h;
    func_80099D48(&l, 5);
    func_80099D48(&u, 5);
    func_80099D48(&f, 5);
    p->m_nodes[p->m_cursor].m_06 = u.vx;
    p->m_nodes[p->m_cursor].m_0E = u.vy;
    p->m_nodes[p->m_cursor].m_16 = u.vz;
    p->m_nodes[p->m_cursor].m_1E = f.vx;
    p->m_nodes[p->m_cursor].m_1F = f.vz;
}

void func_8002083C(NodePool *p) {
    if (++p->m_cursor == p->m_count) {
        p->m_cursor = 0;
    }
}

/* Copies a vector, read first (func_80020868 needs it as an inline) */
static inline void VecCopy(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Adds a position at the cursors: a node and a slot. Returns the handle,
 * the node's index and the slot's. */
int func_80020868(NodePool *p, int a, Vector3 *pos, int c) {
    int r;

    func_8002034C(p, p->m_cursor);
    func_800202E0(p, p->m_12CA);
    VecCopy(&p->m_slots[p->m_12CA].m_pos, pos);
    p->m_slots[p->m_12CA].m_0C = 0;
    func_800203A8(p, (MATRIX *)a, pos, c, p->m_12CA);
    p->m_nodes[p->m_cursor].m_slot = p->m_12CA;
    p->m_slots[p->m_12CA].m_first = p->m_cursor;
    r = (p->m_cursor << 16) | p->m_12CA;
    func_8002083C(p);
    if ((u16)++p->m_12CA == 200) {
        p->m_12CA = 0;
    }
    return r;
}

/* Adds a node to a handle's slot, linked to the handle's node. Returns
 * the new handle, or -1. */
int func_80020998(NodePool *p, int handle, int a, Vector3 *pos, int c) {
    if (handle != -1) {
        int i = handle >> 16;
        int slot = p->m_nodes[i].m_slot;

        if (slot != (handle & 0xFFFF)) {
            handle = -1;
        } else {
            func_8002034C(p, p->m_cursor);
            func_8002012C(&p->m_nodes[i], p->m_cursor - i);
            p->m_nodes[p->m_cursor].m_slot = slot;
            func_800203A8(p, (MATRIX *)a, pos, c, slot);
            p->m_slots[slot].m_first = p->m_cursor;
            handle = (p->m_cursor << 16) | slot;
            func_8002083C(p);
            return handle;
        }
    }
    return handle;
}

/* The slots seen, in the scratchpad, then drawn. */
void func_80020AB0(NodePool *p) {
    func_80020AE4(p, (u8 *)0x1F800000);
    func_80020C48(p, (u8 *)0x1F800000);
}

/* Which slots the camera sees: a sphere 1.5 times the slot's size, in
 * front of the camera and within the racer's distance. */
void func_80020AE4(NodePool *p, u8 *seen) {
    Racer *r = &D_800CA7D8;
    NodeSlot *s = p->m_slots;
    int i = 200;
    int far = r->m_15C >> 8;
    int cx = D_800C8864->m_pos.vx;
    int cy = D_800C8864->m_pos.vy;
    int cz = D_800C8864->m_pos.vz;

    func_8001DFD8(r, 0);
    do {
        int v = 0;

        if (s->m_first != NODE_NONE) {
            int radius = s->m_0C;
            int x = s->m_pos.vx;
            int y = s->m_pos.vy;
            int z = s->m_pos.vz;
            int sx;
            int sy;
            int ok;

            x -= cx;
            y -= cy;
            z -= cz;
            radius += radius >> 1;
            radius >>= 8;
            sx = x >> 8;
            sy = y >> 8;
            z >>= 8;
            GTE_SET_IR(sx, sy, z);
            GTE_MVMVA_LIR();
            GTE_GET_MAC(sx, sy, z);
            ok = 0;
            if (sx < radius && sy < radius && z < radius) {
                int ny = -sy;

                ok = ny < far + radius;
            }
            v = ok;
        }
        *seen = v;
        s++;
        seen++;
    } while (--i);
    func_8001E110(r);
}

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_07", func_80020C48);

/* The random table, made by its first user. */
void func_800210B0(void) {
    u32 i;

    if (++D_800CA960 == 1) {
        for (i = 0; i < 256; i++) {
            D_800CA968[i] = (func_800B6318() << 12) / 32767;
        }
    }
}

void func_80021138(SVECTOR *out, Vector3 *in) {
    short *s = (short *)in;
    int x = s[0];
    int y = s[2];
    int z = s[4];

    out->vx = x;
    out->vy = y;
    out->vz = z;
}
