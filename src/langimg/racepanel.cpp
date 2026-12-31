#include "langimg/racepanel.h"
#include "common.h"
#include "langimg/dashboard.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/mesh.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/racehud.h"
#include "langimg/screen.h"
#include "langimg/shadow.h"
#include "langimg/strutil.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include <inline_c.h>
#include <libgte.h>
#include <memory.h>

/* Tables, a character grid, a list's lookups
 * (docs/matching/issue-57-langimg-chunk56.md) */

/* The start of the file's .data (0x800C89F4), before its strings: the race
 * panel's words (this file reads the first two with $gp), chunk_57's
 * colours, two words chunk_36 reads and chunk_58's dashboard: 56/57/58
 * interleave (chunk_57's data is at 0x800C8B44 too, chunk_58's at
 * 0x800C8B58), one file? */
RacePanel *RacePanel::s_instance = 0;
HudUnits *HudUnits::s_instance = 0;
RaceGap *RaceGap::s_instance = 0;
TrickMsg *TrickMsg::s_instance = 0;
// clang-format off
int gHudColours[23] = {
    0x0000FF, 0x00FF00, 0xFF0000, 0xFFFF00, 0xFF00FF, 0x00FFFF, 0x000080, 0x008000,
    0x800000, 0x808000, 0x800080, 0x008080, 0x0000C0, 0x00C000, 0xC00000, 0xC0C000,
    0xC000C0, 0x00C0C0, 0xFFFFFF, 0xC0C0C0, 0x808080, 0x505050, 0x000000,
};
// clang-format on
int gRacerColours[4] = {0x808080, 0x00FFFF, 0x008080, 0xC0C000};
int gSignImages[1] = {-1};
int gWrongWaySigns[2] = {22, 23};
DashboardDef gDashboardDef = {
    0x0001000C,
    9,
    0x0A4F,
    0,
    0x000F,
    4,
    2,
    8,
    0x14,
    0x30,
    0,
    0,
    {0, 0x00FFFFFF, 0x00A0A0A0, 0x000000FF, 0x000000A0},
};

// The file's own helpers, not layouts (only this file uses them): a colour
// stored where it isn't aligned, and four characters copied as a word
struct PackedWord {
  int word;
} __attribute__((packed));
struct Str4 {
  char chars[4];
};
// What ModelMesh::Part allocates its cells' arrays as (mesh.h's ModelCells;
// only this file makes them, by size and whether they have a constructor, which
// gives its calls): twelve bytes, no constructor
struct Pod12 {
  int m_words[3]; // no use as a field (only its size)
};
// Twelve bytes with an empty constructor
struct Ctor12 {
  int m_words[3]; // no use as a field (only its size)
  Ctor12() {}
};

/* key's index in the list, or -1. */
int KeyTable::Find(Font *key) {
  int index = -1;
  int i;

  if (m_keys) {
    i = 0;
    while (index == -1) {
      if (i >= m_count) {
        break;
      }
      if (m_keys[i] == key) {
        index = i;
      }
      i++;
    }
  }
  return index;
}

/* The list's first empty place, or -1. */
int KeyTable::FirstFree() {
  int index = -1;
  int i;

  if (m_keys) {
    i = 0;
    while (index == -1) {
      if (i >= m_count) {
        break;
      }
      if (!m_keys[i]) {
        index = i;
      }
      i++;
    }
  }
  return index;
}

Font *KeyTable::Key(int i) { return m_keys[i]; }

/* The value at (x, y): a binary search of x's spans for y. */
int KernTable::Get(short first, short second) {
  KernSpan *spans;
  int kerning = 0;
  int low;
  int high;
  int mid;
  int spanChar;

  if (first >= KERN_FIRST_CHAR && second >= KERN_FIRST_CHAR) {
    spans = m_spans[first - KERN_FIRST_CHAR];
    if (spans) {
      if (first > KERN_LAST_CHAR) {
        return KERN_OUTSIDE;
      }
      if (second > KERN_LAST_CHAR) {
        return KERN_OUTSIDE;
      }
      low = 0;
      high = m_counts[first - KERN_FIRST_CHAR] - 1;
      if (second >= spans[0].m_char && spans[high].m_char >= second) {
        do {
          mid = (low + high) >> 1;
          spanChar = spans[mid].m_char;
          if (second < spanChar) {
            high = mid - 1;
          } else if (spanChar < second) {
            low = mid + 1;
          } else {
            kerning = spans[mid].m_kern * 125 >> 5; // 125 / 32ths
            break;
          }
        } while (low <= high);
      }
    }
  }
  return kerning;
}

ModelCells::ModelCells() { memset(this, 0, sizeof(ModelCells)); }

ModelCells::~ModelCells() {
  if (m_codes) {
    delete[] m_codes;
    m_codes = 0;
  }
  if (m_unusedKind2) {
    delete[] (u8 *)m_unusedKind2;
    m_unusedKind2 = 0;
  }
  if (m_unusedKind1) {
    delete[] (u8 *)m_unusedKind1;
    m_unusedKind1 = 0;
  }
  if (m_unusedKind3) {
    delete[] (u8 *)m_unusedKind3;
    m_unusedKind3 = 0;
  }
  if (m_spheres) {
    delete[] m_spheres;
    m_spheres = 0;
  }
  if (m_copyRuns) {
    delete[] (u8 *)m_copyRuns;
    m_copyRuns = 0;
  }
  if (m_copyPositions) {
    delete[] (u8 *)m_copyPositions;
    m_copyPositions = 0;
  }
  if (m_envUVs) {
    delete[] m_envUVs;
    m_envUVs = 0;
  }
  if (m_unusedKind7) {
    delete[] (u8 *)m_unusedKind7;
    m_unusedKind7 = 0;
  }
  if (m_unusedKind8) {
    delete[] (u8 *)m_unusedKind8;
    m_unusedKind8 = 0;
  }
}

ModelMesh::ModelMesh() { Reset(); }

void ModelMesh::Reset() {
  Vector3 zero;

  m_flags = FLAG_OWN_FACES;
  m_faces = 0;
  m_unused24 = 0;
  m_points = 0;
  m_faceCount = 0;
  m_pointCount = 0;
  zero.Zero();
  m_unusedCentre.Copy(zero);
  m_radius = 0;
  m_unused20 = 0;
  m_cells = 0;
}

void ModelMesh::Free() {
  if (m_flags & FLAG_OWN_FACES) {
    if (m_faces) {
      delete[] m_faces;
      m_faces = 0;
    }
    m_flags &= ~FLAG_OWN_FACES;
  }
  Part(PART_CELLS, 0);
  if (m_unused24) {
    delete[] m_unused24;
    m_unused24 = 0;
  }
  m_pointCount = 0;
}

ModelMesh::~ModelMesh() { Free(); }

/* One of the mesh's cells' arrays allocated, or freed (by kind: mesh.h). */
void ModelMesh::Part(int kind, int alloc) {
  if (alloc) {
    ModelCells *cells;

    if (!m_cells) {
      m_cells = new ModelCells;
    }
    switch (kind) {
    case PART_KIND1:
      cells = m_cells;
      if (!cells->m_unusedKind1 && m_faceCount) {
        cells->m_unusedKind1 = new Pod12[m_faceCount];
      }
      break;
    case PART_KIND2:
      cells = m_cells;
      if (!cells->m_unusedKind2 && m_faceCount) {
        cells->m_unusedKind2 = new int[m_faceCount];
      }
      break;
    case PART_KIND3:
      cells = m_cells;
      if (!cells->m_unusedKind3 && m_faceCount) {
        cells->m_unusedKind3 = new Pod12[m_faceCount];
      }
      break;
    case PART_COPY_POSITIONS:
      cells = m_cells;
      if (!cells->m_copyPositions && cells->m_copyCount) {
        cells->m_copyPositions = new Ctor12[cells->m_copyCount];
      }
      break;
    case PART_SPHERES:
      cells = m_cells;
      if (!cells->m_spheres && cells->m_sphereCount) {
        cells->m_spheres = new Sphere[cells->m_sphereCount];
      }
      break;
    case PART_ENV_UVS:
      cells = m_cells;
      if (!cells->m_envUVs && m_pointCount) {
        cells->m_envUVs = new u32[m_pointCount];
      }
      break;
    case PART_KIND7:
      break;
    case PART_KIND8:
      break;
    }
  } else {
    ModelCells *cells = m_cells;

    if (cells) {
      switch (kind) {
      case PART_CELLS:
        if (m_cells) {
          delete m_cells;
          m_cells = 0;
        }
        break;
      case PART_KIND1:
        if (cells->m_unusedKind1) {
          delete[] (u8 *)cells->m_unusedKind1;
          m_cells->m_unusedKind1 = 0;
        }
        break;
      case PART_KIND2:
        if (cells->m_unusedKind2) {
          delete[] (u8 *)cells->m_unusedKind2;
          m_cells->m_unusedKind2 = 0;
        }
        break;
      case PART_KIND3:
        if (cells->m_unusedKind3) {
          delete[] (u8 *)cells->m_unusedKind3;
          m_cells->m_unusedKind3 = 0;
        }
        break;
      case PART_COPY_POSITIONS:
        if (cells->m_copyPositions) {
          delete[] (u8 *)cells->m_copyPositions;
          m_cells->m_copyPositions = 0;
        }
        break;
      case PART_SPHERES:
        if (cells->m_spheres) {
          delete[] cells->m_spheres;
          m_cells->m_spheres = 0;
        }
        break;
      case PART_ENV_UVS:
        if (cells->m_envUVs) {
          delete[] cells->m_envUVs;
          m_cells->m_envUVs = 0;
        }
        break;
      case PART_KIND7:
        if (cells->m_unusedKind7) {
          delete[] (u8 *)cells->m_unusedKind7;
          m_cells->m_unusedKind7 = 0;
        }
        break;
      case PART_KIND8:
        if (cells->m_unusedKind8) {
          delete[] (u8 *)cells->m_unusedKind8;
          m_cells->m_unusedKind8 = 0;
        }
        break;
      }
    }
  }
}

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

void RacePanel::InitFonts() {
  gRaceFont0[0] = (Font *)Vrm::s_table[19];
  gRaceFont0[1] = (Font *)Vrm::s_table[18];
  gRaceFont0[2] = (Font *)Vrm::s_table[17];
  gRaceFont0[3] = (Font *)Vrm::s_table[20];
}

void RacePanel::SetUnits(int units) {
  gGameState.m_settings.m_speedUnits = units;
  RacePanel::Get()->m_units[0] = HudUnits::Get()->m_units[units];
  RacePanel::Get()->m_units[1] = HudUnits::Get()->m_units[units];
}

// A rectangle's four values set, as setRECT does
static inline void SetRect(short *rect, int x, int y, int width, int height) {
  rect[0] = x;
  rect[1] = y;
  rect[2] = width;
  rect[3] = height;
}

/* The progress gauge's ends (gProgressGauge: x0, x1, y0, y1) from the screens'
 * layout, when its flag is set. */
// The second's width and the third's x read into locals first give the loads'
// order.
void Display::PlaceProgressGauge(CModuleMr3 *module) {
  short *gauge;
  int edge;
  Screen *screen;
  Screen *view;

  if (gGameState.m_bit.m_bothGauges) {
    gauge = gProgressGauge;
    if (!(module->m_race->m_mode & Race::MODES_TWO_PLAYERS)) {
      screen = m_screens.Get(module->m_panelScreen[0]);
      {
        // A workaround: the bottom, the right and the height pinned to the
        // original's registers (as pseudos the height is tied to the bottom's
        // load and the right takes $a0), and the left's load kept first by a
        // barrier (a pinned value gets no boost from sched1, so the left, a
        // pseudo, sank under the other two). The stores written out: SetRect
        // copies its parameters into pseudos.
        int left = screen->m_left;

        DELAY_SLOT_BARRIER();
        register int bottom asm("$2") = screen->m_bottom;
        register int right asm("$5") = screen->m_right;
        register int lastRow asm("$4") = bottom - 1;

        gauge[0] = left;
        gauge[1] = right;
        gauge[2] = lastRow;
        gauge[3] = lastRow;
      }
    } else {
      screen = m_screens.Get(module->m_hudScreen[0]);
      view = m_screens.Get(module->m_viewScreen[0]);
      if (gGameState.m_settings.m_splitMode == 1) {
        int top = screen->m_top;

        edge = view->x + view->w;
        SetRect(gauge, edge, edge, top, view->m_bottom);
      } else {
        int x = view->m_left;

        edge = view->y + view->h;
        SetRect(gauge, x, view->m_right, edge, edge);
      }
    }
  }
}

/* The layouts' index: by the race mode x's bit (its size in bits, by the GTE's
 * leading zeros), the race's kind b (of 9) and the player c (of 2). */
int HudLayoutList::Index(int mode, int kind, int player) {
  int leadingZeros;

  GTE_LZC(leadingZeros, mode);
  return (kind + (32 - leadingZeros) * HUD_LAYOUT_KINDS) * HUD_LAYOUT_PLAYERS +
         player;
}

HudLayout *HudLayoutList::Find(int mode, int kind, int player) {
  return m_layouts[Index(mode, kind, player)];
}

/* The panel's strings emptied. */
void RacePanel::Clear() {
  int i;

  // the times indexed [i][0..2] as if a row's three: [i][2] is [i + 1][0],
  // so the last time of row 1 is never emptied (the original's stores)
  for (i = 0; i < RACE_PANEL_ROWS; i++) {
    m_times[i][0][0] = 0;
    m_times[i][1][0] = 0;
    m_times[i][2][0] = 0;
    m_place[i][0] = 0;
    m_lap[i][0] = 0;
    m_topSpeed[i].m_s[0] = 0;
    m_speed[i][0] = 0;
  }
  m_best[0] = 0;
  m_lapTime[0] = 0;
  m_racers[0] = 0;
  m_laps[0] = 0;
  memset(m_units, 0, sizeof(m_units));
  memset(m_icons, 0, sizeof(m_icons));
  memset(m_unused108, 0, sizeof(m_unused108));
}

/* The panel set up: its cells, the riders' count and the laps. */
void RacePanel::Setup(CModuleMr3 *module) {
  int i;
  int j;

  RacePanel::Clear();
  if (gGameState.m_mode == GameState::MODE_TRIAL) {
    for (i = 0; i < RACE_PANEL_ROWS; i++) {
      m_lap[i][0] = Font::CHAR_ICON;
      m_lap[i][1] = 0x1C; // its Vrm::s_table index
      m_lap[i][2] = ' ';
      m_lap[i][3] = '0';
      m_lap[i][4] = 0;
    }
  } else if (gGameState.m_mode == GameState::MODE_FREESTYLE) {
    for (j = 0; j < 2; j++) {
      m_lap[j][0] = 0;
    }
  }
  m_laps[0] = '/';
  m_laps[1] = module->m_race->m_laps + '0';
  if ((u32)module->m_race->m_laps >= 2) {
    memcpy(&m_laps[2], " Laps", 6);
  } else {
    memcpy(&m_laps[2], " Lap", 5);
  }
  SetRacers(module);
  if (module->m_race->m_record) {
    SetBest(module);
  }
  RacePanel::SetUnits(gGameState.m_settings.m_speedUnits);
}

/* How many bikes are racing, and the mode's marker. */
void RacePanel::SetRacers(CModuleMr3 *module) {
  RaceEntry *entry;
  RaceEntry *end;
  int count;

  m_racers[0] = '/';
  count = 0;
  end = &module->m_race->m_entries[0];
  entry = &module->m_race->m_entries[Race::MAX_ENTRIES - 1];
  do {
    // m_bits.m_racing, as a shift of the word (the bit-field builds otherwise)
    if (((u32)entry->m_flags >> 6) & 1) {
      count++;
    }
  } while (entry-- != end);
  m_racers[1] = count + '0';
  if (module->m_race->m_mode & Race::MODES_TWO_PLAYERS) {
    m_mark[0] = 0;
  } else {
    memcpy(m_mark, " \x82", 3);
  }
}

void RacePanel::SetBest(CModuleMr3 *module) {
  int time = module->m_race->m_record->m_one.m_value;

  if (time != -1) {
    TimeToStr(m_best, time, 0);
  } else {
    m_best[0] = 0;
  }
}

// Each track's speed limit, for RacePanel::SetTopSpeed
int gTrackSpeedLimits[GAME_TRACK_IDS] = {
    KMH(90),  KMH(300), KMH(90),  KMH(80),  KMH(120), KMH(120),
    KMH(300), KMH(300), KMH(300), KMH(300), KMH(300), KMH(30),
    KMH(30),  KMH(100), KMH(200), KMH(200), KMH(500), KMH(500),
};

/* A rider's speed, when past the mode's limit. */
int RacePanel::SetTopSpeed(RaceEntry *entry) {
  int over = 0;
  int topSpeed = entry->m_topSpeed;
  int index = entry->m_index;

  if (gTrackSpeedLimits[gGameState.m_track] < topSpeed) {
    over = 1;
    *IntToStr(m_topSpeed[index].m_s, SpeedInUnits(topSpeed)) = 0;
  }
  return over;
}

// The chunk's -fmove-all-movables hoists the times'
// base, f * 32 and -1 (the original's $s5-$s7); one variable for the colour
// stored in each arm isn't a movable (two sets) and keeps the original's two
// stores.
/* A row's three times around the k-th, the k-th highlighted. */
void RacePanel::SetLapTimes(int row, Race *run, int lap, int entry) {
  int laps[3];
  int highlighted;
  int i;
  int time;

  highlighted = 2; // the last of the three
  if (gGameState.m_mode == GameState::MODE_TRIAL) {
    char *text = m_times[0][row];

    if (run->m_lapTimes[entry][0] != (u32)-1) {
      TimeToStr(text, run->m_lapTimes[entry][0], 0);
    }
  } else {
    if (run->m_settings->m_lapZeroFromStart && lap == -1) {
      lap = 0;
    }
    if (lap >= 0) {
      laps[0] = lap - 2;
      laps[1] = lap - 1;
      laps[2] = lap;
      while (laps[0] < 0) {
        laps[0] = laps[1];
        laps[1] = laps[2];
        laps[2] = -1;
        highlighted--;
      }
    } else {
      laps[0] = laps[1] = laps[2] = -1;
    }
    for (i = 2; i >= 0; i--) {
      char *text = m_times[i][row];

      time = -1;
      if (laps[i] >= 0) {
        time = run->m_lapTimes[entry][laps[i]];
      }
      if (time != -1) {
        if (time != 0) {
          TimeToStr(text + 4, time, 0);
          {
            // A workaround: the colour word pinned to $t1, the original's (a
            // reload register there, as for a constant whose pseudo got none);
            // as a pseudo it takes $v0.
            register int colourWord asm("$9");

            if (highlighted == i) {
              colourWord = 0xFFFF << 8 | Font::CHAR_COLOUR; // yellow
              ((PackedWord *)text)->word = colourWord;
            } else {
              colourWord = 0xFFFFFF << 8 | Font::CHAR_COLOUR; // white
              ((PackedWord *)text)->word = colourWord;
            }
          }
        } else {
          text[0] = 0;
        }
      } else {
        text[0] = 0;
      }
    }
  }
}

/* A grid cell: col's value as a digit (from '1'), or '-'. */
void RacePanel::SetPlace(int row, Race *race, int progress, int entry) {
  char *text = m_place[row];
  int place = race->m_placeOf[entry];

  text[1] = 0;
  if (place >= 0 && progress >= 0) {
    text[0] = place + '1';
  } else {
    text[0] = '-';
  }
}

void RacePanel::SetSpeed(int row, RaceEntry *entry, int kind) {
  char *text = m_speed[row];
  int speed = 0;

  if ((u32)(kind - RaceEntry::KIND_PLAYER) < 2) { // a player or the AI
    int units = SpeedInUnits(entry->m_bike->Speed());

    speed = (units ^ (units >> 31)) - (units >> 31);
  }
  if (speed < 1000) { // three digits at most
    IntToStr(text, speed);
  } else {
    *(Str4 *)text = *(Str4 *)"999";
  }
}

void RacePanel::SetIcon(int row, RaceEntry *entry, CModuleMr3 *module,
                        int lap) {
  void *message = 0;
  Race *run = module->m_race;

  if (module->m_frames & 4) { // blinking
    switch (entry->m_flagBytes[1]) {
    case RaceEntry::MODE_NOT_STARTED:
      message = "NOT STARTED";
      break;
    case RaceEntry::MODE_ARRIVED:
      if (run->m_kind == Race::STATE_RACING) {
        message = "FINISHED";
      }
      break;
    case RaceEntry::MODE_ELIMINATED:
      message = "GAME OVER";
      break;
    default:
      if (lap == -1) {
        message = "RUN TO START";
      }
      break;
    }
  }
  m_icons[row] = message;
}

void RacePanel::SetLap(int row, int lap, int max) {
  char *text = m_lap[row];

  if (gGameState.m_mode == GameState::MODE_FREESTYLE) {
    IntToStr(text, lap);
  } else if (gGameState.m_mode == GameState::MODE_TRIAL) {
    IntToStrPad(text + 2, lap, 2, ' ');
  } else {
    text[1] = 0;
    if (lap >= 0) {
      if (max < lap) {
        lap = max;
      }
      text[0] = lap + '1';
    } else {
      text[0] = '-';
    }
  }
}

// The do { } while (0) gives the time and the pointer the original's registers.
/* The lap's time, coloured by how fast; dashes past 9999998. */
void RacePanel::SetLapTime(Race *run) {
  int time = run->m_timeLimit;
  char *text = &m_lapTime[3];
  int colour;

  m_lapTime[0] = Font::CHAR_ICON;
  m_lapTime[1] = 0x1F; // its Vrm::s_table index
  m_lapTime[2] = ' ';
  if (time <= 9999998) { // what the clock shows at most
    if (time >= 0) {
      TimeToStrMinSec(&m_lapTime[7], time, 2);
      if (time < SECONDS(5)) {
        colour = 0xFF; // red
      } else if (time < SECONDS(15)) {
        colour = 0x80FF; // orange
      } else {
        colour = 0xFFFF; // yellow
      }
      ((PackedWord *)text)->word = (colour << 8) | Font::CHAR_COLOUR;
    } else {
      m_lapTime[3] = 0;
    }
  } else {
    {
      // A workaround: the dashes' colour word pinned to $a3, the original's (a
      // pseudo takes $v1), and stored through q, the pointer's register before
      // it moves on: OPAQUE keeps GCC from folding q into &m_lapTime[3] at the
      // store.
      register int dashesWord asm("$7") = 0xC0C0C001;

      OPAQUE(text);
      ((PackedWord *)text)->word = dashesWord;
    }
    text = &m_lapTime[7];
    text[4] = '-';
    text[5] = '-';
    text[6] = '-';
    text[7] = 0;
  }
}

/* A row of the panel, for the rider shown. */
void RacePanel::UpdateRow(int row, CModuleMr3 *module) {
  HudContext *context;
  RaceEntry *entry;
  int index;
  int lap;
  int mode;
  int progress;
  int laps;
  int max;

  if (row == -1) {
    return;
  }
  context = &gHudContext;
  entry = context->m_entry;
  index = context->m_index;
  lap = entry->m_lap;
  mode = entry->m_bits.m_kind;
  laps = module->m_race->m_laps;
  max = laps - 1;
  if (lap >= laps) {
    lap = max;
  }
  progress = entry->m_lapProgress;
  if (gGameState.m_mode != GameState::MODE_TRIAL) {
    SetLap(row, lap, max);
  }
  SetLapTimes(row, module->m_race, lap, index);
  if (gGameState.m_mode != GameState::MODE_TRIAL) {
    SetPlace(row, module->m_race, progress, index);
  }
  SetSpeed(row, entry, mode);
  SetIcon(row, entry, module, lap);
  SetLapTime(module->m_race);
}
