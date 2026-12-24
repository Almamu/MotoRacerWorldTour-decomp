#include "common.h"
#include "langimg/race.h"
#include "langimg/bike.h"
#include "mulshift.h"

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
extern short D_800BF3A0[][2]; // sines and cosines by angle (4.12)
void func_8001C8C0(Track *t, Vector3 *out, int sec, int pt, int lane, int frac, Vector3 *dir);
void func_8001C4A0(Track *t, int from, int to, Vector3 *pos, Vector3 *dir, int *sec, int *pt,
                   int lane);
Vector3 *func_80099834(Vector3 *v, Vector3 *w); // v -= w
Vector3 *func_8009964C(Vector3 *v, int k);      // v * k
Vector3 *func_80099D48(Vector3 *v, int shift);  // v >> shift
void func_80098E9C(Vector3 *v);
int func_80099B88(Vector3 *n, Vector3 *v); // a dot product
int func_8001B76C(RaceSort *t);
int func_8009923C(Vector3 *v);
extern int D_800D5F38;
int abs(int x);
}

/* Sorts the race's entries of kind 0x44 by their m_474, and resets the
 * rest. */
void func_8001B778(RaceSort *t, RaceWorld *w) {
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
            RaceEntryX *x = e->m_30;
            int k = x->m_474;

            t->m_by[k][count[k]] = x;
            count[k]++;
        }
    }
    t->m_74 = 0;
    t->m_78 = 0;
    t->m_7C = 7;
    t->m_80 = -1;
    t->m_88 = 0;
    t->m_84 = -1;
    t->m_180 = 0x12345678;
}

/* The race state's frame: the entries stepped, the places sorted, and the
 * ring's vectors reset. */
void func_8001B84C(RaceSort *t, RaceWorld *w) {
    RaceEntry *e;
    int i;

    if (!t->m_34) {
        return;
    }
    func_8001CC14(t, w);
    e = w->m_race->m_entries;
    t->m_80 = -1;
    for (i = 0; i < 5; i++, e++) {
        int on = e->m_bits.m_on;

        if (on) {
            func_8001B974(t, i, w, 0);
        }
    }
    func_8001CBA0(t, t->m_74);
    func_8001CF34(t);
    D_800CB42C = 0;
    e = t->m_74;
    if (e->m_30->m_pos.m_next) {
        do {
            RaceEntryX *x = e->m_30;

            VecZero(&x->m_174);
            VecZero(&x->m_18C);
            VecZero(&x->m_180);
            e = x->m_pos.m_next;
            x->m_198 = 0x1000;
        } while (e != t->m_74);
    }
}

#ifdef NON_MATCHING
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
 * as the original's, not p + 0x2C again. Left (10 opcode runs, 717
 * instructions for 715, 19 off aligned): the track's pointer reloaded from
 * the stack later than the original reloads it (three places), and the
 * rival's test passing it from memory where the original copies $t2 (and
 * t->m_84 = -1 without a reload, across a label: a pseudo of its own). */
// The plane through a track point, across its heading: its normal and distance
// An entry by its index, or none: as RaceGetEntry, with the null set first
static inline RaceEntry *EntryAt(Race *r, int i) {
    RaceEntry *e = 0;

    if (i >= 0) {
        e = &r->m_entries[i];
    }
    return e;
}

static inline int PlaneOf(Vector3 *n, TrackPoint *q) {
    n->vx = D_800BF3A0[q->m_angle & 0xFFF][1];
    n->vy = 0;
    n->vz = D_800BF3A0[q->m_angle & 0xFFF][0];
    return -func_80099B88(n, &q->m_pos);
}

void func_8001B974(RaceSort *t, int i, RaceWorld *w, int again) {
    Race *r0 = w->m_race;
    RaceEntry *e = 0;

    if (i >= 0) {
        e = &r0->m_entries[i];
    }

    if (!t->m_34) {
        return;
    }
    {
        RaceEntryX *x = e->m_30;
        RacePos *p = &x->m_pos;
        Vector3 *pos = &x->m_64;

        if (p->m_68) {
            Vector3 *n1 = &x->m_pos.m_n1;
            TrackSection *s1 = &t->m_28[p->m_sec1];
            TrackSection *s2 = &t->m_28[p->m_sec2];
            Vector3 *n2;

            p->m_s1 = p->m_d1 + func_80099B88(n1, pos);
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
                p->m_d1 = PlaneOf(&p->m_n1, &s1->m_pts[p->m_pt1]);
                p->m_s1 = p->m_d1 + func_80099B88(&p->m_n1, pos);
            }
            n2 = &p->m_n2;
            p->m_s2 = -(p->m_d2 + func_80099B88(n2, pos));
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

                    if (D_800D5F38 == 2 || D_800D5F38 == 0) {
                        lim = 29;
                    } else if (D_800D5F38 == 4) {
                        lim = 19;
                    }
                    if (lim != -1 && p->m_pt2 >= lim) {
                        if (D_800D5F38 == 2) {
                            k = 0xE8;
                        } else if (D_800D5F38 == 0) {
                            k = 0x46;
                        } else if (D_800D5F38 == 4) {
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
                            p->m_pt2 = s2->m_next;
                        }
                        p->m_sec2 = 0;
                        p->m_sec1 = 0;
                        if ((p->m_pt1 = p->m_pt2 - 1) < 0) {
                            p->m_pt1 = t->m_28->m_count - 1;
                        }
                        p->m_d1 = PlaneOf(&p->m_n1, &t->m_28[p->m_sec1].m_pts[p->m_pt1]);
                    }
                }
                s2 = &t->m_28[p->m_sec2];
                s1 = &t->m_28[p->m_sec1];
                p->m_d2 = PlaneOf(&p->m_n2, &s2->m_pts[p->m_pt2]);
                p->m_s2 = -(p->m_d2 + func_80099B88(&p->m_n2, pos));
                p->m_s1 = p->m_d1 + func_80099B88(m1, pos);
            }
            {
                int d;
                Race *r;
                int j;

                p->m_dist = s1->m_pts[p->m_pt1].m_0C;
                d = t->m_28[p->m_sec2].m_pts[p->m_pt2].m_0C - p->m_dist;
                if (d < 0) {
                    d += t->m_2C;
                }
                if (!d) {
                    p->m_frac = 0;
                } else {
                    p->m_frac = (p->m_s1 << 12) / (p->m_s1 + p->m_s2);
                }
                p->m_dist += d * p->m_frac >> 12;
                r = w->m_race;
                j = r->m_40[i];
                p->m_60 = j;
                j++;
                if (j >= r->m_16) {
                    p->m_chain = 0;
                } else {
                    p->m_chain = EntryAt(r, r->m_2C[j]);
                }
                j -= 2;
                if (j < 0) {
                    p->m_0C = 0;
                } else {
                    p->m_0C = EntryAt(r, r->m_2C[j]);
                }
                if ((e->m_flags << 26 >> 27) == 1) {
                    RaceEntry *o;

                    t->m_74 = e;
                    t->m_7C = ++j;
                    o = p->m_0C;
                    if (o && (o->m_flags << 26 >> 27) == 2) {
                        RaceEntryX *ox = o->m_30;
                        int kk = ox->m_474;

                        if (t->m_78 != kk) {
                            if (abs(func_8001D018((Track *)t, p, &ox->m_pos)) < t->m_184 &&
                                t->m_84 != kk) {
                                t->m_80 = kk;
                                t->m_84 = kk;
                            }
                        } else {
                            t->m_84 = -1;
                        }
                    }
                    if (e->m_40 != -1) {
                        t->m_88 = 0;
                        if ((u32)e->m_40 >= (u32)(r->m_04 - 1) && e->m_10 > 0xE66666) {
                            t->m_88 = 1;
                        }
                    }
                }
            }
        } else if (func_8001B76C(t)) {
            int bs = -1;
            int bp = -1;
            int best = 0x7FFFFFFF;
            int si;

            for (si = 0; si < t->m_24; si++) {
                int pi;

                for (pi = 0; pi < t->m_28[si].m_count; pi++) {
                    Vector3 n;
                    int dd;

                    dd = PlaneOf(&n, &t->m_28[si].m_pts[pi]);
                    if (func_80099B88(&n, pos) + dd >= 0) {
                        Vector3 d;
                        int l;

                        func_800998D0(&d, pos, &t->m_28[si].m_pts[pi].m_pos);
                        l = func_8009923C(&d);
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
            p->m_d1 = PlaneOf(&p->m_n1, &t->m_28[bs].m_pts[bp]);
            p->m_pt2 = p->m_pt1 + 1;
            p->m_sec2 = p->m_sec1;
            if (p->m_pt2 >= t->m_28[p->m_sec2].m_count) {
                if (!p->m_sec2) {
                    p->m_pt2 = 0;
                } else {
                    p->m_pt2 = t->m_28[p->m_sec2].m_next;
                    p->m_sec2 = 0;
                }
            }
            p->m_d2 = PlaneOf(&p->m_n2, &t->m_28[p->m_sec2].m_pts[p->m_pt2]);
            p->m_68 = 1;
            func_8001B974(t, i, w, again);
        }
        if (again) {
            e->m_30->m_pos.m_50 = e->m_30->m_pos.m_dist;
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_05", func_8001B974);
#endif

#ifdef NON_MATCHING
// Right in shape (the two searches, the next point inline, the three positions): the track in $s2 where the original has $s1 and the next point's pair in $s1/$s0 where it has $s0/$s2, which moves the temporaries too (220 off).
void func_8001C4A0(Track *t, int from, int to, Vector3 *pos, Vector3 *dir, int *sec, int *pt,
                   int lane) {
    TrackSection *tab;
    TrackSection *e;
    int s, p, q, ns, np, a, b, in, f;
    Vector3 tmp;

    if (to - from > 0) {
        s = *sec;
        for (;;) {
            tab = t->m_sections;
            ns = s;
            e = &tab[s];
            p = *pt;
            a = e->m_pts[p].m_0C;
            q = p;
            if (to < a) {
                in = 0;
            } else {
                np = p + 1;
                if (np >= e->m_count) {
                    np = 0;
                    if (s) {
                        np = e->m_next;
                        ns = 0;
                    }
                }
                b = tab[ns].m_pts[np].m_0C;
                if (b < a) {
                    b += t->m_len;
                }
                in = to < b;
            }
            if (in) {
                break;
            }
            *pt = q + 1;
            s = *sec;
            if (q + 1 >= t->m_sections[s].m_count) {
                if (!s) {
                    *pt = 0;
                    s = *sec;
                } else {
                    *pt = t->m_sections[s].m_next;
                    *sec = 0;
                    s = 0;
                }
            }
        }
    } else {
        for (;;) {
            s = *sec;
            p = *pt;
            tab = t->m_sections;
            ns = s;
            e = &tab[s];
            q = p;
            a = e->m_pts[p].m_0C;
            if (to < a) {
                in = 0;
            } else {
                np = p + 1;
                if (np >= e->m_count) {
                    np = 0;
                    if (s) {
                        np = e->m_next;
                        ns = 0;
                    }
                }
                b = tab[ns].m_pts[np].m_0C;
                if (b < a) {
                    b += t->m_len;
                }
                in = to < b;
            }
            if (in) {
                break;
            }
            *pt = q - 1;
            if (q - 1 < 0 && !*sec) {
                *pt = t->m_sections[0].m_count - 1;
            }
        }
    }
    ns = s;
    np = p + 1;
    if (np >= tab[s].m_count) {
        np = 0;
        if (s) {
            np = tab[s].m_next;
            ns = 0;
        }
    }
    b = tab[ns].m_pts[np].m_0C;
    a = tab[s].m_pts[p].m_0C;
    if (b < a) {
        b += t->m_len;
    }
    f = ((to - a) << 12) / (b - a);
    func_8001C8C0(t, pos, s, p, lane, f, 0);
    {
        int ps = *sec;
        int pp = *pt - 1;

        if (pp < 0 && !ps) {
            pp = t->m_sections[0].m_count - 1;
        }
        func_8001C8C0(t, &tmp, ps, pp, lane, f, 0);
    }
    s = ns;
    p = np + 1;
    if (p >= t->m_sections[ns].m_count) {
        p = 0;
        if (ns) {
            p = t->m_sections[ns].m_next;
            s = 0;
        }
    }
    func_8001C8C0(t, dir, s, p, lane, f, 0);
    func_80099834(dir, &tmp);
    func_80098E9C(dir);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_05", func_8001C4A0);
#endif

#ifdef NON_MATCHING
/* A first draft, right in shape: the two sections' offsets swap saved
 * registers and the lane reads are scheduled otherwise (43 off, 30
 * aligned; 95 before the sweeps, which found the do-whiles) */
/* A position on the track: between point pt of section sec and the next
 * one (frac in 4.12), across in lane by its interpolated width along the
 * line's normal on the ground; that normal in dir if asked. */
void func_8001C8C0(Track *t, Vector3 *out, int sec, int pt, int lane, int frac, Vector3 *dir) {
    TrackSection *a;
    TrackSection *b;
    int ns = sec;
    int np = pt + 1;
    int w0, w1, w;
    Vector3 r1, r2, q;

    if (np >= t->m_sections[sec].m_count) {
        np = 0;
        if (sec) {
            np = t->m_sections[sec].m_next;
            ns = 0;
        }
    }
    a = &t->m_sections[sec];
    w0 = a->m_lanes[lane][pt].m_width;
    b = &t->m_sections[ns];
    w1 = b->m_lanes[lane][np].m_width;
    r1.vx = D_800BF3A0[a->m_pts[pt].m_angle & 0xFFF][1];
    r1.vy = 0;
    r1.vz = D_800BF3A0[a->m_pts[pt].m_angle & 0xFFF][0];
    r2.vx = D_800BF3A0[b->m_pts[np].m_angle & 0xFFF][1];
    r2.vy = 0;
    r2.vz = D_800BF3A0[b->m_pts[np].m_angle & 0xFFF][0];
    w = ((((w1 << 9) - (w0 << 9)) * frac) >> 12) + (w0 << 9);
    func_80099834(&r2, &r1);
    func_8009964C(&r2, frac);
    func_80099D48(&r2, 12);
    func_800997D0(&r2.vx, &r1.vx);
    func_80098E9C(&r2);
    r1.vx = r2.vz;
    r1.vz = -r2.vx;
    if (dir) {
        VecCopy(dir, &r1);
    }
    do {
        do {
            func_8009964C(&r1, w);
        } while (0);
    } while (0);
    func_80099D48(&r1, 12);
    q = t->m_sections[sec].m_pts[pt].m_pos;
    VecCopyL(out, &t->m_sections[ns].m_pts[np].m_pos);
    func_80099834(out, &q);
    func_8009964C(out, frac);
    func_80099D48(out, 12);
    func_800997D0(&out->vx, &q.vx);
    func_800997D0(&out->vx, &r1.vx);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_05", func_8001C8C0);
#endif

/* The highest kind index along an entry's chain, of the entries of kind 2. */
void func_8001CBA0(RaceSort *t, RaceEntry *e) {
    RaceEntry *x;

    t->m_78 = 0;
    for (x = e->m_30->m_pos.m_chain; x; x = x->m_30->m_pos.m_chain) {
        int k = x->m_bits.m_kind5;

        if (k == 2 && t->m_78 < x->m_30->m_474) {
            t->m_78 = x->m_30->m_474;
        }
    }
}

/* Links the racing entries into a ring by distance; returns the one
 * behind the biggest gap. */
RaceEntry *func_8001CC14(RaceSort *t, RaceWorld *w) {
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
        int on = e->m_bits.m_on;

        if (on) {
            list[n++] = e;
        }
    }
    last = n - 1;
    for (j = last; j > 0; j--) {
        RacePos *p = &list[0]->m_30->m_pos;

        for (i = 0; i < j; i++) {
            RacePos *q = p;

            p = &list[i + 1]->m_30->m_pos;
            if (q->m_dist > p->m_dist) {
                RaceEntry *tmp = list[i];

                list[i] = list[i + 1];
                list[i + 1] = tmp;
                p = q;
            }
        }
    }
    for (j = 1; j < last; j++) {
        RaceEntryX *x = list[j]->m_30;

        x->m_pos.m_next = list[j + 1];
        x->m_pos.m_prev = list[j - 1];
    }
    if (n >= 2) {
        int gap;
        int best;
        int now;

        RaceEntryX *xl = list[last]->m_30;
        RaceEntryX *x0 = list[0]->m_30;

        xl->m_pos.m_next = list[0];
        xl->m_pos.m_prev = list[n - 2];
        x0->m_pos.m_prev = list[last];
        x0->m_pos.m_next = list[1];
        gap = abs(func_8001D018((Track *)t, &list[last]->m_30->m_pos, &list[0]->m_30->m_pos));
        best = 0;
        i = last;
        for (j = 0; j < n; j++) {
            int d = abs(func_8001D018((Track *)t, &list[i]->m_30->m_pos, &list[j]->m_30->m_pos));

            if (gap < d) {
                gap = d;
                best = j;
            }
            i = j;
        }
        now = D_800D60FC;
        for (j = 0; j < n; j++) {
            RaceEntryX *x = list[j]->m_30;

            int a = x->m_pos.m_last;
            int b = x->m_pos.m_next;

            if (a && a == b && now - list[j]->m_530 > 10000) {
                list[j]->m_530 = now;
                list[j]->m_534 = 0;
            }
            list[j]->m_30->m_pos.m_last = list[j]->m_30->m_pos.m_prev;
        }
        return list[best];
    }
    if (n) {
        RaceEntryX *x = list[0]->m_30;

        x->m_pos.m_next = 0;
        x->m_pos.m_prev = 0;
    }
    return 0;
}

/* Sorts each kind's entries, furthest first, and gives them their places. */
void func_8001CF34(RaceSort *t) {
    int k;

    for (k = 0; k < t->m_kinds; k++) {
        int n = t->m_count[k];
        int i;
        int j;

        for (j = n - 1; j > 0; j--) {
            for (i = 0; i < j; i++) {
                RaceEntryX *a = t->m_by[k][i];
                RaceEntryX *b = t->m_by[k][j];

                if (a->m_pos.m_60 < b->m_pos.m_60) {
                    t->m_by[k][i] = b;
                    t->m_by[k][j] = a;
                }
            }
        }
        for (j = 0; j < n; j++) {
            t->m_by[k][j]->m_pos.m_64 = j;
        }
    }
}

/* How far b is ahead of a, within half a lap either way. */
int func_8001D018(Track *t, RacePos *a, RacePos *b) {
    int d = b->m_dist - a->m_dist;
    int half = t->m_len >> 1;

    while (d > half) {
        d -= t->m_len;
    }
    while (d < -half) {
        d += t->m_len;
    }
    return d;
}

/* A vector not set yet */
static inline void VecUnset(Vector3 *v) {
    v->vx = 0xCDCDCDCD;
    v->vy = 0xCDCDCDCD;
    v->vz = 0xCDCDCDCD;
}

void func_8001D07C(RaceCam *c) {
    VecUnset(&c->m_14);
    c->m_20.vx = 0xCDCDCDCD;
    c->m_20.vy = 0xCDCDCDCD;
    c->m_20.vz = 0xCDCDCDCD;
    VecUnset(&c->m_2C);
    c->m_38.vx = 0xCDCDCDCD;
    c->m_38.vy = 0xCDCDCDCD;
    c->m_38.vz = 0xCDCDCDCD;
    c->m_44.vx = 0xCDCDCDCD;
    c->m_44.vy = 0xCDCDCDCD;
    c->m_44.vz = 0xCDCDCDCD;
    c->m_00 = 0;
    c->m_04 = 0;
    c->m_08 = 0;
    c->m_0C = 0;
    c->m_10 = 0;
    c->m_68 = 0;
    c->m_50 = 0;
    c->m_54 = 0;
    c->m_58 = 0;
    c->m_08 = 0;
    c->m_5C = 0;
    c->m_0C = 0;
    c->m_10 = 0;
    c->m_64 = 0;
    c->m_60 = 0;
}

Racer *func_8001D108(Racer *r) {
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
    r->m_B8 = 0;
    r->m_15C = 0x64000;
    r->m_1C = 0;
    r->m_180 = 0;
    return r;
}

void func_8001D180(Racer *r, int flags) {
    func_8001D99C(r);
    if (flags & 1) {
        __builtin_delete(r);
    }
}

/* Gives the racer a slot, with its speeds. */
void func_8001D1C4(Racer *r, RacerSlot *s) {
    r->m_180 = s;
    if (s) {
        s->m_34 = r->m_174 * 2;
        r->m_180->m_10 = r->m_150 * 2;
        r->m_180->m_00 = r->m_15C > 0x1000 ? r->m_15C >> 12 : r->m_15C;
        r->m_180->m_04 =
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
extern short D_800BA884[]; // tangents by angle
int func_800A6FA0(int a, int b, int c);
}

static inline void VecSet05(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* A racer's view set up: its distance a (eased by the screen's size and
 * kept within the racer's range), its angle b, its frame and the planes'
 * values from them. */
void func_8001D23C(Racer *r, int a, int b, int c, int d) {
    Vector3 t;
    int u[2]; // never used, but it has its 8 bytes in the frame, as in the original
    int v = a;
    int f;

    if (D_800C5E14 && !D_800C5E14->m_34C) {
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
        v = CLAMP05(v, ((r->m_158 + r->m_164 * 3) << 12) + 0x14000, r->m_168 + r->m_168 / 2);
        m = r->m_168;
        if (D_800C5E14->m_304) {
            v = CLAMP05(v, m / 2, m + m / 2);
        } else if (D_800C5E14->m_378->m_00 == 0x80) {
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
    if (r->m_150 == b && v == r->m_15C) {
        return;
    }
    r->m_150 = b;
    if (r->m_15C != v) {
        r->m_15C = v;
        if (D_800C4938) {
            func_80017574((CobjetList *)D_800C4938, (CobjetPartList *)D_800C8C68, v >> 12, c, d);
        }
    }
    f = r->m_15C;
    r->m_154 = f * r->m_178 / r->m_168 - r->m_164;
    r->m_138 = (r->m_164 << 13) / D_800BF3A0[r->m_150 & 0xFFF][0];
    VecSet05(&t, 0, 0, -r->m_138 << 12);
    r->m_144 = MULSHIFT(r->m_15C, (int)D_800BA884[b & 0xFFF], 12);
    r->m_148 = MULSHIFT(f / 2, (int)D_800BA884[b & 0xFFF], 12);
    r->m_14C = MULSHIFT(r->m_158 << 12, (int)D_800BA884[b & 0xFFF], 12);
    r->m_170 = (D_800BA884[b & 0xFFF] << 8) / D_800BA884[r->m_174 & 0xFFF] * r->m_168 / v;
    VecSet05(&r->m_34, -D_800BF3A0[r->m_150 & 0xFFF][1] << 14, 0,
             -D_800BF3A0[r->m_150 & 0xFFF][0] << 14);
    VecSet05(&r->m_40, 0, 0, -0x4000000);
    VecSet05(&r->m_4C, D_800BF3A0[r->m_150 & 0xFFF][1] << 14, 0,
             -D_800BF3A0[r->m_150 & 0xFFF][0] << 14);
    if (r->m_180) {
        if (!D_800C5E14 || !D_800C9D74) {
            r->m_180->m_44 = 0x1000;
        } else {
            r->m_180->m_44 = 0x1555;
        }
        func_8001D1C4(r, r->m_180);
    }
}
