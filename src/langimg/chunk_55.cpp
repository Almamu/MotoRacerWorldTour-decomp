#include "common.h"
#include "match.h"

// A map: keys, values, how many
struct Map55 {
    int *m_00;
    int *m_04;
    int m_08;
};

// An entry: two bytes and a value
struct Pair55 {
    s8 m_00;
    s8 m_01;
    short m_02;
};

struct Tab55 {
    u8 m_00[8];
    u16 m_08; // how many
    u8 m_0A[0xE];
    Pair55 m_18[1];
};

struct Spr55 {
    u8 m_00[7];
    u8 m_07;
    u8 m_08[2];
    u16 m_0A;
};

// A font: its glyphs' first and count, spacing, a space's width
struct Glyph55 {
    u8 m_00;
    u8 m_01;
    u8 m_02; // its width
    u8 m_03;
};
struct Font55 {
    u8 m_00;
    u8 m_01; // how many
    u8 m_02; // the first
    u8 m_03;
    s8 m_04; // the spacing
    u8 m_05;
    u8 m_06; // a space's width
    u8 m_07; // the kerning: a table after the glyphs, or chunk_56's pairs
    u16 m_08;
    u16 m_0A;
    u8 m_0C[8];
    u16 m_14; // its palette
    u16 m_16; // its texture page
    Glyph55 m_18[1];
};
// An icon's image: its corners in its page, and the page
struct Img55 {
    u8 m_00, m_01;
    u16 m_02;
    u8 m_04, m_05;
    u16 m_06;
    u8 m_08, m_09;
};
// A word stored anywhere
struct UInt55 {
    u32 v;
} __attribute__((packed));
// An icon: its left and right
struct Icon55 {
    u8 m_00;
    u8 m_01[3];
    u8 m_04;
};

extern Icon55 *D_800CC030[];
extern int D_800C89E0; // the spacing, or -1 for the font's
extern void ***D_800C8D8C;
extern u8 D_800C89D4;
extern u8 D_800C89D5;
extern int D_800C89D8;
extern int D_800C89DC;
extern int D_800C89D0;
extern int D_800C89EC;
extern int D_800C89F0;
extern int D_800CBC98;
extern short D_800C89E4; // the palette, or -1 for the font's
extern u32 *D_800C8C70;  // the next free GPU packet
extern u32 *D_800CBDC0;  // the ordering table

// ui.h's ADD_PRIM: links packet p in at ordering table entry ot (lwl/swl on the links' 3 bytes)
#define ADD_PRIM55(ot, p) \
    do { \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    } while (0)
extern short D_800CBCD8;
extern short D_800CBCDA;
extern short D_800CBCDC;
extern short D_800CBCDE;

extern "C" {
int func_8007F948(void *font, void *t, int x, int y);
int func_80081270(Map55 *m, int k);
int func_800812C4(Map55 *m);
void func_8007F294(void);
void func_8007F2AC(Spr55 *p, u16 a, u16 b);
int func_8007F2C8(Tab55 *t, u8 a, u8 b);
int func_8007F33C(Font55 *f, u8 *s);
void func_80080040(Font55 *f, u8 *s, int x, int y, short *r);
int func_8007F5E8(Font55 *f, u8 *s, u32 *size, short *first);
int func_80081330(void *t, int a, int b);
void func_80080678(void);
int func_80080F30(void *font, void *t, int x, int y);
int func_800806D4(Font55 *f, u8 *t, int x, int y, int n, s8 *a, int *b);
int func_800803C4(Font55 *f, u8 *s);
int func_800804B8(s8 c);
int func_80080598(s8 c);
void func_80080F8C(void);
Map55 *func_8008106C(Map55 *m);
void func_8008107C(Map55 *m, int f);
void func_800810C0(Map55 *m);
void func_80081154(Map55 *m, int n);
int func_800811C4(Map55 *m, int k, int v);
void func_8008123C(Map55 *m, int i);
}

void func_8007F294(void) {
    D_800CBC98++;
}

void func_8007F2AC(Spr55 *p, u16 a, u16 b) {
    if (p) {
        p->m_07 = a;
        p->m_0A = b;
    }
}

/* The value of the pair (a, b), or 0. */
int func_8007F2C8(Tab55 *t, u8 a, u8 b) {
    int i;
    Pair55 *e = t->m_18;

    for (i = 0; i < t->m_08; i++) {
        if (e[i].m_00 == a && e[i].m_01 == b) {
            return e[i].m_02;
        }
    }
    return 0;
}

/* A string's width with its kerning, up to the end of its line. */
// Walked through a copy of the string, so the string isn't kept in $a1 and the previous
// character takes $a3, as the original; the space's glyph width read from the font as a byte,
// and the glyph's spacing as in func_8007F5E8 (see there).
int func_8007F33C(Font55 *f, u8 *s) {
    u8 prev = 0;
    int w = 0;
    int c;
    u8 *p = s;

    while ((c = *p++) != 0) {
        switch (c) {
        case '\n':
            return w;
        case '\t':
            w += f->m_06 * 2;
            break;
        case ' ':
            if (f->m_02 <= ' ') {
                u8 g = ((u8 *)f)[(c - f->m_02) * 4 + 0x1A];

                w += g + (D_800C89E0 == -1 ? f->m_04 : D_800C89E0);
            } else {
                w += f->m_06;
            }
            break;
        default: {
            u8 i = c - f->m_02;

            if (i < f->m_01) {
                Glyph55 *g;

                if (f->m_08) {
                    if (f->m_07) {
                        int base = ((f->m_01 * f->m_01) & ~3) + 4;

                        if (prev) {
                            s8 *kt = (s8 *)f->m_18;

                            w += kt[prev - f->m_02 + f->m_01 * i];
                        }
                        g = (Glyph55 *)((u8 *)&f->m_18[i] + base);
                    } else {
                        if (prev) {
                            w += func_8007F2C8((Tab55 *)f, prev, c);
                        }
                        g = &f->m_18[i] + f->m_08;
                    }
                } else {
                    if (f->m_0A != 0xFFFF && prev) {
                        int k = func_80081330((*D_800C8D8C)[f->m_07], prev, c);

                        if (k) {
                            w += (short)(k * f->m_00) / f->m_0A;
                        }
                    }
                    g = &f->m_18[i];
                }
                w += g->m_02 + (!(D_800C89E0 != -1) ? f->m_04 : D_800C89E0);
            }
            prev = c;
        }
        }
    }
    return w;
}

/* A text's size, every line: its widest line's width in the top half and its
 * height in the bottom, and the first line's width. */
// Walked through a copy of the string (it isn't kept in $a1 then, so the previous character goes
// to $t0, not $a1), and the glyph's spacing as `!(D_800C89E0 != -1) ? f->m_04 : D_800C89E0`: with `!=`
// and the arms the other way round (or `==`), the branch's slot stays empty and the arm after
// it ends in a jump; this way reorg fills the slot from the other arm, as the original does.
int func_8007F5E8(Font55 *f, u8 *s, u32 *size, short *first) {
    u8 prev = 0;
    u16 w = 0;
    u16 h = 0;
    u16 max = 0;
    int c;
    u8 *p = s;

    if (first) {
        *first = 0;
    }
    while ((c = *p++) != 0) {
        switch (c) {
        case '\n':
            h += f->m_00 + (s8)f->m_05;
            if (first && !*first) {
                *first = w;
            }
            if (max < w) {
                max = w;
            }
            w = 0;
            break;
        case '\t':
            w += f->m_06 * 2;
            break;
        case ' ':
            if (f->m_02 <= ' ') {
                int g = ((u8 *)f)[(c - f->m_02) * 4 + 0x1A];

                w += g + (D_800C89E0 == -1 ? f->m_04 : D_800C89E0);
            } else {
                w += f->m_06;
            }
            break;
        default: {
            u8 i = c - f->m_02;

            if (i < f->m_01) {
                Glyph55 *g;

                if (f->m_08) {
                    if (f->m_07) {
                        int base = ((f->m_01 * f->m_01) & ~3) + 4;

                        if (prev) {
                            s8 *kt = (s8 *)f->m_18;

                            w += kt[prev - f->m_02 + f->m_01 * i];
                        }
                        g = (Glyph55 *)((u8 *)&f->m_18[i] + base);
                    } else {
                        if (prev) {
                            w += func_8007F2C8((Tab55 *)f, prev, c);
                        }
                        g = &f->m_18[i] + f->m_08;
                    }
                } else {
                    if (f->m_0A != 0xFFFF && prev) {
                        int k = func_80081330((*D_800C8D8C)[f->m_07], prev, c);

                        if (k) {
                            w += (short)(k * f->m_00) / f->m_0A;
                        }
                    }
                    g = &f->m_18[i];
                }
                w += g->m_02 + (!(D_800C89E0 != -1) ? f->m_04 : D_800C89E0);
            }
            prev = c;
        }
        }
    }
    h += f->m_00;
    if (first && !*first) {
        *first = w;
    }
    if (max < w) {
        max = w;
    }
    *size = max << 16 | h;
    return 1;
}

#ifdef NON_MATCHING
// 342 off, 117 aligned since group 4z's greedy sweep (four `do`s, a split, three swaps), from 169.
// In the original's shape (the OT's base read before the spacing and `ot + 1` taken in each
// ADD_PRIM55, so GCC computes it once before the loop; the kerning table through a local, the
// switches on an unsigned value for their tests of 1, 0 and 2). Left: the saved registers (the
// original's `ot + 1` goes to the stack and the line's width gets $fp; here the reverse, and
// the position, the string and the colour take other ones), 351 off.
/* A text drawn at x, y with kerning, line by line: aligned by D_800C89D0's flags (measured
 * first), a sprite each glyph; its place and size to D_800CBCD8..D_800CBCDE, its size returned
 * (width in the low half). */
int func_8007F948(void *font, void *t, int x, int y) {
    Font55 *f = (Font55 *)font;
    u8 *s;
    int cy, w, h, x0, y0, maxw, maxh, lh, pal, flags, mode, spc;
    int sp, col, cx;
    u8 prev;
    int lw;
    short first;
    u32 size;
    u32 *p, *ot;
    int c;

    prev = 0;
    lw = 0;
    maxw = 0;
    maxh = 0;
    first = 0;
    pal = (D_800C89E4 != -1 ? D_800C89E4 : f->m_14) << 16;
    col = D_800C89DC;
    flags = D_800C89D0;
    mode = D_800C89D4;
    sp = D_800C89E0;
    s = (u8 *)t;
    if (!flags) {
        cx = x;
        cy = y;
    } else {
        func_8007F5E8(f, s, &size, &first);
        cy = y;
        w = size >> 16;
        h = size & 0xFFFF;
        switch ((u32)(flags & 0xF)) {
        case 0:
            cx = x;
            break;
        case 1:
            cx = x + (w >> 1) - (first >> 1);
            break;
        case 2:
            cx = x + (w - first);
            break;
        }
        if (flags & 0x30) {
            int d = w;

            if (flags & 0x10) {
                d >>= 1;
            }
            cx -= d;
        }
        if (flags & 0x300) {
            int d = h;

            if (flags & 0x100) {
                d >>= 1;
            }
            cy = y - d;
        }
    }
    do {
        p = D_800C8C70;
    } while (0);
    x0 = cx;
    lh = f->m_00 + (s8)f->m_05;
    y0 = cy;
    ot = D_800CBDC0;
    if (sp != -1) {
        do {
            spc = sp;
        } while (0);
    } else {
        spc = f->m_04;
    }
    while ((c = *s++) != 0) {
        int adv;

        switch (c) {
        case '\n':
            cy += lh;
            switch ((u32)(flags & 0xF)) {
            case 0:
                cx = x;
                break;
            case 1:
                cx = x + ((w >> 1) - (func_8007F33C(f, s) >> 1));
                break;
            case 2:
                cx = x;
                cx += (w - func_8007F33C(f, s));
                break;
            }
            switch (flags & 0xF0) {
            case 0x10:
                cx -= w >> 1;
                break;
            case 0x20:
                cx -= w;
                break;
            }
            if (maxw < lw) {
                maxw = lw;
            }
            lw = 0;
            goto next;
        case '\t':
            adv = f->m_06 * 2;
            break;
        case ' ':
            if (f->m_02 <= ' ') {
                Glyph55 *g = &f->m_18[c - f->m_02];

                p[0] = 0x04000000;
                p[1] = col | 0x64000000;
                p[3] = *(u16 *)g | pal;
                p[2] = (cx & 0xFFFF) | cy << 16;
                p[4] = g->m_02 | f->m_00 << 16;
                ADD_PRIM55(ot + 1, p);
                p += 5;
                adv = g->m_02;
            } else {
                adv = f->m_06;
            }
            adv += spc;
            break;
        default: {
            u8 i = c - f->m_02;
            Glyph55 *g;

            if (i >= f->m_01) {
                goto next;
            }
            if (f->m_08) {
                if (f->m_07) {
                    int base = ((f->m_01 * f->m_01) & ~3) + 4;

                    if (prev) {
                        s8 *kt = (s8 *)f->m_18;

                        do {
                            cx += kt[prev - f->m_02 + f->m_01 * i];
                        } while (0);
                    }
                    g = (Glyph55 *)((u8 *)&f->m_18[i] + base);
                } else {
                    if (prev) {
                        cx += func_8007F2C8((Tab55 *)f, prev, c);
                    }
                    g = &f->m_18[i] + f->m_08;
                }
            } else {
                if (f->m_0A != 0xFFFF && prev) {
                    int k = func_80081330((*D_800C8D8C)[f->m_07], prev, c);

                    if (k) {
                        cx += k * f->m_00 / f->m_0A;
                    }
                }
                g = &f->m_18[i];
            }
            p[0] = 0x04000000;
            p[1] = col | 0x64000000;
            p[3] = *(u16 *)g | pal;
            p[4] = g->m_02 | f->m_00 << 16;
            do {
                p[2] = (cx & 0xFFFF) | cy << 16;
            } while (0);
            ADD_PRIM55(ot + 1, p);
            adv = g->m_02 + spc;
            p += 5;
            break;
        }
        }
        cx += adv;
        lw += adv;
    next:
        prev = c;
    }
    p[0] = 0x01000000;
    p[1] = (f->m_16 & 0x19F) | (mode & 3) << 5 | 0xE1000200;
    ADD_PRIM55(ot + 1, p);
    p += 2;
    if (!flags) {
        if (maxw < lw) {
            maxw = lw;
        }
        if (lh > 0) {
            maxh = lh;
        }
        w = maxw;
        h = maxh;
    }
    p[0] = 0x01000000;
    p[1] = (mode & 3) << 5 | 0xE1000200;
    ADD_PRIM55(D_800CBDC0 + 1, p);
    D_800C8C70 = p;
    D_800CBCD8 = x0;
    D_800CBCDA = y0;
    D_800C8C70 = p + 2;
    D_800CBCDC = w;
    D_800CBCDE = h;
    return w | h << 16;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_55", func_8007F948);
#endif

/* A text drawn at x, y (aligned by D_800C89D0's flags): a sprite each glyph,
 * code 1 and three bytes its colour, code 2 and a byte an icon; the box it
 * took to r. */
#ifdef NON_MATCHING
// 60 off, 57 aligned, 225 instructions as the original since group 4aa: the glyph width's `do`
// dropped (it made a block of its own, so the hy reload couldn't fill the load delay: one nop
// more and every later instruction one along), the size stored x0 first, the icon's bottom read
// before its top. Left: x0, space, ys and first take a rotation of $t5/$t7/$t9/$s0 (global
// alloc's order: space's `do` gives it more weight than the original's), the image block's
// stores and the 0xE1000200 constants scheduled after the halfwords.
// 141 off, 54 aligned since group 4z's greedy sweep (seven `do`s, a split, two swaps), from 70.
// Written in full; the loop as a goto (not one to GCC in the original: nothing hoisted, the test
// at the bottom). The string copied to a local past the font's test (the parameter then stays in
// $a1 and the copy is the original's `addu $s1, $a1`); the icon's four corner bytes read into
// locals first (the original's four loads before the sums, which takes $t0 from the packet) and
// `x += w + 1`; the spacing set from the font first and overridden after (its D_800C89E0 test
// last); the glyph's word an int (`sra`); the table's pointer set after the height's word: with
// these the last glyph and the height's word are spilled through $s7 as in the original (0x48
// frame). The last glyph set first and the height's word last: the height's word then takes $s7
// in global alloc (spilled by reload, so its slot comes second, 0x18) and the last glyph is left
// on the stack (0x10), as in the original. The spacing as the original's two loads: the font's
// and D_800C89E0 each in a local, then `sp = fs; if (e != -1) sp = e;`. Left (74 off, 70
// aligned): x0 and the space's width swap $t9 and $s0 (y << 16 takes $t9 for $t7), the loop's
// local registers, code 1's colour built in $t4 with `s += 3` in the jump's delay slot, and the
// 0xE1000200 constants loaded before the halfwords.
void func_80080040(Font55 *f, u8 *str, int x, int y, short *r) {
    int h;
    int x0;
    u8 *s;

    if (!f) {
        return;
    }
    h = f->m_00;
    s = str;
    if (s) {
        int flags = D_800C89D0;
        Glyph55 *gl;
        int hy, col, first, last, sp, pal, ys, space;
        u32 *ot;
        u32 *p;
        int c;
        int e;
        int fs;

        if (flags & 0x30) {
            int w = func_800803C4(f, s);

            if (flags & 0x10) {
                w >>= 1;
            }
            x -= w;
        }
        if (flags & 0x300) {
            int d = (flags & 0x100) ? h >> 1 : h;

            y -= d;
        }
        x0 = x;
        first = f->m_02;
        last = first + f->m_01 - 1;
        gl = f->m_18;
        col = D_800C89DC;
        hy = f->m_00 << 16;
        space = f->m_06;
        e = D_800C89E0;
        fs = f->m_04;
        ys = y << 16;
        pal = (D_800C89E4 != -1 ? D_800C89E4 : f->m_14) << 16;
        col |= 0x64000000;
        sp = fs;
        if (e != -1) {
            sp = e;
        }
        do {
            space += sp;
        } while (0);
        ot = D_800CBDC0;
        ot += 1;
        p = D_800C8C70;
        goto next;
    loop: {
        if (c >= first && c <= last) {
            int g = *(int *)&gl[c - first];
            int w;

            p[0] = 0x04000000;
            p[1] = col;
            p[2] = (x & 0xFFFF) | ys;
            p[3] = (g & 0xFFFF) | pal;
            w = (g >> 16) & 0xFF;
            p[4] = w | hy;
            ADD_PRIM55(ot, p);
            p += 5;
            x += w + sp;
        } else if (c == ' ') {
            x += space;
        } else if (c == 1) {
            do {
                col = (((UInt55 *)(s - 1))->v >> 8) | 0x64000000;
            } while (0);
            s += 3;
        } else if (c == 2) {
            Img55 *m = (Img55 *)D_800CC030[*s++];

            p[0] = 0x04000000;
            if (m) {
                int w, mh;
                int r0 = m->m_04;
                int l0 = m->m_00;
                int b0 = m->m_09;
                int t0 = m->m_01;

                p[1] = 0x64808080;
                p[3] = *(u16 *)m | m->m_02 << 16;
                do {
                    w = r0 - l0 + 1;
                } while (0);
                mh = b0 - t0 + 1;
                p[4] = (w & 0xFFFF) | mh << 16;
                p[2] = (x & 0xFFFF) | (ys + ((f->m_00 - mh) >> 1 << 16));
                ADD_PRIM55(ot, p);
                p += 5;
                x += w + 1;
                p[0] = 0x01000000;
                do {
                    p[1] = (m->m_06 & 0x19F) | 0xE1000200;
                } while (0);
                ADD_PRIM55(ot, p);
                p += 2;
            }
        }
    }
    next:
        if ((c = *s++) != 0) {
            goto loop;
        }
        p[0] = 0x01000000;
        do {
            p[1] = ((D_800C89D4 & 3) << 5 | (f->m_16 & 0x19F)) | 0xE1000200;
        } while (0);
        ADD_PRIM55(ot, p);
        p += 2;
        D_800C8C70 = p;
    } else {
        x0 = x;
    }
    if (r) {
        r[0] = x0;
        r[1] = y;
        r[2] = x - x0;
        r[3] = h;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_55", func_80080040);
#endif

/* A string's width: glyphs, spaces, a skipped code, icons. The string goes through OPAQUE first:
 * the original copies it out of $a1 at the entry and tests and walks the copy, the width in $a1.
 * A plain copy is coalesced with the parameter (or CSE has the tests read the parameter), and the
 * width then skips $a1, which the parameter prefers. The loop isn't one to GCC in the original
 * (no constant hoisted, the test at the bottom): a goto gives that shape. */
int func_800803C4(Font55 *f, u8 *str) {
    u8 *s = str;
    int w;
    int c;
    int first;
    int last;
    int sp;
    int space;
    Glyph55 *gl;

    OPAQUE(s);
    if (!s) {
        return 0;
    }
    if (!*s) {
        return 0;
    }
    w = 0;
    space = f->m_06;
    first = f->m_02;
    last = first + f->m_01 - 1;
    gl = f->m_18;
    sp = f->m_04;
    if (D_800C89E0 != -1) {
        sp = D_800C89E0;
    }
    space += sp;
    goto next;
loop:
    if (c >= first && c <= last) {
        w += sp;
        /* the glyph's offset scaled apart (gl[k] adds the index first), and the add in a
         * do { } while (0): first and the spacing then take $a3 and $t0 */
        do {
            int o = (c - first) * 4;

            w += ((Glyph55 *)((u8 *)gl + o))->m_02;
        } while (0);
    } else if (c == ' ') {
        w += space;
    } else if (c == 1) {
        s += 3;
    } else if (c == 2) {
        Icon55 *i = D_800CC030[*s++];

        w++;
        w += i->m_04 - i->m_00;
    }
next:
    if ((c = *s++) != 0) {
        goto loop;
    }
    return w;
}

/* A character's place in the font's symbols. */
int func_800804B8(s8 c) {
    if (c == '-') {
        c = 0x5B;
    } else if (c == '+') {
        c = 0x5C;
    } else if (c == ' ') {
        c = 0x5D;
    } else if (c == '0') {
        c = 0x5E;
    } else if (c == '1') {
        c = 0x5F;
    } else if (c == '2') {
        c = 0x60;
    } else if (c == '3') {
        c = 0x61;
    } else if (c == '4') {
        c = 0x62;
    } else if (c == '5') {
        c = 0x63;
    } else if (c == '6') {
        c = 0x64;
    } else if (c == '7') {
        c = 0x65;
    } else if (c == '8') {
        c = 0x66;
    } else if (c == '9') {
        c = 0x67;
    }
    return c;
}

/* Back from the font's symbols. */
int func_80080598(s8 c) {
    if (c == 0x5B) {
        c = '-';
    } else if (c == 0x5C) {
        c = '+';
    } else if (c == 0x5D) {
        c = ' ';
    } else if (c == 0x5E) {
        c = '0';
    } else if (c == 0x5F) {
        c = '1';
    } else if (c == 0x60) {
        c = '2';
    } else if (c == 0x61) {
        c = '3';
    } else if (c == 0x62) {
        c = '4';
    } else if (c == 0x63) {
        c = '5';
    } else if (c == 0x64) {
        c = '6';
    } else if (c == 0x65) {
        c = '7';
    } else if (c == 0x66) {
        c = '8';
    } else if (c == 0x67) {
        c = '9';
    }
    return c;
}

/* Up by 32 to past 128, then down by 32 to below 0. */
void func_80080678(void) {
    if (!D_800C89F0) {
        D_800C89EC += 32;
        if (D_800C89EC > 128) {
            D_800C89F0 = 1;
        }
    } else {
        D_800C89EC -= 32;
        if (D_800C89EC < 0) {
            D_800C89F0 = 0;
        }
    }
}

extern u8 D_800C89D9;
extern u8 D_800C89DA;
// The ordering table's
struct Ot55 {
    u32 *m_00;
    int m_04; // its length
};
extern Ot55 *D_800CBDC4;
// The ordering table entry z, or the last one (compared as len > z, z in a register)
static inline int OT_Z55(int z) {
    return D_800CBDC4->m_04 > z ? z : D_800CBDC4->m_04 - 1;
}

// A constant fold can't move to the outside of an expression: an inline call. Written plainly,
// (b << 16) | ((g << 8) | 0x64000000) | r has the code ored into b << 16 first.
static inline u32 K55(u32 k) {
    return k;
}

// A sprite's colour and code from the mode's flags: D_800C89D8's three bytes, or D_800C89D5's
// grey (by the flags' low bits, one or two of its channels); 0x66 the semi-transparent code
static inline void SetCol55(u32 *p) {
    u8 m = D_800C89D4;

    if (m & 8) {
        if (m & 4) {
            p[1] = (D_800C89DA << 16) | ((D_800C89D9 << 8) | K55(0x66000000)) | *(u8 *)&D_800C89D8;
        } else {
            p[1] = (D_800C89DA << 16) | ((D_800C89D9 << 8) | K55(0x64000000)) | *(u8 *)&D_800C89D8;
        }
    } else if (m & 4) {
        p[1] = (D_800C89D5 << 16) | ((D_800C89D5 << 8) | K55(0x66000000)) | D_800C89D5;
    } else {
        switch (m & 3) {
        case 0:
            p[1] = (D_800C89D5 << 16) | ((D_800C89D5 << 8) | K55(0x64000000)) | D_800C89D5;
            break;
        case 1:
            p[1] = (D_800C89D5 << 8) | (D_800C89D5 | K55(0x64000000));
            break;
        case 2:
            p[1] = (D_800C89D5 << 8) | K55(0x64000000);
            break;
        case 3:
            p[1] = (D_800C89D5 << 16) | K55(0x64000000);
            break;
        }
    }
}

#ifdef NON_MATCHING
// 7 off since group 4z: the last entry in place (`z = 1; if (!(len > z)) z = len - 1;`, then
// `z <<= 2`) with the length outranking z (see the workaround below); left: the last link's
// three temporaries ($a0/$v1/$a1 for the original's $a2/$a1/$v1).
// 13 off: the colour through an inline with the codes as K55's (each a register, 0x64000000
// hoisted out of the loop), the ordering table's entry through an inline (`len > z`: with
// `z < len`, or a macro, GCC compared with slti; the last one through a local). The flags read
// again for the 0x300 test (`(flags = D_800C89D0) & 0x300`) give the original's copy of them
// into $a3, the half width through d and h declared before flags its registers (27 off before).
// The cell width read through the glyph pointer the loop uses (one `g` for the function) gives
// its load's $a2 (16 to 13). Left: the last entry's 1 and link in other registers.
/* A text in the font's fixed width ('W''s), each glyph centred in its cell, aligned by
 * D_800C89D0's flags; the n-th character is the one being edited: *a's choice put in the text
 * (*a set from it first unless *b is -1 or n), blinking when flag 0x8000 is set. *b = n. */
int func_800806D4(Font55 *f, u8 *t, int x, int y, int n, s8 *a, int *b) {
    int grey;
    short cy;
    int wd;
    int pal;
    u8 prev = 0;
    u8 *s;
    short cx;
    short i;
    int c;
    Glyph55 *g;

    pal = (D_800C89E4 != -1 ? D_800C89E4 : f->m_14) << 16;
    g = &f->m_18['W' - f->m_02];
    wd = g->m_02;
    s = t;

    if (!D_800C89D0) {
        cx = x;
        cy = y;
    } else {
        short w = strlen((char *)s) * wd;
        int h;
        int flags;

        cx = x;
        cy = y;
        flags = D_800C89D0;
        h = f->m_00;
        if (flags & 0x30) {
            int d = w;

            if (flags & 0x10) {
                d = w >> 1;
            }
            cx -= d;
        }
        if ((flags = D_800C89D0) & 0x300) {
            int d = h;

            if (flags & 0x100) {
                d >>= 1;
            }
            cy -= d;
        }
    }
    i = 0;
    grey = D_800C89D5;
    while ((c = *s++) != 0) {
        if (i == n) {
            if (*b != -1 && *b != n) {
                *a = func_800804B8(c);
            }
            c = (u8)func_80080598(*a);
            s[-1] = c;
            if (D_800C89D0 & 0x8000) {
                D_800C89D5 = D_800C89EC + 0x40;
            }
        }
        switch (c) {
        case '\t':
        case '\n':
            break;
        case ' ':
            if (f->m_02 <= ' ') {
                u32 *p = D_800C8C70;

                g = &f->m_18[c - f->m_02];

                p[0] = 0x04000000;
                SetCol55(p);
                p[3] = *(u16 *)g | pal;
                p[4] = g->m_02 | f->m_00 << 16;
                p[2] = ((cx - (g->m_02 >> 1)) & 0xFFFF) | cy << 16;
                ADD_PRIM55(D_800CBDC0 + OT_Z55(1), D_800C8C70);
                i++;
                D_800C8C70 += 5;
                cx += f->m_04 + wd;
            } else {
                i++;
                cx += f->m_06;
            }
            break;
        default: {
            u8 k = c - f->m_02;

            if (k < f->m_01) {
                u32 *p;

                if (f->m_08) {
                    if (f->m_07) {
                        int base = ((f->m_01 * f->m_01) & ~3) + 4;

                        if (prev) {
                            u8 *kt = (u8 *)f->m_18;

                            cx += (s8)kt[prev - f->m_02 + f->m_01 * k];
                        }
                        g = (Glyph55 *)((u8 *)&f->m_18[k] + base);
                    } else {
                        if (prev) {
                            cx += func_8007F2C8((Tab55 *)f, prev, c);
                        }
                        g = &f->m_18[k] + f->m_08;
                    }
                } else {
                    g = &f->m_18[k];
                }
                p = D_800C8C70;
                p[0] = 0x04000000;
                SetCol55(p);
                p[3] = *(u16 *)g | pal;
                p[4] = g->m_02 | f->m_00 << 16;
                p[2] = ((cx - (g->m_02 >> 1)) & 0xFFFF) | cy << 16;
                ADD_PRIM55(D_800CBDC0 + OT_Z55(1), D_800C8C70);
                i++;
                D_800C8C70 += 5;
                cx += f->m_04 + wd;
            }
            prev = c;
        }
        }
        D_800C89D5 = grey;
    }
    f->m_16 &= ~0x60;
    f->m_16 |= (D_800C89D4 & 3) << 5;
    {
        u32 *p = D_800C8C70;
        int len;
        int z;

        p[0] = 0x01000000;
        p[1] = (f->m_16 & 0x1FF) | 0xE1000200;
        len = D_800CBDC4->m_04;
        z = 1;
        if (!(len > z)) {
            // Workaround: two empty asms give len 7 references, z's priority (20000); declared
            // first, it wins the tie and takes $v1 with z in $a0 as the original
            __asm__("" : "+r"(len));
            __asm__("" : "+r"(len));
            z = len - 1;
        }
        z <<= 2; // shifted in place: z has no preference for the shift's register
        ADD_PRIM55((u32 *)((u8 *)D_800CBDC0 + z), D_800C8C70);
        D_800C8C70 += 2;
    }
    *b = n;
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_55", func_800806D4);
#endif

// The compare tree (0x1000 first, then below 0x1001, then 0) comes with the switch on an unsigned value and a third empty case, which keeps GCC from dropping the empty case 0x1000; the four arguments are passed through to func_8007F948
int func_80080F30(void *font, void *t, int x, int y) {
    int r;

    D_800CBCDC = 0;
    D_800CBCDE = 0;
    D_800CBCD8 = 0;
    D_800CBCDA = 0;
    r = 0;
    switch ((u32)(D_800C89D0 & 0xF000)) {
    case 0:
        r = func_8007F948(font, t, x, y);
        break;
    case 0x1000:
        break;
    case 0x2000:
        break;
    }
    return r;
}

/* The colour from the mode's flags. */
void func_80080F8C(void) {
    u8 f = D_800C89D4;
    int c = D_800C89D8;

    if (f & 8) {
        c &= (f & 4) ? 0x2FFFFFF : 0xFFFFFF;
    } else if (f & 4) {
        // The second byte in a local of this block and the constant in k, set two loops deep
        // (a workaround: see docs/matching_techniques.md, "Local alloc's sort of three"):
        // with f global and k plain, the block has three quantities and local alloc's
        // hand sort can't put k between f << 8 and f << 16; g makes it four (qsort), and
        // the loop depth weighs k's set three times, so k ranks second and takes $v1.
        u8 g = D_800C89D5;
        int k;
        do {
            do {
                k = 0x66000000;
            } while (0);
        } while (0);
        c = (g << 16) | ((g << 8) | k) | g;
    } else {
        f &= 3;
        switch (f) {
        case 0:
            c = (D_800C89D5 << 16) | (D_800C89D5 << 8) | D_800C89D5;
            break;
        case 1:
            c = D_800C89D5;
            break;
        case 2:
            c = D_800C89D5 << 8;
            break;
        case 3:
            c = D_800C89D5 << 16;
            break;
        }
    }
    D_800C89DC = c;
}

Map55 *func_8008106C(Map55 *m) {
    m->m_00 = 0;
    m->m_08 = 0;
    return m;
}

void func_8008107C(Map55 *m, int f) {
    func_800810C0(m);
    if (f & 1) {
        operator delete(m);
    }
}

void func_800810C0(Map55 *m) {
    int i;

    for (i = 0; i < m->m_08; i++) {
        func_8008123C(m, i);
    }
    if (m->m_00) {
        delete[] m->m_00;
        m->m_00 = 0;
    }
    if (m->m_04) {
        delete[] m->m_04;
        m->m_04 = 0;
    }
    m->m_08 = 0;
}

void func_80081154(Map55 *m, int n) {
    if (n > 0) {
        m->m_00 = new int[n];
        m->m_04 = new int[n];
        if (m->m_00) {
            memset(m->m_00, 0, n * 4);
            m->m_08 = n;
        }
    }
}

int func_800811C4(Map55 *m, int k, int v) {
    int i;

    func_80081270(m, k);
    i = func_800812C4(m);
    if (i != -1) {
        m->m_00[i] = k;
        m->m_04[i] = v;
    }
    return i;
}

void func_8008123C(Map55 *m, int i) {
    if (i >= 0 && i < m->m_08) {
        m->m_00[i] = 0;
    }
}
