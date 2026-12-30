#include "common.h"

/* A file of the race module's (docs/source_files.md): from
 * CModuleMr3::SetPlayerEntry (the old chunk_29's tail) to
 * CModuleMr3::CameraUpdate. Its data is 0x800C6518-0x800C66EC. */
#include "langimg/bike.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/cockpit.h"
#include "langimg/collision.h"
#include "langimg/controls.h"
#include "langimg/display.h"
#include "langimg/ease.h"
#include "langimg/font.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/loading.h"
#include "langimg/mr3.h"
#include "langimg/screen.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/trackcam.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <libgte.h>
#include <stdlib.h>

/* The game's code built with GCC 2.91.66: the race's cameras
 * (docs/matching/issue-31-langimg-chunk30.md). */

// What the code from CModuleMr3::SetPlayerEntry to CModuleMr3::CameraRearView
// (the old chunk_29's tail) declares

/* Classes on Cobjet and CName, their globals
 * (docs/matching/issue-30-langimg-chunk29.md) */

extern "C" {
extern int *gCameraViewDistances;
extern int *gCamViewHeights;
// collision.h's CameraKeepClear's self (never read)
extern int gCamCollider;
// A scale's four weights for each of its kinds, and its sizes
}

static inline s8 *PlayerEntries(CModuleMr3 *g) { return g->m_playerEntry; }

int CModuleMr3::SetPlayerEntry(int i, int k) {
  Display *r = gDisplayTable.GetDisplay(m_display);
  s8 *pk = PlayerEntries(this) + i;
  RaceEntry *b;

  if (*pk != (s8)-1) {
    b = &m_race->m_entries[*pk];
    b->m_index = -1;
    b->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
  }
  *pk = k;
  m_lastPlace[i] = -1;
  if (k >= 0) {
    Screen *e;

    b = &m_race->m_entries[k];
    e = r->m_screens.Get(m_viewScreen[i]);
    if (e && e->m_used) {
      b->m_index = i;
      b->m_align = e->m_align;
    } else {
      b->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
    }
  } else {
    b = 0;
  }
  if (b) {
    if (b->m_topSpeed != -1) {
      m_race->m_topSpeedTime[i] = 0;
    } else {
      m_race->m_topSpeedTime[i] = b->m_topSpeed;
    }
    m_race->m_topSpeedShown[i] = -1;
    if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
      char buf[2];

      buf[0] = k + '1';
      buf[1] = 0;
      Message(buf, 3000, i, 4, 0xFFFF, 4);
    }
  }
  return 1;
}

void CModuleMr3::CamerasReset() {
  int i;

  for (i = 1; i >= 0; i--) {
    CameraDefaults(i);
  }
  if (m_keptView != -1 && !m_replaying) {
    SetCameraView(0, m_keptView);
    m_keptView = -1;
  }
}

void CModuleMr3::SetCameraAngles(int i, int a, int b, int c) {
  m_camPitch[i] = a;
  m_camYaw[i] = b;
  m_410[i] = c;
}

void CModuleMr3::SetCameraDistance(int i, int v) { m_camDistance[i] = v; }

/* The player's choice stepped back (from VIEW_EYE, round to VIEW_LAST), unless
 * their bike is busy. */
void CModuleMr3::CameraPrevView(int i) {
  if (m_kind == KIND_MR3 && !m_replaying) {
    int k = m_playerEntry[i];
    Race *r = m_race;
    RaceEntry *b = RaceGetEntry(r, k);

    if (!b->Crashed()) {
      Camera *p = m_cameras[i];

      if (--p->m_viewKind < Camera::VIEW_EYE) {
        p->m_viewKind = Camera::VIEW_LAST;
      }
      SetCameraView(i, p->m_viewKind);
    }
  }
}

void CModuleMr3::SetCameraView(int i, int c) {
  Camera *p = m_cameras[i];
  int k = m_playerEntry[i];
  Race *r = m_race;
  RaceEntry *b = RaceGetEntry(r, k);
  int m;

  if (c >= Camera::VIEW_EYE) {
    m = Camera::VIEW_LAST;
    if (c < Camera::VIEW_COUNT) {
      m = c;
    }
  } else {
    m = Camera::VIEW_EYE;
  }
  p->m_viewKind = m;
  switch (m) {
  case Camera::VIEW_COCKPIT:
    p->m_height = 0x1AE1;
    b->m_cockpitView = m;
    b->m_eyeView = 0;
    if (b->m_cockpit && b->m_cockpit->m_on &&
        m_race->m_settings->m_discipline != RaceSettings::DISCIPLINE_TRIAL &&
        m_race->m_settings->m_discipline !=
            RaceSettings::DISCIPLINE_FREESTYLE) {
      b->m_cockpit->ResetPose(b);
      break;
    }
    p->m_viewKind = Camera::VIEW_EYE;
  case Camera::VIEW_EYE:
    p->m_height = 0x1AE1;
    b->m_eyeView = 1;
    b->m_cockpitView = 0;
    if (m_race->m_settings->m_discipline != RaceSettings::DISCIPLINE_TRIAL &&
        m_race->m_settings->m_discipline !=
            RaceSettings::DISCIPLINE_FREESTYLE) {
      break;
    }
    p->m_viewKind = Camera::VIEW_LAST;
  default:
    SetCameraDistance(i, gCameraViewDistances[p->m_viewKind]);
    p->m_height = gCamViewHeights[p->m_viewKind];
    b->m_cockpitView = 0;
    b->m_eyeView = 0;
    break;
  case Camera::VIEW_CHASE:
    SetCameraDistance(i, gCameraViewDistances[Camera::VIEW_CHASE]);
    p->m_height = gCamViewHeights[Camera::VIEW_CHASE];
    b->m_cockpitView = 0;
    b->m_eyeView = 0;
    break;
  }
  {
    CobjetMotoHumain *m2 = (CobjetMotoHumain *)b->m_bike;

    if (m2->m_human) {
      m2->m_leanStepped = 0;
    }
  }
  p->m_yaw = m_camYaw[i] * 652;
  p->m_offset.vz = -m_camDistance[i];
  m_camCut[i] = 1;
  if (b->m_crashing) {
    u8 a = b->m_cockpitView;
    u8 d = b->m_eyeView;

    b->m_cockpitView = 0;
    b->m_eyeView = 0;
    b->m_cockpitViewSaved = a;
    b->m_eyeViewSaved = d;
  }
}

void CModuleMr3::CameraDefaults(int i) {
  Camera *p = m_cameras[i];

  p->Defaults();
  SetCameraDistance(i, gCameraViewDistances[p->m_viewKind]);
  SetCameraAngles(i, m_race->m_settings->m_camPitch, 0, 0);
}

void CModuleMr3::CamerasUpdate() {
  int i;

  if (gDisplayTable.GetDisplay(m_display)) {
    for (i = 0; i < 2; i++) {
      m_playerFlags[i].b0 = 0;
      CameraUpdate(i);
    }
  }
}

/* The player's camera's mode from their bike: CAM_REAR when it looks back,
 * else by its view (CAM_COCKPIT, CAM_EYE or CAM_FOLLOW); CAM_BODY when it
 * isn't a player's. */
void CModuleMr3::CameraModeFromBike(int i, RaceEntry *b) {
  if (b->m_cockpitView) {
    if (((b->m_flags << 26) >> 27) == RaceEntry::KIND_PLAYER && b->m_controls &&
        b->m_controls->m_rearView && !b->Crashed()) {
      m_camMode[i] = CAM_REAR;
    } else {
      m_camMode[i] = CAM_COCKPIT;
    }
  } else if (b->m_eyeView) {
    if (((b->m_flags << 26) >> 27) == RaceEntry::KIND_PLAYER && b->m_controls &&
        b->m_controls->m_rearView && !b->Crashed()) {
      m_camMode[i] = CAM_REAR;
    } else {
      m_camMode[i] = CAM_EYE;
    }
  } else if (((b->m_flags << 26) >> 27) == RaceEntry::KIND_PLAYER) {
    if (b->m_controls) {
      if (b->m_controls->m_rearView && !b->Crashed()) {
        m_camMode[i] = CAM_REAR;
      } else {
        m_camMode[i] = CAM_FOLLOW;
      }
    }
  } else {
    m_bodies[i] = (int)b->m_bike;
    m_camMode[i] = CAM_BODY;
  }
}

int CModuleMr3::CameraChooseMode(int i) {
  int r = 1;
  int k = m_playerEntry[i];
  Race *rc = m_race;
  RaceEntry *b = RaceGetEntry(rc, k);
  Mr3ScriptStep *x;
  Cobjet *c;

  x = m_script->Current();
  if (i == 0 && (c = *m_chars) &&
      (m_race->m_kind == Race::STATE_INTRO || (c->m_flags & 0x200))) {
    m_camMode[0] = CAM_OBJECT;
  } else if (i == 0 &&
             (m_replaying || ((gMr3IntroDone || x) &&
                              !(m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
                              m_race->m_mode != Race::MODE_TRAINING_SHADOW))) {
    m_camMode[i] = CAM_TRACK;
  } else {
    // A workaround (the permuter): the last test in a do/while (0)
    do {
      if ((m_race->m_mode & Race::MODES_TWO_PLAYERS) || i == 0) {
        CameraModeFromBike(i, b);
      } else {
        r = 0;
      }
    } while (0);
  }
  return r;
}

int CModuleMr3::CameraTrack(int i) {
  int r = 0;
  int k = m_playerEntry[i];
  Race *rc = m_race;
  RaceEntry *b = RaceGetEntry(rc, k);

  if (b) {
    CobjetMotoHumain *m = (CobjetMotoHumain *)b->m_bike;

    if (m) {
      Camera *p = m_cameras[i];
      TrackCam *c;
      Vector3 v;

      if (rc->m_sections.m_count) {
        int t = gTimer.m_runTime;

        c = m_trackCams->AtPoint(this, t, b, &rc->m_sections);
      } else {
        int n = 0;

        v = *(Vector3 *)m->m_matp->t;
        if (b->m_player.m_on && b->m_trick >= 26) {
          n = b->m_trick - 25;
        }
        c = m_trackCams->Nearest(this, &v, n);
      }
      if (c) {
        v = *(Vector3 *)m->m_matp->t;
        c->Update(p, m, b, &v, this);
        r = 1;
      }
      if (m_trackCam != c) {
        m_camCut[i] = 1;
      }
      m_trackCam = c;
      if (!r) {
        p->m_matrix.Identity();
        p->m_pos.SetAll(0);
        CameraModeFromBike(i, b);
      }
    }
  }
  return r;
}

void CModuleMr3::CameraObject(int i) {
  Cobjet *c = m_chars[i];
  Camera *p = m_cameras[i];
  Matrix *m = c->m_matp;
  CobjetCameraMotion *a = 0;
  Vector3 v;

  // flag 0x8000: read as a scene's camera (its target)
  if (c->m_flags & 0x8000) {
    a = (CobjetCameraMotion *)c;
  }
  if (a && a->m_target != -1) {
    int k = a->m_target;
    CobjetList *objs = (CobjetList *)m_objects;
    void *o = 0;

    if (k >= 0) {
      o = objs->m_items[k];
    }
    {
      int x = m->t[0];
      int y = m->t[1];
      int z = m->t[2];

      v.vx = x;
      v.vy = y;
      v.vz = z;
    }
    p->m_pos.Set(v);
    ((Cobjet *)o)->GetPosition(&v);
    p->m_at.Set(v);
    p->LookAt(&v);
  } else {
    p->m_matrix = *m;
    p->m_matrix.t[0] = p->m_matrix.t[1] = p->m_matrix.t[2] = 0;
    {
      int x = m->t[0];
      int y = m->t[1];
      int z = m->t[2];

      v.vx = x;
      v.vy = y;
      v.vz = z;
    }
    p->m_pos.Set(v);
    // flag 0x1000000: read as a bike (its walker)
    if (c->m_flags & 0x1000000) {
      CameraKeepClear(&gCamCollider, p, ((CobjetMotoHumain *)c)->m_bodyColl);
    }
  }
}

// The player's view turned about y, then about x: a gets the first turn, out
// the product
static inline void YawPitchView(Camera *p, Matrix *a, Matrix *out) {
  SVECTOR ra;
  Matrix b;
  SVECTOR rb;

  SVecSet(&ra, 0, p->m_yaw, 0);
  a->Rotation(&ra);
  a->t[0] = a->t[1] = a->t[2] = 0;
  SVecSet(&rb, p->m_pitch, 0, 0);
  b.Rotation(&rb);
  b.t[0] = b.t[1] = b.t[2] = 0;
  a->Mul(&b, out);
  ((Vector3 *)b.t)->RotateGte((Vector3 *)out->t);
}

// The eye: the offset turned by m and moved by t, then aimed from v
static inline void EyeFrom(Matrix *m, Vector3 *off, Vector3 *t, Vector3 *v,
                           Vector3 *e) {
  Vector3 w;

  m->Rotate(off, &w);
  w += *t;
  e->SetSum(*v, w);
}

/* The player's view turned by the camera's two angles, its eye placed
 * from the camera's offset and the view aimed. */
void CModuleMr3::CameraAtPoint(int i) {
  Camera *p = m_cameras[i];
  CModuleMr3 *t = this;
  Vector3 v;
  Matrix out;

  p->m_pitch = t->m_camPitch[i];
  p->m_yaw = t->m_camYaw[i];
  p->m_offset.vz = -t->m_camDistance[i];
  v.Set(t->m_camPointX[i] << 2, t->m_camPointY[i] << 2, t->m_camPointZ[i] << 2);
  {
    Matrix a;

    YawPitchView(p, &a, &out);
    *(out.Trans()) += *(a.Trans());
  }
  {
    Vector3 e;
    Vector3 *pe = &e;

    EyeFrom(&out, &p->m_offset, out.Trans(), &v, pe);
    p->m_pos.Set(e);
  }
  p->LookAt(&v);
}

extern "C" {
extern char gNothingToTrackText[];
}

// The bodies the players follow
static inline CobjetMotoHumain **RaceBodies(CModuleMr3 *g) {
  return (CobjetMotoHumain **)g->m_bodies;
}

// in turned about y by the player's first angle into o1, then about x by
// the second into out, the translations carried along
static inline void TurnByPlayerAngles(Camera *p, Matrix *in, Matrix *o1,
                                      Matrix *out) {
  Matrix r1;
  SVECTOR s1;
  Matrix r2;
  SVECTOR s2;

  SVecSet(&s1, 0, p->m_yaw, 0);
  r1.Rotation(&s1);
  r1.t[0] = r1.t[1] = r1.t[2] = 0;
  in->Mul(&r1, o1);
  ((Vector3 *)r1.t)->RotateGte((Vector3 *)o1->t);
  *(o1->Trans()) += *(in->Trans());
  SVecSet(&s2, p->m_pitch, 0, 0);
  r2.Rotation(&s2);
  r2.t[0] = r2.t[1] = r2.t[2] = 0;
  o1->Mul(&r2, out);
  ((Vector3 *)r2.t)->RotateGte((Vector3 *)out->t);
  *(out->Trans()) += *(o1->Trans());
}

/* The player's view from the body they follow: its matrix turned by the
 * camera's two angles, the eye from the camera's offset, aimed at the
 * body raised by the view's height; with no body, a text box. */
void CModuleMr3::CameraBody(int i) {
  // The index shifted first, then added to the array's address: written
  // g->m_474 + i, GCC adds 0x474 to the shifted index.
  int k = i << 2;
  u8 *b0 = (u8 *)m_bodies;
  CobjetMotoHumain **pb = (CobjetMotoHumain **)(b0 + k);

  if (*pb) {
    CModuleMr3 *t = this;
    Camera *p;
    Matrix r;

    r = MatRotationY((*pb)->m_matp);
    p = m_cameras[i];
    p->m_pitch = t->m_camPitch[i];
    p->m_yaw = t->m_camYaw[i];
    p->m_offset.vz = -t->m_camDistance[i];
    {
      Matrix o2;

      {
        Matrix o1;

        TurnByPlayerAngles(p, &r, &o1, &o2);
      }
      {
        Vector3 y, x, w, h;
        Vector3 *px;

        {
          Matrix *mm = (*pb)->m_matp;
          int a = mm->t[0];
          int b = mm->t[1];
          int c = mm->t[2];

          px = &x;
          x.Set(a, b, c);
          y.Set(a, b, c);
        }
        o2.Apply(&p->m_offset, o2.Trans(), &w);
        new (px) Vector3(w + y);
        p->m_pos.Set(x);
        h.Set(0, p->m_height, 0);
        w.SetSum(y, h);
        x.Set(w);
        p->m_at.Set(w);
        p->LookAt(px);
      }
    }
  } else {
    HudText *b = gHudVisibleList->AddText(m_hudScreen[i], gNothingToTrackText,
                                          0x800000, 0x800000, 0xFFFF, 0);

    if (b) {
      b->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
    }
  }
}

// A rotation about y (its angle in a local of its own, so the call's
// argument is computed straight into $a1)
static inline void YawRotation(Matrix *r, int y) {
  SVECTOR a;

  a.vx = 0;
  a.vy = y;
  a.vz = 0;
  r->Rotation(&a);
}

// The matrix turned by half a turn about y into out (through
// MatRotationSV (0x8004FE58), r the turn), its translation added to t
static inline void HalfTurn(Matrix *m, long *t, Matrix *out, Matrix *r) {
  YawRotation(r, 0x800);
  r->t[0] = r->t[1] = r->t[2] = 0;
  m->Mul(r, out);
  ((Vector3 *)r->t)->RotateGte((Vector3 *)out->t);
  *((Vector3 *)out->t) += *((Vector3 *)t);
}

void CModuleMr3::CameraRearView(int i) {
  int k = m_playerEntry[i];
  CobjetMotoHumain *m = 0;
  RaceEntry *b = RaceGetEntry(m_race, (s8)m_race->m_humanEntries[k]);

  if (b && b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    m = (CobjetMotoHumain *)b->m_bike;
  }
  if (m) {
    long unused[8] UNUSED;
    Matrix *mm = m->m_matp;
    int cs, sn;

    sn = mm->m[0][2];
    cs = mm->m[2][2];
    Camera *p = m_cameras[i];
    int l = MathSqrt(sn * sn + cs * cs);

    if (l) {
      l = 0x1000000 / l;
    }
    sn = sn * l >> 12;
    cs = cs * l >> 12;
    p->m_matrix.m[1][0] = 0;
    p->m_matrix.m[0][1] = 0;
    p->m_matrix.m[1][1] = 0x1000;
    p->m_matrix.m[2][1] = 0;
    p->m_matrix.m[1][2] = 0;
    p->m_matrix.m[2][0] = -sn;
    p->m_matrix.m[0][2] = sn;
    p->m_matrix.m[0][0] = cs;
    p->m_matrix.m[2][2] = cs;
    {
      Matrix out;
      Matrix r;

      HalfTurn(&p->m_matrix, p->m_matrix.t, &out, &r);
      p->m_matrix = out;
    }
    p->m_pos.Set(m->m_pos);
    p->m_matrix.t[0] = p->m_matrix.t[1] = p->m_matrix.t[2] = 0;
    {
      Vector3 w, v;

      v.Set(0, 0x2000, 0);
      p->m_matrix.Rotate(&v, &w);
      w += *((Vector3 *)p->m_matrix.t);
      p->m_pos += w;
    }
    p->m_matrix.Invert();
  }
}

// The camera's matrix: the transpose of r, its translation cleared
static inline void func_8004D560_set(Camera *c, Matrix *r) {
  Matrix t;

  t.Inverse(r);
  c->m_matrix = t;
  c->m_matrix.t[0] = c->m_matrix.t[1] = c->m_matrix.t[2] = 0;
}

// The offset (0, 0x1000, 0) turned by a matrix, moved by t and added to pos
static inline void func_8004D560_offset(Matrix *m, Vector3 *t, Vector3 *pos) {
  Vector3 res, w;

  w.Set(0, 0x1000, 0);
  m->Rotate(&w, &res);
  res += *t;
  *pos += res;
}

void CModuleMr3::CameraEyeView(int i) {
  int k = m_playerEntry[i];
  CobjetMotoHumain *m = 0;
  RaceEntry *b = RaceGetEntry(m_race, m_race->m_humanEntries[k]);
  Camera *c;

  if (b && b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    m = b->RiderBike();
  }
  c = m_cameras[i];
  if (m) {
    SVECTOR a, d;
    Matrix r;

    a = *(SVECTOR *)&m->m_rx;
    CockpitAngles((short *)&a, (short *)&d, &m->m_cockpitPitch);
    r.RotationYXZ(&a);
    func_8004D560_set(c, &r);
    c->m_pos.Set(m->m_pos);
    {
      Matrix t;

      t.RotationYXZ(&d);
      t.t[0] = t.t[1] = t.t[2] = 0;
      func_8004D560_offset(&t, (Vector3 *)t.t, &c->m_pos);
    }
  }
}

// m turned by the angles a, with no translation. Called with a bare &rm, so
// (with ApplyTrans) every use of the matrix's address is an inline's and is
// built fresh at each call (addiu $a0, $sp, 0xA0), as the original's; a direct
// call made it one pseudo kept in a saved register (D80b)
static inline void RotationNoTrans(Matrix *m, SVECTOR *a) {
  m->Rotation(a);
  m->t[0] = m->t[1] = m->t[2] = 0;
}
// Matrix::Apply with the translation taken from m inside: &m->t is formed
// after Matrix::Rotate, just before VecAdd, as the original's (D80b)
static inline void ApplyTrans(Matrix *m, Vector3 *v, Vector3 *out) {
  m->Rotate(v, out);
  *out += *(m->Trans());
}
// out = (0x3000, 0, 0) turned by t, plus t's translation. Its w is an inline's
// frame (16 bytes, not a Vector3's 12), which makes the free stack space after
// this block 4 bytes bigger: at's slot then leaves 0x90 free to the kind arms,
// the next block and the eye block, as the original's (D80b)
static inline void ForwardPoint(Matrix *t, Vector3 *out) {
  Vector3 w;

  w.Set(0x3000, 0, 0);
  ApplyTrans(t, &w, out);
}

extern "C" {
extern int gCamCollider;
}

// v kept between lo and hi

// Matched in group D80b (76 aligned to 0): the eye block's matrix through
// one-call inlines (RotationNoTrans, ApplyTrans) so its address is built fresh
// at each call; the stack slots from 0x90 up the original's (ForwardPoint's
// inline frame, the kind arms' b first, an unused SVECTOR after rm); pointer
// locals for the addresses the original keeps in saved registers, set in its
// order; the m_3F4 block's do around VecMulToK dropped, so the copy before it
// is scheduled into its arguments. Group D80 (81 -> 76 aligned): the two
// clamps' tails kept apart (KEEP_LIVE), as the original's. Group D71c (85 -> 81
// aligned): the chain's non-kind-0 arms share one load of c->m_158 (a goto past
// it from the kind 0 arms), and f's 0 set ahead of the m_3F4 block. Group D71
// (238 -> 163 aligned): every saved register now the original's (c $s5, m $s2,
// p128 $s3, slope $s4, i/d/pF8 $s6, p110 $s7, bk $fp, p104 spilled): the camera
// pointers one pseudo each over both blocks, and block-local pointers where the
// original's addresses sit in saved registers ahead of a call. Group D71b (163
// -> 93): the frame's last spill (f) and the constant 3's $s3. Group D71b,
// second pass (93 -> 85): f's store in the original's place. Group D41 (257 ->
// 238 aligned): the matrix's translation read into three locals at its offsets
// (the original's lw $t0, 0x1C($v0)), not through Vector3::Set's pointer; that
// pseudo in $t0 moves every reload register of the function up by one, as the
// original's.

/* The camera that rides on the bike: its height eased by the bike's speed and
 * slope, the eye behind and above the bike's heading, turned about the bike
 * by the camera's angle, and kept out of the scenery. */
// Group X2: three copies' sources passed through block-local pointers, o
// declared CModuleMr3 *const (291 -> 258 aligned); `f = 0` in no do (group X4,
// 257). The operators (#1517): the chase, spin and clearing sums as nested
// expressions; where the original rebuilds the operands' addresses, the result
// built with placement new (an inline Set* keeps them in registers).
void Mr3CameraFollow(CModuleMr3 *const o, int i) {
  // The bike's index read first: the original loads it before o->m_race (D80b)
  int id = o->m_playerEntry[i];
  CobjetMotoHumain *m = 0;
  RaceEntry *b = RaceGetEntry(o->m_race, o->m_race->m_humanEntries[id]);
  CobjetMotoHumain *mb;
  RaceEntry *bk;

  if (b && b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    m = b->RiderBike();
  }
  mb = m;
  bk = RaceGetEntry(o->m_race, o->m_playerEntry[i]);
  if (m) {
    Camera *c = o->m_cameras[i];

    if (!o->m_paused) {
      Matrix mat = MatRotationY(m->m_matp);
      int turning;
      int kind;
      int speed;
      int slope;
      Vector3 pos;
      Vector3 dir;
      int r;
      int f;
      int k;
      int d;
      // The camera's pointers, each set in the m_3F4 block and again later: as
      // one pseudo each they are global, not that block's locals (which took
      // $s1-$s4 and kept m off them), and their spill and registers are the
      // original's (group D71)
      Vector3 *p110;
      Vector3 *p104;
      Vector3 *p128;

      turning = m->m_onGround;
      kind = m->m_motorKind;
      speed = m->m_moveSpeed;
      slope = m->m_accel;
      pos = m->m_pos;
      dir = m->m_forwardAxis;
      c->m_yaw = o->m_camYaw[i];
      if (c->m_swingState == Camera::SWING_NONE && m->m_leanStepped) {
        c->m_swingState = Camera::SWING_LEAN;
      } else if (c->m_swingState == Camera::SWING_LEAN && !m->m_leanStepped) {
        c->m_swingState = Camera::SWING_RETURN;
      }
      if ((c->m_swingState == Camera::SWING_NONE ||
           c->m_swingState == Camera::SWING_RETURN) &&
          m->m_sideLook) {
        c->m_swingState = Camera::SWING_SIDE_LOOK;
      } else if (c->m_swingState == Camera::SWING_SIDE_LOOK && !m->m_sideLook) {
        c->m_swingState = Camera::SWING_RETURN;
      }
      r = 0;
      if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_TRIAL) {
        r = o->m_replaying != 0;
      }
      if (r) {
        c->m_swing.m_target = speed >= 0x3000 ? 0x199 : 0x2AA;
        c->m_swing.m_rate = 0x28F;
        c->m_swing.m_lead = 0x88;
        c->m_swing.Step(gTimer.m_frameMs);
      } else {
        switch (c->m_swingState) {
        case Camera::SWING_SIDE_LOOK:
          c->m_swing.m_target = m->m_sideLook;
          c->m_swing.m_rate = 0x3D7;
          c->m_swing.m_lead = 0xCC;
          c->m_swing.Step(gTimer.m_frameMs);
          break;
        case Camera::SWING_LEAN:
          c->m_swing.m_target = m->m_cheatLean;
          c->m_swing.m_rate = 0x47A;
          c->m_swing.m_lead = 0x200;
          c->m_swing.Step(gTimer.m_frameMs);
          break;
        case Camera::SWING_RETURN:
          c->m_swing.m_target = 0;
          c->m_swing.m_rate = 0x28F;
          c->m_swing.m_lead = 0xCC;
          c->m_swing.Step(gTimer.m_frameMs);
          if (abs(c->m_swing.m_value) < 8) {
            c->m_swing.Reset(0);
            c->m_swingState = Camera::SWING_NONE;
          }
          break;
        case Camera::SWING_TRICK:
          c->m_swing.m_target = 0x400;
          c->m_swing.m_rate = 0x451;
          c->m_swing.m_lead = 0x800;
          c->m_swing.Step(gTimer.m_frameMs);
          if (turning || c->m_swing.m_value >= c->m_swing.m_target) {
            c->m_swingState = Camera::SWING_TRICK_BACK;
          }
          break;
        case Camera::SWING_TRICK_BACK:
          c->m_swing.m_target = 0;
          c->m_swing.m_rate = 0x28F;
          c->m_swing.m_lead = 0x100;
          c->m_swing.Step(gTimer.m_frameMs);
          if (c->m_swing.m_value < 8) {
            c->m_swing.Reset(0);
            c->m_swingState = Camera::SWING_NONE;
          }
          break;
        case Camera::SWING_WON:
          c->m_swing.m_target = 0x1000;
          c->m_swing.m_rate = 0x199;
          c->m_swing.m_lead = 0x100;
          c->m_swing.Step(gTimer.m_frameMs);
          if (c->m_swing.m_value >= 0x1000) {
            c->m_swing.Reset(0);
            c->m_swingState = Camera::SWING_NONE;
          }
          break;
        }
      }
      if (m->m_crashed || bk->m_crashAsk || bk->m_crashing) {
        if (!bk->m_crashPosKept) {
          Matrix t = MatRotationY(m->m_matp);
          Vector3 s;

          t.t[0] = 0;
          t.t[1] = 0;
          t.t[2] = 0;
          {
            Vector3 res;
            Vector3 *ps = &s;

            ForwardPoint(&t, &res);
            ps->SetSum(res, m->m_pos);
          }
          pos.Set(s);
          pos.Set(m->m_pos);
          bk->m_crashPos.Set(pos);
          bk->m_crashPosKept = 1;
        } else {
          Vector3 e, d, t;
          Vector3 *pe;

          {
            Matrix *mt = m->m_matp;
            int x = mt->t[0];
            int y = mt->t[1];
            int z = mt->t[2];

            t.vx = x;
            t.vy = y;
            t.vz = z;
          }
          pe = &e;
          d.SetSum(bk->m_crashPos, t);
          pe->SetShr(d, 1);
          pos.Set(e);
        }
      } else {
        bk->m_crashPosKept = 0;
      }
      // f's 0 ahead of the m_3F4 block (the original stores it after): with the
      // chain's shared load below, f's life is shorter, and set here it still
      // ranks under d and spills (0x13C), d taking $s6 (group D71c)
      if (m->m_placed) {
        Vector3 r, b, a, h;
        Vector3 *pr = &r;

        a.Set(0, 0, 0xC00);
        ApplyTrans(&mat, &a, &b);
        h.Set(0, c->m_height, 0);
        new (pr) Vector3(b + h);
        p110 = &c->m_lookOffset;
        p104 = &c->m_chase;
        p128 = &c->m_clearPush;
        p110->Set(r);
        b.SetMul(10, dir);
        pr->SetDiff(pos, b);
        p104->Set(r);
        p128->vx = p128->vy = p128->vz = 0;
        c->m_slopeDist = 0;
        m->m_placed = 0;
        p110->Set(0, 0, 0);
        c->m_swingState = Camera::SWING_NONE;
        c->m_swing.Reset(0);
        o->m_camCut[i] = 1;
        if (!bk->m_playerIndex && gGameState.m_track == 3 &&
            (o->m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
            !gGameState.m_settings.m_splitMode) {
          c->m_chase.vy += 0x1333;
        }
        if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
          if (gGameState.m_track == 10) {
            c->m_chase.vy += 0x1666;
          } else {
            c->m_chase.vy += 0x999;
          }
        }
        if (gGameState.m_mode == GameState::MODE_TRIAL) {
          c->m_chase.vy += 0x1999;
        }
      }
      f = 0;
      {
        Vector3 prev;
        Vector3 fw;
        Vector3 t;
        Vector3 at;
        Vector3 *pF8;

        // Set again (the m_3F4 block sets them first): one pseudo each over
        // both blocks, as the original's (p110 in $s7 in both, p104 spilled to
        // one slot) c->m_158 for the step: read by the kind 0 arms, or once in
        // the block the other arms share (group D71c)
        int h;

        p110 = &c->m_lookOffset;
        prev = *p110;
        p104 = &c->m_chase;

        if (o->m_race->m_mode & Race::MODES_TWO_PLAYERS) {
          f = !gGameState.m_settings.m_splitMode;
        }
        // k = 50 in its own arm, not set ahead: each arm a block of its own
        // that PRE can put c->m_158's load in (the original's lw $a2 before the
        // f test), and the kind 0 arms' read of c->m_158 hoisted into h (the
        // original's load before blez)
        if (!turning) {
          k = 50;
        } else if (speed <= 0x1000) {
          k = -30;
        } else if (kind == 1) {
          k = slope * 80 / 4096;
          // D80: the clamp into a temporary kept live before the copy back into
          // k, here and in the next arm: jump2 cross-jumps the two arms'
          // identical tails (the clamp's join, `a1 = v1`, the jump) into one,
          // the original keeps both. The empty asms (on different lines)
          // differ, so the tails no longer match
          {
            int t = CLAMP(k, -150, 200);

            KEEP_LIVE(t);
            k = t;
          }
        } else if (kind != 0) {
          k = slope * 160 / 4096;
          {
            int t = CLAMP(k, -100, 200);

            KEEP_LIVE(t);
            k = t;
          }
        } else {
          h = c->m_slopeDist;

          if (slope > 0) {
            int lim;

            k = slope * 24 / 4096;
            lim = 300 - h * 200 / 4096;
            if (lim < k) {
              k = lim;
            }
          } else {
            int lim;

            k = slope / 512;
            lim = -(h * 300 / 4096 + 100);
            if (k < lim) {
              k = lim;
            }
          }
          goto lim;
        }
        // One load for the other arms, which all jump here (the original's
        // block before the f test); the kind 0 arms jump past it (group D71c)
        h = c->m_slopeDist;
      lim:
        if (f) {
          k /= 4;
        }
        c->m_slopeDist = h + k;
        c->m_slopeDist = CLAMP(c->m_slopeDist, 0, 0x1000);
        d = c->m_slopeDist - c->m_offset.vz;
        fw = mb->m_baseVelocity;
        t.SetMul(8, dir);
        fw += t;
        fw.vy = 0;
        fw.Normalize();
        {
          int a;
          int q;
          int v;

          if (kind == 1) {
            a = d + 0x1000;
            q = 50;
          } else if (kind == 2) {
            a = d;
            q = 30;
          } else if (kind == 3) {
            a = d;
            q = 30;
          } else {
            a = d + 0x1000;
            q = 60;
          }
          v = abs(m->m_forwardSpeed) / q;
          if (v > 0x1000) {
            v = 0x1000;
          }
          a = a * v / 4096;
          v = 0x1400;
          if (kind == 3) {
            v = 0x400;
          }
          {
            // at as the product's temporary (the original's 0x80), its address
            // and t's in saved registers set before the call ($s1, $s0): the
            // constant 3 after them takes $s3, as the original's (group D71b)
            Vector3 *pu = &at;
            Vector3 *pt = &t;

            pu->SetMul(a + v, fw);
            pt->SetDiv(*pu, 0x1000);
          }
        }
        if (f) {
          t.vy += c->m_height * 2 / 3;
        } else if (kind == 3) {
          t.vy += c->m_height * 3 / 4;
        } else {
          t.vy += c->m_height;
        }
        if (m->m_spinTime) {
          int w = (m->m_spinTime << 12) / 1000;

          new (&at) Vector3(w * *p110 / 0x1000 + (0x1000 - w) * t / 0x1000);
          // The copies into m_110 and m_104 through c, not the pointer: the
          // original's first word is stored off c (sw $v0, 0x110($s5)), and
          // p110 has the fewer references that put it after pF8 ($s7, pF8 $s6)
          c->m_lookOffset.Set(at);
        } else {
          c->m_lookOffset.Set(t);
        }
        t.SetDiff(pos, *p104);
        if (kind == 0) {
          if (t.vy > 0) {
            t.vy = 0;
          }
        } else if (kind == 3) {
          if ((o->m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
              !gGameState.m_settings.m_splitMode) {
            if (t.vy > 0) {
              t.vy = t.vy * 3 / 4;
            }
          } else if (t.vy > 0) {
            t.vy = t.vy * 15 / 16;
          }
        } else if ((o->m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
                   !gGameState.m_settings.m_splitMode) {
          if (t.vy > 0 || !turning) {
            t.vy = t.vy * 3 / 4;
          }
        } else if (t.vy > 0) {
          t.vy = t.vy * 31 / 32;
        }
        if (t.vy < -16000) {
          t.vy = t.vy * 63 / 64;
        }
        t.SetLength(12);
        if (kind) {
          new (&at) Vector3(pos - 0x4650 * t / 0x1000);
          c->m_chase.Set(at);
        } else {
          new (&at) Vector3(pos - 0x88B8 * t / 0x1000);
          c->m_chase.Set(at);
        }
        new (&at) Vector3(d * t / 0x1000);
        t.Set(at);
        new (&at) Vector3(pos - t);
        pF8 = &c->m_pos;
        pF8->Set(at);
        c->m_pos.vy += 0x333;
        if (bk->m_crashing) {
          at.SetDiv(prev, 2);
          c->m_lookOffset.Set(at);
        }
        at.SetSum(pos, *p110);
        c->m_pos.vy += c->m_height;
        if (c->m_yaw || c->m_swing.m_value) {
          Vector3 dv = *pF8 - pos;
          Matrix rm;
          // Unused: it takes the 8 bytes left after rm (0xC0), so ang is a new
          // slot at 0xE0 and eye at 0xE8, as the original's (D80b)
          SVECTOR unused UNUSED;
          SVECTOR ang;
          Vector3 eye;
          Vector3 o1;
          Vector3 o3;
          Vector3 o2;
          // eye's and o3's addresses set before the call ahead of their use, in
          // the original's saved registers ($s1 both)
          Vector3 *pe;
          Vector3 *po3;

          SVecSet(&ang, 0, c->m_yaw + c->m_swing.m_value, 0);
          RotationNoTrans(&rm, &ang);
          pe = &eye;
          ApplyTrans(&rm, &dv, &o1);
          new (pe) Vector3(pos + o1);
          o1.SetDiff(pos, at);
          po3 = &o3;
          ApplyTrans(&rm, &o1, &o2);
          po3->SetDiff(pos, o2);
          at.Set(o3);
          pF8->Set(eye);
        }
        c->m_at.Set(at);
        if (bk->m_crashing) {
          at.Set(bk->m_crash.m_riderPos);
        }
        if (kind != 3) {
          p128 = &c->m_clearPush;
          if (bk->m_crashing) {
            // the crashed rider's ground: a CollPos's layout
            CameraKeepClear(&gCamCollider, c, (CollPos *)&bk->m_crash.m_ground);
            p128->vx = p128->vy = p128->vz = 0;
          } else {
            Vector3 e;

            *p104 += *p128;
            e = c->m_pos;
            if (CameraKeepClear(&gCamCollider, c,
                                bk->RiderBike()->m_bodyColl)) {
              Vector3 dd = *pF8 - e;
              Vector3 r;

              dd.vx = CLAMP(dd.vx, -0x800, 0x800);
              dd.vy = CLAMP(dd.vy, -0x800, 0x800);
              dd.vz = CLAMP(dd.vz, -0x800, 0x800);
              new (&r) Vector3((15 * *p128 + dd) / 16);
              c->m_clearPush.Set(r);
            } else {
              p128->Set(15 * *p128 / 16);
            }
            *p104 += *p128;
          }
        }
        c->LookAt(&at);
      }
    }
    c->m_offset.vz = -o->m_camDistance[i];
  }
}

// Written in the shape of chunk_29's CModuleMr3::CameraBody (both turns in one
// inline, the eye through Matrix::Apply), its calls in the original's order.
// in turned about y by the camera's first angle into o1, then about x by the
// second into out, the translations carried along
static inline void TurnByCameraAngles(Camera *p, Matrix *in, Matrix *o1,
                                      Matrix *out) {
  Matrix r1;
  SVECTOR s1;
  Matrix r2;
  SVECTOR s2;

  SVecSet(&s1, 0, p->m_yaw, 0);
  r1.Rotation(&s1);
  r1.t[0] = r1.t[1] = r1.t[2] = 0;
  in->Mul(&r1, o1);
  ((Vector3 *)r1.t)->RotateGte((Vector3 *)o1->t);
  *(o1->Trans()) += *(in->Trans());
  SVecSet(&s2, p->m_pitch, 0, 0);
  r2.Rotation(&s2);
  r2.t[0] = r2.t[1] = r2.t[2] = 0;
  o1->Mul(&r2, out);
  ((Vector3 *)r2.t)->RotateGte((Vector3 *)out->t);
  *(out->Trans()) += *(o1->Trans());
}

/* The camera that follows a bike from behind: the bike's matrix turned by
 * the camera's two angles, the eye from its offset, eased towards it and
 * kept at its distance, then aimed above the bike. */
// Group X2: MatRotationY by value, its result copied into r (112 -> 111
// aligned). Group D26: the frame. The original's slots (0x130 bytes) put bp, op
// and l at 0x30-0x50 below out, then o1 at 0x80, then a and x at 0x80/0x90
// (declared after o1's block, which frees its slot) and w, d, e above them;
// t2's block reuses w's. The vector copies are Vector3::Set's three loads (a
// struct copy goes through $t registers), and the second turn's
// Matrix::Rotate/VecAdd are written out (through Matrix::Apply, t2.Trans() was
// computed before the call and kept in a saved register). 111 to 6 aligned with
// the workaround on &d below. Group D26b: matches with o declared CModuleMr3
// *const (the tail's copy of o + i * 4 into $s7 scheduled into the load's delay
// slot, and &x set in the first Matrix::Rotate's delay slot) and the workaround
// on &x and the pin on m_190 below.
void Mr3CameraChase(CModuleMr3 *const o, int i) {
  int k = o->m_playerEntry[i];
  CobjetMotoHumain *m = 0;
  RaceEntry *b = RaceGetEntry(o->m_race, o->m_race->m_humanEntries[k]);

  if (b && b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    m = b->RiderBike();
  }
  if (m) {
    Camera *p = o->m_cameras[i];
    Matrix r;
    Vector3 *pos;
    Vector3 *old;

    r = MatRotationY(m->m_matp);
    {
      Vector3 bp, op, l;
      Matrix out;

      bp = m->m_pos;
      op = p->m_pos;
      pos = &bp;
      old = &op;
      {
        Matrix o1;

        TurnByCameraAngles(p, &r, &o1, &out);
      }
      Vector3 a, x;
      {
        Vector3 w, d;

        // A workaround: &x through a pointer set before the turn, so it's
        // computed before Matrix::Rotate's call, in its delay slot (with o
        // const, 2 aligned without it).
        Vector3 *px = &x;
        out.Apply(&p->m_offset, out.Trans(), &w);
        new (px) Vector3(w + *pos);
        // &d through a pointer set before the copy: the original computes it
        // before VecSubTo (8 to 6 aligned).
        Vector3 *pd = &d;

        p->m_pos.Set(x);
        Vector3 e = p->m_pos - *old;
        pd->SetDiv(e, p->m_followRate);
        w.SetMul(p->m_followGain, *pd);
        x.SetSum(*old, w);
        p->m_pos.Set(x);
        x.SetDiff(p->m_pos, *pos);
        x.Normalize();
        x *= -p->m_offset.vz;
        x >>= 12;
        p->m_pos.vx = pos->vx + x.vx;
        p->m_pos.vz = bp.vz + x.vz;
      }
      {
        Matrix t2 = MatRotationY(&r);
        Vector3 c, up, h;

        up.Set(0, 0, 0x2000);
        t2.Rotate(&up, &c);
        c += *(t2.Trans());
        a.Set(c);
        int hy = p->m_height;
        h.Set(0, hy, 0);
        new (&up) Vector3(*pos + h);
        c.SetSum(up, a);
        l.Set(c);
        Vector3 f = l - p->m_at;
        h.SetMul(2, f);
        up.SetDiv(h, 3);
        c.SetSum(p->m_at, up);
        l.Set(c);
        p->m_at.Set(l);
        p->LookAt(&l);
      }
    }
    p->m_pitch = o->m_camPitch[i];
    p->m_yaw = o->m_camYaw[i];
    p->m_offset.vz = -o->m_camDistance[i];
  }
}

// A turn about z by an angle (4.12), from the sine table
static inline void SetRotZ(Matrix *m, int a) {
  int c = rcossin_tbl[a & 0xFFF][1];
  int s = rcossin_tbl[a & 0xFFF][0];

  m->m[2][2] = 0x1000;
  m->m[2][0] = 0;
  m->m[0][2] = 0;
  m->m[2][1] = 0;
  m->m[1][2] = 0;
  m->m[1][1] = c;
  m->m[0][0] = c;
  m->m[0][1] = -s;
  m->m[1][0] = s;
}

// A turn about y by an angle (4.12), from the sine table
static inline void SetRotY(Matrix *m, int a) {
  int c = rcossin_tbl[a & 0xFFF][1];
  int s = rcossin_tbl[a & 0xFFF][0];

  m->m[1][1] = 0x1000;
  m->m[1][0] = 0;
  m->m[0][1] = 0;
  m->m[2][1] = 0;
  m->m[1][2] = 0;
  m->m[0][2] = s;
  m->m[2][2] = c;
  m->m[0][0] = c;
  m->m[2][0] = -s;
}

static inline void SetYawAngle(SVECTOR *a, int y) {
  a->vx = 0;
  a->vz = 0;
  a->vy = y;
}

static inline void MoveByCamera(Camera *c, Matrix *out, Matrix *r) {
  ((Vector3 *)c->m_matrix.t)->RotateGte((Vector3 *)out->t);
  *((Vector3 *)out->t) += *((Vector3 *)r->t);
}

void CModuleMr3::CameraPath(int i) {
  int k = m_playerEntry[i];
  CobjetMotoHumain *m = 0;
  RaceEntry *b = RaceGetEntry(m_race, m_race->m_humanEntries[k]);

  if (b && b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    m = b->RiderBike();
  }
  if (m) {
    TrackCam *p = m_trackCam;

    if (p) {
      union {
        Vector3 v;
        SVECTOR a;
      } u;
      Matrix r, out;
      Camera *c = m_cameras[i];
      int lo = p->m_yawMin;
      int span = p->m_yawMax - lo;
      int y, f;

      u.v = p->m_pos;
      c->m_pos.Set(u.v);
      SetYawAngle(&u.a, p->m_yaw);
      SetRotY(&c->m_matrix, u.a.vy);
      if (!span) {
        y = p->m_rollMax;
      } else {
        y = (p->m_rollMax - p->m_rollMin) * (u.a.vy - lo) / span + p->m_rollMin;
      }
      SetRotZ(&r, y);
      r.Mul(&c->m_matrix, &out);
      MoveByCamera(c, &out, &r);
      c->m_matrix = out;
      f = p->m_lensMax;
      if (f < 100) {
        f = 100;
      }
      gFrustum.SetView(gFrustum.m_far, f, 0x800, 0);
      m_frustums[0].SetView(gFrustum.m_far, f, 0x800, 0);
    }
  }
}

// The fog set on the world's and the player's view frustums
static inline void SetFogViews(CModuleMr3 *o, int i, int far, int fog) {
  gFrustum.SetView(far, fog, 0x800, 0);
  o->m_frustums[i].SetView(far, fog, 0x800, 0);
}

/* Each camera by its mode: the fog set and the mode's own update, then the
 * speed's vectors. */
void CModuleMr3::CameraUpdate(int i) {
  Camera *c = m_cameras[i];
  int mode = m_camMode[i];

  m_playerFlags[i].b0 = CameraChooseMode(i);
  if (m_playerFlags[i].b0) {
    int far, fog;

    c->m_lastPos.Set(c->m_pos);
    fog = (m_race->m_settings->m_viewFov[gDisplayTable.GetDisplay(m_display)
                                             ->m_screens.m_layout]
           << 12) /
          360;
    far = gFrustum.m_far;
  again:
    switch (m_camMode[i]) {
    case CAM_FOLLOW:
      if (m_paused) {
        break;
      }
      SetFogViews(this, i, far, fog);
      Mr3CameraFollow(this, i);
      break;
    case CAM_COCKPIT:
      if (m_paused) {
        break;
      }
      {
        RaceEntry *b = RaceGetEntry(m_race, m_playerEntry[i]);

        ((Cockpit *)b->m_cockpit)->PlaceCamera(b, (Camera *)c);
      }
      break;
    case CAM_EYE:
      if (m_paused) {
        break;
      }
      SetFogViews(this, i, far, fog);
      CameraEyeView(i);
      break;
    case CAM_TRACK:
      if (m_paused) {
        break;
      }
      if (!CameraTrack(i)) {
        goto again;
      }
      break;
    case CAM_OBJECT:
      if (!((int *)m_chars)[i]) {
        break;
      }
      SetFogViews(this, i, far, fog);
      CameraObject(i);
      break;
    case CAM_POINT:
      SetFogViews(this, i, far, fog);
      CameraAtPoint(i);
      break;
    case CAM_BODY:
      SetFogViews(this, i, far, fog);
      CameraBody(i);
      break;
    case CAM_REAR:
      SetFogViews(this, i, far, fog);
      CameraRearView(i);
      break;
    case CAM_CHASE:
      if (m_paused) {
        break;
      }
      SetFogViews(this, i, far, fog);
      Mr3CameraChase(this, i);
      break;
    case CAM_PATH:
      SetFogViews(this, i, far, fog);
      CameraPath(i);
      break;
    }
    {
      int t = gTimer.m_frameRate;
      Vector3 d = (c->m_pos - c->m_lastPos) * (t >> 6) >> 6;
      int len = d.ExactLength();
      if (m_camCut[i] || mode != m_camMode[i] || len > 0xC8000) {
        c->m_lastPos.Set(c->m_pos);
        if (m_camCut[i] > 0) {
          m_camCut[i]--;
        }
      } else {
        c->m_speed.Set(d);
      }
    }
  }
}

/* The data between chunk_29's vtables, the end of its file, and chunk_31's
 * (0x800C6518): tables chunk_37 reads, by bike and gear?, and a message
 * chunk_29 reads. This file's, the only one linked between them? */
int gCamCrossDist[7] = {0, 0, 0x1F40, 0x2AF8, 0x36B0, 0x3E80, 0x36B0};
int gCamCrossHeights[7] = {0, 0, 0x157C, 0x1770, 0x1964, 0x1964, 0x1964};
int gCamSpeedDist[7] = {0, 0, 0x1F40, 0x2AF8, 0x36B0, 0x3A98, 0x36B0};
int gCamSpeedHeights[7] = {0, 0, 0x157C, 0x1644, 0x1644, 0x157C, 0x1964};
int gCamFreeDist[7] = {0, 0, 0x1F40, 0x2AF8, 0x36B0, 0x3E80, 0x36B0};
int gCamFreeHeights[7] = {0, 0, 0x157C, 0x1770, 0x1964, 0x1964, 0x1964};
int gCamTrialDist[7] = {0, 0, 0x1F40, 0x2AF8, 0x36B0, 0x3E80, 0x36B0};
int gCamTrialHeights[7] = {0, 0, 0x157C, 0x1770, 0x1964, 0x1964, 0x1964};
int gCamCross2PDist[14] = {0, 0, 0x59D8, 0x6590, 0x7148, 0x7918, 0x36B0,
                           0, 0, 0x157C, 0x1770, 0x1964, 0x1964, 0x1964};
int gCamSpeed2PDist[14] = {0, 0, 0x59D8, 0x6590, 0x7148, 0x7530, 0x36B0,
                           0, 0, 0x157C, 0x1644, 0x1644, 0x157C, 0x1964};
int gCamFree2PDist[7] = {0, 0, 0x59D8, 0x6590, 0x7148, 0x7918, 0x36B0};
int gCamFree2PHeights[7] = {0, 0, 0x1964, 0x1D4C, 0x2134, 0x2134, 0x2134};
int gCamTrial2PDist[7] = {0, 0, 0x59D8, 0x6590, 0x7148, 0x7918, 0x36B0};
int gCamTrial2PHeights[7] = {0, 0, 0x1964, 0x1D4C, 0x2134, 0x2134, 0x2134};
char gNothingToTrackText[] = "NOTHING TO TRACK";

/* The file's uninitialized globals, its .sbss (0x800CB2F0-0x800CB368;
 * docs/data_map.md, ".bss"). The file is built with -fconserve-space (the
 * Makefile): each is a common symbol, in psylink's order of their names
 * (maspsx_plus.py, "Commons"). gCamCollider is the object the collision helpers
 * get as their self (unread). The 0x6C bytes after the view's tables nothing
 * reads (a word, then 0x68 bytes on 8). */
int gCamCollider;
int *gCamViewHeights;
int *gCameraViewDistances;
int gCameraViewUnusedInt;
int gCameraReserved[26];

/* chunk_31's head, to MatRotationSV (0x8004FE58), this file's deferred inline
 * (docs/source_files.md) */

/* A bike's state, the race's bikes (docs/matching/issue-32-langimg-chunk31.md)
 */

/* A matrix from p's rotation and position, passed to Frustum::Transform. */
void CModuleMr3::ViewFrustum(Camera *p, Frustum *m) {
  Matrix t;

  p->SetLook();
  p->SetView();
  t = p->m_inverse;
  t.SetTrans(p->m_pos);
  m->Transform(&t);
}

void CModuleMr3::UpdateFrustums() {
  int i = 0;
  Frustum *m = m_frustums;
  int *id = m_viewScreen;
  Mr3Flags *f = m_playerFlags;

  for (; i < 2; i++) {
    if (f->b0) {
      Screen *g = gDisplay->SelectScreen(*id);

      if (g->m_camera) {
        ViewFrustum(g->m_camera, m);
      }
    }
    m++;
    id++;
    f++;
  }
}

void CModuleMr3::UseCamera(Camera *c) { gViewMatrix = &c->m_viewRot; }

/* v moved by CollProbeFloor; when it hit (bit 1), pushed back out along the
 * normal, flat. */
int CollSlide(void *o, Vector3 *v, CollPos *c) {
  Vector3 d;
  Vector3 n;
  Vector3 a;
  Vector3 b;
  Vector3 *pn = &n;
  Vector3 *pa;
  Vector3 *pb;
  int r;

  d = *v;
  r = CollProbeFloor(o, &d, c, pn);
  if (r & 2) {
    d -= *v;
    pa = &a;
    pb = &b;
    pb->SetMul(d.Dot(*pn), *pn);
    pa->SetDiv(*pb, 0x1000);
    a.vy = 0;
    *v += *pa;
  }
  return r;
}

// A point, with an empty constructor
struct P31 {
  Vector3 v;

  P31() {}
};
extern "C" {
// A probe's offset, in 256ths
struct ProbeOffset {
  signed char x, y, z;
};
/* The start of the file's .data (0x800C66EC): the probes' offsets, the race
 * kinds' flags by track and a level pointer chunk_27, 28, 36c, 69 and 71 read.
 * The two tables are const: their reads are unchanging, so sched2 may move
 * them over stores (CollProbeFloor), and at the file's -G5956 they are small
 * data all the same, so they stay in this file's data */
extern const ProbeOffset gCamProbeOffsets[5] = {
    {0, -11, 0}, {8, 0, 8}, {-8, 0, 8}, {-8, 0, -8}, {8, 0, -8}};
extern const signed char D_800C66FC[20] = {0, 0, 0, 0, 1, 1, 0, 1, 1, 1,
                                           1, 1, 1, 1, 1, 1, 1, 1, 0, 0};
TrackList *gTrackList = 0;
// collision.h's, on its face as the char * it's read through
void VecFromAngle(void *e, Vector3 *out, int shift);
}

/* v kept on the floor: five probes around it walked to their cells; bit 0 when
 * the centre one is under the floor (v raised to it), bit 1 when a side one hit
 * a wall (v moved to the nearest, n its plane). What makes it match: the
 * tables const (the race kind's flag and the second loop's offsets are
 * unchanging reads, which sched2 lifts over the spill stores and over d's and
 * found's), VecSubTo declared void (its v0 set no longer blocks d.vz's
 * register), the walkers' array a class with its constructor and destructor
 * (the loops are GCC's), the copies field by field (a block move takes $t7-$t9
 * as spill registers, the original reloads everything through $t6), the
 * constant 1 tested (a pseudo that reload rematerialises), separate counters
 * for the loops, min and found declared in the second's block. */
int CollProbeFloor(void *o, Vector3 *v, CollPos *c, Vector3 *n) {
  int hit[5];
  P31 pos[5];
  CollPos w[5];
  Vector3 best;
  Vector3 d;
  int on;
  int r;
  int i;
  int y;
  int one;
  int j;

  r = 0;
  one = 1;
  on = D_800C66FC[gGameState.m_track];
  for (i = 0; i < 5; i++) {
    int k;

    pos[i].v.Set(*v);
    pos[i].v.vx += gCamProbeOffsets[i].x << 8;
    pos[i].v.vy += gCamProbeOffsets[i].y << 8;
    pos[i].v.vz += gCamProbeOffsets[i].z << 8;
    w[i].CopyFrom(c);
    k = w[i].Move(&pos[i].v);
    hit[i] = k >= 0;
    if (k >= 0) {
      VecFromAngle(&w[i].m_face->m_edges[k], &w[i].m_14, 12);
    }
  }
  if (one) {
    int h;

    y = pos[0].v.vy;
    h = w[0].m_face->Height(&w[0].m_pos, 0);
    if (y < h) {
      r = 1;
      v->vy += h - y;
    }
  }

  if (on) {
    u32 min;
    int found;
    min = (u32)-1;
    found = 0;
    for (j = 1; j < 5; j++) {
      if (hit[j]) {
        u32 l;
        signed char ox = gCamProbeOffsets[j].x;
        signed char oz = gCamProbeOffsets[j].z;

        found = 1;
        d.vx = w[j].m_pos.vx - (ox << 8);
        d.vy = v->vy;
        d.vz = w[j].m_pos.vz - (oz << 8);
        Vector3 t = d - c->m_pos;
        l = t.ExactLength();
        if (l < min) {
          min = l;
          best.Set(d);
          if (n) {
            n->Set(w[j].m_14);
          }
        }
      }
    }
    if (found) {
      r |= 2;
      v->vx = best.vx;
      v->vz = best.vz;
    }
  }
  return r;
}

int CameraKeepClear(void *a, Camera *b, CollPos *c) {
  return CollSlide(a, &b->m_pos, c);
}

// The bodies of the inlines called above: their copies end the file
#include "langimg/race.h"
#include "langimg/vecmath_late.h"
