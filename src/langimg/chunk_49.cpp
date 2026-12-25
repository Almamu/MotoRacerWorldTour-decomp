#include "common.h"

/* A pool of entries and its owner (docs/matching/issue-50-langimg-chunk49.md) */

extern "C" {
// A rotation and a translation (GTE MATRIX)
struct Mat49 {
    short m[3][3];
    short pad;
    int t[3];
};
// An entry, 0xCC bytes
struct Ent49 {
    int m_00;
    int m_04;     // its kind
    u8 m_08[0xC]; // its position
    union {
        short m_14[0x10]; // its matrix
        Mat49 m_mat;
    };
    int m_34;
    int m_38; // where it is along the track
    u8 m_3C[4];
    int m_40;
    u8 m_44[0x34];
    int m_78;
    u8 m_7C[4];
    int m_80; // bit 0: in use
    void *m_84;
    u8 m_88[0xC];
    int m_94; // its box: the largest x
    int m_98;
    int m_9C; // its speed; the largest z
    int m_A0; // the smallest x
    int m_A4;
    int m_A8; // the smallest z
    u8 m_AC[0x20];
};
struct Who49;
struct Pool49 {
    u8 m_00[0xC];
    int m_0C; // how many racers
    u8 m_10[4];
    struct Who49 *m_14[6]; // the racers
    int m_2C;
    int m_30; // how many
    Ent49 *m_34;
    int m_38; // how many rows
    int m_3C; // the first row
    u8 m_40[0xC];
    int m_4C; // the nearest an entry may be
};
struct Rng49 {
    int m_00;
    int m_04; // the seed
};
// Where a racer is on the track (at its model's 0x1B4)
struct Lnk49p {
    u8 m_00[0x40];
    int m_40; // its section
    int m_44; // its point
    u8 m_48[0xC];
};
struct Pos49 {
    u8 m_00[0x59];
    s8 m_59;
    u8 m_5A[0xA];
    int m_64[3]; // its position
    u8 m_70[0x9C];
    int m_10C; // its lap's length
    u8 m_110[0xA4];
    Lnk49p m_1B4; // where it is on the track
    int m_208;
    u8 m_20C[0x284];
    int m_490;
};
struct Who49 {
    u8 m_00[0x30];
    Pos49 *m_30;
    u8 m_34[0x155];
    s8 m_189;
};
// A section's point (20 bytes): its position and heading
struct Pnt49 {
    int x, y, z;
    u8 m_0C[4];
    short m_10;
    u8 m_12[2];
};
// A row of a table (32 bytes)
struct Row49 {
    u8 m_00[7];
    s8 m_07;
    u8 m_08[0x18];
};
// A section (20 bytes)
struct Sec49 {
    u8 m_00[4];
    Pnt49 *m_04;
    Row49 **m_08;
    u8 m_0C[8];
};
struct Trk49 {
    u8 m_00[0x28];
    Sec49 *m_28;
    int m_2C; // the track's length
};
struct Node49 {
    Node49 *m_00;
};
struct Base49 {
    int m_00;
    int m_04;
    int m_08;
    int m_0C;
    int m_10;
};
// A link: the next, the previous, two values by direction
struct Vec49 {
    int x;
    int y;
    int z;
};
struct Flags49 {
    unsigned m_lo : 8;
    unsigned m_a : 2;
    unsigned m_b : 2;
};
struct Ang49 {
    short x, y, z, pad;
};
struct Lnk49 {
    Lnk49 *m_00;
    Lnk49 *m_04;
    int m_08;
    int m_0C[2];
    struct Vec49 *m_14; // a key's position
    Ang49 *m_18;        // and angles
    union {
        int m_1C;
        Flags49 m_1Cf;
    };
};
struct Obj49 {
    int m_00;
    int m_04;
    int m_08;
    union {
        int m_0C;
        struct {
            int m_a : 4; // a direction
            int m_b : 4; // which time
            unsigned m_c : 4;
            unsigned m_e : 4;
            unsigned m_d : 16;
        } m_0Cf;
    };
    int m_10;
    int m_14;
    int m_18;
    union {
        int *m_1C;
        Flags49 m_1Cf;
    };
    Node49 *m_20;
    int m_24;
    struct Lnk49 *m_28;
    struct Lnk49 *m_2C;
    int m_30;
    void *m_34; // the vtable
};
// An object moved along keys (derived from Obj49)
struct Obj49k {
    Obj49 m_base;
    u8 m_38[0xC];
    struct Vec49 m_44; // its position, eased towards the key's
    struct Vec49 m_50;
    u8 m_5C[0x18];
    Ang49 m_74; // its angles, eased towards the key's
    Ang49 m_7C; // last frame's
    u8 m_84[0x10];
    union {
        s8 m_94; // set: its angles are left alone
        struct {
            int m_lo : 8;
            int m_mat : 4; // its matrix was set
            int m_pos : 4; // its position moved
            int m_hi : 16;
        } m_94f;
    };
    union {
        int m_98;
        struct {
            unsigned m_ang : 24; // its angles changed
            unsigned m_hi : 8;
        } m_98f;
    };
};
extern int D_800CB870, D_800CB874, D_800CB878, D_800CB880, D_800CB884, D_800CB888;
extern int D_800D60FC, D_800D6100, D_800D60EC, D_800D6128;
struct Time49 {
    int m_t : 30;
    u32 m_f : 2;
};
extern Time49 D_800D6124;
extern int D_800C87B4, D_800C8744; // vtables
// The track's tables by kind and section (indexed by bytes, as chunk_48's)
// How many sections per kind (16 of them). Declared const, so the loop reads it once, and
// with a size of 8 bytes or less, so GCC takes it for -G8 small data and adds the index
// before loading the table's address, as the original does (the address is still lui/addiu).
extern const int D_800C845C[2];
extern int D_800C849C; // the sections per kind, 4 each
extern int D_800C84EC; // each section's first point
extern int D_800C8504; // each point's next, 11 per section
extern int D_800C860C; // each point's distance, 11 per section
void func_80073AA0(void *g, int k, int *lo, int *hi);
Ent49 *func_8007345C(Pool49 *p, Rng49 *r);
int func_8007351C(Pool49 *p);
int func_800A6FA0(int a, int b, int c);
void func_80072D80(Ent49 *o, int f);
int func_80074270(Pool49 *g, Who49 *b, Trk49 *c);
Ent49 *func_800741D8(Pool49 *p, int *best, Who49 *w, Trk49 *t);
Base49 *func_80074510(Base49 *b);
Obj49 *func_80074534(Obj49 *o);
void func_800745AC(Obj49 *o, int f);
void func_80074650(void);
void func_80074688(void);
int func_800746A8(void);
void func_80074D20(void);
void func_80074D28(void);
Obj49 *func_80074D30(Obj49 *o);
void func_80074D78(Obj49 *o, int f);
int func_80098D1C(int i);
Lnk49 *func_80074924(Obj49 *o);
void func_800747A8(Obj49 *o, int dir, int *t, int n);
int func_80074AC8(Obj49 *o);
void func_800746B0(Obj49 *o, int dflt, int dir, int e, int sub);
Vec49 *func_8009964C(Vec49 *v, int k); // v * k, returns v
void func_80099D48(Vec49 *v, int s);
Vec49 *func_800997D0(Vec49 *v, Vec49 *a);
// a - b into out; declared returning nothing (as returning out, func_800736BC's registers differ)
void func_800998D0(Vec49 *out, Vec49 *a, Vec49 *b);
int func_8009923C(Vec49 *v);
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
void func_80073E54(Pool49 *p, Who49 *w, Trk49 *t);
void func_80063C60(Pos49 *o, u8 *p, Vec49 *v, int a, int k, int b, int d);
void func_8007356C(Pool49 *p, Pos49 *w, Trk49 *t);
int func_80073C2C(Pool49 *p, int lo, int hi, Trk49 *t, int m, int racers, Ent49 *skip, int skipv,
                  int kind);
void func_80076504(short *a, short b);
int func_80099E3C(Vec49 *a, Vec49 *b);
void func_800758F4(Obj49k *o);
void func_80075A1C(Obj49k *o);
void func_80074DA0(Obj49k *o, int dflt, int dir, int e, int sub);
}
struct Ref49 {
    int m_00;
    u8 *m_04;
};
extern "C" {
Ref49 *func_80017948(void *o);
void func_800980F4(Mat49 *m);
void func_80098768(Mat49 *m, Vec49 *v, Vec49 *out);
void func_80062828(Who49 *w, Vec49 *at, Vec49 *push, int f);
void func_800736BC(Pool49 *p, Who49 *w);
}
void CobjetLinkDtor49(Node49 *l, int f) asm("_._10CobjetLink");

/* A free entry picked at random (the C library's rand), the next free one from there. */
Ent49 *func_8007345C(Pool49 *p, Rng49 *r) {
    int n;
    int start;
    int i;
    Ent49 *b;

    r->m_04 = r->m_04 * 214013 + 2531011;
    start = (r->m_04 >> 16) & 0x7FFF;
    start = start % p->m_30;
    n = p->m_30;
    b = p->m_34;
    i = start;
    do {
        if ((&b[i])->m_80 & 1) {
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

/* How many entries are free. */
int func_8007351C(Pool49 *p) {
    int i;
    int n = 0;

    for (i = 0; i < p->m_30; i++) {
        if (p->m_34[i].m_80 & 1) {
            continue;
        }
        n++;
    }
    return n;
}

/* Each entry in use ahead of w within the track: its heading passed to func_80063C60. */
void func_8007356C(Pool49 *p, Pos49 *w, Trk49 *t) {
    int i;

    for (i = 0; i < p->m_30; i++) {
        Ent49 *e = &p->m_34[i];

        if (e->m_80 & 1) {
            int d = e->m_38 + e->m_9C * 2 - w->m_208;

            if (d < 0) {
                d += t->m_2C;
            }
            if (d >= t->m_2C) {
                d -= t->m_2C;
            }
            if (d > 0) {
                int speed = 0x14000;
                Vec49 v;
                short *m = e->m_14;
                int k = e->m_34;

                v.x = m[2];
                v.y = m[5];
                v.z = m[8];
                func_8009964C(&v, k);
                func_80099D48(&v, 12);
                func_80063C60(w, e->m_08, &v, k, speed, 0, d);
            }
        }
    }
}

static inline void Copy49(Vec49 *d, Vec49 *s) {
    d->x = s->x;
    d->y = s->y;
    d->z = s->z;
}
static inline void Copy49b(Vec49 *d, Ent49 *e) {
    d->x = e->m_mat.t[0];
    d->y = e->m_mat.t[1];
    d->z = e->m_mat.t[2];
}

// Where ref's point is, by m
static inline void Place49(Mat49 *m, u8 *ref, Vec49 *v) {
    func_80098768(m, (Vec49 *)(ref + 8), v);
    func_800997D0(v, (Vec49 *)m->t);
}

// Each entry in use near w: within its box, w is pushed away; ahead within reach, w's 0x490 set to 8.
void func_800736BC(Pool49 *p, Who49 *w) {
    int lim = 0x19000;
    int i;

    for (i = 0; i < p->m_30; i++) {
        Ent49 *e = &p->m_34[i];

        if (e->m_80 & 1) {
            u8 *ref = func_80017948(e->m_84)->m_04;
            Vec49 pos, d1, d2;
            Mat49 mat;
            Vec49 v, dir;
            Mat49 *em;
            Pos49 *m;
            int dist;

            pos.x = e->m_mat.t[0];
            pos.y = e->m_mat.t[1];
            pos.z = e->m_mat.t[2];
            m = w->m_30;
            func_800998D0(&d1, (Vec49 *)m->m_64, &pos);
            func_800998D0(&d2, (Vec49 *)m->m_64, &pos);
            dist = func_8009923C(&d2);
            if (dist < lim) {
                mat = e->m_mat;
                func_800980F4(&mat);
                func_80098768(&mat, (Vec49 *)m->m_64, &d2);
                func_800997D0(&d2, (Vec49 *)mat.t);
                em = &e->m_mat;
                Place49(em, ref, &v);
                if (!m->m_59) {
                    int hi = 0x400;
                    int lo = 0x400;
                    int ahead, c, lim2;

                    switch (e->m_78) {
                    case 3:
                        hi = 0x3000;
                        lo = -0x1000;
                        break;
                    case 6:
                        hi = -0x1000;
                        lo = 0x3000;
                        break;
                    }
                    ahead = m->m_10C - e->m_34;
                    c = ahead * 25 / 30 - e->m_A8;
                    lim2 = c < -e->m_A8 ? -e->m_A8 : c > 0x19000 ? 0x19000 : c;
                    if (ahead > 0 && d2.z >= -lim2 && d2.z <= e->m_9C && d2.x <= e->m_94 + lo &&
                        d2.x >= e->m_A0 - hi) {
                        m->m_490 = 8;
                    }
                }
                if (d2.x <= e->m_94 && d2.x >= e->m_A0 && d2.z <= e->m_9C && d2.z >= e->m_A8) {
                    dir.x = em->m[0][2];
                    dir.y = em->m[1][2];
                    dir.z = em->m[2][2];
                    func_8009964C(&dir, e->m_34);
                    func_80099D48(&dir, 12);
                    func_800A6FA0(d1.x, 0x1000, dist);
                    func_800A6FA0(d1.y, 0x1000, dist);
                    func_800A6FA0(d1.z, 0x1000, dist);
                    func_800997D0(&dir, &d1);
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
void func_80073AA0(void *g, int k, int *lo, int *hi) {
    int *ids;
    int s;
    int base;
    int i;
    int j;

    int m = 0x7FFFFFFF;
    ids = (int *)((u8 *)&D_800C849C + (k << 4));
    s = ids[0];
    *lo = m;
    j = TAB49(D_800C84EC, s);
    base = TAB49(D_800C860C, s * 11 + j);
    *hi = 0x80000000;
    if (*hi < base) {
        *hi = base;
    }
    if (base < *lo) {
        *lo = base;
    }
    for (i = 1; i < D_800C845C[k]; i++) {
        int nx, w;

        s = *++ids;
        j = TAB49(D_800C84EC, s);
        nx = *(int *)((u8 *)&D_800C8504 + ((j << 2) + (s * 11 << 2)));
        do {
            w = base + *(int *)((u8 *)&D_800C860C + ((j << 2) + (s * 11 << 2)));
            if (*hi < w) {
                *hi = w;
            }
            if (w < *lo) {
                *lo = w;
            }
            j = nx;
            nx = *(int *)((u8 *)&D_800C8504 + ((j << 2) + (s * 11 << 2)));
        } while (j != nx);
        w += 0x19000;
        if (*hi < w) {
            *hi = w;
        }
    }
}

// A distance along the track brought within half its length

// Whether the stretch from lo - m to hi + m is free of the pool's entries
// (but skip, those with skipv at 0x40 and, unless kind is -1, of other kinds)
// and, with racers, of the racers within 0x32000
// Each wrap written out on a variable set twice (a = lo - m; a -= e->m_38;), so loop.c leaves the
// sums in the loop; the length read again at each use, so it hoists those reads to a copy of the
// first (the original's len in $t2 and $t0) and the entries' count with them.
/* Whether the track from lo - m to hi + m is clear (distances wrapped around the lap's length) of
 * the pool's entries but skip, and with racers of every racer within 0x32000; 1 if so. */
int func_80073C2C(Pool49 *p, int lo, int hi, Trk49 *t, int m, int racers, Ent49 *skip, int skipv,
                  int kind) {
    int half = t->m_2C >> 1;
    int i;

    for (i = 0; i < p->m_30; i++) {
        Ent49 *e = &p->m_34[i];

        if (e != skip && e->m_40 != skipv && (kind == -1 || e->m_04 == kind) && (e->m_80 & 1)) {
            int a = lo - m;
            int b;

            a -= e->m_38;
            if (half < a) {
                a -= t->m_2C;
            }
            if (a < -half) {
                a += t->m_2C;
            }
            b = hi + m;
            b -= e->m_38;
            if (half < b) {
                b -= t->m_2C;
            }
            if (b < -half) {
                b += t->m_2C;
            }

            if (a < 0 && b > 0) {
                return 0;
            }
        }
    }
    if (racers) {
        for (i = 0; i < p->m_0C; i++) {
            int pos = p->m_14[i]->m_30->m_208;
            int a = lo - pos - 0x32000;
            int b;

            if (half < a) {
                a -= t->m_2C;
            }
            if (a < -half) {
                a += t->m_2C;
            }
            b = hi - pos + 0x32000;
            if (half < b) {
                b -= t->m_2C;
            }
            if (b < -half) {
                b += t->m_2C;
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
static inline void Dir49(Trk49 *t, Lnk49p *l, Vec49 *v, Vec49 *d, int k) {
    // The section as an int sum, the scaled index first: the original adds the table's base to
    // the index's register (&t->m_28[...] adds it the other way and moves five registers)
    Sec49 *sec = (Sec49 *)(l->m_40 * 20 + (int)t->m_28);
    int j = l->m_44;
    {
        int x = sec->m_04[j].x;
        int y = sec->m_04[j].y;
        int z = sec->m_04[j].z;

        v->x = x;
        v->y = y;
        v->z = z;
    }
    d->x = gSinCosTable[(sec->m_04[j].m_10 - 0x400) & 0xFFF][1];
    d->y = 0;
    d->z = gSinCosTable[(sec->m_04[j].m_10 - 0x400) & 0xFFF][0];
    func_8009964C(d, sec->m_08[k][j].m_07 << 9);
    func_80099D48(d, 12);
    func_800997D0(v, d);
}

void func_80073E54(Pool49 *p, Who49 *w, Trk49 *t) {
    int best;
    Ent49 *e;

    if (p->m_2C && (e = func_800741D8(p, &best, w, t)) && !e->m_78 && !(e->m_80 & 4) &&
        func_80073C2C(p, e->m_38, e->m_38, t, 0x1E000, 0, e, -1, -1)) {
        Pos49 *m = w->m_30;
        Lnk49p *l = &m->m_1B4;
        int *pos = m->m_64;
        Vec49 v, d;
        Vec49 *pd;
        int len;
        int i;

        Dir49(t, l, &v, &d, e->m_04);
        pd = &d;
        func_800998D0(pd, &v, (Vec49 *)pos);
        len = func_8009923C(pd);
        for (i = 0; i < p->m_38; i++) {
            if (i == e->m_04) {
                continue;
            }
            Dir49(t, l, &v, &d, p->m_3C + i);
            {
                // Its own pointer, set once in the loop: hoisted into pd's $s0 while the
                // direction's &d stay sp + 0x38 (pd itself set here, set twice, stayed in the loop)
                Vec49 *q = &d;

                func_800998D0(q, &v, (Vec49 *)pos);
                if (func_8009923C(q) < len) {
                    break;
                }
            }
        }
        if (i == p->m_38 && best < p->m_4C) {
            e->m_80 |= 0xC;
        }
    }
}

/* The entry in use nearest ahead of w along the track, its distance in *best. */
Ent49 *func_800741D8(Pool49 *p, int *best, Who49 *w, Trk49 *t) {
    int i;
    Ent49 *r = 0;
    int len;

    *best = 0x7FFFFFFF;
    len = t->m_2C;
    for (i = 0; i < p->m_30; i++) {
        Ent49 *e = &p->m_34[i];

        if (e->m_80 & 1) {
            int d = e->m_38;

            d -= w->m_30->m_208;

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

int func_80074270(Pool49 *g, Who49 *b, Trk49 *c) {
    Pos49 *m = b->m_30;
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
    len = c->m_2C;
    pos = m->m_208;
    n = 0;
    {
        Ent49 *e = g->m_34;

        for (i = 0; i < g->m_30; i++, e++) {
            if (!(e->m_80 & 1)) {
                continue;
            }
            {
                int k = func_800A6FA0(e->m_34, e->m_34, 0x1E000) << 1;
                int t = pos - e->m_38;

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
                func_80072D80(&g->m_34[ids[i]], 0);
            }
        }
    }
    return n >= 4;
}
