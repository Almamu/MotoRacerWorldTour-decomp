#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "psyq.h"
#include "langimg/ui.h"
#include "langimg/screen.h"
#include "langimg/display.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/mr3.h"
#include "langimg/dashboard.h"

/* What follows the dashboard's file (chunk_57; docs/source_files.md): the texts' lookup
 * (func_80086A38) and the functions after it, the old chunk_58's tail. Its data: the texts in
 * the language played and the languages' names. (docs/matching/issue-59-langimg-chunk58.md) */

// Four shorts (2-byte aligned: copied with lwl/lwr)

// The game's settings (chunk_23's Config)
struct Cfg58 {
    u8 m_00[0x84];
    int m_84;
    int m_88;
    u8 m_8C[0x1F0];
    int m_27C;
    int m_280;
    int m_284;
};

// A camera's target

// The start's lights (0x34 bytes): their centre, corner and size, the
// lamps' kinds and levels, the step, its progress, start and length
struct Set58 {
    short m_00, m_02;
    short m_04, m_06;
    short m_08;
    short m_0A;
    int m_0C; // the images: off, then the lamps' (indexed by their kinds)
    int m_10;
    int m_14;
    s8 m_18[6]; // the lamps' kinds
    u8 m_1E[6]; // and levels
    short m_24;
    u8 m_26[2];
    int m_28;
    int m_2C;
    int m_30;
};
// An image on the map: its texture page coordinates, its CLUT and page
struct Img58 {
    u8 m_00, m_01;
    u16 m_02; // the CLUT
    u8 m_04[2];
    u16 m_06; // the page
};
// The map: where it's drawn, how the track is turned onto it, its images
struct Map58 {
    short m_00, m_02;
    MATRIX m_04;
    Img58 *m_24; // the bikes' dot
    Img58 *m_28; // the map
};

// A point and two values
struct Pt58 {
    short m_00;
    short m_02;
    u8 m_04[0x20];
    int m_24;
    int m_28;
};

// A buffer: its memory, its size, whether it owns it
struct Buf58 {
    void *m_00;
    int m_04;
    int m_08;
};

struct Ent58 {
    int m_00;
    u8 m_04[0xC];
};

extern Cfg58 D_800CC030;
// The steps' lengths (12), declared with one so they're reached through $gp.
// An array: func_80085888's read may alias its stores into c and stays
// between them, as the original's (a scalar's moves above them).
extern short D_800C8BAC[1];
extern "C" int SfxPlay(int id, int a);
extern int D_800CBD30;
extern int D_800CBD34;
extern int D_800CBD3C;
extern int D_800CBD44;
extern int D_800CBD68; // five Ent58s, declared small: its address is one `la`

extern "C" {
void func_80085258(void);
void func_80085888(Set58 *c, int b);
void func_800869E4(void);
int func_80086A38(Buf58 *b, int i);
void func_80086A50(Pt58 *c, int a, int b);
Buf58 *func_80086E68(Buf58 *b);
void func_80086E7C(Buf58 *b, int f);
void func_80086EC0(Buf58 *b);
void func_80086F14(Buf58 *b, void *p, int n);
void func_80086F20(Buf58 *b, int n);
}

int func_80086A38(Buf58 *b, int i) {
    return ((int *)b->m_08)[i];
}

void func_80086A50(Pt58 *c, int a, int b) {
    c->m_00 = a;
    c->m_02 = b;
    c->m_24 = D_800CC030.m_84;
    c->m_28 = D_800CC030.m_88;
}

extern "C" {
void func_80086A78(Map58 *m);
}

// A draw mode packet: its tag and its one word
struct Dm58 {
    u_long m_tag;
    u_long m_code;
};

/* The draw mode packet and the map's quad are linked with ADD_PRIM_E (a
 * statement expression, not a do { } while (0)), the first followed by
 * gPacketNext += 8: the original keeps a copy of the packet pointer for the
 * link and bumps another. */
void func_80086A78(Map58 *m) {
    Race *r = gRace->m_race;

    if ((u32)(r->m_10->m_state - 5) >= 2) {
        if (m->m_24) {
            int *pl = r->m_placeOf;
            int i = 0;
            RaceEntry *b = r->m_entries;

            for (; i < 5; b++, i++, pl++) {
                if (((u32)b->m_flags >> 6) & 1) {
                    Vector3 w, v;
                    u32 col;
                    u_long *p;

                    VecShrTo(&v, &b->m_bike->m_64, 12);
                    VecRotate(&m->m_04, &v, &w);
                    VecAdd(&w, (Vector3 *)m->m_04.t);
                    col = 0xF04020;
                    if ((int)(b->m_flags << 26) >> 27 == 1) {
                        col = 0xFF40;
                    } else if (!*pl) {
                        col = 0xFF;
                    }
                    p = (u_long *)gPacketNext;
                    p[0] = 0x4000000;
                    p[1] = col | 0x64000000;
                    p[2] = XY(m->m_00 + w.vx - 3, m->m_02 + w.vy - 3);
                    {
                        Img58 *im = m->m_24;
                        int u = im->m_00;
                        int t = im->m_01;
                        int c = im->m_02;

                        p[4] = 0x80008;
                        p[3] = u | (t << 8) | (c << 16);
                    }
                    ADD_PRIM(gOt + 1, gPacketNext);
                    gPacketNext += 0x14;
                }
            }
            {
                Dm58 *p = (Dm58 *)gPacketNext;

                p->m_tag = 0x1000000;
                p->m_code = (m->m_24->m_06 & 0x1FF) | 0xE1000200;
                ADD_PRIM_E(gOt + 1, gPacketNext);
                gPacketNext += 8;
            }
        }
        if (m->m_28) {
            u8 *p = gPacketNext;

            *(u_long *)(p + 0) = 0x9000000;
            *(u_long *)(p + 4) = 0x2EFFFFFF;
            *(short *)(p + 0x08) = m->m_00;
            *(short *)(p + 0x0A) = m->m_02;
            *(short *)(p + 0x10) = m->m_00 + 0x68;
            *(short *)(p + 0x12) = m->m_02;
            *(short *)(p + 0x18) = m->m_00;
            *(short *)(p + 0x1A) = m->m_02 + 0x40;
            *(short *)(p + 0x20) = m->m_00 + 0x68;
            *(short *)(p + 0x22) = m->m_02 + 0x40;
            p[0x0C] = m->m_28->m_00;
            p[0x0D] = m->m_28->m_01;
            p[0x14] = m->m_28->m_00 + 0x68;
            p[0x15] = m->m_28->m_01;
            p[0x1C] = m->m_28->m_00;
            p[0x1D] = m->m_28->m_01 + 0x40;
            p[0x24] = m->m_28->m_00 + 0x68;
            p[0x25] = m->m_28->m_01 + 0x40;
            *(u16 *)(p + 0x16) = m->m_28->m_06;
            *(u16 *)(p + 0x0E) = m->m_28->m_02;
            ADD_PRIM_E(gOt + 1, gPacketNext);
            gPacketNext += 0x28;
        }
    }
}

Buf58 *func_80086E68(Buf58 *b) {
    b->m_00 = 0;
    b->m_04 = 0;
    b->m_08 = 0;
    return b;
}

void func_80086E7C(Buf58 *b, int f) {
    func_80086EC0(b);
    if (f & 1) {
        operator delete(b);
    }
}

/* The memory freed if it's the buffer's own. */
void func_80086EC0(Buf58 *b) {
    if (b->m_08 && b->m_00) {
        free(b->m_00);
        b->m_00 = 0;
    }
    b->m_04 = 0;
    b->m_08 = 0;
}

void func_80086F14(Buf58 *b, void *p, int n) {
    b->m_00 = p;
    b->m_04 = n;
}

void func_80086F20(Buf58 *b, int n) {
    b->m_00 = malloc(n);
    b->m_04 = n;
    b->m_08 = 1;
}

// The GTE's ORGB: the colour of IR1-IR3, 5 bits each
#define ORGB58() \
    ({ \
        int _v; \
        __asm__ volatile("mfc2 %0, $29" : "=r"(_v)); \
        _v; \
    })

// One pixel of a row, its dither added: the bytes of the next one are read
// before the colour is taken (each IR its own mtc2, so r dies first and
// takes the first register)
#define PIX58(o, dd, next) \
    r += dd; \
    g += dd; \
    b += dd; \
    r <<= 4; \
    g <<= 4; \
    b <<= 4; \
    GTE_MTC2(r, 9); \
    GTE_MTC2(g, 10); \
    GTE_MTC2(b, 11); \
    next; \
    q[o] = ORGB58();

#define ROW58(d0, d1, d2, d3) \
    k = n; \
    do { \
        int r, g, b; \
        r = s[0]; \
        g = s[1]; \
        b = s[2]; \
        PIX58(0, d0, (r = s[3], g = s[4], b = s[5])) \
        PIX58(1, d1, (r = s[6], g = s[7], b = s[8])) \
        PIX58(2, d2, (r = s[9], g = s[10], b = s[11])) \
        PIX58(3, d3, (k--, s += 12)) \
        q += 4; \
    } while (k);

/* A decoded movie strip's 24-bit pixels made 15-bit in place, with a 4x4
 * ordered dither, through the GTE's IR and ORGB: each four rows copied to the
 * scratchpad first. */
extern "C" void func_80086F64(Buf58 *bf, u_long *p, int w, int h) {
    u16 *q = (u16 *)p;
    u32 *t = (u32 *)q;
    int n;
    int j;
    int k;

    h = (h + 3) >> 2;
    n = (w + 3) >> 2;
    do {
        u8 *s = (u8 *)0x1F800200;
        u32 *c = (u32 *)0x1F800200;

        j = n * 3;
        do {
            u32 a0 = t[0];
            u32 a1 = t[1];
            u32 a2 = t[2];
            u32 a3 = t[3];

            c[0] = a0;
            c[1] = a1;
            c[2] = a2;
            c[3] = a3;
            t += 4;
            c += 4;
        } while (--j);
        ROW58(-4, 0, -3, 1)
        ROW58(2, -2, 3, -1)
        ROW58(-3, 1, -4, 0)
        ROW58(3, -1, 2, -2)
    } while (--h);
}

/* After the tables (0x800C8C0C): the texts in the language played, which
 * func_80086A38 is given (chunk_03, 22, 27, 37 and 69 read it; chunk_27 and
 * chunk_37 set it), then the languages' names, in Latin-1, and their table,
 * which nothing reads. */
void *D_800C8C0C = 0;
char D_800C8C10[] = "English";
char D_800C8C18[] = "Fran\347ais";
char D_800C8C24[] = "Deutsch";
char D_800C8C2C[] = "Italiano";
char D_800C8C38[] = "Espa\361ol";
char D_800C8C40[] = "Svenska";
char *gLanguageNames[6] = {D_800C8C10, D_800C8C18, D_800C8C24, D_800C8C2C, D_800C8C38, D_800C8C40};
