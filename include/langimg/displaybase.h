#ifndef LANGIMG_DISPLAYBASE_H
#define LANGIMG_DISPLAYBASE_H

#include "common.h"
#include "langimg/frame.h"
#include "langimg/vtable.h"
#include "psyq.h"
#include "stdarg.h"

// The base class's vtable is a VtEntry table in displaytable.cpp
// (docs/decomp.md, "Vtables"), so GCC doesn't emit it. Display's (display.h)
// is GCC's own, in display.cpp: the reason the two classes have headers of
// their own.
#pragma interface

// The display (chunks 51-52) and its list of screens (chunk_60). gDisplay
// is the PlayStation's: a base class, DisplayBase, and the one that drives
// the GPU, Display (0x184 bytes); both names are placeholders. Their virtual
// functions, by vtable entry: 1 the deleting destructor, 2 the setup, 3
// closed, 4 the screen cleared, 5 the frame begun (the packets' buffer set),
// 6 ended, 8 shown (Flip), 12 and 13 the packets' buffer allocated and freed,
// 14 a screen selected. 8 is the base's Flip (it returns 0); 7 and 9 to 11
// aren't known (7 returns 0 or 1, 9 and 10 return 0, 11 clears m_04; nothing
// calls them), so they're named by slot: Entry7, Entry9, Entry10, Entry11.
//
// The display is made by a holder (DisplayHolder, of the kind to make, its
// size and position), and the holder kept in gDisplayTable, a table of one
// slot: a module on display i (its m_18) gets it with
// gDisplayTable.GetDisplay(i).

// The screens drawn to, and the one selected (Select). chunk_59
// makes them: m_leadCount screens first, then m_rows rows of m_rowLen (a
// player's row of screens: player i's first is m_leadCount + i * m_rowLen).
struct ScreenList {
  int m_n;           // m_leadCount + m_rows * m_rowLen
  int m_leadCount;   // the screens before the rows
  int m_rowLen;      // 0x08
  int m_rows;        // 0x0C
  int m_w, m_h;      // 0x10: the screens' size
  Screen **m_items;  // 0x18
  int m_screenCount; // how many m_24 holds
  int m_20;          // only written, never read
  Screen *m_screens; // the screens themselves
  int m_layout; // 0x28: the screens' layout (ScreenList::SetLayout's mode), -1
                // none
  int m_otKind; // passed to Screen::AllocOt; 1: the screens' tables linked
                // (ScreenList::LinkOts)
  OtBuffer *m_ots; // the ordering tables Display::Flip draws
  int m_cur;       // 0x34

  // chunk_58's: the constructor and destructor; the list made (a screens
  // before b rows of c, each n, w by h; k and fl and the arguments give the
  // edges' and the rows' screens their values); the screens laid out in mode
  // (unless they are already and force is 0), resized, deleted, one made anew;
  // brought up to date (unless skipped); their ordering tables cleared (each
  // frame's start) and linked after each other (its end); one by index
  ScreenList();
  ~ScreenList();
  int Make(int a, int b, int c, int n, int w, int h, int k, int fl, va_list ap);
  int SetLayout(int force, int mode, va_list ap);
  int Resize(int w, int h);
  int Free();
  Screen *NewScreen(int i);
  int Place(int all, int skip1, int skip2);
  int ClearOts();
  int LinkOts();
  Screen *GetAt(int row, int i); // row's i, after the m_leadCount first
  Screen *At(int i);             // as Get
  Screen *Get(int i);            // m_items[i]
  int Find(int last);
  int Select(int i);
  int CurrentRect(RECT *r); // the selected screen's, if placed
};

// What's called each vertical blank (gVSyncHook, chunk_52's)
typedef void (*VSyncHook)(int a);

// The base class (gDisplayTable's file): its fields, then the vtable pointer
// at 0x68
class DisplayBase {
public:
  int m_00, m_04; // m_00 only cleared; m_04 cleared, and while it's set the
                  // module runner draws none of the display's modules
  int m_kind;     // 6 for the PlayStation's
  int m_width, m_height; // DisplayBase::Setup's (the screens' size)
  int m_14, m_18;        // and its other two, never read
  int m_ready; // set up (Display::Setup's result): drawn each frame (chunk_26)
  int m_20;    // only written, never read
  int m_packetsSize;    // 0x24: a frame's
  u8 *m_packets;        // 0x28: the packets' buffer (both frames' halves)
  int m_2C;             // allocated above this size (0x800)
  ScreenList m_screens; // 0x30

  DisplayBase();
  virtual ~DisplayBase();
  virtual int Setup(int a, int w, int h, int e);
  virtual int Close();
  virtual int Clear(RECT *r); // r unread here
  virtual int BeginFrame();
  virtual int EndFrame(); // the ordering tables' link's result
  virtual int Entry7();
  virtual int Flip();
  virtual int Entry9();
  virtual int Entry10();
  virtual int Entry11();
  virtual int AllocPackets(int n);
  virtual int FreePackets();
  // Screen i selected and made the one drawn to
  virtual Screen *SelectScreen(int i);
  // Its screens made (ScreenList::Make, with i | 0x20); it returns Make's
  // result, which loading.cpp reads
  int MakeScreens(int a, int b, int c, int e, int f, int g, int h, int i, ...);
  // The screens laid out in mode (ScreenList::SetLayout)
  int SetLayout(int force, int mode, va_list ap);
};

// A display's vtable pointer, for the virtual calls still written by hand
#define DISPLAY_VT(d) (*(VtEntry **)((u8 *)(d) + 0x68))

#endif
