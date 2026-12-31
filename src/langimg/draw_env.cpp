#include "common.h"
#include "langimg/envmap.h"
#include "langimg/frame.h"
#include "langimg/mesh.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include <inline_c.h>
#include <libgpu.h>
#include <libgte.h>
#include <sys/types.h>

/* The drawing code's end (docs/source_files.md; its start is chunk_52a): the
 * double-drawn loops (the old chunk_54c) and the lit sprites (the old
 * chunk_54b), to EnvMap::SetMatrix; Model::ApplyColour, gEnvMap and its static
 * initializer follow in draw_colour.cpp. Built with the game's flags and
 * -fno-gcse, which the old chunk_54c needs (chunk_52a changes with it).
 * (docs/matching/issue-55-langimg-chunk54.md)
 *
 * Each face writes two packets (frame.h's Packet*): the map's textured one
 * (envPacket) and the face's own after it (facePacket). packet is the cursor
 * through the packets' buffer: it links the map's, then the face's, then steps
 * past both. */

/* A model's flat triangles (POLY_F3), each drawn twice as Model::DrawFT3Env's,
 * a face seen from behind kept when two-sided and its colour halved with flag
 * FaceTri::FLAG_DARK_BEHIND (the code, halved with it, added back). */
void Model::DrawF3Env(FaceTri *face, SVector *points, int count) {
  PacketFT3 *first = (PacketFT3 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 15;

  if (used + count * 4 < gPacketSize) {
    PacketFT3 *packet = first;
    int errorMask = GTE_FLAG_ERRORS;
    FaceTri *next = face;
    u32 nextP01;
    VrmTexture *texture = gEnvMap.m_texture;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (next->m_p01 & 0xFFFF);
    SVector *point1 = points + (next->m_p01 >> 16);
    SVector *point2 = points + next->m_p2;
    u16 clut = texture->m_clut;
    u16 tpage = texture->m_tpage + (1 << GPU_DRAW_RATE_SHIFT);

    for (; count != 0; count--) {
      int gteFlags, depth, area;
      int flags;
      u32 colour;
      PacketFT3 *envPacket;
      PacketF3 *facePacket;
      PacketF3 *faceOut;

      gte_ldv3(point0, point1, point2);
      face = next;
      next = face + 1;
      gte_rtpt_b();
      facePacket = (PacketF3 *)(packet + 1);
      {
        u16 envUv0 = point0->pad;
        u16 envUv1 = point1->pad;
        u16 envUv2 = point2->pad;

        faceOut = facePacket;
        packet->uv0.h.uv = envUv0;
        packet->uv1.h.uv = envUv1;
        packet->uv2.h.uv = envUv2;
      }
      nextP01 = next->m_p01;
      flags = face->m_flags;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + next->m_p2;
      envPacket = packet;
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      colour = face->m_colour;
      facePacket->tag = 4 << GPU_TAG_LEN_SHIFT;
      GTE_MFC2(area, 24);
      if (area < 0) {
        if ((flags >> FaceTri::TWO_SIDED_BIT) & 1) {
          if (flags & FaceTri::FLAG_DARK_BEHIND) {
            colour = (colour >> 1) + ((GPU_POLY_F3 >> 1) << GPU_CODE_SHIFT);
          }
        } else {
          continue;
        }
      }
      faceOut->rgbc = colour;
      GTE_STSXY3(faceOut, 8, 12, 16);
      GTE_STSXY3(envPacket, 8, 16, 24);
      gte_avsz3_b();
      {
        int averageZ;
        int depthBias;

        packet->tag = 7 << GPU_TAG_LEN_SHIFT;
        packet->rgbc = ((GPU_POLY_FT3 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                       Model::COLOUR_NEUTRAL;
        depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        packet->uv0.h.attr = clut;
        packet->uv1.h.attr = tpage;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
      }
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT3 *)faceOut;
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT3 *)(facePacket + 1);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's flat quads (POLY_F4), each drawn twice as Model::DrawF3Env's
 * triangles: culled when both halves face away unless two-sided, the colour
 * then halved (semi-transparent) with flag 0x80. */
void Model::DrawF4Env(FaceQuad *face, SVector *points, int count) {
  PacketFT4 *first = (PacketFT4 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 17;

  if (used + count * 5 < gPacketSize) {
    PacketFT4 *packet = first;
    int errorMask = GTE_FLAG_ERRORS;
    FaceQuad *next = face;
    u32 nextP01;
    u32 nextP23;
    VrmTexture *texture = gEnvMap.m_texture;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (next->m_p01 & 0xFFFF);
    SVector *point1 = points + (next->m_p01 >> 16);
    SVector *point2 = points + (next->m_p23 & 0xFFFF);
    SVector *point3 = points + (next->m_p23 >> 16);
    u16 clut = texture->m_clut;
    u16 tpage = texture->m_tpage + (1 << GPU_DRAW_RATE_SHIFT);

    for (; count != 0; count--) {
      int gteFlags, depth, secondHalf, area;
      int flags;
      u32 colour;
      PacketFT4 *envPacket;
      PacketF4 *facePacket;
      PacketF4 *faceOut;
      PacketF4 *faceCorners;
      SVector *thisPoint2;

      gte_ldv3(point0, point1, point3);
      face = next;
      next = face + 1;
      thisPoint2 = point2;
      gte_rtpt_b();
      {
        u16 envUv0 = point0->pad;
        u16 envUv1 = point1->pad;
        u16 envUv2 = thisPoint2->pad;
        u16 envUv3 = point3->pad;

        envPacket = packet;
        facePacket = (PacketF4 *)(packet + 1);
        faceOut = facePacket;
        packet->uv0.h.uv = envUv0;
        packet->uv1.h.uv = envUv1;
        packet->uv3.h.uv = envUv2;
        packet->uv2.h.uv = envUv3;
      }
      nextP01 = next->m_p01;
      nextP23 = next->m_p23;
      flags = face->m_flags;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + (nextP23 & 0xFFFF);
      point3 = points + (nextP23 >> 16);
      faceCorners = facePacket;
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      facePacket->tag = 5 << GPU_TAG_LEN_SHIFT;
      GTE_MFC2(area, 24);
      GTE_SWC2(12, 8, faceCorners);
      GTE_SWC2(13, 12, faceCorners);
      GTE_SWC2(14, 16, faceCorners);
      GTE_STSXY3(envPacket, 8, 16, 24);
      GTE_LWC2(0, 0, thisPoint2);
      GTE_LWC2(1, 4, thisPoint2);
      gte_rtps();
      colour = face->m_colour;
      facePacket->rgbc = colour;
      GTE_CFC2(secondHalf, 31);
      if (secondHalf & errorMask) {
        continue;
      }
      GTE_SWC2(14, 20, faceCorners);
      GTE_SWC2(14, 32, envPacket);
      if (area < 0) {
        gte_nclip_b();
        GTE_MFC2(secondHalf, 24);
        if (secondHalf >= -12) {
          if ((flags >> FaceTri::TWO_SIDED_BIT) & 1) {
            if (flags & FaceTri::FLAG_DARK_BEHIND) {
              facePacket->rgbc =
                  (colour >> 1) + ((GPU_POLY_F4 >> 1) << GPU_CODE_SHIFT);
            }
          } else {
            continue;
          }
        }
      }
      gte_avsz4_b();
      {
        int averageZ;

        int depthBias;

        packet->tag = 9 << GPU_TAG_LEN_SHIFT;
        depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        packet->rgbc = ((GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                       Model::COLOUR_NEUTRAL;
        packet->uv0.h.attr = clut;
        packet->uv1.h.attr = tpage;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
      }
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT4 *)faceOut;
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT4 *)(facePacket + 1);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's shaded triangles (POLY_G3), each drawn twice as Model::DrawF3Env's
 * flat ones, the three colours through the face's pointer (all three halved
 * for a two-sided face seen from behind with flag 0x80). */
void Model::DrawG3Env(FaceTriG *face, SVector *points, int count) {
  PacketFT3 *first = (PacketFT3 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 15;

  if (used + count * 6 < gPacketSize) {
    PacketFT3 *packet = first;
    int errorMask = GTE_FLAG_ERRORS;
    FaceTriG *next = face;
    u32 nextP01;
    VrmTexture *texture = gEnvMap.m_texture;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (next->m_p01 & 0xFFFF);
    SVector *point1 = points + (next->m_p01 >> 16);
    SVector *point2 = points + next->m_p2;
    u16 clut = texture->m_clut;
    u16 tpage = texture->m_tpage + (1 << GPU_DRAW_RATE_SHIFT);

    for (; count != 0; count--) {
      int gteFlags, depth, area;
      int flags;
      u32 *colours;
      u32 colour0, colour1, colour2;
      PacketFT3 *envPacket;
      PacketG3 *facePacket;
      PacketG3 *faceOut;

      gte_ldv3(point0, point1, point2);
      face = next;
      next = face + 1;
      gte_rtpt_b();
      envPacket = packet;
      {
        u16 envUv0 = point0->pad;
        u16 envUv1 = point1->pad;
        u16 envUv2 = point2->pad;

        facePacket = (PacketG3 *)(packet + 1);
        packet->uv0.h.uv = envUv0;
        packet->uv1.h.uv = envUv1;
        packet->uv2.h.uv = envUv2;
      }
      nextP01 = next->m_p01;
      faceOut = facePacket;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + next->m_p2;
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      colours = face->m_colours;
      flags = face->m_flags;
      colour0 = colours[0];
      colour1 = colours[1];
      colour2 = colours[2];
      facePacket->tag = 6 << GPU_TAG_LEN_SHIFT;
      facePacket->rgbc0 = colour0;
      facePacket->rgb1 = colour1;
      facePacket->rgb2 = colour2;
      GTE_MFC2(area, 24);
      if (area < 0) {
        if ((flags >> FaceTri::TWO_SIDED_BIT) & 1) {
          if (flags & FaceTri::FLAG_DARK_BEHIND) {
            facePacket->rgbc0 =
                (colour0 >> 1) + ((GPU_POLY_G3 >> 1) << GPU_CODE_SHIFT);
            facePacket->rgb1 = colour1 >> 1;
            facePacket->rgb2 = colour2 >> 1;
          }
        } else {
          continue;
        }
      }
      GTE_STSXY3(faceOut, 8, 16, 24);
      GTE_STSXY3(envPacket, 8, 16, 24);
      gte_avsz3_b();
      {
        int averageZ;

        depth = (int)((flags << 19) & 0xC0000000) >> 25;
        packet->tag = 7 << GPU_TAG_LEN_SHIFT;
        packet->rgbc = ((GPU_POLY_FT3 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                       Model::COLOUR_NEUTRAL;
        packet->uv0.h.attr = clut;
        packet->uv1.h.attr = tpage;
        GTE_MFC2(averageZ, 7);
        depth += averageZ;
      }
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT3 *)faceOut;
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT3 *)(facePacket + 1);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's shaded quads (POLY_G4), each drawn twice as Model::DrawF4Env's flat
 * ones, the four colours through the face's pointer. */
void Model::DrawG4Env(FaceQuadG *face, SVector *points, int count) {
  PacketFT4 *first = (PacketFT4 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 17;

  if (used + count * 8 < gPacketSize) {
    PacketFT4 *packet = first;
    int errorMask = GTE_FLAG_ERRORS;
    FaceQuadG *next = face;
    u32 nextP01;
    u32 nextP23;
    VrmTexture *texture = gEnvMap.m_texture;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (next->m_p01 & 0xFFFF);
    SVector *point1 = points + (next->m_p01 >> 16);
    SVector *point2 = points + (next->m_p23 & 0xFFFF);
    SVector *point3 = points + (next->m_p23 >> 16);
    u16 clut = texture->m_clut;
    u16 tpage = texture->m_tpage + (1 << GPU_DRAW_RATE_SHIFT);

    for (; count != 0; count--) {
      int gteFlags, depth, secondHalf, area;
      int flags;
      u32 *colours;
      u32 colour0, colour1, colour2, colour3;
      PacketFT4 *envPacket;
      PacketG4 *facePacket;
      PacketG4 *faceOut;
      SVector *thisPoint2;

      gte_ldv3(point0, point1, point3);
      face = next;
      next = face + 1;
      thisPoint2 = point2;
      gte_rtpt_b();
      facePacket = (PacketG4 *)(packet + 1);
      {
        u16 envUv0 = point0->pad;
        u16 envUv1 = point1->pad;
        u16 envUv2 = thisPoint2->pad;
        u16 envUv3 = point3->pad;

        faceOut = facePacket;
        packet->uv0.h.uv = envUv0;
        packet->uv1.h.uv = envUv1;
        packet->uv3.h.uv = envUv2;
        packet->uv2.h.uv = envUv3;
      }
      nextP01 = next->m_p01;
      nextP23 = next->m_p23;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + (nextP23 & 0xFFFF);
      point3 = points + (nextP23 >> 16);
      envPacket = packet;
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      flags = face->m_flags;
      facePacket->tag = 8 << GPU_TAG_LEN_SHIFT;
      GTE_MFC2(area, 24);
      GTE_STSXY3(faceOut, 8, 16, 24);
      GTE_STSXY3(envPacket, 8, 16, 24);
      GTE_LWC2(0, 0, thisPoint2);
      GTE_LWC2(1, 4, thisPoint2);
      gte_rtps();
      colours = face->m_colours;
      colour0 = colours[0];
      colour1 = colours[1];
      colour2 = colours[2];
      colour3 = colours[3];
      GTE_CFC2(secondHalf, 31);
      if (secondHalf & errorMask) {
        continue;
      }
      GTE_SWC2(14, 32, faceOut);
      GTE_SWC2(14, 32, envPacket);
      if (area < 0) {
        gte_nclip_b();
        GTE_MFC2(secondHalf, 24);
        if (secondHalf >= -12) {
          if ((flags >> FaceTri::TWO_SIDED_BIT) & 1) {
            if (flags & FaceTri::FLAG_DARK_BEHIND) {
              colour0 = (colour0 >> 1) + ((GPU_POLY_G4 >> 1) << GPU_CODE_SHIFT);
              colour1 >>= 1;
              colour2 >>= 1;
              colour3 >>= 1;
            }
          } else {
            continue;
          }
        }
      }
      gte_avsz4_b();
      {
        int averageZ;

        depth = (int)((flags << 19) & 0xC0000000) >> 25;
        faceOut->rgbc0 = colour0;
        faceOut->rgb1 = colour1;
        faceOut->rgb2 = colour3;
        faceOut->rgb3 = colour2;
        packet->tag = 9 << GPU_TAG_LEN_SHIFT;
        packet->rgbc = ((GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                       Model::COLOUR_NEUTRAL;
        packet->uv0.h.attr = clut;
        packet->uv1.h.attr = tpage;
        GTE_MFC2(averageZ, 7);
        depth += averageZ;
      }
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT4 *)faceOut;
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT4 *)(facePacket + 1);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's flat textured triangles (POLY_FT3), each drawn twice: the face's
 * own packet (culled when it faces away, unless two-sided) and under it a
 * semi-transparent POLY_FT3 with gEnvMap.m_texture's CLUT and page, its UVs
 * from the vertices' pad words, both at the same clamped depth. */
void Model::DrawFT3Env(FaceTri *face, SVector *points, int count) {
  PacketFT3 *first = (PacketFT3 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 15;

  if (used + count * 7 < gPacketSize) {
    PacketFT3 *packet = first;
    int errorMask = GTE_FLAG_ERRORS;
    FaceTri *next = face;
    u32 nextP01;
    VrmTexture *texture = gEnvMap.m_texture;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (next->m_p01 & 0xFFFF);
    SVector *point1 = points + (next->m_p01 >> 16);
    SVector *point2 = points + next->m_p2;
    u16 clut = texture->m_clut;
    u16 tpage = texture->m_tpage + (1 << GPU_DRAW_RATE_SHIFT);

    for (; count != 0; count--) {
      int gteFlags, depth, area;
      u32 flags;
      u32 colour;
      PacketFT3 *envPacket;
      PacketFT3 *facePacket;

      gte_ldv3(point0, point1, point2);
      face = next;
      next = face + 1;
      gte_rtpt_b();
      {
        u16 envUv0 = point0->pad;
        u16 envUv1 = point1->pad;
        u16 envUv2 = point2->pad;

        envPacket = packet;
        packet->uv0.h.uv = envUv0;
        packet->uv1.h.uv = envUv1;
        packet->uv2.h.uv = envUv2;
      }
      nextP01 = next->m_p01;
      facePacket = packet + 1;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + next->m_p2;
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      flags = face->m_flags;
      colour = face->m_colour;
      facePacket->tag = 7 << GPU_TAG_LEN_SHIFT;
      facePacket->rgbc = colour;
      {
        int uv0 = gModelPalette + face->m_uv0;
        int uv1 = face->m_uv1;
        u16 uv2 = face->m_uv2;

        facePacket->uv0.both = uv0;
        facePacket->uv1.both = uv1;
        facePacket->uv2.h.uv = uv2;
      }
      if (!((flags >> FaceTri::TWO_SIDED_BIT) & 1)) {
        GTE_MFC2(area, 24);
        if (area < 0) {
          continue;
        }
      }
      GTE_STSXY3(facePacket, 8, 16, 24);
      GTE_STSXY3(envPacket, 8, 16, 24);
      gte_avsz3_b();
      {
        int averageZ;

        packet->tag = 7 << GPU_TAG_LEN_SHIFT;
        packet->rgbc = ((GPU_POLY_FT3 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                       Model::COLOUR_NEUTRAL;
        depth = (int)((flags << 19) & 0xC0000000) >> 25;
        packet->uv0.h.attr = clut;
        packet->uv1.h.attr = tpage;
        GTE_MFC2(averageZ, 7);
        depth += averageZ;
      }
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = facePacket;
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet++;
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's flat textured quads (POLY_FT4), each drawn twice as
 * Model::DrawFT3Env draws its triangles: culled when both halves face away
 * (unless two-sided). */
void Model::DrawFT4Env(FaceQuad *face, SVector *points, int count) {
  PacketFT4 *first = (PacketFT4 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 17;

  if (used + count * 9 < gPacketSize) {
    PacketFT4 *packet = first;
    int errorMask = GTE_FLAG_ERRORS;
    FaceQuad *next = face;
    u32 nextP01;
    u32 nextP23;
    VrmTexture *texture = gEnvMap.m_texture;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (next->m_p01 & 0xFFFF);
    SVector *point1 = points + (next->m_p01 >> 16);
    SVector *point2 = points + (next->m_p23 & 0xFFFF);
    SVector *point3 = points + (next->m_p23 >> 16);
    u16 tpage = texture->m_tpage + (1 << GPU_DRAW_RATE_SHIFT);
    u16 clut = texture->m_clut;

    for (; count != 0; count--) {
      int gteFlags, depth, secondHalf, area;
      u32 flags;
      PacketFT4 *envPacket;
      PacketFT4 *facePacket;
      PacketFT4 *faceOut;
      PacketFT4 *faceCorners;
      SVector *thisPoint2;

      gte_ldv3(point0, point1, point3);
      face = next;
      next = face + 1;
      thisPoint2 = point2;
      gte_rtpt_b();
      {
        u16 envUv0 = point0->pad;
        u16 envUv1 = point1->pad;
        u16 envUv2 = thisPoint2->pad;
        u16 envUv3 = point3->pad;

        envPacket = packet;
        facePacket = packet + 1;
        faceOut = facePacket;
        faceCorners = facePacket;
        packet->uv0.h.uv = envUv0;
        packet->uv1.h.uv = envUv1;
        packet->uv3.h.uv = envUv2;
        packet->uv2.h.uv = envUv3;
      }
      nextP01 = next->m_p01;
      nextP23 = next->m_p23;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + (nextP23 & 0xFFFF);
      point3 = points + (nextP23 >> 16);
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      flags = face->m_flags;
      facePacket->tag = 9 << GPU_TAG_LEN_SHIFT;
      facePacket->rgbc = face->m_colour;
      GTE_MFC2(area, 24);
      GTE_STSXY3(faceCorners, 8, 16, 24);
      GTE_STSXY3(envPacket, 8, 16, 24);
      GTE_LWC2(0, 0, thisPoint2);
      GTE_LWC2(1, 4, thisPoint2);
      gte_rtps();
      {
        int uv0 = gModelPalette + face->m_uv0;
        int uv1 = face->m_uv1;
        u16 fourthUv = face->m_uv3;
        u16 thirdUv = face->m_uv2;

        facePacket->uv0.both = uv0;
        facePacket->uv1.both = uv1;
        facePacket->uv3.h.uv = fourthUv;
        facePacket->uv2.h.uv = thirdUv;
      }
      GTE_CFC2(secondHalf, 31);
      if (secondHalf & errorMask) {
        continue;
      }
      GTE_SWC2(14, 32, faceCorners);
      GTE_SWC2(14, 32, envPacket);
      if (!((flags >> FaceTri::TWO_SIDED_BIT) & 1)) {
        if (area < 0) {
          gte_nclip_b();
          GTE_MFC2(secondHalf, 24);
          if (secondHalf >= -12) {
            continue;
          }
        }
      }
      gte_avsz4_b();
      {
        int averageZ;

        packet->tag = 9 << GPU_TAG_LEN_SHIFT;
        packet->rgbc = ((GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                       Model::COLOUR_NEUTRAL;
        depth = (int)((flags << 19) & 0xC0000000) >> 25;
        packet->uv0.h.attr = clut;
        packet->uv1.h.attr = tpage;
        GTE_MFC2(averageZ, 7);
        depth += averageZ;
      }
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = faceOut;
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = facePacket + 1;
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's shaded textured triangles (POLY_GT3), each drawn twice as
 * Model::DrawFT3Env draws its flat ones: under it the overlay's
 * semi-transparent POLY_FT3. */
void Model::DrawGT3Env(FaceTriG *face, SVector *points, int count) {
  PacketFT3 *first = (PacketFT3 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 17;

  if (used + count * 7 < gPacketSize) {
    PacketFT3 *packet = first;
    int errorMask = GTE_FLAG_ERRORS;
    FaceTriG *next = face;
    u32 nextP01;
    VrmTexture *texture = gEnvMap.m_texture;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (next->m_p01 & 0xFFFF);
    SVector *point1 = points + (next->m_p01 >> 16);
    SVector *point2 = points + next->m_p2;
    u16 clut = texture->m_clut;
    u16 tpage = texture->m_tpage + (1 << GPU_DRAW_RATE_SHIFT);

    for (; count != 0; count--) {
      int gteFlags, depth, area;
      u32 flags;
      u32 *colours;
      u32 colour0, colour1, colour2;
      PacketFT3 *envPacket;
      PacketGT3 *facePacket;

      gte_ldv3(point0, point1, point2);
      face = next;
      next = face + 1;
      gte_rtpt_b();
      {
        u16 envUv0 = point0->pad;
        u16 envUv1 = point1->pad;
        u16 envUv2 = point2->pad;

        envPacket = packet;
        packet->uv0.h.uv = envUv0;
        packet->uv1.h.uv = envUv1;
        packet->uv2.h.uv = envUv2;
      }
      nextP01 = next->m_p01;
      facePacket = (PacketGT3 *)(packet + 1);
      flags = face->m_flags;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + next->m_p2;
      colours = face->m_colours;
      colour0 = colours[0];
      colour1 = colours[1];
      colour2 = colours[2];
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      facePacket->tag = 9 << GPU_TAG_LEN_SHIFT;
      facePacket->rgbc0 = colour0;
      facePacket->rgb1 = colour1;
      facePacket->rgb2 = colour2;
      if (!((flags >> FaceTri::TWO_SIDED_BIT) & 1)) {
        GTE_MFC2(area, 24);
        if (area < 0) {
          continue;
        }
      }
      GTE_SWC2(12, 8, facePacket);
      GTE_SWC2(13, 20, facePacket);
      GTE_SWC2(14, 32, facePacket);
      GTE_STSXY3(envPacket, 8, 16, 24);
      gte_avsz3_b();
      {
        int averageZ;

        packet->tag = 7 << GPU_TAG_LEN_SHIFT;
        packet->rgbc = ((GPU_POLY_FT3 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                       Model::COLOUR_NEUTRAL;
        depth = (int)((flags << 19) & 0xC0000000) >> 25;
        packet->uv0.h.attr = clut;
        packet->uv1.h.attr = tpage;
        {
          int uv0 = gModelPalette + face->m_uv0;
          int uv1 = face->m_uv1;
          u16 uv2 = face->m_uv2;

          facePacket->uv0.both = uv0;
          facePacket->uv1.both = uv1;
          facePacket->uv2.h.uv = uv2;
        }
        GTE_MFC2(averageZ, 7);
        depth += averageZ;
      }
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT3 *)facePacket;
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT3 *)(facePacket + 1);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's shaded textured quads (POLY_GT4), each drawn twice as
 * Model::DrawFT4Env draws its flat ones, the four colours through the face's
 * pointer. */
void Model::DrawGT4Env(FaceQuadG *face, SVector *points, int count) {
  PacketFT4 *first = (PacketFT4 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 20;

  if (used + count * 9 < gPacketSize) {
    PacketFT4 *packet = first;
    int errorMask = GTE_FLAG_ERRORS;
    FaceQuadG *next = face;
    u32 nextP01;
    u32 nextP23;
    VrmTexture *texture = gEnvMap.m_texture;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (next->m_p01 & 0xFFFF);
    SVector *point1 = points + (next->m_p01 >> 16);
    SVector *point2 = points + (next->m_p23 & 0xFFFF);
    SVector *point3 = points + (next->m_p23 >> 16);
    u16 clut = texture->m_clut;
    u16 tpage = texture->m_tpage + (1 << GPU_DRAW_RATE_SHIFT);

    for (; count != 0; count--) {
      int gteFlags, depth, secondHalf, area;
      u32 flags;
      u32 *colours;
      u32 colour0, colour1, colour2, colour3;
      PacketFT4 *envPacket;
      PacketGT4 *facePacket;
      PacketGT4 *faceOut;
      SVector *thisPoint2;

      gte_ldv3(point0, point1, point3);
      face = next;
      next = face + 1;
      thisPoint2 = point2;
      gte_rtpt_b();
      envPacket = packet;
      facePacket = (PacketGT4 *)(packet + 1);
      {
        u16 envUv0 = point0->pad;
        u16 envUv1 = point1->pad;
        u16 envUv2 = thisPoint2->pad;
        u16 envUv3 = point3->pad;

        faceOut = facePacket;
        packet->uv0.h.uv = envUv0;
        packet->uv1.h.uv = envUv1;
        packet->uv3.h.uv = envUv2;
        packet->uv2.h.uv = envUv3;
      }
      nextP01 = next->m_p01;
      nextP23 = next->m_p23;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + (nextP23 & 0xFFFF);
      point3 = points + (nextP23 >> 16);
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      flags = face->m_flags;
      facePacket->tag = 12 << GPU_TAG_LEN_SHIFT;
      {
        int uv0 = gModelPalette + face->m_uv0;
        int uv1 = face->m_uv1;
        u16 fourthUv = face->m_uv3;
        u16 thirdUv = face->m_uv2;

        facePacket->uv0.both = uv0;
        facePacket->uv1.both = uv1;
        facePacket->uv3.h.uv = fourthUv;
        facePacket->uv2.h.uv = thirdUv;
      }
      GTE_MFC2(area, 24);
      GTE_SWC2(12, 8, faceOut);
      GTE_SWC2(13, 20, faceOut);
      GTE_SWC2(14, 32, faceOut);
      GTE_STSXY3(envPacket, 8, 16, 24);
      GTE_LWC2(0, 0, thisPoint2);
      GTE_LWC2(1, 4, thisPoint2);
      gte_rtps();
      colours = face->m_colours;
      colour0 = colours[0];
      colour1 = colours[1];
      colour2 = colours[2];
      colour3 = colours[3];
      GTE_CFC2(secondHalf, 31);
      if (secondHalf & errorMask) {
        continue;
      }
      GTE_SWC2(14, 44, faceOut);
      GTE_SWC2(14, 32, envPacket);
      if (!((flags >> FaceTri::TWO_SIDED_BIT) & 1)) {
        if (area < 0) {
          gte_nclip_b();
          GTE_MFC2(secondHalf, 24);
          if (secondHalf >= -12) {
            continue;
          }
        }
      }
      gte_avsz4_b();
      {
        int averageZ;

        depth = (int)((flags << 19) & 0xC0000000) >> 25;
        faceOut->rgbc0 = colour0;
        faceOut->rgb1 = colour1;
        faceOut->rgb2 = colour3;
        faceOut->rgb3 = colour2;
        packet->tag = 9 << GPU_TAG_LEN_SHIFT;
        packet->rgbc = ((GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT) |
                       Model::COLOUR_NEUTRAL;
        packet->uv0.h.attr = clut;
        packet->uv1.h.attr = tpage;
        GTE_MFC2(averageZ, 7);
        depth += averageZ;
      }
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT4 *)faceOut;
      {
        int otIndex = depth;

        if (depth >= otLength - 5) {
          otIndex = otLength - 6;
        }
        ADD_PRIM(ot + otIndex, packet);
      }
      packet = (PacketFT4 *)(facePacket + 1);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* Was chunk_54b */

/* The lit sprites (docs/matching/issue-55-langimg-chunk54.md): they matched
 * with unsplit addresses first; split, their light's position is declared small
 * (one la). */

/* A model's vertices lit facing the camera: EnvMap::SetMatrix's sprite matrix
 * (the overlay's texture corners) as the light colour matrix, each vertex's
 * packed normal (three signed bytes) through cc, the colour in its pad. */
void Model::EnvMapUVs(Matrix *model, Vector3 *eye, SVector *points,
                      u32 *normals, int count) {
  VrmTexture *texture = gEnvMap.m_texture;
  Matrix uvMatrix;
  Matrix lightBasis;
  Vector3 side, up, toEye;
  int uSpan, vSpan, uRow0, uRow1, uRow2, vRow0, vRow1, vRow2;
  Vector3 *translation;
  Matrix *uvTarget;

  Vector3 direction = *eye - gEnvMap.m_light;
  toEye.Set(direction);
  toEye.SetExactLength(12);
  direction.Set(0, -ONE, 0);
  side.SetCrossFix(direction, toEye);
  side.Normalize();
  up.SetCrossFix(toEye, side);
  lightBasis.m[0][0] = side.vx;
  lightBasis.m[0][1] = side.vy;
  lightBasis.m[0][2] = side.vz;
  lightBasis.m[1][0] = up.vx;
  lightBasis.m[1][1] = up.vy;
  lightBasis.m[1][2] = up.vz;
  lightBasis.m[2][0] = 0;
  lightBasis.m[2][1] = 0;
  lightBasis.m[2][2] = 0;
  uvTarget = &uvMatrix;
  translation = (Vector3 *)uvMatrix.t;
  lightBasis.Rotate((Vector3 *)model->t, translation);
  *translation += *((Vector3 *)lightBasis.t);
  // A workaround (docs/decomp.md, "Loop-note workarounds"): the call in a
  // do-while (0), without which the two matrices' pointers swap $s0 and $s1
  do {
    model->MulGte(uvTarget);
  } while (0);
  uSpan = texture->m_u3 - texture->m_u0;
  uRow0 = uvMatrix.m[0][0] * uSpan;
  uRow1 = uvMatrix.m[0][1] * uSpan;
  uRow2 = uvMatrix.m[0][2] * uSpan;
  vSpan = texture->m_v3 - texture->m_v0;
  vRow0 = uvMatrix.m[1][0] * vSpan;
  vRow1 = uvMatrix.m[1][1] * vSpan;
  vRow2 = uvMatrix.m[1][2] * vSpan;
  uvMatrix.m[0][0] = uRow0 >> 5;
  uvMatrix.m[0][1] = uRow1 >> 5;
  uvMatrix.m[0][2] = uRow2 >> 5;
  uvMatrix.m[1][0] = vRow0 >> 5;
  uvMatrix.m[1][1] = vRow1 >> 5;
  uvMatrix.m[1][2] = vRow2 >> 5;
  {
    int uCentre = (texture->m_u0 + texture->m_u3) * 8;
    int vCentre = (texture->m_v0 + texture->m_v3) * 8;
    u32 normal;
    int x, y, z;

    GTE_SET_LCM_V(uvTarget);
    GTE_CTC2(uCentre, 13);
    GTE_CTC2(vCentre, 14);
    GTE_CTC2(0, 15);
    GTE_MTC2(-1, 6);
    normal = *normals++;
    x = normal << 24;
    y = (normal << 16) & 0xFF000000;
    z = (normal << 8) & 0xFF000000;
    x >>= 22;
    y >>= 22;
    z >>= 22;
    GTE_SET_IR(x, y, z);
    points--;
    do {
      int colour;

      GTE_CC_1();
      normal = *normals++;
      points++;
      x = normal << 24;
      y = (normal << 16) & 0xFF000000;
      z = (normal << 8) & 0xFF000000;
      x >>= 22;
      y >>= 22;
      z >>= 22;
      GTE_MFC2(colour, 22);
      GTE_SET_IR(x, y, z);
      points->pad = colour;
    } while (--count);
  }
}

void EnvMap::SetMatrix() {
  VrmTexture *texture = gEnvMap.m_texture;

  if (texture) {
    Matrix lightBasis;
    Vector3 side, up, toEye, eyePos;
    Matrix *view;
    int uSpan, vSpan, uRow0, uRow1, uRow2, vRow0, vRow1, vRow2;
    Vector3 *translation;
    Matrix *uvTarget;

    {
      int x = m_model->t[0];
      int y = m_model->t[1];
      int z = m_model->t[2];

      eyePos.vx = x;
      eyePos.vy = y;
      eyePos.vz = z;
    }
    Vector3 direction = eyePos - gEnvMap.m_light;
    toEye.Set(direction);
    toEye.SetExactLength(12);
    direction.Set(0, -ONE, 0);
    side.SetCrossFix(direction, toEye);
    side.Normalize();
    up.SetCrossFix(toEye, side);
    lightBasis.m[0][0] = side.vx;
    lightBasis.m[0][1] = side.vy;
    lightBasis.m[0][2] = side.vz;
    lightBasis.m[1][0] = up.vx;
    lightBasis.m[1][1] = up.vy;
    lightBasis.m[1][2] = up.vz;
    lightBasis.m[2][0] = 0;
    lightBasis.m[2][1] = 0;
    lightBasis.m[2][2] = 0;
    view = m_model;
    translation = (Vector3 *)m_uv.t;
    uvTarget = &m_uv;
    lightBasis.Rotate((Vector3 *)view->t, translation);
    *translation += *((Vector3 *)lightBasis.t);
    view->MulGte(uvTarget);
    uSpan = texture->m_u3 - texture->m_u0;
    uRow0 = m_uv.m[0][0] * uSpan;
    uRow1 = m_uv.m[0][1] * uSpan;
    uRow2 = m_uv.m[0][2] * uSpan;
    vSpan = texture->m_v3 - texture->m_v0;
    vRow0 = m_uv.m[1][0] * vSpan;
    vRow1 = m_uv.m[1][1] * vSpan;
    vRow2 = m_uv.m[1][2] * vSpan;
    m_uv.m[0][0] = uRow0 >> 5;
    m_uv.m[0][1] = uRow1 >> 5;
    m_uv.m[0][2] = uRow2 >> 5;
    m_uv.m[1][0] = vRow0 >> 5;
    m_uv.m[1][1] = vRow1 >> 5;
    m_uv.m[1][2] = vRow2 >> 5;
    {
      int leftU = texture->m_u0;
      int rightU = texture->m_u3;
      int topV = texture->m_v0;
      int bottomV = texture->m_v3;

      uvTarget->t[2] = 0;
      uvTarget->t[0] = (leftU + rightU) * 8;
      uvTarget->t[1] = (topV + bottomV) * 8;
    }
  }
}
