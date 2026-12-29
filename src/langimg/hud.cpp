#include "langimg/hud.h"
#include "common.h"
#include "gte.h"
#include "langimg/bike.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/loading.h"
#include "langimg/motor.h"
#include "langimg/rumble.h"
#include "langimg/sprite.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: the HUD, its items, texts, sprites
 * and feed. One original file (docs/source_files.md): the old chunk_44c and
 * chunk_45 up to HudStaticInit, its static initializer, and the items' IsUsed
 * after it (inlines only the vtables name, written at the end of the file). Its
 * data is the items' vtables, its .sbss gHud to gHudUsers.
 * (docs/matching/issue-45-langimg-chunk44.md) */

HudItem::HudItem() {
  m_vt = gHudItemVtable;
  Reset();
}

void HudItem::Reset() {
  m_kind = 1;
  m_colour = 0xFFFF;
  m_align = 0;
  m_drawMode = 8;
  m_drawLevel = 0;
  m_mask = -1;
  m_moveStart = 0;
  m_moveEnd = 0;
}

/* The item's place on the screen: its own in pixels, or a fraction of the
 * screen's inner size, from its inner corner. */
void HudItem::Place(Screen *x) {
  int a = m_x;
  int b = m_y;
  int sa = x->m_innerW;
  int sb = x->m_innerH;
  int ob = x->m_top;
  int oa = x->m_left;

  if ((u32)(a + 0x1FF) >= 0x3FF) {
    a = ((a >> 12) * sa) >> 12;
  }
  {
    int c; // the second in a variable of its own (scaled in place, b's copy is
           // missing)

    if ((u32)(b + 0x1FF) >= 0x3FF) {
      c = ((b >> 12) * sb) >> 12;
    } else {
      c = b;
    }

    a += oa;
    c += ob;
    m_sx = a;
    m_sy = c;
  }
}

/* A move from the position to (x, y) set up over d frames from frame t: both
 * ends shifted left as far as the larger distance's leading zeros allow
 * (GTE_LZC). One variable for both distances (a global pseudo: x's distance and
 * the 30 then share $v0) and a count of each branch's own (local to its block,
 * $v1). */
void HudItem::MoveTo(int x, int y, int t, short d) {
  int sx = 0;
  int sy = 0;
  int ox = m_x;
  int oy = m_y;
  int dd;
  int s;

  m_moveStart = gTimerRunTime + t;
  m_moveEnd = m_moveStart + d;
  if (x != ox) {
    int lz;

    dd = x - ox;
    GTE_LZC(lz, dd);
    sx = 30 - lz;
  }
  dd = y - oy;
  if (y != oy) {
    int lz;

    GTE_LZC(lz, dd);
    sy = 30 - lz;
  }
  s = sy;
  if (s < sx) {
    s = sx;
  }
  m_fromX = ox << s;
  m_fromY = oy << s;
  m_toX = x << s;
  m_toY = y << s;
  m_moveShift = s;
}

void HudItem::Added() {}

/* The move set up by HudItem::MoveTo at frame now: the position between its
 * ends, or the end once it's past (the move then over). */
void HudItem::Update(int now) {
  int last = m_moveEnd;
  int first = m_moveStart;
  int s = m_moveShift;
  int x0 = m_fromX;
  int x1 = m_toX;
  int y0 = m_fromY;
  int y1 = m_toY;
  int f;

  if (first < last && now >= first) {
    if (last < now) {
      m_x = x1 >> s;
      m_y = y1 >> s;
      m_moveStart = 0;
      m_moveEnd = 0;
      return;
    }
    f = ((now - first) << 16) / (last - first);
    m_x = (x0 >> s) + MULSHIFT(x1 - x0, f, s + 16);
    m_y = (y0 >> s) + MULSHIFT(y1 - y0, f, s + 16);
  }
}

// A virtual function: its argument passed on to the vtable's entry 7 untouched
int HudItem::Draw(int a) {
  if (m_mask & gModuleAdding->m_frames) {
    m_colour &= 0xFFFFFF;
    ((void (*)(void *, int))m_vt[7].m_func)((char *)this + m_vt[7].m_delta, a);
    return 1;
  }
  return 0;
}

void HudItem::Release() { HUD_VCALLV(this, 1); }

HudText::HudText() {
  m_vt = gHudTextVtable;
  Reset();
}

void HudText::Reset() {
  HudItem::Reset();
  m_kind = 1;
  m_font = 0x12;
  m_text = 0;
  m_slot = -1;
}

/* A text drawn: its colour and its mode set when they changed, then its text
 * with the font picked by the value at 0x4A; 0 without a font. */
int HudText::DrawAt(int a, short *h) {
  int r = 0;
  int font = (int)gVrmTable[m_font];

  if (font) {
    r = 1;
    if (HudItem::Draw(a)) {
      gFontFlags = m_align;
      if (m_colour != gFontColour) {
        gFontColour = m_colour;
        FontSetColour();
      }
      if (gFontMode != (u16)m_drawMode || gFontGrey != (u16)m_drawLevel) {
        gFontMode = m_drawMode;
        gFontGrey = m_drawLevel;
        FontSetColour();
      }
      FontDraw((Font *)font, (char *)m_text, m_sx, m_sy, h);
    }
  }
  return r;
}

void HudText::Draw(int a) { HUD_VCALL2(this, 8, a, 0); }

void HudText::Release() {
  ((HudTextPool *)&gHudTextsSmall)->Remove(m_slot);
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
    __builtin_vec_delete(m_items);
    m_items = 0;
  }
  if (m_buf) {
    __builtin_vec_delete(m_buf);
    m_buf = 0;
  }
  m_end = 0;
}

void HudTextPool::Alloc(int n, short m) {
  HudText *a;
  short k = n;

  m_count = n;
  m_size = m;
  a = new HudText[k];
  m_items = a;
  m_end = m_buf = (char *)__builtin_vec_new(m_size);
}

/* A text kept for the first text whose virtual function 6 returns 0: copied
 * into the buffer's free space when it fits; the text's index, or -1. */
int HudTextPool::Add(char *t, int len) {
  int r = -1;

  if (t && m_buf) {
    r = HudTextFirstUnused(m_items, m_count);
    if (len == -1) {
      len = strlen(t);
    }
    if (r != -1 && len < (int)(m_buf + m_size - m_end)) {
      ((HudText *)((r * 5 << 4) + (u8 *)m_items))->m_text = (int)m_end;
      strcpy(m_end, t);
      m_end += len + 1;
    }
  }
  return r;
}

/* A text's string taken out of the buffer: the strings after it moved down over
 * it and their texts' pointers moved with them. */
void HudTextPool::Remove(int k) {
  if (k >= 0 && k < m_count) {
    HudText *s = &m_items[k];
    int n = 0;

    if (s->m_text) {
      int i;
      HudText *e;
      char *d, *f;

      n = strlen((char *)s->m_text) + 1;
      for (i = 0, e = m_items; i < m_count; i++, e++) {
        if (i != k && (u32)s->m_text < (u32)e->m_text) {
          e->m_text -= n;
        }
      }
      for (d = (char *)s->m_text, f = d + n; d < m_end; d++, f++) {
        *d = *f;
      }
    }
    s->m_text = 0;
    s->m_slot = -1;
    m_end -= n;
  }
}

HudSprite::HudSprite() {
  m_vt = gHudSpriteVtable;
  Reset();
}

void HudSprite::Reset() {
  HudItem::Reset();
  m_kind = 2;
  m_image = -1;
}

int HudSprite::Draw(int a) {
  int r = 0;

  if (HudItem::Draw(a)) {
    gSpriteMode = m_drawMode;
    gSpriteLevel = m_drawLevel;
    gSpriteColour = m_colour;
    r = SpriteDraw((VrmTexture *)gVrmTable[m_image], m_align, m_sx, m_sy);
    if (!r) {
      HUD_VCALLV(this, 5);
    }
  }
  return r;
}

HudList::HudList() {
  m_items = 0;
  m_count = 0;
  m_free = -1;
}

void HudList::Alloc(int n) {
  if (n > 0) {
    if (n > 16) {
      n = 16;
    }
    m_items = (HudItem **)__builtin_vec_new(n * 4);
    m_count = n;
    memset(m_items, 0, n * 4);
    HudList::Clear();
    m_free = HudList::FirstFree();
  }
}

/* s put in the first free place, with its kind and id; its index, or -1. */
int HudList::Add(int a, HudItem *s, short b) {
  int r = -1;

  if (m_free != -1 && s) {
    r = m_free;
    m_items[r] = s;
    s->m_added = gTimerRunTime;
    s->m_screen = a;
    s->m_id = b;
    HUD_VCALLV(s, 4);
    m_free = HudList::FirstFree();
  }
  return r;
}

/* A text shown: its string kept in gHudTexts' buffer, the text added to the
 * list, given its position and colour; 0 when either is full. */
HudText *HudList::AddText(int a, char *t, int x, int y, int col, short h) {
  HudText *s = 0;
  int r = -1;

  if (t) {
    int k = ((HudTextPool *)&gHudTextsSmall)->Add(t, -1);

    if (k != -1) {
      s = (HudText *)((k * 5 << 4) + (u8 *)gHudTextItems);
      r = HudList::Add(a, s, h);
      if (r != -1) {
        s->m_x = x;
        s->m_y = y;
        s->m_colour = col;
        s->m_life = -1;
        s->m_slot = k;
      } else {
        ((HudTextPool *)&gHudTextsSmall)->Remove(k);
      }
    }
  }
  if (r == -1) {
    s = 0;
  }
  return s;
}

/* The item at i released and its place freed. */
void HudList::Remove(int i) {
  if (i >= 0 && i < m_count) {
    HudItem *s = m_items[i];

    if (s) {
      HUD_VCALLV(s, 5);
    }
    m_items[i] = 0;
    m_free = i;
  }
}

/* The items with this id removed. */
void HudList::RemoveId(int id) {
  int i = m_count - 1;
  HudItem **p = &m_items[i];

  if (i > 0) {
    do {
      if (*p && (*p)->m_id == id) {
        HudList::Remove(i);
      }
      p--;
    } while (--i >= 0);
  }
}

/* An item with this id in the list. */
int HudList::HasId(int id) {
  int i = m_count - 1;
  HudItem **p = &m_items[i];

  if (i > 0) {
    do {
      if (*p && (*p)->m_id == id) {
        return 1;
      }
      p--;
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
  int r = -1;

  if (m_items) {
    int n = m_count;
    int i = 0;
    HudItem **p = m_items;

    if (n > 0) {
      if (!*p++) {
        r = 0;
        goto done;
      }
      do {
        if (--n == 0) {
          goto done;
        }
        i++;
      } while (*p++);
      r = i;
    }
  }
done:
  return r;
}

/* Each item from the last: removed when forced, or when its time is up (-1
 * always, 0 never), else its virtual function 2 called with the time. */
void HudList::Update(int force) {
  if (m_items) {
    int now = gTimerRunTime;
    int i = m_count - 1;
    HudItem **p = &m_items[i];

    do {
      HudItem *o = *p;

      if (o) {
        int t = o->m_life;

        if (force || (t != 0 && (t == -1 || o->m_added + t < now))) {
          HudList::Remove(i);
        } else {
          ((void (*)(void *, int))o->m_vt[2].m_func)(
              (char *)o + o->m_vt[2].m_delta, now);
        }
      }
      p--;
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
    HudItem **p = m_items;
    int n = m_count - 1;

    do {
      HudItem *o = *p;

      if (o && o->m_vt[6].m_func((char *)o + o->m_vt[6].m_delta) &&
          (s8)o->m_screen == id) {
        void *v;

        if (!set) {
          GteSetViewMatrix(0, 0x80000);
          set = 1;
        }
        if (cam != id) {
          v = gDisplay->SelectScreen(id);
        } else {
          v = gScreen;
        }
        ((int (*)(void *, void *))o->m_vt[3].m_func)(
            (char *)o + o->m_vt[3].m_delta, v);
      }
      p++;
    } while (--n);
  }
}

HudFeedSlot::HudFeedSlot() {
  m_item = 0;
  m_state = 0;
  m_number = -1;
  m_prev = 0;
  m_next = 0;
  m_life = 0;
}

void HudFeedSlot::Draw(int a) { HUD_VCALL2(m_item, 8, a, (int)&m_0C); }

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
    __builtin_vec_delete(m_slots);
    m_slots = 0;
  }
}

void HudFeed::Alloc(int n) {
  HudFeedSlot *a;

  if (n > 16) {
    n = 16;
  }
  m_count = n;
  a = new HudFeedSlot[n];
  m_slots = a;
}

void HudFeed::SetScreen(int a) {
  m_screen = a;
  m_view = 0;
}

/* A feed drawn: its player's screen looked up once, each of its texts drawn on
 * it (one shown only when its mask is on), then a dark box over the view's area
 * (gouraud, semi-transparent) and its mode. */
void HudFeed::Draw() {
  HudFeedSlot *e = m_first;

  if (e) {
    int h = (int)gDisplay->SelectScreen(m_screen);
    RECT r;
    u32 *p;
    u32 grey;
    u32 *q;

    if (!m_view) {
      m_view = (Screen *)h;
    }
    do {
      int k = e->m_state;

      if (k) {
        if (k != 2 || (e->m_item->m_mask & gModuleAdding->m_frames)) {
          e->Draw(h);
        }
      }
      e = e->m_next;
    } while (e);
    ((Screen *)h)->GetRect(&r);
    r.h += r.y;
    r.w = m_last->m_0C + m_last->m_10;
    p = (u32 *)gPacketNext;
    grey = 0x808080; // in a variable: loaded before the code word
    p[0] = 0x08000000;
    p[1] = 0x3A808080;
    p[3] = 0;
    p[5] = grey;
    p[7] = 0;
    p[2] = (u16)r.x | (r.y << 16);
    p[4] = (u16)r.w | (r.y << 16);
    p[6] = (u16)r.x | (r.h << 16);
    p[8] = (u16)r.w | (r.h << 16);
    ADD_PRIM_E(gOt + 1, gPacketNext);
    // The mode packet through a pointer of its own, copied from the reloaded
    // global
    q = (u32 *)gPacketNext;
    q[9] = 0x01000000;
    q += 9;
    q[1] = 0xE1000240;
    gPacketNext = (u8 *)q;
    ADD_PRIM_E(gOt + 1, q);
    // In a do { } while (0): the pointer then takes $v0 (19 off without)
    do {
      q += 2;
    } while (0);
    gPacketNext = (u8 *)q;
  }
}

void HudFeed::SlotIn(HudFeedSlot *r, int a) {
  HUD_VCALL1(r->m_item, 2, a);
  if (r->m_item->m_moveEnd == r->m_item->m_moveStart) {
    r->m_item->m_added = a;
    r->m_item->m_life = r->m_life;
    r->m_state = 2;
  }
}

/* The file's data: the items' vtables (0x800C769C-0x800C7764), written at its
 * end. */
// Their entries, the methods by their symbols (a table can't take a method's
// address as a function)
void ItemResetVt45(HudItem *o) asm("Reset__7HudItem");
void ItemUpdateVt45(HudItem *o, int now) asm("Update__7HudItemi");
int ItemDrawVt45(HudItem *o, int a) asm("Draw__7HudItemi");
void ItemAddedVt45(HudItem *o) asm("Added__7HudItem");
void ItemReleaseVt45(HudItem *o) asm("Release__7HudItem");
int ItemIsUsedVt45(HudItem *o) asm("IsUsed__7HudItem");
void ItemPlaceVt45(HudItem *o, Screen *s) asm("Place__7HudItemP6Screen");
void TextResetVt45(HudText *o) asm("Reset__7HudText");
void TextDrawVt45(HudText *o, int a) asm("Draw__7HudTexti");
void TextReleaseVt45(HudText *o) asm("Release__7HudText");
int TextIsUsedVt45(HudText *o) asm("IsUsed__7HudText");
int TextDrawAtVt45(HudText *o, int a, short *h) asm("DrawAt__7HudTextiPs");
void SpriteResetVt45(HudSprite *o) asm("Reset__9HudSprite");
int SpriteDrawVt45(HudSprite *o, int a) asm("Draw__9HudSpritei");
int SpriteIsUsedVt45(HudSprite *o) asm("IsUsed__9HudSprite");
extern "C" {
VtEntry gHudSpriteVtable_def[8] __asm__("gHudSpriteVtable") = {
    VT_NONE,
    VT_FUNC(SpriteResetVt45),
    VT_FUNC(ItemUpdateVt45),
    VT_FUNC(SpriteDrawVt45),
    VT_FUNC(ItemAddedVt45),
    VT_FUNC(ItemReleaseVt45),
    VT_FUNC(SpriteIsUsedVt45),
    VT_FUNC(ItemPlaceVt45),
};
VtEntry gHudTextVtable_def[9] __asm__("gHudTextVtable") = {
    VT_NONE,
    VT_FUNC(TextResetVt45),
    VT_FUNC(ItemUpdateVt45),
    VT_FUNC(TextDrawVt45),
    VT_FUNC(ItemAddedVt45),
    VT_FUNC(TextReleaseVt45),
    VT_FUNC(TextIsUsedVt45),
    VT_FUNC(ItemPlaceVt45),
    VT_FUNC(TextDrawAtVt45),
};
VtEntry gHudItemVtable_def[8] __asm__("gHudItemVtable") = {
    VT_NONE,
    VT_FUNC(ItemResetVt45),
    VT_FUNC(ItemUpdateVt45),
    VT_FUNC(ItemDrawVt45),
    VT_FUNC(ItemAddedVt45),
    VT_FUNC(ItemReleaseVt45),
    VT_FUNC(ItemIsUsedVt45),
    VT_FUNC(ItemPlaceVt45),
};
}

/* Was chunk_45: the HUD's feed and its static initializer
 * (docs/matching/issue-46-langimg-chunk45.md) */

/* A shown text past its time: it slides down and out, the ones after it move up
 * into its place. */
void HudFeed::SlotShown(HudFeedSlot *s, int x) {
  HudText *v;
  HudFeedSlot *p;

  HUD_VCALLV1(s->m_item, 2, x);
  v = s->m_item;
  if (v->m_added + v->m_life < x) {
    s->m_state = 3;
    v->MoveTo(v->m_x, v->m_y + 30, 0, 150);
    for (p = s->m_next; p; p = p->m_next) {
      if ((u32)(p->m_state - 1) < 2) {
        HudText *w = p->m_item;

        p->m_x = p->m_x - (10 + s->m_10);
        p->m_item->MoveTo(p->m_x, w->m_y, 0, 90);
      }
    }
    if (s == m_last && s == m_first) {
      m_nextX = 0;
    } else {
      m_nextX = m_nextX - (10 + s->m_10);
    }
  }
}

void HudFeed::SlotOut(HudFeedSlot *s, int a) {
  HUD_VCALLV1(s->m_item, 2, a);
  if (s->m_item->m_moveEnd == s->m_item->m_moveStart) {
    HudFeed::Remove(s);
  }
}

/* Each slot updated by its state. */
void HudFeed::Update() {
  int n = m_count;
  HudFeedSlot *p;
  int x;

  if (n > 0) {
    p = m_slots;
    x = gTimerRunTime;
    do {
      switch (p->m_state) {
      case 0: // free
        break;
      case 1:
        SlotIn(p, x);
        break;
      case 2:
        SlotShown(p, x);
        break;
      case 3:
        SlotOut(p, x);
        break;
      }
      p++;
    } while (--n);
  }
}

/* A text added at the end of the feed (its string kept in gHudTexts), sliding
 * in from the screen's right edge over d frames; its number, or -1. */
int HudFeed::Add(char *a, int b, int c, int d, int e, int f, int g) {
  int r = -1;
  int i = HudFeed::FirstFree();
  HudFeedSlot *s;
  HudFeedSlot *p;
  HudText *v;
  int len;
  int x;
  int k;

  if (i != -1) {
    s = &m_slots[i];
    len = 0x200;
    x = m_nextX;
    if (m_view) {
      len = m_view->w;
    }
    k = ((HudTextPool *)&gHudTextsSmall)->Add(a, -1);
    if (k != -1) {
      v = &gHudTextItems[k];
      v->m_x = len;
      v->m_y = 0;
      v->m_colour = d;
      v->m_life = r;
      v->m_slot = k;
      v->m_font = c;
      v->m_align = e;
      v->m_mask = g;
      s->m_item = v;
      r = m_serial++;
      s->m_number = r;
      s->m_x = x;
      s->m_state = 1;
      s->m_life = b;
      s->m_12 = 0;
      s->m_10 = 0;
      s->m_0E = 0;
      s->m_0C = 0;
      s->m_next = 0;
      s->m_prev = m_last;
      if (m_last) {
        m_last->m_next = s;
      }
      m_last = s;
      if (!m_first) {
        m_first = s;
      }
      p = m_last;
      if (f < 0) {
        f = 0;
      }
      s->m_item->MoveTo(x, s->m_item->m_y, 0, (short)f);
      p->m_10 = FontTextWidth((Font *)gVrmTable[p->m_item->m_font],
                              (char *)p->m_item->m_text);
      m_nextX = 0;
      if (p) {
        m_nextX = p->m_x + p->m_10 + 10;
      }
    }
  }
  return r;
}

/* A slot released and taken out of the list. */
void HudFeed::Remove(HudFeedSlot *s) {
  if (s->m_state) {
    s->m_state = 0;
    HUD_VCALLV(s->m_item, 5);
    if (s->m_prev) {
      s->m_prev->m_next = s->m_next;
    }
    if (s->m_next) {
      s->m_next->m_prev = s->m_prev;
    }
    if (!s->m_prev) {
      m_first = s->m_next;
    }
    if (!s->m_next) {
      m_last = s->m_prev;
    }
  }
}

/* Every slot released. */
void HudFeed::Clear() {
  int i;
  int n = m_count;
  HudFeedSlot *p;

  if (n > 0) {
    p = m_slots;
    i = 0;
    do {
      if (p->m_item) {
        HUD_VCALLV(p->m_item, 5);
      }
      p->m_state = 0;
      i++;
      p++;
    } while (i < n);
  }
  m_first = 0;
  m_last = 0;
  m_nextX = 0;
}

/* The first free slot, or -1. */
int HudFeed::FirstFree() {
  int i;
  int n = m_count;
  HudFeedSlot *p;

  if (n > 0) {
    p = m_slots;
    i = 0;
    do {
      if (!p->m_state) {
        return i;
      }
      i++;
      p++;
    } while (i < n);
  }
  return -1;
}

/* The first of n texts not in use (their virtual function 6), or -1. */
int HudTextFirstUnused(HudText *o, int n) {
  int r = -1;
  int i = 0;
  int k = n;
  HudText *p = o;

  if (k > 0) {
    while (HUD_VCALL(p, 6)) {
      i++;
      p++;
      if (--k == 0) {
        goto done;
      }
    }
    r = i;
  }
done:
  return r;
}

// The constructors and destructor by their symbols, for the static
// initializer and finalizer (gHudTexts and gHudSprites are plain storage, so
// GCC writes no initializer of its own)
HudTextPool *HudTextPoolCtor45(HudTextPool *t) asm("__11HudTextPool");
void HudTextPoolDtor45(HudTextPool *t, int f) asm("_._11HudTextPool");
HudSprite *HudSpriteCtor45(HudSprite *o) asm("__9HudSprite");

/* The last user gone, gHudTexts released. */
void HudStaticFini(void) {
  if (--gHudUsers == 0) {
    HudTextPoolDtor45((HudTextPool *)&gHudTextsSmall, 2);
  }
}

void HudStaticInit(void) {
  int i;
  HudSprite *u;

  if (++gHudUsers == 1) {
    HudTextPoolCtor45((HudTextPool *)&gHudTextsSmall);
  }
  if (++gHudSpriteUsers == 1) {
    for (u = (HudSprite *)&gHudSpritesSmall, i = 3; i != -1; i--, u++) {
      HudSpriteCtor45(u);
    }
  }
}

int HudSprite::IsUsed() { return m_image != -1; }

int HudText::IsUsed() { return m_text != 0; }

int HudItem::IsUsed() { return 1; }

/* The end of the HUD's file (chunk_44c and this chunk up to HudStaticInit,
 * its static initializer): its uninitialized globals, this file's .sbss
 * (0x800CB478; docs/data_map.md, ".bss"), defined under names of their own so
 * the order is theirs: gHudTexts and gHudSprites on 8 after a word. */
extern "C" {
HudList *gHud_def asm("gHud");         // the items shown
int gHudTexts_def[4] asm("gHudTexts"); // a HudTextPool
int gHudSpriteUsers_def asm("gHudSpriteUsers");
int gHudSprites_def[4][0x4C / 4] asm("gHudSprites"); // HudSprites
int gHudUsers_def asm("gHudUsers");
}
// gHudTexts' m_items, as chunks 44c and 45 read it
__asm__(".globl gHudTextItems");
SECOND_NAME("gHudTextItems", "gHudTexts + 4");
