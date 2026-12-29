#ifndef LANGIMG_PLANE_H
#define LANGIMG_PLANE_H

// chunk_65's planes: a normal (held by pointer) and a distance, and a
// point's distance from them (the products >> 26: the normals are 4.12 << 2
// or more). The view frustum's (frustum.h) and chunk_48's tests are on them.
// Plane is a placeholder name.

#include "common.h"
#include "langimg/vector.h"

#ifdef __cplusplus
extern "C" {
#endif

// A plane: its normal, and its distance with the normal's side in the top
// bit (set: the normal taken the other way)
struct Plane {
  Vector3 *m_n;
  int m_d : 31;
  int m_flip : 1;

  Plane *Init();                    // the constructor: no normal, distance 0
  void Set(Vector3 *n, Vector3 *v); // the plane through v with the normal n
  void SetPoint(Vector3 *v);        // its distance, from v on it
  int DistXZ(Vector3 *v);           // v's distance from it, on x and z only
  int Dist(Vector3 *v);             // v's distance from it
};

#ifdef __cplusplus
}
#endif

#endif
