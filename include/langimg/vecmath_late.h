#ifndef LANGIMG_VECMATH_LATE_H
#define LANGIMG_VECMATH_LATE_H

#include "langimg/svector.h"
#include "langimg/vecmath.h"
#include <libgte.h>

// The bodies of Matrix::Rotation and SVector::FromVector, which a file
// includes after its code. The calls before an inline's body stay calls, so
// GCC writes the function out, once per file that calls it, after the file's
// other functions (its static initializer too): the copies of the original,
// one at the end of each file that uses them (docs/source_files.md, "Deferred
// inlines end a file").

inline void SVector::FromVector(const Vector3 &s) {
  short x = s.vx;
  short y = s.vy;
  short z = s.vz;

  vx = x;
  vy = y;
  vz = z;
}

inline void Matrix::Rotation(SVector *r) {
  this->RotationXYZ(r->vx, r->vy, r->vz);
}

#endif
