#include "langimg/font.h"
#include "common.h"
#include "langimg/frame.h"
#include "langimg/ui.h"
#include "langimg/vrm.h"
#include "match.h"
#include <libgpu.h>
#include <string.h>

// A word stored anywhere
struct PackedUInt {
  u32 word;
} __attribute__((packed));

void Font::SetKerning(u16 table, u16 scale) {
  if (this) {
    m_kern = table;
    m_kernScale = scale;
  }
}

/* The value of the pair (a, b), or 0. */
int Font::KernPair(u8 first, u8 second) {
  int i;
  FontPair *pairs = m_pairList;

  for (i = 0; i < m_pairs; i++) {
    if (pairs[i].m_first == first && pairs[i].m_second == second) {
      return pairs[i].m_kern;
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
int Font::LineWidthKerned(const char *text) {
  u8 prev = 0;
  int width = 0;
  int character;
  const char *cursor = text;

  while ((character = *cursor++) != 0) {
    switch (character) {
    case '\n':
      return width;
    case '\t':
      width += m_space * FONT_TAB_SPACES;
      break;
    case ' ':
      if (m_first <= ' ') {
        FontGlyph *glyph = &m_glyphs[character - m_first];

        width += glyph->m_width +
                 (s_spacing == FONT_DEFAULT ? m_spacing : s_spacing);
      } else {
        width += m_space;
      }
      break;
    default: {
      u8 i = character - m_first;

      if (i < m_count) {
        FontGlyph *glyph;

        if (m_pairs) {
          if (m_kern) {
            int table = ((m_count * m_count) & ~3) + 4; // its size in bytes

            if (prev) {
              s8 *kerns = m_kerns;

              width += kerns[prev - m_first + m_count * i];
            }
            glyph = &m_glyphs[i] + (table >> 2);
          } else {
            if (prev) {
              width += KernPair(prev, character);
            }
            glyph = &m_glyphs[i] + m_pairs;
          }
        } else {
          if (m_kernScale != FONT_KERN_NONE && prev) {
            int kerning =
                KernTables::Get()->Table(m_kern)->Get(prev, character);

            if (kerning) {
              width += (short)(kerning * m_height) / m_kernScale;
            }
          }
          glyph = &m_glyphs[i];
        }
        width += glyph->m_width +
                 (!(s_spacing != FONT_DEFAULT) ? m_spacing : s_spacing);
      }
      prev = character;
    }
    }
  }
  return width;
}

/* A text's size, every line: its widest line's width in the top half and its
 * height in the bottom, and the first line's width. */
// Walked through a copy of the string (it isn't kept in $a1 then, so the
// previous character goes to $t0, not $a1), and the glyph's spacing as
// `!(Font::s_spacing != -1) ? f->m_04 : Font::s_spacing`: with `!=` and the
// arms the other way round (or `==`), the branch's slot stays empty and the arm
// after it ends in a jump; this way reorg fills the slot from the other arm, as
// the original does.
int Font::TextSizeKerned(const char *text, u32 *size, short *first) {
  u8 prev = 0;
  u16 width = 0;
  u16 height = 0;
  u16 maxWidth = 0;
  int character;
  const char *cursor = text;

  if (first) {
    *first = 0;
  }
  while ((character = *cursor++) != 0) {
    switch (character) {
    case '\n':
      height += m_height + (s8)m_lineGap;
      if (first && !*first) {
        *first = width;
      }
      if (maxWidth < width) {
        maxWidth = width;
      }
      width = 0;
      break;
    case '\t':
      width += m_space * FONT_TAB_SPACES;
      break;
    case ' ':
      if (m_first <= ' ') {
        FontGlyph *glyph = &m_glyphs[character - m_first];

        width += glyph->m_width +
                 (s_spacing == FONT_DEFAULT ? m_spacing : s_spacing);
      } else {
        width += m_space;
      }
      break;
    default: {
      u8 i = character - m_first;

      if (i < m_count) {
        FontGlyph *glyph;

        if (m_pairs) {
          if (m_kern) {
            int table = ((m_count * m_count) & ~3) + 4; // its size in bytes

            if (prev) {
              s8 *kerns = m_kerns;

              width += kerns[prev - m_first + m_count * i];
            }
            glyph = &m_glyphs[i] + (table >> 2);
          } else {
            if (prev) {
              width += KernPair(prev, character);
            }
            glyph = &m_glyphs[i] + m_pairs;
          }
        } else {
          if (m_kernScale != FONT_KERN_NONE && prev) {
            int kerning =
                KernTables::Get()->Table(m_kern)->Get(prev, character);

            if (kerning) {
              width += (short)(kerning * m_height) / m_kernScale;
            }
          }
          glyph = &m_glyphs[i];
        }
        width += glyph->m_width +
                 (!(s_spacing != FONT_DEFAULT) ? m_spacing : s_spacing);
      }
      prev = character;
    }
    }
  }
  height += m_height;
  if (first && !*first) {
    *first = width;
  }
  if (maxWidth < width) {
    maxWidth = width;
  }
  *size = maxWidth << 16 | height;
  return 1;
}

/* A text drawn at x, y with kerning, line by line: aligned by s_flags's
 * flags (measured first), a sprite each glyph; its place and size to
 * s_box, its size returned (width in the low half). */
// The original's registers come from global alloc's order: each case advances
// the pen and the line width itself (as TextSizeKerned's cases add to the
// width; the jump pass merges the three copies after allocation, but their
// references count), which puts the line width above &packet[2]'s giv, so it
// takes $fp and the giv is spilled to 0x5C as in the original (one shared add
// after the switch: 309 off); gOt read plainly (the one-element table's split
// address took a reload register and put every later reload in $t0/$t1 the
// other way round); the space's and the glyph's sprites one glyph variable (it
// then conflicts with the space's width in $a1 and takes $a2), the space's
// words in the glyph's order; case 2's position as one expression (its tail
// shared with case 1's); the last packet's mode and tpage in locals. The last
// packet's next pointer: a copy of packet made opaque after the last ADD_PRIM
// (OPAQUE keeps CSE from folding it into packet), as the original copies it
// after the asm's last swl, and a DELAY_SLOT_BARRIER() after it. The asm's
// temporaries then take $a1/$a2 only with $v0 held across it (in the original
// $v0 still holds the packet's mode word there): a workaround, the word copied
// into a $v0 register variable read after the asm (KEEP_LIVE). The word's
// pseudo dies in the copy, so local alloc gives it $v0 and the copy is deleted;
// pinning the word itself to $v0 changes sched1's order and the constants'
// registers. The kerning's add in a `do` is a workaround, not the original's
// shape (its loop weight raises the glyph index; without: 46 off):
// docs/decomp.md, "Loop-note workarounds".
int Font::DrawKerned(const char *text, int x, int y) {
  Font *font = this;
  const char *cursor;
  int penY, width, height, boxX, boxY, maxWidth, maxHeight, lineHeight, palette,
      flags, mode, spacing;
  int spacingSetting, colour, penX;
  u8 prev;
  int lineWidth;
  short first;
  u32 size;
  u32 *packet;
  u_long *orderingTable;
  int character;

  prev = 0;
  lineWidth = 0;
  maxWidth = 0;
  maxHeight = 0;
  first = 0;
  palette = (s_palette != FONT_DEFAULT ? s_palette : font->m_palette) << 16;
  colour = s_primColour;
  flags = s_flags;
  mode = s_mode;
  spacingSetting = s_spacing;
  cursor = text;
  if (!flags) {
    penX = x;
    penY = y;
  } else {
    font->TextSizeKerned(cursor, &size, &first);
    penY = y;
    width = size >> 16;
    height = size & 0xFFFF;
    switch ((u32)(flags & ALIGN_MASK)) {
    case ALIGN_LEFT:
      penX = x;
      break;
    case ALIGN_CENTRE:
      penX = x + (width >> 1) - (first >> 1);
      break;
    case ALIGN_RIGHT:
      penX = x + (width - first);
      break;
    }
    if (flags & (ANCHOR_X_MIDDLE | ANCHOR_X_RIGHT)) {
      int offset = width;

      if (flags & ANCHOR_X_MIDDLE) {
        offset >>= 1;
      }
      penX -= offset;
    }
    if (flags & (ANCHOR_Y_MIDDLE | ANCHOR_Y_BOTTOM)) {
      int offset = height;

      if (flags & ANCHOR_Y_MIDDLE) {
        offset >>= 1;
      }
      penY = y - offset;
    }
  }
  boxX = penX;
  boxY = penY;
  lineHeight = font->m_height + (s8)font->m_lineGap;
  packet = (u32 *)gPacketNext;
  orderingTable = gOt;
  if (spacingSetting != FONT_DEFAULT) {
    spacing = spacingSetting;
  } else {
    spacing = font->m_spacing;
  }
  while ((character = *cursor++) != 0) {
    int advance;
    FontGlyph *glyph;

    switch (character) {
    case '\n':
      penY += lineHeight;
      switch ((u32)(flags & ALIGN_MASK)) {
      case ALIGN_LEFT:
        penX = x;
        break;
      case ALIGN_CENTRE:
        penX = x + ((width >> 1) - (font->LineWidthKerned(cursor) >> 1));
        break;
      case ALIGN_RIGHT:
        penX = x + (width - font->LineWidthKerned(cursor));
        break;
      }
      switch (flags & ANCHOR_X_MASK) {
      case ANCHOR_X_MIDDLE:
        penX -= width >> 1;
        break;
      case ANCHOR_X_RIGHT:
        penX -= width;
        break;
      }
      if (maxWidth < lineWidth) {
        maxWidth = lineWidth;
      }
      lineWidth = 0;
      break;
    case '\t':
      advance = font->m_space * FONT_TAB_SPACES;
      penX += advance;
      lineWidth += advance;
      break;
    case ' ':
      if (font->m_first <= ' ') {
        glyph = &font->m_glyphs[character - font->m_first];

        packet[0] = 4 << GPU_TAG_LEN_SHIFT;
        packet[1] = colour | (GPU_SPRT << GPU_CODE_SHIFT);
        packet[3] = glyph->m_uv | palette;
        packet[4] = glyph->m_width | font->m_height << 16;
        packet[2] = (penX & 0xFFFF) | penY << 16;
        ADD_PRIM(orderingTable + 1, packet);
        packet += 5;
        advance = glyph->m_width;
      } else {
        advance = font->m_space;
      }
      advance += spacing;
      penX += advance;
      lineWidth += advance;
      break;
    default: {
      u8 i = character - font->m_first;

      if (i >= font->m_count) {
        break;
      }
      if (font->m_pairs) {
        if (font->m_kern) {
          int table =
              ((font->m_count * font->m_count) & ~3) + 4; // its size in bytes

          if (prev) {
            s8 *kerns = font->m_kerns;

            do {
              penX += kerns[prev - font->m_first + font->m_count * i];
            } while (0);
          }
          glyph = &font->m_glyphs[i] + (table >> 2);
        } else {
          if (prev) {
            penX += font->KernPair(prev, character);
          }
          glyph = &font->m_glyphs[i] + font->m_pairs;
        }
      } else {
        if (font->m_kernScale != FONT_KERN_NONE && prev) {
          int kerning =
              KernTables::Get()->Table(font->m_kern)->Get(prev, character);

          if (kerning) {
            penX += kerning * font->m_height / font->m_kernScale;
          }
        }
        glyph = &font->m_glyphs[i];
      }
      packet[0] = 4 << GPU_TAG_LEN_SHIFT;
      packet[1] = colour | (GPU_SPRT << GPU_CODE_SHIFT);
      packet[3] = glyph->m_uv | palette;
      packet[4] = glyph->m_width | font->m_height << 16;
      packet[2] = (penX & 0xFFFF) | penY << 16;
      ADD_PRIM(orderingTable + 1, packet);
      advance = glyph->m_width + spacing;
      packet += 5;
      penX += advance;
      lineWidth += advance;
      break;
    }
    }
    prev = character;
  }
  {
    u32 rateBits = (mode & MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
    u32 pageBits = font->m_tpage & (GPU_TPAGE_MASK & ~GPU_DRAW_RATE);

    packet[1] = (pageBits | rateBits) |
                (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
  }
  packet[0] = 1 << GPU_TAG_LEN_SHIFT;
  ADD_PRIM(orderingTable + 1, packet);
  packet += 2;
  if (!flags) {
    if (maxWidth < lineWidth) {
      maxWidth = lineWidth;
    }
    if (lineHeight > 0) {
      maxHeight = lineHeight;
    }
    width = maxWidth;
    height = maxHeight;
  }
  packet[0] = 1 << GPU_TAG_LEN_SHIFT;
  u32 modeWord = (mode & MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT |
                 (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
  packet[1] = modeWord;
  {
    // a copy of packet, made opaque after ADD_PRIM; $v0 held across it (see
    // above)
    u32 *packetCopy = packet;
    register u32 hold asm("$2") = modeWord;

    gPacketNext = (u8 *)packet;
    ADD_PRIM(gOt + 1, packet);
    KEEP_LIVE(hold);
    OPAQUE(packetCopy);
    DELAY_SLOT_BARRIER();
    s_box.x = boxX;
    s_box.y = boxY;
    gPacketNext = (u8 *)(packetCopy + 2);
  }
  s_box.w = width;
  s_box.h = height;
  return width | height << 16;
}

/* A text drawn at x, y (aligned by s_flags's flags): a sprite each glyph,
 * code 1 and three bytes its colour, code 2 and a byte an icon; the box it
 * took to box. */
// The loop is entered at its test (`goto next`, the test at the bottom): a
// jump into a loop from outside makes loop.c leave it alone, so the packets'
// constants stay inside it as in the original, while global alloc still weighs
// its references by the loop's depth (its registers $t5-$t9 and $s0 by
// priority: first, spacing, yWord, space, palette, startX). As a
// `while`/`for`/`do` entered at its top, loop.c hoists the constants. Code 1's
// colour stays in a do { } while (0) (a workaround, docs/decomp.md, "Loop-note
// workarounds"): without its notes sched moves the skip's add into the load's
// delay slot and the lui after it (4 off). The glyph through a pointer to it
// (as glyphWords[i] the index goes first in the addu). The icon's closing
// packet sets its mode word before its tag; the last packet's two halves in
// locals put the mode in $a0. The string copied to a local past the font's test
// (the parameter stays in $a1); the icon's corner bytes read into locals first;
// the spacing as two loads, then `spacing = fontSpacing; if (spacingSetting !=
// FONT_DEFAULT) spacing = spacingSetting;`; the last glyph set first and the
// height's word last (they are spilled in the original's slots).
void Font::Draw(const char *text, int x, int y, RECT *box) {
  const char *textCopy = text;
  int height;
  int startX;
  const char *cursor;

  if (!this) {
    return;
  }
  height = m_height;
  cursor = textCopy;
  if (cursor) {
    int flags = s_flags;
    u32 *glyphWords;
    int heightWord, colour, first, last, spacing, palette, yWord, space;
    u_long *orderingTable;
    u32 *packet;
    int character;
    int spacingSetting;
    int fontSpacing;

    if (flags & (ANCHOR_X_MIDDLE | ANCHOR_X_RIGHT)) {
      int width = TextWidth(cursor);

      if (flags & ANCHOR_X_MIDDLE) {
        width >>= 1;
      }
      x -= width;
    }
    if (flags & (ANCHOR_Y_MIDDLE | ANCHOR_Y_BOTTOM)) {
      int offset = (flags & ANCHOR_Y_MIDDLE) ? height >> 1 : height;

      y -= offset;
    }
    startX = x;
    first = m_first;
    last = first + m_count - 1;
    glyphWords = m_glyphWords;
    colour = s_primColour;
    heightWord = m_height << 16;
    space = m_space;
    spacingSetting = s_spacing;
    fontSpacing = m_spacing;
    yWord = y << 16;
    palette = (s_palette != FONT_DEFAULT ? s_palette : m_palette) << 16;
    colour |= (GPU_SPRT << GPU_CODE_SHIFT);
    spacing = fontSpacing;
    if (spacingSetting != FONT_DEFAULT) {
      spacing = spacingSetting;
    }
    space += spacing;
    orderingTable = gOt;
    orderingTable += 1;
    packet = (u32 *)gPacketNext;
    goto next;
    for (;;) {
      if (character >= first && character <= last) {
        u32 *entry = &glyphWords[character - first];
        int glyph;
        int width;

        glyph = *entry; // its UV in the low half, its width above
        packet[0] = 4 << GPU_TAG_LEN_SHIFT;
        packet[1] = colour;
        packet[2] = (x & 0xFFFF) | yWord;
        packet[3] = (glyph & 0xFFFF) | palette;
        width = (glyph >> 16) & 0xFF;
        packet[4] = width | heightWord;
        ADD_PRIM(orderingTable, packet);
        packet += 5;
        x += width + spacing;
      } else if (character == ' ') {
        x += space;
      } else if (character == CHAR_COLOUR) {
        // the do's loop notes: a workaround (see above)
        do {
          colour = (GPU_SPRT << GPU_CODE_SHIFT);
          colour |= ((PackedUInt *)(cursor - 1))->word >> 8;
        } while (0);
        cursor += 3;
      } else if (character == CHAR_ICON) {
        VrmTexture *icon = (VrmTexture *)Vrm::s_table[*cursor++]; // an icon

        packet[0] = 4 << GPU_TAG_LEN_SHIFT;
        if (icon) {
          int width, iconHeight;
          int right = icon->m_u1;
          int left = icon->m_u0;
          int bottom = icon->m_v2;
          int top = icon->m_v0;

          packet[1] =
              (GPU_SPRT << GPU_CODE_SHIFT) | 0x808080; // the neutral colour
          packet[3] = *(u16 *)icon | icon->m_clut << 16;
          width = right - left + 1;
          iconHeight = bottom - top + 1;
          packet[4] = (width & 0xFFFF) | iconHeight << 16;
          packet[2] =
              (x & 0xFFFF) | (yWord + ((m_height - iconHeight) >> 1 << 16));
          ADD_PRIM(orderingTable, packet);
          packet += 5;
          x += width + 1;
          packet[1] = (icon->m_tpage & (GPU_TPAGE_MASK & ~GPU_DRAW_RATE)) |
                      (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
          packet[0] = 1 << GPU_TAG_LEN_SHIFT;
          ADD_PRIM(orderingTable, packet);
          packet += 2;
        }
      }
    next:
      character = *cursor++;
      if (character == 0) {
        break;
      }
    }
    {
      u32 rateBits = (s_mode & MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
      u32 pageBits = m_tpage & (GPU_TPAGE_MASK & ~GPU_DRAW_RATE);

      packet[1] = (pageBits | rateBits) |
                  (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    }
    packet[0] = 1 << GPU_TAG_LEN_SHIFT;
    ADD_PRIM(orderingTable, packet);
    packet += 2;
    gPacketNext = (u8 *)packet;
  } else {
    startX = x;
  }
  if (box) {
    box->x = startX;
    box->y = y;
    box->w = x - startX;
    box->h = height;
  }
}

/* A string's width: glyphs, spaces, a skipped code, icons. The string goes
 * through OPAQUE first: the original copies it out of $a1 at the entry and
 * tests and walks the copy, the width in $a1. A plain copy is coalesced with
 * the parameter (or CSE has the tests read the parameter), and the width then
 * skips $a1, which the parameter prefers. The loop is entered at its test, at
 * the bottom, as Font::Draw's (see there); the glyph through a pointer
 * to it (glyphs[i] adds the index first: 1 off). */
int Font::TextWidth(const char *text) {
  const char *cursor = text;
  int width;
  int character;
  int first;
  int last;
  int spacing;
  int space;
  FontGlyph *glyphs;

  OPAQUE(cursor);
  if (!cursor) {
    return 0;
  }
  if (!*cursor) {
    return 0;
  }
  width = 0;
  space = m_space;
  first = m_first;
  last = first + m_count - 1;
  glyphs = m_glyphs;
  spacing = m_spacing;
  if (s_spacing != FONT_DEFAULT) {
    spacing = s_spacing;
  }
  space += spacing;
  goto next;
  for (;;) {
    if (character >= first && character <= last) {
      FontGlyph *glyph = &glyphs[character - first];

      width += spacing;
      width += glyph->m_width;
    } else if (character == ' ') {
      width += space;
    } else if (character == CHAR_COLOUR) {
      cursor += 3;
    } else if (character == CHAR_ICON) {
      VrmTexture *icon = (VrmTexture *)Vrm::s_table[*cursor++]; // an icon

      width++;
      width += icon->m_u1 - icon->m_u0;
    }
  next:
    if ((character = *cursor++) == 0) {
      break;
    }
  }
  return width;
}

/* A character's place in the font's symbols. */
int Font::ToSymbol(s8 character) {
  if (character == '-') {
    character = SYMBOL_MINUS;
  } else if (character == '+') {
    character = SYMBOL_PLUS;
  } else if (character == ' ') {
    character = SYMBOL_SPACE;
  } else if (character == '0') {
    character = SYMBOL_DIGITS;
  } else if (character == '1') {
    character = SYMBOL_DIGITS + 1;
  } else if (character == '2') {
    character = SYMBOL_DIGITS + 2;
  } else if (character == '3') {
    character = SYMBOL_DIGITS + 3;
  } else if (character == '4') {
    character = SYMBOL_DIGITS + 4;
  } else if (character == '5') {
    character = SYMBOL_DIGITS + 5;
  } else if (character == '6') {
    character = SYMBOL_DIGITS + 6;
  } else if (character == '7') {
    character = SYMBOL_DIGITS + 7;
  } else if (character == '8') {
    character = SYMBOL_DIGITS + 8;
  } else if (character == '9') {
    character = SYMBOL_DIGITS + 9;
  }
  return character;
}

/* Back from the font's symbols. */
int Font::FromSymbol(s8 character) {
  if (character == SYMBOL_MINUS) {
    character = '-';
  } else if (character == SYMBOL_PLUS) {
    character = '+';
  } else if (character == SYMBOL_SPACE) {
    character = ' ';
  } else if (character == SYMBOL_DIGITS) {
    character = '0';
  } else if (character == SYMBOL_DIGITS + 1) {
    character = '1';
  } else if (character == SYMBOL_DIGITS + 2) {
    character = '2';
  } else if (character == SYMBOL_DIGITS + 3) {
    character = '3';
  } else if (character == SYMBOL_DIGITS + 4) {
    character = '4';
  } else if (character == SYMBOL_DIGITS + 5) {
    character = '5';
  } else if (character == SYMBOL_DIGITS + 6) {
    character = '6';
  } else if (character == SYMBOL_DIGITS + 7) {
    character = '7';
  } else if (character == SYMBOL_DIGITS + 8) {
    character = '8';
  } else if (character == SYMBOL_DIGITS + 9) {
    character = '9';
  }
  return character;
}

/* Up by 32 to past 128, then down by 32 to below 0. */
void Font::BlinkUpdate(void) {
  if (!s_blinkFalling) {
    s_blinkGrey += 32;
    if (s_blinkGrey > 128) {
      s_blinkFalling = 1;
    }
  } else {
    s_blinkGrey -= 32;
    if (s_blinkGrey < 0) {
      s_blinkFalling = 0;
    }
  }
}

// The current ordering table's entry z, or its last one. A copy in each file
// that uses it (uilist, scenelayer, font): OtBuffer has a vtable, and defined
// in frame.h GCC writes it out of line in the vtable's files as well
inline int OtBuffer::ClampEntry(int z) {
  int length = gOtBuffer->m_len;

  if (z >= length) {
    z = length - 1;
  }
  return z;
}

// A constant fold can't move to the outside of an expression: an inline call.
// Written plainly, (b << 16) | ((g << 8) | (GPU_SPRT << GPU_CODE_SHIFT)) | r
// has the code ored into b << 16 first.
static inline u32 NoFold(u32 value) { return value; }

// A sprite's colour and code from the mode's flags: Font::s_colour's three
// bytes, or Font::s_grey's grey (by the flags' low bits, one or two of its
// channels); GPU_SEMI_TRANS in the semi-transparent code
inline void Font::SetSpriteColour(u32 *packet) {
  u8 mode = s_mode;

  if (mode & MODE_COLOUR) {
    if (mode & MODE_SEMI_TRANS) {
      packet[1] = (((u8 *)&s_colour)[2] << 16) |
                  ((((u8 *)&s_colour)[1] << 8) |
                   NoFold(((GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT))) |
                  *(u8 *)&s_colour;
    } else {
      packet[1] =
          (((u8 *)&s_colour)[2] << 16) |
          ((((u8 *)&s_colour)[1] << 8) | NoFold((GPU_SPRT << GPU_CODE_SHIFT))) |
          *(u8 *)&s_colour;
    }
  } else if (mode & MODE_SEMI_TRANS) {
    packet[1] = (s_grey << 16) |
                ((s_grey << 8) |
                 NoFold(((GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT))) |
                s_grey;
  } else {
    switch (mode & MODE_RATE_MASK) {
    case GREY_ALL:
      packet[1] = (s_grey << 16) |
                  ((s_grey << 8) | NoFold((GPU_SPRT << GPU_CODE_SHIFT))) |
                  s_grey;
      break;
    case GREY_RED:
      packet[1] =
          (s_grey << 8) | (s_grey | NoFold((GPU_SPRT << GPU_CODE_SHIFT)));
      break;
    case GREY_GREEN:
      packet[1] = (s_grey << 8) | NoFold((GPU_SPRT << GPU_CODE_SHIFT));
      break;
    case GREY_BLUE:
      packet[1] = (s_grey << 16) | NoFold((GPU_SPRT << GPU_CODE_SHIFT));
      break;
    }
  }
}

/* A text in the font's fixed width ('W''s), each glyph centred in its cell,
 * aligned by s_flags's flags; the editIndex-th character is the one being
 * edited: *choice put in the text (*choice set from it first unless *lastEdited
 * is -1 or editIndex), blinking with BLINK_EDITING. *lastEdited = editIndex. */
int Font::DrawEditing(char *text, int x, int y, int editIndex, s8 *choice,
                      int *lastEdited) {
  int savedGrey;
  short penY;
  int cellWidth;
  int palette;
  u8 prev = 0;
  char *cursor;
  short penX;
  short i;
  int character;
  FontGlyph *glyph;

  palette = (s_palette != FONT_DEFAULT ? s_palette : m_palette) << 16;
  glyph = &m_glyphs['W' - m_first];
  cellWidth = glyph->m_width;
  cursor = text;

  if (!s_flags) {
    penX = x;
    penY = y;
  } else {
    short textWidth = strlen(cursor) * cellWidth;
    int height;
    int flags;

    penX = x;
    penY = y;
    flags = s_flags;
    height = m_height;
    if (flags & (ANCHOR_X_MIDDLE | ANCHOR_X_RIGHT)) {
      int offset = textWidth;

      if (flags & ANCHOR_X_MIDDLE) {
        offset = textWidth >> 1;
      }
      penX -= offset;
    }
    if ((flags = s_flags) & (ANCHOR_Y_MIDDLE | ANCHOR_Y_BOTTOM)) {
      int offset = height;

      if (flags & ANCHOR_Y_MIDDLE) {
        offset >>= 1;
      }
      penY -= offset;
    }
  }
  i = 0;
  savedGrey = s_grey;
  while ((character = *cursor++) != 0) {
    if (i == editIndex) {
      if (*lastEdited != -1 && *lastEdited != editIndex) {
        *choice = Font::ToSymbol(character);
      }
      character = (u8)FromSymbol(*choice);
      cursor[-1] = character;
      if (s_flags & BLINK_EDITING) {
        s_grey = s_blinkGrey + 0x40; // a quarter brighter
      }
    }
    switch (character) {
    case '\t':
    case '\n':
      break;
    case ' ':
      if (m_first <= ' ') {
        u32 *packet = (u32 *)gPacketNext;

        glyph = &m_glyphs[character - m_first];

        packet[0] = 4 << GPU_TAG_LEN_SHIFT;
        SetSpriteColour(packet);
        packet[3] = glyph->m_uv | palette;
        packet[4] = glyph->m_width | m_height << 16;
        packet[2] = ((penX - (glyph->m_width >> 1)) & 0xFFFF) | penY << 16;
        ADD_PRIM(gOt + OtBuffer::ClampEntry(1), gPacketNext);
        i++;
        gPacketNext += 5 * 4;
        penX += m_spacing + cellWidth;
      } else {
        i++;
        penX += m_space;
      }
      break;
    default: {
      u8 glyphIndex = character - m_first;

      if (glyphIndex < m_count) {
        u32 *packet;

        if (m_pairs) {
          if (m_kern) {
            int table = ((m_count * m_count) & ~3) + 4; // its size in bytes

            if (prev) {
              s8 *kerns = m_kerns;

              penX += kerns[prev - m_first + m_count * glyphIndex];
            }
            glyph = &m_glyphs[glyphIndex] + (table >> 2);
          } else {
            if (prev) {
              penX += KernPair(prev, character);
            }
            glyph = &m_glyphs[glyphIndex] + m_pairs;
          }
        } else {
          glyph = &m_glyphs[glyphIndex];
        }
        packet = (u32 *)gPacketNext;
        packet[0] = 4 << GPU_TAG_LEN_SHIFT;
        SetSpriteColour(packet);
        packet[3] = glyph->m_uv | palette;
        packet[4] = glyph->m_width | m_height << 16;
        packet[2] = ((penX - (glyph->m_width >> 1)) & 0xFFFF) | penY << 16;
        ADD_PRIM(gOt + OtBuffer::ClampEntry(1), gPacketNext);
        i++;
        gPacketNext += 5 * 4;
        penX += m_spacing + cellWidth;
      }
      prev = character;
    }
    }
    s_grey = savedGrey;
  }
  m_tpage &= ~GPU_DRAW_RATE;
  m_tpage |= (s_mode & MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
  {
    u32 *packet = (u32 *)gPacketNext;
    int otLength;
    int z;

    packet[0] = 1 << GPU_TAG_LEN_SHIFT;
    packet[1] = (m_tpage & GPU_TPAGE_MASK) |
                (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    otLength = gOtBuffer->m_len;
    z = 1;
    if (!(otLength > z)) {
      z = otLength - 1;
    }
    ADD_PRIM(gOt + z, gPacketNext);
    gPacketNext += 2 * 4;
  }
  *lastEdited = editIndex;
  return 1;
}

// The compare tree (0x1000 first, then below 0x1001, then 0) comes with the
// switch on an unsigned value and a third empty case, which keeps GCC from
// dropping the empty case 0x1000; the four arguments are passed through to
// Font::DrawKerned
int Font::DrawText(const char *text, int x, int y) {
  int size;

  s_box.w = 0;
  s_box.h = 0;
  s_box.x = 0;
  s_box.y = 0;
  size = 0;
  switch ((u32)(s_flags & DRAWER_MASK)) {
  case DRAWER_KERNED:
    size = DrawKerned(text, x, y);
    break;
  case 0x1000: // drawers 1 and 2: none in this build
    break;
  case 0x2000:
    break;
  }
  return size;
}

/* The colour from the mode's flags. */
void Font::SetColour(void) {
  u8 mode = s_mode;
  int colour = s_colour;

  if (mode & MODE_COLOUR) {
    // The colour, and the semi-transparent code bit with MODE_SEMI_TRANS
    colour &= (mode & MODE_SEMI_TRANS)
                  ? (GPU_SEMI_TRANS << GPU_CODE_SHIFT) | 0xFFFFFF
                  : 0xFFFFFF;
  } else if (mode & MODE_SEMI_TRANS) {
    colour = ((GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) | (s_grey << 16) |
             (s_grey << 8) | s_grey;
  } else {
    mode &= MODE_RATE_MASK;
    switch (mode) {
    case GREY_ALL:
      colour = (s_grey << 16) | (s_grey << 8) | s_grey;
      break;
    case GREY_RED:
      colour = s_grey;
      break;
    case GREY_GREEN:
      colour = s_grey << 8;
      break;
    case GREY_BLUE:
      colour = s_grey << 16;
      break;
    }
  }
  s_primColour = colour;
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

void KeyTable::Alloc(int count) {
  if (count > 0) {
    m_keys = new Font *[count];
    m_values = new int[count];
    if (m_keys) {
      memset(m_keys, 0, count * sizeof(Font *));
      m_count = count;
    }
  }
}

int KeyTable::Add(Font *key, int value) {
  int i;

  Find(key);
  i = FirstFree();
  if (i != -1) {
    m_keys[i] = key;
    m_values[i] = value;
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
