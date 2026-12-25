#ifndef LANGIMG_BITSTREAM_H
#define LANGIMG_BITSTREAM_H

// chunk_66's bit stream, what the race's recorders (replay.h) write and read:
// values of a few bits each packed into 32-bit words, kept in a buffer of
// words or in the two halfwords at 6 and 0x0E of 16-byte blocks (the blocks
// first when it has both). Opened for writing (mode 2) or reading (1), then
// read or written from the start. Plain names: no class is known.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

// A block: 16 bytes, a word kept in its two halfwords at 6 and 0x0E
struct BitStreamBlock {
    u8 m_00[6];
    u16 m_lo; // 0x06, the word's low half
    u8 m_08[6];
    u16 m_hi; // 0x0E, its high half
};

// A bit stream (0x28 bytes)
struct BitStream {
    u32 *m_words;           // 0x00, its words
    BitStreamBlock *m_blks; // its blocks
    u32 *m_word;            // 0x08, the word at the position
    BitStreamBlock *m_blk;  // the block at the position
    int m_wordsLeft;        // 0x10, the words left
    int m_halvesLeft;       // the halves left (two to a block)
    int m_wordCount;        // 0x18, the words, from the start
    int m_halfCount;        // the halves, from the start
    int m_size;             // 0x20, the size in bytes
    short m_mode;           // 0x24, 2 when written to, 1 when read
    s8 m_owned;             // the words are its own, to free
    s8 m_bit;               // the bit of the word at the position
};

void BitStreamClear(BitStream *b);  // emptied (also its constructor)
void BitStreamRewind(BitStream *b); // back to the start
// Its buffers: the blocks first (bytes of them, in 16s), then the words for
// the rest of size (cap of them, or allocated when words is 0); returns the
// size they hold
int BitStreamAlloc(BitStream *b, u32 size, u32 *words, u32 cap, BitStreamBlock *blks, u32 bytes);
void BitStreamFree(BitStream *b);     // the words freed if its own, then emptied
int BitStreamHasBuffer(BitStream *b); // it has a buffer
int BitStreamAtEnd(BitStream *b);     // at the end
int BitStreamTell(BitStream *b);      // the bytes before the position
int BitStreamLeft(BitStream *b);      // the bytes after it
void BitStreamOpen(BitStream *b,
                   int mode);      // opened from the start (2: written, its first word cleared)
void BitStreamClose(BitStream *b); // closed
void BitStreamSetWord(BitStream *b, u32 v);      // the word at the position set
u32 BitStreamGetWord(BitStream *b);              // the word at the position
void BitStreamNextWord(BitStream *b);            // on to the next word
void BitStreamWrite(BitStream *b, int n, u32 v); // n bits of v written
int BitStreamRead(BitStream *b, int n);          // n bits read, sign-extended
void BitStreamCopy(BitStream *d, BitStream *s);  // s's words copied into d
// v written with the first width of the list (to -1) it fits in, each width
// it doesn't fit in a 0 bit, the one it does a 1 bit
void BitStreamWriteVar(BitStream *b, int v, ...);
// The value written so, read: the widths' list (to -1) starts at w
int BitStreamReadVar(BitStream *b, int w, ...);

#ifdef __cplusplus
}
#endif

#endif
