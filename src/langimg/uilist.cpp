#include "common.h"
#include "langimg/backdrop.h"
#include "langimg/cobjet.h"
#include "langimg/screen.h"
#include "langimg/ui.h"
#include "langimg/vrm.h"
#include <libgpu.h>
#include <sys/types.h>

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-3-langimg-chunk02.md, issue-4-langimg-chunk03.md). */

// The current ordering table's entry z, or its last one. A copy in each file
// that uses it (uilist, scenelayer, font): OtBuffer has a vtable, and defined
// in frame.h GCC writes it out of line in the vtable's files as well
inline int OtBuffer::ClampEntry(int z) {
  int length = gOtBuffer->m_len;

  if (z >= length) {
    z = length - 1;
  }
  return z;
}

/* The links through ADD_PRIM, the sprite's entry clamped in an inline
 * (OtBuffer::ClampEntry), the quads' colours before their
 * corners, the mode packet through a pointer of its own
 * (docs/matching/issue-3-langimg-chunk02.md). */
/* Draws a list of 2D items at (x, y), aligned by align (VrmTexture::ALIGN_*,
 * as a sprite), at the ordering table's
 * entry 1. */
void UiList::Draw(int x, int y, int align) {
  int i;

  x += gScreen->x;
  y += gScreen->y;
  switch (align & VRM_TEXTURE_ALIGN_ACROSS) {
  case VrmTexture::ALIGN_CENTRE:
    x -= w / 2;
    break;
  case VrmTexture::ALIGN_RIGHT:
    x -= w;
    break;
  }
  switch (align & VRM_TEXTURE_ALIGN_DOWN) {
  case VrmTexture::ALIGN_MIDDLE:
    y -= h / 2;
    break;
  case VrmTexture::ALIGN_BOTTOM:
    y -= h;
    break;
  }
  for (i = 0; i < count; i++) {
    UiItem *item = items[i];

    switch (item->kind) {
    case UiItem::KIND_FLAT_QUAD: {
      u_long *packet = (u_long *)gPacketNext;
      int left = item->x + x;
      int top = item->y + y;
      int right = left + item->size.w;
      int bottom = top + item->size.h;
      int semiTrans = (item->semi != 0) << 1; // GPU_SEMI_TRANS or 0

      packet[0] = 5 << GPU_TAG_LEN_SHIFT;
      packet[1] = ((semiTrans | GPU_POLY_F4) << GPU_CODE_SHIFT) | item->color;
      packet[2] = XY(left, top);
      packet[3] = XY(right, top);
      packet[4] = XY(left, bottom);
      packet[5] = XY(right, bottom);
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += sizeof(POLY_F4);
      if (semiTrans) {
        packet = (u_long *)gPacketNext;
        packet[0] = 1 << GPU_TAG_LEN_SHIFT;
        packet[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER) |
                    (((item->semi - 1) & (GPU_DRAW_RATE >> GPU_DRAW_RATE_SHIFT))
                     << GPU_DRAW_RATE_SHIFT);
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += sizeof(DR_TPAGE);
      }
      break;
    }
    case UiItem::KIND_GOURAUD_QUAD: {
      u_long *packet = (u_long *)gPacketNext;
      int left = item->x + x;
      int top = item->y + y;
      int right = left + item->size.w;
      int bottom = top + item->size.h;
      int semiTrans = (item->semi != 0) << 1; // GPU_SEMI_TRANS or 0

      packet[0] = 8 << GPU_TAG_LEN_SHIFT;
      packet[1] = ((semiTrans | GPU_POLY_G4) << GPU_CODE_SHIFT) | item->color;
      packet[3] = item->color1;
      packet[5] = item->color2;
      packet[7] = item->color3;
      packet[2] = XY(left, top);
      packet[4] = XY(right, top);
      packet[6] = XY(left, bottom);
      packet[8] = XY(right, bottom);
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += sizeof(POLY_G4);
      if (semiTrans) {
        packet = (u_long *)gPacketNext;
        packet[0] = 1 << GPU_TAG_LEN_SHIFT;
        packet[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER) |
                    (((item->semi - 1) & (GPU_DRAW_RATE >> GPU_DRAW_RATE_SHIFT))
                     << GPU_DRAW_RATE_SHIFT);
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += sizeof(DR_TPAGE);
      }
      break;
    }
    case UiItem::KIND_SPRITE: {
      u_long *packet = (u_long *)gPacketNext;
      int semiTrans = (item->semi != 0) << 1; // GPU_SEMI_TRANS or 0
      int color = item->color & 0xFFFFFF;     // its code byte dropped
      VrmTexture *texture = item->tex;
      int left = item->x + x;
      int top = item->y + y;
      int width = texture->m_u1 - texture->m_u0 + 1;
      int height = texture->m_v2 - texture->m_v0 + 1;

      packet[0] = 4 << GPU_TAG_LEN_SHIFT;
      packet[1] =
          color | (semiTrans ? ((GPU_SPRT | GPU_SEMI_TRANS) << GPU_CODE_SHIFT)
                             : (GPU_SPRT << GPU_CODE_SHIFT));
      packet[3] = *(u16 *)texture | (texture->m_clut << 16);
      packet[4] = XY(width, height);
      packet[2] = XY(left, top);
      ADD_PRIM(gOt + OtBuffer::ClampEntry(1), gPacketNext);
      gPacketNext += sizeof(SPRT);
      texture->m_tpage &= ~GPU_DRAW_RATE;
      if (semiTrans) {
        texture->m_tpage |=
            ((item->semi - 1) & (GPU_DRAW_RATE >> GPU_DRAW_RATE_SHIFT))
            << GPU_DRAW_RATE_SHIFT;
      }
      {
        u_long *modePacket = (u_long *)gPacketNext;

        modePacket[0] = 1 << GPU_TAG_LEN_SHIFT;
        modePacket[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER) |
                        (texture->m_tpage & GPU_TPAGE_MASK);
      }
      ADD_PRIM(gOt + OtBuffer::ClampEntry(1), gPacketNext);
      gPacketNext += sizeof(DR_TPAGE);
      break;
    }
    }
  }
}

/* The faces' texture slots' textures (0x800C4900, this file's .data): each
 * slot's own. Small data to cc1 (the file's -G1024, Makefile), so
 * BackdropFace::SetTexturePage costs its address as one instruction, which
 * gives the original's registers (at -G8 v goes to $a0, the table's lui
 * first). */
int gFaceTextures[BACKDROP_TEXTURE_SLOTS] = {0, 1, 2, 3,  4,  5,  6,
                                             7, 8, 9, 10, 11, 12, 13};
CobjetList *gFarScaledObjects = 0; // cobjet.h
// The textures, by id (the start of the game's settings; read with as many
// types as files read it, so not in a header yet)

/* Resolves the type-2 entries of a list once: an id whose block is a
 * "BLKS" becomes an address. */
void UiList::Resolve() {
  int i;

  for (i = 0; i < count; i++) {
    // The constants in registers of their own, as the original
    int spriteKind = UiItem::KIND_SPRITE;
    int blocksTag = VRM_TAG_BLKS;
    int resolved = 1;
    UiItem *item = items[i];

    if (item->kind == spriteKind && !item->done) {
      VrmChunk *chunk = Vrm::FindChunk(item->id);

      if (chunk && chunk->m_tag == blocksTag) {
        item->id = (int)(gVrmData + chunk->m_offset);
      }
      items[i]->done = resolved;
    }
  }
}

/* A guest: the backdrop's faces' only method (the backdrop is render.cpp's,
 * another object), at the UI list's end, where the original has it. */

/* Sets a model face's texture page from its slot (m_tpage): none (0xFFFF),
 * the frame not drawn to (0x40), or the slot's texture's, with the face's
 * blend mode (its flags' bits 5-6). */
void BackdropFace::SetTexturePage() {
  u16 slot = m_tpage;
  int flags = m_flags;

  if (slot == BACKDROP_FACE_TPAGE_NONE) {
    return;
  }
  if (slot == BACKDROP_FACE_TPAGE_OTHER_FRAME) {
    int frameX = (s8)(gDrawBuffer ^ 1) << 8; // that frame's x in VRAM

    // getTPage(2, 0, frameX, 0): 16-bit colour, its page's x from frameX
    m_tpage = ((frameX & 0x100) >> 4) | 0x102 | ((frameX & 0x200) << 2);
  } else if (slot < BACKDROP_TEXTURE_SLOTS) {
    // The table first, so its lui fills the test's delay slot
    // (docs/matching/issue-3-langimg-chunk02.md)
    VrmTexture **textures = (VrmTexture **)Vrm::s_table;
    int i = gFaceTextures[slot];
    VrmTexture *texture = textures[i];

    if (texture) {
      // The face's rate in the draw mode's place
      m_tpage = texture->m_tpage + (flags & GPU_DRAW_RATE);
    }
  }
}
