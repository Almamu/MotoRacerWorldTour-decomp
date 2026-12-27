#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "langimg/frame.h"
#include "langimg/loading.h"

extern "C" void *memset(void *p, int c, size_t n);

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

// ui.h's ADD_PRIM: links packet p in at ordering table entry ot (lwl/swl on the links' 3 bytes).
// A plain block, not a do { } while (0): GCC weighs a do's references as a loop's, which put
// FontDrawEditing's last link's temporaries in the registers before the original's
#define ADD_PRIM55(ot, p) \
    { \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    }

void FontSetKerning(Font *p, u16 a, u16 b) {
    if (p) {
        p->m_kern = a;
        p->m_kernScale = b;
    }
}

/* The value of the pair (a, b), or 0. */
int FontKernPair(Font *f, u8 a, u8 b) {
    int i;
    FontPair *e = f->m_pairList;

    for (i = 0; i < f->m_pairs; i++) {
        if (e[i].m_first == a && e[i].m_second == b) {
            return e[i].m_kern;
        }
    }
    return 0;
}

/* A string's width with its kerning, up to the end of its line. */
// Walked through a copy of the string, so the string isn't kept in $a1 and the previous
// character takes $a3, as the original; the space's glyph width read from the font as a byte,
// and the glyph's spacing as in FontTextSizeKerned (see there).
int FontLineWidthKerned(Font *f, char *s) {
    u8 prev = 0;
    int w = 0;
    int c;
    u8 *p = (u8 *)s;

    while ((c = *p++) != 0) {
        switch (c) {
        case '\n':
            return w;
        case '\t':
            w += f->m_space * 2;
            break;
        case ' ':
            if (f->m_first <= ' ') {
                u8 g = ((u8 *)f)[(c - f->m_first) * 4 + 0x1A];

                w += g + (gFontSpacing == -1 ? f->m_spacing : gFontSpacing);
            } else {
                w += f->m_space;
            }
            break;
        default: {
            u8 i = c - f->m_first;

            if (i < f->m_count) {
                FontGlyph *g;

                if (f->m_pairs) {
                    if (f->m_kern) {
                        int base = ((f->m_count * f->m_count) & ~3) + 4;

                        if (prev) {
                            s8 *kt = (s8 *)f->m_glyphs;

                            w += kt[prev - f->m_first + f->m_count * i];
                        }
                        g = (FontGlyph *)((u8 *)&f->m_glyphs[i] + base);
                    } else {
                        if (prev) {
                            w += FontKernPair(f, prev, c);
                        }
                        g = &f->m_glyphs[i] + f->m_pairs;
                    }
                } else {
                    if (f->m_kernScale != 0xFFFF && prev) {
                        int k = KernTableGet(gKernTables->m_tables[f->m_kern], prev, c);

                        if (k) {
                            w += (short)(k * f->m_height) / f->m_kernScale;
                        }
                    }
                    g = &f->m_glyphs[i];
                }
                w += g->m_width + (!(gFontSpacing != -1) ? f->m_spacing : gFontSpacing);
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
// to $t0, not $a1), and the glyph's spacing as `!(gFontSpacing != -1) ? f->m_04 : gFontSpacing`: with `!=`
// and the arms the other way round (or `==`), the branch's slot stays empty and the arm after
// it ends in a jump; this way reorg fills the slot from the other arm, as the original does.
int FontTextSizeKerned(Font *f, char *s, u32 *size, short *first) {
    u8 prev = 0;
    u16 w = 0;
    u16 h = 0;
    u16 max = 0;
    int c;
    u8 *p = (u8 *)s;

    if (first) {
        *first = 0;
    }
    while ((c = *p++) != 0) {
        switch (c) {
        case '\n':
            h += f->m_height + (s8)f->m_lineGap;
            if (first && !*first) {
                *first = w;
            }
            if (max < w) {
                max = w;
            }
            w = 0;
            break;
        case '\t':
            w += f->m_space * 2;
            break;
        case ' ':
            if (f->m_first <= ' ') {
                int g = ((u8 *)f)[(c - f->m_first) * 4 + 0x1A];

                w += g + (gFontSpacing == -1 ? f->m_spacing : gFontSpacing);
            } else {
                w += f->m_space;
            }
            break;
        default: {
            u8 i = c - f->m_first;

            if (i < f->m_count) {
                FontGlyph *g;

                if (f->m_pairs) {
                    if (f->m_kern) {
                        int base = ((f->m_count * f->m_count) & ~3) + 4;

                        if (prev) {
                            s8 *kt = (s8 *)f->m_glyphs;

                            w += kt[prev - f->m_first + f->m_count * i];
                        }
                        g = (FontGlyph *)((u8 *)&f->m_glyphs[i] + base);
                    } else {
                        if (prev) {
                            w += FontKernPair(f, prev, c);
                        }
                        g = &f->m_glyphs[i] + f->m_pairs;
                    }
                } else {
                    if (f->m_kernScale != 0xFFFF && prev) {
                        int k = KernTableGet(gKernTables->m_tables[f->m_kern], prev, c);

                        if (k) {
                            w += (short)(k * f->m_height) / f->m_kernScale;
                        }
                    }
                    g = &f->m_glyphs[i];
                }
                w += g->m_width + (!(gFontSpacing != -1) ? f->m_spacing : gFontSpacing);
            }
            prev = c;
        }
        }
    }
    h += f->m_height;
    if (first && !*first) {
        *first = w;
    }
    if (max < w) {
        max = w;
    }
    *size = max << 16 | h;
    return 1;
}

/* A text drawn at x, y with kerning, line by line: aligned by gFontFlags's flags (measured
 * first), a sprite each glyph; its place and size to gFontBoxX..gFontBoxH, its size returned
 * (width in the low half). */
// The original's registers come from global alloc's order: the line width's add and its test
// against maxw each in a `do` (loop weight) put it above &p[2]'s giv, so it takes $fp and the giv
// is spilled to 0x5C as in the original (no pin: a local register variable left $fp to the giv as
// well); gOt read plainly (the one-element table's split address took a reload register and put
// every later reload in $t0/$t1 the other way round); the space's and the glyph's sprites one
// glyph variable (it then conflicts with the space's width in $a1 and takes $a2), the space's
// words in the glyph's order; case 2's position as one expression (its tail shared with case
// 1's); the last packet's mode and tpage in locals. The last packet's next pointer: a copy of p
// made opaque after the last ADD_PRIM55 (OPAQUE keeps CSE from folding it into p), as the
// original copies it after the asm's last swl, and a DELAY_SLOT_BARRIER() after it. The asm's
// temporaries then take $a1/$a2 only with $v0 held across it (in the original $v0 still holds the
// packet's mode word there): a workaround, the word copied into a $v0 register variable read
// after the asm (KEEP_LIVE). The word's pseudo dies in the copy, so local alloc gives it $v0 and
// the copy is deleted; pinning the word itself to $v0 changes sched1's order and the constants'
// registers.
int FontDrawKerned(Font *font, char *t, int x, int y) {
    Font *f = font;
    u8 *s;
    int cy, w, h, x0, y0, maxw, maxh, lh, pal, flags, mode, spc;
    int sp, col, cx;
    u8 prev;
    int lw;
    short first;
    u32 size;
    u32 *p;
    u_long *ot;
    int c;

    prev = 0;
    lw = 0;
    maxw = 0;
    maxh = 0;
    first = 0;
    pal = (gFontPalette != -1 ? gFontPalette : f->m_palette) << 16;
    col = gFontPrimColour;
    flags = gFontFlags;
    mode = gFontMode;
    sp = gFontSpacing;
    s = (u8 *)t;
    if (!flags) {
        cx = x;
        cy = y;
    } else {
        FontTextSizeKerned(f, (char *)s, &size, &first);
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
        p = (u32 *)gPacketNext;
    } while (0);
    x0 = cx;
    lh = f->m_height + (s8)f->m_lineGap;
    y0 = cy;
    ot = gOt;
    if (sp != -1) {
        spc = sp;
    } else {
        spc = f->m_spacing;
    }
    while ((c = *s++) != 0) {
        int adv;
        FontGlyph *g;

        switch (c) {
        case '\n':
            cy += lh;
            switch ((u32)(flags & 0xF)) {
            case 0:
                cx = x;
                break;
            case 1:
                cx = x + ((w >> 1) - (FontLineWidthKerned(f, (char *)s) >> 1));
                break;
            case 2:
                cx = x + (w - FontLineWidthKerned(f, (char *)s));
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
            do {
                if (maxw < lw) {
                    maxw = lw;
                }
            } while (0);
            lw = 0;
            goto next;
        case '\t':
            adv = f->m_space * 2;
            break;
        case ' ':
            if (f->m_first <= ' ') {
                g = &f->m_glyphs[c - f->m_first];

                p[0] = 0x04000000;
                p[1] = col | 0x64000000;
                p[3] = *(u16 *)g | pal;
                p[4] = g->m_width | f->m_height << 16;
                p[2] = (cx & 0xFFFF) | cy << 16;
                ADD_PRIM55(ot + 1, p);
                p += 5;
                adv = g->m_width;
            } else {
                adv = f->m_space;
            }
            adv += spc;
            break;
        default: {
            u8 i = c - f->m_first;

            if (i >= f->m_count) {
                goto next;
            }
            if (f->m_pairs) {
                if (f->m_kern) {
                    int base = ((f->m_count * f->m_count) & ~3) + 4;

                    if (prev) {
                        s8 *kt = (s8 *)f->m_glyphs;

                        do {
                            cx += kt[prev - f->m_first + f->m_count * i];
                        } while (0);
                    }
                    g = (FontGlyph *)((u8 *)&f->m_glyphs[i] + base);
                } else {
                    if (prev) {
                        cx += FontKernPair(f, prev, c);
                    }
                    g = &f->m_glyphs[i] + f->m_pairs;
                }
            } else {
                if (f->m_kernScale != 0xFFFF && prev) {
                    int k = KernTableGet(gKernTables->m_tables[f->m_kern], prev, c);

                    if (k) {
                        cx += k * f->m_height / f->m_kernScale;
                    }
                }
                g = &f->m_glyphs[i];
            }
            p[0] = 0x04000000;
            p[1] = col | 0x64000000;
            p[3] = *(u16 *)g | pal;
            p[4] = g->m_width | f->m_height << 16;
            p[2] = (cx & 0xFFFF) | cy << 16;
            ADD_PRIM55(ot + 1, p);
            adv = g->m_width + spc;
            p += 5;
            break;
        }
        }
        cx += adv;
        do { // the line width's loop weight (see above)
            lw += adv;
        } while (0);
    next:
        prev = c;
    }
    {
        u32 md = (mode & 3) << 5;
        u32 tp = f->m_tpage & 0x19F;

        p[1] = (tp | md) | 0xE1000200;
    }
    p[0] = 0x01000000;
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
    u32 v = (mode & 3) << 5 | 0xE1000200;
    p[1] = v;
    {
        // a copy of p, made opaque after ADD_PRIM55; $v0 held across it (see above)
        u32 *q = p;
        register u32 hold asm("$2") = v;

        gPacketNext = (u8 *)p;
        ADD_PRIM55(gOt + 1, p);
        KEEP_LIVE(hold);
        OPAQUE(q);
        DELAY_SLOT_BARRIER();
        gFontBoxX = x0;
        gFontBoxY = y0;
        gPacketNext = (u8 *)(q + 2);
    }
    gFontBoxW = w;
    gFontBoxH = h;
    return w | h << 16;
}

/* A text drawn at x, y (aligned by gFontFlags's flags): a sprite each glyph,
 * code 1 and three bytes its colour, code 2 and a byte an icon; the box it
 * took to r. */
// The loop is a goto one (as a C loop, loop.c hoists the packets' constants), so the
// do { } while (0)s stand in for its loop depth: global alloc weighs each reference by the depth
// of the block it is in, and the original's registers for the loop's values ($t5-$t9 and $s0 by
// priority: first, sp, ys, space, pal, x0) are that order with the glyph's body, the space's add,
// code 1's colour, code 2's body and the test each one level down. The glyph's table offset
// scaled in a `do` of its own gives first the one more reference it needs to pass sp (without
// raising gl, which then took $t9 from x0), and through a byte pointer the table's base goes
// first in the addu. The icon's closing packet: m_06's load in a `do` and the tag's store in
// another put the load after the constant's lui/ori and the tag in $v0 (both are scheduling
// barriers); the last packet's two halves in locals put the mode in $a0. The string copied to
// a local past the font's test (the parameter stays in $a1); the icon's corner bytes read into
// locals first; the spacing as two loads, then `sp = fs; if (e != -1) sp = e;`; the last glyph
// set first and the height's word last (they are spilled in the original's slots).
void FontDraw(Font *f, char *text, int x, int y, short *r) {
    u8 *str = (u8 *)text;
    int h;
    int x0;
    u8 *s;

    if (!f) {
        return;
    }
    h = f->m_height;
    s = str;
    if (s) {
        int flags = gFontFlags;
        FontGlyph *gl;
        int hy, col, first, last, sp, pal, ys, space;
        u_long *ot;
        u32 *p;
        int c;
        int e;
        int fs;

        if (flags & 0x30) {
            int w = FontTextWidth(f, (char *)s);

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
        first = f->m_first;
        last = first + f->m_count - 1;
        gl = f->m_glyphs;
        col = gFontPrimColour;
        hy = f->m_height << 16;
        space = f->m_space;
        e = gFontSpacing;
        fs = f->m_spacing;
        ys = y << 16;
        pal = (gFontPalette != -1 ? gFontPalette : f->m_palette) << 16;
        col |= 0x64000000;
        sp = fs;
        if (e != -1) {
            sp = e;
        }
        space += sp;
        ot = gOt;
        ot += 1;
        p = (u32 *)gPacketNext;
        goto next;
    loop:
        if (c >= first && c <= last) {
            do {
                int g;
                int w;
                int i;

                do {
                    i = (c - first) * 4;
                } while (0);
                g = *(int *)((u8 *)gl + i);
                p[0] = 0x04000000;
                p[1] = col;
                p[2] = (x & 0xFFFF) | ys;
                p[3] = (g & 0xFFFF) | pal;
                w = (g >> 16) & 0xFF;
                p[4] = w | hy;
                ADD_PRIM55(ot, p);
                p += 5;
                x += w + sp;
            } while (0);
        } else if (c == ' ') {
            do {
                x += space;
            } while (0);
        } else if (c == 1) {
            do {
                col = 0x64000000;
                col |= ((UInt55 *)(s - 1))->v >> 8;
            } while (0);
            s += 3;
        } else if (c == 2) {
            do {
                Img55 *m = (Img55 *)gVrmTable[*s++];

                p[0] = 0x04000000;
                if (m) {
                    int w, mh;
                    int r0 = m->m_04;
                    int l0 = m->m_00;
                    int b0 = m->m_09;
                    int t0 = m->m_01;
                    u32 t_;
                    u32 u_;

                    p[1] = 0x64808080;
                    p[3] = *(u16 *)m | m->m_02 << 16;
                    w = r0 - l0 + 1;
                    mh = b0 - t0 + 1;
                    p[4] = (w & 0xFFFF) | mh << 16;
                    p[2] = (x & 0xFFFF) | (ys + ((f->m_height - mh) >> 1 << 16));
                    ADD_PRIM55(ot, p);
                    p += 5;
                    x += w + 1;
                    t_ = 0xE1000200;
                    do {
                        u_ = m->m_06;
                    } while (0);
                    do {
                        p[0] = 0x01000000;
                    } while (0);
                    p[1] = (u_ & 0x19F) | t_;
                    ADD_PRIM55(ot, p);
                    p += 2;
                }
            } while (0);
        }
    next:
        do {
            c = *s++;
        } while (0);
        if (c != 0) {
            goto loop;
        }
        {
            u32 md = (gFontMode & 3) << 5;
            u32 tp = f->m_tpage & 0x19F;

            p[1] = (tp | md) | 0xE1000200;
        }
        p[0] = 0x01000000;
        ADD_PRIM55(ot, p);
        p += 2;
        gPacketNext = (u8 *)p;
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

/* A string's width: glyphs, spaces, a skipped code, icons. The string goes through OPAQUE first:
 * the original copies it out of $a1 at the entry and tests and walks the copy, the width in $a1.
 * A plain copy is coalesced with the parameter (or CSE has the tests read the parameter), and the
 * width then skips $a1, which the parameter prefers. The loop isn't one to GCC in the original
 * (no constant hoisted, the test at the bottom): a goto gives that shape. */
int FontTextWidth(Font *f, char *str) {
    u8 *s = (u8 *)str;
    int w;
    int c;
    int first;
    int last;
    int sp;
    int space;
    FontGlyph *gl;

    OPAQUE(s);
    if (!s) {
        return 0;
    }
    if (!*s) {
        return 0;
    }
    w = 0;
    space = f->m_space;
    first = f->m_first;
    last = first + f->m_count - 1;
    gl = f->m_glyphs;
    sp = f->m_spacing;
    if (gFontSpacing != -1) {
        sp = gFontSpacing;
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

            w += ((FontGlyph *)((u8 *)gl + o))->m_width;
        } while (0);
    } else if (c == ' ') {
        w += space;
    } else if (c == 1) {
        s += 3;
    } else if (c == 2) {
        Icon55 *i = (Icon55 *)gVrmTable[*s++];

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
int FontToSymbol(s8 c) {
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
int FontFromSymbol(s8 c) {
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
void FontBlinkUpdate(void) {
    if (!gFontBlinkFalling) {
        gFontBlink += 32;
        if (gFontBlink > 128) {
            gFontBlinkFalling = 1;
        }
    } else {
        gFontBlink -= 32;
        if (gFontBlink < 0) {
            gFontBlinkFalling = 0;
        }
    }
}

// The ordering table entry z, or the last one (compared as len > z, z in a register)
static inline int OT_Z55(int z) {
    return gOtBuffer->m_len > z ? z : gOtBuffer->m_len - 1;
}

// A constant fold can't move to the outside of an expression: an inline call. Written plainly,
// (b << 16) | ((g << 8) | 0x64000000) | r has the code ored into b << 16 first.
static inline u32 K55(u32 k) {
    return k;
}

// A sprite's colour and code from the mode's flags: gFontColour's three bytes, or gFontGrey's
// grey (by the flags' low bits, one or two of its channels); 0x66 the semi-transparent code
static inline void SetCol55(u32 *p) {
    u8 m = gFontMode;

    if (m & 8) {
        if (m & 4) {
            p[1] = (gFontColourB << 16) | ((gFontColourG << 8) | K55(0x66000000)) |
                   *(u8 *)&gFontColour;
        } else {
            p[1] = (gFontColourB << 16) | ((gFontColourG << 8) | K55(0x64000000)) |
                   *(u8 *)&gFontColour;
        }
    } else if (m & 4) {
        p[1] = (gFontGrey << 16) | ((gFontGrey << 8) | K55(0x66000000)) | gFontGrey;
    } else {
        switch (m & 3) {
        case 0:
            p[1] = (gFontGrey << 16) | ((gFontGrey << 8) | K55(0x64000000)) | gFontGrey;
            break;
        case 1:
            p[1] = (gFontGrey << 8) | (gFontGrey | K55(0x64000000));
            break;
        case 2:
            p[1] = (gFontGrey << 8) | K55(0x64000000);
            break;
        case 3:
            p[1] = (gFontGrey << 16) | K55(0x64000000);
            break;
        }
    }
}

/* A text in the font's fixed width ('W''s), each glyph centred in its cell, aligned by
 * gFontFlags's flags; the n-th character is the one being edited: *a's choice put in the text
 * (*a set from it first unless *b is -1 or n), blinking when flag 0x8000 is set. *b = n. */
int FontDrawEditing(Font *f, char *t, int x, int y, int n, s8 *a, int *b) {
    int grey;
    short cy;
    int wd;
    int pal;
    u8 prev = 0;
    u8 *s;
    short cx;
    short i;
    int c;
    FontGlyph *g;

    pal = (gFontPalette != -1 ? gFontPalette : f->m_palette) << 16;
    g = &f->m_glyphs['W' - f->m_first];
    wd = g->m_width;
    s = (u8 *)t;

    if (!gFontFlags) {
        cx = x;
        cy = y;
    } else {
        short w = strlen((char *)s) * wd;
        int h;
        int flags;

        cx = x;
        cy = y;
        flags = gFontFlags;
        h = f->m_height;
        if (flags & 0x30) {
            int d = w;

            if (flags & 0x10) {
                d = w >> 1;
            }
            cx -= d;
        }
        if ((flags = gFontFlags) & 0x300) {
            int d = h;

            if (flags & 0x100) {
                d >>= 1;
            }
            cy -= d;
        }
    }
    i = 0;
    grey = gFontGrey;
    while ((c = *s++) != 0) {
        if (i == n) {
            if (*b != -1 && *b != n) {
                *a = FontToSymbol(c);
            }
            c = (u8)FontFromSymbol(*a);
            s[-1] = c;
            if (gFontFlags & 0x8000) {
                gFontGrey = gFontBlink + 0x40;
            }
        }
        switch (c) {
        case '\t':
        case '\n':
            break;
        case ' ':
            if (f->m_first <= ' ') {
                u32 *p = (u32 *)gPacketNext;

                g = &f->m_glyphs[c - f->m_first];

                p[0] = 0x04000000;
                SetCol55(p);
                p[3] = *(u16 *)g | pal;
                p[4] = g->m_width | f->m_height << 16;
                p[2] = ((cx - (g->m_width >> 1)) & 0xFFFF) | cy << 16;
                ADD_PRIM55(gOt + OT_Z55(1), gPacketNext);
                i++;
                gPacketNext += 5 * 4;
                cx += f->m_spacing + wd;
            } else {
                i++;
                cx += f->m_space;
            }
            break;
        default: {
            u8 k = c - f->m_first;

            if (k < f->m_count) {
                u32 *p;

                if (f->m_pairs) {
                    if (f->m_kern) {
                        int base = ((f->m_count * f->m_count) & ~3) + 4;

                        if (prev) {
                            u8 *kt = (u8 *)f->m_glyphs;

                            cx += (s8)kt[prev - f->m_first + f->m_count * k];
                        }
                        g = (FontGlyph *)((u8 *)&f->m_glyphs[k] + base);
                    } else {
                        if (prev) {
                            cx += FontKernPair(f, prev, c);
                        }
                        g = &f->m_glyphs[k] + f->m_pairs;
                    }
                } else {
                    g = &f->m_glyphs[k];
                }
                p = (u32 *)gPacketNext;
                p[0] = 0x04000000;
                SetCol55(p);
                p[3] = *(u16 *)g | pal;
                p[4] = g->m_width | f->m_height << 16;
                p[2] = ((cx - (g->m_width >> 1)) & 0xFFFF) | cy << 16;
                ADD_PRIM55(gOt + OT_Z55(1), gPacketNext);
                i++;
                gPacketNext += 5 * 4;
                cx += f->m_spacing + wd;
            }
            prev = c;
        }
        }
        gFontGrey = grey;
    }
    f->m_tpage &= ~0x60;
    f->m_tpage |= (gFontMode & 3) << 5;
    {
        u32 *p = (u32 *)gPacketNext;
        int len;
        int z;

        p[0] = 0x01000000;
        p[1] = (f->m_tpage & 0x1FF) | 0xE1000200;
        len = gOtBuffer->m_len;
        z = 1;
        if (!(len > z)) {
            z = len - 1;
        }
        ADD_PRIM55(gOt + z, gPacketNext);
        gPacketNext += 2 * 4;
    }
    *b = n;
    return 1;
}

// The compare tree (0x1000 first, then below 0x1001, then 0) comes with the switch on an unsigned value and a third empty case, which keeps GCC from dropping the empty case 0x1000; the four arguments are passed through to FontDrawKerned
int FontDrawText(Font *font, char *t, int x, int y) {
    int r;

    gFontBoxW = 0;
    gFontBoxH = 0;
    gFontBoxX = 0;
    gFontBoxY = 0;
    r = 0;
    switch ((u32)(gFontFlags & 0xF000)) {
    case 0:
        r = FontDrawKerned(font, t, x, y);
        break;
    case 0x1000:
        break;
    case 0x2000:
        break;
    }
    return r;
}

/* The colour from the mode's flags. */
void FontSetColour(void) {
    u8 f = gFontMode;
    int c = gFontColour;

    if (f & 8) {
        c &= (f & 4) ? 0x2FFFFFF : 0xFFFFFF;
    } else if (f & 4) {
        // The second byte in a local of this block and the constant in k, set two loops deep
        // (a workaround: see docs/matching_techniques.md, "Local alloc's sort of three"):
        // with f global and k plain, the block has three quantities and local alloc's
        // hand sort can't put k between f << 8 and f << 16; g makes it four (qsort), and
        // the loop depth weighs k's set three times, so k ranks second and takes $v1.
        u8 g = gFontGrey;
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
            c = (gFontGrey << 16) | (gFontGrey << 8) | gFontGrey;
            break;
        case 1:
            c = gFontGrey;
            break;
        case 2:
            c = gFontGrey << 8;
            break;
        case 3:
            c = gFontGrey << 16;
            break;
        }
    }
    gFontPrimColour = c;
}

KeyTable *KeyTableInit(KeyTable *m) {
    m->m_keys = 0;
    m->m_count = 0;
    return m;
}

void KeyTableDelete(KeyTable *m, int f) {
    KeyTableFree(m);
    if (f & 1) {
        operator delete(m);
    }
}

void KeyTableFree(KeyTable *m) {
    int i;

    for (i = 0; i < m->m_count; i++) {
        KeyTableRemoveAt(m, i);
    }
    if (m->m_keys) {
        delete[] m->m_keys;
        m->m_keys = 0;
    }
    if (m->m_values) {
        delete[] m->m_values;
        m->m_values = 0;
    }
    m->m_count = 0;
}

void KeyTableAlloc(KeyTable *m, int n) {
    if (n > 0) {
        m->m_keys = new int[n];
        m->m_values = new int[n];
        if (m->m_keys) {
            memset(m->m_keys, 0, n * 4);
            m->m_count = n;
        }
    }
}

int KeyTableAdd(KeyTable *m, int k, int v) {
    int i;

    KeyTableFind(m, k);
    i = KeyTableFirstFree(m);
    if (i != -1) {
        m->m_keys[i] = k;
        m->m_values[i] = v;
    }
    return i;
}

void KeyTableRemoveAt(KeyTable *m, int i) {
    if (i >= 0 && i < m->m_count) {
        m->m_keys[i] = 0;
    }
}

/* The fonts' settings, this file's .data (0x800C89D0), and the fonts' table.
 * gFontColourG and gFontColourB, gFontColour's second and third bytes, are
 * second names. */
int gFontFlags = 0;
u8 gFontMode = 0;
u8 gFontGrey = 0;
int gFontColour = 0;
SECOND_NAME("gFontColourG", "gFontColour + 1");
SECOND_NAME("gFontColourB", "gFontColour + 2");
int gFontPrimColour = 0;
int gFontSpacing = -1;
short gFontPalette = -1;
KeyTable *gFontTable = 0;
int gFontBlink = 0;
int gFontBlinkFalling = 0;

/* The file's .sbss (0x800CBCD8-0x800CBCE0; docs/data_map.md, ".bss"): the last text's box */
short gFontBoxX, gFontBoxY, gFontBoxW, gFontBoxH;
