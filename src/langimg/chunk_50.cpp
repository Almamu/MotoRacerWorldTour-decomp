#include "common.h"
#include "mulshift.h"

struct Vec50 {
    int x;
    int y;
    int z;
};

struct SVec50 {
    short x;
    short y;
    short z;
    short pad;
};

// A vtable: the entry at 0x28 (GCC 2's {delta, index, function})
struct Vt50 {
    u8 m_00[0x28];
    short m_28;
    short m_2A;
    void (*m_2C)(void *o);
};

struct Src50 {
    u8 m_00[0x14];
    Vec50 *m_14;
    SVec50 *m_18;
};

// chunk_49's Obj49 and its subclasses
struct Obj50 {
    int m_00;
    u8 m_04[0x10];
    int m_14;
    u8 m_18[8];
    int m_20;
    u8 m_24[4];
    Src50 *m_28;
    u8 m_2C[8];
    Vt50 *m_34; // the vtable
    int m_38;
    u8 m_3C[4];
    u8 *m_40;
    Vec50 m_44;
    Vec50 m_50;
    u8 m_5C[0x18];
    SVec50 m_74;
    SVec50 m_7C;
    u8 m_84[0x10];
    u8 m_94;
    u8 m_95[7];
    int m_9C;
};

// A node of the track: its next, and its position
struct Node50 {
    struct Node50 *m_00;
    struct Node50 *m_04;
    u8 m_08[0xC];
    Vec50 *m_14;
    SVec50 *m_18;
};
// A subclass between two track nodes: the halves of its ends' differences
struct Seg50 {
    u8 m_00[0x28];
    Node50 *m_28;
    Node50 *m_2C;
    u8 m_30[0x54];
    SVec50 m_84;
    SVec50 m_8C;
};

static inline void Halve50(SVec50 *v) {
    int x = v->x;
    int y = v->y;
    int z = v->z;

    v->x = x >> 1;
    v->y = y >> 1;
    v->z = z >> 1;
}

struct Mat50 {
    short m[3][3];
    short pad;
    Vec50 t;
};

// A subclass that follows the track
struct Trk50 {
    u8 m_00[0x28];
    Node50 *m_28;
    Node50 *m_2C;
    u8 m_30[8];
    Vec50 m_38; // its direction
    u8 m_44[0x18];
    Vec50 m_5C;
    Vec50 m_68;
    u8 m_74[0x20];
    int m_94;
};

struct Pad50 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x54];
    int m_5C;
};

// A mesh's polygon source (36 bytes): its colours, then its words
struct Poly50 {
    u8 m_00[4];
    u8 m_04[4];
    union {
        u32 m_08[4];
        u8 m_08c[4][4]; // as colours
    };
    s8 m_18;
    u8 m_19;
    short m_1A;
    u32 m_1C[2];
};
// A primitive of the model (28 bytes)
struct Prim50 {
    u8 m_00[8];
    union {
        u32 *m_08;
        u8 m_08c[4]; // as a colour
    };
    u8 m_0C, m_0D;
    short m_0E;
    u8 m_10, m_11;
    short m_12;
    u8 m_14, m_15, m_16, m_17;
    u32 m_18; // flags: 0x18000000, the count; 0x20004
};
struct PSrc50 {
    u8 m_00[0x14];
    Poly50 *m_14;
};
struct Shape50 {
    u8 m_00[0x1C];
    Prim50 *m_1C;
};
struct Mdl50 {
    u8 m_00[4];
    Shape50 *m_04;
};
struct MTab50 {
    Mdl50 **m_items;
};
// A mesh: its polygons copied and patched into its model's primitives
// The entry at 0x20 of a mesh's vtable
struct MVt50 {
    u8 m_00[0x20];
    short m_20;
    short m_22;
    void (*m_24)(void *o);
};
struct Msh50 {
    u8 m_00[0x10];
    int m_10; // how far from the polygons at 0x44 to the others (16.16)
    u8 m_14[0x14];
    PSrc50 *m_28;
    u8 m_2C[8];
    MVt50 *m_34;
    int m_38;
    int m_3C;
    int *m_40;
    Poly50 *m_44;
};
extern MTab50 *D_800C8C68;

extern Pad50 *D_800C8740;
extern int D_800C877C; // vtables
extern int D_800C87B4;
extern int D_800C87EC;

extern "C" {
void func_80075A1C(Seg50 *o);
void func_80076948(Msh50 *o);
int func_8007702C(Msh50 *o, PSrc50 *s, Mdl50 *m);
int func_80076E20(Msh50 *o, PSrc50 *s, Mdl50 *m);
void func_80076BD8(Msh50 *o);
void func_80076658(Msh50 *o, int a, int b, int c, int d);
void func_80015E04(Prim50 *p);
void func_800746B0(Msh50 *o, int a, int b, int c, int d);
Obj50 *func_80074510(Obj50 *o);
Obj50 *func_80074534(Obj50 *o);
void func_800745AC(Obj50 *o, int f);
Obj50 *func_80074D30(Obj50 *o);
void func_80074D78(Obj50 *o, int f);
void func_80075058(Obj50 *o);
Obj50 *func_80075440(void);
Vec50 *func_800998D0(Vec50 *d, Vec50 *a, Vec50 *b);
int func_80099DF8(Vec50 *a, Vec50 *b);
Mat50 *func_80097D08(Mat50 *m, Vec50 *a, Vec50 *b);
void func_80099D48(Vec50 *v, int s);
void func_80075468(Trk50 *o, Mat50 *out, Vec50 *a, Vec50 *b);
void func_800758F4(Trk50 *o);
void func_80076390(Obj50 *o);
void func_80076420(Obj50 *o);
Obj50 *func_80076468(Obj50 *o);
void func_800764BC(Obj50 *o);
void func_80076504(short *a, short b);
void func_80076568(Obj50 *o, int f);
Obj50 *func_80076588(Obj50 *o);
Obj50 *func_800765B4(Obj50 *o);
void func_80076600(Obj50 *o, int f);
}

static inline void VecCopyL50(Vec50 *d, Vec50 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

Obj50 *func_80075440(void) {
    return func_80074D30((Obj50 *)operator new(0x20));
}

/* A matrix looking from a to b (or along the last direction). */
void func_80075468(Trk50 *o, Mat50 *out, Vec50 *a, Vec50 *b) {
    Vec50 z;
    Vec50 d;
    Vec50 *pz = &z;
    Vec50 *pd = &d;

    pz->x = 0;
    pz->y = 0;
    pz->z = 0;
    func_800998D0(pd, b, a);
    if (func_80099DF8(pd, pz)) {
        VecCopyL50(&d, &o->m_38);
    }
    if (!func_80099DF8(pd, pz)) {
        Mat50 m;

        func_80097D08(&m, pz, pd);
        *out = m;
        o->m_94 = (o->m_94 & ~0xF00) | 0x100;
    }
    VecCopyL50(&o->m_38, &d);
}

// An object moved to a position and a turn, by m_10 (16.16) of the way
struct Mov50 {
    u8 m_00[0x10];
    int m_10;
    u8 m_14[0x14];
    Node50 *m_28; // the track node it leaves
    u8 m_2C[0x18];
    Vec50 m_44; // the position it moves to
    Vec50 m_50; // its position
    Vec50 m_5C; // the curve's directions at its two ends (func_800758F4)
    Vec50 m_68;
    SVec50 m_74; // the turn it moves to
    SVec50 m_7C; // its turn
    SVec50 m_84; // the turn's at its two ends (func_80075A1C)
    SVec50 m_8C;
    union {
        s8 m_94b; // set: it doesn't turn
        int m_94;
    };
    int m_98;
};
extern "C" {
int func_80099E3C(Vec50 *a, Vec50 *b);
Vec50 *func_80099834(Vec50 *v, Vec50 *a);
Vec50 *func_80099898(Vec50 *d, Vec50 *a, Vec50 *b);
Vec50 *func_800997D0(Vec50 *v, Vec50 *a);
void func_80075588(Mov50 *o, Vec50 *v, SVec50 *a);
void func_80075BEC(Mov50 *o, Vec50 *p0, Vec50 *p1, SVec50 *a0, SVec50 *a1, Node50 *k);
}

#ifdef NON_MATCHING
// 98 off, 47 aligned since group 4z's greedy sweep (four `do { } while (0)`s and two swaps), from 63.
// The position half matches; the turn's differs (116 off; 63 aligned, 13 instructions short):
// the turn read into ints before the copy of the old turn, and the products' inputs as ints, give
// the original's signed loads and sign extensions. Left: the original sign-extends each product
// before storing it (`int r = (short)MULSHIFT(...)` gives that, 68 aligned, but its sums then
// load the old turn unsigned), reads the copy's x once into a register and its y and z through a
// pointer to the copy as lhu + sll/sra (each time, the add back too), and the turn's first read
// isn't taken from the compare before it (ours loads a->x again in the compare's delay slot).
/* The object's next position, m_10 of the way from its position to v, and the same for its turn
 * to a (the flags at 0x94 and 0x98 marked). */
void func_80075588(Mov50 *o, Vec50 *v, SVec50 *a) {
    if (func_80099E3C(v, &o->m_50)) {
        Vec50 d;
        Vec50 p;
        Vec50 q;

        d = o->m_50;
        func_80099834(v, &d);
        {
            int k = o->m_10;

            p.x = MULSHIFT(k, v->x, 16);
            p.y = MULSHIFT(k, v->y, 16);
            p.z = MULSHIFT(k, v->z, 16);
        }
        func_80099898(&q, &o->m_50, &p);
        VecCopyL50(&o->m_44, &q);
        func_800997D0(v, &d);
        o->m_94 = (o->m_94 & 0xFFFF0FFF) | 0x1000;
    }
    if (!o->m_94b) {
        int ch = 0;
        SVec50 *c = &o->m_7C;

        if (a->x != c->x || a->y != c->y || a->z != c->z) {
            ch = 1;
        }
        if (ch) {
            SVec50 t;
            SVec50 r;
            SVec50 u;

            int x = a->x;
            int y = a->y;
            int z = a->z;

            t = o->m_7C;
            do {
                x -= t.x;
            } while (0);
            do {
                y -= t.y;
            } while (0);
            do {
                z -= t.z;
            } while (0);
            a->x = x;
            a->y = y;
            a->z = z;
            {
                int k = o->m_10;

                r.x = MULSHIFT(k, (int)a->x, 16);
                r.y = MULSHIFT(k, (int)a->y, 16);
                r.z = MULSHIFT(k, (int)a->z, 16);
            }
            do {
                u.y = c->y + r.y;
            } while (0);
            u.z = c->z + r.z;
            u.x = c->x + r.x;
            o->m_74 = u;
            do {
                a->x += t.x;
            } while (0);
            a->z += t.z;
            a->y += t.y;
            o->m_98 = (o->m_98 & 0xFF000000) | 1;
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_50", func_80075588);
#endif

/* Its two directions along the track, normalized. */
void func_800758F4(Trk50 *o) {
    Node50 *a = o->m_28;
    Node50 *b = o->m_2C;
    Node50 *c = b->m_00;
    Vec50 p0;
    Vec50 p1;
    Vec50 p2;
    Vec50 p3;
    Vec50 t;

    VecCopyL50(&p0, a->m_04->m_14);
    VecCopyL50(&p1, a->m_14);
    VecCopyL50(&p2, b->m_14);
    VecCopyL50(&p3, c->m_14);
    func_800998D0(&t, &p2, &p0);
    VecCopyL50(&o->m_5C, &t);
    func_800998D0(&t, &p3, &p1);
    VecCopyL50(&o->m_68, &t);
    func_80099D48(&o->m_5C, 1);
    func_80099D48(&o->m_68, 1);
}

/* Half the differences between the segment's ends' neighbours, kept at 0x84 and 0x8C (the
 * differences in ints, read into them first, so the halves are read as signed). */
void func_80075A1C(Seg50 *o) {
    Node50 *p = o->m_28;
    Node50 *q = o->m_2C;
    Node50 *pp = p->m_04;
    Node50 *qn = q->m_00;
    SVec50 a, b, c, d, t;

    a = *pp->m_18;
    b = *p->m_18;
    c = *q->m_18;
    d = *qn->m_18;
    {
        int x1 = c.x;
        int y1 = c.y;
        int z1 = c.z;
        int x2 = d.x;
        int y2 = d.y;
        int z2 = d.z;

        x1 -= a.x;
        y1 -= a.y;
        z1 -= a.z;
        x2 -= b.x;
        y2 -= b.y;
        z2 -= b.z;
        t.x = x1;
        t.y = y1;
        t.z = z1;
        o->m_84 = t;
        t.x = x2;
        t.y = y2;
        t.z = z2;
        o->m_8C = t;
    }
    Halve50(&o->m_84);
    Halve50(&o->m_8C);
}

#ifdef NON_MATCHING
// 404 off, 290 aligned since group 4z's greedy sweep (swaps of the MULSHIFTs, three `do`s, a split), from 363.
// Compiled C, not hand-written (its `sub`s are MULSHIFT's). 363 off aligned, 3 instructions long:
// the turn's sums in ints (each partial sum stored from an int) give the original's sign
// extension of every product and partial sum (`s.x = a.x + b.x` alone is narrowed to a 16-bit add,
// no extensions), and the turn's inputs as ints its lh loads. Left: the original adds all nine
// before storing any; it loads m_10 twice (for u and t) and keeps a0 in $fp from the start, its
// sums' address arguments are spilled to the stack, and the temporaries take $s1/$s2 where ours
// take $t7/$s7 (o and the blend weights then move one register up).
/* The object's next position and turn on the curve from p0 to p1 (and a0 to a1), m_10 of the way
 * along: the cubic Hermite blend of the ends and the directions at them (27-bit fractions). */
void func_80075BEC(Mov50 *o, Vec50 *p0, Vec50 *p1, SVec50 *a0, SVec50 *a1, Node50 *k) {
    Node50 *na = o->m_28->m_04;
    Node50 *nb;
    Vec50 pa;
    Vec50 pb;
    SVec50 sa;
    SVec50 sb;
    int h00, h01, h10, h11;

    VecCopyL50(&pa, na->m_14);
    nb = k->m_00;
    pb = *nb->m_14;
    sa = *na->m_18;
    sb = *nb->m_18;
    {
        int u = o->m_10 << 11;
        int t = o->m_10;
        int tt = MULSHIFT(t, t, 2);
        int ttt = MULSHIFT(t, tt, 19);

        tt >>= 3;
        h00 = ttt * 2 - tt * 3 + 0x8000000;
        h01 = tt * 3 - ttt * 2;
        h10 = ttt - tt * 2 + u;
        h11 = ttt - tt;
    }
    {
        Vec50 r;
        Vec50 a, b, c, d;
        Vec50 s3, s2, s1;

        a.x = MULSHIFT(p0->x, h00, 27);
        a.y = MULSHIFT(p0->y, h00, 27);
        b.x = MULSHIFT(p1->x, h01, 27);
        b.y = MULSHIFT(p1->y, h01, 27);
        a.z = MULSHIFT(p0->z, h00, 27);
        c.x = MULSHIFT(o->m_5C.x, h10, 27);
        c.y = MULSHIFT(o->m_5C.y, h10, 27);
        b.z = MULSHIFT(p1->z, h01, 27);
        d.x = MULSHIFT(o->m_68.x, h11, 27);
        d.y = MULSHIFT(o->m_68.y, h11, 27);
        c.z = MULSHIFT(o->m_5C.z, h10, 27);
        d.z = MULSHIFT(o->m_68.z, h11, 27);
        func_80099898(&s1, &a, &b);
        func_80099898(&s2, &s1, &c);
        func_80099898(&s3, &s2, &d);
        r = s3;
        VecCopyL50(&o->m_44, &s3);
    }
    o->m_94 = (o->m_94 & 0xFFFF0FFF) | 0x1000;
    if (!o->m_94b) {
        SVec50 r;
        SVec50 a, b, c, d;
        SVec50 s3, s2, s1;

        a.x = MULSHIFT((int)a0->x, h00, 27);
        a.y = MULSHIFT((int)a0->y, h00, 27);
        b.x = MULSHIFT((int)a1->x, h01, 27);
        a.z = MULSHIFT((int)a0->z, h00, 27);
        do {
            b.y = MULSHIFT((int)a1->y, h01, 27);
        } while (0);
        b.z = MULSHIFT((int)a1->z, h01, 27);
        c.x = MULSHIFT((int)o->m_84.x, h10, 27);
        c.y = MULSHIFT((int)o->m_84.y, h10, 27);
        c.z = MULSHIFT((int)o->m_84.z, h10, 27);
        d.x = MULSHIFT((int)o->m_8C.x, h11, 27);
        do {
            d.y = MULSHIFT((int)o->m_8C.y, h11, 27);
        } while (0);
        d.z = MULSHIFT((int)o->m_8C.z, h11, 27);
        {
            int x = a.x + b.x;
            int y = a.y + b.y;
            int z = a.z + b.z;

            s1.x = x;
            s1.y = y;
            s1.z = z;
        }
        {
            int x = s1.x;
            x += c.x;
            int y = s1.y + c.y;
            int z = s1.z + c.z;

            s2.y = y;
            s2.x = x;
            do {
                s2.z = z;
            } while (0);
        }
        {
            int x = s2.x + d.x;
            int y = s2.y;
            do {
                y += d.y;
            } while (0);
            int z = s2.z + d.z;

            s3.x = x;
            s3.y = y;
            s3.z = z;
        }
        r = s3;
        o->m_74 = r;
        o->m_98 = (o->m_98 & 0xFF000000) | 1;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_50", func_80075BEC);
#endif

/* Its position and angles taken from its source, then its method at 0x28. */
void func_80076390(Obj50 *o) {
    Src50 *src = o->m_28;

    if (src) {
        VecCopyL50(&o->m_44, src->m_14);
        o->m_74 = *src->m_18;
        o->m_34->m_2C((u8 *)o + o->m_34->m_28);
    }
}

/* The current position and angles kept as the last ones. */
void func_80076420(Obj50 *o) {
    VecCopyL50(&o->m_50, &o->m_44);
    o->m_7C = o->m_74;
}

Obj50 *func_80076468(Obj50 *o) {
    func_80074534(o);
    o->m_34 = (Vt50 *)&D_800C87B4;
    o->m_94 = 0;
    o->m_34 = (Vt50 *)&D_800C877C;
    o->m_00 = 4;
    o->m_9C = -1;
    return o;
}

void func_800764BC(Obj50 *o) {
    Pad50 *p = D_800C8740;

    if (p->m_04 & 0x8000) {
        p->m_5C = o->m_9C;
    }
    func_80075058(o);
}

/* An angle brought within half a turn of b (in 4096ths). */
void func_80076504(short *a, short b) {
    // The loop through a copy of the pointer keeps the angle in $a2 and the test after it reads
    // that register; the limit in a variable gives its addiu and slt (with a alone GCC reloads
    // the angle after the loop, and compares with slti)
    int h = 0x800;
    short *p = a;

    while (b < *p) {
        *p -= 0x1000;
    }
    if (h < b - *a) {
        *a += 0x1000;
    }
}

void func_80076568(Obj50 *o, int f) {
    func_80074D78(o, f);
}

Obj50 *func_80076588(Obj50 *o) {
    func_80074510(o);
    o->m_14 = 0;
    return o;
}

Obj50 *func_800765B4(Obj50 *o) {
    func_80074534(o);
    o->m_34 = (Vt50 *)&D_800C87EC;
    o->m_00 = 1;
    o->m_38 = -1;
    o->m_20 = 0;
    o->m_40 = 0;
    return o;
}

void func_80076600(Obj50 *o, int f) {
    o->m_34 = (Vt50 *)&D_800C87EC;
    if (o->m_40) {
        delete[] o->m_40;
        o->m_40 = 0;
    }
    func_800745AC(o, f);
}

void func_80076658(Msh50 *o, int a, int b, int c, int d) {
    if (o->m_28) {
        if (c) {
            o->m_34->m_24((char *)o + o->m_34->m_20);
        } else {
            int i = o->m_3C - 1;
            Poly50 *poly = &o->m_44[i];
            int *idx = &o->m_40[i];
            u32 *c0 = poly->m_08;
            Prim50 *prims = D_800C8C68->m_items[o->m_38]->m_04->m_1C;
            Poly50 *src = &o->m_28->m_14[i];

            do {
                Prim50 *p = &prims[*idx];
                int k;

                p->m_12 = src->m_18;
                p->m_0E = src->m_1A;
                func_80015E04(p);
                if ((p->m_18 & 0x20004) == 0x20000) {
                    *c0 &= 0xFF000000;
                    *c0 |= (u32)p->m_08 & 0xFFFFFF;
                }
                k = (p->m_18 & 0x18000000) >> 27;
                do {
                    u8 *ca, *cb;

                    if ((p->m_18 & 0x20004) == 0x20004) {
                        ((u32 *)poly)[k + 2] &= 0xFF000000;
                        ((u32 *)poly)[k + 2] |= p->m_08[k] & 0xFFFFFF;
                    }
                    cb = &poly->m_00[k];
                    ca = cb;
                    cb += 4;
                    switch (k) {
                    case 0:
                        *ca = p->m_0C;
                        *cb = p->m_0D;
                        break;
                    case 1:
                        *ca = p->m_10;
                        *cb = p->m_11;
                        break;
                    case 2:
                        *ca = p->m_14;
                        *cb = p->m_15;
                        break;
                    case 3:
                        *ca = p->m_16;
                        *cb = p->m_17;
                        break;
                    }
                } while (--k >= 0);
                src--;
                c0 -= 9;
                poly--;
                idx--;
            } while (--i >= 0);
        }
    }
    func_800746B0(o, a, b, c, d);
}

void func_80076948(Msh50 *o) {
    if (o->m_28) {
        int i = o->m_3C - 1;
        Poly50 *dst = &o->m_44[i];
        Poly50 *poly = &o->m_28->m_14[i];
        Prim50 *prims = D_800C8C68->m_items[o->m_38]->m_04->m_1C;
        int *idx = &o->m_40[i];

        do {
            Prim50 *p;
            u32 f;
            int k;

            *dst = *poly;
            p = &prims[*idx];
            f = p->m_18;
            if ((f & 0x20004) == 0x20000) {
                p->m_08 = (u32 *)((u32)p->m_08 & 0xFF000000);
                p->m_08 = (u32 *)((u32)p->m_08 | (poly->m_08[0] & 0xFFFFFF));
            }
            k = (f & 0x18000000) >> 27;
            do {
                u8 a, b;

                if ((p->m_18 & 0x20004) == 0x20004) {
                    p->m_08[k] &= 0xFF000000;
                    p->m_08[k] |= ((u32 *)poly)[k + 2] & 0xFFFFFF;
                }
                a = poly->m_00[k];
                b = poly->m_04[k];
                switch (k) {
                case 0:
                    p->m_0C = a;
                    p->m_0D = b;
                    break;
                case 1:
                    p->m_10 = a;
                    p->m_11 = b;
                    break;
                case 2:
                    p->m_14 = a;
                    p->m_15 = b;
                    break;
                case 3:
                    p->m_16 = a;
                    p->m_17 = b;
                    break;
                }
            } while (--k >= 0);
            dst--;
            poly--;
            idx--;
        } while (--i >= 0);
    }
}

/* The mesh's polygons given its model's primitives' colours and UVs (func_80076E20 the other
 * way round). */
void func_80076BD8(Msh50 *o) {
    int i = o->m_3C - 1;
    Poly50 *poly = &o->m_44[i];
    Prim50 *prims = D_800C8C68->m_items[o->m_38]->m_04->m_1C;
    int *idx = &o->m_40[i];
    u32 *c0 = poly->m_08;

    do {
        Prim50 *p = &prims[*idx];
        int k;

        if ((p->m_18 & 0x20004) == 0x20000) {
            *c0 &= 0xFF000000;
            *c0 |= (u32)p->m_08 & 0xFFFFFF;
        }
        k = (p->m_18 & 0x18000000) >> 27;
        do {
            u8 *ca, *cb;

            if ((p->m_18 & 0x20004) == 0x20004) {
                ((u32 *)poly)[k + 2] &= 0xFF000000;
                ((u32 *)poly)[k + 2] |= p->m_08[k] & 0xFFFFFF;
            }
            // k + poly, then + 4: the original adds the index first (poly->m_04 + k gives poly + k
            // shared with ca, then + 4 in another order).
            cb = &((u8 *)k)[(int)poly];
            cb += 4;
            ca = &poly->m_00[k];
            switch (k) {
            case 0:
                *cb = p->m_0C;
                *ca = p->m_0D;
                break;
            case 1:
                *cb = p->m_10;
                *ca = p->m_11;
                break;
            case 2:
                *cb = p->m_14;
                *ca = p->m_15;
                break;
            case 3:
                *cb = p->m_16;
                *ca = p->m_17;
                break;
            }
        } while (--k >= 0);
        c0 -= 9;
        poly--;
        idx--;
    } while (--i >= 0);
}

/* The model's primitives given s's polygons' colours and UVs. */
int func_80076E20(Msh50 *o, PSrc50 *s, Mdl50 *m) {
    int i = o->m_3C - 1;
    Poly50 *a = &s->m_14[i];
    int *idx = &o->m_40[i];
    Prim50 *prims = m->m_04->m_1C;

    do {
        Prim50 *p = &prims[*idx];
        int k;

        if ((p->m_18 & 0x20004) == 0x20000) {
            *(u32 *)&p->m_08 &= 0xFF000000;
            *(u32 *)&p->m_08 |= a->m_08[0] & 0xFFFFFF;
        }
        k = (p->m_18 & 0x18000000) >> 27;
        do {
            u8 ca, cb;

            if ((p->m_18 & 0x20004) == 0x20004) {
                p->m_08[k] &= 0xFF000000;
                p->m_08[k] |= ((u32 *)a)[k + 2] & 0xFFFFFF;
            }
            ca = a->m_00[k];
            cb = a->m_04[k];
            switch (k) {
            case 0:
                p->m_0C = ca;
                p->m_0D = cb;
                break;
            case 1:
                p->m_10 = ca;
                p->m_11 = cb;
                break;
            case 2:
                p->m_14 = ca;
                p->m_15 = cb;
                break;
            case 3:
                p->m_16 = ca;
                p->m_17 = cb;
                break;
            }
        } while (--k >= 0);
        a--;
        idx--;
    } while (--i >= 0);
    return 1;
}

/* The model's primitives given the colours between s's polygons and the mesh's, by its 0x10. */
// Each colour is b + (a - b) * t / 0x10000 written out, b's read first: an inline taking a and b
// evaluates a's address first, and the loop's pointers into b then come after a's. The corners'
// colours go through their words' addresses (((u8 *)&a->m_08[k])[j]), which keeps a + k * 4 + 8
// for the first byte and a + k * 4 for the others, as the original. b is declared and stepped
// before a, which gives its pointers the original's registers.
int func_8007702C(Msh50 *o, PSrc50 *s, Mdl50 *m) {
    int i = o->m_3C - 1;
    Poly50 *b = &o->m_44[i];
    Poly50 *a = &s->m_14[i];
    int *idx = &o->m_40[i];
    Prim50 *prims = m->m_04->m_1C;

    do {
        Prim50 *p = &prims[*idx];
        u32 f;
        int k;
        int c = a->m_18; // stored as read (the original's sh of the loaded byte)

        if (c == 0x40) {
            p->m_12 = c;
            func_80015E04(p);
        }
        f = p->m_18;
        if ((f & 0x20004) == 0x20000) {
            p->m_08c[0] = b->m_08c[0][0] + (a->m_08c[0][0] - b->m_08c[0][0]) * o->m_10 / 0x10000;
            p->m_08c[1] = b->m_08c[0][1] + (a->m_08c[0][1] - b->m_08c[0][1]) * o->m_10 / 0x10000;
            p->m_08c[2] = b->m_08c[0][2] + (a->m_08c[0][2] - b->m_08c[0][2]) * o->m_10 / 0x10000;
        }
        k = (f & 0x18000000) >> 27;
        do {
            u8 ca, cb;

            if ((p->m_18 & 0x20004) == 0x20004) {
                ((u8 *)&p->m_08[k])[0] =
                    ((u8 *)&b->m_08[k])[0] +
                    (((u8 *)&a->m_08[k])[0] - ((u8 *)&b->m_08[k])[0]) * o->m_10 / 0x10000;
                ((u8 *)&p->m_08[k])[1] =
                    ((u8 *)&b->m_08[k])[1] +
                    (((u8 *)&a->m_08[k])[1] - ((u8 *)&b->m_08[k])[1]) * o->m_10 / 0x10000;
                ((u8 *)&p->m_08[k])[2] =
                    ((u8 *)&b->m_08[k])[2] +
                    (((u8 *)&a->m_08[k])[2] - ((u8 *)&b->m_08[k])[2]) * o->m_10 / 0x10000;
            }
            ca = b->m_00[k] + (a->m_00[k] - b->m_00[k]) * o->m_10 / 0x10000;
            cb = b->m_04[k] + (a->m_04[k] - b->m_04[k]) * o->m_10 / 0x10000;
            switch (k) {
            case 0:
                p->m_0C = ca;
                p->m_0D = cb;
                break;
            case 1:
                p->m_10 = ca;
                p->m_11 = cb;
                break;
            case 2:
                p->m_14 = ca;
                p->m_15 = cb;
                break;
            case 3:
                p->m_16 = ca;
                p->m_17 = cb;
                break;
            }
        } while (--k >= 0);
        b--;
        a--;
        idx--;
    } while (--i >= 0);
    return 1;
}
