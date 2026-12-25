#ifndef LANGIMG_CAMERA_H
#define LANGIMG_CAMERA_H

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"

// The camera's projection
struct CameraLens {
    u8 m_00[0x14];
    int m_14;
    int m_18;
    int m_1C; // the screen distance?
    u8 m_20[0x28];
    int m_48; // LOD scale
};

// The camera
struct Camera {
    u8 m_00[0x20];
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
}

#endif
