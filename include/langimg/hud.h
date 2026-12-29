#ifndef LANGIMG_HUD_H
#define LANGIMG_HUD_H

// The HUD's texts and sprites (chunks 44-45): an item drawn on a screen, at a
// place given in pixels or as a fraction of the screen's size, moved there
// over a number of frames; texts (their strings kept in a shared buffer,
// gHudTexts) and sprites on it. The list of the items shown (gHud, made by
// chunk_71), and the feeds: a row of texts per player that slide in, stay a
// while and slide out, the ones behind moving up, over a dark box. The class
// names are placeholders. The items have vtables (gHudItemVtable,
// gHudTextVtable, gHudSpriteVtable) but no C++ virtual functions: the vtable
// pointer is at 0x0C, among the fields, where GCC can't put it (after a
// class's fields), so it's a field the constructors set and the Virtual
// calls read.

#include "common.h"
#include "langimg/screen.h"
#include "langimg/vtable.h"

// An item (0x48 bytes, gHudItemVtable)
struct HudItem {
  u8 m_kind;   // 1 a text, 2 a sprite
  u8 m_01;     // no use as a field (only its place in the struct)
  u8 m_screen; // 0x02: the screen it's drawn on
  s8 m_id;     // 0x03: the caller's, to find it again
  int m_life; // 0x04: how long it's shown (0: until removed; -1: removed at the
              // next update)
  int m_added;   // 0x08: when it was added
  VtEntry *m_vt; // 0x0C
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

  // Its methods, by vtable entry where they're one (no virtuals: see above)
  HudItem();             // the vtable, Reset
  void Reset();          // 1
  void Place(Screen *s); // 7: its place on the screen
  void MoveTo(int x, int y, int t,
              short d); // to (x, y) from t frames on, over d
  void Added();         // 4
  void Update(int now); // 2: the move
  int Draw(int a);      // 3: placed, if shown
  void Release();       // 5
  int IsUsed();         // 6

  // The calls through m_vt: entry 1 resets it, 2 updates it (the time), 3
  // draws it (the screen), 4 is called when it's added, 5 releases it, 6 says
  // whether it's in use, 7 places it on a screen; a text's 8 draws it (the
  // screen, and where its rectangle goes). The result's type changes the
  // registers even when it's ignored: each caller uses the one that matched.
  int Virtual(int i) { return m_vt[i].m_func((char *)this + m_vt[i].m_delta); }
  int Virtual(int i, int a) {
    return ((int (*)(void *, int))m_vt[i].m_func)(
        (char *)this + m_vt[i].m_delta, a);
  }
  int Virtual(int i, int a, int b) {
    return ((int (*)(void *, int, int))m_vt[i].m_func)(
        (char *)this + m_vt[i].m_delta, a, b);
  }
  void VirtualVoid(int i) {
    ((void (*)(void *))m_vt[i].m_func)((char *)this + m_vt[i].m_delta);
  }
  void VirtualVoid(int i, int a) {
    ((void (*)(void *, int))m_vt[i].m_func)((char *)this + m_vt[i].m_delta, a);
  }
  // By entry (after the calls above: GCC 2 inlines a call to an inline only
  // after that one's body)
  void VirtualReset() { VirtualVoid(1); }
  void VirtualUpdate(int now) { VirtualVoid(2, now); }
  void VirtualAdded() { VirtualVoid(4); }
  void VirtualRelease() { VirtualVoid(5); }
  int VirtualIsUsed() { return Virtual(6); }
  int VirtualDrawAt(int a, short *h) { return Virtual(8, a, (int)h); }
};

// A text (0x50 bytes, gHudTextVtable)
struct HudText : HudItem {
  short m_slot; // 0x48: its string's index in gHudTexts, or -1
  short m_font; // 0x4A: its font (gVrmTable's index)
  int m_text;   // 0x4C: its string, in gHudTexts' buffer

  HudText(); // HudItem's, the vtable, Reset
  void Reset();
  int DrawAt(int a, short *h); // 8
  void Draw(int a);
  void Release();
  int IsUsed();
};

// A sprite (0x4C bytes, gHudSpriteVtable)
struct HudSprite : HudItem {
  int m_image; // 0x48: gVrmTable's index, or -1

  HudSprite(); // HudItem's, the vtable, Reset
  void Reset();
  int Draw(int a);
  int IsUsed();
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
  void Draw(int a);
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
extern VtEntry gHudItemVtable[], gHudTextVtable[], gHudSpriteVtable[];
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

// The first of n texts not in use (their vtable entry 6), or -1
int HudTextFirstUnused(HudText *o, int n);

void HudStaticInit(void);
void HudStaticFini(void);

#ifdef __cplusplus
}
#endif

#endif
