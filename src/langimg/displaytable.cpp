#include "common.h"
#include "gte.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/ease.h"
#include "langimg/screen.h"
#include "langimg/sprite.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"
#include "stdarg.h"

/* The display table's file (docs/source_files.md): textured sprites, a camera's
 * motion, the display base class and the table of displays, up to
 * DisplayTableStaticInit, its static initializer; its data ends with the base
 * class's vtable. It was chunk_51's middle: the animations before it are
 * canim.cpp, the display after it chunk_52.
 * (docs/matching/issue-52-langimg-chunk51.md) */

void VecNegToV(Vector3 *d, Vector3 *s) __asm__("VecNegTo");

extern "C" {
extern int D_800C8870;
}

// A sprite of texture t at (x, y), placed by align (0x10/0x20 centred/right,
// 0x100/0x200 middle/bottom), drawn in the text's mode and colour, then its
// texture page
int SpriteDraw(VrmTexture *t, int align, int x, int y) {
  int w = t->m_u1 - t->m_u0 + 1;
  int h = t->m_v2 - t->m_v0 + 1;
  u_long *p;

  switch (align & 0xF0) {
  case 0x10:
    x -= w / 2;
    break;
  case 0x20:
    x -= w;
    break;
  }
  switch (align & 0xF00) {
  case 0x100:
    y -= h / 2;
    break;
  case 0x200:
    y -= h;
    break;
  }
  p = (u_long *)gPacketNext;
  p[0] = 0x04000000;
  if (gSpriteMode & 8) {
    if (gSpriteMode & 4) {
      p[1] =
          0x66000000 | (gSpriteBlue << 16) | (gSpriteGreen << 8) | gSpriteRed;
    } else {
      p[1] =
          0x64000000 | (gSpriteBlue << 16) | (gSpriteGreen << 8) | gSpriteRed;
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
    u16 uv = *(u16 *)&t->m_u0;
    u16 c = t->m_clut;

    p[4] = XY(w, h);
    p[2] = XY(x, y);
    p[3] = uv | (c << 16);
  }
  {
    int z = 1;

    if (z >= gOtBuffer->m_len) {
      z = gOtBuffer->m_len - 1;
    }

    ADD_PRIM_E(gOt + z, gPacketNext);
  }
  gPacketNext += 0x14;
  {
    u16 *tp = &t->m_tpage;

    *tp &= ~0x60;
    *tp |= (gSpriteMode & 3) << 5;
  }
  {
    u_long *q = (u_long *)gPacketNext;

    q[0] = 0x01000000;
    q[1] = (t->m_tpage & 0x1FF) | 0xE1000200;
  }
  {
    int z = 1;

    if (z >= gOtBuffer->m_len) {
      z = gOtBuffer->m_len - 1;
    }

    ADD_PRIM_E(gOt + z, gPacketNext);
  }
  gPacketNext += 8;
  return 1;
}

// A sprite of texture t at (x, y), its size scaled by sx and sy (4.12; their
// inverse when scaled), placed by align (0x10/0x20 centred/right, 0x100/0x200
// middle/bottom), drawn in the text's mode and colour
// (The texture's fourth UV pair is read at 0xA, not VrmTexture's 0xC.)
int SpriteDrawScaled(VrmTexture *t, int align, int x, int y, int sx, int sy,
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
    w = ((t->m_u1 - t->m_u0 + 1) << 12) / sx;
    h = ((t->m_v2 - t->m_v0 + 1) << 12) / sy;
  } else {
    w = (t->m_u1 - t->m_u0 + 1) * sx / 4096;
    h = (t->m_v2 - t->m_v0 + 1) * sy / 4096;
  }
  switch (align & 0xF0) {
  case 0x10:
    x -= w / 2;
    break;
  case 0x20:
    x -= w;
    break;
  }
  switch (align & 0xF00) {
  case 0x100:
    y -= h / 2;
    break;
  case 0x200:
    y -= h;
    break;
  }
  t->m_tpage &= ~0x60;
  t->m_tpage |= (gSpriteMode & 3) << 5;
  p = (u_long *)gPacketNext;
  p[0] = 0x09000000;
  if (gSpriteMode & 8) {
    if (gSpriteMode & 4) {
      p[1] =
          0x66000000 | (gSpriteBlue << 16) | (gSpriteGreen << 8) | gSpriteRed;
    } else {
      p[1] =
          0x64000000 | (gSpriteBlue << 16) | (gSpriteGreen << 8) | gSpriteRed;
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
  p[3] = *(u16 *)&t->m_u0 | (t->m_clut << 16);
  p[5] = *(u16 *)&t->m_u1 | (t->m_tpage << 16);
  p[7] = *(u16 *)&t->m_u2;
  x1 = x + w - 1;
  {
    u16 uv3 = *(u16 *)((u8 *)t + 0xA);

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

    ADD_PRIM_E(gOt + z, gPacketNext);
  }
  gPacketNext += 0x28;
  return 1;
}

/* The constructor: its ease's, its defaults. */
Camera::Camera() {
  Defaults();
  m_viewKind = 3;
}

// The identity, rows from the diagonal out (chunk_48's)
static inline void IdentMat51(MATRIX *m) {
  m->m[0][0] = 0x1000;
  m->m[1][1] = 0x1000;
  m->m[2][2] = 0x1000;
  m->m[0][1] = m->m[0][2] = m->t[0] = 0;
  m->m[1][0] = m->m[1][2] = m->t[1] = 0;
  m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

static inline void ZeroVec51(Vector3 *v) { v->vx = v->vy = v->vz = 0; }

static inline void SetVec51(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

/* An object's defaults: its matrix the identity, its vectors cleared, its
 * settings set and its channel at 0x160 reset. */
void Camera::Defaults() {
  IdentMat51(&m_matrix);
  ZeroVec51(&m_pos);
  ZeroVec51(&m_lastPos);
  ZeroVec51(&m_speed);
  ZeroVec51(&m_chase);
  ZeroVec51(&m_lookOffset);
  ZeroVec51(&m_clearPush);
  SetVec51(&m_offset, 0, 0, 0x7000);
  m_134 = 0x1000;
  m_138 = 0x1000;
  m_17C = 0x2000;
  m_184 = 0x32;
  m_pitch = 0;
  m_yaw = 0;
  m_followRate = 3;
  m_180 = 0x28000;
  m_followGain = 2;
  m_height = 0x1800;
  m_slopeDist = 0;
  m_swingState = 0;
  m_swing.Reset(0);
  m_lens = 0;
}

/* A motion set from a table entry (src) and two per-step tables at step i; its
 * channel reset. */
void Camera::SetMotion(int *src, int *t1, int *t2, int i) {
  int e;

  m_17C = src[0];
  m_180 = src[1];
  m_184 = src[2];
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
  m_swingState = 0;
  m_swing.Reset(0);
}

/* The object's matrix turned to face a point: the direction from its position
 * at 0xF8, normalised, gives the turn about y (from x and z) and the tilt (y);
 * the translation cleared. */
void Camera::LookAt(Vector3 *at) {
  Vector3 d;
  int l;

  VecSubTo(&d, at, &m_pos);
  VecNormalize(&d);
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

// The matrix's translation set from v (its fields read first)
static inline void SetTrans51(MATRIX *m, Vector3 *v) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;

  m->t[0] = x;
  m->t[1] = y;
  m->t[2] = z;
}

/* The object's view matrices: 0x20 its matrix inverted; 0x40 its matrix with
 * the position turned and negated as translation, its second row scaled by the
 * lens at 0x13C and negated (made the one in use); 0x60 that with the position
 * as translation; 0x80 the inverse with its second column scaled the other way
 * and negated, the position as translation. */
void Camera::SetView() {
  Camera *o = this;

  {
    MATRIX inv;

    MatInverse(&inv, &o->m_matrix);
    o->m_inverse = inv;
  }
  o->m_viewRot = o->m_matrix;
  {
    Vector3 v, w;

    SetTrans51(&o->m_viewRot, &o->m_pos);
    VecRotate(&o->m_viewRot, (Vector3 *)o->m_viewRot.t, &v);
    VecNegToV(&w, &v);
    SetTrans51(&o->m_viewRot, &w);
    v.vx = w.vx;
    v.vy = w.vy;
    v.vz = w.vz;
  }
  if (o->m_lens) {
    CameraLens *l = o->m_lens;
    MATRIX *m = &o->m_viewRot;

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
  SetTrans51(&o->m_view, &o->m_pos);
  o->m_inverseScaled = o->m_inverse;
  {
    MATRIX *m = &o->m_inverseScaled;

    if (o->m_lens) {
      CameraLens *l = o->m_lens;

      m->m[0][1] = MathShlDiv(m->m[0][1], 12, l->m_yScale);
      m->m[1][1] = MathShlDiv(m->m[1][1], 12, l->m_yScale);
      m->m[2][1] = MathShlDiv(m->m[2][1], 12, l->m_yScale);
    }
    o->m_inverseScaled.m[0][1] = -o->m_inverseScaled.m[0][1];
    o->m_inverseScaled.m[1][1] = -o->m_inverseScaled.m[1][1];
    o->m_inverseScaled.m[2][1] = -o->m_inverseScaled.m[2][1];
    SetTrans51(m, &o->m_pos);
    gViewMatrix = &o->m_viewRot;
  }
}

/* Two matrices; the second transposed. */
void Camera::SetLook() {
  MATRIX m;
  MATRIX *p;
  short t;

  MatLookAlong(&m, &m_matrix);
  m_billboard = m;
  MatRotationY(&m, &m_matrix);
  m_billboardY = m;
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

/* The constructor: the vtable, m_2C, its screens' constructor, the rest. */
DisplayBase::DisplayBase() : m_2C(0x800) {
  m_ready = 0;
  m_18 = 0;
  m_kind = 0;
  m_width = 0;
  m_height = 0;
  m_14 = 0;
  m_00 = 0;
  m_04 = 0;
  m_packets = 0;
  m_packetsSize = 0;
  m_20 = 0;
  D_800C8870 = 0;
}

/* The destructor: the vtable, closed, its screens' destructor. */
DisplayBase::~DisplayBase() { DisplayBase::Close(); }

int DisplayBase::Setup(int a, int b, int c, int d) {
  m_width = b;
  m_height = c;
  m_18 = a;
  m_14 = d;
  m_screens.Resize(b, c);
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
  int ok = PacketsSet(m_packets, m_packetsSize);
  int r = 0;

  if (ok) {
    r = m_screens.ClearOts() != 0;
  }
  return r;
}

int DisplayBase::EndFrame() { return m_screens.LinkOts(); }

int DisplayBase::Entry7() { return 0; }

int DisplayBase::Flip() { return 0; }

int DisplayBase::Clear(RECT *r) { return 0; }

int DisplayBase::Entry9() { return 0; }

int DisplayBase::Entry10() { return 0; }

/* A buffer of n bytes, if the capacity is smaller. */
int DisplayBase::AllocPackets(int n) {
  int r = 0;

  if (m_2C < n) {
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

int DisplayBase::Entry11() {
  m_04 = 0;
  return 1;
}

int DisplayBase::MakeScreens(int a, int b, int c, int e, int f, int g, int h,
                             int i, ...) {
  va_list ap;

  va_start(ap, i);
  return m_screens.Make(a, b, c, e, f, g, h, i | 0x20, ap);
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
    ScreenUpdateLens(s);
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
  m_1C = 0;
  m_h = h;
  m_kind = kind;
  m_open = Open();
}

/* The display made, for kind 6, and set up; deleted if that fails or it isn't
 * ready. */
int DisplayHolder::Open() {
  int r = 0;
  Display *o;

  m_opening = 1;
  if (m_kind == 6) {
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

// The table's constructor and destructor by their symbols, for the static
// initializer and finalizer (ctors.s lists them; gDisplayTable is plain
// storage, so GCC writes none of its own)
DisplayTable *DisplayTableCtor51(DisplayTable *t) asm("__12DisplayTable");
void DisplayTableDtor51(DisplayTable *t, int f) asm("_._12DisplayTable");

void DisplayTableStaticFini(void) {
  if (--gDisplayTableRefs == 0) {
    DisplayTableDtor51(&gDisplayTable, 2);
  }
}

void DisplayTableStaticInit(void) {
  if (++gDisplayTableRefs == 1) {
    DisplayTableCtor51(&gDisplayTable);
  }
}

/* The text's mode, brightness and colour, the camera, view matrix and display
 * in use, this file's .data (0x800C885C); D_800C885E and D_800C885F aren't
 * read. */
u8 gSpriteMode = 0;
u8 gSpriteLevel = 0x80;
u8 D_800C885E = 0;
u8 D_800C885F = 0;
u8 gSpriteRed = 0;
u8 gSpriteGreen = 0;
u8 gSpriteBlue = 0;
Camera *gCamera = 0;
MATRIX *gViewMatrix = 0;
Display *gDisplay = 0;
int D_800C8870 = 0;

/* Two strings nothing reads, then the display base class's vtable, the end of
 * this file's .data (0x800C8874) */
char gErrorCodeFormat[] = "ERROR X%x";
char D_800C8880[] = "";
// Its entries, the methods by their symbols (a table can't take a method's
// address as a function)
int DtorVt51(DisplayBase *o, int f) asm("_._11DisplayBase");
int SetupVt51(DisplayBase *o, int a, int w, int h,
              int e) asm("Setup__11DisplayBaseiiii");
int CloseVt51(DisplayBase *o) asm("Close__11DisplayBase");
int ClearVt51(DisplayBase *o, RECT *r) asm("Clear__11DisplayBaseP4RECT");
int BeginFrameVt51(DisplayBase *o) asm("BeginFrame__11DisplayBase");
int EndFrameVt51(DisplayBase *o) asm("EndFrame__11DisplayBase");
int Entry7Vt51(DisplayBase *o) asm("Entry7__11DisplayBase");
int FlipVt51(DisplayBase *o) asm("Flip__11DisplayBase");
int Entry9Vt51(DisplayBase *o) asm("Entry9__11DisplayBase");
int Entry10Vt51(DisplayBase *o) asm("Entry10__11DisplayBase");
int Entry11Vt51(DisplayBase *o) asm("Entry11__11DisplayBase");
int AllocPacketsVt51(DisplayBase *o, int n) asm("AllocPackets__11DisplayBasei");
int FreePacketsVt51(DisplayBase *o) asm("FreePackets__11DisplayBase");
int SelectScreenVt51(DisplayBase *o, int i) asm("SelectScreen__11DisplayBasei");
VtEntry gDisplayBaseVtable_def[15] __asm__("_vt.11DisplayBase") = {
    VT_NONE,
    VT_FUNC(DtorVt51),
    VT_FUNC(SetupVt51),
    VT_FUNC(CloseVt51),
    VT_FUNC(ClearVt51),
    VT_FUNC(BeginFrameVt51),
    VT_FUNC(EndFrameVt51),
    VT_FUNC(Entry7Vt51),
    VT_FUNC(FlipVt51),
    VT_FUNC(Entry9Vt51),
    VT_FUNC(Entry10Vt51),
    VT_FUNC(Entry11Vt51),
    VT_FUNC(AllocPacketsVt51),
    VT_FUNC(FreePacketsVt51),
    VT_FUNC(SelectScreenVt51),
};

/* The end of the display table's file (DisplayTableStaticInit, its static
 * initializer, ends it): its uninitialized globals, in this order, this file's
 * .sbss (0x800CB890; docs/data_map.md, ".bss"). First 0x400 bytes nothing
 * reads, on 8 (the word before them, after the animations' clocks, is that
 * alignment); which file's they are is a guess: this one's, as the gap is the
 * start's alignment, as elsewhere. */
extern "C" {
int D_800CB890[0x100];
int gDisplayTableRefs_def asm("gDisplayTableRefs");
DisplayHolder *gDisplayTable_def[1] asm("gDisplayTable"); // a DisplayTable
}
