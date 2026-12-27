#include "common.h"
#include "match.h"
#include "psyq.h"
#include "langimg/frame.h"
#include "langimg/display.h"
#include "gte.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/scene.h"
#include "langimg/anim.h"

/* What follows the static initializer that ends chunk_61b's file: the layers (called from the
 * scene's code), a rectangle and the copies the poses use (the old chunk_61b's tail;
 * docs/matching/issue-62-langimg-chunk61.md). Nothing marks where its file ends. */

// A rectangle and its flags
struct Rect61 {
    u16 m_00;
    u16 m_02;
    u16 m_04;
    u16 m_06;
    int m_08;
    u8 m_0C[0xC];
    int m_18;
};

extern "C" {
Rect61 *func_8008D05C(Rect61 *r, int a, int *b, u16 x, u16 y, u16 w, u16 h);
void func_8008D0A4(Rect61 *r, u16 x, u16 y, u16 w, u16 h);
}
void SceneLayerSetTiles(SceneLayer *z, int a, int b, int c, int d) {
    z->m_tiles[0] = a;
    z->m_tiles[1] = b;
    z->m_tiles[2] = c;
    z->m_mode = 1;
    z->m_tiles[3] = d;
}

void SceneLayerSetColours(SceneLayer *z, int a, int *b, int *c, int *d, int *e) {
    z->m_colours[0].w = *b;
    z->m_colours[1].w = *c;
    z->m_colours[2].w = *d;
    z->m_colours[3].w = *e;
    z->m_mode = a;
}

void SceneLayerFadeTo(SceneLayer *z, int *a, int *b, int *c, int *d) {
    z->m_to[0].w = *a;
    z->m_to[1].w = *b;
    z->m_to[2].w = *c;
    z->m_to[3].w = *d;
    z->m_from[0].w = z->m_colours[0].w;
    z->m_from[1].w = z->m_colours[1].w;
    z->m_from[2].w = z->m_colours[2].w;
    z->m_from[3].w = z->m_colours[3].w;
}

// A tile's image: its first texel, palette, last texel and page
struct Tile61 {
    u8 m_00, m_01;
    u16 m_02; // the palette
    u8 m_04, m_05;
    u16 m_06; // the texture page
};

// ui.h's ADD_PRIM: packet p linked in at ordering table entry ot
#define ADD_PRIM61(ot, p) \
    { \
        u_long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    }
// The ordering table entry z, or the last one
static inline int OtZ61(int z) {
    int n = gOtBuffer->m_len;

    if (z >= n) {
        z = n - 1;
    }
    return z;
}

/* A layer drawn: the scene told first (its fifteenth virtual, with the
 * layer's second word); fixed (1), its four tiles' images 5 by 3 times each
 * around the scroll, each tile then its texture page's mode; fading (2), a
 * grid of four-colour quads, 2 by 2 cells each, over the screen. */
// Matched in group D93 (82 aligned to 0):
// - px and py at function scope, one pseudo each for both kinds: global pseudos, allocated after
//   local alloc has filled $a0-$t6 with the fading body's block-locals, so py takes the original's
//   $t7 (and px $t0) in both kinds, and the fixed kind's tile pointer and constants follow.
// - The fading body written plainly (each quad's words in order, then its link; no do { } while
//   (0)s), x2 after the first link and y2 after the second, as the original computes them; gOt + 1
//   at its links (the original's lui/lw at each), so $s7 is free for the row offset's giv; the
//   column offset x * w2 (strength-reduced into a giv set after the hoisted constants, as the
//   original's $s1) rather than a stepped ox. nx then keeps $fp and the giv's copy is spilled.
// - The fixed kind's packet p per block (the closing packet's p its own pseudo, $a0), 0x04000000's
//   store out of its do, oy out of its do, the row loop a do { } while with y = 0 at the tile's top
//   (the original sets it first), and the size word and tile word stored before p[2].
// Group X2: p declared in each case that uses it (114 -> 108 aligned).
// Group D21 (108 -> 104 aligned): the fixed kind's two links through plain gOt (the original's
// lui/lw at each, where the table's address is hoisted), and the tile read as the layer's
// tiles[i]: loop.c then strength-reduces it into a pointer set after the hoisted constants, as
// the original's addiu $s2 is.
// Group D32 (104 -> 101 aligned): the colour word's high byte and code in locals of each arm (b2,
// c), so the code is ORed with the green, as the original's, and the arms' tails cross-jump from
// the OR on.
// Group D39 (101 -> 86 aligned): the fading grid's row offset written y * h2 in py, not a stepped
// oy. The inner loop hoists the product, and the outer loop then strength-reduces it into a giv
// and makes the hoisted value its copy: the original's oy in $s7 and its per-row copy on the stack
// (sw $s7, 0x18($sp) at the inner loop's entry).
// Group D79 (86 -> 82 aligned): the scene's virtual pinned to $v0, as the original's.
void SceneLayerDraw(SceneLayer *z) {
    int i;
    int x, y;
    int w;
    int ox, oy;
    int px, py;

    if (z->m_mode == 0) {
        return;
    }
    {
        // A workaround (group D79): the virtual pinned to the original's $v0; free, the
        // vtable took $v0 and the function $v1 (86 to 82 aligned)
        register void (*fn)(void *, int) asm("$2") =
            (void (*)(void *, int))gDisplay->m_vt[14].m_func;

        fn((u8 *)gDisplay + gDisplay->m_vt[14].m_delta, z->m_04);
    }
    switch (z->m_mode) {
    case 1: {
        if (!z->m_tiles[0] || !z->m_tiles[1] || !z->m_tiles[2] || !z->m_tiles[3]) {
            break;
        }
        for (i = 0; i < 4; i++) {
            Tile61 *t = ((Tile61 **)z->m_tiles)[i];
            u32 wh;

            y = 0;
            ox = (i % 2) << 6;
            oy = (i / 2) << 6;
            w = t->m_04 - t->m_00 + 1;
            wh = (w & 0xFFFF) | (w << 16);
            do {
                for (x = 0; x < 10; x += 2) {
                    px = z->m_scrollX + (x - 2) * 64 + ox;
                    py = z->m_scrollY + (y - 2) * 64 + oy;

                    u32 *p = (u32 *)gPacketNext;

                    p[0] = 0x04000000;
                    if (z->m_blend & 4) {
                        u32 b2 = z->m_tint[2] << 16;
                        u32 c = (z->m_tint[1] << 8) | 0x66000000;

                        p[1] = b2 | c | z->m_tint[0];
                    } else {
                        u32 b2 = z->m_tint[2] << 16;
                        u32 c = (z->m_tint[1] << 8) | 0x64000000;

                        p[1] = b2 | c | z->m_tint[0];
                    }
                    p[3] = *(u16 *)&t->m_00 | (t->m_02 << 16);
                    p[4] = wh;
                    p[2] = (px & 0xFFFF) | (py << 16);
                    ADD_PRIM61(gOt + OtZ61(1), gPacketNext);
                    gPacketNext += 0x14;
                }
            } while ((y += 2) < 6);
            t->m_06 &= ~0x60;
            t->m_06 |= (*(u16 *)&z->m_blend & 3) << 5;
            {
                u32 *p = (u32 *)gPacketNext;

                p[0] = 0x01000000;
                p[1] = (t->m_06 & 0x1FF) | 0xE1000200;
                ADD_PRIM61(gOt + OtZ61(1), gPacketNext);
                gPacketNext += 8;
            }
        }
        break;
    }
    case 2: {
        u32 *p;
        int w2, ch, h2, ny, nx;

        w = z->m_cellW;
        w2 = w * 2;
        nx = 0x200 / w2 + 1;
        ch = z->m_cellH * 10 >> 4;
        h2 = z->m_cellH * 20 / 16;
        ny = 0x100 / h2 + 2;
        for (y = 0; y < ny; y++) {
            for (x = 0; x < nx; x++) {
                px = z->m_scrollX - w2 + x * w2;
                py = z->m_scrollY - h2 + y * h2;
                u32 x0 = px & 0xFFFF;
                u32 y0 = py << 16;
                u32 x1 = (px + w) & 0xFFFF;
                u32 y1 = (py + ch) << 16;
                u32 x2;
                u32 y2;

                p = (u32 *)gPacketNext;
                p[0] = 0x05000000;
                p[1] = z->m_colours[0].w | 0x28000000;
                p[2] = x0 | y0;
                p[3] = x1 | y0;
                p[4] = x0 | y1;
                p[5] = x1 | y1;
                ADD_PRIM61(gOt + 1, gPacketNext);
                gPacketNext += 0x18;
                x2 = (px + w2) & 0xFFFF;
                p = (u32 *)gPacketNext;
                p[0] = 0x05000000;
                p[1] = z->m_colours[1].w | 0x28000000;
                p[2] = x1 | y0;
                p[3] = x2 | y0;
                p[4] = x1 | y1;
                p[5] = x2 | y1;
                ADD_PRIM61(gOt + 1, gPacketNext);
                gPacketNext += 0x18;
                y2 = (py + h2) << 16;
                p = (u32 *)gPacketNext;
                p[0] = 0x05000000;
                p[1] = z->m_colours[2].w | 0x28000000;
                p[2] = x0 | y1;
                p[3] = x1 | y1;
                p[4] = x0 | y2;
                p[5] = x1 | y2;
                ADD_PRIM61(gOt + 1, gPacketNext);
                gPacketNext += 0x18;
                p = (u32 *)gPacketNext;
                p[0] = 0x05000000;
                p[1] = z->m_colours[3].w | 0x28000000;
                p[2] = x1 | y1;
                p[3] = x2 | y1;
                p[4] = x1 | y2;
                p[5] = x2 | y2;
                ADD_PRIM61(gOt + 1, gPacketNext);
                gPacketNext += 0x18;
            }
        }
        break;
    }
    }
}

/* A frame: the colours faded, the scroll moved and wrapped. */
void SceneLayerUpdate(SceneLayer *z) {
    int w;
    int h;
    int s;

    if (z->m_mode == 0) {
        return;
    }
    if (z->m_mode == 1) {
        if (!z->m_tiles[0] || !z->m_tiles[1] || !z->m_tiles[2] || !z->m_tiles[3]) {
            return;
        }
        w = 0x80;
        h = 0x80;
    } else {
        SceneLayerFade(z);
        w = z->m_cellW * 2;
        h = z->m_cellH * 20 / 16;
    }
    s = 16 / (gTimerFps / 60);
    z->m_scrollX += z->m_speedX << s;
    z->m_scrollY += z->m_speedY << s;
    z->m_scrollX &= w - 1;
    z->m_scrollY %= h;
}

/* The colours faded from one set to the other. */
void SceneLayerFade(SceneLayer *z) {
    int i;
    int f;

    if ((z->m_fade >> 16) < z->m_fadeTime) {
        f = z->m_fade / z->m_fadeTime;
        for (i = 0; i < 4; i++) {
            z->m_colours[i].c[0] =
                z->m_from[i].c[0] + ((z->m_to[i].c[0] - z->m_from[i].c[0]) * f >> 16);
            z->m_colours[i].c[1] =
                z->m_from[i].c[1] + ((z->m_to[i].c[1] - z->m_from[i].c[1]) * f >> 16);
            z->m_colours[i].c[2] =
                z->m_from[i].c[2] + ((z->m_to[i].c[2] - z->m_from[i].c[2]) * f >> 16);
        }
        z->m_fade += gTimerElapsed << 16;
    }
}

Rect61 *func_8008D05C(Rect61 *r, int a, int *b, u16 x, u16 y, u16 w, u16 h) {
    r->m_08 = *b;
    r->m_18 = a;
    func_8008D0A4(r, x, y, w, h);
    return r;
}

void func_8008D0A4(Rect61 *r, u16 x, u16 y, u16 w, u16 h) {
    r->m_00 = x;
    r->m_02 = y;
    r->m_04 = w;
    r->m_06 = h;
    r->m_18 |= 0x18000000;
}

// x and y copied as one word
void PosePositionsCopy(PosePosition *d, PosePosition *s, int n) {
    for (; n != 0; n--) {
        int w = *(int *)&s->m_x;
        u16 h = s->m_z;

        *(int *)&d->m_x = w;
        d->m_z = h;
        d++;
        s++;
    }
}

void PosePositionsClear(PosePosition *d, int n) {
    for (; n != 0; n--) {
        *(int *)&d->m_x = 0;
        d->m_z = 0;
        d++;
    }
}

void PoseAnglesCopy(PoseAngles *d, PoseAngles *s, int n) {
    for (; n != 0; n--) {
        *d++ = *s++;
    }
}

void PoseAnglesClear(PoseAngles *d, int n) {
    for (; n != 0; n--) {
        *(int *)d++ = 0;
    }
}
