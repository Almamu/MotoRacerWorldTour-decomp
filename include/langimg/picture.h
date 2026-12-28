#ifndef LANGIMG_PICTURE_H
#define LANGIMG_PICTURE_H

// The pictures (chunk_58): BS pictures decoded through the MDEC into VRAM, in
// a work buffer (the boot executable's PictureShow is the same code), and the
// texts in the language played, looked up by id.

#include "common.h"

// A work buffer: its memory, its size, whether the memory is its own (a
// placeholder class: WorkBufInit and WorkBufDelete are its constructor and
// destructor)
struct WorkBuf {
  void *m_base;
  int m_size;
  int m_owned; // m_base was allocated by WorkBufAlloc, and is freed with it
};

// A BS picture, past its magic: its size, then its bitstream, or "MCOL" and
// a table of the 16-pixel strips' bitstreams
struct BsPicture {
  u8 m_00[4];
  u16 m_width;
  u16 m_height;
  unsigned long m_data[1];
};

// A picture's mask: a bit per pixel, rows from the bottom
struct PictureMask {
  u8 m_00[0x4E];
  u16 m_bits[1];
};

// The language's texts (gTexts, the file loaded): their table at 8
struct Texts {
  u8 m_00[8];
  char **m_byId;
};

#ifdef __cplusplus
extern "C" {
#endif

extern Texts
    *gTexts; // the texts in the language played (chunks 27 and 37 set it)

// The text with this id
char *TextsGet(Texts *t, int id);

WorkBuf *WorkBufInit(WorkBuf *b);
// The destructor: freed (WorkBufFree), then deleted when flags & 1
void WorkBufDelete(WorkBuf *b, int flags);
// The memory freed if it's the buffer's own
void WorkBufFree(WorkBuf *b);
// The buffer given memory that isn't its own
void WorkBufSet(WorkBuf *b, void *p, int n);
// The buffer given n bytes of its own
void WorkBufAlloc(WorkBuf *b, int n);

// A decoded strip's 24-bit pixels (w by h) made 15-bit in place, dithered
void PictureRgb24To15(WorkBuf *b, unsigned long *p, int w, int h);
// A picture decoded into VRAM at x, y (mode 1: 24-bit, else 15-bit with near
// black, or the mask's set bits, transparent); 1 if anything was shown
int PictureShow(WorkBuf *b, BsPicture *pic, int mode, int x, int y,
                PictureMask *mask);

// The game's own VLC decoder, PictureShow's in place of libpress's DecDCTvlc
// (hand-written, src/langimg/vlc.s): its table (gVlcTable, pairs of bytes)
// unpacked into the scratchpad, then a strip's bitstream decoded into run-level
// codes
void VlcTableLoad(void);
void VlcDecode(u_long *bs, u_long *buf);

#ifdef __cplusplus
}
#endif

#endif
