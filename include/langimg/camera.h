#ifndef LANGIMG_CAMERA_H
#define LANGIMG_CAMERA_H

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"

// The camera's projection (LensUpdate derives 0x14-0x4C from the rest)
struct CameraLens {
    int m_00;
    int m_04;
    int m_08;
    int m_0C;
    int m_10;
    int m_14;
    int m_18;
    int m_1C; // the screen distance?
    int m_20;
    int m_24;
    int m_28;
    int m_2C;
    int m_30;
    int m_34;
    int m_38;
    int m_3C;
    int m_40; // scales the view's y (BackdropDraw)
    int m_44;
    int m_48; // LOD scale
    int m_4C;
};

// The camera
struct Camera {
    MATRIX m_00;
    MATRIX m_20;
    MATRIX m_40;
    MATRIX m_view; // 0x60
    u8 m_80[0x20];
    MATRIX m_A0;
    MATRIX m_C0;
    u8 m_E0[0x18];
    Vector3 m_pos; // 0xF8
    u8 m_104[0x38];
    CameraLens *m_lens; // 0x13C
};

extern "C" {
extern Camera *gCamera; // the camera in use

void LensUpdate(CameraLens *p);
// chunk_51's: the view matrices from m_00, m_pos and the lens: m_20 the inverse, m_40 the view
// (the position turned as its translation, y scaled by the lens and negated; made the one in
// use), m_view with the position, m_80 the inverse scaled the other way (chunk_51 reads it as
// its own view of the camera, C51)
void CameraSetView(Camera *c);
// chunk_51's: m_A0 and m_C0 from m_00 (MatLookAlong, and MatRotationY transposed)
void CameraSetLook(Camera *c);
// The same, chunk_60's: a new screen's lens set up (chunk_59)
void LensSetup(CameraLens *p);
// chunk_52a's: the GTE's matrix, the view's (D_800C8868) or m's through it (m 0: the view's), the
// translation scaled (1.0 is 0x100000)
void GteSetViewMatrix(MATRIX *m, int scale);
}

#endif
