#ifndef LANGIMG_SHADOW_H
#define LANGIMG_SHADOW_H

// chunk_56's shadows (by the look of them: a grey, semi-transparent textured
// patch laid on the ground under a racer, two per RaceEntry at its 0x54 and
// 0xC8): a mesh of four quads on nine points (Vrm::s_table[37]'s texture split
// in two each way), turned to the racer's heading and sized to its box, its
// points set on the collision surface's height under them, drawn just in front
// of the ground for each screen that sees it. Shadow is a placeholder name.

#include "common.h"
#include "langimg/collision.h"
#include "langimg/matrix.h"
#include "langimg/mesh.h"
#include "langimg/svector.h"
#include "langimg/vector.h"
#include <libgte.h>

// A shadow's mesh: a grid of SHADOW_GRID_SIZE by SHADOW_GRID_SIZE quads
#define SHADOW_GRID_SIZE 2
#define SHADOW_GRID_QUADS 4
#define SHADOW_GRID_POINTS 9

// A shadow (0x74 bytes)
struct Shadow {
  Matrix m_mat;     // where it is, turned to the heading
  CollPos m_coll;   // 0x20: where it is on the collision surface
  ModelMesh m_mesh; // 0x40: its points (SVECTORs) and quads (ShadowQuads)
  int m_visible[2]; // 0x6C: seen by each player's screen

  // Made at pos in grey (its mesh; 0 when out of memory), its mesh freed,
  // placed at pos unturned, turned to place and sized to the box
  // boxMin..boxMax when a screen sees it, its points set on the ground, drawn
  // for a player's screen
  int Init(Vector3 *pos, int grey);
  void Free();
  void Place(Vector3 *pos);
  void Update(Matrix *place, Vector3 *boxMin, Vector3 *boxMax);
  void FitGround();
  void Draw(int player);
  // Its quads and points, as its mesh keeps them
  MeshFace *Quads() { return (MeshFace *)m_mesh.m_faces; }
  SVector *Points() { return m_mesh.m_points; }

private:
  // Place's body: its matrix unturned, at pos (racepanel.cpp)
  void UnturnedAt(Vector3 *pos);
};

// Its quads and points as new[] makes them (their constructors empty, as the
// original's)
struct ShadowQuad : MeshFace {
  ShadowQuad() {}
};
struct ShadowPoint : SVector {
  ShadowPoint() {}
};

#endif
