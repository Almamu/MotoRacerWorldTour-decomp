#include "common.h"
#include "match.h"
#include "psyq.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/anim.h"
#include "langimg/frame.h"
#include "langimg/vecmath.h"
#include "langimg/ui.h"
#include "langimg/backdrop.h"

/* The animations' poses and drawing: one file (docs/source_files.md), the old chunk_62, chunk_63
 * and chunk_64's head, to the deferred inlines MatRotationSV_64 and PosFromVec that end it. Its
 * data, gAnimDrawByKind, names chunk_62's and chunk_63's drawing functions. Built with GCC
 * 2.91.66, -G8, split addresses, -fmove-all-movables (docs/matching/issue-63-langimg-chunk62.md,
 * issue-64-langimg-chunk63.md, issue-65-langimg-chunk64.md). */

// A point as two words, the way the GTE's VXY0 and VZ0 take it
struct Pt62 {
    int m_00, m_04;
};

extern "C" {
void ClearOTagR(u_long *ot, int n);
}

// All three read first
static inline void VecCopyL62(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

void AnimTreePositions(AnimChannel *n) {
    short f = n->m_flags;

    if (!(f & 0x10)) {
        if (f & 0x20) {
            Vector3 *v = &n->m_part->m_pos;
            Vector3 t;
            MATRIX *m;

            if (f & 0x40) {
                Vector3 *b = &n->m_offset;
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
            VecRotate(m, v, &n->m_pos);
            VecAdd(&n->m_pos, (Vector3 *)m->t);
        } else {
            VecCopyL62(&n->m_pos, (Vector3 *)n->m_mat->t);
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

static inline void SetVec62(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

int Length3(int x, int y, int z) {
    Vector3 v;

    SetVec62(&v, x, y, z);
    return VecLength(&v);
}

/* A chain of two bones bent so the third's end stays put: the middle joint
 * placed from the lengths (the bones stretched out when the end is too far),
 * the positions in 1 << (12 - k) units. */
void IkSolveTwoBones(AnimChannel *o, int k) {
    int s;
    int bx, by, bz;
    AnimChannel *c;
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
extern u16 gAcosTable[];     // the arc cosines, by cosine
extern short gSinCosTable[]; // sines and cosines by angle (4.12), in pairs
void IkTurnTwoBones(AnimChannel *o, int k);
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
void IkTurnTwoBones(AnimChannel *o, int k) {
    AnimChannel *c = o->m_next;
    int px, py, pz;
    int bx, by, bz;
    int i;
    AnimChannel *g;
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

            h = (gAcosTable[(dot + 0x40000) >> 7] * 2) & 0x3FFC; // half the angle, in bytes
            tab = (u8 *)gSinCosTable;                            // the sines' (the permuter's find)
            dot = *(short *)((u8 *)gSinCosTable + h + 2);        // the cosine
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
    VecShr(&c->m_pos, s);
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

void ChanEaseOffset(AnimChannel *o, int x, int y, int z) {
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
static inline Vector3 *Pos62(Vector3 *p) {
    return p;
}

// (the angles' and the position's addresses through Ang62 and Pos62, and
// the position read whole before its stores in the order y, z, x)
void AnimSetPose(Anim *o, Pose *t) {
    int a = (u8)o->m_count << 24; // read unsigned (lbu), as the pose's
    int b = t->m_count << 24;
    int n = (a < b ? a : b) >> 24;
    int i;

    for (i = 0; i < n; i++) {
        PoseAngles *p = PoseGetAngles(t, i);
        SVECTOR *d = Ang62(&o->m_chans[i].m_angles);
        PoseAngles q;
        int x, y, z;

        q = *p;
        y = q.m_y;
        z = q.m_z;
        x = q.m_x;
        d->vx = x << 2;
        d->vy = y << 2;
        d->vz = z << 2;
        if (o->m_chans[i].m_flags & 0x40) {
            PosePosition *e = PoseGetPosition(t, i);
            Vector3 v;

            Vector3 *dv, *sv;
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

void AnimSetPoseListed(Anim *o, Pose *t, int on, int *ids) {
    if (on) {
        PosePosition dent;
        PoseAngles def;
        int i, next, n;
        AnimChannel *c;
        PoseAngles *src;
        PosePosition *esrc;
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
            PoseAngles *p;
            PosePosition *e;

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
                PoseAngles q;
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

void AnimSetAnglesListed(Anim *o, Pose *t, int on, int *ids) {
    if (on) {
        PoseAngles def;
        int i, next, n;
        AnimChannel *c;
        PoseAngles *src;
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
            PoseAngles *p;

            if (direct) {
                p = src++;
            } else if (idx && *idx == i) {
                p = src++;
                idx++;
            } else {
                p = &def;
            }
            if (i == next) {
                PoseAngles q;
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
static inline void ZeroEnt62(PosePosition *e) {
    e->m_x = 0;
    e->m_y = 0;
    e->m_z = 0;
}

/* The channels listed set from the tables: their angles, and their
 * positions eased towards the 8-byte entries where both the channel's flag
 * 0x40 and the table's flag 4 are set. */
void AnimEasePoseListed(Anim *o, Pose *t, int on, int *ids) {
    if (on) {
        PosePosition dent;
        PoseAngles def;
        int i, next, n;
        AnimChannel *c;
        PoseAngles *src;
        PosePosition *esrc;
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
            PoseAngles *p;
            PosePosition *e;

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
                PoseAngles q;
                int x, y, z;

                int k = *fl;

                if ((c->m_flags & 0x40) && (k & 4)) {
                    ChanEaseOffset((AnimChannel *)c, e->m_x, e->m_y, e->m_z);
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

void AnimSetModel(Anim *o, AnimModel *m) {
    int n = m->m_partCount;
    AnimPart **pp = m->m_parts;
    int a = o->m_mats;
    AnimChannel *c = o->m_chans;

    o->m_model = m;
    if (n) {
        do {
            AnimPart *p = *pp;
            u32 w = p->m_matrix;

            c->m_part = p;
            if ((w >> 16) == 0x1F80) {
                c->m_mat = (MATRIX *)w;
            } else if (w) {
                c->m_mat = (MATRIX *)a;
                a += 0x20;
            }
            c++;
            pp++;
        } while (--n);
    }
    AnimLinkParents(o);
    o->m_draw = gAnimDrawByKind[o->m_model->m_kind];
}

// The GTE's operations as this function issues them
#define GTE_LIR_N() __asm__ volatile(".word 0x4A4BE012")                 // mvmva 1, 1, 3, 3, 0
#define GTE_LV0_N() __asm__ volatile(".word 0x4A4A6012")                 // mvmva 1, 1, 0, 3, 0
#define GTE_LV1_N() __asm__ volatile(".word 0x4A4AE012")                 // mvmva 1, 1, 1, 3, 0
#define GTE_LIR_SF0() __asm__ volatile("nop\n\tnop\n\t.word 0x4A43E012") // mvmva 0, 1, 3, 3, 0
#define GTE_LV0BK_N() __asm__ volatile(".word 0x4A4A2012")               // mvmva 1, 1, 0, 1, 0
#define GTE_AVSZ3_W() __asm__ volatile("nop\n\tnop\n\t.word 0x4B58002D")
#define GTE_NCLIP_W() __asm__ volatile("nop\n\tnop\n\t.word 0x4B400006")
#define GTE_RTPT_N() __asm__ volatile(".word 0x4A280030")
// rtpt after one nop, as chunk_07's GTE_RTPT_1 (SkidMarksDrawSeen): AnimDrawKind0's channel faces
#define GTE_RTPT_1() __asm__ volatile("nop\n\t.word 0x4A280030")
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
static inline void Tr62(Vector3 *v) {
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
 * AnimDrawKind1 and AnimDrawKind1Lit draw kind 1, flat and lit; chunk_38
 * calls AnimDrawKind1 DrawShadow, picked when its m_304 is set, but nothing
 * in the drawing itself says shadow): the Z scale factors from
 * the model's size and depth, an ordering table of its own linked into the
 * main one, then each channel's faces projected three points at a time with
 * the light matrix times the channel's matrix (the points its other faces
 * share kept in the model's projected points as the flags ask), then its
 * remaining points projected there, and last the model's own faces from
 * those. */
// Group X2: a declared Anim *const (251 -> 249 aligned).
// Group D71c: nch reused for the faces, cnt's two dos, the GTE reads and
// writes at the top in plain order (249 -> 170 aligned); the clamps on a copy
// of z and the second point loop's v++ dropped (160).
// Group D71d: the first channel's address early (c0), the scale shifted in
// sh and copied, the second flag reads in a variable of their own, the model
// faces' depth summed into b, and nf pinned (160 -> 136 aligned).
// Group D80: the bias negated into a variable set once, the shift read into
// k, the first matrix read before the ctc2s, d and size pinned (136 -> 107).
// Group D80b: the shift a local shifting sh (pinned $a1), fl an int (107 -> 104).
// Group D80c: s = &sub before a barrier with ln pinned, c0 as an integer sum
// (104 -> 102).
// Group D89: ln, d and sh unpinned, a barrier after ln's ctc2 and two
// KEEP_LIVE(mm)s (102 -> 100; the 0x200 in the original's place).
// Group D91: rtpt after one nop with the flags read after it (ff kept live),
// one face pointer for both face loops, the triangle arm's q copy and loads,
// the bias and second flag per arm (100 -> 76 aligned).
// Group D93: ms, q and z per arm, the depth read into a block-local zt, the quad
// arm's words loaded before their stores with its last swc2 after them, ff kept
// live twice (76 -> 47 aligned; the channel face loop is the original's).
// Group D97: v stepped again, the point counts in nf, the model face loop as
// the channel one, its constants' stores plain, the uv words in zc and z kept
// live past the sums (47 aligned -> matching).
void AnimDrawKind0(Anim *const a, MATRIX *m) {
    int zsf3, zsf4;
    AnimChannel *chans;
    s8 *order;
    u_long *ot;
    u32 colw;
    int col;
    int nch;
    AnimModel *model;
    u8 *pts;
    u8 *proj;
    int scale, w, bias, sz, otz, z0, r, k, k2, near;
    // D89: ln, d and sh are no longer pinned (D80, D80b, D80c pinned them to
    // $v1, $a1 and $a1): the pins on $a1 were more sets of $a1, which cost
    // ClearOTagR's 0x200 the scheduler's boost (it went first in its block).
    // Local alloc now gives them the original's registers itself: see the
    // barrier after GTE_CTC2(ln, 30) and the KEEP_LIVEs on mm below
    int ln;
    int d;
    // D91: one face pointer for the channels' faces and the model's, as the
    // original's (one pseudo with a long life, so it is allocated after the
    // loop's temporaries and takes $t0 for both; one per loop took $v1)
    AnimFace *f;
    // D80: pinned. Global alloc ranks scale (3 references) over size (2), the
    // two swapped in $t1/$t2 (113 -> 107)
    register int size asm("$9");
    // D80b: the original shifts the 0x1000 in $a1 by the shift loaded into $v0,
    // right after the load
    int sh;
    CameraLens *l;
    AnimOt sub;
    AnimOt *s;
    u_long *e;
    u_long *p;
    int cnt;
    int len;
    AnimChannel *c0;
    MATRIX *mm;
    int nb;
    int c; // the division's constant, then the packet table (as AnimDrawKind1)

    GTE_CFC2(zsf3, 29);
    GTE_CFC2(zsf4, 30);
    GTE_CTC2(0, 27);
    GTE_CTC2(0, 28);
    if (!m) {
        m = &gCamera->m_40;
    }
    GTE_SET_LIGHT_M(m);
    GTE_CTC2(m->t[0], 13);
    GTE_CTC2(m->t[1], 14);
    GTE_CTC2(m->t[2], 15);
    model = a->m_model;
    nch = (s8)a->m_count;
    order = model->m_order;
    // D80b: the shift a local of its own ($v0), shifting sh, set to 0x1000 first
    // ($a1): the original's sllv right after the load (D80's k read the shift
    // into $a2 and shifted after the channel's address)
    {
        int ks = model->m_shift;

        sh = 0x1000;
        sh <<= ks;
    }
    chans = a->m_chans;
    // D71d: the first channel's address early, as the original's $a3 (its
    // instruction count with it, 791)
    // D80c: as an integer sum, the scaled index first: the original's `addu $a3,
    // $a3, $s7` (&chans[*order] adds the other way round, 103 -> 102)
    c0 = (AnimChannel *)((*order << 7) + (u32)chans);
    // D71d: sh copied into scale just before w, as the original's `addu $t2,
    // $a1, $zero`
    // D80: the negated bias in a variable set once, so sched1 sinks its load
    // below the channels' (nb's neg is raised): reload then hands its spill
    // registers out in the original's rotation (0x1199 $s7, 12 $t9)
    nb = -a->m_depthBias;
    pts = (u8 *)model->m_points;
    proj = (u8 *)model->m_projected;
    size = MULSHIFT(model->m_size, 0x1199, 12);
    l = gCamera->m_lens;
    scale = sh;
    w = (scale >> 8) * l->m_14;
    // The lens product, its quotients and the packet table as AnimDrawKind1's
    ln = l->m_1C << 16;
    d = ln / (w * 3);
    // D80c: a workaround. s's addiu right after d's quotient, the bias after it,
    // as the original's: sched1 moves neither across the barrier (104 -> 103,
    // with ln pinned then; still needed unpinned, 100 -> 123 without it)
    s = &sub;
    bias = nb - 16;
    DELAY_SLOT_BARRIER();
    ln = ln / (w * 4);
    // D80: the first channel's matrix read before the ctc2s, as the
    // original's `lw $a0, 0x10($a3)` (no nop before its first lw)
    mm = (MATRIX *)c0->m_mat;
    // D89: a workaround. Local alloc ranked d's quantity (d, w * 3 and w << 1
    // tied: 7 references over 18 insns) over mm (2 over 6), so d took $a0 and
    // mm $a1, and sh and l moved with them. Two more reads of mm (no
    // instruction) rank it first: mm takes $a0, d $a1, l $a2 and sh $a1, as
    // the original's, with nothing pinned (120 -> 100 aligned)
    KEEP_LIVE(mm);
    KEEP_LIVE(mm);
    GTE_CTC2(d, 29);
    GTE_CTC2(ln, 30);
    // D89: a workaround. With sched2 on, local alloc first tries a quantity
    // over a life stretched by an insn either way: ln's then reached
    // GTE_SET_RT_V's clobber of $v1 and it took $a0. The barrier (an insn, no
    // instruction) keeps the clobber out of the stretch, and ln takes the
    // original's $v1 unpinned (139 -> 120 aligned, d and sh unpinned too)
    DELAY_SLOT_BARRIER();
    GTE_SET_RT_V(mm);
    GTE_MTC2(0, 0);
    GTE_MTC2(0, 1);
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
    c = (int)gPacketNext;
    s->m_00 = (u_long *)c;
    gPacketNext = (u8 *)((u_long *)c + 0x200);
    ClearOTagR((u_long *)c, 0x200);
    e = gOt + z0;
    *s->m_00 = *e;
    *e = (u_long)(s->m_00 + 0x1FF) & 0xFFFFFF;
    p = (u_long *)gPacketNext;
    s->m_10 = near - 0x80;
    s->m_04 = s->m_00;
    col = a->m_clutAdd << 24;
    len = gOtBuffer->m_len;
    ot = sub.m_04;
    colw = a->m_color;
    cnt = 0;
    if (nch) {
        do {
            AnimChannel *c = &chans[*order++];
            // D80b: an int, so the mask test is the original's `and $v0, $a0, $v1`
            int fl = c->m_flags;
            int nf;
            u32 w0, w1;

            if (fl & 0x30) {
                continue;
            }
            if ((fl & a->m_mask) != a->m_mask) {
                continue;
            }
            Mul62((int *)c->m_mat);
            Tr62((Vector3 *)&((int *)c->m_mat)[5]);
            f = c->m_part->m_faces;
            nf = c->m_part->m_faceCount;
            w0 = f->m_00;
            w1 = f->m_04;
            for (; nf != 0; f++, nf--) {
                u32 i0 = w0 & 0xFFFF;
                u32 i1 = w0 >> 16;
                u32 i2 = w1 & 0xFFFF;
                u32 i3;
                int ff;
                int flag;

                GTE_LWC2(0, 0, pts + i0);
                GTE_LWC2(1, 4, pts + i0);
                GTE_LWC2(2, 0, pts + i1);
                GTE_LWC2(3, 4, pts + i1);
                GTE_LWC2(4, 0, pts + i2);
                GTE_LWC2(5, 4, pts + i2);
                i3 = w1 >> 16;
                // D91: rtpt after one nop, and the flags read after it between the
                // next face's two words, as the original's (with KEEP_LIVE(ff) below)
                GTE_RTPT_1();
                w0 = f[1].m_00;
                ff = f->m_flags;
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
                    // D91: the bias and the second flag a pair per arm: block-local, the
                    // flag tried over the add before it takes the original's $v1
                    int b, fz;
                    // D93: ms, q and z per arm, as the original's (this arm's ms
                    // block-local in $v0, q $v1, z $a1; the quad arm's ms $t0, q
                    // $a0, z $a0). The depth read into a block-local zt and z set
                    // from it: local alloc gives zt the dead flag's $a1 (its life
                    // stretched over e2's $a0), and z takes it as its preference
                    int ms, z, zt;
                    u_long *q;

                    if (flag & 0x7E038000) {
                        continue;
                    }
                    GTE_NCLIP();
                    // D91: q copied before the mfc2, as the original's (in the
                    // lw's delay, not the branch's)
                    p[1] = colw | 0x24000000;
                    q = p;
                    GTE_MFC2(ms, 24);
                    if (ms <= 0) {
                        continue;
                    }
                    GTE_SWC2(12, 8, q);
                    GTE_SWC2(13, 16, q);
                    GTE_SWC2(14, 24, q);
                    p[0] = 0x07000000;
                    GTE_AVSZ3();
                    // D91: the three words loaded before the stores, and the depth's
                    // bias after its mfc2, as the model's faces below
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;
                        u16 e2 = f->m_uv23;

                        e0 += col;
                        p[3] = e0;
                        p[5] = e1;
                        ((u16 *)p)[14] = e2;
                    }
                    GTE_MFC2(zt, 7);
                    b = (ff << 19) & 0xC0000000;
                    b >>= 27;
                    z = zt + b;
                    // D71d: the second flag read in a variable of its own (the
                    // original's $v1, flag stays $a1), here and in the quad arm
                    GTE_CFC2(fz, 31);
                    if (!(fz & 0x12)) {
                        z -= sub.m_10;
                        if (!(z & 0x200)) {
                            // D71c: the clamp on a copy of z (the original's copy in the
                            // branch's delay slot), here and in the three other clamps
                            int zc = z;

                            if (zc >= len - 5) {
                                zc = len - 6;
                            }
                            ADD_PRIM62(ot + zc, p);
                            p += 8;
                        }
                    }
                } else {
                    int f2;
                    int b, fz;
                    int ms, z, zt;
                    u_long *q;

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
                    // D93: the two words loaded before their stores and the last
                    // swc2 after them, as the original's: q then lives over the
                    // second word's $v1 and takes $a0, and flag the original's $a1
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;

                        e0 += col;
                        p[3] = e0;
                        p[5] = e1;
                    }
                    GTE_SWC2(14, 24, q);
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
                    GTE_MFC2(zt, 7);
                    b = (ff << 19) & 0xC0000000;
                    b >>= 27;
                    z = zt + b;
                    GTE_CFC2(fz, 31);
                    if (!(fz & 0x12)) {
                        z -= sub.m_10;
                        if (!(z & 0x200)) {
                            int zc = z;

                            if (zc >= len - 5) {
                                zc = len - 6;
                            }
                            ADD_PRIM62(ot + zc, p);
                            p += 10;
                        }
                    }
                }
                // D91: a workaround. ff kept live to the face's end: its priority
                // (24 references over 75 insns) went over the packet's 0x24 giv
                // (12500) once its load moved after the rtpt, and the two swapped
                // in $a2/$a3 (164 aligned without). D93: twice, so ff (30 references,
                // 9917) also goes over the quad arm's ms (9643) and takes the original's
                // $a3, ms $t0 (76 aligned with one)
                KEEP_LIVE(ff);
                KEEP_LIVE(ff);
                // D71c: the do raises cnt's weighted references (12 to 16) over the
                // channel pointer's, so cnt takes $t8 and the pointer is spilled (0x50)
                do {
                    cnt++;
                } while (0);
            }
            {
                // D97: the point counts in nf, as the original's $t4 (nf's faces, then
                // the n byte and n >> 8). Its references then rank it over the face
                // loop's address givs, which D71d's four KEEP_LIVE(nf) did before
                nf = c->m_part->m_18;

                if (nf) {
                    int n3 = nf & 0xFF;
                    Pt62 *v;
                    u8 *q;
                    int x0, z0_;

                    nf >>= 8;
                    v = (Pt62 *)pts + c->m_part->m_1E;
                    q = proj + c->m_part->m_1E * 8;
                    x0 = v->m_00;
                    z0_ = v->m_04;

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
                            // D97: a workaround. The four words' priorities raised in
                            // the original's order (z1 $a0, x1 $a1, z0_ $a2) over the
                            // v + 8 giv's, which takes $a3 (each one dropped: 18-21)
                            KEEP_LIVE(x1);
                            KEEP_LIVE(x1);
                            KEEP_LIVE(z0_);
                            do {
                                z1 = v[1].m_04;
                            } while (0);
                            KEEP_LIVE(z1);
                            GTE_SWC2(12, 0, q);
                            GTE_SWC2(17, 4, q);
                            GTE_SWC2(13, 8, q);
                            GTE_SWC2(18, 12, q);
                            GTE_SWC2(14, 16, q);
                            GTE_SWC2(19, 20, q);
                            q += 0x18;
                        } while (n3);
                    }
                    while (nf) {
                        GTE_MTC2(x0, 0);
                        GTE_MTC2(z0_, 1);
                        GTE_RTPS();
                        // D97: v stepped (D71c had dropped it): the original's 791 instructions
                        v++;
                        nf--;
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
        AnimModel *mo = a->m_model;

        // D71c: the channel count reused for the faces, as the original's $s4
        nch = mo->m_faceCount;
        f = mo->m_faces;
        for (; nch != 0; f++, nch--) {
            u32 w0 = f->m_00;
            u32 w1 = f->m_04;
            u32 i0 = w0 & 0xFFFF;
            u32 i1 = w0 >> 16;
            u32 i2 = w1 & 0xFFFF;
            u32 i3 = w1 >> 16;

            GTE_LWC2(12, 0, proj + i0);
            GTE_LWC2(17, 4, proj + i0);
            GTE_LWC2(13, 0, proj + i1);
            GTE_LWC2(18, 4, proj + i1);
            GTE_LWC2(14, 0, proj + i2);
            GTE_LWC2(19, 4, proj + i2);
            // D97: the indices first and ms, z, b, q per arm, as the channel faces
            if (i3 == 0xFFFF) {
                int ms, z, b, zc;
                u_long *q;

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
                // D97: the constants' stores plain (no do): their weighted references
                // rank the hoisted 0xC0000000, colw | 0x2C000000, colw | 0x24000000,
                // 0x09000000 and 0x07000000 in the original's $t5-$t7, $s0, $s1
                p[0] = 0x07000000;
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
                // D71d: the sum in b, as the original's ($v0, z stays $a1)
                b = z + b - sub.m_10;
                // D97: a workaround. z kept live past the sum, so local alloc doesn't
                // tie the sum's temporary to z: z then takes the original's $a1 and
                // the sum $v0 (10 aligned without, here and in the quad arm)
                KEEP_LIVE(z);
                if (!(b & 0x200)) {
                    zc = b;
                    if (zc >= len - 5) {
                        zc = len - 6;
                    }
                    ADD_PRIM62(ot + zc, p);
                    p += 8;
                }
            } else {
                int ms, z, b, zc;
                u_long *q;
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
                p[1] = colw | 0x2C000000;
                if (ms <= 0) {
                    int ms2;

                    GTE_MFC2(ms2, 24);
                    if (ms2 >= 0) {
                        continue;
                    }
                }
                GTE_LWC2(16, 4, vd);
                p[0] = 0x09000000;
                {
                    int e0 = f->m_uv0Clut;
                    int e1 = f->m_uv1Page;

                    e0 += col;
                    p[3] = e0;
                    p[5] = e1;
                }
                GTE_SWC2(14, 24, q);
                GTE_AVSZ4();
                // D97: the uv words read into zc and shifted in place: as the global
                // zc it takes the original's $v1 (a block-local took $v0)
                zc = f->m_uv23;
                ((u16 *)p)[18] = zc;
                zc = (u32)zc >> 16;
                ((u16 *)p)[14] = zc;
                b = f->m_flags;
                GTE_MFC2(z, 7);
                b = (b << 19) & 0xC0000000;
                b >>= 27;
                b = z + b - sub.m_10;
                KEEP_LIVE(z);
                if (!(b & 0x200)) {
                    zc = b;
                    if (zc >= len - 5) {
                        zc = len - 6;
                    }
                    ADD_PRIM62(ot + zc, p);
                    p += 10;
                }
            }
            do { // D71c: see the channel loop's cnt++
                cnt++;
            } while (0);
        }
    }
    gPacketNext = (u8 *)p;
    a->m_drawn = cnt;
    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
}

/* How each kind of model is drawn, this file's .data (0x800C8D34) */
AnimDraw gAnimDrawByKind[2] = {&Anim::DrawKind0, &Anim::DrawKind1};

/* The game's code built with GCC 2.91.66: an animation's bounds
 * (docs/matching/issue-64-langimg-chunk63.md). */

extern "C" {
// The environment map's texture (chunk_54c's Tex54b) and the light's colours
struct Tex63 {
    u8 m_00[2];
    u16 m_02;
    u8 m_04[2];
    u16 m_06;
};
extern Tex63 *D_800CBCA4;
extern int D_800CBCB8;
extern int D_800CBCBC;
extern int D_800CBCC0;
extern u16 D_800CBCCC;
extern u16 D_800CBCD0;
}

static inline void VecCopyL63(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SetVec63(Vector3 *v, int x) {
    v->vx = v->vy = v->vz = x;
}

static inline void ZeroVec63(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// The identity, rows from the diagonal out
static inline void IdentMat63(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][2] = 0x1000;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

// The GTE's operations as this function issues them
#define ADD_PRIM63(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

// A value split in 15-bit halves, its sign on both
#define SPLIT63(x, hi) \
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

// Five depths in the scratchpad's table, from a matrix's last row
static inline void Tab63(s8 *t, int x) {
    t[0] = x * 2;
    t[1] = x;
    t[2] = 0;
    t[3] = -x;
    t[4] = -x * 2;
}

// The rotation: the light matrix times m, column by column (each variable
// reused as the original's registers are)
static inline void Mul63(int *m) {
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
static inline void Tr63(Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;
    int xh, yh, zh;

    SPLIT63(x, xh);
    SPLIT63(y, yh);
    SPLIT63(z, zh);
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

/* gAnimDrawByKind[1]: a kind 1 model in its flat colour (chunk_38's
 * DrawShadow): the channels' faces and the model's grouped faces
 * projected with the light matrix times each channel's matrix as the
 * rotation, into an ordering table of their own linked into the main one at
 * the model's depth.
 *
 * Group D101 (docs/matching/issue-64-langimg-chunk63.md): the top block has
 * no do { } while (0)s; three of its loads go through plain pointers instead
 * of the struct's fields, so sched1 and sched2 order them as the original. */
void AnimDrawKind1(Anim *a, MATRIX *m) {
    SVECTOR *pts;
    int zsf3, zsf4;
    AnimChannel *chans;
    int ng;
    int last;
    u_long *ot;
    int col;
    AnimModel *model;
    s8 *order;
    AnimFaceGroup *g;
    u8 *spad;
    int i;
    // sh: the clamped quotient; k: the quotient's copy (set in two blocks,
    // so a global pseudo)
    int sh, sc, scale, size, w, d, bias, sz, otz, z0, r, k, near, ln;
    // The model's shift and the channel count in variables of their own, set
    // once: the count's load is then a birth, sunk by sched1 to just above
    // i = cc + last, after ng's (and so after ng's spill store, as the
    // original's lb)
    int ks;
    int cc;
    CameraLens *l;
    AnimOt sub;
    AnimOt *s;
    u_long *e;
    u_long *p;
    int cnt;
    // The division's constant, then the packet table: set twice, so sched1
    // keeps gPacketNext's load above the table's stores (a value set once is
    // sunk to its first use), and dead across the call. Pinned: unpinned
    // (with the count in cc) it takes $a1 and the build is 644
    register int c asm("$4");
    int nf;
    // The negated bias set once, the bias computed from it after s's address
    // (AnimDrawKind1Lit's form): s's addiu then comes before the bias's
    int nb;
    AnimFace *f;

    GTE_CFC2(zsf3, 29);
    GTE_CFC2(zsf4, 30);
    GTE_CTC2(0, 27);
    GTE_CTC2(0, 28);
    if (!m) {
        m = &gCamera->m_40;
    }
    GTE_SET_LIGHT_M(m);
    GTE_CTC2(m->t[0], 13);
    GTE_CTC2(m->t[1], 14);
    GTE_CTC2(m->t[2], 15);
    model = a->m_model;
    // A workaround: chans, pts and the shift loaded through plain pointers,
    // not as fields. A field's load (MEM_IN_STRUCT_P) at a varying address
    // can't alias the scalar stores at the scratchpad's fixed 0x3F0 and
    // 0x3F4, so sched1 sank chans and pts (births: set once, no use in the
    // block) to the block's end, and the spill registers rotated the wrong
    // way (ng $t8, last $t9, chans $t5, pts $t8). As plain loads they may
    // alias the stores (sched1 keeps them above) and the stack's spill
    // stores (sched2 keeps them after the spills before them): chans $t8,
    // ng $t9, pts $t5, last $t8, and the loads in the original's order
    chans = *(AnimChannel **)((u8 *)a + 8);
    order = model->m_order;
    g = model->m_groups;
    ng = model->m_groupCount;
    cc = a->m_count;
    ks = *(short *)((u8 *)model + 0x1C);
    pts = *(SVECTOR **)((u8 *)model + 0x14);
    spad = (u8 *)0x1F800000;
    last = ng - 1;
    i = cc + last;
    *(int *)(spad + 0x3F0) = a->m_color | 0x24000000;
    // The scale computed here and copied into its own variable where it's
    // first used (the original's addu $t2/$t1 there): CSE keeps the copy as
    // scale lives past the depth clamp's branches.
    sc = 0x1000 << ks;
    *(int *)(spad + 0x3F4) = a->m_color | 0x2C000000;
    nb = -a->m_depthBias;
    // size is the face loop's packet size too (one variable, the original's
    // $t0 in both): the loop's references give it the priority to take $t0
    // before m does
    size = MULSHIFT(model->m_size, 0x1199, 12);
    l = gCamera->m_lens;
    scale = sc;
    w = (scale >> 8) * l->m_14;
    // The lens product in a variable of its own, the second quotient back
    // in it (local alloc ties them: the original's $v1), the first in d
    ln = l->m_1C << 16;
    // A workaround (AnimDrawKind1Lit's, group D62): s set before the
    // quotients and kept live past the ctc2s by an empty asm (no
    // instruction). Its addiu is then before the bias's, as the original's
    // (without the asm, 21 aligned)
    s = &sub;
    d = ln / (w * 3);
    bias = nb - 12;
    ln = ln / (w * 4);
    GTE_CTC2(d, 29);
    GTE_CTC2(ln, 30);
    KEEP_LIVE_G(s);
    GTE_SET_RT_V(m);
    GTE_MTC2(0, 0);
    GTE_MTC2(0, 1);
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
    sh = 0x7FFF000 / (sz + r);
    if (k < sh) {
        sh = k;
    }
    k = sh;
    {
        int a3 = k / 3;
        int a4 = k / 4;

        GTE_CTC2(a3, 29);
        GTE_CTC2(a4, 30);
    }
    near = ((sz - r) * k) >> 12;
    s->m_08 = 0x100;
    s->m_0C = 0x80;
    c = (int)gPacketNext;
    s->m_00 = (u_long *)c;
    gPacketNext = (u8 *)((u_long *)c + 0x200);
    ClearOTagR((u_long *)c, 0x200);
    e = gOt + z0;
    *s->m_00 = *e;
    *e = (u_long)(s->m_00 + 0x1FF) & 0xFFFFFF;
    cnt = 0;
    p = (u_long *)gPacketNext;
    s->m_10 = near - 0x80;
    s->m_04 = s->m_00;
    ot = sub.m_04;
    col = a->m_clutAdd << 24;
    if (i != 0) {
        int lst = last;

        do {
            nf = 0;
            if (i >= ng) {
                AnimChannel *c = &chans[*order++];
                int fl = c->m_flags;
                int *cm;
                int n;

                if (fl & 0x30) {
                    goto faces;
                }
                if ((fl & a->m_mask) != a->m_mask) {
                    goto faces;
                }
                cm = (int *)c->m_mat;
                Mul63(cm);
                Tr63((Vector3 *)&cm[5]);
                GTE_CFC2(fl, 3);
                fl = (fl << 16) >> 23;
                Tab63((s8 *)0x1F8003D0, fl);
                GTE_CFC2(fl, 4);
                fl >>= 7;
                Tab63((s8 *)0x1F8003D5, fl);
                {
                    AnimPart *pt = c->m_part;

                    n = pt->m_1A;
                    if (n) {
                        SVECTOR *v = pts + pt->m_1C;
                        int *q = (int *)(0x1F800000 + pt->m_1E);
                        // x1 declared before z0_: their priorities tie,
                        // and the lower pseudo gets the earlier register
                        int x0, x1, z0_, z1;

                        GTE_LWC2(0, 0, v);
                        GTE_LWC2(1, 4, v);
                        GTE_LWC2(2, 8, v);
                        GTE_LWC2(3, 12, v);
                        goto start;
                        do {
                            GTE_MTC2(x0, 0);
                            GTE_MTC2(z0_, 1);
                            GTE_MTC2(x1, 2);
                            GTE_MTC2(z1, 3);
                        start:
                            GTE_LWC2(4, 16, v);
                            GTE_LWC2(5, 20, v);
                            v += 3;
                            n--;
                            GTE_RTPT_N();
                            x0 = *(int *)&v[0];
                            z0_ = v[0].vz;
                            x1 = *(int *)&v[1];
                            z1 = v[1].vz;
                            {
                                int fl_;

                                GTE_CFC2(fl_, 31);
                            }
                            GTE_SWC2(12, 0, q);
                            GTE_SWC2(17, 4, q);
                            GTE_SWC2(13, 8, q);
                            GTE_SWC2(18, 12, q);
                            GTE_SWC2(14, 16, q);
                            GTE_SWC2(19, 20, q);
                            q += 6;
                        } while (n);
                    }
                    nf = pt->m_faceCount;
                    f = pt->m_faces;
                }
            } else {
                if (i == lst) {
                    g = model->m_groups;
                    f = a->m_model->m_faces;
                }
                nf = g->m_count;
                if ((g->m_mask & (short)a->m_mask) != (short)a->m_mask) {
                    f += nf;
                    nf = 0;
                } else {
                    u16 *cm = (u16 *)chans[g->m_chan].m_mat;
                    int x;

                    x = (short)cm[6] >> 7;
                    Tab63((s8 *)0x1F8003D0, x);
                    x = (short)cm[8] >> 7;
                    Tab63((s8 *)0x1F8003D5, x);
                }
                g++;
            }
        faces: // the skipped channels go through the face loop's test with nf 0
        {
            u8 *sp = (u8 *)0x1F800000;

            for (; nf != 0; f++, nf--) {
                u8 *va;
                u8 *vb;
                u8 *vc;
                int i1;
                u_long *q;
                int ms;

                {
                    u32 e0 = f->m_00;
                    int e1 = f->m_04;

                    int a0 = e0 & 0xFFFF;
                    int a1 = e0 >> 16;
                    int a2 = e1 & 0xFFFF;

                    i1 = e1 >> 16;
                    va = sp + a0;
                    GTE_LWC2(12, 0, va);
                    vb = sp + a1;
                    GTE_LWC2(13, 0, vb);
                    vc = sp + a2;
                    GTE_LWC2(14, 0, vc);
                }
                if (i1 < 0) {
                    GTE_NCLIP();
                    q = p;
                    p[1] = *(int *)(spad + 0x3F0);
                    GTE_MFC2(ms, 24);
                    if (ms <= 0) {
                        continue;
                    }
                    GTE_LWC2(17, 4, va);
                    GTE_LWC2(18, 4, vb);
                    GTE_LWC2(19, 4, vc);
                    GTE_AVSZ3_W();
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;
                        u16 e2 = f->m_uv23;

                        p[0] = 0x07000000;
                        e0 += col;
                        GTE_SWC2(12, 8, q);
                        GTE_SWC2(13, 16, q);
                        GTE_SWC2(14, 24, q);
                        size = 0x20;
                        p[3] = e0;
                        p[5] = e1;
                        ((u16 *)p)[14] = e2;
                    }
                } else {
                    u8 *vd;

                    GTE_NCLIP();
                    q = p;
                    GTE_SWC2(12, 8, q);
                    GTE_SWC2(13, 16, q);
                    GTE_SWC2(14, 32, q);
                    GTE_MFC2(ms, 24);
                    vd = sp + i1;
                    GTE_LWC2(13, 0, vd);
                    GTE_NCLIP_W();
                    p[1] = *(int *)(spad + 0x3F4);
                    if (ms <= 0) {
                        int ms2;

                        GTE_MFC2(ms2, 24);
                        if (ms2 >= 0) {
                            continue;
                        }
                    }
                    GTE_LWC2(17, 4, va);
                    GTE_LWC2(18, 4, vb);
                    GTE_LWC2(19, 4, vc);
                    GTE_LWC2(16, 4, vd);
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;

                        p[0] = 0x09000000;
                        e0 += col;
                        p[3] = e0;
                        p[5] = e1;
                    }
                    GTE_SWC2(13, 24, q);
                    GTE_AVSZ4();
                    {
                        u32 uv = f->m_uv23;

                        size = 0x28;
                        ((u16 *)p)[18] = uv;
                        ((u16 *)p)[14] = uv >> 16;
                    }
                }
                {
                    int fl = f->m_flags;
                    int z, y;
                    // From sp, here: loop.c hoists them after 0x09000000
                    // and keeps them the adds' first operands
                    s8 *tab = (s8 *)(sp + 0x3D0);
                    s8 *tab5 = (s8 *)(sp + 0x3D5);

                    // The tables' sums into z (the original's $a3), then y
                    // twice: the subtraction's own register, then the mask
                    GTE_MFC2(z, 7);
                    z += tab[(fl >> 14) & 7];
                    z += tab5[(fl >> 22) & 7];
                    y = z + ((int)((fl << 19) & 0xC0000000) >> 27);
                    y = (y - sub.m_10) & 0x1FF;
                    ADD_PRIM63(ot + y, p);
                }
                p = (u_long *)((u8 *)p + size);
                cnt++;
            }
        }
        } while (--i >= 0);
    }
    a->m_drawn = cnt;
    gPacketNext = (u8 *)p;
    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
}

#define GTE_LCIR_W() __asm__ volatile("nop\n\tnop\n\t.word 0x4A4DE012") // mvmva 1, 2, 3, 3, 0
#define GTE_LCIR_N() __asm__ volatile(".word 0x4A4DE012")
#define GTE_RTPS_N() __asm__ volatile(".word 0x4A180001")
#define GTE_CC_N() __asm__ volatile(".word 0x4B38041C")

/* The animation drawn: AnimDrawKind1's loops with each channel's normals lit
 * (the light's colours times the channel's matrix as the colour matrix, cc)
 * into a colour per point, and each face drawn twice when its flags ask for
 * it: once with the environment map's UVs and the lit colours, then with its
 * own texture over it.
 *
 * Matched in group D64 (docs/matching/issue-64-langimg-chunk63.md has each
 * step since group D21): the last of it was the depth sum's mfc2 without the
 * do { } while (0) it had been in. */
/* The scratchpad's words in the loops, read and written through a pointer
 * argument. As *(int *)0x1F8003DC the address is forced into a register when
 * the RTL is made, and -fmove-all-movables hoists it; through a variable
 * (spad + 0x3DC) the variable takes a saved register. Inlined, the argument
 * is replaced by the constant itself and the address stays a constant (lui
 * and lw, or sw through $at), as the original's. */
static inline int Lw63(int *p) {
    return *p;
}
static inline int Lh63(short *p) {
    return *p;
}
static inline u16 Lhu63(u16 *p) {
    return *p;
}
static inline void Sh63(short *p, int v) {
    *p = v;
}

void AnimDrawKind1Lit(Anim *a, MATRIX *m0) {
    register MATRIX *m asm("$20") = m0; // the original's $s4 (pin)
    SVECTOR *pts;
    int zsf3, zsf4;
    AnimChannel *chans;
    u32 *nrms;
    s8 *order;
    int ng;
    u_long *ot;
    int cnt;
    int col;
    u8 *spad;
    AnimFaceGroup *g;
    int i;
    int sh, sc, scale, size, w, d, bias, sz, otz, z0, r, k, k2, near, ln;
    CameraLens *l;
    AnimOt sub;
    AnimOt *s;
    u_long *e;
    u_long *p;
    int nf;
    AnimFace *f;
    int c; // the division's constant, then the packet table (as AnimDrawKind1)

    spad = (u8 *)0x1F800000;
    GTE_CFC2(zsf3, 29);
    GTE_CFC2(zsf4, 30);
    GTE_CTC2(0, 27);
    GTE_CTC2(0, 28);
    if (!m) {
        // A workaround (group D47): the camera read into a pseudo pinned to the original's $v0
        // (with m pinned, GCC loads it into $s4 itself)
        register Camera *cam asm("$2") = gCamera;
        m = &cam->m_40;
    }
    GTE_SET_LIGHT_M(m);
    GTE_CTC2(m->t[0], 13);
    GTE_CTC2(m->t[1], 14);
    GTE_CTC2(m->t[2], 15);
    *(int *)0x1F8003F0 = a->m_color | 0x24000000;
    *(int *)0x1F8003F4 = a->m_color | 0x2C000000;
    *(int *)0x1F8003F8 = ((a->m_color & 0xFEFEFE) >> 1) | 0x26000000;
    *(int *)0x1F8003FC = ((a->m_color & 0xFEFEFE) >> 1) | 0x2E000000;
    *(short *)0x1F8003EE = D_800CBCA4->m_06 + 0x20;
    // Read here, after the 0x3EE store (the pointer may alias it) and before the others, as the
    // original's (group D45)
    u16 e2 = D_800CBCA4->m_02;
    *(short *)0x1F8003E8 = D_800CBCCC;
    // Before the 0x3DC and 0x3E0 stores: the four then come out in the original's order
    *(short *)0x1F8003EA = D_800CBCD0;
    *(int *)0x1F8003DC = D_800CBCB8;
    *(int *)0x1F8003E0 = D_800CBCBC;
    *(int *)0x1F8003E4 = D_800CBCC0;
    *(short *)0x1F8003EC = e2;
    GTE_MTC2(-1, 6);
    order = a->m_model->m_order;
    ng = a->m_model->m_groupCount;
    g = a->m_model->m_groups;
    {
        int t = ng - 1;

        i = a->m_count + t;
    }
    sh = a->m_model->m_shift;
    chans = a->m_chans;
    // The scale computed here and copied into its own variable where it's
    // first used (the original's addu $t2/$t1 there): CSE keeps the copy as
    // scale lives past the depth clamp's branches.
    sc = 0x1000 << sh;
    // The negated bias in a variable of its own, set once and after sc's statement: sched1 then
    // keeps it below the other loads, the m_02 read's $a3 is free of it in local alloc, and both
    // take $a3 as the original's (group D47)
    int nb = -a->m_depthBias;
    nrms = a->m_model->m_normals;
    pts = a->m_model->m_points;
    // size is the face loop's packet size too, as AnimDrawKind1's
    size = MULSHIFT(a->m_model->m_size, 0x1199, 12);
    l = gCamera->m_lens;
    scale = sc;
    w = (scale >> 8) * l->m_14;
    // The lens product and its quotients as AnimDrawKind1's
    ln = l->m_1C << 16;
    // A workaround (group D62): s set before the quotients and kept live past the ctc2s by an
    // empty asm (no instruction; KEEP_LIVE is the same here). Set after the ctc2s its addiu came
    // after them; with the asm's use it is in the original's place, before the bias's addiu
    // (set here without the asm, 19 aligned for 7)
    s = &sub;
    d = ln / (w * 3);
    bias = nb - 12;
    ln = ln / (w * 4);
    GTE_CTC2(d, 29);
    GTE_CTC2(ln, 30);
    KEEP_LIVE_G(s);
    GTE_SET_RT_V(m);
    GTE_MTC2(0, 0);
    GTE_MTC2(0, 1);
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
    c = (int)gPacketNext;
    s->m_00 = (u_long *)c;
    gPacketNext = (u8 *)((u_long *)c + 0x200);
    ClearOTagR((u_long *)c, 0x200);
    e = gOt + z0;
    *s->m_00 = *e;
    *e = (u_long)(s->m_00 + 0x1FF) & 0xFFFFFF;
    cnt = 0;
    p = (u_long *)gPacketNext;
    s->m_10 = near - 0x80;
    s->m_04 = s->m_00;
    ot = sub.m_04;
    col = a->m_clutAdd << 24;
    if (i != 0) {
        int lst = ng - 1;

        do {
            nf = 0;
            if (i >= ng) {
                AnimChannel *c = &chans[*order++];
                int fl = c->m_flags;
                int *cm;
                int n;

                if (fl & 0x30) {
                    goto faces;
                }
                if ((fl & a->m_mask) != a->m_mask) {
                    goto faces;
                }
                cm = (int *)c->m_mat;
                GTE_CTC2(m->t[0], 13);
                GTE_CTC2(m->t[1], 14);
                GTE_CTC2(m->t[2], 15);
                Mul63(cm);
                Tr63((Vector3 *)&cm[5]);
                GTE_CTC2(Lw63((int *)0x1F8003DC), 16);
                GTE_CTC2(Lw63((int *)0x1F8003E0), 17);
                GTE_CTC2(Lw63((int *)0x1F8003E4), 18);
                GTE_CTC2(0, 19);
                GTE_CTC2(0, 20);
                {
                    int x, y, z;
                    int u, v;

                    GTE_MTC2(((u16 *)cm)[0], 9);
                    GTE_MTC2(((u16 *)cm)[3], 10);
                    GTE_MTC2(((u16 *)cm)[6], 11);
                    GTE_LCIR_W();
                    x = (short)((u16 *)cm)[1];
                    y = (short)((u16 *)cm)[4];
                    z = (short)((u16 *)cm)[7];
                    GTE_MFC2(u, 9);
                    GTE_MFC2(v, 10);
                    GTE_MTC2(x, 9);
                    GTE_MTC2(y, 10);
                    GTE_MTC2(z, 11);
                    Sh63((short *)0x1F8003D0, u);
                    Sh63((short *)0x1F8003D6, v);
                    GTE_LCIR_N();
                    x = (short)((u16 *)cm)[2];
                    y = (short)((u16 *)cm)[5];
                    z = (short)((u16 *)cm)[8];
                    GTE_MFC2(u, 9);
                    GTE_MFC2(v, 10);
                    GTE_MTC2(x, 9);
                    GTE_MTC2(y, 10);
                    GTE_MTC2(z, 11);
                    Sh63((short *)0x1F8003D2, u);
                    Sh63((short *)0x1F8003D8, v);
                    GTE_LCIR_N();
                    GTE_MFC2(u, 9);
                    GTE_MFC2(v, 10);
                    Sh63((short *)0x1F8003D4, u);
                    Sh63((short *)0x1F8003DA, v);
                }
                GTE_CTC2(Lw63((int *)0x1F8003D0), 16);
                GTE_CTC2(Lw63((int *)0x1F8003D4), 17);
                GTE_CTC2(Lw63((int *)0x1F8003D8), 18);
                GTE_CTC2(Lhu63((u16 *)0x1F8003E8), 13);
                GTE_CTC2(Lhu63((u16 *)0x1F8003EA), 14);
                GTE_CTC2(0, 15);
                GTE_CFC2(fl, 3);
                fl = (fl << 16) >> 23;
                Tab63((s8 *)0x1F8003D0, fl);
                GTE_CFC2(fl, 4);
                fl >>= 7;
                Tab63((s8 *)0x1F8003D5, fl);
                n = c->m_part->m_pointCount;
                if (n) {
                    u32 *nv = nrms + c->m_part->m_1C;
                    SVECTOR *v = pts + c->m_part->m_1C;
                    // The offset first and the - 8 a statement of its own after the loads: the
                    // original's addu $a1, $a0, $t8 and addiu $a1 after the lwc2s (group D60)
                    u8 *q = (u8 *)(c->m_part->m_1E + (int)spad);
                    u32 mask;

                    GTE_LWC2(0, 0, v);
                    GTE_LWC2(1, 4, v);
                    q -= 8;
                    mask = 0xFF000000;
                    do {
                        u32 nw;
                        int x, y, z;
                        int rgb;

                        GTE_RTPS_N();
                        n--;
                        nw = *nv++;
                        x = nw << 24;
                        y = (nw << 16) & mask;
                        z = (nw << 8) & mask;
                        x >>= 22;
                        y >>= 22;
                        z >>= 22;
                        GTE_MTC2(x, 9);
                        GTE_MTC2(y, 10);
                        GTE_MTC2(z, 11);
                        v++;
                        q += 8;
                        GTE_CC_N();
                        GTE_LWC2(0, 0, v);
                        GTE_LWC2(1, 4, v);
                        GTE_SWC2(14, 0, q);
                        GTE_MFC2(rgb, 22);
                        GTE_SWC2(19, 4, q);
                        *(short *)(q + 6) = rgb;
                    } while (n);
                }
                nf = c->m_part->m_faceCount;
                f = c->m_part->m_faces;
            } else {
                if (i == lst) {
                    f = a->m_model->m_faces;
                }
                nf = g->m_count;
                if ((g->m_mask & (short)a->m_mask) != (short)a->m_mask) {
                    f += nf;
                    nf = 0;
                } else {
                    u16 *cm = (u16 *)chans[g->m_chan].m_mat;
                    int x;

                    x = (short)cm[6] >> 7;
                    Tab63((s8 *)0x1F8003D0, x);
                    x = (short)cm[8] >> 7;
                    Tab63((s8 *)0x1F8003D5, x);
                }
                g++;
            }
        faces: // the skipped channels go through the face loop's test with nf 0
        {
            u8 *sp = (u8 *)0x1F800000;

            for (; nf != 0; f++, nf--) {
                // The triangle's tag first: loop.c hoists it before the tables, between their
                // halves as the original (group D60)
                u_long t7 = 0x07000000;
                s8 *tab = (s8 *)0x1F8003D0;
                s8 *tab5 = (s8 *)0x1F8003D5;
                u32 i0 = f->m_00;
                int i1 = f->m_04;
                int o0 = i0 & 0xFFFF;
                int o1 = i0 >> 16;
                int o2 = i1 & 0xFFFF;
                int i3 = i1 >> 16;
                u8 *va = sp + o0;
                u8 *vb;
                u8 *vc;
                u_long *q;
                u_long *q2;
                int fl;
                int semi;
                int z;
                int b;

                GTE_LWC2(12, 0, va);
                vb = sp + o1;
                GTE_LWC2(13, 0, vb);
                vc = sp + o2;
                GTE_LWC2(14, 0, vc);
                semi = f->m_flags & 0x400;
                if (i3 < 0) {
                    int ms;

                    GTE_NCLIP();
                    q2 = p;
                    // The triangle's own copy of p, a block-local (group D62): through the
                    // function's q, shared with the quad, it took $a3 (the depth's pin) where the
                    // original's is in $a0
                    u_long *qt = p;
                    if (semi) {
                        q2 = p + 8;
                    }
                    p[1] = Lw63((int *)0x1F8003F8);
                    q2[1] = Lw63((int *)0x1F8003F0);
                    GTE_MFC2(ms, 24);
                    if (ms <= 0) {
                        continue;
                    }
                    GTE_LWC2(17, 4, va);
                    GTE_LWC2(18, 4, vb);
                    GTE_LWC2(19, 4, vc);
                    GTE_SWC2(12, 8, qt);
                    GTE_SWC2(13, 16, qt);
                    GTE_SWC2(14, 24, qt);
                    GTE_SWC2(12, 8, q2);
                    GTE_SWC2(13, 16, q2);
                    GTE_SWC2(14, 24, q2);
                    GTE_AVSZ3();
                    p[0] = t7;
                    q2[0] = t7;
                    {
                        int c0 = *(short *)(va + 6);
                        int c1 = *(short *)(vb + 6);
                        int c2 = *(short *)(vc + 6);

                        ((short *)p)[6] = c0;
                        ((short *)p)[10] = c1;
                        ((short *)p)[14] = c2;
                    }
                    {
                        int u0 = Lh63((short *)0x1F8003EC);
                        int u1 = Lh63((short *)0x1F8003EE);

                        ((short *)p)[7] = u0;
                        ((short *)p)[11] = u1;
                    }
                    size = 0x20;
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;
                        u16 e2 = f->m_uv23;

                        e0 += col;
                        q2[3] = e0;
                        q2[5] = e1;
                        ((u16 *)q2)[14] = e2;
                    }
                } else {
                    u8 *vd;
                    int ms;

                    GTE_NCLIP();
                    q2 = p;
                    q = p;
                    if (semi) {
                        q2 = p + 10;
                    }
                    GTE_SWC2(12, 8, q);
                    GTE_SWC2(13, 16, q);
                    GTE_SWC2(14, 32, q);
                    GTE_SWC2(12, 8, q2);
                    GTE_SWC2(13, 16, q2);
                    GTE_SWC2(14, 32, q2);
                    GTE_MFC2(ms, 24);
                    vd = sp + i3;
                    GTE_LWC2(13, 0, vd);
                    GTE_NCLIP_W();
                    p[1] = Lw63((int *)0x1F8003FC);
                    q2[1] = Lw63((int *)0x1F8003F4);
                    if (ms <= 0) {
                        int ms2;

                        GTE_MFC2(ms2, 24);
                        if (ms2 >= 0) {
                            continue;
                        }
                    }
                    GTE_LWC2(17, 4, va);
                    GTE_LWC2(18, 4, vb);
                    GTE_LWC2(19, 4, vc);
                    GTE_LWC2(16, 4, vd);
                    // Both tags after the fourth point's load: one lui for the two (group D47)
                    p[0] = 0x09000000;
                    q2[0] = 0x09000000;
                    GTE_AVSZ4();
                    {
                        int c0 = *(short *)(va + 6);
                        int c1 = *(short *)(vb + 6);
                        int c2 = *(short *)(vc + 6);
                        int c3 = *(short *)(vd + 6);

                        ((short *)p)[6] = c0;
                        ((short *)p)[10] = c1;
                        ((short *)p)[18] = c2;
                        ((short *)p)[14] = c3;
                    }
                    GTE_SWC2(13, 24, q);
                    GTE_SWC2(13, 24, q2);
                    {
                        int u0 = Lh63((short *)0x1F8003EC);
                        int u1 = Lh63((short *)0x1F8003EE);

                        ((short *)p)[7] = u0;
                        ((short *)p)[11] = u1;
                    }
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;

                        e0 += col;
                        q2[3] = e0;
                        q2[5] = e1;
                    }
                    {
                        u32 uv = f->m_uv23;

                        size = 0x28;
                        ((u16 *)q2)[18] = uv;
                        ((u16 *)q2)[14] = uv >> 16;
                    }
                }
                fl = f->m_flags;
                // No do around the mfc2: its loop note made the next insn (tab's index) a barrier
                // that stayed first after reload, where the original computes tab5's first
                GTE_MFC2(z, 7);
                z += tab[(fl >> 14) & 7];
                z += tab5[(fl >> 22) & 7];
                b = ((int)((fl << 19) & 0xC0000000)) >> 27;
                {
                    // The sum's last steps in a variable set twice (group D62, AnimDrawKind1's
                    // form): the original's $v1/$v0 for them, where in one expression they
                    // stayed in z's $a3
                    int y = z + b;
                    y = (y - sub.m_10) & 0x1FF;
                    u_long *o = ot + y;

                    ADD_PRIM63(o, p);
                    p = (u_long *)((u8 *)p + size);
                    if (semi) {
                        ADD_PRIM63(o, p);
                        p = (u_long *)((u8 *)p + size);
                    }
                }
                cnt++;
            }
        }
        } while (--i >= 0);
    }
    gPacketNext = (u8 *)p;
    a->m_drawn = cnt;
    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
}

AnimSavedMatrices *AnimUseScratchMatrices(Anim *a) {
    AnimSavedMatrices *s = new AnimSavedMatrices;
    AnimScratchMatrix *b = new AnimScratchMatrix[a->m_count];
    void **p = new void *[a->m_count];
    int i;

    s->m_saved = p;
    s->m_scratch = b;
    for (i = 0; i < a->m_count; i++) {
        *p++ = a->m_chans[i].m_mat;
        a->m_chans[i].m_mat = (MATRIX *)b++;
    }
    AnimLinkParents(a);
    return s;
}

void AnimRestoreMatrices(Anim *a, AnimSavedMatrices *s) {
    void **p = s->m_saved;
    int i;

    for (i = 0; i < a->m_count; i++) {
        a->m_chans[i].m_mat = (MATRIX *)*p++;
    }
    AnimLinkParents(a);
    if (s->m_saved) {
        delete[] s->m_saved;
        s->m_saved = 0;
    }
    if (s->m_scratch) {
        delete[] s->m_scratch;
        s->m_scratch = 0;
    }
    if (s) {
        delete s;
    }
}

void AnimPartBounds(Anim *a, AnimChannel *n, AnimBox *b) {
    AnimModel *m = a->m_model;
    AnimPart *p = n->m_part;
    int sh = m->m_shift;
    int k = p->m_pointCount;
    SVECTOR *e = &m->m_points[p->m_1C];
    sh = 12 - sh;

    if (k) {
        int i;
        Vector3 *hi = &b->m_max;

        SetVec63(&b->m_min, 0x7FFFFFFF);
        SetVec63(hi, 0x80000000);
        for (i = 0; i < k; i++) {
            Vector3 v;
            Vector3 *pv = &v;

            v.vx = e[i].vx << sh;
            v.vy = e[i].vy << sh;
            v.vz = e[i].vz << sh;
            VecMin(&b->m_min, pv);
            VecMax(hi, pv);
        }
    } else {
        ZeroVec63(&b->m_min);
        ZeroVec63(&b->m_max);
    }
}

void AnimTreeBounds(Anim *a, AnimChannel *n, AnimBox *out) {
    AnimBox b;
    AnimBox *pb = &b;
    Vector3 t;
    int sh = 12 - a->m_model->m_shift;

    AnimPartBounds(a, n, pb);
    VecShlTo(&t, &n->m_pos, sh);
    VecAdd(&pb->m_min, &t);
    VecAdd(&pb->m_max, &t);
    VecMin(&out->m_min, &pb->m_min);
    VecMax(&out->m_max, &pb->m_max);
    if (n->m_child) {
        AnimTreeBounds(a, n->m_child, out);
    }
    if (n->m_next) {
        AnimTreeBounds(a, n->m_next, out);
    }
}

void AnimSubtreeBounds(Anim *a, int i, Vector3 *lo, Vector3 *hi, int pose) {
    AnimBox b;
    AnimBox *pb = &b;
    AnimChannel *n = &a->m_chans[i];

    if (pose) {
        AnimSavedMatrices *s = AnimUseScratchMatrices(a);
        MATRIX m;

        IdentMat63(&m);
        AnimPoseMatrices(a, &m);
        AnimTreePositions(a->m_chans);
        AnimRestoreMatrices(a, s);
    }
    SetVec63(&pb->m_min, 0x7FFFFFFF);
    SetVec63(&pb->m_max, 0x80000000);
    AnimTreeBounds(a, n, pb);
    VecCopyL63(lo, &pb->m_min);
    VecCopyL63(hi, &b.m_max);
}

void AnimChannelBounds(Anim *a, int i, Vector3 *lo, Vector3 *hi, int pose) {
    AnimBox b;
    AnimBox *pb = &b;
    int sh = 12 - a->m_model->m_shift;

    AnimPartBounds(a, &a->m_chans[i], pb);
    if (pose) {
        AnimSavedMatrices *s = AnimUseScratchMatrices(a);
        MATRIX m;

        IdentMat63(&m);
        AnimPoseMatrices(a, &m);
        AnimTreePositions(a->m_chans);
        AnimRestoreMatrices(a, s);
    }
    {
        Vector3 t;
        Vector3 *pt = &t;

        VecShlTo(pt, &a->m_chans[i].m_pos, sh);
        VecAdd(&pb->m_min, pt);
        VecAdd(&pb->m_max, pt);
    }
    VecCopyL63(lo, &pb->m_min);
    VecCopyL63(hi, &b.m_max);
}

/* Animation tables and their channels (docs/matching/issue-65-langimg-chunk64.md). */

extern "C" {
void func_8008D0CC(PosePosition *d, PosePosition *s, int n);
void func_8008D0FC(PosePosition *d, int n);
void func_8008D120(PoseAngles *d, PoseAngles *s, int n);
void func_8008D148(PoseAngles *d, int n);
}

/* The channels posed in the model's order under a root matrix: each one's
 * matrix from its part (or its own at 0x10), placed by its parent's. */
// A part's rotation: the four loads first, then the three sums (the scratch
// matrix's address computed at each use, as the inline's)
static inline void Rot64(MATRIX *t, AnimChannel *c) {
    int ax = c->m_angles.vx;
    AnimPart *p = (AnimPart *)c->m_part;
    int ay = c->m_angles.vy;
    int az = c->m_angles.vz;

    ax += p->m_angles[0];
    ay += p->m_angles[1];
    az += p->m_angles[2];
    MatRotation(t, ax, ay, az);
}

void AnimPoseMatrices(Anim *a, MATRIX *root) {
    int n = a->m_count;
    AnimChannel *ch = a->m_chans;
    s8 *order = a->m_model->m_order;

    if (n > 0) {
        MATRIX m;

        MATRIX *mp = &m;
        Vector3 *src = &a->m_pos;

        MatRotationSV_64(mp, &a->m_angles);
        {
            long x = src->vx;
            long y = src->vy;
            long z = src->vz;

            mp->t[0] = x;
            mp->t[1] = y;
            mp->t[2] = z;
        }
        VecRotate(root, (Vector3 *)mp->t, (Vector3 *)mp->t);
        VecAdd((Vector3 *)mp->t, (Vector3 *)root->t);
        MatMulGte(mp, mp);
        do {
            AnimChannel *c = &ch[*order++];
            short f = c->m_flags;
            MATRIX t;

            if (!(f & 0x30)) {
                MATRIX *pm = (MATRIX *)c->m_parentMat;
                MATRIX *out;
                MATRIX *dst;
                AnimPart *p;
                long z, y, x;

                if (!pm) {
                    pm = &m;
                }
                if (f & 0x400) {
                    out = (MATRIX *)c->m_mat;
                } else {
                    Rot64(&t, c);
                    out = &t;
                }
                p = (AnimPart *)c->m_part;
                x = p->m_pos.vx;
                y = p->m_pos.vy;
                z = p->m_pos.vz;
                if (f & 0x40) {
                    x += c->m_offset.vx;
                    y += c->m_offset.vy;
                    z += c->m_offset.vz;
                }
                out->t[0] = x;
                out->t[1] = y;
                out->t[2] = z;
                dst = (MATRIX *)c->m_mat;
                VecRotate(pm, (Vector3 *)out->t, (Vector3 *)dst->t);
                VecAdd((Vector3 *)dst->t, (Vector3 *)pm->t);
                MatMulGte(out, dst);
            }
        } while (--n);
    }
}

static inline void VecCopyL64(Vector3 *d, Vector3 *s) {
    long x = s->vx;
    long y = s->vy;
    long z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Each channel's position: its source turned by its owner's matrix (with the
 * offset at 0x28 when flag 0x40 is set) for flag 0x20, else its own
 * matrix's translation; none for flag 0x10. */
void AnimPositions(Anim *a) {
    int n = a->m_count;
    AnimChannel *c = a->m_chans;

    for (; n; c++, n--) {
        short f = c->m_flags;

        if (f & 0x10) {
            continue;
        }
        if (f & 0x20) {
            Vector3 t;
            Vector3 *v = &c->m_part->m_pos;
            MATRIX *m;

            if (f & 0x40) {
                long x = v->vx;
                long y = v->vy;
                long z = v->vz;

                v = &t;
                x += c->m_offset.vx;
                y += c->m_offset.vy;
                z += c->m_offset.vz;
                t.vx = x;
                t.vy = y;
                t.vz = z;
            }
            m = (MATRIX *)c->m_parent->m_mat;
            VecRotate(m, v, &c->m_pos);
            VecAdd(&c->m_pos, (Vector3 *)m->t);
        } else {
            VecCopyL64(&c->m_pos, (Vector3 *)c->m_mat->t);
        }
    }
}

void AnimLinkParents(Anim *a) {
    int n = a->m_count;
    AnimChannel *p = a->m_chans;

    while (n) {
        AnimChannel *c = p++;

        if (!(c->m_flags & 0x1000)) {
            c->m_parentMat = c->m_parent ? c->m_parent->m_mat : 0;
        }
        n--;
    }
}

/* An 8-byte entry by id, or the default. */
PosePosition *PoseGetPosition(Pose *t, int id) {
    int found = 0;
    int i;

    if (t->m_posCount == -1) {
        return &t->m_positions[id];
    }
    if (t->m_posCount == 0) {
        return &gPoseDefaultPosition;
    }
    for (i = 0; i < t->m_posCount; i++) {
        if (t->m_posIds[i] == id) {
            found = 1;
            break;
        }
    }
    return found ? &t->m_positions[i] : &gPoseDefaultPosition;
}

/* A 4-byte entry by id, or the default. */
PoseAngles *PoseGetAngles(Pose *t, int id) {
    int found = 0;
    int i;

    if (t->m_angleCount == -1) {
        return &t->m_angles[id];
    }
    if (t->m_angleCount == 0) {
        return &gPoseDefaultAngles;
    }
    for (i = 0; i < t->m_angleCount; i++) {
        if (t->m_angleIds[i] == id) {
            found = 1;
            break;
        }
    }
    return found ? &t->m_angles[i] : &gPoseDefaultAngles;
}

/* A table's entries copied into another's (by id or directly), the rest
 * of its entries set to the defaults. */
// The counts read signed (lb), as AnimSetPoseListed reads the animation's
void PoseCopy(void *dp, void *sp) {
    Pose *d = (Pose *)dp;
    Pose *s = (Pose *)sp;
    int i;

    if (s->m_posCount == -1) {
        func_8008D0CC(d->m_positions, s->m_positions, (s8)s->m_count);
    } else {
        for (i = 0; i < (s8)s->m_count; i++) {
            PosePosition *e = PoseGetPosition(s, i);
            PosePosition *o = d->m_positions;
            int x = e->m_x;
            int y = e->m_y;
            int z = e->m_z;

            o[i].m_x = x;
            o[i].m_y = y;
            o[i].m_z = z;
        }
    }
    if (s->m_angleCount == -1) {
        func_8008D120(d->m_angles, s->m_angles, (s8)s->m_count);
    } else {
        for (i = 0; i < (s8)s->m_count; i++) {
            d->m_angles[i] = *PoseGetAngles(s, i);
        }
    }
    if ((s8)d->m_count != (s8)s->m_count) {
        func_8008D0FC(d->m_positions + (s8)s->m_count, (s8)d->m_count - (s8)s->m_count);
        func_8008D148(d->m_angles + (s8)s->m_count, (s8)d->m_count - (s8)s->m_count);
    }
}

// The GTE's interpolation: MAC + IR0 * IR, into IR
#define GTE_GPL() __asm__ volatile("nop\n\tnop\n\t.word 0x4BA8003E")

/* Four poses blended into d by t and w (12 bits): p and q by t, r and s by t,
 * then the two by w (p weighs t * w, q (1 - t) * w, r (1 - t) * (1 - w), s
 * t * (1 - w)); angles through the GTE's interpolation, positions with
 * MULSHIFT. */
void PoseBlend4(Pose *d, int t0, int w0, Pose *p, Pose *q, Pose *r, Pose *s) {
    // Copies of the parameters (group D90): without the parameter's REG_EQUIV t ranks first ($t6)
    // and w above ed ($fp); the declaration order is the original's spill slots' (uw, f, c, da-dd)
    int t = t0;
    int ut = 0x1000 - t;
    int w = w0;
    int uw = 0x1000 - w;
    s8 *f;
    int m, n, i, k, c;
    int da, db, dc, dd;
    PoseAngles *pd, *pa, *pb, *pc, *pe;
    s8 *ia, *ib, *ic, *ie;
    PoseAngles z[2]; // only the first used
    PosePosition e;
    int k2;

    m = q->m_count << 24;
    k = d->m_count << 24;
    if (k < m) {
        m = k;
    }
    n = (s8)r->m_count;
    if (m >> 24 < n) {
        n = m >> 24;
    }
    if (n == 0) {
        return;
    }
    c = n;
    da = p->m_direct;
    db = q->m_direct;
    dc = r->m_direct;
    dd = s->m_direct;
    pd = d->m_angles;
    pa = p->m_angles;
    pb = q->m_angles;
    pc = r->m_angles;
    pe = s->m_angles;
    ia = p->m_angleIds;
    ib = q->m_angleIds;
    ic = r->m_angleIds;
    ie = s->m_angleIds;
    f = d->m_flags;
    z[0].m_x = 0;
    z[0].m_y = 0;
    z[0].m_z = 0;
    i = 0;
    do {
        PoseAngles *sa, *sb, *sc, *se;

        if (da) {
            sa = pa++;
        } else if (ia && *ia == i) {
            sa = pa++;
            ia++;
        } else {
            sa = z;
        }
        if (db) {
            sb = pb++;
        } else if (ib && *ib == i) {
            sb = pb++;
            ib++;
        } else {
            sb = z;
        }
        if (dc) {
            sc = pc++;
        } else if (ic && *ic == i) {
            sc = pc++;
            ic++;
        } else {
            sc = z;
        }
        if (dd) {
            se = pe++;
        } else if (ie && *ie == i) {
            se = pe++;
            ie++;
        } else {
            se = z;
        }
        k2 = *f++;
        if (k2 & 1) {
            // cx, cy and cz hold the first word's fields too (group D96): set again in the next
            // block, they outlive the subtractions, which then take registers of their own, and
            // the first word's fields can be read after the second's
            int x, y, v, cx, cy, cz;
            {
                PoseAngles qa = *(PoseAngles *)sa;
                PoseAngles qb = *(PoseAngles *)sb;
                x = qb.m_x;
                y = qb.m_y;
                v = qb.m_z;
                cx = qa.m_x;
                cy = qa.m_y;
                cz = qa.m_z;
                GTE_MTC2(t, 8);
                GTE_MTC2(x, 25);
                GTE_MTC2(y, 26);
                GTE_MTC2(v, 27);
                GTE_MTC2(cx - x, 9);
                GTE_MTC2(cy - y, 10);
                GTE_MTC2(cz - v, 11);
                GTE_GPL();
            }
            {
                // A pin (group D96): local alloc puts the third word in $a0, the original's is in $v1
                register PoseAngles qc asm("$3") = *(PoseAngles *)sc;
                PoseAngles qe = *(PoseAngles *)se;
                int ex, ey, ez;

                cx = qc.m_x;
                cy = qc.m_y;
                cz = qc.m_z;
                ex = qe.m_x;
                ey = qe.m_y;
                ez = qe.m_z;
                GTE_MFC2(x, 9);
                GTE_MFC2(y, 10);
                GTE_MFC2(v, 11);
                GTE_MTC2(t, 8);
                GTE_MTC2(cx, 25);
                GTE_MTC2(cy, 26);
                GTE_MTC2(cz, 27);
                GTE_MTC2(ex - cx, 9);
                GTE_MTC2(ey - cy, 10);
                GTE_MTC2(ez - cz, 11);
                GTE_GPL();
            }
            GTE_MFC2(cx, 9);
            GTE_MFC2(cy, 10);
            GTE_MFC2(cz, 11);
            GTE_MTC2(w, 8);
            GTE_MTC2(cx, 25);
            GTE_MTC2(cy, 26);
            GTE_MTC2(cz, 27);
            GTE_MTC2(x - cx, 9);
            GTE_MTC2(y - cy, 10);
            GTE_MTC2(v - cz, 11);
            GTE_GPL();
            GTE_MFC2(x, 9);
            GTE_MFC2(y, 10);
            GTE_MFC2(v, 11);
            pd->m_x = x;
            pd->m_y = y;
            pd->m_z = v;
        }
        pd++;
        i++;
        c--;
    } while (c);
    {
        PosePosition *ed = d->m_positions;
        PosePosition *ea = p->m_positions;
        PosePosition *eb = q->m_positions;
        PosePosition *ec = r->m_positions;
        PosePosition *ee = s->m_positions;
        s8 *ja = p->m_posIds;
        s8 *jb = q->m_posIds;
        s8 *jc = r->m_posIds;
        s8 *je = s->m_posIds;

        f = d->m_flags;
        i = 0;
        c = n;
        e.m_x = 0;
        e.m_y = 0;
        e.m_z = 0;
        do {
            PosePosition *sa, *sb, *sc, *se;
            int g;

            // Each source as if / else if / else (group D96): only so does the fourth's je++ go
            // into the bne's delay slot, as in the original (with se = &e ahead of a nested if, the
            // slot stays a nop)
            if (da) {
                sa = ea++;
            } else if (ja && *ja == i) {
                sa = ea++;
                ja++;
            } else {
                sa = &e;
            }
            if (db) {
                sb = eb++;
            } else if (jb && *jb == i) {
                sb = eb++;
                jb++;
            } else {
                sb = &e;
            }
            if (dc) {
                sc = ec++;
            } else if (jc && *jc == i) {
                sc = ec++;
                jc++;
            } else {
                sc = &e;
            }
            if (dd) {
                se = ee++;
            } else if (je && *je == i) {
                se = ee++;
                je++;
            } else {
                se = &e;
            }
            g = *f++;
            if (g & 1) {
                if (g & 4) {
                    ed->m_x =
                        MULSHIFT(MULSHIFT((int)sa->m_x, t, 12) + MULSHIFT((int)sb->m_x, ut, 12), w,
                                 12) +
                        MULSHIFT(MULSHIFT((int)sc->m_x, ut, 12) + MULSHIFT((int)se->m_x, t, 12), uw,
                                 12);
                    ed->m_y =
                        MULSHIFT(MULSHIFT((int)sa->m_y, t, 12) + MULSHIFT((int)sb->m_y, ut, 12), w,
                                 12) +
                        MULSHIFT(MULSHIFT((int)sc->m_y, ut, 12) + MULSHIFT((int)se->m_y, t, 12), uw,
                                 12);
                    ed->m_z =
                        MULSHIFT(MULSHIFT((int)sa->m_z, t, 12) + MULSHIFT((int)sb->m_z, ut, 12), w,
                                 12) +
                        MULSHIFT(MULSHIFT((int)sc->m_z, ut, 12) + MULSHIFT((int)se->m_z, t, 12), uw,
                                 12);
                }
            }
            ed++;
            i++;
        } while (--c);
    }
}

/* Two poses blended into a third by t (12 bits): each channel's angles, the
 * difference taken the short way round, and its position where the flags say
 * so (the table's flag 4), through the GTE's interpolation. It needs the
 * chunk's -fmove-all-movables (262 off without: the bitfield masks are
 * hoisted). The angles' default is declared as two entries: as one (4 bytes,
 * a register's size) its stack slot is given after the positions' default,
 * which the original has after it (docs/matching_techniques.md, "Except a
 * small local whose address is taken"). */
void PoseBlend(Pose *d, unsigned int t, Pose *a, Pose *b) {
    int m, n, i, k, c;
    int da, db;
    PoseAngles *pd, *pa, *pb;
    s8 *ia, *ib, *f;
    PoseAngles z[2]; // only the first used
    PosePosition e;
    int k2;

    m = a->m_count << 24;
    k = d->m_count << 24;
    if (k < m) {
        m = k;
    }
    n = (s8)b->m_count;
    if (m >> 24 < n) {
        n = m >> 24;
    }
    if (n == 0) {
        return;
    }
    z[0].m_x = 0;
    z[0].m_y = 0;
    z[0].m_z = 0;
    i = 0;
    c = n;
    da = a->m_direct;
    db = b->m_direct;
    pd = d->m_angles;
    pa = a->m_angles;
    pb = b->m_angles;
    ia = a->m_angleIds;
    ib = b->m_angleIds;
    f = d->m_flags;
    do {
        PoseAngles *sa, *sb;

        if (da) {
            sa = pa++;
        } else {
            sa = z;
            if (ia && *ia == i) {
                sa = pa++;
                ia++;
            }
        }
        if (db) {
            sb = pb++;
        } else {
            sb = z;
            if (ib && *ib == i) {
                sb = pb++;
                ib++;
            }
        }
        k2 = *f++;
        if (k2 & 1) {
            PoseAngles qb = *(PoseAngles *)sb;
            PoseAngles qa = *(PoseAngles *)sa;
            int x = qb.m_x << 2;
            int y = qb.m_y << 2;
            int w = qb.m_z << 2;
            int ax = qa.m_x << 2;
            int ay = qa.m_y << 2;
            int az = qa.m_z << 2;

            GTE_MTC2(ax, 25);
            GTE_MTC2(ay, 26);
            GTE_MTC2(az, 27);
            GTE_MTC2(t, 8);
            x -= ax;
            y -= ay;
            w -= az;
            while (x > 0x800) {
                x -= 0x1000;
            }
            while (y > 0x800) {
                y -= 0x1000;
            }
            while (w > 0x800) {
                w -= 0x1000;
            }
            while (x < -0x800) {
                x += 0x1000;
            }
            while (y < -0x800) {
                y += 0x1000;
            }
            while (w < -0x800) {
                w += 0x1000;
            }
            GTE_MTC2(x, 9);
            GTE_MTC2(y, 10);
            GTE_MTC2(w, 11);
            GTE_GPL();
            GTE_MFC2(x, 9);
            GTE_MFC2(y, 10);
            GTE_MFC2(w, 11);
            pd->m_x = x >> 2;
            pd->m_y = y >> 2;
            pd->m_z = w >> 2;
        }
        pd++;
        i++;
    } while (--c);
    {
        PosePosition *ed = d->m_positions;
        PosePosition *ea = a->m_positions;
        PosePosition *eb = b->m_positions;
        s8 *ja = a->m_posIds;
        s8 *jb = b->m_posIds;

        f = d->m_flags;
        i = 0;
        c = n;
        e.m_x = 0;
        e.m_y = 0;
        e.m_z = 0;
        do {
            PosePosition *sa, *sb;
            int g;

            if (da) {
                sa = ea++;
            } else {
                sa = &e;
                if (ja && *ja == i) {
                    sa = ea++;
                    ja++;
                }
            }
            if (db) {
                sb = eb++;
            } else {
                sb = &e;
                if (jb && *jb == i) {
                    sb = eb++;
                    jb++;
                }
            }
            g = *f++;
            if (g & 1) {
                if (g & 4) {
                    int w, x, y, dx, dy, dw;

                    x = sa->m_x;
                    y = sa->m_y;
                    w = sa->m_z;
                    dx = sb->m_x;
                    dy = sb->m_y;
                    dw = sb->m_z;
                    dx -= x;
                    dy -= y;
                    dw -= w;

                    GTE_MTC2(x, 25);
                    GTE_MTC2(y, 26);
                    GTE_MTC2(w, 27);
                    GTE_MTC2(t, 8);
                    GTE_MTC2(dx, 9);
                    GTE_MTC2(dy, 10);
                    GTE_MTC2(dw, 11);
                    GTE_GPL();
                    GTE_MFC2(x, 9);
                    GTE_MFC2(y, 10);
                    GTE_MFC2(w, 11);
                    ed->m_x = x;
                    ed->m_y = y;
                    ed->m_z = w;
                } else {
                    ed->m_x = 0;
                    ed->m_y = 0;
                    ed->m_z = 0;
                }
            }
            ed++;
            i++;
        } while (--c);
    }
}

/* The last key at or before a time, from key i on. */
int TrackFindKey(AnimTrack *t, int i, unsigned int time) {
    for (i++; i < t->m_keyCount && t->m_keys[i].m_time < time; i++) {
    }
    return i - 1;
}

/* A track started: from the pose given, or the track's first. The call written
 * in both branches: with the argument chosen first (an if or a ternary) GCC
 * neither copies the track to $v1 nor the pose to $a1 ahead of the stores. */
void TrackStart(AnimTrackPlayer *p, AnimTrack *t, int a, int b) {
    p->m_start = a;
    p->m_track = t;
    p->m_key = 0;
    p->m_on = 1;
    if (b) {
        PoseCopy(&p->m_from, (void *)b);
    } else {
        PoseCopy(&p->m_from, (void *)t->m_keys);
    }
}

/* A track played to a time: the pose between its two keys, blended in
 * from where it started over the first 100; at its end, its last key. */
/* The keys are indexed where they're used (no pointer to the first): a
 * pointer made the first address base + offset, the original's is offset +
 * base as the second's. */
int TrackPlay(AnimTrackPlayer *p, unsigned int now) {
    Pose *pose = &p->m_pose;
    unsigned int t = now - p->m_start;
    int k = TrackFindKey(p->m_track, p->m_key, t);

    if (t < p->m_track->m_length) {
        int j = k + 1;
        PoseKey *keys = p->m_track->m_keys;
        unsigned int f = ((t - keys[k].m_time) << 12) / (keys[j].m_time - keys[k].m_time);

        if (t < 100) {
            PoseBlend(pose, f, (Pose *)&keys[k], (Pose *)&keys[j]);
            PoseBlend(pose, (t << 12) / 100, &p->m_from, pose);
        } else {
            PoseBlend(pose, f, (Pose *)&keys[k], (Pose *)&keys[j]);
        }
    } else {
        PoseCopy(pose, &p->m_track->m_keys[p->m_track->m_keyCount - 1]);
        p->m_on = 0;
    }
    p->m_key = k;
    return p->m_on;
}

static inline void func_800925A8_cpy(Vector3 *d, Vector3 *s) {
    long x = s->vx;
    long y = s->vy;
    long z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

void AnimListUpdate(AnimList *l, int a) {
    AnimObject *o;

    for (o = l->m_first; o; o = o->m_next) {
        if (o->m_active) {
            if (o->m_player.m_on) {
                TrackPlay(&o->m_player, a);
            } else if (o->m_AC) {
                TrackStart(&o->m_player, &o->m_track, a, 0);
            }
            AnimSetPose(o, &o->m_player.m_pose);
            func_800925A8_cpy(&o->m_pos, &o->m_98);
            o->m_angles = o->m_A4;
        }
    }
}

// The identity, rows from the diagonal out
static inline void IdentMat64(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][2] = 0x1000;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

/* Each object on: posed under the eye's matrix, then drawn through its
 * pointer to member. */
// a - b, all six loads first
static inline void VecSub64(Vector3 *d, Vector3 *a, Vector3 *b) {
    long ax = a->vx;
    long ay = a->vy;
    long az = a->vz;
    long bx = b->vx;
    long by = b->vy;
    long bz = b->vz;

    ax -= bx;
    ay -= by;
    az -= bz;
    d->vx = ax;
    d->vy = ay;
    d->vz = az;
}

void AnimListDraw(AnimList *l, Camera *e) {
    AnimObject *o;

    for (o = l->m_first; o; o = o->m_next) {
        if (o->m_active) {
            MATRIX out, m;
            Vector3 d;
            MATRIX *po;
            Vector3 *mt;

            IdentMat64(&m);
            VecMulFix((Vector3 *)e->m_view.t, o->m_model->m_1E);
            po = &out;
            MatMul(&e->m_view, &m, po);
            mt = (Vector3 *)m.t;
            VecSub64(&d, mt, (Vector3 *)e->m_view.t);
            VecRotateGte(&d, (Vector3 *)out.t);
            AnimPoseMatrices((Anim *)o, po);
            (o->*o->m_draw)(0);
        }
    }
}

static inline void func_80092824_vzero(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void func_80092824_szero(SVECTOR *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void func_80092824_pack(PoseAngles *p, SVECTOR *v) {
    p->m_x = v->vx >> 2;
    p->m_y = v->vy >> 2;
    p->m_z = v->vz >> 2;
}

// The defaults and their users (anim.h; uninitialized: this file's .sbss, docs/data_map.md ".bss")
int gPoseDefaultPositionRefs, gPoseDefaultAnglesRefs;
PosePosition gPoseDefaultPosition;
PoseAngles gPoseDefaultAngles;

/* The two defaults set up, the first time. */
void PoseInitDefaults(void) {
    if (++gPoseDefaultPositionRefs == 1) {
        Vector3 v;

        func_80092824_vzero(&v);
        PosFromVec(&gPoseDefaultPosition, &v);
    }
    if (++gPoseDefaultAnglesRefs == 1) {
        SVECTOR v;

        func_80092824_szero(&v);
        func_80092824_pack(&gPoseDefaultAngles, &v);
    }
}

void MatRotationSV_64(MATRIX *a, SVECTOR *v) {
    MatRotation(a, v->vx, v->vy, v->vz);
}

void PosFromVec(PosePosition *d, Vector3 *s) {
    short x = s->vx;
    short y = s->vy;
    short z = s->vz;

    d->m_x = x;
    d->m_y = y;
    d->m_z = z;
}
