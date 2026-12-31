#include "common.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/ease.h"
#include "langimg/screen.h"
#include "langimg/sprite.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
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
  int w = m_u1 - m_u0 + 1;
  int h = m_v2 - m_v0 + 1;
  u_long *p;

  switch (align & ALIGN_ACROSS) {
  case ALIGN_CENTRE:
    x -= w / 2;
    break;
  case ALIGN_RIGHT:
    x -= w;
    break;
  }
  switch (align & ALIGN_DOWN) {
  case ALIGN_MIDDLE:
    y -= h / 2;
    break;
  case ALIGN_BOTTOM:
    y -= h;
    break;
  }
  p = (u_long *)gPacketNext;
  p[0] = 0x04000000;
  if (gSpriteMode & 8) {
    if (gSpriteMode & 4) {
      p[1] = 0x66000000 | (gSpriteColour.m_rgb.m_blue << 16) |
             (gSpriteColour.m_rgb.m_green << 8) | gSpriteColour.m_rgb.m_red;
    } else {
      p[1] = 0x64000000 | (gSpriteColour.m_rgb.m_blue << 16) |
             (gSpriteColour.m_rgb.m_green << 8) | gSpriteColour.m_rgb.m_red;
    }
  } else if (gSpriteMode & 4) {
    int b = gSpriteLevel;

    p[1] = 0x66000000 | (b << 16) | (b << 8) | b;
  } else {
    switch (gSpriteMode & 3) {
    case 0: {
      int b = gSpriteLevel;

      p[1] = 0x64000000 | (b << 16) | (b << 8) | b;
      break;
    }
    case 1:
      p[1] = gSpriteLevel | 0x64000000;
      break;
    case 2:
      p[1] = (gSpriteLevel << 8) | 0x64000000;
      break;
    case 3:
      p[1] = (gSpriteLevel << 16) | 0x64000000;
      break;
    }
  }
  {
    u16 uv = *(u16 *)&m_u0;
    u16 c = m_clut;

    p[4] = XY(w, h);
    p[2] = XY(x, y);
    p[3] = uv | (c << 16);
  }
  {
    int z = 1;

    if (z >= gOtBuffer->m_len) {
      z = gOtBuffer->m_len - 1;
    }

    ADD_PRIM(gOt + z, gPacketNext);
  }
  gPacketNext += 0x14;
  {
    u16 *tp = &m_tpage;

    *tp &= ~0x60;
    *tp |= (gSpriteMode & 3) << 5;
  }
  {
    u_long *q = (u_long *)gPacketNext;

    q[0] = 0x01000000;
    q[1] =
        (m_tpage & 0x1FF) | (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
  }
  {
    int z = 1;

    if (z >= gOtBuffer->m_len) {
      z = gOtBuffer->m_len - 1;
    }

    ADD_PRIM(gOt + z, gPacketNext);
  }
  gPacketNext += 8;
  return 1;
}

// A sprite of texture t at (x, y), its size scaled by sx and sy (4.12; their
// inverse when scaled), placed by align (0x10/0x20 centred/right, 0x100/0x200
// middle/bottom), drawn in the text's mode and colour
// (The texture's fourth UV pair is read at 0xA, not VrmTexture's 0xC.)
int VrmTexture::DrawScaled(int align, int x, int y, int sx, int sy,
                           int scaled) {
  int w, h, x1;
  u_long *p;

  if (scaled) {
    if (!sx) {
      sx = 1;
    }
    if (!sy) {
      sy = 1;
    }
    w = ((m_u1 - m_u0 + 1) << 12) / sx;
    h = ((m_v2 - m_v0 + 1) << 12) / sy;
  } else {
    w = (m_u1 - m_u0 + 1) * sx / 4096;
    h = (m_v2 - m_v0 + 1) * sy / 4096;
  }
  switch (align & ALIGN_ACROSS) {
  case ALIGN_CENTRE:
    x -= w / 2;
    break;
  case ALIGN_RIGHT:
    x -= w;
    break;
  }
  switch (align & ALIGN_DOWN) {
  case ALIGN_MIDDLE:
    y -= h / 2;
    break;
  case ALIGN_BOTTOM:
    y -= h;
    break;
  }
  m_tpage &= ~0x60;
  m_tpage |= (gSpriteMode & 3) << 5;
  p = (u_long *)gPacketNext;
  p[0] = 0x09000000;
  if (gSpriteMode & 8) {
    if (gSpriteMode & 4) {
      p[1] = 0x66000000 | (gSpriteColour.m_rgb.m_blue << 16) |
             (gSpriteColour.m_rgb.m_green << 8) | gSpriteColour.m_rgb.m_red;
    } else {
      p[1] = 0x64000000 | (gSpriteColour.m_rgb.m_blue << 16) |
             (gSpriteColour.m_rgb.m_green << 8) | gSpriteColour.m_rgb.m_red;
    }
  } else if (gSpriteMode & 4) {
    int b = gSpriteLevel;

    p[1] = 0x2E000000 | (b << 16) | (b << 8) | b;
  } else {
    switch (gSpriteMode & 3) {
    case 0: {
      int b = gSpriteLevel;

      p[1] = 0x2C000000 | (b << 16) | (b << 8) | b;
      break;
    }
    case 1:
      p[1] = gSpriteLevel | 0x2C000000;
      break;
    case 2:
      p[1] = (gSpriteLevel << 8) | 0x2C000000;
      break;
    case 3:
      p[1] = (gSpriteLevel << 16) | 0x2C000000;
      break;
    }
  }
  p[3] = *(u16 *)&m_u0 | (m_clut << 16);
  p[5] = *(u16 *)&m_u1 | (m_tpage << 16);
  p[7] = *(u16 *)&m_u2;
  x1 = x + w - 1;
  {
    u16 uv3 = *(u16 *)&m_u3;

    p[2] = XY(x, y);
    p[4] = XY(x1, y);
    p[6] = XY(x, y + h - 1);
    p[8] = XY(x1, y + h - 1);
    p[9] = uv3;
  }
  {
    int z = 1;

    if (z >= gOtBuffer->m_len) {
      z = gOtBuffer->m_len - 1;
    }

    ADD_PRIM(gOt + z, gPacketNext);
  }
  gPacketNext += 0x28;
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
void Camera::SetMotion(int *src, int *t1, int *t2, int i) {
  int e;

  m_unusedMotion[0] = src[0];
  m_unusedMotion[1] = src[1];
  m_unusedMotion[2] = src[2];
  m_followRate = src[3];
  m_followGain = src[4];
  m_height = src[5];
  m_offset.vz = src[6];
  // src[9] read before i is stored (the permuter's find): GCC otherwise loads
  // i, the stack argument, first
  e = src[9];
  m_viewKind = i;
  m_pitch = e;
  m_height = t1[i];
  m_offset.vz = -t2[i];
  m_slopeDist = 0;
  m_swingState = SWING_NONE;
  m_swing.Reset(0);
}

/* The object's matrix turned to face a point: the direction from its position
 * at 0xF8, normalised, gives the turn about y (from x and z) and the tilt (y);
 * the translation cleared. */
void Camera::LookAt(Vector3 *at) {
  int l;

  Vector3 d = *at - m_pos;
  d.Normalize();
  l = MathSqrt(d.vx * d.vx + d.vz * d.vz);
  if (l) {
    int a = (-d.vx << 12) / l;
    int c = (d.vz << 12) / l;
    int y = d.vy;

    m_matrix.m[0][0] = c;
    m_matrix.m[1][0] = y * a / 4096;
    m_matrix.m[2][0] = -(l * a) / 4096;
    m_matrix.m[0][1] = 0;
    m_matrix.m[1][1] = l;
    m_matrix.m[2][1] = y;
    m_matrix.m[0][2] = a;
    m_matrix.m[1][2] = -(y * c) / 4096;
    m_matrix.m[2][2] = l * c / 4096;
    m_matrix.t[0] = m_matrix.t[1] = m_matrix.t[2] = 0;
  }
}

/* The object's view matrices: 0x20 its matrix inverted; 0x40 its matrix with
 * the position turned and negated as translation, its second row scaled by the
 * lens at 0x13C and negated (made the one in use); 0x60 that with the position
 * as translation; 0x80 the inverse with its second column scaled the other way
 * and negated, the position as translation. */
void Camera::SetView() {
  Camera *o = this;

  {
    Matrix inv;

    inv.Inverse(&o->m_matrix);
    o->m_inverse = inv;
  }
  o->m_viewRot = o->m_matrix;
  {
    Vector3 v;

    o->m_viewRot.SetTrans(o->m_pos);
    o->m_viewRot.Rotate((Vector3 *)o->m_viewRot.t, &v);
    Vector3 w = -v;
    o->m_viewRot.SetTrans(w);
    v.vx = w.vx;
    v.vy = w.vy;
    v.vz = w.vz;
  }
  if (o->m_lens) {
    CameraLens *l = o->m_lens;
    Matrix *m = &o->m_viewRot;

    m->m[1][0] = MULSHIFT((int)m->m[1][0], l->m_yScale, 12);
    m->m[1][1] = MULSHIFT((int)m->m[1][1], l->m_yScale, 12);
    m->m[1][2] = MULSHIFT((int)m->m[1][2], l->m_yScale, 12);
    m->t[1] = MULSHIFT(m->t[1], l->m_yScale, 12);
  }
  o->m_viewRot.m[1][0] = -o->m_viewRot.m[1][0];
  o->m_viewRot.m[1][1] = -o->m_viewRot.m[1][1];
  o->m_viewRot.m[1][2] = -o->m_viewRot.m[1][2];
  o->m_viewRot.t[1] = -o->m_viewRot.t[1];
  o->m_view = o->m_viewRot;
  o->m_view.SetTrans(o->m_pos);
  o->m_inverseScaled = o->m_inverse;
  {
    Matrix *m = &o->m_inverseScaled;

    if (o->m_lens) {
      CameraLens *l = o->m_lens;

      m->m[0][1] = MathShlDiv(m->m[0][1], 12, l->m_yScale);
      m->m[1][1] = MathShlDiv(m->m[1][1], 12, l->m_yScale);
      m->m[2][1] = MathShlDiv(m->m[2][1], 12, l->m_yScale);
    }
    o->m_inverseScaled.m[0][1] = -o->m_inverseScaled.m[0][1];
    o->m_inverseScaled.m[1][1] = -o->m_inverseScaled.m[1][1];
    o->m_inverseScaled.m[2][1] = -o->m_inverseScaled.m[2][1];
    m->SetTrans(o->m_pos);
    gViewMatrix = &o->m_viewRot;
  }
}

/* Two matrices; the second transposed. */
void Camera::SetLook() {
  Matrix *p;
  short t;

  m_billboard = Matrix::LookAlong(&m_matrix);
  m_billboardY = m_matrix.RotationY();
  p = &m_billboardY;
  t = p->m[0][1];
  p->m[0][1] = p->m[1][0];
  p->m[1][0] = t;
  t = p->m[0][2];
  p->m[0][2] = p->m[2][0];
  p->m[2][0] = t;
  t = p->m[1][2];
  p->m[1][2] = p->m[2][1];
  p->m[2][1] = t;
}

/* The constructor: the vtable, m_minPacketsSize, its screens' constructor, the
 * rest. */
DisplayBase::DisplayBase() : m_minPacketsSize(0x800) {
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

int DisplayBase::Setup(int a, int w, int h, int e) {
  m_width = w;
  m_height = h;
  m_unusedSetupArg = a;
  m_depth = e;
  m_screens.Resize(w, h);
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
  int r = 0;

  if (ok) {
    r = m_screens.ClearOts() != 0;
  }
  return r;
}

int DisplayBase::EndFrame() { return m_screens.LinkOts(); }

int DisplayBase::Render() { return 0; }

int DisplayBase::Flip() { return 0; }

int DisplayBase::Clear(RECT *r) { return 0; }

int DisplayBase::Lock() { return 0; }

int DisplayBase::Unlock() { return 0; }

/* A buffer of n bytes, if the capacity is smaller. */
int DisplayBase::AllocPackets(int n) {
  int r = 0;

  if (m_minPacketsSize < n) {
    void *m = malloc(n);

    if (m) {
      r = 1;
      if (m_packets) {
        free(m_packets);
        m_packets = 0;
      }
      m_packets = (u8 *)m;
      m_packetsSize = n;
    }
  }
  return r;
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
  Screen *s = 0;
  ScreenList *l = &m_screens;

  if (l->Select(i)) {
    Camera *c;
    int x;
    int y;

    s = l->m_items[l->m_cur];
    c = s->m_camera;
    gScreen = s;
    gCamera = c;
    x = (s->x << 16) + (s->w << 15) + 0x8000;
    y = (s->y << 16) + (s->h << 15) + 0x8000;
    GTE_CTC2(x, 24);
    GTE_CTC2(y, 25);
    s->UpdateLens();
    GTE_CTC2(s->m_lens.m_focal, 26);
  }
  return s;
}

/* The constructor: the holder's place and kind, then the display opened. */
DisplayHolder::DisplayHolder(int x, int y, int w, int h, int kind) {
  m_opening = 0;
  m_open = 0;
  m_x = x;
  m_y = y;
  m_w = w;
  m_display = 0;
  m_unused1C = 0;
  m_h = h;
  m_kind = kind;
  m_open = Open();
}

/* The display made, for KIND_PLAYSTATION, and set up; deleted if that fails or
 * it isn't ready. */
int DisplayHolder::Open() {
  int r = 0;
  Display *o;

  m_opening = 1;
  if (m_kind == DisplayBase::KIND_PLAYSTATION) {
    m_display = new Display;
  }
  o = m_display;
  if (o) {
    o->m_x = m_x;
    o->m_y = m_y;
    if (!m_display->Setup(0, m_w, m_h, 16) || !m_display->m_ready) {
      if (m_display) {
        delete m_display;
        m_display = 0;
      }
    } else {
      r = 1;
    }
  }
  m_opening = 0;
  return r;
}

DisplayTable::DisplayTable() {
  int i;

  for (i = 0; i >= 0; i--) {
    m_items[i] = 0;
  }
}

// Empty: GCC writes the delete flag's test
DisplayTable::~DisplayTable() {}

/* x put in the first free slot; its index, or -1. */
int DisplayTable::Add(DisplayHolder *x) {
  int i;

  if (x) {
    for (i = 0; i < 1; i++) {
      if (!m_items[i]) {
        m_items[i] = x;
        return i;
      }
    }
  }
  return -1;
}

/* x's index, or -1. */
int DisplayTable::Find(DisplayHolder *x) {
  int i;

  if (x) {
    for (i = 0; i < 1; i++) {
      if (m_items[i] == x) {
        return i;
      }
    }
  }
  return -1;
}

/* Holder i's display, or 0. */
Display *DisplayTable::GetDisplay(int i) {
  Display *v = 0;

  if (!i && m_items[0]) {
    v = m_items[0]->m_display;
  }
  return v;
}

DisplayHolder *DisplayTable::Get(int i) {
  DisplayHolder *v = 0;

  if (!i) {
    v = m_items[0];
  }
  return v;
}

/* The text's mode, brightness and colour, the camera, view matrix and display
 * in use, this file's .data (0x800C885C); gUnreadSpriteByte0 and 1 aren't
 * read. */
u8 gSpriteMode = 0;
u8 gSpriteLevel = 0x80;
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
