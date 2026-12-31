#include "langimg/mr3.h"
#include <stdlib.h>

/* The ordering tables' base class (OtBufferBase; chunk_60's head; OtBuffer
 * is otbuffer.cpp's), with the end of the original object's data: the packets'
 * buffer, which the drawing code fills, then OtBufferBase's vtable (GCC's, at
 * the data's end; docs/matching/issue-61-langimg-chunk60.md). */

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
