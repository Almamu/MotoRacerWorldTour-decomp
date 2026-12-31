#include "common.h"
#include "langimg/frame.h"
#include <libgpu.h>
#include <stdlib.h>

/* The ordering tables that allocate their tables (OtBuffer; chunk_60's, after
 * the base class's otbufferbase.cpp): its constructor, its sizes set and its
 * frame's table cleared. A file of its own: its vtable, GCC's, ends its data
 * after OtBufferBase's (docs/source_files.md). Then its .sbss, gOt and
 * gOtBuffer. */

/* The constructor: the base's, the vtable, m_ready. */
OtBuffer::OtBuffer() { m_ready = 1; }

int OtBuffer::SetSize(int len, int margin) {
  int result = 0;

  if (SizeOk(len, margin)) {
    // both frames' tables of len + 2 * margin entries
    u_long *tables = (u_long *)malloc((len + margin * 2) * 2 * sizeof(u_long));

    if (tables) {
      if (m_tables) {
        free(m_tables);
        m_tables = 0;
      }
      OtBufferBase::SetSize(len, margin);
      m_tables = tables;
      result = 1;
    }
  }
  Clear();
  return result;
}

/* The frame's ordering table cleared; whether a packet is left. gPacketNext
 * is otbufferbase.cpp's, not one of this file's small globals: lui and lw. The
 * register variable gives the original's $v1 for it; GCC takes $v0 otherwise
 * (docs/decomp.md, "What stays"). */
int OtBuffer::Clear() {
  register int packetNext asm("$3");

  if (!m_tables) {
    return 0;
  }
  ClearOTagR(m_tables + m_stride * gDrawBuffer, m_stride);
  OtBufferBase::ResetPackets();
  packetNext = (int)gPacketNext;
  return packetNext != 0;
}

// OtBuffer declares no destructor: GCC's own, after the file's functions,
// calls the base's and stores no vtable pointer, as the original's does

/* frame.h's (uninitialized: this file's .sbss, docs/data_map.md ".bss"): the
 * ordering tables' code sets them */
u_long *gOt;
OtBuffer *gOtBuffer;
