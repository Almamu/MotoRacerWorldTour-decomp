#include "common.h"
#include "psyq.h"
#include "mulshift.h"
#include "langimg/anim.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/bike.h"
#include "langimg/racepanel.h"
#include "langimg/camera.h"
#include "langimg/cockpit.h"
#include "langimg/trackvis.h"
#include "langimg/crashbody.h"
#include "langimg/seq.h"
#include "langimg/menu.h"
#include "match.h"

// Codegen: CrashBodyStart matches only with this declared void (its result
// unused; vecmath.h's returns m)
void MatRotationYV(MATRIX *m, MATRIX *s) __asm__("MatRotationY");

/* The track's visibility sections (trackvis.h) and the crash body (crashbody.h)
 * (docs/matching/issue-18-langimg-chunk17.md). */

static inline void VecCopyL17(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// A racer's bike
static inline CobjetMotoHumain *RacerBike(RaceEntry *e) {
    return (CobjetMotoHumain *)e->m_bike;
}

/* A map's cell at a position; its row is unpacked into the scratchpad
 * (its number at 0x1F800000, the cells from 0x1F800004). */
int TrackVisSectionCell(TrackVisSection *m, short *pos) {
    int sh = 4;
    u8 *cells;
    int x;
    int y;

    if (m->m_cellSize == 8) {
        sh = 3;
    }
    cells = (u8 *)0x1F800004;
    x = pos[0] >> sh;
    y = pos[1] >> sh;
    if (cells[-4] != y) {
        TrackVisUnpackRow(&m->m_grid, y, (u8 *)0x1F800004);
        *(u8 *)0x1F800000 = y;
    }
    return cells[x];
}

void TrackVisSetPlayer(TrackVis *m, int i) {
    m->m_player = i;
}

/* The current list moved to the map whose range holds a position. */
void TrackVisFollow(TrackVis *m, int v) {
    m->m_progress[m->m_player] = v;
    if (m->m_00 && m->m_sections[m->m_player]) {
        while (m->m_sections[m->m_player]->m_to < v) {
            TrackVisSection *n = m->m_sections[m->m_player]->m_next;

            if (!n) {
                m->m_sections[m->m_player]->m_to = v;
                break;
            }
            m->m_sections[m->m_player] = n;
        }
        while (v < m->m_sections[m->m_player]->m_from) {
            TrackVisSection *n = m->m_sections[m->m_player]->m_prev;

            if (!n) {
                m->m_sections[m->m_player]->m_from = v;
                return;
            }
            m->m_sections[m->m_player] = n;
        }
    }
}

int TrackVisCell(TrackVis *m, short *pos) {
    TrackVisSection *c = m->m_sections[m->m_player];

    if (c) {
        return TrackVisSectionCell(c, pos);
    }
    return 1;
}

/* A row unpacked: runs of 0 or 0xFF, or all 0. */
void TrackVisUnpackRow(TrackVisGrid *r, int row, u8 *out) {
    int k = r->m_rows[row];

    if (k < 0) {
        unsigned int w = r->m_width >> 4;
        unsigned int n = r->m_width & 0xF;

        while (w) {
            w--;
            ((int *)out)[0] = 0;
            ((int *)out)[1] = 0;
            ((int *)out)[2] = 0;
            ((int *)out)[3] = 0;
            out += 16;
        }
        while (n) {
            *out++ = 0;
            n--;
        }
    } else {
        u8 *p = r->m_runs + k;

        k = *p++;

        do {
            int c = *p++;
            int len = c & 0x7F;
            int v = (c << 24) >> 31;

            do {
                *out++ = v;
            } while (--len);
        } while (--k);
    }
}

/* One frame of the body: moved, its points pushed out of the ground, turned
 * about those that touch, and placed again. */
void CrashBodyStep(CrashBody *o, int a) {
    CrashBodyMove(o);
    CrashBodyCollide(o, a);
    CrashBodyContact(o);
    CrashBodyPlace(o);
}

static inline void VecZero17(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void VecFromS17(Vector3 *d, SVECTOR *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void ZeroT17(MATRIX *m) {
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
}

static inline void GetT17(Vector3 *d, MATRIX *m) {
    int x = m->t[0];
    int y = m->t[1];
    int z = m->t[2];

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// m applied to v, plus its translation
static inline void Apply17(Vector3 *out, MATRIX *m, Vector3 *v) {
    VecRotate(m, v, out);
    VecAdd(out, (Vector3 *)m->t);
}

// The angles of m relative to n
static inline void Rel17(SVECTOR *out, MATRIX *a, MATRIX *b, MATRIX *m, MATRIX *n) {
    MatInverse(b, m);
    MatMul(b, n, a);
    VecRotateGte((Vector3 *)n->t, (Vector3 *)a->t);
    VecAdd((Vector3 *)a->t, (Vector3 *)b->t);
    MatAnglesXYZ(a, out);
}

static inline void Flag17(AnimChannel *c) {
    c->m_flags |= 0x1000;
}

static inline void Identity17(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->t[0] = 0;
    m->m[0][2] = 0;
    m->m[0][1] = 0;
    m->m[1][1] = 0x1000;
    m->t[1] = 0;
    m->m[1][2] = 0;
    m->m[1][0] = 0;
    m->m[2][2] = 0x1000;
    m->t[2] = 0;
    m->m[2][1] = 0;
    m->m[2][0] = 0;
}

// The shape set up on its bike: placed at the bike's matrix, its points with it
void CrashBodyStart(CrashBody *o, int unused, CollPos *ground, int touch, RaceEntry *bike,
                    SVECTOR *rot) {
    int i;

    o->m_nextTracks = 0;
    o->m_ownerGround = ground;
    o->m_owner = bike;
    VecCopyL17(&o->m_startPos, &bike->m_bike->m_pos);
    o->m_startAngles = *(SVECTOR *)&RacerBike(o->m_owner)->m_rx;
    o->m_matrix = *RacerBike(o->m_owner)->m_34;
    o->m_C0 = 0;
    o->m_startY = o->m_matrix.t[1];
    VecCopyL17(&o->m_moveVelocity, &o->m_velocity);
    o->m_velocity.vy = 0;
    o->m_spin = *rot;
    if (o->m_fall == 3) {
        o->m_spin.vx = 0x66;
        o->m_spin.vz = -0x12E;
    } else {
        o->m_spin.vx = -0x66;
        o->m_spin.vz = 0x66;
    }
    o->m_lastTouching = 0;
    {
        Vector3 t;

        VecRotate(&o->m_matrix, &o->m_centre, &t);
        VecAdd(&t, (Vector3 *)o->m_matrix.t);
        VecCopyL17(&o->m_centrePlaced, &t);
        o->m_startTouching = touch;
        for (i = 0; i < o->m_count; i++) {
            CrashPoint *p = &o->m_points[i];

            VecRotate(&o->m_matrix, &p->m_body, &t);
            VecAdd(&t, (Vector3 *)o->m_matrix.t);
            VecCopyL17(&p->m_placed, &t);
            if (touch && (p->m_flags & 1)) {
                p->m_touches = 1;
            } else {
                p->m_touches = 0;
            }
            p->m_ground.m_face = ground->m_face;
            p->m_ground.m_04 = ground->m_lastFace;
            VecCopyL17(&p->m_ground.m_pos, &p->m_placed);
        }
    }
    {
        Anim *s = &o->m_owner->m_anim;

        s->m_chans[2].m_parentMat = &o->m_channelMatrix;
        Flag17(&s->m_chans[2]);
        s->m_34 = 1;
    }
    Identity17(&o->m_channelMatrix);
    {
        int sign;
        int x, y;
        {
            Vector3 r, d, v;
            VecFromS17(&v, (SVECTOR *)&bike->m_player.m_pose.m_positions[2]);
            VecShlTo(&d, &v, 12 - o->m_owner->m_anim.m_model->m_shift);
            sign = 0x1000;
            VecCopyL17(&r, &d);
            VecRotate(&o->m_matrix, &r, &o->m_riderPos);
            VecAdd(&o->m_riderPos, (Vector3 *)o->m_matrix.t);
        }
        y = VecLength(&o->m_moveVelocity);
        if (y & 1) {
            sign = -0x1000;
        }
        y >>= 1;
        x = y * 0x8CC / 4096;
        y = y * 0xCCC / 4096;
        {
            MATRIX m;

            MatRotationYV(&m, &o->m_matrix);
            if (o->m_fall == 2) {
                x >>= 1;
                y >>= 1;
            } else if (o->m_fall == 3) {
                x = 0x5000;
                y = 0x4000;
                o->m_riderPos.vy += 0x400;
            } else if ((u8)(o->m_fall - 4) < 2) {
                MATRIX n, l;
                Vector3 z;
                MATRIX *pl = &l;
                MATRIX *pn = &n;

                x >>= 4;
                z.vx = 0;
                z.vy = 0;
                z.vz = 0;
                MatLookAt(pl, &z, &o->m_moveVelocity);
                MatRotationYV(pn, pl);
                m = n;
                o->m_spin.vx = 0;
                o->m_spin.vz = 0;
            }
            {
                Vector3 w, v;

                ZeroT17(&m);
                v.vx = sign;
                v.vy = x;
                v.vz = y;
                Apply17(&w, &m, &v);
                VecCopyL17(&o->m_moveVelocity, &w);
            }
            if (bike->m_3DE) {
                o->m_fallTrack = gCrashFallTrack[o->m_fall];
                TrackStart(&bike->m_player, (AnimTrack *)bike->m_riderTracks[o->m_fallTrack],
                           gTimerGameTime, (int)o->m_owner->m_curPose);
            }
            {
                MATRIX m;

                MatRotationYV(&m, &o->m_matrix);
                o->m_riderFrame = m;
            }
            {
                SVECTOR r;
                MATRIX a, b;
                SVECTOR q;

                Rel17(&q, &a, &b, &o->m_riderFrame, &o->m_matrix);
                r = q;
                o->m_riderAngles = r;
            }
            {
                Vector3 t;

                GetT17(&t, &o->m_matrix);
                VecCopyL17(&o->m_ground.m_pos, &t);
            }
            o->m_ground.m_face = ground->m_face;
            o->m_ground.m_04 = ground->m_lastFace;
            o->m_riderMatrix = o->m_matrix;
            o->m_touching = 0;
            o->m_touchingMore = 0;
            o->m_hit = 0;
            o->m_touchSpeedY = 0;
            o->m_bounces = 0;
            o->m_landed = 0;
            o->m_groundFrames = 0;
            o->m_speed = VecLength(&o->m_moveVelocity);
            VecZero17(&o->m_lastPos);
            o->m_still = 0;
            o->m_lastGroundFrames = o->m_groundFrames;
            VecCopyL17(&o->m_lastMoveVelocity, &o->m_moveVelocity);
            o->m_lastSpeed = o->m_speed;
        }
    }
}

void CrashBodyMatrix(CrashBody *o, MATRIX *out) {
    *out = o->m_matrix;
}

/* chunk_18's head, to MatRotationSV_18, this file's deferred inline (docs/source_files.md) */

/* The game's code built with GCC 2.91.66 (docs/matching/issue-19-langimg-chunk18.md). */

extern "C" {
void VecFromAngle(void *e, Vector3 *out, int shift); // not in a header yet
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_18(void *a, SVECTOR *v);
}

static inline void VecCopyL18(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline int Abs18(int x) {
    return x < 0 ? -x : x;
}

// The matrix is reached through a pointer (its translation at 0x14), the
// outer loop is a do-while (with the goto form the saved registers rotated)
// and the hit flag is set after its call. Each axis of the push keeps the
// larger in size of the old and the new, written out (as an inline taking
// both the registers of the old and the new were swapped).
void CrashBodyCollide(CrashBody *o, int dt) {
    MATRIX *m = &o->m_matrix;
    Vector3 pos, acc, a, b, c, d;
    int moved, iter;
    CrashPoint *p;
    int i;

    {
        int x = m->t[0];
        int y = m->t[1];
        int z = m->t[2];

        iter = 0;
        pos.vx = x;
        pos.vy = y;
        pos.vz = z;
    }
    do {
        p = o->m_points;
        moved = 0;
        acc.vx = 0;
        acc.vy = 0;
        acc.vz = 0;
        for (i = 0; i < o->m_count; i++, p++) {
            int k, hit;

            k = 0;
            do {
                int r;

                hit = 0;
                {
                    int x = p->m_placed.vx;
                    int y = p->m_placed.vy;
                    int z = p->m_placed.vz;

                    a.vx = x;
                    a.vy = y;
                    a.vz = z;
                    b.vx = x;
                    b.vy = y;
                    b.vz = z;
                }
                r = CollPosMove((CollPos *)&p->m_ground, &a);
                if (r == -1) {
                    int h = CollFaceHeight(p->m_ground.m_face, &a, &p->m_ground.m_normal);

                    VecShr(&p->m_ground.m_normal, 12);
                    if (a.vy < h) {
                        hit = 2;
                        a.vy = h;
                    }
                } else {
                    VecFromAngle((char *)p->m_ground.m_face + (r * 4 + 0x1C), &p->m_ground.m_normal,
                                 14);
                    hit = 1;
                }
                VecSubTo(&c, &b, &a);
                k++;
            } while (0x19000 < VecLength(&c) && k < 50);
            if (hit) {
                int l;

                VecShrTo(&c, &p->m_ground.m_normal, 2);
                VecCopyL18(&p->m_1C, &c);
                VecSubTo(&c, &b, &a);
                l = VecDotFix(&c, &p->m_1C) - 10;
                d = p->m_1C;
                VecMul(&d, l + (l >> 3));
                VecShr(&d, 12);
                VecSub(&c, &d);
                VecAdd(&a, &c);
                p->m_touches = 1;
                VecSub(&a, &b);
                acc.vx = Abs18(a.vx) > Abs18(acc.vx) ? a.vx : acc.vx;
                acc.vy = Abs18(a.vy) > Abs18(acc.vy) ? a.vy : acc.vy;
                acc.vz = Abs18(a.vz) > Abs18(acc.vz) ? a.vz : acc.vz;
                moved++;
            }
        }
        iter++;
        p = o->m_points;
        for (i = 0; i < o->m_count; i++, p++) {
            VecAdd(&p->m_placed, &acc);
        }
        VecAdd(&pos, &acc);
    } while (moved && iter < 3);
    {
        Vector3 *s = &pos;
        int x = s->vx;
        int y = s->vy;
        int z = s->vz;

        m->t[0] = x;
        m->t[1] = y;
        m->t[2] = z;
    }
}

extern "C" {
void CrashBodyContact(CrashBody *o);
}

// The shape's spin as a rotation into r. Group D74: as an inline, &r is built again at the call
// (written in the case, CSE keeps it in a saved register for the inline's uses as well).
static inline void Rot0_18(MATRIX *r, CrashBody *o) {
    MatRotationSV_18(r, &o->m_spin);
}

// The shape turned by its spin about its centre (CrashBodyContact's case 0), r, d and rc the
// case's. Group D53: as an inline, &r and &rc are built again at each call and c and r.t kept in
// saved registers, as the original's (written in the case, CSE gives &r's uses one pseudo); r, d
// and rc passed in keep the original's frame and slots (as the inline's own, the frame is 8
// bytes smaller), n the inline's own. Group D74: the spin's rotation called first, from the
// case, and d's address passed again as dv (set in the case after that call, so it doesn't
// cross it): d's address in a saved register for the VecSubTo, as the original's.
static inline void Turn0_18(CrashBody *o, MATRIX *r, Vector3 *d, Vector3 *rc, Vector3 *dv) {
    MATRIX n;
    Vector3 *c;
    Vector3 *t;

    c = &o->m_centrePlaced;
    r->t[0] = r->t[1] = r->t[2] = 0;
    VecRotate(r, c, rc);
    t = (Vector3 *)r->t;
    VecAdd(rc, t);
    VecSubTo(dv, c, rc);
    VecCopyL18(t, d);
    MatMul(r, &o->m_matrix, &n);
    VecRotateGte((Vector3 *)o->m_matrix.t, (Vector3 *)n.t);
    VecAdd((Vector3 *)n.t, t);
    o->m_matrix = n;
}

// The shape's spin as a matrix
static inline void SpinM18(MATRIX *d, CrashBody *o) {
    MATRIX r;

    MatRotationSV_18(&r, &o->m_spin);
    r.t[0] = r.t[1] = r.t[2] = 0;
    *d = r;
}

// The shape's spin given a turn by q
static inline void Kick18(CrashBody *o, Quaternion *q, MATRIX *m) {
    QuatMatrix(q, m);
    o->m_spin.vx *= 3;
    o->m_spin.vy *= 3;
    o->m_spin.vz *= 3;
    // The angles added in. Group D74b: the spin's x and y read through a (set after the call)
    // between the call and the angles' copy, z first after it: the original's loads, ahead of the
    // copy, and its stores after all three adds. Through an a += b inline taking &d, d's address
    // was that inline's argument copy, and CSE reused it for the pivot's d (the same slot), whose
    // saved register then was set here.
    {
        SVECTOR d;
        SVECTOR *a;
        int x, y, z;

        {
            SVECTOR w;

            MatAnglesXYZ(m, &w);
            a = &o->m_spin;
            x = a->vx;
            y = a->vy;
            d = w;
        }
        z = a->vz;
        x += d.vx;
        y += d.vy;
        z += d.vz;
        a->vx = x;
        a->vy = y;
        a->vz = z;
    }
    o->m_spin.vx = o->m_spin.vx >> 2;
    o->m_spin.vy = o->m_spin.vy >> 2;
    o->m_spin.vz = o->m_spin.vz >> 2;
}

// The pivot's two halves (the default case's): r.t = c - (r c), returning &r.t; then the shape
// turned by r. Group D74: called in two blocks of the case, so d and n share a slot, with d's
// address passed again as dv and r.t's kept from the first to the second (both in saved
// registers, as the original's; through a macro neither is).
static inline Vector3 *PivA18(MATRIX *r, Vector3 *c, Vector3 *d, Vector3 *rc, Vector3 *dv) {
    Vector3 *t;

    r->t[0] = r->t[1] = r->t[2] = 0;
    VecRotate(r, c, rc);
    t = (Vector3 *)r->t;
    VecAdd(rc, t);
    VecSubTo(dv, c, rc);
    VecCopyL18(t, d);
    return t;
}

static inline void PivB18(CrashBody *o, MATRIX *r, MATRIX *n, Vector3 *t) {
    MatMul(r, &o->m_matrix, n);
    VecRotateGte((Vector3 *)o->m_matrix.t, (Vector3 *)n->t);
    VecAdd((Vector3 *)n->t, t);
    o->m_matrix = *n;
}

// The first half of the pivot about pts[0]'s contact point (cases 1 and 2, r.t already zeroed by
// SpinM18). Group D74b: the point's address written at each use, so it's read again from pts[0]
// each time, as the original's (a parameter of its own is kept in a register).
static inline Vector3 *PivS18(MATRIX *r, CrashPoint **p, Vector3 *d, Vector3 *rc, Vector3 *dv) {
    Vector3 *t;

    VecRotate(r, &p[0]->m_placed, rc);
    t = (Vector3 *)r->t;
    VecAdd(rc, t);
    VecSubTo(dv, &p[0]->m_placed, rc);
    VecCopyL18(t, d);
    return t;
}

// One frame of the shape's flight against the ground its points touch
// Group X2: the kick's matrix and the friction vector passed through block-local pointers (131 ->
// 123 aligned).
// Group X3: both QuatFromAxis angles cast to short, as the original's sll/sra before each call
// (123 -> 121 aligned).
// Group D32 (121 -> 115 aligned): case 0's pivot through PivotU18. Left there: &r is kept (the
// inline's r) and &d and r.t built again, the original the other way round.
// Group D53 (115 -> 111 aligned, 914 instructions): case 0 through Turn0_18: its &r, &rc, c and
// r.t as the original's. Left there: &d is folded into VecSubTo's argument (the original keeps it
// in $s0).
// Group D74 (111 -> 72 aligned, 914 instructions): case 0's &d in $s0 (Rot0_18, dv); the default
// case's pivot through PivA18/PivB18; the product k * 2500 kept in k; the tail's four vector
// addresses through pointers set at its top and the translation's copies through &o->m_60 (all
// in saved registers, as the original's). Left: cases 1 and 2.
// Group D74b (72 -> 0 aligned, matched): cases 1 and 2's pivot through PivS18/PivB18 in two blocks
// (d's and rc's addresses set in the case: in saved registers, as the original's), case 2's kick
// through a block-local pointer to r (r's address kept from QuatMatrix to MatMul), the spin's sum
// as Kick18's comment says, and each angle's last steps in one expression (case 2's in the call's
// argument, case 1's divisor after the product's shift): their registers.
void CrashBodyContact(CrashBody *o) {
    CrashPoint *pts[20];
    Vector3 nrm;
    Vector3 vel;
    Vector3 *sp;
    int n, i;
    int dt = gTimerFrameMs;
    int vy;

    dt = (dt << 12) / 33;
    i = 0;
    n = 0;
    {
        CrashPoint *p;
        CrashPoint **q;

        if (i < o->m_count) {
            p = o->m_points;
            q = pts;
            do {
                if (p->m_touches) {
                    *q++ = p;
                    n++;
                }
                i++;
                p++;
            } while (i < o->m_count);
        }
    }
    vel = o->m_velocity;
    if (vel.vy < 100) {
        vel.vy -= 200;
    }
    vy = o->m_velocity.vy;
    if (o->m_startTouching) {
        if (n >= 3) {
            o->m_startTouching = 0;
        } else if (n == 1) {
            if ((pts[0]->m_flags & 1) == 0) {
                o->m_startTouching = 0;
            }
        } else if (n == 2) {
            if ((pts[1]->m_flags & 1) == 0) {
                o->m_startTouching = 0;
            }
            if ((pts[0]->m_flags & 1) == 0) {
                o->m_startTouching = 0;
            }
        }
    }
    if (n == 0) {
        o->m_touching = 0;
    } else {
        o->m_touching = 1;
    }
    switch (n) {
    case 0: {
        MATRIX r;
        Vector3 d;
        Vector3 rc;

        Vector3 *dv;

        // dv set after the rotation's call: it takes $s0 ahead of c
        Rot0_18(&r, o);
        dv = &d;
        Turn0_18(o, &r, &d, &rc, dv);
    }
        sp = &o->m_velocity;
        break;
    case 2:
        VecCopyL18(&nrm, &pts[0]->m_1C);
        VecAdd(&nrm, &pts[1]->m_1C);
        VecNormalize(&nrm);
        sp = &o->m_velocity;
        if (VecDotFix(&nrm, sp) > 0) {
            pts[0]->m_touches = 0;
            pts[1]->m_touches = 0;
            break;
        }
        {
            Vector3 v, a, b, c0, c1, e;

            v = vel;
            VecNormalize(&v);
            a = pts[0]->m_placed;
            VecSub(&a, &o->m_centrePlaced);
            b = pts[1]->m_placed;
            VecSub(&b, &o->m_centrePlaced);
            VecCrossFix(&c0, &vel, &a);
            VecCrossFix(&c1, &vel, &b);
            e = pts[0]->m_placed;
            VecSub(&e, &pts[1]->m_placed);
            VecNormalize(&e);
            if (VecDotFix(&c0, &c1) < 0 || o->m_startTouching) {
                Vector3 f;
                Quaternion q;
                int k;

                VecCrossFix(&f, &e, &a);
                VecNormalize(&f);
                k = VecDotFix(&f, &vel) * 0x66 >> 12 << 12;
                QuatFromAxis(
                    &q, &e,
                    (short)(0x1000 -
                            ((k / ((pts[0]->m_28 + pts[1]->m_28) >> 1) << 12) / 12868 & 0xFFF)));
                {
                    MATRIX r;
                    Vector3 *t;

                    {
                        MATRIX *pr = &r;

                        Kick18(o, &q, pr);
                    }
                    SpinM18(&r, o);
                    {
                        Vector3 d, rc;

                        Vector3 *dw = &d;
                        Vector3 *pc = &rc;

                        t = PivS18(&r, pts, &d, pc, dw);
                    }
                    {
                        MATRIX n;

                        PivB18(o, &r, &n, t);
                    }
                }
                pts[0]->m_touches = 0;
                pts[1]->m_touches = 0;
                break;
            }
            if (VecDotFix(&vel, &e) > 0) {
                pts[1]->m_touches = 0;
            } else {
                pts[0]->m_touches = 0;
                pts[0] = pts[1];
            }
        }
    case 1: {
        Vector3 c, ax, t;
        Quaternion q;
        int k;

        VecCopyL18(&nrm, &pts[0]->m_1C);
        c = o->m_centrePlaced;
        VecSub(&c, &pts[0]->m_placed);
        VecCrossFix(&ax, &c, &vel);
        VecNormalize(&ax);
        VecCrossFix(&t, &ax, &c);
        VecNormalize(&t);
        sp = &o->m_velocity;
        k = VecDotFix(sp, &t) * 0x66 >> 12 << 12;
        k /= pts[0]->m_28;
        k = (k << 12) / 12868;
        if (k > 0x1000) {
            k = 0x1000;
        }
        QuatFromAxis(&q, &ax, (short)k);
        {
            MATRIX r;
            Vector3 *t;

            {
                MATRIX *pr = &r;

                Kick18(o, &q, pr);
            }
            SpinM18(&r, o);
            {
                Vector3 d, rc;

                Vector3 *dw = &d;

                t = PivS18(&r, pts, &d, &rc, dw);
            }
            {
                MATRIX n;

                PivB18(o, &r, &n, t);
            }
        }
        pts[0]->m_touches = 0;
        break;
    }
    default: {
        Vector3 f, c;
        int k;

        f.vx = 0;
        f.vy = 0;
        f.vz = 0;
        nrm.vx = 0;
        nrm.vy = 0;
        nrm.vz = 0;
        for (i = 0; i < n; i++) {
            VecAdd(&nrm, &pts[i]->m_1C);
        }
        VecDiv(&nrm, n);
        VecNormalize(&nrm);
        o->m_velocity.vy -= 0x4C8;
        for (i = 0; i < n; i++) {
            pts[i]->m_touches = 0;
        }
        sp = &o->m_velocity;
        {
            Vector3 *pf = &f;

            VecMulTo(pf, &nrm, VecDotFix(&nrm, sp));
        }
        VecShr(&f, 12);
        VecSub(sp, &f);
        k = 2500;
        k = (int)((u32)VecLength(&f) >> 12) * k;
        k /= 25;
        if (k > 2500) {
            k = 2500;
        }
        VecMul(&f, k);
        VecShr(&f, 12);
        if ((u32)VecLength(&f) > 1000) {
            VecSub(sp, &f);
            c.vx = 0;
            c.vy = 0;
            c.vz = 0;
            for (i = 0; i < n; i++) {
                VecAdd(&c, &pts[i]->m_placed);
            }
            do {
                VecDiv(&c, n);
            } while (0);
            {
                MATRIX r;
                Vector3 *t;

                Rot0_18(&r, o);
                {
                    Vector3 d, rc;

                    Vector3 *dw = &d;

                    t = PivA18(&r, &c, &d, &rc, dw);
                }
                {
                    MATRIX n;

                    PivB18(o, &r, &n, t);
                }
            }
        }
        break;
    }
    }
    {
        Vector3 pos, d, c, b, a;
        // set first, each keeps a saved register of its own (pa $s2 to pd $s3, as the original's)
        MATRIX *m = &o->m_matrix;
        Vector3 *pd = &d;
        Vector3 *pc = &c;
        Vector3 *pb = &b;
        Vector3 *pa = &a;

        pos.vx = m->t[0];
        pos.vy = m->t[1];
        pos.vz = m->t[2];
        VecMulTo(pa, sp, 0x66);
        VecShrTo(pb, pa, 12);
        VecMulTo(pc, pb, dt);
        VecShrTo(pd, pc, 12);
        VecAdd(&pos, pd);
        if (n != 0 && o->m_lastTouching != n) {
            o->m_touchingMore = 1;
        } else {
            o->m_touchingMore = 0;
        }
        if (o->m_touchingMore) {
            o->m_touchSpeedY = vy;
        }
        o->m_lastTouching = n;
        o->m_velocity.vy -= dt * 0x4C8 >> 12;
        m->t[0] = pos.vx;
        m->t[1] = pos.vy;
        m->t[2] = pos.vz;
        VecSubTo(&d, &o->m_lastPos, &pos);
        if ((u32)VecLength(&d) < 1000) {
            o->m_still = 1;
        }
        VecCopyL18(&o->m_lastPos, &pos);
        if (o->m_touching || (u32)VecLength(sp) < 1000) {
            o->m_spin.vx = o->m_spin.vx * 0x36B >> 10;
            o->m_spin.vy = o->m_spin.vy * 0x36B >> 10;
            o->m_spin.vz = o->m_spin.vz * 0x36B >> 10;
            d = o->m_velocity;
            VecMul(&d, 0x1F0);
            VecShr(&d, 12);
            VecSub(sp, &d);
        }
    }
}

void CrashBodyPlace(CrashBody *o) {
    Vector3 t;
    int i;

    for (i = 0; i < o->m_count; i++) {
        CrashPoint *p = &o->m_points[i];

        VecRotate(&o->m_matrix, &p->m_body, &t);
        VecAdd(&t, (Vector3 *)o->m_matrix.t);
        VecCopyL18(&p->m_placed, &t);
    }
    VecRotate(&o->m_matrix, &o->m_centre, &t);
    VecAdd(&t, (Vector3 *)o->m_matrix.t);
    VecCopyL18(&o->m_centrePlaced, &t);
}

static inline AnimChannel *Chan18Of(Anim *a) {
    return &a->m_chans[2];
}

/* The body let go: the rider's channel 2 hooked to its parent's matrix again,
 * and the bike put on its ground. */
void CrashBodyEnd(CrashBody *o) {
    Anim *a = &o->m_owner->m_anim;
    AnimChannel *c;

    Chan18Of(a)->m_flags &= ~0x1000;
    c = Chan18Of(a);
    if (!(c->m_flags & 0x1000)) {
        c->m_parentMat = c->m_parent ? c->m_parent->m_mat : 0;
    }
    a->m_34 = 0;
    if (o->m_ownerGround->m_face) {
        Vector3 v = o->m_owner->m_bike->m_pos;

        CollPosMove(o->m_ownerGround, &v);
        o->m_owner->m_bike->m_pos.vy = CollFaceHeight(o->m_ownerGround->m_face, &v, 0);
    }
    o->m_touchSpeedY = 0;
    o->m_bounces = 0;
    o->m_landed = 0;
    o->m_lastGroundFrames = 0;
    o->m_groundFrames = 0;
}

extern "C" {
extern s8 D_800C75FC[]; // the bodies' rows (chunk_38's data, two 5-byte halves each)
extern s8 D_800C7601[];
}

static inline void VecFromS18(Vector3 *d, SVECTOR *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void Apply18(Vector3 *out, MATRIX *m, Vector3 *v) {
    VecRotate(m, v, out);
    VecAdd(out, (Vector3 *)m->t);
}

static inline void Rot18(MATRIX *m, SVECTOR *v) {
    MatRotation(m, v->vx, v->vy, v->vz);
}

// Each store through a pointer of its own: CSE folds only a pointer's offset-0 access to the
// address it knows (sp+0xC4..), so the stores are 0xC4($sp).. and &m keeps fewer references,
// taking $s2 after the aim's f, as the original's (group D78)
static inline void ZeroT18(MATRIX *m) {
    long *t = m->t;

    *t = 0;
    t = &m->t[1];
    *t = 0;
    t = &m->t[2];
    *t = 0;
}

// The flight frame's rotation through an inline: &m is passed fresh, as the original's, and not
// merged with the aim's &a at the same slot (group D61)
static inline void RotSV18(MATRIX *m, SVECTOR *a) {
    MatRotationSV_18(m, a);
}

// The product's translation turned and moved by the shape's: nt and m_riderFrame.t passed fresh, as the
// original's; mt (o->m_riderMatrix.t) the caller's, kept in a spill slot (group D61)
static inline void TAddO18(Vector3 *nt, Vector3 *mt, CrashBody *o) {
    VecRotateGte(mt, nt);
    VecAdd(nt, (Vector3 *)o->m_riderFrame.t);
}

// The fall's step; &o->m_riderPos taken at the add, where the original computes it (and spills it).
// Group D74: b's address set through *pb, the caller's pointer (as a pointer of the inline's own,
// integrate puts the constant address in at each use), so it is one pseudo in $s3 for both
// calls, kept for the aim's e (the same slot; the caller sets it again to &e).
// VecMulTo called as void: with its $v0 result, the call's set of $v0 is in the m_moveVelocity.vy sum's
// stretched lifetime and local alloc gives the sum $v1 (the original's $v0) (group D78b).
void VecMulToV(Vector3 *d, Vector3 *s, int k) __asm__("VecMulTo");
static inline void Fall18(CrashBody *o, Vector3 *sp, Vector3 **pb) {
    Vector3 a, b;

    *pb = &b;
    VecMulToV(*pb, sp, 0xCC);
    VecShrTo(&a, *pb, 12);
    VecAdd(&o->m_riderPos, &a);
}

// m's translation set to v. Group D74: through the matrix's address, so the stores are 0x14($s4)..
// off &o->m_riderMatrix (kept for the aim's Apply18), as the original's; VecCopyL18 into m_riderMatrix.t keeps
// that address apart (a spilled pointer, reloaded for the copy).
static inline void SetT18(MATRIX *m, Vector3 *v) {
    int x = v->vx, y = v->vy, z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void Aim18(CrashBody *o, Vector3 *pos, Vector3 *e, Vector3 *a, SVECTOR *u, Vector3 *b,
                         Vector3 *c, Vector3 *d, Pose *r, MATRIX *m, Vector3 *pe) {
    SVECTOR w;
    Vector3 f, g;

    {
        PoseAngles p = r->m_angles[2];
        int x = p.m_x, y = p.m_y, z = p.m_z;

        u->vx = x * 4;
        u->vy = y * 4;
        u->vz = z * 4;
    }
    {
        PoseAngles p = r->m_angles[3];
        int x = p.m_x, y = p.m_y, z = p.m_z;

        w.vx = x * 4;
        w.vy = y * 4;
        w.vz = z * 4;
    }
    Rot18(m, u);
    ZeroT18(m);
    Vector3 *pf = &f;
    VecAddTo(pf, b, d);
    VecCopyL18(e, pf);
    f = *e;
    Vector3 *pg = &g;
    VecAddTo(pg, a, c);
    VecCopyL18(e, pg);
    Apply18(pg, m, e);
    VecAdd(pg, pf);
    SetT18(&o->m_riderMatrix, pe);
    Apply18(pos, &o->m_riderMatrix, &g);
}

// |v| < k, branchless. A workaround: the field and the test pinned to $v1 and $a0, the original's
// (the sign then takes $v0, and m_nextTracks's pointer, live across, $a1) (group D78)
#define ABSLT18(v, k) \
    ({ \
        register int x_ asm("$3") = (v); \
        int s_ = x_ >> 31; \
        register int c_ asm("$4"); \
        x_ ^= s_; \
        x_ -= s_; \
        c_ = x_ < (k); \
        c_; \
    })

// One frame of the shape's flight: moved by its speed, turned, and landed
void VecShlToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShlTo");
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");
// Matched over groups X2-D78b (docs/matching/issue-19-langimg-chunk18.md). The original keeps a
// second copy of &o->m_moveVelocity in a spill slot (0xDC) for the else branch's four calls: GCSE's PRE copy
// of sp, kept apart by the OPAQUE(sp) below (group D78b).
void CrashBodyMove(CrashBody *o) {
    Vector3 *sp = &o->m_moveVelocity;
    Vector3 *p20;
    Vector3 *pn;
    int hit;

    o->m_landed = 0;
    o->m_lastGroundFrames = o->m_groundFrames;
    VecCopyL18(&o->m_lastMoveVelocity, sp);
    o->m_lastSpeed = o->m_speed;
    if (o->m_owner->m_189 < -2) {
        o->m_moveVelocity.vx = 0;
        o->m_moveVelocity.vz = 0;
    }
    o->m_moveVelocity.vy -= 0x7F8;
    Fall18(o, sp, &p20);
    {
        MATRIX n, m;

        RotSV18(&m, &o->m_riderAngles);
        m.t[0] = m.t[1] = m.t[2] = 0;
        o->m_riderMatrix = m;
        MatMul(&o->m_riderFrame, &o->m_riderMatrix, &n);
        TAddO18((Vector3 *)n.t, (Vector3 *)o->m_riderMatrix.t, o);
        o->m_riderMatrix = n;
    }
    {
        int k = 0xC00;

        o->m_riderAngles.vx = o->m_riderAngles.vx * k >> 12;
        o->m_riderAngles.vz = o->m_riderAngles.vz * k >> 12;
    }
    Vector3 pos;
    {
        Vector3 e;
        Vector3 a;
        SVECTOR u;
        MATRIX *pm;
        Vector3 c, b, d;
        RaceEntry *bk = o->m_owner;
        int k = 12 - bk->m_anim.m_model->m_shift;
        Pose *r = &bk->m_player.m_pose;
        if (1) {
            Vector3 t, v, w;

            VecFromS18(&v, (SVECTOR *)&r->m_positions[3]);
            VecShlToV(&t, &v, k);
            VecCopyL18(&a, &t);
            VecFromS18(&w, (SVECTOR *)&r->m_positions[2]);
            VecShlToV(&t, &w, k);
            VecCopyL18(&b, &t);
            VecShlToV(&t, &o->m_owner->m_anim.m_chans[3].m_part->m_pos, k);
            VecCopyL18(&c, &t);
            VecShlToV(&t, &o->m_owner->m_anim.m_chans[2].m_part->m_pos, k);
            VecCopyL18(&d, &t);
            MATRIX m;
            pm = &m;
        }
        hit = 0;
        // &e as a constant, so the inline's field stores fold to 0x24($sp).., while CSE gives its
        // calls p20's $s3, still holding sp+0x20 from the fall (groups D74, D77)
        Aim18(o, &pos, &e, &a, &u, &b, &c, &d, r, pm, &o->m_riderPos);
    }
    Vector3 last = pos;
    VecCopyL18(&o->m_riderPosFree, &pos);
    {
        int r = CollPosMove((CollPos *)&o->m_ground, &pos);
        // One pointer for &o->m_ground.m_normal from here to the hit block, set before the test (the original's
        // is in the bne's delay slot, common to both arms) (group D77)
        pn = &o->m_ground.m_normal;

        // A workaround: the -1 pinned to $v1, so r keeps CollPosMove's $v0 into the else, as the
        // original's (local alloc gave the -1 $v0 first, and r a copy in $a0) (group D78)
        register int m1 asm("$3") = -1;

        if (r == m1) {
            int h = CollFaceHeight(o->m_ground.m_face, &pos, pn) + 0x333;

            VecShr(pn, 12);
            if (pos.vy < h) {
                pos.vy = h;
                hit = 2;
            }
        } else {
            // hit = 1 after the call: the scheduler moves it above the call, between the argument
            // moves and the address, as the original's. The do keeps pn's references weighted, so
            // it takes $s1 and the hit block's n $s2 (group D78b)
            do {
                VecFromAngle((char *)o->m_ground.m_face + (r * 4 + 0x1C), pn, 14);
                hit = 1;
            } while (0);
        }
    }
    if (hit) {
        Vector3 d, n, e;
        int l;

        d = last;
        VecSub(&d, &pos);
        l = VecDotFix(&d, pn) - 10;
        // A workaround: l set a second time, so sched1 doesn't raise the - 10 (a pseudo set once
        // is a "birth" and is placed late), which then comes right after the call, as the
        // original's, above n's address (group D78b)
        OPAQUE(l);
        n = o->m_ground.m_normal;
        VecMul(&n, l >> 2);
        VecShr(&n, 14);
        VecSub(&d, &n);
        if (hit == 1) {
            VecSub(&d, &n);
        }
        VecAdd(&pos, &d);
        VecSubTo(&e, &pos, &last);
        VecAdd(&o->m_riderPos, &e);
        l = VecDotFix(sp, pn);
        // Field by field through pn: the first load folds to 0x148($s6), the others stay 0x4($s1).., as
        // the original's (group D77)
        // The first load off o, the others through pn, as the original's (0x148($s6), 0x4($s1)..)
        {
            int x = o->m_ground.m_normal.vx, y = pn->vy, z = pn->vz;

            n.vx = x;
            n.vy = y;
            n.vz = z;
        }
        VecMul(&n, l >> 2);
        VecShr(&n, 14);
        // A workaround: sp set here (an empty asm) on every path to the else, which reads
        // &o->m_moveVelocity afresh. GCSE's PRE replaces those reads with a copy of sp made after sp's set
        // at the top, and the final copy propagation can't fold the copy back into sp past this
        // set: the copy gets no register and is spilled at 0xDC, stored at 0x78 and reloaded at
        // each of the else's calls, as the original's. A plain sp = &o->m_moveVelocity here becomes a copy
        // of PRE's register, which copy propagation then puts in the turn's uses (group D78b).
        OPAQUE(sp);
        if ((u8)(o->m_fall - 4) < 2) {
            int u;

            e.vx = o->m_moveVelocity.vx;
            e.vy = 0;
            e.vz = o->m_moveVelocity.vz;
            u = (u32)VecLength(&e) >> 12;
            if (u >= 2) {
                if (hit != 2) {
                    goto turn;
                }
                o->m_riderAngles.vy += (u << 12) / 360;
            }
            if (hit == 2) {
                VecShr(&n, 1);
            }
        turn:
            VecSub(sp, &n);
            {
                // b first: the original's b at 0x60 and a at 0x70 (group D61)
                Vector3 b, a;

                // b's address set before VecMulTo (its 0xF33 then comes before the call, its set
                // in the call's delay slot), kept past VecDivTo in $s0, while the copy reads b
                // itself: 0x60($sp)..0x68($sp), as the original's (group D78)
                Vector3 *pb = &b;

                VecMulTo(&a, sp, 0xF33);

                VecDivToV(pb, &a, 0x1000);
                // The first store off o (0xD4($s6)), the others through sp ($s5): CSE no longer
                // knows sp's value past the OPAQUE (group D78b)
                {
                    int x = b.vx, y = b.vy, z = b.vz;

                    o->m_moveVelocity.vx = x;
                    sp->vy = y;
                    sp->vz = z;
                }
            }
            if (hit == 1 && o->m_nextTracks && !ABSLT18(o->m_moveVelocity.vx, 3001) &&
                !ABSLT18(o->m_moveVelocity.vz, 3001) && *o->m_nextTracks != -1 &&
                o->m_owner->m_189 == -2) {
                o->m_hit = hit;
                o->m_nextTracks = D_800C7601 + o->m_fall * 10;
            }
            if (o->m_nextTracks && ABSLT18(o->m_moveVelocity.vx, 1000) &&
                ABSLT18(o->m_moveVelocity.vz, 1000) && *o->m_nextTracks != -1) {
                o->m_hit = 1;
            }
        } else {
            // &o->m_moveVelocity, not sp: PRE's copy (see the OPAQUE above)
            VecSub(&o->m_moveVelocity, &n);
            VecShrTo(&e, &n, 1);
            VecSub(&o->m_moveVelocity, &e);
            VecMul(&o->m_moveVelocity, 0xDAC);
            VecShr(&o->m_moveVelocity, 12);
        }
        if (o->m_owner->m_189 >= 0) {
            int c = o->m_fall;

            // Two empty arms, then the landing: the 2 is kept in $a1 for both its tests and
            // c == 2's arm comes first, as the original's (group D63)
            if (c == 2 && hit == 1) {
            } else if ((u8)(o->m_fall - 4) < 2 && hit == 1) {
            } else {
                if (hit == 2) {
                    o->m_nextTracks = D_800C75FC + c * 10;
                } else {
                    o->m_nextTracks = D_800C7601 + c * 10;
                }
                o->m_owner->m_189 = -1;
            }
        }
        if (!o->m_lastGroundFrames) {
            o->m_landed = 1;
            o->m_bounces++;
        }
        if (o->m_groundFrames < 0xFF) {
            o->m_groundFrames++;
        }
    } else {
        o->m_groundFrames = 0;
        o->m_moveVelocity.vx *= 0xFD2;
        o->m_moveVelocity.vz *= 0xFD2;
        o->m_moveVelocity.vx >>= 12;
        o->m_moveVelocity.vz >>= 12;
    }
    o->m_speed = VecLength(sp);
    SetT18(&o->m_riderMatrix, &o->m_riderPos);
}

void MatRotationSV_18(void *a, SVECTOR *v) {
    MatRotation((MATRIX *)a, v->vx, v->vy, v->vz);
}
