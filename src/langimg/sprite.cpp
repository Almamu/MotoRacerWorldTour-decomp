#include "langimg/sprite.h"
#include "langimg/font.h"

/* Textured sprites drawn (VrmTexture), in the text's mode and colour: the
 * head of the display table's original object (chunk_51's middle, after the
 * animations, canim.cpp; docs/matching/issue-52-langimg-chunk51.md), with the
 * start of its data. A camera's motion (camera.cpp), the display base class
 * (displaybase.cpp) and the table of displays (displaytable.cpp) follow. */

// A sprite of texture t at (x, y), placed by align (ALIGN_*), drawn in the
// text's mode and colour, then its texture page
int VrmTexture::Draw(int align, int x, int y) {
  int width = m_u1 - m_u0 + 1;
  int height = m_v2 - m_v0 + 1;
  u_long *packet;

  switch (align & VRM_TEXTURE_ALIGN_ACROSS) {
  case ALIGN_CENTRE:
    x -= width / 2;
    break;
  case ALIGN_RIGHT:
    x -= width;
    break;
  }
  switch (align & VRM_TEXTURE_ALIGN_DOWN) {
  case ALIGN_MIDDLE:
    y -= height / 2;
    break;
  case ALIGN_BOTTOM:
    y -= height;
    break;
  }
  packet = (u_long *)gPacketNext;
  packet[0] = 4 << GPU_TAG_LEN_SHIFT;
  if (gSpriteMode & Font::MODE_COLOUR) {
    if (gSpriteMode & Font::MODE_SEMI_TRANS) {
      packet[1] = (GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT |
                  (gSpriteColour.m_rgb.m_blue << 16) |
                  (gSpriteColour.m_rgb.m_green << 8) |
                  gSpriteColour.m_rgb.m_red;
    } else {
      packet[1] =
          GPU_SPRT << GPU_CODE_SHIFT | (gSpriteColour.m_rgb.m_blue << 16) |
          (gSpriteColour.m_rgb.m_green << 8) | gSpriteColour.m_rgb.m_red;
    }
  } else if (gSpriteMode & Font::MODE_SEMI_TRANS) {
    int grey = gSpriteLevel;

    packet[1] = (GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | (grey << 16) |
                (grey << 8) | grey;
  } else {
    switch (gSpriteMode & FONT_MODE_RATE_MASK) {
    case 0: {
      int grey = gSpriteLevel;

      packet[1] =
          GPU_SPRT << GPU_CODE_SHIFT | (grey << 16) | (grey << 8) | grey;
      break;
    }
    case 1:
      packet[1] = gSpriteLevel | GPU_SPRT << GPU_CODE_SHIFT;
      break;
    case 2:
      packet[1] = (gSpriteLevel << 8) | GPU_SPRT << GPU_CODE_SHIFT;
      break;
    case 3:
      packet[1] = (gSpriteLevel << 16) | GPU_SPRT << GPU_CODE_SHIFT;
      break;
    }
  }
  {
    u16 uv = *(u16 *)&m_u0;
    u16 clut = m_clut;

    packet[4] = XY(width, height);
    packet[2] = XY(x, y);
    packet[3] = uv | (clut << 16);
  }
  {
    int otIndex = 1;

    if (otIndex >= gOtBuffer->m_len) {
      otIndex = gOtBuffer->m_len - 1;
    }

    ADD_PRIM(gOt + otIndex, gPacketNext);
  }
  gPacketNext += 5 * sizeof(u_long); // the tag and the sprite's four words
  {
    u16 *tpage = &m_tpage;

    *tpage &= ~GPU_DRAW_RATE;
    *tpage |= (gSpriteMode & FONT_MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
  }
  {
    u_long *modePacket = (u_long *)gPacketNext;

    modePacket[0] = 1 << GPU_TAG_LEN_SHIFT;
    modePacket[1] = (m_tpage & GPU_TPAGE_MASK) |
                    (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
  }
  {
    int otIndex = 1;

    if (otIndex >= gOtBuffer->m_len) {
      otIndex = gOtBuffer->m_len - 1;
    }

    ADD_PRIM(gOt + otIndex, gPacketNext);
  }
  gPacketNext += 2 * sizeof(u_long);
  return 1;
}

// A sprite of texture t at (x, y), its size scaled by scaleX and scaleY (4.12;
// their inverse when scaled), placed by align (0x10/0x20 centred/right,
// 0x100/0x200 middle/bottom), drawn in the text's mode and colour (The
// texture's fourth UV pair is read at 0xA, not VrmTexture's 0xC.)
int VrmTexture::DrawScaled(int align, int x, int y, int scaleX, int scaleY,
                           int scaled) {
  int width, height, right;
  u_long *packet;

  if (scaled) {
    if (!scaleX) {
      scaleX = 1;
    }
    if (!scaleY) {
      scaleY = 1;
    }
    width = ((m_u1 - m_u0 + 1) << 12) / scaleX;
    height = ((m_v2 - m_v0 + 1) << 12) / scaleY;
  } else {
    width = (m_u1 - m_u0 + 1) * scaleX / 4096;
    height = (m_v2 - m_v0 + 1) * scaleY / 4096;
  }
  switch (align & VRM_TEXTURE_ALIGN_ACROSS) {
  case ALIGN_CENTRE:
    x -= width / 2;
    break;
  case ALIGN_RIGHT:
    x -= width;
    break;
  }
  switch (align & VRM_TEXTURE_ALIGN_DOWN) {
  case ALIGN_MIDDLE:
    y -= height / 2;
    break;
  case ALIGN_BOTTOM:
    y -= height;
    break;
  }
  m_tpage &= ~GPU_DRAW_RATE;
  m_tpage |= (gSpriteMode & FONT_MODE_RATE_MASK) << GPU_DRAW_RATE_SHIFT;
  packet = (u_long *)gPacketNext;
  packet[0] = 9 << GPU_TAG_LEN_SHIFT;
  if (gSpriteMode & Font::MODE_COLOUR) {
    if (gSpriteMode & Font::MODE_SEMI_TRANS) {
      packet[1] = (GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT |
                  (gSpriteColour.m_rgb.m_blue << 16) |
                  (gSpriteColour.m_rgb.m_green << 8) |
                  gSpriteColour.m_rgb.m_red;
    } else {
      packet[1] =
          GPU_SPRT << GPU_CODE_SHIFT | (gSpriteColour.m_rgb.m_blue << 16) |
          (gSpriteColour.m_rgb.m_green << 8) | gSpriteColour.m_rgb.m_red;
    }
  } else if (gSpriteMode & Font::MODE_SEMI_TRANS) {
    int grey = gSpriteLevel;

    packet[1] = (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT |
                (grey << 16) | (grey << 8) | grey;
  } else {
    switch (gSpriteMode & FONT_MODE_RATE_MASK) {
    case 0: {
      int grey = gSpriteLevel;

      packet[1] =
          GPU_POLY_FT4 << GPU_CODE_SHIFT | (grey << 16) | (grey << 8) | grey;
      break;
    }
    case 1:
      packet[1] = gSpriteLevel | GPU_POLY_FT4 << GPU_CODE_SHIFT;
      break;
    case 2:
      packet[1] = (gSpriteLevel << 8) | GPU_POLY_FT4 << GPU_CODE_SHIFT;
      break;
    case 3:
      packet[1] = (gSpriteLevel << 16) | GPU_POLY_FT4 << GPU_CODE_SHIFT;
      break;
    }
  }
  packet[3] = *(u16 *)&m_u0 | (m_clut << 16);
  packet[5] = *(u16 *)&m_u1 | (m_tpage << 16);
  packet[7] = *(u16 *)&m_u2;
  right = x + width - 1;
  {
    u16 uv3 = *(u16 *)&m_u3;

    packet[2] = XY(x, y);
    packet[4] = XY(right, y);
    packet[6] = XY(x, y + height - 1);
    packet[8] = XY(right, y + height - 1);
    packet[9] = uv3;
  }
  {
    int otIndex = 1;

    if (otIndex >= gOtBuffer->m_len) {
      otIndex = gOtBuffer->m_len - 1;
    }

    ADD_PRIM(gOt + otIndex, gPacketNext);
  }
  gPacketNext += 10 * sizeof(u_long); // the tag and the quadrangle's nine words
  return 1;
}

/* The text's mode, brightness and colour, the start of the original object's
 * .data (0x800C885C); gUnreadSpriteByte0 and 1 aren't read. */
u8 gSpriteMode = 0;
u8 gSpriteLevel = SPRITE_LEVEL_NEUTRAL;
u8 gUnreadSpriteByte0 = 0; // (two bytes, not an array: GCC puts an array on 4)
u8 gUnreadSpriteByte1 = 0;
SpriteColour gSpriteColour = {{0, 0, 0}};
