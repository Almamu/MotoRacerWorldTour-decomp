#include "common.h"
#include "langimg/bikesound.h"
#include "langimg/replay.h"
#include "langimg/scenesound.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgte.h>

/* The game's code built with GCC 2.91.66: the replay paths (ReplayPath*,
 * ReplayHist*, ...). One original file (docs/source_files.md): it starts after
 * the bike sounds' static initializer (_GLOBAL_.I.__9BikeSound), the old
 * chunk_46's (and chunk_47's) tail. No data of its own.
 * (docs/matching/issue-48-langimg-chunk47.md) */

/* Was chunk_47 (docs/matching/issue-48-langimg-chunk47.md) */

/* The file's data (0x800C8450): a word nothing reads. It comes after the bike
 * sounds' vtables, which end their file. */
int gReplayPathSpare = 0;

ReplayPath::ReplayPath() {
  m_stream.Clear();
  Reset(1);
  m_written = 0;
}

ReplayPath::~ReplayPath() {
  Free();
  m_stream.Free();
}

void ReplayPath::Alloc() {
  BitStream *stream = &m_stream;

  if (!stream->HasBuffer()) {
    stream->Alloc(REPLAY_PATH_BUFFER_SIZE, 0, 0, 0, 0);
  }
}

void ReplayPath::Free() {
  BitStream *stream = &m_stream;

  if (stream->HasBuffer()) {
    stream->Free();
  }
}

int ReplayPath::HasRoom() { return m_stream.Left() < REPLAY_PATH_MIN_ROOM; }

int ReplayPath::HasFrames() { return m_read < m_written - 1; }

ReplayPath *ReplayPath::Copy(ReplayPath *src) {
  int i;

  if (m_stream.HasBuffer() && src->m_stream.HasBuffer()) {
    m_stream.Copy(&src->m_stream);
    m_written = src->m_written;
    m_raceTime = src->m_raceTime;
    for (i = 0; i < REPLAY_PATH_MAX_LAPS; i++) {
      m_lapTimes[i] = src->m_lapTimes[i];
    }
    Rewind();
  }
  return this;
}

/* The frames written cleared. */
void ReplayPath::ClearWritten() { m_written = 0; }

void ReplayPath::Reset(int all) {
  Vector3 zero;
  int i;

  m_ticks = 0;
  m_read = 0;
  m_lastTime = 0;
  m_time = 0;
  m_step = 0;
  m_playTime = 0;
  zero.Zero();
  m_posHist.m_value.Copy(zero);
  m_posHist.m_diff.Set(m_posHist.m_value);
  zero.Zero();
  m_angHist.m_value.Copy(zero);
  m_angHist.m_diff.Set(m_angHist.m_value);
  if (all) {
    m_raceTime = REPLAY_PATH_NO_RACE_TIME;
    for (i = 0; i < REPLAY_PATH_MAX_LAPS; i++) {
      m_unused114 = -1;
    }
  }
}

void ReplayPath::Clear() {
  Reset(1);
  m_written = 0;
  m_stream.Open(BitStream::MODE_WRITE);
}

void ReplayPath::Rewind() {
  Reset(0);
  m_stream.Open(BitStream::MODE_READ);
}

/* A frame written: each part a bit (present or not), then its values (each
 * in the first of its widths that holds it, BitStream::WriteVar's; 0x20 the
 * whole word). */
void ReplayPath::WriteFrame(ReplayPathFrame *frame) {
  BitStream *stream = &m_stream;
  int has;

  has = frame->m_stepChange != 0;
  stream->Write(1, has);
  if (has) {
    stream->WriteVar(frame->m_stepChange, 4, 7, 0x20, BitStream::WIDTHS_END);
  }
  has = (frame->m_pos.vx | frame->m_pos.vy | frame->m_pos.vz |
         frame->m_angles.vx | frame->m_angles.vy | frame->m_angles.vz) != 0;
  stream->Write(1, has);
  if (has) {
    stream->WriteVar(frame->m_pos.vx, 4, 7, 10, 0x20, BitStream::WIDTHS_END);
    stream->WriteVar(frame->m_pos.vy, 4, 7, 10, 0x20, BitStream::WIDTHS_END);
    stream->WriteVar(frame->m_pos.vz, 4, 7, 10, 0x20, BitStream::WIDTHS_END);
    stream->WriteVar(frame->m_angles.vx, 3, 5, 7, 9, 0x20,
                     BitStream::WIDTHS_END);
    stream->WriteVar(frame->m_angles.vy, 3, 5, 7, 9, 0x20,
                     BitStream::WIDTHS_END);
    stream->WriteVar(frame->m_angles.vz, 3, 5, 7, 9, 0x20,
                     BitStream::WIDTHS_END);
  }
  m_written++;
}

/* A frame read back, its absent parts zero. */
void ReplayPath::ReadFrame(ReplayPathFrame *frame) {
  if (m_stream.Read(1)) {
    frame->m_stepChange = m_stream.ReadVar(4, 7, 0x20, BitStream::WIDTHS_END);
  } else {
    frame->m_stepChange = 0;
  }
  if (m_stream.Read(1)) {
    frame->m_pos.vx = m_stream.ReadVar(4, 7, 10, 0x20, BitStream::WIDTHS_END);
    frame->m_pos.vy = m_stream.ReadVar(4, 7, 10, 0x20, BitStream::WIDTHS_END);
    frame->m_pos.vz = m_stream.ReadVar(4, 7, 10, 0x20, BitStream::WIDTHS_END);
    frame->m_angles.vx =
        m_stream.ReadVar(3, 5, 7, 9, 0x20, BitStream::WIDTHS_END);
    frame->m_angles.vy =
        m_stream.ReadVar(3, 5, 7, 9, 0x20, BitStream::WIDTHS_END);
    frame->m_angles.vz =
        m_stream.ReadVar(3, 5, 7, 9, 0x20, BitStream::WIDTHS_END);
  } else {
    {
      Vector3 zero;

      zero.Zero();
      frame->m_pos.Set(zero);
    }
    {
      SVector zeroAngles;

      zeroAngles.Zero();
      frame->m_angles = zeroAngles;
    }
  }
  m_read++;
}

/* The replay's recorder, each tick: every third, the position (scaled) and
 * angle go through their histories and a frame of their changes is written. */
// The position's push is an inline (PushValue, ReplayHist::FromValue's body):
// the differences' temporary's address is then built anew at each call, as the
// original's, and the history's address kept in $s2. The frame's address in a
// pointer local set at the top of the block (pf) is kept in $s3 for the write,
// as the original's. The angle's copy reads the history's three words through
// an inline (lw from &o->m_70, the first folded) as the original. The old sum
// is pinned to the original's $t4 (group D23c): it is live across the angle's
// block move, so the move's scratch registers are $t5-$t7 and a fourth, unused,
// $s5, which the prologue saves, as the original's frame. As a pseudo it took
// $v1 (or $a2), the histories' words shifted a register and the stores came out
// in another order. ReplayHist::FromValue, inlined
inline void ReplayHist::PushValue(Vector3 *value) {
  m_last.Set(m_value);
  m_lastDiff.Set(m_diff);
  m_value.Set(*value);
  m_diff.Set(m_value - m_last);
  m_diff2.Set(m_diff - m_lastDiff);
}
void ReplayPath::Record(int elapsed, Vector3 pos, SVector ang) {
  ReplayPathFrame frame;
  Vector3 scaledPos;
  SVector scaledAngles;
  int step;

  if (!m_stream.HasBuffer() || HasRoom()) {
    return;
  }
  m_time += elapsed;
  if (m_ticks == 0) {
    ReplayPathFrame *frameRef = &frame;
    register int lastStep asm("$12"); // the original's $t4 (see above)

    scaledPos = pos;
    scaledAngles = ang;
    scaledPos.MulFix(FIXED(50.0 / 4096)); // read back by Play's 4096 / 50
    scaledAngles.vx >>= 4;
    scaledAngles.vy >>= 4;
    scaledAngles.vz >>= 4;
    m_posHist.PushValue(&scaledPos);
    {
      Vector3 wide;

      wide.vx = scaledAngles.vx;
      wide.vy = scaledAngles.vy;
      wide.vz = scaledAngles.vz;
      m_angHist.FromValue(&wide);
    }
    frame.m_pos.Set(m_posHist.m_diff2);
    {
      SVector diffAngles;

      diffAngles.Set(m_angHist.m_diff2);
      frame.m_angles = diffAngles;
    }
    step = m_time - m_lastTime;
    lastStep = m_step;
    m_lastStep = lastStep;
    m_step = step;
    m_lastTime = m_time;
    frame.m_stepChange = step - lastStep;
    WriteFrame(frameRef);
    m_ticks = REPLAY_PATH_FRAME_TICKS;
  }
  m_ticks--;
}

// The last frame read made the one before
inline void ReplayPath::KeepLastFrame(Vector3 *lastPos, Vector3 *pos) {
  m_last.m_stepChange = m_frame.m_stepChange;
  lastPos->Set(*pos);
  m_last.m_angles = m_frame.m_angles;
}

// ReplayHist::FromDiff (a history pushed, the sums from the newest change)
inline void ReplayHist::PushDiff(Vector3 *diff2) {
  m_last.Set(m_value);
  m_lastDiff.Set(m_diff);
  m_diff2.Set(*diff2);
  m_diff.Set(m_diff2 + m_lastDiff);
  m_value.Set(m_diff + m_last);
}

// The angle pushed through its history as a long vector
inline void ReplayHist::PushAngleDiff(SVector *angles) {
  Vector3 wide;

  wide.vx = angles->vx;
  wide.vy = angles->vy;
  wide.vz = angles->vz;
  FromDiff(&wide);
}

// The angle history's newest as the angle
inline void ReplayHist::GetAngle(SVector *out) {
  int x = m_value.vx;
  int y = m_value.vy;
  int z = m_value.vz;
  SVector angles;

  angles.vx = x;
  angles.vy = y;
  angles.vz = z;
  *out = angles;
}

// The frames' position and angle go to the inlines as their own addresses
// (&o->m_C4.m_04, not a pointer set before the loop): the loop hoists the
// addresses into saved registers, and CSE reads each first word through the
// object (0xC8($s3)), as the original. The pointers for the interpolation are
// set after the loop, the position's words read into locals first. The angle
// words go through ints, which keeps the original's lw and lh.
/* The replay player, each tick: frames read up to the time reached, the
 * position and angle interpolated between the last two. */
int ReplayPath::Play(int elapsed, Vector3 *pos, SVector *ang) {
  int played = 0;
  Vector3 *lastPos, *framePos;
  SVector *frameAngles;

  if (m_stream.HasBuffer() && !HasRoom()) {
    m_playTime += elapsed;
    while (m_time < m_playTime && !HasRoom()) {
      int lastStep, step;

      KeepLastFrame(&m_last.m_pos, &m_frame.m_pos);
      ReadFrame(&m_frame);
      m_posHist.PushDiff(&m_frame.m_pos);
      m_angHist.PushAngleDiff(&m_frame.m_angles);
      m_frame.m_pos.Set(m_posHist.m_value);
      m_angHist.GetAngle(&m_frame.m_angles);
      m_frame.m_pos.MulFix(FIXED(4096.0 / 50)); // Record's 50 / 4096 undone
      m_frame.m_angles <<= 4;                   // back to its scale
      if (m_read == 1) {
        KeepLastFrame(&m_last.m_pos, &m_frame.m_pos);
      }
      lastStep = m_step;
      step = m_frame.m_stepChange + lastStep;
      m_lastStep = lastStep;
      m_step = step;
      m_lastTime = m_time;
      m_time += step;
    }
    lastPos = &m_last.m_pos;
    framePos = &m_frame.m_pos;
    frameAngles = &m_frame.m_angles;
    {
      int blend = ((m_playTime - m_lastTime) << 12) / (m_time - m_lastTime);
      int x, y, z;
      int lastX, lastY, lastZ;
      SVector *lastAngles;

      {
        int fromX = lastPos->vx;
        int fromY = lastPos->vy;
        int fromZ = lastPos->vz;
        int toX = framePos->vx;
        int toY = framePos->vy;
        int toZ = framePos->vz;

        pos->vx = fromX + MULSHIFT(toX - fromX, blend, 12);
        pos->vy = fromY + MULSHIFT(toY - fromY, blend, 12);
        pos->vz = fromZ + MULSHIFT(toZ - fromZ, blend, 12);
      }
      x = frameAngles->vx;
      y = frameAngles->vy;
      z = frameAngles->vz;
      lastAngles = &m_last.m_angles;
      lastX = lastAngles->vx;
      lastY = lastAngles->vy;
      lastZ = lastAngles->vz;
      // the GTE's interpolation (gpl): MAC1-3 (25-27) the last angles, IR0 (8)
      // the blend, IR1-3 (9-11) the change; sf 1
      GTE_MTC2(lastX, 25);
      GTE_MTC2(lastY, 26);
      GTE_MTC2(lastZ, 27);
      GTE_MTC2(blend, 8);
      x -= lastX;
      y -= lastY;
      z -= lastZ;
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
      played = 1;
      ang->vx = x;
      ang->vy = y;
      ang->vz = z;
    }
  }
  return played;
}

void ReplayHist::FromDiff(Vector3 *diff2) {
  m_last.Set(m_value);
  m_lastDiff.Set(m_diff);
  m_diff2.Set(*diff2);
  m_diff.Set(m_diff2 + m_lastDiff);
  m_value.Set(m_diff + m_last);
}

void ReplayHist::FromValue(Vector3 *value) {
  m_last.Set(m_value);
  m_lastDiff.Set(m_diff);
  m_value.Set(*value);
  m_diff.Set(m_value - m_last);
  m_diff2.Set(m_diff - m_lastDiff);
}

/* The point's edges, at its half width to either side of it (the width in
 * 64ths). */
void TrackPathPoint::Edges(Vector3 *plusSide, Vector3 *minusSide) {
  Vector3 offset;
  int cosine = TableCos(m_angle + DEGREES(90));
  int sine = TableSin(m_angle + DEGREES(90));

  offset.vx = (cosine * m_halfWidth) >> 6;
  offset.vy = 0;
  offset.vz = (sine * m_halfWidth) >> 6;
  if (plusSide) {
    plusSide->vx = m_x + offset.vx;
    plusSide->vy = 0;
    plusSide->vz = m_z + offset.vz;
  }
  if (minusSide) {
    minusSide->vx = m_x - offset.vx;
    minusSide->vy = 0;
    minusSide->vz = m_z - offset.vz;
  }
}

/* How far pos is ahead of the point, along its angle (4.12). */
int TrackPathPoint::Ahead(Vector3 *pos) {
  int dx = pos->vx - m_x;
  int dz = pos->vz - m_z;
  int cosine = rcossin_tbl[m_angle & 0xFFF][1];
  int sine = rcossin_tbl[m_angle & 0xFFF][0];

  return MULSHIFT(dx, cosine, 12) + MULSHIFT(dz, sine, 12);
}

/* The angle's sine and cosine, and 0 between. */
void TrackPathPoint::Dir(Vector3 *out) {
  out->vx = rcossin_tbl[m_angle & 0xFFF][1];
  out->vy = 0;
  out->vz = rcossin_tbl[m_angle & 0xFFF][0];
}

TrackPathPoint *TrackSection::Point(int i) { return &m_points[i]; }

TrackPathPoint *TrackSection::First() { return Point(0); }

TrackPathPoint *TrackSection::Last() { return Point(m_pointCount - 1); }

/* Whether key is one of the links' sections, from link on. */
int TrackSection::FindLink(TrackSection *key,
                           TrackSection::TrackSectionLink *link) {
  int found = 0;

next:
  if (link) {
    found = link->m_section == key;
    link = link->m_next;
    if (!found) {
      goto next;
    }
  }
  return found;
}

int TrackSection::IsBehind(TrackSection *key) {
  return FindLink(key, &m_behind);
}

/* A walk from point point of the section to the point pos is level with: *dist
 * its distance from the point reached, step the direction (back when
 * negative), between whether TrackPathPoint::Between must agree, end the point
 * before point (then the walks' previous point), stopAt a point not to pass
 * (then TRACK_SECTION_NO_POINT), unusedLimit not read. TRACK_SECTION_NO_POINT
 * when none. Written in the original's block order with gotos; each walk is a
 * for (;;) whose -1 is hoisted into a saved register by -fmove-all-movables. */
int TrackSection::Walk(int point, Vector3 *pos, int *dist, int step,
                       int between, TrackPathPoint *end, int unusedLimit,
                       int stopAt) {
  int result = TRACK_SECTION_NO_POINT;
  int done = 0;
  int i, j, distance;
  TrackPathPoint *current;

  if (point == TRACK_SECTION_NO_POINT) {
    goto out;
  }
  current = Point(point);
  if (!current) {
    goto out;
  }
  *dist = current->Ahead(pos);
  if (between) {
    int ok =
        (*dist < 0 && step > 0 &&
         TrackPathPoint::Between(*pos, end, current)) ||
        (*dist >= 0 && step < 0 && TrackPathPoint::Between(*pos, current, end));

    if (ok) {
      goto found;
    }
  }
  if (*dist >= 0) {
    goto ahead;
  }
  if (step > 0) {
    goto fwd;
  }
  if (point == 0) {
    goto first;
  }
  /* Back, from behind: the first point pos is ahead of */
  j = point - 1;
  if (done) {
    goto fail;
  }
  if (result != TRACK_SECTION_NO_POINT) {
    goto out;
  }
  for (;;) {
    if (j < 0) {
      goto out;
    }
    if (j == stopAt) {
      done = 1;
    } else {
      int pointDistance;

      end = current;
      current = Point(j);
      *dist = pointDistance = current->Ahead(pos);
      if (pointDistance >= 0 &&
          (!between || TrackPathPoint::Between(*pos, current, end))) {
        result = j;
      }
    }
    j--;
    if (done) {
      goto fail;
    }
    if (result != TRACK_SECTION_NO_POINT) {
      goto out;
    }
  }

fwd:
  distance = *dist;
  if (point == m_pointCount - 1) {
  none:
    result = TRACK_SECTION_NO_POINT;
    goto out;
  }
  i = point + 1;
  if (done) {
    goto b_end;
  }
  if (distance >= 0) {
    goto b_found;
  }
b_top:
  if (i >= m_pointCount) {
    goto b_end;
  }
  if (i == stopAt) {
    done = 1;
    goto b_next;
  }
  current = Point(i);
  distance = current->Ahead(pos);
b_next:
  i++;
  if (done) {
    goto b_end;
  }
  if (distance < 0) {
    goto b_top;
  }
b_end:
  if (distance < 0) {
    goto none;
  }
b_found:
  if (i == m_pointCount - 1) {
    result = point;
    *dist = distance;
    goto out;
  }
  if (done) {
    goto fail;
  }
  if (result != TRACK_SECTION_NO_POINT) {
    goto out;
  }
  for (;;) {
    if (i >= m_pointCount) {
      goto out;
    }
    end = current;
    if (i == stopAt) {
      done = 1;
      goto c_next;
    }
    current = Point(i);
    distance = current->Ahead(pos);
    if (distance >= 0) {
      if (i == m_pointCount - 1) {
        *dist = distance;
        result = m_pointCount - 1;
        goto c_next;
      }
    } else if (!between || TrackPathPoint::Between(*pos, end, current)) {
      result = i - 1;
      goto c_next;
    }
    *dist = distance;
  c_next:
    i++;
    if (done) {
      goto fail;
    }
    if (result != TRACK_SECTION_NO_POINT) {
      goto out;
    }
  }

ahead:
  if (step < 0) {
    goto back;
  }
  if (point == m_pointCount - 1) {
  found:
    result = point;
    goto out;
  }
  i = point + 1;
  if (done) {
    goto fail;
  }
  if (result != TRACK_SECTION_NO_POINT) {
    goto out;
  }
  for (;;) {
    if (i >= m_pointCount) {
      goto out;
    }
    end = current;
    if (i == stopAt) {
      done = 1;
      goto d_next;
    }
    current = Point(i);
    distance = current->Ahead(pos);
    if (distance >= 0) {
      if (i == m_pointCount - 1) {
        *dist = distance;
        result = m_pointCount - 1;
        goto d_next;
      }
    } else if (!between || TrackPathPoint::Between(*pos, end, current)) {
      result = i - 1;
      goto d_next;
    }
    *dist = distance;
  d_next:
    i++;
    if (done) {
      goto fail;
    }
    if (result != TRACK_SECTION_NO_POINT) {
      goto out;
    }
  }

back:
  if (point == 0) {
  first:
    result = 0;
    goto out;
  }
  if (result != TRACK_SECTION_NO_POINT) {
    goto out;
  }
  i = point - 1;
  for (;;) {
    if (i < 0) {
      goto out;
    }
    end = current;
    if (i == stopAt) {
      done = 1;
      goto e_next;
    }
    current = Point(i);
    distance = current->Ahead(pos);
    if (distance < 0 &&
        (!between || TrackPathPoint::Between(*pos, current, end))) {
      result = i + 1;
      *dist = distance;
      goto e_next;
    }
    *dist = distance;
  e_next:
    i--;
    if (result != TRACK_SECTION_NO_POINT) {
      break;
    }
  }
out:
  if (done) {
  fail:
    result = TRACK_SECTION_NO_POINT;
  }
  return result;
}
