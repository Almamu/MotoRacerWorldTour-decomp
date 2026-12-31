#include "langimg/anim.h"
#include "langimg/vecmath.h"
#include <inline_c.h>

/* A channel's tree of positions, its two-bone IK (solved and turned) and its
 * eased offset (AnimChannel), with the lengths and the rounded square root
 * they use: the head of the animations' original object (the old chunk_62's,
 * after the scene layers' files), before Anim's code (anim.cpp)
 * (docs/matching/issue-63-langimg-chunk62.md). */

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
      m_pos += *parentMat->Trans();
    } else {
      m_pos.Set(*m_mat->Trans());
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
