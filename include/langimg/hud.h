#ifndef LANGIMG_HUD_H
#define LANGIMG_HUD_H

// The HUD's texts and sprites (chunks 44-45): an item drawn on a screen, at a
// place given in pixels or as a fraction of the screen's size, moved there
// over a time; texts (their strings kept in a shared buffer,
// gHudTextObjects) and sprites on it. The list of the items shown
// (gHudVisibleList, made by chunk_71), and the feeds: a row of texts per player
// that slide in, stay a while and slide out, the ones behind moving up, over a
// dark box. The class names are placeholders.

#include "common.h"
#include "langimg/screen.h"

// What the list keeps of an item (12 bytes): its kind, screen, id and times,
// and the items' virtual functions. It declares them, so the items' vtable
// pointer follows its 12 bytes (0x0C) and HudItem's fields follow that. All
// pure: GCC writes no vtable of its own and no store of one.
class HudObject {
public:
  enum { KIND_TEXT = 1, KIND_SPRITE };

  u8 m_kind;     // KIND_*
  u8 m_unused01; // nothing reads or writes it as a field
  u8 m_screen;   // 0x02: the screen it's drawn on
  s8 m_id;       // 0x03: the caller's, to find it again
  int m_life; // 0x04: how long it's shown (0: until removed; -1: removed at the
              // next update)
  int m_added; // 0x08: when it was added

  virtual void Reset() = 0;
  virtual void Update(int now) = 0;  // the move, at time now
  virtual int Draw(Screen *s) = 0;   // placed and drawn, if shown
  virtual void Added() = 0;          // when it's put in the list
  virtual void Release() = 0;        // when it's taken out
  virtual int IsUsed() = 0;          // in use (drawn by the list)
  virtual void Place(Screen *s) = 0; // its place on the screen
};

// An item's place within it is in pixels, else a fraction of the screen
#define HUD_PIXELS_MAX 0x1FF
#define HUD_LIST_MAX_ITEMS 16 // HudList's places at most
#define HUD_FEED_MAX_SLOTS 16 // a HudFeed's
#define HUD_FEED_TEXT_GAP 10  // pixels between a feed's texts
#define HUD_SPRITES 4         // gHudSprites

// An item (0x48 bytes)
class HudItem : public HudObject {
public:
  // 0x10: its place (within HUD_PIXELS_MAX: pixels; else a fraction of the
  // screen's size, << 12)
  int m_x, m_y;
  int m_fromX,
      m_fromY; // 0x18: a move's start and end, shifted left by m_moveShift
  int m_toX, m_toY;
  int m_moveStart, m_moveEnd; // 0x28: a move's start and end times (ms)
  int m_moveShift;            // 0x30
  short m_sx, m_sy;           // 0x34: its place on the screen
  int m_colour;               // 0x38
  int m_align; // 0x3C: a text's Font::s_flags (Font::ANCHOR_*), an image's
               // VrmTexture::Draw align (VrmTexture::ALIGN_*, the same bits)
  short m_drawMode; // 0x40: the drawing mode (a text's Font::s_mode, a sprite's
                    // gSpriteMode)
  short m_drawLevel; // and its level (Font::s_grey, gSpriteLevel)
  int m_mask; // 0x44: shown while the module running has one of these bits (its
              // m_flags)

  HudItem(); // Reset
  // To (x, y) from delay on, over duration (ms, gTimer.m_runTime)
  void MoveTo(int x, int y, int delay, short duration);
  virtual void Reset();
  virtual void Place(Screen *s);
  virtual void Added();
  virtual void Update(int now);
  virtual int Draw(Screen *s);
  virtual void Release(); // Reset, virtually
  virtual int IsUsed() { return 1; }
};

// A text (0x50 bytes)
class HudText : public HudItem {
public:
  short m_slot; // 0x48: its string's index in gHudTextObjects, or -1
  short m_font; // 0x4A: its font (Vrm::s_table's index)
  char *m_text; // 0x4C: its string, in gHudTextObjects' buffer

  HudText(); // HudItem's, Reset
  virtual void Reset();
  // Drawn with its font, rect given its rectangle; 0 without a font
  virtual int DrawAt(Screen *s, RECT *rect);
  virtual int Draw(Screen *s); // DrawAt, virtually, without a rectangle
  virtual void Release();      // its string out of gHudTextObjects
  virtual int IsUsed() { return m_text != 0; }

  static int FirstUnused(HudText *texts, int count); // or -1
};

// A sprite (0x4C bytes)
class HudSprite : public HudItem {
public:
  int m_image; // 0x48: Vrm::s_table's index, or -1

  HudSprite(); // HudItem's, Reset
  virtual void Reset();
  virtual int Draw(Screen *s); // released when it can't be
  virtual int IsUsed() { return m_image != -1; }
};

// The texts' strings (gHudTextObjects): its texts, and a buffer the strings are
// copied into
struct HudTextPool {
  short m_count; // texts
  short m_size;  // the buffer's size
  HudText *m_items;
  char *m_buf;
  char *m_end; // the buffer's free space

  HudTextPool();
  ~HudTextPool(); // Free
  void Free();
  void Alloc(int n, short size);
  int Add(const char *text, int len); // a text's index, or -1
  void Remove(int index);
};

// The list of the items shown (gHudVisibleList, up to HUD_LIST_MAX_ITEMS)
struct HudList {
  HudItem **m_items;
  int m_count;
  int m_free; // the first free place, or -1

  HudList();
  void Alloc(int n);
  int Add(int screen, HudItem *item, short id);
  HudText *AddText(int screen, const char *text, int x, int y, int col,
                   short id);
  void Remove(int i);
  void RemoveId(int id);
  int HasId(int id);
  void Clear();
  int FirstFree();
  void Update(int force);
  void Draw(int screen);
};

// A feed's place (0x24 bytes)
struct HudFeedSlot {
  enum {
    STATE_FREE,
    STATE_IN, // sliding in
    STATE_SHOWN,
    STATE_OUT // sliding out
  };

  HudText *m_item;
  int m_state; // STATE_*
  int m_x;     // where it goes
  RECT m_rect; // its rectangle, as the text's drawing gives it
  int m_number;
  int m_life; // how long it's shown
  HudFeedSlot *m_prev;
  HudFeedSlot *m_next;

  HudFeedSlot();
  void Draw(Screen *s); // its text, its rectangle kept
};

// A feed: a player's row of texts (0x20 bytes)
struct HudFeed {
  int m_count;          // places
  int m_screen;         // the player's
  int m_serial;         // the next text's number
  int m_nextX;          // where the next one goes
  Screen *m_view;       // the screen, looked up when it's drawn
  HudFeedSlot *m_slots; // 0x14
  HudFeedSlot *m_first; // 0x18: in their order
  HudFeedSlot *m_last;  // 0x1C

  HudFeed();
  ~HudFeed(); // Free
  void Free();
  void Alloc(int n);
  void SetScreen(int screen);
  void Draw();
  void SlotIn(HudFeedSlot *s, int now);
  void SlotShown(HudFeedSlot *s, int now);
  void SlotOut(HudFeedSlot *s, int now);
  void Update();
  int Add(const char *text, int life, int font, int col, int align,
          int duration, int mask);
  void Remove(HudFeedSlot *s);
  void Clear();
  int FirstFree();
};

extern HudList *gHudVisibleList;
extern HudTextPool gHudTextObjects;
extern HudSprite gHudSprites[HUD_SPRITES];

#endif
