#include "langimg/render.h"
#include "common.h"
#include "langimg/anim.h"
#include "langimg/archive.h"
#include "langimg/backdrop.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/plane.h"
#include "langimg/screen.h"
#include "langimg/spadstack.h"
#include "langimg/strutil.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgpu.h>
#include <libgte.h>

/* The backdrop (the old chunk_64's tail, after the animations' file's deferred
 * inlines; docs/matching/issue-65-langimg-chunk64.md) and chunk_65's head: the
 * renderer's subdivision, to RenderVertex::MidVertex. Its data the colours
 * start; render_vertex.cpp (ProjectVertex, built without delayed branches)
 * and render_world.cpp follow it (docs/source_files.md). */

/* The backdrop's matrix: no rotation, its position seen from the camera scaled
 * by its factors, then moved back by the camera's position. */
void Backdrop::GetMatrix(Matrix *out) {
  Vector3 camPos;
  Vector3 pos;
  int x, y, z;

  camPos.Zero();
  if (gCamera) {
    camPos.Set(gCamera->m_pos);
  }
  x = camPos.vx - m_posX;
  y = camPos.vy - m_posY;
  z = camPos.vz - m_posZ;
  x = MULSHIFT(x, m_scaleXZ, 12);
  y = MULSHIFT(y, m_scaleY, 12);
  z = MULSHIFT(z, m_scaleXZ, 12);
  pos.vx = x * m_mul / m_divXZ;
  pos.vy = y * m_mul / m_divY;
  pos.vz = z * m_mul / m_divXZ;
  pos += camPos;
  {
    int tx = pos.vx;
    int ty = pos.vy;
    int tz = pos.vz;

    out->Identity();
    out->t[0] = tx;
    out->t[1] = ty;
    out->t[2] = tz;
  }
}

// The polygon a of n points clipped against a plane (each point's distance to
// it in m_uvd.h.d, negative on the side kept) into b: the new count. a[n] is
// written, a[0]'s copy, closing the polygon. Where an edge crosses the plane a
// point is made on it with the GTE: t = d0 * 4096 / (d0 - d1) to 1/64 (up for
// a negative d0), the position by INTPL towards the edge's other end, the
// colour and the UVs by DPCS towards that end's (given as the far colour).
// The division is issued with DIV and read with MFLO after the GTE's loads,
// which fill its latency (a C division's mflo follows it: mulshift.h); the
// commands are libgte's _b forms, the code before each filling the GTE's
// two-instruction wait, and gte_nop where nothing does.
extern "C" int ClipPolygonPlane(BackdropClipVertex *a, BackdropClipVertex *b,
                                int n) {
  int count = 0;

  {
    int x = a->m_x, y = a->m_y, z = a->m_z, c = a->m_color, w = a->m_uvd.w;
    a[n].m_x = x;
    a[n].m_y = y;
    a[n].m_z = z;
    a[n].m_color = c;
    a[n].m_uvd.w = w;
  }
  do {
    int d0 = a->m_uvd.h.d;
    int d1 = a[1].m_uvd.h.d;

    if (d0 < 0) {
      int x = a->m_x, y = a->m_y, z = a->m_z, c = a->m_color, w = a->m_uvd.w;

      count++;
      b->m_x = x;
      b->m_y = y;
      b->m_z = z;
      b->m_color = c;
      b->m_uvd.w = w;
      b++;
    }
    if ((d0 ^ d1) < 0) {
      int t;

      d1 = d0 - d1;
      d0 <<= 12;
      DIV(d0, d1);
      {
        int x = a[1].m_x;
        int y = a[1].m_y;
        int z = a[1].m_z;

        GTE_LWC2(9, 0, a);
        GTE_LWC2(10, 4, a);
        GTE_LWC2(11, 8, a);
        GTE_CTC2(x, 21);
        GTE_CTC2(y, 22);
        GTE_CTC2(z, 23);
      }
      MFLO(t);
      if (d0 < 0)
        t += 63;
      t &= ~63;
      GTE_MTC2(t, 8);
      {
        int c0 = a->m_color;
        unsigned int c1 = a[1].m_color;
        int r, g, bl;

        gte_intpl_b();
        r = (c1 << 4) & 0xFF0;
        g = (c1 >> 4) & 0xFF0;
        bl = (c1 >> 12) & 0xFF0;
        GTE_SWC2(9, 0, b);
        GTE_SWC2(10, 4, b);
        GTE_SWC2(11, 8, b);
        GTE_MTC2(c0, 6);
        GTE_CTC2(r, 21);
        GTE_CTC2(g, 22);
        GTE_CTC2(bl, 23);
      }
      {
        unsigned int uv = a[1].m_uvd.h.uv;
        int w = a->m_uvd.w;
        int v;

        gte_dpcs_b();
        v = (uv >> 4) & 0xFF0;
        uv = (uv << 4) & 0xFF0;
        GTE_SWC2(22, 12, b);
        GTE_MTC2(w, 6);
        GTE_CTC2(uv, 21);
        GTE_CTC2(v, 22);
        GTE_CTC2(uv, 23);
        gte_nop();
        count++;
        gte_dpcs_b();
        GTE_SWC2(22, 16, b);
      }
      b++;
    }
    a++;
  } while (--n);
  return count;
}

// Matched from 118 off aligned. What it took: each packet loop's loaded values
// as block locals set once (three per group, each dying once, so local alloc
// gives them $v0, $v1, $a0 and the packet's copy prim $a1, ahead of the loop's
// givs), prim = packet where the original copies it, the fields stored
// through ((BackdropPolyGT3 *)packet)-> and the texture's as uv0, uv1, uv2,
// tpage, clut (which gives loop.c's address givs the original's three
// pointers), ADD_PRIM (no do { } while (0) to weigh prim's uses) and the
// entry's index set at the top of each body (so its addiu is hoisted before the
// length's constant); the face's last two colours in block locals; the plane
// loop's own counter j and its own swap pointer swap; the first point's address
// read in both lwc2s
// (*points), so reload loads it once into $s7 as the original's.

/* A face drawn: its points transformed, clipped against the four planes in the
   scratchpad at BACKDROP_SPAD_PLANES (dropped if all are out), projected and
   drawn as a fan of triangles. */
void Backdrop::DrawFace(BackdropFace *face) {
  BackdropClipVertex clipA[9];
  BackdropClipVertex clipB[9];
  BackdropClipVertex *poly, *spare, *vertex;
  int **points = (int **)(SCRATCHPAD + BACKDROP_SPAD_POINTS);
  u32 flags;
  int count, left, gouraud, x, y, outside, i, dist;
  int *plane;
  int xy;
  u8 *packet;
  int rate, tpage, clut;
  u_long *ot;
  int otIndex;

  flags = face->m_flags;
  count = ((flags >> BACKDROP_FACE_POINTS_SHIFT) & 3) + 1;
  left = count;
  poly = clipA;
  GTE_LWC2(0, 0, *points);
  GTE_LWC2(1, 4, *points);
  do {
    GTE_MVMVA_LV0BK();
    left--;
    points++;
    if (left) {
      int *next = *points;
      x = next[0];
      y = next[1];
    }
    GTE_SWC2(9, 0, poly);
    GTE_SWC2(10, 4, poly);
    GTE_SWC2(11, 8, poly);
    GTE_MTC2(x, 0);
    GTE_MTC2(y, 1);
    poly++;
  } while (left);

  clipA[0].m_uvd.h.uv = face->m_uv0;
  clipA[1].m_uvd.h.uv = face->m_uv1;
  clipA[2].m_uvd.h.uv = face->m_uv2;
  clipA[3].m_uvd.h.uv = face->m_uv3;
  gouraud = flags & BackdropFace::FLAG_GOURAUD;
  if (gouraud) {
    int *colour = face->m_colors;
    int colour0 = colour[0];
    int colour1 = colour[1];
    clipA[0].m_color = colour0 & ~(GPU_QUAD << GPU_CODE_SHIFT);
    clipA[1].m_color = colour1 & ~(GPU_QUAD << GPU_CODE_SHIFT);
    {
      int colour2 = colour[2];
      int colour3 = colour[3];
      clipA[2].m_color = colour2 & ~(GPU_QUAD << GPU_CODE_SHIFT);
      clipA[3].m_color = colour3 & ~(GPU_QUAD << GPU_CODE_SHIFT);
    }
  } else {
    int colour = face->m_color & ~(GPU_QUAD << GPU_CODE_SHIFT);
    clipA[0].m_color = colour;
    clipA[1].m_color = colour;
    clipA[2].m_color = colour;
    clipA[3].m_color = colour;
  }

  poly = clipA;
  spare = clipB;
  i = 4;
  plane = (int *)(SCRATCHPAD + BACKDROP_SPAD_PLANES);
  do {
    int planeZ;
    y = plane[0];
    planeZ = plane[1];
    GTE_CTC2(y, 16);
    GTE_CTC2(planeZ, 17);
    int j = count;
    outside = 0;
    vertex = poly;
    do {
      GTE_LWC2(9, 0, vertex);
      GTE_LWC2(10, 4, vertex);
      GTE_LWC2(11, 8, vertex);
      j--;
      vertex++;
      GTE_MVMVA_B(1, 2, 3, 3, 0);
      GTE_MFC2(dist, 25);
      vertex[-1].m_uvd.h.d = dist;
      if (dist < 0) {
        outside++;
      }
    } while (j);
    if (!outside) {
      return;
    }
    if (outside != count) {
      count = ClipPolygonPlane(poly, spare, count);
      if (!count) {
        return;
      }
      BackdropClipVertex *swap = poly;
      poly = spare;
      spare = swap;
    }
    plane += 2;
  } while (--i);

  spare = poly;
  i = count;
  xy = (u16)poly->m_x + (poly->m_y << 16);
  do {
    GTE_MTC2(xy, 0);
    GTE_LWC2(1, 8, spare);
    gte_rtps();
    i--;
    xy = (u16)spare[1].m_x + (spare[1].m_y << 16);
    GTE_SWC2(14, 0, spare);
    spare++;
  } while (i);

  spare = poly;
  poly++;
  count -= 2;
  rate = (int)(flags << 19) >> 30;
  packet = gPacketNext;
  tpage = face->m_tpage;
  clut = face->m_clut;
  ot = gOt;
  if (flags & BackdropFace::FLAG_TEXTURED) {
    if (gouraud) {
      do {
        u8 *prim;
        otIndex = rate + BACKDROP_OT_FACES;
        ((BackdropPolyGT3 *)packet)->len =
            sizeof(BackdropPolyGT3) / sizeof(u_long) - 1;
        {
          int word0 = spare->m_color;
          int word1 = poly[0].m_color;
          int word2 = poly[1].m_color;
          ((BackdropPolyGT3 *)packet)->c0 = word0;
          ((BackdropPolyGT3 *)packet)->c1 = word1;
          ((BackdropPolyGT3 *)packet)->c2 = word2;
        }
        {
          int word0 = spare->m_x;
          int word1 = poly[0].m_x;
          int word2 = poly[1].m_x;
          ((BackdropPolyGT3 *)packet)->xy0 = word0;
          ((BackdropPolyGT3 *)packet)->xy1 = word1;
          ((BackdropPolyGT3 *)packet)->xy2 = word2;
        }
        {
          int word0 = spare->m_uvd.w;
          int word1 = poly[0].m_uvd.w;
          int word2 = poly[1].m_uvd.w;
          prim = packet;
          ((BackdropPolyGT3 *)packet)->uv0 = word0;
          ((BackdropPolyGT3 *)packet)->uv1 = word1;
          ((BackdropPolyGT3 *)packet)->uv2 = word2;
        }
        ((BackdropPolyGT3 *)packet)->tpage = tpage;
        ((BackdropPolyGT3 *)packet)->clut = clut;
        packet += sizeof(BackdropPolyGT3);
        ADD_PRIM(&ot[otIndex], prim);
        poly++;
      } while (--count);
    } else {
      do {
        u8 *prim;
        otIndex = rate + BACKDROP_OT_FACES;
        ((BackdropPolyFT3 *)packet)->len =
            sizeof(BackdropPolyFT3) / sizeof(u_long) - 1;
        ((BackdropPolyFT3 *)packet)->c0 = spare->m_color;
        {
          int word0 = spare->m_x;
          int word1 = poly[0].m_x;
          int word2 = poly[1].m_x;
          ((BackdropPolyFT3 *)packet)->xy0 = word0;
          ((BackdropPolyFT3 *)packet)->xy1 = word1;
          ((BackdropPolyFT3 *)packet)->xy2 = word2;
        }
        {
          int word0 = spare->m_uvd.w;
          int word1 = poly[0].m_uvd.w;
          int word2 = poly[1].m_uvd.w;
          prim = packet;
          ((BackdropPolyFT3 *)packet)->uv0 = word0;
          ((BackdropPolyFT3 *)packet)->uv1 = word1;
          ((BackdropPolyFT3 *)packet)->uv2 = word2;
        }
        ((BackdropPolyFT3 *)packet)->tpage = tpage;
        ((BackdropPolyFT3 *)packet)->clut = clut;
        packet += sizeof(BackdropPolyFT3);
        ADD_PRIM(&ot[otIndex], prim);
        poly++;
      } while (--count);
    }
  } else {
    if (gouraud) {
      do {
        u8 *prim;
        otIndex = rate + BACKDROP_OT_FACES;
        ((BackdropPolyG3 *)packet)->len =
            sizeof(BackdropPolyG3) / sizeof(u_long) - 1;
        {
          int word0 = spare->m_color;
          int word1 = poly[0].m_color;
          int word2 = poly[1].m_color;
          prim = packet;
          ((BackdropPolyG3 *)packet)->c0 = word0;
          ((BackdropPolyG3 *)packet)->c1 = word1;
          ((BackdropPolyG3 *)packet)->c2 = word2;
        }
        {
          int word0 = spare->m_x;
          int word1 = poly[0].m_x;
          int word2 = poly[1].m_x;
          ((BackdropPolyG3 *)packet)->xy0 = word0;
          ((BackdropPolyG3 *)packet)->xy1 = word1;
          ((BackdropPolyG3 *)packet)->xy2 = word2;
        }
        packet += sizeof(BackdropPolyG3);
        ADD_PRIM(&ot[otIndex], prim);
        poly++;
      } while (--count);
    } else {
      do {
        u8 *prim;
        otIndex = rate + BACKDROP_OT_FACES;
        ((BackdropPolyF3 *)packet)->len =
            sizeof(BackdropPolyF3) / sizeof(u_long) - 1;
        ((BackdropPolyF3 *)packet)->c0 = poly[0].m_color;
        {
          int word0 = spare->m_x;
          int word1 = poly[0].m_x;
          int word2 = poly[1].m_x;
          prim = packet;
          ((BackdropPolyF3 *)packet)->xy0 = word0;
          ((BackdropPolyF3 *)packet)->xy1 = word1;
          ((BackdropPolyF3 *)packet)->xy2 = word2;
        }
        packet += sizeof(BackdropPolyF3);
        ADD_PRIM(&ot[otIndex], prim);
        poly++;
      } while (--count);
    }
  }
  gPacketNext = packet;
}

// vrm.h's (uninitialized: this file's .sbss, docs/data_map.md ".bss")
int gUnreadVrmWord0, gUnreadVrmWord1, gUnreadVrmWord2, gUnreadVrmWord3,
    gUnreadVrmWord4;
VrmChunk *gVrmChunks;
char *gVrmData;
int gVrmChunkCount;
int gUnreadVrmWord5;

/* The file's data starts with the four colours a header's unused table gives
 * each file that includes it, then gRndSplitLength, which only render_world.cpp
 * (the old chunk_66) reads, before the subdivision's tables (defined at the
 * end); render_world.cpp's data follows (docs/data_map.md;
 * docs/matching/issue-66-langimg-chunk65.md, issue-67-langimg-chunk66.md). */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int gRndSplitLength = 80;
// A word after it nothing reads
static int sRndSplitUnused UNUSED = 0x400100;

extern s8 gSubdivTriTurns[];  // by the new vertices: the turns
extern s8 gSubdivTriSplit[];  // and the split
extern s8 gSubdivQuadTurns[]; // the same for four vertices
extern s8 gSubdivQuadSplit[];

/* The player's backdrop drawn behind everything (the ordering table's entries
 * BACKDROP_OT_OFFSET_BACK to BACKDROP_OT_SCREEN, past the depths'): the GTE's
 * projection offset and distance set for its view, the draw offset moved, its
 * matrix (Backdrop::GetMatrix), the camera's rotation turned and its y row
 * flipped (scaled by the lens) when the bike's 0x320 is set, its model's points
 * projected into the scratchpad with their clip flags, its planes copied there,
 * the light matrix set from the rotation and the faces drawn by kind; then
 * everything put back, and the screen filled with the run's colour first (a
 * tile, half height if half). The bike's 0x320 is RaceEntry::m_cockpitView. */
void Backdrop::Draw(int player, int half) {
  DVECTOR offset;
  DVECTOR base;
  Matrix mat;

  if (m_object) {
    int projDist, offsetX, offsetY;
    RaceEntry *entry;
    int index;
    Model *model;
    ModelMesh *mesh;
    SVector *points;

    m_player = player;
    GTE_CFC2(projDist, 26);
    GTE_CTC2(m_projDist[player], 26);
    GTE_CFC2(offsetX, 24);
    GTE_CFC2(offsetY, 25);
    GTE_CTC2(FIXED16(0.5), 24); // OFX, OFY: half a pixel, the screen's
    GTE_CTC2(FIXED16(0.5), 25); // offset comes from the draw offset
    base.vx = 0;
    base.vy = (u8)gDrawBuffer << 8;
    offset = base;
    SetDrawOffset((DR_OFFSET *)gPacketNext, (u_short *)&offset);
    ADD_PRIM(gOt + BACKDROP_OT_OFFSET_BACK, gPacketNext);
    gPacketNext += sizeof(DR_OFFSET);
    GetMatrix(&mat);
    Camera::SetGteMatrix(&mat, m_scale);
    {
      CModuleMr3 *module = gRace;
      Race *race;

      index = module->m_playerEntry[player];
      race = module->m_race;
      entry = 0;
      if (index >= 0) {
        entry = &race->m_entries[index];
      }
    }
    if (entry->m_cockpitView) {
      Matrix turn;
      Matrix *turnRef = &turn;

      turn.m[0][0] = ONE;
      turn.m[1][0] = 0;
      turn.m[0][1] = 0;
      turn.m[2][0] = 0;
      turn.m[0][2] = 0;
      {
        Matrix composed;
        int cosine =
            rcossin_tbl[80][1]; // the cockpit's tilt, 80/4096 of a turn
        Camera *cam = gCamera;
        int sine = rcossin_tbl[80][0];

        turn.m[2][2] = cosine;
        turn.m[1][1] = cosine;
        turn.m[1][2] = -sine;
        turn.m[2][1] = sine;
        composed.Compose(turnRef, &cam->m_matrix);
      }
      {
        Matrix view;

        turnRef->Mul(&gCamera->m_matrix, &view);
        {
          CameraLens *lens = gCamera->m_lens;

          if (lens) {
            view.m[1][0] = MULSHIFT((int)view.m[1][0], lens->m_yScale, 12);
            view.m[1][1] = MULSHIFT((int)view.m[1][1], lens->m_yScale, 12);
            view.m[1][2] = MULSHIFT((int)view.m[1][2], lens->m_yScale, 12);
            view.t[1] = MULSHIFT(view.t[1], lens->m_yScale, 12);
          }
        }
        view.m[1][0] = -view.m[1][0];
        view.m[1][1] = -view.m[1][1];
        view.m[1][2] = -view.m[1][2];
        GTE_SET_ROT_V(&view);
      }
    }
    {
      Cobjet *object = m_object;
      int lod;

      index = object->m_lodCount;
      lod = 0;
      if (index <= 0) {
        lod = index - 1;
      }
      object->m_lod = lod;
      model = gModels->m_items[object->m_lods[lod]];
    }
    mesh = model->m_mesh;
    points = mesh->m_points;
    if (mesh->m_faceCount) {
      int left = mesh->m_pointCount;
      SVector *point = points;
      u8 *clip;
      int *planeWords;
      int run;
      BackdropFace *face;
      Model *runModel;

      GTE_LWC2(0, 0, point);
      GTE_LWC2(1, 4, point);
      point++;
      clip = (u8 *)(SCRATCHPAD + BACKDROP_SPAD_CLIP) - 1;
      do {
        int xy, z, gteFlags;

        gte_rtps_b();
        xy = *(int *)&point->vx;
        z = (u16)point->vz;
        point++;
        clip++;
        left--;
        GTE_CFC2(gteFlags, 31);
        GTE_MTC2(xy, 0);
        GTE_MTC2(z, 1);
        *clip = (gteFlags >> RENDER_VERTEX_PROJ_SHIFT) &
                RENDER_VERTEX_PROJ_OFF_SCREEN;
      } while (left);
      planeWords = (int *)(SCRATCHPAD + BACKDROP_SPAD_PLANES);
      {
        int plane;

        for (plane = 0; plane < 5; plane++) {
          if (plane != 1) {
            planeWords[0] = ((m_planes[0][plane].vx >> 14) & 0xFFFF) +
                            ((m_planes[0][plane].vy >> 14) << 16);
            planeWords[1] = m_planes[0][plane].vz >> 14;
            planeWords += 2;
          }
        }
      }
      GTE_LIGHT_FROM_RT();
      face = (BackdropFace *)mesh->m_faces;
      run = 0;
      // The faces through a copy of the model's pointer, the loop in a
      // do { } while (0): global alloc's order then gives the list's
      // address and the view, the model and the planes' constant 1, the
      // original's registers (a workaround).
      runModel = model;
      do {
        for (; run < MODEL_MAX_RUNS; run++) {
          int code = runModel->m_codes[run];
          int kind;

          if (!code) {
            break;
          }
          kind = code & MODEL_CODE_KIND_MASK;
          code >>= MODEL_CODE_COUNT_SHIFT;
          switch (kind - Model::KIND_F3) {
          case Model::KIND_F3 - Model::KIND_F3:
          case Model::KIND_G3 - Model::KIND_F3:
          case Model::KIND_FT3 - Model::KIND_F3:
          case Model::KIND_GT3 - Model::KIND_F3:
            DrawTris(points, face, code);
            break;
          case Model::KIND_F4 - Model::KIND_F3:
          case Model::KIND_G4 - Model::KIND_F3:
          case Model::KIND_FT4 - Model::KIND_F3:
          case Model::KIND_GT4 - Model::KIND_F3:
            DrawQuads(points, face, code);
            break;
          }
          face += code;
        }
      } while (0);
    }
    offset.vx += offsetX >> 16;
    offset.vy += offsetY >> 16;
    SetDrawOffset((DR_OFFSET *)gPacketNext, (u_short *)&offset);
    ADD_PRIM(gOt + BACKDROP_OT_SCREEN, gPacketNext);
    gPacketNext += sizeof(DR_OFFSET);
    GTE_CTC2(offsetX, 24);
    GTE_CTC2(offsetY, 25);
    GTE_CTC2(projDist, 26);
  }
  {
    PacketTile *tile = (PacketTile *)gPacketNext;
    Screen *screen;
    int height;

    tile->rgbc.both = gRace->m_race->m_settings->m_bgRgb; // the screen's colour
    screen = gScreen;
    {
      int value = screen->w;
      tile->w = value;
    }
    height = screen->h;
    tile->h = height;
    {
      int value = screen->x;
      tile->x0 = value;
    }
    {
      int value = screen->y;
      tile->y0 = value;
    }
    if (half) {
      tile->h = (short)height / 2;
    }
    tile->tag = 3 << GPU_TAG_LEN_SHIFT;
    tile->rgbc.b.code = GPU_TILE;
    ADD_PRIM(gOt + BACKDROP_OT_SCREEN, gPacketNext);
    gPacketNext += sizeof(PacketTile);
  }
}

/* The count faces of three points drawn: each point's vertex put in the
 * scratchpad, and the face drawn unless all three are clipped by one plane.
 * The pointer starts one face before the first, the third index is read
 * through a cast (through the union's u16 its load came after the first
 * store), and the clip flags are read into locals before they're and-ed. */
void Backdrop::DrawTris(SVector *points, BackdropFace *face, int count) {
  int i = count;
  u8 *clip = (u8 *)(SCRATCHPAD + BACKDROP_SPAD_CLIP);

  face--;
  for (; i; i--) {
    int i0, i1, i2;
    int clip0, clip1, clip2;

    face++;
    i1 = face->m_p01;
    // m_p2 read through the word's address: face->m_p2 schedules the load
    // elsewhere (the build differs)
    i2 = *(u16 *)&face->m_p2w;
    i0 = i1 & 0xFFFF;
    i1 >>= 16;

    ((SVector **)(SCRATCHPAD + BACKDROP_SPAD_POINTS))[0] = &points[i0];
    ((SVector **)(SCRATCHPAD + BACKDROP_SPAD_POINTS))[1] = &points[i1];
    ((SVector **)(SCRATCHPAD + BACKDROP_SPAD_POINTS))[2] = &points[i2];
    clip0 = clip[i0];
    clip1 = clip[i1];
    clip2 = clip[i2];
    if (!(clip0 & clip1 & clip2)) {
      DrawFace(face);
    }
  }
}

/* As DrawTris, with four points. */
void Backdrop::DrawQuads(SVector *points, BackdropFace *face, int count) {
  int i = count;
  u8 *clip = (u8 *)(SCRATCHPAD + BACKDROP_SPAD_CLIP);

  face--;
  for (; i; i--) {
    int i0, i1, i2, i3;
    int clip0, clip1, clip2, clip3;

    face++;
    i1 = face->m_p01;
    i3 = face->m_p2w;
    i0 = i1 & 0xFFFF;
    i1 >>= 16;
    i2 = i3 & 0xFFFF;
    i3 >>= 16;

    ((SVector **)(SCRATCHPAD + BACKDROP_SPAD_POINTS))[0] = &points[i0];
    ((SVector **)(SCRATCHPAD + BACKDROP_SPAD_POINTS))[1] = &points[i1];
    ((SVector **)(SCRATCHPAD + BACKDROP_SPAD_POINTS))[2] = &points[i2];
    ((SVector **)(SCRATCHPAD + BACKDROP_SPAD_POINTS))[3] = &points[i3];
    clip0 = clip[i0];
    clip1 = clip[i1];
    clip2 = clip[i2];
    clip3 = clip[i3];
    if (!(clip0 & clip1 & clip2 & clip3)) {
      DrawFace(face);
    }
  }
}

/* A view's five planes from a projection of its own. The projection's body
 * is CameraLens::Update's written out: as an inline function GCC called it. The
 * angle is read back from the projection, as chunk_06's Frustum::Transform does
 * (from a register, GCC folds the / 2 into ratan2's * 2). */
void Backdrop::SetView(int player, Screen *screen, int baseFov) {
  CameraLens lensData;
  CameraLens *lens = &lensData;
  int yScale, focal, halfFov, lodScale, halfVFov;

  lens->m_far = 200;
  lens->m_near = 150;
  lens->m_otLength = 2048;
  lens->m_aspectNum = 55;
  lens->m_width = 512;
  lens->m_aspectDen = 76;
  lens->m_height = 256;
  lens->m_baseFov = DEGREES(60); // 0x2AA, the division's truncation
  lens->m_fov = DEGREES(60);
  lens->m_aspectScale = ONE;
  lens->Update();
  lens->m_baseFov = baseFov;
  lens->m_width = screen->w;
  lens->m_height = screen->h;
  yScale = lens->m_aspectNum * lens->m_aspectScale / lens->m_aspectDen;
  lens->m_curFar = lens->m_far;
  lens->m_curNear = lens->m_near;
  lens->m_curWidth = lens->m_width;
  lens->m_curHeight = lens->m_height;
  lens->m_curFov = lens->m_fov;
  lens->m_yScale = yScale;
  focal = (lens->m_width << 12) / (gTanTable[(lens->m_fov / 2) & 0xFFF] * 2);
  lens->m_focal = focal;
  lens->m_vFov = ratan2(lens->m_height << 12, focal * (yScale << 1)) * 2;
  halfFov = (lens->m_curFov / 2) & 0xFFF;
  lodScale =
      (gTanTable[halfFov] << 8) / gTanTable[(lens->m_baseFov / 2) & 0xFFF];
  m_projDist[player] = lens->m_focal;
  m_planes[player][0].Set(-rcossin_tbl[halfFov][1] << 14, 0,
                          -rcossin_tbl[halfFov][0] << 14);
  m_planes[player][1].Set(0, 0, -ONE << 14);
  m_planes[player][2].Set(rcossin_tbl[halfFov][1] << 14, 0,
                          -rcossin_tbl[halfFov][0] << 14);
  halfVFov = (lens->m_vFov / 2) & 0xFFF;
  m_planes[player][3].Set(0, -rcossin_tbl[halfVFov][1] << 14,
                          -rcossin_tbl[halfVFov][0] << 14);
  m_planes[player][4].Set(0, rcossin_tbl[halfVFov][1] << 14,
                          -rcossin_tbl[halfVFov][0] << 14);
  lens->m_yScaleSq = (lens->m_yScale * lens->m_yScale) >> 16;
  lens->m_lodScale = lodScale;
}

void CameraLens::Update() {
  int yScale = m_aspectNum * m_aspectScale / m_aspectDen;
  int focal;

  m_curFar = m_far;
  m_curNear = m_near;
  m_curWidth = m_width;
  m_curFov = m_fov;
  m_curHeight = m_height;
  m_yScale = yScale;
  focal = (m_width << 12) / (gTanTable[(m_fov / 2) & 0xFFF] * 2);
  m_focal = focal;
  m_vFov = ratan2(m_height << 12, focal * (yScale << 1)) * 2;
  m_yScaleSq = (m_yScale * m_yScale) >> 16;
  m_lodScale = (gTanTable[(m_curFov / 2) & 0xFFF] << 8) /
               gTanTable[(m_baseFov / 2) & 0xFFF];
}

// The original moves v2 into $a2 again for RenderVertex::FaceOnScreen
// (CLOBBER_REG: GCC sees it's still there and drops the move) and sets split
// after the prologue's stores (DELAY_SLOT_BARRIER).
void RenderVertex::SubdivTri(RenderVertex *v0, RenderVertex *v1,
                             RenderVertex *v2) {
  register RenderState *state asm("$25");
  int split;
  RenderVertex *savedFree;
  RenderVertex *mid01, *mid12, *mid20;
  u8 flag0, flag1, flag2;
  int all;
  s8 any;
  int turns;

  DELAY_SLOT_BARRIER();
  split = 0;
  savedFree = state->m_freeVtx;
  state->m_subdivLeft--;
  flag0 = v0->m_uvBytes[3];
  flag1 = v1->m_uvBytes[3];
  flag2 = v2->m_uvBytes[3];
  all = flag2 & (flag0 & flag1);
  any = flag2 | (flag0 | flag1);
  if (all) {
    goto done;
  }
  CLOBBER_REG("$6");
  if (!any && !v0->FaceOnScreen(v1, v2, v2)) {
    goto done;
  }
  if (!state->m_subdivLeft) {
    goto draw;
  }
  mid01 = v0->SplitEdge(v1);
  if (mid01) {
    split = 1;
  }
  mid12 = v1->SplitEdge(v2);
  if (mid12) {
    split += 2;
  }
  mid20 = v2->SplitEdge(v0);
  if (mid20) {
    split += 4;
  }
  if (!split) {
    goto draw;
  }
  split--;
  turns = gSubdivTriTurns[split];
  split = gSubdivTriSplit[split];
  if (turns) {
    do {
      RenderVertex *rotated = v0;

      v0 = v1;
      v1 = v2;
      v2 = rotated;
      rotated = mid01;
      mid01 = mid12;
      mid12 = mid20;
      mid20 = rotated;
    } while (--turns);
  }
  switch (split) {
  case 0:
    RenderVertex::SubdivTri(v0, mid01, v2);
    RenderVertex::SubdivTri(mid01, v1, v2);
    goto done;
  case 1:
    RenderVertex::SubdivQuad(v0, mid01, mid12, v2);
    RenderVertex::SubdivTri(mid01, v1, mid12);
    goto done;
  case 2:
    RenderVertex::SubdivTri(mid01, v1, mid12);
    RenderVertex::SubdivTri(mid01, mid20, v0);
    RenderVertex::SubdivTri(mid01, mid12, mid20);
    RenderVertex::SubdivTri(mid12, v2, mid20);
    goto done;
  }
draw:
  v0->DrawQuad(v1, v2, v0);
done:
  state->m_freeVtx = savedFree;
  state->m_subdivLeft++;
}

// The original moves v3 into $a3 again for RenderVertex::FaceOnScreen
// (CLOBBER_REG: GCC sees it's still there and drops the move) and makes its
// last stores before the epilogue's loads (DELAY_SLOT_BARRIER).
void RenderVertex::SubdivQuad(RenderVertex *v0, RenderVertex *v1,
                              RenderVertex *v2, RenderVertex *v3) {
  register RenderState *state asm("$25");
  int split;
  RenderVertex *savedFree;
  RenderVertex *mid01, *mid12, *mid23, *mid30, *centre;
  int all;
  s8 any;
  int turns;

  split = 0;
  savedFree = state->m_freeVtx;
  state->m_subdivLeft--;
  all = v3->m_uvBytes[3] &
        (v2->m_uvBytes[3] & (v0->m_uvBytes[3] & v1->m_uvBytes[3]));
  any = v3->m_uvBytes[3] |
        (v2->m_uvBytes[3] | (v0->m_uvBytes[3] | v1->m_uvBytes[3]));
  if (all) {
    goto done;
  }
  CLOBBER_REG("$7");
  if (!any && !v0->FaceOnScreen(v1, v2, v3)) {
    goto done;
  }
  if (!state->m_subdivLeft) {
    goto draw;
  }
  mid01 = v0->SplitEdge(v1);
  if (mid01) {
    split = 1;
  }
  mid12 = v1->SplitEdge(v2);
  if (mid12) {
    split += 2;
  }
  mid23 = v2->SplitEdge(v3);
  if (mid23) {
    split += 4;
  }
  mid30 = v3->SplitEdge(v0);
  if (mid30) {
    split += 8;
  }
  if (!split) {
    goto draw;
  }
  split--;
  turns = gSubdivQuadTurns[split];
  split = gSubdivQuadSplit[split];
  if (turns) {
    do {
      centre = v0;
      v0 = v1;
      v1 = v2;
      v2 = v3;
      v3 = centre;
      centre = mid01;
      mid01 = mid12;
      mid12 = mid23;
      mid23 = mid30;
      mid30 = centre;
    } while (--turns);
  }
  if (split != 2) {
    centre = state->m_freeVtx++;
    v0->MidVertex(v2, centre);
  }
  switch (split) {
  case 0:
    RenderVertex::SubdivTri(centre, v2, v3);
    RenderVertex::SubdivQuad(v0, mid01, centre, v3);
    RenderVertex::SubdivQuad(mid01, v1, v2, centre);
    goto done;
  case 1:
    RenderVertex::SubdivQuad(v0, mid01, centre, v3);
    RenderVertex::SubdivQuad(mid01, v1, mid12, centre);
    RenderVertex::SubdivQuad(centre, mid12, v2, v3);
    goto done;
  case 2:
    RenderVertex::SubdivQuad(v0, mid01, mid23, v3);
    RenderVertex::SubdivQuad(mid01, v1, v2, mid23);
    goto done;
  case 3:
    RenderVertex::SubdivTri(centre, v0, mid01);
    RenderVertex::SubdivTri(centre, v3, v0);
    RenderVertex::SubdivTri(centre, mid23, v3);
    RenderVertex::SubdivQuad(mid01, v1, mid12, centre);
    RenderVertex::SubdivQuad(centre, mid12, v2, mid23);
    goto done;
  case 4:
    RenderVertex::SubdivQuad(v0, mid01, centre, mid30);
    RenderVertex::SubdivQuad(mid01, v1, mid12, centre);
    RenderVertex::SubdivQuad(mid30, centre, mid23, v3);
    RenderVertex::SubdivQuad(centre, mid12, v2, mid23);
    goto done;
  }
draw:
  v0->DrawQuad(v1, v2, v3);
done:
  state->m_freeVtx = savedFree;
  state->m_subdivLeft++;
  DELAY_SLOT_BARRIER();
}

/* A face's screen bounds tested against the renderer's: 0 when it's wholly
 * outside them. The last test's failure is a goto to a return 0 of its own
 * (with a return, GCC folds the test into slt/xori), and the original keeps
 * the return 1 out of that branch's delay slot: DELAY_SLOT_BARRIER. */
int RenderVertex::FaceOnScreen(RenderVertex *v1, RenderVertex *v2,
                               RenderVertex *v3) {
  register RenderState *state asm("$25");
  int minX, maxX, minY, maxY;

  minX = maxX = m_screen[0];
  if (v1->m_screen[0] < minX) {
    minX = v1->m_screen[0];
  }
  if (maxX < v1->m_screen[0]) {
    maxX = v1->m_screen[0];
  }
  if (v2->m_screen[0] < minX) {
    minX = v2->m_screen[0];
  }
  if (maxX < v2->m_screen[0]) {
    maxX = v2->m_screen[0];
  }
  if (v3->m_screen[0] < minX) {
    minX = v3->m_screen[0];
  }
  if (maxX < v3->m_screen[0]) {
    maxX = v3->m_screen[0];
  }
  if (maxX >= state->m_x0 && state->m_x1 >= minX) {
    minY = maxY = m_screen[1];
    if (v1->m_screen[1] < minY) {
      minY = v1->m_screen[1];
    }
    if (maxY < v1->m_screen[1]) {
      maxY = v1->m_screen[1];
    }
    if (v2->m_screen[1] < minY) {
      minY = v2->m_screen[1];
    }
    if (maxY < v2->m_screen[1]) {
      maxY = v2->m_screen[1];
    }
    if (v3->m_screen[1] < minY) {
      minY = v3->m_screen[1];
    }
    if (maxY < v3->m_screen[1]) {
      maxY = v3->m_screen[1];
    }
    if (maxY < state->m_y0) {
      return 0;
    }
    if (state->m_y1 < minY) {
      goto none;
    }
    DELAY_SLOT_BARRIER();
    return 1;
  }
  return 0;
none:
  return 0;
}

/* An edge split: a new vertex from the pool when its length on the screen,
 * less the nearer depth's share, is over the state's 0x22 (always, when either
 * end is flagged). The default length is set after a barrier
 * (DELAY_SLOT_BARRIER): before the prologue's stores, it moved the vertices'
 * copies into other registers. */
RenderVertex *RenderVertex::SplitEdge(RenderVertex *other) {
  register RenderState *state asm("$25");
  int length;

  DELAY_SLOT_BARRIER();
  length = RENDER_VERTEX_SPLIT_ALWAYS;
  if (!m_uvSigned[3] && !other->m_uvSigned[3]) {
    int dx = m_screen[0] - other->m_screen[0];
    int dy = m_screen[1] - other->m_screen[1];
    int z = m_zDepth[1];

    if (other->m_zDepth[1] < z) {
      z = other->m_zDepth[1];
    }
    if (dx < 0) {
      dx = -dx;
    }
    if (dy < 0) {
      dy = -dy;
    }
    length = dx + dy + (dy >> 1) - (z >> 7);
  }
  if (state->m_splitLength < length) {
    RenderVertex *mid = state->m_freeVtx++;

    MidVertex(other, mid);
    return mid;
  }
  return 0;
}

/* The vertex halfway between it and other: its position projected (the screen
 * position at 0x0C, the depth at 6), its colours averaged, and its flags at
 * 0x11 and 0x13 set from the GTE's (RENDER_VERTEX_FLAGGED when any of their
 * bits is set). The barrier at the top (DELAY_SLOT_BARRIER, as in
 * RenderVertex::SplitEdge) keeps the copy of mid out of $a2 first: sched1
 * otherwise moves it down to mid's first use and the pitch y can't take $a2.
 * The depth's sum in a variable of its own, halved after the pitch, keeps it
 * one local ($t0) loaded fifth. */
void RenderVertex::MidVertex(RenderVertex *other, RenderVertex *mid) {
  int x, y;
  u32 uv, otherUv, colour, otherColour;
  u32 projFlags, gteFlags;
  int depth;

  DELAY_SLOT_BARRIER();
  x = (m_pos[0] + other->m_pos[0]) >> 1;
  y = (m_pos[1] + other->m_pos[1]) >> 1;
  int z = m_zDepth[0] + other->m_zDepth[0];
  y <<= 16;
  x &= 0xFFFF;
  y += x;
  z >>= 1;
  GTE_MTC2(y, 0);
  GTE_MTC2(z, 1);
  gte_rtps();
  uv = m_uv;
  otherUv = other->m_uv;
  colour = m_colour;
  otherColour = other->m_colour;
  mid->m_posWord = y;
  mid->m_zDepth[0] = z;
  mid->m_uv = (uv + otherUv) >> 1;
  mid->m_colour =
      ((colour + otherColour) & 0xFEFEFE) >> 1; // each byte's low bit dropped
  GTE_CFC2(gteFlags, 31);
  projFlags = gteFlags >> RENDER_VERTEX_PROJ_SHIFT;
  GTE_SWC2(14, 0xC, mid);
  GTE_MFC2(depth, 19);
  mid->m_zDepth[1] = depth;
  if ((int)(projFlags & RENDER_VERTEX_PROJ_OFF_SCREEN) > 0) {
    mid->m_uvBytes[1] = RENDER_VERTEX_FLAGGED;
  } else {
    mid->m_uvBytes[1] = 0;
  }
  if ((int)(projFlags & RENDER_VERTEX_PROJ_BAD_DEPTH) > 0) {
    mid->m_uvBytes[3] = RENDER_VERTEX_FLAGGED;
  } else {
    mid->m_uvBytes[3] = 0;
  }
  DELAY_SLOT_BARRIER();
}

/* The subdivisions' tables, this file's .data (0x800C8D5C) */
s8 gSubdivTriTurns[8] = {0, 1, 0, 2, 2, 1, 0, 0};
s8 gSubdivTriSplit[8] = {0, 0, 1, 0, 1, 1, 2, 0};
s8 gSubdivQuadTurns[16] = {0, 1, 0, 2, 0, 1, 0, 3, 3, 1, 3, 2, 2, 1, 0, 0};
s8 gSubdivQuadSplit[16] = {0, 0, 1, 0, 2, 1, 3, 0, 1, 2, 3, 1, 3, 3, 4, 0};
