#include "langimg/display.h"
#include "common.h"
#include "gte.h"
#include "langimg/camera.h"
#include "langimg/frame.h"
#include "langimg/mesh.h"
#include "langimg/music.h"
#include "langimg/screen.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"

/* The display (_vt.7Display, Display*): its constructor, set-up,
 * environments, the vsync and drawsync callbacks, its frame. One original file
 * (docs/source_files.md), -G0: chunk_51's tail (Display::Display to
 * Display::Setup) and the old chunk_52. Its data: _vt.7Display (.rodata) and
 * the frame's globals (.data). (docs/matching/issue-52-langimg-chunk51.md,
 * docs/matching/issue-53-langimg-chunk52.md) */

/* The frame's globals, -G0 (see the end of the file) */
extern "C" {
extern int gDrawTime;        // the last frame's length
extern int gDrawStartTime;   // when the last frame started
extern VSyncHook gVSyncHook; // a callback each vsync
extern int gVSyncHookArg;    // and its argument
}

/* The constructor, the one function of the game with an exception cleanup:
 * the file is built with -fexceptions (its other functions come out the
 * same), so a throw from Defaults destroys the base again (_._11DisplayBase)
 * and rethrows (__throw); terminate if that throws.
 * The table of the two regions is the 8 words at the start of .text
 * (text_table); the frame info GCC adds is dropped (maspsx_plus.py
 * --no-frame-info). The game's own empty __throw and terminate are in
 * strutil.cpp. */

Display::Display() { Defaults(); }

Display::~Display() { Display::Close(); }

/* The settings' defaults. The constants go through one variable: the
 * original loads each just before its store, in the same register. */
void Display::Defaults() {
  int v;

  v = 6;
  m_kind = v;
  v = 14;
  m_y = v;
  v = 1;
  m_vsyncWait = v;
  m_front = 0;
  m_x = 0;
  m_bg[0] = 0;
  m_bg[1] = 0;
  m_bg[2] = 0;
  m_168 = 0;
  m_hook = 0;
  m_frameLen = 0;
  m_vsync = 0;
  m_drawTime = 0;
  v = 2;
  m_wait = v;
  m_clearBg = 0;
}

/* The display set up for w by h: two drawing and two display buffers, one
 * above the other up to 256 lines high, in the same place above that
 * (interlaced, 0x15C set). */
int Display::Setup(int a, int w, int h, int e) {
  int r = DisplayBase::Setup(a, w, h, e);

  ResetGraph(3);
  SetGraphDebug(0);
  SetCallbacks();
  if (h <= 256) {
    SetDefDrawEnv(&m_draw[0], 0, 0, w, h);
    SetDefDrawEnv(&m_draw[1], 0, 256, w, h);
    SetDefDispEnv(&m_disp[0], 0, 256, w, h);
    SetDefDispEnv(&m_disp[1], 0, 0, w, h);
    m_front = 0;
  } else {
    SetDefDrawEnv(&m_draw[0], 0, 0, w, h);
    SetDefDrawEnv(&m_draw[1], 0, 0, w, h);
    SetDefDispEnv(&m_disp[0], 0, 0, w, h);
    SetDefDispEnv(&m_disp[1], 0, 0, w, h);
    m_front = 1;
  }
  SetVideoMode(1);
  m_disp[1].screen.w = 256;
  m_disp[0].screen.w = 256;
  m_disp[1].screen.h = 256;
  m_disp[0].screen.h = 256;
  ApplySettings();
  m_ready = r;
  return r;
}

/* The draw area's and the display area's origin and colour from the settings.
 */
void Display::ApplySettings() {
  u16 x = m_x;
  u16 y = m_y;
  u8 a = m_clearBg;
  u8 r = m_bg[0];
  u8 gr = m_bg[1];
  u8 b = m_bg[2];

  m_disp[1].screen.x = x;
  m_disp[0].screen.x = x;
  m_disp[1].screen.y = y;
  m_disp[0].screen.y = y;
  m_draw[1].isbg = a;
  m_draw[0].isbg = a;
  m_draw[0].r0 = r;
  m_draw[0].g0 = gr;
  m_draw[0].b0 = b;
  m_draw[1].r0 = r;
  m_draw[1].g0 = gr;
  m_draw[1].b0 = b;
}

int Display::Close() {
  ClearCallbacks();
  ResetGraph(3);
  return 1;
}

/* Each vsync: the frame's work, then the user's callback. */
void Display::OnVSync() {
  CdMusicUpdate();
  if (gVSyncHook) {
    gVSyncHook(gVSyncHookArg);
  }
}

/* When drawing ends: how long the frame took. */
void Display::OnDrawSync() { gDrawTime = VSync(1) - gDrawStartTime; }

void Display::SetCallbacks() {
  EnterCriticalSection();
  VSyncCallback(OnVSync);
  DrawSyncCallback(OnDrawSync);
  ExitCriticalSection();
}

void Display::ClearCallbacks() {
  EnterCriticalSection();
  VSyncCallback(0);
  DrawSyncCallback(0);
  ExitCriticalSection();
}

int Display::BeginFrame() {
  int r;
  int ok = PacketsSet(m_packets + m_packetsSize * gDrawBuffer, m_packetsSize);

  r = 0;
  if (ok) {
    r = m_screens.ClearOts() != 0;
  }
  return r;
}

// The base's selection, its screen returned
Screen *Display::SelectScreen(int i) { return DisplayBase::SelectScreen(i); }

int Display::Entry7() { return 1; }

int Display::EndFrame() {
  DrawAreas();
  return m_screens.LinkOts();
}

/* The screen cleared, or r; the line at 510 copied to 511. */
int Display::Clear(RECT *r) {
  int ok = 1;

  DrawSync(0);
  if (!r) {
    RECT a;

    a.x = 0;
    a.y = 0;
    a.w = m_disp[0].disp.w;
    a.h = 0x200;
    ClearImage(&a, 0, 0, 0);
    a.x = 0;
    a.y = 0x1FE;
    a.w = m_disp[0].disp.w;
    a.h = 1;
    MoveImage(&a, 0, 0x1FF);
  } else {
    ClearImage(r, 0, 0, 0);
  }
  DrawSync(0);
  return ok;
}

int Display::AllocPackets(int n) {
  if (m_2C < n) {
    u8 *p = (u8 *)malloc(n * 2);

    if (p) {
      m_packets = p;
      m_packetsSize = n;
    }
  }
  m_peak = 0;
  return 1;
}

int Display::FreePackets() {
  DrawSync(0);
  if (m_packets) {
    free(m_packets);
    m_packets = 0;
  }
  m_packetsSize = 0;
  return 1;
}

void Display::SetVSyncHook(VSyncHook cb, int arg) {
  EnterCriticalSection();
  gVSyncHook = cb;
  gVSyncHookArg = arg;
  ExitCriticalSection();
}

/* The frame shown: waits for the drawing and the vertical blank, puts the
 * environments of the buffer shown, calls the hook, keeps the primitives' peak
 * size and draws the ordering table; the buffers swapped. */
int Display::Flip() {
  int ok;
  int n;
  OtBuffer *o;

  DrawSync(0);
  ok = 1;
  if (m_vsyncWait) {
    n = m_wait == ok ? 0 : m_wait;
  } else {
    n = 0;
  }
  n = VSync(n);
  m_vsync = n;
  m_frameLen = m_wait * 312;
  if (m_frameLen < n) {
    m_frameLen = (n + 311) / 312 * 312;
  }
  m_drawTime = gDrawTime;
  PutDrawEnv(&m_draw[gDrawBuffer]);
  PutDispEnv(&m_disp[gDrawBuffer]);
  o = m_screens.m_ots;
  if (m_hook) {
    ok = m_hook(m_hookArg);
  }
  if (ok && o) {
    int t = gPacketNext - gPacketStart;

    if (m_peak < t) {
      m_peak = t;
    }
    DrawOTag(o->Last());
  }
  gDrawBuffer ^= 1;
  return 1;
}

void Display::DrawAreas() {
  int i;

  for (i = 0; i < m_screens.m_n; i++) {
    Screen *e = m_screens.Get(i);

    if (e->m_used) {
      Display *y = gDisplay;

      y->SelectScreen(i);
      {
        int a0 = e->x, a1 = e->y, a2 = e->w, a3 = e->h;

        DrawArea(a0, a1, a2, a3);
      }
    }
  }
}

// Entry z of ordering table ot. Through an inline, z is computed before it's
// scaled (written out, GCC folds the -1 into the address)
static inline u_long *OtEntry(u_long *ot, int z) { return ot + z; }

/* The drawing area set: its corners (in the buffer drawn to, unless 0x15C is
 * set) as two packets at the ordering table's end. */
// The drawing area's two packets (0xE3 and 0xE4), linked at the frame's
// ordering table entry or the last. A workaround in both branches: OPAQUE on
// the second packet's pointer after its end is stored. CSE then no longer has
// gPacketNext in the pointer's register, so the second link's input and the
// last step stay loads of gPacketNext, which reload_cse makes copies of the
// register holding it (the original's addu $t6, $a1, $zero and addu $v1, $t6,
// $zero). Nothing reads the pointer after the asm, so flow deletes the asm
// before reload (group D82). Without it the packets' registers all shift.
void Display::DrawArea(int x, int y, int w, int h) {
  int buf = gDrawBuffer;
  int x1 = x + w - 1;
  int y1 = y + h - 1;
  u_long *p;

  if (!m_front) {
    u_long tag = 0x01000000;
    p = (u_long *)gPacketNext;
    p[0] = tag;
    p[1] = 0xE3000000 | (((y + (buf << 8)) & 0x3FF) << 10) | (x & 0x3FF);
    ADD_PRIM_E(OtEntry(gOt, gOtBuffer->m_len + gOtBuffer->m_margin - 1),
               gPacketNext);
    u_long *q1 = (u_long *)gPacketNext;
    q1[2] = tag;
    q1 += 2;
    q1[1] = 0xE4000000 | (((y1 + (buf << 8)) & 0x3FF) << 10) | (x1 & 0x3FF);
    gPacketNext = (u8 *)q1;
    OPAQUE(q1);
    ADD_PRIM_E(OtEntry(gOt, gOtBuffer->m_len + gOtBuffer->m_margin - 1),
               gPacketNext);
    gPacketNext += 8;
  } else {
    u_long tag2 = 0x01000000;
    p = (u_long *)gPacketNext;
    p[0] = tag2;
    p[1] = 0xE3000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
    ADD_PRIM_E(OtEntry(gOt, gOtBuffer->m_len + gOtBuffer->m_margin - 1),
               gPacketNext);
    u_long *q2 = (u_long *)gPacketNext;
    q2[2] = tag2;
    q2 += 2;
    q2[1] = 0xE4000000 | ((y1 & 0x3FF) << 10) | (x1 & 0x3FF);
    gPacketNext = (u8 *)q2;
    OPAQUE(q2);
    ADD_PRIM_E(OtEntry(gOt, gOtBuffer->m_len + gOtBuffer->m_margin - 1),
               gPacketNext);
    gPacketNext += 8;
  }
}

/* The display's frame is a -G0 file, as the original was (no $gp in its
 * code; GteSetViewMatrix on, chunk_52a, isn't), so its initialized globals are
 * .data before the libraries' (0x800B8868), not the per-file small data
 * (docs/data_map.md, ".bss"). Its vtable is GCC's (_vt.7Display, .rodata,
 * after them): display.h has no #pragma interface. */
extern "C" {
s8 gDrawBuffer = 0;       // frame.h's: the buffer drawn into, 0 or 1
int gDrawTime = 0;        // the last frame's length
int gDrawStartTime = 0;   // when the last frame started
VSyncHook gVSyncHook = 0; // a callback each vsync
int gVSyncHookArg = 0;    // and its argument
}
