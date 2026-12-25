#include "common.h"
#include "mulshift.h"

// The HUD's two players: their messages, timers and names
struct Hud57 {
    u8 m_00[2];
    s8 m_02[2];
    short m_04[2];
    short m_08[2];
    short m_0C[2];
    short m_10[2];
    short m_14[2];
    short m_18[2];
    short m_1C[2];
    short m_20[2];
    int m_24[2];
    int m_2C[2];        // when it was set
    int m_34[2];        // how long it shows
    char m_3C[2][0x20]; // the names
    int m_7C[2];
    int m_84[2];
};

// Two texts, and a value each slid from one to another
struct Txt57 {
    u8 m_00[2];
    u8 m_02[2];
    short m_04[2]; // from
    short m_08[2]; // to
    short m_0C[2];
    short m_10[2]; // now
    short m_14[2];
    char m_18[2][0x20];
    short m_58[2]; // the countdown
    u8 *m_5C[2];   // the textures
};

// A word stored anywhere
struct UInt57 {
    int v;
} __attribute__((packed));

// A node: its parent, its values, which it has, how many
struct Node57 {
    struct Node57 *m_00;
    int *m_04;
    u8 m_08[4];
    short m_0C;
    short m_0E;
};

struct Lap57 {
    u8 m_00[4];
    u32 m_04; // when it started
    struct {
        u8 m_00[8];
        u32 m_08; // how long
    } *m_08;
};

struct Bike57 {
    u8 m_00[0x326];
    s8 m_326;
    u8 m_327[0x39];
    Lap57 m_360;
};

// A message: its text and a value
struct Msg57 {
    char *m_00;
    short m_04;
    u8 m_06[6];
};

struct Time57 {
    int m_t : 30;
    u32 m_f : 2;
};

struct Win57 {
    u8 m_00[0x18];
    int m_18; // the origin
    u8 m_1C[4];
    int m_20;
    int m_24; // its height
    int m_28;
    u8 m_2C[8];
    int m_34;
};

struct Disp57 {
    u8 m_00[0xC];
    int m_0C; // its width
    u8 m_10[0x20];
    u8 m_30[4];
};
// The bike the dashboard shows (chunk_09's Bike)
struct Phys57 {
    u8 m_00[0x12C];
    s8 m_12C; // its gear
    u8 m_12D[3];
    short m_130; // its engine speed
    u8 m_132[0x1B2];
    int m_2E4;
    int m_2E8;
};
// A racer (chunk_36's Bike36): its kind in bits 1-5
struct Racer57 {
    u32 m_00;
    u8 m_04[0x2C];
    Phys57 *m_30;
    u8 m_34[0x2EC];
    s8 m_320;
};
struct Gauge57 {
    u8 m_00[0xE0];
    int m_E0;
};
struct Hold57 {
    u8 m_00[0x52C];
    int m_52C;
};
struct Run57 {
    u32 m_00;
    u8 m_04[0xC];
    Hold57 *m_10;
};
struct Game57 {
    u32 m_00;
    u32 m_04; // 2: the race's times shown
    u8 m_08[0x370];
    Run57 *m_378;
};

extern Time57 D_800D6124; // the clock
extern u32 D_800D60FC;
extern int D_800D6100;    // the frame's length
extern int D_800CBD30[1]; // six settings words (declared with one, so reached through $gp)
extern Game57 *D_800C5E14;
extern int D_800D49A4;
extern int
    D_800CBCE0; // the dashboard (0x50 bytes), declared small: its address is one `la` at each use
extern short D_800CBD24, D_800CBD26;
extern s8 D_800CBD28, D_800CBD29;
extern Msg57 D_800C73F8[];
extern int D_800C89D0;
extern int D_800C89D8;
extern int D_800CC078[];
extern char D_800D4798;
extern char D_800C8B50[];
extern Disp57 *D_800C886C;
extern Win57 *D_800C8D90;
extern u8 *D_800CC030[]; // the textures, by id
extern u8 *D_800CBD5C;
// As an array element (func_8008388C): its load then stays before the
// stores into the HUD, as the original's (a scalar's moves past them).
extern u8 *D_800CBD5Ca[1] asm("D_800CBD5C");
extern int D_800CBD58; // the font
extern char D_800C8B44[];

// A box on screen
struct Box57 {
    int m_00;
    int m_04;
    int m_08;
    int m_0C;
    u8 m_10[8];
    int m_18, m_1C, m_20, m_24, m_28, m_2C;
    u8 m_30[0x14];
    int m_44, m_48;
    int m_4C; // flags
};

extern "C" {
int sprintf(char *buf, const char *fmt, ...);
void func_80080F8C(void);
int func_80089354(void *m, int *a);
void func_80080040(int font, char *s, int x, int y, int *h);
void func_8008386C(Txt57 *t, int i);
void func_80083A44(Hud57 *h, int i);
void func_80083AB8(Hud57 *h, int i, Bike57 *b);
void func_80083D18(Hud57 *h, int i, int t);
void func_80083B08(Hud57 *h, int i, Bike57 *b);
void func_80083D40(Hud57 *h, int i, int k);
void func_80083E14(Hud57 *h, int i, int a, int t, int v);
int func_800841BC(Node57 *n, int i, int force);
void func_8008422C(Node57 *n);
int func_800846AC(int a, int b, int c, int d, int e, int f);
void func_800846FC(void);
void func_80084D58(void);
void func_80084B1C(int x, int y);
void func_80019FA4(int *d, int a, int b);
void func_80019FB0(int *d, int x, int y);
void func_80019FBC(int *d, int v);
void func_80019FF8(int *d, int on);
int func_800334B0(Phys57 *b);
int func_800A5CD0(u32 ms, int *m, int *sec, int *cs);
char *func_800A6000(char *p, int v, int n, int pad);
void func_80083380(Txt57 *t, int i, int v, int c);
void func_8008350C(Txt57 *t, int i);
void func_8008388C(Hud57 *h, int i, int k, Box57 *w, int flags, int c);
void func_800831BC(Txt57 *t, int i, int k, Box57 *w, int flags);
short func_800803C4(int a, char *b);
int func_80083E78(Hud57 *h, int i);
char *func_800A5F90(char *d, int v);
char *func_8005C424(Game57 *g, int i);
char *strcpy(char *d, const char *s);
}
extern u8 *D_800CC0A4[]; // the stars' image (an array: its address loaded split)

// A name shown on its own line: its font, place, width and image
struct Label57 {
    s8 m_00[2]; // the font's index
    u8 m_02[0xA];
    short m_0C[2]; // y
    short m_10[2]; // x
    short m_14[2]; // the margin
    char m_18[2][0x20];
    short m_58[2]; // < 0: hidden
    int m_5C[2];   // the image, or 0
};

extern u8 D_800C885C;  // the image's mode
extern u8 D_800C885D;  // its alpha
extern int D_800C8860; // its colour
extern u8 D_800C89D4, D_800C89D5;
extern u8 *D_800C8C70;  // the next free GPU packet
extern u32 *D_800CBDC0; // the ordering table
extern "C" void func_80077BE4(int img, int a, int x, int y);
extern "C" void func_80083618(Label57 *l, int i);

// ui.h's ADD_PRIM: links packet p in at ordering table entry ot (lwl/swl on the links' 3 bytes)
#define ADD_PRIM57(ot, p) \
    do { \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    } while (0)
#define XY57(x, y) (((x) & 0xFFFF) | ((y) << 16))

// A draw mode packet: its tag and the mode word
static inline void SetDM57(u32 *p, u32 mode) {
    p[0] = 0x01000000;
    p[1] = mode;
}

// A short set from an int (its loads stay words)
static inline void Put57(short *d, int v) {
    *d = v;
}

// A row's second position (0x18 and 0x1C) set through its own pointer
static inline void Set57(short *p, int a, int b) {
    Put57(p + 12, a);
    Put57(p + 14, b);
}

/* Text i placed in box w: after texture k (or none, -1), by the flags'
 * alignment. */
void func_800831BC(Txt57 *t, int i, int k, Box57 *w, int flags) {
    if (w->m_44 && w->m_48) {
        u8 *tex = 0;
        int width, tw, th, fh, a;
        int m;
        int sw; // the text's width, the call's result in its own variable

        if (k != -1) {
            tex = D_800CC030[k];
        }
        sw = func_800803C4(D_800CBD58, D_800C8B44);
        tw = 0;
        th = 0;
        fh = *D_800CBD5C;
        if (tex) {
            tw = tex[4] - tex[0] + 1;
            th = tex[5] - tex[1] + 1;
            t->m_14[i] = (tw - sw) >> 1;
        } else {
            t->m_14[i] = 0;
        }
        m = w->m_4C;
        width = sw;
        if (width < tw) {
            width = tw;
        }
        if ((m & 0x30) != 0x20) {
            Put57((short *)((u8 *)t + (i << 1) + 0x04), w->m_00 - width - 1);
            Put57((short *)((u8 *)t + (i << 1) + 0x08), w->m_18);
        } else {
            Put57((short *)((u8 *)t + (i << 1) + 0x04), w->m_00 + w->m_08 + 1);
            Put57((short *)((u8 *)t + (i << 1) + 0x08), w->m_1C - width);
        }
        t->m_02[i] = 1;
        a = flags & 0x300;
        if (!a) {
            Put57((short *)((u8 *)t + (i << 1) + 0x0C), w->m_20);
        } else if (a == 0x200) {
            Put57((short *)((u8 *)t + (i << 1) + 0x0C), w->m_24 - fh - th);
        } else if (a == 0x100) {
            Put57((short *)((u8 *)t + (i << 1) + 0x0C), w->m_2C);
        }
        t->m_5C[i] = tex;
    }
}

/* A time written into text i: a colour code, minutes, seconds and
 * hundredths (and a symbol when under a minute). */
#ifdef NON_MATCHING
// Registers only (3 off, from 72): the original stores the colour code -0xFF
// through $t0, where GCC takes $v0.
void func_80083380(Txt57 *t, int i, int v, int c) {
    char *p = t->m_18[i];
    int col;
    int m;
    int sec;
    int cs;
    int a;

    t->m_00[i] = 0;
    // A copy of the time: it takes $a0 (the call's argument) before the test.
    a = v;
    if (a < 0) {
        a = -a;
        col = 0xFF;
    } else {
        col = 0xFF00;
    }
    if (func_800A5CD0(a, &m, &sec, &cs)) {
        int mins;

        if (m >= 60) {
            m = 59;
        }
        if (m == 0) {
            ((UInt57 *)p)->v = -0xFF;
            p += 4;
            *p++ = c;
            *p++ = ' ';
            *p++ = ' ';
        }
        // The minutes read before the colour's store (the original's lw
        // ahead of the swl), into $a1 for the call.
        mins = m;
        ((UInt57 *)p)->v = (col << 8) | 1;
        p += 4;
        if (mins > 0) {
            p = func_800A6000(p, mins, 1, '0');
            *p++ = ' ';
            *p++ = ':';
            *p++ = ' ';
        }
        p = func_800A6000(p, sec, 2, '0');
        *p++ = ' ';
        *p++ = ':';
        *p++ = ' ';
        p = func_800A6000(p, cs, 2, '0');
        t->m_58[i] = 0xC1C;
    }
    *p = 0;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_57", func_80083380);
#endif

/* Value i slid back, then forward, as its countdown runs. */
void func_8008350C(Txt57 *t, int i) {
    int n = t->m_58[i];
    int pad[4]; /* the original's frame: 16 bytes it doesn't use */

    if (n < 0) {
        return;
    }
    /* the frame's time read whole: subtracted straight from the short,
     * GCC narrows its load to an lhu */
    {
        int d = D_800D6100;
        t->m_58[i] -= d;
    }
    if (n >= 2800) {
        n -= 2800;
        n = (n << 12) / 300;
        t->m_10[i] = t->m_08[i] + ((t->m_04[i] - t->m_08[i]) * n >> 12);
    } else if (t->m_58[i] < 301) {
        int q = (n << 12) / 300;
        t->m_10[i] = t->m_04[i] + ((t->m_08[i] - t->m_04[i]) * q >> 12);
    } else {
        t->m_10[i] = t->m_08[i];
    }
}

#ifdef NON_MATCHING
// The packets match the original's shape (a POLY_F4, then a draw mode set
// just past it with the pointer stepped in place: see "GPU packets" in the
// techniques); the box's top and bottom computed once gives x and y the
// original's saved registers ("Saved register order"); the width an int
// read and copied, sign-extended where it's packed; the bottom computed
// before the packet's pointer is read (r[3]'s load before the stores); the
// font's slot taken by address first (the text call's arguments in the
// original's order; a permuter find, Group 5ad).
// Left: the width's sum from its copy, r[3]'s load one slot late, and the
// draw mode's pointer computed apart: 16 off aligned.
void func_80083618(Label57 *l, int i) {
    if (l->m_58[i] >= 0) {
        int x = l->m_10[i];
        int y = l->m_0C[i];
        int m = l->m_14[i];
        short r[4];
        int w;
        int left;
        int v;
        u32 *p;
        u32 *ot;

        if (l->m_5C[i]) {
            D_800C885C = 4;
            D_800C885D = 0x80;
            D_800C8860 = 0xFFFFFF;
            func_80077BE4(l->m_5C[i], 0x200, x, y);
        }
        D_800C89D0 = 0;
        if (D_800C89D4 != 8 || D_800C89D5) {
            D_800C89D4 = 8;
            D_800C89D5 = 0;
            func_80080F8C();
        }
        {
            int *f = &(&D_800CBD58)[l->m_00[i]];

            func_80080040(*f, l->m_18[i], x + m, y + 3, (int *)r);
        }
        /* the width read, then copied (the original's lh $v0, addu $t1,
         * $v0); v kept to the end by its dead store below */
        v = r[2];
        w = v;
        if (v < v + m * 2) {
            r[2] = v + m * 2;
            w = v + m * 2;
        }
        left = x;
        if (r[0] < left) {
            left = r[0];
        }
        {
            int top = y;
            int bot = y + r[3] + 6;

            p = (u32 *)D_800C8C70;
            p[0] = 0x05000000;
            p[1] = 0x2A808080;

            p[2] = XY57(left, top);
            p[3] = XY57(left + (short)w, top);
            p[4] = XY57(left, bot);
            p[5] = XY57(left + (short)w, bot);
        }
        /* p not read again from D_800C8C70: the asm doesn't change it */
        ADD_PRIM57(D_800CBDC0 + 1, D_800C8C70);
        do {
            SetDM57(p + 6, 0xE1000240);
        } while (0);
        p += 6;
        do {
            ot = D_800CBDC0 + 1;
        } while (0);
        D_800C8C70 = (u8 *)p;
        p += 2;
        ADD_PRIM57(ot, D_800C8C70);
        D_800C8C70 = (u8 *)p;
        v = 0; /* dead: keeps the width's read apart from its copy */
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_57", func_80083618);
#endif

void func_8008386C(Txt57 *t, int i) {
    t->m_18[i][0] = 0;
    t->m_58[i] = -1;
}

/* Message i set to texture k and placed in box w by the flags' alignment,
 * or under it for the second kind. */
#ifdef NON_MATCHING
// The stores go through an inline taking an int (so the box's words load with lw, not a narrowed lhu); left: the row's address (h + 2i) copied into more registers in the original and the loads' order, 61 off (73 before a greedy swap sweep: tw cleared after th, three stores in another order).
// The rows as byte offsets ((u8 *)h + (i << 1) + field, as in func_800831BC) give the original's h + 2i operand order (37 to 32 aligned). The original stores in field order m_08, m_04, m_10, m_18, m_1C (c) and m_08, m_04, m_18, m_1C (not c), but written so the registers move: the original copies w to $t0 after i * 4 dies, ours keeps w out of $t0/$t1 (61 aligned).
// D_800CBD5C read as an array element and *d + 3 in a local of its own: the top matches (32 to 23 aligned); left, the stores' order and the row pointer's copies in the two arms.
// The c arm's 0x18 and 0x1C stores through Set57 (the row passed in, one
// pointer for both) and 0x04 before it: the c arm is the original's
// length with no do-block (64 to 33 off, still 23 aligned). Left: the
// original stores 0x04 and 0x18 through one copy of the row and 0x1C
// through a copy of that; ours 0x04 through a copy of the 0x10 store's.
// The else arm: Set57 there is one instruction short, a Pair57 (0x04 and
// 0x1C) or the plain stores in any order no better.
void func_8008388C(Hud57 *h, int i, int k, Box57 *w, int flags, int c) {
    u8 *f = D_800CC030[29];
    u8 *d = D_800CBD5Ca[0];
    u8 *t;
    int fh, tw, th, y;

    tw = 0;
    th = 0;
    h->m_84[i] = (int)D_800CC030[k];
    h->m_00[i] = 1;
    h->m_02[i] = c;
    fh = f[4] - f[0] + 2;
    t = (u8 *)h->m_84[i];
    if (t) {
        tw = t[4] - t[0] + 1;
        th = t[9] - t[1] + 1;
    }
    {
        int e = *d + 3;
        y = th + e;
    }
    if (c) {
        Put57((short *)((u8 *)h + (i << 1) + 0x08), w->m_24 - y - 10);
        Put57((short *)((u8 *)h + (i << 1) + 0x10), w->m_28 - (tw >> 1));
        Put57((short *)((u8 *)h + (i << 1) + 0x04), w->m_0C + 1);
        Set57((short *)((u8 *)h + (i << 1) + 0x00), w->m_28 - (fh * 5 >> 1), w->m_20 + 32);
    } else {
        int a = flags & 0x300;

        if (!a) {
            Put57((short *)((u8 *)h + (i << 1) + 0x0C), w->m_20);
        } else if (a == 0x200) {
            Put57((short *)((u8 *)h + (i << 1) + 0x0C), w->m_24 - y);
        } else if (a == 0x100) {
            Put57((short *)((u8 *)h + (i << 1) + 0x0C), w->m_2C - (y >> 1));
        }
        Put57((short *)((u8 *)h + (i << 1) + 0x04), w->m_00 - tw);
        Put57((short *)((u8 *)h + (i << 1) + 0x18), w->m_1C - fh * 5);
        do {
            Put57((short *)((u8 *)h + (i << 1) + 0x08), w->m_18);
        } while (0);
        Put57((short *)((u8 *)h + (i << 1) + 0x1C), w->m_20);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_57", func_8008388C);
#endif

/* Player i's HUD cleared. */
void func_80083A44(Hud57 *h, int i) {
    h->m_00[i] = 0;
    h->m_02[i] = 0;
    h->m_04[i] = 0;
    h->m_08[i] = 0;
    h->m_0C[i] = 0;
    h->m_10[i] = 0;
    h->m_18[i] = 0;
    h->m_1C[i] = 0;
    h->m_14[i] = 0;
    h->m_20[i] = 0;
    h->m_2C[i] = 0;
    h->m_34[i] = 0;
    h->m_3C[i][0] = 0;
    h->m_7C[i] = 0;
    h->m_84[i] = 0;
    h->m_24[i] = 0;
}

/* How far through the lap, in 4096ths. */
void func_80083AB8(Hud57 *h, int i, Bike57 *b) {
    if (b->m_326) {
        Lap57 *l = &b->m_360;

        h->m_24[i] = ((D_800D60FC - l->m_04) << 12) / l->m_08->m_08;
    }
}

/* Message i's slide stepped by its state at 0x7C: in from 0x04 to 0x08,
 * held, out again; its position written to 0x0C or 0x10. */
void func_80083B08(Hud57 *h, int i, Bike57 *b) {
    int on = 1;
    int to = h->m_08[i];
    int from = h->m_04[i];
    int f = 0;
    int v;

    if (h->m_34[i] > 0) {
        f = ((D_800D6124.m_t - h->m_2C[i]) << 12) / h->m_34[i];
    }
    switch (h->m_7C[i]) {
    case 1:
        func_80083AB8(h, i, b);
        if (f <= 0x1000) {
            v = from + ((to - from) * f >> 12);
        } else {
            v = to;
            h->m_7C[i] = 2;
        }
        break;
    case 2:
        on = 0;
        if (!b->m_326) {
            func_80083E14(h, i, 5, 2000, 0);
        } else {
            func_80083AB8(h, i, b);
        }
        break;
    case 3:
    case 4:
    case 5:
        on = 0;
        if (f > 0x1000) {
            func_80083D18(h, i, 300);
            h->m_7C[i] = 6;
        }
        break;
    case 6:
        if (f <= 0x1000) {
            v = to + ((from - to) * f >> 12);
        } else {
            v = from;
            h->m_7C[i] = 0;
        }
        break;
    case 0:
    default:
        on = 0;
        break;
    }
    if (on) {
        if (h->m_02[i]) {
            h->m_0C[i] = v;
        } else {
            h->m_10[i] = v;
        }
    }
}

// The word after its jump table, the end of this file's .rodata
extern "C" const int D_800B78B8 __attribute__((section(".rodata"))) = 0;

void func_80083D18(Hud57 *h, int i, int t) {
    h->m_34[i] = t;
    h->m_2C[i] = D_800D6124.m_t;
}

/* Message k shown to player i for 300 frames. */
void func_80083D40(Hud57 *h, int i, int k) {
    Msg57 *m;

    func_80083D18(h, i, 300);
    h->m_7C[i] = 1;
    m = &D_800C73F8[k];
    strncpy(h->m_3C[i], m->m_00, 0x20);
    h->m_3C[i][0x1F] = 0;
    h->m_14[i] = m->m_04;
    if (h->m_02[i]) {
        h->m_0C[i] = h->m_04[i];
    } else {
        h->m_10[i] = h->m_04[i];
    }
}

void func_80083E14(Hud57 *h, int i, int a, int t, int v) {
    func_80083D18(h, i, t);
    h->m_14[i] = v;
    h->m_7C[i] = a;
}

/* Player i's message drawn: its text, its image with the value beside it,
 * and five stars, those past the score dimmed; whether there was one. */
int func_80083E78(Hud57 *h, int i) {
    int r = 0;

    if (h->m_7C[i]) {
        int x = h->m_10[i];
        int y = h->m_0C[i];
        int k, n, step;
        u8 *img;

        r = 1;
        D_800C89D0 = 0;
        if (D_800C89D4 != 8 || D_800C89D5) {
            D_800C89D4 = 8;
            D_800C89D5 = 0;
            func_80080F8C();
        }
        if (D_800C89D8 != 0xFFFFFF) {
            D_800C89D8 = 0xFFFFFF;
            func_80080F8C();
        }
        func_80080040((int)D_800CBD5C, h->m_3C[i], x, y, 0);
        if (h->m_84[i]) {
            u8 *m = (u8 *)h->m_84[i];
            int w = (m[4] - m[0] + 1) >> 1;
            int hh = (m[9] - m[1] + 1) >> 1;
            int f;
            int v;

            y += 3 + *D_800CBD5C;
            v = h->m_14[i];
            if ((u32)(h->m_7C[i] - 3) >= 2 || (D_800C5E14->m_04 & 2)) {
                char buf[16];
                char *t;

                f = 1; // here, not before the test: f then shares the copy of i * 4's register
                t = func_800A5F90(buf, v);

                if (!v) {
                    f = 3;
                } else if (v < 1000) {
                    char *u;

                    if (v >= 100) {
                        f = 0;
                    }
                    *t++ = ' ';
                    u = func_8005C424(D_800C5E14, 0x31);
                    if (u) {
                        strcpy(t, u);
                    }
                }
                D_800C89D0 = 0x110;
                if (D_800C89D8 != 0xFF) {
                    D_800C89D8 = 0xFF;
                    func_80080F8C();
                }
                // The font by its byte offset: as (&D_800CBD58)[f] the table's
                // address is set up before f * 4 (3 off)
                func_80080040(*(int *)((char *)&D_800CBD58 + (f << 2)), buf, x + w, y + hh, 0);
            }
            D_800C885C = 0;
            D_800C885D = 0x80;
            func_80077BE4(h->m_84[i], 0, x, y);
        }
        x = h->m_18[i];
        y = h->m_1C[i];
        img = D_800CC0A4[0];
        n = h->m_24[i] * 5 >> 12;
        step = img[4] - img[0] + 3;
        for (k = 0; k < 5; k++) {
            if (n >= k) {
                D_800C885C = 0;
                D_800C885D = 0x80;
            } else {
                D_800C885C = 4;
                D_800C885D = 0x80;
            }
            func_80077BE4((int)img, 0, x, y);
            x += step;
        }
    }
    return r;
}

/* Value i, from the node or its parents. */
int func_800841BC(Node57 *n, int i, int force) {
    int r = 0;

    if (force || (n->m_0C >> i) & 1) {
        r = n->m_04[i];
        if (!r && n->m_00) {
            r = func_800841BC(n->m_00, i, 0);
        }
    }
    return r;
}

/* The node's missing values taken from its parents. */
void func_8008422C(Node57 *n) {
    int i;

    for (i = 0; i < n->m_0E; i++) {
        if ((n->m_0C >> i) & 1 && !n->m_04[i] && n->m_00) {
            n->m_04[i] = func_800841BC(n->m_00, i, 0);
        }
    }
}

// A label of a screen: its position, parents, alignment, frame, timer and colours
struct Lbl57 {
    short m_00, m_02;
    short m_04, m_06; // its size
    void *m_08;       // its frames
    struct {
        int x : 10;
        int y : 10;
        int bx : 10; // its x before alignment
        int fl : 2;
    } m_0C;
    int m_10; // its y before alignment
    struct {
        int px : 6; // the parents by index, or -1
        int py : 6;
        int z1 : 10;
        int z2 : 10;
    } m_14;
    struct {
        int ax : 10; // its alignment flags
        int ay : 10;
        int font : 4;
        int frame : 6;
        int ind : 2; // the frames through pointers
    } m_18;
    struct {
        int mask : 6;
        int timer : 16;
        int c1 : 5; // its colours, timed and not
        int c2 : 5;
    } m_1C;
};
struct LblList57 {
    u8 m_00[4];
    Lbl57 **m_04;
    u8 m_08[4];
    short m_0C; // the labels shown, a bit each
};
struct Scr57 {
    u8 m_00[0x30];
    int m_30, m_34; // its size
};
struct Add57 {
    u8 m_00[4];
    int m_04;
};
extern Scr57 *D_800CBD3C;
extern int D_800CBD40;
extern Add57 *D_800CAE80;
extern int D_800C8A04;
extern int D_800D6128;
extern int D_800CBD58_far[] __asm__("D_800CBD58_far");
extern "C" void func_800842E8(LblList57 *l, int first, int last, int stored);

/* Labels first to last of the list drawn: placed by their parents and
 * alignment (unless stored), their frame and colour (timed, then not) set.
 * The colour table is declared small (one la), both parents' indices are
 * one variable, and the colour indices are masked int fields. */
void func_800842E8(LblList57 *l, int first, int last, int stored) {
    Scr57 *sc = D_800CBD3C;
    int mask = D_800CAE80->m_04;
    int i;

    for (i = first; i <= last; i++) {
        Lbl57 *o;
        int x, y;
        char *f;
        void *fr;

        if ((l->m_0C >> i) & 1) {
        } else {
            continue;
        }
        o = l->m_04[i];
        if (!o || !(fr = o->m_08)) {
            continue;
        }
        if (o->m_0C.fl || !stored) {
            Lbl57 *q;
            int a, w, p, ax, ay;

            x = o->m_0C.bx;
            y = o->m_10;
            p = o->m_14.px;
            ax = o->m_18.ax;
            if (p != -1 && (q = l->m_04[p]) != 0) {
                a = q->m_00;
                w = q->m_04;
            } else {
                a = 0;
                w = sc->m_30;
            }
            if (ax & 0x30) {
                if (ax & 0x10) {
                    w >>= 1;
                }
                x += w;
            }
            x += a;
            p = o->m_14.py;
            ay = o->m_18.ay;
            if (p != -1 && (q = l->m_04[p]) != 0) {
                a = q->m_02;
                w = q->m_06;
            } else {
                a = 0;
                w = sc->m_34;
            }
            if (ay & 0x300) {
                if (ay & 0x100) {
                    w >>= 1;
                }
                y += w;
            }
            y += a;
            o->m_0C.x = x;
            o->m_0C.y = y;
        } else {
            x = o->m_0C.x;
            y = o->m_0C.y;
        }
        {
            int k = o->m_18.frame * D_800CBD40;

            if (o->m_18.ind) {
                f = *(char **)((char *)fr + (k << 2));
            } else {
                f = (char *)fr + k;
            }
        }
        if (!f) {
            continue;
        }
        {
            int *tab = &D_800C8A04;
            u32 c, rgb;

            if (o->m_1C.timer > 0) {
                o->m_1C.timer -= D_800D6128;
                if (o->m_1C.timer > 0) {
                    goto c1;
                }
            }
            c = o->m_1C.c2 & 0x1F;
            goto have;
        c1:
            c = o->m_1C.c1 & 0x1F;
        have:
            rgb = tab[c] & 0xFFFFFF;
            if (rgb != D_800C89D8) {
                D_800C89D8 = rgb;
                func_80080F8C();
            }
        }
        D_800C89D0 = o->m_14.z2 | o->m_14.z1;
        if (o->m_1C.timer > 0 && !(o->m_1C.mask & mask)) {
            continue;
        }
        {
            int ox = D_800C8D90->m_18;
            int oy = D_800C8D90->m_20;

            func_80080040(D_800CBD58_far[o->m_18.font], f, x + ox, y + oy, (int *)o);
            o->m_00 -= ox;
            o->m_02 -= oy;
        }
    }
}

/* The six settings stored; whether the first four are all set. The first
 * store is to an array element: as a scalar's, the scheduler (it runs
 * backwards) took it for one no store through w can reach and moved it
 * after the others, where the original stores it first. */
int func_800846AC(int a, int b, int c, int d, int e, int f) {
    int r;
    int *w = D_800CBD30;

    D_800CBD30[0] = a;
    w[1] = b;
    w[2] = c;
    w[3] = d;
    w[4] = e;
    w[5] = f;
    r = 0;
    if (a && b && c != -1) {
        r = d != 0;
    }
    return r;
}

void func_800846FC(void) {
    int *w = D_800CBD30;

    D_800CBD30[0] = 0;
    w[1] = 0;
    w[2] = -1;
    w[3] = 0;
    w[4] = -1;
}

// A racer in full (0x568 bytes) and the race's five
struct Rider57 {
    u32 m_00; // bit 6: in the race; bits 1-5: its kind
    u8 m_04[0xC];
    int m_10; // where it is along the track; < 0: -(the lap's bit)
    int m_14; // then this
    u8 m_18[0x18];
    Phys57 *m_30;
    u8 m_34[4];
    int m_38; // which side of the gauge its mark points to
    u8 m_3C[7];
    s8 m_43; // < 0: the player's
    u8 m_44[0x524];
};
struct Field57 {
    u8 m_00[0x40];
    int m_40[5]; // the places
    u8 m_54[0x294];
    Rider57 m_2E8[5];
};
// A vtable's entry, and what has the progress gauge's vtable at 0x68
struct VtEntry57 {
    short m_delta;
    short m_index;
    void (*m_func)(void *o, int k);
};
struct View57 {
    u8 m_00[0x68];
    VtEntry57 *m_68;
};

extern short D_800CBD48; // the gauge's ends: x
extern short D_800CBD4A;
extern short D_800CBD4C; // and y
extern short D_800CBD4E;
extern u32 D_800C8A60[]; // the racers' colours
extern "C" void func_800826BC(View57 *v, Game57 *g);
#define ADD_PRIM57_E(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

#ifdef NON_MATCHING
// Written in full; 202 off (94 aligned, from 156). The lap's two positions read
// into locals before the test (the original loads both there), the second
// through f->m_2E8[i] (an index giv of its own; through r it's 146 aligned).
// The original keeps the racers' fields through three
// pointers (+0, +0x10 with +0x38 and +0x43 off it, +0x14), keeps the 1 of the lap's bit
// in a saved register and loads the colour table's address and -1 in the loop (all
// saved registers taken: x1 - x0 too, and x0's low half spilled to the stack); GCC
// strength-reduces five pointers and hoists the table's address instead.
/* The progress gauge: a line between its ends (along x or y, whichever
 * differ) and a mark for each racer in the race where it is along it, in
 * its colour (red for the others), shown while the clock has its lap's bit;
 * with both ends the same, func_800826BC instead. */
extern "C" void func_80084720(Game57 *g, View57 *v) {
    int x0 = D_800CBD48;
    int x1 = D_800CBD4A;
    int y0 = D_800CBD4C;
    int y1 = D_800CBD4E;

    if (x0 != x1 || y0 != y1) {
        VtEntry57 *e = &v->m_68[14];
        Field57 *f;
        u32 *p;
        int i;

        e->m_func((u8 *)v + e->m_delta, 12);
        if (x0 != x1) {
            p = (u32 *)D_800C8C70;
            p[1] = 0x4000FFFF;
            p[0] = 0x3000000;
            p[2] = XY57(x0, y0);
            p[3] = XY57(x1, y0);
            ADD_PRIM57_E(D_800CBDC0 + 1, D_800C8C70);
            D_800C8C70 += 0x10;
        } else {
            p = (u32 *)D_800C8C70;
            p[1] = 0x4000FFFF;
            p[0] = 0x3000000;
            p[2] = XY57(x0, y0);
            p[3] = XY57(x0, y1);
            ADD_PRIM57_E(D_800CBDC0 + 1, D_800C8C70);
            D_800C8C70 += 0x10;
        }
        f = (Field57 *)g->m_378;
        for (i = 4; i >= 0; i--) {
            Rider57 *r = &f->m_2E8[i];

            if ((r->m_00 >> 6) & 1) {
                u32 col = D_800C8A60[(int)(r->m_00 << 26) >> 27];
                int side = r->m_38;
                int bit = 0x7FFFFFFF;
                int at;

                if (r->m_43 != -1) {
                    col = 0xFF0000;
                }
                at = r->m_10;
                int at2 = f->m_2E8[i].m_14;
                if (at < 0) {
                    bit = 1 << -at;
                    at = at2;
                    if (at < 0) {
                        continue;
                    }
                }
                if (!(D_800D6124.m_t & bit)) {
                    continue;
                }
                if (x0 != x1) {
                    int a = x0 + MULSHIFT(at, x1 - x0, 24);
                    int b = a + 20;
                    int w = b - a;
                    int y;

                    if (side & 0x100) {
                        y = y0 - (w >> 2);
                    } else if (side & 0x200) {
                        y = y0 + (w >> 1);
                    } else {
                        y = y0 - (w >> 1);
                    }
                    p = (u32 *)D_800C8C70;
                    p[0] = 0x6000000;
                    p[1] = col | 0x30000000;
                    p[3] = col;
                    p[5] = col;
                    p[4] = XY57(a, y);
                    p[2] = XY57(a, y0);
                    p[6] = XY57(b, y0);
                    ADD_PRIM57_E(D_800CBDC0 + 1, D_800C8C70);
                    D_800C8C70 += 0x1C;
                } else if (y0 != y1) {
                    int a = y1 - MULSHIFT(at, y1 - y0, 24);
                    int b = a - 20;
                    int w = a - b;
                    int x;

                    if (side & 0x10) {
                        x = x0 + (w >> 2);
                    } else if (side & 0x20) {
                        x = x0 + (w >> 1);
                    } else {
                        x = x0 - (w >> 1);
                    }
                    p = (u32 *)D_800C8C70;
                    do {
                        p[1] = col | 0x30000000;
                    } while (0);
                    p[0] = 0x6000000;
                    p[3] = col;
                    p[5] = col;
                    p[4] = XY57(x, a);
                    p[2] = XY57(x0, a);
                    p[6] = XY57(x0, b);
                    ADD_PRIM57_E(D_800CBDC0 + 1, D_800C8C70);
                    D_800C8C70 += 0x1C;
                }
            }
        }
    } else {
        func_800826BC(v, g);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_57", func_80084720);
#endif

/* The dashboard at x, y for the racer shown (w[1]): its scale, the engine
 * speed, the gear and its warnings, then whether it's lit. */
void func_80084B1C(int x, int y) {
    int *w = D_800CBD30;
    Racer57 *s = (Racer57 *)w[1];

    if (s && (int)(s->m_00 << 26) >> 27 == 1 &&
        (!s->m_320 || D_800C5E14->m_378->m_10->m_52C == 1 || D_800C5E14->m_378->m_10->m_52C == 2)) {
        int k, a, f, on;
        Racer57 *r;
        Phys57 *b;
        int g;

        k = (D_800C886C->m_0C << 12) / 320;
        func_80019FA4((int *)&D_800CBCE0, k, k * ((Gauge57 *)w[3])->m_E0 >> 12);
        r = (Racer57 *)w[1];
        a = (int)(r->m_00 << 26) >> 27 == 1;
        b = r->m_30;
        func_80019FB0((int *)&D_800CBCE0, x - 0x56, y - 0x2C);
        func_80019FBC((int *)&D_800CBCE0, b->m_130);
        if (a) {
            int t = w[5];
            int warn = 0;
            int up;

            if (b->m_2E8) {
                warn = 1;
                if ((t & 7) < 3) {
                    warn = 0;
                }
            }
            f = 0;
            if (b->m_2E8) {
                f = !(t & 7);
            }
            if (f) {
                func_8006CA84(0x44, 0x7F);
            }
            g = b->m_12C;
            up = 0;
            if (!(((t + 4) & 7) < 3)) {
                up = func_800334B0(b) != 0;
            }
            D_800CBD26 = g;
            D_800CBD29 = up;
            Put57(&D_800CBD24, b->m_2E4);
            D_800CBD28 = warn;
        } else {
            /* read into an int first: stored straight to the short, the
             * s8 is loaded unsigned and sign-extended by shifts */
            int gear = b->m_12C;

            D_800CBD26 = gear;
            D_800CBD29 = 0;
        }
        if (D_800C5E14->m_378->m_10->m_52C != 5) {
            on = 0;
            if (D_800C5E14->m_378->m_10->m_52C != 6 &&
                (!(D_800C5E14->m_378->m_00 & 0xA8) || D_800D49A4 == 1)) {
                on = 1;
            }
            func_80019FF8((int *)&D_800CBCE0, on);
        }
    }
}

void func_80084D58(void) {
    if (D_800D6124.m_t & 0x100) {
        int font;
        int h[2];

        D_800C89D0 = 0x110;
        font = D_800CC078[0];
        if (D_800C89D8 != 0xFFFF) {
            D_800C89D8 = 0xFFFF;
            func_80080F8C();
        }
        sprintf(&D_800D4798, D_800C8B50);
        if (func_80089354(D_800C886C->m_30, h)) {
            int x = D_800C8D90->m_28;
            int y = D_800C8D90->m_34;

            func_80080040(font, &D_800D4798, x, y / 2, 0);
        }
    }
}

// A marker on the map's edge (chunk_58's Ent58): its kind, the racer's index
// and place, where it is; its distance, colour and the next in the list
struct Mark57 {
    u32 kind : 4;
    u32 who : 4;
    u32 place : 4;
    int x : 10;
    int y : 10;
    int m_04;
    u32 m_08;
    Mark57 *m_0C;
};

extern u32 D_800D49F0; // which markers are shown
extern Mark57 D_800CBD68[5];
extern int D_800C8B58[]; // the distances' shifts
extern "C" Mark57 *func_80085284(Mark57 *m, int a, Phys57 **bodies, int s);

#ifdef NON_MATCHING
// Written in full in the original's order (its loop constants hoisted by -fmove-all-movables); registers differ (257 off, 164 aligned). Each marker's two packets are linked in each arm (the original repeats the links), the draw mode's tag stored before the pointer's step: the original addresses the markers' fields from three bases off D_800CBD68 (its +8 and +0xC as their own symbols) and keeps the list in $a1 until the call; GCC derives the bases from one pointer, keeps D_800CBD68's address in a saved register and spills the arguments when the markers are indexed.
extern "C" void func_80084E1C(Field57 *f, int a, Rider57 *me, int s) {
    u32 fl = D_800D49F0;
    int edge = (fl >> 1) & 1;
    int show = (fl >> 2) & 1;
    Mark57 *list;

    if (fl & 1) {
        show |= 6;
    }
    if (edge) {
        show |= 8;
    }
    list = 0;
    if (show) {
        Phys57 *bodies[6];
        Phys57 **bp = bodies;
        int n = 0;
        int i;
        int k;
        Rider57 *b;
        Mark57 *m;

        Rider57 *first = f->m_2E8;

        b = &f->m_2E8[4];
        do {
            if ((b->m_00 >> 6) & 1) {
                n++;
            }
        } while (b-- != first);
        i = 0;
        k = 0;
        m = D_800CBD68;
        b = first;
        do {
            if (((b->m_00 >> 6) & 1) && b != me) {
                *bp++ = b->m_30;
                m->m_04 = 0x7FFFFFFF;
                m->place = f->m_40[i];
                m->who = i;
                m->m_0C = 0;
                m->kind = 0;
                if (b->m_43 == -1) {
                    m->m_08 = D_800C8A60[(int)(b->m_00 << 26) >> 27];
                } else {
                    m->m_08 = 0xFF0000;
                }
                m++;
                k++;
            }
            b++;
            i++;
        } while (i <= n - 1);
        *bp = 0;
        if (k > 0) {
            list = func_80085284(D_800CBD68, a, bodies, s);
        }
        for (; list; list = list->m_0C) {
            int bit = 1 << list->kind;

            if (show & bit) {
                u32 col = ~((list->m_04 << 8) >> D_800C8B58[s]) & 0xFF;
                u32 *q;
                int x;
                int y;

                if (list->kind == 3) {
                    list->y = D_800C8D90->m_24 - 14;
                }
                if (bit & 6) {
                    int x2;

                    x = list->x;
                    y = list->y;
                    x2 = x - 6;
                    if (bit & 2) {
                        x2 = x + 6;
                    }
                    q = (u32 *)D_800C8C70;
                    q[1] = col | 0x22000000;
                    q[0] = 0x4000000;
                    q[2] = XY57(x2, y - 4);
                    q[3] = XY57(x2, y + 4);
                    q[4] = XY57(x, y);
                    q = (u32 *)D_800C8C70;
                    ADD_PRIM57(D_800CBDC0 + 1, q);
                    SetDM57(q + 5, 0xE1000200);
                    q += 5;
                    D_800C8C70 = (u8 *)q;
                    ADD_PRIM57(D_800CBDC0 + 1, q);
                } else {
                    x = list->x;
                    y = list->y;
                    q = (u32 *)D_800C8C70;
                    q[1] = col | 0x22000000;
                    q[2] = XY57(x - 4, y);
                    q[0] = 0x4000000;
                    q[3] = XY57(x + 4, y);
                    q[4] = XY57(x, y + 6);
                    q = (u32 *)D_800C8C70;
                    ADD_PRIM57(D_800CBDC0 + 1, q);
                    SetDM57(q + 5, 0xE1000200);
                    q += 5;
                    D_800C8C70 = (u8 *)q;
                    ADD_PRIM57(D_800CBDC0 + 1, q);
                }
                D_800C8C70 = (u8 *)(q + 2);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_57", func_80084E1C);
#endif
