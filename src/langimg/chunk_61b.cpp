#include "common.h"
#include "match.h"
#include "psyq.h"
#include "langimg/frame.h"
#include "langimg/display.h"
#include "gte.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"

/* chunk_61 from func_8008C500 to func_8008C78C, the static initializer that ends the file of
 * chunk_60b and chunk_61, built without -fno-expensive-optimizations
 * (docs/matching/issue-62-langimg-chunk61.md). */

// A colour, or its word

// A layer: its scroll, and four colours faded from one set to another

struct Plane61 {
    u8 m_00[0xC];
    Vector3 m_0C; // its position
    u8 m_18[0x14];
    Vector3 m_2C;
    int m_38;
    Vector3 m_3C;
    int m_48;
    u8 m_4C[8];
    struct Plane61 *m_54; // the next
    int m_58;             // flags: 1 easing in, 4 the bike's flag
    int m_5C;             // who it doesn't apply to
    short m_60;           // the camera's mode
    short m_62;           // how long it eases in
    short m_64;
    short m_66;
    short m_68; // the angle it got to
    short m_6A, m_6C;
    short m_6E; // the lens's limit
    short m_70;
    short m_72, m_74;
    short m_76; // either plane will do
};

struct List61 {
    u8 m_00[4];
    Plane61 *m_04;
};

// A rectangle and its flags

// A section's point (20 bytes): at 0x10 the ids of its two textures, 7 signed
// bits each, read as shifts: bits 15-21 for even laps, 22-28 for odd ones
// (0x3F: none)
struct Pt61 {
    u8 m_00[0x10];
    u32 m_10;
};
// A track's section (0x68 bytes, race.h's TrackSection): its points
struct Sec61 {
    u8 m_00[0xC];
    Pt61 *m_0C;
    u8 m_10[0x58];
};
struct Track61 {
    Sec61 *m_00;
};
// A bike as func_8008C500 reads it (chunk_29's Bk29)
struct Rider61 {
    u8 m_00[0x20];
    short m_20; // its section, or -1
    short m_22; // its point
    u8 m_24[0x1C];
    u8 m_40; // its lap
};
// The textures loaded: the current one at 8, the table at 0xC
struct Tex61 {
    u8 m_00[8];
    void *m_08;
    void **m_0C;
};

// Six bytes in eight

extern int D_800CBDCC;
extern int D_800CBDD4;
extern int D_800CBDE4;
extern int D_800CBDE8;
extern int D_800CBDEC;
extern int D_800CBDF0;
extern int D_800CBDF4;

extern "C" {
void func_8008BA50(void *tex);
void *func_8008C500(Tex61 *o, int a, int b, Rider61 *r, Track61 *t);
int func_8008B998(Plane61 *o, Vector3 *v);
Plane61 *func_8008C678(List61 *l, int a, Vector3 *v, int b);
void func_8008C78C(void);
}

void *func_8008C500(Tex61 *o, int a, int b, Rider61 *r, Track61 *t) {
    int lap, odd, k;

    if (r->m_20 == -1) {
        goto none;
    }
    lap = (s8)r->m_40;
    odd = lap >= 0 ? lap % 2 : 0;
    if (!odd) {
        u32 w = t->m_00[r->m_20].m_0C[r->m_22].m_10;

        k = (int)(w << 10) >> 25;
    } else {
        u32 w = t->m_00[r->m_20].m_0C[r->m_22].m_10;

        k = (int)(w << 3) >> 25;
        if ((k & 0x3F) != 0x3F) {
            goto found;
        }
        k = (int)(w << 10) >> 25;
    }
    if ((k & 0x3F) == 0x3F) {
        goto none;
    }
found:
    if (o->m_08 != o->m_0C[k]) {
        func_8008BA50(o->m_0C[k]);
    }
    o->m_08 = o->m_0C[k];
    return o->m_0C[k];
none:
    return 0;
}

/* The nearest zone around v that applies to b, else the nearest. */
Plane61 *func_8008C678(List61 *l, int a, Vector3 *v, int b) {
    u32 best = 0x7FFFFFFF;
    u32 any = 0x7FFFFFFF;
    Plane61 *r = 0;
    Plane61 *ra = 0;
    Plane61 *p;
    Vector3 t;
    u32 d;

    for (p = l->m_04; p; p = p->m_54) {
        int m = 1 << b;

        VecSubTo(&t, v, &p->m_0C);
        d = VecLength(&t);
        if (!(p->m_5C & m) && func_8008B998(p, v) == 1 && d < best) {
            best = d;
            r = p;
        }
        if (d < any) {
            any = d;
            ra = p;
        }
    }
    if (!r) {
        r = ra;
    }
    return r;
}

void func_8008C78C(void) {
    D_800CBDD4++;
    D_800CBDF4++;
    D_800CBDCC++;
    D_800CBDE4++;
    D_800CBDE8++;
    D_800CBDEC++;
    D_800CBDF0++;
}

/* chunk_61's and this chunk's .sbss (0x800CBDC8), one file's: their words
 * interleave, defined here, under names of their own so the order is theirs
 * (docs/data_map.md, ".bss"). From 0x800CBDF8, six vectors of four words (x,
 * y, z and a fourth nothing reads), each on 8; chunk_61 reads their x, y and
 * z by names of their own. */
extern "C" {
short D_800CBDC8_def asm("D_800CBDC8");
short D_800CBDCA_def asm("D_800CBDCA");
int D_800CBDCC_def asm("D_800CBDCC");
int D_800CBDD0_def asm("D_800CBDD0");
int D_800CBDD4_def asm("D_800CBDD4");
int D_800CBDD8_def asm("D_800CBDD8");
int D_800CBDDC_def asm("D_800CBDDC");
int D_800CBDE0_def asm("D_800CBDE0");
int D_800CBDE4_def asm("D_800CBDE4");
int D_800CBDE8_def asm("D_800CBDE8");
int D_800CBDEC_def asm("D_800CBDEC");
int D_800CBDF0_def asm("D_800CBDF0");
int D_800CBDF4_def asm("D_800CBDF4");
int D_800CBDF8_def[4] asm("D_800CBDF8");
int D_800CBE08_def[4] asm("D_800CBE08");
int D_800CBE18_def[4] asm("D_800CBE18");
int D_800CBE28_def[4] asm("D_800CBE28");
int D_800CBE38_def[4] asm("D_800CBE38");
int D_800CBE48_def[4] asm("D_800CBE48");
}
__asm__(".globl D_800CBDFC, D_800CBE00, D_800CBE0C, D_800CBE10, D_800CBE1C, D_800CBE20, "
        "D_800CBE2C, D_800CBE30, D_800CBE3C, D_800CBE40, D_800CBE4C, D_800CBE50");
SECOND_NAME("D_800CBDFC", "D_800CBDF8 + 4");
SECOND_NAME("D_800CBE00", "D_800CBDF8 + 8");
SECOND_NAME("D_800CBE0C", "D_800CBE08 + 4");
SECOND_NAME("D_800CBE10", "D_800CBE08 + 8");
SECOND_NAME("D_800CBE1C", "D_800CBE18 + 4");
SECOND_NAME("D_800CBE20", "D_800CBE18 + 8");
SECOND_NAME("D_800CBE2C", "D_800CBE28 + 4");
SECOND_NAME("D_800CBE30", "D_800CBE28 + 8");
SECOND_NAME("D_800CBE3C", "D_800CBE38 + 4");
SECOND_NAME("D_800CBE40", "D_800CBE38 + 8");
SECOND_NAME("D_800CBE4C", "D_800CBE48 + 4");
SECOND_NAME("D_800CBE50", "D_800CBE48 + 8");
