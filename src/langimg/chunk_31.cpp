#include "common.h"
#include "mulshift.h"

/* A bike's state, the race's bikes (docs/matching/issue-32-langimg-chunk31.md) */

extern "C" {
struct Vec31 {
    int x;
    int y;
    int z;
};
// Four shorts, 2-aligned
struct SVec31 {
    short x;
    short y;
    short z;
    short pad;
};
// A vtable's entry
struct VtEntry31 {
    short m_delta;
    short m_index;
    void *m_func;
};
// A bike's model, an object with a virtual destructor (its vtable at 0x50)
struct Def31 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x3C];
    u8 m_44;
    u8 m_45[0xB];
    VtEntry31 *m_50;
    u8 m_54[0x10];
    Vec31 m_64;
    SVec31 m_70;
    u8 m_78[0x1A8];
    void *m_220[5];
};
// A virtual destructor called with 3 (destroy and free)
#define VDELETE31(p) \
    ((void (*)(void *, int))(p)->m_50[1].m_func)((char *)(p) + (p)->m_50[1].m_delta, 3)
// A matrix: 3x3 shorts and a translation
struct Mat31 {
    short m[3][3];
    short pad;
    Vec31 t;
};
// A bike, 0x568 bytes
struct Bike31 {
    int m_00; // flags; bits 1-5: a mode
    u8 m_04[4];
    short m_08; // its slot
    short m_0A;
    short m_0C;
    u8 m_0E[0x1E];
    int m_2C;
    Def31 *m_30;
    int m_34;
    u8 m_38[8];
    s8 m_40; // a lap's index
    u8 m_41[2];
    s8 m_43;
    u8 m_44[4];
    int m_48;
    void *m_4C;
    int m_50;
    u8 m_54[0x74]; // freed by func_80081EC8
    u8 m_C8[0xC3]; // freed by func_80081EC8
    u8 m_18B;
    u8 m_18C[0x18C];
    int m_318;
    int m_31C;
    s8 m_320;
    u8 m_321[3];
    u8 m_324;
    u8 m_325[2];
    s8 m_327;
    u8 m_328[0x9C];
    int m_3C4;
    u8 m_3C8[0x178];
    int m_540;
    int m_544;
    Vec31 m_548;
    SVec31 m_554;
    int m_55C;
    int m_560;
    int m_564;
};
struct Pair31 {
    int m_00;
    int m_04;
};
// The race's lap data
struct Lap31 {
    int m_00;
};
struct Run31 {
    int m_00;
    u8 m_04[8];
    int m_0C;
    u8 m_10[6];
    short m_16;
    int m_18[5]; // the bikes in order
    int m_2C[5];
    int m_40[5];
    int m_54[5][8]; // each bike's lap times
    int m_F4[5][8];
    int m_194[5];
    Pair31 m_1A8[5][8];
    Bike31 m_2E8[5];
    u8 m_1DF0[4];
    int m_1DF4;
    u8 m_1DF8[0x10];
    int m_1E08; // the race's kind
    int m_1E0C;
    int m_1E10;
    int m_1E14[2];
    int m_1E1C[2];
    s8 m_1E24[2]; // the bikes of mode 1
    s8 m_1E26[5]; // of mode 2
    s8 m_1E2B[1]; // of mode 3
    int m_1E2C;   // how many of each
    int m_1E30;
    int m_1E34;
    u8 m_1E38;
    s8 m_1E39;
    short m_1E3A;
    Lap31 *m_1E3C;
    u8 m_1E40[0x118];
    Def31 *m_1F58;
};
struct Opt31 {
    u8 m_00[0x304];
    int m_304;
};
extern Opt31 *D_800C5E14;
int func_800A0420(Lap31 *l, int t, void *p, int a, int b);
int func_80050D7C(Run31 *r, int k);
void func_8004FE88(Run31 *r);
extern char D_800C6714[]; // "Moto %d"
extern char D_800C671C[]; // "Moto X"
int sprintf(char *s, const char *f, ...);
void func_80050A4C(Run31 *r);
// The track: its segments' starts and lengths
struct Trk31 {
    u8 m_00[0x14];
    short m_14;
    u8 m_16[0x1E6E];
    int m_1E84[16];
    int m_1EC4[16];
    u8 m_1F04[0x20];
    short m_1F24;
    short m_1F26;
    u8 m_1F28[0x23];
    s8 m_1F4B;
};
// A segment
struct Seg31 {
    u8 m_00[2];
    s8 m_02;
    u8 m_03[5];
    int m_08;
};
// What moves along it
struct Mob31 {
    u8 m_00[0x10];
    int m_10;
    int m_14;
    int m_18;
    u8 m_1C[4];
    short m_20;
    short m_22;
    u8 m_24[0x18];
    short m_3C;
    short m_3E;
};
void func_8005044C(Trk31 *t, Mob31 *o, Seg31 *s, int d);
Def31 *func_800508B4(void *a, const char *name, int kind);
Def31 *func_80064340(void *p);
Def31 *func_80024064(void *p);
void func_80016144(Def31 *o, Vec31 *v, SVec31 *r, int a);
void func_80016268(Def31 *o, SVec31 *r, Vec31 *v);
void *func_8001A62C(void *p);
// CName::Set(const char *)
void CName_Set31(Def31 *o, const char *s) asm("Set__5CNamePCc");
// What func_8004F6C8 sets a matrix from
struct Pos31 {
    u8 m_00[0x20];
    Mat31 m_20;
    u8 m_40[0xB8];
    Vec31 m_F8;
};
// The object a vtable call returns
struct Got31 {
    u8 m_00[0x9C];
    Pos31 *m_9C;
};
struct Sys31 {
    u8 m_00[0x68];
    VtEntry31 *m_68;
};
// The menu-like object of func_8004F76C
struct Two31 {
    u8 m_00[0xBC];
    int m_BC[2];
    u8 m_C4[0x3C4];
    int m_488[2];
    u8 m_490[0xC];
    u8 m_49C[2][0x184];
};
struct Ctl31 {
    u8 m_00[0x3E8];
    int m_3E8;
};
// An entry of D_800C9EE0's table
struct Ent31 {
    int m_00;
    u8 m_04[4];
    u8 m_08[0xC];
};
extern int D_800C8868;
extern int *D_800C9EF0;
extern Ent31 *D_800C9EE0;
extern int D_800D5FAC; // a table of 5
void func_80097E4C(void *a, int x, int y, int z);
int func_80050EBC(int k);
void func_80033E4C(int a, Bike31 *b);
void func_800505BC(Run31 *r);
void func_8005108C(u8 *p, int v);
void func_8004F828(int a, int b);
int func_8004FFAC(int *a, int *b);
int func_8004FFC8(int *a, int *b);
int func_80050F1C(int *a, int *b);
void func_8004FE38(void *a, u8 *b, int c);
void func_80051094(Bike31 *b);
void func_80050F38(Run31 *r);
void func_80051060(Bike31 *b, Ctl31 *c);
void func_8004FE58(void *a, short *v);
void func_80050E88(int i);
int func_8005102C(Run31 *r, int k);
void func_80051114(Bike31 *b);
void func_800510B4(Bike31 *b, int k);
void func_80050850(Run31 *r, int load);
void func_8005148C(Bike31 *b, int v);
extern Sys31 *D_800C886C;
void func_800788D8(Pos31 *p);
void func_8007857C(Pos31 *p);
void func_8001DA44(void *a, Mat31 *m);
void func_80081EC8(void *p);
int func_80050EBC(int k);
void func_8004F6C8(Two31 *o, Pos31 *p, void *m);
void func_8004F76C(Two31 *o);
void func_80050F5C(Run31 *r);
void func_80050CA4(Run31 *r);
void qsort(void *base, int n, int size, int (*cmp)(int *, int *));
// Eight bytes a bike
struct Slot31 {
    u8 m_00;
    u8 m_01[7];
};
// Both named for their fifth entry (the bikes are walked from the last)
extern Slot31 D_800D5E69;
extern int D_800D5F68;
struct Wk31;
int func_8004F908(void *o, Vec31 *v, struct Wk31 *c, Vec31 *n);
Vec31 *func_80099834(Vec31 *v, Vec31 *a);
int func_80099B88(Vec31 *a, Vec31 *b);
Vec31 *func_800996D4(Vec31 *d, int k, Vec31 *s);
Vec31 *func_8009975C(Vec31 *d, Vec31 *s, int k);
Vec31 *func_800997D0(Vec31 *v, Vec31 *a);
// A model's animation: its channels (0x80 bytes each)
struct Chan31 {
    u8 m_00[0x1C];
    Vec31 m_1C; // its position
    u8 m_28[0x58];
};
struct Shape31 {
    u8 m_00[0x1C];
    short m_1C; // its points' shift
};
// A bike's model and its box
struct Box31 {
    u8 m_00[0x13C];
    Vec31 m_13C; // the box's lowest corner
    Vec31 m_148; // the highest
    u8 m_154[0x150];
    Mat31 m_2A4;
    u8 m_2C4[0x68];
    Shape31 *m_32C;
    Chan31 *m_330;
};
extern short
    D_800C6724; // the channels at the box's corners (eight; a scalar for its address in one register)
Vec31 *func_800998D0(Vec31 *d, Vec31 *a, Vec31 *b);
Vec31 *func_80098768(Mat31 *m, Vec31 *v, Vec31 *out);
void func_80098E9C(Vec31 *v);
Vec31 *func_80099CB0(Vec31 *out, Vec31 *a, Vec31 *b);
Vec31 *func_80099DCC(Vec31 *out, Vec31 *in, int shift);
Mat31 *func_80098178(Mat31 *d, Mat31 *s);
Mat31 *func_80098674(Mat31 *a, Mat31 *b, Mat31 *out);
void func_8009887C(Vec31 *in, Vec31 *out);
Vec31 *func_80099D74(Vec31 *v, int shift);
void func_80098DD4(Vec31 *lo, Vec31 *v);
void func_80098E38(Vec31 *hi, Vec31 *v);
void func_8005114C(Box31 *o, Mat31 *out, int pad);
int func_8004F83C(void *o, Vec31 *v, int c);
void func_800507B0(Run31 *r);
}

// A matrix's translation set, all three loads first
static inline void SetTrans31(Mat31 *m, Vec31 *v) {
    int x = v->x;
    int y = v->y;
    int z = v->z;

    m->t.x = x;
    m->t.y = y;
    m->t.z = z;
}

static inline void VecCopyL31(Vec31 *d, Vec31 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

/* A matrix from p's rotation and position, passed to func_8001DA44. */
void func_8004F6C8(Two31 *o, Pos31 *p, void *m) {
    Mat31 t;

    func_800788D8(p);
    func_8007857C(p);
    t = p->m_20;
    SetTrans31(&t, &p->m_F8);
    func_8001DA44(m, &t);
}

void func_8004F76C(Two31 *o) {
    int i = 0;
    u8 *m = o->m_49C[0];
    int *id = o->m_BC;
    int *f = o->m_488;

    for (; i < 2; i++) {
        if (*f & 1) {
            VtEntry31 *e = &D_800C886C->m_68[14];
            Got31 *g = ((Got31 * (*)(void *, int)) e->m_func)((char *)D_800C886C + e->m_delta, *id);

            if (g->m_9C) {
                func_8004F6C8(o, g->m_9C, m);
            }
        }
        m += 0x184;
        id++;
        f++;
    }
}

void func_8004F828(int a, int b) {
    D_800C8868 = b + 0x40;
}

/* v moved by func_8004F908; when it hit (bit 1), pushed back out along the normal, flat. */
int func_8004F83C(void *o, Vec31 *v, int c) {
    Vec31 d;
    Vec31 n;
    Vec31 a;
    Vec31 b;
    Vec31 *pn = &n;
    Vec31 *pa;
    Vec31 *pb;
    int r;

    d = *v;
    r = func_8004F908(o, &d, (Wk31 *)c, pn);
    if (r & 2) {
        func_80099834(&d, v);
        pa = &a;
        pb = &b;
        func_800996D4(pb, func_80099B88(&d, pn), pn);
        func_8009975C(pa, pb, 0x1000);
        a.y = 0;
        func_800997D0(v, pa);
    }
    return r;
}

// A walker on the floor's grids (chunk_04's Walk04): its cell, and where it is
struct Wk31 {
    char *m_00;
    int m_04;
    Vec31 m_08;
    Vec31 m_14; // the cell's side plane hit

    Wk31() asm("func_8001A62C");
    // _._4Wk31, func_8001A63C (undefined_syms_manual.txt): with an asm label GCC 2.91 drops the
    // destructor's calls from an array's cleanup loop
    ~Wk31();
};
// A point, with an empty constructor
struct P31 {
    Vec31 v;

    P31() {
    }
};
extern "C" {
// The five probes' offsets, in 256ths: x, y and z by 3 bytes
extern signed char D_800C66EC[], D_800C66ED, D_800C66EE[];
extern signed char D_800C66FC;
extern int D_800D5F38;
int func_8001B350(Wk31 *w, Vec31 *v);
int func_8001AFF4(char *g, Vec31 *v, int a);
void func_80096E28(void *e, Vec31 *out, int shift);
int func_8009931C(Vec31 *v);
}

static inline void WkCopy31(Wk31 *d, Wk31 *s) {
    d->m_00 = s->m_00;
    d->m_04 = s->m_04;
    VecCopyL31(&d->m_08, &s->m_08);
    VecCopyL31(&d->m_14, &s->m_14);
}

#ifdef NON_MATCHING
/* v kept on the floor: five probes around it walked to their cells; bit 0 when the centre one
 * is under the floor (v raised to it), bit 1 when a side one hit a wall (v moved to the nearest,
 * n its plane). About 30 instructions off, registers and order only: the original loads the
 * race kind's flag (D_800C66FC's byte) before the walkers' spilled addresses, ours after, and
 * orders the second loop's loads otherwise. What got it there: D_800C66ED and D_800C66FC
 * declared scalars (their addresses whole in one register, lui/addiu into $fp and $v1), the walkers' array a class
 * with its constructor and destructor (the loops are GCC's), the copies field by field (a block
 * move takes $t7-$t9 as spill registers, the original reloads everything through $t6), the
 * constant 1 tested (a pseudo that reload rematerialises), separate counters for the loops,
 * min and found declared in the second's block, the tables through three pointers. */
int func_8004F908(void *o, Vec31 *v, Wk31 *c, Vec31 *n) {
    int hit[5];
    P31 pos[5];
    Wk31 w[5];
    Vec31 best;
    Vec31 d;
    Vec31 t;
    int on;
    int r;
    int i;
    int y;
    int one;
    signed char *px;
    signed char *py;
    signed char *pz;
    int j;

    do {
        px = D_800C66EC;
    } while (0);
    py = &D_800C66ED;
    pz = D_800C66EE;
    r = 0;
    one = 1;
    on = (&D_800C66FC)[D_800D5F38];
    for (i = 0; i < 5; i++) {
        int k;

        do {
            VecCopyL31(&pos[i].v, v);
        } while (0);
        pos[i].v.x += px[i * 3] << 8;
        pos[i].v.y += py[i * 3] << 8;
        pos[i].v.z += pz[i * 3] << 8;
        WkCopy31(&w[i], c);
        k = func_8001B350(&w[i], &pos[i].v);
        hit[i] = k >= 0;
        if (k >= 0) {
            func_80096E28(w[i].m_00 + (k * 4 + 0x1C), &w[i].m_14, 12);
        }
    }
    if (one) {
        int h;

        do {
            y = pos[0].v.y;
        } while (0);
        h = func_8001AFF4(w[0].m_00, &w[0].m_08, 0);
        if (y < h) {
            do {
                r = 1;
            } while (0);
            v->y += h - y;
        }
    }

    if (on) {
        u32 min;
        int found;

        min = -1;
        found = 0;
        for (j = 1; j < 5; j++) {
            if (hit[j]) {
                u32 l;
                signed char oz = pz[j * 3];

                do {
                    found = 1;
                } while (0);
                d.x = w[j].m_08.x - (px[j * 3] << 8);
                d.y = v->y;
                do {
                    d.z = w[j].m_08.z - (oz << 8);
                } while (0);
                func_800998D0(&t, &d, &c->m_08);
                l = func_8009931C(&t);
                if (l < min) {
                    min = l;
                    VecCopyL31(&best, &d);
                    if (n) {
                        VecCopyL31(n, &w[j].m_14);
                    }
                }
            }
        }
        if (found) {
            do {
                r |= 2;
            } while (0);
            do {
                v->x = best.x;
            } while (0);
            v->z = best.z;
        }
    }
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_31", func_8004F908);
#endif

void func_8004FE38(void *a, u8 *b, int c) {
    func_8004F83C(a, (Vec31 *)(b + 0xF8), c);
}

void func_8004FE58(void *a, short *v) {
    func_80097E4C(a, v[0], v[1], v[2]);
}

#ifdef NON_MATCHING
// 3 off: the original's outer pointer for the pairs at 0x1A8 is the race itself (r + i * 0x40,
// the 0x1A8 and 0x1AC added for the inner loop); ours starts it at r + 0x1A8. The row through
// a pointer local keeps r + 0x1A8 out of a saved register (-fmove-all-movables hoisted it).
/* The race's tables reset. */
void func_8004FE88(Run31 *r) {
    int i;
    int j;

    for (i = 0; i < 5; i++) {
        r->m_2C[i] = -1;
        r->m_40[i] = -1;
        r->m_1E26[i] = -1;
        for (j = 0; j < 8; j++) {
            r->m_54[i][j] = -1;
        }
        if (!D_800C5E14->m_304) {
            for (j = 0; j < 8; j++) {
                r->m_F4[i][j] = -1;
                r->m_194[i] = -1;
            }
        }
        {
            Pair31 *p = r->m_1A8[i];

            for (j = 0; j < 8; j++) {
                p[j].m_00 = -1;
                p[j].m_04 = 0;
            }
        }
    }
    for (i = 0; i < 2; i++) {
        r->m_1E14[i] = -1;
        r->m_1E1C[i] = -1;
    }
    r->m_1E3A = 0;
    r->m_1E10 = 0;
    r->m_16 = 0;
    r->m_1DF4 = -1;
    r->m_1E0C = 0;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_31", func_8004FE88);
#endif

/* qsort's comparisons: the words without their low bits */
int func_8004FFAC(int *a, int *b) {
    int x = *a & ~7;
    int y = *b & ~7;

    return y - x;
}

int func_8004FFC8(int *a, int *b) {
    return (*a & ~7) - (*b & ~7);
}

#ifdef NON_MATCHING
// The loop's shape, its spills to the stack and the calls are the original's. Left (150 off):
// which values get which saved registers and spill slots (the original has i in $s1, the lap
// in $s3, the first list's pointer in $s4, and r + 0x40 kept at 0x68 for the last loops), and
// the mode's tests after the first: the original masks it (andi 0xFF) and tests 3, then 4 and
// 1; a switch for those three gave worse code.
// A bike as the ranking reads it
struct Rank31 {
    u8 m_00;
    u8 m_01; // its mode (func_8005108C)
    u8 m_02[2];
    int m_04; // its distance
    u8 m_08[4];
    short m_0C;
    u8 m_0E[2];
    int m_10;
    u8 m_14[4];
    int m_18;
    int m_1C;
    short m_20; // its segment
    short m_22;
    u8 m_24[0x1C];
    s8 m_40; // its lap
};
// What func_80070D98 returns
struct SegL31 {
    u8 m_00[0xC];
    short m_0C;
};
extern "C" {
void *memset(void *p, int c, unsigned int n);
Seg31 *func_8007142C(void *t, int k);
SegL31 *func_80070D98(Seg31 *s);
void func_8004FFE4(Run31 *r);
}

/* The race's order: the bikes racing (by lap, then by where they are on
 * their segment), the ones of mode 4, then the others by distance, each
 * group sorted, into m_2C and each bike's place into m_40. */
void func_8004FFE4(Run31 *r) {
    int a[5];
    int b[5];
    int c[5];
    u32 na, nb, nc;
    int i;
    int f4, f30;
    int *pa, *pb, *p;
    int (*cmp)(int *, int *);
    Rank31 *k;

    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    memset(c, 0, sizeof(c));
    na = 0;
    nc = 0;
    nb = 0;
    pa = a;
    pb = b;
    f4 = r->m_00 & 0xC;
    f30 = r->m_00 & 0x30;
    for (i = 0, k = (Rank31 *)r->m_2E8; i < 5; i++, k = (Rank31 *)((u8 *)k + 0x568)) {
        r->m_40[i] = -1;
        if (((u32) * (int *)k >> 6) & 1) {
            u8 m = k->m_01;

            if ((u8)(m - 1) < 2) {
                if (!f4 && !f30) {
                    int lap = k->m_40;
                    lap += 1;
                    Seg31 *e = func_8007142C(r->m_1E40, k->m_20);

                    if (e) {
                        int n = k->m_22;
                        int q = e->m_02;

                        if (n == -1) {
                            *pa++ = (lap << 29) | i;
                            na++;
                            k->m_10 = n;
                        } else if (q == -1) {
                            *pa++ = (lap << 29) | i;
                            na++;
                            k->m_10 = -2;
                        } else if (k->m_1C >= 0) {
                            int d = (k->m_1C << 12) / (func_80070D98(e)->m_0C * 4);

                            if (d >= 0x1000) {
                                d = 0xFFF;
                            }
                            func_8005044C((Trk31 *)r, (Mob31 *)k, e, d);
                            na++;
                            *pa++ = (lap << 29) | (k->m_18 << 3) | i;
                        }
                    }
                }
            } else if (m == 3) {
                int v;

                if (f30) {
                    v = k->m_0C << 3;
                } else {
                    v = k->m_04 << 3;
                }
                c[nc++] = v | i;
            } else if (m == 4 || m == 1) {
                nb++;
                *pb++ = (k->m_04 << 3) | i;
            }
        }
    }
    if (f30) {
        cmp = func_8004FFAC;
    } else {
        cmp = func_8004FFC8;
    }
    r->m_16 = 0;
    if (na >= 2) {
        qsort(a, na, 4, func_8004FFAC);
    }
    if (nb >= 2) {
        qsort(b, nb, 4, func_8004FFAC);
    }
    if (nc >= 2) {
        qsort(c, nc, 4, cmp);
    }
    for (p = c; nc; nc--) {
        int j = *p++ & 7;

        r->m_40[j] = r->m_16;
        r->m_2C[r->m_16++] = j;
    }
    for (p = a; na; na--) {
        int j = *p++ & 7;

        r->m_40[j] = r->m_16;
        do {
            r->m_2C[r->m_16++] = j;
        } while (0);
    }
    for (p = b; nb; nb--) {
        int j = *p++ & 7;

        r->m_40[j] = r->m_16;
        r->m_2C[r->m_16++] = j;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_31", func_8004FFE4);
#endif

/* Where o is along its segment: the segment's start plus its length times the fraction, plus d.
 * The segment's number in a local (t's loaded first, compared second), the distance into it
 * taken in place, the divisor in a local. */
void func_8005044C(Trk31 *t, Mob31 *o, Seg31 *s, int d) {
    int n = s->m_08;
    int k = s->m_02;
    u32 f;
    int p;
    int a;

    if (n >= 2) {
        u32 pos = o->m_22;
        int seg = t->m_1F26;

        if (o->m_20 == seg) {
            u32 start = t->m_1F24;

            if (pos >= start) {
                pos -= start;
                f = (pos << 11) / (n - start);
            } else {
                k = t->m_1F4B;
                f = (pos << 11) / start;
            }
        } else {
            f = (pos << 11) / (n - 1);
        }
    } else {
        f = 0x800;
    }
    o->m_10 = t->m_1EC4[k] + MULSHIFT(f, t->m_1E84[k], 11);
    p = o->m_10 + MULSHIFT(d, t->m_1E84[k] / s->m_08, 12);
    a = o->m_3E;
    o->m_10 = p;
    o->m_14 = p;
    if (a != -0x7FFF) {
        int q = t->m_14 + o->m_3C;

        o->m_18 = (a << 18) / q + (d << 6) / q;
    }
}

// A bike's flags word
struct Bits31 {
    unsigned m_0 : 1;
    int m_mode : 5;
    unsigned m_live : 1;
};
// The slots' table again, as its kinds and modes (both named for the fifth entry)
struct Kind31 {
    s8 m_00;
    u8 m_01[7];
};
struct Mode31 {
    int m_00;
    u8 m_04[4];
};
extern Kind31 D_800D5E68;
extern Mode31 D_800D5E6C;
extern int D_800D5F40;

/* Each bike's mode from the table, then its slot: bikes in mode 1 by the
 * race's kind, the other live ones in the first free slots. */
void func_800505BC(Run31 *r) {
    int slot[16];
    int i, j;

    for (i = 4; i >= 0; i--) {
        Bike31 *b = &r->m_2E8[i];
        Bits31 f;

        slot[i] = -1;
        func_8005108C((u8 *)b, 0);
        f = *(Bits31 *)&b->m_00;
        f.m_mode = (&D_800D5E6C)[i - 4].m_00;
        f.m_live = (u32)f.m_mode != 0;
        *(Bits31 *)&b->m_00 = f;
        if (((b->m_00 << 26) >> 27) == 1) {
            if (r->m_00 == 8 || r->m_00 == 32 || D_800D5F40 == 3) {
                j = i;
            } else if (D_800D5F40 == 1) {
                j = i == 0 ? 4 : 0;
            } else {
                j = (&D_800D5E68)[i - 4].m_00;
            }
            b->m_08 = j;
            slot[j] = i;
        }
    }
    for (i = 4, j = 0; i >= 0; i--) {
        Bike31 *b = &r->m_2E8[i];

        if (((u32)b->m_00 >> 6) & 1) {
            if (((b->m_00 << 26) >> 27) != 1) {
                while (j < 8 && slot[j] != -1) {
                    j++;
                }
                b->m_08 = j;
                slot[j++] = i;
            }
        }
    }
}

// How many bikes of the kind are in the race
static inline int Count31(Run31 *r, int kind) {
    int n = 0;
    Bike31 *end = &r->m_2E8[0];
    Bike31 *p = &r->m_2E8[4];

    do {
        if (((u32)p->m_00 >> 6) & 1) {
            if (((p->m_00 << 26) >> 27) == kind) {
                n++;
            }
        }
    } while (p-- != end);
    return n;
}

/* Each bike's slot: the first two from a table when that many bikes are in mode 1. */
void func_800507B0(Run31 *r) {
    int i;

    for (i = 4; i >= 0; i--) {
        if (i < 2) {
            if (i < Count31(r, 1)) {
                (&D_800D5E69)[i - 4].m_00 = (&D_800D5F68)[i - 4];
                goto done;
            }
        }
        (&D_800D5E69)[i - 4].m_00 = i;
    done:
        r->m_2E8[i].m_0A = i;
    }
}

/* The bikes' values at 0x0C saved to, or loaded from, a table. */
void func_80050850(Run31 *r, int load) {
    Bike31 *b = r->m_2E8;
    int i = 0;

    if (load) {
        for (; i < 5; i++) {
            b->m_0C = (&D_800D5FAC)[i];
            b++;
        }
    } else {
        for (; i < 5; i++) {
            (&D_800D5FAC)[i] = b->m_0C;
            b++;
        }
    }
}

static inline void VecZero31(Vec31 *v) {
    v->x = 0;
    v->y = 0;
    v->z = 0;
}

/* An object of a kind made, placed and named, with its five parts. */
Def31 *func_800508B4(void *a, const char *name, int kind) {
    Def31 *o = 0;
    Vec31 v;
    SVec31 r;

    VecZero31(&v);
    r.x = 0;
    r.y = 0;
    r.z = 0;
    switch (kind) {
    case -1:
    case 0:
        break;
    case 2:
        o = func_80064340(operator new(0x49C));
        break;
    case 1:
    case 3:
        o = func_80024064(operator new(0x5D4));
        break;
    }
    if (o) {
        func_80016144(o, &v, &r, 0);
        VecCopyL31(&o->m_64, &v);
        o->m_70 = r;
        func_80016268(o, &o->m_70, &o->m_64);
        CName_Set31(o, name);
        o->m_220[0] = func_8001A62C(operator new(0x20));
        o->m_220[1] = func_8001A62C(operator new(0x20));
        o->m_220[2] = func_8001A62C(operator new(0x20));
        o->m_220[3] = func_8001A62C(operator new(0x20));
        o->m_220[4] = func_8001A62C(operator new(0x20));
        o->m_04 = (o->m_04 | 0x10002) & ~4;
    }
    return o;
}

/* The bikes' objects made and named, each listed by its mode; "Moto X" too. */
void func_80050A4C(Run31 *r) {
    char name[32];
    Bike31 *b = r->m_2E8;
    int i;

    r->m_1E2C = 0;
    r->m_1E30 = 0;
    r->m_1E34 = 0;
    for (i = 0; i < 2; i++) {
        r->m_1E24[i] = -1;
    }
    {
        // The byte array walked by a pointer, its -1 set before the loop.
        s8 none = -1;
        s8 *p;

        for (i = 0, p = r->m_1E2B; i >= 0; i--) {
            *p-- = none;
        }
    }
    for (i = 0; i < 5; i++) {
        r->m_1E26[i] = -1;
    }
    for (i = 0; i < 5; i++, b++) {
        if (((u32)b->m_00 >> 6) & 1) {
            sprintf(name, D_800C6714, i + 1);
            b->m_2C = r->m_0C;
            b->m_30 = func_800508B4(r, name, (b->m_00 << 26) >> 27);
            if (b->m_30) {
                int mode = (b->m_00 << 26) >> 27;

                if (mode == 1) {
                    r->m_1E24[r->m_1E2C] = i;
                    func_800510B4(b, r->m_1E2C);
                    r->m_1E2C++;
                } else if (mode == 3) {
                    r->m_1E2B[r->m_1E30] = i;
                    func_800510B4(b, r->m_1E30 + 2);
                    r->m_1E30++;
                } else if (mode == 2) {
                    r->m_1E26[r->m_1E34] = i;
                    func_800510B4(b, r->m_1E34 + 4);
                    r->m_1E34++;
                }
            } else {
                b->m_00 &= ~0x40;
            }
        }
    }
    if (r->m_1E2C && r->m_00 == 0x40) {
        Def31 *d = func_800508B4(r, D_800C671C, 2);

        r->m_1F58 = d;
        if (d) {
            d->m_44 = 1;
        }
    }
}

void func_80050CA4(Run31 *r) {
    int i;
    Bike31 *b = r->m_2E8;

    i = 0;
    while (i < 5) {
        if (b->m_30) {
            VDELETE31(b->m_30);
            b->m_30 = 0;
        }
        func_80081EC8(b->m_54);
        func_80081EC8(b->m_C8);
        i++;
        b++;
    }
    if (r->m_1F58) {
        VDELETE31(r->m_1F58);
        r->m_1F58 = 0;
    }
}

/* A bike's lap passed to the race's lap data, in a race of kind 3. */
int func_80050D7C(Run31 *r, int k) {
    int res = 0;

    if (r->m_1E3C && r->m_1E08 == 3) {
        Bike31 *b = &r->m_2E8[k];

        if (((u32)b->m_00 >> 6) & 1) {
            u8 st = ((u8 *)b)[1];

            if (st != 4 && st != 0) {
                int t;
                void *q;

                if (r->m_1E3C->m_00) {
                    t = r->m_54[k][b->m_40];
                } else {
                    t = b->m_0C;
                }
                q = b->m_4C;
                res = func_800A0420(r->m_1E3C, t, q, -1, b->m_43);
                if (res && r->m_1E39) {
                    r->m_1E39 = 1;
                }
            }
        }
    }
    return res;
}

void func_80050E88(int i) {
    func_80050EBC(D_800C9EF0[i]);
}

int func_80050EBC(int k) {
    int r = 0;

    switch (k) {
    case 0:
        break;
    case 1:
        r = 1;
        break;
    case 5:
        r = 3;
        break;
    case 6:
        r = 4;
        break;
    case 2:
        r = 2;
        break;
    case 3:
        r = 5;
        break;
    case 7:
        r = 6;
        break;
    }
    return r;
}

int func_80050F1C(int *a, int *b) {
    int x = *a & ~15;
    int y = *b & ~15;

    return y - x;
}

void func_80050F38(Run31 *b) {
    int i;

    for (i = 4; i >= 0; i--) {
        b->m_18[i] = -1;
    }
}

/* The bikes that are in, ordered by their value at 0x0C. */
void func_80050F5C(Run31 *r) {
    int n = 0;
    int i;

    func_80050F38(r);
    for (i = 4; i >= 0; i--) {
        if (((u32)r->m_2E8[i].m_00 >> 6) & 1) {
            r->m_18[n++] = i | (r->m_2E8[i].m_0C << 8);
        }
    }
    if (n >= 2) {
        qsort(r->m_18, n, 4, func_80050F1C);
    }
    for (i = n - 1; i >= 0; i--) {
        r->m_18[i] &= 0xF;
    }
}

int func_8005102C(Run31 *b, int k) {
    int i = 4;
    int *p = &b->m_18[4];

    for (; i >= 0; i--) {
        if (*p-- == k) {
            goto found;
        }
    }
    return -1;
found:
    return i;
}

void func_80051060(Bike31 *b, Ctl31 *c) {
    if (((b->m_00 << 26) >> 27) == 1) {
        b->m_31C = c->m_3E8;
    }
}

void func_8005108C(u8 *p, int v) {
    p[1] = v;
}

void func_80051094(Bike31 *b) {
    b->m_18B = 0;
    b->m_324 = 0;
    b->m_327 = -1;
    b->m_34 = 0;
    b->m_3C4 = 0;
    b->m_318 = 0;
}

void func_800510B4(Bike31 *b, int k) {
    b->m_50 = k;
    if (k == -1) {
        b->m_48 = 0;
        b->m_4C = 0;
    } else {
        b->m_48 = D_800C9EE0[k].m_00;
        b->m_4C = D_800C9EE0[k].m_08;
    }
}

void func_80051114(Bike31 *b) {
    if (b->m_320) {
        func_80033E4C(b->m_31C, b);
    }
}

// A vector turned by a matrix and moved by its translation, whose address is taken after the turn
// (into *tr, for the caller's later uses)
static inline void Turn31(Mat31 *r, Vec31 **tr, Vec31 *in, Vec31 *w, Vec31 *out) {
    func_80098768(r, in, w);
    *tr = &r->t;
    func_800997D0(w, *tr);
    VecCopyL31(out, w);
}

static inline void SetAll31(Vec31 *v, int k) {
    v->x = v->y = v->z = k;
}

// The model's frame: the basis transposed, times its matrix
static inline void Frame31(Mat31 *m, Mat31 *t, Mat31 *r, Mat31 *p, Vec31 *tr) {
    func_80098178(t, m);
    func_80098674(t, r, p);
    func_8009887C(tr, &p->t);
    func_800997D0(&p->t, &t->t);
}

// A corner put in the frame and added to the box
static inline void Corner31(Vec31 *c, Mat31 *p, Vec31 *v, Vec31 *lo, Vec31 *hi) {
    func_80098768(p, c, v);
    func_800997D0(v, &p->t);
    func_80098DD4(lo, v);
    func_80098E38(hi, v);
}

/* A bike's box from its model's eight corners, put in the frame of its forward and up vectors;
 * out gets that frame. The corner table is a scalar for its address's one register ($s5), set
 * after the first call, and the translation's address is taken inside the first turn, after its
 * call, as the original's. */
void func_8005114C(Box31 *o, Mat31 *out, int pad) {
    int unused[16];
    int i;
    short *id;
    Mat31 r;
    Vec31 *tr;
    Vec31 u, w, x, v;
    Mat31 m, p, t;
    Vec31 *lo, *hi, *pw, *pv, *px;
    Mat31 *pm;
    int sh;

    r = o->m_2A4;
    r.t.x = r.t.y = r.t.z = 0;
    func_800998D0(&u, &o->m_330[10].m_1C, &o->m_330[3].m_1C);
    i = 0;
    id = &D_800C6724;
    Turn31(&r, &tr, &u, &w, &u);
    u.y = 0;
    func_80098E9C(&u);
    pw = &w;
    w.x = 0;
    pw->y = 0x1000;
    w.z = 0;
    pv = &v;
    px = &x;
    func_80099CB0(pv, &u, pw);
    func_80099DCC(px, pv, 12);
    m.m[0][0] = x.x;
    m.m[0][1] = w.x;
    m.m[0][2] = u.x;
    m.m[1][0] = x.y;
    m.m[1][1] = w.y;
    m.m[1][2] = u.y;
    m.m[2][0] = x.z;
    m.m[2][1] = w.z;
    m.m[2][2] = u.z;
    m.t.x = 0;
    m.t.y = 0;
    m.t.z = 0;
    Frame31(&m, &t, &r, &p, tr);
    lo = &o->m_13C;
    hi = &o->m_148;
    SetAll31(lo, 0x7FFFFFFF);
    SetAll31(hi, 0x80000000);
    for (; i < 8; id++, i++) {
        Corner31(&o->m_330[*id].m_1C, &p, &v, lo, hi);
    }
    *out = m;
    pm = &o->m_2A4;
    {
        int tx = pm->t.x;
        int ty = pm->t.y;
        int tz = pm->t.z;

        out->t.x = tx;
        out->t.y = ty;
        out->t.z = tz;
        v.x = tx;
        v.y = ty;
        v.z = tz;
    }
    sh = 12 - o->m_32C->m_1C;
    func_80099D74(lo, sh);
    func_80099D74(hi, sh);
    o->m_13C.x -= pad;
    o->m_13C.y -= pad;
    o->m_13C.z -= pad;
    o->m_148.x += pad;
    o->m_148.y += pad;
    o->m_148.z += pad;
}

void func_8005148C(Bike31 *b, int v) {
    b->m_544 = 0;
    b->m_540 = 0;
    VecCopyL31(&b->m_548, &b->m_30->m_64);
    b->m_554 = b->m_30->m_70;
    b->m_55C = v;
    b->m_560 = 0;
    b->m_564 = 1;
}
