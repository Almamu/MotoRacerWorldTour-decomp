#include "common.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/screen.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include <inline_c.h>
#include <libgpu.h>
#include <libgte.h>
#include <libpress.h>
#include <memory.h>
#include <stdlib.h>

#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/dashboard.h"
#include "langimg/frame.h"
#include "langimg/loading.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/picture.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/vrm.h"
#include <stdarg.h>

/* One file (docs/source_files.md): the work buffer and the pictures (the old
 * chunk_58's tail, after trackmap.cpp;
 * docs/matching/issue-59-langimg-chunk58.md), the screens' list (the old
 * chunk_59) and the ordering tables' base class (chunk_60's head, to
 * OtBufferBase::Clear; OtBuffer is otbuffer.cpp). Its data: the texts in the
 * language played, the languages' names, the packets' buffer, and
 * OtBufferBase's vtable, which ends it. */

WorkBuf::WorkBuf() {
  m_base = 0;
  m_size = 0;
  m_owned = 0;
}

WorkBuf::~WorkBuf() { Free(); }

/* The memory freed if it's the buffer's own. */
void WorkBuf::Free() {
  if (m_owned && m_base) {
    free(m_base);
    m_base = 0;
  }
  m_size = 0;
  m_owned = 0;
}

void WorkBuf::Set(void *memory, int size) {
  m_base = memory;
  m_size = size;
}

void WorkBuf::Alloc(int size) {
  m_base = malloc(size);
  m_size = size;
  m_owned = 1;
}

// The movie strips' dither, unrolled by hand as macros: four rows of 4-pixel
// groups, each pixel with its own dither. As an inline function on the row
// (pointers by reference) the whole loop's registers change (482 lines).
// One pixel of a row, its dither added: the bytes of the next one are read
// before the colour is taken (each IR its own mtc2, so red dies first and
// takes the first register)
#define DITHER_PIXEL(index, dither, next)                                      \
  red += dither;                                                               \
  green += dither;                                                             \
  blue += dither;                                                              \
  red <<= 4;                                                                   \
  green <<= 4;                                                                 \
  blue <<= 4;                                                                  \
  GTE_MTC2(red, 9);                                                            \
  GTE_MTC2(green, 10);                                                         \
  GTE_MTC2(blue, 11);                                                          \
  next;                                                                        \
  {                                                                            \
    int colour;                                                                \
    GTE_MFC2(colour, 29); /* ORGB: the colour of IR1-IR3, 5 bits each */       \
    out[index] = colour;                                                       \
  }

#define DITHER_ROW(dither0, dither1, dither2, dither3)                         \
  k = groups;                                                                  \
  do {                                                                         \
    int red, green, blue;                                                      \
    red = scratch[0];                                                          \
    green = scratch[1];                                                        \
    blue = scratch[2];                                                         \
    DITHER_PIXEL(0, dither0,                                                   \
                 (red = scratch[3], green = scratch[4], blue = scratch[5]))    \
    DITHER_PIXEL(1, dither1,                                                   \
                 (red = scratch[6], green = scratch[7], blue = scratch[8]))    \
    DITHER_PIXEL(2, dither2,                                                   \
                 (red = scratch[9], green = scratch[10], blue = scratch[11]))  \
    DITHER_PIXEL(3, dither3, (k--, scratch += 12))                             \
    out += 4;                                                                  \
  } while (k);

/* A decoded movie strip's 24-bit pixels made 15-bit in place, with a 4x4
 * ordered dither, through the GTE's IR and ORGB: each four rows copied to the
 * scratchpad first. */
void WorkBuf::Rgb24To15(u_long *pixels, int width, int height) {
  u16 *out = (u16 *)pixels;
  u32 *in = (u32 *)out;
  int groups;
  int j;
  int k;

  height = (height + 3) >> 2; // in fours of rows
  groups = (width + 3) >> 2;  // a row's groups of four pixels
  do {
    // the scratchpad, past its first 0x200 bytes
    u8 *scratch = (u8 *)0x1F800200;
    u32 *copy = (u32 *)0x1F800200;

    j = groups * 3;
    do {
      u32 word0 = in[0];
      u32 word1 = in[1];
      u32 word2 = in[2];
      u32 word3 = in[3];

      copy[0] = word0;
      copy[1] = word1;
      copy[2] = word2;
      copy[3] = word3;
      in += 4;
      copy += 4;
    } while (--j);
    DITHER_ROW(-4, 0, -3, 1)
    DITHER_ROW(2, -2, 3, -1)
    DITHER_ROW(-3, 1, -4, 0)
    DITHER_ROW(3, -1, 2, -2)
  } while (--height);
}

/* After the tables (0x800C8C0C): the texts in the language played, which
 * Texts::Get reads (chunk_03, 22, 27, 37 and 69 read it; chunk_27 and
 * chunk_37 set it), then the languages' names, in Latin-1, and their table,
 * which nothing reads. */
Texts *gTexts = 0;
char *gLanguageNames[6] = {"English",  "Fran\347ais", "Deutsch",
                           "Italiano", "Espa\361ol",  "Svenska"};

/* A movie frame decoded and loaded: by strips (a bitstream each, with the
 * mask or colour key applied), or in one piece. */
int WorkBuf::DecodePicture(BsPicture *pic, int mode, int x, int y,
                           PictureMask *mask) {
  int shown = 0;
  u_long *data = pic->m_data;

  if (!bcmp(data, "MCOL", 4)) {
    int strips = pic->m_width >> 4; // WORK_BUF_STRIP_WIDTH's
    u_long *bitstream = pic->m_data + strips + 1;
    int i;

    DecDCTReset(0);
    VlcTableLoad();
    i = 0;
    if (strips) {
      int pixelBytes = mode + 2; // 2 (15-bit) or 3 (24-bit)

      do {
        int runLevelBytes = DecDCTBufSize(bitstream) * 4;
        int words = pixelBytes * (pic->m_height << 2);
        u_long *buffer = (u_long *)m_base;
        u_long *out = (u_long *)((u8 *)buffer + runLevelBytes) + 1;

        if (runLevelBytes + words * 4 < m_size) {
          RECT rect;
          u16 *pixel;

          VlcDecode(bitstream, (u_long *)m_base);
          DecDCTin((u_long *)m_base, mode);
          rect.w = WORK_BUF_STRIP_WIDTH;
          rect.y = y;
          rect.x = x + i * WORK_BUF_STRIP_WIDTH;
          rect.h = pic->m_height;
          DecDCTout(out, words);
          DecDCToutSync(0);
          if (mode) {
            Rgb24To15(out, WORK_BUF_STRIP_WIDTH, pic->m_height);
          } else if (pixel = (u16 *)out, mask) {
            int maskStride = pic->m_width >> 4;
            u16 *maskWord =
                &mask->m_words[i] + (pic->m_height - 2) * maskStride + 13;
            int j;

            for (j = 0; j < words / 8; j++) {
              int bits = Swap16(*maskWord);
              int k;

              for (k = 0; k < WORK_BUF_STRIP_WIDTH; k++, pixel++) {
                if (bits & 0x8000) { // the strip's next pixel, from the left
                  *pixel = 0;
                }
                bits <<= 1;
              }
              maskWord -= maskStride;
            }
          } else {
            int k;

            for (k = 0; k < words * 2; k++, pixel++) {
              int colour = *(short *)pixel;
              int red = colour & 0x1F;
              int green = colour & 0x3E0;
              int blue = colour & 0x7C00;

              // near black (a channel at 2 or less) made transparent
              if (red < 3 || green < 0x41 || blue < 0x801) {
                *pixel = 0;
              }
            }
          }
          LoadImage(&rect, out);
          shown = 1;
        }
        /* The next index in a variable of its own: data[++i] made
         * &data[i] a giv stepped by 4 (and the mask's row one stepped
         * by 2), both spilled; the original indexes them afresh. */
        {
          int next = i + 1;
          bitstream += pic->m_data[next] >> 2;
          i = next;
        }
      } while (i < strips);
    }
    return shown;
  } else {
    int runLevelWords = DecDCTBufSize(data);
    u_long *out = (u_long *)m_base + runLevelWords + 1;
    int words = pic->m_height * 8; // a 15-bit strip's

    if (runLevelWords * 4 + pic->m_height * 32 < m_size) {
      RECT rect;

      DecDCTReset(0);
      VlcTableLoad();
      VlcDecode(data, (u_long *)m_base);
      DecDCTin((u_long *)m_base, DECODE_15BIT);
      rect.w = WORK_BUF_STRIP_WIDTH;
      rect.y = y;
      rect.h = pic->m_height;
      for (rect.x = x; rect.x < x + pic->m_width;
           rect.x += WORK_BUF_STRIP_WIDTH) {
        DecDCTout(out, words);
        DecDCToutSync(0);
        LoadImage(&rect, out);
        DrawSync(0);
      }
      shown = 1;
    }
    return shown;
  }
}

Mr3Static::Mr3Static() {
  m_flags.m_unused0 = 1;
  m_buffer = 0;
  m_mesh = 0;
  m_unused08 = 0;
  m_flags.m_unused12 = 0;
  m_flags.m_unused14 = 0;
}

Mr3Static::~Mr3Static() {
  if (m_buffer) {
    operator delete(m_buffer);
    m_buffer = 0;
  }
  if (m_mesh) {
    delete m_mesh;
    m_mesh = 0;
  }
}

/* Each model's Z averages' scale factors, for its triangles (0x8000000 / 3k)
 * and quads (0x8000000 / 4k), k its m_scale (in 256ths) times the distance:
 * far, or farCells for a mesh drawn by cells. */
// Each arm divides on its own: GCC's cross-jumping makes one tail of the two,
// whose references (counted in both arms) give the constant, the index and the
// quotient the original's registers.
void ModelTable::SetZScales(int far, int farCells) {
  int i;

  if (m_items && m_count > 0) {
    i = 0;
    do {
      Model *model = m_items[i];

      if (model && model->m_mesh) {
        int scale = model->m_scale >> 8;
        int depth;

        if (model->m_mesh->m_flags & ModelMesh::FLAG_CELLS) {
          depth = scale * farCells;
          model->m_zsf3 = 0x8000000 / (depth * 3);
          m_items[i]->m_zsf4 = 0x8000000 / (depth * 4);
        } else {
          depth = scale * far;
          model->m_zsf3 = 0x8000000 / (depth * 3);
          m_items[i]->m_zsf4 = 0x8000000 / (depth * 4);
        }
      }
    } while (++i < m_count);
  }
}

ScreenList::ScreenList() {
  m_w = 0;
  m_h = 0;
  m_screenCount = 0;
  m_unused20 = -1;
  m_cur = -1;
  m_leadCount = 0;
  m_rows = 0;
  m_rowLen = 0;
  m_n = 0;
  m_items = 0;
  m_screens = 0;
  m_layout = LAYOUT_NONE;
  m_ots = 0;
}

ScreenList::~ScreenList() { Free(); }

/* The list made: its screens' arrays, the screens made in order (or backwards),
 * and values given to the edges' and then the rows' screens from the arguments.
 */
int ScreenList::Make(int lead, int rows, int rowLen, int screens, int width,
                     int height, int otKind, int flags, va_list ap) {
  int ok = 0;

  if (lead >= 0 && rowLen > 0 && rows > 0) {
    int allocated = 0;

    if ((m_items = new Screen *[lead + rowLen * rows]) != 0) {
      Screen *array = new Screen[screens];

      m_screens = array;
      if (array) {
        allocated = 1;
      }
    }
    if (allocated) {
      ok = 1;
    }
  }
  if (ok) {
    int i, slot, row, step, otLength, second;

    m_rows = rows;
    m_leadCount = lead;
    m_rowLen = rowLen;
    m_screenCount = screens;
    m_n = lead + rowLen * rows;
    memset(m_items, 0, m_n * sizeof(Screen *));
    memset(m_screens, 0, m_screenCount * sizeof(Screen));
    m_w = width;
    m_h = height;
    m_ots = 0;
    m_otKind = otKind;
    if (!(flags & MAKE_NO_SCREENS)) {
      slot = 0;
      step = 1;
      if (flags & MAKE_BACKWARDS) {
        step = -1;
        slot = m_n - 1;
      }
      for (i = 0; i < m_leadCount; i++) {
        NewScreen(slot);
        slot += step;
      }
      for (row = 0; row < m_rows; row++) {
        for (i = 0; i < m_rowLen; i++) {
          NewScreen(slot);
          slot += step;
        }
      }
    }
    for (i = 0; i < m_leadCount; i++) {
      Screen *screen = At(i);

      if (flags & MAKE_OT) {
        otLength = va_arg(ap, int);
        second = 0;
        if (flags & MAKE_OT_SECOND) {
          second = va_arg(ap, int);
        }
        screen->AllocOt(m_otKind, otLength, second);
      }
      if (flags & MAKE_DEPTH) {
        screen->SetDepth(va_arg(ap, int));
      }
    }
    if (ap) {
      for (i = 0; i < m_rowLen; i++) {
        if (flags & MAKE_OT) {
          otLength = va_arg(ap, int);
          second = 0;
          if (flags & MAKE_OT_SECOND) {
            second = va_arg(ap, int);
          }
          for (row = 0; row < m_rows; row++) {
            (GetAt(row, i))->AllocOt(m_otKind, otLength, second);
          }
        }
        if (flags & MAKE_DEPTH) {
          second = va_arg(ap, int);
          for (row = 0; row < m_rows; row++) {
            (GetAt(row, i))->SetDepth(second);
          }
        }
      }
    }
  } else {
    Free();
  }
  return ok;
}

/* The screens laid out: all reset, the edges' set, then the rows by the mode
 * (from the arguments: a row, two sizes). */
// `h - (x + 8)` goes through Minus: written in place, fold makes it `(h - 8) -
// x`, where the original subtracts an `x + 8` that loop.c hoists before each
// row's loop. Each case declares its own `first`, `rowfirst` and `prev`
// (shared, they were one pseudo each across cases, in saved registers). Mode
// 2's third tile calls Screen::SetY in each arm of the row test: the original's
// arms share the call's tail by cross-jumping, the value in $a1 (through one
// local it was a global pseudo in $v0). The rows clear `prev` and `rowfirst` at
// their top. The case labels of modes 1 and 2 are the original's jump table's
// (the parked C had them swapped).
static inline int Minus(int from, int amount) { return from - amount; }

int ScreenList::SetLayout(int force, int mode, va_list ap) {
  int placed = 0;
  int i, marginX, marginY;
  Screen *screen, *prev;

  if (!m_items) {
    goto out;
  }
  if (force || m_layout != mode) {
    m_layout = mode;
    marginX = (m_w << 5) >> 12; // the width's 128th
    marginY = (m_h << 5) >> 12;
    for (i = 0; i < m_n; i++) {
      screen = ScreenList::Get(i);
      screen->m_camera = 0;
      screen->m_drawn = 1;
      screen->m_used = 0;
      screen->SetWidth(SCREEN_UNSET);
      screen->SetHeight(SCREEN_UNSET);
      screen->SetX(SCREEN_UNSET);
      screen->SetY(SCREEN_UNSET);
      screen->SetMarginLeft(0);
      screen->SetMarginTop(0);
      screen->SetMarginRight(0);
      screen->SetMarginBottom(0);
      screen->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
    }
    for (i = 0; i < m_leadCount; i++) {
      screen = ScreenList::Get(i);
      if ((unsigned)(i - 2) < 8) {
        screen->SetMarginLeft(0);
        screen->SetMarginRight(0);
        screen->SetMarginTop(0);
        screen->SetMarginBottom(0);
      } else {
        screen->SetMarginLeft(marginX + 12);
        screen->SetMarginRight(marginX + 12);
        screen->SetMarginTop(marginY + 8);
        screen->SetMarginBottom(marginY + 8);
      }
      screen->SetLeft(0, 0);
      screen->SetAbove(0, 0);
      screen->SetRight(0, 0);
      screen->SetBelow(0, 0);
      screen->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
      screen->m_used = 1;
    }
    switch (mode) {
    case LAYOUT_SIDE_BY_SIDE: {
      int row;
      Screen *first, *rowFirst, *prev;
      int bottomHeight, tileHeight;

      (void)va_arg(ap, int);
      (void)va_arg(ap, int);
      bottomHeight = va_arg(ap, int);
      tileHeight = va_arg(ap, int);
      first = 0;
      for (row = 0; row < 2; row++) {
        prev = 0;
        rowFirst = 0;
        for (i = 0; i < m_rowLen; i++) {
          screen = ScreenList::Get(m_leadCount + i + m_rowLen * row);
          if (i == 0) {
            rowFirst = screen;
            if (row == 0) {
              first = screen;
            }
          }
          screen->SetPrev(prev);
          screen->m_used = 1;
          if (row == 0) {
            screen->SetMarginLeft(marginX + 12);
            screen->SetLeft(0, 0);
            screen->SetWidth(SCREEN_WHOLE / 2);
            screen->m_align = Font::ANCHOR_Y_MIDDLE;
          } else {
            screen->SetMarginLeft(marginX);
            screen->SetLeft(first, 0);
            screen->SetMarginRight(marginX + 12);
            screen->SetRight(0, 0);
            screen->m_align = Font::ANCHOR_X_RIGHT | Font::ANCHOR_Y_MIDDLE;
          }
          if (i < 2) {
            screen->SetMarginBottom(8);
            screen->SetBelow(0, 0);
            screen->SetY((Minus(m_h, bottomHeight + 8)) << 16);
          } else if (i == 2) {
            screen->SetMarginBottom(0);
            screen->SetBelow(rowFirst, 0);
            screen->SetY((Minus(m_h, bottomHeight + 8) - tileHeight) << 16);
          } else if ((unsigned)(i - 3) < 3) {
            screen->SetMarginTop(8);
            screen->SetAbove(0, 0);
            screen->SetBelow(rowFirst, 0);
          } else if (i == 6) {
            screen->SetMarginTop(8);
            screen->SetAbove(0, 0);
            screen->SetHeight((tileHeight + 8) << 16);
          } else if (i == 7) {
            screen->SetMarginTop(8);
            screen->SetAbove(0, 0);
            screen->SetMarginBottom(8);
            screen->SetBelow(0, 0);
          }
          prev = screen;
        }
      }
      break;
    }
    case LAYOUT_ABOVE_BELOW: {
      int row;
      Screen *first, *rowFirst;
      int bottomHeight, tileHeight;

      (void)va_arg(ap, int);
      (void)va_arg(ap, int);
      bottomHeight = va_arg(ap, int);
      tileHeight = va_arg(ap, int);
      first = 0;
      for (row = 0; row < 2; row++) {
        rowFirst = 0;
        for (i = 0; i < m_rowLen; i++) {
          screen = ScreenList::Get(m_leadCount + i + m_rowLen * row);
          if (row == 0 && i == 0) {
            first = screen;
          }
          if (i == 0) {
            rowFirst = screen;
          }
          screen->SetLeft(0, 0);
          screen->SetRight(0, 0);
          screen->SetMarginLeft(marginX + 12);
          screen->SetMarginRight(marginX + 12);
          screen->SetPrev(0);
          screen->m_used = 1;
          screen->m_align = !row
                                ? Font::ANCHOR_X_MIDDLE
                                : Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_BOTTOM;
          if (i < 2) {
            if (row == 1) {
              screen->SetMarginBottom(8);
              screen->SetY((Minus(m_h, bottomHeight + 8)) << 16);
              screen->SetHeight((bottomHeight + 8) << 16);
            } else {
              screen->SetMarginBottom(0);
              screen->SetY((m_h / 2 - bottomHeight) << 16);
              screen->SetHeight(bottomHeight << 16);
            }
            screen->SetBelow(0, 0);
          } else if (i == 2) {
            if (row == 0) {
              screen->SetY((m_h / 2 - bottomHeight - tileHeight) << 16);
            } else {
              screen->SetY((Minus(m_h, bottomHeight + 8) - tileHeight) << 16);
            }
            screen->SetMarginBottom(0);
            screen->SetBelow(rowFirst, 0);
            screen->SetHeight(tileHeight << 16);
          } else if ((unsigned)(i - 3) < 3) {
            if (row == 0) {
              screen->SetMarginTop(8);
              screen->SetAbove(0, 0);
            } else {
              screen->SetMarginTop(0);
              screen->SetAbove(first, 0);
            }
            screen->SetBelow(rowFirst, 0);
          } else if (i == 6) {
            if (row == 0) {
              screen->SetMarginTop(8);
              screen->SetAbove(0, 0);
              screen->SetHeight((tileHeight + 8) << 16);
            } else {
              screen->SetMarginTop(0);
              screen->SetAbove(first, 0);
              screen->SetHeight(tileHeight << 16);
            }
          } else if (i == 7) {
            screen->SetHeight(SCREEN_WHOLE / 2);
            if (row == 0) {
              screen->SetMarginTop(8);
              screen->SetAbove(0, 0);
            } else {
              screen->SetY(0x8100) /* just under half (0.504) */;
              screen->SetMarginBottom(8);
              screen->SetBelow(0, 0);
            }
          }
        }
      }
      break;
    }
    case LAYOUT_ONE_ROW: {
      Screen *prev, *rowFirst;
      int row, bottomHeight, tileHeight;

      row = va_arg(ap, int);
      (void)va_arg(ap, int);
      bottomHeight = va_arg(ap, int);
      tileHeight = va_arg(ap, int);
      prev = 0;
      rowFirst = 0;
      for (i = 0; i < m_rowLen; i++) {
        screen = ScreenList::Get(m_leadCount + row * m_rowLen + i);
        if (i == 0) {
          rowFirst = screen;
        }
        screen->m_used = 1;
        screen->SetPrev(prev);
        screen->SetMarginLeft(marginX + 12);
        screen->SetLeft(0, 0);
        screen->SetMarginRight(marginX + 12);
        screen->SetRight(0, 0);
        // Mode 0's 2 in $s2 as the original's, set in the body: otherwise
        // loop.c hoists one pseudo for the 2 of every mode's `i == 2`, which
        // gets no register
        register int two asm("$18") = 2;

        screen->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
        if (i < 2) {
          screen->SetMarginBottom(8);
          screen->SetBelow(0, 0);
          screen->SetY((Minus(m_h, bottomHeight + 8)) << 16);
        } else if (i == two) {
          screen->SetMarginBottom(0);
          screen->SetBelow(rowFirst, 0);
          screen->SetY((Minus(m_h, bottomHeight + 8) - tileHeight) << 16);
        } else if ((unsigned)(i - 3) < 3) {
          screen->SetMarginTop(8);
          screen->SetAbove(0, 0);
          screen->SetBelow(rowFirst, 0);
        } else if (i == 6) {
          screen->SetMarginTop(8);
          screen->SetAbove(0, 0);
          screen->SetHeight((tileHeight + 8) << 16);
        } else if (i == 7) {
          screen->SetMarginTop(8);
          screen->SetAbove(0, 0);
          screen->SetMarginBottom(8);
          screen->SetBelow(0, 0);
        }
        prev = screen;
      }
      break;
    }
    case LAYOUT_TILED:
      prev = 0;
      for (i = 0; i < m_n; i++) {
        screen = ScreenList::Get(i);
        screen->m_used = 1;
        screen->SetLeft(0, 0);
        screen->SetAbove(0, 0);
        screen->SetRight(0, 0);
        screen->SetBelow(0, 0);
        screen->SetMarginLeft(marginX + 12);
        screen->SetMarginRight(marginX + 12);
        screen->SetMarginTop(marginY + 8);
        screen->SetMarginBottom(marginY + 8);
        screen->SetPrev(prev);
        screen->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
        prev = screen;
      }
      break;
    case LAYOUT_NONE:
    default:
      m_layout = LAYOUT_NONE;
      break;
    }
  } else {
    placed = 1;
  }
  if (m_layout != LAYOUT_NONE) {
    placed = Place(0, 0, 0);
  }
out:
  return placed;
}

/* The screens resized. */
int ScreenList::Resize(int width, int height) {
  Screen **item;
  int i;
  int placed = 0;

  if (width > 0 && height > 0) {
    item = m_items;
    m_w = width;
    m_h = height;
    for (i = 0; i < m_n; i++) {
      if (*item) {
        (*item)->SetArea(m_w, m_h);
      }
      item++;
    }
    placed = Place(1, 0, 0);
  }
  m_ots = 0;
  return placed;
}

/* The screens deleted. */
int ScreenList::Free() {
  int i;

  for (i = 0; i < m_n; i++) {
    if (m_items[i]) {
      delete m_items[i];
      m_items[i] = 0;
    }
  }
  if (m_items) {
    delete[] m_items;
    m_items = 0;
  }
  if (m_screens) {
    delete[] m_screens;
    m_screens = 0;
  }
  m_leadCount = 0;
  m_n = 0;
  m_rows = 0;
  m_ots = 0;
  return 1;
}

/* A screen made anew. */
Screen *ScreenList::NewScreen(int i) {
  Screen *screen = 0;

  if (i >= 0 && i < m_n) {
    if (m_items[i]) {
      delete m_items[i];
      m_items[i] = 0;
    }
    m_items[i] = new Screen;
    if (m_items[i]) {
      screen = m_items[i];
      screen->SetArea(m_w, m_h);
    }
  }
  m_ots = 0;
  return screen;
}

/* The screens brought up to date, in two passes, unless skipped. */
// The search loops are written with gotos, the count's test at the top and the
// jump back to it (a for is rotated), and the second search's test through a
// block-local (int depthDone = m_depthPlaced && m_depthKept; if
// (!depthDone) need2 = 1;). The flags are cleared at their declarations and
// again before each search, the "all" case setting them in an else: CSE then
// finds need1 already 0 at the second clear and makes it a copy of need2 (the
// original's addu $a0, $t0), and with need1 = 1 in the else, jump doesn't hoist
// it above the test. The declarations' order (placed, the flags, depthPlaced)
// gives the
// prologue's. The update loops keep the count in a local, read before the
// ordering tables are cleared (read after the store, GCSE's PRE makes it one
// pseudo with the search loops' count) and again after each call (which may
// change it).
int ScreenList::Place(int all, int skip1, int skip2) {
  int placed = 1;
  int need1 = 0;
  int need2 = 0;
  int depthPlaced = 1;
  int i;
  Screen **item;

  if (!skip1) {
    if (!all) {
      need1 = 0;
      item = m_items;
      i = 0;
    loop1:
      if (i < m_n) {
        if ((*item)->m_used) {
          need1 = *item && (*item)->m_placed == 0;
        }
        i++;
        item++;
        if (need1) {
          goto found1;
        }
        goto loop1;
      }
    } else {
      need1 = 1;
    }
    if (need1) {
    found1:
      placed = 1;
      item = m_items;
      {
        int count = m_n;

        m_ots = 0;
        for (i = 0; i < count; i++, item++) {
          if ((*item)->m_used) {
            placed &= (*item)->Place();
            count = m_n;
          }
        }
      }
    }
  }
  if (!skip2) {
    if (!all) {
      need2 = 0;
      item = m_items;
      i = 0;
    loop2:
      if (i < m_n) {
        if ((*item)->m_used) {
          need2 = 0;
          if (*item) {
            int depthDone = (*item)->m_depthPlaced && (*item)->m_depthKept;
            if (!depthDone) {
              need2 = 1;
            }
          }
        }
        i++;
        item++;
        if (need2) {
          goto found2;
        }
        goto loop2;
      }
    } else {
      need2 = 1;
    }
    if (need2) {
    found2:
      depthPlaced = 1;
      item = m_items;
      {
        int count = m_n;

        m_ots = 0;
        for (i = 0; i < count; i++, item++) {
          if ((*item)->m_used) {
            depthPlaced &= (*item)->PlaceDepth() && (*item)->PlaceNop();
            count = m_n;
          }
        }
      }
    }
  }
  return depthPlaced && placed;
}

/* Each live screen's ordering tables told (their vtable's entry 4). */
int ScreenList::ClearOts() {
  int i;
  Screen **item = m_items;

  for (i = 0; i < m_n; i++) {
    if (*item && (*item)->m_used) {
      OtBuffer *ot = (*item)->m_ot;

      ot->Clear();
    }
    item++;
  }
  m_ots = 0;
  return 1;
}

/* Each drawn screen's primitives linked after the next one's. */
/* The tag searched for is read first (`end`, masked), then the new link, then
 * the list's start: in that order the loads take the original's registers. */
int ScreenList::LinkOts() {
  if (m_n > 0 && m_otKind == SCREEN_LIST_OT_LINKED) {
    int lastIndex = ScreenList::Find(1);

    if (lastIndex > 0) {
      int i = lastIndex - 1;
      Screen *last = m_items[lastIndex];
      Screen **item = &m_items[i];
      Screen *prev = last;

      for (; i >= 0; i--, item--) {
        Screen *screen = *item;

        if (screen && screen->m_used && screen->m_drawn) {
          OtBuffer *ot = screen->m_ot;
          OtBuffer *prevOt = prev->m_ot;
          P_TAG *first = (P_TAG *)ot->Last();  // the first primitive
          u32 *frame = (u32 *)prevOt->Frame(); // the first and last
          u32 end = frame[0] & GPU_TAG_ADDR_MASK;
          u32 firstAddr = first->addr;
          // a tag's address made a pointer (KSEG0)
          P_TAG *tag = (P_TAG *)(frame[1] | 0x80000000);

          while (tag->addr != end) {
            tag = (P_TAG *)(tag->addr | 0x80000000);
          }
          tag->addr = firstAddr;
        }
        prev = screen;
      }
      m_ots = last->m_ot;
    } else {
      m_ots = 0;
    }
  }
  return 1;
}

Screen *ScreenList::GetAt(int row, int i) {
  return ScreenList::Get(m_leadCount + row * m_rowLen + i);
}

Screen *ScreenList::At(int i) { return ScreenList::Get(i); }

Screen *ScreenList::Get(int i) { return m_items[i]; }

/* The models' table (cobjet.h), after the file's data (0x800C8C68) */
ModelTable *gModels = 0;

/* (docs/matching/issue-61-langimg-chunk60.md) */

extern int gUnreadPacketWord;

/* The first entry that can be chosen, from the end or the start. The
 * downward search is a while (1) with its bound tested first inside, so GCC
 * doesn't rotate it (and indexes the entries afresh each time). */
int ScreenList::Find(int last) {
  int found = -1;
  int i;

  if (last) {
    i = m_n - 1;
    while (1) {
      Screen *screen;

      if (i < 0) {
        break;
      }
      screen = m_items[i];
      if (screen && screen->m_used && screen->m_drawn) {
        found = i;
      }
      if (found != -1) {
        break;
      }
      i--;
    }
  } else {
    for (i = 0; found == -1 && i < m_n; i++) {
      Screen *screen = m_items[i];

      if (screen && screen->m_used && screen->m_drawn) {
        found = i;
      }
    }
  }
  return found;
}

/* An entry chosen: its object's virtual call 5. */
int ScreenList::Select(int i) {
  gOtBuffer = m_items[i]->m_ot;
  gOt = gOtBuffer->Ot();
  m_cur = i;
  return gOt != 0;
}

/* The selected screen's rectangle, if it has one placed. */
int ScreenList::CurrentRect(RECT *rect) {
  int placed = 0;

  if (rect && m_cur >= 0 && m_cur < m_n && m_items[m_cur]->m_placed) {
    placed = m_items[m_cur]->GetRect(rect);
  }
  return placed;
}

void Screen::Delete() { FreeOt(); }

// The projection's derived values: its focal length, the half-height and the
// field of view's angle (as chunk_65's CameraLens::Update)
void CameraLens::Setup() {
  int yScale = m_aspectNum * m_aspectScale / m_aspectDen;
  int focal;

  m_curFar = m_far;
  m_curNear = m_near;
  m_curWidth = m_width;
  m_curFov = m_fov;
  m_curHeight = m_height;
  m_yScale = yScale;
  // (the angles' & 0xFFF: 4096 to the turn)
  focal = (m_width << 12) / (gTanTable[(m_fov / 2) & 0xFFF] * 2);
  m_focal = focal;
  m_vFov = ratan2(m_height << 12, focal * (yScale << 1)) * 2;
  m_yScaleSq = (m_yScale * m_yScale) >> 16;
  m_lodScale = (gTanTable[(m_curFov / 2) & 0xFFF] << 8) /
               gTanTable[(m_baseFov / 2) & 0xFFF];
}

/* The file's data: the packets' buffer, then OtBufferBase's vtable (GCC's,
   at the data's end). */
u8 *gPacketStart = 0;
u8 *gPacketNext = 0;
int gUnreadPacketWord = 0;
int gPacketSize = 0;

/* The constructor: the vtable, the sizes cleared, the packets reset. */
OtBufferBase::OtBufferBase() {
  gPacketStart = 0;
  m_tables = 0;
  m_len = 0;
  m_margin = 0;
  m_stride = 0;
  OtBufferBase::ResetPackets();
}

/* The destructor: the vtable, the tables freed. */
OtBufferBase::~OtBufferBase() { OtBufferBase::Free(); }

int OtBufferBase::SetPackets(u8 *start, int size) {
  if (!start) {
    return 0;
  }
  gPacketStart = start;
  gPacketSize = size;
  return OtBufferBase::ResetPackets();
}

int OtBufferBase::ResetPackets() {
  gUnreadPacketWord = 0;
  gPacketNext = gPacketStart;
  return gPacketStart != 0;
}

int OtBufferBase::Free() {
  if (m_tables) {
    free(m_tables);
    m_tables = 0;
  }
  gPacketStart = 0;
  return 1;
}

int OtBufferBase::SetSize(int len, int margin) {
  m_margin = margin;
  m_len = len;
  m_stride = margin * 2 + len;
  return 1;
}

int OtBufferBase::SizeOk(int len, int margin) { return len + margin * 2 > 0; }

u_long *OtBufferBase::Ot() {
  u_long *ot = Frame();

  if (ot && m_ready && m_ready == 1) {
    ot += m_margin;
  }
  return ot;
}

u_long *OtBufferBase::Frame() {
  u_long *frame = 0;

  if (m_tables && m_ready && m_ready == 1) {
    frame = m_tables + m_stride * gDrawBuffer;
  }
  return frame;
}

u_long *OtBufferBase::Last() {
  u_long *last = 0;

  if (m_tables) {
    last = m_tables + m_stride * gDrawBuffer + m_stride - 1;
  }
  return last;
}

u_long *OtBufferBase::Entry(int i) {
  u_long *entry = 0;

  if (m_tables) {
    entry = m_tables + m_margin + m_stride * gDrawBuffer + i;
  }
  return entry;
}

int OtBufferBase::Clear() { return 0; }
