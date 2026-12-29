#include "langimg/bike.h"
#include "common.h"
#include "langimg/anim.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/cockpit.h"
#include "langimg/collision.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/motobase.h"
#include "langimg/motor.h"
#include "langimg/race.h"
#include "langimg/racepanel.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/trackvis.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"

/* The bike file (docs/source_files.md), GCC 2.91.66, -G8, split addresses,
 * -fmove-all-movables -fwritable-strings: from VecPerpY (after the rider's
 * animation's deferred inlines) to MatRotationSV_17, its deferred inline.
 * First the vectors and the motor (the old chunk_08b, chunk_08's tail), whose
 * functions go on across the old 8 KB cut (Motor::Torque, then
 * Motor::SpeedToRpm), then the old chunk_09 to chunk_12, chunk_12b, and
 * chunk_12c to chunk_17's head (docs/matching/issue-9-langimg-chunk08.md,
 * issue-10-langimg-chunk09.md).
 */

/* The vector turned a quarter about y, in the plane. */
Vector3 *VecPerpY(Vector3 *out, Vector3 *in) {
  int z = in->vz;

  out->vy = 0;
  out->vx = z;
  out->vz = -in->vx;
  return out;
}

void VecTurnSide(Vector3 *v, int shift, int a, int b) {
  Vector3 t;
  int one;

  VecPerpY(&t, v);
  one = 1 << shift;
  VecScaleToLength(&t, one, shift);
  VecMulShift(&t, a << (shift - b), shift);
  VecAdd(v, &t);
  VecScaleToLength(v, one, shift);
}

/* Turns v by up to 0.3 (as 4.12) about y and about its side, each angle
 * clamped and with its own fraction bits; v renormalized if it turned.
 * The first angle is also kept in b, which the test reads. The bike passes
 * a third angle and its fraction bits (c, cs), unused. */
void VecTurnLimited(Vector3 *v, int shift, int a, int as, int b, int bs, int c,
                    int cs) {
  Vector3 t, u;
  int la = 0x4CC;
  int lb;
  int still;
  int cb, ca;

  if (bs > 12) {
    la <<= bs - 12;
  } else if (bs < 12) {
    la >>= 12 - bs;
  }
  lb = 0x4CC;
  if (as > 12) {
    lb <<= as - 12;
  } else if (as < 12) {
    lb >>= 12 - as;
  }
  if (b < -la) {
    cb = -la;
  } else if (b <= la) {
    cb = b;
  } else {
    cb = la;
  }
  b = cb;
  if (a < -lb) {
    ca = -lb;
  } else if (a <= lb) {
    ca = a;
  } else {
    ca = lb;
  }
  still = 1;
  if (b) {
    VecPerpY(&t, v);
    VecScaleToLength(&t, 1 << shift, shift);
    VecMulShift(&t, cb << (shift - bs), shift);
    VecAdd(v, &t);
    still = 0;
  }
  if (ca) {
    VecPerpY(&t, v);
    VecCrossShiftCall(&u, &t, v, shift);
    VecScaleToLength(&u, 1 << shift, shift);
    VecMulShift(&u, ca << (shift - as), shift);
    VecAdd(v, &u);
    still = 0;
  }
  if (!still) {
    VecScaleToLength(v, 1 << shift, shift);
  }
}

/* The cross product's y, in fixed point with s fraction bits. */
int VecCrossYShift(Vector3 *a, Vector3 *b, int s) {
  return MULSHIFT(a->vz, b->vx, s) - MULSHIFT(a->vx, b->vz, s);
}

/* v's y on the plane through 0 with normal n, 4.12. */
void PlaneY(Vector3 *v, Vector3 n) {
  int y = 0;

  if (n.vy) {
    int a = MULSHIFT(v->vx, n.vx, 12);

    y = a + MULSHIFT(v->vz, n.vz, 12);
    y = -((y << 12) / n.vy);
  }
  v->vy = y;
}

/* As PlaneY, with 26 fraction bits. */
void PlaneY26(Vector3 *v, Vector3 n) {
  int y = 0;

  if (n.vy) {
    int a = MULSHIFT(v->vx, n.vx, 26);

    y = a + MULSHIFT(v->vz, n.vz, 26);
    y = -MathShlDiv(y, 26, n.vy);
  }
  v->vy = y;
}

/* v scaled to the length len. */
void VecScaleToLength(Vector3 *v, int len, int shift) {
  int l = VecLength64(v);

  if (l) {
    int f = MathShlDiv(len, shift, l);

    v->vx = MULSHIFT(v->vx, f, shift);
    v->vy = MULSHIFT(v->vy, f, shift);
    v->vz = MULSHIFT(v->vz, f, shift);
  }
}

/* The motor's derived constants, from its definition: two moments
 * (m_pitchInertia and m_F0, from m_bodyLength and m_cogOffset by m_mass),
 * halves and tenths of a few others, the wheel's circumference and its
 * inverse (from m_wheelRadius), the inertias, the curve's two lines (from
 * m_power0, m_peakPower at m_peakRpm and m_powerRedline at m_redline); then
 * the gears (Motor::SetUpshifts). */
void Motor::Init() {
  int mass = m_mass;
  int a = m_bodyLength * mass;
  int b;
  int r;
  int c;

  m_halfPi = 0x1921;
  m_pitchInertia = MULSHIFT(a, m_bodyLength, 12) / 12;
  m_pitchInertia += MULSHIFT((int)m_cogHeight, (int)m_cogHeight, 12);
  b = mass * m_cogOffset;
  m_pitchInertia += MULSHIFT(b, m_cogOffset, 12);
  m_F0 = MULSHIFT(a, m_bodyLength, 12) / 12;
  m_F0 += MULSHIFT(b, m_cogOffset, 12);
  r = m_wheelRadius;
  c = r * 25734;
  m_halfWheelbase = m_wheelbase / 2;
  m_gravity = m_gravityG * 98 / 10;
  m_frontTravelHalf = m_frontTravelRange / 2;
  m_rearTravelHalf = m_rearTravelRange / 2;
  m_invCircumference = 0x1000000 / (c / 4096);
  m_speedPerRpm = MULSHIFT(0x3243000, r, 12) / 60;
  m_rearWheelInertia = m_rearRadius * m_rearRadius / 4096 * 4 / 3;
  m_massInertia = MULSHIFT(mass, r * r, 12);
  m_powerLo = m_power0;
  m_powerLoSlope = ((m_peakPower - m_power0) << 12) / m_peakRpm;
  m_powerHiSlope = (m_powerRedline - m_peakPower) << 12;
  m_powerHiSlope /= m_redline - m_peakRpm;
  m_powerHi = m_powerRedline - MULSHIFT(m_powerHiSlope, m_redline, 12);
  SetUpshifts();
}

int Motor::WheelForce(int x, int i) {
  return MULSHIFT(x, MULSHIFT(m_ratio[i], 0xE66000 / m_wheelRadius, 12), 24);
}

/* A motor's torque at x rpm (clamped to the idle): the rpm scaled by the
 * redline, the power curve's low or high segment at it, then divided by the
 * scaled rpm. The first multiply's 12 is a literal; the other three share s,
 * set in both arms of the segment's test: reorg then puts one copy in the
 * test's delay slot, where the original loads its second 12 (group D29). The
 * sum is a variable of its own (z, not y += ...: the original's sum is in the
 * product's register) and the divisor is computed before the last multiply's z
 * << 12. */
u32 Motor::Torque(int x) {
  int a, k, y, z;
  register int b asm(
      "$6"); // the copy of a in the original's $a2: a then takes $a3
  int s;

  if (x < m_idle) {
    x = m_idle;
  }
  {
    // A register of its own: else combine folds the load into the asm as a
    // (mem) operand, and reload loads it into a register the original doesn't
    // use.
    register int rl asm("$8") = m_redline;

    a = MULSHIFT(x, rl, 12);
  }
  b = a;
  {
    register int pk asm("$2") =
        m_peakRpm; // the original's $v0 (the slt's output)

    if (b < pk) {
      s = 12;
      k = m_powerLoSlope;
      y = m_powerLo;
    } else {
      s = 12;
      k = m_powerHiSlope;
      y = m_powerHi;
    }
  }
  z = y + MULSHIFT(b, k, s);
  {
    register u32 q asm("$6") =
        MULSHIFT(a << 12, 0x1AC, s); // the original's $a2
    u32 d = 0x80000000u / q;

    return (u32)MULSHIFT(z << 12, d, s) >> 7;
  }
}

/* The old chunk_09, from Motor::SpeedToRpm: the motor's last functions, then
 * the bike (CobjetMotoHumain; docs/matching/issue-10-langimg-chunk09.md). */

extern "C" {
// chunk_17's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_17_own(MATRIX *m, SVECTOR *rot) asm("MatRotationSV_17");
// Codegen: bike.h's VecPerpY declared void, as this file's original saw it (it
// returns out); declared so, its callers' registers change
void VecPerpYV(Vector3 *out, Vector3 *in) __asm__("VecPerpY");
void VecCrossShiftCallV(Vector3 *out, Vector3 *a, Vector3 *b,
                        int shift) __asm__("VecCrossShiftCall");
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopy(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecZero(Vector3 *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

// chunk_15's CobjetMotoHumain::SetFrameTime: the speed and its fractions
static inline void SetSpeed09(CobjetMotoHumain *b, short v) {
  b->m_frameMs = v;
  b->m_dt = (b->m_frameMs << 12) / 1000;
  b->m_dt2 = (b->m_frameMs << 13) / 1000;
}

static inline void SetVec(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

static inline void SetTrans(MATRIX *m, Vector3 *v) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;

  m->t[0] = x;
  m->t[1] = y;
  m->t[2] = z;
}

// A matrix copied three words, two, then three at a time, each word its own
// variable (as chunk_43's MatCopy43: one reused gets other registers)
static inline void MatCopy(MATRIX *d, MATRIX *s) {
  int *q = (int *)s;
  int *p = (int *)d;
  int x0 = q[0];
  int x1 = q[1];
  int x2 = q[2];
  int x3, x4, x5, x6, x7;

  p[0] = x0;
  p[1] = x1;
  p[2] = x2;
  x3 = q[3];
  x4 = q[4];
  p[3] = x3;
  p[4] = x4;
  x5 = q[5];
  x6 = q[6];
  x7 = q[7];
  p[5] = x5;
  p[6] = x6;
  p[7] = x7;
}

static inline void VecCopyF(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

static inline void FrameCopy(CollPos *d, CollPos *s) {
  d->m_face = s->m_face;
  d->m_lastFace = s->m_lastFace;
  VecCopy(&d->m_pos, &s->m_pos);
}

/* The engine speed (of the redline, 4.12) at a road speed x in a gear (0 when
 * stopped). */
int Motor::SpeedToRpm(int x, int gear) {
  if (x <= 0) {
    return 0;
  }
  x = MULSHIFT(x, m_invCircumference, 12);
  x = MULSHIFT(x, m_ratio[gear], 12);
  return x * 60 / m_redline;
}

int Motor::RpmToSpeed(int x, int gear) {
  int a = x * m_redline;
  int b = (m_speedPerRpm << 12) / m_ratio[gear];

  return MULSHIFT(a, b, 23);
}

/* Each of the 6 gears' road speed at the redline, 0 for the gears it doesn't
 * have. */
void Motor::GearTopSpeeds(int *out) {
  int i;

  for (i = 0; i < 6; i++) {
    int v = 0;

    if (i < m_gears) {
      v = RpmToSpeed(0x1000, i);
    }
    out[i] = v;
  }
}

/* The road speeds to shift up at: stepping the speed up, the point where
 * the next gear pulls harder than this one, or where this one reaches the
 * redline (0xFF0 of it at most). The top speed is higher in a mode. */
void Motor::SetUpshifts() {
  int top, i, x, prev, g;
  int *p;

  if (m_gears < 2 || !m_ratio[0]) {
    return;
  }
  top = m_topSpeed;
  if (gGameCheats & 4) {
    top += 0xE000;
  }
  for (i = 0; i < 6; i++) {
    m_upshift[i] = top;
  }
  prev = 0;
  g = 0;
  x = 0;
  if (x >= top) {
    return;
  }
  /* Set after the first test: that's where the original spills it. */
  p = m_upshift;
  for (; x < top; x += 0x4CC) {
    int w = SpeedToRpm(x, g);
    int found = 0;
    int at = 0;

    if (w >= 0x1000) {
      found = 1;
      do {
        at = prev;
        if (SpeedToRpm(at, g) > 0xFF0) {
          at = RpmToSpeed(0xFF0, g);
        }
      } while (0);
    } else if (WheelForce(Torque(w), g) <
               WheelForce(Torque(SpeedToRpm(x, g + 1)), g + 1)) {
      found = 1;
      at = prev;
    }
    prev = x;
    if (found) {
      *p++ = at;
      if (++g >= m_gears - 1) {
        return;
      }
    }
  }
}

/* The run's measures from its speeds (Motor::SimAccel's, every dt ms): when it
 * reached each speed and distance (between two steps, at the acceleration),
 * the time spent in the range, and its top speed. The motor isn't read. */
int Motor::RunStats(int *spd, int dt, int n, MotorStats *s) {
  int prev = 0;
  int t = 0;
  int dist = 0;
  int prevd = 0;
  int i;

  s->m_speed1Time = 0;
  s->m_speed2Time = 0;
  s->m_dist1Time = 0;
  s->m_dist1Speed = 0;
  s->m_dist2Time = 0;
  s->m_dist2Speed = 0;
  s->m_rangeTime = 0;
  s->m_topSpeedTime = 0;
  s->m_topSpeed = 0;
  for (i = 0; i < n; i++) {
    int v = spd[i];
    int k, mph;

    dist += v * dt / 1000;
    k = SpeedInUnits(v);
    mph = gSpeedUnits;
    if (!s->m_speed1Time && k >= s->m_speed1) {
      int a = (v - prev) * 1000 / dt;
      int to;

      s->m_speed1Time = t;
      if (mph) {
        to = s->m_speed1 * 40960 / 36;
      } else {
        to = s->m_speed1 * 155648 / 85;
      }
      s->m_speed1Time -= (v - to) * 1000 / a;
    }
    if (!s->m_speed2Time && k >= s->m_speed2) {
      int a = (v - prev) * 1000 / dt;
      int to;

      s->m_speed2Time = t;
      if (mph) {
        to = s->m_speed2 * 40960 / 36;
      } else {
        to = s->m_speed2 * 155648 / 85;
      }
      s->m_speed2Time -= (v - to) * 1000 / a;
    }
    if (k >= s->m_rangeLo && k < s->m_rangeHi) {
      s->m_rangeTime += dt;
    }
    if (s->m_dist1Time <= 0 && dist / 4096 >= s->m_dist1) {
      int a = (dist - prevd) * 1000 / dt;

      s->m_dist1Time = t;
      s->m_dist1Speed = v;
      s->m_dist1Time = t - (dist - (s->m_dist1 << 12)) * 1000 / a;
    }
    if (s->m_dist2 && s->m_dist2Time <= 0 && dist / 4096 >= s->m_dist2) {
      int a = (dist - prevd) * 1000 / dt;

      s->m_dist2Time = t;
      s->m_dist2Speed = v;
      s->m_dist2Time = t - (dist - (s->m_dist2 << 12)) * 1000 / a;
    }
    if (s->m_topSpeed < v) {
      s->m_topSpeed = v;
      s->m_topSpeedTime = t;
    }
    t += dt;
    prev = v;
    prevd = dist;
  }
  return 1;
}

/* The speed after each of n steps of dt from a standstill, full throttle
 * and shifting up at the upshift points: the motor's force less the drag
 * (the speed squared) and rolling resistance, over the mass. Returns the
 * last. */
int Motor::SimAccel(int *out, int dt, int n) {
  int top = m_topSpeed;
  int i, g, rpm, v;

  if (gGameCheats & 4) {
    top += 0xE000;
  }
  i = 0;
  g = 0;
  rpm = 0;
  v = 0;
  for (; i < n; i++) {
    int f = WheelForce(Torque(rpm), g);
    int d =
        MULSHIFT(MULSHIFT(v, v, 12), m_drag, 12) / 4096 + m_rollingResistance;

    v += ((((f - d) * dt) << 12) / 1000) / m_mass;
    if (v > top) {
      v = top;
    }
    rpm = SpeedToRpm(v, g);
    if (rpm > 0x1000 || v >= m_upshift[g]) {
      if (g >= m_gears - 1) {
        if (rpm > 0x1000) {
          rpm = 0x1000;
          v = RpmToSpeed(0x1000, g);
        }
      } else {
        g++;
        rpm = SpeedToRpm(v, g);
      }
    }
    out[i] = v;
  }
  return v;
}

/* The constructor: MotoBase's, the vtable, the members' (the eases, the wheels'
 * collision positions), its fields. */
CobjetMotoHumain::CobjetMotoHumain() {
  m_human = 1;
  m_5A = 0;
  m_yaw = 0;
  m_lastState = new MotoState;
  m_state = new MotoState;
  m_nextState = new MotoState;
  m_motor = 0;
  this->StateClear(m_lastState);
  this->StateClear(m_state);
  this->StateClear(m_nextState);
  m_automatic = 1;
  m_spinTime = 0;
  m_topSpeed = 0xA000;
  m_leanStepped = 0;
  m_cheatLean = 0;
  m_leanStepHeld = 0;
  m_sideLook = 0;
  m_shiftHeld = 0;
  m_crouchForced = 0;
  m_time100 = 0;
  m_time400m = 0;
  m_speed400m = 0;
}

/* The bike's top engine speed (higher in a mode, higher again in race
 * state 7) and gearing from its motor. */
void CobjetMotoHumain::SetMotor() {
  Motor *m = m_motor;

  m_topSpeed = m->m_topSpeed;
  if (gGameCheats & 4) {
    m_topSpeed = m->m_topSpeed + 0xE000;
    if (gRace && gRace->m_race->m_settings->m_discipline == 7) {
      m_topSpeed = m->m_topSpeed + 0x1E000;
    }
  }
  m_motorKind = m_motor->m_kind;
  if (m_motorKind == 3) {
    m_gearTopSpeed = m_topSpeed;
  } else {
    m_gearTopSpeed = m_motor->RpmToSpeed(0x1000, m_motor->m_gears - 1);
  }
  m_gearTopSpeed = m_topSpeed;
  m_tractionLimit = MULSHIFT(m_motor->m_traction, m_motor->m_mass * 10, 12);
  m_gear = 0;
  m_engineSpeed = m_clutchRevs = m_motor->m_idle;
}

/* The destructor: the vtable, the three states freed, then the members' and
 * MotoBase's. */
CobjetMotoHumain::~CobjetMotoHumain() {
  if (m_lastState) {
    delete m_lastState;
    m_lastState = 0;
  }
  if (m_state) {
    delete m_state;
    m_state = 0;
  }
  if (m_nextState) {
    delete m_nextState;
    m_nextState = 0;
  }
}

/* The matrix as an inline function (its locals recomputed), the angles
 * through int parameters, the transform through an inline taking &w, the
 * copies all loads first, VecCrossShiftCall and VecPerpY called through
 * void declarations (as this caller saw them), and VecRotate
 * declared returning its output, as chunk_67 defines it (the last two
 * registers). */
/* The bike's matrix from its three angles (y, then x, then z) and its
 * position: its heading the matrix's z (4.26), its side and up from it. */
// A matrix's translation
static inline long *MatTrans09(MATRIX *m) { return m->t; }

// out = m * v, translation included
static inline void Transform09(MATRIX *m, Vector3 *v, Vector3 *out) {
  VecRotate(m, v, out);
  VecAdd(out, (Vector3 *)m->t);
}

static inline void SetVec09(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

// A turn about y by ang into m (its translation cleared)
static inline void RotY09(MATRIX *m, SVECTOR *r, int ang) {
  r->vx = 0;
  r->vy = ang;
  r->vz = 0;
  MatRotationSV_17_own(m, r);
  m->t[0] = m->t[1] = m->t[2] = 0;
}

// A turn about x by ang into m (its translation cleared)
static inline void RotX09(MATRIX *m, SVECTOR *r, int ang) {
  r->vy = 0;
  r->vz = 0;
  r->vx = ang;
  MatRotationSV_17_own(m, r);
  m->t[0] = m->t[1] = m->t[2] = 0;
}

// A turn about z by ang into m (its translation cleared)
static inline void RotZ09(MATRIX *m, SVECTOR *r, int ang) {
  r->vx = 0;
  r->vy = 0;
  r->vz = ang;
  MatRotationSV_17_own(m, r);
  m->t[0] = m->t[1] = m->t[2] = 0;
}

// The bike's matrix from its three angles: an inline function's locals, so
// their addresses are computed anew for each call as in the original
static inline void BikeMatrix09(CobjetMotoHumain *b) {
  MATRIX a, m, my;
  SVECTOR ry;
  MATRIX mx;
  SVECTOR rx;
  MATRIX mz;
  SVECTOR rz;

  RotY09(&my, &ry, b->m_ry);
  RotX09(&mx, &rx, b->m_rx);
  MatMul(&my, &mx, &m);
  VecRotateGte((Vector3 *)mx.t, (Vector3 *)m.t);
  VecAdd((Vector3 *)(MatTrans09(&m)), (Vector3 *)my.t);
  RotZ09(&mz, &rz, -b->m_rz);
  MatMul(&m, &mz, &a);
  VecRotateGte((Vector3 *)mz.t, (Vector3 *)a.t);
  VecAdd((Vector3 *)a.t, (Vector3 *)(MatTrans09(&m)));
  b->m_mat = a;
}

void CobjetMotoHumain::MatrixFromAngles() {
  BikeMatrix09(this);
  {
    Vector3 w, u;

    SetVec09(&u, 0, 0, 0x4000000);
    Transform09(&m_mat, &u, &w);
    VecCopy(&m_heading, &w);
    VecCopy(&m_forward, &m_heading);
    VecCopy(&m_moveDir, &m_forward);
    VecPerpYV(&u, &m_forward);
    VecNegTo(&w, &u);
    VecCrossShiftCallV(&u, &w, &m_forward, 26);
    VecCopy(&m_up, &u);
    VecSetLength64(&m_up, 26);
    VecCopy(&m_steerHeading, &m_heading);
  }
}
/* The matrix copy's source and destination swap registers (26 off) */
/* The bike placed at its position: its motions there (in 1/32), still;
 * its matrix, ends and contact points; its angles as 4.12 radians; its
 * model's matrix. */
void CobjetMotoHumain::Place() {
  int x, y, z;

  m_yawOffset = 0;
  VecZero(&m_velocity);
  VecCopy(&m_lastVelocity, &m_velocity);
  m_lastKmh = 0;
  m_heat = 0x333;
  VecCopy(&m_lastPos, &m_pos);
  VecCopy(&m_state->m_pos, &m_pos);
  VecShl(&m_state->m_pos, 5);
  VecCopy(&m_lastState->m_pos, &m_state->m_pos);
  MatrixFromAngles();
  TurnReset();
  PlaceWheels(m_state);
  VecCopy(&m_lastFrontWheel, &m_frontWheel);
  VecCopy(&m_lastRearWheel, &m_rearWheel);
  m_rearGroundY = m_rearWheel.vy;
  m_frontGroundY = m_frontWheel.vy;
  VecCopy(&m_rearPos, &m_rearWheel);
  VecCopy(&m_frontPos, &m_frontWheel);
  VecShr(&m_rearPos, 5);
  VecShr(&m_frontPos, 5);
  ResetSuspension();
  x = MULSHIFT((int)m_rx, 0x6488, 12);
  m_pitch = x;
  y = MULSHIFT((int)m_ry, 0x6488, 12) << 4;
  m_yaw = y;
  z = MULSHIFT((int)m_rz, 0x6488, 12);
  m_lean = z;
  m_lastLean = z;
  m_lastYaw = y;
  m_lastPitch = x;
  m_lastFrontColl.m_face = 0;
  m_lastRearColl.m_face = 0;
  MatCopy(m_matp, &m_mat);
  SetTrans(m_matp, &m_pos);
}

// m_250 and m_24C cleared before the speed is set (tools/sweep.py swap): with
// them after it, GCC loads the speed's constants early and interleaves the
// stores.
void CobjetMotoHumain::Reset() {
  MotoBase::Reset();
  m_steerEased = 0;
  m_slide = 0;
  m_yaw = 0;
  m_lastYaw = 0;
  m_pitch = 0;
  m_lastPitch = 0;
  m_lean = 0;
  m_lastLean = 0;
  m_torqueBoost = 0x1000;
  m_gear = 0;
  m_clutchIn = 0;
  m_gearTopSpeed = m_topSpeed;
  if (m_motor) {
    m_engineSpeed = m_clutchRevs = m_motor->m_idle;
  }
  m_clutch = 2;
  m_sinceShift = 10000;
  m_sinceUpshift = 10000;
  m_sinceShiftPress = 10000;
  m_shift = 0;
  m_steerHeld = 0;
  m_brakeThrottle = 0;
  m_throttleTime = 0;
  m_throttle = 0;
  m_lastThrottleHeld = 0;
  m_lastBraking = 0;
  m_lastBoost = 0;
  m_brakeTime = 0;
  m_airTime = 0;
  m_groundTime = 0;
  m_touchdownTime = 0;
  m_inAir = 0;
  m_crouchReleased = 1;
  m_driveShare = 0x1000;
  VecZero(&m_moveDir);
  VecZero(&m_step);
  VecZero(&m_heading);
  VecZero(&m_forward);
  SetVec(&m_up, 0, 0x4000000, 0);
  VecZero(&m_steerHeading);
  m_briefOffRoad = 0;
  m_sinceRoad = 0;
  m_airBraked = 0;
  m_yawStep = 0;
  m_drive = 0;
  m_speed = 0;
  VecZero(&m_force);
  VecZero(&m_drag);
  VecZero(&m_pitchTorque);
  VecZero(&m_pitchDamping);
  VecZero(&m_velocity);
  VecZero(&m_lastVelocity);
  SetForwardSpeed(0);
  m_fwdSpeedValid = 0;
  m_groundLoad = 0;
  SetVec(&m_groundNormal, 0, 0x1000, 0);
  VecZero(&m_frontWheel);
  VecZero(&m_rearWheel);
  VecZero(&m_lastFrontWheel);
  VecZero(&m_lastRearWheel);
  VecZero(&m_placedFrontWheel);
  VecZero(&m_placedRearWheel);
  m_rearGroundY = 0;
  m_frontGroundY = 0;
  SetSpeed09(this, 50);
  m_heat = 0x333;
  m_overheated = 0;
  m_sinceHit = 10000;
  m_boostButton = 0;
  m_boost = 0;
  m_wheelie = 0;
  VecZero(&m_steerHeading);
  VecZero((Vector3 *)&m_pitchRate);
  m_placed = 1;
  m_crashed = 0;
  SetVec(&m_frontNormal, 0, 0x1000, 0);
  SetVec(&m_rearNormal, 0, 0x1000, 0);
  m_frontOnSurface1 = 0;
  m_lastFrontOnSurface1 = 0;
  m_frontOnSurface4 = 0;
  m_surface4Speed = 0;
  m_sideSlope = 0;
  m_sideSlopeOn = 0;
  m_holdStill = 0;
  m_throttleRamp = 0;
  m_landingLoss = 0;
  m_looseGroundTime = 0;
  TurnReset();
  m_leanExtra = 0;
  m_448 = 0;
  m_44C = 0;
  m_450 = 0;
  m_drifting = 0;
  m_458 = 0;
  m_faceHeight = 1;
  m_onSurface6 = 0;
  m_surface6Armed = 0;
  m_surface6Time = 0;
  m_52C[0] = 0;
  m_52C[1] = 0;
  m_52C[2] = 0;
  m_52C[3] = 0;
  m_crouchState = 0;
  m_crouchRate = 0;
  m_lastCrouchRate = 0;
  m_takeoffCrouchRate = 0;
  m_crouch.Reset(0x1000);
  m_airPitch = 0;
  m_steerChan.Reset(0);
  m_leanKickEase.Reset(0);
  m_leanState = 0;
  m_lastLeanState = 0;
  m_leanStateFrames = 0;
  m_leanStateTime = 0;
  m_leanDriftRange = 0;
  m_leanKick = 0;
  m_sidewaysTime = 0;
  m_wobbleTime = 0;
  m_wobble.Reset(0);
  m_takeoffPitch = 0;
  m_takeoffSlope = 0;
  m_landingJolt = 0;
  m_landingBoost = 0;
  m_drift.Reset(0);
  m_boostSlideTime = 1000;
  m_boostSlide = 0;
  m_brakeSlide = 0;
  m_highside = 0;
  m_flatTakeoff = 0;
  m_highsideFrame = 0;
  VecZero(&m_highsideDir);
  m_wheelspin = 0;
  m_4DB = 1;
  m_slipstream = 0;
  m_inSlipstream = 0;
  m_tyreGrip = 0;
  m_tyreTime = 0;
  m_sideLook = 0;
  m_timer100 = 0;
  m_done100 = 0;
  m_timer400m = 0;
  m_distance = 0;
  m_done400m = 0;
  m_lastKmh = 0;
  StateClear(m_lastState);
  StateClear(m_state);
  StateClear(m_nextState);
}

void CobjetMotoHumain::StateClear(MotoState *m) {
  m->m_00 = 0;
  VecZero(&m->m_pos);
  m->m_onGround = 1;
  m->m_frontDown = 1;
  m->m_backDown = 1;
  m->m_backTravel = 0;
  m->m_frontTravel = 0;
}

// The wheels' places on the collision surface kept as the frame starts
void CobjetMotoHumain::SaveWheelColl() {
  FrameCopy(&m_lastFrontColl, m_frontColl);
  FrameCopy(&m_lastRearColl, m_rearColl);
}

// A matrix's z column, read into locals first
static inline void MatColZ09(Vector3 *v, MATRIX *m) {
  int x = m->m[0][2];
  int y = m->m[1][2];
  int z = m->m[2][2];

  v->vx = x;
  v->vy = y;
  v->vz = z;
}

static inline void SVecSet09(SVECTOR *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

/* The bike's angles from its 4.12 radians; its heading from its matrix,
 * or (on the ground, under way, not turning too far) turned towards its
 * yaw; its side and up from the heading. The matrix columns and the angles
 * through inlines taking pointers and ints, abs() for both absolute values,
 * the turn's subtraction through a local constant (subu), the yaw's
 * difference as -a + b (the loads' order), and VecCrossShiftCall called as
 * void. */
void CobjetMotoHumain::UpdateAngles() {
  int d, ad;

  m_rx = (m_pitch << 12) / 0x6488;
  m_ry = (((m_yaw >> 4) + m_yawOffset) << 12) / 0x6488;
  m_rz = (m_lean << 12) / 0x6488;
  if (!m_motorKind && !m_yawOffset) {
    d = m_yaw - m_lastYaw;
    ad = abs(d);
    if (ad > 0x3243F) {
      if (d > 0) {
        int k = 0x6487E;

        d -= k;
      } else if (d < 0) {
        d += 0x6487E;
      } else {
        goto same;
      }
      ad = abs(d);
    }
  same:
    if (m_spinTime > 500 || m_offRoad || m_speed < 0x1000 || ad >= 0x3334 ||
        m_wheelie) {
      MatColZ09(&m_heading, &m_mat);
      VecShl(&m_heading, 14);
    } else {
      int dx = m_pitch - m_lastPitch;
      int r;

      if (dx < -0x4CC) {
        r = -0x4CC;
      } else if (dx <= 0x4CC) {
        r = dx;
      } else {
        r = 0x4CC;
      }
      VecTurnLimited(&m_heading, 26, r, 12, d, 16, -m_lean + m_lastLean, 12);
    }
    VecCopy(&m_forward, &m_heading);
    if (ad > 0x200) {
      YawFromHeading();
    }
  } else {
    MATRIX m;
    struct {
      SVECTOR r;
      Vector3 t;
    } p;

    SVecSet09(&p.r, m_rx, m_ry, -m_rz);
    MatRotationV(&m, &p.r);
    VecZero(&p.t);
    SetTrans(&m, &p.t);
    MatColZ09(&m_heading, &m_mat);
    VecShl(&m_heading, 14);
    MatColZ09(&m_forward, &m);
    VecShl(&m_forward, 14);
  }
  if ((u8)(m_motorKind - 1) >= 2) {
    Vector3 w, u;

    VecPerpY(&u, &m_forward);
    VecNegTo(&w, &u);
    VecCrossShiftCallV(&u, &w, &m_forward, 26);
    VecCopy(&m_up, &u);
    VecSetLength64(&m_up, 26);
  }
  m_lastPitch = m_pitch;
  m_lastYaw = m_yaw + (m_yawOffset << 4);
  m_lastLean = m_lean;
}

/* The bike's heading on the ground as an angle (2pi = 0x6488 << 4); kept
 * when it has turned by more than 64 since, the difference wrapped. */
void CobjetMotoHumain::YawFromHeading() {
  Vector3 v = m_heading;
  int a, d;
  int lim;

  v.vy = 0;
  VecSetLength64(&v, 26);
  VecShr(&v, 14);
  a = MULSHIFT(ratan2(v.vx, v.vz), 0x6488, 12);
  a <<= 4;
  d = (a - m_yaw) >> 4;
  lim = 0x3243; // in a local: the original compares with it in a register (slt,
                // not slti)
  if (IABS(d) > lim) {
    if (d > 0) {
      d -= 0x6486;
    } else if (d < 0) {
      d += 0x6486;
    }
  }
  if (IABS(d) >= 0x41) {
    m_yaw = a;
    m_lastYaw = a;
  }
}

/* The bike's frame: in a mode, the lean (m_cheatLean) stepped by the motion's
 * flags 4 and 8 once per press, at low speed; for kind 3 bikes, m_sideLook set
 * to +-0x2AA by flags 0x20 and 0x10 once per press; the forces cleared,
 * the frame's steps run, m_14C set from flags 4 and 8. */
void CobjetMotoHumain::FrameStart() {
  int f;

  if (!(gGameCheats & 8)) {
    m_cheatLean = 0;
  }
  if (m_speed < 0x1000 && ((f = m_state->m_00) & 0xA3) == 0xA2) {
    if (gGameCheats & 8) {
      if (f & 4) {
        if (!m_leanStepHeld) {
          m_leanStepped = 1;
          if (m_cheatLean < 0x249) {
            m_cheatLean += 0x80;
          }
          m_leanStepHeld = 1;
        }
      } else if (f & 8) {
        if (!m_leanStepHeld) {
          m_leanStepped = 1;
          if (m_cheatLean >= -0x248) {
            m_cheatLean -= 0x80;
          }
          m_leanStepHeld = 1;
        }
      } else {
        m_leanStepHeld = 0;
      }
      {
        int r;
        int v = m_cheatLean;

        if (v < -0x2C9) {
          r = -0x2C9;
        } else if (v <= 0x2C9) {
          r = v;
        } else {
          r = 0x2C9;
        }
        m_cheatLean = r;
      }
    }
  } else {
    m_leanStepHeld = 0;
    if (m_motorKind == 3) {
      int g = m_state->m_00;

      if (g & 0x20) {
        if (!m_shiftHeld) {
          if (m_sideLook < 0) {
            m_sideLook = 0;
          } else if (m_sideLook == 0) {
            m_sideLook = 0x2AA;
          }
        }
        m_shiftHeld = 1;
      } else if (g & 0x10) {
        if (!m_shiftHeld) {
          if (m_sideLook > 0) {
            m_sideLook = 0;
          } else if (m_sideLook == 0) {
            m_sideLook = -0x2AA;
          }
        }
        m_shiftHeld = 1;
      } else {
        m_shiftHeld = 0;
      }
    }
  }
  VecZero(&m_force);
  VecZero(&m_drag);
  VecZero(&m_pitchTorque);
  VecZero(&m_pitchDamping);
  ControlsStep();
  UpdateAngles();
  TyreWear();
  {
    u8 v = m_5F;

    m_landed = 0;
    m_wallHitVolume = 0;
    m_bumpVolume = 0;
    m_landVolume = 0;
    m_5F = 0;
    m_60 = v;
  }
  {
    int h = m_state->m_00;

    m_steerDir = 0;
    m_steerHeld = 0;
    if (h & 0xC) {
      m_steerHeld = 1;
      if (h & 4) {
        m_steerDir = -1;
      } else if (h & 8) {
        m_steerDir = 1;
      }
    }
  }
  SaveWheelColl();
}

/* The frame's end: the motions shifted along, the oldest cleared for the
 * next frame and started from the last. */
void CobjetMotoHumain::FrameEnd() {
  MotoState *t;

  if (m_nextState->m_pos.vy < -0x20000) {
    m_nextState->m_pos.vy = -0x20000;
  }
  t = m_lastState;
  m_lastState = m_state;
  m_state = m_nextState;
  m_nextState = t;
  StateClear(t);
  VecCopy(&m_nextState->m_pos, &m_state->m_pos);
  m_nextState->m_frontTravel = m_state->m_frontTravel;
  m_nextState->m_backTravel = m_state->m_backTravel;
  VecCopy(&m_placedFrontWheel, &m_frontWheel);
  VecCopy(&m_placedRearWheel, &m_rearWheel);
  UpdateObject();
}

void CobjetMotoHumain::Gravity() {
  int d;

  if (m_state->m_onGround) {
    int k = -196; /* a mult by a register, not shifts */

    m_force.vy += m_motor->m_mass * k / 10;
    return;
  }
  d = -m_motor->m_gravity * m_motor->m_mass / 4096;
  if (m_motorKind) {
    int st = gRace->m_race->m_settings->m_discipline;

    /* two tests, not one range test */
    if (st != 6) {
      if (st != 5) {
        if (m_flatTakeoff) {
          d = d * 80 / 100;
        } else {
          d = d * 112 / 100;
        }
      }
    }
  }
  m_force.vy += d;
}

/* The old chunk_10 (docs/source_files.md) */

void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-11-langimg-chunk10.md). */

extern "C" {
int MotoForwardSpeed_own(CobjetMotoHumain *b, int a) asm(
    "ForwardSpeed__16CobjetMotoHumainP9MotoState");
// d = s / k (returns d; declared void as this file saw it)
// VecSubTo (a - b) as this file's original saw it: returning nothing
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
}

static inline void SVecZero(SVECTOR *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

/* Copies a vector, read first */
static inline void VecCopyL(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecCopy_10(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

/* The bike on the ground (chunk_38's contacts): n0/n1 the normals and p0/p1
 * the points of the front and back contacts (each there if front/back),
 * k the bounce. With both, the one nearer the wheel's place in time is
 * kept (returns 1). The speed along the normal is taken off the velocity
 * (and the owner falls, m_crashAsk -3, on a hard landing: k 0xCCC), the speed
 * clamped (to 0x2000 and the top speed, less on a long jump), the wheels'
 * points pushed out of the ground, their middle into m_5D0, the turn
 * stepped (CobjetMotoHumain::ImpactSpin), and 0x5C the landing's strength. */
int CobjetMotoHumain::HitWall(int front, int back, Vector3 n0, Vector3 n1,
                              Vector3 p0, Vector3 p1, int k) {
  Vector3 n;
  Vector3 a;
  Vector3 v;
  Vector3 d;
  Vector3 e;
  Vector3 f;
  Vector3 g;
  Vector3 h;
  Vector3 i;
  Vector3 j;
  int r = 0;
  u32 behind;
  Vector3 *hd;
  Vector3 *vel;
  int speed;
  int dn;
  int push;
  int l;
  int o;

  VecShr(&n0, 14);
  VecShr(&n1, 14);
  hd = &m_heading;
  vel = &m_velocity;
  behind = (u32)VecDotShift(hd, vel, 26) >> 31;
  speed = m_speed;
  if (speed && front && back) {
    int l0;

    VecCopyL(&a, &m_lastFrontWheel);
    VecCopyL(&v, &p0);
    VecShr(&a, 5);
    VecSubToV(&d, &v, &a);
    l0 = MathShlDiv(VecLength(&d), 12, speed);
    VecCopyL(&a, &m_lastRearWheel);
    VecCopyL(&v, &p1);
    VecShr(&a, 5);
    VecSubToV(&e, &v, &a);
    VecCopyL(&d, &e);
    if (MathShlDiv(VecLength(&d), 12, speed) < l0) {
      front = 0;
    } else {
      back = 0;
    }
    r = 1;
  }
  if (front) {
    VecCopyL(&n, &n0);
  } else if (back) {
    VecCopyL(&n, &n1);
  }
  a = m_moveDir;
  VecShr(&a, 14);
  dn = VecDotShift(&a, &n, 12);
  if ((u32)m_sinceCrash > 2000) {
    if (m_motorKind) {
      int t = VecDotShift(hd, &n, 26) < -0xCCC;

      if (m_wheelie || (t && m_topSpeed / 2 < speed)) {
        goto fall;
      }
      if (m_motorKind == 1 && m_state->m_onGround &&
          -VecDotShift(vel, &n, 17) > m_topSpeed / 3) {
        m_entry->m_crashAsk = -1;
      }
    } else if (m_wheelie || (dn < -0x999 && m_topSpeed / 3 < speed) ||
               m_topSpeed * 8 / 10 < m_speed) {
    fall:
      k = 0xCCC;
      m_entry->m_crashAsk = -3;
    }
  }
  {
    int sp = m_speed;
    int s, t, lim;

    if (!m_state->m_onGround) {
      k = 0x199;
    } else if (m_motorKind == 2) {
      k = 0x51;
    }
    if (dn > 0) {
      dn = 0;
    }
    s = k * dn / 4096;
    t = s * sp / 4096;
    lim = 0x2000;
    if (!m_motorKind) {
      lim = 0x800;
    }
    if (sp && -lim < t) {
      s = (-lim << 12) / sp;
    }
    d = n;
    VecMulFix(&d, s + dn);
  }
  if (MotoForwardSpeed_own(this, 0) < 0) {
    VecSubToV(&f, &a, &d);
    VecCopyL(&v, &f);
    VecMulFix(&v, m_speed);
  } else if (dn < -0xFEB) {
    Vector3 *pf = &f;

    VecMulToK(&g, -m_speed, &a);
    VecDivToV(pf, &g, 0x1000);
    VecCopyL(&v, &f);
    VecDiv(&v, 3);
  } else {
    VecSubToV(&f, &a, &d);
    VecCopyL(&v, &f);
    if (VecLength(&v) > 0x1000) {
      VecSetLength(&v, 12);
    }
    VecMulFix(&v, m_speed);
  }
  l = VecLength(&v);
  o = l;
  if (m_state->m_onGround) {
    int lim;

    if (!m_motorKind) {
      lim = 0x11000;
    } else if (m_motorKind == 1) {
      lim = 0xA000;
    } else {
      lim = 0x4000;
    }
    if (l > lim && (u32)m_sinceHit > 1000) {
      if (m_motorKind == 1) {
        l = l / 3;
      } else {
        l = l * 2 / 3;
      }
      if (l < lim) {
        l = lim;
      }
    }
  }
  if (l < 0x2000) {
    l = 0x2000;
  } else if (l > m_topSpeed) {
    l = m_topSpeed;
  }
  if (o != l) {
    VecSetLength(&v, 12);
    VecMulFix(&v, l);
  }
  m_speed = l;
  VecCopyL(&m_velocity, &v);
  VecShl(vel, 5);
  push = 0;
  if (front) {
    VecCopyL(&f, &m_lastFrontWheel);
    VecCopyL(&h, &p0);
  } else if (back) {
    VecCopyL(&f, &m_lastRearWheel);
    VecCopyL(&h, &p1);
  }
  VecShr(&f, 5);
  if (speed) {
    VecSubToV(&i, &h, &f);
    push = m_dt - MathShlDiv(VecLength(&i), 12, speed);
  }
  if (front) {
    VecCopyL(&m_frontWheel, &p0);
    VecShl(&m_frontWheel, 5);
  } else if (back) {
    VecCopyL(&m_rearWheel, &p1);
    VecShl(&m_rearWheel, 5);
  }
  f = m_heading;
  VecShr(&f, 9);
  VecMulFix(&f, m_motor->m_wheelbase);
  if (push <= 0) {
    if (front) {
      VecSubToV(&g, &m_frontWheel, &f);
      VecCopyL(&m_rearWheel, &g);
      VecAddToV(&h, &m_frontWheel, &m_rearWheel);
      VecDivToV(&g, &h, 2);
      VecCopyL(&m_nextState->m_pos, &g);
    } else if (back) {
      VecAddToV(&g, &m_rearWheel, &f);
      VecCopyL(&m_frontWheel, &g);
      VecAddToV(&h, &m_frontWheel, &m_rearWheel);
      VecDivToV(&g, &h, 2);
      VecCopyL(&m_nextState->m_pos, &g);
    }
  } else {
    VecCopyL(&g, &v);
    VecShl(&g, 5);
    VecMulFix(&g, push);
    if (front) {
      VecAdd(&m_frontWheel, &g);
      VecSubToV(&h, &m_frontWheel, &f);
      VecCopyL(&m_rearWheel, &h);
      VecAddToV(&j, &m_frontWheel, &m_rearWheel);
      VecDivToV(&h, &j, 2);
      VecCopyL(&m_nextState->m_pos, &h);
    } else if (back) {
      VecAdd(&m_rearWheel, &g);
      VecAddToV(&h, &m_rearWheel, &f);
      VecCopyL(&m_frontWheel, &h);
      VecAddToV(&i, &m_frontWheel, &m_rearWheel);
      VecDivToV(&h, &i, 2);
      VecCopyL(&m_nextState->m_pos, &h);
    }
  }
  if (m_yawOffset) {
    m_404 = 0;
    m_yaw += m_yawOffset * 16;
    m_yawOffset = 0;
  }
  ImpactSpin(&n, (front && !behind) || (back && behind));
  m_sinceHit = 0;
  PlaceWheels(m_nextState);
  VecCopyL(&m_placedFrontWheel, &m_frontWheel);
  VecCopyL(&m_placedRearWheel, &m_rearWheel);
  m_landed = 1;
  {
    int c = MULSHIFT(dn, speed, 12) * -255 / 40960;

    if (c > 255) {
      c = 255;
    }
    m_wallHitVolume = c;
  }
  return r;
}

/* After an impact (CobjetMotoHumain::HitWall,
 * CobjetMotoHumain::SetHitVelocity): the steering's direction reset to the
 * heading, and with a spin, its side (towards dir, the wall's normal, or across
 * the velocity) and size (at least 400) in m_spin, spent over 1000 ms
 * (CobjetMotoHumain::SpinStep); the drive wheel's speed and the engine's taken
 * again from the new velocity. */
void CobjetMotoHumain::ImpactSpin(Vector3 *dir, int turn) {
  Vector3 v;

  if (m_motorKind == 1) {
    v = m_velocity;
    VecSetLength(&v, 26);
    VecCopy_10(&m_moveDir, &v);
  }
  if (m_motorKind || !dir) {
    VecCopyL(&m_turnDir, &m_heading);
    m_turnDir.vy = 0;
    VecSetLength64(&m_turnDir, 26);
    m_steerRate = 0;
    m_moveScale = 0x1000;
  }
  m_steer = 0;
  if (turn) {
    int s;

    if (dir) {
      VecCopy_10(&v, dir);
    } else {
      v.vy = 0;
      v.vx = -m_velocity.vz;
      v.vz = m_velocity.vx;
      VecSetLength64(&v, 12);
    }
    s = VecDotShift(&m_heading, &v, 26);
    if (IABS(s) < 400) {
      if (s > 0) {
        s = 400;
      } else {
        s = -400;
      }
    }
    if (dir && VecCrossYShift(&m_heading, &m_velocity, 26) > 0) {
      s = -s;
    }
    if (IABS(m_spin) < IABS(s)) {
      m_spin = s;
    }
    m_spinTime = 1000;
  }
  m_fwdSpeedValid = 0;
  m_wheelSpeed = MotoForwardSpeed_own(this, 0);
  m_driveShare = 0x1000;
  if (m_clutchIn == 0x1000) {
    MatchEngineSpeed();
  }
}

/* Steps m_sinceHit and m_spinTime and spends the spin left in m_spin (by
 * 2 × m_dt per frame) into m_yaw and m_yawStep. f0 and f2 are
 * unsigned: the original reads the fields again with lhu for them. */
void CobjetMotoHumain::SpinStep() {
  int d = 0;
  unsigned short f0 = m_spinTime;

  m_sinceHit += m_frameMs;
  if (m_spinTime > 0) {
    unsigned short f2 = m_spin;

    if (m_spin) {
      int r = (m_dt << 13) / 4096;

      if (m_spin > 0) {
        if (r < m_spin) {
          d = r << 4;
          m_spin = f2 - r;
          m_yaw += d;
        } else {
          d = m_spin << 4;
          m_spin = 0;
          m_yaw += d;
        }
      } else if (m_spin < 0) {
        r = -r;
        if (m_spin < r) {
          d = r << 4;
          m_spin = f2 - r;
          m_yaw += d;
        } else {
          d = m_spin << 4;
          m_spin = 0;
          m_yaw += d;
        }
      }
    }
    if ((short)f0 > 0) {
      m_spinTime = f0 - m_frameMs;
      if (m_spinTime <= 0) {
        m_spinTime = 0;
      }
    }
  }
  m_yawStep += d;
}

/* The bike crashes (chunk_38, when its entry's m_crashAsk is set): its entry's
 * m_crashStart starts the fall (chunk_38), with v's angles if given. */
void CobjetMotoHumain::Crash(SVECTOR *v) {
  m_entry->m_crashStart = 1;
  m_crashed = 1;
  m_wheelie = 0;
  SVecZero(&m_entry->m_crashAngles);
  if (v) {
    m_entry->m_crashAngles = *v;
  }
  m_sinceCrash = 0;
  m_slipstream = 0;
}

/* Each frame of its fall (chunk_35, while its entry's m_crashing is set): the
 * engine cools, m_revsShown and m_revs ease down to m_idleRevs, m_hudSpeed to
 * 0. */
void CobjetMotoHumain::CrashedStep() {
  int v, w;

  if (m_heat >= 0x334) {
    m_heat -= 0x20;
    if (m_heat < 0x333) {
      m_heat = 0x333;
    }
  }
  if (m_revsShown > m_idleRevs) {
    m_revsShown -= 0x80;
    if (m_revsShown < m_idleRevs) {
      m_revsShown = m_idleRevs;
    }
  }
  if (m_revs > m_idleRevs) {
    m_revs -= 0x80;
    if (m_revs < m_idleRevs) {
      m_revs = m_idleRevs;
    }
  }
  w = m_hudSpeed;
  v = w - w / 16;
  m_hudSpeed = v;
  if (v > 0) {
    v -= 0x400;
    m_hudSpeed = v;
    if (v < 0) {
      m_hudSpeed = 0;
    }
  } else if (v < 0) {
    v += 0x400;
    m_hudSpeed = v;
    if (v > 0) {
      m_hudSpeed = 0;
    }
  }
  m_slipstream = 0;
}

/* The bike put back on the track after a fall (chunk_38): placed, at the
 * engine's idle, in neutral, still. */
void CobjetMotoHumain::PutBack() {
  m_sinceCrash = 0;
  Place();
  UpdateSpeed();
  m_engineSpeed = m_motor->m_idle;
  m_gear = 0;
  m_clutch = 2;
  m_spinTime = 0;
  m_spin = 0;
  m_placed = 1;
  m_crashed = 0;
  m_forwardSpeed = 0;
  m_accel = 0;
  MotoBase::ResetDrive(this);
  m_holdStill = 1;
  m_drive = 0;
  m_torqueBoost = 0x1000;
  m_brakeSlide = 0;
  m_boostSlide = 0;
  m_highside = 0;
  m_52C[0] = 0;
  m_52C[1] = 0;
  m_52C[2] = 0;
  m_52C[3] = 0;
  m_entry->m_penaltyOn = 1;
}

/* The bike's two ends: its position less and plus its heading, scaled to
 * the motor's length. */
void CobjetMotoHumain::PlaceWheels(MotoState *p) {
  Vector3 v, w;

  v = m_heading;
  VecShr(&v, 9);
  VecMulFix(&v, m_motor->m_halfWheelbase);
  VecSubToV(&w, &p->m_pos, &v);
  VecCopy_10(&m_rearWheel, &w);
  VecAddToV(&w, &p->m_pos, &v);
  VecCopy_10(&m_frontWheel, &w);
}

int CobjetMotoHumain::DriveForce() {
  return m_motor->WheelForce(EngineTorque(m_engineSpeed), m_gear);
}

/* The clamp (docs/matching/issue-11-langimg-chunk10.md): its outer test
 * on r and its inner one on a copy (s), so all three arms go into one
 * temporary and the kept value isn't stored before the test (GCC's
 * "A op B ? A : C" shortcut); the minimum taken into r itself keeps the
 * temporary's copy back into r, which GCSE propagates away when the
 * minimum goes into a variable of its own (one instruction short); the
 * square read from the field twice. */
/* The motor's torque at engine speed x, scaled: by the boost
 * (m_torqueBoost, 4.12; above 1 it eases off towards 1 with the speed), by
 * 1.2 for some motors when m_crouchRate is negative, by 1.05 unless
 * m_automatic, by the throttle (squared for the first motor kind), by 1/8 when
 * m_overheated, and when gGameCheats's bit
 * 2 is set by the engine speed (0.75 of the range and up: 3). */
int CobjetMotoHumain::EngineTorque(int x) {
  int t = m_motor->Torque(x);
  int c = m_torqueBoost;

  if (c != 0x1000) {
    int f;

    if (c > 0x1000) {
      int r = m_speed / (m_topSpeed / 4096);
      int s = r;

      r = r < 0 ? 0 : s <= 0x1000 ? r : 0x1000;
      r = r < x ? r : x;

      f = MULSHIFT(c - 0x1000, 0x1000 - r, 12) + 0x1000;
    } else {
      f = c;
    }
    t = MULSHIFT(t, f, 12);
  }
  if (m_motorKind && m_state->m_onGround && m_crouchRate < 0) {
    t = t * 120 / 100;
  }
  if (!m_automatic) {
    t = t * 105 / 100;
  }
  if (m_throttle < 0x1000) {
    int k;

    if (!m_motorKind) {
      k = m_throttle * m_throttle / 4096;
    } else {
      k = m_throttle;
    }
    t = MULSHIFT(t, k, 12);
  }
  if (m_overheated) {
    t /= 8;
  }
  if (gGameCheats & 4) {
    t = MULSHIFT(t, x < 0xC00 ? x * 4 : 0x3000, 12);
  }
  return t;
}

int CobjetMotoHumain::EngineSpeedAt(int x) {
  return m_motor->SpeedToRpm(x, m_gear);
}

int CobjetMotoHumain::WheelSpeedAt(int x) {
  return m_motor->RpmToSpeed(x, m_gear);
}

/* The engagement's unsigned copy is taken in the first test ((u = b->m_28E,
 * ...)), which gives the original's two loads in their registers; the first
 * clamp is int compared as shorts, cross-jumped into the last as in the
 * original. */
/* The clutch's engagement (m_28E, 4.12): rising towards the engine's
 * speed, held at 0.2 on the ground at a standstill, or set from the
 * engine speed's ratio to m_clutchRevs when shifting; clamped to 0 to 1. */
void CobjetMotoHumain::ClutchStep() {
  int e = EngineSpeedAt(m_wheelSpeed);
  u16 u;

  if (m_driveShare != 0x1000 && (u = m_clutchIn, m_clutchIn < 0x1000)) {
    if (m_engineSpeed < e) {
      int v = u + m_dt * 5;

      m_clutchIn = v;
      if ((short)v >= 0) {
        if ((short)v > 0x1000) {
          v = 0x1000;
        }
      } else {
        v = 0;
      }
      m_clutchIn = v;
      return;
    }
    if (m_throttleHeld && m_clutchIn < 0x333) {
      m_clutchIn = u + m_dt;
      if (m_clutchIn > 0x333) {
        m_clutchIn = 0x333;
      }
    }
    return;
  }
  if (m_clutch == 2 || (!m_throttleHeld && (m_engineSpeed <= m_motor->m_idle ||
                                            e < m_motor->m_idle))) {
    m_clutchIn = 0;
  } else if (e < m_clutchRevs) {
    m_clutchIn = (e << 12) / m_clutchRevs;
    if (m_throttleHeld && m_clutchIn < 0x800) {
      m_clutchIn = 0x800;
    }
  } else {
    m_clutchIn = 0x1000;
    m_clutchRevs = m_motor->m_idle;
  }

  {
    u16 v = m_clutchIn;

    if (m_clutchIn >= 0) {
      if (m_clutchIn > 0x1000) {
        v = 0x1000;
      }
    } else {
      v = 0;
    }
    m_clutchIn = v;
  }
}

/* The address m + 0x6C is its own instruction (not folded into the load) only
 * when taken in the test, after m_driveShare's (rp = m->m_ratio, c > 0). */
/* The engine speed's step: the torque (CobjetMotoHumain::EngineTorque) over the
 * engine's inertia (more through the clutch and the gear), less a drag when
 * free in the air, by the clutch's slip (m_290); capped on the ground while the
 * wheel turns slower, then added to m_2BC by at most 1 a frame, caught up
 * with the wheel's when engaged, and kept in the motor's range. */
void CobjetMotoHumain::EngineSpeedStep() {
  Motor *m = m_motor;
  int c = m_clutchIn;
  int in = m->m_engineInertia;
  int *rp;
  short lo;
  short hi;
  int a;
  int e;
  int d;

  if (c > 0) {
    in += MULSHIFT(MULSHIFT(m->m_driveInertia,
                            (m->m_rearWheelInertia << 12) / m->m_ratio[m_gear],
                            12),
                   c, 12);
  }
  if (m_state->m_backDown && m_driveShare > 0 && (rp = m->m_ratio, c > 0)) {
    int r;

    /* the byte offset in d, which lives on to the clamp below: a pseudo for
     * global alloc, so rp gets $v0 and the offset $v1 as the original */
    d = m_gear << 2;
    r = *(int *)((u8 *)rp + d);
    int q;
    int d2;

    r = MULSHIFT(r, r, 12);
    q = (m->m_massInertia << 12) / r;
    d2 = MULSHIFT(c * m_driveShare / 4096, q, 12);
    in += d2;
  }
  lo = m->m_idle;
  hi = 0x1000;
  a = EngineTorque(m_engineSpeed) / in;
  if (!m_brakeThrottle && !m_throttleHeld) {
    int drag = m_engineSpeed * m_engineSpeed / 4096 + 0x100;

    a -= drag;
  }
  in = a * m_dt;
  e = EngineSpeedAt(MotoForwardSpeed_own(this, 0));
  if (m_throttleHeld && e < m_clutchRevs && m_motor->m_idle < m_clutchRevs) {
    int q = MULSHIFT(in, 0x1000000 / m_dt, 12);

    if (m_clutchIn < 0x1000) {
      if (q > 0x3C000) {
        in = m_dt * 60;
      }
    } else if (m_driveShare < 0x1000) {
      if (q > 0xA000) {
        in = m_dt * 10;
      }
    }
  }
  in = MULSHIFT(in, 0x98C9EB0 / m_motor->m_redline, 12);
  in /= 4096;
  if (in < -0x1000) {
    d = -0x1000;
  } else if (in <= 0x1000) {
    d = in;
  } else {
    d = 0x1000;
  }
  m_engineSpeed += d;
  if (m_engineSpeed + 0x7A < e && m_clutchIn == 0x1000 &&
      m_driveShare < 0x1000) {
    m_engineSpeed = e;
  }
  {
    u16 x = m_engineSpeed;

    m_engineSpeed = m_engineSpeed < lo ? lo : hi < m_engineSpeed ? hi : x;
  }
}

/* The steering asked for, clamped to the top speed (0x118). */
static inline void Steer10(CobjetMotoHumain *b) {
  int v = MotoForwardSpeed_own(b, 0);
  int max = b->m_topSpeed;
  int r;

  b->m_wheelSpeed = v;
  if (v < -max) {
    r = -max;
  } else if (v <= max) {
    r = v;
  } else {
    r = max;
  }
  b->m_wheelSpeed = r;
}

/* The clutch's states: 1 (engaged: the steering again, when 0x28E is
 * full), 3 and 4 (the gear change done: the shift added to the gear), 2
 * (the shift dropped). The steering is an inline called from both
 * branches: the original has the call's arguments set in each, merged
 * from the jal on. */
void CobjetMotoHumain::GearboxStep() {
  int st = m_clutch;
  int e;

  if (st == 1) {
    m_clutch = 0;
    e = m_clutchIn;
    if (e != 0x1000) {
      return;
    }
    if (m_driveShare >= 0x1000) {
      goto done;
    }
    m_driveShare = e;
    Steer10(this);
  } else if ((u32)(st - 3) < 2) {
    m_gear += m_shift;
    m_shift = 0;
    m_clutch = 1;
    m_sinceShift = 0;
    m_clutchIn = 0x1000;
    m_driveShare = 0x1000;
    Steer10(this);
  } else {
    goto other;
  }
done:
  MatchEngineSpeed();
  return;
other:
  if (st == 2 && m_shift) {
    m_shift = 0;
  }
}

/* Up a gear, if there's one. */
int CobjetMotoHumain::ShiftUp() {
  if (m_gear + m_shift < m_motor->m_gears - 1) {
    if ((u32)(m_clutch - 3) >= 2) {
      m_clutch = 3;
      m_sinceShift = 0;
      m_sinceUpshift = 0;
    }
    m_shift++;
    return 1;
  }
  return 0;
}

/* Down a gear, unless that would over-rev the engine; into neutral from
 * first. */
int CobjetMotoHumain::ShiftDown() {
  int cur = m_gear + m_shift;

  if (cur > 0) {
    if (!m_automatic) {
      int g = cur - 1;

      if (m_motor->SpeedToRpm(MotoForwardSpeed_own(this, 0), g) >= 0x1000) {
        return 0;
      }
    }
    if ((u32)(m_clutch - 3) >= 2) {
      m_clutch = 4;
      m_sinceShift = 0;
    }
    m_shift--;
    return 1;
  }
  if (m_gear == 0) {
    m_clutch = 2;
    m_sinceShift = 0;
    return 1;
  }
  return 0;
}

int CobjetMotoHumain::InNeutral() { return m_clutch == 2; }

void CobjetMotoHumain::EngageClutch() {
  m_clutch = 1;
  m_sinceShift = 0;
}

/* The engine speed from the speed asked for, clamped to the motor's range;
 * m_clutchRevs follows it down. */
void CobjetMotoHumain::MatchEngineSpeed() {
  m_engineSpeed = EngineSpeedAt(m_wheelSpeed);
  if (m_engineSpeed < m_motor->m_idle) {
    m_engineSpeed = m_motor->m_idle;
  }
  if (m_engineSpeed > 0x1000) {
    m_engineSpeed = 0x1000;
  }
  if (m_clutchRevs > m_engineSpeed) {
    m_clutchRevs = m_engineSpeed;
  }
}

/* x clamped to -l to l */
static inline int Clamp10(int x, int l) {
  int r;

  if (x < -l) {
    r = -l;
  } else if (x <= l) {
    r = x;
  } else {
    r = l;
  }
  return r;
}

/* The drive (m_2C0) cut by the clutch, eased over the limit (m_2C4) and
 * held under it; when it dropped, the ratio kept (4.12, in *ratio) and the
 * engine speed asked for (m_wheelSpeed) raised by what was cut, else set from
 * the wheel (CobjetMotoHumain::ForwardSpeed), clamped to the top engine speed
 * either way. */
void CobjetMotoHumain::LimitDrive(short *ratio) {
  int prev = m_drive;

  m_wheelspin = 0;
  if (m_throttleHeld && !m_lastThrottleHeld) {
    m_throttleTime = 0;
  }
  if (m_clutchIn < 0x1000 && m_motorKind != 2) {
    Motor *m = m_motor;
    int f = ((m_clutchRevs - m->m_idle) << 12) / (0x1000 - m->m_idle);

    if (f < 0x800) {
      f = f * 2 + 0x1000;
    } else {
      if (f > 0xC00) {
        int t = m_throttleTime += m_frameMs;

        if (t > 4000) {
          f = 0xC00;
        } else if (t > 3000) {
          f = (f - 0xC00) * (4000 - t) / 1000 + 0xC00;
        } else {
          m_wheelspin = 1;
        }
      }
      f = 0x2000 - (f - 0x800) * 4;
      if (f < 0x200) {
        f = 0x200;
      }
    }
    if (f != 0x1000) {
      int v = MULSHIFT(m_drive, f, 12);

      m_drive = v;
      if (prev < v) {
        prev = v;
      }
    }
  }
  if (!(gGameCheats & 4)) {
    int cur = m_drive;
    int lim = m_tractionLimit;

    if (lim < cur) {
      Motor *m = m_motor;
      int top = lim + m->m_tractionMargin;

      if (top >= cur) {
        m_drive = lim;
      } else {
        m_drive = lim - MULSHIFT(m->m_tractionCut, cur - top, 12);
        if (m_drive < 1200) {
          m_drive = 1200;
        }
        if (m_drive > m_tractionLimit) {
          m_drive = m_tractionLimit;
        }
      }
    }
  }
  if (m_drive < prev) {
    if (prev) {
      *ratio = (m_drive << 12) / prev;
    }
    if (*ratio > 0x1000) {
      *ratio = 0x1000;
    }
    if (*ratio < 0) {
      *ratio = 0;
    }
    if (m_clutchIn < 0x1000) {
      int e;
      int x;

      m_wheelSpeed += MULSHIFT((prev - m_drive) * m_dt,
                               0x1000000 / m_motor->m_driveInertia, 12);
      e = WheelSpeedAt(0x1000);
      x = m_wheelSpeed;
      if (e < x) {
        m_wheelSpeed = e;
        x = e;
      }
      m_wheelSpeed = Clamp10(x, m_topSpeed);
    } else {
      m_wheelSpeed = WheelSpeedAt(m_engineSpeed);
    }
  } else {
    int e = MotoForwardSpeed_own(this, 0);

    m_wheelSpeed = e;
    m_wheelSpeed = Clamp10(e, m_topSpeed);
  }
}

/* The old chunk_11 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-12-langimg-chunk11.md). */

extern "C" {
int MotoForwardSpeed_11(CobjetMotoHumain *b, MotoState *m) asm(
    "ForwardSpeed__16CobjetMotoHumainP9MotoState");
extern int gTextBuf_la __asm__("gTextBuf"); // the text shown, declared small:
                                            // its address built at each use
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

/* Copies a vector, read first */
static inline void VecCopyL_11(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecSet(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

/* The automatic gearbox: the engine speed asked for from the motion (clamped
 * to the top speed while m_driveShare and m_clutchIn are 0x1000), gears changed
 * up or down by the engine speed against the motor's upshift points, or by the
 * motion's flags 0x10 and 0x20 when the bike's automatic flag is off. */
void CobjetMotoHumain::Gearbox() {
  MotoState *m = m_nextState;
  int sp;

  if (!m->m_onGround) {
    return;
  }
  if (m_driveShare == 0x1000) {
    int v = MotoForwardSpeed_11(this, m);
    int top = m_topSpeed;
    int r;

    m_wheelSpeed = v;
    r = v < -top ? -top : v > top ? top : v;
    m_wheelSpeed = r;
    sp = r;
  } else {
    sp = MotoForwardSpeed_11(this, m);
  }
  if (m_motorKind == 3) {
    int r;

    if (m_wheelSpeed < 0) {
      m_engineSpeed = 0;
      return;
    }
    {
      int q = (m_wheelSpeed << 12) / m_topSpeed;
      short h;

      m_engineSpeed = q;
      h = q;
      if (h >= 0) {
        r = q;
        if (h > 0x1000) {
          r = 0x1000;
        }
      } else {
        r = 0;
      }
    }
    m_engineSpeed = r;
    return;
  }
  if (!m_throttleHeld || m_clutchIn == 0x1000 ||
      m_motor->m_upshift[m_gear] < sp) {
    if (m_motor->m_upshift[m_gear] < sp && m_clutchIn != 0x1000) {
      m_clutchIn = 0x1000;
      m_clutchRevs = m_motor->m_idle;
    }
    if (*(int *)&m_driveShare == 0x10001000) {
      MatchEngineSpeed();
      if (m_clutchRevs > m_engineSpeed) {
        m_clutchRevs = m_engineSpeed;
      }
    }
  }
  if (m_automatic) {
    if (m->m_onGround) {
      if (m_driveShare == 0x1000 && m_throttleHeld &&
          m_motor->m_upshift[m_gear + m_shift] < sp) {
        ShiftUp();
      }
      if (!m_landingJolt || m_groundTime > 400) {
        if (m_throttleHeld && m_sinceUpshift > 1000) {
          while (m_gear + m_shift > 0 &&
                 sp < m_motor->m_upshift[m_gear + m_shift - 1]) {
            ShiftDown();
          }
        } else if (!m_throttleHeld) {
          if ((m_gear + m_shift > 0 &&
               sp < m_motor->m_upshift[(m_gear - 1) + m_shift]) ||
              m_engineSpeed < 0x333 || sp < 0x2000) {
            ShiftDown();
          }
        }
      }
    }
  } else {
    MotoState *a = m_state;

    if ((a->m_00 & 0x10) && !(m_lastState->m_00 & 0x10)) {
      if (m_sinceShiftPress > 50) {
        ShiftUp();
      }
      m_sinceShiftPress = 0;
    } else if ((m_state->m_00 & 0x20) && !(m_lastState->m_00 & 0x20)) {
      if (m_sinceShiftPress > 50) {
        ShiftDown();
      }
      m_sinceShiftPress = 0;
    } else {
      m_sinceShiftPress += m_frameMs;
    }
  }
  if (m_engineSpeed > 0x1000) {
    m_engineSpeed = 0x1000;
    m_wheelSpeed = WheelSpeedAt(0x1000);
  }
  if (m_engineSpeed < m_motor->m_idle) {
    m_engineSpeed = m_motor->m_idle;
  }
}

/* The speed and distance timers: the time to 100 km/h (or 60 mph) and the
 * time over the distance at 0x18FFFF, each shown once. */
// The second store to 0x5AC through a volatile: the original keeps both (the
// frame's time added, then the excess taken off), where GCC's flow pass drops
// the first as dead.
void CobjetMotoHumain::SpeedTimers() {
  int v, top, km;

  if (m_motorKind) {
    return;
  }
  v = MotoForwardSpeed_11(this, 0) * 36 / 10;
  top = 0x64000;
  km = !gSpeedUnits;
  if (km) {
    top = 0x608F5;
  }
  if (v < 0x19A) {
    m_timer100 = 0;
    m_done100 = 0;
    m_timer400m = 0;
    m_distance = 0;
    m_done400m = 0;
  } else {
    if (!m_throttleHeld || m_offRoad) {
      m_done100 = 1;
      m_done400m = 1;
    }
    if (v < top) {
      if (!m_done100) {
        m_timer100 += m_frameMs;
      }
    } else if (!m_done100) {
      int over = v - top;
      int rate = (v - m_lastKmh) * 1000 / m_frameMs;
      int t;

      m_done100 = 1;
      m_timer100 += m_frameMs;
      t = m_timer100 - over * 1000 / rate;
      *(volatile int *)&m_timer100 = t;
      m_time100 = t;
      if (gRace && !gRace->m_replaying) {
        char buf[0x20];
        signed char num[0x10];

        if (km) {
          memcpy(buf, "0}60 |   ", 10);
        } else {
          memcpy(buf, "0}100{   ", 10);
        }
        if (TimeToStr((char *)num, t, 4)) {
          signed char *n = num;

          if ((n[0] == '0' || n[0] == ' ') && n[1] == '0') {
            n = &num[3];
          }
          strcpy(&buf[9], (char *)n);
          if (gRace && m_entry->m_index != -1) {
            Mr3Message(gRace, buf, 4000, m_entry->m_index, 1, 0xFFFF00, -1);
          }
        }
      }
    }
    if (!m_done400m) {
      Vector3 d;
      int l;

      VecSubTo(&d, &m_state->m_pos, &m_lastState->m_pos);
      VecShr(&d, 5);
      l = VecLength64(&d);
      if (!m_done400m) {
        m_distance += l;
      }
    }
    if (m_distance <= 0x18FFFF) {
      m_timer400m += m_frameMs;
    } else if (!m_done400m) {
      int sp = MotoForwardSpeed_11(this, 0);
      int t = m_timer400m;

      m_speed400m = sp;
      m_done400m = 1;
      m_time400m = t;
      if ((u8)m_motorKind < 2 && gRace && !gRace->m_replaying) {
        sprintf((char *)&gTextBuf_la, "400m DA: %ds%02d  %dkm/h", t / 1000,
                t % 1000 / 10, sp * 36 / 40960);
        if (gRace && m_entry->m_index != -1) {
          Mr3Message(gRace, (char *)&gTextBuf_la, 4000, m_entry->m_index, 1,
                     0xFFFF00, -1);
        }
      }
    }
  }
  m_lastKmh = v;
}

/* The frame's controls from the state's buttons: the throttle held, the
 * brakes, and the boost (0x80, with the throttle; not when the engine is
 * hot, 0xCCD, nor off the ground). Then the engine's heat (0x333 to
 * 0x1000): raised by the boost (faster for some motors) and by revs near
 * the redline, by less with the cheats or in some modes, lowered with
 * time (faster in a slipstream); at 0x1000 it overheats
 * (CobjetMotoHumain::EngineTorque cuts the torque) until it is under 0xCCC
 * again. */
void CobjetMotoHumain::ControlsStep() {
  int d;

  m_lastThrottleHeld = m_throttleHeld;
  m_lastBraking = m_braking;
  m_lastBoost = m_boost;
  if ((m_state->m_00 & 3) == 1) {
    if (!m_throttleHeld && !m_clutchIn) {
      m_clutchRevs = m_engineSpeed;
    }
    m_throttleHeld = 1;
  } else {
    m_throttleHeld = 0;
  }
  m_throttleOn = m_throttleHeld;
  if (m_state->m_00 & 2) {
    m_braking = 1;
    m_brakeTime += m_frameMs;
  } else {
    m_braking = 0;
    m_brakeTime = 0;
  }
  m_boost = m_state->m_bytes[0] >> 7;
  if ((m_state->m_00 & 3) != 1) {
    m_boost = 0;
  }
  d = 0;
  if (m_boost && m_heat >= 0xCCD) {
    m_boost = 0;
  }
  if (m_motorKind != 3) {
    int st = gRace->m_race->m_settings->m_discipline;

    if (st != 6) {
      if (m_boost) {
        if (!m_slipstream) {
          if (m_motorKind) {
            d = m_frameMs * 3 / 2;
          } else if (st == 7) {
            d = m_frameMs * 2 / 3;
          } else {
            d = m_frameMs;
          }
        }
      } else if ((m_speed < 0x1000 ||
                  (m_throttleHeld && m_gear >= m_motor->m_gears - 2)) &&
                 m_engineSpeed >= 0xCCD) {
        int t = 0x1000 - ((0x1000 - m_engineSpeed) << 12) / 0x334;

        t = t * t / 4096;
        if (t > 0x800) {
          t = 0x800;
        }
        d = t * m_frameMs / 4096;
      } else if (m_engineSpeed >= 0xFE8) {
        d = m_frameMs;
      }
      if (gGameCheats & 4) {
        d = d * 7 / 10;
      } else if (gGameMode == 1) {
        d = d * 9 / 10;
      } else if (!gGameDifficulty || gGameMode == 4) {
        d = d * 8 / 10;
      }
      m_heat += d;
    }
  }
  if (m_slipstream) {
    m_heat -= m_frameMs;
  } else if (m_throttleHeld) {
    m_heat -= m_frameMs / 4;
  } else {
    m_heat -= m_frameMs / 2;
  }
  if (m_heat >= 0xCCD) {
    m_boost = 0;
  }
  if (m_heat >= 0x1000) {
    m_overheated = 1;
  } else if (m_heat < 0xCCC) {
    m_overheated = 0;
  }
  {
    int v = m_heat;
    int r;

    if (v < 0x333) {
      r = 0x333;
    } else if (v <= 0x1000) {
      r = v;
    } else {
      r = 0x1000;
    }
    m_heat = r;
  }
  if (m_boost) {
    if (!m_state->m_frontDown) {
      m_wheelie = 1;
    }
  } else if (m_state->m_frontDown) {
    m_wheelie = 0;
  }
  if (!m_lastState->m_onGround) {
    m_boost = 0;
    m_wheelie = 0;
  }
  if (!m_boost && m_motorKind == 3) {
    m_boostButton = m_state->m_bytes[0] >> 7;
  }
  if (m_braking && m_speed < 0x200) {
    m_holdStill = 1;
  } else if (m_throttleHeld) {
    m_holdStill = 0;
  }
  if (m_motorKind == 3) {
    m_holdStill = 0;
  }
}

/* The bike's engine and drive for a frame (kind 3 elsewhere): the timers
 * stepped, the flag 0x2E2 (the throttle opened while braking) and its ramp
 * (m_throttleRamp, scaling the throttle's rise), the throttle (0x428) towards
 * its target (x the stick's -127..127 when y is set), the engine speed raised
 * while on the ground, the gearbox (CobjetMotoHumain::EngineSpeedStep); then on
 * the ground or in a jump, the speed asked for (0xE4, clamped) and the engine's
 * drag added to 0x308 by the motor's kind, or with the throttle open the drive
 * force into m_force and a drag by the speed; last m_driveShare eased towards
 * the gear ratio. */
void CobjetMotoHumain::DriveStep(int x, int y) {
  short ratio;
  int k;
  int t;
  int up;
  int f;

  if (gGameCheats & 0x10) {
    SpeedTimers();
  }
  if (m_motorKind == 3) {
    SimpleDrive(x, y);
    return;
  }
  m_sinceShift += m_frameMs;
  m_sinceUpshift += m_frameMs;
  GearboxStep();
  if (m_throttleHeld && !m_lastThrottleHeld && !m_clutchIn) {
    m_clutchRevs = m_engineSpeed;
  }
  ratio = 0x1000;
  m_gearTopSpeed = m_topSpeed;
  if (m_state->m_00 & 1 && m_braking) {
    if (!(m_lastState->m_00 & 1) && m_lastBraking && !m_clutchIn) {
      m_brakeThrottle = 1;
    }
  } else {
    m_brakeThrottle = 0;
  }
  k = 0x8000;
  if (!y) {
    if (m_brakeThrottle || m_boost) {
      if (m_motorKind == 2) {
        m_throttleRamp = 300;
      } else {
        m_throttleRamp += m_frameMs * 6;
      }
      if (m_throttleRamp > 300) {
        m_throttleRamp = 300;
      }
    } else if (m_throttleHeld) {
      if (m_motorKind == 1 && m_brakeSlide) {
        m_throttleRamp = 300;
      } else if (m_motorKind == 2) {
        m_throttleRamp += m_frameMs * 16;
      } else {
        m_throttleRamp += m_frameMs;
      }
      if (m_throttleRamp > 300) {
        m_throttleRamp = 300;
      }
    } else {
      m_throttleRamp -= m_frameMs;
      if (m_throttleRamp < 0) {
        m_throttleRamp = 0;
      }
    }
    if (m_throttleRamp <= 300) {
      k = m_throttleRamp * 0x8000 / 300;
    }
  }
  t = 0;
  if (m_throttleHeld || m_brakeThrottle) {
    t = 0x1000;
    if (y) {
      t = (x << 12) / 127;
    }
    m_torqueBoost = 0x1000;
    if (m_boost && m_heat < 0xCCC) {
      int g = 0x2000;

      if (gRace->m_race->m_settings->m_discipline == 7) {
        g = 0xB000;
      }
      m_torqueBoost = g;
      if (m_clutchIn < 0x1000 && m_motorKind != 2 && g > 0x1000) {
        m_torqueBoost = ((g - 0x1000) >> 1) + 0x1000;
      }
      t = 0x1000;
    }
  }
  if (m_throttle < t) {
    if (m_brakeThrottle) {
      m_throttle = t;
    } else {
      m_throttle += m_dt * k / 4096;
      if (m_throttle > t) {
        m_throttle = t;
      }
    }
  } else if (m_throttle > t) {
    m_throttle -= m_dt * 4;
    if (m_throttle < t) {
      m_throttle = t;
    }
  }
  up = 0;
  if (m_throttleHeld && m_clutchIn < 0x1000 &&
      (m_motorKind == 0 || m_motorKind == 2)) {
    int w = 0x800;

    if (y) {
      w = m_motor->m_idle + (0x800 - m_motor->m_idle) * x / 127;
    }
    if (m_engineSpeed < w) {
      up = 1;
      m_engineSpeed += (w - m_engineSpeed) / 16;
      m_clutchRevs = m_engineSpeed;
    }
  }
  if (!up && (!m_clutchIn || m_driveShare < 0x1000 ||
              (m_clutchIn < 0x1000 && !m_throttleHeld))) {
    EngineSpeedStep();
    if (m_clutchRevs > m_engineSpeed) {
      m_clutchRevs = m_engineSpeed;
    }
    if (m_brakeThrottle) {
      m_throttleOn = 1;
    }
  }
  ClutchStep();
  if (m_braking || m_holdStill) {
    int s = MotoForwardSpeed_11(this, 0);

    m_wheelSpeed = s;
    m_wheelSpeed = m_wheelSpeed < -m_topSpeed  ? -m_topSpeed
                   : m_wheelSpeed > m_topSpeed ? m_topSpeed
                                               : m_wheelSpeed;
    m_driveShare = 0x1000;
    if (m_state->m_onGround) {
      int kind = m_motorKind;

      if (kind) {
        if (m_state->m_frontDown) {
          if (m_holdStill) {
            f = m_motor->m_brakeTop;
            if (f < m_motor->m_brakeLow) {
              f = m_motor->m_brakeLow;
            }
          } else {
            int r = m_speed / (m_topSpeed / 4096);

            if (r > 0x1000) {
              r = 0x1000;
            }
            if (kind == 1) {
              r = MULSHIFT(r, r, 12);
            }
            f = MULSHIFT(m_motor->m_brakeTop - m_motor->m_brakeLow, r, 12);
            f += m_motor->m_brakeLow;
            if (kind == 1 && m_brakeTime < 400) {
              f = f * m_brakeTime / 400;
            }
          }
        } else {
          f = m_motor->m_brakeLow;
        }
      } else {
        int sp = m_speed;
        Motor *mo = m_motor;
        int hi = mo->m_brakeTop;
        int lo = mo->m_brakeLow;
        int r, s4, g;

        if (sp <= 0x1F000) {
          t = 0;
        } else {
          t = (sp - 0x1E000) / (m_topSpeed / 4096 - 30);
        }
        t = t < 0 ? 0 : t > 0x1000 ? 0x1000 : t;
        f = MULSHIFT(hi - lo, t, 12);
        f += lo;
        if (m_offRoad & 2) {
          f = MULSHIFT(f, 0x4CC, 12);
        }
        if (m_brakeTime > 400) {
          s4 = 0x1000;
        } else {
          s4 = MULSHIFT(0x333, (m_brakeTime << 12) / 400, 12) + 0x1000;
        }
        if (m_motorKind) {
          Vector3 n;
          Vector3 w;

          n = m_velocity;
          VecShr(&n, 5);
          VecSetLength(&n, 12);
          VecCopyL_11(&w, &m_turnDir);
          VecShr(&w, 14);
          w.vy = 0;
          VecSetLength(&w, 12);
          g = VecDotShift(&w, &n, 12);
          g = g >= 0 ? g : -g;
          g = MULSHIFT(g, m_motor->m_brakeYawLoss, 12);
        } else {
          int v;

          g = m_yawStep >> 4;
          g = MULSHIFT(g, mo->m_brakeYawLoss, 12);
          r = sp * 2 / (m_topSpeed / 4096);
          r = r < 0 ? 0 : r > 0x1000 ? 0x1000 : r;
          g = g * r / 4096;
          v = g >= 0 ? g : -g;
          g = 0x1000 - v;
        }
        if (g > 0x1000) {
          g = 0x1000;
        }
        if (g < 0) {
          g = 0;
        }
        s4 = MULSHIFT(s4, g, 12);
        f = MULSHIFT(f, s4, 12);
      }
      if (y && x) {
        int m = ((x << 12) / -127 - 0x800) * 2;

        if (m < 0) {
          m = 0;
        }
        f = MULSHIFT(f, m, 12);
      }
      m_drag.vz += f;
    }
  } else {
    int flag = 0;

    if (m_throttle > 0) {
      int s;

      if (InNeutral()) {
        EngageClutch();
      }
      s = WheelSpeedAt(0x1000);
      m_gearTopSpeed = s;
      if (m_topSpeed < s) {
        m_gearTopSpeed = m_topSpeed;
      }
      m_drive = DriveForce();
      if (m_overheated) {
        m_throttleHeld = 0;
        m_throttleOn = 0;
      }
      LimitDrive(&ratio);
      if ((u32)m_sinceHit < 4000) {
        if ((u32)m_sinceHit < 2000) {
          m_drive = m_drive / 2;
        } else {
          m_drive -= m_drive / 2 * ((u32)m_sinceHit - 2000) / 2000;
        }
      } else if (m_motorKind == 1 && m_brakeSlide) {
        m_drive = (IABS(m_slide) + 0x1000) * m_drive / 4096;
      }
      if (m_state->m_onGround) {
        Vector3 n;
        Vector3 u;

        n = m_heading;
        u = m_rearNormal;
        if (m_frontOnSurface4) {
          Vector3 z;

          VecSet(&z, 0, 0x1000, 0);
          VecCopyL_11(&u, &z);
        }
        VecShl(&u, 14);
        PlaneY26(&n, u);
        VecScaleToLength(&n, m_drive, 26);
        VecAdd(&m_force, &n);
      }
    }
    int d = 0;

    if (!m_throttle || y || flag) {
      if (m_state->m_onGround) {
        int m = 1000;
        int c = 200;

        if (m_motorKind == 2) {
          m = 300;
          c = 50;
        } else if (m_motorKind) {
          m = 600;
          c = 100;
        }
        d = m * m_speed / m_topSpeed + c;
      }
    }
    if (y) {
      d = d * (127 - x * 3 / 2) / 127;
      if (d < 0) {
        d = 0;
      }
    }
    m_drag.vz = d;
  }
  if (!m_state->m_onGround) {
    m_gearTopSpeed = m_topSpeed;
  }
  {
    volatile int unused UNUSED; // the frame's last 8 bytes
    short r = ratio;
    short c = m_driveShare;
    int d = MULSHIFT(0x800, r - c, 12);
    int lo = 0;
    int hi = 0x1000;

    if (IABS(d) < 0xCC) {
      if (c < r) {
        d = 0xCC;
        hi = r;
      } else if (r < c) {
        d = -0xCC;
        lo = r;
      } else {
        d = 0;
      }
    }
    m_driveShare += d;
    m_driveShare = m_driveShare < lo   ? lo
                   : m_driveShare > hi ? hi
                                       : m_driveShare;
  }
}

static inline void VecCopy_11(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

/* CobjetMotoHumain::DriveStep for the third motor kind (m_58 == 3), without the
 * gearbox or the torque curve: the brakes into the drag, or the drive force
 * (the motor's m_4C with the throttle, m_50 with the boost) along the heading
 * on the ground's plane, less as the speed nears the top. */
void CobjetMotoHumain::SimpleDrive(int x, int y) {
  int f = 0;
  Vector3 dir, n;

  if (!m_braking && m_throttleHeld) {
    if (m_state->m_backDown) {
      // Two statements: a single f = 1 here becomes f = (m_18 != 0),
      // an sltu, where the original keeps the branch
      f--;
      f += 2;
    }
  } else {
    f = 1;
  }
  if (m_state->m_onGround) {
    int v = MotoForwardSpeed_11(this, 0);
    int max = m_topSpeed;
    int r;

    m_wheelSpeed = v;
    if (v < -max) {
      r = -max;
    } else if (v <= max) {
      r = v;
    } else {
      r = max;
    }
    m_wheelSpeed = r;
  }
  m_drive = 0;
  if (!m_state->m_onGround || !f) {
    return;
  }
  if ((m_holdStill || (m_state->m_00 & 2)) && !(*(int *)m_52C & 0xFFFF0000)) {
    Motor *m = m_motor;
    int v = m->m_brakeTop;

    if (m_holdStill) {
      int lo = m->m_brakeLow;

      if (v < lo) {
        v = lo;
      }
    } else {
      int k = (m_speed << 12) / m_topSpeed;
      int lo = m->m_brakeLow;

      v = MULSHIFT(v - lo, k, 12);
      v += lo;
    }
    m_drag.vz += v;
    return;
  }
  if (m_boost) {
    f = m_motor->m_boostForce;
  } else if (m_state->m_00 & 1) {
    f = m_motor->m_4C;
    if (y) {
      f = f * x / 127;
    }
  } else {
    if (!m_52C[2]) {
      return;
    }
    f = 600;
    if (m_state->m_00 & 2) {
      m_pitchTorque.vx += 3000;
    }
  }
  dir = m_heading;
  if (m_state->m_backDown) {
    VecCopy_11(&n, &m_rearNormal);
  } else if (m_state->m_frontDown) {
    VecCopy_11(&n, &m_frontNormal);
  }
  VecShr(&dir, 14);
  PlaneY(&dir, n);
  {
    int r = MULSHIFT(m_speed / (m_topSpeed / 4096), 0xCCC, 12);
    int g;

    m_drive = g = MULSHIFT(f, 0x1000 - r, 12);
    VecScaleToLength(&dir, g, 12);
  }
  VecAdd(&m_force, &dir);
}

/* Drag: the speed squared times the motor's drag (5/3 of it in a mode),
 * less while m_slipstream counts down; a fixed one in one case. */
void CobjetMotoHumain::AirDrag() {
  if (m_speed > 0x1000) {
    int k = m_motor->m_drag;
    int d;

    if (gGameCheats & 4) {
      k = k * 5 / 3;
    }
    d = MULSHIFT(MULSHIFT(m_speed, m_speed, 12), k, 12) / 4096;
    if (d) {
      if (m_slipstream && m_boost) {
        d = d * ((0x1000 - m_slipstream) * 2 / 3 + 0x555) / 4096;
      }
      if (!m_state->m_onGround && m_flatTakeoff) {
        d = MULSHIFT(MULSHIFT(m_speed, m_speed, 12), 0x5000, 12) / 4096;
      }
    }
    m_drag.vz += d;
  }
  if (m_slipstream) {
    m_slipstream -= m_frameMs;
    if (m_slipstream < 0) {
      m_slipstream = 0;
    }
  }
}

/* The old chunk_12 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-13-langimg-chunk12.md). */

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopyF_12(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

static inline void VecCopyL_12(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

/* The slipstream: b behind o (ahead along o's heading, within its width)
 * builds up m_slipstream, which lowers the air's drag
 * (CobjetMotoHumain::AirDrag); checked the other way round too, once. */
void CobjetMotoHumain::Slipstream(CobjetMotoHumain *o, int again) {
  Vector3 d, h, p;
  int s, t;

  if (m_inSlipstream || m_entry->m_crashing || m_motorKind ||
      m_speed <= 0x1000) {
    return;
  }
  VecSubTo(&d, &o->m_pos, &m_pos);
  h = o->m_baseVelocity;
  h.vy = 0;
  VecSetLength(&h, 12);
  s = VecDotShift(&h, &d, 12);
  if (s < 0) {
    if (o->m_human && again) {
      o->Slipstream(this, 0);
    }
    return;
  }
  p.vx = h.vz;
  p.vy = 0;
  p.vz = -h.vx;
  t = abs(VecDotShift(&p, &d, 12));
  if (t > 0x1000 && s < t) {
    return;
  }
  m_slipstream += m_frameMs * 3;
  if (m_slipstream > 0x1000) {
    m_slipstream = 0x1000;
  }
  m_inSlipstream = 1;
}

/* The old chunk_12b: chunk_12's CobjetMotoHumain::GroundDrag
 * (docs/matching/issue-13-langimg-chunk12.md). It was built with -fno-gcse; it
 * matches with the bike file's flags since two of its reads of the motor are
 * written as the original's (below). */

extern "C" {
int MotoForwardSpeed_12b(CobjetMotoHumain *b, MotoState *m) asm(
    "ForwardSpeed__16CobjetMotoHumainP9MotoState");
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopyF_12b(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

static inline void VecCopyL_12b(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

/* The bike's drag on the ground: the rolling resistance and the slip's
 * (0x308), and the grip's (0x300) by the motor's kind, from the ends at
 * 0x104/0x10C of the motor (the grip ramp m_looseGroundTime for kind 2); a
 * wheelie held too long on kind 1 or 2 makes the owner fall (-4). Built with
 * -fno-gcse: with GCSE the motor's flags are kept in a register across the
 * second test, where the original loads them again. 0x14A read into a
 * variable before the two pointers are set (the original's load order),
 * the pointers declared without initializers and set after it, and a
 * motor pointer of its own in each branch (one shared pointer is one
 * pseudo, in one register everywhere). */
void CobjetMotoHumain::GroundDrag() {
  int f;

  if (!m_state->m_onGround) {
    return;
  }
  if (m_throttleHeld) {
    f = m_motor->m_rollingResistance;
  } else {
    f = m_motor->m_rollingResistance * 3;
  }
  if (m_offRoad & 1) {
    if (abs(MotoForwardSpeed_12b(this, 0)) > 0xF000) {
      f += MULSHIFT(0x36B0, abs(MotoForwardSpeed_12b(this, 0)), 12) /
           (m_topSpeed / 4096);
    }
  } else if (m_offRoad & 2) {
    if (m_motorKind == 2) {
      if (abs(MotoForwardSpeed_12b(this, 0)) > 0x7000) {
        f += MULSHIFT(0xFA0, abs(MotoForwardSpeed_12b(this, 0)), 12) /
             (m_topSpeed / 4096);
      }
    } else if (abs(MotoForwardSpeed_12b(this, 0)) > 0xF000) {
      f += MULSHIFT(0x1F40, abs(MotoForwardSpeed_12b(this, 0)), 12) /
           (m_topSpeed / 4096);
    }
  }
  m_drag.vz += f;
  if (m_motorKind == 2) {
    int dot = VecDotShift(&m_heading, &m_velocity, 31);

    if (m_offRoad & 2 && m_speed > 0x3000 && dot < 0x333) {
      m_sidewaysTime += m_frameMs;
      if (m_sidewaysTime > 150) {
        m_entry->m_crashAsk = -4;
        m_sidewaysTime = 0;
      }
    } else {
      m_sidewaysTime = 0;
    }
  }
  f = 0;
  if (m_motorKind == 1) {
    int a = m_braking;
    Vector3 *v;
    Vector3 *h;
    int dot;

    h = &m_heading;
    v = &m_velocity;
    if (a || (m_throttleHeld && !m_brakeSlide)) {
      int x, k;
      Motor *mo;

      m_sidewaysTime = 0;
      x = MotoForwardSpeed_12b(this, 0);
      if (x > 0xA000) {
        mo = m_motor;
        k = mo->m_looseGrip;
      } else if (x < 0) {
        mo = m_motor;
        k = mo->m_grip;
      } else {
        mo = m_motor;
        k = mo->m_grip - (mo->m_grip - mo->m_looseGrip) * x / 40960;
      }
      f = MULSHIFT(m_groundLoad, k, 12) / 4096;
      if (mo->m_gripFadeSpeed) {
        if (mo->m_gripFadeSpeed << 12 < m_speed) {
          f = 0;
        } else {
          f = f * (0x1000 - (m_speed << 12) / (mo->m_gripFadeSpeed << 12)) /
              4096;
        }
      }
    } else if (m_brakeSlide) {
      int c, w;
      Motor *mo = m_motor;

      f = MULSHIFT(m_groundLoad, mo->m_looseGrip, 12) / 4096;
      c = abs(m_slide);
      if (c > 0x1000) {
        c = 0x1000;
      }
      w = 0x1000 - m_speed / (m_topSpeed / 4096);
      if (w < 0x400) {
        w = 0x400;
      }
      c += w;
      if (c > 0x1000) {
        c = 0x1000;
      }
      f = f * c / 4096;
      if (m_speed <= 0x7FFF) {
        int g = MULSHIFT(m_groundLoad, mo->m_grip, 12) / 4096;

        f = g + MULSHIFT(f - g, m_speed, 12) / 8;
      }
    } else {
      f = MULSHIFT(m_groundLoad, m_motor->m_grip, 12) / 4096;
    }
    dot = VecDotShift(h, v, 31);
    if (m_speed > 0xA000 && (!m_throttleHeld ? dot < 0x199 : dot < -0x199)) {
      m_sidewaysTime += m_frameMs;
      if (m_sidewaysTime > 300) {
        m_entry->m_crashAsk = -4;
        m_sidewaysTime = 0;
      }
    } else {
      m_sidewaysTime = 0;
    }
  } else {
    Motor *mo = m_motor;

    if (mo->m_flags & 1 && m_leanState) {
      if (m_speed <= 0x9FFF) {
        f = MULSHIFT(m_groundLoad, mo->m_looseGrip, 12) / 4096;
      }
    } else {
      // The motor read from the bike again: GCSE then shares that load with mo,
      // and its m_20 is loaded again, as the original (mo->m_20 is shared)
      if (!(m_motor->m_flags & 1)) {
        if (m_offRoad & 2) {
          m_looseGroundTime += m_frameMs;
        } else if (m_looseGroundTime > 0) {
          m_looseGroundTime -= m_frameMs;
        } else {
          goto still;
        }
        m_looseGroundTime = m_looseGroundTime < 0     ? 0
                            : m_looseGroundTime > 300 ? 300
                                                      : m_looseGroundTime;
        if (m_offRoad & 2 || m_looseGroundTime >= 300) {
          m_looseGroundTime = 300;
          f = MULSHIFT(m_groundLoad, m_motor->m_looseGrip, 12) / 4096;
        } else if (m_looseGroundTime <= 0) {
          m_looseGroundTime = 0;
          f = MULSHIFT(m_groundLoad, m_motor->m_grip, 12) / 4096;
        } else {
          Motor *m3 = m_motor;

          f = MULSHIFT(m_groundLoad,
                       m3->m_grip - (m3->m_grip - m3->m_looseGrip) *
                                        m_looseGroundTime / 300,
                       12) /
              4096;
        }
        goto done;
      }
    still:
      // Stored before the motor is read: the store keeps GCSE from sharing the
      // load with mo's, so it's loaded again, as the original
      m_looseGroundTime = 0;
      {
        Motor *m2 = m_motor;

        f = MULSHIFT(m_groundLoad, m2->m_grip, 12) / 4096;
        if (m2->m_gripFadeSpeed) {
          if (m2->m_gripFadeSpeed << 12 < m_speed) {
            f = 0;
          } else {
            f = f * (0x1000 - m_speed / m2->m_gripFadeSpeed) / 4096;
          }
        }
      }
    }
  }
done:
  m_drag.vx += f;
  if (m_dragScale > 0 && m_dragScale != 0x1000) {
    m_drag.vx = m_drag.vx * m_dragScale / 4096;
  }
}

/* The old chunk_12c (to chunk_17's head) */

/* chunk_12 from CobjetMotoHumain::StepAfterHeading (0x8002A260) on
 * (docs/matching/issue-13-langimg-chunk12.md).
 */

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopyF_12c(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

static inline void VecCopyL_12c(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

void CobjetMotoHumain::StepAfterHeading() {}

/* The frame's move v turned by half the frame's turn (m_yawStep) when the
 * bike is on the ground and slow (under 1 m/s; not the second motor kind),
 * its length kept. */
void CobjetMotoHumain::TurnMove(Vector3 *v) {
  int ok = m_motorKind != 1;

  if (m_speed > 0x1000) {
    ok = 0;
  }
  if (ok && m_yawStep) {
    int a = m_yawStep / 2;

    a <<= 4;

    if (m_state->m_onGround && a) {
      int l = VecLength(v);
      Vector3 t, w;

      VecPerpYV(&t, v);
      a = MULSHIFT(a, l, 20);
      w = *v;
      if (a) {
        VecScaleToLength(&t, a, 26);
        VecAdd(&w, &t);
        VecScaleToLength(&w, abs(l), 23);
      }
      VecCopyL_12c(v, &w);
    }
  }
}

// The steering (RaceEntryStep): the stick's or the buttons' by the motor's
// flag 2, then the turn it makes
void CobjetMotoHumain::Steer(int x, int f) {
  m_yawStep = 0;
  if (m_motor->m_flags & 2) {
    SteerAnalog(x, f);
  } else {
    SteerDigital(x, f);
  }
  Turn();
}

void CobjetMotoHumain::Move() {
  Vector3 v, w, u;

  v = m_velocity;
  if (m_moveScale != 0x1000) {
    VecMulFix(&v, m_moveScale);
  }
  VecShl(&v, 3);
  v.vx = v.vx / 10 * m_frameMs / 100;
  v.vy = v.vy / 10 * m_frameMs / 100;
  v.vz = v.vz / 10 * m_frameMs / 100;
  if (!m_frontOnSurface1) {
    TurnMove(&v);
  }
  if (m_speed > 0x2000) {
    VecCopyL_12c(&m_moveDir, &v);
    VecSetLength64(&m_moveDir, 20);
  } else {
    VecCopyL_12c(&m_moveDir, &v);
    VecSetLength(&m_moveDir, 20);
  }
  VecShl(&m_moveDir, 6);
  VecCopyL_12c(&m_step, &v);
  VecShr(&v, 3);
  VecAddToV(&w, &m_state->m_pos, &v);
  VecCopyL_12c(&m_nextState->m_pos, &w);
  VecCopyL_12c(&m_lastFrontWheel, &m_placedFrontWheel);
  VecCopyL_12c(&m_lastRearWheel, &m_placedRearWheel);
  if (m_motorKind) {
    w = m_heading;
    VecShr(&w, 9);
    VecMulFix(&w, m_motor->m_halfWheelbase);
    VecAddToV(&u, &m_nextState->m_pos, &w);
    VecCopyL_12c(&m_frontWheel, &u);
    VecCopyL_12c(&w, &m_heading);
    VecShr(&w, 9);
    VecMulFix(&w, m_motor->m_wheelbase);
    VecSubToV(&u, &m_frontWheel, &w);
    VecCopyL_12c(&m_rearWheel, &u);
  } else {
    PlaceWheels(m_nextState);
  }
  VecCopyL_12c(&m_placedFrontWheel, &m_frontWheel);
  VecCopyL_12c(&m_placedRearWheel, &m_rearWheel);
}

// The pitch in the air, from the stick's y (steer; analog when f) or the
// buttons 0x100/0x200 into m_pitchRate (in the race's state 6, the stick
// sets the pitch itself); left alone (m_43D), the pitch follows the flight
// (the heading's slope against the move's), and it's kept within the
// motor's m_halfPi. In state 6 the scaled difference and its share of the
// input are in one variable (g), added to m_pitch as it is stored.
void CobjetMotoHumain::AirPitch(int steer, int f) {
  MotoState *m = m_state;
  int i;

  if (m->m_onGround) {
    if (m->m_00 & 0x200) {
      m_crouchReleased = 0;
    } else {
      m_crouchReleased = 1;
    }
    m = m_state;
    if (m->m_onGround) {
      return;
    }
  }
  if (!(m->m_00 & 0x200)) {
    m_crouchReleased = 1;
  }
  if (m_lastState->m_onGround) {
    m_airBraked = 0;
    m_pitchRate = 0;
    m_airPitch = 0;
    if (!gGameDifficulty) {
      m_airPitch = 1;
    } else if (gRace->m_race->m_settings->m_discipline == 6) {
      m_airPitch = 1;
    }
  } else {
    if (m_crouchReleased) {
      if (f) {
        if (gRace->m_race->m_settings->m_discipline == 6) {
          int a = abs(steer);
          int g, c;

          if (a < 15) {
            m_airPitch = 1;
            goto tail;
          }
          m_pitchRate = 0;
          g = 0;
          if (steer > 0) {
            g = -0x1000;
          } else if (steer < 0) {
            g = 0x1000;
          }
          c = m_pitch;
          g = (g - c) / 32;
          g = g * a / 127;
          m_airPitch = 0;
          m_pitch = c + g;
        } else if (abs(steer) < 15) {
          m_airPitch = 1;
        } else {
          m_airPitch = 0;
          m_pitchRate = (m_pitchRate + -(steer * 3 << 11) / 127) / 2;
        }
        goto tail;
      }
      if (m_state->m_00 & 0x200) {
        m_airPitch = 0;
        m_pitchRate = (m_pitchRate - 0x1000) / 2;
        goto tail;
      }
    }
    if (m_state->m_00 & 0x100) {
      m_airPitch = 0;
      m_pitchRate = (m_pitchRate + 0x1000) / 2;
      goto tail;
    }
    if (m_braking) {
      if (!m_airPitch) {
        m_airPitch = 1;
        goto tail;
      }
    } else if (!m_airPitch) {
      m_pitchRate -= m_pitchRate / 8;
    }
    if (gRace->m_race->m_settings->m_discipline == 6 && !m_airPitch) {
      m_airPitch = 1;
    }
  }
tail:
  if (m_braking) {
    m_airBraked = 1;
  }
  if (m_airPitch) {
    int d, e;

    m_pitchRate = 0;
    d = (m_heading.vy >> 14) - (m_moveDir.vy >> 14);
    m_pitchTorque.vx = 0;
    if (d >= -0x666) {
      if (d < 0x667) {
        e = d;
      } else {
        e = 0x666;
      }
    } else {
      e = -0x666;
    }
    d = e;
    m_pitch += d * 368 / 4096;
  }
  i = 0;
  while (m_motor->m_halfPi < m_pitch && i < 100) {
    m_pitch -= m_motor->m_halfPi;
    i++;
  }
  while (m_pitch < -m_motor->m_halfPi && i < 200) {
    i++;
    m_pitch += m_motor->m_halfPi;
  }
  if (i >= 100) {
    m_pitch = 0;
  }
}

// r clamped to 0..1 (4.12): the inner test on a copy, so that all three
// arms go into one temporary (chunk_10's CobjetMotoHumain::EngineTorque has the
// same clamp)
static inline int Clamp1(int r) {
  int s = r;

  return r < 0 ? 0 : s <= 0x1000 ? r : 0x1000;
}

/* on set in each arm (the copies' tails then cross-jump into the last's),
 * the slope shifted in place and negated in the product, the speed's
 * factor in a local of its own (docs/matching/issue-13-langimg-chunk12.md) */
/* The slope's pull along the ground's normal (front, back or both
 * wheels'), times a grip k that depends on the speed, the motor's kind and
 * flags; on the ground in race state 6, or in a mode, the slope is first
 * pushed towards level. */
void CobjetMotoHumain::GroundForce() {
  Vector3 n, t;
  int on = 0;
  int k, s, f, flat;

  m_groundLoad = 0;
  if (*(int *)m_52C) {
    if (m_state->m_frontDown || m_state->m_backDown) {
      on = 1;
      VecAddToV(&t, &m_frontNormal, &m_rearNormal);
      VecCopyL_12c(&n, &t);
      n.vy = 0;
      VecSetLength(&n, 12);
    }
  } else {
    MotoState *m = m_state;

    if (m->m_frontDown) {
      if (m->m_backDown) {
        on = 1;
        VecCopyF_12c(&n, &m_floorNormal);
      } else {
        on = 1;
        VecCopyF_12c(&n, &m_frontNormal);
      }
    } else if (m->m_backDown) {
      on = 1;
      VecCopyF_12c(&n, &m_rearNormal);
    }
  }
  if (!on) {
    return;
  }
  k = 0x62;
  if (m_frontOnSurface4 && !m_crouchRate) {
    int g;

    if (m_speed > 0x5000) {
      g = 0x400;
    } else {
      g = 0x1000 - (m_speed / 5 * 3) / 4;
    }
    k = g * k / 4096;
  }
  if (m_motorKind && m_boost) {
    k = 0x93;
  }
  if (m_motorKind == 3) {
    if (m_crouchRate > 0) {
      k = 0x93;
    }
    if (m_boost) {
      k = 0xC4;
    }
  }
  flat = 0;
  s = -n.vy;
  if (gRace->m_race->m_settings->m_discipline == 6 && m_throttleHeld) {
    s += 0x1000;
    s <<= 2;
    s = Clamp1(s) - 0x1000;
    flat = 1;
  }
  if (m_crouchForced) {
    s += 0x1000;
    s <<= 2;
    s = Clamp1(s) - 0x1000;
    flat = 1;
  }
  m_groundLoad = -s * k * m_motor->m_mass / 10;
  f = k * (m_motor->m_mass << 12) / 10;
  if (flat) {
    f = m_groundLoad;
  }
  t = n;
  VecMulShift(&t, f, 24);
  VecAdd(&m_force, &t);
}

void CobjetMotoHumain::ResetSuspension() {
  m_lastState->m_frontTravel = m_motor->m_frontRestTravel;
  m_state->m_frontTravel = m_motor->m_frontRestTravel;
  m_lastState->m_backTravel = m_motor->m_rearRestTravel;
  m_state->m_backTravel = m_motor->m_rearRestTravel;
}

/* The springs: each wheel's (front with the motion's 0x14 and 0x1C, rear with
 * 0x18 and 0x20) stiffness and damping, raised by the motor's tuning entry,
 * two thirds of it for a slow bike whose owner's value at 0x4FA is under
 * 0x1000, into the force's y at 0x2F8; then the value at 0x554's change
 * against 0x55C pushes it too, and kind 3 bikes in the air get a push along
 * their heading. */
void CobjetMotoHumain::Springs() {
  int half = 0;
  int kind;
  MotoState *m;
  int s;

  if ((u8)(m_motorKind - 1) < 2 && m_speed <= 0x1000) {
    half = m_entry->m_4FA < 0x1000;
  }
  m = m_state;
  if (m->m_frontDown) {
    Motor *mo = m_motor;
    int k = mo->m_frontStiffness;
    int d = mo->m_frontDamping;

    if (mo->m_usesSetup && !m_motorKind) {
      if (mo->m_config.m_setups[mo->m_setup].m_suspension == 1) {
        k += 1000;
        d += 100;
      } else if (mo->m_config.m_setups[mo->m_setup].m_suspension == 2) {
        k += 2000;
        d += 200;
      }
    }
    if (half) {
      k = k * 2 / 3;
    }
    m_force.vy +=
        k * (mo->m_frontRestTravel - m->m_frontTravel) / 0x20000 +
        (-d * (m->m_frontTravel - m_lastState->m_frontTravel) / m_dt >> 5);
  }
  kind = m_motorKind;
  m = m_state;
  if ((s8)kind) {
    s = m_crouchRate - m_lastCrouchRate;
    if (s) {
      Motor *mo = m_motor;

      s = s * mo->m_mass / m_dt;
      if (m->m_onGround) {
        int r;

        if (s < 0) {
          r = s * 3686;
        } else {
          int c = 0x1000;

          if (mo->m_usesSetup) {
            if ((s8)kind == 2 && gGameMode == 4) {
              c = 0xCCC;
            } else if (!mo->m_config.m_setups[mo->m_setup].m_suspension) {
              c = 0x1333;
            } else if (mo->m_config.m_setups[mo->m_setup].m_suspension == 2) {
              c = 0xCCC;
            }
          }
          if ((s8)m_motorKind == 3) {
            c = 0x1000;
          }
          do {
            r = s * c;
          } while (0);
        }
        m_force.vy += r / 4096;
      }
    }
    kind = m_motorKind;
    m = m_state;
    if ((s8)kind == 3 && !m->m_onGround && m_braking && s > 0) {
      Vector3 h, w;

      h = m_heading;
      VecShr(&h, 14);
      VecNegTo(&w, &h);
      VecCopyL_12c(&h, &w);
      VecMulFix(&h, s << 1);
      VecAdd(&m_force, &h);
    }
  }
  m = m_state;
  if (m->m_backDown) {
    Motor *mo = m_motor;
    int k = mo->m_rearStiffness;
    int d = mo->m_rearDamping;

    if (mo->m_usesSetup && !m_motorKind) {
      if (mo->m_config.m_setups[mo->m_setup].m_suspension == 1) {
        k += 1000;
        d += 100;
      } else if (mo->m_config.m_setups[mo->m_setup].m_suspension == 2) {
        k += 2000;
        d += 200;
      }
    }
    if (half) {
      k = k * 2 / 3;
    }
    m_force.vy +=
        k * (mo->m_rearRestTravel - m->m_backTravel) / 0x20000 +
        (-d * (m->m_backTravel - m_lastState->m_backTravel) / m_dt >> 5);
  }
}

/* A wheel's suspension travel (the front's with front set, else the
 * rear's) from the wheel's height: its speed limited both ways (for some
 * motors), then kept within the motor's range, the wheel moved with it. */
void CobjetMotoHumain::SuspensionTravel(int front) {
  if (front) {
    m_nextState->m_frontTravel =
        m_frontWheel.vy - m_frontGroundY + m_motor->m_frontTravelHalf;
    if (m_motorKind && m_nextState->m_frontDown) {
      MotoState *s = m_nextState;
      int t = m_dt2;
      int base = m_state->m_frontTravel;
      int d = s->m_frontTravel - base;
      int q = 0x4000000 / t;
      int v = MULSHIFT(d, MULSHIFT(q, q, 13), 13);
      Motor *m = m_motor;

      if (m->m_compressRate < v) {
        s->m_frontTravel = base + MULSHIFT(m->m_compressRate, t * t, 26);
      } else if (v < -m->m_extendRate) {
        s->m_frontTravel = base + MULSHIFT(-m->m_extendRate, t * t, 26);
        m_frontWheel.vy = m_nextState->m_frontTravel + m_frontGroundY -
                          m_motor->m_frontTravelHalf;
      }
    }
    if (m_nextState->m_frontTravel < m_motor->m_frontTravelMin) {
      m_nextState->m_frontTravel = m_motor->m_frontTravelMin;
      m_frontWheel.vy = m_nextState->m_frontTravel + m_frontGroundY -
                        m_motor->m_frontTravelHalf;
    } else {
      MotoState *s = m_nextState;
      int top = m_motor->m_frontTravelRange - m_motor->m_frontTravelTopGap;

      if (top < s->m_frontTravel) {
        s->m_frontTravel = top;
      }
    }
  } else {
    m_nextState->m_backTravel =
        m_rearWheel.vy - m_rearGroundY + m_motor->m_rearTravelHalf;
    if (m_motorKind && m_nextState->m_backDown) {
      MotoState *s = m_nextState;
      int t = m_dt2;
      int base = m_state->m_backTravel;
      int d = s->m_backTravel - base;
      int q = 0x4000000 / t;
      int v = MULSHIFT(d, MULSHIFT(q, q, 13), 13);
      Motor *m = m_motor;

      if (m->m_compressRate < v) {
        s->m_backTravel = base + MULSHIFT(m->m_compressRate, t * t, 26);
      } else if (v < -m->m_extendRate) {
        s->m_backTravel = base + MULSHIFT(-m->m_extendRate, t * t, 26);
        m_rearWheel.vy = m_nextState->m_backTravel + m_rearGroundY -
                         m_motor->m_rearTravelHalf;
      }
    }
    if (m_nextState->m_backTravel < m_motor->m_rearTravelMin) {
      m_nextState->m_backTravel = m_motor->m_rearTravelMin;
      m_rearWheel.vy =
          m_nextState->m_backTravel + m_rearGroundY - m_motor->m_rearTravelHalf;
    } else {
      MotoState *s = m_nextState;
      int top = m_motor->m_rearTravelRange - m_motor->m_rearTravelTopGap;

      if (top < s->m_backTravel) {
        s->m_backTravel = top;
      }
    }
  }
}

/* The old chunk_13 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-14-langimg-chunk13.md). */

static inline void VecCopyL_13(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void SetVec13(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

/* A wheel's ground: its place g moved to p; off the surface, p at the
 * wheel's ground height y (not under 0), the normal straight up, and 0;
 * on it, p on the face (its height if f, else pushed out of it), its
 * normal, and 1. RaceEntryStep does the same inline. */
int CobjetMotoHumain::GroundAt(CollPos *g, Vector3 *p, Vector3 *n, int y,
                               int f) {
  Vector3 m, t;
  int r = 1;

  t = *p;
  if (CollPosMove(g, p) != -1) {
    VecCopyL_13(p, &t);
    p->vy = y;
    if (y < 0) {
      p->vy = 0;
    }
    SetVec13(&m, 0, 0x4000000, 0);
    r = 0;
  } else if (f) {
    p->vy = CollFaceHeight(g->m_face, p, &m);
  } else {
    CollFacePushOut(g->m_face, p, p, &m);
  }
  VecCopyL_13(n, &m);
  return r;
}

// Called for their side effect; declared void so $v0 is free around them
void VecNegToV(Vector3 *d, Vector3 *s) __asm__("VecNegTo");
/* The bike's wheels on the ground (from chunk_38): the front and back
 * contacts' points (pf, pb) and normals (nf, nb), each taken when its
 * normal points up. On a bike (not kind 3) moving or on the ground with
 * the front down, a wheelie or stoppie by the slope across the bike
 * (m_sideSlope) tilts the front point, which is then put back on the ground. On
 * kind 3, a step too high for a wheel (0x114 front, 0x118 back) bounces the
 * velocity off it, and 0x52E/0x52F hold the wheels back at a wall. Then the
 * wheels are kept within the suspension's travel (the other wheel moved
 * when one is pushed up), the middle set between them, a fall flagged
 * (0x52C/0x52D) when a wheel lands, the pitch (0x154), the ground's normal
 * under the higher wheel (m_groundNormal) and the lean's limit (0x3B0). */
void CobjetMotoHumain::GroundContacts(Vector3 *p0, Vector3 *n0, Vector3 *p1,
                                      Vector3 *n1) {
  Vector3 nf;
  Vector3 nb;
  Vector3 pf;
  Vector3 pb;
  Vector3 o254;
  Vector3 o260;
  Vector3 d;
  Vector3 e;
  Vector3 h;
  Vector3 t;
  Vector3 i;
  Vector3 j;
  Vector3 k;
  Vector3 m;
  Vector3 l;
  int old24C;
  int old250;
  int fast;
  int gap;
  int st;
  int moved;

  nf = *n0;
  VecShr(&nf, 14);
  nb = *n1;
  VecShr(&nb, 14);
  pf = *p0;
  VecShl(&pf, 5);
  pb = *p1;
  VecShl(&pb, 5);
  o254 = m_frontNormal;
  o260 = m_rearNormal;
  old24C = m_frontGroundY;
  old250 = m_rearGroundY;
  if (nf.vy > 0) {
    VecCopyL_13(&m_frontNormal, &nf);
    m_frontGroundY = pf.vy;
  }
  if (nb.vy > 0) {
    VecCopyL_13(&m_rearNormal, &nb);
    m_rearGroundY = pb.vy;
  }
  m_sideSlopeOn = 0;
  m_sideSlope = 0;
  if (m_frontGroundY + m_motor->m_frontTravelHalf >= m_frontWheel.vy) {
    m_nextState->m_frontDown = 1;
  } else {
    m_nextState->m_frontDown = 0;
  }
  if (m_motorKind && m_motorKind != 3 && (m_throttleHeld || m_speed > 0x6000) &&
      m_nextState->m_frontDown) {
    int s, lim, a, sign, dt, y;
    Vector3 *pt;
    Vector3 *pi;
    Vector3 *pm;

    VecSubToV(&d, &m_frontWheel, &m_lastFrontWheel);
    VecShr(&d, 5);
    e.vx = d.vz;
    e.vy = 0;
    e.vz = -d.vx;
    VecSetLength(&e, 12);
    s = VecDotShift(&e, &m_frontNormal, 12);
    lim = 0x555;
    if (m_motorKind == 1) {
      lim = 0x666;
    }
    a = s >= 0 ? s : -s;
    if (a > lim) {
      // A copy of a for the limit's test and the other arm's difference, in $a3
      // as the original's (kept by OPAQUE, a workaround: CSE merges it with a),
      // made before the sign (its do { } while (0) keeps sched1 from moving it
      // above the copy)
      int aa = a;

      OPAQUE(aa);
      do {
        sign = 0;
      } while (0);
      if (s < 0) {
        sign = -1;
      } else if (s > 0) {
        sign = 1;
      }
      if (m_motorKind == 1) {
        if (aa < lim + 0x4CC) {
          s = (a - lim) * (lim + 0x4CC) / 1228;
          goto neg;
        }
      } else {
        s = ((aa - lim) << 12) / (0x1000 - lim);
      neg:
        if (sign < 0) {
          s = -(s >= 0 ? s : -s);
        }
      }
      VecCopyL_13(&h, &m_frontNormal);
      h.vy = 0;
      VecSetLength(&h, 12);
      VecSubToV(&t, &m_frontWheel, &m_lastFrontWheel);
      VecCopyL_13(&d, &t);
      dt = VecDotShift(&d, &h, 12);
      if (dt > 0) {
        if (m_motorKind == 1) {
          s = s * 2 / 3;
        } else {
          s = s / 2;
        }
      }
      m_lastFrontOnSurface1 = m_frontOnSurface1;
      {
        int r = FrontSurface();

        a = s >= 0 ? s : -s;
        if (r == 1) {
          m_frontOnSurface1 = r;
        } else {
          m_frontOnSurface1 = 0;
        }
      }
      if (m_frontOnSurface1) {
        s = a * 3 / 2;
      } else if (m_motorKind == 1) {
        if (a > 0x666) {
          s = (a - 0x666) * 3 + 0x666;
        }
      } else if (a > 0x800) {
        s = a * 4 - 0x1800;
      }
      if (s > 0x1000) {
        s = 0x1000;
      }
      if (sign < 0 && s > 0) {
        s = -s;
      }
      m_sideSlope = s;
      {
        // The product in a local after the store, so the store is scheduled
        // after the mflo (in the quotient's bgez's delay slot) and &i after the
        // division
        int q = (dt >= 0 ? dt : -dt) * (s >= 0 ? s : -s) / 4096;

        pi = &i;
        pt = &t;
        VecMulToK(pi, q, &h);
      }
      VecDivToV(pt, pi, 0x1000);
      VecAddToV(pi, &m_frontWheel, pt);
      VecCopyL_13(&m_frontWheel, &i);
      j = m_frontWheel;
      VecShr(&j, 5);
      if (GroundAt((CollPos *)m_frontColl, &j, &k, m_frontGroundY, 1)) {
        VecCopyL_13(&nf, &k);
        VecShr(&nf, 14);
        VecCopyL_13(&m_frontNormal, &nf);
        VecCopyL_13(&pf, &j);
        VecShl(&pf, 5);
        m_frontGroundY = pf.vy;
        if (m_motorKind != 1) {
          m_frontWheel.vy = pf.vy;
        }
      }
      y = m_nextState->m_pos.vy;
      pm = &m;
      VecAddToV(&l, &m_rearWheel, &m_frontWheel);
      VecDivToV(pm, &l, 2);
      VecCopyL_13(&m_nextState->m_pos, &m);
      if (m_motorKind == 1) {
        m_nextState->m_pos.vy = y;
      }
      m_sideSlopeOn = 1;
    }
  }
  {
    int f114;
    int f118;

    f114 = 0;
    f118 = 0;
    d = m_frontWheel;
    e = m_rearWheel;
    if (m_frontGroundY + m_motor->m_frontTravelHalf >= m_frontWheel.vy) {
      m_nextState->m_frontDown = 1;
    } else {
      m_nextState->m_frontDown = 0;
    }
    if (m_rearGroundY + m_motor->m_rearTravelHalf >= m_rearWheel.vy) {
      m_nextState->m_backDown = 1;
    } else {
      m_nextState->m_backDown = 0;
    }
    if (m_motorKind == 3) {
      fast = 0;
      gap = 0;
      st = m_speed * m_dt / 4096;
      st <<= 5;
      if (m_frontNormal.vy < 0xAAA) {
        int sp = ForwardSpeed(0);

        if (sp > 0) {
          int lo = m_frontWheel.vy;
          int top = st * 4;

          if (lo < old24C) {
            lo = old24C;
          }
          gap = m_frontGroundY - lo;
          if (m_boostButton) {
            top = st << 6;
          }
          if (m_frontNormal.vy < 0x555 && gap > 0x4000) {
            f114 = 1;
          } else if ((sp > 0x7FFF || !m_nextState->m_backDown) &&
                     (gap > 0x10000 || gap > top)) {
            f114 = 1;
          }
        }
      } else {
        int g = m_frontGroundY - m_frontWheel.vy;

        if (ForwardSpeed(0) > 0x1000 && g > 0x10000 && st * 2 < g &&
            !m_52C[3]) {
          f114 = 1;
          fast = 1;
        }
      }
      if (!f114) {
        if (gap > 0x10000) {
          int lo = m_frontWheel.vy;

          if (lo < old24C) {
            lo = old24C;
          }
          m_frontGroundY = lo + 0x10000;
        }
      }
      if (f114) {
        if (m_nextState->m_backDown) {
          Vector3 *pt = &t;
          Vector3 *ph = &h;

          m_frontGroundY = old24C;
          VecCopyL_13(&m_frontWheel, &m_lastFrontWheel);
          VecCopyL_13(&m_placedFrontWheel, &m_frontWheel);
          m_nextState->m_pos.vy += st;
          VecSubToV(pt, &m_frontWheel, &m_nextState->m_pos);
          VecSubToV(ph, &m_nextState->m_pos, pt);
          VecCopyL_13(&m_rearWheel, &h);
          m_pitchTorque.vx += st / 3;
          VecNegToV(&t, &m_velocity);
          VecDivToV(&h, &t, 2);
          VecCopyL_13(&m_velocity, &h);
          if (ForwardSpeed(0) < 0x4000) {
            VecMulToK(&h, -4, &m_heading);
            VecCopyL_13(&m_velocity, &h);
            VecShr(&m_velocity, 9);
          }
        } else {
          int dd;

          if (old24C < m_frontGroundY) {
            m_frontGroundY = old24C;
          }
          if (fast || (dd = VecDotShift(&m_frontNormal, &m_velocity, 12)) > 0) {
            m_velocity.vx = -m_velocity.vx / 2;
            m_velocity.vz = -m_velocity.vz / 2;
          } else {
            /* &t and &i in registers of their own before the
             * second call, &t in $s3: the bike's pointer then
             * skips it */
            Vector3 *pt;
            Vector3 *pi;

            h = m_frontNormal;
            VecMulFix(&h, dd);
            pt = &t;
            pi = &i;
            VecMulToK(&j, 3, &h);
            VecDivToV(pi, &j, 2);
            VecSubToV(pt, &m_velocity, pi);
            VecCopyL_13(&m_velocity, &t);
          }
        }
        UpdateSpeed();
        m_52C[2] = 0;
      }
      fast = 0;
      if (m_rearNormal.vy < 0x555) {
        int s0;

        h = m_heading;
        h.vy = 0;
        t = m_velocity;
        t.vy = 0;
        s0 = VecDotShift(&m_rearNormal, &m_heading, 26);
        if (VecDotShift(&h, &t, 26) < 0 && s0 > 0) {
          f118 = 0;
          if (m_rearGroundY - m_rearWheel.vy > 0x1000) {
            f118 = 1;
          }
        }
      } else {
        int g = m_rearGroundY - m_rearWheel.vy;

        if (ForwardSpeed(0) < -0x1000 && g > 0x10000 && st * 2 < g &&
            !m_52C[2]) {
          f118 = 1;
          fast = 1;
        }
      }
      if (f118 && !f114) {
        int dd;

        if (fast || (dd = VecDotShift(&m_rearNormal, &m_velocity, 12)) > 0) {
          h.vx = -m_velocity.vx / 2;
          h.vy = m_velocity.vy;
          h.vz = -m_velocity.vz / 2;
        } else {
          Vector3 *pi;
          Vector3 *pj;

          t = m_rearNormal;
          VecMulFix(&t, dd);
          pi = &i;
          pj = &j;
          VecMulToK(&k, 3, &t);
          VecDivToV(pj, &k, 2);
          VecSubToV(pi, &m_velocity, pj);
          VecCopyL_13(&h, &i);
        }
        if (m_nextState->m_frontDown) {
          VecCopyL_13(&m_velocity, &h);
          VecScaleToLength(&m_velocity, 0x10000, 24);
        } else {
          VecCopyL_13(&m_velocity, &h);
        }
        UpdateSpeed();
        if (m_speed < 0x800) {
          VecScaleToLength(&m_velocity, 0x10000, 24);
          UpdateSpeed();
        }
      }
      if (m_frontNormal.vy < 0x400) {
        int s0 = VecDotShift(&m_frontNormal, &m_heading, 26);
        int sp = ForwardSpeed(0);

        if (s0 > 0 && (sp > 0 || m_52C[2])) {
          if (m_state->m_onGround) {
            m_52C[2] = 1;
          }
        } else {
          m_52C[2] = 0;
        }
      } else if (m_52C[2] && m_frontWheel.vy <= m_frontGroundY &&
                 m_frontGroundY - 0xAAAA < m_frontWheel.vy) {
        m_52C[2] = 0;
      }
      if (m_rearNormal.vy < 0x400) {
        if (VecDotShift(&m_rearNormal, &m_heading, 26) < 0) {
          int sp = ForwardSpeed(0);

          if (m_state->m_onGround && sp < 0x1000 && sp >= -0x1FFF) {
            m_52C[3] = 1;
          }
        } else {
          m_52C[3] = 0;
        }
      } else if (m_52C[3] && m_rearWheel.vy <= m_rearGroundY &&
                 m_rearGroundY - 0xAAAA < m_rearWheel.vy) {
        m_52C[3] = 0;
      }
      if (m_52C[2] && old24C < m_frontGroundY) {
        m_frontGroundY = old24C;
        VecCopyL_13(&m_frontNormal, &o254);
        if (ForwardSpeed(0) > 0 && m_frontWheel.vy < m_rearWheel.vy) {
          VecSubToV(&h, &m_lastFrontWheel, &m_frontWheel);
          h.vy = 0;
          if (VecDotShift(&m_frontNormal, &h, 17) > 0) {
            VecAdd(&m_frontWheel, &h);
            VecAdd(&m_state->m_pos, &h);
            VecAdd(&m_rearWheel, &h);
          }
        }
      }
      if (m_52C[3] && old250 < m_rearGroundY) {
        m_rearGroundY = old250;
        VecCopyL_13(&m_rearNormal, &o260);
        if (m_frontWheel.vy > m_rearWheel.vy) {
          VecSubToV(&h, &m_lastRearWheel, &m_rearWheel);
          h.vy = 0;
          if (VecDotShift(&m_rearNormal, &h, 17) > 0) {
            VecAdd(&m_frontWheel, &h);
            VecAdd(&m_state->m_pos, &h);
            VecAdd(&m_rearWheel, &h);
          }
        }
      }
    }
    SuspensionTravel(1);
    moved = 0;
    {
      Motor *mo = m_motor;
      int y = m_frontGroundY;
      int g = m_frontWheel.vy;
      int top = mo->m_frontTravelMin + y - mo->m_frontTravelHalf;

      if (top >= g) {
        m_frontWheel.vy = top;
        m_nextState->m_frontDown = 1;
        if (m_motorKind) {
          // the front wheel read first, as the original loads it
          int fy = m_frontWheel.vy;
          int mid = m_nextState->m_pos.vy;
          int o = m_rearWheel.vy;

          m_rearWheel.vy = mid - (fy - mid);
          if (o < m_rearWheel.vy) {
            m_rearWheel.vy = o;
          } else {
            moved = 1;
          }
        }
      } else if (y + mo->m_frontTravelHalf - mo->m_frontTravelTopGap >= g) {
        m_nextState->m_frontDown = 1;
      } else {
        m_nextState->m_frontDown = 0;
      }
    }
    if (m_rearGroundY + m_motor->m_rearTravelHalf >= m_rearWheel.vy) {
      m_nextState->m_backDown = 1;
    } else {
      m_nextState->m_backDown = 0;
    }
    SuspensionTravel(0);
    {
      Motor *mo = m_motor;
      int y = m_rearGroundY;
      int g = m_rearWheel.vy;
      int top = mo->m_rearTravelMin;
      top += y;
      top -= mo->m_rearTravelHalf;

      if (top >= g) {
        m_rearWheel.vy = top;
        m_nextState->m_backDown = 1;
        if (m_motorKind) {

          if (!m_nextState->m_frontDown) {
            int up = m_velocity.vy > -0x20000;

            if (!m_lastState->m_onGround && m_airTime > 200) {
              up = 0;
            }
            if (m_braking) {
              up = 0;
            }
            if (up) {
              int dy = m_rearWheel.vy - e.vy;

              if (dy > 0) {
                m_nextState->m_pos.vy += dy;
                m_frontWheel.vy += dy;
              }
            } else {
              int o = m_frontWheel.vy;
              int n = m_nextState->m_pos.vy +
                      (m_nextState->m_pos.vy - m_rearWheel.vy);

              m_frontWheel.vy = n;
              if (o < n) {
                m_frontWheel.vy = o;
              } else {
                Motor *m2 = m_motor;
                int y2 = m_frontGroundY;
                int t2 = m2->m_frontTravelMin + y2 - m2->m_frontTravelHalf;

                moved = 1;
                if (t2 >= n) {
                  m_frontWheel.vy = t2;
                  m_nextState->m_frontDown = 1;
                } else if (y2 + m2->m_frontTravelHalf -
                               m2->m_frontTravelTopGap >=
                           n) {
                  m_nextState->m_frontDown = 1;
                } else {
                  m_nextState->m_frontDown = 0;
                }
              }
            }
          }
        }
      } else if (y + mo->m_rearTravelHalf - mo->m_rearTravelTopGap >= g) {
        m_nextState->m_backDown = 1;
      } else {
        m_nextState->m_backDown = 0;
      }
    }
    if (!*(u16 *)m_52C) {
      if (m_motorKind == 3) {
        if (!f114) {
          int dy =
              (m_rearWheel.vy + m_frontWheel.vy) / 2 - m_nextState->m_pos.vy;

          if (dy >= 0) {
            m_nextState->m_pos.vy += dy;
          }
        }
      } else if (m_nextState->m_backDown || m_nextState->m_frontDown) {
        m_nextState->m_pos.vy = (m_rearWheel.vy + m_frontWheel.vy) / 2;
      }
    } else if (m_52C[0] && m_nextState->m_frontDown) {
      m_entry->m_crashAsk = -1;
      m_52C[0] = 0;
      m_52C[2] = 0;
      m_52C[3] = 0;
    } else if (m_52C[1] && m_nextState->m_backDown) {
      m_entry->m_crashAsk = -2;
      m_52C[1] = 0;
      m_52C[2] = 0;
      m_52C[3] = 0;
    }
    {
      int len;

      VecSubToV(&h, &m_frontWheel, &m_rearWheel);
      h.vy = m_frontGroundY - m_rearGroundY;
      VecShr(&h, 5);
      len = VecLength(&h);
      if (len > 0 && (m_nextState->m_backDown || m_nextState->m_frontDown)) {
        m_groundPitch = -(((m_frontGroundY - m_rearGroundY) >> 5 << 12) / len);
      } else {
        m_groundPitch = 0;
      }
    }
    if (m_frontNormal.vy < m_rearNormal.vy) {
      VecCopyL_13(&m_groundNormal, &m_frontNormal);
    } else {
      VecCopyL_13(&m_groundNormal, &m_rearNormal);
    }
    if (m_motorKind && moved) {
      int a;

      VecSubToV(&i, &m_frontWheel, &m_rearWheel);
      VecCopyL_13(&t, &i);
      VecSetLength(&t, 17);
      t.vy >>= 5;
      a = -t.vy;
      {
        int v = a < -0xE66 ? -0xE66 : a > 0xE66 ? 0xE66 : a;

        m_pitch = v;
      }
    }
  }
}

/* On both wheels (CobjetMotoHumain::Landing): a velocity v going into the
 * ground (of normal n) turned along it, by k of the difference (the
 * suspension's share, all of it in some cases), less a margin by the motor's
 * kind and setup; its length kept if it grew (or if f), and cut at speed by the
 * motor's m_168. 1 when it changed. */
int CobjetMotoHumain::FollowGround(Vector3 *v, Vector3 n, int k, int f) {
  int r;
  int dot = VecDotShift(v, &n, 12);

  r = 0;
  if (dot < 0) {
    int len = VecLength64(v);
    int h = 0;
    int y, d;
    int lim, kind, div;

    if (n.vy) {
      h = -MathShlDiv(MULSHIFT(v->vx, n.vx, 12) + MULSHIFT(v->vz, n.vz, 12), 12,
                      n.vy);
    }
    y = v->vy;
    d = h - y;
    if (gRace->m_race->m_settings->m_discipline == 6) {
      if (d > 0x10000) {
        d -= 0x10000;
      } else {
        d = 0;
      }
      if (m_groundTime >= 200) {
        if (n.vy >= 0xFC1) {
          k = 0x200;
        } else {
          k = 0x1000;
        }
      } else {
        k = 0x200;
      }
    }
    kind = m_motorKind;
    if (kind == 1) {
      k = 0x1000;
      lim = 8;
      div = 8;
      if (m_motor->m_usesSetup) {
        int g = m_motor->m_config.m_setups[m_motor->m_setup].m_suspension;

        if (g == 0) {
          lim = 6;
        } else if (g == 1) {
          lim = 8;
          div = 7;
        } else if (g == 2) {
          lim = 10;
          div = 6;
        }
      }
      if (d > lim << 17) {
        d -= lim << 17;
      } else {
        d /= div;
      }
    } else if (kind == 3) {
      k = 0x1000;
      if (d > 0x100000) {
        d -= 0x100000;
      } else {
        d /= 16;
      }
    }
    if (d) {
      if (k != 0x1000) {
        d = MULSHIFT(d, k, 12);
      }
      if (d) {
        int big, l;

        r = 1;
        v->vy = y + d;
        l = VecLength64(v);
        big = l ? (f || l > len + 0x2000) : 0;
        if (big) {
          VecScaleToLength(v, len, 24);
          if (m_speed > 0x5000) {
            int t = d >> 5;

            t = 0x1000 - t / m_motor->m_dropLoss;

            if (t < 0xC00) {
              t = 0xC00;
            }
            {
              int vy = v->vy;

              VecMulFix(v, t);
              v->vy = vy;
            }
          }
        }
      }
    }
  }
  return r;
}

/* The same on one wheel: v's vertical part eased towards the ground's
 * plane, by less off the road. 1 when it changed. */
int CobjetMotoHumain::FollowGround1(Vector3 *v, Vector3 n) {
  int r = 0;
  int len, d;

  if (VecDotShift(v, &n, 17)) {
    len = VecLength64(v);
    d = 0;
    if (n.vy) {
      d = -MathShlDiv(MULSHIFT(v->vx, n.vx, 12) + MULSHIFT(v->vz, n.vz, 12), 12,
                      n.vy);
    }
    d -= v->vy;
    if (m_offRoad) {
      d /= 16;
    } else if (d > 0) {
      if (d > 0x100000) {
        d -= 0x100000;
      } else if (d > 0x10000) {
        d /= 5;
      } else {
        d >>= 6;
      }
    } else if (d < -0x60000) {
      d = -0x60000;
    } else if (d < -0x10000) {
      d /= 2;
    } else {
      d /= 64;
    }
    if (d) {
      v->vy += d;
      if (VecLength64(v) > 0x20000) {
        VecScaleToLength(v, len, 25);
      }
      r = 1;
    }
  }
  return r;
}

// The rate's old value saved before the rate is computed: with the store in
// between, the channel's value is read again after its test, as the original.
void CobjetMotoHumain::CrouchStep(int a, int c) {
  if (m_motorKind) {
    int old, on, s;
    u8 k;

    m_crouch.m_rate = 0x428;
    m_crouch.m_lead = 0x249;
    on = (m_state->m_00 & 0x200) != 0;
    old = m_crouch.m_value;
    if (on && c && a < 63) {
      on = 0;
    }
    k = m_motorKind;
    if ((u32)(k - 1) < 2 && m_braking) {
      if (m_frontNormal.vy < 0xF80 || m_rearNormal.vy < 0xF80) {
        m_crouchForced = 1;
      }
      if ((s8)k == 1 && m_speed <= 0xEFFF) {
        m_crouchForced = 0;
      }
    }
    if (m_crouchForced) {
      on = 1;
    }
    if (m_state->m_onGround) {
      if (on && (!m_crouchState || (m_crouchState == 2 && m_crouchRate > 0 &&
                                    m_crouchRate - m_lastCrouchRate < 0))) {
        m_crouchState = 1;
      }
      if (m_crouchState == 1) {
        if (on) {
          if (m_crouchForced && m_speed <= 0x7FFF) {
            m_crouchState = 3;
            m_crouchForced = 0;
          } else {
            m_crouch.m_lead = 0x400;
            m_crouch.m_rate = 0x451;
            m_crouch.m_target = 0;
            m_crouch.Step(m_frameMs);
          }
          if (m_crouchForced && m_crouch.m_value < 33) {
            m_crouch.m_value = 0;
            m_crouchState = 2;
            m_crouchForced = 0;
          }
        } else {
          m_crouchState = 2;
        }
      }
      if (m_crouchState == 3) {
        m_crouch.m_lead = 0x100;
        m_crouch.m_rate = 0x333;
        m_crouch.m_target = 0x1000;
        m_crouch.Step(m_frameMs);
      } else if (m_crouchState == 2) {
        m_crouch.m_lead = 0x400;
        m_crouch.m_rate = 0x451;
        m_crouch.m_target = 0x1000;
        m_crouch.Step(m_frameMs);
      }
    } else {
      m_crouch.m_lead = 0x400;
      m_crouch.m_rate = 0x451;
      m_crouchState = 2;
      m_crouch.m_target = 0x1000;
      m_crouch.Step(m_frameMs);
    }
    if ((u32)(m_crouchState - 2) < 2 && m_crouch.m_value > 0xFE0) {
      m_crouch.m_value = 0x1000;
      m_crouchState = 0;
    }
    m_lastCrouchRate = m_crouchRate;
    s = ((m_crouch.m_value - old) << 12) / m_dt;
    m_crouchRate = s;
    if (m_state->m_onGround) {
      m_flatTakeoff = 0;
      if (!m_nextState->m_onGround) {
        if (s) {
          m_takeoffCrouchRate = s;
        } else if (m_motorKind == 2) {
          m_flatTakeoff = 1;
        }
        m_crouchForced = 0;
      }
    }
  }
}

/* The old chunk_14 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-15-langimg-chunk14.md). */

static inline void VecCopyL_14(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecZero_12c(Vector3 *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

// Small values (within 1310) cut to 0
static inline int DeadZone14(int x) { return x < -1310 ? x : x < 1311 ? 0 : x; }

/* A landing's speed gained or lost, v (m/s in 4.12, below 0 lost), shown
 * on the bike's screen as "+n" in green or "-n" in red, in the units
 * chosen, when it's big enough (not in some modes), for the bike's race entry
 * (its index in the race, its screen's). */
void MotoShowLandingSpeed(RaceEntry *e, int v) {
  CModuleMr3 *g = gRace;
  int k = e->m_index;

  if (!g->m_replaying && gGameMode != 2 && gGameMode && g && k != -1) {
    char sign = '+';
    int col = 0xFF00;
    int n;

    if (v < 0) {
      v = -v;
      col = 0xFF;
      sign = '-';
    }
    gTextBuf = sign;
    n = SpeedInUnits(v);
    // km/h or mph, read through gGameStatePtr (as the original: a load, not a
    // la)
    if (((GameState *)gGameStatePtr)->m_settings.m_speedUnits) {
      if (n < 6) {
        return;
      }
      sprintf(&gTextBuf + 1, "%d KMH", n);
    } else if (n >= 4) {
      sprintf(&gTextBuf + 1, "%d MPH", n);
    }
    if (n >= 6) {
      HudText *t;

      HudListRemoveId(gHud, k + 1);
      t = HudListAddText(gHud, gRace->m_hudScreen[k], &gTextBuf, 0x800000, 0x38,
                         col, k + 1);
      if (t) {
        t->m_font = 18;
        t->m_align = 16;
        t->m_life = 2000;
        t->m_mask = 2;
      }
    }
  }
}

static inline void SVecZero_12c(SVECTOR *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

/* The bike's state on the ground stepped: its landing measured (the
 * fall's slope m_takeoffSlope, the shake at 0x5E), whether it crashes (0x187
 * of its owner: -1 or -2), the lean at 0x42A from the landing's slope,
 * then CobjetMotoHumain::CrouchStep, and on the ground the suspension's grip
 * handed to CobjetMotoHumain::FollowGround (on both wheels) or
 * CobjetMotoHumain::FollowGround1 (on one). The wheels' fractions: the first in
 * a variable of its own (q, so that it stays local to the block) and each
 * divisor in its own (t, u). The m_58 == 2 test's constant is a local set just
 * before the velocity's address (v): it is then loaded ahead of m_58 and gets
 * the original's $a1, and v stays right after the second division (the
 * halving's sra goes in the test's delay slot). The second argument is copied
 * into a local for CobjetMotoHumain::CrouchStep (the two arguments' saved
 * registers come out as the original's). The second normal's sum is in a block
 * of its own, so its address is taken after the call (an inline's parameter
 * would be computed before it and kept in $s0), with an unused vector before it
 * so that it lands at 0x40, past the 0x30 the argument copy for
 * CobjetMotoHumain::FollowGround1 takes again. */
void CobjetMotoHumain::Landing(int a1, int a2) {
  Vector3 n;
  MotoState *m, *m2;
  Motor *mo;
  int c2 = a2;

  if (!m_motorKind) {
    int s;

    if ((s = FrontSurface()) < 4 && s > 0) {
      if (m_sinceRoad < 301) {
        m_briefOffRoad = 1;
      } else {
        m_briefOffRoad = 0;
      }
    } else if (m_state->m_onGround) {
      if (m_briefOffRoad && m_looseGroundTime) {
        m_looseGroundTime = 300;
      }
      m_sinceRoad = 0;
      m_briefOffRoad = 0;
    }
    if (m_speed < m_topSpeed / 3) {
      m_briefOffRoad = 0;
    }
    m_sinceRoad += m_frameMs;
  }
  m = m_nextState;
  m_144 = 0;
  if (m->m_frontDown && m->m_backDown) {
    m->m_onGround = 1;
  } else if (m->m_frontDown || m->m_backDown) {
    m->m_onGround = 1;
  } else {
    m->m_onGround = 0;
  }
  if (!m_nextState->m_onGround) {
    if (m_state->m_onGround && m_lastState->m_onGround) {
      m_airTime = 0;
    }
    m_airTime += m_frameMs;
    if (!m_nextState->m_onGround) {
      goto done;
    }
  }
  {
    int on = 0;
    int k = -1;
    int lim3;

    if (!m_state->m_onGround) {
      m_inAir = 1;
      m_touchdownTime = 0;
      m_groundTime = 0;
      if (m_speed) {
        m_takeoffSlope = ((m_velocity.vy >> 5) << 12) / m_speed;
      } else {
        m_takeoffSlope = 0;
      }
      if (m_motorKind) {
        m_takeoffPitch = m_lastPitch;
        if (m_takeoffPitch < -0xE66 && m_velocity.vy < -0xA0000 &&
            m_airTime > 300) {
          on = 1;
          k = -2;
        }
      }
    }
    if (m_inAir && m_nextState->m_frontDown && m_nextState->m_backDown) {
      int x;
      u8 kind;

      m_inAir = 0;
      m_groundTime = 0;
      if (m_airTime > 200) {
        m_landed = 1;
      }
      x = abs(m_takeoffSlope) * (m_speed / 4096) / 8 * 255 / 4096;
      if (x > 255) {
        x = 255;
      }
      m_landVolume = x;
      kind = m_motorKind;
      m_landingBoost = 0;
      m_landingJolt = 0;
      m_landingLoss = 0;
      if (m_motorKind && m_motorKind != 3) {
        int d = m_pitch - m_takeoffPitch;
        int t = m_touchdownTime + m_frameMs;
        int r = d * 1000 / t;
        int lim2;

        int lim = 15000;

        if (!gGameDifficulty) {
          lim = 27000;
        }
        Motor *mo1 = m_motor;

        if (mo1->m_usesSetup &&
            !mo1->m_config.m_setups[mo1->m_setup].m_suspension) {
          lim += 10000;
          d -= d / 5;
        }
        if ((s8)kind == 1) {
          lim += 12000;
        }
        if (abs(r) > lim || d < -0xE10) {
          on = 1;
          k = -1;
        } else if (d > 0xA28) {
          on = 1;
          k = -2;
        }
        if (!on) {
          Vector3 sum;

          VecAddToV(&sum, &m_frontNormal, &m_rearNormal);
          VecCopyL_14(&n, &sum);
          VecSetLength(&n, 12);
          if (n.vy > 0xFE0 && abs(m_frontGroundY - m_rearGroundY) < 0x4000) {
            int ad = abs(d);

            if (ad > 400) {
              int dv = 0xC80;

              if (d > 0) {
                dv = 0x898;
              }
              m_landingLoss = ((ad - 400) << 11) / dv;
              m_landingLoss = m_landingLoss < 0       ? 0
                              : m_landingLoss > 0x800 ? 0x800
                                                      : m_landingLoss;
            }
          } else if (m_pitch > 0 || m_frontGroundY < m_rearGroundY) {
            if (m_throttleHeld && m_airTime > 200) {
              m_landingLoss = -abs(m_pitch);
              m_landingLoss = m_landingLoss < -0x1000 ? -0x1000
                              : m_landingLoss > 0     ? 0
                                                      : m_landingLoss;
            }
          } else if (m_pitch < 0 && m_airTime > 200) {
            int t = m_takeoffSlope + m_pitch;

            m_landingLoss = abs(t) / 2 + abs(d * t / 2) / 4096;
            m_landingLoss = m_landingLoss < 0       ? 0
                            : m_landingLoss > 0x800 ? 0x800
                                                    : m_landingLoss;
          }
          if (m_motorKind == 1) {
            m_landingLoss /= 8;
          }
          if (m_landingLoss < 0) {
            m_landingBoost = -m_landingLoss * 2;
          } else {
            m_landingJolt = m_landingLoss * 2;
          }
        }
        lim2 = 1000;
        if (m_speed) {
          lim2 = 6000 / m_speed / 4096;
        }
        lim2 = lim2 < 180 ? 180 : lim2 > 1000 ? 1000 : lim2;
        if (m_airTime < lim2) {
          on = 0;
        }
      }
      if (gRace->m_race->m_settings->m_discipline == 5 &&
          (m_frontWheel.vy < 0x3333 || m_rearWheel.vy < 0x3333) &&
          m_airTime > 180) {
        on = 1;
        k = VecDotShift(&m_velocity, &m_heading, 26) > 0 ? -1 : -2;
        if (!m_surface6Armed || (FrontSurface() != 6 && RearSurface() != 6) ||
            RaceEntryPathDone(m_entry)) {
          on = 0;
        }
      }
    }
    lim3 = m_motorKind == 3 ? 2000 : 3000;
    if (on) {
      if ((u32)m_sinceCrash < (u32)lim3) {
        on = 0;
      }
      if (on) {
        m_inAir = 0;
        m_groundTime = 0;
        SVecZero_12c((SVECTOR *)&n);
        m_entry->m_crashAsk = k;
      }
    }
    if (m_inAir) {
      m_touchdownTime += m_frameMs;
    } else {
      m_groundTime += m_frameMs;
      if (m_groundTime < 0) {
        m_groundTime = 0;
      }
    }
  }
done:
  CrouchStep(a1, c2);
  m2 = m_nextState;
  if (m2->m_frontDown && m2->m_backDown) {
    if (m_motorKind) {
      Vector3 *v;
      int h, f, g, r, t, q, u;

      {
        Vector3 unused UNUSED, s;

        VecAddToV(&s, &m_frontNormal, &m_rearNormal);
        VecCopyL_14(&n, &s);
      }
      VecSetLength(&n, 12);
      mo = m_motor;
      t = mo->m_frontTravelRange - mo->m_frontTravelTopGap -
          mo->m_frontTravelMin;
      q = ((m_nextState->m_frontTravel - mo->m_frontTravelMin) << 12) / t;
      u = mo->m_rearTravelRange - mo->m_rearTravelTopGap - mo->m_rearTravelMin;
      r = ((m_nextState->m_backTravel - mo->m_rearTravelMin) << 12) / u;
      int two = 2;
      v = &m_velocity;
      q = 0x1000 - q;
      r = 0x1000 - r;
      h = (r + q) / 2;
      if (m_motorKind == two) {
        g = 0x1000;
        if (mo->m_usesSetup) {
          if (gGameMode == 4) {
            g = 0x4CC;
          } else {
            int e = mo->m_config.m_setups[mo->m_setup].m_suspension;

            if (!e) {
              g = 0x800;
            } else if (e == 1) {
              g = 0x666;
            } else {
              g = 0x4CC;
            }
          }
        }
        if (m_speed < 0x6000 || h < 0xC00) {
          h = 0;
        } else {
          h = (h - 0xC00) * 4;
          if (g < h) {
            h = g;
          }
        }
      } else {
        h += 0x800;
        h = h < 0 ? 0 : h > 0x1000 ? 0x1000 : h;
        if (m_groundTime < 200 || n.vy > 0xF80) {
          h = 0x80;
        }
      }
      if (m_crouchForced && h > 0xAAA) {
        h = 0xAAA;
      }
      f = h < 0 ? 0 : h > 0x1000 ? 0x1000 : h;
      if (FollowGround(v, n, f, 0)) {
        UpdateSpeed();
      }
      if (m_groundTime < 400 && !m_entry->m_crashAsk) {
        int a, t;

        if (m_airBraked && m_speed) {
          m_airBraked = 0;
          m_landingLoss -= 0x1666000 / m_speed;
        }
        a = m_landingLoss;
        if (a <= 0) {
          t = m_speed * -a / 4096;
          if (t >= 2) {
            MotoShowLandingSpeed(m_entry, t);
          }
        } else {
          t = m_speed * a / 4096;
          if (t >= 3) {
            MotoShowLandingSpeed(m_entry, -t);
          }
        }
        if (m_landingLoss) {
          VecMulFix(v, 0x1000 - m_landingLoss);
          m_landingLoss = 0;
          UpdateSpeed();
        }
      } else {
        m_landingLoss = 0;
      }
    } else if (m_speed > 0) {
      Vector3 *p = &m_frontNormal;
      Vector3 *v = &m_velocity;
      int d = VecDotShift(p, v, 17);
      Vector3 *q = &m_rearNormal;

      if (VecDotShift(q, v, 17) < d) {
        VecCopyL_14(&n, p);
      } else {
        VecCopyL_14(&n, q);
      }
      if (FollowGround1(v, n)) {
        UpdateSpeed();
      }
    }
  }
  VecCopyL_14(&m_floorNormal, &m_groundNormal);
}

void CobjetMotoHumain::UpdateSpeed() {
  Vector3 *v;

  m_velocity.vx = DeadZone14(m_velocity.vx);
  m_velocity.vy = DeadZone14(m_velocity.vy);
  m_velocity.vz = DeadZone14(m_velocity.vz);
  v = &m_velocity;
  m_speed = VecLength(v) >> 5;
  if ((m_lastState->m_onGround || m_state->m_onGround) &&
      m_topSpeed < m_speed) {
    m_speed = m_topSpeed;
    VecScaleToLength(v, abs(m_topSpeed << 5), 24);
  }
  if (m_speed) {
    m_fwdSpeedValid = 0;
  } else {
    SetForwardSpeed(0);
    m_fwdSpeedValid = 1;
    VecZero_12c(&m_velocity);
  }
}

int CobjetMotoHumain::ForwardSpeed(MotoState *m) {
  Vector3 h, n;
  int d;

  if (!m) {
    if (m_fwdSpeedValid) {
      return m_fwdSpeed;
    }
    m = m_state;
  }
  if (!m_speed) {
    m_fwdSpeedValid = 1;
    return 0;
  }
  h = m_forward;
  VecShr(&h, 14);
  if (m->m_onGround) {
    if (m->m_backDown) {
      VecCopyL_14(&n, &m_rearNormal);
    } else if (m->m_frontDown) {
      VecCopyL_14(&n, &m_frontNormal);
    }
    PlaneY(&h, n);
    VecSetLength64(&h, 12);
  }
  m_fwdSpeed = d = VecDotShift(&m_velocity, &h, 12) >> 5;
  m_fwdSpeedValid = 1;
  if (m_speed < abs(d)) {
    if (d < 0) {
      m_fwdSpeed = -m_speed;
    } else {
      m_fwdSpeed = m_speed;
    }
  }
  return m_fwdSpeed;
}

void CobjetMotoHumain::SetForwardSpeed(int v) { m_fwdSpeed = v; }

void CobjetMotoHumain::SteerHeading() {
  VecCopyL_14(&m_steerHeading, &m_heading);
  if ((u32)((u8)m_motorKind - 1) < 2 && m_steerAngle) {
    VecTurnSide(&m_steerHeading, 26, m_steerAngle, 12);
  }
}

// The two axes along the ground the velocity is split on
// (CobjetMotoHumain::VelocityStep): for the second and third motor kinds from
// the heading, otherwise m_forward and m_up
void CobjetMotoHumain::GroundAxes(Vector3 *a, Vector3 *c) {
  if ((u32)((u8)m_motorKind - 1) < 2) {
    Vector3 h, u, w;
    Vector3 *pw = &w;
    Vector3 *pu = &u;

    h = m_heading;
    VecCopyL_14(a, &h);
    VecPerpY(pw, a);
    VecNegTo(pu, pw);
    VecSetLength64(pu, 26);
    VecCrossShiftCall(pw, pu, a, 26);
    VecCopyL_14(c, &w);
    VecSetLength64(c, 26);
  } else {
    VecCopyL_14(a, &m_forward);
    VecCopyL_14(c, &m_up);
  }
}

/* The value at p brought towards 0 by k, scaled by how far the heading's
 * side is from the vector between 0x254 and 0x260 (their dot product);
 * past 0 it stops there. Each new value is stored and tested in one
 * statement (`t = *p = ...`), as the original keeps it in one register. */
void CobjetMotoHumain::SlopeDamp(int *p, int k) {
  Vector3 a, d;
  int dot, v, t;

  a.vy = 0;
  a.vx = m_heading.vz;
  a.vz = -m_heading.vx;
  VecAddToV(&d, &m_frontNormal, &m_rearNormal);
  VecSetLength(&d, 12);
  dot = VecDotShift(&a, &d, 26);
  v = *p;
  if (v > 0) {
    if (dot >= 0) {
      t = *p = v - MULSHIFT(abs(k), 0x1000 - dot / 2, 12);
      if (t < 0) {
        *p = 0;
      }
    } else {
      t = *p = v - abs(k);
      if (t < 0) {
        *p = 0;
      }
      if (*p) {
        *p -= MULSHIFT(*p, dot * dot / 4096, 12);
      }
    }
  } else if (v < 0) {
    if (dot <= 0) {
      t = *p = v + MULSHIFT(abs(k), dot / 2 + 0x1000, 12);
      if (t > 0) {
        *p = 0;
      }
    } else {
      t = *p = v + abs(k);
      if (t > 0) {
        *p = 0;
      }
      if (*p) {
        *p -= MULSHIFT(*p, dot * dot / 4096, 12);
      }
    }
  }
}

/* The bike's velocity (0x2A0) stepped: the force (m_force) added (scaled
 * by the motor's value at 0x148 and the mass at 0x298). In the air only
 * the speed is brought down by the drag at 0x308; on the ground the
 * velocity is split along the two ground axes (CobjetMotoHumain::GroundAxes)
 * and the normal, each part brought towards 0 by the drag (m_drag) and capped,
 * the frame's turn (m_yawStep) turning some of each part along the others, and
 * the parts added back together. Then the change from the last step
 * (m_lastVelocity) along the heading gives 0x0F4. `pt` only for the final sum:
 * as a pointer set before the two additions it takes $s0, and `&s` $s1, as the
 * original's. */
void CobjetMotoHumain::VelocityStep() {
  Vector3 f, a, c, pa, pc, n, pn, t, s;
  int dn;
  int k = m_motor->m_mass * 1000;
  int q = k / m_frameMs;
  Vector3 *v;

  f.vx = MathShlDiv(m_force.vx * m_frameMs, 17, k);
  f.vy = (m_force.vy << 14) / q * 8;
  f.vz = MathShlDiv(m_force.vz * m_frameMs, 17, k);
  v = &m_velocity;
  VecAdd(v, &f);
  if (!m_state->m_onGround) {
    UpdateSpeed();
    f.vz = (m_drag.vz << 12) / q;
    if (m_speed > 0) {
      m_speed -= f.vz;
      if (m_speed < 0) {
        m_speed = 0;
      }
    } else if (m_speed < 0) {
      m_speed += f.vz;
      if (m_speed > 0) {
        m_speed = 0;
      }
    }
    VecScaleToLength(v, abs(m_speed << 5), 24);
  } else {
    int da, dc, on;
    Vector3 *pt;

    VecZero_12c(&a);
    VecZero_12c(&c);
    GroundAxes(&a, &c);
    da = VecDotShift(v, &a, 26);
    pa = a;
    VecMulShift(&pa, da, 26);
    dc = VecDotShift(v, &c, 26);
    pc = c;
    VecMulShift(&pc, dc, 26);
    VecCrossShiftCall(&n, &c, &a, 26);
    dn = VecDotShift(v, &n, 26);
    pn = n;
    VecMulShift(&pn, dn, 26);
    f.vx = MathShlDiv(m_drag.vx, 17, q);
    f.vy = 0;
    f.vz = MathShlDiv(m_drag.vz, 17, q);
    if (da > 0) {
      da -= abs(f.vz);
      if (da < 0) {
        da = 0;
      }
    } else if (da < 0) {
      da += abs(f.vz);
      if (da > 0) {
        da = 0;
      }
    }
    if (m_motorKind) {
      SlopeDamp(&dn, f.vx);
    } else if (dn > 0) {
      dn -= abs(f.vx);
      if (dn < 0) {
        dn = 0;
      }
    } else if (dn < 0) {
      dn += abs(f.vx);
      if (dn > 0) {
        dn = 0;
      }
    }
    if (m_state->m_frontDown && m_state->m_backDown) {
      if (m_gearTopSpeed << 5 < da) {
        da = m_gearTopSpeed << 5;
      }
      if (m_topSpeed << 5 < dn) {
        dn = m_topSpeed << 5;
      }
    }
    if (m_frontOnSurface4) {
      if (m_surface4Speed < 0) {
        m_surface4Speed = da;
        if (da > 0x120000) {
          m_surface4Speed = 0x120000;
        }
      } else if (da < m_surface4Speed ||
                 (m_surface4Speed < 0x80000 && m_surface4Speed < da)) {
        m_surface4Speed = da;
      }
      if (m_surface4Speed < 0x60000) {
        m_surface4Speed = 0x60000;
      }
      if (m_surface4Speed < da) {
        da -= (da - m_surface4Speed) / 3;
      }
    } else {
      m_surface4Speed = -1;
    }
    VecCopyL_14(&pa, &a);
    VecMulShift(&pa, da, 26);
    on = 0;
    if (!m_frontOnSurface1 && (m_motorKind != 1 || m_speed <= 0xA000)) {
      on = 1;
    }
    if (m_speed > 0x1000) {
      on = 1;
    }
    if (on && m_yawStep) {
      int m = MULSHIFT(da, m_yawStep, 16);

      if (m) {
        t = n;
        VecMulShift(&t, m, 26);
        VecAdd(&pa, &t);
        VecScaleToLength(&pa, abs(da), 26);
      }
    }
    VecCopyL_14(&pn, &n);
    VecMulShift(&pn, dn, 26);
    if ((m_motor->m_flags & 8 || m_motorKind == 1) && on && m_yawStep &&
        abs(m_slide) < 0x851) {
      int m = MULSHIFT(dn, m_yawStep, 16);

      if (m) {
        VecNegTo(&t, &a);
        VecMulShift(&t, m, 26);
        VecAdd(&pn, &t);
        VecScaleToLength(&pn, abs(dn), 26);
      }
    }
    pt = &t;
    VecAddToV(&s, &pa, &pn);
    VecAddToV(pt, &s, &pc);
    VecCopyL_14(&m_velocity, &t);
  }
  UpdateSpeed();
  VecSubTo(&a, v, &m_lastVelocity);
  c = m_heading;
  VecShr(&c, 14);
  m_accel = VecDotShift(&c, &a, 17);
  m_accel = (m_accel << 12) / m_dt;
  VecCopyL_14(&m_lastVelocity, &m_velocity);
}

/* On the ground, the acceleration's torque on the pitch: the acceleration
 * (capped, halved slowing without the front wheel down), with the
 * motor's m_48 added for the boost, times the mass and half the motor's
 * m_cogHeight (less off the road, or a third when steering for the other
 * kinds). */
void CobjetMotoHumain::AccelPitch() {
  if (m_state->m_onGround) {
    int f = m_accel;
    int o = f;
    int p;
    short h;

    if (!m_motorKind && !m_state->m_frontDown && f < 0) {
      f /= 2;
    }
    if (f > 0x64000) {
      f = 0x64000;
    }
    if (f < -0x64000) {
      f = -0x64000;
    }
    if (!m_offRoad && m_speed > 0x1000 && m_boost &&
        o < m_motor->m_boostPitch &&
        gRace->m_race->m_settings->m_discipline != 7) {
      f += m_motor->m_boostPitch;
    }
    h = m_motor->m_cogHeight / 2;
    p = f * m_motor->m_mass;
    if (!m_motorKind) {
      if (m_offRoad) {
        h /= 2;
      }
    } else if (m_steerHeld) {
      p /= 3;
    }
    m_pitchTorque.vx -= MULSHIFT(p, h, 24);
  }
}

/* After the file's data: a word nothing reads, then CobjetMotoHumain's vtable
 * (0x800C4D5C), whose constructor and destructor are chunk_09's: chunk_09 to
 * chunk_14 look like one file, its vtable at the end. */
// Its entries, the methods by their symbols (a table can't take a method's
// address as a function): its destructor and MotoBase's Bounce
void MotoHumainDtorVt(CobjetMotoHumain *o, int f) asm("_._16CobjetMotoHumain");
void MotoBaseBounceVt09(MotoBase *o, Vector3 n,
                        int k) asm("Bounce__8MotoBaseG7Vector3i");

extern "C" {
int D_800C4D5C = 0;
}
VtEntry gMotoHumainVtable_def[3] __asm__("_vt.16CobjetMotoHumain") = {
    VT_NONE,
    VT_FUNC(MotoHumainDtorVt),
    VT_FUNC(MotoBaseBounceVt09),
};

/* The old chunk_15 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-16-langimg-chunk15.md). */

extern "C" {
void MotoImpactSpin_12c(CobjetMotoHumain *b, int a,
                        int c) asm("ImpactSpin__16CobjetMotoHumainP7Vector3i");
}

// Radians in 4.12 to the game's angle units
#define ANG15(x) (((x) << 12) / 0x6488)

static inline void SetVec15(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

static inline void SetSV15(SVECTOR *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

static inline void VecCopy15(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

// A matrix's translation set, all three loads first
static inline void SetTrans_12c(MATRIX *m, Vector3 *v) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;

  m->t[0] = x;
  m->t[1] = y;
  m->t[2] = z;
}

static inline void VecCopyL_15(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// MULSHIFT with its result written into d (the same instructions, the
// same constraints): MULSHIFT_TO15(p, p, ...) gives the early-clobber output
// its input's pseudo, so reload moves it through a spill register and copies
// it back, the original's `or $s0` / `addu $v0, $s0, $zero` (group D86)
#define MULSHIFT_TO15(d, a, b, s)                                              \
  ({                                                                           \
    int t_;                                                                    \
    __asm__ volatile("mult\t%2, %3\n\t"                                        \
                     "ori %1, $0, 32\n\t"                                      \
                     "sub %1, %1, %4\n\t"                                      \
                     "mfhi %0\n\t"                                             \
                     "sllv %0, %0, %1\n\t"                                     \
                     "mflo %1\n\t"                                             \
                     "srlv %1, %1, %4\n\t"                                     \
                     "or %0, %0, %1"                                           \
                     : "=&r"(d), "=&r"(t_)                                     \
                     : "r"(a), "r"(b), "r"(s));                                \
  })
/* The suspension's pitch: the two wheels' heights' difference (in the
 * motor's wheelbase, kept within +-0xC00) and the pitch asked for (by the
 * motor's kind, the bike's state and the race's) share the bike's weight
 * between the wheels; each wheel on the ground pushes its spring (its
 * stiffness and damping, raised by the tuning entry) into the forces at
 * m_pitchDamping and m_pitchTorque. */
void CobjetMotoHumain::SuspensionPitch() {
  Motor *m = m_motor;
  int c, g, w, t, k, f, x;
  int ka, kd;

  // The heights' difference goes through t, which is set again below: one
  // variable for both makes it one pseudo with a long life, so CSE keeps it
  // (not the division's own result) and global alloc gives it the
  // original's $a2. Written as three statements, the subtraction and the
  // shift go into it too and the shift left into a temporary ($v0).
  t = m_frontWheel.vy - m_rearWheel.vy;
  t >>= 5;
  t = (t << 12) / m->m_wheelbase;
  c = t < -0xC00 ? -0xC00 : t > 0xC00 ? 0xC00 : t;
  if (!m_nextState->m_frontDown && !m_nextState->m_backDown) {
    return;
  }
  g = m->m_mass * 98 / 10;
  w = m->m_halfWheelbase * 1000;
  w /= m_frameMs;
  if (m_motorKind == 3) {
    k = 0x1000 - abs(c) / 2;
  } else {
    k = 0x1000 - abs(c);
  }
  g = g * k / 4096;
  t = 0;
  if (m_motorKind == 3) {
    if (m_braking && m_speed > 0x1000) {
      t = -0x199;
    } else if (m_boost) {
      t = -0x666 - m_pitch;
      if (t >= 0x19A) {
        t = 0x199;
      }
    }
    if (m_crouchRate > 0) {
      t = 0;
    }
    t = t < -0x999 ? -0x999 : t > 0x999 ? 0x999 : t;
  } else if (!m_motorKind) {
    if (m_nextState->m_frontDown != m_nextState->m_backDown &&
        (m_braking || m_offRoad) && m_speed > 0x2000) {
      t = -0x800;
    } else if (m_boost && !*(s8 *)&m_boostSlide) {
      t = -0x599 - m_pitch * 2 / 3;
    } else if (m_braking && m_topSpeed / 2 < m_speed) {
      t = -0x3D7;
    }
  } else if (m_nextState->m_frontDown != m_nextState->m_backDown && m_braking &&
             m_speed > 0x2000) {
    t = -0x4CC;
  }
  if (gRace->m_race->m_settings->m_discipline == 7 && m_boost) {
    t += 0x999;
  }
  if (m_motorKind && (u32)m_sinceHit < 100) {
    t = m_motorKind == 1 ? 0x333 : 0x666;
  }
  t = t < -0x1000 ? -0x1000 : t > 0x1000 ? 0x1000 : t;
  f = -(g * (0x1000 - t) / 4096);
  f <<= 12;
  if (m_nextState->m_backDown) {
    ka = m_motor->m_rearStiffness;
    kd = m_motor->m_rearDamping;
    x = m_motor->m_rearRestTravel - m_nextState->m_backTravel;
    x >>= 5;
    if (m_motor->m_usesSetup && !m_motorKind) {
      int e = m_motor->m_config.m_setups[m_motor->m_setup].m_suspension;

      if (e == 1) {
        ka += 1000;
        kd += 100;
      } else if (e == 2) {
        ka += 2000;
        kd += 200;
      }
    }
    ka *= x;
    if (m_nextState->m_frontDown || f + ka > 0) {
      // The travel's change read before f += ka: the add then comes
      // after the multiply, as the original's
      int v = m_nextState->m_backTravel - m_state->m_backTravel;
      f += ka;
      int p = -kd * v;
      MULSHIFT_TO15(p, p, w, 13);
      m_pitchDamping.vx += MULSHIFT(p, (int)m_motor->m_halfWheelbase, 29);
    } else {
      f = 0;
    }
  }
  m = m_motor;
  m_pitchTorque.vx += MULSHIFT(f, (int)m->m_halfWheelbase, 24);
  f = g * (t + 0x1000) / 4096;
  f <<= 12;
  if (m_nextState->m_frontDown) {
    ka = m->m_frontStiffness;
    x = m->m_frontRestTravel - m_nextState->m_frontTravel;
    kd = m->m_frontDamping;
    x >>= 5;
    if (m->m_usesSetup && !m_motorKind) {
      int e = m->m_config.m_setups[m->m_setup].m_suspension;

      if (e == 1) {
        ka += 1000;
        kd += 100;
      } else if (e == 2) {
        ka += 2000;
        kd += 200;
      }
    }
    ka = -ka * x;
    if (m_nextState->m_backDown || f + ka < 0) {
      f += ka;
      int p = kd * (m_nextState->m_frontTravel - m_state->m_frontTravel);
      MULSHIFT_TO15(p, p, w, 13);
      m_pitchDamping.vx += MULSHIFT(p, (int)m_motor->m_halfWheelbase, 29);
    } else {
      f = 0;
    }
  }
  m_pitchTorque.vx += MULSHIFT(f, (int)m_motor->m_halfWheelbase, 24);
}

// The lean state m_leanState (0 to 3) for the frame and the target each state
// sets in m_leanKick: the speed's share signed as the lean when a hard enough
// lean starts it, halved and clamped in state 2.
void CobjetMotoHumain::LeanStep() {
  if (m_motor->m_flags && !m_motorKind) {
    m_leanStateTime += m_frameMs;
    m_lastLeanState = m_leanState;
    if (m_offRoad) {
      if (m_lastLeanState) {
        m_leanKickEase.m_lead = 0x800;
        m_leanKickEase.m_rate = 0x800;
        m_leanKickEase.m_target = 0;
      }
      m_leanState = 3;
      m_leanStateTime = 0;
    } else if (m_lastLeanState == 0 || m_lastLeanState == 3) {
      int go = 0;

      if (m_lastLeanState == 3) {
        go = 1;
        m_leanState = 1;
        m_leanKick = m_lean / 3;
      } else if (m_lastLeanState == 0 && m_leanStateTime > 400 &&
                 m_speed > 0x1E000) {
        u8 lean = m_boost;

        if ((m_boost && !m_lastBoost) || (m_braking && !m_lastBraking)) {
          int r = m_lean;
          int a = abs(r);

          if (a >= 0x734 && (!lean || a < 0x99A) && (!m_braking || a < 0xCCD)) {
            int q;
            int x;

            go = 1;
            q = m_speed / (m_topSpeed / 4096);
            if (r > 0) {
              x = q / 4;
            } else {
              x = -q / 4;
            }
            m_leanKick = x;
            m_leanState = 1;
          }
        }
      }
      if (go) {
        m_leanKickEase.m_lead = 0x800;
        m_leanStateTime = 0;
        m_leanKickEase.m_rate = 0xE66;
        m_leanKickEase.m_target = 0x1000;
      }
    } else if (m_lastLeanState == 1) {
      if ((!m_boost && !m_braking) ||
          abs(m_leanKickEase.m_value - m_leanKickEase.m_target) < 16) {
        m_leanState = 2;
        m_leanStateTime = 0;
        m_leanKickEase.m_lead = 0xAAA;
        m_leanKickEase.m_rate = 0xD99;
        m_leanKickEase.m_target = 0;
      }
    } else if (m_lastLeanState == 2) {
      if (abs(m_leanKickEase.m_value - m_leanKickEase.m_target) < 16) {
        int go = 0;

        if (m_boost || m_braking) {
          int h, q, c;

          go = 1;
          h = m_leanKick / 2;
          m_leanKick = h;
          q = m_speed / (m_topSpeed / 4096) / 4;
          if (h < -q) {
            c = -q;
          } else if (h <= q) {
            c = h;
          } else {
            c = q;
          }
          m_leanKick = c;
          if (abs(c) < 0x80) {
            go = 0;
          }
        }
        if (go) {
          m_leanState = 1;
          m_leanKickEase.m_lead = 0x800;
          m_leanStateTime = 0;
          m_leanKickEase.m_rate = 0xE66;
          m_leanKickEase.m_target = 0x1000;
        } else {
          m_leanState = 0;
          m_leanStateTime = 0;
          m_leanKickEase.m_target = 0;
        }
      }
    }
    if ((s8)m_leanState != m_lastLeanState) {
      m_leanStateFrames = 0;
    } else {
      m_leanStateFrames++;
    }
  }
}

void CobjetMotoHumain::StepBeforePitch() {}

// The rate stops at 0 when its sign changes: written as "one of them is
// negative and one positive", the branches come out as the original's (the new
// value's sign first, then the old one's).
void CobjetMotoHumain::PitchStep() {
  int i, pi;
  Motor *m;
  int k, o, n, v, d, old, lim, cross;

  LeanStep();
  i = 0;
  pi = 0x3243F;
  m_steerEased = (m_steerAngle + m_steerEased) / 2;
  while (m_yaw > pi && i < 100) {
    m_yaw -= pi * 2;
    i++;
  }
  while (m_yaw < -pi && i < 200) {
    m_yaw += pi * 2;
    i++;
  }
  m = m_motor;
  k = m->m_pitchInertia >> 12;
  if (m_frontOnSurface4) {
    o = MULSHIFT(k, 0x666, 12);
  }
  o = m_pitchRate + m_pitchTorque.vx * m_dt / k;
  m_pitchRate = o;
  m_pitchRate += m_pitchDamping.vx * m_dt / (m->m_pitchInertia >> 12);
  if ((m_pitchRate < 0 || o < 0) && (m_pitchRate > 0 || o > 0)) {
    m_pitchRate = 0;
  }
  v = m_pitchRate;
  if (v) {
    n = v < -0x14000 ? -0x14000 : v > 0x14000 ? 0x14000 : v;
    m_pitchRate = n;
    v = n;
  }
  d = v * m_frameMs / 1000;
  cross = 0;
  old = m_pitch;
  m_pitch = old + d;
  lim = 0xA0D;
  if (m_motorKind == 3) {
    lim = 0x1921;
  } else if (m_motorKind == 2) {
    lim = 0x141B;
  } else if (m_motorKind) {
    lim = 0xC90;
  }
  while (m_pitch > lim) {
    m_pitch = lim;
    if (m_motorKind) {
      m_52C[0] = 1;
    }
    if (m_pitchRate > 0) {
      m_pitchRate = 0;
    }
  }
  while (m_pitch < -lim) {
    m_pitch = -lim;
    if (m_motorKind == 3) {
      m_52C[1] = 1;
    }
  }
  d = m_pitch - old;
  if (d > 0) {
    if (old < m_groundPitch && m_groundPitch < m_pitch) {
      cross = 1;
    }
  } else if (d < 0 && !m_boost) {
    if (m_pitch < m_groundPitch && m_groundPitch < old) {
      cross = 1;
    }
  }
  if (m_nextState->m_frontDown && m_nextState->m_backDown && cross) {
    m_pitchRate = m_pitchRate < -0x1000  ? -0x1000
                  : m_pitchRate > 0x1000 ? 0x1000
                                         : m_pitchRate;
  }
  if (m_motorKind == 3 && m_nextState->m_frontDown &&
      !m_nextState->m_backDown && d > 0 && m_rearWheel.vy > m_frontWheel.vy) {
    m_nextState->m_pos.vy += d * 32;
  }
}

// On the ground (not the first motor kind), the next state's move kept within
// this frame's step (m_step, CobjetMotoHumain::Move) and a margin
void CobjetMotoHumain::LimitStep() {
  if (gRace->m_race->m_settings->m_discipline != 6 && m_motorKind &&
      m_nextState->m_onGround && m_speed > 0x1000) {
    Vector3 d, e, f;
    int a;

    VecSubTo(&d, &m_nextState->m_pos, &m_state->m_pos);
    int l;

    a = (int)VecLengthSqShr(&d, 0x11);
    l = (int)VecLengthSqShr(&m_step, 0x14) >>
        3; // signed: the original shifts with sra
    if (l + 0x80 < a) {
      l = VecLength64(&m_step);

      e = d;
      VecScaleToLength(&e, l >> 3, 0x11);
      VecAddToV(&f, &m_state->m_pos, &e);
      VecCopyL_15(&m_nextState->m_pos, &f);
    }
  }
}

void CobjetMotoHumain::SurfaceGrip() {
  int k = m_motorKind;

  if (k == 0) {
    int r = RearSurface();
    int g = 0x1000;

    switch (r) {
    case 1:
      m_offRoad = 1;
      g = 0x4CC;
      break;
    case 3:
      if (gGameTrack != 8) {
        m_offRoad = 3;
        g = 0x333;
        break;
      }
    case 0:
    case 4:
      m_offRoad = 0;
      g = 0x1000;
      break;
    case 2:
    case 5:
      m_offRoad = 2;
      g = 0x333;
      break;
    default:
      m_offRoad = 0;
      break;
    }
    m_tractionLimit =
        MULSHIFT(m_motor->m_traction * g / 4096, m_motor->m_mass * 10, 12);
  } else if (k == 3) {
    int r1 = FrontSurface();
    int r2 = RearSurface();

    m_offRoad = 0;
    m_onSurface6 = 0;
    if ((r1 == 6 || r2 == 6) && m_pos.vy < 0x1000) {
      m_onSurface6 = 1;
      m_surface6Time += m_frameMs;
    }
    if (!m_onSurface6) {
      m_surface6Time = 0;
      if (!m_surface6Armed) {
        m_surface6Armed = 1;
      }
    }
  } else {
    int r = FrontSurface();

    m_faceHeight = 1;
    m_frontOnSurface4 = 0;
    m_offRoad = 0;
    switch (r) {
    case 3:
      break;
    case 4:
      m_frontOnSurface4 = 1;
      break;
    case 5:
      m_offRoad = 2;
      break;
    }
  }
}

/* The rider's model (0x330) posed from the bike: the body's offset at 0xB28
 * from the front travel, and four parts' angles (0xA94 from the rear travel,
 * 0x94 from the roll, 0xB94 and 0xC14 the wheels' turns). The motor is read as
 * b->m_motor at each use, never kept in a local: GCSE then makes the reads
 * after the draw block's stores the original's reloads, and the 0xD8 read the
 * original's copy of the first one. */
void CobjetMotoHumain::PoseParts(RaceEntry *r, int draw) {
  MotoState *m = m_nextState;
  int f = m->m_frontTravel;
  int a, e, g;

  if (m_motorKind == 2) {
    int lim = m_motor->m_frontTravelRange - 0x7AE1;

    if (lim < f) {
      f = lim;
    }
    if (f < 0xA3D) {
      f = 0xA3D;
    }
  }
  f -= m_motor->m_frontTravelHalf;
  a = -m_motor->m_frontTravelHalf;
  if (f >= a) {
    if (f <= m_motor->m_frontTravelHalf) {
      a = f;
    } else {
      a = m_motor->m_frontTravelHalf;
    }
  }
  e = (a - m_motor->m_frontPoseTravel);
  e >>= 9;
  if (draw) {
    Vector3 v;

    SetVec15(&v, 0, 0, e);
    {
      Vector3 *d = &r->m_anim.m_chans[22].m_offset;

      d->vx = v.vx;
      d->vy = 0;
      d->vz = e;
    }
  }
  g = m_nextState->m_backTravel - m_motor->m_rearTravelHalf;
  {
    int c = -m_motor->m_rearTravelHalf;

    if (g >= c) {
      c = m_motor->m_rearTravelHalf;
      if (g <= c) {
        c = g;
      }
    }
    g = c;
  }
  if ((u8)m_motorKind) {
    int h = m_motor->m_rearTravelHalf / 2;

    if (h < g) {
      g = h;
    }
  }
  {
    int p =
        (m_motor->m_rearPoseTravel - g) * m_motor->m_rearPoseScale / 4096 >> 5;

    p = ANG15(p);
    if (draw) {
      SVECTOR s;

      SetSV15(&s, p, 0, 0);
      r->m_anim.m_chans[21].m_angles = s;
    }
  }
  {
    int t = m_steerEased;
    int ro;

    t = -t;
    ro = -m_motor->m_maxSteer;
    if (t >= ro) {
      if (t <= m_motor->m_maxSteer) {
        ro = t;
      } else {
        ro = m_motor->m_maxSteer;
      }
    }
    ro = ANG15(ro);
    if (draw) {
      SVECTOR s;

      SetSV15(&s, 0, 0, ro);
      r->m_anim.m_chans[1].m_angles = s;
    }
  }
  if (m_nextState->m_backDown) {
    m_rearWheelRate = (m_wheelSpeed << 8) / (m_motor->m_rearRadius >> 4);
  } else if (m_state->m_00 & 2) {
    m_rearWheelRate = 0;
  }
  m_rearWheelAngle += m_rearWheelRate * m_dt / 4096;
  if (draw) {
    SVECTOR s;

    SetSV15(&s, ANG15(m_rearWheelAngle), 0, 0);
    r->m_anim.m_chans[23].m_angles = s;
  }
  if (m_nextState->m_frontDown) {
    m_frontWheelRate = (ForwardSpeed(0) << 8) / (m_motor->m_frontRadius >> 4);
  } else if (m_frontWheelRate > 0) {
    m_frontWheelRate -= m_dt;
    if (m_frontWheelRate < 0) {
      m_frontWheelRate = 0;
    }
  } else if (m_frontWheelRate < 0) {
    m_frontWheelRate += m_dt;
    if (m_frontWheelRate > 0) {
      m_frontWheelRate = 0;
    }
  }
  m_frontWheelAngle += m_frontWheelRate * m_dt / 4096;
  if (draw) {
    SVECTOR s;

    SetSV15(&s, ANG15(m_frontWheelAngle), 0, 0);
    r->m_anim.m_chans[24].m_angles = s;
  }
}

// The bike's speed (0x29C)
static inline int Speed15(CobjetMotoHumain *b) { return b->m_speed; }

/* A bike hitting another (chunk_38's two bikes' models): its velocity
 * set to p, its position this frame redone from it, an impact's spin
 * started; m_5B and m_5D the impact and the speed it lost (0-255, the
 * pad's vibration); with f, its entry's m_crashAsk set (it crashes). */
void CobjetMotoHumain::SetHitVelocity(Vector3 *p, int f) {
  int old = Speed15(this);
  Vector3 u, v;
  int d;

  VecCopyL_15(&m_velocity, p);
  VecShl(&m_velocity, 5);
  UpdateSpeed();
  VecMulTo(&v, p, m_dt);
  VecDivTo(&u, &v, 0x1000);
  VecShl(&u, 5);
  VecAddToV(&v, &m_lastState->m_pos, &u);
  VecCopyL_15(&m_state->m_pos, &v);
  VecCopyL_15(&m_pos, &m_state->m_pos);
  VecShr(&m_pos, 5);
  SetTrans_12c(m_matp, &m_pos);
  MotoImpactSpin_12c(this, 0, 1);
  old -= Speed15(this);
  m_landed = 1;
  d = abs(old) / 8 * 255 / 4096;
  if (d > 255) {
    d = 255;
  }
  m_bumpVolume = d;
  if (f) {
    int k = gRace->m_race->m_settings->m_discipline;

    if (k == 3 || k == 7 || k == 8) {
      m_entry->m_crashAsk = -3;
    } else {
      m_entry->m_crashAsk = -2;
    }
  }
}

void CobjetMotoHumain::SetFrameTime(short v) {
  m_frameMs = v;
  m_dt = (m_frameMs << 12) / 1000;
  m_dt2 = (m_frameMs << 13) / 1000;
}

// Off the road (RumbleUpdate shakes the pad by the speed there)
int CobjetMotoHumain::OffRoad() { return m_offRoad != 0; }

// The steering's state cleared: m_turnDir along the heading, nothing steered
void CobjetMotoHumain::TurnReset() {
  VecCopyL_15(&m_turnDir, &m_heading);
  m_turnDir.vy = 0;
  VecSetLength64(&m_turnDir, 0x1A);
  m_steerRate = 0;
  m_steer = 0;
  m_moveScale = 0x1000;
  m_474 = 0;
  m_randomDrift = 0;
  m_randomDriftTimer = 0;
  m_offRoadTime = 0;
  m_offWheelsTime = 0;
  m_dragScale = 0x1000;
}

int CobjetMotoHumain::Wobble() {
  int r;

  m_wobble.Step(m_frameMs);
  m_wobbleTime -= m_frameMs;
  if (m_wobbleTime <= 0) {
    if (m_wobble.m_target > 0) {
      m_wobble.m_target = -0x1000;
    } else {
      m_wobble.m_target = 0x1000;
    }
    m_wobble.m_lead = 0x555;
    m_wobble.m_rate = 0xB33;
    m_wobbleTime = (m_pos.vx + m_pos.vz) % 1000;
  }
  r = 0;
  if (m_motorKind == 0) {
    if ((m_offRoad & 2) || (m_offRoad & 1)) {
      int k = (m_speed * 2) / (m_topSpeed / 4096);

      if (k > 0x1000) {
        k = 0x1000;
      }
      r = m_wobble.m_value * k / 8192;
    } else if (m_braking) {
      r = m_wobble.m_value * m_speed / m_topSpeed / 16;
    }
  } else if (m_frontOnSurface4) {
    r = m_wobble.m_value / 3;
  } else if (m_groundTime < 600) {
    if (m_landingJolt) {
      int t = m_landingJolt;

      if (m_speed < 0x5000) {
        t = t * m_speed / 0x5000;
      }
      r = m_wobble.m_value * t / 8192;
    }
  } else if ((u32)m_sinceHit < 1200) {
    r = m_wobble.m_value / 8;
  } else if (m_motorKind == 1 && !m_braking && m_speed > 0x3000) {
    int k = ((m_speed - 0x3000) * 2) / (m_topSpeed / 4096);

    if (k > 0x1000) {
      k = 0x1000;
    }
    r = m_wobble.m_value * k / 32768;
  }
  if (r) {
    r = MULSHIFT(r, m_motor->m_steerScale, 12);
  }
  return r;
}

void CobjetMotoHumain::SteerAnalog(int x, int f) {
  int v = (x << 12) / 127;

  if (f) {
    m_steerChan.m_target = v;
    m_steerChan.m_value = v;
  } else {
    m_steerChan.m_rate = 0x800;
    m_steerChan.m_lead = 0xA3D;
    if (!v) {
      m_steerChan.m_rate = 0xC00;
      m_steerChan.m_lead = 0x614;
    }
    m_steerChan.m_target = v;
    m_steerChan.Step(m_frameMs);
  }
  m_steer = MULSHIFT(m_steerChan.m_value, m_motor->m_steerScale, 12);
}

void CobjetMotoHumain::SteerDigital(int x, int f) {
  Motor *m = m_motor;
  int fl = m_state->m_00;
  int a = m->m_steerReturn / 256;
  int c = m->m_steerAccel / 256;
  int d = m->m_steerRateMax / 256;
  int v, k;

  if (f) {
    m_steerRate = 0;
    m_steer = MULSHIFT((x << 12) / 127, m->m_steerScale, 12);
    return;
  }
  if (fl & 8) {
    if (m_motorKind != 1 || (m->m_flags & 0x10)) {
      if (m_steer < 0) {
        m_steer = -m_steer;
      }
    }
    k = d;
    v = m_steerRate + c * m_frameMs / 10;
    if (v < k) {
      k = v;
    }
    m_steerRate = k;
    v = m_steer + k * m_frameMs / 10;
    k = m_motor->m_steerScale;
    if (v < k) {
      k = v;
    }
    m_steer = k;
  } else if (fl & 4) {
    if (m_motorKind != 1 || (m->m_flags & 0x10)) {
      if (m_steer > 0) {
        m_steer = -m_steer;
      }
    }
    k = d;
    v = m_steerRate + c * m_frameMs / 10;
    if (v < k) {
      k = v;
    }
    m_steerRate = k;
    v = m_steer - k * m_frameMs / 10;
    k = -m_motor->m_steerScale;
    if (k < v) {
      k = v;
    }
    m_steer = k;
  } else {
    int g, q;

    if (m_motorKind == 1 && m_brakeSlide) {
      m_steer = 0;
      return;
    }
    q = m_accel / 6;
    g = MULSHIFT(q, a, 12);
    if (g < a) {
      g = a;
    }
    if (m_drifting) {
      int s = m_speed / (m_topSpeed / 4096);

      if (s < 0x333) {
        g = g * (0x1000 - s) / 4096;
      } else {
        g = 0;
      }
    }
    m_steerRate = 0;
    if (m_steer > 0) {
      m_steer -= g * m_frameMs / 10;
      if (m_steer < 0) {
        m_steer = 0;
      }
    } else if (m_steer < 0) {
      m_steer += g * m_frameMs / 10;
      if (m_steer > 0) {
        m_steer = 0;
      }
    }
  }
}

/* The old chunk_16 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-17-langimg-chunk16.md). */

static inline void VecCopyL_16(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// The link copied member by member
static inline void LinkCopy(RacePos *d, RacePos *s) {
  d->m_next = s->m_next;
  d->m_prev = s->m_prev;
  d->m_lastPrev = s->m_lastPrev;
  d->m_ahead = s->m_ahead;
  d->m_behind = s->m_behind;
  VecCopyL_16(&d->m_n1, &s->m_n1);
  d->m_d1 = s->m_d1;
  d->m_s1 = s->m_s1;
  d->m_frac = s->m_frac;
  VecCopyL_16(&d->m_n2, &s->m_n2);
  d->m_d2 = s->m_d2;
  d->m_s2 = s->m_s2;
  d->m_sec1 = s->m_sec1;
  d->m_pt1 = s->m_pt1;
  d->m_sec2 = s->m_sec2;
  d->m_pt2 = s->m_pt2;
  d->m_lastDist = s->m_lastDist;
  d->m_dist = s->m_dist;
  d->m_58 = s->m_58;
  d->m_lane = s->m_lane;
  d->m_place = s->m_place;
  d->m_groupRank = s->m_groupRank;
  d->m_placed = s->m_placed;
}

// A byte field read signed (lb), as the original's
#define S8(f) (*(s8 *)&(f))
#define CLAMP16(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

/* Matched over groups 2o to D41c (docs/matching/issue-17-langimg-chunk16.md):
 * the motor read through b->m_motor at every use, its m_130 read again for
 * the blend's divisor (z2), u set in each arm's body (so PRE keeps the
 * join's own), &p50/&p70 in pointers before VecMulToK, the m_20 test in a
 * block local, and the spin arm's pointer through u behind OPAQUE. */

/* The bike's velocity blended toward its heading and slowed, then the
 * values at 0x39C, m_yawStep, m_yaw and 0xCC set from the speed, the slide
 * and the motor's tables. */
/* The turn (CobjetMotoHumain::Steer): m_turnDir turned by the steering's force
 * (the motor's m_124/m_126 by the speed, less in the air or on one wheel, and
 * the wobble's), the velocity's direction moved towards it by the grip
 * (less with worn tyres, m_tyreGrip), and from that m_yawStep, the lean,
 * the slide across the heading (a crash when it's too big at speed),
 * m_yaw and m_steerAngle. An impact's spin (m_spin) keeps the turn its way. */
void CobjetMotoHumain::Turn() {
  int t = m_speed / (m_topSpeed / 4096);
  int r = t < 0 ? 0 : (t > 0x1000 ? 0x1000 : t);
  int drift;
  Vector3 h, d, w, v, p50, p60, p70, p80, p90;
  int dot, q, lim, sc, f, force, e, a, c, ok;
  Vector3 *u;

  t = r;
  drift = Drift();
  h = m_heading;
  d = h;
  VecShr(&d, 14);
  dot = VecDotShift(&m_velocity, &d, 17);
  w = m_velocity;
  m_dragScale = 0;
  if (dot < 0x20000) {
    int g;

    dot >>= 5;
    g = CLAMP16(dot, 0, 0x1000);
    VecMulFix(&w, g);
  }
  if (m_motorKind == 1) {
    m_dragScale = 0x1000;
  } else if (m_throttleHeld) {
    if (m_motorKind != 0 && S8(m_boostSlide)) {
      m_dragScale = dot / 2;
    } else {
      m_dragScale = 0;
    }
  } else {
    m_dragScale = 0x1000 - dot * 2;
  }
  m_dragScale = CLAMP16(m_dragScale, 0, 0x1000);
  VecShrTo(&v, &h, 8);
  VecAdd(&w, &v);
  w.vy = 0;
  VecSetLength64(&w, 26);

  {
    int p = m_motor->m_turnRateTop;

    if (m_motorKind == 1 && m_brakeSlide) {
      p = p * 3 / 2;
    }
    q = m_motor->m_turnRateLow + (p - m_motor->m_turnRateLow) * t / 4096;
  }
  if ((m_motor->m_flags & 1) && m_leanState != 0 && m_leanState != 3) {
    q = q * 0x4CC / 4096;
  } else {
    if (m_state->m_onGround == 0) {
      m_offWheelsTime += m_frameMs;
      if (m_motorKind == 3) {
        q = q * 0x1666 / 4096;
      } else {
        q = q * 0x385 / 4096;
      }
    } else if (m_state->m_frontDown != m_state->m_backDown) {
      m_offWheelsTime += m_frameMs;
      if (m_offWheelsTime > 300) {
        q = q * 0x4CC / 4096;
      }
    } else {
      m_offWheelsTime = 0;
    }
  }
  sc = 0x1000;
  if (m_speed < 0x4000) {
    sc = m_speed / 4;
  }
  f = q * m_frameMs / 1000;
  e = Wobble();
  a = 0;
  if (S8(m_wheelspin)) {
    a = 0x1000 - (m_throttleTime << 12) / 4000;
    if (m_state->m_00 & 4) {
      a = -a;
    }
    a = MULSHIFT(a, m_motor->m_steerScale, 12);
  }
  c = 0;
  if (S8(m_sideSlopeOn) && m_motorKind == 2) {
    c = MULSHIFT(m_sideSlope * 0xB33 / 4096, m_motor->m_steerScale, 12);
  }
  force = (m_steer + e + a + c) * f;
  if (sc != 0x1000) {
    force = MULSHIFT(force, sc, 12);
  }

  if (S8(m_highside)) {
    if (m_speed >= 0x1000) {
      Vector3 *q,
          *s; // &p50 and &p70 in registers before the calls, as the original's

      v = m_velocity;
      VecScaleToLength(&v, 0x4000000, 17);
      if (m_highsideFrame == 0) {
        m_steer = -m_steer;
        VecPerpYV(&p50, &m_velocity);
        if (VecDotShift(&p50, &h, 26) > 0) {
          VecNegToV(&p60, &p50);
          VecCopyL_16(&p50, &p60);
        }
        VecSetLength64(&p50, 26);
        VecCopyL_16(&m_highsideDir, &p50);
      }
      u = &m_turnDir;
      q = &p50;
      s = &p70;
      VecMulToK(&p80, 10 - m_highsideFrame, u);
      VecDivTo(s, &p80, 11 - m_highsideFrame);
      VecDivTo(&p90, &m_highsideDir, 11 - m_highsideFrame);
      VecAddTo(q, s, &p90);
      VecCopyL_16(u, &p50);
      VecSetLength64(u, 26);
      m_highsideFrame++;
      if (m_highsideFrame == 11) {
        m_entry->m_crashAsk = -4;
        m_highside = 0;
        m_highsideFrame = 0;
      }
    } else {
      m_highside = 0;
      m_highsideFrame = 0;
    }
  } else {
    if (m_spinTime > 0 && m_spin) {
      Vector3 *n;
      int k;

      // The original computes the pointer into u's $s5 and copies it to n's
      // $s1. OPAQUE keeps the two apart: without it CSE takes n for u (or
      // combine folds the copy away)
      u = &m_turnDir;
      OPAQUE(u);
      n = u;
      v = h;
      p50.vx = v.vz;
      p50.vy = 0;
      p50.vz = -v.vx;
      k = VecDotShift(n, &p50, 26);
      if ((m_spin < 0 && k > 0) || (m_spin > 0 && k < 0)) {
        VecCopyL_16(&m_turnDir, &v);
        m_turnDir.vy = 0;
        VecSetLength64(&m_turnDir, 26);
      }
      if ((m_spin < 0 && m_steer > 0) || (m_spin > 0 && m_steer < 0)) {
        m_steer = 0;
      } else if (abs(force) >= 0x418A) {
        VecTurnSide(&m_turnDir, 26, force * 4, 26);
        m_turnDir.vy = 0;
        VecSetLength64(&m_turnDir, 26);
      }
    } else if (abs(force) >= 0x418A) {
      u = &m_turnDir;
      VecTurnSide(u, 26, force * 4, 26);
      m_turnDir.vy = 0;
      VecSetLength64(u, 26);
    }
  }

  u = &m_turnDir;
  {
    int fl = m_motor->m_flags & 8; // a local, so its load gets $v0 first

    ok = !fl;
  }
  if (m_motorKind == 1) {
    ok = 0;
  }
  if (ok && m_state->m_onGround) {
    int k = VecDotShift(&w, u, 26) >> 14;
    int g;

    k = CLAMP16(k, -0x1000, 0x1000);
    g = (0x1000 - k) / 2;
    if (m_motor->m_usesSetup && m_motorKind == 2) {
      int n = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

      if (n == 1) {
        g = g * 0x1333 / 4096;
      } else if (n == 0) {
        g = g * 0x1666 / 4096;
      }
      g = CLAMP16(g, 0, 0x1000);
    }
    if (m_motorKind == 1 && !m_brakeSlide) {
      g *= 3;
      g = CLAMP16(g, 0, 0x266);
    }
    if (m_motorKind == 0 && m_speed < 0xA000) {
      g = g * m_speed / 40960;
    }
    lim = 0x1000 - g * 2;
    lim = (lim >> 1) + 0x800;
    if (m_motorKind == 0) {
      if (lim < 0x999) {
        lim = 0x999;
      }
    } else if (lim < 0x333) {
      lim = 0x333;
    }
    if (m_motorKind == 1) {
      if (m_brakeSlide) {
        int o = m_moveScale;
        int dd = (0x1000 - o) / 32;

        if (dd < 32) {
          dd = 32;
        }
        m_moveScale = o + dd;
        m_moveScale = CLAMP16(m_moveScale, 0, 0x1000);
        if (m_moveScale < lim) {
          m_moveScale = lim;
        }
      } else {
        int o = m_moveScale;

        if (o < lim) {
          int dd = (lim - o) / 64;

          if (dd < 8) {
            dd = 8;
          }
          m_moveScale = o + dd;
          m_moveScale = CLAMP16(m_moveScale, 0, lim);
        } else {
          m_moveScale = lim;
        }
      }
    } else {
      m_moveScale = lim;
    }
  } else {
    int o = m_moveScale;

    if (o != 0x1000) {
      if (m_state->m_onGround == 0 && m_motorKind == 1) {
        int dd = (0x1000 - o) / 16;

        if (dd < 64) {
          dd = 64;
        }
        if (o + dd > 0x1000) {
          dd = 0x1000 - o;
        }
        VecMulFix(&m_velocity, 0x1000 - dd);
        UpdateSpeed();
        m_moveScale += dd;
      } else {
        VecMulFix(&m_velocity, m_moveScale);
        UpdateSpeed();
        m_moveScale = 0x1000;
      }
    }
  }

  v = w;
  {
    int z = m_motor->m_turnGripSpeed;

    if (z <= 0) {
      sc = r * 2;
      sc = CLAMP16(sc, m_motor->m_turnGripLo, m_motor->m_turnGripHi);
      if (m_tyreGrip) {
        sc += -m_tyreGrip * 61 / 4096;
        sc = CLAMP16(sc, 0, 0xFD7);
      }
    } else {
      int hi = m_motor->m_turnGripHi;
      int k = m_motor->m_turnGripMid;
      int lo = m_motor->m_turnGripLo;
      int z2 = m_motor->m_turnGripSpeed;

      if (m_tyreGrip) {
        hi += -m_tyreGrip * 61 / 4096;
        hi = CLAMP16(hi, 0, 0xFD7);
      }
      if (r < z) {
        sc = lo + (hi - lo) * k / 4096 * t / z2;
      } else if (k < 0x1000) {
        sc = hi -
             (hi - (lo + k * (hi - lo) / 4096)) * (0x1000 - r) / (0x1000 - z);
      } else {
        sc = hi;
      }
    }
  }
  if (m_drifting) {
    sc = m_motor->m_driftGrip;
  }
  VecMulFix(&w, sc);
  p50 = m_turnDir;
  VecMulFix(&p50, 0x1000 - sc);
  VecAdd(&w, &p50);
  if (m_state->m_onGround) {
    int k;

    p60.vx = v.vz;
    p60.vy = 0;
    p60.vz = -v.vx;
    k = VecDotShift(&p60, &w, 26) >> 10;
    k = CLAMP16(k, -0x3333, 0x3333);
    if (m_motor->m_yawDamp) {
      k = MULSHIFT(k, 0x1000 - m_motor->m_yawDamp, 12);
    }
    m_yawStep += k;
    if (m_motorKind == 1 && !m_brakeSlide) {
      int x = MULSHIFT(k, m_speed, 16) * 1000 / m_frameMs;

      if (abs(x) > m_motor->m_4C) {
        m_brakeSlide = 1;
      }
    }
  }
  {
    int k, rr, z, y;

    p60.vx = m_turnDir.vz;
    p60.vy = 0;
    p60.vz = -m_turnDir.vx;
    k = VecDotShift(&w, &p60, 26) >> 14;
    rr = r;
    rr = CLAMP16(rr, 0x333, 0xF33);
    z = m_motor->m_leanSlowScale * (0x1000 - rr) / 4096 + 0x1000;
    k = MULSHIFT(k, z, 12);
    k = CLAMP16(k, -0x1000, 0x1000);
    if (m_motorKind == 0 && drift) {
      k = MULSHIFT(k, 0x1000 - drift / 2, 12);
    }
    if (m_spinTime) {
      k = k * (0x1000 - (m_spinTime << 12) / 1000) / 4096;
    }
    y = -k * m_motor->m_maxLean / 4096;
    if (m_spinTime) {
      y = (m_lean + y) / 2;
    }
    if (m_motorKind == 1 && m_speed < 0x10000) {
      y = (m_lean + y) / 2;
    }
    if (S8(m_highside)) {
      y = m_lean - m_lean / (11 - m_highsideFrame);
    }
    if (m_motorKind == 0 && m_speed < 0xA000) {
      y = y * m_speed / 40960;
    }
    y = CLAMP16(y, -m_motor->m_maxLean, m_motor->m_maxLean);
    if (m_motor->m_flags & 1) {
      m_leanKickEase.Step(m_frameMs);
      m_lean = y;
      if (m_leanKickEase.m_value) {
        m_lean = y + m_leanKickEase.m_value * m_leanKick / 4096;
      }
    } else {
      m_lean = y;
    }
  }
  {
    int dl, d2, o;

    p70.vx = h.vz;
    p70.vy = 0;
    p70.vz = -h.vx;
    VecShr(&p70, 14);
    dl = VecDotShift(&w, &p70, 26);
    m_slide = dl;
    if (m_motorKind == 0 && !S8(m_highside) && m_speed > 0xA000 &&
        abs(dl) >= 0x99A) {
      m_entry->m_crashAsk = -4;
    }
    if (m_motor->m_flags & 1) {
      m_yawOffset = m_leanKickEase.m_value * m_leanKick / 4096;
    } else {
      m_yawOffset = 0;
    }
    d2 = VecDotShift(u, &p70, 26);
    dl = MULSHIFT(0x1000 - drift, dl, 12) + MULSHIFT(drift, d2, 12);
    if (m_spinTime) {
      dl = dl * (0x1000 - (m_spinTime << 12) / 1000) / 4096;
    }
    if ((m_motor->m_flags & 1) && m_leanState != 0 && m_leanState != 3) {
      dl = CLAMP16(dl, -0x80, 0x80);
    }
    dl <<= 4;
    m_yaw += dl;
    o = (m_steer << 12) / m_motor->m_steerScale;
    o = CLAMP16(o, -0x1000, 0x1000);
    {
      int z = 0x1000 - m_speed / 30;

      if (z < 0) {
        z = 0;
      }
      o = o * z / 4096;
    }
    if (abs(m_slide) > 16) {
      int n = m_slide * 3 / 4;

      if (m_motorKind == 0) {
        n *= 2;
      }
      if (m_motorKind == 2) {
        n *= 4;
      } else if (m_motorKind == 1) {
        n *= 2;
      }
      o += n;
      o = CLAMP16(o, -0x1000, 0x1000);
    }
    m_steerAngle = (m_steerAngle + m_motor->m_maxSteer * o / 4096) / 2;
  }
}

/* The clamps are nested ?:s (the power into its own variable, the low end
 * of hi through hi, the motor's bound compared as hi > bound), the three
 * flag bytes read through S8() and the targets stored in each arm (one
 * store after cross-jumping). Every arm reads the motor through b->m_motor
 * each time, with no local: GCSE's PRE then keeps the copies the original
 * makes in the m_16C tests' delay slots, and in arm 1 the copy reads 0x13C
 * and the load 0x120, as the original. The ratio is copied back into s
 * (s = r;) for the arm 1 term, which gives the original's registers at the
 * top. b is a const pointer: its stack home is then unchanging, so
 * local-alloc gives the low gear's 0x266 a second REG_EQUIV (the m_08 it is
 * stored to), and that keeps jump2's "x = a; goto l" rewrite off it
 * (docs/matching_techniques.md, "A const pointer parameter"). */
/* The drift (m_drift, eased): how much CobjetMotoHumain::Turn slides the bike
 * along m_turnDir rather than its heading, its range from the speed and the
 * motor, its target set by the bike's state (m_drifting); the boost's and
 * the brake's slides (m_boostSlide, m_brakeSlide), and m_highside when one
 * ends at speed. */
int CobjetMotoHumain::Drift() {
  int s = m_speed / (m_topSpeed / 4096);
  int r = s < 0 ? 0 : (s > 0x1000 ? 0x1000 : s);
  int lo, hi, f;

  s = r;
  do {
    lo = 0;
  } while (0);
  hi = 0x1000;
  if (m_motorKind == 2) {

    lo = m_motor->m_pitchLow;
    if (m_motor->m_usesSetup) {
      int k = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

      if (k == 1) {
        lo += 0x199;
      } else if (k == 2) {
        lo += 0x333;
      }
    }
    hi = m_motor->m_pitchHigh;
  } else if (m_motorKind == 1) {
    lo = m_motor->m_pitchLow;
    if (m_motor->m_usesSetup) {
      int k = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

      if (k == 1) {
        lo += 0xA3;
      } else if (k == 2) {
        lo += 0x147;
      }
    }
    if (!m_brakeSlide) {
      int d = (m_motor->m_pitchHigh - lo) * s / 4096;
      int q = (m_steer << 12) / m_motor->m_steerScale;

      int c = q < -0x1000 ? -0x1000 : (q > 0x1000 ? 0x1000 : q);

      d = d * abs(c) / 4096;
      lo += d;
    }
    hi = m_motor->m_pitchHigh;
  } else if (m_motorKind == 0) {

    if (m_motor->m_flags & 1) {
      int tgt = 0;
      int st = (s8)m_leanState;

      if (st == 3) {
        tgt = 0x4CC;
      } else if (st) {
        tgt = 0xCCC;
      }
      m_leanDriftRange += (tgt - m_leanDriftRange) / 4;
      if (tgt < m_leanDriftRange) {
        m_leanDriftRange -= 2;
        if (m_leanDriftRange < tgt) {
          m_leanDriftRange = tgt;
        }
      } else if (m_leanDriftRange < tgt) {
        m_leanDriftRange += 2;
        if (tgt < m_leanDriftRange) {
          m_leanDriftRange = tgt;
        }
      }
      hi = m_leanDriftRange;
      lo = hi;
    } else {
      if ((m_offRoad & 2) || (m_offRoad & 1)) {
        hi = r;
        hi = hi < 0x800
                 ? 0x800
                 : (hi > m_motor->m_pitchHigh ? m_motor->m_pitchHigh : hi);
      } else if (gRace->m_race->m_settings->m_discipline == 7 &&
                 m_spinTime > 0 && m_spin) {
        hi = r;
        hi = hi < 0x800
                 ? 0x800
                 : (hi > m_motor->m_pitchHigh ? m_motor->m_pitchHigh : hi);
      }
      lo = m_motor->m_pitchLow;
    }
  }
  if ((m_motor->m_flags & 4) && r > 0x1000) {
    m_randomDriftTimer -= m_frameMs;
    if (m_randomDriftTimer <= 0) {
      m_randomDriftTimer = (m_pos.vx + m_pos.vz) % 1000;
      if (!m_randomDrift && (m_pos.vy & 1)) {
        m_randomDrift = 1;
      } else {
        m_randomDrift = 0;
      }
    }
  } else {
    m_randomDrift = 0;
  }
  if (m_motorKind == 1) {
    if (m_braking) {
      m_brakeSlide = 1;
    } else if (m_brakeSlide) {
      Vector3 w;

      w.vy = 0;
      w.vx = m_velocity.vz;
      w.vz = -m_velocity.vx;
      VecSetLength64(&w, 17);
      if (abs(VecDotShift(&m_heading, &w, 17) >> 14) < 0x100) {
        m_brakeSlide = 0;
      }
    }
  } else if (m_topSpeed / 2 < m_speed && m_braking && abs(m_lean) >= 0xCCD) {
    if (!m_lastBraking) {
      m_brakeSlide = 1;
    }
  } else if (!m_braking) {
    if (m_brakeSlide && m_topSpeed / 3 < m_speed) {
      m_highside = 1;
    }
    m_brakeSlide = 0;
  }
  if (m_motorKind == 0) {
    if (m_topSpeed / 3 < m_speed && m_boost && abs(m_lean) >= 0x99A) {
      if (!m_lastBoost) {
        m_boostSlide = 1;
        m_boostSlideTime = 0;
      }
    } else if (!m_boost) {
      if (S8(m_boostSlide)) {
        m_highside = 1;
      }
      m_boostSlide = 0;
    }
    if (S8(m_boostSlide)) {
      m_boostSlideTime += m_frameMs;
      if (m_boostSlideTime >= 0x1C3) {
        m_boostSlide = 0;
        m_highside = 1;
      }
    }
  } else if (m_motorKind != 1) {

    if (m_state->m_onGround) {
      if (m_speed > 0x400 && m_boost && abs(m_lean) >= 0x334) {
        m_boostSlide = 1;
      } else if (!(m_state->m_00 & 0x80) || !m_throttleHeld) {
        if (S8(m_boostSlide)) {
          m_boostSlide = 0;
        }
      }
    } else {
      m_boostSlide = 0;
    }
  }
  f = 0;
  if ((m_offRoad & 2) || (m_offRoad & 1)) {
    if (m_offRoadTime >= 0x97) {
      f = 1;
    }
    m_offRoadTime += m_frameMs;
  } else {
    m_offRoadTime = 0;
  }
  if (gRace->m_race->m_settings->m_discipline == 7 && m_spinTime > 0 &&
      m_spin) {
    f = 1;
  }
  if (m_randomDrift || (*(u32 *)&m_boostSlide & 0xFFFFFF) || S8(m_wheelspin)) {
    f = 1;
  }
  m_drifting = 0;
  if (f) {
    m_drifting = 1;
    m_drift.m_target = hi;
    if (m_motorKind == 0) {
      if (*(u16 *)&m_boostSlide) {
        m_drift.m_rate = 0x333;
      } else {
        m_drift.m_rate = 0x666;
      }
    } else if (m_motorKind == 1) {
      if (m_brakeSlide) {
        m_drift.m_rate = 0x4CC;
      } else {
        m_drift.m_rate = 0x333;
      }
    } else if (m_motorKind == 2) {
      m_drift.m_rate = 0x333;
    } else {
      m_drift.m_rate = 0x400;
    }
  } else {
    m_drift.m_target = lo;
    if (m_motorKind == 0) {
      m_drift.m_rate = 0x266;
    } else if (m_motorKind == 2) {
      m_drift.m_rate = 0x51E;
    } else if (m_motorKind == 1) {
      m_drift.m_rate = 0x2E1;
    } else {
      m_drift.m_rate = 0x400;
    }
  }
  if (m_drift.m_target < lo) {
    m_drift.m_target = lo;
  }
  if (hi < m_drift.m_target) {
    m_drift.m_target = hi;
  }
  m_drift.m_lead = 0x800;
  m_drift.Step(m_frameMs);
  return m_drift.m_value;
}

/* The tyres' grip by the time ridden (above 3 m/s, with the motor's m_16C,
 * the first motor kind): tyres 0 from 1 down to -1 between 60 and 120
 * s, tyres 2 from -1 up to 1 over 120 s, tyres 1 nothing. */
void CobjetMotoHumain::TyreWear() {
  if (!m_motorKind && m_motor->m_usesSetup && m_speed > 0x3000) {
    int t = m_tyreTime += m_frameMs;
    int k = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

    if (k == 0) {
      if (t <= 59999) {
        m_tyreGrip = 0x1000;
      } else if (t <= 119999) {
        m_tyreGrip = 0x1000 - ((t / 60 - 1000) << 13) / 1000;
      } else {
        m_tyreGrip = -0x1000;
      }
    } else if (k == 2) {
      if (t > 119999) {
        m_tyreGrip = 0x1000;
      } else {
        m_tyreGrip = ((t / 60) << 12) / 1000 - 0x1000;
      }
    } else {
      m_tyreGrip = 0;
    }
  }
}

void CobjetMotoHumain::PlaceAt(Vector3 *p, SVECTOR *r) {
  u16 e;

  VecCopyL_16(&m_pos, p);
  *(SVECTOR *)&m_rx = *r;
  Place();
  UpdateSpeed();
  e = m_motor->m_idle;
  m_gear = 0;
  m_clutch = 2;
  m_placed = 1;
  m_justPlaced = 1;
  m_forwardSpeed = 0;
  m_accel = 0;
  m_engineSpeed = e;
  MotoBase::ResetDrive(this);
  m_holdStill = 1;
  m_drive = 0;
  m_torqueBoost = 0x1000;
}

// Past this gear's upshift speed: the dashboard's shift light (chunk_57)
int CobjetMotoHumain::ShouldShiftUp() {
  if (m_motorKind == 3) {
    return 0;
  }
  return m_speed > m_motor->m_upshift[m_gear];
}

// The bike put where s is (its position, angles and place on the track), for
// a bike replacing another (chunk_32)
void CobjetMotoHumain::PlaceFrom(CobjetMotoHumain *s) {
  SVECTOR r, a;

  VecCopyL_16(&m_pos, &s->m_pos);
  MatAngles(s->m_matp, &a);
  r = a;
  *(SVECTOR *)&m_rx = r;
  LinkCopy(&m_racePos, &s->m_racePos);
  Place();
  VecCopyL_16(&m_lastPos, &s->m_lastPos);
  VecShl(&m_lastPos, 5);
  VecCopyL_16(&m_lastState->m_pos, &m_lastPos);
  CopyColl(s);
  m_justPlaced = 1;
}

/* chunk_17's head, to MatRotationSV_17, this file's deferred inline
 * (docs/source_files.md) */

/* The bike's object updated from its physics (bike.h;
 * docs/matching/issue-18-langimg-chunk17.md). */

extern "C" {
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_17(void *a, SVECTOR *v);
}

static inline void VecCopyL17(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

extern "C" {
void MotoShouldShiftUp_17(CobjetMotoHumain *b) asm(
    "ShouldShiftUp__16CobjetMotoHumain");
int MotoForwardSpeed_17(CobjetMotoHumain *b, void *m) asm(
    "ForwardSpeed__16CobjetMotoHumainP9MotoState");
}

static inline void SetT17(MATRIX *m, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  m->t[0] = x;
  m->t[1] = y;
  m->t[2] = z;
}

static inline void SetSV17(SVECTOR *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

// 2 pi is subtracted as sp * 2 in the first loop's body: the loop's own block
// doesn't know sp, so the product is hoisted, then folded to 0x6486 in a
// register (subu), and the angle is reloaded at the loop's top. The factor's
// three products are written out, reading b->m_470 in each (an inline taking it
// as k swapped the copy's registers). The bike's state for the frame: its
// position and speeds from the frame's motion, its gear and engine speed, its
// angles wrapped to +-pi, and its model's matrix.
void CobjetMotoHumain::UpdateObject() {
  Vector3 *pos;
  int i;
  int n;
  int s;
  int pi;
  int sp;
  SVECTOR r;
  SVECTOR *rp;

  MotoShouldShiftUp_17(this);
  pos = &m_pos;
  VecCopyL17(&m_lastPos, pos);
  KeepLast();
  m_sinceCrash += m_frameMs;
  VecCopyL17(pos, &m_state->m_pos);
  VecShr(pos, 5);
  VecCopyL17(&m_baseVelocity, &m_velocity);
  VecShr(&m_baseVelocity, 5);
  VecCopyL17(&m_rearPos, &m_rearWheel);
  VecShr(&m_rearPos, 5);
  VecCopyL17(&m_frontPos, &m_frontWheel);
  VecShr(&m_frontPos, 5);
  if (!m_entry->m_crashAsk) {
    m_moveSpeed = m_speed;
    m_forwardSpeed = MotoForwardSpeed_17(this, 0);
    if (m_moveScale != 0x1000) {
      m_moveSpeed = MULSHIFT(m_moveSpeed, m_moveScale, 12);
      m_forwardSpeed = MULSHIFT(m_forwardSpeed, m_moveScale, 12);
      m_wheelSpeed = MULSHIFT(m_wheelSpeed, m_moveScale, 12);
    }
  }
  {
    int f = m_state->m_frontDown != 0;

    if (m_state->m_backDown) {
      f |= 2;
    }
    m_onGround = f;
  }
  if (!m_motorKind) {
    VecCopyL17(&m_forwardAxis, &m_heading);
  } else {
    VecCopyL17(&m_forwardAxis, &m_forward);
  }
  VecShr(&m_forwardAxis, 14);
  if (m_motorKind == 3) {
    m_gearShown = 2;
  } else {
    m_gearShown = m_gear + 1;
    if (m_automatic && !m_clutchIn) {
      m_gearShown = 0;
    }
  }
  {
    Motor *m = m_motor;
    int x = m_engineSpeed;
    int cur = m_idleRevs;
    int lo = m->m_idle;

    s = cur + ((x - lo) << 12) / (cur + (0x1000 - lo));
    if (s == cur) {
      s += rand() * 122 >> 15;
    }
  }
  m_revs = s;
  m_revsShown = (m_revsShown + s) / 2;
  if (m_motorKind != 1 && m_onGround == 3) {
    m_hudSpeed = m_forwardSpeed;
  } else {
    m_hudSpeed = m_moveSpeed;
  }
  if (m_motor->m_hudTopSpeed) {
    m_hudSpeed =
        m_hudSpeed * (m_motor->m_hudTopSpeed + 1) / (m_topSpeed * 36 / 40960);
  }
  m_barAngle = m_steerEased;
  m_stepped = 1;
  m_rz = ((m_lean + m_leanExtra) << 12) / 25736;
  m_rx = (m_pitch << 12) / 25736;
  m_frontRiseSpeed =
      ((m_frontWheel.vy - m_lastFrontWheel.vy) >> 5) * 1000 / m_frameMs;
  i = 0;
  pi = 0x3243F;
  if (m_yaw > pi) {
    int t = pi * 2;

    while (m_yaw > pi && i < 100) {
      m_yaw -= t;
      i++;
    }
  }
  if (m_yaw < -pi) {
    int t = pi * 2;

    while (m_yaw < -pi && i < 200) {
      m_yaw += t;
      i++;
    }
  }
  m_ry = (((m_yaw >> 4) + m_yawOffset) << 12) / 25736;
  n = 0;
  sp = 0x3243;
  if (m_ry > sp) {
    while (m_ry > sp && n < 100) {
      m_ry -= sp * 2;
      n++;
    }
  }
  if (m_ry < -sp) {
    int t = sp * 2;

    while (m_ry < -sp && n < 200) {
      m_ry += t;
      n++;
    }
  }
  rp = &r;
  SetSV17(rp, m_rx, m_ry, -m_rz);
  MatRotationV(&m_mat, rp);
  *m_matp = m_mat;
  SetT17(m_matp, &m_pos);
  UpdateVelocity();
}

void MatRotationSV_17(void *a, SVECTOR *v) {
  MatRotation((MATRIX *)a, v->vx, v->vy, v->vz);
}
