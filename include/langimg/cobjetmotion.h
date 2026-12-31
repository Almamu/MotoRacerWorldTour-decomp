#ifndef COBJETMOTION_H
#define COBJETMOTION_H

#include "langimg/cobjet.h"

// The class table's (chunks 27-28) subclasses defined with the Cobjet file
// (cobjet.cpp includes this after Cobjet::SetRotationZYX, the old chunk_02b's
// end): a scene's light, its camera and a menu's interface object. Their
// vtables are GCC's, in cobjet.cpp: CobjetInterface's by its destructor, the
// other two's where their constructors are. GCC writes a file's vtables in
// the reverse order of their classes' definitions, the original's
// (CobjetInterface, CobjetCameraMotion, CobjetLightMotion, then Cobjet), and
// the two synthesized destructors in that order too, at the end. Defined here,
// after Matrix::Rotation's body (vecmath_late.h), their destructors come
// before its deferred copy, as the original's (docs/decomp.md, "Vtables").

// A scene's light (0x58 bytes)
class CobjetLightMotion : public Cobjet {
public:
  int m_unused54; // -1 when made, never read

  CobjetLightMotion();
};

// A scene's camera ("cammotion (1)", 0x60 bytes): CanimMoveCamera copies its
// look-at target into it (docs/formats/sdf.md)
class CobjetCameraMotion : public Cobjet {
public:
  int m_lensAngle; // the lens's angle (chunk_21 scales it by 326 / 4096)
  int m_unused58;  // no use as a field (only its place in the struct)
  int m_target;    // 0x5C: the object it looks at (-1: none)

  CobjetCameraMotion();
};

// A menu's object put in front of another in the tree (0x74 bytes, chunk_19):
// it takes the other's place and the other becomes its first child
class CobjetInterface : public Cobjet {
public:
  Cobjet *m_after;      // the object it was put after
  Cobjet *m_following;  // what follows it
  int m_isFirst;        // put first, as a parent's first child
  CobjetTree m_ownTree; // 0x60: the tree it starts with
  Vector3
      m_offset; // 0x68: with flag 0x1000, added to its child's child's position

  CobjetInterface();
  virtual ~CobjetInterface(); // its tree freed
};

#endif
