#ifndef LANGIMG_DISPLAY_H
#define LANGIMG_DISPLAY_H

#include "common.h"
#include "langimg/frame.h"
#include "langimg/vtable.h"
#include <libgpu.h>
#include <stdarg.h>

// The display (chunks 51-52) and its list of screens (chunk_60). gDisplay
// is the PlayStation's: a base class, DisplayBase, and the one that drives
// the GPU, Display (0x184 bytes); both names are placeholders. Their virtual
// functions are GCC's: each class's vtable is written where its destructor
// is defined (DisplayBase's in displaytable.cpp's data, Display's in
// display.cpp's .rodata, a -G0 file).
//
// The display is made by a holder (DisplayHolder, of the kind to make, its
// size and position), and the holder kept in gDisplayTable, a table of one
// slot: a module on display i (its m_18) gets it with
// gDisplayTable.GetDisplay(i).

// m_otKind: the screens' tables linked (LinkOts)
#define SCREEN_LIST_OT_LINKED 1

// The screens drawn to, and the one selected (Select). chunk_59
// makes them: m_leadCount screens first, then m_rows rows of m_rowLen (a
// player's row of screens: player i's first is m_leadCount + i * m_rowLen).
struct ScreenList {
  // Make's fl: what it does and which arguments follow, by screen
  enum {
    MAKE_DEPTH = 2,        // each screen's depth (Screen::SetDepth)
    MAKE_OT = 4,           // each screen's ordering table's size (AllocOt)
    MAKE_NO_SCREENS = 8,   // the screens not made (NewScreen)
    MAKE_BACKWARDS = 0x10, // the screens made from the last one
    MAKE_OT_SECOND = 0x40  // and its second value, after MAKE_OT's
  };
  // m_layout: SetLayout's modes, or none (CModuleMr3::Attach picks one by
  // the players and gGameState's split mode)
  enum {
    LAYOUT_NONE = -1,
    LAYOUT_ONE_ROW,     // one row of screens, the one player's
    LAYOUT_TILED,       // every screen over the whole area
    LAYOUT_ABOVE_BELOW, // two rows, one above the other
    LAYOUT_SIDE_BY_SIDE // two rows side by side
  };

  int m_n;           // m_leadCount + m_rows * m_rowLen
  int m_leadCount;   // the screens before the rows
  int m_rowLen;      // 0x08
  int m_rows;        // 0x0C
  int m_w, m_h;      // 0x10: the screens' size
  Screen **m_items;  // 0x18
  int m_screenCount; // how many m_24 holds
  int m_unused20;    // only written, never read
  Screen *m_screens; // the screens themselves
  int m_layout; // 0x28: the screens' layout (ScreenList::SetLayout's mode), or
                // LAYOUT_NONE
  int m_otKind; // passed to Screen::AllocOt; SCREEN_LIST_OT_LINKED
  OtBuffer *m_ots; // the ordering tables Display::Flip draws
  int m_cur;       // 0x34

  // chunk_58's: the constructor and destructor; the list made (lead screens
  // before rows rows of rowLen, screens of them, width by height; otKind and
  // flags and the arguments give the edges' and the rows' screens their
  // values); the screens laid out in mode
  // (unless they are already and force is 0), resized, deleted, one made anew;
  // brought up to date (unless skipped); their ordering tables cleared (each
  // frame's start) and linked after each other (its end); one by index
  ScreenList();
  ~ScreenList();
  int Make(int lead, int rows, int rowLen, int screens, int width, int height,
           int otKind, int flags, va_list ap);
  int SetLayout(int force, int mode, va_list ap);
  int Resize(int width, int height);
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
  int CurrentRect(RECT *rect); // the selected screen's, if placed
};

// What's called each vertical blank (gVSyncHook, chunk_52's)
typedef void (*VSyncHook)(int a);

// The display's kinds (m_kind, DisplayHolder's): the ports' platforms, only
// the PlayStation's made
#define DISPLAY_BASE_KIND_PLAYSTATION 6
#define DISPLAY_BASE_MIN_PACKETS_SIZE 0x800 // m_minPacketsSize

// The base class (gDisplayTable's file): its fields, then the vtable pointer
// at 0x68
class DisplayBase {
public:
  int m_unused00; // only cleared
  int m_lost; // while it's set the module runner draws none of the display's
              // modules; Restore clears it
  int m_kind; // DISPLAY_BASE_KIND_PLAYSTATION
  int m_width, m_height; // DisplayBase::Setup's (the screens' size)
  int m_depth;           // its colour depth (16), never read
  int m_unusedSetupArg;  // DisplayBase::Setup's first (0), never read
  int m_ready; // set up (Display::Setup's result): drawn each frame (chunk_26)
  int m_unused20;       // only cleared
  int m_packetsSize;    // 0x24: a frame's
  u8 *m_packets;        // 0x28: the packets' buffer (both frames' halves)
  int m_minPacketsSize; // AllocPackets allocates only above it
  ScreenList m_screens; // 0x30

  DisplayBase();
  virtual ~DisplayBase();
  virtual int Setup(int unused, int width, int height, int depth);
  virtual int Close();
  virtual int Clear(RECT *rect); // rect unread here
  virtual int BeginFrame();
  virtual int EndFrame(); // the ordering tables' link's result
  // The frame rendered, between EndFrame and Flip (the module runner calls it
  // when a module drew, the track records each frame): the base renders
  // nothing (0); Display returns 1, its GPU drawing is in Flip
  virtual int Render();
  virtual int Flip();
  // The display's surface locked and unlocked, and restored once lost
  // (m_lost cleared). Nothing calls them; the base's Lock and Unlock return
  // 0 and nothing overrides them. The names are guesses from the PC-style
  // interface the class has (a lost surface isn't drawn to), not the game's
  virtual int Lock();
  virtual int Unlock();
  virtual int Restore();
  virtual int AllocPackets(int size);
  virtual int FreePackets();
  // Screen i selected and made the one drawn to
  virtual Screen *SelectScreen(int i);
  // Its screens made (ScreenList::Make, with flags | 0x20); it returns Make's
  // result, which loading.cpp reads
  int MakeScreens(int lead, int rows, int rowLen, int screens, int width,
                  int height, int otKind, int flags, ...);
  // The screens laid out in mode (ScreenList::SetLayout)
  int SetLayout(int force, int mode, va_list ap);
};

// A display's vtable pointer (GCC's, after the base's data), for the one
// virtual call still written by hand: CardTask::DrawGaugeAt's SelectScreen,
// whose registers g->SelectScreen(0) doesn't give (cardpages.cpp)
#define DISPLAY_VT(d) (*(VtEntry **)((u8 *)(d) + 0x68))

// the two buffers' lines, one above the other up to it
#define DISPLAY_BUFFER_HEIGHT 256
#define DISPLAY_VRAM_HEIGHT 512 // VRAM's lines (Clear)
// PAL's horizontal blanks a vertical blank (Flip)
#define DISPLAY_LINES_PER_FRAME 312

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
  int m_unused168;   // only written, never read
  u8 m_bg[3];        // 0x16C: the background's colour
  int m_peak;        // 0x170: the most packets a frame built (bytes)
  int (*m_hook)(void *arg); // 0x174: called before drawing; 0 skips it
  void *m_hookArg;          // 0x178
  int m_vsyncWait;          // Display::Flip waits for m_wait frames
  int m_clearBg;            // the background cleared (the environments' isbg)

  Display(); // its defaults (-fexceptions: see display.cpp)
  virtual ~Display();
  void Defaults();
  virtual int Setup(int unused, int width, int height, int depth);
  void ApplySettings();
  virtual int Close();
  // The callbacks (static: the system calls them)
  static void OnVSync();
  static void OnDrawSync();
  void SetCallbacks();   // this unused
  void ClearCallbacks(); // this unused
  virtual int BeginFrame();
  virtual Screen *SelectScreen(int i);
  virtual int Render();
  virtual int EndFrame(); // the ordering tables' link's result
  virtual int Clear(RECT *rect);
  virtual int AllocPackets(int size);
  virtual int FreePackets();
  void SetVSyncHook(VSyncHook hook, int arg);
  virtual int Flip();
  void DrawAreas();
  void DrawArea(int x, int y, int width, int height);
  // The progress gauge's ends (gProgressGauge) from its screens' layout for
  // the race module r (racepanel.cpp)
  void PlaceProgressGauge(struct CModuleMr3 *r);
};

#define DISPLAY_USED_BY_MODULE 1 // DisplayHolder::m_used's bit

// What makes the display, of a kind, and holds it (0x20 bytes)
class DisplayHolder {
public:
  int m_kind;         // 0x00: DISPLAY_BASE_KIND_PLAYSTATION
  Display *m_display; // 0x04
  int m_open;         // 0x08: DisplayHolder::Open's result
  short m_x, m_y;     // 0x0C: the screen's position
  short m_w, m_h;     // 0x10: the display's size
  int m_used;         // DISPLAY_USED_BY_MODULE set by a module on it; 0 at each
                      // frame's start (chunk_26)
  int m_opening;      // 0x18: while DisplayHolder::Open runs
  int m_unused1C;     // only written, never read

  DisplayHolder(int x, int y, int width, int height, int kind); // and opened
  int Open();
};

#define DISPLAY_TABLE_MAX_DISPLAYS 1

// The holders, one slot (gDisplayTable)
class DisplayTable {
public:
  DisplayHolder *m_items[DISPLAY_TABLE_MAX_DISPLAYS];

  DisplayTable();
  ~DisplayTable();
  int Add(DisplayHolder *holder); // its index, or -1
  int Find(DisplayHolder *holder);
  Display *GetDisplay(int i);
  DisplayHolder *Get(int i);
};

extern Display *gDisplay;
// Built and destroyed by displaytable.cpp's static initializer and finalizer
// (GCC's, under its sentry: -fconserve-space)
extern DisplayTable gDisplayTable;

#endif
