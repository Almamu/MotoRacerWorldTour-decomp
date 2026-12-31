#ifndef LANGIMG_ANIM_H
#define LANGIMG_ANIM_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/matrix.h"
#include "langimg/svector.h"
#include "langimg/units.h"
#include "langimg/vector.h"
#include <libetc.h>
#include <libgte.h>
#include <sys/types.h>

// The animated models (chunks 62-64): a model's parts, each posed by one of
// the animation's channels; poses (each channel's angles and position, by
// id), the tracks of keyed poses that play them, and the list of animated
// objects the race updates and draws. Anim, AnimChannel and Pose are
// placeholder names (docs/decomp.md, "C++ names"); the functions on other
// types (the pose lists, the tracks) stay plain for now.

// the depth step from the matrix's x (an index)
#define ANIM_FACE_DEPTH_X_SHIFT 14
#define ANIM_FACE_DEPTH_Z_SHIFT 22 // and from its z
#define ANIM_FACE_DEPTH_INDEX_MASK 7
#define ANIM_FACE_NO_POINT 0xFFFF // a triangle's fourth point

// A textured face (0x1C bytes): its three or four points' offsets in the
// scratchpad (the fourth 0xFFFF, negative, for a triangle), its UVs and flags
struct AnimFace {
  // m_flags' bits and fields
  enum {
    FLAG_ENV_MAPPED = 0x400, // drawn twice: environment-mapped, then textured
    FLAG_KEEP_POINT0 = 0x40000,  // its points projected kept in the model's
    FLAG_KEEP_POINT1 = 0x80000,  // projected points, for the faces that
    FLAG_KEEP_POINT2 = 0x100000, // share them
    FLAG_KEEP_POINT3 = 0x200000
  };

  u32 m_p01;
  int m_p23;
  u32 m_unused08; // never read
  int m_uv0Clut;  // the first UV and the CLUT
  int m_uv1Page;  // the second UV and the page
  u32 m_uv23;     // the third UV (and the fourth's, a quad's)
  u32 m_flags;    // FLAG_*, the depth steps' indices (DEPTH_*_SHIFT) and in
                  // bits 11-12 a bias
};

// A model's part: where its channel puts it, and its points and faces
struct AnimPart {
  Vector3 m_pos;     // its position
  short m_angles[3]; // its angles
  u8 m_unused12[2];
  u16 m_faceCount;    // how many faces
  u8 m_pointCount;    // how many points
  u16 m_pointCounts;  // how many points: in threes (low byte), then one at a
                      // time
  u8 m_pointTriples;  // how many points, in threes
  short m_firstPoint; // the first point
  short m_firstProj;  // the first point projected (8 bytes each,
                      // AnimScratch::m_proj's)
  AnimFace *m_faces;
  u32 m_matrix; // its matrix: in the scratchpad, or 0 for none
};

// A channel's depth steps (Anim::DrawKind1's tables): five each, from its
// matrix's last row's x and z
struct AnimDepthSteps {
  s8 m_x[5];
  s8 m_z[5];
};

// The scratchpad (getScratchAddr(0)) while a model is drawn (Anim::DrawKind1,
// Anim::DrawKind1Lit): its points projected, the channel's tables, the
// environment map's words, then the faces' code and colour words
struct AnimScratch {
  u8 m_proj[0x3D0]; // the points projected (AnimPart::m_firstProj)
  union {
    AnimDepthSteps m_depths; // 0x3D0
    // DrawKind1Lit: the channel's environment-map U and V rows, loaded as
    // the GTE's light colour matrix's words
    short m_envUV[2][3];
    int m_envUVWords[3];
  };
  int m_envRows[3];   // 0x3DC: the environment map's rows (two halves a
                      // word), the GTE's light colour matrix's words
  u16 m_envOffset[2]; // 0x3E8: its translation (the background colour)
  short m_envClut;    // 0x3EC
  short m_envTpage;   // 0x3EE
  int m_triCode;      // 0x3F0: the triangles' (POLY_FT3's)
  int m_quadCode;     // 0x3F4: the quads' (POLY_FT4's)
  int m_triCodeSemi;  // 0x3F8: the same, semi-transparent
  int m_quadCodeSemi; // 0x3FC
};
// (a constant: its fields' addresses fold)
AnimScratch *const gAnimScratch = (AnimScratch *)getScratchAddr(0);

// The model's other faces, in groups: how many, a channel and a mask
struct AnimFaceGroup {
  short m_count;
  s8 m_chan; // the channel
  s8 m_mask; // the mask
};

// A model: its parts, points and faces
struct AnimModel {
  short m_partCount; // how many parts
  u8 m_unused02[8];
  short m_kind;         // how it's drawn (gAnimDrawByKind)
  SVector *m_projected; // its points, projected
  u8 m_unused10[4];
  SVector *m_points; // its points
  u8 m_unused18[4];
  short m_shift; // its points' shift
  // The view's translation is scaled by it (Vector3::MulFix; the cockpit
  // divides it by 4 as it shifts the points by 2)
  short m_viewScale;
  int m_size;  // its size
  s8 *m_order; // the channels, in drawing order
  AnimPart **m_parts;
  u8 m_unused2C[0x14];
  u16 m_faceCount; // how many faces of its own
  u8 m_unused42[0xA];
  AnimFace *m_faces; // the grouped faces
  u8 m_unused50[0x1C];
  int m_groupCount; // how many groups
  AnimFaceGroup *m_groups;
  u32 *m_normals; // the points' normals, 10 bits each
};

// A channel (0x80 bytes) and a node of the channels' tree: its child, its
// parent and its sibling
struct AnimChannel {
  // m_flags' bits
  enum {
    FLAG_NO_POSITION = 0x10,        // no position of its own
    FLAG_FROM_PARENT = 0x20,        // placed by its parent's matrix
    FLAG_OFFSET = 0x40,             // m_offset added to its part's position
    FLAG_STRETCHED = 0x100,         // its two-bone chain fully stretched
    FLAG_MATRIX_SET = 0x400,        // m_mat's rotation set by hand, not posed
    FLAG_PARENT_MATRIX_SET = 0x1000 // m_parentMat set by hand, not linked
  };

  AnimChannel *m_child;
  AnimChannel *m_parent;
  AnimChannel *m_next;
  Matrix *m_parentMat; // its parent's matrix (unless FLAG_PARENT_MATRIX_SET)
  Matrix *m_mat;
  SVector m_angles;
  Vector3 m_pos;    // its position
  Vector3 m_offset; // added to its part's position (FLAG_OFFSET)
  u8 m_unused34[2];
  u16 m_flags; // FLAG_*
  u8 m_unused38[4];
  AnimPart *m_part;
  short m_unused40[3]; // cleared with m_offsetVel (FLAG_OFFSET), never read
  Vector3 m_offsetVel; // the offset's motion
  Vector3 m_ikPos;     // a chain's bone: its position
  Vector3 m_ikDir;     // towards the next
  u8 m_unused6C[4];
  int m_length; // its length
  u8 m_unused74[0xC];

  void TreePositions();
  void IkSolveTwoBones(int fracBits);
  void IkTurnTwoBones(int fracBits);
  void EaseOffset(int x, int y, int z);
  // t set to its angles plus its part's (Anim::PoseMatrices)
  inline void PartRotation(Matrix *t);
  // m_parentMat set by hand (FLAG_PARENT_MATRIX_SET)
  void MarkParentMatrixSet() { m_flags |= FLAG_PARENT_MATRIX_SET; }
};

struct Anim;
struct Pose;
struct AnimSavedMatrices;
struct AnimBox;
// How an animation is drawn (gAnimDrawByKind): a pointer to member
typedef void (Anim::*AnimDraw)(Matrix *view);

// An animation: its channels, posing a model
struct Anim {
  s8 m_count; // how many channels
  // The pass drawn (m_mask): the parts whose faces' flags have all its bits
  enum {
    PASS_ALL,      // in one pass
    PASS_BIKE = 1, // m_twoPass's first: the bike
    PASS_RIDER = 2 // its second: the rider thrown off, by its own matrix
  };

  u16 m_mask; // the channels' mask (PASS_*: chunk_38 sets the pass drawn)
  AnimModel *m_model;
  AnimChannel *m_chans;
  Matrix *m_mats;    // the channels' matrices
  Vector3 m_pos;     // its position
  SVector m_angles;  // its angles
  short m_depthBias; // the depth's bias
  u8 m_unused26;     // no use as a field (only its place in the struct)
  s8 m_clutAdd;      // added to the CLUTs' high bytes
  u32 m_color;       // the colour
  AnimDraw m_draw;
  s8 m_twoPass; // drawn twice (chunk_38's CModuleMr3::BikeDraw), the first pass
                // mask 1
  short m_drawn; // how many faces were drawn

  // The draw functions, for pointers to them (gAnimDrawByKind)
  void DrawKind0(Matrix *view);
  void DrawKind1(Matrix *view);
  void DrawKind1Lit(Matrix *view);

  void SetPose(Pose *pose);
  void SetPoseListed(Pose *pose, int enabled, int *channelIds);
  void SetAnglesListed(Pose *pose, int enabled, int *channelIds);
  void EasePoseListed(Pose *pose, int enabled, int *channelIds);
  void SetModel(AnimModel *model);
  AnimSavedMatrices *UseScratchMatrices();
  void RestoreMatrices(AnimSavedMatrices *saved);
  void PartBounds(AnimChannel *chan, AnimBox *box);
  void TreeBounds(AnimChannel *chan, AnimBox *out);
  void SubtreeBounds(int index, Vector3 *min, Vector3 *max, int pose);
  void ChannelBounds(int index, Vector3 *min, Vector3 *max, int pose);
  void PoseMatrices(Matrix *root);
  void Positions();
  void LinkParents();
  // The channel the rider's body hangs from (2: CrashBody moves it)
  AnimChannel *RiderChannel() { return &m_chans[2]; }
};

#define ANIM_OT_LENGTH 0x200 // its entries

// The model's own ordering table
struct AnimOt {
  u_long *m_ot; // its ANIM_OT_LENGTH entries, from gPacketNext, linked into gOt
  u_long *m_otUsed;           // m_ot again: the one drawn into
  int m_unused08, m_unused0C; // set to 0x100 and 0x80, never read
  int m_nearest;              // its nearest depth
};

// A box: its lowest and highest corners
struct AnimBox {
  Vector3 m_min;
  Vector3 m_max;
};

// 32 bytes per channel, from Anim::UseScratchMatrices's new[] (its empty
// constructor is the original's: new[] then counts the elements)
struct AnimScratchMatrix {
  int m_words[8]; // a channel's matrix (32 bytes), no use as a field
  AnimScratchMatrix() {}
};
// The channels' matrices, kept while they point to the scratch ones
struct AnimSavedMatrices {
  void **m_saved;
  AnimScratchMatrix *m_scratch;
};

// A pose's position entry: an SVector (its pad never read)
struct PosePosition : SVector {};

// A pose's angles entry: three angles packed in 10 bits each
struct PoseAngles {
  int m_x : 10;
  int m_y : 10;
  int m_z : 10;
  unsigned m_w : 2;

  inline void FromVector(const SVector &v); // v's angles, in 10 bits
};

// m_posCount, m_angleCount: indexed directly
#define POSE_COUNT_DIRECT (-1)

// A pose (0x1C bytes): each channel's angles and position, by id or indexed
// directly, with a default for a missing id
struct Pose {
  // A channel's flag byte (m_flags)
  enum {
    FLAG_POSED = 1,        // its angles blended (Blend, Blend4)
    FLAG_EASE_POSITION = 4 // its position eased (EaseOffset) or blended too
  };

  u8 m_count;      // how many channels (read signed in places: (s8))
  s8 m_posCount;   // how many position entries (or POSE_COUNT_DIRECT)
  s8 m_angleCount; // how many angles entries (or POSE_COUNT_DIRECT)
  s8 m_direct;     // indexed directly
  PoseAngles *m_angles;
  s8 *m_angleIds; // the angles entries' ids
  s8 *m_posIds;   // the position entries' ids
  PosePosition *m_positions;
  s8 *m_flags; // a flag byte per channel
  u8 m_unused18[4];

  // The defaults for a missing id, and how many times each was set up
  // (declared and defined in the reverse of their order in anim.cpp's .sbss)
  static PoseAngles s_defaultAngles;
  static PosePosition s_defaultPosition;
  static int s_defaultAnglesRefs, s_defaultPositionRefs;

  PosePosition *GetPosition(int id);
  PoseAngles *GetAngles(int id);
  // source's entries copied in (by id or directly), the rest set to the
  // defaults
  void CopyFrom(Pose *source);
  // count position or angles entries copied, or cleared (CopyFrom's;
  // pose.cpp)
  static void CopyPositions(PosePosition *to, PosePosition *from, int count);
  static void ClearPositions(PosePosition *to, int count);
  static void CopyAngles(PoseAngles *to, PoseAngles *from, int count);
  static void ClearAngles(PoseAngles *to, int count);
  // Its root position (entry 2), widened (racebikes.cpp)
  Vector3 RootPosition();

  void Blend4(int blend, int weight, Pose *poseA, Pose *poseB, Pose *poseC,
              Pose *poseD);
  void Blend(unsigned int blend, Pose *from, Pose *to);
};

// A key (0x20 bytes): a pose and its time
struct PoseKey {
  Pose m_pose;
  unsigned int m_time;
};

// A track: its keys
struct AnimTrack {
  int m_unused00;        // never read
  int m_keyCount;        // how many keys
  unsigned int m_length; // how long
  u8 m_sound;            // a trick's sound (chunk_38)
  PoseKey *m_keys;

  int FindKey(int i, unsigned int time);
};

// how long it blends in from m_from
#define ANIM_TRACK_PLAYER_BLEND_IN_TIME SECONDS(0.1)

// What plays a track
struct AnimTrackPlayer {
  int m_on;    // on
  int m_start; // when it started
  AnimTrack *m_track;
  int m_key;   // the current key
  Pose m_pose; // the pose
  Pose m_from; // the pose it started from

  void Start(AnimTrack *track, int time, Pose *from);
  int Play(unsigned int now);
};

// An animated object of the race's list: an animation, its track and player
struct AnimObject : Anim {
  AnimTrack m_track;
  AnimTrackPlayer m_player;
  AnimObject *m_next;
  Vector3 m_basePos;    // copied to its position each frame
  SVector m_baseAngles; // and to its angles
  int m_loop;           // the track started again once it ends
  int m_active;
};

struct AnimList {
  AnimObject *m_first;

  void Update(int now);
  void Draw(Camera *camera);
};

extern AnimDraw gAnimDrawByKind[]; // by the model's kind

int SquaredLength3(int x, int y, int z);
int Length3(int x, int y, int z);
u32 SqrtRound(u32 x);

#endif
