#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/picture.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/sprite.h"
#include "langimg/units.h"
#include "match.h"
#include <inline_c.h>

/* The objects' texts (CobjetText): their alignment, letters and items drawn,
 * an object's place on the screen (Cobjet::ScreenPosition) and the 2D fonts'
 * draw (Cobjet2dVFonts::Draw); GCC 2.91.66, -G5956, -fconserve-space, split
 * addresses, -fmove-all-movables -fwritable-strings (the frustum's file's
 * flags): the first of the old chunk_03's tail's files, after the Cobjet
 * file's vtables, then the sequences' (seq.cpp) (docs/source_files.md,
 * docs/matching/issue-4-langimg-chunk03.md). */

/* A blink timer: the first of this file's data (0x800C4988). The vtables of
 * the classes before cobjet.cpp's static initializer come before it and end
 * their file, so the text code from CobjetText::Align on is another file's, and
 * this its. */
int gBlinkTime =
    1; // ms, the scenes' blinking texts' clock (shown from 1000 to 2000)

/* An item's alignment flags (UiList::Draw's), from its bits 11-14. */
int CobjetText::Align() {
  int anchor = 0;

  switch (((u32)m_flags >> COBJET_TEXT_ALIGN_SHIFT) & 0xF) {
  case 0:
    anchor = 0;
    break;
  case 1:
    anchor = Font::ANCHOR_X_MIDDLE;
    break;
  case 2:
    anchor = Font::ANCHOR_X_RIGHT;
    break;
  case 3:
    anchor = Font::ANCHOR_Y_MIDDLE;
    break;
  case 4:
    anchor = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
    break;
  case 5:
    anchor = Font::ANCHOR_X_RIGHT | Font::ANCHOR_Y_MIDDLE;
    break;
  case 6:
    anchor = Font::ANCHOR_Y_BOTTOM;
    break;
  case 7:
    anchor = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_BOTTOM;
    break;
  case 8:
    anchor = Font::ANCHOR_X_RIGHT | Font::ANCHOR_Y_BOTTOM;
    break;
  }
  return anchor;
}

/* The body in the function itself, the pos and difference reads with the first
 * word through the struct and the others through a pointer (as
 * CobjetModel::DrawPrim; pos's pointer (posRef) a function-level local set
 * after the identity, the permuter's find in group 1af), the calls through
 * inlines so their stack addresses are recomputed, the ZSF as single ctc2s and
 * the vertex's 0s as constants give the original's instructions. The rest is
 * sched1's and sched2's and is held with workarounds (groups D25b, D25c):
 * - &place in $a1, the stores through it: &place in a local pinned to $a1
 * behind OPAQUE (so CSE doesn't put it back in a pseudo copied into $a1);
 * - the view's copy into $s0 first: a DELAY_SLOT_BARRIER() before the body
 * keeps the parameters' copies above it (else the copy sinks below pos's,
 * raised to the call's $a0 move);
 * - sxy's copy into $s1 among the identity's stores, after pos.vx's load: sxy
 * is read after the barrier through a copy pinned to $a2 behind OPAQUE, then
 * copied into a plain local. The asm then neither sets $s1 nor needs reload's
 * copy into it, so the copy into $s1 is an ordinary move that sched2 places in
 * the cycle the load is blocked (an OPAQUE on the local itself took that cycle,
 * and the move then came above the load). */
inline void Matrix::MulInto(Matrix *n, Matrix *out) { Mul(n, out); }

/* Where an object's position is on screen, seen through view. */
void Cobjet::ScreenPosition(Matrix *view, Cobjet *o, long *sxy) {
  Vector3 pos;
  Matrix rot;
  Matrix place;
  long offset[3];
  long *objPos;
  long *viewPos;
  CameraLens *lens;
  int zsf3, zsf4;
  int tx, ty, tz;
  int screenXY;
  Vector3 *posRef;
  long *out;
  register Matrix *placeRef asm("$5");

  DELAY_SLOT_BARRIER(); // the parameters' copies above the body
  pos = o->m_pos;
  register long *outPinned asm("$6") = sxy; // read after the barrier
  OPAQUE(outPinned); // the copy into $s1 a move of its own
  out = outPinned;
  placeRef = &place;
  OPAQUE(placeRef); // the stores through $a1, not a pseudo
  place.m[0][0] = placeRef->m[1][1] = placeRef->m[2][2] = ONE;
  place.m[0][1] = place.m[0][2] = 0;
  place.m[1][0] = place.m[1][2] = 0;
  place.m[2][0] = place.m[2][1] = 0;
  posRef = &pos;
  {
    long x = pos.vx;
    long y = posRef->vy;
    long z = posRef->vz;

    place.t[0] = x;
    place.t[1] = y;
    place.t[2] = z;
  }
  view->MulInto(placeRef, &rot);
  {
    long x = place.t[0];

    objPos = place.t;
    x -= view->t[0];
    viewPos = view->t;
    {
      long y = objPos[1];
      long z = objPos[2];

      y -= viewPos[1];
      z -= viewPos[2];
      offset[0] = x;
      offset[1] = y;
      offset[2] = z;
    }
  }
  ((Vector3 *)offset)->RotateGte(rot.Trans());
  lens = gCamera->m_lens;
  {
    int otScale = lens->m_otLength << 16;
    int farPart = lens->m_curFar << 14;

    zsf3 = otScale / ((lens->m_curFar << 15) + farPart);
    zsf4 = otScale / (lens->m_curFar << 16);
  }
  GTE_CTC2(zsf3, 29);
  GTE_CTC2(zsf4, 30);
  tx = rot.t[0] >> 2;
  ty = rot.t[1] >> 2;
  tz = rot.t[2] >> 2;
  GTE_SET_ROT_A23(&rot);
  GTE_CTC2(tx, 5);
  GTE_CTC2(ty, 6);
  GTE_CTC2(tz, 7);
  GTE_MTC2(0, 0);
  GTE_MTC2(0, 1);
  gte_rtps();
  GTE_MFC2(screenXY, 14);
  *out = screenXY;
}

/* The box's two links through ADD_PRIM, the second packet's pointer in a
 * variable of its own and its tag stored through q, the virtual call
 * returning int (docs/matching/issue-4-langimg-chunk03.md). */
/* Draws a prim's text at (x, y) if on screen, by its kind (plain, shadowed,
 * boxed, blinking) or typed out; page is its colour, halved. */
void CobjetText::DrawLetters(int colour, int x, int y) {
  int savedScreen = gDisplay->m_screens.m_cur;

  if (gFontTable) {
    Font *font = gFontTable->Key(((u32)m_flags >> COBJET_TEXT_FONT_SHIFT) & 7);

    if (font) {
      u8 *channels = (u8 *)&colour;

      channels[0] >>= 1;
      channels[1] >>= 1;
      channels[2] >>= 1;
      channels[3] >>= 1;
      if ((m_flags & COBJET_TEXT_SCREEN_ANY) != COBJET_TEXT_SCREEN_ANY) {
        gDisplay->SelectScreen((m_flags << 24) >> 27);
      }
      if (x >= gScreen->x && y >= gScreen->y && x < gScreen->w &&
          y < gScreen->h) {
        char *text = 0;

        if (m_flags & CobjetText::FLAG_FROM_TEXTS) {
          if (m_model != -1) {
            text = gTexts->Get(m_model);
          }
        } else {
          text = m_letters;
        }
        if (text && *(s8 *)text) { // read signed, as the original
          int align = Align() | (((u32)m_flags >> COBJET_TEXT_LINES_SHIFT) & 7);

          if (!(m_flags & CobjetText::FLAG_TYPED)) {
            int rgb;

            if (Font::s_mode != Font::MODE_COLOUR ||
                Font::s_grey != FONT_GREY_NEUTRAL) {
              Font::s_mode = Font::MODE_COLOUR;
              Font::s_grey = FONT_GREY_NEUTRAL;
              Font::SetColour();
            }
            Font::s_flags = align;
            rgb = colour & 0xFFFFFF;
            if (rgb != Font::s_colour) {
              Font::s_colour = rgb;
              Font::SetColour();
            }
            switch (((u32)m_flags >> COBJET_TEXT_STYLE_SHIFT) & 0xF) {
            case CobjetText::STYLE_PLAIN:
            case CobjetText::STYLE_PLAIN_2:
              font->DrawText(text, x, y);
              break;
            case CobjetText::STYLE_SHADOWED:
              font->DrawText(text, x, y);
              if (Font::s_colour) {
                Font::s_colour = 0;
                Font::SetColour();
              }
              font->DrawText(text, x + font->m_height / 9,
                             y + font->m_height / 10);
              break;
            case CobjetText::STYLE_BOXED: {
              int size = font->DrawText(text, x, y);
              int x0 = x - 2;
              int y0 = y + 1;
              int width = size & 0xFFFF;
              int height = size >> 16;
              u_long *line;
              int lineCode;

              switch (align & FONT_ANCHOR_X_MASK) {
              case Font::ANCHOR_X_MIDDLE:
                width /= 2;
              case Font::ANCHOR_X_RIGHT:
                x0 -= width;
              }
              switch (align & FONT_ANCHOR_Y_MASK) {
              case Font::ANCHOR_Y_MIDDLE:
                height /= 2;
              case Font::ANCHOR_Y_BOTTOM:
                y0 -= height;
              }
              {
                int xy0 = XY(x0, y0);
                int x1 = (x + width + 2) & 0xFFFF;
                int xy1 = x1 | (y0 << 16);
                int y1 = y + height - 2;
                u_long *box;
                u_long *boxStart;

                lineCode = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(255, 255, 255));
                line = (u_long *)gPacketNext;
                line[0] = 3 << GPU_TAG_LEN_SHIFT;
                line[1] = lineCode;
                line[2] = xy0;
                line[3] = xy1;
                ADD_PRIM(gOt + 1, gPacketNext);
                boxStart = (u_long *)gPacketNext;
                box = boxStart + 4;
                gPacketNext = (u8 *)box;
                box[0] = 6 << GPU_TAG_LEN_SHIFT;
                box[6] = GPU_POLYLINE_END;
                box[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | RGB(255, 255, 255));
                box[2] = xy0;
                box[3] = (x0 & 0xFFFF) | (y1 << 16);
                box[4] = x1 | (y1 << 16);
                box[5] = xy1;
                ADD_PRIM(gOt + 1, gPacketNext);
              }
              gPacketNext += 0x1C;
              break;
            }
            case CobjetText::STYLE_BLINKING:
              if (gBlinkTime > SECONDS(1)) {
                font->DrawText(text, x, y);
                if (gBlinkTime > SECONDS(2)) {
                  gBlinkTime = 0;
                }
              }
              break;
            case CobjetText::STYLE_HIDDEN:
              break;
            }
          } else {
            int typingLetter;
            int lastTyped;

            if (m_flags & CobjetText::FLAG_TYPING) {
              u8 fontMode;

              Font::s_flags = align | Font::BLINK_EDITING;
              fontMode = m_typingFontMode;
              if (Font::s_mode != fontMode ||
                  Font::s_grey != FONT_GREY_NEUTRAL) {
                Font::s_mode = fontMode;
                Font::s_grey = FONT_GREY_NEUTRAL;
                Font::SetColour();
              }
              typingLetter = m_which;
            } else {
              if (Font::s_mode != Font::MODE_COLOUR ||
                  Font::s_grey != FONT_GREY_NEUTRAL) {
                Font::s_mode = Font::MODE_COLOUR;
                Font::s_grey = FONT_GREY_NEUTRAL;
                Font::SetColour();
              }
              Font::s_flags = align;
              if (colour != Font::s_colour) {
                Font::s_colour = colour;
                Font::SetColour();
              }
              typingLetter = -1;
            }
            lastTyped = m_lastWhich;
            font->DrawEditing(text, x, y, typingLetter, (s8 *)&m_letter,
                              &lastTyped);
            m_lastWhich = lastTyped;
          }
        }
      }
    }
  }
  gDisplay->SelectScreen(savedScreen);
}

/* The box's two links through ADD_PRIM as CobjetText::DrawLetters's, the
 * flipped corners' x - 1 in a temporary of each case, and gSpriteLevel stored
 * in both branches (docs/matching/issue-4-langimg-chunk03.md). */
/* Draws a prim's 2D item at (x, y) if on screen: a texture (with a white
 * frame when STYLE_BOXED), or a list of items; page is its colour, halved. */
void CobjetText::DrawItem(int colour, int x, int y) {
  int savedScreen;
  int align;
  u8 *channels;

  savedScreen = gDisplay->m_screens.m_cur;
  if ((m_flags & COBJET_TEXT_SCREEN_ANY) != COBJET_TEXT_SCREEN_ANY) {
    gDisplay->SelectScreen((m_flags << 24) >> 27);
  }
  if (x >= gScreen->x && y >= gScreen->y && x < gScreen->w && y < gScreen->h) {
    if (!(m_flags & COBJET_TEXT_SEMI_TRANS_MASK)) {
      gSpriteMode = SPRITE_COLOURED;
      gSpriteLevel = SPRITE_LEVEL_NEUTRAL;
    } else {
      gSpriteMode =
          (((m_flags << 10) >> 29) - 1) | SPRITE_SEMI_TRANS | SPRITE_COLOURED;
      gSpriteLevel = SPRITE_LEVEL_NEUTRAL;
    }
    channels = (u8 *)&colour;
    channels[0] >>= 1;
    channels[1] >>= 1;
    channels[2] >>= 1;
    channels[3] >>= 1;
    gSpriteColour.m_word = colour;
    align = Align();
    if ((m_flags & COBJET_TEXT_KIND_MASK) == CobjetText::KIND_SPRITE) {
      VrmTexture *texture = m_texture;

      if (texture) {
        texture->Draw(align, x, y);
        if ((m_flags & COBJET_TEXT_STYLE_MASK) ==
            CobjetText::STYLE_BOXED << COBJET_TEXT_STYLE_SHIFT) {
          int x0 = x;
          int y0 = y;
          int width = texture->m_u1 - texture->m_u0 + 1;
          int height = texture->m_v2 - texture->m_v0 + 1;
          u_long *line;
          int lineCode;
          int xMiddle, xRight, yMiddle, yBottom;

          switch (align & FONT_ANCHOR_X_MASK) {
          case Font::ANCHOR_X_MIDDLE:
            width /= 2;
            xMiddle = x - 1;
            x0 = xMiddle - width;
            break;
          case Font::ANCHOR_X_RIGHT:
            xRight = x - 1;
            x0 = xRight - width;
            width = 0;
            break;
          case 0:
            x0 = x - 1;
            break;
          }
          switch (align & FONT_ANCHOR_Y_MASK) {
          case Font::ANCHOR_Y_MIDDLE:
            height /= 2;
            yMiddle = y - 1;
            y0 = yMiddle - height;
            break;
          case Font::ANCHOR_Y_BOTTOM:
            yBottom = y - 1;
            y0 = yBottom - height;
            height = 0;
            break;
          case 0:
            y0 = y - 1;
            break;
          }
          {
            int xy0 = XY(x0, y0);
            int x1 = (x + width) & 0xFFFF;
            int xy1 = x1 | (y0 << 16);
            int y1 = y + height;
            u_long *box;
            u_long *boxStart;

            lineCode = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(255, 255, 255));
            line = (u_long *)gPacketNext;
            line[0] = 3 << GPU_TAG_LEN_SHIFT;
            line[1] = lineCode;
            line[2] = xy0;
            line[3] = xy1;
            ADD_PRIM(gOt + 1, gPacketNext);
            boxStart = (u_long *)gPacketNext;
            box = boxStart + 4;
            gPacketNext = (u8 *)box;
            box[0] = 6 << GPU_TAG_LEN_SHIFT;
            box[6] = GPU_POLYLINE_END;
            box[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | RGB(255, 255, 255));
            box[2] = xy0;
            box[3] = (x0 & 0xFFFF) | (y1 << 16);
            box[4] = x1 | (y1 << 16);
            box[5] = xy1;
            ADD_PRIM(gOt + 1, gPacketNext);
          }
          gPacketNext += 0x1C;
        }
      }
    } else {
      m_list->Draw(x, y, align);
    }
  }
  gDisplay->SelectScreen(savedScreen);
}

/* Draws a flat text at its position (its flags' bits 11-21 x, 22-31 y), in
 * its colour or its text's. */
void Cobjet2dVFonts::Draw() {
  CobjetText *text = m_text;
  u32 flags;
  int colour;

  if (text && ((flags = m_flags) & CNamed::FLAG_SHOWN)) {
    /* the page tested twice and the prim read again: the original's
     * shape (found by the permuter) */
    colour = text->m_colour;
    if (m_colour) {
      colour = m_colour ? m_colour : text->m_colour;
    }
    if ((m_text->m_flags & COBJET_TEXT_KIND_MASK) == CobjetText::KIND_LETTERS) {
      m_text->DrawLetters(colour,
                          (flags >> COBJET_2D_X_SHIFT) & COBJET_2D_X_MASK,
                          flags >> COBJET_2D_Y_SHIFT);
    } else {
      m_text->DrawItem(colour, (flags >> COBJET_2D_X_SHIFT) & COBJET_2D_X_MASK,
                       flags >> COBJET_2D_Y_SHIFT);
    }
  }
}
