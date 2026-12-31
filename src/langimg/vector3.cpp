#include "common.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "mulshift.h"

/* The vectors' turns, planes and lengths the bike's dynamics use, GCC 2.91.66,
 * -G5956, split addresses, -fmove-all-movables -fwritable-strings (bike.cpp's
 * flags): their own file before the motor's (motor.cpp) and the bike's
 * (bike.cpp), after the rider's deferred inlines (docs/source_files.md). The
 * rest of Vector3 is vecmath.cpp's, further on in the link. They have no data.
 */

/* The vector turned a quarter about y, in the plane. */
Vector3 Vector3::PerpY() const return out {
  int z = vz;

  out.vy = 0;
  out.vx = z;
  out.vz = -vx;
}

void Vector3::TurnSide(int shift, int angle, int angleShift) {
  Vector3 side = PerpY();
  int unit;

  unit = 1 << shift;
  side.ScaleToLength(unit, shift);
  side.MulShift(angle << (shift - angleShift), shift);
  *this += side;
  ScaleToLength(unit, shift);
}

/* Turns v by up to 0.3 radians (as 4.12) about its side and about y, each
 * angle clamped and with its own fraction bits; v renormalized if it turned.
 * The clamped yaw is also kept in the parameter, which the test reads. The
 * bike passes a third angle and its fraction bits (the roll), unused. */
void Vector3::TurnLimited(int shift, int pitch, int pitchShift, int yaw,
                          int yawShift, int roll, int rollShift) {
  int yawLimit = FIXED(0.3);
  int pitchLimit;
  int unturned;
  int clampedYaw, clampedPitch;

  if (yawShift > 12) {
    yawLimit <<= yawShift - 12;
  } else if (yawShift < 12) {
    yawLimit >>= 12 - yawShift;
  }
  pitchLimit = FIXED(0.3);
  if (pitchShift > 12) {
    pitchLimit <<= pitchShift - 12;
  } else if (pitchShift < 12) {
    pitchLimit >>= 12 - pitchShift;
  }
  if (yaw < -yawLimit) {
    clampedYaw = -yawLimit;
  } else if (yaw <= yawLimit) {
    clampedYaw = yaw;
  } else {
    clampedYaw = yawLimit;
  }
  yaw = clampedYaw;
  if (pitch < -pitchLimit) {
    clampedPitch = -pitchLimit;
  } else if (pitch <= pitchLimit) {
    clampedPitch = pitch;
  } else {
    clampedPitch = pitchLimit;
  }
  unturned = 1;
  if (yaw) {
    Vector3 side = PerpY();

    side.ScaleToLength(1 << shift, shift);
    side.MulShift(clampedYaw << (shift - yawShift), shift);
    *this += side;
    unturned = 0;
  }
  if (clampedPitch) {
    Vector3 side = PerpY();
    Vector3 up = side.CrossShiftCall(*this, shift);

    up.ScaleToLength(1 << shift, shift);
    up.MulShift(clampedPitch << (shift - pitchShift), shift);
    *this += up;
    unturned = 0;
  }
  if (!unturned) {
    ScaleToLength(1 << shift, shift);
  }
}

/* The cross product's y, in fixed point with s fraction bits. */
int Vector3::CrossYShift(Vector3 *other, int shift) {
  return MULSHIFT(vz, other->vx, shift) - MULSHIFT(vx, other->vz, shift);
}

/* v's y on the plane through 0 with normal n, 4.12. */
void Vector3::PlaneY(Vector3 n) {
  int y = 0;

  if (n.vy) {
    int dotX = MULSHIFT(vx, n.vx, 12);

    y = dotX + MULSHIFT(vz, n.vz, 12);
    y = -((y << 12) / n.vy);
  }
  vy = y;
}

/* As Vector3::PlaneY, with 26 fraction bits. */
void Vector3::PlaneY26(Vector3 n) {
  int y = 0;

  if (n.vy) {
    int dotX = MULSHIFT(vx, n.vx, 26);

    y = dotX + MULSHIFT(vz, n.vz, 26);
    y = -MathShlDiv(y, 26, n.vy);
  }
  vy = y;
}

/* v scaled to the length len. */
void Vector3::ScaleToLength(int len, int shift) {
  int length = ExactLength();

  if (length) {
    int scale = MathShlDiv(len, shift, length);

    vx = MULSHIFT(vx, scale, shift);
    vy = MULSHIFT(vy, scale, shift);
    vz = MULSHIFT(vz, scale, shift);
  }
}
