#include "langimg/rider.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/ease.h"
#include "langimg/motor.h"
#include "langimg/race.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include <libgte.h>
#include <stdlib.h>

/* The game's code built with GCC 2.91.66
 * (docs/matching/issue-9-langimg-chunk08.md). */

inline void CobjetMotoHumain::FloorNormalTurned(Vector3 *normal,
                                                Matrix *rotation,
                                                Vector3 *turned) {
  normal->Set(m_floorNormal);
  rotation->SetRotationY(-m_angles.vy);
  turned->Zero();
  ((Vector3 *)rotation->t)->Zero();
  rotation->Rotate(normal, turned);
  *turned += *rotation->Trans();
  normal->Set(*turned);
}

// The joint's position turned by the bike's angles (without the lean),
// then back by all three
inline void RaceEntry::PlaceRiderJoint(CobjetMotoHumain *bike, Vector3 *joint,
                                       SVector *unleanedAngles,
                                       SVector *bikeAngles, Vector3 *turned,
                                       SVector *placed, Matrix *unleanedMatrix,
                                       Matrix *bikeMatrix,
                                       Vector3 *turnedBack) {
  Vector3 *bikePos;
  Matrix *inverse;

  m_pose.m_positions[3].ToVector(*joint);
  unleanedAngles->Set(0, bike->m_angles.vy, bike->m_angles.vz);
  bikeAngles->Set(bike->m_angles.vx, bike->m_angles.vy, bike->m_angles.vz);
  unleanedMatrix->Rotation(unleanedAngles);
  bikePos = &bike->m_pos;
  ((Vector3 *)unleanedMatrix->t)->SetAll(0);
  ((Vector3 *)unleanedMatrix->t)->Set(*bikePos);
  bikeMatrix->Rotation(bikeAngles);
  inverse = bikeMatrix;
  ((Vector3 *)bikeMatrix->t)->SetAll(0);
  ((Vector3 *)bikeMatrix->t)->Set(*bikePos);
  inverse->Invert();
  unleanedMatrix->Rotate(joint, turned);
  *turned += *unleanedMatrix->Trans();
  inverse->Rotate(turned, turnedBack);
  *turnedBack += *bikeMatrix->Trans();
  placed->FromVector(*turnedBack);
  m_pose.m_positions[3].Set(*placed);
}

/* The rider's animation while riding: the lean's channel (0xA0) follows
 * the steering, and blends the turning animations; the jumps (m_jumpState's
 * states, m_crouch) or the bumps (m_bounce, m_bounceSpeed) blend the crouch;
 * the joint's angles and position follow the lean and the steering; the rider
 * looks back (m_lookBlend, m_lookSide) when the bike stays slow for a while.
 * The clamps are written as ?: chains, dy's sum goes to a second
 * variable (dy2), and the frame time is read into a local before each
 * += (the original's load order). The do { } while (0) around the
 * joint's x limit (the permuter's) gives its x/y clamps the original's
 * $a1/$a2. */
void RiderState::AnimRide(RaceEntry *entry, Pose *poses, int jumpCrouch) {
  CobjetMotoHumain *bike = entry->RiderBike();
  Vector3 velocity;
  Vector3 zero;
  int frameMs = gTimer.m_frameMs;
  int speed = bike->m_forwardSpeed;
  int lean = bike->m_angles.vx;
  int pitchTurn = (bike->m_groundPitch << 12) / FIXED_TWO_PI;
  int steer = bike->m_angles.vz;
  int brakeSliding;
  int steering;
  int leanValue, crouch, crouchSum, shake, leanTarget, leanWeight, crouchWeight,
      crouchBlend, jointTurn, shakeLift, twist;
  int crouchClamped, shakeClamped, twistClamped;
  int leanBlend;
  int groundBlend;
  int shakeAmplitude, shakeFullSpeed, shakeLimit;
  int shakeStep;
  int jointDrop;
  int jointDy;
  int lookBlend;
  int absSpeed;
  unsigned startState;
  int twistTarget;
  int bounceGap;
  unsigned jumpState;
  Pose *leanPose, *weightedPose, *unweightedPose;
  Pose *straightPose;
  Pose *pose;
  unsigned holding;

  brakeSliding = 0;
  if (!jumpCrouch && bike->m_human) {
    brakeSliding = bike->m_brakeSlide != 0;
  }
  steering = 0;
  if (jumpCrouch) {
    steering = bike->m_steerDir != 0;
  } else if (brakeSliding) {
    steering = 1;
  }
  // the steering's dead zone
  if (!steering || abs(steer) < DEGREES(11.25)) {
    m_leanChan.m_rate = FIXED(0.28);
    m_leanChan.m_lead = FIXED(1.0 / 3);
    m_leanChan.m_target = 0;
    m_leanChan.Step(frameMs);
  } else if (steer > DEGREES(11.25)) {
    m_leanChan.m_rate = FIXED(0.28);
    m_leanChan.m_target = ONE;
    m_leanChan.Step(frameMs);
  } else if (steer < -DEGREES(11.25)) {
    m_leanChan.m_rate = FIXED(0.28);
    m_leanChan.m_target = -ONE;
    m_leanChan.Step(frameMs);
  }
  leanValue = m_leanChan.m_value;
  leanBlend = abs(leanValue);
  if (leanBlend > ONE) {
    leanBlend = ONE;
  }
  if (leanBlend < ONE / 2) {
    leanBlend *= 2;
    leanPose = straightPose = &poses[2];
    weightedPose = &poses[14];
    unweightedPose = &poses[13];
  } else {
    leanBlend = (leanBlend - ONE / 2) * FIXED(1.9) / ONE;
    if (leanValue < 0) {
      leanPose = &poses[5];
      straightPose = &poses[2];
      unweightedPose = straightPose;
      weightedPose = straightPose;
    } else {
      leanPose = &poses[3];
      straightPose = &poses[2];
      unweightedPose = straightPose;
      weightedPose = straightPose;
    }
  }
  velocity = bike->m_baseVelocity;
  if (jumpCrouch) {
    jumpState = m_jumpState;
    startState = jumpState;
    if ((jumpState == JUMP_NONE && bike->m_onGround) ||
        jumpState == JUMP_PUSHED || jumpState == JUMP_EASING) {
      if (startState == JUMP_NONE && m_crouchSpeed <= velocity.vy) {
        m_jumpState = JUMP_PUSHED;
        jumpState = JUMP_PUSHED;
      }
      if (jumpState < JUMP_EASING) {
        crouch = m_crouchSpeed += -(m_crouch * FIXED(1.6)) / ONE;
        if (crouch < 0) {
          m_crouchSpeed = crouch + -crouch / 12;
        }
        if (m_jumpState == JUMP_PUSHED) {
          m_crouch += m_crouchSpeed * frameMs / SECONDS(1);
          if (m_crouch > 0) {
            m_crouch = 0;
          }
        }
      } else {
        m_crouch = m_crouchChan.Step(frameMs);
      }
      if (m_jumpState == JUMP_PUSHED) {
        if (m_crouchSpeed >= 0) {
          m_jumpState = JUMP_EASING;
        }
        crouch = m_crouch;
        if (crouch < -(ONE - 1)) {
          m_jumpState = JUMP_EASING;
          m_crouch = -ONE;
        }
        if (!bike->m_onGround) {
          m_jumpState = JUMP_EASING;
        }
        if (m_jumpState == JUMP_EASING) {
          m_crouchChan.Reset(m_crouch);
          m_crouchChan.m_target = 0;
          crouch = FIXED(1.0 / 3);
          m_crouchChan.m_lead = crouch;
          m_crouchChan.m_rate = FIXED(0.36);
          if (!bike->m_onGround) {
            m_crouchChan.m_rate = FIXED(0.4);
          }
        }
      } else if (m_jumpState == JUMP_EASING) {
        crouch = m_crouch;
        if (crouch < -(ONE - 1)) {
          m_crouch = -ONE;
          crouch = m_crouch;
        }
        // back up within 16 4096ths
        if (crouch >= -0xF) {
          m_crouch = 0;
          m_jumpState = JUMP_DONE;
        }
      }
    } else if (bike->m_onGround) {
      m_crouchSpeed = 0;
      crouch = m_crouch;
      if (crouch) {
        m_crouch = crouch + -crouch / 4;
      }
    } else {
      m_jumpState = JUMP_NONE;
      m_crouchSpeed = velocity.vy;
      crouch = m_crouch;
      if (crouch) {
        m_crouch = crouch + -crouch / 4;
        crouch = m_crouch;
      }
      if (crouch >= -0xF) {
        m_crouch = 0;
      }
    }
    crouch = m_crouch;
    if (bike->m_human) {
      m_crouch = crouch + (ONE - bike->m_crouch.m_value);
    } else {
      m_crouch = crouch + (ONE - bike->m_slide);
    }
    crouchSum = m_crouch;
    crouchClamped = crouchSum < -ONE ? -ONE : crouchSum > 0 ? 0 : crouchSum;
    m_crouch = crouchClamped;
  } else {
    m_bounce.vy += -(m_bounceSpeed.vy * FIXED(1.25)) / ONE;
    bounceGap = m_bounce.vy - velocity.vy;
    m_bounce.vy += -bounceGap / 512;
    if (bounceGap < -METRES_PER_SECOND(6)) {
      m_bounce.vy += 500; // tuning
    }
    m_bounceSpeed.vy += bounceGap * frameMs / SECONDS(1);
    if (m_bounceSpeed.vy < -ONE) {
      m_bounceSpeed.vy = -ONE;
      m_bounce.vy = velocity.vy;
    } else if (m_bounceSpeed.vy > 0) {
      m_bounceSpeed.vy = 0;
      m_bounce.vy = velocity.vy;
    }
  }
  // the road's shake: up to shakeAmplitude (4.12), whole from shakeFullSpeed
  // (m/s) on, kept within shakeLimit
  shakeAmplitude = FIXED(0.125);
  shakeFullSpeed = 10;
  m_unusedFC = 0;
  m_unusedF8 = 0;
  shakeLimit = FIXED(0.0625);
  if (!jumpCrouch) {
    shakeAmplitude = FIXED(0.25);
    shakeFullSpeed = 20;
    shakeLimit = FIXED(0.125);
  }
  shakeStep = 0;
  if (bike->m_onGround) {
    int groundSpeed = bike->m_forwardSpeed;

    if (groundSpeed >= METRES_PER_SECOND(1)) {
      // Random::Next's 0 to 0x7FFF
      shakeStep = Random::Next(1) * shakeAmplitude / RANDOM_NUMBER_MAX;
      if (groundSpeed < shakeFullSpeed << 12) {
        shakeStep = shakeStep * groundSpeed / shakeFullSpeed / ONE;
      }
    }
  }
  m_shake = shake = (m_shake + shakeStep) / 2;
  if (shake < -shakeLimit) {
    shakeClamped = -shakeLimit;
  } else if (shake <= shakeLimit) {
    shakeClamped = shake;
  } else {
    shakeClamped = shakeLimit;
  }
  m_shake = shakeClamped;
  if (bike->m_onGround) {
    leanTarget = ONE / 2;
    leanTarget -= lean > 0 ? lean << 3 : lean * 8;
    m_leanWeight = m_leanWeight * 3 / 4 + leanTarget / 4;
    m_leanWeight -= (lean - m_lastLean) * 8;
  } else {
    m_leanWeight -= m_leanWeight / 8;
    if (m_leanWeight > 0) {
      m_leanWeight--;
      if (m_leanWeight < 0) {
        m_leanWeight = 0;
      }
    } else if (m_leanWeight < 0) {
      m_leanWeight++;
      if (m_leanWeight > 0) {
        m_leanWeight = 0;
      }
    }
  }
  m_lastLean = lean;
  leanWeight = m_leanWeight;
  groundBlend = leanWeight < 0 ? 0 : leanWeight > ONE ? ONE : leanWeight;
  pose = &entry->m_pose;
  pose->Blend4(leanBlend, groundBlend, leanPose, weightedPose, unweightedPose,
               leanPose);
  if (jumpCrouch) {
    m_crouchWeight = -m_crouch * 2;
  } else {
    m_crouchWeight = -m_bounceSpeed.vy;
  }
  if (bike->m_human) {
    CobjetMotoHumain *riderBike = entry->RiderBike();

    // a trial bike: its foot down costs a penalty (below)
    if (bike->m_motorKind == MotoBase::MOTOR_TRIAL) {
      m_crouchWeight -= riderBike->m_crouchRate / 2;
    } else {
      m_crouchWeight -= riderBike->m_crouchRate / 3;
    }
  } else {
    m_crouchWeight -= entry->RiderBike()->m_leanExtra / 3;
  }
  crouchWeight = m_crouchWeight;
  crouchBlend = crouchWeight < 0 ? 0 : crouchWeight > ONE ? ONE : crouchWeight;
  m_crouchWeight = crouchBlend;
  pose->Blend4(crouchBlend, groundBlend, &poses[12], pose, pose, &poses[11]);
  entry->m_curPose = pose;
  jointDrop = 0;
  zero.vx = zero.vy = zero.vz = 0;
  // the joint's x turn by the lean's weight, at most 22 (or -20) units of the
  // pose's angles
  if (m_leanWeight > ONE) {
    jointTurn = (m_leanWeight - ONE) / 8 >> 2;
    if (jumpCrouch) {
      if (jointTurn > 22) {
        jointTurn = 22;
      }
    } else if (jointTurn > 22) {
      jointTurn = (jointTurn - 22) / 2 + 22;
    }
    entry->m_pose.m_angles[3].m_x = jointTurn;
  } else if (m_leanWeight < 0) {
    jointTurn = m_leanWeight / 8 >> 2;
    if (jumpCrouch && jointTurn < -20) {
      jointTurn = -20;
    }
    entry->m_pose.m_angles[3].m_x = jointTurn;
  }
  if (jumpCrouch) {
    if (m_leanWeight > ONE / 2) {
      jointDrop = -abs((m_leanWeight - ONE / 2) / 8) >> 4;
    }
  } else {
    jointDrop = -(abs(lean) >> 4);
  }
  shakeLift = m_shake;
  if (jumpCrouch) {
    shakeLift -= FIXED(0.0625);
  } else {
    shakeLift -= FIXED(0.125);
  }
  jointDy = jointDrop + (shakeLift >> 4);
  // A workaround: twistTarget's 0 in a do { } while (0), whose loop notes keep
  // sched1 from moving it above jointDy's sum (docs/decomp.md, "Steering that
  // stays")
  do {
    twistTarget = 0;
  } while (0);
  if (!jumpCrouch) {
    twistTarget = -steer / 3;
  }
  if (bike->m_onGround) {
    m_twist = m_twist * 2 / 3 + twistTarget / 3;
  } else if (jumpCrouch) {
    m_twist = m_twist * 15 / 16 + twistTarget / 16;
  } else {
    m_twist = m_twist * 31 / 32 + twistTarget / 32;
  }
  twist = steer - m_lastSteer;
  if (jumpCrouch) {
    twist *= 2;
    m_twist -= twist;
  } else if (abs(twist) >= 3) { // tuning: a steering change of 3 or more
    if (twist * steer > 0) {
      twist *= 2;
      m_twist -= twist;
    } else {
      m_twist -= twist;
    }
  }
  twist = m_twist;
  // within +-120 degrees (tuning)
  twistClamped = twist < -DEGREES(120)  ? -DEGREES(120)
                 : twist > DEGREES(120) ? DEGREES(120)
                                        : twist;
  m_twist = twistClamped;
  entry->m_pose.m_angles[3].m_z += -twistClamped >> 2;
  m_lastSteer = steer;
  {
    PosePosition *positions = entry->m_pose.m_positions;
    int px = positions[3].vx;
    int py = jointDy + positions[3].vy;
    int pz = positions[3].vz;

    if (m_jointMaxX < px) {
      px = m_jointMaxX;
    }
    if (m_jointMaxY < py) {
      py = m_jointMaxY;
    }
    if (m_jointMaxZ < pz) {
      pz = m_jointMaxZ;
    }
    if (px < m_jointMinX) {
      // A workaround: the clamp in a do { } while (0), its loop weight on the
      // registers' priorities (docs/decomp.md, "Steering that stays")
      do {
        px = m_jointMinX;
      } while (0);
    }
    if (!jumpCrouch && py < m_jointMinY) {
      py = m_jointMinY;
    }
    if (pz < m_jointMinZ) {
      pz = m_jointMinZ;
    }
    entry->m_pose.m_positions[3].vx = px;
    entry->m_pose.m_positions[3].vy = py;
    entry->m_pose.m_positions[3].vz = pz;
  }
  absSpeed = abs(speed);
  holding = 0;
  if (bike->m_human) {
    if (bike->m_onGround == MotoBase::GROUND_BOTH && absSpeed < m_holdSpeed &&
        bike->m_moveSpeed < m_holdSpeed && abs(pitchTurn) < m_holdTurn) {
      holding = !bike->m_throttleHeld;
    }
    if (entry->RiderBike()->m_crouchRate) {
      holding = 0;
    }
  } else if (bike->m_onGround == MotoBase::GROUND_BOTH &&
             absSpeed < m_holdSpeed && bike->m_moveSpeed < m_holdSpeed &&
             abs(pitchTurn) < m_holdTurn) {
    holding = 1;
  }
  if (entry->m_flagBytes[1] == RaceEntry::MODE_NOT_STARTED) {
    holding = 1;
  }
  if (holding) {
    unsigned lookBackDelay = SECONDS(0.25);

    if (bike->m_motorKind == MotoBase::MOTOR_TRIAL) {
      lookBackDelay = SECONDS(1.4);
    }
    if (lookBackDelay < (u32)m_stillTime) {
      m_lookBlend -= gTimer.m_frameMs * 11;
      if (m_lookBlend < 0) {
        m_lookBlend = 0;
      }
      if (m_lookSide == 0) {
        Vector3 normal;
        Matrix turn;
        Vector3 turned;

        bike->FloorNormalTurned(&normal, &turn, &turned);
        if (normal.vx > FIXED(0.0625)) {
          m_lookSide = -1;
        } else {
          m_lookSide = 1;
        }
      }
    }
    {
      int elapsed = gTimer.m_frameMs;

      m_stillTime += elapsed;
    }
  } else {
    if (m_gestureHeld) {
      m_lookBlend += gTimer.m_frameMs * 6;
    } else {
      m_lookBlend += gTimer.m_frameMs * 18;
    }
    if (m_lookBlend > ONE) {
      m_lookBlend = ONE;
      m_lookSide = 0;
    }
    m_stillTime = 0;
  }
  // into the race, later for each player
  if (m_gestureMs == 0 &&
      entry->m_playerIndex * SECONDS(0.2) + SECONDS(2.6) < gTimer.m_gameTime &&
      entry->m_flagBytes[1] == RaceEntry::MODE_NOT_STARTED) {
    m_gestureOn = 1;
  }
  if (bike->m_motorKind == MotoBase::MOTOR_TRIAL) {
    entry->Penalty(m_lookBlend);
  }
  lookBlend = m_lookBlend;
  if (lookBlend < ONE) {
    if (m_gestureHeld) {
      if (lookBlend < ONE / 2) {
        pose->Blend(lookBlend * 2, &poses[15], straightPose);
      } else {
        pose->Blend((lookBlend - ONE / 2) * 2, straightPose, pose);
      }
    } else if (m_gestureOn) {
      {
        int elapsed = gTimer.m_frameMs;

        m_gestureMs += elapsed;
      }
      if (m_gestureMs > SECONDS(1)) {
        lookBlend = ONE;
        m_gestureHeld = 1;
      } else {
        lookBlend = (m_gestureMs << 12) / SECONDS(1);
      }
      pose->Blend(lookBlend, &poses[8], &poses[15]);
    } else if (m_lookSide < 0) {
      pose->Blend(lookBlend, &poses[7], pose);
    } else {
      pose->Blend(lookBlend, &poses[8], pose);
    }
    entry->m_curPose = pose;
    if (!m_gestureHeld) {
      Vector3 joint;
      SVector unleanedAngles;
      SVector bikeAngles;
      Vector3 turned;
      SVector placed;
      Matrix unleanedMatrix;
      Matrix bikeMatrix;
      Vector3 turnedBack;

      entry->m_pose.m_angles[3].m_x -= lean >> 2;
      entry->PlaceRiderJoint(bike, &joint, &unleanedAngles, &bikeAngles,
                             &turned, &placed, &unleanedMatrix, &bikeMatrix,
                             &turnedBack);
    }
  } else if (entry->m_flagBytes[1] != RaceEntry::MODE_NOT_STARTED) {
    m_gestureHeld = 0;
    m_gestureOn = 0;
  }
}

/* What it took (docs/matching/issue-9-langimg-chunk08.md): abs() (MIPS's
 * abssi2 is one insn, so the /24's constant is scheduled above it), the
 * translation read whole before it's stored (Vector3::Set), the animations'
 * two addresses taken before the steering (throttlePose, idlePose), steer * 12
 * in a local, the clamp's arms on a copy (twistCopy), the joint's position
 * read before the offsets are added, the pointer pd, the calls through two
 * inlines (SVector::ToMatrix, Matrix::Apply) so &bikeMatrix and &lastPos aren't
 * kept in saved registers, and the angles' z in jointZ (a short), which the
 * joint's z reuses later: a pseudo live across blocks, so global alloc places
 * it after the block's locals. */

/* The rider's pose from the input: the speed, with the throttle held, blends
 * m_throttleChan; the bike's angles make a matrix that turns m_lastBikePos
 * and m_lastMove (the bike's move, scaled by m_bounceScale, kept in
 * jointShift); the steering follows m_twist, which picks the left or right
 * animation; the joint's angles in the entry's pose (m_pose) are set from the
 * steering and its position moved by jointShift and the lean, clamped to
 * m_jointMin..m_jointMax; m_movingChan then blends pose 11 in. */
// The matrix of three angles, through an inline: the matrix's address goes
// to Matrix::Rotation (0x80022CD4) straight, not kept for the later uses of
// &bikeMatrix
inline void SVector::ToMatrix(Matrix *matrix) { matrix->Rotation(this); }

void RiderState::AnimFromInput(RaceEntry *entry, Pose *poses) {
  CobjetMotoHumain *bike = entry->RiderBike();
  SVector angles;
  Matrix bikeMatrix;
  Matrix inverse;
  Vector3 lastPos;
  Vector3 move;
  Vector3 moveChange;
  Vector3 jointShift;
  Vector3 point;
  Vector3 zero;
  int lean;
  int speed;
  int throttleBlend;
  int throttleTarget;
  int steer;
  int frameMs;
  int turnBlend;
  Pose *turnPose;
  PosePosition *positions;
  int jointX, jointY, jointZ;
  Pose *throttlePose;
  Pose *idlePose;

  throttleTarget = abs(bike->m_forwardSpeed);
  speed = throttleTarget;
  throttleTarget /= 24;
  lean = bike->m_angles.vx;
  if (throttleTarget > ONE) {
    throttleTarget = ONE;
  }
  if (bike->m_throttleHeld) {
    m_throttleChan.m_target = throttleTarget;
    m_throttleChan.m_rate = FIXED(0.24);
    m_throttleChan.m_lead = FIXED(0.2);
  } else {
    m_throttleChan.m_target = 0;
    m_throttleChan.m_rate = FIXED(0.4);
    m_throttleChan.m_lead = FIXED(0.5);
  }
  m_throttleChan.Step(gTimer.m_frameMs);
  throttleBlend = m_throttleChan.m_value;
  if (throttleBlend > ONE) {
    throttleBlend = ONE;
  }
  if (throttleBlend < 0) {
    throttleBlend = 0;
  }
  steer = bike->m_angles.vz;
  jointZ = (short)steer; // the steering first, the joint's z later
  angles.Set(bike->m_angles.vx, bike->m_angles.vy, jointZ);
  angles.ToMatrix(&bikeMatrix);
  ((Vector3 *)bikeMatrix.t)->SetAll(0);
  ((Vector3 *)bikeMatrix.t)->Set(bike->m_pos);
  inverse = bikeMatrix;
  inverse.Invert();
  inverse.Apply(&m_lastBikePos, &lastPos);
  move.SetNeg(lastPos);
  moveChange.SetDiff(move, m_lastMove);
  {
    Vector3 *pd = &jointShift;
    point.SetNeg(move);
    pd->SetDiv(point, m_bounceScale);
    zero.Zero();
    bikeMatrix.Apply(&zero, &point);
    m_lastBikePos.Copy(point);
    m_lastMove.Copy(move);
  }
  frameMs = gTimer.m_frameMs;
  throttlePose = &poses[1];
  idlePose = &poses[2];
  if (bike->m_human) {
    {
      int twistTarget = steer * 12;
      m_twist = m_twist * 3 / 4 + twistTarget / 4;
    }
    m_twist -= (steer - m_lastSteer) * 6;
  }
  m_lastSteer = steer;
  {
    int twist = m_twist;
    int twistCopy = twist;
    turnBlend = twist < -ONE ? -ONE : twistCopy <= ONE ? twist : ONE;
  }
  turnPose = &poses[3];
  if (turnBlend < 0) {
    turnPose = &poses[5];
  }
  turnBlend = abs(turnBlend);
  entry->m_pose.Blend4(turnBlend, throttleBlend, turnPose, throttlePose,
                       idlePose, turnPose);
  entry->m_curPose = &entry->m_pose;
  entry->m_pose.m_angles[10].m_z = steer / 12;
  entry->m_pose.m_angles[10].m_y = steer / 10;
  positions = entry->m_pose.m_positions;
  jointX = positions[3].vx;
  jointY = positions[3].vy;
  jointZ = positions[3].vz;
  jointX += jointShift.vx;
  jointY += jointShift.vy;
  jointZ += jointShift.vz;
  if (lean > 0) {
    entry->m_pose.m_angles[3].m_x -= lean * m_leanTurnPos >> 14;
  } else {
    entry->m_pose.m_angles[3].m_x -= lean * m_leanTurnNeg >> 14;
    jointY -= lean * m_leanShiftY >> 10;
    jointZ -= lean * m_leanShiftZ >> 10;
  }
  if (m_jointMaxX < jointX) {
    jointX = m_jointMaxX;
  }
  if (m_jointMaxY < jointY) {
    jointY = m_jointMaxY;
  }
  if (m_jointMaxZ < jointZ) {
    jointZ = m_jointMaxZ;
  }
  if (jointX < m_jointMinX) {
    jointX = m_jointMinX;
  }
  if (jointY < m_jointMinY) {
    jointY = m_jointMinY;
  }
  if (jointZ < m_jointMinZ) {
    jointZ = m_jointMinZ;
  }
  entry->m_pose.m_positions[3].vx = jointX;
  entry->m_pose.m_positions[3].vy = jointY;
  entry->m_pose.m_positions[3].vz = jointZ;
  if (speed < METRES_PER_SECOND(1) && !bike->m_throttleHeld) {
    m_movingChan.m_target = 0;
    m_movingChan.m_rate = FIXED(0.3);
    {
      int elapsed = gTimer.m_frameMs;
      m_stillTime += elapsed;
    }
  } else {
    m_movingChan.m_target = ONE;
    m_movingChan.m_rate = FIXED(0.15);
    m_stillTime = 0;
  }
  m_movingChan.Step(frameMs);
  entry->m_pose.Blend(m_movingChan.m_value, &poses[11], &entry->m_pose);
}

/* Holds a pose while the input stays small, for m_holdMs; or blends
 * towards the side the input leans to. */
void RiderState::AnimHold(RaceEntry *entry, Pose *poses) {
  CobjetMotoHumain *bike = entry->RiderBike();
  int speed = bike->m_forwardSpeed;
  int lean = bike->m_angles.vx;

  if (m_holding || (ABS(speed) < m_holdSpeed && ABS(lean) < m_holdTurn)) {
    if (!m_holding) {
      int now = gTimer.m_gameTime;

      m_holding = 1;
      m_holdUntil = now + m_holdMs;
    } else if ((u32)gTimer.m_gameTime > m_holdUntil) {
      m_holding = 0;
    }
    entry->m_pose.CopyFrom(&poses[7]);
    entry->m_curPose = &entry->m_pose;
  } else {
    int steer = bike->m_angles.vz;
    int blend = (abs(steer) << 12) / m_leanRange;

    if (blend > ONE) {
      blend = ONE;
    }
    if (steer < 0) {
      entry->m_pose.Blend(blend, &poses[1], &poses[5]);
    } else {
      entry->m_pose.Blend(blend, &poses[1], &poses[3]);
    }
    entry->m_curPose = &entry->m_pose;
  }
}

int RiderState::Reset() {
  Vector3 zero;

  zero.Zero();
  m_holding = 0;
  m_unused10 = 0;
  m_holdUntil = 0;
  m_lastBikePos.Copy(zero);
  zero.Zero();
  m_lastMove.Copy(zero);
  m_bounce.Zero();
  m_bounceSpeed.Zero();
  m_leanWeight = 0;
  m_crouch = 0;
  m_lastLean = 0;
  m_lastSteer = 0;
  m_twist = 0;
  m_crouchSpeed = 0;
  m_jumpState = JUMP_EASING;
  m_leanChan.Reset(0);
  m_unusedBC.Reset(0);
  m_movingChan.Reset(0);
  m_crouchChan.Reset(0);
  m_throttleChan.Reset(0);
  m_shake = 0;
  m_unusedF8 = 0;
  m_unusedFC = 0;
  m_unused100 = 0;
  m_crouchWeight = 0;
  m_unused108 = 0;
  m_stillTime =
      SECONDS(0.25) + 1; // past AnimRide's, the rider looks back at once
  m_lookBlend = 0;
  m_lookSide = 0;
  m_gestureHeld = 0;
  m_gestureOn = 0;
  m_gestureMs = 0;
  return 1;
}

void RiderState::SetNeighbourTurn(int turn) {}

// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
