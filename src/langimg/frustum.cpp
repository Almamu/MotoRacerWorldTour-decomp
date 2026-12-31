#include "langimg/frustum.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "langimg/collision.h"
#include "langimg/dashboard.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/particle.h"
#include "langimg/picture.h"
#include "langimg/race.h"
#include "langimg/racepanel.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/sprite.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgpu.h>
#include <libgte.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

/* One file of the original (docs/source_files.md): the texts, the sequences,
 * the dashboard, the collisions, the track and the frustum, from
 * CobjetText::Align to its static initializer and finalizer (the old
 * chunk_03's tail, chunk_04, chunk_05 and chunk_06's head; each family runs
 * across the old 8 KB cuts: Seq::Start/Seq::Step, Track::HasGates/Track::Reset,
 * Frustum::SetView/Frustum::Setup). GCC 2.91.66, -G8, split addresses,
 * -fmove-all-movables -fwritable-strings. chunk_03's head, to MatRotationSV,
 * is the Cobjet file's (chunk_02d). (docs/matching/issue-4-langimg-chunk03.md)
 */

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

                lineCode = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFFFFFF);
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
                box[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | 0xFFFFFF);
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

            lineCode = (GPU_LINE_F2 << GPU_CODE_SHIFT | 0xFFFFFF);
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
            box[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | 0xFFFFFF);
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

/* Starts a sequence: its objects' flags and m_3F set, and their linked
 * entries restarted, forwards or (back) backwards. Returns whether it has
 * entries. */
int Seq::Start(int snap, int back, int late) {
  SeqEntry *entry;

  m_state = 1;
  for (entry = m_entries; entry; entry = entry->m_next) {
    int shownFlags = Cobjet::FLAG_ALWAYS_DRAWN | Cobjet::FLAG_SHOWN;
    // two flags of unknown meaning (cobjet.h's CNamed), the second cleared
    int both = 0x180000;
    int keep = ~0x100000;
    int noLink = SEQ_ENTRY_LINK_BITS;
    CobjetList *objs;
    Cobjet *obj = 0;
    CanimMove *move;
    CobjetLink *link;
    int dir;

    objs = m_objs;
    if (entry->m_obj >= 0) {
      obj = objs->m_items[entry->m_obj];
    }
    if (!obj || (obj->m_flags & Cobjet::FLAG_FLAT)) {
      continue;
    }
    if (m_mode >= 5 && m_mode <= 7) { // modes of unknown meaning (the scripts')
      obj->m_flags |= shownFlags;
    }
    if ((obj->m_flags & both) == both) {
      obj->m_flags &= keep;
    }
    obj->SetSound(entry->m_sound);
    if ((*(int *)entry & noLink) == noLink) {
      continue;
    }
    move = (CanimMove *)m_links->m_items[entry->m_link];
    move->m_flags &= ~CANIM_BASE_HOLD_MASK;
    link = obj->m_links;
    if (link) {
      CanimBase *other = m_links->m_items[link->m_index];

      if (other && other != move && other->m_id == move->m_id) {
        other->m_nextKey = 0;
      }
    }
    // The original only walks the rest of the list: its first entry is
    // the only one tested (the loop's branch goes back to the m_next load)
    do {
      link = link->m_next;
    } while (link);
    // a move (its kinds 3 to 5)
    if (!snap && (u32)(move->m_id - CanimBase::KIND_MOVE) < 3) {
      obj->GetPosition(&move->m_pos);
      obj->GetAngles(&move->m_ang);
    }
    dir = back ? -1 : 1;
    if (move->m_play == CanimBase::PLAY_ALWAYS && move->m_nextKey && !snap &&
        dir == ((move->m_flags << 28) >> 28)) {
      continue;
    }
    move->Seek(back ? -1 : 1, &late, 0);
    move->Start(SECONDS(1), dir, snap, late);
  }
  return m_entries != 0;
}

/* The old chunk_04, from Seq::Step: the sequences, the dashboard, the
 * collisions and the track's first functions.
 * (docs/matching/issue-5-langimg-chunk04.md)
 */

// CollPos::Move's last two faces (a local pair, copied whole; not a layout)
struct FacePair {
  CollFace *m_last;
  CollFace *m_prev;
};

/* A sequence's frame: each entry's linked object applied
 * (Cobjet::ApplyAnim), the state set while any is running, the object
 * types seen flagged in gRace; and when it has stopped, its objects
 * reset. Returns its state. */
int Seq::Step() {
  SeqEntry *entry;
  SeqEntry *stopped;
  int *seen;
  int prev;
  int state;

  m_state = 0;
  if ((entry = m_entries)) {
    seen = 0;
    if (gRace) {
      seen = gRace->m_kindSeen; // a flag per object kind
    }
    for (; entry; entry = entry->m_next) {
      Cobjet *obj = 0;
      int index = entry->m_obj;
      CobjetList *objs = m_objs;
      CanimMove *move;
      int state;
      int running;

      if (index >= 0) {
        obj = objs->m_items[index];
      }
      if (!obj || (obj->m_flags & 0x100000) ||
          (*(int *)entry & SEQ_ENTRY_LINK_BITS) == SEQ_ENTRY_LINK_BITS) {
        continue;
      }
      move = (CanimMove *)m_links->m_items[entry->m_link];
      state = m_state;
      running = 0;
      if ((move->m_flags & CANIM_BASE_HOLD_MASK) || obj->ApplyAnim(move)) {
        running = 1;
      }
      m_state = state | running;
      if (seen) {
        int kind = ((u32)(obj->m_flags & (3u << Cobjet::KIND_SHIFT)) >>
                    Cobjet::KIND_SHIFT) -
                   1;

        if (kind >= 0) {
          int *kindSeen = &seen[kind];

          if (!*kindSeen) {
            *kindSeen = 1;
          }
        }
      }
    }
  }
  if ((prev = m_prev) && !(state = m_state)) {
    if ((state = m_reset)) {
      FlagObjects(0x180000, 0); // Seq::Start's two unknown flags
    }
    for (stopped = m_entries; stopped; stopped = stopped->m_next) {
      Cobjet *obj = 0;
      int index = stopped->m_obj;
      CobjetList *objs = m_objs;

      if (index >= 0) {
        obj = objs->m_items[index];
      }
      if (obj && !(obj->m_flags & Cobjet::FLAG_FLAT)) {
        obj->StartSound();
      }
    }
  }
  return m_state;
}

/* Sets and clears flags on the sequence's objects. Returns whether it has
 * entries. */
int Seq::FlagObjects(int set, int clear) {
  SeqEntry *entry;

  if (m_objs && (entry = m_entries)) {
    do {
      if (entry->m_obj != -1) {
        Cobjet *obj = 0;
        int index = entry->m_obj;
        CobjetList *objs = m_objs;

        if (index >= 0) {
          obj = objs->m_items[index];
        }
        if (obj) {
          obj->m_flags = (obj->m_flags | set) & ~clear;
        }
      }
    } while ((entry = entry->m_next));
  }
  return m_entries != 0;
}

/* Clears m_2C on the sequence's linked entries with that id (-1: all). */
void Seq::ResetLinks(int id) {
  SeqEntry *entry;

  if (m_links && (entry = m_entries)) {
    do {
      if (entry->m_link != -1) {
        CanimBase *link = m_links->m_items[entry->m_link];

        if (link && (id == -1 || link->m_id == id)) {
          link->m_nextKey = 0;
        }
      }
    } while ((entry = entry->m_next));
  }
}

/* Sets the direction of the sequence's linked entries with that id. */
void Seq::TurnLinks(int dir, int id) {
  SeqEntry *entry;

  if (m_links && (entry = m_entries)) {
    do {
      if (entry->m_link != -1) {
        CanimBase *link = m_links->m_items[entry->m_link];

        if (link && (id == -1 || link->m_id == id)) {
          int hold = (dir & 0xF) << CANIM_BASE_HOLD_SHIFT;

          link->m_flags = (link->m_flags & ~CANIM_BASE_HOLD_MASK) | hold;
        }
      }
    } while ((entry = entry->m_next));
  }
}

/* The set's sequence of that name, or 0. */
Seq *SeqSet::Find(const char *name) {
  Seq *seq = m_first;
  Seq *found = 0;

  if (name && *(s8 *)name && seq) {
    do {
      if (!stricmp(name, seq->Get())) {
        found = seq;
      } else {
        seq = seq->m_next;
      }
    } while (seq && !found);
  }
  return found;
}

/* Starts a sequence (Seq::Start) if it has entries; returns its count. */
int SeqSet::Start(Seq *seq, int snap, int back, int late) {
  int count = 0;

  if (seq) {
    count = seq->m_count;
    if (count > 0) {
      seq->Start(snap, back, late);
    }
  }
  return count;
}

/* Starts the set's sequence of that name. */
int SeqSet::StartNamed(const char *name, int snap, int back, int late) {
  return Start(Find(name), snap, back, late);
}

/* Resets the flags of the set's sequences of a mode (0: all). */
void SeqSet::Reset(int mode) {
  Seq *seq;

  for (seq = m_first; seq; seq = seq->m_next) {
    if (!mode || (int)seq->m_mode == mode) {
      seq->FlagObjects(0x180000, 0); // Seq::Start's two unknown flags
    }
  }
}

/* A frame of the set's sequences: the stopped ones' flags cleared, the
 * running ones stepped (Seq::Step). Returns their results, or'ed. */
int SeqSet::Step() {
  Seq *seq;

  for (seq = m_first; seq; seq = seq->m_next) {
    int state = seq->m_state;

    if (state) {
      seq->FlagObjects(0, Cobjet::FLAG_MOVED);
    }
  }
  m_lastResults = m_results;
  m_results = 0;
  for (seq = m_first; seq; seq = seq->m_next) {
    int state;

    seq->m_prev = seq->m_state;
    if ((state = seq->m_state)) {
      m_results |= seq->Step();
    }
  }
  return m_results;
}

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
    DrawSprite(0x9A, 0x4C, 0x25, -1, ONE, 0xFF);
  }
  if (m_shift) {
    DrawSprite(0x9A, x, y, -1, ONE, 0xFF);
  }
  DrawSprite(0x99, 0xD, 0x25, -1, m_bar, 0xFFFFFF);
  sprintf(buf, "%01i", m_gear);
  gSpriteMode = SPRITE_SEMI_TRANS;
  gSpriteLevel = SPRITE_LEVEL_NEUTRAL;
  gSpriteColour.m_word = 0xFFFFFF;
  Font::s_flags = 0;
  if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey) {
    Font::s_mode = Font::MODE_COLOUR;
    Font::s_grey = 0;
    Font::SetColour();
  }
  if (Font::s_colour != 0xFFFF) {
    Font::s_colour = 0xFFFF;
    Font::SetColour();
  }
  {
    /* the font through a pointer: the original reads it there */
    Font **font = gRaceFont0;

    (*font)->Draw(buf, m_x + x - 2, m_y + y - 11, &textRect);
  }
  if (wide) {
    DrawSprite(0x9B, 0x1B, 0x12, -1, ONE, 0x808080);
    DrawNeedle();
    DrawSprite(0x98, 0, 0, 0, ONE, 0x808080);
  } else {
    DrawSprite(0x9D, 0x49, 0x24, -1, ONE, 0x808080);
    DrawSprite(0x9D, x - 3, y - 1, -1, ONE, 0x808080);
    DrawSprite(0x9C, 0xC, 0x24, -1, ONE, 0x404040);
  }
}

/* The ordering table read after the tag's store and stepped to its entry
 * after the colour's (which keeps it in $s1, saved, as the original), the
 * colour word in a local (docs/matching/issue-5-langimg-chunk04.md). */
/* Draws the needle: a quad turned by m_angle. */
void Dashboard::DrawNeedle() {
  int angle = m_angle;
  angle &= 0xFFF;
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
  prim[2] = XY(cx + ((tipX - widthX + 0x8000) >> 16),
               cy + ((tipY + widthY + 0x8000) >> 16));
  prim[3] = XY(cx + ((tipX + widthX + 0x8000) >> 16),
               cy + ((tipY - widthY + 0x8000) >> 16));
  prim[4] = XY(cx - ((tailX + tailWidthX + 0x8000) >> 16),
               cy - ((tailY - tailWidthY + 0x8000) >> 16));
  prim[5] = XY(cx - ((tailX - tailWidthX + 0x8000) >> 16),
               cy - ((tailY + tailWidthY + 0x8000) >> 16));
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

CollPos::CollPos() {
  m_face = 0;
  m_lastFace = 0;
}

// Empty: GCC writes the delete flag's test
CollPos::~CollPos() {}

/* Whether a position is in the grid and its cell is set
 * (CollFace::InsideLocal).
 */
int CollFace::Contains(Vector3 *pos) {
  SVector local;

  if (!ToLocal(pos, &local)) {
    return 0;
  }
  return InsideLocal(&local, 0);
}

/* The set's grid a position is in: CollFace::FindNearFace's, else (unless
 * exact) the first through the index, or -1. */
int CollSurface::FindFace(Vector3 *pos, CollFace *prev, int exact) {
  int found = m_faces->FindNearFace(pos, m_count, prev);
  int x;
  int z;
  int cell;

  if (found >= 0) {
    return found;
  }
  if (exact) {
    return -1;
  }
  x = (pos->vx >> 12) / m_cell;
  z = (pos->vz >> 12) / m_cell;
  cell = z * m_w + x;
  if (m_index && cell >= 0 && cell < m_w * m_d) {
    short *range = m_index[cell];
    int count = range[1] - range[0] + 1;

    if (count <= 0) {
      return -1;
    }
    found = (m_faces + range[0])->FindIn(pos, count, prev);
    if (found >= 0) {
      found += range[0];
    }
  } else {
    found = m_faces->FindIn(pos, m_count, prev);
  }
  return found;
}

/* The first of n grids a position is in, or -1. The loop as a do-while
 * under an if: as a while (left && ...), the test of left after the loop either
 * blocks the jump straight to i = -1 or is dropped on the call's exit. The
 * arguments copied to locals declared after i put the prologue in the
 * original's order. */
int CollFace::FindIn(Vector3 *position, int n, CollFace *prev) {
  int i = 0;
  CollFace *face = this;
  Vector3 *pos = position;
  int left = n;
  int inside;

  if (left) {
    do {
      inside = face->CollFace::Contains(pos);
      face++;
      if (inside) {
        break;
      }
      i++;
    } while (--left);
  }
  if (!left) {
    i = -1;
  }
  return i;
}

/* One exit (the early returns as gotos to the last return r), the
 * neighbours' tests as if/else and one nb for both loops
 * (docs/matching/issue-5-langimg-chunk04.md). */
/* The index of the grid holding v, from start, one of its neighbours,
 * or one of theirs not tried yet; -1 if none. */
int CollFace::FindNearFace(Vector3 *position, int n_unused, CollFace *start) {
  CollFace *seen[14];
  Vector3 pos = *position;
  int match = -1;
  int seenCount = 0;
  int i, j, k;
  CollFace *nb;

  if (!start) {
    goto done;
  }
  if (start->CollFace::Contains(&pos)) {
    match = start - this;
    goto done;
  }
  for (i = 0; i < COLL_FACE_EDGE_COUNT; i++) {
    if (match != -1) {
      goto done;
    }
    if (start->m_nb[i] == COLL_FACE_NB_NONE) {
      nb = 0;
    } else {
      nb = start + start->m_nb[i];
    }
    if (nb && nb->CollFace::Contains(&pos)) {
      match = nb - this;
    }
  }
  if (match != -1) {
    return match;
  }
  seen[seenCount++] = start;
  for (i = 0; i < COLL_FACE_EDGE_COUNT; i++) {
    if (start->m_nb[i] != COLL_FACE_NB_NONE) {
      seen[seenCount++] = start + start->m_nb[i];
    }
  }
  for (i = 0; i < COLL_FACE_EDGE_COUNT; i++) {
    if (match != -1) {
      goto done;
    }
    if (start->m_nb[i] == COLL_FACE_NB_NONE) {
      nb = 0;
    } else {
      nb = start + start->m_nb[i];
    }
    if (!nb) {
      continue;
    }
    for (j = 0; j < COLL_FACE_EDGE_COUNT; j++) {
      CollFace *nb2;
      int found;

      if (match != -1) {
        break;
      }
      if (nb->m_nb[j] == COLL_FACE_NB_NONE) {
        nb2 = 0;
      } else {
        nb2 = nb + nb->m_nb[j];
      }
      if (!nb2) {
        continue;
      }
      found = 0;
      for (k = 0; k < seenCount; k++) {
        if (seen[k] == nb2) {
          found = 1;
          break;
        }
      }
      if (found) {
        continue;
      }
      seen[seenCount++] = nb2;
      if (nb2->CollFace::Contains(&pos)) {
        match = nb2 - this;
      }
    }
  }
done:
  return match;
}

/* Whether a cell position is inside a grid: its distances from the four
 * sides' planes (each an angle in the low 12 bits, a distance in the high
 * 16; the fourth only when its bit 15 is clear, else the third again),
 * through the GTE, stored in d when given; whether none is negative. */
// Workarounds (group D40), on top of the pins below (sinCos in $t0, the light's
// first word in $t3, the third table word in $v0 behind a barrier, the fourth
// plane's bit test in signs):
// - the background colour's first and third values pinned to the original's $v0
// and $t0, the
//   third after a do-while: a pinned set isn't raised in sched1 and would go up
//   to the top, and the loop note makes it a barrier, so it follows the other
//   two as the original's;
// - the first table index pinned to $v0: its andi then keeps its source place,
// before the
//   table's la, and the pin's register isn't closed by the colour's widened
//   life.
int CollFace::InsideLocal(SVector *local, int *dists) {
  int edge = m_edges[0];
  int edge1 = m_edges[1];
  int edge2 = m_edges[2];
  register int sinCos asm("$8");
  int sinCos1;
  register int sinCos2 asm("$2"); // loaded once $v0 is free, as the original
  int dist0, dist1, dist2;
  int dist3;
  int signs;

  {
    register int offset0 asm("$2") = edge >> 16;
    int offset1 = edge1 >> 16;

    do {
    } while (0);
    register int offset2 asm("$8") = edge2 >> 16;

    GTE_SET_BK(offset0, offset1, offset2);
  }
  {
    register int angle0 asm("$2") = edge & COLL_FACE_ANGLE_MASK;

    sinCos = *(int *)rcossin_tbl[angle0];
  }
  sinCos1 = *(int *)rcossin_tbl[edge1 & COLL_FACE_ANGLE_MASK];
  {
    int light1 = (sinCos & 0xFFFF) | (sinCos1 & 0xFFFF0000);
    register u32 light0 asm("$11") = (u32)sinCos >> 16;
    int light2;
    const int *table2 = (int *)rcossin_tbl[edge2 & COLL_FACE_ANGLE_MASK];

    // The third word's load after the second word's and/or (which frees $v0),
    // not up among the other loads; its address computed before (group D25b).
    DELAY_SLOT_BARRIER();
    sinCos2 = *table2;
    light2 = sinCos1 << 16;
    GTE_SET_LIGHT(light0, light1, light2, (u32)sinCos2 >> 16, sinCos2);
  }
  GTE_LWC2(0, 0, local);
  GTE_LWC2(1, 4, local);
  GTE_MVMVA_LV0BK();
  edge = m_edges[3];
  sinCos = *(int *)rcossin_tbl[edge & COLL_FACE_ANGLE_MASK];
  GTE_GET_MAC(dist0, dist1, dist2);
  signs =
      edge &
      COLL_FACE_EDGE_NONE; // r's register for the test: $v0, as the original
  if (!signs) {
    register u32 cos3 asm("$11") = (u32)sinCos >> 16;

    int sin3 = sinCos & 0xFFFF;
    int offset3 = edge >> 16;

    GTE_CTC2(cos3, 8);
    GTE_CTC2(sin3, 9);
    GTE_CTC2(offset3, 13);
    GTE_MVMVA_LV0BK();
  }
  signs = dist0 | dist1 | dist2;
  if (dists) {
    dists[0] = dist0;
    dists[1] = dist1;
    dists[2] = dist2;
  }
  GTE_MFC2(dist3, 25);
  signs |= dist3;
  if (dists) {
    dists[3] = dist3;
  }
  return (u32)~signs >> 31;
}

/* The distances of a and b from a plane (its angle in the low 12 bits,
 * its distance in the high 16), through the GTE; whether they're on
 * either side. */
// A workaround: the table's word, the operands and the results pinned to the
// original's registers. As pseudos, combine folds *(int *)b into
// GTE_SET_LIGHT's asm as a memory operand (loaded by reload, in an address
// register), and local alloc and sched order the rest otherwise.
int CollFace::EdgeDistances(int *plane, SVector *a, SVector *b, long *dists) {
  int edge = *plane;
  register int sinCos asm("$4") =
      *(int *)rcossin_tbl[edge & COLL_FACE_ANGLE_MASK];
  int dist = edge >> 16;
  int zero = 0;
  int distA;
  register int distB asm("$4");
  int crosses;
  register int aZ asm("$2");

  GTE_SET_V0((u32)sinCos >> 16, sinCos);
  GTE_SET_BK(dist, zero, dist);
  {
    register int bXY asm("$3");
    int bZ;

    aZ = (u16)a->vz;
    bXY = *(int *)b;
    bZ = (int)b->vz;
    GTE_SET_LIGHT(*(int *)a, aZ, zero, bXY, bZ);
  }
  GTE_MVMVA_LV0BK();
  GTE_GET_MAC13(distA, distB);
  crosses = (u32)(distA ^ distB) >> 31;
  dists[0] = distA;
  dists[1] = distB;
  return crosses;
}

/* a over a - b, 4.12; 0 if they're equal. */
int CollFace::EdgeRatio(int a, int b) {
  if (a == b) {
    return 0;
  }
  return (a << 12) / (a - b);
}

/* From a towards b by t (4.12). */
void CollFace::Lerp(int t, SVector *a, SVector *b, SVector *out) {
  out->vx = a->vx + (b->vx - a->vx) * t / ONE;
  out->vy = a->vy + (b->vy - a->vy) * t / ONE;
  out->vz = a->vz + (b->vz - a->vz) * t / ONE;
}

/* Where a to b crosses the plane: a moved along it when a is behind, the
 * interpolation otherwise. The plane's angle is taken from the pointer
 * itself, as the original does. */
int CollFace::EdgeClamp(int *plane, SVector *a, SVector *b, SVector *out) {
  long dists[2];

  EdgeDistances(plane, a, b, dists);
  if (dists[0] < 0) {
    int sinCos = *(int *)rcossin_tbl[(int)plane & COLL_FACE_ANGLE_MASK];

    out->vx = a->vx - ((dists[0] * (sinCos >> 16)) >> 12);
    out->vy = a->vy;
    out->vz = a->vz - ((dists[0] * (short)sinCos) >> 12);
  } else {
    Lerp(EdgeRatio(dists[0], dists[1]), a, b, out);
  }
  return 1;
}

/* A position's cell in the grid; 0 if out of range. */
int CollFace::ToLocal(Vector3 *pos, SVector *local) {
  int x = (pos->vx - m_x) >> COLL_FACE_LOCAL_SHIFT;
  int y = (pos->vy - (m_y >> 8)) >> COLL_FACE_LOCAL_SHIFT;
  int z = (pos->vz - m_z) >> COLL_FACE_LOCAL_SHIFT;

  if ((short)x != x) {
    return 0;
  }
  if ((short)z != z) {
    return 0;
  }
  local->vx = x;
  local->vy = y;
  local->vz = z;
  return 1;
}

/* A cell's position. */
void CollFace::FromLocal(SVector *local, Vector3 *pos) {
  int originY;

  pos->vx = (local->vx << COLL_FACE_LOCAL_SHIFT) + m_x;
  originY = m_y >> 8;
  pos->vy = (local->vy << COLL_FACE_LOCAL_SHIFT) + originY;
  pos->vz = (local->vz << COLL_FACE_LOCAL_SHIFT) + m_z;
}

/* The floor's height under a position (24.8), from the slope of the half
 * of the cell it's in (the other half's when a second slope is set and the
 * position is past its line), and that slope's normal in n when given. */
int CollFace::Height(Vector3 *pos, Vector3 *normal) {
  short *plane2 = m_plane2;
  short *plane = m_plane;
  int split = m_split;
  int light0;
  int light1;
  int light2;
  int splitOffset;
  int plane2Offset;
  int dx;
  int dz;
  int splitSide;
  int planeDist;
  int dy;

  if (split & COLL_FACE_EDGE_NONE) {
    light0 = 0;
    light1 = 0;
    light2 = 0;
    splitOffset = 0;
    plane2Offset = 0;
  } else {
    int sinCos;

    splitOffset = split >> 16;
    sinCos = *(int *)rcossin_tbl[split & COLL_FACE_ANGLE_MASK];
    plane2Offset = plane2[3];
    light0 = (u32)sinCos >> 16;
    light1 = (sinCos & 0xFFFF) | (m_plane2[0] << 16);
    light2 = (u16)plane2[1] | (plane2[2] << 16);
  }
  {
    int normalZ = plane[2];
    int planeOffset = plane[3];
    int normalXY = (u16)plane[0] | (plane[1] << 16);

    GTE_CTC2(light0, 8);
    GTE_CTC2(light1, 9);
    GTE_CTC2(light2, 10);
    GTE_CTC2(normalXY, 11);
    GTE_CTC2(normalZ, 12);
    GTE_CTC2(splitOffset, 13);
    GTE_CTC2(plane2Offset, 14);
    GTE_CTC2(planeOffset, 15);
  }
  dx = (pos->vx - m_x) >> COLL_FACE_LOCAL_SHIFT;
  dy = 0;
  dz = (pos->vz - m_z) >> COLL_FACE_LOCAL_SHIFT;
  GTE_MTC2(dx, 9);
  GTE_MTC2(dy, 10);
  GTE_MTC2(dz, 11);
  GTE_MVMVA_LIRBK();
  GTE_GET_MAC13(splitSide, planeDist);
  if (splitSide > 0) {
    plane = plane2;
    GTE_MFC2(planeDist, 26);
  }
  if (normal) {
    int x = plane[0];
    x <<= 12;
    int y = plane[1] << 12;
    int z = plane[2] << 12;

    normal->vy = y;
    normal->vx = x;
    normal->vz = z;
  }
  int height = planeDist << 12;
  height = (height / plane[1]) << COLL_FACE_LOCAL_SHIFT;
  return (m_y >> 8) - height;
}

/* A position put back on the floor (CollFace::Height's slopes): when it's
 * under the slope of the half it's in, it's moved out along that slope's
 * normal (both halves tried when the cell has two); when it's above on the
 * first try, its height is the slope's there. The result in out, the slope's
 * normal in n when given. */
void CollFace::PushOut(Vector3 *pos, Vector3 *out, Vector3 *normal) {
  short *plane = m_plane;
  short *plane2 = m_plane2;
  int split = m_split;
  int light0;
  int light1;
  int light2;
  int splitOffset;
  int plane2Offset;
  int tries;
  int triesLeft;
  int x;
  int y;
  int z;
  int splitSide;
  int planeDist;

  if (split & COLL_FACE_EDGE_NONE) {
    light0 = 0;
    light1 = 0;
    light2 = 0;
    splitOffset = 0;
    plane2Offset = 0;
    tries = 1;
  } else {
    int sinCos;

    splitOffset = split >> 16;
    tries = 2;
    sinCos = *(int *)rcossin_tbl[split & COLL_FACE_ANGLE_MASK];
    plane2Offset = plane2[3];
    light0 = (u32)sinCos >> 16;
    light1 = (sinCos & 0xFFFF) | (plane2[0] << 16);
    light2 = (u16)plane2[1] | (plane2[2] << 16);
  }
  {
    int normalZ = plane[2];
    int planeOffset = plane[3];
    int normalXY = (u16)plane[0] | (plane[1] << 16);

    // The light matrix as single moves (one asm with all eight inputs
    // gave normalXY and normalZ each other's registers), then the background
    // colour
    GTE_CTC2(light0, 8);
    GTE_CTC2(light1, 9);
    GTE_CTC2(light2, 10);
    GTE_CTC2(normalXY, 11);
    GTE_CTC2(normalZ, 12);
    GTE_SET_BK(splitOffset, plane2Offset, planeOffset);
  }
  y = 0;
  // i's set and n->vy's store below in do-while (0)s, a workaround: the loop
  // weight on their references gives i and y the original's $t1 and $t2
  // (docs/decomp.md, "Loop-note workarounds")
  do {
    triesLeft = tries;
  } while (0);
  x = (pos->vx - m_x) >> COLL_FACE_LOCAL_SHIFT;
  z = (pos->vz - m_z) >> COLL_FACE_LOCAL_SHIFT;
  goto test;
first:
  y = -(planeDist << 12) / plane[1];
  goto done;
  do {
    x -= (planeDist * plane[0]) >> 16;
    y -= (planeDist * plane[1]) >> 16;
    z -= (planeDist * plane[2]) >> 16;
    if (--triesLeft == 0) {
      goto done;
    }
  test:
    GTE_SET_IR(x, y, z);
    GTE_MVMVA_LIRBK();
    GTE_GET_MAC13(splitSide, planeDist);
    if (splitSide > 0) {
      plane = plane2;
      GTE_MFC2(planeDist, 26);
    }
  } while (planeDist < 0);
  if (tries == triesLeft) {
    goto first;
  }
done:
  out->vx = (x << COLL_FACE_LOCAL_SHIFT) + m_x;
  {
    int originY = m_y >> 8;
    out->vy = (y << COLL_FACE_LOCAL_SHIFT) + originY;
  }
  out->vz = (z << COLL_FACE_LOCAL_SHIFT) + m_z;
  if (normal) {
    x = plane[0];
    x <<= 12;
    y = plane[1];
    y <<= 12;
    z = plane[2];
    z <<= 12;
    normal->vx = x;
    do {
      normal->vy = y;
    } while (0);
    normal->vz = z;
  }
}

/* A vector copied, all three loads first. Macros, not an inline, because
 * CollPos::Move's v is pinned (a workaround): passed to an inline, the pinned
 * pointer is copied into a pseudo (an `addu` to $v0) and the loop's nearest = 0
 * moves to its entry. The copy out of v (VEC_COPY_P) takes its source
 * through a pointer of its own, as an inline's parameter, so &t->m_pos's vy
 * and vz are read off the loop's hoisted address as in the original. */
#define VEC_COPY(d, s)                                                         \
  ({                                                                           \
    int x_ = (s)->vx;                                                          \
    int y_ = (s)->vy;                                                          \
    int z_ = (s)->vz;                                                          \
    (d)->vx = x_;                                                              \
    (d)->vy = y_;                                                              \
    (d)->vz = z_;                                                              \
  })
#define VEC_COPY_P(d, s)                                                       \
  ({                                                                           \
    Vector3 *s_ = (s);                                                         \
    int x_ = s_->vx;                                                           \
    int y_ = s_->vy;                                                           \
    int z_ = s_->vz;                                                           \
    (d)->vx = x_;                                                              \
    (d)->vy = y_;                                                              \
    (d)->vz = z_;                                                              \
  })

/* A position moved through the grids from the one it was in: each grid's
 * cell tested, else its nearest side crossed into the neighbour there (10
 * times at most, never back to the last two); on a side with no neighbour
 * the position is put on that side. Returns the side, or -1. When no grid
 * is found that way, the set's grid holding it.
 *
 * The blocks are in the original's order (the cell test at the loop's
 * bottom, the no-neighbour side last). The sides' loop is a do-while: as
 * a for, its entry test kept the slopes' address (sp+0x30) hoisted out of
 * the outer loop and spilled. The copy at the cell test is in the loop's
 * condition, so its &t->m_pos is the loop's hoisted one ($s3); each found
 * branch copies for itself (cross-jumping merges the stores) and the
 * lookup sets edge in each branch. */
int CollPos::Move(Vector3 *target) {
  FacePair last;
  union {
    FacePair init;
    int dist[2];
  } u;
  SVector local;
  int dists[4];
  SVector from;
  SVector clamped;
  int stepsLeft;
  int bestDist;
  CollFace *cur;
  CollFace *next;
  int edge;

  /* The original saves every register before copying the parameters.
   * Workarounds: the empty asm keeps memset's arguments after the saves;
   * the parameters are copied after it, self behind OPAQUE (else CSE folds
   * the copy back into the parameter, copied among the saves), to pinned
   * to the original's $s5 (as a pseudo it takes $s2 and rotates the
   * others). A pinned copy is a hard register to sched1, so self's copy, a
   * pseudo set once, goes first and memset's first argument between. */
  DELAY_SLOT_BARRIER();
  CollPos *self = this;
  OPAQUE(self);
  register Vector3 *to asm("$21") = target;
  {
    /* Read once: through the copy CSE no longer forwards it. */
    CollFace *face = self->m_face;

    u.init.m_last = face;
    u.init.m_prev = face;
  }
  last = u.init;
  memset(u.dist, 0, sizeof(u.dist));
  stepsLeft = COLL_POS_MOVE_STEPS;
  bestDist = 0;
  cur = self->m_face;
  if (!cur) {
    stepsLeft = 0;
    goto out;
  }
  while (edge = -1, cur->ToLocal(to, &local),
         !cur->InsideLocal(&local, dists) || (VEC_COPY(&self->m_pos, to), 0)) {
    int side;
    int nearest = 0;

    side = cur->m_edgeParts[3].m_angle < 0 ? 2 : 3;
    do {
      if (dists[side] < nearest) {
        int nb = cur->m_nb[side];

        edge = side;
        if (nb == COLL_FACE_NB_NONE) {
          next = 0;
        } else {
          next = cur + nb;
        }
        nearest = dists[side];
      }
    } while (--side != -1);
    if (next) {
      if (next == last.m_last) {
        if (dists[edge] < bestDist) {
          cur = next;
        }
        edge = -1;
        VEC_COPY(&self->m_pos, to);
        goto out;
      }
      if (next == last.m_prev) {
        if (u.dist[0] < bestDist) {
          if (bestDist < dists[edge]) {
            cur = next;
          }
        } else {
          cur = dists[edge] < u.dist[0] ? last.m_last : next;
        }
        edge = -1;
        VEC_COPY(&self->m_pos, to);
        goto out;
      }
      last.m_prev = last.m_last;
      last.m_last = cur;
      u.dist[1] = u.dist[0];
      u.dist[0] = bestDist;
      bestDist = dists[edge];
      cur = next;
    } else {
      cur->ToLocal(&self->m_pos, &from);
      cur->EdgeClamp(&cur->m_edges[edge], &from, &local, &clamped);
      cur->FromLocal(&clamped, &self->m_pos);
      VEC_COPY_P(to, &self->m_pos);
      goto out;
    }
    if (!--stepsLeft) {
      goto lookup;
    }
  }
out:
  if (!stepsLeft) {
    CollSurface *surface;
    CollFace *found;
    int index;

  lookup:
    found = 0;
    surface = gRace->m_coll;
    index = surface->FindFace(to, self->m_face, 0);
    if (index != -1) {
      found = surface->m_faces + index;
    }
    cur = found;
    if (cur) {
      edge = -1;
      self->m_face = cur;
      VEC_COPY(&self->m_pos, to);
    } else {
      edge = -1;
      cur = self->m_face;
    }
  }
  self->m_face = cur;
  return edge;
}

/* The track's AI entries (kind 0x44) grouped by their m_474. */
void Track::GroupAi(CModuleMr3 *module) {
  Race *race;
  int i;
  int j;

  m_unused00 = 0;
  for (i = 0; i < TRACK_GROUP_COUNT; i++) {
    m_groupSize[i] = 0;
  }
  race = module->m_race;
  for (j = 0; j < RACE_MAX_ENTRIES; j++) {
    RaceEntry *entry = race->EntryAt(j);

    // racing (bit 6) and RaceEntry::KIND_AI (bits 1-5): one test of both
    if ((entry->m_flags & (RACE_ENTRY_KIND_MASK | RACE_ENTRY_FLAG_RACING)) ==
        (RACE_ENTRY_FLAG_RACING | RaceEntry::KIND_AI
                                      << RACE_ENTRY_KIND_SHIFT)) {
      MotoAi *ai = (MotoAi *)entry->m_bike;
      int group = ai->m_group;

      m_groups[group][m_groupSize[group]] = ai;
      m_groupSize[group]++;
    }
  }
}

/* Whether the track has its gates. */
int Track::HasGates() { return m_lists != 0; }

/* The old chunk_05, from Track::Reset: the track and the frustum's first
 * functions. (docs/matching/issue-6-langimg-chunk05.md) */

/* Sorts the race's AI entries racing by their m_474, and resets the
 * rest. */
void Track::Reset(CModuleMr3 *module) {
  int count[TRACK_GROUP_COUNT];
  Race *race;
  int i;
  int j;

  for (i = 0; i < TRACK_GROUP_COUNT; i++) {
    count[i] = 0;
  }
  race = module->m_race;
  for (j = 0; j < RACE_MAX_ENTRIES; j++) {
    RaceEntry *entry = race->EntryAt(j);

    // racing (bit 6) and RaceEntry::KIND_AI (bits 1-5): one test of both
    if ((entry->m_flags & (RACE_ENTRY_KIND_MASK | RACE_ENTRY_FLAG_RACING)) ==
        (RACE_ENTRY_FLAG_RACING | RaceEntry::KIND_AI
                                      << RACE_ENTRY_KIND_SHIFT)) {
      MotoAi *ai = (MotoAi *)entry->m_bike;
      int group = ai->m_group;

      m_groups[group][count[group]] = ai;
      count[group]++;
    }
  }
  m_ringFirst = 0;
  m_groupBehind = 0;
  m_playerPlace = 7;
  m_rivalGroup = -1;
  m_finalStretch = 0;
  m_lastRivalGroup = -1;
  m_magic = 0x12345678;
}

/* The race state's frame: the entries stepped, the places sorted, and the
 * ring's vectors reset. */
void Track::Update(CModuleMr3 *module) {
  RaceEntry *entry;
  int i;

  if (!m_enabled) {
    return;
  }
  LinkRing(module);
  entry = module->m_race->m_entries;
  m_rivalGroup = -1;
  for (i = 0; i < RACE_MAX_ENTRIES; i++, entry++) {
    int racing = entry->m_bits.m_racing;

    if (racing) {
      PlaceBike(i, module, 0);
    }
  }
  GroupBehind(m_ringFirst);
  RankGroups();
  MotoAi::s_pressureMax = 0;
  entry = m_ringFirst;
  if (entry->m_bike->m_racePos.m_next) {
    do {
      MotoBase *bike = entry->m_bike;

      bike->m_avoidPush.SetAll(0);
      bike->m_sidePush.SetAll(0);
      bike->m_sidePushOther.SetAll(0);
      entry = bike->m_racePos.m_next;
      bike->m_avoidSpeed = ONE;
    } while (entry != m_ringFirst);
  }
}

/* An entry's place on the track stepped (docs/matching/issue-6-langimg-
 * chunk05.md): the planes across the points behind and ahead of it (their
 * headings) moved back or on until it's between them, its distance along
 * the lap interpolated between theirs, its neighbours by place, and for the
 * player's kind the rival ahead and the last lap's flag. Not yet placed:
 * the nearest point found over the whole track, then stepped again. The
 * walks name the planes by the entry's fields (&place->m_n1), which the loop
 * hoists and CSE turns into copies of the outer pointers; every plane,
 * the search's included, is made by TrackGate::Plane with the point's address
 * written in the call. n2 is set again (&place->m_n2) just before the second
 * walk's test: the walk's hoisted &place->m_n2 is then a copy of n2's register,
 * as the original's, not place + 0x2C again. The track is `Track *const track`
 * (as a method's `this` would be): its stack slot is then unchanging, so
 * stores through pointers don't kill a reload of it (sched2 lifts the
 * reloads above them, and post-reload CSE copies $t2 for the rival's
 * call). */
// The plane through a track point, across its heading: its normal and distance

inline int TrackGate::Plane(Vector3 *n) {
  n->vx = rcossin_tbl[m_heading & 0xFFF][1];
  n->vy = 0;
  n->vz = rcossin_tbl[m_heading & 0xFFF][0];
  return -n->Dot(m_pos);
}

void Track::PlaceBike(int entryIndex, CModuleMr3 *module, int again) {
  Track *const track = this;
  Race *race = module->m_race;
  RaceEntry *entry = 0;

  if (entryIndex >= 0) {
    entry = &race->m_entries[entryIndex];
  }

  if (!track->m_enabled) {
    return;
  }
  {
    MotoBase *bike = entry->m_bike;
    RacePos *place = &bike->m_racePos;
    Vector3 *pos = &bike->m_pos;

    if (place->m_placed) {
      Vector3 *n1 = &bike->m_racePos.m_n1;
      TrackGateList *list1 = &track->m_lists[place->m_sec1];
      TrackGateList *list2 = &track->m_lists[place->m_sec2];
      Vector3 *n2;

      place->m_s1 = place->m_n1Offset + n1->Dot(*pos);
      n2 = &place->m_n2;
      while (place->m_s1 < 0) {
        place->m_n2.Set(place->m_n1);
        place->m_n2Offset = place->m_n1Offset;
        place->m_pt2 = place->m_pt1;
        place->m_sec2 = place->m_sec1;
        if (--place->m_pt1 < 0) {
          if (place->m_sec1) {
            place->m_pt1 = 0;
            break;
          }
          place->m_pt1 = list1->m_count - 1;
        }
        place->m_n1Offset = list1->m_gates[place->m_pt1].Plane(&place->m_n1);
        place->m_s1 = place->m_n1Offset + place->m_n1.Dot(*pos);
      }
      n2 = &place->m_n2;
      place->m_s2 = -(place->m_n2Offset + n2->Dot(*pos));
      while (place->m_s2 <= 0) {
        Vector3 *normal1 = &place->m_n1;
        int jumpTo = -1;

        normal1->Set(place->m_n2);
        place->m_n1Offset = place->m_n2Offset;
        place->m_sec1 = place->m_sec2;
        place->m_pt1 = place->m_pt2;
        place->m_pt2++;
        if (place->m_sec1 == 1 &&
            (entry->m_flags << 26 >> 27) == RaceEntry::KIND_PLAYER) {
          int jumpFrom = -1;

          if (gGameState.m_track == 2 || gGameState.m_track == 0) {
            jumpFrom = 29;
          } else if (gGameState.m_track == 4) {
            jumpFrom = 19;
          }
          if (jumpFrom != -1 && place->m_pt2 >= jumpFrom) {
            if (gGameState.m_track == 2) {
              jumpTo = 0xE8;
            } else if (gGameState.m_track == 0) {
              jumpTo = 0x46;
            } else if (gGameState.m_track == 4) {
              jumpTo = 0x1CD;
            }
          }
        }
        if (place->m_pt2 >= list2->m_count || jumpTo != -1) {
          if (!place->m_sec2) {
            place->m_pt2 = 0;
          } else {
            if (jumpTo != -1) {
              place->m_pt2 = jumpTo;
            } else {
              place->m_pt2 = list2->m_rejoin;
            }
            place->m_sec2 = 0;
            place->m_sec1 = 0;
            if ((place->m_pt1 = place->m_pt2 - 1) < 0) {
              place->m_pt1 = track->m_lists->m_count - 1;
            }
            place->m_n1Offset =
                track->m_lists[place->m_sec1].m_gates[place->m_pt1].Plane(
                    &place->m_n1);
          }
        }
        list2 = &track->m_lists[place->m_sec2];
        list1 = &track->m_lists[place->m_sec1];
        place->m_n2Offset = list2->m_gates[place->m_pt2].Plane(&place->m_n2);
        place->m_s2 = -(place->m_n2Offset + place->m_n2.Dot(*pos));
        place->m_s1 = place->m_n1Offset + normal1->Dot(*pos);
      }
      {
        int span;
        Race *raceNow;
        int placeIndex;

        place->m_dist = list1->m_gates[place->m_pt1].m_dist;
        span = track->m_lists[place->m_sec2].m_gates[place->m_pt2].m_dist -
               place->m_dist;
        if (span < 0) {
          span += track->m_lapLength;
        }
        if (!span) {
          place->m_frac = 0;
        } else {
          place->m_frac = (place->m_s1 << 12) / (place->m_s1 + place->m_s2);
        }
        place->m_dist += span * place->m_frac >> 12;
        raceNow = module->m_race;
        placeIndex = raceNow->m_placeOf[entryIndex];
        place->m_place = placeIndex;
        placeIndex++;
        if (placeIndex >= raceNow->m_racing) {
          place->m_behind = 0;
        } else {
          place->m_behind = raceNow->EntryAt(raceNow->m_byPlace[placeIndex]);
        }
        placeIndex -= 2;
        if (placeIndex < 0) {
          place->m_ahead = 0;
        } else {
          place->m_ahead = raceNow->EntryAt(raceNow->m_byPlace[placeIndex]);
        }
        if ((entry->m_flags << 26 >> 27) == RaceEntry::KIND_PLAYER) {
          RaceEntry *ahead;

          track->m_ringFirst = entry;
          track->m_playerPlace = ++placeIndex;
          ahead = place->m_ahead;
          if (ahead && (ahead->m_flags << 26 >> 27) == RaceEntry::KIND_AI) {
            MotoAi *aheadAi = (MotoAi *)ahead->m_bike;
            int group = aheadAi->m_group;

            if (track->m_groupBehind != group) {
              if (abs(track->Gap(place, &aheadAi->m_racePos)) <
                      track->m_rivalRange &&
                  track->m_lastRivalGroup != group) {
                track->m_rivalGroup = group;
                track->m_lastRivalGroup = group;
              }
            } else {
              track->m_lastRivalGroup = -1;
            }
          }
          if (entry->m_lap != -1) {
            track->m_finalStretch = 0;
            if ((u32)entry->m_lap >= (u32)(raceNow->m_laps - 1) &&
                entry->m_lapProgress > 0x1000000 * 9 / 10) { // 9/10 of a lap
              track->m_finalStretch = 1;
            }
          }
        }
      }
    } else if (track->HasGates()) {
      int bestList = -1;
      int bestPoint = -1;
      int bestDist = 0x7FFFFFFF;
      int list;

      for (list = 0; list < track->m_listCount; list++) {
        int point;

        for (point = 0; point < track->m_lists[list].m_count; point++) {
          Vector3 normal;
          int offset;

          offset = track->m_lists[list].m_gates[point].Plane(&normal);
          if (normal.Dot(*pos) + offset >= 0) {
            int dist;

            Vector3 span = *pos - track->m_lists[list].m_gates[point].m_pos;
            dist = span.Length();
            if (dist < bestDist) {
              bestList = list;
              bestPoint = point;
              bestDist = dist;
            }
          }
        }
      }
      place->m_sec1 = bestList;
      place->m_pt1 = bestPoint;
      place->m_n1Offset =
          track->m_lists[bestList].m_gates[bestPoint].Plane(&place->m_n1);
      place->m_pt2 = place->m_pt1 + 1;
      place->m_sec2 = place->m_sec1;
      if (place->m_pt2 >= track->m_lists[place->m_sec2].m_count) {
        if (!place->m_sec2) {
          place->m_pt2 = 0;
        } else {
          place->m_pt2 = track->m_lists[place->m_sec2].m_rejoin;
          place->m_sec2 = 0;
        }
      }
      place->m_n2Offset =
          track->m_lists[place->m_sec2].m_gates[place->m_pt2].Plane(
              &place->m_n2);
      place->m_placed = 1;
      PlaceBike(entryIndex, module, again);
    }
    if (again) {
      entry->m_bike->m_racePos.m_lastDist = entry->m_bike->m_racePos.m_dist;
    }
  }
}

/* The point after p of section s, wrapping to the section's rejoin point
 * of section 0 (Track::Seek finds it the same way). */
inline void Track::NextPoint(int *list, int *point) {
  (*point)++;
  if (*point >= m_lists[*list].m_count) {
    *point = 0;
    if (*list) {
      *point = m_lists[*list].m_rejoin;
      *list = 0;
    }
  }
}

inline int Track::InGateSpan(TrackGateList *lists, int list, int point,
                             int to) {
  // The entry as an integer sum with the index first: the original's addu has
  // the scaled index as its first operand
  TrackGateList *gates =
      (TrackGateList *)(list * (int)sizeof(TrackGateList) + (int)lists);
  int nextList = list;
  int dist = gates->m_gates[point].m_dist;

  if (to >= dist) {
    int nextPoint = point + 1;
    int nextDist;

    if (nextPoint >= gates->m_count) {
      nextPoint = 0;
      if (list) {
        nextPoint = gates->m_rejoin;
        nextList = 0;
      }
    }
    nextDist = lists[nextList].m_gates[nextPoint].m_dist;
    if (nextDist < dist) {
      nextDist += m_lapLength;
    }
    return to < nextDist;
  }
  return 0;
}

/* A lane's position and direction at distance to along the track: *sec and *pt
 * walked forward (or back) from distance from until to falls between a point
 * and the next, the fraction between them, then the positions at the previous
 * point, this one and the one after next (Track::LinePos), the direction
 * between the last two normalised. */
void Track::Seek(int from, int to, Vector3 *pos, Vector3 *dir, int *sec,
                 int *pt, int lane) {
  TrackGateList *lists;
  int list, point, dist, nextDist, frac;
  register int nextList asm(
      "$16"); // the original's $s0 (as a pseudo it ranks below np and the rest)
  int nextPoint;
  Vector3 behind;

  // Each search tests the point through InGateSpan given the lists as read
  // there; the table is the last search's read (tab set after each loop: CSE
  // then reuses the loop's load, where a table set in the loop's condition is
  // copied for InGateSpan in the first search)
  if (to - from > 0) {
    list = *sec;
    while (point = *pt, !InGateSpan(m_lists, list, point, to)) {
      *pt = point + 1;
      list = *sec;
      if (point + 1 >= m_lists[list].m_count) {
        if (!list) {
          *pt = 0;
          list = *sec;
        } else {
          *pt = m_lists[list].m_rejoin;
          *sec = 0;
          list = 0;
        }
      }
    }
    lists = m_lists;
  } else {
    while (list = *sec, point = *pt, !InGateSpan(m_lists, list, point, to)) {
      *pt = point - 1;
      if (point - 1 < 0 && !*sec) {
        *pt = m_lists[0].m_count - 1;
      }
    }
    lists = m_lists;
  }
  nextList = list;
  {
    TrackGateList *gates =
        (TrackGateList *)(nextList * (int)sizeof(TrackGateList) + (int)m_lists);
    int count = gates->m_count;

    // nextList given a new value once its count is read: GCSE's PRE no longer
    // keeps nextList * 4 from the test for the read after the wrap (the
    // original computes it again there, in the count test's delay slot). After
    // the wrap instead, the asm would start the join and reorg couldn't fill
    // that slot from it.
    OPAQUE(nextList);
    nextPoint = point + 1;
    if (nextPoint >= count) {
      nextPoint = 0;
      if (nextList) {
        nextPoint = gates->m_rejoin;
        nextList = 0;
      }
    }
  }
  nextDist = lists[nextList].m_gates[nextPoint].m_dist;
  dist = lists[list].m_gates[point].m_dist;
  if (nextDist < dist) {
    nextDist += m_lapLength;
  }
  {
    int span = nextDist - dist;

    frac = ((to - dist) << 12) / span;
  }
  LinePos(pos, list, point, lane, frac, 0);
  {
    int prevPoint = *pt;
    int prevList = *sec;

    prevPoint--;

    if (prevPoint < 0 && !prevList) {
      prevPoint = m_lists[0].m_count - 1;
    }
    LinePos(&behind, prevList, prevPoint, lane, frac, 0);
  }
  list = nextList;
  point = nextPoint;
  NextPoint(&list, &point);
  LinePos(dir, list, point, lane, frac, 0);
  *dir -= behind;
  dir->Normalize();
}

/* A position on the track: between point pt of section sec and the next
 * one (frac in 4.12), across in lane by its interpolated width along the
 * line's normal on the ground; that normal in dir if asked. The width is
 * set twice (`offset = offset1 << 9;` among the first heading's statements,
 * `offset -= offset0 << 9;` after across.vy's): set once, the shift was tied to
 * the byte's $a1 (group D51). */
void Track::LinePos(Vector3 *out, int sec, int pt, int lane, int frac,
                    Vector3 *dir) {
  TrackGateList *gates;
  TrackGateList *nextGates;
  int nextSec = sec;
  int nextPt = pt;
  int offset0, offset1, offset;
  Vector3 across, heading, start;

  NextPoint(&nextSec, &nextPt);
  gates = (TrackGateList *)(sec * (int)sizeof(TrackGateList) + (int)m_lists);
  offset0 = gates->m_lines[lane][pt].m_offset;
  nextGates =
      (TrackGateList *)(nextSec * (int)sizeof(TrackGateList) + (int)m_lists);
  offset1 = nextGates->m_lines[lane][nextPt].m_offset;
  offset = offset1 << 9;
  across.vx = rcossin_tbl[gates->m_gates[pt].m_heading & 0xFFF][1];
  across.vy = 0;
  offset -= offset0 << 9;
  across.vz = rcossin_tbl[gates->m_gates[pt].m_heading & 0xFFF][0];
  heading.vx = rcossin_tbl[nextGates->m_gates[nextPt].m_heading & 0xFFF][1];
  heading.vy = 0;
  heading.vz = rcossin_tbl[nextGates->m_gates[nextPt].m_heading & 0xFFF][0];
  offset *= frac;
  offset >>= 12;
  offset += offset0 << 9;
  heading -= across;
  heading *= frac;
  heading >>= 12;
  heading += across;
  heading.Normalize();
  across.vx = heading.vz;
  across.vz = -heading.vx;
  if (dir) {
    dir->Copy(across);
  }
  across *= offset;
  across >>= 12;
  start = m_lists[sec].m_gates[pt].m_pos;
  out->Set(m_lists[nextSec].m_gates[nextPt].m_pos);
  *out -= start;
  *out *= frac;
  *out >>= 12;
  *out += start;
  *out += across;
}

/* The highest kind index along an entry's chain, of the entries of kind 2. */
void Track::GroupBehind(RaceEntry *e) {
  RaceEntry *behind;

  m_groupBehind = 0;
  for (behind = e->m_bike->m_racePos.m_behind; behind;
       behind = behind->m_bike->m_racePos.m_behind) {
    int kind = behind->m_bits.m_kind;

    if (kind == RaceEntry::KIND_AI &&
        m_groupBehind < ((MotoAi *)behind->m_bike)->m_group) {
      m_groupBehind = ((MotoAi *)behind->m_bike)->m_group;
    }
  }
}

/* Links the racing entries into a ring by distance; returns the one
 * behind the biggest gap. */
RaceEntry *Track::LinkRing(CModuleMr3 *module) {
  RaceEntry *list[RACE_MAX_ENTRIES];
  RaceEntry *entry;
  int count = 0;
  int k;
  int i;
  int j;
  int last;

  entry = module->m_race->m_entries;
  for (k = 0; k < RACE_MAX_ENTRIES; k++, entry++) {
    int racing = entry->m_bits.m_racing;

    if (racing) {
      list[count++] = entry;
    }
  }
  last = count - 1;
  for (j = last; j > 0; j--) {
    RacePos *nextPos = &list[0]->m_bike->m_racePos;

    for (i = 0; i < j; i++) {
      RacePos *pos = nextPos;

      nextPos = &list[i + 1]->m_bike->m_racePos;
      if (pos->m_dist > nextPos->m_dist) {
        RaceEntry *swap = list[i];

        list[i] = list[i + 1];
        list[i + 1] = swap;
        nextPos = pos;
      }
    }
  }
  for (j = 1; j < last; j++) {
    MotoBase *bike = list[j]->m_bike;

    bike->m_racePos.m_next = list[j + 1];
    bike->m_racePos.m_prev = list[j - 1];
  }
  if (count >= 2) {
    int gap;
    int best;
    int now;

    MotoBase *lastBike = list[last]->m_bike;
    MotoBase *firstBike = list[0]->m_bike;

    lastBike->m_racePos.m_next = list[0];
    lastBike->m_racePos.m_prev = list[count - 2];
    firstBike->m_racePos.m_prev = list[last];
    firstBike->m_racePos.m_next = list[1];
    gap = abs(Gap(&list[last]->m_bike->m_racePos, &list[0]->m_bike->m_racePos));
    best = 0;
    i = last;
    for (j = 0; j < count; j++) {
      int pairGap =
          abs(Gap(&list[i]->m_bike->m_racePos, &list[j]->m_bike->m_racePos));

      if (gap < pairGap) {
        gap = pairGap;
        best = j;
      }
      i = j;
    }
    now = gTimer.m_gameTime;
    for (j = 0; j < count; j++) {
      MotoBase *bike = list[j]->m_bike;

      RaceEntry *lastPrev = bike->m_racePos.m_lastPrev;
      RaceEntry *next = bike->m_racePos.m_next;

      if (lastPrev && lastPrev == next &&
          now - list[j]->m_neighbourTime > SECONDS(10)) {
        list[j]->m_neighbourTime = now;
        list[j]->m_neighbourTurnPositive = 0;
      }
      list[j]->m_bike->m_racePos.m_lastPrev = list[j]->m_bike->m_racePos.m_prev;
    }
    return list[best];
  }
  if (count) {
    MotoBase *bike = list[0]->m_bike;

    bike->m_racePos.m_next = 0;
    bike->m_racePos.m_prev = 0;
  }
  return 0;
}

/* Sorts each kind's entries, furthest first, and gives them their places. */
void Track::RankGroups() {
  int k;

  for (k = 0; k < m_groupCount; k++) {
    int size = m_groupSize[k];
    int i;
    int j;

    for (j = size - 1; j > 0; j--) {
      for (i = 0; i < j; i++) {
        MotoAi *first = m_groups[k][i];
        MotoAi *second = m_groups[k][j];

        if (first->m_racePos.m_place < second->m_racePos.m_place) {
          m_groups[k][i] = second;
          m_groups[k][j] = first;
        }
      }
    }
    for (j = 0; j < size; j++) {
      m_groups[k][j]->m_racePos.m_groupRank = j;
    }
  }
}

/* How far b is ahead of a, within half a lap either way. */
int Track::Gap(RacePos *a, RacePos *b) {
  int gap = b->m_dist - a->m_dist;
  int half = m_lapLength >> 1;

  while (gap > half) {
    gap -= m_lapLength;
  }
  while (gap < -half) {
    gap += m_lapLength;
  }
  return gap;
}

void RacePos::Unset() {
  RacePos *self = this;
  self->m_n1.Set(RACE_POS_UNSET, RACE_POS_UNSET, RACE_POS_UNSET);
  self->m_n1Offset = RACE_POS_UNSET;
  self->m_s1 = RACE_POS_UNSET;
  self->m_frac = RACE_POS_UNSET;
  self->m_n2.Set(RACE_POS_UNSET, RACE_POS_UNSET, RACE_POS_UNSET);
  self->m_n2Offset = RACE_POS_UNSET;
  self->m_s2 = RACE_POS_UNSET;
  self->m_sec1 = RACE_POS_UNSET;
  self->m_pt1 = RACE_POS_UNSET;
  self->m_sec2 = RACE_POS_UNSET;
  self->m_pt2 = RACE_POS_UNSET;
  self->m_next = 0;
  self->m_prev = 0;
  self->m_lastPrev = 0;
  self->m_ahead = 0;
  self->m_behind = 0;
  self->m_placed = 0;
  self->m_lastDist = 0;
  self->m_dist = 0;
  self->m_unused58 = 0;
  self->m_lastPrev = 0;
  self->m_lane = 0;
  self->m_ahead = 0;
  self->m_behind = 0;
  self->m_groupRank = 0;
  self->m_place = 0;
}

Frustum::Frustum() {
  m_gridDepth = m_gridWidth = -1;
  m_pointMarks = 0;
  m_cellMarks = 0;
  m_pointCount = 0;
  m_cellCount = 0;
  m_planes = 0;
  m_far = 100 * ONE;
  m_rows = 0;
  m_lens = 0;
}

Frustum::~Frustum() { Free(); }

/* The frustum set on a camera's lens: its far and near distances and field of
 * view written into it. */
void Frustum::SetLens(CameraLens *lens) {
  m_lens = lens;
  if (lens) {
    lens->m_baseFov = m_baseHalfFov * 2;
    m_lens->m_fov = m_halfFov * 2;
    m_lens->m_far = m_far > ONE ? m_far >> 12 : m_far;
    m_lens->m_near = m_nearMinusEye + m_eyeHalfWidth > ONE
                         ? (m_nearMinusEye + m_eyeHalfWidth) >> 12
                         : m_nearMinusEye + m_eyeHalfWidth;
  }
}

/* A frustum's view set up: its distance farDist (eased by the screen's size and
 * kept within the frustum's range), its angle halfFov, its frame and the
 * planes' values from them. */
void Frustum::SetView(int farDist, int halfFov, int otLength, int modelKind) {
  Vector3 apex;
  int unusedPair[2] UNUSED; // never used, but it has its 8 bytes in the frame,
                            // as in the original
  int viewFar = farDist;
  int curFar;

  if (gRace && !gRace->m_fixedFar) {
    u32 load = gWorldViews[1].m_load;
    int farMax;

    if (load < gWorldViews[0].m_load) {
      load = gWorldViews[0].m_load;
    }
    if (load == WORLD_VIEW_LOAD_ALL) {
      load = 0x80;
    } else if (load) {
      int scale = 0x10000 / (int)load;

      if (scale < 0x40) {
        load = 0x40;
      } else if (scale <= 0x200) {
        load = scale;
      } else {
        load = 0x200;
      }
    } else {
      load = 0x100;
    }
    viewFar = (farDist + MulDiv64(farDist, load, 0x100)) / 2;
    viewFar =
        CLAMP(viewFar, ((m_closeDist + m_eyeHalfWidth * 3) << 12) + 20 * ONE,
              m_farMax + m_farMax / 2);
    farMax = m_farMax;
    if (gRace->m_replaying) {
      viewFar = CLAMP(viewFar, farMax / 2, farMax + farMax / 2);
    } else if (gRace->m_race->m_mode == Race::MODE_RACE_2P) {
      if (!gGameState.m_settings.m_splitMode) {
        viewFar = CLAMP(viewFar, farMax / 3, farMax * 3 / 4);
      } else {
        // The same clamp as below, written another way: the
        // original has two copies of its first half
        int clamped;

        if (viewFar >= farMax / 2) {
          if ((farMax * 2) >> 1 < viewFar) {
            clamped = (farMax * 2) >> 1;
          } else {
            clamped = viewFar;
          }
        } else {
          clamped = farMax / 2;
        }
        viewFar = clamped;
      }
    } else {
      int clamped;

      if (viewFar < farMax / 2) {
        clamped = farMax / 2;
      } else if ((farMax * 2) >> 1 < viewFar) {
        clamped = (farMax * 2) >> 1;
      } else {
        clamped = viewFar;
      }
      viewFar = clamped;
    }
  }
  if (m_halfFov == halfFov && viewFar == m_far) {
    return;
  }
  m_halfFov = halfFov;
  if (m_far != viewFar) {
    m_far = viewFar;
    if (gFarScaledObjects) {
      gFarScaledObjects->ScaleModels(gModels, viewFar >> 12, otLength,
                                     modelKind);
    }
  }
  curFar = m_far;
  m_nearMinusEye = curFar * m_baseNear / m_farMax - m_eyeHalfWidth;
  m_apexDist = (m_eyeHalfWidth << 13) / rcossin_tbl[m_halfFov & 0xFFF][0];
  apex.Set(0, 0, -m_apexDist << 12);
  m_farHalfWidth = MULSHIFT(m_far, (int)gTanTable[halfFov & 0xFFF], 12);
  m_midHalfWidth = MULSHIFT(curFar / 2, (int)gTanTable[halfFov & 0xFFF], 12);
  m_closeHalfWidth =
      MULSHIFT(m_closeDist << 12, (int)gTanTable[halfFov & 0xFFF], 12);
  m_distScale = (gTanTable[halfFov & 0xFFF] << 8) /
                gTanTable[m_baseHalfFov & 0xFFF] * m_farMax / viewFar;
  m_frameNormals[Frustum::PLANE_LEFT].Set(
      -rcossin_tbl[m_halfFov & 0xFFF][1] << 14, 0,
      -rcossin_tbl[m_halfFov & 0xFFF][0] << 14);
  m_frameNormals[Frustum::PLANE_FRONT].Set(0, 0, -0x4000000);
  m_frameNormals[Frustum::PLANE_RIGHT].Set(
      rcossin_tbl[m_halfFov & 0xFFF][1] << 14, 0,
      -rcossin_tbl[m_halfFov & 0xFFF][0] << 14);
  if (m_lens) {
    if (!gRace || !gWidescreen) {
      m_lens->m_aspectScale = ONE;
    } else {
      m_lens->m_aspectScale = FIXED(4.0 / 3); // widescreen
    }
    SetLens(m_lens);
  }
}

/* The old chunk_06's head, from Frustum::Setup to the file's static
 * initializer and finalizer (its tail is the particles' file, chunk_07).
 * (docs/matching/issue-7-langimg- chunk06.md) */

// A span of a triangle for Frustum::ScanSpan: its height and first row, which
// half, and the frustum's values it needs
struct TriSpan {
  int m_h;
  int m_unused04[4]; // never set or read (its place keeps m_z at 0x14, as the
                     // original's frame)
  int m_z;
  int m_up;
  int m_nx;
  int m_nz;
  int m_d;
  int m_k;
  int m_apexDist;
  int m_cx;
  int m_cz;
  int m_closeDist;
  int m_nearMinusEye;
  int m_far;
  int m_count;
};

/* A frustum set up: its ranges and arrays, three planes on its own normals,
 * its frame from the angle m_halfFov. */
void Frustum::Setup(int pointCount, int cellCount, int farMax, int nearDist,
                    int closeDist, int halfFovDegrees, int eyeHalfWidth,
                    WorldRow **rows, int gridWidth, int gridDepth) {
  Plane *planes, *plane;
  int i, j;

  m_farMax = farMax << 12;
  m_eyeHalfWidth = eyeHalfWidth;
  m_closeDist = closeDist;
  m_baseCloseDist = closeDist;
  m_nearMinusEye = nearDist - eyeHalfWidth;
  m_baseNear = nearDist;
  m_baseHalfFov = DEGREES(halfFovDegrees);
  SetView(farMax << 12, m_baseHalfFov, 0x800, 0);
  m_baseFarHalfWidth = m_farHalfWidth;
  Free();
  m_pointCount = pointCount;
  m_cellCount = cellCount;
  if (pointCount) {
    m_pointMarks = new int[pointCount];
  }
  if (m_cellCount) {
    m_cellMarks = new int[m_cellCount];
  }
  m_rows = rows;
  m_gridWidth = gridWidth;
  m_gridDepth = gridDepth;
  ClearCells();
  plane = planes = new Plane[FRUSTUM_PLANE_COUNT];
  i = FRUSTUM_PLANE_COUNT - 1;
  do {
    plane->Init();
    plane++;
  } while (--i != -1);
  m_planes = planes;
  for (j = 0; j < FRUSTUM_PLANE_COUNT; j++) {
    m_planes[j].m_n = &m_normals[j];
  }
  m_frameNormals[Frustum::PLANE_LEFT].Set(
      -rcossin_tbl[m_halfFov & 0xFFF][1] << 14, 0,
      -rcossin_tbl[m_halfFov & 0xFFF][0] << 14);
  m_frameNormals[Frustum::PLANE_FRONT].Set(0, 0, -0x4000000);
  m_frameNormals[Frustum::PLANE_RIGHT].Set(
      rcossin_tbl[m_halfFov & 0xFFF][1] << 14, 0,
      -rcossin_tbl[m_halfFov & 0xFFF][0] << 14);
  m_framePoints[Frustum::PLANE_LEFT].Set(0, 0, 0);
  m_framePoints[Frustum::PLANE_FRONT].Set(0, 0, 0);
  m_framePoints[Frustum::PLANE_RIGHT].Set(0, 0, 0);
}

/* The frustum's arrays freed. */
void Frustum::Free() {
  if (m_pointMarks) {
    delete[] m_pointMarks;
    m_pointMarks = 0;
  }
  if (m_cellMarks) {
    delete[] m_cellMarks;
    m_cellMarks = 0;
  }
  if (m_planes) {
    delete[] m_planes;
    m_planes = 0;
  }
}

void Frustum::ClearCells() {
  if (m_pointCount) {
    memset(m_pointMarks, 0, m_pointCount * sizeof(*m_pointMarks));
  }
}

/* The frustum placed by a matrix: its side axes from its slot's angle, its
 * planes' normals and distances, and its outline's ten points, each
 * rotated, then moved by the translation. */
void Frustum::Transform(Matrix *view) {
  Vector3 planePoint;
  Vector3 midLeft, midRight, farLeft, farRight, backLeft, backRight, closeLeft,
      closeRight, apex, front;
  volatile int unusedWord UNUSED; // never used: its 4 bytes come before the
                                  // spill slot, as in the original
  Plane *plane;
  int i;
  int backDist, halfWidth;

  if (m_lens) {
    int halfVFov = (m_lens->m_vFov / 2) & 0xFFF;

    m_frameNormals[Frustum::PLANE_TOP].Set(0, -rcossin_tbl[halfVFov][1] << 14,
                                           -rcossin_tbl[halfVFov][0] << 14);
    m_frameNormals[Frustum::PLANE_BOTTOM].Set(0, rcossin_tbl[halfVFov][1] << 14,
                                              -rcossin_tbl[halfVFov][0] << 14);
  }
  GTE_SET_RT_V(view);
  plane = m_planes;
  for (i = 0; i < FRUSTUM_PLANE_COUNT; i++, plane++) {
    Vector3 *pointRef = &planePoint;

    m_frameNormals[i].RotateGte(plane->m_n);
    m_framePoints[i].RotateGte(pointRef);
    *pointRef += *((Vector3 *)view->t);
    plane->m_d = -(MULSHIFT(plane->m_n->vx, planePoint.vx, 26) +
                   MULSHIFT(plane->m_n->vy, planePoint.vy, 26) +
                   MULSHIFT(plane->m_n->vz, planePoint.vz, 26));
  }
  m_apexDist = (m_eyeHalfWidth << 13) / rcossin_tbl[m_halfFov & 0xFFF][0];
  apex.Set(0, 0, -m_apexDist << 12);
  backDist = halfWidth = m_eyeHalfWidth * ONE;
  if (gRace && !(gRace->m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
      gGameState.m_track != 0x10 && gGameState.m_track != 8) {
    backDist = halfWidth + (halfWidth >> 1);
  }
  farLeft.vy = farRight.vy = midRight.vy = midLeft.vy = 0;
  backLeft.vx = -halfWidth;
  backRight.vx = halfWidth;
  backLeft.vy = backRight.vy = 0;
  backLeft.vz = backRight.vz = -backDist;
  front.vx = front.vy = 0;
  front.vz = halfWidth;
  midRight.vx = m_midHalfWidth + halfWidth;
  midLeft.vx = -midRight.vx;
  midRight.vz = midLeft.vz = m_far / 2;
  farLeft.vx = -m_midHalfWidth / 2 - halfWidth;
  farRight.vx = -farLeft.vx;
  farLeft.vz = farRight.vz = m_far;
  closeRight.vx = m_closeHalfWidth + halfWidth / 4 * 5;
  closeLeft.vx = -closeRight.vx;
  closeRight.vy = closeLeft.vy = 0;
  closeRight.vz = closeLeft.vz = m_closeDist * 3 << 10;
  apex.RotateGte(&m_apex);
  m_apex += *((Vector3 *)view->t);
  midLeft.RotateGte(&m_outline[Frustum::OUTLINE_MID_LEFT]);
  m_outline[Frustum::OUTLINE_MID_LEFT] += *((Vector3 *)view->t);
  midRight.RotateGte(&m_outline[Frustum::OUTLINE_MID_RIGHT]);
  m_outline[Frustum::OUTLINE_MID_RIGHT] += *((Vector3 *)view->t);
  farLeft.RotateGte(&m_outline[Frustum::OUTLINE_FAR_LEFT]);
  m_outline[Frustum::OUTLINE_FAR_LEFT] += *((Vector3 *)view->t);
  farRight.RotateGte(&m_outline[Frustum::OUTLINE_FAR_RIGHT]);
  m_outline[Frustum::OUTLINE_FAR_RIGHT] += *((Vector3 *)view->t);
  backLeft.RotateGte(&m_outline[Frustum::OUTLINE_BACK_LEFT]);
  m_outline[Frustum::OUTLINE_BACK_LEFT] += *((Vector3 *)view->t);
  backRight.RotateGte(&m_outline[Frustum::OUTLINE_BACK_RIGHT]);
  m_outline[Frustum::OUTLINE_BACK_RIGHT] += *((Vector3 *)view->t);
  front.RotateGte(&m_outline[Frustum::OUTLINE_FRONT]);
  m_outline[Frustum::OUTLINE_FRONT] += *((Vector3 *)view->t);
  closeLeft.RotateGte(&m_outline[Frustum::OUTLINE_CLOSE_LEFT]);
  m_outline[Frustum::OUTLINE_CLOSE_LEFT] += *((Vector3 *)view->t);
  closeRight.RotateGte(&m_outline[Frustum::OUTLINE_CLOSE_RIGHT]);
  m_outline[Frustum::OUTLINE_CLOSE_RIGHT] += *((Vector3 *)view->t);
}

/* Whether v is inside the frustum's three planes; its depth past the
 * second. */
int Frustum::Contains(Vector3 *pos, int margin, int maxDepth, int *depth) {
  int inside = 1;
  int i;

  for (i = 0; i < FRUSTUM_PLANE_COUNT; i++) {
    int dist = m_planes[i].Dist(pos);

    if (margin < dist) {
      inside = 0;
      break;
    }
    if (i == Frustum::PLANE_FRONT) {
      *depth = -dist;
      if (maxDepth < -dist) {
        inside = 0;
        break;
      }
    }
  }
  return inside;
}

/* The frustum's distance (or its own), and its planes' normals as the
 * light matrix. */
void Frustum::CullBegin(int dist) {
  Matrix light;

  m_culling = 1;
  m_cullDist = dist ? dist >> 8 : m_far >> 8;
  light.m[0][0] = m_planes[0].m_n->vx >> 14;
  light.m[0][1] = m_planes[0].m_n->vy >> 14;
  light.m[0][2] = m_planes[0].m_n->vz >> 14;
  light.m[1][0] = m_planes[1].m_n->vx >> 14;
  light.m[1][1] = m_planes[1].m_n->vy >> 14;
  light.m[1][2] = m_planes[1].m_n->vz >> 14;
  light.m[2][0] = m_planes[2].m_n->vx >> 14;
  light.m[2][1] = m_planes[2].m_n->vy >> 14;
  light.m[2][2] = m_planes[2].m_n->vz >> 14;
  GTE_SET_LIGHT_M(&light);
}

void Frustum::CullEnd() { m_culling = 0; }

/* Whether a sphere is in front of the camera, in the light matrix's
 * frame. */
int Frustum::SphereVisible(Vector3 *pos, int radius) {
  int x = pos->vx;
  int y = pos->vy;
  int z = pos->vz;
  int visible;

  x -= gCamera->m_pos.vx;
  y -= gCamera->m_pos.vy;
  z -= gCamera->m_pos.vz;
  x >>= 8;
  y >>= 8;
  z >>= 8;
  GTE_SET_IR(x, y, z);
  GTE_MVMVA_LIR();
  GTE_GET_MAC(x, y, z);
  radius >>= 8;
  visible = x < radius && y < radius && z < radius;
  if (m_cullDist >= 0) {
    int inRange = 0;

    if (visible) {
      inRange = -y < m_cullDist + radius;
    }
    visible = inRange;
  }
  return visible;
}

/* Frustum::SphereVisible for count spheres, stride bytes apart. */
void Frustum::SpheresVisible(Sphere *spheres, int count, u8 *out, int stride) {
  for (; count; count--) {
    *out++ = SphereVisible(&spheres->m_pos, spheres->m_radius);
    spheres = (Sphere *)((u8 *)spheres + stride);
  }
}

/* The frustum's outline as six triangles on the ground, scaled down by
 * m_eyeHalfWidth, handed to Frustum::ScanTriangles with the other arguments. */
void Frustum::ScanGround(WorldCell **listA, WorldCell **listB,
                         WorldCell **listC, int *countA, int *countB,
                         int *countC) {
  Vector3 tris[6][3];
  int i = 18;

  while (i--) {
  }
  tris[0][0].vx = m_outline[Frustum::OUTLINE_BACK_LEFT].vx / m_eyeHalfWidth;
  tris[0][0].vz = m_outline[Frustum::OUTLINE_BACK_LEFT].vz / m_eyeHalfWidth;
  tris[0][1].vx = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vx / m_eyeHalfWidth;
  tris[0][1].vz = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vz / m_eyeHalfWidth;
  tris[0][2].vx = m_outline[Frustum::OUTLINE_BACK_RIGHT].vx / m_eyeHalfWidth;
  tris[0][2].vz = m_outline[Frustum::OUTLINE_BACK_RIGHT].vz / m_eyeHalfWidth;
  tris[1][0].vx = m_outline[Frustum::OUTLINE_BACK_LEFT].vx / m_eyeHalfWidth;
  tris[1][0].vz = m_outline[Frustum::OUTLINE_BACK_LEFT].vz / m_eyeHalfWidth;
  tris[1][1].vx = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vx / m_eyeHalfWidth;
  tris[1][1].vz = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vz / m_eyeHalfWidth;
  tris[1][2].vx = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vx / m_eyeHalfWidth;
  tris[1][2].vz = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vz / m_eyeHalfWidth;
  tris[2][0].vx = m_outline[Frustum::OUTLINE_MID_RIGHT].vx / m_eyeHalfWidth;
  tris[2][0].vz = m_outline[Frustum::OUTLINE_MID_RIGHT].vz / m_eyeHalfWidth;
  tris[2][1].vx = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vx / m_eyeHalfWidth;
  tris[2][1].vz = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vz / m_eyeHalfWidth;
  tris[2][2].vx = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vx / m_eyeHalfWidth;
  tris[2][2].vz = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vz / m_eyeHalfWidth;
  tris[3][0].vx = m_outline[Frustum::OUTLINE_MID_RIGHT].vx / m_eyeHalfWidth;
  tris[3][0].vz = m_outline[Frustum::OUTLINE_MID_RIGHT].vz / m_eyeHalfWidth;
  tris[3][1].vx = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vx / m_eyeHalfWidth;
  tris[3][1].vz = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vz / m_eyeHalfWidth;
  tris[3][2].vx = m_outline[Frustum::OUTLINE_MID_LEFT].vx / m_eyeHalfWidth;
  tris[3][2].vz = m_outline[Frustum::OUTLINE_MID_LEFT].vz / m_eyeHalfWidth;
  tris[4][0].vx = m_outline[Frustum::OUTLINE_MID_RIGHT].vx / m_eyeHalfWidth;
  tris[4][0].vz = m_outline[Frustum::OUTLINE_MID_RIGHT].vz / m_eyeHalfWidth;
  tris[4][1].vx = m_outline[Frustum::OUTLINE_MID_LEFT].vx / m_eyeHalfWidth;
  tris[4][1].vz = m_outline[Frustum::OUTLINE_MID_LEFT].vz / m_eyeHalfWidth;
  tris[4][2].vx = m_outline[Frustum::OUTLINE_FAR_LEFT].vx / m_eyeHalfWidth;
  tris[4][2].vz = m_outline[Frustum::OUTLINE_FAR_LEFT].vz / m_eyeHalfWidth;
  tris[5][0].vx = m_outline[Frustum::OUTLINE_MID_RIGHT].vx / m_eyeHalfWidth;
  tris[5][0].vz = m_outline[Frustum::OUTLINE_MID_RIGHT].vz / m_eyeHalfWidth;
  tris[5][1].vx = m_outline[Frustum::OUTLINE_FAR_LEFT].vx / m_eyeHalfWidth;
  tris[5][1].vz = m_outline[Frustum::OUTLINE_FAR_LEFT].vz / m_eyeHalfWidth;
  tris[5][2].vx = m_outline[Frustum::OUTLINE_FAR_RIGHT].vx / m_eyeHalfWidth;
  tris[5][2].vz = m_outline[Frustum::OUTLINE_FAR_RIGHT].vz / m_eyeHalfWidth;
  ScanTriangles(listA, listB, listC, countA, countB, countC, &tris[0][0], 6);
}

/* zmax declared before the vertices, the cut's z0 - zmax in its own local
 * and the far half's cut its own local (cut) too
 * (docs/matching/issue-7-langimg-chunk06.md). The second half's edge start
 * (xb = x1) is set before its z: that order gives z0, z1 and z2 the
 * original's $s3, $s4 and $s2 (#1617). */
/* The frustum's ground triangles walked: each one's vertices turned so the
 * first is the farthest (z), cut at the frustum's last row, its two halves
 * handed to Frustum::ScanSpan with their edges' slopes (16.12, x per z); what
 * that adds to the frustum's lists (m_listA to m_listC) is counted into
 * *countA, *countB and *countC, and their sum returned. */
int Frustum::ScanTriangles(WorldCell **listA, WorldCell **listB,
                           WorldCell **listC, int *countA, int *countB,
                           int *countC, Vector3 *tris, int triCount) {
  TriSpan span;
  int xa, xb;
  int zmax;
  int x0, z0, x1, z1, x2, z2;
  int slopeA, slopeB;
  int height, z;
  WorldCell **startA, **startB, **startC;
  int total;

  m_listA = listA;
  m_listB = listB;
  m_listC = listC;
  zmax = (m_gridDepth - 1) << 12;
  *countA = 0;
  *countB = 0;
  *countC = 0;
  span.m_nx = m_planes[1].m_n->vx >> 14;
  span.m_nz = m_planes[1].m_n->vz >> 14;
  span.m_d = m_planes[1].m_d;
  span.m_k = m_eyeHalfWidth * span.m_nx;
  span.m_apexDist = m_apexDist;
  span.m_cx = m_apex.vx;
  span.m_cz = m_apex.vz;
  span.m_closeDist = m_closeDist;
  span.m_nearMinusEye = m_nearMinusEye;
  span.m_far = m_far >> 12;
  span.m_count = 2;
  do {
    x0 = tris->vx;
    z0 = tris->vz;
    tris++;
    x1 = tris->vx;
    z1 = tris->vz;
    tris++;
    x2 = tris->vx;
    z2 = tris->vz;
    tris++;
    startA = m_listA;
    startB = m_listB;
    startC = m_listC;
    while (z0 < z1 || z0 < z2) {
      int swapX = x0;
      int swapZ = z0;

      x0 = x1;
      x1 = x2;
      x2 = swapX;
      z0 = z1;
      z1 = z2;
      z2 = swapZ;
    }
    if (z1 >= z2) {
      if (z2 < z0 && zmax >= z2) {
        slopeA = ((x2 - x0) << 6) / (z2 - z0) << 6;
        xa = x0;
        height = z1 - z0;
        if (height < 0 && zmax >= z1) {
          if (height >= -0xFFF) {
            slopeB = 0;
          } else {
            slopeB = ((x1 - x0) << 6) / height << 6;
          }
          z = z0;
          xb = x0;
          if (zmax < z) {
            z = zmax - z;
            if (height < -0x1000) {
              xa += MULSHIFT(slopeA, z, 12);
              xb += MULSHIFT(slopeB, z, 12);
            }
            height -= z;
            z = zmax;
          }
          if (z1 < 0) {
            height -= z1;
          }
          span.m_h = height;
          span.m_z = z;
          span.m_up = 1;
          ScanSpan(&xa, slopeA, &xb, slopeB, &span);
        }
        height = z2 - z1;
        if (height < 0) {
          if (height >= -0xFFF) {
            slopeB = 0;
          } else {
            slopeB = ((x2 - x1) << 6) / height << 6;
          }
          xb = x1;
          z = z1;
          if (zmax < z) {
            z = zmax - z;
            int cutA = zmax - z0;

            if (height < -0x1000) {
              xa = x0 + MULSHIFT(slopeA, cutA, 12);
            }
            xb = x1 + MULSHIFT(slopeB, z, 12);
            height -= z;
            z = zmax;
          }
          if (z2 < 0) {
            height -= z2;
          }
          span.m_h = height;
          span.m_z = z;
          span.m_up = 0;
          ScanSpan(&xa, slopeA, &xb, slopeB, &span);
        }
      }
    } else if (z1 < z0 && zmax >= z1) {
      slopeB = ((x1 - x0) << 6) / (z1 - z0) << 6;
      height = z2 - z0;
      xb = x0;
      if (height < 0 && zmax >= z2) {
        if (height >= -0x7FF) {
          slopeA = 0;
        } else {
          slopeA = ((x2 - x0) << 6) / height << 6;
        }
        z = z0;
        xa = x0;
        if (zmax < z) {
          int cut = zmax - z;

          if (height < -0x800) {
            xa += MULSHIFT(slopeA, cut, 12);
            xb += MULSHIFT(slopeB, cut, 12);
          }
          height -= cut;
          z = zmax;
        }
        if (z2 < 0) {
          height -= z2;
        }
        span.m_h = height;
        span.m_z = z;
        span.m_up = 1;
        ScanSpan(&xa, slopeA, &xb, slopeB, &span);
      }
      height = z1 - z2;
      if (height < 0) {
        if (height >= -0x7FF) {
          slopeA = 0;
        } else {
          slopeA = ((x1 - x2) << 6) / height << 6;
        }
        z = z2;
        xa = x2;
        if (zmax < z) {
          int cutA = z0 - zmax;

          z -= zmax;
          if (height < -0x800) {
            xa = x2 - MULSHIFT(slopeA, z, 12);
            xb = x0 - MULSHIFT(slopeB, cutA, 12);
          }
          height -= z;
          z = zmax;
        }
        if (z1 < 0) {
          height -= z1;
        }
        span.m_h = height;
        span.m_z = z;
        span.m_up = 0;
        ScanSpan(&xa, slopeA, &xb, slopeB, &span);
      }
    }
    *countA += m_listA - startA;
    *countB += m_listB - startB;
    *countC += m_listC - startC;
    total = *countA + *countB + *countC;
    if (span.m_count) {
      span.m_count--;
    }
  } while (--triCount);
  return total;
}

/* The walk is written with gotos in the original's block order; the
 * walk's cell index is its own int after the cursor (so m_listC, the
 * second half-slope and the width take 0x34 to 0x3C). */
/* A triangle half's rows walked (Frustum::ScanTriangles): each row's span of
 * columns, xa to xb widened by half a slope each way and clipped to the
 * frustum's width, looked up in the row's run-length table (runs of cells,
 * gaps negative), and each cell in it not flagged yet (m_count's bit 15)
 * flagged and listed at m_listA (span->m_count set) or m_listB. xa and xb
 * are stepped by their slopes a row at a time, the last step a fraction when
 * the half ends mid-row (span->m_up). */

// Where a walk of a row's runs is
// (the row's fields copied at a WorldRow's offsets, m_n, m_base and m_runs,
// the walk's in the row's unused bytes)
struct RunCursor {
  u8 m_unused00; // never set or read (WorldRow's m_pad00)
  u8 m_n;
  u8 m_i;
  u8 m_left;
  u8 m_unused04; // never set or read
  s8 m_run;
  u16 m_base;
  s8 *m_runs;
  s8 *m_p;
};

void Frustum::ScanSpan(int *pxa, int slopeA, int *pxb, int slopeB,
                       TriSpan *span) {
  u8 buf[0x20];
  RunCursor cursor;
  int cellIndex;
  int xa, xb;
  int halfA, halfB;
  int width;
  WorldCell **listA, **listB;
  WorldCell **listC;
  WorldCell *cells;

  halfA = slopeA / 2;
  xa = *pxa;
  xb = *pxb;
  listA = m_listA;
  listB = m_listB;
  width = m_gridWidth << 12;
  cells = gRace->m_world->m_cells;
  cursor.m_runs = (s8 *)buf;
  listC = m_listC;
  if (halfA <= -0x2000 || halfA >= 0x2000) {
    halfA = 0;
  }
  halfB = slopeB / 2;
  if (halfB <= -0x2000 || halfB >= 0x2000) {
    halfB = 0;
  }
  if (span->m_h < 0) {
    do {
      if (span->m_z / ONE >= 0) {
        int x0 = xa;
        int x1;

        if (halfA != 0) {
          // Each widened pinned to the original's $a1: as pseudos they outrank
          // span->m_z
          // (loaded for the test above, kept for the row) for $v1
          register int widened asm("$5") = xa - halfA;

          if (widened < xa) {
            x0 = widened;
          }
        }
        if (x0 < width) {
          if (x0 < 0) {
            x0 = 0;
          }
          x1 = xb;
          if (halfB != 0) {
            register int widened asm("$5") = xb - halfB;

            if (xb < widened) {
              x1 = widened;
            }
          }
          x1 += ONE;
          if (x1 >= 0) {
            WorldRow **row;
            int count;
            WorldCell *cell;

            if (x1 >= width) {
              x1 = width;
            }
            // The row first, as the original, and in row itself: a pseudo of
            // its own outranks the columns' quotients' temporaries (and takes
            // $v0); in rp it gets the original's $a1 after them, and the index
            // is added first (addu $a1, $v0, $v1)
            row = (WorldRow **)(span->m_z / ONE);
            x0 /= ONE;
            x1 /= ONE;
            row = (WorldRow **)((int)row * 4 + (int)m_rows);
            count = x1 - x0;
            if (*row != 0) {
              // skip set first (sched keeps the copy above the constants, as
              // the original), seen before left (their order there too)
              int skip = x0;
              int filled = 0;
              int offset = -0x100;
              int seen = 0;
              int left = 0;
              int i = 1;
              int runCount;
              int *indexOut = &cellIndex;
              s8 *runPtr;
              // run pinned to $a1: skip inherits x0's preference for $a1 (x0 is
              // copied from the pinned t), and global alloc keeps it from run,
              // which then takes $a2 (the original's p) and rotates the walk's
              // registers
              register int run asm("$5");
              int start;
              int cellOffset;
              u8 nextRun;

              start = skip;
              cursor.m_n = (*row)->m_n;
              cursor.m_base = (*row)->m_base;
              cursor.m_runs = (*row)->m_runs;
              cellIndex = 0;
              runPtr = cursor.m_runs;
              runCount = cursor.m_n;
              run = *runPtr++;
              if (run >= 0) {
                goto pos;
              }
              run = -run;
              if (skip >= run) {
                goto consume;
              }
              if (i == runCount) {
                goto done;
              }
            gap:
              *indexOut = cursor.m_base + filled;
              offset = start - seen - run;
              left = *runPtr - 1;
              goto done;
            pos:
              if (skip < run) {
                goto hit;
              }
              filled += run;
            consume:
              skip -= run;
              seen += run;
              if (i >= runCount) {
                goto done;
              }
              run = *runPtr++;
              i++;
              if (run >= 0) {
                goto pos;
              }
              run = -run;
              if (skip >= run) {
                goto consume;
              }
              if (i != runCount) {
                goto gap;
              }
            done:
              nextRun = *(u8 *)runPtr;
              cellOffset = offset;
              cursor.m_p = runPtr;
              cursor.m_i = i;
              cursor.m_left = left;
              cursor.m_run = nextRun;
              if (cellOffset >= 0) {
                cell = &cells[cellIndex];
                goto sel;
              }
              goto chk;
            hit:
              runPtr--;
              i--;
              {
                // $v1 for the difference: with run a hard register dying
                // here, local alloc would put it in $a1
                register int rest asm("$3") = run - skip;

                offset = rest - 1;
              }
              left = offset;
              *indexOut = cursor.m_base + filled + skip;
              goto done;
            chk:
              if (cellIndex != -1) {
                cell = &cells[cellIndex];
              } else {
                cell = 0;
              }
            sel:
              if (cellOffset >= 0) {
                if (count < -offset) {
                  count = 0;
                }
                goto ok;
              } else {
                cellOffset = -offset;
                if (count >= cellOffset) {
                  count -= cellOffset;
                  goto ok;
                }
              }
            }
            count = 0;
          ok:
            if (count > 0) {
              int skipLeft;
              s8 run;
              u8 i, runCount, left;
              s8 *runPtr;
              int toListA;

              {
                int cellX = cell->m_x << 12;
                int normalX = span->m_nx;
                int cellWord = *(int *)cell;
                int normalZ = span->m_nz;

                MULSHIFT(cellX, normalZ, 12);
                MULSHIFT((cellWord >> 16) << 12, normalX, 12);
              }
              skipLeft = -1;
              run = cursor.m_run;
              i = cursor.m_i;
              runCount = cursor.m_n;
              left = cursor.m_left;
              runPtr = cursor.m_p;
              toListA = span->m_count;
              while (count > 0) {
                short marks = cell->m_count;
                int step;

                if (!(marks & WORLD_CELL_FLAG_VISITED)) {
                  if (toListA) {
                    *listA++ = cell;
                  } else {
                    *listB++ = cell;
                  }
                  cell->m_count = marks | WORLD_CELL_FLAG_VISITED;
                }
                if (skipLeft <= 0) {
                  if (left != 0 && run > 0) {
                    step = left = left - 1;
                  } else {
                    step = 0;
                    if (left == 0) {
                      i++;
                      runPtr++;
                      if (i >= runCount) {
                        step = -128;
                      }
                    }
                    if (step == 0) {
                      run = *runPtr;
                      if (run < 0) {
                        step = run;
                        if (i + 1 < runCount) {
                          runPtr++;
                          run = *runPtr;
                          i++;
                          left = run - 1;
                        } else {
                          left = 0xFF;
                        }
                      } else {
                        step = left = left - 1;
                      }
                    }
                  }
                  skipLeft = step - 1;
                } else {
                  step = skipLeft;
                  skipLeft--;
                  left--;
                }
                if (step < 0) {
                  count += step;
                  if (count <= 0) {
                    break;
                  }
                  cell++;
                  skipLeft = -1;
                } else {
                  cell++;
                  count--;
                }
              }
            }
          }
        }
      }
      xa -= slopeA;
      xb -= slopeB;
      span->m_z -= ONE;
      span->m_h += ONE;
    } while (span->m_h < 0);
    if (span->m_up) {
      int cellOffset = ONE - span->m_h;

      xa += slopeA - MULSHIFT(slopeA, cellOffset, 12);
      xb += slopeB - MULSHIFT(slopeB, cellOffset, 12);
    }
  }
  m_listA = listA;
  m_listB = listB;
  m_listC = listC;
  *pxa = xa;
  *pxb = xb;
  cursor.m_runs = 0;
}

/* The end of the frustum's file: its uninitialized global (docs/data_map.md,
 * ".bss"). The file is built with -fconserve-space (the Makefile), so it is a
 * common symbol, built by GCC's static initializer and destroyed by its
 * finalizer under its sentry (__sngFrustum, before it; gFrustum on 8). */
Frustum gFrustum;
