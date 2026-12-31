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
  switch (align & VrmTexture::ALIGN_ACROSS) {
  case VrmTexture::ALIGN_CENTRE:
    x -= w / 2;
    break;
  case VrmTexture::ALIGN_RIGHT:
    x -= w;
    break;
  }
  switch (align & VrmTexture::ALIGN_DOWN) {
  case VrmTexture::ALIGN_MIDDLE:
    y -= h / 2;
    break;
  case VrmTexture::ALIGN_BOTTOM:
    y -= h;
    break;
  }
  for (i = 0; i < count; i++) {
    UiItem *it = items[i];

    switch (it->kind) {
    case 0: {
      u_long *p = (u_long *)gPacketNext;
      int x0 = it->x + x;
      int y0 = it->y + y;
      int x1 = x0 + it->size.w;
      int y1 = y0 + it->size.h;
      int abe = (it->semi != 0) << 1;

      p[0] = 0x05000000;
      p[1] = ((abe | 0x28) << 24) | it->color;
      p[2] = XY(x0, y0);
      p[3] = XY(x1, y0);
      p[4] = XY(x0, y1);
      p[5] = XY(x1, y1);
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 0x18;
      if (abe) {
        p = (u_long *)gPacketNext;
        p[0] = 0x01000000;
        p[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER) |
               (((it->semi - 1) & 3) << 5);
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += 8;
      }
      break;
    }
    case 1: {
      u_long *p = (u_long *)gPacketNext;
      int x0 = it->x + x;
      int y0 = it->y + y;
      int x1 = x0 + it->size.w;
      int y1 = y0 + it->size.h;
      int abe = (it->semi != 0) << 1;

      p[0] = 0x08000000;
      p[1] = ((abe | 0x38) << 24) | it->color;
      p[3] = it->color1;
      p[5] = it->color2;
      p[7] = it->color3;
      p[2] = XY(x0, y0);
      p[4] = XY(x1, y0);
      p[6] = XY(x0, y1);
      p[8] = XY(x1, y1);
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 0x24;
      if (abe) {
        p = (u_long *)gPacketNext;
        p[0] = 0x01000000;
        p[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER) |
               (((it->semi - 1) & 3) << 5);
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += 8;
      }
      break;
    }
    case 2: {
      u_long *p = (u_long *)gPacketNext;
      int abe = (it->semi != 0) << 1;
      int color = it->color & 0xFFFFFF;
      VrmTexture *t = it->tex;
      int x0 = it->x + x;
      int y0 = it->y + y;
      int w = t->m_u1 - t->m_u0 + 1;
      int h = t->m_v2 - t->m_v0 + 1;

      p[0] = 0x04000000;
      p[1] = color | (abe ? 0x66000000 : 0x64000000);
      p[3] = *(u16 *)t | (t->m_clut << 16);
      p[4] = XY(w, h);
      p[2] = XY(x0, y0);
      ADD_PRIM(gOt + OtBuffer::ClampEntry(1), gPacketNext);
      gPacketNext += 0x14;
      t->m_tpage &= ~0x60;
      if (abe) {
        t->m_tpage |= ((it->semi - 1) & 3) << 5;
      }
      {
        u_long *q = (u_long *)gPacketNext;

        q[0] = 0x01000000;
        q[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER) |
               (t->m_tpage & 0x1FF);
      }
      ADD_PRIM(gOt + OtBuffer::ClampEntry(1), gPacketNext);
      gPacketNext += 8;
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
int gFaceTextures[14] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
CobjetList *gFarScaledObjects = 0; // cobjet.h
// The textures, by id (the start of the game's settings; read with as many
// types as files read it, so not in a header yet)

/* Resolves the type-2 entries of a list once: an id whose block is a
 * "BLKS" becomes an address. */
void UiList::Resolve() {
  int i;

  for (i = 0; i < count; i++) {
    int two = 2;
    int magic = 0x534B4C42;
    int one = 1;
    UiItem *r = items[i];

    if (r->kind == two && !r->done) {
      VrmChunk *b = Vrm::FindChunk(r->id);

      if (b && b->m_tag == magic) {
        r->id = (int)(gVrmData + b->m_offset);
      }
      items[i]->done = one;
    }
  }
}

/* Sets a model face's texture page from its slot (m_tpage): none (0xFFFF),
 * the frame not drawn to (0x40), or the slot's texture's, with the face's
 * blend mode (its flags' bits 5-6). */
void BackdropFace::SetTexturePage() {
  u16 v = m_tpage;
  int flags = m_flags;

  if (v == 0xFFFF) {
    return;
  }
  if (v == 0x40) {
    int t = (s8)(gDrawBuffer ^ 1) << 8;

    m_tpage = ((t & 0x100) >> 4) | 0x102 | ((t & 0x200) << 2);
  } else if (v < 14) {
    // The table first, so its lui fills the test's delay slot
    // (docs/matching/issue-3-langimg-chunk02.md)
    VrmTexture **tab = (VrmTexture **)Vrm::s_table;
    int i = gFaceTextures[v];
    VrmTexture *e = tab[i];

    if (e) {
      m_tpage = e->m_tpage + (flags & 0x60);
    }
  }
}
