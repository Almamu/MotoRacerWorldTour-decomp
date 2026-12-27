#include "common.h"
#include "mulshift.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "match.h"

/* A bike's state, the race's bikes (docs/matching/issue-32-langimg-chunk31.md) */

extern "C" {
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
    Vector3 m_64;
    SVec31 m_70;
    u8 m_78[0x1A8];
    void *m_220[5];
};
// A virtual destructor called with 3 (destroy and free)
#define VDELETE31(p) \
    ((void (*)(void *, int))(p)->m_50[1].m_func)((char *)(p) + (p)->m_50[1].m_delta, 3)
// A matrix: 3x3 shorts and a translation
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
    Vector3 m_548;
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
int RecordTableSetOne(Lap31 *l, int t, void *p, int a, int b);
int func_80050D7C(Run31 *r, int k);
void func_8004FE88(Run31 *r);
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
Def31 *MotoHumainInit(void *p) __asm__("__16CobjetMotoHumain"); // bike.h's, on this chunk's type
void CobjetSetLods(Def31 *o, Vector3 *v, SVec31 *r, int a);
void CobjetSetRotationXYZ(Def31 *o, SVec31 *r, Vector3 *v);
void *func_8001A62C(void *p);
// CName::Set(const char *)
void CName_Set31(Def31 *o, const char *s) asm("Set__5CNamePCc");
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
extern int gGamePoints; // a table of 5
int func_80050EBC(int k);
void CockpitUpdate(int a, Bike31 *b);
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
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_31(void *a, short *v);
void func_80050E88(int i);
int func_8005102C(Run31 *r, int k);
void func_80051114(Bike31 *b);
void func_800510B4(Bike31 *b, int k);
void func_80050850(Run31 *r, int load);
void func_8005148C(Bike31 *b, int v);
void func_800788D8(Camera *p);
void func_8007857C(Camera *p);
void func_80081EC8(void *p);
int func_80050EBC(int k);
void func_8004F6C8(Two31 *o, Camera *p, void *m);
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
int func_8004F908(void *o, Vector3 *v, struct Wk31 *c, Vector3 *n);
// A model's animation: its channels (0x80 bytes each)
struct Chan31 {
    u8 m_00[0x1C];
    Vector3 m_1C; // its position
    u8 m_28[0x58];
};
struct Shape31 {
    u8 m_00[0x1C];
    short m_1C; // its points' shift
};
// A bike's model and its box
struct Box31 {
    u8 m_00[0x13C];
    Vector3 m_13C; // the box's lowest corner
    Vector3 m_148; // the highest
    u8 m_154[0x150];
    MATRIX m_2A4;
    u8 m_2C4[0x68];
    Shape31 *m_32C;
    Chan31 *m_330;
};
extern short
    D_800C6724; // the channels at the box's corners (eight; a scalar for its address in one register)
void func_8005114C(Box31 *o, MATRIX *out, int pad);
int func_8004F83C(void *o, Vector3 *v, int c);
void func_800507B0(Run31 *r);
}

// A matrix's translation set, all three loads first
static inline void SetTrans31(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void VecCopyL31(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* A matrix from p's rotation and position, passed to FrustumTransform. */
void func_8004F6C8(Two31 *o, Camera *p, void *m) {
    MATRIX t;

    func_800788D8(p);
    func_8007857C(p);
    t = p->m_20;
    SetTrans31(&t, &p->m_pos);
    FrustumTransform((Frustum *)m, &t);
}

void func_8004F76C(Two31 *o) {
    int i = 0;
    u8 *m = o->m_49C[0];
    int *id = o->m_BC;
    int *f = o->m_488;

    for (; i < 2; i++) {
        if (*f & 1) {
            DisplayVtEntry *e = &gDisplay->m_vt[14];
            Screen *g = ((Screen * (*)(void *, int)) e->m_func)((char *)gDisplay + e->m_delta, *id);

            if (g->m_camera) {
                func_8004F6C8(o, g->m_camera, m);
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
int func_8004F83C(void *o, Vector3 *v, int c) {
    Vector3 d;
    Vector3 n;
    Vector3 a;
    Vector3 b;
    Vector3 *pn = &n;
    Vector3 *pa;
    Vector3 *pb;
    int r;

    d = *v;
    r = func_8004F908(o, &d, (Wk31 *)c, pn);
    if (r & 2) {
        VecSub(&d, v);
        pa = &a;
        pb = &b;
        VecMulToK(pb, VecDotFix(&d, pn), pn);
        VecDivTo(pa, pb, 0x1000);
        a.vy = 0;
        VecAdd(v, pa);
    }
    return r;
}

// A walker on the floor's grids (chunk_04's Walk04): its cell, and where it is
struct Wk31 {
    char *m_00;
    int m_04;
    Vector3 m_08;
    Vector3 m_14; // the cell's side plane hit

    Wk31() asm("func_8001A62C");
    // _._4Wk31, func_8001A63C (its second name, below): with an asm label GCC 2.91 drops the
    // destructor's calls from an array's cleanup loop
    ~Wk31();
};
SECOND_NAME("_._4Wk31", "func_8001A63C");
// A point, with an empty constructor
struct P31 {
    Vector3 v;

    P31() {
    }
};
extern "C" {
// The five probes' offsets, in 256ths: x, y and z by 3 bytes
extern signed char D_800C66EC[], D_800C66ED, D_800C66EE[];
// The race kinds' flags, by track: const (its reads are unchanging, so sched2 may move them
// over stores), small so its address is one la
extern const signed char D_800C66FC_s[4] asm("D_800C66FC");
// The x and z offsets again, const (their reads unchanging), for the second loop
extern const signed char D_800C66EC_c[] asm("D_800C66EC");
extern const signed char D_800C66EE_c[] asm("D_800C66EE");
/* The start of the file's .data (0x800C66EC): the probes' offsets (one array,
 * D_800C66ED and D_800C66EE second names), the race kinds' flags and a level
 * pointer chunk_27, 28, 36c, 69 and 71 read */
signed char D_800C66EC_def[16] asm("D_800C66EC") = {0,  -11, 0, 8, 0, 8,  -8, 0,
                                                    8,  -8,  0, -8, 8, 0, -8, 0};
SECOND_NAME("D_800C66ED", "D_800C66EC + 1");
SECOND_NAME("D_800C66EE", "D_800C66EC + 2");
signed char D_800C66FC_def[20] asm("D_800C66FC") = {0, 0, 0, 0, 1, 1, 0, 1, 1, 1,
                                                    1, 1, 1, 1, 1, 1, 1, 1, 0, 0};
int D_800C6710 = 0;
extern int gGameTrack;
int CollPosMove(Wk31 *w, Vector3 *v);
int CollFaceHeight(char *g, Vector3 *v, int a);
void func_80096E28(void *e, Vector3 *out, int shift);
// VecSubTo (a - b) as this function saw it: returning nothing
void VecSubTo31(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
}

static inline void WkCopy31(Wk31 *d, Wk31 *s) {
    d->m_00 = s->m_00;
    d->m_04 = s->m_04;
    VecCopyL31(&d->m_08, &s->m_08);
    VecCopyL31(&d->m_14, &s->m_14);
}

/* v kept on the floor: five probes around it walked to their cells; bit 0 when the centre one
 * is under the floor (v raised to it), bit 1 when a side one hit a wall (v moved to the nearest,
 * n its plane). What makes it match: the race kind's flag read from a const array (an unchanging
 * read, which sched2 lifts over the spill stores), VecSubTo declared void (its v0 set no longer
 * blocks d.vz's register), D_800C66ED and the flags declared small (their addresses whole in one
 * register), the walkers' array a class with its constructor and destructor (the loops are
 * GCC's), the copies field by field (a block move takes $t7-$t9 as spill registers, the original
 * reloads everything through $t6), the constant 1 tested (a pseudo that reload rematerialises),
 * separate counters for the loops, min and found declared in the second's block, the tables
 * through pointers. The second loop reads the x and z offsets from const aliases of the tables
 * (unchanging reads: sched2 may move the byte loads over d's and found's stores, which a read
 * through a pointer conflicts with) and its own pointers to them, set from the same aliases (the
 * same symbol name, so CSE gives the loop's givs the pointers as their base) and, like the first
 * loop's px and pz, kept live past it by KEEP_LIVE_G: spilled pseudos set to a symbol, which
 * reload rematerialises through $t6 for the givs as the original does. */
int func_8004F908(void *o, Vector3 *v, Wk31 *c, Vector3 *n) {
    int hit[5];
    P31 pos[5];
    Wk31 w[5];
    Vector3 best;
    Vector3 d;
    Vector3 t;
    int on;
    int r;
    int i;
    int y;
    int one;
    signed char *px;
    signed char *py;
    signed char *pz;
    int j;

    px = D_800C66EC;
    py = &D_800C66ED;
    pz = D_800C66EE;
    r = 0;
    one = 1;
    on = D_800C66FC_s[gGameTrack];
    for (i = 0; i < 5; i++) {
        int k;

        VecCopyL31(&pos[i].v, v);
        pos[i].v.vx += px[i * 3] << 8;
        pos[i].v.vy += py[i * 3] << 8;
        pos[i].v.vz += pz[i * 3] << 8;
        WkCopy31(&w[i], c);
        k = CollPosMove(&w[i], &pos[i].v);
        hit[i] = k >= 0;
        if (k >= 0) {
            func_80096E28(w[i].m_00 + (k * 4 + 0x1C), &w[i].m_14, 12);
        }
    }
    if (one) {
        int h;

        y = pos[0].v.vy;
        h = CollFaceHeight(w[0].m_00, &w[0].m_08, 0);
        if (y < h) {
            r = 1;
            v->vy += h - y;
        }
    }

    if (on) {
        u32 min;
        int found;
        signed char *qz;
        signed char *qx;

        qz = (signed char *)D_800C66EE_c;
        qx = (signed char *)D_800C66EC_c;
        min = -1;
        found = 0;
        for (j = 1; j < 5; j++) {
            if (hit[j]) {
                u32 l;
                signed char ox = D_800C66EC_c[j * 3];
                signed char oz = D_800C66EE_c[j * 3];

                found = 1;
                d.vx = w[j].m_08.vx - (ox << 8);
                d.vy = v->vy;
                d.vz = w[j].m_08.vz - (oz << 8);
                VecSubTo31(&t, &d, &c->m_08);
                l = VecLength64(&t);
                if (l < min) {
                    min = l;
                    VecCopyL31(&best, &d);
                    if (n) {
                        VecCopyL31(n, &w[j].m_14);
                    }
                }
            }
        }
        // The four table pointers live up to here, without a load (see above)
        KEEP_LIVE_G(pz);
        KEEP_LIVE_G(qz);
        KEEP_LIVE_G(qx);
        KEEP_LIVE_G(px);
        if (found) {
            r |= 2;
            v->vx = best.vx;
            v->vz = best.vz;
        }
    }
    return r;
}

void func_8004FE38(void *a, u8 *b, int c) {
    func_8004F83C(a, (Vector3 *)(b + 0xF8), c);
}

void MatRotationSV_31(void *a, short *v) {
    MatRotation(a, v[0], v[1], v[2]);
}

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
        if (!gRace->m_304) {
            for (j = 0; j < 8; j++) {
                r->m_F4[i][j] = -1;
                r->m_194[i] = -1;
            }
        }
        {
            // The loop's pointer is the race at the row (r + i * 0x40), 0x1A8 added for the pairs.
            char *row = (char *)r + i * 0x40;

            for (j = 0; j < 8; j++) {
                ((Pair31 *)(row + 0x1A8))[j].m_00 = -1;
                ((Pair31 *)(row + 0x1A8))[j].m_04 = 0;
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

/* qsort's comparisons: the words without their low bits */
int func_8004FFAC(int *a, int *b) {
    int x = *a & ~7;
    int y = *b & ~7;

    return y - x;
}

int func_8004FFC8(int *a, int *b) {
    return (*a & ~7) - (*b & ~7);
}

// The mode is read into an int and compared as a u8 (the original's andi 0xFF before the
// tests of 3, 4 and 1). The lists are indexed by their counts (a[na++], b[nb++]): the first
// list's address is then a giv set after the loop's others (the original's addiu $s4 after
// $t3 and $fp; *pa++ from a pointer set in the loop's init came before them) and the second's
// a hoisted invariant spilled after the givs (0x70). The last loops reuse i for each bike's
// index (the original's $s1, i's register, which gives i, the lap and the first list's
// pointer their saved registers); the lap is read as one sum, the loop's steps k first. The
// point's -1 is tested as a short (else CSE stores the -1 constant's register, not the
// point's). The division's dividend is read into d before it is shifted (the original's $a3),
// and mode 3's value or'd into a variable of its own (the shift stays in $v0, the or in $v1).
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
    int *p;
    int (*cmp)(int *, int *);
    Rank31 *k;

    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    memset(c, 0, sizeof(c));
    na = 0;
    nc = 0;
    nb = 0;
    f4 = r->m_00 & 0xC;
    f30 = r->m_00 & 0x30;
    for (i = 0, k = (Rank31 *)r->m_2E8; i < 5; k = (Rank31 *)((u8 *)k + 0x568), i++) {
        r->m_40[i] = -1;
        if (((u32) * (int *)k >> 6) & 1) {
            int m = k->m_01;

            if ((u8)(m - 1) < 2) {
                if (!f4 && !f30) {
                    int lap = k->m_40 + 1;
                    Seg31 *e = func_8007142C(r->m_1E40, k->m_20);

                    if (e) {
                        register int n asm("$5") = k->m_22; // the original's $a1
                        int q = e->m_02;

                        if ((short)n == -1) {
                            a[na++] = (lap << 29) | i;
                            k->m_10 = n;
                        } else if (q == -1) {
                            a[na++] = (lap << 29) | i;
                            k->m_10 = -2;
                        } else if (k->m_1C >= 0) {
                            register int s asm("$6") = func_80070D98(e)->m_0C * 4; // its $a2
                            int d = k->m_1C;

                            d = (d << 12) / s;

                            if (d >= 0x1000) {
                                d = 0xFFF;
                            }
                            func_8005044C((Trk31 *)r, (Mob31 *)k, e, d);
                            a[na++] = (lap << 29) | (k->m_18 << 3) | i;
                        }
                    }
                }
            } else if ((u8)m == 3) {
                int v, w;

                if (f30) {
                    v = k->m_0C << 3;
                } else {
                    v = k->m_04 << 3;
                }
                w = v | i;
                c[nc++] = w;
            } else if ((u8)m == 4 || (u8)m == 1) {
                b[nb++] = (k->m_04 << 3) | i;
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
        i = *p++ & 7;
        r->m_40[i] = r->m_16;
        r->m_2C[r->m_16++] = i;
    }
    for (p = a; na; na--) {
        i = *p++ & 7;
        r->m_40[i] = r->m_16;
        r->m_2C[r->m_16++] = i;
    }
    for (p = b; nb; nb--) {
        i = *p++ & 7;
        r->m_40[i] = r->m_16;
        r->m_2C[r->m_16++] = i;
    }
}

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
extern int gGameMode;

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
            if (r->m_00 == 8 || r->m_00 == 32 || gGameMode == 3) {
                j = i;
            } else if (gGameMode == 1) {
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
            b->m_0C = (&gGamePoints)[i];
            b++;
        }
    } else {
        for (; i < 5; i++) {
            (&gGamePoints)[i] = b->m_0C;
            b++;
        }
    }
}

static inline void VecZero31(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

/* An object of a kind made, placed and named, with its five parts. */
Def31 *func_800508B4(void *a, const char *name, int kind) {
    Def31 *o = 0;
    Vector3 v;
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
        o = MotoHumainInit(operator new(0x5D4));
        break;
    }
    if (o) {
        CobjetSetLods(o, &v, &r, 0);
        VecCopyL31(&o->m_64, &v);
        o->m_70 = r;
        CobjetSetRotationXYZ(o, &o->m_70, &o->m_64);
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
            sprintf(name, "Moto %d", i + 1);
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
        Def31 *d = func_800508B4(r, "Moto X", 2);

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
                res = RecordTableSetOne(r->m_1E3C, t, q, -1, b->m_43);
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
        CockpitUpdate(b->m_31C, b);
    }
}

// A vector turned by a matrix and moved by its translation, whose address is taken after the turn
// (into *tr, for the caller's later uses)
static inline void Turn31(MATRIX *r, Vector3 **tr, Vector3 *in, Vector3 *w, Vector3 *out) {
    VecRotate(r, in, w);
    *tr = (Vector3 *)r->t;
    VecAdd(w, *tr);
    VecCopyL31(out, w);
}

static inline void SetAll31(Vector3 *v, int k) {
    v->vx = v->vy = v->vz = k;
}

// The model's frame: the basis transposed, times its matrix
static inline void Frame31(MATRIX *m, MATRIX *t, MATRIX *r, MATRIX *p, Vector3 *tr) {
    MatInverse(t, m);
    MatMul(t, r, p);
    VecRotateGte(tr, (Vector3 *)p->t);
    VecAdd((Vector3 *)p->t, (Vector3 *)t->t);
}

// A corner put in the frame and added to the box
static inline void Corner31(Vector3 *c, MATRIX *p, Vector3 *v, Vector3 *lo, Vector3 *hi) {
    VecRotate(p, c, v);
    VecAdd(v, (Vector3 *)p->t);
    VecMin(lo, v);
    VecMax(hi, v);
}

/* A bike's box from its model's eight corners, put in the frame of its forward and up vectors;
 * out gets that frame. The corner table is a scalar for its address's one register ($s5), set
 * after the first call, and the translation's address is taken inside the first turn, after its
 * call, as the original's. */
void func_8005114C(Box31 *o, MATRIX *out, int pad) {
    int unused[16];
    int i;
    short *id;
    MATRIX r;
    Vector3 *tr;
    Vector3 u, w, x, v;
    MATRIX m, p, t;
    Vector3 *lo, *hi, *pw, *pv, *px;
    MATRIX *pm;
    int sh;

    r = o->m_2A4;
    r.t[0] = r.t[1] = r.t[2] = 0;
    VecSubTo(&u, &o->m_330[10].m_1C, &o->m_330[3].m_1C);
    i = 0;
    id = &D_800C6724;
    Turn31(&r, &tr, &u, &w, &u);
    u.vy = 0;
    VecNormalize(&u);
    pw = &w;
    w.vx = 0;
    pw->vy = 0x1000;
    w.vz = 0;
    pv = &v;
    px = &x;
    VecCross(pv, &u, pw);
    VecShrTo(px, pv, 12);
    m.m[0][0] = x.vx;
    m.m[0][1] = w.vx;
    m.m[0][2] = u.vx;
    m.m[1][0] = x.vy;
    m.m[1][1] = w.vy;
    m.m[1][2] = u.vy;
    m.m[2][0] = x.vz;
    m.m[2][1] = w.vz;
    m.m[2][2] = u.vz;
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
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
        int tx = pm->t[0];
        int ty = pm->t[1];
        int tz = pm->t[2];

        out->t[0] = tx;
        out->t[1] = ty;
        out->t[2] = tz;
        v.vx = tx;
        v.vy = ty;
        v.vz = tz;
    }
    sh = 12 - o->m_32C->m_1C;
    VecShl(lo, sh);
    VecShl(hi, sh);
    o->m_13C.vx -= pad;
    o->m_13C.vy -= pad;
    o->m_13C.vz -= pad;
    o->m_148.vx += pad;
    o->m_148.vy += pad;
    o->m_148.vz += pad;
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

/* The end of the file's .data (0x800C6724): the channels at the box's corners,
 * a string nothing reads and a table nothing reads by name */
short D_800C6724_def[8] asm("D_800C6724") = {3, 10, 27, 28, 29, 30, 5, 7};
char D_800C6734[] = "%s\\%s";
short D_800C673C[16] = {0x100, 0x138, 0x13C, 0x140, 0x144, 0x148, 0x14C, 0x150,
                        0x154, 0x170, 0x11C, 0x120, 0x124, 0x128, 0x12C, 0x130};
