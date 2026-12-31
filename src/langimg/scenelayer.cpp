#include "common.h"
#include "langimg/anim.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/mesh.h"
#include "langimg/scene.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include <libgpu.h>

/* What follows the static initializer that ends chunk_61b's file: the layers
 * (called from the scene's code), a rectangle and the copies the poses use (the
 * old chunk_61b's tail; docs/matching/issue-62-langimg-chunk61.md). Nothing
 * marks where its file ends. */

void SceneLayer::SetTiles(int topLeft, int topRight, int bottomLeft,
                          int bottomRight) {
  m_tiles[0] = topLeft;
  m_tiles[1] = topRight;
  m_tiles[2] = bottomLeft;
  m_mode = MODE_TILES;
  m_tiles[3] = bottomRight;
}

void SceneLayer::SetColours(int mode, int *topLeft, int *topRight,
                            int *bottomLeft, int *bottomRight) {
  m_colours[0].w = *topLeft;
  m_colours[1].w = *topRight;
  m_colours[2].w = *bottomLeft;
  m_colours[3].w = *bottomRight;
  m_mode = mode;
}

void SceneLayer::FadeTo(int *topLeft, int *topRight, int *bottomLeft,
                        int *bottomRight) {
  m_to[0].w = *topLeft;
  m_to[1].w = *topRight;
  m_to[2].w = *bottomLeft;
  m_to[3].w = *bottomRight;
  m_from[0].w = m_colours[0].w;
  m_from[1].w = m_colours[1].w;
  m_from[2].w = m_colours[2].w;
  m_from[3].w = m_colours[3].w;
}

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

/* A layer drawn: the scene told first (its fifteenth virtual, with the
 * layer's second word); fixed (1), its four tiles' images 5 by 3 times each
 * around the scroll, each tile then its texture page's mode; fading (2), a
 * grid of four-colour quads, 2 by 2 cells each, over the screen. */
// Matched in group D93 (82 aligned to 0):
// - left and top at function scope, one pseudo each for both kinds: global
// pseudos, allocated after
//   local alloc has filled $a0-$t6 with the fading body's block-locals, so top
//   takes the original's $t7 (and left $t0) in both kinds, and the fixed kind's
//   tile pointer and constants follow.
// - The fading body written plainly (each quad's words in order, then its link;
// no do { } while
//   (0)s), x2 after the first link and y2 after the second, as the original
//   computes them; gOt + 1 at its links (the original's lui/lw at each), so $s7
//   is free for the row offset's giv; the column offset x * blockWidth
//   (strength-reduced into a giv set after the hoisted constants, as the
//   original's $s1) rather than a stepped offset. columns then keeps $fp and
//   the giv's copy is spilled.
// - The fixed kind's packet per block (the closing packet its own pseudo,
// $a0), the tag's
//   store out of its do, tileTop out of its do, the row loop a do { } while
//   with y =
//   0 at the tile's top (the original sets it first), and the size word and
//   tile word stored before p[2].
// Group X2: packet declared in each case that uses it (114 -> 108 aligned).
// Group D21 (108 -> 104 aligned): the fixed kind's two links through plain gOt
// (the original's lui/lw at each, where the table's address is hoisted), and
// the tile read as the layer's tiles[i]: loop.c then strength-reduces it into a
// pointer set after the hoisted constants, as the original's addiu $s2 is.
// Group D32 (104 -> 101 aligned): the colour word's high byte and code in
// locals of each arm (blue, greenAndCode), so the code is ORed with the green,
// as the original's, and the arms' tails cross-jump from the OR on. Group D39
// (101 -> 86 aligned): the fading grid's row offset written y * blockHeight in
// top, not a stepped offset. The inner loop hoists the product, and the outer
// loop then
// strength-reduces it into a giv and makes the hoisted value its copy: the
// original's oy in $s7 and its per-row copy on the stack (sw $s7, 0x18($sp) at
// the inner loop's entry). Group D79 (86 -> 82 aligned): the scene's virtual
// pinned to $v0, as the original's.
void SceneLayer::Draw() {
  int i;
  int x, y;
  int width;
  int tileLeft, tileTop;
  int left, top;

  if (m_mode == MODE_OFF) {
    return;
  }
  gDisplay->SelectScreen(m_screen);
  switch (m_mode) {
  case MODE_TILES: {
    if (!m_tiles[0] || !m_tiles[1] || !m_tiles[2] || !m_tiles[3]) {
      break;
    }
    for (i = 0; i < SCENE_LAYER_TILE_COUNT; i++) {
      VrmTexture *tile = ((VrmTexture **)m_tiles)[i];
      u32 size;

      y = 0;
      tileLeft = (i % 2) * SCENE_LAYER_TILE_SIZE;
      tileTop = (i / 2) * SCENE_LAYER_TILE_SIZE;
      width = tile->m_u1 - tile->m_u0 + 1;
      size = (width & 0xFFFF) | (width << 16);
      // x and y step by the two tiles across and down: 5 by 3 copies of the
      // four, starting a copy left of and above the scroll
      do {
        for (x = 0; x < SCENE_LAYER_TILES_ACROSS; x += 2) {
          left = m_scrollX + (x - 2) * SCENE_LAYER_TILE_SIZE + tileLeft;
          top = m_scrollY + (y - 2) * SCENE_LAYER_TILE_SIZE + tileTop;

          u32 *packet = (u32 *)gPacketNext;

          packet[0] = 0x04000000; // the tag: a sprite's 4 words
          if (m_blend & SCENE_LAYER_BLEND_SEMI_TRANSPARENT) {
            u32 blue = m_tint[2] << 16;
            u32 greenAndCode = (m_tint[1] << 8) | (GPU_SPRT | GPU_SEMI_TRANS)
                                                      << GPU_CODE_SHIFT;

            packet[1] = blue | greenAndCode | m_tint[0];
          } else {
            u32 blue = m_tint[2] << 16;
            u32 greenAndCode = (m_tint[1] << 8) | GPU_SPRT << GPU_CODE_SHIFT;

            packet[1] = blue | greenAndCode | m_tint[0];
          }
          packet[3] = *(u16 *)&tile->m_u0 | (tile->m_clut << 16);
          packet[4] = size;
          packet[2] = (left & 0xFFFF) | (top << 16);
          ADD_PRIM(gOt + OtBuffer::ClampEntry(1), gPacketNext);
          gPacketNext += 0x14; // the sprite's 5 words
        }
      } while ((y += 2) < SCENE_LAYER_TILES_DOWN);
      tile->m_tpage &= ~GPU_DRAW_RATE;
      tile->m_tpage |= (*(u16 *)&m_blend & SCENE_LAYER_BLEND_TILES)
                       << GPU_DRAW_RATE_SHIFT;
      {
        u32 *packet = (u32 *)gPacketNext;

        packet[0] = 0x01000000; // the tag: one word
        packet[1] = (tile->m_tpage & 0x1FF) |
                    (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
        ADD_PRIM(gOt + OtBuffer::ClampEntry(1), gPacketNext);
        gPacketNext += sizeof(DR_TPAGE);
      }
    }
    break;
  }
  case MODE_COLOURS: {
    u32 *packet;
    int blockWidth, cellHeight, blockHeight, rows, columns;

    width = m_cellW;
    blockWidth = width * 2;
    columns = SCENE_LAYER_GRID_WIDTH / blockWidth + 1;
    // the cells' heights scaled by 10/16 and the blocks' by 20/16 (the
    // screen's aspect)
    cellHeight = m_cellH * 10 >> 4;
    blockHeight = m_cellH * 20 / 16;
    rows = SCENE_LAYER_GRID_HEIGHT / blockHeight + 2;
    for (y = 0; y < rows; y++) {
      for (x = 0; x < columns; x++) {
        left = m_scrollX - blockWidth + x * blockWidth;
        top = m_scrollY - blockHeight + y * blockHeight;
        u32 x0 = left & 0xFFFF;
        u32 y0 = top << 16;
        u32 x1 = (left + width) & 0xFFFF;
        u32 y1 = (top + cellHeight) << 16;
        u32 x2;
        u32 y2;

        packet = (u32 *)gPacketNext;
        packet[0] = 0x05000000; // the tag: a quad's 5 words
        packet[1] = m_colours[0].w | GPU_POLY_F4 << GPU_CODE_SHIFT;
        packet[2] = x0 | y0;
        packet[3] = x1 | y0;
        packet[4] = x0 | y1;
        packet[5] = x1 | y1;
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += sizeof(POLY_F4);
        x2 = (left + blockWidth) & 0xFFFF;
        packet = (u32 *)gPacketNext;
        packet[0] = 0x05000000;
        packet[1] = m_colours[1].w | GPU_POLY_F4 << GPU_CODE_SHIFT;
        packet[2] = x1 | y0;
        packet[3] = x2 | y0;
        packet[4] = x1 | y1;
        packet[5] = x2 | y1;
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += sizeof(POLY_F4);
        y2 = (top + blockHeight) << 16;
        packet = (u32 *)gPacketNext;
        packet[0] = 0x05000000;
        packet[1] = m_colours[2].w | GPU_POLY_F4 << GPU_CODE_SHIFT;
        packet[2] = x0 | y1;
        packet[3] = x1 | y1;
        packet[4] = x0 | y2;
        packet[5] = x1 | y2;
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += sizeof(POLY_F4);
        packet = (u32 *)gPacketNext;
        packet[0] = 0x05000000;
        packet[1] = m_colours[3].w | GPU_POLY_F4 << GPU_CODE_SHIFT;
        packet[2] = x1 | y1;
        packet[3] = x2 | y1;
        packet[4] = x1 | y2;
        packet[5] = x2 | y2;
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += sizeof(POLY_F4);
      }
    }
    break;
  }
  }
}

/* A frame: the colours faded, the scroll moved and wrapped. */
void SceneLayer::Update() {
  int wrapWidth;
  int wrapHeight;
  int speedShift;

  if (m_mode == MODE_OFF) {
    return;
  }
  if (m_mode == MODE_TILES) {
    if (!m_tiles[0] || !m_tiles[1] || !m_tiles[2] || !m_tiles[3]) {
      return;
    }
    wrapWidth = 2 * SCENE_LAYER_TILE_SIZE;
    wrapHeight = 2 * SCENE_LAYER_TILE_SIZE;
  } else {
    Fade();
    wrapWidth = m_cellW * 2;
    wrapHeight = m_cellH * 20 / 16;
  }
  // the speeds are per frame at 60 fps
  speedShift = 16 / (gTimer.m_fps / 60);
  m_scrollX += m_speedX << speedShift;
  m_scrollY += m_speedY << speedShift;
  m_scrollX &= wrapWidth - 1;
  m_scrollY %= wrapHeight;
}

/* The colours faded from one set to the other. */
void SceneLayer::Fade() {
  int i;
  int progress;

  if ((m_fade >> 16) < m_fadeTime) {
    progress = m_fade / m_fadeTime; // 0.16
    for (i = 0; i < SCENE_LAYER_COLOUR_COUNT; i++) {
      m_colours[i].c[0] =
          m_from[i].c[0] + ((m_to[i].c[0] - m_from[i].c[0]) * progress >> 16);
      m_colours[i].c[1] =
          m_from[i].c[1] + ((m_to[i].c[1] - m_from[i].c[1]) * progress >> 16);
      m_colours[i].c[2] =
          m_from[i].c[2] + ((m_to[i].c[2] - m_from[i].c[2]) * progress >> 16);
    }
    m_fade += gTimer.m_elapsed << 16;
  }
}

MeshFace MeshFace::Quad(int code, const MeshColour *col, u16 p0, u16 p1, u16 p2,
                        u16 p3) {
  return MeshFace(code, col, p0, p1, p2, p3);
}

void MeshFace::SetPoints(u16 p0, u16 p1, u16 p2, u16 p3) {
  m_points[0] = p0;
  m_points[1] = p1;
  m_points[2] = p2;
  m_points[3] = p3;
  m_flags |= LAST_POINT_QUAD;
}

// x and y copied as one word
void Pose::CopyPositions(PosePosition *to, PosePosition *from, int count) {
  for (; count != 0; count--) {
    int xy = *(int *)&from->vx;
    u16 z = from->vz;

    *(int *)&to->vx = xy;
    to->vz = z;
    to++;
    from++;
  }
}

void Pose::ClearPositions(PosePosition *to, int count) {
  for (; count != 0; count--) {
    *(int *)&to->vx = 0;
    to->vz = 0;
    to++;
  }
}

void Pose::CopyAngles(PoseAngles *to, PoseAngles *from, int count) {
  for (; count != 0; count--) {
    *to++ = *from++;
  }
}

void Pose::ClearAngles(PoseAngles *to, int count) {
  for (; count != 0; count--) {
    *(int *)to++ = 0;
  }
}
