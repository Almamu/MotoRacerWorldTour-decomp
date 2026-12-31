#include "langimg/dashboard.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/mr3.h"
#include "langimg/racehud.h"
#include "langimg/racepanel.h"
#include "langimg/screen.h"
#include "langimg/sfx.h"
#include "langimg/sprite.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgpu.h>
#include <libgte.h>
#include <stdio.h>
#include <string.h>

/* The dashboard and the map (docs/source_files.md): one original file, the old
 * chunk_57 and chunk_58's head, up to DashboardStaticInit, its static
 * initializer. Its data: its strings, then the map's tables (0x800C8B58).
 * (docs/matching/issue-58-langimg-chunk57.md,
 * docs/matching/issue-59-langimg-chunk58.md) */

// A word stored anywhere
struct PackedInt {
  int v;
} __attribute__((packed));

// A draw mode packet: its tag and the mode word
static inline void SetDrawModePacket(u32 *p, u32 mode) {
  p[0] = 0x01000000;
  p[1] = mode;
}

static inline void PutShort(short *d, int v) { *d = v; }

/* Text i placed in box w: after texture k (or none, -1), by the flags'
 * alignment. */
void RaceGap::Place(int i, int k, Screen *w, int flags) {
  if (w->m_drawn && w->m_used) {
    VrmTexture *tex = 0;
    int width, tw, th, fh, a;
    int m;
    int sw; // the text's width, the call's result in its own variable

    if (k != -1) {
      tex = (VrmTexture *)gVrmTable[k];
    }
    sw = gRaceFont0[0]->TextWidth("1  00 : 00");
    tw = 0;
    th = 0;
    fh = gRaceFont0[1]->m_height;
    if (tex) {
      tw = tex->m_u1 - tex->m_u0 + 1;
      th = tex->m_v1 - tex->m_v0 + 1;
      m_margin[i] = (tw - sw) >> 1;
    } else {
      m_margin[i] = 0;
    }
    m = w->m_align;
    width = sw;
    if (width < tw) {
      width = tw;
    }
    if ((m & (Font::ANCHOR_X_MIDDLE | Font::ANCHOR_X_RIGHT)) !=
        Font::ANCHOR_X_RIGHT) {
      m_from[i] = w->X() - width - 1;
      m_to[i] = w->Left();
    } else {
      m_from[i] = w->X() + w->Width() + 1;
      m_to[i] = w->Right() - width;
    }
    m_placed[i] = 1;
    a = flags & 0x300;
    if (!a) {
      m_y[i] = w->Top();
    } else if (a == 0x200) {
      m_y[i] = w->Bottom() - fh - th;
    } else if (a == 0x100) {
      m_y[i] = w->CentreY();
    }
    m_image[i] = tex;
  }
}

/* A time written into text i: a colour code, minutes, seconds and
 * hundredths (and a symbol when under a minute). */
void RaceGap::SetTime(int i, int v, int c) {
  char *p = m_text[i];
  int col;
  int m;
  int sec;
  int cs;
  int a;

  m_font[i] = 0;
  // A copy of the time: it takes $a0 (the call's argument) before the test.
  a = v;
  if (a < 0) {
    a = -a;
    col = 0xFF;
  } else {
    col = 0xFF00;
  }
  if (TimeSplit(a, &m, &sec, &cs)) {
    int mins;

    if (m >= 60) {
      m = 59;
    }
    if (m == 0) {
      // A workaround: the colour code pinned to $t0, the original's (a global
      // pseudo there, by its register; here a local quantity, which takes $v0).
      register int w asm("$8") = -0xFF;

      ((PackedInt *)p)->v = w;
      p += 4;
      *p++ = c;
      *p++ = ' ';
      *p++ = ' ';
    }
    // The minutes read before the colour's store (the original's lw
    // ahead of the swl), into $a1 for the call.
    mins = m;
    ((PackedInt *)p)->v = (col << 8) | 1;
    p += 4;
    if (mins > 0) {
      p = IntToStrPad(p, mins, 1, '0');
      *p++ = ' ';
      *p++ = ':';
      *p++ = ' ';
    }
    p = IntToStrPad(p, sec, 2, '0');
    *p++ = ' ';
    *p++ = ':';
    *p++ = ' ';
    p = IntToStrPad(p, cs, 2, '0');
    m_timer[i] = 0xC1C;
  }
  *p = 0;
}

/* Value i slid back, then forward, as its countdown runs. */
void RaceGap::Slide(int i) {
  int n = m_timer[i];
  /* A workaround: the original's frame has 16 bytes it doesn't use
   * (docs/decomp.md, "Steering that stays") */
  int pad[4] UNUSED;

  if (n < 0) {
    return;
  }
  /* the frame's time read whole: subtracted straight from the short,
   * GCC narrows its load to an lhu */
  {
    int d = gTimer.m_frameMs;
    m_timer[i] -= d;
  }
  if (n >= 2800) {
    n -= 2800;
    n = (n << 12) / 300;
    m_x[i] = m_to[i] + ((m_from[i] - m_to[i]) * n >> 12);
  } else if (m_timer[i] < 301) {
    int q = (n << 12) / 300;
    m_x[i] = m_from[i] + ((m_to[i] - m_from[i]) * q >> 12);
  } else {
    m_x[i] = m_to[i];
  }
}

// A label: its image, its text in its font and a box behind it (a POLY_F4,
// then a draw mode). The box's top and bottom computed once gives x and y the
// original's saved registers ("Saved register order"); the width an int
// read and copied, sign-extended where it's packed; the font's slot taken by
// address first (the text call's arguments in the original's order; a
// permuter find, Group 5ad).
void RaceGap::Draw(int i) {
  if (m_timer[i] >= 0) {
    int x = m_x[i];
    int y = m_y[i];
    int m = m_margin[i];
    RECT r;
    int w;
    int left;
    int v;
    u32 *p;

    if (m_image[i]) {
      gSpriteMode = 4;
      gSpriteLevel = 0x80;
      gSpriteColour.m_word = 0xFFFFFF;
      m_image[i]->Draw(VrmTexture::ALIGN_BOTTOM, x, y);
    }
    Font::s_flags = 0;
    if (Font::s_mode != 8 || Font::s_grey) {
      Font::s_mode = 8;
      Font::s_grey = 0;
      FontSetColour();
    }
    {
      Font **f = &gRaceFont0[m_font[i]];

      (*f)->Draw(m_text[i], x + m, y + 3, &r);
    }
    /* the width read, then copied (the original's lh $v0, addu $t1,
     * $v0); v kept to the end by its dead store below */
    v = r.w;
    w = v;
    OPAQUE(v); /* a workaround: the sum and the test then read v, not w */
    if (v < v + m * 2) {
      r.w = v + m * 2;
      w = v + m * 2;
    }
    left = x;
    if (r.x < left) {
      left = r.x;
    }
    {
      int top = y;
      int bot = y + r.h + 6;

      p = (u32 *)gPacketNext;
      p[0] = 0x05000000;
      p[1] = 0x2A808080;

      p[2] = XY(left, top);
      p[3] = XY(left + (short)w, top);
      p[4] = XY(left, bot);
      p[5] = XY(left + (short)w, bot);
    }
    /* p not read again from gPacketNext: the asm doesn't change it */
    ADD_PRIM(gOt + 1, gPacketNext);
    /* the mode packet through a pointer of its own, copied from the
     * reloaded global (chunk_44's HudFeed::Draw) */
    {
      u32 *q = (u32 *)gPacketNext;

      q[6] = 0x01000000;
      q += 6;
      q[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
              2 << GPU_DRAW_RATE_SHIFT);
      gPacketNext = (u8 *)q;
      ADD_PRIM(gOt + 1, q);
      /* A workaround: the step in a do { } while (0), whose loop weight
       * gives the pointer $v0, as HudFeed::Draw's (docs/decomp.md,
       * "Steering that stays") */
      do {
        q += 2;
      } while (0);
      gPacketNext = (u8 *)q;
    }
    /* A workaround: a dead store, which keeps the width's read apart from
     * its copy (docs/decomp.md, "Steering that stays") */
    v = 0;
  }
}

void RaceGap::Clear(int i) {
  m_text[i][0] = 0;
  m_timer[i] = -1;
}

/* Message i set to texture k and placed in box w by the flags' alignment,
 * or under it for the second kind. The box is read with its getters: their
 * ints load with lw (a field read stored straight into a short narrows to
 * lhu). */
void TrickMsg::Place(int i, int k, Screen *w, int flags, int c) {
  VrmTexture *f = (VrmTexture *)gVrmTable[29];
  Font *d = gRaceFont0[1];
  VrmTexture *t;
  int fh, tw, th, y;

  tw = 0;
  th = 0;
  m_image[i] = (VrmTexture *)gVrmTable[k];
  m_placed[i] = 1;
  m_below[i] = c;
  fh = f->m_u1 - f->m_u0 + 2;
  t = m_image[i];
  if (t) {
    tw = t->m_u1 - t->m_u0 + 1;
    th = t->m_v2 - t->m_v0 + 1;
  }
  {
    int e = d->m_height + 3;
    y = th + e;
  }
  if (c) {
    m_to[i] = w->Bottom() - y - 10;
    m_from[i] = w->Height() + 1;
    m_x[i] = w->CentreX() - (tw >> 1);
    m_starX[i] = w->CentreX() - (fh * 5 >> 1);
    m_starY[i] = w->Top() + 32;
  } else {
    int a = flags & 0x300;

    if (!a) {
      m_y[i] = w->Top();
    } else if (a == 0x200) {
      m_y[i] = w->Bottom() - y;
    } else if (a == 0x100) {
      m_y[i] = w->CentreY() - (y >> 1);
    }
    m_to[i] = w->Left();
    m_from[i] = w->X() - tw;
    m_starX[i] = w->Right() - fh * 5;
    m_starY[i] = w->Top();
  }
}

/* Player i's HUD cleared. */
void TrickMsg::Clear(int i) {
  m_placed[i] = 0;
  m_below[i] = 0;
  m_from[i] = 0;
  m_to[i] = 0;
  m_y[i] = 0;
  m_x[i] = 0;
  m_starX[i] = 0;
  m_starY[i] = 0;
  m_value[i] = 0;
  m_unused20[i] = 0;
  m_start[i] = 0;
  m_length[i] = 0;
  m_text[i][0] = 0;
  m_state[i] = STATE_NONE;
  m_image[i] = 0;
  m_progress[i] = 0;
}

/* How far through the trick's track, in 4096ths. */
void TrickMsg::TrickProgress(int i, RaceEntry *b) {
  if (b->m_trickState) {
    AnimTrackPlayer *l = &b->m_player;

    m_progress[i] =
        ((gTimer.m_gameTime - l->m_start) << 12) / l->m_track->m_length;
  }
}

/* Message i's slide stepped by its state at 0x7C: in from 0x04 to 0x08,
 * held, out again; its position written to 0x0C or 0x10. */
void TrickMsg::Update(int i, RaceEntry *b) {
  int on = 1;
  int to = m_to[i];
  int from = m_from[i];
  int f = 0;
  int v;

  if (m_length[i] > 0) {
    f = ((gTimer.m_now.m_t - m_start[i]) << 12) / m_length[i];
  }
  switch (m_state[i]) {
  case STATE_IN:
    TrickProgress(i, b);
    if (f <= 0x1000) {
      v = from + ((to - from) * f >> 12);
    } else {
      v = to;
      m_state[i] = STATE_TRICK;
    }
    break;
  case STATE_TRICK:
    on = 0;
    if (!b->m_trickState) {
      SetState(i, STATE_MISSED, 2000, 0);
    } else {
      TrickProgress(i, b);
    }
    break;
  case STATE_SCORED:
  case STATE_HALF_SCORED:
  case STATE_MISSED:
    on = 0;
    if (f > 0x1000) {
      SetTimer(i, 300);
      m_state[i] = STATE_OUT;
    }
    break;
  case STATE_OUT:
    if (f <= 0x1000) {
      v = to + ((from - to) * f >> 12);
    } else {
      v = from;
      m_state[i] = STATE_NONE;
    }
    break;
  case STATE_NONE:
  default:
    on = 0;
    break;
  }
  if (on) {
    if (m_below[i]) {
      m_y[i] = v;
    } else {
      m_x[i] = v;
    }
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gDashboardRodataPad __attribute__((section(".rodata"))) = 0;

void TrickMsg::SetTimer(int i, int t) {
  m_length[i] = t;
  m_start[i] = gTimer.m_now.m_t;
}

/* Message k shown to player i for 300 frames. */
void TrickMsg::Show(int i, int k) {
  TrickName *m;

  SetTimer(i, 300);
  m_state[i] = STATE_IN;
  m = &gTrickMessages[k];
  strncpy(m_text[i], m->m_name, 0x20);
  m_text[i][0x1F] = 0;
  m_value[i] = m->m_score;
  if (m_below[i]) {
    m_y[i] = m_from[i];
  } else {
    m_x[i] = m_from[i];
  }
}

void TrickMsg::SetState(int i, int a, int t, int v) {
  SetTimer(i, t);
  m_value[i] = v;
  m_state[i] = a;
}

/* Player i's message drawn: its text, its image with the value beside it,
 * and five stars, those past the score dimmed; whether there was one. */
int TrickMsg::Draw(int i, RaceEntry *unused) {
  int r = 0;

  if (m_state[i]) {
    int x = m_x[i];
    int y = m_y[i];
    int k, n, step;
    VrmTexture *img;

    r = 1;
    Font::s_flags = 0;
    if (Font::s_mode != 8 || Font::s_grey) {
      Font::s_mode = 8;
      Font::s_grey = 0;
      FontSetColour();
    }
    if (Font::s_colour != 0xFFFFFF) {
      Font::s_colour = 0xFFFFFF;
      FontSetColour();
    }
    gRaceFont0[1]->Draw(m_text[i], x, y, 0);
    if (m_image[i]) {
      VrmTexture *m = m_image[i];
      int w = (m->m_u1 - m->m_u0 + 1) >> 1;
      int hh = (m->m_v2 - m->m_v0 + 1) >> 1;
      int f;
      int v;

      y += 3 + gRaceFont0[1]->m_height;
      v = m_value[i];
      if ((m_state[i] != STATE_SCORED && m_state[i] != STATE_HALF_SCORED) ||
          (gRace->m_frames & 2)) {
        char buf[16];
        char *t;

        f = 1; // here, not before the test: f then shares the copy of i * 4's
               // register
        t = IntToStr(buf, v);

        if (!v) {
          f = 3;
        } else if (v < 1000) {
          char *u;

          if (v >= 100) {
            f = 0;
          }
          *t++ = ' ';
          u = gRace->Text(0x31);
          if (u) {
            strcpy(t, u);
          }
        }
        Font::s_flags = 0x110;
        if (Font::s_colour != 0xFF) {
          Font::s_colour = 0xFF;
          FontSetColour();
        }
        gRaceFont0[f]->Draw(buf, x + w, y + hh, 0);
      }
      gSpriteMode = 0;
      gSpriteLevel = 0x80;
      m_image[i]->Draw(0, x, y);
    }
    x = m_starX[i];
    y = m_starY[i];
    img = (VrmTexture *)gVrmTable[29];
    n = m_progress[i] * 5 >> 12;
    step = img->m_u1 - img->m_u0 + 3;
    for (k = 0; k < 5; k++) {
      if (n >= k) {
        gSpriteMode = 0;
        gSpriteLevel = 0x80;
      } else {
        gSpriteMode = 4;
        gSpriteLevel = 0x80;
      }
      img->Draw(0, x, y);
      x += step;
    }
  }
  return r;
}

/* Label i, from the layout or its parents. */
HudLabel *HudLayout::Get(int i, int force) {
  HudLabel *r = 0;

  if (force || (m_shown >> i) & 1) {
    r = m_labels[i];
    if (!r && m_parent) {
      r = m_parent->Get(i, 0);
    }
  }
  return r;
}

/* The layout's missing labels taken from its parents. */
void HudLayout::Inherit() {
  int i;

  for (i = 0; i < m_count; i++) {
    if ((m_shown >> i) & 1 && !m_labels[i] && m_parent) {
      m_labels[i] = m_parent->Get(i, 0);
    }
  }
}

/* Labels first to last of the list drawn: placed by their parents and
 * alignment (unless stored), their frame and colour (timed, then not) set.
 * The colour table is declared small (one la), both parents' indices are
 * one variable, and the colour indices are masked int fields. */
void HudLayout::Draw(int first, int last, int stored) {
  Screen *sc = gHudContext.m_screen;
  int mask = gModuleAdding->m_frames;
  int i;

  for (i = first; i <= last; i++) {
    HudLabel *o;
    int x, y;
    char *f;
    HudFrames *fr;

    if ((m_shown >> i) & 1) {
    } else {
      continue;
    }
    o = m_labels[i];
    if (!o || !(fr = o->m_frames)) {
      continue;
    }
    if (o->m_place.fl || !stored) {
      HudLabel *q;
      int a, w, p, ax, ay;

      x = o->m_place.bx;
      y = o->m_baseY;
      p = o->m_links.px;
      ax = o->m_style.ax;
      if (p != -1 && (q = m_labels[p]) != 0) {
        a = q->m_rect.x;
        w = q->m_rect.w;
      } else {
        a = 0;
        w = sc->m_innerW;
      }
      if (ax & 0x30) {
        if (ax & 0x10) {
          w >>= 1;
        }
        x += w;
      }
      x += a;
      p = o->m_links.py;
      ay = o->m_style.ay;
      if (p != -1 && (q = m_labels[p]) != 0) {
        a = q->m_rect.y;
        w = q->m_rect.h;
      } else {
        a = 0;
        w = sc->m_innerH;
      }
      if (ay & 0x300) {
        if (ay & 0x100) {
          w >>= 1;
        }
        y += w;
      }
      y += a;
      o->m_place.x = x;
      o->m_place.y = y;
    } else {
      x = o->m_place.x;
      y = o->m_place.y;
    }
    {
      int k = o->m_style.frame * gHudContext.m_player;

      if (o->m_style.ind) {
        f = fr->m_texts[k];
      } else {
        f = &fr->m_chars[k];
      }
    }
    if (!f) {
      continue;
    }
    {
      int *tab = gHudColours;
      u32 c, rgb;

      if (o->m_timing.timer > 0) {
        o->m_timing.timer -= gTimer.m_elapsed;
        if (o->m_timing.timer > 0) {
          goto c1;
        }
      }
      c = o->m_timing.c2 & 0x1F;
      goto have;
    c1:
      c = o->m_timing.c1 & 0x1F;
    have:
      rgb = tab[c] & 0xFFFFFF;
      if (rgb != (u32)Font::s_colour) {
        Font::s_colour = rgb;
        FontSetColour();
      }
    }
    Font::s_flags = o->m_links.z2 | o->m_links.z1;
    if (o->m_timing.timer > 0 && !(o->m_timing.mask & mask)) {
      continue;
    }
    {
      int ox = gScreen->m_left;
      int oy = gScreen->m_top;

      gRaceFont0[o->m_style.font]->Draw(f, x + ox, y + oy, &o->m_rect);
      o->m_rect.x -= ox;
      o->m_rect.y -= oy;
    }
  }
}

/* The six settings stored; whether the first four are all set. The first
 * store is to an array element: as a scalar's, the scheduler (it runs
 * backwards) took it for one no store through w can reach and moved it
 * after the others, where the original stores it first. */
int HudContextSet(Race *a, RaceEntry *b, int c, Screen *d, int e, int f) {
  int r;
  HudContext *w = &gHudContext;

  gHudContext.m_race = a;
  w->m_entry = b;
  w->m_index = c;
  w->m_screen = d;
  w->m_player = e;
  w->m_frame = f;
  r = 0;
  if (a && b && c != -1) {
    r = d != 0;
  }
  return r;
}

void HudContextClear(void) {
  HudContext *w = &gHudContext;

  gHudContext.m_race = 0;
  w->m_entry = 0;
  w->m_index = -1;
  w->m_screen = 0;
  w->m_player = -1;
}

// A marker on the map's edge (gMapMarkers): its kind, the racer's index and
// place, where it is; its distance, colour and the next in the list. Only this
// file (the map's) makes and reads them, so the type stays here.
struct MapMarker {
  u32 kind : 4;
  u32 who : 4; // 0xF: none (MapMarkersReset)
  u32 place : 4;
  int x : 10;
  int y : 10;
  int m_dist;
  u32 m_colour;
  MapMarker *m_next;
};

extern short gProgressGauge[4]; // the gauge's ends: x, x, y, y
extern u32 gRacerColours[4];    // the racers' colours
/* The progress gauge: a line between its ends (along x or y, whichever
 * differ) and a mark for each racer in the race where it is along it, in
 * its colour (red for the others), shown while the clock has its lap's bit;
 * with both ends the same, ProgressGaugePlace instead. */
void CModuleMr3::ProgressGaugeDraw(Display *v) {
  int x0 = gProgressGauge[0];
  int x1 = gProgressGauge[1];
  int y0 = gProgressGauge[2];
  int y1 = gProgressGauge[3];

  if (x0 != x1 || y0 != y1) {
    Race *f;
    u32 *p;
    int i;

    v->SelectScreen(12);
    if (x0 != x1) {
      p = (u32 *)gPacketNext;
      p[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFFFF);
      p[0] = 0x3000000;
      p[2] = XY(x0, y0);
      p[3] = XY(x1, y0);
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 0x10;
    } else {
      p = (u32 *)gPacketNext;
      p[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFFFF);
      p[0] = 0x3000000;
      p[2] = XY(x0, y0);
      p[3] = XY(x0, y1);
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 0x10;
    }
    f = (Race *)m_race;
    // The racer's pointer stepped in two places (the racer drawn, through skip,
    // and not in the race): loop.c counts each step against a giv of it, so the
    // first pass reduces only m_10's address with m_38's and m_43's off it (all
    // three together are worth one step: 3 * 62 * (9 - 8) >= the loop's 134
    // insns) and the second pass leaves those two off that pointer (2 * 62 * (6
    // - 8) < 0), the original's three pointers (+0, +0x10, +0x14, group D70).
    // With one step (r-- in the for) the second pass makes +0x33 a pointer of
    // its own.
    RaceEntry *r = &f->m_entries[4];
    for (i = 4; i >= 0; i--) {
      if ((((u32)r->m_flags) >> 6) & 1) {
        // A workaround (group D87b): the colour pinned to the original's $t0
        // (free, with the first arm's halves as the original's, it swaps
        // $t0/$a3 with py)
        register u32 col asm("$8") =
            gRacerColours[(int)(((u32)r->m_flags) << 26) >> 27];
        // A workaround (group D81b): side pinned to the original's $t2, which
        // lets it be read before the colour's test as the original's (free,
        // read there, it outranks b and the two swap $t1/$t2; group D75)
        register int side asm("$10");
        int bit = 0x7FFFFFFF;
        int at;
        // The marker's other corner, shared by both arms (the first's far end x
        // and tip y, the second's tip x and far end y): one variable each
        // across the arms, global alloc gives the second arm's tip x the
        // original's $t1 (10 to 6 aligned, group D87)
        int px, py;

        side = r->m_align;
        if (r->m_index != -1) {
          col = 0xFF0000;
        }
        int at1 = r->m_lapProgress;
        int at2 = r->m_lastLapProgress;
        // A workaround: the original loads the first position into $v0, copies
        // it into the test's $v1 and negates the load (addu $v1, $v0, $zero); a
        // plain copy is folded, and the negation then reads the copy (group
        // D73).
        at = at1;
        OPAQUE(at);
        if (at < 0) {
          bit = 1 << -at1;
          at = at2;
          if (at < 0) {
            goto skip;
          }
        }
        if (!(gTimer.m_now.m_t & bit)) {
          goto skip;
        }
        if (x0 != x1) {
          int m = MULSHIFT(at, x1 - x0, 24);
          // A workaround (group D87b): a pinned to the original's $a0 (free, it
          // swaps $a0/$a1 with c)
          register int a asm("$4") = x0 + m;
          px = a + 20;
          // A workaround: the original copies y0 for the side's three ends
          // (addu $a1, $s1, $zero), and that copy holding $a1 moves w,
          // h, px and col to the original's registers (131 to 55 aligned,
          // group D70); CSE folds a plain copy.
          int c = y0;

          OPAQUE(c);
          int w = px - a;
          // A workaround (group D73): m (the product's copy, in $v1) kept live
          // past px makes $v1 a hard conflict of px, so px's preference for it
          // (its andi's) is pruned and h, allocated first, takes $v1 as the
          // original's.
          KEEP_LIVE(m);
          int h = w >> 1;

          if (side & 0x100) {
            py = c - (w >> 2);
          } else {
            py = c + h;
            if (!(side & 0x200)) {
              py = c - h;
            }
          }
          // A workaround (group D81): the packet pointer pinned to the
          // original's $a2 (free, $a1, which the halves' registers then shift
          // around: 34 to 27 aligned)
          {
            // A workaround (group D94): the colour's word computed before a
            // barrier, so it comes first as the original's (after the pointer's
            // load, the pinned al, a hard register's set sched1 doesn't raise,
            // goes above it), and 0x6000000 in a variable before it, so the
            // loop hoists it first and 0x30000000 keeps the original's $s5
            u32 hd = 0x6000000;
            u32 cc = col | 0x30000000;
            DELAY_SLOT_BARRIER();
            u32 *pp = (u32 *)gPacketNext;
            // A workaround (group D87b): a's low half pinned to the original's
            // $a1 (free, with a pinned, it is made in place in a's $a0 and py
            // << 16 takes $a1)
            register int al asm("$5") = a & 0xFFFF;

            pp[0] = hd;
            pp[1] = cc;
            pp[3] = col;
            pp[5] = col;
            pp[2] = al | (y0 << 16);
            pp[4] = al | (py << 16);
            pp[6] = XY(px, y0);
          }
          ADD_PRIM(gOt + 1, gPacketNext);
          gPacketNext += 0x1C;
        } else if (y0 != y1) {
          int m = MULSHIFT(at, y1 - y0, 24);
          int a = y1 - m;
          py = a - 20;
          int w = a - py;
          // A workaround: as the first arm's, h then takes $v1 (group D73).
          KEEP_LIVE(m);
          int h = w >> 1;

          if (side & 0x10) {
            px = x0 + (w >> 2);
          } else {
            px = x0 + h;
            if (!(side & 0x20)) {
              px = x0 - h;
            }
          }
          {
            u32 *pp = (u32 *)gPacketNext;

            pp[1] = col | 0x30000000;
            pp[0] = 0x6000000;
            pp[3] = col;
            pp[5] = col;
            pp[2] = XY(x0, a);
            pp[4] = XY(px, a);
            pp[6] = XY(x0, py);
          }
          ADD_PRIM(gOt + 1, gPacketNext);
          gPacketNext += 0x1C;
        }
      skip:
        // side's life to here (group D75; still needed with the pin: 14
        // without)
        KEEP_LIVE(side);
        r--;
        continue;
      }
      r--;
    }
  } else {
    ProgressGaugePlace(v, this);
  }
}

/* The dashboard at x, y for the racer shown (w[1]): its scale, the engine
 * speed, the gear and its warnings, then whether it's lit. */
void DashboardShow(int x, int y) {
  HudContext *w = &gHudContext;
  RaceEntry *s = w->m_entry;

  if (s && (int)(s->m_flags << 26) >> 27 == RaceEntry::KIND_PLAYER &&
      (!s->m_cockpitView ||
       gRace->m_race->m_settings->m_discipline ==
           RaceSettings::DISCIPLINE_MOTOCROSS ||
       gRace->m_race->m_settings->m_discipline ==
           RaceSettings::DISCIPLINE_SUPERCROSS)) {
    int k, a, f, on;
    RaceEntry *r;
    CobjetMotoHumain *b;
    int g;

    k = (gDisplay->m_width << 12) / 320;
    gDashboard.SetScale(k, k * w->m_screen->m_lens.m_yScale >> 12);
    r = w->m_entry;
    a = (int)(r->m_flags << 26) >> 27 == RaceEntry::KIND_PLAYER;
    b = (CobjetMotoHumain *)r->m_bike; // kind 1: the human's
    gDashboard.SetPosition(x - 0x56, y - 0x2C);
    gDashboard.SetRevs(b->m_revsShown);
    if (a) {
      int t = w->m_frame;
      int warn = 0;
      int up;

      if (b->m_overheated) {
        warn = 1;
        if ((t & 7) < 3) {
          warn = 0;
        }
      }
      f = 0;
      if (b->m_overheated) {
        f = !(t & 7);
      }
      if (f) {
        SfxPlay(0x44, 0x7F);
      }
      g = b->m_gearShown;
      up = 0;
      if (!(((t + 4) & 7) < 3)) {
        up = b->ShouldShiftUp() != 0;
      }
      gDashboard.m_gear = g;
      gDashboard.m_shift = up;
      PutShort(&gDashboard.m_bar, b->m_heat);
      gDashboard.m_warn = warn;
    } else {
      /* read into an int first: stored straight to the short, the
       * s8 is loaded unsigned and sign-extended by shifts */
      int gear = b->m_gearShown;

      gDashboard.m_gear = gear;
      gDashboard.m_shift = 0;
    }
    if (gRace->m_race->m_settings->m_discipline !=
        RaceSettings::DISCIPLINE_TRIAL) {
      on = 0;
      if (gRace->m_race->m_settings->m_discipline !=
              RaceSettings::DISCIPLINE_FREESTYLE &&
          (!(gRace->m_race->m_mode & Race::MODES_TWO_PLAYERS) ||
           gGameState.m_settings.m_splitMode == 1)) {
        on = 1;
      }
      gDashboard.Draw(on);
    }
  }
}

void PauseTextDraw(void) {
  if (gTimer.m_now.m_t & 0x100) {
    Font *font;
    RECT r;

    Font::s_flags = 0x110;
    font = (Font *)gVrmTable[18];
    if (Font::s_colour != 0xFFFF) {
      Font::s_colour = 0xFFFF;
      FontSetColour();
    }
    sprintf(gTextWork, "PAUSE");
    if (gDisplay->m_screens.CurrentRect(&r)) {
      int x = gScreen->m_cx;
      int y = gScreen->m_innerH;

      font->Draw(gTextWork, x, y / 2, 0);
    }
  }
}

extern MapMarker gMapMarkers[5];
MapMarker *MapMarkersSort(MapMarker *m, Camera *c, MotoBase **bodies, int s);
extern int gMapDistanceShifts[7]; // the distances' shifts

// The map's edge markers: fills a marker for each racer shown (not `me`), has
// MapMarkersSort sort them into a list, and draws each one the flags show as a
// small triangle (a POLY_F3 and a draw mode packet). One pointer, m, walks the
// markers and then the list.
void MapMarkersDraw(Race *f, Camera *a, RaceEntry *me, int s) {
  u32 fl = gGameState.m_bits;
  int edge = fl >> 1;
  edge &= 1;
  int show = (fl >> 2) & 1;
  MapMarker *list;

  if (fl & 1) {
    show |= 6;
  }
  if (edge) {
    show |= 8;
  }
  if (show) {
    list = 0;
    MotoBase *bodies[6];
    MotoBase **bp = bodies;
    int n = 0;
    int i;
    int k;
    RaceEntry *b;
    MapMarker *m;
    RaceEntry *e;

    b = f->m_entries;
    e = &f->m_entries[4];
    do {
      if ((((u32)e->m_flags) >> 6) & 1) {
        n++;
      }
    } while (e-- != b);
    i = 0;
    k = 0;
    m = gMapMarkers;
    do {
      if (((((u32)b->m_flags) >> 6) & 1) && b != me) {
        *bp++ = b->m_bike;
        m->m_dist = 0x7FFFFFFF;
        m->place = f->m_placeOf[i];
        m->who = i;
        m->m_next = 0;
        m->kind = 0;
        if (b->m_index == -1) {
          m->m_colour = gRacerColours[(int)(((u32)b->m_flags) << 26) >> 27];
        } else {
          m->m_colour = 0xFF0000;
        }
        m++;
        k++;
      }
      b++;
      i++;
    } while (i <= n - 1);
    *bp = 0;
    if (k > 0) {
      list = MapMarkersSort(gMapMarkers, a, bodies, s);
    }
    for (m = list; m; m = m->m_next) {
      int bit = 1 << m->kind;

      if (show & bit) {
        int *sh = &gMapDistanceShifts[s];
        u32 col = ~((m->m_dist << 8) >> *sh) & 0xFF;
        // Pinned (group D32): the join's pointer in $v0 and each arm's draw
        // mode packet in $a0, as the original's (it copies one to the other in
        // each arm and steps the copy at the join; plain, both share $v1)
        register u32 *q asm("$2");
        int x;
        int y;
        int x2;
        int y2;

        if (m->kind == 3) {
          m->y = gScreen->m_bottom - 14;
        }
        if (bit & 6) {
          x = m->x;
          y = m->y;
          x2 = x - 6;
          if (bit & 2) {
            x2 = x + 6;
          }
          u32 *t = (u32 *)gPacketNext;
          t[0] = 0x4000000;
          t[1] = col | 0x22000000;
          y2 = y - 4;
          t[2] = XY(x2, y2);
          t[3] = XY(x2, y + 4);
          t[4] = XY(x, y);
          ADD_PRIM(gOt + 1, gPacketNext);
          register u32 *r asm("$4") = (u32 *)gPacketNext;
          r[5] = 0x01000000;
          r += 5;
          r[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
          {
            unsigned long *ot = gOt + 1;

            gPacketNext = (u8 *)r;
            ADD_PRIM(ot, r);
          }
          q = r;
        } else {
          x = m->x;
          x2 = x - 4;
          y2 = m->y;
          y = y2 + 6;
          u32 *t = (u32 *)gPacketNext;
          t[1] = col | 0x22000000;
          t[2] = XY(x2, y2);
          t[0] = 0x4000000;
          t[3] = XY(x + 4, y2);
          t[4] = XY(x, y);
          ADD_PRIM(gOt + 1, gPacketNext);
          register u32 *r asm("$4") = (u32 *)gPacketNext;
          r[5] = 0x01000000;
          r += 5;
          r[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
          {
            unsigned long *ot = gOt + 1;

            gPacketNext = (u8 *)r;
            ADD_PRIM(ot, r);
          }
          q = r;
        }
        gPacketNext = (u8 *)(q + 2);
      }
    }
  }
}

/* Was chunk_58's head: the map, its markers, the start's lights
 * (docs/matching/issue-59-langimg-chunk58.md) */

// The steps' lengths (12), reached through $gp (the file's _SMALL list).
// An array: StartLights::Init's read may alias its stores into the lights and
// stays between them, as the original's (a scalar's moves above them).
extern short gStartLightSteps[StartLights::STEP_COUNT];

void MapMarkersReset(void);
extern "C" {
void DashboardStaticInit(void);
}

void MapMarkersReset(void) {
  int i = 5;
  MapMarker *e = gMapMarkers;

  for (; i != 0; i--) {
    e->who = 0xF; // none
    e++;
  }
}

// By the map's kind: the values MapMarkersDraw loads into the GTE's data
// register 2 and control register 14
extern int gMapMarkerOffsets[7];
extern int gMapMarkerHeights[7];

// A matrix's second row scaled by the projection's height scale
static inline void ScaleRowY(Matrix *m, CameraLens *p) {
  m->m[1][0] = MULSHIFT((int)m->m[1][0], p->m_yScale, 12);
  m->m[1][1] = MULSHIFT((int)m->m[1][1], p->m_yScale, 12);
  m->m[1][2] = MULSHIFT((int)m->m[1][2], p->m_yScale, 12);
  m->t[1] = MULSHIFT(m->t[1], p->m_yScale, 12);
}

/* The bodies' markers on the map's edge, sorted by distance: each body's
 * position projected through the camera, clamped to the screen's bounds. */
MapMarker *MapMarkersSort(MapMarker *m, Camera *c, MotoBase **bodies, int s) {
  // A workaround: list pinned to the original's $s3, set at the top as there.
  // Unpinned, its life from the top puts it under &r's and &r2's pointers
  // (group D36b, 46 to 16 off).
  register MapMarker *list asm("$19") = 0;
  MotoBase *b = *bodies++;
  int lim = 1 << gMapDistanceShifts[s];
  Matrix r;
  Matrix r2;
  Vector3 v;
  CameraLens *p;
  int x0, x1, y0, y1;
  int a, e;
  int d;
  int sxy, flag;
  int x, y;
  int dy;
  int dx;
  int dz;
  MapMarker *q, *prev;

  GTE_MTC2(gMapMarkerOffsets[s], 2);
  GTE_MTC2(0, 3);
  GTE_CTC2(0, 13);
  GTE_CTC2(gMapMarkerHeights[s], 14);
  GTE_CTC2(0, 15);
  GTE_CTC2(0, 5);
  GTE_CTC2(0, 6);
  GTE_CTC2(0, 7);
  p = c->m_lens;
  {
    int num = p->m_otLength << 16;
    int h = p->m_curFar << 11;

    a = num / ((p->m_curFar << 12) + h);
    e = num / (p->m_curFar << 13);
  }
  GTE_CTC2(a, 29);
  GTE_CTC2(e, 30);
  r = c->m_viewRot;
  ScaleRowY(&r, p);
  r2 = r;
  r2.m[2][0] = -r2.m[2][0];
  r2.m[2][1] = -r2.m[2][1];
  r2.m[2][2] = -r2.m[2][2];
  x0 = gScreen->m_left;
  x1 = gScreen->m_right;
  y0 = gScreen->m_top;
  y1 = gScreen->m_bottom;
  do {
    // The matrices' pointers at the loop's top: loop moves them out, the
    // original's copy of the scaling's $a0 into $s5 and &r2 in $s4.
    Vector3 *pv = &v; // hoisted first, as the original's $t7 (group D36b)
    Matrix *pr = &r;
    Matrix *pr2 = &r2;

    if (b->m_matp) {
      b->m_matp->GetTrans(v);
      *pv -= c->m_pos;
      *pv >>= 5;
      dx = v.vx;
      dy = v.vy;
      dz = v.vz;
      {
        // A workaround: the first shift pinned to the original's $v0 (and sy,
        // below, to $a0): the shifts then take $v0/$a0/$v1 and the sums
        // $v0/$a0/$v1 (group D36c)
        register int hx asm("$2") = dx >> 4;

        GTE_SET_IR(hx, dy >> 4, dz >> 4);
      }
      GTE_SQR0();
      {
        int sx;
        register int sy asm("$4");
        int sz;

        GTE_MFC2(sx, 25);
        GTE_MFC2(sy, 26);
        GTE_MFC2(sz, 27);
        d = sx + sy + sz;
      }
      // A workaround: the comparison pinned to the original's $v1. A pinned set
      // isn't raised in sched1, so it then went above the store and lim's
      // reload with it; the do-while's loop note makes the store a barrier, and
      // the comparison follows it.
      register int lt asm("$3");

      do {
      } while (0);
      m->m_dist = d;
      lt = d < lim;
      if (lt) {
        GTE_SET_LIGHT_MEM(b->m_matp);
        GTE_MVMVA(1, 1, 1, 1, 0);
        GTE_SET_ROT_MEM(pr);
        {
          int ix, iy, iz;

          GTE_MFC2(ix, 9);
          GTE_MFC2(iy, 10);
          GTE_MFC2(iz, 11);
          ix += dx;
          iy += dy;
          iz += dz;
          {
            // A workaround: the halves' sum pinned to the original's $v0, its
            // high half to $v1 (a hard register gives no tie, so the sum takes
            // the low half's $v0). OPAQUE hides the halves' disjoint bits,
            // which combine otherwise turns into an `or` when it merges the
            // copy into $v0.
            register int hy asm("$3") = iy << 16;

            OPAQUE(hy);
            register int xy asm("$2") = hy + (ix & 0xFFFF);

            GTE_SET_V0(xy, iz);
          }
        }
        GTE_RTPS();
        GTE_MFC2(sxy, 14);
        GTE_CFC2(flag, 31);
        if (flag < 0) {
          if (flag & 0x40000) {
            GTE_SET_ROT_MEM(pr2);
            GTE_RTPS();
            GTE_MFC2(sxy, 14);
          }
          {
            // The flag reread into a value of its own, which the original has
            // in $v1 (as flag, its $v0 kept sxy out of $v1 and the bounds moved
            // up one)
            int f2;

            GTE_CFC2(f2, 31);
          }
          m->kind = 3;
        }
        x = (short)sxy;
        y = sxy >> 16;
        if (x < x0 + 15) {
          m->x = x0 + 15;
          m->kind = 1;
        } else if (x > x1 - 15) {
          m->x = x1 - 15;
          m->kind = 2;
        } else {
          m->x = x;
        }
        if (y > y1 - 15) {
          m->kind = 3;
        } else if (y < y0 + 15) {
          m->y = y0 + 15;
        } else {
          m->y = y;
        }
        if (!list) {
          list = m;
        } else if (d < list->m_dist) {
          m->m_next = list;
          list = m;
        } else {
          q = list;
          do {
            prev = q;
            q = prev->m_next;
          } while (q && q->m_dist < d);
          m->m_next = q;
          prev->m_next = m;
        }
      }
    }
    b = *bodies++;
    m++;
  } while (b);
  return list;
}

/* The lamps cleared: their three images, the size, the first step. */
void StartLights::Init(int b) {
  memset(this, 0, sizeof(StartLights));
  m_img[LAMP_OFF] = (VrmTexture *)gVrmTable[159];
  m_img[LAMP_RED] = (VrmTexture *)gVrmTable[160];
  m_img[LAMP_GREEN] = (VrmTexture *)gVrmTable[161];
  m_w = 150;
  m_h = 50;
  m_len = gStartLightSteps[STEP_GROW];
  m_start = b;
  m_step = STEP_GROW;
}

/* The start's lights stepped at time now: their lamps lit one by one, then the
 * go; their size grows and shrinks. */
// The sizes as an else-if chain, each arm storing both (one else storing a
// size and the 50 either put the 50 in $v0 or had its store cross-jumped
// with the first arm's). The step's length read through a pointer to it
// (indexing the table put its address in $a0 and the length in $v1, the
// other way round). Cases 0 and 10 each store the size (cross-jumping merges
// the two), case 10's 0x1000 put in v first: with one shared tail (a goto)
// v is global and the 0x1000 gets a register of its own.
void StartLights::Update(int now) {
  CModuleMr3 *o = gRace;
  RaceEntry *b = 0;
  int k = o->m_playerEntry[0];
  Race *r = o->m_race;
  int t, v;
  int a, n;

  if (k >= 0) {
    b = &r->m_entries[k];
  }
  if (gDisplay->m_screens.m_layout == 2) {
    m_x = 0x80;
    m_y = 0x80;
  } else if (!b->m_cockpitView) {
    m_x = 0x100;
    m_y = 50;
  } else {
    m_x = 0x80;
    m_y = 50;
  }
  if (m_progress == 0x1000) {
    m_start = now;
    if (++m_step >= STEP_COUNT) {
      m_step = STEP_DONE;
    }
    {
      short *q = gStartLightSteps + m_step;

      m_len = *q;
    }
  }
  t = ((now - m_start) << 12) / m_len;
  m_progress = t;
  {
    int lim;

    if (t >= 0) {
      lim = 0x1000;
      if (t <= 0x1000) {
        lim = t;
      }
    } else {
      lim = 0;
    }
    m_progress = lim;
  }
  a = -1;
  n = -1;
  switch (m_step) {
  case STEP_GROW:
    m_level[0] = 0xFF;
    m_level[1] = 0xFF;
    m_level[2] = 0xFF;
    m_level[3] = 0xFF;
    m_level[4] = 0xFF;
    m_level[5] = 0xFF;
    m_kind[0] = LAMP_OFF;
    m_kind[1] = LAMP_OFF;
    m_kind[2] = LAMP_OFF;
    m_kind[3] = LAMP_OFF;
    m_kind[4] = LAMP_OFF;
    m_kind[5] = LAMP_OFF;
    v = m_progress;
    m_w = (u32)(v * 75) >> 11;
    m_h = (u32)(v * 25) >> 11;
    break;
  case STEP_RED_1:
    m_kind[0] = LAMP_RED;
    m_level[0] = m_progress * 255 >> 12;
    if (!m_progress) {
      a = 0x42;
      n = 0x25;
    }
    break;
  case STEP_RED_2:
    m_kind[1] = LAMP_RED;
    m_level[1] = m_progress * 255 >> 12;
    if (!m_progress) {
      a = 0x42;
      n = 0x26;
    }
    break;
  case STEP_RED_3:
    m_kind[2] = LAMP_RED;
    m_level[2] = m_progress * 255 >> 12;
    if (!m_progress) {
      a = 0x42;
      n = 0x27;
    }
    break;
  case STEP_GO:
    m_kind[5] = m_kind[4] = m_kind[3] = LAMP_GREEN;
    {
      int l = m_progress * 255 >> 12;

      m_level[0] = m_level[1] = m_level[2] = ~l;
      m_level[3] = m_level[4] = m_level[5] = l;
    }
    if (!m_progress) {
      a = 0x43;
      n = 0x28;
    }
    break;
  case STEP_SHRINK:
    v = 0x1000;
    v -= m_progress;
    m_w = (u32)(v * 75) >> 11;
    m_h = (u32)(v * 25) >> 11;
    break;
  }
  SfxPlay(a, 127);
  SfxPlay(n, 127);
  m_left = m_x - m_w / 2;
  m_top = m_y - m_h / 2;
}

// The HUD box's colour by track (defined below)
extern u32 gTrackBoxColours[18];

// A draw area packet for a rectangle, in the buffer being drawn, through a
// struct: stores to a structure's fields can't reach a
// scalar global, so GCSE takes gPacketNext's later reads for the loaded value
// (as copies)
struct AreaPacket {
  u_long m_00, m_04, m_08; // no use as a field (only its place in the struct)
};
// The start lights drawn: the draw area, the six lights' images and their
// shades, a grey bar, the box's outline and the box in the player's colour,
// then drawing kept to the box. Matched in group D52 (22 aligned before): the
// outline's and the side's links with a scratch output, the grey bar's x + 1
// and y - 20 in locals, its stores in order, and the colour table declared with
// its size. gPacketNext through a one-field struct alias for the middle
// packets: GCC takes a plain scalar global for one the packets' stores can't
// reach and keeps it in a register, the original reloads it before each link.
// The two draw areas read the plain global for their links and steps: their
// stores (a struct's fields, or offsets off the pointer) can't reach it, and
// GCSE turns the reads into the copies of the packet pointer the original links
// and steps through. The images read as an array field (StartLights' m_img) for
// the base-first address.
struct PacketLink {
  u8 *m_next;
};
extern PacketLink gPacketNextLink asm("gPacketNext");
void StartLights::Draw() {
  if (m_step != STEP_DONE) {
    RECT r;
    u_long *p;

    gScreen->GetRect(&r);
    // h first: the original loads it before w (group D46, 54 to 50 aligned)
    r.h--;
    r.w--;
    {
      // The first area's packet pointer a local of its own (group D46, 60 to 54
      // aligned): one function-wide p took $t2 in every section, the original's
      // is in $a2, loaded after the rectangle's fields
      u_long *pa = (u_long *)gPacketNext;

      {
        int bank;

        ((AreaPacket *)pa)->m_00 = 0x02000000;
        bank = gDrawBuffer << 8;
        ((AreaPacket *)pa)->m_04 = GPU_DRAW_AREA_TOP_LEFT << GPU_CODE_SHIFT |
                                   (((r.y + bank) & 0x3FF) << 10) |
                                   (r.x & 0x3FF);
        ((AreaPacket *)pa)->m_08 =
            GPU_DRAW_AREA_BOTTOM_RIGHT << GPU_CODE_SHIFT |
            (((r.y + r.h + bank) & 0x3FF) << 10) | ((r.x + r.w) & 0x3FF);
      }
      // The global passed as is: a memory operand of the asm, which reload
      // copies into $t3 from the packet's $a2 (inheritance), as the original's
      // link copy; the step then gets its own copy, as the original's.
      // ADD_PRIM alone, not in a do { } while (0): its loop note makes gOt's
      // load a barrier, the copy and the table's add then tie in sched2 and the
      // copy (later) goes after the add, a nop in the load's slot. Without the
      // note the add outranks the copy, which fills the slot (group D37, 61 to
      // 60 aligned, 459 built: the last area still has its copy after the add,
      // see the notes).
      ADD_PRIM(gOt + 1, gPacketNext);
      gSpriteMode = 5;
      gPacketNext += 12;
    }
    gSpriteLevel = m_level[3];
    m_img[m_kind[3]]->Draw(VrmTexture::ALIGN_CENTRE, m_x - 0x20, m_y - 1);
    gSpriteMode = 5;
    gSpriteLevel = m_level[4];
    m_img[m_kind[4]]->Draw(VrmTexture::ALIGN_CENTRE, m_x, m_y - 1);
    gSpriteMode = 5;
    gSpriteLevel = m_level[5];
    m_img[m_kind[5]]->Draw(VrmTexture::ALIGN_CENTRE, m_x + 0x20, m_y - 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[3];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE, m_x - 0x20, m_y - 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[4];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE, m_x, m_y - 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[5];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE, m_x + 0x20, m_y - 1);
    gSpriteMode = 5;
    gSpriteLevel = m_level[0];
    m_img[m_kind[0]]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                           m_x - 0x20, m_y + 1);
    gSpriteMode = 5;
    gSpriteLevel = m_level[1];
    m_img[m_kind[1]]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                           m_x, m_y + 1);
    gSpriteMode = 5;
    gSpriteLevel = m_level[2];
    m_img[m_kind[2]]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                           m_x + 0x20, m_y + 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[0];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                          m_x - 0x20, m_y + 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[1];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                          m_x, m_y + 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[2];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                          m_x + 0x20, m_y + 1);

    // A grey bar over the lights
    {
      int x = m_left;
      int w = m_w;
      int y = m_y;
      // The first point's x + 1 and y - 20 in locals (group D52): computed
      // first, then the mask and the shift, as the original's (written in the
      // expressions, sched2's tie put the mask before y - 20)
      int x1 = x + 1;
      int y1 = y - 20;
      u_long a, b, c, d;

      a = (x1 & 0xFFFF) | (y1 << 16);
      b = ((x + w - 1) & 0xFFFF) | (y1 << 16);
      c = (x1 & 0xFFFF) | ((y - 16) << 16);
      d = ((x + w - 1) & 0xFFFF) | ((y - 16) << 16);
      // A block local (group D49): the original's $a3, loaded after the fields;
      // with the function's p the pointer was $t2 here and in every later
      // section
      u_long *pg = (u_long *)gPacketNextLink.m_next;

      pg[0] = 0x05000000;
      pg[1] = 0x28404040;
      pg[2] = a;
      pg[3] = b;
      pg[4] = c;
      pg[5] = d;
    }
    // ADD_PRIM, and the outline's step without a `do` (group D52, 10 to 4
    // aligned: the outline's constants before its pointer copy and step, as the
    // original's)
    ADD_PRIM(gOt + 1, gPacketNextLink.m_next);

    // The box's outline: three sides as a polyline, then the fourth
    {
      u_long *q;

      p = (u_long *)gPacketNextLink.m_next;
      q = p + 6;
      gPacketNextLink.m_next = (u8 *)q;
      p[6] = 0x06000000;
      q[6] = GPU_POLYLINE_END;
      q[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | 0xFFFFFF);
      q[2] = (u16)m_left | (m_top << 16);
      q[3] = ((m_left + m_w) & 0xFFFF) | (m_top << 16);
      q[4] = ((m_left + m_w) & 0xFFFF) | ((m_top + m_h) << 16);
      q[5] = (u16)m_left | ((m_top + m_h) << 16);
    }
    // A statement expression, and the last area's link too, without the step's
    // `do` (group D49: the last area's copy in the gOt load's delay slot); with
    // the scratch output (D52)
    ADD_PRIM_X(gOt + 1, gPacketNextLink.m_next);
    {
      u_long *q;

      p = (u_long *)gPacketNextLink.m_next;
      q = p + 7;
      gPacketNextLink.m_next = (u8 *)q;
      p[7] = 0x03000000;
      q[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFFFFFF);
      q[2] = (u16)m_left | ((m_top + m_h) << 16);
      q[3] = (u16)m_left | (m_top << 16);
    }
    ADD_PRIM(gOt + 1, gPacketNextLink.m_next);

    // The box, in the player's colour
    {
      // Its pointer a local of its own as well (group D46, 50 to 42 aligned)
      u_long *pb = (u_long *)gPacketNextLink.m_next;

      pb[4] = 0x05000000;
      pb += 4;
      gPacketNextLink.m_next = (u8 *)pb;
      pb[1] =
          gTrackBoxColours[((GameState *)gGameStatePtr)->m_track] | 0x28000000;
      pb[2] = (u16)m_left | (m_top << 16);
      pb[3] = ((m_left + m_w) & 0xFFFF) | (m_top << 16);
      pb[4] = (u16)m_left | ((m_top + m_h) << 16);
      pb[5] = ((m_left + m_w) & 0xFFFF) | ((m_top + m_h) << 16);
      ADD_PRIM_X(gOt + 1,
                 gPacketNextLink.m_next); // with the scratch output (D52)
    }

    // Drawing kept to the box
    {
      u_long *q;

      p = (u_long *)gPacketNextLink.m_next;
      q = p + 6;
      p[6] = 0x02000000;
      gPacketNext = (u8 *)q;
      {
        int bank = gDrawBuffer << 8;

        q[1] = GPU_DRAW_AREA_TOP_LEFT << GPU_CODE_SHIFT |
               (((m_top + bank) & 0x3FF) << 10) | (m_left & 0x3FF);
        q[2] = GPU_DRAW_AREA_BOTTOM_RIGHT << GPU_CODE_SHIFT |
               (((m_top + m_h + bank) & 0x3FF) << 10) |
               ((m_left + m_w) & 0x3FF);
      }
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 12;
    }
  }
}

void Mr3Pic::SetPlace(SVECTOR *v) {
  m_boxFrom = *v;
  m_box = *v;
  m_boxTo = *v;
  m_progress = 0x1000;
}

void Mr3Pic::MoveTo(SVECTOR *v, int a) {
  m_boxFrom = m_box;
  m_boxTo = *v;
  m_moveStart = gTimer.m_runTime;
  m_moveTime = a;
  m_progress = 0;
}

/* The camera moved along: both pairs interpolated by the time elapsed. The
 * second pair's last three products are in their stores (the original's
 * multiplies there come after the first stores; a permuter hint). */
void Mr3Pic::Update() {
  int t = gTimer.m_runTime - m_moveStart;
  int n;
  int r = 0;
  int f;
  int d0, d1, d2, d3, d4;

  if (t >= 0) {
    n = m_moveTime;
    if (n < t) {
      r = n;
    } else {
      r = t;
    }
  } else {
    n = m_moveTime;
  }
  f = (r << 12) / n;
  d0 = (m_boxTo.vx - m_boxFrom.vx) * (short)f;
  d1 = (m_boxTo.vy - m_boxFrom.vy) * (short)f;
  d2 = (m_boxTo.vz - m_boxFrom.vz) * (short)f;
  d3 = (m_boxTo.pad - m_boxFrom.pad) * (short)f;
  d4 = (m_linesTo.vx - m_linesFrom.vx) * (short)f;
  m_progress = f;
  m_box.vx = m_boxFrom.vx + (d0 >> 12);
  m_box.vy = m_boxFrom.vy + (d1 >> 12);
  m_box.vz = m_boxFrom.vz + (d2 >> 12);
  m_box.pad = m_boxFrom.pad + (d3 >> 12);
  m_lines.vx = m_linesFrom.vx + (d4 >> 12);
  m_lines.vy =
      m_linesFrom.vy + ((m_linesTo.vy - m_linesFrom.vy) * (short)f >> 12);
  m_lines.vz =
      m_linesFrom.vz + ((m_linesTo.vz - m_linesFrom.vz) * (short)f >> 12);
  m_lines.pad =
      m_linesFrom.pad + ((m_linesTo.pad - m_linesFrom.pad) * (short)f >> 12);
}

// A flat model shown on the screen, and its two lines of text (0x5C bytes,
// chunk_32's Cam32)

/* A model drawn flat, scaled to its box on the screen: its points turned
 * into the scratchpad, its faces into flat triangles and quads, then its
 * two lines of text. Matched in group D47 (the text's fields read in the
 * original's order); 6 aligned in group D45 (m_cx and m_cy read into the
 * points' mx and my, the scales' stores without the do and before the
 * translation, the scales pinned), 31 in group D43 (the identity's store order,
 * the translation's three moves, ADD_PRIM and the faces' count pinned), 56 in
 * group D29 (one scratchpad pointer d for both loops). */
void Mr3Pic::Draw() {
  // A workaround (group D45): the scales pinned to the original's $a2 and $a1
  // (local alloc gives ty, ranked above both, $a1; 18 to 6 aligned)
  register int sx asm("$6") = (m_box.vz << 12) / m_w;
  register int sy asm("$5") = (m_box.pad << 12) / m_h;
  // The point's two GTE results' variables, as the original's (its $a3 and
  // $t3): set twice, the loads aren't raised by sched1 and stay with the scales
  // (group D45)
  int mx = m_cx;
  int ox = sx * mx;
  int my = m_cy;
  int oy = sy * my;
  int bx = gScreen->m_left;
  int by = gScreen->m_top;
  ModelMesh *s = m_model->m_mesh;
  Matrix m;
  int x, y, tx, ty;
  u32 *d;

  m.Identity();
  m.m[2][2] = 0;
  x = m_box.vx + bx;
  y = m_box.vy + by;
  m.m[0][0] = sx;
  m.m[1][1] = sy;
  tx = x - (ox >> 12);
  ty = y - (oy >> 12);
  GTE_SET_ROT_VA(&m);
  // Three moves, as the original's (its 0's move between the second and third)
  GTE_CTC2(tx, 5);
  GTE_CTC2(ty, 6);
  GTE_CTC2(0, 7);
  {
    SVECTOR *v = s->m_points;
    // A workaround (group D19): the count pinned to $t4, the original's (84 to
    // 62 aligned with the faces' base pinned, which d now replaces).
    d = (u32 *)0x1F800000;
    register int n asm("$12") = s->m_pointCount;

    do {
      GTE_LWC2(0, 0, v);
      GTE_LWC2(1, 4, v);
      GTE_MVMVA(1, 0, 0, 0, 0);
      GTE_MFC2(mx, 25);
      GTE_MFC2(my, 26);
      v++;
      *d++ = (my << 16) + (mx & 0xFFFF);
    } while (--n);
  }
  {
    d = (u32 *)0x1F800000; // the points' pointer again: the original's $t0
                           // (group D29)
    u_long *ot = gOt;
    u_long *p = (u_long *)gPacketNext;
    FaceQuad *f = (FaceQuad *)s->m_faces; // its faces flat: quads and triangles
    // A workaround (group D43): the faces' count pinned to $t4 as well, the
    // original's (39 to 31 aligned)
    register int n asm("$12") = s->m_faceCount;
    int len = gOtBuffer->m_len;

    do {
      u32 fl = f->m_flags;
      u32 a = f->m_p01;
      u32 b = f->m_p23;
      int t = (fl >> 3) & 2;

      if ((fl & 0x18000000) == 0x10000000) {
        p[0] = 0x4000000;
        p[1] = f->m_colour;
        ((u8 *)p)[7] = t | 0x20;
        p[2] = d[a & 0xFFFF];
        p[3] = d[a >> 16];
        p[4] = d[b & 0xFFFF];
        int z = 0 < len - 5 ? 0 : len - 6;
        ADD_PRIM(ot + z, p);
        p += 5;
      } else {
        p[0] = 0x5000000;
        p[1] = f->m_colour;
        ((u8 *)p)[7] = t | 0x28;
        p[2] = d[a & 0xFFFF];
        p[3] = d[a >> 16];
        p[5] = d[b & 0xFFFF];
        p[4] = d[b >> 16];
        int z = 0 < len - 5 ? 0 : len - 6;
        ADD_PRIM(ot + z, p);
        p += 6;
      }
      f++;
    } while (--n);
    // The links not in a do { } while (0) (a do counts as a loop for the
    // allocator), and the two stores before the last: group D43, 48 to 39
    // aligned
    p[0] = 0x1000000;
    p[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    ADD_PRIM(ot, p);
    p += 2;
    gPacketNext = (u8 *)p;
  }
  {
    // The fields read in this order, as the original's registers (vx $a0, left
    // $a2, vy $v0, top $a1; group D47)
    int l = gScreen->m_left;
    int a = m_lines.vx;
    int t = gScreen->m_top;
    int b = m_lines.vy;
    x = a + l;
    y = b + t;
  }
  if (Font::s_mode != 8 || Font::s_grey != 0) {
    Font::s_mode = 8;
    Font::s_grey = 0;
    FontSetColour();
  }
  if (Font::s_colour != 0x808080) {
    Font::s_colour = 0x808080;
    FontSetColour();
  }
  Font::s_flags = 16;
  ((Font *)m_font1)->Draw(m_line1, x, y, 0);
  Font::s_flags = 0;
  {
    // left read before the call: sched1 then places gScreen's load between
    // m_font2 and m_line2, as the original (group D47)
    int l = gScreen->m_left;
    ((Font *)m_font2)
        ->Draw(m_line2, m_lines.vz + l + m_line2Dx,
               m_lines.pad + gScreen->m_top, 0);
  }
}

void DashboardStaticInit(void) {
  HudContext *w = &gHudContext;

  gHudContext.m_race = 0;
  gHudContext.m_entry = 0;
  w->m_index = -1;
  gHudContext.m_screen = 0;
  w->m_player = -1;
  gHudContext.m_frame = 0;
  gDashboard.Init(&gDashboardDef);
}

/* The distances' shifts and the other tables, this file's .data (0x800C8B58).
 */
int gMapDistanceShifts[7] = {0, 15, 14, 14, 15, 0, 0};
int gMapMarkerOffsets[7] = {0x0,      0x730000, 0xC00000, 0x730000,
                            0x730000, 0x0,      0x0};
int gMapMarkerHeights[7] = {0x0, 0xC0, 0xC0, 0xC0, 0x8C, 0x0, 0x0};
short gStartLightSteps[StartLights::STEP_COUNT] = {
    250, 1000, 150, 1000, 150, 1000, 150, 1000, 150, 1000, 250, 250};
// The HUD box's colour by track (a POLY_F4's code word)
u32 gTrackBoxColours[18] = {0x0,      0xD19D69, 0x0,      0x0,      0xFF8000,
                            0xFCAF7A, 0xB0A8A0, 0xC4AD8B, 0xCA8233, 0xBE844D,
                            0xBE844D, 0x0,      0x0,      0xC8975D, 0xF3C5A2,
                            0xB1A1A1, 0xB88048, 0xBE844D};

/* This file's .sbss (0x800CBCE0-0x800CBDC0), under names of their own so the
 * order is theirs (docs/data_map.md, ".bss"): the dashboard,
 * then on 8 the HUD's context (gHudContext, which the static initializer
 * clears), the gauge's ends, the HUD's layouts, on 8 the four fonts, the five
 * map markers, and the word chunk_29's script binds next to the list (with a
 * word nothing reads after it). */
Dashboard gDashboard;
HudContext gHudContext;
short gProgressGauge[4];    // x, x, y, y
HudLayoutList *gHudLayouts; // an SDF variable
Font *gRaceFont0[4];        // the fonts
MapMarker gMapMarkers[5];
int gLevelRoot21;
int gUnreadDashboardWord;
