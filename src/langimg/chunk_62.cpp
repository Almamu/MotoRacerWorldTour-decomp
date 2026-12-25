#include "common.h"
#include "psyq.h"
#include "gte.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses, -fmove-all-movables
 * (docs/matching/issue-63-langimg-chunk62.md). */

extern "C" {
struct Vec62 {
    long vx, vy, vz;
};
// A textured face (0x1C bytes, chunk_63's Face63): its three or four
// points' offsets (the fourth 0xFFFF for a triangle), its UVs and flags
struct Face62 {
    u32 m_00;
    u32 m_04;
    u32 m_08;
    int m_uv0Clut; // the first UV and the CLUT
    int m_uv1Page; // the second UV and the page
    u32 m_uv23;    // the third UV (and the fourth's, a quad's)
    int m_flags;   // flags: 0x40000-0x200000 the points to keep, 11-12 a bias
};
// A model's part
struct Part62 {
    u8 m_00[0x14];
    u16 m_faceCount; // how many faces
    u8 m_16[2];
    u16 m_18; // how many points: in threes (low byte), then one at a time
    u8 m_1A[4];
    short m_1E; // the first
    Face62 *m_faces;
    u32 m_matrix;
};
// A point (8 bytes)
struct Pt62 {
    int m_00, m_04;
};
// A model: its parts
struct Model62 {
    short m_partCount; // how many parts
    u8 m_02[8];
    short m_kind;
    Pt62 *m_projected; // its points, projected
    u8 m_10[4];
    Pt62 *m_points; // its points
    u8 m_18[4];
    short m_shift; // its points' shift
    short m_1E;
    int m_size;  // its size
    s8 *m_order; // the channels, in drawing order
    Part62 **m_parts;
    u8 m_2C[0x14];
    u16 m_faceCount; // how many faces of its own
    u8 m_42[0xA];
    Face62 *m_faces;
};
// A channel (0x80 bytes, chunk_64's Chan64)
struct Chan62 {
    u8 m_00[0x10];
    int m_mat;
    SVECTOR m_angles;
    u8 m_1C[0xC];
    Vec62 m_offset;
    u8 m_34[2];
    u16 m_flags; // flags
    u8 m_38[4];
    Part62 *m_part;
    short m_40[3];
    u8 m_46[2];
    Vec62 m_offsetVel;
    u8 m_54[0x2C];
};
// An animation's channels (chunk_64's Anim64)
struct Anim62 {
    u8 m_count; // how many channels
    u8 m_01;
    u16 m_mask; // the channels' mask
    Model62 *m_model;
    Chan62 *m_chans;
    int m_mats;
    u8 m_10[0x14];
    short m_depthBias; // the depth's bias
    u8 m_26;
    s8 m_clutAdd; // added to the CLUTs' high bytes
    u32 m_color;  // the colour
    int m_draw[2];
    u8 m_34[2];
    short m_drawn; // how many faces were drawn
};
// Three coordinates packed in 10 bits each (chunk_64's Pack64, signed)
struct Pack62 {
    int m_x : 10;
    int m_y : 10;
    int m_z : 10;
    unsigned m_w : 2;
};
struct Ent62 {
    short m_x, m_y, m_z, m_06;
};
// Two tables by id (chunk_64's Tab64)
struct Tab62 {
    u8 m_count;
    s8 m_posCount;
    s8 m_angleCount;
    s8 m_direct; // indexed directly
    Pack62 *m_angles;
    s8 *m_angleIds; // the 4-byte entries' ids
    s8 *m_posIds;   // the 8-byte entries' ids
    Ent62 *m_positions;
    s8 *m_flags; // a flag byte per channel (4: eased)
};
struct Owner62 {
    u8 m_00[0x10];
    MATRIX *m_mat;
};
// A node of a tree: its child and its sibling
struct Node62 {
    struct Node62 *m_child;
    Owner62 *m_parent;
    struct Node62 *m_next;
    u8 m_0C[4];
    MATRIX *m_mat;
    u8 m_14[8];
    Vec62 m_pos;
    Vec62 m_offset;
    u8 m_34[2];
    short m_flags; // flags
    u8 m_38[4];
    Vec62 *m_part;
    u8 m_40[8];
    Vec62 m_offsetVel;
};
struct Pair62 {
    int m_00, m_04;
};

extern Pair62 gAnimDrawByKind[];
// The camera (cobjet.h's Camera)
struct Lens62 {
    u8 m_00[0x14];
    int m_14;
    u8 m_18[4];
    int m_1C;
};
struct Cam62 {
    u8 m_00[0x40];
    MATRIX m_40;
    u8 m_60[0xDC];
    Lens62 *m_lens;
};
struct Otl62 {
    u8 m_00[4];
    int m_04; // its length
};
extern Cam62 *D_800C8864;
extern u8 *D_800C8C70;     // the next free GPU packet
extern u_long *D_800CBDC0; // the ordering table
extern Otl62 *D_800CBDC4;
void ClearOTagR(u_long *ot, int n);
// The model's own ordering table
struct Ot62 {
    u_long *m_00;
    u_long *m_04;
    int m_08;
    int m_0C;
    int m_10; // its nearest depth
};
void AnimDrawKind0(Anim62 *a, MATRIX *m);

int func_8009923C(Vec62 *v);
void func_80098768(MATRIX *m, Vec62 *v, Vec62 *out);
Vec62 *func_800997D0(Vec62 *v, Vec62 *a);
void AnimLinkParents(Anim62 *a);
Ent62 *PoseGetPosition(Tab62 *t, int id);
Pack62 *PoseGetAngles(Tab62 *t, int id);

void AnimTreePositions(Node62 *n);
void IkSolveTwoBones(struct Bone62 *o, int k);
int Length3(int x, int y, int z);
int SquaredLength3(int x, int y, int z);
u32 SqrtRound(u32 x);
void ChanEaseOffset(Node62 *o, int x, int y, int z);
void AnimSetPose(Anim62 *o, Tab62 *t);
void AnimSetModel(Anim62 *o, Model62 *m);
void AnimSetPoseListed(Anim62 *o, Tab62 *t, int on, int *ids);
void AnimSetAnglesListed(Anim62 *o, Tab62 *t, int on, int *ids);
void AnimEasePoseListed(Anim62 *o, Tab62 *t, int on, int *ids);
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

void AnimTreePositions(Node62 *n) {
    short f = n->m_flags;

    if (!(f & 0x10)) {
        if (f & 0x20) {
            Vec62 *v = n->m_part;
            Vec62 t;
            MATRIX *m;

            if (f & 0x40) {
                Vec62 *b = &n->m_offset;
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
            m = n->m_parent->m_mat;
            func_80098768(m, v, &n->m_pos);
            func_800997D0(&n->m_pos, (Vec62 *)m->t);
        } else {
            VecCopyL62(&n->m_pos, (Vec62 *)n->m_mat->t);
        }
    }
    if (n->m_child) {
        AnimTreePositions(n->m_child);
    }
    if (n->m_next) {
        AnimTreePositions(n->m_next);
    }
}

// x * x + y * y + z * z, through the GTE's sqr
int SquaredLength3(int x, int y, int z) {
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

int Length3(int x, int y, int z) {
    Vec62 v;

    SetVec62(&v, x, y, z);
    return func_8009923C(&v);
}

// A bone of a chain solved by IkSolveTwoBones (a channel, chunk_40's)
struct Bone62 {
    u8 m_00[8];
    struct Bone62 *m_next; // the next
    u8 m_0C[4];
    MATRIX *m_mat; // its matrix
    u8 m_14[8];
    Vec62 m_pos;
    u8 m_28[0xE];
    u16 m_flags; // flags: 0x100 stretched
    u8 m_38[0x1C];
    Vec62 m_ikPos; // its position
    Vec62 m_ikDir; // towards the next
    u8 m_6C[4];
    int m_length; // its length
};

/* A chain of two bones bent so the third's end stays put: the middle joint
 * placed from the lengths (the bones stretched out when the end is too far),
 * the positions in 1 << (12 - k) units. */
void IkSolveTwoBones(Bone62 *o, int k) {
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

    bx = o->m_ikPos.vx;
    by = o->m_ikPos.vy;
    bz = o->m_ikPos.vz;
    s = 12 - k;
    bx <<= s;
    by <<= s;
    bz <<= s;
    c = o->m_next;
    dx = c->m_next->m_ikPos.vx;
    dy = c->m_next->m_ikPos.vy;
    dz = c->m_next->m_ikPos.vz;
    dx <<= s;
    dy <<= s;
    dz <<= s;
    dx -= bx;
    dy -= by;
    dz -= bz;
    l0 = o->m_length;
    l1 = c->m_length;
    d2 = SquaredLength3(dx, dy, dz);
    d = SqrtRound(d2);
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
    if (sum < d || (lim < d && (o->m_flags & 0x100))) {
        rx = dx * l0;
        ry = dy * l0;
        rz = dz * l0;
        dx *= sum;
        o->m_flags |= 0x100;
        dy *= sum;
        rx >>= 12;
        o->m_ikDir.vx = rx;
        rx += bx;
        ry >>= 12;
        o->m_ikDir.vy = ry;
        ry += by;
        dz *= sum;
        rz >>= 12;
        o->m_ikDir.vz = rz;
        rz += bz;
        dx >>= 12;
        dx += bx;
        dy >>= 12;
        dy += by;
        dz >>= 12;
        dz += bz;
        dx >>= s;
        c->m_ikPos.vx = rx;
        c->m_ikPos.vy = ry;
        c->m_ikPos.vz = rz;
        c->m_next->m_ikPos.vx = dx;
        dy >>= s;
        c->m_next->m_ikPos.vy = dy;
        dz >>= s;
        c->m_next->m_ikPos.vz = dz;
        return;
    }
    ll = l0 * l0;
    a = (ll - l1 * l1 + d2) / (d * 2);
    o->m_flags &= ~0x100;
    rx = c->m_ikPos.vx;
    ry = c->m_ikPos.vy;
    rz = c->m_ikPos.vz;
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
            h = SqrtRound(-e);
        } else {
            h = -SqrtRound(e);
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
    len = Length3(rx, ry, rz) >> 12;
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
    o->m_ikDir.vx = rx;
    rx += bx;
    o->m_ikDir.vy = ry;
    ry += by;
    o->m_ikDir.vz = rz;
    rz += bz;
    c->m_ikPos.vx = rx;
    c->m_ikPos.vy = ry;
    c->m_ikPos.vz = rz;
}

extern "C" {
extern u16 D_800B8884[];   // the arc cosines, by cosine
extern short D_800BF3A0[]; // sines and cosines by angle (4.12), in pairs
Vec62 *func_80099D48(Vec62 *v, int k);
void IkTurnTwoBones(Bone62 *o, int k);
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
        d_ = SqrtRound(SquaredLength3(x, y, z)); \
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
void IkTurnTwoBones(Bone62 *o, int k) {
    Bone62 *c = o->m_next;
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

    g = c->m_next;
    px = c->m_ikPos.vx;
    py = c->m_ikPos.vy;
    pz = c->m_ikPos.vz;
    bx = c->m_pos.vx;
    s = 12 - k;
    by = c->m_pos.vy;
    bz = c->m_pos.vz;
    bx <<= s;
    by <<= s;
    bz <<= s;
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            vx = o->m_pos.vx;
            vy = o->m_pos.vy;
            vz = o->m_pos.vz;
            vx <<= s;
            vy <<= s;
            vz <<= s;
            ax = bx - vx;
            ay = by - vy;
            az = bz - vz;
            NORM62(ax, ay, az);
            vx = o->m_ikDir.vx;
            vy = o->m_ikDir.vy;
            vz = o->m_ikDir.vz;
            NORM62(vx, vy, vz);
        } else {
            vx = g->m_ikPos.vx;
            vy = g->m_ikPos.vy;
            vz = g->m_ikPos.vz;
            vx <<= s;
            vy <<= s;
            vz <<= s;
            vx -= px;
            vy -= py;
            vz -= pz;
            NORM62(vx, vy, vz);
            ax = g->m_pos.vx;
            ay = g->m_pos.vy;
            az = g->m_pos.vz;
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
            len = Length3(cx, cy, cz) >> 12;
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
        m01 = (xy - wz) * 2;
        m02 = (xz + wy) * 2;
        m10 = (xy + wz) * 2;
        m11 = 0x1000 - (xx + zz) * 2;
        m12 = (yz - wx) * 2;
        m20 = (xz - wy) * 2;
        m21 = (yz + wx) * 2;
        m22 = 0x1000 - (xx + yy) * 2;
        if (i == 0) {
            m = o->m_mat;
        } else {
            m = c->m_mat;
        }
        GTE_CTC2((m00 & 0xFFFF) | (m01 << 16), 0);
        GTE_CTC2((m02 & 0xFFFF) | (m10 << 16), 1);
        GTE_CTC2((m11 & 0xFFFF) | (m12 << 16), 2);
        GTE_CTC2((m20 & 0xFFFF) | (m21 << 16), 3);
        GTE_CTC2(m22, 4);
        // The columns rotated: each loaded high half, z, low half. The shift
        // is its own statement so the or is (ior low high) and its result
        // takes the low half's register; written b | (a << 16), GCC puts the
        // shift first and the two halves swap $v0 and $v1.
        {
            int a, b, e;

            a = m->m[1][0];
            e = m->m[2][0];
            b = (u16)m->m[0][0];
            a <<= 16;
            GTE_SET_V0(b | a, e);
            GTE_MVMVA_RV0();
            a = m->m[1][1];
            e = m->m[2][1];
            b = (u16)m->m[0][1];
            a <<= 16;
            GTE_SET_V1(b | a, e);
            GTE_MFC2(a, 9);
            GTE_MFC2(b, 10);
            GTE_MFC2(e, 11);
            m->m[0][0] = a;
            m->m[1][0] = b;
            m->m[2][0] = e;
            GTE_MVMVA_RV1();
            a = m->m[1][2];
            e = m->m[2][2];
            b = (u16)m->m[0][2];
            a <<= 16;
            GTE_SET_V2(b | a, e);
            GTE_MFC2(a, 9);
            GTE_MFC2(b, 10);
            GTE_MFC2(e, 11);
            m->m[0][1] = a;
            m->m[1][1] = b;
            m->m[2][1] = e;
            GTE_MVMVA_RV2();
            GTE_MFC2(b, 9);
            GTE_MFC2(a, 10);
            GTE_MFC2(e, 11);
            m->m[0][2] = b;
            m->m[1][2] = a;
            m->m[2][2] = e;
        }
    }
    func_80099D48(&c->m_pos, s);
    px -= bx;
    py -= by;
    pz -= bz;
    px >>= s;
    py >>= s;
    pz >>= s;
    {
        MATRIX *t = c->m_mat;

        t->t[0] += px;
        t->t[1] += py;
        t->t[2] += pz;
    }
}

// The square root, rounded (v <<= 2 before the test: after it, GCC moved the
// argument to $t0 and was 45 off)
u32 SqrtRound(u32 x) {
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

void ChanEaseOffset(Node62 *o, int x, int y, int z) {
    int vx = o->m_offsetVel.vx;
    int vy = o->m_offsetVel.vy;
    int vz = o->m_offsetVel.vz;
    int px = o->m_offset.vx;
    int py = o->m_offset.vy;
    int pz = o->m_offset.vz;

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
    o->m_offsetVel.vx = vx;
    o->m_offsetVel.vy = vy;
    o->m_offsetVel.vz = vz;
    o->m_offset.vx = px;
    o->m_offset.vy = py;
    o->m_offset.vz = pz;
}

// Identity inlines: a channel's field through one keeps its address in a
// register for the stores (AnimSetPose)
static inline SVECTOR *Ang62(SVECTOR *p) {
    return p;
}
static inline Vec62 *Pos62(Vec62 *p) {
    return p;
}

// (the angles' and the position's addresses through Ang62 and Pos62, and
// the position read whole before its stores in the order y, z, x)
void AnimSetPose(Anim62 *o, Tab62 *t) {
    int a = o->m_count << 24;
    int b = t->m_count << 24;
    int n = (a < b ? a : b) >> 24;
    int i;

    for (i = 0; i < n; i++) {
        Pack62 *p = PoseGetAngles(t, i);
        SVECTOR *d = Ang62(&o->m_chans[i].m_angles);
        Pack62 q;
        int x, y, z;

        q = *p;
        y = q.m_y;
        z = q.m_z;
        x = q.m_x;
        d->vx = x << 2;
        d->vy = y << 2;
        d->vz = z << 2;
        if (o->m_chans[i].m_flags & 0x40) {
            Ent62 *e = PoseGetPosition(t, i);
            Vec62 v;

            Vec62 *dv, *sv;
            long vx, vy, vz;

            SetVec62(&v, e->m_x, e->m_y, e->m_z);
            dv = Pos62(&o->m_chans[i].m_offset);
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

void AnimSetPoseListed(Anim62 *o, Tab62 *t, int on, int *ids) {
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

        dent.m_x = 0;
        dent.m_y = 0;
        dent.m_z = 0;
        def.m_x = 0;
        def.m_y = 0;
        def.m_z = 0;
        i = 0;
        src = t->m_angles;
        esrc = t->m_positions;
        idx = t->m_angleIds;
        eidx = t->m_posIds;
        direct = t->m_direct;
        n = (s8)o->m_count;
        c = o->m_chans;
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
                c->m_angles.vx = x << 2;
                c->m_angles.vy = y << 2;
                c->m_angles.vz = z << 2;
                if (c->m_flags & 0x40) {
                    int x = e->m_x;
                    int y = e->m_y;
                    int z = e->m_z;

                    c->m_offset.vx = x;
                    c->m_offset.vy = y;
                    c->m_offset.vz = z;
                }
                next = *ids++;
            }
            c++;
            i++;
        } while (--n);
    }
}

void AnimSetAnglesListed(Anim62 *o, Tab62 *t, int on, int *ids) {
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
        c = o->m_chans;
        src = t->m_angles;
        idx = t->m_angleIds;
        direct = t->m_direct;
        n = (s8)o->m_count;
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
                c->m_angles.vx = x << 2;
                c->m_angles.vy = y << 2;
                c->m_angles.vz = z << 2;
                if (c->m_flags & 0x40) {
                    c->m_40[0] = 0;
                    c->m_40[1] = 0;
                    c->m_40[2] = 0;
                    c->m_offsetVel.vx = 0;
                    c->m_offsetVel.vy = 0;
                    c->m_offsetVel.vz = 0;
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
    e->m_x = 0;
    e->m_y = 0;
    e->m_z = 0;
}

/* The channels listed set from the tables: their angles, and their
 * positions eased towards the 8-byte entries where both the channel's flag
 * 0x40 and the table's flag 4 are set. */
void AnimEasePoseListed(Anim62 *o, Tab62 *t, int on, int *ids) {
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

        c = o->m_chans;
        ZeroEnt62(&dent);
        def.m_x = 0;
        def.m_y = 0;
        def.m_z = 0;
        i = 0;
        next = *ids++;
        src = t->m_angles;
        esrc = t->m_positions;
        fl = t->m_flags;
        idx = t->m_angleIds;
        eidx = t->m_posIds;
        direct = t->m_direct;
        n = (s8)o->m_count;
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

                if ((c->m_flags & 0x40) && (k & 4)) {
                    ChanEaseOffset((Node62 *)c, e->m_x, e->m_y, e->m_z);
                }
                q = *p;
                y = q.m_y;
                z = q.m_z;
                x = q.m_x;
                c->m_angles.vx = x << 2;
                c->m_angles.vy = y << 2;
                c->m_angles.vz = z << 2;
                next = *ids++;
            }
            fl++;
            c++;
            i++;
        } while (--n);
    }
}

void AnimSetModel(Anim62 *o, Model62 *m) {
    int n = m->m_partCount;
    Part62 **pp = m->m_parts;
    int a = o->m_mats;
    Chan62 *c = o->m_chans;

    o->m_model = m;
    if (n) {
        do {
            Part62 *p = *pp;
            u32 w = p->m_matrix;

            c->m_part = p;
            if ((w >> 16) == 0x1F80) {
                c->m_mat = w;
            } else if (w) {
                c->m_mat = a;
                a += 0x20;
            }
            c++;
            pp++;
        } while (--n);
    }
    AnimLinkParents(o);
    *(Pair62 *)o->m_draw = gAnimDrawByKind[o->m_model->m_kind];
}

#ifdef NON_MATCHING
// The GTE's operations as this function issues them
#define GTE_LIR_N() __asm__ volatile(".word 0x4A4BE012")                 // mvmva 1, 1, 3, 3, 0
#define GTE_LV0_N() __asm__ volatile(".word 0x4A4A6012")                 // mvmva 1, 1, 0, 3, 0
#define GTE_LV1_N() __asm__ volatile(".word 0x4A4AE012")                 // mvmva 1, 1, 1, 3, 0
#define GTE_LIR_SF0() __asm__ volatile("nop\n\tnop\n\t.word 0x4A43E012") // mvmva 0, 1, 3, 3, 0
#define GTE_LV0BK_N() __asm__ volatile(".word 0x4A4A2012")               // mvmva 1, 1, 0, 1, 0
#define GTE_AVSZ3_W() __asm__ volatile("nop\n\tnop\n\t.word 0x4B58002D")
#define GTE_NCLIP_W() __asm__ volatile("nop\n\tnop\n\t.word 0x4B400006")
#define GTE_RTPT_N() __asm__ volatile(".word 0x4A280030")
#define ADD_PRIM62(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

// A value split in 15-bit halves, its sign on both
#define SPLIT62(x, hi) \
    ({ \
        if (x < 0) { \
            x = -x; \
            hi = -(x >> 15); \
            x = -(x & 0x7FFF); \
        } else { \
            hi = x >> 15; \
            x &= 0x7FFF; \
        } \
    })

// The rotation: the light matrix times m, column by column (each variable
// reused as the original's registers are)
static inline void Mul62(int *m) {
    int a, b, c, d, e, f;

    a = m[0];
    b = m[1];
    c = m[3];
    GTE_MTC2(a, 9);
    GTE_MTC2(b >> 16, 10);
    GTE_MTC2(c, 11);
    a = (u32)a >> 16;
    c = (u32)c >> 16;
    GTE_LIR_N();
    d = m[2];
    GTE_MTC2(c, 1);
    a |= d << 16;
    GTE_MTC2(a, 0);
    GTE_MFC2(a, 9);
    GTE_MFC2(c, 10);
    GTE_MFC2(e, 11);
    GTE_LV0_N();
    d = (b & 0xFFFF) | (d & 0xFFFF0000);
    GTE_MTC2(d, 2);
    GTE_LWC2(3, 16, m);
    GTE_MFC2(b, 9);
    GTE_MFC2(d, 10);
    GTE_MFC2(f, 11);
    GTE_LV1_N();
    GTE_CTC2((a & 0xFFFF) | (b << 16), 0);
    GTE_CTC2((e & 0xFFFF) | (f << 16), 3);
    GTE_MFC2(a, 9);
    GTE_MFC2(b, 10);
    GTE_CTC2((a & 0xFFFF) | (c << 16), 1);
    GTE_MFC2(a, 11);
    GTE_CTC2((d & 0xFFFF) | (b << 16), 2);
    GTE_CTC2(a, 4);
}

// The translation: v by the light matrix plus the background colour, in two
// halves of 15 bits (the high one unscaled and shifted back by 3)
static inline void Tr62(Vec62 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;
    int xh, yh, zh;

    SPLIT62(x, xh);
    SPLIT62(y, yh);
    SPLIT62(z, zh);
    GTE_MTC2(xh, 9);
    GTE_MTC2(yh, 10);
    GTE_MTC2(zh, 11);
    GTE_LIR_SF0();
    GTE_MTC2((x & 0xFFFF) | (y << 16), 0);
    GTE_MTC2(z, 1);
    GTE_MFC2(xh, 25);
    GTE_MFC2(yh, 26);
    GTE_MFC2(zh, 27);
    GTE_LV0BK_N();
    xh <<= 3;
    yh <<= 3;
    zh <<= 3;
    GTE_MFC2(x, 25);
    GTE_MFC2(y, 26);
    GTE_MFC2(z, 27);
    x += xh;
    y += yh;
    z += zh;
    GTE_CTC2(x, 5);
    GTE_CTC2(y, 6);
    GTE_CTC2(z, 7);
}

/* gAnimDrawByKind[0]: a kind 0 model drawn in its flat colour (chunk_63's
 * AnimDrawKind1 and AnimDrawKind1Lit draw kind 1, flat and lit; chunk_40
 * calls AnimDrawKind1 DrawShadow, picked when its m_304 is set, but nothing
 * in the drawing itself says shadow): the Z scale factors from
 * the model's size and depth, an ordering table of its own linked into the
 * main one, then each channel's faces projected three points at a time with
 * the light matrix times the channel's matrix (the points its other faces
 * share kept in the model's projected points as the flags ask), then its
 * remaining points projected there, and last the model's own faces from
 * those.
 *
 * NON_MATCHING: 790 instructions where the original has 791, 251 differ
 * aligned: a and the channel count are spilled where the original keeps
 * them in $s7 and $s4 (so reload's spills take saved registers), the
 * original spills the channel pointer (0x50) and reads it back for its part,
 * and schedules the loads at the top otherwise. */
void AnimDrawKind0(Anim62 *a, MATRIX *m) {
    int zsf3, zsf4;
    Chan62 *chans;
    s8 *order;
    u_long *ot;
    u32 colw;
    int col;
    int nch;
    Model62 *model;
    u8 *pts;
    u8 *proj;
    int sh, scale, size, w, d, bias, sz, otz, z0, r, k, k2, near, ln;
    Lens62 *l;
    Ot62 sub;
    Ot62 *s;
    u_long *e;
    u_long *p;
    int cnt;
    int len;
    int c; // the division's constant, then the packet table (as AnimDrawKind1)

    GTE_CFC2(zsf4, 30);
    do {
        GTE_CFC2(zsf3, 29);
    } while (0);
    GTE_CTC2(0, 28);
    GTE_CTC2(0, 27);
    if (!m) {
        m = &D_800C8864->m_40;
    }
    GTE_SET_LIGHT_M(m);
    GTE_CTC2(m->t[1], 14);
    GTE_CTC2(m->t[0], 13);
    GTE_CTC2(m->t[2], 15);
    model = a->m_model;
    nch = (s8)a->m_count;
    order = model->m_order;
    sh = model->m_shift;
    chans = a->m_chans;
    scale = 0x1000;
    scale <<= sh;
    bias = -a->m_depthBias;
    pts = (u8 *)model->m_points;
    proj = (u8 *)model->m_projected;
    size = MULSHIFT(model->m_size, 0x1199, 12);
    l = D_800C8864->m_lens;
    w = (scale >> 8) * l->m_14;
    // The lens product, its quotients and the packet table as AnimDrawKind1's
    ln = l->m_1C << 16;
    d = ln / (w * 3);
    bias -= 16;
    ln = ln / (w * 4);
    GTE_CTC2(d, 29);
    GTE_CTC2(ln, 30);
    s = &sub;
    GTE_SET_RT_V((MATRIX *)chans[*order].m_mat);
    GTE_MTC2(0, 1);
    GTE_MTC2(0, 0);
    GTE_RTPS();
    GTE_MFC2(sz, 19);
    GTE_MTC2(sz, 17);
    GTE_MTC2(sz, 18);
    GTE_AVSZ3_W();
    GTE_MFC2(otz, 7);
    z0 = otz + bias;
    z0 = z0 < -0xBF ? -0xBF : (z0 > 0x7FA ? 0x7FA : z0);
    r = MULSHIFT(size, scale, 24);
    c = 0x100000;
    k = c / (r * 2);
    k2 = 0x7FFF000 / (sz + r);
    if (k < k2) {
        k2 = k;
    }
    k = k2;
    {
        int a3 = k / 3;
        int a4 = k / 4;

        GTE_CTC2(a3, 29);
        GTE_CTC2(a4, 30);
    }
    near = ((sz - r) * k) >> 12;
    s->m_08 = 0x100;
    s->m_0C = 0x80;
    c = (int)D_800C8C70;
    s->m_00 = (u_long *)c;
    D_800C8C70 = (u8 *)((u_long *)c + 0x200);
    ClearOTagR((u_long *)c, 0x200);
    e = D_800CBDC0 + z0;
    *s->m_00 = *e;
    *e = (u_long)(s->m_00 + 0x1FF) & 0xFFFFFF;
    p = (u_long *)D_800C8C70;
    s->m_10 = near - 0x80;
    s->m_04 = s->m_00;
    col = a->m_clutAdd << 24;
    len = D_800CBDC4->m_04;
    ot = sub.m_04;
    colw = a->m_color;
    cnt = 0;
    if (nch) {
        do {
            Chan62 *c = &chans[*order++];
            u16 fl = c->m_flags;
            int nf;
            Face62 *f;
            u32 w0, w1;

            if (fl & 0x30) {
                continue;
            }
            if ((fl & a->m_mask) != a->m_mask) {
                continue;
            }
            Mul62((int *)c->m_mat);
            Tr62((Vec62 *)&((int *)c->m_mat)[5]);
            f = c->m_part->m_faces;
            nf = c->m_part->m_faceCount;
            w0 = f->m_00;
            w1 = f->m_04;
            for (; nf != 0; nf--, f++) {
                u32 i0 = w0 & 0xFFFF;
                u32 i1 = w0 >> 16;
                u32 i2 = w1 & 0xFFFF;
                u32 i3;
                int ff;
                int flag, ms, z, b;
                u_long *q;

                GTE_LWC2(0, 0, pts + i0);
                GTE_LWC2(1, 4, pts + i0);
                GTE_LWC2(2, 0, pts + i1);
                GTE_LWC2(3, 4, pts + i1);
                GTE_LWC2(4, 0, pts + i2);
                GTE_LWC2(5, 4, pts + i2);
                i3 = w1 >> 16;
                GTE_RTPT();
                ff = f->m_flags;
                w0 = f[1].m_00;
                w1 = f[1].m_04;
                if (ff & 0x40000) {
                    GTE_SWC2(12, 0, proj + i0);
                    GTE_SWC2(17, 4, proj + i0);
                }
                if (ff & 0x80000) {
                    GTE_SWC2(13, 0, proj + i1);
                    GTE_SWC2(18, 4, proj + i1);
                }
                if (ff & 0x100000) {
                    GTE_SWC2(14, 0, proj + i2);
                    GTE_SWC2(19, 4, proj + i2);
                }
                GTE_CFC2(flag, 31);
                if (i3 == 0xFFFF) {
                    if (flag & 0x7E038000) {
                        continue;
                    }
                    GTE_NCLIP();
                    do {
                        p[1] = colw | 0x24000000;
                    } while (0);
                    GTE_MFC2(ms, 24);
                    q = p;
                    if (ms <= 0) {
                        continue;
                    }
                    GTE_SWC2(12, 8, q);
                    GTE_SWC2(13, 16, q);
                    GTE_SWC2(14, 24, q);
                    p[0] = 0x07000000;
                    GTE_AVSZ3();
                    p[3] = f->m_uv0Clut + col;
                    p[5] = f->m_uv1Page;
                    ((u16 *)p)[14] = f->m_uv23;
                    b = (ff << 19) & 0xC0000000;
                    GTE_MFC2(z, 7);
                    b >>= 27;
                    GTE_CFC2(flag, 31);
                    z += b;
                    if (!(flag & 0x12)) {
                        z -= sub.m_10;
                        if (!(z & 0x200)) {
                            if (z >= len - 5) {
                                z = len - 6;
                            }
                            ADD_PRIM62(ot + z, p);
                            p += 8;
                        }
                    }
                } else {
                    int f2;

                    GTE_NCLIP();
                    p[1] = colw | 0x2C000000;
                    q = p;
                    GTE_MFC2(ms, 24);
                    if (ms <= 0 && !(ff & 0x200000)) {
                        continue;
                    }
                    GTE_SWC2(12, 8, q);
                    GTE_SWC2(13, 16, q);
                    GTE_SWC2(14, 32, q);
                    GTE_LWC2(0, 0, pts + i3);
                    GTE_LWC2(1, 4, pts + i3);
                    GTE_RTPS();
                    p[0] = 0x09000000;
                    GTE_SWC2(14, 24, q);
                    p[3] = f->m_uv0Clut + col;
                    p[5] = f->m_uv1Page;
                    if (ff & 0x200000) {
                        GTE_SWC2(14, 0, proj + i3);
                        GTE_SWC2(19, 4, proj + i3);
                    }
                    GTE_CFC2(f2, 31);
                    flag |= f2;
                    if (flag & 0x7E038000) {
                        continue;
                    }
                    if (ms <= 0) {
                        continue;
                    }
                    GTE_AVSZ4();
                    {
                        u32 uv = f->m_uv23;

                        ((u16 *)p)[18] = uv;
                        ((u16 *)p)[14] = uv >> 16;
                    }
                    GTE_MFC2(z, 7);
                    b = (ff << 19) & 0xC0000000;
                    b >>= 27;
                    z += b;
                    GTE_CFC2(flag, 31);
                    if (!(flag & 0x12)) {
                        z -= sub.m_10;
                        if (!(z & 0x200)) {
                            if (z >= len - 5) {
                                z = len - 6;
                            }
                            ADD_PRIM62(ot + z, p);
                            p += 10;
                        }
                    }
                }
                cnt++;
            }
            {
                int n = c->m_part->m_18;

                if (n) {
                    int n3 = n & 0xFF;
                    int n1 = n >> 8;
                    Pt62 *v = (Pt62 *)pts + c->m_part->m_1E;
                    u8 *q = proj + c->m_part->m_1E * 8;
                    int x0 = v->m_00;
                    int z0_ = v->m_04;

                    if (n3) {
                        int x1 = v[1].m_00;
                        int z1 = v[1].m_04;

                        do {
                            GTE_MTC2(x0, 0);
                            GTE_MTC2(z0_, 1);
                            GTE_MTC2(x1, 2);
                            GTE_MTC2(z1, 3);
                            GTE_LWC2(4, 16, v);
                            GTE_LWC2(5, 20, v);
                            GTE_RTPT();
                            v += 3;
                            n3--;
                            x0 = v[0].m_00;
                            z0_ = v[0].m_04;
                            x1 = v[1].m_00;
                            do {
                                z1 = v[1].m_04;
                            } while (0);
                            GTE_SWC2(12, 0, q);
                            GTE_SWC2(17, 4, q);
                            GTE_SWC2(13, 8, q);
                            GTE_SWC2(18, 12, q);
                            GTE_SWC2(14, 16, q);
                            GTE_SWC2(19, 20, q);
                            q += 0x18;
                        } while (n3);
                    }
                    while (n1) {
                        GTE_MTC2(x0, 0);
                        GTE_MTC2(z0_, 1);
                        GTE_RTPS();
                        v++;
                        n1--;
                        x0 = v->m_00;
                        z0_ = v->m_04;
                        GTE_SWC2(14, 0, q);
                        GTE_SWC2(19, 4, q);
                        q += 8;
                    }
                }
            }
        } while (--nch);
    }
    {
        Model62 *mo = a->m_model;
        int nf = mo->m_faceCount;
        Face62 *f = mo->m_faces;

        for (; nf != 0; nf--, f++) {
            u32 w0 = f->m_00;
            u32 w1 = f->m_04;
            u8 *vb = proj + (w0 >> 16);
            u8 *va = proj + (w0 & 0xFFFF);
            u8 *vc = proj + (w1 & 0xFFFF);
            u32 i3 = w1 >> 16;
            int ms, z, b;
            u_long *q;

            GTE_LWC2(12, 0, va);
            GTE_LWC2(17, 4, va);
            GTE_LWC2(13, 0, vb);
            GTE_LWC2(18, 4, vb);
            GTE_LWC2(14, 0, vc);
            GTE_LWC2(19, 4, vc);
            if (i3 == 0xFFFF) {
                GTE_NCLIP();
                p[1] = colw | 0x24000000;
                q = p;
                GTE_MFC2(ms, 24);
                if (ms <= 0) {
                    continue;
                }
                GTE_SWC2(12, 8, q);
                GTE_SWC2(13, 16, q);
                GTE_SWC2(14, 24, q);
                do {
                    p[0] = 0x07000000;
                } while (0);
                GTE_AVSZ3();
                {
                    int e0 = f->m_uv0Clut;
                    int e1 = f->m_uv1Page;
                    u16 e2 = f->m_uv23;

                    e0 += col;
                    p[3] = e0;
                    p[5] = e1;
                    ((u16 *)p)[14] = e2;
                }
                b = f->m_flags;
                GTE_MFC2(z, 7);
                b = (b << 19) & 0xC0000000;
                b >>= 27;
                z += b;
                z -= sub.m_10;
                if (!(z & 0x200)) {
                    if (z >= len - 5) {
                        z = len - 6;
                    }
                    ADD_PRIM62(ot + z, p);
                    p += 8;
                }
            } else {
                u8 *vd;

                GTE_NCLIP();
                q = p;
                GTE_SWC2(12, 8, q);
                GTE_SWC2(13, 16, q);
                GTE_SWC2(14, 32, q);
                GTE_MFC2(ms, 24);
                vd = proj + i3;
                GTE_LWC2(14, 0, vd);
                GTE_NCLIP_W();
                do {
                    p[1] = colw | 0x2C000000;
                } while (0);
                if (ms <= 0) {
                    int ms2;

                    GTE_MFC2(ms2, 24);
                    if (ms2 >= 0) {
                        continue;
                    }
                }
                GTE_LWC2(16, 4, vd);
                do {
                    p[0] = 0x09000000;
                } while (0);
                {
                    int e0 = f->m_uv0Clut;
                    int e1 = f->m_uv1Page;

                    e0 += col;
                    p[3] = e0;
                    p[5] = e1;
                }
                GTE_SWC2(14, 24, q);
                GTE_AVSZ4();
                {
                    u32 uv = f->m_uv23;

                    ((u16 *)p)[18] = uv;
                    ((u16 *)p)[14] = uv >> 16;
                }
                b = f->m_flags;
                GTE_MFC2(z, 7);
                b = (b << 19) & 0xC0000000;
                b >>= 27;
                z += b;
                z -= sub.m_10;
                if (!(z & 0x200)) {
                    if (z >= len - 5) {
                        z = len - 6;
                    }
                    ADD_PRIM62(ot + z, p);
                    p += 10;
                }
            }
            cnt++;
        }
    }
    D_800C8C70 = (u8 *)p;
    a->m_drawn = cnt;
    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_62", AnimDrawKind0);
#endif
