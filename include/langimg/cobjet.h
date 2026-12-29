#ifndef COBJET_H
#define COBJET_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/canim.h"
#include "langimg/vecmath.h"
#include "langimg/vector.h"
#include "psyq.h"

// The vtables are data tables in the files that own them (vtable.h):
// GCC 2.91.66 would write them to .rodata, the game has them in each file's
// data, so this keeps GCC from emitting them (docs/decomp.md, "Vtables").
#pragma interface

// Cobjet and its subclasses' names are the game's (its class table, chunks
// 27-28; docs/formats/sdf.md); CName, CNamed, CobjetLink and CobjetModel are
// placeholders. Their animations (gCobjetAnims) are canim.h's.

// A heap copy of a string.
class CName {
public:
  char *m_str;

  CName();
  ~CName();
  void Set(const char *str);
  char *Get();
  // The first n characters, case folded; x is passed along unused (the
  // name finder, CobjetList::FindIndex, passes 1)
  int Equals(const char *str, int n, int x);
};

class CNamed : public CName {
public:
  // 1: a flat 2D object (Cobjet2dVFonts); 0x10 visible this frame (drawn with
  // 2: 0x12 both); 0x40 a prim (CobjetModel::m_prim); 0x200 moved; 0x1000 its
  // child placed by CobjetInterface::m_offset; 0x20000 on the camera; 0x40000
  // another's matrix; bits 30-31 a kind (CobjetList::ScaleModels)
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

// What Cobjet::m_tree points to: its first child and its next sibling
struct CobjetTree {
  Cobjet *m_first;
  Cobjet *m_next;
};

class Cobjet : public CNamed {
public:
  Vector3 m_pos;      // 0x08
  MATRIX m_mat;       // 0x14
  MATRIX *m_matp;     // 0x34: m_mat, or another object's
  short *m_lods;      // 0x38: its levels of detail, as indices into gModels
  s8 m_lodCount;      // 0x3C
  s8 m_lod;           // the one drawn (-1: none)
  s8 m_startSound;    // the scene's sound it starts with (Cobjet::StartSound)
  s8 m_sound;         // 0x3F: the one it makes (-1: none)
  CobjetTree *m_tree; // 0x40: its children (LightWave parenting)
  s8 m_top; // 0x44: not anyone's child, drawn from CobjetList::Draw (-1: not
            // known)
  u8 m_45;
  s8 m_drawn;          // drawn this frame
  u8 m_palette;        // 0x47: added to its textured polygons' CLUT
  int m_color;         // 0x48
  CobjetLink *m_links; // 0x4C: its animations
  // vtable pointer at 0x50

  Cobjet();
  virtual ~Cobjet();
  void Init();
  // Its levels of detail (m_lods: their models' indices in gModels, m_lodCount
  // of them, m_lod the one drawn): made room for, set from the arguments (the
  // first not -1 chosen; a and b unused), the model of the one chosen
  int AllocLods(int n);
  int SetLods(int a, int b, int n, ...);
  int *GetModel();
  // Its matrix: another's (own 0: flag 0x40000) or its own; its position (the
  // matrix's translation) and angles
  void SetMatrix(MATRIX *m, int own);
  void UseOwnMatrix();
  void GetPosition(Vector3 *out);
  void GetAngles(SVECTOR *out);
  // The rotation, about x, y and z in that order (or x, z, y; or z, y, x), and
  // the position: with none, it keeps its own (but ZYX's)
  void SetRotationXYZ(SVECTOR *rot, Vector3 *pos);
  void SetRotationXZY(SVECTOR *rot, Vector3 *pos);
  void SetRotationZYX(SVECTOR *rot, Vector3 *pos);
  // What a rule (chunk_20) rotates an object by, in 4096ths of a turn, about
  // x, y or z: empty
  void RotateX(int angle);
  void RotateY(int angle);
  void RotateZ(int angle);
  // Its angles set (what ApplyAnim gives an animation's vector at 0x74 to):
  // empty
  void SetAngles(SVECTOR *v);
  // Its tree (m_tree): the objects after it along m_next; m_top set on it and
  // its tree (0 there), unless already set or forced
  int CountNext();
  void SetTop(int v, int force);
  // Its sound in the scene's sounds (m_sound; -1 none), and the one it starts
  // with (m_startSound)
  void SetSound(int v);
  void StartSound();
  // Its animations (m_links): stopped (their m_nextKey cleared) or restarted,
  // of a type (-1: all); one applied (the object being animated in
  // gCobjetAnimated)
  void StopAnims(int id);
  void RestartAnims(int id);
  int ApplyAnim(CanimMove *e);
};

// An object with a model to draw: Cobjet's subclasses' first fields
class CobjetModel : public Cobjet {
public:
  int m_texture; // the texture page, or 0 for the prim's own?
  int *m_prim;   // 0x58: flags (& 7: its kind), then the page

  // Drawn: its model (its level of detail from its distance to the camera) or
  // its prim, and it with its tree (its matrix on the matrix stack): whether
  // it was drawn
  void DrawModel(MATRIX *m);
  void DrawPrim(MATRIX *m);
  int DrawTree(MATRIX *parent, int hidden);
};

// The class table's (chunks 27-28) subclasses whose vtable has one entry,
// their destructor: CobjetCameraMotion, CobjetLightMotion and CobjetInterface.
// Their constructors and destructors are plain functions under their mangled
// names (docs/decomp.md, "Headers"), which set the vtable themselves.

// A scene's camera ("cammotion (1)", 0x60 bytes): CanimMoveCamera copies its
// look-at target into it (docs/formats/sdf.md)
class CobjetCameraMotion : public Cobjet {
public:
  int m_lensAngle; // the lens's angle (chunk_21 scales it by 326 / 4096)
  int m_58;        // no use as a field (only its place in the struct)
  int m_target;    // 0x5C: the object it looks at (-1: none)

  CobjetCameraMotion();
};

// A scene's light (0x58 bytes)
class CobjetLightMotion : public Cobjet {
public:
  int m_54; // -1 when made

  CobjetLightMotion();
};

// A menu's object put in front of another in the tree (0x74 bytes, chunk_19):
// it takes the other's place and the other becomes its first child
class CobjetInterface : public Cobjet {
public:
  Cobjet *m_after;      // the object it was put after
  Cobjet *m_following;  // what follows it
  int m_isFirst;        // put first, as a parent's first child
  CobjetTree m_ownTree; // 0x60: the tree it starts with
  Vector3
      m_offset; // 0x68: with flag 0x1000, added to its child's child's position

  CobjetInterface();
  virtual ~CobjetInterface(); // its tree freed
};

// What a text object draws (CobjetVFonts::m_text, Cobjet2dVFonts::m_text): a
// model, a sprite or letters, and the letter typed in
struct CobjetTextBits {
  unsigned m_lo : 25;
  unsigned m_page : 4; // the colour page
  unsigned m_hi : 3;
};
struct CobjetText {
  union {
    int m_flags; // & 7: its kind (1 letters), 0x400000 typed into, 0x800000
                 // being typed
    CobjetTextBits m_bits;
  };
  u8 m_04[4];
  union {
    short m_model; // a draw item's index
    int m_sprite;  // a sprite's texture
  };
  char *m_letters; // 0x0C
  u8 m_which;      // 0x10: the letter typed
  u8 m_11;         // only written, never read
  u8 m_letter;     // 0x12
  u8 m_13;         // only written, never read
};

// A text in a menu scene (0x5C bytes, its flags' 0x40): its colour and what it
// draws
class CobjetVFonts : public Cobjet {
public:
  int m_colour;       // 0x54
  CobjetText *m_text; // 0x58
};

// A HUD object of a level (0x64 bytes): its fields past Cobjet unknown
class CobjetHud : public Cobjet {
public:
  u8 m_54[0x10];
};

// A flat text (0x14 bytes, its flags' bit 0: a level's 2D menus): not a Cobjet
// past its name and flags. Its vtable pointer is at 0x08, before its own fields
// (so it comes from a base class of its own, not modelled here)
class Cobjet2dVFonts : public CNamed {
public:
  void *m_vtable;     // 0x08
  int m_colour;       // 0x0C
  CobjetText *m_text; // 0x10

  void Draw();
};

// The models (mesh.h's Model, as ints: ModelDraw takes them so) and how many
struct ModelTable {
  int **m_items;
  int m_count;

  // chunk_58's: each model's Z averages' scale factors (m_zsf3, m_zsf4) from
  // its m_08 and a distance: far, or farCells for a mesh drawn by cells (the
  // frustum's far distances)
  void SetZScales(int far, int farCells);
};

// A list of objects (a scene's?)
struct CobjetList {
  Cobjet **m_items;
  int m_04; // no use as a field (only its place in the struct)
  int m_count;
  int m_0C;    // no use as a field (only its place in the struct)
  int m_drawn; // 0x10: how many were drawn this frame

  // Its objects from start, n of them, drawn
  void Draw(int start, int n);
  // A list of objects: an object put in slot i or deleted from it, found by
  // its name (at most len characters, case folded; -1: all of it), the first
  // free slot, the object whose tree has child as its first child (*first 1)
  // or next, the flags of from..to set and cleared, the m_44 of its tops set
  // again, its models' textures resolved, and its models' scales (of the kind)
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
  void ScaleModels(struct CobjetPartList *parts, int a, int b, int kind);
  // g put in the tree in front of c (c becomes its first child), and taken
  // out again
  void InsertInterface(CobjetInterface *g, Cobjet *c);
  void RemoveInterface(CobjetInterface *g);
};

// A model part
struct CobjetPart {
  u8 m_00[8];
  int m_size;   // 0x08, << 8
  short m_zsf3; // the Z averages' scale factors, as Model's (by m_size)
  short m_zsf4;
};

struct CobjetPartList {
  CobjetPart **m_items;
  int m_count;
};

// Cobjet's constructor and destructor by their symbols, for the subclasses'
// plain ones (which set the vtable pointer, Cobjet + 0x50, themselves): the
// class table's texts' and HUD objects' constructors were inlined in each file
// that makes them, which also has its own copy of their vtables and
// destructors (modulemenu.cpp's _27s), so they stay plain
Cobjet *CobjetInit(Cobjet *o) __asm__("__6Cobjet");
// The vtable pointer of a Cobjet or a subclass's (GCC's, which the class
// declares by being virtual), read or set as a field
#define COBJET_VTABLE(o) (*(struct VtEntry **)((u8 *)(o) + 0x50))
void CobjetDelete(Cobjet *o, int flags) __asm__("_._6Cobjet");

extern "C" {
// CobjetCameraMotion's and CobjetLightMotion's destructors, plain functions:
// they don't store their vtables, as GCC's would (their constructors are real)
void CobjetCameraMotionDelete(CobjetCameraMotion *o,
                              int flags) __asm__("_._18CobjetCameraMotion");
void CobjetLightMotionDelete(CobjetLightMotion *o,
                             int flags) __asm__("_._17CobjetLightMotion");
// The class table's texts and HUD objects: their vtables (one entry, the
// destructor; chunk_28 takes them from a made object) and destructors
extern int gCobjetVFontsVtable[] __asm__("_vt.12CobjetVFonts");
extern int gCobjetHudVtable[] __asm__("_vt.9CobjetHud");
extern int gCobjet2dVFontsVtable[] __asm__("_vt.14Cobjet2dVFonts");
void CobjetVFontsDelete(CobjetVFonts *o,
                        int flags) __asm__("_._12CobjetVFonts");
void CobjetHudDelete(CobjetHud *o, int flags) __asm__("_._9CobjetHud");
// Its base's vtable (at 0x08) set, as that base's destructor does
void Cobjet2dVFontsDelete(Cobjet2dVFonts *o,
                          int flags) __asm__("_._14Cobjet2dVFonts");

// cobjet.cpp's .bss, declared in its order (GCC lays a file's out in the
// order of the first declarations): the matrix stack (drawing's, below), the
// angle cache's objects, the users count of its static initializer
// (CobjetStaticInit), the cache's angles
extern MATRIX gCobjetMatrixStack[];
extern Cobjet *gCobjetAngleObjects[10];
extern int gCobjetRefs;
extern SVECTOR gCobjetAngles[10];
// A cache of the angles of the last 10 objects animated (canim.cpp's), the
// oldest overwritten; its functions are the cache's (plain), the object its
// key: gCobjetAngleObjects, the objects whose angles are cached, and
// gCobjetAngles, their angles
extern int gCobjetAngleLast; // the cache's last entry
// The tables declared small, by their asm names (the cache's two, the matrix
// stack): indexed from one of these, an entry's address is one la (lui and
// addiu together, after the index's load) as the original has them, where the
// arrays' give split %hi/%lo the scheduler moves apart
extern Cobjet *gCobjetAngleObjectsSmall asm("gCobjetAngleObjects");
extern SVECTOR gCobjetAnglesSmall asm("gCobjetAngles");
extern int gCobjetMatrixStackSmall asm("gCobjetMatrixStack");
void CobjetAnglesClear(void);
void CobjetAnglesCache(Cobjet *o, SVECTOR *v);
int CobjetAnglesCached(Cobjet *o, SVECTOR *out); // 0 if not there

// The scene's sounds of an object (scenesound.cpp's)
void SceneSoundStart(Cobjet *o);
void SceneSoundStop(Cobjet *o);

// The animations (Cobjet::m_links: indices into it) and the object being
// animated (Cobjet::ApplyAnim)
extern CanimTable *gCobjetAnims;
extern Cobjet *gCobjetAnimated;

// Drawing: the object's model (its level of detail from its distance to the
// camera) or its prim, the object and its tree (its matrix on the matrix
// stack), a list's objects from start, n of them, and where an object is on
// screen
extern int gCobjetMatrixDepth; // the matrix stack's depth
// gCobjetMatrixStack (above), the matrix stack
extern ModelTable *gModels;
// A list of objects whose models are scaled with the lens' far distance
// (chunk_03's Frustum::SetView), as a CobjetList *; the modules keep and put it
// back (module.h's CModuleKeep m_74) but nothing sets it but to 0
extern int gFarScaledObjects;
// Where an object is on screen: plain, the object being its second argument
void CobjetScreenPosition(MATRIX *view, Cobjet *o, long *sxy);
void ModelDraw(int *model, MATRIX *m);
void ModelDrawSprite(int *model, MATRIX *m);
void ModelDrawCopies(int *model, MATRIX *m);
// A text's (CobjetText, as words): drawn at (x, y) when on screen, in the
// colour page (halved), as letters (kind 1: plain, shadowed, boxed, blinking,
// or typed out) or as its item (a sprite, framed for its kind 6, or a list of
// 2D items, ui.h's); its alignment (UiListDraw's) from its bits 11-14
void CobjetTextDrawLetters(int *prim, int page, int x, int y);
void CobjetTextDrawItem(int *prim, int page, int x, int y);
int CobjetTextAlign(int *item);
}

#endif
