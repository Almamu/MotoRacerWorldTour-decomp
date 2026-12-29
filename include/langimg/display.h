#ifndef LANGIMG_DISPLAY_H
#define LANGIMG_DISPLAY_H

#include "common.h"
#include "langimg/displaybase.h"
#include "langimg/frame.h"
#include "langimg/vtable.h"
#include "psyq.h"
#include "stdarg.h"

// The PlayStation's (chunk_52, 0x184 bytes)
class Display : public DisplayBase {
public:
  DRAWENV m_draw[2]; // 0x6C: each buffer's
  DISPENV m_disp[2]; // 0x124
  int m_wait;        // 0x14C: the frames each takes
  int m_frameLen;    // 0x150: the last one's length (lines)
  int m_vsync;       // 0x154: what VSync returned
  int m_drawTime;    // 0x158: the last drawing's (gDrawTime)
  int m_front;       // 0x15C: drawing to the buffer shown (interlaced, over 256
                     // lines)
  int m_x, m_y;      // 0x160: the screen's position
  int m_168;         // only written, never read
  u8 m_bg[3];        // 0x16C: the background's colour
  u8 m_16F;          // no use as a field (only its place in the struct)
  int m_peak;        // 0x170: the most packets a frame built (bytes)
  int (*m_hook)(void *a); // 0x174: called before drawing; 0 skips it
  void *m_hookArg;        // 0x178
  int m_vsyncWait;        // Display::Flip waits for m_wait frames
  int m_clearBg;          // the background cleared (the environments' isbg)

  Display(); // its defaults (-fexceptions: see display.cpp)
  virtual ~Display();
  void Defaults();
  virtual int Setup(int a, int w, int h, int e);
  void ApplySettings();
  virtual int Close();
  // The callbacks (static: the system calls them)
  static void OnVSync();
  static void OnDrawSync();
  void SetCallbacks();   // this unused
  void ClearCallbacks(); // this unused
  virtual int BeginFrame();
  virtual Screen *SelectScreen(int i);
  virtual int Entry7();
  virtual int EndFrame(); // the ordering tables' link's result
  virtual int Clear(RECT *r);
  virtual int AllocPackets(int n);
  virtual int FreePackets();
  void SetVSyncHook(VSyncHook hook, int arg);
  virtual int Flip();
  void DrawAreas();
  void DrawArea(int x, int y, int w, int h);
};

// What makes the display, of a kind, and holds it (0x20 bytes)
class DisplayHolder {
public:
  int m_kind;         // 0x00: 6 for the PlayStation's
  Display *m_display; // 0x04
  int m_open;         // 0x08: DisplayHolder::Open's result
  short m_x, m_y;     // 0x0C: the screen's position
  short m_w, m_h;     // 0x10: the display's size
  int m_used; // bit 0 set by a module on it; 0 at each frame's start (chunk_26)
  int m_opening; // 0x18: while DisplayHolder::Open runs
  int m_1C;      // only written, never read

  DisplayHolder(int x, int y, int w, int h, int kind); // and opened
  int Open();
};

// The holders, one slot (gDisplayTable)
class DisplayTable {
public:
  DisplayHolder *m_items[1];

  // Its constructor and destructor (called by their symbols from its static
  // initializer and finalizer: gDisplayTable is defined as plain storage, so
  // GCC writes no initializer of its own)
  DisplayTable();
  ~DisplayTable();
  int Add(DisplayHolder *h); // its index, or -1
  int Find(DisplayHolder *h);
  Display *GetDisplay(int i);
  DisplayHolder *Get(int i);
};

extern "C" {
extern Display *gDisplay;
extern DisplayTable gDisplayTable;
extern int gDisplayTableRefs; // DisplayTableStaticInit's count

void DisplayTableStaticInit(void);
void DisplayTableStaticFini(void);
}

#endif
