#include "common.h"
#include "gte.h"
#include "langimg/bike.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/hud.h"
#include "langimg/motobase.h"
#include "langimg/motor.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/rumble.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"

/* The game's code built with GCC 2.91.66: the AI's bike, motobase.h's MotoAi,
 * on chunk_41's MotoBase (docs/source_files.md). One original file: chunk_41's
 * tail (from the constructor, 0x80064340), the old chunk_42 and chunk_43 and
 * chunk_44's head, to this file's copy of MatRotationSV (an inline, written at
 * the end of the file; chunk_41 ends with its own). Its data is the class's
 * vtable (0x800C7684), its .sbss race.h's words (0x800CB428-0x800CB478). */

// race.h's globals (chunk_41, chunk_42 and chunk_43 read them)
int D_800CB428, gAiPressureMax, gAiFollowCapGap, gAiNearMin, gAiFollowSlowGap,
    gAiNearMax, gAiPressMin;
int gAiPressMax, gAiSlowAccel, gAiDrifts, gAiSlowMaxSpeed, gAiFollowMargin,
    gAiBreakGap, gAiCloseStopGap;
int gAiCloseFollowGap, D_800CB464, gAiGroupCount, D_800CB46C, D_800CB470,
    gAiSlowLineScale;

void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* Was chunk_41's tail (docs/matching/issue-42-langimg-chunk41.md) */

extern "C" {
extern int gMotoAiVtable; // a vtable
// this file's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming"), at
// its end
void MatRotationSV_44(MATRIX *m, SVECTOR *a);
// An entry's bike (race.h's RaceEntry::m_bike is its base, MotoBase)
#define BIKEAI(e) ((MotoAi *)(e)->m_bike)
}

// A vector copied with all three loads first (chunk_46's VecCopyL)
static inline void VecCopyL41(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// A turn about y alone, from r's heading made unit length (stored by columns)
static inline void Yaw41(MATRIX *m, MATRIX *r) {
  int a = r->m[0][2];
  int b = r->m[2][2];
  int l = MathSqrt(a * a + b * b);

  if (l) {
    l = 0x1000000 / l;
  }
  a = a * l >> 12;
  b = b * l >> 12;
  m->m[0][0] = b;
  m->m[1][0] = 0;
  m->m[2][0] = -a;
  m->m[0][1] = 0;
  m->m[1][1] = 0x1000;
  m->m[2][1] = 0;
  m->m[0][2] = a;
  m->m[1][2] = 0;
  m->m[2][2] = b;
  m->t[2] = 0;
  m->t[1] = 0;
  m->t[0] = 0;
}

static inline void SetV41(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

// The cell at p, or none
static inline CollFace *Cell41At(CollSurface *g, Vector3 *p) {
  CollFace *c = 0;
  int k = CollSurfaceFindFace(g, p, 0, 0);

  if (k != -1) {
    c = &g->m_faces[k];
  }
  return c;
}

// A state given a new cell (the old one kept) and position
static inline void Push41(CollPos *s, CollFace *c, Vector3 *p) {
  CollFace *old = s->m_face;

  s->m_face = c;
  s->m_lastFace = (int)old;
  VecCopyL41(&s->m_pos, p);
}

// A vector turned by m, and moved: one call each, so their address arguments
// are rebuilt at each call (MotoBasePlaceColl)
static inline void Mul41(MATRIX *m, Vector3 *w, Vector3 *v) {
  VecRotate(m, w, v);
}

static inline void Add41(Vector3 *v, Vector3 *t) { VecAdd(v, t); }

static inline void StCopy41(CollPos *d, CollPos *s) {
  d->m_face = s->m_face;
  d->m_lastFace = s->m_lastFace;
  VecCopyL41(&d->m_pos, &s->m_pos);
  VecCopyL41(&d->m_14, &s->m_14);
}

// A vector copied field by field
static inline void VecCopy41(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

/* The constructor: the base's, the vtable, eight elements with empty
 * constructors, its fields. */
MotoAi *MotoAiInit(MotoAi *o) {
  int *v;
  short *w;
  u8 *q;
  int j;

  MotoBaseInit(o);
  o->m_vtable = &gMotoAiVtable;
  q = (u8 *)o;
  j = 7;
  do {
    q += 4;
  } while (--j != -1);
  v = (int *)&o->m_pos;
  w = &o->m_rx;
  o->m_human = 0;
  o->m_5A = 0;
  v[0] = 0;
  v[1] = 0;
  v[2] = 0;
  w[0] = 0;
  w[1] = 0;
  w[2] = 0;
  MotoAiUpdateMatrix(o);
  gAiDrifts = 0;
  return o;
}

void MotoAiDelete(MotoAi *o, int f) {
  o->m_vtable = &gMotoAiVtable;
  MotoBaseDelete(o, f);
}

static inline void SetSV41(SVECTOR *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

static inline void SetVec41(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

// A matrix's translation set, all three loads first
static inline void SetTrans41(MATRIX *m, Vector3 *v) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;

  m->t[0] = x;
  m->t[1] = y;
  m->t[2] = z;
}

// A rotation matrix from three angles, its translation cleared
static inline void Rot41(MATRIX *m, SVECTOR *a, int x, int y, int z) {
  SetSV41(a, x, y, z);
  MatRotationSV_44(m, a);
  m->t[2] = 0;
  m->t[1] = 0;
  m->t[0] = 0;
}

// A matrix's translation
static inline Vector3 *MatTrans41(MATRIX *m) { return (Vector3 *)m->t; }

static inline void Angles41(MotoAi *o) {
  MATRIX m1;
  MATRIX m2;
  MATRIX m3;
  SVECTOR a;
  MATRIX m4;
  SVECTOR b;
  MATRIX m5;
  SVECTOR c;
  short *p = &o->m_rx;

  o->m_pitch = p[0];
  o->m_yaw = p[1];
  o->m_lean = p[2];
  Rot41(&m3, &a, 0, o->m_yaw, 0);
  Rot41(&m4, &b, -o->m_pitch, 0, 0);
  MatMul(&m3, &m4, &m2);
  VecRotateGte((Vector3 *)m4.t, (Vector3 *)m2.t);
  VecAdd(MatTrans41(&m2), (Vector3 *)m3.t);
  Rot41(&m5, &c, 0, 0, -o->m_lean);
  MatMul(&m2, &m5, &m1);
  VecRotateGte((Vector3 *)m5.t, (Vector3 *)m1.t);
  VecAdd((Vector3 *)m1.t, MatTrans41(&m2));
  o->m_rot = m1;
}

/* The matrix from the angles (y, then x, then z), the forward vector through
 * it, the positions kept. */
void MotoAiUpdateMatrix(MotoAi *o) {
  Angles41(o);
  {
    Vector3 out;
    Vector3 v;
    MATRIX *m = &o->m_rot;
    Vector3 *po = &out;

    SetVec41(&v, 0, 0, 0x1000);
    VecRotate(m, &v, po);
    VecAdd(po, MatTrans41(&o->m_rot));
    VecCopyL41(&o->m_lastTurnDir, po);
    VecCopyL41(&o->m_dir, &o->m_lastTurnDir);
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    SetTrans41(m, &o->m_pos);
    VecCopyL41(&o->m_prevLastPos, &o->m_lastPos);
    VecCopyL41(&o->m_lastPos, &o->m_pos);
  }
}

static inline void VecZero41(Vector3 *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

// Zeroed last field first
static inline void VecZeroR41(Vector3 *v) { v->vx = v->vy = v->vz = 0; }

static inline void Ident41(MATRIX *m) {
  m->m[0][0] = 0x1000;
  m->t[0] = 0;
  m->m[0][2] = 0;
  m->m[0][1] = 0;
  m->m[1][1] = 0x1000;
  m->t[1] = 0;
  m->m[1][2] = 0;
  m->m[1][0] = 0;
  m->m[2][2] = 0x1000;
  m->t[2] = 0;
  m->m[2][1] = 0;
  m->m[2][0] = 0;
}

/* The model's reset: its motion state (chunk_42's MotoAiResetMotion's stores
 * and more), its state on the floor, its lane from the race's kind and its
 * index. The -1 for 0x400 is stored last before the matrices (the original sets
 * it in $v1 above the stores through 0x318's address), and CollPosMove returns
 * an int (0x220's reload after it in $v1). */
void MotoAiReset(MotoAi *o, CModuleMr3 *g) {
  MATRIX *m;

  MotoBaseReset(o);
  MotoAiClearPoints(o);
  o->m_groundEvent = 0;
  o->m_groundRate = 0;
  o->m_lastGroundRate = 0;
  o->m_groundLevel = 0x1000;
  o->m_dt = 0;
  o->m_frameMs = 0;
  o->m_speed = 0;
  VecCopyL41(&o->m_lastPos, &o->m_pos);
  VecCopyL41(&o->m_prevLastPos, &o->m_lastPos);
  o->m_lean = 0;
  o->m_yaw = 0;
  o->m_pitch = 0;
  VecZero41(&o->m_velocity);
  VecZero41(&o->m_30C);
  VecZero41(&o->m_318);
  m = &o->m_rot;
  o->m_338 = 0;
  o->m_344 = 0;
  o->m_laneOffset = 0;
  o->m_354 = 0;
  o->m_350 = 0;
  o->m_takeoff = 0;
  o->m_justLanded = 0;
  o->m_landFrames = 0;
  o->m_hitFrames = 0;
  o->m_294 = 0;
  o->m_288.vy = 0;
  o->m_launchVy = 0;
  o->m_pitchMove = 0;
  o->m_pitchTurn = 0;
  o->m_jump = 0;
  o->m_jumpGate = -1;
  Ident41(m);
  m->t[0] = m->t[1] = m->t[2] = 0;
  VecZeroR41(&o->m_dir);
  VecZeroR41(&o->m_lastDir);
  VecZeroR41(&o->m_lastTurnDir);
  o->m_floorY = 0;
  VecZeroR41(&o->m_floorUp);
  o->m_slopeAccel = 0;
  o->m_accelNow = 0;
  o->m_airPitch = 0;
  o->m_playerGap = 0;
  SetV41(&o->m_aim, 0xCDCDCDCD, 0xCDCDCDCD, 0xCDCDCDCD);
  o->m_pitchDrop = 0;
  o->m_driftYaw = 0;
  Ident41(&o->m_driftRot);
  gAiPressureMax = 0;
  o->m_428 = 0;
  o->m_36C = 0;
  o->m_easeAirPitch = 0;
  o->m_easeAirYaw = 0;
  o->m_surface = 0;
  o->m_targetSpeed = 0;
  o->m_breakTime = o->m_breakSecs * 1000;
  o->m_pressTime = o->m_pressSecs * 1000;
  o->m_hit = 0;
  if (o->m_bodyColl) {
    Vector3 p;

    o->m_bodyColl->m_face = 0;
    o->m_bodyColl->m_lastFace = 0;
    VecCopyL41(&o->m_bodyColl->m_pos, &o->m_pos);
    p = o->m_pos;
    CollPosMove(o->m_bodyColl, &p);
    if (o->m_bodyColl->m_face) {
      o->m_pos.vy = CollFaceHeight(o->m_bodyColl->m_face, &p, 0);
    }
  }
  o->m_behaviour = 6;
  o->m_starting = 1;
  if (g->m_track->m_startLines && o->m_entry) {
    if (o->m_raceState == 3 || o->m_raceState == 7 || o->m_raceState == 8) {
      switch (g->m_track->m_startLines) {
      case 1:
        o->m_racePos.m_lane = 0;
        break;
      case 2:
        if (o->m_settings == 0 || o->m_settings == 2) {
          o->m_racePos.m_lane = 1;
        } else {
          o->m_racePos.m_lane = 0;
        }
        break;
      default:
        o->m_racePos.m_lane =
            (o->m_entry->m_grid + 1) % g->m_track->m_startLines;
        break;
      }
    } else {
      switch (g->m_track->m_startLines) {
      case 1:
        o->m_racePos.m_lane = 0;
        break;
      case 2:
        if (o->m_settings == 1 || o->m_settings == 2) {
          o->m_racePos.m_lane = 0;
        } else {
          o->m_racePos.m_lane = 1;
        }
        break;
      case 4:
        switch (o->m_settings) {
        case 0:
          o->m_racePos.m_lane = 2;
          break;
        case 1:
          o->m_racePos.m_lane = 0;
          break;
        case 2:
          o->m_racePos.m_lane = 1;
          break;
        case 3:
          o->m_racePos.m_lane = 3;
          break;
        }
        break;
      default:
        o->m_racePos.m_lane = o->m_entry->m_grid % g->m_track->m_startLines;
        break;
      }
    }
  }
  VecZero41(&o->m_avoidEased);
  o->m_sideOffset = 0;
  o->m_target = 0;
  o->m_driveFlags = 0;
  {
    int k = o->m_entry->m_info->m_category;

    if (k > 0) {
      if (k < 5) {
        o->m_motorKind = 1;
      } else if (k < 7) {
        o->m_motorKind = 0;
      }
    }
  }
}

void MotoAiSetup(MotoAi *o, CModuleMr3 *g, RaceEntry *b, int k) {
  int f, h, top;

  if (b->m_info->m_category == 5) {
    o->m_334 = 700;
  } else {
    o->m_334 = 350;
  }
  switch (gGameDifficulty) {
  case 0:
    f = g->m_track->m_aiSkill[0] + gGameAiSkill;
    break;
  case 1:
    f = g->m_track->m_aiSkill[1] + gGameAiSkill;
    break;
  default:
    f = g->m_track->m_aiSkill[2] + gGameAiSkill;
    break;
  }
  if (f < 0x199) {
    f = 0x199;
  }
  h = 0x2000 - f;
  o->m_accel0 = MULSHIFT(g->m_aiTunings[k].m_accel0, f, 12);
  o->m_decel = g->m_aiTunings[k].m_decel;
  o->m_launchScale = MULSHIFT(g->m_aiTunings[k].m_launchScale, f, 12);
  o->m_lineScale = MULSHIFT(g->m_aiTunings[k].m_lineScale, f, 12);
  top = MULSHIFT(g->m_aiTunings[k].m_maxSpeed, f, 12);
  o->m_maxSpeed = top;
  o->m_lineBase = g->m_aiTunings[k].m_lineBase;
  o->m_group = g->m_aiTunings[k].m_group;
  o->m_breakSecs = MULSHIFT(g->m_aiTunings[k].m_breakSecs, h, 12);
  o->m_pressSecs = MULSHIFT(g->m_aiTunings[k].m_pressSecs, h, 12);
  o->m_behindBoost = MULSHIFT(g->m_aiTunings[k].m_behindBoost, f, 12);
  o->m_aheadBoost = MULSHIFT(g->m_aiTunings[k].m_aheadBoost, f, 12);
  o->m_startAccel = MULSHIFT(g->m_aiTunings[k].m_startAccel, f, 12);
  o->m_startDist = g->m_aiTunings[k].m_startDist;
  o->m_topSpeed = top;
  gAiSlowMaxSpeed = MULSHIFT(g->m_track->m_aiSlowMaxSpeed, f, 12);
  gAiSlowLineScale = MULSHIFT(g->m_track->m_aiSlowLineScale, f, 12);
  gAiGroupCount = g->m_track->m_groupCount;
  gAiFollowCapGap = g->m_track->m_aiFollowCapGap;
  gAiFollowSlowGap = g->m_track->m_aiFollowSlowGap;
  gAiCloseStopGap = g->m_track->m_aiCloseStopGap;
  gAiCloseFollowGap = g->m_track->m_aiCloseFollowGap;
  gAiBreakGap = MULSHIFT(g->m_track->m_aiBreakGap, h, 12);
  gAiSlowAccel = MULSHIFT(g->m_track->m_aiSlowAccel, f, 12);
  gAiFollowMargin = g->m_track->m_aiFollowMargin;
  D_800CB428 = g->m_track->m_15C;
  gAiNearMax = g->m_track->m_aiNearMax;
  gAiNearMin = g->m_track->m_aiNearMin;
  gAiPressMax = MULSHIFT(g->m_track->m_aiPressMax, f, 12);
  gAiPressMin = MULSHIFT(g->m_track->m_aiPressMin, f, 12);
  D_800CB464 = MULSHIFT(g->m_track->m_170, f, 12);
  switch (o->m_entry->m_info->m_category) {
  case 1:
    D_800CB46C = 1500;
    D_800CB470 = 800;
    gAiDrifts = 1;
    break;
  case 2:
    D_800CB46C = 1500;
    D_800CB470 = 800;
    gAiDrifts = 1;
    break;
  case 3:
    D_800CB46C = 1500;
    D_800CB470 = 800;
    gAiDrifts = 1;
    break;
  case 4:
    D_800CB46C = 1500;
    D_800CB470 = 800;
    gAiDrifts = 1;
    break;
  case 5:
    D_800CB46C = 1500;
    D_800CB470 = 800;
    gAiDrifts = 0;
    break;
  case 6:
    D_800CB46C = 1500;
    D_800CB470 = 800;
    gAiDrifts = 0;
    break;
  }
  {
    int r = g->m_race->m_settings->m_discipline;

    o->m_settings = k;
    o->m_raceState = r;
  }
}

int MotoAiLineSpeed(MotoAi *o, int i, int j, int k, int s, int max, Track *t) {
  int v = ((TrackLine *)((j << 5) + (u8 *)t->m_lists[i].m_lines[k]))->m_height
          << 11;
  int b = o->m_lineBase;
  int r;

  if (b < v) {
    v = (s * ((v - b) >> 2) >> 10) + b;
  }
  r = v;
  if (o->m_raceState == 7) {
    r <<= 1;
  }
  if (o->m_driveFlags & 1) {
    r >>= 1;
  }
  if (max < r) {
    r = max;
  }
  return r;
}

// A point of a section moved sideways to its lane
static inline void LanePt41(TrackGateList *r, int i, int k, Vector3 *out,
                            Vector3 *d) {
  VecCopyL41(out, &r->m_gates[i].m_pos);
  d->vx = gSinCosTable[(r->m_gates[i].m_heading - 0x400) & 0xFFF][1];
  d->vy = 0;
  d->vz = gSinCosTable[(r->m_gates[i].m_heading - 0x400) & 0xFFF][0];
  VecMul(d, r->m_lines[k][i].m_offset << 9);
  VecShr(d, 12);
  VecAdd(out, d);
}

/* Two sections' lane points and their height difference over the distance. */
void MotoAiSlope(MotoAi *o, int *out, Track *t) {
  if (out) {
    int i = o->m_racePos.m_pt1;
    int h0 =
        t->m_lists[o->m_racePos.m_sec1].m_lines[o->m_racePos.m_lane][i].m_height
        << 11;
    int h1 = t->m_lists[o->m_racePos.m_sec2]
                 .m_lines[o->m_racePos.m_lane][o->m_racePos.m_pt2]
                 .m_height
             << 11;
    Vector3 p, q, d;
    int k;

    if (h0 == h1) {
      *out = 0;
      return;
    }
    LanePt41(&t->m_lists[o->m_racePos.m_sec1], i, o->m_racePos.m_lane, &p, &d);
    LanePt41(&t->m_lists[o->m_racePos.m_sec2], o->m_racePos.m_pt2,
             o->m_racePos.m_lane, &q, &d);
    k = (h1 - h0) * ((h0 + h1) >> 1);
    VecSubTo(&d, &q, &p);
    k /= VecLength(&d);
    *out = k;
    if (gAiSlowAccel < k) {
      *out = gAiSlowAccel;
    }
  }
}

void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* Was chunk_42: more of a bike's model
 * (docs/matching/issue-43-langimg-chunk42.md). */

extern "C" {

extern int gAiSlowMaxSpeed, gAiFollowMargin, gAiSlowLineScale;
// VecDivTo returns its destination, but this file's callers ignore it
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");
}

static inline void VecCopyL42(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecCopy42(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

static inline void VecZero42(Vector3 *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

#define KIND42(w) ((int)((w) << 26) >> 27)

/* Each bike of the run from this one: its target speed from the track's
 * sections (or the leader's), then its speed towards it. */
void MotoAiSpeeds(MotoAi *m, int mask, Track *t) {
  Vector3 a, c, b;
  int two = 2;
  RaceEntry *own = m->m_entry;
  Vector3 *pa = &a, *pc = &c, *pb = &b;

  do {
    if (t->m_enabled) {
      int s;
      int bit;

      if (m->m_driveFlags & 8) {
        s = 0;
      } else {
        int s1, s2;

        s1 = 0;
        s2 = 0;
        if ((m->m_driveFlags & 0x202) != two) {
          int v;

          s1 = MotoAiLineSpeed(m, m->m_racePos.m_sec1, m->m_racePos.m_pt1,
                               m->m_racePos.m_lane, m->m_lineScale,
                               m->m_maxSpeed, t);
          v = MotoAiLineSpeed(m, m->m_racePos.m_sec2, m->m_racePos.m_pt2,
                              m->m_racePos.m_lane, m->m_lineScale,
                              m->m_maxSpeed, t);
          s1 += (v - s1) * m->m_racePos.m_frac >> 12;
        }
        if (m->m_driveFlags & 0x202) {
          int v;

          s2 = MotoAiLineSpeed(m, m->m_racePos.m_sec1, m->m_racePos.m_pt1,
                               m->m_racePos.m_lane, gAiSlowLineScale,
                               gAiSlowMaxSpeed, t);
          v = MotoAiLineSpeed(m, m->m_racePos.m_sec2, m->m_racePos.m_pt2,
                              m->m_racePos.m_lane, gAiSlowLineScale,
                              gAiSlowMaxSpeed, t);
          s2 += (v - s2) * m->m_racePos.m_frac >> 12;
        }
        if (m->m_driveFlags & 0x200) {
          int l = BIKEAI(t->m_ringFirst)->m_moveSpeed;
          int k = gAiPressureMax >> 2;

          if (s1 < l) {
            if (m->m_racePos.m_place < t->m_playerPlace ||
                t->m_playerPlace == -1) {
              l += m->m_aheadBoost;
            } else {
              l += m->m_behindBoost;
            }
            s1 = (l * k + s1 * (0x400 - k)) >> 10;
          }
        } else if (s1 < s2) {
          s1 = s2;
        }
        if (m->m_driveFlags & 4) {
          int l = m->m_target->m_moveSpeed;

          if (l < s1) {
            s1 = l;
          }
        }
        if (m->m_driveFlags & 0x20) {
          int l = m->m_target->m_moveSpeed + gAiFollowMargin;

          if (l < s1) {
            s1 = l;
          }
        }
        s = s1;
      }
      m->m_targetSpeed = s;
      bit = 1 << m->m_entry->m_playerIndex;
      if (mask & bit) {
        if (m->m_driveFlags & 0x400) {
          if (0x19000 < m->m_speed) {
            m->m_speed -= (m->m_speed - 0x19000) >> 2;
          } else {
            m->m_speed = 0x19000;
          }
          m->m_targetSpeed = m->m_speed;
          a = m->m_velocity;
          VecNormalize(pa);
          VecMulToK(pb, m->m_speed, pa);
          VecDivToV(pc, pb, 0x1000);
          VecCopyL42(&m->m_velocity, &c);
        } else if (!m->m_hit) {
          int k;
          int d;

          MotoAiSlope(m, &k, t);
          d = s - m->m_speed;
          if (k >= 0) {
            int c;

            k = (m->m_slopeAccel + k) >> 1;
            c = m->m_slopeAccel;
            if (k < c) {
              int e = c - k;

              if (e > 0x7000) {
                e = 0x7000;
              }
              m->m_slopeAccel = c - e;
            } else {
              int e = k - c;

              if (e > 0x7000) {
                e = 0x7000;
              }
              m->m_slopeAccel = c + e;
            }
          } else {
            m->m_slopeAccel = k;
          }
          if (m->m_speed < s) {
            int a;

            MotoAiAccel(m, m->m_maxSpeed);
            a = m->m_decel + m->m_slopeAccel;
            m->m_speed += (((m->m_accelNow - a) * m->m_avoidSpeed >> 12) + a) *
                          m->m_dt / 4096;
            if (s < m->m_speed) {
              m->m_speed = s;
            }
          } else {
            int a = m->m_decel + m->m_slopeAccel;

            if (-d < 0x400) {
              a >>= 2;
            } else if (-d < 0x800) {
              a >>= 1;
            }
            m->m_speed += a * m->m_dt / 4096;
            if (m->m_speed < 0) {
              m->m_speed = 0;
            }
          }
        }
      } else {
        m->m_speed += -(m->m_dt << 14) / 4096;
        if (m->m_speed < 0x1000) {
          m->m_speed = 0;
        }
      }
    }
    m = BIKEAI(m->m_racePos.m_next);
  } while (KIND42(m->m_entry->m_flags) == two && own != m->m_entry);
}

// The point after (*s, *pt) on the track: the section's end goes back to its
// start, or from a side section to where it joins the main one. An inline, not
// a macro: each step's section address is then computed afresh from *s (sll,
// addu, sll, addu), where a macro's (s << 2) was one expression that PRE kept
// in a register of its own, set to 0 with s. secs[*s] read with no pointer to
// it: the address is then s * 20 + secs, as the original's (&secs[*s] gives
// secs first)
static inline void Next42(TrackGateList *secs, int *s, int *pt) {
  if (++*pt >= secs[*s].m_count) {
    *pt = 0;
    if (*s) {
      *pt = secs[*s].m_rejoin;
      *s = 0;
    }
  }
}

// Next42 for the stop search, stepping from q, the copy of the point the loop
// carries (pinned to $a0, see the search). The section's address written as
// integers with the offset first: &secs[*s] through a pointer gives secs + s *
// 20 (addu $v0, $a2, $v0), the original's is s * 20 + secs (addu $v0, $v0,
// $a2), shared by the count's and the rejoin's loads
static inline void Next42q(TrackGateList *secs, int *s, int *pt, int q) {
  TrackGateList *e =
      (TrackGateList *)(*s * (int)sizeof(TrackGateList) + (int)secs);

  *pt = q + 1;
  if (*pt >= e->m_count) {
    *pt = 0;
    if (*s) {
      *pt = e->m_rejoin;
      *s = 0;
    }
  }
}

// The first gate's copy into a: its x stored on &a (off $sp, as the original's
// sw $v1, 0x10($sp)) and y and z through pa (its reload copied into $t2).
// Through VecCopyL42(pa, ...) all three went through pa, reloaded twice;
// written out in place (not an inline) the address is the gate pointer's, in
// other registers
static inline void VecCopyA42(Vector3 *a, Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  a->vx = x;
  d->vy = y;
  d->vz = z;
}

// A drift eased back to 0 by d
#define DECAY42(v, d)                                                          \
  if ((v) > 0) {                                                               \
    if (((v) -= abs(d)) < 0) {                                                 \
      (v) = 0;                                                                 \
    }                                                                          \
  } else if ((v) < 0) {                                                        \
    if (((v) += abs(d)) > 0) {                                                 \
      (v) = 0;                                                                 \
    }                                                                          \
  }

// Matched over groups D31-D44b (docs/matching/issue-43-langimg-chunk42.md): the
// steps through the Next42 inlines; the stop search as an if and a do-while,
// its point copy pinned (above); r1's and r2's flags read once before mode 2's
// tests and its bound worked on in place; big declared after pf (its spill
// slot, 0x84, goes by pseudo number); the copy of the first gate into d on &d;
// sn = s and pn = pt after &secs[s] is taken (else CSE makes sn the head and
// PRE shares s << 2); sn's offset read before s's in the lane's height; VecShr
// in each arm of p164's block
/* Each AI bike of the run from this one steered along its lane of the track:
 * towards the points ahead, its speed from their records, kept off the track's
 * sides, then moved. */
int VecAddI(Vector3 *v, Vector3 *a) __asm__("VecAdd");
void MotoAiSteer(MotoAi *m, CModuleMr3 *g) {
  Vector3 a, b, c, d, e, f;
  RaceEntry *own = m->m_entry;
  Vector3 *pd = &d;
  Vector3 *pa = &a, *pc = &c, *pb = &b, *pf = &f;
  int big = 0x1388000;
  Vector3 *pe = &e;

  do {
    Track *t = g->m_track;

    if (TrackHasGates(t)) {
      VecCopyL42(&m->m_lastDir, &m->m_dir);
      if (m->m_speed > 0) {
        int p2 = m->m_racePos.m_pt2;
        int frac = m->m_racePos.m_frac;
        int lane = m->m_racePos.m_lane;
        int pt; // copied from p2 after mode 2's tests (see above)
        int s;
        TrackGateList *secs;
        int sn;
        int pn;

        if (m->m_raceState == 2) {
          TrackLine *r1 = &t->m_lists[m->m_racePos.m_sec1]
                               .m_lines[lane][m->m_racePos.m_pt1];
          TrackLine *r2 = &t->m_lists[m->m_racePos.m_sec2].m_lines[lane][p2];
          int f1 = r1->m_flags;
          int f2 = r2->m_flags;

          if (m->m_jump) {
            if (f2 & 0x80) {
              m->m_jump = -2;
              m->m_justLanded = 0;
              m->m_takeoff = 0;
              m->m_36C = 1;
              m->m_airPitch = m->m_pitch;
            } else {
              m->m_justLanded = 0;
              m->m_takeoff = 0;
            }
          } else if (!(f2 & 0x80) && (f1 & 0x80) && m->m_jumpGate != p2 &&
                     !(m->m_driveFlags & 0x80)) {
            // The bound worked on in place in one local, as the original keeps
            // it in r2's $a1; the * 3200 written as GCC splits it (* 25, << 7),
            // so the shift's result lands there too
            int lim = r2->m_height;
            int e1 = r1->m_height;

            lim -= e1;
            lim <<= 11;
            lim *= frac;
            lim >>= 12;
            lim += e1 << 11;
            lim *= 25;
            lim <<= 7;
            lim >>= 12;

            if (m->m_moveSpeed >= lim) {
              m->m_takeoff = 1;
              m->m_jump = 1;
              m->m_easeAirPitch = 1;
              m->m_easeAirYaw = 1;
              m->m_jumpGate = p2;
              m->m_onGround = 0;
              m->m_landFrames = 0;
              m->m_groundEvent = 2;
            }
          }
        }
        pt = p2;
        s = m->m_racePos.m_sec2;
        VecCopyL42(&b, &t->m_lists[s].m_gates[pt].m_pos);
        VecCopyA42(
            &a, pa,
            &t->m_lists[m->m_racePos.m_sec1].m_gates[m->m_racePos.m_pt1].m_pos);
        VecSubToV(pd, pa, &b);
        VecLength(pd);
        secs = t->m_lists;
        Next42(secs, &s, &pt);
        if (m->m_raceState == 2) {
          Next42(secs, &s, &pt);
          Next42(secs, &s, &pt);
        }
        if (m->m_jump) {
          // The point's copy carried round the loop, set before the first test
          // and at the bottom (the original's addu $a0, $s3 in both branches'
          // slots, and addiu $s3, $a0, 1 in the step). Pinned: as a pseudo,
          // GCSE's copy propagation saw q == pt on both edges into the loop and
          // stepped pt in place; OPAQUE instead keeps the copy out of the slots
          register int q asm("$4") = pt;

          if (!(secs[s].m_lines[lane][pt].m_flags & 0x80)) {
            do {
              Next42q(t->m_lists, &s, &pt, q);
              q = pt;
            } while (!(t->m_lists[s].m_lines[lane][pt].m_flags & 0x80));
          }
        }
        sn = s;
        pn = pt;
        Next42(secs, &sn, &pn);
        VecCopyL42(&b, &secs[s].m_gates[pt].m_pos);
        VecCopyL42(&c, &t->m_lists[sn].m_gates[pn].m_pos);
        VecSub(pc, pb);
        VecMul(pc, frac);
        VecShr(pc, 12);
        VecAddI(pb, pc);
        if (!m->m_far) {
          int dot;
          int h;
          int hn;
          TrackGate *p;
          int lo;
          int hi;
          Vector3 *p164;
          Vector3 *p174;
          int l;

          VecCopyL42(&d, &t->m_lists[m->m_racePos.m_sec2]
                              .m_gates[m->m_racePos.m_pt2]
                              .m_pos);
          VecSub(pd, &a);
          VecMul(pd, frac);
          VecShr(pd, 12);
          VecAddI(pd, &a);
          e.vx = m->m_racePos.m_n1.vz;
          e.vy = 0;
          e.vz = -m->m_racePos.m_n1.vx;
          VecSubToV(pf, &m->m_pos, pd);
          dot = VecDotFix(&e, pf);
          hn = t->m_lists[sn].m_lines[lane][pn].m_offset;
          h = t->m_lists[s].m_lines[lane][pt].m_offset;
          hn <<= 9;
          h <<= 9;
          h += (hn - h) * frac >> 12;
          if (m->m_raceState == 7) {
            h = (h + m->m_laneOffset * 7);
            h >>= 3;
          } else if (m->m_raceState == 2) {
            h = (h + m->m_laneOffset * 3);
            h >>= 2;
          } else {
            h = (h + m->m_laneOffset);
            h >>= 1;
          }
          m->m_laneOffset = h;
          p = &t->m_lists[m->m_racePos.m_sec1].m_gates[m->m_racePos.m_pt1];
          lo = p->m_room << 8;
          hi = -(p->m_roomOther << 8);
          if (dot < lo && hi < dot) {
            int q1 = big / (dot - lo);
            int q2 = big / (dot - hi);

            h += q1 + q2;
            m->m_180.vx -= q2;
            m->m_18C.vx -= q1;
          }
          if (!m->m_jump) {
            m->m_sideOffset = (m->m_sideOffset + h * 3) >> 2;
          }
          VecMul(pe, m->m_sideOffset);
          VecShr(pe, 12);
          VecAddI(&b, pe);
          p164 = &m->m_avoidEased;
          l = VecLength(p164);
          p174 = &m->m_avoidPush;
          if (l < VecLength(p174)) {
            VecAddI(p164, p174);
            VecShr(p164, 1);
          } else {
            VecMul(p164, 7);
            VecAddI(p164, p174);
            VecShr(p164, 3);
          }
          VecAddI(&b, p164);
        } else {
          m->m_laneOffset = 0;
          VecZero42(&m->m_avoidEased);
        }
        VecCopyL42(&m->m_aim, &b);
      }
      VecMulTo(pb, &m->m_velocity, m->m_dt);
      VecDivTo(&a, pb, 0x1000);
      VecMulTo(pc, &m->m_avoidVel, m->m_dt);
      VecDivTo(pb, pc, 0x1000);
      VecAddI(&a, pb);
      DECAY42(m->m_avoidVel.vx, m->m_avoidVelDecay.vx);
      DECAY42(m->m_avoidVel.vy, m->m_avoidVelDecay.vy);
      DECAY42(m->m_avoidVel.vz, m->m_avoidVelDecay.vz);
      VecCopyL42(&m->m_prevLastPos, &m->m_lastPos);
      VecCopyL42(&m->m_lastPos, &m->m_pos);
      VecAddI(&m->m_pos, &a);
    }
    m = BIKEAI(m->m_racePos.m_next);
  } while (KIND42(m->m_entry->m_flags) == 2 && own != m->m_entry);
}

extern "C" {
// A rotation as a quaternion (chunk_67's Quat67)

extern short gAcosTable[]; // angles by cosine
extern short D_800BF3A2[]
                       [2]; // libgte's cosine alias (cstbl.c: gSinCosTable + 2)
}

static inline void VecSet42(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

// The bike's pitch: the angle of its last move from the vertical
// &d through a pointer: the original keeps it in $s0 for both calls. The index
// in a local of its own: written in the subscript, GCSE's PRE shares the
// table's %hi with the m_takeoff block's lookups (set before that test);
// through i, the read builds the table in $t1 after the 0x800 is added, as the
// original.
static inline int Pitch42(MotoAi *m) {
  Vector3 d, e;
  Vector3 *pd = &d;
  int i;

  VecSubToV(pd, &m->m_pos, &m->m_lastPos);
  if (d.vy < 0) {
    d.vy >>= 1;
  }
  VecNormalize(pd);
  VecSet42(&e, 0, 0x1000, 0);
  i = ((d.vx * e.vx + d.vy * e.vy) / 4096 >> 1) + 0x800;
  return gAcosTable[i];
}

// r turned about z by the angle whose sine and cosine are sn and cs (the 0x1000
// stored through r, as the original)
static inline void RotZ42(MATRIX *r, int sn, int cs) {
  r->m[2][2] = 0x1000;
  r->m[2][0] = 0;
  r->m[0][2] = 0;
  r->m[2][1] = 0;
  r->m[1][2] = 0;
  r->m[1][1] = cs;
  r->m[0][0] = cs;
  r->m[0][1] = -sn;
  r->m[1][0] = sn;
}

// a turned by r into out, the translations carried along
static inline void MulT42(MATRIX *a, MATRIX *r, MATRIX *out) {
  MatMul(a, r, out);
  VecRotateGte((Vector3 *)r->t, (Vector3 *)out->t);
  VecAdd((Vector3 *)out->t, (Vector3 *)a->t);
}

// The destinations used once (pb, pc, pd below) set in pointers before the call
// ahead of theirs: written in the call, loop.c puts the address (a pseudo used
// once) back into its use and it is rebuilt with addiu; with a call between, it
// is left alone and shares the hoisted register.
/* Each bike of the run from this one: its direction turned towards the track's
 * (its wheels' floor when in the air), its velocity from its speed, and its
 * matrix rebuilt from the direction and its lean. */
void MotoAiTurn(MotoAi *m, CModuleMr3 *g) {
  RaceEntry *own = m->m_entry;

  do {
    Track *t = g->m_track;

    if (TrackHasGates(t)) {
      Vector3 a, b, c;

      a = m->m_aim;
      VecSub(&a, &m->m_pos);
      VecSetLength(&a, 12);
      if (m->m_landFrames) {
        // &b's pointer first: its hoisted register is set before &c's, as the
        // original
        Vector3 *pb = &b;

        VecDivToV(&c, &m->m_landDir, 0x10);
        VecMulTo(pb, &c, m->m_landFrames);
        VecAdd(&a, pb);
        VecSetLength(&a, 12);
        m->m_landFrames--;
      }
      if (m->m_speed > 0) {
        if (m->m_onGround) {
          Vector3 d;

          if ((u32)(m->m_raceState - 1) < 2) {
            Vector3 u, w, f, s, n, up;

            VecCopyL42(&u, &m->m_rearPt);
            u.vy = m->m_rearFloorY;
            VecCopyL42(&w, &m->m_frontPt);
            w.vy = m->m_frontFloorY;
            VecSubToV(&s, &w, &u);
            VecCopyL42(&f, &s);
            VecSetLength(&f, 12);
            VecSet42(&up, 0, 0x1000, 0);
            VecCrossFix(&s, &f, &up);
            VecCrossFix(&n, &s, &f);
            VecCrossFix(&d, &a, &n);
            VecCrossFix(&a, &n, &d);
          } else {
            VecCrossFix(&d, &a, &m->m_floorUp);
            VecCrossFix(&a, &m->m_floorUp, &d);
          }
          VecSetLength(&a, 12);
          if (m->m_jump) {
            b.vx = a.vx;
            b.vz = a.vz;
          } else {
            b.vx = (m->m_lastTurnDir.vx * 3 + a.vx) / 4;
            b.vz = (m->m_lastTurnDir.vz * 3 + a.vz) / 4;
          }
          if (m->m_hitFrames > 0) {
            m->m_hitFrames--;
            b.vy = (m->m_lastTurnDir.vy * 7 + a.vy) / 8;
          } else if (m->m_justLanded) {
            b.vy = (m->m_lastTurnDir.vy + a.vy) / 2;
          } else {
            b.vy = (m->m_lastTurnDir.vy * 3 + a.vy) / 4;
          }
          VecSetLength(&b, 12);
          if (!(m->m_driveFlags & 0x40)) {
            VecCopyL42(&m->m_dir, &b);
          }
          VecCopyL42(&m->m_velHistory[m->m_velNext], &m->m_velocity);
          m->m_velNext++;
          m->m_velCount++;
          m->m_velNext %= 8;
        } else {
          int r;

          if (m->m_takeoff) {
            int an;

            if (!m->m_jump) {
              int n = m->m_velCount;
              int best = m->m_velHistory[0].vy;
              int k = 0;
              int i;

              if (n > 8) {
                n = 8;
              }
              for (i = 1; i < n; i++) {
                if (best < m->m_velHistory[i].vy) {
                  best = m->m_velHistory[i].vy;
                  k = i;
                }
              }
              VecCopyL42(&m->m_velocity, &m->m_velHistory[k]);
              m->m_velocity.vy = m->m_velocity.vy * m->m_launchScale >> 12;
            }
            m->m_launchVy = m->m_velocity.vy;
            if (!m->m_velocity.vy) {
              m->m_launchVy = 1;
            }
            c = m->m_lastTurnDir;
            c.vy = 0;
            an = VecLength(&c);
            if (an > 0x1000) {
              an = 0x1000;
            }
            if (an < 0) {
              an = 0;
            }
            an = gAcosTable[(an + 0x1000) >> 1];
            m->m_airPitch = -an;
            if (m->m_lastTurnDir.vy < 0) {
              m->m_airPitch = an;
            }
            m->m_pitch = m->m_airPitch;
            VecCopyL42(&c, &a);
            c.vy = 0;
            VecNormalize(&c);
            an = gAcosTable[(c.vz + 0x1000) >> 1];
            m->m_airYaw = an;
            if (c.vx < 0) {
              m->m_airYaw = -an;
            }
            MotoAiClearPoints(m);
          }
          c.vx = m->m_rot.m[0][0];
          c.vy = 0;
          c.vz = m->m_rot.m[2][0];
          VecNormalize(&c);
          r = Pitch42(m) - 0x400;
          if (m->m_easeAirPitch) {
            // stored from v, then copied to r (the original's addu $s0, $v0)
            int v = (m->m_pitch * 3 + r) >> 2;

            m->m_pitch = v;
            m->m_airPitch = v;
            r = v;
          }
          if (m->m_easeAirYaw) {
            int v = (m->m_yaw * 7 + m->m_airYaw) / 8;

            m->m_yaw = v;
            if (v == m->m_airYaw) {
              m->m_easeAirYaw = 0;
            } else {
              m->m_airYaw = v;
            }
          }
          {
            Quaternion q;
            Vector3 h;

            QuatFromAxis(&q, &c, (short)r); // the angle as a short (sll, sra)
            h.vx = gSinCosTable[m->m_airYaw & 0xFFF][0];
            h.vy = 0;
            h.vz = D_800BF3A2[m->m_airYaw & 0xFFF][0];
            if (!(m->m_driveFlags & 0x40)) {
              QuatRotate(&q, &m->m_dir, &h);
            }
          }
          m->m_pitch = r;
        }
        if (m->m_speed > 0x1000) {
          if (m->m_driveFlags & 0x100) {
            m->m_lean >>= 1;
            if (m->m_lean == -1) {
              m->m_lean = 0;
            }
          } else {
            // the slope read alone and scaled in place (the original's lb and
            // sll in one register)
            int v = t->m_lists[m->m_racePos.m_sec1]
                        .m_lines[m->m_racePos.m_lane][m->m_racePos.m_pt1]
                        .m_lean;

            v *= 8;
            v = (m->m_lean * 2 + v) / 3;

            if (m->m_driftYaw) {
              int s = m->m_driftYaw << 12;
              int l = s >> 12;

              if (m->m_raceState == 2) {
                l = s >> 13;
              }
              // one test, the original's two slts into one register
              int past = v > 0 ? v < l : l < v;

              if (past) {
                v = l;
              }
            }
            m->m_lean = v;
          }
        }
      }
      if (m->m_hit) {
        Vector3 d, e, w, f, s, o;
        Vector3 *pe;
        int k;

        b.vx = m->m_lastTurnDir.vz;
        b.vy = 0;
        b.vz = -m->m_lastTurnDir.vx;
        k = VecDotShift(&b, &m->m_velocity, 12);
        VecSetLength(&b, 12);
        VecMulToK(&d, k, &b);
        VecDivToV(&c, &d, 0x1000);
        VecSubToV(&d, &m->m_velocity, &c);
        if (m->m_motorKind) {
          DECAY42(k, 0x5C2);
        } else {
          DECAY42(k, 0x199);
        }
        // &e in a register set before the call: the original's addiu in its
        // delay slot
        pe = &e;
        VecMulToK(&w, k, &b);
        VecDivToV(pe, &w, 0x1000);
        VecCopyL42(&c, &e);
        if (abs(k) < 0x1000) {
          m->m_hit = 0;
        }
        VecAddToV(&e, &d, &c);
        m->m_speed = VecLength(&e);
        w = e;
        VecSetLength(&w, 12);
        VecMulToK(&s, 0x20, &w);
        VecAddToV(&f, &s, &m->m_dir);
        VecSetLength(&f, 12);
        VecMulToK(&o, m->m_speed, &f);
        VecDivToV(&s, &o, 0x1000);
        VecCopyL42(&e, &s);
        VecCopyL42(&m->m_velocity, &e);
      } else if (m->m_onGround && !m->m_justLanded) {
        Vector3 *pb = &b;

        VecMulTo(&c, &m->m_dir, m->m_speed >> 2);
        VecDivToV(pb, &c, 0x400);
        VecCopyL42(&m->m_velocity, &b);
      } else if (m->m_takeoff) {
        if (!(m->m_driveFlags & 0x40)) {
          Vector3 d;
          Vector3 *pc = &c;

          VecSubToV(&b, &m->m_pos, &m->m_lastPos);
          VecNormalize(&b);
          VecMulTo(&d, &b, m->m_speed >> 2);
          VecDivToV(pc, &d, 0x400);
          VecCopyL42(&m->m_288, &c);
          m->m_velocity.vx = m->m_288.vx;
          m->m_velocity.vz = m->m_288.vz;
          if (m->m_raceState == 2) {
            m->m_288.vy = m->m_288.vy * 3 / 2;
          }
          m->m_294 = 0;
        } else {
          m->m_288.vy = 0;
        }
      } else if (m->m_288.vy) {
        if (m->m_raceState == 1) {
          VecShr(&m->m_288, 2);
          m->m_294 = 0;
          m->m_velocity.vy += m->m_288.vy;
        } else if (m->m_294) {
          VecShr(&m->m_288, 1);
          m->m_294 = 0;
          m->m_velocity.vy += m->m_288.vy;
        } else {
          m->m_294 = 0;
        }
      }
      m->m_velocity.vy -= m->m_dt * 0xEB32 / 4096;
      VecCopyL42(&m->m_lastTurnDir, &m->m_dir);
      m->m_rot.m[0][2] = m->m_dir.vx;
      m->m_rot.m[1][2] = m->m_dir.vy;
      m->m_rot.m[2][2] = m->m_dir.vz;
      b.vx = m->m_dir.vz;
      b.vy = 0;
      b.vz = -m->m_dir.vx;
      VecNormalize(&b);
      m->m_rot.m[0][0] = b.vx;
      m->m_rot.m[1][0] = b.vy;
      m->m_rot.m[2][0] = b.vz;
      {
        Vector3 d;

        // half the step from m_dir to m_lastDir (unused), written out: e's
        // address then shares the hoisted sp + 0x50, and its block ends so r
        // takes its slot
        {
          Vector3 *pd = &d;
          Vector3 e;

          VecAddToV(&e, &m->m_lastDir, &m->m_dir);
          VecDivToV(pd, &e, 2);
        }
        VecCrossFix(&c, &m->m_dir, &b);
        VecNormalize(&c);
        m->m_rot.m[0][1] = c.vx;
        m->m_rot.m[1][1] = c.vy;
        m->m_rot.m[2][1] = c.vz;
        {
          MATRIX r, out;
          int i;
          int sn, cs;

          r.t[2] = 0;
          r.t[1] = 0;
          r.t[0] = 0;
          {
            int a = -m->m_lean;

            if (a > 650) {
              a = 650;
            } else if (a < -650) {
              a = -650;
            }
          }
          i = (-m->m_lean * 3 / 4) & 0xFFF;
          cs = D_800BF3A2[i][0];
          sn = gSinCosTable[i][0];
          RotZ42(&r, sn, cs);
          MulT42(&m->m_rot, &r, &out);
          m->m_rot = out;
        }
      }
    }
    m = BIKEAI(m->m_racePos.m_next);
  } while (KIND42(m->m_entry->m_flags) == 2 && own != m->m_entry);
}

void MotoAiClearPoints(MotoAi *m) {
  int i;

  m->m_velNext = 0;
  m->m_velCount = 0;
  for (i = 0; i < 8; i++) {
    m->m_velHistory[i].vx = 0;
    m->m_velHistory[i].vy = 0;
    m->m_velHistory[i].vz = 0;
  }
}

void MotoAiSetHitVelocity(MotoAi *m, Vector3 *v, int f) {
  Vector3 b, a;

  VecCopyL42(&m->m_velocity, v);
  VecMulTo(&a, &m->m_velocity, m->m_dt);
  VecDivTo(&b, &a, 0x1000);
  VecAddToV(&a, &m->m_lastPos, &b);
  VecCopy42(&m->m_pos, &a);
  m->m_hit = 1;
  if (f) {
    m->m_entry->m_crashAsk = -3;
  } else {
    m->m_hitFrames = 25;
  }
}

/* The model's motion state reset. The two identical branches around the store
 * of 25 (the permuter's) are merged by cross-jumping, but end the scheduler's
 * block there: without them GCC sets 25 and -1 in $v1 before the stores through
 * 0x318's address (19 off). 0x164's address is taken right after the -1, as the
 * original's. */
void MotoAiResetMotion(MotoAi *m) {
  Vector3 *v;

  m->m_groundLevel = 0x1000;
  m->m_groundEvent = 0;
  m->m_groundRate = 0;
  m->m_lastGroundRate = 0;
  m->m_speed = 0;
  VecZero42(&m->m_velocity);
  VecZero42(&m->m_30C);
  VecZero42(&m->m_318);
  if (m) {
    m->m_hitFrames = 25;
  } else {
    m->m_hitFrames = 25;
  }
  m->m_jumpGate = -1;
  v = &m->m_avoidEased;
  m->m_338 = 0;
  m->m_344 = 0;
  m->m_laneOffset = 0;
  m->m_354 = 0;
  m->m_350 = 0;
  m->m_takeoff = 0;
  m->m_justLanded = 0;
  m->m_landFrames = 0;
  m->m_294 = 0;
  m->m_288.vy = 0;
  m->m_launchVy = 0;
  m->m_pitchMove = 0;
  m->m_pitchTurn = 0;
  m->m_jump = 0;
  m->m_slopeAccel = 0;
  m->m_accelNow = 0;
  m->m_airPitch = 0;
  m->m_pitchDrop = 0;
  m->m_driftYaw = 0;
  m->m_428 = 0;
  m->m_36C = 0;
  m->m_easeAirPitch = 0;
  m->m_easeAirYaw = 0;
  gAiPressureMax = 0;
  m->m_targetSpeed = 0;
  m->m_behaviour = 0;
  VecZero42(v);
  m->m_sideOffset = 0;
  m->m_driveFlags = 0;
}

/* Was chunk_43: the model's motion (docs/matching/issue-44-langimg-chunk43.md).
 */

extern "C" {

void CobjetSetRotationXYZ_43(MotoAi *m, SVECTOR *r,
                             Vector3 *v) __asm__("CobjetSetRotationXYZ");

extern int gAiNearMin, gAiNearMax;
extern int gAiPressureMax, gAiFollowCapGap, gAiFollowSlowGap, gAiPressMin,
    gAiPressMax, gAiBreakGap, gAiCloseStopGap, gAiCloseFollowGap;
}

static inline void VecCopyL43(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void ZeroVec43(Vector3 *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

static inline void VecCopy43(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

void MotoAiCrash(MotoAi *m) { m->m_entry->m_crashStart = 1; }

void MotoAiPutBack(MotoAi *m) {
  m->m_sinceCrash = 0;
  MotoAiUpdateMatrix(m);
  m->m_spinTime = 0;
  m->m_spin = 0;
  m->m_forwardSpeed = 0;
  m->m_accel = 0;
  MotoBaseResetDrive(m);
}

void MotoAiBounce(MotoAi *m, Vector3 n) {
  Vector3 h, d, r, t, u;
  int c, e, l;

  VecSetLength(&n, 12);
  h = m->m_velocity;
  d = m->m_velocity;
  VecSetLength(&d, 12);
  c = VecDotShift(&d, &n, 12);
  e = VecDotShift(&h, &n, 12);
  if (c < -4075) {
    Vector3 *pu = &u;
    Vector3 *pt = &t;

    VecNegTo(pu, &h);
    VecDivTo(pt, pu, 3);
  } else if (e > 0) {
    VecCopyL43(&r, &h);
    goto add;
  } else {
    VecCopyL43(&r, &n);
    VecMulFix(&r, e);
    VecSubTo(&t, &h, &r);
  }
  VecCopyL43(&r, &t);
add:
  t = n;
  VecAdd(&r, &t);
  l = VecLength(&r);
  if (m->m_topSpeed < l) {
    l = m->m_topSpeed;
    VecSetLength(&r, 12);
    VecCopyL43(&r, VecMulFix(&r, l));
  }
  m->m_speed = l;
  VecCopy43(&m->m_velocity, &r);
  m->m_spinTime = 300;
  VecCopyL43(&m->m_dir, &m->m_velocity);
  VecSetLength(&m->m_dir, 12);
  m->m_spin = 0;
  MotoAiSetHitVelocity(m, &m->m_velocity, 0);
}

// A matrix copied three words, two, then three at a time, each word its own
// variable (one reused for two words gets other registers)
static inline void MatCopy43(MATRIX *d, MATRIX *s) {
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

void MotoAiCopy(MotoAi *d, MotoAi *s, CModuleMr3 *g) {
  RacePos *cs = &s->m_racePos;
  RacePos *cd = &d->m_racePos;
  int v;

  VecCopyL43(&d->m_pos, &s->m_pos);
  *(SVECTOR *)&d->m_rx = *(SVECTOR *)&s->m_rx; // the angles and their pad
  cd->m_next = cs->m_next;
  cd->m_prev = cs->m_prev;
  cd->m_lastPrev = cs->m_lastPrev;
  cd->m_ahead = cs->m_ahead;
  cd->m_behind = cs->m_behind;
  VecCopyL43(&cd->m_n1, &cs->m_n1);
  cd->m_d1 = cs->m_d1;
  cd->m_s1 = cs->m_s1;
  cd->m_frac = cs->m_frac;
  VecCopyL43(&cd->m_n2, &cs->m_n2);
  cd->m_d2 = cs->m_d2;
  cd->m_s2 = cs->m_s2;
  cd->m_sec1 = cs->m_sec1;
  cd->m_pt1 = cs->m_pt1;
  cd->m_sec2 = cs->m_sec2;
  cd->m_pt2 = cs->m_pt2;
  cd->m_lastDist = cs->m_lastDist;
  cd->m_dist = cs->m_dist;
  cd->m_58 = cs->m_58;
  cd->m_lane = cs->m_lane;
  cd->m_place = cs->m_place;
  cd->m_groupRank = cs->m_groupRank;
  cd->m_placed = cs->m_placed;
  CobjetSetRotationXYZ_43(d, (SVECTOR *)&d->m_rx, &d->m_pos);
  MotoBaseCopyColl(d, s);
  MotoAiReset(d, g);
  MotoAiUpdateMatrix(d);
  MatCopy43(d->m_matp, &d->m_rot);
  v = s->m_moveSpeed;
  d->m_forwardSpeed = d->m_moveSpeed = d->m_speed = v;
  VecCopyL43(&d->m_velocity, &s->m_baseVelocity);
  VecCopyL43(&d->m_288, &d->m_velocity);
  ZeroVec43(&d->m_30C);
  ZeroVec43(&d->m_318);
}

#define KIND43(w) ((int)((w) << 26) >> 27)

extern "C" {
extern short gAcosTable[]; // angles by cosine
}

// r turned about y (the 0x1000 stored through r)
static inline void RotY43(MATRIX *r, int l) {
  int c = gSinCosTable[l & 0xFFF][1];
  int s = gSinCosTable[l & 0xFFF][0];

  r->t[2] = 0;
  r->t[1] = 0;
  r->t[0] = 0;
  r->m[1][1] = 0x1000;
  r->m[1][0] = 0;
  r->m[0][1] = 0;
  r->m[2][1] = 0;
  r->m[1][2] = 0;
  r->m[0][2] = s;
  r->m[2][2] = c;
  r->m[0][0] = c;
  r->m[2][0] = -s;
}

static inline void MulT43(MATRIX *r, MATRIX *a, MATRIX *out) {
  MatMul(r, a, out);
  VecRotateGte((Vector3 *)&a->t, (Vector3 *)&out->t);
  VecAdd((Vector3 *)&out->t, (Vector3 *)&r->t);
}

static inline void TCopy43(MATRIX *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->t[0] = x;
  d->t[1] = y;
  d->t[2] = z;
}

static inline void SetV43(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

// in turned by m into out, plus m's translation: through the inline the stack
// addresses are built before the input's stores (the arguments first), as the
// original
static inline void Xf43(MATRIX *m, Vector3 *in, Vector3 *out) {
  VecRotate(m, in, out);
  VecAdd(out, (Vector3 *)m->t);
}

/* Each bike of the run from this one: its lean from its turn, its drawn matrix
 * and position, its parts' angles, and whether it's slower than its section
 * allows. */
void MotoAiLean(MotoAi *m, Track *c) {
  RaceEntry *own = m->m_entry;

  do {
    if (m->m_onGround) {
      int a = m->m_lean;
      int v;

      if (a <= 0x80) {
        if (a < -0x80) {
          v = -1;
        } else {
          v = 0;
        }
      } else {
        v = 1;
      }
      m->m_steerDir = v;
    } else {
      m->m_steerDir = 0;
    }
    if (gAiDrifts) {
      Vector3 t;
      int a, d;

      m->m_matp = &m->m_driftRot;
      t.vx = m->m_avoidVel.vx + m->m_velocity.vx;
      t.vy = 0;
      t.vz = m->m_avoidVel.vz + m->m_velocity.vz;
      VecNormalize(&t);
      a = gAcosTable[(t.vz + 0x1000) >> 1];
      if (t.vx < 0) {
        a = -a;
      }
      d = a - m->m_yaw;
      m->m_yaw = a;
      if (!m->m_far) {
        int l = m->m_driftYaw;
        int k = 0;

        if (!(m->m_driveFlags & 0x100)) {
          if (d < -0x18) {
            k = -0x2AA;
          } else if (d > 0x18) {
            k = 0x2AA;
          }
          l = (l * 7 + k) / 8;
        } else {
          l = (l << 10) >> 12;
        }
        if (m->m_raceState != 2 && l) {
          MATRIX r, out;

          RotY43(&r, l);
          MulT43(&r, &m->m_rot, &out);
          m->m_driftRot = out;
        } else {
          m->m_driftRot = m->m_rot;
        }
        m->m_driftYaw = l;
        if (m->m_driveFlags & 0x100) {
          m->m_yawOffset = 0;
        } else {
          m->m_yawOffset = l;
        }
        goto done;
      }
    }
    *m->m_matp = m->m_rot;
  done:
    MotoBaseKeepLast(m);
    VecCopyL43(&m->m_baseVelocity, &m->m_velocity);
    {
      int v = m->m_speed;

      m->m_stepped = 1;
      m->m_moveSpeed = v;
      m->m_forwardSpeed = v;
    }
    MotoBaseRevsFromSpeed(m);
    MotoBaseUpdateVelocity(m);
    m->m_rx = -m->m_dir.vy >> 2;
    m->m_ry = m->m_yaw;
    m->m_rz = m->m_lean;
    if (m->m_onGround) {
      m->m_pos.vy = m->m_floorY;
    }
    {
      Vector3 p = m->m_pos;

      if (!m->m_far) {
        p.vy -= m->m_pitchDrop;
      }
      TCopy43(m->m_matp, &p);
      if (m->m_landFrames) {
        MATRIX r = m->m_rot;
        Vector3 q = p;
        Vector3 o, s;

        r.t[2] = 0;
        r.t[1] = 0;
        r.t[0] = 0;
        // Workaround: the original's dead `slti $v0, $v0, 0x9` after the subu
        // is a test whose two arms jump2 cross-jumped; the same multiply in
        // both arms gives it.
        {
          int n = m->m_landFrames;
          int d = 8 - n;

          if (n < 9) {
            d *= 50;
          } else {
            d *= 50;
          }
          SetV43(&s, 0, d, 0);
        }
        Xf43(&r, &s, &o);
        VecAdd(&q, &o);
        TCopy43(m->m_matp, &q);
      }
      {
        SVECTOR a;

        a.vx = (m->m_frontWheelAngle << 12) / 0x6488;
        a.vy = 0;
        a.vz = 0;
        m->m_entry->m_anim.m_chans[24].m_angles = a;
      }
      {
        SVECTOR a;

        a.vx = (m->m_frontWheelAngle << 12) / 0x6488;
        a.vy = 0;
        a.vz = 0;
        m->m_entry->m_anim.m_chans[23].m_angles = a;
      }
      {
        Vector3 a;

        SetV43(&a, 0, 0, m->m_pitchMove);
        VecCopyL43(&m->m_entry->m_anim.m_chans[22].m_offset, &a);
      }
      {
        SVECTOR a;
        int x = m->m_pitchTurn;

        a.vx = x;
        a.vy = 0;
        a.vz = 0;
        do {
          m->m_entry->m_anim.m_chans[21].m_angles = a;
        } while (0);
      }
    }
    m->m_braking = 0;
    {
      // m_lineBase is copied into b before the first test (then its load and
      // m_lineScale's come first, as the original's), and r0 holds it and then
      // the first speed. A workaround: each row's element addressed as bytes,
      // row + (pt
      // << 5), which gives the original's addu operand order (row first) and
      // the registers after it.
      int k;
      int r0, b, v, v2;

      r0 = m->m_lineBase;
      k = m->m_lineScale;
      v = ((u8 *)c->m_lists[m->m_racePos.m_sec1].m_lines[m->m_racePos.m_lane] +
           (m->m_racePos.m_pt1 << 5))[0xE]
          << 11;
      b = r0;
      if (b < v) {
        v = (k * ((v - b) >> 2) >> 10) + b;
      }
      // A workaround: $a0 clobbered while v is live, so global alloc doesn't
      // give v the $a0 of the row's byte it is shifted from (the original's v
      // is in $v1).
      CLOBBER_REG("$4");
      r0 = v;
      if (m->m_raceState == 7) {
        r0 <<= 1;
      }
      {
        v2 = ((u8 *)c->m_lists[m->m_racePos.m_sec2]
                  .m_lines[m->m_racePos.m_lane] +
              (m->m_racePos.m_pt2 << 5))[0xE]
             << 11;
        if (b < v2) {
          v2 = (k * ((v2 - b) >> 2) >> 10) + b;
        }
        if (m->m_raceState == 7) {
          v2 <<= 1;
        }
        if (v2 < r0 && m->m_speed >= r0 - 0x14000) {
          m->m_braking = 1;
        }
      }
    }
    m->m_throttleHeld = m->m_braking == 0;
    m = (MotoAi *)m->m_racePos.m_next->m_bike;
  } while (KIND43(m->m_entry->m_flags) == 2 && own != m->m_entry);
}

// Its acceleration at its speed (m_accelNow): from its setting (the start's,
// the slow one or m_accel0) at a stop down to a third of it at its top speed
void MotoAiAccel(MotoAi *m, int max) {
  int top;

  if (m->m_starting) {
    int d = m->m_racePos.m_dist - m->m_racePos.m_lastDist;

    if (d >= 0 && d < m->m_startDist) {
      m->m_behaviour = 6;
    } else {
      m->m_starting = 0;
    }
  }
  if (m->m_behaviour == 6) {
    top = m->m_startAccel;
  } else if (m->m_driveFlags & 0x202) {
    top = gAiSlowAccel;
  } else {
    top = m->m_accel0;
  }
  if (max / 2 > m->m_speed) {
    int a = top * 4 / 3;

    m->m_accelNow = (-(a << 12) / max * m->m_speed >> 12) + a;
  } else {
    m->m_accelNow = ((-(top * 2) / 3 << 12) / max * m->m_speed >> 12) + top;
  }
  if (gGameCheats & 1) {
    m->m_accelNow /= 3;
  }
}

void MotoAiBehave(MotoAi *m, RaceEntry *b, CModuleMr3 *o, RaceSettings *h,
                  Track *c) {
  RaceEntry *own = m->m_entry;
  MotoAi *lead = ((MotoAi *)c->m_ringFirst->m_bike);

  do {
    if (m->m_racePos.m_place != -1) {
      if (c->m_finalStretch) {
        m->m_behaviour = 4;
        m->m_target = 0;
      } else if (m->m_behaviour == 6) {
        int d = m->m_racePos.m_dist - m->m_racePos.m_lastDist;

        if (d < 0) {
          d += c->m_lapLength;
        }
        if (d >= m->m_startDist) {
          m->m_behaviour = 0;
        }
      } else {
        RaceEntry *nb = m->m_racePos.m_next;

        if (m->m_behaviour == 3) {
          if (TrackGap(c, &m->m_racePos, &m->m_target->m_racePos) < 0) {
            m->m_behaviour = 0;
            m->m_target = 0;
          } else if (!MotoAiAtStop(m, c)) {
            m->m_behaviour = 5;
          }
        } else if (KIND43(nb->m_flags) == 2 &&
                   (m->m_raceState == 3 || m->m_raceState == 7 ||
                    m->m_raceState == 8)) {
          MotoAi *n = (MotoAi *)nb->m_bike;

          if (n->m_group < m->m_group) {
            int d = TrackGap(c, &m->m_racePos, &n->m_racePos);

            if (d < gAiCloseFollowGap && d > 0) {
              m->m_behaviour = 5;
              m->m_target = n;
            }
          }
        }
        if (m->m_behaviour == 5 && MotoAiAtStop(m, c) &&
            TrackGap(c, &m->m_racePos, &m->m_target->m_racePos) <
                gAiCloseFollowGap) {
          m->m_behaviour = 3;
        }
        if (m->m_behaviour != 3 && m->m_behaviour != 6 && m->m_behaviour != 5 &&
            m->m_behaviour != 8) {
          m->m_behaviour = 0;
          m->m_target = 0;
          if (m->m_racePos.m_place < c->m_playerPlace ||
              c->m_playerPlace == -1) {
            if ((c->m_groupBehind + 1 == m->m_group ||
                 (c->m_groupBehind == 0 && m->m_group == 0)) &&
                m->m_racePos.m_groupRank == c->m_groupSize[m->m_group] - 1 &&
                gAiBreakGap <
                    TrackGap(c, &lead->m_racePos,
                             &c->m_groups[m->m_group][0]->m_racePos)) {
              if (m->m_breakTime > 0) {
                m->m_behaviour = 1;
                m->m_target = lead;
                m->m_breakTime -= gTimerFrameMs;
              }
            }
          } else if (m->m_racePos.m_place == c->m_playerPlace + 1) {
            m->m_behaviour = 2;
            m->m_target = lead;
          }
        }
        if (m->m_behaviour == 0 &&
            m->m_racePos.m_groupRank + 1 < c->m_groupSize[m->m_group]) {
          m->m_behaviour = 2;
          m->m_target = BIKEAI(
              ((MotoAi *)c->m_groups[m->m_group][m->m_racePos.m_groupRank + 1])
                  ->m_entry);
        }
        {
          int k = c->m_rivalGroup;

          if (k == m->m_group) {
            int i = m->m_racePos.m_groupRank;
            int j = i + 1;

            if (i == 0 && j < c->m_groupSize[k]) {
              m->m_behaviour = 5;
              m->m_target = BIKEAI(((MotoAi *)c->m_groups[k][j])->m_entry);
            }
          }
        }
      }
    }
    m->m_driveFlags = 0;
    switch (m->m_behaviour) {
    case 8:
      m->m_behaviour = 0;
      m->m_driveFlags |= 8;
      break;
    case 6:
      m->m_driveFlags |= 0x40;
      break;
    case 7:
      m->m_driveFlags |= 0x200;
      break;
    case 4:
      m->m_driveFlags |= 2;
      break;
    case 1:
      m->m_driveFlags |= 1;
      break;
    case 2: {
      int d = TrackGap(c, &m->m_racePos, &m->m_target->m_racePos);

      if (gAiFollowSlowGap < d) {
        m->m_driveFlags |= 2;
      } else if (KIND43(m->m_target->m_entry->m_flags) == 1) {
        m->m_driveFlags = 2;
      } else if (gAiFollowCapGap < d) {
        m->m_driveFlags |= 4;
      } else {
        m->m_driveFlags |= 1;
      }
      break;
    }
    case 5: {
      int d = TrackGap(c, &m->m_racePos, &m->m_target->m_racePos);

      if (d <= gAiCloseFollowGap) {
        if (gAiCloseStopGap < d) {
          m->m_driveFlags |= 0x14;
        } else {
          m->m_driveFlags |= 0x18;
        }
        break;
      }
    }
    case 3:
      m->m_driveFlags |= 0x12;
      break;
    }
    gAiPressureMax = 0;
    m->m_pressure = 0;
    if (c->m_playerPlace != -1) {
      int k = m->m_racePos.m_place - c->m_playerPlace;

      if (m->m_racePos.m_place < c->m_playerPlace) {
        k = c->m_playerPlace - m->m_racePos.m_place;
      }
      if (k == 1) {
        int d = TrackGap(c, &lead->m_racePos, &m->m_racePos);

        if (gAiPressMin < d && d < gAiPressMax && m->m_pressTime > 0) {
          int lim;

          m->m_pressTime -= gTimerFrameMs;
          if (d > 0) {
            lim = gAiPressMax;
          } else {
            lim = gAiPressMin;
          }
          m->m_pressure = (lim - d) / (lim >> 12);
        }
        if (m->m_pressure > gAiPressureMax) {
          gAiPressureMax = m->m_pressure;
        }
      }
    }
    if (gAiPressureMax) {
      m->m_behaviour = 7;
      m->m_target = lead;
      m->m_driveFlags |= 0x200;
    }
    m->m_surface = 0;
    if (m->m_bodyColl->m_face) {
      m->m_surface = m->m_bodyColl->m_face->m_surface;
    }
    if (h->m_discipline == 3) {
      u32 k = m->m_surface;

      if (k && k != 4 && k != 6 && k != 7) {
        m->m_driveFlags |= 0x401;
      }
    } else if (h->m_discipline == 1) {
      u32 k = m->m_surface;

      if (k && k != 6 && k != 7) {
        m->m_driveFlags |= 1;
      }
    } else if (h->m_discipline == 2) {
      u32 k = m->m_surface;

      if (k >= 2 && k != 6 && k != 7 && k != 4) {
        m->m_driveFlags |= 1;
      } else if (k == 4) {
        m->m_driveFlags |= 0x180;
      }
    }
    m = (MotoAi *)m->m_racePos.m_next->m_bike;
  } while (KIND43(m->m_entry->m_flags) == 2 && own != m->m_entry);
}

// The first test inverted (its done = 1 placed last, as the original's), done =
// 1 before k = 0 (not cross-jumped with it), the bit tests as == 0 (not xori;
// bit 0 tested as the while's entry, not in the if), and own on the left of the
// loop's test.
void MotoAiPickLane(MotoAi *m, Track *c) {
  RaceEntry *own = m->m_entry;

  do {
    int d;

    d = m->m_playerGap = TrackGap(
        c, &m->m_racePos, &((MotoAi *)c->m_ringFirst->m_bike)->m_racePos);
    m->m_far = (gAiNearMax < d) | (d < gAiNearMin);
    m->m_dt = (gTimerFrameMs << 12) / 1000;
    m->m_frameMs = gTimerFrameMs;
    if (!m->m_far) {
      int k = m->m_racePos.m_lane;
      MotoAi *n = (MotoAi *)m->m_racePos.m_next->m_bike;
      int done = 0;

      if ((u32)(m->m_raceState - 1) >= 2) {
        if (m->m_behaviour == 2 || m->m_behaviour == 5) {
          if (m->m_target == n) {
            k = n->m_racePos.m_lane;
            done = 1;
          }
        } else if ((u32)m->m_behaviour < 2) {
          TrackLine **rows = c->m_lists[m->m_racePos.m_sec1].m_lines;

          if (abs((rows[k][m->m_racePos.m_pt1].m_offset -
                   rows[0][m->m_racePos.m_pt1].m_offset)
                  << 9) < 0x1000) {
            done = 1;
            k = 0;
          }
        }
      } else {
        done = 1;
      }
      if (!done) {
        int j = n->m_racePos.m_lane;
        // Workarounds for the next model's mask: the row's index pinned to $v1,
        // and the lane kept live past its scaling, so local alloc doesn't tie
        // the two (the original's lane in $a2, the table and the scaled lane in
        // $a0).
        register int p asm("$3") = n->m_racePos.m_pt1;
        int bits = c->m_lists[n->m_racePos.m_sec1].m_lines[j][p].m_flags;
        KEEP_LIVE(j);
        bits &= 0x3F;

        if (((bits >> k) & 1) == 0 && bits) {
          k = 0;
          while (((bits >> k) & 1) == 0) {
            k++;
          }
        }
      }
    }
    m = (MotoAi *)m->m_racePos.m_next->m_bike;
  } while ((int)(m->m_entry->m_flags << 26) >> 27 == 2 && own != m->m_entry);
}

extern "C" {
void VecFromAngle(void *e, Vector3 *out, int shift);
// VecAddTo as a void function (D88): declared returning its pointer, the call
// sets $v0, which keeps x, w's first copy's pointer out of $v0 in local alloc
// (the original's $v0)
void VecAddTo43(Vector3 *d, Vector3 *a, Vector3 *b) asm("VecAddTo");
}

// Matched in group D88 from D80c's 52 aligned; the shapes each pass found are
// in docs/matching (issue-44-langimg-chunk43.md, groups D14 to D88).

// A product and its translation's rotation, as an inline: the matrices'
// addresses passed in are substituted at each use, so each call gets them fresh
// (the original's), not one pseudo per address that CSE merges and loop.c
// hoists
static inline void MulR43(MATRIX *r, MATRIX *a, MATRIX *out) {
  MatMul(r, a, out);
  VecRotateGte((Vector3 *)&a->t, (Vector3 *)&out->t);
}
// w turned by f and moved by ft (D80b): x passed bare, so both calls get &x
// fresh, as the original's, while the caller's px for the next two calls is
// hoisted (the original's 0xFC)
static inline void XfT43(MATRIX *f, Vector3 *w, Vector3 *x, Vector3 *ft) {
  VecRotate(f, w, x);
  VecAdd(x, ft);
}
// qt plus r's translation, r's taken inside: the original's fresh r.t (D80b)
static inline void AddT43(Vector3 *qt, MATRIX *r) {
  VecAdd(qt, (Vector3 *)r->t);
}
// A matrix's translation through an accessor (D80b): written q.t in the caller,
// GCC first puts &q in a pseudo, and CSE then replaces every later sp+0x58 (the
// second product's &q, x's) with it, which loop.c hoists; the accessor's result
// is the translation's address alone
static inline Vector3 *MatT43(MATRIX *m) { return (Vector3 *)m->t; }
// A rotation through a one-call inline (D80b, D80c): its matrix's address is
// substituted, so each call gets it fresh, as the original's, and loop.c hoists
// only the original's six addresses
static inline void TRot43(MATRIX *r, SVECTOR *e) { MatRotationSV_44(r, e); }

/* Each bike of the run from this one: the floor under it and its wheels, its
 * state on the ground, its height from the race's height map, a hit wall's
 * push, and its wheels' points from its turned matrix. */
void MotoAiGround(MotoAi *m, CollSurface *g, CModuleMr3 *o) {
  RaceEntry *own = m->m_entry;

  do {
    Vector3 v;
    // The floor's and the first wheel's cell copy, one variable for both
    // (D80c): the copy is then kept apart from the cell in both blocks, as the
    // original's (c in $s2)
    CollFace *c;

    {
      CollFace *cell = 0;
      int k;

      v = m->m_pos;
      k = CollSurfaceFindFace(g, &v, (int)m->m_bodyColl->m_face, 0);
      if (k != -1) {
        cell = &g->m_faces[k];
      }
      c = cell;
      if (!c) {
        Vector3 *n = &m->m_floorUp;

        m->m_floorY = 0;
        m->m_floorUp.vx = 0;
        n->vy = 0x1000;
        n->vz = 0;
      } else {
        CollPos *st;
        int y = CollFaceHeight(c, &v, &m->m_floorUp);

        v.vy = y;
        m->m_floorY = y;
        st = m->m_bodyColl;
        st->m_lastFace = (int)st->m_face;
        st->m_face = (CollFace *)c;
        VecCopyL43(&st->m_pos, &v);
        VecShr(&m->m_floorUp, 14);
      }
    }
    if (m->m_raceState == 3 || m->m_raceState == 7 || m->m_raceState == 8) {
      m->m_onGround = 3;
    } else if (!m->m_jump) {
      int was = m->m_onGround;

      // vy on the left: the original loads it first
      if (!(m->m_pos.vy > m->m_floorY) || ((m->m_driveFlags & 0x80) && was)) {
        m->m_onGround = 3;
      } else {
        m->m_onGround = 0;
      }
      m->m_takeoff = 0;
      m->m_justLanded = 0;
      if (was) {
        if (!m->m_onGround) {
          m->m_takeoff = 1;
        }
      } else if (m->m_onGround) {
        m->m_justLanded = 1;
        m->m_landFrames = 16;
        VecCopyL43(&m->m_landDir, &m->m_dir);
        m->m_294 = 0;
        m->m_288.vy = 0;
        m->m_groundEvent = 1;
      }
    } else if (!(m->m_floorY < m->m_pos.vy)) {
      m->m_pos.vy = m->m_floorY;
      m->m_294 = 1;
    }
    if (m->m_jump == -2) {
      m->m_jump = 0;
    }
    if (m->m_onGround) {
      TrackBumps *h;
      u8 *p;
      int d;
      int kind;

      if (m->m_36C) {
        m->m_36C = 0;
      }
      // The cell's kind read into a variable first (D80c): the original's lb,
      // before the height map's pointer
      kind = m->m_bodyColl->m_face->m_surface;
      h = o->m_bumps;
      p = h->m_maps[h->m_bySurface[kind & 7] & 7];
      // pos set before the branch (D88): CSE folds vx's read into 0x64($s1),
      // but vz's stays through pos (in another block, combine can't fold it),
      // the original's $s2, set in the bnez's slot
      Vector3 *pos = &m->m_pos;
      if (!p) {
        d = 0;
      } else {
        do {
          // x first, then z + x: the sum takes z's register, as the original's
          // (D88)
          int x = (pos->vx >> 9) & 0x3F;
          int z = (pos->vz >> 3) & 0xFC0;

          d = (p[z + x] - 0x80) << 2;
        } while (0);
      }
      m->m_pos.vy += d;
    }
    if (m->m_bodyColl) {
      Vector3 n, p;
      int k;

      VecCopyL43(&p, &m->m_pos);
      k = CollPosMove(m->m_bodyColl, &p);
      if (k >= 0) {
        VecFromAngle((u8 *)m->m_bodyColl->m_face + (k * 4 + 0x1C), &n, 0x1A);
      }
      if (k != -1) {
        VtEntry *e = &((VtEntry *)m->m_vtable)[2];

        ((void (*)(void *, Vector3, int))e->m_func)((u8 *)m + e->m_delta, n,
                                                    0x666);
        m->m_jump = 0;
      }
    }
    {
      MATRIX f;
      // The first wheel's cell, set at the turn's end (D80c, D88): live across
      // x, w's block, it ranks under the copy and the wheel's other pseudos and
      // takes the original's $s3, which moves w, v, g, the 1 and 0x1000 to the
      // original's $s4-$fp
      CollFace *cell;
      {
        int a = m->m_groundEvent;
        int prev = m->m_groundLevel;

        if (a) {
          if (a == 1) {
            m->m_groundLevel = 0x1000;
          } else if (a == 2) {
            m->m_groundLevel = 0;
          }
        }
        m->m_lastGroundRate = m->m_groundRate;
        m->m_groundRate = ((m->m_groundLevel - prev) << 12) / m->m_dt;
      }
      {
        // The model's matrix from its three angles (0x29C about y, then 0x298
        // about x, 0x2A0 about z), written in place: its locals then take the
        // original's slots from 0x58
        {
          MATRIX q, r;
          SVECTOR e1;
          MATRIX t;
          SVECTOR e2;
          MATRIX s;
          SVECTOR e3;

          // Each angle read before its vector's stores (D88): sched1 then has
          // it, and the rotation's &r, ahead of the m_groundEvent block's and
          // the zeros' stores (the original's)
          {
            int y = m->m_yaw;

            e1.vx = 0;
            e1.vy = y;
            e1.vz = 0;
          }
          TRot43(&r, &e1);
          // t[2] stored first, as the original's (D88)
          r.t[0] = r.t[1] = r.t[2] = 0;
          {
            int x = m->m_pitch;

            e2.vx = x;
          }
          e2.vy = 0;
          e2.vz = 0;
          TRot43(&t, &e2);
          t.t[0] = t.t[1] = t.t[2] = 0;
          MulR43(&r, &t, &q);
          AddT43(MatT43(&q), &r);
          {
            int z = m->m_lean;

            e3.vx = 0;
            e3.vy = 0;
            e3.vz = -z;
          }
          TRot43(&s, &e3);
          s.t[0] = s.t[1] = s.t[2] = 0;
          MulR43(&q, &s, &f);
          // f.t through the accessor at both of its VecAdds, no variable
          // (D80c): loop.c hoists and matches the two (the original's 0x3C
          // spilled at 0xF8, its pseudo made after q.t's, so its slot is after
          // q.t's 0xF4), and the VecRotateGte's f.t before them stays fresh The
          // first wheel's cell = 0 here, kept there by an empty asm (D88):
          // sched1 would sink it past x, w's last use of &m_64 ($s2), and the
          // cell would take $s2; the original's is in VecAdd's delay slot, in
          // $s3
          cell = 0;
          VecAdd(MatT43(&f), MatT43(&q));
          DELAY_SLOT_BARRIER();
        }
        {
          Vector3 x, w;
          Vector3 *px;
          Vector3 *pw = &w;

          // w.vz through pw, as the original's `sw $t1, 0x8($s4)` (D78, D80b)
          w.vx = 0;
          w.vy = 0;
          pw->vz = 0xCF5;
          XfT43(&f, &w, &x, MatT43(&f));
          px = &x;
          VecSubTo(&w, &m->m_pos, px);
          // Both copies load x, y, z before their stores (D88), the original's
          VecCopyL43(&m->m_rearPt, &w);
          VecAddTo43(&w, &m->m_pos, px);
          VecCopyL43(&m->m_frontPt, &w);
          // The wheels' floors in x, w's block, the second wheel's nested in
          // the first's, n before v: their locals then take the original's
          // slots (0x78-0xB4)
          {
            Vector3 n, v;
            int k;

            v = m->m_rearPt;
            k = CollSurfaceFindFace(g, &v, (int)m->m_frontColl->m_face, 0);
            if (k != -1) {
              cell = &g->m_faces[k];
            }
            c = cell;
            // The copy kept (D88): CSE would replace c with cell, and the
            // original keeps both ($s3, $s2)
            OPAQUE(c);
            if (!c) {
              // n.vy through a pointer: the original's hoisted &n
              Vector3 *pn = &n;

              n.vx = 0;
              pn->vy = 0x1000;
              n.vz = 0;
              m->m_rearFloorY = 0;
            } else {
              CollPos *st;
              int y = CollFaceHeight(c, &v, &n);

              v.vy = y;
              m->m_rearFloorY = y;
              st = m->m_frontColl;
              st->m_lastFace = (int)st->m_face;
              st->m_face = (CollFace *)c;
              VecCopyL43(&st->m_pos, &v);
            }

            {
              CollFace *cell = 0;
              CollFace *c;
              Vector3 n, v;
              int k;

              v = m->m_frontPt;
              k = CollSurfaceFindFace(g, &v, (int)m->m_rearColl->m_face, 0);
              if (k != -1) {
                cell = &g->m_faces[k];
              }
              c = cell;
              if (!c) {
                Vector3 *pn = &n;

                n.vx = 0;
                pn->vy = 0x1000;
                n.vz = 0;
                m->m_frontFloorY = 0;
              } else {
                CollPos *st;
                int y = CollFaceHeight(c, &v, &n);

                v.vy = y;
                m->m_frontFloorY = y;
                st = m->m_rearColl;
                st->m_lastFace = (int)st->m_face;
                st->m_face = (CollFace *)c;
                VecCopyL43(&st->m_pos, &v);
              }
            }
          }
        }
      }
    }
    m = (MotoAi *)m->m_racePos.m_next->m_bike;
  } while (KIND43(m->m_entry->m_flags) == 2 && own != m->m_entry);
}

int MotoAiAtStop(MotoAi *m, Track *t) {
  return t->m_lists[m->m_racePos.m_sec1]
             .m_lines[m->m_racePos.m_lane][m->m_racePos.m_pt1]
             .m_flags != 0;
}

/* Was chunk_44's head (docs/matching/issue-45-langimg-chunk44.md). */

extern "C" {}

// The getter's call through Get44 sets its argument before the sum and the
// halving, as the original; called directly, the move comes out last before the
// jal.
static inline int Get44(MotoAi *b, int v, int *w) {
  *w = MotoBaseGetBarAngle(b);
  return v;
}

/* The lean pass over the ring of the AI's bikes from b: each one's wheels
 * turned by its speed (m_frontWheelRate, m_frontWheelAngle by m_dt), its
 * model's channel's z angle from m_barAngle (a quarter of the turn eased in,
 * MotoBaseGetSteerAngle to MotoBaseSetBarAngle), and its three lean targets
 * eased in a quarter of the way (set at once when m_justLanded is). */
void MotoAiWheels(MotoAi *b) {
  RaceEntry *first = b->m_entry;

  do {
    if (!b->m_far) {
      int r = (b->m_speed << 12) / 1638;
      int s5, s4, s3;

      b->m_frontWheelRate = r;
      b->m_frontWheelAngle += r * b->m_dt / 4096;
      if (b->m_onGround) {
        int d = b->m_dir.vy - b->m_lastDir.vy;
        int st;

        s5 = -(d * 600) >> 12;
        if (s5 < -50) {
          s5 = -50;
        } else if (s5 > 40) {
          s5 = 40;
        }
        s4 = (d << 12) >> 12;
        if (s4 < -227) {
          s4 = -227;
        } else if (s4 > 341) {
          s4 = 341;
        }
        s3 = (d * 2000) >> 12;
        if (s3 < -1000) {
          s3 = -1000;
        } else if (s3 > 800) {
          s3 = 800;
        }
        st = b->m_raceState;
        if (st != 3 && st != 7 && st != 8) {
          // A workaround: the turn pinned to the original's $a0, its product
          // built in a pseudo (pinned, it is built in $a0 throughout).
          register int a asm("$4");
          int p;
          int v;
          int w;
          SVECTOR t;
          SVECTOR *pt;

          if (st == 2) {
            p = b->m_lean * 80;
          } else {
            p = b->m_lean * 40;
          }
          a = p;
          if (b->m_targetSpeed - b->m_speed < 0) {
            a = -a;
          }
          {
            // A workaround: the quarter of a copy behind OPAQUE, rounded by
            // hand. a / 4 of the pinned turn drops the original's copy into
            // $v0, and a2 / 4 puts the copy in $v1.
            int a2 = a;

            OPAQUE(a2);
            v = a2 >= 0 ? a2 >> 2 : (a2 + 3) >> 2;
          }
          {
            // A workaround: the negation pinned to $a0 and the clamp to $v1,
            // copied into v in the next test's delay slot (as pseudos both
            // prefer $v1/$a1).
            register int n asm("$4") = -v;
            register int c asm("$3") = n < -0x1000  ? -0x1000
                                       : n > 0x1000 ? 0x1000
                                                    : n;
            v = c;
          }
          if (st == 2) {
            int f = 0x1000 - b->m_speed / 30;

            if (f < 0) {
              f = 0;
            }
            v = v * f / 4096;
          }
          v = Get44(b, (MotoBaseGetSteerAngle(b) + v * 0xB33 / 4096) / 2, &w);
          MotoBaseSetBarAngle(b, (v + w) / 2);
          MotoBaseSetSteerAngle(b, v);
          {
            // A workaround: the clamp and the quotient pinned to $v1, the shift
            // left a pseudo. Local alloc gives the quotient a register free one
            // insn either side of its life, which the pinned clamp's last use
            // and the next load's $v1 aren't.
            register int c asm("$3") = w < -0xB33  ? -0xB33
                                       : w > 0xB33 ? 0xB33
                                                   : w;
            pt = &t;
            t.vx = 0;
            pt->vy = 0;
            {
              int q = c << 12;
              register int z asm("$3") = q / 25736;
              pt->vz = z;
            }
          }
          do {
            b->m_entry->m_anim.m_chans[1].m_angles = t;
          } while (0);
        }
      } else {
        s5 = 40;
        s4 = -227;
        s3 = -1000;
      }
      if (b->m_justLanded) {
        b->m_pitchMove = s5;
        b->m_pitchTurn = s4;
        b->m_pitchDrop = s3;
      } else {
        b->m_pitchMove = (b->m_pitchMove * 3 + s5) / 4;
        b->m_pitchTurn = (b->m_pitchTurn * 3 + s4) / 4;
        b->m_pitchDrop = (b->m_pitchDrop * 3 + s3) / 4;
      }
    }
    b = ((MotoAi *)b->m_racePos.m_next->m_bike);
  } while (((b->m_entry->m_flags << 26) >> 27) == 2 && first != b->m_entry);
}

void MatRotationSV_44(MATRIX *m, SVECTOR *v) {
  MatRotation(m, v->vx, v->vy, v->vz);
}

/* The file's data (0x800C7684): the class's vtable. */
extern "C" {
// clang-format off
VtEntry gMotoAiVtable_def[3] __asm__("gMotoAiVtable") = {VT_NONE, VT_FUNC(MotoAiDelete), VT_FUNC(MotoAiBounce)};
// clang-format on
}
