#include "langimg/display.h"
#include "langimg/screen.h"
#include <inline_c.h>
#include <stdlib.h>

/* The display base class (DisplayBase: set up, framed, its packets and
 * screens), after the camera (camera.cpp) in the display table's original
 * object, with the rest of that object's .data, ended by its vtable (GCC's)
 * (docs/matching/issue-52-langimg-chunk51.md). */

extern int gUnreadDisplayWord;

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

/* The camera, view matrix and display in use, the rest of the original
 * object's .data (Camera::SetView sets gViewMatrix, camera.cpp's) */
Camera *gCamera = 0;
Matrix *gViewMatrix = 0;
Display *gDisplay = 0;
int gUnreadDisplayWord = 0;

/* Two strings nothing reads; the display base class's vtable (GCC's) follows,
 * the end of this file's .data (0x800C8874) */
char gErrorCodeFormat[] = "ERROR X%x";
char gUnreadDisplayEmptyString[] = "";
