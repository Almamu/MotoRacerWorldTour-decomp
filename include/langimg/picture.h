#ifndef LANGIMG_PICTURE_H
#define LANGIMG_PICTURE_H

// The pictures (chunk_58): BS pictures decoded through the MDEC into VRAM, in
// a work buffer (the boot executable's WorkBuf::DecodePicture is the same
// code), and the texts in the language played, looked up by id.

#include "common.h"
#include <sys/types.h>

struct BsPicture;
struct PictureMask;

#define WORK_BUF_STRIP_WIDTH 16 // a picture's strips' pixels across

// A work buffer: its memory, its size, whether the memory is its own (a
// placeholder class name)
class WorkBuf {
public:
  void *m_base;
  int m_size;
  int m_owned; // m_base was allocated by Alloc, and is freed with it

  WorkBuf();
  ~WorkBuf();  // Free
  void Free(); // the memory freed if it's the buffer's own
  // The buffer given memory that isn't its own
  void Set(void *memory, int size);
  // The buffer given size bytes of its own
  void Alloc(int size);

  // DecodePicture's modes (libpress's DecDCTin's)
  enum { DECODE_15BIT, DECODE_24BIT };

  // A decoded strip's 24-bit pixels (width by height) made 15-bit in place,
  // dithered
  void Rgb24To15(unsigned long *pixels, int width, int height);
  // A picture decoded into VRAM at x, y (DECODE_24BIT, else 15-bit with
  // near black, or the mask's set bits, transparent), in the buffer; 1 if
  // anything was shown
  int DecodePicture(BsPicture *pic, int mode, int x, int y, PictureMask *mask);
};

// A BS picture, past its magic: its size, then its bitstream, or "MCOL" and
// a table of the 16-pixel strips' bitstreams
struct BsPicture {
  u8 m_unused[4]; // a word nothing reads
  u16 m_width;
  u16 m_height;
  unsigned long m_data[1];
};

// A picture's mask: from 0x34 its halfwords, 13 before the bits (a bit per
// pixel, a halfword per 16-pixel strip, rows from the bottom)
struct PictureMask {
  u8 m_header[0x34]; // nothing reads it
  u16 m_words[1];
};

// The language's texts (gTexts, the file loaded): their table at 8
struct Texts {
  u8 m_header[8]; // nothing reads it
  char **m_byId;

  // The text with this id
  char *Get(int id);
};

extern Texts
    *gTexts; // the texts in the language played (chunks 27 and 37 set it)
#ifdef __cplusplus
extern "C" {
#endif

// The game's own VLC decoder, DecodePicture's in place of libpress's DecDCTvlc
// (hand-written, src/langimg/vlc.s): its table (gVlcTable, pairs of bytes)
// unpacked into the scratchpad, then a strip's bitstream decoded into run-level
// codes
void VlcTableLoad(void);
void VlcDecode(u_long *bs, u_long *buf);
#ifdef __cplusplus
}
#endif

#endif
