#ifndef LANGIMG_BITSTREAM_H
#define LANGIMG_BITSTREAM_H

// chunk_65's bit stream, what the race's recorders (replay.h) write and read:
// values of a few bits each packed into 32-bit words, kept in a buffer of
// words or in the two halfwords at 6 and 0x0E of 16-byte blocks (the blocks
// first when it has both). Opened for writing (mode 2) or reading (1), then
// read or written from the start. BitStream is a placeholder name.

#include "common.h"

// A block: 16 bytes, a word kept in its two halfwords at 6 and 0x0E
struct BitStreamBlock {
  u8 m_unused00[6]; // nothing reads or writes them
  u16 m_lo;         // 0x06, the word's low half
  u8 m_unused08[6];
  u16 m_hi; // 0x0E, its high half
};

// WriteVar's and ReadVar's lists' end
#define BIT_STREAM_WIDTHS_END (-1)

// A bit stream (0x28 bytes)
struct BitStream {
  // How it's open (m_mode)
  enum { MODE_CLOSED, MODE_READ, MODE_WRITE };

  u32 *m_words;           // 0x00, its words
  BitStreamBlock *m_blks; // its blocks
  u32 *m_word;            // 0x08, the word at the position
  BitStreamBlock *m_blk;  // the block at the position
  int m_wordsLeft;        // 0x10, the words left
  int m_halvesLeft;       // the halves left (two to a block)
  int m_wordCount;        // 0x18, the words, from the start
  int m_halfCount;        // the halves, from the start
  int m_size;             // 0x20, the size in bytes
  short m_mode;           // 0x24: MODE_*
  s8 m_owned;             // the words are its own, to free
  s8 m_bit;               // the bit of the word at the position

  void Clear();  // emptied (also its constructor)
  void Rewind(); // back to the start
  // Its buffers: the blocks first (bytes of them, in 16s), then the words for
  // the rest of size (cap of them, or allocated when words is 0); returns the
  // size they hold
  int Alloc(u32 size, u32 *words, u32 cap, BitStreamBlock *blks, u32 bytes);
  void Free();     // the words freed if its own, then emptied
  int HasBuffer(); // it has a buffer
  int AtEnd();     // at the end
  int Tell();      // the bytes before the position
  int Left();      // the bytes after it
  void
  Open(int mode); // opened from the start (written: its first word cleared)
  void Close();   // closed
  void SetWord(u32 v);      // the word at the position set
  u32 GetWord();            // the word at the position
  void NextWord();          // on to the next word
  void Write(int n, u32 v); // n bits of v written
  int Read(int n);          // n bits read, sign-extended
  void Copy(BitStream *s);  // s's words copied into d
  // v written with the first width of the list (to BIT_STREAM_WIDTHS_END) it
  // fits in, each width it doesn't fit in a 0 bit, the one it does a 1 bit
  void WriteVar(int v, ...);
  // The value written so, read: the widths' list (to BIT_STREAM_WIDTHS_END)
  // starts at w
  int ReadVar(int w, ...);
};

#endif
