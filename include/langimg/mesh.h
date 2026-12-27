#ifndef LANGIMG_MESH_H
#define LANGIMG_MESH_H

#include "common.h"
#include "psyq.h"

// The faces of a mesh as chunk_52's and chunk_52b's drawers take them: the points' indices
// (16 bits each) into the mesh's SVECTORs, the colours or UVs, and the flags (bit 30: drawn
// from behind, bit 7: darker from behind, bits 5-6: the blending, bits 11-12: the depth's bias).

#ifdef __cplusplus
extern "C" {
#endif

// A textured quad: its four points' indices (in pairs), its UVs, CLUT and texture page
struct MeshQuad {
    u_long m_00; // points 0 and 1
    u_long m_04; // points 2 and 3
    int m_08;
    u_long m_0C; // UV0 and CLUT
    u_long m_10; // UV1 and texture page
    u16 m_14;    // UV3
    u16 m_16;    // UV2
    int m_18;    // bits 11-12: the depth's bias
};
// A flat triangle: its points' indices, its colour and flags
struct MeshTri {
    u_long m_00; // points 0 and 1
    u16 m_04;    // point 2
    u16 m_06;
    u_long m_08; // the colour and code
    u8 m_0C[0xC];
    int m_18; // bit 30: drawn from behind, bit 7: darker from behind, bits 11-12: the depth's bias
};
// A Gouraud-shaded triangle: as MeshTri, its three colours through a pointer
struct MeshTriG {
    u_long m_00; // points 0 and 1
    u16 m_04;    // point 2
    u16 m_06;
    u_long *m_08; // the colours (and code)
    u8 m_0C[0xC];
    int m_18;
};
// A Gouraud-shaded quad: as MeshQuad, its four colours through a pointer
struct MeshQuadG {
    u_long m_00; // points 0 and 1
    u_long m_04; // points 2 and 3
    u_long *m_08;
    u8 m_0C[0xC];
    int m_18;
};

// The same four faces (0x1C bytes) as the old chunks 53-54's drawers (ModelDrawG4Semi on, and
// the Env and Cell sets) read them: their UV words as ints, their flags unsigned. One layout each
// with MeshTri, MeshTriG, MeshQuad and MeshQuadG, not merged with them yet (their fields' types
// differ).
// A triangle: its three points' indices, its packet's words, its flags
struct FaceTri {
    u32 m_00; // the first two points
    u16 m_04; // the third
    u16 m_06;
    u32 m_08; // the colour and code
    int m_0C; // the first UV and the CLUT
    int m_10; // the second and the page
    u16 m_14; // the third
    u16 m_16;
    u32 m_18; // flags: bits 11-12 the depth's bias, in 32 entries (signed), 30 two-sided
};
// A shaded triangle: its three colours (and the code) through a pointer
struct FaceTriG {
    u32 m_00;
    u16 m_04;
    u16 m_06;
    u32 *m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
// A quad: its four points' indices (in pairs), its packet's words, its flags
struct FaceQuad {
    u32 m_00; // the first two points
    u32 m_04; // the last two
    u32 m_08; // the colour and code
    int m_0C; // the first UV and the CLUT
    int m_10; // the second and the page
    u16 m_14; // the fourth
    u16 m_16; // the third
    u32 m_18; // flags, as FaceTri's
};
// A shaded quad: its four colours (and the code) through a pointer
struct FaceQuadG {
    u32 m_00;
    u32 m_04;
    u32 *m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};

#ifdef __cplusplus
}
#endif

#endif
