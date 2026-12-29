#ifndef LANGIMG_HUD_H
#define LANGIMG_HUD_H

// The HUD's texts and sprites (chunks 44-45): an item drawn on a screen, at a
// place given in pixels or as a fraction of the screen's size, moved there
// over a number of frames; texts (their strings kept in a shared buffer,
// gHudTexts) and sprites on it. The list of the items shown (gHud, made by
// chunk_71), and the feeds: a row of texts per player that slide in, stay a
// while and slide out, the ones behind moving up, over a dark box. The class
// names are placeholders.

#include "common.h"
#include "langimg/screen.h"

// What the list keeps of an item (12 bytes): its kind, screen, id and times,
// and the items' virtual functions. It declares them, so the items' vtable
// pointer follows its 12 bytes (0x0C) and HudItem's fields follow that. All
// pure: GCC writes no vtable of its own and no store of one.
class HudObject {
public:
  u8 m_kind;   // 1 a text, 2 a sprite
  u8 m_01;     // no use as a field (only its place in the struct)
  u8 m_screen; // 0x02: the screen it's drawn on
  s8 m_id;     // 0x03: the caller's, to find it again
  int m_life; // 0x04: how long it's shown (0: until removed; -1: removed at the
              // next update)
  int m_added; // 0x08: when it was added

  virtual void Reset() = 0;
  virtual void Update(int now) = 0;  // the move, at frame now
  virtual int Draw(Screen *s) = 0;   // placed and drawn, if shown
  virtual void Added() = 0;          // when it's put in the list
  virtual void Release() = 0;        // when it's taken out
  virtual int IsUsed() = 0;          // in use (drawn by the list)
  virtual void Place(Screen *s) = 0; // its place on the screen
};

// An item (0x48 bytes)
class HudItem : public HudObject {
public:
  // 0x10: its place (within 0x1FF: pixels; else a fraction of the screen's
  // size, << 12)
  int m_x, m_y;
  int m_fromX,
      m_fromY; // 0x18: a move's start and end, shifted left by m_moveShift
  int m_toX, m_toY;
  int m_moveStart, m_moveEnd; // 0x28: a move's first and last frames
  int m_moveShift;            // 0x30
  short m_sx, m_sy;           // 0x34: its place on the screen
  int m_colour;               // 0x38
  int m_align;                // 0x3C
  short m_drawMode;  // 0x40: the drawing mode (a text's gFontMode, a sprite's
                     // gSpriteMode)
  short m_drawLevel; // and its level (gFontGrey, gSpriteLevel)
  int m_mask; // 0x44: shown while the module running has one of these bits (its
              // m_04)

  HudItem(); // Reset
  void MoveTo(int x, int y, int t,
              short d); // to (x, y) from t frames on, over d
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
  short m_slot; // 0x48: its string's index in gHudTexts, or -1
  short m_font; // 0x4A: its font (gVrmTable's index)
  int m_text;   // 0x4C: its string, in gHudTexts' buffer

  HudText(); // HudItem's, Reset
  virtual void Reset();
  // Drawn with its font, h given its rectangle; 0 without a font
  virtual int DrawAt(Screen *s, short *h);
  virtual int Draw(Screen *s); // DrawAt, virtually, without a rectangle
  virtual void Release();      // its string out of gHudTexts
  virtual int IsUsed() { return m_text != 0; }

  static int FirstUnused(HudText *o, int n); // of n texts, or -1
};

// A sprite (0x4C bytes)
class HudSprite : public HudItem {
public:
  int m_image; // 0x48: gVrmTable's index, or -1

  HudSprite(); // HudItem's, Reset
  virtual void Reset();
  virtual int Draw(Screen *s); // released when it can't be
  virtual int IsUsed() { return m_image != -1; }
};

// The texts' strings (gHudTexts): its texts, and a buffer the strings are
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
  int Add(char *t, int len); // a text's index, or -1
  void Remove(int k);
};

// The list of the items shown (gHud, up to 16)
struct HudList {
  HudItem **m_items;
  int m_count;
  int m_free; // the first free place, or -1

  HudList();
  void Alloc(int n);
  int Add(int screen, HudItem *s, short id);
  HudText *AddText(int screen, char *t, int x, int y, int col, short id);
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
  HudText *m_item;
  int m_state; // 0 free, 1 sliding in, 2 shown, 3 sliding out
  int m_x;     // where it goes
  // its rectangle, as the text's drawing gives it (m_10 its width)
  short m_0C, m_0E, m_10, m_12;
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
  int Add(char *text, int life, int font, int col, int align, int d, int mask);
  void Remove(HudFeedSlot *s);
  void Clear();
  int FirstFree();
};

#ifdef __cplusplus
extern "C" {
#endif
extern HudList *gHud;
extern HudTextPool gHudTexts;
// gHudTexts declared small (an int), so its address is one la (chunks 44, 45)
extern int gHudTextsSmall asm("gHudTexts");
extern HudText *gHudTextItems; // gHudTexts' m_items, as chunks 44-45 read it
extern int gHudUsers;          // HudStaticInit's count of gHudTexts' users
extern int gHudSpriteUsers;    // and of gHudSprites'
extern HudSprite gHudSprites[4];
// gHudSprites declared small (an int), so its address is one la (chunk_45)
extern int gHudSpritesSmall asm("gHudSprites");

void HudStaticInit(void);
void HudStaticFini(void);

#ifdef __cplusplus
}
#endif

#endif
