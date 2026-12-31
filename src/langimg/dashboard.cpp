#include "langimg/dashboard.h"
#include "langimg/font.h"
#include "langimg/racepanel.h"
#include "langimg/sprite.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include <stdio.h>

/* The bike's dashboard (Dashboard): set up from its definition, scaled,
 * placed, its revs set and drawn with its needle and sprites; GCC 2.91.66,
 * -G5956, -fconserve-space, split addresses, -fmove-all-movables
 * -fwritable-strings, after the sequences' file (seq.cpp); gDashboard and
 * Dashboard::Show are the race HUD's (racehud.cpp) (docs/source_files.md). */

/* Sets the dashboard up from its definition. */
void Dashboard::Init(DashboardDef *def) {
  m_def = *def;
  m_unusedLen = m_def.m_dialRadius - m_def.m_unusedInset;
  m_needleLen = m_def.m_dialRadius - m_def.m_needleInset;
  SetRevs(0);
  m_bar = 0;
  m_warn = 0;
  m_gear = 0;
  m_shift = 0;
}

void Dashboard::SetScale(int x, int y) {
  m_scaleX = x;
  m_scaleY = y;
}

void Dashboard::SetPosition(int x, int y) {
  m_x = x;
  m_y = y;
}

/* Sets the revs (4.12): the needle's angle goes from m_angle0 towards m_angle1.
 */
void Dashboard::SetRevs(int revs) {
  m_revs = revs;
  m_angle =
      m_def.m_angle0 - (m_def.m_angle0 - m_def.m_angle1) * revs / REVS(1.0);
}

/* Draws the dashboard: the lights, the bar, its frame (wide, or narrow), the
 * gear as text, and in the wide one its needle; in the narrow one, two more
 * pieces. */
void Dashboard::Draw(int wide) {
  int x, y;
  RECT textRect; // the text's rectangle (unread)
  char buf[8];

  if (wide) {
    x = 0x4C;
    y = 0xE;
  } else {
    x = 0;
    y = 0x25;
  }
  if (m_warn) {
    DrawSprite(0x9A, 0x4C, 0x25, -1, ONE, RGB(0xFF, 0, 0));
  }
  if (m_shift) {
    DrawSprite(0x9A, x, y, -1, ONE, RGB(0xFF, 0, 0));
  }
  DrawSprite(0x99, 0xD, 0x25, -1, m_bar, RGB(0xFF, 0xFF, 0xFF));
  sprintf(buf, "%01i", m_gear);
  gSpriteMode = SPRITE_SEMI_TRANS;
  gSpriteLevel = SPRITE_LEVEL_NEUTRAL;
  gSpriteColour.m_word = RGB(0xFF, 0xFF, 0xFF);
  Font::s_flags = 0;
  if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey) {
    Font::s_mode = Font::MODE_COLOUR;
    Font::s_grey = 0;
    Font::SetColour();
  }
  if (Font::s_colour != RGB(0xFF, 0xFF, 0)) {
    Font::s_colour = RGB(0xFF, 0xFF, 0);
    Font::SetColour();
  }
  {
    /* the font through a pointer: the original reads it there */
    Font **font = gRaceFont0;

    (*font)->Draw(buf, m_x + x - 2, m_y + y - 11, &textRect);
  }
  if (wide) {
    DrawSprite(0x9B, 0x1B, 0x12, -1, ONE, RGB(0x80, 0x80, 0x80));
    DrawNeedle();
    DrawSprite(0x98, 0, 0, 0, ONE, RGB(0x80, 0x80, 0x80));
  } else {
    DrawSprite(0x9D, 0x49, 0x24, -1, ONE, RGB(0x80, 0x80, 0x80));
    DrawSprite(0x9D, x - 3, y - 1, -1, ONE, RGB(0x80, 0x80, 0x80));
    DrawSprite(0x9C, 0xC, 0x24, -1, ONE, RGB(0x40, 0x40, 0x40));
  }
}

/* The ordering table read after the tag's store and stepped to its entry
 * after the colour's (which keeps it in $s1, saved, as the original), the
 * colour word in a local (docs/matching/issue-5-langimg-chunk04.md). */
/* Draws the needle: a quad turned by m_angle. */
void Dashboard::DrawNeedle() {
  int angle = m_angle;
  angle &= DEGREES(360) - 1;
  int cosX = (rcossin_tbl[angle][1] * m_scaleX) >> 12;
  int sinX = (rcossin_tbl[angle][0] * m_scaleX) >> 12;
  int cosY = -((rcossin_tbl[angle][1] * m_scaleY) >> 12);
  int sinY = -((rcossin_tbl[angle][0] * m_scaleY) >> 12);
  int len = (m_needleLen + (short)m_def.m_needleInset / 2) << 4;
  int tail = ((m_needleLen * 819) >> 11) << 4;
  int tipX = cosX * len;
  int widthX = sinX * m_def.m_needleWidth;
  int tipY = sinY * len;
  int widthY = cosY * m_def.m_needleWidth;
  int tailX = cosX * tail;
  u_long *prim = (u_long *)gPacketNext;
  int tailWidthX = sinX * m_def.m_needleTail;
  int tailY = sinY * tail;
  int tailWidthY = cosY * m_def.m_needleTail;
  int cx = m_x + 0x20;
  int cy = m_y + 0x14;
  u_long *ot;
  u_long colour = m_def.m_needleColor;

  prim[0] = 5 << GPU_TAG_LEN_SHIFT;
  ot = gOt;
  prim[1] = colour | (GPU_POLY_F4 << GPU_CODE_SHIFT);
  ot++;
  prim[2] = XY(cx + ((tipX - widthX + FIXED16(0.5)) >> 16),
               cy + ((tipY + widthY + FIXED16(0.5)) >> 16));
  prim[3] = XY(cx + ((tipX + widthX + FIXED16(0.5)) >> 16),
               cy + ((tipY - widthY + FIXED16(0.5)) >> 16));
  prim[4] = XY(cx - ((tailX + tailWidthX + FIXED16(0.5)) >> 16),
               cy - ((tailY - tailWidthY + FIXED16(0.5)) >> 16));
  prim[5] = XY(cx - ((tailX - tailWidthX + FIXED16(0.5)) >> 16),
               cy - ((tailY + tailWidthY + FIXED16(0.5)) >> 16));
  ADD_PRIM(ot, prim);
  gPacketNext = (u8 *)(prim + 6);
}

/* The links not in a do-while (its loop weight gave the ordering
 * table the texture's register), the draw mode's two halves in locals
 * (docs/matching/issue-5-langimg-chunk04.md). */
/* Draws a texture as a sprite, its width filled to fill (4.12), then the
 * draw mode for abr (-1: opaque) and back. */
void Dashboard::DrawSprite(int id, int x, int y, int abr, int fill, int color) {
  VrmTexture *texture = (VrmTexture *)Vrm::s_table[id];
  u_long *prim;
  u_long *ot;
  int width;
  int height;

  if (!texture) {
    return;
  }
  width = (texture->m_u3 - texture->m_u0 + 1) * fill >> 12;
  ot = gOt;
  ot += 1;
  prim = (u_long *)gPacketNext;
  height = texture->m_v3 - texture->m_v0 + 1;
  prim[0] = 4 << GPU_TAG_LEN_SHIFT;
  prim[1] = color | (abr < 0 ? (GPU_SPRT << GPU_CODE_SHIFT)
                             : ((GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT));
  prim[2] = XY(m_x + x, m_y + y);
  prim[3] = *(u_long *)texture;
  prim[4] = (height << 16) + width;
  ADD_PRIM(ot, prim);
  prim += 5;
  prim[0] = 1 << GPU_TAG_LEN_SHIFT;
  {
    u_long tpage = texture->m_tpage & GPU_TPAGE_MASK;
    u_long mode = ((abr & 3) << 9) | (GPU_DRAW_MODE << GPU_CODE_SHIFT);
    prim[1] = tpage | mode;
  }
  ADD_PRIM(ot, prim);
  prim += 2;
  prim[0] = 1 << GPU_TAG_LEN_SHIFT;
  prim[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
  ADD_PRIM(ot, prim);
  prim += 2;
  gPacketNext = (u8 *)prim;
}
