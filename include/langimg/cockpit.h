#ifndef LANGIMG_COCKPIT_H
#define LANGIMG_COCKPIT_H

// chunk_17's cockpit view: a racer's first-person view (RaceEntry::m_cockpit,
// the level's root 10 in docs/formats/sdf.md). Its model is the bodywork, the
// handlebar, the needles, the levers and the hands. Each frame the handlebar
// turns with the steering and the needle with the revs, the speed is written in
// three digits, the heat shows on a gauge and the overheat on a blinking light
// (with the alarm), and the levers and hands blend to the pose the controls ask
// for (the throttle, the brake, a gear change). The race's camera in this mode
// is placed at the rider's eye. Cockpit is a placeholder name.

#include "common.h"
#include "langimg/anim.h"
#include "langimg/faceanim.h"
#include "langimg/matrix.h"
#include "langimg/svector.h"
#include "langimg/vector.h"
#include <libgte.h>

struct RaceEntry;

#define COCKPIT_SPEED_DIGITS 3 // m_digits
#define COCKPIT_HEAT_STEPS 10  // m_heatGauge's frames
#define COCKPIT_SHIFT_STEPS 3  // a gear change's poses (m_shiftSteps)

// The cockpit view (0x1AC bytes)
struct Cockpit {
  // m_poses
  enum {
    POSE_IDLE,     // no throttle
    POSE_THROTTLE, // the throttle held
    POSE_BRAKE,    // braking
    POSE_SHIFT,    // a gear change's first and last step
    POSE_SHIFT_MID // and its middle one
  };
  // The model's channels that m_mats drive
  enum {
    CHAN_BAR = 3, // the handlebar (m_mats[0])
    CHAN_REVS = 5 // the rev needle (m_mats[1])
  };

  int m_on;
  int m_eyeY, m_eyeZ; // 0x04: the eye's offset, turned by the bike's matrix
  int m_pitch;        // 0x0C: the view's pitch
  short m_revGain;    // 0x10: the rev needle's angle per rev
  u8 m_pad12[6];
  Vector3
      m_barAxis; // 0x18: the axes the handlebar and the rev needle turn about
  Vector3 m_revAxis; // 0x24
  u8 m_pad30[0xC];
  short m_barAngle; // 0x3C: the handlebar's angle, smoothed
  Anim m_model;     // 0x40: the cockpit's model
  Pose m_poses[5];  // 0x78: its poses: none, the throttle, the brake, then a
                    // gear change's two
  Pose m_blend;     // 0x104: between the two below
  Pose *m_from;     // 0x120: the pose it blends from
  Pose *m_to;       // 0x124: and to
  int m_blendT;     // 0x128: ONE once there
  int m_shiftSteps; // 0x12C: a gear change's poses left (3, 2, 1)
  int m_gear;       // 0x130: the gear shown when it last changed
  // 0x134: the model's channels CHAN_BAR, CHAN_REVS and 7 (its use unknown)
  Matrix m_mats[3];
  SVector
      m_angles; // 0x194: the model's angles, from the bike's (Cockpit::Angles)
  FaceAnim *m_digits;        // 0x19C: the speed's three digits
  FaceAnim *m_heatGauge;     // 0x1A0: the heat, 10 steps
  FaceAnim *m_overheatLight; // 0x1A4
  FaceAnim *m_units;         // 0x1A8: km/h or mph

  void Reset(RaceEntry *entry);
  void Update(RaceEntry *entry);
  void PlaceCamera(RaceEntry *entry, Camera *cam);
  void Draw(RaceEntry *entry, Camera *cam);
  void ResetPose(RaceEntry *entry);
  void PoseTo(Pose *pose);
  // A point offset by the cockpit's matrix (cockpit.cpp's inline)
  void Offset(Matrix *out, Vector3 *t, Vector3 *pos);
  // The model's angles (out) from the bike's (a, halved, the roll clamped and
  // flipped), the pitch smoothed through *pitch (cockpit.cpp)
  static void Angles(SVector *angles, SVector *out, short *pitch);
  // A matrix (into m2) turned about x by ang, times the transpose of r1, into
  // out (cockpit.cpp's inline)
  static inline void Turn(int ang, Matrix *r1, Matrix *m2, Matrix *out);
};

extern int gCockpitBlink; // the overheat light's frames, 0-7

#endif
