#ifndef LANGIMG_CAMERA_H
#define LANGIMG_CAMERA_H

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"
#include "langimg/ease.h"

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
    int m_lodScale; // LOD scale
    int m_4C;
};

// The camera (0x194 bytes; chunk_51's CameraInit). The view matrices are CameraSetView's, the
// two at 0xA0 CameraSetLook's; from 0x140 its motion (CameraSetMotion, from a table's entry and
// the view's height and distance): what the race's players' cameras (CModuleMr3's m_43C, chunk_30)
// follow their bike by
struct Camera {
    MATRIX m_matrix;  // its matrix
    MATRIX m_inverse; // its inverse
    MATRIX m_viewRot; // the view (the one in use)
    MATRIX m_view;    // 0x60: the view with the position as translation
    MATRIX m_80;      // the inverse, scaled the other way
    MATRIX m_A0;
    MATRIX m_C0;
    Vector3 m_lastPos; // 0xE0: its position last frame
    Vector3 m_speed;   // 0xEC
    Vector3 m_pos;     // 0xF8
    Vector3 m_104, m_110;
    Vector3 m_at; // 0x11C: where it looks
    Vector3 m_128;
    int m_134, m_138;
    CameraLens *m_lens; // 0x13C
    int m_pitch;        // 0x140: its two angles (about x, then y)
    int m_yaw;
    Vector3
        m_offset; // 0x148: from the bike (0, 0, 0x7000 by default; vz the view's distance, negated)
    int m_viewKind; // 0x154: the player's choice of view, 0 to 5 (3 when made)
    int m_158;
    int m_swingState; // 0x15C: how m_swing eases (chunk_30's Mr3CameraFollow; 6 once the race is won)
    Ease m_swing;     // 0x160
    int m_17C, m_180, m_184;
    int m_followRate; // how fast it follows
    int m_18C;
    int m_height; // 0x190: the view's height
};
extern "C" {
extern Camera *gCamera; // the camera in use
// The view matrix in use (a camera's m_40: CameraSetView's, chunk_30's Mr3UseCamera; chunk_51)
extern MATRIX *gViewMatrix;

// chunk_51's: made (its swing reset, its defaults, view 3), its defaults, its motion from a
// table's entry src with view i's height (t1) and distance (t2), and its matrix turned to look at
// a point
Camera *CameraInit(Camera *o);
void CameraDefaults(Camera *o);
void CameraSetMotion(Camera *o, int *src, int *t1, int *t2, int i);
void CameraLookAt(Camera *o, Vector3 *at);

void LensUpdate(CameraLens *p);
// chunk_51's: the view matrices from m_00, m_pos and the lens: m_20 the inverse, m_40 the view
// (the position turned as its translation, y scaled by the lens and negated; made the one in
// use), m_view with the position, m_80 the inverse scaled the other way
void CameraSetView(Camera *c);
// chunk_51's: m_A0 and m_C0 from m_00 (MatLookAlong, and MatRotationY transposed)
void CameraSetLook(Camera *c);
// The same, chunk_60's: a new screen's lens set up (chunk_59)
void LensSetup(CameraLens *p);
// chunk_52a's: the GTE's matrix, the view's (gViewMatrix) or m's through it (m 0: the view's), the
// translation scaled (1.0 is 0x100000)
void GteSetViewMatrix(MATRIX *m, int scale);
}

#endif
