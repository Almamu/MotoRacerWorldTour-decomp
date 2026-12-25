#ifndef LANGIMG_FRAME_H
#define LANGIMG_FRAME_H

#include "common.h"
#include "psyq.h"

// The frame's drawing state: the GPU packets' buffer, the ordering tables,
// and the screen being drawn to (screen.h). Each frame builds its packets from
// gPacketNext on and links them into gOt; the display draws the table and
// swaps gDrawBuffer. No class is known for any of it, so the names are plain.

struct Screen;

// An entry of the ordering tables' vtable (GCC 2's: the adjustment of this,
// then the function). Entries 5-8 return a table's entry.
struct OtBufferVtEntry {
    short m_delta;
    short m_index;
    u_long *(*m_func)(void *self);
};

// The ordering tables of both frames (chunk_60). Each frame's is m_stride =
// m_len + 2 * m_margin entries: m_margin before the table, its m_len
// entries (gOt, OtBufferOt), m_margin after. Its vtable: 1 the deleting
// destructor, 2 the sizes set (OtBufferSetSize allocates), 3 the tables
// freed, 4 this frame's cleared (OtBufferClear), 5 this frame's table, 6 its
// start, 7 its last entry (where DrawOTag starts), 8 its entry i.
struct OtBuffer {
    int m_ready;           // 1: the class that allocates the tables (OtBufferInit)
    int m_len;             // the entries of a table
    int m_margin;          // the entries on each side of it
    int m_stride;          // a frame's entries
    u_long *m_tables;      // both frames'
    OtBufferVtEntry *m_vt; // 0x14
};

extern "C" {
extern u8 *gPacketStart; // the GPU packets' buffer
extern u8 *gPacketNext;  // the next free packet
extern int gPacketSize;  // the buffer's size
extern u_long *gOt;      // this frame's ordering table
extern OtBuffer *gOtBuffer;
extern s8 gDrawBuffer; // the buffer drawn into, 0 or 1
extern Screen *gScreen;

extern OtBufferVtEntry gOtBufferBaseVtable[], gOtBufferVtable[];

// The packets' buffer set to size bytes at start (none if 0), and emptied
int PacketsSet(u8 *start, int size);
int PacketsReset(void);

// The base class's: no tables, only their sizes (it resets the packets too)
OtBuffer *OtBufferBaseInit(OtBuffer *b);
void OtBufferBaseDelete(OtBuffer *b, int flags);
int OtBufferBaseSetSize(OtBuffer *b, int len, int margin);
int OtBufferBaseClear(void);
// The tables allocated (m_ready set), cleared each frame
OtBuffer *OtBufferInit(OtBuffer *b);
void OtBufferDelete(OtBuffer *b, int flags);
int OtBufferSetSize(OtBuffer *b, int len, int margin);
int OtBufferSizeOk(OtBuffer *b, int len, int margin);
int OtBufferFree(OtBuffer *b);
int OtBufferClear(OtBuffer *b);
u_long *OtBufferOt(OtBuffer *b);
u_long *OtBufferFrame(OtBuffer *b);
u_long *OtBufferLast(OtBuffer *b);
u_long *OtBufferEntry(OtBuffer *b, int i);
}

#endif
