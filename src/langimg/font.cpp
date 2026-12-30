#include "langimg/font.h"
#include "common.h"
#include "langimg/frame.h"
#include "langimg/loading.h"
#include "langimg/ui.h"
#include "langimg/vrm.h"
#include "match.h"
#include <libgpu.h>
#include <string.h>

// A word stored anywhere
struct PackedUInt {
  u32 v;
} __attribute__((packed));

void Font::SetKerning(u16 a, u16 b) {
  if (this) {
    m_kern = a;
    m_kernScale = b;
  }
}

/* The value of the pair (a, b), or 0. */
int Font::KernPair(u8 a, u8 b) {
  int i;
  FontPair *e = m_pairList;

  for (i = 0; i < m_pairs; i++) {
    if (e[i].m_first == a && e[i].m_second == b) {
      return e[i].m_kern;
    }
  }
  return 0;
}

/* A string's width with its kerning, up to the end of its line. */
// Walked through a copy of the string, so the string isn't kept in $a1 and the
// previous character takes $a3, as the original; the space's glyph through a
// pointer to it (its width read as m_glyphs[i].m_width hoists &m_glyphs out of
// the loop: 8 off), and the glyph's spacing as in Font::TextSizeKerned (see
// there).
int Font::LineWidthKerned(const char *s) {
  u8 prev = 0;
  int w = 0;
  int c;
  const char *p = s;

  while ((c = *p++) != 0) {
    switch (c) {
    case '\n':
      return w;
    case '\t':
      w += m_space * 2;
      break;
    case ' ':
      if (m_first <= ' ') {
        FontGlyph *g = &m_glyphs[c - m_first];

        w += g->m_width + (s_spacing == -1 ? m_spacing : s_spacing);
      } else {
        w += m_space;
      }
      break;
    default: {
      u8 i = c - m_first;

      if (i < m_count) {
        FontGlyph *g;

        if (m_pairs) {
          if (m_kern) {
            int table = ((m_count * m_count) & ~3) + 4; // its size in bytes

            if (prev) {
              s8 *kt = m_kerns;

              w += kt[prev - m_first + m_count * i];
            }
            g = &m_glyphs[i] + (table >> 2);
          } else {
            if (prev) {
              w += KernPair(prev, c);
            }
            g = &m_glyphs[i] + m_pairs;
          }
        } else {
          if (m_kernScale != 0xFFFF && prev) {
            int k = gKernTables->Table(m_kern)->Get(prev, c);

            if (k) {
              w += (short)(k * m_height) / m_kernScale;
            }
          }
          g = &m_glyphs[i];
        }
        w += g->m_width + (!(s_spacing != -1) ? m_spacing : s_spacing);
      }
      prev = c;
    }
    }
  }
  return w;
}

/* A text's size, every line: its widest line's width in the top half and its
 * height in the bottom, and the first line's width. */
// Walked through a copy of the string (it isn't kept in $a1 then, so the
// previous character goes to $t0, not $a1), and the glyph's spacing as
// `!(Font::s_spacing != -1) ? f->m_04 : Font::s_spacing`: with `!=` and the
// arms the other way round (or `==`), the branch's slot stays empty and the arm
// after it ends in a jump; this way reorg fills the slot from the other arm, as
// the original does.
int Font::TextSizeKerned(const char *s, u32 *size, short *first) {
  u8 prev = 0;
  u16 w = 0;
  u16 h = 0;
  u16 max = 0;
  int c;
  const char *p = s;

  if (first) {
    *first = 0;
  }
  while ((c = *p++) != 0) {
    switch (c) {
    case '\n':
      h += m_height + (s8)m_lineGap;
      if (first && !*first) {
        *first = w;
      }
      if (max < w) {
        max = w;
      }
      w = 0;
      break;
    case '\t':
      w += m_space * 2;
      break;
    case ' ':
      if (m_first <= ' ') {
        FontGlyph *g = &m_glyphs[c - m_first];

        w += g->m_width + (s_spacing == -1 ? m_spacing : s_spacing);
      } else {
        w += m_space;
      }
      break;
    default: {
      u8 i = c - m_first;

      if (i < m_count) {
        FontGlyph *g;

        if (m_pairs) {
          if (m_kern) {
            int table = ((m_count * m_count) & ~3) + 4; // its size in bytes

            if (prev) {
              s8 *kt = m_kerns;

              w += kt[prev - m_first + m_count * i];
            }
            g = &m_glyphs[i] + (table >> 2);
          } else {
            if (prev) {
              w += KernPair(prev, c);
            }
            g = &m_glyphs[i] + m_pairs;
          }
        } else {
          if (m_kernScale != 0xFFFF && prev) {
            int k = gKernTables->Table(m_kern)->Get(prev, c);

            if (k) {
              w += (short)(k * m_height) / m_kernScale;
            }
          }
          g = &m_glyphs[i];
        }
        w += g->m_width + (!(s_spacing != -1) ? m_spacing : s_spacing);
      }
      prev = c;
    }
    }
  }
  h += m_height;
  if (first && !*first) {
    *first = w;
  }
  if (max < w) {
    max = w;
  }
  *size = max << 16 | h;
  return 1;
}

/* A text drawn at x, y with kerning, line by line: aligned by s_flags's
 * flags (measured first), a sprite each glyph; its place and size to
 * s_box, its size returned (width in the low half). */
// The original's registers come from global alloc's order: each case advances
// the pen and the line width itself (as TextSizeKerned's cases add to the
// width; the jump pass merges the three copies after allocation, but their
// references count), which puts the line width above &p[2]'s giv, so it takes
// $fp and the giv is spilled to 0x5C as in the original (one shared add after
// the switch: 309 off); gOt read plainly
// (the one-element table's split address took a reload register and put every
// later reload in $t0/$t1 the other way round); the space's and the glyph's
// sprites one glyph variable (it then conflicts with the space's width in $a1
// and takes $a2), the space's words in the glyph's order; case 2's position as
// one expression (its tail shared with case 1's); the last packet's mode and
// tpage in locals. The last packet's next pointer: a copy of p made opaque
// after the last ADD_PRIM (OPAQUE keeps CSE from folding it into p), as the
// original copies it after the asm's last swl, and a DELAY_SLOT_BARRIER() after
// it. The asm's temporaries then take $a1/$a2 only with $v0 held across it (in
// the original $v0 still holds the packet's mode word there): a workaround, the
// word copied into a $v0 register variable read after the asm (KEEP_LIVE). The
// word's pseudo dies in the copy, so local alloc gives it $v0 and the copy is
// deleted; pinning the word itself to $v0 changes sched1's order and the
// constants' registers. The kerning's add in a `do` is a workaround, not the
// original's shape (its loop weight raises the glyph index; without: 46 off):
// docs/decomp.md, "Loop-note workarounds".
int Font::DrawKerned(const char *t, int x, int y) {
  Font *f = this;
  const char *s;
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
  pal = (s_palette != -1 ? s_palette : f->m_palette) << 16;
  col = s_primColour;
  flags = s_flags;
  mode = s_mode;
  sp = s_spacing;
  s = t;
  if (!flags) {
    cx = x;
    cy = y;
  } else {
    f->TextSizeKerned(s, &size, &first);
    cy = y;
    w = size >> 16;
    h = size & 0xFFFF;
    switch ((u32)(flags & ALIGN_MASK)) {
    case ALIGN_LEFT:
      cx = x;
      break;
    case ALIGN_CENTRE:
      cx = x + (w >> 1) - (first >> 1);
      break;
    case ALIGN_RIGHT:
      cx = x + (w - first);
      break;
    }
    if (flags & (ANCHOR_X_MIDDLE | ANCHOR_X_RIGHT)) {
      int d = w;

      if (flags & ANCHOR_X_MIDDLE) {
        d >>= 1;
      }
      cx -= d;
    }
    if (flags & (ANCHOR_Y_MIDDLE | ANCHOR_Y_BOTTOM)) {
      int d = h;

      if (flags & ANCHOR_Y_MIDDLE) {
        d >>= 1;
      }
      cy = y - d;
    }
  }
  x0 = cx;
  y0 = cy;
  lh = f->m_height + (s8)f->m_lineGap;
  p = (u32 *)gPacketNext;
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
      switch ((u32)(flags & ALIGN_MASK)) {
      case ALIGN_LEFT:
        cx = x;
        break;
      case ALIGN_CENTRE:
        cx = x + ((w >> 1) - (f->LineWidthKerned(s) >> 1));
        break;
      case ALIGN_RIGHT:
        cx = x + (w - f->LineWidthKerned(s));
        break;
      }
      switch (flags & ANCHOR_X_MASK) {
      case ANCHOR_X_MIDDLE:
        cx -= w >> 1;
        break;
      case ANCHOR_X_RIGHT:
        cx -= w;
        break;
      }
      if (maxw < lw) {
        maxw = lw;
      }
      lw = 0;
      break;
    case '\t':
      adv = f->m_space * 2;
      cx += adv;
      lw += adv;
      break;
    case ' ':
      if (f->m_first <= ' ') {
        g = &f->m_glyphs[c - f->m_first];

        p[0] = 0x04000000;
        p[1] = col | (GPU_SPRT << GPU_CODE_SHIFT);
        p[3] = g->m_uv | pal;
        p[4] = g->m_width | f->m_height << 16;
        p[2] = (cx & 0xFFFF) | cy << 16;
        ADD_PRIM(ot + 1, p);
        p += 5;
        adv = g->m_width;
      } else {
        adv = f->m_space;
      }
      adv += spc;
      cx += adv;
      lw += adv;
      break;
    default: {
      u8 i = c - f->m_first;

      if (i >= f->m_count) {
        break;
      }
      if (f->m_pairs) {
        if (f->m_kern) {
          int table = ((f->m_count * f->m_count) & ~3) + 4; // its size in bytes

          if (prev) {
            s8 *kt = f->m_kerns;

            do {
              cx += kt[prev - f->m_first + f->m_count * i];
            } while (0);
          }
          g = &f->m_glyphs[i] + (table >> 2);
        } else {
          if (prev) {
            cx += f->KernPair(prev, c);
          }
          g = &f->m_glyphs[i] + f->m_pairs;
        }
      } else {
        if (f->m_kernScale != 0xFFFF && prev) {
          int k = gKernTables->Table(f->m_kern)->Get(prev, c);

          if (k) {
            cx += k * f->m_height / f->m_kernScale;
          }
        }
        g = &f->m_glyphs[i];
      }
      p[0] = 0x04000000;
      p[1] = col | (GPU_SPRT << GPU_CODE_SHIFT);
      p[3] = g->m_uv | pal;
      p[4] = g->m_width | f->m_height << 16;
      p[2] = (cx & 0xFFFF) | cy << 16;
      ADD_PRIM(ot + 1, p);
      adv = g->m_width + spc;
      p += 5;
      cx += adv;
      lw += adv;
      break;
    }
    }
    prev = c;
  }
  {
    u32 md = (mode & MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
    u32 tp = f->m_tpage & 0x19F;

    p[1] = (tp | md) | (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
  }
  p[0] = 0x01000000;
  ADD_PRIM(ot + 1, p);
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
  u32 v = (mode & MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT |
          (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
  p[1] = v;
  {
    // a copy of p, made opaque after ADD_PRIM; $v0 held across it (see above)
    u32 *q = p;
    register u32 hold asm("$2") = v;

    gPacketNext = (u8 *)p;
    ADD_PRIM(gOt + 1, p);
    KEEP_LIVE(hold);
    OPAQUE(q);
    DELAY_SLOT_BARRIER();
    s_box.x = x0;
    s_box.y = y0;
    gPacketNext = (u8 *)(q + 2);
  }
  s_box.w = w;
  s_box.h = h;
  return w | h << 16;
}

/* A text drawn at x, y (aligned by s_flags's flags): a sprite each glyph,
 * code 1 and three bytes its colour, code 2 and a byte an icon; the box it
 * took to r. */
// The loop is entered at its test (`goto next`, the test at the bottom): a
// jump into a loop from outside makes loop.c leave it alone, so the packets'
// constants stay inside it as in the original, while global alloc still weighs
// its references by the loop's depth (its registers $t5-$t9 and $s0 by
// priority: first, sp, ys, space, pal, x0). As a `while`/`for`/`do` entered
// at its top, loop.c hoists the constants. Code 1's colour stays in a
// do { } while (0) (a workaround, docs/decomp.md, "Loop-note workarounds"):
// without its notes sched moves the skip's add into the load's delay slot and
// the lui after it (4 off). The glyph through a pointer to it (as gl[i] the
// index goes first in the addu). The icon's closing packet sets its mode word
// before its tag; the last packet's two halves in locals put the mode in $a0.
// The string copied to a local past the font's test (the parameter stays in
// $a1); the icon's corner bytes read into locals first; the spacing as two
// loads, then `sp = fs; if (e != -1) sp = e;`; the last glyph set first and the
// height's word last (they are spilled in the original's slots).
void Font::Draw(const char *text, int x, int y, short *r) {
  const char *str = text;
  int h;
  int x0;
  const char *s;

  if (!this) {
    return;
  }
  h = m_height;
  s = str;
  if (s) {
    int flags = s_flags;
    u32 *gl;
    int hy, col, first, last, sp, pal, ys, space;
    u_long *ot;
    u32 *p;
    int c;
    int e;
    int fs;

    if (flags & (ANCHOR_X_MIDDLE | ANCHOR_X_RIGHT)) {
      int w = TextWidth(s);

      if (flags & ANCHOR_X_MIDDLE) {
        w >>= 1;
      }
      x -= w;
    }
    if (flags & (ANCHOR_Y_MIDDLE | ANCHOR_Y_BOTTOM)) {
      int d = (flags & ANCHOR_Y_MIDDLE) ? h >> 1 : h;

      y -= d;
    }
    x0 = x;
    first = m_first;
    last = first + m_count - 1;
    gl = m_glyphWords;
    col = s_primColour;
    hy = m_height << 16;
    space = m_space;
    e = s_spacing;
    fs = m_spacing;
    ys = y << 16;
    pal = (s_palette != -1 ? s_palette : m_palette) << 16;
    col |= (GPU_SPRT << GPU_CODE_SHIFT);
    sp = fs;
    if (e != -1) {
      sp = e;
    }
    space += sp;
    ot = gOt;
    ot += 1;
    p = (u32 *)gPacketNext;
    goto next;
    for (;;) {
      if (c >= first && c <= last) {
        u32 *gp = &gl[c - first];
        int g;
        int w;

        g = *gp; // its UV in the low half, its width above
        p[0] = 0x04000000;
        p[1] = col;
        p[2] = (x & 0xFFFF) | ys;
        p[3] = (g & 0xFFFF) | pal;
        w = (g >> 16) & 0xFF;
        p[4] = w | hy;
        ADD_PRIM(ot, p);
        p += 5;
        x += w + sp;
      } else if (c == ' ') {
        x += space;
      } else if (c == CHAR_COLOUR) {
        // the do's loop notes: a workaround (see above)
        do {
          col = (GPU_SPRT << GPU_CODE_SHIFT);
          col |= ((PackedUInt *)(s - 1))->v >> 8;
        } while (0);
        s += 3;
      } else if (c == CHAR_ICON) {
        VrmTexture *m = (VrmTexture *)gVrmTable[*s++]; // an icon

        p[0] = 0x04000000;
        if (m) {
          int w, mh;
          int r0 = m->m_u1;
          int l0 = m->m_u0;
          int b0 = m->m_v2;
          int t0 = m->m_v0;

          p[1] = (GPU_SPRT << GPU_CODE_SHIFT) | 0x808080; // the neutral colour
          p[3] = *(u16 *)m | m->m_clut << 16;
          w = r0 - l0 + 1;
          mh = b0 - t0 + 1;
          p[4] = (w & 0xFFFF) | mh << 16;
          p[2] = (x & 0xFFFF) | (ys + ((m_height - mh) >> 1 << 16));
          ADD_PRIM(ot, p);
          p += 5;
          x += w + 1;
          p[1] = (m->m_tpage & 0x19F) |
                 (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
          p[0] = 0x01000000;
          ADD_PRIM(ot, p);
          p += 2;
        }
      }
    next:
      c = *s++;
      if (c == 0) {
        break;
      }
    }
    {
      u32 md = (s_mode & MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
      u32 tp = m_tpage & 0x19F;

      p[1] = (tp | md) | (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    }
    p[0] = 0x01000000;
    ADD_PRIM(ot, p);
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

/* A string's width: glyphs, spaces, a skipped code, icons. The string goes
 * through OPAQUE first: the original copies it out of $a1 at the entry and
 * tests and walks the copy, the width in $a1. A plain copy is coalesced with
 * the parameter (or CSE has the tests read the parameter), and the width then
 * skips $a1, which the parameter prefers. The loop is entered at its test, at
 * the bottom, as Font::Draw's (see there); the glyph through a pointer
 * to it (gl[k] adds the index first: 1 off). */
int Font::TextWidth(const char *str) {
  const char *s = str;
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
  space = m_space;
  first = m_first;
  last = first + m_count - 1;
  gl = m_glyphs;
  sp = m_spacing;
  if (s_spacing != -1) {
    sp = s_spacing;
  }
  space += sp;
  goto next;
  for (;;) {
    if (c >= first && c <= last) {
      FontGlyph *g = &gl[c - first];

      w += sp;
      w += g->m_width;
    } else if (c == ' ') {
      w += space;
    } else if (c == CHAR_COLOUR) {
      s += 3;
    } else if (c == CHAR_ICON) {
      VrmTexture *i = (VrmTexture *)gVrmTable[*s++]; // an icon

      w++;
      w += i->m_u1 - i->m_u0;
    }
  next:
    if ((c = *s++) == 0) {
      break;
    }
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
  if (!Font::s_blinkFalling) {
    Font::s_blinkGrey += 32;
    if (Font::s_blinkGrey > 128) {
      Font::s_blinkFalling = 1;
    }
  } else {
    Font::s_blinkGrey -= 32;
    if (Font::s_blinkGrey < 0) {
      Font::s_blinkFalling = 0;
    }
  }
}

// The ordering table entry z, or the last one (compared as len > z, z in a
// register)
static inline int OtClampZ(int z) {
  return gOtBuffer->m_len > z ? z : gOtBuffer->m_len - 1;
}

// A constant fold can't move to the outside of an expression: an inline call.
// Written plainly, (b << 16) | ((g << 8) | (GPU_SPRT << GPU_CODE_SHIFT)) | r
// has the code ored into b << 16 first.
static inline u32 NoFold(u32 k) { return k; }

// A sprite's colour and code from the mode's flags: Font::s_colour's three
// bytes, or Font::s_grey's grey (by the flags' low bits, one or two of its
// channels); GPU_SEMI_TRANS in the semi-transparent code
static inline void SetSpriteColour(u32 *p) {
  u8 m = Font::s_mode;

  if (m & Font::MODE_COLOUR) {
    if (m & Font::MODE_SEMI_TRANS) {
      p[1] = (((u8 *)&Font::s_colour)[2] << 16) |
             ((((u8 *)&Font::s_colour)[1] << 8) |
              NoFold(((GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT))) |
             *(u8 *)&Font::s_colour;
    } else {
      p[1] = (((u8 *)&Font::s_colour)[2] << 16) |
             ((((u8 *)&Font::s_colour)[1] << 8) |
              NoFold((GPU_SPRT << GPU_CODE_SHIFT))) |
             *(u8 *)&Font::s_colour;
    }
  } else if (m & Font::MODE_SEMI_TRANS) {
    p[1] = (Font::s_grey << 16) |
           ((Font::s_grey << 8) |
            NoFold(((GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT))) |
           Font::s_grey;
  } else {
    switch (m & Font::MODE_RATE_MASK) {
    case 0:
      p[1] = (Font::s_grey << 16) |
             ((Font::s_grey << 8) | NoFold((GPU_SPRT << GPU_CODE_SHIFT))) |
             Font::s_grey;
      break;
    case 1:
      p[1] = (Font::s_grey << 8) |
             (Font::s_grey | NoFold((GPU_SPRT << GPU_CODE_SHIFT)));
      break;
    case 2:
      p[1] = (Font::s_grey << 8) | NoFold((GPU_SPRT << GPU_CODE_SHIFT));
      break;
    case 3:
      p[1] = (Font::s_grey << 16) | NoFold((GPU_SPRT << GPU_CODE_SHIFT));
      break;
    }
  }
}

/* A text in the font's fixed width ('W''s), each glyph centred in its cell,
 * aligned by s_flags's flags; the n-th character is the one being edited:
 * *a's choice put in the text
 * (*a set from it first unless *b is -1 or n), blinking when flag 0x8000 is
 * set. *b = n. */
int Font::DrawEditing(char *t, int x, int y, int n, s8 *a, int *b) {
  int grey;
  short cy;
  int wd;
  int pal;
  u8 prev = 0;
  char *s;
  short cx;
  short i;
  int c;
  FontGlyph *g;

  pal = (s_palette != -1 ? s_palette : m_palette) << 16;
  g = &m_glyphs['W' - m_first];
  wd = g->m_width;
  s = t;

  if (!s_flags) {
    cx = x;
    cy = y;
  } else {
    short w = strlen(s) * wd;
    int h;
    int flags;

    cx = x;
    cy = y;
    flags = s_flags;
    h = m_height;
    if (flags & (ANCHOR_X_MIDDLE | ANCHOR_X_RIGHT)) {
      int d = w;

      if (flags & ANCHOR_X_MIDDLE) {
        d = w >> 1;
      }
      cx -= d;
    }
    if ((flags = s_flags) & 0x300) {
      int d = h;

      if (flags & ANCHOR_Y_MIDDLE) {
        d >>= 1;
      }
      cy -= d;
    }
  }
  i = 0;
  grey = s_grey;
  while ((c = *s++) != 0) {
    if (i == n) {
      if (*b != -1 && *b != n) {
        *a = FontToSymbol(c);
      }
      c = (u8)FontFromSymbol(*a);
      s[-1] = c;
      if (s_flags & BLINK_EDITING) {
        s_grey = s_blinkGrey + 0x40;
      }
    }
    switch (c) {
    case '\t':
    case '\n':
      break;
    case ' ':
      if (m_first <= ' ') {
        u32 *p = (u32 *)gPacketNext;

        g = &m_glyphs[c - m_first];

        p[0] = 0x04000000;
        SetSpriteColour(p);
        p[3] = g->m_uv | pal;
        p[4] = g->m_width | m_height << 16;
        p[2] = ((cx - (g->m_width >> 1)) & 0xFFFF) | cy << 16;
        ADD_PRIM(gOt + OtClampZ(1), gPacketNext);
        i++;
        gPacketNext += 5 * 4;
        cx += m_spacing + wd;
      } else {
        i++;
        cx += m_space;
      }
      break;
    default: {
      u8 k = c - m_first;

      if (k < m_count) {
        u32 *p;

        if (m_pairs) {
          if (m_kern) {
            int table = ((m_count * m_count) & ~3) + 4; // its size in bytes

            if (prev) {
              s8 *kt = m_kerns;

              cx += kt[prev - m_first + m_count * k];
            }
            g = &m_glyphs[k] + (table >> 2);
          } else {
            if (prev) {
              cx += KernPair(prev, c);
            }
            g = &m_glyphs[k] + m_pairs;
          }
        } else {
          g = &m_glyphs[k];
        }
        p = (u32 *)gPacketNext;
        p[0] = 0x04000000;
        SetSpriteColour(p);
        p[3] = g->m_uv | pal;
        p[4] = g->m_width | m_height << 16;
        p[2] = ((cx - (g->m_width >> 1)) & 0xFFFF) | cy << 16;
        ADD_PRIM(gOt + OtClampZ(1), gPacketNext);
        i++;
        gPacketNext += 5 * 4;
        cx += m_spacing + wd;
      }
      prev = c;
    }
    }
    s_grey = grey;
  }
  m_tpage &= ~GPU_DRAW_RATE;
  m_tpage |= (s_mode & MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
  {
    u32 *p = (u32 *)gPacketNext;
    int len;
    int z;

    p[0] = 0x01000000;
    p[1] =
        (m_tpage & 0x1FF) | (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    len = gOtBuffer->m_len;
    z = 1;
    if (!(len > z)) {
      z = len - 1;
    }
    ADD_PRIM(gOt + z, gPacketNext);
    gPacketNext += 2 * 4;
  }
  *b = n;
  return 1;
}

// The compare tree (0x1000 first, then below 0x1001, then 0) comes with the
// switch on an unsigned value and a third empty case, which keeps GCC from
// dropping the empty case 0x1000; the four arguments are passed through to
// Font::DrawKerned
int Font::DrawText(const char *t, int x, int y) {
  int r;

  s_box.w = 0;
  s_box.h = 0;
  s_box.x = 0;
  s_box.y = 0;
  r = 0;
  switch ((u32)(s_flags & DRAWER_MASK)) {
  case DRAWER_KERNED:
    r = DrawKerned(t, x, y);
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
  u8 f = Font::s_mode;
  int c = Font::s_colour;

  if (f & Font::MODE_COLOUR) {
    c &= (f & Font::MODE_SEMI_TRANS) ? 0x2FFFFFF : 0xFFFFFF;
  } else if (f & Font::MODE_SEMI_TRANS) {
    c = ((GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) | (Font::s_grey << 16) |
        (Font::s_grey << 8) | Font::s_grey;
  } else {
    f &= Font::MODE_RATE_MASK;
    switch (f) {
    case 0:
      c = (Font::s_grey << 16) | (Font::s_grey << 8) | Font::s_grey;
      break;
    case 1:
      c = Font::s_grey;
      break;
    case 2:
      c = Font::s_grey << 8;
      break;
    case 3:
      c = Font::s_grey << 16;
      break;
    }
  }
  Font::s_primColour = c;
}

KeyTable::KeyTable() {
  m_keys = 0;
  m_count = 0;
}

KeyTable::~KeyTable() { this->Free(); }

void KeyTable::Free() {
  int i;

  for (i = 0; i < m_count; i++) {
    RemoveAt(i);
  }
  if (m_keys) {
    delete[] m_keys;
    m_keys = 0;
  }
  if (m_values) {
    delete[] m_values;
    m_values = 0;
  }
  m_count = 0;
}

void KeyTable::Alloc(int n) {
  if (n > 0) {
    m_keys = new Font *[n];
    m_values = new int[n];
    if (m_keys) {
      memset(m_keys, 0, n * 4);
      m_count = n;
    }
  }
}

int KeyTable::Add(Font *k, int v) {
  int i;

  Find(k);
  i = FirstFree();
  if (i != -1) {
    m_keys[i] = k;
    m_values[i] = v;
  }
  return i;
}

void KeyTable::RemoveAt(int i) {
  if (i >= 0 && i < m_count) {
    m_keys[i] = 0;
  }
}

/* The fonts' settings, this file's .data (0x800C89D0), and the fonts' table.
 */
int Font::s_flags = 0;
u8 Font::s_mode = 0;
u8 Font::s_grey = 0;
int Font::s_colour = 0;
int Font::s_primColour = 0;
int Font::s_spacing = -1;
short Font::s_palette = -1;
KeyTable *gFontTable = 0;
int Font::s_blinkGrey = 0;
int Font::s_blinkFalling = 0;

/* The file's .sbss (0x800CBCD8-0x800CBCE0; docs/data_map.md, ".bss"): the last
 * text's box */
RECT Font::s_box;
