#include "langimg/anim.h"
#include "common.h"
#include "langimg/backdrop.h"
#include "langimg/envmap.h"
#include "langimg/frame.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgpu.h>
#include <libgte.h>

/* The animations' poses and drawing: one file (docs/source_files.md), the old
 * chunk_62, chunk_63 and chunk_64's head, to the deferred inlines
 * MatRotationSV (0x800928CC) and SVector::FromVector that end it. Its data,
 * gAnimDrawByKind, names chunk_62's and chunk_63's drawing functions. Built
 * with GCC 2.91.66, -G8, split addresses, -fmove-all-movables
 * (docs/matching/issue-63-langimg-chunk62.md, issue-64-langimg-chunk63.md,
 * issue-65-langimg-chunk64.md). */

// A point as two words, the way the GTE's VXY0 and VZ0 take it
struct GtePoint {
  int m_x, m_z;
};

void AnimChannel::TreePositions() {
  short flags = m_flags;

  if (!(flags & FLAG_NO_POSITION)) {
    if (flags & FLAG_FROM_PARENT) {
      Vector3 *partPos = &m_part->m_pos;
      Vector3 offsetPos;
      Matrix *parentMat;

      if (flags & FLAG_OFFSET) {
        Vector3 *offset = &m_offset;
        int x = partPos->vx;
        int y = partPos->vy;
        int z = partPos->vz;

        x += offset->vx;
        y += offset->vy;
        z += offset->vz;
        offsetPos.vx = x;
        offsetPos.vy = y;
        offsetPos.vz = z;
        partPos = &offsetPos;
      }
      parentMat = m_parent->m_mat;
      parentMat->Rotate(partPos, &m_pos);
      m_pos += *((Vector3 *)parentMat->t);
    } else {
      m_pos.Set(*((Vector3 *)m_mat->t));
    }
  }
  if (m_child) {
    m_child->TreePositions();
  }
  if (m_next) {
    m_next->TreePositions();
  }
}

// x * x + y * y + z * z, through the GTE's sqr
int SquaredLength3(int x, int y, int z) {
  int squareX, squareY, squareZ;

  GTE_MTC2(x, 9);
  GTE_MTC2(y, 10);
  GTE_MTC2(z, 11);
  gte_sqr0();
  GTE_MFC2(squareX, 25);
  GTE_MFC2(squareY, 26);
  squareX += squareY;
  GTE_MFC2(squareZ, 27);
  return squareX + squareZ;
}

int Length3(int x, int y, int z) {
  Vector3 v;

  v.Set(x, y, z);
  return v.Length();
}

/* A chain of two bones bent so the third's end stays put: the middle joint
 * placed from the lengths (the bones stretched out when the end is too far),
 * the positions in 1 << (12 - fracBits) units. */
void AnimChannel::IkSolveTwoBones(int fracBits) {
  int upShift;
  int baseX, baseY, baseZ;
  AnimChannel *mid;
  int toEndX, toEndY, toEndZ;
  int upperLength, lowerLength, reach;
  int distanceSq, distance;
  int jointX, jointY, jointZ;
  int upperLengthSq, along;
  int footX, footY, footZ;
  int height;
  int stretchLimit; // computed before the first test, for the delay slot
  int perpLength;

  baseX = m_ikPos.vx;
  baseY = m_ikPos.vy;
  baseZ = m_ikPos.vz;
  upShift = 12 - fracBits;
  baseX <<= upShift;
  baseY <<= upShift;
  baseZ <<= upShift;
  mid = m_next;
  toEndX = mid->m_next->m_ikPos.vx;
  toEndY = mid->m_next->m_ikPos.vy;
  toEndZ = mid->m_next->m_ikPos.vz;
  toEndX <<= upShift;
  toEndY <<= upShift;
  toEndZ <<= upShift;
  toEndX -= baseX;
  toEndY -= baseY;
  toEndZ -= baseZ;
  upperLength = m_length;
  lowerLength = mid->m_length;
  distanceSq = SquaredLength3(toEndX, toEndY, toEndZ);
  distance = SqrtRound(distanceSq);
  toEndX <<= 12;
  toEndY <<= 12;
  toEndZ <<= 12;
  if (distance != 0) {
    toEndX /= distance;
    toEndY /= distance;
    toEndZ /= distance;
  }
  reach = upperLength + lowerLength;
  stretchLimit = reach - 50;
  if (reach < distance ||
      (stretchLimit < distance && (m_flags & FLAG_STRETCHED))) {
    jointX = toEndX * upperLength;
    jointY = toEndY * upperLength;
    jointZ = toEndZ * upperLength;
    toEndX *= reach;
    m_flags |= FLAG_STRETCHED;
    toEndY *= reach;
    jointX >>= 12;
    m_ikDir.vx = jointX;
    jointX += baseX;
    jointY >>= 12;
    m_ikDir.vy = jointY;
    jointY += baseY;
    toEndZ *= reach;
    jointZ >>= 12;
    m_ikDir.vz = jointZ;
    jointZ += baseZ;
    toEndX >>= 12;
    toEndX += baseX;
    toEndY >>= 12;
    toEndY += baseY;
    toEndZ >>= 12;
    toEndZ += baseZ;
    toEndX >>= upShift;
    mid->m_ikPos.vx = jointX;
    mid->m_ikPos.vy = jointY;
    mid->m_ikPos.vz = jointZ;
    mid->m_next->m_ikPos.vx = toEndX;
    toEndY >>= upShift;
    mid->m_next->m_ikPos.vy = toEndY;
    toEndZ >>= upShift;
    mid->m_next->m_ikPos.vz = toEndZ;
    return;
  }
  upperLengthSq = upperLength * upperLength;
  along =
      (upperLengthSq - lowerLength * lowerLength + distanceSq) / (distance * 2);
  m_flags &= ~FLAG_STRETCHED;
  jointX = mid->m_ikPos.vx;
  jointY = mid->m_ikPos.vy;
  jointZ = mid->m_ikPos.vz;
  jointX <<= upShift;
  jointX -= baseX;
  jointY <<= upShift;
  jointY -= baseY;
  jointZ <<= upShift;
  jointZ -= baseZ;
  if (along < 0) {
    along = -along;
  }
  if (along > 0) {
    int heightSq = upperLengthSq - along * along;
    if (heightSq < 0) {
      height = SqrtRound(-heightSq);
    } else {
      height = -SqrtRound(heightSq);
    }
    footX = toEndX * along;
    footZ = toEndZ * along;
    footY = toEndY * along;
    footZ >>= 12;
    footY >>= 12;
    footX >>= 12;
    {
      int crossX = (jointY * footZ - jointZ * footY) >> upShift;
      int crossY = (jointZ * footX - jointX * footZ) >> upShift;
      int crossZ = (jointX * footY - jointY * footX) >> upShift;

      jointX = crossY * toEndZ - crossZ * toEndY;
      jointY = crossZ * toEndX - crossX * toEndZ;
      jointZ = crossX * toEndY - crossY * toEndX;
    }
  }
  perpLength = Length3(jointX, jointY, jointZ) >> 12;
  if (perpLength != 0) {
    jointX /= perpLength;
    jointY /= perpLength;
    jointZ /= perpLength;
  }
  if (along > 0) {
    jointX *= height;
    jointY *= height;
    jointZ *= height;
    jointX >>= 12;
    jointX += footX;
    jointY >>= 12;
    jointY += footY;
    jointZ >>= 12;
    jointZ += footZ;
  } else {
    jointX *= upperLength;
    jointY *= upperLength;
    jointZ *= upperLength;
    jointX >>= 12;
    jointY >>= 12;
    jointZ >>= 12;
  }
  m_ikDir.vx = jointX;
  jointX += baseX;
  m_ikDir.vy = jointY;
  jointY += baseY;
  m_ikDir.vz = jointZ;
  jointZ += baseZ;
  mid->m_ikPos.vx = jointX;
  mid->m_ikPos.vy = jointY;
  mid->m_ikPos.vz = jointZ;
}

extern u16 gAcosTable[]; // the arc cosines, by cosine

// A vector scaled to 1 << 15 by its length (a block: as a do { } while (0)
// the loop notes move the arguments' moves, 116 to 101)
#define NORMALIZE_15(x, y, z)                                                  \
  {                                                                            \
    normLength = SqrtRound(SquaredLength3(x, y, z));                           \
    x <<= 15;                                                                  \
    y <<= 15;                                                                  \
    z <<= 15;                                                                  \
    if (normLength) {                                                          \
      x /= normLength;                                                         \
      y /= normLength;                                                         \
      z /= normLength;                                                         \
    }                                                                          \
  }

/* The bone and the next one turned (each matrix rotated by the turn from its
 * direction to the wanted one), the next one's position moved with it. */
void AnimChannel::IkTurnTwoBones(int fracBits) {
  AnimChannel *mid = m_next;
  int jointX, jointY, jointZ;
  int midX, midY, midZ;
  int bone;
  AnimChannel *end;
  int upShift;
  int boneX, boneY, boneZ;
  int wantX, wantY, wantZ;
  int cosine;
  int halfAngle;
  int sine;
  int normLength;
  int axisLength;
  int xx, yy, zz, xy, xz, yz, wx, wy, wz;
  int m00, m01, m02, m10, m11, m12, m20, m21, m22;
  Matrix *mat;

  end = mid->m_next;
  jointX = mid->m_ikPos.vx;
  jointY = mid->m_ikPos.vy;
  jointZ = mid->m_ikPos.vz;
  midX = mid->m_pos.vx;
  upShift = 12 - fracBits;
  midY = mid->m_pos.vy;
  midZ = mid->m_pos.vz;
  midX <<= upShift;
  midY <<= upShift;
  midZ <<= upShift;
  for (bone = 0; bone < 2; bone++) {
    if (bone == 0) {
      wantX = m_pos.vx;
      wantY = m_pos.vy;
      wantZ = m_pos.vz;
      wantX <<= upShift;
      wantY <<= upShift;
      wantZ <<= upShift;
      boneX = midX - wantX;
      boneY = midY - wantY;
      boneZ = midZ - wantZ;
      NORMALIZE_15(boneX, boneY, boneZ);
      wantX = m_ikDir.vx;
      wantY = m_ikDir.vy;
      wantZ = m_ikDir.vz;
      NORMALIZE_15(wantX, wantY, wantZ);
    } else {
      wantX = end->m_ikPos.vx;
      wantY = end->m_ikPos.vy;
      wantZ = end->m_ikPos.vz;
      wantX <<= upShift;
      wantY <<= upShift;
      wantZ <<= upShift;
      wantX -= jointX;
      wantY -= jointY;
      wantZ -= jointZ;
      NORMALIZE_15(wantX, wantY, wantZ);
      boneX = end->m_pos.vx;
      boneY = end->m_pos.vy;
      boneZ = end->m_pos.vz;
      boneX <<= upShift;
      boneY <<= upShift;
      boneZ <<= upShift;
      boneX -= midX;
      boneY -= midY;
      boneZ -= midZ;
      NORMALIZE_15(boneX, boneY, boneZ);
    }
    cosine = boneX * wantX + boneY * wantY + boneZ * wantZ;
    cosine >>= 12;
    if (cosine > 0x3FFFF) {
      cosine = 0x3FFFF;
    } else if (cosine < -0x40000) {
      cosine = -0x40000;
    }
    {
      int cx = boneY * wantZ - boneZ * wantY;
      int cy = boneZ * wantX - boneX * wantZ;
      int cz = boneX * wantY - boneY * wantX;

      halfAngle =
          (gAcosTable[(cosine + 0x40000) >> 7] >> 1) & 0xFFF; // half the angle
      cosine = rcossin_tbl[halfAngle][1];                     // its cosine
      axisLength = Length3(cx, cy, cz) >> 12;
      if (axisLength) {
        cx /= axisLength;
        cy /= axisLength;
        cz /= axisLength;
      }
      sine = rcossin_tbl[halfAngle][0]; // its sine
      cx *= sine;
      cy *= sine;
      cz *= sine;
      cx >>= 12;
      cy >>= 12;
      cz >>= 12;
      GTE_MTC2(cx, 9);
      GTE_MTC2(cy, 10);
      GTE_MTC2(cz, 11);
      xy = (cx * cy) >> 12;
      gte_sqr12_b();
      wz = (cosine * cz) >> 12;
      GTE_MFC2(xx, 9);
      GTE_MFC2(yy, 10);
      GTE_MFC2(zz, 11);
      xz = (cx * cz) >> 12;
      wy = (cosine * cy) >> 12;
      yz = (cy * cz) >> 12;
      wx = (cosine * cx) >> 12;
    }
    m00 = ONE - (yy + zz) * 2;
    m01 = (xy - wz) * 2;
    m02 = (xz + wy) * 2;
    m10 = (xy + wz) * 2;
    m11 = ONE - (xx + zz) * 2;
    m12 = (yz - wx) * 2;
    m20 = (xz - wy) * 2;
    m21 = (yz + wx) * 2;
    m22 = ONE - (xx + yy) * 2;
    if (bone == 0) {
      mat = m_mat;
    } else {
      mat = mid->m_mat;
    }
    GTE_CTC2((m00 & 0xFFFF) | (m01 << 16), 0);
    GTE_CTC2((m02 & 0xFFFF) | (m10 << 16), 1);
    GTE_CTC2((m11 & 0xFFFF) | (m12 << 16), 2);
    GTE_CTC2((m20 & 0xFFFF) | (m21 << 16), 3);
    GTE_CTC2(m22, 4);
    // The columns rotated: each loaded high half, z, low half. The shift
    // is its own statement so the or is (ior low high) and its result
    // takes the low half's register; written b | (a << 16), GCC puts the
    // shift first and the two halves swap $v0 and $v1.
    {
      int highHalf, lowHalf, zWord;

      highHalf = mat->m[1][0];
      zWord = mat->m[2][0];
      lowHalf = (u16)mat->m[0][0];
      highHalf <<= 16;
      GTE_SET_V0(lowHalf | highHalf, zWord);
      GTE_MVMVA(1, 0, 0, 3, 0);
      highHalf = mat->m[1][1];
      zWord = mat->m[2][1];
      lowHalf = (u16)mat->m[0][1];
      highHalf <<= 16;
      GTE_SET_V1(lowHalf | highHalf, zWord);
      GTE_MFC2(highHalf, 9);
      GTE_MFC2(lowHalf, 10);
      GTE_MFC2(zWord, 11);
      mat->m[0][0] = highHalf;
      mat->m[1][0] = lowHalf;
      mat->m[2][0] = zWord;
      GTE_MVMVA_B(1, 0, 1, 3, 0);
      highHalf = mat->m[1][2];
      zWord = mat->m[2][2];
      lowHalf = (u16)mat->m[0][2];
      highHalf <<= 16;
      GTE_SET_V2(lowHalf | highHalf, zWord);
      GTE_MFC2(highHalf, 9);
      GTE_MFC2(lowHalf, 10);
      GTE_MFC2(zWord, 11);
      mat->m[0][1] = highHalf;
      mat->m[1][1] = lowHalf;
      mat->m[2][1] = zWord;
      GTE_MVMVA_B(1, 0, 2, 3, 0);
      GTE_MFC2(lowHalf, 9);
      GTE_MFC2(highHalf, 10);
      GTE_MFC2(zWord, 11);
      mat->m[0][2] = lowHalf;
      mat->m[1][2] = highHalf;
      mat->m[2][2] = zWord;
    }
  }
  mid->m_pos >>= upShift;
  jointX -= midX;
  jointY -= midY;
  jointZ -= midZ;
  jointX >>= upShift;
  jointY >>= upShift;
  jointZ >>= upShift;
  {
    Matrix *midMat = mid->m_mat;

    midMat->t[0] += jointX;
    midMat->t[1] += jointY;
    midMat->t[2] += jointZ;
  }
}

// The square root, rounded (bits <<= 2 before the test: after it, GCC moved the
// argument to $t0 and was 45 off)
u32 SqrtRound(u32 x) {
  u32 root, remainder, bits;
  int step;

  if (x < 2) {
    return x;
  }
  bits = x;
  root = 0;
  remainder = 0;
  step = 15;
  if ((int)x >= 0) {
    int leadingZeros;

    GTE_LZC(leadingZeros, x);
    leadingZeros /= 2;
    step -= leadingZeros;
    bits = x << (leadingZeros * 2);
  }
  do {
    u32 trial;

    remainder = (remainder << 2) | (bits >> 30);
    root <<= 1;
    trial = root * 2 + 1;
    bits <<= 2;
    if (remainder >= trial) {
      root++;
      remainder -= trial;
    }
  } while (--step != -1);
  if (x - root * root >= root - 1) {
    root++;
  }
  return root;
}

void AnimChannel::EaseOffset(int x, int y, int z) {
  int velX = m_offsetVel.vx;
  int velY = m_offsetVel.vy;
  int velZ = m_offsetVel.vz;
  int offsetX = m_offset.vx;
  int offsetY = m_offset.vy;
  int offsetZ = m_offset.vz;

  x -= offsetX;
  y -= offsetY;
  z -= offsetZ;
  x -= velX;
  y -= velY;
  z -= velZ;
  x >>= 1;
  y >>= 1;
  z >>= 1;
  velX += x;
  velY += y;
  velZ += z;
  offsetX += velX;
  offsetY += velY;
  offsetZ += velZ;
  m_offsetVel.vx = velX;
  m_offsetVel.vy = velY;
  m_offsetVel.vz = velZ;
  m_offset.vx = offsetX;
  m_offset.vy = offsetY;
  m_offset.vz = offsetZ;
}

// Identity inlines: a channel's field through one keeps its address in a
// register for the stores (Anim::SetPose)
static inline SVector *AnglesOf(SVector *p) { return p; }
static inline Vector3 *PositionOf(Vector3 *p) { return p; }

// (the angles' and the position's addresses through AnglesOf and PositionOf,
// and the position read whole before its stores in the order y, z, x)
void Anim::SetPose(Pose *pose) {
  int ownCount = (u8)m_count << 24; // read unsigned (lbu), as the pose's
  int poseCount = pose->m_count << 24;
  int count = (ownCount < poseCount ? ownCount : poseCount) >> 24;
  int i;

  for (i = 0; i < count; i++) {
    PoseAngles *angles = pose->GetAngles(i);
    SVector *dest = AnglesOf(&m_chans[i].m_angles);
    PoseAngles packed;
    int x, y, z;

    packed = *angles;
    y = packed.m_y;
    z = packed.m_z;
    x = packed.m_x;
    dest->vx = x << 2;
    dest->vy = y << 2;
    dest->vz = z << 2;
    if (m_chans[i].m_flags & AnimChannel::FLAG_OFFSET) {
      PosePosition *position = pose->GetPosition(i);
      Vector3 pos;

      Vector3 *destPos, *srcPos;
      long posX, posY, posZ;

      pos.Set(position->vx, position->vy, position->vz);
      destPos = PositionOf(&m_chans[i].m_offset);
      srcPos = &pos;
      posX = srcPos->vx;
      posY = srcPos->vy;
      posZ = srcPos->vz;
      destPos->vy = posY;
      destPos->vz = posZ;
      destPos->vx = posX;
    }
  }
}

void Anim::SetPoseListed(Pose *pose, int enabled, int *channelIds) {
  if (enabled) {
    PosePosition zeroPosition;
    PoseAngles zeroAngles;
    int i, nextId, count;
    AnimChannel *chan;
    PoseAngles *angleSrc;
    PosePosition *positionSrc;
    s8 *angleIds;
    s8 *positionIds;
    s8 direct;

    zeroPosition.vx = 0;
    zeroPosition.vy = 0;
    zeroPosition.vz = 0;
    zeroAngles.m_x = 0;
    zeroAngles.m_y = 0;
    zeroAngles.m_z = 0;
    i = 0;
    angleSrc = pose->m_angles;
    positionSrc = pose->m_positions;
    angleIds = pose->m_angleIds;
    positionIds = pose->m_posIds;
    direct = pose->m_direct;
    count = (s8)m_count;
    chan = m_chans;
    nextId = *channelIds++;
    do {
      PoseAngles *angles;
      PosePosition *position;

      if (direct) {
        angles = angleSrc++;
      } else {
        angles = &zeroAngles;
        if (angleIds && *angleIds == i) {
          angles = angleSrc++;
          angleIds++;
        }
      }
      if (direct) {
        position = positionSrc++;
      } else {
        position = &zeroPosition;
        if (positionIds && *positionIds == i) {
          position = positionSrc++;
          positionIds++;
        }
      }
      if (i == nextId) {
        PoseAngles packed;
        int x, y, z;

        packed = *angles;
        y = packed.m_y;
        z = packed.m_z;
        x = packed.m_x;
        chan->m_angles.vx = x << 2;
        chan->m_angles.vy = y << 2;
        chan->m_angles.vz = z << 2;
        if (chan->m_flags & AnimChannel::FLAG_OFFSET) {
          int x = position->vx;
          int y = position->vy;
          int z = position->vz;

          chan->m_offset.vx = x;
          chan->m_offset.vy = y;
          chan->m_offset.vz = z;
        }
        nextId = *channelIds++;
      }
      chan++;
      i++;
    } while (--count);
  }
}

void Anim::SetAnglesListed(Pose *pose, int enabled, int *channelIds) {
  if (enabled) {
    PoseAngles zeroAngles;
    int i, nextId, count;
    AnimChannel *chan;
    PoseAngles *angleSrc;
    s8 *angleIds;
    s8 direct;

    zeroAngles.m_x = 0;
    zeroAngles.m_y = 0;
    zeroAngles.m_z = 0;
    i = 0;
    nextId = *channelIds++;
    chan = m_chans;
    angleSrc = pose->m_angles;
    angleIds = pose->m_angleIds;
    direct = pose->m_direct;
    count = (s8)m_count;
    do {
      PoseAngles *angles;

      if (direct) {
        angles = angleSrc++;
      } else if (angleIds && *angleIds == i) {
        angles = angleSrc++;
        angleIds++;
      } else {
        angles = &zeroAngles;
      }
      if (i == nextId) {
        PoseAngles packed;
        int x, y, z;

        packed = *angles;
        y = packed.m_y;
        z = packed.m_z;
        x = packed.m_x;
        chan->m_angles.vx = x << 2;
        chan->m_angles.vy = y << 2;
        chan->m_angles.vz = z << 2;
        if (chan->m_flags & AnimChannel::FLAG_OFFSET) {
          chan->m_unused40[0] = 0;
          chan->m_unused40[1] = 0;
          chan->m_unused40[2] = 0;
          chan->m_offsetVel.vx = 0;
          chan->m_offsetVel.vy = 0;
          chan->m_offsetVel.vz = 0;
        }
        nextId = *channelIds++;
      }
      chan++;
      i++;
    } while (--count);
  }
}

/* The channels listed set from the tables: their angles, and their
 * positions eased towards the 8-byte entries where both the channel's
 * FLAG_OFFSET and the pose's FLAG_EASE_POSITION are set. */
void Anim::EasePoseListed(Pose *pose, int enabled, int *channelIds) {
  if (enabled) {
    PosePosition zeroPosition;
    PoseAngles zeroAngles;
    int i, nextId, count;
    AnimChannel *chan;
    PoseAngles *angleSrc;
    PosePosition *positionSrc;
    s8 *poseFlags;
    s8 *angleIds;
    s8 *positionIds;
    s8 direct;

    chan = m_chans;
    zeroPosition.Zero();
    zeroAngles.m_x = 0;
    zeroAngles.m_y = 0;
    zeroAngles.m_z = 0;
    i = 0;
    nextId = *channelIds++;
    angleSrc = pose->m_angles;
    positionSrc = pose->m_positions;
    poseFlags = pose->m_flags;
    angleIds = pose->m_angleIds;
    positionIds = pose->m_posIds;
    direct = pose->m_direct;
    count = (s8)m_count;
    do {
      PoseAngles *angles;
      PosePosition *position;

      if (direct) {
        angles = angleSrc++;
      } else {
        angles = &zeroAngles;
        if (angleIds && *angleIds == i) {
          angles = angleSrc++;
          angleIds++;
        }
      }
      if (direct) {
        position = positionSrc++;
      } else {
        position = &zeroPosition;
        if (positionIds && *positionIds == i) {
          position = positionSrc++;
          positionIds++;
        }
      }
      if (nextId == i) {
        PoseAngles packed;
        int x, y, z;

        int flags = *poseFlags;

        if ((chan->m_flags & AnimChannel::FLAG_OFFSET) &&
            (flags & Pose::FLAG_EASE_POSITION)) {
          ((AnimChannel *)chan)
              ->EaseOffset(position->vx, position->vy, position->vz);
        }
        packed = *angles;
        y = packed.m_y;
        z = packed.m_z;
        x = packed.m_x;
        chan->m_angles.vx = x << 2;
        chan->m_angles.vy = y << 2;
        chan->m_angles.vz = z << 2;
        nextId = *channelIds++;
      }
      poseFlags++;
      chan++;
      i++;
    } while (--count);
  }
}

void Anim::SetModel(AnimModel *model) {
  int count = model->m_partCount;
  AnimPart **parts = model->m_parts;
  Matrix *nextMat = m_mats;
  AnimChannel *chan = m_chans;

  m_model = model;
  if (count) {
    do {
      AnimPart *part = *parts;
      u32 matAddress = part->m_matrix;

      chan->m_part = part;
      if ((matAddress >> 16) == 0x1F80) {
        chan->m_mat = (Matrix *)matAddress;
      } else if (matAddress) {
        chan->m_mat = nextMat;
        nextMat++;
      }
      chan++;
      parts++;
    } while (--count);
  }
  LinkParents();
  m_draw = gAnimDrawByKind[m_model->m_kind];
}

// The rotation: the light matrix times m, column by column (each variable
// reused as the original's registers are); its words read through m each
// time, since a local copy of the pointer costs DrawKind1Lit a register move
static inline void LightRotation(const Matrix *m) {
  int a, b, c, d, e, f;

  a = m->Words()[0];
  b = m->Words()[1];
  c = m->Words()[3];
  GTE_MTC2(a, 9);
  GTE_MTC2(b >> 16, 10);
  GTE_MTC2(c, 11);
  a = (u32)a >> 16;
  c = (u32)c >> 16;
  GTE_MVMVA_B(1, 1, 3, 3, 0);
  d = m->Words()[2];
  GTE_MTC2(c, 1);
  a |= d << 16;
  GTE_MTC2(a, 0);
  GTE_MFC2(a, 9);
  GTE_MFC2(c, 10);
  GTE_MFC2(e, 11);
  GTE_MVMVA_B(1, 1, 0, 3, 0);
  d = (b & 0xFFFF) | (d & 0xFFFF0000);
  GTE_MTC2(d, 2);
  GTE_LWC2(3, 16, m);
  GTE_MFC2(b, 9);
  GTE_MFC2(d, 10);
  GTE_MFC2(f, 11);
  GTE_MVMVA_B(1, 1, 1, 3, 0);
  GTE_CTC2((a & 0xFFFF) | (b << 16), 0);
  GTE_CTC2((e & 0xFFFF) | (f << 16), 3);
  GTE_MFC2(a, 9);
  GTE_MFC2(b, 10);
  GTE_CTC2((a & 0xFFFF) | (c << 16), 1);
  GTE_MFC2(a, 11);
  GTE_CTC2((d & 0xFFFF) | (b << 16), 2);
  GTE_CTC2(a, 4);
}

// The translation: v by the light matrix plus the background colour, in two
// halves of 15 bits (the high one unscaled and shifted back by 3)
static inline void LightTranslation(Vector3 *v) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;
  int xh, yh, zh;

  SPLIT_HALVES(x, xh);
  SPLIT_HALVES(y, yh);
  SPLIT_HALVES(z, zh);
  GTE_MTC2(xh, 9);
  GTE_MTC2(yh, 10);
  GTE_MTC2(zh, 11);
  GTE_MVMVA(0, 1, 3, 3, 0);
  GTE_MTC2((x & 0xFFFF) | (y << 16), 0);
  GTE_MTC2(z, 1);
  GTE_MFC2(xh, 25);
  GTE_MFC2(yh, 26);
  GTE_MFC2(zh, 27);
  GTE_MVMVA_B(1, 1, 0, 1, 0);
  xh <<= 3;
  yh <<= 3;
  zh <<= 3;
  GTE_MFC2(x, 25);
  GTE_MFC2(y, 26);
  GTE_MFC2(z, 27);
  x += xh;
  y += yh;
  z += zh;
  GTE_CTC2(x, 5);
  GTE_CTC2(y, 6);
  GTE_CTC2(z, 7);
}

/* gAnimDrawByKind[0]: a kind 0 model drawn in its flat colour (chunk_63's
 * Anim::DrawKind1 and Anim::DrawKind1Lit draw kind 1, flat and lit; chunk_38
 * calls Anim::DrawKind1 DrawShadow, picked when its m_304 is set, but nothing
 * in the drawing itself says shadow): the Z scale factors from
 * the model's size and depth, an ordering table of its own linked into the
 * main one, then each channel's faces projected three points at a time with
 * the light matrix times the channel's matrix (the points its other faces
 * share kept in the model's projected points as the flags ask), then its
 * remaining points projected there, and last the model's own faces from
 * those. */
// Group X2: a declared Anim *const (251 -> 249 aligned).
// Group D71c: remaining reused for the faces, drawn's two dos, the GTE reads
// and writes at the top in plain order (249 -> 170 aligned); the clamps on a
// copy of depth and the second point loop's point++ dropped (160). Group D71d:
// the first channel's address early (firstChan), the scale shifted in unitScale
// and copied, the second flag reads in a variable of their own, the model
// faces' depth summed into faceBias, and faceCount pinned (160 -> 136 aligned).
// Group D80: the bias negated into a variable set once, the shift read into
// shift, the first matrix read before the ctc2s, lensZsf3 and size pinned (136
// -> 107). Group D80b: the shift a local shifting unitScale (pinned $a1), flags
// an int (107 -> 104). Group D80c: table = &ownOt before a barrier with
// lensDepth pinned, firstChan as an integer sum (104 -> 102). Group D89:
// lensDepth, lensZsf3 and unitScale unpinned, a barrier after lensDepth's ctc2
// and two KEEP_LIVE(firstMat)s (102 -> 100; the 0x200 in the original's place).
// Group D91: rtpt after one nop with the flags read after it (faceFlags kept
// live), one face pointer for both face loops, the triangle arm's prim copy and
// loads, the bias and second flag per arm (100 -> 76 aligned). Group D93:
// winding, prim and depth per arm, the depth read into a block-local rawDepth,
// the quad arm's words loaded before their stores with its last swc2 after
// them, faceFlags kept live twice (76 -> 47 aligned; the channel face loop is
// the original's). Group D97: point stepped again, the point counts in
// faceCount, the model face loop as the channel one, its constants' stores
// plain, the uv words in slot and depth kept live past the sums (47 aligned ->
// matching).
void Anim::DrawKind0(Matrix *view) {
  int savedZsf3, savedZsf4;
  AnimChannel *chans;
  s8 *order;
  u_long *ot;
  u32 colorWord;
  int clutAdd;
  int remaining;
  AnimModel *model;
  u8 *points;
  u8 *projected;
  int scale, farScale, bias, rootZ, rootOtz, depthSlot, radius, zScale,
      zScaleMax, nearest;
  // D89: lensDepth, lensZsf3 and unitScale are no longer pinned (D80, D80b,
  // D80c pinned them to $v1, $a1 and $a1): the pins on $a1 were more sets of
  // $a1, which cost ClearOTagR's 0x200 the scheduler's boost (it went first in
  // its block). Local alloc now gives them the original's registers itself: see
  // the barrier after GTE_CTC2(lensDepth, 30) and the KEEP_LIVEs on firstMat
  // below
  int lensDepth;
  int lensZsf3;
  // D91: one face pointer for the channels' faces and the model's, as the
  // original's (one pseudo with a long life, so it is allocated after the
  // loop's temporaries and takes $t0 for both; one per loop took $v1)
  AnimFace *face;
  // D80: pinned. Global alloc ranks scale (3 references) over size (2), the
  // two swapped in $t1/$t2 (113 -> 107)
  register int size asm("$9");
  // D80b: the original shifts the 0x1000 in $a1 by the shift loaded into $v0,
  // right after the load
  int unitScale;
  CameraLens *lens;
  AnimOt ownOt;
  AnimOt *table;
  u_long *otEntry;
  u_long *packet;
  int drawn;
  int otLength;
  AnimChannel *firstChan;
  Matrix *firstMat;
  int negBias;
  int otBase; // the division's constant, then the packet table (as
              // Anim::DrawKind1)

  GTE_CFC2(savedZsf3, 29);
  GTE_CFC2(savedZsf4, 30);
  GTE_CTC2(0, 27);
  GTE_CTC2(0, 28);
  if (!view) {
    view = &gCamera->m_viewRot;
  }
  GTE_SET_LIGHT_M(view);
  GTE_CTC2(view->t[0], 13);
  GTE_CTC2(view->t[1], 14);
  GTE_CTC2(view->t[2], 15);
  model = m_model;
  remaining = (s8)m_count;
  order = model->m_order;
  // D80b: the shift a local of its own ($v0), shifting unitScale, set to 0x1000
  // first
  // ($a1): the original's sllv right after the load (D80 read the shift
  // into $a2 and shifted after the channel's address)
  {
    int shift = model->m_shift;

    unitScale = ONE;
    unitScale <<= shift;
  }
  chans = m_chans;
  // D71d: the first channel's address early, as the original's $a3 (its
  // instruction count with it, 791)
  // D80c: as an integer sum, the scaled index first: the original's `addu $a3,
  // $a3, $s7` (&chans[*order] adds the other way round, 103 -> 102)
  firstChan = (AnimChannel *)((*order << 7) + (u32)chans);
  // D71d: unitScale copied into scale just before farScale, as the original's
  // `addu $t2, $a1, $zero` D80: the negated bias in a variable set once, so
  // sched1 sinks its load below the channels' (negBias's neg is raised): reload
  // then hands its spill registers out in the original's rotation (0x1199 $s7,
  // 12 $t9)
  negBias = -m_depthBias;
  points = (u8 *)model->m_points;
  projected = (u8 *)model->m_projected;
  size = MULSHIFT(model->m_size, FIXED(1.1), 12);
  lens = gCamera->m_lens;
  scale = unitScale;
  farScale = (scale >> 8) * lens->m_curFar;
  // The lens product, its quotients and the packet table as Anim::DrawKind1's
  lensDepth = lens->m_otLength << 16;
  lensZsf3 = lensDepth / (farScale * 3);
  // D80c: a workaround. table's addiu right after lensZsf3's quotient, the bias
  // after it, as the original's: sched1 moves neither across the barrier (104
  // -> 103, with lensDepth pinned then; still needed unpinned, 100 -> 123
  // without it)
  table = &ownOt;
  bias = negBias - 16;
  DELAY_SLOT_BARRIER();
  lensDepth = lensDepth / (farScale * 4);
  // D80: the first channel's matrix read before the ctc2s, as the
  // original's `lw $a0, 0x10($a3)` (no nop before its first lw)
  firstMat = (Matrix *)firstChan->m_mat;
  // D89: a workaround. Local alloc ranked lensZsf3's quantity (lensZsf3,
  // farScale * 3 and farScale << 1 tied: 7 references over 18 insns) over
  // firstMat (2 over 6), so lensZsf3 took $a0 and firstMat $a1, and unitScale
  // and lens moved with them. Two more reads of firstMat (no instruction) rank
  // it first: firstMat takes $a0, lensZsf3 $a1, lens $a2 and unitScale $a1, as
  // the original's, with nothing pinned (120 -> 100 aligned)
  KEEP_LIVE(firstMat);
  KEEP_LIVE(firstMat);
  GTE_CTC2(lensZsf3, 29);
  GTE_CTC2(lensDepth, 30);
  // D89: a workaround. With sched2 on, local alloc first tries a quantity
  // over a life stretched by an insn either way: lensDepth's then reached
  // GTE_SET_RT_V's clobber of $v1 and it took $a0. The barrier (an insn, no
  // instruction) keeps the clobber out of the stretch, and lensDepth takes the
  // original's $v1 unpinned (139 -> 120 aligned, lensZsf3 and unitScale
  // unpinned too)
  DELAY_SLOT_BARRIER();
  GTE_SET_RT_V(firstMat);
  GTE_MTC2(0, 0);
  GTE_MTC2(0, 1);
  gte_rtps();
  GTE_MFC2(rootZ, 19);
  GTE_MTC2(rootZ, 17);
  GTE_MTC2(rootZ, 18);
  GTE_CMD("avsz3");
  GTE_MFC2(rootOtz, 7);
  depthSlot = rootOtz + bias;
  depthSlot =
      depthSlot < -0xBF ? -0xBF : (depthSlot > 0x7FA ? 0x7FA : depthSlot);
  radius = MULSHIFT(size, scale, 24);
  otBase = 0x100000;
  zScale = otBase / (radius * 2);
  zScaleMax = 0x7FFF000 / (rootZ + radius);
  if (zScale < zScaleMax) {
    zScaleMax = zScale;
  }
  zScale = zScaleMax;
  {
    int zsf3 = zScale / 3;
    int zsf4 = zScale / 4;

    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
  }
  nearest = ((rootZ - radius) * zScale) >> 12;
  table->m_unused08 = 0x100;
  table->m_unused0C = 0x80;
  otBase = (int)gPacketNext;
  table->m_ot = (u_long *)otBase;
  gPacketNext = (u8 *)((u_long *)otBase + AnimOt::LENGTH);
  ClearOTagR((u_long *)otBase, AnimOt::LENGTH);
  otEntry = gOt + depthSlot;
  *table->m_ot = *otEntry;
  *otEntry = (u_long)(table->m_ot + AnimOt::LENGTH - 1) & 0xFFFFFF;
  packet = (u_long *)gPacketNext;
  table->m_nearest = nearest - 0x80;
  table->m_otUsed = table->m_ot;
  clutAdd = m_clutAdd << 24;
  otLength = gOtBuffer->m_len;
  ot = ownOt.m_otUsed;
  colorWord = m_color;
  drawn = 0;
  if (remaining) {
    do {
      AnimChannel *chan = &chans[*order++];
      // D80b: an int, so the mask test is the original's `and $v0, $a0, $v1`
      int flags = chan->m_flags;
      int faceCount;
      u32 points01, points23;

      if (flags &
          (AnimChannel::FLAG_NO_POSITION | AnimChannel::FLAG_FROM_PARENT)) {
        continue;
      }
      if ((flags & m_mask) != m_mask) {
        continue;
      }
      LightRotation(chan->m_mat);
      LightTranslation(chan->m_mat->Trans());
      face = chan->m_part->m_faces;
      faceCount = chan->m_part->m_faceCount;
      points01 = face->m_p01;
      points23 = face->m_p23;
      for (; faceCount != 0; face++, faceCount--) {
        u32 point0 = points01 & 0xFFFF;
        u32 point1 = points01 >> 16;
        u32 point2 = points23 & 0xFFFF;
        u32 point3;
        int faceFlags;
        int gteFlag;

        GTE_LWC2(0, 0, points + point0);
        GTE_LWC2(1, 4, points + point0);
        GTE_LWC2(2, 0, points + point1);
        GTE_LWC2(3, 4, points + point1);
        GTE_LWC2(4, 0, points + point2);
        GTE_LWC2(5, 4, points + point2);
        point3 = points23 >> 16;
        // D91: rtpt after one nop, and the flags read after it between the
        // next face's two words, as the original's
        GTE_RTPT_1();
        points01 = face[1].m_p01;
        faceFlags = face->m_flags;
        points23 = face[1].m_p23;
        if (faceFlags & AnimFace::FLAG_KEEP_POINT0) {
          GTE_SWC2(12, 0, projected + point0);
          GTE_SWC2(17, 4, projected + point0);
        }
        if (faceFlags & AnimFace::FLAG_KEEP_POINT1) {
          GTE_SWC2(13, 0, projected + point1);
          GTE_SWC2(18, 4, projected + point1);
        }
        if (faceFlags & AnimFace::FLAG_KEEP_POINT2) {
          GTE_SWC2(14, 0, projected + point2);
          GTE_SWC2(19, 4, projected + point2);
        }
        GTE_CFC2(gteFlag, 31);
        if (point3 == AnimFace::NO_POINT) {
          // D91: the bias and the second flag a pair per arm: block-local, the
          // flag tried over the add before it takes the original's $v1
          int faceBias, depthFlag;
          // D93: winding, prim and depth per arm, as the original's (this arm's
          // winding block-local in $v0, prim $v1, depth $a1; the quad arm's
          // winding $t0, prim $a0, depth $a0). The depth read into a
          // block-local rawDepth and depth set from it: local alloc gives
          // rawDepth the dead flag's $a1 (its life stretched over uv2's $a0),
          // and depth takes it as its preference
          int winding, depth, rawDepth;
          u_long *prim;

          // FLAG bits 15-17 and 25-30: MAC0 or MAC1-3 overflowed, or the divide
          if (gteFlag & 0x7E038000) {
            continue;
          }
          gte_nclip_b();
          // D91: prim copied before the mfc2, as the original's (in the
          // lw's delay, not the branch's)
          packet[1] = colorWord | GPU_POLY_FT3 << GPU_CODE_SHIFT;
          prim = packet;
          GTE_MFC2(winding, 24);
          if (winding <= 0) {
            continue;
          }
          GTE_SWC2(12, 8, prim);
          GTE_SWC2(13, 16, prim);
          GTE_SWC2(14, 24, prim);
          packet[0] = 7 << GPU_TAG_LEN_SHIFT;
          gte_avsz3_b();
          // D91: the three words loaded before the stores, and the depth's
          // bias after its mfc2, as the model's faces below
          {
            int uvClut = face->m_uv0Clut;
            int uvPage = face->m_uv1Page;
            u16 uv2 = face->m_uv23;

            uvClut += clutAdd;
            packet[3] = uvClut;
            packet[5] = uvPage;
            ((u16 *)packet)[14] = uv2;
          }
          GTE_MFC2(rawDepth, 7);
          faceBias = (faceFlags << 19) & 0xC0000000;
          faceBias >>= 27;
          depth = rawDepth + faceBias;
          // D71d: the second flag read in a variable of its own (the
          // original's $v1, flag stays $a1), here and in the quad arm
          GTE_CFC2(depthFlag, 31);
          // FLAG bits 1 and 4 (meaning not pinned down)
          if (!(depthFlag & 0x12)) {
            depth -= ownOt.m_nearest;
            if (!(depth & AnimOt::LENGTH)) {
              // D71c: the clamp on a copy of depth (the original's copy in the
              // branch's delay slot), here and in the three other clamps
              int slot = depth;

              if (slot >= otLength - 5) {
                slot = otLength - 6;
              }
              ADD_PRIM(ot + slot, packet);
              packet += 8;
            }
          }
        } else {
          int quadFlag;
          int faceBias, depthFlag;
          int winding, depth, rawDepth;
          u_long *prim;

          gte_nclip_b();
          packet[1] = colorWord | GPU_POLY_FT4 << GPU_CODE_SHIFT;
          prim = packet;
          GTE_MFC2(winding, 24);
          if (winding <= 0 && !(faceFlags & AnimFace::FLAG_KEEP_POINT3)) {
            continue;
          }
          GTE_SWC2(12, 8, prim);
          GTE_SWC2(13, 16, prim);
          GTE_SWC2(14, 32, prim);
          GTE_LWC2(0, 0, points + point3);
          GTE_LWC2(1, 4, points + point3);
          gte_rtps();
          packet[0] = 9 << GPU_TAG_LEN_SHIFT;
          // D93: the two words loaded before their stores and the last
          // swc2 after them, as the original's: prim then lives over the
          // second word's $v1 and takes $a0, and flag the original's $a1
          {
            int uvClut = face->m_uv0Clut;
            int uvPage = face->m_uv1Page;

            uvClut += clutAdd;
            packet[3] = uvClut;
            packet[5] = uvPage;
          }
          GTE_SWC2(14, 24, prim);
          if (faceFlags & AnimFace::FLAG_KEEP_POINT3) {
            GTE_SWC2(14, 0, projected + point3);
            GTE_SWC2(19, 4, projected + point3);
          }
          GTE_CFC2(quadFlag, 31);
          gteFlag |= quadFlag;
          if (gteFlag & 0x7E038000) {
            continue;
          }
          if (winding <= 0) {
            continue;
          }
          gte_avsz4_b();
          {
            u32 uv = face->m_uv23;

            ((u16 *)packet)[18] = uv;
            ((u16 *)packet)[14] = uv >> 16;
          }
          GTE_MFC2(rawDepth, 7);
          faceBias = (faceFlags << 19) & 0xC0000000;
          faceBias >>= 27;
          depth = rawDepth + faceBias;
          GTE_CFC2(depthFlag, 31);
          if (!(depthFlag & 0x12)) {
            depth -= ownOt.m_nearest;
            if (!(depth & AnimOt::LENGTH)) {
              int slot = depth;

              if (slot >= otLength - 5) {
                slot = otLength - 6;
              }
              ADD_PRIM(ot + slot, packet);
              packet += 10;
            }
          }
        }
        // A workaround (D71c; docs/decomp.md, "Loop-note workarounds"): the
        // do-while (0)'s loop depth raises drawn's weighted references (12 to
        // 16) over the channel pointer's, so drawn takes $t8 and the pointer is
        // spilled (0x50)
        do {
          drawn++;
        } while (0);
      }
      {
        // D97: the point counts in faceCount, as the original's $t4
        // (faceCount's faces, then the n byte and n >> 8). Its references then
        // rank it over the face loop's address givs, which D71d's four
        // KEEP_LIVE(faceCount) did before
        faceCount = chan->m_part->m_pointCounts;

        if (faceCount) {
          int triples = faceCount & 0xFF;
          GtePoint *point;
          u8 *dest;
          int xyWord0, zWord0;

          faceCount >>= 8;
          point = (GtePoint *)points + chan->m_part->m_firstProj;
          dest = projected + chan->m_part->m_firstProj * 8;
          xyWord0 = point->m_x;
          zWord0 = point->m_z;

          if (triples) {
            int xyWord1 = point[1].m_x;
            int zWord1 = point[1].m_z;

            do {
              GTE_MTC2(xyWord0, 0);
              GTE_MTC2(zWord0, 1);
              GTE_MTC2(xyWord1, 2);
              GTE_MTC2(zWord1, 3);
              GTE_LWC2(4, 16, point);
              GTE_LWC2(5, 20, point);
              gte_rtpt();
              point += 3;
              triples--;
              xyWord0 = point[0].m_x;
              zWord0 = point[0].m_z;
              xyWord1 = point[1].m_x;
              // D97: a workaround. The four words' priorities raised in
              // the original's order (zWord1 $a0, xyWord1 $a1, zWord0 $a2) over
              // the point + 8 giv's, which takes $a3 (each one dropped: 18-21)
              KEEP_LIVE(xyWord1);
              KEEP_LIVE(xyWord1);
              KEEP_LIVE(zWord0);
              // A workaround too (docs/decomp.md, "Loop-note workarounds"):
              // zWord1's load in a do-while (0), for its priority
              do {
                zWord1 = point[1].m_z;
              } while (0);
              KEEP_LIVE(zWord1);
              GTE_SWC2(12, 0, dest);
              GTE_SWC2(17, 4, dest);
              GTE_SWC2(13, 8, dest);
              GTE_SWC2(18, 12, dest);
              GTE_SWC2(14, 16, dest);
              GTE_SWC2(19, 20, dest);
              dest += 0x18;
            } while (triples);
          }
          while (faceCount) {
            GTE_MTC2(xyWord0, 0);
            GTE_MTC2(zWord0, 1);
            gte_rtps();
            // D97: point stepped (D71c had dropped it): the original's 791
            // instructions
            point++;
            faceCount--;
            xyWord0 = point->m_x;
            zWord0 = point->m_z;
            GTE_SWC2(14, 0, dest);
            GTE_SWC2(19, 4, dest);
            dest += 8;
          }
        }
      }
    } while (--remaining);
  }
  {
    AnimModel *ownModel = m_model;

    // D71c: the channel count reused for the faces, as the original's $s4
    remaining = ownModel->m_faceCount;
    face = ownModel->m_faces;
    for (; remaining != 0; face++, remaining--) {
      u32 points01 = face->m_p01;
      u32 points23 = face->m_p23;
      u32 point0 = points01 & 0xFFFF;
      u32 point1 = points01 >> 16;
      u32 point2 = points23 & 0xFFFF;
      u32 point3 = points23 >> 16;

      GTE_LWC2(12, 0, projected + point0);
      GTE_LWC2(17, 4, projected + point0);
      GTE_LWC2(13, 0, projected + point1);
      GTE_LWC2(18, 4, projected + point1);
      GTE_LWC2(14, 0, projected + point2);
      GTE_LWC2(19, 4, projected + point2);
      // D97: the indices first and winding, depth, faceBias, prim per arm, as
      // the channel faces
      if (point3 == AnimFace::NO_POINT) {
        int winding, depth, faceBias, slot;
        u_long *prim;

        gte_nclip_b();
        packet[1] = colorWord | GPU_POLY_FT3 << GPU_CODE_SHIFT;
        prim = packet;
        GTE_MFC2(winding, 24);
        if (winding <= 0) {
          continue;
        }
        GTE_SWC2(12, 8, prim);
        GTE_SWC2(13, 16, prim);
        GTE_SWC2(14, 24, prim);
        // D97: the constants' stores plain (no do): their weighted references
        // rank the hoisted 0xC0000000, colorWord | 0x2C000000, colorWord |
        // 0x24000000, 0x09000000 and 0x07000000 in the original's $t5-$t7, $s0,
        // $s1
        packet[0] = 7 << GPU_TAG_LEN_SHIFT;
        gte_avsz3_b();
        {
          int uvClut = face->m_uv0Clut;
          int uvPage = face->m_uv1Page;
          u16 uv2 = face->m_uv23;

          uvClut += clutAdd;
          packet[3] = uvClut;
          packet[5] = uvPage;
          ((u16 *)packet)[14] = uv2;
        }
        faceBias = face->m_flags;
        GTE_MFC2(depth, 7);
        faceBias = (faceBias << 19) & 0xC0000000;
        faceBias >>= 27;
        // D71d: the sum in faceBias, as the original's ($v0, depth stays $a1)
        faceBias = depth + faceBias - ownOt.m_nearest;
        // D97: a workaround. depth kept live past the sum, so local alloc
        // doesn't tie the sum's temporary to depth: depth then takes the
        // original's $a1 and the sum $v0 (10 aligned without, here and in the
        // quad arm)
        KEEP_LIVE(depth);
        if (!(faceBias & AnimOt::LENGTH)) {
          slot = faceBias;
          if (slot >= otLength - 5) {
            slot = otLength - 6;
          }
          ADD_PRIM(ot + slot, packet);
          packet += 8;
        }
      } else {
        int winding, depth, faceBias, slot;
        u_long *prim;
        u8 *proj3;

        gte_nclip_b();
        prim = packet;
        GTE_SWC2(12, 8, prim);
        GTE_SWC2(13, 16, prim);
        GTE_SWC2(14, 32, prim);
        GTE_MFC2(winding, 24);
        proj3 = projected + point3;
        GTE_LWC2(14, 0, proj3);
        GTE_CMD("nclip");
        packet[1] = colorWord | GPU_POLY_FT4 << GPU_CODE_SHIFT;
        if (winding <= 0) {
          int quadWinding;

          GTE_MFC2(quadWinding, 24);
          if (quadWinding >= 0) {
            continue;
          }
        }
        GTE_LWC2(16, 4, proj3);
        packet[0] = 9 << GPU_TAG_LEN_SHIFT;
        {
          int uvClut = face->m_uv0Clut;
          int uvPage = face->m_uv1Page;

          uvClut += clutAdd;
          packet[3] = uvClut;
          packet[5] = uvPage;
        }
        GTE_SWC2(14, 24, prim);
        gte_avsz4_b();
        // D97: the uv words read into slot and shifted in place: as the global
        // slot it takes the original's $v1 (a block-local took $v0)
        slot = face->m_uv23;
        ((u16 *)packet)[18] = slot;
        slot = (u32)slot >> 16;
        ((u16 *)packet)[14] = slot;
        faceBias = face->m_flags;
        GTE_MFC2(depth, 7);
        faceBias = (faceBias << 19) & 0xC0000000;
        faceBias >>= 27;
        faceBias = depth + faceBias - ownOt.m_nearest;
        KEEP_LIVE(depth);
        if (!(faceBias & AnimOt::LENGTH)) {
          slot = faceBias;
          if (slot >= otLength - 5) {
            slot = otLength - 6;
          }
          ADD_PRIM(ot + slot, packet);
          packet += 10;
        }
      }
      // A workaround (D71c): see the channel loop's drawn++
      do {
        drawn++;
      } while (0);
    }
  }
  gPacketNext = (u8 *)packet;
  m_drawn = drawn;
  GTE_CTC2(savedZsf3, 29);
  GTE_CTC2(savedZsf4, 30);
}

/* How each kind of model is drawn, this file's .data (0x800C8D34) */
AnimDraw gAnimDrawByKind[2] = {&Anim::DrawKind0, &Anim::DrawKind1};

/* The game's code built with GCC 2.91.66: an animation's bounds
 * (docs/matching/issue-64-langimg-chunk63.md). */

// Five depths in the scratchpad's table, from a matrix's last row
static inline void DepthSteps(s8 *t, int x) {
  t[0] = x * 2;
  t[1] = x;
  t[2] = 0;
  t[3] = -x;
  t[4] = -x * 2;
}

/* gAnimDrawByKind[1]: a kind 1 model in its flat colour (chunk_38's
 * DrawShadow): the channels' faces and the model's grouped faces
 * projected with the light matrix times each channel's matrix as the
 * rotation, into an ordering table of their own linked into the main one at
 * the model's depth.
 *
 * Group D101 (docs/matching/issue-64-langimg-chunk63.md): the top block has
 * no do { } while (0)s; three of its loads go through plain pointers instead
 * of the struct's fields, so sched1 and sched2 order them as the original. */
void Anim::DrawKind1(Matrix *view) {
  SVector *points;
  int savedZsf3, savedZsf4;
  AnimChannel *chans;
  int groupCount;
  int lastGroup;
  u_long *ot;
  int clutAdd;
  AnimModel *model;
  s8 *order;
  AnimFaceGroup *group;
  AnimScratch *spad;
  int step;
  // zScaleMax: the clamped quotient; zScale: the quotient's copy (set in two
  // blocks, so a global pseudo)
  int zScaleMax, unitScale, scale, size, farScale, lensZsf3, bias, rootZ,
      rootOtz, depthSlot, radius, zScale, nearest, lensDepth;
  // The model's shift and the channel count in variables of their own, set
  // once: the count's load is then a birth, sunk by sched1 to just above
  // step = chanCount + lastGroup, after groupCount's (and so after groupCount's
  // spill store, as the original's lb)
  int shift;
  int chanCount;
  CameraLens *lens;
  AnimOt ownOt;
  AnimOt *table;
  u_long *otEntry;
  u_long *packet;
  int drawn;
  // The division's constant, then the packet table: set twice, so sched1
  // keeps gPacketNext's load above the table's stores (a value set once is
  // sunk to its first use), and dead across the call
  int otBase;
  int faceCount;
  // The negated bias set once, the bias computed from it after table's address
  // (Anim::DrawKind1Lit's form): table's addiu then comes before the bias's
  int negBias;
  AnimFace *face;

  GTE_CFC2(savedZsf3, 29);
  GTE_CFC2(savedZsf4, 30);
  GTE_CTC2(0, 27);
  GTE_CTC2(0, 28);
  if (!view) {
    view = &gCamera->m_viewRot;
  }
  GTE_SET_LIGHT_M(view);
  GTE_CTC2(view->t[0], 13);
  GTE_CTC2(view->t[1], 14);
  GTE_CTC2(view->t[2], 15);
  model = m_model;
  // The face codes are the scratchpad's fields: as scalar stores at a fixed
  // address no field load could alias them, and sched1 sank chans and points
  chans = m_chans;
  order = model->m_order;
  group = model->m_groups;
  groupCount = model->m_groupCount;
  chanCount = m_count;
  shift = model->m_shift;
  points = model->m_points;
  spad = (AnimScratch *)0x1F800000;
  lastGroup = groupCount - 1;
  step = chanCount + lastGroup;
  spad->m_triCode = m_color | GPU_POLY_FT3 << GPU_CODE_SHIFT;
  // The scale computed here and copied into its own variable where it's
  // first used (the original's addu $t2/$t1 there): CSE keeps the copy as
  // scale lives past the depth clamp's branches.
  unitScale = ONE << shift;
  spad->m_quadCode = m_color | GPU_POLY_FT4 << GPU_CODE_SHIFT;
  negBias = -m_depthBias;
  // size is the face loop's packet size too (one variable, the original's
  // $t0 in both): the loop's references give it the priority to take $t0
  // before view does
  size = MULSHIFT(model->m_size, FIXED(1.1), 12);
  lens = gCamera->m_lens;
  scale = unitScale;
  farScale = (scale >> 8) * lens->m_curFar;
  // The lens product in a variable of its own, the second quotient back
  // in it (local alloc ties them: the original's $v1), the first in lensZsf3
  lensDepth = lens->m_otLength << 16;
  // A workaround (Anim::DrawKind1Lit's, group D62): table set before the
  // quotients and kept live past the ctc2s by an empty asm (no
  // instruction). Its addiu is then before the bias's, as the original's
  // (without the asm, 21 aligned)
  table = &ownOt;
  lensZsf3 = lensDepth / (farScale * 3);
  bias = negBias - 12;
  lensDepth = lensDepth / (farScale * 4);
  GTE_CTC2(lensZsf3, 29);
  GTE_CTC2(lensDepth, 30);
  KEEP_LIVE_G(table);
  GTE_SET_RT_V(view);
  GTE_MTC2(0, 0);
  GTE_MTC2(0, 1);
  gte_rtps();
  GTE_MFC2(rootZ, 19);
  GTE_MTC2(rootZ, 17);
  GTE_MTC2(rootZ, 18);
  GTE_CMD("avsz3");
  GTE_MFC2(rootOtz, 7);
  depthSlot = rootOtz + bias;
  depthSlot =
      depthSlot < -0xBF ? -0xBF : (depthSlot > 0x7FA ? 0x7FA : depthSlot);
  radius = MULSHIFT(size, scale, 24);
  otBase = 0x100000;
  zScale = otBase / (radius * 2);
  zScaleMax = 0x7FFF000 / (rootZ + radius);
  if (zScale < zScaleMax) {
    zScaleMax = zScale;
  }
  zScale = zScaleMax;
  {
    int zsf3 = zScale / 3;
    int zsf4 = zScale / 4;

    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
  }
  nearest = ((rootZ - radius) * zScale) >> 12;
  table->m_unused08 = 0x100;
  table->m_unused0C = 0x80;
  otBase = (int)gPacketNext;
  table->m_ot = (u_long *)otBase;
  gPacketNext = (u8 *)((u_long *)otBase + AnimOt::LENGTH);
  ClearOTagR((u_long *)otBase, AnimOt::LENGTH);
  otEntry = gOt + depthSlot;
  *table->m_ot = *otEntry;
  *otEntry = (u_long)(table->m_ot + AnimOt::LENGTH - 1) & 0xFFFFFF;
  drawn = 0;
  packet = (u_long *)gPacketNext;
  table->m_nearest = nearest - 0x80;
  table->m_otUsed = table->m_ot;
  ot = ownOt.m_otUsed;
  clutAdd = m_clutAdd << 24;
  if (step != 0) {
    int firstGroup = lastGroup;

    do {
      faceCount = 0;
      if (step >= groupCount) {
        AnimChannel *chan = &chans[*order++];
        int flags = chan->m_flags;
        Matrix *chanMat;
        int triples;

        if (flags &
            (AnimChannel::FLAG_NO_POSITION | AnimChannel::FLAG_FROM_PARENT)) {
          goto faces;
        }
        if ((flags & m_mask) != m_mask) {
          goto faces;
        }
        chanMat = chan->m_mat;
        LightRotation(chanMat);
        LightTranslation(chanMat->Trans());
        GTE_CFC2(flags, 3);
        flags = (flags << 16) >> 23;
        DepthSteps((s8 *)0x1F8003D0, flags);
        GTE_CFC2(flags, 4);
        flags >>= 7;
        DepthSteps((s8 *)0x1F8003D5, flags);
        {
          AnimPart *part = chan->m_part;

          triples = part->m_pointTriples;
          if (triples) {
            SVector *point = points + part->m_firstPoint;
            int *prim = (int *)(0x1F800000 + part->m_firstProj);
            // xyWord1 declared before zWord0: their priorities tie,
            // and the lower pseudo gets the earlier register
            int xyWord0, xyWord1, zWord0, zWord1;

            GTE_LWC2(0, 0, point);
            GTE_LWC2(1, 4, point);
            GTE_LWC2(2, 8, point);
            GTE_LWC2(3, 12, point);
            goto start;
            do {
              GTE_MTC2(xyWord0, 0);
              GTE_MTC2(zWord0, 1);
              GTE_MTC2(xyWord1, 2);
              GTE_MTC2(zWord1, 3);
            start:
              GTE_LWC2(4, 16, point);
              GTE_LWC2(5, 20, point);
              point += 3;
              triples--;
              gte_rtpt_b();
              xyWord0 = *(int *)&point[0];
              zWord0 = point[0].vz;
              xyWord1 = *(int *)&point[1];
              zWord1 = point[1].vz;
              {
                int gteFlag;

                GTE_CFC2(gteFlag, 31);
              }
              GTE_SWC2(12, 0, prim);
              GTE_SWC2(17, 4, prim);
              GTE_SWC2(13, 8, prim);
              GTE_SWC2(18, 12, prim);
              GTE_SWC2(14, 16, prim);
              GTE_SWC2(19, 20, prim);
              prim += 6;
            } while (triples);
          }
          faceCount = part->m_faceCount;
          face = part->m_faces;
        }
      } else {
        if (step == firstGroup) {
          group = model->m_groups;
          face = m_model->m_faces;
        }
        faceCount = group->m_count;
        if ((group->m_mask & (short)m_mask) != (short)m_mask) {
          face += faceCount;
          faceCount = 0;
        } else {
          Matrix *chanMat = chans[group->m_chan].m_mat;
          int x;

          x = chanMat->m[2][0] >> 7;
          DepthSteps((s8 *)0x1F8003D0, x);
          x = chanMat->m[2][2] >> 7;
          DepthSteps((s8 *)0x1F8003D5, x);
        }
        group++;
      }
    faces: // the skipped channels go through the face loop's test with
           // faceCount 0
    {
      u8 *scratch = (u8 *)0x1F800000;

      for (; faceCount != 0; face++, faceCount--) {
        u8 *proj0;
        u8 *proj1;
        u8 *proj2;
        int offset3;
        u_long *prim;
        int winding;

        {
          u32 points01 = face->m_p01;
          int points23 = face->m_p23;

          int offset0 = points01 & 0xFFFF;
          int offset1 = points01 >> 16;
          int offset2 = points23 & 0xFFFF;

          offset3 = points23 >> 16;
          proj0 = scratch + offset0;
          GTE_LWC2(12, 0, proj0);
          proj1 = scratch + offset1;
          GTE_LWC2(13, 0, proj1);
          proj2 = scratch + offset2;
          GTE_LWC2(14, 0, proj2);
        }
        if (offset3 < 0) {
          gte_nclip_b();
          prim = packet;
          packet[1] = spad->m_triCode;
          GTE_MFC2(winding, 24);
          if (winding <= 0) {
            continue;
          }
          GTE_LWC2(17, 4, proj0);
          GTE_LWC2(18, 4, proj1);
          GTE_LWC2(19, 4, proj2);
          GTE_CMD("avsz3");
          {
            int uvClut = face->m_uv0Clut;
            int uvPage = face->m_uv1Page;
            u16 uv2 = face->m_uv23;

            packet[0] = 7 << GPU_TAG_LEN_SHIFT;
            uvClut += clutAdd;
            GTE_SWC2(12, 8, prim);
            GTE_SWC2(13, 16, prim);
            GTE_SWC2(14, 24, prim);
            size = 0x20;
            packet[3] = uvClut;
            packet[5] = uvPage;
            ((u16 *)packet)[14] = uv2;
          }
        } else {
          u8 *proj3;

          gte_nclip_b();
          prim = packet;
          GTE_SWC2(12, 8, prim);
          GTE_SWC2(13, 16, prim);
          GTE_SWC2(14, 32, prim);
          GTE_MFC2(winding, 24);
          proj3 = scratch + offset3;
          GTE_LWC2(13, 0, proj3);
          GTE_CMD("nclip");
          packet[1] = spad->m_quadCode;
          if (winding <= 0) {
            int quadWinding;

            GTE_MFC2(quadWinding, 24);
            if (quadWinding >= 0) {
              continue;
            }
          }
          GTE_LWC2(17, 4, proj0);
          GTE_LWC2(18, 4, proj1);
          GTE_LWC2(19, 4, proj2);
          GTE_LWC2(16, 4, proj3);
          {
            int uvClut = face->m_uv0Clut;
            int uvPage = face->m_uv1Page;

            packet[0] = 9 << GPU_TAG_LEN_SHIFT;
            uvClut += clutAdd;
            packet[3] = uvClut;
            packet[5] = uvPage;
          }
          GTE_SWC2(13, 24, prim);
          gte_avsz4_b();
          {
            u32 uv = face->m_uv23;

            size = 0x28;
            ((u16 *)packet)[18] = uv;
            ((u16 *)packet)[14] = uv >> 16;
          }
        }
        {
          int flags = face->m_flags;
          int depth, slot;
          // From scratch, here: loop.c hoists them after 0x09000000
          // and keeps them the adds' first operands
          s8 *depthsX = (s8 *)(scratch + 0x3D0);
          s8 *depthsZ = (s8 *)(scratch + 0x3D5);

          // The tables' sums into depth (the original's $a3), then slot
          // twice: the subtraction's own register, then the mask
          GTE_MFC2(depth, 7);
          depth += depthsX[(flags >> AnimFace::DEPTH_X_SHIFT) &
                           AnimFace::DEPTH_INDEX_MASK];
          depth += depthsZ[(flags >> AnimFace::DEPTH_Z_SHIFT) &
                           AnimFace::DEPTH_INDEX_MASK];
          slot = depth + ((int)((flags << 19) & 0xC0000000) >> 27);
          slot = (slot - ownOt.m_nearest) & (AnimOt::LENGTH - 1);
          ADD_PRIM(ot + slot, packet);
        }
        packet = (u_long *)((u8 *)packet + size);
        drawn++;
      }
    }
    } while (--step >= 0);
  }
  m_drawn = drawn;
  gPacketNext = (u8 *)packet;
  GTE_CTC2(savedZsf3, 29);
  GTE_CTC2(savedZsf4, 30);
}

/* The animation drawn: Anim::DrawKind1's loops with each channel's normals lit
 * (the light's colours times the channel's matrix as the colour matrix, cc)
 * into a colour per point, and each face drawn twice when its flags ask for
 * it: once with the environment map's UVs and the lit colours, then with its
 * own texture over it.
 *
 * Matched in group D64 (docs/matching/issue-64-langimg-chunk63.md has each
 * step since group D21): the last of it was the depth sum's mfc2 without the
 * do { } while (0) it had been in. */
/* The scratchpad's words in the loops, read and written through a pointer
 * argument. As *(int *)0x1F8003DC the address is forced into a register when
 * the RTL is made, and -fmove-all-movables hoists it; through a variable
 * (spad + 0x3DC) the variable takes a saved register. Inlined, the argument
 * is replaced by the constant itself and the address stays a constant (lui
 * and lw, or sw through $at), as the original's. */
static inline int LoadWord(int *packet) { return *packet; }
static inline int LoadHalf(short *packet) { return *packet; }
static inline u16 LoadHalfU(u16 *packet) { return *packet; }
static inline void StoreHalf(short *packet, int v) { *packet = v; }

void Anim::DrawKind1Lit(Matrix *viewArg) {
  register Matrix *view asm("$20") = viewArg; // the original's $s4 (pin)
  SVector *points;
  int savedZsf3, savedZsf4;
  AnimChannel *chans;
  u32 *normals;
  s8 *order;
  int groupCount;
  u_long *ot;
  int drawn;
  int clutAdd;
  u8 *spad;
  AnimFaceGroup *group;
  int step;
  int shift, unitScale, scale, size, farScale, lensZsf3, bias, rootZ, rootOtz,
      depthSlot, radius, zScale, zScaleMax, nearest, lensDepth;
  CameraLens *lens;
  AnimOt ownOt;
  AnimOt *table;
  u_long *otEntry;
  u_long *packet;
  int faceCount;
  AnimFace *face;
  int otBase; // the division's constant, then the packet table (as
              // Anim::DrawKind1)

  spad = (u8 *)0x1F800000;
  GTE_CFC2(savedZsf3, 29);
  GTE_CFC2(savedZsf4, 30);
  GTE_CTC2(0, 27);
  GTE_CTC2(0, 28);
  if (!view) {
    // A workaround (group D47): the camera read into a pseudo pinned to the
    // original's $v0 (with view pinned, GCC loads it into $s4 itself)
    register Camera *cam asm("$2") = gCamera;
    view = &cam->m_viewRot;
  }
  GTE_SET_LIGHT_M(view);
  GTE_CTC2(view->t[0], 13);
  GTE_CTC2(view->t[1], 14);
  GTE_CTC2(view->t[2], 15);
  *(int *)0x1F8003F0 = m_color | GPU_POLY_FT3 << GPU_CODE_SHIFT;
  *(int *)0x1F8003F4 = m_color | GPU_POLY_FT4 << GPU_CODE_SHIFT;
  *(int *)0x1F8003F8 = ((m_color & 0xFEFEFE) >> 1) |
                       (GPU_POLY_FT3 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT;
  *(int *)0x1F8003FC = ((m_color & 0xFEFEFE) >> 1) |
                       (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT;
  *(short *)0x1F8003EE = gEnvMap.m_texture->m_tpage + 0x20;
  *(short *)0x1F8003EC = gEnvMap.m_texture->m_clut;
  *(short *)0x1F8003E8 = gEnvMap.m_uv.t[0];
  *(short *)0x1F8003EA = gEnvMap.m_uv.t[1];
  // The UV rows as the GTE's control words (two halves each), loaded below
  *(int *)0x1F8003DC = *(int *)&gEnvMap.m_uv.m[0][0];
  *(int *)0x1F8003E0 = *(int *)&gEnvMap.m_uv.m[0][2];
  *(int *)0x1F8003E4 = *(int *)&gEnvMap.m_uv.m[1][1];
  GTE_MTC2(-1, 6);
  order = m_model->m_order;
  groupCount = m_model->m_groupCount;
  group = m_model->m_groups;
  {
    int lastGroup = groupCount - 1;

    step = m_count + lastGroup;
  }
  shift = m_model->m_shift;
  chans = m_chans;
  // The scale computed here and copied into its own variable where it's
  // first used (the original's addu $t2/$t1 there): CSE keeps the copy as
  // scale lives past the depth clamp's branches.
  unitScale = ONE << shift;
  // The negated bias in a variable of its own, set once and after unitScale's
  // statement: sched1 then keeps it below the other loads, the m_02 read's $a3
  // is free of it in local alloc, and both take $a3 as the original's (group
  // D47)
  int negBias = -m_depthBias;
  normals = m_model->m_normals;
  points = m_model->m_points;
  // size is the face loop's packet size too, as Anim::DrawKind1's
  size = MULSHIFT(m_model->m_size, FIXED(1.1), 12);
  lens = gCamera->m_lens;
  scale = unitScale;
  farScale = (scale >> 8) * lens->m_curFar;
  // The lens product and its quotients as Anim::DrawKind1's
  lensDepth = lens->m_otLength << 16;
  // A workaround (group D62): table set before the quotients and kept live past
  // the ctc2s by an empty asm (no instruction; KEEP_LIVE is the same here). Set
  // after the ctc2s its addiu came after them; with the asm's use it is in the
  // original's place, before the bias's addiu (set here without the asm, 19
  // aligned for 7)
  table = &ownOt;
  lensZsf3 = lensDepth / (farScale * 3);
  bias = negBias - 12;
  lensDepth = lensDepth / (farScale * 4);
  GTE_CTC2(lensZsf3, 29);
  GTE_CTC2(lensDepth, 30);
  KEEP_LIVE_G(table);
  GTE_SET_RT_V(view);
  GTE_MTC2(0, 0);
  GTE_MTC2(0, 1);
  gte_rtps();
  GTE_MFC2(rootZ, 19);
  GTE_MTC2(rootZ, 17);
  GTE_MTC2(rootZ, 18);
  GTE_CMD("avsz3");
  GTE_MFC2(rootOtz, 7);
  depthSlot = rootOtz + bias;
  depthSlot =
      depthSlot < -0xBF ? -0xBF : (depthSlot > 0x7FA ? 0x7FA : depthSlot);
  radius = MULSHIFT(size, scale, 24);
  otBase = 0x100000;
  zScale = otBase / (radius * 2);
  zScaleMax = 0x7FFF000 / (rootZ + radius);
  if (zScale < zScaleMax) {
    zScaleMax = zScale;
  }
  zScale = zScaleMax;
  {
    int zsf3 = zScale / 3;
    int zsf4 = zScale / 4;

    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
  }
  nearest = ((rootZ - radius) * zScale) >> 12;
  table->m_unused08 = 0x100;
  table->m_unused0C = 0x80;
  otBase = (int)gPacketNext;
  table->m_ot = (u_long *)otBase;
  gPacketNext = (u8 *)((u_long *)otBase + AnimOt::LENGTH);
  ClearOTagR((u_long *)otBase, AnimOt::LENGTH);
  otEntry = gOt + depthSlot;
  *table->m_ot = *otEntry;
  *otEntry = (u_long)(table->m_ot + AnimOt::LENGTH - 1) & 0xFFFFFF;
  drawn = 0;
  packet = (u_long *)gPacketNext;
  table->m_nearest = nearest - 0x80;
  table->m_otUsed = table->m_ot;
  ot = ownOt.m_otUsed;
  clutAdd = m_clutAdd << 24;
  if (step != 0) {
    int firstGroup = groupCount - 1;

    do {
      faceCount = 0;
      if (step >= groupCount) {
        AnimChannel *chan = &chans[*order++];
        int flags = chan->m_flags;
        Matrix *chanMat;
        int count;

        if (flags &
            (AnimChannel::FLAG_NO_POSITION | AnimChannel::FLAG_FROM_PARENT)) {
          goto faces;
        }
        if ((flags & m_mask) != m_mask) {
          goto faces;
        }
        chanMat = chan->m_mat;
        GTE_CTC2(view->t[0], 13);
        GTE_CTC2(view->t[1], 14);
        GTE_CTC2(view->t[2], 15);
        LightRotation(chanMat);
        LightTranslation(chanMat->Trans());
        GTE_CTC2(LoadWord((int *)0x1F8003DC), 16);
        GTE_CTC2(LoadWord((int *)0x1F8003E0), 17);
        GTE_CTC2(LoadWord((int *)0x1F8003E4), 18);
        GTE_CTC2(0, 19);
        GTE_CTC2(0, 20);
        {
          int x, y, z;
          int envU, envV;

          GTE_MTC2((u16)chanMat->m[0][0], 9);
          GTE_MTC2((u16)chanMat->m[1][0], 10);
          GTE_MTC2((u16)chanMat->m[2][0], 11);
          GTE_MVMVA(1, 2, 3, 3, 0);
          x = chanMat->m[0][1];
          y = chanMat->m[1][1];
          z = chanMat->m[2][1];
          GTE_MFC2(envU, 9);
          GTE_MFC2(envV, 10);
          GTE_MTC2(x, 9);
          GTE_MTC2(y, 10);
          GTE_MTC2(z, 11);
          StoreHalf((short *)0x1F8003D0, envU);
          StoreHalf((short *)0x1F8003D6, envV);
          GTE_MVMVA_B(1, 2, 3, 3, 0);
          x = chanMat->m[0][2];
          y = chanMat->m[1][2];
          z = chanMat->m[2][2];
          GTE_MFC2(envU, 9);
          GTE_MFC2(envV, 10);
          GTE_MTC2(x, 9);
          GTE_MTC2(y, 10);
          GTE_MTC2(z, 11);
          StoreHalf((short *)0x1F8003D2, envU);
          StoreHalf((short *)0x1F8003D8, envV);
          GTE_MVMVA_B(1, 2, 3, 3, 0);
          GTE_MFC2(envU, 9);
          GTE_MFC2(envV, 10);
          StoreHalf((short *)0x1F8003D4, envU);
          StoreHalf((short *)0x1F8003DA, envV);
        }
        GTE_CTC2(LoadWord((int *)0x1F8003D0), 16);
        GTE_CTC2(LoadWord((int *)0x1F8003D4), 17);
        GTE_CTC2(LoadWord((int *)0x1F8003D8), 18);
        GTE_CTC2(LoadHalfU((u16 *)0x1F8003E8), 13);
        GTE_CTC2(LoadHalfU((u16 *)0x1F8003EA), 14);
        GTE_CTC2(0, 15);
        GTE_CFC2(flags, 3);
        flags = (flags << 16) >> 23;
        DepthSteps((s8 *)0x1F8003D0, flags);
        GTE_CFC2(flags, 4);
        flags >>= 7;
        DepthSteps((s8 *)0x1F8003D5, flags);
        count = chan->m_part->m_pointCount;
        if (count) {
          u32 *normal = normals + chan->m_part->m_firstPoint;
          SVector *point = points + chan->m_part->m_firstPoint;
          // The offset first and the step back a statement of its own after the
          // loads: the original's addu $a1, $a0, $t8 and addiu $a1 after the
          // lwc2s (group D60)
          SVector *dest = (SVector *)(chan->m_part->m_firstProj + (int)spad);
          u32 mask;

          GTE_LWC2(0, 0, point);
          GTE_LWC2(1, 4, point);
          dest--;
          mask = 0xFF000000;
          do {
            u32 normalWord;
            int x, y, z;
            int rgb;

            gte_rtps_b();
            count--;
            normalWord = *normal++;
            x = normalWord << 24;
            y = (normalWord << 16) & mask;
            z = (normalWord << 8) & mask;
            x >>= 22;
            y >>= 22;
            z >>= 22;
            GTE_MTC2(x, 9);
            GTE_MTC2(y, 10);
            GTE_MTC2(z, 11);
            point++;
            dest++;
            gte_cc_b();
            GTE_LWC2(0, 0, point);
            GTE_LWC2(1, 4, point);
            GTE_SWC2(14, 0, dest);
            GTE_MFC2(rgb, 22);
            GTE_SWC2(19, 4, dest);
            dest->pad = rgb;
          } while (count);
        }
        faceCount = chan->m_part->m_faceCount;
        face = chan->m_part->m_faces;
      } else {
        if (step == firstGroup) {
          face = m_model->m_faces;
        }
        faceCount = group->m_count;
        if ((group->m_mask & (short)m_mask) != (short)m_mask) {
          face += faceCount;
          faceCount = 0;
        } else {
          Matrix *chanMat = chans[group->m_chan].m_mat;
          int x;

          x = chanMat->m[2][0] >> 7;
          DepthSteps((s8 *)0x1F8003D0, x);
          x = chanMat->m[2][2] >> 7;
          DepthSteps((s8 *)0x1F8003D5, x);
        }
        group++;
      }
    faces: // the skipped channels go through the face loop's test with
           // faceCount 0
    {
      u8 *scratch = (u8 *)0x1F800000;

      for (; faceCount != 0; face++, faceCount--) {
        // The triangle's tag first: loop.c hoists it before the tables, between
        // their halves as the original (group D60)
        u_long triTag = 7 << GPU_TAG_LEN_SHIFT;
        s8 *depthsX = (s8 *)0x1F8003D0;
        s8 *depthsZ = (s8 *)0x1F8003D5;
        u32 points01 = face->m_p01;
        int points23 = face->m_p23;
        int offset0 = points01 & 0xFFFF;
        int offset1 = points01 >> 16;
        int offset2 = points23 & 0xFFFF;
        int offset3 = points23 >> 16;
        SVector *proj0 = (SVector *)(scratch + offset0);
        SVector *proj1;
        SVector *proj2;
        u_long *envPrim;
        u_long *texPrim;
        int flags;
        int twice;
        int depth;
        int faceBias;

        GTE_LWC2(12, 0, proj0);
        proj1 = (SVector *)(scratch + offset1);
        GTE_LWC2(13, 0, proj1);
        proj2 = (SVector *)(scratch + offset2);
        GTE_LWC2(14, 0, proj2);
        twice = face->m_flags & AnimFace::FLAG_ENV_MAPPED;
        if (offset3 < 0) {
          int winding;

          gte_nclip_b();
          texPrim = packet;
          // The triangle's own copy of packet, a block-local (group D62):
          // through the function's envPrim, shared with the quad, it took $a3
          // (the depth's pin) where the original's is in $a0
          u_long *triEnvPrim = packet;
          if (twice) {
            texPrim = packet + 8;
          }
          packet[1] = LoadWord((int *)0x1F8003F8);
          texPrim[1] = LoadWord((int *)0x1F8003F0);
          GTE_MFC2(winding, 24);
          if (winding <= 0) {
            continue;
          }
          GTE_LWC2(17, 4, proj0);
          GTE_LWC2(18, 4, proj1);
          GTE_LWC2(19, 4, proj2);
          GTE_SWC2(12, 8, triEnvPrim);
          GTE_SWC2(13, 16, triEnvPrim);
          GTE_SWC2(14, 24, triEnvPrim);
          GTE_SWC2(12, 8, texPrim);
          GTE_SWC2(13, 16, texPrim);
          GTE_SWC2(14, 24, texPrim);
          gte_avsz3_b();
          packet[0] = triTag;
          texPrim[0] = triTag;
          {
            int color0 = proj0->pad;
            int color1 = proj1->pad;
            int color2 = proj2->pad;

            ((short *)packet)[6] = color0;
            ((short *)packet)[10] = color1;
            ((short *)packet)[14] = color2;
          }
          {
            int envClut = LoadHalf((short *)0x1F8003EC);
            int envTpage = LoadHalf((short *)0x1F8003EE);

            ((short *)packet)[7] = envClut;
            ((short *)packet)[11] = envTpage;
          }
          size = 0x20;
          {
            int uvClut = face->m_uv0Clut;
            int uvPage = face->m_uv1Page;
            u16 uv2 = face->m_uv23;

            uvClut += clutAdd;
            texPrim[3] = uvClut;
            texPrim[5] = uvPage;
            ((u16 *)texPrim)[14] = uv2;
          }
        } else {
          SVector *proj3;
          int winding;

          gte_nclip_b();
          texPrim = packet;
          envPrim = packet;
          if (twice) {
            texPrim = packet + 10;
          }
          GTE_SWC2(12, 8, envPrim);
          GTE_SWC2(13, 16, envPrim);
          GTE_SWC2(14, 32, envPrim);
          GTE_SWC2(12, 8, texPrim);
          GTE_SWC2(13, 16, texPrim);
          GTE_SWC2(14, 32, texPrim);
          GTE_MFC2(winding, 24);
          proj3 = (SVector *)(scratch + offset3);
          GTE_LWC2(13, 0, proj3);
          GTE_CMD("nclip");
          packet[1] = LoadWord((int *)0x1F8003FC);
          texPrim[1] = LoadWord((int *)0x1F8003F4);
          if (winding <= 0) {
            int quadWinding;

            GTE_MFC2(quadWinding, 24);
            if (quadWinding >= 0) {
              continue;
            }
          }
          GTE_LWC2(17, 4, proj0);
          GTE_LWC2(18, 4, proj1);
          GTE_LWC2(19, 4, proj2);
          GTE_LWC2(16, 4, proj3);
          // Both tags after the fourth point's load: one lui for the two (group
          // D47)
          packet[0] = 9 << GPU_TAG_LEN_SHIFT;
          texPrim[0] = 9 << GPU_TAG_LEN_SHIFT;
          gte_avsz4_b();
          {
            int color0 = proj0->pad;
            int color1 = proj1->pad;
            int color2 = proj2->pad;
            int color3 = proj3->pad;

            ((short *)packet)[6] = color0;
            ((short *)packet)[10] = color1;
            ((short *)packet)[18] = color2;
            ((short *)packet)[14] = color3;
          }
          GTE_SWC2(13, 24, envPrim);
          GTE_SWC2(13, 24, texPrim);
          {
            int envClut = LoadHalf((short *)0x1F8003EC);
            int envTpage = LoadHalf((short *)0x1F8003EE);

            ((short *)packet)[7] = envClut;
            ((short *)packet)[11] = envTpage;
          }
          {
            int uvClut = face->m_uv0Clut;
            int uvPage = face->m_uv1Page;

            uvClut += clutAdd;
            texPrim[3] = uvClut;
            texPrim[5] = uvPage;
          }
          {
            u32 uv = face->m_uv23;

            size = 0x28;
            ((u16 *)texPrim)[18] = uv;
            ((u16 *)texPrim)[14] = uv >> 16;
          }
        }
        flags = face->m_flags;
        // No do around the mfc2: its loop note made the next insn (depthsX's
        // index) a barrier that stayed first after reload, where the original
        // computes depthsZ's first
        GTE_MFC2(depth, 7);
        depth += depthsX[(flags >> AnimFace::DEPTH_X_SHIFT) &
                         AnimFace::DEPTH_INDEX_MASK];
        depth += depthsZ[(flags >> AnimFace::DEPTH_Z_SHIFT) &
                         AnimFace::DEPTH_INDEX_MASK];
        faceBias = ((int)((flags << 19) & 0xC0000000)) >> 27;
        {
          // The sum's last steps in a variable set twice (group D62,
          // Anim::DrawKind1's form): the original's $v1/$v0 for them, where in
          // one expression they stayed in depth's $a3
          int slot = depth + faceBias;
          slot = (slot - ownOt.m_nearest) & (AnimOt::LENGTH - 1);
          u_long *otEntry = ot + slot;

          ADD_PRIM(otEntry, packet);
          packet = (u_long *)((u8 *)packet + size);
          if (twice) {
            ADD_PRIM(otEntry, packet);
            packet = (u_long *)((u8 *)packet + size);
          }
        }
        drawn++;
      }
    }
    } while (--step >= 0);
  }
  gPacketNext = (u8 *)packet;
  m_drawn = drawn;
  GTE_CTC2(savedZsf3, 29);
  GTE_CTC2(savedZsf4, 30);
}

AnimSavedMatrices *Anim::UseScratchMatrices() {
  AnimSavedMatrices *saved = new AnimSavedMatrices;
  AnimScratchMatrix *scratch = new AnimScratchMatrix[m_count];
  void **savedMat = new void *[m_count];
  int i;

  saved->m_saved = savedMat;
  saved->m_scratch = scratch;
  for (i = 0; i < m_count; i++) {
    *savedMat++ = m_chans[i].m_mat;
    m_chans[i].m_mat = (Matrix *)scratch++;
  }
  LinkParents();
  return saved;
}

void Anim::RestoreMatrices(AnimSavedMatrices *saved) {
  void **savedMat = saved->m_saved;
  int i;

  for (i = 0; i < m_count; i++) {
    m_chans[i].m_mat = (Matrix *)*savedMat++;
  }
  LinkParents();
  if (saved->m_saved) {
    delete[] saved->m_saved;
    saved->m_saved = 0;
  }
  if (saved->m_scratch) {
    delete[] saved->m_scratch;
    saved->m_scratch = 0;
  }
  if (saved) {
    delete saved;
  }
}

void Anim::PartBounds(AnimChannel *chan, AnimBox *box) {
  AnimModel *model = m_model;
  AnimPart *part = chan->m_part;
  int shift = model->m_shift;
  int pointCount = part->m_pointCount;
  SVector *points = &model->m_points[part->m_firstPoint];
  shift = 12 - shift;

  if (pointCount) {
    int i;
    Vector3 *max = &box->m_max;

    box->m_min.SetAll(0x7FFFFFFF);
    max->SetAll(0x80000000);
    for (i = 0; i < pointCount; i++) {
      Vector3 point;
      Vector3 *pointRef = &point;

      point.vx = points[i].vx << shift;
      point.vy = points[i].vy << shift;
      point.vz = points[i].vz << shift;
      box->m_min.Min(*pointRef);
      max->Max(*pointRef);
    }
  } else {
    box->m_min.Zero();
    box->m_max.Zero();
  }
}

void Anim::TreeBounds(AnimChannel *chan, AnimBox *out) {
  AnimBox partBox;
  AnimBox *partBoxRef = &partBox;
  int shift = 12 - m_model->m_shift;

  PartBounds(chan, partBoxRef);
  Vector3 pos = chan->m_pos << shift;
  partBoxRef->m_min += pos;
  partBoxRef->m_max += pos;
  out->m_min.Min(partBoxRef->m_min);
  out->m_max.Max(partBoxRef->m_max);
  if (chan->m_child) {
    TreeBounds(chan->m_child, out);
  }
  if (chan->m_next) {
    TreeBounds(chan->m_next, out);
  }
}

void Anim::SubtreeBounds(int index, Vector3 *min, Vector3 *max, int pose) {
  AnimBox box;
  AnimBox *boxRef = &box;
  AnimChannel *chan = &m_chans[index];

  if (pose) {
    AnimSavedMatrices *saved = UseScratchMatrices();
    Matrix root;

    root.Identity();
    PoseMatrices(&root);
    m_chans->TreePositions();
    RestoreMatrices(saved);
  }
  boxRef->m_min.SetAll(0x7FFFFFFF);
  boxRef->m_max.SetAll(0x80000000);
  TreeBounds(chan, boxRef);
  min->Set(boxRef->m_min);
  max->Set(box.m_max);
}

void Anim::ChannelBounds(int index, Vector3 *min, Vector3 *max, int pose) {
  AnimBox box;
  AnimBox *boxRef = &box;
  int shift = 12 - m_model->m_shift;

  PartBounds(&m_chans[index], boxRef);
  if (pose) {
    AnimSavedMatrices *saved = UseScratchMatrices();
    Matrix root;

    root.Identity();
    PoseMatrices(&root);
    m_chans->TreePositions();
    RestoreMatrices(saved);
  }
  {
    Vector3 pos = m_chans[index].m_pos << shift;

    boxRef->m_min += pos;
    boxRef->m_max += pos;
  }
  min->Set(boxRef->m_min);
  max->Set(box.m_max);
}

/* Animation tables and their channels
 * (docs/matching/issue-65-langimg-chunk64.md). */

/* The channels posed in the model's order under a root matrix: each one's
 * matrix from its part (or its own at 0x10), placed by its parent's. */
// A part's rotation: the four loads first, then the three sums (the scratch
// matrix's address computed at each use, as the inline's)
static inline void PartRotation(Matrix *t, AnimChannel *c) {
  int ax = c->m_angles.vx;
  AnimPart *p = (AnimPart *)c->m_part;
  int ay = c->m_angles.vy;
  int az = c->m_angles.vz;

  ax += p->m_angles[0];
  ay += p->m_angles[1];
  az += p->m_angles[2];
  t->RotationXYZ(ax, ay, az);
}

void Anim::PoseMatrices(Matrix *root) {
  int count = m_count;
  AnimChannel *chans = m_chans;
  s8 *order = m_model->m_order;

  if (count > 0) {
    Matrix objectMat;

    Matrix *objectMatRef = &objectMat;
    Vector3 *pos = &m_pos;

    objectMatRef->Rotation(&m_angles);
    {
      long x = pos->vx;
      long y = pos->vy;
      long z = pos->vz;

      objectMatRef->t[0] = x;
      objectMatRef->t[1] = y;
      objectMatRef->t[2] = z;
    }
    root->Rotate((Vector3 *)objectMatRef->t, (Vector3 *)objectMatRef->t);
    *((Vector3 *)objectMatRef->t) += *((Vector3 *)root->t);
    objectMatRef->MulGte(objectMatRef);
    do {
      AnimChannel *chan = &chans[*order++];
      short flags = chan->m_flags;
      Matrix partMat;

      if (!(flags &
            (AnimChannel::FLAG_NO_POSITION | AnimChannel::FLAG_FROM_PARENT))) {
        Matrix *parentMat = (Matrix *)chan->m_parentMat;
        Matrix *local;
        Matrix *dest;
        AnimPart *part;
        long z, y, x;

        if (!parentMat) {
          parentMat = &objectMat;
        }
        if (flags & AnimChannel::FLAG_MATRIX_SET) {
          local = (Matrix *)chan->m_mat;
        } else {
          PartRotation(&partMat, chan);
          local = &partMat;
        }
        part = (AnimPart *)chan->m_part;
        x = part->m_pos.vx;
        y = part->m_pos.vy;
        z = part->m_pos.vz;
        if (flags & AnimChannel::FLAG_OFFSET) {
          x += chan->m_offset.vx;
          y += chan->m_offset.vy;
          z += chan->m_offset.vz;
        }
        local->t[0] = x;
        local->t[1] = y;
        local->t[2] = z;
        dest = (Matrix *)chan->m_mat;
        parentMat->Rotate((Vector3 *)local->t, (Vector3 *)dest->t);
        *((Vector3 *)dest->t) += *((Vector3 *)parentMat->t);
        local->MulGte(dest);
      }
    } while (--count);
  }
}

/* Each channel's position: its source turned by its owner's matrix (with the
 * offset when FLAG_OFFSET is set) for FLAG_FROM_PARENT, else its own
 * matrix's translation; none for FLAG_NO_POSITION. */
void Anim::Positions() {
  int count = m_count;
  AnimChannel *chan = m_chans;

  for (; count; chan++, count--) {
    short flags = chan->m_flags;

    if (flags & AnimChannel::FLAG_NO_POSITION) {
      continue;
    }
    if (flags & AnimChannel::FLAG_FROM_PARENT) {
      Vector3 offsetPos;
      Vector3 *partPos = &chan->m_part->m_pos;
      Matrix *parentMat;

      if (flags & AnimChannel::FLAG_OFFSET) {
        long x = partPos->vx;
        long y = partPos->vy;
        long z = partPos->vz;

        partPos = &offsetPos;
        x += chan->m_offset.vx;
        y += chan->m_offset.vy;
        z += chan->m_offset.vz;
        offsetPos.vx = x;
        offsetPos.vy = y;
        offsetPos.vz = z;
      }
      parentMat = (Matrix *)chan->m_parent->m_mat;
      parentMat->Rotate(partPos, &chan->m_pos);
      chan->m_pos += *((Vector3 *)parentMat->t);
    } else {
      chan->m_pos.Set(*((Vector3 *)chan->m_mat->t));
    }
  }
}

void Anim::LinkParents() {
  int count = m_count;
  AnimChannel *next = m_chans;

  while (count) {
    AnimChannel *chan = next++;

    if (!(chan->m_flags & AnimChannel::FLAG_PARENT_MATRIX_SET)) {
      chan->m_parentMat = chan->m_parent ? chan->m_parent->m_mat : 0;
    }
    count--;
  }
}

/* An 8-byte entry by id, or the default. */
PosePosition *Pose::GetPosition(int id) {
  int found = 0;
  int i;

  if (m_posCount == Pose::COUNT_DIRECT) {
    return &m_positions[id];
  }
  if (m_posCount == 0) {
    return &gPoseDefaultPosition;
  }
  for (i = 0; i < m_posCount; i++) {
    if (m_posIds[i] == id) {
      found = 1;
      break;
    }
  }
  return found ? &m_positions[i] : &gPoseDefaultPosition;
}

/* A 4-byte entry by id, or the default. */
PoseAngles *Pose::GetAngles(int id) {
  int found = 0;
  int i;

  if (m_angleCount == Pose::COUNT_DIRECT) {
    return &m_angles[id];
  }
  if (m_angleCount == 0) {
    return &gPoseDefaultAngles;
  }
  for (i = 0; i < m_angleCount; i++) {
    if (m_angleIds[i] == id) {
      found = 1;
      break;
    }
  }
  return found ? &m_angles[i] : &gPoseDefaultAngles;
}

/* A table's entries copied into another's (by id or directly), the rest
 * of its entries set to the defaults. */
// The counts read signed (lb), as Anim::SetPoseListed reads the animation's
void Pose::CopyFrom(Pose *source) {
  int i;

  if (source->m_posCount == Pose::COUNT_DIRECT) {
    CopyPositions(m_positions, source->m_positions, (s8)source->m_count);
  } else {
    for (i = 0; i < (s8)source->m_count; i++) {
      PosePosition *entry = source->GetPosition(i);
      PosePosition *positions = m_positions;
      int x = entry->vx;
      int y = entry->vy;
      int z = entry->vz;

      positions[i].vx = x;
      positions[i].vy = y;
      positions[i].vz = z;
    }
  }
  if (source->m_angleCount == Pose::COUNT_DIRECT) {
    CopyAngles(m_angles, source->m_angles, (s8)source->m_count);
  } else {
    for (i = 0; i < (s8)source->m_count; i++) {
      m_angles[i] = *source->GetAngles(i);
    }
  }
  if ((s8)m_count != (s8)source->m_count) {
    ClearPositions(m_positions + (s8)source->m_count,
                   (s8)m_count - (s8)source->m_count);
    ClearAngles(m_angles + (s8)source->m_count,
                (s8)m_count - (s8)source->m_count);
  }
}

/* Four poses blended into this one by blend and weight (12 bits): poseA and
 * poseB by blend, poseC and poseD by blend, then the two by weight (poseA
 * weighs blend * weight, poseB (1 - blend) * weight, poseC (1 - blend) * (1 -
 * weight), poseD blend * (1 - weight)); angles through the GTE's interpolation,
 * positions with MULSHIFT. */
void Pose::Blend4(int blendArg, int weightArg, Pose *poseA, Pose *poseB,
                  Pose *poseC, Pose *poseD) {
  // Copies of the parameters (group D90): without the parameter's REG_EQUIV
  // blend ranks first ($t6) and weight above dest ($fp); the declaration order
  // is the original's spill slots' (weightRest, flags, remaining,
  // directA-directD)
  int blend = blendArg;
  int blendRest = ONE - blend;
  int weight = weightArg;
  int weightRest = ONE - weight;
  s8 *flags;
  int minCount, count, i, ownCount, remaining;
  int directA, directB, directC, directD;
  PoseAngles *dest, *anglesA, *anglesB, *anglesC, *anglesD;
  s8 *idsA, *idsB, *idsC, *idsD;
  PoseAngles zeroAngles[2]; // only the first used
  PosePosition zeroPosition;
  int chanFlags;

  minCount = poseB->m_count << 24;
  ownCount = m_count << 24;
  if (ownCount < minCount) {
    minCount = ownCount;
  }
  count = (s8)poseC->m_count;
  if (minCount >> 24 < count) {
    count = minCount >> 24;
  }
  if (count == 0) {
    return;
  }
  remaining = count;
  directA = poseA->m_direct;
  directB = poseB->m_direct;
  directC = poseC->m_direct;
  directD = poseD->m_direct;
  dest = m_angles;
  anglesA = poseA->m_angles;
  anglesB = poseB->m_angles;
  anglesC = poseC->m_angles;
  anglesD = poseD->m_angles;
  idsA = poseA->m_angleIds;
  idsB = poseB->m_angleIds;
  idsC = poseC->m_angleIds;
  idsD = poseD->m_angleIds;
  flags = m_flags;
  zeroAngles[0].m_x = 0;
  zeroAngles[0].m_y = 0;
  zeroAngles[0].m_z = 0;
  i = 0;
  do {
    PoseAngles *srcA, *srcB, *srcC, *srcD;

    if (directA) {
      srcA = anglesA++;
    } else if (idsA && *idsA == i) {
      srcA = anglesA++;
      idsA++;
    } else {
      srcA = zeroAngles;
    }
    if (directB) {
      srcB = anglesB++;
    } else if (idsB && *idsB == i) {
      srcB = anglesB++;
      idsB++;
    } else {
      srcB = zeroAngles;
    }
    if (directC) {
      srcC = anglesC++;
    } else if (idsC && *idsC == i) {
      srcC = anglesC++;
      idsC++;
    } else {
      srcC = zeroAngles;
    }
    if (directD) {
      srcD = anglesD++;
    } else if (idsD && *idsD == i) {
      srcD = anglesD++;
      idsD++;
    } else {
      srcD = zeroAngles;
    }
    chanFlags = *flags++;
    if (chanFlags & Pose::FLAG_POSED) {
      // pairX, pairY and pairZ hold the first word's fields too (group D96):
      // set again in the next block, they outlive the subtractions, which then
      // take registers of their own, and the first word's fields can be read
      // after the second's
      int x, y, z, pairX, pairY, pairZ;
      {
        PoseAngles packedA = *(PoseAngles *)srcA;
        PoseAngles packedB = *(PoseAngles *)srcB;
        x = packedB.m_x;
        y = packedB.m_y;
        z = packedB.m_z;
        pairX = packedA.m_x;
        pairY = packedA.m_y;
        pairZ = packedA.m_z;
        GTE_MTC2(blend, 8);
        GTE_MTC2(x, 25);
        GTE_MTC2(y, 26);
        GTE_MTC2(z, 27);
        GTE_MTC2(pairX - x, 9);
        GTE_MTC2(pairY - y, 10);
        GTE_MTC2(pairZ - z, 11);
        gte_gpl12();
      }
      {
        // A pin (group D96): local alloc puts the third word in $a0, the
        // original's is in $v1
        register PoseAngles packedC asm("$3") = *(PoseAngles *)srcC;
        PoseAngles packedD = *(PoseAngles *)srcD;
        int xD, yD, zD;

        pairX = packedC.m_x;
        pairY = packedC.m_y;
        pairZ = packedC.m_z;
        xD = packedD.m_x;
        yD = packedD.m_y;
        zD = packedD.m_z;
        GTE_MFC2(x, 9);
        GTE_MFC2(y, 10);
        GTE_MFC2(z, 11);
        GTE_MTC2(blend, 8);
        GTE_MTC2(pairX, 25);
        GTE_MTC2(pairY, 26);
        GTE_MTC2(pairZ, 27);
        GTE_MTC2(xD - pairX, 9);
        GTE_MTC2(yD - pairY, 10);
        GTE_MTC2(zD - pairZ, 11);
        gte_gpl12();
      }
      GTE_MFC2(pairX, 9);
      GTE_MFC2(pairY, 10);
      GTE_MFC2(pairZ, 11);
      GTE_MTC2(weight, 8);
      GTE_MTC2(pairX, 25);
      GTE_MTC2(pairY, 26);
      GTE_MTC2(pairZ, 27);
      GTE_MTC2(x - pairX, 9);
      GTE_MTC2(y - pairY, 10);
      GTE_MTC2(z - pairZ, 11);
      gte_gpl12();
      GTE_MFC2(x, 9);
      GTE_MFC2(y, 10);
      GTE_MFC2(z, 11);
      dest->m_x = x;
      dest->m_y = y;
      dest->m_z = z;
    }
    dest++;
    i++;
    remaining--;
  } while (remaining);
  {
    PosePosition *dest = m_positions;
    PosePosition *positionsA = poseA->m_positions;
    PosePosition *positionsB = poseB->m_positions;
    PosePosition *positionsC = poseC->m_positions;
    PosePosition *positionsD = poseD->m_positions;
    s8 *posIdsA = poseA->m_posIds;
    s8 *posIdsB = poseB->m_posIds;
    s8 *posIdsC = poseC->m_posIds;
    s8 *posIdsD = poseD->m_posIds;

    flags = m_flags;
    i = 0;
    remaining = count;
    zeroPosition.vx = 0;
    zeroPosition.vy = 0;
    zeroPosition.vz = 0;
    do {
      PosePosition *srcA, *srcB, *srcC, *srcD;
      int posFlags;

      // Each source as if / else if / else (group D96): only so does the
      // fourth's posIdsD++ go into the bne's delay slot, as in the original
      // (with srcD = &zeroPosition ahead of a nested if, the slot stays a nop)
      if (directA) {
        srcA = positionsA++;
      } else if (posIdsA && *posIdsA == i) {
        srcA = positionsA++;
        posIdsA++;
      } else {
        srcA = &zeroPosition;
      }
      if (directB) {
        srcB = positionsB++;
      } else if (posIdsB && *posIdsB == i) {
        srcB = positionsB++;
        posIdsB++;
      } else {
        srcB = &zeroPosition;
      }
      if (directC) {
        srcC = positionsC++;
      } else if (posIdsC && *posIdsC == i) {
        srcC = positionsC++;
        posIdsC++;
      } else {
        srcC = &zeroPosition;
      }
      if (directD) {
        srcD = positionsD++;
      } else if (posIdsD && *posIdsD == i) {
        srcD = positionsD++;
        posIdsD++;
      } else {
        srcD = &zeroPosition;
      }
      posFlags = *flags++;
      if (posFlags & Pose::FLAG_POSED) {
        if (posFlags & Pose::FLAG_EASE_POSITION) {
          dest->vx = MULSHIFT(MULSHIFT((int)srcA->vx, blend, 12) +
                                  MULSHIFT((int)srcB->vx, blendRest, 12),
                              weight, 12) +
                     MULSHIFT(MULSHIFT((int)srcC->vx, blendRest, 12) +
                                  MULSHIFT((int)srcD->vx, blend, 12),
                              weightRest, 12);
          dest->vy = MULSHIFT(MULSHIFT((int)srcA->vy, blend, 12) +
                                  MULSHIFT((int)srcB->vy, blendRest, 12),
                              weight, 12) +
                     MULSHIFT(MULSHIFT((int)srcC->vy, blendRest, 12) +
                                  MULSHIFT((int)srcD->vy, blend, 12),
                              weightRest, 12);
          dest->vz = MULSHIFT(MULSHIFT((int)srcA->vz, blend, 12) +
                                  MULSHIFT((int)srcB->vz, blendRest, 12),
                              weight, 12) +
                     MULSHIFT(MULSHIFT((int)srcC->vz, blendRest, 12) +
                                  MULSHIFT((int)srcD->vz, blend, 12),
                              weightRest, 12);
        }
      }
      dest++;
      i++;
    } while (--remaining);
  }
}

/* Two poses blended into this one by blend (12 bits): each channel's angles,
 * the difference taken the short way round, and its position where the flags
 * say so (FLAG_EASE_POSITION), through the GTE's interpolation. It needs the
 * chunk's -fmove-all-movables (262 off without: the bitfield masks are
 * hoisted). The angles' default is declared as two entries: as one (4 bytes,
 * a register's size) its stack slot is given after the positions' default,
 * which the original has after it (docs/matching_techniques.md, "Except a
 * small local whose address is taken"). */
void Pose::Blend(unsigned int blend, Pose *from, Pose *to) {
  int minCount, count, i, ownCount, remaining;
  int directFrom, directTo;
  PoseAngles *dest, *anglesFrom, *anglesTo;
  s8 *idsFrom, *idsTo, *flags;
  PoseAngles zeroAngles[2]; // only the first used
  PosePosition zeroPosition;
  int chanFlags;

  minCount = from->m_count << 24;
  ownCount = m_count << 24;
  if (ownCount < minCount) {
    minCount = ownCount;
  }
  count = (s8)to->m_count;
  if (minCount >> 24 < count) {
    count = minCount >> 24;
  }
  if (count == 0) {
    return;
  }
  zeroAngles[0].m_x = 0;
  zeroAngles[0].m_y = 0;
  zeroAngles[0].m_z = 0;
  i = 0;
  remaining = count;
  directFrom = from->m_direct;
  directTo = to->m_direct;
  dest = m_angles;
  anglesFrom = from->m_angles;
  anglesTo = to->m_angles;
  idsFrom = from->m_angleIds;
  idsTo = to->m_angleIds;
  flags = m_flags;
  do {
    PoseAngles *src, *dst;

    if (directFrom) {
      src = anglesFrom++;
    } else {
      src = zeroAngles;
      if (idsFrom && *idsFrom == i) {
        src = anglesFrom++;
        idsFrom++;
      }
    }
    if (directTo) {
      dst = anglesTo++;
    } else {
      dst = zeroAngles;
      if (idsTo && *idsTo == i) {
        dst = anglesTo++;
        idsTo++;
      }
    }
    chanFlags = *flags++;
    if (chanFlags & Pose::FLAG_POSED) {
      PoseAngles packedTo = *(PoseAngles *)dst;
      PoseAngles packedFrom = *(PoseAngles *)src;
      int x = packedTo.m_x << 2;
      int y = packedTo.m_y << 2;
      int z = packedTo.m_z << 2;
      int fromX = packedFrom.m_x << 2;
      int fromY = packedFrom.m_y << 2;
      int fromZ = packedFrom.m_z << 2;

      GTE_MTC2(fromX, 25);
      GTE_MTC2(fromY, 26);
      GTE_MTC2(fromZ, 27);
      GTE_MTC2(blend, 8);
      x -= fromX;
      y -= fromY;
      z -= fromZ;
      while (x > DEGREES(180)) {
        x -= DEGREES(360);
      }
      while (y > DEGREES(180)) {
        y -= DEGREES(360);
      }
      while (z > DEGREES(180)) {
        z -= DEGREES(360);
      }
      while (x < -DEGREES(180)) {
        x += DEGREES(360);
      }
      while (y < -DEGREES(180)) {
        y += DEGREES(360);
      }
      while (z < -DEGREES(180)) {
        z += DEGREES(360);
      }
      GTE_MTC2(x, 9);
      GTE_MTC2(y, 10);
      GTE_MTC2(z, 11);
      gte_gpl12();
      GTE_MFC2(x, 9);
      GTE_MFC2(y, 10);
      GTE_MFC2(z, 11);
      dest->m_x = x >> 2;
      dest->m_y = y >> 2;
      dest->m_z = z >> 2;
    }
    dest++;
    i++;
  } while (--remaining);
  {
    PosePosition *dest = m_positions;
    PosePosition *positionsFrom = from->m_positions;
    PosePosition *positionsTo = to->m_positions;
    s8 *posIdsFrom = from->m_posIds;
    s8 *posIdsTo = to->m_posIds;

    flags = m_flags;
    i = 0;
    remaining = count;
    zeroPosition.vx = 0;
    zeroPosition.vy = 0;
    zeroPosition.vz = 0;
    do {
      PosePosition *src, *dst;
      int posFlags;

      if (directFrom) {
        src = positionsFrom++;
      } else {
        src = &zeroPosition;
        if (posIdsFrom && *posIdsFrom == i) {
          src = positionsFrom++;
          posIdsFrom++;
        }
      }
      if (directTo) {
        dst = positionsTo++;
      } else {
        dst = &zeroPosition;
        if (posIdsTo && *posIdsTo == i) {
          dst = positionsTo++;
          posIdsTo++;
        }
      }
      posFlags = *flags++;
      if (posFlags & Pose::FLAG_POSED) {
        if (posFlags & Pose::FLAG_EASE_POSITION) {
          int z, x, y, deltaX, deltaY, deltaZ;

          x = src->vx;
          y = src->vy;
          z = src->vz;
          deltaX = dst->vx;
          deltaY = dst->vy;
          deltaZ = dst->vz;
          deltaX -= x;
          deltaY -= y;
          deltaZ -= z;

          GTE_MTC2(x, 25);
          GTE_MTC2(y, 26);
          GTE_MTC2(z, 27);
          GTE_MTC2(blend, 8);
          GTE_MTC2(deltaX, 9);
          GTE_MTC2(deltaY, 10);
          GTE_MTC2(deltaZ, 11);
          gte_gpl12();
          GTE_MFC2(x, 9);
          GTE_MFC2(y, 10);
          GTE_MFC2(z, 11);
          dest->vx = x;
          dest->vy = y;
          dest->vz = z;
        } else {
          dest->vx = 0;
          dest->vy = 0;
          dest->vz = 0;
        }
      }
      dest++;
      i++;
    } while (--remaining);
  }
}

/* The last key at or before a time, from key i on. */
int AnimTrack::FindKey(int i, unsigned int time) {
  for (i++; i < m_keyCount && m_keys[i].m_time < time; i++) {
  }
  return i - 1;
}

/* A track started: from the pose given, or the track's first. The call written
 * in both branches: with the argument chosen first (an if or a ternary) GCC
 * neither copies the track to $v1 nor the pose to $a1 ahead of the stores. */
void AnimTrackPlayer::Start(AnimTrack *track, int time, Pose *from) {
  m_start = time;
  m_track = track;
  m_key = 0;
  m_on = 1;
  if (from) {
    m_from.CopyFrom(from);
  } else {
    m_from.CopyFrom(&track->m_keys[0].m_pose);
  }
}

/* A track played to a time: the pose between its two keys, blended in
 * from where it started over the first BLEND_IN_TIME; at its end, its last key.
 */
/* The keys are indexed where they're used (no pointer to the first): a
 * pointer made the first address base + offset, the original's is offset +
 * base as the second's. */
int AnimTrackPlayer::Play(unsigned int now) {
  Pose *pose = &m_pose;
  unsigned int elapsed = now - m_start;
  int key = m_track->FindKey(m_key, elapsed);

  if (elapsed < m_track->m_length) {
    int nextKey = key + 1;
    PoseKey *keys = m_track->m_keys;
    unsigned int blend = ((elapsed - keys[key].m_time) << 12) /
                         (keys[nextKey].m_time - keys[key].m_time);

    if (elapsed < BLEND_IN_TIME) {
      pose->Blend(blend, (Pose *)&keys[key], (Pose *)&keys[nextKey]);
      pose->Blend((elapsed << 12) / BLEND_IN_TIME, &m_from, pose);
    } else {
      pose->Blend(blend, (Pose *)&keys[key], (Pose *)&keys[nextKey]);
    }
  } else {
    pose->CopyFrom(&m_track->m_keys[m_track->m_keyCount - 1].m_pose);
    m_on = 0;
  }
  m_key = key;
  return m_on;
}

void AnimList::Update(int now) {
  AnimObject *object;

  for (object = m_first; object; object = object->m_next) {
    if (object->m_active) {
      if (object->m_player.m_on) {
        object->m_player.Play(now);
      } else if (object->m_loop) {
        object->m_player.Start(&object->m_track, now, 0);
      }
      object->SetPose(&object->m_player.m_pose);
      object->m_pos.Set(object->m_basePos);
      object->m_angles = object->m_baseAngles;
    }
  }
}

/* Each object on: posed under the eye's matrix, then drawn through its
 * pointer to member. */
// a - b, all six loads first
static inline void VecDiff(Vector3 *d, Vector3 *a, Vector3 *b) {
  long ax = a->vx;
  long ay = a->vy;
  long az = a->vz;
  long bx = b->vx;
  long by = b->vy;
  long bz = b->vz;

  ax -= bx;
  ay -= by;
  az -= bz;
  d->vx = ax;
  d->vy = ay;
  d->vz = az;
}

void AnimList::Draw(Camera *camera) {
  AnimObject *object;

  for (object = m_first; object; object = object->m_next) {
    if (object->m_active) {
      Matrix eyeMat, objectMat;
      Vector3 offset;
      Matrix *eyeMatRef;
      Vector3 *objectPos;

      objectMat.Identity();
      ((Vector3 *)camera->m_view.t)->MulFix(object->m_model->m_viewScale);
      eyeMatRef = &eyeMat;
      camera->m_view.Mul(&objectMat, eyeMatRef);
      objectPos = (Vector3 *)objectMat.t;
      VecDiff(&offset, objectPos, (Vector3 *)camera->m_view.t);
      offset.RotateGte((Vector3 *)eyeMat.t);
      ((Anim *)object)->PoseMatrices(eyeMatRef);
      (object->*object->m_draw)(0);
    }
  }
}

static inline void AnglesFromVec(PoseAngles *p, SVector *v) {
  p->m_x = v->vx >> 2;
  p->m_y = v->vy >> 2;
  p->m_z = v->vz >> 2;
}

// The defaults and their users (anim.h; uninitialized: this file's .sbss,
// docs/data_map.md ".bss")
int gPoseDefaultPositionRefs, gPoseDefaultAnglesRefs;
PosePosition gPoseDefaultPosition;
PoseAngles gPoseDefaultAngles;

/* The two defaults set up, the first time. */
void PoseInitDefaults(void) {
  if (++gPoseDefaultPositionRefs == 1) {
    Vector3 v;

    v.Zero();
    gPoseDefaultPosition.FromVector(v);
  }
  if (++gPoseDefaultAnglesRefs == 1) {
    SVector v;

    v.Zero();
    AnglesFromVec(&gPoseDefaultAngles, &v);
  }
}

// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
