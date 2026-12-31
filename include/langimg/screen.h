#ifndef LANGIMG_SCREEN_H
#define LANGIMG_SCREEN_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/frame.h"
#include "langimg/units.h"
#include <libgpu.h>

// A screen (a view drawn to): its rectangle, its ordering tables, its camera
// and the camera's lens (the camera's m_lens points at it). gScreen is the
// one being drawn. Its methods are chunk_65's (0x80095xxx).
//
// Its rectangle is laid out in an area (Screen::Place): against its neighbours,
// each with a gap, or else by its position and size, each SCREEN_UNSET when
// unset and, at most 1.0 (16.16), a fraction of the area; then its margins
// give its inner edges. Its depth is placed after the one before it
// (Screen::PlaceDepth). A setter clears m_placed.
// A screen rectangle's least width and height
#define SCREEN_MIN_SIZE 2

#define SCREEN_UNSET 0x7FFFFFFF // a position or size not set
#define SCREEN_WHOLE 0x10000    // 1.0 (16.16): the whole area

struct Screen {
  int x, y;                             // its position
  int w, h;                             // its size
  int m_areaW, m_areaH;                 // 0x10, the area it's laid out in
  int m_left, m_right, m_top, m_bottom; // 0x18, its inner edges
  int m_cx, m_cy;                       // 0x28, its inner centre
  int m_innerW, m_innerH;               // 0x30, its inner size
  int m_placed;                         // 0x38, its rectangle up to date
  int m_depthPlaced;                    // 0x3C, its depth up to date
  // only cleared: with m_depthPlaced it would keep the depth from being
  // placed again (ScreenList's depth pass)
  int m_depthKept;
  // its OT chained into the frame's when it's used (ScreenList's chaining);
  // set at each layout (ScreenList::SetLayout), never cleared
  int m_drawn;
  int m_used;     // 0x48: the layout uses it (chosen, drawn into)
  int m_align;    // 0x4C: its texts' anchor (Font::ANCHOR_*, as HudText's
                  // m_align)
  Screen *m_prev; // 0x50, the one its depth is placed after
  Screen *m_nbLeft, *m_nbRight, *m_nbAbove, *m_nbBelow; // 0x54, its neighbours
  int m_width, m_height;                                // 0x64
  int m_posX, m_posY;                                   // 0x6C
  int m_gapLeft, m_gapRight, m_gapAbove, m_gapBelow; // 0x74, to the neighbours
  int m_marginLeft, m_marginRight, m_marginTop, m_marginBottom; // 0x84
  int m_unused94;    // only cleared, never read
  OtBuffer *m_ot;    // 0x98
  Camera *m_camera;  // 0x9C
  CameraLens m_lens; // 0xA0 (its m_focal, the focal length, is the GTE's
                     // projection distance)
  int m_focal;       // the focal length, << 12
  int m_unusedF4; // only written (0x276000, then the race module's), never read
  short m_centreX, m_centreY;   // its centre (the renderer's)
  short m_centreX2, m_centreY2; // again, never read
  int m_depth;                  // 0x100, its depth's size
  int m_depthStart, m_depthEnd; // 0x104
  int m_depthScale;             // 0x10C, the ordering table's entries per depth

  // The constructor and destructor are inline (the list's new and delete
  // inline them): its lens set up first (CameraLens::Setup, chunk_60's), then
  // Init; Delete when it's deleted
  Screen() {
    CameraLens *l = &m_lens;

    l->m_far = 0xC8;
    l->m_near = 0x96;
    l->m_otLength = 0x800;
    l->m_aspectNum = 0x37;
    l->m_width = 0x200;
    l->m_aspectDen = 0x4C;
    l->m_height = 0x100;
    l->m_fov = l->m_baseFov = DEGREES(60);
    l->m_aspectScale = ONE;
    l->Setup();
    Init();
  }
  ~Screen() { Delete(); }
  void Init();             // chunk_65's: its fields (its lens set up before)
  void Delete();           // chunk_60's: its ordering tables freed (FreeOt)
  int GetRect(RECT *rect); // its rectangle, if it's placed
  // Where it was placed: its position and size, its inner edges and centre
  int X() { return x; }
  int Width() { return w; }
  int Height() { return h; }
  int Left() { return m_left; }
  int Right() { return m_right; }
  int Top() { return m_top; }
  int Bottom() { return m_bottom; }
  int CentreX() { return m_cx; }
  int CentreY() { return m_cy; }
  int SetArea(int width, int height); // if both are at least SCREEN_MIN_SIZE
  int SetLeft(Screen *nb, int gap);
  int SetRight(Screen *nb, int gap);
  int SetAbove(Screen *nb, int gap);
  int SetBelow(Screen *nb, int gap);
  int SetPrev(Screen *prev);
  int SetWidth(int width);
  int SetHeight(int height);
  int SetX(int posX);
  int SetY(int posY);
  int SetMarginLeft(int margin);
  int SetMarginRight(int margin);
  int SetMarginTop(int margin);
  int SetMarginBottom(int margin);
  int PlaceNop(); // returns 1
  int PlaceDepth();
  int Place();
  // A size or position: absolute above 1.0 (16.16), else a fraction of the
  // whole less d; stored in *out, or returned (screen.cpp's inlines)
  static inline void SizeStore(short *out, int size, int *whole, int inset);
  static inline int SizeFrom(int size, int *whole, int inset);
  void UpdateLens(); // the lens's projection for its size, given to its camera
  // The lens's scale set; for n > 0, its ordering tables (made if it has
  // none) given n and x
  int AllocOt(int kind, int length, int margin);
  void FreeOt(); // its ordering tables deleted
  int SetDepth(int depth);

  static void
  RectMin(RECT *rect); // a rectangle made at least SCREEN_MIN_SIZE square
};

#endif
