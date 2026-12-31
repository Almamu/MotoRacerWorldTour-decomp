// dashboard.h first: the file's .sbss is in the order its globals are first
// declared, gDashboard before racehud.h's gHudContext
#include "langimg/dashboard.h"

#include "langimg/bike.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/racehud.h"
#include "langimg/racepanel.h"
#include "langimg/sfx.h"
#include "langimg/sprite.h"
#include "match.h"
#include <stdio.h>
#include <string.h>

/* The race's HUD (racehud.h): the time gap to the next racer (RaceGap), the
 * tricks' messages (TrickMsg), the layouts of labels (HudLayout) and what the
 * HUD is drawn for (HudContext), then the progress gauge, the dashboard's
 * place and the pause text (CModuleMr3::ProgressGaugeDraw, Dashboard::Show,
 * CModuleMr3::DrawPauseText): their data order binds those last ones to the
 * layouts. GCC 2.91.66, -G5956, split addresses, -fmove-all-movables
 * -fwritable-strings. The first of the old chunk_57's files, then the map's
 * markers' (mapmarker.cpp), the start lights' (startlights.cpp) and the
 * pictures' (mr3pic.cpp), which ends with the static initializer of all four
 * (docs/source_files.md, docs/matching/issue-58-langimg-chunk57.md). */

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
    colour = RGB(0xFF, 0, 0); // red: behind
  } else {
    colour = RGB(0, 0xFF, 0); // green: ahead
  }
  if (TimeSplit(absTime, &minutes, &seconds, &hundredths)) {
    int minutesShown;

    if (minutes >= 60) {
      minutes = 59; // two digits' worth
    }
    if (minutes == 0) {
      // A workaround: the colour code pinned to $t0, the original's (a global
      // pseudo there, by its register; here a local quantity, which takes $v0).
      register int whiteWord asm("$8") =
          RGB(0xFF, 0xFF, 0xFF) << 8 | Font::CHAR_COLOUR;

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
      gSpriteColour.m_word = RGB(0xFF, 0xFF, 0xFF);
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
      packet[1] = ((GPU_POLY_F4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                  RGB(0x80, 0x80, 0x80);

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
    if (Font::s_colour != RGB(0xFF, 0xFF, 0xFF)) { // white
      Font::s_colour = RGB(0xFF, 0xFF, 0xFF);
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
        if (Font::s_colour != RGB(0xFF, 0, 0)) { // red
          Font::s_colour = RGB(0xFF, 0, 0);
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
      packet[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(0xFF, 0xFF, 0));
      packet[0] = 3 << GPU_TAG_LEN_SHIFT;
      packet[2] = XY(startX, startY);
      packet[3] = XY(endX, startY);
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 0x10;
    } else {
      packet = (u32 *)gPacketNext;
      packet[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(0xFF, 0xFF, 0));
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
          colour = RGB(0, 0, 0xFF);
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
    if (Font::s_colour != RGB(0xFF, 0xFF, 0)) { // yellow
      Font::s_colour = RGB(0xFF, 0xFF, 0);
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

/* The race HUD's .sbss (0x800CBCE0-0x800CBD68), under names of their own so
 * the order is theirs (docs/data_map.md, ".bss"): the dashboard, then on 8
 * the HUD's context (gHudContext, which the static initializer clears), the
 * gauge's ends, the HUD's layouts and on 8 the four fonts. The map markers
 * follow (mapmarker.cpp). */
Dashboard gDashboard;
HudContext gHudContext;
short gProgressGauge[4];    // x, x, y, y
HudLayoutList *gHudLayouts; // an SDF variable
Font *gRaceFont0[4];        // the fonts
