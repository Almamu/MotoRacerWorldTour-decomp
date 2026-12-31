#include "common.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/mesh.h"
#include "langimg/screen.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "mulshift.h"
#include <libgte.h>

/* The animations' second file (canim.cpp): CanimMove and CanimMoveCamera,
 * to CanimMove::AngleNear and CanimMoveCamera's synthesized destructor, which
 * GCC writes at the end; its data is their vtables (CanimMoveCamera's first:
 * the class defined last). */

CanimMoveKey::CanimMoveKey() {
  m_bits.m_moves = 1;
  m_bits.m_turns = 1;
}

CanimMove::~CanimMove() {}

/* The step started: snapped to its key or its state kept, the base's start,
 * then whether the next key moves and turns it, and the curve's tangents for a
 * KIND_CURVE key. */
void CanimMove::Start(int duration, int dir, int snap, int late) {
  CanimMoveKey *next;

  if (m_key) {
    // A call in each branch (GCC merges their tails): one call through a chosen
    // offset and function put them in $v1 and $v0, not $a0 and $v1
    if (snap) {
      ApplyKey();
    } else {
      KeepState();
    }
  }
  CanimBase::Start(duration, dir, snap, late);
  next = (CanimMoveKey *)m_nextKey;
  if (next) {
    CanimMoveKey *from;
    Vector3 fromPos, nextPos;
    SVector fromAng, nextAng;
    int moves, turns;

    nextAng = *next->m_ang;
    from = (CanimMoveKey *)m_key;
    CanimMove::AngleNear(&m_ang.vx, nextAng.vx);
    CanimMove::AngleNear(&m_ang.vy, nextAng.vy);
    CanimMove::AngleNear(&m_ang.vz, nextAng.vz);
    m_lastAng = m_ang;
    fromPos.Set(*from->m_pos);
    nextPos.Set(*next->m_pos);
    moves = 0;
    if (snap || m_lastPos != nextPos) {
      moves = 1;
    }
    next->m_bits.m_moves = moves;
    if (!m_path.m_facePath) {
      fromAng = *from->m_ang;
      nextAng = *next->m_ang;
    }
    turns = 0;
    if (snap || m_path.m_facePath || m_lastAng != nextAng) {
      turns = 1;
    }
    next->m_bits.m_turns = turns;
    if (next->m_bits.m_kind == CanimMoveKey::KIND_CURVE) {
      Tangents();
      if (!m_path.m_facePath) {
        AngleTangents();
      }
    }
  }
}

// The position copied out with its first word read through the object and the
// other two through the pointer to it (Vector3::SetWithX). The original's GCSE
// knew the pointer (pinned to $s2 here, so GCSE no longer tracks it) was
// &o->m_pos at every later copy, and folded only the word at offset 0 into
// 0x44($s0). The same into a matrix's translation.
inline void Matrix::SetTransWithX(int x, Vector3 *pos) {
  int y = pos->vy;
  int z = pos->vz;

  t[0] = x;
  t[1] = y;
  t[2] = z;
}

/* The object moved along its keys: to the next key's position and angles at
 * once (or with no time), or eased towards them (along a curve for a KIND_CURVE
 * key); then what it drives at gCobjetAnimated given its matrix, or its
 * angles and position. 1 if it moved. */
int CanimMove::Update() {
  int moved = 0;
  Matrix mat;
  Vector3 was, now;
  Vector3 p0, p1;
  SVector a0, a1;
  Vector3 pos;
  SVector ang;
  int unused[10] UNUSED; // the frame's 0x28 bytes above the locals

  if (CanimBase::Update()) {
    CanimMoveKey *next;
    CanimMoveKey *end;

    m_path.m_bits.m_matSet = 0;
    m_path.m_bits.m_moved = 0;
    m_turnBits.m_turned = 0;
    next = (CanimMoveKey *)m_nextKey;
    end = (CanimMoveKey *)m_endKey;
    // With no keys, straight out: the original's branch goes to the exit (moved
    // in its delay slot), past the moved && gCobjetAnimated test (CSE threaded
    // it with moved known to be 0)
    if (!next && !end) {
      goto out;
    }
    {
      CanimMoveKey *from = (CanimMoveKey *)m_key;
      CanimMoveKey *to = next;
      int alone = 0;

      if (!to) {
        alone = 1;
        to = end;
      }
      p0.Set(*from->m_pos);
      p1.Set(*to->m_pos);
      if (!m_path.m_facePath) {
        a0 = *from->m_ang;
        a1 = *to->m_ang;
      }
      if (m_duration <= 0 || alone) {
        m_path.m_bits.m_moved = 1;
        m_pos.Set(p1);
        m_turnBits.m_turned = 1;
        m_ang = a1;
        moved = 1;
      } else {
        if ((u32)m_progress > CANIM_BASE_PROGRESS_END) {
          m_progress = CANIM_BASE_PROGRESS_END;
        }
        was.Set(m_pos);
        moved = 1;
        // The copy the original reads the new position through ($s1, set in the
        // curve test's delay slot)
        Vector3 *posRef = &m_pos;
        {
          int curve = to->m_bits.m_kind == CanimMoveKey::KIND_CURVE;

          if (curve) {
            Curve(&p0, &p1, &a0, &a1, to);
          } else {
            Line(&p1, &a1);
          }
        }
        now.SetWithX(m_pos.vx, posRef);
        if (m_path.m_facePath) {
          FacePath(&mat, &was, &now);
        }
      }
    }
    if (moved && gCobjetAnimated) {
      int matSet = m_path.m_bits.m_matSet;

      if (matSet) {
        gCobjetAnimated->m_flags |= CNamed::FLAG_MOVED;
        mat.SetTransWithX(m_pos.vx, &m_pos);
        *gCobjetAnimated->m_matp = mat;
      } else if (gCobjetAnimated->m_matp) {
        pos.SetWithX(m_pos.vx, &m_pos);
        ang = m_ang;
        CobjetAngles::Cache(gCobjetAnimated, &ang);
        if (gCobjetAnimated->m_flags & CNamed::FLAG_SCENE_CAMERA) {
          gCobjetAnimated->SetRotationXZY(&ang, &pos);
        } else {
          gCobjetAnimated->SetRotationXYZ(&ang, &pos);
        }
        // The moved flag in a local: the original extracts it (sll, sra) where
        // the test alone folds into an andi
        int posChanged = m_path.m_bits.m_moved;

        // The angles' 24 bits tested shifted to the top (sll 8, as the
        // original): the bit-field's test (signed or not, or read into a local)
        // is an and with 0xFFFFFF
        if (posChanged || m_turnFlags << 8) {
          gCobjetAnimated->m_flags |= CNamed::FLAG_MOVED;
        }
      }
    }
  }
out:
  return moved;
}

/* Was chunk_50 (docs/matching/issue-51-langimg-chunk50.md) */

CanimKey *CanimMove::NewKey() { return new CanimMoveKey; }

/* A matrix looking from from to to (or along the way it last moved). */
void CanimMove::FacePath(Matrix *out, Vector3 *from, Vector3 *to) {
  Vector3 zero;
  Vector3 dir;
  Vector3 *zeroRef = &zero;
  Vector3 *dirRef = &dir;

  zeroRef->vx = 0;
  zeroRef->vy = 0;
  zeroRef->vz = 0;
  dirRef->SetDiff(*to, *from);
  if (*dirRef == *zeroRef) {
    dir.Set(m_dir);
  }
  if (!(*dirRef == *zeroRef)) {
    Matrix look;

    look.LookAt(zeroRef, dirRef);
    *out = look;
    m_path.m_flags = (m_path.m_flags & ~CANIM_MOVE_PATH_MAT_SET_MASK) |
                     CANIM_MOVE_PATH_MAT_SET;
  }
  m_dir.Set(dir);
}

/* Its position m_progress of the way from the step's start to to, and the same
 * for its angles to toAng (m_path.m_flags and m_turnFlags marked). */
void CanimMove::Line(Vector3 *to, SVector *toAng) {
  if (*to != m_lastPos) {
    Vector3 last;
    Vector3 step;

    last = m_lastPos;
    *to -= last;
    {
      int progress = m_progress;

      step.vx = MULSHIFT(progress, to->vx, CANIM_BASE_PROGRESS_SHIFT);
      step.vy = MULSHIFT(progress, to->vy, CANIM_BASE_PROGRESS_SHIFT);
      step.vz = MULSHIFT(progress, to->vz, CANIM_BASE_PROGRESS_SHIFT);
    }
    Vector3 sum = m_lastPos + step;
    m_pos.Set(sum);
    *to += last;
    m_path.m_flags =
        (m_path.m_flags & ~CANIM_MOVE_PATH_MOVED_MASK) | CANIM_MOVE_PATH_MOVED;
  }
  if (!m_path.m_facePath) {
    if (*toAng != m_lastAng) {
      SVector lastAng;
      SVector stepAng;
      SVector sum;

      lastAng = m_lastAng;
      *toAng -= lastAng;
      {
        int progress = m_progress;
        short x, y, z;

        x = MULSHIFT(progress, (int)toAng->vx, CANIM_BASE_PROGRESS_SHIFT);
        stepAng.vx = x;
        y = MULSHIFT(progress, (int)toAng->vy, CANIM_BASE_PROGRESS_SHIFT);
        stepAng.vy = y;
        z = MULSHIFT(progress, (int)toAng->vz, CANIM_BASE_PROGRESS_SHIFT);
        stepAng.vz = z;
      }
      sum.SetSum(m_lastAng, stepAng);
      m_ang = sum;
      toAng->Add(lastAng);
      m_turnFlags = (m_turnFlags & ~CANIM_MOVE_TURNED_MASK) | 1;
    }
  }
}

/* The curve's tangents at the step's two ends: half the differences of the keys
 * around them. */
void CanimMove::Tangents() {
  CanimMoveKey *from = (CanimMoveKey *)m_key;
  CanimMoveKey *to = (CanimMoveKey *)m_nextKey;
  CanimMoveKey *after = (CanimMoveKey *)to->m_next;
  Vector3 p0;
  Vector3 p1;
  Vector3 p2;
  Vector3 p3;

  p0.Set(*(((CanimMoveKey *)from->m_prev)->m_pos));
  p1.Set(*from->m_pos);
  p2.Set(*to->m_pos);
  p3.Set(*after->m_pos);
  Vector3 tangent = p2 - p0;
  m_tan0.Set(tangent);
  tangent.SetDiff(p3, p1);
  m_tan1.Set(tangent);
  m_tan0 >>= 1;
  m_tan1 >>= 1;
}

/* The same for its angles (the differences in ints, read into them first, so
 * the halves are read as signed). */
void CanimMove::AngleTangents() {
  CanimMoveKey *from = (CanimMoveKey *)m_key;
  CanimMoveKey *to = (CanimMoveKey *)m_nextKey;
  CanimMoveKey *before = (CanimMoveKey *)from->m_prev;
  CanimMoveKey *after = (CanimMoveKey *)to->m_next;
  SVector angBefore, angFrom, angTo, angAfter, tangent;

  angBefore = *before->m_ang;
  angFrom = *from->m_ang;
  angTo = *to->m_ang;
  angAfter = *after->m_ang;
  {
    int x1 = angTo.vx;
    int y1 = angTo.vy;
    int z1 = angTo.vz;
    int x2 = angAfter.vx;
    int y2 = angAfter.vy;
    int z2 = angAfter.vz;

    x1 -= angBefore.vx;
    y1 -= angBefore.vy;
    z1 -= angBefore.vz;
    x2 -= angFrom.vx;
    y2 -= angFrom.vy;
    z2 -= angFrom.vz;
    tangent.vx = x1;
    tangent.vy = y1;
    tangent.vz = z1;
    m_angTan0 = tangent;
    tangent.vx = x2;
    tangent.vy = y2;
    tangent.vz = z2;
    m_angTan1 = tangent;
  }
  m_angTan0 >>= 1;
  m_angTan1 >>= 1;
}

/* Its position and angles on the curve from p0 to p1 (and a0 to a1), m_progress
 * of the way along: the cubic Hermite blend of the ends and the directions at
 * them (27-bit fractions). */
void CanimMove::Curve(Vector3 *p0, Vector3 *p1, SVector *a0, SVector *a1,
                      CanimMoveKey *to) {
  CanimMoveKey *before = (CanimMoveKey *)m_key->m_prev;
  CanimMoveKey *after;
  Vector3 posBefore;
  Vector3 posAfter;
  SVector angBefore;
  SVector angAfter;
  int h00, h01, h10, h11;

  posBefore.Set(*before->m_pos);
  after = (CanimMoveKey *)to->m_next;
  {
    // Read into ints, not a struct copy: the copy's temporaries took saved
    // registers.
    Vector3 *afterPos = after->m_pos;
    int x = afterPos->vx;
    int y = afterPos->vy;
    int z = afterPos->vz;
    posAfter.vx = x;
    posAfter.vy = y;
    posAfter.vz = z;
  }
  angBefore = *before->m_ang;
  angAfter = *after->m_ang;
  {
    int progress27 = m_progress << 11;
    int square = MULSHIFT(m_progress, m_progress, 2);
    int cube = MULSHIFT(m_progress, square, 19);

    square >>= 3;
    h00 = cube * 2 - square * 3 + (1 << 27); // 1.0 in 5.27
    h01 = square * 3 - cube * 2;
    h10 = cube - square * 2 + progress27;
    h11 = cube - square;
  }
  {
    Vector3 result;
    Vector3 fromTerm, toTerm, tan0Term, tan1Term;
    Vector3 sum3, sum2, sum1;

    fromTerm.vx = MULSHIFT(p0->vx, h00, 27);
    fromTerm.vy = MULSHIFT(p0->vy, h00, 27);
    fromTerm.vz = MULSHIFT(p0->vz, h00, 27);
    toTerm.vx = MULSHIFT(p1->vx, h01, 27);
    toTerm.vy = MULSHIFT(p1->vy, h01, 27);
    toTerm.vz = MULSHIFT(p1->vz, h01, 27);
    tan0Term.vx = MULSHIFT(m_tan0.vx, h10, 27);
    tan0Term.vy = MULSHIFT(m_tan0.vy, h10, 27);
    tan0Term.vz = MULSHIFT(m_tan0.vz, h10, 27);
    tan1Term.vx = MULSHIFT(m_tan1.vx, h11, 27);
    tan1Term.vy = MULSHIFT(m_tan1.vy, h11, 27);
    tan1Term.vz = MULSHIFT(m_tan1.vz, h11, 27);
    // The sums' addresses in locals (sum2Ref before the first call, in $s0;
    // sum1Ref and sum3Ref spilled), and result copied as ints after them, so
    // the position's copy reuses its loads.
    Vector3 *sum1Ref = &sum1;
    Vector3 *sum3Ref = &sum3;
    Vector3 *sum2Ref = &sum2;
    sum1Ref->SetSum(fromTerm, toTerm);
    sum2Ref->SetSum(*sum1Ref, tan0Term);
    sum3Ref->SetSum(*sum2Ref, tan1Term);
    result.Set(sum3);
    m_pos.Set(sum3);
  }
  m_path.m_flags =
      (m_path.m_flags & ~CANIM_MOVE_PATH_MOVED_MASK) | CANIM_MOVE_PATH_MOVED;
  if (!m_path.m_facePath) {
    SVector result;
    SVector fromTerm, toTerm, tan0Term, tan1Term;
    SVector sum3, sum2, sum1;

    fromTerm.vx = MULSHIFT((int)a0->vx, h00, 27);
    fromTerm.vy = MULSHIFT((int)a0->vy, h00, 27);
    fromTerm.vz = MULSHIFT((int)a0->vz, h00, 27);
    toTerm.vx = MULSHIFT((int)a1->vx, h01, 27);
    toTerm.vy = MULSHIFT((int)a1->vy, h01, 27);
    toTerm.vz = MULSHIFT((int)a1->vz, h01, 27);
    tan0Term.vx = MULSHIFT((int)m_angTan0.vx, h10, 27);
    tan0Term.vy = MULSHIFT((int)m_angTan0.vy, h10, 27);
    tan0Term.vz = MULSHIFT((int)m_angTan0.vz, h10, 27);
    tan1Term.vx = MULSHIFT((int)m_angTan1.vx, h11, 27);
    tan1Term.vy = MULSHIFT((int)m_angTan1.vy, h11, 27);
    tan1Term.vz = MULSHIFT((int)m_angTan1.vz, h11, 27);
    sum1.SetSum(fromTerm, toTerm);
    sum2.SetSum(sum1, tan0Term);
    sum3.SetSum(sum2, tan1Term);
    result = sum3;
    m_ang = result;
    m_turnFlags = (m_turnFlags & ~CANIM_MOVE_TURNED_MASK) | 1;
  }
}

/* At its key at once: its position and angles, then kept as the step's start.
 */
void CanimMove::ApplyKey() {
  CanimMoveKey *src = (CanimMoveKey *)m_key;

  if (src) {
    m_pos.Set(*src->m_pos);
    m_ang = *src->m_ang;
    KeepState();
  }
}

/* The current position and angles kept as the step's start. */
void CanimMove::KeepState() {
  m_lastPos.Set(m_pos);
  m_lastAng = m_ang;
}

/* The camera's move: no target. */
CanimMoveCamera::CanimMoveCamera() {
  m_id = KIND_MOVE_CAMERA;
  m_target = -1;
}

/* CanimMoveCamera's, CanimMove's subclass: GCC writes its synthesized
 * destructor at this file's end, after CanimMove's last method, so the two
 * classes share the file. */

/* Its target given to the camera it drives (an object with
 * CNamed::FLAG_SCENE_CAMERA), then moved. */
int CanimMoveCamera::Update() {
  CobjetCameraMotion *camera = (CobjetCameraMotion *)gCobjetAnimated;

  if (camera->m_flags & CNamed::FLAG_SCENE_CAMERA) {
    camera->m_target = m_target;
  }
  return CanimMove::Update();
}

/* An angle brought within half a turn of target. */
void CanimMove::AngleNear(short *angle, short target) {
  // The loop through a copy of the pointer keeps the angle in $a2 and the test
  // after it reads that register; the limit in a variable gives its addiu and
  // slt (with angle alone GCC reloads the angle after the loop, and compares
  // with slti)
  int halfTurn = DEGREES(180);
  short *anglePtr = angle;

  while (target < *anglePtr) {
    *anglePtr -= DEGREES(360);
  }
  if (halfTurn < target - *angle) {
    *angle += DEGREES(360);
  }
}
