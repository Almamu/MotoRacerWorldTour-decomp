#include "langimg/display.h"
#include "common.h"
#include "gte.h"
#include "langimg/camera.h"
#include "langimg/frame.h"
#include "langimg/mesh.h"
#include "langimg/music.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"

/* The display (_vt.7Display, Display*): its constructor, set-up,
 * environments, the vsync and drawsync callbacks, its frame. One original file
 * (docs/source_files.md), -G0: chunk_51's tail (Display::Display to
 * Display::Setup) and the old chunk_52. Its data: _vt.7Display (.rodata) and
 * the frame's globals (.data). (docs/matching/issue-52-langimg-chunk51.md,
 * docs/matching/issue-53-langimg-chunk52.md) */

extern "C" {
// Read split: arrays of unknown size, used as x[0]
extern int gDrawTime[]; // the last frame's length
extern int gDrawStartTime[];
extern VSyncHook gVSyncHook[]; // a callback each vsync
extern int gVSyncHookArg[];    // and its argument
// The display read as an array (see gPacketNextArr)
extern Display *gDisplayArr[] asm("gDisplay");
// The same two read as arrays: GCC then builds each one's high half in a
// register of its own and loads through %lo (lui, lui, lw, lw) where a plain
// global is loaded as one lw macro
extern u8 *gPacketStartArr[] asm("gPacketStart");
extern u8 *gPacketNextArr[] asm("gPacketNext");
// The frame's globals as arrays, for Display::DrawArea's high halves (see
// gPacketNextArr)
extern s8 gDrawBufferArr[] asm("gDrawBuffer");
extern u_long *gOtArr[] asm("gOt");
extern OtBuffer *gOtBufferArr[] asm("gOtBuffer");
// A matrix and its translation
// The rotation matrix, as GTE_SET_ROT but through $v0 and $v1 (chunk_56's). The
// do { } while (0) (a macro's usual wrapper) moves ModelDrawSprite's registers
// to the original's.
#define GTE_SET_ROT_V(m)                                                       \
  do {                                                                         \
    __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t"                        \
                     "ctc2 $2, $0\n\tctc2 $3, $1\n\t"                          \
                     "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t"        \
                     "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4"             \
                     :                                                         \
                     : "r"(m)                                                  \
                     : "$2", "$3");                                            \
  } while (0)
}

/* The constructor, the one function of the game with an exception cleanup:
 * the file is built with -fexceptions (its other functions come out the
 * same), so a throw from Defaults destroys the base again (_._11DisplayBase)
 * and rethrows (__throw, ThrowStub); terminate (TerminateStub) if that throws.
 * The table of the two regions is the 8 words at the start of .text
 * (text_table); the frame info GCC adds is dropped (maspsx_plus.py
 * --no-frame-info). The names GCC calls the two by are second names for the
 * game's. */
SECOND_NAME("__throw", "ThrowStub");
SECOND_NAME("terminate__Fv", "TerminateStub");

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
  if (gVSyncHook[0]) {
    gVSyncHook[0](gVSyncHookArg[0]);
  }
}

/* When drawing ends: how long the frame took. */
void Display::OnDrawSync() { gDrawTime[0] = VSync(1) - gDrawStartTime[0]; }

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
  int ok =
      PacketsSet(m_packets + m_packetsSize * gDrawBufferArr[0], m_packetsSize);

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
  gVSyncHook[0] = cb;
  gVSyncHookArg[0] = arg;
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
  m_drawTime = gDrawTime[0];
  PutDrawEnv(&m_draw[gDrawBufferArr[0]]);
  PutDispEnv(&m_disp[gDrawBufferArr[0]]);
  o = m_screens.m_ots;
  if (m_hook) {
    ok = m_hook(m_hookArg);
  }
  if (ok && o) {
    int t = gPacketNextArr[0] - gPacketStartArr[0];
    VtEntry *v;

    if (m_peak < t) {
      m_peak = t;
    }
    v = &o->m_vt[7];
    DrawOTag(
        (u_long *)((u_long * (*)(void *)) v->m_func)((u8 *)o + v->m_delta));
  }
  gDrawBufferArr[0] ^= 1;
  return 1;
}

void Display::DrawAreas() {
  int i;

  for (i = 0; i < m_screens.m_n; i++) {
    Screen *e = m_screens.Get(i);

    if (e->m_used) {
      Display *y = gDisplayArr[0];

      y->SelectScreen(i);
      {
        int a0 = e->x, a1 = e->y, a2 = e->w, a3 = e->h;

        DrawArea(a0, a1, a2, a3);
      }
    }
  }
}

// Links packet p in at ordering table entry ot (ui.h's ADD_PRIM)
#define ADD_PRIM52(ot, p)                                                      \
  {                                                                            \
    u_long _l, _p;                                                             \
    __asm__ volatile(                                                          \
        "lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)"     \
        : "=&r"(_l), "=&r"(_p)                                                 \
        : "r"(ot), "r"(p));                                                    \
  }
// Entry z of ordering table ot. Through an inline, z is computed before it's
// scaled (written out, GCC folds the -1 into the address)
static inline u_long *OtAt52(u_long *ot, int z) { return ot + z; }
#define OT_LAST52                                                              \
  OtAt52(gOtArr[0], gOtBufferArr[0]->m_len + gOtBufferArr[0]->m_margin - 1)

/* The drawing area set: its corners (in the buffer drawn to, unless 0x15C is
 * set) as two packets at the ordering table's end. */
// The drawing area's two packets (0xE3 and 0xE4), linked at the frame's
// ordering table entry or the last. The first branch's tag constant pinned to
// the register the original gives it
// ($a2, group D56; the second branch's needs no pin since group D82). A
// workaround in both branches: OPAQUE on the second packet's pointer after its
// end is stored. CSE then no longer has gPacketNext in the pointer's register,
// so the second link's input and the last step stay loads of gPacketNext, which
// reload_cse makes copies of the register holding it (the original's addu $t6,
// $a1, $zero and addu $v1, $t6, $zero). Nothing reads the pointer after the
// asm, so flow deletes the asm before reload (group D82).
void Display::DrawArea(int x, int y, int w, int h) {
  int buf = gDrawBufferArr[0];
  int x1 = x + w - 1;
  int y1 = y + h - 1;
  u_long *p;

  if (!m_front) {
    register u_long tag asm("$6") = 0x01000000;
    p = (u_long *)gPacketNextArr[0];
    p[0] = tag;
    p[1] = 0xE3000000 | (((y + (buf << 8)) & 0x3FF) << 10) | (x & 0x3FF);
    ADD_PRIM52(OtAt52(gOtArr[0],
                      gOtBufferArr[0]->m_len + gOtBufferArr[0]->m_margin - 1),
               gPacketNextArr[0]);
    u_long *q1 = (u_long *)gPacketNextArr[0];
    q1[2] = tag;
    q1 += 2;
    q1[1] = 0xE4000000 | (((y1 + (buf << 8)) & 0x3FF) << 10) | (x1 & 0x3FF);
    gPacketNextArr[0] = (u8 *)q1;
    OPAQUE(q1);
    ADD_PRIM52(OtAt52(gOtArr[0],
                      gOtBufferArr[0]->m_len + gOtBufferArr[0]->m_margin - 1),
               gPacketNextArr[0]);
    gPacketNextArr[0] += 8;
  } else {
    u_long tag2 = 0x01000000;
    p = (u_long *)gPacketNextArr[0];
    p[0] = tag2;
    p[1] = 0xE3000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
    ADD_PRIM52(OT_LAST52, gPacketNextArr[0]);
    u_long *q2 = (u_long *)gPacketNextArr[0];
    q2[2] = tag2;
    q2 += 2;
    q2[1] = 0xE4000000 | ((y1 & 0x3FF) << 10) | (x1 & 0x3FF);
    gPacketNextArr[0] = (u8 *)q2;
    OPAQUE(q2);
    ADD_PRIM52(OT_LAST52, gPacketNextArr[0]);
    gPacketNextArr[0] += 8;
  }
}

/* The display's frame is a -G0 file, as the original was (no $gp in its
 * code; GteSetViewMatrix on, chunk_52a, isn't), so its initialized globals are
 * .data before the libraries' (0x800B8868), not the per-file small data
 * (docs/data_map.md, ".bss"). */
extern "C" {
s8 gDrawBuffer_def asm("gDrawBuffer") =
    0; // frame.h's: the buffer drawn into, 0 or 1
int gDrawTime_def[1] asm("gDrawTime") = {0}; // the last frame's length
int D_800B8870_def[1] asm("gDrawStartTime") = {
    0}; // when the last frame started
VSyncHook gVSyncHook_def[1] asm("gVSyncHook") = {0}; // a callback each vsync
int gVSyncHookArg_def[1] asm("gVSyncHookArg") = {0}; // and its argument
}

/* The display's vtable, read-only data (.rodata, 0x800B77E0), unlike the
 * vtables of the -G8 files' per-file data. Its entries, the methods by their
 * symbols (a table can't take a method's address as a function): */
int DtorVt52(Display *o, int f) asm("_._7Display");
int SetupVt52(Display *o, int a, int w, int h,
              int e) asm("Setup__7Displayiiii");
int CloseVt52(Display *o) asm("Close__7Display");
int ClearVt52(Display *o, RECT *r) asm("Clear__7DisplayP4RECT");
int BeginFrameVt52(Display *o) asm("BeginFrame__7Display");
int EndFrameVt52(Display *o) asm("EndFrame__7Display");
int Entry7Vt52(Display *o) asm("Entry7__7Display");
int FlipVt52(Display *o) asm("Flip__7Display");
int Entry9Vt52(Display *o) asm("Entry9__11DisplayBase");
int Entry10Vt52(Display *o) asm("Entry10__11DisplayBase");
int Entry11Vt52(Display *o) asm("Entry11__11DisplayBase");
int AllocPacketsVt52(Display *o, int n) asm("AllocPackets__7Displayi");
int FreePacketsVt52(Display *o) asm("FreePackets__7Display");
int SelectScreenVt52(Display *o, int i) asm("SelectScreen__7Displayi");
const VtEntry gDisplayVtable_def[15] asm("_vt.7Display") = {
    VT_NONE,
    VT_FUNC(DtorVt52),
    VT_FUNC(SetupVt52),
    VT_FUNC(CloseVt52),
    VT_FUNC(ClearVt52),
    VT_FUNC(BeginFrameVt52),
    VT_FUNC(EndFrameVt52),
    VT_FUNC(Entry7Vt52),
    VT_FUNC(FlipVt52),
    VT_FUNC(Entry9Vt52),
    VT_FUNC(Entry10Vt52),
    VT_FUNC(Entry11Vt52),
    VT_FUNC(AllocPacketsVt52),
    VT_FUNC(FreePacketsVt52),
    VT_FUNC(SelectScreenVt52),
};
