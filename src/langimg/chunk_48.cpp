#include "common.h"
#include "psyq.h"
#include "match.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/race.h"
#include "langimg/plane.h"
#include "langimg/mr3.h"
#include "langimg/motobase.h"
#include "langimg/mesh.h"
#include "langimg/track.h"
#include "langimg/traffic.h"

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecShlToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShlTo");

/* The game's code built with GCC 2.91.66, -G8, split addresses: the track's walks to a place and
 * the Traffic mode's cars (traffic.h). One original file (docs/source_files.md): the old chunk_48
 * and chunk_49, which reads chunk_48's tables; its data is those tables, its .sbss two normals.
 * (docs/matching/issue-49-langimg-chunk48.md, docs/matching/issue-50-langimg-chunk49.md) */

extern "C" {
// A vector with its padding, 16 bytes
struct Vec4_48 {
    long vx, vy, vz, pad;
};

// The time read as a struct's field: TrafficCarStart's load then may alias the car's stores and
// stays above them, as the original's (read as a plain int, GCC schedules it after them).
struct Box48 {
    int m_00;
};
extern Box48 gTimerGameTimeBox __asm__("gTimerGameTime");
// The scripts' and patterns' tables (traffic.h; defined below), declared as one int each: small,
// so GCC adds the index before loading the table's address, as the original (chunk_37's case)
extern int gTrafficLaneSpeed;
extern int gTrafficScriptFirst;
extern int gTrafficScriptDist;
extern int gTrafficPatternCars;
extern int gTrafficPatternLanes;
extern int gTrafficPatternScripts;
extern int gTrafficScriptSpeed;
extern int gTrafficScriptLane;
extern int gTrafficScriptNext;

int abs(int x);
}

TrackSection *TrackSectionAt(TrackSections *l, int i) {
    TrackSection *p = l->m_sections;
    TrackSection *r = 0;

    if (p && i != -1) {
        r = &p[i];
    }
    return r;
}

/* A walk of step points from point *pt of section *sec, through TrackSectionWalk, into the next
 * or previous sections when it runs off one end (TrackWalkToNext); *sec and *pt updated. 0 (and
 * *dist the largest) when it ends nowhere. */
int TrackWalkTo(TrackSections *l, short *sec, short *pt, Vector3 *pos, int *dist, s8 step, int x,
                int f, TrackPathPoint *end) {
    int r = 0;
    int lo = -1;
    int hi = -1;

    if (x != -1) {
        lo = x & 0xFFFF;
        hi = (u32)x >> 16;
    }
    if (*pt != -1) {
        TrackSection *e = TrackSectionAt(l, *sec);
        int k = *pt;

        if (e) {
            k = TrackSectionWalk(e, k, pos, dist, step, f, end, hi, lo);

            if (k != -1) {
                if (k == 0) {
                    if (step <= 0) {
                        *pt = 0;
                        if (TrackWalkToNext(l, sec, pt, pos, dist, 0, x)) {
                            r = 1;
                        } else {
                            r = *dist > 0;
                        }
                    } else {
                        *pt = 0;
                        r = 1;
                    }
                } else if (k == e->m_08 - 1 && step >= 0) {
                    *pt = k;
                    if (TrackWalkToNext(l, sec, pt, pos, dist, 1, x)) {
                        r = 1;
                    } else {
                        short *n = &e->m_58.m_section->m_id;
                        short cs, cp;

                        cp = 0;
                        cs = *n;
                        if (n) {
                            if (TrackWalkToNext(l, &cs, &cp, pos, dist, 0, x) && *dist >= 0) {
                                *pt = cp;
                                *sec = cs;
                                r = 1;
                            }
                        } else {
                            r = *dist >= 0;
                        }
                    }
                } else {
                    *pt = k;
                    r = 1;
                }
            }
        }
    }
    if (!r) {
        *dist = 0x7FFFFFFF;
    }
    return r;
}

// A candidate point: its section, its distance and the point
struct Cand48 {
    int sec;
    int dist;
    int pt;
};

static inline void Clear48(Cand48 *c) {
    int j;

    for (j = 0; j < 16; j++) {
        c[j].sec = -1;
        c[j].dist = 0x7FFFFFFF;
        c[j].pt = -1;
    }
}

// r and ends are declared after the first call: both cross the later calls, so sched1 may move
// their sets above this one, and as the last insns expanded they come out after l's copy into $fp,
// which sched2's tie keeps (r's 1 after the addu, as the original's). Declared first, they stay
// at the block's top (group D28c). The original's two loads before the init loop that nothing
// reads (x into $t2, -1 into $v1) are kept by the KEEP_LIVEs below, the -1 pinned to $v1
// (unpinned it takes $t1); no plainer source found gives them (group D28b).
int TrackWalkToNext(TrackSections *l, short *sec, short *pt, Vector3 *pos, int *dist, int dir,
                    int x) {
    Cand48 c[16];
    short cs, cp;
    TrackSection *e = TrackSectionAt(l, *sec);
    int r = 1;
    int ends = 0;
    TrackSection::TrackSectionLink *k;
    int i, best, min;
    int w;
    TrackPathPoint *end;
    int step; // an int, narrowed at the call (the original's sll/sra of the -1 or 1)

    // Workaround: the original's dead loads of x and -1 before the init loop
    KEEP_LIVE(x);
    {
        register int m asm("$3") = -1;
        KEEP_LIVE(m);
    }
    Clear48(c);
    switch (dir) {
    case 0:
        k = &e->m_60;
        break;
    case 1:
        k = &e->m_58;
        break;
    }
    w = 0;
    for (; k; k = k->m_00) {
        if (k->m_section) {
            TrackSection *n;

            cs = k->m_section->m_id;
            n = TrackSectionAt(l, cs);
            switch (dir) {
            case 0:
                end = TrackSectionFirst(e);
                step = -1;
                cp = n->m_08 - 1;
                break;
            case 1:
                end = TrackSectionLast(e);
                cp = 0;
                step = 1;
                break;
            }
            if (TrackWalkTo(l, &cs, &cp, pos, &c[w].dist, step, x, 1, end)) {
                c[w].sec = cs;
                c[w].pt = cp;
                ends = TrackSectionAt(l, cs)->m_02 != -1;
            }
            w++;
        }
    }
    best = -1;
    min = 0x7FFFFFFF;
    for (i = 0; i < 16; i++) {
        if (c[i].dist >= 0 && c[i].sec != -1 && c[i].dist < min) {
            if (!ends || TrackSectionAt(l, c[i].sec)->m_02 != -1) {
                min = c[i].dist;
                best = i;
            }
        }
    }
    if (best != -1) {
        *sec = c[best].sec;
        *pt = c[best].pt;
        *dist = c[best].dist;
    } else {
        r = 0;
    }
    return r;
}

int TrackFindPointBehind(void *o, int deep, TrackSection **pe, int *pi, Vector3 *x, int *pr,
                         int *pflag) {
    int found = 0;
    int last = 0;
    TrackSection *e = *pe;
    int t;

    do {
        int r = TrackPointAhead(TrackSectionPoint(e, *pi), x);

        *pr = r;
        if (r < 0) {
            goto back;
        }
        (*pi)++;
        last = r;
        t = *pr;
    } while (t >= 0 && *pi < e->m_08);
    if (t < 0) {
    back:
        if (--(*pi) < 0) {
            if (e->m_02 == -1) {
                found = 1;
                *pi = 0;
                *pr = 0;
            } else if (deep) {
                TrackSection *p = e->m_54;
                int n = p->m_08 - 1;

                if (TrackFindPointBehind(o, 0, &p, &n, x, pr, pflag)) {
                    e = p;
                    found = 1;
                    *pi = n;
                }
            }
        } else {
            *pr = last;
            found = 1;
        }
    } else {
        (*pi)--;
        found = 1;
        if (e->m_02 == -1) {
            *pflag = 1;
            e = e->m_50;
            e = e->m_54;
            *pi = e->m_08 - 1;
            *pr = TrackPointAhead(TrackSectionPoint(e, *pi), x);
        } else if (deep) {
            TrackSection *p = e->m_50;
            int n = 0;
            int save = *pr;

            if (TrackFindPointBehind(o, 0, &p, &n, x, pr, pflag)) {
                e = p;
                *pi = n;
            } else {
                *pr = save;
            }
        }
    }
    *pe = e;
    return found;
}

extern "C" {
// Two local statics' guards and the statics, the planes' normals (their constructors empty,
// so only the guards are set). The normals are declared small, so their addresses are one la
// each (with split addresses the second guard's delay slot takes the lui)
extern int D_800C8454, D_800C8458;
extern int D_800CB850, D_800CB860;
}

static inline Vector3 *SetVec48(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

static inline void CopyVec48(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Whether p lies between two sections a and b: in front of a's start and behind b's, and
 * inside the planes through their front and back points, upright along the sections. */
int TrackPointsAround(Vector3 p, TrackPathPoint *a, TrackPathPoint *b) {
    Vector3 f1, b1, f2, b2;
    Vector3 d1, d2, n1, n2;
    int r = 0;

    if (TrackPointAhead(a, &p) >= 0 && TrackPointAhead(b, &p) < 0) {
        TrackPointEdges(a, &f1, &b1);
        TrackPointEdges(b, &f2, &b2);
        {
            Vector3 t;
            Vector3 c;
            Vector3 u;
            Vector3 u2;

            VecSubTo(&t, &f2, &f1);
            CopyVec48(&d1, &t);
            VecSubTo(&t, &b2, &b1);
            CopyVec48(&d2, &t);
            VecNormalize(&d1);
            VecNormalize(&d2);
            VecCross(&c, &d1, SetVec48(&u, 0, 0x1000, 0));
            VecShlToV(&t, &c, 2);
            CopyVec48(&n1, &t);
            VecCross(&c, &d2, SetVec48(&u2, 0, 0x1000, 0));
            VecShlToV(&t, &c, 2);
            CopyVec48(&n2, &t);
        }
        {
            Plane p1;
            Plane p2;

            PlaneInit(&p1);
            PlaneInit(&p2);
            if (!D_800C8454) {
                D_800C8454 = 1;
            }
            if (!D_800C8458) {
                D_800C8458 = 1;
            }
            p1.m_n = (Vector3 *)&D_800CB850;
            PlaneSet(&p1, &n1, &f1);
            if (PlaneDistXZ(&p1, &p) <= 0) {
                p2.m_n = (Vector3 *)&D_800CB860;
                PlaneSet(&p2, &n2, &b1);
                r = PlaneDistXZ(&p2, &p) >= 0;
            }
        }
    }
    return r;
}

static inline void ZeroVec48(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

// The identity, row by row (the diagonal first, then the row's others and its translation)
static inline void IdentMat48(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][2] = 0x1000;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

// Each row of the identity set in turn: with the three 0x1000s first, local alloc gave the 0x1000
// the register the original keeps 0xCDCDCDCD in.
void TrafficCarReset(TrafficCar *o) {
    ZeroVec48(&o->m_pos);
    o->m_point = 0xCDCDCDCD;
    o->m_lane = 0xCDCDCDCD;
    IdentMat48(&o->m_mat);
    o->m_speed = 0xCDCDCDCD;
    o->m_dist = 0xCDCDCDCD;
    o->m_shift = 0xCDCDCDCD;
    o->m_stepEnd = 0xCDCDCDCD;
    o->m_stepStart = 0xCDCDCDCD;
    memset(o->m_stepTimes, 0xCD, 0x2C);
    o->m_step = 0xCDCD;
    o->m_script = 7;
    o->m_flags = 0;
    o->m_wave = 0;
    TrafficCarHide(o);
}

static inline void VecCopyL48(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

extern "C" {
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
}

static inline int Enter48(TrafficCar *o) {
    if (o->m_step == 3) {
        o->m_lane++;
        return 1;
    }
    return 1;
}

static inline void RotY48(MATRIX *r, int sn, int cs) {
    r->m[1][1] = 0x1000;
    r->m[0][1] = r->m[1][0] = 0;
    r->m[1][2] = r->m[2][1] = 0;
    r->t[0] = r->t[1] = r->t[2] = 0;
    // sn stored, then negated in place for m[2][0] after the cosine's stores: the original's
    // one register for sn and -sn (group D49)
    r->m[0][2] = sn;
    sn = -sn;
    r->m[2][2] = cs;
    r->m[0][0] = cs;
    r->m[2][0] = sn;
}

static inline void RotZ48(MATRIX *r, int sn, int cs) {
    r->m[2][2] = 0x1000;
    r->m[0][2] = r->m[2][0] = 0;
    r->m[1][2] = r->m[2][1] = 0;
    r->m[1][1] = cs;
    r->m[0][0] = cs;
    r->m[0][1] = -sn;
    r->m[1][0] = sn;
}

static inline void MulRot48(MATRIX *o, MATRIX *r, MATRIX *m) {
    MatMul(o, r, m);
    VecRotateGte((Vector3 *)r->t, (Vector3 *)m->t);
    VecAdd((Vector3 *)m->t, (Vector3 *)o->t);
    *o = *m;
}

// The same, giving m's translation a register of its own after the rotation and returning it, for
// TrafficCarUpdate's second product (group D46). A workaround: t pinned to the original's $s2 (group
// D49). Unpinned, it was the block's busiest call-crossing local and took $s0, which pushed the
// sine table and its + 2 to $s1 and $s2 (the original's $s0 and $s1); the pin also keeps the copy
// that CSE otherwise folds back into the frame address (an OPAQUE did that before).
static inline long *MulRot48a(MATRIX *o, MATRIX *r, MATRIX *m) {
    register long *t asm("$18");

    MatMul(o, r, m);
    VecRotateGte((Vector3 *)r->t, (Vector3 *)m->t);
    t = m->t;
    VecAdd((Vector3 *)t, (Vector3 *)o->t);
    *o = *m;
    return t;
}

// The same through m's translation given as mt
static inline void MulRot48m(MATRIX *o, MATRIX *r, MATRIX *m, long *mt) {
    MatMul(o, r, m);
    VecRotateGte((Vector3 *)r->t, (Vector3 *)mt);
    VecAdd((Vector3 *)mt, (Vector3 *)o->t);
    *o = *m;
}

static inline void SetT48(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

/* A car each frame: moved aside when asked (its script restarted, 1 or 2 by its lane), kept
 * while a racer is within reach, its script's steps stepped to now, its lights lit by the step
 * (the indicators blinking), its speed eased toward its lane's (braking lights it), then placed
 * on the track (changing lanes, a point on the next lane too, the position eased between them),
 * shaded by the ground under it, and its matrix built from the direction, tilted by the turn. */
// Matched in group D49 (24 aligned to 0): m.t pinned in MulRot48a, RotY48's sine negated in place,
// and the second rotation's sine and cosine block locals of their own. Before, group D46: m.t in
// a saved register and r.t computed at each use, as the original; &r through a local passed to
// both products (&m computed at each call, as the original) took it from 77; the next point read
// in a variable of its own, from 90.
void TrafficCarUpdate(TrafficCar *o, Traffic *g, Track *tr) {

    if (!(o->m_flags & 1)) {
        return;
    }
    {
        int now = gTimerGameTime;
        int i, pos, a, b, col;
        Vec4_48 p, d, e, q, s, x;
        MATRIX r, m;
        int z;
        int *tab;

        if (o->m_flags & 8) {
            o->m_flags &= ~8;
            if (o->m_lane - g->m_firstLane > 0) {
                TrafficCarStart(o, 1, 0x78000, 0, 0, g, tr);
            } else {
                TrafficCarStart(o, 2, 0x78000, 0, 0, g, tr);
            }
            {
                int nx =
                    *(int *)((u8 *)&gTrafficScriptNext + ((o->m_script * 11 + o->m_step) << 2));

                o->m_stepEnd = gTimerGameTime;
                o->m_step = nx;
            }
        }
        if (o->m_brakeLight) {
            o->m_brakeLight->m_flags &= ~2;
        }
        if (o->m_signal2) {
            o->m_signal2->m_flags &= ~2;
        }
        if (o->m_signal1) {
            o->m_signal1->m_flags &= ~2;
        }
        o->m_body->m_flags |= 2;
        for (i = 0; i < g->m_racerCount; i++) {
            int half = tr->m_lapLength >> 1;
            int dd = o->m_dist - g->m_racers[i]->m_bike->m_1B4.m_dist;

            while (half < dd) {
                dd -= tr->m_lapLength;
            }
            while (dd < -half) {
                dd += tr->m_lapLength;
            }

            if (dd < g->m_reachAhead && g->m_reachBehind < dd) {
                o->m_flags &= ~2;
            }
        }
        while (o->m_stepEnd < now) {
            int t;
            int ok;

            if (o->m_stepEnd == -1) {
                break;
            }
            if (!Enter48(o)) {
                break;
            }
            o->m_stepStart = now;
            t = o->m_stepTimes[o->m_step];
            o->m_stepEnd = t != -1 ? now + t : t;
            o->m_step = *(int *)((u8 *)&gTrafficScriptNext + ((o->m_script * 11 + o->m_step) << 2));
            if (o->m_step == 6 || o->m_step == 9) {
                o->m_lane--;
            }
        }
        switch ((u32)o->m_step) {
        case 0:
            o->m_flags &= ~4;
            break;
        case 8:
            if (o->m_brakeLight) {
                o->m_brakeLight->m_flags |= 2;
            }
            break;
        case 2:
        case 3:
        case 4:
            if (o->m_signal1) {
                o->m_signal1->m_flags |= 2;
            }
            break;
        case 10:
            if (o->m_brakeLight) {
                o->m_brakeLight->m_flags |= 2;
            }
        case 9:
            if (o->m_signal1) {
                o->m_signal1->m_flags |= 2;
            }
        case 5:
        case 6:
            if (o->m_signal2) {
                o->m_signal2->m_flags |= 2;
            }
            break;
        }
        if (now & 0x100) {
            if (o->m_signal2) {
                o->m_signal2->m_flags &= ~2;
            }
            if (o->m_signal1) {
                o->m_signal1->m_flags &= ~2;
            }
        }
        tab = &gTrafficLaneSpeed;
        if (o->m_step == 0) {
            int t = tab[o->m_lane - g->m_firstLane];
            int v = o->m_speed;
            int step = (g->m_dt * 0x7000) >> 12;

            if (t < v) {
                if (step < v - t) {
                    o->m_speed = v - step;
                    if (o->m_brakeLight) {
                        o->m_brakeLight->m_flags |= 2;
                    }
                } else {
                    o->m_speed = t;
                }
            } else if (step < t - v) {
                o->m_speed = v + step;
            } else {
                o->m_speed = t;
            }
        } else if (o->m_step == 10) {
            o->m_speed -= (g->m_dt * 0x1E000) >> 12;
            if (o->m_speed < 0) {
                o->m_speed = 0;
            }
        }
        pos = o->m_dist;
        pos += (o->m_speed * g->m_dt) >> 12;
        if (pos < 0) {
            pos += tr->m_lapLength;
        }
        if (tr->m_lapLength < pos) {
            pos -= tr->m_lapLength;
        }
        z = 0;
        TrackSeek(tr, o->m_dist, pos, (Vector3 *)&p, (Vector3 *)&d, &z, (int *)o, o->m_lane);
        o->m_dist = pos;
        switch (o->m_step) {
        case 3:
            o->m_shift = ((now - o->m_stepStart) << 12) / (o->m_stepEnd - o->m_stepStart);
            break;
        case 6:
        case 9:
            o->m_shift = ((o->m_stepEnd - now) << 12) / (o->m_stepEnd - o->m_stepStart);
            break;
        default:
            o->m_shift = 0;
            break;
        }
        CollPosMove(&o->m_coll, (Vector3 *)&p);
        switch ((u32)o->m_coll.m_face->m_surface & 7) {
        case 7:
            col = 0x6A797E;
            break;
        case 6:
            col = 0x346A7C;
            break;
        default:
            col = 0x808080;
            break;
        }
        o->m_body->m_color = col;
        if (o->m_signal1) {
            o->m_signal1->m_color = col;
        }
        if (o->m_signal2) {
            o->m_signal2->m_color = col;
        }
        if (o->m_brakeLight) {
            o->m_brakeLight->m_color = col;
        }
        a = 0;
        b = 0;
        if (o->m_shift) {
            int sn = gSinCosTable[(o->m_shift >> 1) & 0xFFF][0];

            a = (sn * 17) >> 11;
            b = (sn * 81) >> 12;
            if (o->m_step == 3) {
                a = -a;
                b = -b;
            }
            o->m_shift = (0x1000 - gSinCosTable[(o->m_shift >> 1) & 0xFFF][1]) >> 1;
            if (o->m_shift > 0x1000) {
                o->m_shift = 0x1000;
            } else if (o->m_shift < 0) {
                o->m_shift = 0;
            }
            TrackSeek(tr, o->m_dist, pos, (Vector3 *)&q, (Vector3 *)&s, &z, (int *)o,
                      o->m_lane + 1);
            VecSub((Vector3 *)&q, (Vector3 *)&p);
            VecMul((Vector3 *)&q, o->m_shift);
            VecShr((Vector3 *)&q, 12);
            VecAdd((Vector3 *)&p, (Vector3 *)&q);
        }
        o->m_mat.m[0][2] = d.vx;
        o->m_mat.m[1][2] = d.vy;
        o->m_mat.m[2][2] = d.vz;
        q.vx = d.vz;
        q.vy = 0;
        q.vz = -d.vx;
        VecNormalize((Vector3 *)&q);
        o->m_mat.m[0][0] = q.vx;
        o->m_mat.m[1][0] = q.vy;
        o->m_mat.m[2][0] = q.vz;
        VecCrossFix((Vector3 *)&x, (Vector3 *)&d, (Vector3 *)&q);
        VecNormalize((Vector3 *)&x);
        o->m_mat.m[0][1] = x.vx;
        o->m_mat.m[1][1] = x.vy;
        o->m_mat.m[2][1] = x.vz;
        SetT48(&o->m_mat, (Vector3 *)&p);
        VecCopyL48(&o->m_pos, (Vector3 *)&p);
        {
            Cobjet *f = o->m_body;
            Vector3 *v = &o->m_pos;

            f->m_matp->t[0] = v->vx;
            f->m_matp->t[1] = v->vy;
            f->m_matp->t[2] = v->vz;
        }
        if (b) {
            int cs = gSinCosTable[b & 0xFFF][1];
            int sn = gSinCosTable[b & 0xFFF][0];
            long *mt;

            // &r passed to each product, so each inline's r->t is its own expression and computed
            // at each rotation, as the original (one pr for both: GCSE kept r.t in a saved
            // register, one too many for m.t's); m.t in a register from the first VecAdd on, as
            // the original's $s2 (group D46, 26 to 24 aligned with cs read first below)
            RotY48(&r, sn, cs);
            mt = MulRot48a(&o->m_mat, &r, &m);
            {
                // Locals of their own, not the first rotation's cs and sn again (group D49, 13
                // to 0 aligned): with one pseudo for both rotations' cosines the two swapped
                // registers with the sines
                int c2 = gSinCosTable[a & 0xFFF][1];
                int s2 = gSinCosTable[a & 0xFFF][0];

                RotZ48(&r, s2, c2);
            }
            MulRot48m(&o->m_mat, &r, &m, mt);
        }
    }
}

void TrafficCarSpawn(TrafficCar *o, Traffic *q, int unused, int k, MotoBase *t, int a, int n,
                     TrafficCar **prev, int id, int b, Track *c) {
    int tab;
    int base;

    o->m_flags &= ~4;
    o->m_wave = b;
    base = t->m_1B4.m_pt1;
    o->m_lane = id;
    o->m_shift = 0;
    o->m_point = base;
    if (k >= 0 && (k < 3 || k == 5)) {
        o->m_speed = *(int *)((u8 *)&gTrafficLaneSpeed + ((id - q->m_firstLane) << 2));
    } else {
        o->m_speed = a;
    }
    tab = *(int *)((u8 *)&gTrafficScriptFirst + (k << 2));
    if (!n) {
        o->m_dist = t->m_1B4.m_dist + *(int *)((u8 *)&gTrafficScriptDist + ((k * 11 + tab) << 2)) +
                    q->m_spawnAt;
    } else {
        o->m_dist =
            prev[n - 1]->m_dist + *(int *)((u8 *)&gTrafficScriptDist + ((k * 11 + tab) << 2));
    }
    TrafficCarStart(o, k, t->m_10C, n, prev, q, c);
}

/* A car's script started: the time to each step by the distances and its speed (over the car
 * before it, prev[n - 1]), its first one from now; with prev, placed on the track and given a
 * random colour. */
void TrafficCarStart(TrafficCar *o, int k, int a, int n, TrafficCar **prev, Traffic *q, Track *c) {
    int now = gTimerGameTimeBox.m_00;
    int span;
    int i, j;
    int *t;

    o->m_step = *(int *)((u8 *)&gTrafficScriptFirst + (k << 2));
    o->m_script = k;
    o->m_flags |= 1;
    if (!n) {
        span = o->m_speed;
    } else {
        span = o->m_speed - prev[n - 1]->m_speed;
    }
    if (span <= 0) {
        span = 1;
    }
    i = o->m_step;
    j = *(int *)((u8 *)&gTrafficScriptNext + ((i << 2) + ((k * 11) << 2)));
    t = o->m_stepTimes;
    if (j != i) {
        int jj;
        do {
            jj = j;
            int d = *(int *)((u8 *)&gTrafficScriptDist + ((jj << 2) + ((k * 11) << 2))) -
                    *(int *)((u8 *)&gTrafficScriptDist + ((i << 2) + ((k * 11) << 2)));
            // the times' base read again: its copy in the preheader, as the original's
            int *u = o->m_stepTimes;
            j = *(int *)((u8 *)&gTrafficScriptNext + ((jj << 2) + ((k * 11) << 2)));
            *(int *)((u8 *)u + (i << 2)) = d * 1000 / span;
            i = jj;
        } while (j != jj);
    }
    *(int *)((u8 *)t + (j << 2)) = -1;
    o->m_stepStart = now;
    o->m_stepEnd = now + *(int *)((u8 *)t + (o->m_step << 2));
    if (prev) {
        Track *tr = c;
        Traffic *g = (Traffic *)q;
        int pos = o->m_dist;
        int z = 0;
        Vector3 v;
        MATRIX m;
        int col;

        if (pos < 0) {
            pos += tr->m_lapLength;
        }
        if (tr->m_lapLength < pos) {
            pos -= tr->m_lapLength;
        }
        TrackSeek(tr, pos, pos, &v, (Vector3 *)&m, &z, (int *)o, o->m_lane);
        o->m_coll.m_lastFace = (int)o->m_coll.m_face;
        o->m_coll.m_face = 0;
        VecCopyL48(&o->m_coll.m_pos, &v);
        g->m_seed = g->m_seed * 214013 + 2531011;
        col = ((g->m_seed >> 16) & 0x7FFF) % 3;
        o->m_body->m_palette = col;
        if (o->m_signal1) {
            o->m_signal1->m_palette = col;
        }
        if (o->m_signal2) {
            o->m_signal2->m_palette = col;
        }
        if (o->m_brakeLight) {
            o->m_brakeLight->m_palette = col;
        }
    }
    o->m_body->m_flags |= 2;
}

void TrafficCarHide(TrafficCar *o) {
    o->m_body->m_flags &= ~6;
    if (o->m_signal1) {
        o->m_signal1->m_flags &= ~6;
    }
    if (o->m_signal2) {
        o->m_signal2->m_flags &= ~6;
    }
    if (o->m_brakeLight) {
        o->m_brakeLight->m_flags &= ~6;
    }
}

void TrafficCarBrake(TrafficCar *o, int unused) {
    o->m_step = 10;
    o->m_stepTimes[10] = 1000;
    o->m_stepEnd = gTimerGameTime;
}

static inline RaceEntry *TrafficResetEntry(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

void TrafficReset(Traffic *g, Race *r) {
    if (g->m_enabled) {
        int n, i, k;
        RaceEntry *b, *first;

        g->m_seed = 0x12345678;
        n = 0;
        g->m_dt = 0;
        g->m_08 = 1;
        first = r->m_entries;
        g->m_pattern = 6;
        b = &r->m_entries[4];
        do {
            // The flags' bit 6 read unsigned (srl): this chunk's original has them as a u32
            if (((u32)b->m_flags >> 6) & 1) {
                n++;
            }
        } while (b-- != first);
        i = 0;
        k = 0;
        g->m_racerCount = n;
        g->m_wave = 1;
        if (n) {
            RaceEntry **p = g->m_racers;

            do {
                b = TrafficResetEntry(r, k++);
                if (((u32)b->m_flags >> 6) & 1) {
                    *p++ = b;
                    i++;
                }
            } while (i != g->m_racerCount);
        }
        for (i = 0; i < g->m_carCount; i++) {
            TrafficCarReset(&g->m_cars[i]);
        }
    }
}

/* The pool each frame: its cars marked, one of its racers picked at random and a pattern spawned
 * near it (behind it unless it's fast, or cars behind it are braking), the cars moved, those out
 * of every racer's reach freed. */
void TrafficUpdate(Traffic *g, Track *c) {
    if (g->m_enabled && gRace->m_race->m_1E08 != 2) {
        int i, k, keep;
        MotoBase *d;

        g->m_dt = (gTimerFrameMs << 12) / 1000;
        for (i = 0; i < g->m_carCount; i++) {
            g->m_cars[i].m_flags |= 2;
        }
        g->m_seed = g->m_seed * 214013 + 2531011;
        k = ((g->m_seed >> 16) & 0x7FFF) % g->m_racerCount;
        d = (MotoBase *)g->m_racers[k]->m_bike;
        keep = 0;
        if (d->m_10C <= gTrafficLaneSpeed || (g->m_racers[k]->m_flagBytes[0] >> 7)) {
            keep = 1;
        }
        for (i = 0; i < g->m_racerCount; i++) {
            if (TrafficBrakeBehind(g, g->m_racers[i], c) && k == i) {
                keep = 0;
            }
        }
        if (!d->m_1B4.m_sec1) {
            if (g->m_pattern == 6) {
                g->m_seed = g->m_seed * 214013 + 2531011;
                g->m_pattern = ((g->m_seed >> 16) & 0x7FFF) % 5;
            }
            if (TrafficSpawn(g, g->m_pattern, d, c, keep)) {
                g->m_pattern = 6;
            }
        }
        for (i = 0; i < g->m_carCount; i++) {
            TrafficCarUpdate(&g->m_cars[i], g, c);
        }
        for (i = 0; i < g->m_carCount; i++) {
            if ((g->m_cars[i].m_flags & 3) == 3) {
                g->m_cars[i].m_flags &= ~3;
                TrafficCarHide(&g->m_cars[i]);
            }
        }
    }
}

// A pattern's i-th car's script (the table by bytes, its row and column added first)
#define KIND48(k, i) (*(int *)((u8 *)&gTrafficPatternScripts + (((k) << 4) + ((i) << 2))))

int TrafficSpawn(Traffic *g, int k, MotoBase *t, Track *c, int side) {
    int r = 0;

    if (g->m_enabled) {
        int ok = TrafficFreeCount(g, k);
        int n = *(int *)((u8 *)&gTrafficPatternCars + (k << 2));

        if (ok >= 2) {
            int seed = t->m_10C;
            int x, y, base;

            if (side) {
                g->m_spawnAt = g->m_reachBehind + 0x3C000;
            } else {
                g->m_spawnAt = g->m_reachAhead - 0x3C000;
            }
            TrafficPatternSpan(g, k, &x, &y);
            base = t->m_1B4.m_dist + g->m_spawnAt;
            y += base;
            x += base;
            if (TrafficIsClear(g, x, y, c, g->m_gap, 1, 0, -1, -1)) {
                int v, i, span;
                TrafficCar *buf[4];
                int *delay;

                {
                    int d = *(int *)((u8 *)&gTrafficPatternLanes + (k << 2)) - 1;

                    span = g->m_laneCount - d;
                }
                delay = &gTrafficScriptSpeed;
                g->m_seed = (g->m_seed * 214013 + 2531011) ^ seed;
                v = abs(g->m_seed) % span + g->m_firstLane;
                for (i = 0; i < n; i++) {
                    TrafficCar *o = TrafficFreeCar(g, g);
                    u8 *ofs;

                    buf[i] = o;
                    ofs = (u8 *)&gTrafficScriptLane;
                    TrafficCarSpawn(o, g, k, KIND48(k, i), t, delay[KIND48(k, i)], i, buf,
                                    v + *(int *)(ofs + (KIND48(k, i) << 2)), g->m_wave, c);
                }
                g->m_wave++;
                r = 1;
            }
        }
    }
    return r;
}

/* Was chunk_49: the cars and the racers, which reads the tables below
 * (docs/matching/issue-50-langimg-chunk49.md) */

// a - b into out; declared returning nothing (as returning out, TrafficCollide's registers differ)
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");

extern "C" {
// How many cars per pattern (gTrafficPatternCars). Declared const, so the loop reads it once, and
// with a size of 8 bytes or less, so GCC takes it for -G8 small data and adds the index
// before loading the table's address, as the original does (the address is still lui/addiu).
extern const int gTrafficPatternCarsK[2] asm("gTrafficPatternCars");
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
// chunk_38's (on its own view of the entry): a bike pushed from at by push
void func_80062828(RaceEntry *w, Vector3 *at, Vector3 *push, MotoBase *other);
}

/* A free car picked at random (the C library's rand), the next free one from there. */
TrafficCar *TrafficFreeCar(Traffic *p, Traffic *r) {
    int n;
    int start;
    int i;
    TrafficCar *b;

    r->m_seed = r->m_seed * 214013 + 2531011;
    start = (r->m_seed >> 16) & 0x7FFF;
    start = start % p->m_carCount;
    n = p->m_carCount;
    b = p->m_cars;
    i = start;
    do {
        if ((&b[i])->m_flags & 1) {
            i++;
            if (i == n) {
                i = 0;
            }
        } else {
            return &b[i];
        }
    } while (start != i);
    return 0;
}

/* How many cars are free. */
int TrafficFreeCount(Traffic *p, int unused) {
    int i;
    int n = 0;

    for (i = 0; i < p->m_carCount; i++) {
        if (p->m_cars[i].m_flags & 1) {
            continue;
        }
        n++;
    }
    return n;
}

/* Each car in use ahead of w along the track: its velocity passed to func_80063C60 (the AI's
 * steering around what's ahead). */
void TrafficAvoid(Traffic *p, MotoBase *w, Track *t) {
    int i;

    for (i = 0; i < p->m_carCount; i++) {
        TrafficCar *e = &p->m_cars[i];

        if (e->m_flags & 1) {
            int d = e->m_dist + e->m_maxZ * 2 - w->m_1B4.m_dist;

            if (d < 0) {
                d += t->m_lapLength;
            }
            if (d >= t->m_lapLength) {
                d -= t->m_lapLength;
            }
            if (d > 0) {
                int speed = 0x14000;
                Vector3 v;
                short *m = e->m_mat.m[0];
                int k = e->m_speed;

                v.vx = m[2];
                v.vy = m[5];
                v.vz = m[8];
                VecMul(&v, k);
                VecShr(&v, 12);
                func_80063C60(w, (int *)&e->m_pos, (u8 *)&v, k, speed, 0, d);
            }
        }
    }
}

// Where ref's point is, by m
static inline void Place49(MATRIX *m, u8 *ref, Vector3 *v) {
    VecRotate(m, (Vector3 *)(ref + 8), v);
    VecAdd(v, (Vector3 *)m->t);
}

// Each car in use near w: within its box, w is pushed away; ahead within reach, w's 0x490 set to 8.
void TrafficCollide(Traffic *p, RaceEntry *w) {
    int lim = 0x19000;
    int i;

    for (i = 0; i < p->m_carCount; i++) {
        TrafficCar *e = &p->m_cars[i];

        if (e->m_flags & 1) {
            u8 *ref = (u8 *)((Model *)CobjetGetModel(e->m_body))->m_mesh;
            Vector3 pos, d1, d2;
            MATRIX mat;
            Vector3 v, dir;
            MATRIX *em;
            MotoBase *m;
            int dist;

            pos.vx = e->m_mat.t[0];
            pos.vy = e->m_mat.t[1];
            pos.vz = e->m_mat.t[2];
            m = w->m_bike;
            VecSubToV(&d1, &m->m_pos, &pos);
            VecSubToV(&d2, &m->m_pos, &pos);
            dist = VecLength(&d2);
            if (dist < lim) {
                mat = e->m_mat;
                MatInvert(&mat);
                VecRotate(&mat, &m->m_pos, &d2);
                VecAdd(&d2, (Vector3 *)mat.t);
                em = &e->m_mat;
                Place49(em, ref, &v);
                if (!m->m_59) {
                    int hi = 0x400;
                    int lo = 0x400;
                    int ahead, c, lim2;

                    switch (e->m_step) {
                    case 3:
                        hi = 0x3000;
                        lo = -0x1000;
                        break;
                    case 6:
                        hi = -0x1000;
                        lo = 0x3000;
                        break;
                    }
                    ahead = m->m_10C - e->m_speed;
                    c = ahead * 25 / 30 - e->m_minZ;
                    lim2 = c < -e->m_minZ ? -e->m_minZ : c > 0x19000 ? 0x19000 : c;
                    if (ahead > 0 && d2.vz >= -lim2 && d2.vz <= e->m_maxZ &&
                        d2.vx <= e->m_maxX + lo && d2.vx >= e->m_minX - hi) {
                        ((MotoAi *)m)->m_490 = 8; // an AI bike (m_59 clear)
                    }
                }
                if (d2.vx <= e->m_maxX && d2.vx >= e->m_minX && d2.vz <= e->m_maxZ &&
                    d2.vz >= e->m_minZ) {
                    dir.vx = em->m[0][2];
                    dir.vy = em->m[1][2];
                    dir.vz = em->m[2][2];
                    VecMul(&dir, e->m_speed);
                    VecShr(&dir, 12);
                    MulDiv64(d1.vx, 0x1000, dist);
                    MulDiv64(d1.vy, 0x1000, dist);
                    MulDiv64(d1.vz, 0x1000, dist);
                    VecAdd(&dir, &d1);
                    if (!w->m_189) {
                        func_80062828(w, &pos, &dir, 0);
                    }
                }
            }
        }
    }
}

#define TAB49(t, i) (*(int *)((u8 *)&(t) + ((i) << 2)))

/* A kind's lowest and highest distance along the track, over its sections' points (the
 * sections' count read once: see its declaration; *lo's constant set before the first
 * section's read, which comes before the store) */
void TrafficPatternSpan(Traffic *g, int k, int *lo, int *hi) {
    int *ids;
    int s;
    int base;
    int i;
    int j;

    int m = 0x7FFFFFFF;
    ids = (int *)((u8 *)&gTrafficPatternScripts + (k << 4));
    s = ids[0];
    *lo = m;
    j = TAB49(gTrafficScriptFirst, s);
    base = TAB49(gTrafficScriptDist, s * 11 + j);
    *hi = 0x80000000;
    if (*hi < base) {
        *hi = base;
    }
    if (base < *lo) {
        *lo = base;
    }
    for (i = 1; i < gTrafficPatternCarsK[k]; i++) {
        int nx, w;

        s = *++ids;
        j = TAB49(gTrafficScriptFirst, s);
        nx = *(int *)((u8 *)&gTrafficScriptNext + ((j << 2) + (s * 11 << 2)));
        do {
            w = base + *(int *)((u8 *)&gTrafficScriptDist + ((j << 2) + (s * 11 << 2)));
            if (*hi < w) {
                *hi = w;
            }
            if (w < *lo) {
                *lo = w;
            }
            j = nx;
            nx = *(int *)((u8 *)&gTrafficScriptNext + ((j << 2) + (s * 11 << 2)));
        } while (j != nx);
        w += 0x19000;
        if (*hi < w) {
            *hi = w;
        }
    }
}

// Whether the stretch from lo - m to hi + m is free of the pool's cars
// (but skip, those of wave skipv and, unless lane is -1, of other lanes)
// and, with racers, of the racers within 0x32000
// Each wrap written out on a variable set twice (a = lo - m; a -= e->m_dist;), so loop.c leaves the
// sums in the loop; the length read again at each use, so it hoists those reads to a copy of the
// first (the original's len in $t2 and $t0) and the cars' count with them.
/* Whether the track from lo - m to hi + m is clear (distances wrapped around the lap's length) of
 * the pool's cars but skip, and with racers of every racer within 0x32000; 1 if so. */
int TrafficIsClear(Traffic *p, int lo, int hi, Track *t, int m, int racers, TrafficCar *skip,
                   int skipv, int kind) {
    int half = t->m_lapLength >> 1;
    int i;

    for (i = 0; i < p->m_carCount; i++) {
        TrafficCar *e = &p->m_cars[i];

        if (e != skip && e->m_wave != skipv && (kind == -1 || e->m_lane == kind) &&
            (e->m_flags & 1)) {
            int a = lo - m;
            int b;

            a -= e->m_dist;
            if (half < a) {
                a -= t->m_lapLength;
            }
            if (a < -half) {
                a += t->m_lapLength;
            }
            b = hi + m;
            b -= e->m_dist;
            if (half < b) {
                b -= t->m_lapLength;
            }
            if (b < -half) {
                b += t->m_lapLength;
            }

            if (a < 0 && b > 0) {
                return 0;
            }
        }
    }
    if (racers) {
        for (i = 0; i < p->m_racerCount; i++) {
            int pos = p->m_racers[i]->m_bike->m_1B4.m_dist;
            int a = lo - pos - 0x32000;
            int b;

            if (half < a) {
                a -= t->m_lapLength;
            }
            if (a < -half) {
                a += t->m_lapLength;
            }
            b = hi - pos + 0x32000;
            if (half < b) {
                b -= t->m_lapLength;
            }
            if (b < -half) {
                b += t->m_lapLength;
            }

            if (b > 0 && a < 0) {
                return 0;
            }
        }
    }
    return 1;
}

// The point l is at on its section into v, and its direction (scaled by row k's byte) into d,
// added to v
static inline void Dir49(Track *t, RacePos *l, Vector3 *v, Vector3 *d, int k) {
    // The section as an int sum, the scaled index first: the original adds the table's base to
    // the index's register (&t->m_28[...] adds it the other way and moves five registers)
    TrackGateList *sec = (TrackGateList *)(l->m_sec1 * 20 + (int)t->m_lists);
    int j = l->m_pt1;
    {
        int x = sec->m_gates[j].m_pos.vx;
        int y = sec->m_gates[j].m_pos.vy;
        int z = sec->m_gates[j].m_pos.vz;

        v->vx = x;
        v->vy = y;
        v->vz = z;
    }
    d->vx = gSinCosTable[(sec->m_gates[j].m_heading - 0x400) & 0xFFF][1];
    d->vy = 0;
    d->vz = gSinCosTable[(sec->m_gates[j].m_heading - 0x400) & 0xFFF][0];
    VecMul(d, sec->m_lines[k][j].m_offset << 9);
    VecShr(d, 12);
    VecAdd(v, d);
}

/* The car nearest ahead of w moved aside (flags 8, once: 4) when it's cruising, has room around it,
 * w is nearer its lane than any other and it's within m_nearest (w's button 0x100, chunk_38). */
void TrafficMakeWay(Traffic *p, RaceEntry *w, Track *t) {
    int best;
    TrafficCar *e;

    if (p->m_enabled && (e = TrafficNearestAhead(p, &best, w, t)) && !e->m_step &&
        !(e->m_flags & 4) && TrafficIsClear(p, e->m_dist, e->m_dist, t, 0x1E000, 0, e, -1, -1)) {
        MotoBase *m = w->m_bike;
        RacePos *l = &m->m_1B4;
        Vector3 *pos = &m->m_pos;
        Vector3 v, d;
        Vector3 *pd;
        int len;
        int i;

        Dir49(t, l, &v, &d, e->m_lane);
        pd = &d;
        VecSubToV(pd, &v, (Vector3 *)pos);
        len = VecLength(pd);
        for (i = 0; i < p->m_laneCount; i++) {
            if (i == e->m_lane) {
                continue;
            }
            Dir49(t, l, &v, &d, p->m_firstLane + i);
            {
                // Its own pointer, set once in the loop: hoisted into pd's $s0 while the
                // direction's &d stay sp + 0x38 (pd itself set here, set twice, stayed in the loop)
                Vector3 *q = &d;

                VecSubToV(q, &v, (Vector3 *)pos);
                if (VecLength(q) < len) {
                    break;
                }
            }
        }
        if (i == p->m_laneCount && best < p->m_nearest) {
            e->m_flags |= 0xC;
        }
    }
}

/* The car in use nearest ahead of w along the track, its distance in *best. */
TrafficCar *TrafficNearestAhead(Traffic *p, int *best, RaceEntry *w, Track *t) {
    int i;
    TrafficCar *r = 0;
    int len;

    *best = 0x7FFFFFFF;
    len = t->m_lapLength;
    for (i = 0; i < p->m_carCount; i++) {
        TrafficCar *e = &p->m_cars[i];

        if (e->m_flags & 1) {
            int d = e->m_dist;

            d -= w->m_bike->m_1B4.m_dist;

            if (d < 0) {
                d += len;
            }
            if (d < *best) {
                r = e;
                *best = d;
            }
        }
    }
    return r;
}

int TrafficBrakeBehind(Traffic *g, RaceEntry *b, Track *c) {
    MotoBase *m = b->m_bike;
    int ok = 0;
    int i, n, len, pos;
    s8 ids[24];
    int w[20];
    int d[20];

    if (b->m_189 || m->m_10C <= 0x1DFFF) {
        ok = 1;
    }
    if (!ok) {
        return 0;
    }
    len = c->m_lapLength;
    pos = m->m_1B4.m_dist;
    n = 0;
    {
        TrafficCar *e = g->m_cars;

        for (i = 0; i < g->m_carCount; i++, e++) {
            if (!(e->m_flags & 1)) {
                continue;
            }
            {
                int k = MulDiv64(e->m_speed, e->m_speed, 0x1E000) << 1;
                int t = pos - e->m_dist;

                if (t < 0) {
                    t += len;
                }
                if (t < k + 0xFA000) {
                    ids[n] = i;
                    w[n] = k;
                    d[n] = t;
                    n++;
                }
            }
        }
    }
    {
        int a;

        for (a = 0; a < n - 1; a++) {
            for (i = a + 1; i < n; i++) {
                if (d[a] > d[i]) {
                    int t = d[i];
                    s8 y = ids[i];
                    int z = w[i];

                    ids[i] = ids[a];
                    w[i] = w[a];
                    d[i] = d[a];
                    ids[a] = y;
                    w[a] = z;
                    d[a] = t;
                }
            }
        }
    }
    {
        int k = 0x7000;

        for (i = 0; i < n; k += 0xA000, i++) {
            if (w[i] >= d[i] - k) {
                TrafficCarBrake(&g->m_cars[ids[i]], 0);
            }
        }
    }
    return n >= 4;
}

/* The AI's tables, this file's .data (0x800C8454): defined under second names, as the
 * functions read them through the one-int declarations above */
int D_800C8454 = 0;
int D_800C8458 = 0;
int gTrafficPatternCarsDef[5] __asm__("gTrafficPatternCars") = {1, 1, 1, 2, 2};
int gTrafficPatternLanesDef[5] __asm__("gTrafficPatternLanes") = {1, 2, 2, 2, 2};
int gTrafficScriptLaneDef[6] __asm__("gTrafficScriptLane") = {0, 1, 0, 0, 0, 1};
int gTrafficPatternScriptsDef[20] __asm__("gTrafficPatternScripts") = {
    0x0,    0xFFFF, 0xFFFF, 0xFFFF, 0x1,    0xFFFF, 0xFFFF, 0xFFFF, 0x2,    0xFFFF,
    0xFFFF, 0xFFFF, 0x0,    0x3,    0xFFFF, 0xFFFF, 0x0,    0x4,    0xFFFF, 0xFFFF};
int gTrafficScriptFirstDef[6] __asm__("gTrafficScriptFirst") = {0, 1, 1, 1, 8, 1};
int gTrafficScriptNextDef[66] __asm__("gTrafficScriptNext") = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 6, 0, 0, 0, 0, 0,
    0, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 3, 4, 5, 6, 0, 0, 0, 0, 0,
    0, 8, 3, 4, 5, 6, 0, 0, 2, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0};
int gTrafficScriptDistDef[66] __asm__("gTrafficScriptDist") = {
    0x0,     0x0,      0x0,      0x0,     0x0,     0x0,     0x0,     0x0, 0x0,      0x0,     0x0,
    0x96000, 0x0,      0x0,      0x0,     0x0,     0x32000, 0x64000, 0x0, 0x0,      0x0,     0x0,
    0x96000, 0x0,      0x32000,  0x64000, 0x0,     0x0,     0x0,     0x0, 0x0,      0x0,     0x0,
    0x2D000, -0x37000, -0x2D000, -0xF000, -0x5000, 0x5000,  0x23000, 0x0, 0x0,      0x0,     0x0,
    0x2D000, -0x4B000, -0x28000, -0xF000, -0x5000, 0x5000,  0x23000, 0x0, -0x2D000, 0x0,     0x0,
    0x64000, 0x0,      0x0,      0x0,     0x0,     0x0,     0x0,     0x0, 0x0,      0x32000, 0x0};
int gTrafficScriptSpeedDef[6] __asm__("gTrafficScriptSpeed") = {0x0,     0x28000, 0x1E000,
                                                                0x28000, 0x28000, 0x28000};
int gTrafficLaneSpeedDef[4] __asm__("gTrafficLaneSpeed") = {0x1E000, 0x28000, 0x0, 0x0};

/* This file's .sbss (0x800CB850; docs/data_map.md, ".bss"): two normals of
 * 16 bytes (a Vector3 and a word), each on 8, under names of their own (the
 * code reads them through its int declarations above). */
extern "C" {
int D_800CB850_def[4] __asm__("D_800CB850");
int D_800CB860_def[4] __asm__("D_800CB860");
}
