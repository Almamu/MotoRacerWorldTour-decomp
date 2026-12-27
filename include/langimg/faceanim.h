#ifndef LANGIMG_FACEANIM_H
#define LANGIMG_FACEANIM_H

// chunk_38's texture animation of a model's faces: the frames are laid out in
// rows on the texture, and setting frame f moves each face's texture
// coordinates (and, for some, its CLUT) from their base by the frame's place.
// The cockpit's digits, heat gauge, overheat light and units (cockpit.h), the
// bikes' models' (chunk_38's BikeDraw). Plain names: no class is known.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

// A face as the animation writes it: its texture coordinates and CLUT, the
// halves of mesh.h's MeshQuad's words
struct FaceAnimFace {
    u8 m_00[0xC];
    u16 m_uv0;  // 0x0C
    u16 m_clut; // 0x0E
    u16 m_uv1;  // 0x10
    u8 m_12[2];
    u16 m_uv3; // 0x14
    u16 m_uv2; // 0x16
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
    u8 m_perRow;    // frames a row
    u8 m_width;     // a frame's width
    u8 m_height;    // its height
    u8 m_count;     // the faces
    s8 m_clutMoves; // the CLUT moves with the frame too
    u8 m_05[3];
    FaceAnimFace **m_faces; // 0x08
    FaceAnimUv *m_uvs;      // 0x0C: each face's base
};

// Frame f set on the animation's faces
void FaceAnimSetFrame(FaceAnim *a, int f);
// Frames f and g set on a[0] and a[1]
void FaceAnimSetFrames(FaceAnim *a, int f, int g);

#ifdef __cplusplus
}
#endif

#endif
