#include "common.h"
#include "langimg/frame.h"
#include <libgpu.h>
#include <stdlib.h>

/* The ordering tables that allocate their tables (OtBuffer; chunk_60's, after
 * the base class's screenlist.cpp): its constructor, its sizes set and its
 * frame's table cleared. A file of its own: its vtable, GCC's, ends its data
 * after OtBufferBase's (docs/source_files.md). Then its .sbss, gOt and
 * gOtBuffer. */

/* The constructor: the base's, the vtable, m_ready. */
OtBuffer::OtBuffer() { m_ready = 1; }

int OtBuffer::SetSize(int a, int n) {
  int r = 0;

  if (SizeOk(a, n)) {
    u_long *m = (u_long *)malloc((a + n * 2) * 8);

    if (m) {
      if (m_tables) {
        free(m_tables);
        m_tables = 0;
      }
      OtBufferBase::SetSize(a, n);
      m_tables = m;
      r = 1;
    }
  }
  Clear();
  return r;
}

/* The frame's ordering table cleared; whether a packet is left. gPacketNext
 * is screenlist.cpp's, not one of this file's small globals: lui and lw. The
 * register variable gives the original's $v1 for it; GCC takes $v0 otherwise
 * (docs/decomp.md, "What stays"). */
int OtBuffer::Clear() {
  register int r asm("$3");

  if (!m_tables) {
    return 0;
  }
  ClearOTagR(m_tables + m_stride * gDrawBuffer, m_stride);
  PacketsReset();
  r = (int)gPacketNext;
  return r != 0;
}

// OtBuffer declares no destructor: GCC's own, after the file's functions,
// calls the base's and stores no vtable pointer, as the original's does

/* frame.h's (uninitialized: this file's .sbss, docs/data_map.md ".bss"): the
 * ordering tables' code sets them */
extern "C" {
u_long *gOt;
OtBuffer *gOtBuffer;
}
