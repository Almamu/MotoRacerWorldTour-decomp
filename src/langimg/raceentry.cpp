#include "common.h"
#include "langimg/bike.h"
#include "langimg/cockpit.h"
#include "langimg/display.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "mulshift.h"
#include <libgte.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

/* A race entry's cockpit, mode, team, box and path (RaceEntry), after the
 * race's file (race.cpp), and the file's data at its end
 * (docs/matching/issue-32-langimg-chunk31.md). */

extern short gBoxCornerChannels[8]; // the channels at the box's corners

void RaceEntry::SetCockpit(CModuleMr3 *module) {
  if (Kind() == RaceEntry::KIND_PLAYER) {
    m_cockpit = module->m_cockpit;
  }
}

void RaceEntry::SetMode(int mode) { m_flagBytes[1] = mode; }

void RaceEntry::ClearState() {
  m_unused18B = 0;
  m_horn = 0;
  m_startTrack = -1;
  m_topSpeed = 0;
  m_curPose = 0;
  m_crashPosKept = 0;
}

void RaceEntry::SetTeam(int team) {
  m_team = team;
  if (team == TEAM_NONE) {
    m_name = 0;
    m_recordName = 0;
  } else {
    m_name = gTeams[team].m_name;
    m_recordName = gTeams[team].m_initials;
  }
}

void RaceEntry::UpdateCockpit() {
  if (m_cockpitView) {
    ((Cockpit *)m_cockpit)->Update(this);
  }
}

// A vector turned by a matrix and moved by its translation, whose address is
// taken after the turn (into *translation, for the caller's later uses)
inline void Matrix::TurnAndMove(Vector3 **translation, Vector3 *in,
                                Vector3 *moved, Vector3 *out) {
  Rotate(in, moved);
  *translation = (Vector3 *)t;
  *moved += *(*translation);
  out->Set(*moved);
}

// The model's frame: the basis transposed (into this), times its matrix
// rotation (its translation translation) into modelFrame
inline void Matrix::ModelFrame(Matrix *basis, Matrix *rotation,
                               Matrix *modelFrame, Vector3 *translation) {
  Inverse(basis);
  Mul(rotation, modelFrame);
  translation->RotateGte((Vector3 *)modelFrame->t);
  *((Vector3 *)modelFrame->t) += *((Vector3 *)t);
}

// A corner put in the frame (into point) and added to the box boxLo..boxHi
inline void Matrix::AddCorner(Vector3 *corner, Vector3 *point, Vector3 *boxLo,
                              Vector3 *boxHi) {
  Rotate(corner, point);
  *point += *((Vector3 *)t);
  boxLo->Min(*point);
  boxHi->Max(*point);
}

/* A bike's box from its model's eight corners, put in the frame of its forward
 * and up vectors; out gets that frame. The corner table is a scalar for its
 * address's one register ($s5), set after the first call, and the translation's
 * address is taken inside the first turn, after its call, as the original's. */
void RaceEntry::Box(Matrix *out, int pad) {
  int unused[16] UNUSED;
  int i;
  short *channel;
  Matrix rotation;
  Vector3 *translation;
  Vector3 forward, up, side, point;
  Matrix basis, modelFrame, inverse;
  Vector3 *boxLo, *boxHi, *upRef, *pointRef, *sideRef;
  Matrix *riderMatrix;
  int shift;

  rotation = m_crash.m_riderMatrix;
  rotation.t[0] = rotation.t[1] = rotation.t[2] = 0;
  // from the model's channel 3 to its channel 10 (the rider's model's; their
  // parts aren't named)
  forward.SetDiff(m_anim.m_chans[10].m_pos, m_anim.m_chans[3].m_pos);
  i = 0;
  channel = gBoxCornerChannels;
  rotation.TurnAndMove(&translation, &forward, &up, &forward);
  forward.vy = 0;
  forward.Normalize();
  upRef = &up;
  up.vx = 0;
  upRef->vy = ONE;
  up.vz = 0;
  pointRef = &point;
  sideRef = &side;
  pointRef->SetCross(forward, *upRef);
  sideRef->SetShr(*pointRef, 12); // the product of two 4.12s back to 4.12
  basis.m[0][0] = side.vx;
  basis.m[0][1] = up.vx;
  basis.m[0][2] = forward.vx;
  basis.m[1][0] = side.vy;
  basis.m[1][1] = up.vy;
  basis.m[1][2] = forward.vy;
  basis.m[2][0] = side.vz;
  basis.m[2][1] = up.vz;
  basis.m[2][2] = forward.vz;
  basis.t[0] = 0;
  basis.t[1] = 0;
  basis.t[2] = 0;
  inverse.ModelFrame(&basis, &rotation, &modelFrame, translation);
  boxLo = &m_riderLo;
  boxHi = &m_riderHi;
  // empty: the lowest corner from the largest int, the highest from the least
  boxLo->SetAll(0x7FFFFFFF);
  boxHi->SetAll(0x80000000);
  for (; i < 8; channel++, i++) {
    modelFrame.AddCorner(&m_anim.m_chans[*channel].m_pos, &point, boxLo, boxHi);
  }
  *out = basis;
  riderMatrix = &m_crash.m_riderMatrix;
  {
    int tx = riderMatrix->t[0];
    int ty = riderMatrix->t[1];
    int tz = riderMatrix->t[2];

    out->t[0] = tx;
    out->t[1] = ty;
    out->t[2] = tz;
    point.vx = tx;
    point.vy = ty;
    point.vz = tz;
  }
  // the model's coordinates (m_shift bits of fraction) to 4.12
  shift = 12 - m_anim.m_model->m_shift;
  *boxLo <<= shift;
  *boxHi <<= shift;
  m_riderLo.vx -= pad;
  m_riderLo.vy -= pad;
  m_riderLo.vz -= pad;
  m_riderHi.vx += pad;
  m_riderHi.vy += pad;
  m_riderHi.vz += pad;
}

void RaceEntry::SetPath(RacePath *path) {
  m_bestCheckpoint = 0;
  m_checkpoint = 0;
  m_startPos.Set(m_bike->m_pos);
  m_startAngles = m_bike->m_angles;
  m_path = path;
  m_penalties = 0;
  m_penaltyOn = 1;
}

/* The end of the file's .data (0x800C6724): the channels at the box's corners,
 * a string nothing reads and a table nothing reads by name */
short gBoxCornerChannels[8] = {3, 10, 27, 28, 29, 30, 5, 7};
char gPathJoinFormat[] = "%s\\%s";
short gUnreadOffsets[16] = {0x100, 0x138, 0x13C, 0x140, 0x144, 0x148,
                            0x14C, 0x150, 0x154, 0x170, 0x11C, 0x120,
                            0x124, 0x128, 0x12C, 0x130};
