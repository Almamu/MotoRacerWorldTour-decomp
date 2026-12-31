#include "langimg/display.h"

/* The display table's file (docs/source_files.md): the displays' holders and
 * their table, up to its static initializer (GCC's), with the original
 * object's .sbss. It was chunk_51's middle, the end of an object that started
 * with the sprites (sprite.cpp), the camera (camera.cpp) and the display base
 * class (displaybase.cpp); the display after it is chunk_52
 * (docs/matching/issue-52-langimg-chunk51.md). */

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

/* The end of the display table's file (GCC's static initializer ends it): its
 * uninitialized globals, in this order, this file's .sbss (0x800CB890;
 * docs/data_map.md, ".bss"). First 0x400 bytes nothing reads, on 8 (the word
 * before them, after the animations' clocks, is that alignment); which file's
 * they are is a guess: this one's, as the gap is the start's alignment, as
 * elsewhere. */
int gUnreadDisplayBuffer[0x100];

// With -fconserve-space (this file's flags) a common symbol, which the file's
// static initializer and finalizer (GCC's _GLOBAL_.I.__13DisplayHolderiiiii and
// _GLOBAL_.D.__13DisplayHolderiiiii) build and destroy under its sentry,
// __sngDisplayTable: `if (++__sngDisplayTable == 1)` (docs/data_map.md, "The
// users counts")
DisplayTable gDisplayTable;
