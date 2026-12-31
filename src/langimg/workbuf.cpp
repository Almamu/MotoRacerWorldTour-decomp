#include "langimg/mr3.h"
#include "langimg/picture.h"
#include "langimg/strutil.h"
#include <inline_c.h>
#include <libetc.h>
#include <libpress.h>
#include <memory.h>
#include <stdlib.h>

/* The work buffer (WorkBuf) and the movie pictures it decodes: the old
 * chunk_58's tail, after trackmap.cpp
 * (docs/matching/issue-59-langimg-chunk58.md). Its data starts the original
 * object's: the texts in the language played and the languages' names. The
 * models' table (models.cpp), the screens' list (screenlist.cpp) and the
 * ordering tables' base class (otbufferbase.cpp) follow it
 * (docs/source_files.md). */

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
    u8 *scratch = (u8 *)getScratchAddr(0x80);
    u32 *copy = (u32 *)getScratchAddr(0x80);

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
