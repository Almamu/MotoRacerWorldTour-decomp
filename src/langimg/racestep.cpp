#include "common.h"
#include "langimg/bike.h"
#include "langimg/bikesound.h"
#include "langimg/display.h"
#include "langimg/gamestate.h"
#include "langimg/mr3.h"
#include "langimg/particle.h"
#include "langimg/race.h"
#include "langimg/racehud.h"
#include "langimg/replay.h"
#include "langimg/rumble.h"
#include "langimg/scenesound.h"
#include "langimg/seq.h"
#include "langimg/sfx.h"
#include "langimg/skidmark.h"
#include "langimg/spadstack.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/traffic.h"
#include "langimg/vecmath.h"
#include <libgte.h>
#include <stdlib.h>

/* The game's code built with GCC 2.91.66: more of the race
 * (docs/matching/issue-36-langimg-chunk35.md). */

extern "C" {}

// A bike back at the start, with racer n's times cleared
static inline void RestartRacer(CModuleMr3 *o, RaceEntry *b, TrackSections *t,
                                int n) {
  int j;

  b->SetMode(RaceEntry::MODE_RUNNING);
  b->m_nextGate = 1;
  if (t->m_lastGate <= 0) {
    b->m_nextGate = 0;
  }
  b->m_lap = 0;
  b->m_time = 0;
  for (j = 0; j < 8; j++) {
    u32 *tt = o->m_race->m_lapTimes[n];

    tt[j] = (u32)-1;
  }
  for (j = 0; j < 8; j++) {
    // The race's address moved j splits along, then row n of that: the original
    // adds j * 8 to the race and then the row's base (0x1E8 / 0x1A8). Through
    // m_1A8[n][j] GCC adds the base first; written as one sum, CSE folds the
    // base into the stores' offsets.
    RaceSplit *q = (RaceSplit *)(j * 8 + (int)o->m_race);

    q = ((Race *)q)->m_splits[n];
    q->m_time = -1;
    q->m_lap = 0;
  }
}

// The race restarted (and the ghost kept, in a ghost race); with the cheat, the
// last lap's time shown. The -1 test kept in an if of its own (GCC folds tm > 0
// && tm != -1 to the first test).
void CModuleMr3::LapRestart(int k, RaceEntry *b) {
  TrackSections *t = &m_race->m_sections;

  if (m_race->m_mode == Race::MODE_TRAINING_SHADOW) {
    RaceEntry *c;

    KeepGhost();
    ShowGhost();
    gMr3PlaybackPath.Rewind();
    gMr3RecordingPath.Clear();
    c = RaceGetEntry(m_race, m_race->m_kind3Entries[0]);
    b->m_toLine = 0;
    b->m_pointsRun = 0;
    c->m_toLine = 0;
    c->m_pointsRun = 0;
    RestartRacer(this, c, t, 1);
    c->m_pt = m_race->m_sections.m_gates[0].m_pt;
    c->m_sec = m_race->m_sections.m_gates[0].m_sec;
    c->m_startTrack = -1;
    c->m_bike->m_pos.Set(b->m_bike->m_pos);
    c->m_bike->m_lastPos.Set(c->m_bike->m_pos);
    c->m_bike->PlaceColl((CollSurface *)m_coll);
    m_script->Set(0, Mr3ScriptStep::KIND_WAIT, 5000, 0, 0);
    m_script->Set(1, Mr3ScriptStep::KIND_HIDE_PLACES, -1, 0, 0);
    m_script->Start(this, 0);
  }
  if (gGameState.m_cheats & (1 << GameState::CHEAT_TIMERS)) {
    int lap = b->m_lap;

    if (lap == 1) {
      int tm = m_race->m_lapTimes[k][0];

      if (tm > 0) {
        if (tm != -1) {
          char buf[16];

          TimeToStr(buf, tm, 0);
          Message(buf, 12000, b->m_index, lap, 0xFFFF, -1);
        }
      }
    }
  }
  RestartRacer(this, b, t, 0);
}

/* A gate passed: its time and lap stored, then, with f, the gap to the racer
 * one place ahead kept in the hooked racer's pair and shown. other, the racer
 * at the other end of the gap, is also the place passed to RaceGap::SetTime
 * (group D29): it then prefers the argument's $a3, which it holds from its -1
 * on, as the original's (where the -1 tests compare with it), and the lap and j
 * take $t2 and $t1. */
void CModuleMr3::EntryGateTime(int k, RaceEntry *b, int g, int f) {
  Mr3Pair *gp;
  RaceSplit *e = &m_race->m_splits[k][g];
  u32 now = b->m_time;
  int lap, who, other;
  u32 dt;

  e->m_time = now;
  lap = b->m_lap;
  e->m_lap = lap;
  if (f) {
    other = -1;
    who = b->m_index;
    gp = 0;
    if (who != -1) {
      if (m_race->m_placeOf[k] > 0) {
        int j = m_race->m_byPlace[m_race->m_placeOf[k] - 1];
        RaceSplit *q = &m_race->m_splits[j][g];
        u32 t = q->m_time;

        if (t != (u32)-1 && q->m_lap == lap) {
          other = j;
          gp = &m_gaps[who];
          gp->m_behind = other;
          {
            int p2 = m_race->m_placeOf[gp->m_behind];

            gp->m_behindPlace = p2;
          }
          gp->m_behindTime = q->m_time;
          gp->m_ahead = k;
          {
            int p3 = m_race->m_placeOf[gp->m_ahead];

            gp->m_aheadPlace = p3;
          }
          dt = t - now;
          gp->m_aheadTime = e->m_time;
        }
      }
    } else if (m_race->m_placeOf[k] > 0) {
      int j = m_race->m_byPlace[m_race->m_placeOf[k] - 1];
      int w = RaceGetEntry(m_race, j)->m_index;

      if (w != -1) {
        RaceSplit *q = &m_race->m_splits[j][g];
        u32 t = q->m_time;

        if (t != (u32)-1 && q->m_lap == lap) {
          who = w;
          gp = &m_gaps[who];
          gp->m_behind = j;
          {
            int p2 = m_race->m_placeOf[gp->m_behind];

            gp->m_behindPlace = p2;
          }
          other = k;
          gp->m_behindTime = q->m_time;
          gp->m_ahead = other;
          {
            int p3 = m_race->m_placeOf[gp->m_ahead];

            gp->m_aheadPlace = p3;
          }
          dt = now - t;
          gp->m_aheadTime = e->m_time;
        }
      }
    }
    if (other != -1) {
      u32 t8 = gp->m_aheadTime;

      if (t8 < gp->m_behindTime) {
        int x = gp->m_behind;

        gp->m_behind = t8;
        gp->m_aheadTime = x;
      }
      if (!m_replaying) {
        other = m_race->m_placeOf[other] +
                '1'; // the place, as the call's character
        if (gRaceGap) {
          ((RaceGap *)gRaceGap)->SetTime(who, dt, other);
        }
      } else {
        int x = 0;

        if ((u32)(m_race->m_settings->m_discipline -
                  RaceSettings::DISCIPLINE_MOTOCROSS) < 3 &&
            gGameState.m_track != 14) {
          x = gGameState.m_track != 15;
        }
        m_gameMenu->ShowCaption("Replay_DifPilot", 5000, 1, (int)gp, 0, x);
      }
    }
  }
}

int CModuleMr3::RaceStart() {
  int i, j;
  RaceEntry *b = m_race->m_entries;

  for (i = 0; i < 5; b++, i++) {
    if (((u32)b->m_flags >> 6) & 1) {
      b->SetMode(RaceEntry::MODE_RUNNING);
      b->m_time = 0;
      b->m_lap = -1;
      if (m_race->m_settings->m_gridLap ||
          (m_race->m_mode & Race::MODES_STUNTS)) {
        b->m_lap = 0;
      }
      for (j = 0; j < 8; j++) {
        m_race->m_lapTimes[i][j] = (u32)-1;
      }
      for (j = 0; j < 8; j++) {
        m_race->m_splits[i][j].Clear();
      }
    }
  }
  m_seqs->Reset(5);
  m_seqs->Reset(6);
  m_seqs->Reset(7);
  if (m_steps->m_seqs[9]) {
    m_steps->m_seqs[9]->Start(1, 0, -1);
  }
  m_race->m_hudRedraw = 1;
  m_steps->m_17 = 1;
  if (m_race->m_mode & Race::MODES_GHOST) {
    gMr3PlaybackPath.Rewind();
    gMr3RecordingPath.Clear();
  }
  return 1;
}

void CModuleMr3::RestartSounds() { SfxRestartRace(); }

// A unit vector turned by the matrix and moved by its translation
static inline void TransformAxis(Matrix *m, Vector3 *tr, Vector3 *u, Vector3 *w,
                                 Vector3 *out) {
  m->Rotate(u, w);
  *w += *tr;
  out->Set(*w);
}

// The matrix's translation through a pointer local declared in a block around
// the two axes: the original spills it to a slot of its own after the matrix's
// and the first vector's (as (Vector3 *)m.t GCC kept it as the matrix plus
// 0x14; declared at the loop's top, its slot came first).
void CModuleMr3::SoundsUpdate(int all) {
  int n = 1;
  int i;

  if ((u32)(gDisplayTable.GetDisplay(m_display)->m_screens.m_layout - 2) < 2) {
    n = 2;
  }
  for (i = 0; i < n; i++) {
    Camera *ob = m_cameras[i];
    Vector3 pos, a, b, c;
    Matrix m;
    Vector3 w, u, t;

    if (!ob) {
      continue;
    }
    m = ob->m_inverse;
    pos.Set(ob->m_pos);
    a.Set(ob->m_speed);
    u.Set(0, 0, 0x1000);
    {
      Vector3 *tr = (Vector3 *)m.t;

      TransformAxis(&m, tr, &u, &w, &b);
      t.Set(0, 0x1000, 0);
      TransformAxis(&m, tr, &t, &w, &c);
    }
    SfxSetListener(i, &pos, &a, &b, &c);
    SceneSoundUpdate(i, ob);
    if (all) {
      int j;
      RaceEntry *p = m_race->m_entries;

      for (j = 0; j < 5; j++, p++) {
        if (((u32)p->m_flags >> 6) & 1) {
          int d;

          w.SetDiff(p->m_bike->m_pos, pos);
          d = w.Length();
          if (n == 1 || (n == 2 && i == j)) {
            SfxBikeUpdate(j, p, d);
          }
        }
      }
    }
  }
}

// The squared distance between two vectors, each axis in 64ths and clamped to
// 0x6882 so the sum can't overflow. dy's square in a variable of its own (t):
// squared in place it took another register.
int RaceDistanceSq(Vector3 *a, Vector3 *b) {
  int dx = a->vx;
  int dy = a->vy;
  int dz = a->vz;
  int r, t;

  dx -= b->vx;
  dy -= b->vy;
  dz -= b->vz;

  dx = Abs(dx);
  dx >>= 6;
  if (dx > 0x6882) {
    dx = 0x6882;
  }
  r = dx * dx;
  dy = Abs(dy);
  dy >>= 6;
  if (dy > 0x6882) {
    dy = 0x6882;
  }
  t = dy * dy;
  dz = Abs(dz);
  dz >>= 6;
  if (dz > 0x6882) {
    dz = 0x6882;
  }
  dz *= dz;
  return r + t + dz;
}

/* The bikes' collisions, pair by pair. RaceEntry::Bump takes the other bike's
 * model itself as a fourth argument, after its two vectors. */
void CModuleMr3::Collide() {
  int i, k;
  RaceEntry *b, *a;

  b = m_race->m_entries;
  for (i = 0; i < 5; i++, b++) {
    if (((u32)b->m_flags >> 6) & 1) {
      b->ClearHits();
      if (b->m_bike->m_human) {
        ((CobjetMotoHumain *)b->m_bike)->m_inSlipstream = 0;
      }
    }
  }
  a = m_race->m_entries;
  for (k = 0; k < 4; k++, a++) {
    if ((((u32)a->m_flags >> 6) & 1) &&
        (int)(a->m_flags << 26) >> 27 != RaceEntry::KIND_GHOST) {
      for (i = k + 1, b = &m_race->m_entries[i]; i < 5; i++, b++) {
        if ((((u32)b->m_flags >> 6) & 1) &&
            (int)(b->m_flags << 26) >> 27 != RaceEntry::KIND_GHOST) {
          MotoBase *p = a->m_bike;
          MotoBase *q = b->m_bike;

          if (!m_track->HasGates() || a->Near(b, m_track, 5)) {
            int d = RaceDistanceSq(&p->m_pos, &q->m_pos);

            if (d < 0x1000) {
              a->AddHit(i);
              b->AddHit(k);
            }
            if (p->m_human || q->m_human) {
              Slipstream(a, b, d);
            }
          }
        }
      }
    }
  }
  b = m_race->m_entries;
  for (i = 0; i < 5; i++, b++) {
    if (((u32)b->m_flags >> 6) & 1) {
      ((Traffic *)m_traffic)->Collide(b);
    }
  }
  b = m_race->m_entries;
  for (i = 0; i < 5; i++, b++) {
    if ((((u32)b->m_flags >> 6) & 1) && b->HasHits()) {
      int k = b->TakeHit();

      if (k != -1) {
        MotoBase *m = (MotoBase *)m_race->m_entries[k].m_bike;

        if (!b->m_crashing && !m_race->m_entries[k].m_crashing) {
          b->Bump(&m->m_pos, &m->m_baseVelocity, m);
        }
      }
    }
  }
}

void CModuleMr3::Slipstream(RaceEntry *a, RaceEntry *b, int d) {
  if (d <= 0x31000) {
    CobjetMotoHumain *p = (CobjetMotoHumain *)a->m_bike;

    if (!p->m_human) {
      RaceEntry *t = a;

      a = b;
      b = t;
      p = (CobjetMotoHumain *)a->m_bike;
    }
    p->Slipstream((CobjetMotoHumain *)b->m_bike, 1);
  }
}

// The sounds by kind: the skid's (only the first read), then the engine's by
// the bike's kind
int D_800C68BC[8] = {0, -1, -1, -1, -1, -1, -1, -1};
int D_800C68DC[8] = {0, 2, 10, 10, -1, -1, -1, -1};

/* The bikes' sounds and smoke: a crash's sound, the skid when braking hard (by
 * the race's kind), the smoke behind, and the engine by its revs. */
// d: (0, 0, -0x1000) turned by e into r, plus r's translation (zeroed). The two
// turns take their slots from two forms: the first block's r and e at 0x48 and
// 0x68 with z (0x70) the inline's, which stays allocated, so the second block's
// r and z go to 0x80 and 0xA0.
static inline void ForwardOfAngles(Matrix *r, SVECTOR *e, Vector3 *d) {
  Vector3 z;

  r->Rotation(e);
  r->t[0] = r->t[1] = r->t[2] = 0;
  z.Set(0, 0, -0x1000);
  r->Rotate(&z, d);
  *d += *((Vector3 *)r->t);
}
// The same with r the inline's own (the second block's form)
static inline void ForwardOfAnglesLocal(SVECTOR *e, Vector3 *d) {
  Matrix r;
  Vector3 z;

  r.Rotation(e);
  r.t[0] = r.t[1] = r.t[2] = 0;
  z.Set(0, 0, -0x1000);
  r.Rotate(&z, d);
  *d += *((Vector3 *)r.t);
}
// |x| as the original's sra, xor, subu (__builtin_abs branches)
static inline int AbsXor(int x) {
  int s = x >> 31;

  return (x ^ s) - s;
}
void CModuleMr3::BikeEffects() {
  int i;
  RaceEntry *b;

  for (i = 0, b = m_race->m_entries; i < 5; b++, i++) {
    MotoBase *m;
    Matrix *mat;
    int kind;
    int f;
    int rev;
    int dr;
    Vector3 *pos;
    Vector3 *vel;
    Vector3 *ang;
    Vector3 a; // 0x18
    Vector3 c; // 0x28
    Vector3 d; // 0x38

    if (((u32)b->m_flags >> 6) & 1) {
      m = b->m_bike;
      mat = m->m_matp;
      kind = m->RearSurface() & 7;
      if (b->m_crashStart) {
        int id;

        a.Set(0, 0x1000, 0);
        // m_58 tested twice: the original's second test (bnez) after the 5
        id = m->m_motorKind ? 5 : 6;
        if (m->m_motorKind || kind == 1) {
          gParticles.Emit(id, &m->m_pos, &m->m_pos, &a, 0x1000);
        }
      }
      if (b->m_crashing) {
        continue;
      }
      f = m->m_onGround;
      c.Set(0, 0, 0x1800);
      mat->Rotate(&c, &a);
      a += *((Vector3 *)mat->t);
      {
        Matrix r;
        SVECTOR e;

        e.vx = 0x155;
        e.vy = 0;
        e.vz = 0;
        ForwardOfAngles(&r, &e, &d);
      }
      c.Set(d);
      mat->Rotate(&c, &c);
      rev = m->m_forwardSpeed;
      // The address in a local declared after `pos` and `vel`, set here: its
      // spill slot (0xBC) then comes before `mat->t`'s (0xC0), as the
      // original's.
      ang = &m->m_forwardAxis;
      // dr before the call, as the original (its subu in the call's delay slot)
      dr = rev - m->m_lastForwardSpeed;
      d.SetNeg(*ang);
      c.Set(d);
      pos = &m->m_rearPos;
      vel = &m->m_lastRearPos;
      if (m->m_braking && (f & 2)) {
        switch (m_race->m_settings->m_discipline) {
        case RaceSettings::DISCIPLINE_MOTOCROSS:
        case RaceSettings::DISCIPLINE_SUPERCROSS:
        case RaceSettings::DISCIPLINE_FREESTYLE:
          // A workaround: the do { } while (0) weighs this use of dr as a
          // loop's, so dr's priority (3 * 10 / 73) beats b's (4 * 29 / 327) and
          // dr takes $s5 before b, as the original. Without it b takes $s5 (11
          // off).
          do {
            if (dr < -0x800) {
              gParticles.Emit(4, pos, vel, &c, rev + 0x333);
            }
          } while (0);
          break;
        case RaceSettings::DISCIPLINE_SPEED:
        case 4:
        case RaceSettings::DISCIPLINE_DRAGSTER:
        case RaceSettings::DISCIPLINE_TRAFFIC:
          if (dr < -0x1000 && !kind) {
            int s = D_800C68BC[0];

            // The original's dead `andi $v0, $v0, 0x3` after the call: two
            // identical arms that jump2 cross-jumps (a workaround; the source's
            // arms presumably differed).
            if (rand() & 3) {
              gParticles.Emit(s, pos, vel, &c, rev);
            } else {
              gParticles.Emit(s, pos, vel, &c, rev);
            }
          }
          break;
        }
      }
      {
        SkidMarks *pl = gSkidMarks;

        if (pl->m_nodes) { // allocated
          if (!m->m_braking) {
            b->m_smoke = -1;
          } else if (!(f & 2) || !(dr < -0x333)) {
            b->m_smoke = -1;
          } else {
            int c = b->m_53C;
            Matrix *mm = m->m_matp;

            if (m->m_wasBraking && b->m_smoke != -1) {
              if (AbsXor(pos->vy - vel->vy) >= 0x334) {
                b->m_smoke = -1;
              } else {
                b->m_smoke = pl->Add(b->m_smoke, (int)mm, pos, c);
              }
            } else {
              b->m_smoke = pl->Start((int)mm, pos, c);
            }
          }
        }
      }
      if (f & 2) {
        int s;
        int g;
        int v;
        Vector3 h; // 0x48
        Vector3 k; // 0x58
        int top;

        // m_wheelSpeed read before s's clamp into its own value: the
        // subtraction on both sides of the branch (one in the delay slot), g in
        // $s3
        s = m->m_forwardSpeed;
        top = m->m_wheelSpeed;
        if (s < 0) {
          s = 0;
        }
        g = top - s;
        v = g < 0 ? 0 : g;
        if (m->m_motorKind) {
          if (v < s) {
            v = s;
          }
        } else {
          v >>= 2;
        }
        v >>= 4;
        if (!(u8)m->m_motorKind && !kind) {
          v >>= 9;
        }
        if (v <= 0) {
          continue;
        }
        h.Set(0, 0, 0x1800);
        mat->Apply(&h, &d);
        {
          SVECTOR e;

          e.vx = 0x155;
          e.vy = 0;
          e.vz = 0;
          ForwardOfAnglesLocal(&e, &k);
        }
        h.Set(k);
        mat->Rotate(&h, &h);
        switch (m_race->m_settings->m_discipline) {
        case RaceSettings::DISCIPLINE_MOTOCROSS:
        case RaceSettings::DISCIPLINE_SUPERCROSS:
        case RaceSettings::DISCIPLINE_FREESTYLE:
          k.SetNeg(*ang);
          h.Set(k);
          if (g > 0x2000) {
            gParticles.Emit(4, pos, vel, &h, s);
          }
          gParticles.Emit(9, pos, vel, &h, s);
          break;
        case RaceSettings::DISCIPLINE_SPEED:
        case 4:
        case RaceSettings::DISCIPLINE_DRAGSTER:
        case RaceSettings::DISCIPLINE_TRAFFIC: {
          int id = D_800C68DC[kind];

          if (id < 0) {
            continue;
          }
          s = (rand() & 0xFFF) + 0x800;
          gParticles.Emit(id, pos, vel, &h, s);
          break;
        }
        }
      }
    }
  }
}

extern "C" {
extern s8 D_800C5E09;
}

/* The race's frame: the camera, then the bikes' updates in turn, several on the
 * scratchpad's stack. */
int CModuleMr3::BikesFrame() {
  int pl = m_race->m_humanEntries[0];

  SPAD_STACK(0x1F8003F8);
  m_track->Update((CModuleMr3 *)this);
  SPAD_STACK_END();
  {
    int i;
    RaceEntry *b;

    for (i = 0, b = m_race->m_entries; i < 5; b++, i++) {
      if (((u32)b->m_flags >> 6) & 1) {
        b->m_crashStart = 0;
        b->m_putBack = 0;
        if (b->m_crashDone) {
          b->m_crashDone = 0;
          b->m_putBack = 1;
          b->CrashEnd();
        }
      }
    }
  }
  if (!(m_race->m_mode & (Race::MODES_STUNTS | Race::MODE_TRAINING))) {
    UpdatePlaces();
  }
  SPAD_STACK(0x1F8003F8);
  AiFrame();
  SPAD_STACK_END();
  {
    int i;
    RaceEntry *b;

    for (i = 0, b = m_race->m_entries; i < 5; b++, i++) {
      if ((((u32)b->m_flags >> 6) & 1) && !b->m_crashing) {
        SPAD_STACK(0x1F8003F8);
        RaceEntryStep(b);
        SPAD_STACK_END();
      }
    }
  }
  {
    Race *r = m_race;

    if (!(r->m_mode & Race::MODES_STUNTS)) {
      {
        int i;
        RaceEntry *b;

        for (i = 0, b = r->m_entries; i < 5; b++, i++) {
          if (((u32)b->m_flags >> 6) & 1) {
            EntryFollowTrack(i, b);
          }
        }
      }
    }
  }
  {
    int i;
    RaceEntry *b;

    for (i = 0, b = m_race->m_entries; i < 5; b++, i++) {
      if (((u32)b->m_flags >> 6) & 1) {
        int t = b->m_bike->Speed();

        if (b->m_topSpeed < t) {
          b->m_topSpeed = t;
          if (b->m_index != -1) {
            m_race->m_topSpeedTime[b->m_index] = gTimer.m_now.m_t;
            m_race->m_topSpeedShown[b->m_index] = -1;
          }
        }
        EntryAddTime(i);
      }
    }
  }
  {
    Race *r = m_race;

    if (!(r->m_mode & Race::MODES_STUNTS)) {
      {
        int i;
        RaceEntry *b;

        for (i = 0, b = r->m_entries; i < 5; b++, i++) {
          if ((((u32)b->m_flags >> 6) & 1) &&
              (b->m_flagBytes[1] < RaceEntry::MODE_ARRIVED ||
               b->m_flagBytes[1] > RaceEntry::MODE_ELIMINATED)) {
            EntryPassGate(i, b);
          }
        }
      }
    }
  }
  {
    int i;
    RaceEntry *b;

    for (i = 0, b = m_race->m_entries; i < 5; b++, i++) {
      if (((u32)b->m_flags >> 6) & 1) {
        SPAD_STACK(0x1F8003F8);
        b->Animate(m_lods->m_poses);
        SPAD_STACK_END();
        if (i == pl && !m_replaying) {
          if (b->m_trickState) {
            m_replayInput->AddEvent(4, b->m_trick);
          } else if (b->m_trickPoints > 0) {
            m_replayInput->AddEvent(6, b->m_trickPoints);
          }
        }
        b->m_pointsToAdd += b->m_trickPoints;
        b->m_trickPoints = 0;
        if (b->m_pointsToAdd > 0) {
          if (b->m_pointsToAdd > 100) {
            b->m_points += 10;
            b->m_pointsToAdd -= 10;
          } else if (b->m_pointsToAdd > 50) {
            b->m_points += 5;
            b->m_pointsToAdd -= 5;
          } else if (b->m_pointsToAdd > 30) {
            b->m_points += 2;
            b->m_pointsToAdd -= 2;
          } else {
            b->m_points += 1;
            b->m_pointsToAdd -= 1;
          }
        }
      }
    }
  }
  {
    int i;
    RaceEntry *b;

    for (i = 0, b = m_race->m_entries; i < 5; b++, i++) {
      if (((u32)b->m_flags >> 6) & 1) {
        if (i == pl && D_800C5E09) {
          D_800C5E09 = 0;
          b->m_crashStart = 1;
        }
        if (b->m_crashing && b->m_bike->m_human) {
          ((CobjetMotoHumain *)b->m_bike)->CrashedStep();
        }
        if (b->m_crashStart && i == pl && !m_replaying) {
          m_replayInput->AddEvent(2, 0);
        }
        SPAD_STACK(0x1F8003F8);
        b->CrashStep((int)m_coll);
        SPAD_STACK_END();
      }
    }
  }
  SPAD_STACK(0x1F8003F8);
  BikeEffects();
  SPAD_STACK_END();
  {
    int i;
    RaceEntry *b;

    for (i = 0, b = m_race->m_entries; i < 5; b++, i++) {
      if (((u32)b->m_flags >> 6) & 1) {
        SPAD_STACK(0x1F8003F8);
        b->UpdateCockpit();
        SPAD_STACK_END();
      }
    }
  }
  SPAD_STACK(0x1F8003F8);
  Collide();
  SPAD_STACK_END();
  {
    int n = 0;

    {
      int i;
      RaceEntry *b;

      for (i = 0, b = m_race->m_entries; i < 5; b++, i++) {
        if (b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
          m_rumble.Update(n, b);
          n++;
        }
      }
    }
  }
  StartIdle();
  return 1;
}

int CModuleMr3::AiFrame() {
  Track *c = m_track;

  if (c->m_enabled) {
    RaceEntry *b = c->m_ringFirst->m_bike->m_racePos.m_next;

    if (b && (int)(b->m_flags << 26) >> 27 == RaceEntry::KIND_AI) {
      MotoAi *m = (MotoAi *)b->m_bike;
      int st, v;

      MotoAi::PickLane(m, c);
      MotoBase::AvoidBikes(c->m_ringFirst->m_bike, this);
      if (((Traffic *)m_traffic)->m_enabled) {
        int i;
        RaceEntry *p = m_race->m_entries;

        for (i = 0; i < 5; i++, p++) {
          if (p->m_bits.m_racing && p->m_bits.m_kind == RaceEntry::KIND_AI) {
            ((Traffic *)m_traffic)->Avoid(p->m_bike, c);
          }
        }
      }
      MotoAi::Behave(m, b, this, m_race->m_settings, c);
      st = m_race->m_kind;
      if (st == Race::STATE_OVER || st == Race::STATE_FINISHED ||
          st == Race::STATE_RACING || st == Race::STATE_REPLAYING) {
        v = 0xFF;
      } else {
        v = 0;
      }
      switch (b->m_flagBytes[1]) {
      case RaceEntry::MODE_NOT_STARTED:
        MotoAi::Speeds(m, 0, c);
        break;
      case RaceEntry::MODE_RUNNING:
        MotoAi::Speeds(m, v, c);
        break;
      case RaceEntry::MODE_ARRIVED:
      case RaceEntry::MODE_ELIMINATED:
        MotoAi::Speeds(m, v, c);
        break;
      default:
        break;
      }
      MotoAi::Steer(m, this);
      MotoAi::Ground(m, (CollSurface *)m_coll, this);
      MotoAi::Turn(m, this);
      MotoAi::Wheels(m);
      MotoAi::Lean(m, c);
    }
  }
  return 1;
}

/* The places after a step, and the text when the player's changes. */
void CModuleMr3::UpdatePlaces() {
  CModuleMr3 *o = this;
  int k = -1;
  int place = -1;
  int on = 0;

  if (!o->m_replaying) {
    if (o->m_race->m_mode & Race::MODES_ONE_PLAYER) {
      on = 1;
    }
  } else {
    o->m_lastPlace[0] = o->m_race->m_placeOf[o->m_playerEntry[0]];
  }
  if (on) {
    k = o->m_race->m_humanEntries[0];
    place = o->m_race->m_placeOf[k];
  }
  o->m_race->SortPlaces(o->m_replaying);
  if (place != -1 && on && o->m_race->m_placeOf[k] != place) {
    o->m_replayInput->AddEvent(1, o->m_race->m_placeOf[k]);
  }
  if (o->m_replaying) {
    Race *r = o->m_race;

    if ((u32)r->m_clock < (u32)(r->m_endClock * 5) / 6) {
      int i = o->m_playerEntry[0];
      int was = o->m_lastPlace[0];
      int now = r->m_placeOf[i];

      if (was >= 0 && now >= 0 && now != was) {
        if (was < now) {
          on = r->m_byPlace[was];
        } else {
          on = i;
        }
        if (gReplayCaptionEntry != on) {
          int f = 0;

          if ((u32)(r->m_settings->m_discipline -
                    RaceSettings::DISCIPLINE_MOTOCROSS) < 3 &&
              gGameState.m_track != 14) {
            f = gGameState.m_track != 15;
          }
          o->m_gameMenu->ShowCaption("Replay_Pilote", 3000, 0, on, 0, f);
          gReplayCaptionEntry = on;
        }
      }
    }
  }
}
