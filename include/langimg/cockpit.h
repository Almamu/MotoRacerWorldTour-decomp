#ifndef LANGIMG_COCKPIT_H
#define LANGIMG_COCKPIT_H

// chunk_17's cockpit view: a racer's first-person view (RaceEntry::m_31C, the
// level's root 10 in docs/formats/sdf.md). Its model is the bodywork, the
// handlebar, the needles, the levers and the hands. Each frame the needles
// turn with the revs and the speed, the speed is written in three digits, the
// heat shows on a gauge and the overheat on a blinking light (with the
// alarm), and the levers and hands blend to the pose the controls ask for
// (the throttle, the brake, a gear change). The race's camera in this mode
// is placed at the rider's eye. Plain names: no class is known.

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"
#include "langimg/anim.h"

#ifdef __cplusplus
extern "C" {
#endif

struct RaceEntry;
struct Camera;

// A digit's display (16 bytes)
struct CockpitDigit {
    u8 m_00[0x10];
};

// The cockpit view (0x1AC bytes)
struct Cockpit {
    int m_on;
    int m_eyeY, m_eyeZ; // 0x04: the eye's offset, turned by the bike's matrix
    int m_pitch;        // 0x0C: the view's pitch
    short m_speedGain;  // 0x10: the speed needle's angle per speed
    u8 m_12[6];
    Vector3 m_revAxis;   // 0x18: the axes the rev and speed needles turn about
    Vector3 m_speedAxis; // 0x24
    u8 m_30[0xC];
    short m_revAngle; // 0x3C: the rev needle's angle, smoothed
    u8 m_3E[2];
    Anim m_model;     // 0x40: the cockpit's model
    Pose m_poses[5];  // 0x78: its poses: none, the throttle, the brake, then a gear change's two
    Pose m_blend;     // 0x104: between the two below
    Pose *m_from;     // 0x120: the pose it blends from
    Pose *m_to;       // 0x124: and to
    int m_blendT;     // 0x128: 0x1000 once there
    int m_shiftSteps; // 0x12C: a gear change's poses left (3, 2, 1)
    int m_gear;       // 0x130: the gear shown when it last changed
    // 0x134: the model's channels 3, 5 and 7: the rev and speed needles, and one more
    MATRIX m_mats[3];
    SVECTOR m_angles;       // 0x194: the model's angles, from the bike's (CockpitAngles)
    CockpitDigit *m_digits; // 0x19C: the speed's three digits
    void *m_heatGauge;      // 0x1A0: the heat, 10 steps
    void *m_overheatLight;  // 0x1A4
    void *m_units;          // 0x1A8: km/h or mph
};

void CockpitReset(Cockpit *v, RaceEntry *r);
void CockpitUpdate(Cockpit *v, RaceEntry *r);
void CockpitAngles(short *a, short *b, short *c);
void CockpitPlaceCamera(Cockpit *v, RaceEntry *r, Camera *c);
void CockpitDraw(Cockpit *v, RaceEntry *r, Camera *e);
void CockpitResetPose(Cockpit *v, RaceEntry *r);
void CockpitPoseTo(Cockpit *v, Pose *t);

extern int gCockpitBlink; // the overheat light's frames, 0-7

#ifdef __cplusplus
}
#endif

#endif
