#include "langimg/camera.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"

/* A camera's motion and view matrices (Camera), after the sprites
 * (sprite.cpp) in the display table's original object
 * (docs/matching/issue-52-langimg-chunk51.md). gViewMatrix, which it sets, is
 * defined with the object's data in displaybase.cpp. */

/* The constructor: its ease's, its defaults. */
Camera::Camera() {
  Defaults();
  m_viewKind = VIEW_DEFAULT;
}

/* An object's defaults: its matrix the identity, its vectors cleared, its
 * settings set and its channel at 0x160 reset. */
void Camera::Defaults() {
  m_matrix.Identity();
  m_pos.SetAll(0);
  m_lastPos.SetAll(0);
  m_speed.SetAll(0);
  m_chase.SetAll(0);
  m_lookOffset.SetAll(0);
  m_clearPush.SetAll(0);
  m_offset.Set(0, 0, 0x7000);
  m_unused134 = 0x1000;
  m_unused138 = 0x1000;
  m_unusedMotion[0] = 0x2000;
  m_unusedMotion[2] = 0x32;
  m_pitch = 0;
  m_yaw = 0;
  m_followRate = 3;
  m_unusedMotion[1] = 0x28000;
  m_followGain = 2;
  m_height = 0x1800;
  m_slopeDist = 0;
  m_swingState = SWING_NONE;
  m_swing.Reset(0);
  m_lens = 0;
}

/* A motion set from a table entry (src) and two per-step tables at step i; its
 * channel reset. */
void Camera::SetMotion(int *entry, int *heights, int *distances, int view) {
  int pitch;

  m_unusedMotion[0] = entry[0];
  m_unusedMotion[1] = entry[1];
  m_unusedMotion[2] = entry[2];
  m_followRate = entry[3];
  m_followGain = entry[4];
  m_height = entry[5];
  m_offset.vz = entry[6];
  // entry[9] read before view is stored (the permuter's find): GCC otherwise
  // loads view, the stack argument, first
  pitch = entry[9];
  m_viewKind = view;
  m_pitch = pitch;
  m_height = heights[view];
  m_offset.vz = -distances[view];
  m_slopeDist = 0;
  m_swingState = SWING_NONE;
  m_swing.Reset(0);
}

/* The object's matrix turned to face a point: the direction from its position
 * at 0xF8, normalised, gives the turn about y (from x and z) and the tilt (y);
 * the translation cleared. */
void Camera::LookAt(Vector3 *at) {
  int across;

  Vector3 dir = *at - m_pos;
  dir.Normalize();
  across = MathSqrt(dir.vx * dir.vx + dir.vz * dir.vz);
  if (across) {
    int sinYaw = (-dir.vx << 12) / across;
    int cosYaw = (dir.vz << 12) / across;
    int y = dir.vy;

    m_matrix.m[0][0] = cosYaw;
    m_matrix.m[1][0] = y * sinYaw / 4096;
    m_matrix.m[2][0] = -(across * sinYaw) / 4096;
    m_matrix.m[0][1] = 0;
    m_matrix.m[1][1] = across;
    m_matrix.m[2][1] = y;
    m_matrix.m[0][2] = sinYaw;
    m_matrix.m[1][2] = -(y * cosYaw) / 4096;
    m_matrix.m[2][2] = across * cosYaw / 4096;
    m_matrix.t[0] = m_matrix.t[1] = m_matrix.t[2] = 0;
  }
}

/* The object's view matrices: 0x20 its matrix inverted; 0x40 its matrix with
 * the position turned and negated as translation, its second row scaled by the
 * lens at 0x13C and negated (made the one in use); 0x60 that with the position
 * as translation; 0x80 the inverse with its second column scaled the other way
 * and negated, the position as translation. */
void Camera::SetView() {
  Camera *camera = this;

  {
    Matrix inv;

    inv.Inverse(&camera->m_matrix);
    camera->m_inverse = inv;
  }
  camera->m_viewRot = camera->m_matrix;
  {
    Vector3 turned;

    camera->m_viewRot.SetTrans(camera->m_pos);
    camera->m_viewRot.Rotate(camera->m_viewRot.Trans(), &turned);
    Vector3 trans = -turned;
    camera->m_viewRot.SetTrans(trans);
    turned.vx = trans.vx;
    turned.vy = trans.vy;
    turned.vz = trans.vz;
  }
  if (camera->m_lens) {
    CameraLens *lens = camera->m_lens;
    Matrix *view = &camera->m_viewRot;

    view->m[1][0] = MULSHIFT((int)view->m[1][0], lens->m_yScale, 12);
    view->m[1][1] = MULSHIFT((int)view->m[1][1], lens->m_yScale, 12);
    view->m[1][2] = MULSHIFT((int)view->m[1][2], lens->m_yScale, 12);
    view->t[1] = MULSHIFT(view->t[1], lens->m_yScale, 12);
  }
  camera->m_viewRot.m[1][0] = -camera->m_viewRot.m[1][0];
  camera->m_viewRot.m[1][1] = -camera->m_viewRot.m[1][1];
  camera->m_viewRot.m[1][2] = -camera->m_viewRot.m[1][2];
  camera->m_viewRot.t[1] = -camera->m_viewRot.t[1];
  camera->m_view = camera->m_viewRot;
  camera->m_view.SetTrans(camera->m_pos);
  camera->m_inverseScaled = camera->m_inverse;
  {
    Matrix *inverse = &camera->m_inverseScaled;

    if (camera->m_lens) {
      CameraLens *lens = camera->m_lens;

      inverse->m[0][1] = MathShlDiv(inverse->m[0][1], 12, lens->m_yScale);
      inverse->m[1][1] = MathShlDiv(inverse->m[1][1], 12, lens->m_yScale);
      inverse->m[2][1] = MathShlDiv(inverse->m[2][1], 12, lens->m_yScale);
    }
    camera->m_inverseScaled.m[0][1] = -camera->m_inverseScaled.m[0][1];
    camera->m_inverseScaled.m[1][1] = -camera->m_inverseScaled.m[1][1];
    camera->m_inverseScaled.m[2][1] = -camera->m_inverseScaled.m[2][1];
    inverse->SetTrans(camera->m_pos);
    gViewMatrix = &camera->m_viewRot;
  }
}

/* Two matrices; the second transposed. */
void Camera::SetLook() {
  Matrix *billboardY;
  short swap;

  m_billboard = Matrix::LookAlong(&m_matrix);
  m_billboardY = m_matrix.RotationY();
  billboardY = &m_billboardY;
  swap = billboardY->m[0][1];
  billboardY->m[0][1] = billboardY->m[1][0];
  billboardY->m[1][0] = swap;
  swap = billboardY->m[0][2];
  billboardY->m[0][2] = billboardY->m[2][0];
  billboardY->m[2][0] = swap;
  swap = billboardY->m[1][2];
  billboardY->m[1][2] = billboardY->m[2][1];
  billboardY->m[2][1] = swap;
}
