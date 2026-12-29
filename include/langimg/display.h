#ifndef LANGIMG_DISPLAY_H
#define LANGIMG_DISPLAY_H

#include "common.h"
#include "langimg/frame.h"
#include "langimg/vtable.h"
#include "psyq.h"
#include "stdarg.h"

// The display (chunks 51-52) and its list of screens (chunk_60). gDisplay
// is the PlayStation's: a base class (gDisplayBaseVtable, DisplayBase*)
// and the one that drives the GPU (gDisplayVtable, Display*, 0x184 bytes).
// No class is known for either, so the names are plain. Their vtables: 1
// the deleting destructor, 2 the setup, 3 closed, 4 the screen cleared, 5
// the frame begun (the packets' buffer set), 6 ended, 8 shown
// (DisplayFlip), 12 and 13 the packets' buffer allocated and freed, 14 a
// screen selected. 8 is the base's DisplayBaseFlip (it returns 0); 7 and 9
// to 11 aren't known (7 returns 0 or 1, 9 and 10 return 0, 11 clears m_04;
// nothing calls them), so they're named by slot: DisplayBaseEntry7 (0),
// DisplayEntry7 (1), DisplayBaseEntry9, 10 and 11.
//
// The display is made by a holder (DisplayHolder, of the kind to make, its
// size and position), and the holder kept in gDisplayTable, a table of one
// slot: a module on display i (its m_18) gets it with
// DisplayTableGetDisplay(&gDisplayTable, i).

// The display's vtable entries (vtable.h's VtEntry) are called on the display
// and an argument: ((int (*)(void *, int))e->m_func)(...)

// The screens drawn to, and the one selected (ScreenListSelect). chunk_59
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
  int m_layout;    // 0x28: the screens' layout (ScreenListSetLayout's mode), -1
                   // none
  int m_otKind;    // passed to ScreenAllocOt; 1: the screens' tables linked
                   // (ScreenListLinkOts)
  OtBuffer *m_ots; // the ordering tables DisplayFlip draws
  int m_cur;       // 0x34
};

struct Display {
  int m_00, m_04; // m_00 only cleared; m_04 cleared, and while it's set the
                  // module runner draws none of the display's modules
  int m_kind;     // 6 for the PlayStation's
  int m_width, m_height; // DisplayBaseSetup's (the screens' size)
  int m_14, m_18;        // and its other two, never read
  int m_ready; // set up (DisplaySetup's result): drawn each frame (chunk_26)
  int m_20;    // only written, never read
  int m_packetsSize;    // 0x24: a frame's
  u8 *m_packets;        // 0x28: the packets' buffer (both frames' halves)
  int m_2C;             // allocated above this size (0x800)
  ScreenList m_screens; // 0x30
  VtEntry *m_vt;        // 0x68
  DRAWENV m_draw[2];    // 0x6C: each buffer's
  DISPENV m_disp[2];    // 0x124
  int m_wait;           // 0x14C: the frames each takes
  int m_frameLen;       // 0x150: the last one's length (lines)
  int m_vsync;          // 0x154: what VSync returned
  int m_drawTime;       // 0x158: the last drawing's (gDrawTime)
  int m_front;  // 0x15C: drawing to the buffer shown (interlaced, over 256
                // lines)
  int m_x, m_y; // 0x160: the screen's position
  int m_168;    // only written, never read
  u8 m_bg[3];   // 0x16C: the background's colour
  u8 m_16F;     // no use as a field (only its place in the struct)
  int m_peak;   // 0x170: the most packets a frame built (bytes)
  int (*m_hook)(void *a); // 0x174: called before drawing; 0 skips it
  void *m_hookArg;        // 0x178
  int m_vsyncWait;        // DisplayFlip waits for m_wait frames
  int m_clearBg;          // the background cleared (the environments' isbg)
};

// What makes the display, of a kind, and holds it (0x20 bytes)
struct DisplayHolder {
  int m_kind;         // 0x00: 6 for the PlayStation's
  Display *m_display; // 0x04
  int m_open;         // 0x08: DisplayHolderOpen's result
  short m_x, m_y;     // 0x0C: the screen's position
  short m_w, m_h;     // 0x10: the display's size
  int m_used; // bit 0 set by a module on it; 0 at each frame's start (chunk_26)
  int m_opening; // 0x18: while DisplayHolderOpen runs
  int m_1C;      // only written, never read
};

// The holders, one slot (gDisplayTable)
struct DisplayTable {
  DisplayHolder *m_items[1];
};

extern "C" {
extern Display *gDisplay;
extern DisplayTable gDisplayTable;
extern int gDisplayTableRefs; // DisplayTableStaticInit's count
extern VtEntry gDisplayBaseVtable[], gDisplayVtable[];
// What's called each vertical blank (gVSyncHook, chunk_52's)
typedef void (*VSyncHook)(int a);

Display *DisplayBaseInit(Display *o);
void DisplayBaseDelete(Display *o, int flags);
int DisplayBaseSetup(Display *o, int a, int w, int h, int e);
int DisplayBaseClose(Display *o);
int DisplayBaseClear(void);
int DisplayBaseBeginFrame(Display *o);
void DisplayBaseEndFrame(Display *o);
int DisplayBaseAllocPackets(Display *o, int n);
int DisplayBaseFreePackets(Display *o);
Screen *DisplayBaseSelectScreen(Display *o, int i);
int DisplayBaseFlip(void);

void DisplayDelete(Display *o, int flags);
void DisplayDefaults(Display *o);
int DisplaySetup(Display *o, int a, int w, int h, int e);
void DisplayApplySettings(Display *o);
int DisplayClose(Display *o); // o unused
void DisplayOnVSync(void);
void DisplayOnDrawSync(void);
void DisplaySetCallbacks(Display *o);   // o unused
void DisplayClearCallbacks(Display *o); // o unused
int DisplayBeginFrame(Display *o);
void DisplaySelectScreen(Display *o, int i);
void DisplayEndFrame(Display *o);
int DisplayClear(Display *o, RECT *r);
int DisplayAllocPackets(Display *o, int n);
int DisplayFreePackets(Display *o);
void DisplaySetVSyncHook(Display *o, VSyncHook hook, int arg);
int DisplayFlip(Display *o);
void DisplayDrawAreas(Display *o);
void DisplayDrawArea(Display *o, int x, int y, int w, int h);
// The screens laid out in mode (ScreenListSetLayout), unless they are
// already and force is 0
int DisplaySetLayout(Display *o, int force, int mode, va_list ap);

DisplayHolder *DisplayHolderInit(DisplayHolder *o, int x, int y, int w, int h,
                                 int kind);
int DisplayHolderOpen(DisplayHolder *o);

DisplayTable *DisplayTableInit(DisplayTable *t);
void DisplayTableDelete(DisplayTable *t, int flags);
int DisplayTableAdd(DisplayTable *t, DisplayHolder *h); // its index, or -1
int DisplayTableFind(DisplayTable *t, DisplayHolder *h);
Display *DisplayTableGetDisplay(DisplayTable *t, int i);
DisplayHolder *DisplayTableGet(DisplayTable *t, int i);
void DisplayTableStaticInit(void);
void DisplayTableStaticFini(void);

int ScreenListFind(ScreenList *l, int last);
int ScreenListSelect(ScreenList *l, int i);
Screen *ScreenListGet(ScreenList *l, int i); // m_items[i]
Screen *ScreenListGetAt(ScreenList *l, int row,
                        int i); // row's i, after the m_leadCount first
int ScreenListSetLayout(ScreenList *l, int force, int mode, va_list ap);
// chunk_58's: the constructor and destructor; the list made (a screens before b
// rows of c, each n, w by h; k and fl and the arguments give the edges' and the
// rows' screens their values); the screens resized, deleted, one made anew;
// brought up to date (unless skipped); their ordering tables cleared (each
// frame's start) and linked after each other (its end); one by index (as
// ScreenListGet)
ScreenList *ScreenListInit(ScreenList *g);
void ScreenListDelete(ScreenList *g, int f);
int ScreenListMake(ScreenList *g, int a, int b, int c, int n, int w, int h,
                   int k, int fl, va_list ap);
int ScreenListResize(ScreenList *g, int w, int h);
int ScreenListFree(ScreenList *g);
Screen *ScreenListNewScreen(ScreenList *g, int i);
int ScreenListPlace(ScreenList *g, int all, int skip1, int skip2);
int ScreenListClearOts(ScreenList *g);
int ScreenListLinkOts(ScreenList *g);
Screen *ScreenListAt(ScreenList *g, int i);
int ScreenListCurrentRect(ScreenList *g,
                          RECT *r); // the selected screen's, if placed
}

#endif
