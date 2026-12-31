#ifndef LANGIMG_CAMERA_H
#define LANGIMG_CAMERA_H

#include "common.h"
#include "langimg/ease.h"
#include "langimg/matrix.h"
#include "langimg/vector.h"
#include "mulshift.h"

// The camera's projection (CameraLens::Update derives the m_cur ones, m_vFov,
// m_focal and the y scales from the rest; angles 0x1000 a turn)
struct CameraLens {
  int m_far;   // the far distance (Frustum::SetLens)
  int m_near;  // the near one
  int m_width; // the screen's size (Screen::UpdateLens)
  int m_height;
  int m_fov;    // the field of view across
  int m_curFar; // 0x14: the copies in use: the far distance (the GTE's ZSF
                // scales by it)
  int m_curNear;
  int m_otLength;  // the ordering table's length (Screen::AllocOt; the ZSF's
                   // numerator)
  int m_aspectNum; // the pixels' aspect (55/76), scaled by m_aspectScale
  int m_aspectDen;
  int m_curWidth;
  int m_curHeight;
  int m_curFov;
  int m_baseFov;     // the frustum's base field of view (m_lodScale's divisor)
  int m_vFov;        // the field of view up and down
  int m_focal;       // 0x3C: the projection distance (the GTE's H)
  int m_yScale;      // scales the view's y (Backdrop::Draw): the aspect
  int m_aspectScale; // 0x1000, or 0x1555 when gWidescreen is set
  int m_lodScale;    // LOD scale
  int m_yScaleSq;    // m_yScale squared (>> 16)

  void Update(); // the m_cur ones and the derived values (chunk_65)
  // Update's code, chunk_60's copy: a new screen's lens set up (Screen's
  // constructor)
  void Setup();
  // Update's code again, inlined in Screen::UpdateLens (render_world.cpp)
  inline void Refresh();
};

inline void Matrix::ScaleRowY(CameraLens *l) {
  m[1][0] = MULSHIFT((int)m[1][0], l->m_yScale, 12);
  m[1][1] = MULSHIFT((int)m[1][1], l->m_yScale, 12);
  m[1][2] = MULSHIFT((int)m[1][2], l->m_yScale, 12);
  t[1] = MULSHIFT(t[1], l->m_yScale, 12);
}

// The camera (0x194 bytes; chunk_51's Camera::Camera). The view matrices are
// Camera::SetView's, the two at 0xA0 Camera::SetLook's; from 0x140 its motion
// (Camera::SetMotion, from a table's entry and the view's height and distance):
// what the race's players' cameras (CModuleMr3's m_cameras, chunk_30) follow
// their bike by. Camera is a placeholder name.
#define CAMERA_SCALE_ONE 0x100000 // Camera::SetGteMatrix's scale of 1.0

#define CAMERA_VIEW_COUNT 6 // the views (Camera::VIEW_*)

struct Camera {
  // The player's choice of view (m_viewKind; CModuleMr3::SetCameraView)
  enum {
    VIEW_EYE,     // from the rider's eyes (RaceEntry::m_eyeView)
    VIEW_COCKPIT, // the cockpit's (RaceEntry::m_cockpitView)
    // the chase views, by their distances and heights (gCameraViewDistances,
    // gCamViewHeights): from VIEW_CHASE, nearest, to VIEW_LAST
    VIEW_CHASE,
    VIEW_DEFAULT, // a chase view: the one it's made with, and the replays'
    VIEW_LAST = 5
  };
  // How m_swing eases (m_swingState; CModuleMr3::CameraFollow)
  enum {
    SWING_NONE,
    SWING_TRICK,      // a trick started: swung out to a quarter turn
    SWING_TRICK_BACK, // then back
    SWING_LEAN,       // to the rider's lean (CobjetMotoHumain::m_cheatLean)
    SWING_SIDE_LOOK,  // to the side looked at (CobjetMotoHumain::m_sideLook)
    SWING_RETURN,     // back to none
    SWING_WON         // the race won: swung round a full turn
  };
  Matrix m_matrix;        // its matrix
  Matrix m_inverse;       // its inverse
  Matrix m_viewRot;       // the view (the one in use)
  Matrix m_view;          // 0x60: the view with the position as translation
  Matrix m_inverseScaled; // the inverse, scaled the other way
  Matrix m_billboard;     // 0xA0: what sprites facing the camera are drawn with
  Matrix m_billboardY;    // the same turned about y only (upright sprites)
  Vector3 m_lastPos;      // 0xE0: its position last frame
  Vector3 m_speed;        // 0xEC
  Vector3 m_pos;          // 0xF8
  Vector3 m_chase;        // 0x104: the point it chases, behind the bike
  Vector3 m_lookOffset;   // eased: where it looks, from the bike
  Vector3 m_at;           // 0x11C: where it looks
  Vector3 m_clearPush; // what keeps it clear of walls (CamCollider::KeepClear),
                       // eased
  int m_unused134, m_unused138; // set to 0x1000, never read
  CameraLens *m_lens;           // 0x13C
  int m_pitch;                  // 0x140: its two angles (about x, then y)
  int m_yaw;
  Vector3 m_offset; // 0x148: from the bike (0, 0, 0x7000 by default; vz the
                    // view's distance, negated)
  int m_viewKind;   // 0x154: the player's choice of view (VIEW_*)
  int m_slopeDist;  // 0x158: more distance by the slope (0-0x1000)
  int m_swingState; // 0x15C: how m_swing eases (SWING_*)
  Ease m_swing;     // 0x160
  // a motion table entry's first three (Camera::SetMotion; 0x2000, 0x28000
  // and 0x32 by default), never read
  int m_unusedMotion[3];
  int m_followRate; // how fast it follows
  int m_followGain; // what the step toward it is multiplied by
  int m_height;     // 0x190: the view's height

  // chunk_51's: made (its swing's constructor, its defaults, view 3), its
  // defaults, its motion from a table's entry with view's height (heights)
  // and distance (distances), and its matrix turned to look at a point
  Camera();
  void Defaults();
  void SetMotion(int *entry, int *heights, int *distances, int view);
  void LookAt(Vector3 *at);
  // The view matrices from m_matrix, m_pos and the lens: m_inverse, m_viewRot
  // the view (the position turned as its translation, y scaled by the lens
  // and negated; made the one in use), m_view with the position,
  // m_inverseScaled the inverse scaled the other way
  void SetView();
  // m_billboard and m_billboardY from m_matrix (Matrix::LookAlong, and
  // Matrix::RotationY transposed)
  void SetLook();
  // The race's camera turns (racecamera.cpp's inlines; Turn
  // worldview_cam.cpp's)
  void MoveBy(Matrix *out, Matrix *r);
  void TurnByAngles(Matrix *in, Matrix *o1, Matrix *out);
  void TurnByPlayerAngles(Matrix *in, Matrix *o1, Matrix *out);
  void YawPitchView(Matrix *yawTurn, Matrix *out);
  void Turn(Matrix *r);
  // racecamera.cpp's: the eye (m_offset turned by m, moved by t) aimed from
  // v into e; m_matrix the transpose of r, no translation; m_pos moved by
  // (0, 0x1000, 0) turned by m and moved by t
  inline void EyeFrom(Matrix *m, Vector3 *t, Vector3 *v, Vector3 *e);
  inline void MatrixFromRotation(Matrix *r);
  inline void AddEyeOffset(Matrix *m, Vector3 *t);
  // cobjet.cpp's: a point's level of detail from its distance (0 to 3);
  // matrix's translation seen from gCamera, in the world, into pos
  inline int Lod(Vector3 *pos);
  static inline void ViewToWorld(Vector3 *pos, Matrix *matrix);
  // chunk_52a's: the GTE's matrix, the view's (gViewMatrix) or m's through it
  // (m 0: the view's), the translation scaled (1.0 is CAMERA_SCALE_ONE)
  static void SetGteMatrix(Matrix *m, int scale);
};
extern Camera *gCamera; // the camera in use
// The view matrix in use (a camera's m_viewRot: Camera::SetView's, chunk_30's
// CModuleMr3::UseCamera; chunk_51)
extern Matrix *gViewMatrix;

#endif
