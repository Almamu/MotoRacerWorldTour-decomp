#ifndef LANGIMG_TRACKCAM_H
#define LANGIMG_TRACKCAM_H

/* The track's cameras (chunks 61 and 61b, in the views' file): the cameras
 * set along the track, each where it looks from and the zone, between two
 * planes, where it applies. chunk_30 picks one for each player by the point
 * of the track the bike is on (TrackCamSet::AtPoint) or, on a track without
 * sections, the nearest (TrackCamSet::Nearest), and moves its view
 * (TrackCam::Update). TrackCam is a placeholder name. */

#include "common.h"
#include "langimg/vector.h"

struct Camera;
struct CModuleMr3;
struct RaceEntry;
struct TrackSections;

// A camera of the track
struct TrackCam {
  // m_flags
  enum {
    FLAG_EASE_IN = 1,   // the lens eases in over m_easeTime frames
    FLAG_HIDE_BIKE = 4, // sets the bike's m_hidden
    FLAG_EASING = 0x20  // easing in
  };
  // m_mode: how it looks at the bike
  enum {
    MODE_FOLLOW_LENS, // the lens follows the distance
    MODE_FIXED_LENS,  // the lens at m_lensMax
    MODE_SWING,       // swings between m_yawMin and m_yawMax
    MODE_LAG_LENS = 4 // the lens follows the distance, lagging
  };

  u8 m_00[0xC];
  Vector3 m_pos; // 0x0C: where it looks from
  u8 m_18[0x14];
  Vector3 m_n0; // 0x2C: the zone's two planes, their normals and distances
  int m_d0;
  Vector3 m_n1;
  int m_d1;
  u8 m_4C[8];
  TrackCam *m_next; // 0x54
  int m_flags;      // 0x58: FLAG_*
  int m_skip;       // 0x5C: the players (bits) it doesn't apply to
  short m_mode;     // 0x60: MODE_*
  short m_easeTime; // 0x62: how many frames it eases in
  short m_swing;    // 0x64: MODE_SWING's swing, a step of the sine each frame
  short m_lensLag;  // 0x66: MODE_LAG_LENS's lens, the divisor it lags by
  short m_yaw;      // 0x68: the angle MODE_SWING got to
  short m_yawMax;   // 0x6A: and the two it swings between
  short m_yawMin;
  short m_lensMax; // 0x6E: the lens's angle at most
  short m_70;      // no use as a field (only its place in the struct)
  short m_rollMin, m_rollMax; // 0x72: MODE_SWING's roll at each end
  short m_either; // 0x76: in front of either plane will do (else both)

  // Whether v is in c's zone: in front of both its planes, or of either
  int InZone(Vector3 *v);
  // c entered: its easing in set up from the view's move, or the view put there
  void Enter();
  // The view of the camera c moved for a frame, looking at v (b's bike)
  void Update(Camera *view, void *body, RaceEntry *b, Vector3 *v,
              CModuleMr3 *g);
};

// The track's cameras (CModuleMr3's m_458): their list, the one in use, and
// by number (TrackPathPoint's m_cams)
struct TrackCamSet {
  // A track point's camera id (its m_cams, one for each lap's parity): none
  enum { CAM_NONE = 0x3F };

  u8 m_00[4];
  TrackCam *m_list;
  TrackCam *m_current;
  TrackCam **m_byId;

  // The camera for the point of the track e is on, by its lap's parity
  // (entered when it changes), or 0
  TrackCam *AtPoint(CModuleMr3 *g, int time, RaceEntry *e, TrackSections *t);
  // The nearest camera whose zone holds v and applies to player n, else the
  // nearest
  TrackCam *Nearest(CModuleMr3 *g, Vector3 *v, int n);
};

// The camera's vectors (below): Vector3 with an empty constructor, each object
// built by the views' file's static initializer (its sentry's count alone);
// the same as frustum.h's FrustumVector
struct TrackCamVector : Vector3 {
  TrackCamVector() {}
};

#ifdef __cplusplus
extern "C" {
#endif

// The camera's state, worldview_end.cpp's .sbss (its commons, in psylink's
// order of their names: maspsx_plus.py, "Commons")
// The lens when the camera changed (eased from), the lens's angle
// (Frustum::SetView's) and the frames since the camera changed
extern short gTrackCamLensEaseFrom, gTrackCamLensNow;
extern int gTrackCamEaseTime;
// The camera's vectors: the eye's move in the last frame, the eye (where the
// camera looks from), the last frame's eye and the eye's easing in (the cubic
// EaseA t^3 + EaseB t^2 + EaseC t + EaseD, t the frames since it began),
// declared in the order the file's static initializer counts their sentries
extern TrackCamVector gTrackCamMove, gTrackCamViewpoint, gTrackCamPrevious,
    gTrackCamEaseA, gTrackCamEaseB, gTrackCamEaseC, gTrackCamEaseD;

#ifdef __cplusplus
}
#endif

#endif
