#include "common.h"

/* The pool's objects and their links: chunk_49 cut at func_80074510, built
 * with -fno-rerun-cse-after-loop (docs/matching/issue-50-langimg-chunk49.md) */

extern "C" {
// An entry, 0xCC bytes
struct Ent49 {
    int m_00;
    int m_04;         // its kind
    u8 m_08[0xC];     // its position
    short m_14[0x10]; // its matrix
    int m_34;
    int m_38; // where it is along the track
    u8 m_3C[4];
    int m_40;
    u8 m_44[0x34];
    int m_78;
    u8 m_7C[4];
    int m_80; // bit 0: in use
    u8 m_84[0x18];
    int m_9C; // its speed
    u8 m_A0[0x2C];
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
struct Pos49 {
    u8 m_00[0x64];
    int m_64[3]; // its position
    u8 m_70[0x9C];
    int m_10C; // its lap's length
    u8 m_110[0xE4];
    int m_1F4; // its section
    int m_1F8; // its point
    u8 m_1FC[0xC];
    int m_208;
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
extern int D_800C845C; // how many sections per kind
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
Vec49 *func_800998D0(Vec49 *out, Vec49 *a, Vec49 *b);
int func_8009923C(Vec49 *v);
extern short D_800BF3A0[][2]; // sines and cosines by angle (4.12)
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
void CobjetLinkDtor49(Node49 *l, int f) asm("_._10CobjetLink");

Base49 *func_80074510(Base49 *b) {
    b->m_00 = 0;
    b->m_04 = 0;
    b->m_08 = 1;
    b->m_0C = -1;
    b->m_10 = -1;
    return b;
}

Obj49 *func_80074534(Obj49 *o) {
    o->m_34 = &D_800C8744;
    o->m_04 = 1;
    o->m_08 = 1;
    o->m_20 = 0;
    o->m_0Cf.m_a = 1;
    o->m_14 = 0;
    o->m_24 = 0;
    o->m_28 = 0;
    o->m_2C = 0;
    o->m_18 = 0;
    o->m_10 = 0;
    o->m_30 = 0;
    o->m_1C = 0;
    o->m_0Cf.m_c = 0;
    o->m_0Cf.m_d = 0;
    o->m_0Cf.m_b = 0;
    return o;
}

void func_800745AC(Obj49 *o, int f) {
    Node49 *n;
    Node49 *first;

    o->m_34 = &D_800C8744;
    n = o->m_20;
    first = n;
    if (n) {
        do {
            Node49 *next = n->m_00;

            if (n) {
                delete n;
            }
            n = next;
        } while (n != first);
    }
    if (o->m_1C) {
        delete[] o->m_1C;
        o->m_1C = 0;
    }
    o->m_20 = 0;
    if (f & 1) {
        delete o;
    }
}

void func_80074650(void) {
    D_800CB880 = D_800D6124.m_t;
    D_800CB884 = D_800D60EC;
    D_800CB874 = D_800CB870 = D_800D6128;
}

void func_80074688(void) {
    D_800CB888 = D_800D60FC;
    D_800CB878 = D_800D6100;
}

int func_800746A8(void) {
    return 0;
}

void func_800746B0(Obj49 *o, int dflt, int dir, int e, int sub) {
    Lnk49 *l;
    int v;

    o->m_24 = (&D_800CB880)[o->m_0Cf.m_b];
    if (sub != -1) {
        o->m_24 -= sub;
    }
    if (dir) {
        o->m_0Cf.m_a = dir;
    }
    l = func_80074924(o);
    o->m_2C = l;
    v = -1;
    if (l) {
        v = l->m_0C[((u32)o->m_0C >> 3) & 1];
    }
    if (v >= 0) {
        o->m_14 = v;
    } else {
        o->m_14 = dflt;
    }
    o->m_0Cf.m_e = e;
}

/* The current link set n links in from the start (or, going backwards, from
 * the end of the first run of links), then stepped while the time *t covers
 * each link's time. */
#ifdef NON_MATCHING
// Registers and the loops' layout: the original walks the backward count and the result in one register, copies n for the forward walk, and lays the time loop's test at its top (62 off).
void func_800747A8(Obj49 *o, int dir, int *t, int n) {
    if (dir) {
        o->m_0Cf.m_a = dir;
    }
    if (o->m_0Cf.m_a >= 0) {
        Lnk49 *p = (Lnk49 *)o->m_20;

        if (p && n > 0) {
            int k = n;

            do {
                p = p->m_00;
            } while (--k);
        }
        o->m_28 = p;
    } else {
        Lnk49 *h = (Lnk49 *)o->m_20;
        Lnk49 *p = h;
        int c = 0;

        if (h && !h->m_08) {
            do {
                p = p->m_00;
                c++;
            } while (!p->m_08);
        }
        c++;
        if (c > 0) {
            int k = c - (n + 1);

            p = h;
            if (p && k > 0) {
                do {
                    p = p->m_00;
                } while (--k);
            }
            o->m_28 = p;
        }
    }
    if (t) {
        int go = 1;

        while (go) {
            Lnk49 *x;
            int d;

            if (*t <= 0) {
                break;
            }
            x = func_80074924(o);
            d = x->m_0C[((u32)o->m_0C >> 3) & 1];
            if (d >= 0 && d < *t) {
                *t -= d;
                o->m_28 = x;
            } else {
                go = 0;
            }
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_49b", func_800747A8);
#endif

#ifdef NON_MATCHING
// 49 off: the mode's tests (the original's tree: == 2, < 3, == 3, which a `case 1: break;`
// gives, but with two more copies of the direction: 76 off) and the loads' order; the link
// copied to another register before its step (the original steps it in place)
/* The link |direction| steps along, the direction chosen first by the mode. */
Lnk49 *func_80074924(Obj49 *o) {
    int d = o->m_0Cf.m_a;
    int n = d < 0 ? -d : d;
    Lnk49 *r = 0;

    switch (o->m_08) {
    case 2: {
        Lnk49 *c = o->m_28;

        if ((c->m_08 && d > 0) || (c->m_04->m_08 && d < 0)) {
            o->m_0Cf.m_a = -o->m_0Cf.m_a;
        }
        break;
    }
    case 3:
        n = func_80098D1C(5) & 0xF;
        o->m_0Cf.m_a = (func_80098D1C(5) & 2) - 1;
        break;
    }
    if (n) {
        Lnk49 *l = o->m_28;

        r = l;
        // Always one step from the start: the original's. As do-whiles (n isn't 0 here) the
        // step is hoisted out of the loop and the loop is the original's empty count down.
        if (o->m_0Cf.m_a > 0) {
            do {
                r = l->m_00;
            } while (--n);
        } else if (o->m_0Cf.m_a < 0) {
            do {
                r = l->m_04;
            } while (--n);
        }
    }
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_49b", func_80074924);
#endif

/* CobjetLink's destructor: its list walked (its elements' destructors are empty). */
void CobjetLinkDtor49(Node49 *l, int f) {
    Node49 *p = l;

    if (p) {
        do {
            p = p->m_00;
        } while (p);
    }
    if (f & 1) {
        operator delete(l);
    }
}

// A GCC 2 vtable entry: the this adjustment and the function
struct VtEntry49 {
    short m_delta;
    short m_index;
    void *m_func;
};

/* An object stepped along its links by the time: when the current step's
 * time is over, on to the next link (its first and last calls through the
 * vtable), the progress at 0x10 in 16.16; again while it's past the end. */
#ifdef NON_MATCHING
// 31 off (105 before chunk_49b's -fno-rerun-cse-after-loop): the constants 2 and 1 stay in
// saved registers as in the original, but the original sets 2's first; the next link and the
// direction swap registers; the original loads 1 again for the compare of 0x08 (its 1 isn't one
// of the loop's movables, -dL) and reads 0x24 before 0x14 into other registers.
int func_80074AC8(Obj49 *o) {
    int now = (&D_800CB880)[o->m_0Cf.m_b];
    int called = 0;
    int again;
    int r;

    do {
        r = 0;
        again = 0;
        o->m_30 = 0;
        if (o->m_28 && o->m_2C) {
            Lnk49 *n = o->m_2C;
            int dir = o->m_0Cf.m_a;
            int f = 0;
            int el;

            if ((dir > 0 && n->m_08) || (dir < 0 && n->m_04->m_08)) {
                f = 1;
            }
            el = now - o->m_24;
            if (el >= o->m_14 || o->m_14 <= 0) {
                int rest = el - o->m_14;

                o->m_28 = o->m_2C;
                if (f && o->m_08 == 1) {
                    VtEntry49 *v;

                    func_800747A8(o, 0, &rest, 0);
                    v = &((VtEntry49 *)o->m_34)[4];
                    ((void (*)(void *))v->m_func)((u8 *)o + v->m_delta);
                }
                if (o->m_04 == 2 || (o->m_04 == 1 && !f)) {
                    VtEntry49 *v = &((VtEntry49 *)o->m_34)[6];

                    ((void (*)(void *, int, int, int, int))v->m_func)((u8 *)o + v->m_delta, o->m_14,
                                                                      0, called, rest);
                } else {
                    o->m_30 = (int)o->m_2C;
                    o->m_2C = 0;
                }
                if (o->m_14 <= 0) {
                    goto done;
                }
            }
            o->m_10 = ((now - o->m_24) << 16) / o->m_14;
        done:
            o->m_18 = now;
            r = o->m_2C || o->m_30;
            if (o->m_10 > 0x10000) {
                if (o->m_2C) {
                    again = 1;
                } else if (o->m_30) {
                    again = 0;
                    o->m_10 = 0x10000;
                }
            }
        }
        called = 1;
    } while (again);
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_49b", func_80074AC8);
#endif

void func_80074D20(void) {
}

void func_80074D28(void) {
}

Obj49 *func_80074D30(Obj49 *o) {
    func_80074510((Base49 *)o);
    o->m_1Cf.m_a = 1;
    o->m_1Cf.m_b = 1;
    return o;
}

void func_80074D78(Obj49 *o, int f) {
    o->m_34 = &D_800C87B4;
    func_800745AC(o, f);
}

static inline void VecCopyL49(Vec49 *d, Vec49 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

// Whether two angles differ
static inline int AngNe49(Ang49 *a, Ang49 *b) {
    int r = 0;

    if (a->x != b->x || a->y != b->y || a->z != b->z) {
        r = 1;
    }
    return r;
}

void func_80074DA0(Obj49k *o, int dflt, int dir, int e, int sub) {
    Lnk49 *k;

    if (o->m_base.m_28) {
        // A call in each branch (GCC merges their tails): one call through a chosen offset and
        // function put them in $v1 and $v0, not $a0 and $v1
        if (e) {
            VtEntry49 *v = &((VtEntry49 *)o->m_base.m_34)[4];
            ((void (*)(void *))v->m_func)((u8 *)o + v->m_delta);
        } else {
            VtEntry49 *v = &((VtEntry49 *)o->m_base.m_34)[5];
            ((void (*)(void *))v->m_func)((u8 *)o + v->m_delta);
        }
    }
    func_800746B0(&o->m_base, dflt, dir, e, sub);
    k = o->m_base.m_2C;
    if (k) {
        Lnk49 *p;
        Vec49 a, b;
        Ang49 u, t;
        int f, g;

        t = *k->m_18;
        p = o->m_base.m_28;
        func_80076504(&o->m_74.x, t.x);
        func_80076504(&o->m_74.y, t.y);
        func_80076504(&o->m_74.z, t.z);
        o->m_7C = o->m_74;
        VecCopyL49(&a, p->m_14);
        VecCopyL49(&b, k->m_14);
        f = 0;
        if (e || func_80099E3C(&o->m_50, &b)) {
            f = 1;
        }
        k->m_1Cf.m_a = f;
        if (!o->m_94) {
            u = *p->m_18;
            t = *k->m_18;
        }
        g = 0;
        if (e || o->m_94 || AngNe49(&o->m_7C, &t)) {
            g = 1;
        }
        k->m_1Cf.m_b = g;
        if (k->m_1Cf.m_lo == 1) {
            func_800758F4(o);
            if (!o->m_94) {
                func_80075A1C(o);
            }
        }
    }
}

#ifdef NON_MATCHING
// Registers (180 off, 201 without chunk_49b's -fno-rerun-cse-after-loop; the instructions all
// but two the original's): the original keeps
// &o->m_44 in $s2 through both branches and the end, a copy of it in $s1 for the eased
// position's copy, and the result in $s3 (four saved registers); GCC keeps one pointer and the
// result in $s2. With &o->m_44 in a pointer variable the frame and saved registers come out the
// original's but the object and the pointer swap registers (174 off).
struct Mat49 {
    short m[3][3];
    short pad;
    int t[3];
};
// What the moved object drives (D_800C8740): its flags, its matrix
struct Drv49 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x2C];
    Mat49 *m_34;
};
extern "C" {
extern Drv49 *D_800C8740;
void func_80075BEC(Obj49k *o, Vec49 *p0, Vec49 *p1, Ang49 *a0, Ang49 *a1, Lnk49 *k);
void func_80075588(Obj49k *o, Vec49 *p, Ang49 *a);
void func_80075468(Obj49k *o, Mat49 *out, Vec49 *a, Vec49 *b);
void func_800168A8(Drv49 *o, Ang49 *a);
void func_80016434(Drv49 *o, Ang49 *a, Vec49 *p);
void func_80016268(Drv49 *o, Ang49 *a, Vec49 *p);
int func_80075058(Obj49k *o);
}

static inline void SetTrans49(Mat49 *m, Vec49 *v) {
    int x = v->x;
    int y = v->y;
    int z = v->z;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

/* The object moved along its keys: to the next key's position and angles at once (or with no
 * time), or eased towards them (along a curve for a key of kind 1); then what it drives at
 * D_800C8740 given its matrix, or its angles and position. 1 if it moved. */
int func_80075058(Obj49k *o) {
    int r = 0;
    Mat49 m;
    Vec49 was, now;
    Vec49 p0, p1;
    Ang49 a0, a1;
    Vec49 pos;
    Ang49 ang;
    int unused[10]; // the frame's 0x28 bytes above the locals

    if (func_80074AC8(&o->m_base)) {
        Lnk49 *a;
        Lnk49 *b;

        o->m_94f.m_mat = 0;
        o->m_94f.m_pos = 0;
        o->m_98f.m_ang = 0;
        a = o->m_base.m_2C;
        b = (Lnk49 *)o->m_base.m_30;
        if (a || b) {
            Lnk49 *n = o->m_base.m_28;
            Lnk49 *k = a;
            int alone = 0;

            if (!k) {
                alone = 1;
                k = b;
            }
            VecCopyL49(&p0, n->m_14);
            VecCopyL49(&p1, k->m_14);
            if (!o->m_94) {
                a0 = *n->m_18;
                a1 = *k->m_18;
            }
            if (o->m_base.m_14 <= 0 || alone) {
                o->m_94f.m_pos = 1;
                VecCopyL49(&o->m_44, &p1);
                o->m_98f.m_ang = 1;
                o->m_74 = a1;
                r = 1;
            } else {
                if ((u32)o->m_base.m_10 > 0x10000) {
                    o->m_base.m_10 = 0x10000;
                }
                VecCopyL49(&was, &o->m_44);
                r = 1;
                {
                    int curve = k->m_1Cf.m_lo == 1;

                    if (curve) {
                        func_80075BEC(o, &p0, &p1, &a0, &a1, k);
                    } else {
                        func_80075588(o, &p1, &a1);
                    }
                }
                VecCopyL49(&now, &o->m_44);
                if (o->m_94) {
                    func_80075468(o, &m, &was, &now);
                }
            }
        }
        if (r && D_800C8740) {
            int mat = o->m_94f.m_mat;

            if (mat) {
                D_800C8740->m_04 |= 0x200;
                SetTrans49(&m, &o->m_44);
                *D_800C8740->m_34 = m;
            } else if (D_800C8740->m_34) {
                VecCopyL49(&pos, &o->m_44);
                ang = o->m_74;
                func_800168A8(D_800C8740, &ang);
                if (D_800C8740->m_04 & 0x8000) {
                    func_80016434(D_800C8740, &ang, &pos);
                } else {
                    func_80016268(D_800C8740, &ang, &pos);
                }
                if (o->m_94f.m_pos || o->m_98f.m_ang) {
                    D_800C8740->m_04 |= 0x200;
                }
            }
        }
    }
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_49b", func_80075058);
#endif
