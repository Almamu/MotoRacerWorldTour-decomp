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
#include "psyq.h"
#include "langimg/ui.h"
#include "gte.h"
#include "langimg/vecmath.h"

/* The dashboard and the map (docs/source_files.md): one original file, the old chunk_57 and
 * chunk_58's head, up to func_800869E4, its static initializer. Its data: its strings, then the
 * map's tables (0x800C8B58). (docs/matching/issue-58-langimg-chunk57.md,
 * docs/matching/issue-59-langimg-chunk58.md) */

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
extern u8 *D_800CC030[]; // the textures, by id
extern u8 *D_800CBD5C;
// As an array element (func_8008388C): its load then stays before the
// stores into the HUD, as the original's (a scalar's moves past them).
extern u8 *D_800CBD5Ca[1] asm("D_800CBD5C");
extern int D_800CBD58; // the font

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
void func_8008388C(Hud57 *h, int i, int k, volatile Box57 *w, int flags, int c);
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
        sw = FontTextWidth((Font *)D_800CBD58, "1  00 : 00");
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
 * or under it for the second kind. The box is read through a volatile
 * pointer: its words then load with lw (a plain int read stored into a
 * short narrows to lhu), and the plain stores keep the original's copies of
 * the row (group D100). */
void func_8008388C(Hud57 *h, int i, int k, volatile Box57 *w, int flags, int c) {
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
        h->m_08[i] = w->m_24 - y - 10;
        h->m_04[i] = w->m_0C + 1;
        h->m_10[i] = w->m_28 - (tw >> 1);
        h->m_18[i] = w->m_28 - (fh * 5 >> 1);
        h->m_1C[i] = w->m_20 + 32;
    } else {
        int a = flags & 0x300;

        if (!a) {
            h->m_0C[i] = w->m_20;
        } else if (a == 0x200) {
            h->m_0C[i] = w->m_24 - y;
        } else if (a == 0x100) {
            h->m_0C[i] = w->m_2C - (y >> 1);
        }
        h->m_08[i] = w->m_18;
        h->m_04[i] = w->m_00 - tw;
        h->m_18[i] = w->m_1C - fh * 5;
        h->m_1C[i] = w->m_20;
    }
}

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
SECOND_NAME("D_800CBD58_far", "D_800CBD58");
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
                        // A workaround (group D94): the colour's word computed before a barrier,
                        // so it comes first as the original's (after the pointer's load, the
                        // pinned al, a hard register's set sched1 doesn't raise, goes above it),
                        // and 0x6000000 in a variable before it, so the loop hoists it first and
                        // 0x30000000 keeps the original's $s5
                        u32 hd = 0x6000000;
                        u32 cc = col | 0x30000000;
                        DELAY_SLOT_BARRIER();
                        register u32 *pp asm("$6") = (u32 *)gPacketNext;
                        // A workaround (group D87b): a's low half pinned to the original's $a1
                        // (free, with a pinned, it is made in place in a's $a0 and py << 16 takes
                        // $a1)
                        register int al asm("$5") = a & 0xFFFF;

                        pp[0] = hd;
                        pp[1] = cc;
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
        sprintf(&D_800D4798, "PAUSE");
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
extern "C" Mark57 *func_80085284_57(Mark57 *m, int a, CobjetMotoHumain **bodies,
                                    int s) asm("func_80085284");

// The map's edge markers: fills a marker for each racer shown (not `me`), has
// func_80085284_57 sort them into a list, and draws each one the flags show as a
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
            list = func_80085284_57((Mark57 *)&D_800CBD68_la, a, bodies, s);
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

/* Was chunk_58's head: the map, its markers, the start's lights
 * (docs/matching/issue-59-langimg-chunk58.md) */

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

extern Cfg58 D_800CC030_58 asm("D_800CC030");
// The steps' lengths (12), declared with one so they're reached through $gp.
// An array: func_80085888's read may alias its stores into c and stays
// between them, as the original's (a scalar's moves above them).
extern short D_800C8BAC[1];
extern "C" int SfxPlay(int id, int a);
extern int D_800CBD30_58 asm("D_800CBD30");
extern int D_800CBD34;
extern int D_800CBD3C_58 asm("D_800CBD3C");
extern int D_800CBD44;
extern int D_800CBD68_58 asm("D_800CBD68"); // five Ent58s, declared small: its address is one `la`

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

void func_80085258(void) {
    int i = 5;
    Ent58 *e = (Ent58 *)&D_800CBD68_58;

    for (; i != 0; i--) {
        e->m_00 |= 0xF0;
        e++;
    }
}

// A marker on the map's edge (chunk_57's Mark57): its kind, where it is, its
// distance and the next in the list
struct Mark58 {
    u32 kind : 4;
    u32 who : 4;
    u32 place : 4;
    int x : 10;
    int y : 10;
    int m_04;
    u32 m_08;
    Mark58 *m_0C;
};
// A body: its matrix
struct Body58b {
    u8 m_00[0x34];
    MATRIX *m_34;
};
// A camera's projection
struct Proj58 {
    u8 m_00[0x14];
    int m_14;
    u8 m_18[4];
    int m_1C;
    u8 m_20[0x20];
    int m_40; // the height's scale
};
struct View58 {
    u8 m_00[0x40];
    MATRIX m_40;
    u8 m_60[0x98];
    Vector3 m_F8; // its position
    u8 m_104[0x38];
    Proj58 *m_13C;
};
extern "C" {
extern int D_800C8B58[]; // the distances' shifts
extern int D_800C8B74[];
extern int D_800C8B90[];
extern int D_800C8B58_s[1] asm("D_800C8B58");
Mark58 *func_80085284(Mark58 *m, View58 *c, Body58b **bodies, int s);
}

// The light matrix set from five words, read through "m" operands as GTE_SET_ROT_V58 below: the
// pointer then is a pseudo of its own, the original's $v0, not b's dying $s1 (group D36b)
#define GTE_SET_LIGHT_VA(m) \
    __asm__ volatile("lw $3, %0\n\tlw $4, %1\n\t" \
                     "ctc2 $3, $8\n\tctc2 $4, $9\n\t" \
                     "lw $3, %2\n\tlw $4, %3\n\tctc2 $3, $10\n\t" \
                     "lw $3, %4\n\tctc2 $4, $11\n\tctc2 $3, $12" \
                     : \
                     : "m"(((int *)(m))[0]), "m"(((int *)(m))[1]), "m"(((int *)(m))[2]), \
                       "m"(((int *)(m))[3]), "m"(((int *)(m))[4]) \
                     : "$3", "$4")
// The rotation set from a matrix's five words, read through "m" operands: each is a reference
// to the matrix's pointer, which the original's priorities need (group D36)
#define GTE_SET_ROT_V58(m) \
    __asm__ volatile("lw $2, %0\n\tlw $3, %1\n\t" \
                     "ctc2 $2, $0\n\tctc2 $3, $1\n\t" \
                     "lw $2, %2\n\tlw $3, %3\n\tctc2 $2, $2\n\t" \
                     "lw $2, %4\n\tctc2 $3, $3\n\tctc2 $2, $4" \
                     : \
                     : "m"(((int *)(m))[0]), "m"(((int *)(m))[1]), "m"(((int *)(m))[2]), \
                       "m"(((int *)(m))[3]), "m"(((int *)(m))[4]) \
                     : "$2", "$3")
// The light matrix times vector 1, plus the back colour
#define GTE_MVMVA_LV1BK() __asm__ volatile("nop\n\tnop\n\t.word 0x4A4AA012")

// A matrix's second row scaled by the projection's height scale
static inline void ScaleY58(MATRIX *m, Proj58 *p) {
    m->m[1][0] = MULSHIFT((int)m->m[1][0], p->m_40, 12);
    m->m[1][1] = MULSHIFT((int)m->m[1][1], p->m_40, 12);
    m->m[1][2] = MULSHIFT((int)m->m[1][2], p->m_40, 12);
    m->t[1] = MULSHIFT(m->t[1], p->m_40, 12);
}

// A matrix's translation copied, all three read first
static inline void VecCopyT58(Vector3 *d, MATRIX *m) {
    int x = m->t[0];
    int y = m->t[1];
    int z = m->t[2];

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The bodies' markers on the map's edge, sorted by distance: each body's
 * position projected through the camera, clamped to the screen's bounds. */
// Group X2: D_800C8B58 through a small one-element alias (73 -> 72 aligned).
Mark58 *func_80085284(Mark58 *m, View58 *c, Body58b **bodies, int s) {
    // A workaround: list pinned to the original's $s3, set at the top as there. Unpinned, its
    // life from the top puts it under &r's and &r2's pointers (group D36b, 46 to 16 off).
    register Mark58 *list asm("$19") = 0;
    Body58b *b = *bodies++;
    int lim = 1 << D_800C8B58_s[s];
    MATRIX r;
    MATRIX r2;
    Vector3 v;
    Proj58 *p;
    int x0, x1, y0, y1;
    int a, e;
    int d;
    int sxy, flag;
    int x, y;
    // A workaround: dx, dy and dz pinned to the original's $a3, $a1 and $a2 (41 to 38 aligned;
    // dy, once the light matrix's pointer and the second flag were right, 24 to 17).
    register int dy asm("$5");
    register int dx asm("$7");
    register int dz asm("$6");
    Mark58 *q, *prev;

    GTE_MTC2(D_800C8B74[s], 2);
    GTE_MTC2(0, 3);
    GTE_CTC2(0, 13);
    GTE_CTC2(D_800C8B90[s], 14);
    GTE_CTC2(0, 15);
    GTE_CTC2(0, 5);
    GTE_CTC2(0, 6);
    GTE_CTC2(0, 7);
    p = c->m_13C;
    {
        int num = p->m_1C << 16;
        int h = p->m_14 << 11;

        a = num / ((p->m_14 << 12) + h);
        e = num / (p->m_14 << 13);
    }
    GTE_CTC2(a, 29);
    GTE_CTC2(e, 30);
    r = c->m_40;
    ScaleY58(&r, p);
    r2 = r;
    r2.m[2][0] = -r2.m[2][0];
    r2.m[2][1] = -r2.m[2][1];
    r2.m[2][2] = -r2.m[2][2];
    x0 = gScreen->m_left;
    x1 = gScreen->m_right;
    y0 = gScreen->m_top;
    y1 = gScreen->m_bottom;
    do {
        // The matrices' pointers at the loop's top: loop moves them out, the original's copy of
        // the scaling's $a0 into $s5 and &r2 in $s4.
        Vector3 *pv = &v; // hoisted first, as the original's $t7 (group D36b)
        MATRIX *pr = &r;
        MATRIX *pr2 = &r2;

        if (b->m_34) {
            VecCopyT58(&v, b->m_34);
            VecSub(pv, &c->m_F8);
            VecShr(pv, 5);
            dx = v.vx;
            dy = v.vy;
            dz = v.vz;
            {
                // A workaround: the first shift pinned to the original's $v0 (and sy, below, to
                // $a0): the shifts then take $v0/$a0/$v1 and the sums $v0/$a0/$v1 (group D36c)
                register int hx asm("$2") = dx >> 4;

                GTE_SET_IR(hx, dy >> 4, dz >> 4);
            }
            GTE_SQR0();
            {
                int sx;
                register int sy asm("$4");
                int sz;

                GTE_MFC2(sx, 25);
                GTE_MFC2(sy, 26);
                GTE_MFC2(sz, 27);
                d = sx + sy + sz;
            }
            // A workaround: the comparison pinned to the original's $v1. A pinned set isn't
            // raised in sched1, so it then went above the store and lim's reload with it; the
            // do-while's loop note makes the store a barrier, and the comparison follows it.
            register int lt asm("$3");

            do {
            } while (0);
            m->m_04 = d;
            lt = d < lim;
            if (lt) {
                GTE_SET_LIGHT_VA(b->m_34);
                GTE_MVMVA_LV1BK();
                GTE_SET_ROT_V58(pr);
                {
                    int ix, iy, iz;

                    GTE_MFC2(ix, 9);
                    GTE_MFC2(iy, 10);
                    GTE_MFC2(iz, 11);
                    ix += dx;
                    iy += dy;
                    iz += dz;
                    {
                        // A workaround: the halves' sum pinned to the original's $v0, its high
                        // half to $v1 (a hard register gives no tie, so the sum takes the low
                        // half's $v0). OPAQUE hides the halves' disjoint bits, which combine
                        // otherwise turns into an `or` when it merges the copy into $v0.
                        register int hy asm("$3") = iy << 16;

                        OPAQUE(hy);
                        register int xy asm("$2") = hy + (ix & 0xFFFF);

                        GTE_SET_V0(xy, iz);
                    }
                }
                GTE_RTPS();
                GTE_MFC2(sxy, 14);
                GTE_CFC2(flag, 31);
                if (flag < 0) {
                    if (flag & 0x40000) {
                        GTE_SET_ROT_V58(pr2);
                        GTE_RTPS();
                        GTE_MFC2(sxy, 14);
                    }
                    {
                        // The flag reread into a value of its own, which the original has in $v1
                        // (as flag, its $v0 kept sxy out of $v1 and the bounds moved up one)
                        int f2;

                        GTE_CFC2(f2, 31);
                    }
                    m->kind = 3;
                }
                x = (short)sxy;
                y = sxy >> 16;
                if (x < x0 + 15) {
                    m->x = x0 + 15;
                    m->kind = 1;
                } else if (x > x1 - 15) {
                    m->x = x1 - 15;
                    m->kind = 2;
                } else {
                    m->x = x;
                }
                if (y > y1 - 15) {
                    m->kind = 3;
                } else if (y < y0 + 15) {
                    m->y = y0 + 15;
                } else {
                    m->y = y;
                }
                if (!list) {
                    list = m;
                } else if (d < list->m_04) {
                    m->m_0C = list;
                    list = m;
                } else {
                    q = list;
                    do {
                        prev = q;
                        q = prev->m_0C;
                    } while (q && q->m_04 < d);
                    m->m_0C = q;
                    prev->m_0C = m;
                }
            }
        }
        b = *bodies++;
        m++;
    } while (b);
    return list;
}

/* The lamps cleared: their three images, the size, the first step. */
void func_80085888(Set58 *c, int b) {
    memset(c, 0, sizeof(Set58));
    c->m_0C = D_800CC030_58.m_27C;
    c->m_10 = D_800CC030_58.m_280;
    c->m_14 = D_800CC030_58.m_284;
    c->m_08 = 150;
    c->m_0A = 50;
    c->m_30 = D_800C8BAC[0];
    c->m_2C = b;
    c->m_24 = 0;
}

/* The start's lights stepped at time now: their lamps lit one by one, then the
 * go; their size grows and shrinks. */
// The sizes as an else-if chain, each arm storing both (one else storing a
// size and the 50 either put the 50 in $v0 or had its store cross-jumped
// with the first arm's). The step's length read through a pointer to it
// (indexing the table put its address in $a0 and the length in $v1, the
// other way round). Cases 0 and 10 each store the size (cross-jumping merges
// the two), case 10's 0x1000 put in v first: with one shared tail (a goto)
// v is global and the 0x1000 gets a register of its own.
extern "C" void func_80085900(Set58 *c, int now) {
    CModuleMr3 *o = gRace;
    RaceEntry *b = 0;
    int k = o->m_470[0];
    Race *r = o->m_race;
    int t, v;
    int a, n;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    if (gDisplay->m_screens.m_layout == 2) {
        c->m_00 = 0x80;
        c->m_02 = 0x80;
    } else if (!b->m_320) {
        c->m_00 = 0x100;
        c->m_02 = 50;
    } else {
        c->m_00 = 0x80;
        c->m_02 = 50;
    }
    if (c->m_28 == 0x1000) {
        c->m_2C = now;
        if (++c->m_24 >= 12) {
            c->m_24 = 11;
        }
        {
            short *q = D_800C8BAC + c->m_24;

            c->m_30 = *q;
        }
    }
    t = ((now - c->m_2C) << 12) / c->m_30;
    c->m_28 = t;
    {
        int lim;

        if (t >= 0) {
            lim = 0x1000;
            if (t <= 0x1000) {
                lim = t;
            }
        } else {
            lim = 0;
        }
        c->m_28 = lim;
    }
    a = -1;
    n = -1;
    switch (c->m_24) {
    case 0:
        c->m_1E[0] = 0xFF;
        c->m_1E[1] = 0xFF;
        c->m_1E[2] = 0xFF;
        c->m_1E[3] = 0xFF;
        c->m_1E[4] = 0xFF;
        c->m_1E[5] = 0xFF;
        c->m_18[0] = 0;
        c->m_18[1] = 0;
        c->m_18[2] = 0;
        c->m_18[3] = 0;
        c->m_18[4] = 0;
        c->m_18[5] = 0;
        v = c->m_28;
        c->m_08 = (u32)(v * 75) >> 11;
        c->m_0A = (u32)(v * 25) >> 11;
        break;
    case 2:
        c->m_18[0] = 1;
        c->m_1E[0] = c->m_28 * 255 >> 12;
        if (!c->m_28) {
            a = 0x42;
            n = 0x25;
        }
        break;
    case 4:
        c->m_18[1] = 1;
        c->m_1E[1] = c->m_28 * 255 >> 12;
        if (!c->m_28) {
            a = 0x42;
            n = 0x26;
        }
        break;
    case 6:
        c->m_18[2] = 1;
        c->m_1E[2] = c->m_28 * 255 >> 12;
        if (!c->m_28) {
            a = 0x42;
            n = 0x27;
        }
        break;
    case 8:
        c->m_18[5] = c->m_18[4] = c->m_18[3] = 2;
        {
            int l = c->m_28 * 255 >> 12;

            c->m_1E[0] = c->m_1E[1] = c->m_1E[2] = ~l;
            c->m_1E[3] = c->m_1E[4] = c->m_1E[5] = l;
        }
        if (!c->m_28) {
            a = 0x43;
            n = 0x28;
        }
        break;
    case 10:
        v = 0x1000;
        v -= c->m_28;
        c->m_08 = (u32)(v * 75) >> 11;
        c->m_0A = (u32)(v * 25) >> 11;
        break;
    }
    SfxPlay(a, 127);
    SfxPlay(n, 127);
    c->m_04 = c->m_00 - c->m_08 / 2;
    c->m_06 = c->m_02 - c->m_0A / 2;
}

extern u8 D_800C885C; // the image's mode
extern u8 D_800C885D; // and level
// The players' colours. Two of them: declared with its size, an 8-byte object, the box's index
// load goes before the table's address (group D52, its last two instructions)
extern u32 D_800C8BC4[2];
struct Opts58 {
    u8 m_00[0x16A0];
    int m_16A0;
};
extern Opts58 *gGameStatePtr;
extern "C" {
int func_80077BE4_58(int img, int a, int x, int y) asm("func_80077BE4"); // returns int (chunk_51)
void func_80085C28(Set58 *o);
}

// A draw area packet for a rectangle, in the buffer being drawn
#define SET_AREA58(p, x, y, w, h) \
    { \
        int bank; \
\
        (p)[0] = 0x02000000; \
        bank = gDrawBuffer << 8; \
        (p)[1] = 0xE3000000 | ((((y) + bank) & 0x3FF) << 10) | ((x) & 0x3FF); \
        (p)[2] = 0xE4000000 | ((((y) + (h) + bank) & 0x3FF) << 10) | (((x) + (w)) & 0x3FF); \
    }

// The same through a struct: stores to a structure's fields can't reach a scalar global, so
// GCSE takes gPacketNext's later reads for the loaded value (as copies)
struct Area58 {
    u_long m_00, m_04, m_08;
};
#define SET_AREA58S(p, x, y, w, h) \
    { \
        int bank; \
\
        (p)->m_00 = 0x02000000; \
        bank = gDrawBuffer << 8; \
        (p)->m_04 = 0xE3000000 | ((((y) + bank) & 0x3FF) << 10) | ((x) & 0x3FF); \
        (p)->m_08 = 0xE4000000 | ((((y) + (h) + bank) & 0x3FF) << 10) | (((x) + (w)) & 0x3FF); \
    }
// The start lights drawn: the draw area, the six lights' images and their shades, a grey bar, the
// box's outline and the box in the player's colour, then drawing kept to the box. Matched in group
// D52 (22 aligned before): the outline's and the side's links with a scratch output, the grey
// bar's x + 1 and y - 20 in locals, its stores in order, and the colour table declared with its
// size. gPacketNext through a one-field struct alias for the middle packets: GCC takes a plain scalar
// global for one the packets' stores can't reach and keeps it in a register, the original reloads
// it before each link. The two draw areas read the plain global for their links and steps: their
// stores (a struct's fields, or offsets off the pointer) can't reach it, and GCSE turns the reads
// into the copies of the packet pointer the original links and steps through. The images read
// as an array field for the base-first address.
struct Img58x {
    u8 pad[0xC];
    int m_img[3]; // m_0C, m_10, m_14
};
struct PN58 {
    u8 *m_next;
};
extern PN58 gPN58 asm("gPacketNext");
// ui.h's link with a third, unused scratch output (no instruction): the original's links of the
// outline and the box have their two temporaries one register up from the lowest free ones (its
// $a2/$a0 and $a1/$a0 for our $a0/$v1), as if one more value were live across the asm; the unused
// output takes that register (group D52, 22 to 10 aligned with the side's link too, which no
// longer needs it once the colour table has its size)
#define ADD_PRIM58(ot, p) \
    do { \
        u_long _l, _p, _x; \
        __asm__ volatile("lwl %0, 2(%3)\n\tsll %1, %4, 8\n\tswl %0, 2(%4)\n\tswl %1, 2(%3)" \
                         : "=&r"(_l), "=&r"(_p), "=&r"(_x) \
                         : "r"(ot), "r"(p)); \
    } while (0)
#define ADD_PRIM58_E(ot, p) \
    ({ \
        u_long _l, _p, _x; \
        __asm__ volatile("lwl %0, 2(%3)\n\tsll %1, %4, 8\n\tswl %0, 2(%4)\n\tswl %1, 2(%3)" \
                         : "=&r"(_l), "=&r"(_p), "=&r"(_x) \
                         : "r"(ot), "r"(p)); \
    })
void func_80085C28(Set58 *o) {
    if (o->m_24 != 11) {
        RECT r;
        u_long *p;

        ScreenGetRect(gScreen, &r);
        // h first: the original loads it before w (group D46, 54 to 50 aligned)
        r.h--;
        r.w--;
        {
            // The first area's packet pointer a local of its own (group D46, 60 to 54 aligned):
            // one function-wide p took $t2 in every section, the original's is in $a2, loaded
            // after the rectangle's fields
            u_long *pa = (u_long *)gPacketNext;

            SET_AREA58S((Area58 *)pa, r.x, r.y, r.w, r.h);
            // The global passed as is: a memory operand of the asm, which reload copies into
            // $t3 from the packet's $a2 (inheritance), as the original's link copy; the step then
            // gets its own copy, as the original's. ADD_PRIM_E, not ADD_PRIM: the do's loop note
            // makes gOt's load a barrier, the copy and the table's add then tie in sched2 and the
            // copy (later) goes after the add, a nop in the load's slot. Without the note the add
            // outranks the copy, which fills the slot (group D37, 61 to 60 aligned, 459 built: the
            // last area still has its copy after the add, see the notes).
            ADD_PRIM_E(gOt + 1, gPacketNext);
            D_800C885C = 5;
            gPacketNext += 12;
        }
        D_800C885D = o->m_1E[3];
        func_80077BE4_58(((Img58x *)o)->m_img[o->m_18[3]], 0x10, o->m_00 - 0x20, o->m_02 - 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[4];
        func_80077BE4_58(((Img58x *)o)->m_img[o->m_18[4]], 0x10, o->m_00, o->m_02 - 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[5];
        func_80077BE4_58(((Img58x *)o)->m_img[o->m_18[5]], 0x10, o->m_00 + 0x20, o->m_02 - 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[3];
        func_80077BE4_58(o->m_0C, 0x10, o->m_00 - 0x20, o->m_02 - 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[4];
        func_80077BE4_58(o->m_0C, 0x10, o->m_00, o->m_02 - 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[5];
        func_80077BE4_58(o->m_0C, 0x10, o->m_00 + 0x20, o->m_02 - 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[0];
        func_80077BE4_58(((Img58x *)o)->m_img[o->m_18[0]], 0x210, o->m_00 - 0x20, o->m_02 + 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[1];
        func_80077BE4_58(((Img58x *)o)->m_img[o->m_18[1]], 0x210, o->m_00, o->m_02 + 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[2];
        func_80077BE4_58(((Img58x *)o)->m_img[o->m_18[2]], 0x210, o->m_00 + 0x20, o->m_02 + 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[0];
        func_80077BE4_58(o->m_0C, 0x210, o->m_00 - 0x20, o->m_02 + 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[1];
        func_80077BE4_58(o->m_0C, 0x210, o->m_00, o->m_02 + 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[2];
        func_80077BE4_58(o->m_0C, 0x210, o->m_00 + 0x20, o->m_02 + 1);

        // A grey bar over the lights
        {
            int x = o->m_04;
            int w = o->m_08;
            int y = o->m_02;
            // The first point's x + 1 and y - 20 in locals (group D52): computed first, then the
            // mask and the shift, as the original's (written in the expressions, sched2's tie put
            // the mask before y - 20)
            int x1 = x + 1;
            int y1 = y - 20;
            u_long a, b, c, d;

            a = (x1 & 0xFFFF) | (y1 << 16);
            b = ((x + w - 1) & 0xFFFF) | (y1 << 16);
            c = (x1 & 0xFFFF) | ((y - 16) << 16);
            d = ((x + w - 1) & 0xFFFF) | ((y - 16) << 16);
            // A block local (group D49): the original's $a3, loaded after the fields; with the
            // function's p the pointer was $t2 here and in every later section
            u_long *pg = (u_long *)gPN58.m_next;

            pg[0] = 0x05000000;
            pg[1] = 0x28404040;
            pg[2] = a;
            pg[3] = b;
            pg[4] = c;
            pg[5] = d;
        }
        // ADD_PRIM_E, and the outline's step without its `do` (group D52, 10 to 4 aligned: the
        // outline's constants before its pointer copy and step, as the original's)
        ADD_PRIM_E(gOt + 1, gPN58.m_next);

        // The box's outline: three sides as a polyline, then the fourth
        {
            u_long *q;

            p = (u_long *)gPN58.m_next;
            q = p + 6;
            gPN58.m_next = (u8 *)q;
            p[6] = 0x06000000;
            q[6] = 0x55555555;
            q[1] = 0x4CFFFFFF;
            q[2] = (u16)o->m_04 | (o->m_06 << 16);
            q[3] = ((o->m_04 + o->m_08) & 0xFFFF) | (o->m_06 << 16);
            q[4] = ((o->m_04 + o->m_08) & 0xFFFF) | ((o->m_06 + o->m_0A) << 16);
            q[5] = (u16)o->m_04 | ((o->m_06 + o->m_0A) << 16);
        }
        // A statement expression, and the last area's link too, without the step's `do` (group
        // D49: the last area's copy in the gOt load's delay slot); with the scratch output (D52)
        ADD_PRIM58_E(gOt + 1, gPN58.m_next);
        {
            u_long *q;

            p = (u_long *)gPN58.m_next;
            q = p + 7;
            gPN58.m_next = (u8 *)q;
            p[7] = 0x03000000;
            q[1] = 0x40FFFFFF;
            q[2] = (u16)o->m_04 | ((o->m_06 + o->m_0A) << 16);
            q[3] = (u16)o->m_04 | (o->m_06 << 16);
        }
        ADD_PRIM_E(gOt + 1, gPN58.m_next);

        // The box, in the player's colour
        {
            // Its pointer a local of its own as well (group D46, 50 to 42 aligned)
            u_long *pb = (u_long *)gPN58.m_next;

            pb[4] = 0x05000000;
            pb += 4;
            gPN58.m_next = (u8 *)pb;
            pb[1] = D_800C8BC4[gGameStatePtr->m_16A0] | 0x28000000;
            pb[2] = (u16)o->m_04 | (o->m_06 << 16);
            pb[3] = ((o->m_04 + o->m_08) & 0xFFFF) | (o->m_06 << 16);
            pb[4] = (u16)o->m_04 | ((o->m_06 + o->m_0A) << 16);
            pb[5] = ((o->m_04 + o->m_08) & 0xFFFF) | ((o->m_06 + o->m_0A) << 16);
            ADD_PRIM58(gOt + 1, gPN58.m_next); // with the scratch output (D52)
        }

        // Drawing kept to the box
        {
            u_long *q;

            p = (u_long *)gPN58.m_next;
            q = p + 6;
            p[6] = 0x02000000;
            gPacketNext = (u8 *)q;
            {
                int bank = gDrawBuffer << 8;

                q[1] = 0xE3000000 | (((o->m_06 + bank) & 0x3FF) << 10) | (o->m_04 & 0x3FF);
                q[2] = 0xE4000000 | (((o->m_06 + o->m_0A + bank) & 0x3FF) << 10) |
                       ((o->m_04 + o->m_08) & 0x3FF);
            }
            ADD_PRIM_E(gOt + 1, gPacketNext);
            gPacketNext += 12;
        }
    }
}

void func_80086350(Mr3Pic *c, SVECTOR *v) {
    c->m_40 = *v;
    c->m_0C = *v;
    c->m_48 = *v;
    c->m_58 = 0x1000;
}

void func_800863CC(Mr3Pic *c, SVECTOR *v, int a) {
    c->m_40 = c->m_0C;
    c->m_48 = *v;
    c->m_50 = gTimerRunTime;
    c->m_54 = a;
    c->m_58 = 0;
}

/* The camera moved along: both pairs interpolated by the time elapsed. The
 * second pair's last three products are in their stores (the original's
 * multiplies there come after the first stores; a permuter hint). */
void func_80086424(Mr3Pic *c) {
    int t = gTimerRunTime - c->m_50;
    int n;
    int r = 0;
    int f;
    int d0, d1, d2, d3, d4;

    if (t >= 0) {
        n = c->m_54;
        if (n < t) {
            r = n;
        } else {
            r = t;
        }
    } else {
        n = c->m_54;
    }
    f = (r << 12) / n;
    d0 = (c->m_48.vx - c->m_40.vx) * (short)f;
    d1 = (c->m_48.vy - c->m_40.vy) * (short)f;
    d2 = (c->m_48.vz - c->m_40.vz) * (short)f;
    d3 = (c->m_48.pad - c->m_40.pad) * (short)f;
    d4 = (c->m_24.vx - c->m_1C.vx) * (short)f;
    c->m_58 = f;
    c->m_0C.vx = c->m_40.vx + (d0 >> 12);
    c->m_0C.vy = c->m_40.vy + (d1 >> 12);
    c->m_0C.vz = c->m_40.vz + (d2 >> 12);
    c->m_0C.pad = c->m_40.pad + (d3 >> 12);
    c->m_14.vx = c->m_1C.vx + (d4 >> 12);
    c->m_14.vy = c->m_1C.vy + ((c->m_24.vy - c->m_1C.vy) * (short)f >> 12);
    c->m_14.vz = c->m_1C.vz + ((c->m_24.vz - c->m_1C.vz) * (short)f >> 12);
    c->m_14.pad = c->m_1C.pad + ((c->m_24.pad - c->m_1C.pad) * (short)f >> 12);
}

// A model's faces (0x1C bytes): their points' indices, colour and flags
struct Face58 {
    u32 m_00; // points 0 and 1
    u32 m_04; // points 2 and 3
    u32 m_08; // the colour
    u8 m_0C[0xC];
    u32 m_18; // bits 27-28: 2 for a triangle; bit 4: semi-transparent
};
struct Mesh58 {
    short m_00; // the faces
    short m_02;
    short m_04; // the points
    u8 m_06[0x12];
    SVECTOR *m_18;
    Face58 *m_1C;
};
struct Model58 {
    u8 m_00[4];
    Mesh58 *m_04;
};
// A flat model shown on the screen, and its two lines of text (0x5C bytes,
// chunk_32's Cam32)
extern "C" {}

// The identity, in the order the original stores it (each row's diagonal and translation
// first, then the other two from the right; group D43, 56 to 48 aligned)
static inline void Ident58(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->t[0] = 0;
    m->m[0][2] = 0;
    m->m[0][1] = 0;
    m->m[1][1] = 0x1000;
    m->t[1] = 0;
    m->m[1][2] = 0;
    m->m[1][0] = 0;
    m->m[2][2] = 0x1000;
    m->t[2] = 0;
    m->m[2][1] = 0;
    m->m[2][0] = 0;
}

#define GTE_RTV0TR58() __asm__ volatile("nop\n\tnop\n\t.word 0x4A480012")

/* A model drawn flat, scaled to its box on the screen: its points turned
 * into the scratchpad, its faces into flat triangles and quads, then its
 * two lines of text. Matched in group D47 (the text's fields read in the original's order); 6
 * aligned in group D45 (m_04 and m_06 read into the points' mx and my, the scales' stores
 * without the do and before the translation, the scales pinned), 31 in group D43 (the
 * identity's store order, the translation's three moves, ADD_PRIM_E and the faces' count
 * pinned), 56 in group D29 (one scratchpad pointer d for both loops). */
extern "C" void func_800865B4(Mr3Pic *o) {
    // A workaround (group D45): the scales pinned to the original's $a2 and $a1 (local alloc
    // gives ty, ranked above both, $a1; 18 to 6 aligned)
    register int sx asm("$6") = (o->m_0C.vz << 12) / o->m_08;
    register int sy asm("$5") = (o->m_0C.pad << 12) / o->m_0A;
    // The point's two GTE results' variables, as the original's (its $a3 and $t3): set twice,
    // the loads aren't raised by sched1 and stay with the scales (group D45)
    int mx = o->m_04;
    int ox = sx * mx;
    int my = o->m_06;
    int oy = sy * my;
    int bx = gScreen->m_left;
    int by = gScreen->m_top;
    Mesh58 *s = ((Model58 *)o->m_00)->m_04;
    MATRIX m;
    int x, y, tx, ty;
    u32 *d;

    Ident58(&m);
    m.m[2][2] = 0;
    x = o->m_0C.vx + bx;
    y = o->m_0C.vy + by;
    m.m[0][0] = sx;
    m.m[1][1] = sy;
    tx = x - (ox >> 12);
    ty = y - (oy >> 12);
    GTE_SET_ROT_VA(&m);
    // Three moves, as the original's (its 0's move between the second and third)
    GTE_CTC2(tx, 5);
    GTE_CTC2(ty, 6);
    GTE_CTC2(0, 7);
    {
        SVECTOR *v = s->m_18;
        // A workaround (group D19): the count pinned to $t4, the original's (84 to 62 aligned with
        // the faces' base pinned, which d now replaces).
        d = (u32 *)0x1F800000;
        register int n asm("$12") = s->m_04;

        do {
            GTE_LWC2(0, 0, v);
            GTE_LWC2(1, 4, v);
            GTE_RTV0TR58();
            GTE_MFC2(mx, 25);
            GTE_MFC2(my, 26);
            v++;
            *d++ = (my << 16) + (mx & 0xFFFF);
        } while (--n);
    }
    {
        d = (u32 *)0x1F800000; // the points' pointer again: the original's $t0 (group D29)
        u_long *ot = gOt;
        u_long *p = (u_long *)gPacketNext;
        Face58 *f = s->m_1C;
        // A workaround (group D43): the faces' count pinned to $t4 as well, the original's
        // (39 to 31 aligned)
        register int n asm("$12") = s->m_00;
        int len = gOtBuffer->m_len;

        do {
            u32 fl = f->m_18;
            u32 a = f->m_00;
            u32 b = f->m_04;
            int t = (fl >> 3) & 2;

            if ((fl & 0x18000000) == 0x10000000) {
                p[0] = 0x4000000;
                p[1] = f->m_08;
                ((u8 *)p)[7] = t | 0x20;
                p[2] = d[a & 0xFFFF];
                p[3] = d[a >> 16];
                p[4] = d[b & 0xFFFF];
                int z = 0 < len - 5 ? 0 : len - 6;
                ADD_PRIM_E(ot + z, p);
                p += 5;
            } else {
                p[0] = 0x5000000;
                p[1] = f->m_08;
                ((u8 *)p)[7] = t | 0x28;
                p[2] = d[a & 0xFFFF];
                p[3] = d[a >> 16];
                p[5] = d[b & 0xFFFF];
                p[4] = d[b >> 16];
                int z = 0 < len - 5 ? 0 : len - 6;
                ADD_PRIM_E(ot + z, p);
                p += 6;
            }
            f++;
        } while (--n);
        // The links as statement expressions (ADD_PRIM's do counts as a loop for the
        // allocator), and the two stores before the last: group D43, 48 to 39 aligned
        p[0] = 0x1000000;
        p[1] = 0xE1000200;
        ADD_PRIM_E(ot, p);
        p += 2;
        gPacketNext = (u8 *)p;
    }
    {
        // The fields read in this order, as the original's registers (vx $a0, left $a2, vy $v0,
        // top $a1; group D47)
        int l = gScreen->m_left;
        int a = o->m_14.vx;
        int t = gScreen->m_top;
        int b = o->m_14.vy;
        x = a + l;
        y = b + t;
    }
    if (gFontMode != 8 || gFontGrey != 0) {
        gFontMode = 8;
        gFontGrey = 0;
        FontSetColour();
    }
    if (gFontColour != 0x808080) {
        gFontColour = 0x808080;
        FontSetColour();
    }
    gFontFlags = 16;
    FontDraw((Font *)o->m_38, o->m_30, x, y, 0);
    gFontFlags = 0;
    {
        // left read before the call: sched1 then places gScreen's load between m_3C's and
        // m_34's, as the original (group D47)
        int l = gScreen->m_left;
        FontDraw((Font *)o->m_3C, o->m_34, o->m_14.vz + l + o->m_2C, o->m_14.pad + gScreen->m_top,
                 0);
    }
}

void func_800869E4(void) {
    int *w = &D_800CBD30_58;

    D_800CBD30_58 = 0;
    D_800CBD34 = 0;
    w[2] = -1;
    D_800CBD3C_58 = 0;
    w[4] = -1;
    D_800CBD44 = 0;
    DashboardInit((Dashboard *)&gDashboardSmall, (DashboardDef *)&gDashboardDefSmall);
}

/* The distances' shifts and the other tables, this file's .data (0x800C8B58), under second names (the
 * functions read them through the declarations above) */
int D_800C8B58_tab[7] __asm__("D_800C8B58") = {0, 15, 14, 14, 15, 0, 0};
int D_800C8B74_tab[7] __asm__("D_800C8B74") = {0x0,      0x730000, 0xC00000, 0x730000,
                                               0x730000, 0x0,      0x0};
int D_800C8B90_tab[7] __asm__("D_800C8B90") = {0x0, 0xC0, 0xC0, 0xC0, 0x8C, 0x0, 0x0};
short D_800C8BAC_tab[12] __asm__("D_800C8BAC") = {250, 1000, 150, 1000, 150, 1000,
                                                  150, 1000, 150, 1000, 250, 250};
u32 D_800C8BC4_tab[18] __asm__("D_800C8BC4") = {
    0x0,      0xD19D69, 0x0, 0x0, 0xFF8000, 0xFCAF7A, 0xB0A8A0, 0xC4AD8B, 0xCA8233,
    0xBE844D, 0xBE844D, 0x0, 0x0, 0xC8975D, 0xF3C5A2, 0xB1A1A1, 0xB88048, 0xBE844D};

/* This file's .sbss (0x800CBCE0-0x800CBDC0), under names of their own so the
 * order is theirs (docs/data_map.md, ".bss"): the dashboard (its fields from
 * m_bar on are what the functions read as gDashboardBar to gDashboardShift),
 * then on 8 the race panel's six settings words that the static initializer
 * sets, the gauge's ends, the race panel's list, on 8 the four fonts, the five
 * map markers, and the word chunk_29's script binds next to the list (with a
 * word nothing reads after it). */
struct Set57 {
    int m_00, m_04;
    int m_08; // -1
    Scr57 *m_0C;
    int m_10; // -1
    int m_14;
};
extern "C" {
Dashboard gDashboard_def asm("gDashboard");
Set57 D_800CBD30_def asm("D_800CBD30");
short D_800CBD48_def[4] asm("D_800CBD48"); // the gauge's ends: x, x, y, y
void *D_800CBD50_def asm("D_800CBD50");    // a List56 (chunk_56)
int D_800CBD58_def[4] asm("D_800CBD58");   // the fonts
Mark57 D_800CBD68_def[5] asm("D_800CBD68");
int D_800CBDB8_def asm("D_800CBDB8");
int D_800CBDBC;
}
__asm__(".globl gDashboardBar, gDashboardGear, gDashboardWarn, gDashboardShift, D_800CBD34, "
        "D_800CBD3C, D_800CBD40, D_800CBD44, D_800CBD4A, D_800CBD4C, D_800CBD4E, D_800CBD5C, "
        "D_800CBD60, D_800CBD64");
SECOND_NAME("gDashboardBar", "gDashboard + 0x44");
SECOND_NAME("gDashboardGear", "gDashboard + 0x46");
SECOND_NAME("gDashboardWarn", "gDashboard + 0x48");
SECOND_NAME("gDashboardShift", "gDashboard + 0x49");
SECOND_NAME("D_800CBD34", "D_800CBD30 + 4");
SECOND_NAME("D_800CBD3C", "D_800CBD30 + 0xC");
SECOND_NAME("D_800CBD40", "D_800CBD30 + 0x10");
SECOND_NAME("D_800CBD44", "D_800CBD30 + 0x14");
SECOND_NAME("D_800CBD4A", "D_800CBD48 + 2");
SECOND_NAME("D_800CBD4C", "D_800CBD48 + 4");
SECOND_NAME("D_800CBD4E", "D_800CBD48 + 6");
SECOND_NAME("D_800CBD5C", "D_800CBD58 + 4");
SECOND_NAME("D_800CBD60", "D_800CBD58 + 8");
SECOND_NAME("D_800CBD64", "D_800CBD58 + 0xC");
