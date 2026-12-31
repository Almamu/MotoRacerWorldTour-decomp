#include "langimg/mesh.h"
#include "langimg/mr3.h"
#include <memory.h>

/* The models' meshes (mesh.h): their cells (ModelCells) and the meshes made,
 * reset, freed and given their arrays (ModelMesh::Part), GCC 2.91.66, -G5956,
 * split addresses, -fmove-all-movables -fwritable-strings (the race panel's
 * flags), between the kerning tables' file (kerntable.cpp) and the shadows'
 * (shadow.cpp); it has no data (docs/source_files.md,
 * docs/matching/issue-57-langimg-chunk56.md). */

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
