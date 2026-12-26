#include "common.h"
#include "match.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/bike.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-6-langimg-chunk05.md). */

static inline void VecZero(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

static inline void VecCopy(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

extern "C" {
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
extern int gGameTrack;
int abs(int x);
}

/* Sorts the race's entries of kind 0x44 by their m_474, and resets the
 * rest. */
void TrackReset(Track *t, CModuleMr3 *w) {
    int count[7];
    Race *r;
    int i;
    int j;

    for (i = 0; i < 7; i++) {
        count[i] = 0;
    }
    r = w->m_race;
    for (j = 0; j < 5; j++) {
        RaceEntry *e = RaceGetEntry(r, j);

        if ((e->m_flags & 0x7E) == 0x44) {
            RaceEntryX *x = e->m_bike;
            int k = x->m_474;

            t->m_groups[k][count[k]] = x;
            count[k]++;
        }
    }
    t->m_74 = 0;
    t->m_78 = 0;
    t->m_playerPlace = 7;
    t->m_80 = -1;
    t->m_88 = 0;
    t->m_84 = -1;
    t->m_180 = 0x12345678;
}

/* The race state's frame: the entries stepped, the places sorted, and the
 * ring's vectors reset. */
void TrackUpdate(Track *t, CModuleMr3 *w) {
    RaceEntry *e;
    int i;

    if (!t->m_enabled) {
        return;
    }
    TrackLinkRing(t, w);
    e = w->m_race->m_entries;
    t->m_80 = -1;
    for (i = 0; i < 5; i++, e++) {
        int on = e->m_bits.m_racing;

        if (on) {
            TrackPlaceBike(t, i, w, 0);
        }
    }
    TrackGroupBehind(t, t->m_74);
    TrackRankGroups(t);
    D_800CB42C = 0;
    e = t->m_74;
    if (e->m_bike->m_pos.m_next) {
        do {
            RaceEntryX *x = e->m_bike;

            VecZero(&x->m_174);
            VecZero(&x->m_18C);
            VecZero(&x->m_180);
            e = x->m_pos.m_next;
            x->m_198 = 0x1000;
        } while (e != t->m_74);
    }
}

/* An entry's place on the track stepped (docs/matching/issue-6-langimg-
 * chunk05.md): the planes across the points behind and ahead of it (their
 * headings) moved back or on until it's between them, its distance along
 * the lap interpolated between theirs, its neighbours by place, and for the
 * player's kind the rival ahead and the last lap's flag. Not yet placed:
 * the nearest point found over the whole track, then stepped again. The
 * walks name the planes by the entry's fields (&p->m_n1), which the loop
 * hoists and CSE turns into copies of the outer pointers; every plane,
 * the search's included, is made by PlaneOf with the point's address
 * written in the call. n2 is set again (&p->m_n2) just before the second
 * walk's test: the walk's hoisted &p->m_n2 is then a copy of n2's register,
 * as the original's, not p + 0x2C again. The track is `Track *const t`
 * (as a method's `this` would be): its stack slot is then unchanging, so
 * stores through pointers don't kill a reload of it (sched2 lifts the
 * reloads above them, and post-reload CSE copies $t2 for the rival's
 * call). */
// The plane through a track point, across its heading: its normal and distance
// An entry by its index, or none: as RaceGetEntry, with the null set first
static inline RaceEntry *EntryAt(Race *r, int i) {
    RaceEntry *e = 0;

    if (i >= 0) {
        e = &r->m_entries[i];
    }
    return e;
}

static inline int PlaneOf(Vector3 *n, TrackGate *q) {
    n->vx = gSinCosTable[q->m_heading & 0xFFF][1];
    n->vy = 0;
    n->vz = gSinCosTable[q->m_heading & 0xFFF][0];
    return -VecDotFix(n, &q->m_pos);
}

void TrackPlaceBike(Track *const t, int i, CModuleMr3 *w, int again) {
    Race *r0 = w->m_race;
    RaceEntry *e = 0;

    if (i >= 0) {
        e = &r0->m_entries[i];
    }

    if (!t->m_enabled) {
        return;
    }
    {
        RaceEntryX *x = e->m_bike;
        RacePos *p = &x->m_pos;
        Vector3 *pos = &x->m_64;

        if (p->m_placed) {
            Vector3 *n1 = &x->m_pos.m_n1;
            TrackGateList *s1 = &t->m_lists[p->m_sec1];
            TrackGateList *s2 = &t->m_lists[p->m_sec2];
            Vector3 *n2;

            p->m_s1 = p->m_d1 + VecDotFix(n1, pos);
            n2 = &p->m_n2;
            while (p->m_s1 < 0) {
                VecCopyL(&p->m_n2, &p->m_n1);
                p->m_d2 = p->m_d1;
                p->m_pt2 = p->m_pt1;
                p->m_sec2 = p->m_sec1;
                if (--p->m_pt1 < 0) {
                    if (p->m_sec1) {
                        p->m_pt1 = 0;
                        break;
                    }
                    p->m_pt1 = s1->m_count - 1;
                }
                p->m_d1 = PlaneOf(&p->m_n1, &s1->m_gates[p->m_pt1]);
                p->m_s1 = p->m_d1 + VecDotFix(&p->m_n1, pos);
            }
            n2 = &p->m_n2;
            p->m_s2 = -(p->m_d2 + VecDotFix(n2, pos));
            while (p->m_s2 <= 0) {
                Vector3 *m1 = &p->m_n1;
                int k = -1;

                VecCopyL(m1, &p->m_n2);
                p->m_d1 = p->m_d2;
                p->m_sec1 = p->m_sec2;
                p->m_pt1 = p->m_pt2;
                p->m_pt2++;
                if (p->m_sec1 == 1 && (e->m_flags << 26 >> 27) == 1) {
                    int lim = -1;

                    if (gGameTrack == 2 || gGameTrack == 0) {
                        lim = 29;
                    } else if (gGameTrack == 4) {
                        lim = 19;
                    }
                    if (lim != -1 && p->m_pt2 >= lim) {
                        if (gGameTrack == 2) {
                            k = 0xE8;
                        } else if (gGameTrack == 0) {
                            k = 0x46;
                        } else if (gGameTrack == 4) {
                            k = 0x1CD;
                        }
                    }
                }
                if (p->m_pt2 >= s2->m_count || k != -1) {
                    if (!p->m_sec2) {
                        p->m_pt2 = 0;
                    } else {
                        if (k != -1) {
                            p->m_pt2 = k;
                        } else {
                            p->m_pt2 = s2->m_rejoin;
                        }
                        p->m_sec2 = 0;
                        p->m_sec1 = 0;
                        if ((p->m_pt1 = p->m_pt2 - 1) < 0) {
                            p->m_pt1 = t->m_lists->m_count - 1;
                        }
                        p->m_d1 = PlaneOf(&p->m_n1, &t->m_lists[p->m_sec1].m_gates[p->m_pt1]);
                    }
                }
                s2 = &t->m_lists[p->m_sec2];
                s1 = &t->m_lists[p->m_sec1];
                p->m_d2 = PlaneOf(&p->m_n2, &s2->m_gates[p->m_pt2]);
                p->m_s2 = -(p->m_d2 + VecDotFix(&p->m_n2, pos));
                p->m_s1 = p->m_d1 + VecDotFix(m1, pos);
            }
            {
                int d;
                Race *r;
                int j;

                p->m_dist = s1->m_gates[p->m_pt1].m_dist;
                d = t->m_lists[p->m_sec2].m_gates[p->m_pt2].m_dist - p->m_dist;
                if (d < 0) {
                    d += t->m_lapLength;
                }
                if (!d) {
                    p->m_frac = 0;
                } else {
                    p->m_frac = (p->m_s1 << 12) / (p->m_s1 + p->m_s2);
                }
                p->m_dist += d * p->m_frac >> 12;
                r = w->m_race;
                j = r->m_placeOf[i];
                p->m_place = j;
                j++;
                if (j >= r->m_16) {
                    p->m_behind = 0;
                } else {
                    p->m_behind = EntryAt(r, r->m_byPlace[j]);
                }
                j -= 2;
                if (j < 0) {
                    p->m_ahead = 0;
                } else {
                    p->m_ahead = EntryAt(r, r->m_byPlace[j]);
                }
                if ((e->m_flags << 26 >> 27) == 1) {
                    RaceEntry *o;

                    t->m_74 = e;
                    t->m_playerPlace = ++j;
                    o = p->m_ahead;
                    if (o && (o->m_flags << 26 >> 27) == 2) {
                        RaceEntryX *ox = o->m_bike;
                        int kk = ox->m_474;

                        if (t->m_78 != kk) {
                            if (abs(TrackGap(t, p, &ox->m_pos)) < t->m_rivalRange &&
                                t->m_84 != kk) {
                                t->m_80 = kk;
                                t->m_84 = kk;
                            }
                        } else {
                            t->m_84 = -1;
                        }
                    }
                    if (e->m_lap != -1) {
                        t->m_88 = 0;
                        if ((u32)e->m_lap >= (u32)(r->m_laps - 1) && e->m_10 > 0xE66666) {
                            t->m_88 = 1;
                        }
                    }
                }
            }
        } else if (TrackHasGates(t)) {
            int bs = -1;
            int bp = -1;
            int best = 0x7FFFFFFF;
            int si;

            for (si = 0; si < t->m_listCount; si++) {
                int pi;

                for (pi = 0; pi < t->m_lists[si].m_count; pi++) {
                    Vector3 n;
                    int dd;

                    dd = PlaneOf(&n, &t->m_lists[si].m_gates[pi]);
                    if (VecDotFix(&n, pos) + dd >= 0) {
                        Vector3 d;
                        int l;

                        VecSubTo(&d, pos, &t->m_lists[si].m_gates[pi].m_pos);
                        l = VecLength(&d);
                        if (l < best) {
                            bs = si;
                            bp = pi;
                            best = l;
                        }
                    }
                }
            }
            p->m_sec1 = bs;
            p->m_pt1 = bp;
            p->m_d1 = PlaneOf(&p->m_n1, &t->m_lists[bs].m_gates[bp]);
            p->m_pt2 = p->m_pt1 + 1;
            p->m_sec2 = p->m_sec1;
            if (p->m_pt2 >= t->m_lists[p->m_sec2].m_count) {
                if (!p->m_sec2) {
                    p->m_pt2 = 0;
                } else {
                    p->m_pt2 = t->m_lists[p->m_sec2].m_rejoin;
                    p->m_sec2 = 0;
                }
            }
            p->m_d2 = PlaneOf(&p->m_n2, &t->m_lists[p->m_sec2].m_gates[p->m_pt2]);
            p->m_placed = 1;
            TrackPlaceBike(t, i, w, again);
        }
        if (again) {
            e->m_bike->m_pos.m_lastDist = e->m_bike->m_pos.m_dist;
        }
    }
}

/* The point after p of section s, wrapping to the section's rejoin point
 * of section 0 (TrackSeek finds it the same way). */
static inline void TrackNext05(Track *t, int *s, int *p) {
    (*p)++;
    if (*p >= t->m_lists[*s].m_count) {
        *p = 0;
        if (*s) {
            *p = t->m_lists[*s].m_rejoin;
            *s = 0;
        }
    }
}

static inline int In05(Track *t, TrackGateList *tab, int s, int p, int to) {
    // The entry as an integer sum with the index first: the original's addu has the scaled index
    // as its first operand
    TrackGateList *e = (TrackGateList *)(s * 20 + (int)tab);
    int ns = s;
    int a = e->m_gates[p].m_dist;

    if (to >= a) {
        int np = p + 1;
        int b;

        if (np >= e->m_count) {
            np = 0;
            if (s) {
                np = e->m_rejoin;
                ns = 0;
            }
        }
        b = tab[ns].m_gates[np].m_dist;
        if (b < a) {
            b += t->m_lapLength;
        }
        return to < b;
    }
    return 0;
}

/* A lane's position and direction at distance to along the track: *sec and *pt walked forward
 * (or back) from distance from until to falls between a point and the next, the fraction
 * between them, then the positions at the previous point, this one and the one after next
 * (TrackLinePos), the direction between the last two normalised. */
void TrackSeek(Track *t, int from, int to, Vector3 *pos, Vector3 *dir, int *sec, int *pt,
               int lane) {
    TrackGateList *tab;
    int s, p, a, b, f;
    register int ns asm("$16"); // the original's $s0 (as a pseudo it ranks below np and the rest)
    int np;
    Vector3 tmp;

    // Each search tests the point through In05 given the lists as read there; the table is the
    // last search's read (tab set after each loop: CSE then reuses the loop's load, where a table
    // set in the loop's condition is copied for In05 in the first search)
    if (to - from > 0) {
        s = *sec;
        while (p = *pt, !In05(t, t->m_lists, s, p, to)) {
            *pt = p + 1;
            s = *sec;
            if (p + 1 >= t->m_lists[s].m_count) {
                if (!s) {
                    *pt = 0;
                    s = *sec;
                } else {
                    *pt = t->m_lists[s].m_rejoin;
                    *sec = 0;
                    s = 0;
                }
            }
        }
        tab = t->m_lists;
    } else {
        while (s = *sec, p = *pt, !In05(t, t->m_lists, s, p, to)) {
            *pt = p - 1;
            if (p - 1 < 0 && !*sec) {
                *pt = t->m_lists[0].m_count - 1;
            }
        }
        tab = t->m_lists;
    }
    ns = s;
    {
        TrackGateList *e = (TrackGateList *)(ns * 20 + (int)t->m_lists);
        register int c asm("$3") = e->m_count; // the original's $v1, the address keeping $v0

        // ns given a new value once its count is read: GCSE's PRE no longer keeps ns * 4 from
        // the test for the read after the wrap (the original computes it again there, in the
        // count test's delay slot). After the wrap instead, the asm would start the join and
        // reorg couldn't fill that slot from it.
        OPAQUE(ns);
        np = p + 1;
        if (np >= c) {
            np = 0;
            if (ns) {
                np = e->m_rejoin;
                ns = 0;
            }
        }
    }
    b = tab[ns].m_gates[np].m_dist;
    a = tab[s].m_gates[p].m_dist;
    if (b < a) {
        b += t->m_lapLength;
    }
    {
        int d = b - a;

        f = ((to - a) << 12) / d;
    }
    TrackLinePos(t, pos, s, p, lane, f, 0);
    {
        int pp = *pt;
        int ps = *sec;

        pp--;

        if (pp < 0 && !ps) {
            pp = t->m_lists[0].m_count - 1;
        }
        TrackLinePos(t, &tmp, ps, pp, lane, f, 0);
    }
    s = ns;
    p = np;
    TrackNext05(t, &s, &p);
    TrackLinePos(t, dir, s, p, lane, f, 0);
    VecSub(dir, &tmp);
    VecNormalize(dir);
}

#ifdef NON_MATCHING
/* 2 aligned off (group D16): the next point through an inline taking
 * the section and point by address (GCSE then doesn't keep the section's
 * `ns << 2` across the wrap, the original computes ns * 20 again), the
 * two sections' entries as integer sums with the index first (the
 * original's `addu $t2, $fp, $a0`), the width's difference a statement
 * of its own. Left: `w1 << 9` in $a1 where the original has it in $s1,
 * w's register; as a local it is tied to the byte's register, and as
 * `w = w1 << 9; w -= ...` (s1, set twice) sched1 no longer raises it and
 * the block is scheduled otherwise (11). */
/* A position on the track: between point pt of section sec and the next
 * one (frac in 4.12), across in lane by its interpolated width along the
 * line's normal on the ground; that normal in dir if asked. */
void TrackLinePos(Track *t, Vector3 *out, int sec, int pt, int lane, int frac, Vector3 *dir) {
    TrackGateList *a;
    TrackGateList *b;
    int ns = sec;
    int np = pt;
    int w0, w1, w;
    Vector3 r1, r2, q;

    TrackNext05(t, &ns, &np);
    a = (TrackGateList *)(sec * 20 + (int)t->m_lists);
    w0 = a->m_lines[lane][pt].m_offset;
    b = (TrackGateList *)(ns * 20 + (int)t->m_lists);
    w1 = b->m_lines[lane][np].m_offset;
    r1.vx = gSinCosTable[a->m_gates[pt].m_heading & 0xFFF][1];
    r1.vy = 0;
    r1.vz = gSinCosTable[a->m_gates[pt].m_heading & 0xFFF][0];
    r2.vx = gSinCosTable[b->m_gates[np].m_heading & 0xFFF][1];
    r2.vy = 0;
    r2.vz = gSinCosTable[b->m_gates[np].m_heading & 0xFFF][0];
    w = (w1 << 9) - (w0 << 9);
    w *= frac;
    w >>= 12;
    w += w0 << 9;
    VecSub(&r2, &r1);
    VecMul(&r2, frac);
    VecShr(&r2, 12);
    VecAdd(&r2, &r1);
    VecNormalize(&r2);
    r1.vx = r2.vz;
    r1.vz = -r2.vx;
    if (dir) {
        VecCopy(dir, &r1);
    }
    do {
        do {
            VecMul(&r1, w);
        } while (0);
    } while (0);
    VecShr(&r1, 12);
    q = t->m_lists[sec].m_gates[pt].m_pos;
    VecCopyL(out, &t->m_lists[ns].m_gates[np].m_pos);
    VecSub(out, &q);
    VecMul(out, frac);
    VecShr(out, 12);
    VecAdd(out, &q);
    VecAdd(out, &r1);
}

#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_05", TrackLinePos);
#endif

/* The highest kind index along an entry's chain, of the entries of kind 2. */
void TrackGroupBehind(Track *t, RaceEntry *e) {
    RaceEntry *x;

    t->m_78 = 0;
    for (x = e->m_bike->m_pos.m_behind; x; x = x->m_bike->m_pos.m_behind) {
        int k = x->m_bits.m_kind;

        if (k == 2 && t->m_78 < x->m_bike->m_474) {
            t->m_78 = x->m_bike->m_474;
        }
    }
}

/* Links the racing entries into a ring by distance; returns the one
 * behind the biggest gap. */
RaceEntry *TrackLinkRing(Track *t, CModuleMr3 *w) {
    RaceEntry *list[5];
    RaceEntry *e;
    RaceEntry *r;
    int n = 0;
    int k;
    int i;
    int j;
    int last;

    e = w->m_race->m_entries;
    for (k = 0; k < 5; k++, e++) {
        int on = e->m_bits.m_racing;

        if (on) {
            list[n++] = e;
        }
    }
    last = n - 1;
    for (j = last; j > 0; j--) {
        RacePos *p = &list[0]->m_bike->m_pos;

        for (i = 0; i < j; i++) {
            RacePos *q = p;

            p = &list[i + 1]->m_bike->m_pos;
            if (q->m_dist > p->m_dist) {
                RaceEntry *tmp = list[i];

                list[i] = list[i + 1];
                list[i + 1] = tmp;
                p = q;
            }
        }
    }
    for (j = 1; j < last; j++) {
        RaceEntryX *x = list[j]->m_bike;

        x->m_pos.m_next = list[j + 1];
        x->m_pos.m_prev = list[j - 1];
    }
    if (n >= 2) {
        int gap;
        int best;
        int now;

        RaceEntryX *xl = list[last]->m_bike;
        RaceEntryX *x0 = list[0]->m_bike;

        xl->m_pos.m_next = list[0];
        xl->m_pos.m_prev = list[n - 2];
        x0->m_pos.m_prev = list[last];
        x0->m_pos.m_next = list[1];
        gap = abs(TrackGap(t, &list[last]->m_bike->m_pos, &list[0]->m_bike->m_pos));
        best = 0;
        i = last;
        for (j = 0; j < n; j++) {
            int d = abs(TrackGap(t, &list[i]->m_bike->m_pos, &list[j]->m_bike->m_pos));

            if (gap < d) {
                gap = d;
                best = j;
            }
            i = j;
        }
        now = gTimerGameTime;
        for (j = 0; j < n; j++) {
            RaceEntryX *x = list[j]->m_bike;

            int a = x->m_pos.m_lastPrev;
            int b = x->m_pos.m_next;

            if (a && a == b && now - list[j]->m_530 > 10000) {
                list[j]->m_530 = now;
                list[j]->m_534 = 0;
            }
            list[j]->m_bike->m_pos.m_lastPrev = list[j]->m_bike->m_pos.m_prev;
        }
        return list[best];
    }
    if (n) {
        RaceEntryX *x = list[0]->m_bike;

        x->m_pos.m_next = 0;
        x->m_pos.m_prev = 0;
    }
    return 0;
}

/* Sorts each kind's entries, furthest first, and gives them their places. */
void TrackRankGroups(Track *t) {
    int k;

    for (k = 0; k < t->m_groupCount; k++) {
        int n = t->m_groupSize[k];
        int i;
        int j;

        for (j = n - 1; j > 0; j--) {
            for (i = 0; i < j; i++) {
                RaceEntryX *a = t->m_groups[k][i];
                RaceEntryX *b = t->m_groups[k][j];

                if (a->m_pos.m_place < b->m_pos.m_place) {
                    t->m_groups[k][i] = b;
                    t->m_groups[k][j] = a;
                }
            }
        }
        for (j = 0; j < n; j++) {
            t->m_groups[k][j]->m_pos.m_groupRank = j;
        }
    }
}

/* How far b is ahead of a, within half a lap either way. */
int TrackGap(Track *t, RacePos *a, RacePos *b) {
    int d = b->m_dist - a->m_dist;
    int half = t->m_lapLength >> 1;

    while (d > half) {
        d -= t->m_lapLength;
    }
    while (d < -half) {
        d += t->m_lapLength;
    }
    return d;
}

/* A vector not set yet */
static inline void VecUnset(Vector3 *v) {
    v->vx = 0xCDCDCDCD;
    v->vy = 0xCDCDCDCD;
    v->vz = 0xCDCDCDCD;
}

void RacePosInit(RacePos *c) {
    VecUnset(&c->m_n1);
    c->m_d1 = 0xCDCDCDCD;
    c->m_s1 = 0xCDCDCDCD;
    c->m_frac = 0xCDCDCDCD;
    VecUnset(&c->m_n2);
    c->m_d2 = 0xCDCDCDCD;
    c->m_s2 = 0xCDCDCDCD;
    c->m_sec1 = 0xCDCDCDCD;
    c->m_pt1 = 0xCDCDCDCD;
    c->m_sec2 = 0xCDCDCDCD;
    c->m_pt2 = 0xCDCDCDCD;
    c->m_next = 0;
    c->m_prev = 0;
    c->m_lastPrev = 0;
    c->m_ahead = 0;
    c->m_behind = 0;
    c->m_placed = 0;
    c->m_lastDist = 0;
    c->m_dist = 0;
    c->m_58 = 0;
    c->m_lastPrev = 0;
    c->m_lane = 0;
    c->m_ahead = 0;
    c->m_behind = 0;
    c->m_groupRank = 0;
    c->m_place = 0;
}

Frustum *FrustumInit(Frustum *r) {
    int i;

    i = 5;
    while (i--) {
    }
    i = 3;
    while (i--) {
    }
    i = 3;
    while (i--) {
    }
    r->m_24 = r->m_20 = -1;
    r->m_00 = 0;
    r->m_04 = 0;
    r->m_08 = 0;
    r->m_0C = 0;
    r->m_planes = 0;
    r->m_far = 0x64000;
    r->m_1C = 0;
    r->m_lens = 0;
    return r;
}

void FrustumDelete(Frustum *r, int flags) {
    FrustumFree(r);
    if (flags & 1) {
        __builtin_delete(r);
    }
}

/* The frustum set on a camera's lens: its far and near distances and field of view written into it. */
void FrustumSetLens(Frustum *r, CameraLens *s) {
    r->m_lens = s;
    if (s) {
        s->m_34 = r->m_baseHalfFov * 2;
        r->m_lens->m_10 = r->m_halfFov * 2;
        r->m_lens->m_00 = r->m_far > 0x1000 ? r->m_far >> 12 : r->m_far;
        r->m_lens->m_04 =
            r->m_154 + r->m_164 > 0x1000 ? (r->m_154 + r->m_164) >> 12 : r->m_154 + r->m_164;
    }
}

// x kept within lo and hi, each bound computed only when it's needed
#define CLAMP05(x, lo, hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))

extern "C" {
extern u16 D_800CB088;
extern u16 D_800CB014;
extern int D_800D49A4;
extern int D_800C4938;
extern s8 D_800C9D74;
extern short gTanTable[]; // tangents by angle
int func_800A6FA0(int a, int b, int c);
}

static inline void VecSet05(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* A frustum's view set up: its distance a (eased by the screen's size and
 * kept within the frustum's range), its angle b, its frame and the planes'
 * values from them. */
void FrustumSetView(Frustum *r, int a, int b, int c, int d) {
    Vector3 t;
    int u[2]; // never used, but it has its 8 bytes in the frame, as in the original
    int v = a;
    int f;

    if (gRace && !gRace->m_34C) {
        u32 k = D_800CB088;
        int m;

        if (k < D_800CB014) {
            k = D_800CB014;
        }
        if (k == 0x119) {
            k = 0x80;
        } else if (k) {
            int q = 0x10000 / (int)k;

            if (q < 0x40) {
                k = 0x40;
            } else if (q <= 0x200) {
                k = q;
            } else {
                k = 0x200;
            }
        } else {
            k = 0x100;
        }
        v = (a + func_800A6FA0(a, k, 0x100)) / 2;
        v = CLAMP05(v, ((r->m_158 + r->m_164 * 3) << 12) + 0x14000, r->m_farMax + r->m_farMax / 2);
        m = r->m_farMax;
        if (gRace->m_304) {
            v = CLAMP05(v, m / 2, m + m / 2);
        } else if (gRace->m_race->m_00 == 0x80) {
            if (!D_800D49A4) {
                v = CLAMP05(v, m / 3, m * 3 / 4);
            } else {
                // The same clamp as below, written another way: the
                // original has two copies of its first half
                int t;

                if (v >= m / 2) {
                    if ((m * 2) >> 1 < v) {
                        t = (m * 2) >> 1;
                    } else {
                        t = v;
                    }
                } else {
                    t = m / 2;
                }
                v = t;
            }
        } else {
            int t;

            if (v < m / 2) {
                t = m / 2;
            } else if ((m * 2) >> 1 < v) {
                t = (m * 2) >> 1;
            } else {
                t = v;
            }
            v = t;
        }
    }
    if (r->m_halfFov == b && v == r->m_far) {
        return;
    }
    r->m_halfFov = b;
    if (r->m_far != v) {
        r->m_far = v;
        if (D_800C4938) {
            CobjetListScaleModels((CobjetList *)D_800C4938, (CobjetPartList *)gModels, v >> 12, c,
                                  d);
        }
    }
    f = r->m_far;
    r->m_154 = f * r->m_178 / r->m_farMax - r->m_164;
    r->m_138 = (r->m_164 << 13) / gSinCosTable[r->m_halfFov & 0xFFF][0];
    VecSet05(&t, 0, 0, -r->m_138 << 12);
    r->m_144 = MULSHIFT(r->m_far, (int)gTanTable[b & 0xFFF], 12);
    r->m_148 = MULSHIFT(f / 2, (int)gTanTable[b & 0xFFF], 12);
    r->m_14C = MULSHIFT(r->m_158 << 12, (int)gTanTable[b & 0xFFF], 12);
    r->m_170 = (gTanTable[b & 0xFFF] << 8) / gTanTable[r->m_baseHalfFov & 0xFFF] * r->m_farMax / v;
    VecSet05(&r->m_34, -gSinCosTable[r->m_halfFov & 0xFFF][1] << 14, 0,
             -gSinCosTable[r->m_halfFov & 0xFFF][0] << 14);
    VecSet05(&r->m_40, 0, 0, -0x4000000);
    VecSet05(&r->m_4C, gSinCosTable[r->m_halfFov & 0xFFF][1] << 14, 0,
             -gSinCosTable[r->m_halfFov & 0xFFF][0] << 14);
    if (r->m_lens) {
        if (!gRace || !D_800C9D74) {
            r->m_lens->m_44 = 0x1000;
        } else {
            r->m_lens->m_44 = 0x1555;
        }
        FrustumSetLens(r, r->m_lens);
    }
}
