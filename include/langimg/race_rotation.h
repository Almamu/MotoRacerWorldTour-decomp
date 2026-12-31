#ifndef LANGIMG_RACE_ROTATION_H
#define LANGIMG_RACE_ROTATION_H
#pragma interface

#include "langimg/matrix.h"
#include "langimg/svector.h"
#include <libgte.h>

// Matrix::Rotation (vecmath_late.h's) for the race's file that racestep.cpp
// and raceplaces.cpp are parts of here: the original's one copy of the inline
// ends that file, after its static initializer, and racestep's code calls it.
// With #pragma interface the copy is one global function, written by GCC in
// raceplaces.cpp (#pragma implementation) after the file's other functions as
// the original's, and racestep.cpp's calls reach it. A file including this
// one doesn't include vecmath_late.h.

inline void Matrix::Rotation(SVector *r) {
  this->RotationXYZ(r->vx, r->vy, r->vz);
}

#endif
