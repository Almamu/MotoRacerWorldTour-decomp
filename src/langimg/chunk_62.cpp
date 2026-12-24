#include "common.h"
#include "psyq.h"
#include "gte.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses, -fmove-all-movables
 * (docs/matching/issue-63-langimg-chunk62.md). */

extern "C" {
struct Vec62 {
    long vx, vy, vz;
};
// A model's part
struct Part62 {
    u8 m_00[0x24];
    u32 m_24;
};
// A model: its parts
struct Model62 {
    short m_00; // how many parts
    u8 m_02[8];
    short m_0A;
    u8 m_0C[0x1C];
    Part62 **m_28;
};
// A channel (0x80 bytes, chunk_64's Chan64)
struct Chan62 {
    u8 m_00[0x10];
    int m_10;
    SVECTOR m_14;
    u8 m_1C[0xC];
    Vec62 m_28;
    u8 m_34[2];
    u16 m_36; // flags
    u8 m_38[4];
    Part62 *m_3C;
    short m_40[3];
    u8 m_46[2];
    Vec62 m_48;
    u8 m_54[0x2C];
};
// An animation's channels (chunk_64's Anim64)
struct Anim62 {
    u8 m_00; // how many channels
    u8 m_01[3];
    Model62 *m_04;
    Chan62 *m_08;
    int m_0C;
    u8 m_10[0x1C];
    int m_2C[2];
};
// Three coordinates packed in 10 bits each (chunk_64's Pack64, signed)
struct Pack62 {
    int m_x : 10;
    int m_y : 10;
    int m_z : 10;
    unsigned m_w : 2;
};
struct Ent62 {
    short m_00, m_02, m_04, m_06;
};
// Two tables by id (chunk_64's Tab64)
struct Tab62 {
    u8 m_00;
    s8 m_01;
    s8 m_02;
    s8 m_03; // indexed directly
    Pack62 *m_04;
    s8 *m_08; // the 4-byte entries' ids
    s8 *m_0C; // the 8-byte entries' ids
    Ent62 *m_10;
    s8 *m_14; // a flag byte per channel (4: eased)
};
struct Owner62 {
    u8 m_00[0x10];
    MATRIX *m_10;
};
// A node of a tree: its child and its sibling
struct Node62 {
    struct Node62 *m_00;
    Owner62 *m_04;
    struct Node62 *m_08;
    u8 m_0C[4];
    MATRIX *m_10;
    u8 m_14[8];
    Vec62 m_1C;
    Vec62 m_28;
    u8 m_34[2];
    short m_36; // flags
    u8 m_38[4];
    Vec62 *m_3C;
    u8 m_40[8];
    Vec62 m_48;
};
struct Pair62 {
    int m_00, m_04;
};

extern Pair62 D_800C8D34[];

int func_8009923C(Vec62 *v);
void func_80098768(MATRIX *m, Vec62 *v, Vec62 *out);
Vec62 *func_800997D0(Vec62 *v, Vec62 *a);
void func_800913C0(Anim62 *a);
Ent62 *func_80091414(Tab62 *t, int id);
Pack62 *func_800914AC(Tab62 *t, int id);

void func_8008D168(Node62 *n);
void func_8008D2DC(struct Bone62 *o, int k);
int func_8008D2B0(int x, int y, int z);
int func_8008D27C(int x, int y, int z);
u32 func_8008DFA0(u32 x);
void func_8008E054(Node62 *o, int x, int y, int z);
void func_8008E0C4(Anim62 *o, Tab62 *t);
void func_8008E658(Anim62 *o, Model62 *m);
void func_8008E1F8(Anim62 *o, Tab62 *t, int on, int *ids);
void func_8008E354(Anim62 *o, Tab62 *t, int on, int *ids);
void func_8008E46C(Anim62 *o, Tab62 *t, int on, int *ids);
}

// All three read first
static inline void VecCopyL62(Vec62 *d, Vec62 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

void func_8008D168(Node62 *n) {
    short f = n->m_36;

    if (!(f & 0x10)) {
        if (f & 0x20) {
            Vec62 *v = n->m_3C;
            Vec62 t;
            MATRIX *m;

            if (f & 0x40) {
                Vec62 *b = &n->m_28;
                int x = v->vx;
                int y = v->vy;
                int z = v->vz;

                x += b->vx;
                y += b->vy;
                z += b->vz;
                t.vx = x;
                t.vy = y;
                t.vz = z;
                v = &t;
            }
            m = n->m_04->m_10;
            func_80098768(m, v, &n->m_1C);
            func_800997D0(&n->m_1C, (Vec62 *)m->t);
        } else {
            VecCopyL62(&n->m_1C, (Vec62 *)n->m_10->t);
        }
    }
    if (n->m_00) {
        func_8008D168(n->m_00);
    }
    if (n->m_08) {
        func_8008D168(n->m_08);
    }
}

// x * x + y * y + z * z, through the GTE's sqr
int func_8008D27C(int x, int y, int z) {
    int a, b, c;

    GTE_MTC2(x, 9);
    GTE_MTC2(y, 10);
    GTE_MTC2(z, 11);
    GTE_SQR0();
    GTE_MFC2(a, 25);
    GTE_MFC2(b, 26);
    a += b;
    GTE_MFC2(c, 27);
    return a + c;
}

static inline void SetVec62(Vec62 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

int func_8008D2B0(int x, int y, int z) {
    Vec62 v;

    SetVec62(&v, x, y, z);
    return func_8009923C(&v);
}

// A bone of a chain solved by func_8008D2DC (a channel, chunk_40's)
struct Bone62 {
    u8 m_00[8];
    struct Bone62 *m_08; // the next
    u8 m_0C[4];
    MATRIX *m_10; // its matrix
    u8 m_14[8];
    Vec62 m_1C;
    u8 m_28[0xE];
    u16 m_36; // flags: 0x100 stretched
    u8 m_38[0x1C];
    Vec62 m_54; // its position
    Vec62 m_60; // towards the next
    u8 m_6C[4];
    int m_70; // its length
};

/* A chain of two bones bent so the third's end stays put: the middle joint
 * placed from the lengths (the bones stretched out when the end is too far),
 * the positions in 1 << (12 - k) units. */
void func_8008D2DC(Bone62 *o, int k) {
    int s;
    int bx, by, bz;
    Bone62 *c;
    int dx, dy, dz;
    int l0, l1, sum;
    int d2, d;
    int rx, ry, rz;
    int ll, a;
    int px, py, pz;
    int h;
    int lim; // computed before the first test, for the delay slot
    int len;

    bx = o->m_54.vx;
    by = o->m_54.vy;
    bz = o->m_54.vz;
    s = 12 - k;
    bx <<= s;
    by <<= s;
    bz <<= s;
    c = o->m_08;
    dx = c->m_08->m_54.vx;
    dy = c->m_08->m_54.vy;
    dz = c->m_08->m_54.vz;
    dx <<= s;
    dy <<= s;
    dz <<= s;
    dx -= bx;
    dy -= by;
    dz -= bz;
    l0 = o->m_70;
    l1 = c->m_70;
    d2 = func_8008D27C(dx, dy, dz);
    d = func_8008DFA0(d2);
    dx <<= 12;
    dy <<= 12;
    dz <<= 12;
    if (d != 0) {
        dx /= d;
        dy /= d;
        dz /= d;
    }
    sum = l0 + l1;
    lim = sum - 50;
    if (sum < d || (lim < d && (o->m_36 & 0x100))) {
        rx = dx * l0;
        ry = dy * l0;
        rz = dz * l0;
        dx *= sum;
        o->m_36 |= 0x100;
        dy *= sum;
        rx >>= 12;
        o->m_60.vx = rx;
        rx += bx;
        ry >>= 12;
        o->m_60.vy = ry;
        ry += by;
        dz *= sum;
        rz >>= 12;
        o->m_60.vz = rz;
        rz += bz;
        dx >>= 12;
        dx += bx;
        dy >>= 12;
        dy += by;
        dz >>= 12;
        dz += bz;
        dx >>= s;
        c->m_54.vx = rx;
        c->m_54.vy = ry;
        c->m_54.vz = rz;
        c->m_08->m_54.vx = dx;
        dy >>= s;
        c->m_08->m_54.vy = dy;
        dz >>= s;
        c->m_08->m_54.vz = dz;
        return;
    }
    ll = l0 * l0;
    a = (ll - l1 * l1 + d2) / (d * 2);
    o->m_36 &= ~0x100;
    rx = c->m_54.vx;
    ry = c->m_54.vy;
    rz = c->m_54.vz;
    rx <<= s;
    rx -= bx;
    ry <<= s;
    ry -= by;
    rz <<= s;
    rz -= bz;
    if (a < 0) {
        a = -a;
    }
    if (a > 0) {
        int e = ll - a * a;
        if (e < 0) {
            h = func_8008DFA0(-e);
        } else {
            h = -func_8008DFA0(e);
        }
        px = dx * a;
        pz = dz * a;
        py = dy * a;
        pz >>= 12;
        py >>= 12;
        px >>= 12;
        {
            int cx = (ry * pz - rz * py) >> s;
            int cy = (rz * px - rx * pz) >> s;
            int cz = (rx * py - ry * px) >> s;

            rx = cy * dz - cz * dy;
            ry = cz * dx - cx * dz;
            rz = cx * dy - cy * dx;
        }
    }
    len = func_8008D2B0(rx, ry, rz) >> 12;
    if (len != 0) {
        rx /= len;
        ry /= len;
        rz /= len;
    }
    if (a > 0) {
        rx *= h;
        ry *= h;
        rz *= h;
        rx >>= 12;
        rx += px;
        ry >>= 12;
        ry += py;
        rz >>= 12;
        rz += pz;
    } else {
        rx *= l0;
        ry *= l0;
        rz *= l0;
        rx >>= 12;
        ry >>= 12;
        rz >>= 12;
    }
    o->m_60.vx = rx;
    rx += bx;
    o->m_60.vy = ry;
    ry += by;
    o->m_60.vz = rz;
    rz += bz;
    c->m_54.vx = rx;
    c->m_54.vy = ry;
    c->m_54.vz = rz;
}

#ifdef NON_MATCHING
// Registers (73 off): the matrix part's temporaries (the original keeps
// m[0][2] in $s0, cz's).
extern "C" {
extern u16 D_800B8884[];   // the arc cosines, by cosine
extern short D_800BF3A0[]; // sines and cosines by angle (4.12), in pairs
Vec62 *func_80099D48(Vec62 *v, int k);
void func_8008D880(Bone62 *o, int k);
}

// The GTE's square with the result shifted, without the nops before it
#define GTE_SQR1() __asm__ volatile(".word 0x4AA80428")
// The rotation matrix times vector n (0 to 2)
#define GTE_MVMVA_RV0() __asm__ volatile("nop\n\tnop\n\t.word 0x4A486012")
#define GTE_MVMVA_RV1() __asm__ volatile(".word 0x4A48E012")
#define GTE_MVMVA_RV2() __asm__ volatile(".word 0x4A496012")
// Vectors 1 and 2 (gte.h's GTE_SET_V0)
#define GTE_SET_V1(xy, z) __asm__ volatile("mtc2 %0, $2\n\tmtc2 %1, $3" : : "r"(xy), "r"(z))
#define GTE_SET_V2(xy, z) __asm__ volatile("mtc2 %0, $4\n\tmtc2 %1, $5" : : "r"(xy), "r"(z))

// A vector scaled to 1 << 15 by its length (a block: as a do { } while (0)
// the loop notes move the arguments' moves, 116 to 101)
#define NORM62(x, y, z) \
    { \
        d_ = func_8008DFA0(func_8008D27C(x, y, z)); \
        x <<= 15; \
        y <<= 15; \
        z <<= 15; \
        if (d_) { \
            x /= d_; \
            y /= d_; \
            z /= d_; \
        } \
    }

/* The bone and the next one turned (each matrix rotated by the turn from its
 * direction to the wanted one), the next one's position moved with it. */
void func_8008D880(Bone62 *o, int k) {
    Bone62 *c = o->m_08;
    int px, py, pz;
    int bx, by, bz;
    int i;
    Bone62 *g;
    int s;
    int ax, ay, az;
    int vx, vy, vz;
    int dot;
    int h;
    int sn;
    u8 *tab;
    int d_;
    int len;
    int xx, yy, zz, xy, xz, yz, wx, wy, wz;
    int m00, m01, m02, m10, m11, m12, m20, m21, m22;
    MATRIX *m;

    g = c->m_08;
    px = c->m_54.vx;
    py = c->m_54.vy;
    pz = c->m_54.vz;
    bx = c->m_1C.vx;
    s = 12 - k;
    by = c->m_1C.vy;
    bz = c->m_1C.vz;
    bx <<= s;
    by <<= s;
    bz <<= s;
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            vx = o->m_1C.vx;
            vy = o->m_1C.vy;
            vz = o->m_1C.vz;
            vx <<= s;
            vy <<= s;
            vz <<= s;
            ax = bx - vx;
            ay = by - vy;
            az = bz - vz;
            NORM62(ax, ay, az);
            vx = o->m_60.vx;
            vy = o->m_60.vy;
            vz = o->m_60.vz;
            NORM62(vx, vy, vz);
        } else {
            vx = g->m_54.vx;
            vy = g->m_54.vy;
            vz = g->m_54.vz;
            vx <<= s;
            vy <<= s;
            vz <<= s;
            vx -= px;
            vy -= py;
            vz -= pz;
            NORM62(vx, vy, vz);
            ax = g->m_1C.vx;
            ay = g->m_1C.vy;
            az = g->m_1C.vz;
            ax <<= s;
            ay <<= s;
            az <<= s;
            ax -= bx;
            ay -= by;
            az -= bz;
            NORM62(ax, ay, az);
        }
        dot = ax * vx + ay * vy + az * vz;
        dot >>= 12;
        if (dot > 0x3FFFF) {
            dot = 0x3FFFF;
        } else if (dot < -0x40000) {
            dot = -0x40000;
        }
        {
            int cx = ay * vz - az * vy;
            int cy = az * vx - ax * vz;
            int cz = ax * vy - ay * vx;

            h = (D_800B8884[(dot + 0x40000) >> 7] * 2) & 0x3FFC; // half the angle, in bytes
            tab = (u8 *)D_800BF3A0;                              // the sines' (the permuter's find)
            dot = *(short *)((u8 *)D_800BF3A0 + h + 2);          // the cosine
            len = func_8008D2B0(cx, cy, cz) >> 12;
            if (len) {
                cx /= len;
                cy /= len;
                cz /= len;
            }
            sn = *(short *)(tab + h);
            cx *= sn;
            cy *= sn;
            cz *= sn;
            cx >>= 12;
            cy >>= 12;
            cz >>= 12;
            GTE_MTC2(cx, 9);
            GTE_MTC2(cy, 10);
            GTE_MTC2(cz, 11);
            xy = (cx * cy) >> 12;
            GTE_SQR1();
            wz = (dot * cz) >> 12;
            GTE_MFC2(xx, 9);
            GTE_MFC2(yy, 10);
            GTE_MFC2(zz, 11);
            xz = (cx * cz) >> 12;
            wy = (dot * cy) >> 12;
            yz = (cy * cz) >> 12;
            wx = (dot * cx) >> 12;
        }
        m00 = 0x1000 - (yy + zz) * 2;
        m01 = xy - wz;
        m01 *= 2;
        m10 = (xy + wz) * 2;
        m11 = 0x1000 - (xx + zz) * 2;
        m22 = 0x1000 - (xx + yy) * 2;
        m02 = xz + wy;
        m02 *= 2;
        m20 = (xz - wy) * 2;
        m12 = yz - wx;
        m12 *= 2;
        m21 = (yz + wx) * 2;
        if (i == 0) {
            m = o->m_10;
        } else {
            m = c->m_10;
        }
        GTE_CTC2((m00 & 0xFFFF) | (m01 << 16), 0);
        GTE_CTC2((m02 & 0xFFFF) | (m10 << 16), 1);
        GTE_CTC2((m11 & 0xFFFF) | (m12 << 16), 2);
        GTE_CTC2((m20 & 0xFFFF) | (m21 << 16), 3);
        GTE_CTC2(m22, 4);
        m00 = m->m[2][0]; // a dead variable reused (the permuter's find)
        GTE_SET_V0((u16)m->m[0][0] | (m->m[1][0] << 16), m00);
        GTE_MVMVA_RV0();
        GTE_SET_V1((u16)m->m[0][1] | (m->m[1][1] << 16), (int)m->m[2][1]);
        {
            int a, b, e;

            GTE_MFC2(a, 9);
            GTE_MFC2(b, 10);
            GTE_MFC2(e, 11);
            m->m[0][0] = a;
            m->m[1][0] = b;
            m->m[2][0] = e;
        }
        GTE_MVMVA_RV1();
        GTE_SET_V2((u16)m->m[0][2] | (m->m[1][2] << 16), (int)m->m[2][2]);
        {
            int a, b, e;

            GTE_MFC2(a, 9);
            GTE_MFC2(b, 10);
            GTE_MFC2(e, 11);
            m->m[0][1] = a;
            m->m[1][1] = b;
            m->m[2][1] = e;
        }
        GTE_MVMVA_RV2();
        {
            int a, b, e;

            GTE_MFC2(a, 9);
            GTE_MFC2(b, 10);
            GTE_MFC2(e, 11);
            m->m[0][2] = a;
            m->m[1][2] = b;
            m->m[2][2] = e;
        }
    }
    func_80099D48(&c->m_1C, s);
    px -= bx;
    py -= by;
    pz -= bz;
    px >>= s;
    py >>= s;
    pz >>= s;
    m = c->m_10;
    m->t[0] += px;
    m->t[1] += py;
    m->t[2] += pz;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_62", func_8008D880);
#endif

// The square root, rounded (v <<= 2 before the test: after it, GCC moved the
// argument to $t0 and was 45 off)
u32 func_8008DFA0(u32 x) {
    u32 r, rem, v;
    int n;

    if (x < 2) {
        return x;
    }
    v = x;
    r = 0;
    rem = 0;
    n = 15;
    if ((int)x >= 0) {
        int lz;

        GTE_LZC(lz, x);
        lz /= 2;
        n -= lz;
        v = x << (lz * 2);
    }
    do {
        u32 t;

        rem = (rem << 2) | (v >> 30);
        r <<= 1;
        t = r * 2 + 1;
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

void func_8008E054(Node62 *o, int x, int y, int z) {
    int vx = o->m_48.vx;
    int vy = o->m_48.vy;
    int vz = o->m_48.vz;
    int px = o->m_28.vx;
    int py = o->m_28.vy;
    int pz = o->m_28.vz;

    x -= px;
    y -= py;
    z -= pz;
    x -= vx;
    y -= vy;
    z -= vz;
    x >>= 1;
    y >>= 1;
    z >>= 1;
    vx += x;
    vy += y;
    vz += z;
    px += vx;
    py += vy;
    pz += vz;
    o->m_48.vx = vx;
    o->m_48.vy = vy;
    o->m_48.vz = vz;
    o->m_28.vx = px;
    o->m_28.vy = py;
    o->m_28.vz = pz;
}

// Identity inlines: a channel's field through one keeps its address in a
// register for the stores (func_8008E0C4)
static inline SVECTOR *Ang62(SVECTOR *p) {
    return p;
}
static inline Vec62 *Pos62(Vec62 *p) {
    return p;
}

// (the angles' and the position's addresses through Ang62 and Pos62, and
// the position read whole before its stores in the order y, z, x)
void func_8008E0C4(Anim62 *o, Tab62 *t) {
    int a = o->m_00 << 24;
    int b = t->m_00 << 24;
    int n = (a < b ? a : b) >> 24;
    int i;

    for (i = 0; i < n; i++) {
        Pack62 *p = func_800914AC(t, i);
        SVECTOR *d = Ang62(&o->m_08[i].m_14);
        Pack62 q;
        int x, y, z;

        q = *p;
        y = q.m_y;
        z = q.m_z;
        x = q.m_x;
        d->vx = x << 2;
        d->vy = y << 2;
        d->vz = z << 2;
        if (o->m_08[i].m_36 & 0x40) {
            Ent62 *e = func_80091414(t, i);
            Vec62 v;

            Vec62 *dv, *sv;
            long vx, vy, vz;

            SetVec62(&v, e->m_00, e->m_02, e->m_04);
            dv = Pos62(&o->m_08[i].m_28);
            sv = &v;
            vx = sv->vx;
            vy = sv->vy;
            vz = sv->vz;
            dv->vy = vy;
            dv->vz = vz;
            dv->vx = vx;
        }
    }
}

void func_8008E1F8(Anim62 *o, Tab62 *t, int on, int *ids) {
    if (on) {
        Ent62 dent;
        Pack62 def;
        int i, next, n;
        Chan62 *c;
        Pack62 *src;
        Ent62 *esrc;
        s8 *idx;
        s8 *eidx;
        s8 direct;

        dent.m_00 = 0;
        dent.m_02 = 0;
        dent.m_04 = 0;
        def.m_x = 0;
        def.m_y = 0;
        def.m_z = 0;
        i = 0;
        src = t->m_04;
        esrc = t->m_10;
        idx = t->m_08;
        eidx = t->m_0C;
        direct = t->m_03;
        n = (s8)o->m_00;
        c = o->m_08;
        next = *ids++;
        do {
            Pack62 *p;
            Ent62 *e;

            if (direct) {
                p = src++;
            } else {
                p = &def;
                if (idx && *idx == i) {
                    p = src++;
                    idx++;
                }
            }
            if (direct) {
                e = esrc++;
            } else {
                e = &dent;
                if (eidx && *eidx == i) {
                    e = esrc++;
                    eidx++;
                }
            }
            if (i == next) {
                Pack62 q;
                int x, y, z;

                q = *p;
                y = q.m_y;
                z = q.m_z;
                x = q.m_x;
                c->m_14.vx = x << 2;
                c->m_14.vy = y << 2;
                c->m_14.vz = z << 2;
                if (c->m_36 & 0x40) {
                    int x = e->m_00;
                    int y = e->m_02;
                    int z = e->m_04;

                    c->m_28.vx = x;
                    c->m_28.vy = y;
                    c->m_28.vz = z;
                }
                next = *ids++;
            }
            c++;
            i++;
        } while (--n);
    }
}

void func_8008E354(Anim62 *o, Tab62 *t, int on, int *ids) {
    if (on) {
        Pack62 def;
        int i, next, n;
        Chan62 *c;
        Pack62 *src;
        s8 *idx;
        s8 direct;

        def.m_x = 0;
        def.m_y = 0;
        def.m_z = 0;
        i = 0;
        next = *ids++;
        c = o->m_08;
        src = t->m_04;
        idx = t->m_08;
        direct = t->m_03;
        n = (s8)o->m_00;
        do {
            Pack62 *p;

            if (direct) {
                p = src++;
            } else if (idx && *idx == i) {
                p = src++;
                idx++;
            } else {
                p = &def;
            }
            if (i == next) {
                Pack62 q;
                int x, y, z;

                q = *p;
                y = q.m_y;
                z = q.m_z;
                x = q.m_x;
                c->m_14.vx = x << 2;
                c->m_14.vy = y << 2;
                c->m_14.vz = z << 2;
                if (c->m_36 & 0x40) {
                    c->m_40[0] = 0;
                    c->m_40[1] = 0;
                    c->m_40[2] = 0;
                    c->m_48.vx = 0;
                    c->m_48.vy = 0;
                    c->m_48.vz = 0;
                }
                next = *ids++;
            }
            c++;
            i++;
        } while (--n);
    }
}

// An entry zeroed: its first value at its offset, the others through its address
static inline void ZeroEnt62(Ent62 *e) {
    e->m_00 = 0;
    e->m_02 = 0;
    e->m_04 = 0;
}

/* The channels listed set from the tables: their angles, and their
 * positions eased towards the 8-byte entries where both the channel's flag
 * 0x40 and the table's flag 4 are set. */
void func_8008E46C(Anim62 *o, Tab62 *t, int on, int *ids) {
    if (on) {
        Ent62 dent;
        Pack62 def;
        int i, next, n;
        Chan62 *c;
        Pack62 *src;
        Ent62 *esrc;
        s8 *fl;
        s8 *idx;
        s8 *eidx;
        s8 direct;

        c = o->m_08;
        ZeroEnt62(&dent);
        def.m_x = 0;
        def.m_y = 0;
        def.m_z = 0;
        i = 0;
        next = *ids++;
        src = t->m_04;
        esrc = t->m_10;
        fl = t->m_14;
        idx = t->m_08;
        eidx = t->m_0C;
        direct = t->m_03;
        n = (s8)o->m_00;
        do {
            Pack62 *p;
            Ent62 *e;

            if (direct) {
                p = src++;
            } else {
                p = &def;
                if (idx && *idx == i) {
                    p = src++;
                    idx++;
                }
            }
            if (direct) {
                e = esrc++;
            } else {
                e = &dent;
                if (eidx && *eidx == i) {
                    e = esrc++;
                    eidx++;
                }
            }
            if (next == i) {
                Pack62 q;
                int x, y, z;

                int k = *fl;

                if ((c->m_36 & 0x40) && (k & 4)) {
                    func_8008E054((Node62 *)c, e->m_00, e->m_02, e->m_04);
                }
                q = *p;
                y = q.m_y;
                z = q.m_z;
                x = q.m_x;
                c->m_14.vx = x << 2;
                c->m_14.vy = y << 2;
                c->m_14.vz = z << 2;
                next = *ids++;
            }
            fl++;
            c++;
            i++;
        } while (--n);
    }
}

void func_8008E658(Anim62 *o, Model62 *m) {
    int n = m->m_00;
    Part62 **pp = m->m_28;
    int a = o->m_0C;
    Chan62 *c = o->m_08;

    o->m_04 = m;
    if (n) {
        do {
            Part62 *p = *pp;
            u32 w = p->m_24;

            c->m_3C = p;
            if ((w >> 16) == 0x1F80) {
                c->m_10 = w;
            } else if (w) {
                c->m_10 = a;
                a += 0x20;
            }
            c++;
            pp++;
        } while (--n);
    }
    func_800913C0(o);
    *(Pair62 *)o->m_2C = D_800C8D34[o->m_04->m_0A];
}

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_62", func_8008E70C);
