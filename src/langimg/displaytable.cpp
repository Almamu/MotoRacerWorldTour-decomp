#include "common.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/ease.h"
#include "langimg/font.h"
#include "langimg/screen.h"
#include "langimg/sprite.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgpu.h>
#include <stdarg.h>
#include <stdlib.h>

/* The display table's file (docs/source_files.md): textured sprites, a camera's
 * motion, the display base class and the table of displays, up to
 * its static initializer (GCC's); its data ends with the base
 * class's vtable. It was chunk_51's middle: the animations before it are
 * canim.cpp, the display after it chunk_52.
 * (docs/matching/issue-52-langimg-chunk51.md) */

extern int gUnreadDisplayWord;

// A sprite of texture t at (x, y), placed by align (ALIGN_*), drawn in the
// text's mode and colour, then its texture page
int VrmTexture::Draw(int align, int x, int y) {
  int width = m_u1 - m_u0 + 1;
  int height = m_v2 - m_v0 + 1;
  u_long *packet;

  switch (align & VRM_TEXTURE_ALIGN_ACROSS) {
  case ALIGN_CENTRE:
    x -= width / 2;
    break;
  case ALIGN_RIGHT:
    x -= width;
    break;
  }
  switch (align & VRM_TEXTURE_ALIGN_DOWN) {
  case ALIGN_MIDDLE:
    y -= height / 2;
    break;
  case ALIGN_BOTTOM:
    y -= height;
    break;
  }
  packet = (u_long *)gPacketNext;
  packet[0] = 4 << GPU_TAG_LEN_SHIFT;
  if (gSpriteMode & Font::MODE_COLOUR) {
    if (gSpriteMode & Font::MODE_SEMI_TRANS) {
      packet[1] = (GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT |
                  (gSpriteColour.m_rgb.m_blue << 16) |
                  (gSpriteColour.m_rgb.m_green << 8) |
                  gSpriteColour.m_rgb.m_red;
    } else {
      packet[1] =
          GPU_SPRT << GPU_CODE_SHIFT | (gSpriteColour.m_rgb.m_blue << 16) |
          (gSpriteColour.m_rgb.m_green << 8) | gSpriteColour.m_rgb.m_red;
    }
  } else if (gSpriteMode & Font::MODE_SEMI_TRANS) {
    int grey = gSpriteLevel;

    packet[1] = (GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | (grey << 16) |
                (grey << 8) | grey;
  } else {
    switch (gSpriteMode & FONT_MODE_RATE_MASK) {
    case 0: {
      int grey = gSpriteLevel;

      packet[1] =
          GPU_SPRT << GPU_CODE_SHIFT | (grey << 16) | (grey << 8) | grey;
      break;
    }
    case 1:
      packet[1] = gSpriteLevel | GPU_SPRT << GPU_CODE_SHIFT;
      break;
    case 2:
      packet[1] = (gSpriteLevel << 8) | GPU_SPRT << GPU_CODE_SHIFT;
      break;
    case 3:
      packet[1] = (gSpriteLevel << 16) | GPU_SPRT << GPU_CODE_SHIFT;
      break;
    }
  }
  {
    u16 uv = *(u16 *)&m_u0;
    u16 clut = m_clut;

    packet[4] = XY(width, height);
    packet[2] = XY(x, y);
    packet[3] = uv | (clut << 16);
  }
  {
    int otIndex = 1;

    if (otIndex >= gOtBuffer->m_len) {
      otIndex = gOtBuffer->m_len - 1;
    }

    ADD_PRIM(gOt + otIndex, gPacketNext);
  }
  gPacketNext += 5 * sizeof(u_long); // the tag and the sprite's four words
  {
    u16 *tpage = &m_tpage;

    *tpage &= ~GPU_DRAW_RATE;
    *tpage |= (gSpriteMode & FONT_MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
  }
  {
    u_long *modePacket = (u_long *)gPacketNext;

    modePacket[0] = 1 << GPU_TAG_LEN_SHIFT;
    modePacket[1] = (m_tpage & GPU_TPAGE_MASK) |
                    (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
  }
  {
    int otIndex = 1;

    if (otIndex >= gOtBuffer->m_len) {
      otIndex = gOtBuffer->m_len - 1;
    }

    ADD_PRIM(gOt + otIndex, gPacketNext);
  }
  gPacketNext += 2 * sizeof(u_long);
  return 1;
}

// A sprite of texture t at (x, y), its size scaled by scaleX and scaleY (4.12;
// their inverse when scaled), placed by align (0x10/0x20 centred/right,
// 0x100/0x200 middle/bottom), drawn in the text's mode and colour (The
// texture's fourth UV pair is read at 0xA, not VrmTexture's 0xC.)
int VrmTexture::DrawScaled(int align, int x, int y, int scaleX, int scaleY,
                           int scaled) {
  int width, height, right;
  u_long *packet;

  if (scaled) {
    if (!scaleX) {
      scaleX = 1;
    }
    if (!scaleY) {
      scaleY = 1;
    }
    width = ((m_u1 - m_u0 + 1) << 12) / scaleX;
    height = ((m_v2 - m_v0 + 1) << 12) / scaleY;
  } else {
    width = (m_u1 - m_u0 + 1) * scaleX / 4096;
    height = (m_v2 - m_v0 + 1) * scaleY / 4096;
  }
  switch (align & VRM_TEXTURE_ALIGN_ACROSS) {
  case ALIGN_CENTRE:
    x -= width / 2;
    break;
  case ALIGN_RIGHT:
    x -= width;
    break;
  }
  switch (align & VRM_TEXTURE_ALIGN_DOWN) {
  case ALIGN_MIDDLE:
    y -= height / 2;
    break;
  case ALIGN_BOTTOM:
    y -= height;
    break;
  }
  m_tpage &= ~GPU_DRAW_RATE;
  m_tpage |= (gSpriteMode & FONT_MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
  packet = (u_long *)gPacketNext;
  packet[0] = 9 << GPU_TAG_LEN_SHIFT;
  if (gSpriteMode & Font::MODE_COLOUR) {
    if (gSpriteMode & Font::MODE_SEMI_TRANS) {
      packet[1] = (GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT |
                  (gSpriteColour.m_rgb.m_blue << 16) |
                  (gSpriteColour.m_rgb.m_green << 8) |
                  gSpriteColour.m_rgb.m_red;
    } else {
      packet[1] =
          GPU_SPRT << GPU_CODE_SHIFT | (gSpriteColour.m_rgb.m_blue << 16) |
          (gSpriteColour.m_rgb.m_green << 8) | gSpriteColour.m_rgb.m_red;
    }
  } else if (gSpriteMode & Font::MODE_SEMI_TRANS) {
    int grey = gSpriteLevel;

    packet[1] = (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT |
                (grey << 16) | (grey << 8) | grey;
  } else {
    switch (gSpriteMode & FONT_MODE_RATE_MASK) {
    case 0: {
      int grey = gSpriteLevel;

      packet[1] =
          GPU_POLY_FT4 << GPU_CODE_SHIFT | (grey << 16) | (grey << 8) | grey;
      break;
    }
    case 1:
      packet[1] = gSpriteLevel | GPU_POLY_FT4 << GPU_CODE_SHIFT;
      break;
    case 2:
      packet[1] = (gSpriteLevel << 8) | GPU_POLY_FT4 << GPU_CODE_SHIFT;
      break;
    case 3:
      packet[1] = (gSpriteLevel << 16) | GPU_POLY_FT4 << GPU_CODE_SHIFT;
      break;
    }
  }
  packet[3] = *(u16 *)&m_u0 | (m_clut << 16);
  packet[5] = *(u16 *)&m_u1 | (m_tpage << 16);
  packet[7] = *(u16 *)&m_u2;
  right = x + width - 1;
  {
    u16 uv3 = *(u16 *)&m_u3;

    packet[2] = XY(x, y);
    packet[4] = XY(right, y);
    packet[6] = XY(x, y + height - 1);
    packet[8] = XY(right, y + height - 1);
    packet[9] = uv3;
  }
  {
    int otIndex = 1;

    if (otIndex >= gOtBuffer->m_len) {
      otIndex = gOtBuffer->m_len - 1;
    }

    ADD_PRIM(gOt + otIndex, gPacketNext);
  }
  gPacketNext += 10 * sizeof(u_long); // the tag and the quadrangle's nine words
  return 1;
}

/* The constructor: its ease's, its defaults. */
Camera::Camera() {
  Defaults();
  m_viewKind = VIEW_DEFAULT;
}

/* An object's defaults: its matrix the identity, its vectors cleared, its
 * settings set and its channel at 0x160 reset. */
void Camera::Defaults() {
  m_matrix.Identity();
  m_pos.SetAll(0);
  m_lastPos.SetAll(0);
  m_speed.SetAll(0);
  m_chase.SetAll(0);
  m_lookOffset.SetAll(0);
  m_clearPush.SetAll(0);
  m_offset.Set(0, 0, 0x7000);
  m_unused134 = 0x1000;
  m_unused138 = 0x1000;
  m_unusedMotion[0] = 0x2000;
  m_unusedMotion[2] = 0x32;
  m_pitch = 0;
  m_yaw = 0;
  m_followRate = 3;
  m_unusedMotion[1] = 0x28000;
  m_followGain = 2;
  m_height = 0x1800;
  m_slopeDist = 0;
  m_swingState = SWING_NONE;
  m_swing.Reset(0);
  m_lens = 0;
}

/* A motion set from a table entry (src) and two per-step tables at step i; its
 * channel reset. */
void Camera::SetMotion(int *entry, int *heights, int *distances, int view) {
  int pitch;

  m_unusedMotion[0] = entry[0];
  m_unusedMotion[1] = entry[1];
  m_unusedMotion[2] = entry[2];
  m_followRate = entry[3];
  m_followGain = entry[4];
  m_height = entry[5];
  m_offset.vz = entry[6];
  // entry[9] read before view is stored (the permuter's find): GCC otherwise
  // loads view, the stack argument, first
  pitch = entry[9];
  m_viewKind = view;
  m_pitch = pitch;
  m_height = heights[view];
  m_offset.vz = -distances[view];
  m_slopeDist = 0;
  m_swingState = SWING_NONE;
  m_swing.Reset(0);
}

/* The object's matrix turned to face a point: the direction from its position
 * at 0xF8, normalised, gives the turn about y (from x and z) and the tilt (y);
 * the translation cleared. */
void Camera::LookAt(Vector3 *at) {
  int across;

  Vector3 dir = *at - m_pos;
  dir.Normalize();
  across = MathSqrt(dir.vx * dir.vx + dir.vz * dir.vz);
  if (across) {
    int sinYaw = (-dir.vx << 12) / across;
    int cosYaw = (dir.vz << 12) / across;
    int y = dir.vy;

    m_matrix.m[0][0] = cosYaw;
    m_matrix.m[1][0] = y * sinYaw / 4096;
    m_matrix.m[2][0] = -(across * sinYaw) / 4096;
    m_matrix.m[0][1] = 0;
    m_matrix.m[1][1] = across;
    m_matrix.m[2][1] = y;
    m_matrix.m[0][2] = sinYaw;
    m_matrix.m[1][2] = -(y * cosYaw) / 4096;
    m_matrix.m[2][2] = across * cosYaw / 4096;
    m_matrix.t[0] = m_matrix.t[1] = m_matrix.t[2] = 0;
  }
}

/* The object's view matrices: 0x20 its matrix inverted; 0x40 its matrix with
 * the position turned and negated as translation, its second row scaled by the
 * lens at 0x13C and negated (made the one in use); 0x60 that with the position
 * as translation; 0x80 the inverse with its second column scaled the other way
 * and negated, the position as translation. */
void Camera::SetView() {
  Camera *camera = this;

  {
    Matrix inv;

    inv.Inverse(&camera->m_matrix);
    camera->m_inverse = inv;
  }
  camera->m_viewRot = camera->m_matrix;
  {
    Vector3 turned;

    camera->m_viewRot.SetTrans(camera->m_pos);
    camera->m_viewRot.Rotate(camera->m_viewRot.Trans(), &turned);
    Vector3 trans = -turned;
    camera->m_viewRot.SetTrans(trans);
    turned.vx = trans.vx;
    turned.vy = trans.vy;
    turned.vz = trans.vz;
  }
  if (camera->m_lens) {
    CameraLens *lens = camera->m_lens;
    Matrix *view = &camera->m_viewRot;

    view->m[1][0] = MULSHIFT((int)view->m[1][0], lens->m_yScale, 12);
    view->m[1][1] = MULSHIFT((int)view->m[1][1], lens->m_yScale, 12);
    view->m[1][2] = MULSHIFT((int)view->m[1][2], lens->m_yScale, 12);
    view->t[1] = MULSHIFT(view->t[1], lens->m_yScale, 12);
  }
  camera->m_viewRot.m[1][0] = -camera->m_viewRot.m[1][0];
  camera->m_viewRot.m[1][1] = -camera->m_viewRot.m[1][1];
  camera->m_viewRot.m[1][2] = -camera->m_viewRot.m[1][2];
  camera->m_viewRot.t[1] = -camera->m_viewRot.t[1];
  camera->m_view = camera->m_viewRot;
  camera->m_view.SetTrans(camera->m_pos);
  camera->m_inverseScaled = camera->m_inverse;
  {
    Matrix *inverse = &camera->m_inverseScaled;

    if (camera->m_lens) {
      CameraLens *lens = camera->m_lens;

      inverse->m[0][1] = MathShlDiv(inverse->m[0][1], 12, lens->m_yScale);
      inverse->m[1][1] = MathShlDiv(inverse->m[1][1], 12, lens->m_yScale);
      inverse->m[2][1] = MathShlDiv(inverse->m[2][1], 12, lens->m_yScale);
    }
    camera->m_inverseScaled.m[0][1] = -camera->m_inverseScaled.m[0][1];
    camera->m_inverseScaled.m[1][1] = -camera->m_inverseScaled.m[1][1];
    camera->m_inverseScaled.m[2][1] = -camera->m_inverseScaled.m[2][1];
    inverse->SetTrans(camera->m_pos);
    gViewMatrix = &camera->m_viewRot;
  }
}

/* Two matrices; the second transposed. */
void Camera::SetLook() {
  Matrix *billboardY;
  short swap;

  m_billboard = Matrix::LookAlong(&m_matrix);
  m_billboardY = m_matrix.RotationY();
  billboardY = &m_billboardY;
  swap = billboardY->m[0][1];
  billboardY->m[0][1] = billboardY->m[1][0];
  billboardY->m[1][0] = swap;
  swap = billboardY->m[0][2];
  billboardY->m[0][2] = billboardY->m[2][0];
  billboardY->m[2][0] = swap;
  swap = billboardY->m[1][2];
  billboardY->m[1][2] = billboardY->m[2][1];
  billboardY->m[2][1] = swap;
}

/* The constructor: the vtable, m_minPacketsSize, its screens' constructor, the
 * rest. */
DisplayBase::DisplayBase() : m_minPacketsSize(DISPLAY_BASE_MIN_PACKETS_SIZE) {
  m_ready = 0;
  m_unusedSetupArg = 0;
  m_kind = 0;
  m_width = 0;
  m_height = 0;
  m_depth = 0;
  m_unused00 = 0;
  m_lost = 0;
  m_packets = 0;
  m_packetsSize = 0;
  m_unused20 = 0;
  gUnreadDisplayWord = 0;
}

/* The destructor: the vtable, closed, its screens' destructor. */
DisplayBase::~DisplayBase() { DisplayBase::Close(); }

int DisplayBase::Setup(int unused, int width, int height, int depth) {
  m_width = width;
  m_height = height;
  m_unusedSetupArg = unused;
  m_depth = depth;
  m_screens.Resize(width, height);
  return 1;
}

int DisplayBase::Close() {
  if (m_packets) {
    free(m_packets);
    m_packets = 0;
  }
  return 1;
}

int DisplayBase::BeginFrame() {
  int ok = OtBufferBase::SetPackets(m_packets, m_packetsSize);
  int cleared = 0;

  if (ok) {
    cleared = m_screens.ClearOts() != 0;
  }
  return cleared;
}

int DisplayBase::EndFrame() { return m_screens.LinkOts(); }

int DisplayBase::Render() { return 0; }

int DisplayBase::Flip() { return 0; }

int DisplayBase::Clear(RECT *rect) { return 0; }

int DisplayBase::Lock() { return 0; }

int DisplayBase::Unlock() { return 0; }

/* A buffer of size bytes, if the capacity is smaller. */
int DisplayBase::AllocPackets(int size) {
  int allocated = 0;

  if (m_minPacketsSize < size) {
    void *buffer = malloc(size);

    if (buffer) {
      allocated = 1;
      if (m_packets) {
        free(m_packets);
        m_packets = 0;
      }
      m_packets = (u8 *)buffer;
      m_packetsSize = size;
    }
  }
  return allocated;
}

int DisplayBase::FreePackets() {
  if (m_packets) {
    free(m_packets);
    m_packets = 0;
  }
  m_packetsSize = 0;
  return 1;
}

int DisplayBase::Restore() {
  m_lost = 0;
  return 1;
}

int DisplayBase::MakeScreens(int lead, int rows, int rowLen, int screens,
                             int width, int height, int otKind, int flags,
                             ...) {
  va_list ap;

  va_start(ap, flags);
  // 0x20: a flag Make doesn't test
  return m_screens.Make(lead, rows, rowLen, screens, width, height, otKind,
                        flags | 0x20, ap);
}

/* The screens laid out (ScreenList::SetLayout). */
int DisplayBase::SetLayout(int force, int mode, va_list ap) {
  return m_screens.SetLayout(force, mode, ap);
}

/* Screen i of the list selected and made the one drawn to: gScreen and gCamera
 * set, and the GTE's offset (the screen's centre) and projection distance; 0 if
 * there's none. i is passed through in $a1 (vtable entry 14,
 * Display::SelectScreen, gets it). */
Screen *DisplayBase::SelectScreen(int i) {
  Screen *screen = 0;
  ScreenList *list = &m_screens;

  if (list->Select(i)) {
    Camera *camera;
    int x;
    int y;

    screen = list->m_items[list->m_cur];
    camera = screen->m_camera;
    gScreen = screen;
    gCamera = camera;
    // the centre in 16.16, rounded
    x = (screen->x << 16) + (screen->w << 15) + FIXED16(0.5);
    y = (screen->y << 16) + (screen->h << 15) + FIXED16(0.5);
    GTE_CTC2(x, 24); // OFX
    GTE_CTC2(y, 25); // OFY
    screen->UpdateLens();
    GTE_CTC2(screen->m_lens.m_focal, 26); // H
  }
  return screen;
}

/* The constructor: the holder's place and kind, then the display opened. */
DisplayHolder::DisplayHolder(int x, int y, int width, int height, int kind) {
  m_opening = 0;
  m_open = 0;
  m_x = x;
  m_y = y;
  m_w = width;
  m_display = 0;
  m_unused1C = 0;
  m_h = height;
  m_kind = kind;
  m_open = Open();
}

/* The display made, for DISPLAY_BASE_KIND_PLAYSTATION, and set up; deleted if
 * that fails or it isn't ready. */
int DisplayHolder::Open() {
  int opened = 0;
  Display *display;

  m_opening = 1;
  if (m_kind == DISPLAY_BASE_KIND_PLAYSTATION) {
    m_display = new Display;
  }
  display = m_display;
  if (display) {
    display->m_x = m_x;
    display->m_y = m_y;
    // 16 bits a pixel
    if (!m_display->Setup(0, m_w, m_h, 16) || !m_display->m_ready) {
      if (m_display) {
        delete m_display;
        m_display = 0;
      }
    } else {
      opened = 1;
    }
  }
  m_opening = 0;
  return opened;
}

DisplayTable::DisplayTable() {
  int i;

  for (i = DISPLAY_TABLE_MAX_DISPLAYS - 1; i >= 0; i--) {
    m_items[i] = 0;
  }
}

// Empty: GCC writes the delete flag's test
DisplayTable::~DisplayTable() {}

/* holder put in the first free slot; its index, or -1. */
int DisplayTable::Add(DisplayHolder *holder) {
  int i;

  if (holder) {
    for (i = 0; i < DISPLAY_TABLE_MAX_DISPLAYS; i++) {
      if (!m_items[i]) {
        m_items[i] = holder;
        return i;
      }
    }
  }
  return -1;
}

/* holder's index, or -1. */
int DisplayTable::Find(DisplayHolder *holder) {
  int i;

  if (holder) {
    for (i = 0; i < DISPLAY_TABLE_MAX_DISPLAYS; i++) {
      if (m_items[i] == holder) {
        return i;
      }
    }
  }
  return -1;
}

/* Holder i's display, or 0. */
Display *DisplayTable::GetDisplay(int i) {
  Display *display = 0;

  if (!i && m_items[0]) {
    display = m_items[0]->m_display;
  }
  return display;
}

DisplayHolder *DisplayTable::Get(int i) {
  DisplayHolder *holder = 0;

  if (!i) {
    holder = m_items[0];
  }
  return holder;
}

/* The text's mode, brightness and colour, the camera, view matrix and display
 * in use, this file's .data (0x800C885C); gUnreadSpriteByte0 and 1 aren't
 * read. */
u8 gSpriteMode = 0;
u8 gSpriteLevel = SPRITE_LEVEL_NEUTRAL;
u8 gUnreadSpriteByte0 = 0; // (two bytes, not an array: GCC puts an array on 4)
u8 gUnreadSpriteByte1 = 0;
SpriteColour gSpriteColour = {{0, 0, 0}};
Camera *gCamera = 0;
Matrix *gViewMatrix = 0;
Display *gDisplay = 0;
int gUnreadDisplayWord = 0;

/* Two strings nothing reads; the display base class's vtable (GCC's) follows,
 * the end of this file's .data (0x800C8874) */
char gErrorCodeFormat[] = "ERROR X%x";
char gUnreadDisplayEmptyString[] = "";

/* The end of the display table's file (GCC's static initializer ends it): its
 * uninitialized globals, in this order, this file's .sbss (0x800CB890;
 * docs/data_map.md, ".bss"). First 0x400 bytes nothing reads, on 8 (the word
 * before them, after the animations' clocks, is that alignment); which file's
 * they are is a guess: this one's, as the gap is the start's alignment, as
 * elsewhere. */
int gUnreadDisplayBuffer[0x100];

// With -fconserve-space (this file's flags) a common symbol, which the file's
// static initializer and finalizer (GCC's _GLOBAL_.I.Draw__10VrmTextureiii and
// _GLOBAL_.D.Draw__10VrmTextureiii) build and destroy under its sentry,
// __sngDisplayTable: `if (++__sngDisplayTable == 1)` (docs/data_map.md, "The
// users counts")
DisplayTable gDisplayTable;
