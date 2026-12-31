#include "langimg/shadow.h"
#include "langimg/mr3.h"
#include <inline_c.h>
#include <memory.h>

/* The shadows (shadow.h): a patch of textured quads made, placed under a
 * racer, fitted to the ground and drawn, GCC 2.91.66, -G5956, split
 * addresses, -fmove-all-movables -fwritable-strings (the race panel's flags),
 * between the meshes' file (mesh.cpp) and the race panel's (racepanel.cpp);
 * it has no data (docs/source_files.md,
 * docs/matching/issue-57-langimg-chunk56.md). */

// The camera at p, unturned (Shadow::Place's body)
inline void Shadow::UnturnedAt(Vector3 *pos) {
  m_mat.m[0][0] = ONE;
  m_mat.t[0] = 0;
  m_mat.m[0][2] = 0;
  m_mat.m[0][1] = 0;
  m_mat.m[1][1] = ONE;
  m_mat.t[1] = 0;
  m_mat.m[1][2] = 0;
  m_mat.m[1][0] = 0;
  m_mat.m[2][2] = ONE;
  m_mat.t[2] = 0;
  m_mat.m[2][1] = 0;
  m_mat.m[2][0] = 0;
  {
    int x = pos->vx;
    int y = pos->vy;
    int z = pos->vz;

    m_mat.t[0] = x;
    m_mat.t[1] = y;
    m_mat.t[2] = z;
  }
  {
    CollPos *coll = &m_coll;

    memset(coll, 0, sizeof(*coll));
    coll->m_lastFace = (CollFace *)-1;
    m_coll.m_pos.Set(*pos);
  }
}

/* A camera at p with a quad of four textured squares in grey n: nine
 * vertices, the texture's corners split in two each way. */
// The colour (a MeshColour, SImode): its stack slot comes after the rest of the
// frame, 0x40, above the calls' returned temporary at 0x20, as in the original.
// As a u8[4] (BLKmode) it gets its slot at its declaration, 0x20, and every
// copy's offsets move (51 aligned; group D19).
int Shadow::Init(Vector3 *pos, int grey) {
  MeshColour colour;
  VrmTexture *texture;
  int halfWidth, halfHeight, cellWidth, cellHeight;
  int i, j, k, x, y;

  UnturnedAt(pos);
  m_mesh.m_pointCount = SHADOW_GRID_POINTS;
  m_mesh.m_faceCount = SHADOW_GRID_QUADS;
  m_mesh.m_faces = new ShadowQuad[SHADOW_GRID_QUADS];
  m_mesh.m_points = new ShadowPoint[m_mesh.m_pointCount];
  if (!m_mesh.m_faces || !m_mesh.m_points) {
    Free();
    return 0;
  }
  colour.SetGrey(grey, GPU_POLY_FT4 | GPU_SEMI_TRANS);
  {
    // A workaround: the last argument pinned to $v1, the original's (it reuses
    // the register of the 1 stored before it; as a pseudo the 3 takes $v0, free
    // after the colour's bytes).
    register int lastPoint asm("$3") = 3;

    Quads()[0] = MeshFace::Quad(0x51, &colour, 0, 1, 4, lastPoint);
  }
  Quads()[1] = MeshFace::Quad(0x51, &colour, 1, 2, 5, 4);
  Quads()[2] = MeshFace::Quad(0x51, &colour, 3, 4, 7, 6);
  Quads()[3] = MeshFace::Quad(0x51, &colour, 4, 5, 8, 7);
  texture = (VrmTexture *)Vrm::s_table[37]; // the shadow's
  k = 0;
  halfWidth = ((texture->m_u3 - texture->m_u0 + 1) << 8) / 2;
  halfHeight = ((texture->m_v3 - texture->m_v0 + 1) << 8) / 2;
  cellWidth = halfWidth >> 8;
  cellHeight = halfHeight >> 8;
  for (j = 0; j < SHADOW_GRID_SIZE; j++) {
    for (i = 0; i < SHADOW_GRID_SIZE; k++, i++) {
      x = texture->m_u0 + ((i * halfWidth) >> 8);
      y = texture->m_v0 + ((j * halfHeight) >> 8);
      // subtracted from what's behind (rate 2)
      Quads()[k].m_tex.m_tpage = texture->m_tpage + (2 << GPU_DRAW_RATE_SHIFT);
      Quads()[k].m_tex.m_clut = texture->m_clut;
      Quads()[k].m_tex.m_u0 = x;
      Quads()[k].m_tex.m_v0 = y;
      Quads()[k].m_tex.m_u1 = x + cellWidth - 1;
      Quads()[k].m_tex.m_v1 = y;
      Quads()[k].m_tex.m_u2 = x + cellWidth - 1;
      {
        // A workaround: the quads' pointer, loaded again for this store, pinned
        // to $v0 as the original's (as a pseudo, $a0 and the next two loads
        // rotate).
        register MeshFace *quads asm("$2") = Quads();

        quads[k].m_tex.m_v2 = y + cellHeight - 1;
      }
      Quads()[k].m_tex.m_u3 = x;
      Quads()[k].m_tex.m_v3 = y + cellHeight - 1;
    }
  }
  return 1;
}

void Shadow::Free() {
  if (m_mesh.m_faces) {
    delete[] m_mesh.m_faces;
    m_mesh.m_faces = 0;
  }
  if (m_mesh.m_points) {
    delete[] m_mesh.m_points;
    m_mesh.m_points = 0;
  }
  m_mesh.m_pointCount = 0;
  m_mesh.m_faceCount = 0;
}

/* The camera at p, unturned. */
void Shadow::Place(Vector3 *pos) {
  m_mat.m[0][0] = ONE;
  m_mat.t[0] = 0;
  m_mat.m[0][2] = 0;
  m_mat.m[0][1] = 0;
  m_mat.m[1][1] = ONE;
  m_mat.t[1] = 0;
  m_mat.m[1][2] = 0;
  m_mat.m[1][0] = 0;
  m_mat.m[2][2] = ONE;
  m_mat.t[2] = 0;
  m_mat.m[2][1] = 0;
  m_mat.m[2][0] = 0;
  {
    int x = pos->vx;
    int y = pos->vy;
    int z = pos->vz;

    m_mat.t[0] = x;
    m_mat.t[1] = y;
    m_mat.t[2] = z;
  }
  {
    CollPos *coll = &m_coll;

    memset(coll, 0, sizeof(*coll));
    coll->m_lastFace = (CollFace *)-1;
    m_coll.m_pos.Set(*pos);
  }
}

// This times m, with m's translation through it added to this one's
inline void Matrix::ComposeWith(Matrix *other) {
  Matrix product;

  Mul(other, &product);
  ((Vector3 *)other->t)->RotateGte((Vector3 *)product.t);
  *((Vector3 *)product.t) += *((Vector3 *)t);
  *this = product;
}

/* The camera turned to m's heading and placed at its point, when a racer
 * stands on it: its grid set to the box lo..hi seen through it. */
void Shadow::Update(Matrix *place, Vector3 *boxMin, Vector3 *boxMax) {
  int seen = 0;
  int hit = 0;
  int players = 1;
  int i;
  int depth;

  if (gRace->m_race->m_mode & Race::MODES_TWO_PLAYERS) {
    players = 2;
  }
  {
    Vector3 pos;

    place->GetTrans(pos);
    for (i = 0; i < players; i++) {
      seen |= m_visible[i];
      {
        int *depthOut = &depth;

        m_visible[i] = gRace->m_frustums[i].Frustum::Contains(
            &pos, 0x3000, gRace->m_world->m_viewDistance, depthOut);
      }
      if (m_visible[i]) {
        hit = 1;
      }
    }
  }
  if (hit) {
    int cosine, sine;
    int length;

    sine = place->m[0][2];
    cosine = place->m[2][2];
    length = MathSqrt(sine * sine + cosine * cosine);
    int reachX0, reachX1, reachX2, reachZ0, reachZ1, reachZ2, centreX, centreZ,
        reachX, reachZ, leftX;

    if (length) {
      length = ONE * ONE / length; // its inverse, in 4.12
    }
    m_mat.m[1][0] = 0;
    m_mat.m[0][1] = 0;
    m_mat.m[1][1] = ONE;
    m_mat.m[2][1] = 0;
    m_mat.m[1][2] = 0;
    sine = (sine * length) >> 12;
    m_mat.m[2][0] = -sine;
    m_mat.m[0][2] = sine;
    cosine = (cosine * length) >> 12;
    m_mat.m[0][0] = cosine;
    m_mat.m[2][2] = cosine;
    m_mat.t[0] = place->t[0];
    m_mat.t[1] = place->t[1] & 0xFFFF0000; // whole units
    m_mat.t[2] = place->t[2];
    // The box's centre a vector of its own, built straight into the frustum
    // test's freed slot (r, declared here, is too big for it).
    // Workarounds, four register pins (group D19): &r in $s0, the original's
    // (set after the camera's stores; as a pseudo it takes $s2 and the box's
    // vectors rotate with it), the GTE's first input in $v0, the z difference
    // in $a3 and the first vertex pointer's load in $a0. Each is needed:
    // dropping any one is 6 to 47 off.
    Matrix boxView;
    register Matrix *boxViewPtr asm("$16") = &boxView;

    boxViewPtr->Transpose(&m_mat);
    boxViewPtr->ComposeWith(place);
    {
      Vector3 pos = (*boxMax + *boxMin) >> 5;
      Vector3 halfSize = (*boxMax - *boxMin) >> 5;
      GTE_SET_ROT_V(boxViewPtr);
      {
        register long *centreXPtr asm("$2") = &pos.vx;

        GTE_LWC2(9, 0, centreXPtr);
      }
      GTE_LWC2(10, 0, &pos.vy);
      GTE_LWC2(11, 0, &pos.vz);
      GTE_MVMVA(1, 0, 3, 3, 0);
      GTE_GET_MAC13(centreX, centreZ);
      GTE_LWC2(9, 0, &halfSize.vx);
      GTE_MTC2(0, 10);
      GTE_MTC2(0, 11);
      GTE_MVMVA(1, 0, 3, 3, 0);
      GTE_GET_MAC13(reachX0, reachZ0);
      GTE_MTC2(0, 9);
      GTE_LWC2(10, 0, &halfSize.vy);
      GTE_MTC2(0, 11);
      GTE_MVMVA(1, 0, 3, 3, 0);
      GTE_GET_MAC13(reachX1, reachZ1);
      GTE_MTC2(0, 9);
      GTE_MTC2(0, 10);
      GTE_LWC2(11, 0, &halfSize.vz);
      GTE_MVMVA(1, 0, 3, 3, 0);
      GTE_GET_MAC13(reachX2, reachZ2);
    }
    if (reachX0 < 0) {
      reachX0 = -reachX0;
    }
    if (reachX1 < 0) {
      reachX1 = -reachX1;
    }
    if (reachX2 < 0) {
      reachX2 = -reachX2;
    }
    if (reachZ0 < 0) {
      reachZ0 = -reachZ0;
    }
    if (reachZ1 < 0) {
      reachZ1 = -reachZ1;
    }
    if (reachZ2 < 0) {
      reachZ2 = -reachZ2;
    }
    reachX = reachX0 + reachX1 + reachX2;
    leftX = centreX - reachX;
    Points()[0].vx = leftX;
    Points()[3].vx = leftX;
    Points()[6].vx = leftX;
    Points()[1].vx = centreX;
    Points()[4].vx = centreX;
    Points()[7].vx = centreX;
    reachX += centreX;
    {
      // The mesh's field read here, not Points(): through the inline the
      // stores after it swap $v1 and $a0
      register SVector *points asm("$4") = m_mesh.m_points;

      points[2].vx = reachX;
    }
    Points()[5].vx = reachX;
    Points()[8].vx = reachX;
    reachZ = reachZ0 + reachZ1 + reachZ2;
    register int backZ asm("$7") = centreZ - reachZ;
    reachZ += centreZ;
    Points()[0].vz = reachZ;
    Points()[1].vz = reachZ;
    Points()[2].vz = reachZ;
    Points()[3].vz = centreZ;
    Points()[4].vz = centreZ;
    Points()[5].vz = centreZ;
    Points()[6].vz = backZ;
    Points()[7].vz = backZ;
    Points()[8].vz = backZ;
    if (!seen) {
      m_coll.m_face = 0;
    }
    FitGround();
  }
}

/* The vertices moved by the camera, each set on the ground beneath it. */
void Shadow::FitGround() {
  CollPos *coll = &m_coll;
  int count = m_mesh.m_pointCount;
  SVector *point = Points();
  int x;
  int y;
  int z;
  int pos[3];

  GTE_SET_ROT_V(&m_mat);
  GTE_SET_TRANS_V(&m_mat);
  for (; count != 0; count--) {
    gte_ldv0(point);
    GTE_MVMVA(1, 0, 0, 0, 0);
    GTE_GET_MAC(x, y, z);
    x <<= 4;
    y <<= 4;
    z <<= 4;
    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    coll->Move((Vector3 *)pos);
    if (coll->m_face) {
      point->vy = (coll->m_face->Height((Vector3 *)pos, 0) - m_mat.t[1]) >> 4;
    } else {
      point->vy = 0;
    }
    point++;
  }
}

void Shadow::Draw(int player) {
  if (m_visible[player]) {
    gModelPalette = 0;
    // 0x30 entries (0xC0 bytes) before this frame's table
    gOt = gOtBuffer->Ot() - 0x30;
    m_mesh.DrawFT4Faces(&m_mat, 0x100000); // at 1.0
    gOt = gOtBuffer->Ot();
  }
}
