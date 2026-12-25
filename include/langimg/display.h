#ifndef LANGIMG_DISPLAY_H
#define LANGIMG_DISPLAY_H

#include "common.h"
#include "psyq.h"
#include "langimg/frame.h"

// The display (chunks 51-52) and its list of screens (chunk_60). gDisplay
// is the PlayStation's: a base class (gDisplayBaseVtable, DisplayBase*)
// and the one that drives the GPU (gDisplayVtable, Display*, 0x184 bytes).
// No class is known for either, so the names are plain. Their vtables: 1
// the deleting destructor, 2 the setup, 3 closed, 4 the screen cleared, 5
// the frame begun (the packets' buffer set), 6 ended, 8 shown
// (DisplayFlip), 12 and 13 the packets' buffer allocated and freed, 14 a
// screen selected.

// An entry of the display's vtable (GCC 2's: the adjustment of this, then
// the function)
struct DisplayVtEntry {
    short m_delta;
    short m_index;
    int (*m_func)(void *self, int a);
};

// The screens drawn to, and the one selected (ScreenListSelect)
struct ScreenList {
    int m_n;
    u8 m_04[0x14];
    Screen **m_items; // 0x18
    u8 m_1C[0xC];
    int m_28; // 2 or 3 in some modes (chunks 35, 58 test it)
    u8 m_2C[4];
    OtBuffer *m_30; // the ordering tables DisplayFlip draws
    int m_cur;      // 0x34
};

struct Display {
    int m_00, m_04;
    int m_08; // 6 for the PlayStation's
    int m_0C, m_10, m_14, m_18;
    int m_1C; // set up (DisplaySetup's result)
    int m_20;
    int m_packetsSize;    // 0x24: a frame's
    u8 *m_packets;        // 0x28: the packets' buffer (both frames' halves)
    int m_2C;             // allocated above this size (0x800)
    ScreenList m_screens; // 0x30
    DisplayVtEntry *m_vt; // 0x68
    DRAWENV m_draw[2];    // 0x6C: each buffer's
    DISPENV m_disp[2];    // 0x124
    int m_wait;           // 0x14C: the frames each takes
    int m_frameLen;       // 0x150: the last one's length (lines)
    int m_vsync;          // 0x154: what VSync returned
    int m_drawTime;       // 0x158: the last drawing's (gDrawTime)
    int m_front;          // 0x15C: drawing to the buffer shown (interlaced, over 256 lines)
    int m_x, m_y;         // 0x160: the screen's position
    int m_168;
    u8 m_bg[3]; // 0x16C: the background's colour
    u8 m_16F;
    int m_peak;             // 0x170: the most packets a frame built (bytes)
    int (*m_hook)(void *a); // 0x174: called before drawing; 0 skips it
    void *m_hookArg;        // 0x178
    int m_17C;              // waits for m_wait frames
    int m_180;              // the background cleared (the environments' isbg)
};

extern "C" {
extern Display *gDisplay;
extern DisplayVtEntry gDisplayBaseVtable[], gDisplayVtable[];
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

int ScreenListFind(ScreenList *l, int last);
int ScreenListSelect(ScreenList *l, int i);
}

#endif
