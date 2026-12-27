#include "common.h"
#include "psyq.h"
#include "mulshift.h"
#include "gte.h"
#include "langimg/ui.h"
#include "langimg/anim.h"
#include "langimg/backdrop.h"
#include "langimg/vecmath.h"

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

#ifdef NON_MATCHING
// Group D71b (236 -> 189): the counter ranked above the second loop's pointers, which then take
// the original's $s1-$s7 (ea $s7), reload $t9 and $s0; the flags pointer split per loop. Left:
// w spilled where the original has it in $fp (a giv of ed's, uw and both flags pointers rank
// above it; the original makes two givs for ed, ours three), and n in $a3 (the original's spills
// to 0x38).
// Registers and spills (236 aligned, 586 built for 577; group D71): t pinned to the original's
// $t6, so the index takes $t7, 0x1000 - t $t8 and the eight pointers of each loop $s1-$s7 as
// the original's, with $s0 left to reload; the frame is the original's 0x68. Left: the original
// keeps w in $fp and spills the loop counter, which ours keeps in $fp (w, 16 references over the
// whole function, ranks below it); and reload uses $s7 where the original's ea is (ours has ea
// in $t9). The shape is PoseBlend's with four sources: the first source of each pair (q, r) is
// the interpolation's MAC, its fields in the variables the result comes back in.
/* Four poses blended into d by t and w (12 bits): p and q by t, r and s by t,
 * then the two by w (p weighs t * w, q (1 - t) * w, r (1 - t) * (1 - w), s
 * t * (1 - w)); angles through the GTE's interpolation, positions with
 * MULSHIFT. */
void PoseBlend4(Pose *d, int t0, int w, Pose *p, Pose *q, Pose *r, Pose *s) {
    // Pinned to the original's $t6 (group D71): as a pseudo t (30 references over the whole
    // function) ranks after the index and every pointer and takes $fp, the index $t6
    register int t asm("$14") = t0;
    int m, n, i, k, c;
    int da, db, dc, dd;
    int ut = 0x1000 - t;
    int uw = 0x1000 - w;
    PoseAngles *pd, *pa, *pb, *pc, *pe;
    s8 *ia, *ib, *ic, *ie, *f;
    PoseAngles z[2]; // only the first used
    PosePosition e;
    int k2;

    m = q->m_count << 24;
    do {
        k = d->m_count << 24;
    } while (0);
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
    i = 0;
    // The counter's set and the first loop's step in do { } while (0)s (group D71b): 17
    // references, c ranks just above the second loop's pointers and takes $t9 (reload's, as the
    // original's, so c spills to 0x18); the pointers then take $s0 and $s1-$s7 as the original's
    do {
        c = n;
    } while (0);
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
    do {
        PoseAngles *sa, *sb, *sc, *se;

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
        if (dc) {
            sc = pc++;
        } else {
            sc = z;
            if (ic && *ic == i) {
                sc = pc++;
                ic++;
            }
        }
        if (dd) {
            se = pe++;
        } else {
            se = z;
            if (ie && *ie == i) {
                se = pe++;
                ie++;
            }
        }
        k2 = *f++;
        if (k2 & 1) {
            int x, y, v, cx, cy, cz;
            {
                PoseAngles qb = *(PoseAngles *)sb;
                PoseAngles qa = *(PoseAngles *)sa;

                x = qb.m_x;
                do {
                    y = qb.m_y;
                } while (0);
                v = qb.m_z;
                GTE_MTC2(t, 8);
                GTE_MTC2(x, 25);
                GTE_MTC2(y, 26);
                GTE_MTC2(v, 27);
                GTE_MTC2(qa.m_x - x, 9);
                do {
                    GTE_MTC2(qa.m_y - y, 10);
                } while (0);
                GTE_MTC2(qa.m_z - v, 11);
                GTE_GPL();
            }
            {
                PoseAngles qc = *(PoseAngles *)sc;
                PoseAngles qe = *(PoseAngles *)se;

                cx = qc.m_x;
                cz = qc.m_z;
                cy = qc.m_y;
                GTE_MFC2(x, 9);
                GTE_MFC2(y, 10);
                GTE_MFC2(v, 11);
                GTE_MTC2(t, 8);
                GTE_MTC2(cx, 25);
                GTE_MTC2(cy, 26);
                GTE_MTC2(cz, 27);
                GTE_MTC2(qe.m_x - cx, 9);
                GTE_MTC2(qe.m_y - cy, 10);
                GTE_MTC2(qe.m_z - cz, 11);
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
        do {
            c--;
        } while (0);
    } while (c);
    {
        PosePosition *ea = p->m_positions;
        PosePosition *ed = d->m_positions;
        PosePosition *eb = q->m_positions;
        PosePosition *ec = r->m_positions;
        PosePosition *ee = s->m_positions;
        s8 *ja = p->m_posIds;
        s8 *jb = q->m_posIds;
        s8 *jc = r->m_posIds;
        s8 *je = s->m_posIds;
        // The second loop's flags pointer a variable of its own (group D71b): one f for both
        // loops (14 references) ranked above w and took $fp
        s8 *fl = d->m_flags;

        i = 0;
        c = n;
        e.m_x = 0;
        e.m_y = 0;
        e.m_z = 0;
        do {
            PosePosition *sa, *sb, *sc, *se;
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
            if (dc) {
                sc = ec++;
            } else {
                sc = &e;
                if (jc && *jc == i) {
                    sc = ec++;
                    jc++;
                }
            }
            if (dd) {
                se = ee++;
            } else {
                se = &e;
                if (je && *je == i) {
                    se = ee++;
                    je++;
                }
            }
            g = *fl++;
            if (g & 1) {
                if (g & 4) {
                    // Indexed, not stepped: loop.c's givs for the address (the original's two
                    // spilled steps, 0x30 and 0x38) rank below w, where a stepped ed took $fp
                    ed[i].m_x =
                        MULSHIFT(MULSHIFT((int)sa->m_x, t, 12) + MULSHIFT((int)sb->m_x, ut, 12), w,
                                 12) +
                        MULSHIFT(MULSHIFT((int)sc->m_x, ut, 12) + MULSHIFT((int)se->m_x, t, 12), uw,
                                 12);
                    ed[i].m_y =
                        MULSHIFT(MULSHIFT((int)sa->m_y, t, 12) + MULSHIFT((int)sb->m_y, ut, 12), w,
                                 12) +
                        MULSHIFT(MULSHIFT((int)sc->m_y, ut, 12) + MULSHIFT((int)se->m_y, t, 12), uw,
                                 12);
                    ed[i].m_z =
                        MULSHIFT(MULSHIFT((int)sa->m_z, t, 12) + MULSHIFT((int)sb->m_z, ut, 12), w,
                                 12) +
                        MULSHIFT(MULSHIFT((int)sc->m_z, ut, 12) + MULSHIFT((int)se->m_z, t, 12), uw,
                                 12);
                }
            }
            i++;
        } while (--c);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_64", PoseBlend4);
#endif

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

static inline void ZeroVec64(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void CopyVec64(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The backdrop's matrix: no rotation, its position seen from the camera scaled
 * by its factors, then moved back by the camera's position. */
void BackdropMatrix(Backdrop *o, MATRIX *m) {
    Vector3 c;
    Vector3 v;
    int x, y, z;

    ZeroVec64(&c);
    if (gCamera) {
        CopyVec64(&c, &gCamera->m_pos);
    }
    x = c.vx - o->m_posX;
    y = c.vy - o->m_posY;
    z = c.vz - o->m_posZ;
    x = MULSHIFT(x, o->m_1C, 12);
    y = MULSHIFT(y, o->m_20, 12);
    z = MULSHIFT(z, o->m_1C, 12);
    v.vx = x * o->m_24 / o->m_04;
    v.vy = y * o->m_24 / o->m_08;
    v.vz = z * o->m_24 / o->m_04;
    VecAdd(&v, &c);
    {
        int tx = v.vx;
        int ty = v.vy;
        int tz = v.vz;

        IdentMat64(m);
        m->t[0] = tx;
        m->t[1] = ty;
        m->t[2] = tz;
    }
}

// The polygon a of n points clipped against a plane (each point's distance to it
// in m_10's high half) into b: the new count (hand-written, config/langimg/handwritten.txt)
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_64", ClipPolygonPlane);

// Matched from 118 off aligned. What it took: each packet loop's loaded values as block
// locals set once (three per group, each dying once, so local alloc gives them $v0, $v1, $a0
// and the packet's copy rr $a1, ahead of the loop's givs), rr = pk where the original copies
// it, the fields stored through ((GT3_64 *)pk)-> and the texture's as uv0, uv1, uv2, tpage,
// clut (which gives loop.c's address givs the original's three pointers), ADD_PRIM_E (no
// do { } while (0) to weigh rr's uses) and the entry's index set at the top of each body (so
// its addiu is hoisted before the length's constant); the face's last two colours in block
// locals; the plane loop's own counter j and its own swap pointer s; the first point's
// address read in both lwc2s (*pts), so reload loads it once into $s7 as the original's.
// A clipped vertex, 20 bytes: the view-space point (the screen position at 0 once projected)
struct Clip64 {
    int m_00, m_04, m_08;
    int m_color; // the colour
    union {
        int w;
        struct {
            u16 uv;
            short d; // the distance to the plane clipped against
        } h;
    } m_10;
};
// The packets: a 3-byte link and a length, then words
struct GT3_64 {
    u8 m_00[3];
    u8 len;
    int c0, xy0;
    u16 uv0, clut;
    int c1, xy1;
    u16 uv1, tpage;
    int c2, xy2;
    u16 uv2, pad;
};
struct FT3_64 {
    u8 m_00[3];
    u8 len;
    int c0, xy0;
    u16 uv0, clut;
    int xy1;
    u16 uv1, tpage;
    int xy2;
    u16 uv2, pad;
};
struct G3_64 {
    u8 m_00[3];
    u8 len;
    int c0, xy0, c1, xy1, c2, xy2;
};
struct F3_64 {
    u8 m_00[3];
    u8 len;
    int c0, xy0, xy1, xy2;
};

extern "C" {
int ClipPolygonPlane(Clip64 *a, Clip64 *b, int n);
}

// The colour matrix times IR, nothing added (mvmva 1, 2, 3, 3, 0), without the nops
#define GTE_MVMVA_CIR_B() __asm__ volatile(".word 0x4A4DE012")

/* A face drawn: its points transformed, clipped against the four planes in the scratchpad
   at 0x1F800010 (dropped if all are out), projected and drawn as a fan of triangles. */
void BackdropDrawFace(void *o, BackdropFace *f) {
    Clip64 a[9];
    Clip64 b[9];
    Clip64 *v, *w, *t;
    int **pts = (int **)0x1F800000;
    u32 fl;
    int n, k, gour, x, y, cnt, i, d;
    int *pl;
    int xy;
    u8 *pk;
    int abr, tp, cl;
    u_long *ot0;
    int e;

    fl = f->m_flags;
    n = ((fl >> 27) & 3) + 1;
    k = n;
    v = a;
    GTE_LWC2(0, 0, *pts);
    GTE_LWC2(1, 4, *pts);
    do {
        GTE_MVMVA_LV0TR();
        k--;
        pts++;
        if (k) {
            int *q = *pts;
            x = q[0];
            y = q[1];
        }
        GTE_SWC2(9, 0, v);
        GTE_SWC2(10, 4, v);
        GTE_SWC2(11, 8, v);
        GTE_MTC2(x, 0);
        GTE_MTC2(y, 1);
        v++;
    } while (k);

    a[0].m_10.h.uv = f->m_uv0;
    a[1].m_10.h.uv = f->m_uv1;
    a[2].m_10.h.uv = f->m_uv2;
    a[3].m_10.h.uv = f->m_uv3;
    gour = fl & 4;
    if (gour) {
        int *c = (int *)f->m_color;
        int c0 = c[0];
        int c1 = c[1];
        a[0].m_color = c0 & 0xF7FFFFFF;
        a[1].m_color = c1 & 0xF7FFFFFF;
        {
            int c2 = c[2];
            int c3 = c[3];
            a[2].m_color = c2 & 0xF7FFFFFF;
            a[3].m_color = c3 & 0xF7FFFFFF;
        }
    } else {
        int c = f->m_color & 0xF7FFFFFF;
        a[0].m_color = c;
        a[1].m_color = c;
        a[2].m_color = c;
        a[3].m_color = c;
    }

    v = a;
    w = b;
    i = 4;
    pl = (int *)0x1F800010;
    do {
        int b;
        y = pl[0];
        b = pl[1];
        GTE_CTC2(y, 16);
        GTE_CTC2(b, 17);
        int j = n;
        cnt = 0;
        t = v;
        do {
            GTE_LWC2(9, 0, t);
            GTE_LWC2(10, 4, t);
            GTE_LWC2(11, 8, t);
            j--;
            t++;
            GTE_MVMVA_CIR_B();
            GTE_MFC2(d, 25);
            t[-1].m_10.h.d = d;
            if (d < 0) {
                cnt++;
            }
        } while (j);
        if (!cnt) {
            return;
        }
        if (cnt != n) {
            n = ClipPolygonPlane(v, w, n);
            if (!n) {
                return;
            }
            Clip64 *s = v;
            v = w;
            w = s;
        }
        pl += 2;
    } while (--i);

    w = v;
    i = n;
    xy = (u16)v->m_00 + (v->m_04 << 16);
    do {
        GTE_MTC2(xy, 0);
        GTE_LWC2(1, 8, w);
        GTE_RTPS();
        i--;
        xy = (u16)w[1].m_00 + (w[1].m_04 << 16);
        GTE_SWC2(14, 0, w);
        w++;
    } while (i);

    w = v;
    v++;
    n -= 2;
    abr = (int)(fl << 19) >> 30;
    pk = gPacketNext;
    tp = f->m_tpage;
    cl = f->m_clut;
    ot0 = gOt;
    if (fl & 1) {
        if (gour) {
            do {
                u8 *rr;
                e = abr + 0x8BE;
                do {
                    ((GT3_64 *)pk)->len = 9;
                } while (0);
                {
                    int e0 = w->m_color;
                    int e1 = v[0].m_color;
                    int e2 = v[1].m_color;
                    ((GT3_64 *)pk)->c0 = e0;
                    ((GT3_64 *)pk)->c1 = e1;
                    ((GT3_64 *)pk)->c2 = e2;
                }
                {
                    int e0 = w->m_00;
                    int e1 = v[0].m_00;
                    int e2 = v[1].m_00;
                    ((GT3_64 *)pk)->xy0 = e0;
                    ((GT3_64 *)pk)->xy1 = e1;
                    ((GT3_64 *)pk)->xy2 = e2;
                }
                {
                    int e0 = w->m_10.w;
                    int e1 = v[0].m_10.w;
                    int e2 = v[1].m_10.w;
                    rr = pk;
                    ((GT3_64 *)pk)->uv0 = e0;
                    ((GT3_64 *)pk)->uv1 = e1;
                    ((GT3_64 *)pk)->uv2 = e2;
                }
                ((GT3_64 *)pk)->tpage = tp;
                ((GT3_64 *)pk)->clut = cl;
                pk += sizeof(GT3_64);
                ADD_PRIM_E(&ot0[e], rr);
                v++;
            } while (--n);
        } else {
            do {
                u8 *rr;
                e = abr + 0x8BE;
                ((FT3_64 *)pk)->len = 7;
                ((FT3_64 *)pk)->c0 = w->m_color;
                {
                    int e0 = w->m_00;
                    int e1 = v[0].m_00;
                    int e2 = v[1].m_00;
                    ((FT3_64 *)pk)->xy0 = e0;
                    ((FT3_64 *)pk)->xy1 = e1;
                    ((FT3_64 *)pk)->xy2 = e2;
                }
                {
                    int e0 = w->m_10.w;
                    int e1 = v[0].m_10.w;
                    int e2 = v[1].m_10.w;
                    rr = pk;
                    ((FT3_64 *)pk)->uv0 = e0;
                    ((FT3_64 *)pk)->uv1 = e1;
                    ((FT3_64 *)pk)->uv2 = e2;
                }
                ((FT3_64 *)pk)->tpage = tp;
                ((FT3_64 *)pk)->clut = cl;
                pk += sizeof(FT3_64);
                ADD_PRIM_E(&ot0[e], rr);
                v++;
            } while (--n);
        }
    } else {
        if (gour) {
            do {
                u8 *rr;
                e = abr + 0x8BE;
                ((G3_64 *)pk)->len = 6;
                {
                    int e0 = w->m_color;
                    int e1 = v[0].m_color;
                    int e2 = v[1].m_color;
                    rr = pk;
                    ((G3_64 *)pk)->c0 = e0;
                    ((G3_64 *)pk)->c1 = e1;
                    ((G3_64 *)pk)->c2 = e2;
                }
                {
                    int e0 = w->m_00;
                    int e1 = v[0].m_00;
                    int e2 = v[1].m_00;
                    ((G3_64 *)pk)->xy0 = e0;
                    ((G3_64 *)pk)->xy1 = e1;
                    ((G3_64 *)pk)->xy2 = e2;
                }
                pk += sizeof(G3_64);
                ADD_PRIM_E(&ot0[e], rr);
                v++;
            } while (--n);
        } else {
            do {
                u8 *rr;
                e = abr + 0x8BE;
                ((F3_64 *)pk)->len = 4;
                ((F3_64 *)pk)->c0 = v[0].m_color;
                {
                    int e0 = w->m_00;
                    int e1 = v[0].m_00;
                    int e2 = v[1].m_00;
                    rr = pk;
                    ((F3_64 *)pk)->xy0 = e0;
                    ((F3_64 *)pk)->xy1 = e1;
                    ((F3_64 *)pk)->xy2 = e2;
                }
                pk += sizeof(F3_64);
                ADD_PRIM_E(&ot0[e], rr);
                v++;
            } while (--n);
        }
    }
    gPacketNext = pk;
}
