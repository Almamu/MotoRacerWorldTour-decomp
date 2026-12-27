#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "mulshift.h"
#include "langimg/bike.h"
#include "langimg/dashboard.h"
#include "langimg/display.h"
#include "langimg/mr3.h"
#include "langimg/screen.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"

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

struct Gauge57 {
    u8 m_00[0xE0];
    int m_E0;
};

extern int D_800CBD30[1]; // six settings words (declared with one, so reached through $gp)
extern int D_800D49A4;
extern Msg57 D_800C73F8[];
extern int D_800CC078[];
extern char D_800D4798;
extern char D_800C8B50[];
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
int func_80089354(void *m, int *a);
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
int MotoShouldShiftUp(CobjetMotoHumain *b);
void func_80083380(Txt57 *t, int i, int v, int c);
void func_8008350C(Txt57 *t, int i);
void func_8008388C(Hud57 *h, int i, int k, Box57 *w, int flags, int c);
void func_800831BC(Txt57 *t, int i, int k, Box57 *w, int flags);
int func_80083E78(Hud57 *h, int i);
char *Mr3Text(CModuleMr3 *g, int i);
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
// The same as a statement expression: GCC allocates the asm's temporaries
// differently (func_80083618, func_800846FC)
#define ADD_PRIM57_E(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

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
        sw = FontTextWidth((Font *)D_800CBD58, D_800C8B44);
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
    if (TimeSplit(a, &m, &sec, &cs)) {
        int mins;

        if (m >= 60) {
            m = 59;
        }
        if (m == 0) {
            // A workaround: the colour code pinned to $t0, the original's (a global
            // pseudo there, by its register; here a local quantity, which takes $v0).
            register int w asm("$8") = -0xFF;

            ((UInt57 *)p)->v = w;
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
            p = IntToStrPad(p, mins, 1, '0');
            *p++ = ' ';
            *p++ = ':';
            *p++ = ' ';
        }
        p = IntToStrPad(p, sec, 2, '0');
        *p++ = ' ';
        *p++ = ':';
        *p++ = ' ';
        p = IntToStrPad(p, cs, 2, '0');
        t->m_58[i] = 0xC1C;
    }
    *p = 0;
}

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
        int d = gTimerFrameMs;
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

// A label: its image, its text in its font and a box behind it (a POLY_F4,
// then a draw mode). The box's top and bottom computed once gives x and y the
// original's saved registers ("Saved register order"); the width an int
// read and copied, sign-extended where it's packed; the font's slot taken by
// address first (the text call's arguments in the original's order; a
// permuter find, Group 5ad).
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

        if (l->m_5C[i]) {
            D_800C885C = 4;
            D_800C885D = 0x80;
            D_800C8860 = 0xFFFFFF;
            func_80077BE4(l->m_5C[i], 0x200, x, y);
        }
        gFontFlags = 0;
        if (gFontMode != 8 || gFontGrey) {
            gFontMode = 8;
            gFontGrey = 0;
            FontSetColour();
        }
        {
            int *f = &(&D_800CBD58)[l->m_00[i]];

            FontDraw((Font *)*f, l->m_18[i], x + m, y + 3, (short *)r);
        }
        /* the width read, then copied (the original's lh $v0, addu $t1,
         * $v0); v kept to the end by its dead store below */
        v = r[2];
        w = v;
        OPAQUE(v); /* a workaround: the sum and the test then read v, not w */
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

            p = (u32 *)gPacketNext;
            p[0] = 0x05000000;
            p[1] = 0x2A808080;

            p[2] = XY57(left, top);
            p[3] = XY57(left + (short)w, top);
            p[4] = XY57(left, bot);
            p[5] = XY57(left + (short)w, bot);
        }
        /* p not read again from gPacketNext: the asm doesn't change it */
        ADD_PRIM57_E(gOt + 1, gPacketNext);
        /* the mode packet through a pointer of its own, copied from the
         * reloaded global (chunk_44's HudFeedDraw) */
        {
            u32 *q = (u32 *)gPacketNext;

            q[6] = 0x01000000;
            q += 6;
            q[1] = 0xE1000240;
            gPacketNext = (u8 *)q;
            ADD_PRIM57_E(gOt + 1, q);
            do { /* the pointer then takes $v0, as chunk_44's */
                q += 2;
            } while (0);
            gPacketNext = (u8 *)q;
        }
        v = 0; /* dead: keeps the width's read apart from its copy */
    }
}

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
// Both arms' stores in the original's order, grouped in do { } while (0)s
// (group D28): each is a loop, and loop.c's reduced givs are the copies of
// the row the original stores through (23 to 12 aligned). Left: the c
// arm's 0x10 and the else arm's 0x18 go through a copy of another copy
// where the original's is the row's own, made before the first store.
// The c arm's half width in hw, set at the arm's top (group D54, 25 to
// 16 off, 12 to 11 aligned): the 0x10 store then copies the row as the
// original's; its shift is computed too early, in the copy's $a3.
void func_8008388C(Hud57 *h, int i, int k, Box57 *w, int flags, int c) {
    u8 *f = D_800CC030[29];
    u8 *d = D_800CBD5Ca[0];
    u8 *t;
    int fh, tw, th, y, hw;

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
        do {
            hw = tw >> 1;
            Put57((short *)((u8 *)h + (i << 1) + 0x08), w->m_24 - y - 10);
            Put57((short *)((u8 *)h + (i << 1) + 0x04), w->m_0C + 1);
        } while (0);
        do {
            Put57((short *)((u8 *)h + (i << 1) + 0x10), w->m_28 - hw);
            do {
                Put57((short *)((u8 *)h + (i << 1) + 0x18), w->m_28 - (fh * 5 >> 1));
                Put57((short *)((u8 *)h + (i << 1) + 0x1C), w->m_20 + 32);
            } while (0);
        } while (0);
    } else {
        int a = flags & 0x300;

        if (!a) {
            Put57((short *)((u8 *)h + (i << 1) + 0x0C), w->m_20);
        } else if (a == 0x200) {
            Put57((short *)((u8 *)h + (i << 1) + 0x0C), w->m_24 - y);
        } else if (a == 0x100) {
            Put57((short *)((u8 *)h + (i << 1) + 0x0C), w->m_2C - (y >> 1));
        }
        do {
            Put57((short *)((u8 *)h + (i << 1) + 0x08), w->m_18);
            do {
                Put57((short *)((u8 *)h + (i << 1) + 0x04), w->m_00 - tw);
                do {
                    Put57((short *)((u8 *)h + (i << 1) + 0x18), w->m_1C - fh * 5);
                    Put57((short *)((u8 *)h + (i << 1) + 0x1C), w->m_20);
                } while (0);
            } while (0);
        } while (0);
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

        h->m_24[i] = ((gTimerGameTime - l->m_04) << 12) / l->m_08->m_08;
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
        f = ((gTimerNow.m_t - h->m_2C[i]) << 12) / h->m_34[i];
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
    h->m_2C[i] = gTimerNow.m_t;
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
        gFontFlags = 0;
        if (gFontMode != 8 || gFontGrey) {
            gFontMode = 8;
            gFontGrey = 0;
            FontSetColour();
        }
        if (gFontColour != 0xFFFFFF) {
            gFontColour = 0xFFFFFF;
            FontSetColour();
        }
        FontDraw((Font *)D_800CBD5C, h->m_3C[i], x, y, 0);
        if (h->m_84[i]) {
            u8 *m = (u8 *)h->m_84[i];
            int w = (m[4] - m[0] + 1) >> 1;
            int hh = (m[9] - m[1] + 1) >> 1;
            int f;
            int v;

            y += 3 + *D_800CBD5C;
            v = h->m_14[i];
            if ((u32)(h->m_7C[i] - 3) >= 2 || (gRace->m_04 & 2)) {
                char buf[16];
                char *t;

                f = 1; // here, not before the test: f then shares the copy of i * 4's register
                t = IntToStr(buf, v);

                if (!v) {
                    f = 3;
                } else if (v < 1000) {
                    char *u;

                    if (v >= 100) {
                        f = 0;
                    }
                    *t++ = ' ';
                    u = Mr3Text(gRace, 0x31);
                    if (u) {
                        strcpy(t, u);
                    }
                }
                gFontFlags = 0x110;
                if (gFontColour != 0xFF) {
                    gFontColour = 0xFF;
                    FontSetColour();
                }
                // The font by its byte offset: as (&D_800CBD58)[f] the table's
                // address is set up before f * 4 (3 off)
                FontDraw(*(Font **)((char *)&D_800CBD58 + (f << 2)), buf, x + w, y + hh, 0);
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
extern Scr57 *D_800CBD3C;
extern int D_800CBD40;
extern int D_800C8A04;
extern int D_800CBD58_far[] __asm__("D_800CBD58_far");
extern "C" void func_800842E8(LblList57 *l, int first, int last, int stored);

/* Labels first to last of the list drawn: placed by their parents and
 * alignment (unless stored), their frame and colour (timed, then not) set.
 * The colour table is declared small (one la), both parents' indices are
 * one variable, and the colour indices are masked int fields. */
void func_800842E8(LblList57 *l, int first, int last, int stored) {
    Scr57 *sc = D_800CBD3C;
    int mask = gModuleAdding->m_04;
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
                o->m_1C.timer -= gTimerElapsed;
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
            if (rgb != gFontColour) {
                gFontColour = rgb;
                FontSetColour();
            }
        }
        gFontFlags = o->m_14.z2 | o->m_14.z1;
        if (o->m_1C.timer > 0 && !(o->m_1C.mask & mask)) {
            continue;
        }
        {
            int ox = gScreen->m_left;
            int oy = gScreen->m_top;

            FontDraw((Font *)D_800CBD58_far[o->m_18.font], f, x + ox, y + oy, (short *)o);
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
    CobjetMotoHumain *m_30;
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
extern "C" void func_800826BC(View57 *v, CModuleMr3 *g);
#ifdef NON_MATCHING
// Written in full; 49 off (38 aligned since group D75, the original's 255
// instructions; 46 in group D73, 55 in group D70, 78 and 260 built before, five
// strength-reduced pointers). Now the original's three racer pointers (+0, +0x10
// with +0x38 and +0x43 off it, +0x14), the side's half width shared as the
// original's, its registers up to the loop, b and side, the first arm's registers
// to its stores and the second arm's w and h. Left: side read one block late (the
// original reads it before the colour's test), each arm's stores scheduled with
// the packet pointer loaded first (the original loads it after the halves, into
// $a2 and $a0), and the second arm's a ($a2 for $a1) and x ($a0 for $t1).
// Group D81: each arm's packet pointer pinned to the original's register ($a2, $a0):
// 16 aligned. Left: side's read, the first arm's a & 0xFFFF into a's register (the
// original's $a1) and its p[2]/p[4] halves, the second arm's x ($a2 for $t1).
// Group D81b: 10 aligned. side pinned to $t2 and read before the colour's test, and the
// second arm's p[2] stored before p[4] (the halves then take the original's registers). Left:
// the first arm's a & 0xFFFF and y << 16 ($a0/$a1 swapped) and the second arm's x ($a2 for $t1).
// Group D87: 6 aligned. The marker's other corner in two variables shared by both arms (px,
// py); the second arm is then the original's, with three of its workarounds dropped. Left:
// the first arm's a & 0xFFFF and py << 16 ($a0/$a1 swapped, and their order).
// Group D87b: 1 aligned. The first arm's p[2] before p[4], with the colour, a and a & 0xFFFF pinned
// ($t0, $a0, $a1). Left: the andi of a & 0xFFFF is scheduled before the colour's or (the
// pinned half is a hard register's set; through a pseudo it goes after, but takes $a0).
// Group D79: the vtable pinned to $v1 (34 aligned). Tried: side read before the
// colour's test (side then outranks b, $t1 and $t2 swap: 40-41 with KEEP_LIVEs at
// skip, after the clock's test or in either arm); the first arm's halves into
// variables before the packet pointer, y << 16 in place, the stores in the
// original's order (p[1], p[0], ..., p[2] before p[4]): 42-60, sched1 still loads
// the pointer first.
/* The progress gauge: a line between its ends (along x or y, whichever
 * differ) and a mark for each racer in the race where it is along it, in
 * its colour (red for the others), shown while the clock has its lap's bit;
 * with both ends the same, func_800826BC instead. */
extern "C" void func_80084720(CModuleMr3 *g, View57 *v) {
    int x0 = D_800CBD48;
    int x1 = D_800CBD4A;
    int y0 = D_800CBD4C;
    int y1 = D_800CBD4E;

    if (x0 != x1 || y0 != y1) {
        // A workaround (group D79): the vtable pinned to the original's $v1; free, it
        // took $v0 and the entry's function $v1 (38 to 34 aligned)
        register VtEntry57 *t asm("$3") = v->m_68;
        VtEntry57 *e = &t[14];
        Field57 *f;
        u32 *p;
        int i;

        e->m_func((u8 *)v + e->m_delta, 12);
        if (x0 != x1) {
            p = (u32 *)gPacketNext;
            p[1] = 0x4000FFFF;
            p[0] = 0x3000000;
            p[2] = XY57(x0, y0);
            p[3] = XY57(x1, y0);
            ADD_PRIM57_E(gOt + 1, gPacketNext);
            gPacketNext += 0x10;
        } else {
            p = (u32 *)gPacketNext;
            p[1] = 0x4000FFFF;
            p[0] = 0x3000000;
            p[2] = XY57(x0, y0);
            p[3] = XY57(x0, y1);
            ADD_PRIM57_E(gOt + 1, gPacketNext);
            gPacketNext += 0x10;
        }
        f = (Field57 *)g->m_race;
        // The racer's pointer stepped in two places (the racer drawn, through skip,
        // and not in the race): loop.c counts each step against a giv of it, so the
        // first pass reduces only m_10's address with m_38's and m_43's off it (all
        // three together are worth one step: 3 * 62 * (9 - 8) >= the loop's 134 insns)
        // and the second pass leaves those two off that pointer (2 * 62 * (6 - 8) < 0),
        // the original's three pointers (+0, +0x10, +0x14, group D70). With one step
        // (r-- in the for) the second pass makes +0x33 a pointer of its own.
        Rider57 *r = &f->m_2E8[4];
        for (i = 4; i >= 0; i--) {
            if ((r->m_00 >> 6) & 1) {
                // A workaround (group D87b): the colour pinned to the original's $t0 (free, with
                // the first arm's halves as the original's, it swaps $t0/$a3 with py)
                register u32 col asm("$8") = D_800C8A60[(int)(r->m_00 << 26) >> 27];
                // A workaround (group D81b): side pinned to the original's $t2, which lets it be
                // read before the colour's test as the original's (free, read there, it outranks
                // b and the two swap $t1/$t2; group D75)
                register int side asm("$10");
                int bit = 0x7FFFFFFF;
                int at;
                // The marker's other corner, shared by both arms (the first's far end x and
                // tip y, the second's tip x and far end y): one variable each across the
                // arms, global alloc gives the second arm's tip x the original's $t1
                // (10 to 6 aligned, group D87)
                int px, py;

                side = r->m_38;
                if (r->m_43 != -1) {
                    col = 0xFF0000;
                }
                int at1 = r->m_10;
                int at2 = r->m_14;
                // A workaround: the original loads the first position into $v0, copies it
                // into the test's $v1 and negates the load (addu $v1, $v0, $zero); a plain
                // copy is folded, and the negation then reads the copy (group D73).
                at = at1;
                OPAQUE(at);
                if (at < 0) {
                    bit = 1 << -at1;
                    at = at2;
                    if (at < 0) {
                        goto skip;
                    }
                }
                if (!(gTimerNow.m_t & bit)) {
                    goto skip;
                }
                if (x0 != x1) {
                    int m = MULSHIFT(at, x1 - x0, 24);
                    // A workaround (group D87b): a pinned to the original's $a0 (free, it swaps
                    // $a0/$a1 with c)
                    register int a asm("$4") = x0 + m;
                    px = a + 20;
                    // A workaround: the original copies y0 for the side's three ends
                    // (addu $a1, $s1, $zero), and that copy holding $a1 moves w,
                    // h, px and col to the original's registers (131 to 55 aligned,
                    // group D70); CSE folds a plain copy.
                    int c = y0;

                    OPAQUE(c);
                    int w = px - a;
                    // A workaround (group D73): m (the product's copy, in $v1) kept live
                    // past px makes $v1 a hard conflict of px, so px's preference for it
                    // (its andi's) is pruned and h, allocated first, takes $v1 as the
                    // original's.
                    KEEP_LIVE(m);
                    int h = w >> 1;

                    if (side & 0x100) {
                        py = c - (w >> 2);
                    } else {
                        py = c + h;
                        if (!(side & 0x200)) {
                            py = c - h;
                        }
                    }
                    // A workaround (group D81): the packet pointer pinned to the original's
                    // $a2 (free, $a1, which the halves' registers then shift around: 34 to 27
                    // aligned)
                    {
                        register u32 *pp asm("$6") = (u32 *)gPacketNext;
                        // A workaround (group D87b): a's low half pinned to the original's $a1
                        // (free, with a pinned, it is made in place in a's $a0 and py << 16 takes
                        // $a1)
                        register int al asm("$5") = a & 0xFFFF;

                        pp[0] = 0x6000000;
                        pp[1] = col | 0x30000000;
                        pp[3] = col;
                        pp[5] = col;
                        pp[2] = al | (y0 << 16);
                        pp[4] = al | (py << 16);
                        pp[6] = XY57(px, y0);
                    }
                    ADD_PRIM57_E(gOt + 1, gPacketNext);
                    gPacketNext += 0x1C;
                } else if (y0 != y1) {
                    int m = MULSHIFT(at, y1 - y0, 24);
                    int a = y1 - m;
                    py = a - 20;
                    int w = a - py;
                    // A workaround: as the first arm's, h then takes $v1 (group D73).
                    KEEP_LIVE(m);
                    int h = w >> 1;

                    if (side & 0x10) {
                        px = x0 + (w >> 2);
                    } else {
                        px = x0 + h;
                        if (!(side & 0x20)) {
                            px = x0 - h;
                        }
                    }
                    {
                        u32 *pp = (u32 *)gPacketNext;

                        pp[1] = col | 0x30000000;
                        pp[0] = 0x6000000;
                        pp[3] = col;
                        pp[5] = col;
                        pp[2] = XY57(x0, a);
                        pp[4] = XY57(px, a);
                        pp[6] = XY57(x0, py);
                    }
                    ADD_PRIM57_E(gOt + 1, gPacketNext);
                    gPacketNext += 0x1C;
                }
            skip:
                // side's life to here (group D75; still needed with the pin: 14 without)
                KEEP_LIVE(side);
                r--;
                continue;
            }
            r--;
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
    RaceEntry *s = (RaceEntry *)w[1];

    if (s && (int)(s->m_flags << 26) >> 27 == 1 &&
        (!s->m_320 || gRace->m_race->m_10->m_state == 1 || gRace->m_race->m_10->m_state == 2)) {
        int k, a, f, on;
        RaceEntry *r;
        CobjetMotoHumain *b;
        int g;

        k = (gDisplay->m_0C << 12) / 320;
        DashboardSetScale((Dashboard *)&gDashboardSmall, k, k * ((Gauge57 *)w[3])->m_E0 >> 12);
        r = (RaceEntry *)w[1];
        a = (int)(r->m_flags << 26) >> 27 == 1;
        b = (CobjetMotoHumain *)r->m_bike; // kind 1: the human's
        DashboardSetPosition((Dashboard *)&gDashboardSmall, x - 0x56, y - 0x2C);
        DashboardSetRevs((Dashboard *)&gDashboardSmall, b->m_130);
        if (a) {
            int t = w[5];
            int warn = 0;
            int up;

            if (b->m_overheated) {
                warn = 1;
                if ((t & 7) < 3) {
                    warn = 0;
                }
            }
            f = 0;
            if (b->m_overheated) {
                f = !(t & 7);
            }
            if (f) {
                SfxPlay(0x44, 0x7F);
            }
            g = b->m_12C;
            up = 0;
            if (!(((t + 4) & 7) < 3)) {
                up = MotoShouldShiftUp(b) != 0;
            }
            gDashboardGear = g;
            gDashboardShift = up;
            Put57(&gDashboardBar, b->m_heat);
            gDashboardWarn = warn;
        } else {
            /* read into an int first: stored straight to the short, the
             * s8 is loaded unsigned and sign-extended by shifts */
            int gear = b->m_12C;

            gDashboardGear = gear;
            gDashboardShift = 0;
        }
        if (gRace->m_race->m_10->m_state != 5) {
            on = 0;
            if (gRace->m_race->m_10->m_state != 6 &&
                (!(gRace->m_race->m_00 & 0xA8) || D_800D49A4 == 1)) {
                on = 1;
            }
            DashboardDraw((Dashboard *)&gDashboardSmall, on);
        }
    }
}

void func_80084D58(void) {
    if (gTimerNow.m_t & 0x100) {
        int font;
        int h[2];

        gFontFlags = 0x110;
        font = D_800CC078[0];
        if (gFontColour != 0xFFFF) {
            gFontColour = 0xFFFF;
            FontSetColour();
        }
        sprintf(&D_800D4798, D_800C8B50);
        if (func_80089354(&gDisplay->m_screens, h)) {
            int x = gScreen->m_cx;
            int y = gScreen->m_innerH;

            FontDraw((Font *)font, &D_800D4798, x, y / 2, 0);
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
// Small aliases for func_80084E1C: each use its own la, the field bases its own symbols
extern int D_800CBD68_la __asm__("D_800CBD68");
extern int D_800C8A60_la __asm__("D_800C8A60");
extern int D_800C8B58[]; // the distances' shifts
extern "C" Mark57 *func_80085284(Mark57 *m, int a, CobjetMotoHumain **bodies, int s);

// The map's edge markers: fills a marker for each racer shown (not `me`), has
// func_80085284 sort them into a list, and draws each one the flags show as a
// small triangle (a POLY_F3 and a draw mode packet). One pointer, m, walks the
// markers and then the list.
extern "C" void func_80084E1C(Field57 *f, int a, Rider57 *me, int s) {
    u32 fl = D_800D49F0;
    int edge = fl >> 1;
    edge &= 1;
    int show = (fl >> 2) & 1;
    Mark57 *list;

    if (fl & 1) {
        show |= 6;
    }
    if (edge) {
        show |= 8;
    }
    if (show) {
        list = 0;
        CobjetMotoHumain *bodies[6];
        CobjetMotoHumain **bp = bodies;
        int n = 0;
        int i;
        int k;
        Rider57 *b;
        Mark57 *m;
        Rider57 *e;

        b = f->m_2E8;
        e = &f->m_2E8[4];
        do {
            if ((e->m_00 >> 6) & 1) {
                n++;
            }
        } while (e-- != b);
        i = 0;
        k = 0;
        m = (Mark57 *)&D_800CBD68_la;
        do {
            if (((b->m_00 >> 6) & 1) && b != me) {
                *bp++ = b->m_30;
                m->m_04 = 0x7FFFFFFF;
                m->place = f->m_40[i];
                m->who = i;
                m->m_0C = 0;
                m->kind = 0;
                if (b->m_43 == -1) {
                    m->m_08 = ((u32 *)&D_800C8A60_la)[(int)(b->m_00 << 26) >> 27];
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
            list = func_80085284((Mark57 *)&D_800CBD68_la, a, bodies, s);
        }
        for (m = list; m; m = m->m_0C) {
            int bit = 1 << m->kind;

            if (show & bit) {
                int *sh = &D_800C8B58[s];
                u32 col = ~((m->m_04 << 8) >> *sh) & 0xFF;
                // Pinned (group D32): the join's pointer in $v0 and each arm's draw mode
                // packet in $a0, as the original's (it copies one to the other in each
                // arm and steps the copy at the join; plain, both share $v1)
                register u32 *q asm("$2");
                int x;
                int y;
                int x2;
                int y2;

                if (m->kind == 3) {
                    m->y = gScreen->m_bottom - 14;
                }
                if (bit & 6) {
                    x = m->x;
                    y = m->y;
                    x2 = x - 6;
                    if (bit & 2) {
                        x2 = x + 6;
                    }
                    u32 *t = (u32 *)gPacketNext;
                    t[0] = 0x4000000;
                    t[1] = col | 0x22000000;
                    y2 = y - 4;
                    t[2] = XY57(x2, y2);
                    t[3] = XY57(x2, y + 4);
                    t[4] = XY57(x, y);
                    ADD_PRIM57(gOt + 1, gPacketNext);
                    register u32 *r asm("$4") = (u32 *)gPacketNext;
                    r[5] = 0x01000000;
                    r += 5;
                    r[1] = 0xE1000200;
                    {
                        unsigned long *ot = gOt + 1;

                        gPacketNext = (u8 *)r;
                        ADD_PRIM57(ot, r);
                    }
                    q = r;
                } else {
                    x = m->x;
                    x2 = x - 4;
                    y2 = m->y;
                    y = y2 + 6;
                    u32 *t = (u32 *)gPacketNext;
                    t[1] = col | 0x22000000;
                    t[2] = XY57(x2, y2);
                    t[0] = 0x4000000;
                    t[3] = XY57(x + 4, y2);
                    t[4] = XY57(x, y);
                    ADD_PRIM57(gOt + 1, gPacketNext);
                    register u32 *r asm("$4") = (u32 *)gPacketNext;
                    r[5] = 0x01000000;
                    r += 5;
                    r[1] = 0xE1000200;
                    {
                        unsigned long *ot = gOt + 1;

                        gPacketNext = (u8 *)r;
                        ADD_PRIM57(ot, r);
                    }
                    q = r;
                }
                gPacketNext = (u8 *)(q + 2);
            }
        }
    }
}
