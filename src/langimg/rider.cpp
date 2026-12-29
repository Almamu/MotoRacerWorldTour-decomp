#include "langimg/rider.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/ease.h"
#include "langimg/motor.h"
#include "langimg/race.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "mulshift.h"

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecZero(Vector3 *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

static inline void VecCopy(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

/* The game's code built with GCC 2.91.66
 * (docs/matching/issue-9-langimg-chunk08.md). */

extern "C" {

// What the pose follows: the entry's bike (race.h types RaceEntry::m_bike as
// its view)
#define BIKE08(e) ((CobjetMotoHumain *)(e)->m_bike)

// This chunk's copies of cobjet.h's MatRotationSV and anim.h's PosFromVec
// (docs/decomp.md, "Renaming")
void MatRotationSV_08(MATRIX *a, SVECTOR *v);
void PosFromVec_08(SVECTOR *out, Vector3 *in);
}

// What a pose's angles (anim.h's Pose::m_angles) point at, for
// RiderState::AnimFromInput: its entries (PoseAngles), 10 bits each, the one at
// 0x28 read unsigned
struct Joint08 {
  u8 m_00[0xC];
  int m_0C : 10; // its x
  int m_0C_y : 10;
  int m_0C_z : 10; // bits 20 to 29
  int m_0C_hi : 2;
  u8 m_10[0x18];
  unsigned m_28_lo : 10;
  unsigned m_28_y : 10; // 0x28, bits 10 to 19
  unsigned m_28_z : 10; // bits 20 to 29
  unsigned m_28_hi : 2;
};

// What its positions (m_positions) point at: the entries (PosePosition)
struct JointPos08 {
  u8 m_00[0x18];
  short m_18, m_1A, m_1C; // the fourth PosePosition's x, y, z, read and set as
                          // one point
};

static inline void SVecSet08(SVECTOR *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

static inline void VecZero08(Vector3 *v) { v->vx = v->vy = v->vz = 0; }

// A joint's position, as three shorts
struct SVec08 {
  short vx, vy, vz;
};

static inline void RotY08(MATRIX *m, int a) {
  int cs = gSinCosTable[a & 0xFFF][1];
  int sn = gSinCosTable[a & 0xFFF][0];

  m->m[1][1] = 0x1000;
  m->m[1][0] = 0;
  m->m[0][1] = 0;
  m->m[2][1] = 0;
  m->m[1][2] = 0;
  m->m[0][2] = sn;
  m->m[2][2] = cs;
  m->m[0][0] = cs;
  m->m[2][0] = -sn;
}

static inline void SVecToVec08(Vector3 *d, SVec08 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void SVecCopy08(SVec08 *d, SVECTOR *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecLoad08(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void Look08(CobjetMotoHumain *in, Vector3 *v, MATRIX *m,
                          Vector3 *rr) {
  VecLoad08(v, &in->m_floorNormal);
  RotY08(m, -in->m_ry);
  VecZero(rr);
  VecZero((Vector3 *)m->t);
  VecRotate(m, v, rr);
  VecAdd(rr, (Vector3 *)m->t);
  VecLoad08(v, rr);
}

// The joint's position turned by the bike's angles (without the lean),
// then back by all three
static inline void Place08(RaceEntry *o, CobjetMotoHumain *in, Vector3 *a,
                           SVECTOR *s1, SVECTOR *s2, Vector3 *bb, SVECTOR *sv,
                           MATRIX *m1, MATRIX *m2, Vector3 *cc) {
  Vector3 *t;
  MATRIX *pm;

  SVecToVec08(a, (SVec08 *)&((JointPos08 *)o->m_pose.m_positions)->m_18);
  SVecSet08(s1, 0, in->m_ry, in->m_rz);
  SVecSet08(s2, in->m_rx, in->m_ry, in->m_rz);
  MatRotationSV_08(m1, s1);
  t = &in->m_pos;
  VecZero08((Vector3 *)m1->t);
  VecLoad08((Vector3 *)m1->t, t);
  MatRotationSV_08(m2, s2);
  pm = m2;
  VecZero08((Vector3 *)m2->t);
  VecLoad08((Vector3 *)m2->t, t);
  MatInvert(pm);
  VecRotate(m1, a, bb);
  VecAdd(bb, (Vector3 *)m1->t);
  VecRotate(pm, bb, cc);
  VecAdd(cc, (Vector3 *)m2->t);
  PosFromVec_08(sv, cc);
  SVecCopy08((SVec08 *)&((JointPos08 *)o->m_pose.m_positions)->m_18, sv);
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
void RiderState::AnimRide(RaceEntry *o, Pose *an, int flag) {
  CobjetMotoHumain *in = BIKE08(o);
  Vector3 pos;
  Vector3 z;
  int dt = gTimerFrameMs;
  int speed = in->m_forwardSpeed;
  int lean = in->m_rx;
  int rot = (in->m_groundPitch << 12) / 25736;
  int steer = in->m_rz;
  int slide;
  int on;
  int x, x2, x3b, x4, x5, x6, x7, y7, x8, x9, x10;
  int y3, y4, y10;
  int k;
  int w;
  int amp, n, lim;
  int r;
  int dy;
  int dy2;
  int bl;
  int as;
  unsigned st0;
  int st5;
  int d;
  unsigned st;
  Pose *a0, *a1, *a2;
  Pose *an2;
  Pose *chan;
  unsigned hold;

  slide = 0;
  if (!flag && in->m_human) {
    slide = in->m_brakeSlide != 0;
  }
  on = 0;
  if (flag) {
    on = in->m_steerDir != 0;
  } else if (slide) {
    on = 1;
  }
  if (!on || abs(steer) < 0x80) {
    m_leanChan.m_rate = 0x47A;
    m_leanChan.m_lead = 0x555;
    m_leanChan.m_target = 0;
    m_leanChan.Step(dt);
  } else if (steer > 0x80) {
    m_leanChan.m_rate = 0x47A;
    m_leanChan.m_target = 0x1000;
    m_leanChan.Step(dt);
  } else if (steer < -0x80) {
    m_leanChan.m_rate = 0x47A;
    m_leanChan.m_target = -0x1000;
    m_leanChan.Step(dt);
  }
  x = m_leanChan.m_value;
  k = abs(x);
  if (k > 0x1000) {
    k = 0x1000;
  }
  if (k < 0x800) {
    k *= 2;
    a0 = an2 = &an[2];
    a1 = &an[14];
    a2 = &an[13];
  } else {
    k = (k - 0x800) * 0x1E66 / 4096;
    if (x < 0) {
      a0 = &an[5];
      an2 = &an[2];
      a2 = an2;
      a1 = an2;
    } else {
      a0 = &an[3];
      an2 = &an[2];
      a2 = an2;
      a1 = an2;
    }
  }
  pos = in->m_baseVelocity;
  if (flag) {
    st = m_jumpState;
    st0 = st;
    if ((st == 0 && in->m_onGround) || st == 1 || st == 2) {
      if (st0 == 0 && m_crouchSpeed <= pos.vy) {
        m_jumpState = 1;
        st = 1;
      }
      if (st < 2) {
        x2 = m_crouchSpeed += -(m_crouch * 0x1999) / 4096;
        if (x2 < 0) {
          m_crouchSpeed = x2 + -x2 / 12;
        }
        if (m_jumpState == 1) {
          m_crouch += m_crouchSpeed * dt / 1000;
          if (m_crouch > 0) {
            m_crouch = 0;
          }
        }
      } else {
        m_crouch = m_crouchChan.Step(dt);
      }
      if (m_jumpState == 1) {
        if (m_crouchSpeed >= 0) {
          m_jumpState = 2;
        }
        x2 = m_crouch;
        if (x2 < -0xFFF) {
          m_jumpState = 2;
          m_crouch = -0x1000;
        }
        if (!in->m_onGround) {
          m_jumpState = 2;
        }
        if (m_jumpState == 2) {
          m_crouchChan.Reset(m_crouch);
          m_crouchChan.m_target = 0;
          x2 = 0x555;
          m_crouchChan.m_lead = x2;
          m_crouchChan.m_rate = 0x5C2;
          if (!in->m_onGround) {
            m_crouchChan.m_rate = 0x666;
          }
        }
      } else if (m_jumpState == 2) {
        x2 = m_crouch;
        if (x2 < -0xFFF) {
          m_crouch = -0x1000;
          x2 = m_crouch;
        }
        if (x2 >= -0xF) {
          m_crouch = 0;
          m_jumpState = 3;
        }
      }
    } else if (in->m_onGround) {
      m_crouchSpeed = 0;
      x2 = m_crouch;
      if (x2) {
        m_crouch = x2 + -x2 / 4;
      }
    } else {
      m_jumpState = 0;
      m_crouchSpeed = pos.vy;
      x2 = m_crouch;
      if (x2) {
        m_crouch = x2 + -x2 / 4;
        x2 = m_crouch;
      }
      if (x2 >= -0xF) {
        m_crouch = 0;
      }
    }
    x2 = m_crouch;
    if (in->m_human) {
      m_crouch = x2 + (0x1000 - in->m_crouch.m_value);
    } else {
      m_crouch = x2 + (0x1000 - in->m_slide);
    }
    x3b = m_crouch;
    y3 = x3b < -0x1000 ? -0x1000 : x3b > 0 ? 0 : x3b;
    m_crouch = y3;
  } else {
    m_bounce.vy += -(m_bounceSpeed.vy * 0x1400) / 4096;
    d = m_bounce.vy - pos.vy;
    m_bounce.vy += -d / 512;
    if (d < -0x6000) {
      m_bounce.vy += 500;
    }
    m_bounceSpeed.vy += d * dt / 1000;
    if (m_bounceSpeed.vy < -0x1000) {
      m_bounceSpeed.vy = -0x1000;
      m_bounce.vy = pos.vy;
    } else if (m_bounceSpeed.vy > 0) {
      m_bounceSpeed.vy = 0;
      m_bounce.vy = pos.vy;
    }
  }
  amp = 0x200;
  n = 10;
  m_FC = 0;
  m_F8 = 0;
  lim = 0x100;
  if (!flag) {
    amp = 0x400;
    n = 20;
    lim = 0x200;
  }
  r = 0;
  if (in->m_onGround) {
    int sp = in->m_forwardSpeed;

    if (sp >= 0x1000) {
      r = Rand(1) * amp / 32767;
      if (sp < n << 12) {
        r = r * sp / n / 4096;
      }
    }
  }
  m_shake = x4 = (m_shake + r) / 2;
  if (x4 < -lim) {
    y4 = -lim;
  } else if (x4 <= lim) {
    y4 = x4;
  } else {
    y4 = lim;
  }
  m_shake = y4;
  if (in->m_onGround) {
    x5 = 0x800;
    x5 -= lean > 0 ? lean << 3 : lean * 8;
    m_leanWeight = m_leanWeight * 3 / 4 + x5 / 4;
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
  x6 = m_leanWeight;
  w = x6 < 0 ? 0 : x6 > 0x1000 ? 0x1000 : x6;
  chan = &o->m_pose;
  PoseBlend4(chan, k, w, a0, a1, a2, a0);
  if (flag) {
    m_crouchWeight = -m_crouch * 2;
  } else {
    m_crouchWeight = -m_bounceSpeed.vy;
  }
  if (in->m_human) {
    CobjetMotoHumain *b = BIKE08(o);

    if (in->m_motorKind == 3) {
      m_crouchWeight -= b->m_crouchRate / 2;
    } else {
      m_crouchWeight -= b->m_crouchRate / 3;
    }
  } else {
    m_crouchWeight -= BIKE08(o)->m_leanExtra / 3;
  }
  x7 = m_crouchWeight;
  y7 = x7 < 0 ? 0 : x7 > 0x1000 ? 0x1000 : x7;
  m_crouchWeight = y7;
  PoseBlend4(chan, y7, w, &an[12], chan, chan, &an[11]);
  o->m_curPose = chan;
  dy = 0;
  z.vx = z.vy = z.vz = 0;
  if (m_leanWeight > 0x1000) {
    x8 = (m_leanWeight - 0x1000) / 8 >> 2;
    if (flag) {
      if (x8 > 22) {
        x8 = 22;
      }
    } else if (x8 > 22) {
      x8 = (x8 - 22) / 2 + 22;
    }
    ((Joint08 *)o->m_pose.m_angles)->m_0C = x8;
  } else if (m_leanWeight < 0) {
    x8 = m_leanWeight / 8 >> 2;
    if (flag && x8 < -20) {
      x8 = -20;
    }
    ((Joint08 *)o->m_pose.m_angles)->m_0C = x8;
  }
  if (flag) {
    if (m_leanWeight > 0x800) {
      dy = -abs((m_leanWeight - 0x800) / 8) >> 4;
    }
  } else {
    dy = -(abs(lean) >> 4);
  }
  x9 = m_shake;
  if (flag) {
    x9 -= 0x100;
  } else {
    x9 -= 0x200;
  }
  dy2 = dy + (x9 >> 4);
  do {
    st5 =
        0; // the do { } while (0) schedules it after dy's sum, as the original
  } while (0);
  if (!flag) {
    st5 = -steer / 3;
  }
  if (in->m_onGround) {
    m_twist = m_twist * 2 / 3 + st5 / 3;
  } else if (flag) {
    m_twist = m_twist * 15 / 16 + st5 / 16;
  } else {
    m_twist = m_twist * 31 / 32 + st5 / 32;
  }
  x10 = steer - m_lastSteer;
  if (flag) {
    x10 *= 2;
    m_twist -= x10;
  } else if (abs(x10) >= 3) {
    if (x10 * steer > 0) {
      x10 *= 2;
      m_twist -= x10;
    } else {
      m_twist -= x10;
    }
  }
  x10 = m_twist;
  y10 = x10 < -0x555 ? -0x555 : x10 > 0x555 ? 0x555 : x10;
  m_twist = y10;
  ((Joint08 *)o->m_pose.m_angles)->m_0C_z += -y10 >> 2;
  m_lastSteer = steer;
  {
    JointPos08 *q = (JointPos08 *)o->m_pose.m_positions;
    int px = q->m_18;
    int py = dy2 + q->m_1A;
    int pz = q->m_1C;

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
      do {
        px = m_jointMinX;
      } while (0);
    }
    if (!flag && py < m_jointMinY) {
      py = m_jointMinY;
    }
    if (pz < m_jointMinZ) {
      pz = m_jointMinZ;
    }
    ((JointPos08 *)o->m_pose.m_positions)->m_18 = px;
    ((JointPos08 *)o->m_pose.m_positions)->m_1A = py;
    ((JointPos08 *)o->m_pose.m_positions)->m_1C = pz;
  }
  as = abs(speed);
  hold = 0;
  if (in->m_human) {
    if (in->m_onGround == 3 && as < m_holdSpeed &&
        in->m_moveSpeed < m_holdSpeed && abs(rot) < m_holdTurn) {
      hold = !in->m_throttleHeld;
    }
    if (BIKE08(o)->m_crouchRate) {
      hold = 0;
    }
  } else if (in->m_onGround == 3 && as < m_holdSpeed &&
             in->m_moveSpeed < m_holdSpeed && abs(rot) < m_holdTurn) {
    hold = 1;
  }
  if (o->m_flagBytes[1] == 1) {
    hold = 1;
  }
  if (hold) {
    unsigned t = 0xFA;

    if (in->m_motorKind == 3) {
      t = 0x578;
    }
    if (t < (u32)m_stillTime) {
      m_lookBlend -= gTimerFrameMs * 11;
      if (m_lookBlend < 0) {
        m_lookBlend = 0;
      }
      if (m_lookSide == 0) {
        Vector3 v;
        MATRIX m;
        Vector3 rr;

        Look08(in, &v, &m, &rr);
        if (v.vx > 0x100) {
          m_lookSide = -1;
        } else {
          m_lookSide = 1;
        }
      }
    }
    {
      int t = gTimerFrameMs;

      m_stillTime += t;
    }
  } else {
    if (m_gestureHeld) {
      m_lookBlend += gTimerFrameMs * 6;
    } else {
      m_lookBlend += gTimerFrameMs * 18;
    }
    if (m_lookBlend > 0x1000) {
      m_lookBlend = 0x1000;
      m_lookSide = 0;
    }
    m_stillTime = 0;
  }
  if (m_gestureMs == 0 && o->m_playerIndex * 200 + 0xA28 < gTimerGameTime &&
      o->m_flagBytes[1] == 1) {
    m_gestureOn = 1;
  }
  if (in->m_motorKind == 3) {
    o->Penalty(m_lookBlend);
  }
  bl = m_lookBlend;
  if (bl < 0x1000) {
    if (m_gestureHeld) {
      if (bl < 0x800) {
        PoseBlend(chan, bl * 2, &an[15], an2);
      } else {
        PoseBlend(chan, (bl - 0x800) * 2, an2, chan);
      }
    } else if (m_gestureOn) {
      {
        int t = gTimerFrameMs;

        m_gestureMs += t;
      }
      if (m_gestureMs > 1000) {
        bl = 0x1000;
        m_gestureHeld = 1;
      } else {
        bl = (m_gestureMs << 12) / 1000;
      }
      PoseBlend(chan, bl, &an[8], &an[15]);
    } else if (m_lookSide < 0) {
      PoseBlend(chan, bl, &an[7], chan);
    } else {
      PoseBlend(chan, bl, &an[8], chan);
    }
    o->m_curPose = chan;
    if (!m_gestureHeld) {
      Vector3 a;
      SVECTOR s1;
      SVECTOR s2;
      Vector3 bb;
      SVECTOR sv;
      MATRIX m1;
      MATRIX m2;
      Vector3 cc;

      ((Joint08 *)o->m_pose.m_angles)->m_0C -= lean >> 2;
      Place08(o, in, &a, &s1, &s2, &bb, &sv, &m1, &m2, &cc);
    }
  } else if (o->m_flagBytes[1] != 1) {
    m_gestureHeld = 0;
    m_gestureOn = 0;
  }
}

/* What it took (docs/matching/issue-9-langimg-chunk08.md): abs() (MIPS's
 * abssi2 is one insn, so the /24's constant is scheduled above it), the
 * translation read whole before it's stored (VecLoad08), the animations'
 * two addresses taken before the steering (r1, r2), st * 12 in a local,
 * the clamp's arms on a copy (t), the joint's position read before the
 * offsets are added, the pointer pd, the calls through two inlines (Mat08,
 * Xform08) so &m and &a aren't kept in saved registers, and the angles' z
 * in zz (a short), which the joint's z reuses later: a pseudo live across
 * blocks, so global alloc places it after the block's locals. */

// A point turned by a matrix and moved by its translation (as Look08)
static inline void Xform08(MATRIX *m, Vector3 *v, Vector3 *r) {
  VecRotate(m, v, r);
  VecAdd(r, (Vector3 *)m->t);
}

// The matrix of three angles, through an inline: the matrix's address goes
// to MatRotationSV_08 straight, not kept for the later uses of &m
static inline void Mat08(MATRIX *m, SVECTOR *s) { MatRotationSV_08(m, s); }

/* The rider's pose from the input: the lean (m_70, 0x149's flag) blends
 * the channel at 0x68; the input's angles make a matrix that turns m_18
 * and m_24 (their difference scaled by m_132 kept in d); the steering
 * (m_74) follows m_5C, which picks the left or right animation; the joint's
 * angles in the entry's pose (m_pose) are set from the input and its position
 * moved by d, clamped to m_126..m_130; the channel at 0xD8 then blends m_134
 * in. */
void RiderState::AnimFromInput(RaceEntry *o, Pose *an) {
  CobjetMotoHumain *in = BIKE08(o);
  SVECTOR ang;
  MATRIX m;
  MATRIX m2;
  Vector3 a;
  Vector3 b;
  Vector3 c;
  Vector3 d;
  Vector3 e;
  Vector3 z;
  int lean;
  int speed;
  int w;
  int k;
  int st;
  int dt;
  int v;
  Pose *anim;
  JointPos08 *q;
  int x, y, zz;
  Pose *r1;
  Pose *r2;

  k = abs(in->m_forwardSpeed);
  speed = k;
  k /= 24;
  lean = in->m_rx;
  if (k > 0x1000) {
    k = 0x1000;
  }
  if (in->m_throttleHeld) {
    m_throttleChan.m_target = k;
    m_throttleChan.m_rate = 0x3D7;
    m_throttleChan.m_lead = 0x333;
  } else {
    m_throttleChan.m_target = 0;
    m_throttleChan.m_rate = 0x666;
    m_throttleChan.m_lead = 0x800;
  }
  m_throttleChan.Step(gTimerFrameMs);
  w = m_throttleChan.m_value;
  if (w > 0x1000) {
    w = 0x1000;
  }
  if (w < 0) {
    w = 0;
  }
  st = in->m_rz;
  zz = (short)st;
  SVecSet08(&ang, in->m_rx, in->m_ry, zz);
  Mat08(&m, &ang);
  VecZero08((Vector3 *)m.t);
  VecLoad08((Vector3 *)m.t, &in->m_pos);
  m2 = m;
  MatInvert(&m2);
  Xform08(&m2, &m_lastBikePos, &a);
  VecNegTo(&b, &a);
  VecSubTo(&c, &b, &m_lastMove);
  {
    Vector3 *pd = &d;
    VecNegTo(&e, &b);
    VecDivTo(pd, &e, m_bounceScale);
    VecZero(&z);
    Xform08(&m, &z, &e);
    VecCopy(&m_lastBikePos, &e);
    VecCopy(&m_lastMove, &b);
  }
  dt = gTimerFrameMs;
  r1 = &an[1];
  r2 = &an[2];
  if (in->m_human) {
    {
      int u = st * 12;
      m_twist = m_twist * 3 / 4 + u / 4;
    }
    m_twist -= (st - m_lastSteer) * 6;
  }
  m_lastSteer = st;
  {
    int u = m_twist;
    int t = u;
    v = u < -0x1000 ? -0x1000 : t <= 0x1000 ? u : 0x1000;
  }
  anim = &an[3];
  if (v < 0) {
    anim = &an[5];
  }
  v = abs(v);
  PoseBlend4(&o->m_pose, v, w, anim, r1, r2, anim);
  o->m_curPose = &o->m_pose;
  ((Joint08 *)o->m_pose.m_angles)->m_28_z = st / 12;
  ((Joint08 *)o->m_pose.m_angles)->m_28_y = st / 10;
  q = (JointPos08 *)o->m_pose.m_positions;
  x = q->m_18;
  y = q->m_1A;
  zz = q->m_1C;
  x += d.vx;
  y += d.vy;
  zz += d.vz;
  if (lean > 0) {
    ((Joint08 *)o->m_pose.m_angles)->m_0C -= lean * m_leanTurnPos >> 14;
  } else {
    ((Joint08 *)o->m_pose.m_angles)->m_0C -= lean * m_leanTurnNeg >> 14;
    y -= lean * m_leanShiftY >> 10;
    zz -= lean * m_leanShiftZ >> 10;
  }
  if (m_jointMaxX < x) {
    x = m_jointMaxX;
  }
  if (m_jointMaxY < y) {
    y = m_jointMaxY;
  }
  if (m_jointMaxZ < zz) {
    zz = m_jointMaxZ;
  }
  if (x < m_jointMinX) {
    x = m_jointMinX;
  }
  if (y < m_jointMinY) {
    y = m_jointMinY;
  }
  if (zz < m_jointMinZ) {
    zz = m_jointMinZ;
  }
  ((JointPos08 *)o->m_pose.m_positions)->m_18 = x;
  ((JointPos08 *)o->m_pose.m_positions)->m_1A = y;
  ((JointPos08 *)o->m_pose.m_positions)->m_1C = zz;
  if (speed < 0x1000 && !in->m_throttleHeld) {
    m_movingChan.m_target = 0;
    m_movingChan.m_rate = 0x4CC;
    {
      int t = gTimerFrameMs;
      m_stillTime += t;
    }
  } else {
    m_movingChan.m_target = 0x1000;
    m_movingChan.m_rate = 0x266;
    m_stillTime = 0;
  }
  m_movingChan.Step(dt);
  PoseBlend(&o->m_pose, m_movingChan.m_value, &an[11], &o->m_pose);
}

/* Holds a pose while the input stays small, for m_holdMs; or blends
 * towards the side the input leans to. */
void RiderState::AnimHold(RaceEntry *o, Pose *a) {
  CobjetMotoHumain *in = BIKE08(o);
  int x = in->m_forwardSpeed;
  int y = in->m_rx;

  if (m_holding || (IABS(x) < m_holdSpeed && IABS(y) < m_holdTurn)) {
    if (!m_holding) {
      int now = gTimerGameTime;

      m_holding = 1;
      m_holdUntil = now + m_holdMs;
    } else if ((u32)gTimerGameTime > m_holdUntil) {
      m_holding = 0;
    }
    PoseCopy(&o->m_pose, &a[7]);
  } else {
    int lean = in->m_rz;
    int t = (abs(lean) << 12) / m_leanRange;

    if (t > 0x1000) {
      t = 0x1000;
    }
    if (lean < 0) {
      PoseBlend(&o->m_pose, t, &a[1], &a[5]);
    } else {
      PoseBlend(&o->m_pose, t, &a[1], &a[3]);
    }
  }
  do {
    o->m_curPose = &o->m_pose;
  } while (0);
}

int RiderState::Reset() {
  Vector3 z;

  VecZero(&z);
  m_holding = 0;
  m_10 = 0;
  m_holdUntil = 0;
  VecCopy(&m_lastBikePos, &z);
  VecZero(&z);
  VecCopy(&m_lastMove, &z);
  VecZero(&m_bounce);
  VecZero(&m_bounceSpeed);
  m_leanWeight = 0;
  m_crouch = 0;
  m_lastLean = 0;
  m_lastSteer = 0;
  m_twist = 0;
  m_crouchSpeed = 0;
  m_jumpState = 2;
  m_leanChan.Reset(0);
  m_BC.Reset(0);
  m_movingChan.Reset(0);
  m_crouchChan.Reset(0);
  m_throttleChan.Reset(0);
  m_shake = 0;
  m_F8 = 0;
  m_FC = 0;
  m_100 = 0;
  m_crouchWeight = 0;
  m_108 = 0;
  m_stillTime = 0xFB;
  m_lookBlend = 0;
  m_lookSide = 0;
  m_gestureHeld = 0;
  m_gestureOn = 0;
  m_gestureMs = 0;
  return 1;
}

void func_80022CCC(RiderState *p, int v) {}

void MatRotationSV_08(MATRIX *a, SVECTOR *v) {
  MatRotation(a, v->vx, v->vy, v->vz);
}

void PosFromVec_08(SVECTOR *out, Vector3 *in) {
  short *s = (short *)in;
  int x = s[0];
  int y = s[2];
  int z = s[4];

  out->vx = x;
  out->vy = y;
  out->vz = z;
}
