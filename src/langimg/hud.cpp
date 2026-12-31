#include "langimg/hud.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/motor.h"
#include "langimg/rumble.h"
#include "langimg/sprite.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgpu.h>
#include <string.h>

/* The game's code built with GCC 2.91.66: the HUD, its items, texts, sprites
 * and feed. One original file (docs/source_files.md): the old chunk_44c and
 * chunk_45 up to its static initializer and finalizer (GCC's, for
 * gHudTextObjects and gHudSprites), and the items' IsUsed after them (inlines
 * only the vtables name, written at the end of the file). Its data is the
 * items' vtables, its .sbss gHudVisibleList to the texts' sentry.
 * (docs/matching/issue-45-langimg-chunk44.md) */

HudItem::HudItem() { Reset(); }

void HudItem::Reset() {
  m_kind = KIND_TEXT;
  m_colour = RGB(0xFF, 0xFF, 0); // yellow
  m_align = 0;
  m_drawMode = Font::MODE_COLOUR;
  m_drawLevel = 0;
  m_mask = -1;
  m_moveStart = 0;
  m_moveEnd = 0;
}

/* The item's place on the screen: its own in pixels, or a fraction of the
 * screen's inner size, from its inner corner. */
void HudItem::Place(Screen *screen) {
  int placeX = m_x;
  int placeY = m_y;
  int innerW = screen->m_innerW;
  int innerH = screen->m_innerH;
  int top = screen->m_top;
  int left = screen->m_left;

  if ((u32)(placeX + HUD_PIXELS_MAX) >= 2 * HUD_PIXELS_MAX + 1) {
    placeX = ((placeX >> 12) * innerW) >> 12;
  }
  {
    int screenY; // in a variable of its own (scaled in place, placeY's copy
                 // is missing)

    if ((u32)(placeY + HUD_PIXELS_MAX) >= 2 * HUD_PIXELS_MAX + 1) {
      screenY = ((placeY >> 12) * innerH) >> 12;
    } else {
      screenY = placeY;
    }

    placeX += left;
    screenY += top;
    m_sx = placeX;
    m_sy = screenY;
  }
}

/* A move from the position to (x, y) set up over duration ms from delay ms on:
 * both ends shifted left as far as the larger distance's leading zeros allow
 * (GTE_LZC). One variable for both distances (a global pseudo: x's distance and
 * the 30 then share $v0) and a count of each branch's own (local to its block,
 * $v1). */
void HudItem::MoveTo(int x, int y, int delay, short duration) {
  int shiftX = 0;
  int shiftY = 0;
  int fromX = m_x;
  int fromY = m_y;
  int distance;
  int shift;

  m_moveStart = gTimer.m_runTime + delay;
  m_moveEnd = m_moveStart + duration;
  if (x != fromX) {
    int leadingZeros;

    distance = x - fromX;
    GTE_LZC(leadingZeros, distance);
    shiftX = 30 - leadingZeros;
  }
  distance = y - fromY;
  if (y != fromY) {
    int leadingZeros;

    GTE_LZC(leadingZeros, distance);
    shiftY = 30 - leadingZeros;
  }
  shift = shiftY;
  if (shift < shiftX) {
    shift = shiftX;
  }
  m_fromX = fromX << shift;
  m_fromY = fromY << shift;
  m_toX = x << shift;
  m_toY = y << shift;
  m_moveShift = shift;
}

void HudItem::Added() {}

/* The move set up by HudItem::MoveTo at time now: the position between its
 * ends, or the end once it's past (the move then over). */
void HudItem::Update(int now) {
  int last = m_moveEnd;
  int first = m_moveStart;
  int shift = m_moveShift;
  int fromX = m_fromX;
  int toX = m_toX;
  int fromY = m_fromY;
  int toY = m_toY;
  int progress;

  if (first < last && now >= first) {
    if (last < now) {
      m_x = toX >> shift;
      m_y = toY >> shift;
      m_moveStart = 0;
      m_moveEnd = 0;
      return;
    }
    progress = ((now - first) << 16) / (last - first);
    m_x = (fromX >> shift) + MULSHIFT(toX - fromX, progress, shift + 16);
    m_y = (fromY >> shift) + MULSHIFT(toY - fromY, progress, shift + 16);
  }
}

int HudItem::Draw(Screen *screen) {
  if (m_mask & gModuleAdding->m_frames) {
    m_colour &= 0xFFFFFF; // its code byte dropped
    Place(screen);
    return 1;
  }
  return 0;
}

void HudItem::Release() { Reset(); }

HudText::HudText() { Reset(); }

void HudText::Reset() {
  HudItem::Reset();
  m_kind = KIND_TEXT;
  m_font = 0x12; // Vrm::s_table's font
  m_text = 0;
  m_slot = -1;
}

/* A text drawn: its colour and its mode set when they changed, then its text
 * with the font picked by the value at 0x4A; 0 without a font. */
int HudText::DrawAt(Screen *screen, RECT *rect) {
  int drawable = 0;
  Font *font = (Font *)Vrm::s_table[m_font];

  if (font) {
    drawable = 1;
    if (HudItem::Draw(screen)) {
      Font::s_flags = m_align;
      if (m_colour != Font::s_colour) {
        Font::s_colour = m_colour;
        Font::SetColour();
      }
      if (Font::s_mode != (u16)m_drawMode || Font::s_grey != (u16)m_drawLevel) {
        Font::s_mode = m_drawMode;
        Font::s_grey = m_drawLevel;
        Font::SetColour();
      }
      font->Draw(m_text, m_sx, m_sy, rect);
    }
  }
  return drawable;
}

int HudText::Draw(Screen *screen) { return DrawAt(screen, 0); }

void HudText::Release() {
  gHudTextObjects.Remove(m_slot);
  m_text = 0;
  m_slot = -1;
}

HudTextPool::HudTextPool() {
  m_items = 0;
  m_buf = 0;
  m_end = 0;
  Free();
}

HudTextPool::~HudTextPool() { Free(); }

void HudTextPool::Free() {
  m_count = 0;
  m_size = 0;
  if (m_items) {
    delete[] m_items;
    m_items = 0;
  }
  if (m_buf) {
    delete[] m_buf;
    m_buf = 0;
  }
  m_end = 0;
}

void HudTextPool::Alloc(int count, short size) {
  HudText *texts;
  short textCount = count;

  m_count = count;
  m_size = size;
  texts = new HudText[textCount];
  m_items = texts;
  m_end = m_buf = new char[m_size];
}

/* A text kept for the first text whose virtual function 6 returns 0: copied
 * into the buffer's free space when it fits; the text's index, or -1. */
int HudTextPool::Add(const char *text, int len) {
  int index = -1;

  if (text && m_buf) {
    index = HudText::FirstUnused(m_items, m_count);
    if (len == -1) {
      len = strlen(text);
    }
    if (index != -1 && len < (int)(m_buf + m_size - m_end)) {
      HudText *item = &m_items[index];

      item->m_text = m_end;
      strcpy(m_end, text);
      m_end += len + 1;
    }
  }
  return index;
}

/* A text's string taken out of the buffer: the strings after it moved down over
 * it and their texts' pointers moved with them. */
void HudTextPool::Remove(int index) {
  if (index >= 0 && index < m_count) {
    HudText *item = &m_items[index];
    int length = 0;

    if (item->m_text) {
      int i;
      HudText *other;
      char *dest, *src;

      length = strlen(item->m_text) + 1;
      for (i = 0, other = m_items; i < m_count; i++, other++) {
        if (i != index && item->m_text < other->m_text) {
          other->m_text -= length;
        }
      }
      for (dest = item->m_text, src = dest + length; dest < m_end;
           dest++, src++) {
        *dest = *src;
      }
    }
    item->m_text = 0;
    item->m_slot = -1;
    m_end -= length;
  }
}

HudSprite::HudSprite() { Reset(); }

void HudSprite::Reset() {
  HudItem::Reset();
  m_kind = KIND_SPRITE;
  m_image = -1;
}

int HudSprite::Draw(Screen *screen) {
  int drawn = 0;

  if (HudItem::Draw(screen)) {
    gSpriteMode = m_drawMode;
    gSpriteLevel = m_drawLevel;
    gSpriteColour.m_word = m_colour;
    drawn = ((VrmTexture *)Vrm::s_table[m_image])->Draw(m_align, m_sx, m_sy);
    if (!drawn) {
      Release();
    }
  }
  return drawn;
}

HudList::HudList() {
  m_items = 0;
  m_count = 0;
  m_free = -1;
}

void HudList::Alloc(int count) {
  if (count > 0) {
    if (count > HUD_LIST_MAX_ITEMS) {
      count = HUD_LIST_MAX_ITEMS;
    }
    m_items = new HudItem *[count];
    m_count = count;
    memset(m_items, 0, count * sizeof(HudItem *));
    HudList::Clear();
    m_free = HudList::FirstFree();
  }
}

/* s put in the first free place, with its kind and id; its index, or -1. */
int HudList::Add(int screen, HudItem *item, short id) {
  int index = -1;

  if (m_free != -1 && item) {
    index = m_free;
    m_items[index] = item;
    item->m_added = gTimer.m_runTime;
    item->m_screen = screen;
    item->m_id = id;
    item->Added();
    m_free = HudList::FirstFree();
  }
  return index;
}

/* A text shown: its string kept in gHudTextObjects' buffer, the text added to
 * the list, given its position and colour; 0 when either is full. */
HudText *HudList::AddText(int screen, const char *text, int x, int y, int col,
                          short id) {
  HudText *item = 0;
  int index = -1;

  if (text) {
    int slot = gHudTextObjects.Add(text, -1);

    if (slot != -1) {
      item = &gHudTextObjects.m_items[slot];
      index = HudList::Add(screen, item, id);
      if (index != -1) {
        item->m_x = x;
        item->m_y = y;
        item->m_colour = col;
        item->m_life = -1;
        item->m_slot = slot;
      } else {
        gHudTextObjects.Remove(slot);
      }
    }
  }
  if (index == -1) {
    item = 0;
  }
  return item;
}

/* The item at i released and its place freed. */
void HudList::Remove(int i) {
  if (i >= 0 && i < m_count) {
    HudItem *item = m_items[i];

    if (item) {
      item->Release();
    }
    m_items[i] = 0;
    m_free = i;
  }
}

/* The items with this id removed. */
void HudList::RemoveId(int id) {
  int i = m_count - 1;
  HudItem **entry = &m_items[i];

  if (i > 0) {
    do {
      if (*entry && (*entry)->m_id == id) {
        HudList::Remove(i);
      }
      entry--;
    } while (--i >= 0);
  }
}

/* An item with this id in the list. */
int HudList::HasId(int id) {
  int i = m_count - 1;
  HudItem **entry = &m_items[i];

  if (i > 0) {
    do {
      if (*entry && (*entry)->m_id == id) {
        return 1;
      }
      entry--;
    } while (--i >= 0);
  }
  return 0;
}

/* Every item, from the last; none when there's only one (i > 0 is tested
 * before a loop that runs down to 0). */
void HudList::Clear() {
  int i = m_count - 1;

  if (i > 0) {
    do {
      HudList::Remove(i);
    } while (--i >= 0);
  }
}

/* The first free place in the list, or -1. */
int HudList::FirstFree() {
  int index = -1;

  if (m_items) {
    int left = m_count;
    int i = 0;
    HudItem **entry = m_items;

    if (left > 0) {
      if (!*entry++) {
        index = 0;
        goto done;
      }
      do {
        if (--left == 0) {
          goto done;
        }
        i++;
      } while (*entry++);
      index = i;
    }
  }
done:
  return index;
}

/* Each item from the last: removed when forced, or when its time is up (-1
 * always, 0 never), else its virtual function 2 called with the time. */
void HudList::Update(int force) {
  if (m_items) {
    int now = gTimer.m_runTime;
    int i = m_count - 1;
    HudItem **entry = &m_items[i];

    do {
      HudItem *item = *entry;

      if (item) {
        int life = item->m_life;

        if (force ||
            (life != 0 && (life == -1 || item->m_added + life < now))) {
          HudList::Remove(i);
        } else {
          item->Update(now);
        }
      }
      entry--;
    } while (--i >= 0);
  }
}

/* The list's items of a screen drawn: the GTE's matrix set once, each drawn
 * (its virtual function 3) with that player's view, or gScreen for the camera's
 * own. */
void HudList::Draw(int id) {
  int cam = gDisplay->m_screens.m_cur;
  int set = 0;

  if (m_items) {
    HudItem **entry = m_items;
    int left = m_count - 1;

    do {
      HudItem *item = *entry;

      if (item && item->IsUsed() && (s8)item->m_screen == id) {
        Screen *view;

        if (!set) {
          Camera::SetGteMatrix(0, CAMERA_SCALE_ONE / 2);
          set = 1;
        }
        if (cam != id) {
          view = gDisplay->SelectScreen(id);
        } else {
          view = gScreen;
        }
        item->Draw(view);
      }
      entry++;
    } while (--left);
  }
}

HudFeedSlot::HudFeedSlot() {
  m_item = 0;
  m_state = STATE_FREE;
  m_number = -1;
  m_prev = 0;
  m_next = 0;
  m_life = 0;
}

void HudFeedSlot::Draw(Screen *screen) { m_item->DrawAt(screen, &m_rect); }

HudFeed::HudFeed() {
  m_screen = -1;
  m_serial = 0;
  m_slots = 0;
  m_count = 0;
  m_first = 0;
  m_last = 0;
  m_view = 0;
  m_nextX = 0;
}

HudFeed::~HudFeed() { Free(); }

void HudFeed::Free() {
  if (m_slots) {
    delete[] m_slots;
    m_slots = 0;
  }
}

void HudFeed::Alloc(int count) {
  HudFeedSlot *slots;

  if (count > HUD_FEED_MAX_SLOTS) {
    count = HUD_FEED_MAX_SLOTS;
  }
  m_count = count;
  slots = new HudFeedSlot[count];
  m_slots = slots;
}

void HudFeed::SetScreen(int screen) {
  m_screen = screen;
  m_view = 0;
}

/* A feed drawn: its player's screen looked up once, each of its texts drawn on
 * it (one shown only when its mask is on), then a dark box over the view's area
 * (gouraud, semi-transparent) and its mode. */
void HudFeed::Draw() {
  HudFeedSlot *slot = m_first;

  if (slot) {
    Screen *screen = gDisplay->SelectScreen(m_screen);
    RECT rect;
    u32 *packet;
    u32 grey;
    u32 *modePacket;

    if (!m_view) {
      m_view = screen;
    }
    do {
      int state = slot->m_state;

      if (state) {
        if (state != HudFeedSlot::STATE_SHOWN ||
            (slot->m_item->m_mask & gModuleAdding->m_frames)) {
          slot->Draw(screen);
        }
      }
      slot = slot->m_next;
    } while (slot);
    screen->GetRect(&rect);
    rect.h += rect.y;
    rect.w = m_last->m_rect.x + m_last->m_rect.w;
    packet = (u32 *)gPacketNext;
    grey = RGB(0x80, 0x80, 0x80); // in a variable: loaded before the code word
    packet[0] = 8 << GPU_TAG_LEN_SHIFT;
    packet[1] = ((GPU_POLY_G4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                RGB(0x80, 0x80, 0x80);
    packet[3] = 0;
    packet[5] = grey;
    packet[7] = 0;
    packet[2] = (u16)rect.x | (rect.y << 16);
    packet[4] = (u16)rect.w | (rect.y << 16);
    packet[6] = (u16)rect.x | (rect.h << 16);
    packet[8] = (u16)rect.w | (rect.h << 16);
    ADD_PRIM(gOt + 1, gPacketNext);
    // The mode packet through a pointer of its own, copied from the reloaded
    // global
    modePacket = (u32 *)gPacketNext;
    modePacket[9] = 1 << GPU_TAG_LEN_SHIFT; // after the quad (9 words)
    modePacket += 9;
    // Rate 2: the box subtracted from what's behind
    modePacket[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                     2 << GPU_DRAW_RATE_SHIFT);
    gPacketNext = (u8 *)modePacket;
    ADD_PRIM(gOt + 1, modePacket);
    // A workaround: the step in a do { } while (0), whose loop weight gives
    // the pointer $v0 (19 off without)
    // (docs/decomp.md, "Steering that stays")
    do {
      modePacket += 2;
    } while (0);
    gPacketNext = (u8 *)modePacket;
  }
}

void HudFeed::SlotIn(HudFeedSlot *slot, int now) {
  slot->m_item->Update(now);
  if (slot->m_item->m_moveEnd == slot->m_item->m_moveStart) {
    slot->m_item->m_added = now;
    slot->m_item->m_life = slot->m_life;
    slot->m_state = HudFeedSlot::STATE_SHOWN;
  }
}

/* Was chunk_45: the HUD's feed and its static initializer
 * (docs/matching/issue-46-langimg-chunk45.md) */

/* A shown text past its time: it slides down and out, the ones after it move up
 * into its place. */
void HudFeed::SlotShown(HudFeedSlot *slot, int now) {
  HudText *item;
  HudFeedSlot *next;

  slot->m_item->Update(now);
  item = slot->m_item;
  if (item->m_added + item->m_life < now) {
    slot->m_state = HudFeedSlot::STATE_OUT;
    item->MoveTo(item->m_x, item->m_y + 30, 0, SECONDS(0.15)); // 30 down
    for (next = slot->m_next; next; next = next->m_next) {
      if (next->m_state >= HudFeedSlot::STATE_IN &&
          next->m_state <= HudFeedSlot::STATE_SHOWN) {
        HudText *text = next->m_item;

        next->m_x = next->m_x - (HUD_FEED_TEXT_GAP + slot->m_rect.w);
        next->m_item->MoveTo(next->m_x, text->m_y, 0, SECONDS(0.09));
      }
    }
    if (slot == m_last && slot == m_first) {
      m_nextX = 0;
    } else {
      m_nextX = m_nextX - (HUD_FEED_TEXT_GAP + slot->m_rect.w);
    }
  }
}

void HudFeed::SlotOut(HudFeedSlot *slot, int now) {
  slot->m_item->Update(now);
  if (slot->m_item->m_moveEnd == slot->m_item->m_moveStart) {
    HudFeed::Remove(slot);
  }
}

/* Each slot updated by its state. */
void HudFeed::Update() {
  int left = m_count;
  HudFeedSlot *slot;
  int now;

  if (left > 0) {
    slot = m_slots;
    now = gTimer.m_runTime;
    do {
      switch (slot->m_state) {
      case HudFeedSlot::STATE_FREE:
        break;
      case HudFeedSlot::STATE_IN:
        SlotIn(slot, now);
        break;
      case HudFeedSlot::STATE_SHOWN:
        SlotShown(slot, now);
        break;
      case HudFeedSlot::STATE_OUT:
        SlotOut(slot, now);
        break;
      }
      slot++;
    } while (--left);
  }
}

/* A text added at the end of the feed (its string kept in gHudTextObjects),
 * sliding in from the screen's right edge over duration ms; its number, or -1.
 */
int HudFeed::Add(const char *text, int life, int font, int col, int align,
                 int duration, int mask) {
  int number = -1;
  int i = HudFeed::FirstFree();
  HudFeedSlot *slot;
  HudFeedSlot *last;
  HudText *item;
  int startX;
  int x;
  int index;

  if (i != -1) {
    slot = &m_slots[i];
    startX = 0x200; // the screen's width without a view yet
    x = m_nextX;
    if (m_view) {
      startX = m_view->w;
    }
    index = gHudTextObjects.Add(text, -1);
    if (index != -1) {
      item = &gHudTextObjects.m_items[index];
      item->m_x = startX;
      item->m_y = 0;
      item->m_colour = col;
      item->m_life = number;
      item->m_slot = index;
      item->m_font = font;
      item->m_align = align;
      item->m_mask = mask;
      slot->m_item = item;
      number = m_serial++;
      slot->m_number = number;
      slot->m_x = x;
      slot->m_state = HudFeedSlot::STATE_IN;
      slot->m_life = life;
      slot->m_rect.h = 0;
      slot->m_rect.w = 0;
      slot->m_rect.y = 0;
      slot->m_rect.x = 0;
      slot->m_next = 0;
      slot->m_prev = m_last;
      if (m_last) {
        m_last->m_next = slot;
      }
      m_last = slot;
      if (!m_first) {
        m_first = slot;
      }
      last = m_last;
      if (duration < 0) {
        duration = 0;
      }
      slot->m_item->MoveTo(x, slot->m_item->m_y, 0, (short)duration);
      last->m_rect.w = ((Font *)Vrm::s_table[last->m_item->m_font])
                           ->TextWidth(last->m_item->m_text);
      m_nextX = 0;
      if (last) {
        m_nextX = last->m_x + last->m_rect.w + HUD_FEED_TEXT_GAP;
      }
    }
  }
  return number;
}

/* A slot released and taken out of the list. */
void HudFeed::Remove(HudFeedSlot *slot) {
  if (slot->m_state) {
    slot->m_state = HudFeedSlot::STATE_FREE;
    slot->m_item->Release();
    if (slot->m_prev) {
      slot->m_prev->m_next = slot->m_next;
    }
    if (slot->m_next) {
      slot->m_next->m_prev = slot->m_prev;
    }
    if (!slot->m_prev) {
      m_first = slot->m_next;
    }
    if (!slot->m_next) {
      m_last = slot->m_prev;
    }
  }
}

/* Every slot released. */
void HudFeed::Clear() {
  int i;
  int count = m_count;
  HudFeedSlot *slot;

  if (count > 0) {
    slot = m_slots;
    i = 0;
    do {
      if (slot->m_item) {
        slot->m_item->Release();
      }
      slot->m_state = HudFeedSlot::STATE_FREE;
      i++;
      slot++;
    } while (i < count);
  }
  m_first = 0;
  m_last = 0;
  m_nextX = 0;
}

/* The first free slot, or -1. */
int HudFeed::FirstFree() {
  int i;
  int count = m_count;
  HudFeedSlot *slot;

  if (count > 0) {
    slot = m_slots;
    i = 0;
    do {
      if (!slot->m_state) {
        return i;
      }
      i++;
      slot++;
    } while (i < count);
  }
  return -1;
}

/* The first of n texts not in use (their virtual function 6), or -1. */
int HudText::FirstUnused(HudText *texts, int count) {
  int index = -1;
  int i = 0;
  int left = count;
  HudText *text = texts;

  if (left > 0) {
    while (text->IsUsed()) {
      i++;
      text++;
      if (--left == 0) {
        goto done;
      }
    }
    index = i;
  }
done:
  return index;
}

/* The HUD's file's .sbss (0x800CB478; docs/data_map.md, ".bss"): the file is
 * built with -fconserve-space (the Makefile), so each is a common symbol, the
 * texts and the sprites built by GCC's static initializer under their sentries
 * (__sngHudTextObjects, __sngHudSprites) and the texts destroyed by its
 * finalizer; psylink allocated them in the order of their names
 * (maspsx_plus.py, "Commons"): gHudVisibleList, gHudTextObjects, the sprites'
 * sentry, gHudSprites, the texts' sentry, the objects on 8. */
HudList *gHudVisibleList; // the items shown
HudTextPool gHudTextObjects;
HudSprite gHudSprites[HUD_SPRITES];
