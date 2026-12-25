#include "common.h"
#include "psyq.h"
#include "stdarg.h"
#include "langimg/cobjet.h"
#include "gte.h"
#include "mulshift.h"

/* (docs/matching/issue-67-langimg-chunk66.md) */

extern "C" {
// A plane: its normal, and its distance with the normal's side in the top bit
struct Plane66 {
    Vector3 *m_n;
    int m_d : 31;
    int m_flip : 1;
};

// What an object keeps at 0xA0
struct Sub66 {
    u8 m_00[0x1C];
    int m_1C;
    u8 m_20[0x24];
    int m_44; // a scale: 0x1555 or 0x1000
    u8 m_48[8];
};

// An object whose settings mark it to be redone (m_38 cleared)
struct Obj66 {
    int m_00, m_04, m_08, m_0C;
    int m_10, m_14;             // its size
    int m_18, m_1C, m_20, m_24; // its inner edges
    int m_28, m_2C;             // its centre
    int m_30, m_34;             // its inner size
    int m_38;                   // up to date
    int m_3C;
    int m_40, m_44, m_48, m_4C;
    struct Obj66 *m_50;
    int m_54, m_58, m_5C, m_60, m_64, m_68, m_6C, m_70;
    int m_74, m_78, m_7C, m_80, m_84, m_88, m_8C, m_90;
    int m_94;
    struct Virt66 *m_98;
    int m_9C;
    Sub66 m_sub; // 0xA0
    int m_F0, m_F4;
    short m_F8, m_FA, m_FC, m_FE;
    int m_100, m_104, m_108, m_10C;
};

// A GCC 2 vtable entry
struct VtEntry {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

#define VCALLV1(o, i, a) \
    (((void (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

// An object with a vtable at 0x14
struct Virt66 {
    int m_00;
    int m_04; // a rate
    u8 m_08[0xC];
    VtEntry *m_vtable;
};

// An entry found by its id (12 bytes)
struct Ent66 {
    int m_00, m_04;
    int m_id;
};

// A bit stream
// 16 bytes holding two halves of a word (at 6 and 0x0E)
struct Blk66 {
    u8 m_00[6];
    u16 m_06;
    u8 m_08[6];
    u16 m_0E;
};

// A bit stream over words, or over halves of words in 16-byte blocks
struct Bits66 {
    u32 *m_words; // 0x00
    Blk66 *m_blks;
    u32 *m_word; // 0x08, the position
    Blk66 *m_blk;
    int m_10;   // the words left
    int m_14;   // the halves left (two to a block)
    int m_18;   // the words, from the start
    int m_1C;   // the halves, from the start
    int m_20;   // the size
    short m_24; // 2 when written to
    s8 m_26;    // the words are ours to free
    s8 m_27;    // the bit in the current word
};

// Two words cleared
struct Pair66 {
    int m_00, m_04;
};

int func_80095794(Obj66 *o, int a, int b);
int func_800957C0(Obj66 *o, int a, int b);
int func_800957D4(Obj66 *o, int a, int b);
int func_800957E8(Obj66 *o, int a, int b);
int func_800957FC(Obj66 *o, int a, int b);
int func_80095810(Obj66 *o, Obj66 *a);
int func_80095820(Obj66 *o, int a);
int func_80095830(Obj66 *o, int a);
int func_80095840(Obj66 *o, int a);
int func_80095850(Obj66 *o, int a);
int func_80095860(Obj66 *o, int a);
int func_80095870(Obj66 *o, int a);
int func_80095880(Obj66 *o, int a);
int func_80095890(Obj66 *o, int a);
int func_800958D8(void);
void func_80096724(Bits66 *b);
int func_800968B0(Bits66 *b);
int func_80096900(Bits66 *b);
void func_80096978(Bits66 *b);
Pair66 *func_80096E7C(Pair66 *p);

extern void *D_800C8D94;
extern Ent66 *D_800CBE80;
extern char *D_800CBE84; // the entries' data
extern int D_800CBE88;
extern int D_800BF3A0[]; // sines and cosines by angle, two shorts each
void func_80096EC8(Plane66 *p, Vector3 *v);

// A named item of a list
struct Item66 {
    int m_00;
    char m_name[1];
};

// A list of named items
struct List66 {
    Item66 **m_items;
    int m_count;
};

// A track's point (12 bytes)
struct Pt66 {
    short m_x, m_z;
    short m_04;
    short m_idx; // 0x06
    int m_08;
};

struct Course66 {
    u8 m_00[0x54];
    Pt66 *m_pts;
};

// The player's bike, as far as it's read here
struct Bike66 {
    u8 m_00[0x52C];
    int m_52C;
};
// The run: its flags, the bike
struct Run66 {
    int m_00;
    u8 m_04[0xC];
    Bike66 *m_10;
};
struct Game66 {
    u8 m_00[0x378];
    Run66 *m_378;
    u8 m_37C[0x430 - 0x37C];
    int m_430; // the camera's view
    u8 m_434[0xC70 - 0x434];
    Course66 *m_C70;
};

// 8 bytes of something a point indexes
struct Rec66 {
    int m_00, m_04;
};

extern Game66 *D_800C5E14;
int func_80096538(int pos, u32 *buf, int n);
int func_80096F8C(Plane66 *p, Vector3 *v);
void *func_800A06AC(char *name, int a, int *size);
void func_800AC0B0(void *a, void *b);
void *func_800B5730(void *p, int size);
int func_80096290(char *name);
char *func_800A6344(char *s);
int func_800A60AC(char *a, char *b);
Vector3 *ApplyRotMatrixLV(Vector3 *a, Vector3 *b);

void func_80096ACC(Bits66 *b, int n, u32 v);
int func_8009662C(int pos, u32 *buf, int n);
// A 2 KB block read from the disc (alignment unknown, so copied as bytes)
struct Sect66 {
    u8 m_00[0x800];
};
extern Sect66 D_800D36D0, D_800D2ED0;
extern char D_800D4705[]; // a path: its first part is 0x35 bytes before
extern s8 D_800D2F6C[];
struct Root66 {
    char m_00[2];
};
extern const char D_800B7940[];
void *memcpy(void *d, const void *s, unsigned int n);
int func_800963E8(void);
int func_8009707C(Plane66 *p, Vector3 *v);
int func_800955C4(List66 *l, char *name);
Rec66 *WorldSetAnchor(int i, Rec66 *recs);
void func_80095684(Obj66 *o);

extern s8 D_800C9D74;
void *__builtin_new(unsigned int n);
Virt66 *func_800897C0(void *p);
void *malloc(unsigned int n);

#define VCALL2(o, i, a, b) \
    (((int (*)(void *, int, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, \
                                                          a, b))

int func_800960D0(Obj66 *o, int a, int n, int x);
void func_80096CA8(Bits66 *b, int v, ...);
void func_8009674C(Bits66 *b, u32 size, u32 *words, u32 cap, Blk66 *blks, u32 bytes);

void func_8009682C(Bits66 *b);
int func_800958E0(Obj66 *o);
void func_80096918(Bits66 *b, int mode);
void func_80096A64(Bits66 *b);
void func_80096980(Bits66 *b, u32 v);
u32 func_800969EC(Bits66 *b);
void func_80096C14(Bits66 *d, Bits66 *s);
int func_80096B74(Bits66 *b, int n);
int func_80096D84(Bits66 *b, int n, ...);

int func_800963BC(void);
// A camera's projection (chunk_65's Proj65)
struct Proj66 {
    int m_00;
    int m_04;
    int m_08;
    int m_0C;
    int m_10;
    int m_14;
    int m_18;
    int m_1C;
    int m_20;
    int m_24;
    int m_28;
    int m_2C;
    int m_30;
    int m_34;
    int m_38;
    int m_3C;
    int m_40;
    int m_44;
    int m_48;
    int m_4C;
};
struct Owner66 {
    u8 m_00[0x13C];
    struct Proj66 *m_13C;
};
// A view: its position and its projection
struct View66 {
    u8 m_00[8];
    int m_08;
    int m_0C;
    u8 m_10[0x8C];
    Owner66 *m_9C;
    Proj66 m_A0;
    int m_F0;
};
extern short D_800BA884[];
long ratan2(long y, long x);
void func_80095F84(View66 *o);
int func_80096884(Bits66 *b);
int func_800968D4(Bits66 *b);
int func_80096508(void);
void func_800958A0(RECT *r);
int func_8009593C(Obj66 *o);
void func_80096E8C(Plane66 *p, Vector3 *n, Vector3 *v);
int func_8009574C(Obj66 *o, RECT *r);
void func_800966DC(Bits66 *b);
void func_800961A0(Obj66 *o);
Ent66 *func_80096240(int id);
int func_800961EC(Obj66 *o, int a);
void func_80096E28(short *a, Vector3 *v, int s);
struct Vec66;
struct VPos66;
void VecShiftTo22Bits(Vec66 *v);
int RndFaceIsFront(VPos66 *a, VPos66 *b, VPos66 *c);
void WorldDraw(void);
}

// chunk_65's renderer state (Rnd65), in the scratchpad and kept in $t9
struct Rnd66 {
    short m_x0; // the screen's bounds
    short m_x1;
    short m_y0;
    short m_y1;
    u_long *m_ot;    // the ordering table
    u8 *m_packet;    // the next free packet
    void *m_freeVtx; // the next free vertex
    u8 m_14[9];
    s8 m_subdivLeft; // the subdivisions
    short m_1E;
    short m_20;
    short m_splitLength;
    short m_24; // RndFaceIsFront's scale
};
// The screen drawn to, as far as it's read here
struct Scr66 {
    int m_00, m_04, m_08, m_0C; // its rectangle
    u8 m_10[0xEC - 0x10];
    u16 m_EC;
    u8 m_EE[0xF8 - 0xEE];
    short m_F8;
    short m_FA;
};
extern "C" {
extern Scr66 *D_800C8D90;
extern u8 *D_800C8C70;     // the next free GPU packet
extern u_long *D_800CBDC0; // the ordering table
extern u16 gRndSplitLength;
long SetSp(long sp);
void WorldDrawObjects(void);
}
// A vertex's position (chunk_65's Vtx65)
struct VPos66 {
    short x, y, z;
};
struct Vec66 {
    int x, y, z;
};
// The rotation times V0, plus the translation (mvmva 1, 0, 0, 0, 0)
#define GTE_RTV0TR66() __asm__ volatile("nop\n\tnop\n\t.word 0x4A480012")
// The outer product of the rotation's diagonal and IR (op 1)
#define GTE_OP66() __asm__ volatile("nop\n\tnop\n\t.word 0x4B78000C")
// The rotation times IR (mvmva 1, 0, 3, 3, 0)
#define GTE_RTIR66() __asm__ volatile("nop\n\tnop\n\t.word 0x4A49E012")
// The light matrix times IR (mvmva 1, 1, 3, 3, 0)
#define GTE_LIR66() __asm__ volatile("nop\n\t.word 0x4A4BE012")
// The flags and MAC1 read in one statement: two registers live together
// (written as two moves, GCC gave them one register and the result $v0 first)
#define GTE_GET_FLAG_MAC1(f, m) __asm__ volatile("cfc2 %0, $31\n\tmfc2 %1, $25" : "=r"(f), "=r"(m))

/* Whether the face a, b, c faces the camera (WorldDrawObjects' test where a
 * point is off the screen and NCLIP can't tell): its normal (the cross product
 * of two edges, each normalised by VecShiftTo22Bits) through the rotation,
 * against a's position through the rotation and translation scaled by the
 * state's 0x24 (the light matrix holds it for the product): 1 when their
 * product is below 1. */
int RndFaceIsFront(VPos66 *a, VPos66 *b, VPos66 *c) {
    register Rnd66 *g asm("$25");
    int t;
    Vec66 e1;
    Vec66 e2;
    Vec66 n;
    int m[5];
    short q[4];
    int x, y;
    int f;

    GTE_LWC2(0, 0, a);
    GTE_LWC2(1, 4, a);
    GTE_RTV0TR66();
    GTE_CFC2(t, 0);
    m[0] = t;
    GTE_CFC2(t, 1);
    m[1] = t;
    GTE_CFC2(t, 2);
    m[2] = t;
    GTE_CFC2(t, 3);
    m[3] = t;
    GTE_CFC2(t, 4);
    m[4] = t;
    e1.x = b->x - a->x;
    e1.y = b->y - a->y;
    e1.z = b->z - a->z;
    e2.x = c->x - a->x;
    e2.y = c->y - a->y;
    e2.z = c->z - a->z;
    VecShiftTo22Bits(&e1);
    VecShiftTo22Bits(&e2);
    GTE_MFC2(x, 9);
    q[0] = x;
    GTE_MFC2(y, 10);
    q[1] = y;
    GTE_MFC2(x, 11);
    q[2] = x;
    t = e1.x;
    GTE_CTC2(t, 0);
    t = e1.y;
    GTE_CTC2(t, 2);
    t = e1.z;
    GTE_CTC2(t, 4);
    t = e2.x;
    GTE_MTC2(t, 9);
    t = e2.y;
    GTE_MTC2(t, 10);
    t = e2.z;
    GTE_MTC2(t, 11);
    GTE_OP66();
    GTE_CFC2(f, 31);
    GTE_MFC2(t, 25);
    n.x = t;
    GTE_MFC2(t, 26);
    n.y = t;
    GTE_MFC2(t, 27);
    n.z = t;
    VecShiftTo22Bits(&n);
    GTE_LWC2(9, 0, &n.x);
    GTE_LWC2(10, 0, &n.y);
    GTE_LWC2(11, 0, &n.z);
    t = m[0];
    GTE_CTC2(t, 0);
    t = m[1];
    GTE_CTC2(t, 1);
    t = m[2];
    GTE_CTC2(t, 2);
    t = m[3];
    GTE_CTC2(t, 3);
    t = m[4];
    GTE_CTC2(t, 4);
    GTE_RTIR66();
    q[0] = (q[0] * g->m_24) >> 8;
    q[2] = (q[2] * g->m_24) >> 8;
    t = *(int *)&q[0];
    GTE_CTC2(t, 8);
    t = *(int *)&q[2];
    GTE_CTC2(t, 9);
    GTE_CFC2(f, 31);
    GTE_LIR66();
    GTE_GET_FLAG_MAC1(y, x);
    return x < 1;
}

/* A track point moved into the camera's frame (the GTE's translation), and what
 * it indexes. ApplyRotMatrixLV returns its output (PsyQ's VECTOR *): declared
 * void, the rotated words were loaded into $v0 and $v1. The translation goes in
 * with three ctc2s, its words read into fresh locals in the order y, z, x. */
Rec66 *WorldSetAnchor(int i, Rec66 *recs) {
    Vector3 v;
    int x;
    int y;
    int z;
    Pt66 *p;
    Camera *c = D_800C8864;

    y = -c->m_pos.vy >> 5;
    p = &D_800C5E14->m_C70->m_pts[i];
    x = p->m_x << 12;
    z = p->m_z << 12;
    x -= c->m_pos.vx;
    z -= c->m_pos.vz;
    v.vy = y;
    v.vx = x >> 5;
    v.vz = z >> 5;
    ApplyRotMatrixLV(&v, &v);
    {
        int ty = v.vy;
        int tz = v.vz;
        int tx = v.vx;
        GTE_CTC2(tx, 5);
        GTE_CTC2(ty, 6);
        GTE_CTC2(tz, 7);
    }
    return &recs[p->m_idx];
}

/* The models drawn through chunk_65's renderer: its state set up in the
 * scratchpad from the screen (4 subdivisions, 5 for some views of the run),
 * the rotation and translation doubled for it, the stack moved into the
 * scratchpad around WorldDrawObjects, then the matrix put back. */
void WorldDraw(void) {
    register Rnd66 *g asm("$25");
    Scr66 *sc;
    Run66 *r;
    int r0, r1, r2, r3, r4, t0, t1, t2;
    int m;
    int x, y;
    long sp;

    // The state's address set in $t9 by an asm: assigned in C, the screen's
    // pointer is loaded before the prologue and the registers move
    __asm__ volatile("lui $25, 0x1F80");
    sc = D_800C8D90;
    x = sc->m_00;
    g->m_x0 = x;
    y = sc->m_04;
    g->m_y0 = y;
    x += sc->m_08;
    g->m_x1 = x;
    y += sc->m_0C;
    g->m_y1 = y;
    g->m_packet = D_800C8C70;
    g->m_freeVtx = (void *)0x1F800028;
    g->m_ot = D_800CBDC0 + 1;
    g->m_subdivLeft = 4;
    {
        int a = sc->m_F8;

        g->m_1E = a;
    }
    {
        int b = sc->m_FA;

        g->m_20 = b;
    }
    g->m_splitLength = gRndSplitLength;
    g->m_24 = sc->m_EC;
    r = D_800C5E14->m_378;
    if (!(r->m_00 & 0xA8)) {
        if (r->m_10->m_52C == 5) {
            g->m_subdivLeft = 5;
        } else {
            int v = D_800C5E14->m_430;

            if (v < 9) {
                if (!(v < 7)) {
                    g->m_subdivLeft = 5;
                }
            }
        }
    }
    GTE_CTC2(0, 27);
    GTE_CTC2(0, 28);
    GTE_CFC2(r0, 0);
    GTE_CFC2(r1, 1);
    GTE_CFC2(r2, 2);
    GTE_CFC2(r3, 3);
    GTE_CFC2(r4, 4);
    GTE_CFC2(t0, 5);
    GTE_CFC2(t1, 6);
    GTE_CFC2(t2, 7);
    m = 0x7FFF7FFF;
    {
        int a = (r0 & m) << 1;
        int b = (r1 & m) << 1;
        int c = (r2 & m) << 1;
        int d = (r3 & m) << 1;
        int e = r4 << 1;
        int f = t0 << 1;
        int h = t1 << 1;
        int k = t2 << 1;

        GTE_CTC2(a, 0);
        GTE_CTC2(b, 1);
        GTE_CTC2(c, 2);
        GTE_CTC2(d, 3);
        GTE_CTC2(e, 4);
        GTE_CTC2(f, 5);
        GTE_CTC2(h, 6);
        GTE_CTC2(k, 7);
    }
    sp = SetSp(0x1F8003F0);
    WorldDrawObjects();
    SetSp(sp);
    GTE_CTC2(r0, 0);
    GTE_CTC2(r1, 1);
    GTE_CTC2(r2, 2);
    GTE_CTC2(r3, 3);
    GTE_CTC2(r4, 4);
    GTE_CTC2(t0, 5);
    GTE_CTC2(t1, 6);
    GTE_CTC2(t2, 7);
}

/* The index of the item with this name (any case), or -1. */
int func_800955C4(List66 *l, char *name) {
    char buf[257];
    int r = -1;
    int i;

    strncpy(buf, name, 256);
    buf[256] = 0;
    func_800A6344(buf);
    if (l->m_items) {
        for (i = 0; r == -1 && i < l->m_count; i++) {
            if (l->m_items[i] && l->m_items[i]->m_name &&
                !func_800A60AC(buf, l->m_items[i]->m_name)) {
                r = i;
            }
        }
    }
    return r;
}

/* The constructor. */
void func_80095684(Obj66 *o) {
    o->m_44 = 1;
    o->m_00 = 0x7FFFFFFF;
    o->m_04 = 0x7FFFFFFF;
    o->m_08 = 0x7FFFFFFF;
    o->m_0C = 0x7FFFFFFF;
    o->m_10 = 0;
    o->m_14 = 0;
    o->m_F8 = 0;
    o->m_FA = 0;
    o->m_FC = 0;
    o->m_FE = 0;
    o->m_3C = 0;
    o->m_40 = 0;
    o->m_38 = 0;
    o->m_48 = 0;
    o->m_98 = 0;
    o->m_94 = 0;
    o->m_50 = 0;
    o->m_54 = 0;
    o->m_58 = 0;
    o->m_5C = 0;
    o->m_60 = 0;
    o->m_6C = 0x7FFFFFFF;
    o->m_70 = 0x7FFFFFFF;
    o->m_64 = 0x7FFFFFFF;
    o->m_68 = 0x7FFFFFFF;
    o->m_74 = 0;
    o->m_78 = 0;
    o->m_7C = 0;
    o->m_80 = 0;
    o->m_84 = 0;
    o->m_88 = 0;
    o->m_8C = 0;
    o->m_90 = 0;
    o->m_4C = 0x110;
    o->m_9C = 0;
    o->m_F0 = 0x276000;
    o->m_F4 = 0x276000;
    o->m_100 = 0;
    o->m_10C = 0;
    o->m_104 = 0x1000;
    o->m_108 = 0x1000;
}

int func_8009574C(Obj66 *o, RECT *r) {
    int ok = 0;

    if (o->m_38) {
        r->x = o->m_00;
        r->y = o->m_04;
        r->w = o->m_08;
        r->h = o->m_0C;
        ok = 1;
    }
    return ok;
}

/* The size set, if both are at least 2. */
int func_80095794(Obj66 *o, int a, int b) {
    int r = 0;

    if (a >= 2 && b >= 2) {
        r = 1;
        o->m_10 = a;
        o->m_14 = b;
    }
    return r;
}

int func_800957C0(Obj66 *o, int a, int b) {
    o->m_54 = a;
    o->m_74 = b;
    o->m_38 = 0;
    return 1;
}

int func_800957D4(Obj66 *o, int a, int b) {
    o->m_58 = a;
    o->m_78 = b;
    o->m_38 = 0;
    return 1;
}

int func_800957E8(Obj66 *o, int a, int b) {
    o->m_5C = a;
    o->m_7C = b;
    o->m_38 = 0;
    return 1;
}

int func_800957FC(Obj66 *o, int a, int b) {
    o->m_60 = a;
    o->m_80 = b;
    o->m_38 = 0;
    return 1;
}

int func_80095810(Obj66 *o, Obj66 *a) {
    o->m_50 = a;
    o->m_38 = 0;
    return 1;
}

int func_80095820(Obj66 *o, int a) {
    o->m_64 = a;
    o->m_38 = 0;
    return 1;
}

int func_80095830(Obj66 *o, int a) {
    o->m_68 = a;
    o->m_38 = 0;
    return 1;
}

int func_80095840(Obj66 *o, int a) {
    o->m_6C = a;
    o->m_38 = 0;
    return 1;
}

int func_80095850(Obj66 *o, int a) {
    o->m_70 = a;
    o->m_38 = 0;
    return 1;
}

int func_80095860(Obj66 *o, int a) {
    o->m_84 = a;
    o->m_38 = 0;
    return 1;
}

int func_80095870(Obj66 *o, int a) {
    o->m_88 = a;
    o->m_38 = 0;
    return 1;
}

int func_80095880(Obj66 *o, int a) {
    o->m_8C = a;
    o->m_38 = 0;
    return 1;
}

int func_80095890(Obj66 *o, int a) {
    o->m_90 = a;
    o->m_38 = 0;
    return 1;
}

/* At least 2 by 2. */
void func_800958A0(RECT *r) {
    if (r->w < 2) {
        r->w = 2;
    }
    if (r->h < 2) {
        r->h = 2;
    }
}

int func_800958D8(void) {
    return 1;
}

/* Placed after the one before it (m_50), if that one is placed. */
int func_800958E0(Obj66 *o) {
    o->m_3C = 1;
    if (o->m_50) {
        if (o->m_50->m_3C) {
            o->m_104 = o->m_50->m_108 + 0x1000;
        } else {
            o->m_3C = 0;
        }
    } else {
        o->m_104 = 0;
    }
    o->m_108 = o->m_104 + o->m_100;
    return 1;
}

/* Placed against its neighbours (m_54 left, m_58 right, m_5C above, m_60
 * below) or by its sizes and positions (0x7FFFFFFF when unset), then its
 * edges and centre; m_38 cleared if a neighbour isn't placed yet. */
#ifdef NON_MATCHING
// A size: absolute above 1.0 (16.16), else a fraction of the whole
static inline int Size66(int v, int *whole, int d) {
    if (v > 0x10000) {
        return v >> 16;
    }
    return v * (*whole - d) >> 16;
}

// The layout's branches are the original's, but the tails differ: GCC merges the branches' final +1 into one block (and keeps the width's rest inline) where the original repeats it in each branch's delay slot and shares the m_10 - m_78 - x tail, which shifts the rest (80 off aligned, from 86 with two stores in do { } while (0), a greedy sweep).
int func_8009593C(Obj66 *o) {
    int r = 0;
    RECT rc;
    Obj66 *a, *b;
    short e;

    o->m_38 = 1;
    a = (Obj66 *)o->m_54;
    if (a) {
        b = (Obj66 *)o->m_58;
        if (b) {
            if (!a->m_38 || !b->m_38) {
                goto fail_x;
            }
            rc.x = o->m_74 + (a->m_00 + a->m_08);
            rc.w = b->m_00 - o->m_78 - rc.x + 1;
        } else {
            if (!a->m_38) {
                goto fail_x;
            }
            rc.x = o->m_74 + (a->m_00 + a->m_08);
            if (o->m_64 != 0x7FFFFFFF) {
                rc.w = Size66(o->m_64, &o->m_10, 0);
            } else {
                rc.w = o->m_10 - o->m_78 - rc.x;
            }
        }
    } else {
        b = (Obj66 *)o->m_58;
        if (b) {
            if (!b->m_38) {
                goto fail_x;
            }
            e = b->m_00 - o->m_78;
            if (o->m_64 != 0x7FFFFFFF) {
                rc.w = Size66(o->m_64, &o->m_10, 0);
                rc.x = e - rc.w + 1;
            } else if (o->m_6C != 0x7FFFFFFF) {
                rc.x = Size66(o->m_6C, &o->m_10, 1);
                rc.w = e - rc.x + 1;
            } else {
                rc.x = o->m_74;
                rc.w = e - rc.x + 1;
            }
        } else {
            if (o->m_6C == 0x7FFFFFFF) {
                rc.x = o->m_74;
            } else {
                rc.x = Size66(o->m_6C, &o->m_10, 1);
            }
            if (o->m_64 != 0x7FFFFFFF) {
                rc.w = Size66(o->m_64, &o->m_10, 0);
            } else {
                rc.w = o->m_10 - o->m_78 - rc.x;
            }
        }
    }
    goto y;
fail_x:
    o->m_38 = 0;
y:
    if (o->m_38) {
        a = (Obj66 *)o->m_5C;
        if (a) {
            b = (Obj66 *)o->m_60;
            if (b) {
                if (!a->m_38 || !b->m_38) {
                    goto fail_y;
                }
                rc.y = o->m_7C + (a->m_04 + a->m_0C);
                rc.h = b->m_04 - o->m_80 - rc.y + 1;
            } else {
                if (!a->m_38) {
                    goto fail_y;
                }
                rc.y = o->m_7C + (a->m_04 + a->m_0C);
                if (o->m_68 != 0x7FFFFFFF) {
                    rc.h = Size66(o->m_68, &o->m_14, 0);
                } else {
                    rc.h = o->m_14 - o->m_80 - rc.y;
                }
            }
        } else {
            b = (Obj66 *)o->m_60;
            if (b) {
                int f;

                if (!b->m_38) {
                    goto fail_y;
                }
                f = b->m_04 - o->m_80;
                if (o->m_68 != 0x7FFFFFFF) {
                    rc.h = Size66(o->m_68, &o->m_14, 0);
                    rc.y = f - rc.h + 1;
                } else if (o->m_70 != 0x7FFFFFFF) {
                    rc.y = Size66(o->m_70, &o->m_14, 1);
                    rc.h = f - rc.y + 1;
                } else {
                    rc.y = o->m_7C;
                    rc.h = f - rc.y;
                }
            } else {
                if (o->m_70 == 0x7FFFFFFF) {
                    rc.y = o->m_7C;
                } else {
                    rc.y = Size66(o->m_70, &o->m_14, 1);
                }
                if (o->m_68 != 0x7FFFFFFF) {
                    rc.h = Size66(o->m_68, &o->m_14, 0);
                } else {
                    rc.h = o->m_14 - o->m_80 - rc.y;
                }
            }
        }
        goto done;
    fail_y:
        o->m_38 = 0;
    }
done:
    if (o->m_38) {
        r = 1;
        func_800958A0(&rc);
        o->m_00 = rc.x;
        o->m_08 = rc.w;
        o->m_18 = rc.x + o->m_84;
        o->m_1C = rc.x + rc.w - (o->m_88 + 1);
        o->m_04 = rc.y;
        o->m_0C = rc.h;
        do {
            o->m_20 = rc.y + o->m_8C;
        } while (0);
        o->m_24 = rc.y + rc.h - (o->m_90 + 1);
        o->m_F8 = o->m_FC = o->m_00 + rc.w / 2;
        do {
            o->m_FA = o->m_FE = o->m_04 + rc.h / 2;
        } while (0);
    } else {
        o->m_00 = 0;
        o->m_04 = 0;
        o->m_08 = 2;
        o->m_0C = 2;
        o->m_18 = 0;
        o->m_1C = 1;
        o->m_20 = 0;
        o->m_24 = 1;
    }
    o->m_28 = (o->m_18 + o->m_1C) / 2;
    o->m_2C = (o->m_20 + o->m_24) / 2;
    o->m_30 = o->m_1C - o->m_18 + 1;
    o->m_34 = o->m_24 - o->m_20 + 1;
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_66", func_8009593C);
#endif

// The projection's derived values (chunk_65's LensUpdate, chunk_60's func_800893E8)
static inline void Proj66Set(Proj66 *p) {
    int a = p->m_20 * p->m_44 / p->m_24;
    int t;

    p->m_14 = p->m_00;
    p->m_18 = p->m_04;
    p->m_28 = p->m_08;
    p->m_30 = p->m_10;
    p->m_2C = p->m_0C;
    p->m_40 = a;
    t = (p->m_08 << 12) / (D_800BA884[(p->m_10 / 2) & 0xFFF] * 2);
    p->m_3C = t;
    p->m_38 = ratan2(p->m_0C << 12, t * (a << 1)) * 2;
    p->m_4C = (p->m_40 * p->m_40) >> 16;
    p->m_48 = (D_800BA884[(p->m_30 / 2) & 0xFFF] << 8) / D_800BA884[(p->m_34 / 2) & 0xFFF];
}

/* The view's projection given its size, then passed to its owner. */
void func_80095F84(View66 *o) {
    Proj66 *p = &o->m_A0;

    int x = o->m_08;
    int y = o->m_0C;

    p->m_08 = x;
    p->m_0C = y;
    Proj66Set(p);
    o->m_F0 = p->m_3C << 12;
    if (o->m_9C) {
        o->m_9C->m_13C = p;
    }
}

/* The scale set (0x1555 when D_800C9D74 is set), then, for n > 0, the
 * object at 0x98 (made first if there's none) given n and x through its
 * third virtual function. Returns what that returned, or 0. */
// The scale stored in both branches (the stores cross-jumped into one, the
// value left in $v0 as the original's), and the object made inside the test
// of the one if, so r stays a variable to the shared return.
int func_800960D0(Obj66 *o, int a, int n, int x) {
    int r = 0;
    Sub66 *s = &o->m_sub;

    if (D_800C9D74) {
        s->m_44 = 0x1555;
    } else {
        s->m_44 = 0x1000;
    }
    if (n > 0) {
        if (o->m_98 || (o->m_98 = func_800897C0(__builtin_new(0x18)))) {
            r = VCALL2(o->m_98, 2, n, x);
            s->m_1C = n;
        }
    }
    return r;
}

void func_800961A0(Obj66 *o) {
    if (o->m_98) {
        VCALLV1(o->m_98, 1, 3);
    }
}

int func_800961EC(Obj66 *o, int a) {
    o->m_100 = a;
    o->m_108 = o->m_104 + a;
    if (a && o->m_98) {
        o->m_10C = (o->m_98->m_04 << 18) / (a >> 6);
    } else {
        o->m_10C = 0;
    }
    o->m_3C = 0;
    return 1;
}

/* The entry with this id, or 0. */
Ent66 *func_80096240(int id) {
    int i;
    Ent66 *r = 0;

    for (i = 0; i < D_800CBE88; i++) {
        if (D_800CBE80[i].m_id == id) {
            r = &D_800CBE80[i];
            break;
        }
    }
    return r;
}

#ifdef NON_MATCHING
/* The scheduler's order at the top: every register as the original, but
 * DrawSync's 0 set later, the entries' pointer and its store before the
 * count's read, and the size read before the count's store (10 off by
 * position, 3 aligned; from a pruned search of the values' variables and
 * the statements' places, see the write-up) */
/* A pack loaded: its entries, an image sent to VRAM, the rest freed; the
 * PLAL entries' pointers made absolute. */
int func_80096290(char *name) {
    int size;
    int *h = (int *)func_800A06AC(name, 0, &size);
    char *a;
    int y;
    char *b;
    int i;
    int n;
    int k;
    int e; // the entries, then the size cut
    int m;
    int d;
    int t;
    int r;
    int x;
    int m2;

    e = (int)(h + 2);
    D_800C8D94 = h;
    D_800CBE80 = (Ent66 *)e;
    n = h[0];
    D_800CBE88 = n;
    /* The size cut to the image's end: size - (size - (x + 16)), which the
     * original computes. Written as one expression it folds to x + 16; with
     * the inner size updated in place (t) and the outer a copy (r), combine
     * can't substitute the copy across t's update. */
    t = size;
    k = h[1];
    m = n * 12;
    d = e + m;
    D_800CBE84 = (char *)d;
    r = t;
    x = k + m;
    y = x + 8;
    a = (char *)h + y;
    y = x + 16;
    b = (char *)h + y;
    m2 = m + 16;
    k += m2;
    t -= k;
    e = r - t;
    size = e;
    DrawSync(0);
    func_800AC0B0(a, b);
    DrawSync(0);
    D_800C8D94 = func_800B5730(D_800C8D94, size);
    for (i = 0; i < D_800CBE88; i++) {
        if (D_800CBE80[i].m_04 == 0x4C41504C) {
            int *p = (int *)(D_800CBE84 + D_800CBE80[i].m_00);

            p[2] = (int)D_800CBE84 + p[2];
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_66", func_80096290);
#endif

int func_800963BC(void) {
    if (D_800C8D94) {
        free(D_800C8D94);
        D_800C8D94 = 0;
    }
    return 1;
}

/* The disc's sector 16 read and kept; the path reset to its root, after the
 * volume's name. */
int func_800963E8(void) {
    if (!func_8009662C(0x10, (u32 *)&D_800D36D0, 2)) {
        return 0;
    }
    D_800D2ED0 = D_800D36D0;
    *(Root66 *)D_800D4705 = *(Root66 *)D_800B7940;
    memcpy(D_800D4705 - 0x35, D_800D2F6C, D_800D2F6C[0x20] + 0x21);
    return 1;
}

// The root's path, "\\": what func_800963E8 copies (an inlined strcpy), after it
// in .rodata. Defined after the function so that it isn't folded into a copy.
extern "C" const char D_800B7940[4] __attribute__((section(".rodata"))) = "\\";

/* The CD's shell open bit. */
int func_80096508(void) {
    u32 res[8];

    CdControlB(1, 0, (u_char *)res);
    return (res[0] >> 4) & 1;
}

/* n sectors read from pos: at double speed, until a disk error. */
int func_80096538(int pos, u32 *buf, int n) {
    u_char param[8];
    u_char res[8];
    CdlLOC loc;
    int i = 0;
    int r;

    param[0] = 0x80;
    if (!CdControlB(0xE, param, res)) {
        return 0;
    }
    CdIntToPos(pos, &loc);
    if (!CdControlB(6, (u_char *)&loc, res)) {
        return 0;
    }
    do {
        r = CdReady(0, res);
        if (r == 5) {
            return 0;
        }
        if (r == 1) {
            if (!CdGetSector(buf, 0x200)) {
                return 0;
            }
            buf += 0x200;
            i++;
        }
    } while (i < n);
    return CdControlB(9, 0, res) != 0;
}

/* A CD read, tried 20 times: the drive started again when its shell was
 * opened, and for the last ten tries. */
int func_8009662C(int pos, u32 *buf, int n) {
    int tries = 20;
    int opened = 0;
    int ok;

    for (;;) {
        while (func_80096508()) {
            opened = 1;
        }
        if (opened || tries < 10) {
            CdInit();
            opened = 0;
        }
        ok = func_80096538(pos, buf, n);
        if (--tries < 0) {
            return 0;
        }
        if (ok) {
            return 1;
        }
    }
}

/* The stream emptied. */
void func_800966DC(Bits66 *b) {
    b->m_words = 0;
    b->m_blks = 0;
    b->m_word = 0;
    b->m_blk = 0;
    b->m_10 = 0;
    b->m_14 = 0;
    b->m_18 = 0;
    b->m_1C = 0;
    b->m_26 = 0;
    b->m_20 = 0;
    b->m_24 = 0;
    func_80096724(b);
}

/* Back to the start. */
void func_80096724(Bits66 *b) {
    b->m_27 = 0;
    b->m_word = b->m_words;
    b->m_blk = b->m_blks;
    b->m_10 = b->m_18;
    b->m_14 = b->m_1C;
}

/* The stream over the blocks first, then the words (allocated if none are
 * given); its size, what fitted. The blocks' size rounded and their share
 * are variables of their own (with bytes and n reused, 13 off). */
void func_8009674C(Bits66 *b, u32 size, u32 *words, u32 cap, Blk66 *blks, u32 bytes) {
    int left = (size >> 2) << 2;
    int n;
    u32 by;

    cap = (cap >> 2) << 2;
    by = (bytes >> 4) << 4;
    if (blks && by) {
        int h = by >> 2;
        int m;

        b->m_blks = blks;
        m = h < left ? h : left;
        b->m_1C = (u32)m >> 1;
        left -= m;
    }
    if (left) {
        if (words) {
            b->m_words = words;
            n = cap ? (cap < left ? cap : left) : left;
        } else {
            b->m_words = (u32 *)malloc(left);
            b->m_26 = 1;
            n = left;
        }
        b->m_18 = (u32)n >> 2;
        left -= n;
    }
    b->m_20 = size - left;
}

/* The destructor. */
void func_8009682C(Bits66 *b) {
    if (b->m_26 && b->m_words) {
        free(b->m_words);
        func_800966DC(b);
    }
    func_800966DC(b);
}

int func_80096884(Bits66 *b) {
    int r = 0;

    if (b->m_words || b->m_blks) {
        r = 1;
    }
    return r;
}

/* At the end. */
int func_800968B0(Bits66 *b) {
    int r = 0;

    if (!b->m_10) {
        r = !b->m_14;
    }
    return r;
}

int func_800968D4(Bits66 *b) {
    return b->m_20 - func_80096900(b);
}

int func_80096900(Bits66 *b) {
    return b->m_10 * 4 + b->m_14 * 2;
}

void func_80096918(Bits66 *b, int mode) {
    if (b->m_24) {
        func_80096978(b);
    }
    func_80096724(b);
    b->m_24 = mode;
    if (mode == 2) {
        func_80096980(b, 0);
    }
}

void func_80096978(Bits66 *b) {
    b->m_24 = 0;
}

void func_80096980(Bits66 *b, u32 v) {
    if (!func_800968B0(b)) {
        if (b->m_14) {
            b->m_blk->m_06 = v;
            b->m_blk->m_0E = v >> 16;
        } else {
            *b->m_word = v;
        }
    }
}

u32 func_800969EC(Bits66 *b) {
    u32 r = 0;

    if (!func_800968B0(b)) {
        if (b->m_14) {
            r = b->m_blk->m_06 | (b->m_blk->m_0E << 16);
        } else {
            r = *b->m_word;
        }
    }
    return r;
}

/* On to the next word. */
void func_80096A64(Bits66 *b) {
    if (!func_800968B0(b)) {
        if (b->m_14) {
            b->m_14 -= 2;
            b->m_blk++;
        } else {
            b->m_10--;
            b->m_word++;
        }
    }
}

/* n bits of v written. */
void func_80096ACC(Bits66 *b, int n, u32 v) {
    int pos = b->m_27 + n;
    u32 x;

    n = 32 - n;
    x = (v << n) >> n;
    func_80096980(b, func_800969EC(b) | (x << b->m_27));
    if (pos >= 32) {
        func_80096A64(b);
        pos -= 32;
        func_80096980(b, b->m_27 ? x >> (32 - b->m_27) : 0);
    }
    b->m_27 = pos;
}

/* n bits read, sign-extended. */
int func_80096B74(Bits66 *b, int n) {
    int pos = b->m_27 + n;
    u32 v = func_800969EC(b) >> b->m_27;

    if (pos >= 32) {
        func_80096A64(b);
        pos -= 32;
        if (b->m_27) {
            v |= func_800969EC(b) << (32 - b->m_27);
        }
    }
    b->m_27 = pos;
    n = 32 - n;
    return (int)(v << n) >> n;
}

/* s copied into d. */
void func_80096C14(Bits66 *d, Bits66 *s) {
    if (func_80096884(s)) {
        func_80096918(d, 2);
        func_80096724(s);
        while (!func_800968B0(d)) {
            func_80096980(d, func_800969EC(s));
            func_80096A64(d);
            func_80096A64(s);
        }
        func_80096724(d);
    }
}

/* v written with the first width of the list (to -1) it fits, after a 1 bit
 * (a 0 bit for each width it doesn't). */
// The range's two ends in locals (lo = -lim, hi = lim - 1), and the next
// width read in the loop's test: its copy into w goes in the back branch's
// delay slot, as the original's.
void func_80096CA8(Bits66 *b, int v, ...) {
    va_list ap;
    int w;

    va_start(ap, v);
    while ((w = va_arg(ap, int)) != -1) {
        int lim = 1 << (w - 1);
        int lo = -lim;
        int hi = lim - 1;

        if (v >= lo && v <= hi) {
            func_80096ACC(b, 1, 1);
            func_80096ACC(b, w, v);
            return;
        }
        func_80096ACC(b, 1, 0);
    }
}

/* For each width of the list (to -1), a bit: when it's set, a value of that
 * width read. */
int func_80096D84(Bits66 *b, int n, ...) {
    int r = 0;
    int w = n;
    va_list ap;

    va_start(ap, n);
    while (w != -1) {
        if (func_80096B74(b, 1)) {
            r = func_80096B74(b, w);
            break;
        }
        w = va_arg(ap, int);
    }
    va_end(ap);
    return r;
}

/* A vector from an angle's sine and cosine, with s bits of fraction. */
void func_80096E28(short *a, Vector3 *v, int s) {
    int t = 0;

    if (*a >= 0) {
        t = D_800BF3A0[*a];
    }
    v->vx = ((t >> 16) << 18) >> (30 - s);
    v->vy = 0;
    v->vz = (t << 18) >> (30 - s);
}

Pair66 *func_80096E7C(Pair66 *p) {
    p->m_00 = 0;
    p->m_04 = 0;
    return p;
}

/* The plane through v with the normal n. */
void func_80096E8C(Plane66 *p, Vector3 *n, Vector3 *v) {
    Vector3 *d = p->m_n;
    int x = n->vx;
    int y = n->vy;
    int z = n->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
    func_80096EC8(p, v);
}

/* The plane's distance set from a point on it. */
void func_80096EC8(Plane66 *p, Vector3 *v) {
    int x = MULSHIFT(p->m_n->vx, v->vx, 26);
    int y = MULSHIFT(p->m_n->vy, v->vy, 26);
    int z = MULSHIFT(p->m_n->vz, v->vz, 26);

    p->m_d = -(x + y + z);
    p->m_flip = 0;
}

/* A point's distance from a plane, on x and z only. */
int func_80096F8C(Plane66 *p, Vector3 *v) {
    int d;

    if (p->m_flip) {
        d = MULSHIFT(v->vx, -p->m_n->vx, 26);
        d += MULSHIFT(v->vz, -p->m_n->vz, 26);
    } else {
        d = MULSHIFT(v->vx, p->m_n->vx, 26);
        d += MULSHIFT(v->vz, p->m_n->vz, 26);
    }
    return d + p->m_d;
}

/* A point's distance from a plane. */
int func_8009707C(Plane66 *p, Vector3 *v) {
    int vx = v->vx;
    int vy = v->vy;
    int vz = v->vz;
    int x = p->m_n->vx;
    int y = p->m_n->vy;
    int z = p->m_n->vz;

    if (p->m_flip) {
        x = -x;
        y = -y;
        z = -z;
    }
    return MULSHIFT(vx, x, 26) + MULSHIFT(vy, y, 26) + MULSHIFT(vz, z, 26) + p->m_d;
}
