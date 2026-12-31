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

// The camera's vectors (TrackCam's static members): Vector3 with an empty
// constructor, each object built by the views' file's static initializer (its
// sentry's count alone); the same as frustum.h's FrustumVector
struct TrackCamVector : Vector3 {
  TrackCamVector() {}
};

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

  u8 m_pad00[0xC];
  Vector3 m_pos; // 0x0C: where it looks from
  u8 m_pad18[0x14];
  Vector3 m_n0; // 0x2C: the zone's two planes, their normals and offsets
  int m_n0Offset;
  Vector3 m_n1;
  int m_n1Offset;
  u8 m_pad4C[8];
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
  short m_pad70;   // no use as a field (only its place in the struct)
  short m_rollMin, m_rollMax; // 0x72: MODE_SWING's roll at each end
  short m_either; // 0x76: in front of either plane will do (else both)

  // The camera's state, worldview_end.cpp's .sbss (its commons, in psylink's
  // order of their names: maspsx_plus.py, "Commons"; the names keep it).
  // The lens when the camera changed (eased from), the lens's angle
  // (Frustum::SetView's) and the frames since the camera changed
  static short s_prevLens, s_lensAngle;
  static int s_sinceChange;
  // The eye's move in the last frame, the eye (where the camera looks from),
  // the last frame's eye and the eye's easing in (the cubic s_eyeEaseA t^3 +
  // s_eyeEaseB t^2 + s_eyeEaseC t + s_eyeEaseD, t the frames since it began),
  // defined in the order the file's static initializer counts their sentries
  static TrackCamVector s_eyeMove, s_viewPosition, s_previousEye, s_eyeEaseA,
      s_eyeEaseB, s_eyeEaseC, s_eyeEaseD;

  // Whether pos is in its zone: in front of both its planes, or of either
  int InZone(Vector3 *pos);
  // It entered: its easing in set up from the view's move, or the view put
  // there
  void Enter();
  // The view of the camera moved for a frame, looking at target (entry's bike)
  void Update(Camera *camera, void *body, RaceEntry *entry, Vector3 *target,
              CModuleMr3 *module);
  // Where the camera looks from (s_viewPosition), set from eye and read into
  // it (worldview_cam.cpp's inlines)
  static inline void SetEye(Vector3 *eye);
  static inline void GetEye(Vector3 *eye);
  // MODE_SWING's angles (worldview_cam.cpp's inlines)
  int YawSpan();
  int LeanAt(int yawOffset, int span);
  int YawAt(int span, int swingSine);
};

// A track point's camera id (its m_cams, one for each lap's parity): none
#define TRACK_CAM_SET_CAM_NONE 0x3F

// The track's cameras (CModuleMr3's m_trackCams): their list, the one in use,
// and by number (TrackPathPoint's m_cams)
struct TrackCamSet {
  u8 m_pad00[4];
  TrackCam *m_list;
  TrackCam *m_current;
  TrackCam **m_byId;

  // The camera for the point of the track entry is on, by its lap's parity
  // (entered when it changes), or 0
  TrackCam *AtPoint(CModuleMr3 *module, int time, RaceEntry *entry,
                    TrackSections *sections);
  // The nearest camera whose zone holds pos and applies to player, else the
  // nearest
  TrackCam *Nearest(CModuleMr3 *module, Vector3 *pos, int player);
};

#endif
