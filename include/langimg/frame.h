#ifndef LANGIMG_FRAME_H
#define LANGIMG_FRAME_H

#include "common.h"
#include <sys/types.h>

// The frame's drawing state: the GPU packets' buffer, the ordering tables,
// and the screen being drawn to (screen.h). Each frame builds its packets from
// gPacketNext on and links them into gOt; the display draws the table and
// swaps gDrawBuffer. The ordering tables are classes (OtBufferBase, OtBuffer:
// placeholder names); the packets' functions are plain.

// The ordering tables' vtables are GCC's: OtBufferBase's in otbufferbase.cpp,
// OtBuffer's in otbuffer.cpp (where their destructor and SetSize, their key
// functions, are).

struct Screen;

// The ordering tables of both frames (chunk_60). Each frame's is m_stride =
// m_len + 2 * m_margin entries: m_margin before the table, its m_len
// entries (gOt, Ot), m_margin after. The base class keeps only their sizes
// (it resets the packets too); OtBuffer allocates them. Their virtual
// functions, by vtable entry: 1 the deleting destructor, 2 the sizes set
// (OtBuffer's allocates), 3 the tables freed, 4 this frame's cleared, 5 this
// frame's table, 6 its start, 7 its last entry (where DrawOTag starts), 8 its
// entry i.
class OtBufferBase {
public:
  int m_ready;      // 1: the class that allocates the tables (OtBuffer)
  int m_len;        // the entries of a table
  int m_margin;     // the entries on each side of it
  int m_stride;     // a frame's entries
  u_long *m_tables; // both frames'
  // the vtable pointer at 0x14

  OtBufferBase();
  virtual ~OtBufferBase();
  virtual int SetSize(int len, int margin);
  virtual int Free();
  virtual int Clear(); // 0 here
  virtual u_long *Ot();
  virtual u_long *Frame();
  virtual u_long *Last();
  virtual u_long *Entry(int i);
  int SizeOk(int len, int margin); // a table of len and margin has entries

  // The frame's packets' buffer (gPacketStart) set to size bytes at start
  // (none if 0), and emptied (otbufferbase.cpp)
  static int SetPackets(u8 *start, int size);
  static int ResetPackets();
};

class OtBuffer : public OtBufferBase {
public:
  OtBuffer(); // m_ready set
  // no destructor of its own: GCC's calls the base's
  virtual int SetSize(int len, int margin);
  virtual int Clear();

  // The current table's (gOtBuffer's) entry z, or its last one (defined in
  // each file using it: uilist, scenelayer, font)
  static inline int ClampEntry(int z);
  // Entry z of the table ot, z computed before it's scaled (display.cpp's)
  static inline u_long *Entry(u_long *ot, int z);
  // The packet p linked into ot's entry, and returned (render_world.cpp's)
  static inline u8 *AddPrim(u_long *ot, u8 *p);
};

// The GPU packets as the game writes them (draw_env.cpp, otbufferbase.cpp):
// libgpu's POLY_* with each colour a word, the code in its top byte. A texture
// word is a UV pair (u low, v high) with the CLUT, the texture page or padding
// above it: copied whole from a face's packed words, or set by halves or bytes.
union PacketUv {
  u_long both; // the pair and the attribute, as the faces keep them
  struct {
    u16 uv;
    u16 attr; // the CLUT (uv0), the texture page (uv1) or padding
  } h;
  struct {
    u8 u, v;
    u16 attr;
  } b;
};
struct PacketF3 {
  u_long tag;
  u_long rgbc;
  short x0, y0;
  short x1, y1;
  short x2, y2;
};
struct PacketF4 {
  u_long tag;
  u_long rgbc;
  short x0, y0;
  short x1, y1;
  short x2, y2;
  short x3, y3;
};
struct PacketFT3 {
  u_long tag;
  u_long rgbc;
  short x0, y0;
  PacketUv uv0;
  short x1, y1;
  PacketUv uv1;
  short x2, y2;
  PacketUv uv2;
};
struct PacketFT4 {
  u_long tag;
  u_long rgbc;
  short x0, y0;
  PacketUv uv0;
  short x1, y1;
  PacketUv uv1;
  short x2, y2;
  PacketUv uv2;
  short x3, y3;
  PacketUv uv3;
};
struct PacketG3 {
  u_long tag;
  u_long rgbc0;
  short x0, y0;
  u_long rgb1;
  short x1, y1;
  u_long rgb2;
  short x2, y2;
};
struct PacketG4 {
  u_long tag;
  u_long rgbc0;
  short x0, y0;
  u_long rgb1;
  short x1, y1;
  u_long rgb2;
  short x2, y2;
  u_long rgb3;
  short x3, y3;
};
struct PacketGT3 {
  u_long tag;
  u_long rgbc0;
  short x0, y0;
  PacketUv uv0;
  u_long rgb1;
  short x1, y1;
  PacketUv uv1;
  u_long rgb2;
  short x2, y2;
  PacketUv uv2;
};
struct PacketGT4 {
  u_long tag;
  u_long rgbc0;
  short x0, y0;
  PacketUv uv0;
  u_long rgb1;
  short x1, y1;
  PacketUv uv1;
  u_long rgb2;
  short x2, y2;
  PacketUv uv2;
  u_long rgb3;
  short x3, y3;
  PacketUv uv3;
};
// A colour word whose code is also set alone
union PacketColour {
  u_long both;
  struct {
    u8 r, g, b, code;
  } b;
};
struct PacketTile {
  u_long tag;
  PacketColour rgbc;
  short x0, y0;
  short w, h;
};

extern u8 *gPacketStart; // the GPU packets' buffer
extern u8 *gPacketNext;  // the next free packet
extern int gPacketSize;  // the buffer's size
extern u_long *gOt;      // this frame's ordering table
extern OtBuffer *gOtBuffer;
extern s8 gDrawBuffer; // the buffer drawn into, 0 or 1
extern Screen *gScreen;

#endif
