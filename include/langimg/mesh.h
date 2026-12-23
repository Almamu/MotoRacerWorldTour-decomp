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

#ifdef __cplusplus
}
#endif

#endif
