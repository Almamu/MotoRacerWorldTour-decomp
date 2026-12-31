#include "langimg/crashbody.h"
#include "common.h"
#include "langimg/anim.h"
#include "langimg/bike.h"
#include "langimg/camera.h"
#include "langimg/cockpit.h"
#include "langimg/menu.h"
#include "langimg/racepanel.h"
#include "langimg/seq.h"
#include "langimg/spadstack.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/trackvis.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "langimg/world.h"
#include "match.h"
#include <libgte.h>

/* The track's visibility sections (trackvis.h) and the crash body (crashbody.h)
 * (docs/matching/issue-18-langimg-chunk17.md). */

/* A map's cell at a world cell's place; its row is unpacked into the
 * scratchpad (its number at 0x1F800000, the cells from 0x1F800004). */
int TrackVisSection::Cell(WorldCell *cell) {
  int cellShift = 4;
  u8 *cells;
  int x;
  int y;

  if (m_cellSize == 8) {
    cellShift = 3;
  }
  cells = (u8 *)(SCRATCHPAD + TRACK_VIS_SPAD_CELLS);
  x = cell->m_x >> cellShift;
  y = cell->m_z >> cellShift;
  if (cells[-4] != y) {
    m_grid.UnpackRow(y, (u8 *)(SCRATCHPAD + TRACK_VIS_SPAD_CELLS));
    *(u8 *)(SCRATCHPAD + TRACK_VIS_SPAD_ROW) = y;
  }
  return cells[x];
}

void TrackVis::SetPlayer(int player) { m_player = player; }

/* The current list moved to the map whose range holds a position. */
void TrackVis::Follow(int progress) {
  m_progress[m_player] = progress;
  if (m_on && m_sections[m_player]) {
    while (m_sections[m_player]->m_to < progress) {
      TrackVisSection *next = m_sections[m_player]->m_next;

      if (!next) {
        m_sections[m_player]->m_to = progress;
        break;
      }
      m_sections[m_player] = next;
    }
    while (progress < m_sections[m_player]->m_from) {
      TrackVisSection *prev = m_sections[m_player]->m_prev;

      if (!prev) {
        m_sections[m_player]->m_from = progress;
        return;
      }
      m_sections[m_player] = prev;
    }
  }
}

int TrackVis::Cell(WorldCell *cell) {
  TrackVisSection *section = m_sections[m_player];

  if (section) {
    return section->Cell(cell);
  }
  return 1;
}

/* A row unpacked: runs of 0 or 0xFF, or all 0. */
void TrackVisGrid::UnpackRow(int row, u8 *out) {
  int runs = m_rows[row];

  if (runs < 0) {
    unsigned int blocks = m_width >> 4;
    unsigned int rest = m_width & 0xF;

    while (blocks) {
      blocks--;
      ((int *)out)[0] = 0;
      ((int *)out)[1] = 0;
      ((int *)out)[2] = 0;
      ((int *)out)[3] = 0;
      out += 16;
    }
    while (rest) {
      *out++ = 0;
      rest--;
    }
  } else {
    u8 *run = m_runs + runs;

    runs = *run++;

    do {
      int runByte = *run++;
      int len = runByte & TRACK_VIS_RUN_LENGTH;
      int value = (runByte << 24) >> 31;

      do {
        *out++ = value;
      } while (--len);
    } while (--runs);
  }
}

/* One frame of the body: moved, its points pushed out of the ground, turned
 * about those that touch, and placed again. */
void CrashBody::Step(CollSurface *surface) {
  Move();
  Collide(surface);
  Contact();
  Place();
}

static inline void ZeroTrans(Matrix *matrix) {
  matrix->t[0] = 0;
  matrix->t[1] = 0;
  matrix->t[2] = 0;
}

// The angles of matrix relative to frame
static inline void RelativeAngles(SVector *angles, Matrix *relative,
                                  Matrix *inverse, Matrix *frame,
                                  Matrix *matrix) {
  inverse->Inverse(frame);
  inverse->Mul(matrix, relative);
  ((Vector3 *)matrix->t)->RotateGte((Vector3 *)relative->t);
  *((Vector3 *)relative->t) += *((Vector3 *)inverse->t);
  relative->AnglesXYZ(angles);
}

// The shape set up on its bike: placed at the bike's matrix, its points with it
void CrashBody::Start(Vector3 *velocity, CollPos *ground, int touching,
                      RaceEntry *owner, SVector *spin) {
  int i;

  m_nextTracks = 0;
  m_ownerGround = ground;
  m_owner = owner;
  m_startPos.Set(owner->m_bike->m_pos);
  m_startAngles = m_owner->RiderBike()->m_angles;
  m_matrix = *m_owner->RiderBike()->m_matp;
  m_unusedC0 = 0;
  m_startY = m_matrix.t[1];
  m_moveVelocity.Set(m_velocity);
  m_velocity.vy = 0;
  m_spin = *spin;
  // the spin's angles a frame (4096 to the turn; tuning)
  if (m_fall == FALL_THROWN) {
    m_spin.vx = 0x66;
    m_spin.vz = -0x12E;
  } else {
    m_spin.vx = -0x66;
    m_spin.vz = 0x66;
  }
  m_lastTouching = 0;
  {
    Vector3 placed;

    m_matrix.Rotate(&m_centre, &placed);
    placed += *((Vector3 *)m_matrix.t);
    m_centrePlaced.Set(placed);
    m_startTouching = touching;
    for (i = 0; i < m_count; i++) {
      CrashPoint *point = &m_points[i];

      m_matrix.Rotate(&point->m_body, &placed);
      placed += *((Vector3 *)m_matrix.t);
      point->m_placed.Set(placed);
      if (touching && (point->m_flags & CrashPoint::FLAG_START_TOUCHING)) {
        point->m_touches = 1;
      } else {
        point->m_touches = 0;
      }
      point->m_ground.m_face = ground->m_face;
      point->m_ground.m_lastFace = ground->m_lastFace;
      point->m_ground.m_pos.Set(point->m_placed);
    }
  }
  {
    Anim *anim = &m_owner->m_anim;

    anim->RiderChannel()->m_parentMat = &m_channelMatrix;
    anim->RiderChannel()->MarkParentMatrixSet();
    anim->m_twoPass = 1;
  }
  m_channelMatrix.Identity();
  {
    int side;
    int rise, forward;
    {
      Vector3 riderOffset, shifted, joint;
      owner->m_player.m_pose.m_positions[2].ToVector(joint);
      shifted.SetShl(joint, 12 - m_owner->m_anim.m_model->m_shift);
      side = ONE;
      riderOffset.Set(shifted);
      m_matrix.Rotate(&riderOffset, &m_riderPos);
      m_riderPos += *((Vector3 *)m_matrix.t);
    }
    forward = m_moveVelocity.Length();
    if (forward & 1) {
      side = -ONE;
    }
    forward >>= 1;
    rise = forward * FIXED(0.55) / 4096;
    forward = forward * FIXED(0.8) / 4096;
    {
      Matrix heading = m_matrix.RotationY();

      if (m_fall == FALL_AIR) {
        rise >>= 1;
        forward >>= 1;
      } else if (m_fall == FALL_THROWN) {
        rise = METRES_PER_SECOND(5);
        forward = METRES_PER_SECOND(4);
        m_riderPos.vy += 0x400; // a position (tuning)
      } else if (m_fall == FALL_SLIDE || m_fall == FALL_SLIDE_OTHER) {
        Matrix yawed, look;
        Vector3 zero;
        Matrix *lookRef = &look;
        Matrix *yawedRef = &yawed;

        rise >>= 4;
        zero.vx = 0;
        zero.vy = 0;
        zero.vz = 0;
        lookRef->LookAt(&zero, &m_moveVelocity);
        // Matrix::RotationY returns by value (its hidden pointer first); called
        // here on yawed by that pointer, then yawed copied: `heading =
        // lookRef->RotationY()` (a temporary copied the same way) swaps
        // $s2/$s3 through the function, as do yawed built by it, *yawedRef
        // assigned or the LookAt result passed on
        ((void (*)(Matrix *, Matrix *))&Matrix::RotationY)(yawedRef, lookRef);
        heading = yawed;
        m_spin.vx = 0;
        m_spin.vz = 0;
      }
      {
        Vector3 velocity, kick;

        ZeroTrans(&heading);
        kick.vx = side;
        kick.vy = rise;
        kick.vz = forward;
        heading.Apply(&kick, &velocity);
        m_moveVelocity.Set(velocity);
      }
      if (owner->m_riderTrackCount) {
        m_fallTrack = gCrashFallTrack[m_fall];
        owner->m_player.Start((AnimTrack *)owner->m_riderTracks[m_fallTrack],
                              gTimer.m_gameTime, m_owner->m_curPose);
      }
      m_riderFrame = m_matrix.RotationY();
      {
        SVector anglesCopy;
        Matrix relative, inverse;
        SVector angles;

        RelativeAngles(&angles, &relative, &inverse, &m_riderFrame, &m_matrix);
        anglesCopy = angles;
        m_riderAngles = anglesCopy;
      }
      {
        Vector3 trans;

        m_matrix.GetTrans(trans);
        m_ground.m_pos.Set(trans);
      }
      m_ground.m_face = ground->m_face;
      m_ground.m_lastFace = ground->m_lastFace;
      m_riderMatrix = m_matrix;
      m_touching = 0;
      m_touchingMore = 0;
      m_hit = 0;
      m_touchSpeedY = 0;
      m_bounces = 0;
      m_landed = 0;
      m_groundFrames = 0;
      m_speed = m_moveVelocity.Length();
      m_lastPos.Zero();
      m_still = 0;
      m_lastGroundFrames = m_groundFrames;
      m_lastMoveVelocity.Set(m_moveVelocity);
      m_lastSpeed = m_speed;
    }
  }
}

void CrashBody::GetMatrix(Matrix *out) { *out = m_matrix; }

/* chunk_18's head, to MatRotationSV (0x800372E8), this file's deferred inline
 * (docs/source_files.md) */

/* The game's code built with GCC 2.91.66
 * (docs/matching/issue-19-langimg-chunk18.md). */

static inline int AbsInt(int value) { return value < 0 ? -value : value; }

// The matrix is reached through a pointer (its translation at 0x14), the
// outer loop is a do-while (with the goto form the saved registers rotated)
// and the hit flag is set after its call. Each axis of the push keeps the
// larger in size of the old and the new, written out (as an inline taking
// both the registers of the old and the new were swapped).
void CrashBody::Collide(CollSurface *surface) {
  Matrix *matrix = &m_matrix;
  Vector3 pos, maxPush, pointPos, placedPos, push, normalPush;
  int moved, passes;
  CrashPoint *point;
  int i;

  {
    int x = matrix->t[0];
    int y = matrix->t[1];
    int z = matrix->t[2];

    passes = 0;
    pos.vx = x;
    pos.vy = y;
    pos.vz = z;
  }
  do {
    point = m_points;
    moved = 0;
    maxPush.vx = 0;
    maxPush.vy = 0;
    maxPush.vz = 0;
    for (i = 0; i < m_count; i++, point++) {
      int steps, hit;

      steps = 0;
      do {
        int edge;

        hit = HIT_NONE;
        {
          int x = point->m_placed.vx;
          int y = point->m_placed.vy;
          int z = point->m_placed.vz;

          pointPos.vx = x;
          pointPos.vy = y;
          pointPos.vz = z;
          placedPos.vx = x;
          placedPos.vy = y;
          placedPos.vz = z;
        }
        edge = ((CollPos *)&point->m_ground)->Move(&pointPos);
        if (edge == -1) {
          int groundHeight = point->m_ground.m_face->Height(
              &pointPos, &point->m_ground.m_normal);

          point->m_ground.m_normal >>= 12;
          if (pointPos.vy < groundHeight) {
            hit = HIT_GROUND;
            pointPos.vy = groundHeight;
          }
        } else {
          point->m_ground.m_face->m_edgeParts[edge].Direction(
              &point->m_ground.m_normal, 14);
          hit = HIT_EDGE;
        }
        push.SetDiff(placedPos, pointPos);
        steps++;
        // until the push is under 0x19000 (tuning), at most
        // CRASH_BODY_PUSH_STEPS times
      } while (0x19000 < push.Length() && steps < CRASH_BODY_PUSH_STEPS);
      if (hit) {
        int depth;

        // placedPos's and pointPos's addresses through pointers (placedPos's
        // first): the loop's invariants, kept in spill slots for pointPos +=
        // push and pointPos -= placedPos, as the original's (by name the
        // difference builds them again)
        Vector3 *placedRef = &placedPos, *pointRef = &pointPos;

        push.SetShr(point->m_ground.m_normal, 2);
        point->m_groundNormal.Set(push);
        push.SetDiff(*placedRef, *pointRef);
        depth = push.Dot(point->m_groundNormal) - 10;
        normalPush = point->m_groundNormal;
        normalPush *= depth + (depth >> 3);
        normalPush >>= 12;
        push -= normalPush;
        pointPos += push;
        point->m_touches = 1;
        pointPos -= placedPos;
        maxPush.vx =
            AbsInt(pointPos.vx) > AbsInt(maxPush.vx) ? pointPos.vx : maxPush.vx;
        maxPush.vy =
            AbsInt(pointPos.vy) > AbsInt(maxPush.vy) ? pointPos.vy : maxPush.vy;
        maxPush.vz =
            AbsInt(pointPos.vz) > AbsInt(maxPush.vz) ? pointPos.vz : maxPush.vz;
        moved++;
      }
    }
    passes++;
    point = m_points;
    for (i = 0; i < m_count; i++, point++) {
      point->m_placed += maxPush;
    }
    pos += maxPush;
  } while (moved && passes < CRASH_BODY_PUSH_PASSES);
  {
    Vector3 *posRef = &pos;
    int x = posRef->vx;
    int y = posRef->vy;
    int z = posRef->vz;

    matrix->t[0] = x;
    matrix->t[1] = y;
    matrix->t[2] = z;
  }
}

// The shape's spin as a rotation into rot. Group D74: as an inline, &rot is
// built again at the call (written in the case, CSE keeps it in a saved
// register for the inline's uses as well).
inline void CrashBody::SpinRotation(Matrix *rot) { rot->Rotation(&m_spin); }

// The shape turned by its spin about its centre (CrashBody::Contact's case 0),
// rot, shift and turned the case's. Group D53: as an inline, &rot and &turned
// are built again at each call and centre and rot.t kept in saved registers, as
// the original's (written in the case, CSE gives &rot's uses one pseudo); rot,
// shift and turned passed in keep the original's frame and slots (as the
// inline's own, the frame is 8 bytes smaller), product the inline's own. Group
// D74: the spin's rotation called first, from the case, and shift's address
// passed again as shiftRef (set in the case after that call, so it doesn't
// cross it): shift's address in a saved register for the VecSubTo, as the
// original's.
inline void CrashBody::TurnBySpin(Matrix *rot, Vector3 *shift, Vector3 *turned,
                                  Vector3 *shiftRef) {
  Matrix product;
  Vector3 *centre;
  Vector3 *trans;

  centre = &m_centrePlaced;
  rot->t[0] = rot->t[1] = rot->t[2] = 0;
  rot->Rotate(centre, turned);
  trans = (Vector3 *)rot->t;
  *turned += *trans;
  shiftRef->SetDiff(*centre, *turned);
  // The copy into rot.t written afresh, not through trans: its stores fold to
  // the frame, as the original's (through trans, its register takes them; the
  // same in PivotAbout and PivotStart)
  ((Vector3 *)rot->t)->Set(*shift);
  rot->Mul(&m_matrix, &product);
  ((Vector3 *)m_matrix.t)->RotateGte((Vector3 *)product.t);
  *((Vector3 *)product.t) += *trans;
  m_matrix = product;
}

// The shape's spin as a matrix
inline void CrashBody::SpinMatrix(Matrix *out) {
  Matrix rot;

  rot.Rotation(&m_spin);
  rot.t[0] = rot.t[1] = rot.t[2] = 0;
  *out = rot;
}

// The shape's spin given a turn by kick
inline void CrashBody::KickSpin(Quaternion *kick, Matrix *kickMatrix) {
  kick->ToMatrix(kickMatrix);
  m_spin.vx *= 3;
  m_spin.vy *= 3;
  m_spin.vz *= 3;
  // The angles added in. Group D74b: the spin's x and y read through spin (set
  // after the call) between the call and the angles' copy, z first after it:
  // the original's loads, ahead of the copy, and its stores after all three
  // adds. Through an a += b inline taking &angles, its address was that
  // inline's argument copy, and CSE reused it for the pivot's shift (the same
  // slot), whose saved register then was set here.
  {
    SVector angles;
    SVector *spin;
    int x, y, z;

    {
      SVector anglesOut;

      kickMatrix->AnglesXYZ(&anglesOut);
      spin = &m_spin;
      x = spin->vx;
      y = spin->vy;
      angles = anglesOut;
    }
    z = spin->vz;
    x += angles.vx;
    y += angles.vy;
    z += angles.vz;
    spin->vx = x;
    spin->vy = y;
    spin->vz = z;
  }
  m_spin.vx = m_spin.vx >> 2;
  m_spin.vy = m_spin.vy >> 2;
  m_spin.vz = m_spin.vz >> 2;
}

// The pivot's two halves (the default case's): rot.t = centre - (rot centre),
// returning &rot.t; then the shape turned by rot. Group D74: called in two
// blocks of the case, so shift and product share a slot, with shift's address
// passed again as shiftRef and rot.t's kept from the first to the second (both
// in saved registers, as the original's; through a macro neither is).
static inline Vector3 *PivotAbout(Matrix *rot, Vector3 *centre, Vector3 *shift,
                                  Vector3 *turned, Vector3 *shiftRef) {
  Vector3 *trans;

  rot->t[0] = rot->t[1] = rot->t[2] = 0;
  rot->Rotate(centre, turned);
  trans = (Vector3 *)rot->t;
  *turned += *trans;
  shiftRef->SetDiff(*centre, *turned);
  ((Vector3 *)rot->t)->Set(*shift);
  return trans;
}

inline void CrashBody::PivotApply(Matrix *rot, Matrix *product,
                                  Vector3 *trans) {
  rot->Mul(&m_matrix, product);
  ((Vector3 *)m_matrix.t)->RotateGte((Vector3 *)product->t);
  *((Vector3 *)product->t) += *trans;
  m_matrix = *product;
}

// The first half of the pivot about touching[0]'s contact point (cases 1 and 2,
// rot.t already zeroed by SpinMatrix). Group D74b: the point's address written
// at each use, so it's read again from touching[0] each time, as the original's
// (a
// parameter of its own is kept in a register).
static inline Vector3 *PivotStart(Matrix *rot, CrashPoint **touching,
                                  Vector3 *shift, Vector3 *turned,
                                  Vector3 *shiftRef) {
  Vector3 *trans;

  rot->Rotate(&touching[0]->m_placed, turned);
  trans = (Vector3 *)rot->t;
  *turned += *trans;
  shiftRef->SetDiff(touching[0]->m_placed, *turned);
  ((Vector3 *)rot->t)->Set(*shift);
  return trans;
}

// One frame of the shape's flight against the ground its points touch
// Group X2: the kick's matrix and the friction vector passed through
// block-local pointers (131 -> 123 aligned). Group X3: both
// Quaternion::FromAxis angles cast to short, as the original's sll/sra before
// each call (123 -> 121 aligned). Group D32 (121 -> 115 aligned): case 0's
// pivot through PivotU18. Left there: &r is kept (the inline's r) and &d and
// r.t built again, the original the other way round. Group D53 (115 -> 111
// aligned, 914 instructions): case 0 through TurnBySpin: its &r, &rc, c and r.t
// as the original's. Left there: &d is folded into VecSubTo's argument (the
// original keeps it in $s0). Group D74 (111 -> 72 aligned, 914 instructions):
// case 0's &d in $s0 (SpinRotation, dv); the default case's pivot through
// PivotAbout/PivotApply; the product slow * 2500 kept in slow; the tail's four
// vector addresses through pointers set at its top and the translation's copies
// through &m_matrix (all in saved registers, as the original's). Left: cases 1
// and 2. Group D74b (72 -> 0 aligned, matched): cases 1 and 2's pivot through
// PivotStart/PivotApply in two blocks (d's and rc's addresses set in the case:
// in saved registers, as the original's), case 2's kick through a block-local
// pointer to r (r's address kept from Quaternion::ToMatrix to Matrix::Mul), the
// spin's sum as KickSpin's comment says, and each angle's last steps in one
// expression (case 2's in the call's argument, case 1's divisor after the
// product's shift): their registers.
void CrashBody::Contact() {
  CrashPoint *touching[CRASH_BODY_MAX_POINTS];
  Vector3 normal;
  Vector3 velocity;
  Vector3 *bodyVelocity;
  int touchCount, i;
  int frameStep = gTimer.m_frameMs;
  int startVy;

  // the frame's length in 4.12 frames of 33 ms (30 a second)
  frameStep = (frameStep << 12) / 33;
  i = 0;
  touchCount = 0;
  {
    CrashPoint *point;
    CrashPoint **next;

    if (i < m_count) {
      point = m_points;
      next = touching;
      do {
        if (point->m_touches) {
          *next++ = point;
          touchCount++;
        }
        i++;
        point++;
      } while (i < m_count);
    }
  }
  velocity = m_velocity;
  if (velocity.vy < 100) { // tuning
    velocity.vy -= 200;
  }
  startVy = m_velocity.vy;
  if (m_startTouching) {
    if (touchCount >= 3) {
      m_startTouching = 0;
    } else if (touchCount == 1) {
      if ((touching[0]->m_flags & CrashPoint::FLAG_START_TOUCHING) == 0) {
        m_startTouching = 0;
      }
    } else if (touchCount == 2) {
      if ((touching[1]->m_flags & CrashPoint::FLAG_START_TOUCHING) == 0) {
        m_startTouching = 0;
      }
      if ((touching[0]->m_flags & CrashPoint::FLAG_START_TOUCHING) == 0) {
        m_startTouching = 0;
      }
    }
  }
  if (touchCount == 0) {
    m_touching = 0;
  } else {
    m_touching = 1;
  }
  switch (touchCount) {
  case 0: {
    Matrix rot;
    Vector3 shift;
    Vector3 turned;

    Vector3 *shiftRef;

    // shiftRef set after the rotation's call: it takes $s0 ahead of centre
    SpinRotation(&rot);
    shiftRef = &shift;
    TurnBySpin(&rot, &shift, &turned, shiftRef);
  }
    bodyVelocity = &m_velocity;
    break;
  case 2:
    normal.Set(touching[0]->m_groundNormal);
    normal += touching[1]->m_groundNormal;
    normal.Normalize();
    bodyVelocity = &m_velocity;
    if (normal.Dot(*bodyVelocity) > 0) {
      touching[0]->m_touches = 0;
      touching[1]->m_touches = 0;
      break;
    }
    {
      Vector3 direction, arm0, arm1;

      direction = velocity;
      direction.Normalize();
      arm0 = touching[0]->m_placed;
      arm0 -= m_centrePlaced;
      arm1 = touching[1]->m_placed;
      arm1 -= m_centrePlaced;
      Vector3 turn0;
      turn0.SetCrossFix(velocity, arm0);
      Vector3 turn1;
      turn1.SetCrossFix(velocity, arm1);
      Vector3 axis = touching[0]->m_placed;
      axis -= touching[1]->m_placed;
      axis.Normalize();
      if (turn0.Dot(turn1) < 0 || m_startTouching) {
        Vector3 lever;
        Quaternion kick;
        int impulse;

        lever.SetCrossFix(axis, arm0);
        lever.Normalize();
        // 12868: pi in 4.12 (rounded up), the angle's half turn
        impulse = lever.Dot(velocity) * FIXED(0.025) >> 12 << 12;
        kick.FromAxis(&axis,
                      (short)(ONE - ((impulse / ((touching[0]->m_inertia +
                                                  touching[1]->m_inertia) >>
                                                 1)
                                      << 12) /
                                         12868 &
                                     0xFFF)));
        {
          Matrix rot;
          Vector3 *trans;

          {
            Matrix *rotRef = &rot;

            KickSpin(&kick, rotRef);
          }
          SpinMatrix(&rot);
          {
            Vector3 shift, turned;

            Vector3 *shiftRef = &shift;
            Vector3 *turnedRef = &turned;

            trans = PivotStart(&rot, touching, &shift, turnedRef, shiftRef);
          }
          {
            Matrix product;

            PivotApply(&rot, &product, trans);
          }
        }
        touching[0]->m_touches = 0;
        touching[1]->m_touches = 0;
        break;
      }
      if (velocity.Dot(axis) > 0) {
        touching[1]->m_touches = 0;
      } else {
        touching[0]->m_touches = 0;
        touching[0] = touching[1];
      }
    }
  case 1: {
    Vector3 arm;

    normal.Set(touching[0]->m_groundNormal);
    arm = m_centrePlaced;
    arm -= touching[0]->m_placed;
    Vector3 axis;
    axis.SetCrossFix(arm, velocity);
    axis.Normalize();
    Vector3 tangent;
    tangent.SetCrossFix(axis, arm);
    tangent.Normalize();
    Quaternion kick;
    int impulse;
    bodyVelocity = &m_velocity;
    impulse = bodyVelocity->Dot(tangent) * FIXED(0.025) >> 12 << 12;
    impulse /= touching[0]->m_inertia;
    impulse = (impulse << 12) / 12868;
    if (impulse > ONE) {
      impulse = ONE;
    }
    kick.FromAxis(&axis, (short)impulse);
    {
      Matrix rot;
      Vector3 *trans;

      {
        Matrix *rotRef = &rot;

        KickSpin(&kick, rotRef);
      }
      SpinMatrix(&rot);
      {
        Vector3 shift, turned;

        Vector3 *shiftRef = &shift;

        trans = PivotStart(&rot, touching, &shift, &turned, shiftRef);
      }
      {
        Matrix product;

        PivotApply(&rot, &product, trans);
      }
    }
    touching[0]->m_touches = 0;
    break;
  }
  default: {
    Vector3 friction, centre;
    int slow;

    friction.vx = 0;
    friction.vy = 0;
    friction.vz = 0;
    normal.vx = 0;
    normal.vy = 0;
    normal.vz = 0;
    for (i = 0; i < touchCount; i++) {
      normal += touching[i]->m_groundNormal;
    }
    normal /= touchCount;
    normal.Normalize();
    m_velocity.vy -= 0x4C8; // gravity's step (tuning)
    for (i = 0; i < touchCount; i++) {
      touching[i]->m_touches = 0;
    }
    bodyVelocity = &m_velocity;
    {
      Vector3 *frictionRef = &friction;

      frictionRef->SetMul(normal, normal.Dot(*bodyVelocity));
    }
    friction >>= 12;
    *bodyVelocity -= friction;
    // the friction: its length / 25 * 2500, at most 2500 (tuning)
    slow = 2500;
    slow = (int)((u32)friction.Length() >> 12) * slow;
    slow /= 25;
    if (slow > 2500) {
      slow = 2500;
    }
    friction *= slow;
    friction >>= 12;
    if ((u32)friction.Length() > 1000) {
      *bodyVelocity -= friction;
      centre.vx = 0;
      centre.vy = 0;
      centre.vz = 0;
      for (i = 0; i < touchCount; i++) {
        centre += touching[i]->m_placed;
      }
      centre /= touchCount;
      {
        Matrix rot;
        Vector3 *trans;

        SpinRotation(&rot);
        {
          Vector3 shift, turned;

          Vector3 *shiftRef = &shift;

          trans = PivotAbout(&rot, &centre, &shift, &turned, shiftRef);
        }
        {
          Matrix product;

          PivotApply(&rot, &product, trans);
        }
      }
    }
    break;
  }
  }
  {
    Vector3 pos, step, timed, perFrame, scaled;
    // set first, each keeps a saved register of its own (scaledRef $s2 to
    // stepRef $s3, as the original's)
    Matrix *matrix = &m_matrix;
    Vector3 *stepRef = &step;
    Vector3 *timedRef = &timed;
    Vector3 *perFrameRef = &perFrame;
    Vector3 *scaledRef = &scaled;

    pos.vx = matrix->t[0];
    pos.vy = matrix->t[1];
    pos.vz = matrix->t[2];
    scaledRef->SetMul(*bodyVelocity, FIXED(0.025));
    perFrameRef->SetShr(*scaledRef, 12);
    timedRef->SetMul(*perFrameRef, frameStep);
    stepRef->SetShr(*timedRef, 12);
    pos += *stepRef;
    if (touchCount != 0 && m_lastTouching != touchCount) {
      m_touchingMore = 1;
    } else {
      m_touchingMore = 0;
    }
    if (m_touchingMore) {
      m_touchSpeedY = startVy;
    }
    m_lastTouching = touchCount;
    m_velocity.vy -= frameStep * 0x4C8 >> 12;
    matrix->t[0] = pos.vx;
    matrix->t[1] = pos.vy;
    matrix->t[2] = pos.vz;
    step.SetDiff(m_lastPos, pos);
    if ((u32)step.Length() < 1000) { // tuning, as the speed's below
      m_still = 1;
    }
    m_lastPos.Set(pos);
    if (m_touching || (u32)bodyVelocity->Length() < 1000) {
      // slowed: the spin by 0x36B / 1024, the speed by 0x1F0 / 4096 (tuning)
      m_spin.vx = m_spin.vx * 0x36B >> 10;
      m_spin.vy = m_spin.vy * 0x36B >> 10;
      m_spin.vz = m_spin.vz * 0x36B >> 10;
      step = m_velocity;
      step *= 0x1F0;
      step >>= 12;
      *bodyVelocity -= step;
    }
  }
}

void CrashBody::Place() {
  Vector3 placed;
  int i;

  for (i = 0; i < m_count; i++) {
    CrashPoint *point = &m_points[i];

    m_matrix.Rotate(&point->m_body, &placed);
    placed += *((Vector3 *)m_matrix.t);
    point->m_placed.Set(placed);
  }
  m_matrix.Rotate(&m_centre, &placed);
  placed += *((Vector3 *)m_matrix.t);
  m_centrePlaced.Set(placed);
}

/* The body let go: the rider's channel 2 hooked to its parent's matrix again,
 * and the bike put on its ground. */
void CrashBody::End() {
  Anim *anim = &m_owner->m_anim;
  AnimChannel *channel;

  anim->RiderChannel()->m_flags &= ~AnimChannel::FLAG_PARENT_MATRIX_SET;
  channel = anim->RiderChannel();
  if (!(channel->m_flags & AnimChannel::FLAG_PARENT_MATRIX_SET)) {
    channel->m_parentMat = channel->m_parent ? channel->m_parent->m_mat : 0;
  }
  anim->m_twoPass = 0;
  if (m_ownerGround->m_face) {
    Vector3 pos = m_owner->m_bike->m_pos;

    m_ownerGround->Move(&pos);
    m_owner->m_bike->m_pos.vy = m_ownerGround->m_face->Height(&pos, 0);
  }
  m_touchSpeedY = 0;
  m_bounces = 0;
  m_landed = 0;
  m_lastGroundFrames = 0;
  m_groundFrames = 0;
}

// The bodies' rows (chunk_38's data): per kind of fall, the tracks of its
// first half (on landing) and of its second
extern s8 gFallRows[][2][5];

static inline void RotationXYZOf(Matrix *matrix, SVector *angles) {
  matrix->RotationXYZ(angles->vx, angles->vy, angles->vz);
}

// Each store through a pointer of its own: CSE folds only a pointer's offset-0
// access to the address it knows (sp+0xC4..), so the stores are 0xC4($sp).. and
// &matrix keeps fewer references, taking $s2 after the aim's sum2, as the
// original's
// (group D78)
static inline void ZeroTransEach(Matrix *matrix) {
  long *trans = matrix->t;

  *trans = 0;
  trans = &matrix->t[1];
  *trans = 0;
  trans = &matrix->t[2];
  *trans = 0;
}

// The flight frame's rotation through an inline: &matrix is passed fresh, as
// the original's, and not merged with the aim's &joint3Pos at the same slot
// (group D61)
static inline void RotationOf(Matrix *matrix, SVector *angles) {
  matrix->Rotation(angles);
}

// The product's translation turned and moved by the shape's: productTrans and
// m_riderFrame.t passed fresh, as the original's; riderTrans (m_riderMatrix.t)
// the caller's, kept in a spill slot (group D61)
inline void CrashBody::AddRiderFrame(Vector3 *productTrans,
                                     Vector3 *riderTrans) {
  riderTrans->RotateGte(productTrans);
  *productTrans += *((Vector3 *)m_riderFrame.t);
}

// The fall's step; &m_riderPos taken at the add, where the original computes
// it (and spills it). Group D74: delta's address set through *deltaRef, the
// caller's pointer (as a pointer of the inline's own, integrate puts the
// constant address in at each use), so it is one pseudo in $s3 for both calls,
// kept for the aim's aim (the same slot; the caller sets it again to &aim).
// VecMulTo called
// as void: with its $v0 result, the call's set of $v0 is in the
// m_moveVelocity.vy sum's stretched lifetime and local alloc gives the sum $v1
// (the original's $v0) (group D78b). The step through an inline of its own:
// the return slot comes before delta's (0x10, delta 0x20) and is passed
// directly, where
// a placement new gives it a pseudo that CSE shares with pos's &0x10.
static inline Vector3 FallDelta(Vector3 *velocity, Vector3 **deltaRef) {
  Vector3 delta;

  *deltaRef = &delta;
  (*deltaRef)->SetMul(*velocity, FIXED(0.05));
  return *(*deltaRef) >> 12;
}

inline void CrashBody::FallStep(Vector3 *velocity, Vector3 **deltaRef) {
  m_riderPos += FallDelta(velocity, deltaRef);
}

inline void CrashBody::AimRider(Vector3 *pos, Vector3 *aim, Vector3 *joint3Pos,
                                SVector *joint2Angles, Vector3 *joint2Pos,
                                Vector3 *part3Pos, Vector3 *part2Pos,
                                Pose *pose, Matrix *jointMatrix,
                                Vector3 *riderPos) {
  SVector joint3Angles;
  Vector3 sum2, sum3;

  {
    PoseAngles angles = pose->m_angles[2];
    int x = angles.m_x, y = angles.m_y, z = angles.m_z;

    joint2Angles->vx = x * 4;
    joint2Angles->vy = y * 4;
    joint2Angles->vz = z * 4;
  }
  {
    PoseAngles angles = pose->m_angles[3];
    int x = angles.m_x, y = angles.m_y, z = angles.m_z;

    joint3Angles.vx = x * 4;
    joint3Angles.vy = y * 4;
    joint3Angles.vz = z * 4;
  }
  RotationXYZOf(jointMatrix, joint2Angles);
  ZeroTransEach(jointMatrix);
  Vector3 *sum2Ref = &sum2;
  sum2Ref->SetSum(*joint2Pos, *part2Pos);
  // sum2 and sum3 read by name: through sum2Ref and sum3Ref the loads take
  // their registers
  aim->Set(sum2);
  sum2 = *aim;
  Vector3 *sum3Ref = &sum3;
  sum3Ref->SetSum(*joint3Pos, *part3Pos);
  aim->Set(sum3);
  jointMatrix->Apply(aim, sum3Ref);
  *sum3Ref += *sum2Ref;
  m_riderMatrix.SetTrans(*riderPos);
  m_riderMatrix.Apply(&sum3, pos);
}

// |v| < k, branchless. A workaround: the field and the test pinned to $v1 and
// $a0, the original's (the sign then takes $v0, and m_nextTracks's pointer,
// live across, $a1) (group D78). A macro: as an inline function (with the pins
// or without) CrashBody::Move's registers change
#define ABS_LESS(v, k)                                                         \
  ({                                                                           \
    register int x_ asm("$3") = (v);                                           \
    int s_ = x_ >> 31;                                                         \
    register int c_ asm("$4");                                                 \
    x_ ^= s_;                                                                  \
    x_ -= s_;                                                                  \
    c_ = x_ < (k);                                                             \
    c_;                                                                        \
  })

// One frame of the shape's flight: moved by its speed, turned, and landed
// Matched over groups X2-D78b (docs/matching/issue-19-langimg-chunk18.md). The
// original keeps a second copy of &m_moveVelocity in a spill slot (0xDC) for
// the else branch's four calls: GCSE's PRE copy of velocity, kept apart by the
// OPAQUE(velocity) below (group D78b).
void CrashBody::Move() {
  Vector3 *velocity = &m_moveVelocity;
  Vector3 *deltaRef;
  Vector3 *normal;
  int hit;

  m_landed = 0;
  m_lastGroundFrames = m_groundFrames;
  m_lastMoveVelocity.Set(*velocity);
  m_lastSpeed = m_speed;
  // RaceEntry::m_crashing: -1 once the fall's tracks are chosen, -2 while
  // their first plays, -3 the next ones (racebikes.cpp)
  if (m_owner->m_crashing < -2) {
    m_moveVelocity.vx = 0;
    m_moveVelocity.vz = 0;
  }
  m_moveVelocity.vy -= 0x7F8; // gravity's step (tuning)
  FallStep(velocity, &deltaRef);
  {
    Matrix product, frame;

    RotationOf(&frame, &m_riderAngles);
    frame.t[0] = frame.t[1] = frame.t[2] = 0;
    m_riderMatrix = frame;
    m_riderFrame.Mul(&m_riderMatrix, &product);
    AddRiderFrame((Vector3 *)product.t, (Vector3 *)m_riderMatrix.t);
    m_riderMatrix = product;
  }
  {
    int ease = FIXED(0.75);

    m_riderAngles.vx = m_riderAngles.vx * ease >> 12;
    m_riderAngles.vz = m_riderAngles.vz * ease >> 12;
  }
  Vector3 pos;
  {
    Vector3 aim;
    Vector3 joint3Pos;
    SVector joint2Angles;
    Matrix *jointMatrix;
    Vector3 part3Pos, joint2Pos, part2Pos;
    RaceEntry *owner = m_owner;
    int shift = 12 - owner->m_anim.m_model->m_shift;
    Pose *pose = &owner->m_player.m_pose;
    if (1) {
      Vector3 shifted, joint3, joint2;

      pose->m_positions[3].ToVector(joint3);
      shifted.SetShl(joint3, shift);
      joint3Pos.Set(shifted);
      pose->m_positions[2].ToVector(joint2);
      shifted.SetShl(joint2, shift);
      joint2Pos.Set(shifted);
      shifted.SetShl(m_owner->m_anim.m_chans[3].m_part->m_pos, shift);
      part3Pos.Set(shifted);
      shifted.SetShl(m_owner->m_anim.RiderChannel()->m_part->m_pos, shift);
      part2Pos.Set(shifted);
      Matrix jointRotation;
      jointMatrix = &jointRotation;
    }
    hit = HIT_NONE;
    // &aim as a constant, so the inline's field stores fold to 0x24($sp)..,
    // while CSE gives its calls deltaRef's $s3, still holding sp+0x20 from the
    // fall
    // (groups D74, D77)
    AimRider(&pos, &aim, &joint3Pos, &joint2Angles, &joint2Pos, &part3Pos,
             &part2Pos, pose, jointMatrix, &m_riderPos);
  }
  Vector3 unpushed = pos;
  m_riderPosFree.Set(pos);
  {
    int edge = ((CollPos *)&m_ground)->Move(&pos);
    // One pointer for &m_ground.m_normal from here to the hit block, set
    // before the test (the original's is in the bne's delay slot, common to
    // both arms) (group D77)
    normal = &m_ground.m_normal;

    // A workaround: the -1 pinned to $v1, so edge keeps CollPos::Move's $v0
    // into the else, as the original's (local alloc gave the -1 $v0 first, and
    // edge a
    // copy in $a0) (group D78)
    register int noEdge asm("$3") = -1;

    if (edge == noEdge) {
      int groundHeight = m_ground.m_face->Height(&pos, normal) + FIXED(0.2);

      *normal >>= 12;
      if (pos.vy < groundHeight) {
        pos.vy = groundHeight;
        hit = HIT_GROUND;
      }
    } else {
      // hit set after the call: the scheduler moves it above the call, between
      // the argument moves and the address, as the original's. A workaround:
      // the do { } while (0) keeps normal's references weighted, so it takes
      // $s1 and the hit block's normalPush $s2 (group D78b)
      // (docs/decomp.md, "Steering that stays")
      do {
        m_ground.m_face->m_edgeParts[edge].Direction(normal, 14);
        hit = HIT_EDGE;
      } while (0);
    }
  }
  if (hit) {
    Vector3 push, normalPush;
    int depth;

    push = unpushed;
    push -= pos;
    depth = push.Dot(*normal) - 10;
    // A workaround: depth set a second time, so sched1 doesn't raise the - 10
    // (a pseudo set once is a "birth" and is placed late), which then comes
    // right after the call, as the original's, above normalPush's address
    // (group D78b)
    OPAQUE(depth);
    normalPush = m_ground.m_normal;
    normalPush *= depth >> 2;
    normalPush >>= 14;
    push -= normalPush;
    if (hit == HIT_EDGE) {
      push -= normalPush;
    }
    pos += push;
    Vector3 step = pos - unpushed;
    m_riderPos += step;
    depth = velocity->Dot(*normal);
    // Field by field: the first load off this, folded to 0x148($s6), the
    // others through normal, 0x4($s1).., as the original's (group D77)
    {
      int x = m_ground.m_normal.vx, y = normal->vy, z = normal->vz;

      normalPush.vx = x;
      normalPush.vy = y;
      normalPush.vz = z;
    }
    normalPush *= depth >> 2;
    normalPush >>= 14;
    // A workaround: velocity set here (an empty asm) on every path to the else,
    // which reads &m_moveVelocity afresh. GCSE's PRE replaces those reads with
    // a copy of velocity made after its set at the top, and the final copy
    // propagation can't fold the copy back into velocity past this set: the
    // copy gets no register and is spilled at 0xDC, stored at 0x78 and reloaded
    // at each of the else's calls, as the original's. A plain velocity =
    // &m_moveVelocity here becomes a
    // copy of PRE's register, which copy propagation then puts in the turn's
    // uses (group D78b).
    OPAQUE(velocity);
    if (m_fall == FALL_SLIDE || m_fall == FALL_SLIDE_OTHER) {
      int horizSpeed;

      step.vx = m_moveVelocity.vx;
      step.vy = 0;
      step.vz = m_moveVelocity.vz;
      horizSpeed = (u32)step.Length() >> 12;
      if (horizSpeed >= 2) { // m/s
        if (hit != HIT_GROUND) {
          goto turn;
        }
        m_riderAngles.vy += (horizSpeed << 12) / 360;
      }
      if (hit == HIT_GROUND) {
        normalPush >>= 1;
      }
    turn:
      *velocity -= normalPush;
      {
        // slowed first: the original's slowed at 0x60 and scaled at 0x70
        // (group D61)
        Vector3 slowed;

        // slowed's address set before VecMulTo (its 0xF33 then comes before
        // the call, its set in the call's delay slot), kept past VecDivTo in
        // $s0, while the copy reads slowed itself: 0x60($sp)..0x68($sp), as the
        // original's (group D78)
        Vector3 *slowedRef = &slowed;

        Vector3 scaled = *velocity * FIXED(0.95);

        slowedRef->SetDiv(scaled, ONE);
        // The first store off this (0xD4($s6)), the others through velocity
        // ($s5): CSE no longer knows its value past the OPAQUE (group D78b)
        {
          int x = slowed.vx, y = slowed.vy, z = slowed.vz;

          m_moveVelocity.vx = x;
          velocity->vy = y;
          velocity->vz = z;
        }
      }
      // the speeds' limits (tuning)
      if (hit == HIT_EDGE && m_nextTracks &&
          !ABS_LESS(m_moveVelocity.vx, 3001) &&
          !ABS_LESS(m_moveVelocity.vz, 3001) && *m_nextTracks != -1 &&
          m_owner->m_crashing == -2) {
        m_hit = hit;
        m_nextTracks = gFallRows[m_fall][1];
      }
      if (m_nextTracks && ABS_LESS(m_moveVelocity.vx, 1000) &&
          ABS_LESS(m_moveVelocity.vz, 1000) && *m_nextTracks != -1) {
        m_hit = 1;
      }
    } else {
      // &m_moveVelocity, not velocity: PRE's copy (see the OPAQUE above)
      m_moveVelocity -= normalPush;
      step.SetShr(normalPush, 1);
      m_moveVelocity -= step;
      m_moveVelocity *= 0xDAC; // 3500 / 4096 (tuning)
      m_moveVelocity >>= 12;
    }
    if (m_owner->m_crashing >= 0) {
      int fall = m_fall;

      // Two empty arms, then the landing: the 2 (FALL_AIR) is kept in $a1 for
      // both its tests and fall == FALL_AIR's arm comes first, as the
      // original's (group D63)
      if (fall == FALL_AIR && hit == HIT_EDGE) {
      } else if ((m_fall == FALL_SLIDE || m_fall == FALL_SLIDE_OTHER) &&
                 hit == HIT_EDGE) {
      } else {
        if (hit == HIT_GROUND) {
          m_nextTracks = gFallRows[fall][0];
        } else {
          m_nextTracks = gFallRows[fall][1];
        }
        m_owner->m_crashing = -1;
      }
    }
    if (!m_lastGroundFrames) {
      m_landed = 1;
      m_bounces++;
    }
    if (m_groundFrames < 0xFF) {
      m_groundFrames++;
    }
  } else {
    m_groundFrames = 0;
    m_moveVelocity.vx *= FIXED(0.989);
    m_moveVelocity.vz *= FIXED(0.989);
    m_moveVelocity.vx >>= 12;
    m_moveVelocity.vz >>= 12;
  }
  m_speed = velocity->Length();
  m_riderMatrix.SetTrans(m_riderPos);
}

// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
