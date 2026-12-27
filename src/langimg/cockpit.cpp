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

// Codegen: CrashBodyStart matches only with this declared void (its result
// unused; vecmath.h's returns m)

/* The bike's object updated from its physics (bike.h), the cockpit view (cockpit.h), the
 * track's visibility sections (trackvis.h) and the crash's body set up on chunk_18's shapes
 * (docs/matching/issue-18-langimg-chunk17.md). */

extern "C" {
/* The overheat light's frames (cockpit.h), the file's data (0x800C4D78) */
int gCockpitBlink = 0;

// Two words copied together

// Eight words copied together

// A pointer to member's three parts
struct Spr17 {
    int m_00;
    int m_04;
    u8 m_08[0xC];
    MATRIX *m_14;
};

void func_8006139C(void *a, int f);
int SfxPlay(int id, int a);

int func_80063450(CobjetMotoHumain *b);

// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_17b(void *a, SVECTOR *v);
int func_80063A30(CobjetMotoHumain *b);
void func_8007F000(Spr17 *o);
// cobjet.h's D_800CBCA0 (an int there) as the sprite it is here
extern Spr17 D_800CBCA0_spr __asm__("D_800CBCA0");
extern int D_800CBCA4;
// The clut, read as an array: its high half then has a register of its own (lui $v0, lw $a2)
extern int D_800CC2A8[];
}

static inline void VecCopyL17(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// A racer's bike, the cockpit's
static inline CobjetMotoHumain *CockpitBike(RaceEntry *e) {
    return (CobjetMotoHumain *)e->m_bike;
}

extern "C" {}

static inline void Identity17b(MATRIX *m) {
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

void CockpitReset(Cockpit *v, RaceEntry *r) {
    if (v->m_on) {
        v->m_model.m_draw = gAnimDrawByKind[v->m_model.m_model->m_kind];
        CockpitResetPose(v, r);
        Identity17b(&v->m_mats[0]);
        Identity17b(&v->m_mats[1]);
        Identity17b(&v->m_mats[2]);
    }
}

// The run's racer k, or 0
static inline RaceEntry *Racer17At(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

void CockpitUpdate(Cockpit *v, RaceEntry *r) {
    int i = 0;

    if (v->m_on) {
        s8 *str = (s8 *)gRacePanel->m_speed;
        CobjetMotoHumain *b = CockpitBike(r);
        int k;
        RaceEntry *me;
        CobjetMotoHumain *m;
        int kind, c, beep;

        k = strlen((char *)str);
        for (; i < 3; i++) {
            k--;
            func_8006139C(&v->m_digits[i], k >= 0 ? str[k] - '0' : 0);
        }
        func_8006139C(v->m_units, gSpeedUnits == 0);
        me = Racer17At(gRace->m_race, gRace->m_470[0]);
        m = CockpitBike(me);
        func_8006139C(v->m_heatGauge, m->m_heat * 10 / 4097);
        c = (gCockpitBlink + 1) & 7;
        gCockpitBlink = c;
        k = m->m_overheated && !(c < 3);
        beep = 0;
        if (m->m_overheated) {
            beep = c == 0;
        }
        if (beep) {
            SfxPlay(0x44, 0x7F);
        }
        func_8006139C(v->m_overheatLight, k);
        {
            Quaternion q, q2;

            v->m_revAngle = (v->m_revAngle + func_80063450(b)) >> 1;
            QuatFromAxis(&q, &v->m_revAxis, v->m_revAngle);
            QuatMatrix(&q, &v->m_mats[0]);
            QuatFromAxis(&q2, &v->m_speedAxis, (b->m_130 * v->m_speedGain) << 4 >> 16);
            QuatMatrix(&q2, &v->m_mats[1]);
        }
        kind = CockpitBike(me)->m_12C;
        if (b->m_braking) {
            CockpitPoseTo(v, &v->m_poses[2]);
            v->m_shiftSteps = 0;
        } else if (!v->m_shiftSteps) {
            if (kind != v->m_gear) {
                v->m_gear = kind;
                if (kind) {
                    v->m_shiftSteps = 3;
                }
            } else {
                if (b->m_throttleHeld) {
                    CockpitPoseTo(v, &v->m_poses[1]);
                } else {
                    CockpitPoseTo(v, &v->m_poses[0]);
                }
            }
        }
        v->m_blendT += 40000 / gTimerFrameMs;
        if (v->m_blendT > 0x1000) {
            v->m_blendT = 0x1000;
        }
        switch (v->m_shiftSteps) {
        case 1:
        case 3:
            CockpitPoseTo(v, &v->m_poses[3]);
            break;
        case 2:
            CockpitPoseTo(v, &v->m_poses[4]);
            break;
        }
        if (v->m_blendT == 0x1000) {
            AnimSetPose(&v->m_model, v->m_to);
        } else {
            PoseBlend(&v->m_blend, v->m_blendT, v->m_from, v->m_to);
            AnimSetPose(&v->m_model, &v->m_blend);
        }
    }
}

void CockpitAngles(short *a, short *b, short *c) {
    int t;

    a[0] >>= 1;
    a[2] >>= 1;
    if (a[2] > 400) {
        a[2] = 400;
    }
    if (a[2] < -400) {
        a[2] = -400;
    }
    b[0] = a[0];
    b[1] = a[1];
    b[2] = a[2] = -a[2];
    a[2] = a[2] * 7 / 8;
    t = *c;
    t = (t * 2 + a[0]) / 3;
    *c = a[0] = t;
}

// A matrix turned about x by ang, times the transpose of r1, into out
static inline void CockpitTurn17(int ang, MATRIX *r1, MATRIX *m2, MATRIX *out) {
    SVECTOR s;
    MATRIX m3;

    s.vy = 0;
    s.vz = 0;
    s.vx = ang;
    MatRotationSV_17b(m2, &s);
    m2->t[0] = m2->t[1] = m2->t[2] = 0;
    MatInverse(&m3, r1);
    MatMul(m2, &m3, out);
    VecRotateGte((Vector3 *)m3.t, (Vector3 *)out->t);
}

// The camera's offset turned by a matrix, moved by t and added to its position
static inline void CockpitOffset17(Cockpit *v, MATRIX *out, Vector3 *t, Vector3 *pos) {
    Vector3 res, w;

    w.vx = 0;
    w.vy = v->m_eyeY;
    w.vz = v->m_eyeZ;
    VecRotate(out, &w, &res);
    VecAdd(&res, t);
    VecAdd(pos, &res);
}

// A matrix's translation as a vector
static inline Vector3 *MatTrans17(MATRIX *m) {
    return (Vector3 *)m->t;
}

void CockpitPlaceCamera(Cockpit *v, RaceEntry *r, Camera *c) {
    if (v->m_on) {
        CobjetMotoHumain *b = CockpitBike(r);
        SVECTOR a;
        MATRIX r1, out;

        a = *(SVECTOR *)&b->m_rx;
        CockpitAngles(&a.vx, &v->m_angles.vx, &b->m_cockpitPitch);
        MatRotationV(&r1, &a);
        {
            MATRIX m2;

            CockpitTurn17(v->m_pitch, &r1, &m2, &out);
            VecAdd(MatTrans17(&out), MatTrans17(&m2));
        }
        c->m_00 = out;
        c->m_00.t[0] = c->m_00.t[1] = c->m_00.t[2] = 0;
        VecCopyL17(&c->m_pos, &b->m_pos);
        MatRotationV(&out, &v->m_angles);
        out.t[0] = out.t[1] = out.t[2] = 0;
        CockpitOffset17(v, &out, MatTrans17(&out), &c->m_pos);
    }
}

/* The rider drawn: its three matrices set, its matrix from the bike's
 * turned by the view's angles, seen from e, its colour by the race, and
 * drawn by the kind's pointer to member at half size. */
void CockpitDraw(Cockpit *v, RaceEntry *r, Camera *e) {
    if (v->m_on) {
        Anim *a = &v->m_model;
        MATRIX out, r1;
        Vector3 p;
        MATRIX m6;
        Vector3 d;
        MATRIX id;
        int c;

        *v->m_model.m_chans[3].m_mat = v->m_mats[0];
        *v->m_model.m_chans[5].m_mat = v->m_mats[1];
        *v->m_model.m_chans[7].m_mat = v->m_mats[2];
        {
            u16 k = r->m_08;

            a->m_clutAdd = k & 7;
        }
        r1 = *CockpitBike(r)->m_34;
        MatRotationV(&r1, &v->m_angles);
        {
            MATRIX *po = &out;

            {
                MATRIX *sm = CockpitBike(r)->m_34;
                long x = sm->t[0], y = sm->t[1], z = sm->t[2];

                p.vx = x;
                p.vy = y;
                p.vz = z;
                r1.t[0] = x;
                r1.t[1] = y;
                r1.t[2] = z;
            }
            m6 = e->m_view;
            MatMul(&m6, &r1, po);
            // chunk_38's VecSub40, the same code in BikeDraw
            {
                Vector3 *mt = (Vector3 *)r1.t, *et = (Vector3 *)m6.t;
                long ax = mt->vx, ay = mt->vy, az = mt->vz;
                long bx = et->vx, by = et->vy, bz = et->vz;
                ax -= bx;
                ay -= by;
                az -= bz;
                d.vx = ax;
                d.vy = ay;
                d.vz = az;
            }
            VecRotateGte(&d, (Vector3 *)po->t);
            // The scaling a row at a time through one int per column, each shifted in place: the
            // original's one register per column ($a2, $a3, $v1; group D76)
            int c0, c1, c2;
            c0 = po->m[0][0];
            c1 = po->m[0][1];
            c2 = po->m[0][2];
            c0 <<= 2;
            c1 <<= 2;
            c2 <<= 2;
            po->m[0][0] = c0;
            po->m[0][1] = c1;
            po->m[0][2] = c2;
            c0 = po->m[1][0];
            c1 = po->m[1][1];
            c2 = po->m[1][2];
            c0 <<= 2;
            c1 <<= 2;
            c2 <<= 2;
            po->m[1][0] = c0;
            po->m[1][1] = c1;
            po->m[1][2] = c2;
            c0 = po->m[2][0];
            c1 = po->m[2][1];
            c2 = po->m[2][2];
            c0 <<= 2;
            c1 <<= 2;
            c2 <<= 2;
            po->m[2][0] = c0;
            po->m[2][1] = c1;
            po->m[2][2] = c2;
        }
        VecMulFix((Vector3 *)out.t, 0x4000);
        Identity17b(&id);
        AnimPoseMatrices(a, &id);
        if ((unsigned int)(gRace->m_race->m_08 - 5) < 2) {
            int k = func_80063A30(CockpitBike(r)) & 7;

            switch (k) {
            case 7:
                c = 0x6A797E;
                break;
            case 6:
                c = 0x346A7C;
                break;
            default:
                goto grey;
            }
        } else {
        grey:
            c = 0x808080;
        }
        do {
            v->m_model.m_color = c;
        } while (0);
        // A workaround: the table's store in a do { } while (0), a barrier that keeps the
        // sprite's address (below) after the model's load, as the original (group D76)
        do {
            gAnimDrawByKind[1] = &Anim::DrawKind1Lit;
        } while (0);
        // The animation again, not a: the copy the original makes in $s0
        Anim *an = &v->m_model;
        v->m_model.m_draw = gAnimDrawByKind[an->m_model->m_kind];
        // A workaround: the sprite's address pinned to the original's $a3 (local alloc gives it
        // $a2, the clut's register)
        register Spr17 *sp asm("$7") = &D_800CBCA0_spr;
        // Through the plain symbol, as a struct's field: a field (not a scalar) can't be moved
        // above the pointer to member's stores, and a symbol other than the sprite's alias keeps
        // its own lui $at (through the alias it is a %lo off the sprite's address)
        ((Spr17 *)&D_800CBCA0)->m_00 = 0x9E;
        D_800CBCA4 = D_800CC2A8[0];
        sp->m_14 = &r1;
        func_8007F000(sp);
        v->m_model.m_model->m_1E >>= 2;
        v->m_model.m_model->m_shift += 2;
        {
            MATRIX *pq = &out;

            (an->*an->m_draw)(pq);
        }
        v->m_model.m_model->m_1E <<= 2;
        v->m_model.m_model->m_shift -= 2;
    }
}

/* What the view looks at, from its bike's state. */
void CockpitResetPose(Cockpit *v, RaceEntry *r) {
    if (v->m_on) {
        CobjetMotoHumain *b = CockpitBike(r);
        int one;

        v->m_revAngle = func_80063450(b);
        one = 0x1000;
        v->m_blendT = one;
        v->m_shiftSteps = 0;
        v->m_gear = CockpitBike(r)->m_12C;
        if (b->m_braking) {
            v->m_to = &v->m_poses[2];
        } else {
            int z = !b->m_throttleHeld;

            v->m_to = z ? &v->m_poses[0] : &v->m_poses[1];
            v->m_blendT = one;
        }
    }
}

void CockpitPoseTo(Cockpit *v, Pose *t) {
    if (v->m_blendT == 0x1000) {
        if (v->m_to != t) {
            v->m_from = v->m_to;
            v->m_to = t;
            v->m_blendT = 0;
        }
        if (v->m_shiftSteps) {
            v->m_shiftSteps--;
        }
    }
}

void MatRotationSV_17b(void *a, SVECTOR *v) {
    MatRotation(a, v->vx, v->vy, v->vz);
}
