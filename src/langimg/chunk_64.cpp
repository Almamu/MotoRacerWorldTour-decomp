#include "common.h"
#include "psyq.h"
#include "mulshift.h"
#include "gte.h"
#include "langimg/ui.h"

/* Animation tables and their channels (docs/matching/issue-65-langimg-chunk64.md). */

extern "C" {
struct Vector3;

// Three shorts and a pad
struct Ent64 {
    short m_00, m_02, m_04, m_06;
};

// Three coordinates packed in 10 bits each
struct Pack64 {
    unsigned m_x : 10;
    unsigned m_y : 10;
    unsigned m_z : 10;
    unsigned m_w : 2;
};

// Two tables by id, each with a default entry
struct Tab64 {
    s8 m_00;
    s8 m_01; // how many 8-byte entries (-1: indexed directly)
    s8 m_02; // how many 4-byte entries (-1: indexed directly)
    u8 m_03;
    Pack64 *m_04;
    s8 *m_08; // the 4-byte entries' ids
    s8 *m_0C; // the 8-byte entries' ids
    Ent64 *m_10;
};

struct Src64 {
    u8 m_00[0x10];
    int m_10;
};

struct Vec64 {
    long m_00, m_04, m_08;
};
// What a channel follows: its position at 0x14
struct Own64 {
    u8 m_00[0x14];
    Vec64 m_14;
};
// A channel (0x80 bytes)
struct Chan64 {
    u8 m_00[4];
    Src64 *m_04;
    u8 m_08[4];
    int m_0C;
    Own64 *m_10;
    u8 m_14[8];
    Vec64 m_1C; // its position
    Vec64 m_28; // an offset
    u8 m_34[2];
    u16 m_36; // flags
    u8 m_38[4];
    Vec64 *m_3C;
    u8 m_40[0x40];
};

// A model: the order its channels are posed in at 0x24
struct Model64 {
    u8 m_00[0x24];
    s8 *m_24;
};
struct Anim64 {
    s8 m_00; // how many channels
    u8 m_01[3];
    Model64 *m_04;
    Chan64 *m_08;
    u8 m_0C[4];
    Vec64 m_10;   // its position
    SVECTOR m_1C; // its angles
};
// A channel's part: its position and its angles
struct Part64 {
    Vec64 m_00;
    short m_0C, m_0E, m_10;
};

// A pose (0x1C bytes): a Tab64 with the channels' flags at 0x14 (1 set, 4
// its position too)
struct Pose64 {
    u8 m_00; // how many channels
    s8 m_01;
    s8 m_02;
    s8 m_03; // indexed directly
    Pack64 *m_04;
    s8 *m_08;
    s8 *m_0C;
    Ent64 *m_10;
    s8 *m_14;
    u8 m_18[4];
};

// A key (0x20 bytes): a pose and its time
struct Key64 {
    Pose64 m_00;
    unsigned int m_1C;
};

// A track: its keys
struct Track64 {
    int m_00;
    int m_04;          // how many keys
    unsigned int m_08; // how long
    u8 m_0C[4];
    Key64 *m_10;
};

// What plays a track
struct Play64 {
    int m_00; // on
    int m_04; // when it started
    Track64 *m_08;
    int m_0C;    // the current key
    Pose64 m_10; // the pose
    Pose64 m_2C; // the pose it started from
};

struct Kind64 {
    u8 m_00[0x1E];
    short m_1E; // its scale's shift
};
// An object of the list
struct Obj64 {
    u8 m_00[4];
    Kind64 *m_04;
    u8 m_08[8];
    Vec64 m_10;
    SVECTOR m_1C;
    u8 m_24[8];
    void (Obj64::*m_2C)(int a); // how it is drawn
    u8 m_34[4];
    Track64 m_38;
    Play64 m_4C;
    struct Obj64 *m_94;
    Vec64 m_98;
    SVECTOR m_A4;
    int m_AC;
    int m_B0;
};

struct List64 {
    Obj64 *m_00;
};
// What the objects are seen from (its matrix at 0x60)
struct Eye64 {
    u8 m_00[0x60];
    MATRIX m_60;
};

extern Ent64 D_800CBE60;           // the default 8-byte entry
extern Pack64 D_800CBE68;          // the default 4-byte entry
extern int D_800CBE58, D_800CBE5C; // how many times each was set up
void func_80097E4C(void *a, int x, int y, int z);
void func_80091544(void *d, void *s);
void func_800916B0(Pose64 *d, int t, int w, Pose64 *p, Pose64 *q, Pose64 *r, Pose64 *s);
void func_80091FB4(Pose64 *d, unsigned int t, Pose64 *a, Pose64 *b);
int func_80092480(Play64 *p, unsigned int now);
void func_8008E0C4(Obj64 *o, void *a);

void func_80098768(MATRIX *m, Vec64 *v, Vec64 *out);
Vec64 *func_800997D0(Vec64 *v, Vec64 *a);
void func_800912AC(Anim64 *a);
void func_800913C0(Anim64 *a);
Ent64 *func_80091414(Tab64 *t, int id);
Pack64 *func_800914AC(Tab64 *t, int id);
void func_8008D0CC(Ent64 *d, Ent64 *s, int n);
void func_8008D0FC(Ent64 *d, int n);
void func_8008D120(Pack64 *d, Pack64 *s, int n);
void func_8008D148(Pack64 *d, int n);
int func_800923F0(Track64 *t, int i, unsigned int time);
void func_8009243C(Play64 *p, Track64 *t, int a, int b);
void func_800925A8(List64 *l, int a);
void func_80092824(void);
void func_800928CC(void *a, SVECTOR *v);
MATRIX *func_800985A8(MATRIX *a, MATRIX *b);
void func_800910EC(Anim64 *a, MATRIX *root);
void func_800928FC(Ent64 *d, Vec64 *s);
Vec64 *func_800995C4(Vec64 *v, int len);
MATRIX *func_80098674(MATRIX *a, MATRIX *b, MATRIX *out); // a product
void func_8009887C(long *in, long *out);
void func_80092684(List64 *l, Eye64 *e);
}

/* The channels posed in the model's order under a root matrix: each one's
 * matrix from its part (or its own at 0x10), placed by its parent's. */
// A part's rotation: the four loads first, then the three sums (the scratch
// matrix's address computed at each use, as the inline's)
static inline void Rot64(MATRIX *t, Chan64 *c) {
    int ax = *(short *)&c->m_14[0];
    Part64 *p = (Part64 *)c->m_3C;
    int ay = *(short *)&c->m_14[2];
    int az = *(short *)&c->m_14[4];

    ax += p->m_0C;
    ay += p->m_0E;
    az += p->m_10;
    func_80097E4C(t, ax, ay, az);
}

void func_800910EC(Anim64 *a, MATRIX *root) {
    int n = a->m_00;
    Chan64 *ch = a->m_08;
    s8 *order = a->m_04->m_24;

    if (n > 0) {
        MATRIX m;

        MATRIX *mp = &m;
        Vec64 *src = &a->m_10;

        func_800928CC(mp, &a->m_1C);
        {
            long x = src->m_00;
            long y = src->m_04;
            long z = src->m_08;

            mp->t[0] = x;
            mp->t[1] = y;
            mp->t[2] = z;
        }
        func_80098768(root, (Vec64 *)mp->t, (Vec64 *)mp->t);
        func_800997D0((Vec64 *)mp->t, (Vec64 *)root->t);
        func_800985A8(mp, mp);
        do {
            Chan64 *c = &ch[*order++];
            short f = c->m_36;
            MATRIX t;

            if (!(f & 0x30)) {
                MATRIX *pm = (MATRIX *)c->m_0C;
                MATRIX *out;
                MATRIX *dst;
                Part64 *p;
                long z, y, x;

                if (!pm) {
                    pm = &m;
                }
                if (f & 0x400) {
                    out = (MATRIX *)c->m_10;
                } else {
                    Rot64(&t, c);
                    out = &t;
                }
                p = (Part64 *)c->m_3C;
                x = p->m_00.m_00;
                y = p->m_00.m_04;
                z = p->m_00.m_08;
                if (f & 0x40) {
                    x += c->m_28.m_00;
                    y += c->m_28.m_04;
                    z += c->m_28.m_08;
                }
                out->t[0] = x;
                out->t[1] = y;
                out->t[2] = z;
                dst = (MATRIX *)c->m_10;
                func_80098768(pm, (Vec64 *)out->t, (Vec64 *)dst->t);
                func_800997D0((Vec64 *)dst->t, (Vec64 *)pm->t);
                func_800985A8(out, dst);
            }
        } while (--n);
    }
}

static inline void VecCopyL64(Vec64 *d, Vec64 *s) {
    long x = s->m_00;
    long y = s->m_04;
    long z = s->m_08;

    d->m_00 = x;
    d->m_04 = y;
    d->m_08 = z;
}

/* Each channel's position: its source turned by its owner's matrix (with the
 * offset at 0x28 when flag 0x40 is set) for flag 0x20, else the followed
 * object's; none for flag 0x10. */
void func_800912AC(Anim64 *a) {
    int n = a->m_00;
    Chan64 *c = a->m_08;

    for (; n; c++, n--) {
        short f = c->m_36;

        if (f & 0x10) {
            continue;
        }
        if (f & 0x20) {
            Vec64 t;
            Vec64 *v = c->m_3C;
            MATRIX *m;

            if (f & 0x40) {
                long x = v->m_00;
                long y = v->m_04;
                long z = v->m_08;

                v = &t;
                x += c->m_28.m_00;
                y += c->m_28.m_04;
                z += c->m_28.m_08;
                t.m_00 = x;
                t.m_04 = y;
                t.m_08 = z;
            }
            m = (MATRIX *)c->m_04->m_10;
            func_80098768(m, v, &c->m_1C);
            func_800997D0(&c->m_1C, (Vec64 *)m->t);
        } else {
            VecCopyL64(&c->m_1C, &c->m_10->m_14);
        }
    }
}

void func_800913C0(Anim64 *a) {
    int n = a->m_00;
    Chan64 *p = a->m_08;

    while (n) {
        Chan64 *c = p++;

        if (!(c->m_36 & 0x1000)) {
            c->m_0C = c->m_04 ? c->m_04->m_10 : 0;
        }
        n--;
    }
}

/* An 8-byte entry by id, or the default. */
Ent64 *func_80091414(Tab64 *t, int id) {
    int found = 0;
    int i;

    if (t->m_01 == -1) {
        return &t->m_10[id];
    }
    if (t->m_01 == 0) {
        return &D_800CBE60;
    }
    for (i = 0; i < t->m_01; i++) {
        if (t->m_0C[i] == id) {
            found = 1;
            break;
        }
    }
    return found ? &t->m_10[i] : &D_800CBE60;
}

/* A 4-byte entry by id, or the default. */
Pack64 *func_800914AC(Tab64 *t, int id) {
    int found = 0;
    int i;

    if (t->m_02 == -1) {
        return &t->m_04[id];
    }
    if (t->m_02 == 0) {
        return &D_800CBE68;
    }
    for (i = 0; i < t->m_02; i++) {
        if (t->m_08[i] == id) {
            found = 1;
            break;
        }
    }
    return found ? &t->m_04[i] : &D_800CBE68;
}

/* A table's entries copied into another's (by id or directly), the rest
 * of its entries set to the defaults. */
void func_80091544(void *dp, void *sp) {
    Tab64 *d = (Tab64 *)dp;
    Tab64 *s = (Tab64 *)sp;
    int i;

    if (s->m_01 == -1) {
        func_8008D0CC(d->m_10, s->m_10, s->m_00);
    } else {
        for (i = 0; i < s->m_00; i++) {
            Ent64 *e = func_80091414(s, i);
            Ent64 *o = d->m_10;
            int x = e->m_00;
            int y = e->m_02;
            int z = e->m_04;

            o[i].m_00 = x;
            o[i].m_02 = y;
            o[i].m_04 = z;
        }
    }
    if (s->m_02 == -1) {
        func_8008D120(d->m_04, s->m_04, s->m_00);
    } else {
        for (i = 0; i < s->m_00; i++) {
            d->m_04[i] = *func_800914AC(s, i);
        }
    }
    if (d->m_00 != s->m_00) {
        func_8008D0FC(d->m_10 + s->m_00, d->m_00 - s->m_00);
        func_8008D148(d->m_04 + s->m_00, d->m_00 - s->m_00);
    }
}

extern "C" {
// Pack64 read signed
struct PackS64 {
    int m_x : 10;
    int m_y : 10;
    int m_z : 10;
    unsigned m_w : 2;
};
}

// The GTE's interpolation: MAC + IR0 * IR, into IR
#define GTE_GPL() __asm__ volatile("nop\n\tnop\n\t.word 0x4BA8003E")

#ifdef NON_MATCHING
// Registers and spills (369 of 577 off aligned, 579 built): the original keeps t in $t6,
// the channel index in $t7, 0x1000 - t in $t8 and w in $fp, spilling 0x1000 - w, the
// pose pointer for the positions and r's id list; here the index takes $t6, t $fp and
// w a stack slot. The shape is func_80091FB4's with four sources: the first source of
// each pair (q, r) is the interpolation's MAC, its fields in the variables the result
// comes back in.
/* Four poses blended into d by t and w (12 bits): p and q by t, r and s by t,
 * then the two by w (p weighs t * w, q (1 - t) * w, r (1 - t) * (1 - w), s
 * t * (1 - w)); angles through the GTE's interpolation, positions with
 * MULSHIFT. */
void func_800916B0(Pose64 *d, int t, int w, Pose64 *p, Pose64 *q, Pose64 *r, Pose64 *s) {
    int m, n, i, k, c;
    int da, db, dc, dd;
    int ut = 0x1000 - t;
    int uw = 0x1000 - w;
    Pack64 *pd, *pa, *pb, *pc, *pe;
    s8 *ia, *ib, *ic, *ie, *f;
    Pack64 z[2]; // only the first used
    Ent64 e;
    int k2;

    m = q->m_00 << 24;
    do {
        k = d->m_00 << 24;
    } while (0);
    if (k < m) {
        m = k;
    }
    n = (s8)r->m_00;
    if (m >> 24 < n) {
        n = m >> 24;
    }
    if (n == 0) {
        return;
    }
    i = 0;
    c = n;
    da = p->m_03;
    db = q->m_03;
    dc = r->m_03;
    dd = s->m_03;
    pd = d->m_04;
    pa = p->m_04;
    pb = q->m_04;
    pc = r->m_04;
    pe = s->m_04;
    ia = p->m_08;
    ib = q->m_08;
    ic = r->m_08;
    ie = s->m_08;
    f = d->m_14;
    z[0].m_x = 0;
    z[0].m_y = 0;
    z[0].m_z = 0;
    do {
        Pack64 *sa, *sb, *sc, *se;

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
                ic++;
                sc = pc++;
            }
        }
        if (dd) {
            se = pe++;
        } else {
            se = z;
            if (ie && *ie == i) {
                ie++;
                se = pe++;
            }
        }
        k2 = *f++;
        if (k2 & 1) {
            int x, y, v, cx, cy, cz;
            {
                PackS64 qb = *(PackS64 *)sb;
                PackS64 qa = *(PackS64 *)sa;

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
                PackS64 qc = *(PackS64 *)sc;
                PackS64 qe = *(PackS64 *)se;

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
    } while (--c);
    {
        Ent64 *ea = p->m_10;
        Ent64 *ed = d->m_10;
        Ent64 *eb = q->m_10;
        Ent64 *ec = r->m_10;
        Ent64 *ee = s->m_10;
        s8 *ja = p->m_0C;
        s8 *jb = q->m_0C;
        s8 *jc = r->m_0C;
        s8 *je = s->m_0C;

        f = d->m_14;
        do {
            i = 0;
        } while (0);
        do {
            c = n;
        } while (0);
        e.m_00 = 0;
        e.m_02 = 0;
        e.m_04 = 0;
        do {
            Ent64 *sa, *sb, *sc, *se;
            int g;

            if (da) {
                do {
                    sa = ea++;
                } while (0);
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
            g = *f++;
            if (g & 1) {
                if (g & 4) {
                    ed->m_00 =
                        MULSHIFT(MULSHIFT((int)sa->m_00, t, 12) + MULSHIFT((int)sb->m_00, ut, 12),
                                 w, 12) +
                        MULSHIFT(MULSHIFT((int)sc->m_00, ut, 12) + MULSHIFT((int)se->m_00, t, 12),
                                 uw, 12);
                    ed->m_02 =
                        MULSHIFT(MULSHIFT((int)sa->m_02, t, 12) + MULSHIFT((int)sb->m_02, ut, 12),
                                 w, 12) +
                        MULSHIFT(MULSHIFT((int)sc->m_02, ut, 12) + MULSHIFT((int)se->m_02, t, 12),
                                 uw, 12);
                    ed->m_04 =
                        MULSHIFT(MULSHIFT((int)sa->m_04, t, 12) + MULSHIFT((int)sb->m_04, ut, 12),
                                 w, 12) +
                        MULSHIFT(MULSHIFT((int)sc->m_04, ut, 12) + MULSHIFT((int)se->m_04, t, 12),
                                 uw, 12);
                }
            }
            ed++;
            i++;
        } while (--c);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_64", func_800916B0);
#endif

/* Two poses blended into a third by t (12 bits): each channel's angles, the
 * difference taken the short way round, and its position where the flags say
 * so (the table's flag 4), through the GTE's interpolation. It needs the
 * chunk's -fmove-all-movables (262 off without: the bitfield masks are
 * hoisted). The angles' default is declared as two entries: as one (4 bytes,
 * a register's size) its stack slot is given after the positions' default,
 * which the original has after it (docs/matching_techniques.md, "Except a
 * small local whose address is taken"). */
void func_80091FB4(Pose64 *d, unsigned int t, Pose64 *a, Pose64 *b) {
    int m, n, i, k, c;
    int da, db;
    Pack64 *pd, *pa, *pb;
    s8 *ia, *ib, *f;
    Pack64 z[2]; // only the first used
    Ent64 e;
    int k2;

    m = a->m_00 << 24;
    k = d->m_00 << 24;
    if (k < m) {
        m = k;
    }
    n = (s8)b->m_00;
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
    da = a->m_03;
    db = b->m_03;
    pd = d->m_04;
    pa = a->m_04;
    pb = b->m_04;
    ia = a->m_08;
    ib = b->m_08;
    f = d->m_14;
    do {
        Pack64 *sa, *sb;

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
            PackS64 qb = *(PackS64 *)sb;
            PackS64 qa = *(PackS64 *)sa;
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
        Ent64 *ed = d->m_10;
        Ent64 *ea = a->m_10;
        Ent64 *eb = b->m_10;
        s8 *ja = a->m_0C;
        s8 *jb = b->m_0C;

        f = d->m_14;
        i = 0;
        c = n;
        e.m_00 = 0;
        e.m_02 = 0;
        e.m_04 = 0;
        do {
            Ent64 *sa, *sb;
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

                    x = sa->m_00;
                    y = sa->m_02;
                    w = sa->m_04;
                    dx = sb->m_00;
                    dy = sb->m_02;
                    dw = sb->m_04;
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
                    ed->m_00 = x;
                    ed->m_02 = y;
                    ed->m_04 = w;
                } else {
                    ed->m_00 = 0;
                    ed->m_02 = 0;
                    ed->m_04 = 0;
                }
            }
            ed++;
            i++;
        } while (--c);
    }
}

/* The last key at or before a time, from key i on. */
int func_800923F0(Track64 *t, int i, unsigned int time) {
    for (i++; i < t->m_04 && t->m_10[i].m_1C < time; i++) {
    }
    return i - 1;
}

/* A track started: from the pose given, or the track's first. The call written
 * in both branches: with the argument chosen first (an if or a ternary) GCC
 * neither copies the track to $v1 nor the pose to $a1 ahead of the stores. */
void func_8009243C(Play64 *p, Track64 *t, int a, int b) {
    p->m_04 = a;
    p->m_08 = t;
    p->m_0C = 0;
    p->m_00 = 1;
    if (b) {
        func_80091544(&p->m_2C, (void *)b);
    } else {
        func_80091544(&p->m_2C, (void *)t->m_10);
    }
}

/* A track played to a time: the pose between its two keys, blended in
 * from where it started over the first 100; at its end, its last key. */
/* The keys are indexed where they're used (no pointer to the first): a
 * pointer made the first address base + offset, the original's is offset +
 * base as the second's. */
int func_80092480(Play64 *p, unsigned int now) {
    Pose64 *pose = &p->m_10;
    unsigned int t = now - p->m_04;
    int k = func_800923F0(p->m_08, p->m_0C, t);

    if (t < p->m_08->m_08) {
        int j = k + 1;
        Key64 *keys = p->m_08->m_10;
        unsigned int f = ((t - keys[k].m_1C) << 12) / (keys[j].m_1C - keys[k].m_1C);

        if (t < 100) {
            func_80091FB4(pose, f, (Pose64 *)&keys[k], (Pose64 *)&keys[j]);
            func_80091FB4(pose, (t << 12) / 100, &p->m_2C, pose);
        } else {
            func_80091FB4(pose, f, (Pose64 *)&keys[k], (Pose64 *)&keys[j]);
        }
    } else {
        func_80091544(pose, &p->m_08->m_10[p->m_08->m_04 - 1]);
        p->m_00 = 0;
    }
    p->m_0C = k;
    return p->m_00;
}

static inline void func_800925A8_cpy(Vec64 *d, Vec64 *s) {
    long x = s->m_00;
    long y = s->m_04;
    long z = s->m_08;

    d->m_00 = x;
    d->m_04 = y;
    d->m_08 = z;
}

void func_800925A8(List64 *l, int a) {
    Obj64 *o;

    for (o = l->m_00; o; o = o->m_94) {
        if (o->m_B0) {
            if (o->m_4C.m_00) {
                func_80092480(&o->m_4C, a);
            } else if (o->m_AC) {
                func_8009243C(&o->m_4C, &o->m_38, a, 0);
            }
            func_8008E0C4(o, &o->m_4C.m_10);
            func_800925A8_cpy(&o->m_10, &o->m_98);
            o->m_1C = o->m_A4;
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
static inline void VecSub64(Vec64 *d, Vec64 *a, Vec64 *b) {
    long ax = a->m_00;
    long ay = a->m_04;
    long az = a->m_08;
    long bx = b->m_00;
    long by = b->m_04;
    long bz = b->m_08;

    ax -= bx;
    ay -= by;
    az -= bz;
    d->m_00 = ax;
    d->m_04 = ay;
    d->m_08 = az;
}

void func_80092684(List64 *l, Eye64 *e) {
    Obj64 *o;

    for (o = l->m_00; o; o = o->m_94) {
        if (o->m_B0) {
            MATRIX out, m;
            Vec64 d;
            MATRIX *po;
            Vec64 *mt;

            IdentMat64(&m);
            func_800995C4((Vec64 *)e->m_60.t, o->m_04->m_1E);
            po = &out;
            func_80098674(&e->m_60, &m, po);
            mt = (Vec64 *)m.t;
            VecSub64(&d, mt, (Vec64 *)e->m_60.t);
            func_8009887C(&d.m_00, out.t);
            func_800910EC((Anim64 *)o, po);
            (o->*o->m_2C)(0);
        }
    }
}

static inline void func_80092824_vzero(Vec64 *v) {
    v->m_00 = 0;
    v->m_04 = 0;
    v->m_08 = 0;
}

static inline void func_80092824_szero(SVECTOR *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void func_80092824_pack(Pack64 *p, SVECTOR *v) {
    p->m_x = v->vx >> 2;
    p->m_y = v->vy >> 2;
    p->m_z = v->vz >> 2;
}

/* The two defaults set up, the first time. */
void func_80092824(void) {
    if (++D_800CBE58 == 1) {
        Vec64 v;

        func_80092824_vzero(&v);
        func_800928FC(&D_800CBE60, &v);
    }
    if (++D_800CBE5C == 1) {
        SVECTOR v;

        func_80092824_szero(&v);
        func_80092824_pack(&D_800CBE68, &v);
    }
}

void func_800928CC(void *a, SVECTOR *v) {
    func_80097E4C(a, v->vx, v->vy, v->vz);
}

void func_800928FC(Ent64 *d, Vec64 *s) {
    short x = s->m_00;
    short y = s->m_04;
    short z = s->m_08;

    d->m_00 = x;
    d->m_02 = y;
    d->m_04 = z;
}

extern "C" {
// The camera, as func_80092918 reads it: its position at 0xF8
struct Cam64 {
    u8 m_00[0xF8];
    Vec64 m_F8;
};
// A sprite placed in the world: its screen size at 4 and 8, its position at
// 0xC (x, z, y), its scales at 0x1C and 0x20, its depth at 0x24
struct Spr64 {
    u8 m_00[4];
    int m_04;
    int m_08;
    int m_0C;
    int m_10;
    int m_14;
    u8 m_18[4];
    int m_1C;
    int m_20;
    int m_24;
};
extern Cam64 *D_800C8864;
void func_80092918(Spr64 *o, MATRIX *m);
}

static inline void ZeroVec64(Vec64 *v) {
    v->m_00 = 0;
    v->m_04 = 0;
    v->m_08 = 0;
}

static inline void CopyVec64(Vec64 *d, Vec64 *s) {
    int x = s->m_00;
    int y = s->m_04;
    int z = s->m_08;

    d->m_00 = x;
    d->m_04 = y;
    d->m_08 = z;
}

/* A sprite's matrix: no rotation, its position seen from the camera scaled
 * to the screen and its depth, then moved back by the camera's position. */
void func_80092918(Spr64 *o, MATRIX *m) {
    Vec64 c;
    Vec64 v;
    int x, y, z;

    ZeroVec64(&c);
    if (D_800C8864) {
        CopyVec64(&c, &D_800C8864->m_F8);
    }
    x = c.m_00 - o->m_0C;
    y = c.m_04 - o->m_14;
    z = c.m_08 - o->m_10;
    x = MULSHIFT(x, o->m_1C, 12);
    y = MULSHIFT(y, o->m_20, 12);
    z = MULSHIFT(z, o->m_1C, 12);
    v.m_00 = x * o->m_24 / o->m_04;
    v.m_04 = y * o->m_24 / o->m_08;
    v.m_08 = z * o->m_24 / o->m_04;
    func_800997D0(&v, &c);
    {
        int tx = v.m_00;
        int ty = v.m_04;
        int tz = v.m_08;

        IdentMat64(m);
        m->t[0] = tx;
        m->t[1] = ty;
        m->t[2] = tz;
    }
}

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_64", func_80092AD4);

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
    int m_0C; // the colour
    union {
        int w;
        struct {
            u16 uv;
            short d; // the distance to the plane clipped against
        } h;
    } m_10;
};
// A face of a model, as chunk_65 passes it
struct Face64 {
    int m_00, m_04;
    int m_08; // the colour, or with Gouraud shading the colours' address
    u16 m_0C; // the texture coordinates of the first point
    u16 m_0E; // the clut
    u16 m_10;
    u16 m_12; // the texture page
    u16 m_14, m_16;
    u32 m_18; // flags: textured (1), Gouraud shaded (4), the points less one at 27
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
int func_80092AD4(Clip64 *a, Clip64 *b, int n);
void func_80092C70(void *o, Face64 *f);
}

// The colour matrix times IR, nothing added (mvmva 1, 2, 3, 3, 0), without the nops
#define GTE_MVMVA_CIR_B() __asm__ volatile(".word 0x4A4DE012")

/* A face drawn: its points transformed, clipped against the four planes in the scratchpad
   at 0x1F800010 (dropped if all are out), projected and drawn as a fan of triangles. */
void func_80092C70(void *o, Face64 *f) {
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

    fl = f->m_18;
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

    a[0].m_10.h.uv = f->m_0C;
    a[1].m_10.h.uv = f->m_10;
    a[2].m_10.h.uv = f->m_14;
    a[3].m_10.h.uv = f->m_16;
    gour = fl & 4;
    if (gour) {
        int *c = (int *)f->m_08;
        int c0 = c[0];
        int c1 = c[1];
        a[0].m_0C = c0 & 0xF7FFFFFF;
        a[1].m_0C = c1 & 0xF7FFFFFF;
        {
            int c2 = c[2];
            int c3 = c[3];
            a[2].m_0C = c2 & 0xF7FFFFFF;
            a[3].m_0C = c3 & 0xF7FFFFFF;
        }
    } else {
        int c = f->m_08 & 0xF7FFFFFF;
        a[0].m_0C = c;
        a[1].m_0C = c;
        a[2].m_0C = c;
        a[3].m_0C = c;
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
            n = func_80092AD4(v, w, n);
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
    pk = D_800C8C70;
    tp = f->m_12;
    cl = f->m_0E;
    ot0 = D_800CBDC0;
    if (fl & 1) {
        if (gour) {
            do {
                u8 *rr;
                e = abr + 0x8BE;
                do {
                    ((GT3_64 *)pk)->len = 9;
                } while (0);
                {
                    int e0 = w->m_0C;
                    int e1 = v[0].m_0C;
                    int e2 = v[1].m_0C;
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
                ((FT3_64 *)pk)->c0 = w->m_0C;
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
                    int e0 = w->m_0C;
                    int e1 = v[0].m_0C;
                    int e2 = v[1].m_0C;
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
                ((F3_64 *)pk)->c0 = v[0].m_0C;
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
    D_800C8C70 = pk;
}
