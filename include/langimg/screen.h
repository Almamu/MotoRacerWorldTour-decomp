#ifndef LANGIMG_SCREEN_H
#define LANGIMG_SCREEN_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/frame.h"
#include "psyq.h"

// A screen (a view drawn to): its rectangle, its ordering tables, its camera
// and the camera's lens (the camera's m_lens points at it). gScreen is the
// one being drawn. Its methods are chunk_65's (0x80095xxx).
//
// Its rectangle is laid out in an area (ScreenPlace): against its neighbours,
// each with a gap, or else by its position and size, each 0x7FFFFFFF when
// unset and, at most 1.0 (16.16), a fraction of the area; then its margins
// give its inner edges. Its depth is placed after the one before it
// (ScreenPlaceDepth). A setter clears m_placed.
struct Screen {
  int x, y;                             // its position
  int w, h;                             // its size
  int m_areaW, m_areaH;                 // 0x10, the area it's laid out in
  int m_left, m_right, m_top, m_bottom; // 0x18, its inner edges
  int m_cx, m_cy;                       // 0x28, its inner centre
  int m_innerW, m_innerH;               // 0x30, its inner size
  int m_placed;                         // 0x38, its rectangle up to date
  int m_depthPlaced;                    // 0x3C, its depth up to date
  int m_40, m_44; // m_44 set at each layout (ScreenList::SetLayout)
  int m_used;     // 0x48: the layout uses it (chosen, drawn into)
  int m_align;    // 0x4C: its texts' alignment (as HudText's m_align: 0x10,
                  // 0x20 across, 0x100, 0x200 down; 0x110 centred)
  Screen *m_prev; // 0x50, the one its depth is placed after
  Screen *m_nbLeft, *m_nbRight, *m_nbAbove, *m_nbBelow; // 0x54, its neighbours
  int m_width, m_height;                                // 0x64
  int m_posX, m_posY;                                   // 0x6C
  int m_gapLeft, m_gapRight, m_gapAbove, m_gapBelow; // 0x74, to the neighbours
  int m_marginLeft, m_marginRight, m_marginTop, m_marginBottom; // 0x84
  int m_94;          // only written, never read
  OtBuffer *m_ot;    // 0x98
  Camera *m_camera;  // 0x9C
  CameraLens m_lens; // 0xA0 (its m_focal, the focal length, is the GTE's
                     // projection distance)
  int m_focal;       // the focal length, << 12
  int m_F4;          // only written, never read
  short m_centreX, m_centreY;   // its centre (the renderer's)
  short m_centreX2, m_centreY2; // again, never read
  int m_depth;                  // 0x100, its depth's size
  int m_depthStart, m_depthEnd; // 0x104
  int m_depthScale;             // 0x10C, the ordering table's entries per depth
};

extern "C" {
void ScreenInit(
    Screen *o); // the constructor (its lens set up before, LensSetup)
int ScreenGetRect(Screen *o, RECT *r);      // its rectangle, if it's placed
int ScreenSetArea(Screen *o, int w, int h); // if both are at least 2
int ScreenSetLeft(Screen *o, Screen *nb, int gap);
int ScreenSetRight(Screen *o, Screen *nb, int gap);
int ScreenSetAbove(Screen *o, Screen *nb, int gap);
int ScreenSetBelow(Screen *o, Screen *nb, int gap);
int ScreenSetPrev(Screen *o, Screen *prev);
int ScreenSetWidth(Screen *o, int v);
int ScreenSetHeight(Screen *o, int v);
int ScreenSetX(Screen *o, int v);
int ScreenSetY(Screen *o, int v);
int ScreenSetMarginLeft(Screen *o, int v);
int ScreenSetMarginRight(Screen *o, int v);
int ScreenSetMarginTop(Screen *o, int v);
int ScreenSetMarginBottom(Screen *o, int v);
void ScreenRectMin(RECT *r);   // at least 2 by 2
int ScreenPlaceNop(Screen *o); // returns 1
int ScreenPlaceDepth(Screen *o);
int ScreenPlace(Screen *o);
void ScreenUpdateLens(
    Screen *o); // the lens's projection for its size, given to its camera
// The lens's scale set; for n > 0, its ordering tables (made if it has none)
// given n and x
int ScreenAllocOt(Screen *o, int a, int n, int x);
void ScreenFreeOt(Screen *o); // its ordering tables deleted
int ScreenSetDepth(Screen *o, int depth);
void ScreenDelete(Screen *o); // chunk_60: the destructor (ScreenFreeOt)
}

#endif
