#include "langimg/display.h"
#include "common.h"
#include "langimg/archive.h"
#include "langimg/camera.h"
#include "langimg/frame.h"
#include "langimg/mesh.h"
#include "langimg/screen.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include <libapi.h>
#include <libetc.h>
#include <libgpu.h>
#include <stdlib.h>

/* The display (_vt.7Display, Display*): its constructor, set-up,
 * environments, the vsync and drawsync callbacks, its frame. One original file
 * (docs/source_files.md), -G0: chunk_51's tail (Display::Display to
 * Display::Setup) and the old chunk_52. Its data: _vt.7Display (.rodata) and
 * the frame's globals (.data). (docs/matching/issue-52-langimg-chunk51.md,
 * docs/matching/issue-53-langimg-chunk52.md) */

/* The frame's globals, -G0 (see the end of the file) */
extern int gDrawTime;        // the last frame's length
extern int gDrawStartTime;   // when the last frame started
extern VSyncHook gVSyncHook; // a callback each vsync
extern int gVSyncHookArg;    // and its argument

/* The constructor, the one function of the game with an exception cleanup:
 * the file is built with -fexceptions (its other functions come out the
 * same), so a throw from Defaults destroys the base again (_._11DisplayBase)
 * and rethrows (__throw); terminate if that throws.
 * The table of the two regions is the 8 words at the start of .text (the
 * Makefile links it there as .text.startup); the frame info GCC adds is dropped
 * (maspsx_plus.py
 * --no-frame-info). The game's own empty __throw and terminate are in
 * strutil.cpp. */

Display::Display() { Defaults(); }

Display::~Display() { Display::Close(); }

/* The settings' defaults. The constants go through one variable: the
 * original loads each just before its store, in the same register. */
void Display::Defaults() {
  int value;

  value = DISPLAY_BASE_KIND_PLAYSTATION;
  m_kind = value;
  value = 14; // lines down from the top
  m_y = value;
  value = 1;
  m_vsyncWait = value;
  m_front = 0;
  m_x = 0;
  m_bg[0] = 0;
  m_bg[1] = 0;
  m_bg[2] = 0;
  m_unused168 = 0;
  m_hook = 0;
  m_frameLen = 0;
  m_vsync = 0;
  m_drawTime = 0;
  value = 2; // two vertical blanks a frame
  m_wait = value;
  m_clearBg = 0;
}

/* The display set up for width by height: two drawing and two display
 * buffers, one above the other up to DISPLAY_BUFFER_HEIGHT lines high, in the
 * same place above that (interlaced, 0x15C set). */
int Display::Setup(int unused, int width, int height, int depth) {
  int ready = DisplayBase::Setup(unused, width, height, depth);

  ResetGraph(3); // libgpu's mode 3: reset, the environments kept
  SetGraphDebug(0);
  SetCallbacks();
  if (height <= DISPLAY_BUFFER_HEIGHT) {
    SetDefDrawEnv(&m_draw[0], 0, 0, width, height);
    SetDefDrawEnv(&m_draw[1], 0, DISPLAY_BUFFER_HEIGHT, width, height);
    SetDefDispEnv(&m_disp[0], 0, DISPLAY_BUFFER_HEIGHT, width, height);
    SetDefDispEnv(&m_disp[1], 0, 0, width, height);
    m_front = 0;
  } else {
    SetDefDrawEnv(&m_draw[0], 0, 0, width, height);
    SetDefDrawEnv(&m_draw[1], 0, 0, width, height);
    SetDefDispEnv(&m_disp[0], 0, 0, width, height);
    SetDefDispEnv(&m_disp[1], 0, 0, width, height);
    m_front = 1;
  }
  SetVideoMode(MODE_PAL);
  // the monitor's area: 256 is libgpu's full range
  m_disp[1].screen.w = 256;
  m_disp[0].screen.w = 256;
  m_disp[1].screen.h = 256;
  m_disp[0].screen.h = 256;
  ApplySettings();
  m_ready = ready;
  return ready;
}

/* The draw area's and the display area's origin and colour from the settings.
 */
void Display::ApplySettings() {
  u16 x = m_x;
  u16 y = m_y;
  u8 clear = m_clearBg;
  u8 red = m_bg[0];
  u8 green = m_bg[1];
  u8 blue = m_bg[2];

  m_disp[1].screen.x = x;
  m_disp[0].screen.x = x;
  m_disp[1].screen.y = y;
  m_disp[0].screen.y = y;
  m_draw[1].isbg = clear;
  m_draw[0].isbg = clear;
  m_draw[0].r0 = red;
  m_draw[0].g0 = green;
  m_draw[0].b0 = blue;
  m_draw[1].r0 = red;
  m_draw[1].g0 = green;
  m_draw[1].b0 = blue;
}

int Display::Close() {
  ClearCallbacks();
  ResetGraph(3); // as in Setup
  return 1;
}

/* Each vsync: the frame's work, then the user's callback. */
void Display::OnVSync() {
  Cd::MusicUpdate();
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
  int cleared;
  int ok = OtBufferBase::SetPackets(m_packets + m_packetsSize * gDrawBuffer,
                                    m_packetsSize);

  cleared = 0;
  if (ok) {
    cleared = m_screens.ClearOts() != 0;
  }
  return cleared;
}

// The base's selection, its screen returned
Screen *Display::SelectScreen(int i) { return DisplayBase::SelectScreen(i); }

int Display::Render() { return 1; }

int Display::EndFrame() {
  DrawAreas();
  return m_screens.LinkOts();
}

/* The screen cleared, or rect; VRAM's line before the last copied to the
 * last. */
int Display::Clear(RECT *rect) {
  int ok = 1;

  DrawSync(0);
  if (!rect) {
    RECT area;

    area.x = 0;
    area.y = 0;
    area.w = m_disp[0].disp.w;
    area.h = DISPLAY_VRAM_HEIGHT;
    ClearImage(&area, 0, 0, 0);
    area.x = 0;
    area.y = DISPLAY_VRAM_HEIGHT - 2;
    area.w = m_disp[0].disp.w;
    area.h = 1;
    MoveImage(&area, 0, DISPLAY_VRAM_HEIGHT - 1);
  } else {
    ClearImage(rect, 0, 0, 0);
  }
  DrawSync(0);
  return ok;
}

int Display::AllocPackets(int size) {
  if (m_minPacketsSize < size) {
    u8 *buffer = (u8 *)malloc(size * 2); // both frames'

    if (buffer) {
      m_packets = buffer;
      m_packetsSize = size;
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

void Display::SetVSyncHook(VSyncHook hook, int arg) {
  EnterCriticalSection();
  gVSyncHook = hook;
  gVSyncHookArg = arg;
  ExitCriticalSection();
}

/* The frame shown: waits for the drawing and the vertical blank, puts the
 * environments of the buffer shown, calls the hook, keeps the primitives' peak
 * size and draws the ordering table; the buffers swapped. */
int Display::Flip() {
  int ok;
  int lines;
  OtBuffer *ot;

  DrawSync(0);
  ok = 1;
  if (m_vsyncWait) {
    lines = m_wait == ok ? 0 : m_wait;
  } else {
    lines = 0;
  }
  lines = VSync(lines); // the horizontal blanks since the last
  m_vsync = lines;
  m_frameLen = m_wait * DISPLAY_LINES_PER_FRAME;
  if (m_frameLen < lines) {
    m_frameLen = (lines + DISPLAY_LINES_PER_FRAME - 1) /
                 DISPLAY_LINES_PER_FRAME * DISPLAY_LINES_PER_FRAME;
  }
  m_drawTime = gDrawTime;
  PutDrawEnv(&m_draw[gDrawBuffer]);
  PutDispEnv(&m_disp[gDrawBuffer]);
  ot = m_screens.m_ots;
  if (m_hook) {
    ok = m_hook(m_hookArg);
  }
  if (ok && ot) {
    int used = gPacketNext - gPacketStart;

    if (m_peak < used) {
      m_peak = used;
    }
    DrawOTag(ot->Last());
  }
  gDrawBuffer ^= 1;
  return 1;
}

void Display::DrawAreas() {
  int i;

  for (i = 0; i < m_screens.m_n; i++) {
    Screen *screen = m_screens.Get(i);

    if (screen->m_used) {
      Display *display = gDisplay;

      display->SelectScreen(i);
      {
        int x = screen->x, y = screen->y, width = screen->w, height = screen->h;

        DrawArea(x, y, width, height);
      }
    }
  }
}

// Entry index of ordering table ot. Through an inline, index is computed
// before it's scaled (written out, GCC folds the -1 into the address)
inline u_long *OtBuffer::Entry(u_long *ot, int index) { return ot + index; }

/* The drawing area set: its corners (in the buffer drawn to, unless 0x15C is
 * set) as two packets at the ordering table's end. */
// The drawing area's two packets (0xE3 and 0xE4), linked at the frame's
// ordering table entry or the last. gPacketNext is stepped to the second
// before its word is written: the link then reads gPacketNext again, as the
// original's does.
void Display::DrawArea(int x, int y, int width, int height) {
  int buffer = gDrawBuffer;
  int right = x + width - 1;
  int bottom = y + height - 1;
  u_long *packet;

  if (!m_front) {
    u_long tag = 1 << GPU_TAG_LEN_SHIFT;
    packet = (u_long *)gPacketNext;
    packet[0] = tag;
    packet[1] = GPU_DRAW_AREA_TOP_LEFT << GPU_CODE_SHIFT |
                (((y + buffer * DISPLAY_BUFFER_HEIGHT) & GPU_AREA_COORD_MASK)
                 << GPU_AREA_Y_SHIFT) |
                (x & GPU_AREA_COORD_MASK);
    ADD_PRIM(OtBuffer::Entry(gOt, gOtBuffer->m_len + gOtBuffer->m_margin - 1),
             gPacketNext);
    u_long *corner = (u_long *)gPacketNext;
    corner[2] = tag;
    corner += 2;
    gPacketNext = (u8 *)corner;
    corner[1] =
        GPU_DRAW_AREA_BOTTOM_RIGHT << GPU_CODE_SHIFT |
        (((bottom + buffer * DISPLAY_BUFFER_HEIGHT) & GPU_AREA_COORD_MASK)
         << GPU_AREA_Y_SHIFT) |
        (right & GPU_AREA_COORD_MASK);
    ADD_PRIM(OtBuffer::Entry(gOt, gOtBuffer->m_len + gOtBuffer->m_margin - 1),
             gPacketNext);
    gPacketNext += 2 * sizeof(u_long);
  } else {
    u_long tag2 = 1 << GPU_TAG_LEN_SHIFT;
    packet = (u_long *)gPacketNext;
    packet[0] = tag2;
    packet[1] = GPU_DRAW_AREA_TOP_LEFT << GPU_CODE_SHIFT |
                ((y & GPU_AREA_COORD_MASK) << GPU_AREA_Y_SHIFT) |
                (x & GPU_AREA_COORD_MASK);
    ADD_PRIM(OtBuffer::Entry(gOt, gOtBuffer->m_len + gOtBuffer->m_margin - 1),
             gPacketNext);
    u_long *corner2 = (u_long *)gPacketNext;
    corner2[2] = tag2;
    corner2 += 2;
    gPacketNext = (u8 *)corner2;
    corner2[1] = GPU_DRAW_AREA_BOTTOM_RIGHT << GPU_CODE_SHIFT |
                 ((bottom & GPU_AREA_COORD_MASK) << GPU_AREA_Y_SHIFT) |
                 (right & GPU_AREA_COORD_MASK);
    ADD_PRIM(OtBuffer::Entry(gOt, gOtBuffer->m_len + gOtBuffer->m_margin - 1),
             gPacketNext);
    gPacketNext += 2 * sizeof(u_long);
  }
}

/* The display's frame is a -G0 file, as the original was (no $gp in its
 * code; Camera::SetGteMatrix on, chunk_52a, isn't), so its initialized globals
 * are .data before the libraries' (0x800B8868), not the per-file small data
 * (docs/data_map.md, ".bss"). Its vtable is GCC's (_vt.7Display, .rodata,
 * after them): display.h has no #pragma interface. */
s8 gDrawBuffer = 0;       // frame.h's: the buffer drawn into, 0 or 1
int gDrawTime = 0;        // the last frame's length
int gDrawStartTime = 0;   // when the last frame started
VSyncHook gVSyncHook = 0; // a callback each vsync
int gVSyncHookArg = 0;    // and its argument
