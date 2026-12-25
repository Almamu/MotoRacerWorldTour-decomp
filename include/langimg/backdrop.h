#ifndef LANGIMG_BACKDROP_H
#define LANGIMG_BACKDROP_H

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"

// The backdrop (chunks 64-65): the scenery behind everything, the race's
// object at 0xC60. Drawn per player into the ordering table's entries past
// the depths' (0x8BB-0x8BF), its faces clipped against its own view planes.
// No class is known for it, so the names are plain.

// Its models by level of detail
struct BackdropModels {
    u8 m_00[0x38];
    short *m_models; // the models (gModels' indices) by level of detail
    s8 m_3C;
    s8 m_3D;
};

// A face of its models (28 bytes): its points' indices first, as
// BackdropDrawTris/Quads read them, then its colour (or with Gouraud shading
// the colours' address), texture and flags, as BackdropDrawFace reads them
struct BackdropFace {
    int m_00;
    union {
        u16 m_04;
        int m_04w;
    };
    int m_color;
    u16 m_uv0; // the texture coordinates of the first point
    u16 m_clut;
    u16 m_uv1;
    u16 m_tpage;
    u16 m_uv2, m_uv3;
    u32 m_flags; // flags: textured (1), Gouraud shaded (4), the points less one at 27
};

struct Backdrop {
    BackdropModels *m_lod;
    int m_04;   // BackdropMatrix: the camera's offset from it, scaled by m_1C
    int m_08;   // (x, z) and m_20 (y), times m_24 over m_04 (x, z) and m_08 (y)
    int m_posX; // its position
    int m_posZ;
    int m_posY;
    int m_scale;
    int m_1C;
    int m_20;
    int m_24;
    Vector3 m_planes[2][5]; // each player's five view planes
    int m_projDist[2];      // and projection distance
    int m_player;
};

extern "C" {
void BackdropMatrix(Backdrop *o, MATRIX *m);
void BackdropDraw(Backdrop *o, int i, int half);
void BackdropDrawFace(void *o, BackdropFace *f);
}

#endif
