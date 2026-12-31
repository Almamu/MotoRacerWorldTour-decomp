#ifndef LANGIMG_FACEANIM_H
#define LANGIMG_FACEANIM_H

// chunk_38's texture animation of a model's faces: the frames are laid out in
// rows on the texture, and setting frame f moves each face's texture
// coordinates (and, for some, its CLUT) from their base by the frame's place.
// The cockpit's digits, heat gauge, overheat light and units (cockpit.h), the
// bikes' models' (chunk_38's CModuleMr3::BikeDraw). Plain names: no class is
// known.

#include "common.h"

// A face as the animation writes it: its texture coordinates and CLUT, the
// halves of mesh.h's MeshQuad's words
struct FaceAnimFace {
  u8 m_unused00[0xC]; // the points and colour (MeshQuad's), not touched
  u16 m_uv0;          // 0x0C
  u16 m_clut;         // 0x0E
  u16 m_uv1;          // 0x10
  u16 m_tpage;        // 0x12: the texture page (not touched)
  u16 m_uv3;          // 0x14
  u16 m_uv2;          // 0x16
};

// A face's base coordinates and CLUT, frame 0's
struct FaceAnimUv {
  u16 m_clut;
  u16 m_uv0;
  u16 m_uv1;
  u16 m_uv3;
  u16 m_uv2;
};

// An animation (16 bytes)
struct FaceAnim {
  u8 m_perRow;            // frames a row
  u8 m_width;             // a frame's width
  u8 m_height;            // its height
  u8 m_count;             // the faces
  s8 m_clutMoves;         // the CLUT moves with the frame too
  FaceAnimFace **m_faces; // 0x08
  FaceAnimUv *m_uvs;      // 0x0C: each face's base

  void SetFrame(int f); // frame f set on its faces
  // Frames f and g set on this one and the next (this[1])
  void SetFrames(int f, int g);
};

#endif
