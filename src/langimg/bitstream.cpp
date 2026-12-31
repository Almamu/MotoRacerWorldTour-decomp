#include "langimg/bitstream.h"
#include "common.h"
#include <stdarg.h>
#include <stdlib.h>

/* The bit streams (was render_world.cpp's, chunk_66 after the CD volume). */

/* The stream emptied. */
void BitStream::Clear() {
  m_words = 0;
  m_blks = 0;
  m_word = 0;
  m_blk = 0;
  m_wordsLeft = 0;
  m_halvesLeft = 0;
  m_wordCount = 0;
  m_halfCount = 0;
  m_owned = 0;
  m_size = 0;
  m_mode = MODE_CLOSED;
  Rewind();
}

/* Back to the start. */
void BitStream::Rewind() {
  m_bit = 0;
  m_word = m_words;
  m_blk = m_blks;
  m_wordsLeft = m_wordCount;
  m_halvesLeft = m_halfCount;
}

/* The stream over the blocks first, then the words (allocated if none are
 * given); its size, what fitted. The blocks' size rounded and their share
 * are variables of their own (with bytes and n reused, 13 off). */
int BitStream::Alloc(u32 size, u32 *words, u32 cap, BitStreamBlock *blks,
                     u32 bytes) {
  int left = (size >> 2) << 2;
  int n;
  u32 by;

  cap = (cap >> 2) << 2;
  by = (bytes >> 4) << 4;
  if (blks && by) {
    int h = by >> 2;
    int m;

    m_blks = blks;
    m = h < left ? h : left;
    m_halfCount = (u32)m >> 1;
    left -= m;
  }
  if (left) {
    if (words) {
      m_words = words;
      n = cap ? (cap < (u32)left ? cap : left) : left;
    } else {
      m_words = (u32 *)malloc(left);
      m_owned = 1;
      n = left;
    }
    m_wordCount = (u32)n >> 2;
    left -= n;
  }
  return m_size = size - left;
}

/* The destructor. */
void BitStream::Free() {
  if (m_owned && m_words) {
    free(m_words);
    Clear();
  }
  Clear();
}

int BitStream::HasBuffer() {
  int r = 0;

  if (m_words || m_blks) {
    r = 1;
  }
  return r;
}

/* At the end. */
int BitStream::AtEnd() {
  int r = 0;

  if (!m_wordsLeft) {
    r = !m_halvesLeft;
  }
  return r;
}

int BitStream::Tell() { return m_size - Left(); }

int BitStream::Left() { return m_wordsLeft * 4 + m_halvesLeft * 2; }

void BitStream::Open(int mode) {
  if (m_mode) {
    Close();
  }
  Rewind();
  m_mode = mode;
  if (mode == MODE_WRITE) {
    SetWord(0);
  }
}

void BitStream::Close() { m_mode = MODE_CLOSED; }

void BitStream::SetWord(u32 v) {
  if (!AtEnd()) {
    if (m_halvesLeft) {
      m_blk->m_lo = v;
      m_blk->m_hi = v >> 16;
    } else {
      *m_word = v;
    }
  }
}

u32 BitStream::GetWord() {
  u32 r = 0;

  if (!AtEnd()) {
    if (m_halvesLeft) {
      r = m_blk->m_lo | (m_blk->m_hi << 16);
    } else {
      r = *m_word;
    }
  }
  return r;
}

/* On to the next word. */
void BitStream::NextWord() {
  if (!AtEnd()) {
    if (m_halvesLeft) {
      m_halvesLeft -= 2;
      m_blk++;
    } else {
      m_wordsLeft--;
      m_word++;
    }
  }
}

/* n bits of v written. */
void BitStream::Write(int n, u32 v) {
  int pos = m_bit + n;
  u32 x;

  n = 32 - n;
  x = (v << n) >> n;
  SetWord(GetWord() | (x << m_bit));
  if (pos >= 32) {
    NextWord();
    pos -= 32;
    SetWord(m_bit ? x >> (32 - m_bit) : 0);
  }
  m_bit = pos;
}

/* n bits read, sign-extended. */
int BitStream::Read(int n) {
  int pos = m_bit + n;
  u32 v = GetWord() >> m_bit;

  if (pos >= 32) {
    NextWord();
    pos -= 32;
    if (m_bit) {
      v |= GetWord() << (32 - m_bit);
    }
  }
  m_bit = pos;
  n = 32 - n;
  return (int)(v << n) >> n;
}

/* s copied into d. */
void BitStream::Copy(BitStream *s) {
  if (s->HasBuffer()) {
    Open(MODE_WRITE);
    s->Rewind();
    while (!AtEnd()) {
      SetWord(s->GetWord());
      NextWord();
      s->NextWord();
    }
    Rewind();
  }
}

/* v written with the first width of the list (to -1) it fits, after a 1 bit
 * (a 0 bit for each width it doesn't). */
// The range's two ends in locals (lo = -lim, hi = lim - 1), and the next
// width read in the loop's test: its copy into w goes in the back branch's
// delay slot, as the original's.
void BitStream::WriteVar(int v, ...) {
  va_list ap;
  int w;

  va_start(ap, v);
  while ((w = va_arg(ap, int)) != BIT_STREAM_WIDTHS_END) {
    int lim = 1 << (w - 1);
    int lo = -lim;
    int hi = lim - 1;

    if (v >= lo && v <= hi) {
      Write(1, 1);
      Write(w, v);
      return;
    }
    Write(1, 0);
  }
}

/* For each width of the list (to BIT_STREAM_WIDTHS_END), a bit: when it's set,
 * a value of that width read. */
int BitStream::ReadVar(int n, ...) {
  int r = 0;
  int w = n;
  va_list ap;

  va_start(ap, n);
  while (w != BIT_STREAM_WIDTHS_END) {
    if (Read(1)) {
      r = Read(w);
      break;
    }
    w = va_arg(ap, int);
  }
  va_end(ap);
  return r;
}
