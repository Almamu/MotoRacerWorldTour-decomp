#ifndef COBJET_H
#define COBJET_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/canim.h"
#include "langimg/svector.h"
#include "langimg/vecmath.h"
#include "langimg/vector.h"
#include <libgte.h>

// Cobjet and its subclasses' names are the game's (its class table, chunks
// 27-28; docs/formats/sdf.md); CName, CNamed, CobjetLink and CobjetModel are
// placeholders. Their animations (gCobjetAnims) are canim.h's.

// CNamed::m_flags' kind (bits 30-31, CNamed::KIND_SHIFT)
#define COBJET_KIND_MASK 0xC0000000
// Cobjet::m_lod, m_lods' entries, m_sound and m_startSound: none
#define COBJET_LOD_NONE (-1)
#define COBJET_SOUND_NONE (-1)
// CobjetList::Find/FindIndex's len: the whole name; the slot functions'
// result: none
#define COBJET_NAME_WHOLE (-1)
#define COBJET_NO_SLOT (-1)
// The angle cache's objects (CobjetAngles) and the matrix stack's entries
#define COBJET_ANGLE_CACHE_SIZE 10
#define COBJET_MATRIX_STACK_DEPTH 32

// A heap copy of a string.
class CName {
public:
  char *m_str;

  CName();
  ~CName();
  void Set(const char *str);
  char *Get();
  // The first len characters, case folded; the last argument is passed along
  // unused (the name finder, CobjetList::FindIndex, passes 1)
  int Equals(const char *str, int len, int unused);
};

class CNamed : public CName {
public:
  // m_flags (bits 0x100 and 0x100000 also keep CobjetModel::DrawTree from
  // drawing it, 0x100 unless it moved: their meaning isn't known)
  enum {
    FLAG_FLAT = 1,                  // a flat 2D object (Cobjet2dVFonts)
    FLAG_SHOWN = 2,                 // drawn (cleared to hide it)
    FLAG_VISIBLE = 0x10,            // visible this frame (drawn if also shown)
    FLAG_BILLBOARD = 0x20,          // its model faces the camera
    FLAG_PRIM = 0x40,               // a prim (CobjetModel::m_prim)
    FLAG_MOVED = 0x200,             // moved by an animation
    FLAG_BILLBOARD_UPRIGHT = 0x400, // a billboard turned about y only
    FLAG_CHILD_OFFSET = 0x1000, // its child placed by CobjetInterface::m_offset
    FLAG_ENV_MAPPED = 0x2000,   // its texture is an environment map
    // a scene's camera (a CobjetCameraMotion: its target, CanimMoveCamera)
    FLAG_SCENE_CAMERA = 0x8000,

    FLAG_ON_CAMERA = 0x20000,     // placed in the camera's space
    FLAG_SHARED_MATRIX = 0x40000, // m_matp is another's matrix
    FLAG_SPRITE = 0x200000,       // its model drawn as a sprite
    FLAG_BIKE = 0x1000000,        // a bike (MotoBase's constructor sets it)

    FLAG_NO_MODEL = 0x2000000, // its model isn't drawn
    FLAG_COPIES = 0x8000000,   // its model drawn as copies (Model::DrawCopies)
    FLAG_ALWAYS_DRAWN = 0x10000000, // drawn even when not visible or shown
    KIND_SHIFT = 30 // bits 30-31: a kind (CobjetList::ScaleModels)
  };

  int m_flags;

  CNamed();
};

// Node of an object's list of animations (Cobjet::m_links): an index into
// gCobjetAnims
class CobjetLink {
public:
  CobjetLink *m_next;
  int m_index;

  ~CobjetLink();
};

// Every object of a scene (docs/formats/sdf.md, 0x54 bytes).
class Cobjet;
struct CobjetText; // cobjettext.h

// What Cobjet::m_tree points to: its first child and its next sibling
struct CobjetTree {
  Cobjet *m_first;
  Cobjet *m_next;
};

class Cobjet : public CNamed {
public:
  // m_top: not known yet, a child, or a top (drawn from CobjetList::Draw)
  enum { TOP_UNKNOWN = -1, TOP_CHILD, TOP_ROOT };

  Vector3 m_pos;      // 0x08
  Matrix m_mat;       // 0x14
  Matrix *m_matp;     // 0x34: m_mat, or another object's
  short *m_lods;      // 0x38: its levels of detail, as indices into gModels
  s8 m_lodCount;      // 0x3C
  s8 m_lod;           // the one drawn (COBJET_LOD_NONE: none)
  s8 m_startSound;    // the scene's sound it starts with (Cobjet::StartSound)
  s8 m_sound;         // 0x3F: the one it makes (COBJET_SOUND_NONE: none)
  CobjetTree *m_tree; // 0x40: its children (LightWave parenting)
  s8 m_top;     // 0x44: not anyone's child, drawn from CobjetList::Draw (TOP_*)
  u8 m_unused;  // 0x45: cleared by Init, never read
  s8 m_drawn;   // drawn this frame
  u8 m_palette; // 0x47: added to its textured polygons' CLUT
  int m_color;  // 0x48
  CobjetLink *m_links; // 0x4C: its animations
  // vtable pointer at 0x50

  Cobjet();
  virtual ~Cobjet();
  void Init();
  // Its levels of detail (m_lods: their models' indices in gModels, m_lodCount
  // of them, m_lod the one drawn): made room for, set from the arguments (the
  // first not COBJET_LOD_NONE chosen; pos and rot unused), the model of the one
  // chosen
  int AllocLods(int count);
  // Its n levels of detail set from a list (racebikes.cpp)
  void SetLodList(int n, int *parts);
  int SetLods(Vector3 *pos, SVector *rot, int count, ...); // pos, rot unread
  Model *GetModel();
  // Its matrix: another's (own 0: FLAG_SHARED_MATRIX) or its own; its position
  // (the matrix's translation) and angles
  void SetMatrix(Matrix *matrix, int own);
  void UseOwnMatrix();
  void GetPosition(Vector3 *out);
  void GetAngles(SVector *out);
  // The rotation, about x, y and z in that order (or x, z, y; or z, y, x), and
  // the position: with none, it keeps its own (but ZYX's)
  void SetRotationXYZ(SVector *rot, Vector3 *pos);
  void SetRotationXZY(SVector *rot, Vector3 *pos);
  void SetRotationZYX(SVector *rot, Vector3 *pos);
  // What a rule (chunk_20) rotates an object by, in 4096ths of a turn, about
  // x, y or z: empty
  void RotateX(int angle);
  void RotateY(int angle);
  void RotateZ(int angle);
  // Its angles set (what ApplyAnim gives an animation's vector at 0x74 to):
  // empty
  void SetAngles(SVector *angles);
  // Its tree (m_tree): the objects after it along m_next; m_top set on it and
  // its tree (0 there), unless already set or forced
  int CountNext();
  void SetTop(int top, int force);
  // Its sound in the scene's sounds (m_sound; -1 none), and the one it starts
  // with (m_startSound)
  void SetSound(int sound);
  void StartSound();
  // Its animations (m_links): stopped (their m_nextKey cleared) or restarted,
  // of a kind (CanimBase::KIND_ANY: all); one applied (the object being
  // animated in gCobjetAnimated)
  void StopAnims(int kind);
  void RestartAnims(int kind);
  int ApplyAnim(CanimMove *e);
  // Where an object is on screen by the view (cobjettext.cpp; static: the
  // object its second argument)
  static void ScreenPosition(Matrix *view, Cobjet *o, long *sxy);
};

// An object's vtable, as the class tables take it from a made one (the level's
// objects are made with it): GCC's hidden pointer, the word after Cobjet's
// data. Not a member: Cobjet's inline members are written out in its key
// function's file (cobjet.cpp)
inline void *VtableOf(Cobjet *object) {
  return *(void **)(&object->m_links + 1);
}
// cobjet.cpp's own inline helpers (ClearParts, RotateXYZ/XZY/ZYX, Next, First,
// NextOf) stay file-static for the same reason: as Cobjet's inline methods
// GCC writes each out in cobjet.cpp too (the build differs)

// An object with a model to draw: Cobjet's subclasses' first fields
class CobjetModel : public Cobjet {
public:
  int m_texture;      // the texture page, or 0 for the prim's own?
  CobjetText *m_prim; // 0x58

  // Drawn: its model (its level of detail from its distance to the camera) or
  // its prim, and it with its tree (its matrix on the matrix stack): whether
  // it was drawn
  void DrawModel(Matrix *matrix);
  void DrawPrim(Matrix *matrix);
  int DrawTree(Matrix *parent, int hidden);
};

// A menu's object put in front of another (cobjetmotion.h)
class CobjetInterface;

// The texts and HUD objects (cobjettext.h)
#include "langimg/cobjettext.h"

// The models (mesh.h's) and how many
struct ModelTable {
  Model **m_items;
  int m_count;

  // chunk_58's: each model's Z averages' scale factors (m_zsf3, m_zsf4) from
  // its m_scale and a distance: far, or farCells for a mesh drawn by cells (the
  // frustum's far distances)
  void SetZScales(int far, int farCells);
};

// A list of objects (a scene's?)
struct CobjetList {
  Cobjet **m_items;
  int m_unused04; // nothing reads or writes it as a field
  int m_count;
  int m_unused0C; // nothing reads or writes it as a field
  int m_drawn;    // 0x10: how many were drawn this frame

  // Its objects from start, count of them, drawn
  void Draw(int start, int count);
  // A list of objects: an object put in slot i or deleted from it, found by
  // its name (at most len characters, case folded; COBJET_NAME_WHOLE: all of
  // it), the first free slot, the object whose tree has child as its first
  // child (*first 1) or next, the flags of from..to set and cleared, the m_top
  // of its tops set again, its models' textures resolved, and its models'
  // scales (of the kind)
  int Set(int i, Cobjet *o);
  void DeleteAt(int i);
  Cobjet *Find(const char *name, int len);
  int FindIndex(const char *name, int len);
  int FreeSlot();
  Cobjet *FindParent(Cobjet *child, int *first);
  int FindParentIndex(Cobjet *child, int *first);
  void SetFlags(int set, int clear, int from, int to);
  void FindTops();
  void ResolveTextures();
  // the scale factors from the far distance and the OT's length
  void ScaleModels(ModelTable *models, int far, int otLength, int kind);
  // iface put in the tree in front of object (object becomes its first
  // child), and taken out again
  void InsertInterface(CobjetInterface *iface, Cobjet *object);
  void RemoveInterface(CobjetInterface *iface);
};

// cobjet.cpp's tables' elements: an angle cache entry's angles and a matrix
// stack entry, SVector and Matrix with the empty constructors the file's
// static initializer runs over them
struct CobjetAngles : SVector {
  CobjetAngles() {}
  // the cache stores an object's angles (an SVector) in its entry
  CobjetAngles &operator=(const SVector &angles) {
    SVector::operator=(angles);
    return *this;
  }

  // The cache (below): cleared, an object's angles stored, and found (0 if
  // not there)
  static void Clear();
  static void Cache(Cobjet *object, SVector *angles);
  static int Cached(Cobjet *object, SVector *out);
};
struct CobjetStackMatrix : Matrix {
  CobjetStackMatrix() {}
};

// The angle cache's tables (cobjet.cpp's .sbss): the objects whose angles
// are cached and their angles
extern Cobjet *gCobjetAngleObjectList[COBJET_ANGLE_CACHE_SIZE];
extern CobjetAngles gCobjetAngles[COBJET_ANGLE_CACHE_SIZE];
// A cache of the angles of the last COBJET_ANGLE_CACHE_SIZE objects animated
// (canim.cpp's), the oldest overwritten; its functions are CobjetAngles'
// statics, the object its key: gCobjetAngleObjectList, the objects whose angles
// are cached, and gCobjetAngles, their angles
extern int gCobjetAngleLast; // the cache's last entry

// The animations (Cobjet::m_links: indices into it) and the object being
// animated (Cobjet::ApplyAnim)
extern CanimTable *gCobjetAnims;
extern Cobjet *gCobjetAnimated;

// Drawing: the object's model (its level of detail from its distance to the
// camera) or its prim, the object and its tree (its matrix on the matrix
// stack), a list's objects from start, n of them, and where an object is on
// screen
extern int gCobjetMatrixDepth; // the matrix stack's depth
// gCobjetMatrixStack (cobjet.cpp's, static), the matrix stack
extern ModelTable *gModels;
// A list of objects whose models are scaled with the lens' far distance
// (chunk_03's Frustum::SetView), as a CobjetList *; the modules keep and put it
// back (module.h's CModuleKeep::m_objects) but nothing sets it but to 0
extern CobjetList *gFarScaledObjects;

#endif
