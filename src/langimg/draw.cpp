#include "common.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"
#include "langimg/mesh.h"
#include "langimg/screen.h"
#include "langimg/spadstack.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libapi.h>
#include <libgpu.h>
#include <libgte.h>

/* The drawing code: a model's meshes and faces drawn through the GTE, by kind
 * of primitive. One original file (docs/source_files.md), built as two objects
 * for their flags: this one (the old chunk_52a, 52b, 53 and 54,
 * -fmove-all-movables) and chunk_54c (the rest, to its static initializer). Its
 * data is the old chunk_53's (0x800C88FC), the drawing loops by kind.
 * (docs/matching/issue-53-langimg-chunk52.md) */

// The camera times matrix (its translation through the camera first) as an
// inline taking the camera, with `view = &combined` after it: the parameter's
// copy to $a0 goes in the first call's delay slot.
inline void Matrix::ViewOf(Matrix *matrix, Matrix *out) {
  Rotate(matrix->Trans(), out->Trans());
  *out->Trans() += *((Vector3 *)t);
  matrix->MulGte(out);
}

/* Guests at the head of the models' drawing: the camera's GTE matrix
 * (Camera's other methods are camera.cpp's) and a mesh quad drawn, where the
 * original has them; camera.cpp is another object. */

/* The GTE's matrix: the camera's, or matrix's through it; the translation
 * scaled (1.0 is 0x100000). */
void Camera::SetGteMatrix(Matrix *matrix, int scale) {
  Matrix combined;
  Matrix *view;
  int x;
  int y;
  int z;

  if (matrix) {
    gViewMatrix->ViewOf(matrix, &combined);
    view = &combined;
  } else {
    view = gViewMatrix;
    GTE_SET_ROT_V(view);
  }
  if (scale == CAMERA_SCALE_ONE) {
    x = view->t[0] >> 4;
    y = view->t[1] >> 4;
    z = view->t[2] >> 4;
  } else {
    x = MULSHIFT(view->t[0], scale, 24);
    y = MULSHIFT(view->t[1], scale, 24);
    z = MULSHIFT(view->t[2], scale, 24);
  }
  GTE_SET_TRANS(x, y, z);
}

/* A textured quad (POLY_FT4) drawn with the given colour code: its points
 * projected, the quad dropped when the GTE flags an error, linked at its
 * average depth (biased by the quad's bits 11-12, kept below the table's last
 * five entries). */
void MeshQuad::Draw(SVector *points, u_long code) {
  int errorMask = GTE_FLAG_ERRORS;
  u_long *packet = (u_long *)gPacketNext;
  u_long *ot = gOt;
  SVector *point0 = &points[m_p01 & 0xFFFF];
  SVector *point1 = &points[m_p01 >> 16];
  SVector *point2 = &points[m_p23 & 0xFFFF];
  SVector *point3 = &points[m_p23 >> 16];
  int otLength = gOtBuffer->m_len;
  u_long *prim;
  int flags;
  int gteFlags;
  int depth;

  GTE_LWC2(0, 0, point0);
  GTE_LWC2(1, 4, point0);
  GTE_LWC2(2, 0, point1);
  GTE_LWC2(3, 4, point1);
  GTE_LWC2(4, 0, point3);
  GTE_LWC2(5, 4, point3);
  gte_rtpt();
  flags = m_flags;
  prim = packet;
  packet[0] = 9 << GPU_TAG_LEN_SHIFT;
  packet[1] = code;
  GTE_CFC2(gteFlags, 31);
  if (!(gteFlags & errorMask)) {
    GTE_SWC2(12, 8, prim);
    GTE_SWC2(13, 16, prim);
    GTE_SWC2(14, 24, prim);
    GTE_LWC2(0, 0, point2);
    GTE_LWC2(1, 4, point2);
    gte_rtps();
    {
      u_long uv1 = m_uv1;
      u_long uv0 = m_uv0;
      u16 uv3 = m_uv3;
      u16 uv2 = m_uv2;

      packet[5] = uv1;
      packet[3] = uv0;
      ((u16 *)packet)[18] = uv3;
      ((u16 *)packet)[14] = uv2;
      ((u16 *)packet)[11] += 1 << GPU_DRAW_RATE_SHIFT;
    }
    GTE_CFC2(gteFlags, 31);
    if (!(gteFlags & errorMask)) {
      int averageZ;
      int depthBias;

      GTE_SWC2(14, 32, prim);
      gte_avsz4_b();
      depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
      GTE_MFC2(averageZ, 7);
      depth = depthBias + averageZ;
      if (depth >= otLength - 5) {
        depth = otLength - 6;
      }
      ADD_PRIM(ot + depth, packet);
      packet += sizeof(PacketFT4) / sizeof(*packet);
    }
  }
  gPacketNext = (u8 *)packet;
}

// The table's cosine and sine of an angle already within a turn: vecmath.h's
// TableCos and TableSin (which mask it) change 117 of Model::DrawSprite's 248
// instructions, and the table read in place without an inline more
static inline int CosInTurn(int angle) { return rcossin_tbl[angle][1]; }

static inline int SinInTurn(int angle) { return rcossin_tbl[angle][0]; }

// The numerator read into a local before the first shifted denominator, and the
// screen position sign-extended in a statement of its own, gave most registers
// (38 off before); the angle kept in the screen position's variable (`offsetX
// >>= 16; screenAngle = ((screenAngle - offsetX) << 2) & 0xFFF;`) its $a1, and
// MAC1-3 read and set one register at a time (GTE_MFC2 and GTE_CTC2, not
// GTE_GET_MAC and GTE_SET_TRANS) their $v1, $a0, $v0. The OPAQUE(brightness)
// before GTE_SET_ROT_VA is an insn of its own between the last MULSHIFT and the
// rotation: local alloc widens a value's life by its neighbours (room for
// sched2), and without it the MULSHIFT's unused temporary reached
// GTE_SET_ROT_VA's clobbers ($v1, $a0) and took $a3 for the original's $v1.
/* A sprite in 3D: the model's quad drawn facing the camera at matrix's
 * position, turned by where it lands on the screen, as bright as matrix faces
 * the camera (nothing when it faces away). */
void Model::DrawSprite(Matrix *matrix) {
  int savedZsf3, savedZsf4;
  Camera *camera;
  Matrix *cameraInverse;
  SVector toSprite;
  Vector3 direction;
  Vector3 facing;
  Vector3 cameraAxis;
  Matrix rotation;
  u8 colour[4];
  int brightness;

  GTE_GET_ZSF(savedZsf3, savedZsf4);
  camera = gCamera;
  toSprite.vx = (matrix->t[0] - camera->m_pos.vx) >> 5;
  toSprite.vy = (matrix->t[1] - camera->m_pos.vy) >> 5;
  toSprite.vz = (matrix->t[2] - camera->m_pos.vz) >> 5;
  direction.vx = toSprite.vx;
  direction.vy = toSprite.vy;
  direction.vz = toSprite.vz;
  cameraInverse = (Matrix *)&camera->m_inverse;
  direction.Normalize();
  {
    int x = matrix->m[0][2];
    int y = matrix->m[1][2];
    int z = matrix->m[2][2];

    facing.vx = x;
    facing.vy = y;
    facing.vz = z;
  }
  {
    int x = cameraInverse->m[0][2];
    int y = cameraInverse->m[1][2];
    int z = cameraInverse->m[2][2];

    cameraAxis.vx = x;
    cameraAxis.vy = y;
    cameraAxis.vz = z;
  }
  brightness = ((direction.vx * facing.vx + direction.vy * facing.vy +
                 direction.vz * facing.vz) >>
                16) -
               40;
  if (brightness < 0) {
    GTE_SET_ZSF(savedZsf3, savedZsf4);
    return;
  }
  if (brightness >= 0x100) {
    brightness = 0xFF;
  }
  {
    CameraLens *lens = gCamera->m_lens;
    int numerator = lens->m_otLength << 16;
    int halfFar = lens->m_curFar << 11;
    int zsf3 = numerator / ((lens->m_curFar << 12) + halfFar);
    int zsf4 = numerator / (lens->m_curFar << 13);
    int gteFlags;
    int screenAngle, offsetX;
    int x, y, z;

    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
    GTE_SET_ROT_V_DO(&gCamera->m_viewRot);
    GTE_CTC2(0, 5);
    GTE_CTC2(0, 6);
    GTE_CTC2(0, 7);
    GTE_LWC2(0, 0, &toSprite);
    GTE_LWC2(1, 4, &toSprite);
    gte_rtps();
    GTE_CFC2(gteFlags, 31);
    if (gteFlags & GTE_FLAG_ERRORS) {
      GTE_SET_ZSF(savedZsf3, savedZsf4);
      return;
    }
    GTE_MFC2(screenAngle, 14);
    GTE_CFC2(offsetX, 24);
    offsetX >>= 16;
    screenAngle = (short)screenAngle;
    screenAngle = ((screenAngle - offsetX) << 2) & 0xFFF;
    GTE_MFC2(x, 25);
    GTE_MFC2(y, 26);
    GTE_MFC2(z, 27);
    GTE_CTC2(x, 5);
    GTE_CTC2(y, 6);
    GTE_CTC2(z, 7);
    rotation.m[0][0] = CosInTurn(screenAngle);
    rotation.m[0][1] = SinInTurn(screenAngle);
    rotation.m[0][2] = 0;
    rotation.m[1][0] = SinInTurn(screenAngle);
    rotation.m[1][1] = -CosInTurn(screenAngle);
    rotation.m[1][2] = 0;
    rotation.m[2][0] = 0;
    rotation.m[2][1] = 0;
    rotation.m[2][2] = ONE;
    rotation.ScaleRowY(lens);
    OPAQUE(brightness);
    GTE_SET_ROT_VA(&rotation);
    {
      u8 *colourBytes = colour;
      u8 grey;

      colourBytes[3] = GPU_POLY_FT4 | GPU_SEMI_TRANS;
      grey = brightness;
      colourBytes[0] = grey;
      colourBytes[1] = grey;
      colourBytes[2] = grey;
    }
    ((MeshQuad *)m_mesh->m_faces)->Draw(Points(), *(u_long *)colour);
  }
  GTE_SET_ZSF(savedZsf3, savedZsf4);
}

/* Was chunk_52b */

/* A mesh's faces drawn, one function per kind of primitive: chunk_52's mesh
 * code built with -fmove-all-movables
 * (docs/matching/issue-53-langimg-chunk52.md) */

// The light matrix, through $v0 and $v1, in two statements (workaround). As one
// asm (inline_c.h's GTE_SET_LIGHT_M) the view and r are block-local pseudos of
// 3 uses each, and sched1 puts r's set after the call's first two argument
// moves, so r lives two insns shorter and local alloc gives it $s1, the view's
// in the original (the regprio dumps; no order of the C changes it). Two asm
// statements give the view a fourth use, as the original's priorities need.
#define SET_LIGHT_V2(m)                                                        \
  ({                                                                           \
    __asm__ volatile(                                                          \
        "lw $2, 0(%0)\n\tlw $3, 4(%0)\n\tctc2 $2, $8\n\tctc2 $3, $9"           \
        :                                                                      \
        : "r"(m)                                                               \
        : "$2", "$3");                                                         \
    __asm__ volatile("lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $10\n\t"       \
                     "lw $2, 16(%0)\n\tctc2 $3, $11\n\tctc2 $2, $12"           \
                     :                                                         \
                     : "r"(m)                                                  \
                     : "$2", "$3");                                            \
  })

// Compiled C, not hand-written: one spill register ($s6) is GCC 2.x reload's,
// and the store to gPacketNext after the restores is sched2's. The light matrix
// set in two asm statements (SET_LIGHT_V2, a workaround: see there).
/* A mesh's copies drawn: its parts' points and quads copied to the scratchpad,
 * the groups the camera sees found, and each seen part's quad (POLY_FT4) drawn
 * at each of its positions, moved there with the GTE's translation. */
void Model::DrawCopies(Matrix *matrix) {
  ModelMesh *mesh = m_mesh;
  s8 *seen; // the scratchpad past the points: the quads, then the seen flags
  u_long *dest = (u_long *)gModelScratch->m_copy;
  u_long *source = (u_long *)mesh->m_points;
  int count = mesh->m_faceCount;
  u_long *quads;
  Camera *camera;
  Matrix rotation;
  Matrix *view;
  Matrix *rotationOut;
  long offset[3];

  do {
    u_long word0 = source[0];
    u_long word1 = source[1];
    u_long word2 = source[2];
    u_long word3 = source[3];
    u_long word4 = source[4];
    u_long word5 = source[5];
    u_long word6 = source[6];
    u_long word7 = source[7];

    dest[0] = word0;
    dest[1] = word1;
    dest[2] = word2;
    dest[3] = word3;
    dest[4] = word4;
    dest[5] = word5;
    dest[6] = word6;
    dest[7] = word7;
    dest += 8;
    source += 8;
  } while (--count);
  seen = (s8 *)dest;
  quads = dest;
  {
    u_long *destQuad = (u_long *)seen;
    MeshQuad *quad = (MeshQuad *)mesh->m_faces;

    count = mesh->m_faceCount;
    do {
      u_long word0 = quad->m_colour;
      u_long word1 = quad->m_uv0;
      u_long word2 = quad->m_uv1;
      u_long word3 = *(u_long *)&quad->m_uv3;

      destQuad[0] = word0;
      destQuad[1] = word1;
      destQuad[2] = word2;
      destQuad[3] = word3;
      destQuad += 4;
      quad++;
    } while (--count);
    seen = (s8 *)destQuad;
  }
  gFrustum.CullBegin(0);
  gFrustum.SpheresVisible(mesh->m_cells->m_spheres,
                          mesh->m_cells->m_sphereCount, (u8 *)seen, 16);
  gFrustum.CullEnd();
  camera = gCamera;
  {
    CameraLens *lens = camera->m_lens;
    int numerator = lens->m_otLength << 16;
    int halfFar = lens->m_curFar << 11;
    int zsf3 = numerator / ((lens->m_curFar << 12) + halfFar);
    int zsf4 = numerator / (lens->m_curFar << 13);

    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
  }
  view = &camera->m_view;
  rotationOut = &rotation;
  view->Mul(matrix, rotationOut);
  {
    long *modelPos = matrix->t;
    long *viewPos;
    long x, y, z;

    // read in first, then the pointer from view: camera's register takes
    // viewPos, viewPos[0] read through camera before it moves (0x74($s0))
    x = modelPos[0];
    y = modelPos[1];
    z = modelPos[2];
    viewPos = view->t;
    x -= viewPos[0];
    y -= viewPos[1];
    z -= viewPos[2];

    offset[0] = x;
    offset[1] = y;
    offset[2] = z;
  }
  ((Vector3 *)offset)->RotateGte(rotationOut->Trans());
  SET_LIGHT_V2(view);
  GTE_SET_ROT_V(rotationOut);
  {
    int otLength;
    u_long *ot;
    u_long *group;
    int partCount;
    Vector3 *positions;
    u_long *packet;
    ModelCells *cells;
    int cameraX;
    int cameraY;
    int cameraZ;

    ot = gOt;
    packet = (u_long *)gPacketNext;
    otLength = gOtBuffer->m_len;
    cells = mesh->m_cells;
    group = (u_long *)cells->m_copyRuns;
    partCount = cells->m_count;
    positions = (Vector3 *)cells->m_copyPositions;
    count = cells->m_sphereCount;
    cameraX = gCamera->m_pos.vx;
    cameraY = gCamera->m_pos.vy;
    cameraZ = gCamera->m_pos.vz;

    do {
      if (*seen) {
        u_long *runs = group;
        u_long *quad = quads;
        int partsLeft = partCount;
        u_long *partPoints = (u_long *)gModelScratch->m_copy;

        do {
          int run = *runs;

          if (run) {
            Vector3 *position;
            int otLimit;
            int x, y, z;

            GTE_LWC2(2, 8, partPoints);
            GTE_LWC2(3, 12, partPoints);
            GTE_LWC2(4, 16, partPoints);
            GTE_LWC2(5, 20, partPoints);
            position = &positions[run & 0xFFFF];
            run >>= 16;
            otLimit = otLength - 5;
            x = position->vx;
            y = position->vy;
            z = position->vz;
            x -= cameraX;
            y -= cameraY;
            z -= cameraZ;
            x >>= 5;
            y >>= 5;
            z >>= 5;
            do {
              u_long *prim;
              int gteFlags;
              int transX, transY, transZ;
              int averageZ;

              GTE_MTC2(x, 9);
              GTE_MTC2(y, 10);
              GTE_MTC2(z, 11);
              position++;
              prim = packet;
              GTE_MVMVA_B(1, 1, 3, 3, 0);
              x = position->vx;
              y = position->vy;
              z = position->vz;
              x -= cameraX;
              y -= cameraY;
              z -= cameraZ;
              x >>= 5;
              y >>= 5;
              z >>= 5;
              GTE_CFC2(gteFlags, 31);
              if (gteFlags) {
                continue;
              }
              GTE_LWC2(0, 0, partPoints);
              GTE_LWC2(1, 4, partPoints);
              GTE_MFC2(transX, 25);
              GTE_MFC2(transY, 26);
              GTE_MFC2(transZ, 27);
              GTE_CTC2(transX, 5);
              GTE_CTC2(transY, 6);
              GTE_CTC2(transZ, 7);
              if (transZ < 0) {
                continue;
              }
              gte_rtpt_b();
              {
                u_long colour = quad[0];
                u_long uv0 = quad[1];
                u_long uv1 = quad[2];
                u_long uv3 = ((u16 *)quad)[6];
                u_long uv2 = ((u16 *)quad)[7];

                packet[0] = 9 << GPU_TAG_LEN_SHIFT;
                packet[1] = colour;
                packet[3] = uv0;
                packet[5] = uv1;
                packet[7] = uv2;
                packet[9] = uv3;
              }
              GTE_CFC2(gteFlags, 31);
              if (gteFlags) {
                continue;
              }
              GTE_LWC2(0, 24, partPoints);
              GTE_LWC2(1, 28, partPoints);
              GTE_SWC2(12, 8, prim);
              GTE_SWC2(13, 16, prim);
              GTE_SWC2(14, 32, prim);
              gte_rtps_b();
              GTE_CFC2(gteFlags, 31);
              gte_avsz4_b();
              if (gteFlags) {
                continue;
              }
              GTE_SWC2(14, 24, prim);
              GTE_MFC2(averageZ, 7);
              if (averageZ >= otLimit) {
                averageZ = otLength - 6;
              }
              ADD_PRIM(ot + averageZ, packet);
              packet += sizeof(PacketFT4) / sizeof(*packet);
            } while (--run);
          }
          runs++;
          quad += 4;
          partPoints += 8;
        } while (--partsLeft);
      }
      group += 16;
      seen++;
    } while (--count);
    gPacketNext = (u8 *)packet;
  }
}

/* count flat triangles (POLY_F3) drawn, when the buffer has room: each
 * projected, dropped when the GTE flags an error or when it faces away (unless
 * its bit 30 says otherwise; bit 7 then halves its colour), linked at its
 * average depth as MeshQuad::Draw's. */
void Model::DrawF3(MeshTri *face, SVector *points, int count) {
  int used = gPacketNext - gPacketStart + 4;

  if (used + count * 4 < gPacketSize) {
    u_long *packet = (u_long *)gPacketNext;
    int errorMask = GTE_FLAG_ERRORS;
    MeshTri *next = face;
    SVector *point0 = &points[next->m_p01 & 0xFFFF];
    SVector *point1 = &points[next->m_p01 >> 16];
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point2 = &points[next->m_p2];

    if (count) {
      do {
        u_long *prim;
        int flags;
        int gteFlags;
        int area;
        int averageZ;
        int depthBias;
        int depth;
        u_long colour;

        GTE_LWC2(0, 0, point0);
        GTE_LWC2(1, 4, point0);
        GTE_LWC2(2, 0, point1);
        GTE_LWC2(3, 4, point1);
        GTE_LWC2(4, 0, point2);
        GTE_LWC2(5, 4, point2);
        face = next++;
        gte_rtpt_b();
        point0 = &points[next->m_p01 & 0xFFFF];
        point1 = &points[next->m_p01 >> 16];
        point2 = &points[next->m_p2];
        flags = face->m_flags;
        GTE_CFC2(gteFlags, 31);
        if (gteFlags & errorMask) {
          continue;
        }
        gte_nclip_b();
        colour = face->m_colour;
        prim = packet;
        packet[0] = 4 << GPU_TAG_LEN_SHIFT;
        GTE_MFC2(area, 24);
        if (area < 0) {
          if ((flags >> FACE_TRI_TWO_SIDED_BIT & 1) != 1) {
            continue;
          }
          if (flags & FaceTri::FLAG_DARK_BEHIND) {
            colour = (colour >> 1) + ((GPU_POLY_F3 >> 1) << GPU_CODE_SHIFT);
          }
        }
        packet[1] = colour;
        GTE_SWC2(12, 8, prim);
        GTE_SWC2(13, 12, prim);
        GTE_SWC2(14, 16, prim);
        gte_avsz3_b();
        depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
        if (depth >= otLength - 5) {
          depth = otLength - 6;
        }
        ADD_PRIM(ot + depth, packet);
        packet += sizeof(PacketF3) / sizeof(*packet);
      } while (--count);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* count semi-transparent flat triangles drawn as Model::DrawF3's, each with a
 * draw mode packet before it (its blending from the triangle's bits 5-6). */
void Model::DrawF3Semi(MeshTri *face, SVector *points, int count) {
  int used = gPacketNext - gPacketStart + 12;

  if (used + count * 4 < gPacketSize) {
    u_long *packet = (u_long *)gPacketNext;
    int errorMask = GTE_FLAG_ERRORS;
    MeshTri *next = face;
    SVector *point0 = &points[next->m_p01 & 0xFFFF];
    SVector *point1 = &points[next->m_p01 >> 16];
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point2 = &points[next->m_p2];

    if (count) {
      do {
        u_long *prim;
        int flags;
        int gteFlags;
        int area;
        int averageZ;
        int depthBias;
        int depth;
        u_long colour;

        GTE_LWC2(0, 0, point0);
        GTE_LWC2(1, 4, point0);
        GTE_LWC2(2, 0, point1);
        GTE_LWC2(3, 4, point1);
        GTE_LWC2(4, 0, point2);
        GTE_LWC2(5, 4, point2);
        face = next++;
        gte_rtpt_b();
        point0 = &points[next->m_p01 & 0xFFFF];
        point1 = &points[next->m_p01 >> 16];
        point2 = &points[next->m_p2];
        flags = face->m_flags;
        GTE_CFC2(gteFlags, 31);
        if (gteFlags & errorMask) {
          continue;
        }
        gte_nclip_b();
        colour = face->m_colour;
        prim = packet + 2;
        packet[0] = 6 << GPU_TAG_LEN_SHIFT;
        packet[2] = 0;
        packet[1] =
            (flags & GPU_DRAW_RATE) + (GPU_DRAW_MODE << GPU_CODE_SHIFT |
                                       GPU_DRAW_TO_DISPLAY | GPU_DRAW_DITHER);
        GTE_MFC2(area, 24);
        if (area < 0) {
          if ((flags >> FACE_TRI_TWO_SIDED_BIT & 1) != 1) {
            continue;
          }
          if (flags & FaceTri::FLAG_DARK_BEHIND) {
            colour = (colour >> 1) +
                     (((GPU_POLY_F3 | GPU_SEMI_TRANS) >> 1) << GPU_CODE_SHIFT);
          }
        }
        GTE_SWC2(12, 8, prim);
        GTE_SWC2(13, 12, prim);
        GTE_SWC2(14, 16, prim);
        gte_avsz3_b();
        prim[1] = colour;
        depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
        if (depth >= otLength - 5) {
          depth = otLength - 6;
        }
        ADD_PRIM(ot + depth, packet);
        packet += 2 + sizeof(PacketF3) / sizeof(*packet);
      } while (--count);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* count Gouraud-shaded triangles (POLY_G3) drawn as Model::DrawF3's, all three
 * colours halved from behind. */
void Model::DrawG3(MeshTriG *face, SVector *points, int count) {
  int used = gPacketNext - gPacketStart + 4;

  if (used + count * 6 < gPacketSize) {
    u_long *packet = (u_long *)gPacketNext;
    int errorMask = GTE_FLAG_ERRORS;
    MeshTriG *next = face;
    SVector *point0 = &points[next->m_p01 & 0xFFFF];
    SVector *point1 = &points[next->m_p01 >> 16];
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point2 = &points[next->m_p2];

    if (count) {
      do {
        u_long *prim;
        int flags;
        int gteFlags;
        int area;
        int averageZ;
        int depthBias;
        int depth;
        u_long *colours;
        u_long colour0;
        u_long colour1;
        u_long colour2;

        GTE_LWC2(0, 0, point0);
        GTE_LWC2(1, 4, point0);
        GTE_LWC2(2, 0, point1);
        GTE_LWC2(3, 4, point1);
        GTE_LWC2(4, 0, point2);
        GTE_LWC2(5, 4, point2);
        face = next++;
        gte_rtpt_b();
        point0 = &points[next->m_p01 & 0xFFFF];
        point1 = &points[next->m_p01 >> 16];
        point2 = &points[next->m_p2];
        flags = face->m_flags;
        colours = face->m_colours;
        colour0 = colours[0];
        colour1 = colours[1];
        colour2 = colours[2];
        GTE_CFC2(gteFlags, 31);
        if (gteFlags & errorMask) {
          continue;
        }
        gte_nclip_b();
        prim = packet;
        packet[0] = 6 << GPU_TAG_LEN_SHIFT;
        packet[1] = colour0;
        packet[3] = colour1;
        packet[5] = colour2;
        GTE_MFC2(area, 24);
        if (area < 0) {
          if ((flags >> FACE_TRI_TWO_SIDED_BIT & 1) != 1) {
            continue;
          }
          if (flags & FaceTri::FLAG_DARK_BEHIND) {
            packet[1] = (colour0 >> 1) + ((GPU_POLY_G3 >> 1) << GPU_CODE_SHIFT);
            packet[3] = colour1 >> 1;
            packet[5] = colour2 >> 1;
          }
        }
        GTE_SWC2(12, 8, prim);
        GTE_SWC2(13, 16, prim);
        GTE_SWC2(14, 24, prim);
        gte_avsz3_b();
        depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
        if (depth >= otLength - 5) {
          depth = otLength - 6;
        }
        ADD_PRIM(ot + depth, packet);
        packet += sizeof(PacketG3) / sizeof(*packet);
      } while (--count);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* count semi-transparent Gouraud-shaded triangles drawn as Model::DrawG3's,
 * each with a draw mode packet before it as Model::DrawF3Semi's. */
void Model::DrawG3Semi(MeshTriG *face, SVector *points, int count) {
  int used = gPacketNext - gPacketStart + 12;

  if (used + count * 6 < gPacketSize) {
    u_long *packet = (u_long *)gPacketNext;
    int errorMask = GTE_FLAG_ERRORS;
    MeshTriG *next = face;
    SVector *point0 = &points[next->m_p01 & 0xFFFF];
    SVector *point1 = &points[next->m_p01 >> 16];
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point2 = &points[next->m_p2];

    if (count) {
      do {
        u_long *prim;
        int flags;
        int gteFlags;
        int area;
        int averageZ;
        int depthBias;
        int depth;
        u_long *colours;
        u_long colour0;
        u_long colour1;
        u_long colour2;

        GTE_LWC2(0, 0, point0);
        GTE_LWC2(1, 4, point0);
        GTE_LWC2(2, 0, point1);
        GTE_LWC2(3, 4, point1);
        GTE_LWC2(4, 0, point2);
        GTE_LWC2(5, 4, point2);
        face = next++;
        gte_rtpt_b();
        point0 = &points[next->m_p01 & 0xFFFF];
        point1 = &points[next->m_p01 >> 16];
        point2 = &points[next->m_p2];
        flags = face->m_flags;
        colours = face->m_colours;
        colour0 = colours[0];
        colour1 = colours[1];
        colour2 = colours[2];
        GTE_CFC2(gteFlags, 31);
        if (gteFlags & errorMask) {
          continue;
        }
        gte_nclip_b();
        prim = packet + 2;
        packet[0] = 8 << GPU_TAG_LEN_SHIFT;
        packet[2] = 0;
        packet[1] =
            (flags & GPU_DRAW_RATE) + (GPU_DRAW_MODE << GPU_CODE_SHIFT |
                                       GPU_DRAW_TO_DISPLAY | GPU_DRAW_DITHER);
        packet[3] = colour0;
        packet[5] = colour1;
        packet[7] = colour2;
        GTE_MFC2(area, 24);
        if (area < 0) {
          if ((flags >> FACE_TRI_TWO_SIDED_BIT & 1) != 1) {
            continue;
          }
          if (flags & FaceTri::FLAG_DARK_BEHIND) {
            packet[3] = (colour0 >> 1) + (((GPU_POLY_G3 | GPU_SEMI_TRANS) >> 1)
                                          << GPU_CODE_SHIFT);
            packet[5] = colour1 >> 1;
            packet[7] = colour2 >> 1;
          }
        }
        GTE_SWC2(12, 8, prim);
        GTE_SWC2(13, 16, prim);
        GTE_SWC2(14, 24, prim);
        gte_avsz3_b();
        depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
        if (depth >= otLength - 5) {
          depth = otLength - 6;
        }
        ADD_PRIM(ot + depth, packet);
        packet += 2 + sizeof(PacketG3) / sizeof(*packet);
      } while (--count);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* count Gouraud-shaded quads (POLY_G4) drawn as Model::DrawF4's flat ones, all
 * four colours halved from behind. */
void Model::DrawG4(MeshQuadG *face, SVector *points, int count) {
  int used = gPacketNext - gPacketStart + 4;

  if (used + count * 8 < gPacketSize) {
    u_long *packet = (u_long *)gPacketNext;
    int errorMask = GTE_FLAG_ERRORS;
    MeshQuadG *next = face;
    SVector *point0 = &points[next->m_p01 & 0xFFFF];
    SVector *point1 = &points[next->m_p01 >> 16];
    SVector *point2 = &points[next->m_p23 & 0xFFFF];
    SVector *point3 = &points[next->m_p23 >> 16];
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;

    if (count) {
      do {
        u_long *prim;
        SVector *thisPoint2;
        int flags;
        int gteFlags;
        int area;
        int averageZ;
        int depthBias;
        int depth;
        u_long *colours;
        u_long colour0;
        u_long colour1;
        u_long colour2;
        u_long colour3;
        u_long *otEntry;

        GTE_LWC2(0, 0, point0);
        GTE_LWC2(1, 4, point0);
        GTE_LWC2(2, 0, point1);
        GTE_LWC2(3, 4, point1);
        GTE_LWC2(4, 0, point3);
        GTE_LWC2(5, 4, point3);
        face = next++;
        thisPoint2 = point2;
        gte_rtpt_b();
        point0 = &points[next->m_p01 & 0xFFFF];
        point1 = &points[next->m_p01 >> 16];
        point2 = &points[next->m_p23 & 0xFFFF];
        point3 = &points[next->m_p23 >> 16];
        flags = face->m_flags;
        GTE_CFC2(gteFlags, 31);
        if (gteFlags & errorMask) {
          continue;
        }
        gte_nclip_b();
        prim = packet;
        packet[0] = 8 << GPU_TAG_LEN_SHIFT;
        GTE_MFC2(area, 24);
        GTE_SWC2(12, 8, prim);
        GTE_SWC2(13, 16, prim);
        GTE_SWC2(14, 24, prim);
        GTE_LWC2(0, 0, thisPoint2);
        GTE_LWC2(1, 4, thisPoint2);
        gte_rtps();
        colours = face->m_colours;
        colour0 = colours[0];
        colour1 = colours[1];
        colour2 = colours[2];
        colour3 = colours[3];
        GTE_CFC2(gteFlags, 31);
        if (gteFlags & errorMask) {
          continue;
        }
        GTE_SWC2(14, 32, prim);
        if (area < 0) {
          int secondArea;

          gte_nclip_b();
          GTE_MFC2(secondArea, 24);
          if (secondArea >= -12) {
            if ((flags >> FACE_TRI_TWO_SIDED_BIT & 1) != 1) {
              continue;
            }
            if (flags & FaceTri::FLAG_DARK_BEHIND) {
              colour0 = (colour0 >> 1) + ((GPU_POLY_G4 >> 1) << GPU_CODE_SHIFT);
              colour1 >>= 1;
              colour2 >>= 1;
              colour3 >>= 1;
            }
          }
        }
        gte_avsz4_b();
        packet[1] = colour0;
        packet[3] = colour1;
        packet[5] = colour3;
        packet[7] = colour2;
        depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
        if (depth >= otLength - 5) {
          depth = otLength - 6;
        }
        otEntry = ot + depth;
        ADD_PRIM(otEntry, packet);
        packet += sizeof(PacketG4) / sizeof(*packet);
      } while (--count);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* count flat quads (POLY_F4) drawn as Model::DrawF3's triangles: points 0, 1
 * and 3 projected, then point 2; a quad whose first three points face away is
 * tested again on its last three. */
void Model::DrawF4(MeshQuad *face, SVector *points, int count) {
  int used = gPacketNext - gPacketStart + 4;

  if (used + count * 5 < gPacketSize) {
    u_long *packet = (u_long *)gPacketNext;
    int errorMask = GTE_FLAG_ERRORS;
    MeshQuad *next = face;
    SVector *point0 = &points[next->m_p01 & 0xFFFF];
    SVector *point1 = &points[next->m_p01 >> 16];
    SVector *point2 = &points[next->m_p23 & 0xFFFF];
    SVector *point3 = &points[next->m_p23 >> 16];
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;

    if (count) {
      do {
        u_long *prim;
        SVector *thisPoint2;
        int flags;
        int gteFlags;
        int area;
        int averageZ;
        int depthBias;
        int depth;
        u_long colour;

        GTE_LWC2(0, 0, point0);
        GTE_LWC2(1, 4, point0);
        GTE_LWC2(2, 0, point1);
        GTE_LWC2(3, 4, point1);
        GTE_LWC2(4, 0, point3);
        GTE_LWC2(5, 4, point3);
        face = next++;
        thisPoint2 = point2;
        gte_rtpt_b();
        point0 = &points[next->m_p01 & 0xFFFF];
        point1 = &points[next->m_p01 >> 16];
        point2 = &points[next->m_p23 & 0xFFFF];
        point3 = &points[next->m_p23 >> 16];
        flags = face->m_flags;
        GTE_CFC2(gteFlags, 31);
        if (gteFlags & errorMask) {
          continue;
        }
        gte_nclip_b();
        prim = packet;
        packet[0] = 5 << GPU_TAG_LEN_SHIFT;
        GTE_MFC2(area, 24);
        GTE_SWC2(12, 8, prim);
        GTE_SWC2(13, 12, prim);
        GTE_SWC2(14, 16, prim);
        GTE_LWC2(0, 0, thisPoint2);
        GTE_LWC2(1, 4, thisPoint2);
        gte_rtps();
        colour = face->m_colour;
        packet[1] = colour;
        GTE_CFC2(gteFlags, 31);
        if (gteFlags & errorMask) {
          continue;
        }
        GTE_SWC2(14, 20, prim);
        if (area < 0) {
          int secondArea;

          gte_nclip_b();
          GTE_MFC2(secondArea, 24);
          if (secondArea >= -12) {
            if ((flags >> FACE_TRI_TWO_SIDED_BIT & 1) != 1) {
              continue;
            }
            if (flags & FaceTri::FLAG_DARK_BEHIND) {
              packet[1] =
                  (colour >> 1) + ((GPU_POLY_F4 >> 1) << GPU_CODE_SHIFT);
            }
          }
        }
        gte_avsz4_b();
        depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
        if (depth >= otLength - 5) {
          depth = otLength - 6;
        }
        ADD_PRIM(ot + depth, packet);
        packet += sizeof(PacketF4) / sizeof(*packet);
      } while (--count);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* Was chunk_53 */

/* The game's code built with GCC 2.91.66, mostly GTE code marked
 * hand-written (docs/matching/issue-54-langimg-chunk53.md). */

typedef void (*CellDrawFn)(FaceQuad *faces, SVector *points, int count,
                           s8 *codes);
// The drawing functions by kind (Model::DrawCells's)
extern CellDrawFn gModelDrawByKindCell[MODEL_KIND_COUNT];
typedef void (*FaceDrawFn)(FaceQuad *faces, SVector *points, int count);
// The drawing loops by kind (Model::DrawFaces's)
extern FaceDrawFn gModelDrawByKind[MODEL_KIND_COUNT];

/* A model's shaded quads (POLY_G4) behind a draw mode (its transparency from
 * the face's flags) projected, culled and added to the ordering table;
 * semi-transparent faces get their colours halved. */
void Model::DrawG4Semi(FaceQuadG *face, SVector *points, int count) {
  u32 *first = (u32 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 12;

  if (used + count * 8 < gPacketSize) {
    u32 *packet = first;
    int errorMask;
    FaceQuadG *next;
    u32 nextP01;

    // the mask's halves around the face pointer's copy, as the original's:
    // the high half set first and hidden by OPAQUE, so CSE doesn't fold
    // the or into one constant (whose lui and ori GCC keeps together).
    // Combine puts the constant into the asm's input, so reload loads it
    // just before the asm: the OPAQUE goes before the copy to keep the
    // lui there
    errorMask = GTE_FLAG_ERRORS_BUT_SCREEN;
    OPAQUE(errorMask);
    next = face;
    errorMask |= GTE_FLAG_SCREEN;
    nextP01 = next->m_p01;
    u32 nextP23 = next->m_p23;
    u_long *ot = gOt;
    SVector *point0 = points + (nextP01 & 0xFFFF);
    SVector *point1 = points + (nextP01 >> 16);
    SVector *point2 = points + (nextP23 & 0xFFFF);
    int otLength;
    SVector *point3;

    otLength = gOtBuffer->m_len;
    point3 = points + (nextP23 >> 16);

    for (; count != 0; count--) {
      u32 colour0, colour1, colour2, colour3;
      int gteFlags, depth, secondHalf, area;
      int flags;
      u32 *colours;
      u32 *prim;
      SVector *thisPoint2;

      gte_ldv3(point0, point1, point3);
      face = next;
      next = face + 1;
      thisPoint2 = point2;
      gte_rtpt_b();
      nextP01 = next->m_p01;
      u32 nextP23 = next->m_p23;
      flags = face->m_flags;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + (nextP23 & 0xFFFF);
      point3 = points + (nextP23 >> 16);
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      prim = packet + 2;
      packet[0] = 10 << GPU_TAG_LEN_SHIFT;
      packet[2] = 0;
      packet[1] =
          (flags & GPU_DRAW_RATE) + (GPU_DRAW_MODE << GPU_CODE_SHIFT |
                                     GPU_DRAW_TO_DISPLAY | GPU_DRAW_DITHER);
      GTE_MFC2(area, 24);
      GTE_STSXY3(prim, 8, 16, 24);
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
      GTE_SWC2(14, 32, prim);
      if (area < 0) {
        gte_nclip_b();
        GTE_MFC2(secondHalf, 24);
        if (secondHalf >= -12) {
          if ((flags >> FACE_TRI_TWO_SIDED_BIT) & 1) {
            if (flags & FaceTri::FLAG_DARK_BEHIND) {
              colour0 = (colour0 >> 1) + (((GPU_POLY_G4 | GPU_SEMI_TRANS) >> 1)
                                          << GPU_CODE_SHIFT);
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
        int depthBias = (int)((flags << 19) & 0xC0000000) >> 25;

        prim[1] = colour0;
        prim[3] = colour1;
        prim[5] = colour3;
        prim[7] = colour2;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
      }
      if (depth >= otLength - 5) {
        depth = otLength - 6;
      }
      ADD_PRIM(ot + depth, packet);
      packet += 2 + sizeof(PacketG4) / sizeof(*packet);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's shaded textured triangles (POLY_GT3) projected, culled and added
 * to the ordering table: Model::DrawFT3's loop with three colours. */
void Model::DrawGT3(FaceTriG *face, SVector *points, int count) {
  u32 *packet = (u32 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 4;

  if (used + count * 9 < gPacketSize) {
    int errorMask = GTE_FLAG_ERRORS;
    FaceTriG *next = face;
    u32 nextP01 = next->m_p01;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (nextP01 & 0xFFFF);
    SVector *point1 = points + (nextP01 >> 16);
    SVector *point2 = points + next->m_p2;

    for (; count != 0; count--) {
      int gteFlags, depth;
      u32 flags;
      u32 *colours;
      u32 *prim;

      gte_ldv3(point0, point1, point2);
      face = next;
      next = face + 1;
      gte_rtpt_b();
      nextP01 = next->m_p01;
      flags = face->m_flags;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + next->m_p2;
      colours = face->m_colours;
      {
        u32 colour0 = colours[0];
        u32 colour1 = colours[1];
        u32 colour2 = colours[2];

        GTE_CFC2(gteFlags, 31);
        if (gteFlags & errorMask) {
          continue;
        }
        gte_nclip_b();
        prim = packet;
        packet[0] = 9 << GPU_TAG_LEN_SHIFT;
        packet[7] = colour2;
        packet[1] = colour0;
        packet[4] = colour1;
      }
      if (!((flags >> FACE_TRI_TWO_SIDED_BIT) & 1)) {
        GTE_MFC2(gteFlags, 24);
        if (gteFlags < 0) {
          continue;
        }
      }
      GTE_STSXY3(prim, 8, 20, 32);
      gte_avsz3_b();
      {
        int uv0 = gModelPalette + face->m_uv0;
        int uv1 = face->m_uv1;
        u16 uv2 = face->m_uv2;
        int averageZ;
        int depthBias;

        packet[3] = uv0;
        depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        packet[6] = uv1;
        *(u16 *)&packet[9] = uv2;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
      }
      if (depth >= otLength - 5) {
        depth = otLength - 6;
      }
      ADD_PRIM(ot + depth, packet);
      packet += sizeof(PacketGT3) / sizeof(*packet);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's shaded textured quads (POLY_GT4): Model::DrawFT4's loop with four
 * colours. */
void Model::DrawGT4(FaceQuadG *face, SVector *points, int count) {
  u32 *first = (u32 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 4;

  if (used + count * 7 < gPacketSize) {
    u32 *packet = first;
    int errorMask;
    FaceQuadG *next;
    u32 nextP01;

    // the mask's halves around the face pointer's copy, as the original's:
    // the high half set first and hidden by OPAQUE, so CSE doesn't fold
    // the or into one constant (whose lui and ori GCC keeps together).
    // Combine puts the constant into the asm's input, so reload loads it
    // just before the asm: the OPAQUE goes before the copy to keep the
    // lui there
    errorMask = GTE_FLAG_ERRORS_BUT_SCREEN;
    OPAQUE(errorMask);
    next = face;
    errorMask |= GTE_FLAG_SCREEN;
    nextP01 = next->m_p01;
    u32 nextP23 = next->m_p23;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (nextP01 & 0xFFFF);
    SVector *point1 = points + (nextP01 >> 16);
    SVector *point2 = points + (nextP23 & 0xFFFF);
    SVector *point3;

    point3 = points + (nextP23 >> 16);

    for (; count != 0; count--) {
      u32 colour0, colour1, colour2, colour3;
      int gteFlags, depth, secondHalf, area;
      u32 flags;
      u32 *colours;
      u32 *prim;
      SVector *thisPoint2;

      gte_ldv3(point0, point1, point3);
      face = next;
      next = face + 1;
      thisPoint2 = point2;
      gte_rtpt_b();
      nextP01 = next->m_p01;
      u32 nextP23 = next->m_p23;
      flags = face->m_flags;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + (nextP23 & 0xFFFF);
      point3 = points + (nextP23 >> 16);
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      prim = packet;
      packet[0] = 12 << GPU_TAG_LEN_SHIFT;
      {
        int uv0 = gModelPalette + face->m_uv0;
        int uv1 = face->m_uv1;
        u16 uv3 = face->m_uv3;
        u16 uv2 = face->m_uv2;
        packet[3] = uv0;
        packet[6] = uv1;
        *(u16 *)&packet[12] = uv3;
        *(u16 *)&packet[9] = uv2;
      }
      GTE_MFC2(area, 24);
      GTE_STSXY3(prim, 8, 20, 32);
      GTE_LWC2(0, 0, thisPoint2);
      GTE_LWC2(1, 4, thisPoint2);
      gte_rtps();
      colours = face->m_colours;
      {
        colour0 = colours[0];
        colour1 = colours[1];
        colour2 = colours[2];
        colour3 = colours[3];

        GTE_CFC2(secondHalf, 31);
        if (secondHalf & errorMask) {
          continue;
        }
        GTE_SWC2(14, 44, prim);
        if (!((flags >> FACE_TRI_TWO_SIDED_BIT) & 1)) {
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
          int depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
          packet[1] = colour0;
          packet[4] = colour1;
          packet[7] = colour3;
          packet[10] = colour2;
          GTE_MFC2(averageZ, 7);
          depth = depthBias + averageZ;
        }
      }
      if (depth >= otLength - 5) {
        depth = otLength - 6;
      }
      ADD_PRIM(ot + depth, packet);
      packet += sizeof(PacketGT4) / sizeof(*packet);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's flat textured triangles (POLY_FT3) projected, culled and added
 * to the ordering table. The face list is read one face ahead (the next
 * face's vertex pointers computed while the GTE projects), the screen
 * coordinates stored through a copy of the packet pointer (`q = p` after the
 * nclip), and the depth limit written in the test (`len - 5`, which
 * -fmove-all-movables hoists to a saved register). */
void Model::DrawFT3(FaceTri *face, SVector *points, int count) {
  u32 *packet = (u32 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 4;

  if (used + count * 7 < gPacketSize) {
    int errorMask = GTE_FLAG_ERRORS;
    FaceTri *next = face;
    u32 nextP01 = next->m_p01;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (nextP01 & 0xFFFF);
    SVector *point1 = points + (nextP01 >> 16);
    SVector *point2 = points + next->m_p2;

    for (; count != 0; count--) {
      int gteFlags, depth;
      u32 colour, flags;
      u32 *prim;

      gte_ldv3(point0, point1, point2);
      face = next;
      next = face + 1;
      gte_rtpt_b();
      nextP01 = next->m_p01;
      flags = face->m_flags;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + next->m_p2;
      colour = face->m_colour;
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      prim = packet;
      packet[0] = 7 << GPU_TAG_LEN_SHIFT;
      packet[1] = colour;
      {
        int uv0 = gModelPalette + face->m_uv0;
        int uv1 = face->m_uv1;
        u16 uv2 = face->m_uv2;
        packet[3] = uv0;
        packet[5] = uv1;
        *(u16 *)&packet[7] = uv2;
      }
      if (!((flags >> FACE_TRI_TWO_SIDED_BIT) & 1)) {
        GTE_MFC2(gteFlags, 24);
        if (gteFlags < 0) {
          continue;
        }
      }
      GTE_STSXY3(prim, 8, 16, 24);
      gte_avsz3_b();
      {
        int averageZ;
        int depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
      }
      if (depth >= otLength - 5) {
        depth = otLength - 6;
      }
      ADD_PRIM(ot + depth, packet);
      packet += sizeof(PacketFT3) / sizeof(*packet);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model's flat textured quads (POLY_FT4) projected, culled and added to the
 * ordering table: the first three vertices through rtpt, the fourth through
 * rtps, a quad culled when both its halves face away (unless two-sided). */
void Model::DrawFT4(FaceQuad *face, SVector *points, int count) {
  u32 *first = (u32 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 4;

  if (used + count * 9 < gPacketSize) {
    u32 *packet = first;
    int errorMask;
    FaceQuad *next;
    u32 nextP01;

    // the mask's halves around the face pointer's copy, as the original's:
    // the high half set first and hidden by OPAQUE, so CSE doesn't fold
    // the or into one constant (whose lui and ori GCC keeps together).
    // Combine puts the constant into the asm's input, so reload loads it
    // just before the asm: the OPAQUE goes before the copy to keep the
    // lui there
    errorMask = GTE_FLAG_ERRORS_BUT_SCREEN;
    OPAQUE(errorMask);
    next = face;
    errorMask |= GTE_FLAG_SCREEN;
    nextP01 = next->m_p01;
    u32 nextP23 = next->m_p23;
    int otLength = gOtBuffer->m_len;
    u_long *ot = gOt;
    SVector *point0 = points + (nextP01 & 0xFFFF);
    SVector *point1 = points + (nextP01 >> 16);
    SVector *point2 = points + (nextP23 & 0xFFFF);
    SVector *point3;

    point3 = points + (nextP23 >> 16);

    for (; count != 0; count--) {
      int gteFlags, depth, secondHalf, area;
      u32 flags;
      u32 *prim;
      SVector *thisPoint2;

      gte_ldv3(point0, point1, point3);
      face = next;
      next = face + 1;
      thisPoint2 = point2;
      gte_rtpt_b();
      nextP01 = next->m_p01;
      u32 nextP23 = next->m_p23;
      flags = face->m_flags;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + (nextP23 & 0xFFFF);
      point3 = points + (nextP23 >> 16);
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      packet[0] = 9 << GPU_TAG_LEN_SHIFT;
      packet[1] = face->m_colour;
      prim = packet;
      GTE_MFC2(area, 24);
      GTE_STSXY3(prim, 8, 16, 24);
      GTE_LWC2(0, 0, thisPoint2);
      GTE_LWC2(1, 4, thisPoint2);
      gte_rtps();
      {
        int uv0 = gModelPalette + face->m_uv0;
        int uv1 = face->m_uv1;
        u16 uv3 = face->m_uv3;
        u16 uv2 = face->m_uv2;
        packet[3] = uv0;
        packet[5] = uv1;
        *(u16 *)&packet[9] = uv3;
        *(u16 *)&packet[7] = uv2;
      }
      GTE_CFC2(secondHalf, 31);
      if (secondHalf & errorMask) {
        continue;
      }
      GTE_SWC2(14, 32, prim);
      if (!((flags >> FACE_TRI_TWO_SIDED_BIT) & 1)) {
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
        int depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
      }
      if (depth >= otLength - 5) {
        depth = otLength - 6;
      }
      ADD_PRIM(ot + depth, packet);
      packet += sizeof(PacketFT4) / sizeof(*packet);
    }
    gPacketNext = (u8 *)packet;
  }
}

/* A model drawn from its codes (Model::Draw's, without flag 2): the Z
 * averages' scale factors set from the model, its vertices and faces copied
 * to the scratchpad when they fit (and the model isn't the one copied last),
 * the codes run through the table gModelDrawByKind (at most 25), the factors
 * put back and the model's colour applied to the packets drawn
 * (Model::ApplyColour) unless it's neutral. */
void Model::DrawFaces() {
  u8 *firstPacket = (u8 *)gPacketNext;
  int savedZsf3, savedZsf4, runsLeft, code, pointCount, pointsSize,
      alreadyCopied;
  ModelMesh *mesh;
  SVector *points;
  FaceQuad *faces;
  u16 *nextCode;
  u16 *codes;

  GTE_GET_ZSF(savedZsf3, savedZsf4);
  GTE_CTC2(m_zsf3, 29);
  GTE_CTC2(m_zsf4, 30);
  mesh = m_mesh;
  points = mesh->m_points;
  pointCount = mesh->m_pointCount;
  faces = (FaceQuad *)mesh->m_faces;
  pointsSize = pointCount * sizeof(SVector);
  codes = m_codes;
  if (pointsSize < MODEL_SCRATCH_COPY_SIZE) {
    int *source = (int *)points;
    int *dest = (int *)gModelScratch->m_copy;
    int faceCount;

    alreadyCopied = gModelInScratch == this;
    points = (SVector *)gModelScratch->m_copy;
    if (!alreadyCopied) {
      int i;

      gModelInScratch = this;
      i = pointCount;
      do {
        int xy = source[0];
        int zPad = source[1];

        source += 2;
        dest[0] = xy;
        dest[1] = zPad;
        dest += 2;
      } while (--i);
    }
    faceCount = mesh->m_faceCount;
    if ((u32)(faceCount * sizeof(FaceQuad) + pointsSize) <
        MODEL_SCRATCH_COPY_SIZE) {
      FaceQuad *sourceFace = faces;
      FaceQuad *destFace;

      faces = (FaceQuad *)(gModelScratch->m_copy + pointsSize);
      destFace = faces;
      if (!alreadyCopied) {
        int i = faceCount;

        do {
          *destFace++ = *sourceFace++;
        } while (--i);
      }
    }
  }
  nextCode = codes;
  runsLeft = MODEL_MAX_RUNS;
  while ((code = *nextCode++)) {
    FaceDrawFn draw = gModelDrawByKind[code & MODEL_CODE_KIND_MASK];

    code >>= MODEL_CODE_COUNT_SHIFT;
    if (draw) {
      draw(faces, points, code);
    }
    faces += code;
    if (!--runsLeft) {
      break;
    }
  }
  GTE_SET_ZSF(savedZsf3, savedZsf4);
  if (gModelColour != MODEL_COLOUR_NEUTRAL) {
    Model::ApplyColour(firstPacket, gModelColour);
  }
}

// Matched in group 3ai by porting chunk_38's/chunk_64's eye-relative
// translation (VecDiff, VecDiff): pointer locals to the two translations and
// the six loads first, written out in the block (through an inline taking &d,
// &d stays in a register). The rotation from the scratchpad: each `lw` an asm
// of its own with the address as a constant operand (reload builds the address
// afresh per asm, alternating $t2/$t1), the words at 8 and 12 in one asm (one
// register for both). The asm stands in for a macro of the original; the C
// forms (one asm for all five, or the words read in C) keep $s2 or fold the
// address into the loads.
#define LW_REG(r, o, p)                                                        \
  __asm__ volatile("lw $" #r ", " #o "(%0)" : : "r"(p) : "$2", "$3")
#define LW_REG2(r, o, q, k, p)                                                 \
  __asm__ volatile("lw $" #r ", " #o "(%0)\n\tlw $" #q ", " #k "(%0)"          \
                   :                                                           \
                   : "r"(p)                                                    \
                   : "$2", "$3")
#define CTC2_REG(r, c) __asm__("ctc2 $" #r ", $" #c)
void Model::SetMatrix(Matrix *model, int scale) {
  Camera *camera = gCamera;
  // the scratchpad's matrix: the camera's view times the model's
  Matrix *view = &gModelScratch->m_view;
  Vector3 offset;
  int x, y, z;

  camera->m_view.Mul(model, view);
  {
    Vector3 *modelPos = model->Trans();
    Vector3 *viewPos = camera->m_view.Trans();
    long modelX = modelPos->vx;
    long modelY = modelPos->vy;
    long modelZ = modelPos->vz;
    long viewX = viewPos->vx;
    long viewY = viewPos->vy;
    long viewZ = viewPos->vz;

    modelX -= viewX;
    modelY -= viewY;
    modelZ -= viewZ;
    offset.vx = modelX;
    offset.vy = modelY;
    offset.vz = modelZ;
  }
  offset.RotateGte(gModelScratch->m_view.Trans());
  if (scale == 0x80000) {
    x = view->t[0] >> 5;
    y = view->t[1] >> 5;
    z = view->t[2] >> 5;
  } else {
    x = MULSHIFT(view->t[0], scale, 24);
    y = MULSHIFT(view->t[1], scale, 24);
    z = MULSHIFT(view->t[2], scale, 24);
  }
  LW_REG(2, 0, &gModelScratch->m_view);
  LW_REG(3, 4, &gModelScratch->m_view);
  CTC2_REG(2, 0);
  CTC2_REG(3, 1);
  LW_REG2(2, 8, 3, 12, &gModelScratch->m_view);
  CTC2_REG(2, 2);
  LW_REG(2, 16, &gModelScratch->m_view);
  CTC2_REG(3, 3);
  CTC2_REG(2, 4);
  GTE_SET_TRANS(x, y, z);
}

void Model::Draw(Matrix *matrix) {
  int savedSp;

  if (m_mesh->m_flags & ModelMesh::FLAG_ENV_MAP) {
    Vector3 eye;

    eye.vx = matrix->t[0];
    eye.vy = matrix->t[1];
    eye.vz = matrix->t[2];

    Model::EnvMapUVs(matrix, &eye, m_mesh->m_points, m_mesh->m_cells->m_envUVs,
                     m_mesh->m_pointCount);
  }
  Model::SetMatrix(matrix, m_scale);
  savedSp = SetSp(SPAD_STACK_TOP_WORLD);
  if (m_mesh->m_flags & ModelMesh::FLAG_CELLS) {
    gModelInScratch = 0;
    DrawCells();
  } else {
    DrawFaces();
  }
  SetSp(savedSp);
}

/* A guest: ModelMesh's (mesh.cpp, another object), among the models'
 * drawing, where the original has it. */
void ModelMesh::DrawFT4Faces(Matrix *matrix, int scale) {
  int savedZsf3, savedZsf4, farScaled, numerator;

  GTE_GET_ZSF(savedZsf3, savedZsf4);
  Model::SetMatrix(matrix, scale);
  farScaled = (scale >> 8) * gCamera->m_lens->m_curFar;
  numerator = gCamera->m_lens->m_otLength << 16;
  GTE_SET_ZSF(numerator / (farScaled * 3), numerator / (farScaled * 4));
  Model::DrawFT4((FaceQuad *)m_faces, m_points, m_faceCount);
  GTE_SET_ZSF(savedZsf3, savedZsf4);
}

/* A model's flat quads (POLY_F4) behind a draw mode, as Model::DrawG4Semi's
 * with one colour (halved for semi-transparent faces). */
void Model::DrawF4Semi(FaceQuad *face, SVector *points, int count) {
  u32 *first = (u32 *)gPacketNext;
  int used = gPacketNext - gPacketStart + 12;

  if (used + count * 5 < gPacketSize) {
    u32 *packet = first;
    int errorMask;
    FaceQuad *next;
    u32 nextP01;

    // the mask's halves around the face pointer's copy, as the original's:
    // the high half set first and hidden by OPAQUE, so CSE doesn't fold
    // the or into one constant (whose lui and ori GCC keeps together).
    // Combine puts the constant into the asm's input, so reload loads it
    // just before the asm: the OPAQUE goes before the copy to keep the
    // lui there
    errorMask = GTE_FLAG_ERRORS_BUT_SCREEN;
    OPAQUE(errorMask);
    next = face;
    errorMask |= GTE_FLAG_SCREEN;
    nextP01 = next->m_p01;
    u32 nextP23 = next->m_p23;
    u_long *ot = gOt;
    SVector *point0 = points + (nextP01 & 0xFFFF);
    SVector *point1 = points + (nextP01 >> 16);
    SVector *point2 = points + (nextP23 & 0xFFFF);
    int otLength;
    SVector *point3;

    otLength = gOtBuffer->m_len;
    point3 = points + (nextP23 >> 16);

    for (; count != 0; count--) {
      int gteFlags, depth, secondHalf, area;
      int flags;
      u32 *prim;
      SVector *thisPoint2;

      gte_ldv3(point0, point1, point3);
      face = next;
      next = face + 1;
      thisPoint2 = point2;
      gte_rtpt_b();
      nextP01 = next->m_p01;
      u32 nextP23 = next->m_p23;
      flags = face->m_flags;
      point0 = points + (nextP01 & 0xFFFF);
      point1 = points + (nextP01 >> 16);
      point2 = points + (nextP23 & 0xFFFF);
      point3 = points + (nextP23 >> 16);
      GTE_CFC2(gteFlags, 31);
      if (gteFlags & errorMask) {
        continue;
      }
      gte_nclip_b();
      prim = packet + 2;
      packet[0] = 7 << GPU_TAG_LEN_SHIFT;
      packet[2] = 0;
      packet[1] =
          (flags & GPU_DRAW_RATE) + (GPU_DRAW_MODE << GPU_CODE_SHIFT |
                                     GPU_DRAW_TO_DISPLAY | GPU_DRAW_DITHER);
      GTE_MFC2(area, 24);
      GTE_STSXY3(prim, 8, 12, 16);
      GTE_LWC2(0, 0, thisPoint2);
      GTE_LWC2(1, 4, thisPoint2);
      gte_rtps();
      {
        u32 colour = face->m_colour;

        packet[3] = colour;
        GTE_CFC2(secondHalf, 31);
        if (secondHalf & errorMask) {
          continue;
        }
        GTE_SWC2(14, 20, prim);
        if (area < 0) {
          gte_nclip_b();
          GTE_MFC2(secondHalf, 24);
          if (secondHalf > 0) {
            if ((flags >> FACE_TRI_TWO_SIDED_BIT) & 1) {
              if (face->m_flags & FaceTri::FLAG_DARK_BEHIND) {
                packet[3] =
                    (colour >> 1) +
                    (((GPU_POLY_F4 | GPU_SEMI_TRANS) >> 1) << GPU_CODE_SHIFT);
              }
            } else {
              continue;
            }
          }
        }
      }
      gte_avsz4_b();
      {
        int averageZ;
        int depthBias = (int)((flags << 19) & 0xC0000000) >> 25;
        GTE_MFC2(averageZ, 7);
        depth = depthBias + averageZ;
      }
      if (depth >= otLength - 5) {
        depth = otLength - 6;
      }
      ADD_PRIM(ot + depth, packet);
      packet += 2 + sizeof(PacketF4) / sizeof(*packet);
    }
    gPacketNext = (u8 *)packet;
  }
}

// A workaround, with the two register variables below: the first cull call
// through an inline that takes the codes' pointer as an argument and returns
// it. The original has the pointer's addiu in the call's delay slot, after the
// call's argument moves; called directly, the moves are emitted after every
// statement before the call, and the scheduler (all of priority 1, in luid
// order) puts the pointer first. The inline's moves come out ahead of the
// pointer's set.
inline u16 *Frustum::CullBegin(int dist, u16 *codes) {
  CullBegin(dist);
  return codes;
}

// The table's end is ot + (m * 4 - 1), so the count's register is the one
// stepped back.
void Model::DrawCells() {
  // A workaround: the object's copy pinned to $v0 and the codes' pointer to
  // $s2. Through the inline, the returned pointer is a pseudo of its own that
  // the loop's pointer doesn't share (a saved register more), and the object's
  // copy takes the pointer's register.
  register Model *model asm("$2") = this;
  int savedZsf3, savedZsf4, cellShift, count, cellSlots, runsLeft;
  FaceQuad *faces;
  SVector *points;
  s8 *codes;
  ModelMesh *mesh;
  register u16 *nextCode asm("$18");
  int *cellOt;

  GTE_GET_ZSF(savedZsf3, savedZsf4);
  mesh = model->m_mesh;
  faces = (FaceQuad *)mesh->m_faces;
  points = mesh->m_points;
  nextCode = gFrustum.CullBegin(-1, model->m_codes);
  gFrustum.SpheresVisible(mesh->m_cells->m_spheres,
                          mesh->m_cells->m_sphereCount,
                          (u8 *)gModelScratch->m_cells.m_visible, 16);
  gFrustum.CullEnd();
  count = mesh->m_cells->m_count;
  cellShift = 0;
  while (count) {
    count >>= 1;
    cellShift++;
  }
  cellSlots = 4 << cellShift;
  cellOt = (int *)gPacketNext;
  gPacketNext = (u8 *)(cellOt + cellSlots * 4);
  gModelScratch->m_cells.Set(cellShift + 2, (u32 *)cellOt);
  ClearOTagR((u_long *)cellOt, cellSlots * 4);
  {
    u32 *sceneOtEnd = (u32 *)gOt + (gOtBuffer->m_len + gOtBuffer->m_margin);

    *cellOt = sceneOtEnd[-6];
    sceneOtEnd[-6] = (u32)(cellOt + (cellSlots * 4 - 1)) & 0xFFFFFF;
  }
  runsLeft = MODEL_MAX_RUNS;
  codes = mesh->m_cells->m_codes;
  while ((count = *nextCode++)) {
    CellDrawFn draw = gModelDrawByKindCell[count & MODEL_CODE_KIND_MASK];

    count >>= MODEL_CODE_COUNT_SHIFT;
    if (draw) {
      draw(faces, points, count, codes);
    }
    faces += count;
    codes += count * 2;
    if (!--runsLeft) {
      break;
    }
  }
  GTE_SET_ZSF(savedZsf3, savedZsf4);
}

/* A model's flat textured quads (POLY_FT4) seen from the camera's cell: a face
 * is drawn when its code's cell (its second byte) is visible in the
 * scratchpad's table, its UVs shifted down to a smaller mipmap by its depth
 * (when its flag 0x200 is set), its depth from its code's first byte.
 * What matched it: the face pointer a copy of the argument made after the
 * mask, the bias in the second flags' variable, the shift read before it, and
 * the table's index summed into it in one statement (all register choices). */
void Model::DrawFT4Cell(FaceQuad *faces, SVector *points, int count,
                        s8 *codes) {
  s8 *visible = gModelScratch->m_cells.m_visible;
  int *shift = &gModelScratch->m_cells.m_shift;
  u32 **cellOt = &gModelScratch->m_cells.m_ot;
  int errorMask = GTE_FLAG_ERRORS;
  FaceQuad *next = faces;
  u32 *packet = (u32 *)gPacketNext;
  u32 *ot;
  SVector *point0, *point1, *point2, *point3;
  u32 nextP01, nextP23;

  codes -= 2;
  ot = *cellOt;
again:
  while (!visible[codes[3]]) {
    next++;
    codes += 2;
    if (--count == 0) {
      break;
    }
  }
  nextP01 = next->m_p01;
  nextP23 = next->m_p23;
  point0 = points + (nextP01 & 0xFFFF);
  point1 = points + (nextP01 >> 16);
  point2 = points + (nextP23 & 0xFFFF);
  point3 = points + (nextP23 >> 16);
  for (; count != 0; count--) {
    int gteFlags, flagsThenIndex, mipLevel;
    u32 flags;
    u32 colour;
    u32 *prim;
    FaceQuad *face;
    SVector *thisPoint2;

    if (!visible[codes[3]]) {
      goto again;
    }
    gte_ldv3(point0, point1, point3);
    face = next;
    next = face + 1;
    thisPoint2 = point2;
    gte_rtpt_b();
    nextP01 = next->m_p01;
    u32 nextP23 = next->m_p23;
    point0 = points + (nextP01 & 0xFFFF);
    point1 = points + (nextP01 >> 16);
    point2 = points + (nextP23 & 0xFFFF);
    point3 = points + (nextP23 >> 16);
    GTE_CFC2(gteFlags, 31);
    codes += 2;
    if (gteFlags & errorMask) {
      continue;
    }
    flags = face->m_flags;
    colour = face->m_colour;
    packet[0] = 9 << GPU_TAG_LEN_SHIFT;
    packet[1] = colour;
    prim = packet;
    gte_avsz3_b();
    GTE_LWC2(0, 0, thisPoint2);
    GTE_LWC2(1, 4, thisPoint2);
    mipLevel = 0;
    if (flags & FaceTri::FLAG_MIPMAP) {
      GTE_MFC2(mipLevel, 7);
    }
    GTE_STSXY3(prim, 8, 16, 24);
    gte_rtps_b();
    {
      int uv0 = face->m_uv0;
      int uv1 = *(int *)&face->m_uv1;
      int uvFourth = *(int *)&face->m_uv3;
      int clut, tpage, uvThird, uvMask, cellShift;

      GTE_CFC2(flagsThenIndex, 31);
      GTE_SWC2(14, 32, prim);
      mipLevel >>= 9;
      if (flagsThenIndex & errorMask) {
        continue;
      }
      if (mipLevel >= FACE_TRI_MIPMAP_LEVELS) {
        mipLevel = FACE_TRI_MIPMAP_LEVELS - 1;
      }
      clut = uv0 >> 16;
      uv0 >>= mipLevel;
      tpage = uv1 >> 16;
      uv1 >>= mipLevel;
      uvFourth >>= mipLevel;
      uvThird = uvFourth >> 16;
      uvMask = (0xF0F0 >> mipLevel) | 0xF0F;
      uv0 &= uvMask;
      uv1 &= uvMask;
      uvFourth &= uvMask;
      uvThird &= uvMask;
      ((u16 *)packet)[11] = tpage;
      ((u16 *)packet)[7] = clut;
      ((u16 *)packet)[6] = uv0;
      cellShift = *shift;
      flagsThenIndex = (int)((flags << 19) & 0xC0000000) >> 30;
      ((u16 *)packet)[10] = uv1;
      ((u16 *)packet)[14] = uvThird;
      ((u16 *)packet)[18] = uvFourth;
      flagsThenIndex =
          ((flagsThenIndex + 2) << cellShift) + codes[0] * 4 + mipLevel;
      ADD_PRIM(ot + flagsThenIndex, packet);
    }
    packet += sizeof(PacketFT4) / sizeof(*packet);
  }
  gPacketNext = (u8 *)packet;
}

/* A model's flat textured triangles (POLY_FT3) seen from the camera's cell,
 * Model::DrawFT4Cell's loop with three vertices. Besides its shapes: the
 * scratchpad read through a pointer (its address is then one pseudo from the
 * function's start, which loses its register and is rebuilt in the loop as the
 * original's lui), the face pointer's copy declared at the top (so it, not
 * the face pointer, is CSE's name for the face and the loop makes no
 * pointers from it), and the first face's indices read twice. */
void Model::DrawFT3Cell(FaceTri *faces, SVector *points, int count, s8 *codes) {
  s8 *visible = gModelScratch->m_cells.m_visible;
  int *shift = &gModelScratch->m_cells.m_shift;
  u32 **cellOt = &gModelScratch->m_cells.m_ot;
  int errorMask = GTE_FLAG_ERRORS;
  FaceTri *next = faces;
  u32 *packet = (u32 *)gPacketNext;
  u32 *ot;
  SVector *point0, *point1, *point2;
  u32 nextP01;
  u32 nextP23;
  FaceTri *face = next;

  codes -= 2;
  ot = *cellOt;
again:
  while (!visible[codes[3]]) {
    next++;
    codes += 2;
    if (--count == 0) {
      break;
    }
  }
  point0 = points + (next->m_p01 & 0xFFFF);
  point1 = points + (next->m_p01 >> 16);
  point2 = points + next->m_p2;
  for (; count != 0; count--) {
    int gteFlags, flagsThenIndex, mipLevel;
    u32 flags;
    u32 colour;
    u32 *prim;

    if (!visible[codes[3]]) {
      goto again;
    }
    gte_ldv3(point0, point1, point2);
    face = next;
    next = face + 1;
    codes += 2;
    gte_rtpt_b();
    nextP01 = next->m_p01;
    nextP23 = next->m_p2;
    flags = face->m_flags;
    packet[0] = 7 << GPU_TAG_LEN_SHIFT;
    point0 = points + (nextP01 & 0xFFFF);
    point1 = points + (nextP01 >> 16);
    point2 = points + nextP23;
    prim = packet;
    GTE_CFC2(gteFlags, 31);
    if (gteFlags & errorMask) {
      continue;
    }
    {
      int uv0 = face->m_uv0;
      int uv1 = face->m_uv1;
      int uv2 = *(int *)&face->m_uv2;
      int clut, tpage, uvMask, cellShift;

      GTE_STSXY3(prim, 8, 16, 24);
      gte_avsz3_b();
      mipLevel = 0;
      colour = face->m_colour;
      packet[1] = colour;
      if (flags & FaceTri::FLAG_MIPMAP) {
        GTE_MFC2(mipLevel, 7);
      }
      mipLevel >>= 9;
      if (mipLevel >= FACE_TRI_MIPMAP_LEVELS) {
        mipLevel = FACE_TRI_MIPMAP_LEVELS - 1;
      }
      clut = uv0 >> 16;
      uv0 >>= mipLevel;
      tpage = uv1 >> 16;
      uv1 >>= mipLevel;
      uv2 >>= mipLevel;
      uvMask = (0xF0F0 >> mipLevel) | 0xF0F;
      uv0 &= uvMask;
      uv1 &= uvMask;
      uv2 &= uvMask;
      ((u16 *)packet)[11] = tpage;
      ((u16 *)packet)[7] = clut;
      ((u16 *)packet)[6] = uv0;
      cellShift = *shift;
      flagsThenIndex = (int)((flags << 19) & 0xC0000000) >> 30;
      ((u16 *)packet)[10] = uv1;
      ((u16 *)packet)[14] = uv2;
      flagsThenIndex =
          ((flagsThenIndex + 2) << cellShift) + codes[0] * 4 + mipLevel;
      ADD_PRIM(ot + flagsThenIndex, packet);
    }
    packet += sizeof(PacketFT3) / sizeof(*packet);
  }
  gPacketNext = (u8 *)packet;
}

/* A model's shaded textured triangles (POLY_GT3) seen from the camera's cell,
 * Model::DrawFT3Cell's loop with three colours and the mipmap always taken; the
 * packet's copy for the swc2s made after the flags' test (made before it, it
 * overlaps the flags and takes another register). */
void Model::DrawGT3Cell(FaceTriG *faces, SVector *points, int count,
                        s8 *codes) {
  s8 *visible = gModelScratch->m_cells.m_visible;
  int *shift = &gModelScratch->m_cells.m_shift;
  u32 **cellOt = &gModelScratch->m_cells.m_ot;
  int errorMask = GTE_FLAG_ERRORS;
  FaceTriG *next = faces;
  u32 *packet = (u32 *)gPacketNext;
  u32 *ot;
  SVector *point0, *point1, *point2;
  u32 nextP01;
  FaceTriG *face = next;

  codes -= 2;
  ot = *cellOt;
again:
  while (!visible[codes[3]]) {
    next++;
    codes += 2;
    if (--count == 0) {
      break;
    }
  }
  point0 = points + (next->m_p01 & 0xFFFF);
  point1 = points + (next->m_p01 >> 16);
  point2 = points + next->m_p2;
  for (; count != 0; count--) {
    int gteFlags, flagsThenIndex, mipLevel;
    u32 flags;
    u32 *prim;
    u32 *colours;
    u32 colour0, colour1, colour2;

    if (!visible[codes[3]]) {
      goto again;
    }
    gte_ldv3(point0, point1, point2);
    face = next;
    next = face + 1;
    codes += 2;
    gte_rtpt_b();
    nextP01 = next->m_p01;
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
    prim = packet;
    {
      int uv0 = face->m_uv0;
      int uv1 = face->m_uv1;
      int uv2 = *(int *)&face->m_uv2;
      int clut, tpage, uvMask, cellShift;

      packet[0] = 9 << GPU_TAG_LEN_SHIFT;
      packet[1] = colour0;
      packet[4] = colour1;
      packet[7] = colour2;
      GTE_STSXY3(prim, 8, 20, 32);
      gte_avsz3_b();
      GTE_MFC2(mipLevel, 7);
      mipLevel >>= 9;
      if (mipLevel >= FACE_TRI_MIPMAP_LEVELS) {
        mipLevel = FACE_TRI_MIPMAP_LEVELS - 1;
      }
      clut = uv0 >> 16;
      uv0 >>= mipLevel;
      tpage = uv1 >> 16;
      uv1 >>= mipLevel;
      uv2 >>= mipLevel;
      uvMask = (0xF0F0 >> mipLevel) | 0xF0F;
      uv0 &= uvMask;
      uv1 &= uvMask;
      uv2 &= uvMask;
      ((u16 *)packet)[13] = tpage;
      ((u16 *)packet)[7] = clut;
      ((u16 *)packet)[6] = uv0;
      ((u16 *)packet)[12] = uv1;
      ((u16 *)packet)[18] = uv2;
      cellShift = *shift;
      flagsThenIndex = (int)((flags << 19) & 0xC0000000) >> 30;
      flagsThenIndex =
          ((flagsThenIndex + 2) << cellShift) + codes[0] * 4 + mipLevel;
      ADD_PRIM(ot + flagsThenIndex, packet);
    }
    packet += sizeof(PacketGT3) / sizeof(*packet);
  }
  gPacketNext = (u8 *)packet;
}

/* Was chunk_54 */

/* The drawing loops (docs/matching/issue-55-langimg-chunk54.md). The
 * double-drawn loops
 * (-fno-gcse) and Model::EnvMapUVs, EnvMap::SetMatrix and Model::ApplyColour
 * (unsplit addresses) are the file's second object, chunk_54c. */

/* A model's shaded textured quads (POLY_GT4) seen from the camera's cell, as
 * chunk_53's Model::DrawFT4Cell with four colours (the last two swapped, as the
 * vertices). The UVs are copied into the packet first, then read again for the
 * mipmap. */
void Model::DrawGT4Cell(FaceQuadG *faces, SVector *points, int count,
                        s8 *codes) {
  s8 *visible = gModelScratch->m_cells.m_visible;
  int *shift = &gModelScratch->m_cells.m_shift;
  u32 **cellOt = &gModelScratch->m_cells.m_ot;
  int errorMask = GTE_FLAG_ERRORS;
  FaceQuadG *next = faces;
  u32 *packet = (u32 *)gPacketNext;
  u32 *ot;
  SVector *point0, *point1, *point2, *point3;
  u32 nextP01, nextP23;
  FaceQuadG *face = next;

  codes -= 2;
  ot = *cellOt;
again:
  while (!visible[codes[3]]) {
    next++;
    codes += 2;
    if (--count == 0) {
      break;
    }
  }
  nextP01 = next->m_p01;
  nextP23 = next->m_p23;
  point0 = points + (nextP01 & 0xFFFF);
  point1 = points + (nextP01 >> 16);
  point2 = points + (nextP23 & 0xFFFF);
  point3 = points + (nextP23 >> 16);
  for (; count != 0; count--) {
    int gteFlags, flagsThenIndex, mipLevel;
    u32 flags;
    u32 *prim;
    u32 *colours;
    SVector *thisPoint2;

    if (!visible[codes[3]]) {
      goto again;
    }
    gte_ldv3(point0, point1, point3);
    face = next;
    next = face + 1;
    thisPoint2 = point2;
    gte_rtpt_b();
    nextP01 = next->m_p01;
    u32 nextP23 = next->m_p23;
    point0 = points + (nextP01 & 0xFFFF);
    point1 = points + (nextP01 >> 16);
    point2 = points + (nextP23 & 0xFFFF);
    point3 = points + (nextP23 >> 16);
    flags = face->m_flags;
    GTE_CFC2(gteFlags, 31);
    codes += 2;
    if (gteFlags & errorMask) {
      continue;
    }
    packet[0] = 12 << GPU_TAG_LEN_SHIFT;
    {
      int uv0 = face->m_uv0;
      int uv1 = face->m_uv1;
      u16 uv3 = face->m_uv3;
      u16 uv2 = face->m_uv2;

      prim = packet;
      packet[3] = uv0;
      packet[6] = uv1;
      *(u16 *)&packet[12] = uv3;
      *(u16 *)&packet[9] = uv2;
    }
    gte_avsz3_b();
    GTE_LWC2(0, 0, thisPoint2);
    GTE_LWC2(1, 4, thisPoint2);
    mipLevel = 0;
    if (flags & FaceTri::FLAG_MIPMAP) {
      GTE_MFC2(mipLevel, 7);
    }
    GTE_STSXY3(prim, 8, 20, 32);
    gte_rtps_b();
    colours = face->m_colours;
    {
      u32 colour0 = colours[0];
      u32 colour1 = colours[1];
      u32 colour2 = colours[2];
      u32 colour3 = colours[3];

      packet[1] = colour0;
      packet[4] = colour1;
      packet[7] = colour3;
      packet[10] = colour2;
    }
    {
      int uv0 = face->m_uv0;
      int uv1 = face->m_uv1;
      int uvFourth = *(int *)&face->m_uv3;
      int clut, tpage, uvThird, uvMask, cellShift;

      GTE_CFC2(flagsThenIndex, 31);
      GTE_SWC2(14, 44, prim);
      mipLevel >>= 9;
      if (flagsThenIndex & errorMask) {
        continue;
      }
      if (mipLevel >= FACE_TRI_MIPMAP_LEVELS) {
        mipLevel = FACE_TRI_MIPMAP_LEVELS - 1;
      }
      clut = uv0 >> 16;
      uv0 >>= mipLevel;
      tpage = uv1 >> 16;
      uv1 >>= mipLevel;
      uvFourth >>= mipLevel;
      uvThird = uvFourth >> 16;
      uvMask = (0xF0F0 >> mipLevel) | 0xF0F;
      uv0 &= uvMask;
      uv1 &= uvMask;
      uvFourth &= uvMask;
      uvThird &= uvMask;
      ((u16 *)packet)[13] = tpage;
      ((u16 *)packet)[7] = clut;
      ((u16 *)packet)[6] = uv0;
      cellShift = *shift;
      flagsThenIndex = (int)((flags << 19) & 0xC0000000) >> 30;
      ((u16 *)packet)[12] = uv1;
      ((u16 *)packet)[18] = uvThird;
      ((u16 *)packet)[24] = uvFourth;
      flagsThenIndex =
          ((flagsThenIndex + 2) << cellShift) + codes[0] * 4 + mipLevel;
      ADD_PRIM(ot + flagsThenIndex, packet);
    }
    packet += sizeof(PacketGT4) / sizeof(*packet);
  }
  gPacketNext = (u8 *)packet;
}

/* A model's flat quads (POLY_F4) seen from the camera's cell, as chunk_53's
 * Model::DrawFT4Cell without the texture: the depth's bias only, no code. */
void Model::DrawF4Cell(FaceQuad *faces, SVector *points, int count, s8 *codes) {
  s8 *visible = gModelScratch->m_cells.m_visible;
  int *shift = &gModelScratch->m_cells.m_shift;
  u32 **cellOt = &gModelScratch->m_cells.m_ot;
  int errorMask = GTE_FLAG_ERRORS;
  FaceQuad *next = faces;
  u32 *packet = (u32 *)gPacketNext;
  u32 *ot;
  SVector *point0, *point1, *point2, *point3;
  u32 nextP01, nextP23;
  FaceQuad *face = next;

  codes -= 2;
  ot = *cellOt;
again:
  while (!visible[codes[3]]) {
    next++;
    codes += 2;
    if (--count == 0) {
      break;
    }
  }
  nextP01 = next->m_p01;
  nextP23 = next->m_p23;
  point0 = points + (nextP01 & 0xFFFF);
  point1 = points + (nextP01 >> 16);
  point2 = points + (nextP23 & 0xFFFF);
  point3 = points + (nextP23 >> 16);
  for (; count != 0; count--) {
    int gteFlags, flagsThenIndex, area;
    u32 flags;
    u32 *prim;
    SVector *thisPoint2;

    if (!visible[codes[3]]) {
      goto again;
    }
    gte_ldv3(point0, point1, point3);
    face = next;
    next = face + 1;
    thisPoint2 = point2;
    gte_rtpt_b();
    nextP01 = next->m_p01;
    u32 nextP23 = next->m_p23;
    flags = face->m_flags;
    point0 = points + (nextP01 & 0xFFFF);
    point1 = points + (nextP01 >> 16);
    point2 = points + (nextP23 & 0xFFFF);
    point3 = points + (nextP23 >> 16);
    GTE_CFC2(gteFlags, 31);
    if (gteFlags & errorMask) {
      continue;
    }
    prim = packet;
    packet[0] = 5 << GPU_TAG_LEN_SHIFT;
    packet[1] = face->m_colour;
    GTE_MFC2(area, 24);
    GTE_STSXY3(prim, 8, 12, 16);
    GTE_LWC2(0, 0, thisPoint2);
    GTE_LWC2(1, 4, thisPoint2);
    codes += 2;
    GTE_RTPS_1();
    GTE_CFC2(flagsThenIndex, 31);
    if (flagsThenIndex & errorMask) {
      continue;
    }
    GTE_SWC2(14, 20, prim);
    {
      int cellShift = *shift;

      flagsThenIndex = (int)((flags << 19) & 0xC0000000) >> 30;
      flagsThenIndex = (flagsThenIndex + 2) << cellShift;
      ADD_PRIM(ot + flagsThenIndex, packet);
    }
    packet += sizeof(PacketF4) / sizeof(*packet);
  }
  gPacketNext = (u8 *)packet;
}

/* The drawing functions by face kind and the UVs' and colour's words, this
 * file's .data (0x800C88FC) */
int gModelPalette = 0;
int gModelColour = MODEL_COLOUR_NEUTRAL;
Model *gModelInScratch = 0;
FaceDrawFn gModelDrawByKind[MODEL_KIND_COUNT] = {0,
                                                 0,
                                                 0,
                                                 0,
                                                 0,
                                                 (FaceDrawFn)Model::DrawF3,
                                                 (FaceDrawFn)Model::DrawF3Semi,
                                                 (FaceDrawFn)Model::DrawG3,
                                                 (FaceDrawFn)Model::DrawG3Semi,
                                                 (FaceDrawFn)Model::DrawF4,
                                                 (FaceDrawFn)Model::DrawF4Semi,
                                                 (FaceDrawFn)Model::DrawG4,
                                                 (FaceDrawFn)Model::DrawG4Semi,
                                                 (FaceDrawFn)Model::DrawFT3,
                                                 (FaceDrawFn)Model::DrawGT3,
                                                 (FaceDrawFn)Model::DrawFT4,
                                                 (FaceDrawFn)Model::DrawGT4,
                                                 (FaceDrawFn)Model::DrawF3Env,
                                                 (FaceDrawFn)Model::DrawG3Env,
                                                 (FaceDrawFn)Model::DrawF4Env,
                                                 (FaceDrawFn)Model::DrawG4Env,
                                                 (FaceDrawFn)Model::DrawFT3Env,
                                                 (FaceDrawFn)Model::DrawGT3Env,
                                                 (FaceDrawFn)Model::DrawFT4Env,
                                                 (FaceDrawFn)Model::DrawGT4Env};
CellDrawFn gModelDrawByKindCell[MODEL_KIND_COUNT] = {
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    (CellDrawFn)Model::DrawF4Cell,
    0,
    0,
    0,
    (CellDrawFn)Model::DrawFT3Cell,
    (CellDrawFn)Model::DrawGT3Cell,
    (CellDrawFn)Model::DrawFT4Cell,
    (CellDrawFn)Model::DrawGT4Cell,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0};
