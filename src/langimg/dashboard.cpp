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
#include "langimg/spadstack.h"
#include "langimg/sprite.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/units.h"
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
  int word;
} __attribute__((packed));

// A short stored through an inline (gDashboard.m_bar's store: assigned in
// place, the code differs)
static inline void PutShort(short *dest, int value) { *dest = value; }

/* Text i placed in box w: after texture k (or none, -1), by the flags'
 * alignment. */
void RaceGap::Place(int player, int image, Screen *box, int flags) {
  if (box->m_drawn && box->m_used) {
    VrmTexture *tex = 0;
    int width, imageW, imageH, fontHeight, anchorY;
    int align;
    int textWidth; // the text's width, the call's result in its own variable

    if (image != -1) {
      tex = (VrmTexture *)Vrm::s_table[image];
    }
    textWidth = gRaceFont0[0]->TextWidth("1  00 : 00");
    imageW = 0;
    imageH = 0;
    fontHeight = gRaceFont0[1]->m_height;
    if (tex) {
      imageW = tex->m_u1 - tex->m_u0 + 1;
      imageH = tex->m_v1 - tex->m_v0 + 1;
      m_margin[player] = (imageW - textWidth) >> 1;
    } else {
      m_margin[player] = 0;
    }
    align = box->m_align;
    width = textWidth;
    if (width < imageW) {
      width = imageW;
    }
    if ((align & (Font::ANCHOR_X_MIDDLE | Font::ANCHOR_X_RIGHT)) !=
        Font::ANCHOR_X_RIGHT) {
      m_from[player] = box->X() - width - 1;
      m_to[player] = box->Left();
    } else {
      m_from[player] = box->X() + box->Width() + 1;
      m_to[player] = box->Right() - width;
    }
    m_placed[player] = 1;
    anchorY = flags & (Font::ANCHOR_Y_MIDDLE | Font::ANCHOR_Y_BOTTOM);
    if (!anchorY) {
      m_y[player] = box->Top();
    } else if (anchorY == Font::ANCHOR_Y_BOTTOM) {
      m_y[player] = box->Bottom() - fontHeight - imageH;
    } else if (anchorY == Font::ANCHOR_Y_MIDDLE) {
      m_y[player] = box->CentreY();
    }
    m_image[player] = tex;
  }
}

/* A time written into text i: a colour code, minutes, seconds and
 * hundredths (and a symbol when under a minute). */
void RaceGap::SetTime(int player, int time, int symbol) {
  char *text = m_text[player];
  int colour;
  int minutes;
  int seconds;
  int hundredths;
  int absTime;

  m_font[player] = 0;
  // A copy of the time: it takes $a0 (the call's argument) before the test.
  absTime = time;
  if (absTime < 0) {
    absTime = -absTime;
    colour = 0xFF; // red: behind
  } else {
    colour = 0xFF00; // green: ahead
  }
  if (TimeSplit(absTime, &minutes, &seconds, &hundredths)) {
    int minutesShown;

    if (minutes >= 60) {
      minutes = 59; // two digits' worth
    }
    if (minutes == 0) {
      // A workaround: the colour code pinned to $t0, the original's (a global
      // pseudo there, by its register; here a local quantity, which takes $v0).
      register int whiteWord asm("$8") = 0xFFFFFF << 8 | Font::CHAR_COLOUR;

      ((PackedInt *)text)->word = whiteWord;
      text += 4;
      *text++ = symbol;
      *text++ = ' ';
      *text++ = ' ';
    }
    // The minutes read before the colour's store (the original's lw
    // ahead of the swl), into $a1 for the call.
    minutesShown = minutes;
    ((PackedInt *)text)->word = (colour << 8) | Font::CHAR_COLOUR;
    text += 4;
    if (minutesShown > 0) {
      text = IntToStrPad(text, minutesShown, 1, '0');
      *text++ = ' ';
      *text++ = ':';
      *text++ = ' ';
    }
    text = IntToStrPad(text, seconds, 2, '0');
    *text++ = ' ';
    *text++ = ':';
    *text++ = ' ';
    text = IntToStrPad(text, hundredths, 2, '0');
    m_timer[player] = RACE_GAP_SHOW_MS;
  }
  *text = 0;
}

/* Value i slid back, then forward, as its countdown runs. */
void RaceGap::Slide(int player) {
  int timer = m_timer[player];
  /* A workaround: the original's frame has 16 bytes it doesn't use
   * (docs/decomp.md, "Steering that stays") */
  int pad[4] UNUSED;

  if (timer < 0) {
    return;
  }
  /* the frame's time read whole: subtracted straight from the short,
   * GCC narrows its load to an lhu */
  {
    int frameMs = gTimer.m_frameMs;
    m_timer[player] -= frameMs;
  }
  if (timer >= RACE_GAP_SHOW_MS - RACE_GAP_SLIDE_MS) {
    timer -= RACE_GAP_SHOW_MS - RACE_GAP_SLIDE_MS;
    timer = (timer << 12) / RACE_GAP_SLIDE_MS;
    m_x[player] =
        m_to[player] + ((m_from[player] - m_to[player]) * timer >> 12);
  } else if (m_timer[player] < RACE_GAP_SLIDE_MS + 1) {
    int fraction = (timer << 12) / RACE_GAP_SLIDE_MS;
    m_x[player] =
        m_from[player] + ((m_to[player] - m_from[player]) * fraction >> 12);
  } else {
    m_x[player] = m_to[player];
  }
}

// A label: its image, its text in its font and a box behind it (a POLY_F4,
// then a draw mode). The box's top and bottom computed once gives x and y the
// original's saved registers ("Saved register order"); the width an int
// read and copied, sign-extended where it's packed; the font's slot taken by
// address first (the text call's arguments in the original's order; a
// permuter find, Group 5ad).
void RaceGap::Draw(int player) {
  if (m_timer[player] >= 0) {
    int x = m_x[player];
    int y = m_y[player];
    int margin = m_margin[player];
    RECT rect;
    int width;
    int left;
    int textWidth;
    u32 *packet;

    if (m_image[player]) {
      gSpriteMode = Font::MODE_SEMI_TRANS;
      gSpriteLevel = 0x80;
      gSpriteColour.m_word = 0xFFFFFF;
      m_image[player]->Draw(VrmTexture::ALIGN_BOTTOM, x, y);
    }
    Font::s_flags = 0;
    if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey) {
      Font::s_mode = Font::MODE_COLOUR;
      Font::s_grey = 0;
      Font::SetColour();
    }
    {
      Font **font = &gRaceFont0[m_font[player]];

      (*font)->Draw(m_text[player], x + margin, y + 3, &rect);
    }
    /* the width read, then copied (the original's lh $v0, addu $t1,
     * $v0); v kept to the end by its dead store below */
    textWidth = rect.w;
    width = textWidth;
    OPAQUE(
        textWidth); /* a workaround: the sum and the test then read v, not w */
    if (textWidth < textWidth + margin * 2) {
      rect.w = textWidth + margin * 2;
      width = textWidth + margin * 2;
    }
    left = x;
    if (rect.x < left) {
      left = rect.x;
    }
    {
      int top = y;
      int bottom = y + rect.h + 6;

      packet = (u32 *)gPacketNext;
      packet[0] = 5 << GPU_TAG_LEN_SHIFT;
      packet[1] = ((GPU_POLY_F4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) | 0x808080;

      packet[2] = XY(left, top);
      packet[3] = XY(left + (short)width, top);
      packet[4] = XY(left, bottom);
      packet[5] = XY(left + (short)width, bottom);
    }
    /* p not read again from gPacketNext: the asm doesn't change it */
    ADD_PRIM(gOt + 1, gPacketNext);
    /* the mode packet through a pointer of its own, copied from the
     * reloaded global (chunk_44's HudFeed::Draw) */
    {
      u32 *modePacket = (u32 *)gPacketNext;

      modePacket[6] = 1 << GPU_TAG_LEN_SHIFT; // after the quad (6 words)
      modePacket += 6;
      modePacket[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                       2 << GPU_DRAW_RATE_SHIFT);
      gPacketNext = (u8 *)modePacket;
      ADD_PRIM(gOt + 1, modePacket);
      /* A workaround: the step in a do { } while (0), whose loop weight
       * gives the pointer $v0, as HudFeed::Draw's (docs/decomp.md,
       * "Steering that stays") */
      do {
        modePacket += 2;
      } while (0);
      gPacketNext = (u8 *)modePacket;
    }
    /* A workaround: a dead store, which keeps the width's read apart from
     * its copy (docs/decomp.md, "Steering that stays") */
    textWidth = 0;
  }
}

void RaceGap::Clear(int player) {
  m_text[player][0] = 0;
  m_timer[player] = -1;
}

/* Message i set to texture k and placed in box w by the flags' alignment,
 * or under it for the second kind. The box is read with its getters: their
 * ints load with lw (a field read stored straight into a short narrows to
 * lhu). */
void TrickMsg::Place(int player, int image, Screen *box, int flags, int below) {
  VrmTexture *star = (VrmTexture *)Vrm::s_table[29]; // a star
  Font *font = gRaceFont0[1];
  VrmTexture *texture;
  int starStep, imageW, imageH, y;

  imageW = 0;
  imageH = 0;
  m_image[player] = (VrmTexture *)Vrm::s_table[image];
  m_placed[player] = 1;
  m_below[player] = below;
  starStep = star->m_u1 - star->m_u0 + 2;
  texture = m_image[player];
  if (texture) {
    imageW = texture->m_u1 - texture->m_u0 + 1;
    imageH = texture->m_v2 - texture->m_v0 + 1;
  }
  {
    int textHeight = font->m_height + 3;
    y = imageH + textHeight;
  }
  if (below) {
    m_to[player] = box->Bottom() - y - 10;
    m_from[player] = box->Height() + 1;
    m_x[player] = box->CentreX() - (imageW >> 1);
    m_starX[player] = box->CentreX() - (starStep * TRICK_MSG_STARS >> 1);
    m_starY[player] = box->Top() + 32;
  } else {
    int anchorY = flags & (Font::ANCHOR_Y_MIDDLE | Font::ANCHOR_Y_BOTTOM);

    if (!anchorY) {
      m_y[player] = box->Top();
    } else if (anchorY == Font::ANCHOR_Y_BOTTOM) {
      m_y[player] = box->Bottom() - y;
    } else if (anchorY == Font::ANCHOR_Y_MIDDLE) {
      m_y[player] = box->CentreY() - (y >> 1);
    }
    m_to[player] = box->Left();
    m_from[player] = box->X() - imageW;
    m_starX[player] = box->Right() - starStep * TRICK_MSG_STARS;
    m_starY[player] = box->Top();
  }
}

/* Player i's HUD cleared. */
void TrickMsg::Clear(int player) {
  m_placed[player] = 0;
  m_below[player] = 0;
  m_from[player] = 0;
  m_to[player] = 0;
  m_y[player] = 0;
  m_x[player] = 0;
  m_starX[player] = 0;
  m_starY[player] = 0;
  m_value[player] = 0;
  m_unused20[player] = 0;
  m_start[player] = 0;
  m_length[player] = 0;
  m_text[player][0] = 0;
  m_state[player] = STATE_NONE;
  m_image[player] = 0;
  m_progress[player] = 0;
}

/* How far through the trick's track, in 4096ths. */
void TrickMsg::TrickProgress(int player, RaceEntry *entry) {
  if (entry->m_trickState) {
    AnimTrackPlayer *track = &entry->m_player;

    m_progress[player] =
        ((gTimer.m_gameTime - track->m_start) << 12) / track->m_track->m_length;
  }
}

/* Message i's slide stepped by its state at 0x7C: in from 0x04 to 0x08,
 * held, out again; its position written to 0x0C or 0x10. */
void TrickMsg::Update(int player, RaceEntry *entry) {
  int moving = 1;
  int to = m_to[player];
  int from = m_from[player];
  int progress = 0;
  int pos;

  if (m_length[player] > 0) {
    progress = ((gTimer.m_now.m_t - m_start[player]) << 12) / m_length[player];
  }
  switch (m_state[player]) {
  case STATE_IN:
    TrickProgress(player, entry);
    if (progress <= ONE) {
      pos = from + ((to - from) * progress >> 12);
    } else {
      pos = to;
      m_state[player] = STATE_TRICK;
    }
    break;
  case STATE_TRICK:
    moving = 0;
    if (!entry->m_trickState) {
      SetState(player, STATE_MISSED, SECONDS(2), 0);
    } else {
      TrickProgress(player, entry);
    }
    break;
  case STATE_SCORED:
  case STATE_HALF_SCORED:
  case STATE_MISSED:
    moving = 0;
    if (progress > ONE) {
      SetTimer(player, TRICK_MSG_SLIDE_MS);
      m_state[player] = STATE_OUT;
    }
    break;
  case STATE_OUT:
    if (progress <= ONE) {
      pos = to + ((from - to) * progress >> 12);
    } else {
      pos = from;
      m_state[player] = STATE_NONE;
    }
    break;
  case STATE_NONE:
  default:
    moving = 0;
    break;
  }
  if (moving) {
    if (m_below[player]) {
      m_y[player] = pos;
    } else {
      m_x[player] = pos;
    }
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gDashboardRodataPad __attribute__((section(".rodata"))) = 0;

void TrickMsg::SetTimer(int player, int length) {
  m_length[player] = length;
  m_start[player] = gTimer.m_now.m_t;
}

/* Message trick shown to player, sliding in over TRICK_MSG_SLIDE_MS. */
void TrickMsg::Show(int player, int trick) {
  TrickName *name;

  SetTimer(player, TRICK_MSG_SLIDE_MS);
  m_state[player] = STATE_IN;
  name = &gTrickMessages[trick];
  strncpy(m_text[player], name->m_name, sizeof(m_text[player]));
  m_text[player][sizeof(m_text[player]) - 1] = 0;
  m_value[player] = name->m_score;
  if (m_below[player]) {
    m_y[player] = m_from[player];
  } else {
    m_x[player] = m_from[player];
  }
}

void TrickMsg::SetState(int player, int state, int length, int value) {
  SetTimer(player, length);
  m_value[player] = value;
  m_state[player] = state;
}

/* Player i's message drawn: its text, its image with the value beside it,
 * and five stars, those past the score dimmed; whether there was one. */
int TrickMsg::Draw(int player, RaceEntry *unused) {
  int drawn = 0;

  if (m_state[player]) {
    int x = m_x[player];
    int y = m_y[player];
    int k, stars, step;
    VrmTexture *star;

    drawn = 1;
    Font::s_flags = 0;
    if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey) {
      Font::s_mode = Font::MODE_COLOUR;
      Font::s_grey = 0;
      Font::SetColour();
    }
    if (Font::s_colour != 0xFFFFFF) { // white
      Font::s_colour = 0xFFFFFF;
      Font::SetColour();
    }
    gRaceFont0[1]->Draw(m_text[player], x, y, 0);
    if (m_image[player]) {
      VrmTexture *image = m_image[player];
      int halfWidth = (image->m_u1 - image->m_u0 + 1) >> 1;
      int halfHeight = (image->m_v2 - image->m_v0 + 1) >> 1;
      int font;
      int value;

      y += 3 + gRaceFont0[1]->m_height;
      value = m_value[player];
      if ((m_state[player] != STATE_SCORED &&
           m_state[player] != STATE_HALF_SCORED) ||
          (gRace->m_frames & 2)) { // blinking
        char text[16];
        char *end;

        font = 1; // here, not before the test: f then shares the copy of i *
                  // 4's register
        end = IntToStr(text, value);

        if (!value) {
          font = 3;
        } else if (value < 1000) {
          char *suffix;

          if (value >= 100) {
            font = 0;
          }
          *end++ = ' ';
          suffix = gRace->Text(0x31); // the points' unit
          if (suffix) {
            strcpy(end, suffix);
          }
        }
        Font::s_flags = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
        if (Font::s_colour != 0xFF) { // red
          Font::s_colour = 0xFF;
          Font::SetColour();
        }
        gRaceFont0[font]->Draw(text, x + halfWidth, y + halfHeight, 0);
      }
      gSpriteMode = 0;
      gSpriteLevel = 0x80;
      m_image[player]->Draw(0, x, y);
    }
    x = m_starX[player];
    y = m_starY[player];
    star = (VrmTexture *)Vrm::s_table[29];
    stars = m_progress[player] * TRICK_MSG_STARS >> 12;
    step = star->m_u1 - star->m_u0 + 3;
    for (k = 0; k < TRICK_MSG_STARS; k++) {
      if (stars >= k) {
        gSpriteMode = 0;
        gSpriteLevel = 0x80;
      } else {
        gSpriteMode = Font::MODE_SEMI_TRANS; // dimmed
        gSpriteLevel = 0x80;
      }
      star->Draw(0, x, y);
      x += step;
    }
  }
  return drawn;
}

/* Label i, from the layout or its parents. */
HudLabel *HudLayout::Get(int i, int force) {
  HudLabel *found = 0;

  if (force || (m_shown >> i) & 1) {
    found = m_labels[i];
    if (!found && m_parent) {
      found = m_parent->Get(i, 0);
    }
  }
  return found;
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
  Screen *screen = gHudContext.m_screen;
  int mask = gModuleAdding->m_frames;
  int i;

  for (i = first; i <= last; i++) {
    HudLabel *label;
    int x, y;
    char *text;
    HudFrames *frames;

    if ((m_shown >> i) & 1) {
    } else {
      continue;
    }
    label = m_labels[i];
    if (!label || !(frames = label->m_frames)) {
      continue;
    }
    if (label->m_place.fl || !stored) {
      HudLabel *parent;
      int parentPos, parentSize, parentIndex, anchorX, anchorY;

      x = label->m_place.bx;
      y = label->m_baseY;
      parentIndex = label->m_links.px;
      anchorX = label->m_style.ax;
      if (parentIndex != -1 && (parent = m_labels[parentIndex]) != 0) {
        parentPos = parent->m_rect.x;
        parentSize = parent->m_rect.w;
      } else {
        parentPos = 0;
        parentSize = screen->m_innerW;
      }
      if (anchorX & (Font::ANCHOR_X_MIDDLE | Font::ANCHOR_X_RIGHT)) {
        if (anchorX & Font::ANCHOR_X_MIDDLE) {
          parentSize >>= 1;
        }
        x += parentSize;
      }
      x += parentPos;
      parentIndex = label->m_links.py;
      anchorY = label->m_style.ay;
      if (parentIndex != -1 && (parent = m_labels[parentIndex]) != 0) {
        parentPos = parent->m_rect.y;
        parentSize = parent->m_rect.h;
      } else {
        parentPos = 0;
        parentSize = screen->m_innerH;
      }
      if (anchorY & (Font::ANCHOR_Y_MIDDLE | Font::ANCHOR_Y_BOTTOM)) {
        if (anchorY & Font::ANCHOR_Y_MIDDLE) {
          parentSize >>= 1;
        }
        y += parentSize;
      }
      y += parentPos;
      label->m_place.x = x;
      label->m_place.y = y;
    } else {
      x = label->m_place.x;
      y = label->m_place.y;
    }
    {
      int frameIndex = label->m_style.frame * gHudContext.m_player;

      if (label->m_style.ind) {
        text = frames->m_texts[frameIndex];
      } else {
        text = &frames->m_chars[frameIndex];
      }
    }
    if (!text) {
      continue;
    }
    {
      int *colours = gHudColours;
      u32 colourIndex, rgb;

      if (label->m_timing.timer > 0) {
        label->m_timing.timer -= gTimer.m_elapsed;
        if (label->m_timing.timer > 0) {
          goto c1;
        }
      }
      colourIndex = label->m_timing.c2 & 0x1F;
      goto have;
    c1:
      colourIndex = label->m_timing.c1 & 0x1F;
    have:
      rgb = colours[colourIndex] & 0xFFFFFF;
      if (rgb != (u32)Font::s_colour) {
        Font::s_colour = rgb;
        Font::SetColour();
      }
    }
    Font::s_flags = label->m_links.z2 | label->m_links.z1;
    if (label->m_timing.timer > 0 && !(label->m_timing.mask & mask)) {
      continue;
    }
    {
      int offsetX = gScreen->m_left;
      int offsetY = gScreen->m_top;

      gRaceFont0[label->m_style.font]->Draw(text, x + offsetX, y + offsetY,
                                            &label->m_rect);
      label->m_rect.x -= offsetX;
      label->m_rect.y -= offsetY;
    }
  }
}

/* The six settings stored; whether the first four are all set. The first
 * store is to an array element: as a scalar's, the scheduler (it runs
 * backwards) took it for one no store through w can reach and moved it
 * after the others, where the original stores it first. */
int HudContext::Set(Race *race, RaceEntry *entry, int index, Screen *screen,
                    int player, int frame) {
  int complete;
  HudContext *context = &gHudContext;

  gHudContext.m_race = race;
  context->m_entry = entry;
  context->m_index = index;
  context->m_screen = screen;
  context->m_player = player;
  context->m_frame = frame;
  complete = 0;
  if (race && entry && index != -1) {
    complete = screen != 0;
  }
  return complete;
}

void HudContext::Clear() {
  HudContext *context = &gHudContext;

  gHudContext.m_race = 0;
  context->m_entry = 0;
  context->m_index = -1;
  context->m_screen = 0;
  context->m_player = -1;
}

extern u32 gRacerColours[4]; // the racers' colours
/* The progress gauge: a line between its ends (along x or y, whichever
 * differ) and a mark for each racer in the race where it is along it, in
 * its colour (red for the others), shown while the clock has its lap's bit;
 * with both ends the same, Display::PlaceProgressGauge instead. */
void CModuleMr3::ProgressGaugeDraw(Display *display) {
  int startX = gProgressGauge[0];
  int endX = gProgressGauge[1];
  int startY = gProgressGauge[2];
  int endY = gProgressGauge[3];

  if (startX != endX || startY != endY) {
    Race *race;
    u32 *packet;
    int i;

    display->SelectScreen(12); // the whole screen's
    if (startX != endX) {
      packet = (u32 *)gPacketNext;
      packet[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFFFF);
      packet[0] = 3 << GPU_TAG_LEN_SHIFT;
      packet[2] = XY(startX, startY);
      packet[3] = XY(endX, startY);
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 0x10;
    } else {
      packet = (u32 *)gPacketNext;
      packet[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFFFF);
      packet[0] = 3 << GPU_TAG_LEN_SHIFT;
      packet[2] = XY(startX, startY);
      packet[3] = XY(startX, endY);
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 0x10;
    }
    race = (Race *)m_race;
    // The racer's pointer stepped in two places (the racer drawn, through skip,
    // and not in the race): loop.c counts each step against a giv of it, so the
    // first pass reduces only m_10's address with m_38's and m_43's off it (all
    // three together are worth one step: 3 * 62 * (9 - 8) >= the loop's 134
    // insns) and the second pass leaves those two off that pointer (2 * 62 * (6
    // - 8) < 0), the original's three pointers (+0, +0x10, +0x14, group D70).
    // With one step (r-- in the for) the second pass makes +0x33 a pointer of
    // its own.
    RaceEntry *entry = &race->m_entries[RACE_MAX_ENTRIES - 1];
    for (i = RACE_MAX_ENTRIES - 1; i >= 0; i--) {
      if ((((u32)entry->m_flags) >> 6) & 1) {
        // A workaround (group D87b): the colour pinned to the original's $t0
        // (free, with the first arm's halves as the original's, it swaps
        // $t0/$a3 with py)
        register u32 colour asm("$8") =
            gRacerColours[(int)(((u32)entry->m_flags) << 26) >> 27];
        // A workaround (group D81b): side pinned to the original's $t2, which
        // lets it be read before the colour's test as the original's (free,
        // read there, it outranks b and the two swap $t1/$t2; group D75)
        register int side asm("$10");
        int blinkBit = 0x7FFFFFFF; // always
        int progress;
        // The marker's other corner, shared by both arms (the first's far end x
        // and tip y, the second's tip x and far end y): one variable each
        // across the arms, global alloc gives the second arm's tip x the
        // original's $t1 (10 to 6 aligned, group D87)
        int cornerX, cornerY;

        side = entry->m_align;
        if (entry->m_index != -1) {
          colour = 0xFF0000;
        }
        int lapProgress = entry->m_lapProgress;
        int lastLapProgress = entry->m_lastLapProgress;
        // A workaround: the original loads the first position into $v0, copies
        // it into the test's $v1 and negates the load (addu $v1, $v0, $zero); a
        // plain copy is folded, and the negation then reads the copy (group
        // D73).
        progress = lapProgress;
        OPAQUE(progress);
        if (progress < 0) {
          blinkBit = 1 << -lapProgress;
          progress = lastLapProgress;
          if (progress < 0) {
            goto skip;
          }
        }
        if (!(gTimer.m_now.m_t & blinkBit)) {
          goto skip;
        }
        if (startX != endX) {
          int offset = MULSHIFT(progress, endX - startX, 24);
          // A workaround (group D87b): a pinned to the original's $a0 (free, it
          // swaps $a0/$a1 with c)
          register int markPos asm("$4") = startX + offset;
          cornerX = markPos + 20;
          // A workaround: the original copies y0 for the side's three ends
          // (addu $a1, $s1, $zero), and that copy holding $a1 moves w,
          // h, px and col to the original's registers (131 to 55 aligned,
          // group D70); CSE folds a plain copy.
          int baseY = startY;

          OPAQUE(baseY);
          int length = cornerX - markPos;
          // A workaround (group D73): m (the product's copy, in $v1) kept live
          // past px makes $v1 a hard conflict of px, so px's preference for it
          // (its andi's) is pruned and h, allocated first, takes $v1 as the
          // original's.
          KEEP_LIVE(offset);
          int halfLength = length >> 1;

          if (side & Font::ANCHOR_Y_MIDDLE) {
            cornerY = baseY - (length >> 2);
          } else {
            cornerY = baseY + halfLength;
            if (!(side & Font::ANCHOR_Y_BOTTOM)) {
              cornerY = baseY - halfLength;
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
            u32 tag = 6 << GPU_TAG_LEN_SHIFT;
            u32 codeWord = colour | GPU_POLY_G3 << GPU_CODE_SHIFT;
            DELAY_SLOT_BARRIER();
            u32 *markPacket = (u32 *)gPacketNext;
            // A workaround (group D87b): a's low half pinned to the original's
            // $a1 (free, with a pinned, it is made in place in a's $a0 and py
            // << 16 takes $a1)
            register int markXLow asm("$5") = markPos & 0xFFFF;

            markPacket[0] = tag;
            markPacket[1] = codeWord;
            markPacket[3] = colour;
            markPacket[5] = colour;
            markPacket[2] = markXLow | (startY << 16);
            markPacket[4] = markXLow | (cornerY << 16);
            markPacket[6] = XY(cornerX, startY);
          }
          ADD_PRIM(gOt + 1, gPacketNext);
          gPacketNext += 0x1C;
        } else if (startY != endY) {
          int offset = MULSHIFT(progress, endY - startY, 24);
          int markPos = endY - offset;
          cornerY = markPos - 20;
          int length = markPos - cornerY;
          // A workaround: as the first arm's, h then takes $v1 (group D73).
          KEEP_LIVE(offset);
          int halfLength = length >> 1;

          if (side & Font::ANCHOR_X_MIDDLE) {
            cornerX = startX + (length >> 2);
          } else {
            cornerX = startX + halfLength;
            if (!(side & Font::ANCHOR_X_RIGHT)) {
              cornerX = startX - halfLength;
            }
          }
          {
            u32 *markPacket = (u32 *)gPacketNext;

            markPacket[1] = colour | GPU_POLY_G3 << GPU_CODE_SHIFT;
            markPacket[0] = 6 << GPU_TAG_LEN_SHIFT;
            markPacket[3] = colour;
            markPacket[5] = colour;
            markPacket[2] = XY(startX, markPos);
            markPacket[4] = XY(cornerX, markPos);
            markPacket[6] = XY(startX, cornerY);
          }
          ADD_PRIM(gOt + 1, gPacketNext);
          gPacketNext += 0x1C;
        }
      skip:
        // side's life to here (group D75; still needed with the pin: 14
        // without)
        KEEP_LIVE(side);
        entry--;
        continue;
      }
      entry--;
    }
  } else {
    display->PlaceProgressGauge(this);
  }
}

/* The dashboard at x, y for the racer shown (w[1]): its scale, the engine
 * speed, the gear and its warnings, then whether it's lit. */
void Dashboard::Show(int x, int y) {
  HudContext *context = &gHudContext;
  RaceEntry *shown = context->m_entry;

  if (shown && (int)(shown->m_flags << 26) >> 27 == RaceEntry::KIND_PLAYER &&
      (!shown->m_cockpitView ||
       gRace->m_race->m_settings->m_discipline ==
           RaceSettings::DISCIPLINE_MOTOCROSS ||
       gRace->m_race->m_settings->m_discipline ==
           RaceSettings::DISCIPLINE_SUPERCROSS)) {
    int scale, isPlayer, beep, lit;
    RaceEntry *entry;
    CobjetMotoHumain *bike;
    int gear;

    scale = (gDisplay->m_width << 12) / 320;
    gDashboard.SetScale(scale,
                        scale * context->m_screen->m_lens.m_yScale >> 12);
    entry = context->m_entry;
    isPlayer = (int)(entry->m_flags << 26) >> 27 == RaceEntry::KIND_PLAYER;
    bike = (CobjetMotoHumain *)entry->m_bike; // kind 1: the human's
    gDashboard.SetPosition(x - 0x56, y - 0x2C);
    gDashboard.SetRevs(bike->m_revsShown);
    if (isPlayer) {
      int frame = context->m_frame;
      int warn = 0;
      int shiftUp;

      if (bike->m_overheated) {
        warn = 1;
        if ((frame & 7) < 3) {
          warn = 0;
        }
      }
      beep = 0;
      if (bike->m_overheated) {
        beep = !(frame & 7);
      }
      if (beep) {
        Sfx::Play(0x44, VOLUME(100));
      }
      gear = bike->m_gearShown;
      shiftUp = 0;
      if (!(((frame + 4) & 7) < 3)) {
        shiftUp = bike->ShouldShiftUp() != 0;
      }
      gDashboard.m_gear = gear;
      gDashboard.m_shift = shiftUp;
      PutShort(&gDashboard.m_bar, bike->m_heat);
      gDashboard.m_warn = warn;
    } else {
      /* read into an int first: stored straight to the short, the
       * s8 is loaded unsigned and sign-extended by shifts */
      int gear = bike->m_gearShown;

      gDashboard.m_gear = gear;
      gDashboard.m_shift = 0;
    }
    if (gRace->m_race->m_settings->m_discipline !=
        RaceSettings::DISCIPLINE_TRIAL) {
      lit = 0;
      if (gRace->m_race->m_settings->m_discipline !=
              RaceSettings::DISCIPLINE_FREESTYLE &&
          (!(gRace->m_race->m_mode & Race::MODES_TWO_PLAYERS) ||
           gGameState.m_settings.m_splitMode == 1)) {
        lit = 1;
      }
      gDashboard.Draw(lit);
    }
  }
}

void CModuleMr3::DrawPauseText() {
  if (gTimer.m_now.m_t & 0x100) { // blinking
    Font *font;
    RECT rect;

    Font::s_flags = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
    font = (Font *)Vrm::s_table[18];
    if (Font::s_colour != 0xFFFF) { // yellow
      Font::s_colour = 0xFFFF;
      Font::SetColour();
    }
    sprintf(gTextWork, "PAUSE");
    if (gDisplay->m_screens.CurrentRect(&rect)) {
      int x = gScreen->m_cx;
      int y = gScreen->m_innerH;

      font->Draw(gTextWork, x, y / 2, 0);
    }
  }
}

extern MapMarker gMapMarkers[RACE_MAX_ENTRIES];
extern int gMapDistanceShifts[7]; // the distances' shifts

// The map's edge markers: fills a marker for each racer shown (not `me`), has
// MapMarker::Sort sort them into a list, and draws each one the flags show as a
// small triangle (a POLY_F3 and a draw mode packet). One pointer, m, walks the
// markers and then the list.
void MapMarker::Draw(Race *race, Camera *camera, RaceEntry *me, int range) {
  u32 bits = gGameState.m_bits;
  int edge = bits >> 1;
  edge &= 1;
  int show = (bits >> 2) & 1;
  MapMarker *list;

  if (bits & 1) {
    show |= (1 << KIND_LEFT) | (1 << KIND_RIGHT);
  }
  if (edge) {
    show |= 1 << KIND_BEHIND;
  }
  if (show) {
    list = 0;
    MotoBase *bodies[RACE_MAX_ENTRIES + 1]; // and a 0
    MotoBase **body = bodies;
    int racing = 0;
    int i;
    int filled;
    RaceEntry *entry;
    MapMarker *marker;
    RaceEntry *last;

    entry = race->m_entries;
    last = &race->m_entries[RACE_MAX_ENTRIES - 1];
    do {
      if ((((u32)last->m_flags) >> 6) & 1) {
        racing++;
      }
    } while (last-- != entry);
    i = 0;
    filled = 0;
    marker = gMapMarkers;
    do {
      if (((((u32)entry->m_flags) >> 6) & 1) && entry != me) {
        *body++ = entry->m_bike;
        marker->m_dist = 0x7FFFFFFF; // the farthest
        marker->place = race->m_placeOf[i];
        marker->who = i;
        marker->m_next = 0;
        marker->kind = KIND_ON_SCREEN;
        if (entry->m_index == -1) {
          marker->m_colour =
              gRacerColours[(int)(((u32)entry->m_flags) << 26) >> 27];
        } else {
          marker->m_colour = 0xFF0000;
        }
        marker++;
        filled++;
      }
      entry++;
      i++;
    } while (i <= racing - 1);
    *body = 0;
    if (filled > 0) {
      list = MapMarker::Sort(gMapMarkers, camera, bodies, range);
    }
    for (marker = list; marker; marker = marker->m_next) {
      int bit = 1 << marker->kind;

      if (show & bit) {
        int *shift = &gMapDistanceShifts[range];
        u32 colour = ~((marker->m_dist << 8) >> *shift) & 0xFF;
        // Pinned (group D32): the join's pointer in $v0 and each arm's draw
        // mode packet in $a0, as the original's (it copies one to the other in
        // each arm and steps the copy at the join; plain, both share $v1)
        register u32 *modeEnd asm("$2");
        int x;
        int y;
        int baseX;
        int baseY;

        if (marker->kind == KIND_BEHIND) {
          marker->y = gScreen->m_bottom - 14;
        }
        if (bit & ((1 << KIND_LEFT) | (1 << KIND_RIGHT))) {
          x = marker->x;
          y = marker->y;
          baseX = x - 6;
          if (bit & (1 << KIND_LEFT)) {
            baseX = x + 6;
          }
          u32 *packet = (u32 *)gPacketNext;
          packet[0] = 4 << GPU_TAG_LEN_SHIFT;
          packet[1] = colour | (GPU_POLY_F3 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT;
          baseY = y - 4;
          packet[2] = XY(baseX, baseY);
          packet[3] = XY(baseX, y + 4);
          packet[4] = XY(x, y);
          ADD_PRIM(gOt + 1, gPacketNext);
          register u32 *modePacket asm("$4") = (u32 *)gPacketNext;
          modePacket[5] = 1 << GPU_TAG_LEN_SHIFT;
          modePacket += 5;
          modePacket[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
          {
            unsigned long *orderingTable = gOt + 1;

            gPacketNext = (u8 *)modePacket;
            ADD_PRIM(orderingTable, modePacket);
          }
          modeEnd = modePacket;
        } else {
          x = marker->x;
          baseX = x - 4;
          baseY = marker->y;
          y = baseY + 6;
          u32 *packet = (u32 *)gPacketNext;
          packet[1] = colour | (GPU_POLY_F3 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT;
          packet[2] = XY(baseX, baseY);
          packet[0] = 4 << GPU_TAG_LEN_SHIFT;
          packet[3] = XY(x + 4, baseY);
          packet[4] = XY(x, y);
          ADD_PRIM(gOt + 1, gPacketNext);
          register u32 *modePacket asm("$4") = (u32 *)gPacketNext;
          modePacket[5] = 1 << GPU_TAG_LEN_SHIFT;
          modePacket += 5;
          modePacket[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
          {
            unsigned long *orderingTable = gOt + 1;

            gPacketNext = (u8 *)modePacket;
            ADD_PRIM(orderingTable, modePacket);
          }
          modeEnd = modePacket;
        }
        gPacketNext = (u8 *)(modeEnd + 2);
      }
    }
  }
}

/* Was chunk_58's head: the map, its markers, the start's lights
 * (docs/matching/issue-59-langimg-chunk58.md) */

// The steps' lengths (12), reached through $gp (the file's _SMALL list).
// An array: StartLights::Init's read may alias its stores into the lights and
// stays between them, as the original's (a scalar's moves above them).
extern short gStartLightSteps[START_LIGHTS_STEP_COUNT];

extern "C" {
void DashboardStaticInit(void);
}

void MapMarker::Reset() {
  int i = 5;
  MapMarker *marker = gMapMarkers;

  for (; i != 0; i--) {
    marker->who = MAP_MARKER_WHO_NONE;
    marker++;
  }
}

// By the map's kind: the values MapMarker::Draw loads into the GTE's data
// register 2 and control register 14
extern int gMapMarkerOffsets[7];
extern int gMapMarkerHeights[7];

/* The bodies' markers on the map's edge, sorted by distance: each body's
 * position projected through the camera, clamped to the screen's bounds. */
MapMarker *MapMarker::Sort(MapMarker *marker, Camera *camera, MotoBase **bodies,
                           int range) {
  // A workaround: list pinned to the original's $s3, set at the top as there.
  // Unpinned, its life from the top puts it under &r's and &r2's pointers
  // (group D36b, 46 to 16 off).
  register MapMarker *list asm("$19") = 0;
  MotoBase *body = *bodies++;
  int limit = 1 << gMapDistanceShifts[range];
  Matrix view;
  Matrix viewBehind;
  Vector3 offset;
  CameraLens *lens;
  int left, right, top, bottom;
  int zsf3, zsf4;
  int distance;
  int screenXY, flag;
  int x, y;
  int dy;
  int dx;
  int dz;
  MapMarker *next, *prev;

  GTE_MTC2(gMapMarkerOffsets[range], 2);
  GTE_MTC2(0, 3);
  GTE_CTC2(0, 13);
  GTE_CTC2(gMapMarkerHeights[range], 14);
  GTE_CTC2(0, 15);
  GTE_CTC2(0, 5);
  GTE_CTC2(0, 6);
  GTE_CTC2(0, 7);
  lens = camera->m_lens;
  {
    int otScale = lens->m_otLength << 16;
    int farHalf = lens->m_curFar << 11;

    zsf3 = otScale / ((lens->m_curFar << 12) + farHalf);
    zsf4 = otScale / (lens->m_curFar << 13);
  }
  GTE_CTC2(zsf3, 29);
  GTE_CTC2(zsf4, 30);
  view = camera->m_viewRot;
  view.ScaleRowY(lens);
  viewBehind = view;
  viewBehind.m[2][0] = -viewBehind.m[2][0];
  viewBehind.m[2][1] = -viewBehind.m[2][1];
  viewBehind.m[2][2] = -viewBehind.m[2][2];
  left = gScreen->m_left;
  right = gScreen->m_right;
  top = gScreen->m_top;
  bottom = gScreen->m_bottom;
  do {
    // The matrices' pointers at the loop's top: loop moves them out, the
    // original's copy of the scaling's $a0 into $s5 and &r2 in $s4.
    Vector3 *offsetPtr =
        &offset; // hoisted first, as the original's $t7 (group D36b)
    Matrix *viewPtr = &view;
    Matrix *viewBehindPtr = &viewBehind;

    if (body->m_matp) {
      body->m_matp->GetTrans(offset);
      *offsetPtr -= camera->m_pos;
      *offsetPtr >>= 5;
      dx = offset.vx;
      dy = offset.vy;
      dz = offset.vz;
      {
        // A workaround: the first shift pinned to the original's $v0 (and sy,
        // below, to $a0): the shifts then take $v0/$a0/$v1 and the sums
        // $v0/$a0/$v1 (group D36c)
        register int scaledX asm("$2") = dx >> 4;

        GTE_SET_IR(scaledX, dy >> 4, dz >> 4);
      }
      gte_sqr0();
      {
        int squareX;
        register int squareY asm("$4");
        int squareZ;

        GTE_MFC2(squareX, 25);
        GTE_MFC2(squareY, 26);
        GTE_MFC2(squareZ, 27);
        distance = squareX + squareY + squareZ;
      }
      // A workaround: the comparison pinned to the original's $v1. A pinned set
      // isn't raised in sched1, so it then went above the store and lim's
      // reload with it; the do-while's loop note makes the store a barrier, and
      // the comparison follows it.
      register int inRange asm("$3");

      do {
      } while (0);
      marker->m_dist = distance;
      inRange = distance < limit;
      if (inRange) {
        GTE_SET_LIGHT_MEM(body->m_matp);
        GTE_MVMVA(1, 1, 1, 1, 0);
        GTE_SET_ROT_MEM(viewPtr);
        {
          int turnedX, turnedY, turnedZ;

          GTE_MFC2(turnedX, 9);
          GTE_MFC2(turnedY, 10);
          GTE_MFC2(turnedZ, 11);
          turnedX += dx;
          turnedY += dy;
          turnedZ += dz;
          {
            // A workaround: the halves' sum pinned to the original's $v0, its
            // high half to $v1 (a hard register gives no tie, so the sum takes
            // the low half's $v0). OPAQUE hides the halves' disjoint bits,
            // which combine otherwise turns into an `or` when it merges the
            // copy into $v0.
            register int highY asm("$3") = turnedY << 16;

            OPAQUE(highY);
            register int pointXY asm("$2") = highY + (turnedX & 0xFFFF);

            GTE_SET_V0(pointXY, turnedZ);
          }
        }
        gte_rtps();
        GTE_MFC2(screenXY, 14);
        GTE_CFC2(flag, 31);
        if (flag < 0) {
          if (flag & 0x40000) {
            GTE_SET_ROT_MEM(viewBehindPtr);
            gte_rtps();
            GTE_MFC2(screenXY, 14);
          }
          {
            // The flag reread into a value of its own, which the original has
            // in $v1 (as flag, its $v0 kept sxy out of $v1 and the bounds moved
            // up one)
            int flagAgain;

            GTE_CFC2(flagAgain, 31);
          }
          marker->kind = KIND_BEHIND;
        }
        x = (short)screenXY;
        y = screenXY >> 16;
        if (x < left + MAP_MARKER_EDGE_MARGIN) {
          marker->x = left + MAP_MARKER_EDGE_MARGIN;
          marker->kind = KIND_LEFT;
        } else if (x > right - MAP_MARKER_EDGE_MARGIN) {
          marker->x = right - MAP_MARKER_EDGE_MARGIN;
          marker->kind = KIND_RIGHT;
        } else {
          marker->x = x;
        }
        if (y > bottom - MAP_MARKER_EDGE_MARGIN) {
          marker->kind = KIND_BEHIND;
        } else if (y < top + MAP_MARKER_EDGE_MARGIN) {
          marker->y = top + MAP_MARKER_EDGE_MARGIN;
        } else {
          marker->y = y;
        }
        if (!list) {
          list = marker;
        } else if (distance < list->m_dist) {
          marker->m_next = list;
          list = marker;
        } else {
          next = list;
          do {
            prev = next;
            next = prev->m_next;
          } while (next && next->m_dist < distance);
          marker->m_next = next;
          prev->m_next = marker;
        }
      }
    }
    body = *bodies++;
    marker++;
  } while (body);
  return list;
}

/* The lamps cleared: their three images, the size, the first step. */
void StartLights::Init(int now) {
  memset(this, 0, sizeof(StartLights));
  m_img[LAMP_OFF] = (VrmTexture *)Vrm::s_table[159];
  m_img[LAMP_RED] = (VrmTexture *)Vrm::s_table[160];
  m_img[LAMP_GREEN] = (VrmTexture *)Vrm::s_table[161];
  m_w = START_LIGHTS_FULL_W;
  m_h = START_LIGHTS_FULL_H;
  m_len = gStartLightSteps[STEP_GROW];
  m_start = now;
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
  CModuleMr3 *module = gRace;
  RaceEntry *entry = 0;
  int entryIndex = module->m_playerEntry[0];
  Race *race = module->m_race;
  int progress, size;
  int beep, voice;

  if (entryIndex >= 0) {
    entry = &race->m_entries[entryIndex];
  }
  if (gDisplay->m_screens.m_layout == 2) {
    m_x = 0x80;
    m_y = 0x80;
  } else if (!entry->m_cockpitView) {
    m_x = 0x100;
    m_y = 50;
  } else {
    m_x = 0x80;
    m_y = 50;
  }
  if (m_progress == ONE) {
    m_start = now;
    if (++m_step >= START_LIGHTS_STEP_COUNT) {
      m_step = STEP_DONE;
    }
    {
      short *step = gStartLightSteps + m_step;

      m_len = *step;
    }
  }
  progress = ((now - m_start) << 12) / m_len;
  m_progress = progress;
  {
    int clamped;

    if (progress >= 0) {
      clamped = ONE;
      if (progress <= ONE) {
        clamped = progress;
      }
    } else {
      clamped = 0;
    }
    m_progress = clamped;
  }
  beep = -1;
  voice = -1;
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
    size = m_progress;
    m_w = (u32)(size * 75) >> 11;
    m_h = (u32)(size * 25) >> 11;
    break;
  case STEP_RED_1:
    m_kind[0] = LAMP_RED;
    m_level[0] = m_progress * 255 >> 12;
    if (!m_progress) {
      beep = 0x42;
      voice = 0x25;
    }
    break;
  case STEP_RED_2:
    m_kind[1] = LAMP_RED;
    m_level[1] = m_progress * 255 >> 12;
    if (!m_progress) {
      beep = 0x42;
      voice = 0x26;
    }
    break;
  case STEP_RED_3:
    m_kind[2] = LAMP_RED;
    m_level[2] = m_progress * 255 >> 12;
    if (!m_progress) {
      beep = 0x42;
      voice = 0x27;
    }
    break;
  case STEP_GO:
    m_kind[5] = m_kind[4] = m_kind[3] = LAMP_GREEN;
    {
      int level = m_progress * 255 >> 12;

      m_level[0] = m_level[1] = m_level[2] = ~level;
      m_level[3] = m_level[4] = m_level[5] = level;
    }
    if (!m_progress) {
      beep = 0x43;
      voice = 0x28;
    }
    break;
  case STEP_SHRINK:
    size = ONE;
    size -= m_progress;
    m_w = (u32)(size * 75) >> 11;
    m_h = (u32)(size * 25) >> 11;
    break;
  }
  Sfx::Play(beep, VOLUME(100));
  Sfx::Play(voice, VOLUME(100));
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
    RECT rect;
    u_long *packet;

    gScreen->GetRect(&rect);
    // h first: the original loads it before w (group D46, 54 to 50 aligned)
    rect.h--;
    rect.w--;
    {
      // The first area's packet pointer a local of its own (group D46, 60 to 54
      // aligned): one function-wide p took $t2 in every section, the original's
      // is in $a2, loaded after the rectangle's fields
      u_long *areaPacket = (u_long *)gPacketNext;

      {
        int bufferY;

        ((AreaPacket *)areaPacket)->m_00 = 2 << GPU_TAG_LEN_SHIFT;
        bufferY = gDrawBuffer << 8;
        ((AreaPacket *)areaPacket)->m_04 =
            GPU_DRAW_AREA_TOP_LEFT << GPU_CODE_SHIFT |
            (((rect.y + bufferY) & GPU_AREA_COORD_MASK) << GPU_AREA_Y_SHIFT) |
            (rect.x & GPU_AREA_COORD_MASK);
        ((AreaPacket *)areaPacket)->m_08 =
            GPU_DRAW_AREA_BOTTOM_RIGHT << GPU_CODE_SHIFT |
            (((rect.y + rect.h + bufferY) & GPU_AREA_COORD_MASK)
             << GPU_AREA_Y_SHIFT) |
            ((rect.x + rect.w) & GPU_AREA_COORD_MASK);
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
      gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
      gPacketNext += 12;
    }
    gSpriteLevel = m_level[3];
    m_img[m_kind[3]]->Draw(VrmTexture::ALIGN_CENTRE, m_x - 0x20, m_y - 1);
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
    gSpriteLevel = m_level[4];
    m_img[m_kind[4]]->Draw(VrmTexture::ALIGN_CENTRE, m_x, m_y - 1);
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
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
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
    gSpriteLevel = m_level[0];
    m_img[m_kind[0]]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                           m_x - 0x20, m_y + 1);
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
    gSpriteLevel = m_level[1];
    m_img[m_kind[1]]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                           m_x, m_y + 1);
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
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
      int width = m_w;
      int y = m_y;
      // The first point's x + 1 and y - 20 in locals (group D52): computed
      // first, then the mask and the shift, as the original's (written in the
      // expressions, sched2's tie put the mask before y - 20)
      int barLeft = x + 1;
      int barTop = y - 20;
      u_long topLeft, topRight, bottomLeft, bottomRight;

      topLeft = (barLeft & 0xFFFF) | (barTop << 16);
      topRight = ((x + width - 1) & 0xFFFF) | (barTop << 16);
      bottomLeft = (barLeft & 0xFFFF) | ((y - 16) << 16);
      bottomRight = ((x + width - 1) & 0xFFFF) | ((y - 16) << 16);
      // A block local (group D49): the original's $a3, loaded after the fields;
      // with the function's p the pointer was $t2 here and in every later
      // section
      u_long *barPacket = (u_long *)gPacketNextLink.m_next;

      barPacket[0] = 5 << GPU_TAG_LEN_SHIFT;
      barPacket[1] = (GPU_POLY_F4 << GPU_CODE_SHIFT) | 0x404040;
      barPacket[2] = topLeft;
      barPacket[3] = topRight;
      barPacket[4] = bottomLeft;
      barPacket[5] = bottomRight;
    }
    // ADD_PRIM, and the outline's step without a `do` (group D52, 10 to 4
    // aligned: the outline's constants before its pointer copy and step, as the
    // original's)
    ADD_PRIM(gOt + 1, gPacketNextLink.m_next);

    // The box's outline: three sides as a polyline, then the fourth
    {
      u_long *nextPacket;

      packet = (u_long *)gPacketNextLink.m_next;
      nextPacket = packet + 6;
      gPacketNextLink.m_next = (u8 *)nextPacket;
      packet[6] = 6 << GPU_TAG_LEN_SHIFT;
      nextPacket[6] = GPU_POLYLINE_END;
      nextPacket[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | 0xFFFFFF);
      nextPacket[2] = (u16)m_left | (m_top << 16);
      nextPacket[3] = ((m_left + m_w) & 0xFFFF) | (m_top << 16);
      nextPacket[4] = ((m_left + m_w) & 0xFFFF) | ((m_top + m_h) << 16);
      nextPacket[5] = (u16)m_left | ((m_top + m_h) << 16);
    }
    // A statement expression, and the last area's link too, without the step's
    // `do` (group D49: the last area's copy in the gOt load's delay slot); with
    // the scratch output (D52)
    ADD_PRIM_X(gOt + 1, gPacketNextLink.m_next);
    {
      u_long *nextPacket;

      packet = (u_long *)gPacketNextLink.m_next;
      nextPacket = packet + 7;
      gPacketNextLink.m_next = (u8 *)nextPacket;
      packet[7] = 3 << GPU_TAG_LEN_SHIFT;
      nextPacket[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFFFFFF);
      nextPacket[2] = (u16)m_left | ((m_top + m_h) << 16);
      nextPacket[3] = (u16)m_left | (m_top << 16);
    }
    ADD_PRIM(gOt + 1, gPacketNextLink.m_next);

    // The box, in the player's colour
    {
      // Its pointer a local of its own as well (group D46, 50 to 42 aligned)
      u_long *boxPacket = (u_long *)gPacketNextLink.m_next;

      boxPacket[4] = 5 << GPU_TAG_LEN_SHIFT;
      boxPacket += 4;
      gPacketNextLink.m_next = (u8 *)boxPacket;
      boxPacket[1] = gTrackBoxColours[((GameState *)gGameStatePtr)->m_track] |
                     GPU_POLY_F4 << GPU_CODE_SHIFT;
      boxPacket[2] = (u16)m_left | (m_top << 16);
      boxPacket[3] = ((m_left + m_w) & 0xFFFF) | (m_top << 16);
      boxPacket[4] = (u16)m_left | ((m_top + m_h) << 16);
      boxPacket[5] = ((m_left + m_w) & 0xFFFF) | ((m_top + m_h) << 16);
      ADD_PRIM_X(gOt + 1,
                 gPacketNextLink.m_next); // with the scratch output (D52)
    }

    // Drawing kept to the box
    {
      u_long *nextPacket;

      packet = (u_long *)gPacketNextLink.m_next;
      nextPacket = packet + 6;
      packet[6] = 2 << GPU_TAG_LEN_SHIFT;
      gPacketNext = (u8 *)nextPacket;
      {
        int bufferY = gDrawBuffer << 8;

        nextPacket[1] =
            GPU_DRAW_AREA_TOP_LEFT << GPU_CODE_SHIFT |
            (((m_top + bufferY) & GPU_AREA_COORD_MASK) << GPU_AREA_Y_SHIFT) |
            (m_left & GPU_AREA_COORD_MASK);
        nextPacket[2] = GPU_DRAW_AREA_BOTTOM_RIGHT << GPU_CODE_SHIFT |
                        (((m_top + m_h + bufferY) & GPU_AREA_COORD_MASK)
                         << GPU_AREA_Y_SHIFT) |
                        ((m_left + m_w) & GPU_AREA_COORD_MASK);
      }
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 12;
    }
  }
}

void Mr3Pic::SetPlace(SVector *place) {
  m_boxFrom = *place;
  m_box = *place;
  m_boxTo = *place;
  m_progress = ONE;
}

void Mr3Pic::MoveTo(SVector *place, int time) {
  m_boxFrom = m_box;
  m_boxTo = *place;
  m_moveStart = gTimer.m_runTime;
  m_moveTime = time;
  m_progress = 0;
}

/* The camera moved along: both pairs interpolated by the time elapsed. The
 * second pair's last three products are in their stores (the original's
 * multiplies there come after the first stores; a permuter hint). */
void Mr3Pic::Update() {
  int elapsed = gTimer.m_runTime - m_moveStart;
  int length;
  int clamped = 0;
  int progress;
  int stepX, stepY, stepW, stepH, stepLineX;

  if (elapsed >= 0) {
    length = m_moveTime;
    if (length < elapsed) {
      clamped = length;
    } else {
      clamped = elapsed;
    }
  } else {
    length = m_moveTime;
  }
  progress = (clamped << 12) / length;
  stepX = (m_boxTo.vx - m_boxFrom.vx) * (short)progress;
  stepY = (m_boxTo.vy - m_boxFrom.vy) * (short)progress;
  stepW = (m_boxTo.vz - m_boxFrom.vz) * (short)progress;
  stepH = (m_boxTo.pad - m_boxFrom.pad) * (short)progress;
  stepLineX = (m_linesTo.vx - m_linesFrom.vx) * (short)progress;
  m_progress = progress;
  m_box.vx = m_boxFrom.vx + (stepX >> 12);
  m_box.vy = m_boxFrom.vy + (stepY >> 12);
  m_box.vz = m_boxFrom.vz + (stepW >> 12);
  m_box.pad = m_boxFrom.pad + (stepH >> 12);
  m_lines.vx = m_linesFrom.vx + (stepLineX >> 12);
  m_lines.vy = m_linesFrom.vy +
               ((m_linesTo.vy - m_linesFrom.vy) * (short)progress >> 12);
  m_lines.vz = m_linesFrom.vz +
               ((m_linesTo.vz - m_linesFrom.vz) * (short)progress >> 12);
  m_lines.pad = m_linesFrom.pad +
                ((m_linesTo.pad - m_linesFrom.pad) * (short)progress >> 12);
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
  register int scaleX asm("$6") = (m_box.vz << 12) / m_w;
  register int scaleY asm("$5") = (m_box.pad << 12) / m_h;
  // The point's two GTE results' variables, as the original's (its $a3 and
  // $t3): set twice, the loads aren't raised by sched1 and stay with the scales
  // (group D45)
  int pointX = m_cx;
  int scaledCX = scaleX * pointX;
  int pointY = m_cy;
  int scaledCY = scaleY * pointY;
  int screenLeft = gScreen->m_left;
  int screenTop = gScreen->m_top;
  ModelMesh *mesh = m_model->m_mesh;
  Matrix scaleMat;
  int x, y, transX, transY;
  u32 *points;

  scaleMat.Identity();
  scaleMat.m[2][2] = 0;
  x = m_box.vx + screenLeft;
  y = m_box.vy + screenTop;
  scaleMat.m[0][0] = scaleX;
  scaleMat.m[1][1] = scaleY;
  transX = x - (scaledCX >> 12);
  transY = y - (scaledCY >> 12);
  GTE_SET_ROT_VA(&scaleMat);
  // Three moves, as the original's (its 0's move between the second and third)
  GTE_CTC2(transX, 5);
  GTE_CTC2(transY, 6);
  GTE_CTC2(0, 7);
  {
    SVector *point = mesh->m_points;
    // A workaround (group D19): the count pinned to $t4, the original's (84 to
    // 62 aligned with the faces' base pinned, which d now replaces).
    points = (u32 *)SCRATCHPAD;
    register int count asm("$12") = mesh->m_pointCount;

    do {
      GTE_LWC2(0, 0, point);
      GTE_LWC2(1, 4, point);
      GTE_MVMVA(1, 0, 0, 0, 0);
      GTE_MFC2(pointX, 25);
      GTE_MFC2(pointY, 26);
      point++;
      *points++ = (pointY << 16) + (pointX & 0xFFFF);
    } while (--count);
  }
  {
    points = (u32 *)SCRATCHPAD; // the points' pointer again: the original's $t0
                                // (group D29)
    u_long *orderingTable = gOt;
    u_long *packet = (u_long *)gPacketNext;
    FaceQuad *face =
        (FaceQuad *)mesh->m_faces; // its faces flat: quads and triangles
    // A workaround (group D43): the faces' count pinned to $t4 as well, the
    // original's (39 to 31 aligned)
    register int count asm("$12") = mesh->m_faceCount;
    int otLength = gOtBuffer->m_len;

    do {
      u32 flags = face->m_flags;
      u32 points01 = face->m_p01;
      u32 points23 = face->m_p23;
      int semiTrans = (flags >> 3) & GPU_SEMI_TRANS; // from the face's bit 4

      if ((flags & MESH_FACE_LAST_POINT_MASK) ==
          MeshFace::LAST_POINT_TRIANGLE) {
        packet[0] = 4 << GPU_TAG_LEN_SHIFT;
        packet[1] = face->m_colour;
        ((u8 *)packet)[7] = semiTrans | GPU_POLY_F3;
        packet[2] = points[points01 & 0xFFFF];
        packet[3] = points[points01 >> 16];
        packet[4] = points[points23 & 0xFFFF];
        int otEntry = 0 < otLength - 5 ? 0 : otLength - 6;
        ADD_PRIM(orderingTable + otEntry, packet);
        packet += 5;
      } else {
        packet[0] = 5 << GPU_TAG_LEN_SHIFT;
        packet[1] = face->m_colour;
        ((u8 *)packet)[7] = semiTrans | GPU_POLY_F4;
        packet[2] = points[points01 & 0xFFFF];
        packet[3] = points[points01 >> 16];
        packet[5] = points[points23 & 0xFFFF];
        packet[4] = points[points23 >> 16];
        int otEntry = 0 < otLength - 5 ? 0 : otLength - 6;
        ADD_PRIM(orderingTable + otEntry, packet);
        packet += 6;
      }
      face++;
    } while (--count);
    // The links not in a do { } while (0) (a do counts as a loop for the
    // allocator), and the two stores before the last: group D43, 48 to 39
    // aligned
    packet[0] = 1 << GPU_TAG_LEN_SHIFT;
    packet[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    ADD_PRIM(orderingTable, packet);
    packet += 2;
    gPacketNext = (u8 *)packet;
  }
  {
    // The fields read in this order, as the original's registers (vx $a0, left
    // $a2, vy $v0, top $a1; group D47)
    int left = gScreen->m_left;
    int lineX = m_lines.vx;
    int top = gScreen->m_top;
    int lineY = m_lines.vy;
    x = lineX + left;
    y = lineY + top;
  }
  if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey != 0) {
    Font::s_mode = Font::MODE_COLOUR;
    Font::s_grey = 0;
    Font::SetColour();
  }
  if (Font::s_colour != 0x808080) {
    Font::s_colour = 0x808080;
    Font::SetColour();
  }
  Font::s_flags = Font::ANCHOR_X_MIDDLE;
  ((Font *)m_font1)->Draw(m_line1, x, y, 0);
  Font::s_flags = 0;
  {
    // left read before the call: sched1 then places gScreen's load between
    // m_font2 and m_line2, as the original (group D47)
    int left = gScreen->m_left;
    ((Font *)m_font2)
        ->Draw(m_line2, m_lines.vz + left + m_line2Dx,
               m_lines.pad + gScreen->m_top, 0);
  }
}

void DashboardStaticInit(void) {
  HudContext *context = &gHudContext;

  gHudContext.m_race = 0;
  gHudContext.m_entry = 0;
  context->m_index = -1;
  gHudContext.m_screen = 0;
  context->m_player = -1;
  gHudContext.m_frame = 0;
  gDashboard.Init(&gDashboardDef);
}

/* The distances' shifts and the other tables, this file's .data (0x800C8B58).
 */
int gMapDistanceShifts[7] = {0, 15, 14, 14, 15, 0, 0};
int gMapMarkerOffsets[7] = {0x0,      0x730000, 0xC00000, 0x730000,
                            0x730000, 0x0,      0x0};
int gMapMarkerHeights[7] = {0x0, 0xC0, 0xC0, 0xC0, 0x8C, 0x0, 0x0};
short gStartLightSteps[START_LIGHTS_STEP_COUNT] = {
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
MapMarker gMapMarkers[RACE_MAX_ENTRIES];
int gLevelRoot21;
int gUnreadDashboardWord;
