#include "langimg/screen.h"
#include "langimg/font.h"
#include "langimg/mr3.h"

/* The screens (Screen): set up, laid out against their neighbours, placed,
 * their lens and ordering tables (chunk_66's head; Screen::Delete is at
 * screenlist.cpp's end). Between the world's renderer (render_world.cpp) and
 * the texture bank (vrm.cpp) in the original object; gScreen is defined with
 * that object's data, at vrm.cpp's end (docs/source_files.md). */

/* The constructor. */
void Screen::Init() {
  m_drawn = 1;
  x = SCREEN_UNSET;
  y = SCREEN_UNSET;
  w = SCREEN_UNSET;
  h = SCREEN_UNSET;
  m_areaW = 0;
  m_areaH = 0;
  m_centreX = 0;
  m_centreY = 0;
  m_centreX2 = 0;
  m_centreY2 = 0;
  m_depthPlaced = 0;
  m_depthKept = 0;
  m_placed = 0;
  m_used = 0;
  m_ot = 0;
  m_unused94 = 0;
  m_prev = 0;
  m_nbLeft = 0;
  m_nbRight = 0;
  m_nbAbove = 0;
  m_nbBelow = 0;
  m_posX = SCREEN_UNSET;
  m_posY = SCREEN_UNSET;
  m_width = SCREEN_UNSET;
  m_height = SCREEN_UNSET;
  m_gapLeft = 0;
  m_gapRight = 0;
  m_gapAbove = 0;
  m_gapBelow = 0;
  m_marginLeft = 0;
  m_marginRight = 0;
  m_marginTop = 0;
  m_marginBottom = 0;
  m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
  m_camera = 0;
  m_focal = 0x276000;
  m_unusedF4 = 0x276000;
  m_depth = 0;
  m_depthScale = 0;
  m_depthStart = 0x1000;
  m_depthEnd = 0x1000;
}

int Screen::GetRect(RECT *rect) {
  int ok = 0;

  if (m_placed) {
    rect->x = x;
    rect->y = y;
    rect->w = w;
    rect->h = h;
    ok = 1;
  }
  return ok;
}

/* The size set, if both are at least SCREEN_MIN_SIZE. */
int Screen::SetArea(int width, int height) {
  int ok = 0;

  if (width >= SCREEN_MIN_SIZE && height >= SCREEN_MIN_SIZE) {
    ok = 1;
    m_areaW = width;
    m_areaH = height;
  }
  return ok;
}

int Screen::SetLeft(Screen *neighbour, int gap) {
  m_nbLeft = neighbour;
  m_gapLeft = gap;
  m_placed = 0;
  return 1;
}

int Screen::SetRight(Screen *neighbour, int gap) {
  m_nbRight = neighbour;
  m_gapRight = gap;
  m_placed = 0;
  return 1;
}

int Screen::SetAbove(Screen *neighbour, int gap) {
  m_nbAbove = neighbour;
  m_gapAbove = gap;
  m_placed = 0;
  return 1;
}

int Screen::SetBelow(Screen *neighbour, int gap) {
  m_nbBelow = neighbour;
  m_gapBelow = gap;
  m_placed = 0;
  return 1;
}

int Screen::SetPrev(Screen *prev) {
  m_prev = prev;
  m_placed = 0;
  return 1;
}

int Screen::SetWidth(int width) {
  m_width = width;
  m_placed = 0;
  return 1;
}

int Screen::SetHeight(int height) {
  m_height = height;
  m_placed = 0;
  return 1;
}

int Screen::SetX(int posX) {
  m_posX = posX;
  m_placed = 0;
  return 1;
}

int Screen::SetY(int posY) {
  m_posY = posY;
  m_placed = 0;
  return 1;
}

int Screen::SetMarginLeft(int margin) {
  m_marginLeft = margin;
  m_placed = 0;
  return 1;
}

int Screen::SetMarginRight(int margin) {
  m_marginRight = margin;
  m_placed = 0;
  return 1;
}

int Screen::SetMarginTop(int margin) {
  m_marginTop = margin;
  m_placed = 0;
  return 1;
}

int Screen::SetMarginBottom(int margin) {
  m_marginBottom = margin;
  m_placed = 0;
  return 1;
}

/* At least SCREEN_MIN_SIZE by SCREEN_MIN_SIZE. */
void Screen::RectMin(RECT *rect) {
  if (rect->w < SCREEN_MIN_SIZE) {
    rect->w = SCREEN_MIN_SIZE;
  }
  if (rect->h < SCREEN_MIN_SIZE) {
    rect->h = SCREEN_MIN_SIZE;
  }
}

int Screen::PlaceNop() { return 1; }

/* Placed after the one before it (m_50), if that one is placed. */
int Screen::PlaceDepth() {
  m_depthPlaced = 1;
  if (m_prev) {
    if (m_prev->m_depthPlaced) {
      m_depthStart = m_prev->m_depthEnd + 0x1000;
    } else {
      m_depthPlaced = 0;
    }
  } else {
    m_depthStart = 0;
  }
  m_depthEnd = m_depthStart + m_depth;
  return 1;
}

/* Placed against its neighbours (m_54 left, m_58 right, m_5C above, m_60
 * below) or by its sizes and positions (or SCREEN_UNSET), then its
 * edges and centre; m_38 cleared if a neighbour isn't placed yet. */
// A size: absolute above 1.0 (16.16), else a fraction of the whole, stored in
// *out. Storing in each arm (not returning the value) makes a later read of the
// field a load: the original's lhu after the join where the two stores were
// cross-jumped into one.
inline void Screen::SizeStore(short *out, int size, int *whole, int inset) {
  if (size > SCREEN_WHOLE) {
    *out = size >> 16;
  } else {
    *out = size * (*whole - inset) >> 16;
  }
}
// The same, returned
inline int Screen::SizeFrom(int size, int *whole, int inset) {
  if (size > SCREEN_WHOLE) {
    return size >> 16;
  }
  return size * (*whole - inset) >> 16;
}

// Each leaf stores rect.w (rect.h) itself: jump2 cross-jumps those stores into
// the shared one the original's leaves jump to. A failed neighbour's block is
// the right (below) one's else, a leaf without neighbours keeps its x (y) in an
// int.
int Screen::Place() {
  int placed = 0;
  RECT rect;
  Screen *before, *after;
  short rightEdge;

  m_placed = 1;
  before = m_nbLeft;
  if (before) {
    after = m_nbRight;
    if (after) {
      if (!before->m_placed || !after->m_placed) {
        goto fail_x;
      }
      rect.x = m_gapLeft + (before->x + before->w);
      rect.w = after->x - m_gapRight - rect.x + 1;
    } else {
      if (!before->m_placed) {
        goto fail_x;
      }
      rect.x = m_gapLeft + (before->x + before->w);
      if (m_width != SCREEN_UNSET) {
        rect.w = SizeFrom(m_width, &m_areaW, 0);
      } else {
        rect.w = m_areaW - m_gapRight - rect.x;
      }
    }
  } else {
    Screen *neighbour;

    neighbour = m_nbRight;

    if (neighbour) {
      if (neighbour->m_placed) {
        rightEdge = neighbour->x - m_gapRight;
        if (m_width != SCREEN_UNSET) {
          SizeStore(&rect.w, m_width, &m_areaW, 0);
          rect.x = rightEdge - rect.w + 1;
        } else if (m_posX != SCREEN_UNSET) {
          SizeStore(&rect.x, m_posX, &m_areaW, 1);
          rect.w = rightEdge - rect.x + 1;
        } else {
          rect.x = m_gapLeft;
          rect.w = rightEdge - rect.x + 1;
        }
      } else {
      fail_x:
        m_placed = 0;
      }
    } else {
      int x;

      if (m_posX != SCREEN_UNSET) {
        x = SizeFrom(m_posX, &m_areaW, 1);
      } else {
        x = m_gapLeft;
      }
      rect.x = x;
      if (m_width != SCREEN_UNSET) {
        rect.w = SizeFrom(m_width, &m_areaW, 0);
      } else {
        rect.w = m_areaW - m_gapRight - x;
      }
    }
  }

  if (m_placed) {
    before = m_nbAbove;
    if (before) {
      after = m_nbBelow;
      if (after) {
        if (!before->m_placed || !after->m_placed) {
          goto fail_y;
        }
        rect.y = m_gapAbove + (before->y + before->h);
        rect.h = after->y - m_gapBelow - rect.y + 1;
      } else {
        if (!before->m_placed) {
          goto fail_y;
        }
        rect.y = m_gapAbove + (before->y + before->h);
        if (m_height != SCREEN_UNSET) {
          rect.h = SizeFrom(m_height, &m_areaH, 0);
        } else {
          rect.h = m_areaH - m_gapBelow - rect.y;
        }
      }
    } else {
      Screen *neighbour;

      neighbour = m_nbBelow;

      if (neighbour) {
        if (neighbour->m_placed) {
          int bottomEdge = neighbour->y - m_gapBelow;

          if (m_height != SCREEN_UNSET) {
            SizeStore(&rect.h, m_height, &m_areaH, 0);
            rect.y = bottomEdge - rect.h + 1;
          } else if (m_posY != SCREEN_UNSET) {
            SizeStore(&rect.y, m_posY, &m_areaH, 1);
            rect.h = bottomEdge - rect.y + 1;
          } else {
            rect.y = m_gapAbove;
            rect.h = bottomEdge - rect.y;
          }
        } else {
        fail_y:
          m_placed = 0;
        }
      } else {
        int y;

        if (m_posY != SCREEN_UNSET) {
          y = SizeFrom(m_posY, &m_areaH, 1);
        } else {
          y = m_gapAbove;
        }
        rect.y = y;
        if (m_height != SCREEN_UNSET) {
          rect.h = SizeFrom(m_height, &m_areaH, 0);
        } else {
          rect.h = m_areaH - m_gapBelow - y;
        }
      }
    }
  }
  if (m_placed) {
    placed = 1;
    Screen::RectMin(&rect);
    x = rect.x;
    w = rect.w;
    y = rect.y;
    h = rect.h;
    m_left = rect.x + m_marginLeft;
    m_right = rect.x + rect.w - 1 - m_marginRight;
    m_top = rect.y + m_marginTop;
    m_bottom = rect.y + rect.h - 1 - m_marginBottom;
    m_centreX2 = m_centreX = x + rect.w / 2;
    m_centreY2 = m_centreY = y + rect.h / 2;
  } else {
    x = 0;
    y = 0;
    w = SCREEN_MIN_SIZE;
    h = SCREEN_MIN_SIZE;
    m_left = 0;
    m_right = SCREEN_MIN_SIZE - 1;
    m_top = 0;
    m_bottom = SCREEN_MIN_SIZE - 1;
  }
  m_cx = (m_left + m_right) / 2;
  m_cy = (m_top + m_bottom) / 2;
  m_innerW = m_right - m_left + 1;
  m_innerH = m_bottom - m_top + 1;
  return placed;
}

// The projection's derived values (chunk_65's CameraLens::Update, chunk_60's
// CameraLens::Setup)
inline void CameraLens::Refresh() {
  int yScale = m_aspectNum * m_aspectScale / m_aspectDen;
  int focal;

  m_curFar = m_far;
  m_curNear = m_near;
  m_curWidth = m_width;
  m_curFov = m_fov;
  m_curHeight = m_height;
  m_yScale = yScale;
  focal = (m_width << 12) / (gTanTable[(m_fov / 2) & 0xFFF] * 2);
  m_focal = focal;
  m_vFov = ratan2(m_height << 12, focal * (yScale << 1)) * 2;
  m_yScaleSq = (m_yScale * m_yScale) >> 16;
  m_lodScale = (gTanTable[(m_curFov / 2) & 0xFFF] << 8) /
               gTanTable[(m_baseFov / 2) & 0xFFF];
}

/* The view's projection given its size, then passed to its owner. */
void Screen::UpdateLens() {
  CameraLens *lens = &m_lens;

  int width = w;
  int height = h;

  lens->m_width = width;
  lens->m_height = height;
  lens->Refresh();
  m_focal = lens->m_focal << 12;
  if (m_camera) {
    m_camera->m_lens = lens;
  }
}

/* The scale set (0x1555 when gWidescreen is set), then, for length > 0,
 * the object at 0x98 (made first if there's none) given length and margin
 * through its
 * third virtual function. Returns what that returned, or 0. */
// The scale stored in both branches (the stores cross-jumped into one, the
// value left in $v0 as the original's), and the object made inside the test
// of the one if, so ok stays a variable to the shared return.
int Screen::AllocOt(int kind, int length, int margin) {
  int ok = 0;
  CameraLens *lens = &m_lens;

  if (gWidescreen) {
    lens->m_aspectScale = 0x1555; // 4/3 (4.12)
  } else {
    lens->m_aspectScale = 0x1000; // 1.0
  }
  if (length > 0) {
    if (m_ot || (m_ot = new OtBuffer)) {
      ok = m_ot->SetSize(length, margin);
      lens->m_otLength = length;
    }
  }
  return ok;
}

void Screen::FreeOt() {
  if (m_ot) {
    delete m_ot;
  }
}

int Screen::SetDepth(int depth) {
  m_depth = depth;
  m_depthEnd = m_depthStart + depth;
  if (depth && m_ot) {
    m_depthScale = (m_ot->m_len << 18) / (depth >> 6);
  } else {
    m_depthScale = 0;
  }
  m_depthPlaced = 0;
  return 1;
}
