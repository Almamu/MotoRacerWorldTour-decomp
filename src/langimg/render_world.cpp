#include "langimg/mr3.h"
#include "langimg/render.h"
#include "langimg/spadstack.h"
#include "langimg/strutil.h"
#include "langimg/ui.h"
#include "match.h"
#include <inline_c.h>
#include <libapi.h>
#include <string.h>

/* The renderer's last part, after RenderVertex::ProjectVertex's file
 * (render_vertex.cpp, built without delayed branches): the quads' drawing, the
 * world's objects and the names' lookup (the rest of chunk_65, to
 * NameList::Find). The original object goes on with the screens (screen.cpp)
 * and the texture bank (vrm.cpp, with the object's data); cd.cpp, bitstream.cpp
 * and plane.cpp follow (docs/source_files.md).
 * Built at -G1024: gFrustum is small data to cc1, so World::DrawObjects' read
 * of m_far is one lw, which the assembler expands with its own lui, as the
 * original's. */

/* A quadrangle drawn: cornerA, B, D, C as a textured packet (FT4) or a
 * textured, Gouraud-shaded one (GT4, by the state's flag at 0x1A),
 * semi-transparent by the flag at 0x1B, linked at the vertices' average depth
 * (plus the state's bias, within the ordering table's 0 to 0x7FA). The texture
 * coordinates are the bytes 0 and 2 of each vertex's word at 0x10. */
// The original copies the four vertices to $t7 and $s0-$s2 at the start: pinned
// there, each through OPAQUE, as GCC otherwise folds a pinned copy back into
// its argument register. The reloaded packet pointer is pinned to the
// original's $s5 (no OPAQUE: in this block it holds), the ordering table's
// entry computed before it, and the pointer the inline returns goes through
// OPAQUE so that it is copied into $v0 before it is stepped, as the original's;
// that result is pinned to $v0 too, which keeps the entry's address out of $v0
// (the original's $v1). With $s5 taken, the screen positions are pinned to the
// original's $s3, $s4 and $t8 (the third takes its $t6 unpinned), and the first
// packet pointer to $v0 (pins, workarounds). The texture words: D's computed
// before C's (D's is $t4, C's $t5 as the original's). The entry's offset
// (depth * 4) in a local pinned to the original's $a0: the asm's two
// temporaries then skip it and take $a2/$a1 (workaround); a
// DELAY_SLOT_BARRIER() after the colour word's store keeps its sll after that
// store (a second set of $a0 in the function lets sched1 move it up). The FT4's
// 9 held in $v1 (a register variable it dies into, read by KEEP_LIVE after the
// first store), so the code's shift takes $a0, and its colour or-ed before a
// DELAY_SLOT_BARRIER(), the offset's sll between the or and the store as the
// original's (workarounds). The packet linked through an inline: the ordering
// table's entry is then read before the packet pointer, as the original's. Each
// branch stores the new packet pointer itself (cross-jumping merges the two
// stores), which keeps the store before the epilogue's loads.
inline u8 *OtBuffer::AddPrim(u_long *ot, u8 *packet) {
  ADD_PRIM(ot, packet);
  return packet;
}
void RenderVertex::DrawQuad(RenderVertex *vertexB, RenderVertex *vertexC,
                            RenderVertex *vertexD) {
  register RenderState *state asm("$25");
  // The original's registers for the vertices (pins; OPAQUE keeps each copy)
  register RenderVertex *cornerA asm("$15") = this;
  register RenderVertex *cornerB asm("$16") = vertexB;
  register RenderVertex *cornerC asm("$17") = vertexC;
  register RenderVertex *cornerD asm("$18") = vertexD;
  // The screen positions and the first packet pointer in the original's
  // registers (pins)
  register int xy0 asm("$19");
  register int xy1 asm("$20");
  int xy2;
  register int xy3 asm("$24");
  int uv0, uv1, uv2, uv3;
  int code;
  int depth;
  register u_long *packet asm("$2");
  register u8 *linked asm("$2"); // the original's $v0 for the result (pin)

  OPAQUE(cornerA);
  OPAQUE(cornerB);
  OPAQUE(cornerC);
  OPAQUE(cornerD);
  {
    int depthA = cornerA->m_zDepth[1];
    int depthB = cornerB->m_zDepth[1];
    int depthC = cornerC->m_zDepth[1];
    int depthD = cornerD->m_zDepth[1];

    GTE_MTC2(depthA, 17);
    GTE_MTC2(depthB, 18);
    GTE_MTC2(depthC, 19);
    GTE_MTC2(depthD, 16);
  }
  xy0 = cornerA->m_screenWord;
  xy1 = cornerB->m_screenWord;
  gte_avsz4_b();
  uv0 = cornerA->m_uv;
  uv1 = cornerB->m_uv;
  uv3 = cornerC->m_uv;
  uv2 = cornerD->m_uv;
  xy3 = cornerC->m_screenWord;
  xy2 = cornerD->m_screenWord;
  uv0 = (uv0 & 0xFF) | ((uv0 >> 8) & 0xFF00) | (state->m_clut << 16);
  uv1 = (uv1 & 0xFF) | ((uv1 >> 8) & 0xFF00) | (state->m_tpage << 16);
  uv3 = (uv3 & 0xFF) | ((uv3 >> 8) & 0xFF00);
  uv2 = (uv2 & 0xFF) | ((uv2 >> 8) & 0xFF00);
  code = state->m_semiTrans ? GPU_SEMI_TRANS : 0;
  {
    int bias = state->m_depthBias;
    int average;

    GTE_MFC2(average, 7);
    depth = bias + average;
  }
  if (depth < 0) {
    depth = 0;
  }
  if (depth > RENDER_OT_DEPTH_MAX) {
    depth = RENDER_OT_DEPTH_MAX;
  }
  if (state->m_gouraud) {
    packet = (u_long *)state->m_packet;
    code |= GPU_POLY_GT4;
    ((u8 *)packet)[3] = 12; // the tag's word count
    {
      int colourA = cornerA->m_colour;
      int colourB = cornerB->m_colour;
      int colourC = cornerC->m_colour;
      int colourD = cornerD->m_colour;
      int codeWord = code << GPU_CODE_SHIFT;

      packet[2] = xy0;
      packet[5] = xy1;
      packet[8] = xy2;
      packet[11] = xy3;
      packet[3] = uv0;
      packet[6] = uv1;
      ((u16 *)packet)[18] = uv2;
      ((u16 *)packet)[24] = uv3;
      packet[1] = colourA | codeWord;
      DELAY_SLOT_BARRIER(); // the offset's sll after this store (workaround)
      packet[4] = colourB;
      packet[7] = colourD;
      packet[10] = colourC;
    }
    {
      register int otOffset asm("$4") =
          depth * 4; // the original's $a0 (pin, see above)
      u_long *ot = (u_long *)((u8 *)state->m_ot + otOffset);
      register u8 *start asm("$21") =
          state->m_packet; // the original's $s5 (pin)

      linked = OtBuffer::AddPrim(ot, start);
      OPAQUE(linked); // copied into $v0 before the step (workaround)
      state->m_packet = linked + 13 * sizeof(u_long); // the tag and 12 words
    }
  } else {
    int colourA;
    int codeWord;
    int ft4Words = 9; // the tag's word count

    packet = (u_long *)state->m_packet;
    ((u8 *)packet)[3] = ft4Words;
    register int heldWords asm("$3") =
        ft4Words; // $v1 held over the shift (workaround, see above)
    code |= GPU_POLY_FT4;
    colourA = cornerA->m_colour;
    codeWord = code << GPU_CODE_SHIFT;
    packet[2] = xy0;
    KEEP_LIVE(heldWords);
    packet[4] = xy1;
    packet[6] = xy2;
    packet[8] = xy3;
    packet[3] = uv0;
    packet[5] = uv1;
    ((u16 *)packet)[14] = uv2;
    ((u16 *)packet)[18] = uv3;
    colourA |= codeWord;
    DELAY_SLOT_BARRIER(); // the offset's sll after the or (workaround)
    packet[1] = colourA;
    {
      register int otOffset asm("$4") =
          depth * 4; // the original's $a0 (pin, see above)
      u_long *ot = (u_long *)((u8 *)state->m_ot + otOffset);
      register u8 *start asm("$21") =
          state->m_packet; // the original's $s5 (pin)

      linked = OtBuffer::AddPrim(ot, start);
      OPAQUE(linked); // copied into $v0 before the step (workaround)
      state->m_packet = linked + 10 * sizeof(u_long); // the tag and 9 words
    }
  }
}

/* The course drawn through the renderer: each object's part, its points from
 * the track point it follows (World::SetAnchor, again only when that changes),
 * each face's points projected, culled (all out, or facing away unless
 * two-sided), bounded (RenderVertex::FaceOnScreen), given its texture and
 * colours and drawn, subdivided. The face's words are read off face itself
 * (loop's strength reduction makes the face + 8 pointer, set after the hoisted
 * &verts[1] and &verts[2]); j = 0 before the face count's test (its store fills
 * the branch's delay slot); the four-point flag's mask in a variable of its own
 * (computed into the flag, its extra references gave it $s5 over the face
 * pointer's). */
void World::DrawObjects() {
  register RenderState *state asm("$25");
  RenderVertex verts[5];
  CModuleMr3 *race = gRace;
  int savedZsf3, savedZsf4;
  int far;
  int lastBlock;
  SVector *points;
  u8 *faces;
  u8 *textures;
  SVector *blockPoints;
  int wide;
  int step;
  WorldCell **cells;
  int cellCount;

  if (!race) {
    return;
  }
  GTE_CFC2(savedZsf3, 29);
  GTE_CFC2(savedZsf4, 30);
  far = gFrustum.m_far >> 12;
  {
    int zsf3 = 0x8000000 / (far * 3 << 12);
    int zsf4 = 0x8000000 / (far << 14);
    GTE_CTC2(zsf3, 29); // ZSF3
    GTE_CTC2(zsf4, 30); // ZSF4
  }
  {
    World *world = race->m_world;
    WorldMesh *mesh = world->m_mesh;
    WorldFaceSet *faceSet = mesh->m_faceSet;

    lastBlock = -1;
    step = 8;
    wide = faceSet->m_wide == 1;
    points = mesh->m_points;
    faces = faceSet->m_faces;
    textures = faceSet->m_textures;
    if (wide) {
      step = 12;
    }
    cellCount = world->m_countA;
    cells = world->m_visA;
  }
  for (; cellCount; cellCount--) {
    WorldCell *cell = *cells++;
    WorldSector *sector;
    int faceCount;
    WorldFace *face; // 8 or 12 bytes each (step)
    short *indices;
    int j;

    if (!cell) {
      continue;
    }
    if (cell->m_sector == WORLD_SECTOR_NONE) {
      continue;
    }
    sector = &race->m_world->m_sectors[cell->m_sector];
    face = (WorldFace *)(faces + sector->m_firstFace * step);
    indices = &race->m_world->m_indices[sector->m_firstIndex];
    faceCount = sector->m_faceCount;
    if (sector->m_block != lastBlock) {
      lastBlock = sector->m_block;
      blockPoints = World::SetAnchor(lastBlock, points);
    }
    j = 0;
    if (!faceCount) {
      continue;
    }
    do {
      int pointBytes = face->m_points;
      SVector *pointA = &blockPoints[indices[pointBytes & 0xFF]];
      SVector *pointB = &blockPoints[indices[(pointBytes >> 8) & 0xFF]];
      SVector *pointC = &blockPoints[indices[(pointBytes >> 16) & 0xFF]];
      SVector *pointD;
      int offAll, offAny;
      u32 flags;
      int quad, oneSided;

      int posWord = *(int *)&pointA->vx;
      u16 posZ = pointA->vz;

      *(int *)&verts[0].m_posWord = posWord;
      verts[0].m_zDepth[0] = posZ;
      pointD = &blockPoints[indices[(pointBytes >> 24) & 0xFF]];
      verts[0].ProjectVertex(pointB);
      verts[1].ProjectVertex(pointC);
      verts[2].ProjectVertex(pointD);
      offAll = (s8)(verts[0].m_uvBytes[1] & verts[1].m_uvBytes[1] &
                    verts[2].m_uvBytes[1]);
      offAny = (s8)(verts[0].m_uvBytes[1] | verts[1].m_uvBytes[1] |
                    verts[2].m_uvBytes[1]);
      flags = face->m_flags;
      {
        u32 quadBits = flags & WorldFace::FLAG_QUAD;

        quad = quadBits == WorldFace::FLAG_QUAD;
      }
      oneSided = ((flags >> WORLD_FACE_TWO_SIDED_SHIFT) ^ 1) & 1;
      if (quad) {
        verts[3].ProjectVertex(pointD);
        {
          int offD = verts[3].m_uvBytes[1];

          offAll = (s8)(offAll & offD);
          offAny = (s8)(offAny | offD);
        }
      }
      gte_nclip_b();
      if (offAll) {
        goto next;
      }
      if (oneSided) {
        if (quad) {
          if (!offAny) {
            int screenWord = verts[0].m_screenWord;
            int winding;

            GTE_MFC2(winding, 24);
            if (winding < 0) {
              GTE_MTC2(screenWord, 13);
              GTE_CMD("nclip");
              GTE_MFC2(winding, 24);
              if (winding > 0) {
                goto next;
              }
            }
          } else if (!RenderState::FaceIsFront((SVector *)&verts[0],
                                               (SVector *)&verts[1],
                                               (SVector *)&verts[3]) &&
                     !RenderState::FaceIsFront((SVector *)&verts[2],
                                               (SVector *)&verts[3],
                                               (SVector *)&verts[1])) {
            goto next;
          }
        } else {
          if (!offAny) {
            int winding;

            GTE_MFC2(winding, 24);
            if (winding < 0) {
              goto next;
            }
          } else if (!RenderState::FaceIsFront((SVector *)&verts[0],
                                               (SVector *)&verts[1],
                                               (SVector *)&verts[2])) {
            goto next;
          }
        }
      }
      if (quad) {
        if (!verts[0].FaceOnScreen(&verts[1], &verts[2], &verts[3])) {
          goto next;
        }
      } else {
        if (!verts[0].FaceOnScreen(&verts[1], &verts[2], &verts[2])) {
          goto next;
        }
      }
      {
        WorldFaceTex *tex;
        int shaded = flags & WorldFace::FLAG_SHADED;
        u32 uv0, uv1, uv23;

        state->m_semiTrans = flags & WorldFace::FLAG_SEMI_TRANS;
        state->m_gouraud = shaded;
        // the low two bits, signed, times 32
        state->m_depthBias = (int)(flags << 30) >> 25;
        tex = (WorldFaceTex *)(textures + face->m_texture);
        if (shaded) {
          u32 *colours = tex->m_colors;
          if (wide) {
            colours = face->m_colours;
          }
          int colour0 = colours[0];
          int colour1 = colours[1];
          int colour2 = colours[2];
          int colour3 = colours[3];
          verts[0].m_colour = colour0;
          verts[1].m_colour = colour1;
          verts[2].m_colour = colour2;
          verts[3].m_colour = colour3;
        } else {
          int colour;
          if (wide) {
            colour = face->m_colour;
          } else {
            colour = tex->m_colors[0];
          }
          verts[0].m_colour = colour;
          verts[1].m_colour = colour;
          verts[2].m_colour = colour;
          verts[3].m_colour = colour;
        }
        uv0 = tex->m_uv0;
        uv1 = tex->m_uv1;
        uv23 = tex->m_uv23;
        state->m_clut = uv0 >> 16;
        state->m_tpage = uv1 >> 16;
        verts[0].m_uvBytes[0] = uv0;
        verts[1].m_uvBytes[0] = uv1;
        verts[2].m_uvBytes[0] = uv23;
        verts[0].m_uvBytes[2] = uv0 >> 8;
        verts[1].m_uvBytes[2] = uv1 >> 8;
        verts[2].m_uvBytes[2] = uv23 >> 8;
        u32 uv3 = uv23 >> 16;

        if (quad) {
          verts[3].m_uvBytes[0] = uv3;
          verts[3].m_uvBytes[2] = uv23 >> 24;
          RenderVertex::SubdivQuad(&verts[0], &verts[1], &verts[2], &verts[3]);
          verts[0].DrawEdges(4);
        } else {
          RenderVertex::SubdivTri(&verts[0], &verts[1], &verts[2]);
          verts[0].DrawEdges(3);
        }
      }
    next:
      j++;
      face = (WorldFace *)((u8 *)face + step);
    } while (j < faceCount);
  }
  gPacketNext = state->m_packet;
  GTE_CTC2(savedZsf3, 29);
  GTE_CTC2(savedZsf4, 30);
}

/* An edge drawn as a quadrangle: this and end, each moved a pixel up and down
 * on the screen (the screen position's y) and 0xA00 deeper. */
// Each end's words are read into locals once (the same four reused for end)
// and stored into both vertices that share them, in the original's order.
void RenderVertex::DrawEdge(RenderVertex *end) {
  RenderVertex corners[4];
  int screenWord, colour, uv, zWord;

  colour = m_colour;
  screenWord = m_screenWord;
  uv = m_uv;
  corners[0].m_colour = colour;
  corners[3].m_colour = colour;
  corners[0].m_uv = uv;
  corners[3].m_uv = uv;
  corners[0].m_screenWord = screenWord - 0x10000;
  corners[3].m_screenWord = screenWord + 0x10000;
  zWord = m_zWord + 0xA000000;
  corners[0].m_zWord = zWord;
  corners[3].m_zWord = zWord;
  colour = end->m_colour;
  screenWord = end->m_screenWord;
  uv = end->m_uv;
  zWord = end->m_zWord + 0xA000000;
  corners[1].m_zWord = zWord;
  corners[2].m_zWord = zWord;
  corners[1].m_colour = colour;
  corners[1].m_screenWord = screenWord - 0x10000;
  corners[1].m_uv = uv;
  corners[2].m_colour = colour;
  corners[2].m_screenWord = screenWord + 0x10000;
  corners[2].m_uv = uv;
  corners[0].DrawQuad(&corners[1], &corners[2], &corners[3]);
}

void RenderVertex::DrawEdges(int count) {
  RenderVertex *vertex = this;

  count--;
  do {
    if (!(vertex[0].m_uvBytes[1] | vertex[1].m_uvBytes[1])) {
      vertex->DrawEdge(vertex + 1);
    }
    vertex++;
  } while (--count);
  if (!(m_uvBytes[1] | vertex->m_uvBytes[1])) {
    DrawEdge(vertex);
  }
}

/* v shifted, all three components alike, so the largest has 10 leading zero
 * (or one) bits: the GTE's count of each, the least of them. */
// Each component shifted in place in both branches: the branches' identical
// stores are cross-jumped into one tail, as the original's. With the shifted
// values in locals and stored once after the if, x and z took other registers.
void Vector3::ShiftTo22Bits() {
  int shift;
  int zeros;

  GTE_LZC(shift, vx);
  GTE_LZC(zeros, vy);
  if (zeros < shift) {
    shift = zeros;
  }
  GTE_LZC(zeros, vz);
  if (zeros < shift) {
    shift = zeros;
  }
  shift = 32 - shift;
  if (shift) {
    shift -= 10;
    if (shift < 0) {
      shift = -shift;
      vx <<= shift;
      vy <<= shift;
      vz <<= shift;
    } else if (shift > 0) {
      vx >>= shift;
      vy >>= shift;
      vz >>= shift;
    }
  }
}

/* Was chunk_66 (docs/matching/issue-67-langimg-chunk66.md) */

/* (docs/matching/issue-67-langimg-chunk66.md) */

/* Whether the face pointA, pointB, pointC faces the camera (World::DrawObjects'
 * test where a point is off the screen and NCLIP can't tell): its normal (the
 * cross product of two edges, each normalised by Vector3::ShiftTo22Bits)
 * through the rotation, against pointA's position through the rotation and
 * translation scaled by the state's 0x24 (the light matrix holds it for the
 * product): 1 when their product is below 1. */
int RenderState::FaceIsFront(SVector *pointA, SVector *pointB,
                             SVector *pointC) {
  register RenderState *state asm("$25");
  int word;
  Vector3 e1;
  Vector3 e2;
  Vector3 normal;
  int rotation[5];
  short position[4];
  int x, y;
  int gteFlag;

  GTE_LWC2(0, 0, pointA);
  GTE_LWC2(1, 4, pointA);
  GTE_MVMVA(1, 0, 0, 0, 0);
  GTE_CFC2(word, 0);
  rotation[0] = word;
  GTE_CFC2(word, 1);
  rotation[1] = word;
  GTE_CFC2(word, 2);
  rotation[2] = word;
  GTE_CFC2(word, 3);
  rotation[3] = word;
  GTE_CFC2(word, 4);
  rotation[4] = word;
  e1.vx = pointB->vx - pointA->vx;
  e1.vy = pointB->vy - pointA->vy;
  e1.vz = pointB->vz - pointA->vz;
  e2.vx = pointC->vx - pointA->vx;
  e2.vy = pointC->vy - pointA->vy;
  e2.vz = pointC->vz - pointA->vz;
  e1.ShiftTo22Bits();
  e2.ShiftTo22Bits();
  GTE_MFC2(x, 9);
  position[0] = x;
  GTE_MFC2(y, 10);
  position[1] = y;
  GTE_MFC2(x, 11);
  position[2] = x;
  word = e1.vx;
  GTE_CTC2(word, 0);
  word = e1.vy;
  GTE_CTC2(word, 2);
  word = e1.vz;
  GTE_CTC2(word, 4);
  word = e2.vx;
  GTE_MTC2(word, 9);
  word = e2.vy;
  GTE_MTC2(word, 10);
  word = e2.vz;
  GTE_MTC2(word, 11);
  gte_op12();
  GTE_CFC2(gteFlag, 31);
  GTE_MFC2(word, 25);
  normal.vx = word;
  GTE_MFC2(word, 26);
  normal.vy = word;
  GTE_MFC2(word, 27);
  normal.vz = word;
  normal.ShiftTo22Bits();
  GTE_LWC2(9, 0, &normal.vx);
  GTE_LWC2(10, 0, &normal.vy);
  GTE_LWC2(11, 0, &normal.vz);
  word = rotation[0];
  GTE_CTC2(word, 0);
  word = rotation[1];
  GTE_CTC2(word, 1);
  word = rotation[2];
  GTE_CTC2(word, 2);
  word = rotation[3];
  GTE_CTC2(word, 3);
  word = rotation[4];
  GTE_CTC2(word, 4);
  GTE_MVMVA(1, 0, 3, 3, 0);
  position[0] = (position[0] * state->m_frontScale) >> 8;
  position[2] = (position[2] * state->m_frontScale) >> 8;
  word = *(int *)&position[0];
  GTE_CTC2(word, 8);
  word = *(int *)&position[2];
  GTE_CTC2(word, 9);
  GTE_CFC2(gteFlag, 31);
  GTE_MVMVA_1(1, 1, 3, 3, 0);
  GTE_GET_FLAG_MAC1(y, x);
  return x < 1;
}

/* A track point moved into the camera's frame (the GTE's translation), and what
 * it indexes. ApplyRotMatrixLV returns its output (PsyQ's VECTOR *): declared
 * void, the rotated words were loaded into $v0 and $v1. The translation goes in
 * with three ctc2s, its words read into fresh locals in the order y, z, x. */
SVector *World::SetAnchor(int block, SVector *points) {
  Vector3 offset;
  int x;
  int y;
  int z;
  WorldBlock *worldBlock;
  Camera *camera = gCamera;

  y = -camera->m_pos.vy >> 5;
  worldBlock = &gRace->m_world->m_blocks[block];
  x = worldBlock->m_x << 12;
  z = worldBlock->m_z << 12;
  x -= camera->m_pos.vx;
  z -= camera->m_pos.vz;
  offset.vy = y;
  offset.vx = x >> 5;
  offset.vz = z >> 5;
  ApplyRotMatrixLV(&offset, &offset);
  {
    int transY = offset.vy;
    int transZ = offset.vz;
    int transX = offset.vx;
    GTE_CTC2(transX, 5);
    GTE_CTC2(transY, 6);
    GTE_CTC2(transZ, 7);
  }
  return &points[worldBlock->m_idx];
}

/* The models drawn through chunk_65's renderer: its state set up in the
 * scratchpad from the screen (4 subdivisions, 5 for some views of the run),
 * the rotation and translation doubled for it, the stack moved into the
 * scratchpad around World::DrawObjects, then the matrix put back. */
void World::Draw() {
  register RenderState *state asm("$25");
  Screen *screen;
  Race *race;
  int rot0, rot1, rot2, rot3, rot4, trans0, trans1, trans2;
  int mask;
  int x, y;
  long savedSp;

  // The state's address set in $t9 by an asm: assigned in C, the screen's
  // pointer is loaded before the prologue and the registers move
  __asm__("lui $25, 0x1F80");
  screen = gScreen;
  x = screen->x;
  state->m_x0 = x;
  y = screen->y;
  state->m_y0 = y;
  x += screen->w;
  state->m_x1 = x;
  y += screen->h;
  state->m_y1 = y;
  state->m_packet = gPacketNext;
  state->m_freeVtx = gRenderScratch->m_vertices;
  state->m_ot = gOt + 1;
  state->m_subdivLeft = 4;
  {
    int centreX = screen->m_centreX;

    state->m_centreX = centreX;
  }
  {
    int centreY = screen->m_centreY;

    state->m_centreY = centreY;
  }
  state->m_splitLength = gRndSplitLength;
  state->m_frontScale = *(u16 *)&screen->m_lens.m_yScaleSq;
  race = gRace->m_race;
  if (!(race->m_mode & Race::MODES_TWO_PLAYERS)) {
    if (race->m_settings->m_discipline == RaceSettings::DISCIPLINE_TRIAL) {
      state->m_subdivLeft = 5;
    } else {
      int camMode = gRace->m_camMode[0];

      // CAM_COCKPIT or CAM_EYE
      if (camMode < CModuleMr3::CAM_REAR) {
        if (!(camMode < CModuleMr3::CAM_COCKPIT)) {
          state->m_subdivLeft = 5;
        }
      }
    }
  }
  GTE_CTC2(0, 27);
  GTE_CTC2(0, 28);
  GTE_CFC2(rot0, 0);
  GTE_CFC2(rot1, 1);
  GTE_CFC2(rot2, 2);
  GTE_CFC2(rot3, 3);
  GTE_CFC2(rot4, 4);
  GTE_CFC2(trans0, 5);
  GTE_CFC2(trans1, 6);
  GTE_CFC2(trans2, 7);
  mask = 0x7FFF7FFF;
  {
    int rotDoubled0 = (rot0 & mask) << 1;
    int rotDoubled1 = (rot1 & mask) << 1;
    int rotDoubled2 = (rot2 & mask) << 1;
    int rotDoubled3 = (rot3 & mask) << 1;
    int rotDoubled4 = rot4 << 1;
    int transDoubled0 = trans0 << 1;
    int transDoubled1 = trans1 << 1;
    int transDoubled2 = trans2 << 1;

    GTE_CTC2(rotDoubled0, 0);
    GTE_CTC2(rotDoubled1, 1);
    GTE_CTC2(rotDoubled2, 2);
    GTE_CTC2(rotDoubled3, 3);
    GTE_CTC2(rotDoubled4, 4);
    GTE_CTC2(transDoubled0, 5);
    GTE_CTC2(transDoubled1, 6);
    GTE_CTC2(transDoubled2, 7);
  }
  savedSp = SetSp(SPAD_STACK_TOP_WORLD);
  World::DrawObjects();
  SetSp(savedSp);
  GTE_CTC2(rot0, 0);
  GTE_CTC2(rot1, 1);
  GTE_CTC2(rot2, 2);
  GTE_CTC2(rot3, 3);
  GTE_CTC2(rot4, 4);
  GTE_CTC2(trans0, 5);
  GTE_CTC2(trans1, 6);
  GTE_CTC2(trans2, 7);
}

/* The index of the item with this name (any case), or -1. */
int NameList::Find(const char *name) {
  char upper[NAME_LIST_NAME_LENGTH + 1];
  int found = -1;
  int i;

  strncpy(upper, name, NAME_LIST_NAME_LENGTH);
  upper[NAME_LIST_NAME_LENGTH] = 0;
  strupr(upper);
  if (m_items) {
    for (i = 0; found == -1 && i < m_count; i++) {
      if (m_items[i] && m_items[i]->m_name &&
          !stricmp(upper, m_items[i]->m_name)) {
        found = i;
      }
    }
  }
  return found;
}
