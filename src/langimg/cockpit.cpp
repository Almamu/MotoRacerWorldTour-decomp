#include "langimg/cockpit.h"
#include "common.h"
#include "langimg/anim.h"
#include "langimg/bike.h"
#include "langimg/camera.h"
#include "langimg/envmap.h"
#include "langimg/faceanim.h"
#include "langimg/loading.h"
#include "langimg/racepanel.h"
#include "langimg/sfx.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "mulshift.h"
#include <libgte.h>
#include <string.h>

/* The cockpit view (cockpit.h; docs/matching/issue-18-langimg-chunk17.md). */

/* The overheat light's frames (cockpit.h), the file's data (0x800C4D78) */
int gCockpitBlink = 0;

// A racer's bike, the cockpit's
static inline CobjetMotoHumain *CockpitBike(RaceEntry *e) {
  return (CobjetMotoHumain *)e->m_bike;
}

void Cockpit::Reset(RaceEntry *r) {
  if (m_on) {
    m_model.m_draw = gAnimDrawByKind[m_model.m_model->m_kind];
    ResetPose(r);
    m_mats[0].Identity();
    m_mats[1].Identity();
    m_mats[2].Identity();
  }
}

void Cockpit::Update(RaceEntry *r) {
  int i = 0;

  if (m_on) {
    s8 *str = (s8 *)gRacePanel->m_speed;
    CobjetMotoHumain *b = CockpitBike(r);
    int k;
    RaceEntry *me;
    CobjetMotoHumain *m;
    int kind, c, beep;

    k = strlen((char *)str);
    for (; i < SPEED_DIGITS; i++) {
      k--;
      m_digits[i].SetFrame(k >= 0 ? str[k] - '0' : 0);
    }
    m_units->SetFrame(gGameState.m_settings.m_speedUnits == 0);
    me = RaceGetEntry(gRace->m_race, gRace->m_playerEntry[0]);
    m = CockpitBike(me);
    m_heatGauge->SetFrame(m->m_heat * HEAT_STEPS / 4097);
    c = (gCockpitBlink + 1) & 7;
    gCockpitBlink = c;
    k = m->m_overheated && !(c < 3);
    beep = 0;
    if (m->m_overheated) {
      beep = c == 0;
    }
    if (beep) {
      SfxPlay(0x44, 0x7F);
    }
    m_overheatLight->SetFrame(k);
    {
      Quaternion q, q2;

      m_barAngle = (m_barAngle + b->BarTurn()) >> 1;
      q.FromAxis(&m_barAxis, m_barAngle);
      q.ToMatrix(&m_mats[0]);
      q2.FromAxis(&m_revAxis, (b->m_revsShown * m_revGain) << 4 >> 16);
      q2.ToMatrix(&m_mats[1]);
    }
    kind = CockpitBike(me)->m_gearShown;
    if (b->m_braking) {
      PoseTo(&m_poses[POSE_BRAKE]);
      m_shiftSteps = 0;
    } else if (!m_shiftSteps) {
      if (kind != m_gear) {
        m_gear = kind;
        if (kind) {
          m_shiftSteps = SHIFT_STEPS;
        }
      } else {
        if (b->m_throttleHeld) {
          PoseTo(&m_poses[POSE_THROTTLE]);
        } else {
          PoseTo(&m_poses[POSE_IDLE]);
        }
      }
    }
    m_blendT += 40000 / gTimer.m_frameMs;
    if (m_blendT > 0x1000) {
      m_blendT = 0x1000;
    }
    switch (m_shiftSteps) {
    case 1:
    case 3:
      PoseTo(&m_poses[POSE_SHIFT]);
      break;
    case 2:
      PoseTo(&m_poses[POSE_SHIFT_MID]);
      break;
    }
    if (m_blendT == 0x1000) {
      m_model.SetPose(m_to);
    } else {
      m_blend.Blend(m_blendT, m_from, m_to);
      m_model.SetPose(&m_blend);
    }
  }
}

void CockpitAngles(SVECTOR *a, SVECTOR *out, short *pitch) {
  int t;

  a->vx >>= 1;
  a->vz >>= 1;
  if (a->vz > 400) {
    a->vz = 400;
  }
  if (a->vz < -400) {
    a->vz = -400;
  }
  out->vx = a->vx;
  out->vy = a->vy;
  out->vz = a->vz = -a->vz;
  a->vz = a->vz * 7 / 8;
  t = *pitch;
  t = (t * 2 + a->vx) / 3;
  *pitch = a->vx = t;
}

// A matrix turned about x by ang, times the transpose of r1, into out
static inline void CockpitTurn(int ang, Matrix *r1, Matrix *m2, Matrix *out) {
  SVECTOR s;
  Matrix m3;

  s.vy = 0;
  s.vz = 0;
  s.vx = ang;
  m2->Rotation(&s);
  m2->t[0] = m2->t[1] = m2->t[2] = 0;
  m3.Inverse(r1);
  m2->Mul(&m3, out);
  ((Vector3 *)m3.t)->RotateGte((Vector3 *)out->t);
}

// The camera's offset turned by a matrix, moved by t and added to its position
static inline void CockpitOffset(Cockpit *v, Matrix *out, Vector3 *t,
                                 Vector3 *pos) {
  Vector3 res, w;

  w.vx = 0;
  w.vy = v->m_eyeY;
  w.vz = v->m_eyeZ;
  out->Rotate(&w, &res);
  res += *t;
  *pos += res;
}

void Cockpit::PlaceCamera(RaceEntry *r, Camera *c) {
  if (m_on) {
    CobjetMotoHumain *b = CockpitBike(r);
    SVECTOR a;
    Matrix r1, out;

    a = b->m_angles;
    CockpitAngles(&a, &m_angles, &b->m_cockpitPitch);
    r1.RotationYXZ(&a);
    {
      Matrix m2;

      CockpitTurn(m_pitch, &r1, &m2, &out);
      *(out.Trans()) += *(m2.Trans());
    }
    c->m_matrix = out;
    c->m_matrix.t[0] = c->m_matrix.t[1] = c->m_matrix.t[2] = 0;
    c->m_pos.Set(b->m_pos);
    out.RotationYXZ(&m_angles);
    out.t[0] = out.t[1] = out.t[2] = 0;
    CockpitOffset(this, &out, out.Trans(), &c->m_pos);
  }
}

/* The rider drawn: its three matrices set, its matrix from the bike's
 * turned by the view's angles, seen from e, its colour by the race, and
 * drawn by the kind's pointer to member at half size. */
void Cockpit::Draw(RaceEntry *r, Camera *e) {
  if (m_on) {
    Anim *a = &m_model;
    Matrix out, r1;
    Vector3 p;
    Matrix m6;
    Vector3 d;
    Matrix id;

    *m_model.m_chans[CHAN_BAR].m_mat = m_mats[0];
    *m_model.m_chans[CHAN_REVS].m_mat = m_mats[1];
    *m_model.m_chans[7].m_mat = m_mats[2];
    {
      u16 k = r->m_grid;

      a->m_clutAdd = k & 7;
    }
    r1 = *CockpitBike(r)->m_matp;
    r1.RotationYXZ(&m_angles);
    {
      Matrix *po = &out;

      {
        Matrix *sm = CockpitBike(r)->m_matp;
        long x = sm->t[0], y = sm->t[1], z = sm->t[2];

        p.vx = x;
        p.vy = y;
        p.vz = z;
        r1.t[0] = x;
        r1.t[1] = y;
        r1.t[2] = z;
      }
      m6 = e->m_view;
      m6.Mul(&r1, po);
      // chunk_38's VecDiff, the same code in CModuleMr3::BikeDraw
      {
        Vector3 *mt = (Vector3 *)r1.t, *et = (Vector3 *)m6.t;
        long ax = mt->vx, ay = mt->vy, az = mt->vz;
        long bx = et->vx, by = et->vy, bz = et->vz;
        ax -= bx;
        ay -= by;
        az -= bz;
        d.vx = ax;
        d.vy = ay;
        d.vz = az;
      }
      d.RotateGte((Vector3 *)po->t);
      // The scaling a row at a time through one int per column, each shifted in
      // place: the original's one register per column ($a2, $a3, $v1; group
      // D76)
      int c0, c1, c2;
      c0 = po->m[0][0];
      c1 = po->m[0][1];
      c2 = po->m[0][2];
      c0 <<= 2;
      c1 <<= 2;
      c2 <<= 2;
      po->m[0][0] = c0;
      po->m[0][1] = c1;
      po->m[0][2] = c2;
      c0 = po->m[1][0];
      c1 = po->m[1][1];
      c2 = po->m[1][2];
      c0 <<= 2;
      c1 <<= 2;
      c2 <<= 2;
      po->m[1][0] = c0;
      po->m[1][1] = c1;
      po->m[1][2] = c2;
      c0 = po->m[2][0];
      c1 = po->m[2][1];
      c2 = po->m[2][2];
      c0 <<= 2;
      c1 <<= 2;
      c2 <<= 2;
      po->m[2][0] = c0;
      po->m[2][1] = c1;
      po->m[2][2] = c2;
    }
    ((Vector3 *)out.t)->MulFix(0x4000);
    id.Identity();
    a->PoseMatrices(&id);
    // The model's colour by the ground, stored in each arm (jump2 merges the
    // stores at the join, ahead of the table's address)
    if ((unsigned int)(gRace->m_race->m_trackKind - Race::TRACK_SPEED) < 2) {
      int k = (CockpitBike(r))->RearSurface() & 7;

      switch (k) {
      case 7:
        m_model.m_color = 0x6A797E;
        break;
      case 6:
        m_model.m_color = 0x346A7C;
        break;
      default:
        goto grey;
      }
    } else {
    grey:
      m_model.m_color = 0x808080;
    }
    gAnimDrawByKind[1] = &Anim::DrawKind1Lit;
    // The animation again, not a: the copy the original makes in $s0
    Anim *an = &m_model;
    m_model.m_draw = gAnimDrawByKind[an->m_model->m_kind];
    EnvMap *sp = &gEnvMap;
    // Through the plain symbol, as a struct's field: a field (not a scalar)
    // can't be moved above the pointer to member's stores, and a symbol other
    // than the sprite's alias keeps its own lui $at (through the alias it is a
    // %lo off the sprite's address)
    gEnvMap.m_index = 0x9E;
    gEnvMap.m_texture = (VrmTexture *)gVrmTable[158];
    sp->m_model = &r1;
    EnvMapSetMatrix(sp);
    m_model.m_model->m_viewScale >>= 2;
    m_model.m_model->m_shift += 2;
    {
      Matrix *pq = &out;

      (an->*an->m_draw)(pq);
    }
    m_model.m_model->m_viewScale <<= 2;
    m_model.m_model->m_shift -= 2;
  }
}

/* What the view looks at, from its bike's state. */
void Cockpit::ResetPose(RaceEntry *r) {
  if (m_on) {
    CobjetMotoHumain *b = CockpitBike(r);
    int one;

    m_barAngle = b->BarTurn();
    one = 0x1000;
    m_blendT = one;
    m_shiftSteps = 0;
    m_gear = CockpitBike(r)->m_gearShown;
    if (b->m_braking) {
      m_to = &m_poses[POSE_BRAKE];
    } else {
      int z = !b->m_throttleHeld;

      m_to = z ? &m_poses[POSE_IDLE] : &m_poses[POSE_THROTTLE];
      m_blendT = one;
    }
  }
}

void Cockpit::PoseTo(Pose *t) {
  if (m_blendT == 0x1000) {
    if (m_to != t) {
      m_from = m_to;
      m_to = t;
      m_blendT = 0;
    }
    if (m_shiftSteps) {
      m_shiftSteps--;
    }
  }
}

// The bodies of the inlines called above: their copies end the file
#include "langimg/race.h"
#include "langimg/vecmath_late.h"
