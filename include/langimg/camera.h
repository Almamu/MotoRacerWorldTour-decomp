#ifndef LANGIMG_CAMERA_H
#define LANGIMG_CAMERA_H

#include "common.h"
#include "langimg/ease.h"
#include "langimg/vector.h"
#include "psyq.h"

// The camera's projection (LensUpdate derives the m_cur ones, m_vFov, m_focal
// and the y scales from the rest; angles 0x1000 a turn)
struct CameraLens {
  int m_far;   // the far distance (FrustumSetLens)
  int m_near;  // the near one
  int m_width; // the screen's size (ScreenUpdateLens)
  int m_height;
  int m_fov;    // the field of view across
  int m_curFar; // 0x14: the copies in use: the far distance (the GTE's ZSF
                // scales by it)
  int m_curNear;
  int m_otLength;  // the ordering table's length (ScreenAllocOt; the ZSF's
                   // numerator)
  int m_aspectNum; // the pixels' aspect (55/76), scaled by m_aspectScale
  int m_aspectDen;
  int m_curWidth;
  int m_curHeight;
  int m_curFov;
  int m_baseFov;     // the frustum's base field of view (m_lodScale's divisor)
  int m_vFov;        // the field of view up and down
  int m_focal;       // 0x3C: the projection distance (the GTE's H)
  int m_yScale;      // scales the view's y (BackdropDraw): the aspect
  int m_aspectScale; // 0x1000, or 0x1555 when gWidescreen is set
  int m_lodScale;    // LOD scale
  int m_yScaleSq;    // m_yScale squared (>> 16)
};

// The camera (0x194 bytes; chunk_51's CameraInit). The view matrices are
// CameraSetView's, the two at 0xA0 CameraSetLook's; from 0x140 its motion
// (CameraSetMotion, from a table's entry and the view's height and distance):
// what the race's players' cameras (CModuleMr3's m_cameras, chunk_30) follow
// their bike by
struct Camera {
  MATRIX m_matrix;        // its matrix
  MATRIX m_inverse;       // its inverse
  MATRIX m_viewRot;       // the view (the one in use)
  MATRIX m_view;          // 0x60: the view with the position as translation
  MATRIX m_inverseScaled; // the inverse, scaled the other way
  MATRIX m_billboard;     // 0xA0: what sprites facing the camera are drawn with
  MATRIX m_billboardY;    // the same turned about y only (upright sprites)
  Vector3 m_lastPos;      // 0xE0: its position last frame
  Vector3 m_speed;        // 0xEC
  Vector3 m_pos;          // 0xF8
  Vector3 m_chase;        // 0x104: the point it chases, behind the bike
  Vector3 m_lookOffset;   // eased: where it looks, from the bike
  Vector3 m_at;           // 0x11C: where it looks
  Vector3 m_clearPush; // what keeps it clear of walls (CameraKeepClear), eased
  int m_134, m_138;    // set to 0x1000, never read
  CameraLens *m_lens;  // 0x13C
  int m_pitch;         // 0x140: its two angles (about x, then y)
  int m_yaw;
  Vector3 m_offset; // 0x148: from the bike (0, 0, 0x7000 by default; vz the
                    // view's distance, negated)
  int m_viewKind;   // 0x154: the player's choice of view, 0 to 5 (3 when made)
  int m_slopeDist;  // 0x158: more distance by the slope (0-0x1000)
  int m_swingState; // 0x15C: how m_swing eases (chunk_30's Mr3CameraFollow; 6
                    // once the race is won)
  Ease m_swing;     // 0x160
  int m_17C, m_180, m_184; // a motion table entry's first three, never read
  int m_followRate;        // how fast it follows
  int m_followGain;        // what the step toward it is multiplied by
  int m_height;            // 0x190: the view's height
};
extern "C" {
extern Camera *gCamera; // the camera in use
// The view matrix in use (a camera's m_viewRot: CameraSetView's, chunk_30's
// Mr3UseCamera; chunk_51)
extern MATRIX *gViewMatrix;

// chunk_51's: made (its swing reset, its defaults, view 3), its defaults, its
// motion from a table's entry src with view i's height (t1) and distance (t2),
// and its matrix turned to look at a point
Camera *CameraInit(Camera *o);
void CameraDefaults(Camera *o);
void CameraSetMotion(Camera *o, int *src, int *t1, int *t2, int i);
void CameraLookAt(Camera *o, Vector3 *at);

void LensUpdate(CameraLens *p);
// chunk_51's: the view matrices from m_matrix, m_pos and the lens: m_inverse,
// m_viewRot the view (the position turned as its translation, y scaled by the
// lens and negated; made the one in use), m_view with the position,
// m_inverseScaled the inverse scaled the other way
void CameraSetView(Camera *c);
// chunk_51's: m_billboard and m_billboardY from m_matrix (MatLookAlong, and
// MatRotationY transposed)
void CameraSetLook(Camera *c);
// The same, chunk_60's: a new screen's lens set up (chunk_59)
void LensSetup(CameraLens *p);
// chunk_52a's: the GTE's matrix, the view's (gViewMatrix) or m's through it (m
// 0: the view's), the translation scaled (1.0 is 0x100000)
void GteSetViewMatrix(MATRIX *m, int scale);
}

#endif
